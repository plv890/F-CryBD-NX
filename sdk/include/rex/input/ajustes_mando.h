// The controller settings of the Blood Dragon menu, as plain arithmetic on a stick (-1..1 per axis): no console code, so
// tools/bd-menu/preview.cpp tests it. Used by switch_input_driver.cpp and by the menu's preview of the gyroscope.
#pragma once

#include <algorithm>
#include <cmath>

namespace rex::input {

struct Palanca {
  float x = 0, y = 0;
};

// A round dead zone: nothing inside it, and the rest stretched so that movement starts from zero and still reaches 1.
inline Palanca ZonaMuerta(Palanca p, float zona) {
  const float m = std::hypot(p.x, p.y);
  if (zona <= 0 || m <= 0) return p;
  if (m <= zona) return {};
  const float k = std::max((m - zona) / (1 - zona), 0.0f) / m;  // past 1 on the diagonals, as the stick itself
  return {std::clamp(p.x * k, -1.0f, 1.0f), std::clamp(p.y * k, -1.0f, 1.0f)};
}

// Turn rates in turns per second (HidSixAxisSensorState::angular_velocity) to a stick deflection. At the default 35 %,
// a quarter turn per second is 0.7 of the stick.
inline Palanca GiroAPalanca(float cabeceo, float guinada, int sensibilidad, bool invertir_x, bool invertir_y) {
  constexpr float kPorVuelta = 8.0f, kTemblor = 0.004f;  // the hand's tremor and the sensor's drift: about 1.4 deg/s
  if (std::hypot(cabeceo, guinada) < kTemblor) return {};
  const float k = kPorVuelta * float(sensibilidad) / 100.0f;
  const float x = -guinada * k * (invertir_x ? -1 : 1), y = cabeceo * k * (invertir_y ? -1 : 1);
  return {std::clamp(x, -1.0f, 1.0f), std::clamp(y, -1.0f, 1.0f)};
}

// The gyroscope on top of the right stick. The game ignores small deflections (its own dead zone): while the stick
// rests, the gyroscope's part starts past it (`antizona`).
inline Palanca SumarGiro(Palanca palanca, Palanca giro, float antizona) {
  const float g = std::hypot(giro.x, giro.y);
  if (g <= 0) return palanca;
  Palanca s{palanca.x + giro.x, palanca.y + giro.y};
  const float m = std::hypot(s.x, s.y);
  if (m > 0 && std::hypot(palanca.x, palanca.y) < antizona) {
    const float k = (antizona + (1 - antizona) * std::min(m, 1.0f)) / m;
    s = {s.x * k, s.y * k};
  }
  return {std::clamp(s.x, -1.0f, 1.0f), std::clamp(s.y, -1.0f, 1.0f)};
}

}  // namespace rex::input
