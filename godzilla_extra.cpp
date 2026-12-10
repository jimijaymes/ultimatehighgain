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
int main(){Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;c.joseEra=static_cast<JoseEra>(0);c.brightMode=8;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.marshallModern=false;c.joseStageMode=0;c.joseExtraStage=false;c.gain=.7;auto ref=measure(c);std::cout<<"reference";for(auto x:ref.v)std::cout<<","<<x;std::cout<<std::endl;c.joseArchitecture=JoseArchitecture::HBE;c.joseAdd=true;c.joseSAT=true;c.kongTrim=.6;c.kongBright2=0;c.kongSmooth=false;c.kongTight=false;c.brightMode=10;c.joseGain2=1.;godzillaColdTrial=5;for(int v=0;v<=3;v++){godzillaExtraTrial=v;for(int d=1;d<=10;d++){if(v!=1&&d!=10)continue;godzillaDriveTrial=d/10.;auto f=measure(c);std::cout<<v<<","<<d;for(auto x:f.v)std::cout<<","<<x;std::cout<<std::endl;}}}
