#include "Amp.h"
#include <cmath>
#include <iostream>
#include <array>
#include <cstdlib>
#include <algorithm>
using namespace uhg;
struct Stats {double min=1e30,max=-1e30,sum=0,ss=0;std::array<double,11> re{},im{};void add(double x,double ph){min=std::min(min,x);max=std::max(max,x);sum+=x;ss+=x*x;for(int h=1;h<=10;++h){re[h]+=x*std::cos(h*ph);im[h]+=x*std::sin(h*ph);}}void print(int n){double f=std::hypot(re[1],im[1]),hs=0;for(int h=2;h<=10;++h)hs+=re[h]*re[h]+im[h]*im[h];std::cout<<','<<min<<','<<max<<','<<sum/n<<','<<2*f/n<<','<<100*std::sqrt(hs)/std::max(f,1e-15);}};
int main(int argc,char**argv){constexpr double pi=3.141592653589793,fs=48000.,cal=.775*1.4142135623730951/.19952623149688797;constexpr int W=9600,N=4800;int variant=std::atoi(argv[1]),voice=std::atoi(argv[2]);coldDriveAudit=variant;
std::cout<<"variant,voice,tight,gain1,gain2,input,freq,cutoff_fraction";for(auto s:{"boost_grid","boost_plate","cold_grid","cold_cath","cold_vgk","cold_plate_raw","cold_plate_out","recovery_grid","output"})for(auto q:{"min","max","mean","fund","thd"})std::cout<<','<<s<<'_'<<q;std::cout<<'\n';
for(int tight:{0,1})for(double g:{.5,.75,1.})for(double g2:{.5,1.})for(double input:{.015,.05,.15,.3})for(double f:{100.,1000.,3000.}){if(variant==5&&g2!=1.)continue;Engine e;auto&c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=1;c.joseExtraStage=true;c.joseAdd=true;c.joseBias=voice?ColdBias::Soldano:ColdBias::Marshall;c.kongSmooth=0;c.gain=g;c.joseGain2=g2;c.kongTrim=.67;c.kongBoostLevel=.7;c.joseEra=JoseEra::Open;c.brightMode=c.kongBright2=10;c.master=.25;c.kongTight=tight;e.oversampling=2;e.prepare(fs);std::array<Stats,9> a;int cut=0;for(int i=0;i<W+N;++i){double ph=2*pi*f*i/fs,y=e.processPreampOnly(input/cal*std::sin(ph));if(i<W)continue;auto&b=e.preamp.stages[1];auto&d=e.preamp.stages[2];auto&r=e.preamp.stages[3];const bool filt=voice&&variant!=1;double values[]={b.gridHistory,b.lastPlate,d.gridHistory,d.cath,d.gridHistory-d.cath,d.lastPlate,filt?d.plateFiltered:d.lastPlate,r.gridHistory,y};for(int k=0;k<9;++k){if(!std::isfinite(values[k]))return 2;a[k].add(values[k],ph);}cut+=d.lastCurrent<1e-6;}
std::cout<<variant<<','<<voice<<','<<tight<<','<<g<<','<<g2<<','<<input<<','<<f<<','<<double(cut)/N;for(auto&s:a)s.print(N);std::cout<<'\n';}}
