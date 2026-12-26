// Auto-generated from data.py — do not edit manually.
#pragma once

namespace dectalk {

/** Klatt formant parameters for a single phoneme. */
struct PhonemeFrameParams {
  double voiceAmplitude, aspirationAmplitude;
  double cf1, cf2, cf3, cf4, cf5, cf6, cfNP, cfN0;
  double cb1, cb2, cb3, cb4, cb5, cb6, cbNP, cbN0, caNP;
  double fricationAmplitude;
  double pf1, pf2, pf3, pf4, pf5, pf6;
  double pb1, pb2, pb3, pb4, pb5, pb6;
  double pa1, pa2, pa3, pa4, pa5, pa6;
  double parallelBypass;
};

/** One entry in the phoneme lookup table. */
struct PhonemeEntry {
  const char* key; // UTF-8 IPA string
  bool isNasal;
  bool isStop;
  bool isLiquid;
  bool isVowel;
  bool isVoiced;
  bool isSemivowel;
  bool isAfricate;
  bool copyAdjacent;
  PhonemeFrameParams params;
};

/** Look up a phoneme by its UTF-8 IPA key string. Returns nullptr if unknown. */
const PhonemeEntry* lookupPhoneme(const char* key);

/** Return a pointer to the full phoneme table and set *outCount. */
const PhonemeEntry* allPhonemes(int* outCount);

} // namespace dectalk
