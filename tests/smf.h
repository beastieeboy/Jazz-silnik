// Minimalny zapis Standard MIDI File (format 1) do odsłuchu wyników testera.
#pragma once
#include <cstdio>
#include <vector>
#include <algorithm>
#include <string>
struct SmfEv { long tick; int order; std::vector<unsigned char> b; };
struct SmfTrack { std::string name; std::vector<SmfEv> ev; };
inline void smfVar(std::vector<unsigned char>& o, unsigned long v) { unsigned char t[5]; int n = 0; t[n++] = v & 0x7F; while (v >>= 7) t[n++] = 0x80 | (v & 0x7F); while (n) o.push_back(t[--n]); }
inline bool writeSmf(const char* path, std::vector<SmfTrack>& tracks, double bpm, int tpq = 960) {
    FILE* f = std::fopen(path, "wb"); if (!f) return false;
    auto be32 = [&](unsigned long v) { unsigned char b[4] = {(unsigned char)(v >> 24), (unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v}; std::fwrite(b, 1, 4, f); };
    auto be16 = [&](unsigned v) { unsigned char b[2] = {(unsigned char)(v >> 8), (unsigned char)v}; std::fwrite(b, 1, 2, f); };
    std::fwrite("MThd", 1, 4, f); be32(6); be16(1); be16((unsigned)tracks.size() + 1); be16(tpq);
    { std::vector<unsigned char> o; unsigned long us = (unsigned long)(60000000.0 / bpm); o.insert(o.end(), {0x00, 0xFF, 0x51, 0x03, (unsigned char)(us >> 16), (unsigned char)(us >> 8), (unsigned char)us, 0x00, 0xFF, 0x2F, 0x00});
      std::fwrite("MTrk", 1, 4, f); be32((unsigned long)o.size()); std::fwrite(o.data(), 1, o.size(), f); }
    for (auto& t : tracks) {
        std::stable_sort(t.ev.begin(), t.ev.end(), [](const SmfEv& a, const SmfEv& b) { return a.tick < b.tick || (a.tick == b.tick && a.order < b.order); });
        std::vector<unsigned char> o; o.push_back(0); o.push_back(0xFF); o.push_back(0x03); smfVar(o, t.name.size()); o.insert(o.end(), t.name.begin(), t.name.end());
        long last = 0; for (auto& e : t.ev) { smfVar(o, (unsigned long)std::max(0L, e.tick - last)); last = std::max(last, e.tick); o.insert(o.end(), e.b.begin(), e.b.end()); }
        o.insert(o.end(), {0x00, 0xFF, 0x2F, 0x00});
        std::fwrite("MTrk", 1, 4, f); be32((unsigned long)o.size()); std::fwrite(o.data(), 1, o.size(), f);
    }
    std::fclose(f); return true;
}
