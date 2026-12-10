#include "Amp.h"
#include <iostream>
#include <cmath>
#include <algorithm>
using namespace uhg;
int main(){
std::cout<<"cold,extra,ck,cc,gain1,gain2,hz,stage,rms,fund,thd,gridRms,h2,h3,h4,h5\n";
for(bool cold:{false,true})for(bool extra:{false,true})for(double ck:{1e-6,330e-9,100e-9})for(double cc:{2.2e-9,1e-9,4.7e-9}){
if(cold&&(ck!=1e-6||cc!=2.2e-9))continue;
warmTrialCk=ck;warmTrialCc=cc;
for(int a:{3,5,7,10})for(int b:{1,3,5,7,10})for(double hz:{100.,200.,400.,700.,1000.,3000.}){
Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=static_cast<JoseEra>(0);c.joseStageMode=0;c.joseExtraStage=false;if(extra)c.joseStageMode=1;c.joseAdd=cold;c.joseSAT=true;c.kongTrim=.6;c.kongBright2=0;c.kongSmooth=false;c.kongTight=false;c.brightMode=10;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.gain=a/10.;c.joseGain2=b/10.;
Engine e;e.controls=c;e.prepare(48000);double sum[5]{},sq[5]{},gs[5]{},gq[5]{},hs[5][5]{},hc[5][5]{};
for(int n=0;n<14400;n++){double t=6.283185307179586*hz*n/48000.;double y=e.process(.035*sin(t));if(n<9600)continue;for(int j=0;j<5;j++){double v=j==4?y:e.preamp.auditPlate[j],g=j==4?0.:e.preamp.auditGrid[j];sum[j]+=v;sq[j]+=v*v;gs[j]+=g;gq[j]+=g*g;for(int h=0;h<5;h++){hs[j][h]+=v*sin((h+1)*t);hc[j][h]+=v*cos((h+1)*t);}}}
for(int j=extra?0:1;j<5;j++){double rms=sqrt(std::max(0.,sq[j]/4800.-pow(sum[j]/4800.,2))),fund=sqrt(2*(hs[j][0]*hs[j][0]+hc[j][0]*hc[j][0]))/4800.;std::cout<<cold<<","<<extra<<","<<(cold?0.:ck)<<","<<(cold?22e-9:cc)<<","<<a<<","<<b<<","<<hz<<","<<j<<","<<rms<<","<<fund<<","<<sqrt(std::max(0.,rms*rms-fund*fund))/std::max(fund,1e-12)<<","<<sqrt(std::max(0.,gq[j]/4800.-pow(gs[j]/4800.,2)));for(int h=1;h<5;h++)std::cout<<","<<sqrt(2*(hs[j][h]*hs[j][h]+hc[j][h]*hc[j][h]))/4800.;std::cout<<"\n";}
}}}
