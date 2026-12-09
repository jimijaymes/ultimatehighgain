#include "Preamp.h"
#include <iostream>
#include <cstdlib>
using namespace uhg;
int main(int argc,char**argv){
int mode=std::atoi(argv[1]), cap=std::atoi(argv[2]);
auditKongTaper=std::atof(argv[3]); bool cold=std::atoi(argv[4])!=0;
const double fs=96000,dt=1/fs,pi=3.141592653589793;
std::cout<<"mode,cap,taper,cold,g1,g2,input,freq,node,dc,rms,H1,H2,H3,H4,H5,H6,H7,H8\n";
for(double g1:{.25,.75})for(double g2:{.1,.2,.3,.5,.75,1.})for(double input:{.001,.2})for(double f:{100.,500.,1000.,2000.,4000.,8000.}){
Preamp p; double re[10][8]{},im[10][8]{},sum[10]{},sq[10]{};int n=9600;
for(int i=0;i<3*n;++i){double t=2*pi*f*i/fs;
double y=p.process(input*1.41421356237*sin(t),300.,dt,PreampModel::Jose,g1,.5,.5,.5,JoseEra::Zener20,false,g2,JoseArchitecture::HBE,ColdBias::Native,CathodeBypass::Native,RectoVoice::EarlyRed,EVHVoice::Blue,false,1.,false,0,.5,true,false,false,false,cold,false,mode,.5,false,255,.67,cap);
if(i<2*n)continue;
double v[10]={p.stages[1].auditWiper,p.stages[1].auditGrid,p.stages[1].auditPlate,p.stages[2].auditWiper,p.stages[2].auditGrid,p.stages[2].auditPlate,p.stages[3].auditGrid,p.stages[3].auditPlate,y,p.stages[0].auditPlate};
for(int j=0;j<10;++j){sum[j]+=v[j];sq[j]+=v[j]*v[j];for(int h=1;h<=8;++h)if(h*f<fs/2){re[j][h-1]+=v[j]*cos(h*t);im[j][h-1]+=v[j]*sin(h*t);}}}
for(int j=0;j<10;++j){double dc=sum[j]/n;std::cout<<mode<<','<<cap<<','<<auditKongTaper<<','<<cold<<','<<g1<<','<<g2<<','<<input<<','<<f<<','<<j<<','<<dc<<','<<sqrt(std::max(0.,sq[j]/n-dc*dc));for(int h=0;h<8;++h)std::cout<<','<<hypot(re[j][h],im[j][h])*sqrt(2.)/n;std::cout<<'\n';}
}}
