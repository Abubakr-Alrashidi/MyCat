// SPDX-License-Identifier: MIT
// Compact vector commands in pet coordinates. Source paths remain independent
// of Windows DPI. No runtime SVG parser, bitmaps or file dependencies.
enum Command { M = -101, L, Q, C, Z, O };
static constexpr U none = 0xffffffff;
static U mix(U a, U b, int t) {
  U out = 0;
  for (int shift : {0, 8, 16})
    out |= ((((a >> shift) & 255) * (100 - t) + ((b >> shift) & 255) * t) / 100) << shift;
  return out;
}
static void trace(GraphicsPath &p, initializer_list<float> nodes) {
  auto i = nodes.begin();
  float x = 0, y = 0;
  while (i < nodes.end()) {
    switch (int(*i++)) {
    case M:
      p.StartFigure();
      x = i[0];
      y = i[1];
      i += 2;
      break;
    case L:
      p.AddLine(x, y, i[0], i[1]);
      x = i[0];
      y = i[1];
      i += 2;
      break;
    case Q:
      p.AddBezier(x, y, (x + 2 * i[0]) / 3, (y + 2 * i[1]) / 3, (i[2] + 2 * i[0]) / 3,
                  (i[3] + 2 * i[1]) / 3, i[2], i[3]);
      x = i[2];
      y = i[3];
      i += 4;
      break;
    case C:
      p.AddBezier(x, y, i[0], i[1], i[2], i[3], i[4], i[5]);
      x = i[4];
      y = i[5];
      i += 6;
      break;
    case O:
      p.AddEllipse(i[0] - i[2], i[1] - i[3], 2 * i[2], 2 * i[3]);
      i += 4;
      break;
    case Z:
      p.CloseFigure();
      break;
    default:
      return;
    }
  }
}
void paint(GraphicsPath &p, U fill, float width = 0, U edge = ink, U bottom = none, int alpha = 255) {
  if (fill != none) {
    if (bottom == none || bottom == fill) {
      SolidBrush b(Color(alpha, GetBValue(fill), GetGValue(fill), GetRValue(fill)));
      g.FillPath(&b, &p);
    } else {
      RectF r;
      p.GetBounds(&r);
      LinearGradientBrush gradient(PointF(r.X, r.Y - 1), PointF(r.X, r.GetBottom() + 1), col(fill),
                                   col(bottom));
      gradient.SetWrapMode(WrapModeTileFlipXY);
      g.FillPath(&gradient, &p);
    }
  }
  if (width > 0) {
    Pen pen(Color(alpha, GetBValue(edge), GetGValue(edge), GetRValue(edge)), width);
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    pen.SetLineJoin(LineJoinRound);
    g.DrawPath(&pen, &p);
  }
}
void shape(initializer_list<float> data, U fill, float width = 0, U edge = ink, U bottom = none,
           int alpha = 255) {
  GraphicsPath p;
  trace(p, data);
  paint(p, fill, width, edge, bottom, alpha);
}
void mask(initializer_list<float> data) {
  GraphicsPath p;
  trace(p, data);
  g.SetClip(&p, CombineModeIntersect);
}
void pivot(float x, float y, float angle) {
  g.TranslateTransform(x, y);
  g.RotateTransform(angle);
  g.TranslateTransform(-x, -y);
}
void dots(const Look &l) {
  for (int i = 0; i < l.count; i++) {
    auto &q = l.dots[i];
    oval(q.x, q.y, q.r, q.r, q.color);
  }
}
void jewel(float x, float y, float scale, U color) {
  auto st = g.Save();
  g.TranslateTransform(x, y);
  g.ScaleTransform(scale, scale);
  shape({M, 0, -10, Q, 1, -2, 8, 0, Q, 1, 2, 0, 10, Q, -1, 2, -8, 0, Q, -1, -2, 0, -10, Z}, color);
  g.Restore(st);
}
void luminousEye(const Look &l, const Frame &f, float x, float y, int side, float r = 23) {
  auto st = g.Save();
  g.TranslateTransform(x, y);
  g.ScaleTransform(r / 23, r / 23);
  if (f.pet || f.sleep || f.closed || f.blink > .84f) {
    float h = f.pet ? -11 : 10;
    curve(-18, 1, -9, h, 9, h, 18, 1, mix(ink, l.fur, 10), 4.4f);
  } else {
    g.ScaleTransform(1, max(.08f, 1 - f.blink));
    shape({O, 0, 0, 23, 23}, mix(l.eye, white, 24), 2.1f, 0x35293c, l.eye);
    float u = f.dx * 1.05f - side * 1.3f, v = clamp(f.dy * .85f, -5.f, 5.4f);
    oval(u, v, 12.6f, 16.7f, 0x262130);
    oval(u - 4.6f, v - 8, 4.4f, 4.4f, 0xfff6e7);
    oval(u + 4, v + 7, 1.8f, 1.8f, 0xd4cbcf);
  }
  if (f.upset)
    line(-side * 15, -12, side * 20, -28, ink, 5);
  g.Restore(st);
}
void smile(const Frame &f, float x, float y, U c) {
  for (int a : {-1, 1}) {
    if (f.upset)
      curve(x, y + 4, x + a * 4, y + 4, x + a * 9, y + 8, x + a * 13, y + 11, c, 3);
    else if (f.pet)
      curve(x, y + 12, x + a * 9, y + 12, x + a * 15, y + 6, x + a * 16, y, c, 3.5f);
    else
      curve(x, y, x + a, y + 9, x + a * 10, y + 10, x + a * 14, y + 3, c, 2.7f);
  }
}
