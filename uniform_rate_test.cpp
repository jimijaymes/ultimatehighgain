#include "MixedRate.h"
#include <iostream>
#include <memory>
using namespace uhg;using namespace uhg::processing;
int main(){
 for(int n:{2,4,8})for(int taps:{0,33,49})for(int sr:{44100,48000,96000}){
  auto e=std::make_unique<Split<LightEngine>>();e->pre.controls.preamp=e->power.controls.preamp=PreampModel::AmericanDiamond;e->pre.controls.gain=e->power.controls.gain=.8;e->prepare(sr,n,n,taps==0,taps);aaTrial=1;
  double max=0,sum=0;for(int k=0;k<2048;k++){double v[16]{};e->first(.05*std::sin(k*.22),v);double y=e->second(v);if(!std::isfinite(y)||std::abs(y)>10)return 1;max=std::max(max,std::abs(y));sum+=y*y;}
  if(max<=1e-7)return 2;std::cout<<sr<<','<<n<<','<<taps<<','<<max<<','<<sum<<'\n';
 }
}
