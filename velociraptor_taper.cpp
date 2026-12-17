#define UHG_ISOLATION
#define UHG_VELOCIRAPTOR_TRIAL
#include "Amp.h"
#include <iostream>
#include <cmath>
#include <iomanip>
using namespace uhg;
void configure(Controls& c,double g,bool boost,bool smooth){
 c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.joseAdd=true;c.joseBias=ColdBias::Marshall;c.joseEra=JoseEra::Open;c.joseStageMode=boost?1:0;c.joseExtraStage=boost;c.gain=c.joseGain2=g;c.brightMode=10;c.kongBright2=1;c.kongTrim=.5;c.kongBoostLevel=.7;c.kongSmooth=smooth?2:0;c.kongTight=false;c.midBoost=0;c.kongSlope=0;c.master=.25;c.bass=c.mid=c.treble=c.presence=.5;c.benchResistive=true;
}
int main(){std::cout<<std::setprecision(9)<<"variant,boost,smooth,gain,taper2,input,hz,full,rms,thd,H2,H3,H4,H5,finite\n";
for(int variant=0;variant<2;++variant)for(bool boost:{false,true})for(bool smooth:{false,true})for(double g:{.1,.2,.3,.4,.5,.6,.7,.8,.9,1.})for(double d:{.001,.1,.25})for(int hz:{100,1000,4000})for(bool full:{false,true}){
 double stop=variant==0?.1:.2;velociraptorTrialStop=110000.;velociraptorTrialSeries=100000.;Engine e;configure(e.controls,g,boost,smooth);if(variant==1)e.controls.joseGain2=std::log1p(80.*std::expm1(std::log(16.)*g)/15.)/std::log(81.);e.prepare(48000);
 auto sample=[&](double x){return full?e.process(x):e.processPreampOnly(x);};constexpr double tau=6.283185307179586;for(int i=0;i<24000;++i)sample(d*sin(tau*hz*i/48000.)/5.493063);
 double re[11]{},im[11]{},ss=0,mean=0;bool finite=true;for(int i=0;i<9600;++i){double ph=tau*hz*i/48000.,y=sample(d*sin(ph)/5.493063);finite&=std::isfinite(y);ss+=y*y;mean+=y;for(int h=1;h<=10&&h*hz<24000;++h){re[h]+=y*cos(h*ph);im[h]+=y*sin(h*ph);}}
 double f=std::max(1e-15,hypot(re[1],im[1])),dist=0;for(int h=2;h<=10;++h)dist+=re[h]*re[h]+im[h]*im[h];std::cout<<variant<<','<<boost<<','<<smooth<<','<<g<<','<<stop<<','<<d<<','<<hz<<','<<full<<','<<sqrt(std::max(0.,ss/9600-mean*mean/9600/9600))<<','<<sqrt(dist)/f;for(int h=2;h<=5;++h)std::cout<<','<<hypot(re[h],im[h])/f;std::cout<<','<<finite<<'\n';
}}
