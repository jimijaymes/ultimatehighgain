#include "Amp.h"
#include <cstdio>
#include <ctime>
#include <vector>
using namespace uhg;
long long ns(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1000000000LL+t.tv_nsec;}
int main(){
 for(int id=0;id<10;id++)for(int full=0;full<2;full++){
 std::vector<Engine> es(6);
 for(int j=0;j<6;j++){
 auto& e=es[j];auto& c=e.controls;c.preamp=PreampModel((int[]){0,1,1,9,2,10,11,11,11,6}[id]);
 if(id==1||id==2){c.joseArchitecture=id==1?BritishGoldArchitecture::Godzilla:BritishGoldArchitecture::Velociraptor;c.joseAdd=true;c.velociraptor.boost=true;}
 if(id==3)c.rectoVoice=AmericanDiamondVoice::VariableWattageModern;
 if(id>=6&&id<=8)c.ac50.architecture=id==6?0:id==7?2:4;
 c.maxAccuracy=j>=4;c.gain=.7;c.joseGain2=.7;c.master=.4;e.prepare(48000);}
 for(int b=0;b<80;b++){
 double y[6][128],x[128];long long cost[6];
 for(int i=0;i<128;i++){int k=b*128+i;x[i]=(b<4?0.:b<32?.003:b<64?.1:b<72?.65:0.)*sin(6.283185307179586*k/48);}
 for(int k=0;k<6;k++){
 int j=(b+k)%6;detailedTrialMask=j<4?j:(j==4?0:3);auto& e=es[j];
 auto t=ns();for(int i=0;i<128;i++){y[j][i]=full?e.process(x[i]):e.processPreampOnly(x[i]);if(!std::isfinite(y[j][i]))return 1;}cost[j]=ns()-t;}
 for(int j=0;j<6;j++){fprintf(stderr,"%d %d %d %d %lld\n",id,full,b,j,cost[j]);fwrite(y[j],sizeof(double),128,stdout);}
 }}}
