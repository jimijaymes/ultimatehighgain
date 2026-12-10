#include <sstream>
#include <cstdlib>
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
int main(){Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=static_cast<JoseEra>(0);c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.joseStageMode=0;c.joseExtraStage=false;c.joseSAT=true;c.kongTrim=.6;c.kongBright2=0;c.kongSmooth=false;c.kongTight=false;c.brightMode=10;std::cout<<"cold,later_series,gain1,gain2,level100,thd100,level400,thd400,level1000,thd1000,level3000,thd3000\n";for(bool cold:{false,true})for(double r:{-1.,0.,220000.,470000.,1000000.})for(double g:{.3,.5,.7,1.})for(double g2:{.5,1.}){c.joseAdd=cold;c.gain=g;c.joseGain2=g2;godzillaFrontR=r<0?0.:470000.;godzillaLaterR=std::max(0.,r);auto f=measure(c);std::cout<<cold<<","<<r<<","<<g<<","<<g2;for(auto x:f.v)std::cout<<","<<x;std::cout<<std::endl;}}
