#include "font.h"
#include "holiday.h"
#include "link.h"
#include "santa.h"
#include "snow.h"
#include <linux/input.h>
#include <poll.h>
#include <signal.h>
static Frame screen;
static int focus, preset, fail;
static const char *names[] = {"Ice",   "White", "Sky", "Mint",
                              "Lilac", "Rose",  "Gold"};
static const char *styles[] = {"Mixed", "Stars", "Dots"};
static const char *presets[] = {"Soft", "Quiet", "Storm", "Night", "Custom"};
static void apply(int n) {
  for (int i = COUNT; i <= FPS; i++)
    opt[i] = spec[i].init;
  preset = n;
  if (n == 1) {
    opt[COUNT] = 32;
    opt[SPEED] = 14;
    opt[ALPHA] = 55;
    opt[FPS] = 20;
  }
  if (n == 2) {
    opt[COUNT] = 108;
    opt[SPEED] = 52;
    opt[WIND] = -21;
    opt[SHIFT] = 160;
    opt[SWAY] = 9;
  }
  if (n == 3) {
    opt[STYLE] = 1;
    opt[TINT] = 4;
    opt[SIZE] = 3;
    opt[COUNT] = 40;
    opt[SPEED] = 16;
  }
}
static void box(int x, int y, int w, int h, int col) {
  for (int i = y; i < y + h; i++)
    for (int j = x; j < x + w; j++)
      screen[i][j] = rgb(col);
}
static unsigned glyph(const char **ptr) {
  const unsigned char *p = (const unsigned char *)*ptr;
  unsigned code = *p++;
  if (code >= 192 && code < 224 && (*p & 192) == 128)
    code = (code & 31) * 64 + (*p++ & 63);
  *ptr = (const char *)p;
  if (code >= 32 && code <= 126)
    return code - 32;
  for (unsigned i = 95; i < sizeof codes / sizeof codes[0]; i++)
    if (codes[i] == code)
      return i;
  return '?' - 32;
}
static void label(int x, int y, const char *s, int col, int big, int right) {
  const unsigned char (*font)[321] = big ? bold : small;
  if (right)
    for (const char *p = s; *p;)
      x -= font[glyph(&p)][0];
  while (*s) {
    const unsigned char *a = font[glyph(&s)];
    for (int i = 0; i < 20 && y + i < H; i++)
      for (int j = 0; j < 16 && x + j < W; j++)
        if (x + j >= 0 && a[1 + i * 16 + j])
          screen[y + i][x + j] =
              mix(screen[y + i][x + j], rgb(col), (a[1 + i * 16 + j] + 4) / 8);
    x += a[0];
  }
}
static const int order[] = {LANG, AUTO,  ON,    -2,    SANTA, LOW,   HIGH,
                            -1,   COUNT, SPEED, SIZE,  ALPHA, TINT,  STYLE,
                            WIND, SWAY,  SHIFT, GLIDE, DEPTH, GUARD, FPS};
static const int holiday[] = {GIFT, BOUNCE, LIGHTS, TREE, MAN, CANDY, WAVE};
static int decor, previous, preview, battery = -1;
static double previewStart;
static int rows(void) {
  return decor ? sizeof holiday / sizeof(int) : sizeof order / sizeof(int);
}
static int item(int i) { return decor ? holiday[i] : order[i]; }
static void switchMenu(void) {
  if (decor) {
    focus = previous;
    decor = 0;
  } else {
    previous = focus;
    focus = 0;
    decor = 1;
  }
}
static const char *uk[N] = {
    "Ефект зараз",  "Сніжинки",  "Швидкість",  "Розмір",         "Непрозорість",
    "Колір",        "Форма",     "Вітер",      "Коливання",      "Зсув",
    "Ковзання",     "Глибина",   "На іконках", "Частота кадрів", "Автозапуск",
    "Санта",        "Пауза від", "Пауза до",   "Мова",           "Подарунок",
    "Гірлянда",     "Ялинка",    "Сніговик",   "Батарея",        "Хвиля заряду",
    "Рух подарунка"};
static const char *uaColors[] = {"Крига", "Білий",   "Небо",  "М'ята",
                                 "Бузок", "Рожевий", "Золото"};
static const char *uaStyles[] = {"Суміш", "Зірки", "Цятки"};
static const char *uaPresets[] = {"Легкий", "Тихий", "Завірюха", "Ніч",
                                  "Власний"};
static void checkbox(int x, int y, int checked) {
  box(x, y, 15, 15, 0x86e7ff);
  box(x + 2, y + 2, 11, 11, 0x123054);
  if (checked) {
    for (int i = 0; i < 4; i++)
      box(x + 2 + i, y + 6 + i, 2, 2, 0x95ffcf);
    for (int i = 0; i < 7; i++)
      box(x + 5 + i, y + 9 - i, 2, 2, 0x95ffcf);
  }
}
enum {
  EDIT,
  MANAGE,
  CONFIRM,
  ERROR_REMOVE,
  BUSY,
  REBOOT,
  SETUP,
  LINK,
  LINKFAIL
};
static int dialog, choice;
static void actions(int ua) {
  if (dialog >= SETUP) {
    box(0, 0, W, H, 0x091321);
    box(0, 0, W, 36, 0x102842);
    label(12, 8, ua ? "Підключити Сніг?" : "Enable Snow?", 0xffffff, 1, 0);
    if (dialog == LINKFAIL) {
      label(12, 56, ua ? "Помилка підключення" : "Could not enable Snow",
            0xffaf93, 1, 0);
      label(12, 110, "Esc", 0xb9cde2, 1, 0);
      return;
    }
    label(12, 48,
          ua ? "Модуль для вашого APPLaunch" : "Load Snow in your APPLaunch",
          0xb9cde2, 1, 0);
    label(12, 71, ua ? "через LD_PRELOAD." : "session with LD_PRELOAD.",
          0xb9cde2, 1, 0);
    label(12, 99, ua ? "Меню перезапуститься." : "The launcher will restart.",
          0xb9cde2, 1, 0);
    label(12, 139,
          ua ? "Enter увімкнути     Esc вихід" : "Enter enable     Esc cancel",
          0x80edff, 1, 0);
    return;
  }
  const char *title[] = {"",
                         "Manage Snow",
                         "Uninstall Snow?",
                         "Removal failed",
                         "Removing Snow...",
                         "Restart needed"};
  const char *titles[] = {"",
                          "Керування",
                          "Видалити Сніг?",
                          "Помилка видалення",
                          "Видалення...",
                          "Перезапустіть пристрій"};
  box(0, 0, W, H, 0x091321);
  box(0, 0, W, 36, 0x102842);
  label(12, 8, ua ? titles[dialog] : title[dialog], 0xe1f4ff, 1, 0);
  if (dialog == BUSY)
    return;
  if (dialog == ERROR_REMOVE || dialog == REBOOT) {
    label(12, 57,
          dialog == REBOOT
              ? (ua ? "Сніг видалено" : "Snow removed")
              : (ua ? "Спробуйте через USB" : "Try the USB removal tool"),
          0xffcf85, 1, 0);
    label(12, 121, "Esc", 0xb9cde2, 1, 0);
    return;
  }
  const char *en[] = {"Cancel", "Disable effects", "Uninstall Snow"};
  const char *ukr[] = {"Скасувати", "Вимкнути ефекти", "Видалити Сніг"};
  label(12, 39,
        dialog == CONFIRM ? (ua ? "Дані лишаться. Меню перезапуститься."
                                : "Keep preferences and restart launcher.")
                          : (ua ? "Вимкнення також скасує автозапуск."
                                : "Disabling also turns off autostart."),
        0xb9cde2, 0, 0);
  for (int j = 0; j < (dialog == MANAGE ? 3 : 2); j++) {
    int i = dialog == CONFIRM && j == 1 ? 2 : j;
    int y = 61 + j * 27;
    if (j == choice)
      box(7, y, 306, 25, i == 2 ? 0x783443 : 0x184470);
    label(17, y + 3, ua ? ukr[i] : en[i], i == 2 ? 0xffb4ac : 0xf1faff, 1, 0);
  }
  label(11, 147,
        ua ? "F/X вибір   Enter OK   Esc назад"
           : "F/X select   Enter OK   Esc back",
        0x81b9da, 0, 0);
}
static void render(void) {
  int ua = opt[LANG];
  static double check;
  if ((preview || decor) && seconds() >= check) {
    battery = number(GAUGE "capacity");
    check = seconds() + 2;
  }
  if (preview) {
    double t = seconds() - previewStart;
    box(0, 0, W, H, 0x020910);
    draw(screen, seconds(), 21, 137);
    scenery(screen, t);
    if (opt[GIFT])
      gift(screen, 128, 58 - (opt[BOUNCE] ? fabs(sin(t * 5)) * 4 : 0), 64,
           opt[BOUNCE] ? 8 * fmax(0, sin(t * 4)) : 0);
    if (opt[SANTA])
      flight(screen, t, 22);
    if (opt[CANDY])
      candy(screen, t, battery, 279, 2);
    if (opt[WAVE])
      surge(screen, fmod(t, 4));
    label(8, 2, ua ? "Перегляд" : "Preview", 0xa5ddff, 0, 0);
    label(64, 148, ua ? "P повтор   Esc назад" : "P replay   Esc back",
          0xb9e4ff, 0, 0);
    return;
  }
  if (dialog) {
    actions(ua);
    return;
  }
  box(0, 0, W, H, 0x091321);
  box(0, 0, W, 48, 0x102842);
  draw(screen, seconds(), 0, 48);
  if (decor) {
    if (opt[LIGHTS])
      lights(screen, phase, 0);
    if (opt[GIFT])
      gift(screen, 135, 12, 32, opt[BOUNCE] ? 4 * fmax(0, sin(phase * 4)) : 0);
    if (opt[MAN])
      peek(screen, 194, 15, phase);
    if (opt[TREE])
      pine(screen, 109, 40, phase);
    if (opt[CANDY])
      candy(screen, phase, battery, 260, 16);
    label(9, 15, ua ? "Декор" : "Decor", 0xffffff, 1, 0);
  } else {
    if (opt[SANTA] && opt[ON])
      flight(screen, 2.55 + .16 * sin(phase * 1.6), 10);
    label(10, 6, ua ? "Сніг" : "Snow", 0xffffff, 1, 0);
    label(10, 26, opt[ON] ? "1.3.0" : ua ? "ВИМК" : "OFF", 0x80e5ff, 0, 0);
  }
  char s[64];
  snprintf(s, sizeof s, "%02d / %02d", focus + 1, rows());
  if (!decor)
    label(310, 15, s, 0xb6dcfa, 0, 1);
  for (int row = 0; row < 4; row++) {
    int i = focus - 1;
    if (i < 0)
      i = 0;
    if (i > rows() - 4)
      i = rows() - 4;
    i += row;
    int y = 50 + row * 24, sel = i == focus;
    if (sel) {
      box(5, y, 310, 23, 0x184470);
      box(5, y, 3, 23, 0x70edff);
    }
    int k = item(i);
    if (k == -2) {
      label(14, y + 2, ua ? "Різдвяний декор" : "Christmas decor", 0xffdf91, 1,
            0);
      label(304, y + 2, "D   >", 0x80edff, 1, 1);
      continue;
    }
    label(14, y + 2,
          k < 0 ? (ua ? "Профіль" : "Preset") : (ua ? uk[k] : spec[k].label),
          sel ? 0xffffff : 0xb9cde2, 1, 0);
    const char *v = s;
    if (k < 0)
      v = (ua ? uaPresets : presets)[preset];
    else if (k == ON || k == AUTO || k == SANTA || k >= GIFT) {
      checkbox(234, y + 4, opt[k]);
      v = "";
    } else if (k == LANG)
      v = ua ? "Українська" : "English";
    else if (k == TINT)
      v = (ua ? uaColors : names)[opt[k]];
    else if (k == STYLE)
      v = (ua ? uaStyles : styles)[opt[k]];
    else
      snprintf(s, sizeof s, "%d%s", opt[k],
               k == ALPHA || k == DEPTH || k == GUARD ? "%"
               : k == FPS                             ? (ua ? " к/с" : " fps")
               : k == GLIDE                           ? (ua ? " мс" : " ms")
               : k == LOW || k == HIGH                ? (ua ? " с" : " s")
               : k == SPEED || k == WIND              ? (ua ? " пк/с" : " px/s")
               : k == COUNT                           ? ""
                                                      : (ua ? " пк" : " px"));
    label(294, y + 2, v, sel ? 0x80edff : 0xb9cde2, 1, 1);
    if (sel) {
      label(180, y + 2, "<", 0x80edff, 1, 0);
      label(300, y + 2, ">", 0x80edff, 1, 0);
    }
  }
  label(9, 150,
        fail    ? (ua ? "Помилка запису   Esc вихід" : "Save failed   Esc exit")
        : decor ? (ua ? "Z/C зміна   P показ   Esc назад"
                      : "Z/C toggle   P preview   Esc back")
        : ua    ? "F/X  Z/C  Enter запис  M меню  P показ"
                : "F/X  Z/C  Enter save  M menu  P preview",
        fail ? 0xff8888 : 0x81b9da, 0, 0);
}
static int save(void) {
  char tmp[4120];
  snprintf(tmp, sizeof tmp, "%s.XXXXXX", cfg);
  int fd = mkstemp(tmp);
  if (fd < 0)
    return 0;
  FILE *f = fdopen(fd, "w");
  if (!f) {
    close(fd);
    unlink(tmp);
    return 0;
  }
  for (int i = 0; i < GIFT; i++)
    fprintf(f, "%d ", opt[i]);
  fprintf(f, "%s", boot);
  for (int i = GIFT; i < N; i++)
    fprintf(f, " %d", opt[i]);
  fputc(10, f);
  int bad = fflush(f) || fsync(fd);
  if (fclose(f) || bad || rename(tmp, cfg)) {
    unlink(tmp);
    return 0;
  }
  return 1;
}
static int keyboard(void) {
  int fd = open("/dev/input/cardputer-zero-internal", O_RDONLY | O_CLOEXEC);
  for (int i = 0; fd < 0 && i < 32; i++) {
    char path[64], name[128] = {0};
    snprintf(path, sizeof path, "/dev/input/event%d", i);
    fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
      continue;
    ioctl(fd, EVIOCGNAME(sizeof name), name);
    if (!strstr(name, "tca8418")) {
      close(fd);
      fd = -1;
    }
  }
  return fd;
}
int main(int argc, char **argv) {
  if (argc == 2 && !strcmp(argv[1], "--enable"))
    return !integration(1);
  if (argc == 2 && !strcmp(argv[1], "--unlink"))
    return !integration(-1);
  if (!integration(0))
    dialog = SETUP;
  load();
  int original[N];
  memcpy(original, opt, sizeof opt);
  preset = 4;
  for (int i = 0; i < 4; i++) {
    apply(i);
    if (!memcmp(original, opt, sizeof opt))
      break;
    preset = 4;
  }
  memcpy(opt, original, sizeof opt);
  int fd = open("/dev/fb_lcd", O_RDWR | O_CLOEXEC), key = keyboard();
  if (fd < 0 || !compatible(fd) || key < 0)
    return 1;
  struct pollfd p = {key, POLLIN, 0};
  int leave = 0;
  double next = 0;
  for (;;) {
    while (1) {
      if (!leave && seconds() >= next) {
        next = seconds() + 1. / opt[FPS];
        render();
        if (pwrite(fd, screen, sizeof screen, 0) != sizeof screen)
          return 2;
      }
      int n = poll(&p, 1,
                   leave ? 800 : (int)fmax(0, ceil((next - seconds()) * 1000)));
      if (n < 0 && errno == EINTR)
        continue;
      if (!n && leave)
        break;
      if (!n)
        continue;
      struct input_event e;
      if (n < 0 || read(key, &e, sizeof e) != sizeof e)
        break;
      if (e.type != EV_KEY)
        continue;
      if (leave) {
        if (!e.value && leave == e.code)
          break;
        continue;
      }
      if (!e.value)
        continue;
      int k = e.code;
      if (dialog) {
        if (e.value != 1)
          continue;
        if (dialog == SETUP || dialog == LINKFAIL) {
          if (k == KEY_ESC || k == KEY_BACKSPACE)
            leave = k;
          if (dialog == SETUP && k == KEY_ENTER) {
            dialog = LINK;
            leave = k;
          }
          continue;
        }
        if (dialog == REBOOT) {
          leave = k;
          continue;
        }
        if (dialog == ERROR_REMOVE || k == KEY_ESC || k == KEY_BACKSPACE) {
          dialog = dialog == CONFIRM ? MANAGE : EDIT;
          choice = 0;
          continue;
        }
        int count = dialog == MANAGE ? 3 : 2;
        if (k == KEY_F || k == KEY_UP)
          choice = (choice + count - 1) % count;
        if (k == KEY_X || k == KEY_DOWN)
          choice = (choice + 1) % count;
        if (k == KEY_ENTER) {
          if (!choice) {
            dialog = dialog == CONFIRM ? MANAGE : EDIT;
          } else if (dialog == MANAGE && choice == 1) {
            opt[ON] = opt[AUTO] = 0;
            if (save())
              leave = k;
            else {
              fail = 1;
              dialog = EDIT;
            }
          } else if (dialog == MANAGE) {
            dialog = CONFIRM;
            choice = 0;
          } else {
            // Require release so Enter cannot launch the next carousel item.
            dialog = BUSY;
            leave = k;
          }
        }
        continue;
      }
      if (k == KEY_P && e.value == 1) {
        preview = 1;
        previewStart = seconds();
        continue;
      }
      if (preview) {
        if (k == KEY_ESC || k == KEY_BACKSPACE || k == KEY_ENTER)
          preview = 0;
        continue;
      }
      if (k == KEY_D || (decor && (k == KEY_ESC || k == KEY_BACKSPACE)) ||
          (item(focus) == -2 && (k == KEY_ENTER || k == KEY_RIGHT ||
                                 k == KEY_C || k == KEY_Z || k == KEY_LEFT))) {
        if (e.value == 1)
          switchMenu();
        continue;
      }
      if (k == KEY_M) {
        dialog = MANAGE;
        choice = 0;
        continue;
      }
      if (k == KEY_ESC || k == KEY_BACKSPACE)
        leave = k;
      else if (k == KEY_ENTER) {
        if (save())
          leave = k;
        else
          fail = 1;
      } else if (k == KEY_F || k == KEY_UP)
        focus = (focus + rows() - 1) % rows();
      else if (k == KEY_X || k == KEY_DOWN)
        focus = (focus + 1) % rows();
      else if (k == KEY_R)
        apply(0);
      else if (k == KEY_Z || k == KEY_LEFT || k == KEY_C || k == KEY_RIGHT) {
        int dir = (k == KEY_C || k == KEY_RIGHT) ? 1 : -1;
        if (item(focus) < 0)
          apply(preset == 4 ? 0 : (preset + dir + 4) % 4);
        else {
          int i = item(focus);
          opt[i] += dir * spec[i].step;
          if (opt[i] > spec[i].max)
            opt[i] = spec[i].min;
          if (opt[i] < spec[i].min)
            opt[i] = spec[i].max;
          if (i == LOW && opt[HIGH] < opt[LOW])
            opt[HIGH] = opt[LOW];
          if (i == HIGH && opt[LOW] > opt[HIGH])
            opt[LOW] = opt[HIGH];
          if (i >= COUNT && i <= FPS)
            preset = 4;
        }
        scroll(-dir);
      }
    }
    if (dialog == LINK) {
      if (integration(1) &&
          system(
              "/usr/bin/systemctl --user daemon-reload && /usr/bin/systemctl "
              "--user --no-block restart APPLaunch.service") == 0)
        return 0;
      dialog = LINKFAIL;
      leave = 0;
      continue;
    }
    if (dialog != BUSY)
      return 0;
    render();
    if (pwrite(fd, screen, sizeof screen, 0) != sizeof screen)
      return 2;
    // No user-controlled command or package name. Never prompt for a password.
    if (system("/usr/bin/sudo -n /usr/bin/dpkg --remove cp0-snow </dev/null") !=
        0) {
      dialog = ERROR_REMOVE;
    } else {
      integration(-1);
      if (system(
              "/usr/bin/systemctl --user daemon-reload && /usr/bin/systemctl "
              "--user --no-block restart APPLaunch.service") == 0)
        return 0;
      dialog = REBOOT;
    }
    leave = 0;
    choice = 0;
  }
}
