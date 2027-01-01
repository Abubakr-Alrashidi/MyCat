// SPDX-License-Identifier: MIT
enum Layer { Head, Torso, Mantle, Tail };
static bool vectorPet(int n) { return n == 1 || n == 2 || n == 4 || n == 5 || n == 7 || n == 8; }
void coatDetail(const Look &l) {
  if (l.pattern == 2 && l.animal != 8) {
    for (int sign : {-1, 0, 1})
      curve(181 + sign * 25, 49, 181 + sign * 24, 72, 181 + sign * 20, 81, 181 + sign * 19,
            87 - abs(sign) * 5, l.mark, 10);
  }
  if (l.pattern == 1 && l.animal != 1 && l.animal != 2)
    oval(182, 190, 33, 30, l.mark);
  if (l.pattern == 3) {
    oval(116, 85, 48, 46, l.mark);
    oval(230, 65, 24, 26, l.mark);
  }
  if (l.pattern == 4 || l.coat == 19)
    for (int side : {-1, 1})
      oval(181 + side * 44, 134, 34, 37, l.mark);
  auto st = g.Save();
  g.TranslateTransform(181, 134);
  g.ScaleTransform(1 / .81f, 1 / .758f);
  g.TranslateTransform(-180, -91);
  dots(l);
  g.Restore(st);
}
#ifdef MYCAT_COMMUNITY
#include "community.hpp"
#else
#include "illustrations.hpp"
#endif
void originalHead(const Look &l, const Frame &f) {
  auto state = g.Save();
  g.TranslateTransform(180, 91);
  g.ScaleTransform(.81f, l.animal == 4 ? .68f : l.animal == 2 ? .724f : .758f);
  g.TranslateTransform(-181, -134);
  illustration(l.animal, Head, l, f, 0, 0);
  g.Restore(state);
}
void originalBody(const Shape &sh, const Look &l, const Frame &f, U body) {
  auto state = g.Save();
  g.TranslateTransform(180, 230);
  g.ScaleTransform(sh.hips / 87, 1.045f);
  g.TranslateTransform(-182, -292);
  illustration(l.animal, Torso, l, f, body, 0);
  if ((l.chest != automatic || l.pattern == 1) && l.animal != 1 && l.animal != 2 && l.animal != 4) {
    shape({M,   149, 211, Q, 181, 184, 212, 212, C,   237, 274, 213,
           284, 181, 284, C, 149, 284, 128, 268, 149, 211, Z},
          tone(l.chest, l.mark));
  }
  g.Restore(state);
}
static U clothTone(int suit) {
  static const U fabrics[] = {0,        0x278b94, 0x69c1ad, 0x8e76d6, 0x468cca, 0xe69045, 0x365781,
                              0x86b9df, 0xbc9ae1, 0x488e87, 0xf2ac60, 0xe8889c, 0xa97c57, 0x975467,
                              0xe297a4, 0xbc846c, 0x81a9c6, 0x839073, 0x53466f, 0x283753, 0xb63d51};
  return fabrics[suit];
}
void garment(const Look &l, const Frame &f) {
  int suit = l.suit;
  U c = clothTone(suit);
  if (!suit)
    return;
  if (suit <= 6) {
    jacket(suit, c);
    return;
  }
  if (suit <= 11) {
    cape(suit, f.bob + f.roll);
    return;
  }
  if (suit <= 17) {
    int style[] = {1, 2, 4, 5, 7, 8};
    auto st = g.Save();
    g.TranslateTransform(180, 139);
    g.ScaleTransform(.88f, .90f);
    g.TranslateTransform(-182, -197);
    illustration(style[suit - 12], Mantle, l, f, 0, 0);
    g.Restore(st);
    return;
  }
  if (suit == 18) {
    shape({M,   115, 125, Q, 178, 143, 244, 124, C, 248, 155, 287, 184, 272, 197, Q, 241,
           222, 181, 163, Q, 126, 217, 88,  199, C, 74,  189, 109, 153, 115, 125, Z},
          0x403756, 2, 0x332b46, 0x675990);
    shape({M, 91, 193, Q, 122, 208, 181, 157, Q, 241, 210, 269, 192}, none, 7, 0xffebcd);
    curve(112, 131, 130, 159, 220, 161, 247, 130, 0xffead4, 13);
    for (int i : {-1, 1}) {
      line(180 + 3 * i, 151, 180 + 10 * i, 178 + i * 4, 0xfee9cb, 3);
      oval(180 + 10 * i, 179 + i * 4, 7, 7, 0xffeddb, 1.4f);
      jewel(180 + 62 * i, 170, .62f, 0xffdc8f);
    }
    jewel(138, 165, .9f, 0xffcf73);
    oval(221, 165, 10, 10, 0xffd077);
    oval(225, 161, 9, 9, 0x52466e);
  } else {
    shape({M,   120, 129, Q,   180, 157, 240, 129, Q,   259, 182, 249,
           209, Q,   179, 225, 111, 209, Q,   99,  177, 120, 129, Z},
          mix(c, white, 12), 2, ink, c);
    for (int i : {-1, 1}) {
      auto st = g.Save();
      g.TranslateTransform(180, 0);
      g.ScaleTransform(i, 1);
      shape({M, 0, 152, L, 59, 131, Q, 61, 154, 39, 168, L, 0, 153, Z}, 0xffefd4, 1.6f);
      curve(1, 155, 14, 146, 26, 143, 45, 145, 0xd9ad58, 3);
      shape({M, 0, 156, Q, 40, 135, 26, 170, L, 5, 163, L, 12, 185, L, 0, 177, Z},
            suit == 19 ? 0xbc4966 : 0x38305c, 1.5f);
      g.Restore(st);
    }
    oval(180, 157, 8, 8, gold, 1.5f);
    line(175, 159, 185, 159, ink, 1.7f);
    curve(110, 200, 160, 213, 200, 213, 251, 200, 0xffdb98, 4);
  }
}
void flightGoggles() {
  curve(108, 72, 104, 11, 250, 2, 252, 69, 0x4e3945, 15);
  line(129, 38, 219, 30, 0x342633, 10);
  for (int a : {-1, 1}) {
    auto st = g.Save();
    g.TranslateTransform(180 + a * 30, 33 - a * 4);
    g.RotateTransform(a * 12);
    shape({O, 0, 0, 29, 19}, 0xffdf8d, 3, 0x3e3343, 0xde8e59);
    shape({O, 0, 0, 22, 13}, 0xe5d7ed, 1.8f, 0x372f43, 0x8d85ae);
    line(-8, 9, 5, -10, 0xe7e4f9, 3);
    line(-2, 10, 10, -8, 0xdad6ee, 1.3f);
    g.Restore(st);
  }
}
// The tail pivots at the hip and curls down as the pet settles.
void sweep(const Look &l, const Shape &sh, const Frame &f, U color, float nap) {
  int n = l.animal;

  float k = 1 + proportion(l, 3) * .083f;
  float root = 180 + min(110.f, sh.hips * .77f), start = 211;
  auto st = g.Save();
  g.TranslateTransform(root, start);
  float w = min(k, (350 - root) / 110.f);
  g.RotateTransform(f.tail * .58f + nap * 16);
  g.ScaleTransform(w, k * (1 - .54f * nap));
  if (n == 8 || n == 2 || n == 1 || n == 4) {
    if (n != 4)
      curve(-18, 0, -5, -6, 3, 1, 16, -3, color, 15);
    g.ScaleTransform(1.08f, .94f);
    g.TranslateTransform(-259, -267);
    illustration(n, Tail, l, f, 0, color);
  } else if (n == 6) {
    GraphicsPath p;
    trace(p,
          {M, -13, -5, C, 41, 6, 18, -63, 78, -74, C, 127, -85, 105, -24, 64, 4, Q, 41, 20, -13, 9, Z});
    paint(p, mix(color, white, 18), 2.1f, mix(color, ink, 50), color);
    g.SetClip(&p, CombineModeIntersect);
    for (int j : {0, 1, 2, 3})
      curve(22 + j * 20, -8 - j * 21, 40 + j * 20, -13 - j * 19, 48 + j * 18, -10 - j * 17, 55 + j * 19,
            23 - j * 20, l.mark, 12);
  } else if (n == 3 || n == 5 || n == 7 || n == 9) {
    g.TranslateTransform(10, -8);
    shape({M,  -13, 10, C,  -16, -15, 4,  -27, 18, -19, Q,   31, -17,
           28, -5,  Q,  34, 10,  16,  14, Q,   -4, 19,  -13, 10, Z},
          mix(color, white, 16), 1.7f, mix(color, ink, 45), color);
  } else {
    float tip = -56 + f.tail * .8f;
    GraphicsPath p;
    p.AddBezier(-18.f, -9.f, 40.f, 2.f, 35.f, tip - 15, 84.f, tip - 13);
    p.AddBezier(84.f, tip - 13, 108.f, tip - 11, 104.f, tip + 13, 84.f, tip + 11);
    p.AddBezier(84.f, tip + 11, 49.f, tip + 8, 57.f, 25.f, -18.f, 10.f);
    p.CloseFigure();
    paint(p, mix(color, white, 12), 2, mix(color, ink, 48), color);
    g.SetClip(&p, CombineModeIntersect);
    if (l.pattern == 2)
      for (int j : {0, 1, 2})
        line(31 + j * 11, -21 - j * 13, 59 + j * 11, -4 - j * 15, l.mark, 7);
    if (l.coat == 19 || l.pattern == 1)
      oval(93, tip, 19, 20, l.mark);
  }
  g.Restore(st);
}
