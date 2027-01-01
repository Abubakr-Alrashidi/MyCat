// SPDX-License-Identifier: MIT
// One snapshot per edit or drag. Session controls are deliberately separate
// so undo cannot accidentally turn on automatic application closing.
struct Snapshot {
  Settings settings;
  Extras more;
  bool pass, hidden, brush;
  U color;
  int width;
  bool lang;
  int minutes, rest, rounds;
  wstring background;
  // Library operations carry their own payload. Undo never blindly deletes
  // an entry if an external edit has replaced it.
  int library = 0;
  Look outfit{};
};
vector<Snapshot> undoStack;
Snapshot capture() {
  return {s,      extra,   paused,         excludeCapture,     painting,      brushColor,
          radius, english, study::minutes, study::restMinutes, study::rounds, gif.path};
}
void record(const Snapshot &before) {
  if (!memcmp(&before.settings, &s, sizeof s) && !memcmp(&before.more, &extra, sizeof extra) &&
      before.pass == paused && before.hidden == excludeCapture && before.brush == painting &&
      before.color == brushColor && before.width == radius && before.lang == english &&
      before.rest == study::restMinutes && before.rounds == study::rounds &&
      before.background == gif.path && before.minutes == study::minutes && !before.library)
    return;
  if (undoStack.size() == 80)
    undoStack.erase(undoStack.begin());
  undoStack.push_back(before);
}
Snapshot gesture;
void revert() {
  if (undoStack.empty())
    return;
  auto previous = undoStack.back();
  if (previous.library) {
    gallery::reload();
    if (previous.library < 0) {
      if (!gallery::append(previous.outfit))
        return;
    } else {
      auto entry = find(gallery::ids.begin(), gallery::ids.end(), previous.library);
      if (entry == gallery::ids.end())
        return;
      int pos = entry - gallery::ids.begin();
      gallery::show(pos);
      gallery::selected = pos - gallery::first;
      if (!gallery::picked() ||
          memcmp(&previous.outfit, &gallery::tiles[gallery::selected].look, sizeof(Look)) ||
          !gallery::removeSelected())
        return;
    }
    undoStack.pop_back();
    refreshPanel();
    return;
  }
  undoStack.pop_back();
  if (english != previous.lang) {
    english = previous.lang;
    WritePrivateProfileString(L"MYCAT", L"English", english ? L"1" : L"0", file);
    if (panel)
      SetWindowText(panel, tr(L"MyCat   •   إعدادات الرفيق", L"MyCat   •   Pet settings"));
    wcscpy(tray.szTip, tr(L"MyCat • قطتي", L"MyCat • Desktop pet"));
    if (tray.hWnd)
      Shell_NotifyIcon(NIM_MODIFY, &tray);
  }
  if (!studying) {
    study::minutes = previous.minutes;
    study::rounds = previous.rounds;
    study::restMinutes = previous.rest;
  }
  if (studying &&
      (extra.autoClose != previous.more.autoClose || wcscmp(extra.sites, previous.more.sites) ||
       wcscmp(extra.games, previous.more.games))) {
    studying = false;
    studyEnd = 0;
    studyPaused = false;
    if (win)
      KillTimer(win, 3);
  }
  study::generation++;
  s = previous.settings;
  extra = previous.more;
  if (previous.background != gif.path && !gif.open(previous.background.c_str()) &&
      extra.backdrop == 6)
    extra.backdrop = 0;
  green = extra.backdrop == 1;
  paused = previous.pass;
  painting = previous.brush;
  brushColor = previous.color;
  radius = previous.width;
  if (previous.hidden != excludeCapture &&
      SetWindowDisplayAffinity(win, previous.hidden ? 0x11 : 0))
    excludeCapture = previous.hidden;
  lockMode();
  save();
  render(true);
  refreshPanel();
}
#include "shortcuts.hpp"
INT_PTR CALLBACK editProc(HWND h, UINT msg, WPARAM w, LPARAM a) {
  int id = int(GetWindowLongPtr(h, GWLP_USERDATA));
  if (msg == WM_INITDIALOG) {
    id = a == 831 ? 802 : int(a);
    if (id == 801)
      ShowWindow(GetDlgItem(h, 1003), SW_HIDE);
    if (id == 802)
      SetDlgItemText(h, 1003, tr(L"+ برنامج أو اختصار", L"+ App or shortcut"));
    if (a == 831)
      PostMessage(h, WM_COMMAND, 1003, 0);
    SetWindowLongPtr(h, GWLP_USERDATA, id);
    SetWindowText(h, id == 800   ? tr(L"اسم الرفيق", L"Pet name")
                     : id == 801 ? tr(L"مواقع المذاكرة المحظورة", L"Blocked domains")
                                 : tr(L"البرامج المشتتة", L"Distracting apps"));
    SetDlgItemText(h, IDOK, tr(L"حفظ", L"Save"));
    SetDlgItemText(h, IDCANCEL, tr(L"إلغاء", L"Cancel"));
    if (id != 800)
      SetDlgItemText(
          h, 1002,
          id == 801
              ? tr(L"نطاق واحد في كل سطر، مثل instagram.com. يشمل النطاقات الفرعية.",
                   L"One domain per line, e.g. instagram.com. Includes subdomains.")
              : tr(L"اختر اختصار اللعبة من سطح المكتب. اترك معرّف Steam أو Epic بجانب اسم اللعبة.",
                   L"Pick a desktop shortcut. Keep the Steam or Epic ID next to the game name."));
    SendDlgItemMessage(h, 1001, EM_SETLIMITTEXT,
                       id == 800   ? 20
                       : id == 801 ? 1023
                                   : appListCapacity - 1,
                       0);
    SetDlgItemText(h, 1001, id == 800 ? extra.name : id == 801 ? extra.sites : extra.games);
    RECT r, d;
    GetWindowRect(panel, &r);
    GetWindowRect(h, &d);
    SetWindowPos(h, HWND_TOPMOST, (r.left + r.right - d.right + d.left) / 2,
                 (r.bottom + r.top - d.bottom + d.top) / 2, 0, 0, SWP_NOSIZE);
    return TRUE;
  }
  if (msg == WM_COMMAND && LOWORD(w) == 1003 && id == 802) {
    chooseApplication(h);
    return TRUE;
  }
  if (msg == WM_COMMAND && (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL)) {
    if (LOWORD(w) == IDOK) {
      wchar_t buf[appListCapacity] = {};
      GetDlgItemText(h, 1001, buf, appListCapacity);
      if (id == 800)
        lstrcpyn(extra.name, buf, 21);
      if (id == 801)
        lstrcpyn(extra.sites, buf, 1024);
      if (id == 802)
        lstrcpyn(extra.games, buf, appListCapacity);
      study::generation++;
    }
    EndDialog(h, LOWORD(w));
    return TRUE;
  }
  return FALSE;
}
INT_PTR CALLBACK planProc(HWND h, UINT msg, WPARAM w, LPARAM) {
  if (msg == WM_INITDIALOG) {
    SetWindowText(h, tr(L"خطة المذاكرة", L"Pomodoro"));
    SetDlgItemText(h, 1101, tr(L"دقائق المذاكرة (1–240)", L"Focus minutes (1–240)"));
    SetDlgItemText(h, 1102, tr(L"دقائق الاستراحة (1–120)", L"Break minutes (1–120)"));
    SetDlgItemText(h, 1103, tr(L"عدد الجلسات (1–30)", L"Sessions (1–30)"));
    SetDlgItemText(h, IDOK, tr(L"حفظ", L"Save"));
    SetDlgItemText(h, IDCANCEL, tr(L"إلغاء", L"Cancel"));
    SetDlgItemInt(h, 1104, study::minutes ? study::minutes : 25, FALSE);
    SetDlgItemInt(h, 1105, study::restMinutes, FALSE);
    SetDlgItemInt(h, 1106, study::rounds, FALSE);
    return TRUE;
  }
  if (msg == WM_COMMAND && (LOWORD(w) == IDCANCEL || LOWORD(w) == IDOK)) {
    if (LOWORD(w) == IDOK) {
      UINT a = GetDlgItemInt(h, 1104, nullptr, FALSE), b = GetDlgItemInt(h, 1105, nullptr, FALSE),
           c = GetDlgItemInt(h, 1106, nullptr, FALSE);
      if (!a || a > 240 || !b || b > 120 || !c || c > 30) {
        MessageBox(h,
                   tr(L"اكتب أرقامًا ضمن الحدود الموضحة.", L"Enter values within the ranges shown."),
                   L"MyCat", MB_OK);
        return TRUE;
      }
      study::minutes = a;
      study::restMinutes = b;
      study::rounds = c;
    }
    EndDialog(h, LOWORD(w));
    return TRUE;
  }
  return FALSE;
}
void changeOption(int id) {
  if (id == 829 && !studying)
    DialogBoxParam(GetModuleHandle(nullptr), MAKEINTRESOURCE(103), panel, planProc, 0);
  if (id == 830)
    chooseGif();
  if (id >= 840 && id < 848)
    resizePart(s.l, (id - 840) / 2, id % 2 ? 1 : -1);
  if (id == 848)
    s.l.padding[0] = s.l.padding[1] = 0;
  if ((id >= 800 && id <= 802) || id == 831)
    DialogBoxParam(GetModuleHandle(nullptr), MAKEINTRESOURCE(id == 800 ? 101 : 102), panel,
                   editProc, id);
  if (id >= 810 && id <= 815) {
    gif.clear();
    extra.backdrop = id - 810;
    green = extra.backdrop == 1;
  }
  if (id == 816)
    extra.hideSleeping = !extra.hideSleeping;
  if (id == 817)
    extra.glasses = !extra.glasses;
  if (id == 818) {
    if (studying && !extra.autoClose &&
        MessageBox(panel,
                   tr(L"تفعيل الإغلاق التلقائي لهذه الجلسة؟",
                      L"Turn on automatic closing for this session?"),
                   L"MyCat", MB_YESNO | MB_DEFBUTTON2) != IDYES)
      return;
    extra.autoClose = !extra.autoClose;
    study::generation++;
  }
  if (id == 819) {
    if (!studying && extra.autoClose &&
        MessageBox(
            panel,
            tr(L"سيطلب الرفيق إغلاق التبويبات والألعاب المطابقة للقوائم. احفظ تقدمك أولًا. بدء "
               L"المذاكرة؟",
               L"Matching tabs and game windows will be asked to close. Save your progress "
               L"first. Start studying?"),
            L"MyCat",
            MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2 | (english ? 0 : MB_RTLREADING)) != IDYES)
      return;
    studying = !studying;
    study::roundIndex = 1;
    study::resting = false;
    study::noticeUntil = 0;
    studyPaused = false;
    studyStart = clockMs();
    study::generation++;
    studyEnd = studying && study::minutes ? clockMs() + study::minutes * 60000ull : 0;
    if (studying)
      SetTimer(win, 3, 1000, nullptr);
    else
      KillTimer(win, 3);
  }
  if (id >= 820 && id <= 823 && !studying) {
    int m[] = {15, 25, 50, 0};
    study::minutes = m[id - 820];
  }
  if (id == 828) {
    study::generation++;
    toggleBreak(clockMs());
  }
  if (id == 824) {
    angry = true;
    reach::preview();
    lockMode();
    petEnd = 0;
  }
  if (id == 825) {
    if (win)
      SetTimer(win, 4, 1500, nullptr);
    angry = false;
    petEnd = clockMs() + 1450;
    lockMode();
  }
  if (id == 826) {
    species(s.l.animal);
    s.l.suit = 0;
    s.l.theme = 0;
    painting = false;
  }
  save();
  render(true);
  refreshPanel();
}
