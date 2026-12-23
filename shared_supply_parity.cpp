#define UHG_ISOLATION
#include "MixedRate.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <vector>
#include <array>
#include <memory>
#include <string>
#include <complex>
#include <limits>
using namespace uhg;
constexpr int rate=48000,pf=4,wf=2;
constexpr double tau=6.2831853071795864769;
struct Model{std::string name;Controls c;};
std::vector<Model> models(){
 std::vector<Model> v;auto add=[&](std::string name,Controls c){c.gain=.45;c.joseGain2=.45;c.reactiveLoad=ReactiveLoad::I;v.push_back({name,c});};
 Controls b;b.preamp=PreampModel::BritishGold;b.joseEra=JoseEra::Open;b.joseArchitecture=BritishGoldArchitecture::BritishGold80s;add("Gold 80s 100W",b);
 b.vintage.enabled=true;b.vintage.fifty=true;b.vintage.masterBypass=false;add("Gold Vintage 50W",b);b.vintage.enabled=false;
 b.joseArchitecture=BritishGoldArchitecture::Godzilla;b.marshallModern=true;add("Godzilla",b);b.joseArchitecture=BritishGoldArchitecture::Velociraptor;add("Velociraptor 80s",b);
 Controls c;c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyOrange;add("Rectifier Vintage SS",c);c.rectoVoice=AmericanDiamondVoice::EarlyRed;add("Rectifier Modern SS",c);c.tubeRect=true;add("Rectifier Modern Valve",c);
 c={};c.preamp=PreampModel::AmericanWhite;add("American White",c);c.preamp=PreampModel::AmericanWhiteModern;add("White Modern 6L6",c);c.evhVoice=AmericanWhiteModernVoice::EL34Blue;add("White Modern EL34",c);
 c={};c.preamp=PreampModel::AmericanTight;add("American Tight KT88",c);
 c={};c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::BritishGold80s;c.linkPower=false;c.power=PowerModel::AmericanGrey;add("American Grey SLO power",c);
 c={};c.preamp=PreampModel::AmericanDiamond;c.linkPower=false;c.power=PowerModel::AmericanDiamondMini;add("Diamond Mini",c);
 c={};c.preamp=PreampModel::BritishDiamond;c.ac50.masterBypass=false;c.linkPower=false;c.power=PowerModel::BritishDiamond30;add("AC30 SS 32uF",c);c.tubeRect=true;add("AC30CC 22uF",c);add("AC30CC 44uF",c);
 c.linkPower=true;c.tubeRect=false;c.ac50ValveRect=true;add("AC50 MkII",c);c.ac50ValveRect=false;c.ac50Paraphase=true;add("AC50 MkIII",c);c.ac50Paraphase=false;add("AC50 MkIV",c);c.ac50Modern=true;add("AC50 Modern",c);c.ac50Modern=false;c.ac50Hundred=true;add("AC100",c);
 c={};c.preamp=PreampModel::BritishDiamond;c.ac50.architecture=4;c.ac50.masterBypass=false;add("Boutique Hot Cat",c);return v;
}

int main(){
 auto ms=models();for(auto &m:ms)for(bool high:{false,true})for(int mode:{0,1,2}){
  auto c=m.c;c.master=high?.85:(c.ac50.architecture>=3?.005:.025);c.light=mode==1;c.maxAccuracy=mode==2;
  auto run=[&](auto* e){e->pre.controls=e->power.controls=c;e->prepare(rate,pf,wf,false);aaTrial=0;for(int i=0;i<1440;++i){double v[16]{};e->first(.06*(.8*std::sin(tau*110*i/rate)+.2*std::sin(tau*191*i/rate)),v);double y=e->second(v);std::cout.write(reinterpret_cast<const char*>(&y),sizeof(y));}};
  if(mode==1){auto e=std::make_unique<processing::Split<LightEngine>>();run(e.get());}else{auto e=std::make_unique<processing::Split<Engine>>();run(e.get());}
 }
}
