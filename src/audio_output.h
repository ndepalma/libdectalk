#pragma once

#include <functional>

#include "sample.h"

namespace dectalk {

/**
 * @brief Cross-platform audio output via miniaudio.
 *
 * Calls a user-supplied synthesize callback to fill each audio buffer.
 */
class AudioOutput {
 public:
  /** synthesize(buffer, numSamples) → samples actually written */
  using SynthesizeFn = std::function<int(::sample* buf, int numSamples)>;

  explicit AudioOutput(int sampleRate, SynthesizeFn fn);
  ~AudioOutput();

  void start();
  void stop();
  bool isRunning() const;

 private:
  void* impl_; // pimpl — defined in audio_output.cpp
};

} // namespace dectalk
