#include "TransformerTrial.h"
#include <complex>
#include <cmath>
#include <iostream>
#include <iomanip>
using namespace uhg;
constexpr double tau=6.2831853071795864769;
struct Meas{double l,z,phase,thd,flux;};
Meas measure(TransformerCoreSpec p,TransformerParasitics r,int sr,double freq,double vrms){
 double dt=1./sr,flux=-vrms*sqrt(2.)/(tau*freq),capV=0.,maxFlux=0.;
 std::complex<double> vi{},ii{},h[6]{};
 int n=int(10*sr/freq),warm=int(15*sr/freq);
 double gc=r.capacitance/dt;
 for(int k=0;k<warm+n;++k){
  double a=tau*freq*k/sr,vterm=vrms*sqrt(2.)*sin(a);
  auto m=transformerCompanion(p,flux,dt,0.);
  double H=m.history-gc*capV,G=m.conductance+gc+1./r.coreR;
  double v=(vterm-r.primaryR*H)/(1.+r.primaryR*G),i=H+G*v;
  flux=m.nextFlux(v);capV=v;
  if(k>=warm){auto w=std::polar(1.,-a);vi+=vterm*w;ii+=i*w;for(int j=2;j<6;++j)h[j]+=i*std::polar(1.,-j*a);maxFlux=std::max(maxFlux,std::abs(flux));}
 }
 auto z=vi/ii;double harm=0.;for(int j=2;j<6;++j)harm+=std::norm(h[j]);
 return {z.imag()/(tau*freq),std::abs(z),std::arg(z)*180/3.14159265358979323846,100*sqrt(harm)/std::abs(ii),maxFlux};
}
int main(){
 std::cout<<std::setprecision(10)<<"profile,sample_rate,hz,volts_rms,series_inductance_H,impedance_ohms,phase_deg,mag_current_thd_pct,flux_peak_Vs\n";
 for(int id:{2,5,6})for(int sr:{96000,384000}){
  TransformerCoreSpec p=id==2?TransformerCoreSpec{20.,.85,.3,42.,.04}:id==5?TransformerCoreSpec{9.73899610545215,.85,.30,42.,.015}:TransformerCoreSpec{15.91,1.1,.24,50.,.025};
  auto r=transformerParasitics(id);
  for(auto [f,v]:{std::pair<double,double>{1000.,1.},{60.,1.},{60.,5.},{60.,100.},{60.,250.}}){
   auto z=measure(p,r,sr,f,v);
   std::cout<<id<<','<<sr<<','<<f<<','<<v<<','<<z.l<<','<<z.z<<','<<z.phase<<','<<z.thd<<','<<z.flux<<'\n';
  }
 }
}
