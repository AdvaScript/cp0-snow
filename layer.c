#include "effects.h"
#include "santa.h"
#include "snow.h"
#include <sys/random.h>
static double due = -1;
static int oldMin, oldMax;
static void santa(Frame f) {
  if (!opt[SANTA]) {
    due = -1;
    return;
  }
  if (due < 0 || phase - due > 5.6 || oldMin != opt[LOW] ||
      oldMax != opt[HIGH]) {
    oldMin = opt[LOW];
    oldMax = opt[HIGH];
    unsigned r;
    if (getrandom(&r, sizeof r, GRND_NONBLOCK) != sizeof r)
      r = (unsigned)(seconds() * 1000000);
    due = phase + oldMin + r % ((unsigned)(oldMax - oldMin) + 1);
  }
  if (phase >= due)
    flight(f, phase - due, 22);
}
#include <poll.h>
#include <pthread.h>
#include <stdatomic.h>
#include <sys/eventfd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
static int enabled, lcd = -1, bell, owner;
static Frame clean, out, check;
static Pixel (*shadow)[W], (*live)[W];
static pthread_mutex_t guard = PTHREAD_MUTEX_INITIALIZER;
static atomic_int direct;
static atomic_int started;
__attribute__((constructor)) static void init(void) {
  char path[1024] = {0};
  readlink("/proc/self/exe", path, sizeof path - 1);
  enabled = !strcmp(path, "/usr/share/APPLaunch/bin/M5CardputerZero-APPLaunch");
  if (enabled) {
    unsetenv("LD_PRELOAD");
    owner = getpid();
  }
}
// Both the grey track and the gold knob must be present on the home carousel.
static int position(Frame f) {
  int sum = 0, n = 0, g = 0;
  for (int x = 80; x < 240; x++) {
    Pixel p = f[160][x];
    if (p == 0x2104)
      g++;
    if ((p >> 11) >= 28 && ((p >> 5) & 63) >= 45 && (p & 31) < 13) {
      sum += x;
      n++;
    }
  }
  if (g < 130 || n < 4 || n > 12 || f[87][7] != 0x8410)
    return -1;
  // Modal loading pill overlaps the centre card while a child owns the LCD.
  int blue = 0;
  for (int x = 72; x < 248; x++) {
    Pixel p = f[69][x];
    if ((p & 31) >= (p >> 11) + 4)
      blue++;
  }
  return blue > 130 ? -1 : sum / n;
}
// Both stock unlock hints begin with the same gold "Press" glyphs.
static int lockHint(Frame f) {
  int gold = 0;
  for (int y = 5; y <= 14; y++)
    for (int x = 5; x < 46; x++) {
      Pixel p = f[y][x];
      gold += (p >> 11) >= 12 && ((p >> 5) & 63) >= 19 && (p & 31) < 4;
    }
  return gold > 90 && f[5][7] && f[14][7] && f[10][17] && !f[10][15];
}
static int awake(void) {
  char s[8] = {0};
  int fd =
      open("/sys/class/backlight/backlight/brightness", O_RDONLY | O_CLOEXEC);
  if (fd < 0)
    return 1;
  int n = read(fd, s, 7);
  close(fd);
  return n <= 0 || atoi(s) > 0;
}
static void *animate(void *arg) {
  (void)arg;
  pthread_setname_np(pthread_self(), "snow-render");
  load();
  Slot store = {0};
  pthread_t power;
  if (!pthread_create(&power, NULL, powerMonitor, NULL))
    pthread_detach(power);
  int prev = -1, lit = 1, active = 0, dirty = 0, ours = 0;
  double next = 0, test = 0;
  for (;;) {
    double now = seconds();
    int wait = direct ? 250 : 10;
    if (active && lit && opt[ON] && (active == 1 || plugged == 1))
      wait = fmin(wait, fmax(0, ceil((next - now) * 1000)));
    struct pollfd p = {bell, POLLIN, 0};
    if (poll(&p, 1, wait) > 0) {
      uint64_t v;
      read(bell, &v, sizeof v);
    }
    now = seconds();
    updateWire(now);
    if (now >= test) {
      int before = lit;
      lit = awake();
      test = now + .25;
      if (lit && !before)
        last = now;
    }
    pthread_mutex_lock(&guard);
    int changed = memcmp(shadow, clean, sizeof clean) != 0;
    if (changed)
      memcpy(check, shadow, sizeof check);
    pthread_mutex_unlock(&guard);
    if (changed) {
      if (!direct) {
        usleep(750);
        if (memcmp(check, shadow, sizeof check))
          continue;
      }
      memcpy(clean, check, sizeof clean);
      dirty = 1;
      int pos = position(clean);
      if (pos >= 0 && prev >= 0 && pos != prev) {
        int d = pos - prev;
        scroll((abs(d) > 80) ? (d > 0 ? 1 : -1) : (d > 0 ? -1 : 1));
      }
      if (pos >= 0 && prev < 0) {
        load();
        last = now;
        remaining = 0;
      }
      store = pos >= 0 && opt[GIFT] ? findStore(clean) : (Slot){0};
      if (pos < 0)
        enterDown(0);
      prev = pos;
      active = pos >= 0 ? 1 : (lockHint(clean) ? 2 : 0);
    }
    if (!dirty && (!active || !lit || !opt[ON] || now < next))
      continue;
    if (!dirty && ours && memcmp(live, out, sizeof out)) {
      active = ours = 0;
      prev = -1;
      continue;
    }
    memcpy(out, clean, sizeof out);
    if (active && lit && opt[ON]) {
      if (active == 1) {
        present(out, store);
        draw(out, now, 21, 137);
        scenery(out, phase);
        santa(out);
      }
      powerEffects(out, now);
    }
    next = now + 1. / opt[FPS];
    ssize_t n;
    do
      n = syscall(SYS_pwrite64, lcd, out, sizeof out, 0);
    while (n < 0 && errno == EINTR);
    if (n != sizeof out)
      memcpy(live, out, sizeof out);
    ours = 1;
    dirty = 0;
  }
  return NULL;
}
void *mmap(void *a, size_t n, int prot, int flags, int fd, off_t off) {
  void *real = (void *)syscall(SYS_mmap, a, n, prot, flags, fd, off);
  if (!enabled || fd < 0 || off || real == MAP_FAILED || n < sizeof(Frame) ||
      n > 1048576 || !(flags & MAP_SHARED) || !(prot & PROT_WRITE) || started ||
      getpid() != owner)
    return real;
  struct stat s, t;
  if (fstat(fd, &s) || !S_ISCHR(s.st_mode) || stat("/dev/fb_lcd", &t) ||
      s.st_rdev != t.st_rdev || !compatible(fd))
    return real;
  void *buf = (void *)syscall(SYS_mmap, NULL, n, prot,
                              MAP_ANONYMOUS | MAP_SHARED, -1, 0);
  if (buf == MAP_FAILED)
    return real;
  bell = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
  if (bell < 0) {
    munmap(buf, n);
    return real;
  }
  memcpy(buf, real, sizeof clean);
  memcpy(clean, real, sizeof clean);
  shadow = buf;
  live = real;
  lcd = fd;
  pthread_t thread;
  if (pthread_create(&thread, NULL, animate, NULL)) {
    close(bell);
    munmap(buf, n);
    return real;
  }
  pthread_detach(thread);
  started = 1;
  return buf;
}
ssize_t pwrite(int fd, const void *buf, size_t n, off_t off) {
  if (!started || fd != lcd || getpid() != owner || off < 0 ||
      (size_t)off > sizeof(Frame) || n > sizeof(Frame) - off)
    return syscall(SYS_pwrite64, fd, buf, n, off);
  if (n == sizeof(Frame))
    direct = 1;
  pthread_mutex_lock(&guard);
  memcpy((char *)shadow + off, buf, n);
  pthread_mutex_unlock(&guard);
  uint64_t v = 1;
  (void)write(bell, &v, sizeof v);
  return n;
}
