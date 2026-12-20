#include "Tubes.h"
#include <iostream>
#include <cmath>
using namespace uhg;
int main(){
 double ep=0,es=0,er=0,rr=0,ds=0;int fail=0;long count=0;
 for(double a=0;a<=1000;a+=5.)for(double g=-80;g<=5;g+=2.5)for(double s=50;s<=650;s+=25.)for(double r:{100.,470.,1000.,2200.}){
  auto exact=[&](double v){double x=g+nominalEL34.da*a+nominalEL34.ds*v,w=nominalEL34.soft*v;double u=w>0.?w*(std::max(0.,x/w)+std::log1p(std::exp(-std::abs(x/w)))):std::max(0.,x);double k=nominalEL34.k*u*sqrt(u)*std::min(1.,a+v),alpha=EL34DivisionTable::exact(a+v>0?a/(a+v):0.);if(v<1.)alpha=1.-(1.-alpha)*v;return PowerTubeCurrents{k*alpha,k*(1.-alpha),0};};
  double lo=0,hi=s;for(int i=0;i<42;i++){double v=(lo+hi)*.5;if(v+r*exact(v).is>s)hi=v;else lo=v;}
  double v=(lo+hi)*.5, err=0;auto c=el34Loaded(a,g,s,r,err),ref=exact(v);ep=std::max(ep,std::abs(c.ip-ref.ip));es=std::max(es,std::abs(c.is-ref.is));rr=std::max(rr,err);er=std::max(er,std::abs(s-r*c.is-v));if(err>.00101)fail++; count++;
 }
 std::cout<<"samples "<<count<<" max_plate_A "<<ep<<" max_screen_A "<<es<<" max_screen_residual_V "<<rr<<" max_screen_voltage_error_V "<<er<<" fail "<<fail<<"\n";
 auto t=data(Tube::EL34);double p=plate(t,250,-12.2,250),s=screenCurrent(t,250,-12.2,250),gm=(plate(t,250,-12.199,250)-plate(t,250,-12.201,250))/.002,rp=.002/(plate(t,250.001,-12.2,250)-plate(t,249.999,-12.2,250));std::cout<<"anchor plate_A "<<p<<" screen_A "<<s<<" gm_S "<<gm<<" rp_ohm "<<rp<<"\n";
}
