#include "Amp.h"
#include <iostream>
#include <cmath>
#include <algorithm>
using namespace uhg;
int main(){
std::cout<<"variant,cc,ck,plate,mode,cold,extra,g1,g2,hz,drive,stage,rms,fund,thd,h2,h3,h4,h5,gridRms,cathMean\n";
for(int mode:{1,2})for(bool cold:{false,true})for(bool extra:{false,true})for(int variant=0;variant<11;++variant){
if((extra&&mode!=2)||(!extra&&mode!=1))continue;
if((cold||!extra)&&variant!=0)continue;
double plate=150e3,cc=1e-9,ck=220e-9;
godzillaPositionTrial=true;godzillaEarlyGain2=extra;godzillaBoostPlateTrial=plate;godzillaExtraCc=cc;godzillaExtraCk=ck;
warmBoostCk=variant==1?100e-9:variant==2?330e-9:variant==3?680e-9:0.;
warmBoostCc=variant==4?470e-12:variant==5?1e-9:variant==6?1.5e-9:0.;
warmBoostRk=variant==7?3900.:variant==8?4700.:0.;
warmBoostPeaker=variant==9?680e-12:variant==10?1e-9:0.;
for(int a:{5,10})for(int b:{1,5,10})for(double hz:{100.,400.,1000.,3000.})for(double drive:{.00035,.035}){
Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=static_cast<JoseEra>(0);c.joseStageMode=extra?1:0;c.joseExtraStage=false;c.joseAdd=cold;c.joseSAT=true;c.kongTrim=.6;c.kongBright2=0;c.kongSmooth=false;c.kongTight=false;c.brightMode=10;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.gain=a/10.;c.joseGain2=b/10.;
Engine e;e.controls=c;e.prepare(48000);double sum[5]{},sq[5]{},gs[5]{},cs[5]{},hs[5][5]{},hc[5][5]{};
for(int n=0;n<14400;n++){double t=6.283185307179586*hz*n/48000.;double y=e.process(drive*sin(t));if(n<9600)continue;for(int j=0;j<5;j++){if(j==3&&!extra)continue; auto &s=mode==0&&extra?(j==0?e.preamp.frontBoost:e.preamp.stages[std::max(0,j-1)]):e.preamp.stages[std::min(3,j)];double v=j==4?y:s.plateFiltered;sum[j]+=v;sq[j]+=v*v;gs[j]+=s.gridHistory*s.gridHistory;cs[j]+=s.cath;for(int h=0;h<5;h++){hs[j][h]+=v*sin((h+1)*t);hc[j][h]+=v*cos((h+1)*t);}}}
for(int j=0;j<5;j++){if(j==3&&!extra)continue;double rms=sqrt(std::max(0.,sq[j]/4800.-pow(sum[j]/4800.,2))),fund=sqrt(2*(hs[j][0]*hs[j][0]+hc[j][0]*hc[j][0]))/4800.;std::cout<<variant<<","<<cc<<","<<ck<<","<<plate<<","<<mode<<","<<cold<<","<<extra<<","<<a<<","<<b<<","<<hz<<","<<drive<<","<<j<<","<<rms<<","<<fund<<","<<sqrt(std::max(0.,rms*rms-fund*fund))/std::max(fund,1e-12);for(int h=1;h<5;h++)std::cout<<","<<sqrt(2*(hs[j][h]*hs[j][h]+hc[j][h]*hc[j][h]))/4800.;std::cout<<","<<sqrt(gs[j]/4800.)<<","<<cs[j]/4800.<<"\n";}
}}}
