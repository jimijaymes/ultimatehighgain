#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <cmath>
using namespace uhg;
int main(){
 constexpr double pi=3.141592653589793;
 std::cout<<std::setprecision(17)<<"power,eco,signal,gain,master,input,sample,output\n";
 for(int m=0;m<10;m++)for(bool eco:{false,true})for(int signal:{0,1,2})for(double gain:{.5,.85})for(double master:{.25,1.})for(double input:{.03,.12}){
 Engine e;e.controls.linkPower=false;e.controls.power=static_cast<PowerModel>(m);e.controls.eco=eco;e.controls.gain=gain;e.controls.master=master;e.controls.inverterOnly=signal==2;e.oversampling=2;e.prepare(48000);
 for(int i=0;i<7200;i++){double x=input*(.65*std::sin(2*pi*400*i/48000)+.35*std::sin(2*pi*1100*i/48000));double y=signal==1?e.processPreampOnly(x):e.process(x);if(!std::isfinite(y))return 2;if(i>=4800)std::cout<<m<<','<<eco<<','<<signal<<','<<gain<<','<<master<<','<<input<<','<<i<<','<<y<<'\n';}
 }
}
