#include "AtrociraptorTrial.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <array>
using namespace uhg;
enum Model {Normal,Crunch,German,Velo80Off,Velo80On,Velo90Off,Velo90On};
const char* names[]={"Atro Normal","Atro Crunch","Atro German","Velo 80s Off","Velo 80s On","Velo 90s Off","Velo 90s On"};
AtrociraptorTrialControls atroControls(int model,bool smooth){
 AtrociraptorTrialControls c;c.voice=model==1?AtrociraptorVoice::Crunch:model==2?AtrociraptorVoice::German:AtrociraptorVoice::Normal;c.smooth=smooth;return c;
}
struct UnderTest {
 int model; AtrociraptorTrial a; Preamp v;
 UnderTest(int m,bool smooth):model(m),a(atroControls(m,smooth)){
  v.velociraptor.voicing=m>=Velo90Off?VelociraptorVoicing::Nineties:VelociraptorVoicing::Modded80s;
  v.velociraptor.boost=m==Velo80On||m==Velo90On;v.velociraptor.smooth=smooth;v.velociraptor.bright=false;
 }
 double render(double x,double dt,double gain){
  return model<3?a.process(x,400.,dt,gain,.5):v.processVelociraptor(x,400.,dt,gain,.5,.5,.5,.5,false);
 }
};
void test(int model,bool smooth,double amp,double gain,int freq,int settle,int count){
 constexpr double fs=48000.,dt=1./fs;const double pi=acos(-1.);
 UnderTest m(model,smooth);
 double re[21]{},im[21]{},dc=0.,sq=0.,pk=0.;
 const int maxH=std::min(20,int(23999./freq));
 for(int i=0;i<settle+count;++i){
  const double t=2*pi*freq*i*dt;double y=m.render(amp*sin(t),dt,gain);
  if(!std::isfinite(y))throw std::runtime_error("non-finite result");
  if(i>=settle){
   dc+=y;sq+=y*y;pk=std::max(pk,std::abs(y));
   for(int h=1;h<=maxH;++h){re[h]+=y*cos(h*t);im[h]+=y*sin(h*t);}
  }
 }
 double rms=sqrt(std::max(0.,sq/count-dc*dc/count/count)),hs[21]{},total=0.;
 for(int h=1;h<=maxH;++h){hs[h]=2*hypot(re[h],im[h])/count;if(h>1)total+=hs[h]*hs[h];}
 if(!(rms>1e-9&&hs[1]>1e-9))throw std::runtime_error("zero result");
 std::cout<<names[model]<<","<<smooth<<","<<amp<<","<<gain<<","<<freq<<","<<rms<<","<<hs[1]<<","<<100*sqrt(total)/hs[1]<<","<<100*hs[2]/hs[1]<<","<<100*hs[3]/hs[1]<<","<<pk<<"\n";
}
int main(int argc,char**argv){
 std::cout<<"model,smooth,amp,gain,freq,rms,fundamental,thd,h2,h3,peak\n"<<std::setprecision(10);
 std::string mode=argc>1?argv[1]:"gain";
 if(mode=="gain"){
  for(int model=0;model<7;++model)for(bool smooth:{false,true})
  for(double amp:{.1,.3})for(double gain:{.2,.4,.5,.6,.8,1.})test(model,smooth,amp,gain,1000,9600,4800);
 }else if(mode=="frequency"){
  for(int model=0;model<7;++model)for(bool smooth:{false,true})
  for(double amp:{.001,.1})for(double gain:{.5,1.})for(int freq:{80,100,250,500,1000,2000,4000})test(model,smooth,amp,gain,freq,24000,9600);
 }else return 1;
}
