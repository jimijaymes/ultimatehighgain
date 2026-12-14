#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <array>
#include <cmath>
#include <limits>
using namespace uhg;
struct Range{double lo=1e100,hi=-1e100,s=0;void add(double x){lo=std::min(lo,x);hi=std::max(hi,x);s+=x;}};
int main(){std::cout<<std::setprecision(10);constexpr double dt=1./48000.;constexpr int warm=48000,n=9600;
for(int ch:{0,1,2})for(int bypass:{0,1})for(double in:{.005,.025,.1,.25}){
 Engine e;e.prepare(48000.);auto&c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.vintage.enabled=true;c.vintage.masterBypass=true;c.vintage.v2=bypass;c.stockHT=1;c.gain=ch==1?0.:1.;c.joseGain2=ch==0?0.:1.;c.master=1.;c.bass=c.mid=c.treble=.5;c.joseEra=JoseEra::Open;
 std::array<Range,9> r{};double over=0.,under=0.;int count=0;for(int k=0;k<warm+n;++k){double x=in*sqrt(2.)*sin(6.283185307179586*1000*k*dt);double y=e.step(x/5.493063,false,true);auto&v=e.vintagePreamp;if(k<warm)continue;double a[]={e.preampSupply(),v.rail1,v.rail2,v.tri[0].plate,v.tri[1].plate,v.driver.plate,v.driver.cath,v.driver.follower,y};for(int j=0;j<9;++j)r[j].add(a[j]);double d=v.driver.plate-v.rail2;over=std::max(over,d);under=std::max(under,v.driver.cath-v.driver.plate);count+=d>1e-6;}
 std::cout<<"bounds,"<<ch<<','<<bypass<<','<<in;for(auto &z:r)std::cout<<','<<z.s/n<<','<<z.lo<<','<<z.hi;std::cout<<','<<over<<','<<under<<','<<count<<'\n';
}}
