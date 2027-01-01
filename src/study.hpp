// SPDX-License-Identifier: MIT
// The study session is opt-in and never restarts itself after process exit.
// Only examine the foreground window. Never fall back to title substring
// matching, simulated keystrokes, process termination or closing a browser.
#include <atomic>
#include <uiautomationclient.h>
// SPDX-License-Identifier: MIT
// This overlay is purely visual. No cursor movement or synthetic clicks.
// Release the temporary surface at the end of each reach.
namespace reach {
constexpr UINT request = WM_APP + 31;
struct Target {
  HWND window;
  RECT rect;
  unsigned version;
  unsigned sequence;
};
atomic<unsigned> issued{0}, touched{0};

// Post only a ticket through the window queue. Message data never contains a pointer.
SRWLOCK guard = SRWLOCK_INIT;
Target waiting{};
wstring expected;
unsigned ticket = 0;
bool enqueue(Target target, wstring name = {}) {
  AcquireSRWLockExclusive(&guard);
  waiting = target;
  expected = name;
  auto id = ++ticket;
  ReleaseSRWLockExclusive(&guard);
  return PostMessage(win, request, id, 0) != 0;
}
bool take(unsigned id, Target &out, wstring &name) {
  AcquireSRWLockExclusive(&guard);
  bool ok = ticket == id && waiting.window;
  if (ok) {
    out = waiting;
    name = expected;
    waiting = {};
  }
  ReleaseSRWLockExclusive(&guard);
  return ok;
}
void begin(Target, wstring app = {});
bool caption(HWND window, RECT &r);
bool gameTarget(HWND window, RECT &r);
} // namespace reach
namespace study {
int minutes = 25;
atomic<unsigned> generation{0};
int restMinutes = 5, rounds = 1, roundIndex = 1;
bool resting = false;
T noticeUntil = 0;
const wchar_t *notice = nullptr;
void advance(T now) {
  generation++;
  if (resting) {
    resting = false;
    roundIndex++;
    studyEnd = now + minutes * 60000ull;
    notice = tr(L"انتهت الاستراحة، نبدأ!", L"Break over. Let's focus!");
  } else if (roundIndex < rounds) {
    resting = true;
    studyEnd = now + restMinutes * 60000ull;
    notice = tr(L"أحسنت! حان وقت الاستراحة", L"Well done! Take a break");
  } else {
    studying = false;
    studyEnd = 0;
    notice = tr(L"أحسنت! اكتملت المذاكرة", L"All done! Great work");
  }
  studyStart = now;
  petEnd = now + 3500;
  noticeUntil = now + 6500;
  if (win) {
    MessageBeep(MB_ICONASTERISK);
    auto toast = tray;
    toast.uFlags = NIF_INFO;
    toast.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
    wcscpy(toast.szInfoTitle, L"MyCat");
    wcscpy(toast.szInfo, notice);
    Shell_NotifyIcon(NIM_MODIFY, &toast);
  }
  refreshPanel();
}
atomic<bool> pending{false};
constexpr UINT alertMessage = WM_APP + 22;
wstring lower(wstring v) {
  for (auto &c : v)
    if (c >= L'A' && c <= L'Z')
      c += 32;
  return v;
}
wstring host(wstring url) {
  url = lower(url);
  if (url.starts_with(L"https://"))
    url.erase(0, 8);
  else if (url.starts_with(L"http://"))
    url.erase(0, 7);
  auto cut = url.find_first_of(L"/?#");
  if (cut != wstring::npos)
    url.resize(cut);
  auto port = url.find(L':');
  if (port != wstring::npos) {
    if (port + 1 == url.size() || url.find_first_not_of(L"0123456789", port + 1) != wstring::npos)
      return {};
    url.resize(port);
  }
  if (!url.empty() && url.back() == L'.')
    url.pop_back();
  if (url.empty() || url.front() == L'.' || url.find(L"..") != wstring::npos ||
      url.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz0123456789.-") != wstring::npos)
    return {};
  return url;
}
bool matches(const wstring &value, const wchar_t *list, bool web) {
  if (value.empty())
    return false;
  wstring input = lower(list);
  size_t i = 0;
  while (i < input.size()) {
    auto end = input.find_first_of(web ? L"\r\n,; " : L"\r\n,;", i);
    wstring rule = input.substr(i, end - i);
    if (!web) {
      auto a = rule.find_first_not_of(L" \t");
      if (a != wstring::npos)
        rule = rule.substr(a, rule.find_last_not_of(L" \t") - a + 1);
    }
    if (web) {
      rule = host(rule);
      if (rule.find(L'.') != wstring::npos && (value == rule || value.ends_with(L"." + rule)))
        return true;
    } else if (rule.ends_with(L".exe") && rule == value)
      return true;
    if (end == wstring::npos)
      break;
    i = end + 1;
  }
  return false;
}
wstring appPath(HWND h) {
  DWORD pid = 0;
  GetWindowThreadProcessId(h, &pid);
  if (!pid || pid == GetCurrentProcessId())
    return {};
  HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
  if (!p)
    return {};
  wchar_t path[MAX_PATH];
  DWORD n = MAX_PATH;
  bool ok = QueryFullProcessImageName(p, 0, path, &n);
  CloseHandle(p);
  if (!ok)
    return {};
  return path;
}
wstring appName(HWND h) {
  auto path = appPath(h);
  return lower(path.substr(path.find_last_of(L'\\') + 1));
}
bool browser(const wstring &v) {
  for (auto name :
       {L"chrome.exe", L"msedge.exe", L"brave.exe", L"opera.exe", L"vivaldi.exe", L"firefox.exe"})
    if (v == name)
      return true;
  return false;
}
bool allowedApp(const wstring &app, const wchar_t *rules) {
  if (browser(app) || app == L"steam.exe" || app == L"epicgameslauncher.exe" ||
      app == L"steamwebhelper.exe" || app == L"epicwebhelper.exe" || app == L"launcher.exe")
    return false;
  for (auto reserved : {L"explorer.exe", L"mycat.exe", L"systemsettings.exe", L"taskmgr.exe",
                        L"applicationframehost.exe", L"cmd.exe", L"powershell.exe", L"pwsh.exe",
                        L"windowsterminal.exe"})
    if (app == reserved)
      return false;
  return matches(app, rules, false);
}
#include "stores.hpp"
// UI Automation runs on an MTA worker so a slow browser cannot stall motion.
template <typename I> struct Ref {
  I *p = nullptr;
  Ref() = default;
  Ref(const Ref &) = delete;
  ~Ref() {
    if (p)
      p->Release();
  }
  I *operator->() const { return p; }
  void keep(I *v) {
    if (v)
      v->AddRef();
    if (p)
      p->Release();
    p = v;
  }
};
using Element = IUIAutomationElement;
wstring property(Element *el, PROPERTYID id) {
  VARIANT v;
  VariantInit(&v);
  wstring value;
  if (SUCCEEDED(el->GetCurrentPropertyValue(id, &v)) && v.vt == VT_BSTR && v.bstrVal)
    value = v.bstrVal;
  VariantClear(&v);
  return value;
}
bool selected(Element *el) {
  VARIANT v;
  VariantInit(&v);
  bool yes = SUCCEEDED(el->GetCurrentPropertyValue(UIA_SelectionItemIsSelectedPropertyId, &v)) &&
             v.vt == VT_BOOL && v.boolVal;
  VariantClear(&v);
  return yes;
}
struct Controls {
  Ref<IUIAutomationTreeWalker> walker;
  Ref<Element> address, tab, close;
  int budget = 380;
  // Never descend into a document, form, list or page accessibility tree.
  void scan(Element *el, int depth, bool toolbar = false, bool inTab = false) {
    if (!el || depth > 18 || --budget < 0 || (address.p && close.p))
      return;
    CONTROLTYPEID type = 0;
    if (FAILED(el->get_CurrentControlType(&type)) || type == UIA_DocumentControlTypeId ||
        type == UIA_ListControlTypeId || type == UIA_MenuControlTypeId)
      return;
    if (type == UIA_ToolBarControlTypeId)
      toolbar = true;
    if (type == UIA_TabItemControlTypeId) {
      if (!selected(el))
        return;
      tab.keep(el);
      inTab = true;
    }
    if (type == UIA_EditControlTypeId || type == UIA_ComboBoxControlTypeId) {
      auto id = lower(property(el, UIA_AutomationIdPropertyId));
      auto name = lower(property(el, UIA_NamePropertyId));
      if (id == L"urlbar-input" || id == L"addresseditbox" || id == L"address and search bar" ||
          (toolbar &&
           (name == L"address and search bar" || name == L"address bar" ||
            name == L"address field" || name == L"search or enter web address" ||
            name == L"شريط العناوين والبحث" || name == L"شريط العناوين" ||
            name == L"شريط العنوان والبحث" || name == L"search with google or enter address"))) {
        address.keep(el);
        if (type == UIA_EditControlTypeId)
          return;
      }
    }
    if (type == UIA_ButtonControlTypeId) {
      if (inTab) {
        auto name = lower(property(el, UIA_NamePropertyId)),
             id = lower(property(el, UIA_AutomationIdPropertyId));
        if (name == L"close tab" || name == L"close" || name == L"إغلاق علامة التبويب" ||
            name == L"إغلاق" || id == L"tab-close-button")
          close.keep(el);
      }
      return;
    }
    Ref<Element> child;
    walker->GetFirstChildElement(el, &child.p);
    while (child.p && budget > 0 && !(address.p && close.p)) {
      scan(child.p, depth + 1, toolbar, inTab);
      Ref<Element> next;
      walker->GetNextSiblingElement(child.p, &next.p);
      child.keep(next.p);
    }
  }
  wstring current() {
    BOOL editing = TRUE, hidden = TRUE;
    if (!address.p || FAILED(address->get_CurrentHasKeyboardFocus(&editing)) || editing ||
        FAILED(address->get_CurrentIsOffscreen(&hidden)) || hidden)
      return {};
    return host(property(address.p, UIA_ValueValuePropertyId));
  }
};
struct Probe {
  HWND window;
  unsigned token;
  Extras options;
};
void inspect(const Probe &job) {
  const GUID cls = {0xff48dba4, 0x60ef, 0x4201, {0xaa, 0x87, 0x54, 0x10, 0x3e, 0xef, 0x59, 0x4e}};
  const GUID iid = {0x30cbe57d, 0xd9d0, 0x452a, {0xab, 0x13, 0x7a, 0xc5, 0xac, 0x48, 0x25, 0xee}};
  const GUID invokeId = {
      0xfb377fbe, 0x8ea6, 0x46d5, {0x9c, 0x73, 0x64, 0x99, 0x64, 0x2d, 0x30, 0x59}};
  Ref<IUIAutomation> automation;
  Ref<Element> root;
  Controls c;
  if (FAILED(CoCreateInstance(cls, nullptr, CLSCTX_INPROC_SERVER, iid, (void **)&automation.p)) ||
      FAILED(automation->ElementFromHandle(job.window, &root.p)) || !root.p ||
      FAILED(automation->get_ControlViewWalker(&c.walker.p)) || !c.walker.p)
    return;
  c.scan(root.p, 0);
  auto domain = c.current();
  // Suppress repeat warnings for a page that remains active in alert-only mode.
  static HWND lastWindow = nullptr;
  static unsigned lastVersion = 0;
  static wstring lastMatch;
  if (domain.empty())
    return;
  if (lastWindow == job.window && lastVersion == job.token && domain == lastMatch)
    return;
  lastWindow = job.window;
  lastVersion = job.token;
  lastMatch.clear();
  if (!matches(domain, job.options.sites, true) || generation != job.token ||
      GetForegroundWindow() != job.window)
    return;
  lastMatch = domain;
  PostMessage(win, alertMessage, job.token, 0);
  if (!job.options.autoClose || !c.tab.p || !c.close.p)
    return;
  Ref<IUIAutomationInvokePattern> button;
  if (FAILED(c.close->GetCurrentPatternAs(UIA_InvokePatternId, invokeId, (void **)&button.p)) ||
      !button.p)
    return;
  RECT box{};
  if (FAILED(c.close->get_CurrentBoundingRectangle(&box)) || box.right <= box.left ||
      box.bottom <= box.top)
    return;
  unsigned serial = ++reach::issued;
  if (!reach::enqueue({job.window, box, job.token, serial}))
    return;
  T limit = clockMs() + 1550;
  while (clockMs() < limit && generation == job.token && GetForegroundWindow() == job.window) {
    if (reach::touched == serial) {
      RECT check{};
      if (SUCCEEDED(c.close->get_CurrentBoundingRectangle(&check)) && EqualRect(&box, &check) &&
          c.current() == domain && selected(c.tab.p) && GetForegroundWindow() == job.window &&
          generation == job.token && clockMs() < limit) {
        button->Invoke();
        lastMatch.clear();
      }
      break;
    }
    Sleep(12);
  }
}
DWORD WINAPI worker(void *arg) {
  auto job = static_cast<Probe *>(arg);
  if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {
    inspect(*job);
    CoUninitialize();
  }
  delete job;
  pending = false;
  return 0;
}
void poll() {
  if (!studying || studyPaused)
    return;
  if (studyEnd && clockMs() >= studyEnd) {
    advance(clockMs());
    return;
  }
  if (resting)
    return;
  HWND h = GetForegroundWindow();
  if (!h || h == win || h == panel)
    return;
  auto app = appName(h);
  if (browser(app)) {
    if (!extra.sites[0] || pending.exchange(true))
      return;
    auto job = new Probe{h, generation.load(), extra};
    HANDLE t = CreateThread(nullptr, 0, worker, job, 0, nullptr);
    if (t)
      CloseHandle(t);
    else {
      delete job;
      pending = false;
    }
  } else if (allowedApp(app, extra.games) ||
             (wcschr(extra.games, L'[') && stores::matchesGame(appPath(h), extra.games))) {
    static HWND prior;
    static T next;
    if (h == prior && clockMs() < next)
      return;
    prior = h;
    next = clockMs() + 30000;
    PostMessage(win, alertMessage, generation, 0);
    if (extra.autoClose && h == GetForegroundWindow() && appName(h) == app) {
      RECT box{};
      if (reach::gameTarget(h, box)) {
        reach::enqueue({h, box, generation.load(), 0}, app);
      }
    }
  }
}
bool test() {
  return matches(host(L"https://m.instagram.com/reel"), extra.sites, true) &&
         !matches(host(L"https://instagram.com.invalid/"), extra.sites, true) &&
         !matches(host(L"https://notinstagram.com"), extra.sites, true) &&
         !matches(host(L"https://instagram.com@safe.org"), extra.sites, true) &&
         !matches(host(L"https://example.org/?instagram.com"), extra.sites, true) &&
         allowedApp(L"cs2.exe", extra.games) && !allowedApp(L"chrome.exe", L"chrome.exe");
}
} // namespace study
