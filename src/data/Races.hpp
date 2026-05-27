#pragma once
#include <array>
#include <span>
#include <string_view>
#include "raylib.h"

namespace orion {

enum class RaceId : std::uint8_t {
    Human = 0, Psilon, Mrrshan, Silicoid, Klackon, Bulrathi, Sakkra, Meklar,
    Count
};

struct RaceDef {
    RaceId      id;
    const char* name;
    const char* home_planet;
    const char* trait_summary;

    // Multiplicative bonuses (1.0 = neutral).
    float production_mult   = 1.0f;
    float research_mult     = 1.0f;
    float pop_growth_mult   = 1.0f;
    float ground_combat     = 1.0f;
    float ship_combat       = 1.0f;
    float diplomacy         = 1.0f;
    float credit_mult       = 1.0f;

    // Special abilities.
    bool  pollution_immune  = false;  // Silicoid
    bool  low_g_native      = false;  // Bulrathi
    bool  hostile_friendly  = false;  // Silicoid colonize barren/desert/etc.

    Color color;
};

std::span<const RaceDef> all_races();
const RaceDef& race_def(RaceId id);

} // namespace orion
