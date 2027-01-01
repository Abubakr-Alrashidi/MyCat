// SPDX-License-Identifier: MIT
// Verify .lnk handling against a disposable, empty file. No program is launched.
bool storeCheck(const wstring &file) {
  using namespace study::stores;
  if (token(L"steam://rungameid/1234") != L"steam:1234" ||
      token(L"steam://run/1234/") != L"steam:1234" ||
      token(L"steam://launch/1234/dialog") != L"steam:1234" ||
      token(L"com.epicgames.launcher://apps/ns%3aitem%3AGame?Action=launch") != L"epic:game" ||
      token(L"com.epicgames.launcher://apps/Game?action=launch") != L"epic:game" ||
      !token(L"steam://run/..").empty() || !token(L"https://example.test/").empty() ||
      ruleKey(L"Game [Steam:1234]") != L"steam:1234")
    return false;
  if (epicFolder(L"{\"InstallLocation\":\"E:/Test\",\"AppName\":\"Game\"}", L"game") !=
          L"E:\\Test" ||
      !inside(L"E:\\TEST\\bin\\Game.exe", L"E:\\Test") ||
      inside(L"E:\\Testing\\Game.exe", L"E:\\Test"))
    return false;
  for (auto app : {L"steam.exe", L"epicgameslauncher.exe", L"launcher.exe",
                   L"falloutlauncherepic.exe", L"easyanticheat.exe"})
    if (!helper(app))
      return false;
  if (helper(L"fallout3.exe") || helper(L"game-win64-shipping.exe"))
    return false;
  Extras old{}, out{};
  old.backdrop = 3;
  if (!WritePrivateProfileStructW(L"MYCAT", L"custom", &old, legacyExtrasSize, file.c_str()) ||
      !readExtras(file.c_str(), out) || out.backdrop != 3 || wcscmp(old.games, out.games))
    return false;
  wcscpy(old.games, wstring(1900, L'a').c_str());
  return WritePrivateProfileStructW(L"MYCAT", L"custom", &old, sizeof(old), file.c_str()) &&
         readExtras(file.c_str(), out) && !wcscmp(old.games, out.games);
}
bool shortcutCheck(const wstring &folder) {
  if (!CreateDirectoryW(folder.c_str(), nullptr))
    return false;
  wstring target = folder + L"\\Offline Game.exe", shortcut = folder + L"\\Desktop.lnk";
  bool ok = false;
  if (auto stream = _wfopen(target.c_str(), L"wb")) {
    fclose(stream);
    study::Ref<IShellLinkW> link;
    study::Ref<IPersistFile> storage;
    if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW,
                                   (void **)&link.p)) &&
        SUCCEEDED(link->SetPath(target.c_str())) && SUCCEEDED(link->SetArguments(L"--local")) &&
        SUCCEEDED(link->QueryInterface(IID_IPersistFile, (void **)&storage.p)) &&
        SUCCEEDED(storage->Save(shortcut.c_str(), TRUE))) {
      auto chosen = executableName(shortcut);
      ok = chosen == L"Offline Game.exe" && chosen == executableName(target) &&
           study::allowedApp(L"offline game.exe", L"test.exe\r\nOffline Game.exe") &&
           !study::allowedApp(L"game.exe", chosen.c_str());
    }
  }
  DeleteFileW(shortcut.c_str());
  DeleteFileW(target.c_str());
  RemoveDirectoryW(folder.c_str());
  return ok;
}
// Exercise both halves of the reach animation, entirely outside the visible
// work area, with a preview target that cannot dispatch a close request.
bool reachCheck() {
  Settings old = s;
  bool mood = angry;
  angry = true;
  s.x = GetSystemMetrics(SM_XVIRTUALSCREEN) - 1600;
  s.y = GetSystemMetrics(SM_YVIRTUALSCREEN) - 1300;
  Frame f{};
  species(8);
  s.l.suit = 17;
  RECT box = {s.x - 105, s.y - 90, s.x - 95, s.y - 80};
  reach::begin({nullptr, box, 0, 0});
  T t = reach::started;
  if (!t)
    return false;
  reach::tick(t + 150, f);
  bool ok = !f.reachSide && !reach::contact;
  reach::tick(t + 550, f);
  ok = ok && f.reachSide == -1 && !reach::contact;
  reach::tick(t + 777, f);
  ok = ok && reach::contact;
  reach::tick(t + 1220, f);
  ok = ok && !reach::started && !reach::layer;
  angry = mood;
  s = old;
  return ok;
}
// Confirm the split with physical Set 1 scan codes. It must be independent
// of legends, keyboard language and the width of the numeric keypad.
bool fingerCheck() {
  for (int idx = 1; idx <= keyCount; ++idx) {
    int code = layout[idx - 1].code;
    bool right = (code >= 8 && code <= 14) || (code >= 22 && code <= 28) ||
                 (code >= 36 && code <= 40) || code == 43 || (code >= 50 && code <= 55) ||
                 (code >= 65 && code <= 83) || code == 87 || code == 88 ||
                 (code > 255 && code != 347);
    int slot = handFor(idx);
    if (slot != (right ? petRight : petLeft))
      return false;
    Frame f{};
    if (right)
      f.key = idx;
    else
      f.second = idx;
    int side = right ? -1 : 1;
    Paw tip = goal(f, side);
    if (!facingPet(layout[idx - 1]).Contains(tip.x, tip.y + 11) ||
        goal(f, -side) != restingPaw(figure(s.l), -side))
      return false;
  }
  return true;
}
// Probe the separated layers at the original toe positions, then move each
// actual cutout across the keyboard. No persistent settings or input needed.
bool layerCheck() {
  Settings saved = s;
  bool pass = true;
  Bitmap frame(360, 320, PixelFormat32bppPARGB);
  for (int n : {10, 11, 12}) {
    species(n);
    Bitmap *flat;
    {
      Graphics g(&frame);
      Art art{g};
      flat = art.portraitSurface(n);
      art.draw({});
    }
    if (!flat) {
      pass = false;
      break;
    }
    auto opaque = [](Bitmap *view, int x, int y) {
      Color c;
      return view && view->GetPixel(x, y, &c) == Ok && c.GetA() > 128;
    };
    if (n == 12) {
      for (int x : {38, 48, 56, 316, 321, 330})
        for (int y = 142; y <= 197; ++y)
          pass &= !opaque(flat, x * 2, y * 2);
      for (int y = 156; y <= 196; ++y)
        pass &= !opaque(flat, 312 * 2, y * 2);
      continue;
    }
    auto &rig = paws::rig(n);
    for (int side : {-1, 1}) {
      auto home = paws::bind(n, side).rest();
      int x = int(home.X), y = int(home.Y) + 6;
      pass &= opaque(flat, 2 * x, 2 * y) && !opaque(rig.body, 2 * x, 2 * y) && opaque(&frame, x, y);
    }
    for (int idx = 1; idx <= keyCount; ++idx) {
      Frame f{};
      int slot = handFor(idx);
      if (slot == petRight)
        f.key = idx;
      else
        f.second = idx;
      {
        Graphics g(&frame);
        g.Clear(Color(0, 0, 0, 0));
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        Art{g}.drawForelegs(f);
      }
      Paw dest = goal(f, slot == petRight ? -1 : 1);
      bool touched = false;
      for (int y = 7; y <= 13; ++y)
        for (int dx = -4; dx <= 4; ++dx)
          touched |= opaque(&frame, int(dest.x) + dx, int(dest.y) + y);
      if (!touched)
        pass = false;
    }
    // The study overlay can be much longer than an ordinary keystroke.
    // Only the patch near the simulated destination needs to be visible.
    for (int side : {-1, 1}) {
      {
        Graphics g(&frame);
        g.Clear(Color(0, 0, 0, 0));
        paws::draw(g, n, side, {180.f - side * 2100.f, 1100.f}, {180, 160}, 0, 1, 1, 1);
      }
      pass &= opaque(&frame, 180, 160);
    }
  }
  s = saved;
  portraits.release();
  return pass;
}
// Synthetic replay through the real animation and desktop paint paths.
// No window, raw input hooks or saved user preferences are needed.
int motionTest() {
  // Each key lands in the same place across common refresh intervals.
  for (int ms : {8, 16, 17, 33}) {
    for (int n = 1; n <= keyCount; ++n) {
      Motion m;
      Frame f{};
      int i = handFor(n);
      int sign = i ? 1 : -1;
      key = n;
      m.tap(sign, 1000);
      if (i)
        f.second = n;
      else
        f.key = n;
      const Paw dest = goal(f, sign);
      for (int t = 0; t < strikeMs; t += ms) {
        f.dx = f.dy = 0;
        m.update(f, 1000 + t, true, false, false);
        if (!isfinite(f.hands[i].x) || !isfinite(f.hands[i].y))
          return 80;
      }
      if (f.hands[i] != dest || f.pressure[i] != 1)
        return 81;
    }
  }
  // A retarget at the very same instant must be position-continuous.
  // The repeated key must lift, land and then relax back to its home.
  Motion m;
  Frame f{};
  key = f.key = 98;
  f.second = 1;
  m.tap(-1, 1000);
  m.tap(1, 1000);
  m.update(f, 1000, true, false, false);
  m.update(f, 1050, true, false, false);
  Paw p = f.hands[0];
  key = f.key = 99;
  m.tap(-1, 1050);
  m.update(f, 1050, true, false, false);
  if (f.hands[0] != p)
    return 82;
  m.update(f, 1170, true, false, false);
  if (f.hands[0] != goal(f, -1) || f.hands[1] != goal(f, 1))
    return 83;
  m.tap(-1, 1170);
  m.update(f, 1170, true, false, false);
  m.update(f, 1220, true, false, false);
  if (f.hands[0].y > goal(f, -1).y - 15)
    return 84;
  m.update(f, 1290, true, false, false);
  if (f.hands[0] != goal(f, -1))
    return 85;
  for (int j = 0; j < 90; j++) {
    f = {};
    m.update(f, 1300 + j * 17, false, true, false);
  }
  if (f.hands[0] != restingPaw(figure(s.l), -1) || f.hands[1] != restingPaw(figure(s.l), 1))
    return 86;
  // Stale thumbnails and stale background buffers show up on a resize,
  // theme switch, outfit change or a return to a transparent backdrop.
  auto &d = surface.display;
  for (int pet = 0; pet < petCount(); pet++) {
    species(pet);
    s.l.theme = pet;
    s.size = pet % 2 ? 300 : 180;
    extra.backdrop = pet % 6;
    Motion a;
    for (int j = 0; j < 4; j++) {
      f = {};
      if (j)
        key = f.key = 98;
      a.update(f, 2000 + j * 60, j != 0, false, false);
      surface.paintFrame(f);
      if (d.w != s.size || d.pet != pet || d.scene != extra.backdrop || d.theme != pet ||
          d.keys.data.empty() || !d.pixels || (d.pixels[(d.h / 3) * d.w + d.w / 2] >> 24) < 120)
        return 87;
      if (j == 3 && paws::rigged(pet) && (d.folded || d.portrait.data.empty()))
        return 88;
    }
    portraits.release();
  }
  return 0;
}
// Run the same commands as the panel against a disposable profile.
int featureTest() {
  if (!fingerCheck())
    return 72;
  if (hasPortraitPack() && !layerCheck())
    return 73;
  wchar_t temp[MAX_PATH];
  if (!GetTempPath(MAX_PATH, temp) || !GetTempFileName(temp, L"cat", 0, file))
    return 39;
  for (int id : {101, 102, 103})
    if (!FindResource(GetModuleHandle(nullptr), MAKEINTRESOURCE(id), RT_DIALOG))
      return 40;
  if (!storeCheck(file))
    return 89;
  if (!shortcutCheck(wstring(file) + L".programs"))
    return 65;
  if (!reachCheck())
    return 66;
  if (keyGain(0) != 0 || keyGain(40) >= .1f || keyGain(100) > .281f || ui::sliderValue(392) != 0 ||
      ui::sliderValue(624) != 50 || ui::sliderValue(856) != 100)
    return 67;
  for (int j = 0; j < 100; j++)
    if (keyGain(j) >= keyGain(j + 1))
      return 68;
  Bitmap sample(8, 8, PixelFormat32bppPARGB);
  Graphics g(&sample);
  for (int n = 10; n < petCount(); n++) {
    species(n);
    auto p = Art{g}.portraitSurface(n);
    Color color;
    if (!p || !valid(s.l) || p->GetPixel(354, 201, &color) != Ok || color.GetA() < 128)
      return 69;
  }
  portraits.release();
  for (int k = 0; k < 24; k++) {
    species(k % 10);
    s.l.theme = k;
    s.l.suit = k % 21;
    if (!valid(s.l))
      return 70;
  }
  species(0);
  s.l.suit = s.l.theme = 0;
  studyStart = 10000;
  studyEnd = studyStart + 1500000;
  studying = true;
  if (sessionSeconds(11000) != 1499)
    return 41;
  toggleBreak(15000);
  if (sessionSeconds(90000) != 1495)
    return 42;
  toggleBreak(95000);
  if (sessionSeconds(96000) != 1494)
    return 43;
  if (clockMs() < 2)
    return 44;
  studyEnd = 1;
  study::poll();
  if (studying)
    return 45;
  study::rounds = 2;
  study::minutes = 38;
  study::restMinutes = 7;
  studying = true;
  study::advance(5000);
  if (!study::resting || sessionSeconds(5000) != 420 || study::roundIndex != 1)
    return 52;
  toggleBreak(6000);
  toggleBreak(16000);
  if (sessionSeconds(16000) != 419)
    return 53;
  study::advance(435000);
  if (study::resting || study::roundIndex != 2 || sessionSeconds(435000) != 2280)
    return 54;
  study::advance(studyEnd);
  if (studying || !study::notice)
    return 55;
  Frame dual{};
  dual.key = 1;
  dual.second = 98;
  if (handFor(1) == handFor(98) || goal(dual, 1).x <= goal(dual, -1).x)
    return 56;
  Frame mouseMove{};
  mouseMove.tracking = true;
  mouseMove.mx = 4;
  mouseMove.my = 12;
  if (goal(mouseMove, -1) != Paw{29, 276})
    return 57;
  for (int n = 0; n < 10; n++) {
    species(n);
    coat(7);
    s.l.count = 1;
    for (int i = 0; i < 4; i++)
      resizePart(s.l, i, i % 2 ? 1 : -1);
    auto sh = figure(s.l);
    ui::action(213);
    auto after = figure(s.l);
    if (s.l.animal != n || s.l.coat != 7 || s.l.count != 1 || sh.hips != after.hips ||
        sh.face != after.face)
      return 58;
    for (int i = 0; i < 4; i++)
      if (proportion(s.l, i) != (i % 2 ? 1 : -1))
        return 59;
  }
  species(0);
  if (SizeofResource(nullptr, FindResource(nullptr, MAKEINTRESOURCE(303), RT_RCDATA)) != 72000)
    return 60;
  extra.hideSleeping = 1;
  s.sleep = 15;
  if (!hideForSleep(shouldSleep(16000, true)) || shouldSleep(10, true))
    return 46;
  wcscpy(extra.name, L"مشمش");
  ui::action(258);
  ui::action(307);
  ui::action(406);
  ui::action(812);
  if (s.l.animal != 8 || s.l.suit != 7 || s.l.theme != 6 || extra.backdrop != 2)
    return 47;
  ui::action(826);
  if (s.l.animal != 8 || s.l.suit || s.l.theme)
    return 48;
  ui::action(827);
  if (s.l.suit != 7 || s.l.theme != 6)
    return 49;
  ui::action(841);
  ui::action(842);
  ui::action(845);
  ui::action(846);
  ui::action(905);
  ui::action(501);
  if (gallery::size() != 1)
    return 50;
  Look savedLook;
  if (!gallery::read(gallery::ids.front(), savedLook) || proportion(savedLook, 2) != 1 ||
      proportion(savedLook, 3) != -1)
    return 61;
  ui::action(827);
  if (gallery::size())
    return 51;
  gallery::release();
  RemoveDirectoryW(gallery::folder().c_str());
  DeleteFileW(file);
  return 0;
}
