#include "Preamp.h"
#include <iostream>
#include <cmath>
#include <array>
int main(){
constexpr double fs=48000,pi=3.141592653589793;
std::cout<<"bypass_normal,sat,mid,series,final_series,gain,input,freq,rms,fund,thd,stage2_grid,extra_grid,driver_grid\n";
for(bool skip:{false,true})for(bool sat:{false,true})for(bool mid:{false,true})for(double r:{220000.,270000.,330000.,500000.})for(double rf:{270000.,430000.,680000.}){if(skip&&!sat)continue;if(!sat&&rf!=430000.)continue;
for(double gain:{.3,.6,1.})for(double input:{.05,.2,.6})for(int f:{100,200,400,500,600,800,1000,2000,4000}){
uhg::AC50Preamp p;uhg::AC50Controls c;c.architecture=2;c.saturate=sat;c.trialBypassNormal=skip;c.lowMidDrive=mid;c.trialSeries=r;c.trialFinalSeries=rf;
std::array<double,11> re{},im{};double ss=0,g2=0,g3=0,g4=0;int n=4800;
for(int i=0;i<14400;++i){double phase=2*pi*f*i/fs;double y=p.process(input*sin(phase),390,1/fs,gain,gain,.5,.5,c,false);if(!std::isfinite(y))return 2;if(i<9600)continue;ss+=y*y;g2=std::max(g2,std::abs(p.links[0].gridHistory));g3=std::max(g3,std::abs(p.links[1].gridHistory));g4=std::max(g4,std::abs(p.links[sat?2:1].gridHistory));for(int h=1;h<=10;++h){re[h]+=y*cos(h*phase);im[h]+=y*sin(h*phase);}}
double fundamental=std::hypot(re[1],im[1]),harm=0;for(int h=2;h<=10&&h*f<fs/2;++h)harm+=re[h]*re[h]+im[h]*im[h];std::cout<<skip<<','<<sat<<','<<mid<<','<<r<<','<<rf<<','<<gain<<','<<input<<','<<f<<','<<sqrt(ss/n)<<','<<2*fundamental/n<<','<<sqrt(harm)/std::max(1e-15,fundamental)<<','<<g2<<','<<g3<<','<<g4<<'\n';
}}}
