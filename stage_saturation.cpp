#include "Amp.h"
#include "reference032/Amp.h"
#include <array>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <type_traits>
#include <string>
constexpr double tau=6.283185307179586;
struct Stats{double sum=0,sq=0,peak=0;std::array<double,20> re{},im{};void add(double x,double ph){sum+=x;sq+=x*x;peak=std::max(peak,std::abs(x));for(int h=1;h<=20;++h){re[h-1]+=x*std::cos(h*ph);im[h-1]+=x*std::sin(h*ph);}}};
template<class E,class M> void sweep(M m,int mode,int path,bool nofb,double v){
 E e;e.controls.linkPower=false;e.controls.power=m;e.controls.powerOnly=true;e.controls.preamp=decltype(e.controls.preamp)::DualRectifier;e.controls.master=.5;e.controls.eco=mode==1;if constexpr(std::is_same_v<E,uhg::Engine>)e.controls.light=mode==3;e.controls.disableFeedback=nofb;e.controls.inverterOnly=path==1;e.controls.benchDirect=path==2;e.traceDirect=path==2;e.prepare(48000);
 constexpr int warm=24000,n=4800;std::array<Stats,16> stats{};double fbRes=0,prRes=0,scrRes=0;
 for(int i=0;i<warm+n;++i){double ph=tau*i/48.;double out=e.process(v*std::sqrt(2.)*std::sin(ph)/5.493063);if(i<warm)continue;double na=0;std::array<double,16> x{e.tracePIIn,e.traceFeedback,e.tracePI1,e.tracePI2,e.tracePI1-e.tracePI2,e.traceGrid1,e.traceGrid2,e.traceGrid1-e.traceGrid2,e.traceI1,e.traceI2,e.traceCharge1,e.traceCharge2,e.tracePrimary,path==1?out:e.fb,e.supply,e.cathodeV};for(int j=0;j<16;++j)stats[j].add(x[j],ph);fbRes=std::max(fbRes,e.traceFeedbackResidual);prRes=std::max(prRes,e.tracePrimaryResidual);scrRes=std::max(scrRes,e.traceScreenResidual);}
 const char* labels[]={"pi_input","feedback","pi1","pi2","pi_diff","grid1","grid2","grid_diff","grid_current1","grid_current2","cap_voltage1","cap_voltage2","primary","output","bplus","cathode"};
 for(int j=0;j<16;++j){if((mode==1||path==1)&&j>=5&&j<=12)continue;if(path==1&&(j==14||j==15))continue;auto &a=stats[j];double ac=std::sqrt(std::max(0.,a.sq/n-std::pow(a.sum/n,2))),fund=std::hypot(a.re[0],a.im[0])*std::sqrt(2.)/n,harm=0;for(int h=1;h<20;++h)harm+=2*(a.re[h]*a.re[h]+a.im[h]*a.im[h])/(double(n)*n);std::cout<<int(m)<<','<<mode<<','<<path<<','<<nofb<<','<<v<<','<<labels[j]<<','<<a.sum/n<<','<<ac<<','<<a.peak<<','<<fund<<','<<(fund>1e-12?100*std::sqrt(harm)/fund:-1)<<','<<(fund>1e-12?100*std::sqrt(std::max(0.,ac*ac-fund*fund))/fund:-1)<<','<<fbRes<<','<<prRes<<','<<scrRes;for(int h=0;h<20;++h)std::cout<<','<<a.re[h]*std::sqrt(2.)/n<<','<<a.im[h]*std::sqrt(2.)/n;std::cout<<'\n';}
}
int main(int argc,char**argv){if(argc<2)return 2;int m=std::stoi(argv[1]);std::cout<<std::setprecision(10)<<"model,mode,path,nofb,input_vrms,node,dc,ac_rms,peak,fund_rms,thd,thdn,feedback_residual_max,primary_residual_max,screen_residual_max";for(int h=1;h<=20;++h)std::cout<<",h"<<h<<"_cos_rms,h"<<h<<"_sin_rms";std::cout<<'\n';for(int mode:{0,1,2,3})for(int path:{0,1,2})for(bool nofb:{false,true}){if(path==1&&!nofb)continue;if(path==2&&(mode==1||!nofb))continue;for(double v:{.01,.1,.5,1.,2.,4.,6.,8.,10.,12.,14.,16.,18.,20.,24.,28.,32.}){if(mode==2)sweep<uhg_max032::Engine>(static_cast<uhg_max032::PowerModel>(m),mode,path,nofb,v);else sweep<uhg::Engine>(static_cast<uhg::PowerModel>(m),mode,path,nofb,v);}}}
