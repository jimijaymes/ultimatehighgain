#include "MixedRate.h"
#include <cstdio>
int main(){
for(int p=0;p<=10;++p){
 uhg::processing::Split<uhg::Engine> s;
 auto& c=s.pre.controls;c.linkPower=false;c.power=uhg::PowerModel(p);c.eco=true;c.master=.5;
 s.power.controls=c;s.prepare(48000,8,2,false);
 double peak=0;
 for(int i=0;i<4096;i++){double v[16]{};s.first(.1*sin(i*.04),v);double y=s.second(v);if(!std::isfinite(y))return 1;peak=std::max(peak,std::abs(y));}
 printf("%d %.6g\n",p,peak);if(peak<1.e-6||peak>5.)return 2;
}}
