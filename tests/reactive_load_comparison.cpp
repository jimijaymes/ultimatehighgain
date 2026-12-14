#define UHG_ISOLATION 1
#include "MixedRate.h"
#include <iostream>
#include <iomanip>
#include <complex>
#include <chrono>
#include <array>
#include <string>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586;
Controls config(int amp,int load){
 Controls c;c.reactiveLoad=ReactiveLoad(load);c.joseEra=JoseEra::Open;
 if(amp==0){
  c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Godzilla;
  c.joseStageMode=1;c.joseExtraStage=true;c.joseAdd=false;c.kongHybrid=false;
  c.gain=c.joseGain2=c.bass=c.mid=c.treble=c.presence=c.kongTrim=c.kongBoostLevel=c.modernNfb=c.modernResonance=.7;
  c.master=.4;c.kongSmooth=0;c.brightMode=c.kongBright2=10;c.kongTight=true;c.marshallModern=true;
 }else if(amp==1){
  c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;
  c.gain=1.;c.bass=c.mid=c.treble=c.presence=.5;c.master=.6;c.brightMode=8;
 }else{
  c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=amp==2?AmericanDiamondVoice::EarlyRed:AmericanDiamondVoice::EarlyRedVintage;
  c.gain=c.bass=c.mid=c.treble=c.presence=c.master=c.resonance=c.orangePresence=c.volume=.4;
 }
 return c;
}
using Split=uhg::processing::Split<Engine>;
void init(Split& e,int amp,int load){e.prepare(fs,1,1,false);e.pre.controls=e.power.controls=config(amp,load);}
double sample(Split& e,double x){double v[8]{};e.first(x,v);double y=e.second(v);if(!std::isfinite(y)||!std::isfinite(e.power.fb)||!std::isfinite(e.power.coilI))throw std::runtime_error("nonfinite");return y;}
void sine(int amp,int load,int hz,double level){
 Split e;init(e,amp,load);
 constexpr int warm=14400,n=9600;
 std::array<std::complex<double>,8> bins{};std::complex<double> vv{},ii{};
 double sum=0.,peak=0.;auto start=std::chrono::steady_clock::now();
 for(int k=0;k<warm+n;++k){double p=tau*hz*k/fs;double y=sample(e,level*std::sin(p));if(k<warm)continue;sum+=y*y;peak=std::max(peak,std::abs(y));auto b=std::polar(1.,-p);vv+=e.power.fb*b;ii+=e.power.coilI*b;for(int h=1;h<=8&&h*hz<fs*.5;++h)bins[h-1]+=y*std::polar(1.,-p*h);}
 double fund=2*std::abs(bins[0])/n,harm=0.;for(int h=1;h<8;++h)harm+=std::norm(bins[h]);if(fund<1e-12||std::abs(ii)<1e-15)throw std::runtime_error("silent");
 auto z=vv/ii;
 std::cout<<"sine,"<<amp<<','<<load<<','<<hz<<','<<level<<','<<fund<<','<<std::sqrt(sum/n)<<','<<peak<<','<<100*std::sqrt(harm)/std::abs(bins[0])<<','<<std::abs(z)<<','<<std::arg(z)*360/tau<<','<<e.power.auditFeedbackExhausted<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
}
void burst(int amp,int load,int hz,double level){
 Split e;init(e,amp,load);constexpr int warm=4800,on=4800,off=9600,win=480;
 std::array<double,(on+off)/win> energy{};double peak=0.;
 for(int k=0;k<warm+on+off;++k){int t=k-warm;double x=t>=0&&t<on?level*std::sin(tau*hz*t/fs):0.;double y=sample(e,x);if(t>=0){energy[t/win]+=y*y;peak=std::max(peak,std::abs(y));}}
 for(auto& x:energy)x=std::sqrt(x/win);
 double steady=std::sqrt((energy[8]*energy[8]+energy[9]*energy[9])*.5),release=0.;for(int j=10;j<30;++j)release+=energy[j]*energy[j];
 std::cout<<"burst,"<<amp<<','<<load<<','<<hz<<','<<level<<','<<energy[0]<<','<<steady<<','<<peak<<','<<std::sqrt(release/20)<<','<<e.power.auditFeedbackExhausted;for(double x:energy)std::cout<<','<<x;std::cout<<'\n';
}
int main(int argc,char**argv){
 int amp=argc>1?std::stoi(argv[1]):0;std::cout<<std::setprecision(15);
 for(int load=0;load<3;++load){
  for(int hz:{40,60,80,95,100,120,150,200,300,400,500,800,1000,1500,2000,3000,4000,6000,8000,10000})sine(amp,load,hz,.0001);
  for(double level:{.03,.10})for(int hz:{100,400,1000,2000,4000})sine(amp,load,hz,level);
  for(double level:{.03,.10})for(int hz:{100,1000})burst(amp,load,hz,level);
 }
 return 0;
}
