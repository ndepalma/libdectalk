#pragma once

#include <functional>
#include <string>
#include <vector>

#include "dectalk/dectalk.h"

namespace dectalk {

/** Internal representation of a phoneme with timing and pitch applied. */
struct Phoneme {
  const char* key; // pointer into kPhonemeTable, nullptr for silence
  bool isSilence;
  bool isPreStopGap;
  bool isPostStopAspiration;
  bool isVoiced;
  bool isVowel;
  bool isStop;
  bool isAfricate;
  bool isLiquid;
  bool isNasal;
  bool isSemivowel;
  bool copyAdjacent;
  bool syllableStart;
  bool wordStart;
  bool lengthened;
  bool tiedTo;
  bool tiedFrom;
  int stress; // 0=none, 1=primary, 2=secondary
  double duration;     // ms
  double fadeDuration; // ms
  double voicePitch;
  double endVoicePitch;
};

/**
 * Convert a UTF-8 IPA string into a list of Phoneme structs with
 * timing and pitch set according to the given options.
 */
std::vector<Phoneme> ipaToPhonemes(const std::string& ipaUtf8, double speed,
                                   double basePitch, double inflection,
                                   ClauseType clauseType);

/**
 * Walk the phoneme list and call @p cb for each frame.
 * frame is nullptr for silence segments.
 */
void phonemesToFrames(
    const std::vector<Phoneme>& phonemes,
    std::function<void(speechPlayer_frame_t* frame, double durationMs,
                       double fadeDurationMs)>
        cb);

} // namespace dectalk
