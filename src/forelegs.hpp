// SPDX-License-Identifier: MIT
// Orbit and Doro have different skeletons, toe shapes and occluding contours.
// Use the actual two front legs as the moving surfaces. The torso cache has no
// forepaws in it. All positions sent to the solver are in pet coordinates.
namespace paws {
constexpr bool rigged(int pet) {
  return pet == 10 || pet == 11;
}
constexpr int W = 720, H = 472;
inline float ramp(float a, float b, float x) {
  float u = clamp((x - a) / (b - a), 0.f, 1.f);
  return u * u * (3 - 2 * u);
}
struct Section {
  float y, left, right;
};
// Silhouette cross sections measured in the supplied artwork. The folded
// shoulder and cuff are wider than the wrist on both of the cat's legs.
constexpr Section nearCat[] = {
    {573, -2, 162},   {664, -1, 192},   {745, 3, 209},    {815, 23, 237},   {913, 55, 254},
    {987, 79, 267},   {1084, 122, 276}, {1131, 128, 279}, {1161, 124, 281}, {1198, 119, 282},
    {1212, 120, 278}, {1228, 130, 264}, {1237, 169, 232}, {1244, 183, 214}};
constexpr Section farCat[] = {
    {565, 637, 801},  {648, 590, 853},  {720, 541, 842},  {781, 519, 833},  {841, 498, 819},
    {915, 494, 774},  {980, 491, 723},  {1058, 484, 667}, {1121, 477, 636}, {1168, 470, 618},
    {1193, 452, 620}, {1224, 443, 618}, {1240, 452, 611}, {1258, 477, 594}};
constexpr Section nearDoro[] = {{775, 217, 320}, {806, 215, 324}, {821, 211, 329}, {837, 214, 334},
                                {848, 216, 343}, {868, 221, 352}, {884, 228, 365}, {904, 235, 375},
                                {915, 239, 378}, {935, 249, 380}, {955, 260, 379}, {973, 275, 373},
                                {988, 292, 365}, {1002, 308, 347}};
constexpr Section farDoro[] = {
    {793, 481, 664},  {832, 465, 684},  {852, 459, 690}, {870, 463, 698},  {904, 473, 701},
    {930, 476, 701},  {953, 481, 702},  {981, 494, 702}, {1007, 510, 702}, {1032, 532, 701},
    {1051, 557, 692}, {1072, 588, 674}, {1087, 614, 644}};
struct Bone {
  float x, y, toeX, toeY, unit, baseX, baseY;
  const Section *rows;
  int count;
  PointF socket() const { return {baseX + x * unit, baseY + y * unit}; }
  PointF rest() const { return {baseX + toeX * unit, baseY + toeY * unit}; }
  Section edge(float v) const {
    int i = 1;
    while (i + 1 < count && v > rows[i].y)
      ++i;
    auto a = rows[i - 1], b = rows[i];
    float t = clamp((v - a.y) / (b.y - a.y), 0.f, 1.f);
    return {v, a.left + (b.left - a.left) * t, a.right + (b.right - a.right) * t};
  }
};
const Bone &bind(int pet, int side) {
  constexpr static Bone joints[2][2] = {
      {{99, 694, 202, 1173, 229.f / 1254, 61, 1, nearCat, int(size(nearCat))},
       {676, 706, 531, 1192, 229.f / 1254, 61, 1, farCat, int(size(farCat))}},
      {{269, 805, 317, 944, 241.f / 1200, 59, 4, nearDoro, int(size(nearDoro))},
       {568, 837, 601, 1020, 241.f / 1200, 59, 4, farDoro, int(size(farDoro))}}};
  return joints[pet - 10][side > 0];
}
// Packed, premultiplied ARGB. The renderer can interpolate transparent fur
// without a dark border and without allocating a GDI object for every slice.
inline U blend(U a, U b, unsigned t) {
  constexpr U mask = 0x00ff00ff;
  return ((((a & mask) * (256 - t) + (b & mask) * t) >> 8) & mask) |
         ((((a >> 8) & mask) * (256 - t) + ((b >> 8) & mask) * t) & 0xff00ff00);
}
inline U mix(U a, U b, float t) {
  return blend(a, b, unsigned(clamp(t, 0.f, 1.f) * 256 + .5f));
}
} // namespace paws
#include "desktop_pixels.hpp"
namespace paws {
struct Foreleg {
  vector<U> texels;
  int width = 0, height = 0;
  float x0 = 0, y0 = 0;
  // Build an alpha contour once. The left and right paws are sampled from
  // their own toes, including the ink, soft outside edges and fur creases.
  void capture(int pet, int side, const U *source) {
    const auto &b = paws::bind(pet, side);
    bool cat = pet == 10;
    float left = b.x, right = b.x;
    for (int i = 0; i < b.count; ++i) {
      left = min(left, b.rows[i].left);
      right = max(right, b.rows[i].right);
    }
    auto pivot = b.socket();
    int x = int(floorf((b.baseX + left * b.unit) * 2)) - 2;
    int y = int(floorf((b.baseY + b.rows[0].y * b.unit) * 2)) - 2;
    x0 = x * .5f - pivot.X;
    y0 = y * .5f - pivot.Y;
    width = int(ceilf((b.baseX + right * b.unit) * 2)) - x + 3;
    height = int(ceilf((b.baseY + b.rows[b.count - 1].y * b.unit) * 2)) - y + 3;
    texels.assign(width * height, 0);
    for (int j = 1; j < height - 1; ++j) {
      float v = ((y + j + .5f) * .5f - b.baseY) / b.unit;
      auto e = b.edge(v);
      if (v < b.rows[0].y || v > b.rows[b.count - 1].y)
        continue;
      for (int i = 1; i < width - 1; ++i) {
        float u = ((x + i + .5f) * .5f - b.baseX) / b.unit;
        float d = min(u - e.left, e.right - u);
        if (d < 0)
          continue;
        U c = source[(y + j) * W + x + i];
        if (cat) {
          float radius = side < 0 ? 105.f : 149.f;
          float t = (u - b.x) / radius;
          float shoulder = b.rows[0].y + min(1.65f, t * t) * 83;
          float alpha = ramp(shoulder, shoulder + 114, v) * ramp(0, v > 1110 ? 6.f : 14.f, d);
          // Contact shade follows the moving inner edge.
          float shade = (1 - ramp(0, 29, d)) * ramp(690, 835, v) * (1 - ramp(1090, 1200, v));
          c = mix(c, c & 0xff000000, .145f * shade);
          c = mix(0, c, alpha);
        } else {
          // The top of the white sleeve is open to the torso. Continue the
          // existing ink along the short edge previously hidden by the belly.
          float start = b.rows[0].y;
          bool outer = side < 0 && u < b.x;
          if (v < (side < 0 ? 923.f : 960.f)) {
            float startLine = outer ? 788.f : side < 0 ? 820.f : 844.f;
            float dist = hypotf(min(v - startLine, 0.f), d - 10.f);
            auto sleeve = mix(0xfffefefe, 0xff050407, 1 - ramp(9, 11, dist));
            c = mix(sleeve, c, side < 0 ? ramp(904, 923, v) : ramp(938, 960, v));
          }
          c = mix(0, c, ramp(start, start + 2.f, v) * ramp(0, 2.5f, d));
        }
        texels[j * width + i] = c;
      }
    }
  }
};
struct Rig {
  vector<U> torso;
  Bitmap *body = nullptr;
  Foreleg leg[2];
  void discardBody() {
    delete body;
    body = nullptr;
    vector<U>().swap(torso);
  }
  void release() {
    discardBody();
    for (auto &arm : leg)
      arm = Foreleg{};
  }
  // Project the continuous white chest and flank around the hidden part
  // of the belly. This geometry stays in place when either leg lifts.
  static U coat(const U *src, int x, int y) {
    auto c = src[y * W + x];
    constexpr float z = 1254.f / 229;
    float u = ((x + .5f) * .5f - 61) * z, v = ((y + .5f) * .5f - 1) * z;
    if (v <= 600 || u < 0 || u > 950)
      return c;
    float p = ramp(631, 865, v);
    if (!p)
      return c;
    float t = clamp((v - 693) / 531.f, 0.f, 1.f);
    float left = 6 + 295 * (1 - sqrtf(max(0.f, 1 - t * t))) + 10 * t;
    float floorY = 1224.f - .0002f * (u - 589) * (u - 589);
    float fade = ramp(-2, 5, u - left) * ramp(-3, 5, floorY - v);
    // The source chest is visible between both forelegs. Wrap its texture
    // outwards and blend into the untouched flank, preserving the coat.
    float vbody = min(1181.f, v - 23 * t);
    // Keep the grain of the fur the same size across the chest. Crossfade
    // short overlapping strips before a wrap, never magnify a single column.
    float pass = floorf((u - 295.f) / 123.f);
    float x1 = u - 123.f * pass, x2 = x1 + 123.f;
    float sy = vbody - abs(u - 360) * .045f + 10 * sinf((u - 335) * .016f);
    auto strand = [&](float sx, float offset) {
      float bx = 2 * (61 + sx / z) - .5f, by = 2 * (1 + (sy + offset) / z) - .5f;
      int ix = int(bx), iy = int(by);
      auto line = src + iy * W + ix;
      return mix(mix(line[0], line[1], bx - ix), mix(line[W], line[W + 1], bx - ix), by - iy);
    };
    float phase = 6 * sinf(pass * 2.f);
    U belly = strand(x1, phase);
    if (x1 < 335)
      belly = mix(strand(x2, 6 * sinf((pass - 1) * 2.f)), belly, ramp(295, 335, x1));
    float shade =
        .05f * ramp(0, 180, abs(u - 384)) + .11f * ramp(1000, 1230, v) + .19f * ramp(477, 851, u);
    belly = mix(belly, 0xff2b1c20, shade);
    float edge = 855 - clamp((v - 735) * .40f, 0.f, 172.f);
    float side = ramp(edge - 85, edge + 77, u);
    U flank = src[y * W + int(2 * (61 + (edge + 46 + (u - edge) * .46f) / z))];
    if ((flank >> 24) > 128)
      belly = mix(belly, flank, side);
    float replace = p * (1 - ramp(edge + 15, edge + 99, u));
    return mix(c, mix(0, belly, fade), replace);
  }
  static U doro(const U *src, int x, int y) {
    U c = src[y * W + x];
    float u = ((x + .5f) * .5f - 59) * 1200 / 241;
    float v = ((y + .5f) * .5f - 4) * 1200 / 241;
    if (u < 203 || u > 807 || v < 807)
      return c;
    // Close the underside with one white curve behind the two front legs.
    // Preserve the back leg and the unmodified pink hair over the chest.
    float bottom = u < 576 ? 925 - .0008f * (u - 576) * (u - 576)
                           : 925.f - .00152f * powf(max(0.f, u - 670), 2);
    if (u < 217 && v >= 818)
      return 0;
    if (u < 226 && v < 818)
      return c;
    if (v < 850 && u > 405)
      return c;
    if (u < 307 && v < 817)
      return c;
    U body = mix(0xfffefefe, 0xff08070a, ramp(bottom - 12, bottom - 8, v));
    body = mix(body, 0, ramp(bottom + 8, bottom + 12, v));
    return mix(body, c, ramp(789, 805, u));
  }
  bool load(int pet, Bitmap &source) {
    if (body)
      return true;
    vector<U> raw(W * H);
    BitmapData data = {};
    data.Width = W;
    data.Height = H;
    data.Stride = 4 * W;
    data.PixelFormat = PixelFormat32bppPARGB;
    data.Scan0 = raw.data();
    Rect rc(0, 0, W, H);
    if (source.LockBits(&rc, ImageLockModeRead | ImageLockModeUserInputBuf, PixelFormat32bppPARGB,
                        &data) != Ok)
      return false;
    source.UnlockBits(&data);
    for (int i = 0; i < 2; ++i)
      leg[i].capture(pet, i ? 1 : -1, raw.data());
    torso = raw;
    for (int y = 210; y < H; ++y)
      for (int x = 95; x < 500; ++x)
        torso[y * W + x] = pet == 10 ? coat(raw.data(), x, y) : doro(raw.data(), x, y);
    body = new Bitmap(W, H, 4 * W, PixelFormat32bppPARGB, (BYTE *)torso.data());
    return body->GetLastStatus() == Ok;
  }
};
Rig rigs[2];
inline Rig &rig(int pet) {
  return rigs[pet - 10];
}
inline void release(int keep) {
  for (int n : {10, 11})
    if (n != keep)
      rig(n).release();
}

// The torso leans under a moving shoulder. Resting paws inherit the same
// transform, but a toe on a switch stays planted in keyboard coordinates.
struct BodyPose {
  float x, y, angle, sx, sy;
  static constexpr float radians = .01745329252f;
  PointF map(PointF p) const {
    float a = angle * radians, c = cosf(a), s = sinf(a);
    float u = (p.X - 180) * sx, v = (p.Y - 228) * sy;
    return {x + c * u - s * v, y + s * u + c * v};
  }
  void apply(Graphics &g) const {
    g.TranslateTransform(x, y);
    g.RotateTransform(angle);
    g.ScaleTransform(sx, sy);
    g.TranslateTransform(-180, -228);
  }
};
// A curved two-bone strip for each front limb. The shoulder is the pivot,
// the middle of the arm takes up reach, and the wrist turns into the key.
// The last rows are rigid in the hand's frame, preserving the exact toes
// instead of stretching their pixels across the keyboard.
void draw(Graphics &g, int pet, int side, PointF root, PointF tip, float bodyAngle = 0,
          float scale = 1, float reach = 0, float press = 0, DesktopPixels *live = nullptr) {
  const auto &leg = rig(pet).leg[side > 0];
  if (leg.texels.empty())
    return;
  const auto &b = paws::bind(pet, side);
  PointF base = b.socket(), paw = b.rest();
  float rx = paw.X - base.X, ry = paw.Y - base.Y;
  float dx = (tip.X - root.X) / scale, dy = (tip.Y - root.Y) / scale;
  float d = hypotf(dx, dy), movement = hypotf(dx - rx, dy - ry);
  float moving = ramp(.25f, 34.f, movement);
  float neutral = bodyAngle * BodyPose::radians;
  // Align the shaft on very long reaches so a remote close button
  // never requires a screen-sized texture or clips a diagonal wrist.
  float longReach = max(0.f, d - hypotf(rx, ry)) * ramp(210.f, 320.f, d);
  float rot = atan2f(-dx, dy) - atan2f(-rx, ry + longReach);
  float delta = remainderf(rot - neutral, 6.2831853f);
  // A small counter-rotation keeps the toes down on diagonal strokes.
  float turn = neutral + delta * (1 - (.21f - .13f * reach) * (1 - ramp(92, 224, d)) * moving);
  float co = cosf(turn), si = sinf(turn);
  // In a diagonal reach place the leading toe on the key rather than
  // aiming the centre of the wrist at it. Preserve the neutral rest pose.
  float contact = reach > 0 ? 0 : ramp(0.f, 15.f, movement) * ramp(216, 228, tip.Y);
  float toe = pet == 10 ? (side < 0 ? 10.7f : 10.9f) : side < 0 ? 10.f : 11.5f;
  dx += si * toe * contact;
  dy += (12.f - co * toe) * contact;
  float xTravel = co * dx + si * dy - rx;
  float yTravel = -si * dx + co * dy - ry;
  float bend = side * (pet == 10 ? 6.8f : 4.f) * moving + side * 19 * reach;
  bend *= min(1.f, d / 44.f);
  const float begin = pet == 11 ? 3.5f : leg.y0 * .62f;
  const float end = ry - (pet == 10 ? 9.f : 5.f);
  float warpedEnd = max(begin + 5.f, end + yTravel);
  // Always render in bone space. Even an across-screen reach needs only
  // a narrow scratch buffer. This memory is reused for the next arm.
  int margin = int(ceilf(abs(bend) * 2)) + 4;
  int w = leg.width + 2 * margin + int(ceilf(abs(xTravel) * 2));
  float lx = leg.x0 + min(0.f, xTravel) - margin * .5f;
  int h = min(1600, max(4, int(ceilf((leg.height * .5f + warpedEnd - end) * 2))));
  if (w > 512 || h <= 0)
    return;
  static vector<U> part;
  part.assign(size_t(w) * h, 0);
  // Keep the palm and the socket at native density, including very long
  // reaches. Only the forearm between them changes length.
  float tipScale = 1 - .09f * press;
  float height = warpedEnd - leg.y0 + (leg.height * .5f + leg.y0 - end) * tipScale;
  for (int j = 0; j < h; ++j) {
    float localY = leg.y0 + (j + .5f) * height / h;
    float t = clamp((localY - begin) / (warpedEnd - begin), 0.f, 1.f);
    float srcY = localY < begin        ? localY
                 : localY >= warpedEnd ? end + (localY - warpedEnd) / tipScale
                                       : begin + t * (end - begin);
    float ty = (srcY - leg.y0) * 2 - .5f;
    int v = int(floorf(ty));
    if (v < 0 || v + 1 >= leg.height)
      continue;
    unsigned sy = unsigned(256 * (ty - v));
    float arc = t * (1 - t) * 4;
    float shift = xTravel * t + bend * arc;
    float offset = (leg.x0 + shift - lx) * 2;
    int left = int(ceilf(offset));
    unsigned sx = unsigned((left - offset) * 256);
    const U *r = leg.texels.data() + v * leg.width;
    if (left < 0 || left + leg.width > w)
      continue;
    U *out = part.data() + j * w + left;
    for (int k = 0; k < leg.width - 1; ++k) {
      U a = blend(r[k], r[k + 1], sx);
      U b = blend(r[k + leg.width], r[k + leg.width + 1], sx);
      out[k] = blend(a, b, sy);
    }
  }
  auto saved = g.Save();
  g.TranslateTransform(root.X, root.Y);
  g.RotateTransform(turn / BodyPose::radians);
  g.ScaleTransform(scale, scale);
  if (live) {
    live->sprite(g, part.data(), w, h, RectF(lx, leg.y0, w * .5f, height), true);
  } else {
    Bitmap image(w, h, 4 * w, PixelFormat32bppPARGB, (BYTE *)part.data());
    g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
    g.DrawImage(&image, lx, leg.y0, w * .5f, height);
  }
  g.Restore(saved);
}
} // namespace paws
