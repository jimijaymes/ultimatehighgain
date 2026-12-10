#include "Amp.h"
#include <iostream>
#include <cmath>
#include <algorithm>
using namespace uhg;
int main(){
std::cout<<"cc,ck,plate,mode,cold,extra,g1,g2,hz,drive,stage,rms,fund,thd,h2,h3,h4,h5,gridRms,cathMean\n";
for(int mode:{0,1,2})for(bool cold:{false,true})for(bool extra:{false,true})for(double plate:{330e3,220e3,150e3,100e3})for(double cc:{470e-12,1e-9,2.2e-9})for(double ck:{100e-9,220e-9,330e-9,680e-9}){
if((mode==0||!extra)&&(cc!=2.2e-9||ck!=680e-9))continue;
if(plate!=330e3&&plate!=150e3)continue;
godzillaExtraCc=cc;godzillaExtraCk=ck;
if((mode==0||!extra)&&plate!=330e3)continue;godzillaBoostPlateTrial=plate;
godzillaPositionTrial=mode!=0;godzillaEarlyGain2=mode==2;
for(int a:{5,10})for(int b:{1,5,10})for(double hz:{100.,400.,1000.,3000.})for(double drive:{.00035,.035}){
Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=static_cast<JoseEra>(0);c.joseStageMode=extra?1:0;c.joseExtraStage=false;c.joseAdd=cold;c.joseSAT=true;c.kongTrim=.6;c.kongBright2=0;c.kongSmooth=false;c.kongTight=false;c.brightMode=10;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.gain=a/10.;c.joseGain2=b/10.;
Engine e;e.controls=c;e.prepare(48000);double sum[5]{},sq[5]{},gs[5]{},cs[5]{},hs[5][5]{},hc[5][5]{};
for(int n=0;n<14400;n++){double t=6.283185307179586*hz*n/48000.;double y=e.process(drive*sin(t));if(n<9600)continue;for(int j=0;j<5;j++){if(j==3&&!extra)continue; auto &s=mode==0&&extra?(j==0?e.preamp.frontBoost:e.preamp.stages[std::max(0,j-1)]):e.preamp.stages[std::min(3,j)];double v=j==4?y:s.plateFiltered;sum[j]+=v;sq[j]+=v*v;gs[j]+=s.gridHistory*s.gridHistory;cs[j]+=s.cath;for(int h=0;h<5;h++){hs[j][h]+=v*sin((h+1)*t);hc[j][h]+=v*cos((h+1)*t);}}}
for(int j=0;j<5;j++){if(j==3&&!extra)continue;double rms=sqrt(std::max(0.,sq[j]/4800.-pow(sum[j]/4800.,2))),fund=sqrt(2*(hs[j][0]*hs[j][0]+hc[j][0]*hc[j][0]))/4800.;std::cout<<cc<<","<<ck<<","<<plate<<","<<mode<<","<<cold<<","<<extra<<","<<a<<","<<b<<","<<hz<<","<<drive<<","<<j<<","<<rms<<","<<fund<<","<<sqrt(std::max(0.,rms*rms-fund*fund))/std::max(fund,1e-12);for(int h=1;h<5;h++)std::cout<<","<<sqrt(2*(hs[j][h]*hs[j][h]+hc[j][h]*hc[j][h]))/4800.;std::cout<<","<<sqrt(gs[j]/4800.)<<","<<cs[j]/4800.<<"\n";}
}}}
