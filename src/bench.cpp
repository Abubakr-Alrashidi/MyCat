// Offline synthetic timing probe. It never registers raw input, starts a study
// session or reads the user's saved settings. Run outside a debugger on a quiet desktop.
#include "MyCat.cpp"
#include <chrono>
double cpuMs() {
  FILETIME creation, exitTime, kernel, user;
  GetProcessTimes(GetCurrentProcess(), &creation, &exitTime, &kernel, &user);
  auto ticks = [](FILETIME v) { return ((T)v.dwHighDateTime << 32) + v.dwLowDateTime; };
  return (ticks(kernel) + ticks(user)) * .0001;
}
int main() {
  GdiplusStartupInput input;
  ULONG_PTR token;
  GdiplusStartup(&token, &input, nullptr);
  using Clock = std::chrono::steady_clock;
  puts("pet,px,scene,mode,mean_ms,p95_ms,cpu_ms_per_frame");
  struct Case {
    int pet, px, scene;
    bool moving;
  };
  for (auto sample : {Case{10, 180, 3, true}, Case{10, 180, 3, false}, Case{0, 300, 0, true},
                      Case{0, 300, 3, true}, Case{11, 300, 3, true}, Case{8, 300, 2, true}}) {
    if (sample.pet >= petCount())
      continue;
    s.size = sample.px;
    species(sample.pet);
    s.l.suit = sample.pet == 8 ? 15 : 0;
    extra.backdrop = sample.scene;
    motion = Motion{};
    until[0] = until[1] = 0;
    double cpu = 0, total = 0;
    constexpr int count = 240;
    double costs[count];
    for (int j = -30; j < count; j++) {
      if (!j)
        cpu = cpuMs();
      auto t = Clock::now();
      T now = 5000 + j * 1000 / 60;
      Frame f = {};
      if (sample.moving) {
        int keys[] = {35, 31, 99, 38, 53, 46, 1, 91, 55, 98, 32, 49};
        if (j % 7 == 0) {
          key = keys[((j + 84) / 7) % 12];
          int hand = handFor(key);
          stroke[hand] = key;
          until[hand] = now + strikeMs;
          motion.tap(hand ? 1 : -1);
        }
        f.key = now < until[0] ? stroke[0] : 0;
        f.second = now < until[1] ? stroke[1] : 0;
      } else
        f.sleep = true;
      motion.update(f, now, sample.moving, !sample.moving, false);
      f.phase = now;
      surface.paintFrame(f);
      if (j >= 0) {
        costs[j] = std::chrono::duration<double, std::milli>(Clock::now() - t).count();
        total += costs[j];
      }
    }
    double usage = (cpuMs() - cpu) / count;
    sort(costs, costs + count);
    printf("%d,%d,%d,%s,%.3f,%.3f,%.3f\n", sample.pet, sample.px, sample.scene,
           sample.moving ? "typing" : "sleep", total / count, costs[int(.95 * count)], usage);
    fflush(stdout);
    portraits.release();
  }
  delete board;
  GdiplusShutdown(token);
}
