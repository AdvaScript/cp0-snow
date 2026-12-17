#include "snow.h"
// Original 1 px sprites. Positive x is the direction of travel.
static const char *const sleigh[] = {"...........ww.................",
                                     "...........wwrrrrrr...........",
                                     "..............rRRRRr..........",
                                     ".....gg......rRRRRRRr.........",
                                     "....gGGg.....wwwwwwww.........",
                                     "....gGGg.....wppppkp..........",
                                     ".....yy.....wwppppppp.........",
                                     "...ggGGgg...wwwppPwww.........",
                                     "..gGGGGGGg..wwwwwwww..........",
                                     ".gGGGGGGGGgrrwwwwww...........",
                                     ".gGGGGGGGGgRRRwwwr...ww.......",
                                     ".gGGGGGGGGgrRRRRRRRRwwpp......",
                                     "yygGGGGGGgrrrRRRRRRr..........",
                                     "rRyyyyyyyyyrrrrrrkk....yy.....",
                                     ".rRRRRRRRRRyyyyyyyyyyyyRRy....",
                                     "..rRRRRRRRRRRRRRRRRRRRRry.....",
                                     "...rRRRRRyyRRRRRRRRRrrr.......",
                                     "....rrrrrrrrrrrrrrrrrr....y...",
                                     ".....y.............y......yy..",
                                     "..yyyyyyyyyyyyyyyyyyyyyyyyy...",
                                     NULL};
static const char *const deer[] = {
    "............t..t....t....", "............tt.t..t.t....",
    "..............tt..tt.....", "...............tttt......",
    "............bb..tt.......", ".............bbBBBBB.....",
    "..............BBBkBBb....", ".w...........bBBBBBBBBBn.",
    ".ww.........bBBBbwwwwwwn.", "..bBBBBBBBBByyybw........",
    "..BBBBBBBBBBByyw.........", "..BBBBBBBBBBBBw..........",
    "...bbbbbbbbbb............", NULL};
static void px(Frame f, int x, int y, int col) {
  if ((unsigned)x < W && (unsigned)y < H)
    f[y][x] = rgb(col);
}
static void sprite(Frame f, int x, int y, const char *const *art, int blink) {
  static const unsigned palette[128] = {
      ['w'] = 0xfff6de, ['r'] = 0xa52642, ['R'] = 0xff3944, ['p'] = 0xffbc86,
      ['P'] = 0xf17160, ['k'] = 0x23112b, ['g'] = 0x167059, ['G'] = 0x36bc7a,
      ['y'] = 0xffce4c, ['t'] = 0xf3c483, ['b'] = 0x844431, ['B'] = 0xd88248,
      ['n'] = 0xff3b36};
  for (int j = 0; art[j]; j++)
    for (int i = 0; art[j][i]; i++) {
      unsigned char c = art[j][i];
      if (c != '.')
        px(f, x + i, y + j, c == 'n' && blink ? 0xffb96a : palette[c]);
    }
}
static void flight(Frame f, double t, int top) {
  int x = (int)(t * 88) - 126, y = top + 3 + (int)round(2 * sin(t * 3));
  for (int i = 0; i < 10; i++) {
    int a = x - 3 - (i * 17 + (int)(t * 55)) % 43, b = y + 14 + (i * 7 % 9) - 4;
    int c = i % 2 ? 0xf8cd74 : 0xe2faff;
    px(f, a, b, c);
    if (((int)(t * 9) + i) % 6 == 0) {
      px(f, a - 1, b, c);
      px(f, a + 1, b, c);
      px(f, a, b - 1, c);
      px(f, a, b + 1, c);
    }
  }
  int ax = x + 23, ay = y + 11;
  for (int j = 0; j < 3; j++) {
    double cycle = t * 12 - j * 1.7;
    int dx = x + 32 + j * 31, dy = y + 1 + (int)round(1.6 * sin(cycle)) - j;
    int bx = dx + 13, by = dy + 10;
    for (int a = ax; a < bx; a++) {
      float u = (float)(a - ax) / (bx - ax);
      px(f, a, ay + roundf((by - ay) * u + 6 * u * (1 - u)), 0xda8754);
    }
    ax = bx;
    ay = by;
    for (int leg = 0; leg < 4; leg++) {
      int rear = leg < 2;
      int hip = dx + (rear ? 4 : 12) + (leg % 2);
      double theta = cycle + (leg % 2) * 1.5 + rear * 3.14;
      int stride = round(3.2 * sin(theta)) + (rear ? -2 : 2);
      int h = 4 + (int)round(1.3 * cos(theta));
      for (int i = 0; i <= h; i++) {
        int a = hip + round((double)stride * i / h);
        int color = i == h ? 0xffcf93 : leg % 2 ? 0xcc7942 : 0x945030;
        px(f, a, dy + 12 + i, color);
        px(f, a + 1, dy + 12 + i, color);
      }
    }
    sprite(f, dx, dy, deer, j == 2 && sin(t * 10) > 0);
  }
  sprite(f, x, y, sleigh, 0);
}
