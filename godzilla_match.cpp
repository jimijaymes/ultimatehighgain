#include "Amp.h"
#include <iostream>
#include <vector>
#include <array>
#include <algorithm>
#include <cmath>
using namespace uhg;
constexpr double pi0=3.141592653589793;
struct F {std::array<double,8> v{};};
F measure(Controls c){Engine e;e.controls=c;e.prepare(48000);F f;int j=0;for(double hz:{100.,400.,1000.,3000.}){double ss=0,si=0,co=0;for(int n=0;n<9600;n++){double a=2*pi0*hz*n/48000.;double y=e.process(.035*sin(a));if(n>=4800){ss+=y*y;si+=y*sin(a);co+=y*cos(a);}}double rms=sqrt(ss/4800),fund=sqrt(2*(si*si+co*co))/4800;f.v[j++]=20*log10(std::max(rms,1e-12));f.v[j++]=sqrt(std::max(0.,rms*rms-fund*fund))/std::max(fund,1e-12);}return f;}
int main(){Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;c.joseEra=static_cast<JoseEra>(0);c.brightMode=8;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.marshallModern=false;c.joseStageMode=0;c.joseExtraStage=false;std::array<F,3> ref;int k=0;for(double g:{.6,.8,1.}){c.gain=g;ref[k]=measure(c);std::cerr<<"reference "<<6+2*k;for(auto x:ref[k].v)std::cerr<<","<<x;std::cerr<<std::endl;++k;}c.joseArchitecture=JoseArchitecture::HBE;c.joseAdd=true;c.joseSAT=true;c.kongTrim=.6;c.kongBright2=0;c.kongSmooth=false;c.brightMode=10;std::cout<<"variant,target,gain1,gain2,tight,score,level100,thd100,level400,thd400,level1000,thd1000,level3000,thd3000\n";for(int variant=0;variant<=2;variant++){godzillaColdTrial=variant;for(int a=1;a<=10;a++)for(int b=1;b<=10;b++)for(bool t:{false,true}){c.gain=a/10.;c.joseGain2=b/10.;c.kongTight=t;auto f=measure(c);for(int i=0;i<3;i++){double s=0;for(int j=0;j<8;j++){double d=f.v[j]-ref[i].v[j];s+=d*d*(j%2?100.:1.);}std::cout<<variant<<','<<6+2*i<<','<<a<<','<<b<<','<<t<<','<<sqrt(s);for(auto x:f.v)std::cout<<','<<x;std::cout<<std::endl;}}}}
