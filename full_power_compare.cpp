#define UHG_ISOLATION
#define uhg prod_uhg
#include "production/MixedRate.h"
#undef uhg
#include "trial/MixedRate.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <complex>
#include <memory>
#include <type_traits>
#include <ctime>
constexpr int rate=48000,pf=4,wf=2;
constexpr double tau=6.2831853071795864769;
template<class Controls> std::vector<std::pair<std::string,Controls>> models(){
 using P=decltype(Controls{}.preamp);using A=decltype(Controls{}.joseArchitecture);using R=decltype(Controls{}.rectoVoice);using E=decltype(Controls{}.evhVoice);using W=decltype(Controls{}.power);
 std::vector<std::pair<std::string,Controls>> v;auto add=[&](std::string name,Controls c){c.gain=.45;c.joseGain2=.45;c.reactiveLoad=decltype(c.reactiveLoad)::I;v.push_back({name,c});};
 Controls b;b.preamp=P::BritishGold;b.joseEra=decltype(b.joseEra)::Open;b.joseArchitecture=A::BritishGold80s;add("Gold 80s 100W",b);
 b.vintage.enabled=true;b.vintage.fifty=true;b.vintage.masterBypass=false;add("Gold Vintage 50W",b);b.vintage.fifty=false;add("Gold Vintage 100W",b);b.vintage.enabled=false;
 b.joseArchitecture=A::Jose;add("Gold Modded 80s",b);
 b.joseArchitecture=A::Godzilla;b.marshallModern=true;add("Godzilla",b);b.joseArchitecture=A::Velociraptor;add("Velociraptor 80s",b);b.velociraptor.voicing=decltype(b.velociraptor.voicing)::Nineties;add("Velociraptor 90s",b);
 Controls c;c.preamp=P::AmericanDiamond;c.rectoVoice=R::EarlyOrange;add("Rectifier Vintage SS",c);c.rectoVoice=R::EarlyRed;add("Rectifier Modern SS",c);c.tubeRect=true;add("Rectifier Modern Valve",c);
 c={};c.preamp=P::AmericanWhite;add("American White",c);c.preamp=P::AmericanWhiteModern;add("White Modern 6L6",c);c.evhVoice=E::EL34Blue;add("White Modern EL34",c);
 c={};c.preamp=P::AmericanTight;add("American Tight KT88",c);
 c={};c.preamp=P::BritishGold;c.joseArchitecture=A::BritishGold80s;c.linkPower=false;c.power=W::AmericanGrey;add("American Grey SLO power",c);
 c={};c.preamp=P::AmericanDiamond;c.linkPower=false;c.power=W::AmericanDiamondMini;add("Diamond Mini",c);
 c={};c.preamp=P::BritishDiamond;c.ac50.masterBypass=false;c.linkPower=false;c.power=W::BritishDiamond30;add("AC30 SS 32uF",c);c.tubeRect=true;add("AC30CC 22uF",c);add("AC30CC 44uF",c);
 c.linkPower=true;c.tubeRect=false;c.ac50ValveRect=true;add("AC50 MkII",c);c.ac50ValveRect=false;c.ac50Paraphase=true;add("AC50 MkIII",c);c.ac50Paraphase=false;add("AC50 MkIV",c);c.ac50Modern=true;add("AC50 Modern",c);c.ac50Modern=false;c.ac50Hundred=true;add("AC100",c);
 c={};c.preamp=P::BritishDiamond;c.ac50.architecture=3;c.ac50.masterBypass=false;add("Boutique SS",c);c.tubeRect=true;add("Boutique Valve",c);c.ac50.architecture=4;c.tubeRect=false;add("Boutique HG SS",c);c.tubeRect=true;add("Boutique HG Valve",c);return v;
}
template<class C> C quality(C c,int mode,bool high){
 c.master=high?.85:.05;c.light=mode==1;c.maxAccuracy=mode==2;return c;
}
uhg::Controls trialConfig(uhg::Controls c,const std::string& name,int v,double peak){
 c.transformerTrial=v==1||v==3;c.supplyTrial=v>=2?2:0;c.supplyPeak=peak;
 c.highGainReferenceTrial=c.transformerTrial;
 c.boutiqueReferenceTrial=name.find("Boutique")==0;
 if(name=="Rectifier Vintage SS"&&c.transformerTrial)c.ironProfileOverride=5;
 if(name.find("AC50")==0){
  if(c.transformerTrial){c.ironProfileOverride=name=="AC50 Modern"?3:1;c.ironParasitics=true;c.ironLeakageH=name=="AC50 Modern"?.0065:.018;}
  if(c.supplyTrial){
   c.ac50ChokeOverride=name=="AC50 MkIII"?3.:8.;c.ac50ChokeDCROverride=116.;
   if(name!="AC50 Modern")c.ac50SupplyFilterOverride=32.;
   if(name=="AC50 MkIII"){c.ac50ScreenROverride=470.;c.ac50PiROverride=15000.;c.ac50BiasOverride=-41.2594864;}
  }
 }
 if(name=="AC30CC 22uF")c.ac30FilterUF=22.;
 if(name=="AC30CC 44uF")c.ac30FilterUF=44.;
 return c;
}
struct Idle {double plate=0,screen=0,plateMA=0,screenMA=0;};
template<class E,class C> Idle idle(C c){
 c.master=0.;c.powerOnly=true;c.benchDirect=true;
 auto e=std::make_unique<E>();e->controls=c;e->prepare(rate*wf);
 Idle z;constexpr int sr=rate*wf,n=sr/10;
 for(int i=0;i<sr*5/10;++i){e->step(0.,true);if(i>=sr*4/10){z.plate+=e->supply;z.screen+=e->screen;z.plateMA+=(e->measuredPlate1+e->measuredPlate2)*e->circuit.pairs*1000.;z.screenMA+=e->measuredScreen*1000.;}}
 z.plate/=n;z.screen/=n;z.plateMA/=n;z.screenMA/=n;return z;
}
struct Cpu{double ns=0,threadNs=0,worst=0,replays=0,exhaust=0,checksum=0;bool finite=true;};
template<class Split,class C> Cpu cpu(C c,const std::vector<double>& x){
 auto e=std::make_unique<Split>();e->pre.controls=e->power.controls=c;e->prepare(rate,pf,wf,false);
 auto tick=[&](double a){double v[16]{};e->first(a,v);return e->second(v);};
 for(int i=0;i<2400;++i)tick(x[i%x.size()]);
 auto calls=e->power.auditFeedbackCalls,exhaust=e->power.auditFeedbackExhausted;
 Cpu z;auto start=std::chrono::steady_clock::now(),t=start;timespec ts0{},ts1{};clock_gettime(CLOCK_THREAD_CPUTIME_ID,&ts0);
 for(size_t i=0;i<x.size();++i){double y=tick(x[i]);z.checksum+=y*y;z.finite&=std::isfinite(y);if((i+1)%128==0){auto a=std::chrono::steady_clock::now();z.worst=std::max(z.worst,std::chrono::duration<double,std::nano>(a-t).count()/128);t=a;}}
 clock_gettime(CLOCK_THREAD_CPUTIME_ID,&ts1);z.ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/x.size();
 z.threadNs=((ts1.tv_sec-ts0.tv_sec)*1e9+ts1.tv_nsec-ts0.tv_nsec)/x.size();
 z.replays=double(e->power.auditFeedbackCalls-calls)/(x.size()*wf);z.exhaust=double(e->power.auditFeedbackExhausted-exhaust)/(x.size()*wf);return z;
}
struct Tone{double fund=0,rms=0,thd=0,h2=0,h3=0,sideband=0,p=0,s=0,pi=0,pmin=1e9,pmax=-1e9,smin=1e9,smax=-1e9,flux=0,plateMA=0,screenMA=0,exhaust=0,kcl=0,kvl=0;bool finite=true;};
template<class Split,class C> Tone tone(C c,double freq){
 auto e=std::make_unique<Split>();e->pre.controls=e->power.controls=c;e->prepare(rate,pf,wf,false);auto tick=[&](double a){double v[16]{};e->first(a,v);return e->second(v);};
 constexpr int warm=rate/5,n=rate/10;for(int i=0;i<warm;++i)tick(.06*std::sin(tau*freq*i/rate));
 Tone z;std::array<std::complex<double>,13>d{};auto count=e->power.auditFeedbackExhausted;
 for(int i=0;i<n;++i){double y=tick(.06*std::sin(tau*freq*(i+warm)/rate));auto& p=e->power;z.rms+=y*y;z.p+=p.supply;z.s+=p.screen;z.pi+=p.controls.ac50Paraphase?p.paraRail:p.piSupplyNode;z.plateMA+=(p.measuredPlate1+p.measuredPlate2)*p.circuit.pairs*1000.;z.screenMA+=p.measuredScreen*1000.;z.pmin=std::min(z.pmin,p.supply);z.pmax=std::max(z.pmax,p.supply);z.smin=std::min(z.smin,p.screen);z.smax=std::max(z.smax,p.screen);z.flux=std::max(z.flux,std::abs(p.flux));z.finite&=std::isfinite(y)&&std::isfinite(p.supply)&&std::isfinite(p.screen)&&p.supply>0&&p.screen>0;
  if constexpr(std::is_same_v<C,uhg::Controls>){z.kcl=std::max(z.kcl,p.trialSupplyState.kclError);z.kvl=std::max(z.kvl,p.trialSupplyState.kvlError);}
  for(int h=1;h<=10&&h*freq<rate*.5;++h)d[h]+=std::complex<double>(y*cos(tau*h*freq*i/rate),-y*sin(tau*h*freq*i/rate));
  for(int j=0;j<2;++j){double f=std::abs(freq+(j?100.:-100.));d[11+j]+=std::complex<double>(y*cos(tau*f*i/rate),-y*sin(tau*f*i/rate));}
 }
 z.fund=2.*std::abs(d[1])/n;z.rms=std::sqrt(z.rms/n);double harm=0;for(int h=2;h<=10;++h)harm+=std::norm(d[h]);const double den=std::max(std::abs(d[1]),1e-30);z.thd=100.*std::sqrt(harm)/den;z.h2=100.*std::abs(d[2])/den;z.h3=100.*std::abs(d[3])/den;z.sideband=100.*std::sqrt(std::norm(d[11])+std::norm(d[12]))/den;z.p/=n;z.s/=n;z.pi/=n;z.plateMA/=n;z.screenMA/=n;z.exhaust=double(e->power.auditFeedbackExhausted-count)/(n*wf);return z;
}
using PS=prod_uhg::processing::Split<prod_uhg::Engine>;
using PL=prod_uhg::processing::Split<prod_uhg::LightEngine>;
using TS=uhg::processing::Split<uhg::Engine>;
using TL=uhg::processing::Split<uhg::LightEngine>;
int main(int argc,char**argv){
 const std::string dir=argc>1?argv[1]:".";
 const std::string phase=argc>2?argv[2]:"all";
 std::ofstream cal(dir+"/calibration.csv"),cf(dir+"/cpu.csv"),tf(dir+"/tone.csv");
 cal<<std::setprecision(12)<<"model,prod_plate,prod_screen,prod_plate_mA,prod_screen_mA,supply_peak,full_plate,full_screen,full_plate_mA,full_screen_mA,choke_H,choke_R,plate_C,screen_C,physical_screen,calibration\n";
 cf<<std::setprecision(12)<<"model,mode,master,variant,median_wall_ns,median_thread_ns,realtime_pct,worst128_ns,replays,exhaust,finite,min_ns,max_ns\n";
 tf<<std::setprecision(12)<<"model,mode,master,variant,hz,fund,rms,thd_pct,h2_pct,h3_pct,sideband_pct,plate,screen,pi,plate_pkpk,screen_pkpk,flux,plate_mA,screen_mA,exhaust,kcl,kvl,finite\n";
 auto p=models<prod_uhg::Controls>();auto t=models<uhg::Controls>();
 std::vector<double>x(2432);for(size_t i=0;i<x.size();++i)x[i]=.06*(sin(tau*82.*i/rate)+.5*sin(tau*221.*i/rate)+.2*sin(tau*892.*i/rate))/1.7;
 std::vector<double> peaks;
 for(size_t j=0;j<p.size();++j){
  const auto& name=p[j].first;auto pc=p[j].second;auto tc=t[j].second;
  Idle ref=idle<prod_uhg::Engine>(pc);double peak=ref.plate*1.08;std::string method="idle-plate matched";
  if(name=="AC50 MkIII"){peak=482.94650807;method="schematic-informed bias and supply";}
  else if(name.find("Boutique")==0){peak=325.*sqrt(2.);method="Stray Cat 325VAC reference";}
  else for(int k=0;k<3;++k){auto r=idle<uhg::Engine>(trialConfig(tc,name,2,peak));peak+=1.08*(ref.plate-r.plate);}
  peaks.push_back(peak);
  auto full=trialConfig(tc,name,3,peak);auto r=idle<uhg::Engine>(full);
  auto e=std::make_unique<uhg::Engine>();e->controls=full;e->prepare(rate*wf);e->step(0.,true);auto q=e->supplyProfile(e->selectedPower(),e->circuit);
  cal<<name<<','<<ref.plate<<','<<ref.screen<<','<<ref.plateMA<<','<<ref.screenMA<<','<<peak<<','<<r.plate<<','<<r.screen<<','<<r.plateMA<<','<<r.screenMA<<','<<q.seriesL<<','<<q.seriesR<<','<<q.plateC<<','<<q.screenC<<','<<q.physicalScreen<<','<<method<<std::endl;
  std::cerr<<"calibrated "<<name<<std::endl;
 }
 if(phase!="tone") for(size_t j=0;j<p.size();++j){
  const auto& name=p[j].first;auto pc=p[j].second;auto tc=t[j].second;double peak=peaks[j];
  for(int mode:{0,1,2})for(bool high:{false,true}){
   std::array<std::array<Cpu,3>,4>a{};
   for(int rep=0;rep<3;++rep)for(int n=0;n<4;++n){int v=(rep+n)%4;
    if(v==0){auto c=quality(pc,mode,high);a[v][rep]=mode==1?cpu<PL>(c,x):cpu<PS>(c,x);}
    else{auto c=quality(trialConfig(tc,name,v,peak),mode,high);a[v][rep]=mode==1?cpu<TL>(c,x):cpu<TS>(c,x);}
   }
   for(int v=0;v<4;++v){auto b=a[v];std::sort(b.begin(),b.end(),[](auto a,auto b){return a.threadNs<b.threadNs;});auto z=b[1];bool finite=true;double worst=0;for(auto b:a[v]){finite&=b.finite;worst=std::max(worst,b.worst);}
    cf<<name<<','<<mode<<','<<(high?"high":"low")<<','<<v<<','<<z.ns<<','<<z.threadNs<<','<<z.threadNs*rate/1e7<<','<<worst<<','<<z.replays<<','<<z.exhaust<<','<<finite<<','<<b[0].threadNs<<','<<b[2].threadNs<<std::endl;
   }
  }
  std::cerr<<"CPU "<<name<<std::endl;
 }
 if(phase!="cpu")for(size_t j=0;j<p.size();++j){
  const auto& name=p[j].first;auto pc=p[j].second;auto tc=t[j].second;double peak=peaks[j];
  for(bool high:{false,true})for(int v:{0,1,2,3})for(double freq:{40.,80.,1000.,8000.}){
   auto z=v==0?tone<PS>(quality(pc,0,high),freq):tone<TS>(quality(trialConfig(tc,name,v,peak),0,high),freq);
   tf<<name<<",0,"<<(high?"high":"low")<<','<<v<<','<<freq<<','<<z.fund<<','<<z.rms<<','<<z.thd<<','<<z.h2<<','<<z.h3<<','<<z.sideband<<','<<z.p<<','<<z.s<<','<<z.pi<<','<<z.pmax-z.pmin<<','<<z.smax-z.smin<<','<<z.flux<<','<<z.plateMA<<','<<z.screenMA<<','<<z.exhaust<<','<<z.kcl<<','<<z.kvl<<','<<z.finite<<std::endl;
  }
  std::cerr<<"tone "<<name<<std::endl;
 }
}
