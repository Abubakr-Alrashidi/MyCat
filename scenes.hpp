// SPDX-License-Identifier: MIT
// Drawing helpers inside Art. All paths share the same 360 x 320 coordinate
// system. The scene clock uses seconds, so slower systems do not slow the rain.
void flake(float x, float y, float r, U color) {
  for (int a = 0; a < 6; a++) {
    float u = cosf(a * 1.04719755f), v = sinf(a * 1.04719755f);
    line(x, y, x + u * r, y + v * r, color, r * .18f);
    for (int d : {-1, 1})
      line(x + u * r * .52f, y + v * r * .52f, x + (u * .74f + d * v * .21f) * r,
           y + (v * .74f - d * u * .21f) * r, color, r * .11f);
  }
}
// Only the weather changes. Submit all the rain streaks in one path.
void weather(int scene, float time) {
  auto saved = g.Save();
  g.SetSmoothingMode(SmoothingModeAntiAlias);
  GraphicsPath area;
  area.AddArc(0, 0, 48, 48, 180, 90);
  area.AddArc(312, 0, 48, 48, 270, 90);
  area.AddLine(360, 225, 0, 225);
  area.CloseFigure();
  g.SetClip(&area, CombineModeIntersect);
  GraphicsPath rain;
  if (scene == 2 || scene == 5) {
    for (int i = 0; i < 3; i++) {
      float x = fmodf(88 + 172 * i + time * (i + 2), 510) - 75;
      oval(x, 48 + 16 * i, 37, 10, white);
      oval(x - 12, 42 + 16 * i, 15, 14, white);
      oval(x + 9, 44 + 16 * i, 13, 11, white);
    }
  }
  for (int i = 0; i < 48; i++) {
    float speed = scene == 3 ? 176 + 44 * (i % 4) : scene == 2 ? 18 + 6 * (i % 5) : 4 + 2 * (i % 5);
    float y = fmodf(31 + i * 83 + speed * time, 264) - 14;
    float x = fmodf(400 + i * 137 + 10 * sinf(time + i) + (scene == 3 ? -y * .18f : 0), 360);
    if (scene == 3) {
      rain.StartFigure();
      rain.AddLine(x, y, x - 2.7f, y + 14);
    } else if (scene == 4) {
      if (i < 26)
        oval(x, abs((i * 43) % 107), 1.5f + sinf(time * 2 + i), 1.5f + sinf(time * 2 + i),
             0xffedca);
    } else
      oval(x, y, 1 + i % 3, 1 + i % 3, white);
  }
  if (scene == 3) {
    Pen drops(col(0xb8dfef), 1.3f);
    drops.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    g.DrawPath(&drops, &rain);
  }
  g.Restore(saved);
}
void sky(int scene, float time, bool still = false) {
  if (scene == 6) {
    gif.draw(g);
    return;
  }
  if (!scene)
    return;
  if (scene == 1) {
    SolidBrush greenBrush(col(0x00ff00));
    g.FillRectangle(&greenBrush, 0, 0, 360, 320);
    return;
  }
  auto state = g.Save();
  g.SetSmoothingMode(SmoothingModeAntiAlias);
  GraphicsPath window;
  for (int i = 0; i < 4; i++)
    window.AddArc(i == 1 || i == 2 ? 312 : 0, i >= 2 ? 272 : 0, 48, 48, 180 + i * 90, 90);
  window.CloseFigure();
  g.SetClip(&window, CombineModeIntersect);
  const U top[] = {0, 0, 0x7cabe0, 0x293f68, 0x35245f, 0xffbd77},
          bottom[] = {0, 0, 0xf6fcff, 0x90bcc9, 0xeb9aab, 0xffedaa};
  LinearGradientBrush skyBrush(PointF(0, 0), PointF(0, 320), col(top[scene]), col(bottom[scene]));
  g.FillPath(&skyBrush, &window);
  if (scene != 3) {
    oval(284, 62, 30, 30, scene == 5 ? 0xfff3b6 : 0xfff5da);
    if (scene == 4)
      oval(294, 53, 27, 27, 0x613e72);
  }
  if (scene == 2) {
    oval(98, 267, 256, 110, 0xc7e3f1);
    for (int i = 0; i < 10; i++) {
      float x = i * 42, y = 192 + (i * 23) % 43;
      for (int j = 0; j < 3; j++) {
        float r = 13 + j * 5, base = y - 55 + 18 * j;
        PointF pts[] = {{x, base - r * 1.7f}, {x - r, base + 7}, {x + r, base + 7}};
        SolidBrush tree(col(i % 2 ? 0x588ca0 : 0x487990));
        g.FillPolygon(&tree, pts, 3);
        pts[1].Y -= 10;
        pts[2].Y -= 10;
        SolidBrush frost(col(0xe1f7ff));
        g.FillPolygon(&frost, pts, 3);
      }
    }
    oval(182, 289, 248, 83, 0xeaf8ff);
  } else if (scene == 3 || scene == 4) {
    for (int i = 0; i < 13; i++) {
      int x = i * 30 - 6, y = 98 + (i * 73) % 102;
      box(x, y, 38, 245 - y, 3, i % 2 ? 0x334364 : 0x465879);
      for (int j = 0; j < 5; j++)
        if (y + 17 * j < 210)
          box(x + 6 + 12 * ((i + j) % 2), y + 9 + j * 17, 6, 9, 2,
              (i + j) % 3 ? 0xffd68e : 0x80a0bc);
    }
    if (scene == 3) {
      for (int x : {67, 294})
        line(x, 0, x, 240, 0x263651, 7);
      line(0, 81, 360, 81, 0x263651, 7);
    }
  }
  if (!still)
    weather(scene, time);
  U desk = scene == 2 ? 0xb6d8f5 : scene == 3 ? 0x6f708e : scene == 4 ? 0xaa7691 : 0xf3a95f;
  box(-4, 226, 368, 110, 6, desk);
  line(0, 226, 360, 226, white, 2);
  SolidBrush shadow(Color(38, 46, 34, 65));
  g.FillEllipse(&shadow, 76, 211, 216, 31);
  g.Restore(state);
}
void nameTag(const wchar_t *name) {
  if (!name[0])
    return;
  Font font(L"Segoe UI", 14, FontStyleBold, UnitPixel);
  StringFormat fmt;
  fmt.SetAlignment(StringAlignmentCenter);
  fmt.SetLineAlignment(StringAlignmentCenter);
  fmt.SetFormatFlags(StringFormatFlagsNoWrap);
  fmt.SetTrimming(StringTrimmingEllipsisCharacter);
  RectF measured;
  g.MeasureString(name, -1, &font, PointF(0, 0), &fmt, &measured);
  float w = clamp(measured.Width + 17, 51.f, 102.f);
  box(5, 8, w, 25, 12, 0x342e47);
  SolidBrush b(col(white));
  g.DrawString(name, -1, &font, RectF(9, 7, w - 8, 25), &fmt, &b);
}
void cape(int suit, float sway) {
  const U colors[] = {0x86b9df, 0xbc9ae1, 0x488e87, 0xf2ac60, 0xe8889c};
  U fabric = colors[suit - 7];
  U trim = suit == 9 ? 0xffdf9c : 0xfff6e2;
  GraphicsPath cloth;
  cloth.AddBezier(125, 125, 99, 134, 102, 160, 87, 185);
  cloth.AddBezier(87, 185, 107, 208, 129, 190, 149, 203);
  cloth.AddBezier(149, 203, 168, 215, 184, 195, 206, 203);
  cloth.AddBezier(206, 203, 229, 211, 255, 203, 272, 186);
  cloth.AddBezier(272, 186, 260, 153, 251, 126, 235, 124);
  cloth.CloseFigure();
  path(cloth, fabric, 10, trim);
  auto clip = g.Save();
  g.SetClip(&cloth, CombineModeIntersect);
  for (int i = 0; i < 7; i++) {
    float x = 107 + i * 25, y = 174 + (i % 2) * 13;
    if (suit == 7)
      flake(x, y, 6.3f, white);
    else if (suit == 8) {
      oval(x, y, 4.5f, 4.5f, white);
      oval(x + 2, y - 2, 4, 4, fabric);
    } else if (suit == 9) {
      line(x - 8, y - 7, x, y + 1, trim, 3);
      line(x, y + 1, x + 8, y - 7, trim, 3);
    } else if (suit == 10)
      oval(x, y, 3, 3, white);
    else
      for (int j = 0; j < 5; j++)
        oval(x + cosf(j * 1.257f) * 4, y + sinf(j * 1.257f) * 4, 2.6f, 2.6f, trim);
  }
  g.Restore(clip);
  curve(119, 130, 139, 166, 221, 166, 241, 130, trim, 17);
  for (int i = 0; i < 2; i++) {
    float x = 171 + i * 18 + sway * 2, y = 176 + 8 * i;
    line(180, 151, x, y, trim, 2.7f);
    oval(x, y + 2, 6, 6, 0xccab87);
    oval(x, y, 6, 6, trim);
  }
}
void earmuffs() {
  curve(106, 80, 91, 1, 269, 1, 254, 80, 0xbe9e76, 8);
  curve(106, 80, 91, 3, 269, 3, 254, 80, white, 5);
  for (int a : {-1, 1}) {
    oval(180 + a * 74, 80, 15, 21, 0xd2b18c);
    oval(180 + a * 75, 78, 14, 20, 0xfff6e2);
    oval(180 + a * 78, 75, 9, 14, white);
  }
}

void timerTag(int seconds, bool onBreak) {
  wchar_t text[32];
  swprintf(text, 32, L"%02d:%02d", seconds / 60, seconds % 60);
  box(261, 7, 94, 26, 13, onBreak ? 0x775168 : 0x24384e);
  if (onBreak) {
    line(272, 16, 272, 24, gold, 2);
    line(276, 16, 276, 24, gold, 2);
  } else
    oval(274, 20, 4, 4, 0x6be5b9);
  Font font(L"Consolas", 17, FontStyleBold, UnitPixel);
  SolidBrush brush(col(white));
  StringFormat fmt;
  fmt.SetAlignment(StringAlignmentCenter);
  fmt.SetLineAlignment(StringAlignmentCenter);
  g.DrawString(text, -1, &font, RectF(281, 7, 70, 25), &fmt, &brush);
}

void noticeTag() {
  box(68, 237, 224, 36, 18, 0x342c4d);
  Font font(L"Segoe UI", 15, FontStyleBold, UnitPixel);
  SolidBrush brush(col(white));
  StringFormat fmt;
  fmt.SetAlignment(StringAlignmentCenter);
  fmt.SetLineAlignment(StringAlignmentCenter);
  g.DrawString(study::notice, -1, &font, RectF(68, 237, 224, 36), &fmt, &brush);
}
