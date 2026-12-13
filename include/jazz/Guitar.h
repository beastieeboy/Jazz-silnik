// Gitara elektryczna pod Kontakt „Session Guitarist Electric Neon” (instrument Melody), jak w Sekcji Krzemowej Gitara.
// Gra w dziurach pianisty i saksu (wypełnienia) albo palm-mute groove. Pilnuje dziwactw instrumentu:
//  - artykulacje to przełączniki zatrzaskowe C1..D#1 (36..39 przy C3 = 60): open, muted, flageolet, tremolo;
//  - E1..G1 (40..43) to klawisze PATTERNÓW: nuta melodii tam przełączyłaby gitarę na pattern -> nuty melodii >= 48;
//  - G#1 (44) slajd w górę i A1 (45) zjazd w dół kończą BRZMIĄCĄ nutę (wciśnij, gdy nuta jeszcze trwa);
//  - B1 (47) trzymany = następna nuta wchodzi ze slajdem od poprzedniej; Bb1 (46) = stłumienie/knykcie (nie używamy);
//  - nakładające się nuty z cichszą drugą (do tercji małej) = hammer-on/pull-off -> zwykłe nuty NIE mogą się nakładać;
//  - kółko modulacji (CC1) = vibrato, pitch bend ±2 półtony (ustaw tak samo w instrumencie).
#pragma once
#include "Core.h"

namespace jazz {

enum GuitarRole : uint8_t { GTR_OFF = 0, GTR_FILLS, GTR_MUTED_GROOVE };

struct GuitarConfig {
    int channel = 4;                  // 0-based (kanał 5)
    GuitarRole role = GTR_FILLS;
    int ksOpen = 36, ksMute = 37, ksSlideIn = 47, ksSlideDown = 45, ksSlideUp = 44;
    int lowest = 52, center = 72, highest = 84;
    float density = 0.5f, ornaments = 0.6f;
    float space = 0.6f;               // „Miejsce dla Piano”: 1 = gitara nigdy nie wchodzi tam, gdzie gra pianista lub saks
};

class Guitarist {
public:
    static constexpr int kMaxN = 24;
    static constexpr int kMelodyFloor = 48;   // poniżej: keyswitche (40..43 = patterny!)

    void init(const GuitarConfig& c, uint32_t seed) {
        cfg_ = c; cfg_.lowest = std::max(cfg_.lowest, kMelodyFloor); if (cfg_.highest <= cfg_.lowest + 7) cfg_.highest = cfg_.lowest + 24;
        cfg_.center = std::clamp(cfg_.center, cfg_.lowest + 4, cfg_.highest - 4);
        rng_ = Rng(seed * 2246822519u + 9); art_ = -1; last_ = cfg_.center; walk_ = 0; quietBars_ = 1; lastEnd_ = -10;
    }

    // busy: 16 kroków taktu zajętych przez pianistę / saksa / odpowiedzi (bit s = szesnastka s)
    template <int Cap> void planBar(int bar, double bpm, const BarChords& cur, const BarChords& next, uint16_t busy,
                                    Density dens, float dyn, bool swing, double r8, double r16, bool layOut, EventBuffer<Cap>& out, bool invited = false) {
        bar0_ = bar * 4.0; bpm_ = bpm; r8_ = r8; r16_ = r16;
        if (cfg_.role == GTR_OFF || layOut) { ++quietBars_; return; }
        uint16_t blocked = busy;
        if (cfg_.space > 0.8f) blocked |= uint16_t((busy << 1) | (busy >> 1));          // duży margines wokół pianisty
        int baseVel = 72 + int((dyn - 0.6f) * 24.f);
        GuitarRole role = cfg_.role;
        if (role == GTR_MUTED_GROOVE && swing) role = GTR_FILLS;                        // palm-mute 16-tki nie pasują do swingu
        n_ = 0;
        if (role == GTR_MUTED_GROOVE) mutedGroove(cur, blocked, dens, baseVel);
        else fills(cur, next, blocked, busy, swing, baseVel, invited);
        emit(out);
    }

private:
    struct GNote { double t, len; int p, vel; bool hammer, slideIn; int endSlide; int art; };  // endSlide: 0, +1, -1

    // ---------- wypełnienia: krótkie frazy w najdłuższej dziurze ----------
    void fills(const BarChords& cur, const BarChords& next, uint16_t blocked, uint16_t busy, bool swing, int baseVel, bool invited) {
        float pPlay = invited ? 0.75f + 0.2f * cfg_.density
                              : 0.25f + 0.45f * cfg_.density + (quietBars_ >= 2 ? 0.2f : 0.f) - (cfg_.space * 0.15f);
        if (!rng_.chance(std::clamp(pPlay, 0.05f, 0.9f))) { ++quietBars_; return; }
        int bs = -1, bl = 0;                                                          // najdłuższa wolna szesnastkowa dziura
        for (int s = 0; s < 16;) {
            if (blocked & (1u << s)) { ++s; continue; }
            int e = s; while (e < 16 && !(blocked & (1u << e))) ++e;
            if (e - s > bl) { bl = e - s; bs = s; }
            s = e;
        }
        if (cfg_.space >= 0.95f && busy == 0xFFFF) bl = 0;
        if (bl < (invited ? 2 : 3)) { ++quietBars_; return; }
        double a = bs * 0.25, b = (bs + bl) * 0.25;
        if (a < 0.5 && lastEnd_ > bar0_ - 0.5) a = 0.5;                               // nie skleja się z poprzednią frazą
        if (b - a < 0.5) { ++quietBars_; return; }
        bool sixteenths = !swing && rng_.chance(0.35f + 0.3f * cfg_.density);
        double step = sixteenths ? 0.25 : 0.5;
        int maxNotes = std::clamp(int((b - a) / step), 2, 7);
        int count = std::clamp(2 + int(rng_.uni() * (2 + 4 * cfg_.density)), 2, maxNotes);
        double t = std::ceil(a / step - 1e-6) * step;                                  // start na siatce
        int dir = rng_.chance(0.5f) ? 1 : -1;
        int p = nearest(last_ + rng_.range(-3, 3), cfg_.lowest, cfg_.highest, [&](int m) { return fitsStrong(chordAt(cur, t), m) && !isAvoid(chordAt(cur, t), m); });
        if (std::abs(p - cfg_.center) > 9) p = nearest(cfg_.center, cfg_.lowest, cfg_.highest, [&](int m) { return isChordTone(chordAt(cur, t), m); });
        for (int i = 0; i < count && t < b - 0.01; ++i) {
            const Chord& c = chordAt(cur, t);
            bool lastNote = i == count - 1 || t + step >= b - 0.01;
            double len = lastNote ? std::max(step, b - t - 0.05) : step;
            if (lastNote) {                                                            // koniec: dźwięk akordu albo nona
                p = nearest(p, cfg_.lowest, cfg_.highest, [&](int m) { return !isAvoid(c, m) && (isChordTone(c, m) || rel(c, m) == 2); });
                if (n_ && N_[n_ - 1].hammer && (std::abs(p - N_[n_ - 1].p) > 3 || p == N_[n_ - 1].p)) N_[n_ - 1].hammer = false;
                if (len > 1.5) len = 1.5;
            }
            add(t, len, p, baseVel + (i == 0 ? 4 : 0) - (i % 2 ? 6 : 0) + rng_.range(-4, 4), 0);
            if (lastNote) break;
            int k = rng_.chance(0.75f) ? dir : -dir;                                   // głównie krokami po skali, czasem skok tercji
            int np = rng_.chance(0.75f) ? scaleStep(c, p, k) : nearest(p + 3 * k, cfg_.lowest, cfg_.highest, [&](int m) { return isChordTone(c, m) && m != p; });
            if (np > cfg_.highest || np < cfg_.lowest) { dir = -dir; np = scaleStep(c, p, dir); }
            np = std::clamp(np, cfg_.lowest, cfg_.highest);
            // hammer-on / pull-off: legato do tercji małej, druga cichsza (instrument robi to sam z nakładki)
            if (sixteenths || rng_.chance(0.5f)) {
                bool chained = n_ >= 2 && N_[n_ - 2].hammer;                                // bez łańcuchów legato (velocity by spadła do zera)
                if (!chained && std::abs(np - p) <= 3 && np != p && rng_.chance(0.45f * cfg_.ornaments)) N_[n_ - 1].hammer = true;
            }
            p = np; t += step;
        }
        if (n_ && rng_.chance(0.3f * cfg_.ornaments)) N_[0].slideIn = true;            // wejście slajdem (B1 trzymany)
        if (n_ && N_[n_ - 1].len >= 0.75 && rng_.chance(0.3f * cfg_.ornaments)) N_[n_ - 1].endSlide = rng_.chance(0.7f) ? -1 : 1;
        if (!sameChord(cur.b, next.a) && n_) {                                         // ostatnia nuta nie wisi na nowym akordzie
            GNote& l = N_[n_ - 1]; if (l.t + l.len > 3.95) l.len = std::max(0.2, 3.95 - l.t);
        }
        last_ = n_ ? N_[n_ - 1].p : last_;
        quietBars_ = 0;
    }

    // ---------- palm-mute groove: pojedyncze szesnastki na prymie / kwincie / oktawie, tam gdzie pianista milczy ----------
    void mutedGroove(const BarChords& cur, uint16_t blocked, Density dens, int baseVel) {
        float fill = 0.35f + 0.35f * cfg_.density + (dens == Gesto ? 0.1f : 0.f);
        int lowRoot = -1;
        for (int s = 0; s < 16; ++s) {
            if (blocked & (1u << s)) continue;
            bool down = (s % 4) == 0, off8 = (s % 4) == 2;
            float p = down ? fill * 0.7f : (off8 ? fill : fill * 0.6f);
            if (!rng_.chance(p)) continue;
            const Chord& c = chordAt(cur, s * 0.25);
            int root = nearest(cfg_.lowest + 5, cfg_.lowest, cfg_.lowest + 14, [&](int m) { return rel(c, m) == 0; });
            if (lowRoot < 0) lowRoot = root;
            float u = rng_.uni(); int pitch = u < 0.6f ? root : (u < 0.85f ? root + 7 : root + 12);
            if (pitch > cfg_.highest) pitch -= 12;
            int vel = baseVel - 6 + (off8 ? 8 : 0) + (down ? 4 : 0) + rng_.range(-5, 5);
            add(s * 0.25, 0.2, pitch, vel, 1);
        }
        if (n_) { last_ = N_[n_ - 1].p; quietBars_ = 0; } else ++quietBars_;
    }

    void add(double t, double len, int p, int vel, int art) {
        if (n_ >= kMaxN) return;
        N_[n_++] = GNote{t, len, std::clamp(p, kMelodyFloor, 127), std::clamp(vel, 30, 118), false, false, 0, art};
    }
    static bool sameChord(const Chord& a, const Chord& b) { return a.root == b.root && a.q == b.q; }

    double feelMs() {   // gitara trochę za bębnami, skorelowane błądzenie (jak Humanizer)
        walk_ = 0.75f * walk_ + 0.66f * 4.f * rng_.gauss();
        return 6.0 + std::clamp(walk_, -12.f, 12.f);
    }

    template <int Cap> void emit(EventBuffer<Cap>& out) {
        const int ch = cfg_.channel; const double ks = msToBeats(25, bpm_), ksLen = msToBeats(20, bpm_), gap = msToBeats(15, bpm_);
        double st[kMaxN];
        for (int i = 0; i < n_; ++i) st[i] = bar0_ + applySwing(N_[i].t, r8_, r16_) + msToBeats(feelMs(), bpm_);
        for (int i = 0; i < n_; ++i) {
            GNote& x = N_[i];
            if (x.art != art_) {                                                      // przełącznik artykulacji (zatrzaskowy) przed nutą
                out.note(st[i] - ks, ksLen, x.art == 1 ? cfg_.ksMute : cfg_.ksOpen, 100, ch, I_COUNT, 16);
                art_ = x.art;
            }
            if (x.slideIn) out.note(st[i] - msToBeats(10, bpm_), msToBeats(40, bpm_), cfg_.ksSlideIn, 100, ch, I_COUNT, 16);
            double len = x.len * 0.95;
            if (i + 1 < n_) {
                double nxt = st[i + 1];
                if (x.hammer) len = (nxt - st[i]) + msToBeats(30, bpm_);               // nakładka 30 ms = legato
                else len = std::min(len, nxt - st[i] - gap);                          // mono: bez nakładek
            }
            len = std::max(len, msToBeats(40, bpm_));
            int vel = x.vel;
            if (i > 0 && N_[i - 1].hammer) vel = std::max(30, N_[i - 1].vel - 28);    // druga nuta legato wyraźnie cichsza
            out.note(st[i], len, x.p, vel, ch, I_COUNT, 0);
            double lenMs = beatsToMs(len, bpm_);
            if (x.art == 0 && lenMs > 450) {                                          // vibrato z opóźnieniem
                out.cc(st[i], 1, 0, ch, I_COUNT);
                for (int q = 1; q <= 3; ++q) out.cc(st[i] + msToBeats(220 + q * 70.0, bpm_), 1, 20 * q, ch, I_COUNT);
                out.cc(st[i] + len, 1, 0, ch, I_COUNT);
            }
            if (x.endSlide) {                                                         // zjazd / slajd na końcu: klawisz, gdy nuta jeszcze brzmi
                double at = st[i] + std::max(len - msToBeats(160, bpm_), len * 0.6);
                out.note(at, msToBeats(60, bpm_), x.endSlide < 0 ? cfg_.ksSlideDown : cfg_.ksSlideUp, 90, ch, I_COUNT, 16);
            }
            lastEnd_ = st[i] + len;
        }
    }

    GuitarConfig cfg_; Rng rng_{1};
    GNote N_[kMaxN]; int n_ = 0; int art_ = -1, last_ = 72, quietBars_ = 1;
    double bar0_ = 0, bpm_ = 120, r8_ = 0.5, r16_ = 0.5, lastEnd_ = -10; float walk_ = 0;
};

} // namespace jazz
