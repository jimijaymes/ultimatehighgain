#include "Amp.h"
#include "PassiveMixerTrial.h"
#include <iostream>
#include <iomanip>
#include <complex>
using namespace uhg;
int main(){std::cout<<std::setprecision(10);constexpr double dt=1./48000.,tau=6.283185307179586;for(int red:{0,1})for(int orange:{0,1,2})for(double load:{1e6,2e6})for(double pr:{0.,.5,1.})for(int hz:{100,400,1000,3000,5000}){RectoStackTrial stack;double lo=1e100,hi=-1e100;std::complex<double> fundamental{};for(int j=0;j<33600;++j){double p=tau*hz*j*dt,x=110.*sin(p),v=stack.process(x,dt,audioPot(.5),.5,.5,pr,red,true,true,1,orange,load);if(j>=24000){lo=std::min(lo,v);hi=std::max(hi,v);fundamental+=v*std::polar(1.,-p);}}std::cout<<"rectopres,"<<red<<','<<orange<<','<<load<<','<<pr<<','<<hz<<','<<hi-lo<<','<<20.*log10(std::abs(fundamental)/528000.)<<','<<std::arg(fundamental)*180./3.141592653589793+90.<<'\n';}}
