// The CRT the Blood Dragon settings menu is seen through: bulging glass, scan lines, glow, a rolling band, and the tube
// going off and on when the menu opens and closes. One fragment shader for the console's screen. The laptop test runs the
// same text as C++ (tools/bd-menu/run.py takes it out of this file), so it uses only float, vec2, vec3 and plain functions.
#pragma once

namespace rex::ui::bdmenu {

struct Tubo {  // the shader's uniform block (std140: three vec4)
  float tiempo = 0, curva = 1;  // seconds; strength of the whole effect, 0 = the plain picture
  float alto = 1, ancho = 1;    // how open the picture is: (0, 1) a line, (0, 0) nothing
  float fallo = 0, brillo = 0;  // lost tracking 0..1; white-hot beam 0..1
  float nieve = 0, lineas = 3;  // snow 0..1; pixels of the screen per scan line
  float tx = 1.0f / 1280, ty = 1.0f / 720;  // a pixel of the picture
  float libre0 = 0, libre1 = 0;
};

inline constexpr char kFsTubo[] = R"glsl(#version 460
layout(std140, binding = 0) uniform Bloque {
  float tiempo, curva, alto, ancho, fallo, brillo, nieve, lineas, tx, ty, libre0, libre1;
} u;
layout(binding = 0) uniform sampler2D salida;
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o;
//--- shared with the laptop test from here
float azar(float a, float b) { return fract(sin(a * 12.9898 + b * 78.233) * 43758.547); }
vec3 leer(float x, float y) { return texture(salida, vec2(x, y)).rgb; }
vec3 tubo(vec2 uv, float px, float py) {
  float x = uv.x * 2.0 - 1.0, y = uv.y * 2.0 - 1.0;
  // Glass: the middle of each side stays, the corners go in
  float gx = x * (1.0 + 0.030 * u.curva * y * y), gy = y * (1.0 + 0.046 * u.curva * x * x);
  float borde = (1.0 - smoothstep(1.0 - 0.006 * u.curva - 0.0001, 1.0, abs(gx))) *
                (1.0 - smoothstep(1.0 - 0.010 * u.curva - 0.0001, 1.0, abs(gy)));
  // The picture squeezed by the tube going off
  float sx = gx / max(u.ancho, 0.001), sy = gy / max(u.alto, 0.001);
  float dentro = step(abs(sx), 1.0) * step(abs(sy), 1.0) * step(0.002, u.ancho);
  float tu = sx * 0.5 + 0.5, tv = sy * 0.5 + 0.5;
  // Lost tracking: bands of the picture slide sideways
  float paso = floor(u.tiempo * 24.0);
  float banda = floor(tv * 26.0 + 3.0 * azar(paso, 1.0));
  float salta = step(1.0 - 0.75 * u.fallo, azar(banda, paso));
  tu += u.fallo * (salta * (azar(banda, paso + 7.0) - 0.5) * 0.16 + 0.006 * sin(tv * 90.0 + u.tiempo * 40.0));
  tv += u.fallo * u.fallo * 0.03 * sin(u.tiempo * 31.0);
  // Red and blue part a little towards the sides
  float d = u.curva * 0.7 * u.tx * x * x + 0.007 * u.fallo;
  vec3 c = vec3(leer(tu + d, tv).r, leer(tu, tv).g, leer(tu - d, tv).b);
  // Phosphor glow: two rings of samples
  vec3 g = vec3(0.0, 0.0, 0.0);
  for (int i = 0; i < 6; ++i) {
    float a = float(i) * 1.0471976;
    g += leer(tu + cos(a) * 2.5 * u.tx, tv + sin(a) * 2.5 * u.ty) * 0.10;
    g += leer(tu + cos(a + 0.5236) * 7.0 * u.tx, tv + sin(a + 0.5236) * 7.0 * u.ty) * 0.0667;
  }
  c += g * 0.34 * u.curva;
  // Scan lines, on the screen's own pixels so that they do not beat with them
  float l = mod(py, u.lineas) / u.lineas;
  c *= 1.0 + u.curva * (0.07 - 0.30 * step(1.0 - 1.01 / u.lineas, l));
  // The rolling band, the flicker, the darker corners
  float rueda = fract(tv * 0.8 - u.tiempo * 0.11);
  c *= 1.0 + u.curva * (0.10 * smoothstep(0.80, 0.97, rueda) * (1.0 - smoothstep(0.97, 1.0, rueda)) + 0.012 * sin(u.tiempo * 47.0));
  c *= 1.0 - u.curva * 0.30 * clamp(0.5 * (x * x + y * y) - 0.15, 0.0, 1.0);
  float n = azar(px * 0.37 + paso, py * 0.71);
  c += vec3(0.45, 0.80, 0.56) * (u.nieve * n * n);
  c += vec3(0.60, 1.00, 0.76) * u.brillo;
  return c * (dentro * borde);
}
//--- to here
void main() { o = vec4(tubo(v_uv, gl_FragCoord.x, gl_FragCoord.y), 1.0); }
)glsl";

}  // namespace rex::ui::bdmenu
