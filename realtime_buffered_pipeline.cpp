#include "MixedRate.h"
#include <memory>
#include <iostream>
#include <chrono>
#include <thread>
int main(){
using S=uhg::processing::Split<uhg::Engine>;
for(int n:{64,128,256,512,1024}){
auto a=std::make_unique<S>(),b=std::make_unique<S>();
a->prepare(48000,2,1,false);b->prepare(48000,2,1,false);
b->reserveBuffered(1024);b->startBuffered(1024);
std::vector<float> x(n),ref(64*n);
auto drain=[&](){auto until=std::chrono::steady_clock::now()+std::chrono::seconds(10);while(!b->drained()){if(std::chrono::steady_clock::now()>until)return false;std::this_thread::sleep_for(std::chrono::microseconds(100));}return true;};
double err=0,worst=0;int delay=8;
for(int k=0;k<64;++k){
for(int i=0;i<n;++i){x[i]=float(.018*sin(6.283185307179586*1000*(k*n+i)/48000));double v[16]{};a->first(x[i],v);ref[k*n+i]=float(a->second(v));}
auto t=std::chrono::steady_clock::now();if(!b->buffered(x.data(),n,0,delay,a->pre.controls))return 1;
worst=std::max(worst,std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t).count());
for(int i=0;i<n;++i){if(!std::isfinite(x[i]))return 2;err=std::max(err,std::abs(double(x[i])-(k<delay?0:ref[(k-delay)*n+i])));}
if(!drain())return 3;
}
if(err>1e-7)return 4;
for(int k=0;k<128;++k){std::fill(x.begin(),x.end(),0.f);b->buffered(x.data(),n,0,delay,a->pre.controls);}
if(!drain())return 5;
b->beginEpoch();b->prepare(48000,4,2,false);
for(int k=0;k<24;++k){std::fill(x.begin(),x.end(),.01f);if(!b->buffered(x.data(),n,0,16,a->pre.controls)||!drain())return 6;for(float y:x)if(!std::isfinite(y))return 7;}
b->beginEpoch();b->prepare(48000,2,1,false);a->prepare(48000,2,1,false);
auto before=b->underruns.load();auto start=std::chrono::steady_clock::now();double timedErr=0,timedWorst=0;int blocks=256;ref.resize(blocks*n);
// Compute reference before timed submissions, so reference DSP cannot distort pacing.
for(int k=0;k<blocks;++k)for(int i=0;i<n;++i){float in=float(.018*sin(6.283185307179586*1000*(k*n+i)/48000));double v[16]{};a->first(in,v);ref[k*n+i]=float(a->second(v));}
start=std::chrono::steady_clock::now();
for(int k=0;k<blocks;++k){
std::this_thread::sleep_until(start+std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(double(k*n)/48000)));
for(int i=0;i<n;++i)x[i]=float(.018*sin(6.283185307179586*1000*(k*n+i)/48000));
auto t=std::chrono::steady_clock::now();if(!b->buffered(x.data(),n,0,8,a->pre.controls))return 8;
timedWorst=std::max(timedWorst,std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t).count());
for(int i=0;i<n;++i)timedErr=std::max(timedErr,std::abs(double(x[i])-(k<8?0:ref[(k-8)*n+i])));
}
if(!drain())return 9;
auto misses=b->underruns.load()-before;
std::cout<<"timed,"<<n<<','<<timedErr<<','<<timedWorst<<','<<misses<<std::endl;
if(misses||timedErr>1e-7)return 10;
 // Force overload, then resume ordinary cadence without resetting the epoch or DSP.
 for(int k=0;k<128;++k){std::fill(x.begin(),x.end(),.018f);b->buffered(x.data(),n,0,8,a->pre.controls);}
 start=std::chrono::steady_clock::now();int consecutive=0;bool recovered=false;
 for(int k=0;k<128;++k){
 std::this_thread::sleep_until(start+std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(double(k*n)/48000)));
 for(int i=0;i<n;++i)x[i]=float(.018*sin(6.283185307179586*1000*(k*n+i)/48000));
 auto u=b->underruns.load();if(!b->buffered(x.data(),n,0,8,a->pre.controls))return 11;
 bool audible=false;for(float y:x){if(!std::isfinite(y))return 12;if(std::abs(y)>1e-8)audible=true;}
 consecutive=(audible&&u==b->underruns.load())?consecutive+1:0;
 if(consecutive>=32)recovered=true;
 }
 std::cout<<"recovery,"<<n<<','<<recovered<<','<<consecutive<<std::endl;
 if(!recovered||consecutive<32||!drain())return 13;

std::cout<<n<<','<<err<<','<<worst<<','<<b->underruns.load()<<'\n';
}}
