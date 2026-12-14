#include "MixedRate.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include <stdexcept>
#include <cmath>
using namespace uhg;
using Clock=std::chrono::steady_clock;
constexpr double tau=6.283185307179586,fs=48000.;
struct Result {std::vector<double> out;double sec,peak,rms,maxBlock;};
Result render(bool ref,int boost,int stage,int os,bool full,JoseEra era,int cpu){
 softClipReferenceTrial=ref;
 uhg::processing::Split<Engine> e;
 e.prepare(fs,os,os==4?2:1,false);
 Controls c;c.reactiveLoad=ReactiveLoad::I;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Godzilla;
 c.joseStageMode=boost;c.joseExtraStage=boost==1;c.joseAdd=stage!=0;c.kongHybrid=stage==3;c.joseBias=stage==2?ColdBias::Soldano:ColdBias::Marshall;
 c.gain=c.joseGain2=.7;c.bass=c.mid=c.treble=c.presence=.7;c.master=.4;c.kongTrim=c.kongBoostLevel=.7;c.brightMode=c.kongBright2=10;c.kongTight=true;c.marshallModern=true;c.eco=cpu==1;c.maxAccuracy=cpu==3;c.joseEra=era;
 e.pre.controls=e.power.controls=c;
 constexpr int n=9600;Result r{};r.out.reserve(n);
 auto start=Clock::now(),block=start;double sum=0.;
 for(int i=0;i<n;++i){
  double t=i/fs,amp=i<2400?.005:i<4800?.035:i<7200?.15:.0;
  double x=amp*(.55*std::sin(tau*110*t)+.30*std::sin(tau*700*t)+.15*std::sin(tau*1100*t));
  double v[8]{};
  // Use the same mixed-rate preamp path as the plugin; full path also includes feedback/power amp.
  e.first(x,v);double y=full?e.second(v):v[0];
  if(!std::isfinite(y))throw std::runtime_error("nonfinite");
  r.out.push_back(y);sum+=y*y;r.peak=std::max(r.peak,std::abs(y));
  if(i%128==127){auto now=Clock::now();r.maxBlock=std::max(r.maxBlock,std::chrono::duration<double>(now-block).count());block=now;}
 }
 r.rms=std::sqrt(sum/n);r.sec=std::chrono::duration<double>(Clock::now()-start).count();return r;
}
int main(int argc,char**argv){
 std::cout<<std::setprecision(12);
 int task=argc>1?std::stoi(argv[1]):0;
 if(task==0){
  double err=0.,relative=0.,peak=0.;auto start=Clock::now();double sum=0.;
  for(int j=-16000;j<=16000;++j){double v=j*.1;double a=kongSoftZenerCurrentReference(v,JoseEra::ReverseAsymmetric,true),b=kongSoftZenerCurrent(v,JoseEra::ReverseAsymmetric,true);err=std::max(err,std::abs(a-b));peak=std::max(peak,std::abs(a));sum+=(a-b)*(a-b);if(std::abs(a)>1e-6)relative=std::max(relative,std::abs(a-b)/std::abs(a));}
  std::cout<<"curve,"<<err<<','<<relative<<','<<peak<<','<<std::sqrt(sum/32001)<<'\n';
  // The reference has finite bisection resolution: check the actual series-branch voltage equation as well.
  double maxResidual=0.,maxOperatingError=0.;
  for(int j=-16000;j<=16000;++j){
   const double x=std::abs(j*.1);const bool low=j>=0;const auto& v=kongSoftZenerTable.voltage[low];const auto& i=kongZenerTable.data[low];
   if(x>v.back())continue;
   const double cur=std::abs(kongSoftZenerCurrent(j*.1,JoseEra::ReverseAsymmetric,true));
   const double d=x-16000.*cur;
   maxResidual=std::max(maxResidual,std::abs(kongZenerCurrent(std::copysign(d,j*.1),JoseEra::ReverseAsymmetric)-std::copysign(cur,j*.1)));
   if(x<=400.)maxOperatingError=std::max(maxOperatingError,std::abs(cur-std::abs(kongSoftZenerCurrentReference(j*.1,JoseEra::ReverseAsymmetric,true))));
  }
  std::cout<<"curve_residual,"<<maxResidual<<','<<maxOperatingError<<'\n';
  if(maxResidual>1e-9||relative>1e-4||maxOperatingError>3e-6)return 2;
  volatile double sink=0.;
  for(bool ref:{true,false}){softClipReferenceTrial=ref;auto start=Clock::now();for(int j=0;j<200000;++j)sink+=kongSoftZenerCurrent(400*std::sin(j*.013),JoseEra::ReverseAsymmetric,true);std::cout<<"current_speed,"<<ref<<','<<std::chrono::duration<double>(Clock::now()-start).count()<<'\n';}
  return 0;
 }
 if(task==4){
  // Reproduce the reported failure at ordinary controls, including switching the live clipping mode.
  for(bool godzilla:{false,true})for(bool reference:{true,false})for(bool full:{false,true})for(int os:{1,4}){
   softClipReferenceTrial=reference;
   Engine e;auto& c=e.controls;
   c.preamp=PreampModel::BritishGold;c.joseArchitecture=godzilla?BritishGoldArchitecture::Godzilla:BritishGoldArchitecture::JoseClassic;
   c.joseStageMode=0;c.joseExtraStage=false;c.joseAdd=false;c.gain=c.joseGain2=c.bass=c.mid=c.treble=c.presence=.5;c.master=.25;c.marshallModern=godzilla;c.reactiveLoad=ReactiveLoad::I;
   c.brightMode=c.kongBright2=10;c.joseEra=JoseEra::Open;e.oversampling=os;e.prepare(fs);
   for(int mode:{0,1,2}){
    c.joseEra=mode==1?(godzilla?JoseEra::ReverseAsymmetric:JoseEra::SoftAsymmetric):JoseEra::Open;
    double sum=0.,peak=0.,maxBlock=0.;auto start=Clock::now(),block=start;int count=0;
    for(int n=0;n<9600;++n){double t=n/fs,x=.025*(.7*std::sin(tau*220*t)+.3*std::sin(tau*700*t));double y=full?e.process(x):e.processPreampOnly(x);if(!std::isfinite(y))throw std::runtime_error("nonfinite basic");if(n>=4800){sum+=y*y;peak=std::max(peak,std::abs(y));++count;}if(n%128==127){auto now=Clock::now();maxBlock=std::max(maxBlock,std::chrono::duration<double>(now-block).count());block=now;}}
    std::cout<<"basic,"<<godzilla<<','<<reference<<','<<full<<','<<os<<','<<mode<<','<<std::sqrt(sum/count)<<','<<peak<<','<<std::chrono::duration<double>(Clock::now()-start).count()<<','<<maxBlock<<'\n';
    if(sum<1e-12)throw std::runtime_error("silent basic");
   }
  }
  return 0;
 }
 int boost=task==1?1:task==2?3:0;
 for(int stage:{0,1,3})for(int os:{1,4})for(bool full:{false,true})for(int cpu:{0,1}){
  if(cpu==1&&(!full||os==4))continue;
  auto a=render(true,boost,stage,os,full,JoseEra::ReverseAsymmetric,cpu),b=render(false,boost,stage,os,full,JoseEra::ReverseAsymmetric,cpu);
  double max=0.,sq=0.;for(size_t i=0;i<a.out.size();++i){double d=a.out[i]-b.out[i];max=std::max(max,std::abs(d));sq+=d*d;}
  std::cout<<"compare,"<<boost<<','<<stage<<','<<os<<','<<full<<','<<cpu<<','<<a.sec<<','<<b.sec<<','<<a.maxBlock<<','<<b.maxBlock<<','<<a.rms<<','<<b.rms<<','<<max<<','<<std::sqrt(sq/a.out.size())/std::max(a.rms,1e-15)<<','<<a.peak<<','<<b.peak<<'\n';
 }
 // Unaffected modes must remain sample-identical.
 for(auto era:{JoseEra::Open,JoseEra::Zener20,JoseEra::Zener12,JoseEra::Asymmetric}){
  auto a=render(true,boost,0,1,false,era,0),b=render(false,boost,0,1,false,era,0);
  if(a.out!=b.out)throw std::runtime_error("non-soft parity");
  std::cout<<"parity,"<<boost<<','<<int(era)<<','<<a.sec<<','<<b.sec<<'\n';
 }
}
