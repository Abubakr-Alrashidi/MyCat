// SPDX-License-Identifier: MIT
// Inspect local shortcuts without launching the target or its arguments.
wstring executableName(const wstring &input, wstring *problem = nullptr) {
  using namespace study;
  auto fail = [&](const wchar_t *ar, const wchar_t *en) -> wstring {
    if (problem)
      *problem = tr(ar, en);
    return {};
  };
  wstring title = input.substr(input.find_last_of(L"\\/") + 1);
  title = title.substr(0, title.find_last_of(L'.'));
  wstring path = input, uri;
  for (int depth = 0; depth < 5 && lower(path).ends_with(L".lnk"); ++depth) {
    if (path.starts_with(L"\\\\"))
      return {};
    Ref<IShellLinkW> link;
    Ref<IPersistFile> file;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW,
                                (void **)&link.p)) ||
        FAILED(link->QueryInterface(IID_IPersistFile, (void **)&file.p)) ||
        FAILED(file->Load(path.c_str(), STGM_READ)))
      return {};
    wchar_t target[32768]{}, args[4096]{};
    link->GetArguments(args, 4096);
    link->GetPath(target, 32768, nullptr, 0);
    path = target;
    wstring arg = lower(args), base = lower(path.substr(path.find_last_of(L"\\/") + 1));
    if (base == L"steam.exe" || base == L"epicgameslauncher.exe" || base == L"explorer.exe") {
      for (auto prefix : {L"steam://", L"com.epicgames.launcher://", L"-applaunch "}) {
        auto pos = arg.find(prefix);
        if (pos != wstring::npos) {
          uri = arg.substr(pos);
          if (uri.starts_with(L"-applaunch "))
            uri = L"steam://run/" + uri.substr(11);
          break;
        }
      }
      if (!uri.empty())
        break;
    }
    if (base == L"update.exe" && arg.starts_with(L"--processstart ")) {
      auto name = wstring(args + 15);
      if (name.starts_with(L"\""))
        name = name.substr(1, name.find(L'"', 1) - 1);
      else
        name = name.substr(0, name.find(L' '));
      if (name.find_first_of(L"/\\:;,\r\n") == wstring::npos && lower(name).ends_with(L".exe") &&
          allowedApp(lower(name), name.c_str()))
        return name;
    }
  }
  if (lower(path).ends_with(L".url")) {
    auto text = stores::readText(path);
    auto pos = lower(L"\n" + text).find(L"\nurl=");
    if (pos != wstring::npos) {
      uri = text.substr(pos + 4);
      uri = uri.substr(0, uri.find_first_of(L"\r\n"));
    }
    if (uri.empty())
      return {};
  }
  if (!uri.empty()) {
    auto id = stores::token(uri);
    if (id.empty())
      return fail(
          L"هذا رابط غير مدعوم. أضف مواقع الويب إلى قائمة المواقع، أو اختر ملف اللعبة.",
          L"Unsupported link. Add websites to the site list, or choose the game's executable.");
    auto rule = stores::makeRule(title, id);
    if (rule.empty())
      return fail(L"لم أجد تثبيت اللعبة في مكتبة المتجر. تأكد من تثبيتها أو اختر ملف اللعبة.",
                  L"Game not found in the local library. Check the installation or pick the game "
                  L"executable.");
    return rule;
  }
  if (path.empty() || path.starts_with(L"\\\\"))
    return {};
  DWORD attrs = GetFileAttributesW(path.c_str());
  if (attrs == INVALID_FILE_ATTRIBUTES)
    return fail(L"الاختصار يشير لملف غير موجود. اختر اختصارًا أحدث.",
                L"Shortcut target missing. Choose a current shortcut.");
  if (!lower(path).ends_with(L".exe") || (attrs & FILE_ATTRIBUTE_DIRECTORY))
    return {};
  auto name = path.substr(path.find_last_of(L"\\/") + 1);
  if (name.find_first_of(L";,\r\n") != wstring::npos)
    return {};
  if (!allowedApp(lower(name), name.c_str()) || lower(name) == L"update.exe")
    return fail(L"هذا متصفح أو مشغّل أو تطبيق محمي. اختر اختصار اللعبة نفسها.",
                L"This is a browser, launcher or protected app. Pick the game's own shortcut.");
  return name;
}
void chooseApplication(HWND h) {
  wchar_t folder[MAX_PATH]{}, path[32768]{};
  SHGetFolderPath(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, SHGFP_TYPE_CURRENT, folder);
  OPENFILENAME of = {sizeof(of)};
  of.hwndOwner = h;
  of.lpstrInitialDir = folder;
  of.lpstrFile = path;
  of.nMaxFile = 32768;
  of.lpstrTitle =
      tr(L"اختر برنامجًا أو اختصارًا من سطح المكتب", L"Choose an application or desktop shortcut");
  of.lpstrFilter = tr(L"برامج واختصارات (*.exe, *.lnk, *.url)\0*.exe;*.lnk;*.url\0",
                      L"Applications and shortcuts (*.exe, *.lnk, *.url)\0*.exe;*.lnk;*.url\0");
  of.Flags = OFN_NOCHANGEDIR | OFN_NODEREFERENCELINKS | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST |
             OFN_DONTADDTORECENT;
  if (!GetOpenFileName(&of))
    return;
  wstring problem;
  auto name = executableName(path, &problem);
  if (name.empty()) {
    MessageBox(h,
               problem.empty()
                   ? tr(L"اختر اختصار Steam أو Epic أو برنامجًا أو اختصارًا مباشرًا له.",
                        L"Choose a Steam or Epic game shortcut, an app or its direct shortcut.")
                   : problem.c_str(),
               L"MyCat", MB_OK | MB_ICONINFORMATION);
    return;
  }
  wchar_t current[appListCapacity]{};
  GetDlgItemText(h, 1001, current, appListCapacity);
  auto id = study::stores::ruleKey(name);
  if (study::matches(study::lower(name), current, false) ||
      (!id.empty() && study::lower(current).find(L"[" + id + L"]") != wstring::npos)) {
    MessageBox(h, tr(L"هذا البرنامج موجود في القائمة.", L"This app is already listed."), L"MyCat",
               MB_OK);
    return;
  }
  wstring list = current;
  if (!list.empty() && list.back() != L'\n')
    list += L"\r\n";
  if (list.size() + name.size() >= appListCapacity) {
    MessageBox(h, tr(L"القائمة ممتلئة.", L"The app list is full."), L"MyCat", MB_OK);
    return;
  }
  auto start = list.size();
  list += name;
  SetDlgItemText(h, 1001, list.c_str());
  SetFocus(GetDlgItem(h, 1001));
  SendDlgItemMessage(h, 1001, EM_SETSEL, start, list.size());
  SendDlgItemMessage(h, 1001, EM_SCROLLCARET, 0, 0);
}
