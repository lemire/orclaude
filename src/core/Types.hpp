#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <array>

namespace orion {

using EmpireId = std::int16_t;
using PlanetId = std::int32_t;
using SystemId = std::int32_t;
using ShipId   = std::int32_t;
using TurnId   = std::int32_t;

inline constexpr EmpireId NO_EMPIRE = -1;
inline constexpr PlanetId NO_PLANET = -1;
inline constexpr SystemId NO_SYSTEM = -1;

struct Vec2f { float x = 0.0f; float y = 0.0f; };

enum class PlanetSize : std::uint8_t {
    Tiny, Small, Medium, Large, Huge
};
inline constexpr std::array<std::string_view, 5> PLANET_SIZE_NAMES{
    "Tiny", "Small", "Medium", "Large", "Huge"
};
inline constexpr std::array<int, 5> PLANET_SIZE_MAX_POP{ 25, 40, 60, 80, 100 };

enum class PlanetClimate : std::uint8_t {
    Toxic, Radiated, Barren, Desert, Tundra, Ocean, Swamp, Arid, Terran, Gaia
};
inline constexpr std::array<std::string_view, 10> CLIMATE_NAMES{
    "Toxic", "Radiated", "Barren", "Desert", "Tundra",
    "Ocean", "Swamp", "Arid", "Terran", "Gaia"
};
// Habitability multiplier on max population (0 = uncolonizable).
inline constexpr std::array<float, 10> CLIMATE_HABITABILITY{
    0.0f, 0.25f, 0.40f, 0.40f, 0.50f, 0.60f, 0.70f, 0.80f, 1.00f, 1.25f
};

enum class PlanetMineral : std::uint8_t {
    UltraPoor, Poor, Abundant, Rich, UltraRich
};
inline constexpr std::array<std::string_view, 5> MINERAL_NAMES{
    "Ultra Poor", "Poor", "Abundant", "Rich", "Ultra Rich"
};
inline constexpr std::array<float, 5> MINERAL_PROD_MULT{
    0.5f, 0.75f, 1.0f, 1.5f, 2.0f
};

enum class PlanetGravity : std::uint8_t {
    LowG, NormalG, HighG
};
inline constexpr std::array<std::string_view, 3> GRAVITY_NAMES{
    "Low G", "Normal G", "High G"
};

enum class StarColor : std::uint8_t {
    Red, Orange, Yellow, White, Blue, Brown
};
inline constexpr std::array<std::string_view, 6> STAR_COLOR_NAMES{
    "Red", "Orange", "Yellow", "White", "Blue", "Brown"
};

// Classic MoO production sliders. All four sum to 100.
struct ColonyAllocation {
    int ship   = 0;
    int def    = 0;
    int ind    = 50;
    int eco    = 25;
    int tech   = 25;

    int total() const noexcept { return ship + def + ind + eco + tech; }
    void normalize_to_100() noexcept;
};

struct Resources {
    int food       = 0;
    int production = 0;
    int research   = 0;
    int credits    = 0;
};

} // namespace orion
