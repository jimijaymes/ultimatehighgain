#include "Tubes.h"
#include <iostream>
int main(){
 int n=0,fail=0;double worst=0;
 for(auto t:{uhg::Tube::EL34,uhg::Tube::L6,uhg::Tube::KT77,uhg::Tube::EL84})
 for(double vp:{20.,100.,230.,450.})for(double vg:{-58.,-43.,-28.,-11.,-3.})for(double r:{470.,1000.}){
  double e;auto eval=[&](double g){return uhg::powerLoaded(t,vp,g,350.,r,e);};
  auto c=eval(vg);const double h=1e-5;
  double a=eval(vg+h).ip,b=eval(vg-h).ip;
  double delta=std::abs(c.ipG-(a-b)/(2*h));
  if(!std::isfinite(delta)||delta>1e-6)fail++;
  worst=std::max(worst,delta);n++;
 }
 std::cout<<n<<" checks, "<<fail<<" failed, largest absolute error "<<worst<<" A/V\n";return fail?1:0;
}
