#include "Amp.h"
#include <iostream>
#include <cmath>
#include <array>
using namespace uhg;
int main(int argc,char** argv){
 int tube=argc>1?atoi(argv[1]):0;const Tube tubes[]={Tube::EL34,Tube::EL34Vintage,Tube::E34L};
 for(double f:{100.,200.,400.,1000.,2000.,4000.})for(double level:{.03,.15,.5}){
 Engine e;auto& c=e.controls;c.preamp=PreampModel::Marshall;c.autoTube=false;c.tube=tubes[tube];c.stockHT=1;c.gain=.8;c.master=.4;c.brightMode=8;c.bass=c.mid=c.treble=c.presence=.5;e.prepare(48000);
 constexpr double pi=3.141592653589793;std::array<double,10> re{},im{};double sum=0.,peak=0.;int N=4800;
 for(int i=0;i<24000+N;++i){double y=e.process(level/5.493063*sin(2*pi*f*i/48000));if(!std::isfinite(y))return 2;if(i>=24000){sum+=y*y;peak=std::max(peak,std::abs(y));for(int k=0;k<10;++k){double a=2*pi*f*(k+1)*i/48000;re[k]+=y*cos(a);im[k]+=y*sin(a);}}}
 double h[10],thd=0.;for(int k=0;k<10;++k){h[k]=2*hypot(re[k],im[k])/N;if(k&&f*(k+1)<24000)thd+=h[k]*h[k];}
 std::cout<<tube<<','<<f<<','<<level<<','<<e.bias<<','<<e.supply<<','<<sqrt(sum/N)<<','<<peak<<','<<100*sqrt(thd)/std::max(1e-12,h[0]);for(double v:h)std::cout<<','<<v;std::cout<<std::endl;
 }
}
