#define UHG_ISOLATION
#include "MixedRate.h"
#include <iostream>
#include <chrono>
#include <iomanip>
using namespace uhg;
void setup(Controls& c,int clip,int mode){
 c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::CustomHighGain;c.joseEra=JoseEra(clip);c.gain=.8;c.joseGain2=.8;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.joseSAT=true;c.joseStageMode=0;c.linkPower=true;c.reactiveLoad=ReactiveLoad::I;c.maxAccuracy=mode==3;c.eco=mode==1;c.light=mode==2;c.joseAdd=false;c.joseBias=ColdBias::Native;c.joseExtraStage=false;
}
template<class F> void measure(F f,int path,int clip,int mode){
 std::vector<double> x(48000);for(int i=0;i<48000;++i)x[i]=(.07*sin(i*.081811)+.035*sin(i*.13241)) / 5.493063;
 for(int i=0;i<4800;++i)f(x[i]);
 double sum=0,peak=0;std::vector<double> ts;for(int j=0;j<250;j++){auto start=std::chrono::steady_clock::now();for(int i=0;i<128;++i){double y=f(x[j*128+i]);if(!std::isfinite(y))exit(4);sum+=y*y;peak=std::max(peak,std::abs(y));}ts.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());}
 std::sort(ts.begin(),ts.end());std::cout<<path<<','<<clip<<','<<mode<<','<<ts[125]<<','<<ts[237]<<','<<ts.back()<<','<<sqrt(sum/32000)<<','<<peak<<'\n';
}
template<class E>void ordinary(int path,int clip,int mode){
 E e;setup(e.controls,clip,mode);e.prepare(48000);measure([&](double x){return path==0?e.process(x):e.processPreampOnly(x);},path,clip,mode);
}
int main(){std::cout<<std::setprecision(10)<<"path,clip,mode,median_us_128,p95_us_128,max_us_128,rms,peak\n";for(int clip:{0,1,2,3,4,5})for(int mode:{0,1,2,3}){if(mode==2){ordinary<LightEngine>(0,clip,mode);ordinary<LightEngine>(1,clip,mode);}else{ordinary<Engine>(0,clip,mode);ordinary<Engine>(1,clip,mode);}if(mode<=1){processing::Split<Engine> s;setup(s.pre.controls,clip,mode);s.power.controls=s.pre.controls;s.prepare(48000,8,2,false);measure([&](double x){double v[16]{};s.first(x,v);return s.second(v);},2,clip,mode);}}}
