#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <cmath>
#include <iomanip>
using namespace uhg;
constexpr double fs=48000,tau=6.283185307179586;
void run(int model,double gain,double level,double edge,double drive,int hz,bool full,bool clean,bool rect){
 Engine e;auto& c=e.controls;
 c.preamp=PreampModel::BritishGold;
 c.joseArchitecture=BritishGoldArchitecture::Godzilla;
 c.gain=.5;c.joseGain2=1.;
 c.kongTight=false;c.joseStageMode=model;c.joseExtraStage=model!=0;c.kongBoostLevel=.7;c.brightMode=0;c.kongBright2=0;c.kongSmooth=0;c.joseEra=JoseEra::Open;c.joseAdd=false;
 c.master=.25;c.bass=c.mid=c.treble=c.presence=.5;c.benchResistive=true;e.prepare(fs);
 auto sample=[&](double x){return full?e.process(x):e.processPreampOnly(x);};
 for(int i=0;i<24000;++i)sample(drive*sin(tau*hz*i/fs)/5.493063);
 double re[11]{},im[11]{},ss=0,sum=0;bool finite=true;constexpr int n=9600;
 for(int i=0;i<n;++i){double ph=tau*hz*i/fs,y=sample(drive*sin(ph)/5.493063);finite&=std::isfinite(y);ss+=y*y;sum+=y;for(int h=1;h<=10;++h)if(h*hz<fs/2){re[h]+=y*cos(h*ph);im[h]+=y*sin(h*ph);}}
 double fund=hypot(re[1],im[1]),dist=0;for(int h=2;h<=10;++h)dist+=re[h]*re[h]+im[h]*im[h];
 std::cout<<model<<','<<full<<','<<clean<<','<<rect<<','<<gain<<','<<level<<','<<edge<<','<<drive<<','<<hz<<','<<sqrt(std::max(0.,ss/n-sum*sum/n/n))<<','<<2*fund/n<<','<<sqrt(dist)/std::max(1e-15,fund)<<','<<finite;
 for(int h=2;h<=10;++h)std::cout<<','<<hypot(re[h],im[h])/std::max(1e-15,fund);
 std::cout<<'\n';
}
int main(){std::cout<<std::setprecision(9)<<"model,full,clean,rect,gain,level,edge,inputV,hz,rms,fund,thd,finite,H2,H3,H4,H5,H6,H7,H8,H9,H10,upstream,rail0,rail1,rail2,k0,i0,k1,i1,k2,i2,k3,i3,k4,i4\n";
for(int m=0;m<3;++m)for(bool full:{false,true})for(double d:{.001,.025,.1})for(int hz:{50,80,100,200,400,500,800,1000,1600,2000,2500,4000,6000,8000,10000})run(m,.5,.5,.5,d,hz,full,false,false);
}
