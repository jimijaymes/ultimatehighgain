#define UHG_ISOLATION
#include "Amp.h"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <cstring>
#include <vector>
using namespace uhg;
constexpr double tau=6.283185307179586,fs=48000.;
int main(int argc,char**argv){
 std::cout<<std::setprecision(12);
 if(argc>1 && std::string(argv[1])=="device"){
  auto t=data(Tube::EL34);
  std::cout<<"vp,vg,vs,plate_mA,screen_mA\n";
  for(double vs:{200.,250.,265.,300.,325.,400.,450.,500.,600.})for(double vg:{-80.,-60.,-45.,-35.,-25.,-20.,-18.,-15.,-13.5,-12.,-10.,-5.,0.,5.})for(double vp:{0.,1.,5.,10.,25.,50.,100.,150.,250.,300.,325.,400.,450.,500.,600.,800.,1000.})std::cout<<vp<<','<<vg<<','<<vs<<','<<plate(t,vp,vg,vs)*1000<<','<<screenCurrent(t,vp,vg,vs)*1000<<'\n';
  return 0;
 }
 std::cout<<"model,tube,mode,os,path,drive,hz,idle_plate_mA,idle_screen_mA,bias,output,THD,H2,H3,H5,phase,screen_peak_mA,screen_mean_mA,plate_peak_mA,supply_min,screen_min,kcl_V,primary_V,feedback_exhausted,imd,recovery_db_s,ms,p99block_ms,maxblock_ms,hash\n";
 int sub=argc>1?atoi(argv[1]):0;
 auto run=[&](PowerModel m,int mode,int os,int path,double drive,int hz,bool kt77=false){
  Engine e;auto& c=e.controls;c.linkPower=false;c.power=m;c.autoTube=!kt77;c.tube=kt77?Tube::KT77:nativeTube(m);c.powerOnly=path==0;c.eco=mode==1;c.maxAccuracy=mode==2;c.reactiveLoad=ReactiveLoad::I;c.gain=.65;c.master=.4;c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.preamp=m==PowerModel::AmericanWhite?PreampModel::AmericanWhite:m==PowerModel::AmericanTight?PreampModel::AmericanTight:m==PowerModel::BritishDiamond30||m==PowerModel::BritishDiamond50||m==PowerModel::Boutique?PreampModel::BritishDiamond:m==PowerModel::AmericanDiamondVintage||m==PowerModel::AmericanDiamondModern||m==PowerModel::AmericanDiamondMini?PreampModel::AmericanDiamond:m==PowerModel::AmericanWhiteModern?PreampModel::AmericanWhiteModern:PreampModel::BritishGold;c.ac50Modern=false;e.oversampling=os;e.prepare(fs);
  auto s=[&](double x){if(path==1)return e.process(x);double y=0.;for(int i=0;i<os;++i)y+=e.step(x,true);return y/os;};
  for(int i=0;i<4800;i++)s(0.);
  double idle=e.measuredPlate1*1000,ids=e.measuredScreen*1000,bias=e.bias;
  int n=4800;for(int i=0;i<9600;i++)s(drive*sin(tau*hz*i/fs));
  double re[11]{},im[11]{},maxsc=0,sc=0,pp=0,bmin=1e9,smin=1e9,pr=0,sr=0;uint64_t hash=1469598103934665603ULL;std::vector<double> blocks;
  auto prev=std::chrono::steady_clock::now();
  auto start=prev;auto exhaust=e.auditFeedbackExhausted;
  for(int i=0;i<n;i++){
   double p=tau*hz*i/fs,y=s(drive*sin(p));if(!std::isfinite(y)){std::cerr<<"nonfinite\n";exit(2);}
   uint64_t bits;memcpy(&bits,&y,8);hash=(hash^bits)*1099511628211ULL;
   for(int h=1;h<=10&&h*hz<fs/2;h++){re[h]+=y*cos(h*p);im[h]+=y*sin(h*p);}
   maxsc=std::max(maxsc,e.measuredScreen);sc+=e.measuredScreen;pp=std::max(pp,std::max(e.measuredPlate1,e.measuredPlate2));bmin=std::min(bmin,e.supply);smin=std::min(smin,e.screen);sr=std::max(sr,e.testScreenResidual);pr=std::max(pr,e.testPrimaryResidual);
   if(i%64==63){auto now=std::chrono::steady_clock::now();blocks.push_back(std::chrono::duration<double,std::milli>(now-prev).count());prev=now;}
  }
  double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();std::sort(blocks.begin(),blocks.end());double h[11]{},hs=0;for(int j=1;j<=10;j++){h[j]=2*hypot(re[j],im[j])/n;if(j>1)hs+=h[j]*h[j];}
  double f=std::max(h[1],1e-15),imd=0,rec=0;
  if(hz==1000 && os==1 && path==0 && mode==0){
   double r[5]{},q[5]{},freq[]={400,550,150,250,700};for(int i=0;i<9600;i++){double p=tau*i/fs,y=s(.5*drive*(sin(p*400)+sin(p*550)));if(i>=4800)for(int j=0;j<5;j++){r[j]+=y*cos(freq[j]*p);q[j]+=y*sin(freq[j]*p);}}
   double a[5];for(int j=0;j<5;j++)a[j]=r[j]*r[j]+q[j]*q[j];imd=100*sqrt((a[2]+a[3]+a[4])/std::max(1e-24,a[0]+a[1]));
   double reference=0;for(int b=0;b<30;b++){double r=0,q=0;for(int j=0;j<480;j++){double p=tau*(b*480+j)/fs,y=s(.05*drive*sin(1000*p)+(b>=10&&b<15?drive*sin(100*p):0));r+=y*cos(1000*p);q+=y*sin(1000*p);}double a=hypot(r,q);if(b>=5&&b<10)reference+=a/5;else if(b>=15)rec+=.01*std::abs(20*log10(std::max(a,1e-15)/std::max(reference,1e-15)));}
  }
  std::cout<<int(m)<<','<<int(c.tube)<<','<<mode<<','<<os<<','<<path<<','<<drive<<','<<hz<<','<<idle<<','<<ids<<','<<bias<<','<<h[1]<<','<<100*sqrt(hs)/f<<','<<100*h[2]/f<<','<<100*h[3]/f<<','<<100*h[5]/f<<','<<atan2(re[1],im[1])<<','<<1000*maxsc<<','<<1000*sc/n<<','<<pp*1000<<','<<bmin<<','<<smin<<','<<sr<<','<<pr<<','<<e.auditFeedbackExhausted-exhaust<<','<<imd<<','<<rec<<','<<ms<<','<<blocks[size_t(.99*(blocks.size()-1))]<<','<<blocks.back()<<','<<hash<<std::endl;
 };
 const auto gold=PowerModel::BritishGold;
 if(sub==0){for(int m=0;m<=10;++m)for(double d:{.1,1.,4.,12.})run(PowerModel(m),0,1,0,d,1000);for(double d:{.1,1.,4.,12.})run(gold,0,1,0,d,1000,true);}
 else if(sub==1){for(auto m:{gold,PowerModel::BritishDiamond30,PowerModel::AmericanWhite,PowerModel::AmericanTight})for(double d:{.1,4.})for(int f:{100,4000})run(m,0,1,0,d,f);for(double d:{.1,4.})for(int f:{100,4000})run(gold,0,1,0,d,f,true);}
 else if(sub==2){for(auto m:{gold,PowerModel::BritishDiamond30,PowerModel::AmericanWhite,PowerModel::AmericanTight})for(int mode:{1,2})for(double d:{.1,4.})run(m,mode,1,0,d,1000);for(int mode:{1,2})for(double d:{.1,4.})run(gold,mode,1,0,d,1000,true);}
 else if(sub==3){for(auto m:{gold,PowerModel::BritishDiamond30,PowerModel::AmericanWhite,PowerModel::AmericanTight})for(double d:{.01,.15,.6})for(int os:{1,2})run(m,0,os,1,d,1000);for(double d:{.01,.15,.6})for(int os:{1,2})run(gold,0,os,1,d,1000,true);}
}
