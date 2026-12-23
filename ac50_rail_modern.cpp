#define UHG_ISOLATION
#include "MixedRate.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <vector>
#include <array>
#include <memory>
#include <string>
#include <complex>
#include <limits>
using namespace uhg;
constexpr int rate=48000,pf=4,wf=2;
constexpr double tau=6.2831853071795864769;
struct Model{std::string name;Controls c;};
std::vector<Model> models(){
 std::vector<Model> v;auto add=[&](std::string name,Controls c){c.gain=.45;c.joseGain2=.45;c.reactiveLoad=ReactiveLoad::I;v.push_back({name,c});};
 Controls b;b.preamp=PreampModel::BritishGold;b.joseEra=JoseEra::Open;b.joseArchitecture=BritishGoldArchitecture::BritishGold80s;add("Gold 80s 100W",b);
 b.vintage.enabled=true;b.vintage.fifty=true;b.vintage.masterBypass=false;add("Gold Vintage 50W",b);b.vintage.enabled=false;
 b.joseArchitecture=BritishGoldArchitecture::Godzilla;b.marshallModern=true;add("Godzilla",b);b.joseArchitecture=BritishGoldArchitecture::Velociraptor;add("Velociraptor 80s",b);
 Controls c;c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyOrange;add("Rectifier Vintage SS",c);c.rectoVoice=AmericanDiamondVoice::EarlyRed;add("Rectifier Modern SS",c);c.tubeRect=true;add("Rectifier Modern Valve",c);
 c={};c.preamp=PreampModel::AmericanWhite;add("American White",c);c.preamp=PreampModel::AmericanWhiteModern;add("White Modern 6L6",c);c.evhVoice=AmericanWhiteModernVoice::EL34Blue;add("White Modern EL34",c);
 c={};c.preamp=PreampModel::AmericanTight;add("American Tight KT88",c);
 c={};c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.linkPower=false;c.power=PowerModel::AmericanGrey;add("American Grey SLO power",c);
 c={};c.preamp=PreampModel::AmericanDiamond;c.linkPower=false;c.power=PowerModel::AmericanDiamondMini;add("Diamond Mini",c);
 c={};c.preamp=PreampModel::BritishDiamond;c.ac50.masterBypass=false;c.linkPower=false;c.power=PowerModel::BritishDiamond30;add("AC30 SS 32uF",c);c.tubeRect=true;c.ac30FilterUF=22;add("AC30CC 22uF",c);c.ac30FilterUF=44;add("AC30CC 44uF",c);
 c.linkPower=true;c.tubeRect=false;c.ac50ValveRect=true;add("AC50 MkII",c);c.ac50ValveRect=false;c.ac50Paraphase=true;add("AC50 MkIII",c);c.ac50Paraphase=false;add("AC50 MkIV",c);c.ac50Modern=true;add("AC50 Modern",c);c.ac50Modern=false;c.ac50Hundred=true;add("AC100",c);
 c={};c.preamp=PreampModel::BritishDiamond;c.ac50.architecture=4;c.ac50.masterBypass=false;add("Boutique Hot Cat",c);return v;
}
struct Cal{double plate,screen,peak1,plate1,screen1,peak2,plate2,screen2,L,R,Cs,Cp;bool native;};
std::array<double,2> idle(Controls c,int type,double peak){
 c.powerOnly=true;c.benchDirect=true;c.supplyTrial=type;c.supplyPeak=peak;c.master=0.;auto e=std::make_unique<Engine>();e->controls=c;e->prepare(rate);
 double p=0,s=0;for(int i=0;i<rate*7/10;++i){e->step(0.,true);if(i>=rate*6/10){p+=e->supply;s+=e->screen;}}return {p/(rate/10),s/(rate/10)};
}
Cal calibrate(Controls c){
 auto ref=idle(c,0,0.);Cal z{};z.plate=ref[0];z.screen=ref[1];auto calibrateOne=[&](int type,double& peak,double& p,double& s){peak=z.plate*1.1;for(int j=0;j<4;++j){auto x=idle(c,type,peak);p=x[0];s=x[1];if(j<3)peak+=1.08*(z.plate-p);}};
 calibrateOne(1,z.peak1,z.plate1,z.screen1);calibrateOne(2,z.peak2,z.plate2,z.screen2);
 auto e=std::make_unique<Engine>();e->controls=c;e->prepare(rate);e->step(0.,true);auto profile=e->supplyProfile(e->selectedPower(),e->circuit);z.L=profile.seriesL;z.R=profile.seriesR;z.Cs=profile.screenC;z.Cp=profile.plateC;z.native=profile.physicalScreen;return z;
}
Controls config(Controls c,const Cal& z,int variant,int mode,bool high){
 c.transformerTrial=variant==1||variant==4;c.supplyTrial=variant==2?1:variant>=3?2:0;c.supplyPeak=variant==2?z.peak1:z.peak2;
 c.light=mode==1;c.maxAccuracy=mode==2;c.master=high?.85:(c.ac50.architecture>=3?.005:.025);return c;
}
struct Cpu{double ns=0,replays=0,exhaust=0,checksum=0,worst=0;bool finite=true;};
template<class E> Cpu cpu(Controls c,const std::vector<double>& x){
 auto e=std::make_unique<processing::Split<E>>();e->pre.controls=e->power.controls=c;e->prepare(rate,pf,wf,false);aaTrial=0;
 auto tick=[&](double a){double v[16]{};e->first(a,v);return e->second(v);};
 for(int i=0;i<rate/10;++i)tick(x[i%x.size()]);
 auto calls=e->power.auditFeedbackCalls,exhaust=e->power.auditFeedbackExhausted;
 Cpu z;auto start=std::chrono::steady_clock::now();auto t=start;
 for(size_t i=0;i<x.size();++i){double y=tick(x[i]);z.checksum+=y*y;z.finite&=std::isfinite(y);if((i+1)%128==0){auto a=std::chrono::steady_clock::now();z.worst=std::max(z.worst,std::chrono::duration<double,std::nano>(a-t).count()/128);t=a;}}
 z.ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/x.size();z.replays=double(e->power.auditFeedbackCalls-calls)/(x.size()*wf);z.exhaust=double(e->power.auditFeedbackExhausted-exhaust)/(x.size()*wf);return z;
}
struct Tone{double ip=0,is=0,ichoke=0,imax=0,pre=0,peak=0;double fund=0,rms=0,thd=0,sideband=0,p=0,s=0,pi=0,pmin=1e9,pmax=-1e9,smin=1e9,smax=-1e9,flux=0,kcl=0,kvl=0,exhaust=0,residual=0,ratio=0;bool finite=true;};
Tone tone(Controls c,double freq){
 auto e=std::make_unique<processing::Split<Engine>>();e->pre.controls=e->power.controls=c;e->prepare(rate,pf,wf,false);aaTrial=0;auto tick=[&](double a){double v[16]{};e->first(a,v);return e->second(v);};
 int warm=rate*4/10,n=rate/10;for(int i=0;i<warm;++i)tick(.06*std::sin(tau*freq*i/rate));
 Tone z;std::array<std::complex<double>,13> d{};auto count=e->power.auditFeedbackExhausted;
 for(int i=0;i<n;++i){double y=tick(.06*std::sin(tau*freq*(i+warm)/rate));auto& p=e->power;z.rms+=y*y;z.peak=std::max(z.peak,std::abs(y));z.ip+=p.measuredPlate1+p.measuredPlate2;z.is+=p.measuredScreen;z.ichoke+=p.trialSupplyState.branchCurrent;z.imax=std::max(z.imax,p.trialSupplyState.branchCurrent);z.pre+=p.auditPreampVolts*p.auditPreampVolts;z.p+=p.supply;z.s+=p.screen;z.pi+=p.controls.ac50Paraphase?p.paraRail:p.piSupplyNode;z.pmin=std::min(z.pmin,p.supply);z.pmax=std::max(z.pmax,p.supply);z.smin=std::min(z.smin,p.screen);z.smax=std::max(z.smax,p.screen);z.flux=std::max(z.flux,std::abs(p.flux));z.kcl=std::max(z.kcl,p.trialSupplyState.kclError);z.kvl=std::max(z.kvl,p.trialSupplyState.kvlError);z.residual=std::max(z.residual,p.auditFeedbackResidual);z.finite&=std::isfinite(y)&&std::isfinite(p.supply)&&std::isfinite(p.screen)&&p.supply>0&&p.screen>0;for(int h=1;h<=10;++h)d[h]+=std::polar(y,-tau*h*freq*i/rate);d[11]+=std::polar(y,-tau*std::abs(freq-100)*i/rate);d[12]+=std::polar(y,-tau*(freq+100)*i/rate);}
 z.fund=2.*std::abs(d[1])/n;z.rms=std::sqrt(z.rms/n);double harm=0;for(int h=2;h<=10;++h)harm+=std::norm(d[h]);z.thd=100.*std::sqrt(harm)/std::max(std::abs(d[1]),1e-30);z.sideband=100.*std::sqrt(std::norm(d[11])+std::norm(d[12]))/std::max(std::abs(d[1]),1e-30);z.p/=n;z.s/=n;z.pi/=n;z.ip/=n;z.is/=n;z.ichoke/=n;z.pre=std::sqrt(z.pre/n);z.exhaust=double(e->power.auditFeedbackExhausted-count)/(n*wf);return z;
}


struct Burst{double attack=0,sustain=0,minPlate=1e9,minScreen=1e9,recovery=0,idlePlate=0,idleScreen=0;};
Burst burst(Controls c){
 auto e=std::make_unique<processing::Split<Engine>>();e->pre.controls=e->power.controls=c;e->prepare(rate,pf,wf,false);aaTrial=0;
 auto tick=[&](double a){double v[16]{};e->first(a,v);return e->second(v);};
 Burst b;for(int i=0;i<rate/2;++i)tick(0.);b.idlePlate=e->power.supply;b.idleScreen=e->power.screen;
 for(int i=0;i<rate/8;++i){double y=tick(.06*std::sin(tau*80*i/rate));if(i<rate/40)b.attack+=y*y;if(i>=rate/8-rate/40)b.sustain+=y*y;b.minPlate=std::min(b.minPlate,e->power.supply);b.minScreen=std::min(b.minScreen,e->power.screen);}
 for(int i=0;i<rate*3/10;++i)tick(0.);b.recovery=e->power.screen;
 b.attack=std::sqrt(b.attack/(rate/40));b.sustain=std::sqrt(b.sustain/(rate/40));return b;
}
int main(){
 std::cout<<std::setprecision(12)<<"model,variant,master,freq,iron,filter_uF,choke_H,choke_R,screen_R,pi_R,peak,thd,plate_mean,screen_mean,pi_rail,plate_pp,screen_pp,ip_total,is_total,choke_mean,choke_max,pre_rms,kcl,kvl,finite,cal_peak,idle_plate,idle_screen\n";
 for(auto& m:models()){
  if(m.name!="AC50 MkIII"&&m.name!="AC50 MkIV"&&m.name!="AC50 Modern")continue;
  const bool modern=m.name=="AC50 Modern";
  std::vector<std::string> variants=modern?std::vector<std::string>{"classic_iron","previous_modern","large_28H","large_32H"}:m.name=="AC50 MkIII"?std::vector<std::string>{"prior_10H","3H_220R","3H_116R","8H_116R","3H_screen470","3H_PI15k","3H_both"}:std::vector<std::string>{"prior_10H","8H_116R","8H_116R_64uF"};
  for(auto v:variants){
   auto c=m.c;c.ac50SupplyFilterOverride=modern?0.:32.;c.ac50IronOverride=2;
   if(modern){c.ac50ChokeOverride=8.;c.ac50ChokeDCROverride=116.;c.ac50IronOverride=v=="classic_iron"?2:v=="previous_modern"?3:v=="large_28H"?4:5;}
   else if(v!="prior_10H"){
    c.ac50ChokeOverride=v.find("8H")==0?8.:3.;c.ac50ChokeDCROverride=v=="3H_220R"?220.:116.;
    if(v=="3H_screen470"||v=="3H_both")c.ac50ScreenROverride=470.;
    if(v=="3H_PI15k"||v=="3H_both")c.ac50PiROverride=15000.;
    if(v=="8H_116R_64uF")c.ac50SupplyFilterOverride=64.;
   }
   auto z=calibrate(c);
   for(bool high:{false,true})for(double f:modern?std::vector<double>{40.,80.,220.,1000.}:std::vector<double>{80.,220.}){
    auto t=config(c,z,4,0,high);auto q=tone(t,f);
    std::cout<<m.name<<','<<v<<','<<(high?"high":"low")<<','<<f<<','<<c.ac50IronOverride<<','<<c.ac50SupplyFilterOverride<<','<<z.L<<','<<z.R<<','<<(c.ac50ScreenROverride>0.?c.ac50ScreenROverride:modern?1000.:100.)<<','<<(c.ac50PiROverride>0.?c.ac50PiROverride:22000.)<<','<<q.fund<<','<<q.thd<<','<<q.p<<','<<q.s<<','<<q.pi<<','<<q.pmax-q.pmin<<','<<q.smax-q.smin<<','<<q.ip<<','<<q.is<<','<<q.ichoke<<','<<q.imax<<','<<q.pre<<','<<q.kcl<<','<<q.kvl<<','<<q.finite<<','<<z.peak2<<','<<z.plate2<<','<<z.screen2<<std::endl;
   }
   if(modern){auto t=config(c,z,4,0,true);auto b=burst(t);std::cerr<<m.name<<','<<v<<','<<b.attack<<','<<b.sustain<<','<<b.idlePlate<<','<<b.idleScreen<<','<<b.minPlate<<','<<b.minScreen<<','<<b.recovery<<std::endl;}
  }
 }
}
