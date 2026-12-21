#define UHG_ISOLATION
#include <Amp.h>
#include <cstdio>
#include <ctime>
#include <vector>
using namespace uhg;
double now(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1e9+t.tv_nsec;}
template<class E>void run(int p,int id,int mode,double*x){
 E e;auto& c=e.controls;c.eco=mode==0;c.light=mode==1;c.maxAccuracy=mode==3;c.linkPower=false;c.power=PowerModel(p);c.powerOnly=true;e.prepare(48000);
 std::vector<double> cost;double y[24576];
 for(int j=0;j<24576;j+=128){
 double start=now();
 for(int h=j;h<j+128;h++)y[h]=e.step(x[h],true);
 if(j>=4096)cost.push_back((now()-start)/128);
 }
 fwrite(y,sizeof y,1,stdout);std::sort(cost.begin(),cost.end());
 fprintf(stderr,"%d,%d,%.2f,%.2f,%llu,%llu,%.2f\n",id,p,cost[80],cost[152],e.auditFeedbackCalls,e.auditFeedbackExhausted,e.supply);
}
int main(int argc,char**argv){int mode=atoi(argv[1]);double x[24576];int id=0;
while(fread(x,sizeof x,1,stdin)){
for(int p:{0,1,2,3,7,8})if(mode==1)run<LightEngine>(p,id,mode,x);else run<Engine>(p,id,mode,x);id++;}}
