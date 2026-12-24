from pathlib import Path
import shutil
d=Path('threadpair');d.mkdir(exist_ok=True)
for f in Path('grad').glob('*.h'):shutil.copy(f,d/f.name)
p=d/'Amp.h';s=p.read_text().replace('#pragma once','#pragma once\n#include <thread>\n#include <atomic>\n#include <immintrin.h>')
i=s.index('template<bool LightSolver> struct EngineImpl')
s=s[:i]+'''struct ValveJob {
 std::atomic<int> state{0};Tube kind;double vp,vg,screen,r,seed,err;PowerTubeCurrents c;
 std::thread worker;
 ValveJob():worker([this]{
  for(;;){int n=state.load(std::memory_order_acquire);if(n<0)return;
   if(!n){_mm_pause();continue;}
   c=powerLoaded(kind,vp,vg,screen,r,err,&seed);state.store(0,std::memory_order_release);}
 }){}
 ~ValveJob(){state.store(-1);worker.join();}
};
inline thread_local ValveJob* valveJob=nullptr;
'''+s[i:]
s=s.replace('auto residual=[&](double v){auto a=branch(localPlate-v*.5,g1,false),b=branch(localPlate+v*.5,g2,true);','''auto residual=[&](double v){Branch a{},b{};
 if(valveJob&&t.coupledPowerLaw&&!fastPair&&!(controls.powerTrial&131072)){
  auto& job=*valveJob;job.kind=t.kind;job.vp=localPlate+v*.5-cath2;job.vg=g2;job.screen=std::max(0.,localScreen-cath2);job.r=q.screenR;job.seed=powerSeed2;
  job.state.store(1,std::memory_order_release);
  a=branch(localPlate-v*.5,g1,false);
  while(job.state.load(std::memory_order_acquire))_mm_pause();
  powerSeed2=job.seed;b={job.c.ip,job.c.is,job.c.dp,job.c.ipG};
 }else{a=branch(localPlate-v*.5,g1,false);b=branch(localPlate+v*.5,g2,true);}''')
p.write_text(s)
s=Path('harness/inter.cpp').read_text().replace('int main(){int m,p,q,r;while(std::cin>>m>>p>>q>>r){if(q==0)run<LightEngine>(m,p,q,r);else run<Engine>(m,p,q,r);}}','''int main(){
 for(int k=0;k<12;k++)for(int m:{0,1,3})for(int i=0;i<2;i++){
  int j=(i+k)%2;std::unique_ptr<ValveJob> job;if(j)job=std::make_unique<ValveJob>();valveJob=job.get();
  std::cout<<j<<',';run<LightEngine>(m,true,0,k);valveJob=nullptr;
 }
}''').replace('CLOCK_THREAD_CPUTIME_ID','CLOCK_MONOTONIC')
Path('harness/pairfull.cpp').write_text(s)
