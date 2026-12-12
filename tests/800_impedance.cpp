#define UHG_ISOLATION
#include "Amp.h"
#include <cmath>
#include <complex>
#include <iostream>
#include <array>
#include <cstdlib>
using namespace uhg;
constexpr double tau=6.283185307179586;
int main(int argc,char**argv){int mode=atoi(argv[1]);bool smoke=argc>2;
for(double scale:{.25,.5,1.,1.5,2.})for(double gain:{.5,.8})for(double input:{.005,.15})for(double f:{100.,200.,400.,600.,800.,1000.,2000.,4000.}){
if(mode==0&&scale!=1.)continue;if(smoke&&(scale!=1.||gain!=.8||input!=.15||f!=400.))continue;
Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;c.joseExtraStage=false;c.joseEra=JoseEra::Open;c.joseStageMode=0;c.stockHT=1;c.impedanceStage=mode==3?0:mode;c.impedanceScale=scale;c.barkSource=mode==3?scale:1.;c.gain=gain;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.volume=1.;c.brightMode=8;e.oversampling=2;e.prepare(48000);
std::array<std::complex<double>,14> z{};std::array<double,14> sq{},mean{};constexpr int S=24000,N=4800;
for(int i=0;i<S+N;++i){double y=e.process(input/5.493063*sin(tau*f*i/48000));if(!std::isfinite(y))return 2;if(i>=S){std::array<double,14> v{};for(int j=0;j<3;++j){auto& s=e.preamp.stages[j];v[j*4]=s.auditIn;v[j*4+1]=s.auditGrid;v[j*4+2]=s.auditInputCurrent;v[j*4+3]=s.auditPlate;}v[12]=e.auditPreampVolts;v[13]=y;auto phase=std::polar(1.,-tau*f*i/48000);for(int j=0;j<14;++j){z[j]+=v[j]*phase;sq[j]+=v[j]*v[j];mean[j]+=v[j];}}}
std::cout<<mode<<','<<scale<<','<<gain<<','<<input<<','<<f;for(int j=0;j<3;++j){auto in=z[j*4],cur=z[j*4+2];auto imp=std::abs(cur)>1e-15?in/cur:std::complex<double>{0,0};std::cout<<','<<e.preamp.stages[j].auditSource<<','<<imp.real()<<','<<imp.imag()<<','<<2*std::abs(z[j*4+1])/N<<','<<2*std::abs(z[j*4+3])/N;}for(int j:{12,13})std::cout<<','<<sqrt(std::max(0.,sq[j]/N-mean[j]*mean[j]/N/N));std::cout<<std::endl;
}}
