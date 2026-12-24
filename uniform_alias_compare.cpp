#include "MixedRate.h"
#include "PowerEdition.h"
#include <fstream>
#include <memory>
using namespace uhg;using namespace uhg::processing;
int main(int argc,char** argv){if(argc!=2)return 1;std::ofstream file(argv[1],std::ios::binary);
 for(int m=0;m<3;m++)for(int pf:{2,4,8})for(int wf:{pf/2,pf})for(int hz:{1700,5000}){
  auto e=std::make_unique<Split<LightEngine>>();Controls c;c.gain=.75;c.master=.5;c.presence=.5;
  if(m==0)c.preamp=PreampModel::AmericanDiamond;
  if(m==1){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.marshallModern=true;}
  if(m==2)c.preamp=PreampModel::Emerald;
  e->pre.controls=e->power.controls=c;e->prepare(48000,pf,wf,false,33);aaTrial=1;
  for(int i=0;i<14400;i++){double v[16]{},x=.1*std::sin(2*pi*hz*i/48000.);e->first(x,v);double y=e->second(v);if(!std::isfinite(y)||std::abs(y)>10)return 2;if(i>=9600)file.write(reinterpret_cast<const char*>(&y),sizeof(y));}
 }
}
