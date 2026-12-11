#define UHG_ISOLATION
#include <Amp.h>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <vector>
#include <algorithm>
using namespace uhg;
constexpr double pi=3.141592653589793;
constexpr int fs=48000,N=fs/10;
struct S {double rms=0,peak=0,dc=0;std::vector<double> y;};
struct R {S pre,out;double supply=0,driver=0;unsigned long long exhausted=0;bool finite=true;};
double input(double t,int hz,double amp){if(hz==0)return amp*.5*(sin(2*pi*110*t)+sin(2*pi*400*t+.5)+sin(2*pi*1000*t+1.1)+sin(2*pi*2000*t+2.0));return amp*sin(2*pi*hz*t);}
void stats(S& s){double q=0,m=0;for(double v:s.y){m+=v;q+=v*v;}s.dc=m/s.y.size();s.rms=sqrt(std::max(0.,q/s.y.size()-s.dc*s.dc));for(double v:s.y)s.peak=std::max(s.peak,std::abs(v-s.dc));}
R run(int character,int boost,int smooth,int cold,int era,double gain,double master,int hz,double amp){
 Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=boost==2?3:boost;c.joseExtraStage=boost==1;c.joseAdd=cold;c.joseEra=static_cast<JoseEra>(era);c.joseSAT=true;c.kongTight=true;c.kongSmooth=smooth;c.kongLowHT=character==1;c.kongCrunch=character==2;c.gain=gain;c.joseGain2=.7;c.brightMode=c.kongBright2=10;c.kongTrim=.67;c.bass=c.mid=c.treble=c.presence=.5;c.master=master;c.linkPower=true;c.marshallModern=true;c.modernNfb=.75;c.resonance=c.modernResonance=.7;c.modernPresenceC=100e-9;c.modernResonanceC=4.7e-9;c.modernDeep=false;c.autoTube=false;c.tube=Tube::EL34;e.oversampling=1;e.prepare(fs);
 for(int n=0;n<fs/3;++n)e.process(0.);
 R r;r.pre.y.reserve(N);r.out.y.reserve(N);
 for(int n=0;n<5*N;++n){double x=input(double(n)/fs,hz,amp)/5.493063;double y=e.process(x),p=e.auditPreampVolts;if(!std::isfinite(p)||!std::isfinite(y)){r.finite=false;p=y=0.;}if(n>=4*N){r.pre.y.push_back(p);r.out.y.push_back(y);r.supply+=e.supply/N;r.driver+=e.preamp.hbeDriverRail/N;}}
 r.exhausted=e.auditFeedbackExhausted;stats(r.pre);stats(r.out);return r;
}
double mag(const S& s,int hz){double a=0,b=0;for(int i=0;i<N;++i){double phase=2*pi*hz*i/fs;a+=(s.y[i]-s.dc)*cos(phase);b+=(s.y[i]-s.dc)*sin(phase);}return sqrt(2.)*hypot(a,b)/N;}
double db(double x){return 20*log10(std::max(1e-15,x));}
double taper(double m){return expm1(4.394449154672439*m)/80.;}
double inv(double p){return std::clamp(log1p(80.*std::max(0.,p))/4.394449154672439,0.,1.);}
void spectrum(const S& s,int hz){double f=mag(s,hz),ss=0;std::cout<<','<<s.rms<<','<<s.peak<<','<<s.dc<<','<<f;for(int h=2;h<=20;++h){double v=h*hz<fs/2?mag(s,h*hz):-1.;if(v>=0)ss+=v*v;std::cout<<','<<v;}std::cout<<','<<sqrt(ss)/std::max(1e-15,f)<<','<<(f>0?db(f): -300.);}
int main(int argc,char**argv){int character=atoi(argv[1]),boost=atoi(argv[2]),smooth=atoi(argv[3]),cold=atoi(argv[4]);std::cout<<std::setprecision(12)<<"character,boost,smooth,cold,era,gain1,gain2,master,match_target_vrms,match_actual_vrms,match_error_db,match_status,input_peak,hz,supply,driver_rail,finite,feedback_exhausted";for(auto node:{"pre","out"}){std::cout<<','<<node<<"_rms,"<<node<<"_peak,"<<node<<"_dc,"<<node<<"_H1";for(int h=2;h<=20;++h)std::cout<<','<<node<<"_H"<<h;std::cout<<','<<node<<"_THD,"<<node<<"_H1_dB";}std::cout<<'\n';
 for(int gi=0;gi<=10;++gi){double g=gi/10.;R ref=run(character,boost,smooth,cold,0,g,.25,0,.2);double target=ref.pre.rms;
 for(int era=0;era<5;++era){double m=.25;R cal=era==0?ref:run(character,boost,smooth,cold,era,g,m,0,.2);std::string status="matched";
 if(target<1e-8)status="silent_reference";else if(era!=0){double best=std::abs(db(cal.pre.rms/target));double bm=m;R bc=cal;
 for(int k=0;k<6&&best>.025;++k){double proposed=inv(taper(m)*target/std::max(1e-15,cal.pre.rms));if(std::abs(proposed-m)<1e-9)break;m=proposed;cal=run(character,boost,smooth,cold,era,g,m,0,.2);double er=std::abs(db(cal.pre.rms/target));if(er<best){best=er;bm=m;bc=cal;}}
 m=bm;cal=bc;if(best>.05)status=m>=.999999?"master_ceiling":"unmatched";}
 double err=target>=1e-8?db(cal.pre.rms/target):0.;
 std::cerr<<"MATCH "<<character<<' '<<boost<<' '<<smooth<<' '<<cold<<' '<<era<<' '<<gi<<' '<<m<<' '<<target<<' '<<cal.pre.rms<<' '<<err<<' '<<status<<'\n';
 for(double amp:{.02,.2,.8})for(int hz:{80,100,200,400,700,1000,2000,4000,6000,8000}){if(amp!=.2&&hz!=100&&hz!=1000)continue;R r=run(character,boost,smooth,cold,era,g,m,hz,amp);std::cout<<character<<','<<boost<<','<<smooth<<','<<cold<<','<<era<<','<<g<<",0.7,"<<m<<','<<target<<','<<cal.pre.rms<<','<<err<<','<<status<<','<<amp<<','<<hz<<','<<r.supply<<','<<r.driver<<','<<r.finite<<','<<r.exhausted;spectrum(r.pre,hz);spectrum(r.out,hz);std::cout<<'\n';}
 }}
}
