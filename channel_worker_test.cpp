#include "ChannelWorker.h"
#include "MixedRate.h"
#include "PowerEdition.h"
#include <memory>
#include <stdexcept>
#include <iostream>
#include <cstring>
using namespace uhg;
using namespace uhg::processing;
static void require(bool ok){if(!ok)throw std::runtime_error("channel worker parity");}
template<class E>void check(ChannelWorker& worker,bool improved,int quality,int rate,int factor,bool iir,int model){
 auto ref=std::make_unique<Split<E>[]>(2);
 auto test=std::make_unique<ChannelPath<E>[]>(2);
 Controls c;c.preamp=model==0?PreampModel::BritishGold:model==1?PreampModel::Emerald:PreampModel::AmericanDiamond;
 c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.marshallModern=true;c.gain=.62;c.master=.45;
 c.light=quality==2;c.eco=quality==1;c.maxAccuracy=quality==3;c.reactiveLoad=ReactiveLoad::I;
 auto init=[&](auto& e){
  e.pre.controls=e.power.controls=c;
  configurePowerEdition(e.pre,improved);configurePowerEdition(e.power,improved);
  e.prepare(rate,factor,factor,iir,iir?0:33);
 };
 for(int ch=0;ch<2;ch++){init(ref[ch]);init(test[ch]);}
 float expected[2][257]{},actual[2][257]{};
 int offset=0,block=0;
 for(int n:{1,17,64,127,128,257,31,32}){
  auto process=[&](auto& path,int ch,float* output){
   const int old=aaTrial;aaTrial=factor<=2?1:0;
   for(int j=0;j<n;j++){
    double volts[16]{};path.first(.06*std::sin((offset+j)*(ch?.051:.123)),volts);
    output[j]=float(path.second(volts));require(std::isfinite(output[j]));
   }
   aaTrial=old;
  };
  for(int i=0;i<2;i++)process(ref[i],i,expected[i]);
  auto render=[&](int i){process(test[i],i,actual[i]);};
  worker.stereo(block%3!=1,render);
  require(!std::memcmp(actual,expected,sizeof actual));
  offset+=n;++block;
 }
}
int main(){
 ChannelWorker worker;
 for(int cycle=0;cycle<12;cycle++){
  if(cycle%3)worker.start();
  int counts[2]{};
  auto job=[&](int i){++counts[i];};
  for(int n=0;n<1000;n++)worker.stereo(true,job);
  require(counts[0]==1000&&counts[1]==1000);
  worker.stop();
 }
 worker.start();int cases=0;
 for(int sr:{44100,48000,96000})for(int f:{1,2,4})for(bool iir:{false,true})for(int q=0;q<4;q++)for(bool p:{false,true}){
  if(f==1&&iir)continue;
  int m=cases%3;
  if(q==2)check<LightEngine>(worker,p,q,sr,f,iir,m);
  else check<Engine>(worker,p,q,sr,f,iir,m);
  ++cases;
 }
 worker.stop();std::cout<<cases<<" stereo configurations, variable blocks, exact parity; 12000 dispatches passed\n";
}
