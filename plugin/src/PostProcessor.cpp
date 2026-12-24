#include "PostProcessor.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr std::array<float, 4> kCombSeconds{0.0297f, 0.0371f, 0.0411f, 0.0437f};
}

void PostProcessor::prepare(double sampleRate, int maximumBlockSize) {
  juce::ignoreUnused(maximumBlockSize);
  sampleRateHz = juce::jmax(8000.0, sampleRate);
  const auto chorusSize = static_cast<size_t>(std::ceil(sampleRateHz * 0.05)) + 8;
  const auto delaySize = static_cast<size_t>(std::ceil(sampleRateHz * 2.1)) + 8;
  for (int ch = 0; ch < kMaxChannels; ++ch) {
    chorusBuffer[ch].assign(chorusSize, 0.0f);
    delayBuffer[ch].assign(delaySize, 0.0f);
    for (int i = 0; i < 4; ++i) {
      const auto size = static_cast<size_t>(std::ceil(sampleRateHz * (kCombSeconds[i] + 0.003f))) + 8;
      reverbBuffer[ch][i].assign(size, 0.0f);
      reverbWrite[ch][i] = 0;
    }
  }
  reset();
}

void PostProcessor::reset() {
  for (int ch = 0; ch < kMaxChannels; ++ch) {
    std::fill(chorusBuffer[ch].begin(), chorusBuffer[ch].end(), 0.0f);
    std::fill(delayBuffer[ch].begin(), delayBuffer[ch].end(), 0.0f);
    for (auto& line : reverbBuffer[ch])
      std::fill(line.begin(), line.end(), 0.0f);
    chorusWrite[ch] = delayWrite[ch] = 0;
    reverbWrite[ch].fill(0);
    chorusLowpass[ch] = delayLowpass[ch] = heldSample[ch] = 0.0f;
    reverbLowpass[ch].fill(0.0f);
  }
  loFiCounter = 0;
  chorusPhase = 0.0f;
}

void PostProcessor::process(juce::AudioBuffer<float>& buffer, const Params& p) noexcept {
  if (!p.enabled || buffer.getNumSamples() == 0)
    return;
  const int channels = juce::jmin(kMaxChannels, buffer.getNumChannels());
  const int samples = buffer.getNumSamples();
  const float sr = static_cast<float>(sampleRateHz);

  // Fixed order: Lo-Fi -> Chorus -> Delay -> Reverb.
  if (p.loFiEnabled) {
    const float bits = 5.0f + juce::jlimit(0.0f, 1.0f, p.loFiBits) * 11.0f;
    const float levels = std::pow(2.0f, bits - 1.0f);
    const int holdEvery = 1 + static_cast<int>(std::round((1.0f - juce::jlimit(0.0f, 1.0f, p.loFiRate)) * 23.0f));
    const float mix = juce::jlimit(0.0f, 1.0f, p.loFiMix);
    for (int i = 0; i < samples; ++i) {
      if (loFiCounter++ % holdEvery == 0) {
        for (int ch = 0; ch < channels; ++ch) {
          const float in = buffer.getSample(ch, i);
          heldSample[ch] = std::round(juce::jlimit(-1.0f, 1.0f, in) * levels) / levels;
        }
      }
      for (int ch = 0; ch < channels; ++ch) {
        const float dry = buffer.getSample(ch, i);
        buffer.setSample(ch, i, dry + (heldSample[ch] - dry) * mix);
      }
    }
  }

  if (p.chorusEnabled) {
    const float mix = juce::jlimit(0.0f, 1.0f, p.chorusMix);
    const float depth = 0.001f + juce::jlimit(0.0f, 1.0f, p.chorusDepth) * 0.009f;
    const float rate = 0.08f + juce::jlimit(0.0f, 1.0f, p.chorusRate) * 4.0f;
    const float tone = 0.03f + juce::jlimit(0.0f, 1.0f, p.chorusTone) * 0.9f;
    for (int i = 0; i < samples; ++i) {
      const float lfo = 0.5f + 0.5f * std::sin(chorusPhase);
      for (int ch = 0; ch < channels; ++ch) {
        auto& ring = chorusBuffer[ch];
        const int size = static_cast<int>(ring.size());
        const int write = chorusWrite[ch];
        ring[static_cast<size_t>(write)] = buffer.getSample(ch, i);
        const float stereoPhase = ch == 0 ? 0.0f : kPi * 0.5f;
        const float mod = 0.5f + 0.5f * std::sin(chorusPhase + stereoPhase);
        const float delayMs = 0.012f + depth * mod;
        const int delay = juce::jlimit(1, size - 2, static_cast<int>(delayMs * sr));
        const int read = (write - delay + size) % size;
        const float wet = ring[static_cast<size_t>(read)];
        chorusLowpass[ch] += tone * (wet - chorusLowpass[ch]);
        const float dry = buffer.getSample(ch, i);
        buffer.setSample(ch, i, dry * (1.0f - mix) + chorusLowpass[ch] * mix);
        chorusWrite[ch] = (write + 1) % size;
      }
      chorusPhase += 2.0f * kPi * rate / sr;
      if (chorusPhase >= 2.0f * kPi) chorusPhase -= 2.0f * kPi;
    }
  }

  if (p.delayEnabled) {
    const float mix = juce::jlimit(0.0f, 1.0f, p.delayMix);
    const float feedback = juce::jlimit(0.0f, 0.92f, p.delayFeedback);
    const float delaySeconds = 0.06f + juce::jlimit(0.0f, 1.0f, p.delayTime) * 1.44f;
    const float tone = 0.02f + juce::jlimit(0.0f, 1.0f, p.delayTone) * 0.96f;
    const int delaySamples = juce::jlimit(1, static_cast<int>(delayBuffer[0].size()) - 2,
                                          static_cast<int>(delaySeconds * sr));
    for (int i = 0; i < samples; ++i) {
      const float inL = buffer.getSample(0, i);
      const float inR = channels > 1 ? buffer.getSample(1, i) : inL;
      const float delayedL = delayBuffer[0][static_cast<size_t>((delayWrite[0] - delaySamples + static_cast<int>(delayBuffer[0].size())) % static_cast<int>(delayBuffer[0].size()))];
      const float delayedR = channels > 1 ? delayBuffer[1][static_cast<size_t>((delayWrite[1] - delaySamples + static_cast<int>(delayBuffer[1].size())) % static_cast<int>(delayBuffer[1].size()))] : delayedL;
      delayLowpass[0] += tone * (delayedL - delayLowpass[0]);
      delayLowpass[1] += tone * (delayedR - delayLowpass[1]);
      delayBuffer[0][static_cast<size_t>(delayWrite[0])] = inL + delayLowpass[1] * feedback;
      delayWrite[0] = (delayWrite[0] + 1) % static_cast<int>(delayBuffer[0].size());
      if (channels > 1) {
        delayBuffer[1][static_cast<size_t>(delayWrite[1])] = inR + delayLowpass[0] * feedback;
        delayWrite[1] = (delayWrite[1] + 1) % static_cast<int>(delayBuffer[1].size());
      }
      buffer.setSample(0, i, inL * (1.0f - mix) + delayedL * mix);
      if (channels > 1)
        buffer.setSample(1, i, inR * (1.0f - mix) + delayedR * mix);
    }
  }

  if (p.reverbEnabled) {
    const float mix = juce::jlimit(0.0f, 1.0f, p.reverbMix);
    const float feedback = 0.55f + juce::jlimit(0.0f, 1.0f, p.reverbSize) * 0.39f;
    const float damping = 0.03f + juce::jlimit(0.0f, 1.0f, p.reverbDamping) * 0.9f;
    const float width = juce::jlimit(0.0f, 1.0f, p.reverbWidth);
    for (int i = 0; i < samples; ++i) {
      float wetL = 0.0f, wetR = 0.0f;
      for (int ch = 0; ch < channels; ++ch) {
        const float input = buffer.getSample(ch, i);
        float sum = 0.0f;
        for (int line = 0; line < 4; ++line) {
          auto& ring = reverbBuffer[ch][line];
          auto& write = reverbWrite[ch][line];
          const float delayed = ring[static_cast<size_t>(write)];
          reverbLowpass[ch][line] += damping * (delayed - reverbLowpass[ch][line]);
          ring[static_cast<size_t>(write)] = input * 0.25f + reverbLowpass[ch][line] * feedback;
          write = (write + 1) % static_cast<int>(ring.size());
          sum += delayed;
        }
        const float wet = sum * 0.25f;
        if (ch == 0) wetL = wet; else wetR = wet;
      }
      if (channels == 1) wetR = wetL;
      const float mid = 0.5f * (wetL + wetR);
      wetL = mid + (wetL - mid) * width;
      wetR = mid + (wetR - mid) * width;
      buffer.setSample(0, i, buffer.getSample(0, i) * (1.0f - mix) + wetL * mix);
      if (channels > 1)
        buffer.setSample(1, i, buffer.getSample(1, i) * (1.0f - mix) + wetR * mix);
    }
  }
}
