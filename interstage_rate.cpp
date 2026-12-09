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
const double fs=argc>3?std::atof(argv[3]):48000; const double pi=3.141592653589793; const int N=int(fs*.1);
std::cout<<"feed,voicing,cap1,cap2,gain1,gain2,freq,input,rms,thd,peak,fundamental_rms,debug_clamp_samples,v1rail,v2rail,H1,H2,H3,H4,H5,H6,H7,H8,H9,H10,H11,H12,H13,H14,H15\n";
for(bool voice:{false})for(int cap2:{0,9,10,5})for(double g1:{1.})for(double g2:{.1,.4,.75,1.})for(double f:{110.,220.,1000.})for(double input:{.05,.2,.8}){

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
for(int i=0;i<int(fs*.25);++i){e.processPreampOnly(0.);}
int clipped=0;double sum=0,peak=0;std::array<std::complex<double>,16> h{};
for(int i=0;i<2*N;++i){double t=2*pi*f*i/fs;double y=e.processPreampOnly(input*std::sqrt(2.)*std::sin(t)/5.493063)*30./0.251188643150958;if(i>=N){if(std::abs(y)>30.)++clipped;sum+=y*y;peak=std::max(peak,std::abs(y));for(int k=1;k<=15&&k*f<fs/2;++k)h[k]+=y*std::complex<double>(std::cos(k*t),-std::sin(k*t));}
}
double d=0;for(int k=2;k<=15&&k*f<fs/2;++k)d+=std::norm(h[k]);std::cout<<feed<<","<<voice<<","<<cap1<<","<<cap2<<","<<e.controls.gain<<","<<e.controls.joseGain2<<","<<f<<","<<input<<","<<std::sqrt(sum/N)<<","<<std::sqrt(d)/std::max(1e-15,std::abs(h[1]))<<","<<peak<<","<<std::abs(h[1])*std::sqrt(2.)/N<<","<<clipped<<","<<e.preamp.hbeRail<<","<<e.preamp.hbeDriverRail;for(int k=1;k<=15;++k){std::cout<<",";if(k*f<fs/2)std::cout<<std::abs(h[k])*std::sqrt(2.)/N;}std::cout<<"\n";
}
}
