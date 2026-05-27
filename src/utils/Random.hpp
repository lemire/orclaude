#pragma once
#include <random>
#include <span>
#include <cstdint>

namespace orion {

class Rng {
public:
    explicit Rng(std::uint64_t seed = std::random_device{}()) : engine_(seed) {}

    int int_range(int lo, int hi) {
        std::uniform_int_distribution<int> d(lo, hi);
        return d(engine_);
    }

    float float_range(float lo, float hi) {
        std::uniform_real_distribution<float> d(lo, hi);
        return d(engine_);
    }

    bool chance(float p) {
        return float_range(0.0f, 1.0f) < p;
    }

    template <typename T>
    const T& pick(std::span<const T> items) {
        return items[static_cast<std::size_t>(int_range(0, static_cast<int>(items.size()) - 1))];
    }

    std::mt19937_64& engine() { return engine_; }

private:
    std::mt19937_64 engine_;
};

} // namespace orion
