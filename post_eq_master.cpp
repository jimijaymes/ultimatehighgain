#include "Preamp.h"
#include <iostream>
#include <cmath>
using namespace uhg;
int main(){
std::cout<<"era,master,hz,drive,bass,mid,treble,rms,fund,thd,followerCurrent\n";
for(int era=0;era<5;era++)for(int m=0;m<=10;m++)for(double hz:{100.,400.,1000.,3000.})for(double drive:{.00035,.035})for(int eq=0;eq<(m==5?7:1);eq++){
Preamp p;double b=.5,mi=.5,t=.5;if(eq==1)b=0;if(eq==2)b=1;if(eq==3)mi=0;if(eq==4)mi=1;if(eq==5)t=0;if(eq==6)t=1;
double sq=0,ss=0,cc=0,sum=0,cur=0;for(int n=0;n<9600;n++){double phase=6.283185307179586*hz*n/48000.;double y=p.process(drive*sin(phase),350.,1./48000.,PreampModel::Jose,.5,b,mi,t,static_cast<JoseEra>(era),false,.5,JoseArchitecture::HBE,ColdBias::Native,CathodeBypass::Native,RectoVoice::EarlyRed,EVHVoice::Blue,false,1.,false,1,.5,true,false,false,false,false,false,0,audioPot(m/10.));if(n>=4800){sq+=y*y;sum+=y;ss+=y*sin(phase);cc+=y*cos(phase);cur+=p.hbeFollowerCurrent;}}
double rms=sqrt(std::max(0.,sq/4800.-pow(sum/4800.,2))),f=sqrt(2*(ss*ss+cc*cc))/4800.;std::cout<<era<<","<<m<<","<<hz<<","<<drive<<","<<b<<","<<mi<<","<<t<<","<<rms<<","<<f<<","<<sqrt(std::max(0.,rms*rms-f*f))/std::max(f,1e-12)<<","<<cur/4800.<<"\n";
}}
