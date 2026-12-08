#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdlib>
using namespace uhg;
constexpr int fs=96000,N=9600,W=28800;
constexpr double tau=6.283185307179586;
double tone(const std::vector<double>& y,int f){double a=0,b=0;for(size_t n=0;n<y.size();++n){double t=tau*f*n/fs;a+=y[n]*cos(t);b+=y[n]*sin(t);}return sqrt(2*(a*a+b*b))/y.size();}
double rms(const std::vector<double>& y){double a=0,b=0;for(double v:y){a+=v;b+=v*v;}return sqrt(std::max(0.,b/y.size()-pow(a/y.size(),2)));}
int main(int argc,char**argv){
 int model=atoi(argv[1]),di=atoi(argv[2]);double damping=di*.25;
 std::cout<<std::setprecision(10)<<"type,model,damping,presence,input_vrms,hz,out_rms,peak,fundamental,thd_pct,thdn_pct,h5plus_pct,imd_pct,attack_rms,body_rms,tail10_rms,tail50_rms,recovery,feedback_calls,exhausted,nonfinite,bias,rail,screen,harmonics_rms\n";
 for(double p:{0.,.25,.5,.75,1.})for(double v:{.1,2.,8.,24.})for(int sig:{40,80,100,200,500,1000,2000,4000,6000,-1,-2,-3}){
 Engine e;auto& c=e.controls;c.linkPower=false;c.powerOnly=true;c.benchDirect=true;c.benchResistive=false;c.power=model==2?PowerModel::EVH:PowerModel::AC50;c.ac50Modern=model==0;c.ac50Damping=damping;c.presence=p;c.resonance=0.;c.eco=false;e.prepare(fs);
 int bad=0;double pk=0;auto tick=[&](double x){double y=e.step(x,true);if(!std::isfinite(y)||!std::isfinite(e.fb)||!std::isfinite(e.supply)||!std::isfinite(e.screen)){++bad;return 0.;}return y;};
 auto input=[&](int n){double t=double(n)/fs;if(sig>0)return v*sqrt(2.)*sin(tau*sig*t);if(sig==-1)return v*(sin(tau*200*t)+sin(tau*230*t));if(sig==-2)return v*(sin(tau*4000*t)+sin(tau*4300*t));return 0.;};
 std::vector<double> y(N),h;double fund=0,thd=0,thdn=0,hi=0,imd=0,attack=0,body=0,tail10=0,tail50=0,recovery=0;
 if(sig!=-3){for(int n=0;n<W;++n)tick(input(n));for(int n=0;n<N;++n){y[n]=tick(input(n+W));pk=std::max(pk,std::abs(y[n]));}
 if(sig>0){fund=tone(y,sig);for(int k=1;k<=40&&k*sig<=20000;++k){double a=tone(y,k*sig);h.push_back(a);if(k>=2)thd+=a*a;if(k>=5)hi+=a*a;}thd=100*sqrt(thd)/std::max(1e-20,fund);hi=100*sqrt(hi)/std::max(1e-20,fund);thdn=100*sqrt(std::max(0.,pow(rms(y),2)-fund*fund))/std::max(1e-20,fund);}
 else{int a=sig==-1?200:4000,b=sig==-1?230:4300;fund=hypot(tone(y,a),tone(y,b));for(int f:{b-a,2*a-b,2*b-a,2*(b-a),a+b,3*a-2*b,3*b-2*a}){double q=tone(y,f);h.push_back(q);imd+=q*q;}imd=100*sqrt(imd)/std::max(1e-20,fund);}
 }else{for(int n=0;n<W;++n)tick(.1*sqrt(2.)*sin(tau*1000*n/fs));std::vector<double> pre(N),post(N),a(960),b(4800),t1(960),t2(3840);for(int n=0;n<N;++n)pre[n]=tick(.1*sqrt(2.)*sin(tau*1000*n/fs));for(int n=0;n<N;++n){y[n]=tick(v*sqrt(2.)*sin(tau*100*n/fs));if(n<960)a[n]=y[n];if(n>=4800)b[n-4800]=y[n];pk=std::max(pk,std::abs(y[n]));}for(int n=0;n<4800;++n){double q=tick(0);if(n<960)t1[n]=q;else t2[n-960]=q;}for(int n=0;n<N;++n)post[n]=tick(.1*sqrt(2.)*sin(tau*1000*n/fs));attack=rms(a);body=rms(b);tail10=rms(t1);tail50=rms(t2);recovery=tone(post,1000)/std::max(1e-20,tone(pre,1000));}
 std::cout<<(sig>0?"sine":sig==-3?"burst":"imd")<<','<<model<<','<<damping<<','<<p<<','<<v<<','<<sig<<','<<rms(y)<<','<<pk<<','<<fund<<','<<thd<<','<<thdn<<','<<hi<<','<<imd<<','<<attack<<','<<body<<','<<tail10<<','<<tail50<<','<<recovery<<','<<e.auditFeedbackCalls<<','<<e.auditFeedbackExhausted<<','<<bad<<','<<e.bias<<','<<e.supply<<','<<e.screen<<',';for(double q:h)std::cout<<q<<';';std::cout<<std::endl;
 }
}