#pragma once

namespace orion {

// Procedural audio: no asset files. Generates sounds in memory at startup.
class Audio {
public:
    void init();
    void shutdown();

    void play_click();
    void play_end_turn();
    void play_victory();
    void play_combat();

    // Call once per frame to keep the ambient drone alive.
    void update_ambient();

    void set_master_volume(float v);

private:
    bool   initialized_ = false;
    void*  click_sound_ = nullptr;       // raylib Sound* (kept as void* to hide raylib.h)
    void*  end_turn_sound_ = nullptr;
    void*  victory_sound_ = nullptr;
    void*  combat_sound_ = nullptr;
    void*  drone_stream_ = nullptr;      // raylib AudioStream* (heap)
    float  drone_phase_ = 0.0f;
};

} // namespace orion
