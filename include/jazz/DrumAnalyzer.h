// Słuchanie perkusji (skill §2): swing, siatka 8/16, gęstość, dynamika, fill, wzór stopy.
// Wejście: note-on z MIDI perkusji (mapa GM / Superior Drummer 3) z pozycją w PPQ.
#pragma once
#include "Core.h"

namespace jazz {

struct DrumBarStats {
    int bar = -1;
    int hits = 0, ghosts = 0;           // ghost = velocity < 40
    uint16_t kickMask = 0;              // 16 szesnastek
    int snareHits = 0, crossStick = 0, rideHits = 0, hatHits = 0, tomHits = 0;
    int lastBeatSnareTom = 0;           // uderzenia werbla/tomów w 4. mierze (fill)
    int on16 = 0;                       // trafienia blach na „e”/„a”
    float velSum = 0; int velN = 0;     // stopa+werbel
    float offRatios[16]; int nOff = 0;  // pozycje ósemek „i” w mierze (0..1)
    float off16[16]; int nOff16 = 0;    // pozycje „e” w ósemce (0..1) dla shuffle 16
};

class DrumAnalyzer {
public:
    static constexpr int kHist = 4;     // okno taktów
    void reset() { for (auto& b : h_) b = DrumBarStats(); swing8_ = 0.5f; swing16_ = 0.5f; primed8_ = primed16_ = false; }

    void noteOn(double ppq, int note, int vel, int beatsPerBar = 4) {
        int bar = int(std::floor(ppq / beatsPerBar));
        DrumBarStats& s = slot(bar);
        double inBar = ppq - bar * beatsPerBar, f = inBar - std::floor(inBar);
        int step = std::clamp(int(std::floor(inBar * 4.0 + 0.5)), 0, 15);
        bool ghost = vel < 40;
        if (ghost) s.ghosts++; else s.hits++;
        bool cym = false;
        switch (note) {
            case 35: case 36: s.kickMask |= uint16_t(1u << step); s.velSum += vel; s.velN++; break;
            case 38: case 40: s.snareHits++; if (!ghost) { s.velSum += vel; s.velN++; } if (inBar >= beatsPerBar - 1) s.lastBeatSnareTom++; break;
            case 37: s.crossStick++; break;
            case 42: case 44: case 46: s.hatHits++; cym = true; break;
            case 51: case 53: case 59: s.rideHits++; cym = true; break;
            case 41: case 43: case 45: case 47: case 48: case 50: s.tomHits++; if (inBar >= beatsPerBar - 1) s.lastBeatSnareTom++; break;
            default: break;
        }
        if (cym) {
            if (f > 0.42 && f < 0.71 && s.nOff < 16) s.offRatios[s.nOff++] = float(f);
            double e = f < 0.5 ? f : f - 0.5;                 // w ósemce
            double g = e / 0.5;
            if (g > 0.30 && g < 0.75 && !(f > 0.42 && f < 0.71) && s.nOff16 < 16) s.off16[s.nOff16++] = float(g);
            if (std::fabs(f - 0.25) < 0.08 || std::fabs(f - 0.75) < 0.08) s.on16++;
        }
    }

    // wywołaj na początku każdego taktu (po zakończeniu poprzedniego)
    void endOfBar(int bar) {
        const DrumBarStats* s = find(bar); if (!s) return;
        float r = median(s->offRatios, s->nOff);
        if (r > 0) { float ratio = std::clamp(r, 0.5f, 0.75f); swing8_ = primed8_ ? swing8_ * 0.6f + ratio * 0.4f : ratio; primed8_ = true; }  // pierwszy pomiar od razu
        float r16 = median(s->off16, s->nOff16);
        if (r16 > 0 && s->on16 >= 3) { float x = std::clamp(r16, 0.5f, 0.62f); swing16_ = primed16_ ? swing16_ * 0.6f + x * 0.4f : x; primed16_ = true; }
        else if (s->on16 < 2) swing16_ = swing16_ * 0.8f + 0.5f * 0.2f;
    }

    float swing8() const { return swing8_ < 0.53f ? 0.5f : swing8_; }     // histereza: < 0.53 = straight
    float swing16() const { return swing16_ < 0.515f ? 0.5f : swing16_; }
    bool isSwing() const { return swing8() >= kSwingMin - 0.03f; }
    bool is16(int bar) const { const DrumBarStats* s = find(bar); return s && s->on16 >= 3; }

    // gęstość z ostatnich 2 taktów, wygładzona (zespół idzie za bębnami ~1 takt później)
    Density density(int bar) const {
        float h = 0; int n = 0;
        for (int b = bar - 1; b >= bar - 2; --b) if (auto s = find(b)) { h += s->hits; ++n; }
        if (!n) return Srednio;
        h /= n; return h < 9 ? Rzadko : (h < 17 ? Srednio : Gesto);
    }
    // dynamika 0..1 (średnia velocity stopy i werbla)
    float dynamics(int bar) const {
        float v = 0; int n = 0;
        for (int b = bar - 1; b >= bar - 2; --b) if (auto s = find(b)) { v += s->velSum; n += s->velN; }
        return n ? std::clamp((v / n - 40.f) / 80.f, 0.f, 1.f) : 0.6f;
    }
    bool fillAtEnd(int bar) const { auto s = find(bar); return s && (s->lastBeatSnareTom >= 4 || (s->tomHits >= 2 && s->lastBeatSnareTom >= 2)); }
    bool drumsSilent(int bar) const { auto s = find(bar); return !s || (s->hits + s->ghosts) == 0; }
    bool quietSection(int bar) const { auto s = find(bar); return s && s->crossStick > s->snareHits; }
    bool rideFeel(int bar) const { auto s = find(bar); return s && s->rideHits > s->hatHits && s->rideHits >= 3; }
    int hits(int bar) const { auto s = find(bar); return s ? s->hits : 0; }
    uint16_t kickMask(int bar) const { auto s = find(bar); return s ? s->kickMask : uint16_t(0x0101); }

private:
    DrumBarStats& slot(int bar) { DrumBarStats& s = h_[((bar % kHist) + kHist) % kHist]; if (s.bar != bar) { s = DrumBarStats(); s.bar = bar; } return s; }
    const DrumBarStats* find(int bar) const { const DrumBarStats& s = h_[((bar % kHist) + kHist) % kHist]; return s.bar == bar ? &s : nullptr; }
    static float median(const float* xs, int n) {
        if (n <= 0) return -1;
        float t[16]; std::copy(xs, xs + n, t); std::sort(t, t + n); return n % 2 ? t[n / 2] : 0.5f * (t[n / 2 - 1] + t[n / 2]);
    }
    DrumBarStats h_[kHist];
    float swing8_ = 0.5f, swing16_ = 0.5f; bool primed8_ = false, primed16_ = false;
};

} // namespace jazz
