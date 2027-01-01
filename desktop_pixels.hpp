// SPDX-License-Identifier: MIT
// The desktop window owns a premultiplied BGRA buffer. Its render path can
// blit the cached keyboard and composite articulated sprites directly. The
// settings and export paths still support arbitrary clipping through GDI+.
struct DesktopPixels {
  int w = 0, h = 0;
  U *pixels = nullptr;
  struct Layer {
    int width = 0, height = 0;
    vector<U> data;
    void reset(int x, int y) {
      width = x;
      height = y;
      if (data.capacity() > size_t(x * y) * 2)
        vector<U>().swap(data);
      data.resize(x * y);
    }
    void resizePhoto(Bitmap &source, int width, int height) {
      reset(width, height);
      Bitmap thumb(width, height, width * 4, PixelFormat32bppPARGB, (BYTE *)data.data());
      Graphics g(&thumb);
      g.SetPixelOffsetMode(PixelOffsetModeHalf);
      g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
      g.SetCompositingMode(CompositingModeSourceCopy);
      g.DrawImage(&source, Rect(0, 0, width, height), 0, 0, int(source.GetWidth()),
                  int(source.GetHeight()), UnitPixel);
    }
  };
  unsigned gifFrame = 0, gifId = 0;
  bool green = false;
  Layer keys, sky, portrait, fringe, resting, name;
  wstring label;
  bool folded = false;
  int theme = -1, scene = -1, pet = -1;
  int boardLeft = 0, boardTop = 0;
  void prepare(int width, int height, void *bits, int animal, int backdrop) {
    pixels = (U *)bits;
    if (w != width || h != height) {
      theme = scene = pet = -1;
      label.clear();
      name.reset(0, 0);
    }
    w = width;
    h = height;
    folded = false;
    if (animal != pet) {
      resting.reset(0, 0);
      portrait.reset(0, 0);
      fringe.reset(0, 0);
      pet = animal;
    }
    if (backdrop != scene) {
      sky.reset(0, 0);
      scene = backdrop;
    }
  }
  static inline U over(U value, U base) {
    unsigned alpha = value >> 24;
    if (alpha == 255)
      return value;
    if (!alpha)
      return base;
    unsigned inv = 256 - alpha - (alpha >> 7);
    constexpr U mask = 0x00ff00ff;
    return value + ((((base & mask) * inv + 0x00800080) >> 8) & mask) +
           (((((base >> 8) & mask) * inv + 0x00800080)) & 0xff00ff00);
  }
  void paste(const Layer &layer, int x, int y) {
    int cols = min(layer.width, w - x), rows = min(layer.height, h - y);
    for (int i = 0; i < rows; i++) {
      U *dst = pixels + (y + i) * w + x;
      const U *src = layer.data.data() + i * layer.width;
      for (int j = 0; j < cols; j++)
        dst[j] = over(src[j], dst[j]);
    }
  }
  // Map output pixel centres back to the layer. Interpolating premultiplied
  // colours keeps the edge clean during small rotations and subpixel travel.
  static inline U sample(const U *src, int stride, float u, float v) {
    int x = int(u), y = int(v);
    unsigned a = unsigned((u - x) * 256), b = unsigned((v - y) * 256);
    auto row = src + y * stride + x;
    return paws::blend(paws::blend(row[0], row[1], a), paws::blend(row[stride], row[stride + 1], a),
                       b);
  }
  void sprite(Graphics &g, const U *src, int width, int height, RectF dest, bool fine = false) {
    if (width < 2 || height < 2 || !pixels)
      return;
    Matrix mat;
    g.Flush(FlushIntentionSync);
    g.GetTransform(&mat);
    mat.Translate(dest.X, dest.Y);
    mat.Scale(dest.Width / width, dest.Height / height);
    PointF edge[] = {{0, 0}, {float(width), 0}, {0, float(height)}, {float(width), float(height)}};
    mat.TransformPoints(edge, 4);
    int l = w, r = 0, t = h, b = 0;
    for (auto p : edge) {
      l = min(l, int(floorf(p.X)));
      r = max(r, int(ceilf(p.X)));
      t = min(t, int(floorf(p.Y)));
      b = max(b, int(ceilf(p.Y)));
    }
    l = max(l, 0);
    t = max(t, 0);
    r = min(r, w);
    b = min(b, h);
    if (l >= r || t >= b || mat.Invert() != Ok)
      return;
    float a[6];
    mat.GetElements(a);
    float du = .25f * hypotf(a[0], a[2]), dv = .25f * hypotf(a[1], a[3]);
    bool aa = fine && (du > .39f || dv > .39f);
    for (int y = t; y < b; ++y) {
      float u = (l + .5f) * a[0] + (y + .5f) * a[2] + a[4] - .5f;
      float v = (l + .5f) * a[1] + (y + .5f) * a[3] + a[5] - .5f;
      U *dst = pixels + y * w;
      for (int x = l; x < r; ++x, u += a[0], v += a[1]) {
        if (u < 0 || v < 0 || u >= width - 1 || v >= height - 1)
          continue;
        U c;
        if (aa && u > du && v > dv && u < width - 1 - du && v < height - 1 - dv) {
          U top = paws::blend(sample(src, width, u - du, v - dv),
                              sample(src, width, u + du, v - dv), 128);
          U bottom = paws::blend(sample(src, width, u - du, v + dv),
                                 sample(src, width, u + du, v + dv), 128);
          c = paws::blend(top, bottom, 128);
        } else
          c = sample(src, width, u, v);
        dst[x] = over(c, dst[x]);
      }
    }
  }
  void sprite(Graphics &g, const Layer &layer, RectF dest) {
    sprite(g, layer.data.data(), layer.width, layer.height, dest);
  }
};
