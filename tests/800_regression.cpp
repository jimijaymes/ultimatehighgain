#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <array>
#include <cmath>
#include <cstdlib>
using namespace uhg;
constexpr double tau=6.283185307179586;
template<class C> auto ht(C& c,int v,int)->decltype(c.stockHT=0,void()){c.stockHT=v<0?1:v;}
template<class C> void ht(C&,int,long){}
struct Stats{double sum=0,dc=0,peak=0;std::array<double,10> re{},im{};void add(double y,int i,double f){sum+=y*y;dc+=y;peak=std::max(peak,std::abs(y));for(int k=0;k<10&&f*(k+1)<24000;++k){double a=tau*f*(k+1)*i/48000.;re[k]+=y*cos(a);im[k]+=y*sin(a);}}void print(int n){double h[10],s=0;for(int k=0;k<10;++k){h[k]=2*hypot(re[k],im[k])/n;if(k)s+=h[k]*h[k];}std::cout<<','<<sqrt(std::max(0.,sum/n-dc*dc/n/n))<<','<<peak<<','<<100*sqrt(s)/std::max(h[0],1e-12);for(double x:h)std::cout<<','<<x;}};
int main(int argc,char**argv){int group=atoi(argv[1]),rail=atoi(argv[2]);bool smoke=argc>3;std::cout<<std::setprecision(10);
for(int eco:{0,1})for(double gain:{.5,.8,1.})for(double master:{.25,.4,.7})for(double input:{.005,.05,.15,.35})for(double f:{80.,100.,200.,400.,1000.,2000.,4000.,8000.}){
if(smoke&&(eco||gain!=.8||master!=.4||input!=.15||f!=1000.))continue;
if(!smoke&&group==0&&(master!=.4||eco))continue;
if(!smoke&&group==1&&(gain!=.8||f!=1000.))continue;
if(!smoke&&group==2&&(gain!=.8||master!=.4||f!=1000.||input!=.15))continue;
Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;c.joseExtraStage=false;c.joseEra=JoseEra::Open;c.joseAdd=false;c.joseStageMode=0;c.gain=gain;c.master=master;c.bass=c.mid=c.treble=c.presence=.5;c.volume=1.;c.brightMode=8;c.eco=eco;c.marshallModern=false;c.autoTube=true;c.linkPower=true;ht(c,rail,0);e.oversampling=2;e.prepare(48000);
Stats pre,pi,out;double B=0,screen=0,pir=0;constexpr int settle=12000,N=4800;for(int i=0;i<settle+N;++i){double x=input/5.493063*sin(tau*f*i/48000.);double y=e.process(x);if(!std::isfinite(y)||!std::isfinite(e.auditPreampVolts))return 3;if(i>=settle){out.add(y,i,f);pre.add(e.auditPreampVolts,i,f);pi.add(e.auditPiA-e.auditPiB,i,f);B+=e.supply;screen+=e.screen;pir+=e.piSupplyNode;}}
std::cout<<group<<','<<rail<<','<<eco<<','<<gain<<','<<master<<','<<input<<','<<f;pre.print(N);pi.print(N);out.print(N);std::cout<<','<<B/N<<','<<screen/N<<','<<pir/N<<std::endl;
}
}