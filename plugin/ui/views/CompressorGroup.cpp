#include "CompressorGroup.h"
#include "core/Theme.h"
namespace t3k::ui {
namespace {
Knob::Options thresholdOptions() {
  Knob::Options o; o.label="Comp"; o.size=theme::kKnobSizeSecondary;
  o.thumb=Knob::Thumb::secondary; o.scale=&scales::gateDb();
  o.defaultValue=static_cast<float>(scales::gateDb().fromDisplay(-24.0)); o.help=help::Key::compressor;
  return o;
}
}
CompressorGroup::CompressorGroup(Services& services)
 : threshold_(services.backend,"compressorThreshold",thresholdOptions()),
   power_(services.backend,"compressorEnabled",help::Key::compressorPower) {
 a11y::makeGroup(*this,"Compressor");
 dim_.addAndMakeVisible(threshold_); dim_.setOff(!power_.value(),false);
 power_.onValueChange=[this](bool on){dim_.setOff(!on);};
 addAndMakeVisible(dim_); addAndMakeVisible(power_); setSize(kWidth,height());
}
void CompressorGroup::resized(){
 const int baseline=getHeight()-Knob::kEditorOverflow;
 const int lift=theme::faceplateChromeLift(theme::kKnobSizeSecondary);
 dim_.setBounds(0,0,theme::kKnobSizeSecondary,getHeight());
 threshold_.setTopLeftPosition(0,0);
 power_.setTopLeftPosition(theme::kKnobSizeSecondary+10,baseline-theme::kIconBoxSize+lift);
}
}
