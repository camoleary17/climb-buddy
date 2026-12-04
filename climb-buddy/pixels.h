#pragma once

// Draws one Piskel frame onto the off-screen canvas.
// Piskel stores each pixel as 0xAABBGGRR:
// the first byte is transparency (0 means skip), then blue, green, red.

#include <M5Unified.h>

inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// 32x32 pictures scaled up. 3 keeps the climber big and still leaves room for the place they live.
const int kSpriteScale = 3;
const int kSpritePx = 32 * kSpriteScale;

inline void drawFrame(M5Canvas &canvas, const uint32_t *frame, int x, int y, bool flip) {
  canvas.startWrite();
  for (int py = 0; py < 32; py++) {
    for (int px = 0; px < 32; px++) {
      int sx = flip ? (31 - px) : px;
      uint32_t pix = frame[py * 32 + sx];
      if (((pix >> 24) & 0xFF) < 128) {
        continue;
      }
      canvas.fillRect(
        x + px * kSpriteScale,
        y + py * kSpriteScale,
        kSpriteScale,
        kSpriteScale,
        rgb565(pix & 0xFF, (pix >> 8) & 0xFF, (pix >> 16) & 0xFF)
      );
    }
  }
  canvas.endWrite();
}
