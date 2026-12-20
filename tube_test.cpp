#include "Tubes.h"
#include <iostream>
using namespace uhg;
int main(){
 // Regression values in A and A/V at the nominal test voltages. Multi-point
 // curve fits need not interpolate TubeData's single historical anchor.
 struct Expected {Tube kind; double ip,is,gm;};
 const Expected cases[]={
  {Tube::EL34,.095549530730,.014799866976,.011244109244},
  {Tube::EL84,.047437913503,.005477923648,.011372404859},
  {Tube::L6,  .072939614551,.004804562336,.006427956790},
  {Tube::KT77,.062815825545,.005726240675,.008432138191},
  {Tube::KT88,.140,.003,.0115}
 };
 for(auto ref:cases){
  auto t=data(ref.kind);
  if(t.kind!=ref.kind||t.coupledPowerLaw!=(ref.kind!=Tube::KT88))return 3;
  auto current=[&](double g){return plate(t,t.va,g,t.vs);};
  double ip=current(t.vg),is=screenCurrent(t,t.va,t.vg,t.vs);
  double gm=(current(t.vg+.001)-current(t.vg-.001))/.002;
  std::cout<<int(ref.kind)<<' '<<ip<<' '<<is<<' '<<gm<<'\n';
  if(!(std::abs(ip-ref.ip)<1e-8&&std::abs(is-ref.is)<1e-8&&std::abs(gm-ref.gm)<1e-6))return 1;
  if(!t.coupledPowerLaw)continue;
  for(double vp:{0.,25.,100.,400.,800.})for(double vg:{-60.,-15.,0.,5.}){
   double err=0.;auto c=powerLoaded(ref.kind,vp,vg,450.,1000.,err);
   if(!(err<1e-6&&c.ip>=0.&&c.is>=0.&&c.is<=.45&&std::isfinite(c.ip)))return 4;
   double vs=450.-1000.*c.is;
   if(!(std::abs(c.ip-plate(t,vp,vg,vs))<1e-7&&std::abs(c.is-screenCurrent(t,vp,vg,vs))<1e-7))return 5;
  }
 }
 if(!(std::abs(triodeCurrent(250,-2)-.0012)<1e-9))return 2;
}
