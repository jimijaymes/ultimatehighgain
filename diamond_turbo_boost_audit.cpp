#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdlib>
int main(int argc,char** argv){
 if(argc!=2)return 2;
 const int variant=std::atoi(argv[1]);if(variant<0||variant>7)return 2;
 const double rp[]={220000.,220000.,220000.,150000.,150000.,100000.,100000.,100000.};
 const double ck[]={25e-6,100e-9,680e-9,100e-9,680e-9,100e-9,680e-9,25e-6};
 constexpr int fs=48000,n=4800;constexpr double tau=6.283185307179586;
 bool ok=true;std::cout<<std::setprecision(9)<<"variant,plate,bypass,turbo,gain1,gain2,hz,input,pre_rms,pre_fund,pre_thd,pre_h2,pre_h3,pre_h4,pre_h5,stage2_grid_rms,stage2_plate_dc,stage2_plate_rms,stage2_cathode_dc,stage3_grid_rms,stage4_grid_rms,out_fund,out_thd,finite\n";
 auto run=[&](int turbo,double g1,double g2,int hz,double drive){
 uhg::Engine e;auto& c=e.controls;c.preamp=uhg::PreampModel::BritishDiamond;c.ac50.architecture=2;c.ac50.trialDiamondDrive=true;c.ac50.trialTurboBoost=true;c.ac50.trialDiamondV1=true;c.ac50.trialStage2Plate=rp[variant];c.ac50.trialStage2Bypass=ck[variant];c.ac50.saturate=true;c.ac50.turbo=turbo;c.ac50.masterBypass=false;c.gain=g1;c.joseGain2=g2;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.linkPower=false;c.power=uhg::PowerModel::BritishDiamond50;c.ac50Modern=true;c.benchResistive=true;e.prepare(fs);
 for(int i=0;i<24000;++i)e.process(drive*sin(tau*hz*i/fs)/5.493063);
 double sum[7]{},ss[7]{},re[2][6]{},im[2][6]{};bool finite=true;
 for(int i=0;i<n;++i){double ph=tau*hz*i/fs,y=e.process(drive*sin(ph)/5.493063);double x[]={e.auditPreampVolts,e.fb,e.ac50Preamp.links[0].gridHistory,e.ac50Preamp.s[1].plate,e.ac50Preamp.s[1].cath,e.ac50Preamp.links[1].gridHistory,e.ac50Preamp.links[2].gridHistory};finite=finite&&std::isfinite(y);for(int j=0;j<7;++j){finite=finite&&std::isfinite(x[j]);sum[j]+=x[j];ss[j]+=x[j]*x[j];if(j<2)for(int h=1;h<=5;++h)if(h*hz<fs/2){re[j][h]+=x[j]*cos(h*ph);im[j][h]+=x[j]*sin(h*ph);}}}
 double f[2],thd[2];for(int j=0;j<2;++j){f[j]=hypot(re[j][1],im[j][1]);double h=0;for(int k=2;k<=5;++k)h+=re[j][k]*re[j][k]+im[j][k]*im[j][k];thd[j]=sqrt(h)/std::max(1e-15,f[j]);}
 auto rms=[&](int j){return sqrt(std::max(0.,ss[j]/n-sum[j]*sum[j]/n/n));};ok=ok&&finite;
 std::cout<<variant<<','<<rp[variant]<<','<<ck[variant]<<','<<turbo<<','<<g1<<','<<g2<<','<<hz<<','<<drive<<','<<rms(0)<<','<<2*f[0]/n<<','<<thd[0];for(int h=2;h<=5;++h)std::cout<<','<<hypot(re[0][h],im[0][h])/std::max(1e-15,f[0]);std::cout<<','<<rms(2)<<','<<sum[3]/n<<','<<rms(3)<<','<<sum[4]/n<<','<<rms(5)<<','<<rms(6)<<','<<2*f[1]/n<<','<<thd[1]<<','<<finite<<'\n';
 };
 for(int turbo:{0,1}){
 for(double g1:{.1,.2,.3,.4,.5,.7,1.})for(double g2:{.1,.2,.3,.4,.5,.7,1.})for(double drive:{.025,.1})run(turbo,g1,g2,1000,drive);
 for(double g:{.3,.7})for(double drive:{.002,.1})for(int hz:{100,200,500,1000,2000,4000,8000})run(turbo,g,g,hz,drive);
 }
 return ok?0:1;
}
