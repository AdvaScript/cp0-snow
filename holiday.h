#pragma once
#include "snow.h"
static void tile(Frame f, int x, int y, int w, int h, int c) {
  for (int j = y; j < y + h; j++)
    if ((unsigned)j < H)
      for (int i = x; i < x + w; i++)
        if ((unsigned)i < W)
          f[j][i] = rgb(c);
}
static void light(Frame f, int x, int y, int c, float a) {
  if ((unsigned)x < W && (unsigned)y < H && a > 0)
    f[y][x] = mix(f[y][x], rgb(c), (int)(32 * fminf(a, 1) + .5f));
}
static void glint(Frame f, int x, int y, int c, int r) {
  tile(f, x - r, y, 2 * r + 1, 1, c);
  tile(f, x, y - r, 1, 2 * r + 1, c);
  tile(f, x, y, 1, 1, 0xffffff);
}
static void lights(Frame f, double t, int top) {
  int palette[] = {0xff4658, 0x45ffb4, 0xffcb44, 0x55baff, 0xe585ff};
  for (int i = 0; i < W; i++) {
    float u = (i % 64) / 64.f;
    int y = top + roundf(13 * u * (1 - u));
    tile(f, i, y, 1, 1, 0x1a4a43);
    if (i % 16 != 8)
      continue;
    int k = i / 16, c = palette[k % 5];
    float v = .63 + .36 * sin(2.5 * t - .75 * k);
    for (int dx = -4; dx <= 4; dx++)
      for (int dy = -4; dy <= 4; dy++)
        light(f, i + dx, y + 3 + dy, c, (17 - dx * dx - dy * dy) * .018f * v);
    tile(f, i - 1, y, 3, 2, 0x407667);
    for (int j = -1; j <= 1; j++)
      for (int h = 2; h < 6; h++)
        if (h < 5 || !j)
          light(f, i + j, y + h, c, v);
    light(f, i, y + 2, 0xffffff, v);
  }
}
static void pine(Frame f, int x, int y, double t) {
  tile(f, x - 2, y - 5, 5, 6, 0x904726);
  tile(f, x - 7, y, 15, 1, 0xc4f3ff);
  for (int n = 2; n >= 0; n--) {
    for (int j = 0; j < 9; j++) {
      int r = (j * 3) / 4 + n, yy = y - 23 + n * 6 + j;
      tile(f, x - r, yy, 2 * r + 1, 1, 0x073534);
      tile(f, x - r + 1, yy, 2 * r - 1, 1, n == 0 ? 0x1caa71 : 0x118059);
      tile(f, x - r + 1, yy, r, 1, 0x37ca87);
      if (j == 8)
        for (int k = -r; k <= r; k++)
          tile(f, x + k, yy - (abs(k) % 4 == 0), 1, 1, 0xccfaff);
    }
  }
  int colors[] = {0xff3656, 0xffc433, 0x66ceff};
  for (int n = 0; n < 6; n++)
    tile(f, x + (n % 2 ? 1 : -1) * (n / 2 + 2), y - 19 + 2 * n + (n / 2) * 2, 2,
         2, colors[n % 3]);
  glint(f, x, y - 24, 0xffc629, 2 + (sin(t * 4) > 0));
}
static void peek(Frame f, int x, int y, double t) {
  tile(f, x + 2, y + 14, 14, 9, 0x92c5dc);
  tile(f, x + 4, y + 11, 11, 14, 0xf6fbff);
  tile(f, x + 3, y + 2, 11, 10, 0xc0e5fc);
  tile(f, x + 5, y, 8, 13, 0xedfeff);
  tile(f, x + 3, y + 4, 9, 6, 0xffffff);
  tile(f, x + 4, y + 5, 2, 1 + (sin(t * 5) < .97), 0x0b2135);
  tile(f, x + 10, y + 5, 2, 2, 0x0b2135);
  tile(f, x, y + 8, 7, 1, 0xfa9324);
  tile(f, x + 4, y + 7, 3, 1, 0xffb94b);
  tile(f, x + 2, y + 12, 14, 3, 0xf12742);
  tile(f, x + 5, y + 14, 3, 6, 0xb51e3d);
  tile(f, x + 10, y + 17, 2, 2, 0x102437);
  tile(f, x + 10, y + 21, 2, 2, 0x102437);
  tile(f, x + 1, y, 16, 2, 0x4680ab);
  tile(f, x + 5, y - 6, 9, 6, 0x224767);
  tile(f, x + 5, y - 2, 9, 2, 0xe32145);
}
static void scenery(Frame f, double t) {
  if (opt[LIGHTS])
    lights(f, t, 20);
  if (opt[TREE])
    pine(f, 10, 135, t);
  double u = fmod(t + 2, 26);
  if (opt[MAN] && u < 6)
    peek(f, W - round(18 * fmin(1, fmin(u, 6 - u))), 44 + sin(t * 4), t);
}
// Draw in a 32 by 32 grid with a separate ribbon and lid.
static void gift(Frame f, int x, int y, int size, int lift) {
#define B(a, b, w, h, c)                                                       \
  tile(f, x + (a) * size / 32, y + (b) * size / 32,                            \
       ((a) + (w)) * size / 32 - (a) * size / 32,                              \
       ((b) + (h)) * size / 32 - (b) * size / 32, c)
  B(3, 13, 26, 18, 0x6f1539);
  B(4, 14, 24, 15, 0xe62a43);
  B(4, 15, 3, 13, 0xff5361);
  B(24, 14, 4, 15, 0xbe1744);
  B(4, 14, 24, 2, 0x931638);
  B(13, 14, 6, 16, 0xeb8617);
  B(14, 14, 4, 15, 0xffd251);
  B(14, 16, 1, 13, 0xfff4a8);
  B(7, 19, 3, 1, 0xffb6a5);
  B(8, 18, 1, 3, 0xffb6a5);
  B(22, 23, 3, 1, 0xffb6a5);
  B(23, 22, 1, 3, 0xffb6a5);
  if (lift) {
    B(5, 12, 22, 2, 0xffcf42);
    B(9, 11, 14, 2, 0xfff6a5);
  }
  y -= lift;
  B(1, 8, 30, 6, 0x8c1531);
  B(2, 8, 28, 5, 0xff474b);
  B(2, 8, 28, 1, 0xff9e85);
  B(26, 9, 4, 4, 0xd31642);
  B(13, 8, 6, 5, 0xffb71d);
  B(14, 8, 3, 5, 0xffe275);
  for (int i = 0; i < 2; i++) {
    int a = i ? 17 : 5;
    B(a, 3, 10, 5, 0xe78410);
    B(a + 2, 1, 6, 2, 0xffde54);
    B(a + 1, 2, 8, 2, 0xffc739);
    B(a + 2, 4, 6, 2, 0x841e34);
    B(a + 3, 3, 3, 1, 0xfa8824);
    B(a, 4, 2, 2, 0xffef91);
    B(a + 1, 6, 9, 1, 0xffd324);
  }
  B(13, 5, 6, 4, 0xe9820d);
  B(14, 4, 4, 4, 0xffcf40);
  B(14, 4, 3, 1, 0xfffaa7);
#undef B
}
static int number(const char *path) {
  FILE *fp = fopen(path, "re");
  if (!fp)
    return -1;
  int v = -1;
  if (fscanf(fp, "%d", &v) != 1)
    v = -1;
  fclose(fp);
  return v;
}
#define GAUGE "/sys/class/power_supply/bq27220-0/"
static void candy(Frame f, double t, int percent, int left, int top) {
  if (percent < 0 || percent > 100)
    return;
  float turn = fmod(t * 18, 12);
  for (int j = 0; j < 16; j++) {
    int m = (j == 0 || j == 15) ? 3 : (j == 1 || j == 14);
    static const float angle[16] = {-1.21538f, -0.94843f, -0.75804f, -0.59741f,
                                    -0.45282f, -0.31782f, -0.18862f, -0.06254f,
                                    0.06254f,  0.18862f,  0.31782f,  0.45282f,
                                    0.59741f,  0.75804f,  0.94843f,  1.21538f};
    float offset = turn + 12 + 4.65f * angle[j];
    for (int i = m; i < 36 - m; i++) {
      float u = fmodf(i + offset, 12);
      float a = fminf(1, fmaxf(0, 2.9f - fabsf(u - 6)));
      Pixel base = mix(rgb(0xffffff), rgb(0xe91139), (int)(32 * a));
      if (j == 2 || j == 3)
        base = mix(base, rgb(0xffffff), 9);
      if (j > 12)
        base = mix(base, rgb(0x481638), 3 * (j - 12));
      f[top + j][left + i] = base;
    }
  }
  // Dark pixel numerals with white keyline remain readable over moving stripes.
  static const unsigned char glyphs[][7] = {
      {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},
      {14, 17, 1, 2, 4, 8, 31},     {30, 1, 1, 14, 1, 1, 30},
      {2, 6, 10, 18, 31, 2, 2},     {31, 16, 16, 30, 1, 1, 30},
      {6, 8, 16, 30, 17, 17, 14},   {31, 1, 2, 4, 8, 8, 8},
      {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 2, 12},
      {25, 25, 2, 4, 8, 19, 19}};
  char s[8];
  int n = snprintf(s, sizeof s, "%d%%", percent);
  int start = left + (36 - (n * 7 - 1)) / 2;
  for (int h = 1; h >= 0; h--)
    for (int i = 0; i < n; i++)
      for (int j = 0; j < 7; j++)
        for (int k = 0; k < 5; k++) {
          int v = s[i] == '%' ? 10 : s[i] - '0';
          if (glyphs[v][j] & (16 >> k))
            tile(f, start + 7 * i + k - h, top + 4 + j - h, 2 + 2 * h,
                 1 + 2 * h, h ? 0xffffff : 0x141528);
        }
}
static void surge(Frame f, double t) {
  if (t < 0 || t >= 2.1)
    return;
  float fade = fmin(1, fmin(t * 9, (2.1 - t) * 2.6));
  for (int y = 20; y < H; y++) {
    float a = 1 - abs(y - 85) / 90.f;
    float crest = 5 + sin(t * 7 + y * .058) * 6 + (12 + 27 * sin(t * 2.2)) * a;
    for (int x = 0; x < 67; x++) {
      float d = x - crest;
      light(f, 319 - x, y, 0x1767ff, fade * a * fmaxf(0, .8f - .031f * d));
      light(f, 319 - x, y, 0x2cefff, fade * fmaxf(0, 1 - fabsf(d) * .16f));
      light(f, 319 - x, y, 0xf2ffff, fade * fmaxf(0, 1 - fabsf(d) * .7f));
      light(f, 319 - x, y, 0x6bfffb,
            fade * .55f *
                fmaxf(0, 1 - fabs(d - 8 - 5 * sin(.072 * y - t * 8)) * .34f));
    }
  }
  for (int i = 0; i < 22; i++) {
    float u = fmod(t * 1.15 + i * .618, 1.);
    int x = 319 - (int)(u * 22 + (18 + i % 33) * sin(u * 3.14));
    int y = 20 + (1 - u) * (32 + (i * 37) % 114);
    for (int j = 0; j < 6; j++)
      light(f, x, y + j, 0x85f8ff, fade * (6 - j) / 7);
    light(f, x, y, 0xffffff, fade);
  }
  for (int j = 0; j < 27; j++) {
    int l = j < 15 ? 11 - j * 3 / 4 : 8 - (j - 15) / 3;
    int r = j < 11 ? 19 - j / 2 : 20 - (j - 11);
    for (int i = l; i <= r; i++)
      light(f, 282 + i, 71 + j, 0xf2ffff, fade);
  }
}
