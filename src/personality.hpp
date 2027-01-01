// SPDX-License-Identifier: MIT
// Stored separately to preserve existing .mycat files and binary profiles.
constexpr int appListCapacity = 2048;
struct Extras {
  wchar_t name[21]{};
  int backdrop = 0, hideSleeping = 0, glasses = 1, autoClose = 1;
  wchar_t sites[1024] =
      L"instagram.com\r\ntiktok.com\r\nfacebook.com\r\nx.com\r\ntwitter.com\r\nsnapchat."
      L"com\r\nreddit."
      L"com\r\ndiscord.com\r\ntwitch.tv\r\npoki.com\r\ncrazygames.com\r\nroblox.com\r\nchess."
      L"com\r\nfriv.com\r\nminiclip.com\r\nstore.steampowered.com";
  wchar_t games[appListCapacity] =
      L"RobloxPlayerBeta.exe\r\nFortniteClient-Win64-Shipping.exe\r\nVALORANT-Win64-Shipping."
      L"exe\r\ncs2.exe\r\nLeague of Legends.exe\r\nMinecraft.Windows.exe\r\nRocketLeague.exe";
} extra;
// The original on-disk struct ended with a 512-character app list.
constexpr DWORD legacyExtrasSize = offsetof(Extras, games) + 512 * sizeof(wchar_t);
static_assert(legacyExtrasSize == 3132);
bool readExtras(const wchar_t *profile, Extras &out) {
  Extras value{};
  if (!GetPrivateProfileStructW(L"MYCAT", L"custom", &value, sizeof(value), profile)) {
    value = Extras{};
    if (!GetPrivateProfileStructW(L"MYCAT", L"custom", &value, legacyExtrasSize, profile))
      return false;
    value.games[511] = 0;
  }
  if (unsigned(value.backdrop) > 6)
    return false;
  value.name[20] = value.sites[1023] = value.games[appListCapacity - 1] = 0;
  out = value;
  return true;
}
bool studying = false, angry = false;
T studyEnd = 0, typingUntil = 0;
int stroke[2]{};
T until[2]{};
T clockUs() {
  static LARGE_INTEGER frequency = []() {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return f;
  }();
  LARGE_INTEGER v;
  QueryPerformanceCounter(&v);
  return T(double(v.QuadPart) * 1000000. / frequency.QuadPart);
}
T clockMs() {
  return clockUs() / 1000;
}
// Closed-form damped spring. Carry the velocity through a retarget, even
// when the next key is pressed before the preceding gesture has finished.
struct Spring {
  float x = 0, v = 0;
  float follow(float target, float rate, float dt, float damping = .86f) {
    float y = x - target, w = rate * sqrtf(1 - damping * damping), a = rate * damping;
    float decay = expf(-a * dt), c = cosf(w * dt), b = sinf(w * dt) / w;
    x = target + decay * (y * c + (v + a * y) * b);
    v = decay * (v * c - (a * v + rate * rate * y) * b);
    if (fabsf(target - x) < .018f && fabsf(v) < .3f) {
      x = target;
      v = 0;
    }
    return x;
  }
};
constexpr T strikeMs = 152;
constexpr T attentionMs = 430;

// Position and velocity are in logical pixels and pixels per second. Each
// gesture starts at the current pose, including a mid-air change of key.
// A shorter horizontal curve lets the wrist lead the downward stroke.
struct PawGlide {
  Paw position{}, speed{}, origin{}, tangent{}, destination{};
  int target = 0;
  T start = 0;
  float seconds = 0, lift = 0, pressure = 0, initialPressure = 0;
  bool moving = false;

  void reset(Paw p) {
    *this = {};
    position = origin = p;
  }

  static float curve(float a, float b, float v, float t, float duration, float arch, float &slope) {
    float u = clamp(t / duration, 0.f, 1.f);
    float r = 1 - u;
    slope =
        (6 * (b - a) * u * r - 32 * arch * u * r * (1 - 2 * u)) / duration + v * r * (1 - 3 * u);
    return a + (b - a) * (u * u * (3 - 2 * u)) + v * duration * u * r * r -
           16 * arch * u * u * r * r;
  }

  void sample(T now) {
    bool strike = target > 0;
    auto end = destination;
    float t = (now - start) * .001f;
    if (!moving || t >= seconds) {
      position = end;
      speed = {};
      pressure = strike ? 1.f : 0.f;
      moving = false;
      return;
    }
    float dxTime = seconds * (strike ? .76f : 1.f);
    float dyTime = seconds * (!target ? .88f : 1.f);
    Paw p = {curve(origin.x, end.x, tangent.x, t, dxTime, 0, speed.x),
             curve(origin.y, end.y, tangent.y, t, dyTime, lift, speed.y)};
    p.x = clamp(p.x, 18.f, 352.f);
    p.y = clamp(p.y, 174.f, 304.f);
    position = p;
    pressure = initialPressure * (1 - paws::ramp(0, .041f, t));
    if (strike)
      pressure += paws::ramp(.76f, 1, t / seconds);
  }

  void advance(Paw end, int next, bool tap, T now, T eventTime) {
    bool strike = next > 0;
    // Held keys repeat faster than an entire gesture. Finish the current
    // landing before lifting again. The other hand has an independent clock.
    if (next != target || (tap && strike && now - start >= 112)) {
      // Evaluate the outgoing curve at the input timestamp rather than
      // recycling the previous frame. Fast reversals keep their momentum.
      T onset = tap && eventTime && eventTime <= now ? max(eventTime, now - min<T>(now, 17)) : now;
      if (moving)
        sample(max(start, onset));
      origin = position;
      initialPressure = pressure;
      bool returning = !next && target != 0;
      float across = fabsf(end.x - origin.x);
      float raised = paws::ramp(213, 245, origin.y);
      seconds = strike       ? .096f + .016f * min(1.f, across / 117)
                : next == -1 ? .154f
                : returning  ? .174f
                             : .234f;
      lift = strike       ? 4 + min(10.f, across * .10f) + raised * 24
             : next == -1 ? 10
             : returning  ? 6
                          : 0;
      // Bound the tangent on sharp reversals to protect the canvas edges.
      tangent = {clamp(speed.x, -630.f, 630.f), clamp(speed.y, -520.f, 520.f)};
      start = onset;
      target = next;
      moving = true;
    }
    destination = end;
    sample(now);
  }
};

struct Motion {
  T cursorUntil = 0;
  Spring offsetX, offsetY, gazeX, gazeY, attention, nod, tilt, nap, cuddle, twitch;
  Spring balance, weight, head, energy{1, 0};
  PawGlide paw[2];
  bool pending[2]{};
  T eventTime[2]{};
  int posedPet = -1;
  T last = 0;
  void tap(int side, T time = 0) {
    pending[side > 0] = true;
    eventTime[side > 0] = time;
  }

  bool update(Frame &f, T now, bool typing, bool quiet, bool priv) {
    bool changed = posedPet != s.l.animal;
    float dt = last ? min(.1f, (now - last) * .001f) : .016f;
    last = now;
    float seconds = (now % 60000) * .001f;
    float activity = energy.follow(quiet || f.sleep ? 0 : 1, 6, dt, .95f);
    float slowBreath = sinf(6.2831853f * seconds * .25f);
    f.rest = clamp(nap.follow(f.sleep ? 1 : 0, f.sleep ? 8.f : 25.f, dt, .92f), 0.f, 1.f);
    f.breath = activity * sinf(6.2831853f * seconds * .3f) + .7f * f.rest * slowBreath;
    f.bob = f.music && !f.sleep ? 2.6f * sinf(6.2831853f * seconds * 1.6f) : f.breath * 1.5f;
    f.tail = (activity * 8 + f.rest * 2.4f) * slowBreath +
             (activity + f.rest) * 1.8f * sinf(6.2831853f * seconds * .55f);
    float targetX = f.dx, targetY = f.dy;
    f.tracking = now < cursorUntil && !priv && !f.sleep && !typing && !painting;
    POINT cursor{};
    if (!priv && !f.sleep)
      GetCursorPos(&cursor);
    float nx = (cursor.x - GetSystemMetrics(SM_XVIRTUALSCREEN)) /
               float(max(1, GetSystemMetrics(SM_CXVIRTUALSCREEN)));
    float ny = (cursor.y - GetSystemMetrics(SM_YVIRTUALSCREEN)) /
               float(max(1, GetSystemMetrics(SM_CYVIRTUALSCREEN)));
    f.mx = offsetX.follow(!priv && !f.sleep ? (nx - .5f) * 10 : 0, 30, dt);
    f.my = offsetY.follow(!priv && !f.sleep ? (ny - .5f) * 31 : 0, 30, dt);
    if (typing && key > 0 && key <= keyCount) {
      auto r = facingPet(layout[key - 1]);
      targetX = clamp((r.X + r.Width * .5f - 180) * .054f, -7.4f, 7.4f);
      targetY = 6.5f;
    }
    // Eyes lead, the head follows and the shoulders settle last.
    float response = (pending[0] || pending[1]) ? min(dt, .017f) : dt;
    f.dx = gazeX.follow(targetX, 34, response);
    f.dy = gazeY.follow(targetY, 30, response);
    f.headTurn = head.follow(f.dx, 18, dt, .82f);
    f.lookDown = attention.follow(typing ? 1 : 0, typing ? 20.f : 12.f, response);
    f.pat = cuddle.follow(f.pet ? 1 : 0, 14, dt, .75f);
    float cycle = float(now % 8200);
    f.flick = twitch.follow(!original(s.l.animal) && !quiet && !f.sleep &&
                                    (cycle < 125 || (cycle > 260 && cycle < 350))
                                ? 1.f
                                : 0.f,
                            27, dt, .68f);
    float blinkTime = float(now % 4960);
    f.blink = f.closed || f.sleep ? 1.f
              : original(s.l.animal)
                  ? 0.f
                  : paws::ramp(0, 82, blinkTime) * (1 - paws::ramp(87, 214, blinkTime));
    bool busy = f.tracking || typing || f.mouse || f.pet || f.key || f.second ||
                (!priv && !f.sleep && f.blink > 0) || f.flick != 0 || f.dx != targetX ||
                f.dy != targetY || f.rest != float(f.sleep) || f.pat != float(f.pet) ||
                f.lookDown != 0;
    auto sh = figure(s.l);
    float shift = 0, dip = 0, touches = 0;
    for (int i = 0; i < 2; ++i) {
      int side = i ? 1 : -1;
      Paw dest = goal(f, side), home = restingPaw(sh, side);
      int target = f.sleep ? -3 : f.pad ? -2 : 0;
      if (!target) {
        for (int idx : {f.key, f.second})
          if (idx && handFor(idx) == i) {
            target = idx;
            break;
          }
        if (!target && i == 0 && (f.mouse || f.tracking))
          target = -1;
      }
      if (!target && !original(s.l.animal)) {
        // The free wrist hovers over the chest during a typing burst.
        bool coat = s.l.suit >= 7 && s.l.suit <= 18;
        float height = max(0.f, home.y - (coat ? 207.f : 184.f));
        dest.y -= min(31.f, height) * f.lookDown;
        dest.y += f.breath * .85f;
        dest.x += side * min(16.f, sh.shoulders * .35f) * f.lookDown;
        if (i && !f.reachSide) {
          // Tuck a free paw away from a crossing stroke on U, J or M.
          float crossing = paws::ramp(164, 235, paw[0].position.x);
          dest.x += crossing * 12;
          dest.y -= crossing * (coat ? 2 : 7);
        }
      }
      auto &hand = paw[i];
      if (changed)
        hand.reset(home);
      if (priv || painting)
        hand.reset(dest);
      hand.advance(dest, target, pending[i], now, eventTime[i]);
      pending[i] = false;
      f.hands[i] = hand.position;
      f.pressure[i] = hand.pressure;
      touches += hand.pressure;
      shift += (hand.position.x - home.x) * .044f;
      dip += max(0.f, hand.position.y - home.y) * .032f;
      busy |= hand.moving;
    }
    f.bounce = nod.follow(min(1.55f, touches * 1.24f), 37, dt, .64f);
    f.roll = tilt.follow((f.pressure[1] - f.pressure[0]) * .94f, 24, dt, .73f);
    f.lean = balance.follow(clamp(shift, -6.f, 6.f), 21, dt, .79f);
    f.sink = weight.follow(min(4.f, dip), 25, dt, .76f);
    f.tail -= f.lean * .43f;
    f.animated = true;
    posedPet = s.l.animal;
    return busy || f.bounce != 0 || f.roll != 0 || fabsf(head.x - f.dx) > .02f ||
           fabsf(balance.v) > 1 || fabsf(weight.v) > 1;
  }
} motion;

// Keep an absolute QPC deadline. A 16 ms repeating timer runs at 62.5 Hz
// and slowly beats against a 60 Hz display. A late frame is skipped rather
// than followed by a burst of catch-up work. No busy wait or global timer.
HANDLE frameTimer = nullptr;
int frameRate = 0;
void pace(int hz) {
  static T deadline = 0;
  if (!win)
    return;
  const T now = clockUs(), interval = (1000000 + hz / 2) / hz;
  if (frameRate != hz || deadline + interval <= now)
    deadline = now + interval;
  else if (deadline <= now + 1000)
    deadline += interval;
  if (frameTimer) {
    LARGE_INTEGER due;
    due.QuadPart = -10LL * LONGLONG(max<T>(1, deadline - now));
    if (SetWaitableTimer(frameTimer, &due, 0, nullptr, nullptr, FALSE)) {
      frameRate = hz;
      return;
    }
    CloseHandle(frameTimer);
    frameTimer = nullptr;
    frameRate = 0;
  }
  if (frameRate != hz)
    SetTimer(win, 1, UINT((interval + 500) / 1000), nullptr);
  frameRate = hz;
}
bool shouldSleep(DWORD idleMs, bool controllerIdle) {
  return !studying && !angry && !painting && !drag && s.sleep && idleMs > DWORD(s.sleep * 1000) &&
         controllerIdle;
}
bool hideForSleep(bool asleep) {
  return asleep && extra.hideSleeping;
}
bool studyPaused = false;
T studyStart = 0, breakStart = 0;
int sessionSeconds(T now) {
  T t = studyPaused ? breakStart : now;
  return studyEnd ? (studyEnd > t ? int((studyEnd - t + 999) / 1000) : 0)
                  : int((t - studyStart) / 1000);
}
void toggleBreak(T now) {
  if (!studying)
    return;
  if (!studyPaused) {
    studyPaused = true;
    breakStart = now;
  } else {
    studyStart += now - breakStart;
    if (studyEnd)
      studyEnd += now - breakStart;
    studyPaused = false;
  }
}
