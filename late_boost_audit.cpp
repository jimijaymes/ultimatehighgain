#include <Amp.h>
#include <iostream>
#include <iomanip>
#include <cmath>
using namespace uhg;
int main(int argc,char**argv){int stage=atoi(argv[1]);constexpr int fs=48000;constexpr double pi=3.141592653589793;std::cout<<std::setprecision(15)<<"stage,gain,smooth,cold,character,hz,input_peak,F,H2,H3,H4,H5,H6,H7,H8,H9,H10,THD\n";
for(double gain:{.5,.75})for(int smooth:{0,1,2})for(int cold:{0,1})for(int character:{0,1,2})for(int hz:{100,400,700,1000,2000})for(double amp:{.02,.2,.8}){
Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=stage;c.joseExtraStage=stage==1;c.joseAdd=cold;c.joseEra=JoseEra::Open;c.joseSAT=true;c.kongTight=true;c.kongSmooth=smooth;c.kongLowHT=character==1;c.kongCrunch=character==2;c.gain=c.joseGain2=gain;c.brightMode=c.kongBright2=10;c.kongTrim=.67;c.bass=c.mid=c.treble=c.presence=.5;c.master=.25;c.linkPower=true;c.marshallModern=true;c.modernResonance=.7;e.prepare(fs);for(int n=0;n<fs/5;++n)e.processPreampOnly(0.);double re[10]{},im[10]{};for(int n=0;n<fs/2;++n){double t=double(n)/fs,y=e.processPreampOnly(amp*sin(2*pi*hz*t)/5.493063);if(!std::isfinite(y))return 1;if(n<4*fs/10)continue;for(int h=1;h<=10;++h){re[h-1]+=y*cos(2*pi*hz*h*t);im[h-1]+=y*sin(2*pi*hz*h*t);}}double F=sqrt(2.)*hypot(re[0],im[0])/(fs/10),ss=0;std::cout<<stage<<','<<gain<<','<<smooth<<','<<cold<<','<<character<<','<<hz<<','<<amp<<','<<F;for(int h=1;h<10;++h){double v=sqrt(2.)*hypot(re[h],im[h])/(fs/10);ss+=v*v;std::cout<<','<<v;}std::cout<<','<<sqrt(ss)/std::max(1e-15,F)<<'\n';}}
