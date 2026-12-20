// Compile this same source separately with -I pointing at each revision.
// No arguments writes raw native doubles to stdout for binary comparison on Linux.
// IDs 0-4 Diamond, 5-8 Velociraptor, 9-11 Gold, 12 and 20-25 American Diamond,
// 13 stock 80s, 14-19 legacy model indices 2-7. See the release audit for details.
#include "Amp.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
using namespace uhg;
using clocktype=std::chrono::steady_clock;
int main(int argc,char**argv){
 bool check=argc==1;
 int n=check?2048:atoi(argv[1]);
 for(int rate:{48000,44100,96000})for(int full=0;full<=1;full++)for(int q=0;q<4;q++)for(int id=0;id<26;id++){
 if(!check&&(rate!=48000||full||q!=2||(id>13&&id!=19)))continue;
 Engine e;auto& c=e.controls;
 c.eco=q==0;c.light=q==1;c.maxAccuracy=q==3;c.gain=.76;c.master=.57;
 if(id<5){c.preamp=PreampModel::BritishDiamond;c.ac50.architecture=id;}
 else if(id<9){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.velociraptor.boost=id%2;c.velociraptor.voicing=VelociraptorVoicing(id>=7);}
 else if(id<=11){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture(id==9?2:id==10?5:6);c.joseAdd=true;}
 else if(id==12||id>=20){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice(id==12?1:id-12);}
 else if(id>13)c.preamp=PreampModel(id-12);
 e.prepare(rate);
 double sum=0;auto start=clocktype::now();double buf[2048];
 for(int i=0;i<n;i++){
 if(check&&i&&i%128==0&&i<1536){int k=i/128;c.bass=(k%5)*.25;c.treble=1-c.bass;c.mid=k*.08;c.master=(k%4)/3.;c.presence=c.mid;c.gain=(k%6)/5.;c.ac50.depth={k%5,(k+2)%5};c.ac50.eq={k%4,(k+1)%4};c.ac50.masterBypass=k%2;c.velociraptor.smooth=k%2;c.velociraptor.bright=k%3==1;c.velociraptor.boost=k%4<2;c.velociraptor.voicing=VelociraptorVoicing(k%8<4);}
 double x=(check&&i>=1536)?0.:(sin(i*.051)+.35*sin(i*.293))*(check&&i>950?.7:.12);
 double y=full?e.process(x):e.processPreampOnly(x);
 if(!std::isfinite(y))return 3;
 if(check)buf[i]=y;sum+=y*y;
 }
 if(check)fwrite(buf,sizeof(double),n,stdout);
 else printf("%d %.4f %.8g\n",id,std::chrono::duration<double,std::nano>(clocktype::now()-start).count()/n,sum);
 }}
