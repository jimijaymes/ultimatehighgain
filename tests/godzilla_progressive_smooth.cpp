#define UHG_ISOLATION
#define UHG_PROGRESSIVE_SMOOTH_AUDIT
#include "Amp.h"
#include <array>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <algorithm>
using namespace uhg;
constexpr double pi=3.14159265358979323846, sr=48000.;
struct Window {
 double sum=0,ss=0,peak=0;int n=0;
 void add(double x){sum+=x;ss+=x*x;peak=std::max(peak,std::abs(x));++n;}
 double rms()const{return n?std::sqrt(std::max(0.,ss/n-std::pow(sum/n,2))):0.;}
};
struct Spectrum {
 Window w;std::array<double,15> re{},im{};
 void add(double x,const std::array<double,15>& co,const std::array<double,15>& si){w.add(x);for(int k=0;k<15;++k){re[k]+=x*co[k];im[k]+=x*si[k];}}
 void write(int valid)const{
  double h[15]{};for(int k=0;k<valid;++k)h[k]=2*std::hypot(re[k],im[k])/w.n;
  double lo=0,hi=0;for(int k=1;k<std::min(valid,5);++k)lo+=h[k]*h[k];for(int k=5;k<valid;++k)hi+=h[k]*h[k];
  std::cout<<','<<w.rms()<<','<<w.peak<<','<<h[0]<<','<<100*std::sqrt(lo)/std::max(h[0],1e-12)<<','<<100*std::sqrt(hi)/std::max(h[0],1e-12);
  for(double a:h)std::cout<<','<<a;
 }
};
void setup(Engine& e,int mode,int cold,int smooth,double gain,int cap,double level){
 auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=mode;c.joseExtraStage=mode!=0;c.joseAdd=cold;c.kongSmooth=smooth;c.gain=c.joseGain2=gain;c.kongTrim=.67;c.kongBoostLevel=level;c.joseEra=JoseEra::Open;c.brightMode=c.kongBright2=cap;c.bass=c.mid=c.treble=.5;c.master=.25;c.kongTight=true;e.oversampling=2;e.prepare(sr);
}
int main(int argc,char** argv){
 if(argc!=4)return 1;
 int mode=std::atoi(argv[1]),cold=std::atoi(argv[2]),smooth=std::atoi(argv[3]);
 std::cout<<std::setprecision(11);
 std::cout<<"kind,mode,cold,smooth,variant,gain,bright_pf,boost_level,input_peak_v,freq_hz,valid_bins";
 for(const char* node:{"s1","s2","s3","s4","preamp","full_amp"})
  for(const char* metric:{"rms","peak","fundamental_or_first_bin","h2_h5_pct_or_other_bins","h6_h15_pct","b1","b2","b3","b4","b5","b6","b7","b8","b9","b10","b11","b12","b13","b14","b15"})std::cout<<','<<node<<'_'<<metric;
 for(const char* node:{"preamp","full_amp"})for(int k=0;k<5;++k)std::cout<<','<<node<<"_win"<<k<<"_rms,"<<node<<"_win"<<k<<"_peak";
 std::cout<<'\n';
 for(int variant=0;variant<(smooth==0?2:4);++variant) {
  if(mode==0&&variant==1)continue;
  if(mode==0&&smooth==0&&variant!=0)continue;
  progressiveSmoothTrial=variant;
  for(double gain:{.5,.75,1.})for(int cap:{0,10,5})for(double level:{.25,.5}){
   if(mode==0&&level==.25)continue;
   for(int kind=0;kind<6;++kind){
    // 200 Hz, 1 kHz and 3 kHz at guitar level, low-level 1 kHz reference,
    // two-tone 700/1100 Hz and 200 Hz decaying note with 2 ms attack.
    const bool decay=kind==5,imd=kind==4;
    double f=kind==0||decay?200.:kind==2?3000.:kind==4?700.:1000.;
    double input=kind==3?.01:decay?.30:.15;
    int valid=imd?8:std::min(15,int(20000./f));
    std::array<double,15> freq{};
    if(imd){freq={700.,1100.,400.,300.,1500.,1800.,2200.,2600.};}
    else for(int k=0;k<valid;++k)freq[k]=(k+1)*f;
    Engine e;setup(e,mode,cold,smooth,gain,cap,level);
    std::array<Spectrum,6> m{};std::array<Window,5> wp{},wa{};
    const int warm=12000, n=decay?24000:4800;
    for(int i=0;i<warm+n;++i){
     const int j=i-warm;double t=double(decay?std::max(0,j):i)/sr;
     double x=decay?(j<0?0.:input*(1-std::exp(-t/.002))*std::exp(-t/.16)*std::sin(2*pi*f*t)):imd?input*.5*(std::sin(2*pi*700*t)+std::sin(2*pi*1100*t)):input*std::sin(2*pi*f*t);
     double y=e.process(x/5.493063),v=e.auditPreampVolts;if(!std::isfinite(y)||!std::isfinite(v))return 2;
     if(j<0)continue;
     if(decay){int k=j<480?0:j<1920?1:j<4800?2:j<12000?3:4;wp[k].add(v);wa[k].add(y);}
     else{
      std::array<double,15> co{},si{};for(int k=0;k<valid;++k){co[k]=std::cos(2*pi*freq[k]*t);si[k]=std::sin(2*pi*freq[k]*t);}
      for(int k=0;k<4;++k){auto& s=e.preamp.stages[k];double plate=s.plateFiltered!=0.?s.plateFiltered:s.lastPlate;if(!std::isfinite(plate))return 3;m[k].add(plate,co,si);}
      m[4].add(v,co,si);m[5].add(y,co,si);
     }
    }
    std::cout<<kind<<','<<mode<<','<<cold<<','<<smooth<<','<<variant<<','<<gain<<','<<(cap==10?750:cap==5?2700:0)<<','<<level<<','<<input<<','<<f<<','<<(decay?0:valid);
    if(decay){for(int k=0;k<120;++k)std::cout<<",0";}else for(const auto& a:m)a.write(valid);
    for(const auto& a:wp)std::cout<<','<<a.rms()<<','<<a.peak;
    for(const auto& a:wa)std::cout<<','<<a.rms()<<','<<a.peak;
    std::cout<<'\n';
   }
  }
 }
}
