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

#include "frame.h"
#include "speechPlayer.h"
#include "speechWaveGenerator.h"

typedef struct {
  int sampleRate;
  FrameManager* frameManager;
  SpeechWaveGenerator* waveGenerator;
} speechPlayer_handleInfo_t;

speechPlayer_handle_t speechPlayer_initialize(int sampleRate) {
  auto* info = new speechPlayer_handleInfo_t;
  info->sampleRate = sampleRate;
  info->frameManager = FrameManager::create();
  info->waveGenerator = SpeechWaveGenerator::create(sampleRate);
  info->waveGenerator->setFrameManager(info->frameManager);
  return (speechPlayer_handle_t)info;
}

void speechPlayer_queueFrame(speechPlayer_handle_t playerHandle,
                             speechPlayer_frame_t* framePtr,
                             unsigned int minFrameDuration,
                             unsigned int fadeDuration, int userIndex,
                             bool purgeQueue) {
  auto* info = (speechPlayer_handleInfo_t*)playerHandle;
  info->frameManager->queueFrame(framePtr, minFrameDuration,
                                 std::max(fadeDuration, 1u), userIndex, purgeQueue);
}

int speechPlayer_synthesize(speechPlayer_handle_t playerHandle,
                            unsigned int sampleCount, ::sample* sampleBuf) {
  return (int)((speechPlayer_handleInfo_t*)playerHandle)
      ->waveGenerator->generate(sampleCount, sampleBuf);
}

int speechPlayer_getLastIndex(speechPlayer_handle_t playerHandle) {
  return ((speechPlayer_handleInfo_t*)playerHandle)
      ->frameManager->getLastIndex();
}

void speechPlayer_terminate(speechPlayer_handle_t playerHandle) {
  auto* info = (speechPlayer_handleInfo_t*)playerHandle;
  delete info->waveGenerator;
  delete info->frameManager;
  delete info;
}
