#pragma once
#include "holiday.h"
#include <glob.h>
#include <linux/input.h>
#include <pthread.h>
#include <stdatomic.h>
static atomic_int level = -1, plugged = -1;
static int begins(const char *path, const char *prefix) {
  char b[40] = {0};
  int fd = open(path, O_RDONLY | O_CLOEXEC);
  if (fd < 0)
    return 0;
  int n = read(fd, b, sizeof b - 1);
  close(fd);
  return n > 0 && !strncmp(b, prefix, strlen(prefix));
}
// Only observe sysfs. Battery I/O must never stall the display thread.
static void *powerMonitor(void *unused) {
  (void)unused;
  pthread_setname_np(pthread_self(), "snow-power");
  glob_t usb = {0};
  glob("/sys/class/udc/*/state", 0, NULL, &usb);
  int absent = 0;
  for (;;) {
    int pct = number(GAUGE "capacity");
    int powered = begins(GAUGE "status", "Charging");
    if (pct >= 0 && pct <= 100)
      level = pct;
    else
      level = -1;
    for (size_t i = 0; i < usb.gl_pathc; i++) {
      const char *path = usb.gl_pathv[i];
      if (begins(path, "configured") || begins(path, "suspended") ||
          begins(path, "addressed"))
        powered = 1;
    }
    if (powered) {
      plugged = 1;
      absent = 0;
    } else if (++absent >= 2) {
      plugged = 0;
      absent = 2;
    }
    usleep(400000);
  }
  return NULL;
}
static double waveStart = -10, pending = -100;
static void updateWire(double now) {
  static int previous = -1;
  int current = plugged;
  if (previous == 0 && current == 1)
    pending = now;
  if (!current)
    pending = waveStart = -100;
  previous = current;
}
static void powerEffects(Frame f, double now) {
  int p = level;
  if (plugged != 1)
    return;
  if (now - pending < 30) {
    waveStart = now;
    pending = -100;
  }
  if (opt[CANDY] && p >= 3 && p <= 100)
    candy(f, phase * (p == 100 ? .55 : 1), p, 279, 2);
  if (opt[WAVE])
    surge(f, now - waveStart);
}
typedef struct {
  int x, y, size;
} Slot;
// Match four successive awning colors in APPLaunch 0.6.111. No image files
// or app positions are modified. Unknown themes keep their original artwork.
static Slot findStore(Frame f) {
  for (int y = 51; y <= 76; y += 2)
    for (int x = 0; x < W - 29; x++) {
      if (f[y][x] != 0xf993)
        continue;
      for (int step = 10; step <= 16; step++) {
        if (x + step * 3 >= W)
          break;
        int blue = f[y][x + step], gold = f[y][x + step * 2],
            green = f[y][x + step * 3];
        if ((blue & 31) < 26 || (blue >> 11) > 6 || (gold >> 11) < 22 ||
            (gold & 31) > 4 || (green >> 11) > 9 || ((green >> 5) & 63) < 30 ||
            (green & 31) > 16)
          continue;
        int cx = x + (step * 3) / 2;
        if (abs(cx - 160) < 6 && y < 57)
          return (Slot){160, 79, 76};
        if (y >= 64 && abs(cx - 61) < 6)
          return (Slot){61, 89, 60};
        if (y >= 64 && abs(cx - 259) < 6)
          return (Slot){259, 89, 60};
        int size = 60 + (66 - y) * 16 / 15;
        if (size < 58)
          size = 58;
        if (size > 76)
          size = 76;
        return (Slot){cx + 1, y + size * 39 / 100, size};
      }
    }
  return (Slot){0, 0, 0};
}
// Only query Enter's current state while Store is focused.
static int enterDown(int focus) {
  static int fd = -1;
  if (!focus) {
    if (fd >= 0)
      close(fd);
    fd = -1;
    return 0;
  }
  if (fd < 0)
    fd = open("/dev/input/cardputer-zero-internal",
              O_RDONLY | O_CLOEXEC | O_NONBLOCK);
  unsigned char state[KEY_MAX / 8 + 1] = {0};
  return fd >= 0 && ioctl(fd, EVIOCGKEY(sizeof state), state) >= 0 &&
         (state[KEY_ENTER / 8] & (1 << (KEY_ENTER % 8)));
}
static void present(Frame f, Slot s) {
  static int selected;
  static double start;
  int center = s.size && s.x == 160 && opt[GIFT];
  int down = enterDown(center && opt[BOUNCE]);
  if (center && !selected)
    start = phase;
  selected = center;
  if (!opt[GIFT] || !s.size)
    return;
  int half = s.size / 2;
  tile(f, s.x - half, s.y - half, s.size, s.size, 0);
  double dt = phase - start;
  int bounce = 0, lift = 0;
  if (center && opt[BOUNCE]) {
    if (dt < .46)
      bounce = round(6 * fabs(sin(dt * 12)) * exp(-dt * 3));
    if (dt > .38 && dt < .9)
      lift = round(6 * sin((dt - .38) * 6));
    if (down)
      lift = 10;
  }
  gift(f, s.x - half + 3, s.y - half + 4 - bounce, s.size - 6, lift);
  if (lift > 2) {
    glint(f, s.x - 18, s.y - 10, 0xffdf71, 2);
    glint(f, s.x + 14, s.y - 9, 0xfff5bc, 1);
  }
}
