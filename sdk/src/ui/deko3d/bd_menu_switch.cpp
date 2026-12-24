// The console side of the Blood Dragon settings menu: see rex/ui/bd_menu_switch.h.
#if defined(FC3_GAME_BD) && defined(__SWITCH__)

#include <rex/ui/bd_menu_switch.h>
#include <rex/ui/cambio_archivos.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include <switch.h>

#include <rex/audio/pista_xma.h>
#include <rex/audio/switch/musica_menu.h>
#include <rex/cvar.h>
#include <rex/filesystem.h>
#include <rex/filesystem/entry.h>
#include <rex/filesystem/file.h>
#include <rex/filesystem/vfs.h>
#include <rex/input/ajustes_mando.h>
#include <rex/input/switch/giroscopio.h>
#include <rex/logging.h>
#include <rex/logging/sink.h>
#include <rex/runtime.h>
#include <rex/ui/bd_menu.h>
#include <rex/ui/fc3_updater.h>
#include <rex/ui/pantalla_carga.h>
#include <rex/ui/presenter.h>
#include <rex/ui/switch_saltynx.h>

#include <spdlog/sinks/rotating_file_sink.h>

REXCVAR_DEFINE_BOOL(fcbd_menu_config, true, "fcbd",
                    "Read the settings menu's file (fcbd_menu.toml) over this one; false = only this file counts");
REXCVAR_DEFINE_INT32(fcbd_menu_musica, 60, "fcbd",
                     "Volume of the settings menu's music, percent (0 = none). It is the main menu's theme, read from the "
                     "player's copy of the game");
REXCVAR_DEFINE_BOOL(fcbd_menu_crt, true, "fcbd", "The settings menu is seen through a CRT (curved glass, scan lines, glow)");
REXCVAR_DEFINE_INT32(fcbd_registro, 0, "fcbd", "The settings menu's log row: 0 = as log_to_file says, 1 = errors only");
REXCVAR_DEFINE_BOOL(switch_crash_reports, true, "Switch", "Write logs/rex/rex_crash.log when the game crashes");

extern "C" const char* RexSwitchLogDir(void);
extern "C" void RexSwitchEnsureLogDir(void);
extern "C" void RexSwitchCrashReports(bool on);         // exception_handler_switch.cpp
extern "C" void RexSwitchCrashContext(const char* line);

namespace rex::x360 {
void PrecargarCacheDksh();  // rex/x360/deko/render.h
}

namespace rex::ui::bdmenu {
namespace {

namespace fs = std::filesystem;
using rex::cvar::GetFlagByName;
using rex::cvar::SetFlagByName;

fs::path Carpeta() { return rex::filesystem::GetExecutableFolder(); }
fs::path RutaAjustes() { return Carpeta() / "fcbd_menu.toml"; }

bool Si(const char* cvar) { return GetFlagByName(cvar) == "true"; }
int Num(const char* cvar) { return std::atoi(GetFlagByName(cvar).c_str()); }

bool EnDockAhora() {
  return rex::ui::switch_saltynx::BaseMode(appletGetOperationMode() == AppletOperationMode_Console);
}

// kNombreIdioma's order, as the values of the `language` setting.
constexpr const char* kLanguage[7] = {"auto", "english", "russian", "french", "german", "spanish", "italian"};

template <size_t N>
int Indice(const int (&lista)[N], int valor, int si_no) {
  for (size_t i = 0; i < N; ++i)
    if (lista[i] == valor) return int(i);
  return si_no;
}

// ---- Settings: cvars <-> rows

Ajustes Leer() {
  Ajustes a;
  a.v[kFsr] = Si("fc3_dk_fsr1") && Si("fc3_dk_fsr1_pantalla");
  a.v[kNitidez] = std::clamp((100 - Num("fc3_dk_fsr1_nitidez") / 2 + 2) / 5 * 5, 0, 100);
  a.v[kAniso] = Indice(kAnisoValor, Num("nfsmw_nativo_anisotropico"), 0);
  const int base = Num("fc3_dk_escala_3d") * 180;  // without the rows below, the scale of fcbd.toml
  const int portatil = Num("fcbd_res_portatil"), dock = Num("fcbd_res_dock");
  a.v[kPortatil] = Indice(kPortatilP, portatil ? portatil : base, 0);
  a.v[kDock] = Indice(kDockP, dock ? dock : base, 0);
  a.v[kDinamica] = Si("fcbd_res_dinamica");
  a.v[kLimite] = Num("fcbd_limite_fps") <= 0;
  a.v[kGiro] = std::clamp(Num("input_gyro"), 0, 2);
  a.v[kGiroSens] = std::clamp(Num("input_gyro_sensitivity"), 5, 100);
  a.v[kInvX] = Si("input_gyro_invert_x");
  a.v[kInvY] = Si("input_gyro_invert_y");
  a.v[kDistribucion] = Si("input_xbox_layout");
  a.v[kZona] = std::clamp(Num("input_deadzone"), 0, 30);
  a.v[kVibra] = Si("input_rumble");
  a.v[kVibraFuerza] = std::clamp((Num("input_rumble_strength") + 5) / 10 * 10, 10, 100);
  const std::string idioma = GetFlagByName("language");
  for (int i = 0; i < 7; ++i)
    if (idioma == kLanguage[i]) a.v[kIdiomaJuego] = i;
  a.v[kFps] = Si("switch_contador_fps");
  a.v[kTelemetria] = Si("switch_profile_fps_csv");
  a.v[kRegistro] = Num("fcbd_registro") == 1;
  a.v[kFallos] = Si("switch_crash_reports");
  return a;
}

struct Clave {
  const char* nombre;
  std::string valor;
  bool texto = false;
};

std::vector<Clave> Claves(const Ajustes& a) {
  const auto si = [](int v) { return std::string(v ? "true" : "false"); };
  const auto n = [](int v) { return std::to_string(v); };
  return {
      {"fc3_dk_fsr1", si(a.v[kFsr])},
      {"fc3_dk_fsr1_pantalla", si(a.v[kFsr])},
      {"fc3_dk_fsr1_nitidez", n((100 - a.v[kNitidez]) * 2)},
      {"nfsmw_nativo_anisotropico", n(kAnisoValor[a.v[kAniso]])},
      {"fcbd_res_portatil", n(kPortatilP[a.v[kPortatil]])},
      {"fcbd_res_dock", n(kDockP[a.v[kDock]])},
      {"fcbd_res_dinamica", si(a.v[kDinamica])},
      {"fcbd_limite_fps", n(a.v[kLimite] ? 0 : 30)},
      {"input_gyro", n(a.v[kGiro])},
      {"input_gyro_sensitivity", n(a.v[kGiroSens])},
      {"input_gyro_invert_x", si(a.v[kInvX])},
      {"input_gyro_invert_y", si(a.v[kInvY])},
      {"input_xbox_layout", si(a.v[kDistribucion])},
      {"input_deadzone", n(a.v[kZona])},
      {"input_rumble", si(a.v[kVibra])},
      {"input_rumble_strength", n(a.v[kVibraFuerza])},
      {"language", kLanguage[a.v[kIdiomaJuego]], true},
      {"switch_contador_fps", si(a.v[kFps])},
      {"switch_profile_fps_csv", si(a.v[kTelemetria])},
      {"fcbd_registro", n(a.v[kRegistro] == 1)},  // the detailed log is for one start: never written
      {"switch_crash_reports", si(a.v[kFallos])},
  };
}

bool EscribirEntero(const fs::path& ruta, const std::string& datos) {
  std::FILE* f = std::fopen(ruta.c_str(), "wb");
  if (!f) return false;
  bool bien = std::fwrite(datos.data(), 1, datos.size(), f) == datos.size();
  bien &= std::fflush(f) == 0 && fsync(fileno(f)) == 0;
  bien &= std::fclose(f) == 0;
  return bien;
}

// ---- The log of this start

// Errors: one small file. Detailed: this start only, at most 20 MB in four files.
void AbrirRegistro(bool detallado) {
  static spdlog::sink_ptr abierto;
  if (abierto) rex::RemoveSink(abierto);
  abierto.reset();
  const fs::path carpeta = Carpeta() / "logs";
  std::error_code ec;
  fs::create_directories(carpeta, ec);
  try {
    abierto = detallado ? std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                              (carpeta / "fcbd_detail.log").string(), 5u << 20, 3, true)
                        : std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                              (carpeta / "fcbd_errors.log").string(), 1u << 20, 1, false);
  } catch (const std::exception& e) {
    REXLOG_ERROR("[menu] log file: {}", e.what());
    return;
  }
  abierto->set_level(detallado ? spdlog::level::trace : spdlog::level::err);
  rex::AddSink(abierto);
  if (detallado) SetFlagByName("log_level", "debug");
}

void AplicarDiagnostico() {
  RexSwitchCrashReports(Si("switch_crash_reports"));
  char linea[240];
  std::snprintf(linea, sizeof(linea),
                "version %s, %s, handheld %sp, docked %sp, dynamic %s, FSR %s, anisotropy %s, limit %s, language %s",
                FC3_APP_VERSION, EnDockAhora() ? "docked" : "handheld", GetFlagByName("fcbd_res_portatil").c_str(),
                GetFlagByName("fcbd_res_dock").c_str(), GetFlagByName("fcbd_res_dinamica").c_str(),
                GetFlagByName("fc3_dk_fsr1_pantalla").c_str(), GetFlagByName("nfsmw_nativo_anisotropico").c_str(),
                GetFlagByName("fcbd_limite_fps").c_str(), GetFlagByName("language").c_str());
  RexSwitchCrashContext(linea);
}

// ---- Copy of the saves

struct Copia {
  std::thread hilo;
  std::mutex candado;
  Tarea estado = Tarea::kCorriendo;
  std::string mensaje;
  std::atomic<uint64_t> hechos{0};
  uint64_t total = 0;
};

// Everything of the game's own folder but the caches.
fs::path CarpetaPartidas() { return fs::path(GetFlagByName("user_data_root").empty()
                                                 ? (Carpeta() / "fcbd").string()
                                                 : GetFlagByName("user_data_root")); }

bool ListarPartidas(std::vector<fs::path>& archivos, uint64_t& bytes) {
  const fs::path raiz = CarpetaPartidas();
  std::error_code ec;
  bytes = 0;
  for (fs::recursive_directory_iterator it(raiz, ec), fin; !ec && it != fin; it.increment(ec)) {
    if (it.depth() == 0 && it->path().filename() == "cache") {
      it.disable_recursion_pending();
      continue;
    }
    std::error_code e2;
    if (it->is_regular_file(e2)) {
      archivos.push_back(it->path().lexically_relative(raiz));
      bytes += it->file_size(e2);
    }
  }
  return !ec && !archivos.empty();
}

// Copies and reads the copy back: equal byte by byte, or an error.
bool CopiarYComprobar(const fs::path& de, const fs::path& a, std::atomic<uint64_t>& hechos) {
  std::vector<char> uno(256 * 1024), otro(256 * 1024);
  std::FILE* f = std::fopen(de.c_str(), "rb");
  std::FILE* g = f ? std::fopen(a.c_str(), "wb") : nullptr;
  bool bien = f && g;
  while (bien) {
    const size_t n = std::fread(uno.data(), 1, uno.size(), f);
    if (!n) break;
    bien = std::fwrite(uno.data(), 1, n, g) == n;
    hechos += n;
  }
  bien = bien && !std::ferror(f);
  if (g) bien &= std::fclose(g) == 0;
  g = bien ? std::fopen(a.c_str(), "rb") : nullptr;
  bien &= g != nullptr;
  if (bien) std::rewind(f);
  while (bien) {
    const size_t n = std::fread(uno.data(), 1, uno.size(), f), m = std::fread(otro.data(), 1, otro.size(), g);
    bien = n == m && !std::memcmp(uno.data(), otro.data(), n);
    if (!n) break;
  }
  if (f) std::fclose(f);
  if (g) std::fclose(g);
  return bien;
}

// ---- The menu's host

std::string VersionDelNro(const fs::path& ruta) {
  std::FILE* f = std::fopen(ruta.c_str(), "rb");
  if (!f) return {};
  std::string version;
  NroStart inicio;
  NroHeader cabecera;
  NroAssetHeader recursos;
  if (std::fread(&inicio, sizeof(inicio), 1, f) == 1 && std::fread(&cabecera, sizeof(cabecera), 1, f) == 1 &&
      cabecera.magic == NROHEADER_MAGIC && !std::fseek(f, long(cabecera.size), SEEK_SET) &&
      std::fread(&recursos, sizeof(recursos), 1, f) == 1 && recursos.magic == NROASSETHEADER_MAGIC &&
      recursos.nacp.size >= sizeof(NacpStruct)) {
    char texto[17] = {};
    if (!std::fseek(f, long(cabecera.size + recursos.nacp.offset + offsetof(NacpStruct, display_version)), SEEK_SET) &&
        std::fread(texto, 16, 1, f) == 1) {
      version = texto;
    }
  }
  std::fclose(f);
  return version.empty() ? "?" : version;  // there is a file, whatever it says
}

class Consola final : public Anfitrion {
 public:
  explicit Consola(int idioma) : idioma_(idioma), anterior_(VersionDelNro(Prev(Nro()))) {}
  ~Consola() override {
    if (copia_.hilo.joinable()) copia_.hilo.join();
    CallarVibracion();
  }

  std::string Version() override { return FC3_APP_VERSION; }
  std::string VersionAnterior() override { return anterior_; }
  int IdiomaConsola() override { return idioma_ + 1; }
  bool EnDock() override { return EnDockAhora(); }

  bool Guardar(const Ajustes& a) override {
    const std::vector<Clave> claves = Claves(a);
    std::string texto =
        "# Written by the settings menu (hold Y while the game starts). Read after fcbd.toml, key by key.\n"
        "# Delete this file to go back to fcbd.toml alone.\n";
    for (const Clave& c : claves) texto += std::string(c.nombre) + (c.texto ? " = \"" + c.valor + "\"\n" : " = " + c.valor + "\n");
    // Written whole beside it, then renamed: a console switched off half-way keeps the old settings.
    const fs::path ruta = RutaAjustes(), nueva = ruta.string() + ".tmp", vieja = ruta.string() + ".old";
    if (!EscribirEntero(nueva, texto)) {
      std::remove(nueva.c_str());
      REXLOG_ERROR("[menu] cannot write {}", nueva.string());
      return false;
    }
    std::remove(vieja.c_str());
    const bool habia = std::rename(ruta.c_str(), vieja.c_str()) == 0;  // FAT does not rename over a file
    if (std::rename(nueva.c_str(), ruta.c_str()) != 0) {
      if (habia) std::rename(vieja.c_str(), ruta.c_str());
      REXLOG_ERROR("[menu] cannot replace {}", ruta.string());
      return false;
    }
    std::remove(vieja.c_str());
    for (const Clave& c : claves) {
      if (!SetFlagByName(c.nombre, c.valor)) REXLOG_WARN("[menu] setting {} = {} not accepted", c.nombre, c.valor);
    }
    if (a.v[kRegistro]) AbrirRegistro(a.v[kRegistro] == 2);
    AplicarDiagnostico();
    REXLOG_INFO("[menu] settings saved");
    return true;
  }

  void Vibrar(int por_ciento) override {
    const HidNpadIdType id = hidGetNpadStyleSet(HidNpadIdType_No1) ? HidNpadIdType_No1 : HidNpadIdType_Handheld;
    const uint32_t estilos = hidGetNpadStyleSet(id);
    for (const uint32_t e : {uint32_t(HidNpadStyleTag_NpadFullKey), uint32_t(HidNpadStyleTag_NpadHandheld),
                             uint32_t(HidNpadStyleTag_NpadJoyDual), uint32_t(HidNpadStyleTag_NpadJoyLeft),
                             uint32_t(HidNpadStyleTag_NpadJoyRight)}) {
      if (!(estilos & e)) continue;
      motores_ = e & (HidNpadStyleTag_NpadJoyLeft | HidNpadStyleTag_NpadJoyRight) ? 1 : 2;
      if (R_FAILED(hidInitializeVibrationDevices(motor_, motores_, id, HidNpadStyleTag(e)))) {
        motores_ = 0;
        return;
      }
      const float f = 0.8f * float(por_ciento) / 100.0f;
      const HidVibrationValue v = {f, 160.0f, f, 320.0f};
      const HidVibrationValue dos[2] = {v, v};
      hidSendVibrationValues(motor_, dos, motores_);
      vibra_hasta_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(220);
      return;
    }
  }
  void Tic() {
    if (motores_ && std::chrono::steady_clock::now() >= vibra_hasta_) CallarVibracion();
  }

  bool DatosCopia(std::string& ruta, uint64_t& bytes, uint64_t& libres) override {
    archivos_.clear();
    if (!ListarPartidas(archivos_, copia_.total)) return false;
    const std::time_t t = std::time(nullptr);
    std::tm hora{};
    localtime_r(&t, &hora);
    char nombre[32];
    std::strftime(nombre, sizeof(nombre), "%Y%m%d-%H%M%S", &hora);
    destino_ = Carpeta() / "save-backups" / nombre;
    ruta = destino_.string();
    bytes = copia_.total;
    struct statvfs s{};
    libres = statvfs(Carpeta().c_str(), &s) == 0 ? uint64_t(s.f_bavail) * s.f_frsize : 0;
    return true;
  }
  void IniciarCopia() override {
    if (copia_.hilo.joinable()) copia_.hilo.join();
    copia_.estado = Tarea::kCorriendo;
    copia_.hechos = 0;
    const auto fin = [this](Tarea t, std::string m) {
      std::lock_guard<std::mutex> c(copia_.candado);
      copia_.estado = t;
      copia_.mensaje = std::move(m);
    };
    try {
      copia_.hilo = std::thread([this, fin] {
        // Under another name until every file is there and equal: a folder with a date is always a whole copy.
        const fs::path parcial = destino_.string() + ".partial";
        std::error_code ec;
        for (const fs::path& a : archivos_) {
          fs::create_directories((parcial / a).parent_path(), ec);
          if (!CopiarYComprobar(CarpetaPartidas() / a, parcial / a, copia_.hechos)) {
            fs::remove_all(parcial, ec);
            return fin(Tarea::kError, a.string());
          }
        }
        fs::rename(parcial, destino_, ec);
        if (ec) return fin(Tarea::kError, ec.message());
        REXLOG_INFO("[menu] saves copied to {} ({} files)", destino_.string(), archivos_.size());
        fin(Tarea::kHecha, destino_.string());
      });
    } catch (...) {
      fin(Tarea::kError, "thread");
    }
  }
  Tarea EstadoCopia(std::string& mensaje, float& progreso) override {
    std::lock_guard<std::mutex> c(copia_.candado);
    mensaje = copia_.mensaje;
    progreso = copia_.total ? std::min(1.0f, float(double(copia_.hechos.load()) / double(copia_.total))) : 1.0f;
    return copia_.estado;
  }

  // Only what this console compiled for itself. The renderer reads it at its first draw, after the menu, so nothing has
  // it open or writes it back; the cache that comes with the game (shadercache_dksh.bin) stays.
  int VaciarCache(std::string& error) override {
    const fs::path ruta = Carpeta() / "cache" / "nfsmw_dksh.bin";
    std::error_code ec;
    if (!fs::exists(ruta, ec)) return 1;
    if (std::remove(ruta.c_str()) != 0) {
      error = std::strerror(errno);
      return 2;
    }
    REXLOG_INFO("[menu] shader cache of this console deleted");
    return 0;
  }

  // The running version and the one the updater kept change places, so this can be undone the same way.
  bool RestaurarAnterior(std::string& error) override {
    // All or none: a version never runs with the other one's shaders.
    std::string archivo;
    if (!cambio::Restaurar({Nro().string(), Biblioteca().string(), (Carpeta() / "shadercache_dksh.bin").string()},
                           archivo)) {
      error = fs::path(archivo).filename().string();
      return false;
    }
    REXLOG_INFO("[menu] previous version restored: {}", anterior_);
    return true;
  }

  void Informes(std::string& ruta, std::string& ultimo, std::string& fecha) override {
    ruta = RexSwitchLogDir();
    std::time_t reciente = 0;
    std::error_code ec;
    for (fs::directory_iterator it(ruta, ec), fin; !ec && it != fin; it.increment(ec)) {
      struct stat s{};
      if (stat(it->path().c_str(), &s) == 0 && S_ISREG(s.st_mode) && s.st_mtime >= reciente) {
        reciente = s.st_mtime;
        ultimo = it->path().filename().string();
      }
    }
    if (reciente) {
      std::tm hora{};
      localtime_r(&reciente, &hora);
      char texto[32];
      std::strftime(texto, sizeof(texto), "%Y-%m-%d %H:%M", &hora);
      fecha = texto;
    }
  }

  void BuscarActualizacion() override { ComprobarActualizacionAhora(); }
  void InstalarActualizacion() override { InstalarActualizacionAhora(); }
  InfoUpd Actualizacion() override {
    ConfigPantallaCarga c;
    LlenarConfigPantallaCarga(c, false);
    InfoUpd u;
    u.version = c.version_nueva ? c.version_nueva : "";
    u.error = c.error_texto ? c.error_texto : "";
    u.mb = c.tamano_mb;
    u.mb_bajados = c.descargado_mb;
    switch (c.estado) {
      case EstadoActualizacion::kDisponible: u.estado = EstadoUpd::kDisponible; break;
      case EstadoActualizacion::kActualizado: u.estado = EstadoUpd::kAlDia; break;
      case EstadoActualizacion::kSinRed: u.estado = EstadoUpd::kSinRed; break;
      case EstadoActualizacion::kDescargando: u.estado = EstadoUpd::kBajando; break;
      case EstadoActualizacion::kExtrayendo: u.estado = EstadoUpd::kInstalando; break;
      case EstadoActualizacion::kCompletado: u.estado = EstadoUpd::kHecho; break;
      case EstadoActualizacion::kError: u.estado = EstadoUpd::kError; break;
      default: u.estado = EstadoUpd::kBuscando; break;
    }
    return u;
  }

 private:
  static fs::path Nro() { return Carpeta() / "fcbd.nro"; }
  static fs::path Biblioteca() { return Carpeta() / "fcbddk_shaders.dslib"; }
  static fs::path Prev(const fs::path& p) { return p.string() + ".prev"; }
  void CallarVibracion() {
    if (!motores_) return;
    const HidVibrationValue v = {0.0f, 160.0f, 0.0f, 320.0f};
    const HidVibrationValue dos[2] = {v, v};
    hidSendVibrationValues(motor_, dos, motores_);
    motores_ = 0;
  }

  int idioma_;
  std::string anterior_;
  Copia copia_;
  std::vector<fs::path> archivos_;
  fs::path destino_;
  HidVibrationDeviceHandle motor_[2]{};
  int motores_ = 0;
  std::chrono::steady_clock::time_point vibra_hasta_{};
};

Menu* g_menu = nullptr;  // on screen now
std::atomic<bool> g_apagado{false};  // closed: the loading screen stays black

}  // namespace

int IdiomaDelSistema() {
  static const int idioma = [] {
    int i = kEn;
    if (R_SUCCEEDED(setInitialize())) {
      u64 codigo = 0;
      SetLanguage l = SetLanguage_ENUS;
      if (R_SUCCEEDED(setGetSystemLanguage(&codigo)) && R_SUCCEEDED(setMakeLanguage(codigo, &l))) {
        switch (l) {
          case SetLanguage_RU: i = kRu; break;
          case SetLanguage_FR:
          case SetLanguage_FRCA: i = kFr; break;
          case SetLanguage_DE: i = kDe; break;
          case SetLanguage_ES:
          case SetLanguage_ES419: i = kEs; break;
          case SetLanguage_IT: i = kIt; break;
          default: break;
        }
      }
      setExit();
    }
    return i;
  }();
  return idioma;
}

void CargarAjustes() {
  std::error_code ec;
  const fs::path ruta = RutaAjustes(), vieja = ruta.string() + ".old";
  if (!fs::exists(ruta, ec) && fs::exists(vieja, ec)) std::rename(vieja.c_str(), ruta.c_str());  // cut off while saving
  if (REXCVAR_GET(fcbd_menu_config) && fs::exists(ruta, ec)) rex::cvar::LoadConfig(ruta);
}

void AplicarAjustesDeRegistro() {
  if (REXCVAR_GET(fcbd_registro) == 1 && !Si("log_to_file")) AbrirRegistro(false);
  AplicarDiagnostico();
}

// Main menu theme, a .sbao inside sound.dat (CRC-64 of its name). Found by watching what the game reads in its main menu.
static constexpr uint64_t kTemaMenu = 0x7EF08AF69CC2C0D8ull;

static std::vector<uint8_t> LeerDeJuego(const char* ruta, uint64_t desde, size_t bytes, const std::atomic<bool>& parar) {
  std::vector<uint8_t> datos;
  auto* runtime = rex::Runtime::instance();
  auto* vfs = runtime ? runtime->file_system() : nullptr;
  auto* entrada = vfs ? vfs->ResolvePath(ruta) : nullptr;
  if (!entrada || desde >= entrada->size()) return datos;
  bytes = size_t(std::min<uint64_t>(bytes, entrada->size() - desde));
  rex::filesystem::File* archivo = nullptr;
  if (XFAILED(entrada->Open(rex::filesystem::FileAccess::kGenericRead, &archivo)) || !archivo) return datos;
  if (void* cabe = std::malloc(bytes + 0x100000)) {
    std::free(cabe);
    datos.resize(bytes);
    for (size_t hecho = 0; hecho < bytes;) {
      size_t leidos = 0;
      const size_t trozo = std::min<size_t>(bytes - hecho, 0x40000);
      if (parar || XFAILED(archivo->ReadSync({datos.data() + hecho, trozo}, desde + hecho, &leidos)) || !leidos) {
        datos.clear();
        break;
      }
      hecho += leidos;
    }
  }
  archivo->Destroy();
  return datos;
}

static std::vector<uint8_t> CargarTema(const std::atomic<bool>& parar) {
  const auto fat = LeerDeJuego("game:\\sound.fat", 0, 0x10000, parar);
  rex::audio::LugarEnSonido lugar;
  std::vector<uint8_t> tema;
  if (rex::audio::BuscarEnFat(fat, kTemaMenu, lugar) && lugar.bytes <= 0x1000000) {
    tema = LeerDeJuego("game:\\sound.dat", lugar.desplazamiento, lugar.bytes, parar);
  }
  if (tema.empty() && !parar) REXLOG_WARN("[menu] no music: the main menu theme was not found in the game's files");
  return tema;
}

bool MenuAbierto() { return g_menu != nullptr; }
void PintarMenu(uint8_t* rgba, uint32_t ancho, uint32_t alto) {
  if (!g_menu) return;
  if (g_menu->FaltaFoto(ancho, alto)) {  // the startup screen, for the opening
    ConfigPantallaCarga cfg;
    LlenarConfigPantallaCarga(cfg, IdiomaDelSistema() == kRu);
    RenderizarPantallaCarga(rgba, ancho, alto, cfg);
    g_menu->Foto(rgba, ancho, alto);
  }
  g_menu->Pintar(rgba, ancho, alto);
}
bool PantallaApagada() { return g_apagado; }
Tubo TuboMenu() {
  Tubo u = g_menu ? g_menu->EstadoTubo() : Tubo{};
  if (!REXCVAR_GET(fcbd_menu_crt)) u.curva = 0;
  return u;
}

bool SePideMenu() {
  padConfigureInput(1, HidNpadStyleSet_NpadStandard);
  PadState mando;
  padInitializeDefault(&mando);
  padUpdate(&mando);
  return padGetButtons(&mando) & HidNpadButton_Y;
}

bool EjecutarMenu(Presenter* presenter) {
  const int idioma = IdiomaDelSistema();
  Consola consola(idioma);
  Menu menu(idioma, Leer(), consola);
  rex::input::nx::Giroscopio giro;
  PadState mando;
  padInitializeDefault(&mando);
  menu.Entrar();
  g_menu = &menu;
  REXLOG_INFO("[menu] open (language {})", idioma);
  rex::audio::nx::MusicaMenu musica;
  musica.Empezar(CargarTema, float(REXCVAR_GET(fcbd_menu_musica)) / 100.0f);

  using Reloj = std::chrono::steady_clock;
  auto antes = Reloj::now();
  uint64_t repetida = 0;      // the direction being held
  float repetir_en = 0;       // seconds until its next repeat
  bool soltado = false;       // the Y that opened the menu does nothing until it is let go
  Salida salida = Salida::kSeguir;
  uint32_t pintadas = 0;
  while (salida == Salida::kSeguir && appletMainLoop()) {
    const auto ahora = Reloj::now();
    const float dt = std::min(std::chrono::duration<float>(ahora - antes).count(), 0.1f);
    antes = ahora;
    padUpdate(&mando);
    const u64 abajo = padGetButtonsDown(&mando), puestos = padGetButtons(&mando);
    const HidAnalogStickState l = padGetStickPos(&mando, 0), r = padGetStickPos(&mando, 1);

    Entrada e;
    // D-pad and left stick, with repeat while held
    constexpr u64 kDirecciones[4] = {HidNpadButton_AnyUp & ~HidNpadButton_StickRUp,
                                     HidNpadButton_AnyDown & ~HidNpadButton_StickRDown,
                                     HidNpadButton_AnyLeft & ~HidNpadButton_StickRLeft,
                                     HidNpadButton_AnyRight & ~HidNpadButton_StickRRight};
    bool Entrada::* const salidas[4] = {&Entrada::arriba, &Entrada::abajo, &Entrada::izq, &Entrada::der};
    if (repetida && !(puestos & repetida)) repetida = 0;
    for (int i = 0; i < 4; ++i) {
      if (abajo & kDirecciones[i]) {
        e.*salidas[i] = true;
        repetida = kDirecciones[i];
        repetir_en = 0.38f;
      } else if (repetida == kDirecciones[i] && (repetir_en -= dt) <= 0) {
        e.*salidas[i] = true;
        repetir_en = 0.07f;
      }
    }
    e.l = abajo & (HidNpadButton_L | HidNpadButton_LeftSL | HidNpadButton_RightSL);
    e.r = abajo & (HidNpadButton_R | HidNpadButton_LeftSR | HidNpadButton_RightSR);
    e.a = abajo & HidNpadButton_A;
    e.b = abajo & HidNpadButton_B;
    e.mas = abajo & (HidNpadButton_Plus | HidNpadButton_Minus);
    soltado |= !(puestos & HidNpadButton_Y);
    e.ha = puestos & HidNpadButton_A;
    e.hb = puestos & HidNpadButton_B;
    e.hx = puestos & HidNpadButton_X;
    e.hy = soltado && (puestos & HidNpadButton_Y);
    e.zl = puestos & HidNpadButton_ZL;
    e.lx = float(l.x) / 32767.0f, e.ly = float(l.y) / 32767.0f;
    e.rx = float(r.x) / 32767.0f, e.ry = float(r.y) / 32767.0f;
    if (const Ajustes& a = menu.ajustes(); a.v[kGiro] && menu.fila() >= kGiro && menu.fila() <= kInvY) {
      float cabeceo = 0, guinada = 0;
      const HidNpadIdType id = hidGetNpadStyleSet(HidNpadIdType_No1) ? HidNpadIdType_No1 : HidNpadIdType_Handheld;
      if (giro.Leer(id, cabeceo, guinada)) {
        const auto g = rex::input::GiroAPalanca(cabeceo, guinada, a.v[kGiroSens], a.v[kInvX], a.v[kInvY]);
        e.gx = g.x, e.gy = g.y;
      }
    }
    consola.Tic();
    salida = menu.Paso(e, dt);
    presenter->PaintFromUIThread(true);
    // The shader cache, now that the menu is on screen: read before that, it held the opening back up to 3 s.
    if (++pintadas == 3) rex::x360::PrecargarCacheDksh();
    svcSleepThread(4'000'000ULL);
  }
  giro.Parar();
  musica.Bajar();
  menu.Cerrar();
  while (!menu.Cerrado() && appletMainLoop()) {
    const auto ahora = Reloj::now();
    menu.Paso({}, std::min(std::chrono::duration<float>(ahora - antes).count(), 0.1f));
    antes = ahora;
    presenter->PaintFromUIThread(true);
    svcSleepThread(4'000'000ULL);
  }
  g_menu = nullptr;
  REXLOG_INFO("[menu] closed");
  if (salida == Salida::kCerrarJuego) {
    musica.Parar();
    EsperarHilosActualizacion();
    return true;
  }
  g_apagado = true;
  presenter->PaintFromUIThread(true);  // black from here to the game's first picture
  musica.Parar();
  return false;
}

}  // namespace rex::ui::bdmenu

#endif  // FC3_GAME_BD && __SWITCH__
