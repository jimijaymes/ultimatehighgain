#include "Preamp.h"
#include <iostream>
#include <cmath>
#include <cassert>
int main(){
 using namespace uhg;constexpr double fs=96000.,dt=1/fs,pi=3.141592653589793;
 for(int m:{-1,0,1})for(bool be:{false,true}){
 auto s=joseSpec(JoseArchitecture::HBE,ColdBias::Native,CathodeBypass::Native,be,false,m);
 assert(s.count==m+3);assert(s.stages[s.count-1].rk==820.);
 if(be){assert(s.stages[s.count-2].rk==10000.);assert(s.stages[s.count-2].ck==0.);}
 if(m==1){auto &w=s.stages[be?1:2];assert(w.rk==3000.&&w.ck==100e-9);}
 for(int era:{0,1,2})for(double gain:{.2,.5,.8,1.})for(int hz:{80,200,1000,4000}){
 Preamp p;double ss=0,re=0,im=0;bool finite=true;
 for(int k=0;k<28800;++k){double ph=2*pi*hz*k/fs;double y=p.process(.2*std::sin(ph),390.,dt,PreampModel::Jose,gain,.5,.5,.5,static_cast<JoseEra>(era),false,gain,JoseArchitecture::HBE,ColdBias::Native,CathodeBypass::Native,RectoVoice::EarlyRed,EVHVoice::Blue,false,1.,false,8,.5,true,false,false,false,be,false,m,audioPot(.5),true,255,.67,8);
 if(!std::isfinite(y)){finite=false;break;}if(k>=19200){ss+=y*y;re+=y*std::cos(ph);im+=y*std::sin(ph);}}
 std::cout<<m<<','<<be<<','<<s.count<<','<<era<<','<<gain<<','<<hz<<','<<std::sqrt(ss/9600)<<','<<2*std::hypot(re,im)/9600<<','<<finite<<'\n';assert(finite);
 }
 }
}
