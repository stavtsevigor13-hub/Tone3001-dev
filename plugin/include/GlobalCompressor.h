#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

// Global, stereo-linked dynamics processor. Kept outside ChainBlock so it
// remains a fixed faceplate control rather than a movable lane item.
class GlobalCompressor {
public:
  struct Params {
    bool enabled = false;
    float thresholdDb = -24.0f;
    float ratio = 4.0f;
    float attackMs = 10.0f;
    float releaseMs = 100.0f;
    float makeupDb = 0.0f;
    float mix = 1.0f;
  };
  void prepare(double sampleRate) noexcept;
  void reset() noexcept;
  void process(juce::AudioBuffer<float>& buffer, const Params& params) noexcept;
private:
  double sampleRateHz = 48000.0;
  float envelope = 0.0f;
};
