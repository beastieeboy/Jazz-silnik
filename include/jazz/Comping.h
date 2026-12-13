// Voicingi rootless + comping z regułą anty-reggae (skill §4–5).
#pragma once
#include "Core.h"
#include "Humanize.h"

namespace jazz {

struct Voicing { int8_t n[4]; int count = 4; float mean() const { float s = 0; for (int i = 0; i < count; ++i) s += n[i]; return s / count; } int top() const { return n[count - 1]; } int low() const { return n[0]; } };

// A/B w dwóch oktawach, koszt: ruch średniej + kara za górę > topMax. forceOther: celowa zmiana A<->B (odmiana co kilka taktów).
inline Voicing chooseVoicing(const Chord& c, const Voicing* prev, int lowMin = 48, int lowMax = 60, int topMax = 67, int forceOther = -1, int* chosenAB = nullptr) {
    const QualityDef& d = def(c); Voicing best; float bestCost = 1e9f; int bestAB = 0;
    float ref = prev ? prev->mean() : 56.f;
    for (int ab = 0; ab < 2; ++ab) {
        const int8_t* v = ab ? d.B : d.A;
        for (int base = 24; base <= 84; base += 12) {
            Voicing x; for (int i = 0; i < 4; ++i) x.n[i] = int8_t(c.root + base + v[i]);
            std::sort(x.n, x.n + 4);
            if (x.low() < lowMin || x.low() > lowMax) continue;
            float cost = std::fabs(x.mean() - ref) + (x.top() > topMax ? 20.f : 0.f) + (ab == forceOther ? 0.f : (forceOther >= 0 ? 6.f : 0.f));
            if (cost < bestCost) { bestCost = cost; best = x; bestAB = ab; }
        }
    }
    if (chosenAB) *chosenAB = bestAB;
    return best;
}

// Reguła anty-reggae: nigdy dwa kolejne wejścia „na i” bez wejścia na mierze pomiędzy (także przez kreskę taktową).
// onsets: w miarach, rosnąco. prevLastOffbeat: czy ostatnie wejście poprzedniego taktu było „na i”.
inline bool isOffbeat(double t) { double f = t - std::floor(t); return f > 0.25 && f < 0.95; }
inline bool isReggae(const float* onsets, int n, bool prevLastOffbeat = false) {
    bool last = prevLastOffbeat;
    for (int i = 0; i < n; ++i) { bool off = isOffbeat(onsets[i]); if (off && last) return true; last = off; }
    return false;
}

struct CompingConfig { Instrument inst = I_RHODES; int channel = 1; float variety = 1.0f; bool staccato = false; };

class Comper {
public:
    void init(const CompingConfig& cfg, uint32_t seed) { cfg_ = cfg; rng_ = Rng(seed * 7919u + 3); hum_.init(cfg.inst, seed + 11); hasPrev_ = false; tied_ = false; prevOff_ = false; barsSinceSwap_ = 0; }

    // Planuje takt `bar`. next = akordy następnego taktu (do antycypacji). melodyActive: główny głos gra w tym takcie.
    // layOut: fill/break – tylko akcent na 1 albo nic.
    template <int Cap> void planBar(int bar, double bpm, const BarChords& cur, const BarChords& next, Density dens, float dyn,
                                    bool melodyActive, bool layOut, double r8, double r16, EventBuffer<Cap>& out) {
        double bar0 = bar * 4.0; anticAt_ = -1;
        if (layOut) { tied_ = false; prevOff_ = false; return; }
        // 1. wybór komórki z odrzuceniem „reggae”
        if (cfg_.staccato && dens == Rzadko && rng_.chance(0.6f)) dens = Srednio;   // staccato: więcej krótkich uderzeń
        if (cfg_.staccato && dens == Srednio && rng_.chance(0.35f)) dens = Gesto;
        const Cell* cells = kCells[dens]; int nc = kNumCells[dens];
        if (melodyActive && dens > Rzadko && rng_.chance(0.5f)) { cells = kCells[dens - 1]; nc = kNumCells[dens - 1]; }
        if (melodyActive && dens == Rzadko && !tied_ && rng_.chance(0.2f)) { prevOff_ = false; return; } // takt pauzy: comping oddycha
        Hit hits[4]; int nh = 0; bool antic = false;
        for (int attempt = 0; attempt < 12; ++attempt) {
            const Cell& c = cells[rng_.range(0, nc - 1)]; nh = 0; antic = c.anticipate && !sameChord(cur.b, next.a);
            for (int i = 0; i < c.n; ++i) { if (tied_ && c.hits[i].start == 0.f) continue; hits[nh++] = c.hits[i]; }
            if (!antic && c.anticipate && nh) { hits[nh - 1].len = 0; --nh; if (nh) hits[nh - 1].len = 4.f - hits[nh - 1].start; }
            float on[4]; for (int i = 0; i < nh; ++i) on[i] = hits[i].start;
            if (!isReggae(on, nh, prevOff_) && !(cur.split && !hasHitAfter(hits, antic ? nh - 1 : nh, 2.0f))) break;   // drugi akord taktu musi zabrzmieć
            nh = 0;
        }
        if (!nh && !tied_) { hits[0] = {0.f, 4.f}; nh = 1; antic = false; }
        // 2. voicing per uderzenie
        int baseVel = kCompVel[dens] + (melodyActive ? kCompVelUnderMelody : 0) + int((dyn - 0.6f) * 16.f);
        const int accentIdx = nh > 1 ? rng_.range(0, nh - 1) : 0;
        if (++barsSinceSwap_ >= 4 && rng_.chance(0.5f * cfg_.variety)) { forceSwap_ = true; barsSinceSwap_ = 0; }
        for (int i = 0; i < nh; ++i) {
            bool isAntic = antic && i == nh - 1;
            const Chord& ch = isAntic ? next.a : chordAt(cur, hits[i].start);
            int ab = 0; Voicing v = chooseVoicing(ch, hasPrev_ ? &prev_ : nullptr, 48, 60, 67, forceSwap_ ? 1 - lastAB_ : -1, &ab);
            forceSwap_ = false; lastAB_ = ab; prev_ = v; hasPrev_ = true;
            int extra = -1;   // staccato: czasem napięcie na górze (9/13/#11 z tabeli), żeby akord był „pokręcony”
            if (cfg_.staccato && def(ch).nTensions > 0 && rng_.chance(0.5f)) { int t = def(ch).tensions[rng_.range(0, def(ch).nTensions - 1)]; extra = ch.root + t; while (extra <= v.top()) extra += 12; if (extra > 74) extra = -1; }
            double len = hits[i].len; if (isAntic) len += 1.0 + rng_.uni();          // antycypacja trzyma przez kreskę
            if (cfg_.staccato) len = isAntic ? 0.35 + 0.25 * rng_.uni() : (i == accentIdx && rng_.chance(0.3f) ? std::min(len, 1.0) : 0.16 + 0.14 * rng_.uni());   // krótko, czasem jeden dłuższy akcent
            // akord nie przechodzi przez zmianę harmonii w połowie taktu
            if (!isAntic && cur.split && hits[i].start < 2.0f && hits[i].start + len > 2.0) len = 2.0 - hits[i].start;
            double t = applySwing(hits[i].start, r8, r16);
            double ms = hum_.nextMs();
            int vel = hum_.clampVel(hum_.vel(baseVel, kCompVelJitter) + (i == accentIdx ? 12 : -3));   // jeden akcent w takcie, nie zawsze na raz
            const FeelDef& f = kFeel[cfg_.inst];
            for (int k = 0; k < v.count; ++k) {
                double roll = (f.rollHiMs > 0) ? (f.rollLoMs + (f.rollHiMs - f.rollLoMs) * rng_.uni()) * k / 3.0 : 0.0;
                double st = bar0 + t + msToBeats(ms + roll, bpm);
                out.note(st, std::max(0.1, len * 0.96 - msToBeats(roll, bpm)), v.n[k], hum_.clampVel(vel - (k == 0 ? 2 : 0) + (k == v.count - 1 ? 2 : 0)), cfg_.channel, cfg_.inst, isAntic ? 4 : 0);
            }
            if (extra >= 0) out.note(bar0 + t + msToBeats(ms, bpm), std::max(0.1, len * 0.96), extra, hum_.clampVel(vel - 4), cfg_.channel, cfg_.inst, isAntic ? 4 : 0);
            lastOnset_[i] = hits[i].start;
        }
        tied_ = antic; if (antic && nh) anticAt_ = hits[nh - 1].start;
        prevOff_ = nh ? isOffbeat(hits[nh - 1].start) : false;
    }
    bool tiedIntoNext() const { return tied_; }
    double anticAt() const { return anticAt_; }   // gdzie w ostatnim takcie pianista złapał następny akord (-1: nie)
private:
    static bool sameChord(const Chord& a, const Chord& b) { return a.root == b.root && a.q == b.q; }
    static bool hasHitAfter(const Hit* h, int n, float t) { for (int i = 0; i < n; ++i) if (h[i].start >= t) return true; return false; }
    CompingConfig cfg_; Rng rng_{1}; Humanizer hum_;
    Voicing prev_; bool hasPrev_ = false, tied_ = false, prevOff_ = false, forceSwap_ = false; int lastAB_ = 0, barsSinceSwap_ = 0;
    float lastOnset_[4]{}; double anticAt_ = -1;
};

} // namespace jazz
