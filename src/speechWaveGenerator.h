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

#include "frame.h"
#include "waveGenerator.h"

class SpeechWaveGenerator : public WaveGenerator {
 public:
  static SpeechWaveGenerator* create(int sampleRate);
  virtual void setFrameManager(FrameManager* frameManager) = 0;
};
