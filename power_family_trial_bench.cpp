#include "Amp.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <iomanip>
using namespace uhg;
int main(){
 constexpr double fs=48000.,tau=6.283185307179586;constexpr int n=8192,blk=64;
 std::cout<<std::setprecision(12)<<"model,tube,path,os,drive,ms,p99,max,sink\n";
 auto run=[&](PowerModel m,int path,int os,double d,bool kt77=false){
  Engine e;auto& c=e.controls;c.linkPower=false;c.power=m;c.autoTube=!kt77;c.tube=kt77?Tube::KT77:nativeTube(m);c.powerOnly=path==0;c.reactiveLoad=ReactiveLoad::I;c.gain=.65;c.master=.4;c.joseArchitecture=BritishGoldArchitecture::Godzilla;c.preamp=m==PowerModel::AmericanWhite?PreampModel::AmericanWhite:m==PowerModel::AmericanTight?PreampModel::AmericanTight:m==PowerModel::BritishDiamond30?PreampModel::BritishDiamond:PreampModel::BritishGold;c.ac50Modern=false;e.oversampling=os;e.prepare(fs);
  auto s=[&](double x){if(path==1)return e.process(x);double y=0.;for(int i=0;i<os;++i)y+=e.step(x,true);return y/os;};
  std::vector<double> input(n);for(int i=0;i<n;++i)input[i]=d*(.65*sin(tau*173*i/fs)+.35*sin(tau*997*i/fs));
  for(int i=0;i<4096;++i)s(input[i]);double sink=0.;std::vector<double> times;times.reserve(n/blk);
  auto start=std::chrono::steady_clock::now();
  for(int i=0;i<n;i+=blk){auto t=std::chrono::steady_clock::now();for(int j=i;j<i+blk;++j)sink+=std::abs(s(input[j]));times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());}
  double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();std::sort(times.begin(),times.end());
  std::cout<<int(m)<<','<<int(c.tube)<<','<<path<<','<<os<<','<<d<<','<<ms<<','<<times[size_t(.99*(times.size()-1))]<<','<<times.back()<<','<<sink<<std::endl;
 };
 for(int m=0;m<=10;++m)for(double d:{.1,4.,12.})run(PowerModel(m),0,1,d);
 for(double d:{.1,4.,12.})run(PowerModel::BritishGold,0,1,d,true);
 for(auto m:{PowerModel::BritishGold,PowerModel::BritishDiamond30,PowerModel::AmericanWhite,PowerModel::AmericanTight})for(double d:{.01,.15,.6})for(int os:{1,2})run(m,1,os,d);
 for(double d:{.01,.15,.6})for(int os:{1,2})run(PowerModel::BritishGold,1,os,d,true);
}
