#define UHG_ISOLATION 1
#include "MixedRate.h"
#include <complex>
#include <iostream>
#include <iomanip>
#include <array>
#include <stdexcept>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063;
struct Meter{
 double sum=0,sq=0,peak=0;std::array<std::complex<double>,8> bins{};
 void add(double x,double p){if(!std::isfinite(x))throw std::runtime_error("nonfinite");sum+=x;sq+=x*x;peak=std::max(peak,std::abs(x));for(int h=1;h<=8;++h)bins[h-1]+=x*std::polar(1.,-h*p);}
 double rms(int n)const{return std::sqrt(std::max(0.,sq/n-(sum/n)*(sum/n)));}
 double fund(int n)const{return std::sqrt(2.)*std::abs(bins[0])/n;}
 double thd()const{double h=0.;for(int k=1;k<8;++k)h+=std::norm(bins[k]);return 100.*std::sqrt(h)/std::max(1e-18,std::abs(bins[0]));}
};
Controls config(int model,double volume){
 Controls c;c.reactiveLoad=ReactiveLoad::I;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.joseEra=JoseEra::Open;c.bass=c.mid=c.treble=c.presence=.5;c.stockHT=1;c.master=1.;c.gain=volume;c.joseGain2=0.;
 if(model<=2){c.vintage.enabled=true;c.vintage.masterBypass=true;c.gain=model==1?0.:volume;c.joseGain2=model==0?0.:volume;}
 else if(model<=5){c.preamp=PreampModel::BritishDiamond;c.ac50.architecture=0;c.ac50.masterBypass=true;c.stockHT=0;c.gain=model==4?0.:volume;c.joseGain2=model==3?0.:volume;c.ac50.bass2=c.ac50.treble2=.5;}
 else {c.gain=volume;c.master=.5;c.joseGain2=.5;}
 return c;
}
void run(int model,double knob,double in,int hz,bool powerOnly,bool resistive,bool split){
 uhg::processing::Split<Engine> e;e.prepare(fs,1,1,false);
 Engine single;single.prepare(fs);
 Controls c=config(model,knob);c.benchResistive=resistive;
 e.pre.controls=e.power.controls=single.controls=c;
 constexpr int warm=24000,n=9600;
 Meter pre,pia,pib,grida,gridb,spk;double watts=0.,piRail=0.,bplus=0.,v1plate=0.,v1cath=0.,v2plate=0.,v2cath=0.,fb=0.;
 for(int i=0;i<warm+n;++i){
  const double p=tau*hz*i/fs,x=in*std::sqrt(2.)*std::sin(p);
  double v=0.,y=0.;
  if(powerOnly){y=single.step(x,true);v=x;}
  else if(split){double hand[8]{};e.first(x/cal,hand);v=hand[0];y=e.second(hand);}
  else {y=single.step(x/cal);v=single.auditPreampVolts;}
  if(!std::isfinite(y))throw std::runtime_error("nonfinite output");
  if(i<warm)continue;
  auto& w=split&&!powerOnly?e.power:single;auto& a=split&&!powerOnly?e.pre:single;
  pre.add(v,p);pia.add(w.auditPiA,p);pib.add(w.auditPiB,p);grida.add(w.testGrid1,p);gridb.add(w.testGrid2,p);spk.add(w.fb,p);
  watts+=resistive?w.fb*w.fb/w.circuit.load:w.fb*w.coilI;
  piRail+=w.piSupplyNode;bplus+=w.supply;fb+=w.auditFeedbackVolts*w.auditFeedbackVolts;
  if(!powerOnly&&model<=2){int slot=model==1?1:0;v1plate+=a.vintagePreamp.tri[slot].plate;v1cath+=c.vintage.shared?a.vintagePreamp.sharedCath:a.vintagePreamp.tri[slot].cath;v2plate+=a.vintagePreamp.driver.plate;v2cath+=a.vintagePreamp.driver.cath;}
  if(!powerOnly&&model>=3&&model<=5){int slot=model==4?1:0;v1plate+=a.ac50Preamp.s[slot].plate;v1cath+=a.ac50Preamp.s[slot].cath;v2plate+=a.ac50Preamp.s[slot+2].plate;v2cath+=a.ac50Preamp.s[slot+2].cath;}
 }
 auto& w=split&&!powerOnly?e.power:single;
 std::cout<<"stage,"<<model<<','<<powerOnly<<','<<resistive<<','<<split<<','<<knob<<','<<in<<','<<hz<<','<<pre.rms(n)<<','<<pre.fund(n)<<','<<pre.thd()<<','<<pia.rms(n)<<','<<pib.rms(n)<<','<<pia.thd()<<','<<pib.thd()<<','<<grida.rms(n)<<','<<gridb.rms(n)<<','<<grida.peak<<','<<gridb.peak<<','<<spk.rms(n)<<','<<spk.thd()<<','<<watts/n<<','<<piRail/n<<','<<bplus/n<<','<<w.bias<<','<<std::sqrt(fb/n)<<','<<v1plate/n<<','<<v1cath/n<<','<<v2plate/n<<','<<v2cath/n<<','<<w.auditFeedbackExhausted<<'\n';
}
int main(int argc,char**argv){
 int m=std::stoi(argv[1]);std::cout<<std::setprecision(12);
 if(m<=6){
  for(double k:{.25,.5,.75,1.})for(double v:{.005,.025,.1,.25})run(m,k,v,1000,false,false,true);
  for(double v:{.025,.1})for(int hz:{100,400})run(m,.5,v,hz,false,false,true);
  for(double v:{.025,.1})run(m,.5,v,1000,false,false,false);
  if(m==0||m==1||m==3||m==4)for(double v:{.005,.025,.1,.25})run(m,.5,v,1000,false,true,true);
 }else {
  int model=m==7?0:m==8?3:6;
  for(bool res:{false,true})for(double v:{.05,.1,.25,.5,1.,2.,3.,4.,6.,8.,12.,16.,24.,32.})run(model,1.,v,1000,true,res,false);
 }
}
