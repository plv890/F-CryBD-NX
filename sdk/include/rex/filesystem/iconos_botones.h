/**
 * Blood Dragon's A/B/X/Y pictures for a Switch controller.
 *
 * With input_xbox_layout the bottom button (B on the Switch) acts as the game's A, but the game would still draw "A".
 * Its twelve pictures are whole files of the same size, so nothing has to be drawn or shipped: in the archive's index
 * (.fat, Dunia 2 version 9) the entries of A and B, and of X and Y, trade places, and the game loads the other letter.
 * The index is only changed in memory, as the game reads it; the disc image stays as it is.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>
#include <utility>

namespace rex::filesystem {

// Path hash of the archives: CRC-64, lower case, backslashes.
constexpr uint64_t HashDunia(std::string_view s, uint64_t h = 0) {
  for (char c : s) {
    h ^= uint8_t(c);
    for (int i = 0; i < 8; ++i) h = (h >> 1) ^ (h & 1 ? 0xD800000000000000ull : 0);
  }
  return h;
}

constexpr uint64_t HashIcono(std::string_view nombre) {
  return HashDunia(".xbt", HashDunia(nombre, HashDunia("ui\\common\\textures\\buttons\\platform\\")));
}

inline constexpr std::pair<uint64_t, uint64_t> kParesIconos[] = {
    {HashIcono("tx_button1"), HashIcono("tx_button2")},                    // A, B
    {HashIcono("tx_button3"), HashIcono("tx_button4")},                    // X, Y
    {HashIcono("tx_qte_button1_up"), HashIcono("tx_qte_button2_up")},      // the same in the "press now" scenes
    {HashIcono("tx_qte_button1_down"), HashIcono("tx_qte_button2_down")},
    {HashIcono("tx_qte_button3_up"), HashIcono("tx_qte_button4_up")},
    {HashIcono("tx_qte_button3_down"), HashIcono("tx_qte_button4_down")},
};

// `fat`: a whole index. Returns how many pairs traded places (0: not such an index, or it holds none of them).
inline int CambiarIconosBotones(std::span<uint8_t> fat) {
  constexpr size_t kCabecera = 24, kEntrada = 20;
  auto le = [&](size_t o) { return uint32_t(fat[o] | fat[o + 1] << 8 | fat[o + 2] << 16) | uint32_t(fat[o + 3]) << 24; };
  if (fat.size() < kCabecera || le(0) != 0x46415432 || le(4) != 9) return 0;
  const size_t n = le(20);
  if (n > (fat.size() - kCabecera) / kEntrada) return 0;
  auto clave = [&](size_t i) {
    uint64_t h = 0;
    for (size_t b = 0; b < 8; ++b) h = h << 8 | fat[kCabecera + i * kEntrada + b];
    return h;
  };
  auto buscar = [&](uint64_t h) {  // the entries are sorted by hash
    size_t a = 0, b = n;
    while (a < b) {
      const size_t m = (a + b) / 2;
      if (clave(m) < h) a = m + 1; else b = m;
    }
    return a < n && clave(a) == h ? a : n;
  };
  int cambiados = 0;
  for (const auto& [x, y] : kParesIconos) {
    const size_t i = buscar(x), j = buscar(y);
    if (i == n || j == n) continue;
    uint8_t *p = &fat[kCabecera + i * kEntrada + 8], *q = &fat[kCabecera + j * kEntrada + 8], t[kEntrada - 8];
    std::memcpy(t, p, sizeof t), std::memcpy(p, q, sizeof t), std::memcpy(q, t, sizeof t);  // size, scheme, offset
    ++cambiados;
  }
  return cambiados;
}

}  // namespace rex::filesystem
