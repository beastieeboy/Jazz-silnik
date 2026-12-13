// Melodia / saksofon / prawa ręka fortepianu (skill §7): frazy z oddechem, motyw i wariacje, nie „kwadratowo”,
// dźwięki akordu na mocnych częściach, ozdobniki (przednutka, tryl, obiegnik, przebieg przed frazą), scoop i vibrato saksu.
#pragma once
#include "Core.h"
#include "Humanize.h"

namespace jazz {

enum MelodyRole : uint8_t { ROLE_LEAD = 0, ROLE_ANSWER };

struct MelodyConfig {
    Instrument inst = I_SAX; int channel = 3; MelodyRole role = ROLE_LEAD;
    float ornaments = 1.0f;   // 0..1: ile ozdobników (ballada 0.6–0.8, groove 1.0)
    float density = 0.5f;     // 0..1: ile nut (smooth jazz 0.3–0.5)
    bool saxExpression = true; // scoop (pitch bend ±2 półtony w instrumencie!), vibrato CC1, oddech CC11
    int velTrim = -6;         // saks ~3 dB ciszej niż „wydaje się dobrze” (skill §9)
    bool reactive = false;
    float virtuosity = 0.5f;  // 0..1: ile biegników po skalach, tryli, oktaw i jak długie frazy (w stylu bebopowego pianisty)    // krótkie zagrywki z zestawu, długie czekanie: wchodzi, gdy bębny „zawołają” (cue)
};

// Zestaw zagrywek: element = {długość w miarach, rodzaj, krok}. Rodzaje: A = następny dźwięk akordu (krok +/-),
// S = krok po skali, C = chromatycznie (półtony), R = pauza. Ostatnia nuta zawsze ląduje na dźwięku akordu.
struct LickEl { float d; char kind; int8_t k; };
struct Lick { LickEl e[9]; int n; float energy; };   // energy: 0 spokojna .. 1 gęsta
inline constexpr Lick kLicks[] = {
    {{{0.5f,'A',0},{0.5f,'A',1},{0.5f,'A',1},{0.5f,'A',1},{1.5f,'S',1}}, 5, 0.5f},                       // arpeggio w górę do 9
    {{{0.25f,'S',0},{0.25f,'S',-1},{0.25f,'S',-1},{0.25f,'S',-1},{0.25f,'S',-1},{0.25f,'S',-1},{1.5f,'A',0}}, 7, 0.9f},   // przebieg w dół
    {{{0.5f,'S',1},{0.5f,'S',-2},{0.5f,'C',1},{1.5f,'A',0}}, 4, 0.4f},                                    // okrążenie celu
    {{{0.5f,'C',-1},{0.5f,'C',1},{1.0f,'A',-1},{0.5f,'R',0},{1.0f,'A',0}}, 5, 0.3f},                      // bluesowe „pół tonu pod tercją”
    {{{0.5f,'A',0},{1.5f,'S',-1}}, 2, 0.1f},                                                              // krótkie „du-dat”
    {{{0.25f,'S',0},{0.25f,'S',1},{0.5f,'S',-1},{1.5f,'S',-1}}, 4, 0.6f},                                 // obrót szesnastkowy
    {{{0.5f,'S',0},{0.5f,'S',1},{1.0f,'S',1},{0.5f,'S',-2},{0.5f,'S',1},{1.5f,'A',0}}, 6, 0.6f},          // sekwencja o krok niżej
    {{{0.5f,'R',0},{0.5f,'A',0},{0.5f,'R',0},{0.5f,'A',0},{1.0f,'S',1},{1.0f,'A',0}}, 6, 0.3f},           // rytmiczne powtórzenie z „i”
    {{{1.5f,'A',1},{0.5f,'C',-1},{2.0f,'A',0}}, 3, 0.0f},                                                 // długi dźwięk i opadnięcie
    {{{0.25f,'C',-1},{0.25f,'S',1},{0.5f,'A',1},{0.5f,'A',1},{0.25f,'S',-1},{0.25f,'S',-1},{1.5f,'A',0}}, 7, 1.0f},     // bebopowy zawijas
    {{{0.5f,'A',2},{0.5f,'S',-1},{0.5f,'S',-1},{0.5f,'C',-1},{1.0f,'A',0},{0.5f,'R',0},{0.5f,'S',1}}, 7, 0.7f},         // zejście z góry + odbicie
    {{{1.0f,'A',0},{1.0f,'A',0}}, 2, 0.0f},                                                               // dwie nuty, jak odpowiedź na werbel
};
inline constexpr int kNumLicks = int(sizeof(kLicks) / sizeof(kLicks[0]));

struct PNote { double t, len; int8_t p, p2; uint8_t vel, flags; }; // p2 = dublowanie oktawą (fortepian) lub -1

class Melodist {
public:
    static constexpr int kMax = 160;
    void init(const MelodyConfig& cfg, uint32_t seed) {
        cfg_ = cfg; rng_ = Rng(seed * 15485863u + 7); hum_.init(cfg.inst, seed + 31);
        n_ = 0; nextStart_ = (cfg.role == ROLE_LEAD) ? 0.5 : 1e9; lastEnd_ = -10; emittedUntil_ = -10; lastLick_ = -1; lastPitch_ = center(); motifN_ = 0; pauseCount_ = 0; barsSinceTrill_ = 4;
    }
    // sterowanie z zewnątrz (forma, bębny)
    void setDensity(float d) { cfg_.density = std::clamp(d, 0.05f, 1.0f); }
    float density() const { return cfg_.density; }
    void setStart(double ppq) { if (cfg_.role == ROLE_LEAD) nextStart_ = ppq; }
    void restUntil(double ppq) { if (cfg_.role == ROLE_LEAD && nextStart_ < ppq) nextStart_ = ppq; }
    int lo() const { return kFeel[cfg_.inst].lo; }
    int hi() const { return cfg_.inst == I_PIANO ? 84 : kFeel[cfg_.inst].hi; }
    int center() const { return cfg_.inst == I_PIANO ? 69 : (lo() + hi()) / 2; }

    // generuje frazy z wyprzedzeniem do końca taktu `bar` (+1 takt zapasu)
    template <class Prog> void prepare(int bar, const Prog& prog) {
        double horizon = (bar + 2) * 4.0;
        while (cfg_.role == ROLE_LEAD && nextStart_ - 1.0 < horizon && n_ < kMax - 40) phrase(nextStart_, prog, false, 0, 0);
    }
    // Zagrywka na zawołanie bębnów: od `at` (pełne miary), od razu do `out` (nie czeka na plan taktu).
    // Zwraca false, gdy saks jeszcze gra (nie przerywa sam siebie). energy 0..1 = jak mocno zagrali bębny.
    template <class Prog, int Cap> bool cue(double at, float energy, const Prog& prog, double bpm, double r8, double r16, EventBuffer<Cap>& out, bool force = false) {
        if (cfg_.role != ROLE_LEAD || (!force && at < emittedUntil_ + 0.25)) return false;
        if (force) emittedUntil_ = at;
        n_ = 0;                                                   // niewyemitowana fraza z planu ustępuje odpowiedzi na bębny
        double end = lick(at, prog, energy);
        if (rng_.chance(0.5f * cfg_.virtuosity)) end = run(std::ceil(end * 2.0) / 2.0, prog, 4 * rng_.range(1, 1 + int(cfg_.virtuosity * 3)));
        for (int b = int(std::floor(at / 4.0)); b * 4.0 < end + 0.01; ++b) emitBar(b, bpm, r8, r16, out);
        lastEnd_ = end;
        nextStart_ = std::ceil((end + waitBeats()) * 2.0) / 2.0;
        return true;
    }
    double busyUntil() const { return emittedUntil_; }
    // czy w oknie [a,b) gra (do call-response compingu)
    bool busy(double a, double b) const { for (int i = 0; i < n_; ++i) if (N_[i].t < b && N_[i].t + N_[i].len > a) return true; return false; }
    // pauzy prowadzącego: [koniec frazy, początek następnej] — do odpowiedzi drugiego instrumentu
    double lastRestStart() const { return lastEnd_; }
    double nextPhraseStart() const { return nextStart_; }

    // ROLE_ANSWER: krótka odpowiedź 3–6 nut w oknie [a,b) z fragmentem motywu prowadzącego
    template <class Prog> void answer(double a, double b, const Prog& prog, const Melodist* leader) {
        if (b - a < 1.5 || n_ > kMax - 20) return;
        if (leader && leader->motifN_) { motifN_ = std::min(leader->motifN_, 4); for (int i = 0; i < motifN_; ++i) { motifDur_[i] = leader->motifDur_[i]; motifInt_[i] = int8_t(-leader->motifInt_[i]); } }
        phrase(a, prog, true, a, b);
    }

    template <int Cap> void emitBar(int bar, double bpm, double r8, double r16, EventBuffer<Cap>& out) {
        double b0 = bar * 4.0, b1 = b0 + 4.0; int k = 0;
        for (int i = 0; i < n_; ++i) {
            const PNote& x = N_[i];
            if (x.t >= b1) { N_[k++] = x; continue; }
            if (x.t < b0 - 0.001) continue;                       // przeterminowane (skok transportu)
            double pos = x.t - b0; double t = applySwing(pos, r8, r16);
            double ms = (x.flags & 1) ? hum_.nextMs() * 0.5 + kFeel[cfg_.inst].offsetMs * 0.5 : hum_.nextMs();
            if (x.flags & 8) ms += 8;                             // wejście frazy po pauzie trochę później (laid back)
            double st = b0 + t + msToBeats(ms, bpm), len = std::max(0.05, x.len * ((x.flags & 1) ? 0.95 : 0.97));
            int vel = std::clamp(int(x.vel) + cfg_.velTrim, 1, 127);
            if (!(x.flags & 1)) vel = hum_.clampVel(vel);
            if (cfg_.inst == I_SAX && cfg_.saxExpression && !(x.flags & 1)) expr(st, len, vel, bpm, out);
            out.note(st, len, x.p, vel, cfg_.channel, cfg_.inst, x.flags & 1);
            emittedUntil_ = std::max(emittedUntil_, x.t + x.len);
            if (x.p2 >= 0) out.note(st + msToBeats(4, bpm), len, x.p2, vel - 8, cfg_.channel, cfg_.inst, x.flags & 1);
        }
        n_ = k;
    }

private:
    template <class Prog> const Chord& chordAtAbs(const Prog& prog, double t) const { int b = int(std::floor((t + 1e-6) / 4.0)); return chordAt(prog.bar(b), std::max(0.0, t - b * 4.0)); }
    bool strongPos(double t, double d) const { double f = t + 1e-6 - 4.0 * std::floor((t + 1e-6) / 4.0); return d >= 1.0 || std::fabs(f) < 0.01 || std::fabs(f - 2.0) < 0.01; }
    int reflect(int p) const { while (p > hi() || p < lo()) p = p > hi() ? 2 * hi() - p : 2 * lo() - p; return p; }

    void add(double t, double len, int p, int vel, int flags, int p2 = -1) {
        if (n_ >= kMax) return;
        N_[n_++] = PNote{t, len, int8_t(std::clamp(p, 0, 127)), int8_t(p2), uint8_t(std::clamp(vel, 1, 127)), uint8_t(flags)};
    }

    // jedna fraza od czasu S (absolutne miary). answerMode: krótka odpowiedź w oknie [wa,wb).
    // jedna zagrywka z zestawu od S; zwraca koniec. Wybór wg energii bębnów, bez powtarzania ostatniej.
    template <class Prog> double lick(double S, const Prog& prog, float energy) {
        int best = 0; float bestSc = 1e9f;
        for (int k = 0; k < 4; ++k) { int i = rng_.range(0, kNumLicks - 1); if (i == lastLick_) continue; float sc = std::fabs(kLicks[i].energy - energy) + rng_.uni() * 0.25f; if (sc < bestSc) { bestSc = sc; best = i; } }
        lastLick_ = best; const Lick& L = kLicks[best];
        double t = S; const Chord& c0 = chordAtAbs(prog, S);
        int p = nearest(std::clamp(lastPitch_ + rng_.range(-3, 3), lo() + 4, hi() - 6), lo(), hi(), [&](int m) { return isChordTone(c0, m); });
        const int vel0 = 64 + int(18 * energy) + rng_.range(-3, 3);
        bool first = true;
        for (int i = 0; i < L.n; ++i) {
            const LickEl& e = L.e[i]; const Chord& c = chordAtAbs(prog, t);
            if (e.kind == 'R') { t += e.d; continue; }
            if (e.kind == 'A') {
                if (e.k == 0) p = nearest(p, lo(), hi(), [&](int m) { return isChordTone(c, m); });
                else { int s = e.k > 0 ? 1 : -1; for (int j = 0; j < std::abs(e.k); ++j) { int q = p + s; while (!isChordTone(c, q) && std::abs(q - p) < 12) q += s; p = q; } }
            } else if (e.kind == 'S') { p = (i == 0 || e.k == 0) ? nearest(p, lo(), hi(), [&](int m) { return inScale(c, m); }) : scaleStep(c, p, e.k); }
            else p += e.k;
            const double f = t - 4.0 * std::floor(t / 4.0);
            const bool strong = e.d >= 0.95 || std::fabs(f) < 0.01 || std::fabs(f - 2.0) < 0.01 || i == L.n - 1;
            if (strong) p = nearest(p, lo(), hi(), [&](int m) { return fitsStrong(c, m) && !isAvoid(c, m); });   // mocne miejsca: akord lub napięcie
            else if (isAvoid(c, p)) p = scaleStep(c, p, -1);
            p = reflect(p);
            int v = vel0 + (e.d >= 1.0 ? 3 : 0) - (e.d < 0.3 ? 5 : 0);
            add(t, e.d, p, v, 0); (void)first;   // zagrywka ma siedzieć z bębnami: bez opóźnienia wejścia
            t += e.d;
        }
        if (n_ > 0 && N_[n_ - 1].len >= 1.0 && rng_.chance(0.6f * cfg_.virtuosity * cfg_.ornaments)) {   // tryl na końcu zagrywki
            PNote last = N_[--n_]; addLong(last.t, last.len, last.p, last.vel, prog);
        } else if (n_ > 0 && N_[n_ - 1].len >= 1.5 && rng_.chance(0.5f * cfg_.ornaments)) {   // ozdobnik na końcu: przednutka do ostatniej nuty
            PNote last = N_[n_ - 1]; add(last.t - 0.125, 0.11, last.p - 1, last.vel - 14, 1);
        }
        lastPitch_ = p;
        return t;
    }
    // biegnik szesnastkowy po skali (bebop): na miarach dźwięki akordu, między nimi skala, czasem chromatyczne podejście; koniec na dźwięku akordu
    template <class Prog> double run(double S, const Prog& prog, int nNotes) {
        double t = S; int p = lastPitch_; int dir = (p > (lo() + hi()) / 2) ? -1 : 1;
        if (rng_.chance(0.3f)) dir = -dir;
        const int vel = 62 + int(10 * cfg_.virtuosity);
        for (int i = 0; i < nNotes; ++i) {
            const Chord& c = chordAtAbs(prog, t);
            const double f = t - std::floor(t);
            if (i > 0) {
                if (f < 0.01) { int q = p + dir; while (!(fitsStrong(c, q) && !isAvoid(c, q)) && std::abs(q - p) < 5) q += dir; p = q; }   // miara: dźwięk akordu
                else if (f > 0.7 && rng_.chance(0.35f)) { const Chord& nc = chordAtAbs(prog, t + 0.25); int tgt = nearest(p + dir * 2, lo(), hi(), [&](int m) { return isChordTone(nc, m); }); p = tgt - dir; }   // chromatycznie pod cel
                else p = scaleStep(c, p, dir);
            } else p = nearest(p, lo(), hi(), [&](int m) { return inScale(c, m); });
            if (p >= hi() - 1 || p <= lo() + 1) { dir = -dir; p = reflect(p); }
            else if (rng_.chance(0.12f)) dir = -dir;                       // zawijas
            const double strongF = t - 4.0 * std::floor(t / 4.0);
            if (std::fabs(strongF) < 0.01 || std::fabs(strongF - 2.0) < 0.01) p = nearest(p, lo(), hi(), [&](int m) { return fitsStrong(c, m) && !isAvoid(c, m); });
            add(t, 0.25, p, vel + (f < 0.01 ? 6 : 0) + rng_.range(-4, 4), 0);
            t += 0.25;
        }
        const Chord& ce = chordAtAbs(prog, t);
        p = nearest(p, lo(), hi(), [&](int m) { return fitsStrong(ce, m) && !isAvoid(ce, m); });
        const double endLen = 1.0 + 0.5 * rng_.range(0, 2);
        addLong(t, endLen, p, vel + 4, prog);
        lastPitch_ = p;
        return t + endLen;
    }
    // długa nuta: czasem tryl (wirtuozeria), u pianisty czasem oktawa
    template <class Prog> void addLong(double t, double len, int p, int vel, const Prog& prog) {
        const Chord& c = chordAtAbs(prog, t); int up = scaleStep(c, p, 1); if (up - p > 2) up = p + 2;
        const Chord& c2 = chordAtAbs(prog, t + 0.75);
        const bool same = c2.root == c.root && c2.q == c.q;
        int p2 = (cfg_.inst == I_PIANO && rng_.chance(0.6f * cfg_.virtuosity)) ? p - 12 : -1;
        if (len >= 1.0 && same && rng_.chance(0.65f * cfg_.virtuosity * cfg_.ornaments)) {
            const int k = len >= 1.5 ? 6 : 4;
            for (int q = 0; q < k; ++q) add(t + q * 0.125, 0.12, q % 2 ? up : p, vel - 6, 1);
            add(t + k * 0.125, len - k * 0.125, p, vel, 1, p2);
        } else add(t, len, p, vel, 0, p2);
    }
    double waitBeats() { return 5.0 + rng_.uni() * (5.0 + 6.0 * (1.0 - cfg_.density)); }   // czeka ~1,5–4 takty: zwykle wcześniej zawołają go bębny

    template <class Prog> void phrase(double S, const Prog& prog, bool answerMode, double wa, double wb) {
        if (cfg_.reactive && !answerMode && rng_.chance((0.25f + 0.35f * cfg_.virtuosity) * (motifLocked_ ? 0.4f : 1.f))) {   // tryb reaktywny: czasem zagrywki z rzędu; zwykle treściwa fraza z motywem (niżej)
            const float v = cfg_.virtuosity;
            double e = rng_.chance(0.45f * v) ? run(S, prog, 4 * rng_.range(1, 1 + int(v * 3))) : lick(S, prog, cfg_.density);
            const int extra = int(v * 3.0f * rng_.uni() + (rng_.chance(0.3f + 0.4f * cfg_.density) ? 1 : 0));   // dłuższe zdania przy wysokiej wirtuozerii
            for (int k = 0; k < extra && e - S < 8.0; ++k) {   // zdanie max ~3,5 taktu, potem oddech
                const double s2 = std::ceil((e + (rng_.chance(0.5f) ? 0.0 : 0.5)) * 2.0) / 2.0;
                e = rng_.chance(0.5f * v) ? run(s2, prog, 4 * rng_.range(1, std::max(1, std::min(1 + int(v * 4), int((12.0 - (s2 - S)) / 1.0) - 1)))) : lick(s2, prog, cfg_.density);
            }
            lastEnd_ = e; nextStart_ = std::ceil((e + waitBeats()) * 2.0) / 2.0;
            double f = nextStart_ - 4.0 * std::floor(nextStart_ / 4.0); if (f < 0.01 && rng_.chance(0.5f)) nextStart_ += rng_.chance(0.5f) ? 0.5 : -0.5;
            return;
        }
        // 1. rytm
        double durs[24]; int nd = 0;
        double maxBeats = answerMode ? std::min(4.0, wb - wa - 0.25) : beatsFor();
        const double kMaxPhrase = 13.0;   // ~3,5 taktu grania bez oddechu (z przebiegiem przed frazą < 4 takty)
        bool reuse = !answerMode && motifN_ >= 2 && rng_.chance(motifLocked_ ? 0.85f : 0.6f);   // z tematem: rozwijamy jego motyw
        double tot = 0;
        maxBeats = std::min(maxBeats, 12.0);
        if (reuse || (answerMode && motifN_)) for (int i = 0; i < motifN_ && tot < maxBeats - 1; ++i) { durs[nd++] = motifDur_[i]; tot += motifDur_[i]; }
        if (reuse && rng_.chance(0.4f)) S += 0.5;                                      // przesunięcie rytmiczne motywu
        while (tot < maxBeats - 1.0 && nd < 20) {
            float u = rng_.uni(), dens = cfg_.density; double d;
            if (u < 0.30f + 0.25f * dens) d = 0.5; else if (u < 0.55f + 0.15f * dens) d = 1.0; else if (u < 0.70f + 0.10f * dens) { durs[nd++] = 0.25; d = 0.25; tot += 0.25; } else if (u < 0.85f) d = 1.5; else d = 2.0;
            durs[nd++] = d; tot += d;
            if (answerMode && nd >= 6) break;
        }
        double last = answerMode ? std::max(0.5, std::min(1.5, wb - 0.25 - (S + tot))) : 1.5 + rng_.range(0, 3) * 0.5;   // fraza kończy się długą nutą
        if (!answerMode && tot + last > kMaxPhrase) last = std::max(1.0, kMaxPhrase - tot);
        if (nd < 20) { durs[nd++] = last; tot += last; }
        if (!reuse && !answerMode && !motifLocked_) { motifN_ = std::min(nd - 1, 5); for (int i = 0; i < motifN_; ++i) motifDur_[i] = durs[i]; }

        // 2. wysokości: łuk do szczytu (~60% frazy), mocne = dźwięki akordu/napięcia, słabe = skala
        int startP = std::clamp(lastPitch_ + rng_.range(-4, 4), lo() + 3, hi() - 7);
        int amp = rng_.range(4, 9);
        int pitches[24] = {0}; double t = S; int prev = startP;
        for (int i = 0; i < nd; ++i) {
            double x = nd > 1 ? double(i) / (nd - 1) : 0; double arc = x <= 0.6 ? x / 0.6 : 1.0 - (x - 0.6) / 0.4 * 1.2;
            int desired = startP + int(std::lround(amp * arc));
            if ((reuse || answerMode) && i < motifN_ && i > 0) desired = prev + motifInt_[i];
            desired = reflect(desired);
            const Chord& c = chordAtAbs(prog, t);
            bool strong = strongPos(t, durs[i]) || i == nd - 1;
            int p;
            if (strong) {
                p = nearest(desired, lo(), hi(), [&](int m) { return fitsStrong(c, m) && !isAvoid(c, m); });
                if (i == nd - 1) p = nearest(desired, lo(), hi(), [&](int m) { int r = rel(c, m); return !isAvoid(c, m) && (isChordTone(c, m) ? (r != 0 || rng_.chance(0.2f)) : (r == 2)); }); // koniec frazy: 3/5/7/9
            } else p = nearest(desired, lo(), hi(), [&](int m) { return inScale(c, m); });
            if (p == prev && i > 0 && rng_.chance(0.7f)) { int q = scaleStep(c, p, desired >= p ? 1 : -1); if (q >= lo() && q <= hi() && (!strong || (fitsStrong(c, q) && !isAvoid(c, q)))) p = q; }
            pitches[i] = p; if (!reuse && !answerMode && !motifLocked_ && i < 5) motifInt_[i] = int8_t(i ? p - prev : 0);
            prev = p; t += durs[i];
        }
        int top = *std::max_element(pitches, pitches + nd);

        // 3. przebieg w pauzie przed frazą (co druga pauza ≥1,5 miary)
        bool afterRest = S - lastEnd_ >= 1.5;
        if (!answerMode && afterRest) {
            ++pauseCount_;
            if (pauseCount_ % 2 == 0 && rng_.chance(0.8f * cfg_.ornaments)) {
                bool piano = cfg_.inst == I_PIANO; int k = (piano && rng_.chance(0.5f)) ? 8 : 4; double L = k == 8 ? 0.125 : 0.25;
                const Chord& c = chordAtAbs(prog, S - 0.5); int tgt = pitches[0];
                int from = scaleStep(c, tgt, rng_.chance(0.5f) ? (k - 1) : -(k - 1));
                for (int q = 0; q < k - 1; ++q) { int m = scaleStep(c, from, from > tgt ? -q : q); add(S - k * L + q * L, L, reflect(m), 60 + q * 3, 1); }
                add(S - L, L, tgt - 1, 64, 1);                                            // ostatnia chromatycznie od dołu
            }
        }

        // 4. nuty + ozdobniki + dynamika
        t = S; double phraseLen = tot; bool trillDone = false;
        for (int i = 0; i < nd; ++i) {
            double d = durs[i]; int p = pitches[i];
            double x = (t - S) / phraseLen; double arc = 1.0 - std::fabs(x - 0.6) / 0.6;
            int v = 60 + int(22 * (0.35 + 0.5 * arc)) + (d >= 1.5 ? 4 : 0) + (p == top ? 5 : 0) + rng_.range(-3, 3);
            const Chord& c = chordAtAbs(prog, t);
            int up = scaleStep(c, p, 1); if (up - p > 2) up = p + 2;
            double s0 = t, len = d; int fl = (i == 0 && afterRest) ? 8 : 0;
            if (d >= 1.0 && i > 0 && rng_.chance(0.55f * cfg_.ornaments) && N_[n_ - 1].t + N_[n_ - 1].len > t - 0.13) {   // przednutka
                PNote& pv = N_[n_ - 1]; if (pv.len > 0.25) pv.len -= 0.125;
                add(t - 0.125, 0.11, rng_.chance(0.6f) ? p - 1 : up, v - 14, 1);
            }
            bool lastNote = i == nd - 1;
            const Chord& c2 = chordAtAbs(prog, t + 0.5);
            bool sameAfter = c2.root == c.root && c2.q == c.q;   // tryl przesuwa nutę o 1/8: nie przez zmianę akordu
            if (lastNote && sameAfter && d >= 1.5 && barsSinceTrill_ >= 4 && rng_.chance(0.6f * cfg_.ornaments)) {          // tryl 32-kowy
                for (int q = 0; q < 4; ++q) add(s0 + q * 0.125, 0.12, q % 2 ? up : p, v - 6, 1);
                s0 += 0.5; len -= 0.5; trillDone = true; barsSinceTrill_ = 0;
            }
            int p2 = -1;
            if (cfg_.inst == I_PIANO && d >= 0.5 && std::fmod(std::floor(t / 4.0), 4.0) >= 2.0) p2 = p - 12; // oktawy w 2. połowie frazy 4-taktowej
            if (lastNote && !trillDone && d >= 2.0 && rng_.chance(0.5f * cfg_.ornaments)) {                    // obiegnik przed pauzą
                add(s0, len - 1.0, p, v, fl, p2);
                int seq[4] = {up, p, p - 1, p}; for (int q = 0; q < 4; ++q) add(s0 + len - 1.0 + q * 0.25, 0.25, seq[q], q % 2 ? v - 6 : v - 2, 1);
            } else add(s0, len, p, v, fl, p2);
            t += d;
        }
        barsSinceTrill_ += int(std::ceil(tot / 4.0));
        lastPitch_ = pitches[nd - 1];
        if (answerMode) return;
        lastEnd_ = S + tot;
        // 5. oddech + następny start (nie „kwadratowo”: przedtakty i różne miejsca)
        double rest = 2.5 + rng_.uni() * (2.5 + 2.0 * (1.0 - cfg_.density));   // ≥1,5 miary ciszy nawet z przebiegiem (1 miara) przed frazą
        double ns = std::ceil((lastEnd_ + rest) * 2.0) / 2.0;
        double f = ns - 4.0 * std::floor(ns / 4.0);
        if (f < 0.01 && rng_.chance(0.6f)) ns += (rng_.chance(0.5f) && ns - 0.5 - lastEnd_ >= 1.5) ? -0.5 : (rng_.chance(0.5f) ? 0.5 : 1.0);
        nextStart_ = ns;
    }
    double beatsFor() {   // długość frazy 1–4 takty (miesza długości), max ~4 takty grania
        float u = rng_.uni(); int bars = u < 0.15f ? 1 : (u < 0.6f ? 2 : (u < 0.8f ? 3 : 4));
        return bars * 4.0 - 1.0 - rng_.range(0, 2) * 0.5;
    }
    template <int Cap> void expr(double st, double len, int vel, double bpm, EventBuffer<Cap>& out) {
        int ch = cfg_.channel; double lenMs = beatsToMs(len, bpm);
        out.cc(st - msToBeats(2, bpm), 11, 64 + vel / 3, ch, cfg_.inst);              // oddech/ekspresja łukiem z velocity
        if (lenMs > 350 && rng_.chance(0.35f)) {                                         // scoop: -90 centów -> 0 w ~60 ms
            for (int q = 0; q <= 4; ++q) out.bend(st + msToBeats(q * 15.0, bpm), int(-0.45 * 8192 * (1.0 - q / 4.0)), ch, cfg_.inst);
        }
        if (lenMs > 600) {                                                               // vibrato opóźnione (CC1) i reset
            out.cc(st, 1, 0, ch, cfg_.inst);
            for (int q = 1; q <= 3; ++q) out.cc(st + msToBeats(300 + q * 80.0, bpm), 1, 15 * q, ch, cfg_.inst);
            out.cc(st + len, 1, 0, ch, cfg_.inst);
        }
    }
    MelodyConfig cfg_; Rng rng_{1}; Humanizer hum_;
    PNote N_[kMax]; int n_ = 0;
    double nextStart_ = 0.5, lastEnd_ = -10, emittedUntil_ = -10; int lastPitch_ = 64, lastLick_ = -1;
    bool motifLocked_ = false;
public:
    // motyw z tematu utworu: improwizacja rozwija jego rytm i interwały zamiast losowych
    void seedMotif(const double* d, const int8_t* iv, int n) { motifN_ = std::clamp(n, 0, 5); for (int i = 0; i < motifN_; ++i) { motifDur_[i] = d[i]; motifInt_[i] = iv[i]; } motifLocked_ = motifN_ >= 2; }
    void unlockMotif() { motifLocked_ = false; }
private:
    double motifDur_[6]{}; int8_t motifInt_[6]{}; int motifN_ = 0; int pauseCount_ = 0, barsSinceTrill_ = 4;
    friend class Band;
};

} // namespace jazz
