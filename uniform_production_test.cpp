#include "MixedRate.h"
#include "PowerEdition.h"
#include <iostream>
#include <memory>
using namespace uhg;using namespace uhg::processing;
template<class E> bool run(Controls c,int mode,bool improved,int sr,int factor,bool iir){
 auto e=std::make_unique<Split<E>>();c.eco=mode==1;c.light=mode==2;c.maxAccuracy=mode==3;
 e->pre.controls=e->power.controls=c;configurePowerEdition(e->pre,improved);configurePowerEdition(e->power,improved);
 e->prepare(sr,factor,factor,iir,iir?0:33);aaTrial=factor<=2?1:0;
 double peak=0.;for(int n=0;n<1024;++n){double v[16]{};const double x=.075*std::sin(n*.123)+.03*std::sin(n*.317);e->first(x,v);const double y=e->second(v);if(!std::isfinite(y)||std::abs(y)>10.)return false;peak=std::max(peak,std::abs(y));}
 return peak>1e-8;
}
int main(){
 const PreampModel models[]={PreampModel::BritishGold,PreampModel::AmericanWhite,PreampModel::AmericanDiamond,PreampModel::AmericanTight,PreampModel::AmericanWhiteModern,PreampModel::BritishDiamond,PreampModel::Emerald};
 int count=0;for(int sr:{44100,48000,96000})for(bool improved:{false,true})for(int m=0;m<7;++m)for(int mode=0;mode<4;++mode)for(int f:{1,2,4})for(bool iir:{false,true}){
 if(f==1&&iir)continue; // shared bypass
 Controls c;c.preamp=models[m];c.gain=.65;c.master=.45;c.bass=c.mid=c.treble=.5;c.reactiveLoad=ReactiveLoad::I;
 if(m==0){c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.marshallModern=true;}
 bool ok=mode==2?run<LightEngine>(c,mode,improved,sr,f,iir):run<Engine>(c,mode,improved,sr,f,iir);
 if(!ok){std::cerr<<"FAIL "<<sr<<','<<improved<<','<<m<<','<<mode<<','<<f<<','<<iir<<'\n';return 1;}++count;
 }
 std::cout<<count<<" full-amp configurations passed\n";
}
