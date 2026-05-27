#include "core/Game.hpp"
#include "data/ShipComponents.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <unordered_map>

namespace orion {

namespace {

const ShipDesign SCOUT_DESIGN{
    .name="Scout",       .hull=HullSize::Small,  .speed=3, .attack=1, .shield=0, .hp=8,  .range=6, .is_colony=false, .cost=50
};
const ShipDesign COLONY_DESIGN{
    .name="Colony Ship", .hull=HullSize::Medium, .speed=1, .attack=0, .shield=1, .hp=20, .range=4, .is_colony=true,  .cost=250
};
const ShipDesign FRIGATE_DESIGN{
    .name="Frigate",     .hull=HullSize::Small,  .speed=2, .attack=3, .shield=1, .hp=20, .range=4, .is_colony=false, .cost=100
};
const ShipDesign DESTROYER_DESIGN{
    .name="Destroyer",   .hull=HullSize::Medium, .speed=2, .attack=6, .shield=2, .hp=40, .range=4, .is_colony=false, .cost=200
};
const ShipDesign NULL_DESIGN{};

} // namespace

const ShipDesign& Game::design_for(BuildOrder::Kind kind) const {
    switch (kind) {
        case BuildOrder::Scout:      return SCOUT_DESIGN;
        case BuildOrder::ColonyShip: return COLONY_DESIGN;
        case BuildOrder::Frigate:    return FRIGATE_DESIGN;
        case BuildOrder::Destroyer:  return DESTROYER_DESIGN;
        default:                     return NULL_DESIGN;
    }
}

void Game::new_game(const GameStartParams& params) {
    rng_ = Rng(params.seed ? params.seed : std::random_device{}());
    empires_.clear();
    ships_.clear();
    colonies_.clear();
    events_.clear();
    designs_per_empire_.clear();
    combat_reports_.clear();
    turn_ = 1;
    next_ship_id_ = 1;
    next_design_id_ = 1000;

    GalaxyGenParams gp;
    gp.size = params.galaxy_size;
    switch (params.galaxy_density) {
        case 0: gp.min_dist = 80.0f; break;  // Sparse
        case 2: gp.min_dist = 35.0f; break;  // Dense
        default: gp.min_dist = 50.0f; break; // Normal
    }
    gp.seed = static_cast<std::uint64_t>(rng_.engine()());
    galaxy_.generate(gp);

    // Create empires.
    int total_empires = 1 + params.num_ai;
    empires_.reserve(static_cast<std::size_t>(total_empires));

    auto races = all_races();

    for (int i = 0; i < total_empires; ++i) {
        Empire e;
        e.id = static_cast<EmpireId>(i);
        e.is_player = (i == 0);
        e.race = (i == 0) ? params.player_race
                          : races[static_cast<std::size_t>(rng_.int_range(0, static_cast<int>(races.size()) - 1))].id;
        const auto& rdef = race_def(e.race);
        e.name = e.is_player ? "Player " + std::string(rdef.name) : std::string(rdef.name) + " Empire";
        empires_.push_back(std::move(e));
    }
    player_id_ = 0;

    // Initialize relations matrix.
    for (auto& e : empires_) {
        e.relations.assign(empires_.size(), Relation::Neutral);
        e.relations[static_cast<std::size_t>(e.id)] = Relation::Peace; // self
    }

    // Per-empire starting techs (the free tier-1's) + design store.
    designs_per_empire_.resize(empires_.size());
    for (auto& e : empires_) {
        e.researched.clear();
        e.researched.push_back(TechId::Comp_BattleScanner);
        e.researched.push_back(TechId::Cons_ReinforceHull);
        e.researched.push_back(TechId::FF_DeflectorI);
        e.researched.push_back(TechId::Plan_SoilEnrichment);
        e.researched.push_back(TechId::Prop_NuclearEngines);
        e.researched.push_back(TechId::Wpn_Laser);
        e.tech_level = static_cast<int>(e.researched.size() / 6) + 1;
        e.field_rp.fill(0);
        for (auto& t : e.field_target) t.reset();
        assign_leader(e);
        e.spies_assigned.assign(empires_.size(), 0);
    }
    victory_ = Victory::None;
    victor_id_ = NO_EMPIRE;
    victory_reason_.clear();

    // Pick home planets: spread empires across the galaxy.
    std::vector<SystemId> candidates;
    candidates.reserve(galaxy_.systems().size());

    for (auto const& s : galaxy_.systems()) {
        // Need at least one habitable planet for any race.
        for (PlanetId pid : s.planets) {
            auto const& p = galaxy_.planet(pid);
            float habit = CLIMATE_HABITABILITY[static_cast<std::size_t>(p.climate)];
            if (habit >= 0.6f && p.size >= PlanetSize::Medium) {
                candidates.push_back(s.id);
                break;
            }
        }
    }
    std::shuffle(candidates.begin(), candidates.end(), rng_.engine());

    auto pick_distant = [&](std::vector<SystemId>& pool, const std::vector<SystemId>& taken) -> SystemId {
        if (pool.empty()) return NO_SYSTEM;
        if (taken.empty()) { auto s = pool.back(); pool.pop_back(); return s; }
        // pick the candidate maximizing min-distance to taken ones.
        float best = -1.0f;
        std::size_t best_idx = 0;
        for (std::size_t i = 0; i < pool.size(); ++i) {
            float min_d = 1e9f;
            for (SystemId t : taken) {
                min_d = std::min(min_d, galaxy_.distance(pool[i], t));
            }
            if (min_d > best) { best = min_d; best_idx = i; }
        }
        SystemId chosen = pool[best_idx];
        pool.erase(pool.begin() + static_cast<std::ptrdiff_t>(best_idx));
        return chosen;
    };

    std::vector<SystemId> taken;
    for (auto& e : empires_) {
        SystemId s = pick_distant(candidates, taken);
        if (s == NO_SYSTEM) break;
        taken.push_back(s);
        e.home_system = s;

        auto& sys = galaxy_.system(s);
        // Pick best planet in the system for the race.
        PlanetId best_p = NO_PLANET;
        int best_pop = -1;
        for (PlanetId pid : sys.planets) {
            auto& p = galaxy_.planet(pid);
            int mp = p.max_population_for(race_def(e.race));
            if (mp > best_pop) { best_pop = mp; best_p = pid; }
        }
        e.home_planet = best_p;
        if (best_p != NO_PLANET) {
            Colony c;
            c.id = best_p;
            c.owner = e.id;
            c.population = 50.0f;
            c.factories  = 10;
            c.alloc.ind = 50; c.alloc.eco = 25; c.alloc.tech = 25; c.alloc.ship = 0; c.alloc.def = 0;
            c.max_population = best_pop;
            colonies_.push_back(c);

            auto& p = galaxy_.planet(best_p);
            p.owner = e.id;
            p.colony_id = best_p;
            e.colonies.push_back(best_p);
        }
        e.known_systems.insert(s);

        // Each empire starts with 2 scouts at home.
        spawn_ship(e.id, BuildOrder::Scout, s);
        spawn_ship(e.id, BuildOrder::Scout, s);

        // Reveal nearby systems within scout range.
        // (Scouts will explore proactively as the game runs.)
    }

    events_.push_back(std::format("Turn {} — A new empire rises.", turn_));
}

ShipId Game::spawn_ship(EmpireId owner, BuildOrder::Kind kind, SystemId at) {
    const auto& d = design_for(kind);
    Ship s;
    s.id = next_ship_id_++;
    s.owner = owner;
    s.design = d;
    s.at_system = at;
    s.from_system = at;
    s.dest_system = at;
    s.pos = galaxy_.system(at).pos;
    s.hp = d.hp;
    ships_.push_back(s);
    empire(owner).ships.push_back(s.id);
    return s.id;
}

Ship* Game::find_ship(ShipId id) {
    auto it = std::find_if(ships_.begin(), ships_.end(),
                           [id](Ship const& s){ return s.id == id; });
    return it == ships_.end() ? nullptr : &*it;
}
const Ship* Game::find_ship(ShipId id) const {
    auto it = std::find_if(ships_.begin(), ships_.end(),
                           [id](Ship const& s){ return s.id == id; });
    return it == ships_.end() ? nullptr : &*it;
}

Colony* Game::colony_for_planet(PlanetId pid) {
    auto it = std::find_if(colonies_.begin(), colonies_.end(),
                           [pid](Colony const& c){ return c.id == pid; });
    return it == colonies_.end() ? nullptr : &*it;
}
const Colony* Game::colony_for_planet(PlanetId pid) const {
    auto it = std::find_if(colonies_.begin(), colonies_.end(),
                           [pid](Colony const& c){ return c.id == pid; });
    return it == colonies_.end() ? nullptr : &*it;
}

void Game::order_move(ShipId ship_id, SystemId dest) {
    auto* s = find_ship(ship_id);
    if (!s || !s->alive) return;
    if (dest == s->at_system) return;
    s->from_system = s->at_system;
    s->dest_system = dest;
    int turns = galaxy_.travel_turns(s->from_system, dest, s->design.speed);
    s->turns_left = turns;
    s->at_system = NO_SYSTEM;
}

bool Game::order_colonize(ShipId ship_id) {
    auto* s = find_ship(ship_id);
    if (!s || !s->alive || !s->design.is_colony) return false;
    if (s->at_system == NO_SYSTEM) return false;
    auto& sys = galaxy_.system(s->at_system);
    auto& emp = empire(s->owner);
    const auto& rdef = race_def(emp.race);

    // Find a planet in the system that is colonizable and unowned.
    for (PlanetId pid : sys.planets) {
        auto& p = galaxy_.planet(pid);
        if (p.owner != NO_EMPIRE) continue;
        if (!p.colonizable_by(rdef)) continue;

        // Establish the colony.
        Colony c;
        c.id = pid;
        c.owner = emp.id;
        c.population = 2.0f;
        c.factories = 2;
        c.alloc.ind = 50; c.alloc.eco = 25; c.alloc.tech = 25;
        c.max_population = p.max_population_for(rdef);
        colonies_.push_back(c);
        p.owner = emp.id;
        p.colony_id = pid;
        emp.colonies.push_back(pid);

        // Consume the colony ship.
        s->alive = false;
        if (emp.is_player) {
            events_.push_back(std::format("Colonized {} (pop max {})", p.name, c.max_population));
        }
        return true;
    }
    return false;
}

void Game::set_build_order(PlanetId planet, BuildOrder::Kind kind) {
    auto* c = colony_for_planet(planet);
    if (!c) return;
    if (c->building.kind != kind) {
        c->building.kind = kind;
        c->building.progress = 0;
        c->building.cost = (kind == BuildOrder::None) ? 0 : design_for(kind).cost;
    }
}

void Game::update_colony_production(Colony& c, const Planet& p, const Empire& owner) {
    const auto& race = race_def(owner.race);

    // Eco slider — population growth.
    float growth_rate = 0.10f * race.pop_growth_mult * (static_cast<float>(c.alloc.eco) / 50.0f);
    float pop_room = static_cast<float>(c.max_population) - c.population;
    if (pop_room < 0) pop_room = 0;
    c.population += growth_rate * c.population * (pop_room / std::max(1.0f, static_cast<float>(c.max_population)));
    c.population = std::min(c.population, static_cast<float>(c.max_population));
    if (c.population < 0.5f) c.population = 0.5f;

    int pop_int = static_cast<int>(c.population);
    if (pop_int < 1) pop_int = 1;

    // Leader-driven multipliers.
    float leader_prod = (owner.leader_kind == Empire::LeaderKind::Industrialist) ? 1.25f : 1.0f;
    float leader_res  = (owner.leader_kind == Empire::LeaderKind::Scientist)     ? 1.25f : 1.0f;

    // Industry: produces factory output.
    float prod_mult = p.production_multiplier() * race.production_mult * leader_prod;
    int   ind_workers = pop_int * c.alloc.ind / 100;
    int   ship_workers = pop_int * c.alloc.ship / 100;
    int   def_workers  = pop_int * c.alloc.def  / 100;
    int   tech_workers = pop_int * c.alloc.tech / 100;

    int factory_output = static_cast<int>((c.factories + ind_workers * 2) * prod_mult);
    c.last_production = factory_output;
    c.factories = std::min(c.factories + c.alloc.ind / 25, pop_int * 3);

    // Build queue progress.
    int build_input = static_cast<int>((ship_workers + def_workers) * 2 * prod_mult);
    if (c.building.kind != BuildOrder::None) {
        c.building.progress += build_input + factory_output / 10;
    }

    // Research.
    int research = static_cast<int>(tech_workers * 3 * race.research_mult * leader_res);
    c.last_research = research;

    // Credits / Eco trade.
    int credits = static_cast<int>((c.alloc.eco / 25) * pop_int * race.credit_mult);
    c.last_credits = credits;

    // Food handled abstractly: eco also generates food. Assume colonies don't starve in MVP.
    c.last_food = static_cast<int>(pop_int * (c.alloc.eco / 50.0f));

    // Pollution.
    if (!race.pollution_immune) {
        c.waste += c.factories / 25;
        if (c.waste > c.factories / 2) {
            c.population = std::max(0.5f, c.population - 0.5f);
        }
    }
}

void Game::update_ship_movement(Ship& s) {
    if (!s.alive) return;
    if (s.dest_system == s.at_system) return;
    if (s.turns_left <= 0) return;
    s.turns_left--;
    auto const& from = galaxy_.system(s.from_system);
    auto const& dest = galaxy_.system(s.dest_system);
    int total = galaxy_.travel_turns(s.from_system, s.dest_system, s.design.speed);
    float t = total <= 0 ? 1.0f
        : 1.0f - static_cast<float>(s.turns_left) / static_cast<float>(total);
    s.pos.x = from.pos.x + (dest.pos.x - from.pos.x) * t;
    s.pos.y = from.pos.y + (dest.pos.y - from.pos.y) * t;
    if (s.turns_left == 0) {
        s.at_system = s.dest_system;
        s.from_system = s.dest_system;
        s.pos = dest.pos;
        // Reveal system to owner.
        empire(s.owner).known_systems.insert(s.dest_system);
    }
}

void Game::check_combat_at(SystemId s) {
    std::unordered_map<EmpireId, std::vector<Ship*>> by_empire;
    for (auto& sh : ships_) {
        if (sh.alive && sh.at_system == s) by_empire[sh.owner].push_back(&sh);
    }
    if (by_empire.size() < 2) return;

    // Pick two empires at war with each other.
    EmpireId ea = NO_EMPIRE, eb = NO_EMPIRE;
    for (auto const& [eid, _] : by_empire) {
        for (auto const& [eid2, __] : by_empire) {
            if (eid == eid2) continue;
            if (empire(eid).relations[static_cast<std::size_t>(eid2)] == Relation::War) {
                ea = eid; eb = eid2; goto found;
            }
        }
    }
    return;
found:
    auto& a = by_empire[ea];
    auto& b = by_empire[eb];

    CombatReport report;
    report.title = std::format("Battle at {}", galaxy_.system(s).name);
    report.lines.push_back(std::format("{} ({} ships) vs {} ({} ships)",
        empire(ea).name, a.size(), empire(eb).name, b.size()));

    // Round-by-round: each ship fires once per round, hits with prob from accuracy,
    // damage = attack - shield. Up to 6 rounds.
    auto fleet_alive = [](const std::vector<Ship*>& f){
        int n = 0; for (auto* sh : f) if (sh->alive) n++; return n;
    };

    for (int round = 1; round <= 6 && fleet_alive(a) > 0 && fleet_alive(b) > 0; ++round) {
        auto resolve_volley = [&](std::vector<Ship*>& attackers, std::vector<Ship*>& defenders){
            for (auto* atk : attackers) {
                if (!atk->alive) continue;
                if (atk->design.attack <= 0) continue;
                // Pick first alive defender.
                Ship* tgt = nullptr;
                for (auto* d : defenders) if (d->alive) { tgt = d; break; }
                if (!tgt) return;
                int dmg = std::max(1, atk->design.attack - tgt->design.shield);
                tgt->hp -= dmg;
                if (tgt->hp <= 0) {
                    tgt->alive = false;
                    report.lines.push_back(std::format("  R{}: {} destroys {}",
                        round, atk->design.name, tgt->design.name));
                } else {
                    report.lines.push_back(std::format("  R{}: {} hits {} for {} ({} hp left)",
                        round, atk->design.name, tgt->design.name, dmg, tgt->hp));
                }
            }
        };
        // Initiative: higher speed shoots first.
        int sa = a.empty() ? 0 : a.front()->design.speed;
        int sb = b.empty() ? 0 : b.front()->design.speed;
        if (sa >= sb) { resolve_volley(a, b); resolve_volley(b, a); }
        else          { resolve_volley(b, a); resolve_volley(a, b); }
    }

    bool a_left = fleet_alive(a) > 0;
    bool b_left = fleet_alive(b) > 0;
    if (!a_left && !b_left)      report.lines.push_back("Mutual annihilation.");
    else if (!a_left)            report.lines.push_back(std::format("{} victorious.", empire(eb).name));
    else if (!b_left)            report.lines.push_back(std::format("{} victorious.", empire(ea).name));
    else                         report.lines.push_back("Forces disengage.");

    auto& wemp = empire(ea);
    auto& lemp = empire(eb);
    if (wemp.is_player || lemp.is_player) {
        events_.push_back(report.title);
        combat_reports_.push_back(std::move(report));
    }
}

void Game::run_ai_turn(Empire& e) {
    if (e.is_player || !e.alive) return;

    // For each colony, maybe build a scout if no scouts, else a frigate.
    int my_scouts = 0;
    int my_warships = 0;
    for (ShipId sid : e.ships) {
        auto* sh = find_ship(sid);
        if (!sh || !sh->alive) continue;
        if (sh->design.is_colony) continue;
        if (sh->design.attack >= 2) my_warships++;
        else my_scouts++;
    }
    for (PlanetId pid : e.colonies) {
        auto* c = colony_for_planet(pid);
        if (!c) continue;
        if (c->building.kind == BuildOrder::None || c->auto_build) {
            if (my_scouts < 2) {
                c->building.kind = BuildOrder::Scout;
                c->building.cost = design_for(BuildOrder::Scout).cost;
            } else if (e.colonies.size() < 4) {
                c->building.kind = BuildOrder::ColonyShip;
                c->building.cost = design_for(BuildOrder::ColonyShip).cost;
            } else if (my_warships < 4) {
                c->building.kind = BuildOrder::Frigate;
                c->building.cost = design_for(BuildOrder::Frigate).cost;
            } else {
                c->building.kind = BuildOrder::Destroyer;
                c->building.cost = design_for(BuildOrder::Destroyer).cost;
            }
        }
    }

    // Idle ships look for a destination.
    for (ShipId sid : e.ships) {
        auto* sh = find_ship(sid);
        if (!sh || !sh->alive) continue;
        if (sh->at_system == NO_SYSTEM) continue;     // in transit
        if (sh->dest_system != sh->at_system) continue; // already moving

        if (sh->design.is_colony) {
            // Find a colonizable unowned system within range.
            const auto& rdef = race_def(e.race);
            float best = 1e9f;
            SystemId best_s = NO_SYSTEM;
            for (auto const& s : galaxy_.systems()) {
                if (s.id == sh->at_system) continue;
                bool unowned_habitable = false;
                for (PlanetId pid : s.planets) {
                    auto const& p = galaxy_.planet(pid);
                    if (p.owner == NO_EMPIRE && p.colonizable_by(rdef)) {
                        unowned_habitable = true; break;
                    }
                }
                if (!unowned_habitable) continue;
                float d = galaxy_.distance(sh->at_system, s.id);
                if (d < best) { best = d; best_s = s.id; }
            }
            if (best_s != NO_SYSTEM) order_move(sh->id, best_s);
        } else {
            // Scout / warship — pick an unexplored system.
            float best = 1e9f;
            SystemId best_s = NO_SYSTEM;
            for (auto const& s : galaxy_.systems()) {
                if (e.known_systems.count(s.id)) continue;
                float d = galaxy_.distance(sh->at_system, s.id);
                if (d < best) { best = d; best_s = s.id; }
            }
            if (best_s != NO_SYSTEM) {
                order_move(sh->id, best_s);
            } else if (!e.colonies.empty()) {
                // Patrol back home.
                auto const& home_p = galaxy_.planet(e.home_planet);
                if (sh->at_system != home_p.system_id) order_move(sh->id, home_p.system_id);
            }
        }
    }

    // Try to colonize on arrival.
    for (ShipId sid : e.ships) {
        auto* sh = find_ship(sid);
        if (sh && sh->alive && sh->design.is_colony && sh->at_system != NO_SYSTEM) {
            order_colonize(sh->id);
        }
    }
}

void Game::end_turn() {
    events_.clear();

    // 1. Resolve production / research / pop.
    std::vector<int> per_empire_research(empires_.size(), 0);
    for (auto& c : colonies_) {
        if (c.owner == NO_EMPIRE) continue;
        auto& p = galaxy_.planet(c.id);
        auto& e = empire(c.owner);
        update_colony_production(c, p, e);
        e.credits += c.last_credits;
        per_empire_research[static_cast<std::size_t>(c.owner)] += c.last_research;
    }

    // 2. Research per empire, split across fields.
    for (auto& e : empires_) {
        e.total_research_per_turn = per_empire_research[static_cast<std::size_t>(e.id)];
        update_research(e, e.total_research_per_turn);
    }

    // 3. Resolve build completions.
    for (auto& c : colonies_) {
        if (c.owner == NO_EMPIRE) continue;
        if (c.building.kind == BuildOrder::None) continue;
        if (c.building.cost <= 0) continue;
        if (c.building.progress >= c.building.cost) {
            auto& p = galaxy_.planet(c.id);
            std::string built_name;
            if (c.building.kind == BuildOrder::Custom) {
                const ShipDesign* d = design_by_id(c.owner, c.building.design);
                if (d) {
                    spawn_ship_from_design(c.owner, *d, p.system_id);
                    built_name = d->name;
                }
            } else {
                spawn_ship(c.owner, c.building.kind, p.system_id);
                built_name = std::string(BUILD_KIND_NAMES[c.building.kind]);
            }
            if (empire(c.owner).is_player && !built_name.empty()) {
                events_.push_back(std::format("{} completed at {}.", built_name, p.name));
            }
            c.building.progress = 0;
            if (!c.auto_build) {
                c.building.kind = BuildOrder::None;
                c.building.cost = 0;
                c.building.design = NO_DESIGN;
            }
        }
    }

    // 4. AI turns.
    for (auto& e : empires_) {
        if (!e.is_player) run_ai_turn(e);
    }

    // 5. Move ships.
    for (auto& s : ships_) {
        update_ship_movement(s);
    }

    // 6. Combat where multiple empires are present.
    for (auto const& sys : galaxy_.systems()) {
        check_combat_at(sys.id);
    }

    // 7. Drop dead ships from empire lists periodically.
    for (auto& e : empires_) {
        e.ships.erase(std::remove_if(e.ships.begin(), e.ships.end(),
            [this](ShipId sid){ auto* s = find_ship(sid); return !s || !s->alive; }),
            e.ships.end());
    }

    // 8. Apply leader & race bonuses retroactively to credits.
    for (auto& e : empires_) {
        if (e.leader_kind == Empire::LeaderKind::Trader) {
            e.credits += static_cast<int>(static_cast<float>(e.credits) * 0.05f);
        }
    }

    // 9. Random events, espionage, victory check.
    roll_random_events();
    update_espionage();
    check_victory();

    turn_++;
}

bool Game::can_player_see(SystemId s) const {
    auto const& e = empire(player_id_);
    return e.known_systems.count(s) > 0;
}

// --- Research / techs ---

void Game::update_research(Empire& e, int total_rp) {
    if (total_rp <= 0) return;
    int total_alloc = 0;
    for (int v : e.field_alloc) total_alloc += v;
    if (total_alloc <= 0) return;

    for (std::size_t f = 0; f < e.field_alloc.size(); ++f) {
        int rp = (total_rp * e.field_alloc[f]) / total_alloc;
        if (rp <= 0) continue;

        TechField field = static_cast<TechField>(f);

        // Player must explicitly pick a target before progress accumulates.
        // (Tier 1 is auto-acquired at game start. From tier 2 up there's a choice.)
        if (!e.field_target[f].has_value()) {
            // AI auto-picks; player must pick manually.
            if (!e.is_player) {
                int tier = next_tier_for(field, e.researched);
                auto opts = choices_at(field, tier);
                // Filter out already researched.
                opts.erase(std::remove_if(opts.begin(), opts.end(),
                    [&](TechId t){ return e.has_tech(t); }), opts.end());
                if (!opts.empty()) {
                    e.field_target[f] = opts[static_cast<std::size_t>(
                        rng_.int_range(0, static_cast<int>(opts.size()) - 1))];
                }
            }
        }

        if (!e.field_target[f].has_value()) continue;

        e.field_rp[f] += rp;
        const auto& def = tech_def(*e.field_target[f]);
        if (e.field_rp[f] >= def.rp_cost) {
            TechId completed = *e.field_target[f];
            e.field_rp[f] -= def.rp_cost;
            e.field_target[f].reset();
            complete_tech(e, completed);
        }
    }
}

void Game::complete_tech(Empire& e, TechId id) {
    if (e.has_tech(id)) return;
    e.researched.push_back(id);
    e.tech_level = static_cast<int>(e.researched.size() / 6) + 1;
    if (e.is_player) {
        auto const& d = tech_def(id);
        events_.push_back(std::format("Research: {} discovered ({}).", d.name, d.description));
    }
}

void Game::set_research_target(EmpireId emp, TechField field, TechId target) {
    auto& e = empire(emp);
    auto idx = static_cast<std::size_t>(field);
    // Reset accumulated RP when retargeting to a different tech.
    if (e.field_target[idx] != std::optional<TechId>{target}) {
        e.field_rp[idx] = 0;
    }
    e.field_target[idx] = target;
}

// --- Custom designs ---

DesignId Game::add_custom_design(EmpireId owner, ShipDesign d) {
    d.id = next_design_id_++;
    designs_per_empire_[static_cast<std::size_t>(owner)].push_back(d);
    return d.id;
}

std::span<const ShipDesign> Game::designs_of(EmpireId owner) const {
    return designs_per_empire_[static_cast<std::size_t>(owner)];
}

const ShipDesign* Game::design_by_id(EmpireId owner, DesignId id) const {
    auto const& v = designs_per_empire_[static_cast<std::size_t>(owner)];
    auto it = std::find_if(v.begin(), v.end(), [id](ShipDesign const& d){ return d.id == id; });
    return it == v.end() ? nullptr : &*it;
}

void Game::set_build_design(PlanetId planet, DesignId design) {
    auto* c = colony_for_planet(planet);
    if (!c) return;
    const ShipDesign* d = design_by_id(c->owner, design);
    if (!d) return;
    c->building.kind = BuildOrder::Custom;
    c->building.design = design;
    c->building.progress = 0;
    c->building.cost = d->cost;
}

ShipId Game::spawn_ship_from_design(EmpireId owner, const ShipDesign& d, SystemId at) {
    Ship s;
    s.id = next_ship_id_++;
    s.owner = owner;
    s.design = d;
    s.at_system = at;
    s.from_system = at;
    s.dest_system = at;
    s.pos = galaxy_.system(at).pos;
    s.hp = d.hp;
    ships_.push_back(s);
    empire(owner).ships.push_back(s.id);
    return s.id;
}

// --- Diplomacy ---

void Game::declare_war(EmpireId by, EmpireId against) {
    if (by == against) return;
    empire(by).relations[static_cast<std::size_t>(against)] = Relation::War;
    empire(against).relations[static_cast<std::size_t>(by)] = Relation::War;
    events_.push_back(std::format("{} declares war on {}!",
        empire(by).name, empire(against).name));
}

void Game::offer_peace(EmpireId by, EmpireId to) {
    if (by == to) return;
    // Simple AI: accept peace unless winning heavily.
    auto& other = empire(to);
    int my_ships = 0, their_ships = 0;
    for (auto const& s : ships_) {
        if (!s.alive) continue;
        if (s.owner == by) my_ships++;
        else if (s.owner == to) their_ships++;
    }
    bool accepts = !other.is_player && (their_ships <= my_ships * 2);
    if (accepts || other.is_player) {
        empire(by).relations[static_cast<std::size_t>(to)] = Relation::Peace;
        empire(to).relations[static_cast<std::size_t>(by)] = Relation::Peace;
        events_.push_back(std::format("Peace established between {} and {}.",
            empire(by).name, empire(to).name));
    } else {
        events_.push_back(std::format("{} rejects peace.", other.name));
    }
}

// --- Leaders ---

namespace {
constexpr std::array<const char*, 12> LEADER_FIRSTNAMES = {
    "Aren", "Kara", "Vorn", "Sila", "Mektar", "Thrax",
    "Ilya", "Cassa", "Lyrak", "Senna", "Borak", "Nyssa"
};
constexpr std::array<const char*, 12> LEADER_LASTNAMES = {
    "Veyron", "Solari", "Karth", "Ulrei", "Praxis", "Kel-Tor",
    "Vex", "Stahl", "Drennar", "Quill", "Halvar", "Mass'ka"
};
} // namespace

void Game::assign_leader(Empire& e) {
    int kind = rng_.int_range(1, 6); // skip None
    e.leader_kind = static_cast<Empire::LeaderKind>(kind);
    std::string fn = LEADER_FIRSTNAMES[static_cast<std::size_t>(
        rng_.int_range(0, static_cast<int>(LEADER_FIRSTNAMES.size()) - 1))];
    std::string ln = LEADER_LASTNAMES[static_cast<std::size_t>(
        rng_.int_range(0, static_cast<int>(LEADER_LASTNAMES.size()) - 1))];
    e.leader_name = fn + " " + ln;
}

// --- Random events ---

void Game::roll_random_events() {
    for (auto& e : empires_) {
        if (!e.alive) continue;
        if (!rng_.chance(0.05f)) continue; // ~5% per empire per turn
        int kind = rng_.int_range(0, 4);
        switch (kind) {
            case 0: {
                int rp = rng_.int_range(80, 250);
                int f = rng_.int_range(0, 5);
                e.field_rp[static_cast<std::size_t>(f)] += rp;
                if (e.is_player) events_.push_back(std::format(
                    "Ancient artifact studied! +{} RP in {}.", rp,
                    TECH_FIELD_NAMES[static_cast<std::size_t>(f)]));
                break;
            }
            case 1: {
                int cr = rng_.int_range(50, 200);
                e.credits += cr;
                if (e.is_player) events_.push_back(std::format(
                    "Discovered orbital ruins. +{} credits.", cr));
                break;
            }
            case 2: {
                // Plague hits a random colony.
                if (e.colonies.empty()) break;
                PlanetId pid = e.colonies[static_cast<std::size_t>(
                    rng_.int_range(0, static_cast<int>(e.colonies.size()) - 1))];
                auto* c = colony_for_planet(pid);
                if (c) {
                    float loss = c->population * 0.25f;
                    c->population = std::max(0.5f, c->population - loss);
                    if (e.is_player) events_.push_back(std::format(
                        "Plague on {}! Lost {:.1f}M.", galaxy_.planet(pid).name, loss));
                }
                break;
            }
            case 3: {
                // Space monster attacks: damage a random alive ship.
                std::vector<Ship*> mine;
                for (auto& s : ships_) if (s.alive && s.owner == e.id) mine.push_back(&s);
                if (mine.empty()) break;
                Ship* victim = mine[static_cast<std::size_t>(
                    rng_.int_range(0, static_cast<int>(mine.size()) - 1))];
                int dmg = rng_.int_range(5, 15);
                victim->hp -= dmg;
                bool destroyed = victim->hp <= 0;
                if (destroyed) victim->alive = false;
                if (e.is_player) events_.push_back(std::format(
                    "Space monster attack! {} {}.", victim->design.name,
                    destroyed ? "destroyed" : std::format("hit for {} damage", dmg)));
                break;
            }
            case 4: {
                // Found a rich asteroid: +25 prod-credits.
                e.credits += 25;
                if (e.is_player) events_.push_back("Rich asteroid mined. +25 credits.");
                break;
            }
        }
    }
}

// --- Espionage ---

void Game::train_spy(EmpireId emp) {
    auto& e = empire(emp);
    if (e.credits < 50) return;
    e.credits -= 50;
    e.spies_training += 1;
}

void Game::set_spy_target(EmpireId emp, EmpireId target, int count) {
    auto& e = empire(emp);
    if (e.spies_assigned.size() < empires_.size()) {
        e.spies_assigned.resize(empires_.size(), 0);
    }
    e.spies_assigned[static_cast<std::size_t>(target)] = std::max(0, count);
}

void Game::update_espionage() {
    for (auto& e : empires_) {
        if (!e.alive) continue;
        // Convert one queued spy per turn into a trained one.
        if (e.spies_training > 0) {
            e.spies_total += 1;
            e.spies_training -= 1;
            if (e.is_player) events_.push_back("New spy ready for assignment.");
        }

        if (e.spies_assigned.size() < empires_.size()) {
            e.spies_assigned.resize(empires_.size(), 0);
        }
        // Cap assignments to total available.
        int sum = 0;
        for (int v : e.spies_assigned) sum += v;
        if (sum > e.spies_total) {
            // Trim proportionally.
            for (auto& v : e.spies_assigned) v = (v * e.spies_total) / std::max(1, sum);
        }

        for (std::size_t ti = 0; ti < empires_.size(); ++ti) {
            int count = e.spies_assigned[ti];
            if (count <= 0) continue;
            if (ti == static_cast<std::size_t>(e.id)) continue;
            auto& target = empires_[ti];
            if (!target.alive) continue;
            // 10% success per spy each turn.
            float p = 1.0f - std::pow(0.90f, static_cast<float>(count));
            if (!rng_.chance(p)) continue;

            // Steal a random tech they have that we don't.
            std::vector<TechId> stealable;
            for (TechId t : target.researched)
                if (!e.has_tech(t)) stealable.push_back(t);
            if (stealable.empty()) continue;
            TechId stolen = stealable[static_cast<std::size_t>(
                rng_.int_range(0, static_cast<int>(stealable.size()) - 1))];
            complete_tech(e, stolen);
            if (e.is_player) events_.push_back(std::format(
                "Spies stole {} from {}.", tech_def(stolen).name, target.name));
            if (target.is_player) events_.push_back(std::format(
                "{} stole {} from us!", e.name, tech_def(stolen).name));
            // Spying degrades relations.
            auto& r = target.relations[static_cast<std::size_t>(e.id)];
            if (r == Relation::Peace) r = Relation::Neutral;
            else if (r == Relation::Neutral) r = Relation::Hostile;
        }
    }
}

// --- Victory ---

void Game::check_victory() {
    if (victory_ != Victory::None) return;

    int alive_count = 0;
    EmpireId last_alive = NO_EMPIRE;
    for (auto& e : empires_) {
        if (e.alive && !e.colonies.empty()) {
            alive_count++;
            last_alive = e.id;
        } else if (e.alive) {
            // No colonies left = eliminated.
            e.alive = false;
        }
    }

    auto& player = empire(player_id_);

    // Military: only one empire with colonies left.
    if (alive_count <= 1) {
        if (last_alive == player_id_) {
            victory_ = Victory::MilitaryWin;
            victor_id_ = player_id_;
            victory_reason_ = "All rival empires have been destroyed.";
        } else if (!player.alive) {
            victory_ = Victory::MilitaryLoss;
            victor_id_ = last_alive;
            victory_reason_ = "Your empire has been annihilated.";
        }
        return;
    }

    // Technology: researched 30+ techs.
    if (player.researched.size() >= 30) {
        victory_ = Victory::TechnologyWin;
        victor_id_ = player_id_;
        victory_reason_ = "You have unlocked the secrets of the Antarans.";
        return;
    }

    // Diplomatic: at peace with all surviving empires AND control >50% of colonized planets.
    int total_owned = 0;
    int player_owned = 0;
    for (auto const& c : colonies_) {
        if (c.owner != NO_EMPIRE) {
            total_owned++;
            if (c.owner == player_id_) player_owned++;
        }
    }
    if (total_owned > 0 && player_owned * 2 > total_owned) {
        bool all_peace = true;
        for (auto const& e : empires_) {
            if (e.id == player_id_ || !e.alive) continue;
            auto r = player.relations[static_cast<std::size_t>(e.id)];
            if (r != Relation::Peace && r != Relation::Allied) { all_peace = false; break; }
        }
        if (all_peace) {
            victory_ = Victory::DiplomaticWin;
            victor_id_ = player_id_;
            victory_reason_ = "Galactic council confirms your supremacy.";
            return;
        }
    }

    // Timeout: turn 500.
    if (turn_ >= 500) {
        // Score = colonies*10 + techs + ships + credits/10.
        int best_score = -1;
        EmpireId best = NO_EMPIRE;
        for (auto const& e : empires_) {
            int score = static_cast<int>(e.colonies.size()) * 10
                      + static_cast<int>(e.researched.size())
                      + static_cast<int>(e.ships.size())
                      + e.credits / 10;
            if (score > best_score) { best_score = score; best = e.id; }
        }
        victory_ = Victory::Timeout;
        victor_id_ = best;
        victory_reason_ = std::format("Galactic council adjourns at turn 500. Highest score: {} ({}).",
            empire(best).name, best_score);
    }
}

void Game::offer_tribute(EmpireId by, EmpireId to, int credits) {
    if (by == to) return;
    auto& src = empire(by);
    auto& dst = empire(to);
    int amount = std::min(credits, src.credits);
    if (amount <= 0) return;
    src.credits -= amount;
    dst.credits += amount;
    // Improve their attitude one rung.
    auto& rel = dst.relations[static_cast<std::size_t>(by)];
    if (rel == Relation::War)     rel = Relation::Hostile;
    else if (rel == Relation::Hostile) rel = Relation::Neutral;
    else if (rel == Relation::Neutral) rel = Relation::Peace;
    auto& back = src.relations[static_cast<std::size_t>(to)];
    if (back == Relation::War) back = Relation::Hostile;
    events_.push_back(std::format("Sent {} credits to {}.", amount, dst.name));
}

} // namespace orion
