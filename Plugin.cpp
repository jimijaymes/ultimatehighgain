#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "MixedRate.h"
#include "CabinetPolisher.h"
#include "CabinetRouting.h"
#include "PowerEdition.h"
static juce::String displayParameterName(const char* id){return juce::String(id);}
static juce::String controlLabel(const char* id){juce::String n(id);if(n=="Anti-aliasing")return "Oversampling";if(n=="OS filter")return "OS filter";if(n=="British Diamond 30 cathode")return "Cathode resistor";for(const auto* prefix:{"American White Modern ","British Diamond ","American Diamond ","British Gold ","Godzilla ","Chemistry ","Jose "})if(n.startsWith(prefix))return n.substring(juce::String(prefix).length());return n;}

class Processor final : public juce::AudioProcessor {
 using AP=juce::AudioProcessorValueTreeState;
 static AP::ParameterLayout layout(){ AP::ParameterLayout p;
 auto choice=[&](const char* id,juce::StringArray names,int d=0){p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{id,1},displayParameterName(id),names,d));};
 auto knob=[&](const char* id,float d){p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},displayParameterName(id),0.f,1.f,d));};
 choice("CPU mode",{"Standard","Economy","Light","Max"},0); choice("Anti-aliasing",{"1x","2x","4x"},1); choice("OS filter",{"Short FIR","HIIR"},0); choice("Processing mode",{"Low Latency","Normal","Offline"},0); choice("Signal check",{"Full amp","Dry input","Preamp only","No feedback","Phase inverter only","Power amp only"},0); choice("Amp",{"British Gold","American White","American Diamond","American Tight","American White Modern","British Diamond","Emerald"}); choice("British Diamond architecture",{"Classic","Cascade","High Gain","Boutique","Boutique High Gain"});choice("Vintage cathode",{"Split","Shared"},0);choice("Vintage coupling",{"2.2 nF","4.7 nF","10 nF","22 nF"},0);choice("Vintage bright",{"Off","47 pF","100 pF","220 pF","270 pF","470 pF","680 pF","1 nF","2.2 nF","4.7 nF","5 nF"},9);choice("Vintage mixer",{"270k","300k","470k"},2);choice("Vintage peaker",{"Off","270 pF","470 pF","500 pF"},3);choice("Vintage V2 bypass",{"Off","680 nF","4.7 uF","330 uF"},1);choice("Vintage stack",{"Lead","Bass","Super"},0);choice("Vintage boost",{"Off","Partial","Full"},0);choice("Vintage mid pot",{"25k","50k"},0);choice("Vintage NFB",{"27k","47k","68k","100k","Off"},3);choice("Vintage presence cap",{"100 nF","680 nF"},0);choice("Vintage wattage",{"100W","50W"},0);choice("Vintage PI fizz",{"47 pF","100 pF"},0);choice("Vintage master",{"Bypass","On"},0);choice("British Gold Architecture",{"80s","Jose","Godzilla","Custom High Gain","Chemistry","Vintage","Velociraptor"}); choice("American Diamond architecture",{"Early 90s two-channel","Variable Wattage","Multi-channel"},0); choice("American Diamond channel",{"Orange / Ch 2 / Ch 3","Red / Ch 3 / Ch 4"},1); choice("American Diamond voicing",{"Vintage","Modern","Raw"},1); choice("American White Modern channel",{"Blue","Red","EL34 Blue","Covert Blue","Covert Red"}); choice("Reactive load",{"I - 95 Hz","II - 120 Hz"},0); choice("Power amp",{"British Gold","American White","American Diamond Vintage","American Diamond Modern","American Tight","American White Modern","American Diamond Mini","British Diamond 30","British Diamond 50","American Grey","Boutique"}); p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"Link power",1},"Link power",true)); choice("Valve rectifier type",{"GZ34","5V4G"},0); choice("British Diamond 30 cathode",{"47 ohm","50 ohm","80 ohm","82 ohm"}); choice("Tube",{"EL34","EL84","6L6GC","Native","KT88","KT77"},3); choice("Cold bias",{"Native","1.5k","4.7k","10k","22k","39k","47k"}); choice("Bypass cap",{"Native","Off","0.68u","1u","22u"}); choice("Godzilla Boost Mode",{"Reduced","Normal","Boost I","Boost II"},1); choice("British Gold Clipping",{"Off","20V","12V","Asymmetric","Reverse asymmetric","Soft Asymmetric"},0);
 for(auto id:{"Gain","Gain 2","Bass","Mid","Treble","Presence"})knob(id,.5f); knob("Volume",1.f); knob("Godzilla Saturation Trim",.67f); choice("Godzilla Gain 1 Bright",{"Off","270 pF","750 pF","2.7 nF","100 pF"},2); choice("Godzilla Gain 2 Bright",{"Off","270 pF","750 pF","2.7 nF","100 pF"},2); choice("Godzilla Circuit",{"Standard","Chupa","Crunch","Titan"},0);choice("Chemistry Edge",{"Off","1 nF","2.2 nF"},0);choice("Chemistry Clipping",{"60s / Off","80s / 24V","Modern / 15V","Custom asymmetric","Reverse asymmetric"},0); knob("Resonance",0.f); knob("British Diamond Damping",.5f); choice("Bright cap",{"Off","100 pF","220 pF","470 pF","1 nF","2.2 nF","4.7 nF","5 nF","Native","270 pF"},8); choice("Clip position",{"Classic / pre EQ","Custom / post EQ","SAT / post EQ master"},0); knob("Master",.25f);knob("British Diamond Cut",.5f);knob("British Diamond Edge",.5f);knob("British Diamond Level",.5f);choice("British Diamond Tone",{"360 pF","560 pF","1 nF","2.2 nF","4.7 nF","10 nF"},5);choice("British Diamond Cut mode",{"Bypass","On"},0); choice("Master taper",{"Authentic","Uniform"},0); p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"Output",1},"Output",juce::NormalisableRange<float>(-24.f,24.f,.1f),0.f,juce::AudioParameterFloatAttributes().withLabel("dB"))); p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"Input Trim",1},"Input Trim",juce::NormalisableRange<float>(-24.f,24.f,.1f),0.f,juce::AudioParameterFloatAttributes().withLabel("dB")));
 for(auto id:{"Spongy","Tube rectifier","Cabinet","Jose Extra Gain Stage","British Gold low input","Godzilla Feel / Tight","Chemistry Feel"})p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id,1},displayParameterName(id),juce::String(id)=="Godzilla Feel / Tight")); for(auto id:{"Hi Gain","Boost","Edge","Shift"})p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id,1},displayParameterName(id),juce::String(id)=="Hi Gain")); choice("Godzilla Smooth",{"Off","I","II","III"},0);choice("Godzilla Slope",{"Stock","More","Less"},0);choice("EQ Shift",{"Normal","High"},0);choice("Mid Boost",{"Stock","I","II"},0);choice("British Diamond order",{"Normal first","Brilliant first"},0);choice("British Diamond coupling",{"470 pF","1 nF","2.2 nF","4.7 nF","10 nF","22 nF","47 nF"},3);choice("British Diamond coupling 2",{"470 pF","1 nF","2.2 nF","4.7 nF","10 nF","22 nF","47 nF"},2);choice("British Diamond tight",{"Off","Tight","Ultra","Extreme"},0);choice("British Diamond final tight",{"Off","I","II","III"},0);choice("British Diamond power mode",{"Mk IV (LTP)","Modern","Auto","Mk II (Valve Rectifier)","Mk III (Paraphase)"},4);choice("British Diamond wattage",{"50W","100W"},0);choice("British Diamond Saturate",{"Off","On","Turbo"},1);choice("British Diamond Low Mid Drive",{"Off","I","II"},0);choice("British Diamond peak",{"Off","220 pF","470 pF","680 pF","1 nF","2.2 nF"},0);choice("British Diamond extra R",{"820","1.5k","2.7k","3k","10k"},2);choice("British Diamond smooth",{"Off","250 pF","500 pF","1000 pF"},2);choice("British Diamond extra C",{"Off","0.68u","1u","4.7u","22u"},2);choice("British Diamond bright 1",{"Off","47 pF","100 pF","120 pF","220 pF","470 pF","680 pF","1 nF","2.2 nF","4.7 nF","5 nF"},0);choice("British Diamond shift 1",{"33 pF","47 pF (Native)","56 pF","68 pF"},1);choice("British Diamond depth 1",{"5.6k","6.8k","8.2k","10k (Native)","12k"},3);choice("British Diamond EQ 1",{"Cool","Custom","Hot","Bypass"},0);choice("British Diamond bypass 1",{"Native","Off","0.68u","4.7u","22u"},0);choice("British Diamond bright 2",{"Off","47 pF","100 pF","120 pF","220 pF","470 pF","680 pF","1 nF","2.2 nF","4.7 nF","5 nF"},2);choice("British Diamond shift 2",{"33 pF","47 pF (Native)","56 pF","68 pF"},1);choice("British Diamond depth 2",{"5.6k","6.8k","8.2k","10k (Native)","12k"},3);choice("British Diamond EQ 2",{"Cool","Custom","Hot","Bypass"},0);choice("British Diamond bypass 2",{"Native","Off","0.68u","4.7u","22u"},0);knob("British Diamond Bass 2",.5f);knob("British Diamond Treble 2",.5f);choice("British Diamond brilliance",{"Off","On"});choice("British Diamond master",{"Master","Bypass","Auto"},2);choice("British Diamond solver",{"Classic","Coupled"});choice("British Diamond Clean",{"Low attenuation","Native","High attenuation"},1);choice("British Gold power mode",{"Classic","Modern","Auto"},2);knob("PPIMV Level",1.f);p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"PPIMV",1},"PPIMV",false));choice("Modern voicing",{"Standard","Punchy"},0);choice("Modern Presence cap",{"100 nF","330 nF","470 nF","1 uF"},0);choice("Modern Resonance cap",{"470 pF","2.2 nF","4.7 nF","6.8 nF"},2);knob("Modern NFB",.75f);knob("Modern Resonance",.3f);knob("American Diamond Orange Presence",.5f);p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"Deep",1},"Deep",false));auto cabParam=[&](const char* id,float lo,float hi,float step,float skew,float d){p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},displayParameterName(id),juce::NormalisableRange<float>(lo,hi,step,skew),d));};
 cabParam("Cab Trim",-12,12,.1f,1,0);cabParam("Cab HPF",30,350,1,.5f,75);cabParam("Cab LPF",1500,20000,1,.5f,10500);cabParam("Cab LP Resonance",0,100,.1f,1,0);cabParam("Cab Mid Frequency",180,4500,1,.35f,1100);cabParam("Cab Mid Gain",-12,12,.1f,1,0);cabParam("Cab Mid Q",.3f,4,.01f,1,.9f);cabParam("Cab Shelf Frequency",2500,12000,1,.5f,6500);cabParam("Cab Shelf Gain",-12,12,.1f,1,0);
 choice("Cab HP Slope",{"6 dB/oct","12 dB/oct"},1);choice("Cab LP Slope",{"6 dB/oct","12 dB/oct","18 dB/oct"},1);choice("British Gold 80s NFB",{"Stock / 100k","68k","27k"},0);choice("British Gold 80s HT",{"High / 470V","Low / 380V"},0);choice("Jose clip circuit",{"Post EQ","Coupled / Pre EQ"},0);for(auto id:{"British Gold Gain+","British Gold V2 Boost"})p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id,1},displayParameterName(id),false));
 for(auto id:{"Cab Filters","Cab Peak Protection"})p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id,1},id,false));
 knob("Godzilla Boost Level",.5f);choice("Velociraptor Boost",{"Off","On"},0);choice("Velociraptor Smooth",{"Off","On"},0);choice("Velociraptor Voicing",{"Modded 80s","90s"},0);choice("Velociraptor Bright",{"Off","120 pF"},0);
 choice("Godzilla Stage Voicing",{"Warm","Cold Vintage","Cold Modern","Hybrid"},0);
 choice("Amp routing",{"Stereo","Mono"});
 choice("Cab routing",{"Linked","Split L/R"});
 cabParam("IR A Pan",-100,100,1,1,-100);
 cabParam("IR A Level",-60,12,.1f,1,0);
 cabParam("IR B Pan",-100,100,1,1,100);
 cabParam("IR B Level",-60,12,.1f,1,0);
 choice("British Diamond 30 smoothing",{"32 uF Standard","22 uF Vintage","44 uF Modern"},0);
 choice("Emerald voicing",{"Modern","Classic"},0);
 return p; }
 public: AP state{*this,nullptr,"UHG_PARAMETERS",layout()}; uhg::CabinetRouting cab; uhg::CabinetPolisher cabPolisher; std::atomic<unsigned> irRevision{0}; std::array<uhg::Engine,2> engines; std::array<uhg::LightEngine,2> lightEngines; std::array<uhg::processing::Split<uhg::Engine>,2> mixed; std::array<uhg::processing::Split<uhg::LightEngine>,2> mixedLight; double hostRate=48000; int previousQuality=-1,previousFilter=-1,previousProcessing=-1,previousSignal=-1,bufferFrames=128; int previousMode=-1; bool offlineRendering=false,rightIdle=false; int rightWarmup=0; juce::CriticalSection irLock; juce::MemoryBlock irData,rightData; juce::String irName,rightName; static juce::File library(){return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("UltimateHighGain").getChildFile("IR Library");}
 Processor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)){}
 float v(const char* id){const float raw=state.getRawParameterValue(id)->load();if(juce::StringRef(id)==juce::StringRef("British Gold Architecture")){constexpr int architectureRoutes[]={0,4,2,3,5,6,7};return (float)architectureRoutes[juce::jlimit(0,6,(int)raw)];}return raw;}
 bool isBusesLayoutSupported(const BusesLayout& l) const override {return l.getMainInputChannelSet()==l.getMainOutputChannelSet()&&(l.getMainOutputChannelSet()==juce::AudioChannelSet::mono()||l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo());}
 void prepareToPlay(double sr,int n) override {hostRate=sr;bufferFrames=std::max(1,n);previousQuality=-1;for(auto& m:mixed){m.stopBuffered();m.reserveBuffered(std::max(n,1024));m.start(std::max(n,1024));m.startBuffered(std::max(n,1024));}for(auto& m:mixedLight){m.stopBuffered();m.reserveBuffered(std::max(n,1024));m.start(std::max(n,1024));m.startBuffered(std::max(n,1024));}for(auto& e:engines)e.prepare(sr);for(auto& e:lightEngines)e.prepare(sr);previousMode=-1; cab.prepare(sr,std::max(1,n),getTotalNumOutputChannels());cabPolisher.prepare(sr,n);}
 void releaseResources() override {for(auto& m:mixed){m.stopBuffered();m.stop();}for(auto& m:mixedLight){m.stopBuffered();m.stop();}} void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override {juce::ScopedNoDenormals no; if(b.getNumSamples()==0||b.getNumChannels()==0)return; offlineRendering=isNonRealtime(); b.applyGain(juce::Decibels::decibelsToGain(v("Input Trim"))); const int cpu=(int)v("CPU mode"); const int quality=juce::jlimit(0,2,(int)v("Anti-aliasing"));
 const int pf[]={1,2,4},wf[]={1,2,4};const int filter=v("OS filter")>.5f?1:0;
 const bool osIIR=filter==1;const int osTaps=osIIR?0:33;
 const int osLatencyFIR[]={0,16,24},osLatencyIIR[]={0,2,3};
 const int* osLatency=osIIR?osLatencyIIR:osLatencyFIR;
  const int processing=offlineRendering?2:(int)v("Processing mode"),signal=(int)v("Signal check");const bool buffered=processing==1&&(signal==0||signal==3);const int delay=quality<=1?8:16;if(previousQuality!=quality||previousFilter!=filter||previousMode!=cpu||previousProcessing!=processing||previousSignal!=signal){for(auto& m:mixed)if(!m.drained()){b.clear();return;}for(auto& m:mixedLight)if(!m.drained()){b.clear();return;}for(auto& m:mixed)m.beginEpoch();for(auto& m:mixedLight)m.beginEpoch();for(auto& m:mixed)m.prepare(hostRate,pf[quality],wf[quality],osIIR,osTaps);for(auto& m:mixedLight)m.prepare(hostRate,pf[quality],wf[quality],osIIR,osTaps);rightIdle=false;rightWarmup=0;previousQuality=quality;previousFilter=filter; const int latency=osLatency[quality];previousProcessing=processing;previousSignal=signal;setLatencySamples((signal==0||signal==3?latency:0)+(buffered?delay*bufferFrames:0));} if(previousMode!=cpu){for(auto& e:engines)e.reset();for(auto& e:lightEngines)e.reset();previousMode=cpu;}  
 const bool stereoBus=b.getNumChannels()==2;
 const bool monoAmp=stereoBus&&v("Amp routing")>.5f;
 if(monoAmp){
  auto* l=b.getWritePointer(0);const auto* r=b.getReadPointer(1);
  for(int i=0;i<b.getNumSamples();++i)l[i]=.5f*(l[i]+r[i]);
  rightIdle=true;
 }else if(stereoBus&&rightIdle&&mixed[1].drained()&&mixedLight[1].drained()){
  // Discard the old right tail only after its workers have finished.
  auto restart=[&](auto& engine,auto& split){
   engine.reset();split.beginEpoch();split.prepare(hostRate,pf[quality],wf[quality],osIIR,osTaps);
  };
  if(cpu==2)restart(lightEngines[1],mixedLight[1]);
  else restart(engines[1],mixed[1]);
  rightIdle=false;rightWarmup=buffered?delay*bufferFrames:0;
 }
 const int ampChannels=rightIdle?1:b.getNumChannels();
 for(int ch=0;ch<ampChannels;++ch){auto render=[this,&b,cpu,ch,quality,buffered,delay](auto& e,auto& split){ auto& c=e.controls; const decltype(c.preamp) models[]={decltype(c.preamp)::BritishGold,decltype(c.preamp)::AmericanWhite,decltype(c.preamp)::AmericanDiamond,decltype(c.preamp)::AmericanTight,decltype(c.preamp)::AmericanWhiteModern,decltype(c.preamp)::BritishDiamond,decltype(c.preamp)::Emerald}; const decltype(c.joseArchitecture) arch[]={decltype(c.joseArchitecture)::BritishGold80s,decltype(c.joseArchitecture)::JoseClassic,decltype(c.joseArchitecture)::Godzilla,decltype(c.joseArchitecture)::CustomHighGain,decltype(c.joseArchitecture)::Jose,decltype(c.joseArchitecture)::Chemistry}; c.preamp=models[juce::jlimit(0,6,(int)this->v("Amp"))];c.emeraldVoice=this->v("Emerald voicing")>.5f?uhg::EmeraldVoice::Boutique:uhg::EmeraldVoice::HighGain;c.joseArchitecture=arch[(int)this->v("Amp")==0&&v("British Gold Architecture")<6?(int)this->v("British Gold Architecture"):0];{const int a=(int)this->v("American Diamond architecture"),ch=(int)this->v("American Diamond channel"),m=(int)this->v("American Diamond voicing");const decltype(c.rectoVoice) voices[3][2][2]={{{decltype(c.rectoVoice)::EarlyOrange,decltype(c.rectoVoice)::EarlyOrangeModern},{decltype(c.rectoVoice)::EarlyRedVintage,decltype(c.rectoVoice)::EarlyRed}},{{decltype(c.rectoVoice)::VariableWattageChannel2Vintage,decltype(c.rectoVoice)::VariableWattageChannel2Modern},{decltype(c.rectoVoice)::VariableWattageChannel3Vintage,decltype(c.rectoVoice)::VariableWattageModern}},{{decltype(c.rectoVoice)::MultiChannel3Vintage,decltype(c.rectoVoice)::MultiChannel3Modern},{decltype(c.rectoVoice)::MultiChannel4Vintage,decltype(c.rectoVoice)::MultiChannel4Modern}}};c.rectoVoice=(int)v("Amp")!=2&&!(v("Link power")<.5f&&((int)v("Power amp")==2||(int)v("Power amp")==3||(int)v("Power amp")==6))?decltype(c.rectoVoice)::EarlyRed:a==1&&m==2?(ch==0?decltype(c.rectoVoice)::VariableWattageChannel2Raw:decltype(c.rectoVoice)::VariableWattageChannel3Raw):voices[a][ch][std::min(m,1)];}c.evhVoice=(decltype(c.evhVoice))((int)this->v("Amp")==4||(int)this->v("Power amp")==5&&this->v("Link power")<.5f?(int)this->v("American White Modern channel"):0);c.reactiveLoad=v("Reactive load")>.5f?uhg::ReactiveLoad::II:uhg::ReactiveLoad::I;c.linkPower=this->v("Link power")>.5f;c.power=(decltype(c.power))(int)this->v("Power amp");const double cathodeOptions[]={47.,50.,80.,82.};c.ac30CathodeR=cathodeOptions[juce::jlimit(0,3,(int)this->v("British Diamond 30 cathode"))];c.autoTube=(int)this->v("Tube")==3;c.tube=(decltype(c.tube))((int)this->v("Tube")>=4?(int)this->v("Tube")-1:juce::jlimit(0,2,(int)this->v("Tube")));c.resonance=this->v("Resonance");c.coldBias=c.joseBias=(decltype(c.coldBias))(int)this->v("Cold bias");c.kongHybrid=false;if(c.preamp==uhg::PreampModel::BritishGold&&c.joseArchitecture==uhg::BritishGoldArchitecture::Godzilla){const int stage=(int)v("Godzilla Stage Voicing");c.kongHybrid=stage==3;c.joseBias=c.coldBias=stage==2?decltype(c.coldBias)::Soldano:decltype(c.coldBias)::Marshall;}c.coldBypass=c.joseBypass=(decltype(c.coldBypass))(int)this->v("Bypass cap");c.vintage.enabled=(int)v("Amp")==0&&(int)v("British Gold Architecture")==6;c.vintage.shared=v("Vintage cathode")>.5;c.vintage.coupling=(int)v("Vintage coupling");c.vintage.bright=(int)v("Vintage bright");c.vintage.mixer=(int)v("Vintage mixer");c.vintage.peaker=(int)v("Vintage peaker");c.vintage.v2=(int)v("Vintage V2 bypass");c.vintage.stack=(int)v("Vintage stack");c.vintage.boost=(int)v("Vintage boost");c.vintage.midPot=(int)v("Vintage mid pot");c.vintage.nfb=(int)v("Vintage NFB");c.vintage.presence=(int)v("Vintage presence cap");c.vintage.fifty=v("Vintage wattage")>.5;c.vintage.fizz=(int)v("Vintage PI fizz");c.vintage.masterBypass=v("Vintage master")<.5;const bool joseActive=(int)v("Amp")==0&&(int)v("British Gold Architecture")!=0&&!c.vintage.enabled;c.joseEra=(decltype(c.joseEra))(joseActive?((int)v("British Gold Architecture")==2?std::min(4,(int)v("British Gold Clipping")):(((int)v("British Gold Architecture")==1||(int)v("British Gold Architecture")==4)&&(int)v("British Gold Clipping")==5?5:std::min(3,(int)v("British Gold Clipping")))):0);c.volume=this->v("Amp")==5?1.:this->v("Volume");const int kongCaps[]={0,9,10,5,1};c.brightMode=joseActive&&(int)v("British Gold Architecture")==2?kongCaps[juce::jlimit(0,4,(int)v("Godzilla Gain 1 Bright"))]:(int)this->v("Bright cap");c.josePostEQ=joseActive&&(int)v("British Gold Architecture")==4;c.joseSAT=joseActive&&((int)v("British Gold Architecture")==2||(int)v("British Gold Architecture")==3||(int)v("British Gold Architecture")==5);c.joseAdd=joseActive&&((int)v("British Gold Architecture")==2?v("Godzilla Stage Voicing")>.5f:v("Jose Extra Gain Stage")>.5f);c.joseStageMode=joseActive&&(int)v("British Gold Architecture")==2?((int)v("Godzilla Boost Mode")==3?3:(int)v("Godzilla Boost Mode")-1):0;const bool stock80s=(int)v("Amp")==0&&((int)v("British Gold Architecture")==0||(int)v("British Gold Architecture")==4);c.joseCoupledClip=(int)v("Amp")==0&&(int)v("British Gold Architecture")==4&&(int)v("Jose clip circuit")==1;c.stockGainPlus=stock80s&&v("British Gold Gain+")>.5f;c.stockV2Boost=stock80s&&v("British Gold V2 Boost")>.5f;c.stockNfb=stock80s?(int)v("British Gold 80s NFB"):0;c.stockHT=(stock80s||c.vintage.enabled)?1+(int)v("British Gold 80s HT"):0;c.marshallLow=stock80s&&v("British Gold low input")>.5;c.kongTrim=this->v("Godzilla Saturation Trim");c.kongBoostLevel=this->v("Godzilla Boost Level");c.kongBright2=kongCaps[juce::jlimit(0,4,(int)v("Godzilla Gain 2 Bright"))];c.kongTight=joseActive&&(int)v("British Gold Architecture")==2&&v("Godzilla Feel / Tight")>.5;c.midBoost=(int)v("Mid Boost");c.kongSlope=joseActive&&(int)v("British Gold Architecture")!=3?(int)v("Godzilla Slope"):0;c.eqShift=joseActive&&(int)v("British Gold Architecture")!=3&&v("EQ Shift")>.5;c.kongSmooth=joseActive&&(int)v("British Gold Architecture")==2?(int)v("Godzilla Smooth"):0;c.kongCrunch=joseActive&&(int)v("British Gold Architecture")==2&&(int)v("Godzilla Circuit")==2;c.kongTitan=joseActive&&(int)v("British Gold Architecture")==2&&(int)v("Godzilla Circuit")==3;c.kongLowHT=joseActive&&(int)v("British Gold Architecture")==2&&(int)v("Godzilla Circuit")==1;const bool chemistry=(int)v("Amp")==0&&(int)v("British Gold Architecture")==5;if(chemistry){c.joseEra=static_cast<decltype(c.joseEra)>((int)v("Chemistry Clipping"));c.brightMode=(int)v("Chemistry Edge")==0?0:(int)v("Chemistry Edge")+3;c.kongTight=v("Chemistry Feel")>.5;c.joseAdd=false;c.marshallLow=v("British Gold low input")>.5;c.joseBias=decltype(c.joseBias)::Native;c.joseBypass=decltype(c.joseBypass)::Native;}c.pittHi=v("Hi Gain")>.5;c.pittBoost=v("Boost")>.5;c.pittEdge=v("Edge")>.5;c.pittShift=v("Shift")>.5;c.eco=cpu==1;c.light=cpu==2;c.maxAccuracy=cpu==3;c.ac50.solver=this->v("British Diamond solver");c.ac50.clean=(int)this->v("British Diamond Clean");c.ac50.architecture=this->v("British Diamond architecture");c.ac50.strayEdge=v("British Diamond Edge");c.ac50.strayLevel=v("British Diamond Level");c.ac50.strayTone=(int)v("British Diamond Tone");c.ac50.saturate=this->v("British Diamond Saturate")>.5;c.ac50.turbo=(int)this->v("British Diamond Saturate")==2;c.ac50.lowMidDrive=juce::jlimit(0,2,(int)this->v("British Diamond Low Mid Drive"));c.ac50.order=c.ac50.architecture==1?this->v("British Diamond order"):0;c.ac50.coupling=this->v("British Diamond coupling");c.ac50.coupling2=this->v("British Diamond coupling 2");c.ac50.tight=this->v("British Diamond tight");c.ac50.finalTightMode=(int)this->v("British Diamond final tight");c.ac50.lateTight=c.ac50.finalTightMode>0;c.marshallModern=(int)v("British Gold power mode")==1||((int)v("British Gold power mode")==2&&(int)v("Amp")==0&&(int)v("British Gold Architecture")==2);c.ppimv=v("PPIMV")>.5;c.ppimvLevel=v("PPIMV Level");c.modernPunchy=v("Modern voicing")>.5;c.modernDeep=this->v("Deep")>.5;c.modernNfb=this->v("Modern NFB");c.modernResonance=this->v("Modern Resonance");const double mpc[]={100e-9,330e-9,470e-9,1e-6},mrc[]={470e-12,2.2e-9,4.7e-9,6.8e-9};c.modernPresenceC=mpc[juce::jlimit(0,3,(int)this->v("Modern Presence cap"))];c.modernResonanceC=mrc[juce::jlimit(0,3,(int)this->v("Modern Resonance cap"))];c.ac50Modern=(int)v("British Diamond power mode")==1||((int)v("British Diamond power mode")==2&&(int)v("Amp")==5&&(int)v("British Diamond architecture")==2);c.ac50ValveRect=(int)v("British Diamond power mode")==3;c.ac50Paraphase=(int)v("British Diamond power mode")==4;c.ac50CutEnabled=v("British Diamond Cut mode")>.5;c.ac50Cut=v("British Diamond Cut");c.ac50Hundred=this->v("British Diamond wattage")>.5;c.ac50Damping=this->v("British Diamond Damping");c.ac50.peak=this->v("British Diamond peak");c.ac50.smooth=this->v("British Diamond smooth");c.ac50.extraR=this->v("British Diamond extra R");c.ac50.extraC=this->v("British Diamond extra C");c.ac50.bass2=this->v("British Diamond Bass 2");c.ac50.treble2=this->v("British Diamond Treble 2");c.ac50.brilliance=this->v("British Diamond brilliance");c.ac50.masterBypass=(int)v("British Diamond master")==1||((int)v("British Diamond master")==2&&(int)v("British Diamond architecture")==0);c.ac50.bright[0]=this->v("British Diamond bright 1");c.ac50.shift[0]=this->v("British Diamond shift 1");c.ac50.depth[0]=this->v("British Diamond depth 1");c.ac50.eq[0]=this->v("British Diamond EQ 1");c.ac50.bypass[0]=this->v("British Diamond bypass 1");c.ac50.bright[1]=this->v("British Diamond bright 2");c.ac50.shift[1]=this->v("British Diamond shift 2");c.ac50.depth[1]=this->v("British Diamond depth 2");c.ac50.eq[1]=this->v("British Diamond EQ 2");c.ac50.bypass[1]=this->v("British Diamond bypass 2");c.disableFeedback=(int)this->v("Signal check")==3;c.inverterOnly=(int)this->v("Signal check")==4;c.powerOnly=(int)this->v("Signal check")==5||c.inverterOnly;c.gain=this->v("Gain");c.joseGain2=this->v("Gain 2");c.bass=this->v("Bass");c.mid=this->v("Mid");c.treble=this->v("Treble");c.presence=this->v("Presence");c.orangePresence=this->v("American Diamond Orange Presence");c.master=this->v("Master");c.uniformMaster=this->v("Master taper")>.5;c.spongy=this->v("Spongy")>.5;c.tubeRect=this->v("Tube rectifier")>.5;c.rect5V4=this->v("Valve rectifier type")>.5;if((int)v("Amp")==0&&(int)v("British Gold Architecture")==7){c.joseArchitecture=uhg::BritishGoldArchitecture::Velociraptor;c.velociraptor={v("Velociraptor Boost")>.5f,v("Velociraptor Smooth")>.5f,v("Velociraptor Voicing")>.5f?uhg::VelociraptorVoicing::Nineties:uhg::VelociraptorVoicing::Modded80s,false,v("Velociraptor Bright")>.5f};c.marshallModern=(int)v("British Gold power mode")!=0;}if(c.preamp==uhg::PreampModel::Emerald&&c.linkPower){c.ac50CutEnabled=false;c.tubeRect=false;c.spongy=false;c.ac50ValveRect=false;c.ac50Paraphase=false;}if constexpr(uhg::powerEditionBuild)uhg::configurePowerEdition(e,true,(int)v("British Diamond 30 smoothing"));auto* x=b.getWritePointer(ch);const auto mode=(int)this->v("Signal check");if(buffered&&split.bufferedSamples(x,b.getNumSamples(),bufferFrames,quality<=1?1:0,delay,c))return;split.pre.controls=split.power.controls=c;uhg::aaTrial=quality<=1?1:0;const bool parallel=(mode==0||mode==3)&&offlineRendering;if(parallel&&split.parallel(x,b.getNumSamples(),quality<=1?1:0)){uhg::aaTrial=0;return;}for(int i=0;i<b.getNumSamples();++i){double y; if(mode==1)y=x[i];else if(mode==2)y=e.processPreampOnly(x[i]);else if(mode>=4)y=e.process(x[i]);else {double volts[16]{};split.first(x[i],volts);y=split.second(volts);}x[i]=std::isfinite(y)?(float)y:0.f;}uhg::aaTrial=0;};if(cpu==2)render(lightEngines[(size_t)ch],mixedLight[(size_t)ch]);else render(engines[(size_t)ch],mixed[(size_t)ch]);}
 // Fan out before convolution so one amplifier can drive two cabinets.
 if(stereoBus&&(rightIdle||rightWarmup>0)){
  const int count=rightIdle?b.getNumSamples():std::min(rightWarmup,b.getNumSamples());
  b.copyFrom(1,0,b,0,0,count);
  if(!rightIdle)rightWarmup-=count;
 }
 const bool enabled=v("Cabinet")>.5f,splitIR=v("Cab routing")>.5f;
 uhg::CabMixSettings mix;
 if(enabled&&splitIR&&stereoBus)
  mix={v("IR A Pan"),v("IR A Level"),v("IR B Pan"),v("IR B Level")};
 const bool cabOn=cab.process(b,enabled,splitIR,mix);
 cabPolisher.process(b,[this](const char* id){return v(id);},cabOn);b.applyGain(juce::Decibels::decibelsToGain(v("Output")));cabPolisher.protect(b,v("Cab Peak Protection")>.5&&(cabOn||v("Cab Filters")>.5));}

 void loadIR(const juce::File& file,bool right=false){
  juce::MemoryBlock data;
  if(file.getSize()>=32*1024*1024||!file.loadFileAsData(data)||data.getSize()==0)return;
  const juce::ScopedLock guard(irLock);
  if(!cab.queue(data,right))return;
  (right?rightData:irData).swapWith(data);
  (right?rightName:irName)=file.getFileName();
  ++irRevision;
 }
 const juce::String getName() const override{return JucePlugin_Name;} bool acceptsMidi() const override{return false;} bool producesMidi() const override{return false;} bool isMidiEffect() const override{return false;} double getTailLengthSeconds() const override{return 2;} int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;} void setCurrentProgram(int) override{} const juce::String getProgramName(int) override{return {};} void changeProgramName(int,const juce::String&) override{} bool hasEditor() const override{return true;}
 struct Editor:juce::AudioProcessorEditor,private juce::Timer {
 Processor& p;
 using SA=AP::SliderAttachment;using CA=AP::ComboBoxAttachment;using BA=AP::ButtonAttachment;
 struct Knob {juce::Label label;juce::Slider slider;std::unique_ptr<SA> attachment;};
 struct Choice {juce::Label label;juce::ComboBox box;std::unique_ptr<CA> attachment;};
 struct Toggle {juce::ToggleButton button;std::unique_ptr<BA> attachment;};
 struct AmpPanel final:juce::Component {
  struct Panel {juce::String title;juce::Rectangle<int> bounds;};
  std::vector<Panel> panels;
  void paint(juce::Graphics& g) override {
   g.fillAll(juce::Colour(0xff171b20));
   for(const auto& panel:panels){auto r=panel.bounds.toFloat();g.setColour(juce::Colour(0xff22272c));g.fillRoundedRectangle(r,7.f);g.setColour(juce::Colour(0xff3b4248));g.drawRoundedRectangle(r.reduced(.5f),7.f,1.f);g.setColour(juce::Colour(0xffe2b77b));g.setFont(juce::FontOptions(14.f,juce::Font::bold));g.drawText(panel.title,panel.bounds.reduced(12,0).withHeight(28),juce::Justification::centredLeft);g.setColour(juce::Colour(0xff42474a));g.drawHorizontalLine(panel.bounds.getY()+28,r.getX()+10,r.getRight()-10);}
  }
 };
 struct AmpLook final:juce::LookAndFeel_V4 {
  AmpLook(){setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xffd5ab71));setColour(juce::Slider::rotarySliderOutlineColourId,juce::Colour(0xff495057));setColour(juce::Slider::textBoxTextColourId,juce::Colour(0xffe4e1da));setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff191d21));setColour(juce::Slider::textBoxOutlineColourId,juce::Colour(0xff3b4248));setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff181c20));setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff535a60));setColour(juce::ComboBox::textColourId,juce::Colour(0xffe9e5dc));setColour(juce::Label::textColourId,juce::Colour(0xffdfddd7));setColour(juce::ToggleButton::tickColourId,juce::Colour(0xffe2b77b));setColour(juce::TextButton::buttonColourId,juce::Colour(0xff30373e));setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff776041));}
  void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider& slider) override {
   const float maxDiameter=slider.getProperties().getWithDefault("digitalTrim",false)?34.f:56.f;const float d=juce::jmax(8.f,juce::jmin(maxDiameter,juce::jmin(float(w),float(h))-8.f));const float cx=x+w*.5f,cy=y+h*.5f;auto r=juce::Rectangle<float>(d,d).withCentre({cx,cy});const float angle=start+pos*(end-start);juce::Path track;track.addCentredArc(cx,cy,d*.49f,d*.49f,0.f,start,end,true);g.setColour(juce::Colour(0xff50575d));g.strokePath(track,juce::PathStrokeType(3.f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));juce::Path sweep;sweep.addCentredArc(cx,cy,d*.49f,d*.49f,0.f,start,angle,true);g.setColour(juce::Colour(0xffd7ab6c));g.strokePath(sweep,juce::PathStrokeType(3.f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));auto face=r.reduced(6.f);g.setGradientFill(juce::ColourGradient(juce::Colour(0xff555d62),cx,face.getY(),juce::Colour(0xff202529),cx,face.getBottom(),false));g.fillEllipse(face);g.setColour(juce::Colour(0xff101214));g.drawEllipse(face,1.5f);g.setColour(juce::Colour(0xfff0d4a8));g.drawLine(cx+std::sin(angle)*d*.17f,cy-std::cos(angle)*d*.17f,cx+std::sin(angle)*d*.34f,cy-std::cos(angle)*d*.34f,2.5f);
  }
 };
 AmpLook ampLook;AmpPanel ampPanel;juce::Viewport ampViewport;
 bool controlsInPanel=false;
 static bool digitalKnob(int i){return i==7||i==9;}
 static bool digitalChoice(int i){return i==10||i==11||i==47||i==48||i==92;}
 static bool digitalToggle(int i){return i==5;}
 std::array<Knob,32> knobs;std::array<Choice,93> choices;std::array<Toggle,18> toggles;
 std::array<Knob,4> irMixer;
 juce::ComboBox ampRoute,cabRoute;
 std::unique_ptr<CA> ampRouteLink,cabRouteLink;
 juce::TextButton editLeft{"A"},editRight{"B"};
 bool editingRight=false,wasSplit=false;
 unsigned seenRevision=0;
 juce::String leftLabel,rightLabel;
 void selectCab(bool right){
  editingRight=right&&p.v("Cab routing")>.5f;
  editLeft.setToggleState(!editingRight,juce::dontSendNotification);
  editRight.setToggleState(editingRight,juce::dontSendNotification);
  refresh();updateGraph();
 }
 juce::TextButton load{"Import IR"}, ampTab{"AMP"}, irTab{"CABINET"}, previous{"<"}, next{">"}, rename{"Rename"}, remove{"Delete"}; juce::ComboBox browser; juce::Array<juce::File> files; bool cabinetPage=false; std::vector<float> spectrum; double graphRate=48000;std::unique_ptr<juce::FileChooser> chooser;
 Editor(Processor& proc):AudioProcessorEditor(proc),p(proc){
 setLookAndFeel(&ampLook);ampViewport.setViewedComponent(&ampPanel,false);ampViewport.setScrollBarsShown(true,false);ampViewport.setScrollBarThickness(10);addAndMakeVisible(ampViewport);
 const char* ks[]={"Gain","Gain 2","Bass","Mid","Treble","Presence","Master","Output","Volume","Input Trim","Resonance","British Diamond Bass 2","British Diamond Treble 2","British Diamond Damping","Godzilla Saturation Trim","Modern NFB","Modern Resonance","American Diamond Orange Presence","Cab Trim","Cab HPF","Cab LPF","Cab LP Resonance","Cab Mid Frequency","Cab Mid Gain","Cab Mid Q","Cab Shelf Frequency","Cab Shelf Gain","PPIMV Level","Godzilla Boost Level","British Diamond Cut","British Diamond Edge","British Diamond Level"};
 const char* cs[]={"Master taper","Amp","British Gold Architecture","","American White Modern channel","Power amp","Tube","Cold bias","Bypass cap","British Gold Clipping","CPU mode","Signal check","Clip position","Bright cap","American Diamond architecture","American Diamond channel","American Diamond voicing","Valve rectifier type","British Diamond 30 cathode","British Diamond architecture","British Diamond order","British Diamond coupling","British Diamond coupling 2","British Diamond tight","British Diamond peak","British Diamond extra R","British Diamond extra C","British Diamond bright 1","British Diamond shift 1","British Diamond depth 1","British Diamond EQ 1","British Diamond bypass 1","British Diamond bright 2","British Diamond shift 2","British Diamond depth 2","British Diamond EQ 2","British Diamond bypass 2","British Diamond brilliance","British Diamond master","British Diamond solver","British Diamond smooth","British Diamond final tight","British Diamond Saturate","British Diamond power mode","British Diamond wattage","Godzilla Boost Mode","British Diamond Clean","Processing mode","Anti-aliasing","Godzilla Gain 2 Bright","British Gold power mode","Modern Presence cap","Modern Resonance cap","Godzilla Gain 1 Bright","Godzilla Circuit","Chemistry Edge","Chemistry Clipping","Godzilla Smooth","Godzilla Slope","Cab HP Slope","Cab LP Slope","British Gold 80s NFB","British Gold 80s HT","Jose clip circuit","Modern voicing","Vintage cathode","Vintage coupling","Vintage bright","Vintage mixer","Vintage peaker","Vintage V2 bypass","Vintage stack","Vintage boost","Vintage mid pot","Vintage NFB","Vintage presence cap","Vintage wattage","Vintage master","Vintage PI fizz","Godzilla Stage Voicing","Mid Boost","Reactive load","EQ Shift","British Diamond Cut mode","British Diamond Tone","Velociraptor Boost","Velociraptor Smooth","British Diamond Low Mid Drive","Velociraptor Voicing","Velociraptor Bright","British Diamond 30 smoothing","Emerald voicing","OS filter"};
 const char* ts[]={"Jose Extra Gain Stage","British Gold low input","Link power","Spongy","Tube rectifier","Cabinet","Hi Gain","Boost","Edge","Shift","Godzilla Feel / Tight","Deep","Chemistry Feel","Cab Filters","Cab Peak Protection","British Gold Gain+","British Gold V2 Boost","PPIMV"};
 for(size_t i=0;i<knobs.size();++i){auto& k=knobs[i];k.label.setText(controlLabel(ks[i]),juce::dontSendNotification);k.label.setJustificationType(juce::Justification::centred);k.label.setFont(juce::FontOptions(13.f));k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,digitalKnob(int(i))?64:70,digitalKnob(int(i))?18:22);if(digitalKnob(int(i))){k.slider.getProperties().set("digitalTrim",true);k.label.setText(i==9?"Input":"Output",juce::dontSendNotification);}addAndMakeVisible(k.label);addAndMakeVisible(k.slider);k.attachment=std::make_unique<SA>(p.state,ks[i],k.slider);if(i==7||i==9||i==18||i==23||i==26){k.slider.setTextValueSuffix(" dB");k.slider.setDoubleClickReturnValue(true,0.); }}
 static_assert(std::size(cs)==std::tuple_size<decltype(choices)>::value,"Choice ID/layout size mismatch");
 for(size_t i=0;i<choices.size();++i){if(cs[i][0]==0)continue;auto& c=choices[i];c.label.setText(controlLabel(cs[i]),juce::dontSendNotification);c.label.setFont(juce::FontOptions(12.5f));c.label.setJustificationType(juce::Justification::centredLeft);auto* param=dynamic_cast<juce::AudioParameterChoice*>(p.state.getParameter(cs[i]));if(param)c.box.addItemList(param->choices,1);addAndMakeVisible(c.label);addAndMakeVisible(c.box);c.attachment=std::make_unique<CA>(p.state,cs[i],c.box);if(i==26||i==31){c.box.changeItemText(1,i==26?"Off (Native)":"Off");c.box.changeItemText(3,i==31?"100 pF (Native)":"100 pF");}}
 for(size_t i=0;i<toggles.size();++i){auto& t=toggles[i];t.button.setButtonText(controlLabel(ts[i]));addAndMakeVisible(t.button);t.attachment=std::make_unique<BA>(p.state,ts[i],t.button);}
 for(auto* b:{&load,&ampTab,&irTab,&previous,&next,&rename,&remove})addAndMakeVisible(*b);addAndMakeVisible(browser);
 auto routing=[&](juce::ComboBox& box,const char* id){
  addAndMakeVisible(box);
  box.setName(id);
  box.addItemList(static_cast<juce::AudioParameterChoice*>(p.state.getParameter(id))->choices,1);
  return std::make_unique<CA>(p.state,id,box);
 };
 ampRouteLink=routing(ampRoute,"Amp routing");cabRouteLink=routing(cabRoute,"Cab routing");
 const char* ids[]={"IR A Pan","IR A Level","IR B Pan","IR B Level"};
 for(int i=0;i<4;i++){
  auto& k=irMixer[i];auto& slider=k.slider;
  addAndMakeVisible(k.label);addAndMakeVisible(slider);
  k.label.setText(ids[i],juce::dontSendNotification);
  k.label.setJustificationType(juce::Justification::centred);
  slider.setName(ids[i]);
  slider.setSliderStyle(juce::Slider::LinearHorizontal);
  slider.setTextBoxStyle(juce::Slider::TextBoxRight,true,64,21);
  k.attachment=std::make_unique<SA>(p.state,ids[i],slider);
  if(i%2==0){
   slider.textFromValueFunction=[](double x)->juce::String{
    const int pos=juce::roundToInt(x);
    if(!pos)return "C";
    return juce::String(std::abs(pos))+(pos<0?" L":" R");
   };
   slider.setTooltip("Pan this IR across the stereo output. Double-click for its original side.");
  }else{
   slider.textFromValueFunction=[](double x)->juce::String{
    if(x<=-60.)return "Mute";
    return juce::String(x,1)+" dB";
   };
   slider.setTooltip("IR level. Fully left mutes this IR. Double-click for 0 dB.");
  }
  slider.updateText();
 }
 ampRoute.setTooltip("Mono averages L and R, runs one amp and feeds both cabinets.");
 cabRoute.setTooltip("Linked uses the original IR. Split feeds A from L and B from R. Load both IRs to pan them independently.");
 for(auto* b:{&editLeft,&editRight}){
  addAndMakeVisible(*b);
  b->setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xffd5ab71));
  b->setColour(juce::TextButton::textColourOnId,juce::Colour(0xff181c20));
 }
 editLeft.onClick=[this]{selectCab(false);};
 editRight.onClick=[this]{selectCab(true);};
 cabRoute.onChange=[this]{timerCallback();};

 for(auto* tab:{&ampTab,&irTab}){tab->setClickingTogglesState(false);tab->setColour(juce::TextButton::buttonColourId,juce::Colour(0xff252d34));tab->setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xffd5ab71));tab->setColour(juce::TextButton::textColourOnId,juce::Colour(0xff181c20));tab->setColour(juce::TextButton::textColourOffId,juce::Colour(0xffd9e0e5));}ampTab.setConnectedEdges(juce::Button::ConnectedOnRight);irTab.setConnectedEdges(juce::Button::ConnectedOnLeft);ampTab.setTooltip("Show amplifier controls");irTab.setTooltip("Show cabinet and impulse response controls");toggles[5].button.setButtonText("Cabinet enabled");ampTab.onClick=[this]{cabinetPage=false;timerCallback();};irTab.onClick=[this]{cabinetPage=true;selectCab(editingRight);timerCallback();};
 browser.onChange=[this]{int i=browser.getSelectedItemIndex();if(juce::isPositiveAndBelow(i,files.size())){p.loadIR(files[i],editingRight);updateGraph();}};
 previous.onClick=[this]{if(files.size())browser.setSelectedItemIndex((browser.getSelectedItemIndex()+files.size()-1)%files.size());};
 next.onClick=[this]{if(files.size())browser.setSelectedItemIndex((browser.getSelectedItemIndex()+1)%files.size());};
 rename.onClick=[this]{int i=browser.getSelectedItemIndex();if(!juce::isPositiveAndBelow(i,files.size()))return;auto file=files[i];auto* dialog=new juce::AlertWindow("Rename IR","New library filename",juce::MessageBoxIconType::NoIcon);dialog->addTextEditor("name",file.getFileNameWithoutExtension());dialog->addButton("Rename",1);dialog->addButton("Cancel",0);juce::Component::SafePointer<Editor> safe(this);dialog->enterModalState(true,juce::ModalCallbackFunction::create([safe,dialog,file,right=editingRight](int result){if(safe!=nullptr&&result==1){auto name=juce::File::createLegalFileName(dialog->getTextEditorContents("name").trim());auto dest=file.getSiblingFile(name+file.getFileExtension());if(name.isNotEmpty()&&!dest.exists()&&file.moveFileTo(dest)){safe->p.loadIR(dest,right);safe->refresh();safe->updateGraph();}}}),true);};
 remove.onClick=[this]{int i=browser.getSelectedItemIndex();if(!juce::isPositiveAndBelow(i,files.size()))return;auto file=files[i];juce::Component::SafePointer<Editor> safe(this);juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::WarningIcon,"Delete IR","Remove "+file.getFileName()+" from the library? Projects retain embedded IR data.","Delete","Cancel",this,juce::ModalCallbackFunction::create([safe,file](int result){if(safe!=nullptr&&result){file.deleteFile();safe->refresh();}}));};
 load.onClick=[this]{juce::Component::SafePointer<Editor> safe(this);chooser=std::make_unique<juce::FileChooser>("Choose cabinet impulse response",juce::File{},"*.wav;*.aiff");chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::canSelectMultipleItems,[safe,right=editingRight](const juce::FileChooser& f){if(safe!=nullptr){auto dir=Processor::library();if(!dir.createDirectory().wasOk())return;for(auto file:f.getResults()){if(!file.existsAsFile()||file.getSize()>32*1024*1024)continue;auto dest=dir.getNonexistentChildFile(file.getFileNameWithoutExtension(),file.getFileExtension());if(file.copyFileTo(dest))safe->p.loadIR(dest,right);}safe->refresh();safe->updateGraph();}});};
 setResizable(true,true);setResizeLimits(760,760,1500,1200);setSize(1120,880);startTimerHz(8);timerCallback();
 }
 ~Editor() override {stopTimer();setLookAndFeel(nullptr);ampViewport.setViewedComponent(nullptr,false);}
 void refresh(){
  {const juce::ScopedLock guard(p.irLock);leftLabel=p.irName;rightLabel=p.rightName;}
  files.clear();Processor::library().findChildFiles(files,juce::File::findFiles,false,"*.wav;*.aiff;*.aif");browser.clear(juce::dontSendNotification);for(int i=0;i<files.size();++i){browser.addItem(files[i].getFileName(),i+1);if(files[i].getFileName()==(editingRight?rightLabel:leftLabel))browser.setSelectedId(i+1,juce::dontSendNotification);}}
 void updateGraph(){spectrum.clear();
 juce::MemoryBlock bytes;
 {const juce::ScopedLock guard(p.irLock);bytes=editingRight?p.rightData:p.irData;}
 if(bytes.getSize()){juce::AudioFormatManager fm;fm.registerBasicFormats();std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(std::make_unique<juce::MemoryInputStream>(bytes,false)));if(reader){constexpr int n=32768;juce::AudioBuffer<float> b(2,n);b.clear();reader->read(&b,0,(int)juce::jmin((juce::int64)n,reader->lengthInSamples),0,true,true);std::vector<float> fft(2*n,0);std::copy_n(b.getReadPointer(editingRight&&reader->numChannels>1?1:0),n,fft.data());juce::dsp::FFT transform(15);transform.performFrequencyOnlyForwardTransform(fft.data());spectrum.assign(fft.begin(),fft.begin()+n/2);graphRate=reader->sampleRate;}}repaint();}
 void timerCallback() override {
 int amp=(int)p.v("Amp"),arch=(int)p.v("British Gold Architecture"),ac=(int)p.v("British Diamond architecture");
 int power=(int)p.v("Power amp");if(p.v("Link power")>.5)power=amp==1?1:amp==2?((int)p.v("American Diamond voicing")==1?3:2):amp==3?4:amp==4?5:amp==5?(ac>=3?10:8):amp==6?8:0;
 bool vintage=amp==0&&arch==6,jose=amp==0&&arch!=0&&!vintage,godzilla=amp==0&&(arch==2||arch==7),chemistry=amp==0&&arch==5;
 for(auto& k:knobs){k.label.setVisible(false);k.slider.setVisible(false);}
 for(auto& c:choices){c.label.setVisible(false);c.box.setVisible(false);}
 for(auto& t:toggles)t.button.setVisible(false);
 auto k=[&](int i){knobs[i].label.setVisible(true);knobs[i].slider.setVisible(true);};
 auto c=[&](int i){choices[i].label.setVisible(true);choices[i].box.setVisible(true);};
 auto t=[&](int i){toggles[i].button.setVisible(true);};
 if(cabinetPage)t(5);k(7);k(9);for(int i:{10,11,47,48,92})c(i);choices[92].box.setEnabled(p.v("Anti-aliasing")>.5f);
 if(!cabinetPage){
 for(int i:{0,2,4,5,6,7,9})k(i);if(amp!=5){k(3);}if((amp>=1&&amp<=4)||(amp==0&&(arch==1||arch==4)))k(8);if((jose&&!chemistry&&(arch!=4||p.v("Jose Extra Gain Stage")>.5f))||amp==5)k(1);
 for(int i:{0,1,5,6,10,11,47,48,80,81})c(i);t(2);
 if(amp==0){c(2);if(!vintage&&(arch==1||arch==2||arch==4||arch==5)){c(58);c(82);}if(vintage){for(int i=65;i<79;++i)c(i);c(62);t(4);k(1);knobs[8].label.setVisible(false);knobs[8].slider.setVisible(false);}else if(chemistry){c(55);c(56);t(1);t(12);}else{if(godzilla)c(53);else c(13);if(jose){if(godzilla)c(79);else{c(7);t(0);}c(8);c(9);if(arch==4){t(1);t(15);t(16);c(61);c(62);c(63);}if(godzilla){c(45);c(49);c(54);k(14);k(28);t(10);c(57);c(58);}}else{t(1);t(15);t(16);c(61);c(62);}}}
 if(amp==1){c(7);c(8);c(13);}
 if(amp==2){c(14);c(16);if((int)p.v("American Diamond architecture")==0&&(int)p.v("American Diamond channel")==1&&(int)p.v("American Diamond voicing")==0&&power==2)k(17);c(15);int a=(int)p.v("American Diamond architecture");choices[15].box.changeItemText(1,a==0?"Orange":a==1?"Channel 2":"Channel 3");choices[15].box.changeItemText(2,a==0?"Red":a==1?"Channel 3":"Channel 4");choices[16].box.setItemEnabled(3,a==1);}
 if(amp!=2&&power==6){c(16);choices[16].box.setItemEnabled(3,false);}if(amp==4||power==5)c(4);if(amp==3)for(int i=6;i<10;++i)t(i);
 if(power==2||power==3||power==6){t(3);t(4);}
 if(power==0||power==7||power==10){t(4);c(17);}
 if(power==7){c(18);if constexpr(uhg::powerEditionBuild){c(90);choices[90].label.setText("Supply smoothing",juce::dontSendNotification);}}
 if(power==8&&!(amp==6&&p.v("Link power")>.5)&&(int)p.v("British Diamond power mode")==3&&p.v("British Diamond wattage")<.5)c(17);
 if(power==0&&chemistry&&p.v("Link power")>.5){c(64);c(51);c(52);k(15);k(16);t(11);}else if(power==0){c(50);if((int)p.v("British Gold power mode")==1||((int)p.v("British Gold power mode")==2&&godzilla)){c(64);c(51);c(52);k(15);k(16);t(11);}}if(power==0&&!(p.v("British Gold power mode")==1||((int)p.v("British Gold power mode")==2&&godzilla)||(chemistry&&p.v("Link power")>.5))){t(17);if(p.v("PPIMV")>.5)k(27);}const bool emeraldLinked=amp==6&&p.v("Link power")>.5;const bool acModern=emeraldLinked||(int)p.v("British Diamond power mode")==1||((int)p.v("British Diamond power mode")==2&&amp==5&&ac==2);if(power==8){if(!emeraldLinked){c(43);c(44);}if(acModern)k(13);}if(amp==6){c(91);choices[91].label.setText("Voicing",juce::dontSendNotification);}if(power==10){c(83);if(p.v("British Diamond Cut mode")>.5)k(29);}
 if(power==1||power==4||power==9||(power==5&&(int)p.v("American White Modern channel")>=2)||(power==8&&acModern))k(10);
 knobs[0].label.setText((vintage||(amp==5&&ac==0))?"Normal Volume":"Gain",juce::dontSendNotification);
 knobs[1].label.setText(vintage?"Bright Volume":amp==5&&ac==0?"Brilliant Volume":amp==0&&arch==4?"Extra Gain":"Gain 2",juce::dontSendNotification);
 knobs[2].label.setText(amp==5&&ac==0?"Normal Bass":"Bass",juce::dontSendNotification);
 knobs[4].label.setText(amp==5&&ac==0?"Normal Treble":"Treble",juce::dontSendNotification);
 knobs[11].label.setText("Brilliant Bass",juce::dontSendNotification);knobs[12].label.setText("Brilliant Treble",juce::dontSendNotification);
 if(amp==5){c(83);if(p.v("British Diamond Cut mode")>.5)k(29);knobs[29].label.setText("Cut",juce::dontSendNotification);choices[83].label.setText("Cut circuit",juce::dontSendNotification);if((int)p.v("British Diamond master")==1||((int)p.v("British Diamond master")==2&&ac==0)){knobs[6].slider.setVisible(false);knobs[6].label.setVisible(false);}c(18);c(37);if(ac<3)for(int i=26;i<=30;++i)c(i);if(ac==3){c(84);knobs[0].label.setText("Normal Volume",juce::dontSendNotification);knobs[1].label.setText("EF86 Volume",juce::dontSendNotification);}if(ac==4){k(30);k(31);knobs[0].label.setText("Gain",juce::dontSendNotification);knobs[1].label.setText("Normal Volume",juce::dontSendNotification);}if(ac>=3){knobs[5].slider.setVisible(false);knobs[5].label.setVisible(false);}if(ac==0){for(int i=31;i<=36;++i)c(i);k(11);k(12);}if(ac==1){c(19);c(20);c(21);c(40);}if(ac==2){for(int i:{22,40,41,42,46,87})c(i);choices[22].label.setText("Early Tight",juce::dontSendNotification);}
 for(int n=0;n<2;++n){const bool hot=(int)p.v(n==0?"British Diamond EQ 1":"British Diamond EQ 2")==2;const char* normalDepth[]={"5.6k","6.8k","8.2k","10k (Native)","12k"};const char* hotDepth[]={"15k","20k","26k","33k (Native)","42k"};for(int j=0;j<5;++j)choices[28+n*5].box.changeItemText(j+1,hot?hotDepth[j]:normalDepth[j]);} const char* names[]={"Bright","Shift","Depth","EQ","Bypass"};for(int i=0;i<5;++i){choices[26+i].label.setText(juce::String(ac==0?"Normal ":"")+names[i],juce::dontSendNotification);choices[31+i].label.setText(juce::String("Brilliant ")+names[i],juce::dontSendNotification);}}
 toggles[0].button.setButtonText("Extra gain stage");toggles[10].button.setButtonText("Feel / Tight");choices[79].label.setText("Stage voicing",juce::dontSendNotification);choices[57].label.setText("Smooth",juce::dontSendNotification);choices[82].label.setText("Shift",juce::dontSendNotification);choices[58].label.setText("Scoop",juce::dontSendNotification);choices[45].label.setText("Gain stages",juce::dontSendNotification);choices[54].label.setText("Circuit / HT",juce::dontSendNotification);choices[9].label.setText("Clipping",juce::dontSendNotification);choices[9].box.changeItemText(1,godzilla?"60s / Off":"Off");choices[9].box.changeItemText(2,godzilla?"80s / 24V":"20V");choices[9].box.changeItemText(3,godzilla?"Modern / 15V":"12V");choices[9].box.changeItemText(4,godzilla?"Custom asymmetric":"Asymmetric");choices[9].box.changeItemText(5,godzilla?"Soft Asymmetric":"Reverse asymmetric");choices[9].box.setItemEnabled(6,amp==0&&(arch==1||arch==4));choices[13].label.setText(godzilla?"Gain 1 Bright":"Bright cap",juce::dontSendNotification);choices[53].label.setText("Gain 1 Bright",juce::dontSendNotification);choices[49].label.setText("Gain 2 Bright",juce::dontSendNotification);knobs[14].label.setText("Saturation Trim",juce::dontSendNotification);toggles[1].button.setButtonText("Low input");choices[55].label.setText("Edge",juce::dontSendNotification);choices[56].label.setText("Clipping",juce::dontSendNotification);toggles[12].button.setButtonText("Feel / Bleed");knobs[15].label.setText("Modern NFB",juce::dontSendNotification);knobs[16].label.setText("Modern Resonance",juce::dontSendNotification);
 knobs[8].label.setText(amp==0?"Volume":"Channel volume",juce::dontSendNotification);
 }
 if(!cabinetPage&&amp==0&&arch==7){for(int i:{1,8,14,28}){knobs[i].slider.setVisible(false);knobs[i].label.setVisible(false);}for(int i:{7,8,9,13,45,49,53,54,57,58,79,80,82}){choices[i].box.setVisible(false);choices[i].label.setVisible(false);}for(int i:{0,1,10})toggles[i].button.setVisible(false);c(85);c(86);c(88);c(89);choices[89].label.setText("Bright",juce::dontSendNotification);choices[88].label.setText("Voicing",juce::dontSendNotification);choices[85].label.setText("Boost",juce::dontSendNotification);choices[86].label.setText("Smooth",juce::dontSendNotification);}
 if(cabinetPage){for(int i=18;i<27;++i)k(i);c(59);c(60);t(13);t(14);}
 for(auto* b:{&load,&previous,&next,&rename,&remove})b->setVisible(cabinetPage);browser.setVisible(cabinetPage);
 const bool split=p.v("Cab routing")>.5f;
 cabRoute.setVisible(cabinetPage);
 for(auto& k:irMixer){
  k.label.setVisible(cabinetPage&&split);k.slider.setVisible(cabinetPage&&split);
  const bool active=p.getTotalNumOutputChannels()==2&&leftLabel.isNotEmpty()&&rightLabel.isNotEmpty();
  k.label.setEnabled(active);k.slider.setEnabled(active);
 }
 editLeft.setVisible(cabinetPage&&split);editRight.setVisible(cabinetPage&&split);
 const auto revision=p.irRevision.load();
 if(cabinetPage&&(split!=wasSplit||revision!=seenRevision)){
  wasSplit=split;seenRevision=revision;selectCab(editingRight);
 }
 const bool boostLevelEnabled=godzilla&&p.v("Godzilla Boost Mode")>=2.f;
 knobs[28].slider.setEnabled(boostLevelEnabled);knobs[28].label.setEnabled(boostLevelEnabled);knobs[28].slider.setAlpha(boostLevelEnabled?1.f:.35f);knobs[28].label.setAlpha(boostLevelEnabled?1.f:.55f);
 choices[45].label.setText("Boost mode",juce::dontSendNotification);choices[45].box.changeItemText(1,"Reduced");choices[45].box.changeItemText(2,"Off / Normal");choices[45].box.changeItemText(3,"Boost I");choices[45].box.changeItemText(4,"Boost II");
 choices[5].box.setEnabled(p.v("Link power")<.5f);choices[5].box.setSelectedItemIndex(p.v("Link power")>.5f?power:(int)p.v("Power amp"),juce::dontSendNotification);
 ampTab.setToggleState(!cabinetPage,juce::dontSendNotification);irTab.setToggleState(cabinetPage,juce::dontSendNotification);
 if(controlsInPanel==cabinetPage){juce::Component* dest=cabinetPage?static_cast<juce::Component*>(this):static_cast<juce::Component*>(&ampPanel);for(int i=0;i<(int)knobs.size();++i){auto& q=knobs[i];auto* d=digitalKnob(i)?static_cast<juce::Component*>(this):dest;d->addChildComponent(q.label);d->addChildComponent(q.slider);}for(int i=0;i<(int)choices.size();++i){auto& q=choices[i];auto* d=digitalChoice(i)?static_cast<juce::Component*>(this):dest;d->addChildComponent(q.label);d->addChildComponent(q.box);}for(int i=0;i<(int)toggles.size();++i){auto* d=digitalToggle(i)?static_cast<juce::Component*>(this):dest;d->addChildComponent(toggles[i].button);}controlsInPanel=!cabinetPage;}
 ampViewport.setVisible(!cabinetPage);resized();repaint();
 }
 void paint(juce::Graphics& g) override {g.fillAll(juce::Colour(0xff171b20));g.setColour(juce::Colour(0xffe2b77b));g.setFont(24.f);g.drawFittedText(juce::String(JucePlugin_Name).toUpperCase(),20,8,getWidth()-492,40,juce::Justification::centredLeft,1);g.setFont(13.f);
 g.drawText("AMP IN",getWidth()-451,10,59,34,juce::Justification::centred);
 g.setColour(juce::Colour(0xff202b33));g.fillRoundedRectangle(12.f,52.f,float(getWidth()-24),108.f,6.f);g.setColour(juce::Colour(0xff4a5b68));g.drawRoundedRectangle(12.f,52.f,float(getWidth()-24),108.f,6.f,1.f);g.setColour(juce::Colour(0xffa9bdcc));g.setFont(juce::FontOptions(12.f,juce::Font::bold));g.drawText("PLUGIN / DIGITAL",24,54,160,19,juce::Justification::centredLeft);g.setFont(14.f);if(cabinetPage){const int graphTop=p.v("Cab routing")>.5f?352:310;
 auto area=juce::Rectangle<float>(55,(float)graphTop,(float)getWidth()-90,(float)(getHeight()-340-graphTop));g.setColour(juce::Colour(0xff101418));g.fillRect(area);g.setColour(juce::Colours::grey);for(int db=0;db>=-60;db-=10){float y=area.getY()-db*area.getHeight()/60;g.drawHorizontalLine((int)y,area.getX(),area.getRight());g.drawText(juce::String(db),10,(int)y-8,40,16,juce::Justification::centredRight);}for(int f:{20,50,100,200,500,1000,2000,5000,10000,20000}){float x=area.getX()+area.getWidth()*(float)(std::log10(f/20.)/3.);g.drawVerticalLine((int)x,area.getY(),area.getBottom());g.drawText(juce::String(f),(int)x-20,(int)area.getBottom()+4,40,18,juce::Justification::centred);}if(!spectrum.empty()){float peak=*std::max_element(spectrum.begin(),spectrum.end());juce::Path path;for(int i=0;i<(int)area.getWidth();++i){double f=20*std::pow(1000.,i/area.getWidth());double bin=f*32768/graphRate;if(bin>=spectrum.size()-1)break;int k=(int)bin;float mag=spectrum[k]+(spectrum[k+1]-spectrum[k])*(float)(bin-k);float db=juce::Decibels::gainToDecibels(mag/std::max(peak,1e-12f),-60.f);float y=area.getY()-juce::jlimit(-60.f,0.f,db)*area.getHeight()/60;if(i==0)path.startNewSubPath(area.getX()+i,y);else path.lineTo(area.getX()+i,y);}g.setColour(juce::Colour(0xffe2b77b));g.strokePath(path,juce::PathStrokeType(1.5f));}if(p.v("Cab routing")>.5f){
  const int w=(getWidth()-40)/2;
  g.setColour(juce::Colour(editingRight?0xffabb9c2:0xffe2b77b));
  g.drawText("A   "+(leftLabel.isEmpty()?juce::String("No IR"):leftLabel),20,215,w-8,30,juce::Justification::centredLeft);
  g.setColour(juce::Colour(editingRight?0xffe2b77b:0xffabb9c2));
  g.drawText("B   "+(rightLabel.isEmpty()?juce::String("Follows A until assigned"):rightLabel),20+w,215,w,30,juce::Justification::centredLeft);
 }else g.drawText(leftLabel,20,215,getWidth()-40,30,juce::Justification::centredLeft);return;}}
 void resized() override {
 ampRoute.setBounds(getWidth()-388,12,112,30);const int navX=getWidth()-264;ampTab.setBounds(navX,10,108,34);irTab.setBounds(navX+108,10,140,34);
 // Fixed digital strip: independent of amp, channel, boost or cabinet selection.
 const int digitalW=getWidth()-48,knobW=82,comboW=(digitalW-2*knobW-12)/5;
 for(int j=0;j<2;++j){auto& k=knobs[j==0?9:7];const int x=j==0?24:getWidth()-24-knobW;auto r=juce::Rectangle<int>(x,74,knobW,82).reduced(4,0);k.label.setBounds(r.removeFromTop(18));k.slider.setBounds(r);}
 const int digitalChoices[]={10,48,92,47,11};for(int j=0;j<5;++j){auto& c=choices[digitalChoices[j]];auto r=juce::Rectangle<int>(30+knobW+j*comboW,76,comboW,48).reduced(4,0);c.label.setBounds(r.removeFromTop(18));c.box.setBounds(r.removeFromTop(28));}

 if(cabinetPage){
 for(int i=0;i<4;i++){
  const int w=(getWidth()-40)/4;
  auto& k=irMixer[i];
  k.label.setBounds(20+i*w,286,w,19);
  k.slider.setBounds(24+i*w,305,w-8,28);
 }
 const int cx=getWidth()/2-124;
 cabRoute.setBounds(cx,254,132,30);editLeft.setBounds(cx+140,254,50,30);editRight.setBounds(cx+196,254,50,30);
 toggles[5].button.setBounds(getWidth()-204,254,184,30);load.setBounds(20,174,110,32);browser.setBounds(140,174,getWidth()-260,32);previous.setBounds(getWidth()-110,174,40,32);next.setBounds(getWidth()-65,174,40,32);rename.setBounds(20,254,90,30);remove.setBounds(120,254,90,30);int y=getHeight()-310,w=getWidth()-40;for(int i=0;i<9;++i){auto r=juce::Rectangle<int>(20+(i%5)*w/5,y+(i/5)*105,w/5,105).reduced(4,0);knobs[18+i].label.setBounds(r.removeFromTop(22));knobs[18+i].slider.setBounds(r);}for(int i=0;i<2;++i){auto r=juce::Rectangle<int>(20+i*w/4,y+210,w/4,52).reduced(4,0);choices[59+i].label.setBounds(r.removeFromTop(20));choices[59+i].box.setBounds(r);}for(int i=0;i<2;++i)toggles[13+i].button.setBounds(20+i*w/2,y+270,w/2,30);return;}
 ampViewport.setBounds(8,168,getWidth()-16,getHeight()-176);
 const int amp=(int)p.v("Amp"),arch=(int)p.v("British Gold Architecture"),ac=(int)p.v("British Diamond architecture");
 const bool vintage=amp==0&&arch==6,godzilla=amp==0&&arch==2,velociraptor=amp==0&&arch==7,chemistry=amp==0&&arch==5,dual=amp==5&&ac==0;
 struct Section {juce::String title;std::vector<int> k,c,t;};
 std::vector<Section> sections;std::array<bool,32> usedK{};std::array<bool,93> usedC{};std::array<bool,18> usedT{};
 for(int i=0;i<(int)usedK.size();++i)usedK[i]=digitalKnob(i);for(int i=0;i<(int)usedC.size();++i)usedC[i]=digitalChoice(i);for(int i=0;i<(int)usedT.size();++i)usedT[i]=digitalToggle(i);
 auto add=[&](const char* title,std::initializer_list<int> ks,std::initializer_list<int> cs,std::initializer_list<int> ts){
  Section q{title,{},{},{}};for(int i:ks)if(knobs[i].slider.isVisible()&&!usedK[i]){q.k.push_back(i);usedK[i]=true;}for(int i:cs)if(choices[i].box.isVisible()&&!usedC[i]){q.c.push_back(i);usedC[i]=true;}for(int i:ts)if(toggles[i].button.isVisible()&&!usedT[i]){q.t.push_back(i);usedT[i]=true;}if(!q.k.empty()||!q.c.empty()||!q.t.empty())sections.push_back(std::move(q));
 };
 add("MODEL / ARCHITECTURE",{},{1,2,14,18,15,16,4,91},{});
 choices[1].label.setText("Amp model",juce::dontSendNotification);choices[2].label.setText("Architecture",juce::dontSendNotification);
 if(dual){
  add("NORMAL CHANNEL",{0,2,4},{26,30,27,28,29},{});
  add("BRILLIANT CHANNEL",{1,11,12},{31,35,32,33,34,36},{});
 }else if(amp==5&&ac>=3){
  add(ac==3?"ECC83 CHANNEL":"HIGH GAIN CHANNEL",{0,2,4,30,31},{},{});
  add(ac==3?"EF86 CHANNEL":"NORMAL CHANNEL",{1},{84},{});
 }else if(vintage){
  add("NORMAL VOLUME",{0},{65,66},{});
  add("BRIGHT VOLUME",{1},{67},{});
  add("MIXER / SECOND STAGE",{},{68,69,70,72},{});
  add("TONE STACK",{2,3,4},{71,73,80},{});
 }else if(velociraptor){
  add("GAIN",{0},{88,85,86,89},{});
  add("TONE STACK",{2,3,4},{},{});
 }else if(godzilla){
  add("GAIN",{0,1},{53,49},{});
  add("TONE STACK",{2,3,4},{58,82,80},{});
  add("SATURATION",{14},{},{});
  add("CLIPPING",{},{9,56,63,12},{});
  add("BOOST / SMOOTH",{28},{45,57,85,86},{});
 }else{
  add("GAIN",{0,1},{13,26,30,19,20,21},{});
  add("TONE STACK",{2,3,4},{27,28,29,32,33,34,36,58,82,80},{8,9});
  if(amp==5)add("BOOST / DRIVE",{},{22,46,41,42,23,24,25,39,40,35},{6,7});
  else if(chemistry)add("DRIVE / EDGE",{},{55,8,7},{});
  else add("DRIVE / RECOVERY",{},{7,8},{0,6,7,15,16});
  add("INPUT / FEEL",{},{},{1,10,12});
 }
 const size_t lowerRow=sections.size();
 add("MASTER",{6,8,27},{0,37,77,78},{17});
 add("PRESENCE / RESONANCE",{5,17,10,13,15,16},{64,51,52,61,74,75},{11});
 add("POWER AMP",{29},{5,6,81,50,43,44,17,62,76,83,90},{2,3,4});
 add("CLIPPING",{},{9,56,63,12},{});
 const size_t afterLowerRow=sections.size();
 if(godzilla)add("ADDITIONAL CIRCUIT CONTROLS",{},{79,8,54},{1,10,12});
 else add("CIRCUIT OPTIONS",{},{38},{});
 Section misc{"ADDITIONAL CIRCUIT CONTROLS",{},{},{}};for(int i=0;i<(int)knobs.size();++i)if(knobs[i].slider.isVisible()&&!usedK[i])misc.k.push_back(i);for(int i=0;i<(int)choices.size();++i)if(choices[i].box.isVisible()&&!usedC[i])misc.c.push_back(i);for(int i=0;i<(int)toggles.size();++i)if(toggles[i].button.isVisible()&&!usedT[i])misc.t.push_back(i);if(!misc.k.empty()||!misc.c.empty()||!misc.t.empty())sections.push_back(std::move(misc));
 const int width=juce::jmax(100,ampViewport.getWidth()-ampViewport.getScrollBarThickness()-2),gap=10,margin=8;
 const int cols=width>=960?3:2;const int usable=width-2*margin;
 ampPanel.panels.clear();
 auto place=[&](const Section& q,int x,int y,int w,bool wide){
  const int inner=w-16;int top=y+32;
  auto cell=[&](int slot,int count,int height){const int a=slot%count;return juce::Rectangle<int>(x+8+a*inner/count,top+slot/count*height,(a+1)*inner/count-a*inner/count,height).reduced(4,0);};
  if(!q.k.empty()){const int n=juce::jmin((int)q.k.size(),juce::jmax(1,inner/80));for(int i=0;i<(int)q.k.size();++i){auto r=cell(i,n,110);auto& k=knobs[q.k[i]];k.label.setBounds(r.removeFromTop(19));k.slider.setBounds(r.reduced(0,1).withSizeKeepingCentre(juce::jmin(80,r.getWidth()),89));}top+=((int(q.k.size())+n-1)/n)*110+3;}
  if(!q.c.empty()){const int n=q.title=="GAIN"&&q.k.size()==2&&inner>=160?2:q.title=="ADDITIONAL CIRCUIT CONTROLS"?juce::jmax(1,juce::jmin(4,inner/200)):wide?juce::jmax(1,inner/140):(inner>=255?2:1);for(int i=0;i<(int)q.c.size();++i){const int ch=q.title=="ADDITIONAL CIRCUIT CONTROLS"?56:45;auto r=cell(i,n,ch);auto& c=choices[q.c[i]];c.label.setBounds(r.removeFromTop(ch==56?22:17));c.box.setBounds(r.removeFromTop(ch==56?30:26));}top+=((int(q.c.size())+n-1)/n)*(q.title=="ADDITIONAL CIRCUIT CONTROLS"?56:45)+2;}
  if(!q.t.empty()){const bool extra=q.title=="ADDITIONAL CIRCUIT CONTROLS";const int n=extra?juce::jmax(1,juce::jmin(4,inner/200)):(inner>=276?2:1);const int th=extra?34:28;for(int i=0;i<(int)q.t.size();++i)toggles[q.t[i]].button.setBounds(cell(i,n,th));top+=((int(q.t.size())+n-1)/n)*th+3;}
  const int h=top-y+9;ampPanel.panels.push_back({q.title,{x,y,w,h}});return h;
 };
 int y=margin;
 if(!sections.empty()){y+=place(sections.front(),margin,y,usable,true)+gap;}
 size_t first=1;
 auto row=[&](size_t begin,size_t count,const std::vector<int>& weights){int sum=0,offset=0,rowH=0;for(int a:weights)sum+=a;const int available=usable-gap*(int(count)-1);for(size_t j=0;j<count;++j){int x=margin+int(j)*gap+available*offset/sum;int w=available*(offset+weights[j])/sum-available*offset/sum;rowH=juce::jmax(rowH,place(sections[begin+j],x,y,w,false));offset+=weights[j];}y+=rowH+gap;};
 // Godzilla: two aligned gain/bright columns, three EQ knobs, saturation, then independent boost.
 if(godzilla&&sections.size()>=6){
  if(usable>=950)row(1,5,{22,28,12,16,22});else{row(1,2,{2,3});row(3,3,{1,2,2});}first=6;
 }
 for(size_t i=first;i<sections.size();){if(i==lowerRow&&afterLowerRow-lowerRow==4){if(usable>=950)row(i,4,godzilla?std::vector<int>{24,30,16,24}:std::vector<int>{24,30,23,23});else{row(i,2,godzilla?std::vector<int>{2,3}:std::vector<int>{1,1});row(i+2,2,{2,3});}i=afterLowerRow;continue;}if(i==lowerRow&&afterLowerRow-lowerRow==3){if(usable>=900)row(i,3,{29,36,35});else{row(i,2,{1,1});row(i+2,1,{1});}i=afterLowerRow;continue;}const bool wide=sections[i].title=="PROCESSING"||sections[i].title=="ADDITIONAL CIRCUIT CONTROLS";if(wide){y+=place(sections[i],margin,y,usable,true)+gap;++i;continue;}int rowH=0;for(int c=0;c<cols&&i<sections.size();++c){if((i==lowerRow&&c>0)||sections[i].title=="PROCESSING"||sections[i].title=="ADDITIONAL CIRCUIT CONTROLS")break;const int left=margin+c*(usable+gap)/cols,right=margin+(c+1)*(usable+gap)/cols-gap;rowH=juce::jmax(rowH,place(sections[i],left,y,right-left,false));++i;}y+=rowH+gap;}
 ampPanel.setSize(width,juce::jmax(y,ampViewport.getHeight()-2));ampPanel.repaint();
 }

 };
 juce::AudioProcessorEditor* createEditor() override{return new Editor(*this);}
 void getStateInformation(juce::MemoryBlock& b) override{
  auto tree=state.copyState();
  const juce::ScopedLock guard(irLock);
  tree.setProperty("irName",irName,nullptr);tree.setProperty("ir",irData.toBase64Encoding(),nullptr);
  tree.setProperty("rightName",rightName,nullptr);tree.setProperty("rightIR",rightData.toBase64Encoding(),nullptr);
  if(auto xml=tree.createXml())copyXmlToBinary(*xml,b);
 }
 void setStateInformation(const void* d,int n) override{
  auto xml=getXmlFromBinary(d,n);if(!xml)return;
  auto tree=juce::ValueTree::fromXml(*xml);if(!tree.hasType(state.state.getType()))return;
  for(auto id:{"Amp routing","Cab routing","IR A Pan","IR A Level","IR B Pan","IR B Level"})if(!tree.getChildWithProperty("id",id).isValid()){
   juce::ValueTree param("PARAM");param.setProperty("id",id,nullptr);auto* def=state.getParameter(id);param.setProperty("value",def->convertFrom0to1(def->getDefaultValue()),nullptr);
   tree.appendChild(param,nullptr);
  }
  auto restore=[&](bool right,juce::MemoryBlock& data,juce::String& name,const char* key,const char* label){
   data.reset();name.clear();
   if(tree.hasProperty(key)&&data.fromBase64Encoding(tree.getProperty(key).toString())&&data.getSize()&&cab.queue(data,right))
    name=tree.getProperty(label,"Embedded IR").toString();
   else{data.reset();cab.queue(data,right);}
   tree.removeProperty(key,nullptr);tree.removeProperty(label,nullptr);
  };
  {const juce::ScopedLock guard(irLock);
  restore(false,irData,irName,"ir","irName");
  restore(true,rightData,rightName,"rightIR","rightName");}
  state.replaceState(tree);++irRevision;
 }

};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor;}
