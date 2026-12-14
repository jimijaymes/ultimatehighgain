#define UHG_PASSIVE_MIX_TRIAL 1
#include "Amp.h"
#include "PassiveMixerTrial.h"
#include <complex>
#include <iostream>
#include <iomanip>
using namespace uhg;
constexpr double dt=1./48000.,tau=6.283185307179586;
struct Meter{double sum=0,q=0,lo=1e100,hi=-1e100;std::complex<double> b{};void add(double v,double p){if(!std::isfinite(v))throw std::runtime_error("nonfinite");sum+=v;q+=v*v;lo=std::min(lo,v);hi=std::max(hi,v);b+=v*std::polar(1.,-p);}double rms(int n){return sqrt(std::max(0.,q/n-sum*sum/n/n));}};
int main(int argc,char**argv){int job=std::stoi(argv[1]);std::cout<<std::setprecision(10);constexpr int warm=24000,n=9600;
if(job<3){
 for(double mix:{220000.,470000.})for(double load:{1e6,2e6})for(double in:{.005,.025,.1,.25})for(int hz:{100,1000,3000}){
 Engine e;e.prepare(48000.);auto&c=e.controls;c.preamp=PreampModel::BritishDiamond;c.ac50.masterBypass=true;c.master=1.;c.gain=job==1?0.:1.;c.joseGain2=job==0?0.:1.;c.bass=c.treble=.5;c.ac50.bass2=c.ac50.treble2=.5;c.joseEra=JoseEra::Open;AC50MixerTrial net;Meter a,b,orig,out,w1,w2;
 for(int k=0;k<warm+n;++k){double p=tau*hz*k*dt,x=in*sqrt(2.)*sin(p);double y=e.step(x/5.493063,false,true);auto&v=e.ac50Preamp;double f=v.s[2].follower-v.dc[0],g=v.s[3].follower-v.dc[1];double o=net.process(f,g,dt,audioPot(.5),.5,audioPot(.5),.5,mix,load,8200.);if(k>=warm){a.add(f,p);b.add(g,p);orig.add(y,p);out.add(o,p);w1.add(net.n.v[5],p);w2.add(net.n.v[12],p);}}
 std::cout<<"acmix,"<<job<<','<<mix<<','<<load<<','<<in<<','<<hz<<','<<a.hi-a.lo<<','<<b.hi-b.lo<<','<<orig.rms(n)<<','<<out.rms(n)<<','<<orig.hi-orig.lo<<','<<out.hi-out.lo<<','<<std::arg(w1.b/w2.b)*180./3.141592653589793<<'\n';
 }
}else{
 for(int mode:{0,1,2,3})for(double presence:{0.,.5,1.})for(int hz:{100,400,1000,3000,5000}){
 int red=job==4;RectoStackTrial net;ToneStack legacy;Meter a,b;
 for(int k=0;k<warm+n;++k){double p=tau*hz*k*dt,x=110.*sin(p);double y=legacy.process(x,dt,audioPot(.5),.5,.5,47000.,red?680e-12:500e-12,20e-9,20e-9,600.,red?22000.+25000.*presence:0.,25000.,1100000.,3e-9,500000.);double z=net.process(x,dt,audioPot(.5),.5,.5,presence,red,mode>=1,mode>=2,mode!=3);if(k>=warm){a.add(y,p);b.add(z,p);}}
 std::cout<<"rectostack,"<<red<<','<<mode<<','<<presence<<','<<hz<<','<<a.hi-a.lo<<','<<b.hi-b.lo<<','<<20*log10(a.rms(n)/(110./sqrt(2.)))<<','<<20*log10(b.rms(n)/(110./sqrt(2.)))<<'\n';
 }
 // Trace real production cascade at equal controls, separate presence and follower swing.
 for(int voice=0;voice<14;++voice)for(double in:{.005,.025,.1,.25}){
 Engine e;e.prepare(48000.);auto&c=e.controls;c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice(voice);c.master=1.;c.gain=1.;c.joseGain2=1.;c.joseEra=JoseEra::Open;c.bass=c.mid=c.treble=c.presence=.5;Meter f,o;
 for(int k=0;k<warm+n;++k){double p=tau*1000*k*dt,x=in*sqrt(2.)*sin(p),v=e.step(x/5.493063,false,true);if(k>=warm){f.add(e.preamp.auditFollowerAC,p);o.add(v,p);}}
 std::cout<<"rectotrace,"<<voice<<','<<in<<','<<f.rms(n)<<','<<f.hi-f.lo<<','<<o.rms(n)<<','<<o.hi-o.lo<<'\n';
 }
}
}
