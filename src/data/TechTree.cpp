#include "data/TechTree.hpp"
#include <algorithm>

namespace orion {

namespace {

constexpr std::array<TechDef, 38> TECHS = {{
    // Computer ----------------------------------------------------------
    { TechId::Comp_BattleScanner, TechField::Computer, 1,   0,
      "Battle Scanner",      "+1 ship combat" },
    { TechId::Comp_TargetingI,    TechField::Computer, 2,  80,
      "Targeting Computer I","+2 attack to ship designs (alt: Optronic)" },
    { TechId::Comp_OptronicII,    TechField::Computer, 2,  80,
      "Optronic Computer",   "+10% production (alt: Targeting I)" },
    { TechId::Comp_TargetingII,   TechField::Computer, 3, 200,
      "Targeting Computer II","+3 attack to ship designs (alt: Positronic)" },
    { TechId::Comp_PositronicII,  TechField::Computer, 3, 200,
      "Positronic Computer", "+20% research (alt: Targeting II)" },
    { TechId::Comp_NeuralScanner, TechField::Computer, 4, 450,
      "Neural Scanner",      "Reveals all known systems (alt: HoloSim)" },
    { TechId::Comp_HoloSim,       TechField::Computer, 4, 450,
      "Holographic Sim",     "+15% ship combat (alt: Neural Scanner)" },

    // Construction ------------------------------------------------------
    { TechId::Cons_ReinforceHull, TechField::Construction, 1,   0,
      "Reinforced Hull",     "+2 hp per hull size" },
    { TechId::Cons_TitaniumArmor, TechField::Construction, 2, 100,
      "Titanium Armor",      "+5 hp to ship designs (alt: Auto. Factory)" },
    { TechId::Cons_AutomatedFactory,TechField::Construction,2,100,
      "Automated Factory",   "+25% factory output (alt: Titanium Armor)" },
    { TechId::Cons_ZortriumArmor, TechField::Construction, 3, 250,
      "Zortrium Armor",      "+10 hp to ship designs (alt: Robotic Factory II)" },
    { TechId::Cons_RobotFactoryII,TechField::Construction, 3, 250,
      "Robotic Factory II",  "+50% factory output (alt: Zortrium Armor)" },

    // Force Fields ------------------------------------------------------
    { TechId::FF_DeflectorI,      TechField::ForceFields, 1,   0,
      "Deflector Shield I",  "Ships gain shield 1" },
    { TechId::FF_DeflectorII,     TechField::ForceFields, 2, 120,
      "Deflector Shield II", "Ships gain shield 2 (alt: Class III)" },
    { TechId::FF_ClassIIIShield,  TechField::ForceFields, 2, 120,
      "Class III Shield",    "Ships gain shield 3 (alt: Deflector II)" },
    { TechId::FF_ClassVShield,    TechField::ForceFields, 3, 280,
      "Class V Shield",      "Ships gain shield 5 (alt: Planetary Shield)" },
    { TechId::FF_PlanetaryShield, TechField::ForceFields, 3, 280,
      "Planetary Shield",    "Colonies +2 defense vs bombing (alt: Class V)" },
    { TechId::FF_PersonalShield,  TechField::ForceFields, 4, 500,
      "Personal Shield",     "Ground combat +25%" },

    // Planetology -------------------------------------------------------
    { TechId::Plan_SoilEnrichment,TechField::Planetology, 1,   0,
      "Soil Enrichment",     "+10% population growth" },
    { TechId::Plan_AtmospheresTerr,TechField::Planetology,2, 150,
      "Atmospheric Terraform","Toxic/Radiated become Barren (alt: Terraforming I)" },
    { TechId::Plan_TerraformingI, TechField::Planetology, 2, 150,
      "Terraforming I",      "+10 max population per colony (alt: Atmosphere)" },
    { TechId::Plan_BioToxin,      TechField::Planetology, 3, 300,
      "Bio Toxin",           "Bomb damage +1 (alt: Death Spore II)" },
    { TechId::Plan_DeathSporeII,  TechField::Planetology, 3, 300,
      "Death Spore II",      "Bomb damage +3 (alt: Bio Toxin)" },

    // Propulsion --------------------------------------------------------
    { TechId::Prop_NuclearEngines,TechField::Propulsion, 1,   0,
      "Nuclear Engines",     "Ship speed 2, range 4" },
    { TechId::Prop_FusionDrives,  TechField::Propulsion, 2, 100,
      "Fusion Drives",       "Ship speed 3 (alt: Impulse)" },
    { TechId::Prop_ImpulseDrives, TechField::Propulsion, 2, 100,
      "Impulse Drives",      "Ship speed 4, +1 attack (alt: Fusion)" },
    { TechId::Prop_IonDrives,     TechField::Propulsion, 3, 250,
      "Ion Drives",          "Ship speed 5 (alt: Range Booster I)" },
    { TechId::Prop_RangeBoosterI, TechField::Propulsion, 3, 250,
      "Range Booster I",     "+2 fleet range (alt: Ion Drives)" },
    { TechId::Prop_RangeBoosterII,TechField::Propulsion, 4, 450,
      "Range Booster II",    "+4 fleet range" },

    // Weapon ------------------------------------------------------------
    { TechId::Wpn_Laser,          TechField::Weapon, 1,   0,
      "Laser Cannon",        "Beam, atk 2, cost 5" },
    { TechId::Wpn_HeavyLaser,     TechField::Weapon, 2, 100,
      "Heavy Laser",         "Beam, atk 3, cost 12 (alt: Neutron Pellet)" },
    { TechId::Wpn_NeutronPellet,  TechField::Weapon, 2, 100,
      "Neutron Pellet Gun",  "Kinetic, atk 4, cost 15 (alt: Heavy Laser)" },
    { TechId::Wpn_IonCannon,      TechField::Weapon, 3, 240,
      "Ion Cannon",          "Beam, atk 6, cost 22 (alt: Mass Driver)" },
    { TechId::Wpn_MassDriver,     TechField::Weapon, 3, 240,
      "Mass Driver",         "Kinetic, atk 7, cost 26 (alt: Ion / Gauss)" },
    { TechId::Wpn_GaussAutocannon,TechField::Weapon, 3, 240,
      "Gauss Autocannon",    "Kinetic, atk 5x2 burst, cost 30 (alt: Ion / Mass)" },
    { TechId::Wpn_FusionBeam,     TechField::Weapon, 4, 480,
      "Fusion Beam",         "Beam, atk 10, cost 45 (alt: Phasor)" },
    { TechId::Wpn_PhasorCannon,   TechField::Weapon, 4, 480,
      "Phasor Cannon",       "Beam, atk 12, ignores 1 shield, cost 55 (alt: Fusion)" },
}};

} // namespace

std::span<const TechDef> all_techs() { return std::span<const TechDef>(TECHS); }

const TechDef& tech_def(TechId id) {
    auto it = std::find_if(TECHS.begin(), TECHS.end(),
                           [id](TechDef const& t){ return t.id == id; });
    return *it; // assume valid
}

std::vector<TechId> choices_at(TechField f, int tier) {
    std::vector<TechId> r;
    for (auto const& t : TECHS)
        if (t.field == f && t.tier == tier) r.push_back(t.id);
    return r;
}

int next_tier_for(TechField f, std::span<const TechId> researched) {
    // The lowest tier where the empire hasn't researched ANY tech of this field.
    int max_seen = 0;
    for (TechId id : researched) {
        auto const& d = tech_def(id);
        if (d.field == f && d.tier > max_seen) max_seen = d.tier;
    }
    return max_seen + 1;
}

bool tier_has_choice(TechField f, int tier) {
    return choices_at(f, tier).size() > 1;
}

const char* field_unlock_summary(TechId id) {
    return tech_def(id).description;
}

} // namespace orion
