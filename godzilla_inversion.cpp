#include "Amp.h"
#include <iostream>
#include <cmath>
#include <algorithm>
using namespace uhg;
int main(){
std::cout<<"pad,cold,extra,g1,g2,hz,drive,signal,stage,outputRms,inputRms,wiperRms,gridRms,gridMean,cathMean,couplingMean,railMean,plateMean,plateMin,plateMax,conductionFraction\n";
for(int pad:{0,1,2})for(bool cold:{false,true})for(bool extra:{false,true})for(int a:{3,5,10})for(int b:{1,3,5,10})for(double hz:{100.,400.,1000.})for(double drive:{.035,.12})for(int signal:{0,1}){
if(!extra&&pad!=0)continue;
inversionPad=pad; Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=static_cast<JoseEra>(0);c.joseStageMode=extra?1:0;c.joseExtraStage=false;c.joseAdd=cold;c.joseSAT=true;c.kongTrim=.6;c.kongBright2=0;c.kongSmooth=false;c.kongTight=false;c.brightMode=10;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.gain=a/10.;c.joseGain2=b/10.;
Engine e;e.controls=c;e.prepare(48000);
double sum[4][10]{},lo[4]={1e9,1e9,1e9,1e9},hi[4]={-1e9,-1e9,-1e9,-1e9},ys=0,yq=0;int count=0;
for(int n=0;n<24000;n++){double t=n/48000.,ph=6.283185307179586*hz*t;double x=drive*(signal?std::exp(-5*std::fmod(t,.125))*(.75*sin(ph)+.25*sin(2.01*ph)):sin(ph));double y=e.process(x);if(n<12000)continue;count++;ys+=y;yq+=y*y;
for(int j=extra?0:1;j<4;j++){auto &s=j==0?e.preamp.frontBoost:e.preamp.stages[j-1];double plate=s.auditSupply-s.lastCurrent*(j==0?100e3:j==1?330e3:100e3);double v[]={s.auditInput*s.auditInput,s.auditWiper*s.auditWiper,s.gridHistory*s.gridHistory,s.gridHistory,s.cath,s.coupling,s.auditSupply,plate,double(s.gridHistory>s.cath+.5)};for(int k=0;k<9;k++)sum[j][k]+=v[k];lo[j]=std::min(lo[j],plate);hi[j]=std::max(hi[j],plate);}}
for(int j=extra?0:1;j<4;j++){std::cout<<pad<<","<<cold<<","<<extra<<","<<a<<","<<b<<","<<hz<<","<<drive<<","<<signal<<","<<j<<","<<sqrt(std::max(0.,yq/count-ys*ys/count/count));for(int k=0;k<8;k++)std::cout<<","<<(k<3?sqrt(sum[j][k]/count):sum[j][k]/count);std::cout<<","<<lo[j]<<","<<hi[j]<<","<<sum[j][8]/count<<"\n";}
}}
