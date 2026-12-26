# libdectalk

A Klatt-based formant speech synthesizer library in C++23, ported from
[NV Speech Player](https://bitbucket.org/nvaccess/speechplayer). It takes IPA
text and either plays it through the system audio device or renders PCM samples
into your own buffer.

This project is not affiliated with, and contains no code from, the commercial
DECtalk synthesizer.

## Requirements

- A C++23 compiler
- [Meson](https://mesonbuild.com) 1.1 or newer, and Ninja
- Optional: Doxygen (`docs` target), clang-tidy (`lint` target)

Audio output uses [miniaudio](https://miniaud.io), which is included in `vendor/`.
The library has been built on macOS.

## Build

```sh
meson setup build
meson compile -C build
./build/say_helloworld
./build/say_hannah
```

Install with `meson install -C build`. A `pkg-config` file is generated.

## Usage

```cpp
#include <chrono>
#include <thread>

#include "dectalk/dectalk.h"

int main() {
  dectalk::DECTalk synth;
  synth.speakIPA("hæloʊ wɜrld");  // non-blocking
  std::this_thread::sleep_for(std::chrono::seconds(3));
}
```

`SynthesisOptions` sets speed, base pitch, inflection and clause type
(statement, comma, question, exclamation).

The API has three levels:

| Level | Call | Use it to |
|-------|------|-----------|
| High | `speakIPA` | play IPA text on the system audio device |
| Mid | `ipaToFrames` | get synthesis frames without audio output |
| Low | `queueFrame`, `synthesize` | build frames and drive your own audio |

A C wrapper is declared in [`include/dectalk/dectalk_c.h`](include/dectalk/dectalk_c.h).

## License

GPL-2.0-only. See [LICENSE](LICENSE) and [NOTICE](NOTICE).
