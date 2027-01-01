// SPDX-License-Identifier: MIT
// Connect the nape, sloping shoulders and seated haunches in one path.
// Both paws use separate, continuously animated targets.
void seated(Shape sh, const Look &l, U body, U m, Frame f) {
  float w = sh.hips, u = sh.shoulders;
  GraphicsPath outline;
  outline.AddBezier(180.f, 93.f, 180 - u, 84.f, 180 - u + 1, 117.f, 180 - u - 6, 133.f);
  outline.AddBezier(180 - u - 6, 133.f, 180 - w - 2, 166.f, 180 - w - 6, 199.f, 180 - w + 7, 216.f);
  outline.AddBezier(180 - w + 7, 216.f, 180 - w + 21, 236.f, 180 + w - 21, 236.f, 180 + w - 7, 216.f);
  outline.AddBezier(180 + w - 7, 216.f, 180 + w + 6, 199.f, 180 + w + 2, 166.f, 180 + u + 6, 133.f);
  outline.AddBezier(180 + u + 6, 133.f, 180 + u - 1, 117.f, 180 + u, 84.f, 180.f, 93.f);
  outline.CloseFigure();
  paint(outline, mix(body, white, 6), 1.8f, mix(body, ink, 65), mix(body, ink, 5));
  auto clip = g.Save();
  g.SetClip(&outline, CombineModeIntersect);
  if (l.pattern == 1 || l.chest != automatic) {
    GraphicsPath bib;
    bib.AddBezier(151, 110, 151, 144, 132, 182, 150, 208);
    bib.AddBezier(150, 208, 157, 222, 203, 222, 210, 208);
    bib.AddBezier(210, 208, 228, 182, 209, 144, 209, 110);
    bib.CloseFigure();
    path(bib, tone(l.chest, m));
  }
  if (l.animal == 3)
    curve(95, 141, 134, 157, 226, 157, 265, 141, l.paw, 31);
  if (l.animal == 9)
    oval(180, 181, w * .57f, 43, tone(l.chest, 0xfff7e9));
  if (l.animal == 6) {
    GraphicsPath collar;
    collar.AddBezier(119, 118, 129, 155, 156, 151, 180, 187);
    collar.AddBezier(180, 187, 204, 151, 231, 155, 241, 118);
    collar.CloseFigure();
    path(collar, tone(l.chest, white));
  }
  for (int a : {-1, 1}) {
    if (l.pattern == 2)
      for (int j = 0; j < 3; j++) {
        float x = 180 + a * (w - 10 + j * 4);
        curve(x, 152 + j * 15, x - 7 * a, 155 + j * 15, x - 15 * a, 155 + j * 15, x - 22 * a,
              152 + j * 15, m, 6 - j * .8f);
      }
    if (l.pattern == 3)
      oval(180 + a * (w - 2), a > 0 ? 189 : 137, 26, 37, a > 0 ? m : 0x403645);
    Pen haunch(Color(62, 51, 33, 38), 1.5f);
    g.DrawBezier(&haunch, 180 + a * (w - 13), 179.f, 180 + a * (w - 31), 174.f, 180 + a * (w - 36),
                 208.f, 180 + a * (w - 30), 221.f);
  }
  g.Restore(clip);
  for (int a : {-1, 1}) {
    float x = 180 + a * (w - 21);
    oval(x, 223 + f.lift * 8, 15, 10, tone(l.feet, l.paw), 1.5f);
  }
}
void animalFace(GraphicsPath &head, int animal) {
  // A round panda skull, the raccoon's taper and the hamster's full
  // cheek pouches are three distinct uninterrupted outlines.
  if (animal == 3) {
    trace(head, {M,   180, 35,  C,   128, 32,  100, 62, 100, 94,  C,  100, 134, 136, 147, 180,
                 147, C,   224, 147, 260, 134, 260, 94, C,   260, 62, 232, 32,  180, 35,  Z});
  } else if (animal == 6) {
    trace(head, {M,  180, 34,  C,   136, 34,  119, 53,  108, 82,  Q,   103, 91,  101,
                 98, C,   101, 116, 157, 146, 180, 146, C,   203, 146, 259, 116, 259,
                 98, Q,   257, 91,  252, 82,  C,   241, 53,  224, 34,  180, 34,  Z});
  } else {
    trace(head, {M,   180, 43,  C,   133, 42,  125, 57,  116, 82,  C,   96,  91,  95,  114, 108,
                 126, C,   123, 143, 153, 142, 180, 142, C,   207, 142, 237, 143, 252, 126, C,
                 265, 114, 264, 91,  244, 82,  C,   235, 57,  227, 42,  180, 43,  Z});
  }
}
void catFace(GraphicsPath &head, Shape sh, float flick) {
  float tip = 116 - flick * 7, y = 22 + sh.ear;
  head.AddBezier(109.f, 84.f, 106.f, 64.f, tip - 6, y + flick * 6, tip, y + flick * 6);
  head.AddBezier(tip, y + flick * 6, tip + 6, y - 5 + flick * 6, 142.f, 36.f, 151.f, 42.f);
  head.AddBezier(151, 42, 169, 36, 192, 36, 209, 42);
  head.AddBezier(209.f, 42.f, 220.f, 32.f, 238.f, y - 4, 244.f, y);
  head.AddBezier(244.f, y, 250.f, y, 254.f, 65.f, 251.f, 84.f);
  if (sh.tuft) {
    head.AddBezier(251, 84, 252, 98, 268, 103, 251, 115);
    head.AddBezier(251, 115, 217, 148, 143, 148, 109, 115);
    head.AddBezier(109, 115, 92, 103, 108, 98, 109, 84);
  } else {
    head.AddBezier(251, 84, 259, 118, 227, 133, 180, 134);
    head.AddBezier(180, 134, 133, 133, 101, 118, 109, 84);
  }
}
// Six fitted garments. Keep the shoulders inside the same seam as the moving sleeve.
void jacket(int style, U c) {
  GraphicsPath cloth;
  cloth.AddBezier(128, 123, 103, 132, 104, 175, 107, 199);
  cloth.AddBezier(107, 199, 122, 218, 238, 218, 253, 199);
  cloth.AddBezier(253, 199, 256, 175, 257, 132, 232, 123);
  cloth.CloseFigure();
  path(cloth, c, 1.8f);
  auto st = g.Save();
  g.SetClip(&cloth, CombineModeIntersect);
  U trim = style == 1 || style == 6 ? 0x98e2db : style == 3 ? 0xf4cfe7 : 0xffedcd;
  if (style == 1 || style == 6) {
    for (int y : {151, 175, 199})
      curve(101, y, 140, y + 10, 220, y + 10, 259, y, trim, 8);
  }
  if (style == 2 || style == 3) {
    box(152, 177, 56, 23, 10, style == 2 ? 0x499e93 : 0x7553b7);
    curve(154, 184, 165, 187, 195, 187, 206, 184, trim, 2);
    for (int a : {-1, 1}) {
      line(180 + a * 15, 141, 180 + a * 12, 165, trim, 3);
      oval(180 + a * 12, 165, 3, 4, gold);
    }
  } else if (style >= 4) {
    line(180, 144, 180, 211, trim, 4);
    box(176, 151, 8, 13, 3, gold, 1);
    for (int a : {-1, 1})
      line(180 + a * 18, 197, 180 + a * 39, 186, trim, 3);
    if (style == 5)
      for (int x : {140, 200})
        for (int y : {158, 180})
          flake(x, y, 6, trim);
  }
  curve(102, 196, 134, 212, 226, 212, 258, 196, trim, 6);
  g.Restore(st);
  curve(125, 125, 131, 152, 229, 152, 235, 125, trim, 11);
  if (style == 2 || style == 3)
    curve(115, 132, 133, 163, 227, 163, 245, 132, c, 10);
}
// Species-specific masks, fur breaks and muzzle details, clipped to the face.
void markings(const Look &l) {
  int n = l.animal;
  U m = l.mark;
  for (int a : {-1, 1}) {
    auto state = g.Save();
    g.TranslateTransform(180, 0);
    g.ScaleTransform(float(a), 1);
    if (n == 6) {
      GraphicsPath cheek;
      cheek.AddBezier(0, 121, 21, 117, 52, 93, 85, 91);
      cheek.AddLine(85, 91, 79, 151);
      cheek.AddLine(79, 151, 0, 151);
      cheek.CloseFigure();
      path(cheek, 0xfff4df);
      curve(20, 65, 28, 61, 37, 61, 44, 64, white, 3.1f);

    } else if (n == 3) {
      oval(32, 90, 21, 26, m);
      oval(16, 120, 18, 13, 0xfff9ee);
    } else if (n == 9) {
      oval(47, 119, 33, 23, m);
      oval(16, 123, 22, 18, m);
      oval(52, 110, 11, 5, 0xf4ae9d);
      for (int i : {0, 1, 2})
        oval(28 + i * 6, 115 + i % 2 * 4, 1.3f, 1.3f, 0xe59884);
    }
    g.Restore(state);
  }
}
