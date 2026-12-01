#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <cstdlib>
int main(int argc,char**argv){
int model=argc>1?std::atoi(argv[1]):6;
std::cout<<"model,trial,full,light,rate,hz,drive,burst_ms,window,cycles,rms,dc,fund,thd,grid1_min,grid1_max,grid2_min,grid2_max,charge1,charge2,supply,screen,bias,pi_supply,seconds,finite\n";
constexpr double tau=6.283185307179586;
for(unsigned trial:{0u,1u,2u,4u,8u,15u})for(bool full:{false,true})for(bool light:{true,false})for(int fs:{48000,96000})for(int hz:{40,80,120,400,1000,4000})for(double drive:{.2,2.,8.,24.})for(int ms:{20,100,500}){
if(fs==96000&&(hz!=1000||ms!=100||drive!=8.))continue;
if(!light&&(hz!=80&&hz!=1000||ms!=100||drive!=8.))continue;
uhg::Engine e;e.controls.linkPower=false;e.controls.power=static_cast<uhg::PowerModel>(model);e.controls.powerOnly=!full;e.controls.preamp=uhg::PreampModel::Marshall;e.controls.light=light;e.controls.powerTrial=trial;e.prepare(fs);
int pos=0;bool valid=true;
auto window=[&](int n,double amp,int label){double ss=0,sum=0,re[11]={},im[11]={},lo1=1e9,hi1=-1e9,lo2=1e9,hi2=-1e9;auto start=std::chrono::steady_clock::now();int count=0;
for(int i=0;i<n;++i,++pos){double ph=tau*hz*pos/fs;double y=e.process(amp*std::sin(ph)/5.493063);if(!std::isfinite(y)||!std::isfinite(e.supply)||!std::isfinite(e.screen)){valid=false;break;}++count;ss+=y*y;sum+=y;lo1=std::min(lo1,e.testGrid1);hi1=std::max(hi1,e.testGrid1);lo2=std::min(lo2,e.testGrid2);hi2=std::max(hi2,e.testGrid2);if(label>=0)for(int h=1;h<=10&&h*hz<fs/2;++h){re[h]+=y*std::cos(h*ph);im[h]+=y*std::sin(h*ph);}}
double den=std::max(1,count),fund=std::hypot(re[1],im[1]),harm=0;for(int h=2;h<=10;++h)harm+=re[h]*re[h]+im[h]*im[h];
if(label>=0||!valid)std::cout<<model<<','<<trial<<','<<full<<','<<light<<','<<fs<<','<<hz<<','<<drive<<','<<ms<<','<<label<<','<<double(count)*hz/fs<<','<<std::sqrt(ss/den)<<','<<sum/den<<','<<2*fund/den<<','<<std::sqrt(harm)/std::max(1e-15,fund)<<','<<lo1<<','<<hi1<<','<<lo2<<','<<hi2<<','<<e.grid1.charge<<','<<e.grid2.charge<<','<<e.supply<<','<<e.screen<<','<<e.bias<<','<<e.piSupplyNode<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<','<<valid<<'\n';};
int cycle=fs/hz;window(fs,0,-1);if(!valid)continue;window(cycle*20,.01,0);if(!valid)continue;window(ms*fs/1000,drive,1);if(!valid)continue;for(int k=0;k<8&&valid;++k)window(cycle,.01,2+k);if(valid)window(cycle*20,.01,10);if(valid)window(cycle*40,.01,11);
}}
