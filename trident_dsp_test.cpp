#include "TridentDSP.h"
#include <iostream>
#include <chrono>
int main(){
 using namespace uhg::trident;
 if(route(Input::Mono,1,-1,true)!=0||route(Input::Right,1,-1,true)!=-1||route(Input::Right,1,0,false)!=1)return 1;
 auto p=pan(-1,0,true);if(p[0]!=1||p[1]!=0)return 2;
 auto q=pan(0,0,false);if(q[0]!=1||q[1]!=0)return 3;
 MixRamp mix;mix.prepare(48000);mix.set({1,1});mix.set({0,0});for(int i=0;i<960;++i){float l=0,r=0;mix.mix(1,l,r);}if(mix.audible())return 4;
 Settings s;s.delayMs=1.;Post post;post.prepare(48000);post.set(s,false);
 for(int i=0;i<48;++i)if(post.tick(i==0?1.f:0.f)!=0.f)return 5;
 if(std::abs(post.tick(0.f))<.001f)return 6;
 auto lanes=std::make_unique<std::array<AmpLane,3>>();
 for(int j=0;j<3;++j){
  auto& l=(*lanes)[j];l.prepare(48000,j,s);
  double peak=0,sum=0;const int n=4800;auto t=std::chrono::steady_clock::now();
  for(int i=0;i<n;++i){double y=l.tick(.05*std::sin(i*.057595865));if(!std::isfinite(y))return 7;peak=std::max(peak,std::abs(y));sum+=y*y;}
  auto ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/n;
  std::cout<<j<<","<<ns<<","<<ns*48000./1e7<<","<<peak<<","<<std::sqrt(sum/n)<<std::endl;
  if(peak<1e-8||peak>10.)return 8;
 }
}
