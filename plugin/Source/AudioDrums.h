#pragma once
// Bębny z AUDIO -> uderzenia jak z MIDI (stopa 36, werbel 38, hi-hat 42).
// Trzy pasma, w każdym obwiednia szybka vs wolna, próg adaptacyjny i czas martwy. Bez alokacji.
#include <cmath>
#include <algorithm>

namespace skj {

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set(int type, double f, double q, double sr) {   // 0 LP, 1 HP, 2 BP
        const double w = 2.0 * 3.14159265358979 * f / sr, c = std::cos(w), s = std::sin(w), al = s / (2.0 * q);
        double B0, B1, B2, A0 = 1 + al, A1 = -2 * c, A2 = 1 - al;
        if (type == 0) { B0 = (1 - c) / 2; B1 = 1 - c; B2 = (1 - c) / 2; }
        else if (type == 1) { B0 = (1 + c) / 2; B1 = -(1 + c); B2 = (1 + c) / 2; }
        else { B0 = al; B1 = 0; B2 = -al; }
        b0 = float(B0 / A0); b1 = float(B1 / A0); b2 = float(B2 / A0); a1 = float(A1 / A0); a2 = float(A2 / A0); z1 = z2 = 0;
    }
    inline float tick(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

class AudioDrums {
public:
    struct Hit { int off, note, vel; };

    void prepare(double sampleRate) {
        sr = sampleRate;
        kick[0].set(0, 110, 0.707, sr); kick[1].set(0, 110, 0.707, sr);
        snare[0].set(1, 180, 0.707, sr); snare[1].set(0, 4000, 0.707, sr);
        hat[0].set(1, 7000, 0.707, sr); hat[1].set(1, 7000, 0.707, sr);
        for (auto& b : bands) b = Band{};
        bands[0].note = 36; bands[1].note = 38; bands[2].note = 42;
        bands[0].dead = int(0.070 * sr); bands[1].dead = int(0.070 * sr); bands[2].dead = int(0.045 * sr);
        aFast = coef(0.0008); rFast = coef(0.012); aSlow = coef(0.020); rSlow = coef(0.250);
    }
    // sens 0..1: 1 = bardzo czułe
    int process(const float* L, const float* R, int n, float sens, Hit* out, int maxOut) {
        const float ratio = 4.0f - 2.5f * sens;                    // ile razy szybka obwiednia ponad wolną
        const float floorLin = std::pow(10.0f, (-30.0f - 25.0f * sens) / 20.0f);
        int nh = 0;
        for (int i = 0; i < n; ++i) {
            const float x = R ? 0.5f * (L[i] + R[i]) : L[i];
            const float k = kick[1].tick(kick[0].tick(x));
            const float s = snare[1].tick(snare[0].tick(x));
            const float h = hat[1].tick(hat[0].tick(x));
            const float v[3] = {std::fabs(k), std::fabs(s), std::fabs(h)};
            bool fired[3] = {false, false, false};
            for (int b = 0; b < 3; ++b) {
                Band& B = bands[b];
                B.fast += (v[b] > B.fast ? aFast : rFast) * (v[b] - B.fast);
                B.slow += (v[b] > B.slow ? aSlow : rSlow) * (v[b] - B.slow);
                if (B.hold > 0) { --B.hold; B.peak = std::max(B.peak, B.fast); if (B.hold == B.dead - B.measure) { B.pending = true; } continue; }
                if (B.fast > floorLin && B.fast > ratio * (B.slow + 1e-6f)) { B.hold = B.dead; B.measure = int(0.006 * sr); B.peak = B.fast; B.at = i; fired[b] = true; }
            }
            (void)fired;
            for (int b = 0; b < 3; ++b) {
                Band& B = bands[b];
                if (!B.pending) continue;
                B.pending = false;
                // werbel: odrzuć, jeśli to tylko przesłuch stopy (energia stopy dużo większa)
                if (b == 1 && bands[0].hold > bands[0].dead - int(0.02 * sr) && bands[0].peak > 1.2f * B.peak) continue;
                // hi-hat: odrzuć, jeśli w tej chwili uderzył werbel (jego blask wpada w górę pasma)
                if (b == 2 && bands[1].hold > bands[1].dead - int(0.02 * sr)) continue;
                const float db = 20.0f * std::log10(B.peak + 1e-9f);
                const int vel = std::clamp(int(40 + (db + 40.0f) * 2.2f), 20, 127);
                if (nh < maxOut) out[nh++] = {std::clamp(B.at, 0, n - 1), B.note, vel};
            }
        }
        // „at” liczone w tym bloku; uderzenie wykryte na granicy bloków ląduje na początku następnego
        for (auto& B : bands) B.at = 0;
        return nh;
    }
private:
    struct Band { float fast = 0, slow = 0, peak = 0; int hold = 0, dead = 1000, measure = 100, at = 0, note = 36; bool pending = false; };
    float coef(double sec) const { return float(1.0 - std::exp(-1.0 / (sec * sr))); }
    double sr = 48000;
    Biquad kick[2], snare[2], hat[2];
    Band bands[3];
    float aFast = 0.1f, rFast = 0.01f, aSlow = 0.01f, rSlow = 0.001f;
};

} // namespace skj
