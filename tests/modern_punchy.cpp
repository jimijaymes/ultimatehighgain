#include "Amp.h"
#include <iostream>
#include <cmath>
#include <array>
using namespace uhg;
int main(){
 for(int mode:{0,1,2})for(int eco:{0,1})for(double nfb:{0.,.5,1.})for(double f:{80.,200.,1000.,4000.})for(double in:{.01,.15}){
 Engine e;auto& c=e.controls;c.preamp=PreampModel::Marshall;c.marshallModern=mode!=0;c.modernPunchy=mode==2;c.modernNfb=nfb;c.eco=eco;c.gain=.8;c.master=.4;c.stockHT=1;c.bass=c.mid=c.treble=c.presence=.5;e.oversampling=2;e.prepare(48000);
 double sum=0;std::array<double,5> re{},im{};constexpr int N=4800;
 for(int i=0;i<9600+N;++i){double y=e.process(in/5.493063*sin(6.283185307179586*f*i/48000));if(!std::isfinite(y))return 2;if(i>=9600){sum+=y*y;for(int k=0;k<5;++k){double a=6.283185307179586*f*(k+1)*i/48000;re[k]+=y*cos(a);im[k]+=y*sin(a);}}}
 double h[5],thd=0;for(int k=0;k<5;++k){h[k]=2*hypot(re[k],im[k])/N;if(k)thd+=h[k]*h[k];}
 std::cout<<mode<<','<<eco<<','<<nfb<<','<<f<<','<<in<<','<<sqrt(sum/N)<<','<<100*sqrt(thd)/std::max(h[0],1e-12);for(double v:h)std::cout<<','<<v;std::cout<<std::endl;
 }
}
