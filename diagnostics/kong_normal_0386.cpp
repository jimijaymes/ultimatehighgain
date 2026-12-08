#include "Preamp.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <cmath>
#include <algorithm>
int main(int argc,char**argv){
 int era=argc>1?std::atoi(argv[1]):0; constexpr int fs=96000; constexpr double dt=1./fs, tau=6.283185307179586;
 std::cout<<std::setprecision(9)<<"era,g1,g2,master,input_peak,hz,kind,rms,fund,thd_pct,h5plus_pct,imd_pct,dc,ns_sample,rail,driver,finite\n";
 for(int g1:{2,5,8,10})for(int g2:{2,5,8,10})for(double master:{.1,.25,.5,.75,1.})for(double amp:{.02,.2,1.})for(int hz:{80,200,1000,4000,0}){
 if(hz!=1000&&hz!=0&&amp==1.)continue;
 if(hz==0&&(g1!=g2||amp==.02))continue;
 uhg::Preamp p;bool finite=true;double re[11]{},im[11]{},sum=0,ss=0,imdr=0; constexpr int warm=fs/5,n=fs/10;double taper=uhg::audioPot(master);
 auto step=[&](int k){double t=double(k)/fs;double x=hz?amp*std::sin(tau*hz*t):amp*.5*(std::sin(tau*4000*t)+std::sin(tau*4300*t));
 return p.process(x,390.,dt,uhg::PreampModel::Jose,g1/10.,.5,.5,.5,static_cast<uhg::JoseEra>(era),false,g2/10.,uhg::JoseArchitecture::HBE,uhg::ColdBias::Native,uhg::CathodeBypass::Native,uhg::RectoVoice::EarlyRed,uhg::EVHVoice::Blue,false,1.,false,8,.5,true,false,false,false,false,false,0,taper
#if REV >= 85
 ,true,255,.67,8
#else
 ,false,255
#endif
 );};
 for(int k=0;k<warm;++k){if(!std::isfinite(step(k))){finite=false;break;}}
 auto start=std::chrono::steady_clock::now();
 for(int k=0;k<n&&finite;++k){double y=step(warm+k);if(!std::isfinite(y)){finite=false;break;}double t=double(warm+k)/fs;ss+=y*y;sum+=y;if(hz){for(int h=1;h<=10&&h*hz<fs/2;++h){re[h]+=y*std::cos(tau*h*hz*t);im[h]+=y*std::sin(tau*h*hz*t);}}else{const int f[]={4000,4300,300,3700,4600,8300,7700,8600,8000,8900};for(int h=1;h<=10;++h){re[h]+=y*std::cos(tau*f[h-1]*t);im[h]+=y*std::sin(tau*f[h-1]*t);}}}
 double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/n;
 double fund=std::hypot(re[1],im[1]),harm=0,hi=0;for(int h=2;h<=10;++h){double z=re[h]*re[h]+im[h]*im[h];harm+=z;if(h>=5)hi+=z;if(h>=3)imdr+=z;}double den=std::max(1e-15,fund);double iden=std::max(1e-15,std::hypot(fund,std::hypot(re[2],im[2])));
 std::cout<<era<<','<<g1<<','<<g2<<','<<master<<','<<amp<<','<<hz<<','<<(hz?"sine":"imd")<<','<<std::sqrt(ss/n)<<','<<2*fund/n<<','<<(hz?100*std::sqrt(harm)/den:0)<<','<<(hz?100*std::sqrt(hi)/den:0)<<','<<(hz?0:100*std::sqrt(imdr)/iden)<<','<<sum/n<<','<<ns<<','<<p.hbeRail<<','<<p.hbeDriverRail<<','<<finite<<'\n';
 }
}
