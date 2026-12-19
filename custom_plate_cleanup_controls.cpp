#define UHG_ISOLATION
#include "MixedRate.h"
#include <iostream>
#include <iomanip>
#include <cstring>
using namespace uhg;
void set(Controls& c){
 c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::CustomHighGain;c.joseEra=JoseEra::Open;c.gain=.8;c.joseGain2=.8;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.joseSAT=true;c.joseStageMode=0;c.linkPower=true;c.reactiveLoad=ReactiveLoad::I;c.joseAdd=false;c.joseBias=ColdBias::Native;c.joseBypass=CathodeBypass::Native;c.joseExtraStage=false;
}
void change(Controls& c,int k){
 c.joseEra=JoseEra(k%6);c.coldBias=c.joseBias=ColdBias(k%7);c.coldBypass=c.joseBypass=CathodeBypass(k%5);
 c.joseAdd=k%2;c.joseExtraStage=k%3;c.joseStageMode=k%5-1;c.joseCoupledClip=k%2;c.josePostEQ=k%2;c.joseSAT=k%2;c.volume=.37;c.kongHybrid=k%2;c.kongTight=k%2;c.kongSmooth=k%4;c.kongSlope=k%3;c.eqShift=k%2;c.kongLowHT=k%2;c.kongCrunch=k%2;c.kongTitan=k%2;c.kongTrim=.33;
}
template<class E>bool check(int path,int os){
 E a,b;set(a.controls);set(b.controls);a.oversampling=b.oversampling=os;a.prepare(48000);b.prepare(48000);
 double diff=0.,peak=0.;for(int k=0;k<32000;k++){if(k%320==0)change(b.controls,k/320);
 double x=.12*sin(k*.1308996939)/5.493063+.06*sin(k*.01308996939)/5.493063;
 const double y=path?a.processPreampOnly(x):a.process(x),z=path?b.processPreampOnly(x):b.process(x);if(!std::isfinite(y)||!std::isfinite(z))return false;diff=std::max(diff,std::abs(y-z));peak=std::max(peak,std::abs(y));}
 std::cout<<path<<','<<os<<" diff="<<diff<<" peak="<<peak<<"\n";return diff==0.;
}
int main(){
 bool good=true;
 for(int path:{0,1})for(int os:{1,2}){good&=check<Engine>(path,os);good&=check<LightEngine>(path,os);}
 processing::Split<Engine> a,b;set(a.pre.controls);set(b.pre.controls);a.power.controls=a.pre.controls;b.power.controls=b.pre.controls;a.prepare(48000,8,2,false);b.prepare(48000,8,2,false);
 double diff=0,peak=0;for(int k=0;k<12000;k++){if(k%120==0){change(b.pre.controls,k/120);b.power.controls=b.pre.controls;}
 double x=.12*sin(k*.1308996939)/5.493063;double va[16]{},vb[16]{};a.first(x,va);b.first(x,vb);double y=a.second(va),z=b.second(vb);diff=std::max(diff,std::abs(y-z));peak=std::max(peak,std::abs(y));good&=std::isfinite(y)&&std::isfinite(z);}
 std::cout<<"split diff="<<diff<<" peak="<<peak<<"\n";good&=diff==0.;
 Engine e;set(e.controls);e.controls.master=0;e.prepare(48000);double mute=0;for(int k=0;k<10000;k++)mute=std::max(mute,std::abs(e.processPreampOnly(.05*sin(.13*k))));std::cout<<"master zero peak="<<mute<<"\n";good&=mute==0.;
 return !good;
}
