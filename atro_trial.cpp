#include "AtrociraptorTrial.h"
#include <iostream>
#include <vector>
#include <iomanip>
#include <cstdlib>
#include <chrono>
using namespace uhg;
int main(int argc,char**argv){
 const double fs=48000;const double dt=1/fs;const double pi=acos(-1.);
 std::cout<<"voice,smooth,recovery,amp,gain,freq,rms,thd,h2,h3,peak,elapsed_ms\n"<<std::setprecision(9);
 double trim=argc>1?atof(argv[1]):.3;
 if(trim!=.3&&trim!=.7){std::cerr<<"Use .3 (Low) or .7 (High); fixed resistor switch only.\n";return 1;}
 for(auto voice:{AtrociraptorVoice::Normal,AtrociraptorVoice::Crunch,AtrociraptorVoice::German})for(bool smooth:{false,true})
 for(double inputAmp:{.10,.30})for(double gain:{.2,.4,.5,.6,.8,1.})for(int freq:{1000}){
  AtrociraptorTrialControls c;c.voice=voice;c.smooth=smooth;c.recovery=trim==.7?AtrociraptorRecovery::High:AtrociraptorRecovery::Low;AtrociraptorTrial m(c);
  const int settle=9600,N=4800;double dc=0,sq=0,pk=0;double re[21]{},im[21]{};
  auto start=std::chrono::steady_clock::now();
  for(int k=0;k<settle+N;++k){
   double t=2*pi*freq*k/fs;double y=m.process(inputAmp*sin(t),400.,dt,gain);
   if(!std::isfinite(y))return 2;
   if(k>=settle){dc+=y;sq+=y*y;pk=std::max(pk,std::abs(y));
   for(int h=1;h<=20;++h){re[h]+=y*cos(h*t);im[h]+=y*sin(h*t);}}
  }
  double rms=sqrt(std::max(0.,sq/N-dc*dc/N/N));double hs[21]{},total=0;
  for(int h=1;h<=20;++h){hs[h]=2*hypot(re[h],im[h])/N;if(h>1)total+=hs[h]*hs[h];}
  if(!(rms>1e-9 && hs[1]>1e-9))return 3;double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  std::cout<<(voice==AtrociraptorVoice::Normal?"Normal":voice==AtrociraptorVoice::Crunch?"Crunch":"German")<<","<<smooth<<","<<trim<<","<<inputAmp<<","<<gain<<","<<freq<<","<<rms<<","<<100*sqrt(total)/std::max(hs[1],1e-12)<<","<<100*hs[2]/std::max(hs[1],1e-12)<<","<<100*hs[3]/std::max(hs[1],1e-12)<<","<<pk<<","<<ms<<"\n";
 }
}
