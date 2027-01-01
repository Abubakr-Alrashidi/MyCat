// SPDX-License-Identifier: MIT
// Shared in-process settings window. All coordinates are logical units.
namespace ui {
constexpr int W = 920, H = 600;
constexpr U paper = 0xf8f7f4, card = 0xffffff, muted = 0x696678, accent = 0x5c47b3, tint = 0xebe7ff,
            border = 0xe5e2eb;
int page = 0, hover = 0, focus = 0, pressed = 0;
float zoom = 1;
bool drawing = false;
// Hit boxes use the same logical coordinates as the rendered controls.
struct Hit {
  int id;
  RectF box;
};
Hit hits[80];
int count;
int at(float x, float y) {
  for (int i = 0; i < count; i++)
    if (hits[i].box.Contains(x, y))
      return hits[i].id;
  return 0;
}
const Text titles[] = {Text{L"الحيوانات", L"Pets"},          Text{L"التلوين", L"Colors"},
                       Text{L"الأزياء والكيبورد", L"Style"}, Text{L"الصوت", L"Audio"},
                       Text{L"العرض والتحكم", L"Display"},   Text{L"إطلالاتي", L"My looks"}};
const Text suits[] = {Text{L"بدون ملابس", L"None"},
                      Text{L"مخطط", L"Stripes"},
                      Text{L"نعناع", L"Mint"},
                      Text{L"بنفسج", L"Violet"},
                      Text{L"رياضي أزرق", L"Sport blue"},
                      Text{L"برتقالي", L"Orange"},
                      Text{L"بحري", L"Navy"},
                      Text{L"ثلج أزرق", L"Snow cape"},
                      Text{L"قمر", L"Lilac moon"},
                      Text{L"غابة", L"Woodland"},
                      Text{L"مشمش", L"Apricot"},
                      Text{L"زهور", L"Blossom"},
                      {L"مخلب عسلي", L"Honey paw"},
                      {L"نجمة الكرز", L"Cherry star"},
                      {L"وردة وردية", L"Rose bow"},
                      {L"وشاح", L"Scarf"},
                      {L"برسيم", L"Clover"},
                      {L"ساج", L"Sage"},
                      {L"الطيار", L"Pilot"},
                      {L"بحّار", L"Sailor"},
                      {L"ياقوت", L"Ruby"}};
const Text keys[] = {Text{L"عسل", L"Honey"},  Text{L"منتصف الليل", L"Midnight"},
                     Text{L"ورد", L"Rose"},   Text{L"نعناع", L"Mint"},
                     Text{L"سماء", L"Sky"},   Text{L"قهوة", L"Coffee"},
                     Text{L"جليد", L"Ice"},   Text{L"شفق", L"Twilight"},
                     Text{L"كرز", L"Cherry"}, Text{L"زيتون", L"Olive"},
                     Text{L"نيون", L"Neon"},  Text{L"غروب", L"Sunset"},
                     {L"ضباب", L"Velvet"},    {L"فستق", L"Pistachio"},
                     {L"ساكورا", L"Sakura"},  {L"شفق قطبي", L"Aurora"},
                     {L"محيط", L"Ocean"},     {L"قطن", L"Candy"},
                     {L"ليمون", L"Lemon"},    {L"بندق", L"Hazelnut"},
                     {L"جمر", L"Ember"},      {L"مجرة", L"Galaxy"},
                     {L"صنوبر", L"Pine"},     {L"رماد", L"Graphite"}};
static_assert(size(keys) == size(themes) && size(suits) == 21);
bool napPreview = false;
constexpr int volumeControl = 615;
int sliderValue(int x) {
  return clamp(int(lround((x - 392) * 100.f / 464.f)), 0, 100);
}
void adjustVolume(int v, bool preview) {
  if (s.volume == v && !preview)
    return;
  s.volume = clamp(v, 0, 100);
  if (preview)
    click();
  refreshPanel();
}
const Text parts[] = {Text{L"فرو الرأس", L"Head"}, Text{L"النقشة", L"Markings"},
                      Text{L"العيون", L"Eyes"},    Text{L"الأذنان", L"Ears"},
                      Text{L"الكفوف", L"Paws"},    Text{L"الصدر", L"Chest"},
                      Text{L"الذيل", L"Tail"},     Text{L"القدمان", L"Feet"},
                      Text{L"الأنف", L"Nose"},     Text{L"الجسم", L"Body"}};
struct Canvas : Art {
  void label(const wchar_t *str, float x, float y, float w, float h, int size = 15, U color = ink,
             bool bold = false, bool right = false) {
    Font font(L"Segoe UI", size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
    SolidBrush b(col(color));
    StringFormat fmt;
    fmt.SetFormatFlags((english ? 0 : StringFormatFlagsDirectionRightToLeft) |
                       StringFormatFlagsNoWrap | StringFormatFlagsNoClip);
    fmt.SetLineAlignment(StringAlignmentCenter);
    fmt.SetAlignment(right ? StringAlignmentNear : StringAlignmentCenter);
    g.DrawString(str, -1, &font, RectF(x, y, w, h), &fmt, &b);
  }
  // Rebuild the hit list in drawing order on every page. This order also
  // defines keyboard traversal with Tab and Shift+Tab.
  void region(int id, float x, float y, float w, float h) {
    hits[count++] = {id, RectF(x, y, w, h)};
    if (focus == id)
      boxOutline(x - 2, y - 2, w + 4, h + 4, 10, accent, 2);
  }
  void boxOutline(float x, float y, float w, float h, float r, U color, float weight) {
    GraphicsPath p;
    float d = 2 * r;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
    Pen pen(col(color), weight);
    g.DrawPath(&pen, &p);
  }
  void button(int id, const wchar_t *str, float x, float y, float w, float h, bool selected = false,
              int style = 0) {
    region(id, x, y, w, h);
    bool hot = hover == id;
    U bg = style == 1 ? accent : selected ? tint : hot ? 0xf1effa : card;
    box(x, y, w, h, 9, bg);
    boxOutline(x, y, w, h, 9, selected || hot || style == 1 ? accent : border, selected ? 1.7f : 1);
    if (str)
      label(str, x, y, w, h, 15,
            style == 1   ? card
            : style == 2 ? 0xb43f55
            : selected   ? accent
                         : ink,
            selected || style == 1);
  }
  void heading(const wchar_t *str, int y) { label(str, 369, y, 515, 30, 18, ink, true, true); }
  void choices(int base, int chosen, int y, initializer_list<const wchar_t *> names) {
    int w = 520 / names.size(), i = 0;
    for (auto n : names) {
      button(base + i, n, english ? 369 + i * w : 889 - (i + 1) * w, y, w - 6, 39, i == chosen);
      i++;
    }
  }
  void toggle(int id, const wchar_t *str, int x, int y, bool on, int w = 252) {
    button(id, nullptr, x, y, w, 43, on);
    label(str, x + 53, y, w - 62, 43, 14, ink, true, true);
    box(x + 12, y + 12, 32, 19, 9, on ? accent : 0xc0bdca);
    oval(x + (on ? 34 : 22), y + 21.5, 7, 7, card);
  }
  void icon(int x, int y, float scale) {
    auto st = g.Save();
    g.TranslateTransform(x, y);
    g.ScaleTransform(scale, scale);
    g.TranslateTransform(-180, -78);
    draw({}, true);
    g.Restore(st);
  }
  // The thumbnail renderer temporarily applies presets. Restore the selected
  // look after each group so previewing options cannot change user settings.
  void renderPage() {
    count = 0;
    g.Clear(col(paper));
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    auto &l = s.l;
    Look saved = l;
    bool browsing = page == 5 && gallery::picked();
    if (browsing)
      l = gallery::tiles[gallery::selected].look;
    box(20, 18, 320, 506, 21, 0xffe1a1);
    label(L"MyCat", 40, 32, 100, 36, 24, ink, true);
    button(980, english ? L"العربية" : L"English", 212, 32, 108, 36);
    box(40, 82, 280, 292, 18, green ? 0x00ff00 : 0xffebc1);
    auto st = g.Save();
    g.TranslateTransform(43, 101);
    g.ScaleTransform(.76f, .76f);
    Frame f = {};
    f.music = s.phones == 2;
    if (napPreview && page == 4) {
      f.sleep = 1;
      f.rest = 1;
      f.music = 0;
    }
    f.closed = paused;
    f.spectacles = extra.glasses && (studying || page == 7);
    f.upset = angry && !f.sleep;
    f.pet = !f.sleep && !angry && clockMs() < petEnd;
    sky(extra.backdrop, 3.5f);
    draw(f);
    nameTag(extra.name);
    if (studying)
      timerTag(sessionSeconds(clockMs()), studyPaused || study::resting);
    g.Restore(st);
    l = saved;
    button(906, tr(L"الاسم والخلفيات", L"Name & scenes"), 32, 384, 146, 36, page == 6);
    button(907, tr(L"المذاكرة", L"Study mode"), 182, 384, 146, 36, page == 7);
    label(browsing
              ? tr(L"معاينة فقط • اضغط تطبيق لارتدائها", L"Preview only • Apply to wear this look")
          : page == 1 && !original(l.animal)
              ? (painting ? tr(L"ارسم على الوجه في المعاينة", L"Draw on the face in the preview")
                          : tr(L"اضغط على جزء لتغيير لونه", L"Select a part to change its color"))
          : angry    ? tr(L"اضغط على رفيقك لتهدئته", L"Pat your pet to calm it down")
          : studying ? tr(L"المذاكرة مفعّلة", L"Study mode is on")
                     : tr(L"تُحفظ التغييرات تلقائيًا", L"Changes are saved automatically"),
          23, 424, 314, 36, 14, 0x68451c, true);
    button(827, tr(L"تراجع", L"Undo"), 32, 466, 109, 40);
    button(826, tr(L"استعادة الشكل الأصلي", L"Restore original"), 147, 466, 181, 40);
    button(744, tr(L"خروج من البرنامج", L"Quit MyCat"), 20, 540, 150, 42, false, 2);
    button(990, tr(L"تم", L"Done"), 180, 540, 160, 42, false, 1);
    for (int i = 0; i < 6; i++) {
      int widths[] = {84, 71, 115, 62, 113, 78};
      int x = 900;
      for (int j = 0; j <= i; j++)
        x -= widths[j] + 3;
      button(900 + i, titles[i], english ? 1259 - x - widths[i] : x, 23, widths[i], 44,
             page == i || (i == 0 && (page == 9 || page == 8)) || (i == 2 && page == 10));
    }
    if (page == 0) {
      if (hasPortraitPack()) {
        button(909, tr(L"✦   الشخصيات الخاصة", L"✦   Special skins"), english ? 369 : 631, 76, 252,
               34, false, 1);
        button(908, tr(L"تعديل مقاسات الجسم", L"Adjust proportions"), english ? 631 : 369, 76, 252,
               34);
      } else
        button(908, tr(L"تعديل مقاسات الجسم", L"Adjust proportions"), 369, 76, 514, 34);
      for (int i = 0; i < 10; i++) {
        int x = english ? 370 + i % 5 * 104 : 786 - i % 5 * 104, y = 114 + i / 5 * 71;
        button(250 + i, nullptr, x, y, 97, 65, i == saved.animal);
        species(i);
        icon(x + 48, y + 21, .26f);
        label(animals[i], x, y + 39, 97, 23, 13, ink, true);
      }
      l = saved;
      if (original(l.animal)) {
        label(tr(L"شخصية خاصة", L"Special skin"), 369, 303, 514, 35, 21, ink, true);
        label(tr(L"اختر حيوانًا عاديًا لتغيير الفرو والملابس.",
                 L"Choose a regular pet to change its coat and outfit."),
              369, 345, 514, 34, 15, muted);
        button(910, tr(L"تغيير الكيبورد", L"Change keyboard"), 439, 404, 374, 45);
      } else {
        heading(tr(L"ألوان الفرو", L"Coat colors"), 257);
        for (int i = 0; i < 20; i++) {
          int x = english ? 370 + (i % 5) * 104 : 786 - (i % 5) * 104, y = 291 + (i / 5) * 73;
          button(100 + i, nullptr, x, y, 97, 66, saved.coat == i);
          coat(i);
          icon(x + 49, y + 21, .24f);
          label(coats[i].name, x, y + 38, 97, 24, 13);
        }
        l = saved;
      }
    } else if (page == 9) {
      heading(tr(L"الشخصيات الخاصة", L"Special skins"), 84);
      button(912, tr(L"كل الحيوانات", L"All pets"), english ? 735 : 369, 81, 148, 36);
      for (int j = 0; j < 6; j++) {
        int index = 10 + j, x = english ? 369 + (j % 3) * 175 : 719 - (j % 3) * 175,
            y = 131 + (j / 3) * 169;
        button(250 + index, nullptr, x, y, 164, 158, saved.animal == index);
        auto q = g.Save();
        g.SetClip(RectF(x + 2, y + 2, 160, 119), CombineModeIntersect);
        species(index);
        g.TranslateTransform(x + 82, y + 64);
        g.ScaleTransform(.48f, .48f);
        g.TranslateTransform(-180, -115);
        specialPose(l, {}, false);
        if (paws::rigged(index))
          drawForelegs({});
        if (index == 13 || index == 14 || index == 15)
          for (int a : {-1, 1}) {
            auto p = goal({}, a);
            limb(shoulder({}, a), {p.x, p.y}, a);
          }
        g.Restore(q);
        label(animals[index], x, y + 119, 164, 29, 13, ink, true);
      }
      l = saved;
      label(tr(L"تحتفظ الشخصيات بصورتها الأصلية. يمكنك تغيير الكيبورد والخلفية.",
               L"Original artwork with your choice of keyboard and background."),
            369, 477, 514, 33, 14, muted);
      button(910, tr(L"الكيبورد والماوس", L"Keyboard & mouse"), 369, 524, 251, 44);
      button(913, tr(L"الاسم والخلفيات", L"Name & scenes"), 631, 524, 252, 44);
    } else if (original(l.animal) && (page == 1 || page == 8 || page == 2)) {
      label(animals[l.animal], 369, 124, 514, 40, 24, ink, true);
      label(tr(L"تحتفظ هذه الشخصية بألوانها ومقاساتها وملابسها الأصلية.",
               L"This skin keeps its original colors, shape and outfit."),
            369, 186, 514, 40, 16, muted);
      button(910, tr(L"تغيير الكيبورد والماوس", L"Choose a keyboard and mouse"), 415, 269, 424, 49,
             false, 1);
      button(909, tr(L"الشخصيات الخاصة", L"Special skins"), 415, 333, 424, 49);
      button(912, tr(L"اختيار حيوان قابل للتخصيص", L"Choose a customizable pet"), 415, 397, 424,
             49);
    } else if (page == 8) {
      button(912, tr(L"العودة للحيوانات", L"Back to pets"), 369, 83, 514, 42);
      const wchar_t *labelText[] = {tr(L"عرض الجسم", L"Body width"), tr(L"الرأس", L"Head"),
                                    tr(L"اليدان", L"Paws"), tr(L"الذيل", L"Tail")};
      for (int i = 0; i < 4; i++) {
        int y = 154 + i * 84;
        int v = proportion(l, i);
        label(labelText[i], english ? 369 : 706, y, 176, 40, 17, ink, true);
        int x = english ? 566 : 370;
        button(840 + i * 2, L"−", x, y, 58, 43);
        button(841 + i * 2, L"+", x + 252, y, 58, 43);
        for (int j = 0; j < 9; j++)
          box(x + 69 + j * 20, y + 14, 13, 15, 5, j == 4 + v ? accent : border);
      }
      button(848, tr(L"استعادة المقاسات", L"Reset proportions"), 369, 510, 514, 46);
    } else if (page == 1) {
      heading(tr(L"ألوان الجسم", L"Body colors"), 84);
      U base = tone(l.body, l.fur);
      U sw[] = {l.fur,
                l.mark,
                l.eye,
                l.ear,
                l.paw,
                tone(l.chest, l.pattern == 1 ? l.mark : base),
                tone(l.tail, l.animal == 4                    ? white
                             : l.animal == 3 || l.animal == 5 ? l.paw
                                                              : base),
                tone(l.feet, l.paw),
                tone(l.nose, l.animal && l.animal != 4 ? ink : pink),
                base};
      for (int i = 0; i < 10; i++) {
        int x = english ? 370 + i % 5 * 104 : 786 - i % 5 * 104, y = 121 + i / 5 * 72;
        button(200 + i, nullptr, x, y, 97, 65);
        oval(x + 49, y + 20, 12, 12, sw[i], 1);
        label(parts[i], x, y + 33, 97, 28, 14);
      }
      heading(tr(L"نوع النقشة", L"Pattern"), 272);
      choices(210, l.pattern, 309,
              {tr(L"سادة", L"Solid"), tr(L"صدر ملوّن", L"Bib"), tr(L"خطوط", L"Stripes"),
               tr(L"بقع", L"Spots"), tr(L"قناع", L"Mask")});
      heading(tr(L"الرسم الحر", L"Freehand drawing"), 373);
      toggle(221, tr(L"الرسم على الوجه", L"Draw on face"), 631, 414, painting);
      button(222, tr(L"لون الفرشاة", L"Brush color"), 369, 414, 252, 43);
      oval(396, 435, 11, 11, brushColor, 1);
      choices(
          230,
          radius == 3   ? 0
          : radius == 7 ? 1
                        : 2,
          470,
          {tr(L"فرشاة صغيرة", L"Small brush"), tr(L"متوسطة", L"Medium"), tr(L"كبيرة", L"Large")});
      button(223, tr(L"تراجع عن نقطة", L"Undo last point"), 631, 531, 252, 43);
      button(224, tr(L"مسح الرسم", L"Clear drawing"), 369, 531, 252, 43, false, 2);
    } else if (page == 2 || page == 10) {
      button(914, tr(L"الملابس", L"Outfits"), english ? 369 : 631, 82, 252, 39, page == 2);
      button(910, tr(L"الكيبورد والماوس", L"Keyboard & mouse"), english ? 631 : 369, 82, 252, 39,
             page == 10);
      if (page == 2) {
        for (int j = 0; j < 21; j++) {
          int i = (j + 12) % 21;
          int x = english ? 369 + (j % 4) * 131 : 762 - (j % 4) * 131, y = 133 + j / 4 * 75;
          button(300 + i, nullptr, x, y, 121, 68, saved.suit == i);
          auto st = g.Save();
          g.SetClip(RectF(x + 4, y + 2, 113, 44), CombineModeIntersect);
          g.TranslateTransform(x + 60, y + 2);
          g.ScaleTransform(.42f, .42f);
          g.TranslateTransform(-180, -118);
          l.suit = i;
          if (i)
            garment(l, {});
          else {
            oval(180, 166, 32, 32, tint, 2);
            line(155, 191, 205, 141, ink, 4);
          }
          g.Restore(st);
          label(suits[i], x, y + 43, 121, 22, 13, ink, true);
        }
        l = saved;
      } else {
        for (int j = 0; j < 24; j++) {
          int i = (j + 12) % 24;
          int x = english ? 369 + j % 4 * 131 : 762 - j % 4 * 131, y = 133 + j / 4 * 75;
          button(400 + i, nullptr, x, y, 121, 68, saved.theme == i);
          box(x + 10, y + 8, 101, 32, 5, themes[i][0]);
          for (int a = 0; a < 4; a++)
            for (int b = 0; b < 13; b++)
              box(x + 14 + b * 7.2f, y + 12 + a * 6.2f, 6.1f, 5.1f, 1.4f,
                  capTone(i, b * 2, a,
                          !a && !b || (a == 2 && b == 12) || (a == 3 && b >= 4 && b <= 7)));
          label(keys[i], x, y + 42, 121, 23, 13, ink, true);
        }
      }
    } else if (page == 3) {
      heading(tr(L"صوت المفاتيح", L"Key sounds"), 98);
      choices(600, s.sound, 142, {tr(L"صامت", L"Off"), L"HHKB Soft", L"HHKB Topre"});
      choices(603, s.sound - 3, 187, {L"WhiteFox", L"Violet", L"WhiteFox Deep"});
      heading(tr(L"مستوى الصوت", L"Key volume"), 245);
      wchar_t percent[12];
      swprintf(percent, 12, L"%d%%", s.volume);
      label(percent, english ? 777 : 369, 245, 105, 30, 17, accent, true);
      region(volumeControl, 369, 279, 514, 50);
      float knob = 392 + s.volume * 4.64f;
      line(392, 304, 856, 304, border, 8);
      if (s.volume)
        line(392, 304, knob, 304, accent, 8);
      oval(knob, 304, 11.5f, 11.5f, accent);
      oval(knob, 304, 5.4f, 5.4f, card);
      heading(tr(L"سماعات الرفيق", L"Headphones"), 346);
      choices(620, s.phones, 390,
              {tr(L"إيقاف", L"Off"), tr(L"عند تشغيل صوت", L"When audio plays"),
               tr(L"دائمًا", L"Always")});
      label(tr(L"تظهر السماعات عند صدور صوت من الجهاز، بما فيه الفيديو والتنبيهات.",
               L"Headphones respond to all device audio, including videos and alerts."),
            365, 458, 520, 45, 15, muted, false, true);
    } else if (page == 6) {
      heading(tr(L"اسم الرفيق", L"Pet name"), 84);
      button(800, *extra.name ? extra.name : tr(L"اختر اسمًا", L"Choose a name"), 369, 122, 514, 40);
      heading(tr(L"الخلفية", L"Scene"), 177);
      const Text scenes[] = {{L"شفافة", L"Transparent"},   {L"خضراء", L"Green screen"},
                             {L"شتاء", L"Snow"},           {L"مطر بالخارج", L"Rainy window"},
                             {L"ضوء القمر", L"Moonlight"}, {L"غروب", L"Sunset"}};
      for (int i = 0; i < 6; i++) {
        int x = english ? 369 + i % 3 * 174 : 717 - i % 3 * 174, y = 214 + i / 3 * 120;
        button(810 + i, nullptr, x, y, 166, 112, i == extra.backdrop);
        auto state = g.Save();
        g.TranslateTransform(x + 38, y + 5);
        g.ScaleTransform(.25f, .25f);
        if (i)
          sky(i, 3.5f);
        else
          for (int j = 0; j < 9; j++)
            for (int k = 0; k < 8; k++)
              box(j * 40, k * 40, 40, 40, 1, (j + k) % 2 ? border : paper);
        g.Restore(state);
        label(scenes[i], x, y + 84, 166, 24, 14);
      }
      toggle(816, tr(L"إخفاء الرفيق بالكامل أثناء النوم", L"Hide pet completely while asleep"), 369,
             511, extra.hideSleeping, 514);
      button(830, tr(L"اختيار خلفية متحركة GIF", L"Choose animated GIF"), 369, 455, 514, 42,
             extra.backdrop == 6);
    } else if (page == 7) {
      wchar_t plan[128];
      if (!studying) {
        swprintf(plan, 128,
                 tr(L"تخصيص بومودورو  •  %d د مذاكرة / %d د راحة × %d",
                    L"Customize Pomodoro  •  %d min / %d min break × %d"),
                 study::minutes ? study::minutes : 25, study::restMinutes, study::rounds);
        button(829, plan, 369, 78, 514, 41);
      } else {
        swprintf(plan, 128, L"%ls   %d / %d",
                 study::resting ? tr(L"استراحة", L"Break") : tr(L"مذاكرة", L"Focus"),
                 study::roundIndex, study::minutes ? study::rounds : 1);
        label(plan, 369, 78, 514, 40, 17, ink, true);
      }
      if (!studying)
        choices(820,
                study::minutes == 15   ? 0
                : study::minutes == 25 ? 1
                : study::minutes == 50 ? 2
                : study::minutes == 0  ? 3
                                       : -1,
                126,
                {tr(L"15 دقيقة", L"15 min"), tr(L"25 دقيقة", L"25 min"), tr(L"50 دقيقة", L"50 min"),
                 tr(L"مفتوح", L"Open-ended")});
      else {
        wchar_t timer[64];
        T now = clockMs(), left = sessionSeconds(now);
        swprintf(timer, 64, L"%02d : %02d", int(left / 60), int(left % 60));
        label(timer, 369, 122, 220, 45, 23, accent, true);
        button(828, studyPaused ? tr(L"استئناف", L"Resume") : tr(L"إيقاف مؤقت", L"Pause session"),
               610, 124, 272, 40);
      }
      toggle(817, tr(L"نظارة المذاكرة", L"Study glasses"), 631, 183, extra.glasses);
      toggle(818, tr(L"إغلاق تلقائي", L"Auto-close"), 369, 183, extra.autoClose);
      heading(tr(L"قوائم التشتيت", L"Distraction lists"), 245);
      button(801, tr(L"تعديل المواقع", L"Edit websites"), 631, 283, 252, 43);
      button(802, tr(L"تعديل البرامج", L"Edit applications"), 369, 283, 252, 43);
      button(831,
             tr(L"+ اختيار برنامج أو اختصار من سطح المكتب", L"+ Choose a desktop app or shortcut"),
             369, 334, 514, 42);
      label(tr(L"إغلاق التبويب يتطلب ظهور العنوان وزر الإغلاق للبرنامج.",
               L"Tab closing requires an accessible address bar and close button."),
            369, 378, 514, 26, 14, muted);
      label(tr(L"اضغط على الرفيق ليبتسم بعد الغضب. أوقف الإغلاق للتنبيه فقط.",
               L"Pat your pet to calm it down. Turn off auto-close for alerts only."),
            369, 403, 514, 25, 14, muted);
      button(angry ? 825 : 824,
             angry ? tr(L"تهدئة الرفيق", L"Calm pet")
                   : tr(L"معاينة الغضب ومدّ الذراع", L"Preview anger and arm reach"),
             369, 434, 514, 43);
      button(819,
             studying ? tr(L"إنهاء المذاكرة", L"End session")
                      : tr(L"بدء المذاكرة", L"Start session"),
             369, 501, 514, 57, false, 1);
    } else if (page == 4) {
      heading(tr(L"حجم الرفيق", L"Pet size"), 79);
      choices(700, find(sizes, sizes + 6, s.size) - sizes, 112,
              {L"60%", L"80%", L"100%", L"120%", L"150%", L"180%"});
      heading(tr(L"الوضوح", L"Opacity"), 161);
      choices(710, s.alpha / 51 - 1, 194, {L"20%", L"40%", L"60%", L"80%", L"100%"});
      heading(tr(L"النوم بعد", L"Sleep after"), 242);
      button(850,
             napPreview ? tr(L"إنهاء المعاينة", L"End preview")
                        : tr(L"معاينة النوم", L"Preview sleep"),
             english ? 697 : 369, 236, 185, 34, napPreview);
      choices(720, find(sleeps, sleeps + 5, s.sleep) - sleeps, 275,
              {tr(L"15 ثانية", L"15 sec"), tr(L"30 ثانية", L"30 sec"), tr(L"دقيقة", L"1 min"),
               tr(L"3 دقائق", L"3 min"), tr(L"أبدًا", L"Never")});
      toggle(730, tr(L"توفير الموارد", L"Power saving"), 631, 338, s.eco);
      toggle(731, tr(L"يد تحكم Xbox", L"Xbox controller"), 369, 338, s.game);
      toggle(732, tr(L"خلفية خضراء للبث", L"Green screen"), 631, 392, green);
      toggle(733, tr(L"إخفاء من التقاط الشاشة", L"Hide from capture"), 369, 392, excludeCapture);
      toggle(740, tr(L"مفاتيح عشوائية", L"Randomize keys"), 631, 446, s.random);
      toggle(741, tr(L"إيقاف التفاعل مع الضغط", L"Pause input response"), 369, 446, paused);
      toggle(742, tr(L"تمرير النقرات", L"Click through"), 631, 500, s.locked);
      button(743, tr(L"إرجاع الرفيق لمكانه", L"Reset pet position"), 369, 500, 252, 43);
      label(tr(L"تمرير النقرات  Ctrl + Alt + L       إيقاف التفاعل  Ctrl + Alt + P",
               L"Click through  Ctrl + Alt + L       Pause input  Ctrl + Alt + P"),
            365, 552, 520, 32, 14, muted);
    } else {
      wchar_t n[90];
      swprintf(n, 90, tr(L"إطلالاتي  (%d)", L"Saved looks  (%d)"), gallery::size());
      label(n, english ? 369 : 636, 83, 248, 41, 18, ink, true, true);
      button(501, tr(L"+ حفظ الإطلالة الحالية", L"+ Save current look"), english ? 663 : 369, 83,
             220, 41, false, 1);
      if (!gallery::size()) {
        box(369, 139, 514, 265, 16, card);
        icon(626, 214, .66f);
        label(tr(L"ما عندك إطلالات محفوظة بعد", L"No saved looks yet"), 375, 278, 500, 39, 19, ink,
              true);
        label(tr(L"اختر ملابس رفيقك ثم احفظ إطلالته هنا", L"Choose an outfit, then save it here."),
              375, 320, 500, 35, 15, muted);
      }
      for (int i = 0; i < gallery::perPage && i + gallery::first < gallery::size(); i++) {
        int x = english ? 369 + (i % 3) * 174 : 717 - (i % 3) * 174, y = 138 + i / 3 * 137;
        auto &tile = gallery::tiles[i];
        button(951 + i, nullptr, x, y, 166, 129, i == gallery::selected);
        if (tile.loaded) {
          g.DrawImage(gallery::thumbnail(i), x + 29, y + 4, 108, 96);
          swprintf(n, 90, L"%ls  ·  %ls", static_cast<const wchar_t *>(animals[tile.look.animal]),
                   static_cast<const wchar_t *>(suits[tile.look.suit]));
          label(n, x, y + 99, 166, 26, 13, i == gallery::selected ? accent : ink, true);
        } else
          label(tr(L"تعذر الفتح", L"Unavailable"), x, y + 40, 166, 40, 14, muted);
      }
      if (gallery::first > 0)
        button(970, tr(L"السابق", L"Previous"), english ? 369 : 753, 414, 130, 35);
      if (gallery::first + gallery::perPage < gallery::size())
        button(971, tr(L"التالي", L"Next"), english ? 753 : 369, 414, 130, 35);
      swprintf(n, 90, tr(L"صفحة %d من %d", L"Page %d of %d"), gallery::first / gallery::perPage + 1,
               gallery::pages());
      if (gallery::size())
        label(n, 505, 414, 240, 35, 15, muted, true);
      if (browsing) {
        button(502, tr(L"تطبيق الإطلالة", L"Apply look"), english ? 369 : 631, 462, 252, 44, false,
               1);
        button(503, tr(L"حذف الإطلالة", L"Delete look"), english ? 631 : 369, 462, 252, 44, false,
               2);
      } else if (gallery::size())
        label(tr(L"اختر إطلالة لمعاينتها أو تطبيقها أو حذفها",
                 L"Select a look to preview, apply or delete it."),
              369, 462, 514, 44, 15, muted);
      button(540,
             browsing ? tr(L"تصدير المحددة", L"Export selected")
                      : tr(L"تصدير الحالية", L"Export current"),
             631, 523, 252, 46);
      button(541, tr(L"فتح ملف", L"Open file"), 369, 523, 252, 46);
    }
  }
};

// Convert a point on the preview into a color-control ID. Test smaller
// features before the larger head and body regions they overlap.
int part(int x, int y) {
  float bx = x, by = y;
  faceTransform(figure(s.l), bx, by);
  if (y < 147) {
    x = round(bx);
    y = round(by);
  }
  int d = abs(x - 180);
  if (y < 8 || y > 240)
    return 0;
  if (y < 65 && d > 36 && d < 90)
    return 203;
  if (y < 122 && d > 57 && d < 96 && s.l.animal == 1)
    return 203;
  if (abs(y - 92) < 20 && abs(d - 31) < 20)
    return 202;
  if (abs(y - 114) < 9 && d < 12)
    return 208;
  if (y < 147 && d < 75)
    return (y > 115 && d < 25 && s.l.pattern) ? 201 : 200;
  if (y > 128 && x > 248 && x < 346)
    return 206;
  if (y > 216 && abs(d - 48) < 22)
    return 207;
  if (abs(y - 202) < 15 && abs(d - 39) < 17)
    return 204;
  if (y >= 145 && y <= 225 && d < 76)
    return d < 32 ? 205 : 209;
  return 0;
}
// Handle navigation, localization and slot selection locally. Forward
// changes to the pet through the shared settings dispatcher.
void action(int id) {
  if (!id)
    return;
  if (id == 912)
    id = 900;
  if (id == 913)
    id = 906;
  if (id == 914)
    id = 902;
  if (id == 850) {
    napPreview = !napPreview;
    refreshPanel();
    return;
  }
  if (id == 827) {
    gallery::selected = -1;
    revert();
    return;
  }
  auto before = capture();
  if ((id >= 800 && id <= 826) || (id >= 828 && id <= 848)) {
    gallery::selected = -1;
    changeOption(id);
  } else if (id == 980) {
    english = !english;
    if (!WritePrivateProfileString(L"MYCAT", L"English", english ? L"1" : L"0", file)) {
      MessageBox(panel, tr(L"تعذر حفظ اللغة", L"Could not save the language."), L"MyCat", MB_OK);
    }
    if (panel)
      SetWindowText(panel, tr(L"MyCat   •   إعدادات الرفيق", L"MyCat   •   Pet settings"));
    wcscpy(tray.szTip, tr(L"MyCat • قطتي", L"MyCat • Desktop pet"));
    if (tray.hWnd)
      Shell_NotifyIcon(NIM_MODIFY, &tray);
    hover = focus = 0;
  } else if (id >= 900 && id < 911) {
    page = id - 900;
    napPreview = false;
    if (page != 9)
      portraits.release(s.l.animal);
    if (page == 5)
      gallery::reload();
    else
      gallery::release();
    focus = 0;
    hover = 0;
    if (page != 1 && painting) {
      painting = false;
      render(true);
    }
  } else if (id == 990) {
    DestroyWindow(panel);
    return;
  } else if (page == 5 && id >= 951 && id <= 956) {
    int index = id - 951;
    gallery::selected = gallery::selected == index || !gallery::tiles[index].loaded ? -1 : index;
  } else if (page == 5 && (id == 970 || id == 971)) {
    if ((id == 970 && gallery::first == 0) ||
        (id == 971 && gallery::first + gallery::perPage >= gallery::size()))
      return;
    gallery::show(gallery::first + (id == 970 ? -1 : 1) * gallery::perPage);
    focus = hover = 0;
  } else if (page == 5 && id == 501) {
    if (gallery::append(s.l)) {
      before.library = gallery::ids.front();
      before.outfit = s.l;
    } else
      MessageBox(panel, tr(L"تعذر حفظ الإطلالة", L"Could not save this look."), L"MyCat", MB_OK);
  } else if (page == 5 && id == 502 && gallery::picked()) {
    s.l = gallery::tiles[gallery::selected].look;
    gallery::selected = -1;
    save();
    render(true);
  } else if (page == 5 && id == 503 && gallery::picked()) {
    if (MessageBox(panel,
                   tr(L"حذف الإطلالة المحددة من المحفوظات؟ سيبقى مظهر رفيقك الحالي كما هو.",
                      L"Delete this saved look? Your current appearance will stay the same."),
                   L"MyCat",
                   MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION | (english ? 0 : MB_RTLREADING)) !=
        IDYES)
      return;
    before.outfit = gallery::tiles[gallery::selected].look;
    if (gallery::removeSelected())
      before.library = -1;
    else
      MessageBox(panel,
                 tr(L"تعذر حذف الإطلالة. أعد فتح إطلالاتي.",
                    L"Could not delete this look. Reopen My looks."),
                 L"MyCat", MB_OK);
    focus = hover = 0;
  } else if (page == 5 && id == 540 && gallery::picked()) {
    share(false, &gallery::tiles[gallery::selected].look);
  } else {
    if (id == 541)
      gallery::selected = -1;
    if (id == 744)
      DestroyWindow(panel);
    applySetting(id);
    if (id == 744)
      return;
  }
  record(before);
  refreshPanel();
}
// Undo window scaling first, then undo the preview transform for drawing
// and selecting parts directly on the pet.
LRESULT CALLBACK handler(HWND h, UINT msg, WPARAM w, LPARAM a) {
  int x = GET_X_LPARAM(a) / zoom, y = GET_Y_LPARAM(a) / zoom;
  int px = round((x - 43) / .76), py = round((y - 101) / .76);
  int id = at(x, y);
  if (!id && page == 1 && !original(s.l.animal))
    id = painting ? (px >= 105 && px <= 255 && py >= 20 && py <= 150 ? 999 : 0) : part(px, py);
  switch (msg) {
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT bounds;
    GetClientRect(h, &bounds);
    Bitmap canvas(bounds.right, bounds.bottom, PixelFormat32bppPARGB);
    {
      Graphics g(&canvas);
      g.ScaleTransform(zoom, zoom);
      Canvas{{g}}.renderPage();
    }
    {
      Graphics display(dc);
      display.DrawImage(&canvas, 0, 0, bounds.right, bounds.bottom);
    }
    EndPaint(h, &ps);
    return 0;
  }
  case WM_MOUSEMOVE: {
    if (pressed == volumeControl) {
      adjustVolume(sliderValue(x), false);
      return 0;
    }
    if (drawing) {
      paintDot(px, py);
      return 0;
    }
    if (hover != id) {
      hover = id;
      refreshPanel();
    }
    SetCursor(LoadCursor(nullptr, id == 999 ? IDC_CROSS : id ? IDC_HAND : IDC_ARROW));
    return 0;
  }
  case WM_LBUTTONDOWN:
    gesture = capture();
    pressed = id;
    SetCapture(h);
    focus = 0;
    if (id == volumeControl) {
      focus = id;
      adjustVolume(sliderValue(x), false);
      return 0;
    }
    if (id == 999) {
      drawing = true;
      paintDot(px, py);
    }
    return 0;
  case WM_LBUTTONUP: {
    if (pressed == volumeControl) {
      adjustVolume(sliderValue(x), true);
      record(gesture);
      save();
      pressed = 0;
      ReleaseCapture();
      return 0;
    }
    bool hit = pressed == id && id && id != 999;
    if (drawing) {
      record(gesture);
      save();
    }
    drawing = false;
    pressed = 0;
    ReleaseCapture();
    if (hit)
      action(id);
    return 0;
  }
  case WM_CAPTURECHANGED:
    if (pressed == volumeControl) {
      record(gesture);
      save();
    }
    pressed = 0;
    drawing = false;
    return 0;
  case WM_MOUSEWHEEL:
    if (page == 5)
      action(GET_WHEEL_DELTA_WPARAM(w) > 0 ? 970 : 971);
    return 0;
  case WM_KEYDOWN:
    if (page == 3 && focus == volumeControl &&
        (w == VK_LEFT || w == VK_RIGHT || w == VK_HOME || w == VK_END || w == VK_SPACE ||
         w == VK_RETURN)) {
      auto before = capture();
      adjustVolume(w == VK_HOME  ? 0
                   : w == VK_END ? 100
                                 : s.volume + (w == VK_LEFT    ? -1
                                               : w == VK_RIGHT ? 1
                                                               : 0),
                   true);
      record(before);
      save();
      return 0;
    }
    if (w == 90 && (GetKeyState(VK_CONTROL) < 0)) {
      action(827);
      return 0;
    }
    if (page == 5 && (w == VK_PRIOR || w == VK_NEXT)) {
      action(w == VK_PRIOR ? 970 : 971);
      return 0;
    }
    if (w == VK_ESCAPE)
      DestroyWindow(h);
    else if (w == VK_TAB && count) {
      int i = 0;
      while (i < count && hits[i].id != focus)
        i++;
      int dir = GetKeyState(VK_SHIFT) < 0 ? -1 : 1;
      focus = hits[i == count ? 0 : (i + dir + count) % count].id;
      refreshPanel();
    } else if (w == VK_RETURN || w == VK_SPACE)
      action(focus);
    return 0;
  case WM_DESTROY:
    gallery::release();
    portraits.release(s.l.animal);
    napPreview = false;
    delete board;
    board = nullptr;
    panel = nullptr;
    focus = pressed = hover = 0;
    save();
    return 0;
  }
  return DefWindowProc(h, msg, w, a);
}
} // namespace ui
// Use the work area of the monitor containing the pet. Scale the complete
// layout down if the preferred DPI would put controls outside that area.
void openPanel() {
  using namespace ui;
  if (panel) {
    ShowWindow(panel, SW_RESTORE);
    SetForegroundWindow(panel);
    return;
  }
  if (page == 5)
    gallery::reload();
  WNDCLASS wc = {};
  wc.hInstance = GetModuleHandle(nullptr);
  wc.lpfnWndProc = handler;
  wc.lpszClassName = L"MyCatSettings";
  wc.hIcon = tray.hIcon;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  RegisterClass(&wc);
  MONITORINFO info = {sizeof(info)};
  GetMonitorInfo(MonitorFromWindow(win, MONITOR_DEFAULTTONEAREST), &info);
  RECT r = info.rcWork;
  int w = r.right - r.left, h = r.bottom - r.top;
  HDC dc = GetDC(nullptr);
  zoom = min({GetDeviceCaps(dc, LOGPIXELSX) / 96.f, (w - 30.f) / W, (h - 65.f) / H});
  ReleaseDC(nullptr, dc);
  DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
  RECT b = {0, 0, LONG(ceil(W * zoom)), LONG(ceil(H * zoom))};
  AdjustWindowRect(&b, style, FALSE);
  int ww = b.right - b.left, hh = b.bottom - b.top;
  panel = CreateWindowEx(WS_EX_TOPMOST, wc.lpszClassName,
                         tr(L"MyCat   •   إعدادات الرفيق", L"MyCat   •   Pet settings"), style,
                         r.left + (w - ww) / 2, r.top + (h - hh) / 2, ww, hh, nullptr, nullptr,
                         wc.hInstance, nullptr);
  ShowWindow(panel, SW_SHOW);
  SetForegroundWindow(panel);
}
// Render each page in both languages offscreen, verify its hit targets and
// check that both legacy and current profiles round trip correctly.
int testPanel() {
  using namespace ui;
  CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
  GetFullPathName(L"ui-test.ini", MAX_PATH, file, nullptr);
  Profile<LegacyLook> prior;
  prior.size = 450;
  prior.l.fur = 0x957373;
  WritePrivateProfileStruct(L"MYCAT", L"settings", &prior, sizeof(prior), file);
  Settings restored;
  if (!readSettings(restored) || restored.size != 450 || restored.l.fur != prior.l.fur ||
      restored.l.tail != automatic)
    return 9;
  // Exercise pagination and deletion only against a fresh diagnostic profile.
  wchar_t unique[MAX_PATH];
  if (!GetTempFileName(L".", L"mct", 0, unique))
    return 13;
  GetFullPathName(unique, MAX_PATH, file, nullptr);
  species(1);
  if (!WritePrivateProfileStruct(L"looks", gallery::key(-7).c_str(), &s.l, sizeof(LegacyLook),
                                 file))
    return 14;
  gallery::reload();
  if (gallery::size() != 1 || !gallery::tiles[0].loaded || gallery::tiles[0].look.animal != 1)
    return 15;
  page = 5;
  for (int i = 1; i <= 25; i++) {
    species(i % 10);
    s.l.suit = i % 12;
    s.l.theme = i % 12;
    action(501);
  }
  gallery::reload();
  if (gallery::size() != 26 || gallery::pages() != 5)
    return 16;
  for (int n = 0; n < 4; n++)
    action(971);
  action(952);
  if (!gallery::picked() || gallery::ids[gallery::first + gallery::selected] != -7 ||
      !gallery::removeSelected())
    return 17;
  action(951);
  if (!gallery::removeSelected() || gallery::first != 18 || gallery::size() != 24)
    return 18;
  action(970);
  action(954);
  if (gallery::first != 12 || !gallery::picked() || !gallery::removeSelected())
    return 19;
  gallery::reload();
  if (gallery::size() != 23 ||
      find(gallery::ids.begin(), gallery::ids.end(), 10) != gallery::ids.end())
    return 20;
  gallery::show(6);
  gallery::selected = 4;
  for (int lang = 0; lang < 2; lang++) {
    if (lang)
      action(980);
    for (page = 0; page < 11; page++) {
      if (page == 9 && !hasPortraitPack())
        continue;
      species(page == 0 ? 2 : page == 9 ? 10 : page == 10 ? 4 : page);
      Bitmap canvas(W, H, PixelFormat32bppPARGB);
      {
        Graphics g(&canvas);
        Canvas{{g}}.renderPage();
      }
      for (int i = 0; i < ui::count; i++) {
        auto &r = hits[i].box;
        if (at(r.X + r.Width / 2, r.Y + r.Height / 2) != hits[i].id)
          return 6;
      }
      wchar_t name[50];
      swprintf(name, 50, english ? L"en-%d.png" : L"ui-%d.png", page);
      if (canvas.Save(name, &png, nullptr) != Ok)
        return 7;
    }
  }
  if (!english || GetPrivateProfileInt(L"MYCAT", L"English", 0, file) != 1)
    return 11;
  while (gallery::size() > 0) {
    gallery::selected = 0;
    if (!gallery::removeSelected())
      return 21;
  }
  gallery::reload();
  if (gallery::size() != 0 || gallery::first != 0)
    return 22;
  RemoveDirectory(gallery::folder().c_str());
  action(980);
  if (english || GetPrivateProfileInt(L"MYCAT", L"English", 1, file) != 0)
    return 12;
  Bitmap sheet(1800, 640, PixelFormat32bppPARGB);
  {
    Graphics g(&sheet);
    g.Clear(col(0xffedce));
    for (int i = 0; i < 10; i++) {
      auto st = g.Save();
      g.TranslateTransform(360.f * (i % 5), 320.f * (i / 5));
      species(i);
      Frame f = {};
      s.l.suit = 0;
      s.l.theme = 0;
      Art{g}.draw(f);
      g.Restore(st);
      s.l.tail = 0xff5500;
      save();
      if (!readSettings(restored) || restored.l.animal != i || restored.l.tail != 0xff5500)
        return 10;
    }
  }
  DeleteFile(file);
  return sheet.Save(L"animals.png", &png, nullptr);
}
