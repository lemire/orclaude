#include "entities/Planet.hpp"

namespace orion {

int Planet::max_population_for(const RaceDef& race) const noexcept {
    int base = PLANET_SIZE_MAX_POP[static_cast<std::size_t>(size)];
    float habit = race.hostile_friendly
        ? 1.0f
        : CLIMATE_HABITABILITY[static_cast<std::size_t>(climate)];
    if (habit <= 0.0f) return 0;
    return static_cast<int>(static_cast<float>(base) * habit);
}

bool Planet::colonizable_by(const RaceDef& race) const noexcept {
    if (climate == PlanetClimate::Toxic) return false;
    if (race.hostile_friendly) return true;
    return CLIMATE_HABITABILITY[static_cast<std::size_t>(climate)] > 0.0f;
}

float Planet::production_multiplier() const noexcept {
    return MINERAL_PROD_MULT[static_cast<std::size_t>(mineral)];
}

} // namespace orion
