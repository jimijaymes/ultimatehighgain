#define UHG_ISOLATION
#include "Amp.h"
#include <cmath>
#include <iostream>
#include <array>
#include <cstdlib>
using namespace uhg;
constexpr double tau=6.283185307179586;
int main(int argc,char**argv){int group=atoi(argv[1]);bool smoke=argc>2;
for(double ht:{400.,430.,450.,470.,490.,510.})for(double offset:{-40.,0.,20.,40.,60.})for(double source:{0.,.5,1.})for(int follower:{0,1}){
if(group==0&&(offset!=0||source!=1||follower))continue;
if(group==1&&(ht!=470||source!=1||follower))continue;
if(group==2&&(ht!=470||offset!=0))continue;
if(group==3&&(ht!=450||offset!=20))continue;
if(smoke&&(ht!=470||offset!=0||source!=1||follower))continue;
for(double gain:{.5,.8})for(double input:{.02,.15})for(double f:{100.,200.,400.,600.,800.,1000.,2000.}){
if(smoke&&(gain!=.8||input!=.15||f!=400.))continue;
Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;c.joseExtraStage=false;c.joseEra=JoseEra::Open;c.joseStageMode=0;c.stockHT=1;c.barkHT=ht;c.barkPreOffset=offset;c.barkSource=source;c.barkLegacyFollower=follower;c.gain=gain;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.volume=1.;c.brightMode=8;e.oversampling=2;e.prepare(48000);
double pre=0,out=0,B=0,pr=0,rail=0,early=0,late=0,pk=0;std::array<double,5> re{},im{};constexpr int S=24000,N=4800;
for(int i=0;i<S+N;++i){double y=e.process(input/5.493063*sin(tau*f*i/48000));if(!std::isfinite(y)||!std::isfinite(e.auditPreampVolts))return 2;if(i>=S){pre+=e.auditPreampVolts*e.auditPreampVolts;out+=y*y;B+=e.supply;pr+=e.piSupplyNode;rail+=e.preampSupply();early+=e.preamp.hbeRail;late+=e.preamp.hbeDriverRail;pk=std::max(pk,std::abs(y));for(int k=0;k<5;++k){double t=tau*f*(k+1)*i/48000;re[k]+=y*cos(t);im[k]+=y*sin(t);}}}
double h[5],thd=0;for(int k=0;k<5;++k){h[k]=2*hypot(re[k],im[k])/N;if(k)thd+=h[k]*h[k];}
std::cout<<group<<','<<ht<<','<<offset<<','<<source<<','<<follower<<','<<gain<<','<<input<<','<<f<<','<<sqrt(pre/N)<<','<<sqrt(out/N)<<','<<pk<<','<<100*sqrt(thd)/std::max(h[0],1e-12)<<','<<B/N<<','<<pr/N<<','<<rail/N<<','<<early/N<<','<<late/N<<std::endl;
}}
}