#include "Amp.h"
#include <iostream>
#include <cmath>
using namespace uhg;
int main(int argc,char**argv){
int voice=std::atoi(argv[1]),path=std::atoi(argv[2]); const double fs=48000,pi=3.141592653589793;
std::cout<<"voice,path,gain,master,bass,mid,treble,presence,input,freq,fund,rms,thd,finite\n";
for(double gain:{.25,.5,.8})for(double master:{.25,.65})for(int sweep=0;sweep<13;++sweep)for(double input:{.001,.2,1.})for(double f:{80.,160.,320.,500.,800.,1000.,1600.,2500.,4000.,8000.}){
if(path==1 && (sweep>0 && (gain!=.5||master!=.25||input!=.2)))continue;
Engine e;e.controls.preamp=PreampModel::DualRectifier;e.controls.rectoVoice=(RectoVoice)voice;e.controls.linkPower=true;e.controls.gain=gain;e.controls.master=master;e.controls.bass=e.controls.mid=e.controls.treble=e.controls.presence=.5;
if(sweep>0){double p=((sweep-1)%3)*.5;switch((sweep-1)/3){case 0:e.controls.mid=p;break;case 1:e.controls.bass=p;break;case 2:e.controls.treble=p;break;case 3:e.controls.presence=e.controls.orangePresence=p;break;}}
e.oversampling=2;e.prepare(fs);double re[6]{},im[6]{},sq=0;bool finite=true;int n=9600;
for(int i=0;i<2*n;++i){double t=2*pi*f*i/fs,x=input/3.8842*std::sin(t);double y=path?e.process(x):e.processPreampOnly(x);finite &=std::isfinite(y);if(i>=n){sq+=y*y;for(int h=1;h<=5;++h){re[h]+=y*std::cos(h*t);im[h]+=y*std::sin(h*t);}}}
double fund=std::hypot(re[1],im[1])*std::sqrt(2.)/n,hs=0;for(int h=2;h<=5;++h)hs+=re[h]*re[h]+im[h]*im[h];std::cout<<voice<<','<<path<<','<<gain<<','<<master<<','<<e.controls.bass<<','<<e.controls.mid<<','<<e.controls.treble<<','<<e.controls.presence<<','<<input<<','<<f<<','<<fund<<','<<std::sqrt(sq/n)<<','<<std::sqrt(hs)*std::sqrt(2.)/n/std::max(1e-15,fund)<<','<<finite<<'\n';
}}
