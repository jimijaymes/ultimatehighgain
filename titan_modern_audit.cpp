#define UHG_ISOLATION
#include "Amp.h"
#include <iomanip>
#include <iostream>
#include <cmath>
#include <array>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063,preScale=30./.3981071705534972;
struct Spectrum{
 std::array<double,20> re{},im{};double sq=0,dc=0,peak=0;int n=0;
 void add(double y,int i,const std::array<int,20>& f){if(!std::isfinite(y))throw std::runtime_error("nonfinite");++n;sq+=y*y;dc+=y;peak=std::max(peak,std::abs(y));for(int k=0;k<20;k++)if(f[k]>0&&f[k]<fs/2){double a=tau*f[k]*i/fs;re[k]+=y*cos(a);im[k]+=y*sin(a);}}
 double amp(int k)const{return sqrt(2.)*hypot(re[k],im[k])/n;}
 double rms()const{return sqrt(std::max(0.,sq/n-dc*dc/n/n));}
 double band(int a,int b)const{double s=0;for(int i=a;i<=b;++i)s+=amp(i)*amp(i);return sqrt(s);}
};
Controls ctrl(int variant,bool cold,int boost,double gain){
 Controls c;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.kongTitan=variant>=0;c.joseAdd=cold;c.joseBias=ColdBias::Marshall;c.joseStageMode=boost;c.joseExtraStage=boost==1;c.gain=c.joseGain2=gain;c.kongTrim=.7;c.kongBoostLevel=.7;c.kongTight=true;c.kongSmooth=0;c.brightMode=c.kongBright2=10;c.joseEra=JoseEra::Open;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.marshallModern=true;c.linkPower=true;c.reactiveLoad=ReactiveLoad::I;return c;
}
int main(int argc,char** argv){
 try {
 int cold=std::stoi(argv[1]),boost=std::stoi(argv[2]);double gain=std::stod(argv[3]);int mode=std::stoi(argv[4]);
 std::cout<<std::setprecision(10)<<"variant,cold,boost,gain,input,hz,grid1,main_grid,pre_fund,pre_rms,pre_thd,pre_high_abs,pre_high_pct,sp_fund,sp_rms,sp_thd,sp_high_abs,sp_high_pct,recovery_20ms_db,recovery_100ms_db,crest\n";
 constexpr int warm=96000,n=9600;
 for(int v:{0}){
  if(mode==2){ // Overload recovery using independent continuously driven reference.
   Engine e,ref;e.controls=ref.controls=ctrl(v,cold,boost,gain);e.prepare(fs);ref.prepare(fs);
   double pwr[2]{},base[2]{},peak=0.,sq=0.;int count=0;
   for(int i=0;i<48000+4800+14400;++i){
    double a=tau*1000*i/fs;double refInput=.1*sin(a)/cal;
    double y=e.processPreampOnly((i>=48000&&i<52800?.7*sin(a)/cal:refInput))*preScale;
    double r=ref.processPreampOnly(refInput)*preScale;if(!std::isfinite(y)||!std::isfinite(r))return 3;
    int t=i-52800;
    if(t>=0&&t<960){pwr[0]+=y*y;base[0]+=r*r;}
    if(t>=4320&&t<5280){pwr[1]+=y*y;base[1]+=r*r;}
    if(t>=0&&t<4800){peak=std::max(peak,std::abs(y));sq+=y*y;++count;}
   }
   std::cout<<v<<','<<cold<<','<<boost<<','<<gain<<",0,0";
   for(int j=0;j<12;++j)std::cout<<",0";
   std::cout<<','<<10*log10(pwr[0]/base[0])<<','<<10*log10(pwr[1]/base[1])<<','<<peak/sqrt(sq/count)<<'\n';continue;
  }
  for(int test=0;test<(mode==0?8:3);++test){
   int hz=mode==0?(test<5?std::array<int,5>{80,100,200,1000,4000}[test]:test==5?100:test==6?1000:0):(test==0?100:test==1?1000:0);
   double input=mode==0&&test<5?.001:hz==0?.05:.1;
   Engine e;e.controls=ctrl(v,cold,boost,gain);e.prepare(fs);if(e.preamp.titanTrial!=563u)return 2;
   std::array<int,20> f{};if(hz){for(int i=0;i<20;++i)f[i]=(i+1)*hz;}else f={80,1000,920,1080,840,1160,760,1240,680,1320,0,0,0,0,0,0,0,0,0,0};
   Spectrum pre,sp,grid,main;
   for(int i=0;i<warm+n;++i){
    double x=input*(hz?sin(tau*hz*i/fs):sin(tau*80*i/fs)+sin(tau*1000*i/fs))/cal;
    double y=mode==0?e.processPreampOnly(x)*preScale:(e.step(x),e.auditPreampVolts);
    if(!std::isfinite(y))return 3;
    if(i>=warm){pre.add(y,i,f);sp.add(mode?e.fb:0.,i,f);grid.add(e.preamp.stages[1].gridHistory,i,f);main.add(e.preamp.stages[boost==1?2:1].gridHistory,i,f);}
   }
   std::cout<<v<<','<<cold<<','<<boost<<','<<gain<<','<<input<<','<<hz<<','<<grid.amp(0)<<','<<main.amp(0);
   for(auto*s:{&pre,&sp}){double fund=hz?s->amp(0):hypot(s->amp(0),s->amp(1));double hi=s->band(hz?4:6,hz?19:9),dist=s->band(hz?1:2,hz?19:9);std::cout<<','<<fund<<','<<s->rms()<<','<<100*dist/std::max(1e-30,fund)<<','<<hi<<','<<100*hi/std::max(1e-30,fund);}
   std::cout<<",0,0,0\n";
  }
 }
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
