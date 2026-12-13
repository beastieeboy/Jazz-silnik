// Kolejka czasu rzeczywistego: zdarzenia w PPQ -> offsety próbek w processBlock. Bez alokacji.
#pragma once
#include "Core.h"

namespace jazz {

struct TimedMsg { double ppq; uint8_t status, d1, d2; int16_t bend; };

template <int Cap = 2048> class EventQueue {
public:
    void clear() { n_ = 0; }
    // dodaje note-on + note-off (oraz CC / pitch bend)
    template <int C> void addAll(const EventBuffer<C>& b) { for (int i = 0; i < b.n; ++i) add(b.e[i]); }
    void add(const Event& e) {
        if (e.type == EV_NOTE) { push({e.ppq, uint8_t(0x90 | e.ch), e.data1, e.data2, 0}); push({e.ppq + e.len, uint8_t(0x80 | e.ch), e.data1, 0, 0}); }
        else if (e.type == EV_CC) push({e.ppq, uint8_t(0xB0 | e.ch), e.data1, e.data2, 0});
        else push({e.ppq, uint8_t(0xE0 | e.ch), 0, 0, e.bend});
    }
    // wywołuj w processBlock: emit(sampleOffset, msg) dla zdarzeń w [ppqStart, ppqEnd)
    template <class F> void drain(double ppqStart, double ppqEnd, double bpm, double sampleRate, int numSamples, F&& emit) {
        int k = 0;
        for (int i = 0; i < n_; ++i) {
            const TimedMsg& m = q_[i];
            if (m.ppq < ppqEnd) {
                int off = int((std::max(m.ppq, ppqStart) - ppqStart) * 60.0 / bpm * sampleRate);
                emit(std::clamp(off, 0, numSamples - 1), m); track(m);
            } else q_[k++] = m;
        }
        n_ = k;
    }
    // skok transportu / stop: wyczyść i zwróć note-off dla wiszących nut
    template <class F> void panic(F&& emit) {
        n_ = 0;
        for (int ch = 0; ch < 16; ++ch) for (int p = 0; p < 128; ++p) if (on_[ch][p]) { emit(0, TimedMsg{0, uint8_t(0x80 | ch), uint8_t(p), 0, 0}); on_[ch][p] = 0; }
        for (int ch = 0; ch < 16; ++ch) emit(0, TimedMsg{0, uint8_t(0xE0 | ch), 0, 0, 0});
    }
    // usuń zaplanowane note-on / CC / bend kanału ch od ppq (note-off zostają: wyłączą to, co już brzmi)
    void dropFrom(int ch, double ppq) { int k = 0; for (int i = 0; i < n_; ++i) { const TimedMsg& m = q_[i]; if ((m.status & 0x0F) == ch && m.ppq >= ppq && (m.status & 0xF0) != 0x80) continue; q_[k++] = m; } n_ = k; }
    int size() const { return n_; }
private:
    void push(const TimedMsg& m) {   // wstawianie sortowane (note-off przed note-on przy tym samym ppq)
        if (n_ >= Cap) return;
        int i = n_++;
        auto before = [](const TimedMsg& a, const TimedMsg& b) { return a.ppq < b.ppq || (a.ppq == b.ppq && (a.status & 0xF0) == 0x80 && (b.status & 0xF0) != 0x80); };
        while (i > 0 && before(m, q_[i - 1])) { q_[i] = q_[i - 1]; --i; }
        q_[i] = m;
    }
    void track(const TimedMsg& m) {
        int t = m.status & 0xF0, ch = m.status & 0x0F;
        if (t == 0x90 && m.d2) on_[ch][m.d1]++; else if ((t == 0x80 || t == 0x90) && on_[ch][m.d1]) on_[ch][m.d1]--;
    }
    TimedMsg q_[Cap]; int n_ = 0; uint8_t on_[16][128]{};
};

} // namespace jazz
