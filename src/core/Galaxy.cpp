#include "core/Galaxy.hpp"
#include <cmath>
#include <array>
#include <algorithm>

namespace orion {

namespace {

constexpr std::array<const char*, 64> STAR_NAMES = {
    "Sol", "Mentar", "Fieras", "Cryslon", "Kholdan", "Ursa", "Sssla", "Meklon",
    "Vega", "Altair", "Sirius", "Procyon", "Rigel", "Antares", "Deneb", "Canopus",
    "Arcturus", "Capella", "Bellatrix", "Achernar", "Polaris", "Castor", "Pollux", "Spica",
    "Aldebaran", "Mira", "Mizar", "Alkaid", "Alphard", "Algol", "Hadar", "Atria",
    "Avior", "Suhail", "Nashira", "Tarazed", "Sadr", "Atlas", "Maia", "Electra",
    "Tau Ceti", "Lyra", "Cygnus", "Draco", "Orion", "Lalande", "Ross", "Gliese",
    "Wolf", "Barnard", "Kapteyn", "Luyten", "Kruger", "Epsilon", "Gamma", "Delta",
    "Centauri", "Eridani", "Indi", "Hydri", "Reticuli", "Pavonis", "Arae", "Lupus"
};

PlanetSize roll_planet_size(Rng& rng) {
    int r = rng.int_range(0, 99);
    if (r < 10) return PlanetSize::Tiny;
    if (r < 30) return PlanetSize::Small;
    if (r < 70) return PlanetSize::Medium;
    if (r < 90) return PlanetSize::Large;
    return PlanetSize::Huge;
}

PlanetClimate roll_planet_climate(Rng& rng, StarColor star) {
    // Hotter / bluer stars are more hostile.
    int bias = 0;
    switch (star) {
        case StarColor::Red:    bias = -1; break;
        case StarColor::Orange: bias = 0;  break;
        case StarColor::Yellow: bias = 1;  break;
        case StarColor::White:  bias = 0;  break;
        case StarColor::Blue:   bias = -2; break;
        case StarColor::Brown:  bias = -2; break;
    }
    int r = rng.int_range(0, 99) + bias * 10;
    if (r < 5)  return PlanetClimate::Toxic;
    if (r < 15) return PlanetClimate::Radiated;
    if (r < 25) return PlanetClimate::Barren;
    if (r < 35) return PlanetClimate::Desert;
    if (r < 45) return PlanetClimate::Tundra;
    if (r < 55) return PlanetClimate::Ocean;
    if (r < 65) return PlanetClimate::Swamp;
    if (r < 75) return PlanetClimate::Arid;
    if (r < 95) return PlanetClimate::Terran;
    return PlanetClimate::Gaia;
}

PlanetMineral roll_minerals(Rng& rng) {
    int r = rng.int_range(0, 99);
    if (r < 10) return PlanetMineral::UltraPoor;
    if (r < 30) return PlanetMineral::Poor;
    if (r < 70) return PlanetMineral::Abundant;
    if (r < 90) return PlanetMineral::Rich;
    return PlanetMineral::UltraRich;
}

PlanetGravity roll_gravity(Rng& rng, PlanetSize size) {
    int r = rng.int_range(0, 99);
    if (size == PlanetSize::Huge   && r < 80) return PlanetGravity::HighG;
    if (size == PlanetSize::Large  && r < 40) return PlanetGravity::HighG;
    if (size == PlanetSize::Tiny   && r < 40) return PlanetGravity::LowG;
    if (size == PlanetSize::Small  && r < 20) return PlanetGravity::LowG;
    return PlanetGravity::NormalG;
}

StarColor roll_star_color(Rng& rng) {
    int r = rng.int_range(0, 99);
    if (r < 30) return StarColor::Yellow;
    if (r < 50) return StarColor::Orange;
    if (r < 65) return StarColor::Red;
    if (r < 80) return StarColor::White;
    if (r < 92) return StarColor::Blue;
    return StarColor::Brown;
}

} // namespace

void Galaxy::generate(const GalaxyGenParams& params) {
    systems_.clear();
    planets_.clear();

    Rng rng(params.seed ? params.seed : std::random_device{}());

    const int n = static_cast<int>(params.size);
    systems_.reserve(static_cast<std::size_t>(n));

    // Poisson-disk-ish star placement (rejection sampling).
    const float margin = 60.0f;
    const float min_d2 = params.min_dist * params.min_dist;
    int attempts = 0;
    const int max_attempts = 20000;

    while (static_cast<int>(systems_.size()) < n && attempts < max_attempts) {
        ++attempts;
        Vec2f p{
            rng.float_range(margin, params.width  - margin),
            rng.float_range(margin, params.height - margin)
        };
        bool ok = true;
        for (auto const& s : systems_) {
            float dx = s.pos.x - p.x;
            float dy = s.pos.y - p.y;
            if (dx * dx + dy * dy < min_d2) { ok = false; break; }
        }
        if (!ok) continue;

        StarSystem sys;
        sys.id  = static_cast<SystemId>(systems_.size());
        sys.pos = p;
        sys.color = roll_star_color(rng);
        sys.name  = STAR_NAMES[sys.id % STAR_NAMES.size()];
        if (sys.id >= static_cast<SystemId>(STAR_NAMES.size())) {
            sys.name += " " + std::to_string(1 + sys.id / static_cast<SystemId>(STAR_NAMES.size()));
        }

        int nplanets = rng.int_range(1, 4);
        for (int i = 0; i < nplanets; ++i) {
            Planet pl;
            pl.id        = static_cast<PlanetId>(planets_.size());
            pl.system_id = sys.id;
            pl.size      = roll_planet_size(rng);
            pl.climate   = roll_planet_climate(rng, sys.color);
            pl.mineral   = roll_minerals(rng);
            pl.gravity   = roll_gravity(rng, pl.size);
            pl.name      = sys.name + " " + std::string(1, static_cast<char>('I' + i));
            sys.planets.push_back(pl.id);
            planets_.push_back(std::move(pl));
        }

        systems_.push_back(std::move(sys));
    }
}

float Galaxy::distance(SystemId a, SystemId b) const {
    const auto& sa = system(a);
    const auto& sb = system(b);
    float dx = sa.pos.x - sb.pos.x;
    float dy = sa.pos.y - sb.pos.y;
    return std::sqrt(dx * dx + dy * dy);
}

int Galaxy::travel_turns(SystemId a, SystemId b, int speed) const {
    if (a == b || speed <= 0) return 0;
    // 1 parsec per 100 px, 1 turn per parsec at speed 1.
    float pc = distance(a, b) / 100.0f;
    int turns = static_cast<int>(std::ceil(pc / static_cast<float>(speed)));
    return std::max(turns, 1);
}

} // namespace orion
