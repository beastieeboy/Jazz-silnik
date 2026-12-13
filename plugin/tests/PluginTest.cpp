#include <vector>
// Test wtyczki offline: udaje REAPER-a (transport + bębny MIDI na wejściu), sprawdza wyjście MIDI i robi zrzut okna.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include <map>
#include <set>

struct FakeHead : juce::AudioPlayHead {
    double ppq = 0, bpm = 96; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override {
        PositionInfo p; p.setIsPlaying(playing); p.setPpqPosition(ppq); p.setBpm(bpm);
        p.setTimeSignature(TimeSignature{4, 4}); return p;
    }
};

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    int fails = 0; auto check = [&](bool c, const juce::String& m) { if (!c) { ++fails; std::printf("  FAIL: %s\n", m.toRawUTF8()); } };
    SekcjaJazzProcessor proc; FakeHead head; proc.setPlayHead(&head);
    proc.apvts.getParameter(skj::id::bezTematu)->setValueNotifyingHost(proc.apvts.getParameter(skj::id::bezTematu)->convertTo0to1(1.f));   // stare testy: bez tematu = improwizacja
    const double sr = 48000; const int bs = 512; proc.setPlayConfigDetails(0, 2, sr, bs); proc.prepareToPlay(sr, bs);
    juce::AudioBuffer<float> audio(2, bs);
    std::map<int, int> onsPerCh, offsPerCh; std::set<int> gtrKs; int gtrLow = 0, firstBlockEvents = 0; int hanging = 0;
    int onState[16][128] = {};
    const double startPpq = 6.0;   // start w środku taktu 2: nie może być wysypu nut na starcie
    head.ppq = startPpq;
    const int blocks = int(40 * 4 * 60.0 / head.bpm * sr / bs);
    for (int b = 0; b < blocks; ++b) {
        juce::MidiBuffer midi;
        double ppq0 = head.ppq, ppq1 = ppq0 + bs / sr * head.bpm / 60.0;
        for (double q = std::ceil(ppq0 * 4) / 4; q < ppq1; q += 0.25) {   // groove: stopa 1 i 3(+), werbel 2 i 4, hh 16-tki
            int off = int((q - ppq0) * 60.0 / head.bpm * sr); if (off >= bs) break;
            double f = std::fmod(q, 4.0);
            midi.addEvent(juce::MidiMessage::noteOn(10, 42, juce::uint8(std::fmod(q, 1.0) < 0.01 ? 90 : 60)), off);
            if (f < 0.01 || std::fabs(f - 2.0) < 0.01 || std::fabs(f - 2.5) < 0.01) midi.addEvent(juce::MidiMessage::noteOn(10, 36, juce::uint8(95)), off);
            if (std::fabs(f - 1.0) < 0.01 || std::fabs(f - 3.0) < 0.01) midi.addEvent(juce::MidiMessage::noteOn(10, 38, juce::uint8(100)), off);
        }
        proc.processBlock(audio, midi);
        for (const auto m : midi) {
            auto msg = m.getMessage(); int ch = msg.getChannel();
            if (b == 0 && msg.isNoteOn()) ++firstBlockEvents;
            if (msg.isNoteOn()) { onsPerCh[ch]++; onState[ch - 1][msg.getNoteNumber()]++;
                if (ch == 5) { int n = msg.getNoteNumber(); if (n < 48) gtrKs.insert(n); if (n >= 40 && n <= 43) ++gtrLow; } }
            else if (msg.isNoteOff()) { offsPerCh[ch]++; if (onState[ch - 1][msg.getNoteNumber()] > 0) onState[ch - 1][msg.getNoteNumber()]--; }
        }
        head.ppq = ppq1;
    }
    // stop: wszystkie nuty muszą się zamknąć
    head.playing = false; { juce::MidiBuffer midi; proc.processBlock(audio, midi);
        for (const auto m : midi) { auto msg = m.getMessage(); if (msg.isNoteOff() && onState[msg.getChannel() - 1][msg.getNoteNumber()] > 0) onState[msg.getChannel() - 1][msg.getNoteNumber()]--; } }
    for (auto& ch : onState) for (int v : ch) hanging += v;
    const char* names[6] = {"", "pianista", "bas", "saks", "fortepian odp.", "gitara"};
    for (int ch = 1; ch <= 5; ++ch) std::printf("  kanał %d (%s): %d nut\n", ch, names[ch], onsPerCh[ch]);
    juce::String ks; for (int k : gtrKs) ks << k << " "; std::printf("  keyswitche gitary: %s\n", ks.toRawUTF8());
    for (int ch : {1, 2, 4}) check(onsPerCh[ch] > 20, "kanał " + juce::String(ch) + " prawie nie gra");
    check(onsPerCh[3] == 0, "saks gra, choć prowadzi fortepian");
    check(onsPerCh[5] == 0 && onsPerCh[3] == 0, "gitara albo saks dalej grają");
    (void) gtrLow;
    check(firstBlockEvents <= 8, "wysyp nut na starcie: " + juce::String(firstBlockEvents));
    check(hanging == 0, "wiszące nuty po stopie: " + juce::String(hanging));
    // NA ŻYWO: transport stoi (REAPER 120 BPM), bębniarz gra 104 BPM -> zespół musi grać i złapać tempo
    {
        SekcjaJazzProcessor lp; FakeHead h2; h2.playing = false; h2.bpm = 120; lp.setPlayHead(&h2); lp.setPlayConfigDetails(0, 2, sr, bs); lp.prepareToPlay(sr, bs); lp.apvts.getParameter(skj::id::bezTematu)->setValueNotifyingHost(lp.apvts.getParameter(skj::id::bezTematu)->convertTo0to1(1.f));
        lp.apvts.getParameter(skj::id::bpmProjektu)->setValueNotifyingHost(0.f);   // swobodne łapanie tempa
        const double drumBpm = 104; double tBeat = 0; int liveNotes = 0, liveCh1 = 0; double sec = 0.0; const double spb = 60.0 / drumBpm;
        const int lb = int(32 * 4 * spb * sr / bs);
        for (int b = 0; b < lb; ++b) {
            juce::MidiBuffer midi; double s0 = b * double(bs) / sr, s1 = s0 + bs / sr;
            while (tBeat * spb < s1) {   // 16-tki hi-hat, stopa 1/3, werbel 2/4 (na żywo: lekki rozrzut)
                if (tBeat * spb >= s0) {
                    int off = juce::jlimit(0, bs - 1, int((tBeat * spb - s0) * sr)); double f = std::fmod(tBeat, 4.0);
                    midi.addEvent(juce::MidiMessage::noteOn(10, 42, juce::uint8(70)), off);
                    if (f < 0.01 || std::fabs(f - 2.0) < 0.01) midi.addEvent(juce::MidiMessage::noteOn(10, 36, juce::uint8(100)), off);
                    if (std::fabs(f - 1.0) < 0.01 || std::fabs(f - 3.0) < 0.01) midi.addEvent(juce::MidiMessage::noteOn(10, 38, juce::uint8(100)), off);
                }
                tBeat += 0.25;
            }
            lp.processBlock(audio, midi); sec = s1;
            for (const auto m : midi) if (m.getMessage().isNoteOn() && m.getMessage().getChannel() != 10) { ++liveNotes; if (m.getMessage().getChannel() == 1) ++liveCh1; }
        }
        std::printf("  na żywo: %d nut zespołu, tempo złapane %.1f BPM (bębniarz %.0f, projekt 120)\n", liveNotes, lp.uiBpm.load(), drumBpm);
        check(liveNotes > 100, "na żywo zespół nie gra");
        check(std::fabs(lp.uiBpm.load() - drumBpm) < 3.0, "tempo na żywo nie złapane: " + juce::String(lp.uiBpm.load()));
        check(lp.uiPlaying.load() == 2, "zegar na żywo nie działa");
        check(lp.uiSnareOnBackbeat.load() > 0.8f, "werbel nie wypada na 2 i 4 (zgubiony raz)");
        std::printf("  werbel na 2 i 4: %.2f, przesunięć raz: %d\n", lp.uiSnareOnBackbeat.load(), lp.uiShifts.load());
        // cisza 3 takty -> koniec, nic nie wisi
        int on = 0, off = 0;
        int lateOn = 0;
        for (int b = 0; b < int(3 * 4 * spb * sr / bs); ++b) { juce::MidiBuffer midi; lp.processBlock(audio, midi); for (const auto m : midi) { if (m.getMessage().isNoteOn()) { ++on; if (b * bs / sr > 3.0 * spb) ++lateOn; } if (m.getMessage().isNoteOff()) ++off; } }
        std::printf("  bębny przestały: nut po 3 miarach ciszy %d\n", lateOn);
        check(lateOn == 0, "bębny skończyły, a zespół gra dalej");
        check(lp.uiPlaying.load() == 0, "po ciszy zespół nie przestał");
        (void)on; (void)off;
        // tryb jednego muzyka: tylko kanał 1
        lp.apvts.getParameter(skj::id::wyjscie)->setValueNotifyingHost(lp.apvts.getParameter(skj::id::wyjscie)->convertTo0to1(2.f));
        std::set<int> chans; tBeat = 0;
        for (int b = 0; b < int(12 * 4 * spb * sr / bs); ++b) {
            juce::MidiBuffer midi; double s0 = b * double(bs) / sr, s1 = s0 + bs / sr;
            while (tBeat * spb < s1) { if (tBeat * spb >= s0) { int o = juce::jlimit(0, bs - 1, int((tBeat * spb - s0) * sr)); midi.addEvent(juce::MidiMessage::noteOn(10, std::fmod(tBeat, 2.0) < 0.01 ? 36 : 42, juce::uint8(90)), o); } tBeat += 0.5; }
            lp.processBlock(audio, midi);
            for (const auto m : midi) if (m.getMessage().isNoteOn()) chans.insert(m.getMessage().getChannel());
        }
        check(chans.size() == 1 && *chans.begin() == 1, "tryb 'tylko bas' wysyła na innych kanałach");
        std::printf("  tryb tylko bas: kanały wyjścia %d\n", chans.empty() ? 0 : *chans.begin());
    }
    // AUDIO: bębny jako dźwięk na wejściu ścieżki (bez MIDI), transport stoi, 100 BPM
    {
        SekcjaJazzProcessor ap; FakeHead h3; h3.playing = false; h3.bpm = 120; ap.setPlayHead(&h3); ap.apvts.getParameter(skj::id::bpmProjektu)->setValueNotifyingHost(0.f);
        ap.setPlayConfigDetails(2, 2, sr, bs); ap.prepareToPlay(sr, bs);
        const double bpmA = 100, spb = 60.0 / bpmA; const int total = int(24 * 4 * spb * sr);
        std::vector<float> sig(size_t(total) + 1, 0.f); juce::Random rnd(7);
        int kicks = 0, snares = 0;
        for (double t = 0; t < total / sr - 1; t += spb / 2) {   // ósemki
            const int beatIdx = int(std::round(t / spb * 2)); const int i0 = int(t * sr);
            const bool kick = beatIdx % 8 == 0 || beatIdx % 8 == 4, snare = beatIdx % 8 == 2 || beatIdx % 8 == 6;
            for (int i = 0; i < int(0.25 * sr) && i0 + i < total; ++i) {
                const float tt = float(i / sr); float x = 0;
                x += 0.08f * (rnd.nextFloat() * 2 - 1) * std::exp(-tt * 60.f) * 0.5f;                          // hi-hat (szum)
                if (kick) x += 0.8f * std::sin(2 * 3.14159f * (55.f + 80.f * std::exp(-tt * 40.f)) * tt) * std::exp(-tt * 12.f);
                if (snare) x += 0.5f * (rnd.nextFloat() * 2 - 1) * std::exp(-tt * 25.f) + 0.3f * std::sin(2 * 3.14159f * 200.f * tt) * std::exp(-tt * 30.f);
                sig[size_t(i0 + i)] += x;
            }
            kicks += kick; snares += snare;
        }
        int bandNotes = 0;
        for (int p = 0; p + bs <= total; p += bs) {
            juce::AudioBuffer<float> ab(2, bs); for (int c = 0; c < 2; ++c) ab.copyFrom(c, 0, sig.data() + p, bs);
            juce::MidiBuffer midi; ap.processBlock(ab, midi);
            for (const auto m : midi) if (m.getMessage().isNoteOn()) ++bandNotes;
            check(ab.getMagnitude(0, bs) == 0.f, "wtyczka przepuszcza audio bębnów na wyjście");
        }
        std::printf("  audio: wykryte uderzenia %d (stopa %d + werbel %d + hi-hat), nuty zespołu %d, tempo %.1f (bębniarz 100), werbel na 2 i 4: %.2f\n",
                    ap.uiAudioHits.load(), kicks, snares, bandNotes, ap.uiBpm.load(), ap.uiSnareOnBackbeat.load());
        check(ap.uiAudioHits.load() >= kicks + snares, "za mało uderzeń z audio");
        check(bandNotes > 100, "zespół nie gra z bębnów audio");
        check(std::fabs(ap.uiBpm.load() - 100.0) < 3.0, "tempo z audio nie złapane");
        check(ap.uiSnareOnBackbeat.load() > 0.8f, "z audio werbel nie na 2 i 4");
    }
    // Play bez bębnów: w trybie Auto zespół czeka
    {
        SekcjaJazzProcessor wp; FakeHead hw; hw.playing = true; hw.bpm = 100; wp.setPlayHead(&hw); wp.setPlayConfigDetails(0, 2, sr, bs); wp.prepareToPlay(sr, bs);
        int quiet = 0; for (int b = 0; b < int(8 * 4 * 0.6 * sr / bs); ++b) { juce::MidiBuffer m; wp.processBlock(audio, m); for (const auto x : m) quiet += x.getMessage().isNoteOn(); hw.ppq += bs / sr * hw.bpm / 60.0; }
        std::printf("  Play bez bębnów (Auto): %d nut\n", quiet);
        check(quiet == 0, "na Play gra sam, nie czeka na bębny");
    }
    // BPM PROJEKTU: double / half time rozpoznane, latencja z tabeli RTL
    {
        auto runT = [&](double projBpm, double drumQuarterBpm, bool halfPattern, float& bpmOut, float& multOut, float& latOut) {
            SekcjaJazzProcessor q; FakeHead h; h.playing = false; h.bpm = projBpm; q.setPlayHead(&h); q.setPlayConfigDetails(0, 2, sr, bs); q.prepareToPlay(sr, bs);
            const double spb = 60.0 / drumQuarterBpm; double tb = 0;
            for (int b = 0; b < int(16 * 4 * spb * sr / bs); ++b) {
                juce::MidiBuffer midi; double s0 = b * double(bs) / sr, s1 = s0 + bs / sr;
                while (tb * spb < s1) {
                    if (tb * spb >= s0) {
                        int off = juce::jlimit(0, bs - 1, int((tb * spb - s0) * sr)); double f = std::fmod(tb, 4.0);
                        midi.addEvent(juce::MidiMessage::noteOn(10, 42, juce::uint8(70)), off);
                        if (halfPattern) { if (f < 0.01) midi.addEvent(juce::MidiMessage::noteOn(10, 36, juce::uint8(100)), off); if (std::fabs(f - 2.0) < 0.01) midi.addEvent(juce::MidiMessage::noteOn(10, 38, juce::uint8(100)), off); }
                        else { if (f < 0.01 || std::fabs(f - 2.0) < 0.01) midi.addEvent(juce::MidiMessage::noteOn(10, 36, juce::uint8(100)), off); if (std::fabs(f - 1.0) < 0.01 || std::fabs(f - 3.0) < 0.01) midi.addEvent(juce::MidiMessage::noteOn(10, 38, juce::uint8(100)), off); }
                    }
                    tb += 0.5;
                }
                q.processBlock(audio, midi);
            }
            bpmOut = q.uiBpm.load(); multOut = q.uiMult.load(); latOut = q.uiLatMs.load();
        };
        float b1, m1, l1, b2, m2, l2, b3, m3, l3;
        runT(100, 100, false, b1, m1, l1); runT(100, 200, false, b2, m2, l2); runT(100, 100, true, b3, m3, l3);
        std::printf("  BPM projektu 100: normalnie %.1f (×%.1f), double time %.1f (×%.1f), half time %.1f (×%.1f), RTL %.1f ms (bufor %d, TNX)\n", b1, m1, b2, m2, b3, m3, l1, bs);
        check(std::fabs(b1 - 100) < 3 && m1 == 1.f, "normalne tempo z projektu nie trzyma");
        check(std::fabs(b2 - 200) < 6 && m2 == 2.f, "double time nie rozpoznany");
        check(std::fabs(b3 - 50) < 2 && m3 == 0.5f, "half time nie rozpoznany");
        check(std::fabs(l1 - (2 * bs + 120) / 48.0) < 0.1, "RTL nie z tabeli");
    }
    // FORMA: domyślnie losowy standard, chorusy idą dalej
    std::printf("  forma: %s, chorus %d, sekcja %c\n", proc.uiForm.load() >= 0 ? skj::kForms[proc.uiForm.load()].name : "pole", proc.uiChorus.load(), proc.uiSection.load());
    check(proc.uiForm.load() >= 0, "forma ze standardów nie wybrana");
    check(proc.uiChorus.load() >= 2, "forma nie przechodzi do następnego chorusa");
    // INNY START + REAKCJE: dwa starty na żywo z tymi samymi bębnami, potem akcenty i przejścia
    {
        struct Ev { long t; int key; };
        auto runLive = [&](SekcjaJazzProcessor& q, int bars, bool accents, std::vector<Ev>& out, std::vector<long>* accentT, std::vector<long>* fillT) {
            const double bpmL = 100, spbL = 60.0 / bpmL; double tb = 0;
            for (int b = 0; b < int(bars * 4 * spbL * sr / bs); ++b) {
                juce::MidiBuffer midi; double s0 = b * double(bs) / sr, s1 = s0 + bs / sr;
                while (tb * spbL < s1) {
                    if (tb * spbL >= s0) {
                        int off = juce::jlimit(0, bs - 1, int((tb * spbL - s0) * sr)); double f = std::fmod(tb, 4.0); int bar = int(tb / 4.0);
                        const long at = long(b) * bs + off;
                        midi.addEvent(juce::MidiMessage::noteOn(10, 51, juce::uint8(70)), off);
                        if (f < 0.01 || std::fabs(f - 2.0) < 0.01) midi.addEvent(juce::MidiMessage::noteOn(10, 36, juce::uint8(90)), off);
                        if (std::fabs(f - 1.0) < 0.01 || std::fabs(f - 3.0) < 0.01) midi.addEvent(juce::MidiMessage::noteOn(10, 38, juce::uint8(85)), off);
                        if (accents && bar >= 4 && bar % 2 == 0 && std::fabs(f - 1.5) < 0.01) { midi.addEvent(juce::MidiMessage::noteOn(10, 38, juce::uint8(127)), off); if (accentT) accentT->push_back(at); }
                        if (accents && bar >= 4 && bar % 4 == 3 && f >= 2.99) { midi.addEvent(juce::MidiMessage::noteOn(10, f < 3.6 ? 48 : 45, juce::uint8(110)), off); if (fillT && f < 3.01) fillT->push_back(long((bar + 1) * 4 * spbL * sr)); }
                    }
                    tb += 0.25;
                }
                q.processBlock(audio, midi);
                for (const auto m : midi) if (m.getMessage().isNoteOn()) out.push_back({long(b) * bs + m.samplePosition, m.getMessage().getChannel() * 128 + m.getMessage().getNoteNumber()});
            }
        };
        auto mk = [&](std::unique_ptr<SekcjaJazzProcessor>& q, FakeHead& h) { q = std::make_unique<SekcjaJazzProcessor>(); h.playing = false; h.bpm = 100; q->setPlayHead(&h); q->setPlayConfigDetails(0, 2, sr, bs); q->prepareToPlay(sr, bs); };
        std::unique_ptr<SekcjaJazzProcessor> qa, qb; FakeHead ha, hb; mk(qa, ha); mk(qb, hb);
        std::vector<Ev> ea, eb; runLive(*qa, 8, false, ea, nullptr, nullptr); juce::Thread::sleep(3); runLive(*qb, 8, false, eb, nullptr, nullptr);
        int same = 0; const size_t nn = std::min<size_t>(40, std::min(ea.size(), eb.size()));
        for (size_t i = 0; i < nn; ++i) same += (std::abs(ea[i].t - eb[i].t) < 200 && ea[i].key == eb[i].key);
        std::printf("  dwa starty z tymi samymi bębnami: %d/%zu pierwszych nut identycznych (formy: %s / %s)\n", same, nn,
                    skj::kForms[std::max(0, qa->uiForm.load())].name, skj::kForms[std::max(0, qb->uiForm.load())].name);
        check(nn >= 20 && same < int(nn) * 6 / 10, "start za każdym razem taki sam");
        // reakcje: akcent werbla na „i” po 2 -> akord fortepianu w ciągu 40 ms; przejście tomów -> wszyscy na „raz”
        std::unique_ptr<SekcjaJazzProcessor> qc; FakeHead hc; mk(qc, hc);
        std::vector<Ev> ec; std::vector<long> acc, fills; runLive(*qc, 24, true, ec, &acc, &fills);
        int hit = 0; for (long t : acc) { for (auto& e : ec) if (e.key / 128 == 1 && e.t >= t && e.t - t < long(0.04 * sr)) { ++hit; break; } }
        int fhit = 0; for (long t : fills) { int c = 0; for (auto& e : ec) if ((e.key / 128 == 1 || e.key / 128 == 2) && std::abs(e.t - t) < long(0.05 * sr)) ++c; fhit += c >= 3; }
        std::printf("  (tempo w teście reakcji %.1f ×%.1f)\n", qc->uiBpm.load(), qc->uiMult.load());
        std::printf("  reakcje: akcenty werbla %zu, akord fortepianu od razu po %d; przejścia %zu, zespół na raz po %d (licznik: reakcje %d, przejścia %d)\n", acc.size(), hit, fills.size(), fhit, qc->uiStabs.load(), qc->uiFills.load());
        check(hit * 2 >= int(acc.size()), "fortepian nie odpowiada na akcenty werbla");
        check(fhit * 2 >= int(fills.size()) && qc->uiFills.load() >= 3, "zespół nie reaguje na przejścia na tomach");
        int saxAfter = 0; for (long t : fills) { for (auto& e : ec) if (e.key / 128 == 4 && e.t >= t - long(0.03 * sr) && e.t - t < long(0.4 * sr)) { ++saxAfter; break; } }
        std::printf("  fortepian (prowadzi) na zawołanie bębnów: %d razy, wszedł zaraz po przejściu %d/%zu\n", qc->uiCues.load(), saxAfter, fills.size());
        check(qc->uiCues.load() + saxAfter >= 2, "prowadzący nie odpowiada bębnom");
        // TEMAT Z PLIKU: własna 8-taktowa melodia testowa, fortepian ma ją zagrać w 1. chorusie i cytować później
        {
            juce::MidiMessageSequence mel; const int tpq = 480;
            struct TN { double t, l; int p; };
            const TN tn[] = {{0,1,64},{1,1,67},{2,2,72},{4,1.5,71},{5.5,0.5,69},{6,2,67},{8,1,65},{9,1,69},{10,2,74},{12,3,72},{16,1,64},{17,1,67},{18,1.5,72},{19.5,0.5,74},{20,4,76},
                             {24,1,74},{25,1,72},{26,2,69},{28,2,67},{30,2,65},{32,1,64},{33,1,62},{34,2,60},{36,4,67},{40,1,72},{41,1,71},{42,2,69},{44,3,67},{48,1,65},{49,1,64},{50,2,62},{52,4,60}};
            for (auto& x : tn) { mel.addEvent(juce::MidiMessage::noteOn(1, x.p, juce::uint8(90)), x.t * tpq); mel.addEvent(juce::MidiMessage::noteOff(1, x.p), (x.t + x.l) * tpq - 1); }
            mel.updateMatchedPairs(); juce::MidiFile mf; mf.setTicksPerQuarterNote(tpq); mf.addTrack(mel);
            auto tf = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("SKJ_temat_testowy.mid"); tf.deleteFile();
            { juce::FileOutputStream os(tf); mf.writeTo(os); }
            std::unique_ptr<SekcjaJazzProcessor> qt; FakeHead ht; mk(qt, ht);
            qt->apvts.getParameter(skj::id::forma)->setValueNotifyingHost(0.f);
            qt->apvts.getParameter(skj::id::cytaty)->setValueNotifyingHost(1.f);
            qt->setProgressionText("Cmaj7 | Am7 | Dm7 | G7 | Em7 | A7 | Dm7 G7 | Cmaj7 | Fmaj7 | Fm6 | Em7 | A7 | Dm7 | G7 | Cmaj7 | Cmaj7");
            juce::String err; const auto info = qt->theme.load(tf, err); qt->userTheme = true;
            std::vector<Ev> et; runLive(*qt, 96, false, et, nullptr, nullptr);
            const double spbT = 0.6; int found = 0, total = 0;
            for (auto& x : tn) { ++total; for (auto& e : et) if (e.key / 128 == 4 && (e.key % 128) % 12 == x.p % 12 && std::fabs(e.t / sr - x.t * spbT) < 0.45 * spbT) { ++found; break; } }
            int lead2 = 0; for (auto& e : et) if (e.key / 128 == 4 && e.t / sr > 16 * 4 * spbT) ++lead2;
            std::printf("  temat z pliku: %s%s, w 1. chorusie zagrane %d/%d nut tematu, cytaty później %d, fortepian po temacie %d nut\n",
                        info.toRawUTF8(), err.toRawUTF8(), found, total, qt->uiThemeQuotes.load(), lead2);
            check(err.isEmpty() && qt->theme.get().bars == 14, "temat nie wczytany albo zła długość");
            check(found * 10 >= total * 8, "fortepian nie gra tematu z pliku");
            check(qt->uiThemeQuotes.load() >= 1, "brak cytatów tematu w solówkach");
            check(lead2 > 20, "po temacie fortepian milczy");
            tf.deleteFile();
        }
        // SZABLON: pusty ślad melodii -> czytelny komunikat; melodia na kanale 16 bez innych nut -> też wczytana
        {
            juce::MidiFile mf2; mf2.setTicksPerQuarterNote(480);
            juce::MidiMessageSequence t1; t1.addEvent(juce::MidiMessage::textMetaEvent(3, "Track 1"), 0); mf2.addTrack(t1);
            juce::MidiMessageSequence t2; for (int i = 0; i < 8; ++i) { t2.addEvent(juce::MidiMessage::noteOn(16, 60 + i, juce::uint8(60)), i * 480); t2.addEvent(juce::MidiMessage::noteOff(16, 60 + i), i * 480 + 400); } t2.updateMatchedPairs(); mf2.addTrack(t2);
            auto f2 = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("SKJ_szablon.mid"); f2.deleteFile(); { juce::FileOutputStream os(f2); mf2.writeTo(os); }
            SekcjaJazzProcessor qs; juce::String e2; qs.theme.load(f2, e2);
            std::printf("  szablon: %s\n", e2.isEmpty() ? "wczytany (kanał 16 jako ostateczność)" : e2.toRawUTF8());
            check(e2.isEmpty() && qs.theme.get().count == 8, "plik z nutami tylko na kanale 16 nie wczytany");
            f2.deleteFile();
            auto tplF = juce::File("/Users/grzegorzstec/Desktop/SPLICE AI/jazz/Szablon tematu - Fly Me to the Moon (akordy, 32 takty).mid");
            if (tplF.existsAsFile()) { SekcjaJazzProcessor qq; juce::String e3; qq.theme.load(tplF, e3); std::printf("  pusty szablon Fly Me: %s\n", e3.toRawUTF8()); check(e3.contains("pusty"), "pusty szablon wczytany jako temat"); }
        }
        // AUTO-TEMAT: nic nie wybrano -> losowy Chopin z jego akordami, fortepian gra temat
        {
            std::unique_ptr<SekcjaJazzProcessor> qa2; FakeHead ha2; mk(qa2, ha2);
            std::vector<Ev> ea2; runLive(*qa2, 8, false, ea2, nullptr, nullptr);
            const int ai = qa2->uiAutoTheme.load();
            std::printf("  auto-temat: %s, forma %d t., stan %d\n", ai >= 0 ? skj::kBuiltinThemes[ai].name : "brak", qa2->uiProgBars.load(), qa2->uiThemeState.load());
            check(ai >= 0 && qa2->uiProgBars.load() == skj::kBuiltinThemes[ai].bars && qa2->uiThemeNotes.load() > 8, "brak automatycznego tematu");
        }
        // KODA: bębny kończą w środku frazy tematu -> fortepian dogrywa frazę sam, reszta milknie
        {
            std::unique_ptr<SekcjaJazzProcessor> qk; FakeHead hk; mk(qk, hk);
            qk->useBuiltinTheme(1);   // c-moll, 16 taktów, fraza bez oddechów
            std::vector<Ev> ek; runLive(*qk, 6, false, ek, nullptr, nullptr);
            const long stopT = long(6 * 4 * 0.6 * sr);
            int st4 = 0;
            for (int b = 0; b < int(8 * 4 * 0.6 * sr / bs); ++b) {
                juce::MidiBuffer midi; qk->processBlock(audio, midi); st4 = std::max(st4, qk->uiThemeState.load());
                for (const auto m : midi) if (m.getMessage().isNoteOn()) ek.push_back({stopT + long(b) * bs + m.samplePosition, m.getMessage().getChannel() * 128 + m.getMessage().getNoteNumber()});
            }
            int leadAfter = 0, othersAfter = 0; double lastLead = 0;
            for (auto& e : ek) if (e.t > stopT + long(2.7 * 0.6 * sr)) { if (e.key / 128 == 4) { ++leadAfter; lastLead = std::max(lastLead, (e.t - stopT) / sr / 0.6); } else ++othersAfter; }
            std::printf("  koda: po ucichnięciu bębnów fortepian dograł %d nut (do %.1f miary), reszta zespołu %d nut, stan %d\n", leadAfter, lastLead, othersAfter, st4);
            check(leadAfter >= 2 && lastLead < 14.0 && othersAfter == 0 && st4 == 4, "brak kody tematu albo zespół gra dalej");
        }
        // PADY: długie akordy na kanale 1, bez stabów
        {
            std::unique_ptr<SekcjaJazzProcessor> qp; FakeHead hp; mk(qp, hp);
            qp->apvts.getParameter(skj::id::akordy)->setValueNotifyingHost(1.f);
            std::vector<Ev> ep; runLive(*qp, 12, true, ep, nullptr, nullptr);
            int c1 = 0; for (auto& e : ep) if (e.key / 128 == 1 && e.t > long(4 * 0.6 * sr)) ++c1;
            std::printf("  pady: %d nut na kanale 1 w 11 taktach (%.1f na takt)\n", c1, c1 / 11.0);
            check(c1 > 11 && c1 <= 11 * 9, "pady: za mało albo za dużo ataków");
        }
        // WBUDOWANE TEMATY (Chopin, domena publiczna): akordy poprawne, fortepian gra melodię
        for (int bi = 0; bi < skj::kNumBuiltinThemes; ++bi) {
            int bars = 0; const bool ok = SekcjaJazzProcessor::validateProgression(juce::String(juce::CharPointer_UTF8(skj::kBuiltinThemes[bi].prog)), &bars);
            check(ok && bars == skj::kBuiltinThemes[bi].bars, "akordy wbudowanego tematu nie przechodzą walidacji albo zła liczba taktów");
            std::unique_ptr<SekcjaJazzProcessor> qb2; FakeHead hb2; mk(qb2, hb2);
            qb2->useBuiltinTheme(bi);
            std::vector<Ev> eb2; runLive(*qb2, skj::kBuiltinThemes[bi].bars, false, eb2, nullptr, nullptr);
            int found = 0, total = 0; const auto& B = skj::kBuiltinThemes[bi];
            for (int i = 0; i < B.count; ++i) { if (B.notes[i].t > B.bars * 4 - 2) continue; ++total; for (auto& e : eb2) if (e.key / 128 == 4 && (e.key % 128) % 12 == B.notes[i].p % 12 && std::fabs(e.t / sr - B.notes[i].t * 0.6) < 0.45 * 0.6) { ++found; break; } }
            std::printf("  %s: forma %d t., zagrane %d/%d nut tematu, stan %d\n", B.name, qb2->uiProgBars.load(), found, total, qb2->uiThemeState.load());
            check(qb2->uiProgBars.load() == B.bars && found * 10 >= total * 8, "wbudowany temat nie gra");
        }
    }
    // stan: progresja przeżywa zapis
    proc.setProgressionText("Dm9 | G13sus"); juce::MemoryBlock mb; proc.getStateInformation(mb);
    SekcjaJazzProcessor p2; p2.setStateInformation(mb.getData(), int(mb.getSize()));
    check(p2.getProgressionText() == "Dm9 | G13sus", "progresja nie zapisała się w stanie");
    // zrzut okna
    if (argc > 1) {
        std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
        auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
        juce::File f{juce::String(argv[1])}; f.deleteFile(); juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
        std::printf("  zrzut UI: %s\n", argv[1]);
    }
    std::printf(fails ? "WYNIK: %d błędów\n" : "WYNIK: wtyczka OK\n", fails);
    return fails ? 1 : 0;
}
