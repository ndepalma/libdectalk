/**
 * @file dectalk.h
 * @brief libdectalk — C++ public API
 *
 * A Klatt-based speech synthesizer library ported from NV Speech Player.
 * Accepts IPA text and produces audio via a built-in miniaudio output or
 * a caller-owned sample buffer.
 */

#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

// Frame parameter struct — included so callers can build frames directly.
#include "dectalk/frame.h"

using Frame = speechPlayer_frame_t;

namespace dectalk {

/** @brief Controls the pitch intonation pattern applied to spoken text. */
enum class ClauseType {
  Statement,   ///< Falling intonation (period)
  Comma,       ///< Rising then falling (comma)
  Question,    ///< Rising intonation (question mark)
  Exclamation, ///< High-energy emphatic (exclamation mark)
};

/** @brief Parameters controlling IPA synthesis. */
struct SynthesisOptions {
  float speed = 1.0f;      ///< Speech rate multiplier (0.5–2.0)
  float basePitch = 100.f; ///< Fundamental frequency in Hz
  float inflection = 0.5f; ///< Pitch variation depth (0–1)
  ClauseType clauseType = ClauseType::Statement;
};

/**
 * @brief Main synthesizer class.
 *
 * Thread-safety: `queueFrame` and `synthesize` are safe to call from
 * different threads. All other methods must be called from a single thread.
 */
class DECTalk {
 public:
  /**
   * @brief Construct and initialize the synthesizer.
   * @param sampleRate Audio sample rate in Hz (default 22050).
   */
  explicit DECTalk(int sampleRate = 22050);
  ~DECTalk();

  // Non-copyable, movable
  DECTalk(const DECTalk&) = delete;
  DECTalk& operator=(const DECTalk&) = delete;
  DECTalk(DECTalk&&) noexcept;
  DECTalk& operator=(DECTalk&&) noexcept;

  // -------------------------------------------------------------------------
  // High-level: IPA text → audio playback via built-in audio device
  // -------------------------------------------------------------------------

  /**
   * @brief Speak an IPA-encoded string through the system audio device.
   *
   * Starts the audio device on first call. Non-blocking — queues frames and
   * returns immediately.
   *
   * @param ipaText UTF-8 IPA string (e.g. "hæloʊ wɜld").
   * @param opts    Synthesis options (speed, pitch, etc.).
   */
  void speakIPA(const std::string& ipaText,
                const SynthesisOptions& opts = {});

  /** @brief Pause audio playback. */
  void pause();

  /** @brief Resume audio playback after a pause. */
  void resume();

  /** @brief Stop playback and clear the frame queue. */
  void stop();

  // -------------------------------------------------------------------------
  // Mid-level: IPA → frames without audio output
  // -------------------------------------------------------------------------

  /**
   * @brief Convert IPA text to synthesis frames and call @p cb for each one.
   *
   * @param ipaText UTF-8 IPA string.
   * @param cb      Callback invoked per phoneme. `frame` is nullptr for
   *                silence segments.
   * @param opts    Synthesis options.
   */
  using FrameCallback =
      std::function<void(Frame* frame, double durationMs, double fadeMs)>;
  void ipaToFrames(const std::string& ipaText, FrameCallback cb,
                   const SynthesisOptions& opts = {});

  // -------------------------------------------------------------------------
  // Low-level: direct frame queuing and manual synthesis
  // -------------------------------------------------------------------------

  /**
   * @brief Queue a raw synthesis frame.
   *
   * @param frame       Frame parameters. Pass nullptr for a silence segment.
   * @param durationMs  Minimum frame duration in milliseconds.
   * @param fadeMs      Cross-fade duration in milliseconds.
   * @param userIndex   Caller-defined index returned by lastIndex().
   * @param purgeQueue  If true, flush all pending frames first.
   */
  void queueFrame(Frame* frame, double durationMs, double fadeMs,
                  int userIndex = -1, bool purgeQueue = false);

  /**
   * @brief Generate audio samples into a caller-owned buffer.
   *
   * Use this when driving your own audio output instead of the built-in one.
   *
   * @param buffer     Output buffer (int16_t PCM, mono).
   * @param numSamples Number of samples to generate.
   * @return           Number of samples actually written (may be less when
   *                   the queue runs out).
   */
  int synthesize(int16_t* buffer, int numSamples);

  /**
   * @brief Return the userIndex of the most recently completed phoneme.
   * @return -1 if no phoneme has completed yet.
   */
  int lastIndex() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace dectalk
