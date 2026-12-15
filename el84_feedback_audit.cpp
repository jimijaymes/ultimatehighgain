#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdlib>
int main(int argc,char**argv){
 int id=argc>1?atoi(argv[1]):0;
 int models[]={6,7,0,8};
 constexpr int fs=48000,n=4800; constexpr double tau=6.283185307179586;
 std::cout<<std::setprecision(10)<<"id,nfb_off,load,hz,input,fund_v,thd,watts,gain_db,output_rms,supply,screen,cathode,finite,plate1,plate2,screen_current,bias\n";
 for(int eco:{0,1})for(int load:{0,1})for(int hz:{100,1000})for(double drive:{.025,.05,.1,.2,.4,.8,1.6,3.2,6.4,12.8,25.6}){
 
 uhg::Engine e;auto& c=e.controls;c.linkPower=false;c.power=static_cast<uhg::PowerModel>(models[id]);c.powerOnly=true;c.benchDirect=true;c.eco=false;c.disableFeedback=eco;c.benchResistive=load;c.master=1.;c.presence=.5;c.resonance=.5;c.ac50Hundred=false;c.vintage.enabled=false;c.preamp=uhg::PreampModel::BritishGold;
 e.prepare(fs);
 for(int i=0;i<fs;++i)e.process(drive*sin(tau*hz*i/fs)/5.493063);
 double re[11]={},im[11]={},ss=0,sum=0,out=0;bool finite=true;
 for(int i=0;i<n;++i){double ph=tau*hz*i/fs,y=e.process(drive*sin(ph)/5.493063),v=e.fb;finite=finite&&std::isfinite(v)&&std::isfinite(y);ss+=v*v;sum+=v;out+=y*y;for(int h=1;h<=10;++h){re[h]+=v*cos(h*ph);im[h]+=v*sin(h*ph);}}
 double f=2*hypot(re[1],im[1])/n,harm=0;for(int h=2;h<=10;++h)harm+=re[h]*re[h]+im[h]*im[h];
 std::cout<<id<<','<<eco<<','<<load<<','<<hz<<','<<drive<<','<<f<<','<<2*sqrt(harm)/n/std::max(1e-15,f)<<','<<(load?(ss/n-sum*sum/n/n)/e.circuit.load:-1)<<','<<20*log10(std::max(1e-15,f)/drive)<<','<<sqrt(out/n)<<','<<e.supply<<','<<e.screen<<','<<e.cathodeV<<','<<finite<<','<<e.measuredPlate1<<','<<e.measuredPlate2<<','<<e.measuredScreen<<','<<e.bias<<'\n';
 }}
