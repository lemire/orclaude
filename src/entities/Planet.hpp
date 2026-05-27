#pragma once
#include "core/Types.hpp"
#include "data/Races.hpp"
#include <string>
#include <vector>

namespace orion {

struct Colony; // forward

struct Planet {
    PlanetId      id           = NO_PLANET;
    SystemId      system_id    = NO_SYSTEM;
    std::string   name;
    PlanetSize    size         = PlanetSize::Medium;
    PlanetClimate climate      = PlanetClimate::Terran;
    PlanetMineral mineral      = PlanetMineral::Abundant;
    PlanetGravity gravity      = PlanetGravity::NormalG;
    int           waste        = 0;          // pollution

    EmpireId      owner        = NO_EMPIRE;
    PlanetId      colony_id    = NO_PLANET;  // index into Game::colonies, -1 if uninhabited

    int max_population_for(const RaceDef& race) const noexcept;
    bool colonizable_by(const RaceDef& race) const noexcept;
    float production_multiplier() const noexcept;
};

struct StarSystem {
    SystemId             id   = NO_SYSTEM;
    std::string          name;
    StarColor            color = StarColor::Yellow;
    Vec2f                pos;
    std::vector<PlanetId> planets;
    EmpireId             explored_by_player = NO_EMPIRE; // simplistic exploration flag
    bool                 player_scouted = false;
};

} // namespace orion
