#include "PowerEdition.h"
#include "MixedRate.h"
#include <iostream>
#include <memory>
#include <cmath>
#include <stdexcept>
static void req(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
 constexpr double pi=3.14159265358979323846;
 for(int mode=0;mode<4;++mode)for(int p=0;p<11;++p){
  auto e=std::make_unique<uhg::Engine>();auto& c=e->controls;
  c.linkPower=false;c.power=static_cast<uhg::PowerModel>(p);c.gain=.35;c.master=.65;c.eco=mode==1;c.maxAccuracy=mode==3;
  uhg::configurePowerEdition(*e,false);
  req(!c.transformerTrial&&!c.supplyTrial&&c.miniPrimary==0.,"reference flags");
  uhg::configurePowerEdition(*e,true);
  req(c.eco?(!c.transformerTrial&&!c.supplyTrial):(c.transformerTrial&&c.supplyTrial==2&&c.supplyPeak>0.),"edition policy");
  if(p==6&&!c.eco)req(c.miniPrimary==7000.&&c.ironProfileOverride==8,"Mini reference");
  if(p==4&&!c.eco)req(c.ironProfileOverride==3&&c.ironLeakageH==.0065,"Tight iron");
  e->prepare(96000);
  for(int i=0;i<2048;++i){double x=.035*sin(2*pi*82*i/96000.);double y=e->step(x,true);req(std::isfinite(y)&&std::isfinite(e->supply)&&e->supply>0.,"output finite");}
  uhg::configurePowerEdition(*e,false);
  req(!c.transformerTrial&&!c.supplyTrial&&c.ironProfileOverride==0&&c.miniPrimary==0.,"clear flags");
 }
 auto e=std::make_unique<uhg::Engine>();auto& c=e->controls;c.linkPower=false;c.power=uhg::PowerModel::BritishDiamond30;c.tubeRect=true;
 uhg::configurePowerEdition(*e,true,1);double peak=c.supplyPeak;req(c.ac30FilterUF==22.,"vintage smoothing");
 uhg::configurePowerEdition(*e,true,2);req(c.ac30FilterUF==44.&&c.supplyPeak==peak,"modern smoothing common source");
 c.power=uhg::PowerModel::BritishDiamond50;c.tubeRect=false;c.ac50Paraphase=true;uhg::configurePowerEdition(*e,true);
 req(c.ac50ChokeOverride==3.&&c.ac50ScreenROverride==470.,"MkIII");
 e->prepare(96000);e->step(0.,true);c.ac50Paraphase=false;uhg::configurePowerEdition(*e,true);e->step(0.,true);req(c.ac50ChokeOverride==8.&&e->circuit.screenR==100.,"MkIV switch reset");
 std::cout<<"All 11 power families, quality policy, smoothing common source and classic AC50 recall passed\n";
}
