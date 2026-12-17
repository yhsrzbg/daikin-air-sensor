#include "../g2_compensation.h"

#include <cassert>
#include <cmath>

int main() {
  using namespace g2_compensation;
  RawTemperature t;
  assert(!t.fresh(0));
  assert(co2(1000, t, 0) == 1000);
  assert(pm25(100, t, 0) == 114);
  assert(std::abs(relative_humidity(29, 45, 24.1f) - 55.03f) < 0.02f);
  assert(relative_humidity(29, 99, 24.1f) == 100.0f);
  assert(!std::isfinite(relative_humidity(29, -1, 24.1f)));
  assert(!std::isfinite(relative_humidity(NAN, 50, 24.1f)));

  t.update(38.0f, UINT32_MAX - 5);
  assert(t.fresh(4, 11) && !t.fresh(4, 10));
  assert(co2(1000, t, 4) == 900);
  assert(pm25(100, t, 4) == 103);
  assert(co2(3500, t, 4) == 2700);
  assert(co2(100, t, 4) == 400);
  assert(pm25(1000, t, 4) == 300);
  assert(co2(1000, t, 30000) == 1000);
  t.update(NAN, 40000);
  assert(!t.fresh(40000));
}
