#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <cstdlib>
int main(int argc,char**argv){
 int id=argc>1?atoi(argv[1]):0;int models[]={0,0,1,2,3,4,5,6,7,8,8,8,8,8,9};int fifty=id==0;
 constexpr int fs=48000,n=4800;constexpr double tau=6.283185307179586;
 std::cout<<std::setprecision(10)<<"model,load,hz,input,volume,pre_rms,pi_input_rms,pi_diff_rms,pi_thd,out_fund_v,out_thd,watts,supply,screen,finite,h2,h3,h4,h5\n";
 for(int load:{0,1})for(int hz:{100,1000})for(double drive:{.025,.1,.4,.775})for(int vol=0;vol<=20;++vol){
 uhg::Engine e;auto& c=e.controls;c.linkPower=id<2;c.power=static_cast<uhg::PowerModel>(models[id]);c.ac50Hundred=id==10;c.ac50Modern=id==11;c.ac50ValveRect=id==12;c.ac50Paraphase=id==13;c.preamp=uhg::PreampModel::BritishGold;c.vintage.enabled=true;c.vintage.fifty=fifty;c.vintage.bright=0;c.vintage.masterBypass=true;c.ppimv=false;c.gain=0.;c.joseGain2=vol/20.;c.master=1.;c.bass=c.mid=c.treble=c.presence=.5;c.benchResistive=load;
 e.prepare(fs);
 for(int i=0;i<fs;++i)e.process(drive*sin(tau*hz*i/fs)/5.493063);
 double re[2][11]={},im[2][11]={},ss=0,sum=0,power=0,pre=0,pi=0,pid=0;bool finite=true;
 for(int i=0;i<n;++i){double ph=tau*hz*i/fs,y=e.process(drive*sin(ph)/5.493063),v=e.fb,d=e.auditPiA-e.auditPiB;finite=finite&&std::isfinite(v)&&std::isfinite(y)&&std::isfinite(d);power+=v*e.coilI;ss+=v*v;sum+=v;pre+=e.auditPreampVolts*e.auditPreampVolts;pi+=e.auditPiInput*e.auditPiInput;pid+=d*d;for(int h=1;h<=10;++h){re[0][h]+=v*cos(h*ph);im[0][h]+=v*sin(h*ph);re[1][h]+=d*cos(h*ph);im[1][h]+=d*sin(h*ph);}}
 double f[2],thd[2];for(int j=0;j<2;++j){f[j]=2*hypot(re[j][1],im[j][1])/n;double harm=0;for(int h=2;h<=10;++h)harm+=re[j][h]*re[j][h]+im[j][h]*im[j][h];thd[j]=2*sqrt(harm)/n/std::max(1e-15,f[j]);}
 std::cout<<id<<','<<load<<','<<hz<<','<<drive<<','<<vol*.5<<','<<sqrt(pre/n)<<','<<sqrt(pi/n)<<','<<sqrt(pid/n)<<','<<thd[1]<<','<<f[0]<<','<<thd[0]<<','<<(load?(ss/n-sum*sum/n/n)/e.circuit.load:power/n)<<','<<e.supply<<','<<e.screen<<','<<finite;for(int h=2;h<=5;++h)std::cout<<','<<2*hypot(re[0][h],im[0][h])/n/std::max(1e-15,f[0]);std::cout<<'\n';
 }}
