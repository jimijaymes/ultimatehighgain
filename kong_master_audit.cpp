#include "PreampAudit.h"
#include <iostream>
#include <cmath>
#include <algorithm>
using namespace uhg;
int main(){
constexpr double fs=48000,dt=1/fs,pi=3.141592653589793;
std::cout<<"model,feel,era,master,wiper,gain,input_rms,f1,f2,plate_pp,follower_pp,era_pp,wiper_pp,out_pp,out_rms,imd3_db\n";
for(int m=0;m<2;m++)for(int swap=0;swap<2;swap++)for(int taper=0;taper<4;taper++)for(double master:{.5,.75,1.})for(double gain:{.5,.75,1.})for(double input:{.1,.2,.4})for(auto f:{std::pair<int,int>{82,110},{110,147},{1000,1200}}){
Preamp p; auditSwap=0; double pos=audioPot(master);
auto run=[&](double x){return p.process(x,300.,dt,m==0?PreampModel::Jose:PreampModel::Marshall,gain,.5,.5,.5,static_cast<JoseEra>(taper),false,gain,m==0?JoseArchitecture::HBE:JoseArchitecture::Stock,ColdBias::Native,CathodeBypass::Native,RectoVoice::EarlyRed,EVHVoice::Blue,false,1.,false,8,.5,true,false,false,false,false,false,2,pos,swap!=0);};
for(int n=0;n<fs*3;n++)run(0);
auto sig=[&](int n){return input*(sin(2*pi*f.first*n/fs)+sin(2*pi*f.second*n/fs));};
for(int n=0;n<fs;n++)run(sig(n));
double lo[5],hi[5],sum=0,sq=0,re[4]={},im[4]={};int freq[]={f.first,f.second,abs(2*f.first-f.second),abs(2*f.second-f.first)};
for(int j=0;j<5;j++){lo[j]=1e9;hi[j]=-1e9;}
for(int n=0;n<fs;n++){double y=run(sig(n));double v[]={auditPlate,auditFollower,auditEra,auditWiper,y};for(int j=0;j<5;j++){lo[j]=std::min(lo[j],v[j]);hi[j]=std::max(hi[j],v[j]);}sum+=y;sq+=y*y;for(int j=0;j<4;j++){re[j]+=y*cos(2*pi*freq[j]*n/fs);im[j]+=y*sin(2*pi*freq[j]*n/fs);}}
double fund=re[0]*re[0]+im[0]*im[0]+re[1]*re[1]+im[1]*im[1],dist=re[2]*re[2]+im[2]*im[2]+re[3]*re[3]+im[3]*im[3];
std::cout<<m<<','<<swap<<','<<taper<<','<<master<<','<<pos<<','<<gain<<','<<input<<','<<f.first<<','<<f.second;for(int j=0;j<5;j++)std::cout<<','<<hi[j]-lo[j];std::cout<<','<<sqrt(std::max(0.,sq/fs-pow(sum/fs,2)))<<','<<10*log10(std::max(1e-30,dist/std::max(1e-30,fund)))<<std::endl;
}}
