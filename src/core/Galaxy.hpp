#pragma once
#include "core/Types.hpp"
#include "entities/Planet.hpp"
#include "utils/Random.hpp"
#include <vector>

namespace orion {

enum class GalaxySize : std::uint8_t { Small = 32, Medium = 48, Large = 70, Huge = 100 };

struct GalaxyGenParams {
    GalaxySize size       = GalaxySize::Medium;
    float      min_dist   = 50.0f;   // min distance between stars (pixels for now)
    float      width      = 1200.0f;
    float      height     = 800.0f;
    std::uint64_t seed    = 0;       // 0 = random
};

class Galaxy {
public:
    Galaxy() = default;

    void generate(const GalaxyGenParams& params);
    void load_state(std::vector<StarSystem>&& systems, std::vector<Planet>&& planets) {
        systems_ = std::move(systems);
        planets_ = std::move(planets);
    }

    std::span<const StarSystem> systems() const { return systems_; }
    std::span<StarSystem>       systems()       { return systems_; }
    std::span<const Planet>     planets() const { return planets_; }
    std::span<Planet>           planets()       { return planets_; }

    const StarSystem& system(SystemId id) const { return systems_[static_cast<std::size_t>(id)]; }
    StarSystem&       system(SystemId id)       { return systems_[static_cast<std::size_t>(id)]; }

    const Planet& planet(PlanetId id) const { return planets_[static_cast<std::size_t>(id)]; }
    Planet&       planet(PlanetId id)       { return planets_[static_cast<std::size_t>(id)]; }

    float distance(SystemId a, SystemId b) const;
    int   travel_turns(SystemId a, SystemId b, int speed) const;

    // Total number of star systems.
    std::size_t star_count() const { return systems_.size(); }

private:
    std::vector<StarSystem> systems_;
    std::vector<Planet>     planets_;
};

} // namespace orion
