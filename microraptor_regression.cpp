#define UHG_ISOLATION
#include "MixedRate.h"
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace uhg;
namespace {
constexpr double fs=48000.,tau=6.283185307179586,cal=5.493063;
void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
bool near(double a,double b,double tol){return std::abs(a-b)<=tol*std::max(1.,std::abs(b));}
void topology(){
 using A=BritishGoldArchitecture;using P=MicroraptorCircuit::Pot;
 static_assert(int(A::Velociraptor)==7&&int(A::Microraptor)==8,"Preserve existing architecture indices");
 for(bool nineties:{false,true})for(bool b:{false,true})for(bool s:{false,true})for(bool bright:{false,true}){
  MicroraptorCircuit c({b,s,bright,nineties});
  require(c.spec.count==(b?4:3),"Stage count");
  require(c.spec.cb==220e-9&&c.spec.cm==22e-9,"Shared 220nF bass capacitor");
  require(c.front.cc==4.7e-9&&c.frontNode.pot==P::GainA,"Shared front gang");
  require(c.front.stopR==(nineties?68e3:470e3)&&c.frontNode.inputShunt==1./(nineties?470e3:220e3),"Only two switched voicing networks");
  int n=c.spec.count-1;auto& r=c.spec.stages[n];auto& cold=c.spec.stages[n-1];
  require(c.nodes[n].pot==P::GainB&&r.potBottomFixed==100e3,"Rear gang fixed before recovery");
  require(cold.rk==10e3&&cold.seriesR==470e3&&cold.peakC==600e-12,"Shared cold stage");
  require(c.nodes[n-1].pot==P::None&&c.nodes[n-1].series==(b?220e3:0.)&&c.nodes[n-1].inputShunt==(b?1./470e3:0.),"Optional boost divider");
  require(r.plateC==(s?470e-12:0.)&&c.brightCap(n,{b,s,bright,nineties})==0.,"Only recovery snubber changed by Smooth");
  if(b)require(c.brightCap(1,{b,s,bright,nineties})==(bright?120e-12:0.),"Gain A bright cap");
 }
}
template<class E> void setup(E& e,bool b,bool s,bool bright,double g,bool nineties=false){
 auto& c=e.controls;c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Microraptor;c.microraptor={b,s,bright,nineties};
 c.gain=g;c.master=1.;c.bass=c.mid=c.treble=c.presence=.5;c.marshallModern=true;c.linkPower=true;c.reactiveLoad=ReactiveLoad::I;e.prepare(fs);
}
struct Point {bool nineties,boost,smooth;double gain,vrms,thd;};
void parity(){
 // Pinned independent research variants 113 and 114 (8/98 plus 220nF bass cap), 48kHz linked modern power, 100mV peak 1kHz.
 const Point points[]={
  {false,false,false,0.3,0.78340814793060931,0.99671136877305322},
  {false,false,true,0.3,0.77286621524388943,0.95873756191192161},
  {false,false,false,0.5,3.1146477838277282,1.5413734868098774},
  {false,false,true,0.5,3.0726799901903066,1.4825282374847719},
  {false,false,false,0.7,10.845964055248503,3.7558202936323188},
  {false,false,true,0.7,10.700372497312578,3.6091747767618463},
  {false,false,false,1.0,28.243682958393723,49.274554385307148},
  {false,false,true,1.0,28.279751899922285,45.197855089063722},
  {false,true,false,0.3,14.95721874140507,3.2647512484666659},
  {false,true,true,0.3,14.755666107840497,3.1238514895577851},
  {false,true,false,0.5,28.858167418456699,34.307718153317872},
  {false,true,true,0.5,28.716644240983655,32.620408310793984},
  {false,true,false,0.7,29.623426282577462,51.904739479745899},
  {false,true,true,0.7,29.630956692421812,49.073088193814861},
  {false,true,false,1.0,28.714017405176499,54.770908543151982},
  {false,true,true,1.0,29.029739872069094,49.683322899690275},
  {true,false,false,0.3,1.0626157383374566,0.96887133024072647},
  {true,false,true,0.3,1.0483288235406714,0.93186148313049522},
  {true,false,false,0.5,4.2228680053091479,1.7204120959201927},
  {true,false,true,0.5,4.1660542726142262,1.6543306478107584},
  {true,false,false,0.7,14.571128561570847,4.8099659403122876},
  {true,false,true,0.7,14.375318174570985,4.6199908273210442},
  {true,false,false,1.0,28.071992728660334,52.048435495120565},
  {true,false,true,1.0,28.252202809928736,47.722085310091373},
  {true,true,false,0.3,24.552010222325453,12.666427591703643},
  {true,true,true,0.3,24.364318459077651,11.936499778953406},
  {true,true,false,0.5,29.602526305492994,46.84353392981906},
  {true,true,true,0.5,29.491132503016853,43.977457852408413},
  {true,true,false,0.7,29.587644605229727,54.312292304108553},
  {true,true,true,0.7,29.646961886296268,51.814233094308143},
  {true,true,false,1.0,27.270448294957855,59.360093163462189},
  {true,true,true,1.0,27.854609592160873,50.880285024399797},
 };
 for(auto p:points){
  Engine e;setup(e,p.boost,p.smooth,false,p.gain,p.nineties);std::array<double,11> re{},im{};
  for(int i=0;i<57600;++i){double a=tau*1000*i/fs,y=e.step(.1*sin(a)/cal);require(std::isfinite(y),"Nonfinite full amp");
   if(i>=48000)for(int h=1;h<=10;++h){re[h]+=e.auditPreampVolts*std::cos(h*a);im[h]+=e.auditPreampVolts*std::sin(h*a);}
  }
  double f=std::hypot(re[1],im[1]),sum=0.;for(int h=2;h<=10;++h)sum+=re[h]*re[h]+im[h]*im[h];
  require(near(std::sqrt(2.)*f/9600,p.vrms,2e-7),"Approved trial voltage mismatch");
  require(near(100*std::sqrt(sum)/f,p.thd,2e-7),"Approved trial THD mismatch");
 }
}
template<class E> void paths(){
 for(bool nineties:{false,true})for(bool b:{false,true})for(int mode=0;mode<4;++mode)for(int path=0;path<3;++path){
  E e;setup(e,b,true,true,.7,nineties);auto& c=e.controls;c.eco=mode==1;c.light=mode==2;c.maxAccuracy=mode==3;
  // Dirty unrelated architecture controls must not affect Microraptor.
  c.velociraptor={true,false,VelociraptorVoicing::Nineties,true,false};c.joseGain2=0.;c.kongTrim=.1;c.kongBoostLevel=.1;c.kongHybrid=true;c.kongTitan=true;
  processing::Split<E> split;
  if(path==2){split.pre.controls=split.power.controls=e.controls;split.prepare(fs,2,1,false);}
  double energy=0.;
  for(int i=0;i<12000;++i){double x=.1*std::sin(tau*440*i/fs)/cal,y=0.;
   if(path==0)y=e.processPreampOnly(x);else if(path==1)y=e.process(x);else{double volts[16]{};split.first(x,volts);y=split.second(volts);}
   require(std::isfinite(y),"Nonfinite mode/path");if(i>10000)energy+=y*y;
  }
  require(energy>1e-12,"Silent mode/path");
 }
}
}
int main(){try{topology();parity();paths<Engine>();paths<LightEngine>();std::cout<<"Microraptor independent topology, 32 reference points and 96 mode/path smoke cases passed\n";}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
