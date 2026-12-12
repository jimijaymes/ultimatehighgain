#include "Amp.h"
#include <iostream>
#include <cmath>
#include <array>
#include <cstdlib>
using namespace uhg;
constexpr double pi=3.141592653589793;
int main(int argc,char**argv){
 int mode=atoi(argv[1]),pad=atoi(argv[2]);if(mode==0&&pad!=0)return 0;
 for(int smooth:{0,1,2})for(double gain:{.5,.75,1.})for(double input:{.01,.15})for(double hz:{100.,1000.,4000.}){
 Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=mode==2?3:mode;c.joseExtraStage=true;c.boostPadTrial=pad;c.kongSmooth=smooth;c.gain=gain;c.joseGain2=.7;c.brightMode=10;c.kongBright2=10;c.master=.25;c.bass=c.mid=c.treble=c.presence=.5;c.joseEra=JoseEra::Open;c.kongTrim=.67;e.oversampling=2;e.prepare(48000);
 constexpr int S=12000,N=4800;double sum=0,pre=0,grid=0,gm=0,gsq=0;std::array<double,5> re{},im{};
 for(int i=0;i<S+N;++i){double x=input/5.493063*sin(2*pi*hz*i/48000),y=e.process(x);if(!std::isfinite(y))return 2;if(i>=S){sum+=y*y;pre+=e.auditPreampVolts*e.auditPreampVolts;double g=e.preamp.stages[mode==2?3:2].gridHistory;gm+=g;gsq+=g*g;for(int k=0;k<5;++k){double t=2*pi*hz*(k+1)*i/48000;re[k]+=y*cos(t);im[k]+=y*sin(t);}}}
 double h[5],thd=0;for(int k=0;k<5;++k){h[k]=2*hypot(re[k],im[k])/N;if(k)thd+=h[k]*h[k];}
 std::cout<<mode<<','<<pad<<','<<smooth<<','<<gain<<','<<input<<','<<hz<<','<<sqrt(std::max(0.,gsq/N-gm*gm/N/N))<<','<<sqrt(pre/N)<<','<<sqrt(sum/N)<<','<<100*sqrt(thd)/std::max(h[0],1e-12);for(double z:h)std::cout<<','<<z;std::cout<<std::endl;
 }
}
