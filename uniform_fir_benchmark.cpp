#include "MixedRate.h"
#include <iostream>
#include <fstream>
#include <ctime>
#include <chrono>
using namespace uhg;using namespace uhg::processing;
double now(){
#ifdef CLOCK_THREAD_CPUTIME_ID
 timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1e9+t.tv_nsec;
#else
 return std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now().time_since_epoch()).count();
#endif
}
int main(int argc,char** argv){if(argc!=2)return 1;constexpr int N=262144;std::vector<double>x(N),y(N);for(int j=0;j<N;j++)x[j]=std::sin(j*.17)+.23*std::cos(j*.37);stageOptTrial=7;realtimeOptTrial=15;std::ofstream out(argv[1],std::ios::binary);
 for(int mode:{0,33,49}){double t[7];for(int k=0;k<7;k++){Resampler up,down;up.shortTaps=down.shortTaps=mode;up.shortFir.configure(mode==49);down.shortFir.configure(mode==49);double st=now();for(int j=0;j<N;j++){double a[2];int i=0;up.up(x[j],[&](double v){a[i++]=v;});down.down(a[0],a[1],[&](double v){y[j]=v;});}t[k]=(now()-st)/N;}std::sort(t,t+7);out.write((char*)y.data(),N*8);std::cout<<mode<<','<<t[3]<<'\n';}
}
