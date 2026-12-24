// One XMA2 stream of the game (.sbao, Dunia 2) decoded outside the guest, as 48 kHz stereo, looping: the music of Blood
// Dragon's settings menu. Reads nothing itself; the caller brings the bytes from the player's own copy of the game.
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace rex::audio {

// Where a file is in sound.dat, from the index sound.fat (FAT2 version 9, little endian, stored uncompressed).
struct LugarEnSonido {
  uint64_t desplazamiento = 0;
  uint32_t bytes = 0;
};
bool BuscarEnFat(std::span<const uint8_t> fat, uint64_t hash, LugarEnSonido& lugar);

class PistaXma {
 public:
  PistaXma();
  ~PistaXma();
  PistaXma(const PistaXma&) = delete;
  PistaXma& operator=(const PistaXma&) = delete;

  // Takes the whole .sbao; false if it is not a stereo XMA2 stream this understands.
  bool Abrir(std::vector<uint8_t> sbao);
  // Interleaved stereo at 48 kHz. False (and the rest silent) once the stream cannot be decoded.
  bool Leer(float* salida, size_t muestras);
  uint32_t vueltas() const;  // times the track has started again

 private:
  struct Datos;
  std::unique_ptr<Datos> d_;
};

}  // namespace rex::audio
