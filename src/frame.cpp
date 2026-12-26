/*
This file is a part of the NV Speech Player project.
URL: https://bitbucket.org/nvaccess/speechplayer
Copyright 2014 NV Access Limited.
This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License version 2.0, as
published by the Free Software Foundation.
This license can be found at:
http://www.gnu.org/licenses/old-licenses/gpl-2.0.html
*/

#include <algorithm>
#include <cstring>
#include <queue>

#include "frame.h"
#include "utils.h"

using namespace std;

struct frameRequest_t {
  unsigned int minNumSamples;
  unsigned int numFadeSamples;
  bool NULLFrame;
  speechPlayer_frame_t frame;
  double voicePitchInc;
  int userIndex;
};

class FrameManagerImpl : public FrameManager {
 private:
  LockableObject frameLock;
  queue<frameRequest_t*> frameRequestQueue;
  frameRequest_t* oldFrameRequest;
  frameRequest_t* newFrameRequest;
  speechPlayer_frame_t curFrame;
  bool curFrameIsNULL;
  unsigned int sampleCounter;
  int lastUserIndex;

  void updateCurrentFrame() {
    sampleCounter++;
    if (newFrameRequest) {
      if (sampleCounter > (newFrameRequest->numFadeSamples)) {
        delete oldFrameRequest;
        oldFrameRequest = newFrameRequest;
        newFrameRequest = nullptr;
      } else {
        double curFadeRatio =
            (double)sampleCounter / (newFrameRequest->numFadeSamples);
        for (int i = 0; i < speechPlayer_frame_numParams; ++i) {
          ((speechPlayer_frameParam_t*)&curFrame)[i] =
              calculateValueAtFadePosition(
                  ((speechPlayer_frameParam_t*)&(oldFrameRequest->frame))[i],
                  ((speechPlayer_frameParam_t*)&(newFrameRequest->frame))[i],
                  curFadeRatio);
        }
      }
    } else if (sampleCounter > (oldFrameRequest->minNumSamples)) {
      if (!frameRequestQueue.empty()) {
        curFrameIsNULL = false;
        newFrameRequest = frameRequestQueue.front();
        frameRequestQueue.pop();
        if (newFrameRequest->NULLFrame) {
          memcpy(&(newFrameRequest->frame), &(oldFrameRequest->frame),
                 sizeof(speechPlayer_frame_t));
          newFrameRequest->frame.preFormantGain = 0;
          newFrameRequest->frame.voicePitch = curFrame.voicePitch;
          newFrameRequest->voicePitchInc = 0;
        } else if (oldFrameRequest->NULLFrame) {
          memcpy(&(oldFrameRequest->frame), &(newFrameRequest->frame),
                 sizeof(speechPlayer_frame_t));
          oldFrameRequest->frame.preFormantGain = 0;
        }
        if (newFrameRequest) {
          if (newFrameRequest->userIndex != -1)
            lastUserIndex = newFrameRequest->userIndex;
          sampleCounter = 0;
          newFrameRequest->frame.voicePitch +=
              (newFrameRequest->voicePitchInc * newFrameRequest->numFadeSamples);
        }
      } else {
        curFrameIsNULL = true;
      }
    } else {
      curFrame.voicePitch += oldFrameRequest->voicePitchInc;
      oldFrameRequest->frame.voicePitch = curFrame.voicePitch;
    }
  }

 public:
  FrameManagerImpl()
      : oldFrameRequest(nullptr),
        newFrameRequest(nullptr),
        curFrame(),
        curFrameIsNULL(true),
        sampleCounter(0),
        lastUserIndex(-1) {
    oldFrameRequest = new frameRequest_t();
    oldFrameRequest->NULLFrame = true;
  }

  void queueFrame(speechPlayer_frame_t* frame, unsigned int minNumSamples,
                  unsigned int numFadeSamples, int userIndex,
                  bool purgeQueue) override {
    frameLock.acquire();
    frameRequest_t* frameRequest = new frameRequest_t;
    frameRequest->minNumSamples = minNumSamples;
    frameRequest->numFadeSamples = numFadeSamples;
    if (frame) {
      frameRequest->NULLFrame = false;
      memcpy(&(frameRequest->frame), frame, sizeof(speechPlayer_frame_t));
      frameRequest->voicePitchInc =
          (frame->endVoicePitch - frame->voicePitch) / frameRequest->minNumSamples;
    } else {
      frameRequest->NULLFrame = true;
    }
    frameRequest->userIndex = userIndex;
    if (purgeQueue) {
      for (; !frameRequestQueue.empty(); frameRequestQueue.pop())
        delete frameRequestQueue.front();
      sampleCounter = oldFrameRequest->minNumSamples;
      if (newFrameRequest) {
        oldFrameRequest->NULLFrame = newFrameRequest->NULLFrame;
        memcpy(&(oldFrameRequest->frame), &curFrame,
               sizeof(speechPlayer_frame_t));
        delete newFrameRequest;
        newFrameRequest = nullptr;
      }
    }
    frameRequestQueue.push(frameRequest);
    frameLock.release();
  }

  int getLastIndex() override { return lastUserIndex; }

  const speechPlayer_frame_t* getCurrentFrame() override {
    frameLock.acquire();
    updateCurrentFrame();
    frameLock.release();
    return curFrameIsNULL ? nullptr : &curFrame;
  }

  ~FrameManagerImpl() override {
    if (oldFrameRequest) delete oldFrameRequest;
    if (newFrameRequest) delete newFrameRequest;
    while (!frameRequestQueue.empty()) {
      delete frameRequestQueue.front();
      frameRequestQueue.pop();
    }
  }
};

FrameManager* FrameManager::create() { return new FrameManagerImpl(); }
