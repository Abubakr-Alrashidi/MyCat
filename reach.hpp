// SPDX-License-Identifier: MIT
namespace reach {
Target active{};
T started = 0;
HWND layer = nullptr;
wstring game;
int side = 0;
bool contact = false;
bool eligible(const Target &v) {
  return v.window == nullptr ||
         (v.version == study::generation && studying && !studyPaused && !study::resting &&
          extra.autoClose && (!studyEnd || clockMs() < studyEnd) &&
          GetForegroundWindow() == v.window && angry && !drag);
}
bool caption(HWND window, RECT &r) {
  TITLEBARINFOEX info = {sizeof(info)};
  DWORD_PTR ignored;
  if (!SendMessageTimeout(window, WM_GETTITLEBARINFOEX, 0, (LPARAM)&info,
                          SMTO_ABORTIFHUNG | SMTO_BLOCK, 80, &ignored))
    return false;
  r = info.rgrect[5];
  return r.right > r.left && r.bottom > r.top && !(info.rgstate[5] & (0x8000 | 1));
}
// A borderless game has no caption button. Only use its top corner
// as a visual target. Never send a mouse click or terminate a process.
bool gameTarget(HWND window, RECT &r) {
  if (caption(window, r))
    return true;
  if (!IsWindowVisible(window) || IsIconic(window) ||
      (GetWindowLongW(window, GWL_STYLE) & WS_CAPTION) == WS_CAPTION ||
      !GetWindowRect(window, &r) || r.right - r.left < 200 || r.bottom - r.top < 150)
    return false;
  r.left = r.right - 40;
  r.bottom = r.top + 32;
  return true;
}
DWORD gamePid = 0;
void stop() {
  if (layer)
    DestroyWindow(layer);
  layer = nullptr;
  started = 0;
  game.clear();
  contact = false;
}
void begin(Target t, wstring app) {
  if (started || !eligible(t) ||
      (!t.sequence && t.window && (app.empty() || study::appName(t.window) != app)))
    return;
  active = t;
  game = app;
  gamePid = 0;
  if (!game.empty())
    GetWindowThreadProcessId(t.window, &gamePid);
  started = clockMs();
  side = (t.rect.left + t.rect.right) / 2 > s.x + s.size / 2;
  layer = CreateWindowEx(
      WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT | WS_EX_LAYERED,
      L"STATIC", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
  if (!layer) {
    stop();
    return;
  }
  if (excludeCapture)
    SetWindowDisplayAffinity(layer, 0x11);
  ShowWindow(layer, SW_SHOWNOACTIVATE);
}
void preview() {
  RECT r{};
  if (!win || !panel || !GetWindowRect(panel, &r))
    return;
  int x = r.right - 24, y = r.top + 17;
  begin({nullptr, {x - 10, y - 10, x + 10, y + 10}, 0, 0});
}
float ease(float v) {
  v = clamp(v, 0.f, 1.f);
  return v * v * (3 - 2 * v);
}
// Replace the whole live forearm with a single continuous shoulder-to-tip
// curve. A bent elbow rises before the wrist reaches its target.
void draw(Graphics &g, PointF shoulder, PointF rest, PointF end, float amount, float scale,
          bool hit) {
  Art art{g};
  g.SetSmoothingMode(SmoothingModeAntiAlias);
  float lift = sinf(amount * 3.14159265f);
  float x = rest.X + (end.X - rest.X) * amount + (side ? 1 : -1) * lift * 42 * scale;
  float y = rest.Y + (end.Y - rest.Y) * amount - lift * 30 * scale;
  auto state = g.Save();
  g.TranslateTransform(shoulder.X, shoulder.Y);
  g.ScaleTransform(scale, scale);
  art.limb({0, 0}, {(x - shoulder.X) / scale, (y - shoulder.Y) / scale}, side ? 1 : -1, amount,
           hit);
  g.Restore(state);
  if (hit)
    for (int i = 0; i < 8; i++) {
      float a = i * .785398f;
      art.line(x + cosf(a) * 23, y + sinf(a) * 23, x + cosf(a) * 31, y + sinf(a) * 31, gold, 3);
    }
}
void tick(T now, Frame &f) {
  if (!started || now < started)
    return;
  T age = now - started;
  if (age >= 1210 || (!contact && !eligible(active)) || (!active.window && !angry)) {
    stop();
    return;
  }
  if (age < 210)
    return;
  float k = ease((age - 210) / 520.f) - ease((float(age) - 890) / 320.f);
  float scale = s.size / 360.f;
  Paw hand = f.hands[side];
  if (!hand.x)
    hand = goal(f, side ? 1 : -1);
  auto shoulder = Art::shoulder(f, side ? 1 : -1);
  PointF a(s.x + shoulder.X * scale, s.y + shoulder.Y * scale);
  PointF rest(s.x + hand.x * scale, s.y + hand.y * scale);
  PointF b((active.rect.left + active.rect.right) * .5f,
           (active.rect.top + active.rect.bottom) * .5f);
  float x = rest.X + (b.X - rest.X) * k + (side ? 1 : -1) * sinf(k * 3.14159265f) * 42 * scale;
  float y = rest.Y + (b.Y - rest.Y) * k - sinf(k * 3.14159265f) * 30 * scale;
  int pad = int(96 * max(1.f, scale));
  int left = int(min(a.X, x)) - pad, top = int(min(a.Y, y)) - pad;
  int w = int(abs(x - a.X)) + 2 * pad, h = int(abs(y - a.Y)) + 2 * pad;
  if (T(w) * h > 18000000) {
    stop();
    return;
  }
  BITMAPINFO bi = {};
  bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
  HDC dc = CreateCompatibleDC(nullptr);
  void *pixels = nullptr;
  auto bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
  if (!bmp) {
    DeleteDC(dc);
    stop();
    return;
  }
  auto old = SelectObject(dc, bmp);
  {
    Bitmap img(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)pixels);
    Graphics g(&img);
    g.Clear(Color(0, 0, 0, 0));
    g.TranslateTransform(-left, -top);
    draw(g, a, rest, b, k, scale, age >= 730 && age < 890);
  }
  POINT dst = {left, top}, src = {};
  SIZE size = {w, h};
  BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
  BOOL shown = UpdateLayeredWindow(layer, nullptr, &dst, &size, dc, &src, 0, &blend, ULW_ALPHA);
  SelectObject(dc, old);
  DeleteObject(bmp);
  DeleteDC(dc);
  if (shown)
    f.reachSide = side ? 1 : -1;
  if (shown && !contact && age >= 730 && age < 890 && eligible(active)) {
    contact = true;
    if (!game.empty()) {
      RECT r;
      DWORD pid = 0;
      GetWindowThreadProcessId(active.window, &pid);
      if (pid && pid == gamePid && gameTarget(active.window, r) && EqualRect(&r, &active.rect) &&
          (study::allowedApp(game, extra.games) ||
           study::stores::matchesGame(study::appPath(active.window), extra.games)) &&
          study::appName(active.window) == game && eligible(active))
        PostMessage(active.window, WM_CLOSE, 0, 0);
    } else
      touched = active.sequence;
  }
}
} // namespace reach
