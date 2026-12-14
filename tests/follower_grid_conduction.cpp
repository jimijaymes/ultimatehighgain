#define UHG_FOLLOWER_GRID_TRIAL 1
#include "Amp.h"
#include <array>
#include <complex>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <stdexcept>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063;
struct Meter{double s=0,q=0,lo=1e100,hi=-1e100;std::array<std::complex<double>,8>b{};void add(double x,double p){if(!std::isfinite(x))throw std::runtime_error("nonfinite");s+=x;q+=x*x;lo=std::min(lo,x);hi=std::max(hi,x);for(int h=1;h<=8;++h)b[h-1]+=x*std::polar(1.,-p*h);}double rms(int n)const{return std::sqrt(std::max(0.,q/n-s*s/n/n));}double thd()const{double a=0;for(int j=1;j<8;++j)a+=std::norm(b[j]);return 100*std::sqrt(a)/std::max(1e-18,std::abs(b[0]));}};
Controls config(int m){Controls c;c.reactiveLoad=ReactiveLoad::I;c.gain=1.;c.joseGain2=0.;c.bass=c.mid=c.treble=c.presence=.5;c.master=1.;c.joseEra=JoseEra::Open;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.stockHT=1;
 if(m<3){c.vintage.enabled=true;c.vintage.masterBypass=true;c.gain=m==1?0.:1.;c.joseGain2=m==1?1.:0.;if(m==2)c.vintage.v2=0;}
 else if(m==3||m==4){c.preamp=PreampModel::BritishDiamond;c.ac50.masterBypass=true;c.stockHT=0;c.gain=m==3?1.:0.;c.joseGain2=m==4?1.:0.;}
 else if(m==5){c.gain=.7;c.master=.5;}
 else if(m==6||m==7){c.joseArchitecture=m==6?BritishGoldArchitecture::Godzilla:BritishGoldArchitecture::Chemistry;c.joseStageMode=1;c.joseExtraStage=true;c.gain=c.joseGain2=.7;c.master=.4;c.stockHT=0;}
 else if(m==8){c.joseArchitecture=BritishGoldArchitecture::Jose;c.gain=c.joseGain2=.7;c.master=.4;}
 else if(m==9||m==10){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=m==9?AmericanDiamondVoice::EarlyRed:AmericanDiamondVoice::VariableWattageChannel2Vintage;c.gain=.5;c.master=.4;}
 else if(m==11){c.preamp=PreampModel::AmericanWhiteModern;c.gain=.5;c.master=.4;}
 else if(m==12){c.preamp=PreampModel::AmericanTight;c.gain=.5;c.master=.4;}
 else {c.preamp=PreampModel::AmericanWhite;c.gain=.5;c.master=.4;}
 return c;}
void run(int m,int mode,double input,int hz){
 Engine e;e.prepare(fs);e.controls=config(m);followerGridTrial=mode;followerAudit={};constexpr int warm=12000,n=4800;Meter out,driver,cf;double maxIg=0,maxGk=-1e9,maxKcl=0;auto start=std::chrono::steady_clock::now();
 for(int k=0;k<warm+n;++k){double p=tau*hz*k/fs,x=input*std::sqrt(2.)*sin(p);followerAudit={};double v=e.step(x/cal,false,true);if(k<warm)continue;out.add(v,p);
 double g=followerAudit.grid,f=followerAudit.cathode;
 if(m<3){g=e.vintagePreamp.driver.plate;f=e.vintagePreamp.driver.follower;}
 if(m==3||m==4){g=e.ac50Preamp.s[m==3?2:3].plate;f=e.ac50Preamp.s[m==3?2:3].follower;}
 if(mode==0&&m>4){g=e.preamp.stages[0].lastPlate;f=0.;}
 driver.add(g,p);cf.add(f,p);maxIg=std::max(maxIg,followerAudit.peakIg);maxGk=std::max(maxGk,followerAudit.maxVgk);maxKcl=std::max(maxKcl,followerAudit.maxResidual);}
 std::cout<<"cftrial,"<<m<<','<<mode<<','<<hz<<','<<input<<','<<out.rms(n)<<','<<out.hi-out.lo<<','<<out.thd()<<','<<driver.rms(n)<<','<<driver.hi-driver.lo<<','<<cf.rms(n)<<','<<cf.hi-cf.lo<<','<<maxIg<<','<<maxGk<<','<<maxKcl<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
}
int main(int argc,char**argv){int m=std::stoi(argv[1]);std::cout<<std::setprecision(12);for(int mode:{0,1,2,3}){for(double v:{.005,.025,.1,.25})run(m,mode,v,1000);run(m,mode,.1,100);}}
