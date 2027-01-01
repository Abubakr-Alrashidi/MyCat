// SPDX-License-Identifier: MIT
// Local store metadata only. A shortcut supplies an identifier, never a
// trusted path or a command to run. This code runs on the UI thread.
namespace stores {
wstring norm(wstring path) {
  replace(path.begin(), path.end(), L'/', L'\\');
  while (!path.empty() && path.back() == L'\\')
    path.pop_back();
  return path;
}
bool local(const wstring &p) {
  return p.size() > 3 && iswalpha(p[0]) && p[1] == ':' && p[2] == '\\' &&
         p.find(L"..") == wstring::npos && p.find_first_of(L":*?\"", 2) == wstring::npos &&
         GetDriveTypeW(p.substr(0, 3).c_str()) == DRIVE_FIXED;
}
wstring readText(const wstring &path) {
  if (!local(path))
    return {};
  FILE *file = _wfopen(path.c_str(), L"rb");
  if (!file)
    return {};
  fseek(file, 0, SEEK_END);
  long n = ftell(file);
  rewind(file);
  if (n <= 0 || n > 4194304) {
    fclose(file);
    return {};
  }
  string raw(n, 0);
  auto size = fread(raw.data(), 1, n, file);
  fclose(file);
  if (size != size_t(n))
    return {};
  if (raw.starts_with("\xff\xfe"))
    return wstring((const wchar_t *)(raw.data() + 2), (n - 2) / 2);
  wstring text(n, 0);
  text.resize(MultiByteToWideChar(CP_UTF8, 0, raw.data(), n, text.data(), n));
  return text;
}
// The fields we need are quoted strings in both VDF and Epic manifests.
wstring field(const wstring &text, const wstring &key, size_t *cursor = nullptr) {
  auto pos = text.find(L"\"" + key + L"\"", cursor ? *cursor : 0);
  if (pos == wstring::npos)
    return {};
  pos = text.find_first_not_of(L" \t\r\n:", pos + key.size() + 2);
  if (pos == wstring::npos || text[pos] != '"')
    return {};
  wstring out;
  for (++pos; pos < text.size(); ++pos) {
    if (text[pos] == '"') {
      if (cursor)
        *cursor = pos + 1;
      return out;
    }
    if (text[pos] == '\\' && pos + 1 < text.size() &&
        (text[pos + 1] == '\\' || text[pos + 1] == '/' || text[pos + 1] == '"'))
      ++pos;
    out += text[pos];
  }
  return {};
}
bool validId(const wstring &id, bool steam) {
  if (id.empty() || id.size() > 96)
    return false;
  for (auto c : id)
    if (!(c >= '0' && c <= '9') &&
        (steam || !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' || c == '_')))
      return false;
  return true;
}
wstring token(wstring url) {
  url = lower(url);
  wstring id;
  bool steam = false;
  for (wstring prefix : {L"steam://rungameid/", L"steam://run/", L"steam://launch/",
                         L"com.epicgames.launcher://apps/"}) {
    if (!url.starts_with(prefix))
      continue;
    steam = prefix.starts_with(L"steam:");
    id = url.substr(prefix.size());
    id = id.substr(0, id.find_first_of(L"/?# \t\r\n\""));
    if (!steam) {
      size_t sep;
      while ((sep = id.find(L"%3a")) != wstring::npos)
        id.replace(sep, 3, L":");
      id = id.substr(id.find_last_of(L':') + 1);
    }
    break;
  }
  return validId(id, steam) ? (steam ? L"steam:" : L"epic:") + id : L"";
}
wstring steamFolder(const wstring &root, const wstring &id) {
  auto base = norm(root) + L"\\steamapps\\";
  auto text = readText(base + L"appmanifest_" + id + L".acf");
  auto name = field(text, L"installdir");
  if (field(text, L"appid") != id || name.empty() || name.find_first_of(L"\\/:") != wstring::npos)
    return {};
  return base + L"common\\" + name;
}
wstring epicFolder(const wstring &text, const wstring &id) {
  size_t pos = 0;
  while ((pos = text.find(L"\"AppName\"", pos)) != wstring::npos) {
    auto a = text.rfind(L'{', pos), b = text.find(L'}', pos);
    pos += 9;
    if (a == wstring::npos || b == wstring::npos)
      continue;
    auto entry = text.substr(a, b - a);
    if (lower(field(entry, L"AppName")) == id)
      return norm(field(entry, L"InstallLocation"));
  }
  return {};
}
wstring findFolder(const wstring &key) {
  bool steam = key.starts_with(L"steam:");
  if (!steam && !key.starts_with(L"epic:"))
    return {};
  auto id = key.substr(steam ? 6 : 5);
  if (!validId(id, steam))
    return {};
  wchar_t buf[1024]{};
  if (steam) {
    DWORD bytes = sizeof(buf);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ,
                     nullptr, buf, &bytes) != ERROR_SUCCESS) {
      bytes = sizeof(buf);
      if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath",
                       RRF_RT_REG_SZ, nullptr, buf, &bytes) != ERROR_SUCCESS)
        return {};
    }
    auto root = norm(buf), result = steamFolder(root, id);
    if (!result.empty())
      return result;
    auto libraries = readText(root + L"\\steamapps\\libraryfolders.vdf");
    size_t pos = 0;
    for (int i = 0; i < 128; i++) {
      auto dir = field(libraries, L"path", &pos);
      if (dir.empty())
        break;
      result = steamFolder(dir, id);
      if (!result.empty())
        return result;
    }
    return {};
  }
  if (FAILED(SHGetFolderPathW(nullptr, CSIDL_COMMON_APPDATA, nullptr, 0, buf)))
    return {};
  wstring base = wstring(buf) + L"\\Epic\\";
  auto result = epicFolder(readText(base + L"UnrealEngineLauncher\\LauncherInstalled.dat"), id);
  if (!result.empty())
    return result;
  base += L"EpicGamesLauncher\\Data\\Manifests\\";
  WIN32_FIND_DATAW data{};
  auto h = FindFirstFileW((base + L"*.item").c_str(), &data);
  if (h != INVALID_HANDLE_VALUE) {
    do {
      auto text = readText(base + data.cFileName);
      if (lower(field(text, L"AppName")) == id) {
        result = norm(field(text, L"InstallLocation"));
        break;
      }
    } while (FindNextFileW(h, &data));
    FindClose(h);
  }
  return result;
}
wstring ruleKey(wstring rule) {
  auto p = rule.rfind(L" [");
  if (p == wstring::npos || !rule.ends_with(L"]"))
    return {};
  auto key = lower(rule.substr(p + 2, rule.size() - p - 3));
  if (key.starts_with(L"steam:") && validId(key.substr(6), true))
    return key;
  if (key.starts_with(L"epic:") && validId(key.substr(5), false))
    return key;
  return {};
}
wstring makeRule(wstring title, wstring key) {
  auto root = findFolder(key);
  if (!local(root))
    return {};
  for (auto &c : title)
    if (wcschr(L"[],;\r\n", c))
      c = ' ';
  key[0] = key[0] == L's' ? L'S' : L'E';
  return title.substr(0, 70) + L" [" + key + L"]";
}
bool helper(const wstring &name) {
  if (!name.ends_with(L".exe") || name == L"steam.exe" || name == L"update.exe" ||
      name == L"start_protected_game.exe")
    return true;
  for (auto word :
       {L"launcher",     L"anticheat",     L"crash",         L"helper",         L"updater",
        L"unins",        L"setup",         L"installer",     L"redist",         L"reporter",
        L"bootstrapper", L"server.exe",    L"overlay",       L"webview",        L"maintenance",
        L"uninstall",    L"prereq",        L"supporttool",   L"config.exe",     L"patcher",
        L"monitor.exe",  L"editor.exe",    L"cefsubprocess", L"diagnostics",    L"bssndrpt",
        L"bugsplat",     L"shadercompile", L"createdump",    L"unreallightmass"})
    if (name.find(word) != wstring::npos)
      return true;
  return false;
}
bool inside(const wstring &path, const wstring &root) {
  return !root.empty() && path.size() > root.size() + 1 && path[root.size()] == '\\' &&
         CompareStringOrdinal(path.data(), int(root.size()), root.data(), int(root.size()), TRUE) ==
             CSTR_EQUAL;
}
bool matchesGame(const wstring &path, const wchar_t *rules) {
  if (path.empty() || !wcschr(rules, L'['))
    return false;
  const auto name = lower(path.substr(path.find_last_of(L'\\') + 1));
  if (helper(name) || !allowedApp(name, name.c_str()))
    return false;
  static wstring saved;
  static vector<wstring> roots;
  static unsigned version = 0;
  if (saved != rules || version != generation.load()) {
    saved = rules;
    version = generation.load();
    roots.clear();
    size_t p = 0;
    while (p < saved.size()) {
      auto end = saved.find_first_of(L"\r\n", p);
      auto key = ruleKey(saved.substr(p, end - p));
      if (!key.empty()) {
        auto root = findFolder(key);
        if (local(root))
          roots.push_back(root);
      }
      if (end == wstring::npos)
        break;
      p = end + 1;
    }
  }
  for (auto &root : roots)
    if (inside(path, root))
      return true;
  return false;
}
} // namespace stores
