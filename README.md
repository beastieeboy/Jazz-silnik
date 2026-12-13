# jazz-silnik

Rdzeń w C++17 (bez JUCE, bez alokacji w czasie gry) do pluginów, które **na żywo dogrywają jazz / smooth jazz do perkusji**: comping Rhodes/fortepian, bas, saksofon prowadzący i odpowiedzi fortepianu. Kod realizuje reguły ze skilla `jazz-dogrywanie-na-zywo` (numery § w komentarzach odnoszą się do niego) i jest pisany dla agenta, który robi pluginy VST3/AU (skill `audio-plugin-vst`).

## Co gdzie
| plik | co robi |
|---|---|
| `data/harmonia.json` | jakości akordów: dźwięki, napięcia, „unikać”, skale, voicingi rootless A/B, mapowanie zapisu akordów |
| `data/comping.json` | komórki rytmiczne compingu (rzadko / średnio / gęsto), antycypacje, velocity |
| `data/feel.json` | feel per instrument (ms względem bębnów), humanizacja, zakresy MIDI i velocity, swing |
| `tools/gen_tables.py` | generuje `include/jazz/Tables.h` z JSON-ów (JSON = źródło prawdy, CI pilnuje zgodności) |
| `include/jazz/Core.h` | RNG z ziarnem, parser akordów i progresji, zdarzenia, `applySwing` |
| `include/jazz/DrumAnalyzer.h` | słuchanie perkusji: swing 8/16, gęstość, dynamika, fill, cisza, wzór stopy |
| `include/jazz/Comping.h` | wybór voicingu (prowadzenie głosów), comping z regułą **anty-reggae** |
| `include/jazz/Bass.h` | bas: groove (łapie stopę), 2-feel, walking, pedał |
| `include/jazz/Melody.h` | frazy z oddechem, motyw i wariacje, start nie „od raz”, ozdobniki, scoop/vibrato saksu |
| `include/jazz/Band.h` | zespół: jedno `planBar()` na takt, call-response, automatyczny tryb basu; pianista = centrum (antycypacje → bas, dziury i oddane pauzy saksu → gitara) |
| `include/jazz/Guitar.h` | gitara pod Kontakt Session Guitarist Electric Neon (Melody): wypełnienia albo palm-mute, keyswitche, hammer-on, slajdy, mono bez nakładek |
| `plugin/` | wtyczka **Sekcja Krzemowa Jazz** (JUCE 8, VST3/AU): bębny MIDI na wejście, zespół na kanałach 1–5, test offline + zrzut UI |
| `include/jazz/RealTime.h` | kolejka PPQ → offset próbki, `panic()` przy skoku transportu |
| `examples/JucePluginSketch.cpp` | jak to wpiąć w `processBlock` (szkic) |
| `tests/tester.cpp` | tester konsolowy + pliki MIDI do odsłuchu |

## Użycie
```cpp
#include "jazz/jazz.h"
jazz::Band band; jazz::BandConfig cfg; cfg.seed = 3;      // seed = „Wariacja”
band.init(cfg);
band.setProgression("Am9 Fmaj7 | Gmaj7 G6 | D7sus | Em7"); // '|' = takt, 2 akordy w takcie = po pół
band.drumNoteOn(ppq, note, vel);                          // każdy note-on z MIDI perkusji
jazz::EventBuffer<1024> out; band.planBar(bar, bpm, out); // najpóźniej na 2. mierze taktu bar-1
```
Kanały domyślnie: 1 Rhodes, 2 bas, 3 saks, 4 fortepian (odpowiedzi), 5 gitara (Kontakt). Saks wysyła CC11 (oddech), CC1 (vibrato) i pitch bend (scoop przy zakresie ±2 półtony w instrumencie).

## Testy (`ctest` albo `build/jazz_tester <katalog_na_midi>`)
3 scenariusze (a-moll 80 straight, es-moll 106 straight, swing F 140 z ii-V) × 6 ziaren × 64 takty. Sprawdza: zero taktów „reggae”, zakresy (saks 55–76, bas 28–55), zgodność saksu z harmonią na mocnych częściach ≥ 0,80 i zero dźwięków „unikać”, oddech saksu (≤ ~4 takty grania, frazy nie od „raz”), odpowiedzi fortepianu tylko w pauzach saksu, feel i odchyłkę timingu (≤ 24 ms), zakresy velocity, pomiar swingu (±0,02) i kolejkę czasu rzeczywistego. Tester zapisuje `*.mid` (bębny + zespół) do odsłuchu w DAW.

## Ograniczenia (świadome)
- Harmonia musi być znana z góry (preset / pole tekstowe / MIDI akordów). Bez następnego akordu nie ma antycypacji ani dojść basu.
- Planowanie z wyprzedzeniem ~1 taktu oznacza, że na fill w bieżącym takcie zespół reaguje dopiero w następnym. Natychmiastową reakcję daje parametr `sectionChange` w `planBar` (np. z automacji lub przycisku).
- Tylko 4/4. Inne metra wymagają osobnych komórek compingu.

## Licencje danych
Tabele są napisane ręcznie z teorii i z wniosków z odsłuchów. Bazy Weimar, PiJAMA, ARIA i Lakh wolno używać **tylko jako statystyk** (rozkłady interwałów, rytmów, długości fraz), nigdy jako sekwencji 1:1. Patterny perkusji do testów komercyjnych: tylko Groove MIDI (CC BY 4.0).

## Wtyczka Sekcja Krzemowa Jazz (REAPER)
Budowa na Macu bez Xcode (Command Line Tools + CMake):
```
cd plugin && JUCE_DIR=/ścieżka/do/JUCE-8.0.4 cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j8
build/SKJ_PluginTest_artefacts/Release/SKJ_PluginTest ui.png   # test: transport, bębny, brak wiszących nut, zrzut okna
```
W REAPER-ze: ścieżka z wtyczką dostaje bębny MIDI (wysyłka MIDI z perkusji), a wysyłki MIDI z filtrem kanału 1–5 idą do instrumentów.
Gitara: Session Guitarist Electric Neon (instrument Melody), keyswitche open 36, palm mute 37, zjazd w górę 44, zjazd w dół 45, slajd do nuty 47; nuty melodii ≥ 48 (40–43 to patterny).
