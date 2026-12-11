#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <cmath>
using namespace uhg;
#ifndef UHG_RATE
#define UHG_RATE 96000
#endif
constexpr double fs=UHG_RATE, pi=3.141592653589793;
double mag(const std::vector<double>& x,double f){double a=0,b=0;for(size_t i=0;i<x.size();++i){double p=2*pi*f*i/fs;a+=x[i]*sin(p);b+=x[i]*cos(p);}return sqrt(2*(a*a+b*b))/x.size();}
int main(int argc,char**argv){int bright=atoi(argv[1]),chupa=atoi(argv[2]);std::cout<<std::setprecision(10)<<"chupa,tight,bright1,gain,input_peak_v,hz,two,rms,fund,THD,H2,H3,H5,H7,IMD1300,IMD1700\n";
for(int tight:{0,1})for(double gain:{.3,.5,.7,1.})for(double amp:{.0002,.02,.2,.8})for(double f:{100.,200.,400.,700.,1000.,2000.,4000.})for(int two=0;two<=(f==700.&&amp>=.02);++two){
 Engine e;e.oversampling=1;e.prepare(fs);auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=JoseEra::Open;c.joseExtraStage=false;c.joseStageMode=0;c.joseAdd=false;c.kongSlope=0;c.kongSmooth=0;c.kongBright2=0;c.brightMode=bright;c.kongLowHT=chupa;c.kongTight=tight;c.gain=gain;c.joseGain2=.7;c.master=.4;c.bass=c.mid=c.treble=.5;c.linkPower=false;c.power=PowerModel::Marshall;c.marshallModern=true;c.autoTube=false;c.tube=Tube::EL34;
 std::vector<double> y;for(int n=0;n<int(.4*fs);++n){double x=amp/5.493063*(sin(2*pi*f*n/fs)+(two?sin(2*pi*1000*n/fs):0))/(two?2:1);double z=e.step(x,false,true);if(!std::isfinite(z))return 2;if(n>=int(.3*fs))y.push_back(z);}
 double fund=mag(y,f),sum=0,dc=0,harm=0;for(double v:y)dc+=v/y.size();for(double v:y)sum+=(v-dc)*(v-dc);for(int h=2;h<=20;++h){if(h*f>=fs*.5)break;double a=mag(y,h*f);harm+=a*a;}
 std::cout<<chupa<<','<<tight<<','<<bright<<','<<gain<<','<<amp<<','<<f<<','<<two<<','<<sqrt(sum/y.size())<<','<<fund<<','<<sqrt(harm)/std::max(1e-15,fund);
 for(int h:{2,3,5,7})std::cout<<','<<20*log10(std::max(1e-15,mag(y,h*f))/std::max(1e-15,fund));
 std::cout<<','<<(two?mag(y,1300):0)<<','<<(two?mag(y,1700):0)<<'\n';
 }}
