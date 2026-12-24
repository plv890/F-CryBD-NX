// Background GitHub release checker & safe self-updater for Far Cry 3 on Switch.
#pragma once

#include <cstdint>
#include <string>

#include <rex/ui/pantalla_carga.h>

namespace rex::ui {

class Presenter;

// Build-time version string (override via -DFC3_APP_VERSION="\"1.5\"" for tests).
#ifndef FC3_APP_VERSION
#define FC3_APP_VERSION "1.6a"
#endif

// Compare two version strings (strips leading 'v', supports major.minor[.patch][letter], e.g. 1.5 < 1.6 < 1.6a < 1.7).
// Returns <0 if a < b, 0 if a == b, >0 if a > b.
int CompararVersiones(const std::string& a, const std::string& b);

// Start the non-blocking background GitHub check (does nothing if fc3_check_updates == false).
void IniciarComprobacionActualizacion();

// Fill a ConfigPantallaCarga snapshot from the current updater state (thread-safe).
void LlenarConfigPantallaCarga(ConfigPantallaCarga& cfg, bool ruso);

// Returns true if the presenter needs to re-upload the splash texture (state/progress changed).
bool ConsumirRedibujarPantallaCarga();

// Returns true if a newer release is available on GitHub.
bool HayActualizacionDisponible();

// Returns true if the user wants to restart after installing an update.
// Polls Y right after ConstructRuntime (0 ms delay when no update & Y not held;
// brief 2s window when a new update was found so the player can hold Y).
// If the user enters Screen 2, drives the modal loop using `presenter`.
// Returns true ONLY when an update was installed and the app should exit to restart.
// Blood Dragon: Y opens the settings menu instead (rex/ui/bd_menu_switch.h); true also after "restore the previous version".
bool EjecutarFlujoActualizacionInicio(Presenter* presenter);

#if defined(FC3_GAME_BD)
// For the settings menu: start a check (again after an error or with no network) / the installation of the version
// found; the state is read with LlenarConfigPantallaCarga. Esperar joins both threads before the process ends.
void ComprobarActualizacionAhora();
void InstalarActualizacionAhora();
void EsperarHilosActualizacion();
#endif

}  // namespace rex::ui
