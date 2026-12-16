#include "Amp.h"
#include <iostream>
#include <cmath>
#include <algorithm>
using namespace uhg;
template<class E> void run(const char* name,PowerModel m,bool modern=false,bool valve=false,double rk=47.,bool marshall=false){
 E e;e.controls.linkPower=false;e.controls.power=m;e.controls.powerOnly=true;e.controls.autoTube=false;e.controls.tube=m==PowerModel::BritishDiamond30?Tube::EL84:Tube::EL34;e.controls.ac50Modern=modern;e.controls.ac50ValveRect=valve;e.controls.ac30CathodeR=rk;e.controls.marshallModern=marshall;e.prepare(48000);
 for(int i=0;i<96000;++i)e.process(0.);
 auto report=[&](const char* phase,double drive,double rms){double k=e.cathodeV;std::cout<<name<<','<<phase<<','<<drive<<','<<e.supply<<','<<e.screen<<','<<e.bias<<','<<k<<','<<e.boutiqueCath2<<','<<e.measuredPlate1*1000<<','<<e.measuredPlate2*1000<<','<<e.measuredScreen*1000/(2*e.circuit.pairs)<<','<<(e.supply-k)*e.measuredPlate1<<','<<rms<<'\n';};
 report("idle",0,0);
 for(double drive:{.1,.5,1.,2.,4.}){double sum=0;for(int i=0;i<24000;++i){double y=e.process(drive*std::sin(6.283185307179586*1000*i/48000.));if(i>=19200)sum+=y*y;}report("drive",drive,std::sqrt(sum/4800));}
 for(int i=0;i<48000;++i)e.process(0);report("recovery",0,0);
}
int main(){std::cout<<"model,phase,input_amplitude,supply_v,screen_v,bias_solver_v,cathode_v,cathode2_v,plate1_ma,plate2_ma,mean_screen_ma,estimated_plate1_w,output_rms_normalized\n";
 run<Engine>("AC50_classic",PowerModel::BritishDiamond50);run<Engine>("AC50_classic_valve",PowerModel::BritishDiamond50,false,true);run<Engine>("AC50_modern",PowerModel::BritishDiamond50,true);run<Engine>("AC30_47",PowerModel::BritishDiamond30,false,false,47);run<Engine>("AC30_82",PowerModel::BritishDiamond30,false,false,82);run<Engine>("Boutique",PowerModel::Boutique);run<Engine>("Marshall_classic",PowerModel::BritishGold);run<Engine>("Marshall_modern",PowerModel::BritishGold,false,false,47,true);run<Engine>("VHT_EL34",PowerModel::AmericanTight);run<Engine>("Rectifier_EL34",PowerModel::AmericanDiamondVintage);}
