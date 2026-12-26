#include "dectalk/dectalk.h"
#include "dectalk/dectalk_c.h"

#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <vector>

#include "audio_output.h"
#include "frame.h"
#include "ipa_processor.h"
#include "sample.h"
#include "speechPlayer.h"

namespace dectalk {

// ---------------------------------------------------------------------------
// Impl
// ---------------------------------------------------------------------------

struct DECTalk::Impl {
  int sampleRate;
  speechPlayer_handle_t player;
  std::unique_ptr<AudioOutput> audio;

  explicit Impl(int sr) : sampleRate(sr) {
    player = speechPlayer_initialize(sr);
    if (!player) throw std::runtime_error("DECTalk: failed to init speech player");
  }

  ~Impl() {
    audio.reset(); // stop audio before terminating player
    speechPlayer_terminate(player);
  }

  void ensureAudio() {
    if (!audio) {
      audio = std::make_unique<AudioOutput>(sampleRate, [this](::sample* buf, int n) {
        return speechPlayer_synthesize(player, (unsigned int)n, buf);
      });
      audio->start();
    }
  }
};

// ---------------------------------------------------------------------------
// DECTalk
// ---------------------------------------------------------------------------

DECTalk::DECTalk(int sampleRate) : impl_(std::make_unique<Impl>(sampleRate)) {}
DECTalk::~DECTalk() = default;

DECTalk::DECTalk(DECTalk&&) noexcept = default;
DECTalk& DECTalk::operator=(DECTalk&&) noexcept = default;

void DECTalk::speakIPA(const std::string& ipaText, const SynthesisOptions& opts) {
  impl_->ensureAudio();
  auto phonemes =
      ipaToPhonemes(ipaText, opts.speed, opts.basePitch, opts.inflection,
                    opts.clauseType);
  int idx = 0;
  phonemesToFrames(phonemes, [&](speechPlayer_frame_t* frame, double durMs,
                                 double fadeMs) {
    auto dur = (unsigned int)(durMs * impl_->sampleRate / 1000.0);
    auto fade = (unsigned int)(fadeMs * impl_->sampleRate / 1000.0);
    speechPlayer_queueFrame(impl_->player, frame, dur, fade, idx++, false);
  });
}

void DECTalk::pause() {
  if (impl_->audio) impl_->audio->stop();
}

void DECTalk::resume() {
  if (impl_->audio) impl_->audio->start();
}

void DECTalk::stop() {
  if (impl_->audio) impl_->audio->stop();
  // Flush queue by queueing a null frame with purge=true
  speechPlayer_queueFrame(impl_->player, nullptr, 1, 1, -1, true);
}

void DECTalk::ipaToFrames(const std::string& ipaText, FrameCallback cb,
                           const SynthesisOptions& opts) {
  auto phonemes =
      ipaToPhonemes(ipaText, opts.speed, opts.basePitch, opts.inflection,
                    opts.clauseType);
  phonemesToFrames(phonemes, [&](speechPlayer_frame_t* frame, double durMs,
                                 double fadeMs) { cb(frame, durMs, fadeMs); });
}

void DECTalk::queueFrame(Frame* frame, double durationMs, double fadeMs,
                         int userIndex, bool purgeQueue) {
  impl_->ensureAudio();
  auto dur = (unsigned int)(durationMs * impl_->sampleRate / 1000.0);
  auto fade = (unsigned int)(fadeMs * impl_->sampleRate / 1000.0);
  speechPlayer_queueFrame(impl_->player, frame, dur, fade, userIndex,
                          purgeQueue);
}

int DECTalk::synthesize(int16_t* buffer, int numSamples) {
  // Reinterpret int16_t* as sample* — sample.value is int16_t so layout is
  // compatible.
  return speechPlayer_synthesize(impl_->player, (unsigned int)numSamples,
                                 reinterpret_cast<sample*>(buffer));
}

int DECTalk::lastIndex() const {
  return speechPlayer_getLastIndex(impl_->player);
}

} // namespace dectalk

// ---------------------------------------------------------------------------
// C API
// ---------------------------------------------------------------------------

extern "C" {

dectalk_t dectalk_create(int sampleRate) {
  try {
    return new dectalk::DECTalk(sampleRate);
  } catch (...) {
    return nullptr;
  }
}

void dectalk_destroy(dectalk_t handle) {
  delete static_cast<dectalk::DECTalk*>(handle);
}

void dectalk_speak_ipa(dectalk_t handle, const char* ipaUtf8, float speed,
                       float basePitch, float inflection,
                       dectalk_clause_type_t clauseType) {
  dectalk::SynthesisOptions opts;
  opts.speed = speed;
  opts.basePitch = basePitch;
  opts.inflection = inflection;
  opts.clauseType = static_cast<dectalk::ClauseType>(clauseType);
  static_cast<dectalk::DECTalk*>(handle)->speakIPA(ipaUtf8, opts);
}

void dectalk_pause(dectalk_t handle) {
  static_cast<dectalk::DECTalk*>(handle)->pause();
}

void dectalk_resume(dectalk_t handle) {
  static_cast<dectalk::DECTalk*>(handle)->resume();
}

void dectalk_stop(dectalk_t handle) {
  static_cast<dectalk::DECTalk*>(handle)->stop();
}

int dectalk_synthesize(dectalk_t handle, int16_t* buffer, int numSamples) {
  return static_cast<dectalk::DECTalk*>(handle)->synthesize(buffer, numSamples);
}

int dectalk_last_index(dectalk_t handle) {
  return static_cast<dectalk::DECTalk*>(handle)->lastIndex();
}

} // extern "C"
