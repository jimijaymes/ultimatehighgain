#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <cmath>
#include <iomanip>
using namespace uhg;
constexpr int fs=48000;
constexpr double tau=6.283185307179586;
void run(int model,int rect,double drive,int hz,int burst){
 Engine e;auto& c=e.controls;c.linkPower=false;c.power=model==0?PowerModel::Boutique:model==1?PowerModel::BritishDiamond30:PowerModel::BritishDiamond50;c.powerOnly=true;c.tubeRect=rect!=0;c.rect5V4=rect==2;c.ac50ValveRect=model==2&&rect!=0;c.benchResistive=false;e.prepare(fs);
 for(int i=0;i<96000;++i)e.process(0);
 double idle=e.supply;
 for(int start=0;start<burst+250;start+=5){
 double ss=0,cur=0,lo=e.supply,hi=e.supply,peak=0,screen=0,cath=0;
 for(int j=0;j<240;++j){int i=start*48+j;double x=start<burst?drive*sin(tau*hz*i/fs):0.;double y=e.process(x);ss+=y*y;double ma=(e.measuredPlate1+e.measuredPlate2)*(model==1?2:1)+e.measuredScreen+.008;cur+=ma;peak=std::max(peak,ma);lo=std::min(lo,e.supply);hi=std::max(hi,e.supply);screen+=e.screen;cath+=e.cathodeV;}
 std::cout<<model<<','<<rect<<','<<drive<<','<<hz<<','<<burst<<','<<start+5<<','<<idle<<','<<e.supply<<','<<lo<<','<<hi<<','<<cur/240*1000<<','<<peak*1000<<','<<screen/240<<','<<cath/240<<','<<sqrt(ss/240)<<'\n';
 }
}
int main(){std::cout<<std::setprecision(9)<<"model,rect,drive,hz,burst_ms,time_ms,idle_bplus,end_bplus,min_bplus,max_bplus,mean_current_mA,peak_current_mA,screen_v,cathode_v,rms\n";for(int m=0;m<3;++m)for(int r=0;r<3;++r)for(double d:{.5,2.,4.,8.,16.,32.})for(int hz:{100,1000})for(int ms:{20,100,500})run(m,r,d,hz,ms);}
