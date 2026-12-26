/**
 * say_hannah.cpp — Port of test_sayHannah.py
 *
 * Plays the word "Hannah" as a sung musical phrase with vibrato, demonstrating
 * low-level frame queuing via the DECTalk C++ API.
 *
 * Sequence:
 *   æ (silent, fade-in)  pitch=150 Hz  120 ms duration  100 ms fade
 *   æ (voiced)           pitch=150 Hz  120 ms duration   40 ms fade
 *   n                    pitch=100 Hz  120 ms duration   40 ms fade
 *   ɑ                    pitch= 90 Hz   80 ms duration   40 ms fade
 *   (silence)                           40 ms duration   40 ms fade
 */

#include <chrono>
#include <cstring>
#include <thread>

#include "dectalk/dectalk.h"
#include "frame.h"
#include "phoneme_data.h"

int main() {
  constexpr int kSampleRate = 22050;
  dectalk::DECTalk synth(kSampleRate);

  // Helper: build a frame from a phoneme key with given pitch
  auto makeFrame = [&](const char* ipaChr, double pitch) {
    speechPlayer_frame_t f{};
    f.outputGain = 1.0;
    f.preFormantGain = 1.0;
    f.vibratoPitchOffset = 0.1;
    f.vibratoSpeed = 5.5;
    f.voicePitch = pitch;
    f.endVoicePitch = pitch;

    const dectalk::PhonemeEntry* e = dectalk::lookupPhoneme(ipaChr);
    if (e) {
      const dectalk::PhonemeFrameParams& p = e->params;
      f.voiceAmplitude = p.voiceAmplitude;
      f.aspirationAmplitude = p.aspirationAmplitude;
      f.cf1 = p.cf1;  f.cf2 = p.cf2;  f.cf3 = p.cf3;
      f.cf4 = p.cf4;  f.cf5 = p.cf5;  f.cf6 = p.cf6;
      f.cfNP = p.cfNP; f.cfN0 = p.cfN0;
      f.cb1 = p.cb1;  f.cb2 = p.cb2;  f.cb3 = p.cb3;
      f.cb4 = p.cb4;  f.cb5 = p.cb5;  f.cb6 = p.cb6;
      f.cbNP = p.cbNP; f.cbN0 = p.cbN0; f.caNP = p.caNP;
      f.fricationAmplitude = p.fricationAmplitude;
      f.pf1 = p.pf1;  f.pf2 = p.pf2;  f.pf3 = p.pf3;
      f.pf4 = p.pf4;  f.pf5 = p.pf5;  f.pf6 = p.pf6;
      f.pb1 = p.pb1;  f.pb2 = p.pb2;  f.pb3 = p.pb3;
      f.pb4 = p.pb4;  f.pb5 = p.pb5;  f.pb6 = p.pb6;
      f.pa1 = p.pa1;  f.pa2 = p.pa2;  f.pa3 = p.pa3;
      f.pa4 = p.pa4;  f.pa5 = p.pa5;  f.pa6 = p.pa6;
      f.parallelBypass = p.parallelBypass;
    }
    return f;
  };

  // æ — silent (fade in)
  auto ae = makeFrame("\xc3\xa6", 150.0); // UTF-8 for 'æ'
  ae.voiceAmplitude = 0.0;
  synth.queueFrame(&ae, 120.0, 100.0);

  // æ — voiced
  ae.voiceAmplitude = 1.0;
  synth.queueFrame(&ae, 120.0, 40.0);

  // n
  auto n = makeFrame("n", 100.0);
  synth.queueFrame(&n, 120.0, 40.0);

  // ɑ
  auto alpha = makeFrame("\xc9\x91", 90.0); // UTF-8 for 'ɑ'
  synth.queueFrame(&alpha, 80.0, 40.0);

  // silence
  synth.queueFrame(nullptr, 40.0, 40.0);

  // Wait for playback to finish (~0.5 s of audio)
  std::this_thread::sleep_for(std::chrono::milliseconds(1000));
  return 0;
}
