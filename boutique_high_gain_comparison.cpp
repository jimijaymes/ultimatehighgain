#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <cmath>
#include <array>
int main(){
 constexpr int fs=48000,n=4800;constexpr double tau=6.283185307179586;
 std::cout<<std::setprecision(9)<<"model,power,gain,drive,hz,pre_rms,pre_fund,pre_thd,pre_h2,pre_h3,pre_h4,pre_h5,out_rms,out_fund,out_thd,out_h2,out_h3,out_h4,out_h5,watts,cpu_us,finite\n";
 bool good=true;
 for(int id:{2,4})for(int power:{0,1,2})for(double gain:{.3,.5,.7,1.})for(double drive:{.002,.025,.1,.4})for(int hz:{100,200,500,1000,2000,4000,8000}){
 uhg::Engine e;auto& c=e.controls;c.preamp=uhg::PreampModel::BritishDiamond;c.ac50.architecture=id;c.ac50.masterBypass=false;c.gain=gain;c.joseGain2=id==2?gain:0.;c.ac50.strayLevel=gain;c.ac50.strayEdge=.5;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.linkPower=false;c.power=power==2?uhg::PowerModel::Boutique:uhg::PowerModel::BritishDiamond50;c.ac50Modern=power==1;c.benchResistive=true;c.ac50CutEnabled=false;e.prepare(fs);
 for(int i=0;i<24000;++i)e.process(drive*sin(tau*hz*i/fs)/5.493063);
 double re[2][6]{},im[2][6]{},sum[2]{},ss[2]{};bool finite=true;auto start=std::chrono::steady_clock::now();
 for(int i=0;i<n;++i){double ph=tau*hz*i/fs,y=e.process(drive*sin(ph)/5.493063);double x[]={e.auditPreampVolts,e.fb};finite=finite&&std::isfinite(y)&&std::isfinite(x[0])&&std::isfinite(x[1]);for(int j=0;j<2;++j){sum[j]+=x[j];ss[j]+=x[j]*x[j];for(int h=1;h<=5;++h){if(h*hz>=fs/2)continue;re[j][h]+=x[j]*cos(h*ph);im[j][h]+=x[j]*sin(h*ph);}}}
 auto end=std::chrono::steady_clock::now();good=good&&finite;
 std::cout<<id<<','<<power<<','<<gain<<','<<drive<<','<<hz;
 for(int j=0;j<2;++j){double f=hypot(re[j][1],im[j][1]),harm=0;for(int h=2;h<=5;++h)harm+=re[j][h]*re[j][h]+im[j][h]*im[j][h];std::cout<<','<<sqrt(std::max(0.,ss[j]/n-sum[j]*sum[j]/n/n))<<','<<2*f/n<<','<<sqrt(harm)/std::max(1e-15,f);for(int h=2;h<=5;++h)std::cout<<','<<hypot(re[j][h],im[j][h])/std::max(1e-15,f);}
 std::cout<<','<<(ss[1]/n-sum[1]*sum[1]/n/n)/e.circuit.load<<','<<std::chrono::duration<double,std::micro>(end-start).count()/n<<','<<finite<<'\n';
 }
 return good?0:1;
}
