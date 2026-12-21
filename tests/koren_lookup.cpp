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
 if(quadraticKoren||lightKorenPower)return 4;
 {
   KorenScope light(true,true);
   if(!lightKorenPower)return 5;
   for(double x:{0.,.000099,.0001,.25,.77,15.99999,16.,32.}){
     if(!(std::abs(korenPower<true>(x)-std::pow(x,1.4))<1e-7))return 6;
     if(!(std::abs(korenPower<false>(x)-std::pow(x,.4))<2e-6))return 7;
   }
   {KorenScope standard(true);if(lightKorenPower)return 8;}
   {KorenScope maxMode(false);if(lightKorenPower||quadraticKoren)return 9;}
   if(!lightKorenPower)return 10;
 }
 if(lightKorenPower||quadraticKoren)return 11;
 LightEngine l;
 Engine s;
 if(l.powerTolerance()!=1e-4||s.powerTolerance()!=1e-5)return 12;
 l.controls.maxAccuracy=true;
 if(l.powerTolerance()!=1e-5)return 13;
 l.controls.maxAccuracy=false;
 l.controls.eco=true;
 if(l.powerTolerance()!=1e-5)return 14;
 return 0;
}
