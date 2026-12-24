// The console side of the Blood Dragon settings menu (rex/ui/bd_menu.h): opens it, reads and writes its settings.
#pragma once

#include <cstdint>

#include <rex/ui/bd_tubo.h>

namespace rex::ui {
class Presenter;
}

namespace rex::ui::bdmenu {

// The console's language as bdmenu::Idioma; English when the menu does not have it.
int IdiomaDelSistema();

// The settings the menu saved (fcbd_menu.toml beside the NRO), over the ones of fcbd.toml. Call once, after fcbd.toml.
// fcbd_menu_config = false in fcbd.toml ignores them (measurements with a fixed configuration).
void CargarAjustes();

// The log and crash report rows, once the log is up.
void AplicarAjustesDeRegistro();

// Whether Y is held now: the menu is about to open.
bool SePideMenu();

// Shows the menu until the player starts the game (false) or must restart it (true: the process has to end).
bool EjecutarMenu(Presenter* presenter);

// For the presenter: whether the menu is on screen, and its picture (RGBA8). Same thread as EjecutarMenu.
bool MenuAbierto();
bool PantallaApagada();  // the menu was closed and its tube is off: the loading screen stays black
void PintarMenu(uint8_t* rgba, uint32_t ancho, uint32_t alto);
Tubo TuboMenu();  // how to show it: kFsTubo's uniforms, but for the sizes

}  // namespace rex::ui::bdmenu
