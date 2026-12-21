#include "CabinetMix.h"
#include <stdexcept>
#include <iostream>
static void check(bool ok){if(!ok)throw std::runtime_error("cabinet mix mismatch");}
int main(){
 uhg::CabinetMix mix;
 mix.prepare(48000);
 float l=.4f,r=-.25f;
 mix.process(&l,&r,1,{});
 check(l==.4f&&r==-.25f);
 mix.reset();mix.process(&l,&r,1,{100,0,-100,0});
 check(l==-.25f&&r==.4f);
 for(int pan=-100;pan<=100;++pan)for(int source=0;source<2;source++){
  l=1;r=1;mix.reset();
  mix.process(&l,&r,1,{float(pan),source?-60.f:-6.f,float(pan),source?-6.f:-60.f});
  check(std::abs(l*l+r*r-std::pow(10.f,-.6f))<1.e-6f);
  if(!pan)check(std::abs(l-r)<1.e-6f);
 }
 mix.reset();l=r=1;mix.process(&l,&r,1,{0,-60,0,-60});check(l==0&&r==0);
 mix.reset();l=1;r=0;mix.process(&l,&r,1,{});
 float prev=0;
 for(int n:{127,1,512,320}){
  float a[512],b[512];std::fill_n(a,n,1.f);std::fill_n(b,n,0.f);
  mix.process(a,b,n,{100,0,-100,0});
  for(int i=0;i<n;i++){
   check(b[i]>=prev&&b[i]-prev<.0011f&&std::abs(a[i]+b[i]-1.f)<.0001f);
   prev=b[i];
  }
 }
 check(prev==1.f);
 std::cout<<"Cabinet pan, level, mute and automation passed\n";
}
