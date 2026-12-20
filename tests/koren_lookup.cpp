#include "Amp.h"
#include <cstdio>
int main(){
 using namespace uhg;
 double worst=0,ds=0;
 for(int j=-400000;j<=400000;j++){
 double x=j*.0001,d=0;
 double a=korenSoftplus(x,d);
 worst=std::max(worst,std::abs(a-std::log1p(std::exp(x))));
 ds=std::max(ds,std::abs(d-1./(1.+std::exp(-x))));
 }
 printf("%.9g %.9g\n",worst,ds);
 if(worst>1e-10||ds>1e-6)return 1;
 {KorenScope a(true);{KorenScope b(false);if(quadraticKoren)return 2;}if(!quadraticKoren)return 3;}
 return quadraticKoren?4:0;
}
