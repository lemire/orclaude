#include "core/Save.hpp"
#include "core/Game.hpp"
#include "simdjson.h"
#include <fstream>
#include <sstream>
#include <format>

namespace orion {

namespace {

// --- Tiny JSON writer ---
// Convention:
//   obj_open/arr_open emit a separator if needed (sibling at outer level), then `{`/`[`, and
//   push a new "first=true" frame for the contents.
//   key(k) emits a separator if needed, then `"k":`, and sets after_key so the immediately
//   following v()/obj_open()/arr_open() does NOT emit a separator.
//   v() emits a separator if needed, then the literal.
class JW {
public:
    JW& obj_open()  { sep(); s_ << '{'; first_.push_back(true); return *this; }
    JW& obj_close() { s_ << '}'; first_.pop_back(); return *this; }
    JW& arr_open()  { sep(); s_ << '['; first_.push_back(true); return *this; }
    JW& arr_close() { s_ << ']'; first_.pop_back(); return *this; }

    JW& key(std::string_view k) {
        sep();
        s_ << '"'; escape(k); s_ << "\":";
        after_key_ = true;
        return *this;
    }

    JW& v(std::string_view str)   { sep(); s_ << '"'; escape(str); s_ << '"'; return *this; }
    JW& v(const char* str)        { return v(std::string_view(str)); }
    JW& v(const std::string& str) { return v(std::string_view(str)); }
    JW& v(int x)              { sep(); s_ << x; return *this; }
    JW& v(long x)             { sep(); s_ << x; return *this; }
    JW& v(long long x)        { sep(); s_ << x; return *this; }
    JW& v(unsigned long long x) { sep(); s_ << x; return *this; }
    JW& v(double x)           { sep(); s_ << x; return *this; }
    JW& v(bool b)             { sep(); s_ << (b ? "true" : "false"); return *this; }
    JW& vnull()               { sep(); s_ << "null"; return *this; }

    std::string str() const { return s_.str(); }

private:
    void sep() {
        if (after_key_) { after_key_ = false; return; }
        if (first_.empty())             return;
        if (first_.back()) { first_.back() = false; return; }
        s_ << ',';
    }
    void escape(std::string_view sv) {
        for (char c : sv) {
            switch (c) {
                case '"': s_ << "\\\""; break;
                case '\\': s_ << "\\\\"; break;
                case '\n': s_ << "\\n"; break;
                case '\r': s_ << "\\r"; break;
                case '\t': s_ << "\\t"; break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20) {
                        s_ << std::format("\\u{:04x}", static_cast<int>(c));
                    } else {
                        s_ << c;
                    }
            }
        }
    }

    std::ostringstream s_;
    std::vector<bool> first_;
    bool after_key_ = false;
};

// Helper for "key then value" in a single call.
template <class T>
void kv(JW& w, std::string_view k, const T& val) {
    w.key(k); w.v(val);
}

} // namespace

bool save_game(const Game& game, const std::string& path, std::string* err) {
    JW w;
    w.obj_open();
    kv(w, "version", 1);
    kv(w, "turn", game.turn_);
    kv(w, "player_id", static_cast<int>(game.player_id_));
    kv(w, "next_ship_id", game.next_ship_id_);
    kv(w, "next_design_id", game.next_design_id_);

    // Galaxy
    w.key("galaxy"); w.obj_open();
    w.key("systems"); w.arr_open();
    for (auto const& s : game.galaxy_.systems()) {
        w.obj_open();
        kv(w, "id", static_cast<int>(s.id));
        kv(w, "name", s.name);
        kv(w, "color", static_cast<int>(s.color));
        kv(w, "x", static_cast<double>(s.pos.x));
        kv(w, "y", static_cast<double>(s.pos.y));
        w.key("planets"); w.arr_open();
        for (PlanetId pid : s.planets) w.v(static_cast<int>(pid));
        w.arr_close();
        w.obj_close();
    }
    w.arr_close();

    w.key("planets"); w.arr_open();
    for (auto const& p : game.galaxy_.planets()) {
        w.obj_open();
        kv(w, "id", static_cast<int>(p.id));
        kv(w, "sys", static_cast<int>(p.system_id));
        kv(w, "name", p.name);
        kv(w, "size", static_cast<int>(p.size));
        kv(w, "climate", static_cast<int>(p.climate));
        kv(w, "mineral", static_cast<int>(p.mineral));
        kv(w, "gravity", static_cast<int>(p.gravity));
        kv(w, "waste", p.waste);
        kv(w, "owner", static_cast<int>(p.owner));
        kv(w, "colony", static_cast<int>(p.colony_id));
        w.obj_close();
    }
    w.arr_close();
    w.obj_close();

    // Empires
    w.key("empires"); w.arr_open();
    for (auto const& e : game.empires_) {
        w.obj_open();
        kv(w, "id", static_cast<int>(e.id));
        kv(w, "name", e.name);
        kv(w, "race", static_cast<int>(e.race));
        kv(w, "is_player", e.is_player);
        kv(w, "alive", e.alive);
        kv(w, "credits", e.credits);
        kv(w, "tech_level", e.tech_level);
        kv(w, "home_system", static_cast<int>(e.home_system));
        kv(w, "home_planet", static_cast<int>(e.home_planet));

        w.key("colonies"); w.arr_open();
        for (PlanetId p : e.colonies) w.v(static_cast<int>(p));
        w.arr_close();

        w.key("ships"); w.arr_open();
        for (ShipId s : e.ships) w.v(static_cast<int>(s));
        w.arr_close();

        w.key("known"); w.arr_open();
        for (SystemId s : e.known_systems) w.v(static_cast<int>(s));
        w.arr_close();

        w.key("relations"); w.arr_open();
        for (auto r : e.relations) w.v(static_cast<int>(r));
        w.arr_close();

        w.key("field_alloc"); w.arr_open();
        for (int v : e.field_alloc) w.v(v);
        w.arr_close();

        w.key("field_rp"); w.arr_open();
        for (int v : e.field_rp) w.v(v);
        w.arr_close();

        w.key("field_target"); w.arr_open();
        for (auto const& t : e.field_target) {
            if (t.has_value()) w.v(static_cast<int>(*t));
            else w.vnull();
        }
        w.arr_close();

        w.key("researched"); w.arr_open();
        for (TechId t : e.researched) w.v(static_cast<int>(t));
        w.arr_close();

        w.obj_close();
    }
    w.arr_close();

    // Ships
    w.key("ships"); w.arr_open();
    for (auto const& s : game.ships_) {
        w.obj_open();
        kv(w, "id", s.id);
        kv(w, "owner", static_cast<int>(s.owner));
        kv(w, "at", static_cast<int>(s.at_system));
        kv(w, "from", static_cast<int>(s.from_system));
        kv(w, "dest", static_cast<int>(s.dest_system));
        kv(w, "x", static_cast<double>(s.pos.x));
        kv(w, "y", static_cast<double>(s.pos.y));
        kv(w, "turns_left", s.turns_left);
        kv(w, "hp", s.hp);
        kv(w, "alive", s.alive);

        w.key("design"); w.obj_open();
        kv(w, "id", s.design.id);
        kv(w, "name", s.design.name);
        kv(w, "hull", static_cast<int>(s.design.hull));
        kv(w, "speed", s.design.speed);
        kv(w, "attack", s.design.attack);
        kv(w, "shield", s.design.shield);
        kv(w, "hp", s.design.hp);
        kv(w, "range", s.design.range);
        kv(w, "is_colony", s.design.is_colony);
        kv(w, "cost", s.design.cost);
        w.obj_close();

        w.obj_close();
    }
    w.arr_close();

    // Colonies
    w.key("colonies"); w.arr_open();
    for (auto const& c : game.colonies_) {
        w.obj_open();
        kv(w, "id", static_cast<int>(c.id));
        kv(w, "owner", static_cast<int>(c.owner));
        kv(w, "pop", static_cast<double>(c.population));
        kv(w, "factories", c.factories);
        kv(w, "waste", c.waste);
        kv(w, "auto_build", c.auto_build);
        kv(w, "max_pop", c.max_population);
        kv(w, "alloc_ship", c.alloc.ship);
        kv(w, "alloc_def",  c.alloc.def);
        kv(w, "alloc_ind",  c.alloc.ind);
        kv(w, "alloc_eco",  c.alloc.eco);
        kv(w, "alloc_tech", c.alloc.tech);
        kv(w, "build_kind", static_cast<int>(c.building.kind));
        kv(w, "build_design", c.building.design);
        kv(w, "build_progress", c.building.progress);
        kv(w, "build_cost", c.building.cost);
        w.obj_close();
    }
    w.arr_close();

    // Designs per empire
    w.key("designs"); w.arr_open();
    for (auto const& vec : game.designs_per_empire_) {
        w.arr_open();
        for (auto const& d : vec) {
            w.obj_open();
            kv(w, "id", d.id);
            kv(w, "name", d.name);
            kv(w, "hull", static_cast<int>(d.hull));
            kv(w, "speed", d.speed);
            kv(w, "attack", d.attack);
            kv(w, "shield", d.shield);
            kv(w, "hp", d.hp);
            kv(w, "range", d.range);
            kv(w, "is_colony", d.is_colony);
            kv(w, "cost", d.cost);
            kv(w, "hull_id", d.hull_id);
            kv(w, "engine_id", d.engine_id);
            kv(w, "armor_id", d.armor_id);
            kv(w, "shield_id", d.shield_id);
            kv(w, "computer_id", d.computer_id);
            w.key("weapons"); w.arr_open();
            for (int wid : d.weapons) w.v(wid);
            w.arr_close();
            w.obj_close();
        }
        w.arr_close();
    }
    w.arr_close();

    w.obj_close();

    std::ofstream f(path);
    if (!f) {
        if (err) *err = std::format("Cannot open {} for writing", path);
        return false;
    }
    f << w.str();
    return true;
}

namespace {

using namespace simdjson;

int64_t i64(ondemand::value v) { int64_t r; (void)v.get_int64().get(r); return r; }
int     i32(ondemand::value v) { return static_cast<int>(i64(v)); }
double  f64(ondemand::value v) { double r; (void)v.get_double().get(r); return r; }
bool    boo(ondemand::value v) { bool r; (void)v.get_bool().get(r); return r; }
std::string str(ondemand::value v) {
    std::string_view sv; (void)v.get_string().get(sv); return std::string(sv);
}

} // namespace

bool load_game(Game& game, const std::string& path, std::string* err) {
    try {
        ondemand::parser parser;
        auto json = padded_string::load(path);
        ondemand::document doc = parser.iterate(json);

        // Reset state.
        game.empires_.clear();
        game.ships_.clear();
        game.colonies_.clear();
        game.events_.clear();
        game.designs_per_empire_.clear();
        game.combat_reports_.clear();

        game.turn_ = i32(doc["turn"].value());
        game.player_id_ = static_cast<EmpireId>(i32(doc["player_id"].value()));
        game.next_ship_id_ = i32(doc["next_ship_id"].value());
        game.next_design_id_ = i32(doc["next_design_id"].value());

        // Galaxy
        std::vector<StarSystem> systems;
        std::vector<Planet>     planets;

        auto gx = doc["galaxy"];
        for (auto sys : gx["systems"]) {
            StarSystem s;
            s.id    = static_cast<SystemId>(i32(sys["id"].value()));
            s.name  = str(sys["name"].value());
            s.color = static_cast<StarColor>(i32(sys["color"].value()));
            s.pos.x = static_cast<float>(f64(sys["x"].value()));
            s.pos.y = static_cast<float>(f64(sys["y"].value()));
            for (auto pid : sys["planets"]) s.planets.push_back(static_cast<PlanetId>(i64(pid.value())));
            systems.push_back(std::move(s));
        }
        for (auto pj : gx["planets"]) {
            Planet p;
            p.id        = static_cast<PlanetId>(i32(pj["id"].value()));
            p.system_id = static_cast<SystemId>(i32(pj["sys"].value()));
            p.name      = str(pj["name"].value());
            p.size      = static_cast<PlanetSize>(i32(pj["size"].value()));
            p.climate   = static_cast<PlanetClimate>(i32(pj["climate"].value()));
            p.mineral   = static_cast<PlanetMineral>(i32(pj["mineral"].value()));
            p.gravity   = static_cast<PlanetGravity>(i32(pj["gravity"].value()));
            p.waste     = i32(pj["waste"].value());
            p.owner     = static_cast<EmpireId>(i32(pj["owner"].value()));
            p.colony_id = static_cast<PlanetId>(i32(pj["colony"].value()));
            planets.push_back(std::move(p));
        }
        game.galaxy_.load_state(std::move(systems), std::move(planets));

        // Empires
        for (auto ej : doc["empires"]) {
            Empire e;
            e.id        = static_cast<EmpireId>(i32(ej["id"].value()));
            e.name      = str(ej["name"].value());
            e.race      = static_cast<RaceId>(i32(ej["race"].value()));
            e.is_player = boo(ej["is_player"].value());
            e.alive     = boo(ej["alive"].value());
            e.credits   = i32(ej["credits"].value());
            e.tech_level = i32(ej["tech_level"].value());
            e.home_system = static_cast<SystemId>(i32(ej["home_system"].value()));
            e.home_planet = static_cast<PlanetId>(i32(ej["home_planet"].value()));
            for (auto v : ej["colonies"]) e.colonies.push_back(static_cast<PlanetId>(i64(v.value())));
            for (auto v : ej["ships"])    e.ships.push_back(static_cast<ShipId>(i64(v.value())));
            for (auto v : ej["known"])    e.known_systems.insert(static_cast<SystemId>(i64(v.value())));
            for (auto v : ej["relations"]) e.relations.push_back(static_cast<Relation>(i64(v.value())));

            std::size_t i = 0;
            for (auto v : ej["field_alloc"]) {
                if (i < e.field_alloc.size()) e.field_alloc[i++] = i32(v.value());
            }
            i = 0;
            for (auto v : ej["field_rp"]) {
                if (i < e.field_rp.size()) e.field_rp[i++] = i32(v.value());
            }
            i = 0;
            for (auto vraw : ej["field_target"]) {
                if (i >= e.field_target.size()) break;
                auto v = vraw.value();
                if (v.is_null()) e.field_target[i].reset();
                else             e.field_target[i] = static_cast<TechId>(i32(v));
                ++i;
            }
            for (auto v : ej["researched"]) e.researched.push_back(static_cast<TechId>(i64(v.value())));
            game.empires_.push_back(std::move(e));
        }

        // Ships
        for (auto sj : doc["ships"]) {
            Ship s;
            s.id          = i32(sj["id"].value());
            s.owner       = static_cast<EmpireId>(i32(sj["owner"].value()));
            s.at_system   = static_cast<SystemId>(i32(sj["at"].value()));
            s.from_system = static_cast<SystemId>(i32(sj["from"].value()));
            s.dest_system = static_cast<SystemId>(i32(sj["dest"].value()));
            s.pos.x       = static_cast<float>(f64(sj["x"].value()));
            s.pos.y       = static_cast<float>(f64(sj["y"].value()));
            s.turns_left  = i32(sj["turns_left"].value());
            s.hp          = i32(sj["hp"].value());
            s.alive       = boo(sj["alive"].value());

            auto dj = sj["design"];
            s.design.id        = i32(dj["id"].value());
            s.design.name      = str(dj["name"].value());
            s.design.hull      = static_cast<HullSize>(i32(dj["hull"].value()));
            s.design.speed     = i32(dj["speed"].value());
            s.design.attack    = i32(dj["attack"].value());
            s.design.shield    = i32(dj["shield"].value());
            s.design.hp        = i32(dj["hp"].value());
            s.design.range     = i32(dj["range"].value());
            s.design.is_colony = boo(dj["is_colony"].value());
            s.design.cost      = i32(dj["cost"].value());
            game.ships_.push_back(std::move(s));
        }

        // Colonies
        for (auto cj : doc["colonies"]) {
            Colony c;
            c.id         = static_cast<PlanetId>(i32(cj["id"].value()));
            c.owner      = static_cast<EmpireId>(i32(cj["owner"].value()));
            c.population = static_cast<float>(f64(cj["pop"].value()));
            c.factories  = i32(cj["factories"].value());
            c.waste      = i32(cj["waste"].value());
            c.auto_build = boo(cj["auto_build"].value());
            c.max_population = i32(cj["max_pop"].value());
            c.alloc.ship = i32(cj["alloc_ship"].value());
            c.alloc.def  = i32(cj["alloc_def"].value());
            c.alloc.ind  = i32(cj["alloc_ind"].value());
            c.alloc.eco  = i32(cj["alloc_eco"].value());
            c.alloc.tech = i32(cj["alloc_tech"].value());
            c.building.kind     = static_cast<BuildOrder::Kind>(i32(cj["build_kind"].value()));
            c.building.design   = i32(cj["build_design"].value());
            c.building.progress = i32(cj["build_progress"].value());
            c.building.cost     = i32(cj["build_cost"].value());
            game.colonies_.push_back(std::move(c));
        }

        // Designs
        for (auto vec : doc["designs"]) {
            std::vector<ShipDesign> v;
            for (auto dj : vec) {
                ShipDesign d;
                d.id        = i32(dj["id"].value());
                d.name      = str(dj["name"].value());
                d.hull      = static_cast<HullSize>(i32(dj["hull"].value()));
                d.speed     = i32(dj["speed"].value());
                d.attack    = i32(dj["attack"].value());
                d.shield    = i32(dj["shield"].value());
                d.hp        = i32(dj["hp"].value());
                d.range     = i32(dj["range"].value());
                d.is_colony = boo(dj["is_colony"].value());
                d.cost      = i32(dj["cost"].value());
                d.hull_id    = i32(dj["hull_id"].value());
                d.engine_id  = i32(dj["engine_id"].value());
                d.armor_id   = i32(dj["armor_id"].value());
                d.shield_id  = i32(dj["shield_id"].value());
                d.computer_id= i32(dj["computer_id"].value());
                int wi = 0;
                for (auto wj : dj["weapons"]) {
                    if (wi < 4) d.weapons[wi++] = i32(wj.value());
                }
                v.push_back(std::move(d));
            }
            game.designs_per_empire_.push_back(std::move(v));
        }
        if (game.designs_per_empire_.size() < game.empires_.size()) {
            game.designs_per_empire_.resize(game.empires_.size());
        }

        return true;
    } catch (const std::exception& ex) {
        if (err) *err = ex.what();
        return false;
    }
}

} // namespace orion
