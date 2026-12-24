#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>
#include <vector>
#include "services/Services.h"
#include "widgets/BackLink.h"
#include "widgets/DragScroller.h"
#include "widgets/ParamControls.h"
namespace t3k::ui {
class PostDetail : public juce::Component {
public:
 explicit PostDetail(Services& services);
 std::function<void()> onBack;
 DragScroller& scroller() { return *scroller_; }
 void resized() override;
private:
 struct EffectRow;
 Services& services_;
 std::unique_ptr<DragScroller> scroller_;
 juce::Component column_;
 std::unique_ptr<BackLink> back_;\n std::unique_ptr<ParamPowerButton> master_;
 std::vector<std::unique_ptr<EffectRow>> effects_;
};
}
