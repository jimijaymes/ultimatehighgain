#define UHG_ISOLATION
#include "MixedRate.h"
#include <iostream>
#include <iomanip>
#include <cstdint>
#include <cstring>
#include <string>
#include <stdexcept>
using namespace uhg;
static constexpr double tau=6.283185307179586, calibration=5.493063;
void config(Controls& c,bool velo,bool boost,bool smooth,double gain,bool modern,int cpu){
 c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.joseAdd=true;
 c.joseBias=ColdBias::Marshall;c.joseEra=JoseEra::Open;c.joseStageMode=boost?1:0;c.joseExtraStage=boost;
 c.gain=gain;c.joseGain2=std::log1p(80.*std::expm1(std::log(16.)*gain)/15.)/std::log(81.);
 c.brightMode=10;c.kongBright2=1;c.kongTrim=.5;c.kongBoostLevel=.7;c.kongSmooth=smooth?2:0;
 c.kongTight=false;c.midBoost=0;c.kongSlope=0;c.master=.25;c.bass=c.mid=c.treble=c.presence=.5;
 c.marshallModern=modern;c.eco=cpu==1;c.light=cpu==2;c.maxAccuracy=cpu==3;
 c.joseSAT=true;c.benchResistive=true;
#ifndef UHG_BASELINE
 if(velo){c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.velociraptor={boost,smooth};}
#endif
}
#ifndef UHG_BASELINE
void topology(){
 using Pot=VelociraptorCircuit::Pot;
 for(bool boost:{false,true})for(bool smooth:{false,true}){
  VelociraptorCircuit c({boost,smooth});const auto& s=c.spec.stages;
  int cold=boost?2:1,last=c.spec.count-1;
  if(c.spec.count!=(boost?4:3)||s[0].plateC!=0.||s[cold].rk!=10000.||s[cold].stopR!=110000.||s[cold].plateC!=500e-12||
    c.nodes[1].pot!=Pot::GainA||c.nodes[2].pot!=Pot::GainB||c.nodes[last].series!=100000.||
    s[last].plateC!=(smooth?470e-12:0.)||(boost&&(s[1].plateC!=470e-12||s[1].peakC!=(smooth?0.:220e-12)||c.nodes[3].pot!=Pot::BoostLevel)))
   throw std::runtime_error("Velociraptor topology invariant failed");
 }
 if(std::abs(audioPot(.5)-.1)>1e-12||std::abs(ac50AudioPot(.5)-.2)>1e-12)throw std::runtime_error("Ganged taper mismatch");
}
#endif
template<class E> void measure(bool velo,bool boost,bool smooth,double gain,double input,int hz,int path,bool modern,int cpu,bool contaminated=false,int variant=0,int voice=0,bool bright=false){
 E e;config(e.controls,velo,boost,smooth,gain,modern,cpu);
#ifndef UHG_BASELINE
 if(velo){e.controls.velociraptor.voicing=voice?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s;e.controls.velociraptor.bright=bright;}
 if(contaminated){e.controls.joseAdd=false;e.controls.joseBias=ColdBias::Soldano;e.controls.joseEra=JoseEra::Zener20;
  e.controls.joseStageMode=3;e.controls.joseExtraStage=false;e.controls.joseGain2=.17;e.controls.kongBright2=5;e.controls.brightMode=5;
  e.controls.kongTrim=.99;e.controls.kongBoostLevel=.01;e.controls.kongSmooth=3;e.controls.kongTight=true;e.controls.kongTitan=true;e.controls.kongLowHT=true;e.controls.kongCrunch=true;e.controls.kongHybrid=true;e.controls.midBoost=2;e.controls.eqShift=true;}
#endif
 if(!velo){
  if(variant==1){e.controls.joseAdd=false;e.controls.kongTight=true;e.controls.kongTrim=.67;}
  if(variant==2){e.controls.kongTitan=true;e.controls.kongSmooth=3;e.controls.kongSlope=1;}
  if(variant==3){e.controls.kongLowHT=true;e.controls.joseBias=ColdBias::Soldano;e.controls.joseStageMode=3;}
  if(variant==4){e.controls.kongCrunch=true;e.controls.joseStageMode=-1;e.controls.joseEra=JoseEra::Zener20;}
  if(variant==5){e.controls.kongHybrid=true;e.controls.eqShift=true;e.controls.midBoost=1;}
 }
 e.prepare(48000);
 processing::Split<E> split;
 if(path==2){split.pre.controls=split.power.controls=e.controls;split.prepare(48000,2,1,false);}
 auto sample=[&](double x){if(path==0)return e.processPreampOnly(x);if(path==1)return e.process(x);double volts[16]{};split.first(x,volts);return split.second(volts);};
 constexpr int warm=24000,n=9600;
 for(int i=0;i<warm;++i)sample(input*sin(tau*hz*i/48000.)/calibration);
 double re[11]{},im[11]{},ss=0,mean=0,peak=0;uint64_t hash=1469598103934665603ULL;
 for(int i=0;i<n;++i){double ph=tau*hz*i/48000.,y=sample(input*sin(ph)/calibration);if(!std::isfinite(y))throw std::runtime_error("Nonfinite audio");
  uint64_t bits;std::memcpy(&bits,&y,sizeof y);hash=(hash^bits)*1099511628211ULL;ss+=y*y;mean+=y;peak=std::max(peak,std::abs(y));
  for(int h=1;h<=10&&h*hz<24000;++h){re[h]+=y*cos(h*ph);im[h]+=y*sin(h*ph);}
 }
 double f=std::max(1e-15,hypot(re[1],im[1])),d=0;for(int h=2;h<=10;++h)d+=re[h]*re[h]+im[h]*im[h];
 double rms=sqrt(std::max(0.,ss/n-mean*mean/n/n));double reported=path==0?rms*30./.3981071705534972:rms;
 std::cout<<boost<<','<<smooth<<','<<gain<<','<<input<<','<<hz<<','<<path<<','<<modern<<','<<cpu<<','<<variant<<','<<rms<<','<<reported<<','<<sqrt(d)/f<<','<<peak;
 for(int h=2;h<=10;++h)std::cout<<','<<hypot(re[h],im[h])/f;
 std::cout<<','<<hash<<'\n';
 if(!(rms>0.)||!std::isfinite(reported))throw std::runtime_error("Silent or invalid output");
}
void run(bool velo,bool boost,bool smooth,double g,double input,int hz,int path,bool modern,int cpu,bool dirty=false,int variant=0,int voice=0,bool bright=false){
 if(cpu==2)measure<LightEngine>(velo,boost,smooth,g,input,hz,path,modern,cpu,dirty,variant,voice,bright);
 else measure<Engine>(velo,boost,smooth,g,input,hz,path,modern,cpu,dirty,variant,voice,bright);
}
int main(int argc,char** argv){
 try {
#ifndef UHG_BASELINE
 topology();
#endif
 const std::string mode=argc>1?argv[1]:"quick";
 const bool velo=mode!="godzilla";
 std::cout<<std::setprecision(17)<<"boost,smooth,gain,input_peak_V,hz,path,modern,cpu,variant,rms_digital,preamp_rms_V_or_digital,thd,peak_digital,H2,H3,H4,H5,H6,H7,H8,H9,H10,wavehash\n";
 if(mode=="quick"){for(bool boost:{false,true})for(bool smooth:{false,true})for(double g:{.2,.5,.7,1.})run(velo,boost,smooth,g,.1,1000,0,false,0);}
 else if(mode=="godzilla"){for(bool boost:{false,true})for(bool smooth:{false,true})for(int cpu:{0,1,2,3})for(int path:{0,1,2})run(false,boost,smooth,.7,.1,1000,path,true,cpu);
  for(int variant=1;variant<=5;++variant)for(int path:{0,1,2})run(false,true,true,.7,.1,1000,path,true,0,false,variant);}
 else if(mode=="all-voices"){for(int voice:{0,1})for(bool bright:{false,true})for(bool boost:{false,true})for(bool smooth:{false,true})for(int cpu:{0,1,2,3})for(int path:{0,1,2})run(true,boost,smooth,.7,.1,1000,path,true,cpu,false,voice*2+bright,voice,bright);}
 else if(mode=="modes"){for(bool boost:{false,true})for(bool smooth:{false,true})for(int cpu:{0,1,2,3})for(int path:{0,1,2})run(true,boost,smooth,.7,.1,1000,path,true,cpu);}
 else if(mode=="isolation"||mode=="contaminated"){for(bool boost:{false,true})for(bool smooth:{false,true})for(int path:{0,1,2})run(true,boost,smooth,.7,.1,1000,path,true,0,mode=="contaminated");}
 else if(mode=="matrix"){for(bool boost:{false,true})for(bool smooth:{false,true})for(double g:{.1,.2,.4,.5,.6,.7,.8,1.})for(double x:{.001,.1,.25})for(int hz:{100,1000,4000})for(int path:{0,1})run(true,boost,smooth,g,x,hz,path,true,0);}
 else if(mode=="response"){for(bool boost:{false,true})for(bool smooth:{false,true})for(double g:{.2,.5,.7,1.})for(int hz:{50,100,200,500,1000,2000,4000,8000,10000})run(true,boost,smooth,g,.001,hz,0,false,0);}
 else throw std::runtime_error("Unknown test mode");
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
