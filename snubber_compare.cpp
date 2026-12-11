#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
using namespace uhg;
#ifndef UHG_RATE
#define UHG_RATE 96000
#endif
#ifndef UHG_BRIGHT2
#define UHG_BRIGHT2 0
#endif
constexpr double rate=UHG_RATE,pi=3.141592653589793;
void setup(Engine& e,int m,double g,double master){
 e.oversampling=1;e.prepare(rate);auto& c=e.controls;
 c.preamp=(m==0||m==4||m==5||m==6)?PreampModel::Jose:m==1?PreampModel::Marshall:m==2?PreampModel::DualRectifier:PreampModel::AC50;
 c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=JoseEra::Open;c.joseExtraStage=false;c.joseStageMode=0;c.joseAdd=false;c.kongSlope=0;c.kongBright2=UHG_BRIGHT2;c.kongSmooth=1;c.brightMode=10;c.kongLowHT=(m==4||m==6);c.kongTight=(m==0||m==4);c.ac50.architecture=2;c.rectoVoice=RectoVoice::EarlyRed;c.gain=g;c.joseGain2=g;c.master=master;c.bass=c.mid=c.treble=.5;
 c.linkPower=false;c.power=PowerModel::Marshall;c.marshallModern=true;c.autoTube=false;c.tube=Tube::EL34;c.modernResonanceC=100e-9;
}
double mag(const std::vector<double>& x,double f){double a=0,b=0;for(size_t i=0;i<x.size();++i){double p=2*pi*f*i/rate;a+=x[i]*sin(p);b+=x[i]*cos(p);}return sqrt(2*(a*a+b*b))/x.size();}
double rms(const std::vector<double>& x){double a=0,b=0;for(double v:x){a+=v*v;b+=v;}return sqrt(std::max(0.,a/x.size()-pow(b/x.size(),2)));}
void metrics(const std::vector<double>& x,double f,bool two){double fund=mag(x,f),r=rms(x),pk=0;for(double v:x)pk=std::max(pk,std::abs(v));std::cout<<","<<r<<","<<pk<<","<<fund<<","<<sqrt(std::max(0.,r*r-fund*fund))/std::max(fund,1e-15);for(int h=2;h<=20;++h)std::cout<<","<<20*log10(std::max(1e-15,mag(x,h*f))/std::max(fund,1e-15));std::cout<<","<<(two?mag(x,1300):0)<<","<<(two?mag(x,1700):0);}
int main(int argc,char**argv){int m=atoi(argv[1]);std::cout<<std::setprecision(10)<<"model,gain,master,input_peak_v,hz,two,match,scale";for(auto p:{"pre","out"}){for(auto k:{"rms","peak","fund","residual"})std::cout<<","<<p<<"_"<<k;for(int h=2;h<=20;++h)std::cout<<","<<p<<"_H"<<h<<"dBc";std::cout<<","<<p<<"_imd1300,"<<p<<"_imd1700";}std::cout<<"\n";
 for(double g:{.7})for(double master:{.4})for(double v:{.02,.2,.8})for(double f:{100.,400.,700.,1000.,2000.,4000.})for(int two=0;two<=(f==700);++two){
 Engine pre;setup(pre,m,g,master);std::vector<double> all,steady;for(int n=0;n<int(rate*.3);++n){double x=v/5.493063*(sin(2*pi*f*n/rate)+(two?sin(2*pi*1000*n/rate):0))/(two?2:1);double y=pre.step(x,false,true);all.push_back(y);if(n>=int(rate*.2))steady.push_back(y);}
 for(double target:{0.,.5,2.,8.}){Engine power;setup(power,0,g,master);power.controls.powerOnly=true;double scale=target?target/std::max(rms(steady),1e-12):1.;std::vector<double> out;for(size_t n=0;n<all.size();++n){double y=power.step(all[n]*scale,true,false);if(n>=int(rate*.2))out.push_back(y);}std::cout<<m<<","<<g<<","<<master<<","<<v<<","<<f<<","<<two<<","<<target<<","<<scale;metrics(steady,f,two);metrics(out,f,two);std::cout<<"\n";}
 }}
