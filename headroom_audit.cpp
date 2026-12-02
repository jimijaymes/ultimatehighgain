#include "Plugin.cpp"
#include <iostream>
#include <iomanip>
#include <cmath>
int main(int argc,char**argv){
 juce::ScopedJuceInitialiser_GUI init;
 int amp=argc>1?std::atoi(argv[1]):0; constexpr int fs=48000,n=240;constexpr double tau=6.283185307179586;
 std::cout<<std::setprecision(12)<<"amp,mode,gain,hz,input_db,window,peak,rms,fund,thd,dc,nonfinite,dry_error,above_one\n";
 for(int mode:{0,1,2,4,5})for(float gain:{.2f,.5f,1.f})for(int hz:{100,1000,4000})for(int db:{-36,-24,-18,-12,-6,0,3,6,12,18,24,30,36}){
 auto p=std::make_unique<Processor>();auto set=[&](const char* id,float x){auto* a=p->state.getParameter(id);a->setValueNotifyingHost(a->convertTo0to1(x));};
 set("Amp",amp);set("Signal check",mode);set("CPU mode",0);set("Gain",gain);set("Master",.5);set("Input trim",0);set("Output",0);set("Cabinet",0);p->prepareToPlay(fs,n);
 juce::AudioBuffer<float> b(p->getTotalNumOutputChannels(),n);juce::MidiBuffer midi;int pos=0;
 auto window=[&](int blocks,double level,int label){double peak=0,ss=0,sum=0,re[11]={},im[11]={},err=0;int bad=0,above=0;for(int j=0;j<blocks;++j){for(int i=0;i<n;++i){float x=level*std::sin(tau*hz*(pos+i)/fs);for(int c=0;c<b.getNumChannels();++c)b.setSample(c,i,x);}p->processBlock(b,midi);for(int i=0;i<n;++i){double ph=tau*hz*(pos+i)/fs,y=b.getSample(0,i);if(!std::isfinite(y)){++bad;continue;}peak=std::max(peak,std::abs(y));above+=std::abs(y)>1.;ss+=y*y;sum+=y;err=std::max(err,std::abs(y-double(float(level*std::sin(ph)))));for(int h=1;h<=10&&h*hz<fs/2;++h){re[h]+=y*std::cos(h*ph);im[h]+=y*std::sin(h*ph);}}pos+=n;}double den=blocks*n,f=std::hypot(re[1],im[1]),harm=0;for(int h=2;h<=10;++h)harm+=re[h]*re[h]+im[h]*im[h];if(label>=0)std::cout<<amp<<','<<mode<<','<<gain<<','<<hz<<','<<db<<','<<label<<','<<peak<<','<<std::sqrt(ss/den)<<','<<2*f/den<<','<<std::sqrt(harm)/std::max(f,1e-15)<<','<<sum/den<<','<<bad<<','<<err<<','<<above<<'\n';};
 double level=std::pow(10.,db/20.);window(20,.01,-1);window(20,.01,0);window(40,level,-1);window(20,level,1);for(int j=2;j<=6;++j)window(20,.01,j);p->releaseResources();
 }
}
