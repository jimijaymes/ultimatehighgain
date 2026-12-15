#include "MixedRate.h"
#include <iostream>
#include <iomanip>
#include <memory>
int main(){
using namespace uhg;
for(int model=0;model<6;++model)for(int arch=0;arch<(model==5?5:1);++arch)for(int block:{64,128,256,512,1024}) {
auto s=std::make_unique<processing::Split<Engine>>();
s->pre.controls.preamp=s->power.controls.preamp=static_cast<PreampModel>(model);
s->pre.controls.ac50.architecture=s->power.controls.ac50.architecture=arch;
s->prepare(48000,2,1,false);
s->start(block);
double sum=0,ss=0,peak=0; auto begin=std::chrono::steady_clock::now();double worst=0;
std::vector<float> x(block);
for(int b=0;b<32;++b){for(int i=0;i<block;++i)x[i]=float(.018*sin(6.283185307179586*1000*(b*block+i)/48000));auto t=std::chrono::steady_clock::now();if(!s->parallel(x.data(),block,0))return 2;worst=std::max(worst,std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t).count());for(double y:x){if(!std::isfinite(y))return 1;sum+=y;ss+=y*y;peak=std::max(peak,std::abs(y));std::cout<<std::setprecision(17)<<y<<'\n';}}
std::cerr<<model<<','<<arch<<','<<block<<','<<sum<<','<<ss<<','<<peak<<','<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count()<<','<<worst<<'\n';
}}
