#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <cmath>
#include <complex>
#include <array>
#include <cstdlib>
using namespace uhg;
int main(int argc,char** argv){
const int feed=argc>1?std::atoi(argv[1]):2;const int cap1=argc>2?std::atoi(argv[2]):0;
constexpr double fs=48000, pi=3.141592653589793;
std::cout<<"feed,voicing,cap1,cap2,gain1,gain2,freq,input,rms,thd,peak,fundamental_rms,debug_clamp_samples,v1rail,v2rail,H1,H2,H3,H4,H5,H6,H7,H8,H9,H10,H11,H12,H13,H14,H15\n";
for(bool voice:{false})for(int cap2:{cap1})for(double g1:{.4,.5,.75,.78,1.})for(double g2:{.4,.5,.68,.75,1.})for(double f:{100.,250.,1000.,2000.,4000.})for(double input:{.005,.025,.05,.1,.2,.4}){
if((g1==.78||g2==.68)&&!(g1==.78&&g2==.68))continue;
Engine e;e.controls.linkPower=false;e.controls.power=PowerModel::Marshall;
#ifdef UHG_MODERN
 e.controls.marshallModern=false;
#endif
 e.controls.preamp=PreampModel::Jose;e.controls.joseArchitecture=JoseArchitecture::HBE;e.controls.joseStageMode=0;e.controls.joseExtraStage=false;e.controls.joseAdd=false;e.controls.joseEra=JoseEra::Open;e.controls.kongTight=false;e.controls.gain=g1;e.controls.joseGain2=g2;e.controls.brightMode=cap1;
#ifdef UHG_HAS_BRIGHT2
 e.controls.kongBright2=cap2;
 e.controls.kongTrim=.79;
#endif
e.prepare(fs);
for(int i=0;i<48000;++i){e.processPreampOnly(0.);}
int clipped=0;double sum=0,peak=0;std::array<std::complex<double>,16> h{};
for(int i=0;i<9600;++i){double t=2*pi*f*i/fs;double y=e.processPreampOnly(input*std::sqrt(2.)*std::sin(t)/5.493063)*30./0.251188643150958;if(i>=4800){if(std::abs(y)>30.)++clipped;sum+=y*y;peak=std::max(peak,std::abs(y));for(int k=1;k<=15&&k*f<fs/2;++k)h[k]+=y*std::complex<double>(std::cos(k*t),-std::sin(k*t));}
}
double d=0;for(int k=2;k<=15&&k*f<fs/2;++k)d+=std::norm(h[k]);std::cout<<feed<<","<<voice<<","<<cap1<<","<<cap2<<","<<e.controls.gain<<","<<e.controls.joseGain2<<","<<f<<","<<input<<","<<std::sqrt(sum/4800)<<","<<std::sqrt(d)/std::max(1e-15,std::abs(h[1]))<<","<<peak<<","<<std::abs(h[1])*std::sqrt(2.)/4800<<","<<clipped<<","<<e.preamp.hbeRail<<","<<e.preamp.hbeDriverRail;for(int k=1;k<=15;++k){std::cout<<",";if(k*f<fs/2)std::cout<<std::abs(h[k])*std::sqrt(2.)/4800;}std::cout<<"\n";
}
for(double g:{.5,.75,.78,1.})for(double input:{.025,.1,.2})for(auto pair: {std::array<double,2>{110,145},std::array<double,2>{220,330},std::array<double,2>{440,660},std::array<double,2>{700,1100}}){
Engine e;e.controls.linkPower=false;e.controls.power=PowerModel::Marshall;e.controls.preamp=PreampModel::Jose;e.controls.joseArchitecture=JoseArchitecture::HBE;e.controls.joseStageMode=0;e.controls.joseExtraStage=false;e.controls.joseAdd=false;e.controls.joseEra=JoseEra::Open;e.controls.kongTight=false;e.controls.gain=g;e.controls.joseGain2=g==.78?.68:g;e.controls.brightMode=cap1;
#ifdef UHG_HAS_BRIGHT2
 e.controls.kongBright2=cap1;e.controls.kongTrim=.79;
#endif
 e.prepare(fs);for(int i=0;i<48000;++i)e.processPreampOnly(0.);std::array<double,9600> y{};for(int i=0;i<19200;++i){double t=2*pi*i/fs;double v=e.processPreampOnly(input*(std::sin(pair[0]*t)+std::sin(pair[1]*t))/5.493063);if(i>=9600)y[i-9600]=v;}
for(int k=160;k<=800;++k){double f=k*5.;std::complex<double> h{};for(int i=0;i<9600;++i){double t=2*pi*f*i/fs;h+=y[i]*std::complex<double>(cos(t),-sin(t));}std::cerr<<g<<","<<e.controls.joseGain2<<","<<input<<","<<pair[0]<<","<<pair[1]<<","<<f<<","<<abs(h)*sqrt(2.)/9600<<"\n";}
}

}
