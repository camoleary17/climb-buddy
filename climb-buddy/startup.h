#pragma once

// The player uses the existing 320x240 M5Canvas, with flash-resident 24 kHz
// mono PCM. No second framebuffer or per-frame heap allocations.
namespace startup {
struct Bounds {
  uint16_t left, top, right, bottom; // exclusive right and bottom
};
struct Clip {
  const uint16_t *colors;
  const uint8_t *runs;
  const Bounds *damage;
  const int16_t *sound;
  uint16_t frames;
};
#include "startup_data.h"

constexpr unsigned kFps = 30;
constexpr unsigned kSampleRate = 24000;
constexpr int kWelcome = sizeof(clips) / sizeof(clips[0]) - 1;
static_assert(kWelcome == kCharacterCount, "One startup per climber plus the welcome");

inline const Clip &selectClip(int saved) {
  return clips[saved >= 0 && saved < kWelcome ? saved : kWelcome];
}

// Stream the compressed runs from flash. Only the previous 1024 bytes of
// output are needed, even for the largest frame. See tools/startup/pack.cjs.
struct Reader {
  const uint8_t *src;
  uint8_t window[1024];
  unsigned pos = 0, remaining = 0, distance = 0;

  uint8_t read() {
    if (!remaining) {
      unsigned token = *src++;
      if (token < 128) {
        remaining = token + 1;
        distance = 0;
      } else {
        remaining = ((token >> 2) & 31) + 3;
        distance = ((token & 3) << 8) + *src++ + 1;
      }
    }
    uint8_t value = distance ? window[(pos - distance) & 1023] : *src++;
    window[pos++ & 1023] = value;
    --remaining;
    return value;
  }
};

// The packer emits unsigned base-128 skip/run pairs. The first frame
// overwrites every pixel. Subsequent frames leave unchanged spans alone.
inline unsigned number(Reader &src) {
  unsigned result = 0;
  for (unsigned shift = 0; ; shift += 7) {
    uint8_t part = src.read();
    result |= unsigned(part & 127) << shift;
    if (!(part & 128)) return result;
  }
}

inline void decode(Reader &src, const uint16_t *colors, uint16_t *dst) {
  for (;;) {
    dst += number(src);
    unsigned count = number(src);
    if (!count) return;
    uint16_t color = colors[src.read()];
    while (count--) *dst++ = color;
  }
}

inline void play(M5Canvas &canvas, int saved, bool sound) {
  const Clip &clip = selectClip(saved);
  Reader src{clip.runs, {}};
  auto *pixels = static_cast<uint16_t *>(canvas.getBuffer());
  const uint8_t before = M5.Speaker.getVolume();
  const bool audible = sound && M5.Speaker.begin();
  if (audible) {
    M5.Speaker.setVolume(kCallVolume);
    M5.Speaker.playRaw(clip.sound, clip.frames * (kSampleRate / kFps),
                       kSampleRate, false, 1, 0, true);
  }
  const uint32_t start = millis();
  unsigned frame = 0;
  while (frame < clip.frames) {
    // Stay on the audio timeline even if a large SPI transfer took more
    // than one frame. Decode every change but present only the latest.
    const unsigned due = (millis() - start) * kFps / 1000;
    Bounds dirty = {320, 240, 0, 0};
    do {
      decode(src, clip.colors, pixels);
      const Bounds &b = clip.damage[frame++];
      if (b.right) {
        if (b.left < dirty.left) dirty.left = b.left;
        if (b.top < dirty.top) dirty.top = b.top;
        if (b.right > dirty.right) dirty.right = b.right;
        if (b.bottom > dirty.bottom) dirty.bottom = b.bottom;
      }
    } while (frame <= due && frame < clip.frames);
    if (dirty.right) {
      M5.Display.setClipRect(dirty.left, dirty.top, dirty.right - dirty.left, dirty.bottom - dirty.top);
      canvas.pushSprite(0, 0);
      M5.Display.clearClipRect();
    }
    M5.update();
    const uint32_t deadline = (frame * 1000 + kFps - 1) / kFps;
    const uint32_t elapsed = millis() - start;
    if (elapsed < deadline) delay(deadline - elapsed);
  }
  if (audible) {
    M5.Speaker.end();
    M5.Speaker.setVolume(before);
  }
}
}  // namespace startup
