// Dynamic resolution (Blood Dragon menu, fcbd_res_dinamica): which scale of the 3D scene to use, from the time between
// frames only. No GPU counters: at the 30 FPS limit a frame takes 33.3 ms however much room is left, so a higher scale
// is tried now and then and taken back if it costs frames. When a lower scale does not help, the processor is what is
// slow: the scale returns and stays for a while. Portable, tested by tools/bd-menu/preview.cpp.
#pragma once

#include <algorithm>
#include <cstdint>

namespace rex::x360 {

class EscalaDinamica {
 public:
  static constexpr int kFotogramas = 20;       // one decision per this many frames
  static constexpr double kLenta = 35.5;       // ms: below about 28 FPS the frame is late
  static constexpr double kPausa = 250.0;      // ms: loads and pauses do not count
  static constexpr int kEsperaMinima = 12, kEsperaMaxima = 96;  // windows on time before a higher scale is tried

  // One presented frame; q between minimo and maximo (quarters of the guest size).
  uint32_t Paso(double ms, uint32_t q, uint32_t minimo, uint32_t maximo) {
    if (q > maximo || q < minimo) {
      Reiniciar();
      return std::clamp(q, minimo, maximo);
    }
    if (ms > kPausa) return q;
    suma_ += ms;
    if (++n_ < kFotogramas) return q;
    const double media = suma_ / n_;
    suma_ = 0;
    n_ = 0;
    if (asentar_ > 0) {  // the window with the change in it (new images are created there)
      --asentar_;
      return q;
    }
    if (bloqueo_ > 0) --bloqueo_;
    const Cambio ultimo = ultimo_;
    ultimo_ = Cambio::kNinguno;
    if (ultimo == Cambio::kBajo && media > antes_ * 0.97 && q < maximo) {
      bloqueo_ = kEsperaMaxima;  // no gain: not the resolution
      a_tiempo_ = 0;
      asentar_ = 1;
      return q + 1;
    }
    if (media > kLenta) {
      a_tiempo_ = 0;
      if (ultimo == Cambio::kSubio) espera_ = std::min(espera_ * 2, kEsperaMaxima);
      if (q > minimo && (!bloqueo_ || ultimo == Cambio::kSubio)) {
        antes_ = media;
        // Taking back a trial is not a new measurement of what a lower scale gains
        ultimo_ = ultimo == Cambio::kSubio ? Cambio::kNinguno : Cambio::kBajo;
        asentar_ = 1;
        return q - 1;
      }
      return q;
    }
    if (++a_tiempo_ >= espera_ && q < maximo) {
      a_tiempo_ = 0;
      ultimo_ = Cambio::kSubio;
      asentar_ = 1;
      return q + 1;
    }
    if (a_tiempo_ >= 4 * kEsperaMinima) espera_ = std::max(espera_ / 2, kEsperaMinima);
    return q;
  }

  void Reiniciar() { *this = EscalaDinamica(); }

 private:
  enum class Cambio { kNinguno, kSubio, kBajo };
  double suma_ = 0, antes_ = 0;
  int n_ = 0, asentar_ = 0, a_tiempo_ = 0, espera_ = kEsperaMinima, bloqueo_ = 0;
  Cambio ultimo_ = Cambio::kNinguno;
};

}  // namespace rex::x360
