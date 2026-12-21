#ifndef JucePlugin_Name
#define JucePlugin_Name "Ultimate High Gain routing test"
#endif
#include "Plugin.cpp"
#include <iostream>
#include <stdexcept>

static void require(bool ok,const char* message){
 if(!ok)throw std::runtime_error(message);
}

static void impulse(juce::File file,int l,int r){
 juce::WavAudioFormat format;
 auto stream=file.createOutputStream();
 require(stream!=nullptr,"temporary WAV");
 std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(stream.get(),48000.,2,24,{},0));
 require(writer!=nullptr,"writer");
 stream.release();
 juce::AudioBuffer<float> b(2,128);b.clear();
 b.setSample(0,l,.75f);b.setSample(1,r,.75f);
 require(writer->writeFromAudioSampleBuffer(b,0,128),"write impulse");
}

static void set(Processor& p,const char* id,float x){
 auto* param=p.state.getParameter(id);
 param->setValueNotifyingHost(param->convertTo0to1(x));
}

static void verifyIR(Processor& p,bool split,int l,int r){
 p.cab.prepare(48000.,128,2);
 juce::AudioBuffer<float> b(2,128);b.clear();
 for(int ch=0;ch<2;++ch)b.setSample(ch,0,1.f);
 require(p.cab.process(b,true,split),"cabinet bypassed");
 for(int ch=0;ch<2;++ch){
  const auto* x=b.getReadPointer(ch);
  const int pos=ch?r:l;
  require(std::abs(x[pos])>.001f,"missing impulse");
  for(int i=0;i<128;++i)if(i!=pos)require(std::abs(x[i])<.0001f,"unexpected impulse");
 }
}

int main(){
 juce::ScopedJuceInitialiser_GUI init;
 juce::MemoryBlock saved;
 {
  juce::TemporaryFile a(".wav"),b(".wav");
  impulse(a.getFile(),3,9);impulse(b.getFile(),15,22);
  auto p=std::make_unique<Processor>();
  p->loadIR(a.getFile());p->loadIR(b.getFile(),true);
  set(*p,"Amp routing",1);set(*p,"Cab routing",1);
  verifyIR(*p,false,3,9);verifyIR(*p,true,3,22);
  set(*p,"IR A Pan",0);set(*p,"IR A Level",-6);
  set(*p,"IR B Pan",-100);set(*p,"IR B Level",-60);
  p->getStateInformation(saved);
 }
 auto p=std::make_unique<Processor>();
 p->setStateInformation(saved.getData(),(int)saved.getSize());
 require(p->v("Amp routing")==1&&p->v("Cab routing")==1,"routing recall");
 verifyIR(*p,true,3,22);
 require(std::abs(p->v("IR A Pan"))<.01f&&std::abs(p->v("IR A Level")+6)<.01f
         &&p->v("IR B Pan")==-100&&p->v("IR B Level")==-60,"IR mixer recall");
 p->prepareToPlay(48000,128);
 set(*p,"Signal check",1);set(*p,"Cabinet",1);
 juce::AudioBuffer<float> impulseIn(2,128);impulseIn.clear();
 impulseIn.setSample(0,0,.2f);impulseIn.setSample(1,0,.2f);
 juce::MidiBuffer empty;
 p->processBlock(impulseIn,empty);
 require(std::abs(impulseIn.getSample(0,3))>1.e-5f,"missing centred A");
 for(int i=0;i<128;i++){
  require(std::abs(impulseIn.getSample(0,i)-impulseIn.getSample(1,i))<1.e-5f,"centre mismatch");
  if(i!=3)require(std::abs(impulseIn.getSample(0,i))<1.e-5f,"muted B leaked");
 }
 set(*p,"Signal check",1);set(*p,"Cabinet",0);
 juce::MidiBuffer midi;
 juce::AudioBuffer<float> audio(2,128);
 auto render=[&](){
  audio.clear();
  audio.setSample(0,0,.25f);audio.setSample(1,0,.125f);
  p->processBlock(audio,midi);
 };
 render();
 require(audio.getSample(0,0)!=0&&audio.getSample(0,0)==audio.getSample(1,0),"mono feed");
 set(*p,"Amp routing",0);render();
 require(audio.getSample(0,0)==2*audio.getSample(1,0),"stereo feed");
 p->releaseResources();
 std::cout<<"Stereo/mono, L/R impulse positions and embedded recall passed\n";
}
