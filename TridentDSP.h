#pragma once
#include "MixedRate.h"

namespace uhg::trident {
enum class Input { Mono, Left, Right };
inline double route(Input input,float l,float r,bool stereo) {
 if(!stereo)return l;
 return input==Input::Left?l:input==Input::Right?r:.5*(l+r);
}
inline std::array<float,2> pan(float p,float db,bool stereo) {
 const float gain=db<=-60.f?0.f:std::pow(10.f,db*.05f);
 if(!stereo)return {gain,0};
 p=std::clamp(p,-1.f,1.f);
 if(p==-1.f)return {gain,0};
 if(p==1.f)return {0,gain};
 const float angle=(p+1.f)*.7853981633974483f;
 return {gain*std::cos(angle),gain*std::sin(angle)};
}
struct Settings {
 double gain=.65,bass=.5,mid=.5,treble=.5,master=.35,presence=.5;
 bool enabled=true,solo=false,polarity=false,bypassCab=false;
 Input input=Input::Mono;
 float level=-9.f,pan=0.f,hp=70.f,lp=10000.f,delayMs=0.f;
};
inline Controls ampControls(int id,const Settings& s) {
 Controls c;
 c.light=true;c.feedbackPredictorTrial=true;c.reactiveLoad=ReactiveLoad::I;c.gain=s.gain;c.bass=s.bass;c.mid=s.mid;c.treble=s.treble;c.master=s.master;c.presence=s.presence;
 if(id==0){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyRed;}
 else if(id==1){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.velociraptor={false,false,VelociraptorVoicing::Modded80s,false,false};c.marshallModern=true;c.joseEra=JoseEra::Open;c.kongTight=false;}
 else {c.preamp=PreampModel::BritishDiamond;c.ac50.architecture=4;c.ac50.masterBypass=false;c.joseGain2=0.;}
 return c;
}
// One mono amp path per lane. No worker threads, duplicated stereo amp paths,
// or per-callback allocations. Fixed UHG Low (1x/1x) or Medium (2x/1x) build.
struct AmpLane {
 processing::Split<LightEngine> amp;
 void set(int id,const Settings& s){amp.pre.controls=amp.power.controls=ampControls(id,s);}
 void prepare(double rate,int id,const Settings& s,int preFactor=1){
  set(id,s);amp.prepare(rate,preFactor,1,false);
  // Establish DC bias and initialise the shared solvers off the audio callback.
  for(int i=0;i<int(rate*.025);++i)tick(0.);
 }
 double tick(double x){
  double volts[16]{};
  const int previousAA=aaTrial;aaTrial=1;
  amp.first(x,volts);const double y=amp.second(volts);aaTrial=previousAA;
  return std::isfinite(y)?y:0.;
 }
};
// Post-cab two-pole cascaded one-pole filters and manual phase/time alignment.
struct Post {
 double rate=48000,hpa=0,lpa=0,h1=0,h2=0,l1=0,l2=0;
 double midA=0,midB=0,presA=0,midLo=0,midHi=0,presLo=0;
 float midGain=0,presGain=0;
 std::vector<float> delay;size_t pos=0;
 double delaySamples=0,targetDelay=0,delayRamp=0;bool first=true;
 void prepare(double sr){
  rate=sr;delay.assign(size_t(std::ceil(.020*sr))+2,0.f);pos=0;first=true;
  h1=h2=l1=l2=midLo=midHi=presLo=0;
  midA=1-std::exp(-2*processing::pi*400/sr);midB=1-std::exp(-2*processing::pi*1600/sr);presA=1-std::exp(-2*processing::pi*3200/sr);
  delayRamp=1-std::exp(-1./(.020*sr));
 }
 void set(const Settings& s,bool boutique){
  hpa=1-std::exp(-2*processing::pi*std::clamp(double(s.hp),20.,rate*.45)/rate);
  lpa=1-std::exp(-2*processing::pi*std::clamp(double(s.lp),1000.,rate*.45)/rate);
  // Boutique circuit has no TMB mid pot or NFB presence. Explicit mixer EQ.
  midGain=boutique?float(std::pow(10.,(s.mid-.5)*12./20.)-1.):0;
  presGain=boutique?float(std::pow(10.,(s.presence-.5)*12./20.)-1.):0;
  targetDelay=std::clamp(double(s.delayMs),0.,20.)*.001*rate;
  if(first){delaySamples=targetDelay;first=false;}
 }
 float tick(float input){
  double x=input;
  h1+=hpa*(x-h1);x-=h1;h2+=hpa*(x-h2);x-=h2;
  l1+=lpa*(x-l1);l2+=lpa*(l1-l2);x=l2;
  midLo+=midA*(x-midLo);midHi+=midB*(x-midHi);x+=midGain*(midHi-midLo);
  presLo+=presA*(x-presLo);x+=presGain*(x-presLo);
  if(delay.empty())return float(x);
  delay[pos]=float(x);delaySamples+=delayRamp*(targetDelay-delaySamples);
  const auto n=size_t(delaySamples);const double f=delaySamples-n;
  const auto a=(pos+delay.size()-n)%delay.size(),b=(a+delay.size()-1)%delay.size();
  const float y=float(delay[a]*(1.-f)+delay[b]*f);
  pos=(pos+1)%delay.size();return y;
 }
};
struct MixRamp {
 std::array<float,2> current{},target{},step{};int frames=0,ramp=1;bool first=true;
 void prepare(double rate){ramp=std::max(1,int(rate*.02));first=true;frames=0;}
 void set(std::array<float,2> next){
  if(first){current=target=next;first=false;frames=0;return;}
  if(next==target)return;
  target=next;frames=ramp;for(int c=0;c<2;++c)step[c]=(target[c]-current[c])/ramp;
 }
 bool audible() const{return frames>0||current[0]!=0.f||current[1]!=0.f;}
 void mix(float x,float& l,float& r){
  if(frames>0){if(--frames==0)current=target;else for(int c=0;c<2;++c)current[c]+=step[c];}
  l+=x*current[0];r+=x*current[1];
 }
};
}
