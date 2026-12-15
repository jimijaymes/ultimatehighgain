#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <chrono>
int main(){
 constexpr int fs=48000,n=4800;constexpr double tau=6.283185307179586;
 std::cout<<std::setprecision(9)<<"revision,turbo,early,final,gain1,gain2,hz,drive,pre_rms,pre_fund,pre_thd,pre_h2,pre_h3,pre_h4,pre_h5,stage3_grid_rms,stage4_grid_rms,out_fund,out_thd,watts,cpu_us,finite\n";
 bool ok=true;
 auto run=[&](int rev,int turbo,int early,int final,double g1,double g2,int hz,double drive){
 uhg::Engine e;auto& c=e.controls;c.preamp=uhg::PreampModel::BritishDiamond;c.ac50.architecture=2;c.ac50.trialDiamondDrive=rev;c.ac50.trialDiamondV1=rev;c.ac50.saturate=true;c.ac50.turbo=turbo;c.ac50.tight=early;c.ac50.finalTightMode=final;c.ac50.masterBypass=false;c.gain=g1;c.joseGain2=g2;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.linkPower=false;c.power=uhg::PowerModel::BritishDiamond50;c.ac50Modern=true;c.benchResistive=true;e.prepare(fs);
 for(int i=0;i<24000;++i)e.process(drive*sin(tau*hz*i/fs)/5.493063);
 double re[2][6]{},im[2][6]{},ss[4]{},sum[4]{};bool finite=true;
 auto begin=std::chrono::steady_clock::now();
 for(int i=0;i<n;++i){double ph=tau*hz*i/fs,y=e.process(drive*sin(ph)/5.493063);double a[]={e.auditPreampVolts,e.fb,e.ac50Preamp.links[1].gridHistory,e.ac50Preamp.links[2].gridHistory};finite=finite&&std::isfinite(y);for(int j=0;j<4;++j){finite=finite&&std::isfinite(a[j]);ss[j]+=a[j]*a[j];sum[j]+=a[j];if(j<2)for(int h=1;h<=5;++h)if(h*hz<fs/2){re[j][h]+=a[j]*cos(h*ph);im[j][h]+=a[j]*sin(h*ph);}}}
 auto end=std::chrono::steady_clock::now();
 double f[2]{},thd[2]{};for(int j=0;j<2;++j){f[j]=hypot(re[j][1],im[j][1]);double h=0;for(int k=2;k<=5;++k)h+=re[j][k]*re[j][k]+im[j][k]*im[j][k];thd[j]=sqrt(h)/std::max(1e-15,f[j]);}
 auto rms=[&](int j){return sqrt(std::max(0.,ss[j]/n-sum[j]*sum[j]/n/n));};
 ok=ok&&finite;
 std::cout<<rev<<','<<turbo<<','<<early<<','<<final<<','<<g1<<','<<g2<<','<<hz<<','<<drive<<','<<rms(0)<<','<<2*f[0]/n<<','<<thd[0];for(int h=2;h<=5;++h)std::cout<<','<<hypot(re[0][h],im[0][h])/std::max(1e-15,f[0]);std::cout<<','<<rms(2)<<','<<rms(3)<<','<<2*f[1]/n<<','<<thd[1]<<','<<rms(1)*rms(1)/e.circuit.load<<','<<std::chrono::duration<double,std::micro>(end-begin).count()/n<<','<<finite<<'\n';
 };
 for(int rev:{0,1})for(int turbo:{0,1}){
 for(double g:{.3,.5,.7,1.})for(double drive:{.002,.025,.1,.4})for(int hz:{100,200,500,1000,2000,4000,8000})run(rev,turbo,0,0,g,g,hz,drive);
 for(int early:{0,1,2,3})for(int final:{0,1,2,3})if(early||final)run(rev,turbo,early,final,.7,.7,1000,.1);
 for(double g2:{.2,.4,.6,.8,1.})run(rev,turbo,0,0,.7,g2,1000,.1);
 }
 return ok?0:1;
}
