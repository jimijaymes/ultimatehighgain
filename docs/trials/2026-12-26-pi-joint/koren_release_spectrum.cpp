#include "MixedRate.h"
#include "PowerEdition.h"
#include <iostream>
#include <fstream>
#include <memory>
#include <iomanip>
using namespace uhg;using namespace uhg::processing;
template<class E> void test(int model,bool improved,int amplitude,std::ofstream&raw){
 auto e=std::make_unique<ChannelPath<E>>();Controls c;c.gain=.75;c.master=.5;c.presence=.5;c.reactiveLoad=ReactiveLoad::I;
 if(model==0){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyRedVintage;}
 if(model==1){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.marshallModern=true;}
 if(model==2)c.preamp=PreampModel::Emerald;
 if(model==3)c.preamp=PreampModel::AmericanWhite;
 c.light=std::is_same_v<E,LightEngine>;e->pre.controls=e->power.controls=c;configurePowerEdition(e->pre,improved);configurePowerEdition(e->power,improved);e->prepare(48000,4,4,false,33);aaTrial=0;
 double maxPrimary=0.,maxScreen=0.,maxFeedback=0.;
 auto tick=[&](double x){double q[16]{};e->first(x,q);double y=e->second(q);if(!std::isfinite(y)||std::abs(y)>10.)std::abort();auto& p=e->power;maxPrimary=std::max(maxPrimary,p.testPrimaryResidual);maxScreen=std::max(maxScreen,p.testScreenResidual);maxFeedback=std::max(maxFeedback,p.auditFeedbackResidual);return y;};
 constexpr int N=4800;
 double a=amplitude?.25:.015;
 for(int i=0;i<N;i++)tick(0.);
 auto& p=e->power;
 std::cout<<model<<','<<improved<<','<<c.light<<','<<amplitude<<','<<p.supply<<','<<p.screen<<','<<p.cathodeV<<','<<p.measuredPlate1<<','<<p.measuredPlate2<<','<<p.measuredScreen;
 for(int i=0;i<N;i++)tick(a*std::sin(2*pi*1000*i/48000.));
 for(int i=0;i<N;i++){const double y=tick(a*std::sin(2*pi*1000*i/48000.));raw.write(reinterpret_cast<const char*>(&y),sizeof y);}
 // Exercise an overload burst, sudden mute, and recovery into the same tone.
 for(int i=0;i<2400;i++)tick(.8*std::sin(2*pi*1000*i/48000.));
 for(int i=0;i<4800;i++)tick(0.);
 for(int i=0;i<2400;i++)tick(a*std::sin(2*pi*1000*i/48000.));
 std::cout<<','<<p.supply<<','<<p.screen<<','<<p.cathodeV<<','<<p.auditFeedbackExhausted<<','<<maxPrimary<<','<<maxScreen<<','<<maxFeedback<<'\n';
}
int main(int argc,char**argv){std::ofstream raw(argv[1],std::ios::binary);std::cout<<std::setprecision(16)<<"model,power,light,high,supply_dc,screen_dc,cathode_dc,plate1_dc,plate2_dc,screen_i_dc,supply_final,screen_final,cathode_final,limits,primary_residual,screen_residual,feedback_residual\n";for(int m=0;m<4;m++)for(bool p:{false,true})for(int a:{0,1}){test<LightEngine>(m,p,a,raw);test<Engine>(m,p,a,raw);}}
