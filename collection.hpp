// SPDX-License-Identifier: MIT
// Quick visual checks for garments, sleeping poses and character proportions.
int collection() {
  CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
  const wchar_t *names[] = {L"companions.png", L"sleep.png", L"wardrobe.png", L"special.png"};
  for (int n = 0; n < (hasPortraitPack() ? 4 : 3); n++) {
    int cols = n == 2 ? 7 : n == 3 ? 3 : 4, rows = n == 3 ? 2 : n == 2 ? 3 : 4;
    if (!hasPortraitPack() && n < 2) {
      cols = 5;
      rows = 2;
    }
    Bitmap b(cols * 360, rows * 320, PixelFormat32bppPARGB);
    {
      Graphics g(&b);
      for (int i = 0; i < rows * cols; i++) {
        auto state = g.Save();
        g.TranslateTransform(i % cols * 360.f, i / cols * 320.f);
        g.SetClip(RectF(0, 0, 360, 320), CombineModeIntersect);
        if (n < 2 && i >= petCount()) {
          g.Restore(state);
          continue;
        }
        int model[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 1, 2, 4, 5, 7, 8, 12, 13, 14};
        species(n == 3 ? 10 + i : n == 2 ? model[i] % petCount() : i);
        Frame f = {};
        f.sleep = n == 1;
        f.rest = f.sleep;
        f.breath = .32f;
        s.l.theme = n == 3 ? 12 + i : 12 + i % 12;
        s.l.suit = n == 2 ? i : 0;
        if (n == 2 && s.l.animal >= 10)
          species(0);
        if (n == 1 && i < 10)
          s.l.suit = 12 + i % 6;
        Art art{g};
        art.box(0, 0, 360, 320, 1, n == 3 ? 0xffdfa1 : i % 2 ? 0xf7eddf : 0xf7e1bb);
        art.draw(f);
        g.Restore(state);
      }
    }
    if (b.Save(names[n], &png, nullptr) != Ok)
      return 71;
  }
  return 0;
}
