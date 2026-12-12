#include "Amp.h"
#include <iostream>
#include <cmath>
#include <array>
#include <chrono>
#include <cstdlib>
using namespace uhg;
constexpr double pi=3.141592653589793;
struct M{double rms=0,thd=0,peak=0,ms=0;std::array<double,8> h{};};
M measure(Controls c,double f,double input,bool full,int os=2){
 Engine e;e.controls=c;e.oversampling=os;e.prepare(48000);M m;std::array<double,8> re{},im{};double sum=0;constexpr int S=9600,N=4800;
 auto start=std::chrono::steady_clock::now();
 for(int i=0;i<S+N;++i){double x=input/5.493063*sin(2*pi*f*i/48000),y=full?e.process(x):e.processPreampOnly(x);if(!std::isfinite(y))std::exit(2);if(i>=S){sum+=y*y;m.peak=std::max(m.peak,std::abs(y));for(int k=0;k<8;++k)if((k+1)*f<24000){double a=2*pi*f*(k+1)*i/48000;re[k]+=y*cos(a);im[k]+=y*sin(a);}}}
 m.ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();m.rms=sqrt(sum/N);double t=0;for(int k=0;k<8;++k){m.h[k]=2*hypot(re[k],im[k])/N;if(k)t+=m.h[k]*m.h[k];}m.thd=100*sqrt(t)/std::max(1e-12,m.h[0]);return m;
}
void print(const M& m){std::cout<<','<<m.rms<<','<<m.peak<<','<<m.thd<<','<<m.ms;for(double h:m.h)std::cout<<','<<h;std::cout<<std::endl;}
Controls vintage(){Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;c.vintage.enabled=true;c.stockHT=1;c.gain=c.joseGain2=.5;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;return c;}
int main(int argc,char** argv){int group=atoi(argv[1]);
 if(group<2){for(int ht:{1,2})for(int ch:{0,1,2})for(double vol:{.25,.5,1.})for(double in:{.002,.15})for(double f:{80.,100.,200.,400.,1000.,2000.,4000.,8000.}){auto c=vintage();c.vintage.shared=group;c.stockHT=ht;c.gain=ch==1?0:vol;c.joseGain2=ch==0?0:vol;std::cout<<"pre,"<<group<<','<<ht<<','<<ch<<','<<vol<<','<<in<<','<<f;print(measure(c,f,in,false));}}
 if(group==2||group==3){for(int shared:{0,1})for(int bright:{0,5,9})for(int peak:{0,3})for(double f:{80.,200.,1000.,4000.,8000.}){auto c=vintage();c.vintage.shared=shared;c.vintage.bright=bright;c.vintage.peaker=peak;c.gain=group==2?0.:.5;c.joseGain2=.5;std::cout<<"caps,"<<group<<','<<shared<<','<<bright<<','<<peak<<','<<f;print(measure(c,f,.002,false));}}
 if(group==4||group==5){for(int shared:{0,1})for(double vol:{.25,.5,1.})for(double in:{.01,.15})for(double f:{100.,400.,1000.,4000.}){auto c=vintage();c.vintage.fifty=group==4;c.vintage.shared=shared;c.gain=c.joseGain2=vol;std::cout<<"full,"<<group<<','<<shared<<','<<vol<<','<<in<<','<<f;print(measure(c,f,in,true));}}
 if(group==6||group==7){for(int model:{0,1,2})for(int enable:{0,1})for(double pos:{0.,.25,.5,.75,1.})for(double f:{100.,1000.,4000.}){auto c=vintage();c.eco=group==7;c.vintage.enabled=model==2;c.joseArchitecture=model==1?JoseArchitecture::HBE:JoseArchitecture::Stock;c.gain=.8;c.joseGain2=.7;c.ppimv=enable;c.ppimvLevel=pos;std::cout<<"ppimv,"<<group<<','<<model<<','<<enable<<','<<pos<<','<<f;print(measure(c,f,.15,true));}}
}
