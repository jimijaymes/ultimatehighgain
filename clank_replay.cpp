#include <Amp.h>
#include <iostream>
#include <iomanip>
#include <cmath>
using namespace uhg;
int main(int argc,char**argv){int fs=atoi(argv[1]);constexpr double pi=3.141592653589793;std::cout<<std::setprecision(12)<<"rate,level_rms,gain2,trim,bright2,hz,smooth,tight,cold,node,F,H2,H3,H4,H5,H6,H7,H8,H9,H10,THD\n";
for(double level:{.05,.2,.8})for(double g2:{.1,.4,.75})for(double trim:{.45,.79})for(int bright:{0,9,10,8})for(int hz:{110,400,700,1000})for(int smooth:{0,1})for(int tight:{0,1})for(int cold:{0,1}){
Engine e;e.oversampling=1;auto& c=e.controls;c.linkPower=false;c.power=PowerModel::Marshall;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=0;c.joseExtraStage=false;c.joseAdd=cold;c.joseEra=JoseEra::Open;c.kongTight=tight;c.kongSmooth=smooth;c.gain=1.;c.joseGain2=g2;c.kongTrim=trim;c.brightMode=0;c.kongBright2=bright;c.master=.25;e.prepare(fs);for(int i=0;i<fs/5;++i)e.processPreampOnly(0.);
double re[7][10]{},im[7][10]{};int N=fs/10;for(int i=0;i<5*N;++i){double t=double(i%N)/fs;double y=e.processPreampOnly(level*std::sqrt(2.)*sin(2*pi*hz*t)/5.493063);if(i<4*N)continue;auto& a=e.preamp.stages[0];auto& b=e.preamp.stages[1];auto& d=e.preamp.stages[2];double v[]={y,a.gridHistory,b.gridHistory,d.gridHistory,a.lastCurrent,b.lastCurrent,d.lastCurrent};for(int h=1;h<=10;++h){double sn=sin(2*pi*hz*h*t),cs=cos(2*pi*hz*h*t);for(int j=0;j<7;++j){re[j][h-1]+=v[j]*cs;im[j][h-1]+=v[j]*sn;}}}
const char* nodes[]={"output","grid1","grid2","grid3","current1","current2","current3"};for(int j=0;j<7;++j){double h[10],p=0;for(int k=0;k<10;++k){h[k]=std::sqrt(2.)*hypot(re[j][k],im[j][k])/N;if(k)p+=h[k]*h[k];}std::cout<<fs<<','<<level<<','<<g2<<','<<trim<<','<<bright<<','<<hz<<','<<smooth<<','<<tight<<','<<cold<<','<<nodes[j];for(auto v:h)std::cout<<','<<v;std::cout<<','<<sqrt(p)/std::max(1e-15,h[0])<<'\n';}
}}
