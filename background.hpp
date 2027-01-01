// SPDX-License-Identifier: MIT
// Decode just the active GIF frame. Follow frame delays against a monotonic clock.
struct Backdrop {
  wchar_t path[MAX_PATH]{};
  Bitmap *image = nullptr;
  vector<T> ends;
  T start = 0;
  int current = -1;
  unsigned revision = 0;
  void clear() {
    delete image;
    image = nullptr;
    ends.clear();
    current = -1;
    path[0] = 0;
  }
  bool open(const wchar_t *fileName) {
    if (!*fileName) {
      clear();
      return true;
    }
    auto b = Bitmap::FromFile(fileName);
    GUID format{};
    if (!b || b->GetLastStatus() != Ok || b->GetRawFormat(&format) != Ok ||
        !IsEqualGUID(format, ImageFormatGIF) || !b->GetHeight() || !b->GetWidth() ||
        T(b->GetHeight()) * b->GetWidth() > 16777216) {
      delete b;
      return false;
    }
    UINT count = b->GetFrameCount(&FrameDimensionTime);
    if (!count || count > 10000) {
      delete b;
      return false;
    }
    UINT bytes = b->GetPropertyItemSize(PropertyTagFrameDelay);
    vector<BYTE> data(bytes);
    auto delays = (PropertyItem *)data.data();
    bool valid = bytes && b->GetPropertyItem(PropertyTagFrameDelay, bytes, delays) == Ok &&
                 delays->length >= 4 * count && delays->type == PropertyTagTypeLong;
    clear();
    image = b;
    lstrcpyn(path, fileName, MAX_PATH);
    T total = 0;
    for (UINT i = 0; i < count; i++) {
      T ms = valid ? ((UINT *)delays->value)[i] * 10ull : 100;
      ends.push_back(total += ms < 20 ? 100 : ms);
    }
    ++revision;
    start = clockMs();
    return true;
  }
  int select(T t) {
    if (!image)
      return -1;
    int i = upper_bound(ends.begin(), ends.end(), (t - start) % ends.back()) - ends.begin();
    if (i != current && image->SelectActiveFrame(&FrameDimensionTime, i) == Ok)
      current = i;
    return current;
  }
  void draw(Graphics &g) {
    if (!image)
      return;
    float w = image->GetWidth(), h = image->GetHeight(), scale = max(360 / w, 320 / h);
    auto state = g.Save();
    g.SetClip(RectF(0, 0, 360, 320), CombineModeIntersect);
    g.DrawImage(image, (360 - w * scale) / 2, (320 - h * scale) / 2, w * scale, h * scale);
    g.Restore(state);
  }
} gif;
void chooseGif() {
  wchar_t path[MAX_PATH] = {};
  OPENFILENAME dialog = {sizeof(dialog)};
  dialog.hwndOwner = panel;
  dialog.lpstrFilter = L"GIF\0*.gif\0";
  dialog.lpstrFile = path;
  dialog.nMaxFile = MAX_PATH;
  dialog.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST;
  if (!GetOpenFileName(&dialog))
    return;
  if (gif.open(path)) {
    extra.backdrop = 6;
    green = false;
  } else
    MessageBox(panel,
               tr(L"تعذر تشغيل ملف GIF. جرّب ملفًا أصغر.", L"Cannot open this GIF. Try a smaller file."),
               L"MyCat", MB_OK);
}
