// GLSL's small vocabulary in C++, to run bd_tubo.h's shader on the laptop.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace glsl {
struct vec2 { float x, y; vec2(float a, float b) : x(a), y(b) {} };
struct vec3 {
  float r, g, b;
  vec3(float x, float y, float z) : r(x), g(y), b(z) {}
  vec3& operator+=(const vec3& o) { r += o.r, g += o.g, b += o.b; return *this; }
  vec3& operator*=(float k) { r *= k, g *= k, b *= k; return *this; }
};
inline vec3 operator*(vec3 a, float k) { return a *= k; }
struct Texel { vec3 rgb; };
struct Imagen { const uint8_t* p; int w, h; } inline salida;
inline Texel texture(const Imagen& t, vec2 c) {  // bilinear, clamped
  const float x = std::clamp(c.x * t.w - 0.5f, 0.0f, t.w - 1.0f), y = std::clamp(c.y * t.h - 0.5f, 0.0f, t.h - 1.0f);
  const int x0 = int(x), y0 = int(y), x1 = std::min(x0 + 1, t.w - 1), y1 = std::min(y0 + 1, t.h - 1);
  const float fx = x - x0, fy = y - y0;
  float v[3];
  for (int i = 0; i < 3; ++i) {
    auto q = [&](int a, int b) { return t.p[(size_t(b) * t.w + a) * 4 + i] / 255.0f; };
    v[i] = (q(x0, y0) * (1 - fx) + q(x1, y0) * fx) * (1 - fy) + (q(x0, y1) * (1 - fx) + q(x1, y1) * fx) * fy;
  }
  return {vec3(v[0], v[1], v[2])};
}
using std::abs; using std::floor; using std::sin; using std::cos;
inline float fract(float x) { return x - std::floor(x); }
inline float mod(float a, float b) { return a - b * std::floor(a / b); }
inline float step(float e, float x) { return x < e ? 0.0f : 1.0f; }
inline float min(float a, float b) { return a < b ? a : b; }
inline float max(float a, float b) { return a > b ? a : b; }
inline float clamp(float x, float a, float b) { return min(max(x, a), b); }
inline float smoothstep(float a, float b, float x) { const float t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
inline rex::ui::bdmenu::Tubo u;
#include "tubo_gen.h"  // written by run.py from bd_tubo.h
}  // namespace glsl

inline void VerTubo(const rex::ui::bdmenu::Tubo& t, const uint8_t* rgba, int w, int h, uint8_t* fuera, int W, int H) {
  glsl::u = t, glsl::u.tx = 1.0f / w, glsl::u.ty = 1.0f / h, glsl::u.lineas = H >= 1000 ? 4 : 3;
  glsl::salida = {rgba, w, h};
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) {
      const glsl::vec3 c = glsl::tubo({(x + 0.5f) / W, (y + 0.5f) / H}, x + 0.5f, y + 0.5f);
      const float v[3] = {c.r, c.g, c.b};
      for (int i = 0; i < 3; ++i) fuera[(size_t(y) * W + x) * 4 + i] = uint8_t(std::clamp(v[i], 0.0f, 1.0f) * 255 + 0.5f);
      fuera[(size_t(y) * W + x) * 4 + 3] = 255;
    }
}
