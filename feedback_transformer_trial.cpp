#define UHG_ISOLATION
#include "Amp.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <vector>
#include <numeric>
#include <array>
struct Result{double ns,peak,rms,fbPeak,maxResidual;unsigned long long calls,exhausted;std::vector<double> y;};
template<class E> Result run(int model,int rate,double level,bool predictor,bool transformer,bool nfb,bool ripple=false,bool full=false){
 E e;auto& c=e.controls;c.linkPower=false;c.power=static_cast<uhg::PowerModel>(model);c.powerOnly=!full;c.benchDirect=!full;c.disableFeedback=!nfb;c.feedbackPredictorTrial=predictor;c.transformerTrial=transformer;c.rectifiedSupplyTrial=ripple;c.reactiveLoad=uhg::ReactiveLoad::I;c.marshallModern=model==0;c.light=E::lightSolver;
 e.prepare(rate);
 auto input=[&](int i){return level*(.68*std::sin(6.283185307179586*82*i/rate)+.32*std::sin(6.283185307179586*147*i/rate));};
 for(int i=0;i<rate/10;++i)e.process(input(i));
 const int n=rate/5;
 Result r{};r.y.resize(n);
 auto calls=e.auditFeedbackCalls,exhausted=e.auditFeedbackExhausted;double sum=0;
 auto t=std::chrono::steady_clock::now();
 for(int i=0;i<n;++i){const double y=e.process(input(i+rate/10));r.y[i]=y;if(!std::isfinite(y)||!std::isfinite(e.magI)||!std::isfinite(e.flux))throw 1;r.peak=std::max(r.peak,std::abs(y));r.fbPeak=std::max(r.fbPeak,std::abs(e.fb));sum+=y*y;r.maxResidual=std::max(r.maxResidual,e.testPrimaryResidual);}
 r.ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/n;r.rms=std::sqrt(sum/n);r.calls=e.auditFeedbackCalls-calls;r.exhausted=e.auditFeedbackExhausted-exhausted;
 return r;
}
int main(int argc,char**argv){
 int rate=argc>1?atoi(argv[1]):48000;
 std::cout<<std::setprecision(9)<<"mode,model,rate,input,variant,ns_sample,realtime_pct,feedback_trials_per_sample,exhausted,peak,rms,speaker_peak_V,max_primary_residual_V,relative_rms_error\n";
 for(int mode:{0,1})for(int m=0;m<11;++m)for(double input:{.10,2.0}){
  auto go=[&](bool pred,bool iron,bool nfb,bool ripple=false){return mode?run<uhg::LightEngine>(m,rate,input,pred,iron,nfb,ripple):run<uhg::Engine>(m,rate,input,pred,iron,nfb,ripple);};
  auto b=go(false,false,true);
  for(int v=0;v<5;++v){
   auto r=v==0?b:go(v==1,v==2,v!=3,v==4);
   double error=0.,norm=0.;for(size_t i=0;i<r.y.size();++i){error+=std::pow(r.y[i]-b.y[i],2);norm+=b.y[i]*b.y[i];}
   std::cout<<mode<<','<<m<<','<<rate<<','<<input<<','<<v<<','<<r.ns<<','<<r.ns*rate/1e7<<','<<double(r.calls)/r.y.size()<<','<<r.exhausted<<','<<r.peak<<','<<r.rms<<','<<r.fbPeak<<','<<r.maxResidual<<','<<std::sqrt(error/std::max(norm,1e-30))<<std::endl;
  }
 }
}
