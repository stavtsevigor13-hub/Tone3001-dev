#include "GlobalCompressor.h"
#include <algorithm>
#include <cmath>

void GlobalCompressor::prepare(double sampleRate) noexcept {
  sampleRateHz = juce::jmax(8000.0, sampleRate);
  reset();
}
void GlobalCompressor::reset() noexcept { envelope = 0.0f; }

void GlobalCompressor::process(juce::AudioBuffer<float>& buffer, const Params& p) noexcept {
  if (!p.enabled) { reset(); return; }
  if (buffer.getNumSamples() == 0) return;
  const int channels = juce::jmin(2, buffer.getNumChannels());
  if (channels == 0) return;
  const float attack = std::exp(-1.0f / (0.001f * juce::jmax(0.1f, p.attackMs) * static_cast<float>(sampleRateHz)));
  const float release = std::exp(-1.0f / (0.001f * juce::jmax(1.0f, p.releaseMs) * static_cast<float>(sampleRateHz)));
  const float makeup = juce::Decibels::decibelsToGain(p.makeupDb);
  const float mix = juce::jlimit(0.0f, 1.0f, p.mix);
  const float ratio = juce::jmax(1.0f, p.ratio);
  const float threshold = p.thresholdDb;
  auto* left = buffer.getWritePointer(0);
  auto* right = channels > 1 ? buffer.getWritePointer(1) : nullptr;
  for (int i = 0; i < buffer.getNumSamples(); ++i) {
    const float peak = right ? juce::jmax(std::abs(left[i]), std::abs(right[i])) : std::abs(left[i]);
    const float coefficient = peak > envelope ? attack : release;
    envelope = coefficient * envelope + (1.0f - coefficient) * peak;
    const float levelDb = juce::Decibels::gainToDecibels(juce::jmax(envelope, 1.0e-8f));
    const float over = levelDb - threshold;
    const float reductionDb = over > 0.0f ? over * (1.0f / ratio - 1.0f) : 0.0f;
    const float gain = juce::Decibels::decibelsToGain(reductionDb) * makeup;
    const float dryL = left[i];
    left[i] = dryL + (dryL * gain - dryL) * mix;
    if (right) {
      const float dryR = right[i];
      right[i] = dryR + (dryR * gain - dryR) * mix;
    }
  }
}
