#include "rendering/Renderer.hpp"
#include "utils/Random.hpp"
#include <cmath>

namespace orion {

namespace {

Color star_glow_color(StarColor c) {
    switch (c) {
        case StarColor::Red:    return Color{255, 90, 70, 255};
        case StarColor::Orange: return Color{255, 170, 80, 255};
        case StarColor::Yellow: return Color{255, 240, 130, 255};
        case StarColor::White:  return Color{240, 240, 255, 255};
        case StarColor::Blue:   return Color{120, 180, 255, 255};
        case StarColor::Brown:  return Color{150, 110, 90, 255};
    }
    return WHITE;
}

void draw_star_at(Vec2f p, StarColor sc, float radius) {
    Color core = star_glow_color(sc);
    Color glow = core;
    glow.a = 60;
    DrawCircleV({p.x, p.y}, radius * 2.5f, glow);
    glow.a = 110;
    DrawCircleV({p.x, p.y}, radius * 1.6f, glow);
    DrawCircleV({p.x, p.y}, radius, core);
    DrawCircleV({p.x - radius * 0.25f, p.y - radius * 0.25f},
                radius * 0.45f, Color{255, 255, 255, 220});
}

} // namespace

void Renderer::init(int width, int height) {
    screen_w_ = width;
    screen_h_ = height;
    camera_.target   = {600.0f, 400.0f};
    camera_.offset   = {width * 0.5f, height * 0.5f};
    camera_.rotation = 0.0f;
    camera_.zoom     = 1.0f;

    // Procedural starfield, baked once.
    starfield_ = LoadRenderTexture(width, height);
    BeginTextureMode(starfield_);
    ClearBackground(Color{6, 8, 18, 255});

    Rng rng(0xCAFEBABE);
    for (int i = 0; i < 600; ++i) {
        float x = rng.float_range(0, static_cast<float>(width));
        float y = rng.float_range(0, static_cast<float>(height));
        int   brightness = rng.int_range(60, 255);
        float r = rng.float_range(0.4f, 1.6f);
        DrawCircle(static_cast<int>(x), static_cast<int>(y), r,
                   Color{static_cast<unsigned char>(brightness),
                         static_cast<unsigned char>(brightness),
                         static_cast<unsigned char>(brightness),
                         255});
    }
    // Faint nebula blobs.
    for (int i = 0; i < 30; ++i) {
        float x = rng.float_range(0, static_cast<float>(width));
        float y = rng.float_range(0, static_cast<float>(height));
        float r = rng.float_range(40.0f, 140.0f);
        Color cl{
            static_cast<unsigned char>(rng.int_range(20, 80)),
            static_cast<unsigned char>(rng.int_range(20, 80)),
            static_cast<unsigned char>(rng.int_range(40, 130)),
            22
        };
        DrawCircleV({x, y}, r, cl);
    }
    EndTextureMode();
}

void Renderer::shutdown() {
    if (starfield_.id != 0) {
        UnloadRenderTexture(starfield_);
        starfield_.id = 0;
    }
}

void Renderer::begin_frame() {
    BeginDrawing();
    ClearBackground(BLACK);
}

void Renderer::end_frame() {
    EndDrawing();
}

void Renderer::draw_galaxy_background() {
    // Starfield is a Y-flipped framebuffer in raylib; pass negative height.
    DrawTextureRec(starfield_.texture,
        Rectangle{0, 0, static_cast<float>(starfield_.texture.width),
                  -static_cast<float>(starfield_.texture.height)},
        Vector2{0, 0}, WHITE);
}

void Renderer::draw_galaxy(const Game& game) {
    BeginMode2D(camera_);

    // Movement arrows (under stars).
    for (auto const& s : game.ships()) {
        if (!s.alive) continue;
        if (s.dest_system == s.at_system) continue;
        if (s.owner != game.player_id()) continue;
        auto const& from = game.galaxy().system(s.from_system);
        auto const& to   = game.galaxy().system(s.dest_system);
        DrawLineEx({from.pos.x, from.pos.y}, {to.pos.x, to.pos.y}, 1.5f,
                   Color{120, 200, 255, 90});
    }

    // Stars.
    for (auto const& sys : game.galaxy().systems()) {
        bool seen = game.can_player_see(sys.id);
        float r = 7.0f;
        Color c = star_glow_color(sys.color);
        if (!seen) {
            c.a = 100;
            DrawCircleV({sys.pos.x, sys.pos.y}, r, c);
        } else {
            draw_star_at(sys.pos, sys.color, r);
        }

        // Owned indicator ring.
        EmpireId owner = NO_EMPIRE;
        for (PlanetId pid : sys.planets) {
            auto const& p = game.galaxy().planet(pid);
            if (p.owner != NO_EMPIRE) { owner = p.owner; break; }
        }
        if (owner != NO_EMPIRE && seen) {
            Color ring = color_for_empire(owner, game);
            DrawCircleLinesV({sys.pos.x, sys.pos.y}, r + 5.0f, ring);
            DrawCircleLinesV({sys.pos.x, sys.pos.y}, r + 6.0f, ring);
        }

        // Name label.
        if (seen) {
            DrawTextEx(GetFontDefault(), sys.name.c_str(),
                       {sys.pos.x - MeasureText(sys.name.c_str(), 12) * 0.5f,
                        sys.pos.y + r + 4.0f},
                       12.0f, 1.0f, Color{200, 220, 240, 230});
        }
    }

    EndMode2D();
}

void Renderer::draw_ship_layer(const Game& game) {
    BeginMode2D(camera_);

    for (auto const& s : game.ships()) {
        if (!s.alive) continue;
        Color c = color_for_empire(s.owner, game);

        Vec2f p = s.pos;
        // Tiny ship icon: triangle pointed toward destination.
        Vec2f dir{1, 0};
        if (s.dest_system != NO_SYSTEM && s.dest_system != s.at_system) {
            auto const& d = game.galaxy().system(s.dest_system);
            float dx = d.pos.x - p.x, dy = d.pos.y - p.y;
            float len = std::sqrt(dx*dx + dy*dy);
            if (len > 0.01f) { dir = {dx/len, dy/len}; }
        }
        float size = 5.0f;
        Vec2f tip = {p.x + dir.x*size, p.y + dir.y*size};
        Vec2f left  = {p.x - dir.x*size + dir.y*size*0.7f,
                       p.y - dir.y*size - dir.x*size*0.7f};
        Vec2f right = {p.x - dir.x*size - dir.y*size*0.7f,
                       p.y - dir.y*size + dir.x*size*0.7f};
        DrawTriangle({tip.x, tip.y}, {left.x, left.y}, {right.x, right.y}, c);
    }

    EndMode2D();
}

Vec2f Renderer::world_to_screen(Vec2f w) const {
    Vector2 s = GetWorldToScreen2D({w.x, w.y}, camera_);
    return {s.x, s.y};
}
Vec2f Renderer::screen_to_world(Vec2f s) const {
    Vector2 w = GetScreenToWorld2D({s.x, s.y}, camera_);
    return {w.x, w.y};
}

Color Renderer::color_for_empire(EmpireId id, const Game& game) const {
    if (id == NO_EMPIRE) return GRAY;
    auto const& e = game.empire(id);
    return race_def(e.race).color;
}
Color Renderer::color_for_star(StarColor sc) const { return star_glow_color(sc); }
Color Renderer::color_for_climate(PlanetClimate c) const {
    switch (c) {
        case PlanetClimate::Toxic:    return Color{120, 200, 60, 255};
        case PlanetClimate::Radiated: return Color{180, 220, 80, 255};
        case PlanetClimate::Barren:   return Color{170, 150, 130, 255};
        case PlanetClimate::Desert:   return Color{210, 170, 100, 255};
        case PlanetClimate::Tundra:   return Color{200, 220, 230, 255};
        case PlanetClimate::Ocean:    return Color{60, 130, 220, 255};
        case PlanetClimate::Swamp:    return Color{120, 140, 90, 255};
        case PlanetClimate::Arid:     return Color{210, 190, 130, 255};
        case PlanetClimate::Terran:   return Color{90, 200, 110, 255};
        case PlanetClimate::Gaia:     return Color{120, 230, 90, 255};
    }
    return WHITE;
}

SystemId Renderer::hover_system_at(const Game& game, Vec2f screen_pos, float radius) const {
    Vec2f w = screen_to_world(screen_pos);
    float best_d2 = radius * radius;
    SystemId best = NO_SYSTEM;
    for (auto const& s : game.galaxy().systems()) {
        float dx = s.pos.x - w.x, dy = s.pos.y - w.y;
        float d2 = dx*dx + dy*dy;
        if (d2 < best_d2) { best_d2 = d2; best = s.id; }
    }
    return best;
}

} // namespace orion
