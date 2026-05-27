#pragma once
#include "core/Game.hpp"
#include "rendering/Renderer.hpp"

namespace orion {

enum class Screen : std::uint8_t {
    MainMenu,
    Galaxy,
};

struct UIState {
    Screen   screen = Screen::MainMenu;
    SystemId selected_system = NO_SYSTEM;
    ShipId   selected_ship   = 0;
    PlanetId open_colony     = NO_PLANET;
    bool     show_help       = false;
    bool     show_empire     = false;
    bool     show_research   = false;
    bool     show_designer   = false;
    bool     show_spies      = false;
    bool     show_race_picker = false;
    bool     victory_played   = false;

    // New game form.
    int    new_game_race = 0;
    int    new_game_ai   = 3;
    int    new_game_size = 1; // 0=small,1=med,2=large,3=huge
    int    new_game_seed = 0;
    int    new_game_density = 1; // 0=sparse, 1=normal, 2=dense

    // Ship designer scratch state.
    struct DesignerState {
        char  name[48]  = "New Design";
        int   hull_id   = 1;
        int   engine_id = 10;
        int   armor_id  = 40;
        int   shield_id = 30;
        int   computer_id = 50;
        int   weapons[4] = {20, -1, -1, -1};
    } designer;
};

// Returns true if a new game was started this frame.
bool draw_main_menu(UIState& ui, Game& game);
void draw_top_bar(UIState& ui, Game& game);
void draw_galaxy_overlay(UIState& ui, Game& game, Renderer& renderer);
void draw_system_panel(UIState& ui, Game& game);
void draw_colony_window(UIState& ui, Game& game);
void draw_empire_window(UIState& ui, Game& game);
void draw_events_log(UIState& ui, Game& game);
void draw_help_window(UIState& ui);
void draw_research_window(UIState& ui, Game& game);
void draw_designer_window(UIState& ui, Game& game);
void draw_combat_reports(Game& game);
void draw_spies_window(UIState& ui, Game& game);
void draw_victory_window(UIState& ui, Game& game);

} // namespace orion
