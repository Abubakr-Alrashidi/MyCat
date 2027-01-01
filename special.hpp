// Use the supplied pictures directly as textures. Coordinates below only
// describe visible contours. The original files are never rewritten.
void photo(Bitmap &image, float x, float y, float w, float h, initializer_list<float> outline = {},
           float sourceWidth = 0) {
  auto state = g.Save();
  g.TranslateTransform(x, y);
  g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
  if (outline.size()) {
    float scale = sourceWidth > 0 ? sourceWidth : image.GetWidth();
    g.ScaleTransform(w / scale, w / scale);
    GraphicsPath p;
    trace(p, outline);
    TextureBrush texture(&image, WrapModeClamp);
    texture.ScaleTransform(scale / image.GetWidth(), scale / image.GetWidth());
    g.FillPath(&texture, &p);
  } else
    g.DrawImage(&image, 0.f, 0.f, w, h);
  g.Restore(state);
}
void transfer(int n, Bitmap &im) {
  switch (n) {
  case 10: {
    // Keep the actual eyes, ears, muzzle and upper coat. Only expose the
    // reconstructed lower fur below the original portrait's orbit-free line.
    Artwork lower;
    if (!lower.open(6))
      return;
    auto clip = g.Save();
    // Keep an uninterrupted outer silhouette around the source face.
    g.SetClip(RectF(0, 0, 360, 235), CombineModeIntersect);
    photo(*lower.source, 61, 1, 229, 229);
    g.Restore(clip);
    photo(im, 39, 2, 426, 0,
          {M,   252, 319, Q,   257, 173, 366, 147, Q,   437, 69,  546, 85,  Q,   639, 92,  697,
           181, Q,   769, 211, 810, 332, Q,   794, 444, 686, 461, Q,   622, 482, 573, 481, Q,
           467, 498, 385, 454, Q,   317, 427, 234, 393, Q,   246, 356, 252, 319, Z});
    break;
  }
  case 11:
    photo(im, 59, 4, 241, 224.13f);
    break;
  case 12:
    // The Professor has a continuous rounded silhouette. Keep the blanket,
    // background and both side flippers outside the visible contour.
    photo(im, 38, -106, 307, 0,
          {M,    111, 974, C,    95,  890,  157,  729,  221,  651,  Q,    282,  545,  451,
           501,  C,   655, 423,  950, 520,  1015, 729,  C,    1049, 812,  1108, 940,  1054,
           1066, C,   993, 1193, 902, 1271, 751,  1296, C,    558,  1334, 412,  1302, 274,
           1211, Q,   193, 1168, 169, 1126, Q,    129,  1056, 111,  974,  Z});
    break;
  case 13:
    photo(im, 59, -38, 224, 0,
          {M,   27,  355, Q,   33,  307, 69,  247, Q,   62,  205, 88,  177, Q,   56,  104, 92,  113,
           Q,   152, 127, 202, 167, Q,   269, 156, 356, 179, L,   395, 144, L,   409, 149, L,   427,
           160, L,   460, 166, L,   464, 184, Q,   496, 211, 471, 259, Q,   508, 346, 500, 407, Q,
           490, 423, 469, 441, L,   488, 477, L,   441, 475, L,   417, 449, L,   352, 455, Q,   240,
           478, 130, 447, L,   73,  454, L,   76,  437, Q,   20,  411, 27,  355, Z});
    break;
  case 14:
    photo(im, 50, 6, 218, 0,
          {M,   119, 145, Q,   49,  78,  98,  0,   L,   213, 0,   L,   221, 19,  Q,   241,
           26,  246, 46,  L,   289, 24,  Q,   302, 0,   343, 19,  L,   410, 35,  Q,   420,
           9,   443, 8,   L,   461, 0,   L,   500, 0,   L,   500, 102, L,   485, 127, L,
           500, 127, L,   500, 320, Q,   461, 349, 413, 344, L,   393, 351, L,   383, 325,
           Q,   279, 343, 193, 328, L,   202, 345, Q,   100, 344, 107, 281, L,   94,  261,
           L,   110, 245, Q,   81,  222, 117, 202, Q,   103, 176, 119, 145, Z});
    break;
  case 15:
    // Keep the goggles, whiskers, tail and cape above the original keyboard.
    photo(im, 16, -14, 342, 0, {M,   8,   0, L,   498, 0, L,   498, 325, L,  360, 325, Q, 319, 318,
                                290, 324, L, 140, 324, L, 123, 298, L,   93, 320, L,   8, 318, Z},
          500);
    break;
  }
}
Bitmap *portraitSurface(int n) {
  auto &b = portraits.pose[n - 10];
  if (b)
    return b;
  Artwork file;
  if (!file.open(n - 10))
    return nullptr;
  b = new Bitmap(720, 472, PixelFormat32bppPARGB);
  Graphics target(b);
  target.Clear(Color(0, 0, 0, 0));
  target.ScaleTransform(2, 2);
  target.SetSmoothingMode(SmoothingModeAntiAlias);
  target.SetPixelOffsetMode(PixelOffsetModeHalf);
  Art{target}.transfer(n, *file.source);
  return b;
}
// The two cropped character references stop at the collar. Continue their
// own textiles, palette and proportions below that line.
void tailored(const Look &l) {
  bool red = l.animal == 14;
  U trim = 0xffdb8e, edge = 0x171523;
  auto save = g.Save();
  g.TranslateTransform(180, 0);
  if (red) {
    shape({M,   -51, 128, Q, -63, 161, -110, 192, Q,   -126, 205, -105, 211, L,   -47, 209, Q, 0,
           226, 47,  209, L, 105, 211, Q,    126, 205, 110,  192, Q,    63,  161, 51,  128, Z},
          0xffb89f, 3, edge, 0xf67770);
    for (int a : {-1, 1}) {
      auto half = g.Save();
      g.ScaleTransform(a, 1);
      for (int j : {0, 1, 2}) {
        auto flower = g.Save();
        g.TranslateTransform(43 + j * 20, 164 + j * 16);
        for (int k = 0; k < 5; k++) {
          g.RotateTransform(72);
          oval(0, -7, 4, 6, 0xffe1b9);
        }
        oval(0, 0, 3, 3, 0xffb25e);
        g.Restore(flower);
      }
      shape({M, 0, 171, L, 45, 133, L, 56, 147, L, 6, 193, Z}, 0xffedd1, 2.5f, edge);
      g.Restore(half);
    }
    shape({M, -50, 184, Q, 0, 175, 50, 184, L, 50, 217, Q, 5, 226, -50, 217, Z}, 0x254267, 3, edge,
          0x15223c);
    for (int a : {-1, 1}) {
      auto q = g.Save();
      g.ScaleTransform(a, 1);
      shape({M, 0, 199, Q, 38, 176, 30, 204, L, 11, 202, L, 25, 215, L, 13, 214, Z}, 0xc5394e, 2,
            edge);
      g.Restore(q);
    }
    oval(0, 200, 7, 7, trim, 2);
  } else {
    shape({M,   -44, 129, Q, -54, 146, -75, 170, L,   -65, 187, L,   -76, 218, Q, 0,
           233, 76,  218, L, 65,  187, L,   75,  170, Q,   54,  146, 44,  129, Z},
          0x394a72, 3.6f, edge, 0x1b294a);
    for (int a : {-1, 1}) {
      auto half = g.Save();
      g.ScaleTransform(a, 1);
      shape({M, 0, 174, L, 47, 135, L, 76, 167, L, 47, 181, L, 36, 176, L, 19, 183, Z}, 0xfff3e4,
            3.1f, edge);
      line(31, 178, 68, 161, trim, 3);
      shape({M, 1, 166, L, 40, 147, L, 32, 177, L, 4, 175, Z}, 0x493549, 2.5f, edge);
      g.Restore(half);
    }
    oval(0, 168, 15, 15, 0xffd069, 2.7f);
    oval(0, 170, 9, 9, 0xde5261, 1.8f);
    curve(-68, 210, -26, 219, 26, 219, 68, 210, trim, 3);
    jewel(0, 199, 1.1f, trim);
  }
  g.Restore(save);
}
// Share the torso pose with each shoulder and the independent reach window.
static paws::BodyPose actorPose(const Frame &f) {
  auto shift = posture(f, figure(s.l));
  float nap = f.rest;
  float heading = f.animated ? f.headTurn : f.dx;
  float k = 1 - .20f * nap - .012f * f.lookDown + .003f * f.breath;
  float follow = paws::rigged(s.l.animal) ? (1 - nap) : 0.f;
  float dip = follow * (.019f * f.lookDown + .004f * f.bounce);
  return {180 + shift.X * (1 + .6f * follow) + heading * .28f - 14 * nap,
          228 + min(shift.Y, 4.f) + (f.lift ? -14 : 0) + f.bob * .48f,
          (f.roll + heading * .24f) * .55f - 5 * nap - 3 * f.pat + .12f * shift.X * follow,
          k + dip * .6f, k - dip};
}
// A free hand follows the shoulder. A planted fingertip follows the key
// while the rest of the animal shifts weight, breathes or tilts.
void drawForelegs(const Frame &f) {
  int n = s.l.animal;
  if (live && live->folded)
    return;
  if (paws::rig(n).leg[0].texels.empty())
    return;
  auto pose = actorPose(f);
  for (int side : {-1, 1}) {
    if (side == f.reachSide)
      continue;
    const auto &bone = paws::bind(n, side);
    auto home = bone.rest(), root = pose.map(bone.socket()), tip = pose.map(home);
    auto hand = f.hands[side > 0];
    if (!hand.x)
      hand = goal(f, side);
    float d = hypotf(hand.x - home.X, hand.y - home.Y);
    float planted = paws::ramp(0, 13, d) * (1 - f.rest);
    tip.X += (hand.x - tip.X) * planted;
    tip.Y += (hand.y + (f.lift ? -14 : 0) - tip.Y) * planted;
    if (side > 0 && !f.reachSide) {
      // U/J/M sit past the centre of the rotated alphanumeric block.
      // The free paw folds toward the flank as the other arm passes under
      // the chest. A simultaneous keystroke takes priority over this tuck.
      auto active = f.hands[0];
      if (!active.x)
        active = goal(f, -1);
      float tuck = paws::ramp(n == 10 ? 122 : 147, 221, active.x) * (1 - paws::ramp(10, 80, d)) *
                   (1 - f.rest);
      auto folded = pose.map(n == 10 ? PointF(214, 186) : PointF(210, 189));
      tip.X += (folded.X - tip.X) * tuck;
      tip.Y += (folded.Y - tip.Y) * tuck;
    }
    float contact = f.pressure[side > 0];
    if (!f.animated && (f.key || f.second || f.mouse)) {
      auto dest = goal(f, side);
      contact = planted * (1 - paws::ramp(0, 5, hypotf(hand.x - dest.x, hand.y - dest.y)));
    }
    paws::draw(g, n, side, root, tip, pose.angle, pose.sx, 0, contact, live);
  }
  if (n == 11) {
    // Let the two pink locks sit in front of the rotating shoulders.
    auto save = g.Save();
    pose.apply(g);
    constexpr float u = 241.f / 1200;
    g.TranslateTransform(59, 4);
    g.ScaleTransform(u, u);
    if (live)
      live->sprite(g, live->fringe, RectF(120, 676, 642, 184));
    else
      hairLayer();
    g.Restore(save);
    // The fringe is painted after the shoulders. Place the glasses in
    // front of that layer so it cannot erase the lower rim on Doro.
    if (f.spectacles) {
      auto front = g.Save();
      pose.apply(g);
      studyGlasses(n);
      g.Restore(front);
    }
  }
}
// Anchor both lenses to the eyes in the same local space as the head.
// Portraits differ in eye spacing, aspect ratio and tilt. Temple lengths
// stop at the hairline or outer cheek on each side of the face.
void studyGlasses(int n) {
  struct Fit {
    float leftX, leftY, rightX, rightY, rx, ry, weight, leftArm, rightArm;
    U rim;
  };
  // The Professor already wears the original photographic frames.
  if (n == 12)
    return;
  static constexpr Fit fits[] = {
      {123.5f, 62.5f, 159, 62.5f, 14.3f, 13.1f, 2.1f, 12, 15, 0x302832},  // Orbit
      {121.5f, 114, 172.7f, 125.8f, 19.6f, 18.7f, 2.85f, 6, 5, 0x402741}, // Doro
      {134.8f, 123.4f, 205.8f, 128, 26.5f, 17.f, 3.f, 6, 3, 0x272537},    // Kyaru
      {155, 114.6f, 203.2f, 114.8f, 18.9f, 17.6f, 3, 4, 3, 0x391c2e},     // Rin
      {134, 92, 194.4f, 82.8f, 22.6f, 20.f, 2.7f, 20, 10, 0x352a40}       // Pilot
  };
  const Fit &p = fits[n - 10 - (n > 12)];
  const float dx = p.rightX - p.leftX, dy = p.rightY - p.leftY;
  const float gap = .5f * hypotf(dx, dy), bridge = gap - p.rx + .35f;
  auto st = g.Save();
  g.TranslateTransform((p.leftX + p.rightX) * .5f, (p.leftY + p.rightY) * .5f);
  g.RotateTransform(atan2f(dy, dx) * 57.29578f);
  // The pilot has a smaller, more distant eye on the right.
  const float farInset = n == 15 ? 2.6f : 0.f;
  curve(-bridge, 0, -bridge * .45f, -bridge * .57f, bridge * .45f, -bridge * .57f,
        bridge + farInset, 0, p.rim, p.weight * .9f);
  Pen frame(col(p.rim), p.weight);
  Pen gleam(Color(190, 255, 255, 255), p.weight * .53f);
  gleam.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
  for (int side : {-1, 1}) {
    float rx = p.rx - (side > 0 ? farInset : 0);
    float ry = p.ry - (side > 0 ? farInset * .8f : 0);
    float cx = side * gap, outer = cx + side * (rx - .2f),
          len = side * (side < 0 ? p.leftArm : p.rightArm);
    float y = -ry * .16f;
    line(outer, y, outer + len, y - abs(len) * .27f, p.rim, p.weight * .86f);
    g.DrawEllipse(&frame, cx - rx, -ry, rx * 2, ry * 2);
    float inset = p.weight;
    g.DrawArc(&gleam, cx - rx + inset, -ry + inset, 2 * (rx - inset), 2 * (ry - inset), 211.f,
              23.f);
    oval(outer + side * p.weight * .41f, y, p.weight * .35f, p.weight * .35f, 0xffd49a);
  }
  g.Restore(st);
}
void hairLayer() {
  constexpr float u = 241.f / 1200;
  mask({M,   126, 685, L,   756, 680, L,   739, 721, Q,   664, 858, 593, 855, Q,   562,
        849, 580, 828, L,   613, 787, L,   492, 780, L,   308, 763, L,   285, 773, L,
        304, 816, Q,   274, 823, 237, 798, L,   219, 817, L,   148, 773, Z});
  g.DrawImage(portraits.pose[1], -59 / u, -4 / u, 360 / u, 236 / u);
}
// Retain the prefiltered body and the two small original foreleg samples.
// Large decoded source images are needed only while baking a new size.
void bakePortrait(Bitmap &image, int n) {
  int w = clamp(live->w * 3 / 2, 240, 720);
  live->portrait.resizePhoto(image, w, (w * 236 + 180) / 360);
  if (paws::rigged(n)) {
    // Bake the same articulated pose used at the start of a stroke.
    // Switching to the idle cache must never change the chest or toes.
    live->resting = live->portrait;
    auto &layer = live->resting;
    Bitmap rest(layer.width, layer.height, 4 * layer.width, PixelFormat32bppPARGB,
                (BYTE *)layer.data.data());
    Graphics neutral(&rest);
    neutral.SetSmoothingMode(SmoothingModeAntiAlias);
    neutral.SetPixelOffsetMode(PixelOffsetModeHalf);
    neutral.ScaleTransform(w / 360.f, layer.height / 236.f);
    Art{neutral}.drawForelegs({});
  }
  if (n == 11) {
    auto &layer = live->fringe;
    layer.reset(w * 36 / 100, w * 104 / 1000);
    Bitmap lock(layer.width, layer.height, 4 * layer.width, PixelFormat32bppPARGB,
                (BYTE *)layer.data.data());
    Graphics layerGraphics(&lock);
    layerGraphics.Clear(Color(0, 0, 0, 0));
    layerGraphics.SetPixelOffsetMode(PixelOffsetModeHalf);
    layerGraphics.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    layerGraphics.ScaleTransform(layer.width / 642.f, layer.height / 184.f);
    layerGraphics.TranslateTransform(-120, -676);
    Art{layerGraphics}.hairLayer();
  }
}
void specialPose(const Look &l, Frame f, bool portrait) {
  int n = l.animal;
  bool ready = live && !live->portrait.data.empty() &&
               (!paws::rigged(n) || !paws::rig(n).leg[0].texels.empty());
  Bitmap *image = ready ? nullptr : portraitSurface(n);
  if (!ready && !image)
    return;
  auto state = g.Save();
  if (portrait) {
    g.TranslateTransform(180, 75);
    g.ScaleTransform(.7f, .7f);
    g.TranslateTransform(-180, -115);
  } else {
    if (!ready && paws::rigged(n) && paws::rig(n).load(n, *image))
      image = paws::rig(n).body;
    actorPose(f).apply(g);
  }
  if (n == 13 || n == 14)
    tailored(l);
  if (n == 15) {
    shape({M, 101, 175, C, 94, 223, 120, 229, 182, 229, Q, 236, 229, 244, 196, L, 200, 170, Z},
          0xc6bcd1, 1.6f, 0x41394e, 0xb8aec5);
  }
  // Complete only cropped margins, behind the untouched source artwork.
  if (n == 13) {
    shape({M, 214, 37, Q, 247, -12, 253, 27, L, 267, 66, L, 242, 50, Z}, 0x706877, 3, 0x18121d);
    shape({M, 238, 30, L, 248, 15, L, 255, 45, Z}, 0xe9949e);
    shape({M, 250, 48, C, 280, 75, 305, 149, 256, 157, L, 256, 131, Z}, 0x6d6574, 3, 0x18121d);
  }
  if (n == 14) {
    shape({O, 263, 17, 18, 16, O, 117, 17, 18, 16}, 0xe79363, 2.6f, 0x231820);
    shape({M, 260, 32, Q, 289, 84, 273, 139, L, 250, 153, L, 243, 79, Z}, 0x75394d, 3, 0x241326);
  }
  if (live) {
    if (!ready)
      bakePortrait(*image, n);
    live->folded = paws::rigged(n) && !f.reachSide && !f.pad && !f.spectacles &&
                   f.hands[0] == restingPaw(figure(l), -1) &&
                   f.hands[1] == restingPaw(figure(l), 1);
    live->sprite(g, live->folded ? live->resting : live->portrait, RectF(0, 0, 360, 236));
    if (!panel && n != 12 && portraits.pose[n - 10]) {
      if (paws::rigged(n))
        paws::rig(n).discardBody();
      delete portraits.pose[n - 10];
      portraits.pose[n - 10] = nullptr;
    }
  } else
    g.DrawImage(image, 0.f, 0.f, 360.f, 236.f);
  if (!portrait && f.spectacles && n != 11)
    studyGlasses(n);
  if (f.upset)
    for (int i : {-1, 1})
      for (int j : {-1, 1})
        curve(299 + i * 15, 42 + j * 4, 299 + i * 6, 42 + j * 4, 299 + i * 4, 42 + j * 6,
              299 + i * 4, 42 + j * 15, 0xf14547, 4);
  g.Restore(state);
}
