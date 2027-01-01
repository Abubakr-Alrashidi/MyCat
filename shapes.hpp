// SPDX-License-Identifier: MIT
// Silhouette measurements are independent of the palette. The original
// twenty coat IDs remain stable so existing looks retain their selections.
struct Shape {
  float hips, shoulders, face, chin, ear, restX, restY;
  bool tuft;
};
// The two spare bytes in each look hold four independent adjustments.
// Zero means original, preserving all previously saved looks.
int proportion(const Look &l, int part) {
  int n = (l.padding[part / 2] >> (4 * (part % 2))) & 15;
  return n > 8 ? 0 : n <= 4 ? n : n - 9;
}
void resizePart(Look &l, int part, int delta) {
  auto &b = l.padding[part / 2];
  int shift = 4 * (part % 2);
  int n = clamp(proportion(l, part) + delta, -4, 4);
  b = (b & ~(15 << shift)) | ((n < 0 ? n + 9 : n) << shift);
}
Shape baseShape(const Look &l) {
  static const Shape pets[] = {
      {69, 47, .88f, 1, 0, 24, 218, false},   {72, 55, .87f, 1, 0, 31, 217, false},
      {63, 43, .92f, 1, 0, 24, 220, true},    {81, 58, .97f, 1, 0, 36, 210, false},
      {63, 41, .8f, 1, 0, 23, 217, false},    {80, 56, .9f, 1, 0, 37, 208, false},
      {70, 49, .89f, 1, 0, 30, 214, true},    {73, 55, .86f, 1, 0, 34, 210, false},
      {75, 53, .96f, 1, 0, 29, 218, true},    {76, 45, .86f, 1, 0, 19, 186, false},
      {140, 71, 1.03f, 1, 0, 47, 215, false}, {76, 58, 1, 1, 0, 48, 209, false},
      {98, 72, 1.02f, 1, 0, 78, 213, false},  {72, 55, 1, 1, 0, 42, 211, false},
      {76, 57, 1, 1, 0, 42, 211, false},      {85, 73, 1, 1, 0, 61, 213, false}};
  if (l.animal >= 10)
    return pets[l.animal];

  static const Shape cats[] = {
      {69, 46, .86f, .96f, 0, 22, 219, false},   {74, 50, .91f, 1, 4, 25, 217, false},
      {56, 39, .78f, 1.06f, -9, 20, 221, false}, {80, 55, .97f, .92f, 5, 32, 213, true},
      {64, 43, .81f, 1.04f, -4, 23, 219, false}, {76, 46, .82f, .9f, 8, 26, 215, false},
      {77, 52, .9f, .92f, 4, 30, 211, true}};
  int variant[] = {0, 1, 4, 2, 4, 5, 6, 3, 1, 2, 3, 0, 5, 6, 4, 1, 2, 6, 5, 3};
  int v = l.coat < 0 ? 0 : variant[l.coat];
  if (!l.animal)
    return cats[v];
  auto sh = pets[l.animal];
  // Individual coat cuts affect proportions, ear angle and resting stance.
  const float widths[] = {1, 1.05f, .84f, 1.12f, .92f, 1.08f, .96f};
  const float heights[] = {1, .97f, 1.06f, .94f, 1.04f, .92f, .98f};
  sh.hips *= widths[v];
  sh.shoulders *= sqrtf(widths[v]);
  sh.restX *= widths[v];
  sh.face *= sqrtf(widths[v]);
  sh.chin *= heights[v];
  sh.ear = cats[v].ear;
  sh.tuft |= cats[v].tuft;
  return sh;
}
Shape figure(const Look &l) {
  auto sh = baseShape(l);
  float width = 1 + proportion(l, 0) * .067f, head = 1 + proportion(l, 1) * .045f;
  sh.hips *= width;
  sh.shoulders *= sqrtf(width);
  sh.restX *= sqrtf(width);
  sh.face *= head;
  sh.chin *= head;
  sh.hips = min(sh.hips, 157.f);
  if (l.animal == 4 || l.animal >= 11)
    sh.chin = min(sh.chin, 1.01f);
  return sh;
}
void faceTransform(const Shape &sh, float &x, float &y) {
  x = 180 + (x - 180) / sh.face;
  y = 86 + (y - 86) / sh.chin;
}
