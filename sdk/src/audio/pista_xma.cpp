// See rex/audio/pista_xma.h.
#include <rex/audio/pista_xma.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

extern "C" {
#include "libavcodec/avcodec.h"
}

namespace rex::audio {
namespace {

uint32_t Le32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | uint32_t(p[3]) << 24; }
uint32_t Be16(const uint8_t* p) { return uint32_t(p[0]) << 8 | p[1]; }
uint32_t Be32(const uint8_t* p) { return Be16(p) << 16 | Be16(p + 2); }

constexpr size_t kFormato = 0x28;          // XMA2WAVEFORMATEX after the .sbao header, big endian
constexpr size_t kFinFormato = kFormato + 0x34;
constexpr size_t kPaquete = 2048;          // an XMA packet, its first 4 bytes are the header
constexpr uint32_t kBitsDatos = (kPaquete - 4) * 8;
constexpr int kTomas = 16;                 // filter taps per phase

}  // namespace

bool BuscarEnFat(std::span<const uint8_t> fat, uint64_t hash, LugarEnSonido& lugar) {
  if (fat.size() < 24 || std::memcmp(fat.data(), "2TAF", 4) != 0 || Le32(&fat[4]) != 9 || Le32(&fat[8]) != 0) {
    return false;
  }
  const size_t n = std::min<size_t>(Le32(&fat[20]), (fat.size() - 24) / 20);
  for (size_t i = 0; i < n; ++i) {
    const uint8_t* e = &fat[24 + i * 20];
    if ((uint64_t(Le32(e)) << 32 | Le32(e + 4)) != hash) continue;
    if (Le32(e + 8) != 0) return false;  // compressed: no sound is
    lugar.desplazamiento = uint64_t(Le32(e + 12)) << 2 | Le32(e + 16) >> 30;
    lugar.bytes = Le32(e + 16) & 0x3FFFFFFF;
    return true;
  }
  return false;
}

struct PistaXma::Datos {
  std::vector<uint8_t> sbao;
  const uint8_t* paquetes = nullptr;
  uint64_t bits = 0;       // of the track, packet headers left out
  uint32_t n_paquetes = 0;
  uint64_t bit = 0;        // next frame, counted the same way
  uint32_t vueltas = 0;
  uint32_t frecuencia = 0;
  AVCodecContext* av = nullptr;
  AVPacket* paquete = nullptr;
  AVFrame* trama = nullptr;
  std::array<uint8_t, 8192 + AV_INPUT_BUFFER_PADDING_SIZE> datos{};
  // Resampler: source samples (interleaved), and the position of the next output in 1/48000 of a source sample.
  std::vector<float> fuente;
  uint64_t pos = 0;
  uint32_t fases = 0, avance = 0;
  std::vector<float> filtro;
  bool rota = false;

  ~Datos() {
    if (av) avcodec_free_context(&av);
    if (paquete) av_packet_free(&paquete);
    if (trama) av_frame_free(&trama);
  }

  uint32_t Bit(uint64_t b) const {
    const uint8_t* p = paquetes + (b / kBitsDatos) * kPaquete + 4;
    const uint32_t r = uint32_t(b % kBitsDatos);
    return p[r >> 3] >> (7 - (r & 7)) & 1;
  }
  uint8_t Octeto(uint64_t b) const {  // the byte whose first bit is b, b a multiple of 8
    return paquetes[(b / kBitsDatos) * kPaquete + 4 + (b % kBitsDatos >> 3)];
  }

  // The next frame's bit length, with `bit` moved to it. The packet header says where its first new frame starts.
  uint32_t SiguienteTrama() {
    for (uint32_t saltos = 0; saltos <= n_paquetes + 1;) {
      const uint32_t en_paquete = uint32_t(bit % kBitsDatos);
      if (bit + 15 <= bits && en_paquete + 15 <= kBitsDatos) {
        uint32_t largo = 0;
        for (int i = 0; i < 15; ++i) largo = largo << 1 | Bit(bit + i);
        if (largo > 15 && largo != 0x7FFF && bit + largo <= bits) return largo;
      }
      // Nothing more in this packet: to the next one that starts a frame, or to the beginning.
      uint64_t p = bit / kBitsDatos + 1;
      for (;; ++p, ++saltos) {
        if (p >= n_paquetes) {
          p = 0;
          ++vueltas;
        }
        const uint32_t cab = Be32(paquetes + p * kPaquete);
        const uint32_t primero = cab >> 11 & 0x7FFF;
        if (primero < kBitsDatos) {
          bit = p * kBitsDatos + primero;
          break;
        }
        if (saltos > n_paquetes) return 0;
      }
      ++saltos;
    }
    return 0;
  }

  bool Trama() {
    const uint32_t largo = SiguienteTrama();
    const uint32_t antes = uint32_t(bit & 7), octetos = (antes + largo + 7) / 8;
    if (!largo || octetos + 1 > datos.size() - AV_INPUT_BUFFER_PADDING_SIZE) return false;
    // XMAFRAMES: a byte with the unused bits before and after, and the frame.
    datos[0] = uint8_t(antes << 5 | (octetos * 8 - antes - largo) << 2);
    for (uint32_t i = 0; i < octetos; ++i) datos[1 + i] = Octeto((bit & ~uint64_t(7)) + i * 8);
    std::memset(&datos[1 + octetos], 0, AV_INPUT_BUFFER_PADDING_SIZE);
    bit += largo;
    if (bit >= bits) {
      bit = 0;
      ++vueltas;
    }
    paquete->data = datos.data();
    paquete->size = int(1 + octetos);
    if (avcodec_send_packet(av, paquete) < 0) return false;
    const int r = avcodec_receive_frame(av, trama);
    if (r == AVERROR(EAGAIN)) return true;
    if (r < 0 || trama->format != AV_SAMPLE_FMT_FLTP || trama->nb_samples <= 0) return false;
    const auto* l = reinterpret_cast<const float*>(trama->data[0]);
    const auto* d = reinterpret_cast<const float*>(trama->data[1]);
    if (!l || !d) return false;
    for (int i = 0; i < trama->nb_samples; ++i) {
      fuente.push_back(l[i]);
      fuente.push_back(d[i]);
    }
    return true;
  }
};

PistaXma::PistaXma() : d_(std::make_unique<Datos>()) {}
PistaXma::~PistaXma() = default;
uint32_t PistaXma::vueltas() const { return d_->vueltas; }

bool PistaXma::Abrir(std::vector<uint8_t> sbao) {
  auto d = std::make_unique<Datos>();
  d->sbao = std::move(sbao);
  const uint8_t* b = d->sbao.data();
  if (d->sbao.size() < kFinFormato + kPaquete || b[0] != 2 || Le32(b + 4) != 0x28000000 ||
      Be16(b + kFormato) != 0x0166 || Be16(b + kFormato + 2) != 2 || Be16(b + kFormato + 0x12) != 1 ||
      Be32(b + kFormato + 0x1C) != kPaquete) {
    return false;
  }
  d->frecuencia = Be32(b + kFormato + 4);
  d->n_paquetes = Be16(b + kFormato + 0x32);
  const size_t audio = size_t(d->n_paquetes) * kPaquete;
  if (!d->n_paquetes || audio + kFinFormato > d->sbao.size() || d->frecuencia < 8000 || d->frecuencia > 48000) {
    return false;
  }
  d->paquetes = b + d->sbao.size() - audio;  // the packets end the file; a seek table is before them
  d->bits = uint64_t(d->n_paquetes) * kBitsDatos;

  const AVCodec* codec = avcodec_find_decoder(AV_CODEC_ID_XMAFRAMES);
  d->av = codec ? avcodec_alloc_context3(codec) : nullptr;
  d->paquete = av_packet_alloc();
  d->trama = av_frame_alloc();
  if (!d->av || !d->paquete || !d->trama) return false;
  d->av->sample_rate = int(d->frecuencia);
  d->av->channels = 2;
  d->av->flags2 |= AV_CODEC_FLAG2_SKIP_MANUAL;
  if (avcodec_open2(d->av, codec, nullptr) < 0) return false;

  // Windowed sinc, one set of taps per output phase (32 -> 48 kHz: 3).
  uint32_t x = d->frecuencia, y = 48000;
  while (y) std::swap(x %= y, y);
  d->fases = 48000 / x;
  d->avance = d->frecuencia / x;
  d->filtro.resize(size_t(d->fases) * kTomas);
  for (uint32_t f = 0; f < d->fases; ++f) {
    double suma = 0;
    float* t = &d->filtro[size_t(f) * kTomas];
    for (int i = 0; i < kTomas; ++i) {
      const double z = i - (kTomas / 2 - 1) - double(f) / d->fases, pi = 3.14159265358979323846;
      const double s = z == 0 ? 1 : std::sin(pi * z) / (pi * z);
      const double v = 0.5 + 0.5 * std::cos(pi * z / (kTomas / 2));
      t[i] = float(s * v);
      suma += t[i];
    }
    for (int i = 0; i < kTomas; ++i) t[i] = float(t[i] / suma);
  }
  d->fuente.assign(size_t(kTomas / 2 - 1) * 2, 0.0f);
  d_ = std::move(d);
  return true;
}

bool PistaXma::Leer(float* salida, size_t muestras) {
  Datos& d = *d_;
  for (size_t i = 0; i < muestras; ++i) {
    size_t base = size_t(d.pos / std::max(d.fases, 1u));
    for (int vacias = 0; !d.rota && d.fuente.size() / 2 < base + kTomas;) {
      if (base) {  // drop what has been played
        d.fuente.erase(d.fuente.begin(), d.fuente.begin() + ptrdiff_t(base * 2));
        d.pos -= uint64_t(base) * d.fases;
        base = 0;
      }
      const size_t antes = d.fuente.size();
      d.rota = !d.av || !d.Trama() || (d.fuente.size() == antes && ++vacias > 64);
    }
    if (d.rota) {
      std::fill(salida + i * 2, salida + muestras * 2, 0.0f);
      return false;
    }
    const float* t = &d.filtro[size_t(d.pos % d.fases) * kTomas];
    const float* f = &d.fuente[base * 2];
    float l = 0, r = 0;
    for (int k = 0; k < kTomas; ++k) {
      l += f[k * 2] * t[k];
      r += f[k * 2 + 1] * t[k];
    }
    salida[i * 2] = l;
    salida[i * 2 + 1] = r;
    d.pos += d.avance;
  }
  return true;
}

}  // namespace rex::audio
