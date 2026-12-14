#define UHG_ISOLATION 1
#include "Amp.h"
#include <array>
#include <complex>
#include <iostream>
#include <iomanip>
using namespace uhg;
constexpr double fs=48000.,tau=6.283185307179586;
struct Meter{double s=0,q=0,lo=1e100,hi=-1e100;std::array<std::complex<double>,8>b{};void add(double x,double p){s+=x;q+=x*x;lo=std::min(lo,x);hi=std::max(hi,x);for(int h=1;h<=8;++h)b[h-1]+=x*std::polar(1.,-h*p);}double rms(int n)const{return std::sqrt(std::max(0.,q/n-s*s/n/n));}double thd()const{double z=0;for(int h=1;h<8;++h)z+=std::norm(b[h]);return 100*std::sqrt(z)/std::max(1e-18,std::abs(b[0]));}};
int main(int argc,char**argv){int task=std::stoi(argv[1]);std::cout<<std::setprecision(12);
 for(double v:{.001,.005,.025,.1,.25})for(double knob:{.5,1.})for(int hz:{100,400,1000,3000})for(int config:{0,1,2,3}){
 VintagePreamp e;VintageControls c;c.masterBypass=true;
 if(config==1){c.bright=0;c.peaker=0;}
 if(config==2){c.v2=0;}
 if(config==3){c.shared=true;c.v2=0;c.bright=0;c.peaker=0;c.mixer=0;c.stack=1;c.coupling=3;}
 constexpr int warm=24000,n=9600;std::array<Meter,9> m{};
 for(int k=0;k<warm+n;++k){double p=tau*hz*k/fs,x=v*std::sqrt(2.)*sin(p);double y=e.process(x,394.8,1./fs,task==1?0.:knob,task==0?0.:knob,.5,.5,.5,1.,c);if(k<warm)continue;double vals[]={x,e.inputGrid[task==1?1:0],e.auditPlate[task==1?1:0],e.auditWiper[task==1?1:0],e.auditMix,e.driver.plate,e.auditCF,y,e.rail2};for(int j=0;j<9;++j)m[j].add(vals[j],p);}
 std::cout<<"vstage,"<<task<<','<<config<<','<<knob<<','<<hz<<','<<v;for(auto &x:m)std::cout<<','<<x.rms(n)<<','<<x.hi-x.lo<<','<<x.thd();std::cout<<'\n';
 }
}
