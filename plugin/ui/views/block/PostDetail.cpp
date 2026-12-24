#include "PostDetail.h"
#include "core/Fonts.h"
#include "core/Theme.h"
namespace t3k::ui {
struct PostDetail::EffectRow : juce::Component {
 EffectRow(Services& s, juce::String title, juce::String enabled, help::Key help,
           std::initializer_list<std::pair<const char*, const char*>> controls)
   : label(std::move(title)), power(s.backend, enabled, help) {
   addAndMakeVisible(power);
   for (const auto& c : controls) {
     Knob::Options o; o.label=c.second; o.scale=&scales::percent(); o.defaultValue=0.5f;
     auto knob=std::make_unique<ParamKnob>(s.backend,c.first,o);
     addAndMakeVisible(*knob); knobs.push_back(std::move(knob));
   }
 }
 void paint(juce::Graphics& g) override {
   g.setColour(theme::kBorder); g.drawHorizontalLine(0,0.0f,(float)getWidth());
   g.setColour(theme::kWhite); g.setFont(Fonts::mono(13,true));
   g.drawText(label,0,10,150,22,juce::Justification::centredLeft);
 }
 void resized() override {
   power.setBounds(0,40,24,24);
   int x=170; for(auto& k:knobs){k->setTopLeftPosition(x,22);x+=82;}
 }
 juce::String label;
 ParamPowerButton power;
 std::vector<std::unique_ptr<ParamKnob>> knobs;
};
PostDetail::PostDetail(Services& s)
 : services_(s), scroller_(std::make_unique<DragScroller>(DragScroller::Axis::vertical)),
   back_(std::make_unique<BackLink>("POST",help::Key::backToChain)) {
 a11y::makeGroup(*this,"POST effects");
 back_->onClick=[this]{if(onBack)onBack();}; column_.addAndMakeVisible(*back_);\n master_=std::make_unique<ParamPowerButton>(s.backend,"postEnabled",help::Key::pitchPower);column_.addAndMakeVisible(*master_);
 effects_.push_back(std::make_unique<EffectRow>(s,"LO-FI","postLofiEnabled",help::Key::pitchPower,
   std::initializer_list<std::pair<const char*,const char*>>{{"postLofiMix","Mix"},{"postLofiBits","Bits"},{"postLofiRate","Rate"}}));
 effects_.push_back(std::make_unique<EffectRow>(s,"CHORUS","postChorusEnabled",help::Key::pitchPower,
   std::initializer_list<std::pair<const char*,const char*>>{{"postChorusMix","Mix"},{"postChorusRate","Rate"},{"postChorusDepth","Depth"},{"postChorusTone","Tone"}}));
 effects_.push_back(std::make_unique<EffectRow>(s,"DELAY","postDelayEnabled",help::Key::pitchPower,
   std::initializer_list<std::pair<const char*,const char*>>{{"postDelayMix","Mix"},{"postDelayTime","Time"},{"postDelayFeedback","Feedback"},{"postDelayTone","Tone"}}));
 effects_.push_back(std::make_unique<EffectRow>(s,"REVERB","postReverbEnabled",help::Key::pitchPower,
   std::initializer_list<std::pair<const char*,const char*>>{{"postReverbMix","Mix"},{"postReverbSize","Size"},{"postReverbDamping","Damping"},{"postReverbWidth","Width"}}));
 for(auto& e:effects_)column_.addAndMakeVisible(*e);
 scroller_->setViewedComponent(&column_,false);addAndMakeVisible(*scroller_);
}
void PostDetail::resized(){
 scroller_->setBounds(getLocalBounds()); const int w=juce::jmin(800,getWidth()-48),x=(getWidth()-w)/2;
 back_->setBounds(x,24,150,22);master_->setTopLeftPosition(x+160,24);int y=62;
 for(auto& e:effects_){e->setBounds(x,y,w,104);y+=112;}
 column_.setSize(getWidth(),y+24);
}
}
