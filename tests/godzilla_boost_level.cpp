#define UHG_ISOLATION
#include "Amp.h"
#include <cmath>
#include <iostream>
#include <array>
#include <cstdlib>
using namespace uhg;
constexpr double tau=6.283185307179586;
struct Meter{double sum=0,dc=0;std::array<double,5> re{},im{};void add(double v,int i,double f){sum+=v*v;dc+=v;for(int k=0;k<5;++k){double t=tau*f*(k+1)*i/48000;re[k]+=v*cos(t);im[k]+=v*sin(t);}}void print(int n){double h[5],thd=0;for(int k=0;k<5;++k){h[k]=2*hypot(re[k],im[k])/n;if(k)thd+=h[k]*h[k];}std::cout<<','<<sqrt(std::max(0.,sum/n-dc*dc/n/n))<<','<<100*sqrt(thd)/std::max(h[0],1e-12);for(double v:h)std::cout<<','<<v;}};
int main(int argc,char**argv){int mode=atoi(argv[1]),pad=atoi(argv[2]);bool smoke=argc>3;
for(int smooth:{0,1,2})for(double gain:{.25,.5,.75,1.})for(double gain2:{.25,.5,.75,1.})for(double input:{.01,.15})for(double f:{100.,1000.,4000.})for(double trim:{.5})for(bool cold:{false,true})for(double level:{.5,1.}){
if(!(pad&4)&&level!=1.)continue;
if(smoke&&(smooth||gain!=.5||gain2!=.5||input!=.01||f!=1000.||cold||level!=1.))continue;
Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=mode==2?3:mode;c.joseExtraStage=true;c.mildBoostTrial=pad;c.boostLevelTrial=level;c.joseAdd=cold;c.kongSmooth=smooth;c.gain=gain;c.joseGain2=gain2;c.brightMode=10;c.kongBright2=10;c.master=.25;c.bass=c.mid=c.treble=c.presence=.5;c.joseEra=JoseEra::Open;c.kongTrim=trim;e.oversampling=2;e.prepare(48000);
Meter grid,plate,downstream,pre,out;std::array<Meter,4> stageGrid,stagePlate;constexpr int S=12000,N=4800;int boost=mode==2?2:1;
for(int i=0;i<S+N;++i){double y=e.process(input/5.493063*sin(tau*f*i/48000));if(!std::isfinite(y))return 2;if(i>=S){for(int j=0;j<(mode==0?3:4);++j){stageGrid[j].add(e.preamp.stages[j].gridHistory,i,f);stagePlate[j].add(e.preamp.stages[j].lastCurrent*100000.,i,f);}grid.add(e.preamp.stages[boost].gridHistory,i,f);plate.add(e.preamp.stages[boost].lastCurrent*100000.,i,f);downstream.add(e.preamp.stages[boost+1].gridHistory,i,f);pre.add(e.auditPreampVolts,i,f);out.add(y,i,f);}}
std::cout<<mode<<','<<pad<<','<<smooth<<','<<gain<<','<<gain2<<','<<input<<','<<f;grid.print(N);plate.print(N);downstream.print(N);pre.print(N);out.print(N);std::cout<<','<<trim<<','<<cold<<','<<level;for(int j=0;j<4;++j){stageGrid[j].print(N);stagePlate[j].print(N);}std::cout<<std::endl;
}}