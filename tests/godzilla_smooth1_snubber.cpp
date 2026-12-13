#define UHG_ISOLATION
#define UHG_SMOOTH1_SNUBBER_AUDIT
#include "Amp.h"
#include <array>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
using namespace uhg;
constexpr double pi=3.14159265358979323846;
constexpr int S=12000,N=4800;
struct Meter {
 double sum=0.,ss=0.,lo=std::numeric_limits<double>::infinity(),hi=-std::numeric_limits<double>::infinity();
 std::array<double,5> re{},im{};
 void add(double x,const std::array<double,5>& c,const std::array<double,5>& s){
  sum+=x;ss+=x*x;lo=std::min(lo,x);hi=std::max(hi,x);
  for(int h=0;h<5;++h){re[h]+=x*c[h];im[h]+=x*s[h];}
 }
 void write() const {
  const double dc=sum/N,rms=std::sqrt(std::max(0.,ss/N-dc*dc));
  std::array<double,5> h{};for(int j=0;j<5;++j)h[j]=2*std::hypot(re[j],im[j])/N;
  double d=0.;for(int j=1;j<5;++j)d+=h[j]*h[j];
  std::cout<<','<<rms<<','<<dc<<','<<hi-lo<<','<<(h[0]>1e-10?100*std::sqrt(d)/h[0]:0.);
  for(double a:h)std::cout<<','<<a;
 }
};
int main(int argc,char** argv){
 if(argc!=4)return 1;
 const int mode=std::atoi(argv[1]),pad=std::atoi(argv[2]),cold=std::atoi(argv[3]);smooth1TrialPad=pad!=0;
 std::cout<<std::setprecision(12)<<"mode,early_pad,cold,snubber_pf,gain1,gain2,trim,boost_level,input_peak_v,frequency_hz";
 for(const char* node:{"s1_grid","s1_plate","s2_grid","s2_plate","s3_grid","s3_plate","s4_grid","s4_plate","preamp","full_amp"})
  for(const char* metric:{"rms_ac","dc","pkpk","thd_h2_h5_pct","h1_peak","h2_peak","h3_peak","h4_peak","h5_peak"})std::cout<<','<<node<<'_'<<metric;
 std::cout<<'\n';
 constexpr double gains[5][2]={{.5,.5},{.75,.75},{1.,1.},{1.,.5},{.5,1.}};
 for(int pf:{0,100,220,330,470})for(const auto& g:gains)for(double trim:{.67})for(double level:{.5})for(double in:{.01,.15})for(double freq:{100.,1000.,4000.}){
  if(mode==0&&level!=.5)continue;
  smooth1TrialPf=pf;
  Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=mode;c.joseExtraStage=true;c.joseAdd=cold;c.kongSmooth=1;c.gain=g[0];c.joseGain2=g[1];c.kongTrim=trim;c.kongBoostLevel=level;c.joseEra=JoseEra::Open;c.brightMode=c.kongBright2=10;c.bass=c.mid=c.treble=.5;c.master=.25;c.kongTight=true;e.oversampling=2;e.prepare(48000);
  std::array<Meter,10> m{};
  for(int i=0;i<S+N;++i){
   double phase=2*pi*freq*i/48000.,y=e.process(in/5.493063*std::sin(phase));if(!std::isfinite(y))return 2;
   if(i<S)continue;
   std::array<double,5> co{},si{};for(int h=0;h<5;++h){co[h]=std::cos((h+1)*phase);si[h]=std::sin((h+1)*phase);}
   for(int j=0;j<4;++j){
    double grid=e.preamp.stages[j].gridHistory,plate=e.preamp.stages[j].plateFiltered!=0.?e.preamp.stages[j].plateFiltered:e.preamp.stages[j].lastPlate;
    if(!std::isfinite(grid)||!std::isfinite(plate))return 3;
    m[2*j].add(grid,co,si);m[2*j+1].add(plate,co,si);
   }
   if(!std::isfinite(e.auditPreampVolts))return 4;
   m[8].add(e.auditPreampVolts,co,si);m[9].add(y,co,si);
  }
  std::cout<<mode<<','<<pad<<','<<cold<<','<<pf<<','<<g[0]<<','<<g[1]<<','<<trim<<','<<level<<','<<in<<','<<freq;
  for(const auto& meter:m)meter.write();std::cout<<'\n';
 }
}
