#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include <algorithm>
#include <chrono>
using namespace uhg;
constexpr int fs=48000,n=4800,warm=24000;
constexpr double tau=6.283185307179586,cal=.775*1.4142135623730951/0.19952623149688797;
int main(int argc,char**argv){
 if(argc!=6)return 2;
 int ht=atoi(argv[1]),bright=atoi(argv[2]),gp=atoi(argv[3]),vb=atoi(argv[4]),nf=atoi(argv[5]);
 std::cout<<std::setprecision(12)<<"ht,bright_pf,gain_plus,v2_boost,nfb_ohm,gain,master,input_peak_v,hz,section,fundamental,rms,thd_h2_h15,imd,peak,finite,ns_sample,bplus,screen,pi_rail,v2_rail,v1_rail,v1a_plate,v1b_plate,v2a_plate,v1a_cath,v1b_cath,v2a_cath,bias,preamp_current";
 for(int h=2;h<=15;++h)std::cout<<",h"<<h;std::cout<<"\n";
 for(int g=0;g<=10;++g)for(double master:{.25,.5})for(double input:{.03,.15,.5})for(int hz:{100,200,400,1000,2000,4000,8000,0})for(int section=0;section<2;++section){
  Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;c.joseEra=JoseEra::Open;c.joseStageMode=0;c.stockHT=ht;c.stockGainPlus=gp;c.stockV2Boost=vb;c.stockNfb=nf;c.gain=g*.1;c.master=master;c.bass=c.mid=c.treble=c.presence=.5;c.brightMode=bright==470?3:4;c.linkPower=true;c.marshallModern=false;c.joseExtraStage=false;e.prepare(fs);
  auto tick=[&](double x){return section?e.process(x):e.processPreampOnly(x);};
  auto x=[&](int i){return input/cal*(hz?sin(tau*hz*i/fs):.5*(sin(tau*700*i/fs)+sin(tau*1900*i/fs)));};
  for(int i=0;i<warm;++i)tick(x(i));std::vector<double> y(n);bool finite=true;double mean=0,peak=0;
  double rails[12]{};auto start=std::chrono::steady_clock::now();
  for(int i=0;i<n;++i){y[i]=tick(x(i+warm));finite&=std::isfinite(y[i]);mean+=y[i]/n;peak=std::max(peak,std::abs(y[i]));
   auto& p=e.preamp;double r1=p.hbeRail,r2=p.hbeDriverRail;
   double v[]={e.supply,e.screen,e.piSupplyNode,r2,r1,r1-100000.*p.stages[0].lastCurrent,r1-100000.*p.stages[1].lastCurrent,r2-100000.*p.stages[2].lastCurrent,p.stages[0].cath,p.stages[1].cath,p.stages[2].cath,e.bias};
   for(int j=0;j<12;++j){rails[j]+=v[j]/n;finite&=std::isfinite(v[j]);}
  }
  double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/n;
  double sq=0;for(double v:y)sq+=(v-mean)*(v-mean)/n;
  auto amp=[&](int f){double re=0,im=0;for(int i=0;i<n;++i){double ph=tau*f*i/fs;re+=y[i]*cos(ph);im+=y[i]*sin(ph);}return 2*std::hypot(re,im)/n;};
  double amps[16]{},harm=0,imd=0;
  if(hz){for(int h=1;h<=15&&h*hz<fs/2;++h){amps[h]=amp(h*hz);if(h>1)harm+=amps[h]*amps[h];}}
  else{amps[1]=std::hypot(amp(700),amp(1900));for(int f:{500,1200,2600,3100,3300,4500}){double z=amp(f);imd+=z*z;}imd=std::sqrt(imd)/std::max(amps[1],1e-15);}
  double thd=hz?std::sqrt(harm)/std::max(amps[1],1e-15):0.;
  std::cout<<ht<<','<<bright<<','<<gp<<','<<vb<<','<<(nf==1?68000:nf==2?27000:100000)<<','<<g<<','<<master<<','<<input<<','<<hz<<','<<(section?"full":"preamp")<<','<<amps[1]<<','<<sqrt(sq)<<','<<thd<<','<<imd<<','<<peak<<','<<finite<<','<<ns;
  for(int j=0;j<12;++j){std::cout<<',';if(section|| (j>=3&&j<=10))std::cout<<rails[j];}
  std::cout<<','<<e.stockPreampCurrent();for(int h=2;h<=15;++h){std::cout<<',';if(hz&&h*hz<fs/2)std::cout<<amps[h];}std::cout<<"\n";
 }
}
