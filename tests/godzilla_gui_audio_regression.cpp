#ifndef JucePlugin_Name
#define JucePlugin_Name "Ultimate High Gain audio regression"
#endif
#include "../Plugin.cpp"
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
int main(int argc,char**argv){
 juce::ScopedJuceInitialiser_GUI init;
 constexpr int fs=48000,block=256,W=8192,N=4800;constexpr double pi=3.141592653589793;
 std::ofstream meta("cases.csv"), audio("audio.f32",std::ios::binary);
 meta<<"cpu,signal,stage,voice,tight,gain,stimulus,input_peak,editor,latency\n";
 for(int cpu:{0,1})for(int signal:{2,0})for(int stage:{1,2,3})for(int voice:{0,1,2})for(int tight:{0,1})for(double gain:{.5,.85})for(int stim:{0,1,2}){
 Processor p;auto set=[&](const char* id,float val){auto* a=p.state.getParameter(id);if(!a)throw std::runtime_error(id);a->setValueNotifyingHost(a->convertTo0to1(val));};
 set("Amp",0);set("British Gold Architecture",2);set("Godzilla Boost Mode",stage);set("Godzilla Stage Voicing",voice);set("Godzilla Smooth",0);set("Godzilla Feel / Tight",tight);set("Godzilla Circuit",0);set("Godzilla Boost Level",.2f);set("Godzilla Saturation Trim",.5f);set("Gain",gain);set("Gain 2",gain);set("Godzilla Gain 1 Bright",2);set("Godzilla Gain 2 Bright",2);set("Bass",.5f);set("Mid",.5f);set("Treble",.5f);set("Presence",.5f);set("Resonance",.5f);set("Master",.25f);set("British Gold Clipping",0);set("Link power",1);set("Cabinet",0);set("Input Trim",0);set("Output",0);set("CPU mode",cpu);set("Processing mode",0);set("Anti-aliasing",1);set("Signal check",signal);
 // Check all raw parameter values before/after editor construction on one representative case per configuration.
 bool open=(stim==0);std::unique_ptr<juce::AudioProcessorEditor> e;
 if(open){std::vector<float> before;for(auto* v:p.getParameters())before.push_back(v->getValue());e.reset(p.createEditor());for(int i=0;i<p.getParameters().size();i++)if(std::abs(before[i]-p.getParameters()[i]->getValue())>1e-7){std::cerr<<"Editor changed parameter "<<p.getParameters()[i]->getName(128)<<"\n";return 3;}}
 p.setRateAndBufferSizeDetails(fs,block);p.prepareToPlay(fs,block);juce::MidiBuffer midi;juce::AudioBuffer<float> b(2,block);int written=0;double amp=.15/(.775*std::sqrt(2.)/std::pow(10.,-14./20.));if(stim==2)amp*=2;
 for(int pos=0;pos<W+N;pos+=block){for(int i=0;i<block;i++){double t=(pos+i)/double(fs),x=0;if(stim==0)x=std::sin(2*pi*1000*t);if(stim==1)x=.5*(std::sin(2*pi*400*t)+std::sin(2*pi*1100*t));if(stim==2){double env=std::exp(-8*std::fmod(t,.08));x=env*(.55*std::sin(2*pi*100*t)+.25*std::sin(2*pi*200*t)+.12*std::sin(2*pi*300*t)+.08*std::sin(2*pi*700*t));}for(int ch=0;ch<2;ch++)b.setSample(ch,i,float(amp*x));}p.processBlock(b,midi);for(int i=0;i<block;i++){int k=pos+i;if(k<W||k>=W+N)continue;float y=b.getSample(0,i);if(!std::isfinite(y))return 2;audio.write(reinterpret_cast<char*>(&y),sizeof y);written++;}}
 if(written!=N)return 4;meta<<cpu<<','<<signal<<','<<stage<<','<<voice<<','<<tight<<','<<gain<<','<<stim<<','<<(stim==2?.30:.15)<<','<<open<<','<<p.getLatencySamples()<<'\n';e.reset();p.releaseResources();
 }
 std::cout<<"Finished 432 audio cases\n";return 0;
}
