#include "AtrociraptorTrial.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <array>
using namespace uhg;
constexpr double fs=48000.,dt=1./fs;
const double pi=acos(-1.);
const char* labels[]={"Atro Normal Low","Atro Normal High","Atro Crunch Low","Atro Crunch High","Atro German Low","Atro German High","Velo 80s Off","Velo 80s On","Velo 90s Off","Velo 90s On"};
AtrociraptorTrialControls config(int n){
 AtrociraptorTrialControls c;c.voice=static_cast<AtrociraptorVoice>(std::min(2,n/2));c.recovery=n%2?AtrociraptorRecovery::High:AtrociraptorRecovery::Low;return c;
}
struct Model {
 int n; AtrociraptorTrial a; Preamp v;
 explicit Model(int id):n(id),a(config(id)){
  v.velociraptor.voicing=id>=8?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s;
  v.velociraptor.boost=id==7||id==9;
 }
 double render(double x,double gain){
  double y=n<6?a.process(x,400.,dt,gain,.5):v.processVelociraptor(x,400.,dt,gain,.5,.5,.5,.5,false);
  if(!std::isfinite(y))throw std::runtime_error("nonfinite");
  return y;
 }
};
struct RMS { double s=0,ss=0;int n=0;void add(double y){s+=y;ss+=y*y;++n;}double value()const{return sqrt(std::max(0.,ss/n-s*s/(double(n)*n)));}};
double ratio(double a,double b){return 20*log10(std::max(1e-12,a)/std::max(1e-12,b));}
double thd(int n,double gain){
 Model m(n);double re[21]{},im[21]{};const int settle=12000,N=4800;
 for(int k=0;k<settle+N;++k){double t=2*pi*1000*k*dt,y=m.render(.1*sin(t),gain);
  if(k>=settle)for(int h=1;h<=20;++h){re[h]+=y*cos(h*t);im[h]+=y*sin(h*t);}}
 double total=0;for(int h=2;h<=20;++h)total+=re[h]*re[h]+im[h]*im[h];
 return 100*sqrt(total)/std::max(1e-12,hypot(re[1],im[1]));
}
void dynamics(int id,double gain,const char* condition,double distortion){
 // 20ms non-overlapping windows, 1000Hz integer periods. Use AC RMS.
 Model burst(id);RMS windows[8];
 for(int k=0;k<24000+7680;++k){
  int t=k-24000; double y=burst.render((t>=0?.1:0.)*sin(2*pi*1000*k*dt),gain);
  if(t>=0)windows[t/960].add(y);
 }
 // Continuous weak probe, a 120ms overload, then return to identical level.
 Model pump(id);RMS base,post[10];
 for(int k=0;k<24000+5760+9600;++k){
  int t=k-24000;double amp=t>=0&&t<5760?.3:.02;double y=pump.render(amp*sin(2*pi*1000*k*dt),gain);
  if(t<0&&t>=-4800)base.add(y);
  if(t>=5760)post[(t-5760)/960].add(y);
 }
 // A decaying sinusoid is deliberately not music; compare sustained body vs
 // input decay (initial 100mV, 150ms time constant).
 Model dec(id);RMS d[15];
 for(int k=0;k<24000+14400;++k){int t=k-24000;
  double amp=t<0?0.:.1*exp(-t*dt/.15);
  double y=dec.render(amp*sin(2*pi*1000*k*dt),gain);if(t>=0)d[t/960].add(y);}
 std::cout<<labels[id]<<","<<condition<<","<<gain<<","<<distortion<<","<<ratio(windows[4].value(),windows[0].value())<<","<<ratio(windows[7].value(),windows[0].value());
 for(int i:{0,1,2,4,7,9})std::cout<<","<<ratio(post[i].value(),base.value());
 std::cout<<","<<ratio(d[5].value(),d[0].value())<<","<<ratio(d[10].value(),d[0].value())<<"\n";
}
int main(){
 std::cout<<"mode,condition,gain,thd,bloom_80_100ms_db,bloom_140_160ms_db,probe_0_20,probe_20_40,probe_40_60,probe_80_100,probe_140_160,probe_180_200,decay_100_120,decay_200_220\n"<<std::setprecision(9);
 for(int id=0;id<10;++id){
  double lo=.1,hi=1.;
  for(int i=0;i<11;++i){double mid=(lo+hi)*.5;if(thd(id,mid)<35.)lo=mid;else hi=mid;}
  double matched=(lo+hi)*.5;
  dynamics(id,.5,"gain5",thd(id,.5));
  dynamics(id,matched,"matched35",thd(id,matched));
  dynamics(id,.8,"gain8",thd(id,.8));
 }
}
