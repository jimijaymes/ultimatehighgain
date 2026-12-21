#define UHG_ISOLATION
#include "Amp.h"
#include <cstdio>
#include <ctime>
#include <vector>
using namespace uhg;
double now(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1e9+t.tv_nsec;}
int main(){
 constexpr int n=24576;
 double x[n],y[4][n];
 FILE *in=fopen("in.bin","rb"),*out=fopen("out.bin","wb");
 int id=0;
 while(fread(x,sizeof(double),n,in)==n){
 for(int p:{0,1,2,3,7,8}){
 Engine e[4];
 for(int i=0;i<4;i++){
 auto& a=e[i];a.controls.eco=i!=3;a.econTrial=i;a.controls.linkPower=false;a.controls.power=PowerModel(p);a.controls.powerOnly=true;a.prepare(48000);
 if(int(a.selectedPower())!=p)return 2;
 }
 std::vector<double> cost[4];
 for(int j=0;j<n;j+=128)for(int k=0;k<4;k++){
 int i=(j/128+k)%4;double start=now();
 for(int h=j;h<j+128;h++)y[i][h]=e[i].step(x[h],true);
 double elapsed=now()-start;if(j>=4096)cost[i].push_back(elapsed/128);
 }
 fwrite(y,sizeof y,1,out);
 for(int i=0;i<4;i++){
 auto& v=cost[i];std::sort(v.begin(),v.end());
 printf("%d,%d,%d,%.2f,%.2f,%llu,%llu,%.2f,%.8g\n",id,p,i,v[v.size()/2],v[v.size()*95/100],e[i].auditFeedbackCalls,e[i].auditFeedbackExhausted,e[i].supply,e[i].maxMiss);
 }
 }id++;
 }
}
