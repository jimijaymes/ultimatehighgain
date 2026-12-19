#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063;
struct Spectrum{
 std::array<double,11> re{},im{};double peak=0.;int n=0;
 void add(double y,double a,int hz){if(!std::isfinite(y))throw std::runtime_error("Nonfinite signal");++n;peak=std::max(peak,std::abs(y));for(int k=1;k<=10&&k*hz<fs/2;++k){re[k]+=y*cos(k*a);im[k]+=y*sin(k*a);}}
 double fund()const{return sqrt(2.)*hypot(re[1],im[1])/n;}
 double harmonic(int k)const{return 100*hypot(re[k],im[k])/std::max(1e-30,hypot(re[1],im[1]));}
 double thd(int first=2,int last=10)const{double d=0.;for(int k=first;k<=last;++k)d+=re[k]*re[k]+im[k]*im[k];return 100*sqrt(d)/std::max(1e-30,hypot(re[1],im[1]));}
};
const char* names[]={"Velo 80s","Velo 80s Bright","Velo 80s Boost","Velo 80s Boost Bright","Velo 90s","Velo 90s Bright","Velo 90s Boost","Velo 90s Boost Bright","Diamond Classic Normal","Diamond Classic Brilliant","Diamond Cascade","Diamond High Gain Saturate Off","Diamond High Gain Saturate On","Diamond High Gain Turbo","Diamond Boutique ECC83","Diamond Boutique EF86","Diamond Boutique High Gain","Diamond Boutique HG Normal","Vintage Normal","Vintage Bright native 4.7nF","Vintage Bright 100pF","British Gold 80s Reduced","Godzilla Cold Vintage Boost I","Godzilla Cold Vintage Boost II","Godzilla Cold Vintage Boost I max level","Godzilla Cold Vintage Boost II max level","Godzilla Cold Vintage Normal","Godzilla Cold Modern Boost I","Godzilla Warm Boost I"};
void config(Controls& c,int model,double gain,double master){
 c.gain=gain/10.;c.master=master/10.;c.bass=c.mid=c.treble=c.presence=.5;c.marshallModern=true;c.linkPower=true;c.reactiveLoad=ReactiveLoad::I;
 if(model>=22){
 c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Godzilla;
 c.joseAdd=model!=28;c.joseBias=model==27?ColdBias::Soldano:ColdBias::Marshall;c.joseEra=JoseEra::Open;c.joseStageMode=model==23||model==25?3:model==26?0:1;c.joseExtraStage=model!=26;c.joseSAT=true;
 c.joseGain2=gain/10.; c.brightMode=10;c.kongBright2=10;c.kongTrim=.7;c.kongBoostLevel=model==24||model==25?1.:.7;c.kongSmooth=0;c.kongTight=false;
 }else if(model<8){
  c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;
  c.velociraptor={bool(model&2),false,model>=4?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s,false,bool(model&1)};
 }else if(model>=18){
  c.marshallModern=false;c.stockHT=1;
  if(model==21){c.preamp=PreampModel::BritishGold80s;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.marshallLow=true;c.brightMode=8;}
  else{c.preamp=PreampModel::BritishGold;c.vintage.enabled=true;c.vintage.bright=model==19?9:2;c.vintage.masterBypass=false;c.gain=model==18?gain/10.:0.;c.joseGain2=model==18?0.:gain/10.;}
 }else{
  c.preamp=PreampModel::BritishDiamond;c.marshallModern=false;c.ac50Paraphase=true;c.ac50.depth={3,3};
  c.ac50.architecture=model<=9?0:model==10?1:model<=13?2:model<=15?3:4;
  c.ac50.masterBypass=c.ac50.architecture==0; // plugin Auto: Classic is NMV; others use physical master
  c.ac50.saturate=model!=11;c.ac50.turbo=model==13;
  if(model==9||model==15||model==17){c.joseGain2=c.gain;c.gain=0.;}
  else if(model>=10&&model<=13)c.joseGain2=.5; // independent second pot fixed at 5
  else c.joseGain2=0.; // isolate channel
 }
}
void measure(int model,double gain,double master,double input,int hz,int capMode,int smooth){
 
 Engine e;config(e.controls,model,gain,master);if(model>=22 && capMode==1){e.controls.brightMode=0;e.controls.kongBright2=1;} if(model>=22 && capMode==2){e.controls.brightMode=0;e.controls.kongBright2=0;} e.controls.velociraptor.smooth=smooth;if(capMode>=100){microVoiceTrial=capMode-100;e.controls.joseArchitecture=BritishGoldArchitecture::Microraptor;e.controls.microraptor={bool(model&2),bool(smooth),bool(model&1)};}e.prepare(fs);
 const int warm=hz<100?96000:48000,n=9600;Spectrum pre,sp,main,aux; Spectrum grid[4],plate[4];
 for(int i=0;i<warm+n;++i){
  double a=tau*hz*i/fs,y=e.step(input*sin(a)/cal);if(!std::isfinite(y))throw std::runtime_error("nonfinite output");
  if(i>=warm){
   double mainV=e.auditPreampVolts,auxV=model>=14&&model<=17?e.ac50Preamp.strayNormal:0.;
   for(int j=0;j<4;++j){grid[j].add(e.preamp.stages[j].gridHistory,a,hz);plate[j].add(e.preamp.stages[j].lastPlate,a,hz);} main.add(mainV,a,hz);aux.add(auxV,a,hz);pre.add(mainV-auxV,a,hz);sp.add(e.fb,a,hz);
  }
 }
 std::cout<<model<<','<<names[model]<<','<<gain<<','<<master<<','<<input<<','<<hz<<','<<e.controls.joseGain2*10<<','<<pre.fund()<<','<<pre.thd()<<','<<pre.harmonic(2)<<','<<pre.harmonic(3)<<','<<pre.thd(4)<<','<<sp.fund()<<','<<sp.thd()<<','<<sp.harmonic(2)<<','<<sp.harmonic(3)<<','<<sp.thd(4)<<','<<main.fund()<<','<<aux.fund()<<','<<sp.peak;
 for(int k=4;k<=10;++k)std::cout<<','<<pre.harmonic(k);
 for(int k=4;k<=10;++k)std::cout<<','<<sp.harmonic(k);
 std::cout<<','<<capMode<<','<<smooth;for(int j=0;j<4;++j)std::cout<<','<<grid[j].fund()<<','<<plate[j].fund()<<','<<grid[j].thd()<<','<<plate[j].thd()<<','<<plate[j].harmonic(2)<<','<<plate[j].harmonic(3);std::cout<<'\n';
}
int main(int argc,char** argv){
 try{
  int model=std::stoi(argv[1]);if(model<0||model>28)throw std::runtime_error("unknown circuit");
  std::cout<<std::setprecision(17)<<"model_id,model,gain,master,input_peak_V,hz,gain2,preamp_equiv_fund_Vrms,preamp_THD_pct,preamp_H2_pct,preamp_H3_pct,preamp_H4_H10_RSS_pct,speaker_fund_Vrms,speaker_THD_pct,speaker_H2_pct,speaker_H3_pct,speaker_H4_H10_RSS_pct,main_PI_feed_Vrms,aux_PI_feed_Vrms,speaker_peak_V";
  for(int k=4;k<=10;++k)std::cout<<",preamp_H"<<k<<"_pct";
  for(int k=4;k<=10;++k)std::cout<<",speaker_H"<<k<<"_pct";std::cout<<",capMode,smooth";for(int j=0;j<4;++j)std::cout<<",grid"<<j<<",plate"<<j<<",gridTHD"<<j<<",plateTHD"<<j<<",plateH2"<<j<<",plateH3"<<j;std::cout<<'\n';
  if(argc!=8)throw std::runtime_error("model gain master input frequency");
  measure(model,std::stod(argv[2]),std::stod(argv[3]),std::stod(argv[4]),std::stoi(argv[5]),std::stoi(argv[6]),std::stoi(argv[7]));
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
