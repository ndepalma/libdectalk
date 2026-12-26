#include "audio_output.h"

#define MINIAUDIO_IMPLEMENTATION
#include "../vendor/miniaudio.h"

#include <stdexcept>
#include <vector>

namespace dectalk {

// ---------------------------------------------------------------------------
// Impl — defined here so the static callback can access it
// ---------------------------------------------------------------------------

struct AudioOutputImpl {
  ma_device device;
  AudioOutput::SynthesizeFn synthFn;
  bool running = false;
};

static void maDataCallback(ma_device* dev, void* pOutput,
                           const void* /*pInput*/, ma_uint32 frameCount) {
  auto* impl = static_cast<AudioOutputImpl*>(dev->pUserData);
  auto* buf = static_cast<int16_t*>(pOutput);
  std::vector<::sample> mono(frameCount);
  int written = impl->synthFn(mono.data(), (int)frameCount);
  for (ma_uint32 i = 0; i < frameCount; ++i) {
    int16_t v = (i < (ma_uint32)written) ? mono[i].value : 0;
    buf[i * 2 + 0] = v; // L
    buf[i * 2 + 1] = v; // R
  }
}

// ---------------------------------------------------------------------------
// AudioOutput
// ---------------------------------------------------------------------------

AudioOutput::AudioOutput(int sampleRate, SynthesizeFn fn) {
  auto* impl = new AudioOutputImpl();
  impl->synthFn = std::move(fn);

  ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
  cfg.playback.format = ma_format_s16;
  cfg.playback.channels = 2;
  cfg.sampleRate = (ma_uint32)sampleRate;
  cfg.dataCallback = maDataCallback;
  cfg.pUserData = impl;

  if (ma_device_init(nullptr, &cfg, &impl->device) != MA_SUCCESS) {
    delete impl;
    throw std::runtime_error("AudioOutput: failed to init miniaudio device");
  }
  impl_ = impl;
}

AudioOutput::~AudioOutput() {
  auto* impl = static_cast<AudioOutputImpl*>(impl_);
  if (impl->running) stop();
  ma_device_uninit(&impl->device);
  delete impl;
}

void AudioOutput::start() {
  auto* impl = static_cast<AudioOutputImpl*>(impl_);
  if (impl->running) return;
  if (ma_device_start(&impl->device) != MA_SUCCESS)
    throw std::runtime_error("AudioOutput: failed to start device");
  impl->running = true;
}

void AudioOutput::stop() {
  auto* impl = static_cast<AudioOutputImpl*>(impl_);
  if (!impl->running) return;
  ma_device_stop(&impl->device);
  impl->running = false;
}

bool AudioOutput::isRunning() const {
  return static_cast<AudioOutputImpl*>(impl_)->running;
}

} // namespace dectalk
