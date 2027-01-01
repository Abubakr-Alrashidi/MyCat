// SPDX-License-Identifier: MIT
// Both the clipped desktop canvas and the temporary reach window use the
// same shoulder, elbow, cuff and fingertip. One limb is drawn exactly once.
static PointF posture(const Frame &f, const Shape &sh) {
  if (f.animated)
    return {(f.lean + f.roll * .46f) * (1 - f.rest), (f.sink + f.bounce * .54f) * (1 - f.rest)};
  float lean = 0, dip = 0;
  for (int side : {-1, 1}) {
    Paw p = f.hands[side > 0];
    if (!p.x)
      p = goal(f, side);
    auto idle = restingPaw(sh, side);
    lean += (p.x - idle.x) * .055f;
    dip += max(0.f, p.y - idle.y) * .042f;
  }
  return {(lean + f.roll * .8f) * (1 - f.rest), (dip + f.bounce * .66f) * (1 - f.rest)};
}
static PointF shoulder(const Frame &f, int side) {
  auto sh = figure(s.l);
  auto shift = posture(f, sh);
  if (paws::rigged(s.l.animal))
    return actorPose(f).map(paws::bind(s.l.animal, side).socket());
  if (original(s.l.animal)) {
    int index = s.l.animal - 12;
    float cx[] = {179, 181, 181, 156};
    float cy[] = {175, 177, 180, 188};
    float spacing[] = {54, 51, 55, 55};
    return {cx[index] + side * spacing[index] + shift.X, cy[index] + shift.Y + (f.lift ? -14 : 0)};
  }
  float x = 180 + side * (sh.shoulders - 10) + shift.X;
  bool draped = s.l.suit >= 7 && s.l.suit <= 18;
  if (draped)
    x = 180 + side * (sh.hips * .68f) + shift.X;
  float y = (draped ? 184 : 162) + shift.Y;
  return {x + (166 + side * 47 - x) * f.rest, (f.lift ? -14.f : 0.f) + y + (209 - y) * f.rest};
}
void limb(PointF a, PointF b, int side, float reach = 0, bool touch = false, float nap = 0,
          float pressure = 0) {
  const Look &l = s.l;
  if (paws::rigged(l.animal)) {
    // The cross-window study overlay uses the same arm and toes.
    auto &rig = paws::rig(l.animal);
    if (rig.leg[side > 0].texels.empty())
      if (auto source = portraitSurface(l.animal))
        rig.load(l.animal, *source);
    paws::draw(g, l.animal, side, a, b, 0, 1, reach, touch ? 1.f : 0.f);
    return;
  }
  bool flipper = l.animal == 12 || l.animal == 15;
  if (nap > .64f && !original(l.animal)) {
    // Settle into two oval, side-by-side front paws. The hidden upper arms
    // tuck behind the cheeks instead of crossing the face.
    U color = l.paw;
    float pad = 1 + proportion(l, 2) * .05f;
    auto st = g.Save();
    g.TranslateTransform(b.X, b.Y);
    g.RotateTransform(side * 4.f);
    g.ScaleTransform(pad, pad);
    shape({O, 0, 0, 20, 12}, mix(color, white, 15), 1.7f, mix(color, ink, 60), color);
    for (int d : {-1, 1})
      line(d * 6, 6, d * 6, 10, mix(color, ink, 33), 1.1f);
    g.Restore(st);
    return;
  }
  U base = tone(l.body, l.fur), paw = l.paw;
  U edge = mix(base, ink, 44);
  float size = (1 + proportion(l, 2) * .065f) * (flipper ? 1.09f : 1.f);
  bool school = l.animal == 13, festival = l.animal == 14;
  if (school || festival)
    size = 1.17f;
  if (l.animal == 12 && reach == 0) {
    auto rest = restingPaw(figure(l), side);
    float show = clamp((b.Y - rest.y) / 11.f, 0.f, 1.f);
    if (show < .09f)
      return;
    // Retract into the existing paw before vanishing. Shrinking the width
    // alone leaves a thread across the animal's coat between key strokes.
    b.X = a.X + (b.X - a.X) * show;
    b.Y = a.Y + (b.Y - a.Y) * show;
    size *= .65f + .35f * show;
  }
  float dx = b.X - a.X, dy = b.Y - a.Y;
  float len = max(1.f, hypotf(dx, dy));
  float bend = side * (min(8.f, len * .14f) + min(56.f, len * .18f) * reach);
  auto point = [&](float t, float d) {
    float arc = 4 * t * (1 - t);
    return PointF(a.X + t * dx + arc * bend + d * dy / len,
                  a.Y + t * dy + arc * reach * 17.f - d * dx / len);
  };
  float w = size * (15 + nap * .5f), end = size * (flipper ? 16 : 11.7f);
  GraphicsPath p;
  p.AddBezier(point(0, -w), point(.28f, -w), point(.71f, -end), point(1, -end));
  p.AddBezier(point(1, -end), point(1 + end * 1.25f / len, -end), point(1 + end * 1.25f / len, end),
              point(1, end));
  p.AddBezier(point(1, end), point(.71f, end), point(.28f, w), point(0, w));
  // Round ends follow the tangent, including very short tucked arms.
  auto q = point(0, w), r = point(0, -w);
  float ax = dx * w / len * 1.2f, ay = dy * w / len * 1.2f;
  p.AddBezier(q, PointF(q.X - ax, q.Y - ay), PointF(r.X - ax, r.Y - ay), r);
  p.CloseFigure();
  U shadow = mix(base, ink, 10);
  if (l.animal == 12) {
    if (auto source = portraitSurface(l.animal)) {
      TextureBrush texture(source, WrapModeTileFlipXY, 464, 271, 70, 67);
      texture.TranslateTransform(a.X - 14, a.Y - 16);
      texture.ScaleTransform(.76f, .76f);
      g.FillPath(&texture, &p);
      Pen pen(Color(86, 58, 44, 69), 1);
      g.DrawPath(&pen, &p);
    }
    return;
  }
  bool sleeved = l.suit && nap < .72f && len > 19;
  paint(p, mix(base, white, 5),
        sleeved                ? 0.f
        : (school || festival) ? 3.2f
                               : 1.6f,
        (school || festival) ? 0x1d1522 : mix(edge, base, 34), shadow);
  if (school || festival) {
    auto cuff = point(clamp(1 - 15 * size / len, 0.f, .98f), 0);
    auto st = g.Save();
    g.TranslateTransform(cuff.X, cuff.Y);
    g.RotateTransform(atan2f(-dx, dy) * 57.29578f);
    if (festival) {
      shape({M, -21, -18, L, 21, -18, L, 26, 2, Q, 0, -2, -26, 2, Z}, base, 2.5f, ink);
      for (int i : {-2, -1, 0, 1, 2})
        oval(i * 10, 2, 7, 5, 0xffefe6);
      jewel(0, -11, .6f, 0xffd898);
    } else {
      shape({M, -18, -13, L, 18, -13, L, 19, 0, L, 10, 5, L, 0, -1, L, -10, 5, L, -19, 0, Z},
            0xffebba, 2, ink);
    }
    g.Restore(st);
  }
  if (l.pattern == 4 || l.coat == 19 || l.animal == 3 || l.animal == 6) {
    LinearGradientBrush fade(a, b, Color(0, GetBValue(paw), GetGValue(paw), GetRValue(paw)),
                             col(paw));
    REAL values[] = {0, 0, 1, 1}, locations[] = {0, .28f, .84f, 1};
    fade.SetBlend(values, locations, 4);
    fade.SetWrapMode(WrapModeTileFlipXY);
    g.FillPath(&fade, &p);
  }
  if (sleeved) {
    float u = clamp(min(1 - 15 * size / len, 52 * size / len), .01f, .7f);
    U c = clothTone(l.suit), trim = l.suit == 1 || l.suit == 6 ? 0x92ded4
                                    : l.suit >= 12             ? 0xffe3b3
                                                               : white;
    auto st = g.Save();
    g.SetClip(&p, CombineModeIntersect);
    GraphicsPath panel;
    panel.AddLine(point(-60 / len, -80), point(u, -80));
    panel.AddLine(point(u, 80), point(-60 / len, 80));
    panel.CloseFigure();
    paint(panel, mix(c, white, 10), 0, ink, c);
    auto p1 = point(u, -w), p2 = point(u, w);
    line(p1.X, p1.Y, p2.X, p2.Y, trim, 6);
    if (u * len > 18) {
      p1 = point(u - 8 / len, -w);
      p2 = point(u - 8 / len, w);
      line(p1.X, p1.Y, p2.X, p2.Y, trim, 1.7f);
    }
    g.Restore(st);
    Pen seam(Color(65, 33, 25, 43), 1.1f);
    g.DrawPath(&seam, &p);
  }
  auto wrist = g.Save();
  g.TranslateTransform(b.X, b.Y);
  float angle = atan2f(-dx, dy) * 57.29578f;
  // Keep the toes facing the key. The pad widens on contact and rebounds.
  g.RotateTransform(angle * (1 - nap) * (reach > 0 || flipper ? 1.f : .41f));
  g.ScaleTransform(size * (1 + pressure * .052f), size * (touch ? .84f : 1.f - pressure * .085f));
  if (flipper) {
    shape({M, -14, -7, Q, -17, 6, -12, 14, Q, 0, 21, 13, 12, Q, 18, 7, 14, -7}, paw, 1.5f, edge,
          mix(paw, ink, 10));
    for (int k : {-1, 1})
      curve(k * 4, 5, k * 5, 7, k * 6, 11, k * 6, 14, edge, 1);
  } else {
    shape({O, 0, 1, 14, 12}, mix(paw, white, 10), 0, ink, mix(paw, ink, 7));
    curve(-13, 5, -10, 16, 10, 16, 13, 5, mix(paw, ink, 37), 1.5f);
    if (l.animal < 11)
      for (int k : {-1, 1})
        curve(k * 4, 12, k * 4, 10, k * 4, 9, k * 4, 8, mix(paw, ink, 28), 1.1f);
  }
  g.Restore(wrist);
}
void quilt(float nap, U c, U edge) {
  auto st = g.Save();
  g.TranslateTransform(165, 232);
  g.ScaleTransform(nap, nap);
  shape({M,   -114, 1,  Q,   -124, -23, -95, -44, Q,   -39, -22, 0,
         -31, Q,    63, -46, 94,   -59, Q,   130, -32, 116, 1,   Z},
        mix(c, white, 33), 1.6f, edge, mix(c, edge, 25));
  curve(-94, -41, -32, -15, 27, -30, 94, -55, white, 7);
  for (int i = 0; i < 6; i++)
    jewel(-88 + i * 35, -14 - 12 * (i == 5), .55f, white);
  g.Restore(st);
}
void sleepMarks(float nap, float breath) {
  auto st = g.Save();
  g.TranslateTransform(259, 111 + breath * 3);
  g.ScaleTransform(nap, nap);
  for (int i = 0; i < 3; i++) {
    auto one = g.Save();
    g.TranslateTransform(20 * i, -22 * i);
    g.RotateTransform(i * 12.f - 12);
    float u = 10 + i * 2;
    for (int b : {0, 1}) {
      U c = b ? 0xfffaed : 0x534473;
      float w = b ? 2.6f : 5.7f;
      line(0, 0, u, 0, c, w);
      line(u, 0, 0, u, c, w);
      line(0, u, u, u, c, w);
    }
    g.Restore(one);
  }
  g.Restore(st);
}
