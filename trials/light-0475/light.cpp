#define UHG_ISOLATION
#include "Amp.h"
#include <cstdio>
#include <ctime>
#include <cmath>
using namespace uhg;
long long now(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1000000000LL+t.tv_nsec;}
void run(int q,int id,int rate,int full){
 LightEngine engines[5];for(auto& e:engines){auto& c=e.controls;c.light=q==1;c.eco=q==2;c.maxAccuracy=q==3;
 const int models[]={0,1,1,9,2,10,11,11,6,1};c.preamp=PreampModel(models[id]);
 if(id==1||id==2){c.joseArchitecture=id==1?BritishGoldArchitecture::Godzilla:BritishGoldArchitecture::Velociraptor;c.joseAdd=true;c.velociraptor.boost=true;}
 if(id==3)c.rectoVoice=AmericanDiamondVoice::VariableWattageModern;
 if(id==7)c.ac50.architecture=2;
 if(id==9)c.vintage.enabled=true;
 c.master=.4;c.gain=.7;c.joseGain2=.7;e.prepare(rate);}
 for(int b=0;b<48;b++){
 double x[128],y[128];
 if(b==22)for(auto& e:engines){e.controls.gain=.9;e.controls.treble=.7;}
 for(int i=0;i<128;i++){double t=(128*b+i)*6.283185307/rate;x[i]=(b<4?0.:b<14?.003:b<30?.1:b<36?.55:b<40?.005:0.)*(sin(t*220)+.3*sin(t*2033));}
 for(int k=0;k<5;k++){int j=(b+k)%5;auto& e=engines[j];const int masks[]={0,1,3,5,7};lightTest=masks[j];auto t=now();for(int i=0;i<128;i++){y[i]=full?e.process(x[i]):e.processPreampOnly(x[i]);if(!std::isfinite(y[i]))std::abort();}
 fprintf(stderr,"%d %d %d %d %d %lld %llu\n",lightTest,id,rate,full,b,now()-t,e.auditFeedbackExhausted);fwrite(y,sizeof(double),128,stdout);
 }}
}
int main(){for(int id=0;id<10;id++)for(int rate:{48000,96000})for(int full=0;full<2;full++)run(1,id,rate,full);}
