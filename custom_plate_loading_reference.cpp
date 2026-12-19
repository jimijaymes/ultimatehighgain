#define UHG_ISOLATION
#include "Preamp.h"
#include <iostream>
#include <iomanip>
using namespace uhg;
int main(){
 double maxPlate=0,maxCath=0,maxNode=0,maxOutput=0,maxCurrent=0,maxKcl=0;long n=0;
 for(double fs:{48000.,96000.,384000.})for(double ratio:{0.,.5,1.}){
  PreampStage stage;ToneStack tone;JoseClip clip;double node=0;
  StageSpec spec{100e3,1500.,1e-6,47e-9,470e3,.12,0.};
  const double dt=1/fs, B=292.5;
  for(int k=0;k<12000;k++){
   int e=(k/2000)%6;double bass=(k/400)%2?.0:1.,mid=(k/600)%2?1.:0.,treble=(k/800)%2?1.:0.;
   auto prevTone=tone;double prevCap=clip.cap,prevCath=stage.cath;
   PlateTonePort port{tone,clip,node,dt,bass,mid,treble,100e3,470e-12,22e-9,22e-9,ratio,JoseEra(e)};
   double in=25*sin(6.283185307179586*1000*k/fs)+20*sin(6.283185307179586*137*k/fs);
   stage.process(in,B,dt,spec,1.,0.,false,false,1.,false,false,1e6,-1,-1,false,false,true,0.,0.,true,false,0.,0.,0.,&port);
   if(k==0)continue;
   auto prob=[&](double x,double* output=nullptr){auto t=prevTone;double j=0.;double y=t.process(x,dt,bass,mid,treble,100e3,470e-12,22e-9,22e-9,1.,0.,25000.,0.,3e-9,1e6,false,&j);if(output)*output=y;return j+x/1e6+clippingCurrent(x,JoseEra(e),ClipCurve::Jose);};
   const double r=10000.+1e6*ratio*(1.-ratio)+dt/.33e-6,ch=dt/spec.ck,base=prevCath/(1.+ch/spec.rk),cr=ch/(1.+ch/spec.rk);
   double pp=0,ii=0,kk=0;
   auto residual=[&](double x){double j=prob(x);if(ratio==0.)return prevCap+x+r*j;pp=(prevCap+x+r*j)/ratio;ii=(B-pp)/spec.rp-ratio*j;kk=base+cr*ii;return marshallKoren(pp-kk,stage.gridHistory-kk)-ii;};
   double lo=-2000,hi=2000;for(int step=0;step<60;step++){double x=(lo+hi)*.5;if(residual(x)>0)hi=x;else lo=x;}double x=(lo+hi)*.5;residual(x);
   if(ratio==0.){lo=0;hi=B/spec.rp;for(int step=0;step<60;step++){ii=(lo+hi)*.5;pp=B-ii*spec.rp;kk=base+cr*ii;if(marshallKoren(pp-kk,stage.gridHistory-kk)>ii)lo=ii;else hi=ii;}}
   double refOut;double j=prob(x,&refOut);
   maxPlate=std::max(maxPlate,std::abs(pp-stage.lastPlate));maxCath=std::max(maxCath,std::abs(kk-stage.cath));maxNode=std::max(maxNode,std::abs(x-port.node));maxOutput=std::max(maxOutput,std::abs(refOut-port.out));maxCurrent=std::max(maxCurrent,std::abs(ii-stage.lastCurrent));
   maxKcl=std::max(maxKcl,std::abs((B-stage.lastPlate)/spec.rp-stage.lastCurrent-ratio*j));n++;
   if(!std::isfinite(port.out))return 1;
  }
 }
 std::cout<<std::setprecision(10)<<"samples="<<n<<" plate_V="<<maxPlate<<" cathode_V="<<maxCath<<" node_V="<<maxNode<<" output_V="<<maxOutput<<" current_A="<<maxCurrent<<" kcl_A="<<maxKcl<<"\n";
 return maxPlate>.001||maxNode>.001||maxCurrent>1e-8||maxKcl>1e-8;
}
