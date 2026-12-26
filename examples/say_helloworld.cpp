#include "dectalk/dectalk.h"
#include <thread>
#include <chrono>

int main() {
  dectalk::DECTalk synth;
  synth.speakIPA("hæloʊ wɜrld");
  std::this_thread::sleep_for(std::chrono::seconds(3));
}
