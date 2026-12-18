#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063;
struct Spec {
 std::array<double,11> re{},im{};double sq=0.,dc=0.;int n=0;
 void add(double v,double ph,int hz){
  if(!std::isfinite(v))throw std::runtime_error("nonfinite output");
  ++n;sq+=v*v;dc+=v;for(int k=1;k<=10&&hz*k<fs/2;++k){re[k]+=v*cos(k*ph);im[k]+=v*sin(k*ph);}
 }
 double fund()const{return sqrt(2.)*hypot(re[1],im[1])/n;}
 double rms()const{return sqrt(std::max(0.,sq/n-dc*dc/n/n));}
 double thd()const{double d=0.;for(int k=2;k<=10;++k)d+=re[k]*re[k]+im[k]*im[k];return 100*sqrt(d)/std::max(1e-30,hypot(re[1],im[1]));}
};
void measure(int voice,int gain,int master,int bass,int mid,int treb,const char* test,double in,int hz){
 Engine e;auto& c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;
 c.velociraptor={false,false,voice?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s,false};
 c.gain=gain/10.;c.master=master/10.;c.bass=bass/20.;c.mid=mid/20.;c.treble=treb/20.;c.presence=.5;
 c.linkPower=true;c.marshallModern=true;c.reactiveLoad=ReactiveLoad::I;c.autoTube=true;
 e.prepare(fs);
 constexpr int n=9600;int warm=96000;
 Spec sp,pre;double pk=0.;
 for(int i=0;i<warm+n;++i){
  double a=tau*hz*i/fs,x=in*sin(a)/cal;double y=e.step(x);
  if(!std::isfinite(y)||!std::isfinite(e.fb)||!std::isfinite(e.auditPreampVolts))throw std::runtime_error("nonfinite model");
  if(i>=warm){sp.add(e.fb,a,hz);pre.add(e.auditPreampVolts,a,hz);pk=std::max(pk,std::abs(e.fb));}
 }
 // THD is not meaningful when fundamental is below the declared 10uV floor.
 double f=sp.fund();bool valid=f>=1e-5;
 std::cout<<(voice?"90s":"Modded80s")<<','<<gain<<','<<master<<','<<bass/2.<<','<<mid/2.<<','<<treb/2.<<','<<test<<','<<in<<','<<hz<<','<<f<<','<<sp.rms()<<','<<pk<<','<<sp.thd()<<','<<valid<<','<<pre.fund()<<','<<pre.thd()<<'\n';
}
int main(int argc,char**argv){
 try{
  int voice=std::stoi(argv[1]),g=std::stoi(argv[2]);std::string mode=argv[3];if(voice<0||voice>1||g<0||g>5)return 2;
  std::cout<<std::setprecision(12)<<"voice,gain,master,bass,mid,treble,test,input_peak_V,hz,speaker_fund_Vrms,speaker_rms_V,speaker_peak_V,speaker_thd_pct,thd_valid,preamp_fund_Vrms,preamp_thd_pct\n";
  if(mode=="grid") {
   for(int m=2;m<=8;++m){
    for(int hz:{50,80,100,200,500,1000,2000,4000,8000})measure(voice,g,m,10,10,10,"response",.001,hz);
    for(double a:{.02,.1})for(int hz:{100,1000})measure(voice,g,m,10,10,10,"thd",a,hz);
   }
  }else if(mode=="eq"){
   for(int axis=0;axis<3;++axis)for(int v:{0,5,10,15,20}){
    if(v==10&&axis>0)continue;int b=10,m=10,t=10;if(axis==0)b=v;if(axis==1)m=v;if(axis==2)t=v;
    for(int hz:{50,80,100,200,500,1000,2000,4000,8000})measure(voice,g,4,b,m,t,"eq",.001,hz);
    measure(voice,g,4,b,m,t,"eq_thd",.02,1000);
   }
  }else if(mode=="quick"){
   for(int m:{2,4,8}){for(int hz:{100,1000,4000})measure(voice,g,m,10,10,10,"response",.001,hz);
    for(double in:{.02,.1})measure(voice,g,m,10,10,10,"thd",in,1000);}
  }else return 2;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
