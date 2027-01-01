// SPDX-License-Identifier: MIT
// Negative IDs refer to the original twelve INI slots. New looks are stored
// independently so deleting one never renumbers or rewrites another file.
namespace gallery {
constexpr int perPage = 6;
vector<int> ids;
int first = 0, selected = -1;
struct Tile {
  Look look{};
  bool loaded = false;
  Bitmap *image = nullptr;
} tiles[perPage];
wstring folder() { return wstring(file) + L".looks"; }
wstring key(int id) {
  wchar_t name[40];
  swprintf(name, 40, id < 0 ? L"إطلالة %d" : L"look-%09d.mycat", abs(id));
  return name;
}
wstring path(int id) { return folder() + L"\\" + key(id); }
bool read(int id, Look &out) {
  if (id < 0)
    return readLook(key(id).c_str(), out);
  FILE *in = _wfopen(path(id).c_str(), L"rb");
  if (!in)
    return false;
  bool ok = fread(&out, 1, sizeof(out), in) == sizeof(out) && getc(in) == EOF && valid(out);
  fclose(in);
  return ok;
}
void release() {
  for (auto &tile : tiles) {
    delete tile.image;
    tile.image = nullptr;
    tile.loaded = false;
  }
}
int size() { return int(ids.size()); }
int pages() { return max(1, (size() + perPage - 1) / perPage); }
bool picked() { return selected >= 0 && selected < perPage && tiles[selected].loaded; }
void show(int start) {
  release();
  selected = -1;
  first = clamp(start / perPage, 0, pages() - 1) * perPage;
  for (int i = 0; i < perPage && first + i < size(); i++)
    tiles[i].loaded = read(ids[first + i], tiles[i].look);
}
void reload() {
  ids.clear();
  WIN32_FIND_DATA d{};
  HANDLE search = FindFirstFile((folder() + L"\\look-*.mycat").c_str(), &d);
  if (search != INVALID_HANDLE_VALUE) {
    do {
      if (d.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))
        continue;
      int id = 0;
      if (swscanf(d.cFileName, L"look-%9d.mycat", &id) == 1 && id > 0 && key(id) == d.cFileName)
        ids.push_back(id);
    } while (FindNextFile(search, &d));
    FindClose(search);
  }
  sort(ids.rbegin(), ids.rend());
  for (int n = 1; n <= 12; n++) {
    Look old;
    if (read(-n, old))
      ids.push_back(-n);
  }
  show(0);
}
bool append(const Look &look) {
  if (!CreateDirectory(folder().c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
    return false;
  int id = ids.empty() ? 1 : max(1, ids.front() + 1);
  // CREATE_NEW protects an existing outfit if the directory changed externally.
  if (id > 999999999)
    return false;
  auto name = path(id);
  HANDLE out =
      CreateFile(name.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (out == INVALID_HANDLE_VALUE)
    return false;
  DWORD bytes = 0;
  bool ok = WriteFile(out, &look, sizeof(look), &bytes, nullptr) && bytes == sizeof(look);
  CloseHandle(out);
  if (!ok) {
    DeleteFile(name.c_str());
    return false;
  }
  ids.insert(ids.begin(), id);
  show(0);
  selected = 0;
  return picked();
}
bool removeSelected() {
  if (!picked())
    return false;
  int index = first + selected, id = ids[index];
  // Refuse to delete a different version than the one shown in the preview.
  Look check;
  if (!read(id, check) || memcmp(&check, &tiles[selected].look, sizeof(check)))
    return false;
  bool ok = id < 0 ? WritePrivateProfileString(L"looks", key(id).c_str(), nullptr, file)
                   : DeleteFile(path(id).c_str());
  if (!ok)
    return false;
  ids.erase(ids.begin() + index);
  show(first);
  return true;
}
// Render a complete outfit only once while its page is visible. A hover
// repaint then only needs to composite a small bitmap for each card.
Bitmap *thumbnail(int i) {
  auto &tile = tiles[i];
  if (!tile.image) {
    tile.image = new Bitmap(216, 192, PixelFormat32bppPARGB);
    Graphics g(tile.image);
    g.Clear(Color(0, 0, 0, 0));
    g.ScaleTransform(.6f, .6f);
    Look backup = s.l;
    s.l = tile.look;
    Art{g}.draw({});
    s.l = backup;
  }
  return tile.image;
}
} // namespace gallery
