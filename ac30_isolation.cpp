#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <array>
#include <limits>
int main(){
 std::cout<<std::setprecision(10)<<"kind,rate,stage,light,input,sample,bplus,screen,cathode,plate1,plate2,screen_current,grid1,grid2,primary_residual,screen_residual,output\n";
 for(int rate:{44100,48000,96000})for(int stage=0;stage<6;++stage)for(bool light:{false,true})for(double input:{0.,.01}){
 uhg::Engine e;e.controls.linkPower=false;e.controls.power=uhg::PowerModel::AC30;e.controls.powerOnly=true;e.controls.benchDirect=true;e.controls.benchResistive=stage<4;e.controls.light=light;e.freezeCath=stage<1;e.freezeScreen=stage<2;e.freezeSupply=stage<3;e.directGrid=stage<5;e.prepare(rate);
 for(int i=0;i<rate/2;++i)e.step(0.);
 std::array<double,10> lo,hi,sum{};lo.fill(std::numeric_limits<double>::infinity());hi.fill(-std::numeric_limits<double>::infinity());
 int n=rate/10;double sy=0,ss=0,re=0,im=0;
 auto print=[&](const char* kind,int i,const std::array<double,10>& x){std::cout<<kind<<','<<rate<<','<<stage<<','<<light<<','<<input<<','<<i;for(double v:x)std::cout<<','<<v;std::cout<<",\n";};
 for(int i=0;i<n;++i){e.step(input*std::sqrt(2.)*std::sin(6.283185307179586*1000*i/rate)/5.493063);double y=e.fb,w=6.283185307179586*1000*i/rate;sy+=y;ss+=y*y;re+=y*std::cos(w);im+=y*std::sin(w);std::array<double,10> x{e.supply,e.screen,e.cathodeV,e.measuredPlate1,e.measuredPlate2,e.measuredScreen,e.testGrid1,e.testGrid2,e.testPrimaryResidual,e.testScreenResidual};for(int j=0;j<10;++j){lo[j]=std::min(lo[j],x[j]);hi[j]=std::max(hi[j],x[j]);sum[j]+=x[j];}if(i<128){std::cout<<"trace,"<<rate<<','<<stage<<','<<light<<','<<input<<','<<i;for(double v:x)std::cout<<','<<v;std::cout<<','<<e.fb<<'\n';}}
 for(double& v:sum)v/=n;print("min",-1,lo);print("max",-1,hi);print("mean",-1,sum);double ac=std::sqrt(std::max(0.,ss/n-sy*sy/(double(n)*n))),fund=std::hypot(re,im)*std::sqrt(2.)/n;std::cout<<"metric,"<<rate<<','<<stage<<','<<light<<','<<input<<','<<ac<<','<<fund<<','<<(fund>1e-12?100*std::sqrt(std::max(0.,ac*ac-fund*fund))/fund:-1)<<'\n';
 }
}
