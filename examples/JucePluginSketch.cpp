// SZKIC (nie kompiluje się samodzielnie): jak wpiąć jazz-silnik w AudioProcessor JUCE (plugin MIDI / instrument).
// Perkusja przychodzi na wejście MIDI (np. z Superior Drummera przez routing w REAPER-ze), zespół wychodzi na kanałach 1–4.
#include <JuceHeader.h>
#include "jazz/jazz.h"

class JazzBandProcessor : public juce::AudioProcessor {
    jazz::Band band;
    jazz::EventQueue<4096> queue;
    jazz::EventBuffer<1024> planned;
    int lastPlannedBar = -1000;
    double lastPpqEnd = -1;
public:
    void prepareToPlay(double, int) override {
        jazz::BandConfig cfg;                       // z APVTS: instrumenty, kanały, ornaments, leadDensity, seed („Wariacja”)
        band.init(cfg);
        band.setProgression("Am9 Fmaj7 | Am9 Fmaj7 | Gmaj7 | Fmaj7 | G6 Fmaj7 | G6 Am7");   // z pola tekstowego presetu
    }
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override {
        audio.clear();
        auto pos = getPlayHead() ? getPlayHead()->getPosition() : juce::Optional<juce::AudioPlayHead::PositionInfo>();
        if (!pos || !pos->getIsPlaying() || !pos->getPpqPosition() || !pos->getBpm()) { flush(midi); return; }
        const double bpm = *pos->getBpm(), sr = getSampleRate(), ppq0 = *pos->getPpqPosition();
        const int n = audio.getNumSamples(); const double ppq1 = ppq0 + n / sr * bpm / 60.0;
        if (lastPpqEnd >= 0 && std::abs(ppq0 - lastPpqEnd) > 0.01) { flush(midi); lastPlannedBar = int(std::floor(ppq0 / 4.0)) - 1; } // skok / pętla
        lastPpqEnd = ppq1;

        // 1. perkusja z wejścia -> analiza (pozycja w PPQ z offsetu próbki)
        for (const auto m : midi) {
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) band.drumNoteOn(ppq0 + m.samplePosition / sr * bpm / 60.0, msg.getNoteNumber(), msg.getVelocity());
        }
        midi.clear();   // albo przepuść perkusję dalej, jeśli plugin ma ją też grać

        // 2. planuj takt N+1 na 2. mierze taktu N (antycypacje i przebiegi zaczynają się wcześniej niż takt)
        const int barNow = int(std::floor(ppq0 / 4.0));
        while (lastPlannedBar < barNow + 1 && ppq1 >= (lastPlannedBar + 1) * 4.0 - 3.0) {
            ++lastPlannedBar; planned.clear();
            band.planBar(lastPlannedBar, bpm, planned /*, sectionChange z parametru/automacji */);
            queue.addAll(planned);
        }
        // 3. wyślij to, co wypada w tym bloku
        queue.drain(ppq0, ppq1, bpm, sr, n, [&](int off, const jazz::TimedMsg& m) {
            if ((m.status & 0xF0) == 0xE0) midi.addEvent(juce::MidiMessage::pitchWheel((m.status & 0x0F) + 1, m.bend + 8192), off);
            else midi.addEvent(juce::MidiMessage(m.status, m.d1, m.d2), off);
        });
    }
    void flush(juce::MidiBuffer& midi) { queue.panic([&](int off, const jazz::TimedMsg& m) { midi.addEvent(juce::MidiMessage(m.status, m.d1, m.d2), off); }); lastPpqEnd = -1; }
    // ... reszta AudioProcessor (acceptsMidi/producesMidi = true, isMidiEffect itd.)
};
