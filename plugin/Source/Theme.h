#pragma once
// Temat utworu z pliku MIDI użytkownika: fortepian gra go w chorusie tematu (z ozdobnikami)
// i cytuje jego motywy w solówkach. Plik wczytuje wątek okna, audio czyta gotowy slot (podwójny bufor).
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <algorithm>

namespace skj {

struct ThemeNote { float t, len; int8_t p; uint8_t vel; };

struct ThemeData {
    static constexpr int kMax = 1500;
    ThemeNote n[kMax]; int count = 0; int bars = 0;
    char name[96] = {0};
    int shift = 0;   // przesunięcie oktawowe do rejestru fortepianu
    // nuty zaczynające się w takcie b (b liczone od 0, w obrębie tematu)
    int firstIn(int b) const { const float t0 = float(b * 4); int lo = 0, hi = count; while (lo < hi) { int m = (lo + hi) / 2; if (n[m].t < t0) lo = m + 1; else hi = m; } return lo; }
};

class ThemeStore {
public:
    // wątek okna: wczytaj plik do wolnego slotu i przełącz. Zwraca opis do pokazania albo pusty string przy błędzie.
    juce::String load(const juce::File& f, juce::String& err) {
        juce::FileInputStream in(f);
        juce::MidiFile mf;
        if (!in.openedOk() || !mf.readFrom(in)) { err = "nie da się odczytać pliku MIDI"; return {}; }
        const int tpq = mf.getTimeFormat();
        if (tpq <= 0) { err = "plik MIDI z czasem SMPTE: zapisz go w taktach (PPQ)"; return {}; }
        // ślad z melodią: najwięcej nut, przy remisie wyższy średnio
        int best = -1; double bestScore = -1;
        for (int ti = 0; ti < mf.getNumTracks(); ++ti) {
            const auto* tr = mf.getTrack(ti); int cnt = 0; double sum = 0;
            for (const auto* ev : *tr) if (ev->message.isNoteOn() && ev->message.getChannel() != 10 && ev->message.getChannel() != 16) { ++cnt; sum += ev->message.getNoteNumber(); }
            if (cnt < 4) continue;
            const double sc = cnt + 0.5 * (sum / cnt);
            if (sc > bestScore) { bestScore = sc; best = ti; }
        }
        if (best < 0) { err = "w pliku nie ma śladu z melodią (min. 4 nuty, nie kanał 10)"; return {}; }
        juce::MidiMessageSequence seq(*mf.getTrack(best)); seq.updateMatchedPairs();
        ThemeData& d = slot_[1 - active_.load()];
        d.count = 0;
        // jednogłosowo: przy kilku nutach naraz zostaje najwyższa (melodia z góry)
        for (int i = 0; i < seq.getNumEvents() && d.count < ThemeData::kMax; ++i) {
            const auto* ev = seq.getEventPointer(i);
            if (!ev->message.isNoteOn()) continue;
            const float t = float(ev->message.getTimeStamp() / tpq);
            float len = ev->noteOffObject ? float((ev->noteOffObject->message.getTimeStamp() - ev->message.getTimeStamp()) / tpq) : 0.5f;
            len = std::clamp(len, 0.06f, 8.f);
            const int p = ev->message.getNoteNumber();
            if (d.count > 0 && std::abs(d.n[d.count - 1].t - t) < 0.03f) { if (p > d.n[d.count - 1].p) { d.n[d.count - 1].p = int8_t(p); d.n[d.count - 1].len = len; } continue; }
            d.n[d.count++] = {t, len, int8_t(p), uint8_t(std::clamp<int>(ev->message.getVelocity(), 40, 120))};
        }
        if (d.count < 4) { err = "za mało nut w melodii"; return {}; }
        // przycięcie zachodzących nut (legato bez nakładania)
        for (int i = 0; i + 1 < d.count; ++i) d.n[i].len = std::min(d.n[i].len, std::max(0.06f, d.n[i + 1].t - d.n[i].t - 0.02f));
        // temat zaczyna się od taktu z pierwszą nutą (puste takty na początku pliku są pomijane, przedtakt zostaje przed „raz”)
        int firstBar = int(std::floor(d.n[0].t / 4.f));
        if (d.count > 1 && d.n[0].t - firstBar * 4.f >= 2.f && int(std::floor(d.n[1].t / 4.f)) > firstBar) ++firstBar;   // przedtakt
        for (int i = 0; i < d.count; ++i) d.n[i].t -= float(firstBar * 4);
        const float end = d.n[d.count - 1].t + d.n[d.count - 1].len;
        d.bars = std::max(1, int(std::ceil(end / 4.f - 0.01f)));
        // rejestr: mediana w okolicy C5 (72)
        std::vector<int> ps; for (int i = 0; i < d.count; ++i) ps.push_back(d.n[i].p);
        std::nth_element(ps.begin(), ps.begin() + ps.size() / 2, ps.end());
        const int med = ps[ps.size() / 2]; d.shift = 0;
        while (med + d.shift < 64) d.shift += 12; while (med + d.shift > 80) d.shift -= 12;
        const juce::String nmS = f.getFileNameWithoutExtension();
        std::strncpy(d.name, nmS.toRawUTF8(), sizeof(d.name) - 1); d.name[sizeof(d.name) - 1] = 0;
        active_.store(1 - active_.load());
        has_.store(true); path_ = f.getFullPathName();
        return juce::String(juce::CharPointer_UTF8(d.name)) + juce::String(juce::CharPointer_UTF8(" · ")) + juce::String(d.bars) + juce::String(juce::CharPointer_UTF8(" taktów · ")) + juce::String(d.count) + " nut";
    }
    // wbudowany temat (domena publiczna): nuty już jednogłosowe, od 1. taktu
    juce::String loadNotes(const char* name, const ThemeNote* src, int cnt, int bars) {
        ThemeData& d = slot_[1 - active_.load()];
        d.count = 0;
        for (int i = 0; i < cnt && d.count < ThemeData::kMax; ++i) if (src[i].t < bars * 4.f) { d.n[d.count] = src[i]; d.n[d.count].len = std::min(src[i].len, bars * 4.f - src[i].t); ++d.count; }
        d.bars = bars;
        std::vector<int> ps; for (int i = 0; i < d.count; ++i) ps.push_back(d.n[i].p);
        std::nth_element(ps.begin(), ps.begin() + ps.size() / 2, ps.end());
        const int med = ps[ps.size() / 2]; d.shift = 0;
        while (med + d.shift < 64) d.shift += 12; while (med + d.shift > 80) d.shift -= 12;
        std::strncpy(d.name, name, sizeof(d.name) - 1); d.name[sizeof(d.name) - 1] = 0;
        active_.store(1 - active_.load()); has_.store(true); path_ = {};
        return juce::String(juce::CharPointer_UTF8(d.name)) + juce::String(juce::CharPointer_UTF8(" · ")) + juce::String(d.bars) + juce::String(juce::CharPointer_UTF8(" taktów · ")) + juce::String(d.count) + juce::String(juce::CharPointer_UTF8(" nut · domena publiczna"));
    }
    void clear() { has_.store(false); path_ = {}; }
    bool has() const { return has_.load(); }
    const ThemeData& get() const { return slot_[active_.load()]; }
    juce::String path() const { return path_; }
private:
    ThemeData slot_[2]; std::atomic<int> active_{0}; std::atomic<bool> has_{false}; juce::String path_;
};

} // namespace skj
