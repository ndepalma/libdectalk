/*
This file is a part of the NV Speech Player project.
URL: https://bitbucket.org/nvaccess/speechplayer
Copyright 2014 NV Access Limited.
This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License version 2.0, as
published by the Free Software Foundation.
This license can be found at:
http://www.gnu.org/licenses/old-licenses/gpl-2.0.html

Cross-platform rewrite: replaced Windows CRITICAL_SECTION with std::mutex.
*/

#pragma once

#include <cassert>
#include <mutex>

class LockableObject {
 private:
  std::recursive_mutex _mutex;

 public:
  void acquire() { _mutex.lock(); }
  void release() { _mutex.unlock(); }
};
