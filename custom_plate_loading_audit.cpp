#define UHG_ISOLATION
#include "MixedRate.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <complex>
#include <cstring>
using namespace uhg;
static constexpr double tau=6.283185307179586,fs=48000.,cal=5.493063;
int main(int argc,char**argv){
 const int subset=argc>1?atoi(argv[1]):0;
 std::cout<<std::setprecision(14)<<"model,clip,gain,gain2,input_v,hz,path,cpu,os,master,fund,thd,rms,peak,H2,H3,H4,H5,H6,H7,H8,H9,H10,overload_recovery_db_s,imd_pct,plate_min,plate_max,cath_min,cath_max,current_max,tube_residual_max,kcl_max,elapsed_ms,hash\n";
 auto run=[&](int model,int clip,double gain,double g2,double drive,int freq,int path,int cpu,int os,double master){
  Engine e;auto& c=e.controls;c.joseArchitecture=model==0?BritishGoldArchitecture::CustomHighGain:model==1?BritishGoldArchitecture::Godzilla:model==2?BritishGoldArchitecture::BritishGold80s:model==3?BritishGoldArchitecture::Velociraptor:BritishGoldArchitecture::Chemistry;
  c.preamp=PreampModel::BritishGold;c.joseEra=JoseEra(clip);c.gain=gain;c.joseGain2=g2;c.master=master;c.bass=c.mid=c.treble=c.presence=.5;c.joseSAT=model!=2;c.joseStageMode=0;c.linkPower=true;c.reactiveLoad=ReactiveLoad::I;c.maxAccuracy=cpu==3;c.eco=cpu==1;c.light=cpu==2;c.joseAdd=false;c.joseBias=ColdBias::Native;c.joseExtraStage=false;e.oversampling=os;e.prepare(fs);
  auto s=[&](double x){return path?e.processPreampOnly(x/cal):e.process(x/cal);};
  int warm=9600,n=4800;for(int i=0;i<warm;++i)s(drive*sin(tau*freq*i/fs));
  double a[11]{},b[11]{},ss=0.,sum=0.,peak=0.,minp=1e9,maxp=-1e9,mink=1e9,maxk=-1e9,maxi=0.,res=0.,kcl=0.;uint64_t hash=1469598103934665603ULL;
  auto start=std::chrono::steady_clock::now();
  for(int i=0;i<n;++i){double ph=tau*freq*i/fs,y=s(drive*sin(ph));if(!std::isfinite(y)){std::cerr<<"nonfinite\n";exit(1);}uint64_t bits;std::memcpy(&bits,&y,sizeof y);hash=(hash^bits)*1099511628211ULL;sum+=y;ss+=y*y;peak=std::max(peak,std::abs(y));
   for(int h=1;h<=10&&h*freq<24000;++h){a[h]+=y*cos(h*ph);b[h]+=y*sin(h*ph);}
   if(model==0){auto& st=e.preamp.stages[3];auto supply=e.preampSupply();minp=std::min(minp,st.lastPlate);maxp=std::max(maxp,st.lastPlate);mink=std::min(mink,st.cath);maxk=std::max(maxk,st.cath);maxi=std::max(maxi,std::abs(st.lastCurrent));res=std::max(res,std::abs(marshallKoren(st.lastPlate-st.cath,st.gridHistory-st.cath)-st.lastCurrent));
#ifdef UHG_COUPLED_PLATE_CANDIDATE
   // From committed capacitor history and actual node, exact physical series current.
   const double v=e.preamp.plateToneNode,cap=e.preamp.jose.cap,j=(st.lastPlate-cap-v)/10000.;kcl=std::max(kcl,std::abs((supply-st.lastPlate)/100000.-st.lastCurrent-j));
#endif
   }}
  double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  double fund=2*hypot(a[1],b[1])/n,hs=0.;for(int h=2;h<=10;++h)hs+=4*(a[h]*a[h]+b[h]*b[h])/(double(n)*n);
  double recovery=0.,imd=0.;
  if(freq==1000&&drive==.1&&os==1&&cpu==0){
   for(int i=0;i<14400;++i)s(.01*sin(tau*1000*i/fs));
   double prior=0;for(int block=0;block<30;++block){double re=0,im=0;for(int j=0;j<480;j++){int i=block*480+j;double p=tau*1000*i/fs,y=s(.01*sin(p)+(block>=5&&block<15?.25*sin(tau*100*i/fs):0));re+=y*cos(p);im+=y*sin(p);}double level=hypot(re,im);if(block<5)prior+=level/5;else if(block>=15)recovery+=std::abs(20*log10(std::max(level,1e-15)/std::max(prior,1e-15)))*.01;}
   double rr[5]{},ii[5]{},hz[]={400,550,150,250,700};for(int i=0;i<14400;++i){double p=tau*i/fs,y=s(.05*(sin(p*400)+sin(p*550)));if(i>=9600)for(int h=0;h<5;h++){rr[h]+=y*cos(p*hz[h]);ii[h]+=y*sin(p*hz[h]);}}double pp[5];for(int h=0;h<5;h++)pp[h]=rr[h]*rr[h]+ii[h]*ii[h];imd=100*sqrt((pp[2]+pp[3]+pp[4])/std::max(1e-24,pp[0]+pp[1]));
  }
  std::cout<<model<<','<<clip<<','<<gain<<','<<g2<<','<<drive<<','<<freq<<','<<path<<','<<cpu<<','<<os<<','<<master<<','<<fund<<','<<100*sqrt(hs)/std::max(fund,1e-15)<<','<<sqrt(std::max(0.,ss/n-sum*sum/n/n))<<','<<peak;
  for(int h=2;h<=10;++h)std::cout<<','<<2*hypot(a[h],b[h])/n/std::max(fund,1e-15);
  std::cout<<','<<recovery<<','<<imd<<','<<minp<<','<<maxp<<','<<mink<<','<<maxk<<','<<maxi<<','<<res<<','<<kcl<<','<<elapsed<<','<<hash<<'\n';
 };
 if(subset==0){
  for(int clip:{0,1,2,3})for(double gain:{.2,.5,.8,1.})for(double d:{.001,.1,.25})for(int f:{100,1000,4000})for(int path:{0,1})run(0,clip,gain,gain,d,f,path,0,1,.4);
 }else if(subset==1){for(int model:{1,2,3,4})for(double g:{.2,.8})for(int cpu:{0,1,3})for(int path:{0,1})run(model,0,g,g,.1,1000,path,cpu,1,.4);}
 else if(subset==2){for(int clip:{0,1,2,3,4,5})for(int cpu:{0,1,2,3})for(int os:{1,2})for(int path:{0,1})run(0,clip,.8,.8,.1,1000,path,cpu,os,.4);}
 else if(subset==3){for(int clip:{0,1,2,3})for(double g:{.2,.8,1.})for(double master:{.1,.4,.8})for(double g2:{.3,.8})run(0,clip,g,g2,.1,1000,0,0,1,master);}
}
