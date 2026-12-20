#include "Amp.h"
#include <cstdio>
#include <ctime>
#include <vector>
using namespace uhg;
long long ns(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1000000000LL+t.tv_nsec;}
template<class E>void run(bool economy){
 constexpr int N=128;
 for(int id=0;id<7;id++)for(int full=0;full<2;full++)for(int rate:{48000,96000}){
  if(rate!=48000)continue;
  std::vector<E> es(4);
  for(auto& e:es){
    auto& c=e.controls;c.eco=economy;c.light=!economy;c.preamp=PreampModel((int[]){0,1,1,9,2,10,11}[id]);
    if(id==1||id==2){c.joseArchitecture=id==1?BritishGoldArchitecture::Godzilla:BritishGoldArchitecture::Velociraptor;c.joseAdd=true;c.velociraptor.boost=true;}
    if(id==3)c.rectoVoice=AmericanDiamondVoice::VariableWattageModern;
    c.master=.4;c.gain=.7;c.joseGain2=.7;e.prepare(rate);
  }
  double in[N],y[4][N];long long cost[4],g[4],m[4],f[4];
  for(int b=0;b<96*rate/48000;b++){
    for(int i=0;i<N;++i){
      double t=(b*N+i)*48000./rate;
      double u=t-8192.;
      in[i]=t<2048?0.:t<4096?.002*sin(t*6.283185307179586/48.):t<8192?.1*sin(t*6.283185307179586/48.):u<1024?.55*(sin(u*.044)+.35*sin(u*.62)):u<2048?.003*sin(u*.13):0.;
    }
    for(int k=0;k<4;k++){
      int j=(b+k)%4;auto& e=es[j];fastMask=j;
      auto t=ns();for(int i=0;i<N;i++){y[j][i]=full?e.process(in[i]):e.processPreampOnly(in[i]);if(!std::isfinite(y[j][i]))std::abort();}
      cost[j]=ns()-t;g[j]=economy;m[j]=0;f[j]=0;
    }
    for(int j=0;j<4;j++){fprintf(stderr,"%d %d %d %d %d %lld %lld %lld %lld\n",id,full,rate,b,j,cost[j],g[j],m[j],f[j]);fwrite(y[j],sizeof(double),N,stdout);}
  }
 }}

int main(){run<LightEngine>(false);run<Engine>(true);}
