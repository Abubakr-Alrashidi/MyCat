// SPDX-License-Identifier: MIT
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <windowsx.h>
#include <gdiplus.h>
#include <mmdeviceapi.h>
// Only the first method of the Windows audio meter interface is needed.
// The device supplies an output level for the headphones animation.
struct PeakMeter : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetPeakValue(float *) = 0;
};
const GUID peakId = {0xc02216f6, 0x8c67, 0x4b5b, {0x9d, 0, 0xd0, 8, 0xe7, 0x3e, 0, 0x64}};
#include <xinput.h>
#include <algorithm>
#include <vector>
#include <string>
#include <cmath>
#include <cstdio>
using namespace Gdiplus;
using namespace std;
using U = unsigned;
using T = ULONGLONG;
constexpr U ink = 0x22202b, white = 0xfff9ef, gold = 0xffce60, pink = 0xff969f;
bool english = false;
const wchar_t *tr(const wchar_t *ar, const wchar_t *en) {
  return english ? en : ar;
}
// Resolve localized labels at draw time so a language change needs no restart.
struct Text {
  const wchar_t *ar, *en;
  operator const wchar_t *() const { return tr(ar, en); }
};
struct Coat {
  Text name;
  U fur, mark, eye;
  int pattern;
};
Coat coats[] = {{Text{L"سمسم", L"Sesame"}, 0x252430, white, gold, 1},
                {Text{L"مشمش", L"Apricot"}, 0xffb461, 0xc4693d, 0x80d4b9, 2},
                {Text{L"لوز", L"Almond"}, white, 0xf19952, 0x98d4fc, 3},
                {Text{L"فحم", L"Charcoal"}, 0x191923, 0x191923, gold, 0},
                {Text{L"ثلج", L"Snow"}, 0xfffdfa, white, 0x94d9fc, 0},
                {Text{L"موكا", L"Mocha"}, 0xe9c9a6, 0x634643, 0x80d5ff, 4},
                {Text{L"غيمة", L"Cloud"}, 0x878ca0, white, 0xbfe679, 1},
                {Text{L"توفي", L"Toffee"}, 0xb88666, 0x614335, gold, 2},
                {Text{L"عسل", L"Honey"}, 0xffb357, white, 0xabc978, 1},
                {Text{L"فضة", L"Silver"}, 0xd6d7da, 0x9899ab, 0x8accfe, 2},
                {Text{L"بندق", L"Hazelnut"}, 0x403236, 0xe89749, 0x9bdd96, 3},
                {Text{L"كريمة", L"Cream"}, 0xffe2b1, white, 0xbcda83, 1},
                {Text{L"فراولة", L"Berry"}, 0xffabbb, white, 0xbaebf2, 1},
                {Text{L"ليل", L"Midnight"}, 0x343355, 0x847ac8, 0xa3f1db, 2},
                {Text{L"سحاب", L"Mist"}, white, 0x818aa2, gold, 3},
                {Text{L"زعفران", L"Saffron"}, 0xffd68e, 0xd16a39, 0x9ae6fa, 4},
                {Text{L"فستق", L"Pistachio"}, 0x94d5b4, white, gold, 1},
                {Text{L"قرفة", L"Cinnamon"}, 0x864c37, 0xffdfba, 0x9ad4ed, 1},
                {Text{L"لافندر", L"Lavender"}, 0xc9a7f2, 0x946ac3, gold, 2},
                {Text{L"باندا", L"Panda"}, white, ink, gold, 4}};
U themes[][3] = {
    {0x343143, 0xfffaf0, 0xffb458}, {0x312f43, 0x585571, 0xb99bff}, {0x924966, 0xffdae6, 0xff89ab},
    {0x215956, 0xcdf7df, 0x64d6ba}, {0x314961, 0xd5e6ff, 0x6ea8fe}, {0x754526, 0xffe7bc, 0xff9f53},
    {0x306190, 0xe0f6ff, 0x7cc9fc}, {0x303457, 0xb8b7ec, 0xfbc8a1}, {0x775367, 0xffeff2, 0xffadc2},
    {0x225042, 0xc3e6ab, 0xffd987}, {0x594284, 0xe9dcff, 0x81e9d0}, {0x422838, 0xf3bb79, 0xf48c68},
    {0x292239, 0xdbcde4, 0xeeb473}, {0x213831, 0xe3ecd2, 0xf2b661}, {0x483238, 0xffede1, 0xf28689},
    {0x1c2132, 0x363852, 0x7affdf}, {0x193042, 0xd8f4fa, 0x74afe1}, {0x47314b, 0xf7d0eb, 0xc594fb},
    {0x323142, 0xfdf2bd, 0xfeb146}, {0x422f2a, 0xf7e8d8, 0xc6997b}, {0x21212b, 0x464654, 0xf25d62},
    {0x213048, 0x444676, 0xe39ae6}, {0x20352a, 0x457156, 0xfde095}, {0x242125, 0xe6e4e1, 0xf48134}};
struct Dot {
  BYTE x, y, r, unused;
  U color;
};
// The INI profile and exported looks contain binary fields. Keep the legacy
// layout intact so earlier files can be read before applying new defaults.
struct LegacyLook {
  int count = 0;
  Dot dots[512] = {};
  int coat = 0, suit = 0, theme = 0;
  // Old settings used a 32-bit little-endian pattern in this same space.
  BYTE pattern = 1, animal = 0, padding[2] = {};
  U fur = 0x252430, mark = white, eye = gold, ear = 0xc17a88, paw = white;
};
static_assert(sizeof(LegacyLook) == 4136);
constexpr U automatic = 0xffffffff;
// An automatic color inherits from the active coat. Explicit overrides survive
// changes to related parts until a different preset resets the palette.
struct Look : LegacyLook {
  U chest = automatic, tail = automatic, feet = automatic, nose = automatic, body = automatic;
  void resetColors() { chest = tail = feet = nose = body = automatic; }
};
U tone(U v, U fallback) {
  return v == automatic ? fallback : v;
}
template <typename L> struct Profile {
  L l;
  int size = 300, alpha = 255, sleep = 60, sound = 0, volume = 28, phones = 1, eco = 1, game = 1,
      random = 0, locked = 0, x = 0, y = 0;
};
using Settings = Profile<Look>;
Settings s;
#include "shapes.hpp"
#include "forelegs.hpp"
#include "portraits.hpp"
struct Paw {
  float x, y;
  bool operator==(const Paw &) const = default;
};
// All visible animation state is compared against the previous frame. Include
// new animated values here so changes trigger a repaint.
struct Frame {
  Paw hands[2]{};
  float pressure[2]{}, headTurn = 0, lean = 0, sink = 0;
  bool animated = false;
  int reachSide = 0;
  float mx = 0, my = 0;
  bool tracking = false;
  float dx, dy, bob, tail, lookDown, bounce, roll, rest, pat, flick, blink, breath;
  int key, second, mouse, pet, sleep, closed, music, pad, lift;
  bool upset, spectacles;
  int studySeconds;
  bool notice;
  unsigned phase;
  bool operator==(const Frame &) const = default;
};
HWND win, panel;
void refreshPanel() {
  if (panel)
    InvalidateRect(panel, nullptr, FALSE);
}
NOTIFYICONDATA tray = {sizeof(tray)};
bool painting;
U brushColor = 0xec8866;
int radius = 7;
bool green, excludeCapture, paused, drag, moved;
T mouseEnd, petEnd, musicEnd, padEnd;
int key, mouse, pad;
POINT start, anchor;
void coat(int i) {
  auto &l = s.l;
  // A coat is a palette, not a species reset.
  auto c = coats[i];
  l.coat = i;
  l.pattern = c.pattern;
  l.fur = c.fur;
  l.mark = c.mark;
  l.eye = c.eye;
  l.paw = c.pattern == 1 || c.pattern == 4 ? c.mark : c.fur;
  l.ear = 0xe99396;
}
const Text animals[] = {Text{L"قط", L"Cat"},
                        Text{L"كلب", L"Dog"},
                        Text{L"ثعلب", L"Fox"},
                        Text{L"باندا", L"Panda"},
                        Text{L"أرنب", L"Rabbit"},
                        Text{L"دب", L"Bear"},
                        Text{L"راكون", L"Raccoon"},
                        Text{L"كوالا", L"Koala"},
                        Text{L"نمر", L"Tiger"},
                        Text{L"هامستر", L"Hamster"},
                        Text{L"مدار", L"Orbit"},
                        Text{L"دورو", L"Doro"},
                        Text{L"البروفيسور", L"Professor"},
                        Text{L"كيارو", L"Kyaru"},
                        Text{L"رين", L"Rin"},
                        Text{L"الطيار", L"Pilot"}};
// The species index also identifies the saved animal. Append new species
// without changing existing indices, then update validation and the picker.
void species(int i) {
  static const U palette[][5] = {{0x252430, white, gold, 0xc17a88, white},
                                 {0xdca170, 0xfff0df, 0xf4d47b, 0xaf785a, 0xe8b180},
                                 {0xe8793c, 0xfff1e6, 0xf7d573, 0xff9c58, 0x402d3d},
                                 {white, ink, 0xb1a4a0, ink, ink},
                                 {0xf7e4df, 0xfff4e8, 0xf4d37f, 0xf2b1b6, 0xfff4ed},
                                 {0x98634f, 0xf3c8a6, 0xefcf72, 0x805641, 0xb37f60},
                                 {0x9496a6, 0x363341, 0x92c1b0, ink, ink},
                                 {0x94899f, 0xd6c4cb, 0xf5d477, 0xf8eadf, 0xa79db2},
                                 {0xee8e3d, 0x704638, 0xf7dc76, 0xedbd8e, 0xffbc7c},
                                 {0xf3c186, white, 0x614335, 0xfaaba4, 0xffdeb8},
                                 {0xc78c5f, 0x4a3636, 0x9fa471, 0xd6968d, 0xfffaef},
                                 {0xffb2ce, 0xd36893, 0xab85d4, 0xedadc8, 0xfffdfb},
                                 {0xc7bfce, 0x736b82, 0x262131, 0x807388, 0xc2bbcd},
                                 {0x706879, 0x403949, 0x819971, 0xe899a6, 0xfff5e9},
                                 {0x8d5363, 0x432335, 0xc32445, 0xf2bd9e, 0xfff8ed},
                                 {0xc2bacf, 0x645b73, 0xfcd679, 0xffb699, 0xdad2e1}};
  auto &l = s.l;
  l.resetColors();
  auto c = palette[i];
  l.padding[0] = l.padding[1] = 0;
  l.animal = i;
  l.count = 0;
  l.coat = i ? -1 : 0;
  l.pattern = (i == 8 || i == 10) ? 2 : (i <= 2 || i == 9 ? 1 : 0);
  if (i == 11)
    l.body = 0xfffcfa;
  if (i == 13)
    l.body = 0x334065;
  if (i == 14)
    l.body = 0xf98377;
  if (original(i))
    l.suit = 0;
  l.fur = c[0];
  l.mark = c[1];
  l.eye = c[2];
  l.ear = c[3];
  l.paw = c[4];
}
Color col(U c) {
  return Color(0xff000000 | c);
}

// Set 1 scan codes. Bit 8 denotes E0. Pause has a dedicated ID.
struct Keycap {
  int code;
  float u, row, width, height;
  const wchar_t *label;
  float x() const { return 55 + u * 12.8f; }
  float y() const { return 239 + row * 12 + (row ? 3 : 0); }
  float w() const { return width * 12.8f - 1.35f; }
  float h() const { return height * 12 - 1.35f; }
};
constexpr Keycap layout[] = {{1, 0, 0, 1, 1, L"Esc"},       {59, 2, 0, 1, 1, L"F1"},
                             {60, 3, 0, 1, 1, L"F2"},       {61, 4, 0, 1, 1, L"F3"},
                             {62, 5, 0, 1, 1, L"F4"},       {63, 6.5, 0, 1, 1, L"F5"},
                             {64, 7.5, 0, 1, 1, L"F6"},     {65, 8.5, 0, 1, 1, L"F7"},
                             {66, 9.5, 0, 1, 1, L"F8"},     {67, 11, 0, 1, 1, L"F9"},
                             {68, 12, 0, 1, 1, L"F10"},     {87, 13, 0, 1, 1, L"F11"},
                             {88, 14, 0, 1, 1, L"F12"},     {41, 0, 1, 1, 1, L"`"},
                             {2, 1, 1, 1, 1, L"1"},         {3, 2, 1, 1, 1, L"2"},
                             {4, 3, 1, 1, 1, L"3"},         {5, 4, 1, 1, 1, L"4"},
                             {6, 5, 1, 1, 1, L"5"},         {7, 6, 1, 1, 1, L"6"},
                             {8, 7, 1, 1, 1, L"7"},         {9, 8, 1, 1, 1, L"8"},
                             {10, 9, 1, 1, 1, L"9"},        {11, 10, 1, 1, 1, L"0"},
                             {12, 11, 1, 1, 1, L"-"},       {13, 12, 1, 1, 1, L"="},
                             {14, 13, 1, 2, 1, L"←"},       {15, 0, 2, 1.5, 1, L"Tab"},
                             {16, 1.5, 2, 1, 1, L"Q"},      {17, 2.5, 2, 1, 1, L"W"},
                             {18, 3.5, 2, 1, 1, L"E"},      {19, 4.5, 2, 1, 1, L"R"},
                             {20, 5.5, 2, 1, 1, L"T"},      {21, 6.5, 2, 1, 1, L"Y"},
                             {22, 7.5, 2, 1, 1, L"U"},      {23, 8.5, 2, 1, 1, L"I"},
                             {24, 9.5, 2, 1, 1, L"O"},      {25, 10.5, 2, 1, 1, L"P"},
                             {26, 11.5, 2, 1, 1, L"["},     {27, 12.5, 2, 1, 1, L"]"},
                             {43, 13.5, 2, 1.5, 1, L"\\"},  {58, 0, 3, 1.75, 1, L"Caps"},
                             {30, 1.75, 3, 1, 1, L"A"},     {31, 2.75, 3, 1, 1, L"S"},
                             {32, 3.75, 3, 1, 1, L"D"},     {33, 4.75, 3, 1, 1, L"F"},
                             {34, 5.75, 3, 1, 1, L"G"},     {35, 6.75, 3, 1, 1, L"H"},
                             {36, 7.75, 3, 1, 1, L"J"},     {37, 8.75, 3, 1, 1, L"K"},
                             {38, 9.75, 3, 1, 1, L"L"},     {39, 10.75, 3, 1, 1, L";"},
                             {40, 11.75, 3, 1, 1, L"'"},    {28, 12.75, 3, 2.25, 1, L"Enter"},
                             {42, 0, 4, 2.25, 1, L"Shift"}, {44, 2.25, 4, 1, 1, L"Z"},
                             {45, 3.25, 4, 1, 1, L"X"},     {46, 4.25, 4, 1, 1, L"C"},
                             {47, 5.25, 4, 1, 1, L"V"},     {48, 6.25, 4, 1, 1, L"B"},
                             {49, 7.25, 4, 1, 1, L"N"},     {50, 8.25, 4, 1, 1, L"M"},
                             {51, 9.25, 4, 1, 1, L","},     {52, 10.25, 4, 1, 1, L"."},
                             {53, 11.25, 4, 1, 1, L"/"},    {54, 12.25, 4, 2.75, 1, L"Shift"},
                             {29, 0, 5, 1.25, 1, L"Ctrl"},  {347, 1.25, 5, 1.25, 1, L"Win"},
                             {56, 2.5, 5, 1.25, 1, L"Alt"}, {57, 3.75, 5, 6.25, 1, L""},
                             {312, 10, 5, 1.25, 1, L"Alt"}, {348, 11.25, 5, 1.25, 1, L"Win"},
                             {349, 12.5, 5, 1.25, 1, L"≡"}, {285, 13.75, 5, 1.25, 1, L"Ctrl"},
                             {311, 15.5, 0, 1, 1, L"Prt"},  {70, 16.5, 0, 1, 1, L"Scr"},
                             {513, 17.5, 0, 1, 1, L"Pau"},  {338, 15.5, 1, 1, 1, L"Ins"},
                             {327, 16.5, 1, 1, 1, L"Hm"},   {329, 17.5, 1, 1, 1, L"Pg↑"},
                             {339, 15.5, 2, 1, 1, L"Del"},  {335, 16.5, 2, 1, 1, L"End"},
                             {337, 17.5, 2, 1, 1, L"Pg↓"},  {328, 16.5, 4, 1, 1, L"↑"},
                             {331, 15.5, 5, 1, 1, L"←"},    {336, 16.5, 5, 1, 1, L"↓"},
                             {333, 17.5, 5, 1, 1, L"→"},    {69, 19, 1, 1, 1, L"Num"},
                             {309, 20, 1, 1, 1, L"/"},      {55, 21, 1, 1, 1, L"*"},
                             {74, 22, 1, 1, 1, L"-"},       {71, 19, 2, 1, 1, L"7"},
                             {72, 20, 2, 1, 1, L"8"},       {73, 21, 2, 1, 1, L"9"},
                             {78, 22, 2, 1, 2, L"+"},       {75, 19, 3, 1, 1, L"4"},
                             {76, 20, 3, 1, 1, L"5"},       {77, 21, 3, 1, 1, L"6"},
                             {79, 19, 4, 1, 1, L"1"},       {80, 20, 4, 1, 1, L"2"},
                             {81, 21, 4, 1, 1, L"3"},       {284, 22, 4, 1, 2, L"↵"},
                             {82, 19, 5, 2, 1, L"0"},       {83, 21, 5, 1, 1, L"."}};
constexpr int keyCount = sizeof(layout) / sizeof(layout[0]);
static_assert(keyCount == 104);
// Return a one-based keycap index. Zero means no supported key. Extended
// scan codes distinguish the navigation cluster from the numeric keypad.
int keyPosition(const RAWKEYBOARD &event) {
  if (event.VKey == 255)
    return 0;
  int code = event.MakeCode | ((event.Flags & RI_KEY_E0) ? 256 : 0);
  if (event.VKey == VK_PAUSE || event.VKey == VK_CANCEL)
    code = 513;
  else if (event.VKey == VK_NUMLOCK)
    code = 69;
  else if (event.VKey == VK_SNAPSHOT)
    code = 311;
  else if (event.Flags & RI_KEY_E1)
    return 0;
  for (int i = 0; i < keyCount; i++)
    if (layout[i].code == code)
      return i + 1;
  return 0;
}
// Check the scan-code round trip and ensure the key rectangles do not overlap.
bool testLayout() {
  for (int i = 0; i < keyCount; i++) {
    const auto &k = layout[i];
    RAWKEYBOARD r = {};
    r.MakeCode = k.code & 255;
    r.Flags = k.code & 256 ? RI_KEY_E0 : 0;
    if (k.code == 513) {
      r.Flags = RI_KEY_E1;
      r.VKey = VK_PAUSE;
      r.MakeCode = 69;
    }
    if (keyPosition(r) != i + 1 || k.x() + k.w() > 350 || k.y() + k.h() > 314)
      return false;
    for (int j = 0; j < i; j++) {
      const auto &a = layout[j];
      if (k.x() < a.x() + a.w() && a.x() < k.x() + k.w() && k.y() < a.y() + a.h() &&
          a.y() < k.y() + k.h())
        return false;
    }
  }
  RAWKEYBOARD r = {};
  r.MakeCode = 69;
  r.VKey = VK_NUMLOCK;
  r.Flags = RI_KEY_E0;
  return keyPosition(r) == 88;
}
// Rotate around the center of the cached board. Keep scan codes in their
// original physical layout and share one transform for highlights and paws.
constexpr float boardX = 47, boardY = 231, boardW = 310, boardH = 88;
RectF facingPet(const Keycap &key) {
  return {2 * boardX + boardW - key.x() - key.w(), 2 * boardY + boardH - key.y() - key.h(), key.w(),
          key.h()};
}
// Hand slots are screen ordered. The keyboard faces the pet so its
// anatomical right hand is slot 0 (screen left). Split by the start of each
// staggered row before rotation. Keypad width must not move the letter split.
constexpr int petRight = 0, petLeft = 1;
constexpr int handFor(int idx) {
  constexpr float firstRight[] = {8.5f, 7.f, 7.5f, 7.75f, 8.25f, 10.f}; // F7, 7, U, J, M, right Alt
  const auto &cap = layout[idx - 1];
  return cap.u >= firstRight[int(cap.row)] ? petRight : petLeft;
}
Paw restingPaw(const Shape &sh, int side) {
  if (paws::rigged(s.l.animal)) {
    auto tip = paws::bind(s.l.animal, side).rest();
    return {tip.X, tip.Y};
  }
  if (s.l.animal == 12)
    return {179.f + side * 56, 204.f};
  return {180.f + side * sh.restX, sh.restY};
}
Paw goal(const Frame &f, int side) {
  if (f.sleep && paws::rigged(s.l.animal))
    return restingPaw(figure(s.l), side);
  if (f.sleep)
    return {164.f + side * (23 + proportion(s.l, 2)), 214.f + side * 2};
  if (f.pad)
    return {180.f + side * 73, f.pad == 1 ? 264.f : 253.f};
  for (int idx : {f.key, f.second})
    if (idx) {
      auto cap = facingPet(layout[idx - 1]);
      float center = cap.X + cap.Width / 2;
      if (handFor(idx) == (side > 0))
        return {center, cap.Y - 9};
    }
  if (side < 0 && (f.mouse || f.tracking))
    return {25 + f.mx, 264 + f.my};
  return restingPaw(figure(s.l), side);
}
#include "personality.hpp"
#include "study.hpp"
#include "background.hpp"
bool testReach() {
  for (int n = 1; n <= keyCount; n++) {
    Frame f = {};
    f.key = n;
    auto rect = facingPet(layout[n - 1]);
    int side = handFor(n) ? 1 : -1;
    Paw dest = goal(f, side);
    if (!rect.Contains(dest.x, dest.y + 11))
      return false;
    Motion anim;
    for (int i = 1; i < 14; i++) {
      anim.update(f, i * 16, false, false, false);
      if (!isfinite(f.hands[side > 0].x))
        return false;
    }
    if (hypotf(f.hands[side > 0].x - dest.x, f.hands[side > 0].y - dest.y) > .25f)
      return false;
  }
  Frame f = {};
  f.key = 1;
  f.second = 98;
  return goal(f, 1).y > 220 && goal(f, -1).y > 220;
}
Bitmap *board = nullptr;
// All pet geometry uses a 360 by 320 logical canvas. The overlay and the
// settings preview draw the same paths with different scale transforms.
struct Art {
  Graphics &g;
  DesktopPixels *live = nullptr;
  void path(GraphicsPath &p, U c, float w = 0, U edge = ink) {
    SolidBrush b(col(c));
    g.FillPath(&b, &p);
    if (w) {
      Pen pen(col(edge), w);
      pen.SetLineJoin(LineJoinRound);
      g.DrawPath(&pen, &p);
    }
  }
  void oval(float x, float y, float a, float b, U c, float w = 0) {
    GraphicsPath p;
    p.AddEllipse(x - a, y - b, 2 * a, 2 * b);
    path(p, c, w);
  }
  void box(float x, float y, float a, float b, float r, U c, float w = 0) {
    GraphicsPath p;
    float d = 2 * r;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + a - d, y, d, d, 270, 90);
    p.AddArc(x + a - d, y + b - d, d, d, 0, 90);
    p.AddArc(x, y + b - d, d, d, 90, 90);
    p.CloseFigure();
    path(p, c, w);
  }
  void line(float x, float y, float a, float b, U c, float w) {
    Pen p(col(c), w);
    p.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    g.DrawLine(&p, x, y, a, b);
  }
  void curve(float x, float y, float a, float b, float d, float e, float f, float h, U c, float w) {
    Pen p(col(c), w);
    p.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    g.DrawBezier(&p, x, y, a, b, d, e, f, h);
  }
#include "scenes.hpp"
#include "drawing.hpp"
#include "silhouette.hpp"
#include "wardrobe.hpp"
#include "special.hpp"
#include "arms.hpp"
  static U capTone(int i, int colIndex, int row, bool highlight) {
    U *k = themes[i];
    if (highlight)
      return k[2];
    if (i < 12)
      return k[1];
    constexpr U alt[] = {0xc3add7, 0x97ca9f, 0xf7c2c8, 0x524d80, 0xa5cee9, 0xd9afd9,
                         0xf9d16f, 0xd0a689, 0x67596a, 0x7c68b2, 0x5b9880, 0xb6b5b1};
    int x = colIndex;
    bool stripe = false;
    switch (i % 6) {
    case 0:
      stripe = row == 0 || row == 5 || x >= 17;
      break;
    case 1:
      stripe = (x + row) % 5 == 0 || row == 5;
      break;
    case 2:
      stripe = (x / 3 + row / 2) % 2 == 0;
      break;
    case 3:
      stripe = abs(x - 9) < row + 2;
      break;
    case 4:
      stripe = ((row + int(2 * sinf(x * .53f)) + 6) % 5) < 2;
      break;
    case 5:
      stripe = x < 2 || x > 12 || row == 0;
      break;
    }
    return stripe ? alt[i - 12] : k[1];
  }
  static U legend(U c, U base) {
    int brightness = GetBValue(c) * 3 + GetGValue(c) * 6 + GetRValue(c);
    return brightness < 1350 ? 0xfffaf5 : base;
  }
  void keyboard(U *k, U accent) {
    box(50, 234, 304, 83, 8, k[0], 2);
    box(51, 235, 302, 79, 7, mix(k[0], k[1], 10));
    curve(65, 236, 151, 236, 250, 236, 338, 236, mix(k[0], accent, 56), .9f);
    Font large(L"Segoe UI", 8.5, FontStyleBold, UnitPixel),
        small(L"Segoe UI", 5.6, FontStyleBold, UnitPixel);
    StringFormat center(StringFormat::GenericTypographic());
    center.SetTrimming(StringTrimmingNone);
    center.SetAlignment(StringAlignmentCenter);
    center.SetLineAlignment(StringAlignmentCenter);
    center.SetFormatFlags(StringFormatFlagsNoWrap | StringFormatFlagsNoClip);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    for (auto &cap : layout) {
      bool special = cap.code == 1 || cap.code == 28 || cap.code == 57 || cap.code == 284 ||
                     cap.code == 78 || cap.code == 69;
      bool game = cap.code == 17 || cap.code == 30 || cap.code == 31 || cap.code == 32;
      U color = special || game ? accent : k[1];
      if (s.l.theme >= 6 && !game && !special) {
        if (s.l.theme == 6 && int(cap.u + cap.row * 2) % 5 == 0)
          color = 0xa7dbff;
        if (s.l.theme == 7 && int(cap.u + cap.row) % 4 == 0)
          color = 0xf8dbff;
        if (s.l.theme == 8 && int(cap.u * 3 + cap.row) % 4 == 0)
          color = 0xffcad9;
        if (s.l.theme == 9 && int(cap.u + cap.row) % 3 == 0)
          color = 0x9ad4bd;
        if (s.l.theme == 10 && int(cap.u + cap.row) % 3 == 0)
          color = 0xafd6fa;
        if (s.l.theme == 11 && int(cap.row) % 2 == 0)
          color = 0xffdec3;
      }
      if (s.l.theme >= 12)
        color = capTone(s.l.theme, int(cap.u), int(cap.row), game || special);
      float radius = s.l.theme == 14 || s.l.theme == 17 ? min(4.6f, cap.h() / 2) : 2.1f;
      box(cap.x(), cap.y() + .38f, cap.w(), cap.h(), radius, mix(color, k[0], 44));
      box(cap.x(), cap.y(), cap.w(), cap.h() - .62f, radius, color);
      if (cap.w() > 8)
        line(cap.x() + 2.5f, cap.y() + .56f, cap.x() + cap.w() - 2.5f, cap.y() + .56f,
             mix(color, white, 28), .52f);
      SolidBrush brush(col(legend(color, k[0])));
      RectF rect(cap.x() - 1, cap.y() - .4f, cap.w() + 2, cap.h());
      g.DrawString(cap.label, -1, wcslen(cap.label) > 1 ? &small : &large, rect, &center, &brush);
    }
    for (int i = 0; i < 3; i++)
      oval(311 + 11 * i, 244, 2, 2, i == 0 ? accent : k[1]);
  }
  // Portrait mode renders just the face for picker thumbnails. Save and restore
  // transforms locally so the head can tilt independently of the keyboard.
  void draw(Frame f, bool portrait = false) {
    const auto &l = s.l;
    U fur = l.fur, m = l.mark, *k = themes[l.theme], accent = k[2];
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);

    int animal = l.animal;
    auto sh = figure(l);
    U body = tone(l.body, fur),
      tailColor = tone(l.tail, animal == 4 ? white : (animal == 3 || animal == 5 ? l.paw : body));
    float nap = clamp(!f.animated && f.sleep && f.rest == 0 ? 1.f : f.rest, 0.f, 1.f);
    f.rest = nap;
    float lift = f.lift ? -14 : 0;
    if (nap > .04f) {
      auto pillow = g.Save();
      g.TranslateTransform(175, 222);
      g.ScaleTransform(nap * (original(animal) ? 1.2f : 1.f), nap);
      shape({M,   -98, 6,   Q,  -112, -4, -99, -18, C,  -65, -8, 64,  -8, 98,
             -18, Q,   110, -3, 99,   6,  C,   72,  13, -80, 13, -98, 6,  Z},
            mix(k[2], white, 64), 2, k[0], mix(k[2], white, 22));
      curve(-96, 1, -50, 9, 47, 9, 96, 1, white, 2);
      g.Restore(pillow);
    }
    if (original(animal)) {
      specialPose(l, f, portrait);
      if (portrait)
        return;
    } else {
      if (!portrait)
        sweep(l, sh, f, tailColor, nap);
      auto torso = g.Save();
      float lean = 0, dip = 0;
      if (!portrait) {
        auto bodyShift = posture(f, sh);
        lean = bodyShift.X;
        dip = bodyShift.Y;
        g.TranslateTransform(lean, lift + dip);
        auto back = g.Save();
        // Keep the seated weight on the desk as the shoulders lean forward.
        g.TranslateTransform(180 + nap * 7 - (f.animated ? .7f * lean : 0),
                             224 - (f.animated ? .74f * dip : 0));
        if (f.animated) {
          Matrix shift;
          shift.Shear(-lean * .008f, 0);
          g.MultiplyTransform(&shift);
        }
        g.ScaleTransform(1 + dip * .002f + nap * .07f,
                         1 - dip * .003f + f.breath * .013f - nap * .38f);
        g.TranslateTransform(-180, -224);
        if (vectorPet(animal))
          originalBody(sh, l, f, body);

        else
          seated(sh, l, body, m, f);
        auto clothes = g.Save();
        g.TranslateTransform(180, 0);
        g.ScaleTransform(.18f + .82f * sh.hips / 75, 1);
        g.TranslateTransform(-180, 0);
        garment(l, f);
        g.Restore(clothes);
        g.Restore(back);
      }
      auto state = g.Save();
      float affection = !f.animated && f.pet && f.pat == 0 ? 1 : f.pat;
      float chin = animal == 0    ? (sh.tuft ? 137 : 134)
                   : animal == 12 ? 162
                   : animal == 10 ? 151
                   : animal >= 11 ? 142
                                  : 146;
      float restDrop = 208 - 86 - (chin - 86) * sh.chin * .95f;
      float heading = f.animated ? f.headTurn : f.dx;
      g.TranslateTransform(180 + heading * .72f - nap * 16, 100 + f.bob + nap * restDrop +
                                                                affection * 8 + f.lookDown * 6 +
                                                                f.bounce);
      g.ScaleTransform(1 + f.lookDown * .018f + .026f * nap, 1 - f.lookDown * .045f - .05f * nap);
      g.RotateTransform(-10 * affection + 6 * nap + heading * .61f + f.roll);
      g.TranslateTransform(-180, -100);
      if (!portrait) {
        g.TranslateTransform(180, 86);
        g.ScaleTransform(sh.face, sh.chin);
        g.TranslateTransform(-180, -86);
      }
      if (vectorPet(animal))
        originalHead(l, f);

      else {
        GraphicsPath head;
        if (animal) {
          for (int a : {-1, 1}) {
            int x = 180 + a * (52 + sh.ear * .6f);
            if (animal == 9) {
              shape({O, float(x), 51, 19, 19}, mix(fur, white, 16), 2, mix(fur, ink, 62), fur);
              oval(x, 51, 12, 12, l.ear);
            } else if (animal == 6) {
              GraphicsPath ear;
              int top = 25 + sh.ear;
              ear.AddBezier(x - a * 27, 48, x - a * 11, 34, x + a * 14, top - 8, x + a * 18, top);
              ear.AddBezier(x + a * 18, top, x + a * 25, top + 13, x + a * 19, 65, x + a * 12, 82);
              ear.CloseFigure();
              paint(ear, mix(fur, white, 15), 2, ink, fur);
              oval(x + a * 7, 49, 10, 15, l.ear);
            } else {
              shape({O, float(x), 49, 24, 25}, mix(l.ear, white, 12), 2, ink, l.ear);
              oval(x, 48, 14, 14, mix(l.ear, white, 14));
            }
          }
          animalFace(head, animal);
        } else
          catFace(head, sh, f.flick);
        head.CloseFigure();
        paint(head, mix(fur, white, 6), 1.8f, mix(fur, ink, 72), fur);
        auto clip = g.Save();
        g.SetClip(&head, CombineModeIntersect);
        if (l.pattern == 1) {
          oval(180, 136, 27, 31, m);
          oval(169, 123, 16, 11, m);
          oval(191, 123, 16, 11, m);
        }
        if (l.pattern == 2)
          for (int a : {-1, 0, 1})
            line(180 + a * 21, 34, 180 + a * 17, 60 - abs(a) * 7, m, 9);
        if (l.pattern == 3) {
          oval(118, 51, 43, 49, m);
          oval(239, 59, 38, 57, 0x403645);
        }
        if (l.coat == 19) {
          for (int a : {-1, 1}) {
            auto mark = g.Save();
            g.TranslateTransform(180 + a * 31, 91);
            g.RotateTransform(a * 22.f);
            oval(0, 0, 24, 28, m);
            g.Restore(mark);
            oval(180 + a * 65, 31, 32, 32, m);
          }
        } else if (l.pattern == 4) {
          oval(180, 105, 57, 39, m);
          for (int a : {-1, 1})
            oval(180 + a * 65, 31, 34, 36, m);
        }
        if (animal == 3 || animal == 6)
          for (int a : {-1, 1}) {
            auto e = g.Save();
            g.TranslateTransform(180 + a * 34, 93);
            g.RotateTransform(a * 24.f);
            oval(0, 0, animal == 3 ? 23 : 42, animal == 3 ? 28 : 22, m);
            g.Restore(e);
          }
        if (animal == 6)
          oval(180, 117, 26, 19, white);
        markings(l);
        for (int i = 0; i < l.count; i++) {
          auto &pt = l.dots[i];
          oval(pt.x, pt.y, pt.r, pt.r, pt.color);
        }
        g.Restore(clip);
        paint(head, none, 1.8f, mix(fur, ink, 72));
        for (int a : {-1, 1}) {
          int x = 180 + a * (animal == 9 ? 36 : 31);
          if (!animal)
            curve(180 + a * 61, 56, 180 + a * 60, 36, 180 + a * 60, 37, 180 + a * 46, 50, l.ear, 6);
          if (!animal)
            for (int j : {0, 1, 2})
              line(180 + a * 52, 110 + j * 6, 180 + a * 81, 105 + j * 11, 0xaca2a2, 1.45);
          if (animal || f.pet)
            oval(180 + a * 46, 114, 8, 3.4f, 0xf58b8d);
          auto eyes = g.Save();
          g.TranslateTransform(0, 92);
          g.ScaleTransform(1.f, max(.06f, 1.f - f.blink));
          g.TranslateTransform(0, -92);
          if (f.closed || f.pet || f.sleep || f.blink > .85f) {
            g.Restore(eyes);
            int h = f.pet ? -10 : 9;
            curve(x - 15, 96, x - 7, 96 + h, x + 7, 96 + h, x + 15, 96,
                  animal == 3 || animal == 6 || l.coat == 19                 ? white
                  : fur == ink || l.coat == 0 || l.coat == 3 || l.coat == 13 ? gold
                                                                             : ink,
                  4);
          } else {
            bool feline = !animal;
            float ex = x + f.dx * (feline ? .83f : .46f), ey = 92 + f.dy * (feline ? .74f : .54f);
            float pupil = feline ? 7.6f : 10.6f;
            if (animal == 9) {
              g.TranslateTransform(x, 92);
              float scale = .71f;
              g.ScaleTransform(scale, scale);
              g.TranslateTransform(-x, -92);
            }
            oval(x, 92, feline ? 20 : 16, feline ? 16 : 17, l.eye, 1.3f);
            oval(ex, ey, pupil, feline ? 11.5f : 13.f, 0x17151e);
            oval(ex - 3.5f, ey - 6, 2.9f, 3.1f, white);
            oval(ex + 3, ey + 5, 1.2f, 1.2f, white);
          }
          if (!(f.closed || f.pet || f.sleep || f.blink > .85f))
            g.Restore(eyes);
          if (f.upset) {
            line(x - a * 15, 81, x + a * 15, 68, ink, 6);
            curve(180, 122, 180 + a * 4, 120, 180 + a * 7, 124, 180 + a * 11, 127, ink, 2.6f);
          } else if (f.pet) {
            curve(180, 128, 180 + a * 5, 128, 180 + a * 11, 125, 180 + a * 14, 119,
                  l.coat == 3 ? pink : ink, 3);
          } else
            curve(180, 118, 180 + a * 2, 123, 180 + a * 7, 124, 180 + a * 10, 119, 0x80454d, 1.9);
        }
        if (animal == 9) {
          if (!f.pet && !f.sleep && !f.upset) {
            box(176, 121, 8, 5, 2, 0xfffaf0);
            line(180, 122, 180, 125, 0xe9d5cc, 1);
          }
          oval(180, 114, 6, 4, tone(l.nose, pink));
        } else if (animal)
          shape(
              {M, 171, 110, Q, 180, 105, 189, 110, Q, 189, 116, 180, 119, Q, 171, 116, 171, 110, Z},
              tone(l.nose, ink));
        else
          oval(180, 115, 5, 3.6, tone(l.nose, pink), 1.6);
      }
      if (portrait) {
        g.Restore(state);
        return;
      }
      if (f.spectacles) {
        for (int side : {-1, 1}) {
          Pen frames(col(0x302b48), 3.5f);
          g.DrawEllipse(&frames, 180 + side * 31 - 25, 69, 50, 47);
          line(180 + side * 55, 86, 180 + side * 70, 79, ink, 3);
          line(180 + side * 31 - 14, 80, 180 + side * 31 - 9, 76, white, 2.7f);
        }
        curve(174, 91, 176, 87, 184, 87, 186, 91, ink, 3);
      }
      if (f.upset) {
        for (int i : {-1, 1})
          for (int j : {-1, 1})
            curve(242 + 11 * i, 35 + j * 3, 242 + i * 5, 35 + j * 3, 242 + i * 3, 35 + j * 5,
                  242 + i * 3, 35 + j * 11, 0xee4d44, 3.5f);
      }
      if (l.suit == 18 && !f.music && nap < .5f)
        flightGoggles();
      if (l.suit == 7 && !f.music)
        earmuffs();
      if (l.suit >= 4 && l.suit <= 6) {
        U c = clothTone(l.suit);
        oval(180, 39, 49, 27, c, 2);
        box(127, 38, 109, 13, 6, c, 2);
        box(168, 43, 80, 11, 5, c, 2);
        if (l.suit == 6)
          line(162, 25, 173, 33, 0x83d4d1, 5);
      }
      if (f.music) {
        curve(103, 90, 94, 1, 266, 1, 257, 90, ink, 13);
        curve(103, 90, 94, 1, 266, 1, 257, 90, accent, 6);
        for (int a : {-1, 1}) {
          box(168 + a * 76, 78, 24, 42, 10, accent, 3);
          box(176 + a * 68, 79, 8, 40, 4, ink);
        }
      }
      g.Restore(state);
      g.Restore(torso);
    }
    if (f.pet) {
      for (int i : {0, 1})
        oval(281 + i * 12, 45, 8, 8, pink);
      for (int i = 0; i < 12; i++)
        line(274 + i, 48 + i, 300 - i, 48 + i, pink, 3);
    }
    if (paws::rigged(animal) && nap > .03f)
      drawForelegs(f);
    if (original(animal) && nap > .03f)
      quilt(nap, accent, k[0]);
    if (nap > .12f)
      sleepMarks(nap, f.breath);
    if (f.pad) {
      box(93, 205, 174, 80, 35, k[0], 3);
      for (int a : {-1, 1}) {
        oval(180 + a * 56, 263, 37, 37, k[0]);
        oval(180 + a * 33, 249, 15, 15, k[1]);
        oval(180 + a * 33, 249, 10, 10, accent);
      }
      for (int j = 0; j < 4; j++) {
        int x[] = {0, 12, -12, 0}, y[] = {12, 0, 0, -12};
        oval(240 + x[j], 231 + y[j], 6, 6, (f.pad & (4096 << j)) ? white : accent);
      }
      line(107, 231, 131, 231, k[1], 7);
      line(119, 219, 119, 243, k[1], 7);
    } else {
      // Supersample the labels just once, then keep only the screen-sized
      // result. Independent previews may use a different theme or scale.
      if (!live || live->theme != l.theme) {
        // The full layout is rasterized once per theme, including all legends.
        static int current = -1;
        if (!board || current != l.theme) {
          delete board;
          board = new Bitmap(int(boardW * 3), int(boardH * 3), PixelFormat32bppPARGB);
          {
            Graphics layer(board);
            layer.Clear(Color(0, 0, 0, 0));
            layer.SetSmoothingMode(SmoothingModeAntiAlias);
            layer.ScaleTransform(3, 3);
            layer.TranslateTransform(-boardX, -boardY);
            Art{layer}.keyboard(k, accent);
          }
          board->RotateFlip(Rotate180FlipNone);
          current = l.theme;
        }
        if (live) {
          const float z = live->w / 360.f;
          live->boardLeft = int(boardX * z);
          live->boardTop = int(boardY * z);
          live->keys.resizePhoto(*board, int(ceilf((boardX + boardW) * z)) - live->boardLeft,
                                 int(ceilf((boardY + boardH) * z)) - live->boardTop);
          live->theme = l.theme;
          delete board;
          board = nullptr;
        } else {
          g.DrawImage(board, boardX, boardY, boardW, boardH);
        }
      }
      if (live) {
        g.Flush(FlushIntentionSync);
        live->paste(live->keys, live->boardLeft, live->boardTop);
      }
      for (int idx : {f.key, f.second})
        if (idx) {
          auto cap = facingPet(layout[idx - 1]);
          box(cap.X - .6f, cap.Y - .6f, cap.Width + 1.2f, cap.Height + 1.2f, 2, 0xff385a, 1);
          oval(cap.X + cap.Width / 2, cap.Y + cap.Height / 2, 2, 2, white);
        }
      auto pointing = g.Save();
      g.TranslateTransform(f.mx, f.my);
      int mx = 25;
      shape({O, 25, 270, 18, 26}, f.mouse ? accent : mix(k[1], white, 20), 2, k[0],
            f.mouse ? accent : mix(k[1], k[0], 15));
      curve(11, 275, 18, 272, 32, 272, 39, 275, mix(k[0], k[1], 28), 1.2f);
      jewel(25, 258, .48f, accent);
      // Face the switches and scroll wheel toward the pet, as on the keyboard.
      line(mx, 295, mx, 276, k[0], 2);
      box(mx - 3, 278, 6, 11, 3, k[0]);
      line(mx, 281, mx, 286, accent, 2.3f);
      if (f.mouse)
        oval(mx + ((f.mouse & 1) ? 7 : -7), 284, 3, 3, 0xff475d);
      g.Restore(pointing);
    }
    if (paws::rigged(animal)) {
      if (nap <= .03f)
        drawForelegs(f);
      return;
    }
    for (int side : {-1, 1}) {
      if (side == f.reachSide)
        continue;
      if (f.rest > .96f && original(animal) && !f.pad)
        continue;
      auto p = f.hands[side > 0];
      if (!p.x)
        p = goal(f, side);
      if (animal == 12 && !f.pad && (f.sleep || p.y <= restingPaw(figure(l), side).y + 1))
        continue;
      auto root = shoulder(f, side);
      if (original(animal) && nap > .01f) {
        auto st = g.Save();
        g.TranslateTransform(root.X, root.Y + nap * 26);
        g.ScaleTransform(1 - nap, 1 - nap);
        limb({0, 0}, {p.x - root.X, p.y + lift - root.Y}, side);
        g.Restore(st);
      } else
        limb(root, {p.x, p.y + lift}, side, 0, false, nap, f.pressure[side > 0]);
    }
  }
};

// Reuse a top-down 32-bit DIB while the overlay size stays fixed. GDI+ writes
// premultiplied alpha into the pixels consumed by UpdateLayeredWindow.
#include "reach.hpp"
struct Surface {
  DesktopPixels display;
  HDC dc = CreateCompatibleDC(nullptr);
  HBITMAP bmp = nullptr;
  HGDIOBJ old = nullptr;
  void *bits = nullptr;
  int w = 0, h = 0;
  void resize(int size) {
    if (w == size)
      return;
    if (bmp) {
      SelectObject(dc, old);
      DeleteObject(bmp);
    }
    w = size;
    h = size * 320 / 360;
    BITMAPINFO bi = {};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
    bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    old = SelectObject(dc, bmp);
  }
  void paintFrame(Frame f) {
    resize(s.size);
    const int scene = extra.backdrop;
    const bool weather = scene >= 2 && scene <= 5;
    const bool cached = weather || (scene == 6 && gif.image);
    display.prepare(w, h, bits, s.l.animal, scene);
    if (cached) {
      bool newGif = scene == 6 && (display.gifFrame != f.phase || display.gifId != gif.revision);
      if (display.sky.data.empty() || display.green != green || newGif) {
        display.gifFrame = f.phase;
        display.gifId = gif.revision;
        display.green = green;
        display.sky.reset(w, h);
        Bitmap layer(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)display.sky.data.data());
        Graphics bg(&layer);
        bg.Clear(green ? col(0x00ff00) : Color(0, 0, 0, 0));
        bg.ScaleTransform(w / 360.f, w / 360.f);
        Art{bg}.sky(scene, 0, true);
      }
      memcpy(bits, display.sky.data.data(), size_t(w) * h * 4);
    }
    Bitmap b(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)bits);
    {
      Graphics g(&b);
      if (!cached)
        g.Clear(green ? col(0x00ff00) : Color(0, 0, 0, 0));
      g.ScaleTransform(w / 360.f, w / 360.f);
      if (weather)
        Art{g}.weather(scene, f.phase / 1000.f);
      else if (!cached)
        Art{g}.sky(scene, f.phase / 1000.f);
      Art{g, &display}.draw(f);
      // Text measuring and font layout are only needed on a name or size change.
      if (display.label != extra.name) {
        display.label = extra.name;
        auto &tag = display.name;
        if (display.label.empty())
          tag.reset(0, 0);
        else {
          tag.reset((w * 110 + 359) / 360, (w * 36 + 359) / 360);
          Bitmap label(tag.width, tag.height, tag.width * 4, PixelFormat32bppPARGB,
                       (BYTE *)tag.data.data());
          Graphics txt(&label);
          txt.Clear(Color(0, 0, 0, 0));
          txt.SetSmoothingMode(SmoothingModeAntiAlias);
          txt.SetPixelOffsetMode(PixelOffsetModeHalf);
          txt.ScaleTransform(w / 360.f, w / 360.f);
          Art{txt}.nameTag(extra.name);
        }
      }
      if (!display.label.empty()) {
        g.Flush(FlushIntentionSync);
        display.paste(display.name, 0, 0);
      }
      if (studying)
        Art{g}.timerTag(f.studySeconds, studyPaused || study::resting);
      if (f.notice)
        Art{g}.noticeTag();
    }
  }
  void show(Frame f) {
    paintFrame(f);
    POINT src = {}, dst = {s.x, s.y};
    SIZE sz = {w, h};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, (BYTE)s.alpha, AC_SRC_ALPHA};
    UpdateLayeredWindow(win, nullptr, &dst, &sz, dc, &src, 0, &blend, ULW_ALPHA);
  }
  ~Surface() {
    if (bmp) {
      SelectObject(dc, old);
      DeleteObject(bmp);
    }
    DeleteDC(dc);
  }
} surface;
PeakMeter *meter;
// Refresh the default output endpoint periodically so switching speakers
// can be detected without a permanent device-notification thread.
void audio() {
  if (meter) {
    meter->Release();
    meter = nullptr;
  }
  IMMDeviceEnumerator *en = nullptr;
  IMMDevice *dev = nullptr;
  if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                 IID_PPV_ARGS(&en)))) {
    if (SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eMultimedia, &dev))) {
      dev->Activate(peakId, CLSCTX_ALL, nullptr, (void **)&meter);
      dev->Release();
    }
    en->Release();
  }
}
// Scale recorded PCM only when the user changes banks or volume.
// Attenuate the normalized recordings and give the quieter end of the
// slider more room. Full scale is about 11 dB below the source peak.
float keyGain(int percent) {
  float v = clamp(percent, 0, 100) * .01f;
  return .28f * v * (.52f + .48f * v);
}
void click() {
  if (!s.sound || !s.volume)
    return;
  struct Wave {
    char header[4] = {'R', 'I', 'F', 'F'};
    DWORD size = 4836;
    char format[8] = {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '};
    DWORD chunk = 16;
    WORD pcm = 1, channels = 1;
    DWORD rate = 24000, bytes = 48000;
    WORD align = 2, bits = 16;
    char data[4] = {'d', 'a', 't', 'a'};
    DWORD length = 4800;
    short sample[2400];
  };
  static Wave bank[3];
  static int last = -1;
  static unsigned n = 0;
  auto signature = s.sound * 101 + s.volume;
  if (last != signature) {
    auto res = FindResource(nullptr, MAKEINTRESOURCE(303), RT_RCDATA);
    if (!res || SizeofResource(nullptr, res) != 72000)
      return;
    auto raw = (const short *)LockResource(LoadResource(nullptr, res));
    if (!raw)
      return;
    PlaySound(nullptr, nullptr, 0);
    last = signature;
    for (int j = 0; j < 3; j++) {
      auto &wav = bank[j];
      for (int i = 0; i < 2400; i++)
        wav.sample[i] = raw[((s.sound - 1) * 3 + j) * 2400 + i] * keyGain(s.volume);
    }
  }
  PlaySound((LPCWSTR)&bank[n++ % 3], nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}
bool privacy() {
  if (paused)
    return true;
  GUITHREADINFO info = {sizeof(info)};
  if (GetGUIThreadInfo(0, &info) && info.hwndFocus) {
    wchar_t name[80] = {};
    GetClassName(info.hwndFocus, name, 80);
    return (GetWindowLong(info.hwndFocus, GWL_STYLE) & ES_PASSWORD) &&
           (_wcsicmp(name, L"Edit") == 0 || !_wcsnicmp(name, L"RichEdit", 8));
  }
  return false;
}
// Sample slow devices on independent deadlines and use elapsed time for
// animation. A timer tick does not necessarily produce a new bitmap.
void render(bool force = false) {
  if (!win)
    return;
  static Frame last = {};
  static T nextSound, nextPad, renew;
  static bool connected;
  T now = clockMs();
  if (s.phones == 1 && now >= nextSound) {
    nextSound = now + 400;
    if (now >= renew) {
      audio();
      renew = now + 30000;
    }
    float level = 0;
    if (meter && SUCCEEDED(meter->GetPeakValue(&level)) && level > .009)
      musicEnd = now + 1800;
  }
  if (s.game && now >= nextPad) {
    XINPUT_STATE st = {};
    connected = XInputGetState(0, &st) == ERROR_SUCCESS;
    nextPad = now + (connected ? 55 : 2000);
    if (connected) {
      auto p = st.Gamepad;
      if (p.wButtons || p.bLeftTrigger > 30 || p.bRightTrigger > 30 || abs(p.sThumbLX) > 8500 ||
          abs(p.sThumbLY) > 8500 || abs(p.sThumbRX) > 9000 || abs(p.sThumbRY) > 9000)
        padEnd = now + 2200;
      pad = p.wButtons | 1;
    }
  }
  LASTINPUTINFO idle = {sizeof(idle)};
  GetLastInputInfo(&idle);
  POINT p;
  GetCursorPos(&p);
  bool priv = privacy();
  Frame f = {};
  f.notice = now < study::noticeUntil;
  f.sleep = !f.notice && shouldSleep(GetTickCount() - idle.dwTime, now >= padEnd);
  f.pet = now < petEnd && !angry;
  f.closed = priv;
  f.upset = angry;
  f.spectacles = studying && !study::resting && extra.glasses;
  if (studying)
    f.studySeconds = sessionSeconds(now);
  static bool invisible = false;
  bool hide = hideForSleep(f.sleep);
  if (hide != invisible) {
    invisible = hide;
    force = true;
    ShowWindow(win, hide ? SW_HIDE : SW_SHOWNOACTIVATE);
  }
  if (hide) {
    pace(4);
    return;
  }
  f.phase = extra.backdrop == 6   ? gif.select(now)
            : extra.backdrop >= 2 ? unsigned(now % 120000)
                                  : 0;
  f.music = s.phones == 2 || (s.phones == 1 && now < musicEnd);
  f.pad = s.game && now < padEnd ? pad : 0;
  f.lift = drag && moved;
  if (!f.sleep) {
    f.dx = clamp((p.x - s.x - s.size / 2) / 42.f, -8.f, 8.f);
    f.dy = clamp((p.y - s.y - s.size / 4) / 50.f, -5.f, 5.f);
    f.key = !priv && now < until[0] ? stroke[0] : 0;
    f.second = !priv && now < until[1] ? stroke[1] : 0;
    f.mouse = !priv && now < mouseEnd ? mouse : 0;
  }
  if (painting) {
    f = {};
    f.closed = 1;
  }
  bool quiet = s.eco && GetTickCount() - idle.dwTime > 4200 && !f.music && !f.pet;
  bool active = false;
  if (!painting)
    active = motion.update(f, now, !priv && now < typingUntil && !f.sleep, quiet, priv);
  reach::tick(now, f);
  // Full cadence during interaction, independent of the economy setting.
  // Quiet backdrops keep moving without redrawing a sleeping pet at 60 Hz.
  int hz = (active || reach::started || f.pad || f.lift || !s.eco || f.music) ? 60
           : extra.backdrop == 3 || extra.backdrop == 6                       ? (quiet ? 24 : 30)
           : quiet ? (extra.backdrop >= 2 ? 15 : 10)
                   : 30;
  pace(hz);
  if (force || !(f == last)) {
    surface.show(f);
    last = f;
  }
}
wchar_t file[MAX_PATH];
void save() {
  int plan[] = {study::minutes, study::restMinutes, study::rounds};
  WritePrivateProfileStruct(L"MYCAT", L"plan", plan, sizeof plan, file);
  WritePrivateProfileStruct(L"MYCAT", L"gif", gif.path, sizeof gif.path, file);
  WritePrivateProfileStruct(L"MYCAT", L"settings", &s, sizeof(s), file);
  WritePrivateProfileStruct(L"MYCAT", L"custom", &extra, sizeof(extra), file);
}
void lockMode() {
  LONG ex = GetWindowLong(win, GWL_EXSTYLE);
  if (!win)
    return;
  SetWindowLong(win, GWL_EXSTYLE,
                s.locked && !angry ? ex | WS_EX_TRANSPARENT : ex & ~WS_EX_TRANSPARENT);
}
void home() {
  RECT r;
  SystemParametersInfo(SPI_GETWORKAREA, 0, &r, 0);
  s.x = r.right - s.size - 22;
  s.y = r.bottom - s.size * 320 / 360 - 15;
  s.locked = 0;
  lockMode();
}
bool choose(U &v) {
  static COLORREF custom[16];
  CHOOSECOLOR cc = {sizeof(cc)};
  cc.hwndOwner = panel ? panel : win;
  cc.lpCustColors = custom;
  cc.Flags = CC_RGBINIT | CC_FULLOPEN;
  auto swapRGB = [](U a) { return RGB(GetBValue(a), GetGValue(a), GetRValue(a)); };
  cc.rgbResult = swapRGB(v);
  if (ChooseColor(&cc)) {
    v = swapRGB(cc.rgbResult);

    return true;
  }
  return false;
}
bool valid(Look l) {
  return l.animal < petCount() && unsigned(l.count) <= 512 && l.coat >= -1 && l.coat < 20 &&
         unsigned(l.pattern) < 5 && unsigned(l.suit) < 21 && unsigned(l.theme) < 24;
}
bool readLook(const wchar_t *n, Look &out) {
  if (GetPrivateProfileStruct(L"looks", n, &out, sizeof(out), file))
    return valid(out);
  out = Look{};
  return GetPrivateProfileStruct(L"looks", n, &out, sizeof(LegacyLook), file) && valid(out);
}
// Try the current layout first. On migration, preserve the old preferences
// and initialize additional color fields from the new defaults.
bool readSettings(Settings &out) {
  if (GetPrivateProfileStruct(L"MYCAT", L"settings", &out, sizeof(out), file))
    return true;
  Profile<LegacyLook> old;
  if (!GetPrivateProfileStruct(L"MYCAT", L"settings", &old, sizeof(old), file))
    return false;
  out = Settings{};
  static_cast<LegacyLook &>(out.l) = old.l;
  memcpy(&out.size, &old.size, sizeof(old) - sizeof(old.l));
  return true;
}
// Only the look travels in a .mycat file. Window position, shortcuts and
// other desktop preferences stay local to the current installation.
void share(bool load, const Look *chosen = nullptr) {
  wchar_t name[MAX_PATH] = {};
  OPENFILENAME o = {sizeof(o)};
  o.hwndOwner = panel ? panel : win;
  o.lpstrFilter = L"MyCat (*.mycat)\0*.mycat\0";
  o.lpstrFile = name;
  o.nMaxFile = MAX_PATH;
  o.lpstrDefExt = L"mycat";
  o.Flags = OFN_NOCHANGEDIR | (load ? OFN_FILEMUSTEXIST : OFN_OVERWRITEPROMPT);
  if (!(load ? GetOpenFileName(&o) : GetSaveFileName(&o)))
    return;
  FILE *fp = _wfopen(name, load ? L"rb" : L"wb");
  Look l = chosen ? *chosen : s.l;
  bool ok = false;
  if (fp) {
    if (load) {
      l = Look{};
      auto bytes = fread(&l, 1, sizeof(l), fp);
      ok = (bytes == sizeof(l) || bytes == sizeof(LegacyLook)) && valid(l) && getc(fp) == EOF;
      if (ok)
        s.l = l;
    } else
      ok = fwrite(&l, 1, sizeof(l), fp) == sizeof(l);
    fclose(fp);
  }
  if (!ok)
    MessageBox(win, tr(L"تعذر فتح أو حفظ الشكل", L"Could not open or save the look."), L"MyCat",
               MB_OK);
}
constexpr int sizes[] = {180, 240, 300, 360, 450, 540}, sleeps[] = {15, 30, 60, 180, 0};
// Settings controls dispatch numeric IDs here. Keep ranges synchronized
// with the corresponding controls in settings.hpp.
void applySetting(int id) {
  auto &l = s.l;
  if (id >= 250 && id < 250 + petCount() && id - 250 != l.animal) {
    species(id - 250);
    painting = false;
  }
  if (original(l.animal) && ((id >= 100 && id < 250) || (id >= 300 && id < 400)))
    return;
  if (id >= 100 && id < 120)
    coat(id - 100);
  if (id >= 200 && id < 210) {
    U *parts[] = {&l.fur,   &l.mark, &l.eye,  &l.ear,  &l.paw,
                  &l.chest, &l.tail, &l.feet, &l.nose, &l.body};
    U &v = *parts[id - 200];
    U backup = v;
    if (v == automatic) {
      U base = tone(l.body, l.fur);
      v = id == 205   ? (l.pattern == 1 ? l.mark : base)
          : id == 206 ? (l.animal == 4                    ? white
                         : l.animal == 3 || l.animal == 5 ? l.paw
                                                          : base)
          : id == 207 ? l.paw
          : id == 208 ? (l.animal && l.animal != 4 ? ink : pink)
                      : l.fur;
    }
    if (!choose(v))
      v = backup;
  }
  if (id >= 210 && id < 215) {
    l.pattern = id - 210;
  }
  if (id >= 300 && id < 321)
    l.suit = id - 300;
  if (id >= 400 && id < 424)
    l.theme = id - 400;
  if (id == 540 || id == 541)
    share(id == 541);
  if (id >= 600 && id < 606) {
    s.sound = id - 600;
    click();
  }

  if (id >= 620 && id < 623)
    s.phones = id - 620;
  if (id >= 700 && id < 706) {
    int old = s.size;
    s.size = sizes[id - 700];
    s.x += (old - s.size) / 2;
    s.y += (old - s.size) * 320 / 360;
  }
  if (id >= 710 && id < 715)
    s.alpha = (id - 709) * 51;
  if (id >= 720 && id < 725)
    s.sleep = sleeps[id - 720];
  switch (id) {
  case 221:
    painting = !painting;
    if (painting) {
      s.locked = 0;
      lockMode();
    }
    break;
  case 222:
    if (!choose(brushColor))
      break;
    painting = true;
    s.locked = 0;
    lockMode();
    break;
  case 223:
    if (l.count)
      l.count--;
    break;
  case 224:
    l.count = 0;
    break;
  case 230:
    radius = 3;
    break;
  case 231:
    radius = 7;
    break;
  case 232:
    radius = 14;
    break;
  case 730:
    s.eco = !s.eco;
    // The adaptive frame clock picks the next period in render().
    break;
  case 731:
    s.game = !s.game;
    break;
  case 732:
    green = !green;
    gif.clear();
    extra.backdrop = green ? 1 : 0;
    break;
  case 733:
    if (SetWindowDisplayAffinity(win, excludeCapture ? 0 : 0x11))
      excludeCapture = !excludeCapture;
    else
      MessageBox(win, tr(L"ميزة الاستبعاد غير متاحة", L"Screen capture exclusion is unavailable."),
                 L"MyCat", 0);
    break;
  case 740:
    s.random = !s.random;
    break;
  case 741:
    paused = !paused;
    break;
  case 742:
    s.locked = !s.locked;
    lockMode();
    break;
  case 743:
    home();
    break;
  case 744:
    DestroyWindow(win);
    return;
  }
  save();
  render(true);
  refreshPanel();
}
// Store brush marks in pet coordinates so the design scales with the window.
void paintDot(int x, int y) {
  auto &l = s.l;
  float bx = x, by = y;
  faceTransform(figure(l), bx, by);
  x = round(bx);
  y = round(by);
  if (original(l.animal))
    return;
  if (l.count >= 512 || x < 105 || x > 255 || y < 20 || y > 150)
    return;
  if (l.count) {
    auto &d = l.dots[l.count - 1];
    if (abs(x - d.x) + abs(y - d.y) < 3 && d.color == brushColor)
      return;
  }
  l.dots[l.count++] = {(BYTE)x, (BYTE)y, (BYTE)radius, 0, brushColor};

  render(true);
  refreshPanel();
}
void dot(LPARAM pos) {
  paintDot(GET_X_LPARAM(pos) * 360 / s.size, GET_Y_LPARAM(pos) * 360 / s.size);
}
#include "gallery.hpp"
#include "preferences.hpp"
#include "settings.hpp"

UINT taskbar;
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM a) {
  if (msg == taskbar && taskbar) {
    Shell_NotifyIcon(NIM_ADD, &tray);
    return 0;
  }
  switch (msg) {
  // Map the current event to a short-lived visual position. Do not translate
  // scan codes into text or write input events to the settings file.
  case WM_INPUT: {
    RAWINPUT raw = {};
    UINT n = sizeof(raw);
    if (!paused && !painting && GetForegroundWindow() != panel &&
        (!panel || GetWindow(GetForegroundWindow(), GW_OWNER) != panel) &&
        GetRawInputData((HRAWINPUT)a, RID_INPUT, &raw, &n, sizeof(RAWINPUTHEADER)) != UINT(-1)) {
      if (raw.header.dwType == RIM_TYPEKEYBOARD && !(raw.data.keyboard.Flags & RI_KEY_BREAK) &&
          !privacy()) {
        int pos = keyPosition(raw.data.keyboard);
        if (!pos)
          break;
        key = s.random ? 1 + rand() % keyCount : pos;
        int hand = handFor(key);
        stroke[hand] = key;
        T now = clockMs();
        until[hand] = now + strikeMs;
        typingUntil = now + attentionMs;
        motion.tap(hand ? 1 : -1, now);
        click();
        if (frameRate < 60)
          render();
      }
      if (raw.header.dwType == RIM_TYPEMOUSE) {
        static T mouseWake = 0;
        bool movedMouse = raw.data.mouse.lLastX || raw.data.mouse.lLastY;
        if (movedMouse)
          motion.cursorUntil = clockMs() + 360;
        int down = raw.data.mouse.usButtonFlags & 21;
        if (down && !privacy()) {
          mouse = down;
          mouseEnd = clockMs() + 170;
        }
        if ((movedMouse || down) && frameRate < 60 && clockMs() >= mouseWake) {
          mouseWake = clockMs() + 16;
          render();
        }
      }
    }
    break;
  }
  case reach::request: {
    reach::Target target;
    wstring app;
    if (reach::take(w, target, app))
      reach::begin(target, app);
    render(true);
    return 0;
  }
  case study::alertMessage:
    if (studying && !studyPaused && !study::resting && w == study::generation.load()) {
      angry = true;
      petEnd = 0;
      lockMode();
      render(true);
      refreshPanel();
    }
    return 0;
  case WM_TIMER:
    if (w == 4) {
      KillTimer(h, 4);
      refreshPanel();
      return 0;
    }
    if (w == 3) {
      study::poll();
      if (!studying)
        KillTimer(win, 3);
      if (panel && ui::page == 7)
        refreshPanel();
      return 0;
    }
    render();
    return 0;
  case WM_SETCURSOR:
    if (painting) {
      SetCursor(LoadCursor(nullptr, IDC_CROSS));
      return TRUE;
    }
    break;
  case WM_LBUTTONDOWN:
    gesture = capture();
    if (angry) {
      angry = false;
      petEnd = clockMs() + 1500;
      SetTimer(h, 4, 1540, nullptr);
      lockMode();
      render(true);
      refreshPanel();
      return 0;
    }
    if (painting) {
      SetCapture(h);
      dot(a);
      return 0;
    }
    GetCursorPos(&start);
    anchor = {s.x, s.y};
    SetCapture(h);
    drag = true;
    moved = false;
    return 0;
  case WM_MOUSEMOVE:
    if (painting && GetCapture() == h) {
      dot(a);
      return 0;
    }
    if (drag) {
      POINT p;
      GetCursorPos(&p);
      int dx = p.x - start.x, dy = p.y - start.y;
      if (moved || abs(dx) + abs(dy) > 5) {
        moved = true;
        s.x = anchor.x + dx;
        s.y = anchor.y + dy;
        SetWindowPos(h, nullptr, s.x, s.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
      }
    }
    return 0;
  case WM_LBUTTONUP:
    if (drag || painting)
      record(gesture);
    if (painting) {
      ReleaseCapture();
      save();
      return 0;
    }
    if (drag) {
      drag = false;
      ReleaseCapture();
      if (!moved)
        petEnd = clockMs() + 1100;
      else
        save();
      render();
    }
    return 0;
  case WM_CAPTURECHANGED:
    drag = false;
    return 0;
  case WM_HOTKEY:
    gesture = capture();
    if (w == 1) {
      s.locked = !s.locked;
      lockMode();
      save();
    } else
      paused = !paused;
    record(gesture);
    refreshPanel();
    render();
    return 0;
  case WM_RBUTTONUP:
    openPanel();
    return 0;
  case WM_APP + 1:
    if (a == WM_RBUTTONUP || a == WM_LBUTTONUP)
      openPanel();
    return 0;
  case WM_APP + 2:
    home();
    refreshPanel();
    render(true);
    return 0;
  case WM_DESTROY:
    study::generation++;
    save();
    reach::stop();
    gif.clear();
    Shell_NotifyIcon(NIM_DELETE, &tray);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProc(h, msg, w, a);
}
int preview() {
  Bitmap sheet(1080, 640, PixelFormat32bppPARGB);
  {
    Graphics g(&sheet);
    g.Clear(col(0xffedce));
    for (int i = 0; i < 6; i++) {
      auto state = g.Save();
      g.TranslateTransform((i % 3) * 360.f, (i / 3) * 320.f);
      coat(i);
      s.l.theme = i;
      s.l.suit = i;
      Frame f = {};
      f.dx = i - 3;
      f.key = i == 0 ? 98 : i == 1 ? 39 : 0;
      f.music = i == 1;
      f.sleep = i == 2;
      f.pet = i == 3;
      f.mouse = i == 4;
      f.pad = i == 5 ? 4097 : 0;
      Art{g}.sky(extra.backdrop, f.phase / 1000.f);
      Art{g}.draw(f);
      Art{g}.nameTag(extra.name);
      if (studying)
        Art{g}.timerTag(f.studySeconds, studyPaused || study::resting);
      if (f.notice)
        Art{g}.noticeTag();
      g.Restore(state);
    }
  }
  CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
  return sheet.Save(L"preview.png", &png, nullptr);
}
#include "checks.hpp"
#include "collection.hpp"
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR arg, int) {
  SetProcessDPIAware();
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  GdiplusStartupInput input;
  ULONG_PTR token;
  GdiplusStartup(&token, &input, nullptr);
  // Run diagnostics before the single-instance check or background input
  // registration. Test files are written into the working directory.
  if (!wcscmp(arg, L"--test")) {
    if (!testReach())
      return 31;
    if (!study::test())
      return 32;
    if (!testLayout())
      return 5;
    home();
    coat(4);
    s.l.dots[0] = {160, 80, 5, 0, ink};
    s.l.count = 1;
    GetFullPathName(L"test-mycat.ini", MAX_PATH, file, nullptr);
    save();
    Settings test;
    bool ok = GetPrivateProfileStruct(L"MYCAT", L"settings", &test, sizeof(test), file) &&
              test.l.count == 1 && test.l.dots[0].color == ink && test.l.coat == 4;
    return ok ? 0 : 3;
  }
  if (!wcscmp(arg, L"--icon")) {
    Bitmap ic(256, 256, PixelFormat32bppPARGB);
    {
      Graphics g(&ic);
      g.ScaleTransform(1.6, 1.6);
      g.TranslateTransform(-100, -10);
      Art{g}.draw({});
    }
    CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
    return ic.Save(L"icon.png", &png, nullptr);
  }
  if (!wcscmp(arg, L"--media-test")) {
    if (!gif.open(L"sample.gif") || gif.ends.size() < 2 || gif.select(gif.start) != 0 ||
        gif.select(gif.start + gif.ends[0]) != 1)
      return 62;
    Bitmap b(480, 360, PixelFormat32bppPARGB);
    {
      Graphics g(&b);
      gif.draw(g);
      reach::draw(g, {133, 162}, {120, 210}, {445, 44}, 1, 1, true);
    }
    gif.clear();
    return b.GetLastStatus() != Ok;
  }
  if (!wcscmp(arg, L"--motion-test"))
    return motionTest();
  if (!wcscmp(arg, L"--collection"))
    return collection();
  if (!wcscmp(arg, L"--feature-test"))
    return featureTest();
  if (!wcscmp(arg, L"--gui-test"))
    return testPanel();
  if (!wcscmp(arg, L"--preview"))
    return preview();
  if (HWND other = FindWindow(L"MyCatWindowV1", nullptr)) {
    PostMessage(other, WM_APP + 2, 0, 0);
    return 0;
  }
// The standalone build can run from a read-only folder. Its preferences
// belong to the current Windows user.
#ifdef MYCAT_SINGLE
  wchar_t local[MAX_PATH] = {};
  if (FAILED(
          SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA | CSIDL_FLAG_CREATE, nullptr, 0, local)) ||
      wcslen(local) + 20 >= MAX_PATH)
    return 2;
  wcscpy(file, local);
  wcscat(file, hasPortraitPack() ? L"\\MyCat" : L"\\MyCatOSS");
  if (!CreateDirectoryW(file, nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
    return 2;
  wcscat(file, L"\\MyCat.ini");
#else
  GetModuleFileName(nullptr, file, MAX_PATH);
  wcscpy(wcsrchr(file, L'\\') + 1, L"MyCat.ini");
#endif
  int plan[3]{};
  if (GetPrivateProfileStruct(L"MYCAT", L"plan", plan, sizeof plan, file)) {
    study::minutes = clamp(plan[0], 0, 240);
    study::restMinutes = clamp(plan[1], 1, 120);
    study::rounds = clamp(plan[2], 1, 30);
  }
  if (readExtras(file,extra)) {
    green = extra.backdrop == 1;
  }
  if (extra.backdrop == 6) {
    wchar_t p[MAX_PATH]{};
    GetPrivateProfileStruct(L"MYCAT", L"gif", p, sizeof p, file);
    p[MAX_PATH - 1] = 0;
    if (!*p || !gif.open(p))
      extra.backdrop = 0;
  }
  english = GetPrivateProfileInt(L"MYCAT", L"English", 0, file) != 0;
  WNDCLASS wc = {};
  wc.hInstance = inst;
  wc.lpfnWndProc = proc;
  wc.lpszClassName = L"MyCatWindowV1";
  wc.hIcon = LoadIcon(inst, MAKEINTRESOURCE(1));
  wc.hCursor = LoadCursor(nullptr, IDC_HAND);
  RegisterClass(&wc);
  win = CreateWindowEx(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
                       wc.lpszClassName, L"MyCat", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, inst,
                       nullptr);
  if (!win)
    return 1;
  home();
  Settings tmp;
  if (readSettings(tmp) && valid(tmp.l) && tmp.size >= 150 && tmp.size <= 600 &&
      unsigned(tmp.sound) < 6 && unsigned(tmp.volume) <= 100 && tmp.alpha >= 51 &&
      tmp.alpha <= 255) {
    s = tmp;
    POINT mid = {s.x + s.size / 2, s.y + s.size / 2};
    if (!MonitorFromPoint(mid, MONITOR_DEFAULTTONULL))
      home();
  }
  lockMode();
  tray.hWnd = win;
  tray.uID = 1;
  tray.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
  tray.uCallbackMessage = WM_APP + 1;
  tray.hIcon = wc.hIcon;
  wcscpy(tray.szTip, tr(L"MyCat • قطتي", L"MyCat • Desktop pet"));
  {
    Bitmap icon(64, 64, PixelFormat32bppPARGB);
    {
      Graphics g(&icon);
      g.ScaleTransform(.4, .4);
      g.TranslateTransform(-100, -15);
      Art{g}.draw({}, true);
    }
    icon.GetHICON(&tray.hIcon);
  }
  taskbar = RegisterWindowMessage(L"TaskbarCreated");
  Shell_NotifyIcon(NIM_ADD, &tray);
  RegisterHotKey(win, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'L');
  RegisterHotKey(win, 2, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'P');
  // Request background keyboard and mouse events so the pet can respond
  // without taking focus from the application the user is working in.
  RAWINPUTDEVICE devices[] = {{1, 6, RIDEV_INPUTSINK, win}, {1, 2, RIDEV_INPUTSINK, win}};
  if (!RegisterRawInputDevices(devices, 2, sizeof(devices[0])))
    MessageBox(
        win, tr(L"تعذر تشغيل تفاعل الكيبورد والماوس", L"Keyboard and mouse input is unavailable."),
        L"MyCat", 0);
  frameTimer = CreateWaitableTimerExW(nullptr, nullptr, 2, TIMER_ALL_ACCESS);
  render(true);
  ShowWindow(win, SW_SHOWNOACTIVATE);
  if (!IsWindowVisible(win))
    ShowWindow(win, SW_SHOWNOACTIVATE);
  if (extra.hideSleeping && s.sleep) {
    LASTINPUTINFO info = {sizeof(info)};
    GetLastInputInfo(&info);
    if (hideForSleep(shouldSleep(GetTickCount() - info.dwTime, clockMs() >= padEnd)))
      ShowWindow(win, SW_HIDE);
  }
  // render() also starts the adaptive frame timer.
  if (hasPortraitPack() && !wcscmp(arg, L"--special"))
    ui::page = 9;
  if (ui::page == 9 || !wcscmp(arg, L"--settings"))
    openPanel();
  MSG message = {};
  while (message.message != WM_QUIT) {
    DWORD event = MsgWaitForMultipleObjectsEx(frameTimer ? 1 : 0, &frameTimer, INFINITE,
                                              QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    if (frameTimer && event == WAIT_OBJECT_0)
      render();
    if (event == WAIT_FAILED)
      break;
    for (int i = 0; i < 64 && PeekMessage(&message, nullptr, 0, 0, PM_REMOVE); i++) {
      if (message.message == WM_QUIT)
        break;
      TranslateMessage(&message);
      DispatchMessage(&message);
    }
  }
  if (frameTimer)
    CloseHandle(frameTimer);
  if (meter)
    meter->Release();
  portraits.release();
  delete board;
  GdiplusShutdown(token);
  CoUninitialize();
  return 0;
}
