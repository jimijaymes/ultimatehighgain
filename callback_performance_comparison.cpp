#include "MixedRate.h"
#include <iostream>
#include <memory>
#include <ctime>
#include <numeric>
#include <iomanip>
using namespace uhg;
template<class S> void setup(S& s,int n){
#ifdef NEW_PIPELINE
s.reserveBuffered(n);
#endif
s.startBuffered(n);
}
template<class E> void run(int cpu,int model,int p,int w,int n,int mode){
using S=processing::Split<E>;auto s=std::make_unique<S>();
s->pre.controls.preamp=s->power.controls.preamp=static_cast<PreampModel>(model);
s->prepare(48000,p,w,false);auto c=s->pre.controls;
if(mode)setup(*s,n);
std::vector<float>x(n);std::vector<double>times;int blocks=std::max(64,24000/n);times.reserve(blocks);
auto start=std::chrono::steady_clock::now();auto cpuStart=std::clock();double checksum=0;
for(int k=0;k<blocks;++k){
if(mode)std::this_thread::sleep_until(start+std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(double(k*n)/48000)));
for(int i=0;i<n;++i)x[i]=float(.018*sin(6.283185307179586*997*(k*n+i)/48000));
auto t=std::chrono::steady_clock::now();
if(mode)s->buffered(x.data(),n,0,p<=2?8:16,c);else for(float& y:x){double v[16]{};s->first(y,v);y=float(s->second(v));}
times.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t).count());
for(float y:x)checksum+=std::abs(y);
}
if(mode){auto until=std::chrono::steady_clock::now()+std::chrono::seconds(10);while(s->powerDone.load()!=s->submitted.load()&&std::chrono::steady_clock::now()<until)std::this_thread::sleep_for(std::chrono::microseconds(100));}
double cpuMs=1000.*(std::clock()-cpuStart)/CLOCKS_PER_SEC;
double wallMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
std::sort(times.begin(),times.end());double avg=std::accumulate(times.begin(),times.end(),0.)/times.size();
std::cout<<cpu<<','<<model<<','<<p<<','<<w<<','<<n<<','<<mode<<','<<blocks<<','<<cpuMs<<','<<wallMs<<','<<avg<<','<<times[size_t(.99*(times.size()-1))]<<','<<times.back()<<','<<s->underruns.load()<<','<<checksum<<std::endl;
}
int main(){std::cout<<"cpu,model,pre_os,power_os,block,buffered,blocks,cpu_ms,wall_ms,callback_mean_us,callback_p99_us,callback_max_us,underruns,checksum\n";for(int model=0;model<6;++model)for(auto ratio:{std::pair<int,int>{2,1},{8,2}})for(int n:{64,256,1024})for(int mode:{0,1})run<Engine>(0,model,ratio.first,ratio.second,n,mode);}
