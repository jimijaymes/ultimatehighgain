#define UHG_ISOLATION
#include "Amp.h"
#include <array>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <algorithm>
using namespace uhg;
constexpr double pi=3.14159265358979323846,sr=48000.;
constexpr int warm=14400,N=4800,H=15;
struct Meter{
 double sum=0,ss=0,lo=1e100,hi=-1e100;std::array<double,H> re{},im{};
 void add(double x,const std::array<double,H>& co,const std::array<double,H>& si,int h){
 sum+=x;ss+=x*x;lo=std::min(lo,x);hi=std::max(hi,x);for(int k=0;k<h;++k){re[k]+=x*co[k];im[k]+=x*si[k];}
 }
 void write(int h)const{
 double dc=sum/N,ac=std::max(0.,ss/N-dc*dc),a[H]{};
 for(int k=0;k<h;++k)a[k]=2*std::hypot(re[k],im[k])/N;
 double harm=0.;for(int k=1;k<h;++k)harm+=a[k]*a[k];
 double fund=std::max(1e-12,a[0]);
 std::cout<<','<<std::sqrt(ac)<<','<<dc<<','<<hi-lo<<','<<a[0]/std::sqrt(2.)<<','<<100*std::sqrt(harm)/fund<<','<<100*std::sqrt(std::max(0.,2*ac-a[0]*a[0]))/fund;
 for(double v:a)std::cout<<','<<v;
 }
};
int main(int argc,char** argv){
 if(argc!=5)return 1;
 int mode=std::atoi(argv[1]),voice=std::atoi(argv[2]),smooth=std::atoi(argv[3]),tight=std::atoi(argv[4]);const int coldIndex=mode==1?2:1;
 const int r=mode==0?2:3;
 std::cout<<std::setprecision(12)<<"mode,voice,smooth,tight,gain1,gain2,trim,boost_level,master,input_peak_v,freq_hz,bright_pf,harmonics";
 for(const char* node:{"s1_grid_v","s1_plate_v","s2_grid_v","s2_plate_v","s3_grid_v","s3_plate_v","s4_grid_v","s4_plate_v","cold_warm_grid_v","cold_warm_plate_v","recovery_grid_v","recovery_plate_v","preamp_out_v","power_out_v","digital_out"})
  for(const char* metric:{"rms_ac","dc","pkpk","fund_rms","thd_pct","thdn_pct","h1_peak","h2_peak","h3_peak","h4_peak","h5_peak","h6_peak","h7_peak","h8_peak","h9_peak","h10_peak","h11_peak","h12_peak","h13_peak","h14_peak","h15_peak"})std::cout<<','<<node<<'_'<<metric;
 std::cout<<'\n';
 constexpr double gains[1][2]={{.75,.75}};
 for(const auto& g:gains)for(double level:{.7})for(double master:{.25})for(double in:{.001,.15})for(double freq:{40.,50.,60.,80.,100.,130.,160.,200.,250.,320.,400.,500.,630.,800.,1000.,1250.,1600.,2000.,2500.,3000.,3200.,4000.,5000.,6300.,8000.,10000.}){
  Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=mode;c.joseExtraStage=mode!=0;c.joseAdd=voice!=0;c.joseBias=c.coldBias=voice==2?ColdBias::Soldano:ColdBias::Marshall;c.joseBypass=c.coldBypass=CathodeBypass::Native;c.kongSmooth=smooth;c.gain=g[0];c.joseGain2=g[1];c.kongTrim=.6;c.kongBoostLevel=level;c.joseEra=JoseEra::Open;c.brightMode=c.kongBright2=10;c.bass=c.mid=c.treble=.5;c.master=master;c.kongTight=tight!=0;c.marshallModern=true;c.linkPower=true;e.oversampling=2;e.prepare(sr);
  std::array<Meter,15> m{};int h=std::min(H,int(20000./freq));
  for(int i=0;i<warm+N;++i){
   double phase=2*pi*freq*i/sr,y=e.process(in/5.493063*std::sin(phase));if(i<warm)continue;
   std::array<double,15> x{};
   auto plate=[&](int j){const auto& s=e.preamp.stages[j];return s.plateFiltered!=0.?s.plateFiltered:s.lastPlate;};
   for(int j=0;j<=r;++j){x[2*j]=e.preamp.stages[j].gridHistory;x[2*j+1]=plate(j);}
   x[8]=e.preamp.stages[coldIndex].gridHistory;x[9]=plate(coldIndex);
   x[10]=e.preamp.stages[r].gridHistory;x[11]=plate(r);
   x[12]=e.auditPreampVolts;x[13]=y*e.coeff.outputDen/0.251188643150958;x[14]=y;
   std::array<double,H> co{},si{};for(int k=0;k<h;++k){co[k]=std::cos((k+1)*phase);si[k]=std::sin((k+1)*phase);}
   for(int k=0;k<15;++k){if(!std::isfinite(x[k]))return 2;m[k].add(x[k],co,si,h);}
  }
  std::cout<<mode<<','<<voice<<','<<smooth<<','<<tight<<','<<g[0]<<','<<g[1]<<','<<.6<<','<<level<<','<<master<<','<<in<<','<<freq<<",750,"<<h;for(const auto& a:m)a.write(h);std::cout<<'\n';
 }
}
