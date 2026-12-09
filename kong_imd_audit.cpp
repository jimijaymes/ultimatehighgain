#include "PreampAudit.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <complex>
using namespace uhg;
constexpr double fs=48000,dt=1/fs,pi=3.141592653589793;
int main(){
std::cout<<"model,mode,era,gain,input_rms,f1,f2,host_B,early_idle,driver_idle,early_mean,driver_mean,early_pp,driver_pp,out_rms,out_pp,crest,imd_db,im3_db";
for(int j=0;j<5;j++)std::cout<<",plate_idle_"<<j<<",cath_idle_"<<j<<",plate_pp_"<<j;
std::cout<<"\n";
for(int m=0;m<5;m++)for(int mode=0;mode<(m<2?7:1);mode++)for(int era=0;era<(m==0?4:1);era++)for(double gain:{.5,.75,1.})for(double input:{.1,.2,.4,.8})for(auto freq: {std::pair<int,int>{110,147},{60,7000},{1000,1200},{3000,4000}}){
Preamp p;auto model=m==0?PreampModel::Jose:m==1?PreampModel::Marshall:m==2?PreampModel::EVHBlue:m==3?PreampModel::EVHRed:PreampModel::RectoRed;
double B=300.; auditMode=0; auto run=[&](double x){return p.process(x,B,dt,model,gain,.5,.5,.5,static_cast<JoseEra>(era),false,gain,m==0?JoseArchitecture::HBE:JoseArchitecture::Stock,ColdBias::Native,CathodeBypass::Native,RectoVoice::EarlyRed,EVHVoice::Blue,false,1.,false,8,.5,true,false,false,false,false,false,2,1.);};
for(int n=0;n<fs*3;n++)run(0);
double e=p.hbeRail,d=p.hbeDriverRail; auditEarly=e;auditDriver=d; auditMode=mode;
if(mode>=2){double scale=mode==2?.8:mode==3?.9:mode==4?1.1:mode==5?1.2:1.;auditEarly=e*scale;auditDriver=d*scale;}
for(int n=0;n<fs;n++)run(0);
double idleP[5],idleK[5],lo[5],hi[5];for(int j=0;j<5;j++){idleP[j]=auditPlate[j];idleK[j]=p.stages[j].cath;lo[j]=1e9;hi[j]=-1e9;}
auto signal=[&](int n){return input*(std::sin(2*pi*freq.first*n/fs)+std::sin(2*pi*freq.second*n/fs));};
for(int n=0;n<fs;n++)run(signal(n));
std::vector<double> y;double sum=0,sq=0,mn=1e9,mx=-1e9,es=0,ds=0,el=1e9,eh=-1e9,dl=1e9,dh=-1e9;
for(int n=0;n<fs;n++){double v=run(signal(n));y.push_back(v);sum+=v;sq+=v*v;mn=std::min(mn,v);mx=std::max(mx,v);es+=p.hbeRail;ds+=p.hbeDriverRail;el=std::min(el,p.hbeRail);eh=std::max(eh,p.hbeRail);dl=std::min(dl,p.hbeDriverRail);dh=std::max(dh,p.hbeDriverRail);for(int j=0;j<5;j++){lo[j]=std::min(lo[j],auditPlate[j]);hi[j]=std::max(hi[j],auditPlate[j]);}}
auto power=[&](int f){std::complex<double> z=0.,w=1.,step=std::polar(1.,-2*pi*f/fs);for(double v:y){z+=v*w;w*=step;}return std::norm(z)*2/(fs*fs);};
double fund=power(freq.first)+power(freq.second),im=0,im3=0;std::vector<int> seen;
for(int a=-5;a<=5;a++)for(int b=-5;b<=5;b++){int f=std::abs(a*freq.first+b*freq.second);if(!a||!b||std::abs(a)+std::abs(b)>5||f==0||f>=fs/2||f%freq.first==0||f%freq.second==0||std::find(seen.begin(),seen.end(),f)!=seen.end())continue;seen.push_back(f);im+=power(f);}
for(int f:{std::abs(2*freq.first-freq.second),std::abs(2*freq.second-freq.first)})if(f>0&&f<fs/2&&f!=freq.first&&f!=freq.second)im3+=power(f);
double rms=std::sqrt(std::max(0.,sq/fs-std::pow(sum/fs,2)));auto db=[&](double x){return 10*std::log10(std::max(1e-30,x/std::max(1e-30,fund)));};
std::cout<<m<<','<<mode<<','<<era<<','<<gain<<','<<input<<','<<freq.first<<','<<freq.second<<','<<B<<','<<e<<','<<d<<','<<es/fs<<','<<ds/fs<<','<<eh-el<<','<<dh-dl<<','<<rms<<','<<mx-mn<<','<<std::max(std::abs(mx-sum/fs),std::abs(mn-sum/fs))/std::max(1e-20,rms)<<','<<db(im)<<','<<db(im3);for(int j=0;j<5;j++)std::cout<<','<<idleP[j]<<','<<idleK[j]<<','<<hi[j]-lo[j];std::cout<<std::endl;
}}
