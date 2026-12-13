#ifndef JucePlugin_Name
#define JucePlugin_Name "Ultimate High Gain GUI audit"
#endif
#include "../Plugin.cpp"
#include <iostream>
#include <stdexcept>
int main(){
 juce::ScopedJuceInitialiser_GUI init;
 Processor p;
 std::unique_ptr<juce::AudioProcessorEditor> owned(p.createEditor());
 auto* e=static_cast<Processor::Editor*>(owned.get());
 auto set=[&](const char* id,float value){auto* a=p.state.getParameter(id);a->setValueNotifyingHost(a->convertTo0to1(value));};
 auto output=juce::File::getCurrentWorkingDirectory().getChildFile("gui-snapshots");output.createDirectory();
 int cases=0;
 for(int amp=0;amp<6;++amp)for(int voice=0;voice<(amp==0?7:amp==5?3:amp==2?3:amp==4?5:1);++voice){
  set("Amp",amp);if(amp==0)set("British Gold voicing",voice);if(amp==5)set("British Diamond architecture",voice);if(amp==2)set("American Diamond architecture",voice);if(amp==4)set("American White Modern channel",voice);
  for(int boost: (amp==0&&voice==2?std::vector<int>{0,1,2,3}:std::vector<int>{1})){
   set("Godzilla gain stages",boost);
   for(int width:{760,1120,1500}){
    e->setSize(width,880);e->cabinetPage=false;e->timerCallback();
    std::vector<juce::Rectangle<int>> bounds;
    auto check=[&](juce::Component& c){if(!c.isVisible())return;auto r=c.getBounds();if(c.getParentComponent()!=&e->ampPanel||r.isEmpty()||!e->ampPanel.getLocalBounds().contains(r))throw std::runtime_error("visible control outside panel");for(auto a:bounds)if(a.intersects(r))throw std::runtime_error("overlapping visible controls");bounds.push_back(r);};
    for(auto& k:e->knobs){check(k.label);check(k.slider);}for(auto& c:e->choices){check(c.label);check(c.box);}for(auto& t:e->toggles)check(t.button);
    if(bounds.empty())throw std::runtime_error("empty amplifier editor");
    ++cases;
    if(width==1120){auto image=e->ampPanel.createComponentSnapshot(e->ampPanel.getLocalBounds());auto f=output.getChildFile(juce::String("amp-")+juce::String(amp)+"-voice-"+juce::String(voice)+"-boost-"+juce::String(boost)+".png");auto stream=f.createOutputStream();if(stream)juce::PNGImageFormat().writeImageToStream(image,*stream);}
    e->cabinetPage=true;e->timerCallback();if(e->ampViewport.isVisible()||e->knobs[18].slider.getParentComponent()!=e)throw std::runtime_error("cabinet tab routing");
   }
  }
 }
 std::cout<<"Verified "<<cases<<" layouts and cabinet transitions\n";return 0;
}
