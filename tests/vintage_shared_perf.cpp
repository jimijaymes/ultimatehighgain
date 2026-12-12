#define UHG_VINTAGE_COMPARE
#include "Amp.h"
#include <chrono>
#include <iostream>
#include <vector>
#include <cmath>
using namespace uhg;
int main(){
for(bool shared:{false,true})for(int os:{1,2,4})for(double gain:{.25,.75,1.})for(double input:{.01,.15})for(double f:{100.,1000.,4000.}){
 std::vector<double> ref;double baseMs=0.,baseRms=0.;
 for(bool fast:{false,true}){
 vintageSharedTrial=fast;Engine e;e.controls.preamp=PreampModel::Jose;e.controls.joseArchitecture=JoseArchitecture::Stock;e.controls.vintage.enabled=true;e.controls.vintage.shared=shared;e.controls.gain=gain;e.controls.joseGain2=gain;e.oversampling=os;e.prepare(48000.);
 constexpr int S=2400,N=2400;double sum=0.,err=0.,peak=0.;auto start=std::chrono::steady_clock::now();
 for(int i=0;i<S+N;++i){double y=e.processPreampOnly(input/5.493063*std::sin(6.283185307179586*f*i/48000.));if(!std::isfinite(y))return 2;if(i>=S){sum+=y*y;if(!fast)ref.push_back(y);else{double d=y-ref[i-S];err+=d*d;peak=std::max(peak,std::abs(d));}}}
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();if(!fast){baseMs=ms;baseRms=std::sqrt(sum/N);}else std::cout<<shared<<','<<os<<','<<gain<<','<<input<<','<<f<<','<<baseMs<<','<<ms<<','<<baseRms<<','<<std::sqrt(sum/N)<<','<<std::sqrt(err/N)<<','<<peak<<std::endl;
 }
}}
