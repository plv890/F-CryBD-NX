// Blood Dragon settings menu: model and picture, with no console code, so the laptop can draw and test every screen
// (tools/bd-menu/preview.cpp). The console side is sdk/src/ui/deko3d/bd_menu_switch.cpp.
// Design: the owner's Blood-Dragon-Menu.html. Everything is drawn by code: no Ubisoft picture is copied.
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <rex/ui/bd_menu_textos.h>
#include <rex/ui/bd_tubo.h>

namespace rex::ui::bdmenu {

// One integer per row; command rows keep 0. Percentages are 0..100, lists are the index shown.
struct Ajustes {
  int v[kFilas] = {};
  bool operator==(const Ajustes& o) const {
    for (int i = 0; i < kFilas; ++i)
      if (v[i] != o.v[i]) return false;
    return true;
  }
};

// The list values, shared with the code that writes the settings.
inline constexpr int kAnisoValor[5] = {0, 2, 4, 8, 16};
inline constexpr int kPortatilP[2] = {540, 720};
inline constexpr int kDockP[3] = {720, 900, 1080};

struct Entrada {
  // One-shot presses (the host adds auto-repeat to the directions)
  bool arriba = false, abajo = false, izq = false, der = false, l = false, r = false, a = false, b = false, mas = false;
  // Live state for the pictures: buttons held by their printed letter, sticks -1..1, and what the gyro would add to the
  // right stick with the values on screen (-1..1)
  bool ha = false, hb = false, hx = false, hy = false, zl = false;
  float lx = 0, ly = 0, rx = 0, ry = 0, gx = 0, gy = 0;
};

enum class Tarea { kCorriendo, kHecha, kError };

enum class EstadoUpd { kBuscando, kDisponible, kAlDia, kSinRed, kError, kBajando, kInstalando, kHecho };
struct InfoUpd {
  EstadoUpd estado = EstadoUpd::kBuscando;
  std::string version, error;
  uint32_t mb = 0, mb_bajados = 0;
};

struct Anfitrion {
  virtual ~Anfitrion() = default;
  virtual std::string Version() = 0;
  virtual std::string VersionAnterior() = 0;  // empty: there is none on the card
  virtual int IdiomaConsola() = 0;            // what "Auto" gives: 1..6, the index of kNombreIdioma
  virtual bool EnDock() = 0;
  virtual bool Guardar(const Ajustes& a) = 0;
  virtual void Vibrar(int por_ciento) = 0;
  virtual bool DatosCopia(std::string& ruta, uint64_t& bytes, uint64_t& libres) = 0;  // false: no saves
  virtual void IniciarCopia() = 0;
  virtual Tarea EstadoCopia(std::string& mensaje, float& progreso) = 0;
  virtual int VaciarCache(std::string& error) = 0;  // 0 cleared, 1 already empty, 2 error
  virtual bool RestaurarAnterior(std::string& error) = 0;
  virtual void Informes(std::string& ruta, std::string& ultimo, std::string& fecha) = 0;
  virtual void BuscarActualizacion() = 0;
  virtual InfoUpd Actualizacion() = 0;
  virtual void InstalarActualizacion() = 0;
};

enum class Salida { kSeguir, kJugar, kCerrarJuego };

class Menu {
 public:
  Menu(int idioma, const Ajustes& actuales, Anfitrion& anfitrion);
  ~Menu();
  Salida Paso(const Entrada& e, float dt);
  void Pintar(uint8_t* rgba, uint32_t ancho, uint32_t alto);

  // Opening: the startup screen loses its tracking, the tube goes off and comes back on, and the terminal prints the menu.
  // The host gives the picture of the startup screen when FaltaFoto. Any press goes straight to the menu.
  void Entrar() { entra_ = 0; }
  bool FaltaFoto(uint32_t ancho, uint32_t alto) const;
  void Foto(const uint8_t* rgba, uint32_t ancho, uint32_t alto);
  // Closing: the tube goes off. Keep calling Paso and Pintar until Cerrado.
  void Cerrar() { cierra_ = 0; }
  bool Cerrado() const;
  bool entrando() const;       // the menu does not answer yet
  Tubo EstadoTubo() const;     // what the shader needs now

  int fila() const { return fila_; }
  const Ajustes& ajustes() const { return a_; }
  bool dialogo() const { return dlg_ != Dlg::kNinguno; }
  bool Activa(int fila) const;            // false: skipped by the cursor and drawn dim
  std::string TextoValor(int fila) const;
  void IrA(int fila);
  // Set by Pintar: a text that did not fit or a letter the font lacks (the laptop test fails on it).
  std::string problema;

 private:
  enum class Dlg { kNinguno, kCache, kCopia, kCopiando, kAnterior, kSalir, kAviso, kUpd, kReiniciar };
  void Mover(int d);
  void Cambiar(int d);
  void Abrir(int fila);
  void Mostrar(Dlg d, std::string titulo, std::string cuerpo, std::vector<std::string> botones, int elegido = 0);
  Salida PasoDialogo(const Entrada& e);
  void RefrescarUpd();
  const char* T(const Texto& t) const { return t.t[idioma_]; }
  std::string Nota(int fila) const;
  const char* Frase(int fila) const;

  struct Pintor;
  std::unique_ptr<Pintor> p_;
  Anfitrion& h_;
  int idioma_;
  Ajustes a_, guardados_;
  int pestana_ = 0, fila_ = 0;
  int recordada_[kPestanas];
  double t_ = 0;
  float entra_ = 1e6f, cierra_ = -1;                // seconds since Entrar, since Cerrar (< 0: open)
  float filas_t_ = 1e6f, frase_t_ = 1e6f;           // since the tab changed, since the row did: they are printed again
  std::vector<uint8_t> foto_;
  uint32_t foto_w_ = 0, foto_h_ = 0;
  Entrada e_;
  float mira_x_ = 0, mira_y_ = 0;  // the sight of the gyro pictures
  float aviso_t_ = 0;              // seconds left of the line "Saved"
  bool aviso_mal_ = false;
  std::string version_, anterior_;
  std::string nueva_;       // a newer version that can be installed; empty: none known
  float mirar_nueva_ = 0;   // seconds until the host is asked again
  int auto_ = 1;

  Dlg dlg_ = Dlg::kNinguno;
  std::string dt_, dc_;
  std::vector<std::string> db_;
  int de_ = 0;
  float dprog_ = -1;  // progress bar of the dialog, or -1
  InfoUpd upd_;
};

}  // namespace rex::ui::bdmenu
