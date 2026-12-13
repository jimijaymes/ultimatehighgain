#include "Amp.h"
#include <cmath>
#include <iostream>
#include <iomanip>
using namespace uhg;
int main(){
 std::cout<<std::setprecision(17);
 for(int model=0;model<12;++model)for(int arch=0;arch<(model==1?7:1);++arch)for(bool eco:{false,true})for(int mode:{0,1}) {
  Engine e;e.controls.preamp=static_cast<PreampModel>(model);e.controls.joseArchitecture=static_cast<decltype(e.controls.joseArchitecture)>(arch);e.controls.eco=eco;e.controls.gain=.7;e.controls.joseGain2=.65;e.controls.master=.25;e.oversampling=2;e.prepare(48000);
  for(int i=0;i<7200;++i){double x=.04*std::sin(6.283185307179586*400*i/48000.)+.02*std::sin(6.283185307179586*1100*i/48000.);double y=mode?e.processPreampOnly(x):e.process(x);if(!std::isfinite(y))return 2;if(i>=4800)std::cout<<model<<','<<arch<<','<<eco<<','<<mode<<','<<i<<','<<y<<'\n';}
 }
 for(int power=0;power<10;++power){Engine e;e.controls.linkPower=false;e.controls.power=static_cast<PowerModel>(power);e.oversampling=2;e.prepare(48000);for(int i=0;i<7200;i++){double y=e.process(.06*std::sin(6.283185307179586*400*i/48000.));if(!std::isfinite(y))return 2;if(i>=4800)std::cout<<"power,"<<power<<','<<i<<','<<y<<'\n';}}
}
