#define UHG_ISOLATION
#include "Amp.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace uhg;
void run(int id,int rate,bool full){
 LightEngine e;auto& c=e.controls;c.light=true;
 const int models[]={0,1,1,9,2,10,11,11,6,1};c.preamp=PreampModel(models[id]);
 if(id==1||id==2){c.joseArchitecture=id==1?BritishGoldArchitecture::Godzilla:BritishGoldArchitecture::Velociraptor;c.joseAdd=true;c.velociraptor.boost=true;}
 if(id==3)c.rectoVoice=AmericanDiamondVoice::VariableWattageModern;
 if(id==7)c.ac50.architecture=2;
 if(id==9)c.vintage.enabled=true;
 c.master=.4;c.gain=.7;c.joseGain2=.7;e.prepare(rate);

 char name[32];std::snprintf(name,sizeof name,"%d.noise",rate);
 FILE* input=std::fopen(name,"rb");if(!input)std::abort();
 for(int i=0;i<rate/2;i++){
   if(i==rate/4){c.gain=.9;c.treble=.7;}
   double x;if(std::fread(&x,sizeof x,1,input)!=1)std::abort();
   double y=full?e.process(x):e.processPreampOnly(x);
   if(!std::isfinite(y))std::abort();
   std::fwrite(&y,sizeof y,1,stdout);
 }
 std::fclose(input);
 std::fprintf(stderr,"%d %d %d %llu\n",id,rate,int(full),e.auditFeedbackExhausted);
}
int main(){
 for(int id=0;id<10;id++)for(int rate:{44100,48000,96000})for(bool full:{false,true})run(id,rate,full);
}
