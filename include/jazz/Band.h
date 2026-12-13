// Zespół: łączy analizę perkusji, harmonię, comping, bas i melodie. Jedno wywołanie planBar() na takt.
#pragma once
#include "Core.h"
#include "DrumAnalyzer.h"
#include "Comping.h"
#include "Bass.h"
#include "Melody.h"

namespace jazz {

enum BassAuto : uint8_t { BASS_AUTO = 255 };

struct BandConfig {
    bool comping = true, bass = true, lead = true, answer = true;
    Instrument compInst = I_RHODES, leadInst = I_SAX, answerInst = I_PIANO;
    int chComp = 1, chBass = 2, chLead = 3, chAnswer = 4;       // kanały MIDI 1..16 (w zdarzeniach 0-based: ch-1)
    uint8_t bassMode = BASS_AUTO;                               // albo BassMode
    float ornaments = 1.0f, leadDensity = 0.45f;
    uint32_t seed = 1;                                          // „Wariacja”
};

class Band {
public:
    Progression<256> prog;
    DrumAnalyzer drums;

    void init(const BandConfig& c) {
        cfg_ = c; drums.reset();
        comp_.init(CompingConfig{c.compInst, c.chComp - 1, 1.0f}, c.seed);
        bass_.init(c.chBass - 1, c.seed);
        MelodyConfig lm; lm.inst = c.leadInst; lm.channel = c.chLead - 1; lm.ornaments = c.ornaments; lm.density = c.leadDensity; lm.role = ROLE_LEAD;
        lm.saxExpression = c.leadInst == I_SAX; lm.velTrim = c.leadInst == I_SAX ? -6 : 0;
        lead_.init(lm, c.seed);
        MelodyConfig am = lm; am.inst = c.answerInst; am.channel = c.chAnswer - 1; am.role = ROLE_ANSWER; am.saxExpression = c.answerInst == I_SAX; am.velTrim = -4;
        ans_.init(am, c.seed + 101); answered_ = -1; rng_ = Rng(c.seed * 31u + 1);
    }
    bool setProgression(const char* s) { return prog.parse(s); }
    void drumNoteOn(double ppq, int note, int vel) { drums.noteOn(ppq, note, vel); }

    // Planuj takt `bar` (wołaj najpóźniej na 2. mierze taktu bar-1). Analiza bębnów bierze pełne takty bar-2 i wcześniejsze.
    template <int Cap> void planBar(int bar, double bpm, EventBuffer<Cap>& out, bool sectionChange = false) {
        drums.endOfBar(bar - 2);
        double r8 = drums.swing8(), r16 = drums.isSwing() ? 0.5 : drums.swing16();
        if (bpm > kFastBpm && r8 > kFastRatio) r8 = kFastRatio;
        Density dens = drums.density(bar - 1); float dyn = drums.dynamics(bar - 1);
        bool silent = drums.drumsSilent(bar - 2) && drums.drumsSilent(bar - 3);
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
            }
            leadBusy = leadBusy || ans_.busy(bar * 4.0, bar * 4.0 + 4.0);
        }
        if (cfg_.comping) comp_.planBar(bar, bpm, cur, nxt, silent ? Rzadko : dens, dyn, leadBusy, sectionChange, r8, r16, out);
        if (cfg_.bass) {
            BassMode m;
            if (cfg_.bassMode != BASS_AUTO) m = BassMode(cfg_.bassMode);
            else if (silent) m = BASS_PEDAL;
            else if (drums.isSwing()) m = dens == Rzadko ? BASS_TWO_FEEL : BASS_WALKING;
            else m = BASS_GROOVE;
            bass_.planBar(bar, bpm, cur, nxt, m, dyn, drums.kickMask(bar - 2), sectionChange, r8, r16, out);
        }
        if (cfg_.lead) lead_.emitBar(bar, bpm, r8, r16, out);
        if (cfg_.answer) ans_.emitBar(bar, bpm, r8, r16, out);
    }
    const Melodist& lead() const { return lead_; }
private:
    BandConfig cfg_; Comper comp_; Bassist bass_; Melodist lead_, ans_; int answered_ = -1; Rng rng_{1};
};

} // namespace jazz
