#define UHG_ISOLATION
#include "MixedRate.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <chrono>
int main(){
 constexpr int fs=48000,n=4800;constexpr double tau=6.283185307179586;
 bool good=true;
 std::cout<<std::setprecision(8)<<"architecture,power,channel,hz,drive,pre1_rms,pre2_rms,output_rms,fundamental,thd,watts,ef86_plate_mA,ef86_screen,ef86_cathode,us_per_sample,finite\n";
 for(int id=0;id<5;++id)for(int pow=0;pow<3;++pow)for(int chan=0;chan<3;++chan)for(int hz:{100,1000,4000})for(double drive:{.025,.1,.4}){
 uhg::Engine e;auto& c=e.controls;c.linkPower=false;c.power=pow==2?uhg::PowerModel::Boutique:uhg::PowerModel::BritishDiamond50;c.ac50Modern=pow==1;c.preamp=uhg::PreampModel::BritishDiamond;c.ac50.architecture=id;c.ac50.masterBypass=false;c.gain=id==1||id==2?.7:chan==1?0.:.7;c.joseGain2=id==1||id==2?.7:chan==0?0.:.7;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.ac50CutEnabled=true;c.ac50Cut=.5;c.benchResistive=true;
 e.prepare(fs);for(int i=0;i<12000;++i)e.process(drive*sin(tau*hz*i/fs)/5.493063);
 double re[6]{},im[6]{},ss=0,pre=0,pre2=0,watts=0,sum=0;bool finite=true;
 auto begin=std::chrono::steady_clock::now();
 for(int i=0;i<n;++i){double ph=tau*hz*i/fs,y=e.process(drive*sin(ph)/5.493063),v=e.fb;finite=finite&&std::isfinite(v)&&std::isfinite(y);ss+=v*v;sum+=v;pre+=e.auditPreampVolts*e.auditPreampVolts;pre2+=e.ac50Preamp.strayNormal*e.ac50Preamp.strayNormal;for(int h=1;h<=5;++h){re[h]+=v*cos(h*ph);im[h]+=v*sin(h*ph);}}
 auto end=std::chrono::steady_clock::now();double f=hypot(re[1],im[1]),harm=0;for(int h=2;h<=5;++h)harm+=re[h]*re[h]+im[h]*im[h];
 watts=(ss/n-sum*sum/n/n)/e.circuit.load;
 good=good&&finite&&(ss/n)>1e-12;
 std::cout<<id<<','<<pow<<','<<chan<<','<<hz<<','<<drive<<','<<sqrt(pre/n)<<','<<sqrt(pre2/n)<<','<<sqrt(ss/n)<<','<<2*f/n<<','<<sqrt(harm)/std::max(1e-15,f)<<','<<watts<<','<<1000*e.ac50Preamp.ef86.current<<','<<e.ac50Preamp.ef86.screen<<','<<e.ac50Preamp.ef86.cath<<','<<std::chrono::duration<double,std::micro>(end-begin).count()/n<<','<<finite<<'\n';
 }
 // Mixed-rate smoke check: channel 2 only must not disappear in the handoff.
 for(int id:{3,4}){uhg::processing::Split<uhg::Engine> s;s.prepare(fs,4,2,false);auto& c=s.pre.controls;c.preamp=uhg::PreampModel::BritishDiamond;c.ac50.architecture=id;c.gain=0.;c.joseGain2=.8;c.master=.5;s.power.controls=c;double ss=0;for(int i=0;i<12000;++i){double v[16]{};s.first(.02*sin(tau*1000*i/fs),v);double y=s.second(v);if(i>6000)ss+=y*y;good=good&&std::isfinite(y);}std::cerr<<"mixed channel2 architecture "<<id<<" rms "<<sqrt(ss/5999.)<<'\n';good=good&&ss>1e-12;}
 return good?0:1;
}
