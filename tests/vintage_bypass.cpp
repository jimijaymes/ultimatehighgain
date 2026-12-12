#include "Amp.h"
#include <iostream>
#include <cmath>
#include <iomanip>
using namespace uhg;
int main(){std::cout<<std::setprecision(17);for(int mode:{0,1})for(int arch:{0,1,2,3,4,5})for(int os:{1,2}){Engine e;auto& c=e.controls;c.eco=mode;c.preamp=PreampModel::Jose;const JoseArchitecture a[]={JoseArchitecture::Stock,JoseArchitecture::Classic,JoseArchitecture::HBE,JoseArchitecture::Snorkler,JoseArchitecture::JosePostEQ,JoseArchitecture::Molecular};c.joseArchitecture=a[arch];c.joseEra=JoseEra::Open;c.joseExtraStage=false;c.gain=.8;c.master=.4;c.stockHT=1;e.oversampling=os;e.prepare(48000);for(int i=0;i<4096;++i){double x=.02*sin(6.283185307179586*1000*i/48000)+.01*sin(6.283185307179586*173*i/48000);double y=e.process(x);if(!std::isfinite(y))return 2;std::cout<<y<<'\n';}}}
