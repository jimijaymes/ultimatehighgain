#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
using namespace uhg;
int main(){
 std::cout<<std::setprecision(12)<<"path,gain,hz,input_v,fund,phase_deg,thd_pct\n";
 for(int path:{0,1})for(double gain:{.2,.8})for(int f:{80,100,200,500,1000,2000,4000,8000}) {
 Engine e;auto& c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::CustomHighGain;c.joseEra=JoseEra::Open;c.gain=gain;c.joseGain2=gain;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.joseSAT=true;c.joseStageMode=0;c.linkPower=true;c.reactiveLoad=ReactiveLoad::I;c.joseAdd=false;c.joseBias=ColdBias::Native;c.joseExtraStage=false;e.prepare(48000);
 constexpr double fs=48000,tau=6.283185307179586,v=.001;auto tick=[&](double x){return path?e.processPreampOnly(x):e.process(x);};
 for(int i=0;i<14400;i++)tick(v*sin(tau*f*i/fs)/5.493063);
 double A[11]{},B[11]{};for(int i=0;i<4800;i++){double p=tau*f*i/fs,y=tick(v*sin(p)/5.493063);for(int j=1;j<=10&&j*f<24000;j++){A[j]+=y*cos(j*p);B[j]+=y*sin(j*p);}}
 double th=0.;for(int j=2;j<=10;j++)th+=A[j]*A[j]+B[j]*B[j];double mag=hypot(A[1],B[1]);std::cout<<path<<','<<gain<<','<<f<<','<<v<<','<<mag/2400.<<','<<atan2(A[1],B[1])*360/tau<<','<<100*sqrt(th)/mag<<'\n';
 }
}
