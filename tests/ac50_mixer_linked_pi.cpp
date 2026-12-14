#define UHG_PI_FULLAMP_TRIAL 1
#define UHG_ISOLATION 1
#include "Amp.h"
#include "PassiveMixerTrial.h"
#include <complex>
#include <array>
#include <iostream>
#include <iomanip>
#include <chrono>
using namespace uhg;
constexpr double fs=48000.,dt=1./fs,tau=6.283185307179586;
struct Meter{double sum=0,q=0,lo=1e100,hi=-1e100;std::array<std::complex<double>,10>b{};void add(double x,double p){if(!std::isfinite(x))throw std::runtime_error("nonfinite");sum+=x;q+=x*x;lo=std::min(lo,x);hi=std::max(hi,x);for(int j=1;j<=10;++j)b[j-1]+=x*std::polar(1.,-p*j);}double rms(int n){return std::sqrt(std::max(0.,q/n-sum*sum/n/n));}double thd(){double a=0;for(int j=1;j<10;++j)a+=std::norm(b[j]);return 100*sqrt(a)/std::max(1e-18,std::abs(b[0]));}};
void config(Engine&e,int ch,bool modern,double gain){auto&c=e.controls;c.preamp=PreampModel::BritishDiamond;c.ac50.architecture=0;c.ac50.masterBypass=true;c.ac50Modern=modern;c.gain=ch==1?0.:gain;c.joseGain2=ch==0?0.:gain;c.master=1.;c.bass=c.treble=c.mid=c.presence=.5;c.ac50.bass2=c.ac50.treble2=.5;c.reactiveLoad=ReactiveLoad::I;}
void run(int ch,int mode,bool modern,double in,int hz,double gain){
 Engine pre,power;pre.prepare(fs);power.prepare(fs);config(pre,ch,modern,gain);config(power,ch,modern,gain);AC50MixerTrial mixer;
 constexpr int warm=24000,n=9600;Meter mix,grid,spk,ig,a,b;double w=0.,bias=0.,rs=0.,err=0.;auto start=std::chrono::steady_clock::now();
 for(int k=0;k<warm+n;++k){double p=tau*hz*k*dt,x=in*sqrt(2.)*sin(p),v=0.,y=0.,i=0.,r=0.;
  piFullMode=0;
  if(mode==0){y=pre.step(x/5.493063);v=pre.auditPiInput;}
  else{
   double original=pre.step(x/5.493063,false,true);auto&ac=pre.ac50Preamp;double f=ac.s[2].follower-ac.dc[0],g=ac.s[3].follower-ac.dc[1];
   if(mode==1){v=mixer.process(f,g,dt,audioPot(.5),.5,audioPot(.5),.5,470000.,1e6,10000.);y=power.step(v,true);}
   else {
    // Linear two-port reduction: open-circuit mix voltage and driving-point R.
    // PI solver sees its actual instantaneous source R; accepted grid input current returns to mixer.
    auto probe=mixer;double open=probe.process(f,g,dt,audioPot(.5),.5,audioPot(.5),.5,470000.,1e12,10000.);
    r=probe.n.inv[14][14];const double pad=modern?0.7943282347242815:1.;
    piFullSourceR=r*pad*pad;piFullMode=4;y=power.step(open,true);
    i=power.physicalPI.lastPortCurrent*pad;
    v=mixer.process(f,g,dt,audioPot(.5),.5,audioPot(.5),.5,470000.,1e12,10000.,600.,i);
    err=std::max(err,std::abs(v-(open-r*i)));
   }
   if(k>=warm){a.add(mixer.n.v[5],p);b.add(mixer.n.v[12],p);}
  }
  if(k<warm)continue;auto&e=mode==0?pre:power;mix.add(v,p);grid.add(e.testGrid1-e.testGrid2,p);spk.add(e.fb,p);ig.add(i,p);w+=e.fb*e.coilI;bias+=(e.testGrid1+e.testGrid2)*.5;rs+=r;
 }
 std::cout<<"aclinked,"<<ch<<','<<mode<<','<<modern<<','<<gain<<','<<in<<','<<hz<<','<<mix.rms(n)<<','<<mix.hi-mix.lo<<','<<grid.rms(n)<<','<<spk.rms(n)<<','<<spk.thd()<<','<<w/n<<','<<bias/n<<','<<rs/n<<','<<ig.hi<<','<<err<<','<<(mode?std::arg(a.b[0]/b.b[0])*180./3.141592653589793:0.)<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
}
int main(int argc,char**argv){std::cout<<std::setprecision(12);int ch=std::stoi(argv[1]);bool modern=std::stoi(argv[2]);for(int mode:{0,1,2})for(double in:{.005,.025,.1,.25})for(int hz:{100,1000,3000})run(ch,mode,modern,in,hz,1.);}
