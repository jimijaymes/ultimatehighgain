#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <cmath>
using namespace uhg;
int main(int argc,char**argv){
 int model=argc>1?std::atoi(argv[1]):0;
 std::cout<<std::setprecision(12)<<"model,cold,gain,drive,hz,master,rms,peak,fund,thd";
 for(int h=2;h<=20;h++)std::cout<<",H"<<h<<"dBc";std::cout<<"\n";
 for(int cold=0;cold<(model==0?2:1);cold++)for(double gain:{.3,.6,1.})for(double drive:{.0035,.035,.14})for(double hz:{100.,400.,1000.,2000.})for(double master:{.1,.2,.3,.35,.4,.45,.5,.6,.7,.8,.9,1.}){
 Engine e;e.oversampling=1;e.prepare(96000);auto &c=e.controls;c.preamp=model==0?PreampModel::Jose:model==1?PreampModel::Marshall:PreampModel::AC50;c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=JoseEra::Open;c.joseExtraStage=false;c.joseStageMode=0;c.joseAdd=cold;c.ac50.architecture=2;c.gain=gain;c.joseGain2=gain;c.master=master;c.bass=c.mid=c.treble=.5;c.brightMode=5;c.kongTrim=.6;c.kongBright2=0;
 double sq=0,dc=0,pk=0,si[21]{},co[21]{};constexpr int N=9600;
 for(int n=0;n<28800;n++){double ph=6.283185307179586*hz*n/96000.;double y=e.processPreampOnly(drive*std::sin(ph));if(n<19200)continue;sq+=y*y;dc+=y;pk=std::max(pk,std::abs(y));for(int h=1;h<=20;h++){si[h]+=y*std::sin(h*ph);co[h]+=y*std::cos(h*ph);}}
 double rms=std::sqrt(std::max(0.,sq/N-std::pow(dc/N,2))),fund=std::sqrt(2*(si[1]*si[1]+co[1]*co[1]))/N;
 std::cout<<model<<","<<cold<<","<<gain<<","<<drive<<","<<hz<<","<<master<<","<<rms<<","<<pk<<","<<fund<<","<<std::sqrt(std::max(0.,rms*rms-fund*fund))/std::max(1e-15,fund);
 for(int h=2;h<=20;h++)std::cout<<","<<20*std::log10(std::max(1e-15,std::sqrt(2*(si[h]*si[h]+co[h]*co[h]))/N)/std::max(1e-15,fund));std::cout<<"\n";
 }}
