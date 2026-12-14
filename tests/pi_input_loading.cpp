#define UHG_ISOLATION 1
#define UHG_PI_INPUT_TRIAL 1
#include "MixedRate.h"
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
 if(m<=2){c.vintage.enabled=true;c.vintage.masterBypass=true;c.gain=m==1?0.:1.;c.joseGain2=m==0?0.:1.;}
 else if(m==3){c.preamp=PreampModel::BritishDiamond;c.ac50.masterBypass=true;c.stockHT=0;}
 else if(m==4){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.gain=.7;c.master=.5;}
 else if(m==5){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.joseStageMode=1;c.joseExtraStage=true;c.gain=c.joseGain2=.7;c.master=.4;c.marshallModern=true;c.stockHT=0;}
 else if(m==6){c.preamp=PreampModel::AmericanWhite;c.gain=.5;c.master=.4;}
 else if(m==7||m==8){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=m==7?AmericanDiamondVoice::EarlyRedVintage:AmericanDiamondVoice::EarlyRed;c.gain=.5;c.master=.4;}
 else if(m==9){c.preamp=PreampModel::AmericanWhiteModern;c.gain=.5;c.master=.4;}
 else {c.linkPower=false;c.power=PowerModel::BritishDiamond30;c.powerOnly=true;}
 return c;}
void run(int m,double rs,double level,int hz,bool direct,bool res,bool eco){
 Controls c=config(m);c.benchResistive=res;c.eco=eco;if(direct)c.powerOnly=true;
 uhg::processing::Split<Engine> e;e.prepare(fs,1,1,false);Engine a;a.prepare(fs);e.pre.controls=e.power.controls=a.controls=c;
 e.power.auditPiInputLoading=a.auditPiInputLoading=rs>0.;e.power.auditPiSourceR=a.auditPiSourceR=rs;
 constexpr int warm=24000,n=9600;Meter pre,grid,pa,powgrid,speaker;double ig=0,igPk=0,gridDC=0,W=0;auto start=std::chrono::steady_clock::now();
 for(int k=0;k<warm+n;++k){double p=tau*hz*k/fs,x=level*std::sqrt(2.)*sin(p),v=x,y;if(direct)y=a.step(x,true);else{double h[8]{};e.first(x/cal,h);v=h[0];y=e.second(h);}auto&w=direct?a:e.power;if(!std::isfinite(y))throw std::runtime_error("nonfinite");if(k<warm)continue;pre.add(v,p);grid.add(rs>0?w.pi.inputNode:v,p);pa.add(w.auditPiA,p);powgrid.add(w.testGrid1,p);speaker.add(w.fb,p);ig+=w.pi.inputCurrent;igPk=std::max(igPk,w.pi.inputCurrent);gridDC+=w.testGrid1;W+=res?w.fb*w.fb/w.circuit.load:w.fb*w.coilI;}
 auto&w=direct?a:e.power;
 std::cout<<"loading,"<<m<<','<<rs<<','<<direct<<','<<res<<','<<eco<<','<<hz<<','<<level<<','<<pre.rms(n)<<','<<pre.hi-pre.lo<<','<<grid.rms(n)<<','<<grid.hi-grid.lo<<','<<grid.thd()<<','<<pa.rms(n)<<','<<powgrid.rms(n)<<','<<gridDC/n<<','<<speaker.rms(n)<<','<<speaker.thd()<<','<<W/n<<','<<ig/n<<','<<igPk<<','<<w.auditFeedbackExhausted<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
}
int main(int argc,char**argv){int m=std::stoi(argv[1]);std::cout<<std::setprecision(12);
 for(double rs:{0.,50000.,100000.,250000.}){
  if(m<10){for(double v:{.005,.025,.1,.25})run(m,rs,v,1000,false,false,false);for(double v:{.025,.1})run(m,rs,v,100,false,false,false);}
  for(double v:{.1,.5,1.,2.,4.,8.,16.})run(m,rs,v,1000,true,true,false);
  if(m==0||m==3||m==5)for(double v:{.025,.1})run(m,rs,v,1000,false,false,true);
 }
}
