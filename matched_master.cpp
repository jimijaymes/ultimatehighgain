#include "Preamp.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cmath>
using namespace uhg;
struct M{double rms,fund,thd,cur,h[8];};
M measure(int era,bool cold,double hz,double drive,double master,double b,double mi,double t){
Preamp p;double sq=0,sum=0,cur=0,s[8]{},co[8]{};
for(int n=0;n<14400;n++){double ph=6.283185307179586*hz*n/48000.;double y=p.process(drive*sin(ph),350.,1./48000.,PreampModel::Jose,.6,b,mi,t,static_cast<JoseEra>(era),false,.6,JoseArchitecture::HBE,ColdBias::Native,CathodeBypass::Native,RectoVoice::EarlyRed,EVHVoice::Blue,false,1.,false,5,.5,true,false,false,false,cold,false,0,audioPot(master),false,255,.6,0);if(n>=9600){sq+=y*y;sum+=y;cur+=p.hbeFollowerCurrent;for(int k=0;k<8;k++){s[k]+=y*sin((k+1)*ph);co[k]+=y*cos((k+1)*ph);}}}
M m{};m.rms=sqrt(std::max(0.,sq/4800.-pow(sum/4800.,2)));for(int k=0;k<8;k++)m.h[k]=sqrt(2*(s[k]*s[k]+co[k]*co[k]))/4800.;m.fund=m.h[0];m.thd=sqrt(std::max(0.,m.rms*m.rms-m.fund*m.fund))/std::max(1e-12,m.fund);m.cur=cur/4800.;return m;}
int main(){std::cout<<std::setprecision(12);std::ifstream in("targets.txt");std::ofstream out;
#if !UHG_POST
out.open("targets.txt");out<<std::setprecision(12);
#endif
std::cout<<"era,cold,drive,referenceMaster,master,target,matchErrorDb,hz,eq,rms,fund,thd,current,h2,h3,h4,h5,h6,h7,h8\n";
for(int era=0;era<5;era++)for(int cold:{0,1})for(double drive:{.00035,.0035,.035})for(double ref:{.3,.5,.8,1.}){
double master=ref,target=0;
#if UHG_POST
in>>target;if(!in)return 2;double lo=0,hi=1;for(int k=0;k<16;k++){double mid=(lo+hi)*.5;if(measure(era,cold,1000,drive,mid,.5,.5,.5).rms<target)lo=mid;else hi=mid;}master=(lo+hi)*.5;
#else
target=measure(era,cold,1000,drive,ref,.5,.5,.5).rms;out<<target<<"\n";
#endif
double error=20*log10(std::max(1e-12,measure(era,cold,1000,drive,master,.5,.5,.5).rms)/std::max(1e-12,target));
for(double hz:{100.,200.,400.,1000.,2000.,3000.,5000.})for(int eq=0;eq<7;eq++){double b=.5,mi=.5,t=.5;if(eq==1)b=0;if(eq==2)b=1;if(eq==3)mi=0;if(eq==4)mi=1;if(eq==5)t=0;if(eq==6)t=1;auto m=measure(era,cold,hz,drive,master,b,mi,t);std::cout<<era<<","<<cold<<","<<drive<<","<<ref<<","<<master<<","<<target<<","<<error<<","<<hz<<","<<eq<<","<<m.rms<<","<<m.fund<<","<<m.thd<<","<<m.cur;for(int k=1;k<8;k++)std::cout<<","<<m.h[k];std::cout<<"\n";}
}}
