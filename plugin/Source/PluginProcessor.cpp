#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace skj;
using APF = juce::AudioParameterFloat; using APB = juce::AudioParameterBool; using APC = juce::AudioParameterChoice; using API = juce::AudioParameterInt;

juce::AudioProcessorValueTreeState::ParameterLayout skj::createLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; });
    auto noteName = [](int v, int) { return juce::String(v) + " (" + juce::MidiMessage::getMidiNoteName(v, true, true, 3) + ")"; };
    auto noteAttr = juce::AudioParameterIntAttributes().withStringFromValueFunction(noteName);
    auto P = [](const char* s) { return juce::ParameterID{s, 1}; };
    l.add(std::make_unique<API>(P(id::wariacja), "Wariacja", 1, 99, 1));
    l.add(std::make_unique<APF>(P(id::ozdobniki), "Ozdobniki", juce::NormalisableRange<float>(0.f, 1.f), 0.8f, pct));
    l.add(std::make_unique<APF>(P(id::gestoscSaksu), juce::String(juce::CharPointer_UTF8("Gęstość saksu")), juce::NormalisableRange<float>(0.f, 1.f), 0.45f, pct));
    l.add(std::make_unique<APC>(P(id::basTryb), "Tryb basu", juce::StringArray{juce::String(juce::CharPointer_UTF8("Auto (słucha bębnów)")), juce::String(juce::CharPointer_UTF8("Groove (łapie stopę)")), "2-feel", "Walking", juce::String(juce::CharPointer_UTF8("Pedał"))}, 0));
    l.add(std::make_unique<APB>(P(id::comping), "Pianista comping", true));
    l.add(std::make_unique<APB>(P(id::bas), "Bas", true));
    l.add(std::make_unique<APB>(P(id::saks), "Saksofon", true));
    l.add(std::make_unique<APB>(P(id::odpowiedzi), "Odpowiedzi fortepianu", true));
    l.add(std::make_unique<APB>(P(id::gitara), "Gitara", true));
    l.add(std::make_unique<APB>(P(id::pianistaProwadzi), juce::String(juce::CharPointer_UTF8("Pianista prowadzi zespół")), true));
    l.add(std::make_unique<APC>(P(id::gitaraRola), "Rola gitary", juce::StringArray{juce::String(juce::CharPointer_UTF8("Wypełnienia w dziurach")), "Palm-mute groove"}, 0));
    l.add(std::make_unique<APF>(P(id::gitaraGestosc), juce::String(juce::CharPointer_UTF8("Gęstość gitary")), juce::NormalisableRange<float>(0.f, 1.f), 0.5f, pct));
    l.add(std::make_unique<APF>(P(id::miejscePiano), "Miejsce dla Piano", juce::NormalisableRange<float>(0.f, 1.f), 0.6f, pct));
    l.add(std::make_unique<API>(P(id::gitaraRejestr), "Rejestr gitary", 60, 84, 72, noteAttr));
    l.add(std::make_unique<API>(P(id::gitaraNajnizsza), juce::String(juce::CharPointer_UTF8("Najniższa nuta gitary")), 48, 72, 52, noteAttr));
    l.add(std::make_unique<API>(P(id::ksOpen), "Keyswitch open", 0, 127, 36, noteAttr));
    l.add(std::make_unique<API>(P(id::ksMute), "Keyswitch palm mute", 0, 127, 37, noteAttr));
    l.add(std::make_unique<API>(P(id::ksSlideIn), "Keyswitch slajd do nuty", 0, 127, 47, noteAttr));
    l.add(std::make_unique<API>(P(id::ksSlideDown), juce::String(juce::CharPointer_UTF8("Keyswitch zjazd w dół")), 0, 127, 45, noteAttr));
    l.add(std::make_unique<API>(P(id::ksSlideUp), juce::String(juce::CharPointer_UTF8("Keyswitch zjazd w górę")), 0, 127, 44, noteAttr));
    l.add(std::make_unique<APB>(P(id::zmianaSekcji), "Zmiana sekcji (break)", false));
    l.add(std::make_unique<APB>(P(id::przepuscBebny), juce::String(juce::CharPointer_UTF8("Przepuść bębny dalej")), false));
    return l;
}

SekcjaJazzProcessor::SekcjaJazzProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SKJ", createLayout()) {
    progText = kPresets[0].prog;
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(p)) apvts.addParameterListener(r->getParameterID(), this);
}
SekcjaJazzProcessor::~SekcjaJazzProcessor() {
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(p)) apvts.removeParameterListener(r->getParameterID(), this);
}

jazz::BandConfig SekcjaJazzProcessor::buildConfig() const {
    auto v = [&](const char* s) { return apvts.getRawParameterValue(s)->load(); };
    jazz::BandConfig c;
    c.seed = uint32_t(v(id::wariacja));
    c.ornaments = v(id::ozdobniki); c.leadDensity = v(id::gestoscSaksu);
    int bt = int(v(id::basTryb)); c.bassMode = bt == 0 ? uint8_t(jazz::BASS_AUTO) : uint8_t(bt == 1 ? jazz::BASS_GROOVE : bt == 2 ? jazz::BASS_TWO_FEEL : bt == 3 ? jazz::BASS_WALKING : jazz::BASS_PEDAL);
    c.comping = v(id::comping) > 0.5f; c.bass = v(id::bas) > 0.5f; c.lead = v(id::saks) > 0.5f; c.answer = v(id::odpowiedzi) > 0.5f; c.guitar = v(id::gitara) > 0.5f;
    c.pianoLeads = v(id::pianistaProwadzi) > 0.5f;
    c.chComp = 1; c.chBass = 2; c.chLead = 3; c.chAnswer = 4;
    jazz::GuitarConfig& g = c.gtr;
    g.channel = 4; g.role = int(v(id::gitaraRola)) == 1 ? jazz::GTR_MUTED_GROOVE : jazz::GTR_FILLS;
    g.density = v(id::gitaraGestosc); g.space = v(id::miejscePiano); g.ornaments = c.ornaments * 0.8f;
    g.center = int(v(id::gitaraRejestr)); g.lowest = int(v(id::gitaraNajnizsza)); g.highest = std::max(g.center + 12, g.lowest + 24);
    g.ksOpen = int(v(id::ksOpen)); g.ksMute = int(v(id::ksMute)); g.ksSlideIn = int(v(id::ksSlideIn));
    g.ksSlideDown = int(v(id::ksSlideDown)); g.ksSlideUp = int(v(id::ksSlideUp));
    return c;
}

void SekcjaJazzProcessor::prepareToPlay(double sampleRate, int) {
    sr = sampleRate; configDirty = true; progDirty = true; queue.clear(); lastPlannedBar = -1000; lastPpqEnd = -1; wasPlaying = false;
}

bool SekcjaJazzProcessor::validateProgression(const juce::String& s, int* bars) {
    jazz::Progression<256> p; bool ok = p.parse(s.toRawUTF8()); if (bars) *bars = ok ? p.n : 0; return ok;
}
void SekcjaJazzProcessor::setProgressionText(const juce::String& s) { { const juce::SpinLock::ScopedLockType l(progLock); progText = s; } progDirty = true; }
juce::String SekcjaJazzProcessor::getProgressionText() const { const juce::SpinLock::ScopedLockType l(progLock); return progText; }

void SekcjaJazzProcessor::flush(juce::MidiBuffer& midi, int offset) {
    queue.panic([&](int, const jazz::TimedMsg& m) {
        if ((m.status & 0xF0) == 0xE0) midi.addEvent(juce::MidiMessage::pitchWheel((m.status & 0x0F) + 1, 8192), offset);
        else midi.addEvent(juce::MidiMessage(m.status, m.d1, m.d2), offset);
    });
    for (int ch = 1; ch <= 5; ++ch) { midi.addEvent(juce::MidiMessage::controllerEvent(ch, 1, 0), offset); midi.addEvent(juce::MidiMessage::controllerEvent(ch, 64, 0), offset); }
    lastPpqEnd = -1;
}

void SekcjaJazzProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd;
    audio.clear();
    const int n = audio.getNumSamples();

    if (progDirty.load()) {   // nowa progresja z UI / stanu
        const juce::SpinLock::ScopedTryLockType l(progLock);
        if (l.isLocked()) { progText.copyToUTF8(progBuf, sizeof(progBuf)); progDirty = false; if (!band.setProgression(progBuf)) band.setProgression(kPresets[0].prog); }
    }
    if (configDirty.exchange(false)) {   // zmiana gałek strukturalnych: nowy zespół (perkusję słucha od nowa)
        band.init(buildConfig());
        if (!band.setProgression(progBuf[0] ? progBuf : kPresets[0].prog)) band.setProgression(kPresets[0].prog);
    }

    juce::MidiBuffer drumsIn; drumsIn.swapWith(midi);
    const bool passDrums = apvts.getRawParameterValue(id::przepuscBebny)->load() > 0.5f;
    if (passDrums) for (const auto m : drumsIn) midi.addEvent(m.getMessage(), m.samplePosition);

    auto* ph = getPlayHead(); juce::Optional<juce::AudioPlayHead::PositionInfo> pos; if (ph) pos = ph->getPosition();
    const bool playing = pos && pos->getIsPlaying() && pos->getPpqPosition() && pos->getBpm();
    uiPlaying = playing ? 1 : 0;
    if (!playing) { if (wasPlaying) flush(midi, 0); wasPlaying = false; return; }

    const double bpm = *pos->getBpm(), ppq0 = *pos->getPpqPosition();
    const double ppq1 = ppq0 + n / sr * bpm / 60.0;
    if (!wasPlaying || (lastPpqEnd >= 0 && std::abs(ppq0 - lastPpqEnd) > 0.02)) {   // start, skok, pętla
        if (wasPlaying) flush(midi, 0);
        queue.clear(); lastPlannedBar = int(std::floor(ppq0 / 4.0)) - 1; dropBefore = ppq0;
    }
    wasPlaying = true; lastPpqEnd = ppq1;

    // 1. bębny z wejścia -> analiza (perkusja zmieniona w MIDI = sygnał dla pianisty)
    for (const auto m : drumsIn) {
        const auto msg = m.getMessage();
        if (msg.isNoteOn()) { band.drumNoteOn(ppq0 + m.samplePosition / sr * bpm / 60.0, msg.getNoteNumber(), msg.getVelocity()); uiDrumHits.fetch_add(1); }
    }

    // 2. planowanie: takt N+1 na 2. mierze taktu N
    const bool section = apvts.getRawParameterValue(id::zmianaSekcji)->load() > 0.5f;
    const bool sectionEdge = section && !lastSection; lastSection = section;
    const int barNow = int(std::floor(ppq0 / 4.0));
    while (lastPlannedBar < barNow + 1 && ppq1 >= (lastPlannedBar + 1) * 4.0 - 3.0) {
        ++lastPlannedBar; planned.clear();
        band.planBar(lastPlannedBar, bpm, planned, sectionEdge || section);
        for (int i = 0; i < planned.n; ++i) {
            const auto& e = planned.e[i];
            if (e.ppq < dropBefore - 1e-6) continue;   // po starcie w środku taktu nie sypiemy zaległych nut na raz
            queue.add(e);
            if (e.type == jazz::EV_NOTE && e.ch < 5 && !(e.flags & 16)) uiChannelHits[e.ch].fetch_add(1);
            if (e.type == jazz::EV_NOTE && e.ch == 1 && (e.flags & 4)) uiBassPush.fetch_add(1);
        }
        uiBar = lastPlannedBar;
    }
    uiSwing = band.drums.swing8(); uiBpm = float(bpm); uiDensity = int(band.drums.density(barNow));

    // 3. wysyłka tego, co wypada w bloku
    queue.drain(ppq0, ppq1, bpm, sr, n, [&](int off, const jazz::TimedMsg& m) {
        if ((m.status & 0xF0) == 0xE0) midi.addEvent(juce::MidiMessage::pitchWheel((m.status & 0x0F) + 1, m.bend + 8192), off);
        else midi.addEvent(juce::MidiMessage(m.status, m.d1, m.d2), off);
    });
}

void SekcjaJazzProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto st = apvts.copyState(); st.setProperty("progresja", getProgressionText(), nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
}
void SekcjaJazzProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size)) {
        auto st = juce::ValueTree::fromXml(*xml);
        if (st.isValid()) { if (st.hasProperty("progresja")) setProgressionText(st["progresja"].toString()); apvts.replaceState(st); configDirty = true; }
    }
}

juce::AudioProcessorEditor* SekcjaJazzProcessor::createEditor() { return new SekcjaJazzEditor(*this); }

#if !SKJ_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SekcjaJazzProcessor(); }
#endif
