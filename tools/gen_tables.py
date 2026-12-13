#!/usr/bin/env python3
"""Generuje include/jazz/Tables.h z data/*.json. JSON jest źródłem prawdy; CI sprawdza, że Tables.h jest aktualny."""
import json, pathlib
def fl(x):
    x = float(x); return (repr(x) if "." in repr(x) or "e" in repr(x) else repr(x) + ".0") + "f"
R = pathlib.Path(__file__).resolve().parent.parent
H = json.loads((R / "data/harmonia.json").read_text(encoding="utf-8"))
C = json.loads((R / "data/comping.json").read_text(encoding="utf-8"))
F = json.loads((R / "data/feel.json").read_text(encoding="utf-8"))
Q = list(H["qualities"].keys())
ident = {q: "Q_" + q.replace("#", "s").replace("/", "_") for q in Q}

def arr(xs, n):
    xs = list(xs)[:n]; return "{" + ", ".join(str(x) for x in xs) + "}", len(xs)

out = ["// WYGENEROWANE przez tools/gen_tables.py z data/*.json. Nie edytuj ręcznie.", "#pragma once", "#include <cstdint>", "namespace jazz {", ""]
out.append("enum Quality : uint8_t { " + ", ".join(ident[q] for q in Q) + ", Q_COUNT };")
out.append("struct QualityDef { const char* name; int8_t tones[4]; uint8_t nTones; int8_t tensions[4]; uint8_t nTensions; int8_t avoid[3]; uint8_t nAvoid; int8_t scale[8]; uint8_t nScale; int8_t A[4]; int8_t B[4]; };")
out.append("inline constexpr QualityDef kQualities[Q_COUNT] = {")
for q in Q:
    d = H["qualities"][q]
    t, nt = arr(d["tones"], 4); te, nte = arr(d["tensions"], 4); av, nav = arr(d["avoid"], 3); sc, nsc = arr(d["scale"], 8)
    a, _ = arr(d["A"], 4); b, _ = arr(d["B"], 4)
    if nav == 0: av = "{0}"
    out.append(f'  {{"{q}", {t}, {nt}, {te}, {nte}, {av}, {nav}, {sc}, {nsc}, {a}, {b}}},')
out.append("};")
syms = sorted(((k, v) for k, v in H["symbols"].items() if not k.startswith("_")), key=lambda kv: -len(kv[0].encode()))
out.append("struct SymbolDef { const char* suffix; Quality q; };")
out.append(f"inline constexpr SymbolDef kSymbols[{len(syms)}] = {{")
for k, v in syms:
    out.append(f'  {{u8"{k}", {ident[v]}}},'.replace('u8"', '"'))
out.append("};")
out.append(f"inline constexpr int kNumSymbols = {len(syms)};")
out.append("")
out.append("enum Density : uint8_t { Rzadko = 0, Srednio = 1, Gesto = 2 };")
out.append("struct Hit { float start, len; };")
out.append("struct Cell { Hit hits[4]; uint8_t n; bool anticipate; };")
for i, k in enumerate(["rzadko", "srednio", "gesto"]):
    cells = C[k]
    out.append(f"inline constexpr Cell kCells{k.capitalize()}[{len(cells)}] = {{")
    for c in cells:
        hs = ", ".join("{%s, %s}" % (fl(h[0]), fl(h[1])) for h in c["hits"])
        out.append(f"  {{{{{hs}}}, {len(c['hits'])}, {'true' if c.get('anticipate') else 'false'}}},")
    out.append("};")
out.append("inline constexpr const Cell* kCells[3] = {kCellsRzadko, kCellsSrednio, kCellsGesto};")
out.append("inline constexpr int kNumCells[3] = {%d, %d, %d};" % tuple(len(C[k]) for k in ["rzadko", "srednio", "gesto"]))
v = C["velocity"]
out.append("inline constexpr int kCompVel[3] = {%d, %d, %d};" % (v["rzadko"], v["srednio"], v["gesto"]))
out.append(f"inline constexpr int kCompVelJitter = {v['jitter']};")
out.append(f"inline constexpr int kCompVelUnderMelody = {v['melodia_gra']};")
out.append("")
out.append("enum Instrument : uint8_t { I_BAS = 0, I_RHODES, I_PIANO, I_SAX, I_COUNT };")
out.append("struct FeelDef { float offsetMs, sigmaMs, maxMs; int8_t lo, hi; uint8_t vlo, vhi; float rollLoMs, rollHiMs; };")
out.append("inline constexpr FeelDef kFeel[I_COUNT] = {")
for k in ["bas", "rhodes", "piano", "sax"]:
    d = F["instruments"][k]; r = d.get("roll_ms", [0, 0])
    out.append(f"  {{{fl(d['offset_ms'])}, {fl(d['sigma_ms'])}, {fl(d['max_ms'])}, {d['range'][0]}, {d['range'][1]}, {d['vel'][0]}, {d['vel'][1]}, {fl(r[0])}, {fl(r[1])}}},  // {k}")
out.append("};")
g = F["ghost_vel"]; s = F["swing"]
out.append(f"inline constexpr uint8_t kGhostVelLo = {g[0]}, kGhostVelHi = {g[1]};")
out.append(f"inline constexpr float kSwingMin = {fl(s['swing_min'])}, kSwingMax = {fl(s['swing_max'])}, kFastBpm = {fl(s['fast_bpm'])}, kFastRatio = {fl(s['fast_ratio'])};")
out.append("")
out.append("} // namespace jazz")
(R / "include/jazz/Tables.h").write_text("\n".join(out) + "\n", encoding="utf-8")
print("Tables.h:", len(Q), "jakości,", len(syms), "symboli")
