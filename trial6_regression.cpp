#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <chrono>
#include <cstdlib>
using namespace uhg;
int main(int argc,char**argv){
int m=atoi(argv[1]),fs=atoi(argv[2]); const double tau=6.283185307179586;
std::cout<<std::setprecision(12)<<"model,rate,stage,load,setting,spongy,tube_rect,stim,drive,burst_ms,sample,input,output,pi1,pi2,grid1,grid2,charge1,charge2,bias,cath,supply,screen,plate1,plate2,primary_residual,screen_residual,feedback_calls,exhausted,ns,finite\n";
for(int stage:{0,1})for(int load:{0,1})for(int setting:{0,1,2})for(int supplyMode:{0,1,2})for(int stim=0;stim<8;++stim){
if(fs==96000&&(stim<5||setting!=1||load!=0||supplyMode!=0))continue;
if(supplyMode && (m!=2&&m!=3))continue;
if((setting!=1||supplyMode!=0)&&stim!=1&&stim!=4)continue;
for(double drive: (stim==0?std::vector<double>{0.}:std::vector<double>{.01,.1,1.,8.,32.})){
if(stage==0&&drive>1.)continue;
for(int burst: (stim==1?std::vector<int>{20,100,500,2000}:std::vector<int>{100})){
Engine e;auto& c=e.controls;c.linkPower=false;c.power=static_cast<PowerModel>(m==10?8:m);c.ac50Modern=m==10;c.preamp=PreampModel::Marshall;c.powerOnly=stage==1;c.benchDirect=stage==1;c.benchResistive=load==1;c.light=true;c.master=.5;c.gain=.5;c.presence=c.resonance=setting*.5;c.spongy=supplyMode==1;c.tubeRect=supplyMode==2;e.prepare(fs);
for(int i=0;i<fs/4;++i)e.process(0.);
int n=fs*(1250+burst)/1000;for(int i=0;i<n;++i){double t=double(i)/fs,amp=stim==0?0.:t<.15?drive*.01:t<.15+burst*.001?drive:t<1.15+burst*.001?drive*.01:0.;
double f1[]={1000,80,82,82,110,1000,4000,8000},f2[]={0,0,110,330,1000,1200,5000,0};double x=amp*(f2[stim]?(.5*sin(tau*f1[stim]*t)+.5*sin(tau*f2[stim]*t)):sin(tau*f1[stim]*t))/5.493063;
auto calls=e.auditFeedbackCalls,ex=e.auditFeedbackExhausted;auto t0=std::chrono::steady_clock::now();double y=e.process(x);auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t0).count();
bool ok=std::isfinite(y)&&std::isfinite(e.fb)&&std::isfinite(e.testGrid1)&&std::isfinite(e.testGrid2);
std::cout<<m<<','<<fs<<','<<stage<<','<<load<<','<<setting<<','<<c.spongy<<','<<c.tubeRect<<','<<stim<<','<<drive<<','<<burst<<','<<i<<','<<x<<','<<y<<','<<e.auditPiA<<','<<e.auditPiB<<','<<e.testGrid1<<','<<e.testGrid2<<','<<e.grid1.charge<<','<<e.grid2.charge<<','<<e.bias<<','<<e.cathodeV<<','<<e.supply<<','<<e.screen<<','<<e.measuredPlate1<<','<<e.measuredPlate2<<','<<e.testPrimaryResidual<<','<<e.testScreenResidual<<','<<e.auditFeedbackCalls-calls<<','<<e.auditFeedbackExhausted-ex<<','<<ns<<','<<ok<<'\n';if(!ok)break;
}}}}
}
