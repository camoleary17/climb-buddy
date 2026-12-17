#pragma once

#include <algorithm>
#include <math.h>
#include <M5Unified.h>
#include "calendar.h"
#include "characters.h"
#include "energy.h"
#include "motion.h"
#include "rewards.h"
#include "trace.h"
#include "generated/ui_art.h"
#include "generated/select_art.h"
#include "generated/press_start_2p.h"

const int kScreenW = 320;
const int kScreenH = 240;
const int kButtonY = 200;

const int kOverlayNone = 0;
const int kOverlayLog = 1;
const int kOverlaySummary = 2;
const int kOverlayClock = 3;
const int kOverlayStats = 4;
const int kOverlayGame = 5;
const int kOverlayGrade = 6;
const int kOverlayHistory = 7;
const int kOverlayDetail = 8;
const int kOverlayHang = 9;

const int kPanelX = 16;
const int kPanelY = 20;
const int kPanelW = 288;
const int kPanelH = 180;
const int kTileGap = 4;
// A sheet's title line: the title on the left, and one chip on the right.
const int kSheetChipH = 28;
const int kTileTop = kPanelY + kPanelSlice + kSheetChipH + kTileGap;
const int kWorkTileW = 128;
const int kWorkTileH = 40;
const int kToolTileH = 36;
// The text layout check wants 3px between a label and a button's border.
const int kLabelMargin = kBtnSlice + 3;
// Set-clock screen. Six fields in two columns, each with a 40px - and +.
// Left column is the date (month, day, year). Right column is the time
// (hour, minute, AM/PM). SAVE sits under them.
const int kClockRows = 3;
const int kClockBtn = 40;
const int kClockGap = 8;
const int kClockColW = 130;

struct Rect {
  int x;
  int y;
  int w;
  int h;
};

const Rect kNoRect = {0, 0, 0, 0};
const Rect kWholeScreen = {0, 0, kScreenW, kScreenH};
// 32px tall, so it covers the top of the scene. The scene still starts at kSceneTop.
const int kStatusH = 32;
const int kStatusLine = 16;
const Rect kStatusRect = {0, 0, kScreenW, kStatusH};
const Rect kSceneRect = {0, kSceneTop, kScreenW, kButtonY - kSceneTop};
const Rect kButtonRect = {0, kButtonY, kScreenW, kScreenH - kButtonY};
const Rect kPanelRect = {kPanelX, kPanelY, kPanelW, kPanelH};

bool rectEmpty(const Rect &r) {
  return r.w <= 0 || r.h <= 0;
}

Rect clipRect(const Rect &r, const Rect &to) {
  int x0 = r.x > to.x ? r.x : to.x;
  int y0 = r.y > to.y ? r.y : to.y;
  int x1 = r.x + r.w < to.x + to.w ? r.x + r.w : to.x + to.w;
  int y1 = r.y + r.h < to.y + to.h ? r.y + r.h : to.y + to.h;
  if (x1 <= x0 || y1 <= y0) {
    return kNoRect;
  }
  return {x0, y0, x1 - x0, y1 - y0};
}

Rect unionRect(const Rect &a, const Rect &b) {
  if (rectEmpty(a)) {
    return b;
  }
  if (rectEmpty(b)) {
    return a;
  }
  int x0 = a.x < b.x ? a.x : b.x;
  int y0 = a.y < b.y ? a.y : b.y;
  int x1 = a.x + a.w > b.x + b.w ? a.x + a.w : b.x + b.w;
  int y1 = a.y + a.h > b.y + b.h ? a.y + a.h : b.y + b.h;
  return {x0, y0, x1 - x0, y1 - y0};
}

bool meetsClip(M5Canvas &canvas, const Rect &r) {
  int32_t x, y, w, h;
  canvas.getClipRect(&x, &y, &w, &h);
  return !rectEmpty(clipRect(r, {x, y, w, h}));
}

const char *kMonthNames[] = {
  "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
  "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
};

const uint16_t kInk = rgb565(24, 28, 38);
const uint16_t kPaper = rgb565(236, 236, 226);
const uint16_t kName = rgb565(255, 214, 120);
const uint16_t kTrack = rgb565(60, 64, 78);
const uint16_t kButton = rgb565(44, 50, 66);
const uint16_t kAttempt = rgb565(90, 150, 230);
const uint16_t kSend = rgb565(90, 200, 120);

// The generated art arrays are byte-swapped RGB565, the canvas's own
// rgb565_2Byte order. With setSwapBytes left false, pushImage reads a
// uint16_t pointer as swap565_t and copies each word unconverted, and it
// compares kClear with the raw words. fillRect, lines, and text take plain
// rgb565() colors and convert them once per call. A mirrored picture is at
// most kSpriteW wide.
void blitPicture(M5Canvas &canvas, const uint16_t *pixels, int x, int y, int w, int h, bool flip) {
  if (!flip) {
    canvas.pushImage(x, y, w, h, pixels, kClear);
    return;
  }
  uint16_t mirrored[kSpriteW];
  for (int row = 0; row < h; row++) {
    const uint16_t *src = pixels + row * w;
    for (int col = 0; col < w; col++) {
      mirrored[col] = src[w - 1 - col];
    }
    canvas.pushImage(x, y + row, w, 1, mirrored, kClear);
  }
}

void blitSprite(M5Canvas &canvas, const uint16_t *pixels, int x, int y, bool flip) {
  blitPicture(canvas, pixels, x, y, kSpriteW, kSpriteH, flip);
}

struct Actor {
  const ArtFrame *frame;
  int x;
  int y;
  bool flip;
};

Actor placeActor(const ArtFrame &frame, int centerX, int anchorY, bool flip, bool hang) {
  int top = hang ? anchorY - frame.opaqueTop : anchorY - kSpriteH;
  return {&frame, centerX - (kSpriteW / 2), kSceneTop + top, flip};
}

Actor stepActor(const Step &step, uint32_t now) {
  return placeActor(clipFrame(*step.clip, now), step.x, step.y, step.flip, step.hang);
}

Actor scriptActor(const Step &step, const Step &next, int part, uint32_t now) {
  Actor from = stepActor(step, now);
  Actor to = stepActor(next, now);
  return {from.frame, mix(from.x, to.x, part, kTickMs), mix(from.y, to.y, part, kTickMs), from.flip};
}

Rect actorRect(const Actor &actor) {
  if (!actor.frame) {
    return kNoRect;
  }
  const ArtFrame &f = *actor.frame;
  int left = actor.flip ? kSpriteW - 1 - f.opaqueRight : f.opaqueLeft;
  return {actor.x + left, actor.y + f.opaqueTop, f.opaqueRight - f.opaqueLeft + 1, f.opaqueBottom - f.opaqueTop + 1};
}

// Which way the actor's head faces on screen.
Facing shownFacing(const Actor &actor) {
  Facing drawn = actor.frame ? actor.frame->facing : Facing::Front;
  return actor.flip ? (Facing)(-(int)drawn) : drawn;
}

// A worn picture, in the art arrays' format and at most kSpriteW wide. It is
// drawn to fit the frame's art as stored, and mirrors with the actor.
struct Accessory {
  const uint16_t *pixels;
  uint8_t w;
  uint8_t h;
};

// The accessory's own pixel that sits on the head anchor.
struct AccessoryAnchor {
  uint8_t x;
  uint8_t y;
};

Rect accessoryRect(const Accessory &sprite, const Actor &actor, AccessoryAnchor anchor) {
  if (!actor.frame) {
    return kNoRect;
  }
  const ArtFrame &f = *actor.frame;
  int headX = actor.flip ? kSpriteW - 1 - f.headX : f.headX;
  int pinX = actor.flip ? sprite.w - 1 - anchor.x : anchor.x;
  return {actor.x + headX - pinX, actor.y + f.headY - anchor.y, sprite.w, sprite.h};
}

void drawAccessory(M5Canvas &canvas, const Accessory &sprite, const Actor &actor, AccessoryAnchor anchor) {
  Rect r = accessoryRect(sprite, actor, anchor);
  if (rectEmpty(r)) {
    return;
  }
  blitPicture(canvas, sprite.pixels, r.x, r.y, sprite.w, sprite.h, actor.flip);
}

const int kPetMinPx = 48;

Rect petRect(const Actor &actor) {
  Rect r = actorRect(actor);
  if (rectEmpty(r)) {
    return r;
  }
  int w = r.w < kPetMinPx ? kPetMinPx : r.w;
  int h = r.h < kPetMinPx ? kPetMinPx : r.h;
  return {r.x + r.w / 2 - w / 2, r.y + r.h / 2 - h / 2, w, h};
}

const int kMaxShadowLift = 24;

struct Shadow {
  bool on;
  int x;
  int ground;
  int lift;
  int fadeIn;
};

int shadowRise(const Shadow &shadow) {
  return shadow.lift + shadow.fadeIn;
}

bool sameShadow(const Shadow &a, const Shadow &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.x == b.x && a.ground == b.ground && shadowRise(a) == shadowRise(b);
}

int shadowHalf(int halfW, int lift) {
  return halfW * (2 * kMaxShadowLift - lift) / (2 * kMaxShadowLift);
}

Rect shadowRect(const Shadow &shadow, int halfW) {
  if (!shadow.on) {
    return kNoRect;
  }
  int half = shadowHalf(halfW, shadowRise(shadow));
  return {shadow.x - half, shadow.ground - 1, 2 * half, 6};
}

void drawShadow(M5Canvas &canvas, const Shadow &shadow, int halfW) {
  int32_t cx, cy, cw, ch;
  canvas.getClipRect(&cx, &cy, &cw, &ch);
  if (rectEmpty(clipRect(shadowRect(shadow, halfW), {cx, cy, cw, ch}))) {
    return;
  }
  const uint8_t rim[] = {9, 14, 16, 16, 14, 9};
  const uint8_t core[] = {0, 8, 11, 11, 8, 0};
  uint16_t shade = rgb565(28, 18, 8);
  int rise = shadowRise(shadow);
  int half = shadowHalf(halfW, rise);
  int fade = kMaxShadowLift - rise;
  int light = 120 * fade / kMaxShadowLift;
  int dark = light + (72 * fade / kMaxShadowLift) * (255 - light) / 255;
  for (int row = 0; row < 6; row++) {
    int outer = half * rim[row] / 16;
    int inner = half * core[row] / 16;
    int y = shadow.ground - 1 + row;
    canvas.fillRectAlpha(shadow.x - outer, y, outer - inner, 1, light, shade);
    canvas.fillRectAlpha(shadow.x + inner, y, outer - inner, 1, light, shade);
    if (inner > 0) {
      canvas.fillRectAlpha(shadow.x - inner, y, 2 * inner, 1, dark, shade);
    }
  }
}

Shadow shadowAt(int x, int ground, int lift, int fadeMs) {
  Shadow shadow = {true, x, ground, lift > 0 ? lift : 0, kMaxShadowLift * fadeMs / kTickMs};
  if (shadowRise(shadow) >= kMaxShadowLift) {
    return {};
  }
  return shadow;
}

int groundRow(const Step &step, uint32_t now) {
  return kSceneTop + step.ground - kSpriteH + clipFrame(*step.clip, now).opaqueBottom;
}

Shadow scriptShadow(const Step &step, const Step &next, const Actor &actor, int part, uint32_t now) {
  bool from = step.ground != kNoGround;
  bool to = next.ground != kNoGround;
  int x = actor.x + kSpriteW / 2;
  int feet = actor.y + actor.frame->opaqueBottom;
  if (sameGround(step, next)) {
    int ground = mix(groundRow(step, now), groundRow(next, now), part, kTickMs);
    return shadowAt(x, ground, ground - feet, 0);
  }
  if (from && to) {
    if (part < kTickMs / 2) {
      return shadowAt(x, groundRow(step, now), 0, 2 * part);
    }
    return shadowAt(x, groundRow(next, now), 0, 2 * (kTickMs - part));
  }
  if (from) {
    int ground = groundRow(step, now);
    return shadowAt(x, ground, ground - feet, part);
  }
  if (to) {
    int ground = groundRow(next, now);
    return shadowAt(x, ground, ground - feet, kTickMs - part);
  }
  return {};
}

const int kDustMs = 300;
const int kDustMotes = 6;

struct Dust {
  bool on;
  int x;
  int ground;
  int ageMs;
};

bool sameDust(const Dust &a, const Dust &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.x == b.x && a.ground == b.ground && a.ageMs == b.ageMs;
}

Rect dustMote(const Dust &dust, int i, int halfW) {
  if (!dust.on) {
    return kNoRect;
  }
  const int reach[] = {6, 10, 14};
  const int height[] = {4, 2, 5};
  int rank = i / 2;
  int side = (i % 2) ? 1 : -1;
  int t = dust.ageMs;
  int size = t < 2 * kDustMs / 3 ? 2 : 1;
  int out = halfW / 2 + rank * 2 + reach[rank] * t * (2 * kDustMs - t) / (kDustMs * kDustMs);
  int x = dust.x + side * out - (side < 0 ? size : 0);
  int y = dust.ground - size - height[rank] * 4 * t * (kDustMs - t) / (kDustMs * kDustMs);
  return {x, y, size, size};
}

void drawDust(M5Canvas &canvas, const Dust &dust, int halfW) {
  uint16_t light = rgb565(240, 230, 210);
  int alpha = 230 * (kDustMs - dust.ageMs) / kDustMs;
  for (int i = 0; i < kDustMotes; i++) {
    Rect r = dustMote(dust, i, halfW);
    canvas.fillRectAlpha(r.x, r.y, r.w, r.h, alpha, light);
  }
}

void dustRects(const Dust &was, const Dust &now, int halfW, Rect rects[]) {
  for (int i = 0; i < kDustMotes; i++) {
    rects[i] = unionRect(dustMote(was, i, halfW), dustMote(now, i, halfW));
  }
}

void drawHeart(M5Canvas &canvas, int x, int y) {
  const char *rows[] = {".##.##.", "#######", ".#####.", "..###..", "...#..."};
  uint16_t red = rgb565(240, 80, 110);
  for (int row = 0; row < 5; row++) {
    for (int col = 0; rows[row][col] != 0; col++) {
      if (rows[row][col] == '#') {
        canvas.drawPixel(x + col, y + row, red);
      }
    }
  }
}

struct Heart {
  bool on;
  int x;
  int y;
};

bool sameHeart(const Heart &a, const Heart &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.x == b.x && a.y == b.y;
}

Rect heartRect(const Heart &heart) {
  if (!heart.on) {
    return kNoRect;
  }
  return {heart.x, heart.y, 7, 5};
}

const int kConfettiDots = 22;

struct Confetti {
  bool on;
  int x;
  int feet;
  int sinceCheerMs;
};

bool sameConfetti(const Confetti &a, const Confetti &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.x == b.x && a.feet == b.feet && a.sinceCheerMs == b.sinceCheerMs;
}

void confettiDots(int centerX, int feetY, int t, int xs[], int ys[]) {
  uint32_t rng = 3;
  for (int i = 0; i < kConfettiDots; i++) {
    rng = rng * 1664525u + 1013904223u;
    int ang = (int)(rng % 140) - 70;
    rng = rng * 1664525u + 1013904223u;
    int speed = 3 + (int)(rng % 3);
    xs[i] = centerX + (ang * speed * t) / (80 * kTickMs);
    ys[i] = kSceneTop + (feetY - 30) + ((ang > 0 ? ang : -ang) * speed * t) / (220 * kTickMs) + (t * t) / (5 * kTickMs * kTickMs);
  }
}

void drawConfetti(M5Canvas &canvas, int centerX, int feetY, int t) {
  uint16_t colors[] = {
    rgb565(255, 214, 90), rgb565(255, 120, 140), rgb565(120, 210, 255),
    rgb565(150, 235, 130), rgb565(255, 255, 255)
  };
  int xs[kConfettiDots];
  int ys[kConfettiDots];
  confettiDots(centerX, feetY, t, xs, ys);
  for (int i = 0; i < kConfettiDots; i++) {
    canvas.fillRect(xs[i], ys[i], 2, 2, colors[i % 5]);
  }
}

void confettiRects(const Confetti &was, const Confetti &now, Rect rects[]) {
  int wasX[kConfettiDots];
  int wasY[kConfettiDots];
  int nowX[kConfettiDots];
  int nowY[kConfettiDots];
  confettiDots(was.x, was.feet, was.sinceCheerMs, wasX, wasY);
  confettiDots(now.x, now.feet, now.sinceCheerMs, nowX, nowY);
  for (int i = 0; i < kConfettiDots; i++) {
    Rect before = was.on ? Rect{wasX[i], wasY[i], 2, 2} : kNoRect;
    Rect after = now.on ? Rect{nowX[i], nowY[i], 2, 2} : kNoRect;
    rects[i] = unionRect(before, after);
  }
}

const int kRainDrops = 36;
const int kRainWrapRows = 190;
const uint32_t kRainLoopMs = kRainWrapRows * kTickMs;

struct Rain {
  bool on;
  int intoLoopMs;
};

bool sameRain(const Rain &a, const Rain &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.intoLoopMs == b.intoLoopMs;
}

void rainDrop(int i, int t, int &x, int &y) {
  x = (i * 37 + 11) % 340 - 10;
  y = kSceneTop + (i * 53 + t * (9 + (i % 4)) / kTickMs) % kRainWrapRows - 6;
}

Rect dropRect(const Rain &rain, int i) {
  if (!rain.on) {
    return kNoRect;
  }
  int x, y;
  rainDrop(i, rain.intoLoopMs, x, y);
  return {x - 2, y, 4, 7};
}

void drawRain(M5Canvas &canvas, int t) {
  uint16_t drop = rgb565(214, 226, 242);
  uint16_t shade = rgb565(70, 80, 96);
  int32_t cx, cy, cw, ch;
  canvas.getClipRect(&cx, &cy, &cw, &ch);
  Rect clip = {cx, cy, cw, ch};
  for (int i = 0; i < kRainDrops; i++) {
    int sx, sy;
    rainDrop(i, t, sx, sy);
    if (rectEmpty(clipRect({sx - 2, sy, 4, 7}, clip))) {
      continue;
    }
    canvas.drawLine(sx, sy, sx - 2, sy + 6, shade);
    canvas.drawLine(sx + 1, sy, sx - 1, sy + 6, drop);
  }
}

Rect markRect(const Mark &mark) {
  if (!mark.mask) {
    return kNoRect;
  }
  return {mark.x, mark.y, mark.mask->w, mark.mask->h};
}

bool sameMark(const Mark &a, const Mark &b) {
  return a.mask == b.mask && a.x == b.x && a.y == b.y && a.ink == b.ink && a.soft == b.soft;
}

struct AmbienceLoop {
  bool on;
  int intoLoopMs;
};

bool sameAmbience(const AmbienceLoop &a, const AmbienceLoop &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.intoLoopMs == b.intoLoopMs;
}

Mark ambienceMark(const Ambience &place, const AmbienceLoop &loop, int i) {
  if (!loop.on) {
    return {};
  }
  return place.mark(i, loop.intoLoopMs);
}

const int kSkyBlueMargin = 4;

bool overSky(const uint16_t *backdrop, int x, int y) {
  if (x < 0 || x >= kBgW) {
    return false;
  }
  uint16_t c = backdrop[(y - kSceneTop) * kBgW + x];
  c = (uint16_t)((c >> 8) | (c << 8));
  return (c & 31) > (c >> 11) + kSkyBlueMargin;
}

const uint16_t *markSky(const Ambience &place, const uint16_t *backdrop) {
  return place.behindRock ? backdrop : nullptr;
}

bool markShows(const Mark &mark, int col, int row, const uint16_t *sky) {
  char c = mark.mask->rows[row][col];
  return c != '.' && (!sky || overSky(sky, mark.x + col, mark.y + row));
}

Rect shownMarkRect(const Mark &mark, const uint16_t *sky) {
  if (!mark.mask) {
    return kNoRect;
  }
  for (int row = 0; row < mark.mask->h; row++) {
    for (int col = 0; col < mark.mask->w; col++) {
      if (markShows(mark, col, row, sky)) {
        return markRect(mark);
      }
    }
  }
  return kNoRect;
}

void drawMark(M5Canvas &canvas, const Mark &mark, const uint16_t *sky) {
  for (int row = 0; row < mark.mask->h; row++) {
    for (int col = 0; col < mark.mask->w; col++) {
      if (!markShows(mark, col, row, sky)) {
        continue;
      }
      char c = mark.mask->rows[row][col];
      canvas.drawPixel(mark.x + col, mark.y + row, c == '#' ? mark.ink : mark.soft);
    }
  }
}

void drawAmbience(M5Canvas &canvas, int who, const uint16_t *backdrop, int t) {
  const Ambience &place = kCharacters[who].ambience;
  for (int i = 0; i < place.marks; i++) {
    Mark mark = place.mark(i, t);
    if (meetsClip(canvas, markRect(mark))) {
      drawMark(canvas, mark, markSky(place, backdrop));
    }
  }
}

// Press Start 2P caps are 7px tall. They sit in the top of an 8px cell
// (yOffset -8, height 7). `top` is the top of that ink.
const int kCapPx = 7;
const int kGlyphPx = 8;
const int kShadowPx = 1;

// LovyanGFX's default datum is top_left, not the Adafruit baseline.
// LGFXBase::write subtracts FontMetrics::y_offset, and GFXfont::drawChar
// adds it back, so the two cancel. The bitmap is then drawn at
// cursor_y + (ascent + glyph.yOffset) * size. Ascent is 8 and a cap's
// yOffset is -8, so the 7px ink starts on the cursor. Passing the
// baseline (top + 8) dropped every label by 8px. On the Core2 that put
// ATTEMPT / LOG / SEND on the bottom edge of the button.
void drawPx(M5Canvas &canvas, int x, int top, const char *text, int scale, uint16_t color) {
  canvas.setFont(&PressStart2P);
  canvas.setTextSize(scale);
  canvas.setTextDatum(lgfx::textdatum_t::top_left);
  canvas.setTextColor(rgb565(12, 8, 6));
  canvas.setCursor(x + kShadowPx, top + kShadowPx);
  canvas.print(text);
  canvas.setTextColor(color);
  canvas.setCursor(x, top);
  canvas.print(text);
}

int pxWidth(M5Canvas &canvas, const char *text, int scale) {
  canvas.setFont(&PressStart2P);
  canvas.setTextSize(scale);
  return canvas.textWidth(text);
}

int inkTopIn(int boxY, int boxH, int scale) {
  return boxY + (boxH - kCapPx * scale) / 2;
}

// Center the visible cap in the box. The box is the inner area, inside the rock border.
void drawCenteredText(M5Canvas &canvas, int x, int y, int w, int h, const char *text, int scale, uint16_t color) {
  int width = pxWidth(canvas, text, scale);
  drawPx(canvas, x + (w - width) / 2, inkTopIn(y, h, scale), text, scale, color);
}

void drawLeftText(M5Canvas &canvas, int x, int y, int h, const char *text, int scale, uint16_t color) {
  drawPx(canvas, x, inkTopIn(y, h, scale), text, scale, color);
}

void drawRightText(M5Canvas &canvas, int right, int y, int h, const char *text, int scale, uint16_t color) {
  int width = pxWidth(canvas, text, scale);
  drawPx(canvas, right - width, inkTopIn(y, h, scale), text, scale, color);
}

const char *monthName(int month) {
  if (month < 1 || month > 12) {
    return "???";
  }
  return kMonthNames[month - 1];
}

// "DEC 4 3:05 PM". Year is left off so this fits the status bar.
const char kLongestWhen[] = "SEP 30 12:59 PM";
const int kStatusScale = 2;
const int kWhenMaxW = (int)(sizeof(kLongestWhen) - 1) * kGlyphPx * kStatusScale;

void formatWhen(char *buf, size_t n, int month, int day, int hour, int minute) {
  snprintf(buf, n, "%s %d %d:%02d %s", monthName(month), day, hourTo12(hour), minute, hourIsPm(hour) ? "PM" : "AM");
}

void formatWhenFull(char *buf, size_t n, int year, int month, int day, int hour, int minute) {
  snprintf(buf, n, "%s %d %d  %d:%02d %s", monthName(month), day, year, hourTo12(hour), minute, hourIsPm(hour) ? "PM" : "AM");
}

// The date, or how long the open session has run once its start minute is stored.
void formatStatusLine(char *buf, size_t n, int month, int day, int hour, int minute);

// On the HAPPY line: 4px after the word, and the number starts 4px after it.
const Rect kHappyTrack = {88, 4, 46, 8};
const int kBatteryMarkW = 6;
const int kBatteryMarkH = 8;

// A 6 by 8 block on the top line, in the gap between the widest happiness
// number ("100", three glyphs) and the longest climber name. "100%" is four
// glyphs at this scale's smaller size, 32px, and does not fit in that gap.
Rect batteryMarkRect() {
  int numberRight = kHappyTrack.x + kHappyTrack.w + 4 + 3 * kGlyphPx * kStatusScale;
  int nameLeft = kScreenW;
  for (int i = 0; i < kCharacterCount; i++) {
    int left = kScreenW - 4 - (int)strlen(kCharacters[i].name) * kGlyphPx * kStatusScale;
    if (left < nameLeft) {
      nameLeft = left;
    }
  }
  int x = numberRight + (nameLeft - numberRight - kBatteryMarkW) / 2;
  int y = (kStatusLine - kBatteryMarkH) / 2;
  return {x, y, kBatteryMarkW, kBatteryMarkH};
}

void drawStatus(M5Canvas &canvas, const Character &who, int happiness, int month, int day, int hour, int minute) {
  canvas.fillRect(0, 0, kScreenW, kStatusH, kInk);
  int line1 = inkTopIn(0, kStatusLine, kStatusScale);
  drawPx(canvas, 4, line1, "HAPPY", kStatusScale, kPaper);

  const Rect &track = kHappyTrack;
  canvas.fillRect(track.x, track.y, track.w, track.h, kTrack);
  const uint16_t fills[] = {rgb565(232, 72, 96), rgb565(240, 180, 60), rgb565(90, 200, 120)};
  uint16_t fill = fills[moodFromHappiness(happiness)];
  int width = ((track.w - 2) * happiness) / 100;
  if (width > 0) {
    canvas.fillRect(track.x + 1, track.y + 1, width, track.h - 2, fill);
  }
  char number[8];
  snprintf(number, sizeof(number), "%d", happiness);
  drawPx(canvas, track.x + track.w + 4, line1, number, kStatusScale, kPaper);

  // Same bands as the meter: red at 30 or below, amber through 60, green above.
  // The Core2's getter is already the AXP192 percentage. This only reads it.
  Rect battery = batteryMarkRect();
  int level = M5.Power.getBatteryLevel();
  canvas.fillRect(battery.x, battery.y, battery.w, battery.h, fills[moodFromHappiness(level)]);

  int nameX = kScreenW - 4 - pxWidth(canvas, who.name, kStatusScale);
  drawPx(canvas, nameX, line1, who.name, kStatusScale, kName);

  char when[24];
  formatStatusLine(when, sizeof(when), month, day, hour, minute);
  drawPx(canvas, 4, inkTopIn(kStatusLine, kStatusLine, kStatusScale), when, kStatusScale, kPaper);
}

// The clock is the whole of line 2, at scale 2. A rect sized for 8px leaves it stale.
Rect statusWhenRect(const Character &) {
  return {4, kStatusLine, kWhenMaxW + kShadowPx, kStatusLine};
}

struct RockStrips {
  const uint16_t *top;
  const uint16_t *bottom;
  const uint16_t *left;
  const uint16_t *right;
  const uint16_t *corners;
  int thick;
  int hlen;
  int vlen;
};

RockStrips stripsFor(int theme, bool panel) {
  if (!panel) {
    if (theme == 1) return { kip_btn_top, kip_btn_bottom, kip_btn_left, kip_btn_right, kip_btn_corners, kBtnSlice, kBtnHLen, kBtnVLen };
    if (theme == 2) return { craggy_btn_top, craggy_btn_bottom, craggy_btn_left, craggy_btn_right, craggy_btn_corners, kBtnSlice, kBtnHLen, kBtnVLen };
    if (theme == 3) return { momo_btn_top, momo_btn_bottom, momo_btn_left, momo_btn_right, momo_btn_corners, kBtnSlice, kBtnHLen, kBtnVLen };
    return { dusty_btn_top, dusty_btn_bottom, dusty_btn_left, dusty_btn_right, dusty_btn_corners, kBtnSlice, kBtnHLen, kBtnVLen };
  }
  if (theme == 1) return { kip_panel_top, kip_panel_bottom, kip_panel_left, kip_panel_right, kip_panel_corners, kPanelSlice, kPanelHLen, kPanelVLen };
  if (theme == 2) return { craggy_panel_top, craggy_panel_bottom, craggy_panel_left, craggy_panel_right, craggy_panel_corners, kPanelSlice, kPanelHLen, kPanelVLen };
  if (theme == 3) return { momo_panel_top, momo_panel_bottom, momo_panel_left, momo_panel_right, momo_panel_corners, kPanelSlice, kPanelHLen, kPanelVLen };
  return { dusty_panel_top, dusty_panel_bottom, dusty_panel_left, dusty_panel_right, dusty_panel_corners, kPanelSlice, kPanelHLen, kPanelVLen };
}

uint16_t themeFill(int theme) {
  if (theme == 1) return kip_fill;
  if (theme == 2) return craggy_fill;
  if (theme == 3) return momo_fill;
  return dusty_fill;
}

uint16_t scale565(uint16_t color, int numer, int denom) {
  int r = ((color >> 11) & 31) * numer / denom;
  int g = ((color >> 5) & 63) * numer / denom;
  int b = (color & 31) * numer / denom;
  if (r > 31) r = 31;
  if (g > 63) g = 63;
  if (b > 31) b = 31;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

void blitSheet(M5Canvas &canvas, const uint16_t *sheet, int sheetW,
               int sx, int sy, int sw, int sh, int dx, int dy) {
  if (sw == sheetW) {
    canvas.pushImage(dx, dy, sw, sh, sheet + sy * sheetW);
    return;
  }
  for (int row = 0; row < sh; row++) {
    canvas.pushImage(dx, dy + row, sw, 1, sheet + (sy + row) * sheetW + sx);
  }
}

// An edge starts along its strip where the box sits on screen, moved back so
// the edge fits, or at the strip's start when the edge is longer.
int stripStart(int at, int edge, int length) {
  return std::max(0, std::min(at, length - edge));
}

// Each edge is one continuous piece of the wall when its strip is long enough,
// as it is for the buttons and the panel. A longer edge repeats its strip, so
// no box reads past the strip art.
void drawStripFrame(M5Canvas &canvas, RockStrips frame, int x, int y, int w, int h) {
  int t = frame.thick;
  int hw = w - 2 * t;
  int vh = h - 2 * t;
  if (hw < 1 || vh < 1) {
    return;
  }
  canvas.startWrite();
  for (int which = 0; which < 4; which++) {
    int dx = (which == 1 || which == 3) ? x + w - t : x;
    int dy = (which >= 2) ? y + h - t : y;
    blitSheet(canvas, frame.corners + which * t * t, t, 0, 0, t, t, dx, dy);
  }
  for (int done = 0, from = stripStart(x, hw, frame.hlen); done < hw; from = 0) {
    int run = std::min(hw - done, frame.hlen - from);
    blitSheet(canvas, frame.top, frame.hlen, from, 0, run, t, x + t + done, y);
    blitSheet(canvas, frame.bottom, frame.hlen, from, 0, run, t, x + t + done, y + h - t);
    done += run;
  }
  for (int done = 0, from = stripStart(y, vh, frame.vlen); done < vh; from = 0) {
    int run = std::min(vh - done, frame.vlen - from);
    blitSheet(canvas, frame.left, t, 0, from, t, run, x, y + t + done);
    blitSheet(canvas, frame.right, t, 0, from, t, run, x + w - t, y + t + done);
    done += run;
  }
  canvas.endWrite();
}

void drawFrame(M5Canvas &canvas, int theme, bool panel, int x, int y, int w, int h) {
  drawStripFrame(canvas, stripsFor(theme, panel), x, y, w, h);
}

RockStrips limeFrame() {
  return { limestone_top, limestone_bottom, limestone_left, limestone_right, limestone_corners, kLimeSlice, kLimeHLen, kLimeVLen };
}

void drawLimeBox(M5Canvas &canvas, int x, int y, int w, int h, uint16_t fill) {
  canvas.fillRect(x, y, w, h, fill);
  drawStripFrame(canvas, limeFrame(), x, y, w, h);
}

void drawFill(M5Canvas &canvas, int theme, int x, int y, int w, int h, int frame, bool pressed) {
  uint16_t fill = themeFill(theme);
  if (pressed) {
    fill = scale565(fill, 3, 4);
  }
  canvas.fillRect(x, y, w, h, fill);
  uint16_t shadow = scale565(fill, 2, 3);
  canvas.drawFastHLine(x + frame, y + frame, w - frame * 2, shadow);
  canvas.drawFastVLine(x + frame, y + frame, h - frame * 2, shadow);
}

void drawRockButton(M5Canvas &canvas, int theme, int x, int y, int w, int h, const char *label, bool pressed, uint16_t ink = 0) {
  drawFill(canvas, theme, x, y, w, h, kBtnSlice, pressed);
  drawFrame(canvas, theme, false, x, y, w, h);
  int nudge = pressed ? 1 : 0;
  uint16_t color = ink != 0 ? ink : (pressed ? kName : kPaper);
  drawCenteredText(canvas, x + kBtnSlice, y + kBtnSlice + nudge, w - 2 * kBtnSlice, h - 2 * kBtnSlice, label, 1, color);
}

enum class BarButton { None, Attempt, Log, Send };

Rect buttonRect(BarButton button) {
  if (button == BarButton::None) {
    return kNoRect;
  }
  int slot = (int)button - (int)BarButton::Attempt;
  int x = 4 + slot * 106;
  int w = button == BarButton::Send ? kScreenW - x - 4 : 100;
  return {x, kButtonY + 4, w, 32};
}

// Under the log sheet only CLOSE works. Under the grade sheet CANCEL and SKIP
// work, and SEND stays dim. Under the history sheet only EXPORT works.
// Under the other sheets none do.
void drawButtons(M5Canvas &canvas, int theme, int overlay, BarButton pressed) {
  const BarButton buttons[] = {BarButton::Attempt, BarButton::Log, BarButton::Send};
  const char *left = overlay == kOverlayGrade ? "CANCEL" : "ATTEMPT";
  const char *mid = "LOG";
  if (overlay == kOverlayGrade) {
    mid = "SKIP";
  } else if (overlay == kOverlayLog) {
    mid = "CLOSE";
  } else if (overlay == kOverlayHistory) {
    mid = "EXPORT";
  }
  const char *labels[] = {left, mid, "SEND"};
  canvas.fillRect(0, kButtonY, kScreenW, kScreenH - kButtonY, kInk);
  for (int i = 0; i < 3; i++) {
    Rect r = buttonRect(buttons[i]);
    bool skip = overlay == kOverlayGrade && buttons[i] == BarButton::Log;
    bool cancel = overlay == kOverlayGrade && buttons[i] == BarButton::Attempt;
    drawRockButton(canvas, theme, r.x, r.y, r.w, r.h, labels[i], pressed == buttons[i], skip ? kName : 0);
    bool historyExport = overlay == kOverlayHistory && buttons[i] == BarButton::Log;
    bool works = overlay == kOverlayNone || (overlay == kOverlayLog && buttons[i] == BarButton::Log) || skip || cancel || historyExport;
    if (!works) {
      canvas.fillRectAlpha(r.x, r.y, r.w, r.h, 150, kInk);
    }
  }
}

void drawPanel(M5Canvas &canvas, int theme, int x, int y, int w, int h) {
  drawFill(canvas, theme, x, y, w, h, kPanelSlice, false);
  drawFrame(canvas, theme, true, x, y, w, h);
}

bool inRect(const Rect &r, int x, int y) {
  return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

// Session is the chip on the sheet's title line. The tool row starts at Climber.
enum class LogTile { None, WarmUp, Training, Endurance, Rest, Session, Climber, Clock, Stats, Play, History };

struct LogTileFace {
  LogTile tile;
  const char *label;
  int points;
};

const LogTileFace kLogTiles[] = {
  {LogTile::WarmUp, "WARM-UP", kGainWarmup},
  {LogTile::Training, "TRAINING", kGainTraining},
  {LogTile::Endurance, "ENDURANCE", kGainEndurance},
  {LogTile::Rest, "REST", kGainRest},
  {LogTile::Session, "SESSION", 0},
  {LogTile::Climber, "CLIMBER", 0},
  {LogTile::Clock, "CLOCK", 0},
  {LogTile::Stats, "STATS", 0},
  {LogTile::Play, "PLAY", 0},
  {LogTile::History, "HISTORY", 0},
};

// The grid scrolls this far to bring HISTORY up inside the frame, with a 4px
// gap under it. The header stays put.
const int kLogWindowTop = kTileTop;
const int kLogWindowH = 128;
const int kLogScrollMax = 40;

const char *logTileLabel(LogTile tile) {
  for (const LogTileFace &face : kLogTiles) {
    if (face.tile == tile) {
      return face.label;
    }
  }
  return "none";
}

bool isWorkTile(LogTile tile) {
  return tile <= LogTile::Rest;
}

int labelledWidth(const char *label) {
  return (int)strlen(label) * kGlyphPx + 2 * kLabelMargin;
}

Rect sheetChipRect(const char *label) {
  int w = labelledWidth(label);
  return {kPanelX + kPanelW - kPanelSlice - kTileGap - w, kPanelY + kPanelSlice, w, kSheetChipH};
}

// The chip is shorter than a fingertip, so its touch area runs up through the
// panel's border.
Rect chipTouchRect(const Rect &chip) {
  return {chip.x, kPanelY, chip.w, chip.y + chip.h - kPanelY};
}

Rect backChipRect() {
  return sheetChipRect("BACK");
}

// The tool tiles fill the row. Each is as wide as its label, and they
// share what is left equally.
Rect toolTileRect(LogTile tile) {
  int count = 0;
  int labels = 0;
  int slot = -1;
  int before = 0;
  int width = 0;
  for (const LogTileFace &face : kLogTiles) {
    if (face.tile < LogTile::Climber || face.tile == LogTile::History) {
      continue;
    }
    if (face.tile == tile) {
      slot = count;
      before = labels;
      width = labelledWidth(face.label);
    }
    labels += labelledWidth(face.label);
    count++;
  }
  if (slot < 0) {
    return kNoRect;
  }
  int slack = kPanelW - 2 * kPanelSlice - (count + 1) * kTileGap - labels;
  int x = kPanelX + kPanelSlice + kTileGap + slot * kTileGap + before + slack * slot / count;
  int w = width + slack * (slot + 1) / count - slack * slot / count;
  return {x, kTileTop + 2 * (kWorkTileH + kTileGap), w, kToolTileH};
}

Rect historyTileRect(int scroll) {
  return {30, kTileTop + 128 - scroll, 260, 36};
}

Rect logWindowRect() {
  return {kPanelX + kPanelSlice, kLogWindowTop, kPanelW - 2 * kPanelSlice, kLogWindowH};
}

Rect logTileRect(LogTile tile, int scroll = 0) {
  if (tile == LogTile::None) {
    return kNoRect;
  }
  if (tile == LogTile::History) {
    return historyTileRect(scroll);
  }
  if (tile == LogTile::Session) {
    return sheetChipRect(logTileLabel(tile));
  }
  if (isWorkTile(tile)) {
    int left = kPanelX + kPanelSlice + kTileGap;
    int slot = (int)tile - (int)LogTile::WarmUp;
    int col = slot % 2;
    int row = slot / 2;
    return {left + col * (kWorkTileW + kTileGap), kTileTop + row * (kWorkTileH + kTileGap) - scroll, kWorkTileW, kWorkTileH};
  }
  Rect tool = toolTileRect(tile);
  tool.y -= scroll;
  return tool;
}

bool inLogWindow(const Rect &r) {
  return !rectEmpty(clipRect(r, logWindowRect()));
}

LogTile logTileAt(int x, int y, int scroll) {
  for (const LogTileFace &face : kLogTiles) {
    Rect r = logTileRect(face.tile, scroll);
    // Only the part inside the window can be pressed. SESSION stays in the header.
    Rect hit = face.tile == LogTile::Session ? chipTouchRect(r) : clipRect(r, logWindowRect());
    if (rectEmpty(hit)) {
      continue;
    }
    if (inRect(hit, x, y)) {
      return face.tile;
    }
  }
  return LogTile::None;
}

void drawTile(M5Canvas &canvas, int theme, const Rect &r, const char *label, const char *points, bool pressed) {
  drawFill(canvas, theme, r.x, r.y, r.w, r.h, kBtnSlice, pressed);
  drawFrame(canvas, theme, false, r.x, r.y, r.w, r.h);
  int innerX = r.x + kBtnSlice;
  int innerW = r.w - 2 * kBtnSlice;
  // A rest earns nothing, so its face is the name alone instead of "+0".
  bool bare = points[0] == '+' && points[1] == '0' && points[2] == '\0';
  int block = bare ? kCapPx : kCapPx * 2 + 5;
  int top = r.y + (r.h - block) / 2 + (pressed ? 1 : 0);
  drawCenteredText(canvas, innerX, top, innerW, kCapPx, label, 1, pressed ? kName : kPaper);
  if (!bare) {
    drawCenteredText(canvas, innerX, top + kCapPx + 5, innerW, kCapPx, points, 1, kName);
  }
}

struct LogSheet {
  int gained;
  LogTile down;
  int scroll;
  int attempts;
  int sends;
};

// The panel, and the title centered on the chip's line.
void drawSheetTitle(M5Canvas &canvas, int theme, const char *title) {
  drawPanel(canvas, theme, kPanelX, kPanelY, kPanelW, kPanelH);
  drawLeftText(canvas, kPanelX + kPanelSlice + 8, kPanelY + kPanelSlice, kSheetChipH, title, 2, kName);
}

void drawScrollBar(M5Canvas &canvas, int theme, int x, int y, int h, int scroll, int scrollMax, int view, int content) {
  int thumb = content > 0 ? h * view / content : h;
  if (thumb < 8) {
    thumb = 8;
  }
  if (thumb > h) {
    thumb = h;
  }
  int travel = h - thumb;
  int thumbY = y + (scrollMax <= 0 ? 0 : travel * scroll / scrollMax);
  canvas.fillRect(x, y, 3, h, scale565(themeFill(theme), 1, 2));
  canvas.fillRect(x, thumbY, 3, thumb, kName);
}

void drawLogMenu(M5Canvas &canvas, int theme, const LogSheet &sheet) {
  drawSheetTitle(canvas, theme, "LOG");
  char line[32];
  snprintf(line, sizeof(line), "%d ATT %d SEND", sheet.attempts, sheet.sends);
  Rect chip = logTileRect(LogTile::Session);
  drawRightText(canvas, chip.x - 8, chip.y, chip.h, line, 1, sheet.gained >= kDailyCap ? kName : kPaper);
  drawRockButton(canvas, theme, chip.x, chip.y, chip.w, chip.h, "SESSION", sheet.down == LogTile::Session);
  int32_t cx, cy, cw, ch;
  canvas.getClipRect(&cx, &cy, &cw, &ch);
  Rect window = logWindowRect();
  canvas.setClipRect(window.x, window.y, window.w, window.h);
  for (const LogTileFace &face : kLogTiles) {
    Rect r = logTileRect(face.tile, sheet.scroll);
    if (rectEmpty(r) || (face.tile != LogTile::Session && !inLogWindow(r))) {
      continue;
    }
    if (isWorkTile(face.tile)) {
      snprintf(line, sizeof(line), "+%d", face.points);
      drawTile(canvas, theme, r, face.label, line, sheet.down == face.tile);
    } else if (face.tile != LogTile::Session) {
      drawRockButton(canvas, theme, r.x, r.y, r.w, r.h, face.label, sheet.down == face.tile);
    }
  }
  // 168px of rows, 128px window, same bar as the grade list.
  drawScrollBar(canvas, theme, 291, 66, 120, sheet.scroll, kLogScrollMax, kLogWindowH, 168);
  if (sheet.scroll == 0 && kLogScrollMax > 0) {
    drawCenteredText(canvas, window.x, window.y + window.h - kGlyphPx, window.w, kGlyphPx, "MORE", 1, kPaper);
  }
  canvas.setClipRect(cx, cy, cw, ch);
}

#include "gear.h"
#include "stats_sheet.h"

struct StatsSheet {
  bool backDown;
  StatsBoard board;
};

#include "game_sheet.h"

void drawBackChip(M5Canvas &canvas, int theme, bool pressed);

#include "grade_sheet.h"
#include "history_sheet.h"
#include "week.h"

// The year is not a status-bar field. A year step still changes the span.
extern int clockYear;

// A version 1 session stores mark 0. That is not midnight, so line 2 stays the date.
// Days come from the stored start day and this clock. A reboot rolls the pet's
// day before it notes the session, so the extra field can still be 0.
void formatStatusLine(char *buf, size_t n, int month, int day, int hour, int minute) {
  if (history.open != kNoSession && history.open < history.count) {
    const HistSession &s = history.sessions[history.open];
    if ((s.mark & kHistMinuteValid) != 0) {
      int start = (int)(s.mark & kHistMinuteMask);
      if (start > 1439) {
        start = 1439;
      }
      int now = hour * 60 + minute;
      if (now < 0) {
        now = 0;
      }
      if (now > 1439) {
        now = 1439;
      }
      int days = s.start == 0 ? (int)s.extra : 0;
      if (s.start != 0) {
        int spanDays = daysBetween(ymdSince2020(s.start), packYmd(clockYear, month, day));
        if (spanDays > 0) {
          days = spanDays;
        }
      }
      int span = days * 1440 + (now - start);
      if (span < 0) {
        span = 0;
      }
      int whole = span / 1440;
      int left = span % 1440;
      if (whole > 0) {
        snprintf(buf, n, "UP %dd %d:%02d", whole, left / 60, left % 60);
      } else {
        snprintf(buf, n, "UP %d:%02d", left / 60, left % 60);
      }
      return;
    }
  }
  formatWhen(buf, n, month, day, hour, minute);
}

void drawBackChip(M5Canvas &canvas, int theme, bool pressed) {
  Rect r = backChipRect();
  drawRockButton(canvas, theme, r.x, r.y, r.w, r.h, "BACK", pressed);
}

void drawStats(M5Canvas &canvas, int theme, const StatsSheet &sheet) {
  drawSheetTitle(canvas, theme, "STATS");
  drawBackChip(canvas, theme, sheet.backDown);
  drawStatsBoard(canvas, theme, sheet.board);
}

void drawGame(M5Canvas &canvas, int theme, const GameSheet &sheet) {
  drawSheetTitle(canvas, theme, "PLAY");
  drawBackChip(canvas, theme, sheet.backDown);
  drawRound(canvas, theme, sheet);
}

// Phase and the seconds left, under the title. A new second damages the digit.
struct HangSheet {
  bool hang;
  int seconds;
  bool backDown;
};

Rect hangBodyRect() {
  int top = kPanelY + kPanelSlice + kSheetChipH + kTileGap;
  int bottom = kPanelY + kPanelH - kPanelSlice;
  return {kPanelX + kPanelSlice, top, kPanelW - 2 * kPanelSlice, bottom - top};
}

struct HangInk {
  Rect phase;
  Rect digits;
};

HangInk hangInkAt(int seconds) {
  Rect body = hangBodyRect();
  const int scale = 2;
  const int line = kCapPx * scale;
  const int gap = 8;
  int block = line + gap + line;
  int top = body.y + (body.h - block) / 2;
  int phaseW = 4 * kGlyphPx * scale;
  int digitChars = seconds >= 10 ? 2 : 1;
  int digitW = digitChars * kGlyphPx * scale;
  HangInk ink;
  ink.phase = {body.x + (body.w - phaseW) / 2, top, phaseW, line};
  ink.digits = {body.x + (body.w - digitW) / 2, top + line + gap, digitW, line};
  return ink;
}

Rect hangWithShadow(Rect r) {
  return {r.x - 1, r.y - 1, r.w + kShadowPx + 2, r.h + kShadowPx + 2};
}

void drawHang(M5Canvas &canvas, int theme, const HangSheet &sheet) {
  drawSheetTitle(canvas, theme, "HANGBOARD");
  drawBackChip(canvas, theme, sheet.backDown);
  HangInk ink = hangInkAt(sheet.seconds);
  char digits[8];
  snprintf(digits, sizeof(digits), "%d", sheet.seconds);
  drawCenteredText(canvas, ink.phase.x, ink.phase.y, ink.phase.w, ink.phase.h, sheet.hang ? "HANG" : "REST", 2, kPaper);
  drawCenteredText(canvas, ink.digits.x, ink.digits.y, ink.digits.w, ink.digits.h, digits, 2, kName);
}

const int kSummaryFootInset = 12;
const int kPressNudgePx = 1;
// The layout check rejects a touch shorter than a fingertip.
const int kSummaryEndHit = 36;

Rect summaryFootRect() {
  return {kPanelX + kPanelSlice, kPanelY + kPanelH - kPanelSlice - kSummaryFootInset, kPanelW - 2 * kPanelSlice, kGlyphPx + kPressNudgePx + kShadowPx};
}

// The button's touch fills the space under the date and stops at the bezel.
Rect summaryEndHit() {
  Rect foot = summaryFootRect();
  return {foot.x, kButtonY - kSummaryEndHit, foot.w, kSummaryEndHit};
}

Rect summaryDateRect() {
  int x = kPanelX + kPanelSlice + 8;
  Rect hit = summaryEndHit();
  int h = kCapPx + 1;
  return {x, hit.y - h, kPanelX + kPanelW - kPanelSlice - x, h};
}

Rect summaryAskRect() {
  Rect foot = summaryFootRect();
  Rect hit = summaryEndHit();
  return {foot.x, hit.y + 2, foot.w, kCapPx + 1};
}

// GYM or CRAG, on the title line, left of BACK. Wide enough for CRAG either way.
Rect summaryPlaceRect() {
  Rect back = backChipRect();
  int w = labelledWidth("CRAG");
  return {back.x - kTileGap - w, back.y, w, back.h};
}

struct When {
  int year;
  int month;
  int day;
  int hour;
  int minute;
};

bool sameWhen(const When &a, const When &b) {
  return a.year == b.year && a.month == b.month && a.day == b.day && a.hour == b.hour && a.minute == b.minute;
}

struct Summary {
  int attempts;
  int sends;
  int warm;
  int train;
  int endure;
  int rest;
};

struct SummarySheet {
  Summary session;
  int gained;
  When when;
  bool pressed;
  bool confirm;
  bool backDown;
  // Copied from the open session's mark so a partial redraw sees the chip flip.
  bool outdoor;
};

void drawSummary(M5Canvas &canvas, int theme, const SummarySheet &sheet) {
  drawSheetTitle(canvas, theme, "Session");
  drawBackChip(canvas, theme, sheet.backDown);
  int x = kPanelX + kPanelSlice + 8;
  const char *labels[] = {"Attempts", "Sends", "Warm-ups", "Training", "Endurance", "Rest"};
  const Summary &s = sheet.session;
  int values[] = {s.attempts, s.sends, s.warm, s.train, s.endure, s.rest};
  char line[48];
  // One column. The right edge sits 24px inside the panel's inner border.
  int valueRight = kPanelX + kPanelW - kPanelSlice - 24;
  int row = kPanelY + kPanelSlice + kSheetChipH;
  int pitch = 14;
  for (int i = 0; i < 6; i++) {
    drawLeftText(canvas, x, row, pitch, labels[i], 1, kPaper);
    snprintf(line, sizeof(line), "%d", values[i]);
    drawRightText(canvas, valueRight, row, pitch, line, 1, kPaper);
    row += pitch;
  }
  drawLeftText(canvas, x, row, pitch, "Today", 1, kName);
  snprintf(line, sizeof(line), "+%d", sheet.gained);
  drawRightText(canvas, valueRight, row, pitch, line, 1, kName);
  const When &when = sheet.when;
  formatWhenFull(line, sizeof(line), when.year, when.month, when.day, when.hour, when.minute);
  Rect date = summaryDateRect();
  drawPx(canvas, date.x, date.y, line, 1, kPaper);
  if (sheet.confirm) {
    Rect ask = summaryAskRect();
    drawCenteredText(canvas, ask.x, ask.y, ask.w, ask.h, "End this session?", 1, kPaper);
  }
  Rect foot = summaryFootRect();
  const char *action = sheet.confirm ? "CONFIRM" : "END SESSION";
  drawCenteredText(canvas, foot.x, foot.y + (sheet.pressed ? kPressNudgePx : 0), foot.w, kCapPx, action, 1, sheet.pressed ? kPaper : kName);
  // No open session: no live chip, and no session invented to hold one.
  if (history.open < history.count) {
    Rect place = summaryPlaceRect();
    drawRockButton(canvas, theme, place.x, place.y, place.w, place.h, sheet.outdoor ? "CRAG" : "GYM", false);
  }
}

enum class ClockField { Hour, Minute, AmPm, Month, Day, Year };

enum class ClockControl {
  None,
  HourMinus, HourPlus,
  MinuteMinus, MinutePlus,
  AmPmMinus, AmPmPlus,
  MonthMinus, MonthPlus,
  DayMinus, DayPlus,
  YearMinus, YearPlus,
  Save,
  Cancel,
};

struct ClockStepper {
  ClockField field;
  const char *label;
  ClockControl minus;
  ClockControl plus;
};

const ClockStepper kClockSteppers[] = {
  {ClockField::Hour, "HOUR", ClockControl::HourMinus, ClockControl::HourPlus},
  {ClockField::Minute, "MIN", ClockControl::MinuteMinus, ClockControl::MinutePlus},
  {ClockField::AmPm, "AM/PM", ClockControl::AmPmMinus, ClockControl::AmPmPlus},
  {ClockField::Month, "MONTH", ClockControl::MonthMinus, ClockControl::MonthPlus},
  {ClockField::Day, "DAY", ClockControl::DayMinus, ClockControl::DayPlus},
  {ClockField::Year, "YEAR", ClockControl::YearMinus, ClockControl::YearPlus},
};

bool isStepper(ClockControl control) {
  return control != ClockControl::None && control != ClockControl::Save && control != ClockControl::Cancel;
}

void clockCell(ClockField field, int &x, int &y) {
  int col = field <= ClockField::AmPm ? 1 : 0;
  int row = (int)field % kClockRows;
  x = kPanelX + kPanelSlice + col * (kClockColW + kClockGap);
  y = kPanelY + kPanelSlice + row * kClockBtn;
}

Rect stepperRect(ClockField field, bool plus) {
  int x, y;
  clockCell(field, x, y);
  return {plus ? x + kClockColW - kClockBtn : x, y, kClockBtn, kClockBtn};
}

Rect clockControlRect(ClockControl control) {
  if (control == ClockControl::Cancel || control == ClockControl::Save) {
    int w = (kPanelW - 2 * kPanelSlice - kClockGap) / 2;
    int x = kPanelX + kPanelSlice + (control == ClockControl::Save ? w + kClockGap : 0);
    int y = kPanelY + kPanelSlice + kClockRows * kClockBtn;
    return {x, y, w, kPanelH - 2 * kPanelSlice - kClockRows * kClockBtn};
  }
  for (const ClockStepper &stepper : kClockSteppers) {
    if (control == stepper.minus || control == stepper.plus) {
      return stepperRect(stepper.field, control == stepper.plus);
    }
  }
  return kNoRect;
}

ClockControl clockControlAt(int x, int y) {
  for (const ClockStepper &stepper : kClockSteppers) {
    int cx, cy;
    clockCell(stepper.field, cx, cy);
    if (y < cy || y >= cy + kClockBtn) {
      continue;
    }
    // The drawn buttons are 40px. The rest of the row counts too, so a
    // tap on the label still hits minus (left) or plus (right).
    if (x >= cx && x < cx + kClockColW / 2) {
      return stepper.minus;
    }
    if (x >= cx + kClockColW / 2 && x < cx + kClockColW) {
      return stepper.plus;
    }
  }
  if (inRect(clockControlRect(ClockControl::Cancel), x, y)) {
    return ClockControl::Cancel;
  }
  if (inRect(clockControlRect(ClockControl::Save), x, y)) {
    return ClockControl::Save;
  }
  return ClockControl::None;
}

int clockStackTop(ClockField field) {
  int cx, cy;
  clockCell(field, cx, cy);
  return cy + (kClockBtn - (kCapPx + 4 + kCapPx)) / 2;
}

Rect clockValueRect(ClockField field) {
  int cx, cy;
  clockCell(field, cx, cy);
  return {cx + kClockBtn, clockStackTop(field) + kCapPx + 4, kClockColW - 2 * kClockBtn, kCapPx + 1};
}

const int kZzzStep = 10;

void drawZzz(M5Canvas &canvas, int x, int y, int bob) {
  drawPx(canvas, x, y - bob, "z", 1, kPaper);
  drawPx(canvas, x + kZzzStep, y - kZzzStep - bob, "z", 1, kPaper);
  drawPx(canvas, x + 2 * kZzzStep, y - 2 * kZzzStep - bob, "Z", 1, kPaper);
}

struct Zzz {
  bool on;
  int x;
  int y;
  int bob;
};

bool sameZzz(const Zzz &a, const Zzz &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.x == b.x && a.y == b.y && a.bob == b.bob;
}

Rect zzzRect(const Zzz &zzz) {
  if (!zzz.on) {
    return kNoRect;
  }
  return {zzz.x, zzz.y - 2 * kZzzStep - zzz.bob, 2 * kZzzStep + kGlyphPx, 2 * kZzzStep + kGlyphPx + kShadowPx};
}

struct ClockSheet {
  When when;
  ClockControl down;
  bool neverSet;
};

void drawClock(M5Canvas &canvas, int theme, const ClockSheet &sheet) {
  drawPanel(canvas, theme, kPanelX, kPanelY, kPanelW, kPanelH);
  const When &when = sheet.when;
  char value[8];
  for (const ClockStepper &stepper : kClockSteppers) {
    ClockField field = stepper.field;
    Rect minus = stepperRect(field, false);
    Rect plus = stepperRect(field, true);
    drawRockButton(canvas, theme, minus.x, minus.y, minus.w, minus.h, "-", sheet.down == stepper.minus);
    drawRockButton(canvas, theme, plus.x, plus.y, plus.w, plus.h, "+", sheet.down == stepper.plus);
    if (field == ClockField::Hour) {
      snprintf(value, sizeof(value), "%d", hourTo12(when.hour));
    } else if (field == ClockField::Minute) {
      snprintf(value, sizeof(value), "%02d", when.minute);
    } else if (field == ClockField::AmPm) {
      snprintf(value, sizeof(value), "%s", hourIsPm(when.hour) ? "PM" : "AM");
    } else if (field == ClockField::Month) {
      snprintf(value, sizeof(value), "%s", monthName(when.month));
    } else if (field == ClockField::Day) {
      snprintf(value, sizeof(value), "%d", when.day);
    } else {
      snprintf(value, sizeof(value), "%d", when.year);
    }
    Rect zone = clockValueRect(field);
    drawCenteredText(canvas, zone.x, clockStackTop(field), zone.w, kCapPx, stepper.label, 1, kName);
    drawCenteredText(canvas, zone.x, zone.y, zone.w, kCapPx, value, 1, kPaper);
  }
  Rect cancel = clockControlRect(ClockControl::Cancel);
  drawRockButton(canvas, theme, cancel.x, cancel.y, cancel.w, cancel.h, "CANCEL", sheet.down == ClockControl::Cancel);
  if (sheet.neverSet) {
    canvas.fillRectAlpha(cancel.x, cancel.y, cancel.w, cancel.h, 150, kInk);
  }
  Rect save = clockControlRect(ClockControl::Save);
  drawRockButton(canvas, theme, save.x, save.y, save.w, save.h, "SAVE", sheet.down == ClockControl::Save);
}

struct StatusBar {
  int happiness;
  int month;
  int day;
  int hour;
  int minute;
};

struct ButtonBar {
  int overlay;
  BarButton pressed;
};

struct Overlay {
  int kind;
  LogSheet log;
  SummarySheet summary;
  ClockSheet clock;
  StatsSheet stats;
  GameSheet game;
  GradeSheet grade;
  HistorySheet history;
  DetailSheet detail;
  HangSheet hang;
};

enum class CaveButton { None, DustyPlate, KipPlate, CraggyPlate, MomoPlate, GridBack, NoteBack, NoteConfirm };

CaveButton plateOf(int climber) {
  return (CaveButton)((int)CaveButton::DustyPlate + climber);
}

int plateClimber(CaveButton plate) {
  return (int)plate - (int)CaveButton::DustyPlate;
}

// Back is the BACK chip on a sheet. Again is AGAIN on the PLAY sheet
// once a round is over.
enum class HeldPart { None, Bar, Log, Summary, Clock, Cave, Pet, Undo, Back, Again, Grade, GradeMode, HistoryRow, DetailBack, GradeCancel, Same };

struct Held {
  HeldPart part;
  BarButton bar;
  LogTile tile;
  ClockControl clock;
  CaveButton cave;
  int index;
  bool repeating;
};

bool holding(const Held &h) {
  if (h.part == HeldPart::Bar) {
    return h.bar != BarButton::None;
  }
  if (h.part == HeldPart::Log) {
    return h.tile != LogTile::None;
  }
  if (h.part == HeldPart::Clock) {
    return h.clock != ClockControl::None;
  }
  if (h.part == HeldPart::Cave) {
    return h.cave != CaveButton::None;
  }
  return h.part != HeldPart::None;
}

bool sameHeld(const Held &a, const Held &b) {
  if (a.part != b.part) {
    return false;
  }
  if (a.part == HeldPart::Bar) {
    return a.bar == b.bar;
  }
  if (a.part == HeldPart::Log) {
    return a.tile == b.tile;
  }
  if (a.part == HeldPart::Grade || a.part == HeldPart::GradeMode || a.part == HeldPart::HistoryRow) {
    return a.index == b.index;
  }
  if (a.part == HeldPart::Clock) {
    return a.clock == b.clock;
  }
  if (a.part == HeldPart::Cave) {
    return a.cave == b.cave;
  }
  return true;
}

const int kPopNone = 0;
const int kPopPoints = 1;
const int kPopMax = 2;
const int kPopUndone = 3;
const int kPopHearts = 4;
const int kPopFlash = 5;
const int kPopBest = 6;

struct Pop {
  int kind;
  int points;
  int scale;
  int x;
  int y;
};

bool samePop(const Pop &a, const Pop &b) {
  if (a.kind != b.kind) {
    return false;
  }
  if (a.kind == kPopNone) {
    return true;
  }
  return a.points == b.points && a.scale == b.scale && a.x == b.x && a.y == b.y;
}

void popText(const Pop &pop, char *buf, size_t n) {
  if (pop.kind == kPopPoints) {
    snprintf(buf, n, "+%d", pop.points);
  } else if (pop.kind == kPopFlash) {
    snprintf(buf, n, "FLASH");
  } else if (pop.kind == kPopBest) {
    snprintf(buf, n, "PB");
  } else {
    snprintf(buf, n, pop.kind == kPopMax ? "MAX" : "UNDONE");
  }
}

int popLeft(const Pop &pop, const char *text) {
  return pop.x - (int)strlen(text) * kGlyphPx * pop.scale / 2;
}

const int kOutlinePx = 1;

Rect popRect(const Pop &pop) {
  if (pop.kind == kPopNone) {
    return kNoRect;
  }
  if (pop.kind == kPopHearts) {
    return {pop.x - 9, pop.y, 18, 7};
  }
  char text[8];
  popText(pop, text, sizeof(text));
  return {popLeft(pop, text) - kOutlinePx, pop.y - kOutlinePx, (int)strlen(text) * kGlyphPx * pop.scale + 2 * kOutlinePx, kGlyphPx * pop.scale + 2 * kOutlinePx};
}

void drawPop(M5Canvas &canvas, const Pop &pop) {
  if (pop.kind == kPopHearts) {
    drawHeart(canvas, pop.x - 9, pop.y + 2);
    drawHeart(canvas, pop.x + 2, pop.y);
    return;
  }
  char text[8];
  popText(pop, text, sizeof(text));
  int left = popLeft(pop, text);
  canvas.setFont(&PressStart2P);
  canvas.setTextSize(pop.scale);
  canvas.setTextDatum(lgfx::textdatum_t::top_left);
  canvas.setTextColor(rgb565(12, 8, 6));
  for (int dy = -kOutlinePx; dy <= kOutlinePx; dy++) {
    for (int dx = -kOutlinePx; dx <= kOutlinePx; dx++) {
      canvas.setCursor(left + dx, pop.y + dy);
      canvas.print(text);
    }
  }
  canvas.setTextColor(pop.kind == kPopUndone ? kPaper : kName);
  canvas.setCursor(left, pop.y);
  canvas.print(text);
}

const Rect kUndoRect = {252, kStatusH + 4, 64, 36};
const int kUndoLineW = 36;
const int kUndoLabelY = kUndoRect.y + kBtnSlice + 4;
const int kUndoLineY = kUndoLabelY + kCapPx + 4;

struct Chip {
  bool on;
  int lineRemainingPx;
  bool pressed;
};

bool sameChip(const Chip &a, const Chip &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.lineRemainingPx == b.lineRemainingPx && a.pressed == b.pressed;
}

Rect undoLineRect(int a, int b) {
  int lo = a < b ? a : b;
  int hi = a < b ? b : a;
  return {kUndoRect.x + (kUndoRect.w - kUndoLineW) / 2 + lo, kUndoLineY, hi - lo, 2};
}

void drawChip(M5Canvas &canvas, int theme, const Chip &chip) {
  const Rect &r = kUndoRect;
  drawFill(canvas, theme, r.x, r.y, r.w, r.h, kBtnSlice, chip.pressed);
  drawFrame(canvas, theme, false, r.x, r.y, r.w, r.h);
  int nudge = chip.pressed ? 1 : 0;
  drawCenteredText(canvas, r.x + kBtnSlice, kUndoLabelY + nudge, r.w - 2 * kBtnSlice, kCapPx, "UNDO", 1, chip.pressed ? kName : kPaper);
  Rect track = undoLineRect(0, kUndoLineW);
  canvas.fillRect(track.x, track.y, track.w, track.h, scale565(themeFill(theme), 1, 2));
  canvas.fillRect(track.x, track.y, chip.lineRemainingPx, track.h, kName);
}

// Energy's gauge sits at the scene's top left and reads like the status
// bar's meter: a label, a bar, and the number. Its colors are a battery's,
// apart from the meter's, whose green means happy.
const Rect kEnergyRect = {4, kStatusH + 4, 134, 14};
const Rect kEnergyTrack = {kEnergyRect.x + 56, kEnergyRect.y + 3, 46, 8};
const int kEnergyLow = 60;

struct EnergyGauge {
  bool on;
  int level;
};

bool sameGauge(const EnergyGauge &a, const EnergyGauge &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.level == b.level;
}

uint16_t energyColor(int level) {
  if (level < kEnergyTired) {
    return rgb565(255, 120, 40);
  }
  if (level < kEnergyLow) {
    return rgb565(230, 210, 70);
  }
  return kSend;
}

void drawEnergyGauge(M5Canvas &canvas, const EnergyGauge &gauge) {
  const Rect &r = kEnergyRect;
  canvas.fillRectAlpha(r.x, r.y, r.w, r.h, 170, kInk);
  int textY = inkTopIn(r.y, r.h, 1);
  drawPx(canvas, r.x + 4, textY, "ENERGY", 1, kPaper);
  const Rect &t = kEnergyTrack;
  canvas.fillRect(t.x, t.y, t.w, t.h, kTrack);
  // A save from another build can hold any number.
  int level = gauge.level < 0 ? 0 : gauge.level > kEnergyFull ? kEnergyFull : gauge.level;
  int width = (t.w - 2) * level / kEnergyFull;
  if (width > 0) {
    canvas.fillRect(t.x + 1, t.y + 1, width, t.h - 2, energyColor(level));
  }
  char number[8];
  snprintf(number, sizeof(number), "%d", level);
  drawPx(canvas, t.x + t.w + 4, textY, number, 1, kPaper);
}

// A tired climber at rest sweats: a drop slides down beside its head.
const int kSweatW = 7;
const int kSweatH = 9;
const int kSweatSlide = 5;
const uint32_t kSweatMs = 1000;

struct Sweat {
  bool on;
  int x;
  int y;
};

bool sameSweat(const Sweat &a, const Sweat &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.x == b.x && a.y == b.y;
}

Rect sweatRect(const Sweat &sweat) {
  if (!sweat.on) {
    return kNoRect;
  }
  return {sweat.x, sweat.y, kSweatW, kSweatH};
}

void drawSweat(M5Canvas &canvas, const Sweat &sweat) {
  const char *rows[kSweatH] = {"...k...", "..k#k..", "..k#k..", ".k###k.", ".k#o#k.", "k#####k", "k#####k", ".k###k.", "..kkk.."};
  uint16_t edge = rgb565(30, 70, 140);
  uint16_t water = rgb565(130, 200, 255);
  for (int row = 0; row < kSweatH; row++) {
    for (int col = 0; col < kSweatW; col++) {
      char c = rows[row][col];
      if (c != '.') {
        canvas.drawPixel(sweat.x + col, sweat.y + row, c == 'k' ? edge : c == 'o' ? kPaper : water);
      }
    }
  }
}

// ...and every few seconds asks for a rest in a speech bubble over its head.
const char kRestAsk[] = "REST?";
const int kBubbleW = 48;
const int kBubbleH = 15;
const int kBubbleTail = 4;
const uint32_t kBubbleCycleMs = 5000;
const uint32_t kBubbleShowMs = 3000;

struct Bubble {
  bool on;
  int x;
  int y;
  // The tail hangs from the bubble's left end, toward a head below it.
  bool tailLeft;
};

bool sameBubble(const Bubble &a, const Bubble &b) {
  if (!a.on || !b.on) {
    return a.on == b.on;
  }
  return a.x == b.x && a.y == b.y && a.tailLeft == b.tailLeft;
}

Rect bubbleRect(const Bubble &bubble) {
  if (!bubble.on) {
    return kNoRect;
  }
  return {bubble.x, bubble.y, kBubbleW, kBubbleH + kBubbleTail};
}

void drawBubble(M5Canvas &canvas, const Bubble &bubble) {
  int x = bubble.x;
  int y = bubble.y;
  int bottom = y + kBubbleH - 1;
  int tail = bubble.tailLeft ? x + 6 : x + kBubbleW - 11;
  int tip = bubble.tailLeft ? tail : tail + 5;
  canvas.fillTriangle(tail, bottom, tail + 5, bottom, tip, bottom + kBubbleTail, kPaper);
  canvas.drawLine(tail, bottom, tip, bottom + kBubbleTail, kInk);
  canvas.drawLine(tail + 5, bottom, tip, bottom + kBubbleTail, kInk);
  canvas.fillRoundRect(x, y, kBubbleW, kBubbleH, 4, kPaper);
  canvas.drawRoundRect(x, y, kBubbleW, kBubbleH, 4, kInk);
  canvas.drawFastHLine(tail + 1, bottom, 4, kPaper);
  canvas.setFont(&PressStart2P);
  canvas.setTextSize(1);
  canvas.setTextDatum(lgfx::textdatum_t::top_left);
  canvas.setTextColor(kInk);
  canvas.setCursor(x + (kBubbleW - (int)(sizeof(kRestAsk) - 1) * kGlyphPx) / 2, inkTopIn(y, kBubbleH, 1));
  canvas.print(kRestAsk);
}

#include "presence.h"

enum class Screen { None, Play, CaveGrid, CaveNote };

struct CaveScene {
  int pick;
  bool hop;
  bool canReturn;
  CaveButton down;
  // The pet's, whose gear every climber wears here.
  int stage;
};

struct PlayScene {
  int who;
  const uint16_t *backdrop;
  Actor actor;
  AmbienceLoop ambience;
  Rain rain;
  Heart heart;
  Confetti confetti;
  Zzz zzz;
  Lamp lamp;
  CallBubble call;
  Shadow shadow;
  Dust dust;
  StatusBar status;
  ButtonBar buttons;
  Overlay overlay;
  Pop pop;
  Chip undo;
  EnergyGauge energy;
  Sweat sweat;
  Bubble bubble;
  const GearArt *gear;
  LevelUp levelUp;
  // "N ATT M SEND" plus the last grade logged today, when there is one.
  char todayLine[40];
  // Grade name of the same problem. Empty when that grade is unset.
  char sameLabel[8];
  bool sameDown;
};

struct Scene {
  Screen screen;
  CaveScene cave;
  PlayScene play;
};

void stageClimber(PlayScene &scene, int whoIndex, int happiness, uint32_t now, bool tired = false) {
  settleAction(whoIndex, now);
  const Character &who = kCharacters[whoIndex];
  int mood = moodFromHappiness(happiness);
  uint32_t elapsed = now - gActStart;
  Step step = {};
  step.clip = &who.happy;
  bool acting = (gAct == kActTry || gAct == kActClimb) && actionStep(who, whoIndex, gAct, (int)(elapsed / kTickMs), step) == Script::Running;
  Step next = step;
  Step later;
  if (acting && actionStep(who, whoIndex, gAct, (int)(elapsed / kTickMs) + 1, later) == Script::Running) {
    next = later;
  }
  int part = (int)(elapsed % kTickMs);

  bool petting = gAct == kActPet;
  bool sending = gAct != kActIdle && !petting;
  int painted = sending ? kMoodHappy : mood;
  scene.backdrop = who.backgrounds[painted];
  if (painted != kMoodSad) {
    scene.ambience = {true, (int)(now % who.ambience.loopMs)};
  }

  int x = who.homeX;
  int anchor = who.homeFeet;
  bool flip = false;
  const ArtClip *clip = &who.happy;

  if (gAct == kActRest) {
    clip = &who.okay;
  } else if (gAct == kActBoost || petting) {
    anchor -= (int)(sinf(3.1415926f * (elapsed % 240) / 240.0f) * 6.0f);
    clip = &who.happyHop;
  } else if (!acting) {
    // A tired climber idles calmly, however happy it is.
    int idleMood = tired && mood == kMoodHappy ? kMoodOkay : mood;
    idlePlace(who, idleMood, elapsed, x, anchor, flip, clip);
    int beat = (int)(now % 2000);
    if (idleMood == kMoodHappy && beat >= 1000 && beat < 1750) {
      int rise = (beat - 1000) * 2 / kTickMs;
      scene.heart = {true, x + 12, kSceneTop + who.homeFeet - who.heartLift - rise};
    }
  }

  if (acting) {
    scene.actor = scriptActor(step, next, part, now);
    scene.shadow = scriptShadow(step, next, scene.actor, part, now);
    Landing landing = lastLanding(who, whoIndex, (int)(elapsed / kTickMs), part, kDustMs);
    if (landing.found) {
      scene.dust = {true, landing.step.x, groundRow(landing.step, now), landing.ageMs};
    }
  } else {
    const ArtFrame &frame = clipFrame(*clip, now);
    scene.actor = placeActor(frame, x, anchor, flip, false);
    scene.shadow = shadowAt(x, kSceneTop + who.homeFeet - kSpriteH + frame.opaqueBottom, who.homeFeet - anchor, 0);
  }
  if ((gAct == kActIdle || petting) && mood == kMoodSad) {
    scene.rain = {true, (int)(now % kRainLoopMs)};
  }
  if (acting && step.cheer != kNoCheer) {
    scene.confetti = {true, who.topX, who.topFeet, step.cheer * kTickMs + part};
  }
  if (gAct == kActRest) {
    scene.zzz = {true, x + 18, kSceneTop + who.homeFeet - 70, (int)((now / 120) % 6)};
  }
}

// A tired climber at rest sweats, and asks for a rest kBubbleShowMs out of
// every kBubbleCycleMs. Both sit by the head, on the side it faces away from
// for the drop and toward for the bubble, and the bubble steps past any gear
// on that side. A climber asleep under its Zzz needs no rest, and a calling
// one has a bubble of its own.
void stageTired(PlayScene &scene, uint32_t now) {
  if (gAct != kActIdle || !scene.actor.frame || scene.zzz.on || scene.call.on) {
    return;
  }
  const Actor &actor = scene.actor;
  const ArtFrame &f = *actor.frame;
  int headX = actor.x + (actor.flip ? kSpriteW - 1 - f.headX : f.headX);
  int headY = actor.y + f.headY;
  bool facesLeft = shownFacing(actor) == Facing::Left;
  int slide = (int)(now % kSweatMs) * (kSweatSlide + 1) / (int)kSweatMs;
  scene.sweat = {true, facesLeft ? headX + 9 : headX - 9 - kSweatW, headY + 4 + slide};
  if (now % kBubbleCycleMs >= kBubbleShowMs) {
    return;
  }
  int x = facesLeft ? headX - 6 - kBubbleW : headX + 6;
  int y = headY - 4 - kBubbleH - kBubbleTail;
  if (y < kSceneTop + 2) {
    y = kSceneTop + 2;
  }
  Rect gear = gearRect(actor, scene.gear);
  if (!rectEmpty(clipRect({x, y, kBubbleW, kBubbleH + kBubbleTail}, gear))) {
    x = facesLeft ? gear.x - 2 - kBubbleW : gear.x + gear.w + 2;
  }
  if (x < 2) {
    x = 2;
  }
  if (x > kScreenW - 2 - kBubbleW) {
    x = kScreenW - 2 - kBubbleW;
  }
  scene.bubble = {true, x, y, !facesLeft};
}

// Full-screen cave picker. Not the play scene: no status bar, no bottom buttons.
const int kSelectXs[4] = {40, 120, 200, 280};
const int kSelectFeet = 186;
const int kSelectLabelY = 192;
const int kSelectLabelW = 70;
// 5px border on each side, 7px cap, 3px padding above and below.
const int kSelectLabelH = 23;
const int kSelectTitleX = 70;
const int kSelectTitleY = 6;
const int kSelectTitleW = 180;
const int kSelectTitleH = 23;
// Shown on the cave only when a climber is already saved. Sits left of the title.
const int kSelectBackX = 4;
const int kSelectBackY = 6;
const int kSelectBackW = 60;
const int kSelectBackH = 23;
const int kInfoBtnY = 181;
const int kInfoBtnH = 24;
const int kInfoBtnW = 104;
const char *kSelectNames[4] = {"DUSTY", "KIP", "CRAGGY", "MOMO"};
const char *kSelectKinds[4] = {"THE GECKO", "THE GOAT", "THE BOULDER", "THE MONKEY"};
const uint16_t kKindInk = rgb565(200, 190, 170);
const uint16_t kConfirmInk = rgb565(170, 230, 160);

// A climber on the cave. Kip stands there in art of its own, twice the size
// of its play frames, so it wears its gear there at twice its size too.
struct CaveClimber {
  Actor actor;
  bool doubled;
};

CaveClimber caveClimber(int index, const Rect &at, bool hop) {
  if (index == 1) {
    return {{&select_kip_fr[hop ? 1 : 0], at.x, at.y, false}, true};
  }
  const Character &who = kCharacters[index];
  const ArtClip &clip = hop ? who.happyHop : who.happy;
  return {{&clip.frames[0], at.x, at.y, false}, false};
}

// Doubled gear keeps its anchor pixel on the head and grows from there.
Rect caveGearRect(const CaveClimber &climber, const GearArt *gear) {
  Rect r = gearRect(climber.actor, gear);
  if (!climber.doubled || rectEmpty(r)) {
    return r;
  }
  return {r.x - gear->anchorX, r.y - gear->anchorY, 2 * r.w, 2 * r.h};
}

void drawCaveClimber(M5Canvas &canvas, int index, const Rect &at, bool hop, int stage) {
  CaveClimber climber = caveClimber(index, at, hop);
  blitSprite(canvas, climber.actor.frame->pixels, at.x, at.y, false);
  const GearArt *gear = gearFor(index, stage);
  if (!climber.doubled) {
    drawGear(canvas, climber.actor, gear);
    return;
  }
  Rect r = caveGearRect(climber, gear);
  if (!rectEmpty(r) && meetsClip(canvas, r)) {
    drawGearIcon(canvas, *gear, r, false, 0);
  }
}

// Draw one blurb line, splitting it if it is wider than maxW. Returns the next y.
int drawFitLine(M5Canvas &canvas, int center, int y, int maxW, const char *text, uint16_t color) {
  char pending[72];
  pending[0] = 0;
  const char *p = text;
  while (*p) {
    while (*p == ' ') {
      p++;
    }
    if (*p == 0) {
      break;
    }
    const char *word = p;
    while (*p && *p != ' ') {
      p++;
    }
    int wlen = (int)(p - word);
    char trial[72];
    if (pending[0]) {
      snprintf(trial, sizeof(trial), "%s %.*s", pending, wlen, word);
    } else {
      snprintf(trial, sizeof(trial), "%.*s", wlen, word);
    }
    if (pending[0] && pxWidth(canvas, trial, 1) > maxW) {
      int width = pxWidth(canvas, pending, 1);
      drawPx(canvas, center - width / 2, y, pending, 1, color);
      y += 11;
      snprintf(pending, sizeof(pending), "%.*s", wlen, word);
    } else {
      snprintf(pending, sizeof(pending), "%s", trial);
    }
  }
  if (pending[0]) {
    int width = pxWidth(canvas, pending, 1);
    drawPx(canvas, center - width / 2, y, pending, 1, color);
    y += 11;
  }
  return y;
}

CaveButton plateAt(int x, int y) {
  if (y < 100 || y >= kSelectLabelY + kSelectLabelH) {
    return CaveButton::None;
  }
  if (x < 0 || x >= kScreenW) {
    return CaveButton::None;
  }
  return plateOf(x / 80);
}

const int kSelectBackSlopPx = 4;
const int kSelectBackTouchH = 40;

bool selectBackAt(int x, int y) {
  return x >= 0 && x < kSelectBackX + kSelectBackW + kSelectBackSlopPx && y >= 0 && y < kSelectBackTouchH;
}

CaveButton noteButtonAt(int x, int y) {
  if (y < kInfoBtnY - 8 || y >= kInfoBtnY + kInfoBtnH + 8) {
    return CaveButton::None;
  }
  if (x >= 44 && x < 44 + kInfoBtnW) {
    return CaveButton::NoteBack;
  }
  if (x >= 172 && x < 172 + kInfoBtnW) {
    return CaveButton::NoteConfirm;
  }
  return CaveButton::None;
}

Rect caveClimberRect(int index, bool hop) {
  int bob = hop ? 2 : 0;
  return {kSelectXs[index] - kSpriteW / 2, kSelectFeet - bob - kSpriteH, kSpriteW, kSpriteH};
}

// Low enough that Kip's LEGEND flag, the tallest gear, clears the note's
// frame as Kip hops.
Rect infoClimberRect(bool hop) {
  int feet = hop ? 117 : 119;
  return {120, feet - kSpriteH, kSpriteW, kSpriteH};
}

void drawLimeButton(M5Canvas &canvas, const Rect &r, uint16_t fill, const char *label, uint16_t ink, bool pressed) {
  drawLimeBox(canvas, r.x, r.y, r.w, r.h, pressed ? scale565(fill, 3, 4) : fill);
  int nudge = pressed ? 1 : 0;
  drawCenteredText(canvas, r.x + kLimeSlice, r.y + kLimeSlice + nudge, r.w - 2 * kLimeSlice, r.h - 2 * kLimeSlice, label, 1, pressed ? kName : ink);
}

Rect caveButtonRect(CaveButton button) {
  if (button == CaveButton::None) {
    return kNoRect;
  }
  if (button == CaveButton::NoteBack || button == CaveButton::NoteConfirm) {
    return {button == CaveButton::NoteBack ? 44 : 172, kInfoBtnY, kInfoBtnW, kInfoBtnH};
  }
  if (button == CaveButton::GridBack) {
    return {kSelectBackX, kSelectBackY, kSelectBackW, kSelectBackH};
  }
  return {kSelectXs[plateClimber(button)] - kSelectLabelW / 2, kSelectLabelY, kSelectLabelW, kSelectLabelH};
}

const Rect kNoteRect = {30, 28, 259, 185};

void drawSelectInfo(M5Canvas &canvas, const CaveScene &cave) {
  const Rect &note = kNoteRect;
  int index = cave.pick;
  drawLimeBox(canvas, note.x, note.y, note.w, note.h, limestone_fill);
  drawCaveClimber(canvas, index, infoClimberRect(cave.hop), cave.hop, cave.stage);
  int innerX = note.x + kLimeSlice;
  int innerW = note.w - 2 * kLimeSlice;
  int center = note.x + note.w / 2;
  drawCenteredText(canvas, innerX, 126, innerW, kCapPx, kSelectNames[index], 1, kName);
  drawCenteredText(canvas, innerX, 138, innerW, kCapPx, kSelectKinds[index], 1, kKindInk);
  int textY = drawFitLine(canvas, center, 154, innerW - 6, kSelectBlurbs[index][0], kPaper);
  drawFitLine(canvas, center, textY, innerW - 6, kSelectBlurbs[index][1], kPaper);
  drawLimeButton(canvas, caveButtonRect(CaveButton::NoteBack), limestone_fill, "BACK", kPaper, cave.down == CaveButton::NoteBack);
  drawLimeButton(canvas, caveButtonRect(CaveButton::NoteConfirm), limestone_confirm, "CONFIRM", kConfirmInk, cave.down == CaveButton::NoteConfirm);
}

void drawSelect(M5Canvas &canvas, const CaveScene &cave, bool note) {
  canvas.pushImage(0, 0, kScreenW, kScreenH, cave_select_bg);
  uint16_t shade = rgb565(28, 18, 8);
  for (int i = 0; i < 4; i++) {
    int x = kSelectXs[i];
    canvas.fillRectAlpha(x - 16, kSelectFeet - 4, 32, 4, 100, shade);
    canvas.fillRectAlpha(x - 10, kSelectFeet - 6, 20, 3, 70, shade);
    drawCaveClimber(canvas, i, caveClimberRect(i, cave.hop), cave.hop, cave.stage);
    drawLimeButton(canvas, caveButtonRect(plateOf(i)), limestone_fill, kSelectNames[i], kPaper, cave.down == plateOf(i));
  }
  drawLimeBox(canvas, kSelectTitleX, kSelectTitleY, kSelectTitleW, kSelectTitleH, limestone_fill);
  drawCenteredText(canvas, kSelectTitleX + kLimeSlice, kSelectTitleY + kLimeSlice, kSelectTitleW - 2 * kLimeSlice, kSelectTitleH - 2 * kLimeSlice, "CHOOSE CLIMBER", 1, kName);
  if (cave.canReturn) {
    drawLimeButton(canvas, caveButtonRect(CaveButton::GridBack), limestone_fill, "BACK", kPaper, cave.down == CaveButton::GridBack);
  }
  if (note) {
    canvas.fillRectAlpha(0, 0, kScreenW, kScreenH, 130, rgb565(0, 0, 0));
    drawSelectInfo(canvas, cave);
  }
}

bool clipInPlayfield(M5Canvas &canvas, const PlayScene &scene) {
  int32_t x, y, w, h;
  canvas.getClipRect(&x, &y, &w, &h);
  Rect clip = {x, y, w, h};
  // The bar covers y 0..32, including the top of the scene. A clip in that
  // band has to fall through and paint the bar again.
  bool belowBar = y >= kStatusH && y + h <= kButtonY;
  bool underPanel = scene.overlay.kind != kOverlayNone && !rectEmpty(clipRect(clip, kPanelRect));
  return belowBar && !underPanel;
}

// One row above today's line, under the energy gauge and clear of the bezel.
// "WEEK n/3" stays eight glyphs: a week has seven days and the target is one digit.
const int kWeekRowY = kButtonY - 2 * kGlyphPx;
const int kWeekTextX = 8;
const int kWeekLabelChars = 8;
const int kWeekMark = 6;
const int kWeekMarkGap = 3;
const int kWeekMarks = 7;

int weekMarksX() {
  return kWeekTextX + kWeekLabelChars * kGlyphPx + kShadowPx + 4;
}

Rect weekMarkRect(int day) {
  int y = kWeekRowY + (kGlyphPx - kWeekMark) / 2;
  return {weekMarksX() + day * (kWeekMark + kWeekMarkGap), y, kWeekMark, kWeekMark};
}

Rect weekRowRect() {
  Rect last = weekMarkRect(kWeekMarks - 1);
  return {kWeekTextX, kWeekRowY, last.x + last.w - kWeekTextX, kGlyphPx};
}

// pullRtc copies the RTC into these at most every 500ms, and the status bar
// reads that copy. The week line uses it too. A fresh todayYmd() would move
// on a clock jump before the bar does, and only the full redraw would show it.
extern int clockYear;
extern int clockMonth;
extern int clockDay;

int shownWeekYmd() {
  return packYmd(clockYear, clockMonth, clockDay);
}

void drawWeekLine(M5Canvas &canvas) {
  WeekClimb week = weekClimbCount(history, shownWeekYmd());
  char line[12];
  snprintf(line, sizeof(line), "WEEK %d/%d", week.count, kWeekClimbDays);
  drawPx(canvas, kWeekTextX, kWeekRowY, line, 1, kPaper);
  for (int day = 0; day < kWeekMarks; day++) {
    Rect mark = weekMarkRect(day);
    bool on = (week.days & (uint8_t)(1u << day)) != 0;
    canvas.fillRect(mark.x, mark.y, mark.w, mark.h, on ? kName : kTrack);
    canvas.drawRect(mark.x, mark.y, mark.w, mark.h, kPaper);
  }
}

// Another try at the same problem. Right of the week marks and the today line.
const Rect kSameRect = {252, 168, 60, 28};

// history.rope picks lastRope or lastBoulder. Unset is -1.
inline int sameProblemIndex(const History &h) {
  int index = h.rope ? (int)h.lastRope : (int)h.lastBoulder;
  if (index == kGradeUnset) {
    return -1;
  }
  return index;
}

void formatSameLabel(char *buf, size_t n, const History &h) {
  if (n == 0) {
    return;
  }
  buf[0] = '\0';
  int index = sameProblemIndex(h);
  if (index < 0) {
    return;
  }
  if (h.rope) {
    ropeName(index, buf, n);
  } else {
    boulderName(index, buf, n);
  }
}

// The newest attempts + sends climbs are today's. A skip is not a grade.
void formatTodayLine(char *buf, size_t n, int attempts, int sends, const History &h) {
  char grade[8] = "";
  int pending = attempts + sends;
  for (int row = 0; row < historyRows(h) && pending > 0 && grade[0] == 0; row++) {
    int session = historySessionAt(h, row);
    if (session < 0) {
      break;
    }
    const HistSession &s = h.sessions[session];
    for (int i = (int)s.kept - 1; i >= 0 && pending > 0 && grade[0] == 0; i--) {
      uint8_t climb = h.climbs[s.from + i];
      pending--;
      if (climbSkipped(climb)) {
        continue;
      }
      gradeName(climbIsRope(climb), climbIndex(climb), grade, sizeof(grade));
    }
  }
  if (grade[0]) {
    snprintf(buf, n, "%d ATT %d SEND %s", attempts, sends, grade);
  } else {
    snprintf(buf, n, "%d ATT %d SEND", attempts, sends);
  }
}

void drawPlay(M5Canvas &canvas, const PlayScene &scene) {
  canvas.pushImage(0, kSceneTop, kBgW, kBgH, scene.backdrop);
  if (scene.ambience.on) {
    drawAmbience(canvas, scene.who, scene.backdrop, scene.ambience.intoLoopMs);
  }
  if (scene.shadow.on) {
    drawShadow(canvas, scene.shadow, kCharacters[scene.who].shadowHalf);
  }
  drawBeam(canvas, scene.lamp, scene.actor);
  if (scene.actor.frame && meetsClip(canvas, actorRect(scene.actor))) {
    blitSprite(canvas, scene.actor.frame->pixels, scene.actor.x, scene.actor.y, scene.actor.flip);
  }
  // The gear goes on over the lamp.
  drawLamp(canvas, scene.lamp, scene.actor);
  drawGear(canvas, scene.actor, scene.gear);
  if (scene.dust.on) {
    drawDust(canvas, scene.dust, kCharacters[scene.who].shadowHalf);
  }
  if (scene.rain.on) {
    drawRain(canvas, scene.rain.intoLoopMs);
  }
  if (scene.heart.on) {
    drawHeart(canvas, scene.heart.x, scene.heart.y);
  }
  if (scene.confetti.on) {
    drawConfetti(canvas, scene.confetti.x, scene.confetti.feet, scene.confetti.sinceCheerMs);
  }
  if (scene.zzz.on) {
    drawZzz(canvas, scene.zzz.x, scene.zzz.y, scene.zzz.bob);
  }
  if (scene.sweat.on) {
    drawSweat(canvas, scene.sweat);
  }
  if (scene.bubble.on) {
    drawBubble(canvas, scene.bubble);
  }
  drawCall(canvas, scene.call);
  if (scene.pop.kind != kPopNone) {
    drawPop(canvas, scene.pop);
  }
  drawLevelUp(canvas, scene.who, scene.levelUp, gearRect(scene.actor, scene.gear));
  if (scene.undo.on) {
    drawChip(canvas, scene.who, scene.undo);
  }
  if (scene.energy.on) {
    drawEnergyGauge(canvas, scene.energy);
  }
  if (scene.overlay.kind == kOverlayNone) {
    drawWeekLine(canvas);
  }
  if (scene.overlay.kind == kOverlayNone && scene.todayLine[0]) {
    drawPx(canvas, 8, kButtonY - kGlyphPx, scene.todayLine, 1, kPaper);
  }
  if (scene.overlay.kind == kOverlayNone && scene.sameLabel[0]) {
    drawRockButton(canvas, scene.who, kSameRect.x, kSameRect.y, kSameRect.w, kSameRect.h, scene.sameLabel, scene.sameDown);
  }
  if (clipInPlayfield(canvas, scene)) {
    return;
  }
  const Overlay &panel = scene.overlay;
  if (panel.kind == kOverlayLog) {
    drawLogMenu(canvas, scene.who, panel.log);
  } else if (panel.kind == kOverlayGrade) {
    drawGrade(canvas, scene.who, panel.grade);
  } else if (panel.kind == kOverlayHistory) {
    drawHistory(canvas, scene.who, panel.history);
  } else if (panel.kind == kOverlayDetail) {
    drawDetail(canvas, scene.who, panel.detail);
  } else if (panel.kind == kOverlaySummary) {
    drawSummary(canvas, scene.who, panel.summary);
  } else if (panel.kind == kOverlayClock) {
    drawClock(canvas, scene.who, panel.clock);
  } else if (panel.kind == kOverlayStats) {
    drawStats(canvas, scene.who, panel.stats);
  } else if (panel.kind == kOverlayGame) {
    drawGame(canvas, scene.who, panel.game);
  } else if (panel.kind == kOverlayHang) {
    drawHang(canvas, scene.who, panel.hang);
  }
  // The reward is drawn under every sheet. On the hangboard it has to sit on
  // the panel, or the +5 from the training tap is covered.
  if (panel.kind == kOverlayHang && scene.pop.kind != kPopNone) {
    drawPop(canvas, scene.pop);
  }
  // After the sheet, so the clock line stays readable above it.
  const StatusBar &status = scene.status;
  drawStatus(canvas, kCharacters[scene.who], status.happiness, status.month, status.day, status.hour, status.minute);
  drawButtons(canvas, scene.who, scene.buttons.overlay, scene.buttons.pressed);
}

void drawScene(M5Canvas &canvas, const Scene &scene) {
  if (scene.screen == Screen::Play) {
    drawPlay(canvas, scene.play);
  } else {
    drawSelect(canvas, scene.cave, scene.screen == Screen::CaveNote);
  }
}

const int kMovedDamage = 2;
const int kBackdropDamage = 1;
const int kActorDamage = kMovedDamage;
const int kAmbienceDamage = kMovedDamage * kMotes;
const int kShadowDamage = kMovedDamage;
const int kDustDamage = kDustMotes;
const int kRainDamage = kMovedDamage * kRainDrops;
const int kHeartDamage = kMovedDamage;
const int kConfettiDamage = kConfettiDots;
const int kZzzDamage = kMovedDamage;
const int kLampDamage = 2 * kMovedDamage;
const int kCallDamage = kMovedDamage;
const int kPopDamage = kMovedDamage;
const int kChipDamage = 2;
const int kStatusDamage = 2;
const int kPanelDamage = kMovedDamage + sizeof(kClockSteppers) / sizeof(kClockSteppers[0]);
const int kButtonDamage = kMovedDamage;
const int kEnergyDamage = 1 + 2 * kMovedDamage;
const int kGameDamage = 1 + kRoundDamage;
const int kWeekDamage = 1;
const int kDamageCap = kBackdropDamage + kActorDamage + kAmbienceDamage + kShadowDamage + kDustDamage + kRainDamage
    + kHeartDamage + kConfettiDamage + kZzzDamage + kLampDamage + kCallDamage + kPopDamage + kChipDamage + kStatusDamage + kPanelDamage
    + kButtonDamage + kEnergyDamage + kGameDamage + kGrowthDamage + kWeekDamage;

struct Damage {
  Rect rects[kDamageCap];
  int count;
};

void addDamage(Damage &damage, Rect r) {
  r = clipRect(r, kWholeScreen);
  if (rectEmpty(r)) {
    return;
  }
  for (int i = 0; i < damage.count;) {
    if (!rectEmpty(clipRect(damage.rects[i], r))) {
      r = unionRect(r, damage.rects[i]);
      damage.rects[i] = damage.rects[--damage.count];
      i = 0;
    } else {
      i++;
    }
  }
  if (damage.count == kDamageCap) {
    for (int i = 0; i < damage.count; i++) {
      r = unionRect(r, damage.rects[i]);
    }
    damage.count = 0;
  }
  damage.rects[damage.count++] = r;
}

void addSceneDamage(Damage &damage, const PlayScene &scene, const Rect &r) {
  Rect seen = clipRect(r, kSceneRect);
  if (scene.overlay.kind == kOverlayNone) {
    addDamage(damage, seen);
    return;
  }
  addDamage(damage, clipRect(seen, {0, kSceneTop, kScreenW, kPanelY - kSceneTop}));
  addDamage(damage, clipRect(seen, {0, kPanelY + kPanelH, kScreenW, kButtonY - kPanelY - kPanelH}));
  addDamage(damage, clipRect(seen, {0, kPanelY, kPanelX, kPanelH}));
  addDamage(damage, clipRect(seen, {kPanelX + kPanelW, kPanelY, kScreenW - kPanelX - kPanelW, kPanelH}));
}

void addMoved(Damage &damage, const PlayScene &scene, const Rect &was, const Rect &now) {
  addSceneDamage(damage, scene, was);
  addSceneDamage(damage, scene, now);
}

bool sameActor(const Actor &a, const Actor &b) {
  return a.frame == b.frame && a.x == b.x && a.y == b.y && a.flip == b.flip;
}

bool sameStatus(const StatusBar &a, const StatusBar &b) {
  return a.happiness == b.happiness && a.month == b.month && a.day == b.day && a.hour == b.hour && a.minute == b.minute;
}

void addLogDamage(Damage &damage, const LogSheet &was, const LogSheet &now) {
  if (was.gained != now.gained || was.scroll != now.scroll) {
    addDamage(damage, kPanelRect);
    return;
  }
  if (was.down != now.down) {
    addDamage(damage, logTileRect(was.down, now.scroll));
    addDamage(damage, logTileRect(now.down, now.scroll));
  }
}

void addSummaryDamage(Damage &damage, const SummarySheet &was, const SummarySheet &now) {
  const Summary &s = was.session;
  const Summary &t = now.session;
  if (was.gained != now.gained
      || s.attempts != t.attempts || s.sends != t.sends || s.warm != t.warm || s.train != t.train
      || s.endure != t.endure || s.rest != t.rest) {
    addDamage(damage, kPanelRect);
    return;
  }
  if (was.pressed != now.pressed || was.confirm != now.confirm) {
    addDamage(damage, summaryFootRect());
  }
  if (was.confirm != now.confirm) {
    addDamage(damage, summaryAskRect());
  }
  if (was.backDown != now.backDown) {
    addDamage(damage, backChipRect());
  }
  if (was.outdoor != now.outdoor) {
    addDamage(damage, summaryPlaceRect());
  }
  if (!sameWhen(was.when, now.when)) {
    addDamage(damage, summaryDateRect());
  }
}

void addClockDamage(Damage &damage, const ClockSheet &was, const ClockSheet &now) {
  if (was.down != now.down) {
    addDamage(damage, clockControlRect(was.down));
    addDamage(damage, clockControlRect(now.down));
  }
  if (was.neverSet != now.neverSet) {
    addDamage(damage, clockControlRect(ClockControl::Cancel));
  }
  const When &a = was.when;
  const When &b = now.when;
  if (a.hour != b.hour) {
    addDamage(damage, clockValueRect(ClockField::Hour));
    addDamage(damage, clockValueRect(ClockField::AmPm));
  }
  if (a.minute != b.minute) {
    addDamage(damage, clockValueRect(ClockField::Minute));
  }
  if (a.month != b.month) {
    addDamage(damage, clockValueRect(ClockField::Month));
  }
  if (a.day != b.day) {
    addDamage(damage, clockValueRect(ClockField::Day));
  }
  if (a.year != b.year) {
    addDamage(damage, clockValueRect(ClockField::Year));
  }
}

void addStatsDamage(Damage &damage, const StatsSheet &was, const StatsSheet &now) {
  if (!sameStatsBoard(was.board, now.board)) {
    addDamage(damage, kPanelRect);
    return;
  }
  if (was.backDown != now.backDown) {
    addDamage(damage, backChipRect());
  }
}

void addGameDamage(Damage &damage, const GameSheet &was, const GameSheet &now) {
  if (was.backDown != now.backDown) {
    addDamage(damage, backChipRect());
  }
  gameDamage(was, now, [&](const Rect &r) { addDamage(damage, r); });
}

void addHangDamage(Damage &damage, const HangSheet &was, const HangSheet &now) {
  HangInk oldInk = hangInkAt(was.seconds);
  HangInk newInk = hangInkAt(now.seconds);
  if (was.hang != now.hang) {
    addDamage(damage, hangWithShadow(oldInk.phase));
    addDamage(damage, hangWithShadow(newInk.phase));
  }
  if (was.seconds != now.seconds) {
    addDamage(damage, hangWithShadow(oldInk.digits));
    addDamage(damage, hangWithShadow(newInk.digits));
  }
  if (was.backDown != now.backDown) {
    addDamage(damage, backChipRect());
  }
}

void addPanelDamage(Damage &damage, const Overlay &was, const Overlay &now) {
  if (was.kind != now.kind) {
    addDamage(damage, kPanelRect);
  } else if (now.kind == kOverlayLog) {
    addLogDamage(damage, was.log, now.log);
  } else if (now.kind == kOverlaySummary) {
    addSummaryDamage(damage, was.summary, now.summary);
  } else if (now.kind == kOverlayClock) {
    addClockDamage(damage, was.clock, now.clock);
  } else if (now.kind == kOverlayStats) {
    addStatsDamage(damage, was.stats, now.stats);
  } else if (now.kind == kOverlayGame) {
    addGameDamage(damage, was.game, now.game);
  } else if (now.kind == kOverlayGrade) {
    if (!sameGradeSheet(was.grade, now.grade)) {
      addDamage(damage, kPanelRect);
    }
  } else if (now.kind == kOverlayHistory) {
    if (memcmp(&was.history, &now.history, sizeof(was.history)) != 0) {
      addDamage(damage, kPanelRect);
    }
  } else if (now.kind == kOverlayDetail) {
    if (memcmp(&was.detail, &now.detail, sizeof(was.detail)) != 0) {
      addDamage(damage, kPanelRect);
    }
  } else if (now.kind == kOverlayHang) {
    addHangDamage(damage, was.hang, now.hang);
  }
}

// A climber on the cave and its gear, which can reach past its frame.
void addCaveClimber(Damage &damage, int index, const Rect &at, bool hop, int stage) {
  addDamage(damage, at);
  addDamage(damage, caveGearRect(caveClimber(index, at, hop), gearFor(index, stage)));
}

void addCaveDamage(Damage &damage, const CaveScene &was, const CaveScene &now, bool note) {
  if (was.pick != now.pick || was.canReturn != now.canReturn || was.stage != now.stage) {
    addDamage(damage, kWholeScreen);
    return;
  }
  if (was.hop != now.hop) {
    for (int i = 0; i < 4; i++) {
      addCaveClimber(damage, i, caveClimberRect(i, was.hop), was.hop, now.stage);
      addCaveClimber(damage, i, caveClimberRect(i, now.hop), now.hop, now.stage);
    }
    if (note) {
      addCaveClimber(damage, now.pick, infoClimberRect(was.hop), was.hop, now.stage);
      addCaveClimber(damage, now.pick, infoClimberRect(now.hop), now.hop, now.stage);
    }
  }
  if (was.down != now.down) {
    addDamage(damage, caveButtonRect(was.down));
    addDamage(damage, caveButtonRect(now.down));
  }
}

void addEnergyDamage(Damage &damage, const PlayScene &was, const PlayScene &now) {
  if (!sameSweat(was.sweat, now.sweat)) {
    addMoved(damage, now, sweatRect(was.sweat), sweatRect(now.sweat));
  }
  if (!sameBubble(was.bubble, now.bubble)) {
    addMoved(damage, now, bubbleRect(was.bubble), bubbleRect(now.bubble));
  }
  if (!sameGauge(was.energy, now.energy)) {
    addSceneDamage(damage, now, kEnergyRect);
  }
}

Rect todayLineRect(const char *text) {
  int chars = text ? (int)strlen(text) : 0;
  if (chars <= 0) {
    return kNoRect;
  }
  return {8, kButtonY - kGlyphPx, chars * kGlyphPx + kShadowPx, kGlyphPx};
}

void addWeekDamage(Damage &damage, const PlayScene &was, const PlayScene &now);

// The level is not a PlayScene field. A change of color has to reach the
// panel on the partial build, the same way the week row does.
void addBatteryDamage(Damage &damage) {
  static int shown = -1;
  int mood = moodFromHappiness(M5.Power.getBatteryLevel());
  if (shown == mood) {
    return;
  }
  shown = mood;
  addDamage(damage, batteryMarkRect());
}

void addPlayDamage(Damage &damage, const PlayScene &was, const PlayScene &now) {
  if (was.who != now.who) {
    addDamage(damage, kWholeScreen);
  } else {
    if (was.backdrop != now.backdrop) {
      addSceneDamage(damage, now, kSceneRect);
    }
    if (!sameActor(was.actor, now.actor)) {
      addMoved(damage, now, actorRect(was.actor), actorRect(now.actor));
    }
    if (!sameAmbience(was.ambience, now.ambience)) {
      const Ambience &place = kCharacters[now.who].ambience;
      for (int i = 0; i < place.marks; i++) {
        Mark before = ambienceMark(place, was.ambience, i);
        Mark after = ambienceMark(place, now.ambience, i);
        if (!sameMark(before, after)) {
          addMoved(damage, now, shownMarkRect(before, markSky(place, was.backdrop)), shownMarkRect(after, markSky(place, now.backdrop)));
        }
      }
    }
    if (!sameShadow(was.shadow, now.shadow)) {
      int halfW = kCharacters[now.who].shadowHalf;
      addMoved(damage, now, shadowRect(was.shadow, halfW), shadowRect(now.shadow, halfW));
    }
    if (!sameDust(was.dust, now.dust)) {
      Rect motes[kDustMotes];
      dustRects(was.dust, now.dust, kCharacters[now.who].shadowHalf, motes);
      for (int i = 0; i < kDustMotes; i++) {
        addSceneDamage(damage, now, motes[i]);
      }
    }
    if (!sameRain(was.rain, now.rain)) {
      for (int i = 0; i < kRainDrops; i++) {
        addMoved(damage, now, dropRect(was.rain, i), dropRect(now.rain, i));
      }
    }
    if (!sameHeart(was.heart, now.heart)) {
      addMoved(damage, now, heartRect(was.heart), heartRect(now.heart));
    }
    if (!sameConfetti(was.confetti, now.confetti)) {
      Rect dots[kConfettiDots];
      confettiRects(was.confetti, now.confetti, dots);
      for (int i = 0; i < kConfettiDots; i++) {
        addSceneDamage(damage, now, dots[i]);
      }
    }
    if (!sameZzz(was.zzz, now.zzz)) {
      addMoved(damage, now, zzzRect(was.zzz), zzzRect(now.zzz));
    }
    addEnergyDamage(damage, was, now);
    if (was.lamp.on != now.lamp.on || (now.lamp.on && !sameActor(was.actor, now.actor))) {
      addMoved(damage, now, lampRect(was.lamp, was.actor), lampRect(now.lamp, now.actor));
      addMoved(damage, now, beamRect(was.lamp, was.actor), beamRect(now.lamp, now.actor));
    }
    if (!sameCall(was.call, now.call)) {
      addMoved(damage, now, callRect(was.call), callRect(now.call));
    }
    if (!samePop(was.pop, now.pop)) {
      addMoved(damage, now, popRect(was.pop), popRect(now.pop));
      // addSceneDamage drops the panel's interior. The reward is drawn there
      // on the hangboard, so that part has to be damaged on its own.
      if (was.overlay.kind == kOverlayHang || now.overlay.kind == kOverlayHang) {
        addDamage(damage, popRect(was.pop));
        addDamage(damage, popRect(now.pop));
      }
    }
    // Static, like paint()'s Damage, to keep it off the loop task's stack.
    static Rect grown[kGrowthDamage];
    int grownCount = growthRects(was.actor, was.gear, was.levelUp, now.actor, now.gear, now.levelUp, grown);
    for (int i = 0; i < grownCount; i++) {
      addSceneDamage(damage, now, grown[i]);
    }
    if (!sameChip(was.undo, now.undo)) {
      bool lineOnly = was.undo.on && now.undo.on && was.undo.pressed == now.undo.pressed;
      addSceneDamage(damage, now, lineOnly ? undoLineRect(was.undo.lineRemainingPx, now.undo.lineRemainingPx) : kUndoRect);
    }
    // Line 2 follows the clock minute, which sameStatus already damages, and
    // the open session's start, which is not a PlayScene field. The year is
    // not on the bar either, so compare the line that will be drawn.
    static char shownWhen[24];
    char nextWhen[24];
    memset(nextWhen, 0, sizeof(nextWhen));
    formatStatusLine(nextWhen, sizeof(nextWhen), now.status.month, now.status.day, now.status.hour, now.status.minute);
    bool whenChanged = strcmp(shownWhen, nextWhen) != 0;
    if (whenChanged) {
      memcpy(shownWhen, nextWhen, sizeof(shownWhen));
    }
    if (was.status.happiness != now.status.happiness) {
      addDamage(damage, kStatusRect);
    } else if (!sameStatus(was.status, now.status) || whenChanged) {
      addDamage(damage, statusWhenRect(kCharacters[now.who]));
    }
    addPanelDamage(damage, was.overlay, now.overlay);
    if (was.buttons.overlay != now.buttons.overlay) {
      addDamage(damage, kButtonRect);
    } else if (was.buttons.pressed != now.buttons.pressed) {
      addDamage(damage, buttonRect(was.buttons.pressed));
      addDamage(damage, buttonRect(now.buttons.pressed));
    }
    if (strcmp(was.todayLine, now.todayLine) != 0 || was.overlay.kind != now.overlay.kind) {
      addSceneDamage(damage, now, todayLineRect(was.todayLine));
      addSceneDamage(damage, now, todayLineRect(now.todayLine));
    }
    if (strcmp(was.sameLabel, now.sameLabel) != 0 || was.sameDown != now.sameDown || was.overlay.kind != now.overlay.kind) {
      addSceneDamage(damage, now, kSameRect);
    }
  }
  addBatteryDamage(damage);
  addWeekDamage(damage, was, now);
}

// The row is not a PlayScene field. The date and the session starts are what
// change the glyphs, and a sheet has to reveal the row again when it closes.
void addWeekDamage(Damage &damage, const PlayScene &was, const PlayScene &now) {
  WeekClimb week = weekClimbCount(history, shownWeekYmd());
  int key = (week.count << 8) | week.days;
  static int lastKey = -1;
  if (lastKey != key || was.overlay.kind != now.overlay.kind) {
    addSceneDamage(damage, now, weekRowRect());
  }
  lastKey = key;
}

void sceneDamage(const Scene &was, const Scene &now, Damage &damage) {
  damage.count = 0;
  if (was.screen != now.screen) {
    addDamage(damage, kWholeScreen);
  } else if (now.screen == Screen::Play) {
    addPlayDamage(damage, was.play, now.play);
  } else {
    addCaveDamage(damage, was.cave, now.cave, now.screen == Screen::CaveNote);
  }
#ifdef CLIMB_BUDDY_FULL_REDRAW
  // Every frame, even one with no damage, so a change the partial build forgot
  // to damage still reaches this build's screen and the comparison sees it.
  damage.rects[0] = kWholeScreen;
  damage.count = 1;
#endif
}

void showScene(M5Canvas &canvas, const Scene &scene, const Damage &damage) {
  for (int i = 0; i < damage.count; i++) {
    const Rect &r = damage.rects[i];
    canvas.setClipRect(r.x, r.y, r.w, r.h);
    drawScene(canvas, scene);
  }
  canvas.clearClipRect();
  if (damage.count == 0) {
    return;
  }
  M5.Display.startWrite();
  for (int i = 0; i < damage.count; i++) {
    const Rect &r = damage.rects[i];
    M5.Display.setClipRect(r.x, r.y, r.w, r.h);
    canvas.pushSprite(0, 0);
    tracePushed(r.w * r.h);
  }
  M5.Display.clearClipRect();
  M5.Display.endWrite();
}
