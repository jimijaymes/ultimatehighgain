#define UHG_VELO_PEAKER_TEST
#include "Amp.h"
#include <iostream>
#include <cmath>
#include <iomanip>
using namespace uhg;
int main(){
std::cout<<std::setprecision(9)<<"variant,bias,boost,smooth,gain,input,hz,rms,thd,H2,H3,H4,H5,finite\n";
for(int variant=0;variant<12;++variant)for(int bias=1;bias<2;++bias)for(bool boost:{false,true})for(int smooth:{3})for(double g:{.1,.2,.3,.4,.5,.6,.7,.8,.9,1.})for(double d:{.001,.1})for(int hz:{50,80,100,200,400,500,800,1000,1600,2000,2500,4000,6000,8000,10000}){
if(boost&&variant>=4)continue;veloPeakerTrial=variant==0||variant==1||(boost&&variant==3);veloSnubberTrial=variant<4;veloFirstSnubber=smooth==3?0.:smooth==4?100e-12:220e-12;Engine e;auto& c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.joseAdd=bias!=0;c.joseBias=bias==2?ColdBias::Soldano:ColdBias::Marshall;c.joseEra=JoseEra::Open;c.joseStageMode=boost?1:0;c.joseExtraStage=boost;c.gain=g;c.joseGain2=std::log1p(80.*std::expm1(std::log(16.)*g)/15.)/std::log(81.);c.brightMode=(variant==1||variant==3)?2:10;c.kongBright2=1;c.kongTrim=.5;c.kongBoostLevel=.7;c.kongSmooth=smooth>=3?1:smooth;c.kongTight=false;c.midBoost=0;c.kongSlope=0;c.master=.25;c.bass=c.mid=c.treble=c.presence=.5;c.benchResistive=true;if(variant==4){c.joseGain2=1.;c.kongBright2=0;c.kongSmooth=0;} if(variant==5){c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.marshallLow=true;c.joseAdd=false;c.joseExtraStage=false;c.brightMode=8;c.kongSmooth=0;} if(variant>=6&&variant<=8){c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.stockHT=1;c.vintage.enabled=true;c.gain=variant==7?g:0.;c.joseGain2=variant==7?0.:g;c.vintage.bright=variant==8?2:9;c.kongSmooth=0;} if(variant>=9){c.preamp=PreampModel::BritishDiamond;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.ac50.architecture=variant==9?3:0;c.gain=variant==9||variant==11?g:0.;c.joseGain2=variant==10?g:0.;c.kongSmooth=0;} e.prepare(48000);
constexpr double tau=6.283185307179586;for(int i=0;i<24000;++i)e.processPreampOnly(d*sin(tau*hz*i/48000.)/5.493063);
double re[11]{},im[11]{},ss=0,mean=0;bool finite=true;for(int i=0;i<9600;++i){double ph=tau*hz*i/48000.,y=e.processPreampOnly(d*sin(ph)/5.493063);finite&=std::isfinite(y);ss+=y*y;mean+=y;for(int h=1;h<=10&&h*hz<24000;++h){re[h]+=y*cos(h*ph);im[h]+=y*sin(h*ph);}}
double f=std::max(1e-15,hypot(re[1],im[1])),dist=0;for(int h=2;h<=10;++h)dist+=re[h]*re[h]+im[h]*im[h];std::cout<<variant<<','<<bias<<','<<boost<<','<<smooth<<','<<g<<','<<d<<','<<hz<<','<<sqrt(std::max(0.,ss/9600-mean*mean/9600/9600))<<','<<sqrt(dist)/f;for(int h=2;h<=5;++h)std::cout<<','<<hypot(re[h],im[h])/f;std::cout<<','<<finite<<'\n';
}}
