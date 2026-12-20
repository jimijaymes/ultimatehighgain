#define UHG_ISOLATION
#include "MixedRate.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <memory>
#include <vector>
#include <string>
using namespace uhg;
constexpr int fs=48000;
constexpr double tau=6.283185307179586,cal=5.493063;
Controls settings(int amp){
 Controls c;
 c.reactiveLoad=ReactiveLoad::I;c.bass=c.mid=c.treble=c.presence=.5;c.resonance=0; c.brightMode=8;c.joseEra=JoseEra::Open;c.joseExtraStage=false;c.joseGain2=.5;c.volume=1.;
 c.gain=.3;c.master=.6;
 if(amp==0){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.stockHT=1;c.marshallModern=false;c.stockNfb=0;}
 if(amp==1){c.preamp=PreampModel::BritishDiamond;c.linkPower=false;c.power=PowerModel::BritishDiamond30;c.autoTube=true;c.ac50.architecture=0;c.ac50.masterBypass=true;c.ac50.depth={3,3};c.gain=0.;c.joseGain2=.6;c.master=.25;c.ac30CathodeR=47.;}
 if(amp==2){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyRed;c.linkPower=true;}
 return c;
}
struct Rig{
 std::unique_ptr<processing::Split<Engine>> s=std::make_unique<processing::Split<Engine>>();
 double pre=0.;int quality;
 Rig(int a,int q):quality(q){s->pre.controls=s->power.controls=settings(a);s->prepare(fs,q?4:1,q?2:1,false);aaTrial=q?0:1;}
 double tick(double v){double x[16]{};s->first(v/cal,x);pre=quality?(x[0]+x[1])*.5:x[0];double y=s->second(x);if(!std::isfinite(y)||!std::isfinite(pre))throw std::runtime_error("nonfinite");return y;}
 Engine& e(){return s->power;}
 void warm(double secs=.35){for(int i=0;i<int(fs*secs);i++)tick(0.);}
};
struct Stats {
 double i[2][16]{},q[2][16]{},ss[2]{},avg[2]{},peak[2]{};
 int n=0,nh=0;
 void add(double pre,double y,double phase,int hmax){
  n++;nh=hmax;double x[]={y,pre};for(int k=0;k<2;k++){ss[k]+=x[k]*x[k];avg[k]+=x[k];peak[k]=std::max(peak[k],std::abs(x[k]));}
  for(int h=1;h<=nh;++h){double a=cos(h*phase),b=sin(h*phase);for(int k=0;k<2;k++){i[k][h]+=a*x[k];q[k][h]+=b*x[k];}}
 }
 void log(int k){double h[16]{},sum=0;for(int j=1;j<=nh;j++){h[j]=2*hypot(i[k][j],q[k][j])/n;if(j>1)sum+=h[j]*h[j];}
  std::cout<<','<<h[1]<<','<<sqrt(std::max(0.,ss[k]/n-pow(avg[k]/n,2)))<<','<<peak[k]<<','<<100*sqrt(sum)/std::max(1e-15,h[1])<<','<<atan2(i[k][1],q[k][1]);
  for(int j=2;j<=9;j++)std::cout<<','<<(j<=nh?100*h[j]/std::max(1e-15,h[1]):-1.);
 }
};
void tone(int a,int quality,double d,int f){
 Rig r(a,quality);r.warm();auto& e=r.e();double id=e.measuredPlate1*1000,ids=e.measuredScreen*1000,bias=e.bias,cath=e.cathodeV,idB=e.supply,idS=e.screen;int warm=fs/8,n=fs/10,hmax=std::min(15,23999/f);Stats s;
 double minB=1e9,minS=1e9,maxScreen=0.,maxPlate=0.,sumScreen=0.,kcl=0.,pri=0.,gridMin=1e9,gridMax=-1e9,maxCath=0.;auto ex=e.auditFeedbackExhausted;
 for(int i=0;i<warm+n;i++){double p=tau*f*i/fs, y=r.tick(d*sin(p));if(i<warm)continue;s.add(r.pre,y,p,hmax);minB=std::min(minB,e.supply);minS=std::min(minS,e.screen);maxScreen=std::max(maxScreen,e.measuredScreen*1000);sumScreen+=e.measuredScreen*1000;maxPlate=std::max(maxPlate,1000*std::max(e.measuredPlate1,e.measuredPlate2));kcl=std::max(kcl,e.testScreenResidual);pri=std::max(pri,e.testPrimaryResidual);gridMin=std::min({gridMin,e.testGrid1,e.testGrid2});gridMax=std::max({gridMax,e.testGrid1,e.testGrid2});maxCath=std::max(maxCath,e.cathodeV);}
 std::cout<<a<<','<<quality<<','<<d<<','<<f<<','<<int(e.activePower)<<','<<int(e.active)<<','<<id<<','<<ids<<','<<bias<<','<<cath<<','<<idB<<','<<idS<<','<<minB<<','<<minS<<','<<maxScreen<<','<<sumScreen/n<<','<<maxPlate<<','<<maxCath<<','<<gridMin<<','<<gridMax<<','<<kcl<<','<<pri<<','<<e.auditFeedbackExhausted-ex;
 s.log(0);s.log(1);std::cout<<std::endl;
}
void dynamic(int a,int qual){
 Rig r(a,qual);r.warm();double re[5]{},im[5]{},pr[5]{},pq[5]{};int f[]={400,550,150,250,700};
 for(int i=0;i<fs*3/10;i++){double t=tau*i/fs,y=r.tick(.05*(sin(t*400)+sin(t*550)));if(i<fs/5)continue;for(int h=0;h<5;h++){re[h]+=y*cos(t*f[h]);im[h]+=y*sin(t*f[h]);pr[h]+=r.pre*cos(t*f[h]);pq[h]+=r.pre*sin(t*f[h]);}}
 double z[5],p[5];for(int h=0;h<5;h++){z[h]=re[h]*re[h]+im[h]*im[h];p[h]=pr[h]*pr[h]+pq[h]*pq[h];}
 std::cerr<<"imd,"<<a<<','<<qual<<','<<100*sqrt((z[2]+z[3]+z[4])/std::max(1e-24,z[0]+z[1]))<<','<<100*sqrt((p[2]+p[3]+p[4])/std::max(1e-24,p[0]+p[1]))<<'\n';
 Rig b(a,qual);b.warm();
 // 10 mV pilot, 250 mV 100 Hz transient for 100 ms; pilot level per 10 ms block.
 for(int k=0;k<65;k++){double x=0,y=0,u=0,v=0,pp=0;auto& e=b.e();double B=1e9,S=1e9,C=0;for(int j=0;j<480;j++){int i=k*480+j;double t=tau*i/fs, ph=t*1000;double out=b.tick(.01*sin(ph)+(k>=30&&k<40?.25*sin(t*100):0.));x+=out*cos(ph);y+=out*sin(ph);u+=b.pre*cos(ph);v+=b.pre*sin(ph);pp=std::max(pp,std::abs(out));B=std::min(B,e.supply);S=std::min(S,e.screen);C=std::max(C,e.cathodeV);}std::cerr<<"burst,"<<a<<','<<qual<<','<<k<<','<<2*hypot(x,y)/480<<','<<2*hypot(u,v)/480<<','<<pp<<','<<B<<','<<S<<','<<C<<'\n';}
}
int main(int argc,char**argv){
 int a=atoi(argv[1]),q=atoi(argv[2]);std::cout<<std::setprecision(12);std::cerr<<std::setprecision(12);
 std::cout<<"amp,quality,input_Vpk,hz,power,tube,idle_plate_mA,idle_screen_total_mA,bias_V,cathode_V,idle_B_V,idle_screen_V,min_B_V,min_screen_V,screen_peak_mA,screen_avg_mA,plate_peak_mA,max_cathode_V,grid_min_V,grid_max_V,kcl_residual_V,primary_residual_V,feedback_exhausted";
 for(auto name:{"out","pre"}){std::cout<<','<<name<<"_fund,"<<name<<"_rms,"<<name<<"_peak,"<<name<<"_THD_percent,"<<name<<"_phase";for(int h=2;h<=9;h++)std::cout<<','<<name<<"_H"<<h;}
 std::cout<<'\n';
 if(q==0){for(double d:{.005,.025,.05,.10,.25,.50})tone(a,q,d,1000);for(double d:{.005,.10,.25})for(int f:{80,160,320,640,2000,4000,8000})tone(a,q,d,f);}
 else{for(double d:{.005,.10,.25})for(int f:{80,1000,4000})tone(a,q,d,f);}
 dynamic(a,q);
}
