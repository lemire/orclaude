#pragma once
#include "core/Types.hpp"
#include <string>
#include <array>

namespace orion {

enum class HullSize : std::uint8_t { Small, Medium, Large, Huge };

inline constexpr int MAX_WEAPON_SLOTS = 4;

using DesignId = std::int32_t;
inline constexpr DesignId NO_DESIGN = -1;

struct ShipDesign {
    DesignId    id        = NO_DESIGN;
    std::string name      = "Scout";
    HullSize    hull      = HullSize::Small;
    int         speed     = 2;   // parsecs / turn
    int         attack    = 1;
    int         shield    = 0;
    int         hp        = 10;
    int         range     = 4;   // colonization / patrol range (parsecs)
    bool        is_colony = false;
    int         cost      = 50;

    // Component references (-1 = slot empty).
    int hull_id        = -1;
    int engine_id      = -1;
    int armor_id       = -1;
    int shield_id      = -1;
    int computer_id    = -1;
    std::array<int, MAX_WEAPON_SLOTS> weapons{-1, -1, -1, -1};
};

struct Ship {
    ShipId   id          = 0;
    EmpireId owner       = NO_EMPIRE;
    ShipDesign design;

    // Position is either at a system, or in transit between two systems.
    SystemId at_system   = NO_SYSTEM;
    SystemId from_system = NO_SYSTEM;
    SystemId dest_system = NO_SYSTEM;

    Vec2f    pos;
    int      turns_left  = 0;  // 0 = arrived (or stationary)
    int      hp          = 10;
    bool     alive       = true;
};

} // namespace orion
