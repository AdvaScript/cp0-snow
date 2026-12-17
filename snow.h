#pragma once
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#define W 320
#define H 170
typedef uint16_t Pixel;
typedef Pixel Frame[H][W];
static int compatible(int fd) {
  struct fb_var_screeninfo v;
  struct fb_fix_screeninfo f;
  return !ioctl(fd, FBIOGET_VSCREENINFO, &v) &&
         !ioctl(fd, FBIOGET_FSCREENINFO, &f) && v.xres == W && v.yres == H &&
         !v.xoffset && !v.yoffset && v.bits_per_pixel == 16 &&
         v.red.offset == 11 && v.green.offset == 5 && !v.blue.offset &&
         f.line_length == 640;
}
static double seconds(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}
enum {
  ON,
  COUNT,
  SPEED,
  SIZE,
  ALPHA,
  TINT,
  STYLE,
  WIND,
  SWAY,
  SHIFT,
  GLIDE,
  DEPTH,
  GUARD,
  FPS,
  AUTO,
  SANTA,
  LOW,
  HIGH,
  LANG,
  GIFT,
  LIGHTS,
  TREE,
  MAN,
  CANDY,
  WAVE,
  BOUNCE,
  N
};
static const struct {
  const char *label;
  int min, max, step, init;
} spec[N] = {{"Active now", 0, 1, 1, 1},      {"Flakes", 8, 160, 4, 52},
             {"Fall speed", 4, 88, 2, 22},    {"Size", 1, 5, 1, 2},
             {"Opacity", 10, 100, 5, 70},     {"Color", 0, 6, 1, 0},
             {"Shape", 0, 2, 1, 0},           {"Wind", -60, 60, 3, 0},
             {"Sway", 0, 24, 1, 6},           {"Scroll", 0, 320, 8, 96},
             {"Glide", 80, 600, 20, 240},     {"Depth", 0, 100, 5, 65},
             {"Dim on icons", 0, 100, 5, 65}, {"Frame rate", 10, 50, 2, 30},
             {"Autostart", 0, 1, 1, 1},       {"Santa", 0, 1, 1, 1},
             {"Min. pause", 5, 600, 5, 45},   {"Max. pause", 5, 600, 5, 120},
             {"Language", 0, 1, 1, 0},        {"Store gift", 0, 1, 1, 1},
             {"Fairy lights", 0, 1, 1, 1},    {"Tree", 0, 1, 1, 1},
             {"Snowman", 0, 1, 1, 1},         {"Candy battery", 0, 1, 1, 1},
             {"Power wave", 0, 1, 1, 1},      {"Gift motion", 0, 1, 1, 1}};
static int opt[N];
static void defaults(void) {
  for (int i = 0; i < N; i++)
    opt[i] = spec[i].init;
}
static char cfg[4096], boot[37];
static void load(void) {
  defaults();
  FILE *b = fopen("/proc/sys/kernel/random/boot_id", "re");
  if (b) {
    if (!fgets(boot, sizeof boot, b))
      boot[0] = 0;
    fclose(b);
  }
  snprintf(cfg, sizeof cfg, "%s/.cp0-snow", getenv("HOME") ?: "/nonexistent");
  FILE *f = fopen(cfg, "re");
  if (!f)
    return;
  int v[N], i;
  for (i = 0; i < GIFT; i++)
    if (fscanf(f, "%d", v + i) != 1 || v[i] < spec[i].min || v[i] > spec[i].max)
      break;
  if (i == AUTO) {
    memcpy(opt, v, AUTO * sizeof(int));
    opt[AUTO] = opt[ON];
  }
  if (i == GIFT && v[LOW] <= v[HIGH]) {
    memcpy(opt, v, GIFT * sizeof(int));
    char saved[37] = {0};
    if (fscanf(f, "%36s", saved) != 1 || strcmp(saved, boot))
      opt[ON] = opt[AUTO];
    for (i = GIFT; i < N; i++) {
      int value;
      if (fscanf(f, "%d", &value) != 1 || value < 0 || value > 1)
        break;
      opt[i] = value;
    }
  }
  fclose(f);
}
static Pixel rgb(unsigned hex) {
  return ((hex >> 8) & 0xf800) | ((hex >> 5) & 2016) | ((hex >> 3) & 31);
}
static Pixel mix(Pixel a, Pixel b, int w) {
  unsigned x = (a | ((unsigned)a << 16)) & 0x07e0f81fU,
           y = (b | ((unsigned)b << 16)) & 0x07e0f81fU;
  unsigned z = (x + (((y - x) * (unsigned)w) >> 5)) & 0x07e0f81fU;
  return z | (z >> 16);
}
static const int colors[] = {0xd9f5ff, 0xffffff, 0x83ccff, 0x79ffda,
                             0xd1b8ff, 0xffb8d6, 0xffdf86};
static float random01(void) {
  static unsigned seed = 92741;
  seed ^= seed << 13;
  seed ^= seed >> 17;
  seed ^= seed << 5;
  return (seed & 65535) / 65536.f;
}
typedef struct {
  float x, y, z, phase;
} Flake;
static Flake field[160 * 8];
static double last, phase, remaining;
static int ready;
static void scroll(int sign) { remaining += sign * opt[SHIFT]; }
static void dot(Frame f, int x, int y, Pixel c, int a, int lo, int hi) {
  if ((unsigned)x >= W || y < lo || y >= hi)
    return;
  Pixel p = f[y][x];
  if (p > 0x2104 || (p & 2016) > 256 || (p & 31) > 5)
    a = a * (100 - opt[GUARD]) / 100;
  if (a > 0)
    f[y][x] = mix(p, c, a);
}
// Eight screen widths of continuous snowfall. Every layer advances off screen
// too.
static void draw(Frame f, double now, int lo, int hi) {
  if (!ready) {
    for (int j = 0; j < 8; j++)
      for (int i = 0; i < 160; i++)
        field[160 * j + i] = (Flake){(j + random01()) * W, random01() * H,
                                     random01(), random01() * 6.283f};
    ready = 1;
    last = now;
  }
  double dt = fmin(now - last, .25);
  last = now;
  phase += dt;
  float move = remaining * (1 - exp(-dt * 3400 / opt[GLIDE]));
  remaining -= move;
  if (!opt[ON])
    return;
  Pixel c = rgb(colors[opt[TINT]]);
  for (int j = 0; j < 8; j++)
    for (int i = 0; i < opt[COUNT]; i++) {
      Flake *p = &field[160 * j + i];
      float z = 1 + (p->z - .5f) * .012f * opt[DEPTH];
      p->x += (move + dt * opt[WIND]) * z;
      if (p->x < 0)
        p->x += W * 8;
      if (p->x >= W * 8)
        p->x -= W * 8;
      p->y += dt * opt[SPEED] * z;
      if (p->y >= H)
        p->y -= H;
      float xx = p->x - 3 * W;
      if (xx < -30 || xx > W + 30)
        continue;
      xx += opt[SWAY] * sinf(phase * (.8 + .5 * p->z) + p->phase);
      int x = floorf(xx), y = p->y;
      int a = roundf(.32f * opt[ALPHA] * fminf(1, z * .88f));
      int r = roundf((opt[SIZE] - 1) * p->z);
      int style = opt[STYLE];
      float u = xx - x, v = p->y - y;
      for (int b = 0; b <= 1; b++)
        for (int k = 0; k <= 1; k++) {
          float weight = (b ? v : 1 - v) * (k ? u : 1 - u);
          dot(f, x + k, y + b, c, roundf(a * sqrtf(weight)), lo, hi);
        }
      if (style == 1 || (!style && i % 6 == 0)) {
        for (int k = 1; k <= r + 1; k++) {
          int l = a * (r + 2 - k) / (r + 2);
          dot(f, x + k, y, c, l, lo, hi);
          dot(f, x - k, y, c, l, lo, hi);
          dot(f, x, y + k, c, l, lo, hi);
          dot(f, x, y - k, c, l, lo, hi);
        }
      } else if (r)
        for (int b = 1 - r; b <= r; b++)
          for (int k = 1 - r; k <= r; k++) {
            float d = hypotf(k - u, b - v);
            if (d > 0.7 && d < r + .65)
              dot(f, x + k, y + b, c, a * (1 - d / (r + .65)), lo, hi);
          }
    }
}
