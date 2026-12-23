#include "EmeraldMasterTrial.h"
#include "PowerEdition.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <memory>
#include <cmath>
using namespace uhg;
constexpr double sr=48000.,dt=1./sr,tau=6.283185307179586;
constexpr int idle=4800,warm=4800,n=4800,total=idle+warm+n;
struct Harmonic{double sum=0,dc=0,s[11]{},c[11]{};void add(double x,double th,double freq){sum+=x*x;dc+=x;for(int h=1;h<=10&&freq*h<sr*.5;++h){s[h]+=x*sin(th*h);c[h]+=x*cos(th*h);}}double fund(){return 2*hypot(s[1],c[1])/n;}double rms(){return sqrt(std::max(0.,sum/n-dc*dc/n/n));}double thd(){double z=0;for(int h=2;h<=10;++h)z+=s[h]*s[h]+c[h]*c[h];return 100*sqrt(z)/std::max(1e-20,hypot(s[1],c[1]));}double hd(int h){return 20*log10(std::max(1e-15,hypot(s[h],c[h])/std::max(1e-20,hypot(s[1],c[1]))));}};
struct Model {const char* name;int voice;bool boost;double series,slope,treble;};
struct Setting {const char* name;double gain,master,input;};
struct Burst {double early=0,late=0,peak=0;void add(double y,int k){if(k>=240&&k<1200)early+=y*y;if(k>=3600&&k<4560)late+=y*y;if(k>=0&&k<4560)peak=std::max(peak,std::abs(y));}double e(){return sqrt(early/960);}double l(){return sqrt(late/960);}};
int main(int argc,char**){
 aaTrial=1;realtimeOptTrial=15;stageOptTrial=7;topologyOptTrial=15;
 Model models[]={{"Emerald_HG",0,false,0,68000,150e-12},{"Emerald_HG",0,false,100000,68000,150e-12},{"Emerald_HG",0,false,220000,68000,150e-12},{"Emerald_Boutique",1,false,0,68000,150e-12},{"Emerald_Boutique",1,false,100000,68000,150e-12},{"Emerald_Boutique",1,false,220000,68000,150e-12},{"Emerald_HG_warm",0,false,100000,100000,150e-12},{"Emerald_Boutique_warm",1,false,100000,100000,150e-12},{"Emerald_HG_round",0,false,100000,47000,100e-12},{"Emerald_Boutique_round",1,false,100000,47000,100e-12},{"Emerald_HG_round2",0,false,100000,68000,100e-12},{"Emerald_Boutique_round2",1,false,100000,68000,100e-12},{"Velociraptor_80s_off",2,false,0,0,0},{"Velociraptor_80s_on",2,true,0,0,0},{"Velociraptor_90s_off",3,false,0,0,0},{"Velociraptor_90s_on",3,true,0,0,0}};
 Setting settings[]={{"clean",.3,.25,.001},{"gain",.7,.25,.025},{"master",.7,.6,.025}};
 std::cout<<"model,series_ohm,slope_ohm,treble_f,power,case,gain,master,input,freq,pre_fund,pre_thd,out_fund,out_thd,H2_dBc,H3_dBc,burst_early,burst_late,burst_peak,plate_sag,screen_sag,exhausted,finite\n"<<std::setprecision(9);
 for(auto m:models)for(auto k:settings)for(double freq:{80.,330.,1000.,2000.,4000.,0.}){
  if(freq==0.&&k.gain<.5)continue;const bool extra=std::string(m.name).find("_round")!=std::string::npos;if((argc>1)!=extra)continue;
  const bool velo=m.voice>=2;
  auto pre=std::make_unique<LightEngine>();Controls c;c.light=true;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.gain=k.gain;c.master=k.master;c.bass=c.mid=c.treble=.5;c.velociraptor.boost=m.boost;c.velociraptor.voicing=m.voice==3?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s;c.reactiveLoad=ReactiveLoad::I;pre->controls=c;pre->prepare(sr);
  EmeraldMasterTrial emerald;AuditAA ai,ao;std::vector<double> volts(total);Harmonic ph;
  KorenScope quality(true,true);
  for(int i=0;i<total;++i){double th=tau*freq*(i-idle)/sr;double t=(i-idle-warm)/sr;double x=0;
   if(freq>0&&i>=idle)x=k.input*sin(th);
   if(freq==0&&t>=0){double env=(1.-exp(-t/.001))*exp(-t/.065);x=k.input*env*(sin(tau*110*t)+.5*sin(tau*220*t)+.25*sin(tau*330*t)+.15*sin(tau*660*t))/1.9;}
   volts[i]=velo?pre->step(x,false,true):ao.run(emerald.process(ai.run(x*5.493063,dt,aaInputFc()),450.,dt,k.gain,.5,.5,.5,k.master,m.voice==0?EmeraldVoice::HighGain:EmeraldVoice::Boutique,m.series,m.slope,m.treble),dt,aaStageFc());
   if(i>=idle+warm&&freq>0)ph.add(volts[i],th,freq);
   if(!std::isfinite(volts[i]))return 2;
  }
  for(int p=0;p<3;++p){
   if((!velo&&p==2)||(velo&&p!=2&&!(m.voice==2&&m.boost)))continue;
   auto amp=std::make_unique<LightEngine>();Controls pc;pc.light=true;pc.preamp=velo?PreampModel::BritishGold:PreampModel::BritishDiamond;pc.joseArchitecture=BritishGoldArchitecture::Velociraptor;pc.ac50.architecture=2;pc.linkPower=false;pc.power=p==0?PowerModel::BritishDiamond50:p==1?PowerModel::Boutique:PowerModel::BritishGold;pc.ac50Modern=p==0;pc.reactiveLoad=ReactiveLoad::I;pc.gain=k.gain;pc.master=k.master;pc.velociraptor=c.velociraptor;amp->controls=pc;configurePowerEdition(*amp,true);amp->prepare(sr);
   Harmonic h;Burst b;double bi=0,si=0,bd=0,sd=0;unsigned long long exhausted=0;bool finite=true;
   for(int i=0;i<total;++i){double out=amp->step(volts[i],true)*amp->coeff.outputDen/.3981071705534972;finite&=std::isfinite(out)&&std::isfinite(amp->supply)&&std::isfinite(amp->screen);
    if(i<idle){bi+=amp->supply;si+=amp->screen;}
    if(i==idle+warm)exhausted=amp->auditFeedbackExhausted;
    if(i>=idle+warm){double th=tau*freq*(i-idle)/sr;if(freq>0)h.add(out,th,freq);else b.add(out,i-idle-warm);bd+=amp->supply;sd+=amp->screen;}
   }
   std::cout<<m.name<<','<<m.series<<','<<m.slope<<','<<m.treble<<','<<(p==0?"Diamond_Modern_50W":p==1?"Boutique_50W":"British_Gold")<<','<<k.name<<','<<k.gain<<','<<k.master<<','<<k.input<<','<<freq<<','<<ph.fund()<<','<<ph.thd()<<','<<h.fund()<<','<<h.thd()<<','<<h.hd(2)<<','<<h.hd(3)<<','<<b.e()<<','<<b.l()<<','<<b.peak<<','<<(bi-bd)/n<<','<<(si-sd)/n<<','<<amp->auditFeedbackExhausted-exhausted<<','<<finite<<'\n';
   if(!finite)return 3;
  }
 }
 return 0;
}
