#include "Amp.h"
#include <iostream>
using namespace uhg;
int main(){
 for(bool marshall:{false,true}){
 Engine e; e.controls.preamp=PreampModel::Jose; e.controls.joseArchitecture=JoseArchitecture::HBE; e.controls.joseExtraStage=false; e.controls.joseStageMode=0; e.controls.gain=.5; e.controls.joseGain2=.5; if(marshall){e.controls.preamp=PreampModel::Marshall;e.controls.joseArchitecture=JoseArchitecture::Stock;} e.prepare(48000);
 for(int i=0;i<48000*8;++i)e.step(0.);
 auto &p=e.preamp;
 std::cout<<"model,main,screen,pi,preamp_feed,v2_supply,v1_supply,v1a_plate,v1b_plate,v2a_plate\n";
 std::cout<<(marshall?"800,":"Godzilla,")<<e.supply<<","<<e.screen<<","<<e.piSupplyNode<<","<<e.preampSupply()<<","<<p.hbeDriverRail<<","<<p.hbeRail<<","<<p.hbeRail-(marshall?100000:330000)*p.stages[0].lastCurrent<<","<<p.hbeRail-100000*p.stages[1].lastCurrent<<","<<p.hbeDriverRail-100000*p.stages[2].lastCurrent<<"\n";
 }
}
