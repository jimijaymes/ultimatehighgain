#include "Amp.h"
#include <iostream>
int originalPreampSmoke(){for(int m=0;m<9;++m){uhg::Preamp p;double sum=0,peak=0;for(int n=0;n<24000;++n){double x=.2*std::sin(6.283185307*440*n/48000.);double y=p.process(x,300,1./48000,static_cast<uhg::PreampModel>(m),.7,.5,.5,.5);if(!std::isfinite(y))return 1;if(n>12000){sum+=y*y;peak=std::max(peak,std::abs(y));}}std::cout<<m<<" rms "<<std::sqrt(sum/11999)<<" peak "<<peak<<'\n';if(sum<1e-8)return 2;}return 0;}


#include <iomanip>
struct Trial {const char* name;unsigned mask;bool titan;};
constexpr Trial trials[]={{"Normal",0,false},{"TitanRef",19,true},{"Coupling10n",19|32,true},{"Coupling22n",19|64,true},{"Bypass1u",19|128,true},{"Bypass4u7",19|256,true}};
int probe(Trial trial,int boost,int stage,double gain,double hz,double level,bool twoTone=false,const char* match="same_input",double* calibration=nullptr){
 using namespace uhg;
 constexpr double tau=6.283185307179586,fs=48000.;constexpr int n=9600,settle=14400;
 Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;
 c.kongTitan=trial.titan;c.joseStageMode=boost;c.joseExtraStage=boost==1;
 c.joseAdd=stage!=0;c.joseBias=stage==2?ColdBias::Soldano:ColdBias::Marshall;
 c.joseEra=JoseEra::Open;c.gain=gain;c.joseGain2=.7;c.master=.25;c.brightMode=10;c.kongBright2=10;
 c.kongTight=true;c.marshallModern=true;e.prepare(fs);if(trial.mask==51u&&trial.titan){if(e.preamp.titanTrial!=51u)return 5;}else e.preamp.titanTrial=trial.mask;
 double sum=0,peak=0,re[10]{},im[10]{},dc=0;
 double f[10]{hz,2*hz,3*hz,4*hz,5*hz,6*hz,7*hz,8*hz,0,0};
 if(twoTone){double tf[]={700,1100,300,1500,400,1800,2100,3300,1900,2900};std::copy(tf,tf+10,f);}
 for(int i=0;i<settle+n;++i){
  double t=i/fs,x=twoTone?level*.5*(std::sin(tau*700*t)+std::sin(tau*1100*t)):level*std::sin(tau*hz*t);
  double y=e.processPreampOnly(x);if(!std::isfinite(y))return 3;if(i<settle)continue;
  sum+=y*y;dc+=y;peak=std::max(peak,std::abs(y));
  for(int h=0;h<(twoTone?10:8);++h){re[h]+=y*std::cos(tau*f[h]*t);im[h]+=y*std::sin(tau*f[h]*t);}
 }
 const double rms=std::sqrt(std::max(0.,sum/n-(dc/n)*(dc/n)));if(rms<1e-12)return 4;
 double amp[10]{};for(int h=0;h<10;++h)amp[h]=2.*std::hypot(re[h],im[h])/n;
 double fundamental=twoTone?std::hypot(amp[0],amp[1]):amp[0];double err=0;
 for(int h=twoTone?2:1;h<(twoTone?6:8);++h)err+=amp[h]*amp[h];
 if(calibration){*calibration=fundamental;return 0;}
 std::cout<<trial.name<<','<<boost<<','<<stage<<','<<gain<<','<<level<<','<<(twoTone?"IMD":"sine")<<','<<hz<<','<<rms<<','<<peak<<','<<fundamental<<','<<100.*std::sqrt(err)/std::max(fundamental,1e-15);
 for(int h=1;h<10;++h)std::cout<<','<<20.*std::log10(std::max(1e-15,amp[h]/std::max(fundamental,1e-15)));
 std::cout<<','<<match<<'\n';return 0;
}
int main(){if(int x=originalPreampSmoke())return x;
 std::cout<<std::setprecision(9)<<"trial,boost,stage,gain,input_peak,signal,hz,rms,peak,fundamental_peak,thd_or_selected_imd_pct,bin1_dbc,bin2_dbc,bin3_dbc,bin4_dbc,bin5_dbc,bin6_dbc,bin7_dbc,bin8_dbc,bin9_dbc,match\n";
 for(auto t:trials)for(double hz:{80.,100.,200.,300.,400.,800.,1000.,2000.,4000.,6000.})if(int x=probe(t,0,0,.5,hz,.0001))return x;
 // Match input drive using the settled small-signal 1kHz transfer at each setting.
 // Report actual input level; this is not a match of internal stage clipping.
 for(int boost:{0,3})for(double gain:{.5,.75}){
  double target=0.;if(int x=probe(trials[1],boost,0,gain,1000.,.0001,false,"cal",&target))return x;
  for(auto t:trials){
   double f=0.;if(int x=probe(t,boost,0,gain,1000.,.0001,false,"cal",&f))return x;
   const double matched=.05*target/std::max(f,1e-15);
   for(double hz:{100.,1000.}){
    if(int x=probe(t,boost,0,gain,hz,.05))return x;
    if(int x=probe(t,boost,0,gain,hz,matched,false,"small_signal_matched"))return x;
   }
   if(int x=probe(t,boost,0,gain,700.,.05,true))return x;
   if(int x=probe(t,boost,0,gain,700.,matched,true,"small_signal_matched"))return x;
  }
 }
 // Cold stage sanity check: no warm-only component modifications should affect it.
 for(int stage:{1,2})for(int boost:{0,3})for(double hz:{100.,1000.})for(int j:{0,1})
  if(int x=probe(trials[j],boost,stage,.75,hz,.05))return x;
 return 0;}
