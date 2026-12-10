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
int main(int argc,char**argv){int trim=argc>1?atoi(argv[1]):6;Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;c.joseEra=static_cast<JoseEra>(0);c.brightMode=8;c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.marshallModern=false;c.joseStageMode=0;c.joseExtraStage=false;std::array<F,10> ref;for(int i=0;i<10;i++){c.gain=(i+1)/10.;ref[i]=measure(c);std::cerr<<"reference "<<i+1;for(auto x:ref[i].v)std::cerr<<","<<x;std::cerr<<std::endl;}c.joseArchitecture=JoseArchitecture::HBE;c.joseAdd=true;c.joseSAT=true;c.kongTrim=trim/10.;godzillaColdTrial=5;std::array<double,10> best;best.fill(1e99);std::array<std::string,10> rows;std::cout<<"target,gain1,gain2,trim,tight,smooth,bright1,bright2,score,level100,thd100,level400,thd400,level1000,thd1000,level3000,thd3000\n";for(int a=1;a<=10;a++)for(int b=1;b<=10;b++)for(bool t:{false,true})for(bool sm:{false,true})for(int br:{0,8,10})for(int br2:{0,2}){c.gain=a/10.;c.joseGain2=b/10.;c.kongTight=t;c.kongSmooth=sm;c.brightMode=br;c.kongBright2=br2;auto f=measure(c);for(int i=0;i<10;i++){double s=0;for(int j=0;j<8;j++){double d=f.v[j]-ref[i].v[j];s+=d*d*(j%2?100.:1.);}s=sqrt(s);std::ostringstream line;line<<i+1<<','<<a<<','<<b<<','<<trim<<','<<t<<','<<sm<<','<<br<<','<<br2<<','<<s;for(auto x:f.v)line<<','<<x;std::cout<<line.str()<<'\n';if(s<best[i]){best[i]=s;rows[i]=line.str();}}}for(auto &row:rows)std::cerr<<"BEST "<<row<<'\n';}
