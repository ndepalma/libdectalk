/**
 * @file dectalk_c.h
 * @brief libdectalk — C-compatible API
 *
 * A thin C wrapper around the C++ DECTalk class, suitable for use from C,
 * Python ctypes, Rust FFI, and similar bindings.
 */

#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Opaque handle returned by dectalk_create(). */
typedef void* dectalk_t;

/** Clause type constants for dectalk_speak_ipa(). */
typedef enum {
  DECTALK_CLAUSE_STATEMENT = 0,
  DECTALK_CLAUSE_COMMA = 1,
  DECTALK_CLAUSE_QUESTION = 2,
  DECTALK_CLAUSE_EXCLAMATION = 3,
} dectalk_clause_type_t;

/**
 * @brief Create a new synthesizer instance.
 * @param sampleRate Audio sample rate in Hz (e.g. 22050).
 * @return Handle to pass to all subsequent calls, or NULL on failure.
 */
dectalk_t dectalk_create(int sampleRate);

/**
 * @brief Destroy a synthesizer instance and free all resources.
 * @param handle Handle returned by dectalk_create().
 */
void dectalk_destroy(dectalk_t handle);

/**
 * @brief Speak an IPA string through the system audio device.
 * @param handle     Synthesizer handle.
 * @param ipaUtf8    UTF-8 IPA string.
 * @param speed      Rate multiplier (0.5–2.0, default 1.0).
 * @param basePitch  Fundamental frequency in Hz (default 100).
 * @param inflection Pitch variation depth 0–1 (default 0.5).
 * @param clauseType One of the dectalk_clause_type_t constants.
 */
void dectalk_speak_ipa(dectalk_t handle, const char* ipaUtf8, float speed,
                       float basePitch, float inflection,
                       dectalk_clause_type_t clauseType);

/** @brief Pause audio playback. */
void dectalk_pause(dectalk_t handle);

/** @brief Resume audio playback. */
void dectalk_resume(dectalk_t handle);

/** @brief Stop playback and clear the frame queue. */
void dectalk_stop(dectalk_t handle);

/**
 * @brief Generate audio samples into a caller-owned int16_t buffer.
 * @param handle     Synthesizer handle.
 * @param buffer     Output buffer (mono int16_t PCM).
 * @param numSamples Samples to generate.
 * @return           Samples actually written.
 */
int dectalk_synthesize(dectalk_t handle, int16_t* buffer, int numSamples);

/**
 * @brief Return the userIndex of the most recently completed phoneme.
 * @return -1 if none completed yet.
 */
int dectalk_last_index(dectalk_t handle);

#ifdef __cplusplus
}
#endif
