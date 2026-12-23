#include "EmeraldPreamp.h"
#include "PowerEdition.h"
#include <vector>
#include <iostream>
#include <iomanip>
#include <memory>
#include <string>
using namespace uhg;
constexpr double sr=48000.,dt=1./sr,tau=6.283185307179586;
constexpr int idle=9600,warm=9600,n=4800,total=idle+warm+n;
struct Case {const char* name;double gain,master,input;};
struct Harmonic {double dc=0,sum=0,s[11]{},c[11]{};void add(double x,double th,double freq){dc+=x;sum+=x*x;for(int h=1;h<=10&&h*freq<sr*.5;++h){s[h]+=x*std::sin(th*h);c[h]+=x*std::cos(th*h);}}double fundamental()const{return 2*std::hypot(s[1],c[1])/n;}double rms()const{return std::sqrt(std::max(0.,sum/n-dc*dc/(n*n)));}double thd()const{double v=0;for(int h=2;h<=10;++h)v+=s[h]*s[h]+c[h]*c[h];return 100*sqrt(v)/std::max(1e-20,std::hypot(s[1],c[1]));}double hd(int h)const{return 20*std::log10(std::max(1e-15,std::hypot(s[h],c[h])/std::max(1e-20,std::hypot(s[1],c[1]))));}};
const char* names[]={"Diamond_HG","Boutique_HG","Emerald_HG","Emerald_Boutique"};
Controls preControls(int model,const Case& k){
 Controls c;c.preamp=PreampModel::BritishDiamond;c.light=true;c.gain=k.gain;c.joseGain2=model==0?k.gain:0.;c.master=k.master;c.bass=c.mid=c.treble=.5;
 c.ac50.architecture=model==1?4:2;c.ac50.masterBypass=false;c.ac50.masterPosition=k.master;c.ac50.strayLevel=k.gain;c.ac50.depth[0]=3;
 c.ac50.turbo=true;c.ac50.saturate=true;c.ac50.tight=1;c.reactiveLoad=ReactiveLoad::I;return c;
}
int main(){
 aaTrial=1;realtimeOptTrial=15;stageOptTrial=7;topologyOptTrial=15;
 std::cout<<"preamp,power,edition,case,gain,master,input_norm,freq,pre_fund_v,pre_thd_pct,out_fund_v,out_rms_v,out_thd_pct,H2_dBc,H3_dBc,H5_dBc,plate_idle_v,plate_driven_v,screen_idle_v,screen_driven_v,speaker_peak_v,exhausted,finite\n"<<std::setprecision(9);
 Case cases[]={{"clean",.3,.25,.001},{"low_master",.7,.25,.025},{"high_master",.7,.85,.025}};
 for(auto k:cases)for(double freq:{80.,160.,330.,660.,1000.,2000.,4000.,6000.})for(int model=0;model<4;++model){
  auto pre=std::make_unique<LightEngine>();pre->controls=preControls(model,k);pre->prepare(sr);
  EmeraldPreamp emerald; AuditAA au,ao;std::vector<double> volts(total),other(total);Harmonic ph;
  KorenScope quality(true,true);
  for(int i=0;i<total;++i){
   const double th=tau*freq*(i-idle)/sr,x=i<idle?0.:k.input*std::sin(th);
   if(model<2){volts[i]=pre->step(x,false,true);other[i]=model==1?pre->ac50Preamp.strayNormal:0.;}
   else{double input=au.run(x*5.493063,dt,aaInputFc());volts[i]=ao.run(emerald.process(input,450.,dt,k.gain,.5,.5,.5,k.master,model==2?EmeraldVoice::HighGain:EmeraldVoice::Boutique),dt,aaStageFc());}
   if(i>=idle+warm)ph.add(volts[i],th,freq);
   if(!std::isfinite(volts[i])||!std::isfinite(other[i]))return 2;
  }
  for(int p=0;p<2;++p)for(int edition=0;edition<2;++edition){
   auto amp=std::make_unique<LightEngine>();auto c=preControls(model,k);c.linkPower=false;c.power=p?PowerModel::Boutique:PowerModel::BritishDiamond50;c.ac50Paraphase=false;c.ac50Modern=!p;c.tubeRect=false;c.ac50CutEnabled=false;c.ac50ValveRect=false;c.ac50Hundred=false;
   // Preserve native Boutique second channel handoff, disabled at zero gain.
   amp->controls=c;configurePowerEdition(*amp,edition!=0);amp->prepare(sr);
   Harmonic h;double idleB=0,idleS=0,driveB=0,driveS=0,peak=0;bool finite=true;unsigned long long exhausted=0;
   for(int i=0;i<total;++i){
    amp->ac50Preamp.strayNormal=other[i];const double y=amp->step(volts[i],true);
    const double out=y*amp->coeff.outputDen/.3981071705534972;
    finite &= std::isfinite(out)&&std::isfinite(amp->supply)&&amp->supply>0&&std::isfinite(amp->screen)&&amp->screen>0;
    if(i>=idle-n&&i<idle){idleB+=amp->supply;idleS+=amp->screen;}
    if(i==idle+warm)exhausted=amp->auditFeedbackExhausted;
    if(i>=idle+warm){double th=tau*freq*(i-idle)/sr;h.add(out,th,freq);driveB+=amp->supply;driveS+=amp->screen;peak=std::max(peak,std::abs(out));}
   }
   std::cout<<names[model]<<','<<(p?"Boutique_50W":"Diamond_Modern_50W")<<','<<(edition?"Power":"Reference")<<','<<k.name<<','<<k.gain<<','<<k.master<<','<<k.input<<','<<freq<<','<<ph.fundamental()<<','<<ph.thd()<<','<<h.fundamental()<<','<<h.rms()<<','<<h.thd()<<','<<h.hd(2)<<','<<h.hd(3)<<','<<h.hd(5)<<','<<idleB/n<<','<<driveB/n<<','<<idleS/n<<','<<driveS/n<<','<<peak<<','<<(amp->auditFeedbackExhausted-exhausted)<<','<<finite<<'\n';
   if(!finite)return 3;
  }
 }
 return 0;
}
