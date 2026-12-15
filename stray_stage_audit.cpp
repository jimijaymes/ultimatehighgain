#include "Preamp.h"
#include <cmath>
#include <iostream>
#include <iomanip>
int main(){
 constexpr double dt=1./48000.,tau=6.283185307179586;
 constexpr int n=4800;bool ok=true;
 std::cout<<std::setprecision(9)<<"taper,gain,level,input,edge,stage1_plateDC,stage1_plateAC,stage1_cath,stage2_gridDC,stage2_gridAC,stage2_plateDC,stage2_plateAC,stage2_cath,stage3_gridDC,stage3_gridAC,stage3_plateDC,stage3_plateAC,stage3_cath,stage4_gridDC,stage4_gridAC,stage4_plateDC,stage4_plateAC,stage4_cath,followerDC,followerAC,outDC,outAC,outTHD\n";
 for(int taper:{0,1,2})for(double gain:{.2,.3,.4,.5,.7,1.})for(double level:{.3,.5,.7})for(double input:{.002,.025,.1})for(double edge:{.2,.5,.8}){
 uhg::AC50Preamp p;uhg::AC50Controls c;c.architecture=4;c.strayLevel=level;c.strayEdge=edge;c.masterPosition=.4;c.masterBypass=false;
 double pos=taper==0?gain:taper==1?uhg::audioPot(gain):uhg::ac50AudioPot(gain);
 for(int i=0;i<24000;++i)p.process(input*sin(tau*1000*i*dt),430.,dt,pos,0.,.5,.5,c,false);
 double sum[10]{},ss[10]{},re[6]{},im[6]{},cath[4]{};
 for(int i=0;i<n;++i){double ph=tau*1000*i*dt,y=p.process(input*sin(ph),430.,dt,pos,0.,.5,.5,c,false);double x[]={p.s[0].plate,p.links[0].gridHistory,p.s[1].plate,p.links[1].gridHistory,p.s[2].plate,p.links[2].gridHistory,p.s[3].plate,p.s[3].follower,y};for(int j=0;j<9;++j){sum[j]+=x[j];ss[j]+=x[j]*x[j];ok=ok&&std::isfinite(x[j]);}for(int j=0;j<4;++j)cath[j]+=p.s[j].cath;for(int h=1;h<=5;++h){re[h]+=y*cos(h*ph);im[h]+=y*sin(h*ph);}}
 auto print=[&](int j){std::cout<<','<<sum[j]/n<<','<<sqrt(std::max(0.,ss[j]/n-sum[j]*sum[j]/n/n));};
 std::cout<<taper<<','<<gain<<','<<level<<','<<input<<','<<edge;print(0);std::cout<<','<<cath[0]/n;print(1);print(2);std::cout<<','<<cath[1]/n;print(3);print(4);std::cout<<','<<cath[2]/n;print(5);print(6);std::cout<<','<<cath[3]/n;print(7);print(8);double harm=0;for(int h=2;h<=5;++h)harm+=re[h]*re[h]+im[h]*im[h];std::cout<<','<<sqrt(harm)/std::max(1e-15,hypot(re[1],im[1]))<<'\n';
 }
 return ok?0:1;
}
