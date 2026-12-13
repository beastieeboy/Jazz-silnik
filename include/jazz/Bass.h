// Bas (skill §6): groove straight (łapie stopę), 2-feel, walking.
#pragma once
#include "Core.h"
#include "Humanize.h"

namespace jazz {

enum BassMode : uint8_t { BASS_GROOVE = 0, BASS_TWO_FEEL, BASS_WALKING, BASS_PEDAL };

class Bassist {
public:
    void init(int channel, uint32_t seed) { ch_ = channel; rng_ = Rng(seed * 104729u + 5); hum_.init(I_BAS, seed + 23); last_ = 40; barsSinceSkip_ = 0; }

    template <int Cap> void planBar(int bar, double bpm, const BarChords& cur, const BarChords& next, BassMode mode, float dyn,
                                    uint16_t kickMask, bool layOut, double r8, double r16, EventBuffer<Cap>& out, double pushAt = -1) {
        skip0_ = pushed_; pushed_ = false;
        bar0_ = bar * 4.0; bpm_ = bpm; r8_ = r8; r16_ = r16; base_ = 74 + int((dyn - 0.6f) * 20.f);
        if (layOut) { // fill: jedno uderzenie na 1 i cisza
            put(0, 1.0, rootNear(cur.a, last_), base_ + 6, out); return;
        }
        // pianista antycypuje następny akord (np. na „i” czwórki) -> bas łapie to samo pchnięcie i trzyma przez kreskę
        if (pushAt >= 2.5 && pushAt < 4.0 && (mode == BASS_GROOVE || mode == BASS_TWO_FEEL)) { pushed(cur, next, pushAt, kickMask, out); return; }
        switch (mode) {
            case BASS_WALKING: walking(cur, next, out); break;
            case BASS_TWO_FEEL: twoFeel(cur, next, out); break;
            case BASS_PEDAL: put(0, 3.9, rootNear(cur.a, last_), base_, out); break;
            default: groove(cur, next, kickMask, out); break;
        }
    }
private:
    static constexpr int LO = 28, HI = 55, SWEET_LO = 33, SWEET_HI = 50;
    int pcNear(int pc, int ref) const { int best = LO, bd = 99; for (int m = LO; m <= HI; ++m) if (((m % 12) + 12) % 12 == pc) { int d = std::abs(m - ref) + ((m < SWEET_LO || m > SWEET_HI) ? 4 : 0); if (d < bd) { bd = d; best = m; } } return best; }
    int rootNear(const Chord& c, int ref) const { return pcNear(c.bass >= 0 ? c.bass : c.root, ref); }
    int fifthNear(const Chord& c, int ref) const { int r = rootNear(c, ref); int up = r + 7, dn = r - 5; if (up <= HI && (std::abs(up - ref) <= std::abs(dn - ref) || dn < LO)) return up; return dn; }

    template <int Cap> void put(double pos, double len, int pitch, int vel, EventBuffer<Cap>& out, int flags = 0) {
        if (skip0_ && pos < 0.01) { skip0_ = false; return; }                 // „raz” już zagrany antycypacją z poprzedniego taktu
        double t = applySwing(pos, r8_, r16_);
        double st = bar0_ + t + msToBeats(hum_.nextMs(), bpm_);
        out.note(st, std::max(0.08, len * 0.92), std::clamp(pitch, LO, HI), (flags & 2) ? vel : hum_.clampVel(vel), ch_, I_BAS, flags);
        if (!(flags & 2)) last_ = pitch;
    }
    int approach(const Chord& target, int from) {
        int tr = rootNear(target, from);
        float p = rng_.uni();
        if (p < 0.5f) return tr + ((from > tr) ? 1 : -1) * 1;           // chromatycznie od strony, z której idziemy
        if (p < 0.75f) { int f5 = tr + 7; if (f5 > HI) f5 -= 12; return f5; } // kwinta celu (dominantowe dojście)
        return scaleStep(target, tr, from > tr ? 1 : -1);               // krok skali
    }

    template <int Cap> void groove(const BarChords& cur, const BarChords& next, uint16_t kick, EventBuffer<Cap>& out) {
        // pozycje: 1 zawsze, potem pozycje stopy (szesnastki); dźwięk: pryma/oktawa/kwinta; ghosty; dojście przed zmianą akordu
        int r = rootNear(cur.a, last_);
        double pos[16] = {0}; int np = 0; pos[np++] = 0;
        for (int s = 1; s < 16 && np < 6; ++s) if (kick & (1u << s)) pos[np++] = s * 0.25;
        if (cur.split && std::find(pos, pos + np, 2.0) == pos + np && np < 9) pos[np++] = 2.0;
        std::sort(pos, pos + np);
        bool changes = !(next.a.root == cur.b.root && next.a.q == cur.b.q);
        bool appr = changes && rng_.chance(0.6f);
        for (int i = 0; i < np; ++i) {
            double end = (i + 1 < np) ? pos[i + 1] : 4.0; if (appr && end > 3.5 && pos[i] < 3.5) end = 3.5;
            if (appr && pos[i] >= 3.5) continue;
            const Chord& c = chordAt(cur, pos[i]);
            int p = (i == 0 || (cur.split && pos[i] == 2.0)) ? rootNear(c, last_) : (rng_.chance(0.6f) ? rootNear(c, last_) : (rng_.chance(0.5f) ? fifthNear(c, last_) : std::min(HI, rootNear(c, last_) + 12)));
            double len = (end - pos[i]) * (rng_.chance(0.3f) ? 0.5 : 0.95);   // czasem krótko: bas oddycha
            put(pos[i], len, p, base_ + (i == 0 ? 6 : 0), out);
            // ghost note na szesnastce przed kolejną pozycją
            if (end - pos[i] >= 0.75 && rng_.chance(0.25f)) put(end - 0.25, 0.1, p, rng_.range(kGhostVelLo, kGhostVelHi), out, 2);
        }
        if (appr) put(3.5, 0.45, approach(next.a, r), base_ - 4, out);
        (void)r;
    }
    template <int Cap> void pushed(const BarChords& cur, const BarChords& next, double at, uint16_t kick, EventBuffer<Cap>& out) {
        double pos[8] = {0}; int np = 0; pos[np++] = 0;
        for (int s = 1; s < 16 && np < 5; ++s) if ((kick & (1u << s)) && s * 0.25 < at - 0.49) pos[np++] = s * 0.25;
        if (cur.split && at > 2.0 && std::find(pos, pos + np, 2.0) == pos + np && np < 8) pos[np++] = 2.0;
        std::sort(pos, pos + np);
        for (int i = 0; i < np; ++i) {
            double end = (i + 1 < np) ? pos[i + 1] : at;
            const Chord& c = chordAt(cur, pos[i]);
            int p = (i == 0 || pos[i] == 2.0 || rng_.chance(0.6f)) ? rootNear(c, last_) : fifthNear(c, last_);
            put(pos[i], (end - pos[i]) * 0.92, p, base_ + (i == 0 ? 6 : 0), out);
        }
        put(at, 4.0 - at + 0.3, rootNear(next.a, last_), base_ + 4, out, 4);          // razem z pianistą, przez kreskę taktową
        pushed_ = true;
    }
    template <int Cap> void twoFeel(const BarChords& cur, const BarChords& next, EventBuffer<Cap>& out) {
        bool changes = !(next.a.root == cur.b.root && next.a.q == cur.b.q);
        put(0, 1.95, rootNear(cur.a, last_), base_ + 6, out);
        int p2 = cur.split ? rootNear(cur.b, last_) : fifthNear(cur.a, last_);
        if (changes && rng_.chance(0.5f)) { put(2, 1.45, p2, base_, out); put(3.5, 0.45, approach(next.a, p2), base_ - 4, out); }
        else put(2, 1.95, p2, base_, out);
    }
    template <int Cap> void walking(const BarChords& cur, const BarChords& next, EventBuffer<Cap>& out) {
        int notes[4];
        auto line = [&](const Chord& c, const Chord& tgt, int b0, int nb) {   // nb = 2 albo 4 ćwierćnuty
            int start = rng_.chance(0.9f) ? rootNear(c, last_) : nearest(last_, LO, HI, [&](int m) { return rel(c, m) == def(c).tones[1]; });
            int tr = rootNear(tgt, start); if (tr == start) tr = (start + 12 <= SWEET_HI + 5) ? start + 12 : start - 12;
            int ap = approach(tgt, start);
            notes[b0] = start;
            if (nb == 4) {
                int dir = tr > start ? 1 : -1, cur2 = start;
                for (int k = 1; k <= 2; ++k) {
                    int cand = rng_.chance(0.65f) ? scaleStep(c, cur2, dir * rng_.range(1, 2)) : nearest(cur2 + dir * 3, LO, HI, [&](int m) { return isChordTone(c, m) && m != cur2; });
                    if (cand == ap || std::abs(cand - ap) > 7) cand = nearest(cur2 + dir, LO, HI, [&](int m) { return inScale(c, m) && m != ap; });
                    notes[b0 + k] = std::clamp(cand, LO, HI); cur2 = notes[b0 + k];
                }
                notes[b0 + 3] = ap;
            } else notes[b0 + 1] = ap;
            last_ = notes[b0 + nb - 1];
        };
        if (cur.split) { line(cur.a, cur.b, 0, 2); line(cur.b, next.a, 2, 2); } else line(cur.a, next.a, 0, 4);
        bool skip = ++barsSinceSkip_ >= 3 && rng_.chance(0.35f);
        for (int b = 0; b < 4; ++b) {
            bool sk = skip && b == 2;
            put(b, sk ? 0.42 : 0.92, notes[b], base_ + (b == 0 ? 6 : 0), out);
            if (sk) { put(2.5, 0.15, notes[b], rng_.range(kGhostVelLo, kGhostVelHi), out, 2); skip = false; barsSinceSkip_ = 0; }  // „skip” (martwa nuta na „i”)
        }
    }
    bool pushed_ = false, skip0_ = false; int ch_ = 2; Rng rng_{1}; Humanizer hum_; int last_ = 40, base_ = 74, barsSinceSkip_ = 0; double bar0_ = 0, bpm_ = 120, r8_ = 0.5, r16_ = 0.5;
};

} // namespace jazz
