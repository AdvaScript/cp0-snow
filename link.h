#include "snow.h"
#include <sys/stat.h>
// Enable only for the account running Snow. Never replace another file.
static int integration(int action) {
  static const char body[] =
      "[Service]\nEnvironmentFile=-/usr/lib/cp0-snow/launcher.env\n";
  char path[4096], buf[sizeof body];
  const char *home = getenv("HOME");
  if (!home || !*home || getuid() == 0)
    return 0;
  int n = snprintf(path, sizeof path,
                   "%s/.config/systemd/user/APPLaunch.service.d/cp0-snow.conf",
                   home);
  if (n < 0 || n >= (int)sizeof path)
    return 0;
  int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
  if (fd >= 0) {
    ssize_t len = read(fd, buf, sizeof buf);
    close(fd);
    if (len != sizeof body - 1 || memcmp(body, buf, len))
      return 0;
    return action < 0 ? unlink(path) == 0 : 1;
  }
  if (errno != ENOENT || action <= 0)
    return 0;
  if (system("! /usr/bin/systemctl --user show APPLaunch.service -p "
             "Environment --value | grep -q 'LD_PRELOAD='") != 0)
    return 0;
  for (char *p = path + strlen(home) + 1; *p; p++)
    if (*p == '/') {
      *p = 0;
      if (mkdir(path, 0700) && errno != EEXIST)
        return 0;
      *p = '/';
    }
  fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
  if (fd < 0)
    return 0;
  int ok = write(fd, body, sizeof body - 1) == sizeof body - 1;
  if (close(fd) || !ok) {
    unlink(path);
    return 0;
  }
  return 1;
}
