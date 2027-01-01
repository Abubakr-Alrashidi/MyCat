// SPDX-License-Identifier: MIT
// Optional developer preview. No desktop input or study automation is active.
#include "MyCat.cpp"
// Developer footage follows the same two hand slots and timing as raw input.
// Render the three requested characters against the same keystrokes so the
// boundary between U/J/M and Y/H/N is visible from the pet's perspective.
int pawDemo() {
  auto out = _wfopen(L"paws.bgra", L"wb");
  if (!out)
    return 1;
  constexpr int width = 720, height = 640;
  static BYTE pixels[width * height * 4];
  T started = clockMs();
  int theme[] = {19, 14, 17};
  for (int n = 10; n <= 12; n++) {
    species(n);
    s.l.theme = theme[n - 10];
    motion = Motion{};
    until[0] = until[1] = typingUntil = 0;
    for (int j = 0; j < 240; j++) {
      T now = 1000 + j * 1000 / 60;
      struct Strike {
        int time, scan;
      };
      constexpr Strike sequence[] = {
          {20, 22},  {36, 36},  {52, 50},  {74, 21},  {90, 35},  {106, 49}, {128, 30}, {128, 77},
          {143, 17}, {148, 38}, {157, 32}, {164, 24}, {173, 31}, {180, 75}, {187, 33}, {191, 37}};
      for (auto step : sequence)
        if (j == step.time) {
          RAWKEYBOARD raw = {};
          raw.MakeCode = step.scan;
          key = keyPosition(raw);
          int hand = handFor(key);
          stroke[hand] = key;
          until[hand] = now + strikeMs;
          typingUntil = now + attentionMs;
          motion.tap(hand ? 1 : -1);
        }
      Frame f = {};
      f.key = now < until[0] ? stroke[0] : 0;
      f.second = now < until[1] ? stroke[1] : 0;
      f.dx = 2 * sin(j * .045f);
      motion.update(f, now, now < typingUntil, false, false);
      Bitmap canvas(width, height, width * 4, PixelFormat32bppPARGB, pixels);
      {
        Graphics g(&canvas);
        g.Clear(col(0xffe8bf));
        g.ScaleTransform(2, 2);
        Art art{g};
        if (n == 12)
          art.sky(3, now * .001f);
        art.draw(f);
        // Display physical key names only in this simulated demo.
        if (j >= 20 && j < 122) {
          const wchar_t *names[] = {L"U", L"J", L"M", L"Y", L"H", L"N"};
          art.nameTag(names[j < 74 ? min(2, (j - 20) / 16) : 3 + (j - 74) / 16]);
        }
      }
      if (fwrite(pixels, 1, sizeof pixels, out) != sizeof pixels) {
        fclose(out);
        return 2;
      }
    }
    portraits.release();
  }
  fclose(out);
  printf("720 frames in %llu ms\n", clockMs() - started);
  return 0;
}
// Deterministic 60 Hz capture of the optimized desktop surface. Commands
// below are physical scan positions, not global input or saved user events.
int motionDemo() {
  auto out = _wfopen(L"motion.bgra", L"wb");
  if (!out)
    return 1;
  s.size = 540;
  for (int pet : {0, 10, 11}) {
    if (pet >= petCount())
      continue;
    species(pet);
    s.l.theme = pet == 0 ? 0 : pet == 10 ? 19 : 14;
    extra.backdrop = pet == 10 ? 3 : 0;
    motion = Motion{};
    until[0] = until[1] = typingUntil = 0;
    for (int j = 0; j < 240; ++j) {
      T now = 1500 + j * 1000 / 60;
      struct Strike {
        int frame, scan;
      };
      constexpr Strike actions[] = {{18, 22},  {25, 18},  {32, 36},  {39, 35},  {52, 49},
                                    {52, 50},  {67, 16},  {74, 24},  {82, 30},  {92, 32},
                                    {100, 17}, {106, 38}, {115, 36}, {124, 19}, {130, 22},
                                    {134, 25}, {140, 21}, {150, 33}, {150, 23}, {165, 30},
                                    {169, 37}, {178, 22}, {189, 21}, {196, 50}, {201, 49}};
      for (auto a : actions)
        if (a.frame == j) {
          RAWKEYBOARD raw = {};
          raw.MakeCode = a.scan;
          key = keyPosition(raw);
          int hand = handFor(key);
          stroke[hand] = key;
          until[hand] = now + strikeMs;
          typingUntil = now + attentionMs;
          motion.tap(hand ? 1 : -1, now);
        }
      Frame f = {};
      f.key = now < until[0] ? stroke[0] : 0;
      f.second = now < until[1] ? stroke[1] : 0;
      f.dx = sin(j * .026f) * 3;
      f.dy = 1;
      f.phase = now;
      motion.update(f, now, now < typingUntil, false, false);
      f.mx = f.my = 0;
      surface.paintFrame(f);
      U *image = surface.display.pixels;
      for (int k = 0; k < surface.w * surface.h; ++k)
        image[k] = DesktopPixels::over(image[k], pet == 11 ? 0xffffdeda : 0xffffda80);
      if (fwrite(image, 4, surface.w * surface.h, out) != size_t(surface.w * surface.h)) {
        fclose(out);
        return 2;
      }
    }
    portraits.release();
  }
  return fclose(out);
}
int main(int argc, char **argv) {
  GdiplusStartupInput input;
  ULONG_PTR token;
  GdiplusStartup(&token, &input, nullptr);
  if (argc > 1 && (string(argv[1]) == "--paws" || string(argv[1]) == "--motion")) {
    int status = string(argv[1]) == "--motion" ? motionDemo() : hasPortraitPack() ? pawDemo() : 1;
    portraits.release();
    delete board;
    GdiplusShutdown(token);
    return status;
  }
  auto out = _wfopen(L"demo.bgra", L"wb");
  if (!out)
    return 1;
  static BYTE pixels[360 * 320 * 4];
  T start = clockMs();
  for (int i = 0; i < 840; i++) {
    T now = 1000 + i * 1000 / 60;
    int section = i / 140, j = i % 140;
    int pets[] = {8, 2, 10, 6, 11, 13}, looks[] = {17, 13, 0, 18, 0, 0},
        keys[] = {12, 15, 19, 13, 14, 21}, scenes[] = {2, 3, 0, 4, 5, 3};
    if (!j) {
      species(pets[section] % petCount());
      motion = Motion{};
      until[0] = until[1] = typingUntil = 0;
    }
    s.l.suit = looks[section];
    s.l.theme = keys[section];
    int sequence[] = {35, 98, 45, 37, 53, 99, 36, 61};
    if (j >= 20 && j < 92 && (j - 20) % 9 == 0 && section != 1 && section != 3) {
      key = sequence[(j - 20) / 9];

      int side = handFor(key);
      stroke[side] = key;
      until[side] = now + strikeMs;
      typingUntil = now + attentionMs;
      motion.tap(side ? 1 : -1);
    }
    Frame f = {};
    f.sleep = section == 3 && j > 15;
    f.spectacles = section == 1;
    f.upset = section == 1 && j >= 30 && j < 86;
    f.pet = section == 1 && j >= 86 && j < 127;
    f.key = now < until[0] ? stroke[0] : 0;
    f.second = now < until[1] ? stroke[1] : 0;
    f.dx = 5 * sinf(i * .041f);
    f.dy = -2;
    f.mouse = j >= 113 && j < 123 && section == 5;
    motion.update(f, now, now < typingUntil, false, false);
    if (section == 5 && j > 90) {
      f.mx = sinf(j * .12f) * 5;
      f.my = cosf(j * .12f) * 14;
      f.hands[0] = {25 + f.mx, 264 + f.my};
    }
    Bitmap b(360, 320, 360 * 4, PixelFormat32bppPARGB, pixels);
    {
      Graphics g(&b);
      g.Clear(col(0xffedd4));
      Art art{g};
      art.sky(scenes[section], now * .001f);
      if (section == 1 && j >= 40 && j < 84)
        f.reachSide = -1;
      art.draw(f);
      if (section == 1)
        art.nameTag(L"Foxy");
      if (section == 1)
        art.timerTag(1499 - j / 60, false);
      if (section == 1) {
        if (j < 70) {
          art.box(4, 45, 40, 30, 9, white);
          art.line(18, 54, 30, 66, ink, 3);
          art.line(30, 54, 18, 66, ink, 3);
        }
        if (j >= 40 && j < 84)
          reach::draw(g, Art::shoulder(f, -1), {f.hands[0].x, f.hands[0].y}, {24, 60},
                      reach::ease((j - 40) / 26.f) - reach::ease((j - 72) / 12.f), 1,
                      j >= 66 && j <= 72);
      }
    }
    fwrite(pixels, 1, sizeof pixels, out);
  }
  fclose(out);
  printf("840 frames in %llu ms\n", clockMs() - start);
  portraits.release();
  delete board;
  GdiplusShutdown(token);
  return 0;
}
