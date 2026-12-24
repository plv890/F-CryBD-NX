// The files of one version of the port (NRO, shader library, shader cache) change together or not at all: used by the
// updater (new files in, the old ones kept as .prev) and by the menu's "restore the previous version" (swap with .prev).
// Plain stdio, so tools/bd-menu/test_cambio.cpp checks it on the PC.
#pragma once

#include <cstdio>
#include <string>
#include <vector>

namespace rex::ui::cambio {

struct Reemplazo {
  std::string nuevo;   // complete, already verified file
  std::string actual;  // the file it replaces
};

inline bool Existe(const std::string& p) {
  if (FILE* f = std::fopen(p.c_str(), "rb")) return std::fclose(f), true;
  return false;
}

inline bool Mover(const std::string& a, const std::string& b) { return std::rename(a.c_str(), b.c_str()) == 0; }

// Puts every new file in place, keeping what it replaces as .prev. On failure all goes back and `error` names the file.
inline bool Instalar(const std::vector<Reemplazo>& lista, std::string& error) {
  std::vector<bool> guardado(lista.size(), false);
  for (size_t i = 0; i < lista.size(); ++i) {
    const std::string &actual = lista[i].actual, previa = actual + ".prev";
    std::remove(previa.c_str());
    bool bien = true;
    if (Existe(actual)) bien = guardado[i] = Mover(actual, previa);
    if (bien && Mover(lista[i].nuevo, actual)) continue;
    error = actual;
    if (guardado[i]) Mover(previa, actual);
    while (i-- > 0) {
      std::remove(lista[i].actual.c_str());
      if (guardado[i]) Mover(lista[i].actual + ".prev", lista[i].actual);
    }
    return false;
  }
  return true;
}

inline bool Cambiar(const std::string& actual) {
  const std::string previa = actual + ".prev", hueco = actual + ".swap";
  std::remove(hueco.c_str());
  if (!Mover(actual, hueco)) return false;
  if (!Mover(previa, actual)) return Mover(hueco, actual), false;
  return Mover(hueco, previa);
}

// Swaps the first file with its .prev, and each of the others that has one. All or none.
inline bool Restaurar(const std::vector<std::string>& lista, std::string& error) {
  std::vector<std::string> hechos;
  for (size_t i = 0; i < lista.size(); ++i) {
    if (i && !Existe(lista[i] + ".prev")) continue;
    if (Cambiar(lista[i])) {
      hechos.push_back(lista[i]);
      continue;
    }
    error = lista[i];
    while (!hechos.empty()) Cambiar(hechos.back()), hechos.pop_back();
    return false;
  }
  return true;
}

}  // namespace rex::ui::cambio
