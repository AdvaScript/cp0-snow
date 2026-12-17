#include "../effects.h"
#include <assert.h>
static Frame frame, empty;
int main(void) {
  defaults();
  // Already connected at boot should not simulate a new plug event.
  plugged = 1;
  level = 50;
  updateWire(100);
  powerEffects(frame, 100);
  assert(waveStart < 0);
  plugged = 0;
  updateWire(101);
  plugged = 1;
  updateWire(102);
  powerEffects(frame, 102.25);
  assert(waveStart == 102.25);
  updateWire(103);
  powerEffects(frame, 103);
  assert(waveStart == 102.25);
  assert(memcmp(frame[85], empty[85], sizeof frame[85]));
  memset(frame, 0, sizeof frame);
  powerEffects(frame, 105);
  assert(!memcmp(frame[85], empty[85], sizeof frame[85]));
  assert(memcmp(frame[6], empty[6], sizeof frame[6]));
  assert(frame[10][40] == 0);
  memset(frame, 0, sizeof frame);
  level = 2;
  powerEffects(frame, 106);
  assert(!memcmp(frame, empty, sizeof frame));
  plugged = 0;
  updateWire(107);
  plugged = 1;
  updateWire(108);
  powerEffects(frame, 150);
  assert(!memcmp(frame, empty, sizeof frame));
  for (int p = 0; p <= 100; p++) {
    candy(frame, p * .01, p, 279, 2);
    scenery(frame, p * .05);
    surge(frame, p * .023);
    gift(frame, p * 4 - 50, 32, 72, p % 10);
  }
  puts("Power transitions, low battery, clipping and percentages passed.");
}
