#define UHG_ISOLATION 1
#include "MixedRate.h"
#include <array>
#include <complex>
#include <iostream>
#include <iomanip>
#include <stdexcept>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063;
struct Meter{double s=0,q=0,pk=0;std::array<std::complex<double>,8>b{};void add(double x,double p){if(!std::isfinite(x))throw std::runtime_error("nonfinite");s+=x;q+=x*x;pk=std::max(pk,std::abs(x));for(int h=1;h<=8;++h)b[h-1]+=x*std::polar(1.,-p*h);}double rms(int n)const{return std::sqrt(std::max(0.,q/n-s*s/n/n));}double thd()const{double a=0;for(int j=1;j<8;++j)a+=std::norm(b[j]);return 100*std::sqrt(a)/std::max(1e-18,std::abs(b[0]));}};
Controls powerConfig(int m){Controls c;c.linkPower=false;c.power=PowerModel(m);c.reactiveLoad=ReactiveLoad::I;c.presence=.5;c.gain=c.joseGain2=.5;c.master=1.;c.joseEra=JoseEra::Open;return c;}
Controls preConfig(int m){Controls c=powerConfig(0);c.master=.4;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.stockHT=1;
 switch(m){
 case 0:c.vintage.enabled=true;c.vintage.masterBypass=true;c.joseGain2=0.;break;
 case 1:break;
 case 2:c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.joseStageMode=1;c.joseExtraStage=true;c.stockHT=0;c.marshallModern=true;break;
 case 3:c.joseArchitecture=BritishGoldArchitecture::Jose;break;
 case 4:c.joseArchitecture=BritishGoldArchitecture::Chemistry;c.stockHT=0;break;
 case 5:c.preamp=PreampModel::BritishDiamond;c.power=PowerModel::BritishDiamond50;c.ac50.masterBypass=true;c.joseGain2=0.;break;
 case 6:c.preamp=PreampModel::AmericanWhite;c.power=PowerModel::AmericanWhite;break;
 case 7:c.preamp=PreampModel::AmericanDiamond;c.power=PowerModel::AmericanDiamondVintage;c.rectoVoice=AmericanDiamondVoice::EarlyRedVintage;break;
 case 8:c.preamp=PreampModel::AmericanDiamond;c.power=PowerModel::AmericanDiamondModern;c.rectoVoice=AmericanDiamondVoice::EarlyRed;break;
 case 9:c.preamp=PreampModel::AmericanTight;c.power=PowerModel::AmericanTight;break;
 case 10:c.preamp=PreampModel::AmericanWhiteModern;c.power=PowerModel::AmericanWhiteModern;break;
 case 11:c.preamp=PreampModel::AmericanDiamond;c.power=PowerModel::AmericanDiamondMini;c.rectoVoice=AmericanDiamondVoice::VariableWattageChannel2Vintage;break;
 default:throw std::runtime_error("unknown preamp");
 }
 // Native links for families with an implemented native routing. Mini is explicitly selected.
 c.linkPower=m!=11;
 return c;
}
void measure(int kind,int m,int variant,double in,int hz,bool resistive){
 Controls c=kind==0?preConfig(m):powerConfig(m);c.benchResistive=resistive;
 if(kind!=0){c.powerOnly=true;c.disableFeedback=variant!=0;}
 if(kind==0){c.gain=variant==0?.5:1.;if(m!=0&&m!=5)c.joseGain2=c.gain;}
 uhg::processing::Split<Engine> e;e.prepare(fs,1,1,false);Engine a;a.prepare(fs);e.pre.controls=e.power.controls=a.controls=c;
 if(kind==1&&variant==2)a.auditDirectGridAC=true;
 constexpr int warm=24000,n=9600;Meter pre,pa,pb,ga,gb,out;double watts=0,B=0,rail=0,fb=0,ip=0,is=0,gridDC=0,clipped=0;
 for(int k=0;k<warm+n;++k){double p=tau*hz*k/fs,x=in*std::sqrt(2.)*std::sin(p),v=x,y; if(kind==0){double h[8]{};e.first(x/cal,h);v=h[0];y=e.second(h);}else y=a.step(x,true);auto&w=kind==0?e.power:a;if(!std::isfinite(y))throw std::runtime_error("nonfinite signal");if(k<warm)continue;pre.add(v,p);pa.add(w.auditPiA,p);pb.add(w.auditPiB,p);ga.add(w.testGrid1,p);gb.add(w.testGrid2,p);out.add(w.fb,p);watts+=resistive?w.fb*w.fb/w.circuit.load:w.fb*w.coilI;B+=w.supply;rail+=w.piSupplyNode;fb+=w.auditFeedbackVolts*w.auditFeedbackVolts;ip+=w.measuredPlate1+w.measuredPlate2;is+=w.measuredScreen;gridDC+=(w.testGrid1+w.testGrid2)*.5;clipped+=w.testGrid1>=0||w.testGrid2>=0;}
 auto&w=kind==0?e.power:a;
 std::cout<<"system,"<<kind<<','<<m<<','<<variant<<','<<resistive<<','<<hz<<','<<in<<','<<pre.rms(n)<<','<<pre.thd()<<','<<pa.rms(n)<<','<<pb.rms(n)<<','<<ga.rms(n)<<','<<gb.rms(n)<<','<<out.rms(n)<<','<<watts/n<<','<<out.thd()<<','<<B/n<<','<<rail/n<<','<<w.bias<<','<<gridDC/n<<','<<std::sqrt(fb/n)<<','<<ip/n<<','<<is/n<<','<<clipped/n<<','<<int(w.activePower)<<','<<w.auditFeedbackExhausted<<'\n';
}
int main(int argc,char**argv){std::cout<<std::setprecision(12);int task=std::stoi(argv[1]);if(task<10){for(int v:{0,1,2})for(double in:{.05,.1,.25,.5,1.,2.,4.,8.,16.,24.,32.}){if(v==2&&in<1.)continue;measure(1,task,v,in,1000,true);}for(double in:{.1,.5,1.,2.,4.,8.})measure(1,task,0,in,1000,false);}else{int m=task-10;for(int v:{0,1})for(double in:{.005,.025,.1,.25})for(int hz:{100,1000})measure(0,m,v,in,hz,false);}}
