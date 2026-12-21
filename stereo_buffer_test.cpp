#include "MixedRate.h"
#include <iostream>
#include <memory>
#include <stdexcept>

// Allow every job to finish to isolate routing from machine speed.
template<class E>
void check(int factor,int wf,int delay,bool dualMono){
 using S=uhg::processing::Split<E>;
 constexpr int frames=128, total=frames*44;
 const int sizes[]={128,64,17,103,1,255,45,127,128};
 auto paths=std::make_unique<S[]>(2);
 auto refs=std::make_unique<S[]>(2);
 std::array<std::vector<float>,2> actual,expected;
 for(int c=0;c<2;c++){
  auto& path=paths[c];
  auto& ref=refs[c];
  path.prepare(48000,factor,wf,false);
  ref.prepare(48000,factor,wf,false);
  path.reserveBuffered(frames);
  path.startBuffered(frames);
  path.beginEpoch();
  actual[c].resize(total);
  expected[c].resize(total);
  for(int i=0;i<total;i++){
   float x=float(.12*std::sin(i*(c&&!dualMono?.073:.042)));
   actual[c][i]=x;
   if(i+delay*frames<total){
    double v[16]{};
    uhg::aaTrial=factor<=2?1:0;
    ref.first(x,v);
    uhg::aaTrial=0;
    expected[c][i+delay*frames]=float(ref.second(v));
   }
  }
 }
 for(int i=0,k=0;i<total;k++){
  const int n=std::min(sizes[k%std::size(sizes)],total-i);
  for(int c=0;c<2;c++){
   auto& path=paths[c];
   if(!path.bufferedSamples(actual[c].data()+i,n,frames,factor<=2?1:0,delay,refs[c].pre.controls))
    throw std::runtime_error("worker not started");
  }
  const auto limit=std::chrono::steady_clock::now()+std::chrono::seconds(10);
  for(int c=0;c<2;c++)while(!paths[c].drained()){
   if(std::chrono::steady_clock::now()>limit)throw std::runtime_error("worker timeout");
   std::this_thread::yield();
  }
  i+=n;
 }
 for(int c=0;c<2;c++){
  if(paths[c].underruns.load()||actual[c]!=expected[c])throw std::runtime_error("buffered sample mismatch");
  if(!std::any_of(actual[c].begin(),actual[c].end(),[](float x){return std::abs(x)>1e-6f;}))
   throw std::runtime_error("silent output");
 }
 if((actual[0]==actual[1])!=dualMono)throw std::runtime_error("channel separation");
}
int main(){
 const int pf[]={1,2,4,8,8},wf[]={1,1,2,2,4};
 for(int q=0;q<5;q++)for(bool same:{true,false}){
  check<uhg::Engine>(pf[q],wf[q],q<2?8:16,same);
  check<uhg::LightEngine>(pf[q],wf[q],q<2?8:16,same);
 }
 std::cout<<"20 variable-block stereo and dual-mono cases passed\n";
}
