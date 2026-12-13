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
    l.add(std::make_unique<APF>(P(id::ozdobniki), "Ozdobniki", juce::NormalisableRange<float>(0.f, 1.f), 0.5f, pct));
    l.add(std::make_unique<APF>(P(id::gestoscSaksu), juce::String(juce::CharPointer_UTF8("Gęstość prowadzącego")), juce::NormalisableRange<float>(0.f, 1.f), 0.45f, pct));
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
    {
        juce::StringArray fs{juce::String(juce::CharPointer_UTF8("Progresja z pola (jak dawniej)")), juce::String(juce::CharPointer_UTF8("Losowy standard przy każdym starcie"))};
        for (int i = 0; i < skj::kNumForms; ++i) fs.add(juce::String(juce::CharPointer_UTF8(skj::kForms[i].name)));
        l.add(std::make_unique<APC>(P(id::forma), "Forma", fs, 1));
    }
    l.add(std::make_unique<APF>(P(id::reakcja), "Reakcja na bębny", juce::NormalisableRange<float>(0.f, 1.f), 0.7f, juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; })));
    l.add(std::make_unique<APC>(P(id::akordy), juce::String(juce::CharPointer_UTF8("Akordy (kanał 1)")), juce::StringArray{juce::String(juce::CharPointer_UTF8("Rhodes: staccato akordy")), juce::String(juce::CharPointer_UTF8("Pady: długie akordy"))}, 0));
    l.add(std::make_unique<APC>(P(id::bezTematu), juce::String(juce::CharPointer_UTF8("Gdy nie wybrano tematu")), juce::StringArray{juce::String(juce::CharPointer_UTF8("Losowy temat Chopina")), juce::String(juce::CharPointer_UTF8("Fortepian improwizuje")), juce::String(juce::CharPointer_UTF8("Fortepian milczy"))}, 0));
    l.add(std::make_unique<APB>(P(id::tematGraj), juce::String(juce::CharPointer_UTF8("Graj temat z pliku")), true));
    l.add(std::make_unique<APF>(P(id::cytaty), juce::String(juce::CharPointer_UTF8("Cytaty tematu w solówkach")), juce::NormalisableRange<float>(0.f, 1.f), 0.45f, juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; })));
    l.add(std::make_unique<APB>(P(id::bpmProjektu), juce::String(juce::CharPointer_UTF8("BPM projektu (½ / 1 / 2×)")), true));
    l.add(std::make_unique<APC>(P(id::tempoTryb), "Tempo", juce::StringArray{juce::String(juce::CharPointer_UTF8("Auto: rozpoznaj ½ / 1 / 2×")), juce::String(juce::CharPointer_UTF8("Normalne ×1")), juce::String(juce::CharPointer_UTF8("Double time ×2")), juce::String(juce::CharPointer_UTF8("Half time ×½"))}, 0));
    l.add(std::make_unique<APB>(P(id::latencja), juce::String(juce::CharPointer_UTF8("Latencja (RTL)")), true));
    l.add(std::make_unique<APC>(P(id::interfejs), "Interfejs", juce::StringArray{"TNX (Dante)", "USB WING"}, 0));
    l.add(std::make_unique<APF>(P(id::wirtuozeria), "Wirtuozeria (biegniki, tryle)", juce::NormalisableRange<float>(0.f, 1.f), 0.3f, juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; })));
    l.add(std::make_unique<APC>(P(id::feel), "Feel", juce::StringArray{juce::String(juce::CharPointer_UTF8("Auto (z bębnów)")), juce::String(juce::CharPointer_UTF8("Swing jazzowy zawsze")), "Straight"}, 1));
    l.add(std::make_unique<APC>(P(id::prowadzi), "Prowadzi", juce::StringArray{juce::String(juce::CharPointer_UTF8("Fortepian (saks milczy)")), "Saksofon", juce::String(juce::CharPointer_UTF8("Saksofon + odpowiedzi fortepianu"))}, 0));
    l.add(std::make_unique<APB>(P(id::saksReaguje), juce::String(juce::CharPointer_UTF8("Prowadzący: krótkie zagrywki, czeka na bębny")), true));
    l.add(std::make_unique<APB>(P(id::losowyStart), juce::String(juce::CharPointer_UTF8("Inny start za każdym razem")), true));
    return l;
}

SekcjaJazzProcessor::SekcjaJazzProcessor()
    : AudioProcessor(BusesProperties().withInput(juce::String(juce::CharPointer_UTF8("Bębny audio")), juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SKJ", createLayout()) {
    progText = kPresets[0].prog;
    (void) skj::allForms();   // formy budowane tu, nie w wątku audio
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(p)) apvts.addParameterListener(r->getParameterID(), this);
}
SekcjaJazzProcessor::~SekcjaJazzProcessor() {
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(p)) apvts.removeParameterListener(r->getParameterID(), this);
}

jazz::BandConfig SekcjaJazzProcessor::buildConfig() const {
    auto v = [&](const char* s) { return apvts.getRawParameterValue(s)->load(); };
    jazz::BandConfig c;
    c.seed = uint32_t(v(id::wariacja));
    c.leadReactive = v(id::saksReaguje) > 0.5f; c.feel = uint8_t(int(v(id::feel))); c.virtuosity = v(id::wirtuozeria);
    c.ornaments = v(id::ozdobniki); c.leadDensity = v(id::gestoscSaksu);
    int bt = int(v(id::basTryb)); c.bassMode = bt == 0 ? uint8_t(jazz::BASS_AUTO) : uint8_t(bt == 1 ? jazz::BASS_GROOVE : bt == 2 ? jazz::BASS_TWO_FEEL : bt == 3 ? jazz::BASS_WALKING : jazz::BASS_PEDAL);
    c.comping = v(id::comping) > 0.5f; c.bass = v(id::bas) > 0.5f; c.lead = v(id::saks) > 0.5f; c.answer = v(id::odpowiedzi) > 0.5f; c.guitar = v(id::gitara) > 0.5f;
    c.pianoLeads = v(id::pianistaProwadzi) > 0.5f;
    c.compStaccato = int(v(id::akordy)) == 0;
    c.guitar = false;   // od 0.9 bez gitary
    c.chComp = 1; c.chBass = 2; c.chLead = 3; c.chAnswer = 4;
    {   // kto prowadzi: domyślnie fortepian (prawa ręka, kanał 4) zamiast saksu
        const int pr = 0; (void) v(id::prowadzi);   // od 0.9: zawsze fortepian, bez saksu
        if (pr == 0) { c.leadInst = jazz::I_PIANO; c.chLead = 4; c.answer = false; c.leadDensity = std::min(1.f, c.leadDensity * 1.15f); }
        else if (pr == 1) c.answer = false;
    }
    jazz::GuitarConfig& g = c.gtr;
    g.channel = 4; g.role = int(v(id::gitaraRola)) == 1 ? jazz::GTR_MUTED_GROOVE : jazz::GTR_FILLS;
    g.density = v(id::gitaraGestosc); g.space = v(id::miejscePiano); g.ornaments = c.ornaments * 0.8f;
    g.center = int(v(id::gitaraRejestr)); g.lowest = int(v(id::gitaraNajnizsza)); g.highest = std::max(g.center + 12, g.lowest + 24);
    g.ksOpen = int(v(id::ksOpen)); g.ksMute = int(v(id::ksMute)); g.ksSlideIn = int(v(id::ksSlideIn));
    g.ksSlideDown = int(v(id::ksSlideDown)); g.ksSlideUp = int(v(id::ksSlideUp));
    return c;
}

void SekcjaJazzProcessor::prepareToPlay(double sampleRate, int maxBlock) {
    sr = sampleRate; blockSize = std::max(16, maxBlock); audioDrums.prepare(sampleRate); configDirty = true; progDirty = true; queue.clear(); lastPlannedBar = -1000; lastPpqEnd = -1; wasPlaying = false;
}

// RTL wg tabeli Grzegorza (48 kHz): Reported = 2 × bufor + stała (TNX 56, USB 176), + ping 64 próbki
double SekcjaJazzProcessor::rtlSeconds() const {
    const bool usb = int(apvts.getRawParameterValue(id::interfejs)->load()) == 1;
    const double k = sr / 48000.0;
    const double samples = 2.0 * blockSize + (usb ? 176.0 : 56.0) * k + 64.0 * k + double(getLatencySamples());
    return samples / sr;
}

// najlepsze tempo z okresowości stopy/werbla. Z BPM projektu: tylko ½ / 1 / 2 × projekt (±3%), remis -> wolniejsze (half time)
double SekcjaJazzProcessor::bestTempo(double hostBpm, double centreBpm, int mode, double* multOut) const {
    const double mults[3] = {0.5, 1.0, 2.0}; double bestC[3] = {0, 0, 0}, bestS[3] = {-1e9, -1e9, -1e9}; int pairs = 0;
    for (int x = 0; x < nOn; ++x) for (int y = x + 1; y < nOn; ++y) if (onsets[y] - onsets[x] < 3.0) ++pairs;
    for (int mi = 0; mi < 3; ++mi) {
        const double m = mults[mi];
        for (double cand = hostBpm * m * 0.97; cand <= hostBpm * m * 1.03; cand += 0.25) {
            const double per = 60.0 / cand; double sc = 0;
            for (int x = 0; x < nOn; ++x) for (int y = x + 1; y < nOn; ++y) { const double ioi = onsets[y] - onsets[x]; if (ioi < 3.0) sc += std::cos(6.283185307 * ioi / per); }
            sc -= 0.002 * std::abs(cand / m - centreBpm / curMult);
            if (sc > bestS[mi]) { bestS[mi] = sc; bestC[mi] = cand; }
        }
    }
    // ×2 tylko gdy siatka ósemek projektu jest naprawdę wypełniona; ×½ gdy tłumaczy uderzenia tak samo dobrze jak ×1 (nic na 2 i 4)
    int pick = 1;
    if (mode == 2) pick = 2; else if (mode == 3) pick = 0;
    else if (mode == 0) {
        if (bestS[2] > bestS[1] + 0.5 * pairs) pick = 2;
        else if (bestS[0] >= bestS[1] - 0.08 * pairs) pick = 0;
    }
    if (multOut) *multOut = mults[pick];
    return bestC[pick];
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
    lastPpqEnd = -1; padHoldUntil = -1e9; padHasPrev = false;
}

void SekcjaJazzProcessor::applyProgression() {
    const int sel = int(apvts.getRawParameterValue(id::forma)->load());
    if (sel >= 2) formIdx = std::min(sel - 2, skj::kNumForms - 1);
    else if (sel == 1 && lastFormaSel != 1) formIdx = songRng.range(0, skj::kNumForms - 1);
    lastFormaSel = sel;
    const char* p = sel == 0 ? (progBuf[0] ? progBuf : kPresets[0].prog) : skj::allForms()[size_t(formIdx)].chords.c_str();
    if (!band.setProgression(p)) band.setProgression(kPresets[0].prog);
    uiProgBars = band.prog.n;
    uiForm = sel == 0 ? -1 : formIdx;
}

// nowy utwór: inne ziarno, (losowa) forma, inne wejście saksu. Wołane przy starcie transportu i przy pierwszym uderzeniu na żywo.
void SekcjaJazzProcessor::startSong(double ppqStart) {
    const bool vary = apvts.getRawParameterValue(id::losowyStart)->load() > 0.5f;
    const uint32_t base = uint32_t(apvts.getRawParameterValue(id::wariacja)->load());
    ++songCount;
    songRng = jazz::Rng(vary ? (base * 2654435761u) ^ (juce::Time::getMillisecondCounter() * 40503u) ^ uint32_t(songCount * 977) : base * 7919u + 1);
    auto c = buildConfig(); c.seed = vary ? songRng.next() % 100000u + 1 : base;
    band.init(c);
    if (int(apvts.getRawParameterValue(id::forma)->load()) == 1 && vary) lastFormaSel = -1;   // losuj standard od nowa
    applyProgression();
    if (!userTheme.load() && int(apvts.getRawParameterValue(id::bezTematu)->load()) == 0 && apvts.getRawParameterValue(id::tematGraj)->load() > 0.5f) {
        // bez wybranego tematu: losowy temat Chopina razem z jego akordami (melodia i sekcja grają tę samą formę)
        const int i = songRng.range(0, skj::kNumBuiltinThemes - 1); const auto& b = skj::kBuiltinThemes[i];
        theme.loadNotes(b.name, b.notes, b.count, b.bars, true); themeAuto = true; uiAutoTheme = i;
        band.setProgression(b.prog); uiProgBars = band.prog.n; uiForm = -1;
    } else if (themeAuto.load() && !userTheme.load()) { theme.clear(); themeAuto = false; uiAutoTheme = -1; }
    // wejście saksu: od razu, po 2 / 4 taktach (intro fortepianu) albo z przedtaktem
    const double bar0 = std::floor(ppqStart / 4.0) * 4.0; songStartBar = int(bar0 / 4.0); quoteUntil = -1e9; codaEnd = -1; padHoldUntil = -1e9; padHasPrev = false; lastCuePpq = -1e9;
    static constexpr double starts[] = {0.5, 8.0 - 0.5, 16.0 - 0.5, 16.5, 2.0, 32.0 - 0.5};
    const int k = vary ? songRng.range(0, 5) : 0;
    band.leadStartAt(bar0 + starts[k]);
    chorusMode = 0; lastChorusIdx = -1; forceSwap = false; tomBar = -1000; tomCount = 0; fillBarPpq = -1e9;
    lastStabPpq = lastBassHitPpq = -1e9; snareAvg = kickAvg = 80.f; snareSeen = kickSeen = 0;
    uiChorus = 0; uiChorusMode = 0;
}

// na początku każdego chorusa (i każdej sekcji formy): kto prowadzi, jak gęsto
void SekcjaJazzProcessor::planChorus(int bar) {
    const int n = std::max(1, band.prog.n);
    const int pos = ((bar % n) + n) % n, chorus = bar >= 0 ? bar / n : 0;
    const auto& forms = skj::allForms();
    const bool fromForm = uiForm.load() >= 0;
    char sec = fromForm && pos < int(forms[size_t(formIdx)].label.size()) ? forms[size_t(formIdx)].label[size_t(pos)] : 'A';
    uiSection = sec;
    const float baseD = apvts.getRawParameterValue(id::gestoscSaksu)->load();
    if (pos == 0 && chorus != lastChorusIdx) {
        lastChorusIdx = chorus; uiChorus = chorus + 1;
        if (chorus > 0) {
            // 0 temat, 1 solo saksu, 2 chorus fortepianu/gitary (saks odpoczywa), 3 wymiana (saks rzadko, odpowiedzi gęsto)
            int m; do { const float u = songRng.uni(); m = u < 0.40f ? 1 : u < 0.68f ? 2 : u < 0.86f ? 3 : 0; } while ((m == chorusMode && (forceSwap || songRng.chance(0.6f))) || (m == 2 && chorusMode == 2));
            chorusMode = m; forceSwap = false;
        }
        const double end = (bar + n) * 4.0;
        switch (chorusMode) {
            case 0: band.setLeadDensity(baseD * 0.8f); break;
            case 1: band.setLeadDensity(std::min(1.f, baseD * 1.4f)); break;
            case 2: band.setLeadDensity(baseD); band.leadRestUntil(end - 1.5); break;   // wraca z przedtaktem na następny chorus
            default: band.setLeadDensity(baseD * 0.5f); break;
        }
        uiChorusMode = chorusMode;
    } else if (pos > 0 && fromForm && forms[size_t(formIdx)].label[size_t(pos - 1)] != sec && songRng.chance(0.5f)) {
        // nowa sekcja formy (np. A -> B, bridge): zespół zaznacza ją razem na „raz”
        jazz::Voicing v = jazz::chooseVoicing(band.prog.bar(bar).a, nullptr);   // antycypacja nowej sekcji na „i” po 4
        for (int i = 0; i < v.count; ++i) inject({bar * 4.0 - 0.5, 0.9, jazz::EV_NOTE, 0, uint8_t(v.n[i]), 92, 0, jazz::I_RHODES, 4});
    }
}

// TEMAT: chorus tematu = fortepian gra melodię z pliku po swojemu (swing, antycypacje, przednutki, tryle, oktawy, obiegnięcia);
// solówki = co jakiś czas cytat 2 taktów tematu z tego samego miejsca formy, potem dalej improwizacja
juce::String SekcjaJazzProcessor::useBuiltinTheme(int i) {   // wątek okna albo odtwarzanie stanu
    if (i < 0 || i >= skj::kNumBuiltinThemes) return {};
    const auto& b = skj::kBuiltinThemes[i];
    builtinTheme = i; userTheme = true; themeAuto = false;
    if (auto* f = apvts.getParameter(id::forma)) f->setValueNotifyingHost(0.f);   // akordy tematu, nie losowy standard
    setProgressionText(juce::String(juce::CharPointer_UTF8(b.prog)));
    return theme.loadNotes(b.name, b.notes, b.count, b.bars);
}

// bębny skończyły w trakcie tematu: fortepian sam dogrywa bieżącą frazę tematu (1:1, do najbliższego oddechu), na koniec trzyma ostatnią nutę z basem
static double inBeatOf(double t) { return t - std::floor(t); }
void SekcjaJazzProcessor::startCoda(double now) {
    codaEnd = -1;
    if (!theme.has() || apvts.getRawParameterValue(id::tematGraj)->load() < 0.5f) return;
    const int st = uiThemeState.load(); if (st != 1 && st != 2) return;
    const auto& T = theme.get();
    const int n = std::max(1, band.prog.n), bar = int(std::floor(now / 4.0)), pos = ((bar % n) + n) % n;
    const int tb = T.bars == n ? pos : (((bar - songStartBar) % T.bars) + T.bars) % T.bars;
    const double tt = tb * 4.0 + (now - bar * 4.0), base = now - tt;
    int i = 0; while (i < T.count && T.n[i].t < tt - 0.02) ++i;
    if (i >= T.count || T.n[i].t - tt > 2.0) return;   // fraza właśnie się skończyła: nie ma czego dogrywać
    const double r8 = band.feelR8(); const int ch = band.leadChannel();
    int last = i;
    for (int j = i + 1; j < T.count; ++j) { if (T.n[j].t - tt > 8.0 || T.n[j].t - (T.n[j - 1].t + T.n[j - 1].len) >= 1.5) break; last = j; }
    for (int j = i; j <= last; ++j) {
        const auto& x = T.n[j]; const double f = x.t - std::floor(x.t);
        double at = base + (std::abs(f - 0.5) < 0.06 ? std::floor(x.t) + r8 : x.t);
        const double slow = 1.0 + 0.12 * (x.t - tt) / 8.0;   // lekkie ritardando
        at = now + (at - now) * slow;
        const int p = std::clamp(x.p + T.shift, 48, 96), vel = std::clamp(int(x.vel * 0.5f + 34 + (p - 72) * 0.5f) - (j - i), 42, 100);
        const double len = j == last ? std::max(2.5, x.len * 1.5) : x.len * slow;
        queue.add({at, len, jazz::EV_NOTE, uint8_t(ch), uint8_t(p), uint8_t(vel), 0, jazz::I_PIANO, 0});
        if (j == last) {   // ostatnia nuta: pod nią prymy akordu nisko, jak zamknięcie ballady
            const auto& c = jazz::chordAt(band.prog.bar(int(std::floor(at / 4.0))), at - 4.0 * std::floor(at / 4.0));
            int root = 36 + c.root; while (root < 40) root += 12;
            queue.add({at, len, jazz::EV_NOTE, uint8_t(ch), uint8_t(root), uint8_t(vel - 12), 0, jazz::I_PIANO, 16});
            queue.add({at, len, jazz::EV_NOTE, uint8_t(ch), uint8_t(root + 12), uint8_t(vel - 18), 0, jazz::I_PIANO, 16});
            codaEnd = at + len + 0.3;
        }
    }
    uiThemeState = 4;
}

// PADY: zamiast kompingu długie akordy na każdą zmianę harmonii, płynne prowadzenie głosów, cicho i równo
void SekcjaJazzProcessor::padBar(int bar) {
    if (int(apvts.getRawParameterValue(id::akordy)->load()) != 1) { padHasPrev = false; return; }
    const double b0 = bar * 4.0;
    int k = 0; for (int i = 0; i < planned.n; ++i) if (!(planned.e[i].ch == 0 && planned.e[i].ppq >= b0 - 0.6)) planned.e[k++] = planned.e[i];
    planned.n = k;
    if (role > 0 && role != 1) return;
    const auto& bc = band.prog.bar(bar);
    const int segs = bc.split ? 2 : 1;
    for (int s = 0; s < segs; ++s) {
        const auto& ch = s == 0 ? bc.a : bc.b;
        const double at = b0 + s * 2.0;
        if (at < padHoldUntil - 0.01) continue;   // akord trzymany z poprzedniego taktu
        double len = segs == 2 ? 2.0 : 4.0;
        {   // ten sam akord dalej: trzymaj (do 2 taktów), bez nowego ataku
            const auto& nb = band.prog.bar(bar + 1);
            if (s == segs - 1 && nb.a.root == ch.root && nb.a.q == ch.q) len += nb.split ? 2.0 : 4.0;
        }
        padHoldUntil = at + len;
        jazz::Voicing v = jazz::chooseVoicing(ch, padHasPrev ? &padPrev : nullptr, 48, 60, 70);
        padPrev = v; padHasPrev = true;
        len -= 0.04;
        const int vel = 52 + songRng.range(0, 8);
        for (int i = 0; i < v.count; ++i) planned.note(at + i * 0.012, len - i * 0.012, v.n[i], vel - (i == v.count - 1 ? 0 : 4), 0, jazz::I_RHODES, 0);
    }
}

void SekcjaJazzProcessor::planTheme(int bar) {
    if (!theme.has() || apvts.getRawParameterValue(id::tematGraj)->load() < 0.5f) {
        uiThemeState = 0; band.unlockLeadMotif();
        if (int(apvts.getRawParameterValue(id::bezTematu)->load()) == 2) {   // bez tematu fortepian milczy
            const int lc = band.leadChannel(); int k = 0; for (int i = 0; i < planned.n; ++i) if (planned.e[i].ch != lc) planned.e[k++] = planned.e[i]; planned.n = k;
        }
        return;
    }
    const auto& T = theme.get();
    const int n = std::max(1, band.prog.n);
    const int pos = ((bar % n) + n) % n;
    const int tb = T.bars == n ? pos : (((bar - songStartBar) % T.bars) + T.bars) % T.bars;
    const float ozd = apvts.getRawParameterValue(id::ozdobniki)->load(), virt = apvts.getRawParameterValue(id::wirtuozeria)->load();
    const double r8 = band.feelR8(); const int ch = band.leadChannel();
    const double barStart = bar * 4.0;
    auto swingT = [&](double t) { const double b = std::floor(t), f = t - b; return std::abs(f - 0.5) < 0.06 ? b + r8 : (std::abs(f - 0.75) < 0.04 ? b + r8 + (1 - r8) * 0.5 : t); };
    auto emit = [&](double at, double len, int p, int vel, int flags) {
        while (p > 96) p -= 12; while (p < 48) p += 12;
        planned.note(at, len, p, vel, ch, jazz::I_PIANO, flags); uiThemeNotes.fetch_add(1);
    };
    auto stripLead = [&]() {   // improwizacja tego taktu ustępuje tematowi
        int k = 0; for (int i = 0; i < planned.n; ++i) if (!(planned.e[i].ch == ch && planned.e[i].ppq >= barStart - 0.6)) planned.e[k++] = planned.e[i];
        planned.n = k; queue.dropFrom(ch, barStart - 0.6);
    };
    auto playBars = [&](int fromTb, int nb, double offset, bool paraphrase) {
        const int i0 = T.firstIn(fromTb), i1 = T.firstIn(fromTb + nb);
        const bool literal = themeLiteral;   // 1:1 (tylko swing i dynamika) dla całej frazy 4-taktowej
        const float o = literal ? 0.f : ozd * 0.7f, vv = literal ? 0.f : virt * 0.7f;   // ozdobniki nie mogą zasłonić melodii
        for (int i = i0; i < i1 && i < T.count; ++i) {
            const auto& x = T.n[i];
            double at = barStart + offset + (x.t - fromTb * 4.0), len = x.len;
            const int p = x.p + T.shift;
            int vel = std::clamp(int(x.vel * 0.55f + 38 + (p - 72) * 0.6f), 50, 112);
            if (paraphrase && !literal && len < 0.3 && inBeatOf(x.t) > 0.1 && songRng.chance(0.12f)) continue;   // parafraza: najwyżej pojedyncze krótkie nuty przejściowe
            at = barStart + offset + (swingT(x.t) - fromTb * 4.0);
            const double inBeat = x.t - std::floor(x.t);
            if (inBeat < 0.02 && len >= 1.0 && songRng.chance((paraphrase ? 0.25f : 0.15f) * (0.2f + o))) { at -= (1.0 - r8); len += (1.0 - r8); vel += 6; }   // antycypacja o ósemkę
            const double next = i + 1 < T.count ? barStart + offset + (T.n[i + 1].t - fromTb * 4.0) : at + len + 4;
            if (len >= 1.0 && songRng.chance(0.3f * o)) emit(at - 0.11, 0.1, p + (songRng.chance(0.5f) ? -1 : 2), vel - 18, 1);   // przednutka
            if (len >= 2.0 && songRng.chance(0.3f * vv)) {   // tryl: 32-ki z górną sąsiadką, potem nuta trzymana
                const int up = (i + 1 < T.count && T.n[i + 1].p + T.shift == p + 1) ? 1 : 2;
                const int k = 4 + 2 * songRng.range(0, 2);
                for (int j = 0; j < k; ++j) emit(at + j * 0.125, 0.11, j % 2 ? p + up : p, vel - (j % 2 ? 10 : 4), 1);
                emit(at + k * 0.125, std::max(0.2, len - k * 0.125), p, vel - 6, 0);
            } else emit(at, len, p, vel, 0);
            if (len >= 1.0 && songRng.chance(0.35f * (literal ? 0.f : virt))) emit(at, len, p - 12, vel - 14, 16);   // oktawa w dół (Petrucciani)
            const double gap = next - (at + len);
            if (gap >= 2.0 && i + 1 < T.count && songRng.chance(0.3f * (0.15f + vv))) {   // obiegnięcie następnej nuty: z góry, z dołu, cel
                const int tgt = T.n[i + 1].p + T.shift;
                const int pat[3] = {tgt + 2, tgt - 1, tgt + 1};
                const int k = 2 + songRng.range(0, 1);
                for (int j = 0; j < k; ++j) emit(next - (k - j) * (1.0 - r8 > 0.3 ? 0.5 : 0.25) + (j % 2 ? r8 - 0.5 : 0), 0.3, pat[j], vel - 12, 1);
            }
        }
    };
    if (pos % 4 == 0 || tb % 4 == 0) themeLiteral = songRng.chance(0.4f);   // co 4 takty: czasem 1:1
    auto duckComp = [&]() {   // Rhodes pod melodią: ciszej i poniżej najniższej nuty tematu w tym takcie
        int low = 127; for (int i = T.firstIn(tb); i < T.firstIn(tb + 1) && i < T.count; ++i) low = std::min(low, T.n[i].p + T.shift);
        if (low == 127) return;
        for (int i = 0; i < planned.n; ++i) { auto& e = planned.e[i]; if (e.type != jazz::EV_NOTE || e.ch != 0 || e.ppq < barStart - 0.6) continue;
            e.data2 = uint8_t(std::max(20, int(e.data2) - 14)); while (e.data1 > low - 3 && e.data1 >= 52) e.data1 = uint8_t(e.data1 - 12); }
    };
    if (chorusMode == 0) {   // chorus tematu
        band.leadRestUntil(barStart + 4.0 + 0.5); stripLead();
        uiThemeState = 1; uiThemeBar = tb + 1;
        playBars(tb, 1, 0.0, false); duckComp();
        return;
    }
    if (barStart < quoteUntil) { uiThemeState = 2; uiThemeBar = tb + 1; int k = 0; for (int i = 0; i < planned.n; ++i) if (!(planned.e[i].ch == ch && planned.e[i].ppq < quoteUntil)) planned.e[k++] = planned.e[i]; planned.n = k; return; }
    uiThemeState = 3; uiThemeBar = tb + 1;
    if (tb % 4 == 0 || pos % 4 == 0) {   // improwizacja rozwija motyw tematu z tego miejsca formy (rytm + interwały)
        const int i0 = T.firstIn(tb); double d[5]; int8_t iv[5]; int k = 0;
        for (int i = i0; i < T.count && k < 5 && T.n[i].t < (tb + 2) * 4.0f; ++i, ++k) {
            d[k] = std::clamp(double(i + 1 < T.count ? T.n[i + 1].t - T.n[i].t : T.n[i].len), 0.25, 2.0);
            iv[k] = int8_t(k == 0 ? 0 : std::clamp(T.n[i].p - T.n[i - 1].p, -9, 9));
        }
        if (k >= 2) band.seedLeadMotif(d, iv, k);
    }
    const float q = apvts.getRawParameterValue(id::cytaty)->load();
    if (chorusMode == 2 || tb + 2 > T.bars || T.firstIn(tb) == T.firstIn(tb + 2)) return;
    if ((pos % 4 == 0 || (pos > 0 && skj::allForms()[size_t(formIdx)].label.size() > size_t(pos) && skj::allForms()[size_t(formIdx)].label[size_t(pos)] != skj::allForms()[size_t(formIdx)].label[size_t(pos - 1)]))
        && songRng.chance(q * 0.7f)) {
        const double off = songRng.chance(0.35f) ? 1.0 : 0.0;   // czasem przesunięty o ćwierćnutę
        quoteUntil = barStart + 8.0 + off;
        band.leadRestUntil(quoteUntil + 0.5);
        stripLead(); themeLiteral = songRng.chance(0.4f);
        playBars(tb, 2, off, true); duckComp();
        uiThemeState = 2; uiThemeQuotes.fetch_add(1);
    }
}

void SekcjaJazzProcessor::cueSax(double at, float energy, double bpm, bool force) {
    if (!theme.has() && int(apvts.getRawParameterValue(id::bezTematu)->load()) == 2) return;
    if (apvts.getRawParameterValue(id::saksReaguje)->load() < 0.5f || chorusMode == 2 || uiThemeState.load() == 1 || at < quoteUntil) return;   // temat i cytat mają pierwszeństwo
    if (!force && at - lastCuePpq < 8.0) return;   // najwyżej jedna odpowiedź na 2 takty: fraza ma się wybrzmieć
    cueBuf.clear();
    if (force) queue.dropFrom(band.leadChannel(), at - 0.01);   // przejście bębnów ma pierwszeństwo: prowadzący przerywa i wchodzi na „raz”
    if (!band.cueLead(at, energy, bpm, cueBuf, force)) return;
    for (int i = 0; i < cueBuf.n; ++i) { auto e = cueBuf.e[i]; if (role > 0) { if (e.ch != role - 1) continue; e.ch = 0; } queue.add(e); }
    uiCues.fetch_add(1); lastCuePpq = at;
}

void SekcjaJazzProcessor::inject(jazz::Event e) {
    if (e.ch == 0 && int(apvts.getRawParameterValue(id::akordy)->load()) == 1) { uiStabs.fetch_add(1); return; }   // pady nie robią stabów: trzymają akord
    if (role > 0) { if (e.ch != role - 1) return; e.ch = 0; }
    queue.add(e);
    uiStabs.fetch_add(1);
}

// reakcje na pojedyncze uderzenia, od razu (nie czekając na następny takt): akcent werbla = akord fortepianu,
// akcent / „bomba” stopy = bas, przejście na tomach = cały zespół uderza na „raz” następnego taktu i zmienia solistę
void SekcjaJazzProcessor::reactToHit(double hp, int note, int vel) {
    const float r = apvts.getRawParameterValue(id::reakcja)->load();
    if (r <= 0.01f) return;
    const int bar = int(std::floor(hp / 4.0)); const double beat = hp - bar * 4.0;
    const jazz::Chord& ch = jazz::chordAt(band.prog.bar(bar), beat);
    const double offFrac = beat - std::floor(beat); const bool offbeat = offFrac > 0.3 && offFrac < 0.85;
    const double at = hp + 0.02;
    if (note == 38 || note == 40) {
        const bool accent = snareSeen > 4 && vel > snareAvg + 16.f;
        snareAvg += 0.12f * (float(vel) - snareAvg); ++snareSeen;
        if ((accent || (offbeat && vel > snareAvg - 6.f)) && hp - lastStabPpq > 0.75 && songRng.chance(0.4f + 0.6f * r)) {
            lastStabPpq = hp;
            jazz::Voicing v = jazz::chooseVoicing(ch, nullptr);
            const uint8_t vv = uint8_t(std::clamp(vel - 8, 60, 118));
            for (int i = 0; i < v.count; ++i) inject({at, offbeat ? 0.22 : 0.4, jazz::EV_NOTE, 0, uint8_t(v.n[i]), vv, 0, jazz::I_RHODES, 4});
            if (songRng.chance(0.1f + 0.25f * r)) cueSax(std::ceil((hp + 0.3) * 2.0) / 2.0, float(vel) / 127.f, curBpm);   // saks odpowiada werblowi
        }
    } else if (note == 35 || note == 36) {
        const bool accent = kickSeen > 4 && vel > kickAvg + 16.f;
        kickAvg += 0.12f * (float(vel) - kickAvg); ++kickSeen;
        if ((accent || offbeat) && hp - lastBassHitPpq > 0.45 && songRng.chance(0.45f + 0.55f * r)) {   // stopa poza miarą = bas razem z nią
            lastBassHitPpq = hp;
            const int root = (ch.bass >= 0 ? ch.bass : ch.root);
            inject({at, 0.45, jazz::EV_NOTE, 1, uint8_t(28 + (root + 12 - 4) % 12), uint8_t(std::clamp(vel, 70, 120)), 0, jazz::I_BAS, 4});
            if (offbeat && songRng.chance(0.1f * r)) cueSax(std::ceil((hp + 0.3) * 2.0) / 2.0, 0.5f, curBpm);
        }
    } else if (note == 48 || note == 45 || note == 41 || note == 43 || note == 47 || note == 50) {
        if (bar != tomBar) { tomBar = bar; tomCount = 0; }
        if (beat >= 2.0) ++tomCount;
        if (tomCount == 2 && fillBarPpq < (bar + 1) * 4.0 - 0.1) {   // przejście: wszyscy na „raz”, potem nowa rola
            fillBarPpq = (bar + 1) * 4.0; uiFills.fetch_add(1);
            const jazz::Chord& nc = band.prog.bar(bar + 1).a;
            jazz::Voicing v = jazz::chooseVoicing(nc, nullptr);
            const uint8_t vv = uint8_t(std::clamp(int(70 + 45 * r), 60, 118));
            for (int i = 0; i < v.count; ++i) inject({fillBarPpq, 0.6, jazz::EV_NOTE, 0, uint8_t(v.n[i]), vv, 0, jazz::I_RHODES, 4});
            inject({fillBarPpq, 0.8, jazz::EV_NOTE, 1, uint8_t(28 + (nc.root + 12 - 4) % 12), uint8_t(vv + 5), 0, jazz::I_BAS, 4});
            // przejście: prowadzący wchodzi na „raz” (zwykle), czasem przejście oddaje chorus fortepianowi z gitarą
            if (chorusMode != 2 && songRng.chance(0.25f)) {
                band.leadRestUntil(fillBarPpq + 4.0 * songRng.range(4, 8) - 0.5); queue.dropFrom(band.leadChannel(), fillBarPpq - 0.01);
                chorusMode = 2; uiChorusMode = chorusMode; forceSwap = true;
            } else {
                if (chorusMode == 2) { chorusMode = 1; band.setLeadDensity(std::min(1.f, band.baseLeadDensity() * 1.4f)); uiChorusMode = chorusMode; forceSwap = true; }
                if (songRng.chance(0.4f + 0.3f * r)) cueSax(fillBarPpq + (songRng.chance(0.3f) ? 0.5 : 0.0), 0.85f, curBpm, true);
            }
        }
    }
}

void SekcjaJazzProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd;
    const int n = audio.getNumSamples(); uiLatMs = float(rtlSeconds() * 1000.0);   // RTL widoczny też bez grania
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
        if (l.isLocked()) { progText.copyToUTF8(progBuf, sizeof(progBuf)); progDirty = false; applyProgression(); }
    }
    if (configDirty.exchange(false)) {   // zmiana gałek strukturalnych: nowy zespół (perkusję słucha od nowa)
        band.init(buildConfig());
        applyProgression();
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
    role = int(apvts.getRawParameterValue(id::wyjscie)->load());               // 0 = cały zespół, 1..5 = jeden muzyk na kanale 1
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
        if (!hostPlaying) { if (wasPlaying) flush(midi, 0); wasPlaying = false; uiPlaying = 0; liveRunning = false; hostArmed = false; return; }
        if (liveRunning) { flush(midi, 0); liveRunning = false; wasPlaying = false; }
        if (clockMode == 0) {   // Auto + Play: siatka z transportu, ale zespół czeka na bębny i milknie, gdy bębny milkną
            if (nh > 0) { hostIdleSec = 0; hostArmed = true; } else hostIdleSec += n / sr;
            if (hostArmed && hostIdleSec > 4.0 * 60.0 / std::max(30.0, *pos->getBpm()) && !(codaEnd > *pos->getPpqPosition() * curMult)) { hostArmed = false; if (wasPlaying) flush(midi, 0); wasPlaying = false; }
            if (!hostArmed) { uiPlaying = 0; return; }
        }
        {   // double / half time na transporcie: zespół liczy w ×2 albo ×½ siatki projektu
            const int tm = int(apvts.getRawParameterValue(id::tempoTryb)->load());
            if (tm == 1) curMult = 1.0; else if (tm == 2) curMult = 2.0; else if (tm == 3) curMult = 0.5;
        }
        bpm = *pos->getBpm() * curMult; ppq0 = *pos->getPpqPosition() * curMult; uiPlaying = 1;
    } else {
        // ZEGAR NA ŻYWO: start od pierwszego uderzenia (= „raz”), tempo z projektu, potem łapie tempo i fazę bębniarza
        if (!liveRunning) {
            if (nh == 0) { if (wasPlaying) flush(midi, 0); wasPlaying = false; uiPlaying = 0; return; }
            { const int tm = int(apvts.getRawParameterValue(id::tempoTryb)->load()); curMult = tm == 2 ? 2.0 : tm == 3 ? 0.5 : 1.0; }
            liveRunning = true; liveBpm = hostBpm * curMult; snareEven = 0; snareN = 0; livePpq = -(hits[0].off / sr) * liveBpm / 60.0; lastHitSec = -1; liveSec = 0; nOn = 0; silentSec = 0;
            wasPlaying = false;
        }
        bpm = liveBpm; ppq0 = livePpq; uiPlaying = 2;
    }
    const double ppq1 = ppq0 + n / sr * bpm / 60.0; curBpm = bpm;
    if (!wasPlaying || (useHost && lastPpqEnd >= 0 && std::abs(ppq0 - lastPpqEnd) > 0.02)) {   // start, skok, pętla
        if (wasPlaying) flush(midi, 0);
        queue.clear(); lastPlannedBar = int(std::floor(ppq0 / 4.0)) - 1; dropBefore = ppq0;
        if (!wasPlaying) startSong(ppq0);
        if (!useHost) dropBefore = ppq0 - 0.01;
    }
    wasPlaying = true; lastPpqEnd = ppq1;

    // 1. bębny -> analiza (perkusja zmieniona w MIDI = sygnał dla pianisty)
    double phaseAdj = 0;
    for (int i = 0; i < nh; ++i) {
        const double hp = ppq0 + hits[i].off / sr * bpm / 60.0;
        band.drumNoteOn(hp, hits[i].note, hits[i].vel); uiDrumHits.fetch_add(1);
        if (lastPlannedBar >= int(std::floor(hp / 4.0))) reactToHit(hp, hits[i].note, hits[i].vel);
        {
            const double tSec = clockSec - n / sr + hits[i].off / sr;
            const bool keyHit = hits[i].note == 35 || hits[i].note == 36 || hits[i].note == 38 || hits[i].note == 40 || hits[i].note == 37;
            const bool useProj = apvts.getRawParameterValue(id::bpmProjektu)->load() > 0.5f;
            const int tm = int(apvts.getRawParameterValue(id::tempoTryb)->load());
            if (keyHit && hits[i].vel >= 40) {
                if (nOn < 12) onsets[nOn++] = tSec; else { for (int k = 1; k < 12; ++k) onsets[k - 1] = onsets[k]; onsets[11] = tSec; }
                if (nOn >= 6 && (++tempoTick % 2) == 0 && (useHost ? (tm == 0 && useProj) : followTempo)) {
                    double m = curMult, best;
                    if (useHost || useProj) best = bestTempo(hostBpm, useHost ? hostBpm * curMult : liveBpm, useHost ? 0 : tm, &m);
                    else {   // swobodnie: ±30% projektu (jak dawniej)
                        best = liveBpm; double bestScore = -1e9;
                        for (double cand = hostBpm * 0.7; cand <= hostBpm * 1.35; cand += 0.5) {
                            const double per = 60.0 / cand; double sc = 0;
                            for (int x = 0; x < nOn; ++x) for (int y = x + 1; y < nOn; ++y) { const double ioi = onsets[y] - onsets[x]; if (ioi < 3.0) sc += std::cos(6.283185307 * ioi / per); }
                            sc -= 0.002 * std::abs(cand - liveBpm);
                            if (sc > bestScore) { bestScore = sc; best = cand; }
                        }
                    }
                    if (m != curMult) {   // zmiana na double / half time: 3 zgodne głosy, potem przeskok
                        if (m == multCand) ++multVotes; else { multCand = m; multVotes = 1; }
                        if (multVotes >= 3) { curMult = m; multVotes = 0; if (!useHost) { liveBpm = best; tempoJump = true; } }
                    } else { multVotes = 0; if (!useHost) liveBpm += 0.35 * (best - liveBpm); }
                }
            }
        }
        if (!useHost && followTempo) {
            const bool keyHit = hits[i].note == 35 || hits[i].note == 36 || hits[i].note == 38 || hits[i].note == 40 || hits[i].note == 37;
            if (keyHit && hits[i].vel >= 40) {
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
        if (silentSec > 4.0 * 60.0 / bpm && !(codaEnd > ppq0)) { flush(midi, n - 1); liveRunning = false; wasPlaying = false; uiPlaying = 0; return; }  // takt ciszy = koniec utworu, zespół milknie z bębnami
    }

    // 2. planowanie: takt N+1 na 4. mierze taktu N (bębny z bieżącego taktu już słyszane)
    const bool section = apvts.getRawParameterValue(id::zmianaSekcji)->load() > 0.5f;
    const bool sectionEdge = section && !lastSection; lastSection = section;
    const int barNow = int(std::floor(ppq0 / 4.0));
    const double latSec = apvts.getRawParameterValue(id::latencja)->load() > 0.5f ? rtlSeconds() : 0.0;
    const double latBeats = latSec * bpm / 60.0; uiLatMs = float(rtlSeconds() * 1000.0); uiMult = float(curMult);
    // bębny przestały grać (≥ 2,5 miary ciszy): następnego taktu nie planujemy, zespół kończy razem z bębnami
    const double idleBeats = (useHost ? (clockMode == 0 ? hostIdleSec : 0.0) : silentSec) * bpm / 60.0;
    while (lastPlannedBar < barNow + 1 && ppq1 >= (lastPlannedBar + 1) * 4.0 - 1.0) {
        if (idleBeats > 2.5) { ++lastPlannedBar; continue; }
        ++lastPlannedBar; planned.clear();
        planChorus(lastPlannedBar);
        band.planBar(lastPlannedBar, bpm, planned, sectionEdge || section);
        padBar(lastPlannedBar);
        planTheme(lastPlannedBar);
        for (int i = 0; i < planned.n; ++i) {
            auto e = planned.e[i];
            if (e.ppq < dropBefore - 1e-6) continue;   // po starcie w środku taktu nie sypiemy zaległych nut na raz
            if (role > 0) { if (e.ch != role - 1) continue; e.ch = 0; }   // tryb jednego muzyka: tylko jego partia, na kanale 1
            e.ppq -= latBeats;   // kompensacja RTL: zespół gra wcześniej o tyle, ile dźwięk idzie przez kartę
            queue.add(e);
            const int src = planned.e[i].ch;
            if (e.type == jazz::EV_NOTE && src < 5 && !(e.flags & 16)) uiChannelHits[src].fetch_add(1);
        }
        uiBar = lastPlannedBar;
    }
    uiSwing = band.drums.swing8(); uiBpm = float(bpm); uiDensity = int(band.drums.density(barNow));

    if (idleBeats > 2.5 && !stoppedEarly) { flush(midi, 0); queue.clear(); stoppedEarly = true; startCoda(ppq0); }   // urwij wiszące akordy i zaplanowane nuty
    if (idleBeats < 0.01) { stoppedEarly = false; codaEnd = -1; }
    // 3. wysyłka tego, co wypada w bloku
    queue.drain(ppq0, ppq1, bpm, sr, n, [&](int off, const jazz::TimedMsg& m) {
        if ((m.status & 0xF0) == 0xE0) midi.addEvent(juce::MidiMessage::pitchWheel((m.status & 0x0F) + 1, m.bend + 8192), off);
        else midi.addEvent(juce::MidiMessage(m.status, m.d1, m.d2), off);
    });
    if (!useHost) {
        livePpq = ppq1 + phaseAdj;
        if (phaseAdj > 0.5 || tempoJump) {   tempoJump = false;   // przesunięcie „raz” o ćwierćnutę: zamknij nuty i zaplanuj od nowa, bez wysypu zaległych nut
            flush(midi, n - 1); queue.clear(); lastPlannedBar = int(std::floor(livePpq / 4.0)) - 1; dropBefore = livePpq;
        }
    }
}

void SekcjaJazzProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto st = apvts.copyState(); st.setProperty("progresja", getProgressionText(), nullptr); st.setProperty("tematPlik", theme.path(), nullptr); st.setProperty("tematWbud", theme.has() && theme.path().isEmpty() ? builtinTheme : -1, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
}
void SekcjaJazzProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size)) {
        auto st = juce::ValueTree::fromXml(*xml);
        if (st.isValid()) {
            if (st.hasProperty("progresja")) setProgressionText(st["progresja"].toString());
            if (st.hasProperty("tematPlik") && st["tematPlik"].toString().isNotEmpty()) { juce::String err; theme.load(juce::File(st["tematPlik"].toString()), err); }
            else if (st.hasProperty("tematWbud") && int(st["tematWbud"]) >= 0) { const int bi = int(st["tematWbud"]); const auto& b = skj::kBuiltinThemes[std::min(bi, skj::kNumBuiltinThemes - 1)]; builtinTheme = bi; theme.loadNotes(b.name, b.notes, b.count, b.bars); }
            apvts.replaceState(st); configDirty = true;
        }
    }
}

juce::AudioProcessorEditor* SekcjaJazzProcessor::createEditor() { return new SekcjaJazzEditor(*this); }

#if !SKJ_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SekcjaJazzProcessor(); }
#endif
