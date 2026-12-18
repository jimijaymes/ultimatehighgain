#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <array>
#include <cmath>
#include <complex>
#include <chrono>
#include <stdexcept>
#include <string>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063,preScale=30./.3981071705534972;
struct Case {bool nineties,boost,smooth;double gain,master=.4;bool brightOff=true;};
Controls controls(Case c){
 Controls x;x.preamp=PreampModel::BritishGold;x.joseArchitecture=BritishGoldArchitecture::Velociraptor;
 x.velociraptor={c.boost,c.smooth,c.nineties?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s,c.brightOff};
 x.velociraptor.rear=Velociraptor90sRear::Original;
 x.gain=c.gain;x.master=c.master;x.bass=x.mid=x.treble=x.presence=.5;x.linkPower=true;x.marshallModern=true;
 x.reactiveLoad=ReactiveLoad::I;x.benchResistive=false;x.autoTube=true;
 return x;
}
// Independently evaluate the backward-Euler small-signal circuit as complex
// physical impedances: source/coupling -> shunt -> R4 -> bright/upper pot
// -> loaded wiper -> stopper -> grid. No simulated plate transfer is compared.
void checkLoadedSeries(){
 using C=std::complex<double>;constexpr double dt=1./fs;
 for(double pot:{.1,.4,1.})for(double bright:{0.,220e-12})for(int hz:{100,1000,4000}){
  StageSpec s{100e3,2700.,680e-9,2.35e-9,1e12,1.,0.};s.stopR=68e3;s.seriesR=1.;
  const C jw=(C(1.)-std::exp(C(0.,-tau*hz/fs)))/dt;
  double cm=1.6e-12+.7e-12+1.7e-12*(1.+nominalTriodeGain(s.rp,s.rk,s.ck));
  C zg=1./(1./s.rg+cm*jw),zw=1./(1./std::max(1.,1e6*pot)+1./(s.stopR+zg));
  C zt=1./(1./std::max(1.,1e6*(1.-pot))+bright*jw),path=220e3+zt+zw;
  C node=1./(1./1e6+1./path),ref=node/(38001.+1./(s.cc*jw)+node)*zw/path*zg/(s.stopR+zg);
  PreampStage stage;C measured{},stim{};const unsigned saved=aaTrial;aaTrial=0;
  for(int i=0;i<57600;++i){
   double a=tau*hz*i/fs,x=.001*sin(a);
   stage.process(x,320.,dt,s,pot,bright,true,false,1.,false,false,1e6,-1,-1,false,false,true,38e3,0.,true,false,0.,1./1e6,220e3);
   if(i>=48000){auto z=std::exp(C(0.,-a));measured+=z*stage.gridHistory;stim+=z*x;}
  }
  aaTrial=saved;
  if(std::abs((measured/stim-ref)/ref)>1e-6)throw std::runtime_error("Loaded pot branch complex transfer mismatch");
 }
}
void checkTopology(){
 if(std::abs(2e6*audioPot(VelociraptorCircuit::saturationTrim)-516850.5541881557)>1e-6)throw std::runtime_error("Modded 80s rear trim must equal position 7");
 using Pot=VelociraptorCircuit::Pot;
 for(bool b:{false,true})for(bool sm:{false,true}){
  VelociraptorControls nc{b,sm,VelociraptorVoicing::Nineties};nc.rear=Velociraptor90sRear::Original;
  VelociraptorCircuit a({b,sm}),n(nc);
  int cold=b?2:1,last=n.spec.count-1;
  auto need=[](bool good){if(!good)throw std::runtime_error("Topology constraint failed");};
  need(a.gainBBright==100e-12&&n.gainBBright==0.&&a.fixedGainABright==220e-12&&n.fixedGainABright==0.&&VelociraptorCircuit::gainBBrightOn==180e-12);
  need(a.spec.count==n.spec.count&&n.spec.count==(b?4:3));
  for(int i=1;i<n.spec.count;++i)need(a.spec.stages[i].plateC==n.spec.stages[i].plateC);
  need(n.nodes[1].pot==(b?Pot::GainA:Pot::GainB)&&n.nodes[cold].pot==Pot::GainB&&n.nodes[last].pot==Pot::None);
  need(n.nodes[1].inputShunt==1./1e6&&n.nodes[1].postInputSeries==220e3);
  need(!b||n.nodes[cold].inputShunt==1./1e6);
  need(n.nodes[last].series==0.&&n.nodes[last].inputShunt==0.&&n.nodes[last].wiperShunt==0.);
  need(n.spec.stages[cold].potBottomFixed==10e3&&n.spec.stages[cold].rg==1e12);
  need(!b||(n.spec.stages[1].stopR==68e3&&n.spec.stages[1].rk==2700.&&n.spec.stages[1].ck==680e-9&&n.spec.stages[cold].cc==22e-9));
  need(n.spec.stages[last].rg==470e3&&n.spec.stages[last].ck==0.&&n.spec.stages[last].stopR==1.);
  need(n.spec.stages[0].rp==100e3&&n.spec.stages[0].rk==2700.&&n.spec.stages[0].ck==680e-9&&n.spec.stages[0].stopR==68e3&&n.spec.stages[0].plateC==47e-12);
  need(n.spec.stages[1].cc==2.35e-9&&n.spec.stages[cold].rk==10000.&&n.spec.stages[cold].stopR==68e3);
  for(int i=0;i<last;++i)need(n.spec.stages[i].peakC==0.);
  need(n.spec.stages[last].seriesR==470e3&&n.spec.stages[last].peakC==470e-12&&n.spec.slope==33e3&&n.spec.ct==470e-12&&n.spec.cb==220e-9&&n.spec.cm==22e-9);
 }
 // Switch both directions and confirm the active architecture and circuit reset.
 Engine e;e.controls=controls({false,true,false,.5});e.prepare(fs);
 for(int i=0;i<2000;++i)e.processPreampOnly(.02*sin(tau*1000*i/fs)/cal);
 e.controls.velociraptor.voicing=VelociraptorVoicing::Nineties;
 for(int i=0;i<2000;++i)if(!std::isfinite(e.processPreampOnly(.02*sin(tau*1000*i/fs)/cal)))throw std::runtime_error("90s switch nonfinite");
 if(e.preamp.velociraptorVoiceActive!=VelociraptorVoicing::Nineties)throw std::runtime_error("90s switch failed");
 e.controls.velociraptor.voicing=VelociraptorVoicing::Modded80s;
 for(int i=0;i<2000;++i)e.processPreampOnly(.02*sin(tau*1000*i/fs)/cal);
 if(e.preamp.velociraptorVoiceActive!=VelociraptorVoicing::Modded80s)throw std::runtime_error("80s switch failed");
}
struct Spectrum {
 double sq=0,mean=0,peak=0;std::array<double,11> re{},im{};int n=0;
 void add(double y,int i,const std::array<int,11>& f){
  if(!std::isfinite(y))throw std::runtime_error("Nonfinite model output");
  sq+=y*y;mean+=y;peak=std::max(peak,std::abs(y));++n;
  for(int k=0;k<11;++k)if(f[k]>0&&f[k]<fs/2){double a=tau*f[k]*i/fs;re[k]+=y*cos(a);im[k]+=y*sin(a);}
 }
 double rms()const{return sqrt(std::max(0.,sq/n-mean*mean/n/n));}
 double amp(int k)const{return 2*hypot(re[k],im[k])/n;}
 double phase(int k)const{return atan2(re[k],im[k])*180./3.141592653589793;}
 double thd()const{double d=0.;for(int k=2;k<=10;++k)d+=amp(k)*amp(k);return sqrt(d)/std::max(1e-15,amp(1));}
 double imd()const{double d=0.;for(int k=3;k<=6;++k)d+=amp(k)*amp(k);return sqrt(d)/std::max(1e-15,hypot(amp(1),amp(2)));}
};
struct Results {Spectrum pre,fullPre,speaker,digital;};
Results measure(Case c,double input,int hz,bool imd=false,int warm=48000,int n=9600){
 if(input<=.001)warm=96000; // settle the tenfold bass capacitor before small-signal measurements
 Engine pre,full;pre.controls=full.controls=controls(c);pre.prepare(fs);full.prepare(fs);Results r;
 std::array<int,11> f{};if(imd){f[1]=700;f[2]=1100;f[3]=300;f[4]=400;f[5]=1500;f[6]=1800;}
 else for(int k=1;k<=10;++k)f[k]=k*hz;
 auto sample=[&](int i){return (imd?input*(sin(tau*700*i/fs)+sin(tau*1100*i/fs)):input*sin(tau*hz*i/fs))/cal;};
 for(int i=0;i<warm;++i){auto x=sample(i);pre.processPreampOnly(x);full.step(x);}
 for(int i=0;i<n;++i){auto x=sample(i);double p=pre.processPreampOnly(x)*preScale;double d=full.step(x);
  r.pre.add(p,i,f);r.fullPre.add(full.auditPreampVolts,i,f);r.speaker.add(full.fb,i,f);r.digital.add(d,i,f);}
 if(!(r.pre.rms()>0.&&r.speaker.rms()>0.))throw std::runtime_error("unexpected silence");
 return r;
}
double preRms(Case c,double input,int warm=48000,int n=4800){
 Engine e;e.controls=controls(c);e.prepare(fs);
 for(int i=0;i<warm;++i)e.processPreampOnly(input*sin(tau*1000*i/fs)/cal);
 double sum=0,ss=0;for(int i=0;i<n;++i){double y=e.processPreampOnly(input*sin(tau*1000*i/fs)/cal)*preScale;sum+=y;ss+=y*y;}
 return sqrt(std::max(0.,ss/n-sum*sum/n/n));
}
void emit(Case c,const char* test,double input,int hz,const Results& r,double target=0.,double matchDb=0.){
 std::cout<<(c.nineties?"90s":"Modded80s")<<','<<c.boost<<','<<c.smooth<<','<<10*c.gain<<','<<c.master*10<<','<<c.brightOff<<','<<test<<','<<input<<','<<hz<<','<<target<<','<<matchDb;
 for(const Spectrum* s:{&r.pre,&r.fullPre,&r.speaker,&r.digital}){
  const bool imd=std::string(test)=="imd";std::cout<<','<<s->rms()<<','<<s->peak<<','<<s->amp(1)/sqrt(2.)<<','<<s->phase(1)<<','<<(imd?s->imd():s->thd())*100;
  for(int k=2;k<=10;++k)std::cout<<','<<s->amp(k)/std::max(1e-15,s->amp(1))*100;
 }
 std::cout<<'\n';
}
void header(){
 std::cout<<"voice,boost,smooth,gain,master,bright_off,test,input_peak_V,hz,matched_target_pre_Vrms,match_error_dB";
 for(const char* p:{"pre_V","full_pre_V","speaker_V","digital"}){std::cout<<','<<p<<"_rms,"<<p<<"_peak,"<<p<<"_fund_rms,"<<p<<"_phase_deg,"<<p<<"_thd_or_imd4_pct";
  for(int h=2;h<=10;++h)std::cout<<','<<p<<"_bin"<<h<<"_pct";}
 std::cout<<'\n';
}
// Overload recovery against an identically warmed, continuously driven reference.
// This avoids misidentifying ordinary initial rail settling as blocking.
void recovery(Case c,std::ostream& out){
 Engine a,b;a.controls=b.controls=controls(c);a.prepare(fs);b.prepare(fs);
 auto sine=[](int i,double amp){return amp*sin(tau*1000*i/fs)/cal;};
 for(int i=0;i<24000;++i){auto x=sine(i,.1);a.step(x);b.step(x);}
 for(int i=0;i<9600;++i){a.step(sine(i,.7));b.step(sine(i,.1));}
 double aPre=0,bPre=0,aSp=0,bSp=0;int count=0;
 for(int i=0;i<76800;++i){auto x=sine(i,.1);a.step(x);b.step(x);if(i>=72000){aPre+=a.auditPreampVolts*a.auditPreampVolts;bPre+=b.auditPreampVolts*b.auditPreampVolts;aSp+=a.fb*a.fb;bSp+=b.fb*b.fb;++count;}}
 double preErr=10*log10(aPre/bPre),spErr=10*log10(aSp/bSp);
 if(!std::isfinite(preErr)||!std::isfinite(spErr))throw std::runtime_error("Nonfinite recovery metric");
 out<<(c.nineties?"90s":"Modded80s")<<','<<c.boost<<','<<c.smooth<<','<<c.gain*10<<','<<preErr<<','<<spErr<<','<<sqrt(aPre/count)<<','<<sqrt(aSp/count)<<'\n';
}
int main(int argc,char** argv){
 try{
  checkTopology();checkLoadedSeries();std::cout<<std::setprecision(12);std::cerr<<std::setprecision(12);
  std::string mode=argc>1?argv[1]:"quick";int group=argc>2?std::stoi(argv[2]):0;
  if(group<0||group>3)throw std::runtime_error("Invalid group");
  const bool b=group/2,sm=group%2;
  if(mode=="recovery"){
   std::cout<<"voice,boost,smooth,gain,recovery_pre_dB,recovery_speaker_dB,post_pre_Vrms,post_speaker_Vrms\n";
   for(bool v:{false,true})for(double g:{.1,.2,.4,.6,.8,1.})recovery({v,b,sm,g},std::cout);
   return 0;
  }
  header();
  if(mode=="native"){
   // Actual listening voicing: Gain A bright remains connected; Gain B is
   // lifted in 90s only. The no-bright reference cannot expose this change.
   for(bool v:{false,true})for(double g:{.2,.6,1.}){
    Case c{v,b,sm,g,.4,false};
    for(int hz:{100,1000,4000,8000})emit(c,"native_response",.001,hz,measure(c,.001,hz));
    emit(c,"native_bright",.1,1000,measure(c,.1,1000));
   }
   return 0;
  }
  if(mode=="quick"){
   for(bool v:{false,true})for(double g:{.2,.6,1.})for(int hz:{100,1000,4000})emit({v,b,sm,g},"response",.001,hz,measure({v,b,sm,g},.001,hz));
   for(bool v:{false,true})for(double g:{.2,.6,1.})emit({v,b,sm,g},"drive",.1,1000,measure({v,b,sm,g},.1,1000));
   return 0;
  }
  if(mode!="matrix")throw std::runtime_error("Unknown mode");
  for(double gain:{.1,.2,.4,.6,.8,1.}){
   double target=0.;
   for(bool v:{false,true}){
    Case c{v,b,sm,gain};
    for(int hz:{50,100,200,500,1000,2000,4000,8000,10000})emit(c,"response",.001,hz,measure(c,.001,hz));
    for(double in:{.02,.1,.25}){auto r=measure(c,in,1000);emit(c,"drive",in,1000,r);if(!v&&in==.1)target=r.pre.rms();}
    emit(c,"imd",.035,700,measure(c,.035,700,true));
    // Listening settings are not silently changed by the diagnostic no-bright comparison.
    c.brightOff=false;emit(c,"native_bright",.1,1000,measure(c,.1,1000));
   }
   // Match the 90s PREAMP RMS by moving the physical master, not a digital pad.
   Case c{true,b,sm,gain};double lo=0.,hi=1.;double high=preRms(Case{true,b,sm,gain,hi},.1);
   if(target<=high){for(int i=0;i<13;++i){c.master=(lo+hi)*.5;if(preRms(c,.1)<target)lo=c.master;else hi=c.master;}c.master=(lo+hi)*.5;}
   else c.master=1.;
   auto r=measure(c,.1,1000);double err=20*log10(r.pre.rms()/target);emit(c,target<=high?"matched":"match_unreachable",.1,1000,r,target,err);
  }
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
