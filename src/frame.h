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

#pragma once

// The frame struct is the public API type — include from the public header.
#include "dectalk/frame.h"
#include "lock.h"

const int speechPlayer_frame_numParams =
    sizeof(speechPlayer_frame_t) / sizeof(speechPlayer_frameParam_t);

class FrameManager {
 public:
  static FrameManager* create();
  virtual void queueFrame(speechPlayer_frame_t* frame,
                          unsigned int minNumSamples,
                          unsigned int numFadeSamples, int userIndex,
                          bool purgeQueue) = 0;
  virtual const speechPlayer_frame_t* getCurrentFrame() = 0;
  virtual int getLastIndex() = 0;
  virtual ~FrameManager() = 0;
};

inline FrameManager::~FrameManager() {}
