#include "air_history.h"
#include <cassert>

int main() {
  oomi::AirAccumulator history;
  oomi::AirMinute row;
  constexpr auto t = 1700000040U;
  history.add(0, 9999, 99, 99);
  assert(!history.takeClosed(t, row));
  history.add(t, 600, 23.1F, 48.5F);
  history.add(t + 5, 1200, 24.1F, 51.5F, 0);
  assert(!history.takeClosed(t + 59, row));
  assert(history.takeClosed(t + 60, row));
  assert(row.timestamp == t && row.co2 == 900 && row.peak == 1200);
  assert(row.temperature10 == 236 && row.humidity10 == 500 && row.count == 2);
  assert(row.outdoorAqi == 0);
  assert(!history.takeClosed(t + 360, row));
  history.add(t + 360, 800, -1.2F, 42);
  assert(history.takeClosed(t + 420, row));
  assert(row.timestamp == t + 360 && row.temperature10 == -12 && row.count == 1);
  assert(row.outdoorAqi == -1);
  history.add(t + 420, 700, 22, 48);
  assert(!history.takeClosed(t, row));
  assert(!history.takeClosed(t + 600, row));
}
