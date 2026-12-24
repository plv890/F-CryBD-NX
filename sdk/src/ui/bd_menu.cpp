// Blood Dragon settings menu: see rex/ui/bd_menu.h.
#if defined(FC3_GAME_BD)
#include <rex/ui/bd_menu.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wunused-function"
#endif
#include <imstb_truetype.h>

#include <rex/ui/play_bold_ttf.h>
#include <rex/ui/play_regular_ttf.h>

namespace rex::ui::bdmenu {
namespace {

constexpr float kPi = 3.14159265f;

struct Color {
  uint8_t r, g, b;
};
constexpr Color kFondo{0, 16, 9}, kMenta{131, 231, 162}, kOscuro{0, 18, 8}, kTexto{190, 239, 207}, kBorde{106, 173, 133},
    kMarco{112, 189, 137}, kTituloC{159, 245, 186}, kFraseC{187, 248, 204}, kRejilla{69, 132, 88}, kRojo{255, 92, 92},
    kAmbar{255, 190, 92};

struct P {
  float x, y;
};

std::string F(const char* f, ...) {
  char b[768];
  va_list ap;
  va_start(ap, f);
  std::vsnprintf(b, sizeof b, f, ap);
  va_end(ap);
  return b;
}

std::string Tam(uint64_t bytes, int idioma) {
  static const char* const kKb[] = {"KB", "КБ", "Ko", "KB", "KB", "KB"};
  static const char* const kMb[] = {"MB", "МБ", "Mo", "MB", "MB", "MB"};
  static const char* const kGb[] = {"GB", "ГБ", "Go", "GB", "GB", "GB"};
  if (bytes < 1024 * 1024) return F("%u %s", unsigned((bytes + 1023) / 1024), kKb[idioma]);
  if (bytes < 1024ull * 1024 * 1024) return F("%.1f %s", bytes / 1048576.0, kMb[idioma]);
  return F("%.1f %s", bytes / 1073741824.0, kGb[idioma]);
}

int Utf8(const char*& s) {
  const auto* p = reinterpret_cast<const uint8_t*>(s);
  int n = 1, cp = p[0];
  if (p[0] >= 0xE0 && p[1] && p[2]) cp = ((p[0] & 15) << 12) | ((p[1] & 63) << 6) | (p[2] & 63), n = 3;
  else if (p[0] >= 0xC0 && p[1]) cp = ((p[0] & 31) << 6) | (p[1] & 63), n = 2;
  s += n;
  return cp;
}

float Ruido(int i) {
  const uint32_t h = uint32_t(i) * 2654435761u;
  return float((h >> 12) & 1023) / 1023.0f;
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------
// Drawing. Every coordinate is in a 1280x720 picture; S scales it to the real one.
struct Menu::Pintor {
  struct Glifo {
    int w = 0, h = 0, x = 0, y = 0;
    float avance = 0;
    std::vector<uint8_t> bmp;
  };
  stbtt_fontinfo fuente[2];
  std::map<uint64_t, Glifo> glifos;
  std::vector<uint8_t> fondo;
  std::vector<float> fila;
  uint32_t fw = 0, fh = 0;
  uint8_t* px = nullptr;
  int W = 0, H = 0;
  float S = 1;
  int cx0 = 0, cy0 = 0, cx1 = 0, cy1 = 0;
  std::string problema;

  Pintor() {
    stbtt_InitFont(&fuente[0], kPlayRegularTtf, stbtt_GetFontOffsetForIndex(kPlayRegularTtf, 0));
    stbtt_InitFont(&fuente[1], kPlayBoldTtf, stbtt_GetFontOffsetForIndex(kPlayBoldTtf, 0));
  }

  void Recorte(float x0, float y0, float x1, float y1) {
    cx0 = std::max(0, int(x0 * S)), cy0 = std::max(0, int(y0 * S));
    cx1 = std::min(W, int(x1 * S)), cy1 = std::min(H, int(y1 * S));
  }
  void Tapar(float x0, float y0, float x1, float y1) {  // back to the still part
    const int a0 = std::max(0, int(std::lround(x0 * S))), b0 = std::max(0, int(std::lround(y0 * S)));
    const int a1 = std::min(W, int(std::lround(x1 * S))), b1 = std::min(H, int(std::lround(y1 * S)));
    if (a1 <= a0) return;
    for (int y = b0; y < b1; ++y) std::memcpy(px + (size_t(y) * W + a0) * 4, &fondo[(size_t(y) * W + a0) * 4], size_t(a1 - a0) * 4);
  }
  void SinRecorte() { cx0 = cy0 = 0, cx1 = W, cy1 = H; }

  void Mezcla(int x, int y, Color c, float a) {
    if (a <= 0.004f) return;
    const int k = a >= 1 ? 256 : int(a * 256);
    uint8_t* d = px + (size_t(y) * W + x) * 4;
    d[0] = uint8_t(d[0] + ((c.r - d[0]) * k >> 8));
    d[1] = uint8_t(d[1] + ((c.g - d[1]) * k >> 8));
    d[2] = uint8_t(d[2] + ((c.b - d[2]) * k >> 8));
  }

  void Rect(float x0, float y0, float x1, float y1, Color c, float a = 1) {
    const int a0 = std::max(cx0, int(std::lround(x0 * S))), b0 = std::max(cy0, int(std::lround(y0 * S)));
    const int a1 = std::min(cx1, int(std::lround(x1 * S))), b1 = std::min(cy1, int(std::lround(y1 * S)));
    for (int y = b0; y < b1; ++y)
      for (int x = a0; x < a1; ++x) Mezcla(x, y, c, a);
  }
  void Marco(float x0, float y0, float x1, float y1, Color c, float g = 1, float a = 1) {
    Rect(x0, y0, x1, y0 + g, c, a);
    Rect(x0, y1 - g, x1, y1, c, a);
    Rect(x0, y0 + g, x0 + g, y1 - g, c, a);
    Rect(x1 - g, y0 + g, x1, y1 - g, c, a);
  }

  void Poli(const P* v, int n, Color c, float a = 1) {
    float ymin = 1e9f, ymax = -1e9f;
    for (int i = 0; i < n; ++i) ymin = std::min(ymin, v[i].y * S), ymax = std::max(ymax, v[i].y * S);
    const int y0 = std::max(cy0, int(std::floor(ymin))), y1 = std::min(cy1, int(std::ceil(ymax)));
    if (cx1 <= cx0) return;
    constexpr int kSub = 4;
    for (int y = y0; y < y1; ++y) {
      fila.assign(size_t(cx1 - cx0) + 1, 0.0f);
      int lo = cx1, hi = cx0;
      for (int s = 0; s < kSub; ++s) {
        const float sy = y + (s + 0.5f) / kSub;
        float cruces[16];
        int k = 0;
        for (int i = 0; i < n && k < 16; ++i) {
          const float ay = v[i].y * S, by = v[(i + 1) % n].y * S;
          if ((ay <= sy) == (by <= sy)) continue;
          const float ax = v[i].x * S, bx = v[(i + 1) % n].x * S;
          cruces[k++] = ax + (sy - ay) * (bx - ax) / (by - ay);
        }
        std::sort(cruces, cruces + k);
        for (int i = 0; i + 1 < k; i += 2) {
          const float x0 = std::max(cruces[i], float(cx0)), x1 = std::min(cruces[i + 1], float(cx1));
          if (x1 <= x0) continue;
          const int i0 = int(x0), i1 = std::min(int(x1), cx1 - 1);
          lo = std::min(lo, i0), hi = std::max(hi, i1);
          for (int x = i0; x <= i1; ++x)
            fila[x - cx0] += (std::min(x1, x + 1.0f) - std::max(x0, float(x))) / kSub;
        }
      }
      for (int x = lo; x <= hi && x < cx1; ++x) Mezcla(x, y, c, std::min(1.0f, fila[x - cx0]) * a);
    }
  }
  void Poli(std::initializer_list<P> v, Color c, float a = 1) { Poli(v.begin(), int(v.size()), c, a); }
  void Linea(float x0, float y0, float x1, float y1, float g, Color c, float a = 1) {
    const float dx = x1 - x0, dy = y1 - y0, l = std::sqrt(dx * dx + dy * dy);
    if (l < 0.01f) return;
    const float nx = -dy / l * g * 0.5f, ny = dx / l * g * 0.5f;
    Poli({{x0 + nx, y0 + ny}, {x1 + nx, y1 + ny}, {x1 - nx, y1 - ny}, {x0 - nx, y0 - ny}}, c, a);
  }
  void Contorno(std::initializer_list<P> v, float g, Color c, float a = 1) {
    const P* p = v.begin();
    const int n = int(v.size());
    for (int i = 0; i < n; ++i) Linea(p[i].x, p[i].y, p[(i + 1) % n].x, p[(i + 1) % n].y, g, c, a);
  }
  void Flecha(float x0, float y0, float x1, float y1, float g, Color c, float a = 1) {
    const float dx = x1 - x0, dy = y1 - y0, l = std::max(0.01f, std::sqrt(dx * dx + dy * dy));
    const float ux = dx / l, uy = dy / l, k = g * 2.6f;
    Linea(x0, y0, x1 - ux * k, y1 - uy * k, g, c, a);
    Poli({{x1, y1}, {x1 - ux * k * 1.3f - uy * k, y1 - uy * k * 1.3f + ux * k},
          {x1 - ux * k * 1.3f + uy * k, y1 - uy * k * 1.3f - ux * k}}, c, a);
  }
  // g = 0: filled; otherwise a ring of that width inside r
  void Circulo(float x, float y, float r, Color c, float g = 0, float a = 1) {
    const float X = x * S, Y = y * S, R = r * S, G = g * S;
    const int x0 = std::max(cx0, int(X - R - 1)), x1 = std::min(cx1, int(X + R + 2));
    const int y0 = std::max(cy0, int(Y - R - 1)), y1 = std::min(cy1, int(Y + R + 2));
    for (int j = y0; j < y1; ++j)
      for (int i = x0; i < x1; ++i) {
        const float dx = i + 0.5f - X, dy = j + 0.5f - Y, d = std::sqrt(dx * dx + dy * dy);
        float k = std::clamp(R - d + 0.5f, 0.0f, 1.0f);
        if (g > 0) k *= std::clamp(d - (R - G) + 0.5f, 0.0f, 1.0f);
        Mezcla(i, j, c, k * a);
      }
  }
  // A picture given by a function of the point, in blocks of `bloque` units (0: every pixel)
  template <class Fn>
  void Campo(float x0, float y0, float x1, float y1, float bloque, Color c, Fn f) {
    const int a0 = std::max(cx0, int(x0 * S)), b0 = std::max(cy0, int(y0 * S));
    const int a1 = std::min(cx1, int(x1 * S)), b1 = std::min(cy1, int(y1 * S));
    const int paso = std::max(1, int(std::lround(bloque * S)));
    for (int y = b0; y < b1; y += paso)
      for (int x = a0; x < a1; x += paso) {
        const float v = f((x + paso * 0.5f) / S, (y + paso * 0.5f) / S);
        if (v <= 0.004f) continue;
        for (int j = y; j < std::min(b1, y + paso); ++j)
          for (int i = x; i < std::min(a1, x + paso); ++i) Mezcla(i, j, c, v);
      }
  }

  const Glifo& G(int f, int cp, float tam) {
    const int alto = std::max(4, int(std::lround(tam * S)));
    const uint64_t k = (uint64_t(f) << 48) | (uint64_t(alto) << 32) | uint32_t(cp);
    auto it = glifos.find(k);
    if (it != glifos.end()) return it->second;
    Glifo g;
    const int id = stbtt_FindGlyphIndex(&fuente[f], cp);
    if (!id && cp != ' ') problema = F("no glyph U+%04X", cp);
    const float e = stbtt_ScaleForPixelHeight(&fuente[f], float(alto));
    int av, lsb, x0, y0, x1, y1;
    stbtt_GetGlyphHMetrics(&fuente[f], id, &av, &lsb);
    g.avance = av * e / S;
    stbtt_GetGlyphBitmapBox(&fuente[f], id, e, e, &x0, &y0, &x1, &y1);
    g.w = x1 - x0, g.h = y1 - y0, g.x = x0, g.y = y0;
    if (g.w > 0 && g.h > 0) {
      g.bmp.resize(size_t(g.w) * g.h);
      stbtt_MakeGlyphBitmap(&fuente[f], g.bmp.data(), g.w, g.h, g.w, e, e, id);
    }
    return glifos.emplace(k, std::move(g)).first->second;
  }
  // Digits all take the width of 0, so changing numbers do not shake.
  float Avance(int f, int cp, float tam) { return G(f, cp >= '0' && cp <= '9' ? '0' : cp, tam).avance; }
  float Ancho(const char* s, float tam, int f = 0) {
    float w = 0;
    while (*s) w += Avance(f, Utf8(s), tam);
    return w;
  }
  // al: 0 left, 1 centre, 2 right. y is the baseline.
  float Txt(const char* s, float x, float y, float tam, Color c, int al = 0, int f = 0, float a = 1) {
    const float w = Ancho(s, tam, f);
    x -= al == 1 ? w * 0.5f : al == 2 ? w : 0;
    const int by = int(std::lround(y * S));
    while (*s) {
      const int cp = Utf8(s);
      const Glifo& g = G(f, cp, tam);
      const float av = Avance(f, cp, tam);
      const int gx = int(std::lround((x + (av - g.avance) * 0.5f) * S)) + g.x, gy = by + g.y;
      for (int j = std::max(0, cy0 - gy); j < g.h && gy + j < cy1; ++j)
        for (int i = std::max(0, cx0 - gx); i < g.w && gx + i < cx1; ++i)
          if (const uint8_t k = g.bmp[size_t(j) * g.w + i]) Mezcla(gx + i, gy + j, c, k / 255.0f * a);
      x += av;
    }
    return w;
  }
  float TxtMax(const char* s, float x, float y, float tam, float max, Color c, int al = 0, int f = 0, float a = 1) {
    const float w = Ancho(s, tam, f);
    if (w > max) problema = F("too wide (%.0f > %.0f): %s", w, max, s);
    return Txt(s, x, y, tam, c, al, f, a);
  }
  // Breaks at spaces and \n (long paths break anywhere); returns the lines used.
  int Parrafo(const char* s, float x, float y, float ancho, float tam, float paso, int max, Color c, int al = 0) {
    std::vector<std::string> lineas;
    std::string linea, palabra;
    auto cerrar_palabra = [&] {
      if (palabra.empty()) return;
      const std::string junta = linea.empty() ? palabra : linea + " " + palabra;
      if (Ancho(junta.c_str(), tam) <= ancho) {
        linea = junta;
      } else {
        if (!linea.empty()) lineas.push_back(linea);
        linea.clear();
        while (Ancho(palabra.c_str(), tam) > ancho) {
          size_t n = palabra.size();
          while (n > 1 && (Ancho(palabra.substr(0, n).c_str(), tam) > ancho || (uint8_t(palabra[n]) & 0xC0) == 0x80)) --n;
          lineas.push_back(palabra.substr(0, n));
          palabra.erase(0, n);
        }
        linea = palabra;
      }
      palabra.clear();
    };
    for (; *s; ++s) {
      if (*s == ' ') cerrar_palabra();
      else if (*s == '\n') cerrar_palabra(), lineas.push_back(linea), linea.clear();
      else palabra += *s;
    }
    cerrar_palabra();
    if (!linea.empty()) lineas.push_back(linea);
    if (int(lineas.size()) > max) problema = F("%d lines, %d fit: %s", int(lineas.size()), max, lineas[0].c_str());
    for (size_t i = 0; i < lineas.size() && int(i) < max; ++i) Txt(lineas[i].c_str(), x, y + paso * i, tam, c, al);
    return std::min(int(lineas.size()), max);
  }
  // A key in the bottom line, drawn right to left; returns the new right edge.
  float Tecla(const char* tecla, const char* texto, float derecha, float y, float a = 1) {
    const float w = Ancho(texto, 19);
    Txt(texto, derecha - w, y, 19, kTexto, 0, 0, a);
    float x = derecha - w - 9;
    const float ancho = std::strlen(tecla) == 1 ? 24 : Ancho(tecla, 14, 1) + 16;
    if (std::strlen(tecla) == 1) {
      Circulo(x - 12, y - 6.5f, 12, kTexto, 1.6f, a);
      if (tecla[0] == '+') {
        Rect(x - 18, y - 7.5f, x - 6, y - 5.5f, kTexto, a);
        Rect(x - 13, y - 12.5f, x - 11, y - 0.5f, kTexto, a);
      } else {
        Txt(tecla, x - 12, y - 1, 16, kTexto, 1, 1, a);
      }
    } else {
      Marco(x - ancho, y - 18, x, y + 5, kTexto, 1.5f, a);
      Txt(tecla, x - ancho * 0.5f, y - 1.5f, 14, kTexto, 1, 1, a);
    }
    return x - ancho - 26;
  }

  // The skull of the first two pictures: signed distance, negative inside the bone.
  static float Craneo(float x, float y) {  // about -1..1 both ways
    auto elipse = [](float x, float y, float cx, float cy, float rx, float ry) {
      const float dx = (x - cx) / rx, dy = (y - cy) / ry;
      return (std::sqrt(dx * dx + dy * dy) - 1) * std::min(rx, ry);
    };
    const float ax = std::fabs(x);
    float d = std::min(elipse(x, y, 0, -0.25f, 0.78f, 0.68f), std::max(ax - 0.42f, std::fabs(y - 0.55f) - 0.33f));
    d = std::max(d, -elipse(ax, y, 0.33f, -0.12f, 0.21f, 0.19f));                                   // eyes
    d = std::max(d, -std::max(std::fabs(y - 0.24f) - 0.11f, ax * 1.4f - (y - 0.10f) * 0.8f));       // nose
    const float diente = std::fabs(std::fmod(ax + 0.07f, 0.14f) - 0.07f);
    d = std::max(d, -std::max(0.022f - diente > 0 ? diente - 0.022f : diente - 0.022f, 0.52f - y));  // teeth
    return d;
  }

  // The Neon landscape shown on the screens: sun, hills and grid. 0..1
  static float Paisaje(float u, float v) {
    const float monte = 0.56f - 0.24f * std::fabs(std::sin(u * 7.1f)) * (0.35f + 0.65f * std::fabs(std::sin(u * 3.3f + 0.7f)));
    if (v > 0.6f) {
      const float k = (v - 0.6f) / 0.4f, x = (u - 0.5f) * 7 / (0.22f + k), f = std::sqrt(k) * 6;
      const float l1 = std::fabs(x - std::round(x)) * (0.22f + k) / 7, l2 = std::fabs(f - std::round(f)) * std::sqrt(k) / 3;
      return l1 < 0.004f || l2 < 0.018f ? 0.75f : 0.07f;
    }
    if (v > monte) return std::fabs(v - monte) < 0.018f ? 0.95f : 0.16f;
    const float dx = (u - 0.5f) * 1.78f, dy = v - 0.34f, r = std::sqrt(dx * dx + dy * dy);
    if (r < 0.24f) return (dy > 0 && std::fmod(dy, 0.055f) < 0.018f) ? 0.05f : 0.75f;
    return 0.03f;
  }

  void Mando(float x, float y, float e, float giro, bool zl_marcado, bool zl_lleno) {
    const float c = std::cos(giro), s = std::sin(giro);
    auto R = [&](float px, float py) { return P{x + (px * c - py * s) * e, y + (px * s + py * c) * e}; };
    const P cuerpo[] = {R(-70, -38), R(70, -38), R(92, -22), R(108, 44), R(92, 58), R(74, 50), R(52, 18), R(-52, 18),
                        R(-74, 50), R(-92, 58), R(-108, 44), R(-92, -22)};
    Poli(cuerpo, 12, kFondo, 0.85f);
    for (int i = 0; i < 12; ++i) Linea(cuerpo[i].x, cuerpo[i].y, cuerpo[(i + 1) % 12].x, cuerpo[(i + 1) % 12].y, 2.5f, kMenta);
    const P zl[] = {R(-72, -42), R(-30, -42), R(-34, -58), R(-64, -58)};
    const P zr[] = {R(72, -42), R(30, -42), R(34, -58), R(64, -58)};
    if (zl_lleno) Poli(zl, 4, kMenta);
    for (int i = 0; i < 4; ++i) {
      Linea(zl[i].x, zl[i].y, zl[(i + 1) % 4].x, zl[(i + 1) % 4].y, zl_marcado ? 3 : 1.5f, zl_marcado ? kMenta : kBorde);
      Linea(zr[i].x, zr[i].y, zr[(i + 1) % 4].x, zr[(i + 1) % 4].y, 1.5f, kBorde);
    }
    if (zl_marcado) {
      const P t = R(-49, -46);
      Txt("ZL", t.x, t.y, 13 * e, zl_lleno ? kOscuro : kMenta, 1, 1);
    }
    const P l = R(-56, -12), r = R(30, 4), b = R(58, -12), d = R(-30, 4);
    Circulo(l.x, l.y, 13 * e, kMenta, 2);
    Circulo(r.x, r.y, 13 * e, kMenta, 2);
    for (int i = 0; i < 4; ++i) {
      const float a = i * kPi / 2;
      const P q = R(58 + 11 * std::cos(a), -12 + 11 * std::sin(a));
      Circulo(q.x, q.y, 4.5f * e, kMenta, 1.5f);
    }
    const P d1 = R(-40, 4), d2 = R(-20, 4), d3 = R(-30, -6), d4 = R(-30, 14);
    Linea(d1.x, d1.y, d2.x, d2.y, 5 * e, kBorde);
    Linea(d3.x, d3.y, d4.x, d4.y, 5 * e, kBorde);
    (void)b, (void)d;
  }
  void Mira(float x, float y, Color c) {
    Circulo(x, y, 15, c, 2);
    Linea(x - 24, y, x - 8, y, 2, c), Linea(x + 8, y, x + 24, y, 2, c);
    Linea(x, y - 24, x, y - 8, 2, c), Linea(x, y + 8, x, y + 24, 2, c);
    Circulo(x, y, 2, c);
  }
  void Tarjeta(float x, float y, float e, float a = 1) {  // SD card, 100x130
    Poli({{x, y}, {x + 72 * e, y}, {x + 100 * e, y + 28 * e}, {x + 100 * e, y + 130 * e}, {x, y + 130 * e}}, kFondo, a);
    Contorno({{x, y}, {x + 72 * e, y}, {x + 100 * e, y + 28 * e}, {x + 100 * e, y + 130 * e}, {x, y + 130 * e}}, 2.5f, kMenta, a);
    for (int i = 0; i < 5; ++i) Rect(x + (10 + i * 12) * e, y + 9 * e, x + (17 + i * 12) * e, y + 27 * e, kMenta, a * 0.8f);
    Txt("SD", x + 50 * e, y + 118 * e, 24 * e, kMenta, 1, 1, a);
  }
  void Hoja(float x, float y, float w, float h, float a = 1) {
    Poli({{x, y}, {x + w - 16, y}, {x + w, y + 16}, {x + w, y + h}, {x, y + h}}, kFondo, a);
    Contorno({{x, y}, {x + w - 16, y}, {x + w, y + 16}, {x + w, y + h}, {x, y + h}}, 2, kMenta, a);
  }
};

// ---------------------------------------------------------------------------------------------------------------------
Menu::Menu(int idioma, const Ajustes& actuales, Anfitrion& anfitrion)
    : p_(new Pintor), h_(anfitrion), idioma_(idioma < 0 || idioma >= kIdiomas ? int(kEn) : idioma), a_(actuales),
      guardados_(actuales), version_(anfitrion.Version()), anterior_(anfitrion.VersionAnterior()),
      auto_(std::clamp(anfitrion.IdiomaConsola(), 1, 6)) {
  for (int i = 0; i < kPestanas; ++i) recordada_[i] = kFilaPrimera[i];
}
Menu::~Menu() = default;

bool Menu::Activa(int f) const {
  if (f == kNitidez) return a_.v[kFsr];
  if (f == kGiroSens || f == kInvX || f == kInvY) return a_.v[kGiro];
  if (f == kVibraFuerza) return a_.v[kVibra];
  return true;  // "previous version" stays reachable so its picture says why it cannot be used
}

std::string Menu::TextoValor(int f) const {
  const int v = a_.v[f];
  switch (f) {
    case kNitidez: case kGiroSens: case kZona: case kVibraFuerza: return F("%d%%", v);
    case kAniso: return v ? F("%d×", kAnisoValor[v]) : T(kNo);
    case kPortatil: return F(a_.v[kDinamica] ? T(kHasta) : "%s", F("%dp", kPortatilP[v]).c_str());
    case kDock: return F(a_.v[kDinamica] ? T(kHasta) : "%s", F("%dp", kDockP[v]).c_str());
    case kLimite: return v ? T(kSinLimite) : "30 FPS";
    case kGiro: return v == 0 ? T(kNo) : v == 1 ? T(kConZl) : T(kSiempre);
    case kDistribucion: return v ? "Xbox" : "Nintendo";
    case kIdiomaJuego: return v ? kNombreIdioma[v] : F("%s (%s)", T(kAuto), kNombreIdioma[auto_]);
    case kTelemetria: return v ? T(kLocal) : T(kNo);
    case kRegistro: return v == 0 ? T(kNo) : v == 1 ? T(kErrores) : T(kUnaVez);
    case kActualizar: case kCopia: case kCache: case kAnterior: case kCarpeta: return "›";
    default: return v ? T(kSi) : T(kNo);
  }
}

const char* Menu::Frase(int f) const { return f == kRegistro ? T(kFraseRegistro[a_.v[f]]) : T(kFrase[f]); }

std::string Menu::Nota(int f) const {
  const bool dock = h_.EnDock();
  switch (f) {
    case kFsr: case kNitidez: return !dock || a_.v[kDock] == 2 ? T(kNotaFsr) : "";
    case kPortatil: return a_.v[kDinamica] ? T(kNotaDinamica) : "";
    case kDock: return a_.v[kDock] ? T(kNotaResAlta) : a_.v[kDinamica] ? T(kNotaDinamica) : "";
    case kDinamica: return T(kNotaDinamica);
    case kLimite: return T(kNotaLimite);
    case kGiro: case kGiroSens: case kInvX: case kInvY: return a_.v[kGiro] ? T(kNotaGiro) : "";
    case kDistribucion: return a_.v[f] ? T(kNotaXbox) : T(kNotaNintendo);
    case kZona: return T(kNotaZona);
    case kIdiomaJuego: return a_.v[f] ? "" : F(T(kNotaAuto), kNombreIdioma[auto_]);
    case kActualizar: return F(T(nueva_.empty() ? kNotaVersion : kNotaVersionNueva), version_.c_str(), nueva_.c_str());
    case kAnterior: return anterior_.empty() ? T(kNotaSinAnterior) : F(T(kNotaVersiones), version_.c_str(), anterior_.c_str());
    case kTelemetria: return T(kNotaTelemetria);
    case kRegistro: return a_.v[f] ? T(kNotaRegistro) : "";
    case kFallos: return T(kNotaFallos);
    default: return "";
  }
}

void Menu::IrA(int f) {
  for (int i = 0; i < kPestanas; ++i)
    if (f >= kFilaPrimera[i] && f < kFilaPrimera[i + 1]) pestana_ = i;
  recordada_[pestana_] = fila_ = f;
}

void Menu::Mover(int d) {
  const int a = kFilaPrimera[pestana_], n = kFilaPrimera[pestana_ + 1] - a;
  int f = fila_;
  do f = a + (f - a + d + n) % n;
  while (!Activa(f));
  recordada_[pestana_] = fila_ = f;
}

void Menu::Cambiar(int d) {
  int& v = a_.v[fila_];
  const int antes = v;
  auto lista = [&](int n) { v = (v + d + n) % n; };
  auto escala = [&](int min, int max, int paso) { v = std::clamp(v + d * paso, min, max); };
  switch (fila_) {
    case kNitidez: escala(0, 100, 5); break;
    case kGiroSens: escala(5, 100, 5); break;
    case kZona: escala(0, 30, 1); break;
    case kVibraFuerza: escala(10, 100, 10); break;
    case kAniso: lista(5); break;
    case kDock: case kGiro: case kRegistro: lista(3); break;
    case kIdiomaJuego: lista(7); break;
    case kActualizar: case kCopia: case kCache: case kAnterior: case kCarpeta: return;
    default: lista(2); break;
  }
  if ((fila_ == kVibraFuerza || fila_ == kVibra) && v != antes && a_.v[kVibra]) h_.Vibrar(a_.v[kVibraFuerza]);
  if (fila_ >= kGiro && fila_ <= kInvY) mira_x_ = mira_y_ = 0;
}

void Menu::Mostrar(Dlg d, std::string titulo, std::string cuerpo, std::vector<std::string> botones, int elegido) {
  dlg_ = d, dt_ = std::move(titulo), dc_ = std::move(cuerpo), db_ = std::move(botones), de_ = elegido, dprog_ = -1;
}

void Menu::Abrir(int f) {
  if (f == kActualizar) {
    h_.BuscarActualizacion();
    Mostrar(Dlg::kUpd, T(kUpdTitulo), "", {});
    RefrescarUpd();
  } else if (f == kCopia) {
    std::string ruta;
    uint64_t bytes = 0, libres = 0;
    if (!h_.DatosCopia(ruta, bytes, libres)) return Mostrar(Dlg::kAviso, T(kNombreFila[f]), T(kCopiaNada), {T(kTeclaAtras)});
    if (libres < bytes + bytes / 8 + (1 << 20))
      return Mostrar(Dlg::kAviso, T(kNombreFila[f]), T(kSinEspacio), {T(kTeclaAtras)});
    Mostrar(Dlg::kCopia, T(kCopiaTitulo),
            F(T(kCopiaCuerpo), ruta.c_str(), Tam(bytes, idioma_).c_str(), Tam(libres, idioma_).c_str()),
            {T(kCancelar), T(kCopiaBoton)});
  } else if (f == kCache) {
    Mostrar(Dlg::kCache, T(kCacheTitulo), T(kCacheCuerpo), {T(kCancelar), T(kCacheBoton)});
  } else if (f == kAnterior) {
    if (anterior_.empty()) return;  // the note under the picture already says why
    Mostrar(Dlg::kAnterior, T(kAnteriorTitulo), F(T(kAnteriorCuerpo), version_.c_str(), anterior_.c_str()),
            {T(kCancelar), T(kAnteriorBoton)});
  } else if (f == kCarpeta) {
    std::string ruta, ultimo, fecha;
    h_.Informes(ruta, ultimo, fecha);
    Mostrar(Dlg::kAviso, T(kInformesTitulo),
            ultimo.empty() ? F(T(kInformesNada), ruta.c_str())
                           : F(T(kInformesUltimo), ruta.c_str(), ultimo.c_str(), fecha.c_str()),
            {T(kTeclaAtras)});
  }
}

void Menu::RefrescarUpd() {
  const EstadoUpd antes = upd_.estado;
  const bool vacio = dc_.empty();
  upd_ = h_.Actualizacion();
  if (vacio || antes != upd_.estado) de_ = 0;
  dprog_ = -1;
  const std::string atras = T(kTeclaAtras);
  switch (upd_.estado) {
    case EstadoUpd::kBuscando: dc_ = T(kUpdBuscando), db_ = {atras}; break;
    case EstadoUpd::kDisponible:
      dc_ = F(T(kUpdDisponible), version_.c_str(), upd_.version.c_str(), upd_.mb), db_ = {T(kCancelar), T(kUpdBoton)};
      break;
    case EstadoUpd::kAlDia: dc_ = F(T(kUpdAlDia), version_.c_str()), db_ = {atras}; break;
    case EstadoUpd::kSinRed: dc_ = F(T(kUpdSinRed), version_.c_str()), db_ = {atras}; break;
    case EstadoUpd::kError: dc_ = F(T(kUpdError), upd_.error.c_str()), db_ = {atras}; break;
    case EstadoUpd::kBajando:
      dc_ = F(T(kUpdBajando), upd_.version.c_str(), upd_.mb_bajados, upd_.mb), db_.clear();
      dprog_ = upd_.mb ? float(upd_.mb_bajados) / upd_.mb : 0;
      break;
    case EstadoUpd::kInstalando: dc_ = T(kUpdInstalando), db_.clear(), dprog_ = 1; break;
    case EstadoUpd::kHecho: dc_ = T(kUpdHecho), db_ = {T(kUpdSalir)}; break;
  }
}

Salida Menu::PasoDialogo(const Entrada& e) {
  if (dlg_ == Dlg::kUpd) RefrescarUpd();
  if (dlg_ == Dlg::kCopiando) {
    std::string m;
    float prog = 0;
    const Tarea t = h_.EstadoCopia(m, prog);
    dprog_ = prog;
    if (t == Tarea::kHecha) Mostrar(Dlg::kAviso, T(kNombreFila[kCopia]), F(T(kCopiaHecha), m.c_str()), {T(kTeclaAtras)});
    if (t == Tarea::kError) Mostrar(Dlg::kAviso, T(kNombreFila[kCopia]), F(T(kErrorArchivo), m.c_str()), {T(kTeclaAtras)});
    return Salida::kSeguir;  // the press that arrives together with the result must not close it
  }
  if (db_.empty()) return Salida::kSeguir;
  const int n = int(db_.size());
  if (e.arriba || e.izq) de_ = (de_ + n - 1) % n;
  if (e.abajo || e.der) de_ = (de_ + 1) % n;
  if (e.b) {
    if (dlg_ == Dlg::kReiniciar || (dlg_ == Dlg::kUpd && upd_.estado == EstadoUpd::kHecho)) return Salida::kCerrarJuego;
    dlg_ = Dlg::kNinguno;  // B never confirms
    return Salida::kSeguir;
  }
  if (!e.a) return Salida::kSeguir;
  const Dlg d = dlg_;
  dlg_ = Dlg::kNinguno;
  std::string error;
  switch (d) {
    case Dlg::kCache:
      if (de_ == 1) {
        const int r = h_.VaciarCache(error);
        Mostrar(Dlg::kAviso, T(kNombreFila[kCache]),
                r == 0 ? T(kCacheHecho) : r == 1 ? T(kCacheVacio) : F(T(kErrorArchivo), error.c_str()), {T(kTeclaAtras)});
      }
      break;
    case Dlg::kCopia:
      if (de_ == 1) {
        h_.IniciarCopia();
        Mostrar(Dlg::kCopiando, T(kNombreFila[kCopia]), "", {});
        dprog_ = 0;
      }
      break;
    case Dlg::kAnterior:
      if (de_ == 1) {
        if (h_.RestaurarAnterior(error)) Mostrar(Dlg::kReiniciar, T(kNombreFila[kAnterior]), T(kUpdHecho), {T(kUpdSalir)});
        else Mostrar(Dlg::kAviso, T(kNombreFila[kAnterior]), F(T(kErrorArchivo), error.c_str()), {T(kTeclaAtras)});
      }
      break;
    case Dlg::kSalir:
      if (de_ == 0) {
        if (h_.Guardar(a_)) return Salida::kJugar;
        aviso_t_ = 4, aviso_mal_ = true;
      }
      if (de_ == 2) {
        a_ = guardados_;
        return Salida::kJugar;
      }
      break;
    case Dlg::kUpd:
      if (upd_.estado == EstadoUpd::kHecho) return Salida::kCerrarJuego;
      if (upd_.estado == EstadoUpd::kDisponible && de_ == 1) {
        h_.InstalarActualizacion();
        dlg_ = Dlg::kUpd;
        RefrescarUpd();
      }
      break;
    case Dlg::kReiniciar: return Salida::kCerrarJuego;
    default: break;
  }
  return Salida::kSeguir;
}

// The opening, in seconds
namespace {
constexpr float kFalla = 0.34f, kLinea = 0.52f, kPunto = 0.62f, kNegro = 0.74f, kAbre = 0.84f, kAbierto = 1.02f;
constexpr float kImpreso = kAbierto + 1.0f, kCierre = 0.42f;
float Tramo(float t, float a, float b) { return std::clamp((t - a) / (b - a), 0.0f, 1.0f); }
}  // namespace

bool Menu::entrando() const { return entra_ < kAbierto; }
bool Menu::Cerrado() const { return cierra_ >= kCierre; }
bool Menu::FaltaFoto(uint32_t ancho, uint32_t alto) const {
  return entra_ < kPunto && (foto_.empty() || foto_w_ != ancho || foto_h_ != alto);
}
void Menu::Foto(const uint8_t* rgba, uint32_t ancho, uint32_t alto) {
  foto_.assign(rgba, rgba + size_t(ancho) * alto * 4);
  foto_w_ = ancho, foto_h_ = alto;
}

Tubo Menu::EstadoTubo() const {
  Tubo u;
  u.tiempo = float(std::fmod(t_, 600.0));
  if (cierra_ >= 0) {
    const float c = Tramo(cierra_, 0.0f, 0.22f), l = Tramo(cierra_, 0.22f, 0.34f);
    u.alto = std::max(0.006f, (1 - c) * (1 - c));
    u.ancho = 1 - l * l;
    u.fallo = 0.5f * c;
    u.brillo = 0.9f * c * c;
    if (cierra_ >= 0.34f) u.ancho = 0;
  } else if (entra_ < kNegro) {  // the startup screen
    const float f = Tramo(entra_, 0, kFalla), c = Tramo(entra_, kFalla, kLinea), l = Tramo(entra_, kLinea, kPunto);
    u.curva = f;
    u.fallo = f * f;
    u.nieve = 0.35f * f * f;
    u.alto = std::max(0.006f, (1 - c) * (1 - c));
    u.ancho = entra_ < kPunto ? 1 - l * l : 0;
    u.brillo = 0.9f * c * c;
  } else if (entra_ < kAbierto + 0.3f) {  // the menu
    const float l = Tramo(entra_, kNegro, kAbre), a = Tramo(entra_, kAbre, kAbierto), r = Tramo(entra_, kAbierto, kAbierto + 0.3f);
    u.ancho = 1 - (1 - l) * (1 - l);
    u.alto = std::max(0.006f, a * a * (3 - 2 * a));
    u.brillo = 0.9f * (1 - a) * (1 - a);
    u.nieve = 0.5f * (1 - r);
    u.fallo = 0.35f * (1 - r) * (1 - r);
  }
  return u;
}

Salida Menu::Paso(const Entrada& e, float dt) {
  t_ += dt;
  entra_ = std::min(entra_ + dt, 1e6f), filas_t_ = std::min(filas_t_ + dt, 1e6f), frase_t_ = std::min(frase_t_ + dt, 1e6f);
  if (entra_ >= kNegro && !foto_.empty()) std::vector<uint8_t>().swap(foto_);
  if (cierra_ >= 0) {
    cierra_ += dt;
    return Salida::kSeguir;
  }
  if (entrando()) {
    if (e.arriba || e.abajo || e.izq || e.der || e.l || e.r || e.a || e.b || e.mas) entra_ = kAbierto;
    return Salida::kSeguir;
  }
  e_ = e;
  aviso_t_ = std::max(0.0f, aviso_t_ - dt);
  // The check runs in the background since the start: its answer may come with the menu already open
  if ((mirar_nueva_ -= dt) <= 0) {
    const InfoUpd u = h_.Actualizacion();
    nueva_ = u.estado == EstadoUpd::kDisponible ? u.version : "";
    mirar_nueva_ = 0.5f;
  }
  // The sight follows the gyro and comes back to the centre slowly
  mira_x_ = std::clamp((mira_x_ + e.gx * dt * 2.4f) * (1 - dt * 0.6f), -1.0f, 1.0f);
  mira_y_ = std::clamp((mira_y_ + e.gy * dt * 2.4f) * (1 - dt * 0.6f), -1.0f, 1.0f);
  if (dlg_ != Dlg::kNinguno) return PasoDialogo(e);
  if (entra_ < kImpreso && (e.arriba || e.abajo || e.izq || e.der || e.l || e.r || e.a || e.b || e.mas)) entra_ = kImpreso;
  if (e.l != e.r) {
    pestana_ = (pestana_ + (e.r ? 1 : kPestanas - 1)) % kPestanas;
    fila_ = recordada_[pestana_];
    if (!Activa(fila_)) fila_ = kFilaPrimera[pestana_];
    filas_t_ = frase_t_ = 0;
    return Salida::kSeguir;
  }
  if (e.arriba != e.abajo) {
    const int antes = fila_;
    Mover(e.abajo ? 1 : -1);
    if (fila_ != antes) frase_t_ = 0;
  }
  if (e.izq != e.der) Cambiar(e.der ? 1 : -1);
  if (e.a) {
    const bool orden = fila_ == kActualizar || fila_ == kCopia || fila_ == kCache || fila_ == kAnterior || fila_ == kCarpeta;
    if (orden) Abrir(fila_);
    else if (fila_ != kNitidez && fila_ != kGiroSens && fila_ != kZona && fila_ != kVibraFuerza) Cambiar(1);
    return Salida::kSeguir;
  }
  if (e.mas && !(a_ == guardados_)) {
    aviso_mal_ = !h_.Guardar(a_);
    if (!aviso_mal_) guardados_ = a_;
    aviso_t_ = aviso_mal_ ? 4.0f : 2.0f;
  }
  if (e.b) {
    if (a_ == guardados_) return Salida::kJugar;
    Mostrar(Dlg::kSalir, T(kSalirTitulo), "", {T(kSalirAplicar), T(kSalirSeguir), T(kSalirDescartar)});
  }
  return Salida::kSeguir;
}

// ---------------------------------------------------------------------------------------------------------------------
namespace {
constexpr float kX0 = 48, kX1 = 690, kD0 = 730, kD1 = 1232;     // list and description columns
constexpr float kQ0 = 128, kQ1 = 288, kV0 = 304, kV1 = 584;     // the joke's box and the picture's
constexpr float kF0 = 128, kPaso = 48;
constexpr float kCx = (kD0 + kD1) / 2, kCy = (kV0 + kV1) / 2;
}  // namespace

void Menu::Pintar(uint8_t* rgba, uint32_t ancho, uint32_t alto) {
  Pintor& p = *p_;
  p.px = rgba, p.W = int(ancho), p.H = int(alto), p.S = ancho / 1280.0f;
  p.problema.clear();
  p.SinRecorte();
  if (entra_ < kNegro && foto_w_ == ancho && foto_h_ == alto && !foto_.empty()) {
    std::memcpy(rgba, foto_.data(), foto_.size());
    return;
  }
  if (p.fw != ancho || p.fh != alto) {
    // The still part once: phosphor screen, frames and the room of the picture
    p.fw = ancho, p.fh = alto;
    p.glifos.clear();
    for (uint32_t y = 0; y < alto; ++y) {
      const float v = (y + 0.5f) / alto, banda = std::exp(-std::pow((v - 0.71f) * 8.5f, 2.0f));
      const float linea = (y & 1) ? 0.92f : 1.0f;
      for (uint32_t x = 0; x < ancho; ++x) {
        uint8_t* d = rgba + (size_t(y) * ancho + x) * 4;
        d[0] = uint8_t(1.5f * banda), d[1] = uint8_t((16 + 6 * banda) * linea), d[2] = uint8_t((9 + 2 * banda) * linea), d[3] = 255;
      }
    }
    p.Marco(12, 12, 1268, 708, kBorde, 1, 0.55f);
    p.Marco(kD0, kQ0, kD1, kQ1, kMarco);
    p.Recorte(kD0, kV0, kD1, kV1);
    const float suelo = kV0 + 190;
    for (float x = kD0 + 1; x < kD1; x += 31.3f) p.Rect(x, kV0, x + 1, suelo, kRejilla, 0.45f);
    for (float y = kV0 + 2; y < suelo; y += 31.3f) p.Rect(kD0, y, kD1, y + 1, kRejilla, 0.45f);
    for (int i = -16; i <= 16; ++i) p.Linea(kCx + i * 31.3f, suelo, kCx + i * 92.0f, kV1, 1.2f, kRejilla, 0.7f);
    for (int i = 0; i < 7; ++i) p.Rect(kD0, suelo + 90 * std::pow(i / 6.0f, 1.8f), kD1, suelo + 90 * std::pow(i / 6.0f, 1.8f) + 1, kRejilla, 0.7f);
    p.SinRecorte();
    p.Marco(kD0, kV0, kD1, kV1, kMarco);
    p.fondo.assign(rgba, rgba + size_t(ancho) * alto * 4);
  } else {
    std::memcpy(rgba, p.fondo.data(), p.fondo.size());
  }

  // Title, version, tabs
  const float w = p.Txt(T(kTitulo), kX0, 62, 34, kTituloC);
  if (std::fmod(t_, 1.0) < 0.6) p.Rect(kX0 + w + 10, 38, kX0 + w + 21, 63, kMenta);
  const float vw = p.Txt(F("V %s", version_.c_str()).c_str(), kD1, 60, 19, kBorde, 2);
  if (!nueva_.empty()) {
    const float nw = p.Txt(F(T(kInicioVersion), nueva_.c_str()).c_str(), kD1 - vw - 18, 60, 19, kAmbar, 2, 1);
    p.Rect(kD1 - vw - 18 - nw - 18, 47, kD1 - vw - 18 - nw - 8, 57, kAmbar, std::fmod(t_, 1.0) < 0.6 ? 1.0f : 0.35f);
  }
  const float tab0 = kX0 + 46, tab1 = kD1 - 46, tw = (tab1 - tab0) / kPestanas;
  for (int i = 0; i < 2; ++i) {
    const float x = i ? kD1 - 36 : kX0;
    p.Marco(x, 82, x + 36, 108, kBorde);
    p.Txt(i ? "R" : "L", x + 18, 101, 17, kTexto, 1, 1);
  }
  for (int i = 0; i < kPestanas; ++i) {
    const float x = tab0 + tw * i;
    if (i == pestana_) p.Rect(x, 80, x + tw, 110, kMenta);
    p.Marco(x, 80, x + tw + (i < 3 ? 1 : 0), 110, kBorde);
    p.TxtMax(T(kNombrePestana[i]), x + tw / 2, 102, 19, tw - 16, i == pestana_ ? kOscuro : kTexto, 1, 1);
    if (!nueva_.empty() && kActualizar >= kFilaPrimera[i] && kActualizar < kFilaPrimera[i + 1]) p.Rect(x + tw - 13, 85, x + tw - 6, 92, i == pestana_ ? kOscuro : kAmbar);
  }

  // Rows
  for (int f = kFilaPrimera[pestana_]; f < kFilaPrimera[pestana_ + 1]; ++f) {
    const float y = kF0 + kPaso * (f - kFilaPrimera[pestana_]), base = y + 27;
    const bool sel = f == fila_, orden = TextoValor(f) == "›";
    const bool viva = Activa(f) && !(f == kAnterior && anterior_.empty());
    const float al = viva ? 1.0f : 0.38f;
    const Color c = sel ? kOscuro : kTexto;
    if (sel) p.Rect(kX0, y, kX1, y + 38, viva ? kMenta : kBorde);
    const float ln = p.Txt(T(kNombreFila[f]), kX0 + 14, base, 23, c, 0, sel, sel ? 1 : al);
    const std::string v = TextoValor(f);
    float der = kX1 - 14;
    if (orden) {
      p.Txt("›", der, base, 26, c, 2, sel, sel ? 1 : al);
      der -= 20;
      if (f == kActualizar && !nueva_.empty()) der -= p.Txt(F("V %s", nueva_.c_str()).c_str(), der, base, 22, sel ? kOscuro : kAmbar, 2, 1) + 12;
    } else {
      if (sel) p.Txt("›", der, base, 26, c, 2, 1);
      der -= 20;
      const float vw = p.Txt(v.c_str(), der, base, 22, c, 2, sel, al);
      der -= vw;
      if (a_.v[f] != guardados_.v[f]) p.Rect(kX0 + 4, y + 13, kX0 + 8, y + 25, c);  // not saved yet
      if (f == kNitidez || f == kGiroSens || f == kZona || f == kVibraFuerza) {
        const int llenos = int(std::lround(a_.v[f] * (f == kZona ? 10 / 30.0f : 0.1f)));
        der = kX1 - 34 - p.Ancho("100%", 22, 1) - 12;
        for (int i = 0; i < 10; ++i) {
          const float x = der - 150 + i * 15;
          if (i < llenos) p.Rect(x, y + 11, x + 12, y + 27, c, al);
          else p.Marco(x, y + 11, x + 12, y + 27, c, 1, al * 0.6f);
        }
        der -= 156;
      }
      if (sel) p.Txt("‹", der - 8, base, 26, c, 2, 1);
      der -= 24;
    }
    if (kX0 + 14 + ln > der) p.problema = F("row overlaps: %s / %s", T(kNombreFila[f]), v.c_str());
  }

  // Joke, picture, note
  const int renglones = p.Parrafo(Frase(fila_), kD0 + 18, kQ0 + 36, kD1 - kD0 - 36, 23, 29, 5, kFraseC);
  const std::string nota = Nota(fila_);
  if (!nota.empty()) p.Parrafo(nota.c_str(), kD0, 610, kD1 - kD0, 18, 23, 2, kBorde);

  p.Recorte(kD0 + 1, kV0 + 1, kD1 - 1, kV1 - 1);
  const float t = float(t_);
  const int v = a_.v[fila_];
  const Entrada& e = e_;
  switch (fila_) {
    case kFsr: {  // half a skull rebuilt
      const float R = 118;
      auto f = [&](float x, float y) { return std::clamp(0.5f - Pintor::Craneo((x - kCx) / R, (y - kCy - 4) / R) * R * 0.8f, 0.0f, 1.0f); };
      p.Recorte(kCx - R, kV0 + 1, v ? kCx : kCx + R, kV1 - 1);
      p.Campo(kCx - R, kCy - R, kCx + R, kCy + R + 6, 10, kMenta, [&](float x, float y) { return f(x, y) * 0.8f; });
      if (v) {
        p.Recorte(kCx, kV0 + 1, kCx + R, kV1 - 1);
        p.Campo(kCx, kCy - R, kCx + R, kCy + R + 6, 0, kMenta, f);
        p.Recorte(kD0 + 1, kV0 + 1, kD1 - 1, kV1 - 1);
        const float y = kCy + std::sin(t * 1.7f) * R;
        p.Rect(kCx, y, kCx + R, y + 2, kTituloC, 0.9f);
        p.Rect(kCx - 1, kCy - R - 8, kCx + 1, kCy + R + 8, kTituloC);
      }
      break;
    }
    case kNitidez: {
      const float R = 118, borde = 13 - 12 * std::min(1.0f, v / 60.0f), halo = std::max(0, v - 60) / 40.0f;
      p.Campo(kCx - R - 30, kCy - R - 20, kCx + R + 30, kCy + R + 20, 0, kMenta, [&](float x, float y) {
        const float d = Pintor::Craneo((x - kCx) / R, (y - kCy - 4) / R) * R;
        float k = std::clamp(0.5f - d / borde, 0.0f, 1.0f) * 0.8f;
        if (halo > 0 && d > 1 && d < 16) k = std::max(k, halo * 0.75f * (1 - d / 16));
        if (halo > 0 && d < 0 && d > -4) k += halo * 0.3f;
        return std::min(1.0f, k);
      });
      break;
    }
    case kAniso: {  // a road with stripes and a mine far away
      const float hor = kV0 + 60, fin = kV1, alcance = 0.10f + 0.225f * v;
      p.Rect(kD0, hor, kD1, kV1, kFondo, 0.9f);
      p.Campo(kD0, hor + 2, kD1, fin, 0, kMenta, [&](float x, float y) {
        const float k = (y - hor) / (fin - hor), u = (x - kCx) / (240 * k), z = 1 / k + t * 0.5f;
        const float lejos = std::clamp((k - (1 - alcance) * 0.42f) * 9 + 0.5f, 0.0f, 1.0f);  // 1: still sharp here
        if (std::fabs(u) > 1) return 0.05f;
        const float raya = std::fabs(u) < 0.06f && std::fmod(z * 1.4f, 1.0f) < 0.55f ? 0.95f : 0.0f;
        const float grieta = std::fmod(z * 7, 1.0f) < 0.12f ? 0.38f : 0.2f;
        const float nitido = std::max({raya, std::fabs(u) > 0.93f ? 0.9f : 0.0f, grieta});
        return nitido * lejos + 0.27f * (1 - lejos);
      });
      const float my = hor + 38, borr = 1 - v / 4.0f;
      for (int i = 0; i < 1 + int(borr * 5); ++i) p.Circulo(kCx + 22 + i * 2, my, 7 + i * 1.5f, kRojo, 0, borr > 0 ? 0.28f : 1.0f);
      if (v >= 3) for (int i = 0; i < 6; ++i) {
        const float a = i * kPi / 3;
        p.Linea(kCx + 22 + 6 * std::cos(a), my + 6 * std::sin(a), kCx + 22 + 12 * std::cos(a), my + 12 * std::sin(a), 2, kRojo);
      }
      break;
    }
    case kPortatil: case kDock: {
      const bool tele = fila_ == kDock;
      const int alto_p = tele ? kDockP[v] : kPortatilP[v];
      const float sw = tele ? 320 : 250, sh = sw * 9 / 16, x = kCx - sw / 2, y = kCy - sh / 2 - (tele ? 16 : 6);
      if (tele) {
        p.Rect(x - 9, y - 9, x + sw + 9, y + sh + 9, kFondo);
        p.Marco(x - 9, y - 9, x + sw + 9, y + sh + 9, kMenta, 2.5f);
        p.Rect(kCx - 8, y + sh + 9, kCx + 8, y + sh + 26, kMenta);
        p.Rect(kCx - 70, y + sh + 26, kCx + 70, y + sh + 31, kMenta);
      } else {
        p.Rect(x - 52, y - 9, x + sw + 52, y + sh + 9, kFondo);
        p.Marco(x - 9, y - 9, x + sw + 9, y + sh + 9, kMenta, 2.5f);
        p.Marco(x - 52, y - 9, x - 7, y + sh + 9, kMenta, 2.5f);
        p.Marco(x + sw + 7, y - 9, x + sw + 52, y + sh + 9, kMenta, 2.5f);
        p.Circulo(x - 30, y + 28, 13, kMenta, 2.5f), p.Circulo(x + sw + 30, y + 88, 13, kMenta, 2.5f);
        for (int i = 0; i < 4; ++i) {
          const float a = i * kPi / 2, dx = 10 * std::cos(a), dy = 10 * std::sin(a);
          p.Circulo(x - 30 + dx, y + 88 + dy, 4, kMenta), p.Circulo(x + sw + 30 + dx, y + 28 + dy, 4, kMenta);
        }
      }
      p.Campo(x, y, x + sw, y + sh, alto_p == 540 ? 5 : alto_p == 720 ? (tele ? 4.0f : 2.7f) : alto_p == 900 ? 2.7f : 0,
              kMenta, [&](float a, float b) { return Pintor::Paisaje((a - x) / sw, (b - y) / sh); });
      p.Rect(x + 6, y + 6, x + 76, y + 30, kOscuro, 0.85f);
      p.Txt(F("%dp", alto_p).c_str(), x + 12, y + 25, 20, kTituloC, 0, 1);
      if (!tele) {  // battery: the higher, the shorter
        const float bx = kCx - 40, by = y + sh + 24;
        p.Marco(bx, by, bx + 76, by + 26, kMenta, 2), p.Rect(bx + 76, by + 8, bx + 81, by + 18, kMenta);
        const int barras = v ? 2 : 4;
        for (int i = 0; i < barras; ++i)
          p.Rect(bx + 6 + i * 17, by + 6, bx + 19 + i * 17, by + 20, v ? kAmbar : kMenta, i + 1 == barras && std::fmod(t, 1.2f) < 0.4f ? 0.3f : 1.0f);
      }
      break;
    }
    case kDinamica: {  // load on top, resolution below
      const float x0 = kD0 + 46, x1 = kD1 - 30, y0 = kV0 + 30, y1 = kV1 - 34;
      p.Rect(x0, y0, x1, y1, kFondo, 0.85f), p.Marco(x0, y0, x1, y1, kBorde);
      const float techo = y0 + 78;
      p.Rect(x0, techo, x1, techo + 1, kRojo, 0.8f);
      float px = 0, py = 0;
      for (int i = 0; i <= 80; ++i) {
        const float x = x0 + (x1 - x0) * i / 80, s = i * 0.16f + t * 0.9f;
        const float carga = 0.5f + 0.32f * std::sin(s) + 0.22f * std::sin(s * 2.3f + 1);
        const bool pesada = carga > 0.68f;
        const float y = techo + 34 - (v && pesada ? 40 + 6 * std::sin(s * 9) - 10 : carga * 62);
        const float res = v && pesada ? 0.6f : 1.0f;
        p.Rect(x, y1 - 66 * res, x + 4.2f, y1, kMenta, v && pesada ? 0.45f : 0.8f);
        if (i) p.Linea(px, py, x, y, 2.5f, y < techo ? kRojo : kTituloC);
        px = x, py = y;
      }
      break;
    }
    case kLimite: {  // the same run at 30 steps a second and at every step
      for (int i = 0; i < 2; ++i) {
        const float y = kV0 + 92 + i * 96, k = std::fmod(t, 2.4f) / 2.4f, kk = i ? k : std::floor(k * 18) / 18;
        const bool activa = i == v;
        const float al = activa ? 1.0f : 0.35f, x = kD0 + 50 + kk * (kD1 - kD0 - 100);
        p.Rect(kD0 + 40, y + 20, kD1 - 40, y + 22, kMenta, al);
        for (int j = 1; j < 5; ++j) p.Circulo(x - j * (i ? 9 : 21), y, 14, kMenta, 0, al * (0.35f - j * 0.07f));
        p.Circulo(x, y, 16, activa ? kTituloC : kBorde, 0, al);
        p.Txt(i ? T(kSinLimite) : "30 FPS", kD0 + 40, y - 26, 19, kTexto, 0, 1, al);
      }
      break;
    }
    case kGiro: case kGiroSens: case kInvX: case kInvY: {
      const bool activo = a_.v[kGiro] == 2 || (a_.v[kGiro] == 1 && e.zl);
      // Without movement it shows the idea by itself
      const bool vivo = std::fabs(mira_x_) + std::fabs(mira_y_) > 0.03f || e.zl;
      const float k = 0.35f + a_.v[kGiroSens] / 100.0f * 1.1f, dem = std::sin(t * 1.5f);
      const bool vertical = fila_ == kInvY;
      const float giro = vivo ? std::clamp(mira_x_ * 0.5f, -0.5f, 0.5f) : vertical ? 0 : dem * 0.26f;
      float mx = vivo ? mira_x_ : vertical ? 0 : dem * k * 0.62f, my = vivo ? mira_y_ : vertical ? dem * k * 0.55f : 0;
      if (!vivo && a_.v[kInvX]) mx = -mx;
      if (!vivo && a_.v[kInvY]) my = -my;
      if (!a_.v[kGiro]) mx = my = 0;
      p.Marco(kCx - 190, kV0 + 14, kCx + 190, kV0 + 134, kBorde);
      p.Mira(kCx + std::clamp(mx, -1.0f, 1.0f) * 160, kV0 + 74 + std::clamp(my, -1.0f, 1.0f) * 42, a_.v[kGiro] ? kTituloC : kBorde);
      p.Mando(kCx, kV0 + 198 + (vertical && !vivo ? dem * 9 : 0), 0.95f, giro, a_.v[kGiro] == 1, a_.v[kGiro] == 1 && (e.zl || (!vivo && a_.v[kGiro])));
      if (fila_ == kInvX) {
        p.Flecha(kCx - 30, kV0 + 268, kCx + 30, kV0 + 268, 5, kMenta);
        p.Flecha(v ? kCx + 30 : kCx - 30, kV0 + 28, v ? kCx - 30 : kCx + 30, kV0 + 28, 5, v ? kAmbar : kMenta);
      } else if (fila_ == kInvY) {
        p.Flecha(kCx + 150, kV0 + 236, kCx + 150, kV0 + 176, 5, kMenta);
        p.Flecha(kCx + 214, v ? kV0 + 44 : kV0 + 104, kCx + 214, v ? kV0 + 104 : kV0 + 44, 5, v ? kAmbar : kMenta);
      }
      (void)activo;
      break;
    }
    case kDistribucion: {  // the console's letters inside, as the game draws them; the Xbox 360's outside
      static const char* const kFis[4] = {"A", "B", "Y", "X"};  // right, bottom, left, top
      const bool pulsado[4] = {e.ha, e.hb, e.hy, e.hx};
      for (int i = 0; i < 4; ++i) {
        const float a = i * kPi / 2, x = kCx + 74 * std::cos(a), y = kCy + 74 * std::sin(a);
        const char* xbox = v ? kFis[i ^ 1] : kFis[i];
        const bool es_a = xbox[0] == 'A';  // confirms
        p.Circulo(x, y, 34, kFondo, 0, 0.9f);
        if (pulsado[i] || es_a) p.Circulo(x, y, 34, kMenta, 0, pulsado[i] ? 1.0f : 0.35f);
        p.Circulo(x, y, 34, kMenta, 2.5f);
        p.Txt(kFis[i], x, y + 12, 34, pulsado[i] ? kOscuro : kTituloC, 1, 1);
        p.Txt(xbox, kCx + 128 * std::cos(a), kCy + 7 + 122 * std::sin(a), 20, kBorde, 1, 1);
      }
      p.Txt(v ? "Xbox" : "Nintendo", kD0 + 20, kV0 + 34, 22, kTexto, 0, 1);
      break;
    }
    case kZona: {
      for (int i = 0; i < 2; ++i) {
        const float x = kCx + (i ? 118 : -118), R = 92, sx = i ? e.rx : e.lx, sy = i ? e.ry : e.ly;
        const float m = std::sqrt(sx * sx + sy * sy), z = v / 100.0f;
        p.Circulo(x, kCy, R, kFondo, 0, 0.85f);
        p.Circulo(x, kCy, R, kMenta, 2.5f);
        if (v) p.Circulo(x, kCy, R * z, kRojo, 0, 0.35f), p.Circulo(x, kCy, R * z, kRojo, 1.5f);
        p.Rect(x - R, kCy, x + R, kCy + 1, kRejilla), p.Rect(x, kCy - R, x + 1, kCy + R, kRejilla);
        p.Circulo(x + sx * R, kCy - sy * R, 8, m > z ? kTituloC : kAmbar);
        p.Txt(F("%d%%", int(std::lround(std::min(1.0f, m) * 100))).c_str(), x, kV1 - 14, 18, kTexto, 1);
        p.Txt(i ? "R" : "L", x, kV0 + 34, 20, kTexto, 1, 1);
      }
      break;
    }
    case kVibra: case kVibraFuerza: {
      const float fz = a_.v[kVibra] ? a_.v[kVibraFuerza] / 100.0f : 0;
      const float golpe = std::fmod(t, 0.9f) < 0.35f ? 1.0f : 0.15f;
      p.Mando(kCx + std::sin(t * 70) * 7 * fz * golpe, kCy + 6 + std::cos(t * 83) * 4 * fz * golpe, 1.25f, 0, false, false);
      const int ondas = int(std::lround(fz * 5));
      for (int l = -1; l <= 1; l += 2)
        for (int i = 0; i < ondas; ++i) {
          const float x = kCx + l * (150 + i * 17), h = 26 + i * 9;
          const float al = golpe * (1 - i * 0.14f);
          p.Linea(x, kCy - h, x + l * 9, kCy, 3, kMenta, al), p.Linea(x + l * 9, kCy, x, kCy + h, 3, kMenta, al);
        }
      break;
    }
    case kIdiomaJuego: {  // Rex swears in the local language
      static const char* const kHola[7] = {"", "DAMN!", "ЧЁРТ!", "MERDE !", "VERDAMMT!", "¡JODER!", "CAVOLO!"};
      const int id = v ? v : auto_;
      const float x0 = kD0 + 70, x1 = kD1 - 70, y0 = kV0 + 46, y1 = kV0 + 176;
      p.Rect(x0, y0, x1, y1, kFondo, 0.9f);
      p.Marco(x0, y0, x1, y1, kMenta, 2.5f);
      p.Poli({{x0 + 60, y1 - 3}, {x0 + 110, y1 - 3}, {x0 + 50, y1 + 40}}, kFondo);
      p.Linea(x0 + 60, y1 - 2, x0 + 50, y1 + 40, 2.5f, kMenta), p.Linea(x0 + 110, y1 - 2, x0 + 50, y1 + 40, 2.5f, kMenta);
      const std::string s = kHola[id];
      size_t n = size_t(std::fmod(t * 9, s.size() + 22.0f));
      while (n < s.size() && (uint8_t(s[n]) & 0xC0) == 0x80) ++n;
      p.Txt(s.substr(0, n).c_str(), kCx - p.Ancho(s.c_str(), 54, 1) / 2, y0 + 84, 54, kTituloC, 0, 1);
      p.Txt(kNombreIdioma[id], x1, y1 + 38, 24, kTexto, 2, 1);
      break;
    }
    case kActualizar: {
      const float y = kV0 + 34 + std::fmod(t * 46, 60.0f);
      p.Rect(kCx - 13, y, kCx + 13, y + 54, kMenta, 0.9f);
      p.Poli({{kCx - 36, y + 50}, {kCx + 36, y + 50}, {kCx, y + 88}}, kMenta, 0.9f);
      p.Rect(kCx - 110, kV1 - 90, kCx + 110, kV1 - 28, kFondo);
      p.Marco(kCx - 110, kV1 - 90, kCx + 110, kV1 - 28, kMenta, 2.5f);
      p.Txt(F("V %s", version_.c_str()).c_str(), kCx, kV1 - 49, 27, kTituloC, 1, 1);
      break;
    }
    case kCopia: {
      const float k = std::fmod(t * 0.5f, 1.4f), d = std::min(1.0f, k) * 150;
      p.Tarjeta(kCx - 125, kCy - 80, 1.15f);
      p.Tarjeta(kCx - 125 + d, kCy - 80, 1.15f, k < 1 ? 0.6f : 1.0f);
      if (k >= 1) p.Linea(kCx + 60, kCy + 4, kCx + 76, kCy + 22, 6, kTituloC), p.Linea(kCx + 76, kCy + 22, kCx + 108, kCy - 20, 6, kTituloC);
      break;
    }
    case kCache: {  // the blocks fall and are piled again
      const float k = std::fmod(t, 5.0f);
      for (int i = 0; i < 40; ++i) {
        const int c = i % 8, f = i / 8;
        const float x = kCx - 128 + c * 32, y = kV1 - 60 - f * 32;
        const float cae = std::clamp((k - 0.6f - Ruido(i) * 0.8f) * 1.6f, 0.0f, 1.0f);
        const float vuelve = std::clamp((k - 2.6f - i * 0.05f) * 4, 0.0f, 1.0f);
        const float yy = vuelve > 0 ? y - (1 - vuelve) * 60 : y + cae * cae * 260;
        const float al = vuelve > 0 ? vuelve : 1 - cae;
        p.Rect(x, yy, x + 27, yy + 27, kMenta, al * (0.35f + 0.6f * Ruido(i + 77)));
        p.Marco(x, yy, x + 27, yy + 27, kMenta, 1.5f, al);
      }
      break;
    }
    case kAnterior: {
      const bool hay = !anterior_.empty();
      for (int i = 0; i < 2; ++i) {
        const float x = kCx + (i ? 120 : -120);
        const bool viva = i || hay;
        p.Rect(x - 84, kCy - 46, x + 84, kCy + 46, kFondo, 0.9f);
        p.Marco(x - 84, kCy - 46, x + 84, kCy + 46, viva ? kMenta : kBorde, 2.5f, viva ? 1 : 0.5f);
        p.Txt(i ? version_.c_str() : hay ? anterior_.c_str() : "---", x, kCy + 9, 26, viva ? kTituloC : kBorde, 1, 1);
      }
      const float k = hay ? std::fmod(t * 0.7f, 1.0f) * 10 : 0;
      p.Flecha(kCx + 28 - k, kCy, kCx - 22 - k, kCy, 8, hay ? kMenta : kBorde, hay ? 1 : 0.4f);
      if (!hay) p.Linea(kCx - 22, kCy - 26, kCx + 22, kCy + 26, 5, kRojo), p.Linea(kCx + 22, kCy - 26, kCx - 22, kCy + 26, 5, kRojo);
      break;
    }
    case kFps: {
      const float x = kCx - 170, y = kV0 + 40, sw = 340, sh = 191;
      p.Campo(x, y, x + sw, y + sh, 0, kMenta, [&](float a, float b) { return Pintor::Paisaje((a - x) / sw, (b - y) / sh) * 0.55f; });
      p.Marco(x - 2, y - 2, x + sw + 2, y + sh + 2, kMenta, 2.5f);
      if (v) {
        p.Rect(x + 10, y + 10, x + 100, y + 42, kOscuro, 0.9f);
        p.Txt(F("%d FPS", 29 + int(Ruido(int(t * 2)) * 2)).c_str(), x + 18, y + 33, 21, kTituloC, 0, 1);
      }
      break;
    }
    case kTelemetria: {
      p.Tarjeta(kD1 - 142, kCy - 64, 1.0f, v ? 1.0f : 0.45f);
      const float x0 = kD0 + 30, x1 = kD1 - 190;
      p.Rect(x0, kV0 + 50, x1, kV1 - 50, kFondo, 0.85f), p.Marco(x0, kV0 + 50, x1, kV1 - 50, v ? kMenta : kBorde, 1.5f);
      for (int l = 0; l < 2; ++l) {
        float px = 0, py = 0;
        for (int i = 0; i <= 44; ++i) {
          const float x = x0 + 4 + (x1 - x0 - 8) * i / 44, s = i * 0.3f + (v ? t * 2.2f : 0);
          const float y = v ? kCy - 32 + l * 74 + 15 * std::sin(s + l) + 9 * std::sin(s * 2.7f) : kCy - 32 + l * 74;
          if (i) p.Linea(px, py, x, y, 2.2f, l ? kAmbar : kMenta, v ? 1 : 0.35f);
          px = x, py = y;
        }
      }
      if (v) for (int i = 0; i < 3; ++i) {
        const float k = std::fmod(t * 0.9f + i / 3.0f, 1.0f);
        p.Rect(x1 + 6 + k * 34, kCy - 4, x1 + 14 + k * 34, kCy + 4, kTituloC, 1 - k * 0.4f);
      }
      break;
    }
    case kRegistro: {  // terminal: nothing, a few lines, a flood
      const float x0 = kD0 + 34, x1 = kD1 - 34, y0 = kV0 + 26, y1 = kV1 - 26;
      p.Rect(x0, y0, x1, y1, kFondo, 0.94f), p.Marco(x0, y0, x1, y1, kMenta, 2);
      p.Rect(x0, y0, x1, y0 + 22, kMenta, v ? 0.9f : 0.3f);
      p.Txt("LOG", x0 + 10, y0 + 17, 16, kOscuro, 0, 1);
      if (v == 0) {
        if (std::fmod(t, 1.0f) < 0.5f) p.Rect(x0 + 14, y0 + 38, x0 + 24, y0 + 54, kMenta);
        break;
      }
      const int filas = 10, base = int(t * (v == 2 ? 9 : 0.8f));
      for (int i = 0; i < filas; ++i) {
        const int n = base + i;
        const bool falla = v == 1 || Ruido(n * 3) > 0.86f;
        if (v == 1 && i > 4) break;
        const float y = y0 + 36 + i * 19;
        p.Rect(x0 + 14, y, x0 + 54, y + 9, falla ? kRojo : kBorde, 0.9f);
        float x = x0 + 64;
        for (int j = 0; j < 5; ++j) {
          const float an = 24 + Ruido(n * 7 + j) * 62;
          if (x + an > x1 - 14) break;
          p.Rect(x, y, x + an, y + 9, falla ? kRojo : kMenta, 0.55f);
          x += an + 9;
        }
      }
      if (v == 2) p.Txt("+2", x1 - 16, y1 - 16, 48, kAmbar, 2, 1);
      break;
    }
    case kFallos: {
      const float al = v ? 1.0f : 0.4f, x = kCx - 74, y = kV0 + 26;
      p.Hoja(x, y, 148, 228, al);
      const float R = 42, cy = y + 72;
      p.Campo(kCx - R, cy - R, kCx + R, cy + R + 3, 0, kMenta, [&](float a, float b) {
        return std::clamp(0.5f - Pintor::Craneo((a - kCx) / R, (b - cy) / R) * R, 0.0f, 1.0f) * al;
      });
      const int escritas = v ? int(std::fmod(t * 2.5f, 9.0f)) : 0;
      for (int i = 0; i < std::min(5, escritas); ++i) p.Rect(x + 18, y + 136 + i * 16, x + 60 + Ruido(i + 5) * 66, y + 143 + i * 16, kMenta, 0.8f);
      if (!v) p.Linea(kCx - 100, kCy + 100, kCx + 100, kCy - 100, 7, kRojo, 0.9f);
      break;
    }
    case kCarpeta: {
      const float x = kCx - 118, y = kCy - 50, sube = 12 + 10 * std::sin(t * 1.6f);
      for (int i = 0; i < 3; ++i) p.Hoja(x + 26 + i * 52, y - 26 - sube * (i == 1 ? 1.5f : 0.7f), 78, 120);
      for (int i = 0; i < 3; ++i) p.Rect(x + 38 + i * 52, y - 8 - sube * (i == 1 ? 1.5f : 0.7f), x + 84 + i * 52, y - 3 - sube * (i == 1 ? 1.5f : 0.7f), kRojo, 0.8f);
      p.Poli({{x, y}, {x + 80, y}, {x + 96, y + 18}, {x + 236, y + 18}, {x + 236, y + 146}, {x, y + 146}}, kFondo);
      p.Contorno({{x, y}, {x + 80, y}, {x + 96, y + 18}, {x + 236, y + 18}, {x + 236, y + 146}, {x, y + 146}}, 2.5f, kMenta);
      p.Txt("SD:/", x + 118, y + 96, 34, kMenta, 1, 1);
      break;
    }
    default: break;
  }
  p.SinRecorte();

  // What the terminal has not printed yet: the empty screen again, and the cursor where it goes
  const float r = entra_ - kAbierto;
  auto imprime = [&](float x0, float y0, float x1, float y1, float hecho, float cursor = 11) {
    if (hecho >= 1) return;
    const float x = x0 + (x1 - x0) * std::max(hecho, 0.0f);
    p.Tapar(x, y0, x1, y1);
    if (hecho > 0) p.Rect(x, y0 + 5, std::min(x + cursor, x1), y1 - 5, kMenta);
  };
  if (r < 1) {
    imprime(kX0, 30, kX0 + 420, 72, r / 0.22f);
    imprime(kX0 + 420, 30, kD1 + 2, 72, (r - 0.18f) / 0.15f);
    imprime(kX0, 78, kD1 + 2, 112, (r - 0.10f) / 0.25f);
  }
  for (int i = 0; i < kFilaPrimera[pestana_ + 1] - kFilaPrimera[pestana_]; ++i)
    imprime(kX0, kF0 + kPaso * i, kX1, kF0 + kPaso * i + 38, std::min((r - 0.22f - i * 0.06f) / 0.16f, (filas_t_ - i * 0.018f) / 0.09f));
  const float fr = std::min(r - 0.45f, frase_t_);
  for (int i = 0; i < renglones; ++i) imprime(kD0 + 2, kQ0 + 12 + i * 29, kD1 - 2, std::min(kQ0 + 41 + i * 29, kQ1 - 2), (fr - i * 0.13f) / 0.13f);
  if (r < 1) {  // the picture comes down behind a bright line
    const float y = kV0 + 1 + (kV1 - kV0 - 2) * Tramo(r, 0.45f, 0.95f);
    p.Tapar(kD0 + 1, y, kD1 - 1, kV1 - 1);
    if (r > 0.45f && r < 0.95f) p.Rect(kD0 + 1, y, kD1 - 1, y + 3, kTituloC);
    p.Tapar(kD0, 588, kD1 + 2, 660);
  }

  // Keys
  if (r < 0.8f) {
  } else if (dlg_ == Dlg::kNinguno) {
    const bool cambios = !(a_ == guardados_);
    float x = p.Tecla("B", cambios ? T(kTeclaAtras) : T(kTeclaJugar), kD1, 686);
    x = p.Tecla("+", T(kTeclaAplicar), x, 686, cambios ? 1 : 0.35f);
    x = p.Tecla("A", T(kTeclaElegir), x, 686);
    if (aviso_t_ > 0) p.TxtMax(aviso_mal_ ? T(kGuardadoMal) : T(kGuardado), kX0, 686, 19, x - kX0, aviso_mal_ ? kRojo : kTituloC);
  } else {
    p.Rect(0, 0, 1280, 720, Color{0, 6, 3}, 0.72f);
    const bool barra = dprog_ >= 0;
    const float x0 = 270, x1 = 1010, cuerpo = dc_.empty() ? 0 : 130;
    const float alto_d = 78 + cuerpo + (barra ? 52 : 0) + 48 * db_.size() + 14, y0 = 360 - alto_d / 2;
    p.Rect(x0, y0, x1, y0 + alto_d, kFondo);
    p.Marco(x0, y0, x1, y0 + alto_d, kMarco, 1.5f);
    p.TxtMax(dt_.c_str(), x0 + 32, y0 + 48, 28, x1 - x0 - 64, kTituloC, 0, 1);
    float y = y0 + 78;
    if (cuerpo > 0) p.Parrafo(dc_.c_str(), x0 + 32, y + 18, x1 - x0 - 64, 21, 27, 5, kFraseC), y += cuerpo;
    if (barra) {  // the game's double-framed TRACKING bar
      p.Marco(x0 + 32, y, x1 - 32, y + 34, kTexto, 2), p.Marco(x0 + 37, y + 5, x1 - 37, y + 29, kTexto, 1.5f);
      p.Rect(x0 + 40, y + 8, x0 + 40 + (x1 - x0 - 80) * std::clamp(dprog_, 0.0f, 1.0f), y + 26, kMenta);
      y += 52;
    }
    for (int i = 0; i < int(db_.size()); ++i, y += 48) {
      if (i == de_) p.Rect(x0 + 32, y, x1 - 32, y + 38, kMenta);
      else p.Marco(x0 + 32, y, x1 - 32, y + 38, kBorde, 1, 0.6f);
      p.TxtMax(db_[i].c_str(), x0 + 48, y + 27, 22, x1 - x0 - 96, i == de_ ? kOscuro : kTexto, 0, i == de_);
    }
    if (!db_.empty()) p.Tecla("A", T(kTeclaElegir), p.Tecla("B", T(kTeclaAtras), kD1, 686), 686);
  }
  problema = p.problema;
}

}  // namespace rex::ui::bdmenu

#endif  // FC3_GAME_BD
