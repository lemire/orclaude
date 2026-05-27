#include "data/ShipComponents.hpp"
#include <algorithm>
#include <array>
#include <vector>

namespace orion {

namespace {

// id, kind, name, prereq, cost, speed, attack, shield, hp, range, accuracy.
constexpr std::array<CompDef, 27> COMPS = {{
    // Hulls. Stats: hp = base hp, attack/shield = slots-style budget if we expanded.
    { 1, CompKind::Hull, "Small Hull",   TechId::None, 30,  0, 0, 0, 10, 0, 0 },
    { 2, CompKind::Hull, "Medium Hull",  TechId::None, 90,  0, 0, 0, 25, 0, 0 },
    { 3, CompKind::Hull, "Large Hull",   TechId::Cons_ZortriumArmor, 240, 0, 0, 0, 60, 0, 0 },
    { 4, CompKind::Hull, "Huge Hull",    TechId::Cons_ZortriumArmor, 500, 0, 0, 0, 120, 0, 0 },

    // Engines.
    { 10, CompKind::Engine, "Nuclear Drives", TechId::None,                 20, 2, 0, 0, 0, 4, 0 },
    { 11, CompKind::Engine, "Fusion Drives",  TechId::Prop_FusionDrives,    40, 3, 0, 0, 0, 4, 0 },
    { 12, CompKind::Engine, "Impulse Drives", TechId::Prop_ImpulseDrives,   45, 4, 1, 0, 0, 4, 0 },
    { 13, CompKind::Engine, "Ion Drives",     TechId::Prop_IonDrives,       70, 5, 0, 0, 0, 5, 0 },

    // Weapons.
    { 20, CompKind::Weapon, "Laser",          TechId::Wpn_Laser,             5, 0, 2, 0, 0, 0, 0 },
    { 21, CompKind::Weapon, "Heavy Laser",    TechId::Wpn_HeavyLaser,       12, 0, 3, 0, 0, 0, 0 },
    { 22, CompKind::Weapon, "Neutron Pellet", TechId::Wpn_NeutronPellet,    15, 0, 4, 0, 0, 0, 0 },
    { 23, CompKind::Weapon, "Ion Cannon",     TechId::Wpn_IonCannon,        22, 0, 6, 0, 0, 0, 0 },
    { 24, CompKind::Weapon, "Mass Driver",    TechId::Wpn_MassDriver,       26, 0, 7, 0, 0, 0, 0 },
    { 25, CompKind::Weapon, "Gauss Autocannon",TechId::Wpn_GaussAutocannon, 30, 0, 5, 0, 0, 0, 0 },
    { 26, CompKind::Weapon, "Fusion Beam",    TechId::Wpn_FusionBeam,       45, 0,10, 0, 0, 0, 0 },
    { 27, CompKind::Weapon, "Phasor Cannon",  TechId::Wpn_PhasorCannon,     55, 0,12, 0, 0, 0, 0 },

    // Shields.
    { 30, CompKind::Shield, "No Shields",       TechId::None,              0, 0, 0, 0, 0, 0, 0 },
    { 31, CompKind::Shield, "Deflector I",      TechId::FF_DeflectorI,     15, 0, 0, 1, 0, 0, 0 },
    { 32, CompKind::Shield, "Deflector II",     TechId::FF_DeflectorII,    35, 0, 0, 2, 0, 0, 0 },
    { 33, CompKind::Shield, "Class III Shield", TechId::FF_ClassIIIShield, 50, 0, 0, 3, 0, 0, 0 },
    { 34, CompKind::Shield, "Class V Shield",   TechId::FF_ClassVShield,   90, 0, 0, 5, 0, 0, 0 },

    // Armor.
    { 40, CompKind::Armor, "Standard Armor",   TechId::None,                  0, 0, 0, 0, 0, 0, 0 },
    { 41, CompKind::Armor, "Reinforced Hull",  TechId::Cons_ReinforceHull,   10, 0, 0, 0, 5, 0, 0 },
    { 42, CompKind::Armor, "Titanium Armor",   TechId::Cons_TitaniumArmor,   25, 0, 0, 0, 10, 0, 0 },
    { 43, CompKind::Armor, "Zortrium Armor",   TechId::Cons_ZortriumArmor,   60, 0, 0, 0, 25, 0, 0 },

    // Computers (give attack accuracy bonus).
    { 50, CompKind::Computer, "Battle Scanner",   TechId::Comp_BattleScanner,    0, 0, 1, 0, 0, 0, 1 },
    { 51, CompKind::Computer, "Targeting I",      TechId::Comp_TargetingI,      15, 0, 2, 0, 0, 0, 2 },
}};

} // namespace

std::span<const CompDef> all_components() { return std::span<const CompDef>(COMPS); }

const CompDef& component_def(int id) {
    auto it = std::find_if(COMPS.begin(), COMPS.end(),
                           [id](CompDef const& c){ return c.id == id; });
    return *it;
}

std::vector<const CompDef*> available_components(CompKind kind, std::span<const TechId> researched) {
    std::vector<const CompDef*> out;
    for (auto const& c : COMPS) {
        if (c.kind != kind) continue;
        if (c.prereq == TechId::None) { out.push_back(&c); continue; }
        for (TechId rt : researched) {
            if (rt == c.prereq) { out.push_back(&c); break; }
        }
    }
    return out;
}

std::vector<const CompDef*> unlocked_by(TechId id) {
    std::vector<const CompDef*> out;
    for (auto const& c : COMPS) if (c.prereq == id) out.push_back(&c);
    return out;
}

} // namespace orion
