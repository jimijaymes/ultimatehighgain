#include "Preamp.h"
#include <iostream>
#include <cmath>
#include <array>
int main(){
constexpr double fs=48000,pi=3.141592653589793;
std::cout<<"bypass_normal,sat,mid,series,final_series,gain,input,freq,rms,fund,thd,stage2_grid,extra_grid,driver_grid,h2,h3,h4,h5,h6,h7,h8,h9,h10\n";
for(bool sat:{false,true})for(bool mid:{false,true})for(double r:{0.})for(double rf:{0.,680000.,820000.,1000000.,1500000.}){bool skip=!sat;
for(double gain:{.3,.6,1.})for(double input:{.001,.05,.2,.6})for(int f:{40,60,80,100,150,200,300,400,500,600,800,1000,1500,2000,3000,4000,6000,8000,10000,12000}){
uhg::AC50Preamp p;uhg::AC50Controls c;c.architecture=2;c.saturate=sat;c.trialBypassNormal=false;c.lowMidDrive=mid;c.trialSeries=r;c.trialFinalSeries=rf;
std::array<double,11> re{},im{};double ss=0,g2=0,g3=0,g4=0;int n=4800;
for(int i=0;i<14400;++i){double phase=2*pi*f*i/fs;double y=p.process(input*sin(phase),390,1/fs,gain,gain,.5,.5,c,false);if(!std::isfinite(y))return 2;if(i<9600)continue;ss+=y*y;g2=std::max(g2,std::abs(p.links[0].gridHistory));g3=std::max(g3,std::abs(p.links[1].gridHistory));g4=std::max(g4,std::abs(p.links[2].gridHistory));for(int h=1;h<=10;++h){re[h]+=y*cos(h*phase);im[h]+=y*sin(h*phase);}}
double fundamental=std::hypot(re[1],im[1]),harm=0;for(int h=2;h<=10&&h*f<fs/2;++h)harm+=re[h]*re[h]+im[h]*im[h];std::cout<<skip<<','<<sat<<','<<mid<<','<<r<<','<<rf<<','<<gain<<','<<input<<','<<f<<','<<sqrt(ss/n)<<','<<2*fundamental/n<<','<<sqrt(harm)/std::max(1e-15,fundamental)<<','<<g2<<','<<g3<<','<<g4;for(int h=2;h<=10;++h){std::cout<<',';if(h*f<fs/2)std::cout<<std::hypot(re[h],im[h])/std::max(1e-15,fundamental);}std::cout<<'\n';
}}}
