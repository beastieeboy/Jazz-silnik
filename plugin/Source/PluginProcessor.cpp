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
    l.add(std::make_unique<APC>(P(id::zegar), "Zegar", juce::StringArray{juce::String(juce::CharPointer_UTF8("Auto: transport albo na żywo")), "Tylko transport (Play)", juce::String(juce::CharPointer_UTF8("Tylko na żywo (od bębnów)"))}, 0));
    l.add(std::make_unique<APB>(P(id::tempoZBebnow), juce::String(juce::CharPointer_UTF8("Tempo z bębnów (na żywo)")), true));
    l.add(std::make_unique<APC>(P(id::wyjscie), juce::String(juce::CharPointer_UTF8("Wyjście")), juce::StringArray{juce::String(juce::CharPointer_UTF8("Cały zespół (kanały 1–5)")), "Tylko pianista (kanał 1)", "Tylko bas (kanał 1)", "Tylko saks (kanał 1)", "Tylko fortepian odp. (kanał 1)", "Tylko gitara (kanał 1)"}, 0));
    l.add(std::make_unique<APC>(P(id::zrodloBebnow), juce::String(juce::CharPointer_UTF8("Źródło bębnów")), juce::StringArray{"Auto (MIDI, a bez MIDI audio)", "Tylko MIDI", juce::String(juce::CharPointer_UTF8("Tylko audio (wejście ścieżki)"))}, 0));
    l.add(std::make_unique<APF>(P(id::czuloscAudio), juce::String(juce::CharPointer_UTF8("Czułość audio")), juce::NormalisableRange<float>(0.f, 1.f), 0.5f, juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; })));
    auto nuta = [&](const char* pid, const char* name, int def) { l.add(std::make_unique<API>(P(pid), juce::String(juce::CharPointer_UTF8(name)), 0, 127, def)); };
    nuta(id::nutaStopy, "Mapa: stopa", 36); nuta(id::nutaWerbla, "Mapa: werbel", 38); nuta(id::nutaCross, "Mapa: cross-stick", 37);
    nuta(id::nutaHihat, "Mapa: hi-hat", 42); nuta(id::nutaHihatOtw, "Mapa: hi-hat otwarty", 46); nuta(id::nutaRide, "Mapa: ride", 51);
    nuta(id::nutaTom1, "Mapa: tom 1", 48); nuta(id::nutaTom2, "Mapa: tom 2 (floor)", 45);
    l.add(std::make_unique<APC>(P(id::uczNute), juce::String(juce::CharPointer_UTF8("Ucz nutę")), juce::StringArray{juce::String(juce::CharPointer_UTF8("wyłączone")), "stopa", "werbel", "cross-stick", "hi-hat", "hi-hat otwarty", "ride", "tom 1", "tom 2"}, 0));
    l.add(std::make_unique<APC>(P(id::kanalBebnow), juce::String(juce::CharPointer_UTF8("Kanał bębnów")), juce::StringArray{"Wszystkie", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"}, 0));
    l.add(std::make_unique<APB>(P(id::przepuscBebny), juce::String(juce::CharPointer_UTF8("Przepuść bębny dalej")), false));
    return l;
}

SekcjaJazzProcessor::SekcjaJazzProcessor()
    : AudioProcessor(BusesProperties().withInput(juce::String(juce::CharPointer_UTF8("Bębny audio")), juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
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
    sr = sampleRate; audioDrums.prepare(sampleRate); configDirty = true; progDirty = true; queue.clear(); lastPlannedBar = -1000; lastPpqEnd = -1; wasPlaying = false;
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
    const int n = audio.getNumSamples();
    // bębny z audio (wejście ścieżki) -> uderzenia; potem wyjście audio wyciszone (wtyczka gra tylko MIDI)
    skj::AudioDrums::Hit aHits[64]; int naHits = 0;
    {
        const int src = int(apvts.getRawParameterValue(skj::id::zrodloBebnow)->load());   // 0 auto, 1 MIDI, 2 audio
        const int inCh = getTotalNumInputChannels();
        if (src != 1 && inCh > 0 && audio.getNumChannels() > 0) {
            const float* L = audio.getReadPointer(0); const float* R = (inCh > 1 && audio.getNumChannels() > 1) ? audio.getReadPointer(1) : nullptr;
            naHits = audioDrums.process(L, R, n, apvts.getRawParameterValue(skj::id::czuloscAudio)->load(), aHits, 64);
        }
    }
    audio.clear();

    if (progDirty.load()) {   // nowa progresja z UI / stanu
        const juce::SpinLock::ScopedTryLockType l(progLock);
        if (l.isLocked()) { progText.copyToUTF8(progBuf, sizeof(progBuf)); progDirty = false; if (!band.setProgression(progBuf)) band.setProgression(kPresets[0].prog); }
    }
    if (configDirty.exchange(false)) {   // zmiana gałek strukturalnych: nowy zespół (perkusję słucha od nowa)
        band.init(buildConfig());
        if (!band.setProgression(progBuf[0] ? progBuf : kPresets[0].prog)) band.setProgression(kPresets[0].prog);
    }

    juce::MidiBuffer drumsIn; drumsIn.swapWith(midi);
    // mapa bębnów MIDI -> GM (kolejność = priorytet przy powtórzeniach)
    const char* mapIds[] = {id::nutaStopy, id::nutaWerbla, id::nutaCross, id::nutaHihat, id::nutaHihatOtw, id::nutaRide, id::nutaTom1, id::nutaTom2};
    static constexpr int mapGM[] = {36, 38, 37, 42, 46, 51, 48, 45};
    int mapIn[8]; for (int i = 0; i < 8; ++i) mapIn[i] = int(apvts.getRawParameterValue(mapIds[i])->load());
    const int learning = int(apvts.getRawParameterValue(id::uczNute)->load());   // 0 = wył., 1..8 = który element mapy
    const bool passDrums = apvts.getRawParameterValue(id::przepuscBebny)->load() > 0.5f;
    if (passDrums) for (const auto m : drumsIn) midi.addEvent(m.getMessage(), m.samplePosition);
    const int drumCh = int(apvts.getRawParameterValue(id::kanalBebnow)->load());          // 0 = wszystkie
    const int role = int(apvts.getRawParameterValue(id::wyjscie)->load());               // 0 = cały zespół, 1..5 = jeden muzyk na kanale 1
    const int clockMode = int(apvts.getRawParameterValue(id::zegar)->load());            // 0 auto, 1 transport, 2 na żywo
    const bool followTempo = apvts.getRawParameterValue(id::tempoZBebnow)->load() > 0.5f;

    auto* ph = getPlayHead(); juce::Optional<juce::AudioPlayHead::PositionInfo> pos; if (ph) pos = ph->getPosition();
    const bool hostPlaying = pos && pos->getIsPlaying() && pos->getPpqPosition() && pos->getBpm();
    const double hostBpm = (pos && pos->getBpm() && *pos->getBpm() > 20.0) ? *pos->getBpm() : 100.0;
    const bool useHost = clockMode == 1 || (clockMode == 0 && hostPlaying);

    // uderzenia bębnów w tym bloku (filtr kanału)
    struct Hit { int off, note, vel; }; Hit hits[256]; int nh = 0;
    for (const auto m : drumsIn) {
        const auto msg = m.getMessage();
        if (msg.isNoteOn() && (drumCh == 0 || msg.getChannel() == drumCh) && nh < 256) {
            int note = msg.getNoteNumber();
            uiLastNote = note; uiLastCh = msg.getChannel();
            if (learning > 0) learnedNote = note;                                          // edytor wpisze ją w mapę
            bool mapped = false;
            for (int k = 0; k < 8; ++k) if (note == mapIn[k]) { note = mapGM[k]; mapped = true; break; }   // własna mapa (np. Trigger 2) -> GM
            if (!mapped && (note < 35 || note > 59)) continue;                            // nuta spoza mapy i spoza GM: pomijamy
            hits[nh++] = {m.samplePosition, note, msg.getVelocity()};
        }
    }
    {   // źródło bębnów: Auto = MIDI, a gdy MIDI nie ma od 2 s, to audio
        const int src = int(apvts.getRawParameterValue(id::zrodloBebnow)->load());
        clockSec += n / sr;
        if (nh > 0) { lastMidiHitSec = clockSec; uiMidiHits.fetch_add(nh); }
        const bool useAudio = src == 2 || (src == 0 && clockSec - lastMidiHitSec > 2.0);
        if (src == 2) nh = 0;
        if (useAudio) for (int i = 0; i < naHits && nh < 256; ++i) { hits[nh++] = {aHits[i].off, aHits[i].note, aHits[i].vel}; uiAudioHits.fetch_add(1); }
        std::sort(hits, hits + nh, [](const Hit& a, const Hit& b) { return a.off < b.off; });
    }

    double bpm, ppq0;
    if (useHost) {
        if (!hostPlaying) { if (wasPlaying) flush(midi, 0); wasPlaying = false; uiPlaying = 0; liveRunning = false; return; }
        if (liveRunning) { flush(midi, 0); liveRunning = false; wasPlaying = false; }
        bpm = *pos->getBpm(); ppq0 = *pos->getPpqPosition(); uiPlaying = 1;
    } else {
        // ZEGAR NA ŻYWO: start od pierwszego uderzenia (= „raz”), tempo z projektu, potem łapie tempo i fazę bębniarza
        if (!liveRunning) {
            if (nh == 0) { if (wasPlaying) flush(midi, 0); wasPlaying = false; uiPlaying = 0; return; }
            liveRunning = true; liveBpm = hostBpm; snareEven = 0; snareN = 0; livePpq = -(hits[0].off / sr) * liveBpm / 60.0; lastHitSec = -1; liveSec = 0; nOn = 0; silentSec = 0;
            wasPlaying = false;
        }
        bpm = liveBpm; ppq0 = livePpq; uiPlaying = 2;
    }
    const double ppq1 = ppq0 + n / sr * bpm / 60.0;
    if (!wasPlaying || (useHost && lastPpqEnd >= 0 && std::abs(ppq0 - lastPpqEnd) > 0.02)) {   // start, skok, pętla
        if (wasPlaying) flush(midi, 0);
        queue.clear(); lastPlannedBar = int(std::floor(ppq0 / 4.0)) - 1; dropBefore = ppq0;
        if (!useHost) { band.init(buildConfig()); band.setProgression(progBuf[0] ? progBuf : kPresets[0].prog); dropBefore = ppq0 - 0.01; }
    }
    wasPlaying = true; lastPpqEnd = ppq1;

    // 1. bębny -> analiza (perkusja zmieniona w MIDI = sygnał dla pianisty)
    double phaseAdj = 0;
    for (int i = 0; i < nh; ++i) {
        const double hp = ppq0 + hits[i].off / sr * bpm / 60.0;
        band.drumNoteOn(hp, hits[i].note, hits[i].vel); uiDrumHits.fetch_add(1);
        if (!useHost && followTempo) {   // PLL: tempo z odstępów stopa/werbel, faza z trafień w siatkę ósemek
            const double tSec = liveSec + hits[i].off / sr;
            const bool keyHit = hits[i].note == 35 || hits[i].note == 36 || hits[i].note == 38 || hits[i].note == 40 || hits[i].note == 37;
            if (keyHit && hits[i].vel >= 40) {
                if (nOn < 12) onsets[nOn++] = tSec; else { for (int k = 1; k < 12; ++k) onsets[k - 1] = onsets[k]; onsets[11] = tSec; }
                if (nOn >= 4 && (++tempoTick % 2) == 0) {   // okresowość stopy/werbla: najlepszy okres ćwierćnuty w ±30% tempa projektu
                    double best = liveBpm, bestScore = -1e9;
                    for (double cand = hostBpm * 0.7; cand <= hostBpm * 1.35; cand += 0.5) {
                        const double per = 60.0 / cand; double sc = 0;
                        for (int x = 0; x < nOn; ++x) for (int y = x + 1; y < nOn; ++y) { const double ioi = onsets[y] - onsets[x]; if (ioi < 3.0) sc += std::cos(6.283185307 * ioi / per); }
                        sc -= 0.002 * std::abs(cand - liveBpm);                       // bezwładność: bez skakania
                        if (sc > bestScore) { bestScore = sc; best = cand; }
                    }
                    liveBpm += 0.35 * (best - liveBpm);
                }
                const double g = std::round(hp), err = hp - g;                                  // stopa/werbel: błąd fazy względem ćwierćnuty
                if (std::abs(err) < 0.38) phaseAdj -= (std::abs(err) < 0.15 ? 0.15 : 0.08) * err;
                if (hits[i].note == 38 || hits[i].note == 40 || hits[i].note == 37) {           // werbel ma być na 2 i 4: pilnuje „raz”
                    const double q = std::round(hp); const int beat = ((int(q) % 4) + 4) % 4;
                    if (std::abs(hp - q) < 0.2) { snareEven = snareEven * 0.8 + (beat % 2 == 0 ? 0.2 : 0.0); ++snareN; }
                    if (snareN >= 6 && snareEven > 0.7) { phaseAdj += 1.0; snareEven = 0; snareN = 0; uiShifts.fetch_add(1); }   // przesunięty o ćwierćnutę
                    uiSnareOnBackbeat = float(1.0 - snareEven);
                }
            }
        }
        silentSec = 0;
    }
    if (!useHost) {
        liveSec += n / sr; silentSec += n / sr;
        if (silentSec > 2.0 * 4.0 * 60.0 / bpm) { flush(midi, n - 1); liveRunning = false; wasPlaying = false; uiPlaying = 0; return; }  // 2 takty ciszy = koniec utworu
    }

    // 2. planowanie: takt N+1 na 2. mierze taktu N
    const bool section = apvts.getRawParameterValue(id::zmianaSekcji)->load() > 0.5f;
    const bool sectionEdge = section && !lastSection; lastSection = section;
    const int barNow = int(std::floor(ppq0 / 4.0));
    while (lastPlannedBar < barNow + 1 && ppq1 >= (lastPlannedBar + 1) * 4.0 - 3.0) {
        ++lastPlannedBar; planned.clear();
        band.planBar(lastPlannedBar, bpm, planned, sectionEdge || section);
        for (int i = 0; i < planned.n; ++i) {
            auto e = planned.e[i];
            if (e.ppq < dropBefore - 1e-6) continue;   // po starcie w środku taktu nie sypiemy zaległych nut na raz
            if (role > 0) { if (e.ch != role - 1) continue; e.ch = 0; }   // tryb jednego muzyka: tylko jego partia, na kanale 1
            queue.add(e);
            const int src = planned.e[i].ch;
            if (e.type == jazz::EV_NOTE && src < 5 && !(e.flags & 16)) uiChannelHits[src].fetch_add(1);
        }
        uiBar = lastPlannedBar;
    }
    uiSwing = band.drums.swing8(); uiBpm = float(bpm); uiDensity = int(band.drums.density(barNow));

    // 3. wysyłka tego, co wypada w bloku
    queue.drain(ppq0, ppq1, bpm, sr, n, [&](int off, const jazz::TimedMsg& m) {
        if ((m.status & 0xF0) == 0xE0) midi.addEvent(juce::MidiMessage::pitchWheel((m.status & 0x0F) + 1, m.bend + 8192), off);
        else midi.addEvent(juce::MidiMessage(m.status, m.d1, m.d2), off);
    });
    if (!useHost) {
        livePpq = ppq1 + phaseAdj;
        if (phaseAdj > 0.5) {   // przesunięcie „raz” o ćwierćnutę: zamknij nuty i zaplanuj od nowa, bez wysypu zaległych nut
            flush(midi, n - 1); queue.clear(); lastPlannedBar = int(std::floor(livePpq / 4.0)) - 1; dropBefore = livePpq;
        }
    }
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
