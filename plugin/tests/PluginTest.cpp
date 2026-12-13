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
    for (int ch = 1; ch <= 3; ++ch) check(onsPerCh[ch] > 20, "kanał " + juce::String(ch) + " prawie nie gra");
    check(onsPerCh[5] > 10, "gitara prawie nie gra");
    check(gtrLow == 0, "gitara trafiła w klawisze patternów 40-43");
    check(firstBlockEvents <= 8, "wysyp nut na starcie: " + juce::String(firstBlockEvents));
    check(hanging == 0, "wiszące nuty po stopie: " + juce::String(hanging));
    // NA ŻYWO: transport stoi (REAPER 120 BPM), bębniarz gra 104 BPM -> zespół musi grać i złapać tempo
    {
        SekcjaJazzProcessor lp; FakeHead h2; h2.playing = false; h2.bpm = 120; lp.setPlayHead(&h2); lp.setPlayConfigDetails(0, 2, sr, bs); lp.prepareToPlay(sr, bs);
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
        for (int b = 0; b < int(3 * 4 * spb * sr / bs); ++b) { juce::MidiBuffer midi; lp.processBlock(audio, midi); for (const auto m : midi) { if (m.getMessage().isNoteOn()) ++on; if (m.getMessage().isNoteOff()) ++off; } }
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
        SekcjaJazzProcessor ap; FakeHead h3; h3.playing = false; h3.bpm = 120; ap.setPlayHead(&h3);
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
