#ifdef TRIDENT
#include "UniformRack.h"
using namespace uhg::trident;
#else
#include "MixedRate.h"
#include "PowerEdition.h"
#endif
#include <iostream>
#include <memory>
#include <ctime>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <chrono>
#include <cmath>
#include <cstring>
#include <algorithm>
using namespace uhg;using namespace uhg::processing;
double now(){return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count();}
double cpu(){timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec*1e6+t.tv_nsec*.001;}
constexpr int N=256;
struct Trial{
 float in[2][N]{},out[3][N]{};
#ifdef TRIDENT
 SharedInput input;std::array<UniformAmp,3> amp;LaneWorkers pool;
 void init(bool parallel,int n){input.prepare(n,2,RateFilter::ShortFIR);for(int i=0;i<3;i++){Settings s;s.gain=i==1?.45:.8;amp[i].prepare(48000,i,s,2,RateFilter::ShortFIR);}if(parallel)pool.start();}
 void run(int n,bool parallel){input.process(in[0],in[1],n,true);pool.run({&amp[0],&amp[1],&amp[2]},{input.l.data(),input.r.data(),input.m.data()},{out[0],out[1],out[2]},n,parallel);}
#else
 Split<LightEngine> amp[2];std::condition_variable wake;std::mutex mutex;std::atomic<int> job{0};std::thread worker;
 void init(bool parallel,int n){for(auto& e:amp){Controls c;c.preamp=PreampModel::Emerald;c.diamondFeedbackR=80000;c.master=.45;c.gain=.65;c.light=true;c.reactiveLoad=ReactiveLoad::I;e.pre.controls=e.power.controls=c;configurePowerEdition(e.pre,true);configurePowerEdition(e.power,true);e.prepare(48000,2,2,false,33);}if(parallel)worker=std::thread([this]{for(;;){int count=job.load(std::memory_order_acquire);if(count<0)return;if(count){render(1,count);job.store(0,std::memory_order_release);}else {std::unique_lock<std::mutex> lock(mutex);wake.wait_for(lock,std::chrono::microseconds(250),[this]{return job.load()!=0;});}}});}
 ~Trial(){if(worker.joinable()){job.store(-1);wake.notify_one();worker.join();}}
 void render(int ch,int n){aaTrial=1;for(int j=0;j<n;j++){double v[16]{};amp[ch].first(in[ch][j],v);out[ch][j]=amp[ch].second(v);}}
 void run(int n,bool parallel){if(parallel){job.store(n,std::memory_order_release);wake.notify_one();}render(0,n);if(!parallel)render(1,n);else while(job.load(std::memory_order_acquire))std::this_thread::yield();}
#endif
};
int main(){
 for(int n:{64,128,256}){
  auto a=std::make_unique<Trial>(),b=std::make_unique<Trial>();a->init(false,n);b->init(true,n);
  for(int k=-8;k<80;k++){
   for(int ch=0;ch<2;ch++)for(int j=0;j<n;j++)a->in[ch][j]=b->in[ch][j]=.06*std::sin((j+(k+8)*n)*(ch?.13:.071));
   double wall[2],time[2];
   for(int t=0;t<2;t++){int p=(k+t)&1;auto& x=p?b:a;double c=cpu(),s=now();x->run(n,p);wall[p]=now()-s;time[p]=cpu()-c;}
   if(std::memcmp(a->out,b->out,sizeof(a->out)))return 2;
   if(k>=0)std::cout<<n<<','<<k<<','<<wall[0]<<','<<wall[1]<<','<<time[0]<<','<<time[1]<<'\n';
  }
 }
}
