#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <cmath>
#include <chrono>
#include <algorithm>
#include <cstdlib>
#include <numeric>
#include <iomanip>
#include <vector>
int main(int argc,char**argv){
std::cout<<std::setprecision(12);
int model=argc>1?std::atoi(argv[1]):6;
std::cout<<"model,trial,full,light,rate,hz,drive,burst_ms,window,cycles,rms,dc,fund,thd,grid1_min,grid1_max,grid2_min,grid2_max,charge1,charge2,supply,screen,bias,pi_supply,seconds,finite,elapsed_ms,ac_rms,fund_delta_db,plate1,plate2,cathode_v,grid1_dc,grid2_dc,ns_per_sample,gain_db,phase_deg,thdn,h2,h3,h4,h5,h6,h7,h8,h9,h10,presence,resonance,gain_control,master_control,spongy,output_watts,pi_plate1_dc,pi_plate2_dc\n";
constexpr double tau=6.283185307179586;
std::vector<int> frequencies;for(int k=0;k<=120;++k){int f=static_cast<int>(std::round(20*std::pow(2.,k/12.)/10))*10;if(f<=20000&&(frequencies.empty()||frequencies.back()!=f))frequencies.push_back(f);}frequencies.push_back(1000);frequencies.push_back(20000);std::sort(frequencies.begin(),frequencies.end());frequencies.erase(std::unique(frequencies.begin(),frequencies.end()),frequencies.end());
for(unsigned trial: (model==2||model==3?std::vector<unsigned>{0,16,32,48,64,128,256,512,960,1984}:std::vector<unsigned>{0}))for(bool full:{false,true})for(bool light:{false})for(int fs:{48000,96000})for(int hz:{40,80,120,400,1000,4000,10000})for(double drive:{.01,.025,.05,.1,.2,.5,1.,2.,4.,8.,16.,24.})for(int ms:{0,20,100,500}){
if(ms!=0&&((hz!=40&&hz!=80&&hz!=120&&hz!=400&&hz!=1000&&hz!=4000)||(drive!=.2&&drive!=2.&&drive!=8.&&drive!=24.)))continue;
if(ms==0&&fs!=48000)continue;
for(double control:{.5})for(double presence:{.5})for(double resonance:{.5}){
if(ms!=0&&(control!=.5||presence!=.5||resonance!=.5))continue;
if(ms==0&&(control!=.5||presence!=.5||resonance!=.5)&&(hz!=40&&hz!=100&&hz!=400&&hz!=1000&&hz!=4000&&hz!=10000))continue;
if(ms==0&&(control!=.5||presence!=.5||resonance!=.5)&&(drive!=.01&&drive!=.2&&drive!=2.&&drive!=8.&&drive!=24.))continue;
if(ms==0&&((presence!=.5&&resonance!=.5)||(control!=.5&&(presence!=.5||resonance!=.5))))continue;
if(ms==0&&!full&&control!=.5)continue;
if(fs==96000&&(hz!=1000||ms!=100||drive!=8.))continue;

uhg::Engine e;e.controls.linkPower=false;e.controls.power=static_cast<uhg::PowerModel>(model);e.controls.powerOnly=!full;e.controls.preamp=uhg::PreampModel::Marshall;e.controls.light=light;e.controls.powerTrial=trial;if(ms==0){e.controls.gain=control;e.controls.master=control;e.controls.presence=presence;e.controls.resonance=resonance;}e.controls.spongy=(argc>2&&std::atoi(argv[2])!=0);e.controls.benchResistive=true;e.prepare(fs);
int pos=0;bool valid=true;double baseline=0.,gSum1=0.,gSum2=0.;int recoveryStart=0;
auto window=[&](int n,double amp,int label){double ss=0,sum=0,re[11]={},im[11]={},lo1=1e9,hi1=-1e9,lo2=1e9,hi2=-1e9;auto start=std::chrono::steady_clock::now();int count=0;gSum1=gSum2=0.;
for(int i=0;i<n;++i,++pos){double ph=tau*hz*pos/fs;double y=e.process(amp*std::sin(ph)/5.493063);if(!std::isfinite(y)||!std::isfinite(e.supply)||!std::isfinite(e.screen)){valid=false;break;}++count;gSum1+=e.testGrid1;gSum2+=e.testGrid2;ss+=y*y;sum+=y;lo1=std::min(lo1,e.testGrid1);hi1=std::max(hi1,e.testGrid1);lo2=std::min(lo2,e.testGrid2);hi2=std::max(hi2,e.testGrid2);if(label>=0)for(int h=1;h<=10&&h*hz<fs/2;++h){re[h]+=y*std::cos(h*ph);im[h]+=y*std::sin(h*ph);}}
double den=std::max(1,count),fund=std::hypot(re[1],im[1]),harm=0;for(int h=2;h<=10;++h)harm+=re[h]*re[h]+im[h]*im[h];
if(label==0)baseline=2*fund/den;
if(label>=0||!valid){std::cout<<model<<','<<trial<<','<<full<<','<<light<<','<<fs<<','<<hz<<','<<drive<<','<<ms<<','<<label<<','<<double(count)*hz/fs<<','<<std::sqrt(ss/den)<<','<<sum/den<<','<<2*fund/den<<','<<std::sqrt(harm)/std::max(1e-15,fund)<<','<<lo1<<','<<hi1<<','<<lo2<<','<<hi2<<','<<e.grid1.charge<<','<<e.grid2.charge<<','<<e.supply<<','<<e.screen<<','<<e.bias<<','<<e.piSupplyNode<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<','<<valid<<','<<(label>=2?1000.*(pos-recoveryStart)/fs:0.)<<','<<std::sqrt(std::max(0.,ss/den-sum*sum/(den*den)))<<','<<(baseline>1e-15&&fund>1e-15?20*std::log10(2*fund/den/baseline):NAN)<<','<<e.measuredPlate1<<','<<e.measuredPlate2<<','<<e.cathodeV<<','<<gSum1/den<<','<<gSum2/den<<','<<std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/den<<','<<(fund>1e-15&&amp>0?20*std::log10(2*fund/den/(amp/5.493063)):NAN)<<','<<std::atan2(re[1],im[1])*360/tau<<','<<(fund>1e-15?std::sqrt(std::max(0.,ss/den-sum*sum/(den*den)-2*fund*fund/(den*den)))/(std::sqrt(2.)*fund/den):NAN);for(int h=2;h<=10;++h){std::cout<<',';if(h*hz<fs/2&&fund>1e-15)std::cout<<std::hypot(re[h],im[h])/fund;}std::cout<<','<<e.controls.presence<<','<<e.controls.resonance<<','<<e.controls.gain<<','<<e.controls.master<<','<<e.controls.spongy<<','<<100.*(ss/den-sum*sum/(den*den))/(0.251188643150958*0.251188643150958)<<','<<e.pi.dc1<<','<<e.pi.dc2<<'\n';}};
int cycle=fs/std::gcd(fs,hz);if(ms==0){window(fs/2,drive,-1);if(valid)window(cycle*std::max(1,fs/(10*cycle)),drive,20);continue;}window(fs,0,-1);if(!valid)continue;window(cycle*20,.01,0);if(!valid)continue;window(ms*fs/1000,drive,1);if(!valid)continue;recoveryStart=pos;int label=2;for(int t:{5,10,20,50,100,250,500}){if(!valid)break;int target=((t*fs/1000+cycle-1)/cycle)*cycle;int remaining=target-(pos-recoveryStart);if(remaining>cycle)window(remaining-cycle,.01,-1);if(valid&&target>pos-recoveryStart)window(cycle,.01,label);++label;}
}}}
