#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <cmath>
#include <complex>
#include <array>
using namespace uhg;
int main(){
constexpr double fs=48000, pi=3.141592653589793;
std::cout<<"feed,voicing,sweep,cap,gain1,gain2,freq,input,rms,thd,peak,fundamental_rms,debug_clamp_samples,v1rail,v2rail,H1,H2,H3,H4,H5,H6,H7,H8,H9,H10,H11,H12,H13,H14,H15\n";
for(int feed:{0,2})for(bool voice:{false,true})for(int sweep:{1,2})for(int cap:{0})for(double g:{.1,.25,.5,.75,1.})for(double f:{100.,250.,500.,1000.,2000.,4000.})for(double input:{.005,.025,.05,.1,.2,.4}){
Engine e;e.auditPreampFeed=feed;e.controls.preamp=PreampModel::Jose;e.controls.joseArchitecture=JoseArchitecture::HBE;e.controls.joseStageMode=0;e.controls.joseExtraStage=false;e.controls.joseAdd=false;e.controls.joseEra=JoseEra::Open;e.controls.kongTight=false;e.controls.gain=sweep==1?g:.5;e.controls.joseGain2=sweep==2?g:.5;e.controls.brightMode=0;e.controls.kongBright2=0;e.prepare(fs);e.preamp.auditSmooth=voice;
for(int i=0;i<48000;++i){e.preamp.auditSmooth=voice;e.step(0.);}
int clipped=0;double sum=0,peak=0;std::array<std::complex<double>,16> h{};
for(int i=0;i<9600;++i){double t=2*pi*f*i/fs;e.step(input*std::sqrt(2.)*std::sin(t)/5.493063);double y=e.auditPreampVolts;if(i>=4800){if(std::abs(y)>30.)++clipped;sum+=y*y;peak=std::max(peak,std::abs(y));for(int k=1;k<=15&&k*f<fs/2;++k)h[k]+=y*std::complex<double>(std::cos(k*t),-std::sin(k*t));}}
double d=0;for(int k=2;k<=5;++k)d+=std::norm(h[k]);std::cout<<feed<<","<<voice<<","<<sweep<<","<<cap<<","<<e.controls.gain<<","<<e.controls.joseGain2<<","<<f<<","<<input<<","<<std::sqrt(sum/4800)<<","<<std::sqrt(d)/std::max(1e-15,std::abs(h[1]))<<","<<peak<<","<<std::abs(h[1])*std::sqrt(2.)/4800<<","<<clipped<<","<<e.preamp.hbeRail<<","<<e.preamp.hbeDriverRail;for(int k=1;k<=15;++k){std::cout<<",";if(k*f<fs/2)std::cout<<std::abs(h[k])*std::sqrt(2.)/4800;}std::cout<<"\n";
}}
