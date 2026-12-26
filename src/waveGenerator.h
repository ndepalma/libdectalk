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

#include "sample.h"

class WaveGenerator {
 public:
  virtual unsigned int generate(const unsigned int bufSize,
                                ::sample* buffer) = 0;
  virtual ~WaveGenerator() = 0;
};

inline WaveGenerator::~WaveGenerator() {}
