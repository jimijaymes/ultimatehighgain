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
 int fs=48000; constexpr double tau=6.283185307179586;
 std::cout<<std::setprecision(10)<<"pre,power,mode,voice,stage,trial,hz,input,gain,gain2,master,bass,mid,treble,presence,resonance,load,rate,fund,thd,watts,pre_rms,pi_rms,grid1_min,grid1_max,bias,supply,screen,ns_sample,feedback_calls,exhausted,finite\n";
 auto run=[&](int voice,int stage,unsigned trial,int hz,double input,std::array<double,7> c,int load,double resonance=.5){
 uhg::Engine e;auto &a=e.controls;a.linkPower=false;a.preamp=static_cast<uhg::PreampModel>(p);a.power=static_cast<uhg::PowerModel>(m);a.eco=mode==2;a.light=mode==1;a.powerOnly=stage==1;a.benchDirect=stage==1&&mode!=2;a.benchResistive=load==1;a.powerTrial=trial;a.gain=c[0];a.joseGain2=c[1];a.master=c[2];a.bass=c[3];a.mid=c[4];a.treble=c[5];a.presence=c[6];a.resonance=resonance;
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
 std::cout<<p<<','<<m<<','<<mode<<','<<voice<<','<<stage<<','<<trial<<','<<hz<<','<<input;for(double z:c)std::cout<<','<<z;std::cout<<','<<resonance<<','<<load<<','<<fs<<','<<fund<<','<<sqrt(harm)/std::max(1e-15,fund)<<','<<(stage!=2&&load==1&&mode!=2?watts:-1)<<','<<rms(pre)<<','<<rms(pi)<<','<<lo<<','<<hi<<','<<e.bias<<','<<e.supply<<','<<e.screen<<','<<ns<<','<<e.auditFeedbackCalls-calls<<','<<e.auditFeedbackExhausted-ex<<','<<finite<<'\n';
 };
 std::array<double,7> base{.5,.5,.5,.5,.5,.5,.5};
 unsigned opt=mode==1?2048:0;
 for(int voice=0;voice<(p==9?12:p==10?5:1);++voice){
 for(int hz:{40,80,120,250,500,1000,2000,4000,8000,12000,16000,20000})for(double in:{.01,.1,.775,2.})run(voice,0,opt,hz,in,base,0);
 for(int g=0;g<=10;++g)for(int master=0;master<=10;++master){auto c=base;c[0]=g/10.;c[2]=master/10.;for(int hz:{80,1000,4000})run(voice,0,opt,hz,.775,c,0);}
 for(int knob:{1,3,4,5,6})for(int k=0;k<=10;++k){auto c=base;c[knob]=k/10.;for(int hz:{40,80,120,250,500,1000,2000,4000,8000,12000,16000,20000})run(voice,0,opt,hz,.775,c,0);}
 if(p==1)for(int g=0;g<=10;++g)for(int g2=0;g2<=10;++g2){auto c=base;c[0]=g/10.;c[1]=g2/10.;run(voice,0,opt,1000,.775,c,0);}
 if(m==0)for(int g=0;g<=10;++g){auto c=base;c[0]=g/10.;for(int hz:{80,1000,4000})run(voice,2,opt,hz,.775,c,0);}
 }
 if(p==0)for(unsigned trial: (m==2||m==3?std::vector<unsigned>{opt,opt|64,opt|128,opt|512,opt|64|128|512}:std::vector<unsigned>{opt}))for(int hz:{40,80,1000,4000,10000})for(double in:{.01,.1,1.,2.,4.,8.,16.,24.,32.,48.,64.,96.,128.}){run(0,1,trial,hz,in,base,1);run(0,1,trial,hz,in,base,0);}
 if(p==0)for(int hz:{40,60,80,95,120,160,250,500,1000,2000,4000,8000,12000})for(int k=0;k<=10;++k)for(double in:{.1,8.,32.}){auto c=base;c[6]=k/10.;run(0,1,opt,hz,in,c,0);run(0,1,opt,hz,in,base,0,k/10.);}
}
