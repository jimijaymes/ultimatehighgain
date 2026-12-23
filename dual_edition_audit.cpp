#define main full_power_original_main
#include "full_power_compare.cpp"
#undef main
#include "trial/PowerEdition.h"
#include <limits>
struct Result{double maxDiff=0.,rms=0.,peak=0.;bool finite=true;};
template<class P,class T,class C,class D> auto test(C pc,D tc,bool enabled,int smoothing){
 auto a=std::make_unique<P>();auto b=std::make_unique<T>();
 a->pre.controls=a->power.controls=pc;b->pre.controls=b->power.controls=tc;
 uhg::configurePowerEdition(b->power,enabled,smoothing);
 b->pre.controls=b->power.controls;
 a->prepare(rate,pf,wf,false);b->prepare(rate,pf,wf,false);
 Result z;
 for(int i=0;i<4096;++i){
  double input=.045*(sin(tau*82.*i/rate)+.35*sin(tau*997.*i/rate));
  double x[16]{},y[16]{};a->first(input,x);b->first(input,y);double u=a->second(x),v=b->second(y);
  z.finite&=std::isfinite(u)&&std::isfinite(v)&&std::isfinite(b->power.supply)&&b->power.supply>0.;
  z.maxDiff=std::max(z.maxDiff,std::abs(u-v));z.rms+=v*v;z.peak=std::max(z.peak,std::abs(v));
 }
 z.rms=sqrt(z.rms/4096);
 return z;
}
int main(){
 auto p=models<prod_uhg::Controls>();auto t=models<uhg::Controls>();bool pass=true;
 std::cout<<"model,mode,reference_maxdiff,power_maxdiff,power_rms,power_peak,finite\n"<<std::setprecision(12);
 for(size_t i=0;i<p.size();++i)for(int mode:{0,1,2,3}){
  auto pc=quality(p[i].second,mode==3?0:mode,true);auto tc=quality(t[i].second,mode==3?0:mode,true);pc.eco=tc.eco=mode==3;
  auto a=mode==1?test<PL,TL>(pc,tc,false,0):test<PS,TS>(pc,tc,false,0);
  auto b=mode==1?test<PL,TL>(pc,tc,true,p[i].first=="AC30CC 22uF"?1:p[i].first=="AC30CC 44uF"?2:0):test<PS,TS>(pc,tc,true,p[i].first=="AC30CC 22uF"?1:p[i].first=="AC30CC 44uF"?2:0);
  bool good=a.finite&&b.finite&&a.maxDiff<1e-10&&(mode!=3||b.maxDiff<1e-10);pass&=good;
  std::cout<<p[i].first<<','<<mode<<','<<a.maxDiff<<','<<b.maxDiff<<','<<b.rms<<','<<b.peak<<','<<good<<std::endl;
 }
 return pass?0:1;
}
