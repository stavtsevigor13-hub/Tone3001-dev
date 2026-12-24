#include "CompressorGroup.h"
#include "core/Theme.h"
namespace t3k::ui {
namespace {
Knob::Options thresholdOptions() {
  Knob::Options o; o.label="Comp"; o.size=theme::kKnobSizeSecondary;
  o.thumb=Knob::Thumb::secondary; o.scale=&scales::compressorThresholdDb();
  o.defaultValue=static_cast<float>(scales::compressorThresholdDb().fromDisplay(-24.0)); o.help=help::Key::compressor;
  return o;
}
Knob::Options ratioOptions() {
  Knob::Options o; o.label="Ratio"; o.size=theme::kKnobSizeSecondary; o.thumb=Knob::Thumb::secondary;
  o.scale=&scales::compressorRatio(); o.defaultValue=3.0f/11.0f; o.help=help::Key::compressorRatio; return o;
}
Knob::Options mixOptions() {
  Knob::Options o; o.label="Mix"; o.size=theme::kKnobSizeSecondary; o.thumb=Knob::Thumb::secondary;
  o.scale=&scales::percent(); o.defaultValue=1.0f; o.help=help::Key::compressorMix; return o;
}
}
CompressorGroup::CompressorGroup(Services& services)
 : threshold_(services.backend,"compressorThreshold",thresholdOptions()),
   ratio_(services.backend,"compressorRatio",ratioOptions()),
   mix_(services.backend,"compressorMix",mixOptions()),
   power_(services.backend,"compressorEnabled",help::Key::compressorPower) {
 a11y::makeGroup(*this,"Compressor");
 dim_.addAndMakeVisible(threshold_); dim_.addAndMakeVisible(ratio_); dim_.addAndMakeVisible(mix_); dim_.setOff(!power_.value(),false);
 power_.onValueChange=[this](bool on){dim_.setOff(!on);};
 addAndMakeVisible(dim_); addAndMakeVisible(power_); setSize(kWidth,height());
}
void CompressorGroup::resized(){
 const int baseline=getHeight()-Knob::kEditorOverflow;
 const int lift=theme::faceplateChromeLift(theme::kKnobSizeSecondary);
 dim_.setBounds(0,0,3*theme::kKnobSizeSecondary+2*kKnobGap,getHeight());
 threshold_.setTopLeftPosition(0,0);
 ratio_.setTopLeftPosition(theme::kKnobSizeSecondary+kKnobGap,0);
 mix_.setTopLeftPosition(2*(theme::kKnobSizeSecondary+kKnobGap),0);
 power_.setTopLeftPosition(3*theme::kKnobSizeSecondary+2*kKnobGap+10,baseline-theme::kIconBoxSize+lift);
}
}
