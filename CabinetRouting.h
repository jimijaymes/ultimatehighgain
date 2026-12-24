#pragma once
#include "CabinetMix.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

namespace uhg {
class CabinetRouting {
 using Conv=juce::dsp::Convolution;
 struct Update {
  juce::AudioBuffer<float> stereo,side;
  double rate=0;
 };
 struct Slot {
  Conv mono;
  juce::SpinLock lock;
  std::unique_ptr<Update> pending;
  bool dirty=false,loaded=false;
 };
 CabinetMix mixer;
 Conv linked;
 Slot left,right;
 int previous=0;
 void accept(Slot& s){
  juce::SpinLock::ScopedTryLockType guard(s.lock);
  if(!guard.isLocked()||!s.dirty)return;
  s.dirty=false;
  s.loaded=s.pending!=nullptr;
  if(!s.loaded)return;
  auto& u=*s.pending;
  if(&s==&left)
   linked.loadImpulseResponse(std::move(u.stereo),u.rate,Conv::Stereo::yes,Conv::Trim::no,Conv::Normalise::yes);
  s.mono.loadImpulseResponse(std::move(u.side),u.rate,Conv::Stereo::no,Conv::Trim::no,Conv::Normalise::yes);
 }
public:
 // Decode on the loader thread. The audio thread only transfers ownership
 // into JUCE's convolution queue. Replaced updates die on the loader thread.
 bool queue(const juce::MemoryBlock& bytes,bool isRight){
  std::unique_ptr<Update> u;
  if(bytes.getSize()){
   juce::AudioFormatManager fm;fm.registerBasicFormats();
   std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(
    std::make_unique<juce::MemoryInputStream>(bytes,false)));
   if(!r||r->sampleRate<=0||r->numChannels<1||r->lengthInSamples<=0||r->lengthInSamples>16777216)return false;
   const int n=(int)r->lengthInSamples;
   u=std::make_unique<Update>();u->rate=r->sampleRate;
   u->stereo.setSize(r->numChannels>1?2:1,n);
   if(!r->read(&u->stereo,0,n,0,true,true))return false;
   u->side.setSize(1,n);
   u->side.copyFrom(0,0,u->stereo,isRight?u->stereo.getNumChannels()-1:0,0,n);
   if(isRight)u->stereo.setSize(0,0);
  }
  auto& s=isRight?right:left;
  juce::SpinLock::ScopedLockType guard(s.lock);
  s.pending.swap(u);s.dirty=true;
  return true;
 }
 void prepare(double sr,int n,int channels){
  accept(left);accept(right);
  mixer.prepare(sr);
  linked.prepare({sr,(juce::uint32)n,(juce::uint32)channels});
  for(auto* s:{&left,&right})s->mono.prepare({sr,(juce::uint32)n,1});
  previous=0;
 }
 int begin(bool enabled,bool split,bool stereo){
  accept(left);accept(right);
  // Until R is assigned, retain the original linked response.
  const bool pair=split&&stereo&&right.loaded;
  const int mode=!enabled?0:pair?2:left.loaded?1:0;
  if(mode!=previous){
   mixer.reset();
   if(mode==1)linked.reset();
   if(mode==2){left.mono.reset();right.mono.reset();}
   previous=mode;
  }
  return mode;
 }
 // Each mono convolution owns its history. Only the host accepts changes and mixes.
 void processSide(int ch,float* data,int frames){
  auto& slot=ch?right:left;
  if(!slot.loaded)return;
  float* samples[]={data};
  juce::dsp::AudioBlock<float> side(samples,1,(size_t)frames);
  slot.mono.process(juce::dsp::ProcessContextReplacing<float>(side));
 }
 bool finish(juce::AudioBuffer<float>& b,int mode,CabMixSettings mix){
  if(!mode)return false;
  if(mode==1){
   juce::dsp::AudioBlock<float> block(b);
   linked.process(juce::dsp::ProcessContextReplacing<float>(block));
  }
  if(mode==2&&left.loaded)
   mixer.process(b.getWritePointer(0),b.getWritePointer(1),b.getNumSamples(),mix);
  else mixer.reset();
  return true;
 }
 bool process(juce::AudioBuffer<float>& b,bool enabled,bool split,CabMixSettings mix={}){
  const int mode=begin(enabled,split,b.getNumChannels()==2);
  if(mode==2)for(int ch=0;ch<2;ch++)processSide(ch,b.getWritePointer(ch),b.getNumSamples());
  return finish(b,mode,mix);
 }
};
}
