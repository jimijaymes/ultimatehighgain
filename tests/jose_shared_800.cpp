#include "Amp.h"
#include <iostream>
#include <cmath>
using namespace uhg;
int main(){
 for(int ht:{1,2})for(int bright:{3,4})for(int gp:{0,1})for(int vb:{0,1})for(int nf:{0,1,2})for(double gain:{.2,.5,.8,1.})for(int low:{0,1})for(int full:{0,1}){
  Engine a,b;for(auto* e:{&a,&b}){auto& c=e->controls;c.preamp=PreampModel::Jose;c.joseArchitecture=e==&a?JoseArchitecture::Stock:JoseArchitecture::JosePostEQ;c.joseEra=JoseEra::Open;c.josePostEQ=e==&b;c.joseStageMode=0;c.joseExtraStage=false;c.stockHT=ht;c.stockGainPlus=gp;c.stockV2Boost=vb;c.stockNfb=nf;c.brightMode=bright;c.gain=gain;c.marshallLow=low;c.master=.25;e->prepare(48000);}
  double peak=0.,diff=0.;for(int i=0;i<4096;++i){double x=.02*sin(6.283185307179586*1000*i/48000);double y=full?a.process(x):a.processPreampOnly(x),z=full?b.process(x):b.processPreampOnly(x);if(!std::isfinite(y)||!std::isfinite(z))return 2;peak=std::max(peak,std::abs(y));diff=std::max(diff,std::abs(y-z));}
  if(diff>1e-10*(1+peak)){std::cerr<<"parity failed "<<ht<<","<<bright<<","<<gp<<","<<vb<<","<<nf<<","<<gain<<","<<low<<","<<full<<":"<<diff<<"\n";return 1;}
 }
 std::cout<<"PASS stock parity 768 conditions\n";
 for(int coupled:{0,1})for(int ht:{1,2})for(int clip:{0,1,2,3})for(int gp:{0,1})for(int vb:{0,1}){Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::JosePostEQ;c.josePostEQ=true;c.joseCoupledClip=coupled;c.joseEra=(JoseEra)clip;c.joseAdd=true;c.joseStageMode=0;c.stockHT=ht;c.stockGainPlus=gp;c.stockV2Boost=vb;c.gain=.7;e.prepare(48000);for(int i=0;i<8192;++i)if(!std::isfinite(e.process(.03*sin(6.283185307179586*1000*i/48000))))return 3;}
 std::cout<<"PASS extra-stage and clipping finite smoke test\n";
}