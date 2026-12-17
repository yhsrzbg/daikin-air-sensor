#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

// G2 stock curves documented in Phicomm/OpenIoT's Daikin G2 climate.h
// and sensor_compensation.h, source revision 30cdf12ac4354cca41899183308b522f15626739.
// Keep acquisition, scheduling and publishing in the existing ESPHome components.
namespace g2_compensation {
inline constexpr uint32_t TEMPERATURE_MAX_AGE_MS = 20000;
inline constexpr uint32_t CLIMATE_PAIR_MAX_AGE_MS = 1000;

struct RawTemperature {
  float value = std::numeric_limits<float>::quiet_NaN();
  uint32_t measured_at = 0;

  void update(float sample, uint32_t now) {
    value = sample;
    measured_at = now;
  }

  bool fresh(uint32_t now, uint32_t max_age = TEMPERATURE_MAX_AGE_MS) const {
    return std::isfinite(value) && value >= -40.0f && value <= 125.0f &&
           now - measured_at < max_age;
  }
};

inline double saturation_pa(float celsius) {
  const float kelvin = celsius + 273.15f;
  const double r = double(kelvin) / 273.16;
  const float leading = 10.795740127563477f * (1.0f - 273.1600036621094f / kelvin) + 0.7861400246620178f;
  const double pressure_log10 =
      leading - 5.0279998779296875 * std::log10(r)
      + 0.00011504750000312924 * (1.0 - std::pow(10.0, -8.296899795532227 * (r - 1.0)))
      + 0.0004287300107534975 * (std::pow(10.0, 4.76954984664917 * (1.0 - 1.0 / r)) - 1.0);
  return 100.0 * std::pow(10.0, pressure_log10);
}

inline float relative_humidity(float raw_t, float raw_rh, float t) {
  if (!std::isfinite(raw_t) || raw_t < -40.0f || raw_t > 125.0f ||
      !std::isfinite(raw_rh) || raw_rh < 0.0f || raw_rh > 100.0f || !std::isfinite(t))
    return std::numeric_limits<float>::quiet_NaN();

  const float vapor = saturation_pa(raw_t);
  const float denominator = 10132500.0f - raw_rh * vapor;
  if (denominator <= 0.0f)
    return std::numeric_limits<float>::quiet_NaN();
  const float mixing_ratio = (622.0f * raw_rh * vapor) / denominator;
  const float adjusted = 0.8915f * mixing_ratio + 0.2632f;
  const float sat = saturation_pa(t);
  const float rh = 10132500.0f * adjusted / (sat * (622.0f + adjusted));
  return std::isfinite(rh) ? std::clamp(rh, 0.0f, 100.0f)
                           : std::numeric_limits<float>::quiet_NaN();
}

inline float temperature_factor(const RawTemperature &t, uint32_t now) {
  return t.fresh(now) && t.value > 28.0f ? 1.0f - (t.value - 28.0f) / 100.0f : 1.0f;
}

inline uint16_t pm25(float raw, const RawTemperature &t, uint32_t now) {
  const float p = std::clamp(raw, 1.0f, 1000.0f);
  const float calibrated = (p + 0.0013f * p * p - 0.0357f * p + 5.2954f) * temperature_factor(t, now);
  return static_cast<uint16_t>(std::clamp(calibrated, 1.0f, 300.0f));
}

inline uint16_t co2(float raw, const RawTemperature &t, uint32_t now) {
  const float p = std::clamp(raw, 400.0f, 3000.0f);
  return static_cast<uint16_t>(std::clamp(p * temperature_factor(t, now), 400.0f, 3000.0f));
}
}  // namespace g2_compensation
