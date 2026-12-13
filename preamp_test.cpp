#include "Amp.h"
#include <iostream>
int originalPreampSmoke(){for(int m=0;m<9;++m){uhg::Preamp p;double sum=0,peak=0;for(int n=0;n<24000;++n){double x=.2*std::sin(6.283185307*440*n/48000.);double y=p.process(x,300,1./48000,static_cast<uhg::PreampModel>(m),.7,.5,.5,.5);if(!std::isfinite(y))return 1;if(n>12000){sum+=y*y;peak=std::max(peak,std::abs(y));}}std::cout<<m<<" rms "<<std::sqrt(sum/11999)<<" peak "<<peak<<'\n';if(sum<1e-8)return 2;}return 0;}

template<class E> int titanProbe(bool light){
 constexpr double tau=6.283185307179586,fs=48000.;constexpr int n=2400;
 for(int voice=0;voice<4;++voice)for(int boost:{0,1,3})for(int stage=0;stage<3;++stage)
 for(double gain:{.5,.75})for(double hz:{100.,1000.}){
 E e;auto& c=e.controls;c.preamp=uhg::PreampModel::Jose;c.joseArchitecture=uhg::JoseArchitecture::HBE;
 c.kongLowHT=voice==1;c.kongCrunch=voice==2;c.kongTitan=voice==3;c.joseStageMode=boost;
 c.joseExtraStage=boost==1;c.joseAdd=stage!=0;c.joseBias=stage==2?uhg::ColdBias::Soldano:uhg::ColdBias::Marshall;
 c.joseEra=uhg::JoseEra::Open;c.gain=gain;c.joseGain2=.7;c.master=.25;c.brightMode=10;c.kongBright2=10;
 c.marshallModern=true;c.kongTight=true;e.prepare(fs);
 double sum=0.,peak=0.;double re[9]{},im[9]{};
 for(int i=0;i<2*n;++i){double phase=tau*hz*i/fs;double y=e.processPreampOnly(.05*std::sin(phase));
 if(!std::isfinite(y))return 3;if(i<n)continue;sum+=y*y;peak=std::max(peak,std::abs(y));
 for(int h=1;h<=8;++h){re[h]+=y*std::cos(h*phase);im[h]+=y*std::sin(h*phase);}}
 if(sum<1e-15)return 4;
 double fundamental=std::hypot(re[1],im[1]);double harm=0.;
 for(int h=2;h<=8;++h)harm+=re[h]*re[h]+im[h]*im[h];
 std::cout<<"TITAN,"<<light<<','<<voice<<','<<boost<<','<<stage<<','<<gain<<','<<hz<<','<<std::sqrt(sum/n)<<','<<peak<<','<<100.*std::sqrt(harm)/std::max(fundamental,1e-15);
 for(int h=2;h<=8;++h)std::cout<<','<<20.*std::log10(std::max(1e-15,std::hypot(re[h],im[h])/std::max(fundamental,1e-15)));
 std::cout<<'\n';
 }return 0;
}
int main(){if(int x=originalPreampSmoke())return x;
 std::cout<<"trial,cpu_light,voice,boost,stage,gain,hz,rms,peak,thd_pct,h2_dbc,h3_dbc,h4_dbc,h5_dbc,h6_dbc,h7_dbc,h8_dbc\n";
 if(int x=titanProbe<uhg::Engine>(false))return x;return titanProbe<uhg::LightEngine>(true);}
