#pragma once
#include "data/TechTree.hpp"
#include <span>
#include <string_view>

namespace orion {

enum class CompKind : std::uint8_t {
    Hull, Engine, Weapon, Shield, Armor, Computer, Count
};

inline constexpr std::array<std::string_view, 6> COMP_KIND_NAMES{
    "Hull", "Engine", "Weapon", "Shield", "Armor", "Computer"
};

struct CompDef {
    int           id;
    CompKind      kind;
    const char*   name;
    TechId        prereq;   // None = always available
    int           cost;
    // Stat contributions (interpretation depends on kind):
    int           speed;
    int           attack;
    int           shield;
    int           hp;
    int           range;    // only for engines
    int           accuracy; // only for computers
};

std::span<const CompDef> all_components();

// Components of a given kind, filtered to those whose prereq tech is researched (None = always).
std::vector<const CompDef*> available_components(CompKind kind, std::span<const TechId> researched);

const CompDef& component_def(int id);

// Returns NEW components unlocked by acquiring a given tech (useful for log messages).
std::vector<const CompDef*> unlocked_by(TechId id);

} // namespace orion
