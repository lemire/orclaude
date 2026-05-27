#pragma once
#include "core/Galaxy.hpp"
#include "core/Empire.hpp"
#include "entities/Ship.hpp"
#include "entities/Colony.hpp"
#include "utils/Random.hpp"
#include <vector>
#include <string>
#include <span>
#include <optional>

namespace orion {

struct GameStartParams {
    GalaxySize    galaxy_size    = GalaxySize::Medium;
    int           galaxy_density = 1;          // 0=sparse, 1=normal, 2=dense
    RaceId        player_race    = RaceId::Human;
    int           num_ai         = 3;
    std::uint64_t seed           = 0;
};

class Game {
public:
    void new_game(const GameStartParams& params);

    Galaxy&       galaxy()       { return galaxy_; }
    const Galaxy& galaxy() const { return galaxy_; }

    std::span<Empire>       empires()       { return empires_; }
    std::span<const Empire> empires() const { return empires_; }

    std::span<Ship>         ships()         { return ships_; }
    std::span<const Ship>   ships() const   { return ships_; }

    std::span<Colony>       colonies()       { return colonies_; }
    std::span<const Colony> colonies() const { return colonies_; }

    Empire&       empire(EmpireId id)       { return empires_[static_cast<std::size_t>(id)]; }
    const Empire& empire(EmpireId id) const { return empires_[static_cast<std::size_t>(id)]; }

    Ship*       find_ship(ShipId id);
    const Ship* find_ship(ShipId id) const;

    Colony*       colony_for_planet(PlanetId pid);
    const Colony* colony_for_planet(PlanetId pid) const;

    EmpireId player_id() const { return player_id_; }
    TurnId   turn() const      { return turn_; }

    // Issue an order: move a ship to a destination system.
    void order_move(ShipId ship, SystemId dest);

    // Issue an order: colonize current system with a colony ship.
    bool order_colonize(ShipId ship);

    // Build orders on a colony.
    void set_build_order(PlanetId planet, BuildOrder::Kind kind);
    void set_build_design(PlanetId planet, DesignId design);

    // Custom designs (per-empire). Returns the new design id.
    DesignId add_custom_design(EmpireId owner, ShipDesign d);
    std::span<const ShipDesign> designs_of(EmpireId owner) const;

    // Research target selection.
    void set_research_target(EmpireId emp, TechField field, TechId target);

    // Diplomacy player actions.
    void declare_war(EmpireId by, EmpireId against);
    void offer_peace(EmpireId by, EmpireId to);
    void offer_tribute(EmpireId by, EmpireId to, int credits);

    // Advance one turn.
    void end_turn();

    // Helpers for UI.
    bool can_player_see(SystemId s) const;

    const ShipDesign& design_for(BuildOrder::Kind kind) const;
    const ShipDesign* design_by_id(EmpireId owner, DesignId id) const;

    // Per-combat reports queued for the player; UI clears as it consumes them.
    struct CombatReport {
        std::string title;
        std::vector<std::string> lines;
    };
    std::vector<CombatReport>& combat_reports() { return combat_reports_; }

    // --- Victory / game-over ---
    enum class Victory : std::uint8_t {
        None, MilitaryWin, MilitaryLoss, TechnologyWin, DiplomaticWin, ScoreWin, Timeout
    };
    Victory     victory() const { return victory_; }
    EmpireId    victor()  const { return victor_id_; }
    std::string victory_reason() const { return victory_reason_; }

    // --- Espionage ---
    void train_spy(EmpireId emp);                  // queues 1 spy at 50cr
    void set_spy_target(EmpireId emp, EmpireId target, int count);

    // Status text for current turn — last events for the player.
    const std::vector<std::string>& events() const { return events_; }

    Rng& rng() { return rng_; }

    // Save/load access.
    friend bool save_game(const Game& game, const std::string& path, std::string* err);
    friend bool load_game(Game& game, const std::string& path, std::string* err);

private:
    void update_colony_production(Colony& c, const Planet& p, const Empire& owner);
    void update_ship_movement(Ship& s);
    void run_ai_turn(Empire& e);
    void check_combat_at(SystemId s);
    void update_research(Empire& e, int total_rp);
    void complete_tech(Empire& e, TechId id);
    void update_espionage();
    void roll_random_events();
    void check_victory();
    void assign_leader(Empire& e);

    ShipId spawn_ship(EmpireId owner, BuildOrder::Kind kind, SystemId at);
    ShipId spawn_ship_from_design(EmpireId owner, const ShipDesign& d, SystemId at);

    Galaxy              galaxy_;
    std::vector<Empire> empires_;
    std::vector<Ship>   ships_;
    std::vector<Colony> colonies_;

    EmpireId            player_id_ = 0;
    TurnId              turn_      = 1;
    ShipId              next_ship_id_ = 1;
    Rng                 rng_;

    std::vector<std::string> events_;
    std::vector<std::vector<ShipDesign>> designs_per_empire_;
    std::vector<CombatReport> combat_reports_;
    DesignId next_design_id_ = 1000;

    Victory     victory_ = Victory::None;
    EmpireId    victor_id_ = NO_EMPIRE;
    std::string victory_reason_;
};

} // namespace orion
