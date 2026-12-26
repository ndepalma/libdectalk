/**
 * @file frame.h
 * @brief Klatt synthesis frame parameter struct (public definition).
 */

#pragma once

typedef double speechPlayer_frameParam_t;

/**
 * @brief One frame of Klatt synthesis parameters.
 *
 * A frame describes the vocal tract configuration for a short time slice
 * (~5–120 ms). The synthesizer interpolates between consecutive frames to
 * produce smooth speech.
 */
typedef struct speechPlayer_frame_t {
  // Voice source
  speechPlayer_frameParam_t voicePitch;              ///< Fundamental freq (Hz)
  speechPlayer_frameParam_t vibratoPitchOffset;      ///< Semitone offset for vibrato
  speechPlayer_frameParam_t vibratoSpeed;            ///< Vibrato rate (Hz)
  speechPlayer_frameParam_t voiceTurbulenceAmplitude; ///< Breathiness 0–1
  speechPlayer_frameParam_t glottalOpenQuotient;     ///< Glottal open fraction 0–1
  speechPlayer_frameParam_t voiceAmplitude;          ///< Voice amplitude 0–1
  speechPlayer_frameParam_t aspirationAmplitude;     ///< Aspiration amplitude 0–1

  // Cascade formants (frequencies and bandwidths in Hz)
  speechPlayer_frameParam_t cf1, cf2, cf3, cf4, cf5, cf6, cfN0, cfNP;
  speechPlayer_frameParam_t cb1, cb2, cb3, cb4, cb5, cb6, cbN0, cbNP;
  speechPlayer_frameParam_t caNP; ///< Nasal pole amplitude 0–1

  // Frication
  speechPlayer_frameParam_t fricationAmplitude; ///< Frication noise amplitude 0–1

  // Parallel formants
  speechPlayer_frameParam_t pf1, pf2, pf3, pf4, pf5, pf6;
  speechPlayer_frameParam_t pb1, pb2, pb3, pb4, pb5, pb6;
  speechPlayer_frameParam_t pa1, pa2, pa3, pa4, pa5, pa6;
  speechPlayer_frameParam_t parallelBypass; ///< Bypass fraction 0–1

  // Gains
  speechPlayer_frameParam_t preFormantGain; ///< Pre-formant gain 0–1
  speechPlayer_frameParam_t outputGain;     ///< Master output gain 0–1

  // Pitch interpolation
  speechPlayer_frameParam_t endVoicePitch; ///< Pitch at end of frame (Hz)
} speechPlayer_frame_t;
