// jazz-silnik: rdzeń (bez JUCE, bez alokacji w czasie gry). C++17.
#pragma once
#include "Tables.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>

namespace jazz {

// ---------- losowość deterministyczna (ziarno = „Wariacja”) ----------
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed = 1) : s(seed ? seed : 0x9E3779B9u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (next() >> 8) * (1.0f / 16777216.0f); }                 // [0,1)
    int range(int lo, int hi) { return lo + int(next() % uint32_t(hi - lo + 1)); } // [lo,hi]
    bool chance(float p) { return uni() < p; }
    float gauss() { float u1 = std::max(uni(), 1e-7f), u2 = uni(); return std::sqrt(-2.f * std::log(u1)) * std::cos(6.2831853f * u2); }
};

// ---------- akordy ----------
struct Chord { int8_t root = 0; Quality q = Q_maj7; int8_t bass = -1; bool valid = false; };

inline int parseRoot(const char*& p) {
    static const int base[7] = {9, 11, 0, 2, 4, 5, 7}; // A B C D E F G
    if (*p < 'A' || *p > 'G') return -1;
    int r = base[*p - 'A']; ++p;
    while (*p == '#' || *p == 'b') { r += (*p == '#') ? 1 : -1; ++p; }
    return (r % 12 + 12) % 12;
}

// "Am9", "Bbmaj7/D", "G13sus", "E7alt", "F#m7b5"
inline Chord parseChord(const char* s) {
    Chord c; const char* p = s; int r = parseRoot(p); if (r < 0) return c;
    char suf[16] = {0}; int n = 0;
    while (*p && *p != '/' && n < 15) suf[n++] = *p++;
    if (*p == '/') { ++p; int b = parseRoot(p); if (b >= 0) c.bass = int8_t(b); }
    c.root = int8_t(r); c.valid = true; c.q = Q_maj7;
    for (int i = 0; i < kNumSymbols; ++i) if (std::strcmp(suf, kSymbols[i].suffix) == 0) { c.q = kSymbols[i].q; return c; }
    for (int i = 0; i < kNumSymbols; ++i) {               // prefiks najdłuższy (np. "m11b13" -> "m11")
        size_t L = std::strlen(kSymbols[i].suffix);
        if (L && std::strncmp(suf, kSymbols[i].suffix, L) == 0) { c.q = kSymbols[i].q; return c; }
    }
    return c;
}

inline const QualityDef& def(const Chord& c) { return kQualities[c.q]; }
inline int rel(const Chord& c, int midi) { return ((midi - c.root) % 12 + 12) % 12; }
inline bool inList(const int8_t* xs, int n, int v) { for (int i = 0; i < n; ++i) if (xs[i] == v) return true; return false; }
inline bool isChordTone(const Chord& c, int m) { auto& d = def(c); return inList(d.tones, d.nTones, rel(c, m)); }
inline bool isTension(const Chord& c, int m) { auto& d = def(c); return inList(d.tensions, d.nTensions, rel(c, m)); }
inline bool isAvoid(const Chord& c, int m) { auto& d = def(c); return inList(d.avoid, d.nAvoid, rel(c, m)); }
inline bool inScale(const Chord& c, int m) { auto& d = def(c); return inList(d.scale, d.nScale, rel(c, m)); }
inline bool fitsStrong(const Chord& c, int m) { return isChordTone(c, m) || isTension(c, m); }

// najbliższy dźwięk spełniający warunek, w zakresie [lo,hi]
template <class Pred> int nearest(int target, int lo, int hi, Pred ok) {
    for (int d = 0; d < 24; ++d) {
        if (target - d >= lo && target - d <= hi && ok(target - d)) return target - d;
        if (d && target + d >= lo && target + d <= hi && ok(target + d)) return target + d;
    }
    return std::clamp(target, lo, hi);
}
// krok po skali akordu: k>0 w górę, k<0 w dół
inline int scaleStep(const Chord& c, int m, int k) {
    int s = k > 0 ? 1 : -1;
    for (int i = 0; i < std::abs(k); ++i) { m += s; int g = 0; while (!inScale(c, m) && g++ < 12) m += s; }
    return m;
}

// ---------- progresja: do 2 akordów na takt (na 1 i na 3) ----------
struct BarChords { Chord a, b; bool split = false; };   // split: b od miary 3
inline const Chord& chordAt(const BarChords& bc, double beat) { return (bc.split && beat >= 2.0) ? bc.b : bc.a; }

template <int MaxBars = 256> struct Progression {
    BarChords bars[MaxBars]; int n = 0;
    // "Am9 Fmaj7 | Gmaj7 G6" : '|' rozdziela takty, 2 akordy w takcie = po pół taktu. Bez '|' : 1 akord = 1 takt.
    bool parse(const char* s) {
        n = 0; char tok[24]; bool hasBar = std::strchr(s, '|') != nullptr;
        const char* p = s; Chord pend[2]; int np = 0;
        auto flush = [&]() { if (!np || n >= MaxBars) { np = 0; return; } bars[n].a = pend[0]; bars[n].split = np > 1; bars[n].b = np > 1 ? pend[1] : pend[0]; ++n; np = 0; };
        while (*p) {
            while (*p == ' ' || *p == '\t' || *p == '\n') ++p;
            if (!*p) break;
            if (*p == '|') { flush(); ++p; continue; }
            int k = 0; while (*p && *p != ' ' && *p != '|' && *p != '\t' && *p != '\n' && k < 23) tok[k++] = *p++; tok[k] = 0;
            Chord c = parseChord(tok); if (!c.valid) continue;
            if (!hasBar) { pend[0] = c; np = 1; flush(); } else if (np < 2) pend[np++] = c;
        }
        flush(); return n > 0;
    }
    const BarChords& bar(int i) const { return bars[((i % n) + n) % n]; }
};

// ---------- zdarzenia ----------
enum EvType : uint8_t { EV_NOTE = 0, EV_CC, EV_BEND };
struct Event {
    double ppq;       // start (ćwierćnuty od początku utworu)
    double len;       // dla nut
    uint8_t type, ch, data1, data2; // nuta: pitch/vel, CC: nr/wartość
    int16_t bend;     // -8192..8191
    uint8_t inst;     // Instrument
    uint8_t flags;    // 1 = ozdobnik, 2 = ghost, 4 = antycypacja
};

template <int Cap = 512> struct EventBuffer {
    Event e[Cap]; int n = 0;
    void clear() { n = 0; }
    bool push(const Event& x) { if (n >= Cap) return false; e[n++] = x; return true; }
    bool note(double ppq, double len, int pitch, int vel, int ch, int inst, int flags = 0) {
        Event x{ppq, len, EV_NOTE, uint8_t(ch), uint8_t(std::clamp(pitch, 0, 127)), uint8_t(std::clamp(vel, 1, 127)), 0, uint8_t(inst), uint8_t(flags)};
        return push(x);
    }
    bool cc(double ppq, int num, int val, int ch, int inst) { Event x{ppq, 0, EV_CC, uint8_t(ch), uint8_t(num), uint8_t(std::clamp(val, 0, 127)), 0, uint8_t(inst), 0}; return push(x); }
    bool bend(double ppq, int v, int ch, int inst) { Event x{ppq, 0, EV_BEND, uint8_t(ch), 0, 0, int16_t(std::clamp(v, -8192, 8191)), uint8_t(inst), 0}; return push(x); }
};

inline double msToBeats(double ms, double bpm) { return ms / 1000.0 * bpm / 60.0; }
inline double beatsToMs(double b, double bpm) { return b * 60.0 / bpm * 1000.0; }

// Swing: pozycja w siatce prostej -> pozycja zaswingowana. r8 = gdzie leży ósemka „i” (0.5 straight, 0.66 triola),
// r16 = to samo dla drugiej szesnastki w ósemce (0.5 straight, ~0.54 lekki shuffle).
inline double applySwing(double beatPos, double r8, double r16) {
    double b = std::floor(beatPos), f = beatPos - b;
    auto map8 = [&](double x) { return x <= 0.5 ? x / 0.5 * r8 : r8 + (x - 0.5) / 0.5 * (1.0 - r8); };
    double e = std::floor(f * 2.0) * 0.5, g = (f - e) / 0.5;                     // w ósemce: 0..1
    double g2 = g <= 0.5 ? g / 0.5 * r16 : r16 + (g - 0.5) / 0.5 * (1.0 - r16);
    double straight16 = e + g2 * 0.5;
    return b + map8(straight16);
}

} // namespace jazz
