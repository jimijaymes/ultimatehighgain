#include "Amp.h"
#include <iostream>
#include <cmath>
using namespace uhg;
int main(){
 std::cout<<"input_rms,gain1,gain2,main_b,screen,pi_b,preamp_feed,v1_b,v2_b,v1a_plate,v1b_plate,v2a_plate,v1a_cath,v1b_cath,v2a_cath,output_rms\n";
 for(double input:{0.,.05,.2,.4})for(double g:{.25,.75,1.}){
 Engine e; e.controls.preamp=PreampModel::Jose;e.controls.joseArchitecture=JoseArchitecture::HBE;e.controls.joseStageMode=0;e.controls.joseExtraStage=false;e.controls.joseAdd=false;e.controls.gain=g;e.controls.joseGain2=g;e.controls.linkPower=true;e.prepare(48000);
 double a[11]{},sq=0;int n=48000;
 for(int i=0;i<5*n;++i){double y=e.process(input*1.41421356237/3.8842*std::sin(6.283185307*1000*i/n));if(i<4*n)continue;
 auto &p=e.preamp;double v[]={e.supply,e.screen,e.piSupplyNode,e.preampSupply(),p.hbeRail,p.hbeDriverRail,p.hbeRail-p.stages[0].lastCurrent*330000,p.hbeRail-p.stages[1].lastCurrent*100000,p.hbeDriverRail-p.stages[2].lastCurrent*100000,p.stages[0].cath,p.stages[1].cath};for(int j=0;j<11;++j)a[j]+=v[j]/n;sq+=y*y/n;}
 std::cout<<input<<','<<g<<','<<g;for(double v:a)std::cout<<','<<v;std::cout<<','<<e.preamp.stages[2].cath<<','<<std::sqrt(sq)<<'\n';
 }
}
