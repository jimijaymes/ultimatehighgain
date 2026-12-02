#include "Preamp.h"
#include <iostream>
#include <cmath>
int main(){
constexpr double fs=96000,pi=3.141592653589793;
std::cout<<"mode,shift,depth,bass,treble,hz,fund\n";
for(int mode:{0,1,2})for(int shift:{0,1,2,3})for(int depth:{0,1,2,3})for(double bass:{.25,.5,.75})for(int t=0;t<=10;++t)for(int f:{40,80,150,250,400,500,700,1000,1500,2000,3000,4000,6000,8000,10000,16000}){
uhg::AC50EQ eq;double re=0,im=0;int n=9600;
for(int i=0;i<19200;++i){double ph=2*pi*f*i/fs,y=eq.process(sin(ph),1/fs,bass,t/10.,shift,depth,mode);if(i>=9600){re+=y*cos(ph);im+=y*sin(ph);}}
std::cout<<mode<<','<<shift<<','<<depth<<','<<bass<<','<<t/10.<<','<<f<<','<<2*std::hypot(re,im)/n<<'\n';}}
