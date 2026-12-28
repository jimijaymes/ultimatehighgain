#include "AtrociraptorTrial.h"
#include <iostream>
#include <iomanip>
using namespace uhg;
int main(){
 constexpr double fs=48000.,dt=1./fs;const double pi=acos(-1.);
 std::cout<<"voice,smooth,amp,gain,freq,fundamental,rms\n"<<std::setprecision(10);
 for(auto voice:{AtrociraptorVoice::Normal,AtrociraptorVoice::Crunch,AtrociraptorVoice::German})for(bool smooth:{false,true})
 for(double amp:{.001,.1})for(double gain:{.5,1.})for(int freq:{80,100,250,500,1000,2000,4000}){
  AtrociraptorTrialControls c;c.voice=voice;c.smooth=smooth;AtrociraptorTrial m(c);
  const int settle=24000,N=9600;
  double re=0.,im=0.,dc=0.,sq=0.;
  for(int i=0;i<settle+N;++i){
   double t=2*pi*freq*i*dt;double y=m.process(amp*sin(t),400.,dt,gain);
   if(!std::isfinite(y))return 2;
   if(i>=settle){re+=y*cos(t);im+=y*sin(t);dc+=y;sq+=y*y;}
  }
  double fundamental=2*hypot(re,im)/N,rms=sqrt(std::max(0.,sq/N-dc*dc/N/N));
  if(!(fundamental>1e-9&&rms>1e-9))return 3;
  std::cout<<(voice==AtrociraptorVoice::Normal?"Normal":voice==AtrociraptorVoice::Crunch?"Crunch":"German")<<","<<smooth<<","<<amp<<","<<gain<<","<<freq<<","<<fundamental<<","<<rms<<"\n";
 }
}
