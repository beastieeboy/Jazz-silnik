#pragma once
// Formy standardów (zmiany akordów jak w Real Booku, uproszczone do max 2 akordów w takcie) + jazzowe bluesy i vampy.
// Każda forma: kolejność sekcji (np. "AABA") i sekcje A/B/C/D jako takty rozdzielone '|'.
// Budowane raz przy starcie wtyczki (nie w wątku audio): pełny ciąg akordów chorusa + etykieta sekcji dla każdego taktu.
#include <string>
#include <vector>

namespace skj {

struct FormDef { const char* name; const char* order; const char* A; const char* B; const char* C; const char* D; };

inline const FormDef kForms[] = {
    {"Blues w F (jazz blues, 12)", "A",
     "F7 | Bb7 | F7 | Cm7 F7 | Bb7 | Bdim7 | F7 | D7alt | Gm7 | C7 | F7 D7 | Gm7 C7", nullptr, nullptr, nullptr},
    {"Blues w Bb (12)", "A",
     "Bb7 | Eb7 | Bb7 | Fm7 Bb7 | Eb7 | Edim7 | Bb7 | G7alt | Cm7 | F7 | Bb7 G7 | Cm7 F7", nullptr, nullptr, nullptr},
    {"Blues molowy c-moll (12)", "A",
     "Cm7 | Fm7 | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7alt | Cm7 | Dm7b5 G7alt", nullptr, nullptr, nullptr},
    {"Autumn Leaves (AAB, 32)", "AAB",
     "Cm7 | F7 | Bbmaj7 | Ebmaj7 | Am7b5 | D7alt | Gm6 | Gm6",
     "Am7b5 | D7alt | Gm6 | Gm6 | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Am7b5 | D7alt | Gm7 C7 | Fm7 Bb7 | Am7b5 | D7alt | Gm6 | Gm6", nullptr, nullptr},
    {"Blue Bossa (16)", "A",
     "Cm7 | Cm7 | Fm7 | Fm7 | Dm7b5 | G7alt | Cm7 | Cm7 | Ebm7 | Ab7 | Dbmaj7 | Dbmaj7 | Dm7b5 | G7alt | Cm7 | Dm7b5 G7alt", nullptr, nullptr, nullptr},
    {"Solar (12)", "A",
     "Cm(maj7) | Cm(maj7) | Gm7 | C7 | Fmaj7 | Fmaj7 | Fm7 | Bb7 | Ebmaj7 | Ebm7 Ab7 | Dbmaj7 | Dm7b5 G7alt", nullptr, nullptr, nullptr},
    {"So What / modalnie (AABA, 32)", "AABA",
     "Dm7 | Dm7 | Dm7 | Dm7 | Dm7 | Dm7 | Dm7 | Dm7", "Ebm7 | Ebm7 | Ebm7 | Ebm7 | Ebm7 | Ebm7 | Ebm7 | Ebm7", nullptr, nullptr},
    {"Rhythm changes w Bb (AABA, 32)", "AABA",
     "Bb6 G7 | Cm7 F7 | Bb6 G7 | Cm7 F7 | Bb7 | Eb7 Edim7 | Bb6 G7 | Cm7 F7",
     "D7 | D7 | G7 | G7 | C7 | C7 | F7 | F7", nullptr, nullptr},
    {"Take the A Train (AABA, 32)", "AABA",
     "Cmaj7 | Cmaj7 | D7#11 | D7#11 | Dm7 | G7 | Cmaj7 | Dm7 G7",
     "Fmaj7 | Fmaj7 | Fmaj7 | Fmaj7 | D7 | D7 | Dm7 | G7", nullptr, nullptr},
    {"Satin Doll (AABA, 32)", "AABA",
     "Dm7 G7 | Dm7 G7 | Em7 A7 | Em7 A7 | Am7 D7 | Abm7 Db7 | Cmaj7 | Cmaj7",
     "Gm7 C7 | Gm7 C7 | Fmaj7 | Fmaj7 | Am7 D7 | Am7 D7 | Dm7 | G7", nullptr, nullptr},
    {"Fly Me to the Moon (AB, 32)", "AB",
     "Am7 | Dm7 | G7 | Cmaj7 | Fmaj7 | Bm7b5 | E7alt | Am7 A7 | Dm7 | G7 | Cmaj7 | Am7 | Dm7 | G7 | Cmaj7 | Bm7b5 E7alt",
     "Am7 | Dm7 | G7 | Cmaj7 | Fmaj7 | Bm7b5 | E7alt | Am7 A7 | Dm7 | G7 | Em7 A7 | Dm7 | G7 | Cmaj7 | Bm7b5 | E7alt", nullptr, nullptr},
    {"All the Things You Are (AABA', 36)", "ABCD",
     "Fm7 | Bbm7 | Eb7 | Abmaj7 | Dbmaj7 | G7 | Cmaj7 | Cmaj7",
     "Cm7 | Fm7 | Bb7 | Ebmaj7 | Abmaj7 | D7 | Gmaj7 | Gmaj7",
     "Am7 | D7 | Gmaj7 | Gmaj7 | F#m7b5 | B7 | Emaj7 | C7alt",
     "Fm7 | Bbm7 | Eb7 | Abmaj7 | Dbmaj7 | Dbm7 | Cm7 | Bdim7 | Bbm7 | Eb7 | Abmaj7 | Gm7b5 C7alt"},
    {"Summertime (16)", "A",
     "Am6 | Bm7b5 E7alt | Am6 | Am6 | Dm7 | Dm7 | Bm7b5 | E7alt | Am6 | Bm7b5 E7alt | Am6 | Am6 | Cmaj7 | Bm7b5 E7alt | Am6 | Bm7b5 E7alt", nullptr, nullptr, nullptr},
    {"Song for My Father (AAB, 24)", "AAB",
     "Fm7 | Fm7 | Eb7 | Eb7 | Db7 | C7 | Fm7 | Fm7",
     "Eb7 | Eb7 | Fm7 | Fm7 | Eb7 | Db7 C7 | Fm7 | Fm7", nullptr, nullptr},
    {"Cantaloupe Island (16)", "A",
     "Fm7 | Fm7 | Fm7 | Fm7 | Db7 | Db7 | Db7 | Db7 | Dm7 | Dm7 | Dm7 | Dm7 | Fm7 | Fm7 | Fm7 | Fm7", nullptr, nullptr, nullptr},
    {"Footprints (12)", "A",
     "Cm7 | Cm7 | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | F#m7b5 B7alt | E7 A7 | Cm7 | Cm7", nullptr, nullptr, nullptr},
    {"Smooth a-moll (AABA, 32)", "AABA",
     "Am9 | Am9 | Fmaj7 | E7alt | Am9 | Am9 | Dm9 | E7alt",
     "Fmaj7 | Em7 | Dm9 | G13sus | Cmaj9 | Fmaj7 | Bm7b5 | E7alt", nullptr, nullptr},
    {"Smooth vamp ii-V (AB, 16)", "AB",
     "Dm9 | G13sus | Dm9 | G13sus | Em7 | A7alt | Dm9 | G13sus",
     "Bbmaj7 | Am7 | Gm9 | C13sus | Fmaj9 | Bbmaj7 | Em7 | A7alt", nullptr, nullptr},
};
inline constexpr int kNumForms = int(sizeof(kForms) / sizeof(kForms[0]));

struct BuiltForm { std::string chords; std::vector<char> label; int bars = 0; };

inline int countBars(const char* s) { int n = 1; for (const char* p = s; *p; ++p) if (*p == '|') ++n; return n; }

// pełny chorus: sekcje w kolejności z order, połączone '|'
inline BuiltForm buildForm(const FormDef& f) {
    BuiltForm b;
    for (const char* o = f.order; *o; ++o) {
        const char* sec = *o == 'A' ? f.A : *o == 'B' ? f.B : *o == 'C' ? f.C : f.D;
        if (!sec) continue;
        if (!b.chords.empty()) b.chords += " | ";
        b.chords += sec;
        const int n = countBars(sec); for (int i = 0; i < n; ++i) b.label.push_back(*o);
        b.bars += n;
    }
    return b;
}

inline const std::vector<BuiltForm>& allForms() {
    static const std::vector<BuiltForm> v = [] { std::vector<BuiltForm> r; for (const auto& f : kForms) r.push_back(buildForm(f)); return r; }();
    return v;
}

} // namespace skj
