#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <chrono>
#include <numeric>
#include <vector>
#include <array>
#include <cstdlib>
#include <iomanip>
int main(int argc,char**argv){
 int p=argc>1?atoi(argv[1]):0,m=argc>2?atoi(argv[2]):0,mode=argc>3?atoi(argv[3]):0;
 int arch=argc>4?atoi(argv[4]):2,sat=argc>5?atoi(argv[5]):1,modern=argc>6?atoi(argv[6]):0; int fs=48000; constexpr double tau=6.283185307179586;
 std::cout<<std::setprecision(10)<<"architecture,saturate,modern,pre,power,mode,voice,stage,trial,hz,input,gain,gain2,master,bass,mid,treble,presence,resonance,load,rate,fund,thd,watts,pre_rms,pi_rms,grid1_min,grid1_max,bias,supply,screen,ns_sample,feedback_calls,exhausted,finite,thdn,nyquist_ratio\n";
 auto run=[&](int voice,int stage,unsigned trial,int hz,double input,std::array<double,7> c,int load,double resonance=.5){
 uhg::Engine e;auto &a=e.controls;a.linkPower=false;a.preamp=static_cast<uhg::PreampModel>(p);a.power=static_cast<uhg::PowerModel>(m);a.eco=mode==2;a.light=mode==1;a.powerOnly=stage==1;a.benchDirect=stage==1&&mode!=2;a.benchResistive=load==1;a.powerTrial=trial;a.disableFeedback=(trial&4194304)!=0;a.gain=c[0];a.joseGain2=c[1];a.master=c[2];a.bass=c[3];a.mid=c[4];a.treble=c[5];a.presence=c[6];a.resonance=resonance;a.ac50.architecture=arch;a.ac50.saturate=sat!=0;a.ac50.turbo=sat==2;a.ac50Modern=modern;
 if(p==9)a.rectoVoice=static_cast<uhg::RectoVoice>(voice);if(p==10)a.evhVoice=static_cast<uhg::EVHVoice>(voice);
 e.prepare(fs);int cycle=fs/std::gcd(fs,hz),n=cycle*std::max(1,fs/(20*cycle)),warm=cycle*std::max(1,fs/(10*cycle));
 std::vector<double> x(n),y(n),v(n),pre(n),pi(n);for(int i=0;i<n;++i)x[i]=input*std::sin(tau*hz*i/fs)/5.493063;
 auto process=[&](double z){return stage==2?e.processPreampOnly(z):e.process(z);};
 for(int i=0;i<warm;++i)process(input*std::sin(tau*hz*i/fs)/5.493063);
 auto calls=e.auditFeedbackCalls,ex=e.auditFeedbackExhausted;auto t=std::chrono::steady_clock::now();bool finite=true;double lo=1e9,hi=-1e9;
 for(int i=0;i<n;++i){y[i]=process(x[i]);v[i]=e.fb;pre[i]=e.auditPreampVolts;pi[i]=e.auditPiInput;lo=std::min(lo,e.testGrid1);hi=std::max(hi,e.testGrid1);finite=finite&&std::isfinite(y[i])&&std::isfinite(v[i]);}
 double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/n;
 double fund=0,harm=0;for(int h=1;h<=10&&h*hz<fs/2;++h){double re=0,im=0;for(int i=0;i<n;++i){double ph=tau*hz*i/fs*h;re+=y[i]*cos(ph);im+=y[i]*sin(ph);}double z=2*std::hypot(re,im)/n;if(h==1)fund=z;else harm+=z*z;}
 auto rms=[](const std::vector<double>& z){double s=0;for(double x:z)s+=x*x;return sqrt(s/z.size());};double mean=std::accumulate(v.begin(),v.end(),0.)/n;double watts=0;for(double z:v)watts+=(z-mean)*(z-mean);watts/=n*e.circuit.load;
 double dc=std::accumulate(y.begin(),y.end(),0.)/n,ac=0,ny=0;for(int i=0;i<n;++i){ac+=(y[i]-dc)*(y[i]-dc);ny+=(i%2?-1.:1.)*(y[i]-dc);}double thdn=sqrt(std::max(0.,2*ac/n-fund*fund))/std::max(1e-15,fund);std::cout<<arch<<','<<sat<<','<<modern<<','<<p<<','<<m<<','<<mode<<','<<voice<<','<<stage<<','<<trial<<','<<hz<<','<<input;for(double z:c)std::cout<<','<<z;std::cout<<','<<resonance<<','<<load<<','<<fs<<','<<fund<<','<<sqrt(harm)/std::max(1e-15,fund)<<','<<(stage!=2&&load==1&&mode!=2?watts:-1)<<','<<rms(pre)<<','<<rms(pi)<<','<<lo<<','<<hi<<','<<e.bias<<','<<e.supply<<','<<e.screen<<','<<ns<<','<<e.auditFeedbackCalls-calls<<','<<e.auditFeedbackExhausted-ex<<','<<finite<<','<<thdn<<','<<std::abs(ny)*2/n/std::max(1e-15,fund)<<'\n';
 };
 std::array<double,7> base{.5,.5,.5,.5,.5,.5,.5};
 unsigned trial=argc>7?strtoul(argv[7],nullptr,10):0;
 for(int hz:{80,250,1000,4000})for(double in:{.00001,.0001,.001,.01,.025,.1,.5,1.,4.,16.})for(double presence:{0.,.5,1.}){auto c=base;c[6]=presence;run(0,1,trial,hz,in,c,0,0.);run(0,1,trial,hz,in,c,0,.5);}
}
