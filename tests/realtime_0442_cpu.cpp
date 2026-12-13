#include "MixedRate.h"
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <vector>
#include <numeric>
#include <algorithm>
using namespace uhg;
using Clock=std::chrono::steady_clock;
double us(Clock::time_point a,Clock::time_point b){return std::chrono::duration<double,std::micro>(b-a).count();}
void setup(Controls& c,int model,int cpu,double gain){
 c.eco=cpu==1;c.light=cpu==2;c.maxAccuracy=cpu==3;c.gain=c.joseGain2=gain;c.master=.25;c.joseEra=JoseEra::Open;c.linkPower=true;c.brightMode=c.kongBright2=10;c.kongTrim=.6;c.kongBoostLevel=.7;c.kongTight=false;
 c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;
 switch(model){
 case 0:break;
 case 1:case 2:case 3:c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=model==1?0:model==2?1:3;c.joseExtraStage=model!=1;c.joseAdd=true;c.joseBias=c.coldBias=ColdBias::Soldano;c.joseSAT=true;c.marshallModern=true;break;
 case 4:c.preamp=PreampModel::Peavey5150;break;
 case 5:c.preamp=PreampModel::DualRectifier;c.rectoVoice=RectoVoice::EarlyRed;break;
 case 6:c.preamp=PreampModel::EVH5150III;c.evhVoice=EVHVoice::Red;break;
 case 7:c.preamp=PreampModel::VHT;break;
 case 8:c.preamp=PreampModel::AC50;c.ac50.architecture=2;c.ac50Modern=true;break;
 case 9:c.vintage.enabled=true;break;
 case 10:c.joseArchitecture=JoseArchitecture::Molecular;c.joseSAT=true;break;
 }
}
template<class E> void measure(int model,int cpu,int q,int block,double gain){
 constexpr int rate=48000; const int pf[]={1,2,4,8,8},wf[]={1,1,2,2,4};
 processing::Split<E> s;setup(s.pre.controls,model,cpu,gain);s.power.controls=s.pre.controls;s.prepare(rate,pf[q],wf[q],false);aaTrial=q<=1?1:0;
 const int warm=4096,n=(8192/block)*block;
 std::vector<double> input(warm+n),v(size_t(block)*8),p(n/block),w(n/block),total(n/block);double ss=0,peak=0;int misses=0;bool finite=true;
 for(int i=0;i<warm+n;++i){double env=.55+.45*std::sin(2*processing::pi*3*i/rate);input[i]=.15/5.493063*env*(.7*std::sin(2*processing::pi*110*i/rate)+.3*std::sin(2*processing::pi*997*i/rate));}
 double tmp[8]{};for(int i=0;i<warm;++i){s.first(input[i],tmp);s.second(tmp);}
 for(int k=0;k<n/block;++k){auto t0=Clock::now();for(int i=0;i<block;++i)s.first(input[warm+k*block+i],&v[size_t(i)*8]);auto t1=Clock::now();for(int i=0;i<block;++i){double y=s.second(&v[size_t(i)*8]);finite &= std::isfinite(y);ss+=y*y;peak=std::max(peak,std::abs(y));}auto t2=Clock::now();p[k]=us(t0,t1);w[k]=us(t1,t2);total[k]=us(t0,t2);misses+=total[k]>1e6*block/rate;}
 auto mean=[](const auto& x){return std::accumulate(x.begin(),x.end(),0.)/x.size();};std::sort(total.begin(),total.end());double deadline=1e6*block/rate;
 std::cout<<model<<','<<cpu<<','<<q<<','<<pf[q]<<','<<wf[q]<<','<<block<<','<<gain<<','<<mean(p)/block<<','<<mean(w)/block<<','<<mean(total)/deadline*100<<','<<total[size_t(.99*(total.size()-1))]/deadline*100<<','<<total.back()/deadline*100<<','<<misses<<','<<total.size()<<','<<sqrt(ss/n)<<','<<peak<<','<<finite<<'\n';aaTrial=0;
}
int main(int argc,char** argv){if(argc!=2)return 1;int model=std::atoi(argv[1]);std::cout<<std::setprecision(10)<<"model,cpu,quality,pre_factor,power_factor,block,gain,pre_us_sample,power_us_sample,mean_deadline_pct,p99_deadline_pct,max_deadline_pct,missed_blocks,blocks,rms,peak,finite\n";for(int cpu:{0,1,2,3})for(int q:{0,1,2,3,4})for(int block:{64,128,256})for(double gain:{.35,.75}){if(cpu==2)measure<LightEngine>(model,cpu,q,block,gain);else measure<Engine>(model,cpu,q,block,gain);} }
