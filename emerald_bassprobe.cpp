#include "EmeraldBassProbe.h"
#include <iostream>
#include <cmath>
using namespace uhg;
int main(){constexpr double fs=48000.,dt=1/fs;realtimeOptTrial=15;stageOptTrial=7;topologyOptTrial=15;KorenScope k(true,true);for(int v=0;v<=6;v++)for(double f:{80.,330.,1000.,4000.}){EmeraldBassProbe a;double s=0,c=0;for(int i=0;i<14400;i++){double th=6.283185307179586*f*i/fs;double y=a.process(i<4800?0.:.005493063*sin(th),450,dt,.3,.5,.5,.5,.25,EmeraldVoice::Boutique,v);if(i>=9600){s+=sin(th)*y;c+=cos(th)*y;}}std::cout<<v<<','<<f<<','<<2*hypot(s,c)/4800<<'\n';}}
