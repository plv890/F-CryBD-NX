// Draws every screen of the settings menu on the laptop and checks it: nothing cut or without a glyph in any language,
// and the navigation rules. Usage: preview OUT_DIR   (writes .ppm files; run.py turns them into .png)
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <rex/input/ajustes_mando.h>
#include <rex/x360/deko/escala_dinamica.h>
#include <rex/ui/bd_menu.h>
#define REX_PANTALLA_CARGA_BD_IMPLEMENTATION
#include <rex/ui/pantalla_carga_bd.h>

#include "tubo_pc.h"

#include <chrono>
#include <cstdio>

using namespace rex::ui::bdmenu;

static int fallos = 0;
#define EXIGE(c, ...) do { if (!(c)) { ++fallos; std::printf("FAIL %s:%d ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::puts(""); } } while (0)

struct Falso : Anfitrion {
  std::string previa = "0.9.2";
  Ajustes guardado;
  int guardados = 0, vibraciones = 0, vaciados = 0, copias = 0, restaurados = 0, instalados = 0;
  bool falla_guardar = false;
  InfoUpd upd;
  Tarea copia = Tarea::kCorriendo;
  std::string Version() override { return "0.9.3"; }
  std::string VersionAnterior() override { return previa; }
  int IdiomaConsola() override { return 2; }
  bool EnDock() override { return true; }
  bool Guardar(const Ajustes& a) override { if (falla_guardar) return false; guardado = a; ++guardados; return true; }
  void Vibrar(int) override { ++vibraciones; }
  bool DatosCopia(std::string& r, uint64_t& b, uint64_t& l) override { r = "/switch/fcbd-nx/save-backups/20261224-053012"; b = 3400000; l = 41ull << 30; return true; }
  void IniciarCopia() override { ++copias; }
  Tarea EstadoCopia(std::string& m, float& p) override { m = "/switch/fcbd-nx/save-backups/20261224-053012"; p = 0.6f; return copia; }
  int VaciarCache(std::string&) override { ++vaciados; return 0; }
  bool RestaurarAnterior(std::string&) override { ++restaurados; return true; }
  void Informes(std::string& r, std::string& u, std::string& f) override { r = "/switch/fcbd-nx/logs/rex"; u = "rex_crash.log"; f = "2026-12-24 05:30"; }
  void BuscarActualizacion() override {}
  InfoUpd Actualizacion() override { return upd; }
  void InstalarActualizacion() override { ++instalados; upd.estado = EstadoUpd::kBajando; upd.mb_bajados = 12; }
};

static Ajustes Base() {
  Ajustes a;
  a.v[kFsr] = 1, a.v[kNitidez] = 40, a.v[kAniso] = 3, a.v[kPortatil] = 1, a.v[kGiro] = 1, a.v[kGiroSens] = 35;
  a.v[kZona] = 10, a.v[kVibra] = 1, a.v[kVibraFuerza] = 70, a.v[kFallos] = 1;
  return a;
}

static std::vector<uint8_t> px;
static void Foto(Menu& m, const std::string& f, int w = 1280, int h = 720) {
  px.resize(size_t(w) * h * 4);
  m.Pintar(px.data(), w, h);
  EXIGE(m.problema.empty(), "%s: %s", f.c_str(), m.problema.c_str());
  if (f.empty() || f[0] == '-') return;
  FILE* o = std::fopen((f + ".ppm").c_str(), "wb");
  std::fprintf(o, "P6 %d %d 255\n", w, h);
  std::vector<uint8_t> rgb(size_t(w) * h * 3);
  for (size_t i = 0; i < size_t(w) * h; ++i) rgb[i * 3] = px[i * 4], rgb[i * 3 + 1] = px[i * 4 + 1], rgb[i * 3 + 2] = px[i * 4 + 2];
  std::fwrite(rgb.data(), 1, rgb.size(), o);
  std::fclose(o);
}
static Entrada Pulsa(bool Entrada::*b) { Entrada e; e.*b = true; return e; }

// The settings' own arithmetic: sticks, gyroscope, dynamic resolution.
static void Mando() {
  using namespace rex::input;
  const auto cerca = [](float a, float b) { return std::fabs(a - b) < 0.002f; };
  EXIGE(ZonaMuerta({0.09f, 0}, 0.10f).x == 0, "dead zone lets 9%% through");
  EXIGE(cerca(ZonaMuerta({1, 0}, 0.10f).x, 1) && cerca(ZonaMuerta({0, -1}, 0.30f).y, -1), "dead zone loses the end");
  EXIGE(cerca(ZonaMuerta({0.55f, 0}, 0.10f).x, 0.5f), "dead zone not rescaled");
  EXIGE(ZonaMuerta({0.3f, -0.4f}, 0).y == -0.4f, "dead zone 0 changes the stick");
  EXIGE(GiroAPalanca(0.001f, 0.001f, 100, false, false).x == 0, "tremor moves the sight");
  EXIGE(cerca(GiroAPalanca(0, -0.25f, 35, false, false).x, 0.7f), "gyro scale");
  EXIGE(cerca(GiroAPalanca(0, -0.25f, 35, true, false).x, -0.7f), "gyro invert X");
  EXIGE(cerca(GiroAPalanca(0.25f, 0, 35, false, true).y, -0.7f), "gyro invert Y");
  EXIGE(SumarGiro({0.3f, 0.1f}, {}, 0.24f).x == 0.3f, "no gyro changes the stick");
  EXIGE(SumarGiro({}, {0.01f, 0}, 0.24f).x > 0.24f, "small tilt lost in the game's dead zone");
  EXIGE(SumarGiro({0.9f, 0}, {0.5f, 0}, 0.24f).x == 1, "stick and gyro past the end");
}

// A made-up console: the frame time is the slower of processor and graphics, never under the 30 FPS limit.
static void Dinamica(const char* que, double cpu, double gpu720, uint32_t maximo, uint32_t espera_min, uint32_t espera_max) {
  rex::x360::EscalaDinamica d;
  uint32_t q = maximo, cambios = 0;
  int lentos = 0;
  for (int f = 0; f < 6000; ++f) {
    const double ms = std::max({33.33, cpu, gpu720 * q * q / 16.0});
    const uint32_t antes = q;
    q = d.Paso(ms, q, 3, maximo);
    EXIGE(q >= 3 && q <= maximo && std::abs(int(q) - int(antes)) <= 1, "%s: q %u", que, q);
    if (f >= 600) lentos += ms > 35.5, cambios += q != antes;
  }
  EXIGE(q >= espera_min && q <= espera_max, "%s: ends at %up", que, q * 180);
  std::printf("dynamic %-22s %4up, %5.1f%% late frames, %u changes in 5400 frames\n", que, q * 180, lentos / 54.0, cambios);
  if (cpu < 34) EXIGE(lentos < 5400 * 0.12, "%s: %d late frames", que, lentos);
}

// The opening and the closing, and a film of them (raw RGB on a file, 30 a second) when asked.
static void Entrada_y_salida(const std::string& d, bool pelicula) {
  constexpr int W = 1280, H = 720;
  std::vector<uint8_t> a(W * H * 4), b(W * H * 4), completo(W * H * 4);
  auto mide = [&](const std::vector<uint8_t>& v) { double s = 0; for (size_t i = 1; i < v.size(); i += 4) s += v[i]; return s / (W * H); };
  FILE* f = pelicula ? std::fopen((d + "pelicula.rgb").c_str(), "wb") : nullptr;
  Falso h;
  Menu m(kRu, Base(), h);
  m.Entrar();
  EXIGE(m.FaltaFoto(W, H), "the opening must ask for the startup screen");
  double negro = 1e9;
  int guardada = 0;
  auto cuadro = [&](const Entrada& e) {
    m.Paso(e, 1 / 30.0f);
    if (m.FaltaFoto(W, H)) {
      rex::ui::bd::ConfigPantallaCarga c;
      c.idioma = kRu, c.version_actual = "0.1";
      rex::ui::bd::RenderizarPantallaCargaBD(a.data(), W, H, c);
      m.Foto(a.data(), W, H);
    }
    m.Pintar(a.data(), W, H);
    VerTubo(m.EstadoTubo(), a.data(), W, H, b.data(), W, H);
    negro = std::min(negro, mide(b));
    if (f) for (size_t i = 0; i < b.size(); i += 4) std::fwrite(&b[i], 1, 3, f);
    ++guardada;
  };
  for (int i = 0; i < 20; ++i) cuadro({});
  EXIGE(m.entrando(), "the menu answers before it is there");
  EXIGE(negro < 0.5, "the tube never went dark (%.2f)", negro);
  for (int i = 0; i < 55; ++i) cuadro({});
  EXIGE(!m.entrando(), "the opening does not end");
  {  // printed whole: the same picture as a menu that never had an opening
    Falso h2;
    Menu n(kRu, Base(), h2);
    for (int i = 0; i < 75; ++i) n.Paso({}, 1 / 30.0f);
    n.Pintar(completo.data(), W, H);
    m.Pintar(a.data(), W, H);
    EXIGE(a == completo, "the opening leaves something unprinted");
  }
  if (f) {
    for (int i = 0; i < 3; ++i) { cuadro(Pulsa(&Entrada::abajo)); for (int j = 0; j < 11; ++j) cuadro({}); }
    cuadro(Pulsa(&Entrada::r));
    for (int i = 0; i < 40; ++i) cuadro({});
  }
  m.Cerrar();
  for (int i = 0; i < 12; ++i) cuadro({});
  EXIGE(!m.Cerrado(), "closed too soon");
  for (int i = 0; i < 3; ++i) cuadro({});
  EXIGE(m.Cerrado(), "never closes");
  EXIGE(mide(b) < 0.5, "the closing leaves light (%.2f)", mide(b));
  if (f) std::fclose(f);
  {  // a press cuts it short and does nothing else
    Falso h2;
    Menu n(kRu, Base(), h2);
    n.Entrar();
    n.Paso({}, 0.1f);
    EXIGE(n.Paso(Pulsa(&Entrada::b), 0.1f) == Salida::kSeguir && !n.entrando(), "a press must skip the opening");
    EXIGE(n.Paso(Pulsa(&Entrada::abajo), 0.1f) == Salida::kSeguir && n.fila() == kNitidez, "the next press must work");
  }
}

int main(int argc, char** argv) {
  Entrada_y_salida(std::string(argv[1]) + "/", argc > 2);
  if (argc > 2) return fallos != 0;
  Mando();
  Dinamica("light scene", 20, 10, 6, 6, 6);
  Dinamica("handheld heavy", 20, 45, 4, 3, 4);
  Dinamica("docked, 900p fits", 20, 21, 6, 5, 6);
  Dinamica("processor is slow", 45, 10, 4, 3, 4);
  const std::string d = std::string(argv[1]) + "/";
  static const char* const kL[] = {"en", "ru", "fr", "de", "es", "it"};
  using E = Entrada;

  for (int l = 0; l < kIdiomas; ++l) {  // the startup screen that says how to open the menu
    rex::ui::bd::ConfigPantallaCarga c;
    c.idioma = l, c.version_actual = "0.9.3";
    if (l % 2) c.estado = rex::ui::bd::EstadoActualizacion::kDisponible, c.version_nueva = "0.9.4";
    px.assign(1280 * 720 * 4, 0);
    rex::ui::bd::RenderizarPantallaCargaBD(px.data(), 1280, 720, c);
    FILE* o = std::fopen((d + "inicio_" + kL[l] + ".ppm").c_str(), "wb");
    std::fprintf(o, "P6 1280 720 255\n");
    for (size_t i = 0; i < px.size(); i += 4) std::fwrite(&px[i], 1, 3, o);
    std::fclose(o);
  }
  for (int l = 0; l < kIdiomas; ++l) {
    for (int f = 0; f < kFilas; ++f) {
      Falso h;
      Menu m(l, Base(), h);
      m.IrA(f);
      m.Paso({}, 1.3f);
      Foto(m, l == kRu ? d + "ru_" + std::to_string(100 + f).substr(1) : (f == kPortatil || f == kGiro || f == kAnterior || f == kRegistro) ? d + kL[l] + "_" + std::to_string(100 + f).substr(1) : "-");
      // every value of the row, with every other switch both ways
      for (int i = 0; i < 40; ++i) { m.Paso(Pulsa(&E::der), 0.1f); Foto(m, "-"); }
    }
    for (int s = 0; s <= int(EstadoUpd::kHecho); ++s) {
      Falso h;
      h.upd = {EstadoUpd(s), "0.9.4", "HTTP 503", 48, 21};
      Menu m(l, Base(), h);
      m.IrA(kActualizar);
      m.Paso(Pulsa(&E::a), 0.1f);
      Foto(m, l == kRu && (s == 1 || s == 5) ? d + "upd_" + std::to_string(s) : "-");
    }
    for (int f : {int(kCopia), int(kCache), int(kAnterior), int(kCarpeta)}) {
      Falso h;
      Menu m(l, Base(), h);
      m.IrA(f);
      m.Paso(Pulsa(&E::a), 0.1f);
      EXIGE(m.dialogo(), "row %d opened nothing", f);
      Foto(m, l == kRu ? d + "dlg_" + std::to_string(f) : "-");
      if (f == kCarpeta) continue;
      m.Paso(Pulsa(&E::a), 0.1f);  // the preselected button is Cancel
      EXIGE(!m.dialogo() && !h.vaciados && !h.copias && !h.restaurados, "Cancel did something in %d", f);
      m.Paso(Pulsa(&E::a), 0.1f), m.Paso(Pulsa(&E::abajo), 0.1f), m.Paso(Pulsa(&E::a), 0.1f);
      EXIGE(h.vaciados + h.copias + h.restaurados == 1, "confirm did not act in %d", f);
      if (f == kCopia) { h.copia = Tarea::kHecha; m.Paso(Pulsa(&E::b), 0.1f); EXIGE(m.dialogo(), "copy result skipped"); }
      Foto(m, "-");
      if (f == kAnterior) EXIGE(m.Paso(Pulsa(&E::b), 0.1f) == Salida::kCerrarJuego, "restore must restart");
    }
    {  // a new version found while the menu is open: every tab says so, and only then
      Falso h;
      h.upd = {EstadoUpd::kAlDia, "", "", 0, 0};
      Menu m(l, Base(), h);
      m.Paso({}, 0.1f), m.Pintar((px.resize(1280 * 720 * 4), px.data()), 1280, 720);
      const std::vector<uint8_t> sin = px;
      h.upd = {EstadoUpd::kDisponible, "10.11.12", "", 48, 0};
      for (int i = 0; i < 10; ++i) m.Paso({}, 0.1f);
      Foto(m, "-");
      EXIGE(std::memcmp(sin.data() + 1280 * 4 * 44, px.data() + 1280 * 4 * 44, 1280 * 4 * 18) != 0, "no notice of the new version");
      for (int f : {int(kFsr), int(kActualizar), int(kCopia)})
        m.IrA(f), Foto(m, l == kRu ? d + "nueva_" + std::to_string(f) : l == kDe && f == kActualizar ? d + "nueva_de" : "-");
      h.upd.estado = EstadoUpd::kAlDia;
      for (int i = 0; i < 10; ++i) m.Paso({}, 0.1f);
      m.IrA(kFsr), m.Pintar(px.data(), 1280, 720);
      EXIGE(std::memcmp(sin.data() + 1280 * 4 * 44 + 700 * 4, px.data() + 1280 * 4 * 44 + 700 * 4, 400 * 4) == 0, "the notice stayed");
    }
    Falso h;
    Menu m(l, Base(), h);
    m.Paso(Pulsa(&E::der), 0.1f), m.Paso(Pulsa(&E::b), 0.1f);
    EXIGE(m.dialogo(), "leaving with changes did not ask");
    Foto(m, l == kRu ? d + "dlg_salir" : "-");
  }

  // Leaving
  for (int boton = 0; boton < 3; ++boton) {
    Falso h;
    Menu m(kRu, Base(), h);
    m.Paso(Pulsa(&E::der), 0.1f);
    EXIGE(m.ajustes().v[kFsr] == 0, "right did not change FSR");
    EXIGE(m.Paso(Pulsa(&E::b), 0.1f) == Salida::kSeguir, "left at once");
    for (int i = 0; i < boton; ++i) m.Paso(Pulsa(&E::abajo), 0.1f);
    const Salida s = m.Paso(Pulsa(&E::a), 0.1f);
    EXIGE(s == (boton == 1 ? Salida::kSeguir : Salida::kJugar), "leave button %d", boton);
    EXIGE(h.guardados == (boton == 0), "leave button %d saved %d", boton, h.guardados);
    EXIGE(m.ajustes().v[kFsr] == (boton == 2), "leave button %d value", boton);
  }
  {
    Falso h;
    Menu m(kRu, Base(), h);
    EXIGE(m.Paso(Pulsa(&E::b), 0.1f) == Salida::kJugar, "B without changes must start the game");
    m.Paso(Pulsa(&E::der), 0.1f);
    m.Paso(Pulsa(&E::abajo), 0.1f);
    EXIGE(m.fila() == kAniso, "FSR off: sharpness must be skipped");
    EXIGE(m.ajustes().v[kNitidez] == 40, "sharpness value lost");
    m.Paso(Pulsa(&E::mas), 0.1f);
    EXIGE(h.guardados == 1 && h.guardado.v[kFsr] == 0, "+ did not save");
    m.Paso(Pulsa(&E::mas), 0.1f);
    EXIGE(h.guardados == 1, "+ saved with nothing changed");
    m.IrA(kGiro), m.Paso(Pulsa(&E::izq), 0.1f), m.Paso(Pulsa(&E::abajo), 0.1f);
    EXIGE(m.fila() == kDistribucion, "gyro off: its rows must be skipped");
    m.Paso(Pulsa(&E::arriba), 0.1f);
    EXIGE(m.fila() == kGiro, "back up");
    m.IrA(kVibraFuerza), m.Paso(Pulsa(&E::der), 0.1f);
    EXIGE(h.vibraciones == 1, "no test pulse");
    h.falla_guardar = true;
    m.Paso(Pulsa(&E::mas), 0.1f);
    EXIGE(m.Paso(Pulsa(&E::b), 0.1f) == Salida::kSeguir && m.dialogo(), "a failed save must leave the changes pending");
    Foto(m, "-");
    for (int i = 0; i < 9; ++i) m.Paso(Pulsa(&E::b), 0.1f), m.Paso(Pulsa(&E::r), 0.1f);
  }
  {
    Falso h;
    h.previa.clear();
    Menu m(kRu, Base(), h);
    m.IrA(kAnterior), m.Paso(Pulsa(&E::a), 0.1f);
    EXIGE(!m.dialogo(), "no previous version: must not open");
    Foto(m, d + "sin_anterior");
    h.upd = {EstadoUpd::kDisponible, "0.9.4", "", 48, 0};
    m.IrA(kActualizar), m.Paso(Pulsa(&E::a), 0.1f), m.Paso(Pulsa(&E::abajo), 0.1f), m.Paso(Pulsa(&E::a), 0.1f);
    EXIGE(h.instalados == 1 && m.dialogo(), "update did not start");
    m.Paso(Pulsa(&E::b), 0.1f);
    EXIGE(m.dialogo(), "B closed the update in progress");
  }
  // cost of a picture at 1080p
  Falso h;
  Menu m(kRu, Base(), h);
  double peor = 0;
  for (int f = 0; f < kFilas; ++f) {
    m.IrA(f), m.Paso({}, 0.4f), Foto(m, "-", 1920, 1080);
    const auto a = std::chrono::steady_clock::now();
    for (int i = 0; i < 5; ++i) m.Pintar(px.data(), 1920, 1080);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count() / 5;
    if (ms > peor) peor = ms, std::printf("row %d: %.1f ms at 1080p\n", f, ms);
  }
  std::printf("%s, %d failures\n", fallos ? "FAILED" : "OK", fallos);
  return fallos != 0;
}
