// The settings menu's music on the console: a looping track through audout, before the game opens its own output.
#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <vector>

#include <switch.h>

namespace rex::audio::nx {

class MusicaMenu {
 public:
  // Runs on the music's thread; an empty vector = no music. `parar` turns true when the menu has closed meanwhile.
  using Cargar = std::function<std::vector<uint8_t>(const std::atomic<bool>& parar)>;

  MusicaMenu() = default;
  ~MusicaMenu() { Parar(); }
  MusicaMenu(const MusicaMenu&) = delete;
  MusicaMenu& operator=(const MusicaMenu&) = delete;

  void Empezar(Cargar cargar, float volumen);
  void Bajar() { parar_ = true; }  // starts the fade without waiting
  // Fades out (about 0.2 s) and gives audout back; the game must not start before it returns.
  void Parar();

 private:
  void Hilo();
  Cargar cargar_;
  float volumen_ = 0;
  std::atomic<bool> parar_{false};
  bool creado_ = false;
  Thread hilo_{};
};

}  // namespace rex::audio::nx
