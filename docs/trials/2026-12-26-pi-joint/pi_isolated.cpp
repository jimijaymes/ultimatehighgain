#include "Amp.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <vector>
using namespace uhg;
static double ns(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1e9+t.tv_nsec;}
struct Row {double t=0.,maxF=0.,maxI=0.;unsigned long long attempts=0,success=0,iterations=0;std::vector<double> y;};
Row go(int topology,int rate,int level,int kind,bool joint){
 PhaseInverterSpec ps=topology==0?PhaseInverterSpec{82000,100000,10470,470,22e-9,220000,5600}:topology==1?PhaseInverterSpec{100000,100000,48200,1200,150e-9,220000,1500}:PhaseInverterSpec{82000,120000,10470,470,47e-9,220000,1500};
 PhaseInverter pi;double o1,o2,rail=340;
 constexpr int N=8192,W=8192;const double dt=1./rate;Row row;row.y.reserve(2*N);
 unsigned rng=22497;double noise=0.;double gain=level==0?1.:level==1?12.:90.;
 std::vector<double> input(W+N),fb(W+N),supply(W+N);
 for(int i=0;i<W+N;i++){rng=1664525u*rng+1013904223u;noise+=.11*((double(rng)/4294967296.-.5)*2.-noise);const double t=i*dt;
  input[i]=gain*(kind==0?std::sin(6.283185307*997*t):kind==1?.7*std::sin(6.283185307*997*t)+.3*std::sin(6.283185307*3101*t):noise);
  fb[i]=.18*gain*std::sin(6.283185307*997*t+.2);supply[i]=rail-15.*std::sin(6.283185307*80*t);
 }
 // Model successive feedback replays by restoring the same old PI state,
 // and accepting the third trial (fixed test feedback perturbation).
 auto render=[&](int i,bool record){
  PhaseInverter old=pi;double second=(topology==1?.1*input[i]:0.);
  for(int replay=0;replay<3;++replay){
   pi=old;const double f=fb[i]+(2-replay)*.01*gain;
   pi.process(input[i],f,supply[i],dt,o1,o2,ps,false,second,joint);
   if(record&&old.initialized){
    const double g1=input[i]+old.gridReference,g2=f-pi.feedbackCap+second+old.gridReference;
    const auto a=PhaseInverter::jointTerms(g1,pi.tailEstimate,supply[i],ps.plate1,pi.lastI1);
    const auto b=PhaseInverter::jointTerms(g2,pi.tailEstimate,supply[i],ps.plate2,pi.lastI2);
    row.maxI=std::max(row.maxI,std::max(std::abs(a.f),std::abs(b.f)));
    row.maxF=std::max(row.maxF,std::abs(f+ps.tail*(pi.lastI1+pi.lastI2)-pi.tailEstimate));
   }
  }
  if(record){row.y.push_back(o1);row.y.push_back(o2);}
 };
 for(int i=0;i<W;i++)render(i,false);
 PhaseInverter::jointAttempts=PhaseInverter::jointSuccess=PhaseInverter::jointIterations=0;
 auto t=ns();for(int i=W;i<W+N;i++)render(i,true);row.t=(ns()-t)/(3*N);
 row.attempts=PhaseInverter::jointAttempts;row.success=PhaseInverter::jointSuccess;row.iterations=PhaseInverter::jointIterations;
 return row;
}
int main(){
 std::cout<<std::setprecision(10)<<"topology,rate,level,stim,base_ns,new_ns,null_db,base_max_i_residual,new_max_i_residual,base_max_tail_residual,new_max_tail_residual,attempts,success,iterations\n";
 for(int top=0;top<3;top++)for(int rate:{48000,192000,384000})for(int level=0;level<3;level++)for(int kind=0;kind<3;kind++){
  auto a=go(top,rate,level,kind,false),b=go(top,rate,level,kind,true);double d=0.,r=0.;
  for(size_t i=0;i<a.y.size();++i){if(!std::isfinite(a.y[i])||!std::isfinite(b.y[i]))return 2;d+=(a.y[i]-b.y[i])*(a.y[i]-b.y[i]);r+=a.y[i]*a.y[i];}
  std::cout<<top<<','<<rate<<','<<level<<','<<kind<<','<<a.t<<','<<b.t<<','<<20*std::log10(std::max(1e-30,std::sqrt(d/std::max(1e-30,r))))<<','<<a.maxI<<','<<b.maxI<<','<<a.maxF<<','<<b.maxF<<','<<b.attempts<<','<<b.success<<','<<b.iterations<<'\n';
 }
}
