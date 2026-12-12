#include "Amp.h"
#include <cmath>
#include <iostream>
#include <algorithm>
using namespace uhg;
int main(){
 constexpr double pi=3.141592653589793;
 for(int mode:{0,1,3})for(bool cold:{false,true})for(int smooth:{0,1,2})for(double gain:{.5,1.})for(double level:{0.,.5,1.}){
  Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=mode;c.joseExtraStage=true;c.joseAdd=cold;c.kongSmooth=smooth;c.gain=gain;c.joseGain2=gain;c.kongTrim=.5;c.kongBoostLevel=level;c.joseEra=JoseEra::Open;c.brightMode=c.kongBright2=10;c.master=.25;e.oversampling=2;e.prepare(48000);
  double sum=0,grid=0;for(int i=0;i<16800;++i){const double y=e.process(.15/5.493063*std::sin(2*pi*1000*i/48000));if(!std::isfinite(y))return 2;if(i>=12000){sum+=y*y;double v=e.preamp.stages[mode?3:2].gridHistory;if(!std::isfinite(v))return 3;grid+=v*v;}}
  std::cout<<mode<<','<<cold<<','<<smooth<<','<<gain<<','<<level<<','<<std::sqrt(grid/4800)<<','<<std::sqrt(sum/4800)<<'\n';
 }
}
