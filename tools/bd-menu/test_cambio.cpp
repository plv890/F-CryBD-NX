// clang++ -std=c++20 -I sdk/include tools/bd-menu/test_cambio.cpp && a.exe  (run it in an empty folder)
#include <rex/ui/cambio_archivos.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>

using namespace rex::ui::cambio;
namespace fs = std::filesystem;
static void Pon(const std::string& p, const std::string& t) { std::ofstream(p, std::ios::binary) << t; }
static std::string Lee(const std::string& p) {
  std::ifstream f(p, std::ios::binary);
  return f ? std::string(std::istreambuf_iterator<char>(f), {}) : "-";
}
#define EXIGE(c) \
  if (!(c)) return std::printf("FAILED line %d: %s\n", __LINE__, #c), 1

int main() {
  const std::string L = "t_lib", C = "t_cache", N = "t_nro";
  auto limpia = [&] {
    for (const auto& e : fs::directory_iterator("."))
      if (e.path().filename().string().rfind("t_", 0) == 0) fs::remove_all(e.path());
  };
  auto base = [&] { limpia(); for (const auto& p : {L, C, N}) Pon(p, p + "1"), Pon(p + ".tmp", p + "2"); };
  const std::vector<Reemplazo> todo = {{L + ".tmp", L}, {C + ".tmp", C}, {N + ".tmp", N}};
  std::string e;
  base();  // everything new, then back, then forward again
  EXIGE(Instalar(todo, e));
  for (const auto& p : {L, C, N}) EXIGE(Lee(p) == p + "2" && Lee(p + ".prev") == p + "1");
  EXIGE(Restaurar({N, L, C}, e));
  for (const auto& p : {L, C, N}) EXIGE(Lee(p) == p + "1" && Lee(p + ".prev") == p + "2");
  EXIGE(Restaurar({N, L, C}, e) && Lee(C) == C + "2");
  base();  // the NRO is missing from the download: nothing may change
  fs::remove(N + ".tmp");
  EXIGE(!Instalar(todo, e) && e == N);
  for (const auto& p : {L, C, N}) EXIGE(Lee(p) == p + "1");
  base();  // an install without a cache gets one; undone, it has none again
  fs::remove(C);
  EXIGE(Instalar(todo, e) && Lee(C) == C + "2" && Lee(C + ".prev") == "-");
  base();
  fs::remove(C), fs::remove(N + ".tmp");
  EXIGE(!Instalar(todo, e) && Lee(C) == "-" && Lee(L) == L + "1");
  base();  // only the NRO changed: restoring leaves library and cache alone
  EXIGE(Instalar({todo[2]}, e) && Restaurar({N, L, C}, e) && Lee(N) == N + "1" && Lee(L) == L + "1");
  base();  // restore fails at the cache (.swap cannot be made): the NRO and library go back
  EXIGE(Instalar(todo, e));
  fs::create_directory(C + ".swap"), Pon(C + ".swap/x", "x");
  EXIGE(!Restaurar({N, L, C}, e) && e == C);
  for (const auto& p : {L, C, N}) EXIGE(Lee(p) == p + "2" && Lee(p + ".prev") == p + "1");
  limpia();
  std::printf("all update file checks passed\n");
}
