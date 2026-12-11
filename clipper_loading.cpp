#include "Preamp.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <iomanip>
using namespace uhg;
struct M{double rms[5]{},fund[5]{},thd[5]{},avg=0,peak=0;};
M measure(int cold,double hz,double drive,double master){Preamp p;M m;double sq[5]{},dc[5]{},si[5]{},co[5]{};for(int n=0;n<14400;n++){double ph=6.283185307179586*hz*n/48000.;p.process(drive*sin(ph),350.,1./48000.,PreampModel::Jose,.6,.5,.5,.5,JoseEra::Open,false,.6,JoseArchitecture::HBE,ColdBias::Native,CathodeBypass::Native,RectoVoice::EarlyRed,EVHVoice::Blue,false,1.,false,5,.5,true,false,false,false,cold,false,0,audioPot(master),false,255,.6,0);if(n>=9600){for(int j=0;j<5;j++){double y=p.auditNodes[j];sq[j]+=y*y;dc[j]+=y;si[j]+=y*sin(ph);co[j]+=y*cos(ph);}m.avg+=p.hbeFollowerCurrent/4800.;m.peak=std::max(m.peak,p.hbeFollowerCurrent);}}for(int j=0;j<5;j++){m.rms[j]=sqrt(std::max(0.,sq[j]/4800.-pow(dc[j]/4800.,2)));m.fund[j]=sqrt(2*(si[j]*si[j]+co[j]*co[j]))/4800.;m.thd[j]=sqrt(std::max(0.,m.rms[j]*m.rms[j]-m.fund[j]*m.fund[j]))/std::max(1e-12,m.fund[j]);}return m;}
int main(){std::cout<<std::setprecision(12)<<"cold,drive,hz,ref,master,node,rms,fund,thd,avgCurrent,peakCurrent,matchDb\n";for(int cold:{0,1})for(double drive:{.0035,.035})for(double hz:{400.,1000.,2000.})for(double ref:{.3,.4,.5}){double master=ref,target=0;
#if UHG_POST
std::ifstream in("targets.txt");int idx=cold*18+(drive>.01?9:0)+(hz==400?0:hz==1000?3:6)+(ref<.35?0:ref<.45?1:2);for(int k=0;k<=idx;k++)in>>target;if(!in)return 2;double lo=0,hi=1;for(int k=0;k<16;k++){double mid=(lo+hi)/2;if(measure(cold,hz,drive,mid).rms[4]<target)lo=mid;else hi=mid;}master=(lo+hi)/2;
#else
target=measure(cold,hz,drive,ref).rms[4];std::ofstream out("targets.txt",std::ios::app);out<<std::setprecision(12)<<target<<"\n";
#endif
auto m=measure(cold,hz,drive,master);for(int j=0;j<5;j++)std::cout<<cold<<","<<drive<<","<<hz<<","<<ref<<","<<master<<","<<j<<","<<m.rms[j]<<","<<m.fund[j]<<","<<m.thd[j]<<","<<m.avg<<","<<m.peak<<","<<20*log10(m.rms[4]/target)<<"\n";}}
