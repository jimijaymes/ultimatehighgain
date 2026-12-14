#include "MixedRate.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <cmath>
#include <stdexcept>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586;
int main(int argc,char**argv){
 int arch=argc>1?std::stoi(argv[1]):0;
 std::cout<<std::setprecision(17);
 for(int mode:{0,1,2,3,4,5})for(bool coupled:{false,true})for(int quality:{1,4}){
  if(arch!=1&&coupled)continue;
  if(arch==2&&mode==5)continue; // Godzilla GUI soft is enum 4.
  uhg::processing::Split<Engine> e;e.prepare(fs,quality,quality==4?2:1,false);
  Controls c;c.preamp=PreampModel::BritishGold;c.reactiveLoad=ReactiveLoad::I;
  c.joseArchitecture=arch==0?BritishGoldArchitecture::JoseClassic:arch==1?BritishGoldArchitecture::Jose:arch==2?BritishGoldArchitecture::Godzilla:BritishGoldArchitecture::Chemistry;
  c.joseCoupledClip=coupled;c.josePostEQ=arch==1;c.joseSAT=arch>=2;c.joseEra=JoseEra(mode);
  c.gain=c.joseGain2=c.bass=c.mid=c.treble=c.presence=.5;c.master=.4;c.joseStageMode=arch==2?1:0;c.joseExtraStage=arch==2;c.marshallModern=arch==2;c.brightMode=c.kongBright2=10;
  e.pre.controls=e.power.controls=c;
  double sum=0,peak=0.;auto start=std::chrono::steady_clock::now();
  for(int n=0;n<4800;++n){
   double t=n/fs,x=(n<1600?.005:n<3200?.035:.12)*(.7*std::sin(tau*220*t)+.3*std::sin(tau*700*t)),v[8]{};
   e.first(x,v);double y=e.second(v);if(!std::isfinite(y))throw std::runtime_error("nonfinite");
   sum+=y*y;peak=std::max(peak,std::abs(y));std::cout<<"sample,"<<arch<<','<<mode<<','<<coupled<<','<<quality<<','<<n<<','<<y<<'\n';
  }
  if(sum<1e-12)throw std::runtime_error("silent");
  std::cerr<<"timing,"<<arch<<','<<mode<<','<<coupled<<','<<quality<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<','<<std::sqrt(sum/4800)<<','<<peak<<'\n';
 }
}
