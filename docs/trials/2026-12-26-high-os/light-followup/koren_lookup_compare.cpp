#include "Preamp.h"
#include <chrono>
#include <iostream>
#include <vector>
#include <random>
#include <iomanip>
#include <limits>
using namespace uhg;
template<bool current> void accuracy(double low,double high){
 double eOld=0,eNew=0,xOld=0,xNew=0,absOld=0,absNew=0;
 const int n=1000000;lightKorenPower=true;quadraticKoren=true;
 for(int i=0;i<=n;i++){
  double x=std::exp(std::log(low)+(std::log(high)-std::log(low))*i/n);
  double ref=std::pow(x,current?1.4:.4),old=korenPower<current>(x),next=standardPowerTrial.get<current>(x);
  double a=std::abs(old-ref)/ref,b=std::abs(next-ref)/ref;
  if(a>eOld){eOld=a;xOld=x;}if(b>eNew){eNew=b;xNew=x;}absOld=std::max(absOld,std::abs(old-ref));absNew=std::max(absNew,std::abs(next-ref));
 }
 std::cout<<(current?"current":"derivative")<<','<<low<<','<<high<<','<<eOld<<','<<eNew<<','<<xOld<<','<<xNew<<','<<absOld<<','<<absNew<<'\n';
}
volatile double sink;
template<class F>double timing(const std::vector<double>&x,F f){
 std::vector<double> times;for(int n=0;n<7;n++){double s=0;auto start=std::chrono::steady_clock::now();for(auto v:x)s+=f(v);
 auto end=std::chrono::steady_clock::now();sink=s;times.push_back(std::chrono::duration<double,std::nano>(end-start).count()/x.size());}
 std::sort(times.begin(),times.end());return times[3];
}
int main(){std::cout<<std::setprecision(12)<<"quantity,lo,hi,old_rel,new_rel,old_x,new_x,old_abs,new_abs\n";
 for(auto r: {std::pair<double,double>{1e-12,1e4},{1e-4,16.},{.001,8.}}){accuracy<true>(r.first,r.second);accuracy<false>(r.first,r.second);}
 std::mt19937 gen(1);std::uniform_real_distribution<double> d(0,1);for(auto r:{std::pair<double,double>{1e-12,1e4},{1e-4,16.},{.001,8.}}){std::vector<double>x(1000000);for(auto &v:x)v=std::exp(std::log(r.first)+(std::log(r.second)-std::log(r.first))*d(gen));
 double a=timing(x,[](double v){return std::pow(v,1.4);}), b=timing(x,[](double v){return korenPower<true>(v);}),c=timing(x,[](double v){return standardPowerTrial.get<true>(v);});
 std::cout<<"timing_ns,"<<r.first<<','<<r.second<<','<<a<<','<<b<<','<<c<<'\n';}
}
