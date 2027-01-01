// Decode the original bytes from the executable. A single transient source
// is kept while a pose is being cached. The six display surfaces are lazy.
struct Artwork {
  IStream *stream = nullptr;
  Bitmap *source = nullptr;
  bool open(int number) {
    auto resource = FindResource(nullptr, MAKEINTRESOURCE(410 + number), RT_RCDATA);
    if (!resource)
      return false;
    auto bytes = SizeofResource(nullptr, resource);
    auto data = LockResource(LoadResource(nullptr, resource));
    if (!data || !bytes || FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &stream)))
      return false;
    ULONG n = 0;
    LARGE_INTEGER zero = {};
    if (FAILED(stream->Write(data, bytes, &n)) || n != bytes ||
        FAILED(stream->Seek(zero, STREAM_SEEK_SET, nullptr)))
      return false;
    source = Bitmap::FromStream(stream, FALSE);
    return source && source->GetLastStatus() == Ok;
  }
  ~Artwork() {
    delete source;
    if (stream)
      stream->Release();
  }
};
struct Portraits {
  Bitmap *pose[6]{};
  void release(int keep = -1) {
    paws::release(keep);
    for (int i = 0; i < 6; i++)
      if (keep != i + 10) {
        delete pose[i];
        pose[i] = nullptr;
      }
  }
} portraits;
static constexpr bool original(int n) {
  return n >= 10 && n <= 15;
}
// Only builds that contain the separate local art pack expose it in the UI.
bool hasPortraitPack() {
  static const bool present = FindResource(nullptr, MAKEINTRESOURCE(410), RT_RCDATA) != nullptr;
  return present;
}
int petCount() {
  return hasPortraitPack() ? 16 : 10;
}
