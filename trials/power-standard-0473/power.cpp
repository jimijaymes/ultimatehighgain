#include "Amp.h"
#include <cstdio>
#include <ctime>
#include <vector>
using namespace uhg;
long long ns(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1000000000LL+t.tv_nsec;}
template<class E>void run(int id,int q,int rate,bool full){
 const int modes[]={0,1,2,4,8,15,3,7,9};constexpr int M=9,N=128;
 std::vector<E> es(M);double y[M][N],x[N];
 for(int j=0;j<M;j++){
 auto& e=es[j];auto& c=e.controls;e.experiment=modes[j];c.light=q==1;c.maxAccuracy=q==2;
 c.powerOnly=!full;c.linkPower=false;c.power=PowerModel((int[]){0,1,2,3,7,0,4,0}[id]);c.autoTube=id!=5;if(id==5)c.tube=Tube::KT77;
 c.preamp=PreampModel((int[]){0,2,9,9,11,0,6,1}[id]);if(id==3)c.rectoVoice=AmericanDiamondVoice::VariableWattageModern;
 if(id==7){c.marshallModern=true;c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.joseAdd=true;}
 c.gain=.72;c.master=.62;e.prepare(rate);}
 for(int b=0;b<48;b++){
 for(int i=0;i<N;i++){double t=(b*N+i)*6.283185307/rate;x[i]=(b<4||b>=40?0.:b<16?.04:b<28?.36:b<34?1.:.08)*(sin(220*t)+.3*sin(2033*t));}
 long long times[M],steps[M],passes[M],roots[M],worst[M]{},fails[M],pl[M],sl[M];
 for(int k=0;k<M;k++){int j=(b*5+(b%2?M-k:k))%M;auto& e=es[j];iters=limits=0;e.calls=e.roots=e.failures=e.primaryLimits=0;
 auto t0=ns();for(int i=0;i<N;i++){auto start=iters;y[j][i]=e.process(x[i]);worst[j]=std::max(worst[j],iters-start);}
 times[j]=ns()-t0;steps[j]=iters;passes[j]=e.calls;roots[j]=e.roots;fails[j]=e.failures;pl[j]=e.primaryLimits;sl[j]=limits;}
 for(int j=0;j<M;j++){
 double pk=0.,sq=0.,ref=0.;for(int i=0;i<N;i++){double d=y[j][i]-y[0][i];if(!std::isfinite(d))std::abort();pk=std::max(pk,std::abs(d));sq+=d*d;ref+=y[0][i]*y[0][i];}
 printf("%d %d %d %d %d %d %lld %lld %lld %lld %lld %lld %lld %lld %.12g %.12g %.12g\n",id,q,rate,int(full),b,modes[j],times[j],steps[j],passes[j],roots[j],worst[j],fails[j],pl[j],sl[j],pk,sq,ref);
 }}
}
int main(){for(int id=0;id<8;id++){run<Engine>(id,0,48000,false);run<Engine>(id,0,48000,true);run<LightEngine>(id,1,44100,true);run<Engine>(id,2,96000,true);fflush(stdout);}}
