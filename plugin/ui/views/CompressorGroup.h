#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "services/Services.h"
#include "core/Theme.h"
#include "widgets/DimGroup.h"
#include "widgets/ParamControls.h"
#include "widgets/AccessibleGroup.h"
namespace t3k::ui {
class CompressorGroup : public juce::Component {
public:
  std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override { return a11y::groupHandler(*this); }
  static constexpr int kKnobGap = 16;
  static constexpr int kWidth = 3 * theme::kKnobSizeSecondary + 2 * kKnobGap + 10 + theme::kIconBoxSize;
  static int height() { return Knob::heightFor(theme::kKnobSizeSecondary); }
  explicit CompressorGroup(Services& services);
  void resized() override;
private:
  DimGroup dim_;
  ParamKnob threshold_, ratio_, mix_;
  ParamPowerButton power_;
};
}
