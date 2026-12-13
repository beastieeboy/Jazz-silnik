// Zespół: łączy analizę perkusji, harmonię, comping, bas i melodie. Jedno wywołanie planBar() na takt.
#pragma once
#include "Core.h"
#include "DrumAnalyzer.h"
#include "Comping.h"
#include "Bass.h"
#include "Melody.h"
#include "Guitar.h"

namespace jazz {

enum BassAuto : uint8_t { BASS_AUTO = 255 };

struct BandConfig {
    bool comping = true, bass = true, lead = true, answer = true, guitar = true;
    Instrument compInst = I_RHODES, leadInst = I_SAX, answerInst = I_PIANO;
    int chComp = 1, chBass = 2, chLead = 3, chAnswer = 4;       // kanały MIDI 1..16 (w zdarzeniach 0-based: ch-1)
    uint8_t bassMode = BASS_AUTO;                               // albo BassMode
    float ornaments = 1.0f, leadDensity = 0.45f;
    bool leadReactive = true;
    uint8_t feel = 1;
    bool compStaccato = true;
    float virtuosity = 0.5f;                                    // prowadzący: biegniki, tryle, oktawy                                   // Rhodes: krótkie, gęstsze, „pokręcone” akordy                                           // 0 auto (z bębnów), 1 zawsze swing jazzowy, 2 straight                                   // saks: krótkie zagrywki, czeka na bębny
    uint32_t seed = 1;                                          // „Wariacja”
    bool pianoLeads = true;                                     // pianista = centrum: antycypacje -> bas, dziury -> gitara
    GuitarConfig gtr;                                           // kanał gitary w gtr.channel (0-based, domyślnie 5. kanał)
};

class Band {
public:
    Progression<256> prog;
    DrumAnalyzer drums;

    void init(const BandConfig& c) {
        cfg_ = c; drums.reset();
        { CompingConfig cc{c.compInst, c.chComp - 1, 1.0f}; cc.staccato = c.compStaccato; comp_.init(cc, c.seed); }
        bass_.init(c.chBass - 1, c.seed);
        MelodyConfig lm; lm.inst = c.leadInst; lm.channel = c.chLead - 1; lm.ornaments = c.ornaments; lm.density = c.leadDensity; lm.role = ROLE_LEAD; lm.reactive = c.leadReactive; lm.virtuosity = c.virtuosity;
        lm.saxExpression = c.leadInst == I_SAX; lm.velTrim = c.leadInst == I_SAX ? -6 : 0;
        lead_.init(lm, c.seed);
        MelodyConfig am = lm; am.inst = c.answerInst; am.channel = c.chAnswer - 1; am.role = ROLE_ANSWER; am.saxExpression = c.answerInst == I_SAX; am.velTrim = -4;
        ans_.init(am, c.seed + 101); answered_ = -1; rng_ = Rng(c.seed * 31u + 1);
        gtr_.init(c.gtr, c.seed + 202);
    }
    bool setProgression(const char* s) { return prog.parse(s); }
    // nowe ziarno bez kasowania analizy bębnów (inny start za każdym razem); leadStart: kiedy saks wchodzi pierwszy raz
    void reseed(uint32_t seed, double leadStart) { DrumAnalyzer keep = drums; BandConfig c = cfg_; c.seed = seed; init(c); drums = keep; lead_.setStart(leadStart); }
    void setLeadDensity(float d) { cfg_.leadDensity = d; lead_.setDensity(d); }
    void leadRestUntil(double ppq) { lead_.restUntil(ppq); }
    void seedLeadMotif(const double* d, const int8_t* iv, int n) { lead_.seedMotif(d, iv, n); }
    void unlockLeadMotif() { lead_.unlockMotif(); }
    void leadStartAt(double ppq) { lead_.setStart(ppq); }
    // bębny „wołają” saksa: zagrywka od razu (od `at`), z feelingiem z analizy
    template <int Cap> bool cueLead(double at, float energy, double bpm, EventBuffer<Cap>& out, bool force = false) {
        if (!cfg_.lead) return false;
        double r8 = feelR8(), r16 = isSwingFeel() ? 0.5 : drums.swing16();
        if (bpm > kFastBpm && r8 > kFastRatio) r8 = kFastRatio;
        return lead_.cue(at, energy, prog, bpm, r8, r16, out, force);
    }
    bool isSwingFeel() const { return cfg_.feel == 1 ? true : cfg_.feel == 2 ? false : drums.isSwing(); }
    double feelR8() const { return cfg_.feel == 1 ? std::max<double>(drums.swing8(), 0.62) : cfg_.feel == 2 ? 0.5 : drums.swing8(); }   // swing nawet przy prostych bębnach
    int leadChannel() const { return cfg_.chLead - 1; }
    float baseLeadDensity() const { return cfg_.leadDensity; }
    // co bębny powiedziały przy ostatnim planowaniu (dla UI i testów)
    struct Steer { bool fill = false, quiet = false, ride = false, silent = false; Density dens = Srednio; float dyn = 0.6f; } steer;
    void drumNoteOn(double ppq, int note, int vel) { drums.noteOn(ppq, note, vel); }

    // Planuj takt `bar` (wołaj najpóźniej na 2. mierze taktu bar-1). Analiza bębnów bierze pełne takty bar-2 i wcześniejsze.
    template <int Cap> void planBar(int bar, double bpm, EventBuffer<Cap>& out, bool sectionChange = false) {
        // planowane ~1 miarę przed taktem: analiza bierze też bieżący takt (bar-1), więc zespół reaguje od razu
        drums.endOfBar(bar - 1);
        const bool swing = isSwingFeel();
        double r8 = feelR8(), r16 = swing ? 0.5 : drums.swing16();
        if (bpm > kFastBpm && r8 > kFastRatio) r8 = kFastRatio;
        Density dens = drums.density(bar); float dyn = drums.dynamics(bar);
        bool silent = drums.drumsSilent(bar - 1) && drums.drumsSilent(bar - 2);
        const bool fill = drums.fillAtEnd(bar - 1), quiet = drums.quietSection(bar - 1), ride = drums.rideFeel(bar - 1);
        if (quiet) { dens = Rzadko; dyn = std::min(dyn, 0.45f); }   // cross-stick = cicha sekcja
        steer.fill = fill; steer.quiet = quiet; steer.ride = ride; steer.silent = silent; steer.dens = dens; steer.dyn = dyn;
        if (cfg_.lead) {                                      // saks: gęstość za bębnami (bazowa * reakcja)
            float k = dens == Rzadko ? 0.6f : dens == Gesto ? 1.35f : 1.0f; if (quiet) k *= 0.6f; if (silent) k = 0.3f;
            lead_.setDensity(cfg_.leadDensity * k);
        }
        const BarChords& cur = prog.bar(bar); const BarChords& nxt = prog.bar(bar + 1);

        bool leadBusy = false;
        if (cfg_.lead) { lead_.prepare(bar, prog); leadBusy = lead_.busy(bar * 4.0, bar * 4.0 + 4.0); }
        if (cfg_.answer && cfg_.lead) {   // odpowiedź w pauzie prowadzącego (≥2 miary), co drugą pauzę
            double a = lead_.lastRestStart(), b = lead_.nextPhraseStart();
            int key = int(a * 4);
            if (key != answered_ && a >= bar * 4.0 - 4.0) {   // nowa pauza prowadzącego (fraza zaplanowana z wyprzedzeniem)
                answered_ = key;
                double end = b - 1.25;                         // zostaw miejsce na przebieg prowadzącego przed jego frazą
                if (end - a >= 2.0 && rng_.chance(0.5f)) ans_.answer(a + 0.25, end, prog, &lead_);
                else if (end - a >= 1.0) { gWinA_ = a + 0.25; gWinB_ = end; }   // pianista oddaje tę pauzę gitarze
            }
            leadBusy = leadBusy || ans_.busy(bar * 4.0, bar * 4.0 + 4.0);
        }
        const int mark = out.n;
        double push = -1;
        if (cfg_.comping) { comp_.planBar(bar, bpm, cur, nxt, silent ? Rzadko : dens, dyn, leadBusy, sectionChange, r8, r16, out); if (cfg_.pianoLeads) push = comp_.anticAt(); }
        if (cfg_.bass) {
            BassMode m;
            if (cfg_.bassMode != BASS_AUTO) m = BassMode(cfg_.bassMode);
            else if (silent) m = BASS_PEDAL;
            else if (quiet) m = BASS_TWO_FEEL;
            else if (swing && cfg_.feel == 1) m = BASS_WALKING;                       // swing jazzowy: zawsze walking
            else if (ride || swing) m = dens == Rzadko ? BASS_TWO_FEEL : BASS_WALKING;
            else m = BASS_GROOVE;
            bass_.planBar(bar, bpm, cur, nxt, m, dyn, drums.kickMask(bar - 1), sectionChange, r8, r16, out, push);
        }
        if (cfg_.lead) lead_.emitBar(bar, bpm, r8, r16, out);
        if (cfg_.answer) ans_.emitBar(bar, bpm, r8, r16, out);
        if (cfg_.guitar) {   // gitara słucha pianisty i saksu: gra w ich dziurach
            uint16_t busy = 0;
            for (int i = mark; i < out.n; ++i) {
                const Event& e = out.e[i];
                if (e.type != EV_NOTE || e.ch == cfg_.chBass - 1) continue;
                double a = e.ppq - bar * 4.0, b = a + e.len;
                if (b <= 0 || a >= 4.0) continue;
                // akord pianisty: zajmuje tylko atak (+1 szesnastka); długa nuta saksu/odpowiedzi: pierwsza miara, potem gitara może dopowiedzieć pod nią
                bool held = e.ch == cfg_.chComp - 1;
                if (!held && e.len >= 1.5) b = std::min(b, a + 1.0);
                int s0 = std::max(0, int(std::floor(a * 4.0 + 0.3))), s1 = held ? s0 + 1 : std::min(15, int(std::ceil(b * 4.0)) - 1);
                for (int s = s0; s <= std::min(15, s1); ++s) busy |= uint16_t(1u << s);
            }
            bool invited = gWinB_ > bar * 4.0 + 0.5 && gWinA_ < bar * 4.0 + 3.5;
            gtr_.planBar(bar, bpm, cur, nxt, busy, silent ? Rzadko : dens, dyn, swing, r8, r16, sectionChange, out, invited);
        }
    }
    const Melodist& lead() const { return lead_; }
private:
    BandConfig cfg_; Comper comp_; Bassist bass_; Melodist lead_, ans_; Guitarist gtr_; double gWinA_ = -1, gWinB_ = -1; int answered_ = -1; Rng rng_{1};
};

} // namespace jazz
