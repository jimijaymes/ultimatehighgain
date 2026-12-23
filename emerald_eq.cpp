#include "EmeraldPreamp.h"
#include <iostream>
#include <cmath>
using namespace uhg;
int main(){
 std::cout<<"frequency,mid,fundamental_db\n";
 for(double f:{80.,160.,330.,660.,1000.,2000.,4000.,8000.})for(double m:{0.,.5,1.}){
  ToneStack eq;double si=0,co=0; const double dt=1./48000;
  const double p=audioPot(.5),lo=1./(1./(1e6*p)+1./1e6),load=1e6*(1-p)+lo;
  for(int i=0;i<48000;++i){double a=6.283185307179586*f*i*dt,y=eq.process(std::sin(a),dt,audioPot(.5),m,.5,68000.,150e-12,22e-9,22e-9,600.,0.,25000.,0.,3e-9,load)*lo/load;if(i>=24000){si+=y*std::sin(a);co+=y*std::cos(a);}}
  std::cout<<f<<','<<m<<','<<20*std::log10(2*std::hypot(si,co)/24000)<<'\n';
 }
}
