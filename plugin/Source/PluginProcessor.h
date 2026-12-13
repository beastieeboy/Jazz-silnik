#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "AudioDrums.h"
#include "Forms.h"
#include "Theme.h"
#include "BuiltinThemes.h"
#include "jazz/jazz.h"

// Sekcja Krzemowa Jazz: bębny MIDI na wejściu -> pianista (centrum zespołu) -> bas, saks, odpowiedzi fortepianu, gitara z Kontakta.
// Wyjście MIDI: 1 Rhodes/fortepian comping, 2 bas, 3 saks, 4 fortepian odpowiedzi, 5 gitara (Session Guitarist Electric Neon, Melody).
namespace skj {
namespace id {
    inline constexpr const char* wariacja = "wariacja";
    inline constexpr const char* ozdobniki = "ozdobniki";
    inline constexpr const char* gestoscSaksu = "gestoscSaksu";
    inline constexpr const char* basTryb = "basTryb";
    inline constexpr const char* comping = "comping";
    inline constexpr const char* bas = "bas";
    inline constexpr const char* saks = "saks";
    inline constexpr const char* odpowiedzi = "odpowiedzi";
    inline constexpr const char* gitara = "gitara";
    inline constexpr const char* pianistaProwadzi = "pianistaProwadzi";
    inline constexpr const char* gitaraRola = "gitaraRola";
    inline constexpr const char* gitaraGestosc = "gitaraGestosc";
    inline constexpr const char* miejscePiano = "miejscePiano";
    inline constexpr const char* gitaraRejestr = "gitaraRejestr";
    inline constexpr const char* gitaraNajnizsza = "gitaraNajnizsza";
    inline constexpr const char* ksOpen = "ksOpen";
    inline constexpr const char* ksMute = "ksMute";
    inline constexpr const char* ksSlideIn = "ksSlideIn";
    inline constexpr const char* ksSlideDown = "ksSlideDown";
    inline constexpr const char* ksSlideUp = "ksSlideUp";
    inline constexpr const char* zmianaSekcji = "zmianaSekcji";
    inline constexpr const char* przepuscBebny = "przepuscBebny";
    inline constexpr const char* zegar = "zegar";
    inline constexpr const char* tempoZBebnow = "tempoZBebnow";
    inline constexpr const char* wyjscie = "wyjscie";
    inline constexpr const char* kanalBebnow = "kanalBebnow";
    inline constexpr const char* zrodloBebnow = "zrodloBebnow";
    inline constexpr const char* nutaStopy = "nutaStopy";
    inline constexpr const char* nutaWerbla = "nutaWerbla";
    inline constexpr const char* nutaCross = "nutaCross";
    inline constexpr const char* nutaHihat = "nutaHihat";
    inline constexpr const char* nutaHihatOtw = "nutaHihatOtw";
    inline constexpr const char* nutaRide = "nutaRide";
    inline constexpr const char* nutaTom1 = "nutaTom1";
    inline constexpr const char* nutaTom2 = "nutaTom2";
    inline constexpr const char* uczNute = "uczNute";
    inline constexpr const char* czuloscAudio = "czuloscAudio";
    inline constexpr const char* forma = "forma";
    inline constexpr const char* reakcja = "reakcja";
    inline constexpr const char* losowyStart = "losowyStart";
    inline constexpr const char* saksReaguje = "saksReaguje";
    inline constexpr const char* prowadzi = "prowadzi";
    inline constexpr const char* feel = "feel";
    inline constexpr const char* wirtuozeria = "wirtuozeria";
    inline constexpr const char* bpmProjektu = "bpmProjektu";
    inline constexpr const char* tematGraj = "tematGraj";
    inline constexpr const char* akordy = "akordy";
    inline constexpr const char* bezTematu = "bezTematu";
    inline constexpr const char* cytaty = "cytaty";
    inline constexpr const char* tempoTryb = "tempoTryb";
    inline constexpr const char* latencja = "latencja";
    inline constexpr const char* interfejs = "interfejs";
}
juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

struct Preset { const char* name; const char* prog; };
inline constexpr Preset kPresets[] = {
    {"Smooth a-moll (Rhodes)", "Am9 Fmaj7 | Am9 Fmaj7 | Am9 Fmaj7 | Am9 C6 | Gmaj7 | Fmaj7 | Gmaj7 G6 | C6"},
    {"Swing F: ii-V-I", "Gm7 C7 | Fmaj7 | Am7b5 D7alt | Gm7 | Gm7 C7 | Am7 D7 | Gm7 C7 | Fmaj7"},
    {"Smooth es-moll", "Ebm9 | Abm9 | Ebm9 | Abm9 | Bmaj7 | Bbm7 | Abm9 | Emaj7"},
    {"Ballada C (I-vi-ii-V)", "Cmaj7 | Am9 | Dm9 | G13sus G7alt"},
    {"Funk d-moll vamp", "Dm9 | Dm9 | Gm9 | A7alt"},
    {"Blues jazzowy Bb", "Bb7 | Eb7 | Bb7 | Fm7 Bb7 | Eb7 | Eo7 | Bb7 G7alt | Cm7 F7 | Dm7 G7 | Cm7 F7 | Bb7 G7 | Cm7 F7"},
};
}

class SekcjaJazzProcessor : public juce::AudioProcessor, private juce::AudioProcessorValueTreeState::Listener {
public:
    SekcjaJazzProcessor();
    ~SekcjaJazzProcessor() override;

    void prepareToPlay(double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        const auto in = l.getMainInputChannelSet();
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && (in.isDisabled() || in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
    }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Sekcja Krzemowa Jazz"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // progresja (wątek UI): zapisuje i zleca przeładowanie w wątku audio
    void setProgressionText(const juce::String& s);
    juce::String getProgressionText() const;
    static bool validateProgression(const juce::String& s, int* bars = nullptr);

    juce::AudioProcessorValueTreeState apvts;

    // status dla UI (atomiki)
    std::atomic<float> uiSwing{0.5f}, uiBpm{0.f};
    std::atomic<int> uiBar{-1}, uiDensity{0}, uiDrumHits{0}, uiPlaying{0}, uiBassPush{0};
    std::atomic<int> uiChannelHits[5]{};
    std::atomic<float> uiSnareOnBackbeat{1.f}; std::atomic<int> uiShifts{0}; std::atomic<float> uiLatMs{0.f}, uiMult{1.f}; std::atomic<int> uiCues{0}, uiForm{-1}, uiChorus{0}, uiChorusMode{0}, uiStabs{0}, uiFills{0}; std::atomic<char> uiSection{'-'};
    std::atomic<int> uiAudioHits{0}, uiMidiHits{0}, uiLastNote{-1}, uiLastCh{0}, learnedNote{-1};

private:
    void parameterChanged(const juce::String& pid, float) override {
        if (pid != skj::id::zmianaSekcji && pid != skj::id::przepuscBebny && pid != skj::id::wyjscie && pid != skj::id::kanalBebnow
            && pid != skj::id::zegar && pid != skj::id::tempoZBebnow && pid != skj::id::zrodloBebnow && !juce::String(pid).startsWith("nuta") && pid != skj::id::uczNute && pid != skj::id::czuloscAudio && pid != skj::id::reakcja && pid != skj::id::losowyStart && pid != skj::id::tematGraj && pid != skj::id::cytaty && pid != skj::id::bpmProjektu && pid != skj::id::tempoTryb && pid != skj::id::latencja && pid != skj::id::interfejs) configDirty.store(true);   // break nie resetuje zespołu
    }
    jazz::BandConfig buildConfig() const;
    void flush(juce::MidiBuffer& midi, int offset);
    // utwór: forma, chorusy, inny start, reakcje na bębny (wątek audio)
    void applyProgression();
    void startSong(double ppqStart);
    void planChorus(int bar);
    void inject(jazz::Event e);
    void reactToHit(double hp, int note, int vel);
    int role = 0;                          // filtr wyjścia (0 = cały zespół)
    int formIdx = 0, lastFormaSel = -1, songCount = 0, chorusMode = 0, lastChorusIdx = -1;
public:
    skj::ThemeStore theme; int builtinTheme = -1; std::atomic<bool> themeAuto{false}, userTheme{false}; std::atomic<int> uiAutoTheme{-1}; juce::String useBuiltinTheme(int i); std::atomic<int> uiProgBars{0}, uiThemeState{0}, uiThemeBar{0}, uiThemeQuotes{0}, uiThemeNotes{0};   // 0 brak, 1 gram temat, 2 cytat, 3 improwizacja wokół
private:
    jazz::Voicing padPrev{}; bool padHasPrev = false; double padHoldUntil = -1e9; void padBar(int bar);
    bool themeLiteral = false; double codaEnd = -1; void startCoda(double now);
    int songStartBar = 0; double quoteUntil = -1e9, lastCuePpq = -1e9; void planTheme(int bar);
    jazz::EventBuffer<256> cueBuf; void cueSax(double at, float energy, double bpm, bool force = false); double curBpm = 100;
    bool stoppedEarly = false;
    bool tempoJump = false; int blockSize = 512; double curMult = 1.0; int multVotes = 0; double multCand = 1.0;
    double rtlSeconds() const;
    double bestTempo(double hostBpm, double centreBpm, int mode, double* multOut) const;
    bool hostArmed = false; double hostIdleSec = 0;
    bool forceSwap = false; jazz::Rng songRng{12345};
    double lastStabPpq = -1e9, lastBassHitPpq = -1e9, fillBarPpq = -1e9; int tomBar = -1000, tomCount = 0;
    float snareAvg = 80.f, kickAvg = 80.f; int snareSeen = 0, kickSeen = 0;

    jazz::Band band;
    jazz::EventQueue<4096> queue;
    jazz::EventBuffer<1024> planned;
    int lastPlannedBar = -1000;
    double lastPpqEnd = -1, dropBefore = -1e9;
    bool wasPlaying = false, lastSection = false;
    std::atomic<bool> configDirty{true}, progDirty{true};

    juce::SpinLock progLock;
    juce::String progText;              // chronione progLock
    char progBuf[2048] = {0};           // kopia do parsowania w wątku audio
    double sr = 48000.0;
    // zegar na żywo (transport stoi, gra bębniarz)
    bool liveRunning = false; double liveBpm = 100, livePpq = 0, liveSec = 0, silentSec = 0, lastHitSec = -1; skj::AudioDrums audioDrums; double clockSec = 0; double lastMidiHitSec = -100; double onsets[12]{}; int nOn = 0, tempoTick = 0; double snareEven = 0; int snareN = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SekcjaJazzProcessor)
};
