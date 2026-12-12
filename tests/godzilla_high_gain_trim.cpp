#define UHG_ISOLATION
#include "Amp.h"
#include <cmath>
#include <iostream>
#include <iomanip>
#include <array>
#include <cstdlib>
#include <algorithm>
using namespace uhg;
constexpr double tau=6.283185307179586;
struct Meter {
 double sum=0,dc=0,lo=1e100,hi=-1e100;std::array<double,5> re{},im{};
 void add(double v,const std::array<double,5>& co,const std::array<double,5>& si){
  sum+=v*v;dc+=v;lo=std::min(lo,v);hi=std::max(hi,v);
  for(int k=0;k<5;++k){re[k]+=v*co[k];im[k]+=v*si[k];}
 }
 void print(int n){double h[5],thd=0;for(int k=0;k<5;++k){h[k]=2*std::hypot(re[k],im[k])/n;if(k)thd+=h[k]*h[k];}
  std::cout<<','<<std::sqrt(std::max(0.,sum/n-dc*dc/n/n))<<','<<dc/n<<','<<hi-lo<<','<<100*std::sqrt(thd)/std::max(h[0],1e-12);
  for(double v:h)std::cout<<','<<v;
 }
};
int main(int argc,char** argv){
 if(argc<4)return 1;
 int mode=std::atoi(argv[1]),cold=std::atoi(argv[2]);double gain=std::atof(argv[3]);bool smoke=argc>4;
 if((mode!=1&&mode!=2)||(cold!=0&&cold!=1)||(gain!=.75&&gain!=1.))return 1;
 std::cout<<std::setprecision(12)<<"mode,cold,gain1,gain2,trim,level,input_peak_v,frequency_hz";
 for(const char* name:{"s1_grid","s1_plate","s2_grid","s2_plate","s3_grid","s3_plate","s4_grid","s4_plate","preamp","full_amp"})
  for(const char* metric:{"rms_ac","dc","pkpk","thd_h2_h5_pct","h1_peak","h2_peak","h3_peak","h4_peak","h5_peak"})std::cout<<','<<name<<'_'<<metric;
 std::cout<<'\n';
 constexpr int S=12000,N=4800;
 for(double gain2:{.75,1.})for(double trim:{0.,.25,.5,.75,1.})for(double level:{0.,.25,.5,.75,1.})for(double input:{.01,.15,.30})for(double f:{100.,1000.,4000.}){
  if(smoke&&(gain2!=.75||trim!=.5||level!=.5||input!=.15||f!=1000.))continue;
  Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=mode==2?3:1;c.joseExtraStage=true;c.mildBoostTrial=mode==2?30:6;c.boostLevelTrial=level;c.joseAdd=cold!=0;c.kongSmooth=0;c.gain=gain;c.joseGain2=gain2;c.brightMode=10;c.kongBright2=10;c.master=.25;c.bass=c.mid=c.treble=c.presence=.5;c.joseEra=JoseEra::Open;c.kongTrim=trim;e.oversampling=2;e.prepare(48000);
  std::array<Meter,10> meters;
  for(int i=0;i<S+N;++i){
   double phase=tau*f*i/48000.,y=e.process(input/5.493063*std::sin(phase));if(!std::isfinite(y))return 2;
   if(i>=S){std::array<double,5> co{},si{};for(int k=0;k<5;++k){co[k]=std::cos(phase*(k+1));si[k]=std::sin(phase*(k+1));}
    for(int j=0;j<4;++j){double g=e.preamp.stages[j].gridHistory,p=e.preamp.auditStagePlate[j];if(!std::isfinite(g)||!std::isfinite(p))return 3;meters[2*j].add(g,co,si);meters[2*j+1].add(p,co,si);}
    meters[8].add(e.auditPreampVolts,co,si);meters[9].add(y,co,si);
   }
  }
  std::cout<<mode<<','<<cold<<','<<gain<<','<<gain2<<','<<trim<<','<<level<<','<<input<<','<<f;
  for(auto& m:meters)m.print(N);std::cout<<'\n';
 }
}
