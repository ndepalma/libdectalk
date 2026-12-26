#include "ipa_processor.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <numbers>

#include "phoneme_data.h"

namespace dectalk {

// ---------------------------------------------------------------------------
// UTF-8 helpers
// ---------------------------------------------------------------------------

// Decode one UTF-32 codepoint from s, advance *pos by the byte count.
static char32_t utf8Decode(const std::string& s, size_t* pos) {
  unsigned char c = (unsigned char)s[*pos];
  char32_t cp;
  int len;
  if (c < 0x80) {
    cp = c;
    len = 1;
  } else if ((c & 0xE0) == 0xC0) {
    cp = c & 0x1F;
    len = 2;
  } else if ((c & 0xF0) == 0xE0) {
    cp = c & 0x0F;
    len = 3;
  } else {
    cp = c & 0x07;
    len = 4;
  }
  for (int i = 1; i < len; ++i)
    cp = (cp << 6) | ((unsigned char)s[*pos + i] & 0x3F);
  *pos += len;
  return cp;
}

// ---------------------------------------------------------------------------
// IPA parsing  (mirrors _IPAToPhonemesHelper + IPAToPhonemes in ipa.py)
// ---------------------------------------------------------------------------

static const char32_t kStressPrimary = U'ˈ';   // ˈ
static const char32_t kStressSecondary = U'ˌ'; // ˌ
static const char32_t kLengthened = U'ː';      // ː
static const char32_t kTieAbove = U'͡';         // ͡

static std::string encodeUtf8(char32_t cp) {
  std::string out;
  if (cp < 0x80) {
    out += (char)cp;
  } else if (cp < 0x800) {
    out += (char)(0xC0 | (cp >> 6));
    out += (char)(0x80 | (cp & 0x3F));
  } else if (cp < 0x10000) {
    out += (char)(0xE0 | (cp >> 12));
    out += (char)(0x80 | ((cp >> 6) & 0x3F));
    out += (char)(0x80 | (cp & 0x3F));
  } else {
    out += (char)(0xF0 | (cp >> 18));
    out += (char)(0x80 | ((cp >> 12) & 0x3F));
    out += (char)(0x80 | ((cp >> 6) & 0x3F));
    out += (char)(0x80 | (cp & 0x3F));
  }
  return out;
}

// Decode full IPA text into codepoints for easier lookahead.
static std::vector<char32_t> decodeUtf8(const std::string& s) {
  std::vector<char32_t> cps;
  size_t i = 0;
  while (i < s.size()) cps.push_back(utf8Decode(s, &i));
  return cps;
}

static Phoneme makeSilencePhonemef(bool preStopGap) {
  Phoneme p{};
  p.isSilence = true;
  p.isPreStopGap = preStopGap;
  return p;
}

static Phoneme fromEntry(const PhonemeEntry* e) {
  Phoneme p{};
  p.key = e->key;
  p.isVoiced = e->isVoiced;
  p.isVowel = e->isVowel;
  p.isStop = e->isStop;
  p.isAfricate = e->isAfricate;
  p.isLiquid = e->isLiquid;
  p.isNasal = e->isNasal;
  p.isSemivowel = e->isSemivowel;
  p.copyAdjacent = e->copyAdjacent;
  return p;
}

static std::vector<Phoneme> parseIPA(const std::vector<char32_t>& cps) {
  std::vector<Phoneme> out;
  int curStress = 0;
  bool newWord = true;
  int lastIdx = -1; // index into out of last real phoneme

  auto lookupCps = [&](size_t start, int n) -> const PhonemeEntry* {
    std::string key;
    for (int i = 0; i < n && (start + i) < cps.size(); ++i)
      key += encodeUtf8(cps[start + i]);
    return lookupPhoneme(key.c_str());
  };

  for (size_t i = 0; i < cps.size(); ++i) {
    char32_t ch = cps[i];

    if (ch == kStressPrimary) {
      curStress = 1;
      continue;
    }
    if (ch == kStressSecondary) {
      curStress = 2;
      continue;
    }
    if (ch == ' ') {
      newWord = true;
      continue;
    }
    // Skip diacritic-only codepoints that are consumed as part of multi-char keys
    if (ch == kLengthened || ch == kTieAbove) continue;

    bool isLengthened = (i + 1 < cps.size() && cps[i + 1] == kLengthened);
    bool isTiedTo = (i + 1 < cps.size() && cps[i + 1] == kTieAbove);
    bool isTiedFrom = (i > 0 && cps[i - 1] == kTieAbove);

    const PhonemeEntry* entry = nullptr;
    // Try 3-codepoint key first (tie: ch + tie + next)
    if (isTiedTo) entry = lookupCps(i, 3);
    if (!entry && isLengthened) entry = lookupCps(i, 2);
    if (!entry) entry = lookupCps(i, 1);

    if (!entry) continue; // unknown character — skip

    Phoneme p = fromEntry(entry);
    if (curStress) {
      p.stress = curStress;
      curStress = 0;
    }
    p.tiedTo = isTiedTo;
    p.tiedFrom = isTiedFrom;
    p.lengthened = isLengthened;

    // Insert pre-stop silence gap
    if (p.isStop || p.isAfricate) {
      out.push_back(makeSilencePhonemef(true));
    }

    // Post-stop aspiration: previous phoneme was unvoiced stop, this is voiced non-stop
    if (lastIdx >= 0) {
      const Phoneme& prev = out[lastIdx];
      if (prev.isStop && !prev.isVoiced && p.isVoiced && !p.isStop &&
          !p.isAfricate) {
        // insert aspiration phoneme (copy of 'h')
        const PhonemeEntry* h = lookupPhoneme("h");
        if (h) {
          Phoneme asp = fromEntry(h);
          asp.copyAdjacent = true;
          asp.isPostStopAspiration = true;
          out.push_back(asp);
          lastIdx = (int)out.size() - 1;
        }
      }
    }

    if (newWord) {
      newWord = false;
      p.wordStart = true;
      p.syllableStart = true;
    }

    out.push_back(p);
    lastIdx = (int)out.size() - 1;
  }
  return out;
}

// ---------------------------------------------------------------------------
// Correct 'h' / copyAdjacent phonemes — mirror correctHPhonemes()
// ---------------------------------------------------------------------------

static void correctAdjacent(std::vector<Phoneme>& phonemes) {
  for (size_t i = 0; i < phonemes.size(); ++i) {
    if (!phonemes[i].copyAdjacent) continue;
    // Find adjacent non-silence
    const Phoneme* adjacent = nullptr;
    if (i + 1 < phonemes.size() && !phonemes[i + 1].isSilence)
      adjacent = &phonemes[i + 1];
    else if (i > 0 && !phonemes[i - 1].isSilence)
      adjacent = &phonemes[i - 1];
    if (adjacent) {
      phonemes[i].isVoiced = adjacent->isVoiced;
      phonemes[i].isVowel = adjacent->isVowel;
      // The actual Klatt params come from the adjacent entry — store its key
      phonemes[i].key = adjacent->key;
    }
  }
}

// ---------------------------------------------------------------------------
// Timing — mirrors calculatePhonemeTimes()
// ---------------------------------------------------------------------------

static void calculateTiming(std::vector<Phoneme>& phonemes, double speed) {
  const Phoneme* last = nullptr;
  int syllableStress = 0;
  double effectiveSpeed = speed;

  for (size_t i = 0; i < phonemes.size(); ++i) {
    Phoneme& ph = phonemes[i];
    const Phoneme* next = (i + 1 < phonemes.size()) ? &phonemes[i + 1] : nullptr;

    if (ph.syllableStart) {
      syllableStress = ph.stress;
      if (syllableStress == 1)
        effectiveSpeed = speed / 1.4;
      else if (syllableStress == 2)
        effectiveSpeed = speed / 1.1;
      else
        effectiveSpeed = speed;
    }

    double dur = 60.0 / effectiveSpeed;
    double fade = 10.0 / effectiveSpeed;

    if (ph.isPreStopGap) {
      dur = 41.0 / effectiveSpeed;
    } else if (ph.isPostStopAspiration) {
      dur = 20.0 / effectiveSpeed;
    } else if (ph.isStop) {
      dur = std::min(6.0 / effectiveSpeed, 6.0);
      fade = 0.001;
    } else if (ph.isAfricate) {
      dur = 24.0 / effectiveSpeed;
      fade = 0.001;
    } else if (!ph.isVoiced) {
      dur = 45.0 / effectiveSpeed;
    } else {
      if (ph.isVowel) {
        if (last && (last->isLiquid || last->isSemivowel))
          fade = 25.0 / effectiveSpeed;
        if (ph.tiedTo)
          dur = 40.0 / effectiveSpeed;
        else if (ph.tiedFrom) {
          dur = 20.0 / effectiveSpeed;
          fade = 20.0 / effectiveSpeed;
        } else if (!syllableStress && !ph.syllableStart && next &&
                   !next->wordStart &&
                   (next->isLiquid || next->isNasal)) {
          dur = next->isLiquid ? 30.0 / effectiveSpeed : 40.0 / effectiveSpeed;
        }
      } else {
        dur = 30.0 / effectiveSpeed;
        if (ph.isLiquid || ph.isSemivowel) fade = 20.0 / effectiveSpeed;
      }
    }

    if (ph.lengthened) dur *= 1.05;

    ph.duration = dur;
    ph.fadeDuration = fade;
    last = &ph;
  }
}

// ---------------------------------------------------------------------------
// Pitch — mirrors applyPitchPath() and calculatePhonemePitches()
// ---------------------------------------------------------------------------

static void applyPitchPath(std::vector<Phoneme>& phonemes, int startIdx,
                           int endIdx, double basePitch, double inflection,
                           double startPct, double endPct) {
  auto pitchAt = [&](double pct) {
    return basePitch * std::pow(2.0, ((pct - 50.0) / 50.0) * inflection);
  };
  double startPitch = pitchAt(startPct);
  double endPitch = pitchAt(endPct);

  double voicedDur = 0;
  for (int i = startIdx; i < endIdx; ++i)
    if (phonemes[i].isVoiced) voicedDur += phonemes[i].duration;

  double curDur = 0;
  double curPitch = startPitch;
  for (int i = startIdx; i < endIdx; ++i) {
    Phoneme& ph = phonemes[i];
    ph.voicePitch = curPitch;
    if (ph.isVoiced && voicedDur > 0) {
      curDur += ph.duration;
      curPitch = startPitch + (endPitch - startPitch) * (curDur / voicedDur);
    }
    ph.endVoicePitch = curPitch;
  }
}

struct IntonationParams {
  int preHeadStart, preHeadEnd;
  int headExtendFrom, headStart, headEnd;
  std::vector<int> headSteps;
  int headStressEndDelta;
  int headUnstressedRunStartDelta, headUnstressedRunEndDelta;
  int nucleus0Start, nucleus0End;
  int nucleusStart, nucleusEnd;
  int tailStart, tailEnd;
};

static const IntonationParams& intonationFor(ClauseType ct) {
  // clang-format off
  static const IntonationParams kTable[] = {
    // Statement '.'
    {46, 57, 4, 80, 50, {100,75,50,25,0,63,38,13,0}, -16, -8, -5, 64, 8,  70, 18, 24,  8},
    // Comma ','
    {46, 57, 4, 80, 60, {100,75,50,25,0,63,38,13,0}, -16, -8, -5, 34, 52, 78, 34, 34, 52},
    // Question '?'
    {45, 56, 3, 75, 43, {100,75,50,20,60,35,11,0},   -16, -7,  0, 34, 68, 86, 21, 34, 68},
    // Exclamation '!'
    {46, 57, 3, 90, 50, {100,75,50,16,82,50,32,16},  -16, -9,  0, 92,  4, 92, 80, 76,  4},
  };
  // clang-format on
  return kTable[(int)ct];
}

static void calculatePitch(std::vector<Phoneme>& phonemes,
                           double /*speed*/, double basePitch,
                           double inflection, ClauseType ct) {
  const IntonationParams& ip = intonationFor(ct);
  int n = (int)phonemes.size();

  // Pre-head: everything before the first primary stress
  int preHeadStart = 0;
  int preHeadEnd = n;
  for (int i = 0; i < n; ++i) {
    if (phonemes[i].syllableStart && phonemes[i].stress == 1) {
      preHeadEnd = i;
      break;
    }
  }
  if (preHeadEnd > preHeadStart)
    applyPitchPath(phonemes, preHeadStart, preHeadEnd, basePitch, inflection,
                   ip.preHeadStart, ip.preHeadEnd);

  // Tail: after last stressed syllable start
  int tailStart = n, tailEnd = n;
  int nucleusStart = preHeadEnd, nucleusEnd = n;
  for (int i = n - 1; i >= preHeadEnd; --i) {
    if (phonemes[i].syllableStart) {
      if (phonemes[i].stress == 1) {
        nucleusStart = i;
        break;
      } else {
        nucleusEnd = tailStart = i;
      }
    }
  }

  bool hasTail = (tailEnd - tailStart) > 0;
  if (hasTail)
    applyPitchPath(phonemes, tailStart, tailEnd, basePitch, inflection,
                   ip.tailStart, ip.tailEnd);
  if (nucleusEnd > nucleusStart) {
    if (hasTail)
      applyPitchPath(phonemes, nucleusStart, nucleusEnd, basePitch, inflection,
                     ip.nucleusStart, ip.nucleusEnd);
    else
      applyPitchPath(phonemes, nucleusStart, nucleusEnd, basePitch, inflection,
                     ip.nucleus0Start, ip.nucleus0End);
  }

  // Head
  if (preHeadEnd < nucleusStart) {
    int headStartPitch = ip.headStart;
    int headEndPitch = ip.headEnd;
    int lastStressStart = -1;
    int lastUnstressedRunStart = -1;
    int stressEndPitch = 0;
    const auto& steps = ip.headSteps;
    int extendFrom = ip.headExtendFrom;
    int stepIdx = 0;
    auto nextStep = [&]() {
      int s;
      if (stepIdx < (int)steps.size())
        s = steps[stepIdx++];
      else
        s = steps[extendFrom + (stepIdx++ - (int)steps.size()) % ((int)steps.size() - extendFrom)];
      return s;
    };

    for (int i = preHeadEnd; i <= nucleusStart && i < n; ++i) {
      Phoneme& ph = phonemes[i];
      if (ph.syllableStart) {
        if (lastStressStart >= 0) {
          int pct = nextStep();
          int startP = headEndPitch + ((headStartPitch - headEndPitch) * pct / 100);
          stressEndPitch = startP + ip.headStressEndDelta;
          applyPitchPath(phonemes, lastStressStart, i, basePitch, inflection,
                         (double)startP, (double)stressEndPitch);
          lastStressStart = -1;
        }
        if (ph.stress == 1) {
          if (lastUnstressedRunStart >= 0) {
            int usStart = stressEndPitch + ip.headUnstressedRunStartDelta;
            int usEnd = stressEndPitch + ip.headUnstressedRunEndDelta;
            applyPitchPath(phonemes, lastUnstressedRunStart, i, basePitch,
                           inflection, (double)usStart, (double)usEnd);
            lastUnstressedRunStart = -1;
          }
          lastStressStart = i;
        } else if (lastUnstressedRunStart < 0) {
          lastUnstressedRunStart = i;
        }
      }
    }
  }
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

std::vector<Phoneme> ipaToPhonemes(const std::string& ipaUtf8, double speed,
                                   double basePitch, double inflection,
                                   ClauseType clauseType) {
  auto cps = decodeUtf8(ipaUtf8);
  auto phonemes = parseIPA(cps);
  if (phonemes.empty()) return phonemes;
  correctAdjacent(phonemes);
  calculateTiming(phonemes, speed);
  calculatePitch(phonemes, speed, basePitch, inflection, clauseType);
  return phonemes;
}

void phonemesToFrames(
    const std::vector<Phoneme>& phonemes,
    std::function<void(speechPlayer_frame_t* frame, double durationMs,
                       double fadeDurationMs)>
        cb) {
  for (const Phoneme& ph : phonemes) {
    if (ph.isSilence || ph.key == nullptr) {
      cb(nullptr, ph.duration, ph.fadeDuration);
      continue;
    }
    const PhonemeEntry* entry = lookupPhoneme(ph.key);
    if (!entry) {
      cb(nullptr, ph.duration, ph.fadeDuration);
      continue;
    }
    speechPlayer_frame_t frame{};
    frame.preFormantGain = 1.0;
    frame.outputGain = 2.0;
    const PhonemeFrameParams& p = entry->params;
    frame.voiceAmplitude = p.voiceAmplitude;
    frame.aspirationAmplitude = p.aspirationAmplitude;
    frame.cf1 = p.cf1;
    frame.cf2 = p.cf2;
    frame.cf3 = p.cf3;
    frame.cf4 = p.cf4;
    frame.cf5 = p.cf5;
    frame.cf6 = p.cf6;
    frame.cfNP = p.cfNP;
    frame.cfN0 = p.cfN0;
    frame.cb1 = p.cb1;
    frame.cb2 = p.cb2;
    frame.cb3 = p.cb3;
    frame.cb4 = p.cb4;
    frame.cb5 = p.cb5;
    frame.cb6 = p.cb6;
    frame.cbNP = p.cbNP;
    frame.cbN0 = p.cbN0;
    frame.caNP = p.caNP;
    frame.fricationAmplitude = p.fricationAmplitude;
    frame.pf1 = p.pf1;
    frame.pf2 = p.pf2;
    frame.pf3 = p.pf3;
    frame.pf4 = p.pf4;
    frame.pf5 = p.pf5;
    frame.pf6 = p.pf6;
    frame.pb1 = p.pb1;
    frame.pb2 = p.pb2;
    frame.pb3 = p.pb3;
    frame.pb4 = p.pb4;
    frame.pb5 = p.pb5;
    frame.pb6 = p.pb6;
    frame.pa1 = p.pa1;
    frame.pa2 = p.pa2;
    frame.pa3 = p.pa3;
    frame.pa4 = p.pa4;
    frame.pa5 = p.pa5;
    frame.pa6 = p.pa6;
    frame.parallelBypass = p.parallelBypass;
    frame.voicePitch = ph.voicePitch;
    frame.endVoicePitch = ph.endVoicePitch;
    cb(&frame, ph.duration, ph.fadeDuration);
  }
}

} // namespace dectalk
