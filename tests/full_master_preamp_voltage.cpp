#include "Amp.h"
#include <array>
#include <complex>
#include <iomanip>
#include <iostream>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586;
struct Meter{double sum=0,q=0,lo=1e100,hi=-1e100;std::array<std::complex<double>,8>b{};void add(double x,double p){if(!std::isfinite(x))throw std::runtime_error("nonfinite");sum+=x;q+=x*x;lo=std::min(lo,x);hi=std::max(hi,x);for(int h=1;h<=8;++h)b[h-1]+=x*std::polar(1.,-h*p);}double rms(int n)const{return sqrt(std::max(0.,q/n-sum*sum/n/n));}double thd()const{double z=0;for(int h=1;h<8;++h)z+=std::norm(b[h]);return 100*sqrt(z)/std::max(1e-18,std::abs(b[0]));}};
Controls config(int m,double gain){Controls c;c.reactiveLoad=ReactiveLoad::I;c.master=1.;c.gain=c.joseGain2=gain;c.volume=1.;c.bass=c.mid=c.treble=c.presence=.5;c.ac50.bass2=c.ac50.treble2=.5;c.joseEra=JoseEra::Open;c.joseSAT=false;c.ppimv=false;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.stockHT=1;
 if(m<6){c.vintage.enabled=true;c.vintage.masterBypass=true;c.vintage.v2=m>=3?0:1;int ch=m%3;c.gain=ch==1?0.:gain;c.joseGain2=ch==0?0.:gain;}
 else if(m<11){c.preamp=PreampModel::BritishDiamond;c.stockHT=0;c.ac50.masterBypass=true;if(m<=8){c.gain=m==7?0.:gain;c.joseGain2=m==6?0.:gain;}else c.ac50.architecture=m==9?1:2;}
 else if(m==11){}
 else if(m==12||m==13){c.joseArchitecture=BritishGoldArchitecture::Jose;c.joseAdd=m==13;}
 else if(m>=14&&m<=19){c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.stockHT=0;c.joseStageMode=m%3==2?1:m%3==0?3:0;c.joseExtraStage=c.joseStageMode!=0;c.joseAdd=m>=17;c.kongBoostLevel=gain;}
 else if(m==20){c.joseArchitecture=BritishGoldArchitecture::Chemistry;c.stockHT=0;}
 else if(m==21)c.preamp=PreampModel::AmericanWhite;
 else if(m>=22&&m<=35){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice(m-22);}
 else if(m>=36&&m<=37){c.preamp=PreampModel::AmericanDiamond;c.linkPower=false;c.power=PowerModel::AmericanDiamondMini;c.rectoVoice=m==36?AmericanDiamondVoice::VariableWattageChannel2Vintage:AmericanDiamondVoice::VariableWattageChannel2Modern;}
 else if(m>=38&&m<=42){c.preamp=PreampModel::AmericanWhiteModern;c.evhVoice=AmericanWhiteModernVoice(m-38);}
 else if(m>=43){c.preamp=PreampModel::AmericanTight;c.pittHi=m!=43;c.pittBoost=m==45;}
 return c;}
int main(int argc,char**argv){int m=std::stoi(argv[1]);std::cout<<std::setprecision(12);for(double gain:{.5,.7,1.})for(double in:{.005,.025,.1,.25})for(int hz:{100,1000}){
 Engine e;e.prepare(fs);e.controls=config(m,gain);constexpr int warm=24000,n=9600;Meter out;double rail=0.;for(int k=0;k<warm+n;++k){double p=tau*hz*k/fs,x=in*sqrt(2.)*sin(p);double y=e.step(x/5.493063,false,true);if(k>=warm){out.add(y,p);rail+=e.preampSupply();}}
 std::cout<<"fullmaster,"<<m<<','<<gain<<','<<in<<','<<hz<<','<<out.rms(n)<<','<<out.hi-out.lo<<','<<out.lo<<','<<out.hi<<','<<out.thd()<<','<<rail/n<<'\n';
}}
