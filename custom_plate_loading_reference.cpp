#define UHG_ISOLATION
#include "Preamp.h"
#include <iostream>
#include <iomanip>
using namespace uhg;
int main(){
 double maxPlate=0,maxCath=0,maxOutput=0,maxCurrent=0,maxKcl=0,maxNodeCurrent=0,maxMute=0;long n=0;
 for(double fs:{48000.,96000.,384000.})for(double baseMaster:{0.,.1,.5,1.}){
  PreampStage stage;ToneStack tone;
  StageSpec spec=customHighGainSpec().stages[3];
  const double dt=1/fs, B=292.5;
  for(int k=0;k<12000;k++){
   double bass=(k/400)%2?.0:1.,mid=(k/600)%2?1.:0.,treble=(k/800)%2?1.:0.;double master=k%3000<1500?baseMaster:.3;
   auto prevTone=tone;double prevCath=stage.cath;
   PlateTonePort port{tone,dt,bass,mid,treble,100e3,470e-12,22e-9,22e-9,master};
   double in=25*sin(6.283185307179586*1000*k/fs)+20*sin(6.283185307179586*137*k/fs);
   stage.process(in,B,dt,spec,1.,0.,false,false,1.,false,false,1e6,-1,-1,false,false,true,0.,0.,true,false,0.,0.,0.,&port);
   if(k==0)continue;
   double lower=1e6*master,upper=1e6-lower,shunt=lower/(1.+lower/1e6),term=upper+shunt,ratio=shunt/term;
   auto probe=[&](double x,double* output=nullptr){auto t=prevTone;double j=0.;double y=t.process(x,dt,bass,mid,treble,100e3,470e-12,22e-9,22e-9,1.,0.,25000.,0.,3e-9,term,false,&j);if(output)*output=ratio*y;return j;};
   const double ch=dt/spec.ck,base=prevCath/(1.+ch/spec.rk),cr=ch/(1.+ch/spec.rk);
   double pp=0,ii=0,kk=0,j=0;
   auto residual=[&](double plate){pp=plate;j=probe(plate);ii=(B-pp)/spec.rp-j;kk=base+cr*ii;return marshallKoren(pp-kk,stage.gridHistory-kk)-ii;};
   double lo=-2000,hi=2000;for(int step=0;step<60;step++){double x=(lo+hi)*.5;if(residual(x)>0)hi=x;else lo=x;}double x=(lo+hi)*.5;residual(x);
   double refOut;probe(x,&refOut);const double actualJ=probe(stage.lastPlate);
   maxPlate=std::max(maxPlate,std::abs(pp-stage.lastPlate));maxCath=std::max(maxCath,std::abs(kk-stage.cath));maxOutput=std::max(maxOutput,std::abs(refOut-port.out));maxCurrent=std::max(maxCurrent,std::abs(ii-stage.lastCurrent));maxNodeCurrent=std::max(maxNodeCurrent,std::abs(actualJ-port.branch));
   maxKcl=std::max(maxKcl,std::abs((B-stage.lastPlate)/spec.rp-stage.lastCurrent-actualJ));n++;
   if(master==0.)maxMute=std::max(maxMute,std::abs(port.out));
   if(!std::isfinite(port.out))return 1;
  }
 }
 std::cout<<std::setprecision(10)<<"samples="<<n<<" plate_V="<<maxPlate<<" cathode_V="<<maxCath<<" output_V="<<maxOutput<<" current_A="<<maxCurrent<<" kcl_A="<<maxKcl<<" port_current_A="<<maxNodeCurrent<<" mute_V="<<maxMute<<"\n";
 return maxPlate>.001||maxOutput>.001||maxCurrent>1e-8||maxKcl>1e-8||maxMute!=0.;
}
