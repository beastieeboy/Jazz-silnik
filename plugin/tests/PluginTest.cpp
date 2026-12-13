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
