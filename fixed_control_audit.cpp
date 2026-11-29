#include "Amp.h"
#include <iostream>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <numeric>
int main(int argc,char**argv){
 if(argc!=6)return 2; int control=atoi(argv[4]),g1=atoi(argv[5]);
 int model=atoi(argv[1]),section=atoi(argv[2]);double rate=atof(argv[3]),tau=6.283185307179586;
 std::cout<<"model,section,rate,quality,control,gain1,gain2,master,position,drive,frequency,fundamental,gain_db,thd_percent,dc,peak,nonfinite,elapsed_ms,bias,plate1,plate2,screen_current,supply\n";
 for(int quality:{0})for(int g2=0;g2<(control==0?11:1);++g2)for(int m=0;m<(control==0?11:1);++m)for(int pos=0;pos<(control==0?1:11);++pos)for(double drive:{.03})for(double f:{20.,31.5,50.,80.,125.,200.,315.,500.,800.,1000.,1600.,2500.,4000.,6300.,10000.,16000.,20000.}){
 if(f>=rate*.5)continue;
 uhg::Engine e;e.controls.light=quality==0;e.controls.eco=quality==1;e.controls.linkPower=false;e.controls.power=static_cast<uhg::PowerModel>(model<10?model:8);
 const uhg::PreampModel models[]={uhg::PreampModel::Jose,uhg::PreampModel::Peavey5150,uhg::PreampModel::DualRectifier,uhg::PreampModel::DualRectifier,uhg::PreampModel::VHT,uhg::PreampModel::EVH5150III,uhg::PreampModel::Jose,uhg::PreampModel::Jose,uhg::PreampModel::AC50,uhg::PreampModel::Jose,uhg::PreampModel::AC50,uhg::PreampModel::AC50,uhg::PreampModel::Jose,uhg::PreampModel::Jose,uhg::PreampModel::Jose};
 e.controls.preamp=models[model];e.controls.ac50.solver=0;e.controls.ac50.architecture=model==10?1:model==11?2:0;e.controls.joseArchitecture=model==12?uhg::JoseArchitecture::HBE:model==13?uhg::JoseArchitecture::Snorkler:model==14?uhg::JoseArchitecture::Molecular:uhg::JoseArchitecture::Stock;if(model==2)e.controls.rectoVoice=uhg::RectoVoice::EarlyRedVintage;
 if(model>=12)e.controls.power=uhg::PowerModel::Marshall; if(control==0){e.controls.gain=g1/10.;e.controls.joseGain2=g2/10.;e.controls.master=m/10.;}else{double v=pos/10.;switch(control){case 1:e.controls.bass=v;break;case 2:e.controls.mid=v;break;case 3:e.controls.treble=v;break;case 4:e.controls.presence=v;break;case 5:e.controls.resonance=v;break;}} e.controls.powerOnly=section==2||section==3||section==5;e.controls.inverterOnly=section==2;e.controls.benchDirect=section==3;e.controls.benchResistive=true;e.prepare(rate);
 uhg::AC50EQ eq;double re[10]{},im[10]{},dc=0,peak=0;int bad=0;int warm=int(rate*.15),n=int(rate)/std::gcd(int(rate*10),int(f*10))*10;n*=std::max(1,int(std::ceil(rate/f*12/n)));auto start=std::chrono::steady_clock::now();
 for(int i=0;i<warm+n;++i){double w=tau*f*i/rate,x=drive*std::sin(w),y=section==1?e.processPreampOnly(x):section==4?eq.process(x,1/rate,.5,.5,1,2,0):e.process(x);if(!std::isfinite(y)){++bad;y=0;}if(i<warm)continue;dc+=y;peak=std::max(peak,std::abs(y));for(int h=1;h<=10&&h*f<rate*.5;++h){re[h-1]+=y*std::cos(h*w);im[h-1]+=y*std::sin(h*w);}}
 double fund=2*std::hypot(re[0],im[0])/n,hs=0;for(int h=1;h<10&&(h+1)*f<rate*.5;++h)hs+=4*(re[h]*re[h]+im[h]*im[h])/(double(n)*n);
 double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 std::cout<<std::setprecision(10)<<model<<','<<section<<','<<rate<<','<<quality<<','<<control<<','<<g1<<','<<g2<<','<<m<<','<<pos<<','<<drive<<','<<f<<','<<fund<<','<<20*std::log10(std::max(1e-15,fund/drive))<<','<<(2*f<rate*.5?100*std::sqrt(hs)/std::max(1e-15,fund):NAN)<<','<<dc/n<<','<<peak<<','<<bad<<','<<elapsed<<','<<e.bias<<','<<e.measuredPlate1<<','<<e.measuredPlate2<<','<<e.measuredScreen<<','<<e.supply<<'\n';
 }}
