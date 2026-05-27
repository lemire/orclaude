#include "data/Races.hpp"

namespace orion {

namespace {

const std::array<RaceDef, 8> RACES = {{
    // Humans — well-rounded, diplomacy & trade bonus.
    { RaceId::Human, "Human", "Sol",
      "+50% trade, +50% diplomacy",
      1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.5f, 1.5f,
      false, false, false, Color{120, 180, 255, 255} },

    // Psilon — research super-power.
    { RaceId::Psilon, "Psilon", "Mentar",
      "+100% research, fragile in ground combat",
      0.9f, 2.0f, 0.9f, 0.5f, 1.0f, 1.0f, 1.0f,
      false, false, false, Color{210, 120, 255, 255} },

    // Mrrshan — feline warriors.
    { RaceId::Mrrshan, "Mrrshan", "Fieras",
      "+50% ship combat, -25% diplomacy",
      1.0f, 0.9f, 1.0f, 1.25f, 1.5f, 0.75f, 1.0f,
      false, false, false, Color{255, 170, 70, 255} },

    // Silicoid — rock people, can colonize anything.
    { RaceId::Silicoid, "Silicoid", "Cryslon",
      "Immune to pollution, ignores climate",
      1.0f, 0.9f, 0.5f, 1.0f, 1.0f, 0.5f, 1.0f,
      true, false, true, Color{160, 160, 170, 255} },

    // Klackon — insectoid industrialists.
    { RaceId::Klackon, "Klackon", "Kholdan",
      "+50% production, -50% diplomacy",
      1.5f, 0.9f, 1.1f, 1.0f, 1.0f, 0.5f, 1.0f,
      false, false, false, Color{220, 220, 80, 255} },

    // Bulrathi — bears, ground combat & high-g.
    { RaceId::Bulrathi, "Bulrathi", "Ursa",
      "+100% ground combat, comfortable in high gravity",
      1.0f, 0.9f, 1.0f, 2.0f, 1.0f, 0.75f, 1.0f,
      false, true, false, Color{170, 110, 60, 255} },

    // Sakkra — reptilian breeders.
    { RaceId::Sakkra, "Sakkra", "Sssla",
      "+100% population growth",
      1.0f, 0.9f, 2.0f, 1.0f, 1.0f, 0.75f, 1.0f,
      false, false, false, Color{90, 200, 110, 255} },

    // Meklar — cyborgs.
    { RaceId::Meklar, "Meklar", "Meklon",
      "+50% factory output per worker",
      1.5f, 1.0f, 0.9f, 1.0f, 1.0f, 0.75f, 1.0f,
      false, false, false, Color{180, 200, 220, 255} },
}};

} // namespace

std::span<const RaceDef> all_races() {
    return std::span<const RaceDef>(RACES);
}

const RaceDef& race_def(RaceId id) {
    return RACES[static_cast<std::size_t>(id)];
}

} // namespace orion
