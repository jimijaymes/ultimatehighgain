#include "Amp.h"
#include <iostream>
#include <cmath>
#include <array>
#include <numeric>
#include <iomanip>
int main(int argc,char**argv){
 int n=argc>1?std::stoi(argv[1]):0;
 constexpr int fs=48000; constexpr double tau=6.283185307179586;
 std::cout<<std::setprecision(10)<<"model,nfb,presence,resonance,p_cap,r_cap,hz,input_vrms,fund_vrms,thd_pct,peak,finite\n";
 bool ok=true;
 auto run=[&](int model,bool modern,double p,double r,double pc,double rc,int hz,double v){
 uhg::Engine e;e.controls.linkPower=false;e.controls.power=static_cast<uhg::PowerModel>(model);e.controls.powerOnly=true;e.controls.master=.5;e.controls.presence=p;e.controls.resonance=r;e.controls.modernAudit=modern;e.controls.auditNfb=n/10.;e.controls.auditPC=pc;e.controls.auditRC=rc;e.prepare(fs);
 int period=fs/std::gcd(fs,hz), count=period*std::max(1,fs/(10*period));std::array<double,10>a{},b{};double peak=0;bool finite=true;
 for(int i=0;i<fs/4+count;++i){double ph=tau*hz*i/fs;double out=e.process(v*std::sqrt(2.)*std::sin(ph)/5.493063);double y=e.fb;if(!std::isfinite(y)||!std::isfinite(out)){finite=false;break;}if(i>=fs/4){peak=std::max(peak,std::abs(y));for(int h=1;h<=10&&h*hz<fs/2;++h){a[h-1]+=y*std::cos(h*ph);b[h-1]+=y*std::sin(h*ph);}}}
 double f=std::hypot(a[0],b[0])*std::sqrt(2.)/count,hs=0;for(int h=1;h<10;++h)hs+=2*(a[h]*a[h]+b[h]*b[h])/(double(count)*count);finite=finite&&f>1e-10;ok=ok&&finite;
 std::cout<<(modern?10:model)<<','<<n<<','<<p<<','<<r<<','<<pc<<','<<rc<<','<<hz<<','<<v<<','<<f<<','<<(f>0?100*std::sqrt(hs)/f:-1)<<','<<peak<<','<<finite<<'\n';
 };
 for(double p:{0.,.25,.5,.75,1.})for(double r:{0.,.25,.5,.75,1.})for(double pc:{100e-9,330e-9,470e-9,1e-6})for(double rc:{470e-12,2.2e-9,4.7e-9,6.8e-9})for(int hz:{40,82,200,500,1000,2000,4000,8000})for(double v:{.01,.775,4.})run(0,true,p,r,pc,rc,hz,v);
 if(n==0)for(int m:{0,1,2,3,4,5,9})for(double p:{0.,.5,1.})for(double r:{0.,.5,1.})for(int hz:{40,82,200,500,1000,2000,4000,8000})for(double v:{.01,.775,4.})run(m,false,p,r,100e-9,4.7e-9,hz,v);
 return ok?0:1;
}
