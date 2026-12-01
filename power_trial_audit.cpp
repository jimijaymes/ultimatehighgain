#include "Amp.h"
#include <iostream>
#include <cmath>
#include <chrono>
#include <algorithm>
int main(){
std::cout<<"model,trial,full,hz,drive,burst_ms,window,rms,grid1_charge,grid2_charge,supply,screen,bias,seconds\n";
constexpr int fs=48000;
for(int model:{6})for(unsigned trial:{0u,1u,2u,4u,8u,15u})for(bool full:{false,true})for(int hz:{40,80,120,1000})for(double drive:{.2,2.})for(int ms:{20,100,500}){
uhg::Engine e;e.controls.linkPower=false;e.controls.power=static_cast<uhg::PowerModel>(model);e.controls.powerOnly=!full;e.controls.preamp=uhg::PreampModel::Marshall;e.controls.light=true;e.controls.powerTrial=trial;e.prepare(fs);
int burst=ms*fs/1000;int pos=0;
auto window=[&](int n,double amp,int label){double ss=0;auto start=std::chrono::steady_clock::now();for(int i=0;i<n;++i,++pos){double y=e.process(amp*std::sin(6.283185307179586*hz*pos/fs)/5.493063);if(!std::isfinite(y)||!std::isfinite(e.supply)||!std::isfinite(e.screen))return false;ss+=y*y;}if(label>=0)std::cout<<model<<','<<trial<<','<<full<<','<<hz<<','<<drive<<','<<ms<<','<<label<<','<<std::sqrt(ss/n)<<','<<e.grid1.charge<<','<<e.grid2.charge<<','<<e.supply<<','<<e.screen<<','<<e.bias<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';return true;};
if(!window(fs,0,-1)||!window(fs/5,.01,0)||!window(burst,drive,1)||!window(fs/40,.01,2)||!window(fs/40,.01,3)||!window(fs/10,.01,4)||!window(fs/2,.01,5))return 2;
}}
