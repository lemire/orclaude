#pragma once
#include "core/Types.hpp"
#include "data/Races.hpp"
#include "data/TechTree.hpp"
#include <string>
#include <vector>
#include <unordered_set>
#include <optional>

namespace orion {

enum class Relation : std::uint8_t {
    War, Hostile, Neutral, Peace, Allied
};

inline constexpr std::array<std::string_view, 5> RELATION_NAMES{
    "War", "Hostile", "Neutral", "Peace", "Allied"
};

struct Empire {
    EmpireId     id        = NO_EMPIRE;
    std::string  name;
    RaceId       race      = RaceId::Human;
    bool         is_player = false;
    bool         alive     = true;

    int          credits   = 100;
    int          tech_research_accum = 0;  // legacy summary counter
    int          tech_level = 1;           // derived: total researched / 6

    SystemId     home_system = NO_SYSTEM;
    PlanetId     home_planet = NO_PLANET;

    std::vector<PlanetId> colonies;
    std::vector<ShipId>   ships;
    std::unordered_set<SystemId> known_systems; // explored

    std::vector<Relation> relations; // indexed by EmpireId

    // -------- Tech research --------
    // Per-field research allocation (must sum to 100 across all 6 fields).
    std::array<int, static_cast<std::size_t>(TechField::Count)> field_alloc{
        17, 17, 16, 17, 17, 16
    };
    // Per-field accumulated RP toward the current target.
    std::array<int, static_cast<std::size_t>(TechField::Count)> field_rp{};
    // Currently chosen target tech per field. None means "needs picking".
    std::array<std::optional<TechId>, static_cast<std::size_t>(TechField::Count)> field_target{};
    std::vector<TechId> researched;
    int total_research_per_turn = 0;

    // Leader provides a percentage bonus in one stat.
    enum class LeaderKind : std::uint8_t {
        None, Scientist, Industrialist, Trader, Admiral, Diplomat, Spymaster
    };
    LeaderKind   leader_kind = LeaderKind::None;
    std::string  leader_name;

    // Espionage: spies trained by this empire, and spies assigned to each target empire.
    int spies_total = 0;                  // total trained
    int spies_training = 0;               // queued (becomes 1 each turn at cost 50)
    std::vector<int> spies_assigned;      // size = number of empires; sum <= spies_total

    bool has_tech(TechId id) const {
        for (TechId t : researched) if (t == id) return true;
        return false;
    }

};

inline constexpr std::array<std::string_view, 7> LEADER_KIND_NAMES{
    "None", "Scientist", "Industrialist", "Trader", "Admiral", "Diplomat", "Spymaster"
};

} // namespace orion
