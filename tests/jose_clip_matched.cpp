#include "Amp.h"
#include <iostream>
#include <cmath>
#include <array>
#include <algorithm>
#include <cstdlib>
using namespace uhg;
constexpr double pi=3.141592653589793;
struct Metrics{double rms=0,peak=0,thd=0;std::array<double,10> h{};};
Metrics measure(Controls c,double freq,double input,bool full,int os=4,int settle=12000,int N=4800){
 Engine e;e.controls=c;e.oversampling=os;e.prepare(48000);Metrics m;std::array<double,10> re{},im{};double sum=0;
 for(int i=0;i<settle+N;++i){double x=input/5.493063*sin(2*pi*freq*i/48000),y=full?e.process(x):e.processPreampOnly(x);if(!std::isfinite(y))std::exit(2);if(i>=settle){sum+=y*y;m.peak=std::max(m.peak,std::abs(y));for(int k=0;k<10;++k)if((k+1)*freq<24000){double a=2*pi*freq*(k+1)*i/48000;re[k]+=y*cos(a);im[k]+=y*sin(a);}}}
 m.rms=sqrt(sum/N);double thd=0;for(int k=0;k<10;++k){m.h[k]=2*hypot(re[k],im[k])/N;if(k)thd+=m.h[k]*m.h[k];}m.thd=100*sqrt(thd)/std::max(1e-12,m.h[0]);return m;
}
int main(int argc,char** argv){
 int coupled=atoi(argv[1]),extra=atoi(argv[2]);double gain=atof(argv[3]);
 Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::JosePostEQ;c.josePostEQ=true;c.joseCoupledClip=coupled;c.joseAdd=extra;c.joseExtraStage=false;c.joseStageMode=0;c.stockHT=1;c.gain=gain;c.joseGain2=.7;c.brightMode=8;c.master=.25;c.joseEra=JoseEra::Open;c.volume=1.;c.bass=c.mid=c.treble=c.presence=.5;
 for(double input:{.03,.15,.5}){
 c.master=.25;c.joseEra=JoseEra::Open;double target=measure(c,1000,input,false).rms;
 for(int era:{0,1,2,3,4}){
 c.joseEra=(JoseEra)era;c.master=.25;
 // Match each clipper's 1kHz preamp RMS to its clipping-off master 2.5 reference.
 // Sweep to bracket rather than assume monotonicity; select nearest valid point.
 double best=.25,err=1e99;bool bracket=false;double lastM=0,lastY=0;
 if(era){for(int k=0;k<=16;++k){double p=k/16.;c.master=p;double y=measure(c,1000,input,false,4,6000,2400).rms;double e=std::abs(y-target);if(e<err){err=e;best=p;}if(k&&(lastY-target)*(y-target)<=0){bracket=true;double lo=lastM,hi=p,yl=lastY;for(int j=0;j<10;++j){double mid=(lo+hi)/2;c.master=mid;double v=measure(c,1000,input,false,4,6000,2400).rms;if(std::abs(v-target)<err){err=std::abs(v-target);best=mid;}if((yl-target)*(v-target)<=0)hi=mid;else{lo=mid;yl=v;}}}lastM=p;lastY=y;}}
 c.master=best;double achieved=measure(c,1000,input,false).rms;if(era&&best==0&&target>1e-8){std::cerr<<"Invalid zero master match\n";return 3;}
 for(double f:{100.,200.,400.,1000.,2000.,4000.}){auto pre=measure(c,f,input,false),out=measure(c,f,input,true);std::cout<<coupled<<','<<extra<<','<<gain<<','<<input<<','<<era<<','<<f<<','<<best<<','<<target<<','<<achieved<<','<<bracket<<','<<pre.rms<<','<<pre.thd<<','<<out.rms<<','<<out.thd;for(double h:out.h)std::cout<<','<<h;std::cout<<std::endl;}
 }
 }
}
