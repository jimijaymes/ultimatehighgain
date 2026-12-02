#include "Preamp.h"
#include <iostream>
#include <cmath>
#include <cstdlib>
int main(int argc,char**argv){
double tr=atof(argv[1]),hotr=atof(argv[2]);constexpr double fs=48000,pi=3.141592653589793;
std::cout<<"treble_r,hot_r,kind,shift,treble,bass,tight,hot,g1,g2,input,hz,rms,fund,thd\n";
auto run=[&](int kind,int shift,double treble,double bass,int tight,bool hot,double g1,double g2,double input,int f){
uhg::AC50EQ eq;uhg::AC50Preamp p;uhg::AC50Controls c;c.architecture=2;c.saturate=true;c.turbo=hot;c.tight=tight;c.shift[0]=shift;
double re[11]{},im[11]{},sum=0,ss=0;int n=4800;
for(int i=0;i<14400;++i){double ph=2*pi*f*i/fs,x=input*sin(ph);double y=kind==0?eq.process(x,1/fs,bass,treble,shift,2,0):p.process(x,390,1/fs,g1,g2,bass,treble,c,false);if(!std::isfinite(y))std::exit(2);if(i<9600)continue;sum+=y;ss+=y*y;for(int h=1;h<=10&&h*f<fs/2;++h){re[h]+=y*cos(h*ph);im[h]+=y*sin(h*ph);}}
double fund=hypot(re[1],im[1]),harm=0;for(int h=2;h<=10&&h*f<fs/2;++h)harm+=re[h]*re[h]+im[h]*im[h];std::cout<<tr<<','<<hotr<<','<<kind<<','<<shift<<','<<treble<<','<<bass<<','<<tight<<','<<hot<<','<<g1<<','<<g2<<','<<input<<','<<f<<','<<sqrt(std::max(0.,ss/n-(sum/n)*(sum/n)))<<','<<2*fund/n<<','<<sqrt(harm)/std::max(1e-15,fund)<<'\n';};
if(hotr==150000)for(int shift=0;shift<4;++shift)for(int t=0;t<=10;++t)for(double b:{.25,.5,.75})for(int f:{40,80,150,250,400,500,700,1000,1500,2000,3000,4000,6000,8000,10000,16000})run(0,shift,t/10.,b,0,false,.5,.5,1.,f);
if(tr==0)for(int tight:{0,1,2,3})for(bool hot:{false,true})for(double g1:{.25,.5,.75,1.})for(double g2:{.25,.5,.75,1.})for(double input:{.05,.2,.6})for(int f:{80,250,1000,4000,8000})run(1,1,.5,.5,tight,hot,g1,g2,input,f);
}
