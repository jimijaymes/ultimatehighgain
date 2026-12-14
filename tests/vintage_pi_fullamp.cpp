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
void run(int ch,int mode,int load,double input,int hz){
 piFullMode=mode;piFullSourceR=50000.;
 Engine e;e.prepare(fs);auto&c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.vintage.enabled=true;c.vintage.masterBypass=true;c.stockHT=1;c.gain=ch==1?0.:1.;c.joseGain2=ch==0?0.:1.;c.master=1.;c.bass=c.mid=c.treble=c.presence=.5;c.joseEra=JoseEra::Open;c.reactiveLoad=ReactiveLoad::I;c.benchResistive=load==1;
 constexpr int warm=24000,n=9600;Meter pre,piIn,spk,digital,gridA,gridB;double watts=0.,dc=0.,rail=0.,residual=0.;auto start=std::chrono::steady_clock::now();
 for(int k=0;k<warm+n;++k){double p=tau*hz*k/fs,x=input*std::sqrt(2.)*sin(p);double y=e.step(x/5.493063);if(k<warm)continue;
 pre.add(e.auditPreampVolts,p);piIn.add(mode?e.physicalPI.lastInput:e.auditPiInput,p);spk.add(e.fb,p);digital.add(y,p);gridA.add(e.testGrid1,p);gridB.add(e.testGrid2,p);dc+=(e.testGrid1+e.testGrid2)*.5;watts+=load?e.fb*e.fb/e.circuit.load:e.fb*e.coilI;rail+=e.piSupplyNode;residual=std::max(residual,e.physicalPI.lastError);}
 std::cout<<"vintagepi,"<<ch<<','<<mode<<','<<load<<','<<hz<<','<<input<<','<<pre.rms(n)<<','<<pre.hi-pre.lo<<','<<piIn.rms(n)<<','<<piIn.hi-piIn.lo<<','<<spk.rms(n)<<','<<spk.thd()<<','<<watts/n<<','<<digital.rms(n)<<','<<dc/n<<','<<rail/n<<','<<residual<<','<<e.auditFeedbackExhausted<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();for(int j=0;j<8;++j)std::cout<<','<<20*std::log10(std::max(1e-18,std::abs(spk.b[j]))/std::max(1e-18,std::abs(spk.b[0])));std::cout<<'\n';
}
int main(int argc,char**argv){std::cout<<std::setprecision(12);int ch=std::stoi(argv[1]),mode=std::stoi(argv[2]);for(double in:{.005,.025,.1,.25})run(ch,mode,0,in,1000);run(ch,mode,0,.1,100);run(ch,mode,1,.1,1000);}
