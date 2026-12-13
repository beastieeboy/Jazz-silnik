// Tester konsolowy: syntetyczna perkusja (straight 16 i swing) + progresja -> partie zespołu.
// Sprawdza reguły ze skilla jazz-dogrywanie-na-zywo §12 i zapisuje pliki MIDI do odsłuchu.
#include "jazz/jazz.h"
#include "smf.h"
#include <cstdio>
#include <vector>
#include <map>
#include <string>
using namespace jazz;

struct DrumHit { double ppq; int note, vel; };
static std::vector<DrumHit> drumsBar(int bar, bool swing, double r, Rng& R, bool fill) {
    std::vector<DrumHit> h; double b0 = bar * 4.0;
    auto at = [&](double p, int n, int v) { h.push_back({b0 + p, n, std::clamp(v + R.range(-6, 6), 1, 127)}); };
    if (!swing) {     // smooth groove: stopa 1, 2+ (czasem), 3; cross-stick 2 i 4 w zwrotce; hh szesnastki z akcentami
        at(0, 36, 92); at(2.0, 36, 86); if (R.chance(0.5f)) at(2.5, 36, 70); if (R.chance(0.3f)) at(3.75, 36, 64);
        at(1, 37, 80); at(3, 37, 82);
        for (int s = 0; s < 16; ++s) { double p = s * 0.25; double f = p - std::floor(p);
            double sw = (std::fabs(f - 0.25) < 1e-6 || std::fabs(f - 0.75) < 1e-6) ? p + (r - 0.5) * 0.5 : p;   // 16-tkowy shuffle
            at(sw, 42, (s % 4 == 0) ? 84 : (s % 2 == 0 ? 70 : 52)); }
        at(1.5, 38, 30); at(3.75, 38, 28);   // ghosty
    } else {          // swing: ride 1, 2, 2a, 3, 4, 4a; hh pedał 2 i 4; stopa piórkowana; werbel comp
        for (int b = 0; b < 4; ++b) { at(b, 51, b % 2 ? 84 : 76); if (b % 2) { at(b + r, 51, 64); at(b, 44, 60); } }
        for (int b = 0; b < 4; ++b) at(b, 36, 32);
        if (R.chance(0.6f)) at(R.chance(0.5f) ? 1 + r : 3 + r, 38, 48);
    }
    if (fill) { for (int s = 0; s < 4; ++s) at(3.0 + s * 0.25, s < 2 ? 38 : 45, 96); at(3.0, 36, 90); }
    return h;
}

struct Scenario { const char* name; const char* prog; double bpm; bool swing; double r; BandConfig cfg; };

static int fails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++fails; std::printf("  FAIL: " __VA_ARGS__); std::printf("\n"); } } while (0)

int main(int argc, char** argv) {
    const char* outDir = argc > 1 ? argv[1] : ".";
    std::vector<Scenario> sc;
    BandConfig groove; groove.feel = 0; groove.compStaccato = false; groove.leadInst = I_SAX; groove.answerInst = I_PIANO; groove.leadDensity = 0.45f;
    BandConfig sw = groove; sw.leadDensity = 0.55f; sw.feel = 1; sw.compStaccato = true; sw.virtuosity = 1.0f;
    sc.push_back({"smooth_a-moll_80_straight", "Am9 Fmaj7 | Am9 Fmaj7 | Am9 Fmaj7 | Am9 C6 | Gmaj7 | Fmaj7 | Gmaj7 G6 | C6 | G6 Fmaj7 | G6 Am7 | G6 Fmaj7 | G6 Am7 | D7sus | Em7 | Cmaj7 | Em7", 80, false, 0.53, groove});
    sc.push_back({"smooth_es-moll_106_straight", "Ebm9 | Abm9 | Ebm9 | Abm9 | Bmaj7 | Bbm7 | Abm9 | Emaj7 | Ebm9 | Abm9 | Fm7b5 Bb7alt | Ebm9", 106, false, 0.52, groove});
    BandConfig palm = groove; palm.gtr.role = GTR_MUTED_GROOVE; palm.gtr.density = 0.6f;
    sc.push_back({"smooth_d-moll_96_palm_mute", "Dm9 | Gm9 | Dm9 | Bbmaj7 A7alt | Dm9 | Gm9 | Ebmaj7 | A7alt", 96, false, 0.53, palm});
    sc.push_back({"swing_F_140_iiVI", "Gm7 C7 | Fmaj7 | Am7b5 D7alt | Gm7 | Gm7 C7 | Am7 D7 | Gm7 C7 | Fmaj7 | Cm7 F7 | Bbmaj7 | Bbm7 Eb7 | Am7 D7alt | Gm7 | C7alt | Fmaj7 D7 | Gm7 C7", 140, true, 0.64, sw});

    for (auto& s : sc) {
        std::printf("== %s (%.0f BPM, %s, r=%.2f)\n", s.name, s.bpm, s.swing ? "swing" : "straight", s.r);
        for (uint32_t seed = 1; seed <= 6; ++seed) {
            Band band; s.cfg.seed = seed; band.init(s.cfg); band.setProgression(s.prog);
            Rng R(seed * 99); const int BARS = 64; std::vector<DrumHit> drum; std::vector<Event> all;
            EventBuffer<1024> buf;
            for (int bar = 0; bar < BARS; ++bar) {
                auto hits = drumsBar(bar, s.swing, s.r, R, bar % 8 == 7);
                for (auto& h : hits) drum.push_back(h);
            }
            std::sort(drum.begin(), drum.end(), [](const DrumHit& a, const DrumHit& b) { return a.ppq < b.ppq; });
            size_t di = 0;
            for (int bar = 0; bar < BARS; ++bar) {
                double planAt = bar * 4.0 - 1.0;   // 4. miara taktu bar-1 (jak we wtyczce od 0.5.0)
                while (di < drum.size() && drum[di].ppq < planAt) { band.drumNoteOn(drum[di].ppq, drum[di].note, drum[di].vel); ++di; }
                buf.clear(); band.planBar(bar, s.bpm, buf);
                for (int i = 0; i < buf.n; ++i) all.push_back(buf.e[i]);
            }
            // ---- testy ----
            double swingMeasured = band.drums.swing8();
            if (s.swing) CHECK(std::fabs(swingMeasured - s.r) <= 0.02, "swing zmierzony %.3f vs %.3f", swingMeasured, s.r);
            else CHECK(swingMeasured == 0.5, "straight zmierzony jako %.3f", swingMeasured);
            std::map<int, std::vector<Event>> by;
            for (auto& e : all) if (e.type == EV_NOTE) by[e.inst].push_back(e);
            // zakresy
            for (auto& e : by[I_SAX]) if (!(e.flags & 1)) CHECK(e.data1 >= 55 && e.data1 <= 76, "saks poza G3–E5: %d", e.data1);
            for (auto& e : by[I_BAS]) CHECK(e.data1 >= 28 && e.data1 <= 55, "bas poza zakresem: %d", e.data1);
            for (auto& e : by[I_RHODES]) CHECK(e.data1 >= 48 && e.data1 <= 67 + 7, "voicing poza zakresem: %d", e.data1);
            // anty-reggae w compingu (onsety akordów = unikalne starty przed humanizacją ~ zaokrąglone do 1/8 po odjęciu swingu)
            {
                std::map<int, std::vector<double>> on;   // takt -> pozycje (w siatce prostej)
                double off = msToBeats(kFeel[I_RHODES].offsetMs, s.bpm);
                for (auto& e : by[I_RHODES]) {
                    double t = e.ppq - off; int b = int(std::floor((t + 0.1) / 4.0)); double p = t - b * 4.0;
                    double fl = std::floor(p), f = p - fl; double st = f < (swingMeasured > 0.5 ? swingMeasured : 0.5) * 0.5 ? fl : (f < 0.5 * (1 + (swingMeasured > 0.5 ? swingMeasured : 0.5)) ? fl + 0.5 : fl + 1);
                    auto& v = on[b]; if (v.empty() || std::fabs(v.back() - st) > 0.2) v.push_back(st);
                }
                int reg = 0; bool lastOff = false; int lastBar = -2;
                for (auto& kv : on) {
                    if (kv.first != lastBar + 1) lastOff = false;
                    std::vector<float> f(kv.second.begin(), kv.second.end());
                    if (isReggae(f.data(), int(f.size()), lastOff)) ++reg;
                    lastOff = !f.empty() && isOffbeat(f.back()); lastBar = kv.first;
                }
                CHECK(reg == 0, "takty reggae w compingu: %d", reg);
            }
            // harmonia saksu na mocnych częściach
            {
                int strong = 0, ok = 0, avoid = 0; double off = msToBeats(kFeel[I_SAX].offsetMs, s.bpm);
                for (auto& e : by[I_SAX]) {
                    if (e.flags & 1) continue;
                    double t = e.ppq - off; int b = int(std::floor((t + 0.05) / 4.0)); double p = t - b * 4.0;
                    bool isStrong = std::fabs(p) < 0.06 || std::fabs(p - 2.0) < 0.06 || e.len >= 0.95;
                    if (!isStrong) continue;
                    const Chord& c = chordAt(band.prog.bar(b), std::max(0.0, std::round(p * 4) / 4));
                    ++strong; if (fitsStrong(c, e.data1)) ++ok; if (isAvoid(c, e.data1)) { ++avoid; std::printf("    unikać: takt %d poz %.2f nuta %d akord %s/%d len %.2f\n", b, p, e.data1, kQualities[c.q].name, c.root, e.len); }
                }
                double ratio = strong ? double(ok) / strong : 1;
                CHECK(ratio >= 0.80, "zgodność saksu z harmonią na mocnych %.2f", ratio);
                CHECK(avoid == 0, "dźwięki 'unikać' na mocnych: %d", avoid);
                if (seed == 1) std::printf("  saks: %d mocnych nut, zgodność %.2f\n", strong, ratio);
            }
            // oddech saksu: max ciągłe granie i pauzy
            {
                auto v = by[I_SAX]; std::sort(v.begin(), v.end(), [](const Event& a, const Event& b) { return a.ppq < b.ppq; });
                double runStart = -1, lastEnd = -100, maxRun = 0; int phrases = 0;
                for (auto& e : v) { if (e.ppq - lastEnd >= 1.2) { if (runStart >= 0) maxRun = std::max(maxRun, lastEnd - runStart); runStart = e.ppq; ++phrases; } lastEnd = std::max(lastEnd, e.ppq + e.len); }
                if (runStart >= 0) maxRun = std::max(maxRun, lastEnd - runStart);
                CHECK(maxRun <= 16.5, "saks gra bez oddechu %.1f miar", maxRun);
                CHECK(phrases >= BARS / 5, "za mało fraz saksu: %d", phrases);
                // początki fraz nie zawsze na „raz”
                int onOne = 0, starts = 0; lastEnd = -100;
                for (auto& e : v) { if (!(e.flags & 1) && e.ppq - lastEnd >= 1.2) { ++starts; double p = std::fmod(e.ppq - msToBeats(26, s.bpm), 4.0); if (p < 0.08 || p > 3.95) ++onOne; } lastEnd = std::max(lastEnd, e.ppq + e.len); }
                CHECK(starts == 0 || onOne * 2 <= starts, "frazy 'kwadratowe' (od raz): %d/%d", onOne, starts);
                if (seed == 1) std::printf("  saks: %d fraz, najdłuższa %.1f miar, od 'raz' %d/%d\n", phrases, maxRun, onOne, starts);
            }
            // odpowiedzi fortepianu tylko w pauzach saksu (bez nakładania głównych nut)
            {
                int clash = 0;
                for (auto& a : by[I_PIANO]) { if (a.flags & 1) continue; CHECK(a.data1 >= 36 && a.data1 <= 84, "fortepian poza zakresem: %d", a.data1);
                    for (auto& x : by[I_SAX]) if (!(x.flags & 1) && x.ppq < a.ppq + a.len - 0.05 && x.ppq + x.len > a.ppq + 0.05) { ++clash; break; } }
                CHECK(clash == 0, "fortepian nakłada się na saks: %d nut", clash);
            }
            // timing: średnie przesunięcie względem siatki = feel; odchyłka ≤ 20 ms
            for (int inst : {I_BAS, I_RHODES, I_SAX}) {
                double sum = 0, mx = 0, worst = 0; int n = 0;
                for (auto& e : by[inst]) {
                    if (e.flags & 3) continue;
                    if (e.ppq < 16.0) continue;
                    double bestD = 1e9;
                    for (int k = -1; k <= 17; ++k) { double g = std::floor(e.ppq / 4.0) * 4.0 + applySwing(k * 0.25, swingMeasured, s.swing ? 0.5 : band.drums.swing16()); double d = e.ppq - g; if (std::fabs(d) < std::fabs(bestD)) bestD = d; }
                    double ms = beatsToMs(bestD, s.bpm); sum += ms; ++n; if (std::fabs(ms - kFeel[inst].offsetMs) > mx) { mx = std::fabs(ms - kFeel[inst].offsetMs); worst = e.ppq; }
                }
                double mean = n ? sum / n : 0;
                CHECK(n == 0 || std::fabs(mean - kFeel[inst].offsetMs) <= 6.0, "inst %d: średni feel %.1f ms (cel %.0f)", inst, mean, kFeel[inst].offsetMs);
                CHECK(mx <= 24.0, "inst %d: odchyłka timingu %.1f ms (ppq %.3f)", inst, mx, worst);
                if (seed == 1) std::printf("  inst %d: %d nut, feel %.1f ms, max odchyłka %.1f ms\n", inst, n, mean, mx);
            }
            // gitara (Kontakt Electric Neon Melody): zakres, keyswitche, mono bez przypadkowych hammer-onów, gra w dziurach pianisty
            {
                std::vector<Event> g, ks; for (auto& e : by[I_COUNT]) ((e.flags & 16) ? ks : g).push_back(e);
                auto byT = [](const Event& a, const Event& b) { return a.ppq < b.ppq; };
                std::sort(g.begin(), g.end(), byT); std::sort(ks.begin(), ks.end(), byT);
                for (auto& e : g) CHECK(e.data1 >= 48 && e.data1 <= 84, "gitara poza zakresem (keyswitche 36-47!): %d", e.data1);
                for (auto& e : ks) CHECK(e.data1 == 36 || e.data1 == 37 || e.data1 == 44 || e.data1 == 45 || e.data1 == 47, "zły keyswitch gitary %d", e.data1);
                CHECK(g.empty() || (!ks.empty() && ks[0].ppq < g[0].ppq), "brak artykulacji przed pierwszą nutą gitary");
                int badOverlap = 0, hammers = 0;
                for (size_t i = 1; i < g.size(); ++i) if (g[i].ppq < g[i - 1].ppq + g[i - 1].len) {
                    ++hammers; if (std::abs(g[i].data1 - g[i - 1].data1) > 3 || g[i].data2 >= g[i - 1].data2) { ++badOverlap; std::printf("    nakladka %.3f %d v%d len %.3f -> %.3f %d v%d\n", g[i-1].ppq, g[i-1].data1, g[i-1].data2, g[i-1].len, g[i].ppq, g[i].data1, g[i].data2); } }
                CHECK(badOverlap == 0, "gitara: %d nakładek, które nie są poprawnym hammer-onem", badOverlap);
                std::vector<double> compOn; for (auto& e : by[I_RHODES]) if (compOn.empty() || e.ppq - compOn.back() > 0.1) compOn.push_back(e.ppq);
                int clash = 0; for (auto& e : g) for (double c : compOn) if (std::fabs(c - e.ppq) < 0.12) { ++clash; break; }
                double cr = g.empty() ? 0 : double(clash) / g.size();
                CHECK(cr <= 0.15, "gitara wchodzi na atak pianisty: %.2f", cr);
                CHECK(g.size() >= size_t(BARS / 4), "gitara prawie nie gra: %zu nut", g.size());
                if (seed == 1) std::printf("  gitara: %zu nut, %zu keyswitchy, %d hammer-on, na ataku pianisty %.2f\n", g.size(), ks.size(), hammers, cr);
            }
            // bas: pchnięcia razem z pianistą i bez nakładania nut
            {
                auto v = by[I_BAS]; std::sort(v.begin(), v.end(), [](const Event& a, const Event& b) { return a.ppq < b.ppq; });
                int ov = 0, push = 0; for (size_t i = 0; i < v.size(); ++i) { if (v[i].flags & 4) ++push; if (i && !(v[i].flags & 2) && v[i].ppq < v[i - 1].ppq + v[i - 1].len - 0.15) { ++ov; std::printf("    bas %.3f len %.3f f%d -> %.3f f%d\n", v[i-1].ppq, v[i-1].len, v[i-1].flags, v[i].ppq, v[i].flags); } }
                CHECK(ov == 0, "bas: %d nakładających się nut", ov);
                if (seed == 1) std::printf("  bas: %d pchnięć razem z antycypacją pianisty\n", push);
            }
            // velocity
            for (int inst : {I_BAS, I_RHODES, I_SAX}) for (auto& e : by[inst]) if (!(e.flags & 3)) CHECK(e.data2 >= kFeel[inst].vlo - 8 && e.data2 <= kFeel[inst].vhi, "inst %d velocity %d", inst, e.data2);
            // ---- MIDI do odsłuchu (ziarno 1) ----
            if (seed == 1) {
                const int TPQ = 960; std::vector<SmfTrack> tr(6); tr[5].name = "Gitara (Kontakt Electric Neon)";
                tr[0].name = "Bebny (syntetyczne)"; tr[1].name = "Rhodes comping"; tr[2].name = "Bas"; tr[3].name = "Saksofon tenor"; tr[4].name = "Fortepian odpowiedzi";
                for (auto& h : drum) { long t = long(h.ppq * TPQ); tr[0].ev.push_back({t, 1, {0x99, (unsigned char)h.note, (unsigned char)h.vel}}); tr[0].ev.push_back({t + 60, 0, {0x89, (unsigned char)h.note, 0}}); }
                for (auto& e : all) {
                    int ti = e.inst == I_RHODES ? 1 : e.inst == I_BAS ? 2 : e.inst == I_SAX ? 3 : e.inst == I_COUNT ? 5 : 4; long t = std::max(0L, long(e.ppq * TPQ));
                    if (e.type == EV_NOTE) { tr[ti].ev.push_back({t, 1, {(unsigned char)(0x90 | e.ch), e.data1, e.data2}}); tr[ti].ev.push_back({t + std::max(1L, long(e.len * TPQ)), 0, {(unsigned char)(0x80 | e.ch), e.data1, 0}}); }
                    else if (e.type == EV_CC) tr[ti].ev.push_back({t, 0, {(unsigned char)(0xB0 | e.ch), e.data1, e.data2}});
                    else { int v = e.bend + 8192; tr[ti].ev.push_back({t, 0, {(unsigned char)(0xE0 | e.ch), (unsigned char)(v & 0x7F), (unsigned char)(v >> 7)}}); }
                }
                std::string p = std::string(outDir) + "/" + s.name + ".mid"; writeSmf(p.c_str(), tr, s.bpm, TPQ);
                std::printf("  zapisano %s (%zu zdarzeń)\n", p.c_str(), all.size());
            }
        }
    }
    // kolejka czasu rzeczywistego: offsety w zakresie bloku, panic zamyka nuty
    {
        EventQueue<256> q; EventBuffer<8> b; b.note(1.0, 2.0, 60, 90, 0, I_RHODES); q.addAll(b);
        int ons = 0, offs = 0; q.drain(0.0, 1.01, 120, 48000, 512, [&](int off, const TimedMsg& m) { CHECK(off >= 0 && off < 512, "offset %d", off); if ((m.status & 0xF0) == 0x90) ++ons; });
        q.panic([&](int, const TimedMsg& m) { if ((m.status & 0xF0) == 0x80) ++offs; });
        CHECK(ons == 1 && offs == 1, "kolejka: on=%d off=%d", ons, offs);
    }
    std::printf(fails ? "\nWYNIK: %d błędów\n" : "\nWYNIK: wszystkie testy przeszły\n", fails);
    return fails ? 1 : 0;
}
