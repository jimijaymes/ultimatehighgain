#include "Amp.h"
#include <iostream>
#include <cmath>
using namespace uhg;
int main(){
 for(int shared:{0,1})for(int ht:{1,2})for(int fifty:{0,1})for(int cpu:{0,1})for(double n:{0.,.5,1.})for(double b:{0.,.5,1.}){
 Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::Stock;c.vintage.enabled=true;c.vintage.shared=shared;c.vintage.fifty=fifty;c.stockHT=ht;c.eco=cpu;c.gain=n;c.joseGain2=b;e.prepare(48000);
 double sum=0.;for(int i=0;i<4800;++i){double y=e.processPreampOnly(.03*sin(6.283185307179586*1000*i/48000));if(!std::isfinite(y))return 1;if(i>=2400)sum+=y*y;}
 std::cout<<shared<<','<<ht<<','<<fifty<<','<<cpu<<','<<n<<','<<b<<','<<sqrt(sum/2400)<<'\n';
 }
 for(int cpu:{0,1})for(double pos:{0.,.5,1.}){Engine e;auto& c=e.controls;c.preamp=PreampModel::Marshall;c.eco=cpu;c.ppimv=true;c.ppimvLevel=pos;c.master=.5;e.prepare(48000);double s=0.;for(int i=0;i<4096;++i){double y=e.process(.02*sin(6.283185307179586*1000*i/48000));if(!std::isfinite(y))return 2;if(i>=2048)s+=y*y;}std::cout<<"PPIMV,"<<cpu<<','<<pos<<','<<sqrt(s/2048)<<'\n';}
}
