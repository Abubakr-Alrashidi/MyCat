// SPDX-License-Identifier: MIT
// Original procedural illustrations for the public build. Each component
// uses the same attachment coordinates as the wardrobe and motion code.
void illustration(int pet, int part, const Look &l, const Frame &f, U body, U tail) {
  const U fur = l.fur, marking = l.mark, edge = mix(ink, fur, 14);
  const bool dog = pet == 1, fox = pet == 2, bunny = pet == 4, bear = pet == 5, koala = pet == 7,
             tiger = pet == 8;
  const U cream = tone(l.chest, 0xfff5e6);
  if (part == Mantle) {
    U c = clothTone(l.suit);
    U trim = koala ? 0xffcbd9 : bear ? 0xfcb777 : 0xffebc6;
    auto save = g.Save();
    g.TranslateTransform(182, 196);
    g.RotateTransform(.35f * f.roll);
    // A folded collar sits across both sleeves. The lower hem stays
    // clear of the two independently animated cuffs.
    shape({M,  -62, -5, C,  -83, 22, -91, 38, -92, 57, Q,  -87, 68, -69, 63, C,  -47, 85,
           45, 87,  69, 63, Q,   88, 69,  92, 57,  C,  91, 40,  78, 19,  62, -5, Z},
          mix(c, white, 19), 2.5f, mix(c, ink, 57), c);
    curve(-68, 57, -31, 80, 31, 80, 68, 57, trim, 5);
    for (int side : {-1, 1}) {
      auto flip = g.Save();
      g.ScaleTransform(float(side), 1);
      shape({M, 0, 13, Q, 38, 14, 62, -9, Q, 79, -5, 68, 9, Q, 58, 28, 18, 34, Z},
            mix(trim, white, 27), 2, mix(c, ink, 35), trim);
      if (fox || dog)
        curve(32, 43, 43, 49, 56, 42, 65, 31, trim, 2.5f);
      if (tiger || koala)
        for (int j = 0; j < 2; ++j)
          jewel(23 + 26 * j, 52 - j * 12, .69f, trim);
      if (bunny || bear)
        oval(39, 47, 5, 5, trim);
      g.Restore(flip);
    }
    if (bunny || koala) {
      shape(
          {M, 0, 22, Q, -30, 3, -26, 29, Q, -24, 42, 0, 28, Q, 25, 42, 26, 26, Q, 28, 4, 0, 22, Z},
          0xe87391, 2, edge);
    }
    shape({O, 0, 24, 8, 8}, white, 1.8f, edge, 0xffbd60);
    jewel(0, 24, .48f, 0xc47746);
    g.Restore(save);
    return;
  }
  if (part == Tail) {
    if (bunny) {
      shape({O, 270, 254, 23, 21}, white, 2, edge, tail);
      return;
    }
    GraphicsPath p;
    if (fox)
      trace(p, {M,   244, 259, C,   273, 257, 276, 191, 347, 192, Q,
                370, 231, 320, 263, Q,   286, 281, 244, 272, Z});
    else
      trace(p, {M,   246, 258, C,   294, 269, 294, 195, 341, 193, C,   359, 191,
                363, 216, 344, 219, C,   314, 221, 321, 288, 246, 277, Z});
    paint(p, mix(tail, white, 10), 2.5f, edge, tail);
    auto save = g.Save();
    g.SetClip(&p, CombineModeIntersect);
    if (tiger || l.pattern == 2) {
      for (int j = 0; j < 4; ++j)
        line(268 + 19 * j, 239 - 14 * j, 296 + 19 * j, 267 - 14 * j, l.mark, 11);
    }
    if (fox || dog)
      shape({M, 310, 174, Q, 301, 215, 351, 237, L, 375, 225, L, 367, 165, Z},
            fox ? cream : l.mark);
    g.Restore(save);
    return;
  }
  if (part == Torso) {
    float w = fox ? 49.f : bunny ? 47.f : bear ? 69.f : 61.f;
    GraphicsPath p;
    p.AddBezier(182.f, 146.f, 182 - w, 137.f, 182 - w, 173.f, 110.f, 204.f);
    p.AddBezier(110, 204, 65, 284, 121, 292, 182, 292);
    p.AddBezier(182, 292, 243, 292, 299, 284, 254, 204);
    p.AddBezier(254.f, 204.f, 182 + w, 173.f, 182 + w, 137.f, 182.f, 146.f);
    p.CloseFigure();
    paint(p, mix(body, white, 13), 2.4f, mix(ink, body, 32), mix(body, ink, 6));
    if (bunny || fox || dog)
      shape({M, 145, 171, C, 132, 230, 126, 284, 182, 284, C, 238, 284, 230, 225, 219, 171, Z},
            tone(l.chest, l.pattern == 1 ? l.mark : cream));
    for (int a : {-1, 1}) {
      if (tiger)
        for (int j = 0; j < 3; ++j)
          curve(182 + a * 78, 219 + 16 * j, 182 + a * 63, 226 + 16 * j, 182 + a * 53, 222 + 16 * j,
                182 + a * 50, 218 + 17 * j, l.mark, 7);
      shape({O, 182.f + a * 55, 284, 23, 13}, mix(l.paw, white, 11), 2.3f, edge, l.paw);
    }
    return;
  }
  for (int side : {-1, 1}) {
    auto save = g.Save();
    g.TranslateTransform(181 + side * 65, 88);
    g.ScaleTransform(float(side), 1);
    g.RotateTransform(f.flick * side * 6 + f.roll * 1.2f);
    if (bunny) {
      g.RotateTransform(13);
      shape({M, -30, 11, C, -61, -103, 22, -128, 12, 4, Z}, mix(fur, white, 17), 2.5f, edge, fur);
      oval(-12, -30, 11, 39, l.ear);
    } else if (fox) {
      shape({M, -48, -9, Q, -31, -38, 12, -67, Q, 30, -72, 22, 16, Z}, fur, 2.6f, edge, l.mark);
      shape({M, -32, -7, Q, -14, -30, 9, -48, Q, 17, -38, 9, 7, Z}, l.ear);
    } else if (dog) {
      shape({M, -26, -7, C, 19, -32, 66, 19, 58, 69, C, 48, 104, 17, 88, 11, 51, Z},
            mix(fur, ink, 22), 2.6f, edge, mix(fur, ink, 51));
    } else {
      float r = koala ? 44.f : bear ? 31.f : 25.f;
      shape({O, 7, -4, r, r}, mix(fur, white, 14), 2.8f, edge, tiger ? marking : fur);
      oval(7, -3, r * .67f, r * .67f, koala ? cream : l.ear);
    }
    g.Restore(save);
  }
  GraphicsPath face;
  float width = koala ? 102.f : fox ? 100.f : bunny ? 82.f : 92.f;
  float bottom = fox ? 218.f : 210.f;
  face.AddBezier(181.f, 58.f, 181 - width * .73f, 58.f, 181 - width, 89.f, 181 - width, 148.f);
  face.AddBezier(181 - width, 148.f, 181 - width, 188.f, 145.f, bottom, 181.f, bottom);
  face.AddBezier(181.f, bottom, 217.f, bottom, 181 + width, 188.f, 181 + width, 148.f);
  face.AddBezier(181 + width, 148.f, 181 + width, 89.f, 181 + width * .73f, 58.f, 181.f, 58.f);
  face.CloseFigure();
  paint(face, mix(fur, white, 11), 2.6f, edge, fur);
  auto save = g.Save();
  g.SetClip(&face, CombineModeIntersect);
  coatDetail(l);
  if (fox)
    shape({M, 67, 117, Q, 145, 120, 181, 170, Q, 229, 116, 294, 117, L, 297, 234, L, 65, 234, Z},
          cream);
  if (dog && l.pattern == 1)
    oval(127, 95, 51, 63, marking);
  if (tiger) {
    for (int a : {-1, 0, 1})
      line(181 + a * 25, 62, 181 + a * 21, 97 - abs(a) * 7, marking, 10);
    for (int a : {-1, 1})
      for (int j : {0, 1})
        line(181 + a * 92, 142 + j * 18, 181 + a * 75, 147 + j * 18, marking, 8);
  }
  g.Restore(save);
  for (int side : {-1, 1}) {
    luminousEye(l, f, 181 + side * 41, 133, side, koala ? 19 : 22);
    oval(181 + side * 57, 163, 9, 4, mix(fur, 0xff7c96, 55));
  }
  if (bear || dog || tiger)
    oval(181, 173, 32, 26, cream);
  if (koala)
    shape({O, 181, 153, 15, 24}, 0x5c505d, 2, ink, ink);
  else
    shape({M, 170, 163, Q, 169, 155, 181, 156, Q, 194, 155, 192, 163, Q, 181, 178, 170, 163, Z},
          bunny ? 0xf5949f : ink, 1.4f, ink);
  smile(f, 181, koala ? 178 : 171, ink);
}
