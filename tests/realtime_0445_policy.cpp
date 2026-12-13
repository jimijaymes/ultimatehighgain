#include "MixedRate.h"
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <vector>
#include <numeric>
#include <algorithm>
#include <fstream>
#include <limits>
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
 case 11:c.joseArchitecture=JoseArchitecture::JosePostEQ;c.josePostEQ=true;c.joseCoupledClip=true;break;
 case 12:c.joseArchitecture=JoseArchitecture::Snorkler;c.joseSAT=true;break;
 case 13:c.preamp=PreampModel::DualRectifier;c.rectoVoice=RectoVoice::EarlyOrange;break;
 case 14:c.preamp=PreampModel::DualRectifier;c.rectoVoice=RectoVoice::MultiWattModern;break;
 case 15:c.preamp=PreampModel::DualRectifier;c.rectoVoice=RectoVoice::RoadKing4Modern;break;
 case 16:c.preamp=PreampModel::DualRectifier;c.linkPower=false;c.power=PowerModel::MiniRecto;c.rectoVoice=RectoVoice::MultiWattModern;break;
 case 17:c.preamp=PreampModel::EVH5150III;c.evhVoice=EVHVoice::Blue;break;
 case 18:c.preamp=PreampModel::AC50;c.ac50.architecture=0;break;
 case 19:c.preamp=PreampModel::AC50;c.ac50.architecture=1;break;
 }
}
template<class E> std::vector<double> measure(int model,int cpu,int q,int block,double gain,unsigned variant,int rep,const std::vector<double>& reference){
 topologyAuditOverride=variant==16u?-1:int(variant);
 constexpr int rate=48000; const int pf[]={1,2,4,8,8},wf[]={1,1,2,2,4};
 processing::Split<E> s;setup(s.pre.controls,model,cpu,gain);s.power.controls=s.pre.controls;s.prepare(rate,pf[q],wf[q],false);aaTrial=q<=1?1:0;
 const int warm=4096,n=(8192/block)*block;
 std::vector<double> input(warm+n),v(size_t(block)*8),p(n/block),w(n/block),total(n/block);double ss=0,peak=0;int misses=0;bool finite=true;std::vector<double> wave(n);
 for(int i=0;i<warm+n;++i){double env=.55+.45*std::sin(2*processing::pi*3*i/rate);input[i]=.15/5.493063*env*(.7*std::sin(2*processing::pi*110*i/rate)+.3*std::sin(2*processing::pi*997*i/rate));}
 double tmp[8]{};for(int i=0;i<warm;++i){s.first(input[i],tmp);s.second(tmp);}
 for(int k=0;k<n/block;++k){auto t0=Clock::now();for(int i=0;i<block;++i)s.first(input[warm+k*block+i],&v[size_t(i)*8]);auto t1=Clock::now();for(int i=0;i<block;++i){double y=s.second(&v[size_t(i)*8]);wave[k*block+i]=y;finite &= std::isfinite(y);ss+=y*y;peak=std::max(peak,std::abs(y));}auto t2=Clock::now();p[k]=us(t0,t1);w[k]=us(t1,t2);total[k]=us(t0,t2);misses+=total[k]>1e6*block/rate;}
 auto mean=[](const auto& x){return std::accumulate(x.begin(),x.end(),0.)/x.size();};std::sort(total.begin(),total.end());double deadline=1e6*block/rate;
 double err=0.,refSq=0.,maxErr=0.;if(!reference.empty()){for(int i=0;i<n;++i){double d=wave[i]-reference[i];err+=d*d;refSq+=reference[i]*reference[i];maxErr=std::max(maxErr,std::abs(d));}}
 std::cout<<variant<<','<<rep<<','<<model<<','<<cpu<<','<<q<<','<<pf[q]<<','<<wf[q]<<','<<block<<','<<gain<<','<<mean(p)/block<<','<<mean(w)/block<<','<<mean(total)/deadline*100<<','<<total[size_t(.99*(total.size()-1))]/deadline*100<<','<<total.back()/deadline*100<<','<<misses<<','<<total.size()<<','<<sqrt(ss/n)<<','<<peak<<','<<finite<<','<<std::sqrt(err/std::max(refSq,1e-30))<<','<<maxErr<<'\n';aaTrial=0;topologyOptTrial=0;topologyAuditOverride=-1;return wave;
}
template<class E> void run(int model,int cpu){
 for(int q:{0,1,2,3,4})for(double gain:{.35,.75}){
  auto ref=measure<E>(model,cpu,q,128,gain,0,0,{});
  for(unsigned trial:{7u,16u})measure<E>(model,cpu,q,128,gain,trial,0,ref);
  for(unsigned trial:{16u,7u})measure<E>(model,cpu,q,128,gain,trial,1,ref);
  measure<E>(model,cpu,q,128,gain,0,1,ref);
 }
}
int main(int argc,char**argv){if(argc!=2)return 1;int model=std::atoi(argv[1]);std::cout<<std::setprecision(12)<<"variant,rep,model,cpu,quality,pre_factor,power_factor,block,gain,pre_us_sample,power_us_sample,mean_deadline_pct,p99_deadline_pct,max_deadline_pct,missed_blocks,blocks,rms,peak,finite,relative_rms_error,max_abs_error\n";run<Engine>(model,0);run<Engine>(model,1);run<LightEngine>(model,2);run<Engine>(model,3);}
