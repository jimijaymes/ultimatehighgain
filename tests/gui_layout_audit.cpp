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
 for(int amp=0;amp<6;++amp)for(int voice=0;voice<(amp==0?6:amp==5?3:amp==2?3:amp==4?5:1);++voice){
  set("Amp",amp);if(amp==0)set("British Gold Architecture",voice);if(amp==5)set("British Diamond architecture",voice);if(amp==2)set("American Diamond architecture",voice);if(amp==4)set("American White Modern channel",voice);
  for(int boost: (amp==0&&voice==2?std::vector<int>{0,1,2,3}:std::vector<int>{1})){
   set("Godzilla Boost Mode",boost);
   for(int width:{760,1120,1500}){
    std::cout<<"Checking amp="<<amp<<" voice="<<voice<<" boost="<<boost<<" width="<<width<<std::endl;
    try {e->setSize(width,880);e->cabinetPage=false;e->timerCallback();
    std::vector<juce::Rectangle<int>> bounds,digitalBounds;
    auto check=[&](juce::Component& c){if(!c.isVisible())return;auto r=c.getBounds();const bool digital=c.getParentComponent()==e;auto& list=digital?digitalBounds:bounds;auto area=digital?juce::Rectangle<int>(12,52,e->getWidth()-24,108):e->ampPanel.getLocalBounds();if((!digital&&c.getParentComponent()!=&e->ampPanel)||r.isEmpty()||!area.contains(r))throw std::runtime_error("visible control outside panel");for(auto a:list)if(a.intersects(r)){std::cerr<<"Overlap "<<c.getName()<<" "<<r.toString()<<" with "<<a.toString()<<std::endl;throw std::runtime_error("overlapping visible controls");}list.push_back(r);};
    for(auto& k:e->knobs){check(k.label);check(k.slider);}for(auto& c:e->choices){check(c.label);check(c.box);}for(auto& t:e->toggles)check(t.button);
    if(!e->choices[80].box.isVisible()||e->choices[80].box.getNumItems()!=3)throw std::runtime_error("Mid Boost missing");if(!e->choices[81].box.isVisible()||!e->choices[81].box.isEnabled()||e->choices[81].box.getNumItems()!=2)throw std::runtime_error("Reactive load selector missing");if(bounds.empty()||digitalBounds.size()!=12)throw std::runtime_error("empty or incomplete amplifier editor");
    if(e->knobs[9].slider.getBounds().getRight()>=e->choices[10].box.getX()||e->knobs[7].slider.getX()<=e->choices[11].box.getRight()||!bool(e->knobs[9].slider.getProperties().getWithDefault("digitalTrim",false))||!bool(e->knobs[7].slider.getProperties().getWithDefault("digitalTrim",false)))throw std::runtime_error("digital trim placement");
    const int logicalVoice=(int)p.v("British Gold Architecture");const bool volumeExpected=(amp>=1&&amp<=4)||(amp==0&&(logicalVoice==1||logicalVoice==4));if(e->knobs[8].slider.isVisible()!=volumeExpected)throw std::runtime_error("inactive volume visibility");
    for(auto& q:e->ampPanel.panels)if(q.title=="CLIPPING"){for(int ci:{9,56,63,12})if(e->choices[ci].box.isVisible()&&!q.bounds.contains(e->choices[ci].box.getBounds()))throw std::runtime_error("clipping outside clipping section");}

    if(amp==0&&voice==2){if(e->choices[57].box.getNumItems()!=4)throw std::runtime_error("Smooth III missing");if(e->choices[54].box.getNumItems()!=4||e->choices[79].box.getNumItems()!=4||e->choices[53].box.getNumItems()!=5||e->choices[49].box.getNumItems()!=5)throw std::runtime_error("Titan Hybrid or bright selector missing");if(!e->knobs[28].slider.isVisible()||e->knobs[28].slider.isEnabled()!=(boost>=2))throw std::runtime_error("boost level gating");auto section=[&](juce::Component& c,const juce::String& title){for(const auto& q:e->ampPanel.panels)if(q.title==title&&q.bounds.contains(c.getBounds()))return true;return false;};if(!section(e->knobs[0].slider,"GAIN")||!section(e->choices[53].box,"GAIN")||!section(e->knobs[1].slider,"GAIN")||!section(e->choices[49].box,"GAIN")||!section(e->knobs[28].slider,"BOOST / SMOOTH")||!section(e->choices[45].box,"BOOST / SMOOTH")||!section(e->choices[57].box,"BOOST / SMOOTH"))throw std::runtime_error("Godzilla control grouping");if(e->ampPanel.panels[0].title!="MODEL / ARCHITECTURE"||e->ampPanel.panels[1].title!="GAIN"||e->ampPanel.panels[2].title!="TONE STACK"||e->ampPanel.panels[3].title!="SATURATION"||e->ampPanel.panels[4].title!="CLIPPING"||e->ampPanel.panels[5].title!="BOOST / SMOOTH")throw std::runtime_error("Godzilla section order");if(e->ampPanel.panels[6].title!="MASTER"||e->ampPanel.panels[7].title!="PRESENCE / RESONANCE"||e->ampPanel.panels[8].title!="POWER AMP"||!section(e->choices[9].box,"CLIPPING")||!section(e->knobs[6].slider,"MASTER"))throw std::runtime_error("Godzilla lower row grouping");const auto satPanel=e->ampPanel.panels[3].bounds,clipPanel=e->ampPanel.panels[4].bounds,boostPanel=e->ampPanel.panels[5].bounds;if(clipPanel.getX()<satPanel.getRight()||boostPanel.getX()<clipPanel.getRight()||satPanel.getY()!=clipPanel.getY()||clipPanel.getY()!=boostPanel.getY())throw std::runtime_error("clipping not between saturation and boost");if(!section(e->choices[79].box,"ADDITIONAL CIRCUIT CONTROLS")||!section(e->choices[8].box,"ADDITIONAL CIRCUIT CONTROLS")||!section(e->choices[54].box,"ADDITIONAL CIRCUIT CONTROLS")||!section(e->toggles[10].button,"ADDITIONAL CIRCUIT CONTROLS")||e->choices[79].box.getHeight()!=30||e->choices[79].box.getWidth()<180)throw std::runtime_error("additional circuit controls layout");for(int ki:{0,1,2,3,4,5,6,14,28})if(e->knobs[ki].slider.isVisible()&&e->knobs[ki].slider.getHeight()!=89)throw std::runtime_error("inconsistent knob height");if(e->knobs[0].slider.getBounds().getCentreX()!=e->choices[53].box.getBounds().getCentreX()||e->knobs[1].slider.getBounds().getCentreX()!=e->choices[49].box.getBounds().getCentreX())throw std::runtime_error("gain bright switch alignment");}
    ++cases;
    if(width==1120){auto image=e->createComponentSnapshot(e->getLocalBounds());auto f=output.getChildFile(juce::String("amp-")+juce::String(amp)+"-voice-"+juce::String(voice)+"-boost-"+juce::String(boost)+".png");auto stream=f.createOutputStream();if(stream)juce::PNGImageFormat().writeImageToStream(image,*stream);}
    if(e->toggles[5].button.isVisible())throw std::runtime_error("cabinet enable on amp page");const float cabEnabled=p.v("Cabinet");e->irTab.onClick();if(!e->toggles[5].button.isVisible()||e->toggles[5].button.getY()<168)throw std::runtime_error("cabinet enable missing on cabinet page");if(!e->cabinetPage||e->ampViewport.isVisible()||e->knobs[18].slider.getParentComponent()!=e||!e->irTab.getToggleState()||e->ampTab.getToggleState()||p.v("Cabinet")!=cabEnabled)throw std::runtime_error("cabinet tab routing");e->ampTab.onClick();if(e->cabinetPage||!e->ampViewport.isVisible()||!e->ampTab.getToggleState()||e->irTab.getToggleState()||p.v("Cabinet")!=cabEnabled)throw std::runtime_error("amp tab routing");
    } catch(const std::exception& ex){std::cerr<<"GUI AUDIT FAILED: "<<ex.what()<<std::endl;return 1;}
   }
  }
 }
 std::cout<<"Verified "<<cases<<" layouts and cabinet transitions\n";return 0;
}
