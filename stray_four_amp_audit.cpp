#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <cmath>
#include <iomanip>
using namespace uhg;
constexpr double fs=48000,tau=6.283185307179586;
void run(int model,double gain,double level,double edge,double drive,int hz,bool full,bool clean,bool rect){
 Engine e;auto& c=e.controls;
 c.preamp=model<2?PreampModel::BritishDiamond:model==2?PreampModel::BritishGold:PreampModel::AmericanWhite;
 c.ac50.architecture=model==0?4:2;c.joseArchitecture=BritishGoldArchitecture::Godzilla;
 c.gain=clean?0:gain;c.joseGain2=clean?gain:(model==0?0:level);c.ac50.strayLevel=level;c.ac50.strayEdge=edge;
 c.ac50.masterBypass=false;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.tubeRect=rect;c.benchResistive=true;e.prepare(fs);
 auto sample=[&](double x){return full?e.process(x):e.processPreampOnly(x);};
 for(int i=0;i<24000;++i)sample(drive*sin(tau*hz*i/fs)/5.493063);
 double re[11]{},im[11]{},ss=0,sum=0;bool finite=true;constexpr int n=9600;
 for(int i=0;i<n;++i){double ph=tau*hz*i/fs,y=sample(drive*sin(ph)/5.493063);finite&=std::isfinite(y);ss+=y*y;sum+=y;for(int h=1;h<=10;++h)if(h*hz<fs/2){re[h]+=y*cos(h*ph);im[h]+=y*sin(h*ph);}}
 double fund=hypot(re[1],im[1]),dist=0;for(int h=2;h<=10;++h)dist+=re[h]*re[h]+im[h]*im[h];
 std::cout<<model<<','<<full<<','<<clean<<','<<rect<<','<<gain<<','<<level<<','<<edge<<','<<drive<<','<<hz<<','<<sqrt(std::max(0.,ss/n-sum*sum/n/n))<<','<<2*fund/n<<','<<sqrt(dist)/std::max(1e-15,fund)<<','<<finite;
 for(int h=2;h<=10;++h)std::cout<<','<<hypot(re[h],im[h])/std::max(1e-15,fund);
 std::cout<<','<<e.preampSupply();
 if(model==0){for(int j=0;j<3;++j)std::cout<<','<<e.ac50Preamp.boutiqueHT.voltage[j];for(int j=0;j<5;++j)std::cout<<','<<e.ac50Preamp.s[j].cath<<','<<e.ac50Preamp.s[j].current;}
 std::cout<<'\n';
}
int main(){std::cout<<std::setprecision(9)<<"model,full,clean,rect,gain,level,edge,inputV,hz,rms,fund,thd,finite,H2,H3,H4,H5,H6,H7,H8,H9,H10,upstream,rail0,rail1,rail2,k0,i0,k1,i1,k2,i2,k3,i3,k4,i4\n";
 for(int m=0;m<4;++m)for(bool full:{false,true})for(double g:{.1,.25,.5,.75,1.})for(double l:{.1,.25,.5,.75,1.})for(double d:{.025,.1,.25})run(m,g,l,.5,d,1000,full,false,false);
 for(int m=0;m<4;++m)for(bool full:{false,true})for(double g:{.25,.5,.75,1.})for(int hz:{50,80,100,200,400,800,1000,1600,2500,4000,6000,8000,10000})run(m,g,.5,.5,.025,hz,full,false,false);
 for(bool full:{false,true})for(bool rect:{false,true})for(double edge:{0.,.25,.5,.75,1.})for(double g:{.25,.5,.75,1.})for(int hz:{80,200,500,1000,2000,4000,8000})run(0,g,.5,edge,.1,hz,full,false,rect);
 for(bool full:{false,true})for(bool rect:{false,true})for(double g:{.1,.25,.5,.75,1.})for(double d:{.025,.1,.25})for(int hz:{80,1000,4000})run(0,g,.5,.5,d,hz,full,true,rect);
}
