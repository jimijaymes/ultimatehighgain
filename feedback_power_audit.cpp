#define UHG_ISOLATION
#include "Amp.h"
#include <array>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>
#include <cstdint>

using namespace uhg;
struct Case {const char* name; PowerModel model; bool modern=false; bool ac50Modern=false; bool miniVintage=false; Tube tube=Tube::EL34; bool overrideTube=false;};
const Case cases[]={
 {"British Gold Classic",PowerModel::BritishGold},
 {"British Gold Modern",PowerModel::BritishGold,true},
 {"American White",PowerModel::AmericanWhite},
 {"Diamond Vintage",PowerModel::AmericanDiamondVintage},
 {"Diamond Modern",PowerModel::AmericanDiamondModern},
 {"American Tight",PowerModel::AmericanTight},
 {"White Modern",PowerModel::AmericanWhiteModern},
 {"Diamond Mini Modern",PowerModel::AmericanDiamondMini},
 {"Diamond Mini Vintage",PowerModel::AmericanDiamondMini,false,false,true},
 {"British Diamond 30",PowerModel::BritishDiamond30},
 {"British Diamond 50",PowerModel::BritishDiamond50},
 {"British Diamond 50 Modern",PowerModel::BritishDiamond50,false,true},
 {"American Grey",PowerModel::AmericanGrey},
 {"Boutique",PowerModel::Boutique},
 {"British Gold KT77",PowerModel::BritishGold,true,false,false,Tube::KT77,true},
 {"British Gold KT88",PowerModel::BritishGold,true,false,false,Tube::KT88,true}
};
struct Result {
 std::vector<double> y,fb,supply,screen,grid1,grid2;
 double ns=0,blockP99=0,blockMax=0,primaryResidual=0,feedbackResidual=0,screenResidual=0;
 double idleSupply=0,idleScreen=0,idlePlate1=0,idlePlate2=0;
 double peakGrid=0,peakPlate=0,lowestSupply=1e9,highestSupply=0;
 unsigned long long calls=0,exhausted=0; bool finite=true;
};
std::vector<double> signal(int rate,int stress){
 const int n=rate/5;
 std::vector<double> x(n);
 uint32_t seed=1234567;
 double noise=0;
 for(int i=0;i<n;++i){
  double t=double(i)/rate;
  seed=1664525u*seed+1013904223u;
  const double white=double(seed)/4294967296.*2.-1.;
  noise+=.12*(white-noise);
  if(stress==0)x[i]=.3*(.68*std::sin(2*3.141592653589793*82*t)+.32*std::sin(2*3.141592653589793*147*t));
  else if(t<.015||t>.15)x[i]=0;
  else if(t<.06)x[i]=1.4*(.6*std::sin(2*3.141592653589793*110*t)+.4*std::sin(2*3.141592653589793*997*t));
  else if(t<.11)x[i]=4.*(.8*std::sin(2*3.141592653589793*82*t)+.2*noise);
  else x[i]=2.5*noise;
 }
 return x;
}
template<class E> Result run(Case m,int mode,int rate,int stress,bool predictor,double tolerance,const std::vector<double>& x){
 E e; auto& c=e.controls;
 c.linkPower=false;c.power=m.model;c.marshallModern=m.modern;c.ac50Modern=m.ac50Modern;
 if(m.miniVintage)c.rectoVoice=AmericanDiamondVoice::EarlyRedVintage;
 c.autoTube=!m.overrideTube;c.tube=m.tube;
 c.light=E::lightSolver;c.maxAccuracy=mode==2;c.eco=mode==3;c.feedbackPredictor=predictor;
 c.powerOnly=true;c.benchDirect=true;c.reactiveLoad=stress?ReactiveLoad::II:ReactiveLoad::I;
 c.presence=stress?.95:.5;c.resonance=stress?.95:.5;
 e.auditToleranceOverride=tolerance;e.prepare(rate);
 for(int i=0;i<rate/10;++i)e.process(0);
 Result r;
 r.idleSupply=e.supply;r.idleScreen=e.screen;r.idlePlate1=e.measuredPlate1;r.idlePlate2=e.measuredPlate2;
 auto calls=e.auditFeedbackCalls,ex=e.auditFeedbackExhausted;
 r.y.resize(x.size());r.fb.resize(x.size());r.supply.resize(x.size());r.screen.resize(x.size());r.grid1.resize(x.size());r.grid2.resize(x.size());
 std::vector<double> blocks;
 for(size_t i=0;i<x.size();){
  auto t=std::chrono::steady_clock::now();size_t j=std::min(x.size(),i+128);
  for(;i<j;++i){
   r.y[i]=e.process(x[i]);r.fb[i]=e.fb;r.supply[i]=e.supply;r.screen[i]=e.screen;r.grid1[i]=e.testGrid1;r.grid2[i]=e.testGrid2;
   r.primaryResidual=std::max(r.primaryResidual,e.testPrimaryResidual);r.feedbackResidual=std::max(r.feedbackResidual,e.auditFeedbackResidual);r.screenResidual=std::max(r.screenResidual,e.testScreenResidual);
   r.peakGrid=std::max({r.peakGrid,std::abs(e.testGrid1),std::abs(e.testGrid2)});
   r.peakPlate=std::max({r.peakPlate,std::abs(e.measuredPlate1),std::abs(e.measuredPlate2)});
   r.lowestSupply=std::min(r.lowestSupply,e.supply);r.highestSupply=std::max(r.highestSupply,e.supply);
   if(!std::isfinite(r.y[i])||!std::isfinite(e.fb)||!std::isfinite(e.supply)||!std::isfinite(e.screen)||!std::isfinite(e.testGrid1)||!std::isfinite(e.testGrid2)||!std::isfinite(e.measuredPlate1)||!std::isfinite(e.measuredPlate2))r.finite=false;
  }
  blocks.push_back(std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count());
 }
 r.calls=e.auditFeedbackCalls-calls;r.exhausted=e.auditFeedbackExhausted-ex;
 for(double b:blocks)r.ns+=b;r.ns/=x.size();
 std::sort(blocks.begin(),blocks.end());r.blockP99=blocks[size_t((blocks.size()-1)*.99)]/1000.;r.blockMax=blocks.back()/1000.;
 return r;
}
double relative(const std::vector<double>& a,const std::vector<double>& b){
 double diff=0,ref=0;for(size_t i=0;i<a.size();++i){diff+=(a[i]-b[i])*(a[i]-b[i]);ref+=a[i]*a[i];}
 return std::sqrt(diff/std::max(ref,1e-30));
}
double peakdiff(const std::vector<double>& a,const std::vector<double>& b){double x=0;for(size_t i=0;i<a.size();++i)x=std::max(x,std::abs(a[i]-b[i]));return x;}
int main(int argc,char**argv){
 int rate=argc>1?std::atoi(argv[1]):48000;
 std::cout<<"model,mode,rate,stress,variant,ns_per_sample,p99_block_us,max_block_us,replays_per_sample,exhausted,primary_residual_V,feedback_residual_V,screen_residual_V,idle_supply_V,idle_screen_V,idle_plate1_A,idle_plate2_A,peak_grid_V,peak_plate_A,supply_min_V,supply_max_V,relative_wave_error,peak_speaker_error_V,peak_supply_error_V,peak_grid_error_V,finite\n"<<std::setprecision(10);
 for(auto m:cases)for(int mode:{0,1,2,3})for(int stress:{0,1}){
  auto x=signal(rate,stress);
  auto f=[&](bool pred,double tol){return mode==1?run<LightEngine>(m,mode,rate,stress,pred,tol,x):run<Engine>(m,mode,rate,stress,pred,tol,x);};
  auto b=f(false,0.);
  for(int v=0;v<(mode==2?3:2);++v){
   auto a=v==0?b:f(true,v==2?1e-6:0.);
   std::cout<<m.name<<','<<mode<<','<<rate<<','<<stress<<','<<v<<','<<a.ns<<','<<a.blockP99<<','<<a.blockMax<<','<<double(a.calls)/x.size()<<','<<a.exhausted<<','<<a.primaryResidual<<','<<a.feedbackResidual<<','<<a.screenResidual<<','<<a.idleSupply<<','<<a.idleScreen<<','<<a.idlePlate1<<','<<a.idlePlate2<<','<<a.peakGrid<<','<<a.peakPlate<<','<<a.lowestSupply<<','<<a.highestSupply<<','<<relative(b.y,a.y)<<','<<peakdiff(b.fb,a.fb)<<','<<peakdiff(b.supply,a.supply)<<','<<std::max(peakdiff(b.grid1,a.grid1),peakdiff(b.grid2,a.grid2))<<','<<a.finite<<std::endl;
   if(!a.finite)return 1;
   if(v==1&&(relative(b.y,a.y)>1e-4||(mode==3&&b.y!=a.y)))return 3;
  }
 }
}
