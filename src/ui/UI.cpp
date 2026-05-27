#include "ui/UI.hpp"
#include "core/Save.hpp"
#include "data/ShipComponents.hpp"
#include "data/TechTree.hpp"
#include "imgui.h"
#include <format>
#include <string>
#include <cstring>
#include <filesystem>

namespace orion {

namespace {

const char* size_label(int i) {
    switch (i) {
        case 0: return "Small (32 stars)";
        case 1: return "Medium (48 stars)";
        case 2: return "Large (70 stars)";
        case 3: return "Huge (100 stars)";
    }
    return "?";
}
GalaxySize size_value(int i) {
    switch (i) {
        case 0: return GalaxySize::Small;
        case 1: return GalaxySize::Medium;
        case 2: return GalaxySize::Large;
        case 3: return GalaxySize::Huge;
    }
    return GalaxySize::Medium;
}

ImVec4 to_imv4(Color c) {
    return ImVec4(c.r/255.0f, c.g/255.0f, c.b/255.0f, c.a/255.0f);
}

} // namespace

bool draw_main_menu(UIState& ui, Game& game) {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(560, 460), ImGuiCond_Once);
    ImGui::Begin("Orion Reborn", nullptr,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.85f, 0.4f, 1.0f));
    ImGui::SetWindowFontScale(1.6f);
    ImGui::TextUnformatted("ORION REBORN");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
    ImGui::TextUnformatted("A faithful reimagining of Master of Orion (1993).");
    ImGui::Separator();

    ImGui::TextUnformatted("Race");
    auto races = all_races();
    if (ImGui::BeginCombo("##race", races[static_cast<std::size_t>(ui.new_game_race)].name)) {
        for (int i = 0; i < static_cast<int>(races.size()); ++i) {
            bool sel = (i == ui.new_game_race);
            ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(races[static_cast<std::size_t>(i)].color));
            if (ImGui::Selectable(races[static_cast<std::size_t>(i)].name, sel)) {
                ui.new_game_race = i;
            }
            ImGui::PopStyleColor();
            if (sel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    {
        auto const& r = races[static_cast<std::size_t>(ui.new_game_race)];
        ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(r.color));
        ImGui::TextWrapped("%s — %s. Homeworld: %s.", r.name, r.trait_summary, r.home_planet);
        ImGui::PopStyleColor();
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Galaxy size");
    if (ImGui::BeginCombo("##size", size_label(ui.new_game_size))) {
        for (int i = 0; i < 4; ++i) {
            bool sel = (i == ui.new_game_size);
            if (ImGui::Selectable(size_label(i), sel)) ui.new_game_size = i;
            if (sel) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    ImGui::TextUnformatted("Density");
    const char* density_lbls[3] = { "Sparse", "Normal", "Dense" };
    if (ImGui::BeginCombo("##density", density_lbls[ui.new_game_density])) {
        for (int i = 0; i < 3; ++i) {
            if (ImGui::Selectable(density_lbls[i], i == ui.new_game_density))
                ui.new_game_density = i;
        }
        ImGui::EndCombo();
    }

    ImGui::TextUnformatted("Opponents");
    ImGui::SliderInt("##ai", &ui.new_game_ai, 1, 7);

    ImGui::TextUnformatted("Seed (0 = random)");
    ImGui::InputInt("##seed", &ui.new_game_seed);

    ImGui::Spacing();
    ImGui::Spacing();

    bool started = false;
    if (ImGui::Button("Start Game", ImVec2(220, 40))) {
        GameStartParams gp;
        gp.galaxy_size    = size_value(ui.new_game_size);
        gp.galaxy_density = ui.new_game_density;
        gp.player_race    = static_cast<RaceId>(ui.new_game_race);
        gp.num_ai         = ui.new_game_ai;
        gp.seed           = static_cast<std::uint64_t>(ui.new_game_seed);
        game.new_game(gp);
        ui.screen = Screen::Galaxy;
        started = true;
    }
    ImGui::SameLine();
    bool save_exists = std::filesystem::exists(DEFAULT_SAVE_PATH);
    ImGui::BeginDisabled(!save_exists);
    if (ImGui::Button("Load Game", ImVec2(160, 40))) {
        std::string err;
        if (load_game(game, DEFAULT_SAVE_PATH, &err)) {
            ui.screen = Screen::Galaxy;
            started = true;
        }
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Help", ImVec2(120, 40))) ui.show_help = true;

    ImGui::End();
    return started;
}

void draw_top_bar(UIState& ui, Game& game) {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(vp->Size.x, 36));
    ImGui::Begin("##topbar", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);

    auto const& player = game.empire(game.player_id());
    auto const& race   = race_def(player.race);
    ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(race.color));
    ImGui::Text("%s", race.name);
    ImGui::PopStyleColor();
    ImGui::SameLine();
    ImGui::Text(" | Turn %d", game.turn());
    ImGui::SameLine();
    ImGui::Text(" | Credits: %d", player.credits);
    ImGui::SameLine();
    ImGui::Text(" | Tech: %d (%d/%d)",
        player.tech_level, player.tech_research_accum,
        50 * player.tech_level * player.tech_level);
    ImGui::SameLine();
    ImGui::Text(" | Colonies: %zu  Ships: %zu",
        player.colonies.size(), player.ships.size());

    float w = vp->Size.x;
    ImGui::SameLine(w - 620);
    if (ImGui::Button("Save", ImVec2(60, 24))) {
        save_game(game, DEFAULT_SAVE_PATH, nullptr);
    }
    ImGui::SameLine();
    if (ImGui::Button("Research", ImVec2(80, 24))) ui.show_research = !ui.show_research;
    ImGui::SameLine();
    if (ImGui::Button("Designer", ImVec2(80, 24))) ui.show_designer = !ui.show_designer;
    ImGui::SameLine();
    if (ImGui::Button("Empire", ImVec2(80, 24))) ui.show_empire = !ui.show_empire;
    ImGui::SameLine();
    if (ImGui::Button("Spies", ImVec2(60, 24))) ui.show_spies = !ui.show_spies;
    ImGui::SameLine();
    if (ImGui::Button("Help", ImVec2(60, 24))) ui.show_help = !ui.show_help;
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.25f, 0.55f, 0.30f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.30f, 0.65f, 0.35f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.20f, 0.50f, 0.25f, 1.0f));
    if (ImGui::Button("End Turn  >", ImVec2(120, 24))) {
        game.end_turn();
        ui.selected_ship = 0;
    }
    ImGui::PopStyleColor(3);

    ImGui::End();
}

void draw_galaxy_overlay(UIState& ui, Game& game, Renderer& renderer) {
    // Click + hover on the galaxy map.
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) return;

    Vec2f mouse{static_cast<float>(GetMouseX()), static_cast<float>(GetMouseY())};
    SystemId hover = renderer.hover_system_at(game, mouse);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ui.selected_system = hover;
        ui.selected_ship = 0;
        if (hover != NO_SYSTEM && game.can_player_see(hover)) {
            auto const& sys = game.galaxy().system(hover);
            for (PlanetId pid : sys.planets) {
                auto const& p = game.galaxy().planet(pid);
                if (p.owner == game.player_id()) {
                    ui.open_colony = pid;
                    break;
                }
            }
        }
    } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        // Right-click: order selected ship(s) to move.
        if (hover != NO_SYSTEM) {
            auto const& player = game.empire(game.player_id());
            // If a ship is selected, move that one. Otherwise move all player ships at current selected_system.
            if (ui.selected_ship != 0) {
                game.order_move(ui.selected_ship, hover);
            } else if (ui.selected_system != NO_SYSTEM) {
                for (ShipId sid : player.ships) {
                    auto const* s = game.find_ship(sid);
                    if (s && s->at_system == ui.selected_system) {
                        game.order_move(sid, hover);
                    }
                }
            }
        }
    }

    // Pan with middle / right drag, zoom with wheel.
    Camera2D& cam = renderer.camera();
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        Vector2 mw_before = GetScreenToWorld2D({mouse.x, mouse.y}, cam);
        cam.zoom = std::clamp(cam.zoom + wheel * 0.1f, 0.4f, 3.0f);
        Vector2 mw_after  = GetScreenToWorld2D({mouse.x, mouse.y}, cam);
        cam.target.x += mw_before.x - mw_after.x;
        cam.target.y += mw_before.y - mw_after.y;
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) ||
        (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && hover == NO_SYSTEM)) {
        Vector2 d = GetMouseDelta();
        cam.target.x -= d.x / cam.zoom;
        cam.target.y -= d.y / cam.zoom;
    }

    // Hover tooltip.
    if (hover != NO_SYSTEM) {
        auto const& sys = game.galaxy().system(hover);
        ImGui::BeginTooltip();
        ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(renderer.color_for_star(sys.color)));
        ImGui::Text("%s (%s star)", sys.name.c_str(),
                    STAR_COLOR_NAMES[static_cast<std::size_t>(sys.color)].data());
        ImGui::PopStyleColor();
        if (game.can_player_see(hover)) {
            for (PlanetId pid : sys.planets) {
                auto const& p = game.galaxy().planet(pid);
                ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(renderer.color_for_climate(p.climate)));
                ImGui::Text("  %s — %s %s  (%s)",
                            p.name.c_str(),
                            PLANET_SIZE_NAMES[static_cast<std::size_t>(p.size)].data(),
                            CLIMATE_NAMES[static_cast<std::size_t>(p.climate)].data(),
                            MINERAL_NAMES[static_cast<std::size_t>(p.mineral)].data());
                ImGui::PopStyleColor();
                if (p.owner != NO_EMPIRE) {
                    auto const& e = game.empire(p.owner);
                    ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(race_def(e.race).color));
                    ImGui::Text("    Owned by %s", e.name.c_str());
                    ImGui::PopStyleColor();
                }
            }
        } else {
            ImGui::TextUnformatted("Unexplored");
        }
        ImGui::EndTooltip();
    }
}

void draw_system_panel(UIState& ui, Game& game) {
    if (ui.selected_system == NO_SYSTEM) return;
    auto const& sys = game.galaxy().system(ui.selected_system);

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->Size.x - 360, 50), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(340, 420), ImGuiCond_Once);
    ImGui::Begin("System");

    Color star_c = Color{255, 240, 130, 255};
    switch (sys.color) {
        case StarColor::Red:    star_c = Color{255, 90, 70, 255};   break;
        case StarColor::Orange: star_c = Color{255, 170, 80, 255};  break;
        case StarColor::Yellow: star_c = Color{255, 240, 130, 255}; break;
        case StarColor::White:  star_c = Color{240, 240, 255, 255}; break;
        case StarColor::Blue:   star_c = Color{120, 180, 255, 255}; break;
        case StarColor::Brown:  star_c = Color{150, 110, 90, 255};  break;
    }
    ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(star_c));
    ImGui::Text("%s (%s)", sys.name.c_str(),
                STAR_COLOR_NAMES[static_cast<std::size_t>(sys.color)].data());
    ImGui::PopStyleColor();
    ImGui::Separator();

    if (!game.can_player_see(ui.selected_system)) {
        ImGui::TextUnformatted("Unexplored. Send a scout to learn more.");
    } else if (sys.planets.empty()) {
        ImGui::TextUnformatted("No planets.");
    } else {
        for (PlanetId pid : sys.planets) {
            auto const& p = game.galaxy().planet(pid);
            ImGui::PushID(pid);
            ImGui::Separator();
            ImGui::Text("%s", p.name.c_str());
            ImGui::Text("  Size: %s   Gravity: %s",
                        PLANET_SIZE_NAMES[static_cast<std::size_t>(p.size)].data(),
                        GRAVITY_NAMES[static_cast<std::size_t>(p.gravity)].data());
            ImGui::Text("  Climate: %s   Minerals: %s",
                        CLIMATE_NAMES[static_cast<std::size_t>(p.climate)].data(),
                        MINERAL_NAMES[static_cast<std::size_t>(p.mineral)].data());

            if (p.owner == game.player_id()) {
                auto const* c = game.colony_for_planet(p.id);
                if (c) ImGui::Text("  Population: %.1f / %d  Factories: %d",
                                   c->population, c->max_population, c->factories);
                if (ImGui::Button("Open Colony")) ui.open_colony = p.id;
            } else if (p.owner != NO_EMPIRE) {
                auto const& e = game.empire(p.owner);
                ImGui::Text("  Owned by %s.", e.name.c_str());
            } else {
                ImGui::TextUnformatted("  Unclaimed.");
            }
            ImGui::PopID();
        }
    }

    // List player ships present in this system.
    ImGui::Separator();
    ImGui::TextUnformatted("Ships in system:");
    bool any = false;
    for (auto const& s : game.ships()) {
        if (!s.alive) continue;
        if (s.at_system != ui.selected_system) continue;
        any = true;
        Color c = race_def(game.empire(s.owner).race).color;
        ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(c));
        if (s.owner == game.player_id()) {
            bool sel = (ui.selected_ship == s.id);
            std::string label = std::format("  [{}] {}", s.id, s.design.name);
            if (ImGui::Selectable(label.c_str(), sel)) ui.selected_ship = s.id;
            ImGui::SameLine();
            ImGui::Text(" HP %d", s.hp);
            if (s.design.is_colony) {
                ImGui::SameLine();
                if (ImGui::SmallButton("Colonize")) {
                    if (!game.order_colonize(s.id)) {
                        // nothing to colonize here
                    }
                }
            }
        } else {
            ImGui::Text("  (%s) %s", game.empire(s.owner).name.c_str(), s.design.name.c_str());
        }
        ImGui::PopStyleColor();
    }
    if (!any) ImGui::TextUnformatted("  (none)");

    if (ui.selected_ship != 0) {
        ImGui::TextUnformatted("\nRight-click another system to move selected ship.");
    }

    ImGui::End();
}

void draw_colony_window(UIState& ui, Game& game) {
    if (ui.open_colony == NO_PLANET) return;
    auto* c = game.colony_for_planet(ui.open_colony);
    if (!c) { ui.open_colony = NO_PLANET; return; }
    auto& p = game.galaxy().planet(c->id);

    ImGui::SetNextWindowSize(ImVec2(520, 460), ImGuiCond_Once);
    bool open = true;
    ImGui::Begin(std::format("Colony: {}", p.name).c_str(), &open);

    auto const& e = game.empire(c->owner);
    ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(race_def(e.race).color));
    ImGui::Text("%s | %s", e.name.c_str(), p.name.c_str());
    ImGui::PopStyleColor();

    ImGui::Text("Size: %s    Climate: %s    Gravity: %s",
                PLANET_SIZE_NAMES[static_cast<std::size_t>(p.size)].data(),
                CLIMATE_NAMES[static_cast<std::size_t>(p.climate)].data(),
                GRAVITY_NAMES[static_cast<std::size_t>(p.gravity)].data());
    ImGui::Text("Minerals: %s",
                MINERAL_NAMES[static_cast<std::size_t>(p.mineral)].data());
    ImGui::Separator();

    ImGui::Text("Population: %.1f / %d M", c->population, c->max_population);
    ImGui::Text("Factories : %d   Waste: %d", c->factories, c->waste);
    ImGui::Text("Last turn: Prod %d   Research %d   Credits %d",
                c->last_production, c->last_research, c->last_credits);
    ImGui::Separator();

    ImGui::TextUnformatted("Allocation Sliders (must total 100)");
    int total = c->alloc.total();
    ImGui::Text("Total: %d %s", total, total == 100 ? "" : "(unbalanced)");

    auto slider = [&](const char* lbl, int& v){
        ImGui::SliderInt(lbl, &v, 0, 100);
    };
    slider("Ship",     c->alloc.ship);
    slider("Defense",  c->alloc.def);
    slider("Industry", c->alloc.ind);
    slider("Ecology",  c->alloc.eco);
    slider("Tech",     c->alloc.tech);
    if (ImGui::Button("Normalize to 100")) c->alloc.normalize_to_100();
    ImGui::SameLine();
    if (ImGui::Button("Industry-Heavy")) {
        c->alloc = {0, 0, 60, 20, 20};
    }
    ImGui::SameLine();
    if (ImGui::Button("Research-Heavy")) {
        c->alloc = {0, 0, 30, 20, 50};
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Build Queue");
    std::string preview;
    if (c->building.kind == BuildOrder::Custom) {
        auto const* d = game.design_by_id(c->owner, c->building.design);
        preview = d ? std::format("{} (custom, {})", d->name, d->cost) : "Custom (invalid)";
    } else {
        preview = std::format("{} ({})",
            BUILD_KIND_NAMES[static_cast<int>(c->building.kind)],
            BUILD_KIND_COSTS[static_cast<int>(c->building.kind)]);
    }
    if (ImGui::BeginCombo("##build", preview.c_str())) {
        // Built-in kinds (skip Custom; that's set via designs).
        for (int i = 0; i < static_cast<int>(BuildOrder::Custom); ++i) {
            std::string label = std::format("{}  ({})",
                BUILD_KIND_NAMES[i], BUILD_KIND_COSTS[i]);
            if (ImGui::Selectable(label.c_str(), c->building.kind == i)) {
                game.set_build_order(p.id, static_cast<BuildOrder::Kind>(i));
            }
        }
        // Custom designs.
        auto ds = game.designs_of(c->owner);
        if (!ds.empty()) {
            ImGui::Separator();
            ImGui::TextUnformatted("Custom Designs");
            for (auto const& d : ds) {
                bool sel = (c->building.kind == BuildOrder::Custom && c->building.design == d.id);
                std::string label = std::format("{}  ({})", d.name, d.cost);
                if (ImGui::Selectable(label.c_str(), sel)) {
                    game.set_build_design(p.id, d.id);
                }
            }
        }
        ImGui::EndCombo();
    }
    if (c->building.kind != BuildOrder::None) {
        float frac = c->building.cost > 0
            ? static_cast<float>(c->building.progress) / static_cast<float>(c->building.cost) : 0.0f;
        ImGui::ProgressBar(frac, ImVec2(-FLT_MIN, 0),
            std::format("{} / {}", c->building.progress, c->building.cost).c_str());
    }
    ImGui::Checkbox("Auto-rebuild on completion", &c->auto_build);

    ImGui::End();
    if (!open) ui.open_colony = NO_PLANET;
}

void draw_empire_window(UIState& ui, Game& game) {
    if (!ui.show_empire) return;
    ImGui::SetNextWindowSize(ImVec2(540, 360), ImGuiCond_Once);
    if (!ImGui::Begin("Empire", &ui.show_empire)) { ImGui::End(); return; }

    {
        auto const& player = game.empire(game.player_id());
        ImGui::Text("Leader: %s — %s",
            player.leader_name.empty() ? "(none)" : player.leader_name.c_str(),
            LEADER_KIND_NAMES[static_cast<std::size_t>(player.leader_kind)].data());
        ImGui::Separator();
    }
    if (ImGui::BeginTabBar("##empire_tabs")) {
        if (ImGui::BeginTabItem("Colonies")) {
            for (auto const& c : game.colonies()) {
                if (c.owner != game.player_id()) continue;
                auto const& p = game.galaxy().planet(c.id);
                ImGui::PushID(c.id);
                if (ImGui::Selectable(std::format(
                        "{}  pop {:.1f}/{}  fact {}  prod {}  res {}",
                        p.name, c.population, c.max_population,
                        c.factories, c.last_production, c.last_research).c_str())) {
                    ui.open_colony = c.id;
                    ui.selected_system = p.system_id;
                }
                ImGui::PopID();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Diplomacy")) {
            EmpireId pid = game.player_id();
            auto const& player = game.empire(pid);
            for (auto const& e : game.empires()) {
                if (e.id == pid) continue;
                ImGui::PushID(static_cast<int>(e.id));
                ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(race_def(e.race).color));
                ImGui::Text("%-22s", e.name.c_str());
                ImGui::PopStyleColor();
                ImGui::SameLine();
                Relation rel = player.relations[static_cast<std::size_t>(e.id)];
                ImGui::Text("[%s]", RELATION_NAMES[static_cast<std::size_t>(rel)].data());

                ImGui::SameLine();
                if (rel != Relation::War) {
                    if (ImGui::SmallButton("Declare War"))
                        game.declare_war(pid, e.id);
                } else {
                    if (ImGui::SmallButton("Sue for Peace"))
                        game.offer_peace(pid, e.id);
                }
                ImGui::SameLine();
                if (ImGui::SmallButton("Tribute 50")) game.offer_tribute(pid, e.id, 50);
                ImGui::PopID();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Events")) {
            for (auto const& ev : game.events()) {
                ImGui::TextUnformatted(ev.c_str());
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}

void draw_events_log(UIState&, Game& game) {
    if (game.events().empty()) return;
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(8, vp->Size.y - 132), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(420, 124), ImGuiCond_Always);
    ImGui::Begin("##events", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::TextUnformatted("Recent events:");
    for (auto const& ev : game.events()) {
        ImGui::BulletText("%s", ev.c_str());
    }
    ImGui::End();
}

void draw_research_window(UIState& ui, Game& game) {
    if (!ui.show_research) return;
    ImGui::SetNextWindowSize(ImVec2(640, 480), ImGuiCond_Once);
    if (!ImGui::Begin("Research", &ui.show_research)) { ImGui::End(); return; }

    auto& player = game.empire(game.player_id());
    ImGui::Text("Research output per turn: %d", player.total_research_per_turn);

    int total_alloc = 0;
    for (int v : player.field_alloc) total_alloc += v;
    ImGui::Text("Allocation total: %d  %s", total_alloc, total_alloc == 100 ? "" : "(should be 100)");

    if (ImGui::Button("Normalize to 100")) {
        if (total_alloc <= 0) {
            for (auto& v : player.field_alloc) v = 100 / 6;
            player.field_alloc[0] += 100 - (100/6)*6;
        } else {
            int sum = 0;
            for (std::size_t i = 0; i < player.field_alloc.size(); ++i) {
                player.field_alloc[i] = (player.field_alloc[i] * 100) / total_alloc;
                sum += player.field_alloc[i];
            }
            player.field_alloc[0] += 100 - sum;
        }
    }
    ImGui::Separator();

    for (std::size_t fi = 0; fi < player.field_alloc.size(); ++fi) {
        TechField field = static_cast<TechField>(fi);
        ImGui::PushID(static_cast<int>(fi));

        // Header line: field name + slider.
        ImGui::Text("%s", TECH_FIELD_NAMES[fi].data());
        ImGui::SameLine(180);
        ImGui::SetNextItemWidth(220);
        ImGui::SliderInt("##alloc", &player.field_alloc[fi], 0, 100);

        // Current target & progress.
        int tier = next_tier_for(field, player.researched);
        if (player.field_target[fi].has_value()) {
            auto const& d = tech_def(*player.field_target[fi]);
            float frac = d.rp_cost > 0
                ? static_cast<float>(player.field_rp[fi]) / static_cast<float>(d.rp_cost) : 0.0f;
            ImGui::Text("  Researching: %s  (tier %d)", d.name, d.tier);
            ImGui::ProgressBar(frac, ImVec2(-FLT_MIN, 0),
                std::format("{} / {}", player.field_rp[fi], d.rp_cost).c_str());
        } else {
            // Show choices for the current tier (player must pick).
            auto choices = choices_at(field, tier);
            choices.erase(std::remove_if(choices.begin(), choices.end(),
                [&](TechId t){ return player.has_tech(t); }), choices.end());
            if (choices.empty()) {
                ImGui::TextDisabled("  All techs at tier %d researched.", tier);
            } else {
                ImGui::TextUnformatted("  Choose next research:");
                for (TechId t : choices) {
                    auto const& d = tech_def(t);
                    ImGui::PushID(static_cast<int>(t));
                    if (ImGui::Button(std::format("{} ({} RP)", d.name, d.rp_cost).c_str())) {
                        game.set_research_target(player.id, field, t);
                    }
                    if (ImGui::IsItemHovered()) {
                        ImGui::SetTooltip("%s", d.description);
                    }
                    ImGui::SameLine();
                    ImGui::PopID();
                }
                ImGui::NewLine();
            }
        }

        ImGui::Separator();
        ImGui::PopID();
    }

    ImGui::TextUnformatted("\nResearched:");
    for (TechId t : player.researched) {
        auto const& d = tech_def(t);
        ImGui::BulletText("[%s T%d] %s — %s",
            TECH_FIELD_NAMES[static_cast<std::size_t>(d.field)].data(),
            d.tier, d.name, d.description);
    }

    ImGui::End();
}

void draw_designer_window(UIState& ui, Game& game) {
    if (!ui.show_designer) return;
    ImGui::SetNextWindowSize(ImVec2(640, 520), ImGuiCond_Once);
    if (!ImGui::Begin("Ship Designer", &ui.show_designer)) { ImGui::End(); return; }

    auto& player = game.empire(game.player_id());
    auto& d = ui.designer;

    ImGui::TextUnformatted("Name");
    ImGui::SetNextItemWidth(360);
    ImGui::InputText("##name", d.name, sizeof(d.name));

    auto picker = [&](const char* label, CompKind kind, int& selected_id) {
        ImGui::PushID(label);
        ImGui::Text("%s", label);
        ImGui::SameLine(140);
        ImGui::SetNextItemWidth(380);
        auto opts = available_components(kind, player.researched);
        const char* prev = "(none)";
        for (auto const* o : opts) if (o->id == selected_id) prev = o->name;
        if (ImGui::BeginCombo("##pick", prev)) {
            if (kind == CompKind::Weapon || kind == CompKind::Computer ||
                kind == CompKind::Shield || kind == CompKind::Armor) {
                if (ImGui::Selectable("(none)", selected_id == -1)) selected_id = -1;
            }
            for (auto const* o : opts) {
                bool sel = (o->id == selected_id);
                std::string lbl = std::format("{}  (cost {})", o->name, o->cost);
                if (ImGui::Selectable(lbl.c_str(), sel)) selected_id = o->id;
            }
            ImGui::EndCombo();
        }
        ImGui::PopID();
    };

    picker("Hull",     CompKind::Hull,     d.hull_id);
    picker("Engine",   CompKind::Engine,   d.engine_id);
    picker("Armor",    CompKind::Armor,    d.armor_id);
    picker("Shield",   CompKind::Shield,   d.shield_id);
    picker("Computer", CompKind::Computer, d.computer_id);

    ImGui::Separator();
    ImGui::TextUnformatted("Weapon slots");
    for (int i = 0; i < 4; ++i) {
        std::string lbl = std::format("Weapon {}", i + 1);
        picker(lbl.c_str(), CompKind::Weapon, d.weapons[i]);
    }

    // Compute stats.
    auto component_or_null = [](int id) -> const CompDef* {
        if (id < 0) return nullptr;
        // Linear search — fine for ~30 entries.
        for (auto const& c : all_components()) if (c.id == id) return &c;
        return nullptr;
    };
    int cost = 0, hp = 0, attack = 0, shield = 0, speed = 2, range = 4;
    HullSize hsize = HullSize::Small;
    if (auto const* h = component_or_null(d.hull_id)) {
        cost += h->cost; hp += h->hp;
        if (h->id == 1) hsize = HullSize::Small;
        else if (h->id == 2) hsize = HullSize::Medium;
        else if (h->id == 3) hsize = HullSize::Large;
        else if (h->id == 4) hsize = HullSize::Huge;
    }
    if (auto const* e = component_or_null(d.engine_id)) {
        cost += e->cost; speed = std::max(speed, e->speed); attack += e->attack; range = std::max(range, e->range);
    }
    if (auto const* a = component_or_null(d.armor_id))    { cost += a->cost; hp += a->hp; }
    if (auto const* sh = component_or_null(d.shield_id))  { cost += sh->cost; shield += sh->shield; }
    if (auto const* co = component_or_null(d.computer_id)){ cost += co->cost; attack += co->attack; }
    for (int wid : d.weapons) {
        if (auto const* w = component_or_null(wid)) {
            cost += w->cost; attack += w->attack;
        }
    }

    ImGui::Separator();
    ImGui::Text("Stats: HP %d   Attack %d   Shield %d   Speed %d   Range %d",
                hp, attack, shield, speed, range);
    ImGui::Text("Cost : %d", cost);
    ImGui::Separator();

    if (ImGui::Button("Save Design", ImVec2(160, 30))) {
        ShipDesign s;
        s.name = d.name[0] ? d.name : "Unnamed";
        s.hull = hsize;
        s.speed = speed;
        s.attack = attack;
        s.shield = shield;
        s.hp = hp;
        s.range = range;
        s.cost = cost;
        s.is_colony = false;
        s.hull_id = d.hull_id;
        s.engine_id = d.engine_id;
        s.armor_id = d.armor_id;
        s.shield_id = d.shield_id;
        s.computer_id = d.computer_id;
        for (int i = 0; i < 4; ++i) s.weapons[i] = d.weapons[i];
        game.add_custom_design(player.id, s);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("Saved designs become available in any colony's build queue.");

    ImGui::Separator();
    ImGui::TextUnformatted("Saved Designs");
    for (auto const& sd : game.designs_of(player.id)) {
        ImGui::BulletText("%s — HP %d  ATK %d  SHD %d  SPD %d  cost %d",
            sd.name.c_str(), sd.hp, sd.attack, sd.shield, sd.speed, sd.cost);
    }

    ImGui::End();
}

void draw_spies_window(UIState& ui, Game& game) {
    if (!ui.show_spies) return;
    ImGui::SetNextWindowSize(ImVec2(560, 380), ImGuiCond_Once);
    if (!ImGui::Begin("Espionage", &ui.show_spies)) { ImGui::End(); return; }

    auto& player = game.empire(game.player_id());
    if (player.spies_assigned.size() < game.empires().size()) {
        player.spies_assigned.resize(game.empires().size(), 0);
    }

    ImGui::Text("Trained spies: %d   In training: %d   Credits: %d",
                player.spies_total, player.spies_training, player.credits);

    ImGui::BeginDisabled(player.credits < 50);
    if (ImGui::Button("Train Spy (50 cr)")) game.train_spy(player.id);
    ImGui::EndDisabled();

    ImGui::Separator();
    ImGui::TextUnformatted("Assign spies to target empires (sum ≤ trained):");
    int assigned_sum = 0;
    for (int v : player.spies_assigned) assigned_sum += v;
    ImGui::Text("Currently assigned: %d / %d", assigned_sum, player.spies_total);
    ImGui::Separator();

    for (auto const& e : game.empires()) {
        if (e.id == player.id || !e.alive) continue;
        ImGui::PushID(static_cast<int>(e.id));
        ImGui::PushStyleColor(ImGuiCol_Text, to_imv4(race_def(e.race).color));
        ImGui::Text("%-22s", e.name.c_str());
        ImGui::PopStyleColor();
        ImGui::SameLine(220);
        int& slot = player.spies_assigned[static_cast<std::size_t>(e.id)];
        ImGui::SetNextItemWidth(220);
        if (ImGui::SliderInt("##spies", &slot, 0, std::max(1, player.spies_total))) {
            game.set_spy_target(player.id, e.id, slot);
        }
        ImGui::PopID();
    }

    ImGui::TextWrapped(
        "\nEach assigned spy has ~10%% chance per turn to steal one tech the target has and you "
        "don't. Successful theft worsens relations.");

    ImGui::End();
}

void draw_victory_window(UIState& ui, Game& game) {
    if (game.victory() == Game::Victory::None) return;
    ImGui::OpenPopup("GameOver");
    ImGui::SetNextWindowSize(ImVec2(540, 260), ImGuiCond_Always);
    if (ImGui::BeginPopupModal("GameOver", nullptr, ImGuiWindowFlags_NoResize)) {
        const char* title = "Game Over";
        switch (game.victory()) {
            case Game::Victory::MilitaryWin:    title = "Military Victory!";    break;
            case Game::Victory::MilitaryLoss:   title = "Defeat";               break;
            case Game::Victory::TechnologyWin:  title = "Technological Victory!"; break;
            case Game::Victory::DiplomaticWin:  title = "Diplomatic Victory!";  break;
            case Game::Victory::ScoreWin:       title = "Score Victory";        break;
            case Game::Victory::Timeout:        title = "Galactic Council Adjourns"; break;
            default: break;
        }
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.85f, 0.2f, 1.0f));
        ImGui::SetWindowFontScale(1.5f);
        ImGui::TextUnformatted(title);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleColor();
        ImGui::Separator();
        ImGui::TextWrapped("%s", game.victory_reason().c_str());
        ImGui::Separator();
        if (ImGui::Button("Return to Main Menu", ImVec2(220, 30))) {
            ui.screen = Screen::MainMenu;
            ui.victory_played = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void draw_combat_reports(Game& game) {
    auto& reports = game.combat_reports();
    if (reports.empty()) return;
    auto& report = reports.front();

    ImGui::OpenPopup("CombatReport");
    ImGui::SetNextWindowSize(ImVec2(500, 400), ImGuiCond_Always);
    if (ImGui::BeginPopupModal("CombatReport", nullptr, ImGuiWindowFlags_NoResize)) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.7f, 0.3f, 1.0f));
        ImGui::TextUnformatted(report.title.c_str());
        ImGui::PopStyleColor();
        ImGui::Separator();
        for (auto const& line : report.lines) ImGui::TextUnformatted(line.c_str());
        ImGui::Separator();
        if (ImGui::Button("OK", ImVec2(120, 30))) {
            reports.erase(reports.begin());
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void draw_help_window(UIState& ui) {
    if (!ui.show_help) return;
    ImGui::SetNextWindowSize(ImVec2(520, 360), ImGuiCond_Once);
    if (!ImGui::Begin("Help", &ui.show_help)) { ImGui::End(); return; }
    ImGui::TextWrapped(
        "Orion Reborn — Controls\n\n"
        "Left click  : Select star system\n"
        "Right click : (with ship selected) Move ship to target system\n"
        "Middle drag : Pan camera\n"
        "Mouse wheel : Zoom\n"
        "End Turn    : Process turn\n\n"
        "Goal of MVP: build colonies, research, expand. Click a star to see its planets, "
        "open a colony, balance the Industry/Eco/Tech sliders, build a Colony Ship, fly it "
        "to an unclaimed habitable world, and press Colonize. AI empires explore and expand too.");
    ImGui::End();
}

} // namespace orion
