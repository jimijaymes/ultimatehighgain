#define UHG_ISOLATION 1
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <numeric>
#include <vector>
using namespace uhg;
struct Case{Controls c;const char* name;};
int main(int argc,char**argv){
 std::vector<Case> cases;auto add=[&](Controls c,const char*n){c.eco=false;c.light=false;c.brightMode=8;c.joseEra=static_cast<JoseEra>(0);cases.push_back({c,n});};
 Controls c;c.preamp=PreampModel::Marshall;add(c,"JCM800");c.marshallLow=true;add(c,"JCM800_low");c.marshallLow=false;c.preamp=PreampModel::Jose;
 for(auto a:{JoseArchitecture::Classic,JoseArchitecture::JosePostEQ,JoseArchitecture::Molecular,JoseArchitecture::Snorkler})for(bool extra:{false,true}){c.joseArchitecture=a;c.joseAdd=extra;add(c,"Jose");}
 c.joseArchitecture=JoseArchitecture::HBE;for(int stage:{-1,0,1})for(bool cold:{false,true}){c.joseStageMode=stage;c.joseAdd=cold;add(c,"HBE");}
 c=Controls{};c.preamp=PreampModel::Peavey5150;add(c,"5150");c.preamp=PreampModel::DualRectifier;for(int v=0;v<12;++v){c.rectoVoice=static_cast<RectoVoice>(v);add(c,"Rectifier");}
 c=Controls{};c.preamp=PreampModel::VHT;add(c,"Pittbull");c.preamp=PreampModel::EVH5150III;for(int v=0;v<5;++v){c.evhVoice=static_cast<EVHVoice>(v);add(c,"EVH");}
 c=Controls{};c.preamp=PreampModel::AC50;for(int a=0;a<3;++a)for(int sat=0;sat<3;++sat)for(bool modern:{false,true}){c.ac50.architecture=a;c.ac50.saturate=sat!=0;c.ac50.turbo=sat==2;c.ac50Modern=modern;add(c,"AC50");}
 int id=argc>1?std::atoi(argv[1]):0;if(id<0||id>=int(cases.size()))return 2;auto base=cases[id].c;
 constexpr int fs=48000;constexpr double tau=6.283185307179586,cal=5.493063;
 std::cout<<std::setprecision(10)<<"case,name,preamp,power,arch,stage,extra,low,recto,evh,ac50_arch,ac50_sat,ac50_turbo,ac50_modern,mode,input_rms_v,gain,gain2,master,hz,output_rms,output_peak,fund_rms,thd,dc,pi_input_rms,pi_input_peak,supply,screen,bias,cathode,nonfinite,feedback_exhausted,ns_sample,h2,h3,h4,h5,h6,h7,h8,h9,h10\n";
 auto run=[&](int mode,double volts,int g,int g2,int m,int hz){
 Engine e;e.controls=base;e.controls.gain=g/10.;e.controls.joseGain2=g2/10.;e.controls.master=m/10.;e.controls.powerOnly=mode>=2;e.controls.inverterOnly=mode==3;e.controls.benchDirect=mode>=2;e.prepare(fs);
 int period=fs/std::gcd(fs,hz),n=period*std::max(1,fs/(10*period));double amp=volts*std::sqrt(2.)/cal;auto sample=[&](int i){double x=amp*std::sin(tau*hz*i/fs);return mode==0?e.processPreampOnly(x):e.process(x);};
 for(int i=0;i<fs/4;++i)sample(i);double ss=0,pk=0,dc=0,piSS=0,piPk=0,re[11]={},im[11]={};int bad=0;auto before=e.auditFeedbackExhausted;auto t=std::chrono::steady_clock::now();
 for(int i=0;i<n;++i){double y=sample(i+fs/4);if(!std::isfinite(y)){++bad;continue;}ss+=y*y;pk=std::max(pk,std::abs(y));dc+=y;double p=e.auditPiInput;piSS+=p*p;piPk=std::max(piPk,std::abs(p));for(int h=1;h<=10&&h*hz<fs/2;++h){double ph=tau*hz*(i+fs/4)/fs*h;re[h]+=y*std::cos(ph);im[h]+=y*std::sin(ph);}}
 double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/n,f=std::hypot(re[1],im[1]),hs=0;for(int h=2;h<=10;++h)hs+=re[h]*re[h]+im[h]*im[h];
 std::cout<<id<<','<<cases[id].name<<','<<int(base.preamp)<<','<<int(e.selectedPower())<<','<<int(base.joseArchitecture)<<','<<base.joseStageMode<<','<<base.joseAdd<<','<<base.marshallLow<<','<<int(base.rectoVoice)<<','<<int(base.evhVoice)<<','<<base.ac50.architecture<<','<<base.ac50.saturate<<','<<base.ac50.turbo<<','<<base.ac50Modern<<','<<mode<<','<<volts<<','<<g<<','<<g2<<','<<m<<','<<hz<<','<<std::sqrt(ss/n)<<','<<pk<<','<<std::sqrt(2.)*f/n<<','<<std::sqrt(hs)/std::max(f,1e-15)<<','<<dc/n<<','<<std::sqrt(piSS/n)<<','<<piPk<<','<<e.supply<<','<<e.screen<<','<<e.bias<<','<<e.cathodeV<<','<<bad<<','<<e.auditFeedbackExhausted-before<<','<<ns;for(int h=2;h<=10;++h){std::cout<<',';if(h*hz<fs/2&&f>1e-15)std::cout<<std::hypot(re[h],im[h])/f;}std::cout<<'\n';
 };
 for(double v:{.03,.1,.2,.3})for(int g=0;g<=10;++g){run(0,v,g,5,10,1000);for(int m=0;m<=10;++m)run(1,v,g,5,m,1000);}
 for(double v:{.03,.1,.2,.3})for(int hz:{40,80,100,200,400,800,1000,2000,4000,8000,12000,16000,20000})for(int g:{2,5,10}){run(0,v,g,5,10,hz);for(int m:{2,5,10})run(1,v,g,5,m,hz);}
 if(base.preamp==PreampModel::Jose||base.preamp==PreampModel::AC50)for(double v:{.1,.2,.3})for(int g:{2,5,10})for(int g2=0;g2<=10;++g2){run(0,v,g,g2,10,1000);for(int m:{2,10})run(1,v,g,g2,m,1000);}
 for(double v:{.03,.1,.2,.3,1.,2.,5.,10.,20.,40.})for(int hz:{40,80,100,200,400,800,1000,2000,4000,8000,12000,16000,20000})for(int mode:{2,3})run(mode,v,10,10,10,hz);
}
