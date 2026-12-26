#include "Preamp.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace uhg;
static void check(bool ok,const char*msg){if(!ok)throw std::runtime_error(msg);}
int main(){
 double worst=0.;int n=0;
 for(int j=0;j<=100000;++j){
  const double x=std::exp(std::log(1e-12)+(std::log(1e4)-std::log(1e-12))*j/100000.);
  const double analytic=std::pow(x,1.4),slope=std::pow(x,.4);
  double standard,light;
  {KorenScope q(true,false);standard=korenPower<true>(x);worst=std::max(worst,std::abs(korenPower<false>(x)/slope-1.));}
  {KorenScope q(true,true,true);light=korenPower<true>(x);check(standard==light,"Standard and Light shared table");}
  worst=std::max(worst,std::abs(standard/analytic-1.));
  {KorenScope q(false,false);check(korenPower<true>(x)==analytic&&korenPower<false>(x)==slope,"analytic path");}
  {KorenScope q(true,true);if(x>=1e-4&&x<16.){
    double t=std::sqrt(x)*512.;int i=std::min(2047,int(t+.5));double f=t-i;auto& a=powers.a;
    double v=a[i]+.5*f*((a[i+1]-a[i-1])+f*(a[i+1]+a[i-1]-2*a[i]));
    check(korenPower<true>(x)==x*v&&korenPower<false>(x)==v,"Economy lookup unchanged");
   }else check(korenPower<true>(x)==analytic&&korenPower<false>(x)==slope,"Economy analytic tail unchanged");}
  ++n;
 }
 check(worst<1e-10,"precision lookup error");
 {KorenScope q(true,false);check(korenPower<true>(0.)==0.&&korenPower<false>(0.)==0.,"zero");}
 check(!quadraticKoren&&!lightKorenPower&&!precisionLightKorenPower,"scope restoration");
 std::cout<<n<<" lookup points; worst relative error "<<worst<<"; mode paths passed\n";
}
