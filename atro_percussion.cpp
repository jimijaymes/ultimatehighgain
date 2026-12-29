#include "AtrociraptorTrial.h"
#include <cmath>
#include <iostream>
#include <iomanip>
#include <array>
#include <stdexcept>
using namespace uhg;
constexpr double fs=48000.,dt=1./fs,pi=3.141592653589793;
const char* names[]={"original","V1_4u7","V1_1u","boost_470n","warm_470n","warm_1k","warm_1k5","recovery_680n","recovery_1k","recovery_unbypassed","recovery_cc_2n2","recovery_stopper_220k","warm_1k_recovery_680n","warm_1k_recovery_unbypassed","recovery_1k_unbypassed","recovery_1k_cc_2n2","boost_2n2","warm_3n3","warm_3n3_rec_unbypassed","warm_1k5_rec_unbypassed","warm_1k5_V1_2u2","warm_1k5_V1_2u2_rec_unbypassed","warm_1k5_V1_1u_rec_unbypassed","warm_1k5_rec_680n","warm_2k2","warm_2k2_rec_unbypassed","boost_4k7","boost_2k2","warm_1k5_boost_4k7","warm_1k5_no_bypass"};
struct Model {
 AtrociraptorTrial a;
 static AtrociraptorTrialControls control(bool high,bool smooth=false,bool bright=false){
  return {AtrociraptorVoice::German,smooth,bright,high?AtrociraptorRecovery::High:AtrociraptorRecovery::Low};
 }
 Model(int id,bool high):a(control(high)){
  auto& p=a.circuit.p.stages;
  // Restore revision-4 baseline even if the trial header adopts a candidate.
  p[0].ck=47e-6;p[2].rk=680.;p[3].ck=2.2e-6;
  switch(id){
   case 1:p[0].ck=4.7e-6;break;
   case 2:p[0].ck=1e-6;break;
   case 3:p[1].ck=470e-9;break;
   case 4:p[2].ck=470e-9;break;
   case 5:p[2].rk=1000;break;
   case 6:p[2].rk=1500;break;
   case 7:p[3].ck=680e-9;break;
   case 8:p[3].rk=1000;break;
   case 9:p[3].ck=0;break;
   case 10:p[3].cc=2.2e-9;break;
   case 11:p[3].stopR=220e3;break;
   case 12:p[2].rk=1000;p[3].ck=680e-9;break;
   case 13:p[2].rk=1000;p[3].ck=0;break;
   case 14:p[3].rk=1000;p[3].ck=0;break;
   case 15:p[3].rk=1000;p[3].cc=2.2e-9;break;
   case 16:p[1].cc=2.2e-9;break;
   case 17:p[2].cc=3.3e-9;break;
   case 18:p[2].cc=3.3e-9;p[3].ck=0;break;
   case 19:p[2].rk=1500;p[3].ck=0;break;
   case 20:p[2].rk=1500;p[0].ck=2.2e-6;break;
   case 21:p[2].rk=1500;p[0].ck=2.2e-6;p[3].ck=0;break;
   case 22:p[2].rk=1500;p[0].ck=1e-6;p[3].ck=0;break;
   case 23:p[2].rk=1500;p[3].ck=680e-9;break;
   case 24:p[2].rk=2200;break;
   case 25:p[2].rk=2200;p[3].ck=0;break;
   case 26:p[1].rk=4700;break;
   case 27:p[1].rk=2200;break;
   case 28:p[2].rk=1500;p[1].rk=4700;break;
   case 29:p[2].rk=1500;p[2].ck=0;break;
  }
 }
 double render(double x,double gain){double y=a.process(x,400.,dt,gain,.5);if(!std::isfinite(y))throw std::runtime_error("nonfinite");return y;}
};
struct RMS {double s=0,ss=0;int n=0;void add(double y){s+=y;ss+=y*y;++n;}double value()const{return sqrt(std::max(0.,ss/n-s*s/(double(n)*n)));}};
double db(double a,double b){return 20*log10(std::max(1e-12,a)/std::max(1e-12,b));}
struct Harm {double thd,rms,h2,h3;};
Harm tone(int id,bool high,double gain,double freq=1000,double amp=.1){
 Model m(id,high);double re[21]{},im[21]{};RMS r;const int settle=9600,N=4800;int maxH=std::min(20,int(23000/freq));
 for(int k=0;k<settle+N;++k){double t=2*pi*freq*k*dt,y=m.render(amp*sin(t),gain);
  if(k>=settle){r.add(y);for(int h=1;h<=maxH;++h){re[h]+=y*cos(h*t);im[h]+=y*sin(h*t);}}}
 double total=0;for(int h=2;h<=maxH;++h)total+=re[h]*re[h]+im[h]*im[h];
 double f=std::max(1e-12,hypot(re[1],im[1]));
 return {100*sqrt(total)/f,r.value(),100*hypot(re[2],im[2])/f,100*hypot(re[3],im[3])/f};
}
double match(int id,bool high){double lo=.1,hi=1.;for(int i=0;i<10;++i){double g=(lo+hi)/2;if(tone(id,high,g).thd<35)lo=g;else hi=g;}return (lo+hi)/2;}
void test(int id,bool high,double gain,const char* condition){
 auto h=tone(id,high,gain),a=tone(id,high,gain,100,.001),b=tone(id,high,gain,250,.001),c=tone(id,high,gain,1000,.001),d=tone(id,high,gain,4000,.001);
 // 1kHz decaying sine to maintain continuity with prior test.
 Model decay(id,high);RMS s[15];
 for(int k=0;k<24000+14400;++k){int t=k-24000;double v=decay.render((t<0?0.:.1*exp(-t*dt/.15))*sin(2*pi*1000*t*dt),gain);if(t>=0)s[t/960].add(v);}
 // Synthetic low-string pluck, not audio capture: harmonic mixture, fundamental
 // with 75ms decay, harmonics decay more quickly (35ms/20ms). 1ms ramp.
 // Repeat at 100ms intervals: 60ms note, 40ms gap.
 Model pick(id,high);RMS p[4][10];double pk[4]{};
 for(int k=0;k<24000+19200;++k){
  int t=k-24000,n=std::max(0,t)/4800,j=std::max(0,t)%4800;double z=j*dt;
  double env=std::min(1.,z/.001)*std::clamp((.060-z)/.003,0.,1.);
  double x=t<0?0.:.16*env*(.65*exp(-z/.075)*sin(2*pi*100*z)+.25*exp(-z/.035)*sin(2*pi*200*z)+.1*exp(-z/.020)*sin(2*pi*400*z));
  double v=pick.render(x,gain);
  if(t>=0){p[n][j/480].add(v);if(j<960)pk[n]=std::max(pk[n],std::abs(v));}
 }
 // Single 100Hz constant burst to distinguish low-end initial level from body.
 Model burst(id,high);RMS l[8];
 for(int k=0;k<24000+7680;++k){int t=k-24000;double x=t<0?0.:.1*sin(2*pi*100*t*dt);double v=burst.render(x,gain);if(t>=0)l[t/960].add(v);}
 std::cout<<names[id]<<","<<high<<","<<condition<<","<<gain<<","<<h.thd<<","<<h.rms<<","<<h.h2<<","<<h.h3<<","<<db(a.rms,c.rms)<<","<<db(b.rms,c.rms)<<","<<db(d.rms,c.rms)<<","<<db(s[5].value(),s[0].value())<<","<<db(s[10].value(),s[0].value())<<","<<db(p[0][0].value(),p[0][3].value())<<","<<db(p[3][0].value(),p[3][3].value())<<","<<db(p[3][0].value(),p[0][0].value())<<","<<db(p[0][8].value(),p[0][0].value())<<","<<db(l[0].value(),l[4].value())<<","<<p[0][0].value()<<","<<pk[0]<<"\n";
}
int main(int argc,char**argv){
 std::cout<<"variant,high,condition,gain,thd,rms,h2,h3,100hz,250hz,4khz,decay100,decay200,pick_attack_body_first,pick_attack_body_fourth,pick_repeat_vs_first,pick_gap_vs_attack,low_burst_attack_body,pick_attack_rms,pick_peak\n"<<std::setprecision(8);
 if(argc>1&&std::string(argv[1])=="validate"){
  for(int id:{0,19,21,25})for(bool high:{false,true}){
   test(id,high,match(id,high),"matched35");test(id,high,.8,"gain8");test(id,high,.5,"gain5");test(id,high,1.,"gain10");
  }
 }else for(int id=argc>1?atoi(argv[1]):0;id<int(sizeof(names)/sizeof(*names));++id){test(id,false,match(id,false),"matched35");test(id,false,.8,"gain8");}
}
