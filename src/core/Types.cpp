#include "core/Types.hpp"

namespace orion {

void ColonyAllocation::normalize_to_100() noexcept {
    int t = total();
    if (t == 0) {
        ind = 50; eco = 25; tech = 25; ship = 0; def = 0;
        return;
    }
    if (t == 100) return;
    // Scale all and fix rounding into 'ind'.
    auto scale = [t](int v) { return (v * 100) / t; };
    int ns = scale(ship), nd = scale(def), ni = scale(ind), ne = scale(eco), nt = scale(tech);
    int sum = ns + nd + ni + ne + nt;
    ni += (100 - sum);
    ship = ns; def = nd; ind = ni; eco = ne; tech = nt;
}

} // namespace orion
