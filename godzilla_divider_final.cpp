#include "Amp.h"
#include <iostream>
#include <cmath>
#include <algorithm>
using namespace uhg;
int main(){
std::cout<<"series,grid,cap,cold,extra,g1,g2,hz,drive,stage,rms,fund,thd,h2,h3,h4,h5,gridRms,cathMean\n";
for(bool cold:{false,true})for(bool extra:{false,true})for(double series:{470e3,680e3,1e6,400e3,350e3,300e3,250e3})for(double grid:{213e3,100e3,150e3,220e3,470e3,1e6})for(double cap:{1e-9,2.2e-9,4.7e-9}){
if(cold||!extra){if(series!=1e6||grid!=1e6||cap!=2.2e-9)continue;}else if(!((series==470e3&&(grid==213e3||grid==100e3||grid==150e3))||(series==680e3&&grid==220e3)||(series==1e6&&grid==1e6)||(series<=400e3&&grid==220e3* (500e3-series)/(220e3+500e3-series)))){if(!(series<=400e3&&grid==150e3))continue;}
trialSeries=series;trialGrid=grid;trialCap=cap;
for(int a:{3,5,10})for(int b:{1,3,5,7,10})for(double hz:{100.,400.,1000.,3000.})for(double drive:{.035,.12}){
Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=static_cast<JoseEra>(0);c.joseStageMode=extra?1:0;c.joseExtraStage=false;c.joseAdd=cold;c.joseSAT=true;c.kongTrim=.6;c.kongBright2=0;c.kongSmooth=false;c.kongTight=false;c.brightMode=10;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.gain=a/10.;c.joseGain2=b/10.;
Engine e;e.controls=c;e.prepare(48000);double sum[5]{},sq[5]{},gs[5]{},cs[5]{},hs[5][5]{},hc[5][5]{};
for(int n=0;n<14400;n++){double t=6.283185307179586*hz*n/48000.;double y=e.process(drive*sin(t));if(n<9600)continue;for(int j=extra?0:1;j<5;j++){auto &s=j==0?e.preamp.frontBoost:e.preamp.stages[std::min(2,j-1)];double v=j==4?y:s.plateFiltered;sum[j]+=v;sq[j]+=v*v;gs[j]+=s.gridHistory*s.gridHistory;cs[j]+=s.cath;for(int h=0;h<5;h++){hs[j][h]+=v*sin((h+1)*t);hc[j][h]+=v*cos((h+1)*t);}}}
for(int j=extra?0:1;j<5;j++){double rms=sqrt(std::max(0.,sq[j]/4800.-pow(sum[j]/4800.,2))),fund=sqrt(2*(hs[j][0]*hs[j][0]+hc[j][0]*hc[j][0]))/4800.;std::cout<<series<<","<<grid<<","<<cap<<","<<cold<<","<<extra<<","<<a<<","<<b<<","<<hz<<","<<drive<<","<<j<<","<<rms<<","<<fund<<","<<sqrt(std::max(0.,rms*rms-fund*fund))/std::max(fund,1e-12);for(int h=1;h<5;h++)std::cout<<","<<sqrt(2*(hs[j][h]*hs[j][h]+hc[j][h]*hc[j][h]))/4800.;std::cout<<","<<sqrt(gs[j]/4800.)<<","<<cs[j]/4800.<<"\n";}
}}}
