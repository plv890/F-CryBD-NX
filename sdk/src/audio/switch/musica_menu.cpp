// See rex/audio/switch/musica_menu.h.
#include <rex/audio/switch/musica_menu.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include <rex/audio/pista_xma.h>
#include <rex/cvar.h>
#include <rex/logging.h>

REXCVAR_DECLARE(bool, audio_mute);

namespace rex::audio::nx {
namespace {

constexpr size_t kBuferes = 3;
constexpr size_t kMuestras = 2048;  // 43 ms each at 48 kHz
constexpr size_t kBytes = kMuestras * 2 * sizeof(s16);
constexpr size_t kReserva = (kBytes + 0xFFF) & ~size_t(0xFFF);  // audout wants whole pages
constexpr float kSubida = 1.0f / (48000 * 0.8f), kBajada = 1.0f / (48000 * 0.08f);

}  // namespace

void MusicaMenu::Empezar(Cargar cargar, float volumen) {
  if (creado_ || REXCVAR_GET(audio_mute) || volumen <= 0) return;
  cargar_ = std::move(cargar);
  volumen_ = std::min(volumen, 1.0f);
  parar_ = false;
  // Same priority as the game's own output thread.
  Result rc = threadCreate(&hilo_, [](void* yo) { static_cast<MusicaMenu*>(yo)->Hilo(); }, this, nullptr, 0x20000, 0x2B, -2);
  if (R_FAILED(rc)) {
    REXLOG_WARN("[menu] no music: threadCreate 0x{:08X}", rc);
    return;
  }
  creado_ = true;
  if (rc = threadStart(&hilo_); R_FAILED(rc)) {
    REXLOG_WARN("[menu] no music: threadStart 0x{:08X}", rc);
    threadClose(&hilo_);
    creado_ = false;
  }
}

void MusicaMenu::Parar() {
  if (!creado_) return;
  parar_ = true;
  threadWaitForExit(&hilo_);
  threadClose(&hilo_);
  creado_ = false;
}

void MusicaMenu::Hilo() {
  PistaXma pista;
  {
    std::vector<uint8_t> sbao = cargar_(parar_);
    if (sbao.empty() || parar_) return;
    if (!pista.Abrir(std::move(sbao))) {
      REXLOG_WARN("[menu] no music: the track is not in the expected format");
      return;
    }
  }
  if (const Result rc = audoutInitialize(); R_FAILED(rc)) {
    REXLOG_WARN("[menu] no music: audoutInitialize 0x{:08X}", rc);
    return;
  }
  AudioOutBuffer buferes[kBuferes]{};
  bool bien = audoutGetSampleRate() == 48000 && audoutGetChannelCount() == 2 && audoutGetPcmFormat() == PcmFormat_Int16;
  for (AudioOutBuffer& b : buferes) {
    b.buffer = std::aligned_alloc(0x1000, kReserva);
    b.buffer_size = kReserva;
    b.data_size = kBytes;
    bien &= b.buffer != nullptr;
  }
  if (bien && R_SUCCEEDED(audoutStartAudioOut())) {
    std::vector<float> mezcla(kMuestras * 2);
    float nivel = 0;
    bool suena = true;
    auto llenar = [&](AudioOutBuffer& b) {
      suena &= pista.Leer(mezcla.data(), kMuestras);
      auto* s = static_cast<s16*>(b.buffer);
      const bool bajando = parar_;
      for (size_t i = 0; i < kMuestras; ++i) {
        nivel = bajando ? std::max(nivel - kBajada, 0.0f) : std::min(nivel + kSubida, 1.0f);
        const float g = nivel * nivel * volumen_ * 32767.0f;
        for (int c = 0; c < 2; ++c) s[i * 2 + c] = s16(std::lrint(std::clamp(mezcla[i * 2 + c] * g, -32767.0f, 32767.0f)));
      }
      suena &= R_SUCCEEDED(audoutAppendAudioOutBuffer(&b));
    };
    size_t en_cola = 0;
    for (AudioOutBuffer& b : buferes) {
      llenar(b);
      ++en_cola;
    }
    REXLOG_INFO("[menu] music playing");
    while (en_cola) {
      AudioOutBuffer* libre = nullptr;
      u32 n = 0;
      if (R_FAILED(audoutWaitPlayFinish(&libre, &n, 200'000'000ULL)) || !libre || !n) {
        if (parar_) break;  // e.g. the console is going to sleep
        continue;
      }
      while (libre && n) {
        --en_cola;
        if (suena && !(parar_ && nivel <= 0)) {
          llenar(*libre);
          if (suena) ++en_cola;
        }
        libre = nullptr;
        n = 0;
        audoutGetReleasedAudioOutBuffer(&libre, &n);
      }
    }
    audoutStopAudioOut();
    if (!suena) REXLOG_WARN("[menu] the music stopped: decoding or output error");
  }
  audoutExit();
  for (AudioOutBuffer& b : buferes) std::free(b.buffer);
}

}  // namespace rex::audio::nx
