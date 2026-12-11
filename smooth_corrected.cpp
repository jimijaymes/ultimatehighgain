#include "Preamp.h"
#include <iostream>
#include <cmath>
#include <cassert>
using namespace uhg;
int main(){
std::cout<<"boost,cold,bright2,hz,drive,node,rms,fund,thd,series,cap\n";
for(int boost:{0,1})for(int cold:{0,1})for(int bright=0;bright<=10;bright++)for(double hz:{100.,200.,400.,1000.,3000.})for(double drive:{.00035,.035}){
Preamp p;double sq[9]{},ss[9]{},cc[9]{},sum[9]{};
for(int n=0;n<14400;n++){double phase=6.283185307179586*hz*n/48000.;p.kongSmooth=UHG_SMOOTH_MODE!=0;double y=p.process(drive*sin(phase),350.,1./48000.,PreampModel::Jose,.5,.5,.5,.5,JoseEra::Open,false,.5,JoseArchitecture::HBE,ColdBias::Native,CathodeBypass::Native,RectoVoice::EarlyRed,EVHVoice::Blue,false,1.,false,10,.5,true,false,false,false,cold,false,boost, audioPot(.4),false,255,.6,bright);
int last=boost?3:2,target=boost?2:1;if(n==0){if(boost&&UHG_SMOOTH_MODE>=1)assert(p.auditSeries[1]==1.);if(boost&&UHG_SMOOTH_MODE==2){assert(p.auditSeries[target]==1.);assert(p.auditCap[target]==0.);}if(UHG_SMOOTH_MODE==2&&UHG_REMOVE_NETWORK)assert(p.auditSeries[last]==1.);assert(p.auditCap[last]==(!boost&&UHG_SMOOTH_MODE==0?600e-12:0.));if(UHG_SMOOTH_MODE==1||(boost&&UHG_SMOOTH_MODE==0)){assert(p.auditCap[target]==600e-12);assert(p.auditSeries[target]==470000.);assert(p.auditSeries[last]==1.);}if(boost)assert(p.auditCap[1]==(UHG_SMOOTH_MODE>=1?0.:470e-12));}
if(n>=9600){for(int j=0;j<9;j++){if(j<8&&j/2>last)continue;double v=j==8?y:j%2?p.auditPlate[j/2]:p.stages[j/2].gridHistory;sq[j]+=v*v;sum[j]+=v;ss[j]+=v*sin(phase);cc[j]+=v*cos(phase);}}}
for(int j=0;j<9;j++){if(j<8&&j/2>(boost?3:2))continue;double rms=sqrt(std::max(0.,sq[j]/4800.-pow(sum[j]/4800.,2))),f=sqrt(2*(ss[j]*ss[j]+cc[j]*cc[j]))/4800.;std::cout<<boost<<","<<cold<<","<<bright<<","<<hz<<","<<drive<<","<<j<<","<<rms<<","<<f<<","<<sqrt(std::max(0.,rms*rms-f*f))/std::max(f,1e-12)<<","<<(j==8?0:p.auditSeries[j/2])<<","<<(j==8?0:p.auditCap[j/2])<<"\n";}
}}
