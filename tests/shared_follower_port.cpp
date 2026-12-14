#define UHG_CF_HEADROOM 1
#include "Amp.h"
#include <array>
#include <complex>
#include <iostream>
#include <iomanip>
using namespace uhg;
struct Meter{double s=0.,q=0.,lo=1e100,hi=-1e100;std::array<std::complex<double>,8>b{};void add(double v,double p){if(!std::isfinite(v))throw std::runtime_error("nonfinite");s+=v;q+=v*v;lo=std::min(lo,v);hi=std::max(hi,v);for(int j=1;j<=8;++j)b[j-1]+=v*std::polar(1.,-p*j);}double rms(int n)const{return sqrt(std::max(0.,q/n-s*s/n/n));}double thd()const{double q=0.;for(int j=1;j<8;++j)q+=std::norm(b[j]);return 100*sqrt(q)/std::max(1e-18,std::abs(b[0]));}};
int main(int argc,char**argv){int m=std::stoi(argv[1]),mode=std::stoi(argv[2]);std::cout<<std::setprecision(11);constexpr double fs=48000.,tau=6.283185307179586;constexpr int warm=24000,n=4800;
for(double in:{0.,.005,.025,.1,.25})for(int hz:{1000}){
 Engine e;e.prepare(fs);auto &c=e.controls;c.preamp=m<14?PreampModel::AmericanDiamond:PreampModel::BritishGold;c.rectoVoice=AmericanDiamondVoice(m<14?m:0);c.joseArchitecture=m==15?BritishGoldArchitecture::Jose:BritishGoldArchitecture::BritishGold80s;c.stockHT=m>=14?1:0;c.master=c.gain=c.joseGain2=1.;c.joseEra=JoseEra::Open;c.bass=c.mid=c.treble=c.presence=.5;
 std::array<Meter,11> a{};double over=0.,under=0.,err=0.;for(int k=0;k<warm+n;++k){double p=tau*hz*k/fs,x=in*sqrt(2.)*sin(p);e.preamp.cfTrial=mode;double y=e.step(x/5.493063,false,true);auto&v=e.preamp;if(k<warm)continue;double z[]={v.cfRail,v.cfPlate,v.cfCath,v.cfVgk,v.cfIg,v.cfIp,v.cfInput,v.cfTone,v.cfOutput,y,v.cfDriverCath};for(int j=0;j<11;++j)a[j].add(z[j],p);over=std::max(over,v.cfCath-v.cfRail);under=std::max(under,-v.cfCath);err=std::max(err,v.cfResidual);}
 std::cout<<"cfhead,"<<m<<','<<mode<<','<<in<<','<<hz;for(auto&v:a)std::cout<<','<<v.s/n<<','<<v.lo<<','<<v.hi<<','<<v.rms(n)<<','<<v.thd();std::cout<<','<<over<<','<<under<<','<<err<<','<<e.preamp.cfTermination<<'\n';
}}
