// Authentic Far Cry 3: Blood Dragon startup loading screen. The settings menu (with the updater in it)
// that Y opens from here is rex/ui/bd_menu.h.
// Modeled directly on the real in-game Far Cry 3: Blood Dragon CRT terminal menu:
// - Deep CRT phosphor dark green-black screen (#030E07) with subtle scanlines & phosphor band
// - Plain background over the whole screen: the red corner of the reference shot is not part of the design (owner, 2026-12-23)
// - Top-left Eurostile-like geometric terminal header + glowing mint-green cursor block (#80FF98)
// - Left-aligned terminal menu list with solid phosphor mint-green highlight bar & black text
// - 100% procedural & license-free (zero Ubisoft assets; Play Bold font under SIL OFL 1.1).

#pragma once

#include <cstdint>

#include <rex/ui/bd_menu_textos.h>

namespace rex::ui::bd {

enum class ModoPantallaCarga : uint8_t {
  kInicio = 0,
  kActualizacion = 1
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
  bool ruso = false;                    // not used here: see idioma
  int idioma = rex::ui::bdmenu::kEn;    // the console's language (bdmenu::Idioma)
  const char* version_actual = "1.0";
  ModoPantallaCarga modo = ModoPantallaCarga::kInicio;
  EstadoActualizacion estado = EstadoActualizacion::kInactivo;
  const char* version_nueva = "";
  uint32_t tamano_mb = 0;
  uint32_t descargado_mb = 0;
  float progreso = 0.0f;
  float anim_fase = 0.0f;
  bool y_presionado = false;
  const char* error_texto = "";
};

void RenderizarPantallaCargaBD(uint8_t* rgba, uint32_t ancho, uint32_t alto,
                               const ConfigPantallaCarga& cfg);

}  // namespace rex::ui::bd

#if defined(REX_PANTALLA_CARGA_BD_IMPLEMENTATION)

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include <imstb_truetype.h>

#include <rex/ui/play_bold_ttf.h>
#include <rex/ui/play_regular_ttf.h>

namespace rex::ui::bd {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

inline float Clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

inline float SmoothStep(float edge0, float edge1, float x) {
  const float t = Clamp01((x - edge0) / (edge1 - edge0));
  return t * t * (3.0f - 2.0f * t);
}

inline void MezclarPixel(uint8_t* px, float r, float g, float b, float a) {
  if (a <= 0.0f) return;
  if (a > 1.0f) a = 1.0f;
  const float inv = 1.0f - a;
  px[0] = static_cast<uint8_t>(std::min(255.0f, px[0] * inv + r * a + 0.5f));
  px[1] = static_cast<uint8_t>(std::min(255.0f, px[1] * inv + g * a + 0.5f));
  px[2] = static_cast<uint8_t>(std::min(255.0f, px[2] * inv + b * a + 0.5f));
}

inline void SumarGlow(uint8_t* px, float r, float g, float b, float a) {
  if (a <= 0.0f) return;
  px[0] = static_cast<uint8_t>(std::min(255.0f, px[0] + r * a));
  px[1] = static_cast<uint8_t>(std::min(255.0f, px[1] + g * a));
  px[2] = static_cast<uint8_t>(std::min(255.0f, px[2] + b * a));
}

std::vector<int> DecodificarUtf8(const char* s) {
  std::vector<int> out;
  if (!s) return out;
  const auto* p = reinterpret_cast<const uint8_t*>(s);
  while (*p) {
    uint32_t cp = 0;
    if (*p < 0x80) cp = *p++;
    else if ((*p & 0xE0) == 0xC0 && p[1]) { cp = ((p[0] & 0x1Fu) << 6) | (p[1] & 0x3Fu); p += 2; }
    else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) { cp = ((p[0] & 0x0Fu) << 12) | ((p[1] & 0x3Fu) << 6) | (p[2] & 0x3Fu); p += 3; }
    else if ((*p & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) { cp = ((p[0] & 0x07u) << 18) | ((p[1] & 0x3Fu) << 12) | ((p[2] & 0x3Fu) << 6) | (p[3] & 0x3Fu); p += 4; }
    else { ++p; continue; }
    out.push_back(static_cast<int>(cp));
  }
  return out;
}

void DibujarRect(uint8_t* rgba, uint32_t ancho, uint32_t alto,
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

// Draws the signature Blood Dragon glowing mint-green CRT cursor block right after a header.
void DibujarCursorFosforo(uint8_t* rgba, uint32_t ancho, uint32_t alto,
                          float x0, float y0, float w, float h) {
  const float pad = 8.0f;
  const int ix0 = std::max(0, static_cast<int>(std::floor(x0 - pad)));
  const int iy0 = std::max(0, static_cast<int>(std::floor(y0 - pad)));
  const int ix1 = std::min(static_cast<int>(ancho) - 1, static_cast<int>(std::ceil(x0 + w + pad)));
  const int iy1 = std::min(static_cast<int>(alto) - 1, static_cast<int>(std::ceil(y0 + h + pad)));
  for (int y = iy0; y <= iy1; ++y) {
    uint8_t* row = rgba + static_cast<size_t>(y) * ancho * 4;
    const float py = static_cast<float>(y) + 0.5f;
    for (int x = ix0; x <= ix1; ++x) {
      const float px = static_cast<float>(x) + 0.5f;
      const float dx = std::max(0.0f, std::max(x0 - px, px - (x0 + w)));
      const float dy = std::max(0.0f, std::max(y0 - py, py - (y0 + h)));
      const float d = std::sqrt(dx * dx + dy * dy);
      if (d <= 0.0f) {
        MezclarPixel(row + static_cast<size_t>(x) * 4, 134, 255, 158, 0.98f);
      } else if (d < pad) {
        const float g = std::exp(-d * 0.48f) * 0.42f;
        SumarGlow(row + static_cast<size_t>(x) * 4, 120, 255, 150, g);
      }
    }
  }
}

struct GlifoRaster {
  int w = 0, h = 0;
  int xoff = 0, yoff = 0;
  int advance = 0;
  std::vector<uint8_t> bmp;
};

enum class Alineacion : uint8_t { kIzquierda = 0, kCentro = 1, kDerecha = 2 };

float DibujarTexto(uint8_t* rgba, uint32_t ancho, uint32_t alto, const stbtt_fontinfo& font,
                   const char* utf8, float pixel_height, float tracking_px,
                   float anchor_x, float baseline_y, Alineacion alin,
                   uint8_t cr, uint8_t cg, uint8_t cb, float opacity, bool phosphor_glow = false) {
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

  auto blit = [&](int dx_off, int dy_off, float tr, float tg, float tb, float op, bool add) {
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
          const float a = (static_cast<float>(src_row[col]) / 255.0f) * op;
          if (a > 0.002f) {
            if (add) SumarGlow(dst_row + static_cast<size_t>(px) * 4, tr, tg, tb, a);
            else MezclarPixel(dst_row + static_cast<size_t>(px) * 4, tr, tg, tb, a);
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

  if (phosphor_glow) {
    blit(0, 0, 110.0f, 255.0f, 150.0f, opacity * 0.16f, true);
  }
  blit(0, 0, static_cast<float>(cr), static_cast<float>(cg), static_cast<float>(cb), opacity, false);
  return total_w;
}

void DibujarBotonCirculo(uint8_t* rgba, uint32_t ancho, uint32_t alto, const stbtt_fontinfo& font,
                         float cx, float cy, float radius, const char* letra,
                         uint8_t cr, uint8_t cg, uint8_t cb, float opacity) {
  const float thickness = std::max(1.8f, radius * 0.15f);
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
      if (ring_a > 0.002f) {
        MezclarPixel(row + static_cast<size_t>(x) * 4, cr, cg, cb, ring_a);
      }
    }
  }
  const float glyph_px = radius * 1.38f;
  DibujarTexto(rgba, ancho, alto, font, letra, glyph_px, 0.0f,
               cx, cy + glyph_px * 0.35f, Alineacion::kCentro, cr, cg, cb, opacity, false);
}

// Draws a Blood Dragon left-aligned terminal menu row (selected = solid mint-green bar + black text).
void DibujarFilaMenuBD(uint8_t* rgba, uint32_t ancho, uint32_t alto, const stbtt_fontinfo& font,
                       float x0, float y_top, float bar_w, float bar_h,
                       const char* btn, const char* label, bool selected) {
  if (selected) {
    DibujarRect(rgba, ancho, alto, x0, y_top, x0 + bar_w, y_top + bar_h, 126, 255, 154, 0.98f);
  }
  const float text_px = bar_h * 0.62f;
  const float cy = y_top + bar_h * 0.5f;
  const float baseline = cy + text_px * 0.34f;
  const uint8_t tr = selected ? 5 : 232;
  const uint8_t tg = selected ? 18 : 244;
  const uint8_t tb = selected ? 9 : 235;
  float tx = x0 + bar_h * 0.34f;
  if (btn && btn[0]) {
    const float rad = text_px * 0.50f;
    DibujarBotonCirculo(rgba, ancho, alto, font, tx + rad, cy, rad, btn, tr, tg, tb, 0.98f);
    tx += rad * 2.0f + text_px * 0.42f;
  }
  DibujarTexto(rgba, ancho, alto, font, label, text_px, 0.8f, tx, baseline,
               Alineacion::kIzquierda, tr, tg, tb, 0.98f, !selected);
}

}  // namespace

void RenderizarPantallaCargaBD(uint8_t* rgba, uint32_t ancho, uint32_t alto,
                               const ConfigPantallaCarga& cfg) {
  if (!rgba || !ancho || !alto) return;

  const float wf = static_cast<float>(ancho);
  const float hf = static_cast<float>(alto);
  const float inv_w = 1.0f / wf;
  const float inv_h = 1.0f / hf;

  static constexpr float kBayer4[4][4] = {
      {-0.46875f,  0.03125f, -0.34375f,  0.15625f},
      { 0.28125f, -0.21875f,  0.40625f, -0.09375f},
      {-0.28125f,  0.21875f, -0.40625f,  0.09375f},
      { 0.46875f, -0.03125f,  0.34375f, -0.15625f},
  };

  // 1. Authentic Blood Dragon CRT phosphor dark green-black screen + subtle scanline band
  for (uint32_t y = 0; y < alto; ++y) {
    const float v = (static_cast<float>(y) + 0.5f) * inv_h;
    uint8_t* row = rgba + static_cast<size_t>(y) * ancho * 4;
    const float* bayer_row = kBayer4[y & 3];
    // Subtle CRT scanline + faint horizontal phosphor sweep band around v = 0.70 (just like in-game menu)
    const float scan = (y & 1) ? 0.94f : 1.0f;
    const float band = std::exp(-std::pow((v - 0.71f) * 8.5f, 2.0f));

    for (uint32_t x = 0; x < ancho; ++x) {
      const float u = (static_cast<float>(x) + 0.5f) * inv_w;

      // Subtle CRT corner darkening
      const float vx = (u - 0.5f) * 1.85f;
      const float vy = (v - 0.5f) * 1.85f;
      const float vig = 1.0f - Clamp01((vx * vx + vy * vy) * 0.22f);

      float r = (2.0f + 2.5f * band) * vig * scan;
      float g = (14.0f + 13.0f * band) * vig * scan;
      float b = (7.0f + 4.0f * band) * vig * scan;

      const float dither = bayer_row[x & 3];
      row[x * 4 + 0] = static_cast<uint8_t>(std::clamp(r + dither, 0.0f, 255.0f));
      row[x * 4 + 1] = static_cast<uint8_t>(std::clamp(g + dither, 0.0f, 255.0f));
      row[x * 4 + 2] = static_cast<uint8_t>(std::clamp(b + dither, 0.0f, 255.0f));
      row[x * 4 + 3] = 0xFF;
    }
  }

  // 2. Typography: Play Regular (Eurostile/VCR terminal headers & unselected items) + Play Bold (highlighted bar)
  stbtt_fontinfo font_bold{};
  stbtt_fontinfo font_reg{};
  if (!stbtt_InitFont(&font_bold, kPlayBoldTtf, stbtt_GetFontOffsetForIndex(kPlayBoldTtf, 0))) return;
  if (!stbtt_InitFont(&font_reg, kPlayRegularTtf, stbtt_GetFontOffsetForIndex(kPlayRegularTtf, 0))) {
    font_reg = font_bold;
  }

  const float left_x = wf * 0.065f;
  const float hdr_y = hf * 0.102f;
  const float hdr_px = hf * 0.044f;

  namespace txt = rex::ui::bdmenu;
  const int idioma = cfg.idioma >= 0 && cfg.idioma < txt::kIdiomas ? cfg.idioma : int(txt::kEn);
  char hdr[96];
  std::snprintf(hdr, sizeof(hdr), txt::kInicioTitulo.t[idioma], cfg.version_actual ? cfg.version_actual : "1.0");
  const float hw = DibujarTexto(rgba, ancho, alto, font_reg, hdr, hdr_px, 1.8f,
                                left_x, hdr_y, Alineacion::kIzquierda, 236, 246, 238, 0.98f, true);
  DibujarCursorFosforo(rgba, ancho, alto, left_x + hw + wf * 0.008f,
                       hdr_y - hdr_px * 0.72f, hdr_px * 0.34f, hdr_px * 0.74f);

  const float bar_w = wf * 0.365f;
  const float bar_h = hf * 0.046f;
  const float row1_y = hf * 0.205f;
  const float row_step = hf * 0.064f;
  char fila[96];
  if (cfg.estado == EstadoActualizacion::kDisponible && cfg.version_nueva && cfg.version_nueva[0]) {
    std::snprintf(fila, sizeof(fila), txt::kInicioVersion.t[idioma], cfg.version_nueva);
  } else {
    std::snprintf(fila, sizeof(fila), "%s", txt::kInicioCarga.t[idioma]);
  }
  DibujarFilaMenuBD(rgba, ancho, alto, font_bold, left_x, row1_y, bar_w, bar_h, nullptr, fila, true);
  DibujarFilaMenuBD(rgba, ancho, alto, font_reg, left_x, row1_y + row_step, bar_w, bar_h, "Y",
                    txt::kInicioMenu.t[idioma], false);
}

}  // namespace rex::ui::bd

#endif
