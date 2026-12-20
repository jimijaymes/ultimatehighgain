#include "Tubes.h"
#include <iostream>
#include <cmath>
using namespace uhg;
int main(){
 for(auto kind:{Tube::EL34,Tube::EL84,Tube::L6,Tube::KT88,Tube::KT77}){
 const auto& f=powerProfile(kind);
 double ep=0,es=0,er=0,rr=0,ds=0;int fail=0;long count=0;
 for(double a=0;a<=1000;a+=10.)for(double g=-80;g<=5;g+=5.)for(double s=50;s<=650;s+=50.)for(double r:{100.,470.,1000.,2200.}){
  auto exact=[&](double v){double t=std::min(1.,v*.02);double x=g+f.da*a+f.ds*v+f.contact*t*(2.-t),w=f.soft*v;double u=w>0.?w*(std::max(0.,x/w)+std::log1p(std::exp(-std::abs(x/w)))):std::max(0.,x);double k=f.k*u*sqrt(u)*std::min(1.,a+v),alpha=PowerDivisionTable::exact(a+v>0?a/(a+v):0.,f);if(v<1.)alpha=1.-(1.-alpha)*v;return PowerTubeCurrents{k*alpha,k*(1.-alpha),0};};
  double lo=0,hi=s;for(int i=0;i<42;i++){double v=(lo+hi)*.5;if(v+r*exact(v).is>s)hi=v;else lo=v;}
  double v=(lo+hi)*.5, err=0;auto c=powerLoaded(kind,a,g,s,r,err),ref=exact(v);ep=std::max(ep,std::abs(c.ip-ref.ip));es=std::max(es,std::abs(c.is-ref.is));rr=std::max(rr,err);er=std::max(er,std::abs(s-r*c.is-v));if(err>.00101)fail++; count++;
 }
 std::cout<<int(kind)<<" samples "<<count<<" max_plate_A "<<ep<<" max_screen_A "<<es<<" max_screen_residual_V "<<rr<<" max_screen_voltage_error_V "<<er<<" fail "<<fail<<"\n";
 }
}