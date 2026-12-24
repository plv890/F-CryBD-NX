// Authentic Far Cry 3-inspired startup loading screen & GitHub updater UI for Switch.
// Renders into an RGBA8 buffer using the exact same code on Switch (deko3d) and PC (preview).
// Visual language: symmetric Rorschach deep-ocean/cyan ink mist, vertical center split axis,
// distressed heavy industrial display titles (Russo One + procedural grunge), jagged dark modal,
// circular progress ring, and bottom-right Switch button prompt bar.
// 100% procedural & license-free (zero Ubisoft assets).
// Fonts: Russo One (SIL OFL 1.1) + PT Sans Narrow Bold (SIL OFL 1.1).

#pragma once

#if defined(FC3_GAME_BD)
// Blood Dragon draws the startup screen in its own style, the game's green CRT terminal; its second screen is the
// settings menu (rex/ui/bd_menu.h).
#if defined(REX_PANTALLA_CARGA_IMPLEMENTATION)
#define REX_PANTALLA_CARGA_BD_IMPLEMENTATION
#endif
#include <rex/ui/pantalla_carga_bd.h>
namespace rex::ui {
// Implemented in presentador.cpp (Switch build).
bool PantallaCargaActiva();
void OcultarPantallaCarga();
void SolicitarRedibujarPantallaCarga();
using bd::ConfigPantallaCarga;
using bd::EstadoActualizacion;
using bd::ModoPantallaCarga;
inline void RenderizarPantallaCarga(uint8_t* rgba, uint32_t ancho, uint32_t alto, const ConfigPantallaCarga& cfg) {
  bd::RenderizarPantallaCargaBD(rgba, ancho, alto, cfg);
}
}  // namespace rex::ui
#else

#include <cstdint>

namespace rex::ui {

// Implemented in presentador.cpp (Switch build).
bool PantallaCargaActiva();
void OcultarPantallaCarga();
void SolicitarRedibujarPantallaCarga();

enum class ModoPantallaCarga : uint8_t {
  kInicio = 0,       // Screen 1: STARTING + bottom-right Hold (Y) bar
  kActualizacion = 1 // Screen 2: FC3 jagged dark dialog modal
};

enum class EstadoActualizacion : uint8_t {
  kInactivo = 0,
  kComprobando = 1,
  kDisponible = 2,
  kActualizado = 3,
  kSinRed = 4,
  kDescargando = 5,
  kExtrayendo = 6,
  kCompletado = 7,
  kError = 8
};

struct ConfigPantallaCarga {
  bool ruso = false;
  const char* version_actual = "1.6a";
  ModoPantallaCarga modo = ModoPantallaCarga::kInicio;
  EstadoActualizacion estado = EstadoActualizacion::kInactivo;
  const char* version_nueva = "";
  uint32_t tamano_mb = 0;
  uint32_t descargado_mb = 0;
  float progreso = 0.0f;       // [0..1] for downloading / extracting
  float anim_fase = 0.0f;      // [0..1] continuous phase for spinner animation
  bool y_presionado = false;   // highlight when holding Y on Screen 1
  const char* error_texto = "";
};

// Renders the loading / update screen into `rgba` (ancho * alto * 4 bytes, RGBA8, top-down).
void RenderizarPantallaCarga(uint8_t* rgba, uint32_t ancho, uint32_t alto,
                             const ConfigPantallaCarga& cfg);

}  // namespace rex::ui

#if defined(REX_PANTALLA_CARGA_IMPLEMENTATION)

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include <imstb_truetype.h>

#include <rex/ui/pt_sans_narrow_bold_ttf.h>
#include <rex/ui/russo_one_ttf.h>

namespace rex::ui {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

inline float Clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

inline float SmoothStep(float edge0, float edge1, float x) {
  const float t = Clamp01((x - edge0) / (edge1 - edge0));
  return t * t * (3.0f - 2.0f * t);
}

inline float Hash2D(int x, int y) {
  uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h ^= (h >> 16);
  return static_cast<float>(h & 0xFFFFu) * (1.0f / 65535.0f);
}

inline float ValueNoise(float x, float y) {
  const int ix = static_cast<int>(std::floor(x));
  const int iy = static_cast<int>(std::floor(y));
  const float fx = x - static_cast<float>(ix);
  const float fy = y - static_cast<float>(iy);
  const float ux = fx * fx * (3.0f - 2.0f * fx);
  const float uy = fy * fy * (3.0f - 2.0f * fy);
  const float a = Hash2D(ix, iy);
  const float b = Hash2D(ix + 1, iy);
  const float c = Hash2D(ix, iy + 1);
  const float d = Hash2D(ix + 1, iy + 1);
  return (a + (b - a) * ux) + ((c - a) + (a - b - c + d) * ux) * uy;
}

inline float Fbm3(float x, float y) {
  float v = 0.0f;
  float amp = 0.54f;
  v += amp * ValueNoise(x, y);
  x = x * 2.03f + 13.7f;
  y = y * 2.03f + 7.1f;
  amp *= 0.50f;
  v += amp * ValueNoise(x, y);
  x = x * 2.01f + 29.3f;
  y = y * 2.01f + 19.4f;
  amp *= 0.50f;
  v += amp * ValueNoise(x, y);
  return v;
}

// Procedural distressed/grunge mask for FC3-style worn stencil display titles.
inline float GrungeMask(int px, int py) {
  const float n1 = ValueNoise(static_cast<float>(px) * 0.24f, static_cast<float>(py) * 0.24f);
  const float n2 = ValueNoise(static_cast<float>(px) * 0.62f + 17.3f, static_cast<float>(py) * 0.14f + 5.1f);
  const float scratch = n1 * 0.60f + n2 * 0.40f;
  // Subtle worn speckles/scratches: keeps letters crisp & legible while giving FC3 grit
  if (scratch < 0.26f) return 0.45f;
  if (scratch < 0.36f) return 0.78f;
  return 1.0f;
}

std::vector<int> DecodificarUtf8(const char* s) {
  std::vector<int> out;
  if (!s) return out;
  const auto* p = reinterpret_cast<const uint8_t*>(s);
  while (*p) {
    uint32_t cp = 0;
    if (*p < 0x80) {
      cp = *p++;
    } else if ((*p & 0xE0) == 0xC0 && p[1]) {
      cp = ((p[0] & 0x1Fu) << 6) | (p[1] & 0x3Fu);
      p += 2;
    } else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) {
      cp = ((p[0] & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) | (p[2] & 0x3Fu);
      p += 3;
    } else if ((*p & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) {
      cp = ((p[0] & 0x07u) << 18) | ((p[1] & 0x3Fu) << 12) | ((p[2] & 0x3Fu) << 6) | (p[3] & 0x3Fu);
      p += 4;
    } else {
      ++p;
      continue;
    }
    out.push_back(static_cast<int>(cp));
  }
  return out;
}

inline void MezclarPixel(uint8_t* px, float r, float g, float b, float a) {
  if (a <= 0.0f) return;
  if (a > 1.0f) a = 1.0f;
  const float inv = 1.0f - a;
  px[0] = static_cast<uint8_t>(std::min(255.0f, px[0] * inv + r * a + 0.5f));
  px[1] = static_cast<uint8_t>(std::min(255.0f, px[1] * inv + g * a + 0.5f));
  px[2] = static_cast<uint8_t>(std::min(255.0f, px[2] * inv + b * a + 0.5f));
}

void DibujarRectRelleno(uint8_t* rgba, uint32_t ancho, uint32_t alto,
                        float x0, float y0, float x1, float y1,
                        uint8_t cr, uint8_t cg, uint8_t cb, float op) {
  const int ix0 = std::max(0, static_cast<int>(std::floor(x0)));
  const int iy0 = std::max(0, static_cast<int>(std::floor(y0)));
  const int ix1 = std::min(static_cast<int>(ancho), static_cast<int>(std::ceil(x1)));
  const int iy1 = std::min(static_cast<int>(alto), static_cast<int>(std::ceil(y1)));
  for (int y = iy0; y < iy1; ++y) {
    uint8_t* row = rgba + static_cast<size_t>(y) * ancho * 4;
    for (int x = ix0; x < ix1; ++x) {
      MezclarPixel(row + static_cast<size_t>(x) * 4, cr, cg, cb, op);
    }
  }
}

void DibujarMarco(uint8_t* rgba, uint32_t ancho, uint32_t alto,
                  float x0, float y0, float x1, float y1, float grosor,
                  uint8_t cr, uint8_t cg, uint8_t cb, float op) {
  DibujarRectRelleno(rgba, ancho, alto, x0, y0, x1, y0 + grosor, cr, cg, cb, op);
  DibujarRectRelleno(rgba, ancho, alto, x0, y1 - grosor, x1, y1, cr, cg, cb, op);
  DibujarRectRelleno(rgba, ancho, alto, x0, y0 + grosor, x0 + grosor, y1 - grosor, cr, cg, cb, op);
  DibujarRectRelleno(rgba, ancho, alto, x1 - grosor, y0 + grosor, x1, y1 - grosor, cr, cg, cb, op);
}

void DibujarPanelRotoFC3(uint8_t* rgba, uint32_t ancho, uint32_t alto,
                         float x0, float y0, float x1, float y1, float unit) {
  DibujarRectRelleno(rgba, ancho, alto, x0 - unit * 1.4f, y0 - unit * 0.4f,
                     x1 + unit * 1.6f, y1 + unit * 0.5f, 1, 6, 8, 0.36f);
  DibujarRectRelleno(rgba, ancho, alto, x0 - unit * 0.6f, y0 - unit * 1.1f,
                     x1 + unit * 0.5f, y1 + unit * 1.0f, 1, 6, 8, 0.32f);
  DibujarRectRelleno(rgba, ancho, alto, x0 + (x1 - x0) * 0.08f, y0 - unit * 0.8f,
                     x0 + (x1 - x0) * 0.44f, y0, 2, 9, 12, 0.88f);
  DibujarRectRelleno(rgba, ancho, alto, x0 + (x1 - x0) * 0.58f, y1,
                     x0 + (x1 - x0) * 0.92f, y1 + unit * 0.7f, 2, 9, 12, 0.88f);
  DibujarRectRelleno(rgba, ancho, alto, x0 - unit * 0.9f, y0 + (y1 - y0) * 0.16f,
                     x0, y0 + (y1 - y0) * 0.78f, 2, 9, 12, 0.88f);
  DibujarRectRelleno(rgba, ancho, alto, x1, y0 + (y1 - y0) * 0.12f,
                     x1 + unit * 0.8f, y0 + (y1 - y0) * 0.86f, 2, 9, 12, 0.88f);
  DibujarRectRelleno(rgba, ancho, alto, x0, y0, x1, y1, 2, 9, 12, 0.93f);
  const float mid_x = (x0 + x1) * 0.5f;
  DibujarRectRelleno(rgba, ancho, alto, mid_x - 1.0f, y0 + unit * 1.4f,
                     mid_x + 1.0f, y1 - unit * 1.4f, 65, 138, 158, 0.16f);
}

struct GlifoRaster {
  int w = 0, h = 0;
  int xoff = 0, yoff = 0;
  int advance = 0;
  std::vector<uint8_t> bmp;
};

float MedirTexto(const stbtt_fontinfo& font, const char* utf8, float pixel_height, float tracking_px) {
  const std::vector<int> cps = DecodificarUtf8(utf8);
  if (cps.empty()) return 0.0f;
  const float scale = stbtt_ScaleForPixelHeight(&font, pixel_height);
  float total_w = 0.0f;
  for (size_t i = 0; i < cps.size(); ++i) {
    const int g = stbtt_FindGlyphIndex(&font, cps[i]);
    int adv = 0, lsb = 0;
    stbtt_GetGlyphHMetrics(&font, g, &adv, &lsb);
    total_w += static_cast<float>(adv) * scale;
    if (i + 1 < cps.size()) {
      total_w += tracking_px;
      const int g_next = stbtt_FindGlyphIndex(&font, cps[i + 1]);
      total_w += static_cast<float>(stbtt_GetGlyphKernAdvance(&font, g, g_next)) * scale;
    }
  }
  return total_w;
}

enum class Alineacion : uint8_t { kIzquierda = 0, kCentro = 1, kDerecha = 2 };

float DibujarTextoAlineado(uint8_t* rgba, uint32_t ancho, uint32_t alto, const stbtt_fontinfo& font,
                           const char* utf8, float pixel_height, float tracking_px,
                           float anchor_x, float baseline_y, Alineacion alin,
                           uint8_t cr, uint8_t cg, uint8_t cb, float opacity,
                           bool shadow, bool grunge = false) {
  const std::vector<int> cps = DecodificarUtf8(utf8);
  if (cps.empty()) return 0.0f;

  const float scale = stbtt_ScaleForPixelHeight(&font, pixel_height);
  std::vector<GlifoRaster> glifos;
  glifos.reserve(cps.size());

  float total_w = 0.0f;
  for (size_t i = 0; i < cps.size(); ++i) {
    const int g = stbtt_FindGlyphIndex(&font, cps[i]);
    int adv = 0, lsb = 0;
    stbtt_GetGlyphHMetrics(&font, g, &adv, &lsb);
    GlifoRaster gr;
    gr.advance = adv;
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    stbtt_GetGlyphBitmapBox(&font, g, scale, scale, &x0, &y0, &x1, &y1);
    gr.w = x1 - x0;
    gr.h = y1 - y0;
    gr.xoff = x0;
    gr.yoff = y0;
    if (gr.w > 0 && gr.h > 0) {
      gr.bmp.resize(static_cast<size_t>(gr.w) * static_cast<size_t>(gr.h));
      stbtt_MakeGlyphBitmap(&font, gr.bmp.data(), gr.w, gr.h, gr.w, scale, scale, g);
    }
    total_w += static_cast<float>(adv) * scale;
    if (i + 1 < cps.size()) {
      total_w += tracking_px;
      const int g_next = stbtt_FindGlyphIndex(&font, cps[i + 1]);
      total_w += static_cast<float>(stbtt_GetGlyphKernAdvance(&font, g, g_next)) * scale;
    }
    glifos.push_back(std::move(gr));
  }

  float pen_x = anchor_x;
  if (alin == Alineacion::kCentro) pen_x = anchor_x - total_w * 0.5f;
  else if (alin == Alineacion::kDerecha) pen_x = anchor_x - total_w;
  const int base_yi = static_cast<int>(std::lround(baseline_y));

  auto blit = [&](int dx_off, int dy_off, float tr, float tg, float tb, float op, bool apply_grunge) {
    float x = pen_x;
    for (size_t i = 0; i < cps.size(); ++i) {
      const GlifoRaster& gr = glifos[i];
      const int gx0 = static_cast<int>(std::lround(x)) + gr.xoff + dx_off;
      const int gy0 = base_yi + gr.yoff + dy_off;
      for (int row = 0; row < gr.h; ++row) {
        const int py = gy0 + row;
        if (py < 0 || py >= static_cast<int>(alto)) continue;
        uint8_t* dst_row = rgba + static_cast<size_t>(py) * ancho * 4;
        const uint8_t* src_row = gr.bmp.data() + static_cast<size_t>(row) * gr.w;
        for (int col = 0; col < gr.w; ++col) {
          const int px = gx0 + col;
          if (px < 0 || px >= static_cast<int>(ancho)) continue;
          float a = (static_cast<float>(src_row[col]) / 255.0f) * op;
          if (apply_grunge && a > 0.002f) {
            a *= GrungeMask(px, py);
          }
          if (a > 0.002f) {
            MezclarPixel(dst_row + static_cast<size_t>(px) * 4, tr, tg, tb, a);
          }
        }
      }
      x += static_cast<float>(gr.advance) * scale;
      if (i + 1 < cps.size()) {
        x += tracking_px;
        const int g = stbtt_FindGlyphIndex(&font, cps[i]);
        const int g_next = stbtt_FindGlyphIndex(&font, cps[i + 1]);
        x += static_cast<float>(stbtt_GetGlyphKernAdvance(&font, g, g_next)) * scale;
      }
    }
  };

  if (shadow) {
    const int sh = std::max(2, static_cast<int>(std::lround(pixel_height * 0.050f)));
    blit(sh / 2, sh, 0.0f, 3.0f, 5.0f, opacity * 0.60f, false);
  }
  blit(0, 0, static_cast<float>(cr), static_cast<float>(cg), static_cast<float>(cb), opacity, grunge);
  return total_w;
}

void DibujarBotonCirculo(uint8_t* rgba, uint32_t ancho, uint32_t alto, const stbtt_fontinfo& font,
                         float cx, float cy, float radius, const char* letra,
                         uint8_t cr, uint8_t cg, uint8_t cb, float opacity, bool relleno_suave) {
  const float thickness = std::max(1.6f, radius * 0.14f);
  const float r_out = radius;
  const float r_in = radius - thickness;
  const float aa = 1.05f;

  const int x0 = std::max(0, static_cast<int>(std::floor(cx - r_out - 2.0f)));
  const int x1 = std::min(static_cast<int>(ancho) - 1, static_cast<int>(std::ceil(cx + r_out + 2.0f)));
  const int y0 = std::max(0, static_cast<int>(std::floor(cy - r_out - 2.0f)));
  const int y1 = std::min(static_cast<int>(alto) - 1, static_cast<int>(std::ceil(cy + r_out + 2.0f)));

  for (int y = y0; y <= y1; ++y) {
    const float dy = static_cast<float>(y) + 0.5f - cy;
    uint8_t* row = rgba + static_cast<size_t>(y) * ancho * 4;
    for (int x = x0; x <= x1; ++x) {
      const float dx = static_cast<float>(x) + 0.5f - cx;
      const float d = std::sqrt(dx * dx + dy * dy);
      if (d > r_out + aa) continue;
      const float outer = 1.0f - SmoothStep(r_out - aa, r_out + aa, d);
      const float inner = SmoothStep(r_in - aa, r_in + aa, d);
      const float ring_a = outer * inner * opacity;
      const float fill_a = (1.0f - inner) * outer * opacity * (relleno_suave ? 0.24f : 0.45f);
      if (fill_a > 0.002f) {
        if (relleno_suave) {
          MezclarPixel(row + static_cast<size_t>(x) * 4, cr, cg, cb, fill_a);
        } else {
          MezclarPixel(row + static_cast<size_t>(x) * 4, 2, 8, 12, fill_a);
        }
      }
      if (ring_a > 0.002f) {
        MezclarPixel(row + static_cast<size_t>(x) * 4, cr, cg, cb, ring_a);
      }
    }
  }

  const float glyph_px = radius * 1.42f;
  const float baseline = cy + glyph_px * 0.34f;
  DibujarTextoAlineado(rgba, ancho, alto, font, letra, glyph_px, 0.0f,
                       cx, baseline, Alineacion::kCentro, cr, cg, cb, opacity, false);
}

// Draws an anti-aliased circular progress ring (or rotating spinner when `indeterminado == true`).
void DibujarProgresoCircular(uint8_t* rgba, uint32_t ancho, uint32_t alto,
                             const stbtt_fontinfo& font, float cx, float cy, float radius,
                             float progreso, bool indeterminado, float anim_fase) {
  const float thickness = std::max(4.0f, radius * 0.16f);
  const float r_out = radius;
  const float r_in = radius - thickness;
  const float aa = 1.15f;

  const int x0 = std::max(0, static_cast<int>(std::floor(cx - r_out - 2.0f)));
  const int x1 = std::min(static_cast<int>(ancho) - 1, static_cast<int>(std::ceil(cx + r_out + 2.0f)));
  const int y0 = std::max(0, static_cast<int>(std::floor(cy - r_out - 2.0f)));
  const int y1 = std::min(static_cast<int>(alto) - 1, static_cast<int>(std::ceil(cy + r_out + 2.0f)));

  const float p = Clamp01(progreso);
  const float sweep = indeterminado ? 0.28f : p;
  const float start_norm = indeterminado ? std::fmod(std::fabs(anim_fase), 1.0f) : 0.0f;

  for (int y = y0; y <= y1; ++y) {
    const float dy = static_cast<float>(y) + 0.5f - cy;
    uint8_t* row = rgba + static_cast<size_t>(y) * ancho * 4;
    for (int x = x0; x <= x1; ++x) {
      const float dx = static_cast<float>(x) + 0.5f - cx;
      const float d = std::sqrt(dx * dx + dy * dy);
      if (d > r_out + aa || d < r_in - aa) continue;
      const float outer = 1.0f - SmoothStep(r_out - aa, r_out + aa, d);
      const float inner = SmoothStep(r_in - aa, r_in + aa, d);
      const float ring_cov = outer * inner;
      if (ring_cov <= 0.002f) continue;

      // Subtle dark cyan background track
      MezclarPixel(row + static_cast<size_t>(x) * 4, 70, 145, 165, ring_cov * 0.22f);

      // Angle normalized to [0..1) starting at 12 o'clock clockwise
      float ang = std::atan2(dy, dx) + kPi * 0.5f;
      if (ang < 0.0f) ang += kTwoPi;
      float norm = ang / kTwoPi;
      float rel = norm - start_norm;
      if (rel < 0.0f) rel += 1.0f;

      if (rel <= sweep) {
        // Subtle glow gradient toward the leading tip of the arc
        const float tip = (sweep > 0.02f) ? Clamp01(rel / sweep) : 1.0f;
        const float cr = 76.0f + 56.0f * tip;
        const float cg = 186.0f + 44.0f * tip;
        const float cb = 208.0f + 36.0f * tip;
        MezclarPixel(row + static_cast<size_t>(x) * 4, cr, cg, cb, ring_cov * 0.96f);
      }
    }
  }

  if (!indeterminado) {
    char pct_buf[16];
    std::snprintf(pct_buf, sizeof(pct_buf), "%d%%", static_cast<int>(std::lround(p * 100.0f)));
    const float pct_px = radius * 0.62f;
    DibujarTextoAlineado(rgba, ancho, alto, font, pct_buf, pct_px, 0.0f,
                         cx, cy + pct_px * 0.34f, Alineacion::kCentro,
                         234, 244, 246, 0.96f, false);
  }
}

float DibujarAccionHorizontal(uint8_t* rgba, uint32_t ancho, uint32_t alto, const stbtt_fontinfo& font,
                              const char* boton, const char* etiqueta,
                              float text_px, float tracking, float left_x, float baseline_y,
                              uint8_t cr, uint8_t cg, uint8_t cb, float opacity, bool highlight_btn) {
  const float radius = text_px * 0.50f;
  const float gap = text_px * 0.36f;
  const float btn_cy = baseline_y - text_px * 0.33f;
  const uint8_t br = highlight_btn ? 95 : cr;
  const uint8_t bg = highlight_btn ? 210 : cg;
  const uint8_t bb = highlight_btn ? 232 : cb;
  DibujarBotonCirculo(rgba, ancho, alto, font, left_x + radius, btn_cy, radius, boton,
                      br, bg, bb, opacity, highlight_btn);
  const float tw = DibujarTextoAlineado(rgba, ancho, alto, font, etiqueta, text_px, tracking,
                                        left_x + radius * 2.0f + gap, baseline_y,
                                        Alineacion::kIzquierda, cr, cg, cb, opacity, true);
  return radius * 2.0f + gap + tw;
}

float MedirAccionHorizontal(const stbtt_fontinfo& font, const char* etiqueta,
                            float text_px, float tracking) {
  return text_px * 1.00f + text_px * 0.36f + MedirTexto(font, etiqueta, text_px, tracking);
}

}  // namespace

void RenderizarPantallaCarga(uint8_t* rgba, uint32_t ancho, uint32_t alto,
                             const ConfigPantallaCarga& cfg) {
  if (!rgba || !ancho || !alto) return;

  const float wf = static_cast<float>(ancho);
  const float hf = static_cast<float>(alto);
  const float inv_w = 1.0f / wf;
  const float inv_h = 1.0f / hf;
  const float aspect = wf * inv_h;

  // 1. Authentic Far Cry 3 symmetric Rorschach ink-mist backdrop.
  static constexpr float kBayer4[4][4] = {
      {-0.46875f,  0.03125f, -0.34375f,  0.15625f},
      { 0.28125f, -0.21875f,  0.40625f, -0.09375f},
      {-0.28125f,  0.21875f, -0.40625f,  0.09375f},
      { 0.46875f, -0.03125f,  0.34375f, -0.15625f},
  };

  constexpr int kNw = 160;
  constexpr int kNh = 90;
  std::vector<float> mist(kNw * kNh);
  std::vector<float> ink(kNw * kNh);
  for (int ny = 0; ny < kNh; ++ny) {
    const float v = (static_cast<float>(ny) + 0.5f) / static_cast<float>(kNh);
    for (int nx = 0; nx < kNw; ++nx) {
      const float u = (static_cast<float>(nx) + 0.5f) / static_cast<float>(kNw);
      const float su = std::fabs(u - 0.5f) * 2.0f;
      const float n1 = Fbm3(su * 3.1f + 1.4f, v * 2.6f + 0.8f);
      const float n2 = Fbm3(su * 5.8f + 4.2f, v * 4.9f + 2.7f);
      mist[ny * kNw + nx] = n1;
      const float dx = su * 1.15f;
      const float dy = (v - 0.47f) * 1.45f;
      const float radial = std::exp(-(dx * dx * 2.6f + dy * dy * 2.1f));
      ink[ny * kNw + nx] = SmoothStep(0.30f, 0.72f, n2 * 0.65f + n1 * 0.45f) * radial;
    }
  }

  auto sample_field = [&](const std::vector<float>& fld, float u, float v) -> float {
    const float fx = std::clamp(u * static_cast<float>(kNw) - 0.5f, 0.0f, static_cast<float>(kNw - 1));
    const float fy = std::clamp(v * static_cast<float>(kNh) - 0.5f, 0.0f, static_cast<float>(kNh - 1));
    const int x0 = static_cast<int>(fx);
    const int y0 = static_cast<int>(fy);
    const int x1 = std::min(x0 + 1, kNw - 1);
    const int y1 = std::min(y0 + 1, kNh - 1);
    const float tx = fx - static_cast<float>(x0);
    const float ty = fy - static_cast<float>(y0);
    const float a = fld[y0 * kNw + x0];
    const float b = fld[y0 * kNw + x1];
    const float c = fld[y1 * kNw + x0];
    const float d = fld[y1 * kNw + x1];
    return (a + (b - a) * tx) + ((c - a) + (a - b - c + d) * tx) * ty;
  };

  for (uint32_t y = 0; y < alto; ++y) {
    const float v = (static_cast<float>(y) + 0.5f) * inv_h;
    uint8_t* row = rgba + static_cast<size_t>(y) * ancho * 4;
    const float* bayer_row = kBayer4[y & 3];
    for (uint32_t x = 0; x < ancho; ++x) {
      const float u = (static_cast<float>(x) + 0.5f) * inv_w;
      const float su = std::fabs(u - 0.5f);
      const float m = sample_field(mist, u, v);
      const float b_ink = sample_field(ink, u, v);
      const float dx_g = (su - 0.14f) * aspect * 0.92f;
      const float dy_g = (v - 0.46f) * 1.15f;
      const float glow = std::exp(-(dx_g * dx_g + dy_g * dy_g) * 2.4f);
      const float vx = (u - 0.5f) * 1.95f;
      const float vy = (v - 0.5f) * 1.95f;
      const float vig = 1.0f - Clamp01((vx * vx + vy * vy) * 0.44f);
      const float crease = 1.0f - 0.34f * std::exp(-(su * su) * 950.0f);
      const float lum = (0.14f + 0.56f * glow * (0.55f + 0.75f * m) + 0.52f * b_ink) * vig * crease;
      float r = 1.5f + 16.0f * lum + 24.0f * b_ink * vig;
      float g = 5.5f + 62.0f * lum + 52.0f * b_ink * vig;
      float b = 8.5f + 80.0f * lum + 58.0f * b_ink * vig;
      const float dither = bayer_row[x & 3];
      row[x * 4 + 0] = static_cast<uint8_t>(std::clamp(r + dither, 0.0f, 255.0f));
      row[x * 4 + 1] = static_cast<uint8_t>(std::clamp(g + dither, 0.0f, 255.0f));
      row[x * 4 + 2] = static_cast<uint8_t>(std::clamp(b + dither, 0.0f, 255.0f));
      row[x * 4 + 3] = 0xFF;
    }
  }

  // 2. Dual fonts: Russo One (heavy distressed FC3 display titles) + PT Sans Narrow Bold (UI body).
  stbtt_fontinfo font_body{};
  stbtt_fontinfo font_display{};
  if (!stbtt_InitFont(&font_body, kPtSansNarrowBoldTtf,
                      stbtt_GetFontOffsetForIndex(kPtSansNarrowBoldTtf, 0))) {
    return;
  }
  if (!stbtt_InitFont(&font_display, kRussoOneTtf,
                      stbtt_GetFontOffsetForIndex(kRussoOneTtf, 0))) {
    font_display = font_body;
  }

  const float axis_left = wf * 0.486f;
  const float axis_right = wf * 0.514f;

  if (cfg.modo == ModoPantallaCarga::kInicio) {
    // --- SCREEN 1: Authentic FC3 Split-Axis Startup Screen ---
    // Distressed heavy display heading "ЗАПУСК" / "STARTING"
    const char* titulo = cfg.ruso ? "\xD0\x97\xD0\x90\xD0\x9F\xD0\xA3\xD0\xA1\xD0\x9A" : "STARTING";
    const float title_px = hf * 0.112f;
    DibujarTextoAlineado(rgba, ancho, alto, font_display, titulo, title_px, -title_px * 0.01f,
                         axis_left, hf * 0.492f, Alineacion::kDerecha,
                         224, 238, 242, 0.97f, true, /*grunge=*/true);

    // Version right below heading in muted cyan-slate display font
    char ver_line[64];
    if (cfg.ruso) {
      std::snprintf(ver_line, sizeof(ver_line), "\xD0\x92\xD0\x95\xD0\xA0\xD0\xA1\xD0\x98\xD0\xAF %s",
                    cfg.version_actual ? cfg.version_actual : "");
    } else {
      std::snprintf(ver_line, sizeof(ver_line), "VERSION %s",
                    cfg.version_actual ? cfg.version_actual : "");
    }
    const float sub_px = hf * 0.040f;
    DibujarTextoAlineado(rgba, ancho, alto, font_display, ver_line, sub_px, 0.0f,
                         axis_left, hf * 0.556f, Alineacion::kDerecha,
                         104, 158, 174, 0.82f, true, /*grunge=*/true);

    // Clean FC3 right info card (no redundant "FAR CRY 3 // SWITCH" or SD-card subtitle)
    const float card_x0 = axis_right;
    const float card_y0 = hf * 0.402f;
    const float card_x1 = wf * 0.810f;
    const float card_y1 = hf * 0.562f;
    DibujarRectRelleno(rgba, ancho, alto, card_x0, card_y0, card_x1, card_y1, 3, 14, 19, 0.64f);
    DibujarMarco(rgba, ancho, alto, card_x0, card_y0, card_x1, card_y1, 1.5f, 88, 170, 192, 0.24f);
    DibujarRectRelleno(rgba, ancho, alto, card_x0, card_y0, card_x0 + std::max(3.0f, wf * 0.0028f), card_y1,
                       76, 175, 196, 0.88f);

    const float pad_x = wf * 0.020f;
    if (cfg.estado == EstadoActualizacion::kDisponible && cfg.version_nueva && cfg.version_nueva[0]) {
      const char* hdr = cfg.ruso
          ? "\xD0\x94\xD0\x9E\xD0\xA1\xD0\xA2\xD0\xA3\xD0\x9F\xD0\x9D\xD0\x9E \xD0\x9E\xD0\x91\xD0\x9D\xD0\x9E\xD0\x92\xD0\x9B\xD0\x95\xD0\x9D\xD0\x98\xD0\x95"
          : "UPDATE AVAILABLE";
      DibujarTextoAlineado(rgba, ancho, alto, font_display, hdr, hf * 0.032f, 0.0f,
                           card_x0 + pad_x, card_y0 + hf * 0.068f, Alineacion::kIzquierda,
                           218, 210, 112, 0.96f, true, /*grunge=*/false);
      char body[128];
      if (cfg.ruso) {
        std::snprintf(body, sizeof(body), "\xD0\x92\xD0\xB5\xD1\x80\xD1\x81\xD0\xB8\xD1\x8F %s \xD0\xB3\xD0\xBE\xD1\x82\xD0\xBE\xD0\xB2\xD0\xB0 \xD0\xBA \xD1\x83\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD0\xBE\xD0\xB2\xD0\xBA\xD0\xB5",
                      cfg.version_nueva);
      } else {
        std::snprintf(body, sizeof(body), "Version %s is ready to install", cfg.version_nueva);
      }
      DibujarTextoAlineado(rgba, ancho, alto, font_body, body, hf * 0.036f, 0.4f,
                           card_x0 + pad_x, card_y0 + hf * 0.122f, Alineacion::kIzquierda,
                           228, 238, 242, 0.94f, false);
    } else {
      const char* body = cfg.ruso
          ? "\xD0\x98\xD0\xBD\xD0\xB8\xD1\x86\xD0\xB8\xD0\xB0\xD0\xBB\xD0\xB8\xD0\xB7\xD0\xB0\xD1\x86\xD0\xB8\xD1\x8F \xD0\xB8\xD0\xB3\xD1\x80\xD1\x8B..."
          : "Initializing game...";
      DibujarTextoAlineado(rgba, ancho, alto, font_body, body, hf * 0.044f, 0.6f,
                           card_x0 + pad_x, (card_y0 + card_y1) * 0.5f + hf * 0.014f, Alineacion::kIzquierda,
                           180, 224, 236, 0.94f, true);
    }

    // Bottom-right FC3-style button prompt bar: "(Y) УДЕРЖИВАЙТЕ ДЛЯ ОБНОВЛЕНИЯ"
    const float bar_px = hf * 0.032f;
    const float bar_track = bar_px * 0.04f;
    const char* y_lbl = cfg.ruso
        ? "\xD0\xA3\xD0\x94\xD0\x95\xD0\xA0\xD0\x96\xD0\x98\xD0\x92\xD0\x90\xD0\x99\xD0\xA2\xD0\x95 \xD0\x94\xD0\x9B\xD0\xAF \xD0\x9E\xD0\x91\xD0\x9D\xD0\x9E\xD0\x92\xD0\x9B\xD0\x95\xD0\x9D\xD0\x98\xD0\xAF"
        : "HOLD TO UPDATE";
    const float bar_w = MedirAccionHorizontal(font_body, y_lbl, bar_px, bar_track);
    DibujarAccionHorizontal(rgba, ancho, alto, font_body, "Y", y_lbl, bar_px, bar_track,
                            wf * 0.925f - bar_w, hf * 0.915f, 232, 240, 244, 0.94f, cfg.y_presionado);
    return;
  }

  // --- SCREEN 2: Authentic FC3 Jagged Dark Confirmation Modal ---
  const float modal_x0 = wf * 0.205f;
  const float modal_x1 = wf * 0.795f;
  const float modal_y0 = hf * 0.350f;
  const float modal_y1 = hf * 0.630f;
  const float unit = hf * 0.018f;
  DibujarPanelRotoFC3(rgba, ancho, alto, modal_x0, modal_y0, modal_x1, modal_y1, unit);

  // Left half: distressed Russo One FC3 heading "ОБНОВЛЕНИЕ" / "UPDATE"
  const char* titulo = cfg.ruso ? "\xD0\x9E\xD0\x91\xD0\x9D\xD0\x9E\xD0\x92\xD0\x9B\xD0\x95\xD0\x9D\xD0\x98\xD0\x95" : "UPDATE";
  const float m_title_px = hf * 0.058f;
  DibujarTextoAlineado(rgba, ancho, alto, font_display, titulo, m_title_px, -0.5f,
                       axis_left, modal_y0 + hf * 0.098f, Alineacion::kDerecha,
                       118, 198, 214, 0.98f, true, /*grunge=*/true);

  if (cfg.version_actual && cfg.version_actual[0]) {
    char vbuf[48];
    std::snprintf(vbuf, sizeof(vbuf), "v%s", cfg.version_actual);
    DibujarTextoAlineado(rgba, ancho, alto, font_display, vbuf, hf * 0.024f, 0.0f,
                         axis_left, modal_y0 + hf * 0.138f, Alineacion::kDerecha,
                         145, 176, 186, 0.74f, false);
  }

  // Right half: either circular progress ring (checking / downloading / extracting) OR message + inline buttons
  if (cfg.estado == EstadoActualizacion::kComprobando ||
      cfg.estado == EstadoActualizacion::kDescargando ||
      cfg.estado == EstadoActualizacion::kExtrayendo) {
    const float ring_r = hf * 0.056f;
    const float ring_cx = axis_right + ring_r + wf * 0.008f;
    const float ring_cy = (modal_y0 + modal_y1) * 0.5f;
    const bool indet = (cfg.estado == EstadoActualizacion::kComprobando);
    DibujarProgresoCircular(rgba, ancho, alto, font_display, ring_cx, ring_cy, ring_r,
                            cfg.progreso, indet, cfg.anim_fase);

    const float text_x = ring_cx + ring_r + wf * 0.022f;
    char line1[128] = {};
    char line2[128] = {};
    if (cfg.estado == EstadoActualizacion::kComprobando) {
      std::snprintf(line1, sizeof(line1), "%s",
                    cfg.ruso ? "\xD0\x9F\xD1\x80\xD0\xBE\xD0\xB2\xD0\xB5\xD1\x80\xD0\xBA\xD0\xB0 \xD0\xBE\xD0\xB1\xD0\xBD\xD0\xBE\xD0\xB2\xD0\xBB\xD0\xB5\xD0\xBD\xD0\xB8\xD0\xB9..."
                             : "Checking for updates...");
    } else if (cfg.estado == EstadoActualizacion::kDescargando) {
      if (cfg.ruso) {
        std::snprintf(line1, sizeof(line1), "\xD0\x97\xD0\xB0\xD0\xB3\xD1\x80\xD1\x83\xD0\xB7\xD0\xBA\xD0\xB0 %s",
                      cfg.version_nueva ? cfg.version_nueva : "");
        if (cfg.tamano_mb > 0) {
          std::snprintf(line2, sizeof(line2), "%u / %u \xD0\x9C\xD0\x91", cfg.descargado_mb, cfg.tamano_mb);
        }
      } else {
        std::snprintf(line1, sizeof(line1), "Downloading %s", cfg.version_nueva ? cfg.version_nueva : "");
        if (cfg.tamano_mb > 0) {
          std::snprintf(line2, sizeof(line2), "%u / %u MB", cfg.descargado_mb, cfg.tamano_mb);
        }
      }
    } else {
      std::snprintf(line1, sizeof(line1), "%s",
                    cfg.ruso ? "\xD0\xA3\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD0\xBE\xD0\xB2\xD0\xBA\xD0\xB0..." : "Installing...");
      std::snprintf(line2, sizeof(line2), "%s",
                    cfg.ruso ? "\xD0\x9F\xD1\x80\xD0\xBE\xD0\xB2\xD0\xB5\xD1\x80\xD0\xBA\xD0\xB0 SHA-256" : "Verifying SHA-256");
    }

    if (line2[0]) {
      DibujarTextoAlineado(rgba, ancho, alto, font_body, line1, hf * 0.036f, 0.4f,
                           text_x, ring_cy - hf * 0.006f, Alineacion::kIzquierda,
                           236, 244, 246, 0.96f, false);
      DibujarTextoAlineado(rgba, ancho, alto, font_body, line2, hf * 0.030f, 0.4f,
                           text_x, ring_cy + hf * 0.036f, Alineacion::kIzquierda,
                           122, 198, 214, 0.90f, false);
    } else {
      DibujarTextoAlineado(rgba, ancho, alto, font_body, line1, hf * 0.036f, 0.4f,
                           text_x, ring_cy + hf * 0.012f, Alineacion::kIzquierda,
                           236, 244, 246, 0.96f, false);
    }
  } else {
    const float msg_px = hf * 0.034f;
    const float msg_y = modal_y0 + hf * 0.092f;
    char status_buf[192] = {};
    uint8_t st_r = 236, st_g = 242, st_b = 244;

    switch (cfg.estado) {
      case EstadoActualizacion::kDisponible:
        if (cfg.tamano_mb > 0) {
          if (cfg.ruso) {
            std::snprintf(status_buf, sizeof(status_buf),
                          "\xD0\x94\xD0\xBE\xD1\x81\xD1\x82\xD1\x83\xD0\xBF\xD0\xBD\xD0\xB0 \xD0\xB2\xD0\xB5\xD1\x80\xD1\x81\xD0\xB8\xD1\x8F %s (%u \xD0\x9C\xD0\x91).\n\xD0\xA1\xD0\xBA\xD0\xB0\xD1\x87\xD0\xB0\xD1\x82\xD1\x8C?",
                          cfg.version_nueva ? cfg.version_nueva : "", cfg.tamano_mb);
          } else {
            std::snprintf(status_buf, sizeof(status_buf),
                          "Version %s available (%u MB).\nDownload now?",
                          cfg.version_nueva ? cfg.version_nueva : "", cfg.tamano_mb);
          }
        } else {
          if (cfg.ruso) {
            std::snprintf(status_buf, sizeof(status_buf),
                          "\xD0\x94\xD0\xBE\xD1\x81\xD1\x82\xD1\x83\xD0\xBF\xD0\xBD\xD0\xB0 \xD0\xB2\xD0\xB5\xD1\x80\xD1\x81\xD0\xB8\xD1\x8F %s.\n\xD0\xA3\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD0\xBE\xD0\xB2\xD0\xB8\xD1\x82\xD1\x8C?",
                          cfg.version_nueva ? cfg.version_nueva : "");
          } else {
            std::snprintf(status_buf, sizeof(status_buf),
                          "Version %s available.\nInstall now?",
                          cfg.version_nueva ? cfg.version_nueva : "");
          }
        }
        break;
      case EstadoActualizacion::kActualizado:
        std::snprintf(status_buf, sizeof(status_buf), "%s",
                      cfg.ruso ? "\xD0\xA3\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD0\xBE\xD0\xB2\xD0\xBB\xD0\xB5\xD0\xBD\xD0\xB0 \xD0\xBF\xD0\xBE\xD1\x81\xD0\xBB\xD0\xB5\xD0\xB4\xD0\xBD\xD1\x8F\xD1\x8F \xD0\xB2\xD0\xB5\xD1\x80\xD1\x81\xD0\xB8\xD1\x8F."
                               : "Already up to date.");
        st_r = 126; st_g = 216; st_b = 186;
        break;
      case EstadoActualizacion::kSinRed:
        std::snprintf(status_buf, sizeof(status_buf), "%s",
                      cfg.ruso ? "\xD0\x9D\xD0\xB5\xD1\x82 \xD0\xBF\xD0\xBE\xD0\xB4\xD0\xBA\xD0\xBB\xD1\x8E\xD1\x87\xD0\xB5\xD0\xBD\xD0\xB8\xD1\x8F \xD0\xBA \xD1\x81\xD0\xB5\xD1\x82\xD0\xB8."
                               : "No internet connection.");
        break;
      case EstadoActualizacion::kCompletado:
        if (cfg.ruso) {
          std::snprintf(status_buf, sizeof(status_buf),
                        "\xD0\x9E\xD0\xB1\xD0\xBD\xD0\xBE\xD0\xB2\xD0\xBB\xD0\xB5\xD0\xBD\xD0\xB8\xD0\xB5 %s \xD1\x83\xD1\x81\xD1\x82\xD0\xB0\xD0\xBD\xD0\xBE\xD0\xB2\xD0\xBB\xD0\xB5\xD0\xBD\xD0\xBE!\n\xD0\x97\xD0\xB0\xD0\xBF\xD1\x83\xD1\x81\xD1\x82\xD0\xB8\xD1\x82\xD0\xB5 \xD0\xB8\xD0\xB3\xD1\x80\xD1\x83 \xD1\x81\xD0\xBD\xD0\xBE\xD0\xB2\xD0\xB0.",
                        cfg.version_nueva ? cfg.version_nueva : "");
        } else {
          std::snprintf(status_buf, sizeof(status_buf), "Update %s installed!\nPlease relaunch the game.",
                        cfg.version_nueva ? cfg.version_nueva : "");
        }
        st_r = 126; st_g = 216; st_b = 186;
        break;
      case EstadoActualizacion::kError:
        if (cfg.error_texto && cfg.error_texto[0]) {
          std::snprintf(status_buf, sizeof(status_buf), "%s:\n%s",
                        cfg.ruso ? "\xD0\x9E\xD1\x88\xD0\xB8\xD0\xB1\xD0\xBA\xD0\xB0 \xD0\xBE\xD0\xB1\xD0\xBD\xD0\xBE\xD0\xB2\xD0\xBB\xD0\xB5\xD0\xBD\xD0\xB8\xD1\x8F" : "Update error",
                        cfg.error_texto);
        } else {
          std::snprintf(status_buf, sizeof(status_buf), "%s",
                        cfg.ruso ? "\xD0\x9D\xD0\xB5 \xD1\x83\xD0\xB4\xD0\xB0\xD0\xBB\xD0\xBE\xD1\x81\xD1\x8C \xD0\xBF\xD1\x80\xD0\xBE\xD0\xB2\xD0\xB5\xD1\x80\xD0\xB8\xD1\x82\xD1\x8C \xD0\xBE\xD0\xB1\xD0\xBD\xD0\xBE\xD0\xB2\xD0\xBB\xD0\xB5\xD0\xBD\xD0\xB8\xD1\x8F."
                                 : "Could not check for updates.");
        }
        st_r = 224; st_g = 88; st_b = 76;
        break;
      default:
        break;
    }

    if (status_buf[0]) {
      char* nl = std::strchr(status_buf, '\n');
      if (nl) {
        *nl = '\0';
        DibujarTextoAlineado(rgba, ancho, alto, font_body, status_buf, msg_px, 0.4f,
                             axis_right, msg_y, Alineacion::kIzquierda, st_r, st_g, st_b, 0.96f, false);
        DibujarTextoAlineado(rgba, ancho, alto, font_body, nl + 1, msg_px * 0.94f, 0.4f,
                             axis_right, msg_y + hf * 0.046f, Alineacion::kIzquierda,
                             158, 206, 218, 0.92f, false);
      } else {
        DibujarTextoAlineado(rgba, ancho, alto, font_body, status_buf, msg_px, 0.4f,
                             axis_right, msg_y, Alineacion::kIzquierda, st_r, st_g, st_b, 0.96f, false);
      }
    }

    const float btn_px = hf * 0.032f;
    const float btn_track = btn_px * 0.04f;
    const float btn_y = modal_y1 - hf * 0.042f;
    if (cfg.estado == EstadoActualizacion::kDisponible) {
      const char* lbl_upd = cfg.ruso ? "\xD0\x9E\xD0\x91\xD0\x9D\xD0\x9E\xD0\x92\xD0\x98\xD0\xA2\xD0\xAC" : "UPDATE";
      const char* lbl_skip = cfg.ruso ? "\xD0\x9D\xD0\x95 \xD0\xA1\xD0\x95\xD0\x99\xD0\xA7\xD0\x90\xD0\xA1" : "NOT NOW";
      const float w1 = DibujarAccionHorizontal(rgba, ancho, alto, font_body, "A", lbl_upd,
                                               btn_px, btn_track, axis_right, btn_y,
                                               242, 248, 250, 0.98f, false);
      DibujarAccionHorizontal(rgba, ancho, alto, font_body, "B", lbl_skip,
                              btn_px, btn_track, axis_right + w1 + wf * 0.032f, btn_y,
                              176, 196, 202, 0.80f, false);
    } else if (cfg.estado == EstadoActualizacion::kCompletado) {
      const char* lbl_exit = cfg.ruso ? "\xD0\x92\xD0\xAB\xD0\xA5\xD0\x9E\xD0\x94" : "EXIT";
      DibujarAccionHorizontal(rgba, ancho, alto, font_body, "A", lbl_exit,
                              btn_px, btn_track, axis_right, btn_y,
                              242, 248, 250, 0.98f, false);
    } else {
      const char* lbl_cont = cfg.ruso ? "\xD0\x9F\xD0\xA0\xD0\x9E\xD0\x94\xD0\x9E\xD0\x9B\xD0\x96\xD0\x98\xD0\xA2\xD0\xAC" : "CONTINUE";
      DibujarAccionHorizontal(rgba, ancho, alto, font_body, "B", lbl_cont,
                              btn_px, btn_track, axis_right, btn_y,
                              232, 240, 244, 0.94f, false);
    }
  }

  // Footer note aligned below the modal right column
  const char* footer = cfg.ruso
      ? "\xD0\xA1\xD0\xBE\xD1\x85\xD1\x80\xD0\xB0\xD0\xBD\xD0\xB5\xD0\xBD\xD0\xB8\xD1\x8F \xD0\xB8 \xD0\xBD\xD0\xB0\xD1\x81\xD1\x82\xD1\x80\xD0\xBE\xD0\xB9\xD0\xBA\xD0\xB8 \xD0\xBD\xD0\xB5 \xD0\xB8\xD0\xB7\xD0\xBC\xD0\xB5\xD0\xBD\xD1\x8F\xD1\x82\xD1\x81\xD1\x8F"
      : "Saves and settings will not change";
  DibujarTextoAlineado(rgba, ancho, alto, font_body, footer, hf * 0.026f, 0.3f,
                       axis_right, modal_y1 + hf * 0.055f, Alineacion::kIzquierda,
                       152, 182, 190, 0.72f, false);
}

}  // namespace rex::ui

#endif  // REX_PANTALLA_CARGA_IMPLEMENTATION

#endif  // FC3_GAME_BD
