#pragma once
#include "core/Types.hpp"
#include "entities/Ship.hpp"
#include <string>
#include <array>
#include <string_view>

namespace orion {

struct Planet;
struct Empire;

struct BuildOrder {
    enum Kind : std::uint8_t { None, ColonyShip, Scout, Frigate, Destroyer, Custom };
    Kind     kind     = None;
    DesignId design   = NO_DESIGN;   // valid when kind == Custom
    int      progress = 0;
    int      cost     = 0;
};

inline constexpr std::array<std::string_view, 6> BUILD_KIND_NAMES{
    "(idle)", "Colony Ship", "Scout", "Frigate", "Destroyer", "Custom Design"
};
inline constexpr std::array<int, 6> BUILD_KIND_COSTS{
    0, 250, 50, 100, 200, 0
};

struct Colony {
    PlanetId          id            = NO_PLANET;     // == planet id, 1:1
    EmpireId          owner         = NO_EMPIRE;
    float             population    = 1.0f;          // millions
    ColonyAllocation  alloc;
    BuildOrder        building;
    int               factories     = 0;
    int               waste         = 0;
    bool              auto_build    = true;

    // Computed each turn, cached for UI.
    int               last_food          = 0;
    int               last_production    = 0;
    int               last_research      = 0;
    int               last_credits       = 0;
    int               max_population     = 60;
};

} // namespace orion
