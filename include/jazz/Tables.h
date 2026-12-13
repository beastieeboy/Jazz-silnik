// WYGENEROWANE przez tools/gen_tables.py z data/*.json. Nie edytuj ręcznie.
#pragma once
#include <cstdint>
namespace jazz {

enum Quality : uint8_t { Q_maj7, Q_maj6, Q_m7, Q_m6, Q_mMaj7, Q_7, Q_7sus, Q_7alt, Q_m7b5, Q_dim7, Q_COUNT };
struct QualityDef { const char* name; int8_t tones[4]; uint8_t nTones; int8_t tensions[4]; uint8_t nTensions; int8_t avoid[3]; uint8_t nAvoid; int8_t scale[8]; uint8_t nScale; int8_t A[4]; int8_t B[4]; };
inline constexpr QualityDef kQualities[Q_COUNT] = {
  {"maj7", {0, 4, 7, 11}, 4, {2, 9}, 2, {5}, 1, {0, 2, 4, 5, 7, 9, 11}, 7, {4, 7, 11, 14}, {11, 14, 16, 19}},
  {"maj6", {0, 4, 7, 9}, 4, {2, 11}, 2, {5}, 1, {0, 2, 4, 5, 7, 9, 11}, 7, {4, 7, 9, 14}, {9, 14, 16, 19}},
  {"m7", {0, 3, 7, 10}, 4, {2, 5}, 2, {1, 8}, 2, {0, 2, 3, 5, 7, 9, 10}, 7, {3, 7, 10, 14}, {10, 14, 15, 19}},
  {"m6", {0, 3, 7, 9}, 4, {2, 5}, 2, {1, 8}, 2, {0, 2, 3, 5, 7, 9, 11}, 7, {3, 7, 9, 14}, {9, 14, 15, 19}},
  {"mMaj7", {0, 3, 7, 11}, 4, {2, 5, 9}, 3, {1}, 1, {0, 2, 3, 5, 7, 9, 11}, 7, {3, 7, 11, 14}, {11, 14, 15, 19}},
  {"7", {0, 4, 7, 10}, 4, {2, 9}, 2, {5}, 1, {0, 2, 4, 5, 7, 9, 10}, 7, {4, 9, 10, 14}, {10, 14, 16, 21}},
  {"7sus", {0, 5, 7, 10}, 4, {2, 9}, 2, {4}, 1, {0, 2, 5, 7, 9, 10}, 6, {5, 10, 14, 19}, {10, 14, 17, 19}},
  {"7alt", {0, 4, 10}, 3, {1, 3, 6, 8}, 4, {7, 2, 9}, 3, {0, 1, 3, 4, 6, 8, 10}, 7, {4, 10, 15, 20}, {10, 16, 20, 27}},
  {"m7b5", {0, 3, 6, 10}, 4, {5, 8}, 2, {1}, 1, {0, 1, 3, 5, 6, 8, 10}, 7, {3, 6, 10, 12}, {10, 12, 15, 18}},
  {"dim7", {0, 3, 6, 9}, 4, {2, 5, 8, 11}, 4, {0}, 0, {0, 2, 3, 5, 6, 8, 9, 11}, 8, {3, 6, 9, 12}, {9, 12, 15, 18}},
};
struct SymbolDef { const char* suffix; Quality q; };
inline constexpr SymbolDef kSymbols[40] = {
  {"maj7#11", Q_maj7},
  {"m(maj7)", Q_mMaj7},
  {"maj13", Q_maj7},
  {"mMaj7", Q_mMaj7},
  {"13sus", Q_7sus},
  {"7sus4", Q_7sus},
  {"maj9", Q_maj7},
  {"maj7", Q_maj7},
  {"m7b5", Q_m7b5},
  {"dim7", Q_dim7},
  {"9sus", Q_7sus},
  {"7sus", Q_7sus},
  {"sus4", Q_7sus},
  {"7alt", Q_7alt},
  {"7b13", Q_7alt},
  {"7#11", Q_7},
  {"6/9", Q_maj6},
  {"m11", Q_m7},
  {"dim", Q_dim7},
  {"sus", Q_7sus},
  {"alt", Q_7alt},
  {"7b9", Q_7alt},
  {"7#9", Q_7alt},
  {"7#5", Q_7alt},
  {"M7", Q_maj7},
  {"69", Q_maj6},
  {"ø", Q_m7b5},
  {"m9", Q_m7},
  {"m7", Q_m7},
  {"m6", Q_m6},
  {"-7", Q_m7},
  {"o7", Q_dim7},
  {"13", Q_7},
  {"^", Q_maj7},
  {"6", Q_maj6},
  {"m", Q_m7},
  {"-", Q_m7},
  {"9", Q_7},
  {"7", Q_7},
  {"", Q_maj7},
};
inline constexpr int kNumSymbols = 40;

enum Density : uint8_t { Rzadko = 0, Srednio = 1, Gesto = 2 };
struct Hit { float start, len; };
struct Cell { Hit hits[4]; uint8_t n; bool anticipate; };
// Komórki compingu: jazzowe, nie „na raz” w kółko. Pchnięcia na „i”, Charleston, wejścia na 2 i na „i” po 3,
// antycypacje następnego akordu. Reguła anty-reggae (nigdy dwa „i” z rzędu bez miary pomiędzy) dalej obowiązuje.
inline constexpr Cell kCellsRzadko[7] = {
  {{{0.0f, 4.0f}}, 1, false},                                   // cały takt
  {{{1.5f, 2.5f}}, 1, false},                                   // tylko pchnięcie na „i” po 2
  {{{1.0f, 3.0f}}, 1, false},                                   // tylko na 2
  {{{0.0f, 1.5f}, {3.5f, 0.5f}}, 2, true},                      // raz + antycypacja
  {{{2.5f, 1.5f}}, 1, false},                                   // „i” po 3
  {{{0.0f, 2.5f}, {3.0f, 1.0f}}, 2, false},
  {{{3.5f, 0.5f}}, 1, true},                                    // cisza i tylko złapanie następnego akordu
};
inline constexpr Cell kCellsSrednio[8] = {
  {{{0.0f, 0.75f}, {1.5f, 2.5f}}, 2, false},                    // Charleston
  {{{1.0f, 0.5f}, {2.5f, 1.5f}}, 2, false},                     // 2 i „i” po 3
  {{{0.5f, 1.0f}, {2.0f, 1.0f}, {3.5f, 0.5f}}, 3, true},        // „i” po 1, 3, antycypacja
  {{{1.5f, 0.5f}, {3.0f, 1.0f}}, 2, false},
  {{{0.0f, 1.5f}, {2.0f, 0.5f}, {3.5f, 0.5f}}, 3, true},
  {{{1.0f, 1.0f}, {3.5f, 0.5f}}, 2, true},
  {{{0.0f, 2.5f}, {3.0f, 1.0f}}, 2, false},
  {{{0.5f, 0.5f}, {2.0f, 2.0f}}, 2, false},
};
inline constexpr Cell kCellsGesto[7] = {
  {{{0.0f, 0.5f}, {1.0f, 0.5f}, {2.5f, 0.5f}, {3.0f, 1.0f}}, 4, false},
  {{{0.5f, 0.5f}, {1.0f, 1.0f}, {2.5f, 0.5f}, {3.0f, 1.0f}}, 4, false},
  {{{0.0f, 0.75f}, {1.5f, 0.5f}, {2.0f, 1.0f}, {3.5f, 0.5f}}, 4, true},
  {{{1.0f, 0.5f}, {1.5f, 1.0f}, {3.0f, 0.5f}, {3.5f, 0.5f}}, 4, true},
  {{{0.0f, 1.5f}, {2.0f, 0.5f}, {2.5f, 1.5f}}, 3, false},
  {{{0.0f, 0.75f}, {1.5f, 1.0f}, {3.0f, 1.0f}}, 3, false},
  {{{0.5f, 1.0f}, {2.0f, 0.5f}, {3.5f, 0.5f}}, 3, true},
};
inline constexpr const Cell* kCells[3] = {kCellsRzadko, kCellsSrednio, kCellsGesto};
inline constexpr int kNumCells[3] = {7, 8, 7};
inline constexpr int kCompVel[3] = {58, 62, 66};
inline constexpr int kCompVelJitter = 10;
inline constexpr int kCompVelUnderMelody = -6;

enum Instrument : uint8_t { I_BAS = 0, I_RHODES, I_PIANO, I_SAX, I_COUNT };
struct FeelDef { float offsetMs, sigmaMs, maxMs; int8_t lo, hi; uint8_t vlo, vhi; float rollLoMs, rollHiMs; };
inline constexpr FeelDef kFeel[I_COUNT] = {
  {-3.0f, 4.0f, 12.0f, 28, 55, 60, 90, 0.0f, 0.0f},  // bas
  {10.0f, 5.0f, 15.0f, 48, 67, 48, 76, 0.0f, 5.0f},  // rhodes
  {8.0f, 5.0f, 15.0f, 48, 84, 48, 80, 2.0f, 15.0f},  // piano
  {18.0f, 6.0f, 15.0f, 55, 76, 55, 90, 0.0f, 0.0f},  // sax
};
inline constexpr uint8_t kGhostVelLo = 30, kGhostVelHi = 45;
inline constexpr float kSwingMin = 0.58f, kSwingMax = 0.7f, kFastBpm = 200.0f, kFastRatio = 0.58f;

} // namespace jazz
