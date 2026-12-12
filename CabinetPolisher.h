#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include <algorithm>
namespace uhg {
struct CabinetPolisher {
 using Coeff=juce::dsp::IIR::ArrayCoefficients<float>;
 using Filter=juce::dsp::IIR::Filter<float>;
 std::array<Filter,2> mid,shelf,peak;
 std::array<float,2> hp1{},hp2{},lp1{},lp2{},lp3{};
 juce::SmoothedValue<float> gain,wet;
 float safetyGain=1.f;
 double rate=48000.;
 std::array<float,10> previous{};
 bool ready=false;
 void prepare(double sr,int block){
  rate=sr;hp1.fill(0);hp2.fill(0);lp1.fill(0);lp2.fill(0);lp3.fill(0);
  juce::dsp::ProcessSpec spec{sr,(juce::uint32)std::max(1,block),1};
  for(auto* bank:{&mid,&shelf,&peak})for(auto& f:*bank){
   *f.coefficients=Coeff::makePeakFilter(sr,1000.f,.9f,1.f);f.prepare(spec);f.reset();
  }
  gain.reset(sr,.03);gain.setCurrentAndTargetValue(1.f);
  wet.reset(sr,.02);wet.setCurrentAndTargetValue(0.f);
  safetyGain=1.f;ready=false;
 }
 static float compensation(const juce::MemoryBlock& bytes,double sr){
  juce::AudioFormatManager fm;fm.registerBasicFormats();
  std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(std::make_unique<juce::MemoryInputStream>(bytes,true)));
  if(!reader||reader->lengthInSamples<=0||reader->sampleRate<=0||sr<=0)return 1.f;
  int channels=std::clamp((int)reader->numChannels,1,2);
  double ratio=reader->sampleRate/sr;
  if(reader->lengthInSamples>4000000||reader->lengthInSamples/ratio>4000000)return 1.f;
  juce::AudioBuffer<float> input(channels,(int)reader->lengthInSamples);input.clear();
  if(!reader->read(&input,0,input.getNumSamples(),0,true,channels>1))return 1.f;
  juce::AudioBuffer<float> data;
  if(std::abs(ratio-1.)<1e-10)data=std::move(input);
  else{
   juce::MemoryAudioSource source(input,false);
   juce::ResamplingAudioSource resampler(&source,false,channels);
   int length=std::max(1,juce::roundToInt(input.getNumSamples()/ratio));
   data.setSize(channels,length);resampler.setResamplingRatio(ratio);
   resampler.prepareToPlay(length,reader->sampleRate);
   resampler.getNextAudioBlock({&data,0,length});resampler.releaseResources();
  }
  double maxEnergy=0.;
  for(int c=0;c<channels;++c){double e=0;for(int i=0;i<data.getNumSamples();++i){double v=data.getSample(c,i);if(!std::isfinite(v))return 1.f;e+=v*v;}maxEnergy=std::max(e,maxEnergy);}
  if(maxEnergy<1e-8)return 1.f;
  // JUCE 8.0.6 convolution normalises the largest channel energy to 0.125 RMS energy.
  const double norm=.125/std::sqrt(maxEnergy);
  int order=15;while((1<<order)<data.getNumSamples()&&order<19)++order;
  const int n=1<<order;juce::dsp::FFT fft(order);
  std::vector<float> bins(2*n);
  double power=0.,weights=0.;
  for(int c=0;c<channels;++c){
   std::fill(bins.begin(),bins.end(),0.f);
   std::copy_n(data.getReadPointer(c),std::min(n,data.getNumSamples()),bins.data());
   fft.performFrequencyOnlyForwardTransform(bins.data());
   for(int i=1;i<n/2;++i){
    double f=i*sr/n;if(f<60.||f>8000.)continue;
    double w=1./f/(1.+std::pow(100./f,4))/(1.+std::pow(f/5000.,4));
    double m=bins[i]*norm;power+=w*m*m;weights+=w;
   }
  }
  if(weights<=0.||power<=1e-16)return 1.f;
  return std::clamp((float)std::sqrt(weights/power),.25118864f,7.94328235f);
 }
 template<class Param> void process(juce::AudioBuffer<float>& b,Param v,bool cabOn,float irGain){
  const bool filters=v("Cab Filters")>.5f;
  gain.setTargetValue(cabOn?(v("Cab Auto Gain")>.5f?irGain:1.f)*juce::Decibels::decibelsToGain(v("Cab Trim")):1.f);
  wet.setTargetValue(filters?1.f:0.f);
  if(!cabOn&&!filters&&!gain.isSmoothing()&&!wet.isSmoothing())return;
  std::array<float,10> p{v("Cab HPF"),v("Cab HP Slope"),v("Cab LPF"),v("Cab LP Slope"),v("Cab LP Resonance"),v("Cab Mid Frequency"),v("Cab Mid Gain"),v("Cab Mid Q"),v("Cab Shelf Frequency"),v("Cab Shelf Gain")};
  if(!ready||p!=previous){
   const auto clamp=[&](float f){return juce::jlimit(20.f,(float)rate*.45f,f);};
   const auto m=Coeff::makePeakFilter(rate,clamp(p[5]),p[7],juce::Decibels::decibelsToGain(p[6]));
   const auto sh=Coeff::makeHighShelf(rate,clamp(p[8]),.7071f,juce::Decibels::decibelsToGain(p[9]));
   const auto pk=Coeff::makePeakFilter(rate,juce::jlimit(20.f,(float)rate*.43f,p[2]*.82f),2.f,juce::Decibels::decibelsToGain(.12f*p[4]));
   for(int c=0;c<2;++c){*mid[c].coefficients=m;*shelf[c].coefficients=sh;*peak[c].coefficients=pk;}
   previous=p;ready=true;
  }
  const float hp=std::exp(-2.f*juce::MathConstants<float>::pi*p[0]/(float)rate);
  const float lp=std::exp(-2.f*juce::MathConstants<float>::pi*p[2]/(float)rate);
  const int hs=(int)p[1]+1,ls=(int)p[3]+1;
  for(int i=0;i<b.getNumSamples();++i){
   const float g=gain.getNextValue(),mix=wet.getNextValue();
   for(int c=0;c<std::min(2,b.getNumChannels());++c){
    float x=b.getSample(c,i)*g,dry=x;
    hp1[c]=hp*hp1[c]+(1-hp)*x;x-=hp1[c];
    hp2[c]=hp*hp2[c]+(1-hp)*x;if(hs==2)x-=hp2[c];
    x=mid[c].processSample(x);x=shelf[c].processSample(x);x=peak[c].processSample(x);
    lp1[c]=lp*lp1[c]+(1-lp)*x;lp2[c]=lp*lp2[c]+(1-lp)*lp1[c];lp3[c]=lp*lp3[c]+(1-lp)*lp2[c];
    x=ls==1?lp1[c]:ls==2?lp2[c]:lp3[c];
    b.setSample(c,i,mix==0.f?dry:dry+(x-dry)*mix);
   }
  }
 }
 // Linked sample-peak protection; zero extra latency, instantaneous attack.
 void protect(juce::AudioBuffer<float>& b,bool enabled){
  if(!enabled){safetyGain=1.f;return;}
  constexpr float ceiling=.891250938f;
  const float release=std::exp(-1.f/(.08f*(float)rate));
  for(int i=0;i<b.getNumSamples();++i){
   float p=0.f;
   for(int c=0;c<b.getNumChannels();++c){float x=b.getSample(c,i);if(!std::isfinite(x)){x=0.f;b.setSample(c,i,x);}p=std::max(p,std::abs(x));}
   float target=p>ceiling?ceiling/p:1.f;
   safetyGain=std::min(target,1.f-(1.f-safetyGain)*release);
   for(int c=0;c<b.getNumChannels();++c)b.setSample(c,i,b.getSample(c,i)*safetyGain);
  }
 }
};
}
