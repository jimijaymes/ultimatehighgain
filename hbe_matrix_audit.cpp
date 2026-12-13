#include "Preamp.h"
#include <iostream>
#include <chrono>
#include <numeric>
#include <iomanip>
int main(int argc,char**argv){
 int mask=argc>1?std::atoi(argv[1]):0; constexpr int fs=48000;constexpr double dt=1./fs,tau=6.283185307179586;
 std::cout<<std::setprecision(10)<<"mask,stage_mode,gain1,gain2,hz,input_peak,window,elapsed_ms,fund,gain_db,thd,dc,rms,rail_input,rail_driver,finite,ns_sample,h2,h3,h4,h5,h6,h7,h8,h9,h10\n";
 for(int g1=0;g1<=10;++g1)for(int g2=0;g2<=10;++g2)for(int hz:{40,80,100,200,400,800,1000,2000,4000,8000,12000,16000,20000})for(double amp:{.011,.11,1.1}){
 if(hz!=1000&&g1%2!=0)continue;if(hz!=1000&&g2%2!=0)continue;
 uhg::Preamp p;int pos=0;bool finite=true;int cycle=fs/std::gcd(fs,hz);
 auto window=[&](int n,double drive,int label){double re[11]={},im[11]={},ss=0,sum=0;auto start=std::chrono::steady_clock::now();int count=0;
 for(int i=0;i<n;++i,++pos){double ph=tau*hz*pos/fs;double y=p.process(drive*std::sin(ph),390.,dt,uhg::PreampModel::Jose,g1/10.,.5,.5,.5,(mask&4)?uhg::JoseEra::Zener20:uhg::JoseEra::Open,mask&1,g2/10.,uhg::JoseArchitecture::HBE,uhg::ColdBias::Native,uhg::CathodeBypass::Native,uhg::RectoVoice::EarlyRed,uhg::EVHVoice::Blue,false,1.,false,8,.5,true,false,false,false,mask&2,false,mask>=8?-1:(mask&1?1:0));
 if(!std::isfinite(y)||!std::isfinite(p.godzillaRail)||!std::isfinite(p.godzillaDriverRail)){finite=false;break;}++count;ss+=y*y;sum+=y;if(label>=0)for(int h=1;h<=10&&h*hz<fs/2;++h){re[h]+=y*std::cos(h*ph);im[h]+=y*std::sin(h*ph);}}
 if(label<0&&finite)return;double den=std::max(1,count),f=std::hypot(re[1],im[1]),harm=0;for(int h=2;h<=10;++h)harm+=re[h]*re[h]+im[h]*im[h];
 std::cout<<mask<<','<<(mask>=8?-1:(mask&1?1:0))<<','<<g1<<','<<g2<<','<<hz<<','<<drive<<','<<label<<','<<1000.*pos/fs<<','<<2*f/den<<','<<20*std::log10(std::max(1e-15,2*f/den)/drive)<<','<<std::sqrt(harm)/std::max(1e-15,f)<<','<<sum/den<<','<<std::sqrt(ss/den)<<','<<p.godzillaRail<<','<<p.godzillaDriverRail<<','<<finite<<','<<std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/den;for(int h=2;h<=10;++h){std::cout<<',';if(h*hz<fs/2&&f>1e-15)std::cout<<std::hypot(re[h],im[h])/f;}std::cout<<'\n';};
 window(fs/2,amp,-1);if(!finite)continue;window(cycle*std::max(1,fs/(10*cycle)),amp,0);
 if(hz==1000&&g1%5==0&&g2%5==0&&amp==1.1&&finite){for(int j=1;j<=5&&finite;++j)window(fs/10,.011,j);}
 }
}
