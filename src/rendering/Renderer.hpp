#pragma once
#include "core/Game.hpp"
#include "raylib.h"

namespace orion {

class Renderer {
public:
    void init(int width, int height);
    void shutdown();

    void begin_frame();
    void end_frame();

    void draw_galaxy_background();
    void draw_galaxy(const Game& game);
    void draw_ship_layer(const Game& game);

    // World <-> screen with pan/zoom.
    Vec2f world_to_screen(Vec2f w) const;
    Vec2f screen_to_world(Vec2f s) const;

    Camera2D& camera() { return camera_; }

    Color color_for_empire(EmpireId id, const Game& game) const;
    Color color_for_star(StarColor sc) const;
    Color color_for_climate(PlanetClimate c) const;

    SystemId hover_system_at(const Game& game, Vec2f screen_pos, float radius = 18.0f) const;

    int screen_width()  const { return screen_w_; }
    int screen_height() const { return screen_h_; }

private:
    int        screen_w_ = 0;
    int        screen_h_ = 0;
    Camera2D   camera_{};
    // Procedural starfield background, cached in a render texture.
    RenderTexture2D starfield_{};
};

} // namespace orion
