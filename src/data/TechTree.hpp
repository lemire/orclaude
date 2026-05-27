#pragma once
#include <array>
#include <string_view>
#include <vector>
#include <cstdint>
#include <span>

namespace orion {

enum class TechField : std::uint8_t {
    Computer, Construction, ForceFields, Planetology, Propulsion, Weapon,
    Count
};

inline constexpr std::array<std::string_view, 6> TECH_FIELD_NAMES{
    "Computer", "Construction", "Force Fields", "Planetology", "Propulsion", "Weapon"
};

// Unique id for every tech. Used as a bit/set membership key, and
// referenced by ship components etc.
enum class TechId : std::uint16_t {
    None = 0,

    // Computer
    Comp_BattleScanner   = 100,  // T1 (free start)
    Comp_TargetingI      = 110,  // T2
    Comp_TargetingII     = 111,  // T3
    Comp_OptronicII      = 120,  // T2 alt
    Comp_PositronicII    = 121,  // T3 alt
    Comp_NeuralScanner   = 130,  // T4
    Comp_HoloSim         = 131,  // T4 alt

    // Construction
    Cons_ReinforceHull   = 200,
    Cons_TitaniumArmor   = 210,
    Cons_ZortriumArmor   = 211,
    Cons_AutomatedFactory= 220,
    Cons_RobotFactoryII  = 221,

    // Force Fields
    FF_DeflectorI        = 300,
    FF_DeflectorII       = 310,
    FF_ClassIIIShield    = 311,
    FF_ClassVShield      = 312,
    FF_PlanetaryShield   = 320,
    FF_PersonalShield    = 321,

    // Planetology
    Plan_SoilEnrichment  = 400,
    Plan_AtmospheresTerr = 410,
    Plan_TerraformingI   = 411,
    Plan_BioToxin        = 420,
    Plan_DeathSporeII    = 421,

    // Propulsion
    Prop_NuclearEngines  = 500,  // speed 2
    Prop_FusionDrives    = 510,  // speed 3
    Prop_ImpulseDrives   = 511,  // speed 4 (alt)
    Prop_IonDrives       = 520,  // speed 5
    Prop_RangeBoosterI   = 530,
    Prop_RangeBoosterII  = 531,

    // Weapon
    Wpn_Laser            = 600,
    Wpn_HeavyLaser       = 610,
    Wpn_NeutronPellet    = 611,
    Wpn_IonCannon        = 620,
    Wpn_MassDriver       = 621,
    Wpn_GaussAutocannon  = 622,
    Wpn_FusionBeam       = 630,
    Wpn_PhasorCannon     = 631,
};

struct TechDef {
    TechId      id;
    TechField   field;
    int         tier;        // 1..N
    int         rp_cost;
    const char* name;
    const char* description;
};

std::span<const TechDef> all_techs();
const TechDef& tech_def(TechId id);

// Available techs at a given field+tier (choose one), filtered by what's already researched.
std::vector<TechId> choices_at(TechField f, int tier);

// Which tier is the empire currently working on for a given field?
// (i.e., the lowest tier where there is no researched tech.)
int  next_tier_for(TechField f, std::span<const TechId> researched);
bool tier_has_choice(TechField f, int tier);

const char* field_unlock_summary(TechId id);

} // namespace orion
