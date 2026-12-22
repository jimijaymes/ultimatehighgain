#include "TridentDSP.h"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <numeric>
#include <memory>
int main(int argc,char**argv){
 using namespace uhg::trident;const int rate=argc>1?atoi(argv[1]):48000;
 const int n=rate/10,preFactor=argc>2&&atoi(argv[2])==2?2:1;
 std::cout<<"lane,rate,pre_factor,input,variant,ns_sample,realtime_pct,relative_rms_error,peak_error\n"<<std::setprecision(10);
 for(int lane=0;lane<3;++lane)for(double level:{.025,.15}){
  std::array<std::vector<double>,2> y{std::vector<double>(n),std::vector<double>(n)};
  auto measure=[&](int v){
   Settings s;auto a=std::make_unique<AmpLane>();a->prepare(rate,lane,s,preFactor);
   a->amp.pre.controls.feedbackPredictorTrial=a->amp.power.controls.feedbackPredictorTrial=v==1;
   auto x=[&](int i){return level*(.8*std::sin(6.283185307179586*110*i/rate)+.2*std::sin(6.283185307179586*191*i/rate));};
   for(int i=0;i<n;++i)a->tick(x(i));
   auto t=std::chrono::steady_clock::now();
   for(int i=0;i<n;++i)y[v][i]=a->tick(x(i+n));
   return std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/n;
  };
  std::array<std::array<double,3>,2> ns;
  for(int k=0;k<3;++k){ns[k%2][k]=measure(k%2);ns[1-k%2][k]=measure(1-k%2);}
  double err=0.,norm=0.,peak=0.;for(int i=0;i<n;++i){if(!std::isfinite(y[0][i])||!std::isfinite(y[1][i]))return 1;const double d=y[1][i]-y[0][i];err+=d*d;norm+=y[0][i]*y[0][i];peak=std::max(peak,std::abs(d));}
  for(int v=0;v<2;++v){std::sort(ns[v].begin(),ns[v].end());std::cout<<lane<<','<<rate<<','<<preFactor<<','<<level<<','<<v<<','<<ns[v][1]<<','<<ns[v][1]*rate/1e7<<','<<(v?std::sqrt(err/std::max(norm,1e-30)):0)<<','<<(v?peak:0)<<std::endl;}
 }
}
