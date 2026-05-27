// Orion Reborn — entry point.
#include "core/Game.hpp"
#include "rendering/Renderer.hpp"
#include "rendering/Audio.hpp"
#include "ui/UI.hpp"

#include "raylib.h"
#include "imgui.h"
#include "rlImGui.h"

namespace {

constexpr int   SCREEN_W = 1280;
constexpr int   SCREEN_H = 800;
constexpr const char* TITLE = "Orion Reborn — MoO Clone (Phase 1 MVP)";

void apply_imgui_style() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 4.0f;
    s.FrameRounding  = 3.0f;
    s.GrabRounding   = 3.0f;
    s.ScrollbarRounding = 4.0f;
    s.WindowTitleAlign = ImVec2(0.5f, 0.5f);

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg]       = ImVec4(0.06f, 0.07f, 0.11f, 0.93f);
    c[ImGuiCol_TitleBg]        = ImVec4(0.12f, 0.16f, 0.24f, 1.00f);
    c[ImGuiCol_TitleBgActive]  = ImVec4(0.16f, 0.22f, 0.34f, 1.00f);
    c[ImGuiCol_Header]         = ImVec4(0.18f, 0.28f, 0.42f, 1.00f);
    c[ImGuiCol_HeaderHovered]  = ImVec4(0.25f, 0.40f, 0.55f, 1.00f);
    c[ImGuiCol_HeaderActive]   = ImVec4(0.30f, 0.50f, 0.65f, 1.00f);
    c[ImGuiCol_Button]         = ImVec4(0.18f, 0.28f, 0.42f, 1.00f);
    c[ImGuiCol_ButtonHovered]  = ImVec4(0.25f, 0.40f, 0.55f, 1.00f);
    c[ImGuiCol_ButtonActive]   = ImVec4(0.30f, 0.50f, 0.65f, 1.00f);
    c[ImGuiCol_FrameBg]        = ImVec4(0.10f, 0.14f, 0.20f, 1.00f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.14f, 0.20f, 0.28f, 1.00f);
    c[ImGuiCol_FrameBgActive]  = ImVec4(0.18f, 0.26f, 0.36f, 1.00f);
    c[ImGuiCol_SliderGrab]     = ImVec4(0.55f, 0.75f, 0.95f, 1.00f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.75f, 0.90f, 1.00f, 1.00f);
}

} // namespace

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
    InitWindow(SCREEN_W, SCREEN_H, TITLE);
    SetTargetFPS(60);

    rlImGuiSetup(true);
    apply_imgui_style();

    orion::Renderer renderer;
    renderer.init(SCREEN_W, SCREEN_H);

    orion::Audio audio;
    audio.init();
    audio.set_master_volume(0.7f);

    orion::Game    game;
    orion::UIState ui;

    orion::TurnId last_turn_seen = game.turn();
    std::size_t   last_reports_seen = 0;

    while (!WindowShouldClose()) {
        audio.update_ambient();

        if (game.turn() != last_turn_seen) { audio.play_end_turn(); last_turn_seen = game.turn(); }
        if (game.combat_reports().size() > last_reports_seen) {
            audio.play_combat();
            last_reports_seen = game.combat_reports().size();
        } else {
            last_reports_seen = std::min(last_reports_seen, game.combat_reports().size());
        }
        if (game.victory() != orion::Game::Victory::None && !ui.victory_played) {
            audio.play_victory();
            ui.victory_played = true;
        }

        renderer.begin_frame();

        if (ui.screen == orion::Screen::Galaxy) {
            renderer.draw_galaxy_background();
            renderer.draw_galaxy(game);
            renderer.draw_ship_layer(game);
        } else {
            // Animated starfield background even on the menu.
            renderer.draw_galaxy_background();
        }

        rlImGuiBegin();
        switch (ui.screen) {
            case orion::Screen::MainMenu:
                orion::draw_main_menu(ui, game);
                orion::draw_help_window(ui);
                break;
            case orion::Screen::Galaxy:
                orion::draw_top_bar(ui, game);
                orion::draw_galaxy_overlay(ui, game, renderer);
                orion::draw_system_panel(ui, game);
                orion::draw_colony_window(ui, game);
                orion::draw_empire_window(ui, game);
                orion::draw_research_window(ui, game);
                orion::draw_designer_window(ui, game);
                orion::draw_spies_window(ui, game);
                orion::draw_combat_reports(game);
                orion::draw_victory_window(ui, game);
                orion::draw_events_log(ui, game);
                orion::draw_help_window(ui);
                break;
        }
        rlImGuiEnd();

        renderer.end_frame();
    }

    renderer.shutdown();
    audio.shutdown();
    rlImGuiShutdown();
    CloseWindow();
    return 0;
}
