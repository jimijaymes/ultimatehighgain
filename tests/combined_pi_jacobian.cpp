#define UHG_PI_FULLAMP_TRIAL 1
#define UHG_ISOLATION 1
#include "Amp.h"
#include <array>
#include <complex>
#include <chrono>
#include <iostream>
#include <iomanip>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586;
struct Meter{double s=0,q=0,lo=1e100,hi=-1e100;std::array<std::complex<double>,12>b{};void add(double x,double p){if(!std::isfinite(x))throw std::runtime_error("nonfinite");s+=x;q+=x*x;lo=std::min(lo,x);hi=std::max(hi,x);for(int h=1;h<=12;++h)b[h-1]+=x*std::polar(1.,-p*h);}double rms(int n)const{return std::sqrt(std::max(0.,q/n-s*s/n/n));}double thd()const{double a=0;for(int j=1;j<12;++j)a+=std::norm(b[j]);return 100*std::sqrt(a)/std::max(1e-18,std::abs(b[0]));}};
void run(int ch,int mode,int load,double input,int hz,bool cranked){
 piFullMode=mode;piFullSourceR=50000.;
 Engine e;e.prepare(fs);auto&c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.stockHT=1;c.gain=c.joseGain2=cranked?1.:.7;c.master=cranked?1.:.4;c.bass=c.mid=c.treble=c.presence=.5;c.joseEra=JoseEra::Open;c.reactiveLoad=ReactiveLoad::I;c.benchResistive=load==1;
 if(ch<=2){c.vintage.enabled=true;c.vintage.masterBypass=true;if(ch==0)c.joseGain2=0.;if(ch==1)c.gain=0.;}
 else if(ch==3){}
 else if(ch==4){c.joseArchitecture=BritishGoldArchitecture::Jose;c.joseAdd=true;}
 else if(ch==5||ch==6){c.joseArchitecture=ch==5?BritishGoldArchitecture::Godzilla:BritishGoldArchitecture::Chemistry;c.stockHT=0;c.joseStageMode=1;}
 else if(ch==7||ch==8){c.preamp=PreampModel::BritishDiamond;c.stockHT=0;c.joseGain2=0.;c.ac50.masterBypass=true;c.ac50Modern=ch==8;}
 else if(ch==9)c.preamp=PreampModel::AmericanWhite;
 else if(ch>=10&&ch<=17){c.preamp=PreampModel::AmericanDiamond;const AmericanDiamondVoice voices[]={AmericanDiamondVoice::EarlyOrange,AmericanDiamondVoice::EarlyRed,AmericanDiamondVoice::VariableWattageChannel2Vintage,AmericanDiamondVoice::VariableWattageChannel2Modern,AmericanDiamondVoice::MultiChannel3Vintage,AmericanDiamondVoice::MultiChannel3Modern,AmericanDiamondVoice::MultiChannel4Vintage,AmericanDiamondVoice::MultiChannel4Modern};c.rectoVoice=voices[ch-10];}
 else if(ch==18||ch==19){c.preamp=PreampModel::AmericanDiamond;c.linkPower=false;c.power=PowerModel::AmericanDiamondMini;c.rectoVoice=ch==18?AmericanDiamondVoice::VariableWattageChannel2Vintage:AmericanDiamondVoice::VariableWattageChannel2Modern;}
 else if(ch>=20&&ch<=24){c.preamp=PreampModel::AmericanWhiteModern;c.evhVoice=AmericanWhiteModernVoice(ch-20);}
 else if(ch==25){c.preamp=PreampModel::AmericanTight;}
 else {c.powerOnly=true;c.linkPower=false;c.power=ch==26?PowerModel::BritishDiamond30:PowerModel::AmericanGrey;c.master=1.;}
 if(c.powerOnly)input*=80.;
 constexpr int warm=24000,n=9600;Meter pre,piIn,spk,digital,gridA,gridB;double watts=0.,dc=0.,rail=0.,residual=0.;auto start=std::chrono::steady_clock::now();
 for(int k=0;k<warm+n;++k){double p=tau*hz*k/fs,x=input*std::sqrt(2.)*sin(p);double y=e.step(c.powerOnly?x:x/5.493063,c.powerOnly);if(k<warm)continue;
 pre.add(e.auditPreampVolts,p);piIn.add(mode&&ch!=25?e.physicalPI.lastInput:e.auditPiInput,p);spk.add(e.fb,p);digital.add(y,p);gridA.add(e.testGrid1,p);gridB.add(e.testGrid2,p);dc+=(e.testGrid1+e.testGrid2)*.5;watts+=load?e.fb*e.fb/e.circuit.load:e.fb*e.coilI;rail+=e.piSupplyNode;residual=std::max(residual,e.physicalPI.lastError);}
 std::cout<<"familypi,"<<ch<<','<<(piJacobian?24:piFast?mode+10:mode)<<','<<cranked<<','<<load<<','<<hz<<','<<input<<','<<pre.rms(n)<<','<<pre.hi-pre.lo<<','<<piIn.rms(n)<<','<<piIn.hi-piIn.lo<<','<<spk.rms(n)<<','<<spk.thd()<<','<<watts/n<<','<<digital.rms(n)<<','<<dc/n<<','<<rail/n<<','<<residual<<','<<e.auditFeedbackExhausted<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();for(int j=0;j<8;++j)std::cout<<','<<20*std::log10(std::max(1e-18,std::abs(spk.b[j]))/std::max(1e-18,std::abs(spk.b[0])));std::cout<<'\n';
}
int main(int argc,char**argv){std::cout<<std::setprecision(12);int ch=std::stoi(argv[1]);for(int variant:{0,4,14,24}){piFast=variant>=14;piJacobian=variant==24;int mode=piFast?4:variant;run(ch,mode,0,.005,1000,true);run(ch,mode,0,.025,1000,true);run(ch,mode,0,.1,1000,true);run(ch,mode,0,.1,100,true);run(ch,mode,0,.1,1000,false);}}
