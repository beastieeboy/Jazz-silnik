// Humanizacja (skill §9): stały feel per instrument + skorelowane błądzenie losowe, nie biały szum.
#pragma once
#include "Core.h"

namespace jazz {

class Humanizer {
public:
    void init(Instrument i, uint32_t seed, float amount = 1.0f) { inst_ = i; rng_ = Rng(seed * 2654435761u + i); walk_ = 0; amount_ = amount; }
    // przesunięcie w ms dla kolejnej nuty (feel + błądzenie, obcięte do ±max wokół feelu)
    float nextMs() {
        const FeelDef& f = kFeel[inst_];
        walk_ = 0.75f * walk_ + 0.66f * f.sigmaMs * rng_.gauss();      // AR(1): σ stacjonarne ≈ sigmaMs
        float w = std::clamp(walk_ * amount_, -f.maxMs, f.maxMs);
        return f.offsetMs + w;
    }
    int vel(int base, int jitter) { return base + int(std::lround((rng_.uni() * 2.f - 1.f) * jitter)); }
    int clampVel(int v) const { return std::clamp(v, int(kFeel[inst_].vlo), int(kFeel[inst_].vhi)); }
    Rng& rng() { return rng_; }
private:
    Instrument inst_ = I_BAS; Rng rng_{1}; float walk_ = 0, amount_ = 1;
};

} // namespace jazz
