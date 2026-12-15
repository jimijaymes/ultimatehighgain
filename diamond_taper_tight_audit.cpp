#define UHG_ISOLATION
#include "Amp.h"
#include <cmath>
#include <iostream>
#include <iomanip>
#include <cstdlib>
int main(int argc,char** argv){
 if(argc!=3)return 2;const int taper=std::atoi(argv[1]),turboMode=std::atoi(argv[2]);if(taper<0||taper>1||turboMode<0||turboMode>1)return 2;
 constexpr int fs=48000,n=4800;constexpr double tau=6.283185307179586;
 bool ok=true;
 std::cout<<std::setprecision(9)<<"model,taper10,turbo,gain,level,edge,hz,input,pre_rms,pre_fund,pre_thd,stage2_grid,stage3_grid,stage4_grid,out_fund,out_thd,finite\n";
 auto run=[&](int model,int revision,int turbo,double gain,double level,double edge,int hz,double drive){
 uhg::Engine e;auto& c=e.controls;c.preamp=uhg::PreampModel::BritishDiamond;c.ac50.architecture=model;c.ac50.trialDiamondDrive=true;c.ac50.trialDiamondV1=true;c.ac50.trialDiamond10Pct=revision;c.ac50.tight=3;c.ac50.finalTightMode=3;c.ac50.turbo=turbo;c.ac50.saturate=true;c.gain=gain;c.joseGain2=model==2?level:0.;c.ac50.strayLevel=level;c.ac50.strayEdge=edge;c.ac50.masterBypass=false;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.linkPower=false;c.power=uhg::PowerModel::Boutique;c.benchResistive=true;e.prepare(fs);
 for(int i=0;i<24000;++i)e.process(drive*sin(tau*hz*i/fs)/5.493063);
 double sum[5]{},ss[5]{},re[2][6]{},im[2][6]{};bool finite=true;
 for(int i=0;i<n;++i){double ph=tau*hz*i/fs,y=e.process(drive*sin(ph)/5.493063);double x[]={e.auditPreampVolts,e.fb,e.ac50Preamp.links[0].gridHistory,e.ac50Preamp.links[1].gridHistory,e.ac50Preamp.links[2].gridHistory};finite=finite&&std::isfinite(y);for(int j=0;j<5;++j){finite=finite&&std::isfinite(x[j]);sum[j]+=x[j];ss[j]+=x[j]*x[j];if(j<2)for(int h=1;h<=5;++h)if(h*hz<fs/2){re[j][h]+=x[j]*cos(h*ph);im[j][h]+=x[j]*sin(h*ph);}}}
 double f[2],thd[2];for(int j=0;j<2;++j){f[j]=hypot(re[j][1],im[j][1]);double h=0;for(int k=2;k<=5;++k)h+=re[j][k]*re[j][k]+im[j][k]*im[j][k];thd[j]=sqrt(h)/std::max(1e-15,f[j]);}
 auto rms=[&](int j){return sqrt(std::max(0.,ss[j]/n-sum[j]*sum[j]/n/n));};ok=ok&&finite;
 std::cout<<model<<','<<revision<<','<<turbo<<','<<gain<<','<<level<<','<<edge<<','<<hz<<','<<drive<<','<<rms(0)<<','<<2*f[0]/n<<','<<thd[0]<<','<<rms(2)<<','<<rms(3)<<','<<rms(4)<<','<<2*f[1]/n<<','<<thd[1]<<','<<finite<<'\n';
 };
 for(double gain:{.1,.2,.3,.4,.5,.7,1.})for(double level:{.1,.2,.3,.4,.5,.7,1.})for(double drive:{.025,.1})run(2,taper,turboMode,gain,level,.5,1000,drive);
 for(double gain:{.3,.7,1.})for(int hz:{100,200,500,2000,4000,8000})for(double drive:{.002,.1})run(2,taper,turboMode,gain,gain,.5,hz,drive);
 return ok?0:1;
}
