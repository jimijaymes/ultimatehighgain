#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <array>
#include <numeric>
using namespace uhg;
struct Meter{double sum=0,sq=0,peak=0;std::array<double,10> re{},im{};void add(double y,double ph,int hz){sum+=y;sq+=y*y;peak=std::max(peak,std::abs(y));for(int h=1;h<=10&&h*hz<24000;++h){re[h-1]+=y*cos(h*ph);im[h-1]+=y*sin(h*ph);}}void print(int n){double f=hypot(re[0],im[0])*sqrt(2.)/n,hs=0;for(int h=1;h<10;++h)hs+=2*(re[h]*re[h]+im[h]*im[h])/(double(n)*n);std::cout<<','<<sum/n<<','<<sqrt(std::max(0.,sq/n-pow(sum/n,2)))<<','<<peak<<','<<f<<','<<(f>1e-12?100*sqrt(hs)/f:-1);for(int h=1;h<10;++h)std::cout<<','<<hypot(re[h],im[h])*sqrt(2.)/n;}};
void run(int p,int modern,int pre,int g1,int g2,int master,int pad,int hz,double drive,int path){
 Engine e,pi;auto& c=e.controls;c.linkPower=false;c.power=static_cast<PowerModel>(p);c.ac50Modern=modern;c.light=true;c.eco=false;c.presence=c.resonance=.5;c.master=1.;c.powerOnly=true;c.preamp=PreampModel::DualRectifier;c.inverterOnly=path==1;e.prepare(48000);
 Engine a;auto& b=a.controls;b.preamp=pre<=3?PreampModel::AC50:pre==6?PreampModel::Peavey5150:PreampModel::DualRectifier;b.ac50.architecture=std::min(pre,2);b.ac50.lateTight=pre==3;b.ac50.channelVolume=pow(10.,pad/20.);b.rectoVoice=pre==4?RectoVoice::EarlyOrange:RectoVoice::EarlyRed;b.gain=g1*.1;b.joseGain2=g2*.1;b.presence=.5;b.light=true;a.prepare(48000);
 int warm=24000,n=4800;Meter in,out;double lo=1e9,hi=0,ip1=0,ip2=0;bool ok=true;auto start=std::chrono::steady_clock::now();
 for(int i=0;i<warm+n;++i){double ph=6.283185307179586*hz*i/48000.;double v=pre<0?drive*sqrt(2.)*sin(ph):a.preampOnlyStep(drive*sin(ph))*30./0.251188643150958*(pre<=3?audioPot(master*.1):pow(master*.1,2));double y=e.step(v/5.493063/(p==8&&modern?.7943282347242815:1.));if(!std::isfinite(v)||!std::isfinite(y)){ok=false;break;}if(i>=warm){in.add(v,ph,hz);out.add(path==1?y*100./.251188643150958:y,ph,hz);lo=std::min(lo,e.supply);hi=std::max(hi,e.supply);ip1+=e.measuredPlate1;ip2+=e.measuredPlate2;}}
 std::cout<<p<<','<<modern<<','<<pre<<','<<g1<<','<<g2<<','<<master<<','<<pad<<','<<hz<<','<<drive<<','<<path;in.print(n);out.print(n);std::cout<<','<<lo<<','<<hi<<','<<ip1/n<<','<<ip2/n<<','<<ok<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
}
int main(int argc,char**argv){int p=atoi(argv[1]),modern=atoi(argv[2]),pre=atoi(argv[3]);std::cout<<std::setprecision(10)<<"power,modern,pre,g1,g2,master,pad_db,hz,drive,path";for(auto s:{"in","out"}){for(auto k:{"dc","rms","peak","fund","thd"})std::cout<<','<<s<<'_'<<k;for(int h=2;h<=10;++h)std::cout<<','<<s<<"_h"<<h;}std::cout<<",bplus_min,bplus_max,plate1_mean,plate2_mean,finite,seconds\n";
 if(pre<0){for(int path:{0,1})for(int hz:{80,1000,4000})for(double v:{.01,.1,.25,.775,1.,2.,3.,4.,6.,8.,10.,12.,16.,20.,24.,32.,40.,50.,64.,80.})run(p,modern,pre,0,0,10,0,hz,v,path);}
 else {for(int g:{2,5,8,10})for(int mv=0;mv<=10;++mv)for(int pad:{0,-3,-6,-12,-18,-24}){if((pre==0||pre>=4)&&pad!=0)continue;for(double d:{.002,.02})run(p,modern,pre,g,g,mv,pad,1000,d,0);}if(pre>0&&pre<4)for(int g1=0;g1<=10;++g1)for(int g2=0;g2<=10;++g2)for(int pad:{0,-12,-24})run(p,modern,pre,g1,g2,5,pad,1000,.02,0);}
}
