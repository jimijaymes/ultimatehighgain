#include "Preamp.h"
#include <iostream>
#include <cmath>
#include <array>
#include <cstdlib>
int main(int argc,char**argv){
double cap=atof(argv[1]),rp=atof(argv[2]); constexpr double fs=48000,pi=3.141592653589793;
std::cout<<"cap,rp,sat,mid,g1,g2,input,hz,rms,vpp,fund,thd,stage2_vpp,stage2_dc,extra_vpp,h2,h3,h4,h5,h6,h7,h8,h9,h10\n";
for(bool sat:{false,true})for(bool mid:{false,true})for(double g1:{.1,.3,.5,.7,1.})for(double g2:{.1,.3,.5,.7,1.})for(double input:{.05,.2,.6})for(int f:{80,250,1000,4000,8000}){
uhg::AC50Preamp p;uhg::AC50Controls c;c.architecture=2;c.saturate=sat;c.lowMidDrive=mid;
std::array<double,11> re{},im{};double sum=0,ss=0,lo=1e9,hi=-1e9,l2=1e9,h2=-1e9,s2=0,le=1e9,he=-1e9;int n=4800;
for(int i=0;i<14400;++i){double phase=2*pi*f*i/fs;double y=p.process(input*sin(phase),390,1/fs,g1,g2,.5,.5,c,false);if(!std::isfinite(y))return 2;if(i<9600)continue;sum+=y;ss+=y*y;lo=std::min(lo,y);hi=std::max(hi,y);double a=p.s[1].plate,b=p.s[4].plate;l2=std::min(l2,a);h2=std::max(h2,a);s2+=a;le=std::min(le,b);he=std::max(he,b);for(int h=1;h<=10&&h*f<fs/2;++h){re[h]+=y*cos(h*phase);im[h]+=y*sin(h*phase);}}
double fund=std::hypot(re[1],im[1]),harm=0;for(int h=2;h<=10&&h*f<fs/2;++h)harm+=re[h]*re[h]+im[h]*im[h];std::cout<<cap<<','<<rp<<','<<sat<<','<<mid<<','<<g1<<','<<g2<<','<<input<<','<<f<<','<<sqrt(std::max(0.,ss/n-(sum/n)*(sum/n)))<<','<<hi-lo<<','<<2*fund/n<<','<<sqrt(harm)/std::max(1e-15,fund)<<','<<h2-l2<<','<<s2/n<<','<<he-le;for(int h=2;h<=10;++h){std::cout<<',';if(h*f<fs/2)std::cout<<std::hypot(re[h],im[h])/std::max(1e-15,fund);}std::cout<<'\n';
}}
