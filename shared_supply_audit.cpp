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
struct Tone{double fund=0,rms=0,thd=0,sideband=0,p=0,s=0,pi=0,pmin=1e9,pmax=-1e9,smin=1e9,smax=-1e9,flux=0,kcl=0,kvl=0,exhaust=0,residual=0,ratio=0;bool finite=true;};
Tone tone(Controls c,double freq){
 auto e=std::make_unique<processing::Split<Engine>>();e->pre.controls=e->power.controls=c;e->prepare(rate,pf,wf,false);aaTrial=0;auto tick=[&](double a){double v[16]{};e->first(a,v);return e->second(v);};
 int warm=rate*4/10,n=rate/10;for(int i=0;i<warm;++i)tick(.06*std::sin(tau*freq*i/rate));
 Tone z;std::array<std::complex<double>,13> d{};auto count=e->power.auditFeedbackExhausted;
 for(int i=0;i<n;++i){double y=tick(.06*std::sin(tau*freq*(i+warm)/rate));auto& p=e->power;z.rms+=y*y;z.p+=p.supply;z.s+=p.screen;z.pi+=p.piSupplyNode;z.pmin=std::min(z.pmin,p.supply);z.pmax=std::max(z.pmax,p.supply);z.smin=std::min(z.smin,p.screen);z.smax=std::max(z.smax,p.screen);z.flux=std::max(z.flux,std::abs(p.flux));z.kcl=std::max(z.kcl,p.trialSupplyState.kclError);z.kvl=std::max(z.kvl,p.trialSupplyState.kvlError);z.residual=std::max(z.residual,p.auditFeedbackResidual);z.finite&=std::isfinite(y)&&std::isfinite(p.supply)&&std::isfinite(p.screen)&&p.supply>0&&p.screen>0;for(int h=1;h<=10;++h)d[h]+=std::polar(y,-tau*h*freq*i/rate);d[11]+=std::polar(y,-tau*std::abs(freq-100)*i/rate);d[12]+=std::polar(y,-tau*(freq+100)*i/rate);}
 z.fund=2.*std::abs(d[1])/n;z.rms=std::sqrt(z.rms/n);double harm=0;for(int h=2;h<=10;++h)harm+=std::norm(d[h]);z.thd=100.*std::sqrt(harm)/std::max(std::abs(d[1]),1e-30);z.sideband=100.*std::sqrt(std::norm(d[11])+std::norm(d[12]))/std::max(std::abs(d[1]),1e-30);z.p/=n;z.s/=n;z.pi/=n;z.exhaust=double(e->power.auditFeedbackExhausted-count)/(n*wf);return z;
}
int main(int argc,char**argv){
 auto ms=models();std::string dir=argc>1?argv[1]:".";
 std::ofstream cal(dir+"/calibration.csv"),co(dir+"/cpu.csv"),to(dir+"/tone.csv");cal<<std::setprecision(12);co<<std::setprecision(12);to<<std::setprecision(12);
 cal<<"model,baseline_plate,baseline_screen,peak1,plate1,screen1,peak2,plate2,screen2,choke_H,series_R,screen_C,plate_C,native_network\n";
 co<<"model,master,mode,variant,ns_per_sample,realtime_percent,replays_per_power_sample,exhaust_fraction,worst_128_ns_per_sample,finite\n";
 to<<"model,master,frequency,variant,fundament_peak,rms,thd_percent,sideband_percent,plate_mean,screen_mean,pi_mean,plate_min,plate_max,screen_min,screen_max,peak_flux,kcl_error_amp,kvl_error_volts,exhaust_fraction,max_feedback_residual,finite\n";
 std::vector<double>x(rate*6/100);for(size_t i=0;i<x.size();++i)x[i]=.06*(.8*std::sin(tau*110*i/rate)+.2*std::sin(tau*191*i/rate));
 for(auto& m:ms){
  auto z=calibrate(m.c);cal<<m.name<<','<<z.plate<<','<<z.screen<<','<<z.peak1<<','<<z.plate1<<','<<z.screen1<<','<<z.peak2<<','<<z.plate2<<','<<z.screen2<<','<<z.L<<','<<z.R<<','<<z.Cs<<','<<z.Cp<<','<<z.native<<std::endl;
  std::cerr<<m.name<<" calibrated; testing\n";
  for(bool high:{false,true})for(int mode:{0,1,2}){
   std::array<std::array<Cpu,3>,5> runs;
   for(int repeat=0;repeat<3;++repeat)for(int j=0;j<5;++j){int v=(repeat%2?4-j:j);auto c=config(m.c,z,v,mode,high);runs[v][repeat]=mode==1?cpu<LightEngine>(c,x):cpu<Engine>(c,x);}
   for(int v=0;v<5;++v){auto& a=runs[v];std::sort(a.begin(),a.end(),[](auto a,auto b){return a.ns<b.ns;});auto q=a[1];co<<m.name<<','<<(high?"high":"low")<<','<<mode<<','<<v<<','<<q.ns<<','<<q.ns*rate/1e7<<','<<q.replays<<','<<q.exhaust<<','<<std::max({a[0].worst,a[1].worst,a[2].worst})<<','<<(a[0].finite&&a[1].finite&&a[2].finite)<<std::endl;}
  }
  for(bool high:{false,true})for(double freq:{80.,220.})for(int v=0;v<5;++v){auto q=tone(config(m.c,z,v,0,high),freq);to<<m.name<<','<<(high?"high":"low")<<','<<freq<<','<<v<<','<<q.fund<<','<<q.rms<<','<<q.thd<<','<<q.sideband<<','<<q.p<<','<<q.s<<','<<q.pi<<','<<q.pmin<<','<<q.pmax<<','<<q.smin<<','<<q.smax<<','<<q.flux<<','<<q.kcl<<','<<q.kvl<<','<<q.exhaust<<','<<q.residual<<','<<q.finite<<std::endl;}
  std::cerr<<m.name<<" completed\n";
 }
}
