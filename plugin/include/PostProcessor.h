#pragma once

#include <array>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>

// Fixed, global post-chain effects. This processor is deliberately not a
// ChainBlock: it cannot participate in lane ordering, drag/drop or deletion.
class PostProcessor {
public:
  struct Params {
    bool enabled = true;
    bool loFiEnabled = false;
    float loFiMix = 0.5f;
    float loFiBits = 0.65f;
    float loFiRate = 0.65f;
    bool chorusEnabled = false;
    float chorusMix = 0.25f;
    float chorusRate = 0.35f;
    float chorusDepth = 0.35f;
    float chorusTone = 0.65f;
    bool delayEnabled = false;
    float delayMix = 0.25f;
    float delayTime = 0.35f;
    float delayFeedback = 0.3f;
    float delayTone = 0.65f;
    bool reverbEnabled = false;
    float reverbMix = 0.2f;
    float reverbSize = 0.4f;
    float reverbDamping = 0.5f;
    float reverbWidth = 1.0f;
  };

  void prepare(double sampleRate, int maximumBlockSize);
  void reset();
  void process(juce::AudioBuffer<float>& buffer, const Params& params) noexcept;

private:
  static constexpr int kMaxChannels = 2;
  std::array<std::vector<float>, kMaxChannels> chorusBuffer;
  std::array<std::vector<float>, kMaxChannels> delayBuffer;
  std::array<std::array<std::vector<float>, 4>, kMaxChannels> reverbBuffer;
  std::array<int, kMaxChannels> chorusWrite{}, delayWrite{};
  std::array<std::array<int, 4>, kMaxChannels> reverbWrite{};
  std::array<float, kMaxChannels> chorusLowpass{}, delayLowpass{};
  std::array<std::array<float, 4>, kMaxChannels> reverbLowpass{};
  std::array<float, kMaxChannels> heldSample{};
  int loFiCounter = 0;
  float chorusPhase = 0.0f;
  double sampleRateHz = 48000.0;
};
