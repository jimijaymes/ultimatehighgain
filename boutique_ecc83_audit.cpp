#include "Preamp.h"
#include <iostream>
#include <cmath>
int main(){constexpr double dt=1./48000.,tau=6.283185307179586;for(int mode:{0,3})for(int hz:{100,1000,4000})for(double gain:{.2,.5,1.})for(double drive:{.025,.1,.4}){uhg::AC50Preamp p;uhg::AC50Controls c;c.architecture=mode;c.masterBypass=true;double ss=0,re[6]={},im[6]={};for(int i=0;i<48000;++i){double ph=tau*hz*i*dt;double y=p.process(drive*sin(ph),460.,dt,gain,0.,.5,.5,c,false);if(!std::isfinite(y))return 1;if(i>=43200){ss+=y*y;for(int h=1;h<=5;++h){re[h]+=y*cos(h*ph);im[h]+=y*sin(h*ph);}}}double f=hypot(re[1],im[1]),d=0;for(int h=2;h<=5;++h)d+=re[h]*re[h]+im[h]*im[h];std::cout<<mode<<','<<hz<<','<<gain<<','<<drive<<','<<sqrt(ss/4800)<<','<<sqrt(d)/std::max(f,1e-15)<<'\n';if(f<1e-9)return 2;}}
