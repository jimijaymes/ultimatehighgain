#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <array>
#include <cmath>
#include <algorithm>
struct Meter{double lo=1e99,hi=-1e99,sum=0,sq=0;int n=0;void add(double v){lo=std::min(lo,v);hi=std::max(hi,v);sum+=v;sq+=v*v;++n;}void print(){std::cout<<','<<hi-lo<<','<<std::sqrt(std::max(0.,sq/n-(sum/n)*(sum/n)))<<','<<sum/n;}};
int main(){std::cout<<std::setprecision(9)<<"input_peak,hz,gain,master";for(auto s:{"plate1","plate2","plate3","follower","tone","postmaster","piinput","pia","pib","grid1","grid2"})std::cout<<','<<s<<"_vpp,"<<s<<"_rms,"<<s<<"_dc";std::cout<<"\n";
for(double input:{.05,.1,.15,.2,.5,.775,1.5})for(int hz:{100,1000,4000})for(double gain:{.1,.3,.5,.7,1.})for(double master:{.1,.5,1.}){uhg::Engine e;e.controls.gain=gain;e.controls.master=master;e.controls.benchResistive=true;e.prepare(48000);std::array<Meter,11> m;for(int i=0;i<24000;++i){e.process(input*std::sin(6.283185307179586*hz*i/48000.)/5.493063);if(i>=19200){double v[]={e.preamp.auditPlate[0],e.preamp.auditPlate[1],e.preamp.auditPlate[2],e.preamp.auditFollower,e.preamp.auditTone,e.auditPreampVolts,e.auditPiInput,e.auditPiA,e.auditPiB,e.testGrid1,e.testGrid2};for(int j=0;j<11;++j)m[j].add(v[j]);}}std::cout<<input<<','<<hz<<','<<gain<<','<<master;for(auto &a:m)a.print();std::cout<<'\n';}}
