#include "orch/MidiFile.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <map>
#include <stdexcept>

namespace orch {

namespace {
struct Ev { long tick; int order; std::vector<uint8_t> bytes; };  // order: offs before ccs before ons

void putVar(std::vector<uint8_t>& o, uint32_t v) {
    uint8_t buf[5]; int n = 0;
    buf[n++] = v & 0x7F;
    while (v >>= 7) buf[n++] = 0x80 | (v & 0x7F);
    while (n) o.push_back(buf[--n]);
}
void put32(std::vector<uint8_t>& o, uint32_t v) { for (int s = 24; s >= 0; s -= 8) o.push_back((v >> s) & 0xFF); }
void put16(std::vector<uint8_t>& o, uint16_t v) { o.push_back(v >> 8); o.push_back(v & 0xFF); }

std::vector<uint8_t> trackChunk(std::vector<Ev> evs) {
    std::stable_sort(evs.begin(), evs.end(), [](const Ev& a, const Ev& b) { return a.tick < b.tick || (a.tick == b.tick && a.order < b.order); });
    std::vector<uint8_t> body; long last = 0;
    for (auto& e : evs) { putVar(body, (uint32_t)std::max(0L, e.tick - last)); last = std::max(last, e.tick); body.insert(body.end(), e.bytes.begin(), e.bytes.end()); }
    body.insert(body.end(), {0x00, 0xFF, 0x2F, 0x00});
    std::vector<uint8_t> chunk = {'M', 'T', 'r', 'k'};
    put32(chunk, (uint32_t)body.size());
    chunk.insert(chunk.end(), body.begin(), body.end());
    return chunk;
}
Ev meta(long tick, uint8_t type, const std::string& text) {
    Ev e{tick, -1, {0xFF, type}}; putVar(e.bytes, (uint32_t)text.size());
    e.bytes.insert(e.bytes.end(), text.begin(), text.end());
    return e;
}
} // namespace

void writeMidi(const std::string& path, const std::vector<Part>& parts, const MidiWriteSettings& s) {
    auto tick = [&](double sec) { return (long)std::lround(sec * s.tempoBpm / 60.0 * s.ppq); };
    std::vector<uint8_t> file = {'M', 'T', 'h', 'd'};
    put32(file, 6); put16(file, 1); put16(file, (uint16_t)(parts.size() + 1)); put16(file, (uint16_t)s.ppq);

    // conductor track
    uint32_t usPerQ = (uint32_t)std::lround(60e6 / s.tempoBpm);
    std::vector<Ev> cond = {meta(0, 0x03, "Tempo"),
                            Ev{0, 0, {0xFF, 0x51, 0x03, (uint8_t)(usPerQ >> 16), (uint8_t)(usPerQ >> 8), (uint8_t)usPerQ}},
                            Ev{0, 0, {0xFF, 0x58, 0x04, (uint8_t)std::max(1, s.timeSigNum), (uint8_t)std::lround(std::log2(std::max(1, s.timeSigDen))), 24, 8}}};
    {   // later time signatures: at the start of their bar
        long t = 0; int bar = 0, num = std::max(1, s.timeSigNum), den = std::max(1, s.timeSigDen);
        auto changes = s.meterChanges;
        std::sort(changes.begin(), changes.end(), [](auto& a, auto& b) { return a.bar < b.bar; });
        for (auto& m : changes) {
            if (m.bar <= bar || m.num <= 0 || m.den <= 0) continue;
            t += (long)(m.bar - bar) * num * s.ppq * 4 / den;
            bar = m.bar; num = m.num; den = m.den;
            cond.push_back(Ev{t, 0, {0xFF, 0x58, 0x04, (uint8_t)num, (uint8_t)std::lround(std::log2(den)), 24, 8}});
        }
    }
    for (auto& k : s.keys)
        cond.push_back(Ev{std::max(0L, tick(k.time)), 0, {0xFF, 0x59, 0x02, (uint8_t)(int8_t)std::max(-7, std::min(7, k.sharps)), (uint8_t)(k.minor ? 1 : 0)}});
    for (auto& m : s.markers) cond.push_back(meta(std::max(0L, tick(m.time)), 0x06, m.text));
    auto c = trackChunk(cond); file.insert(file.end(), c.begin(), c.end());

    for (auto& p : parts) {
        uint8_t ch = (uint8_t)(p.channel & 15);
        std::vector<Ev> evs = {meta(0, 0x03, p.name)};
        if (p.volume >= 0) evs.push_back({0, 1, {(uint8_t)(0xB0 | ch), 7, (uint8_t)std::min(127, p.volume)}});
        if (p.pan >= 0) evs.push_back({0, 1, {(uint8_t)(0xB0 | ch), 10, (uint8_t)std::min(127, p.pan)}});
        for (auto& n : p.notes) {
            long a = std::max(0L, tick(n.start)), b = std::max(a + 1, tick(n.end));
            uint8_t vel = (uint8_t)std::max(1, std::min(127, n.velocity));
            evs.push_back({a, 2, {(uint8_t)(0x90 | ch), (uint8_t)n.pitch, vel}});
            evs.push_back({b, 0, {(uint8_t)(0x80 | ch), (uint8_t)n.pitch, 0}});
            if (n.rangeFixed) evs.push_back(meta(a, 0x06, "octave-fit"));
        }
        auto addCC = [&](const std::vector<CCPoint>& pts, uint8_t num) {
            for (auto& q : pts) evs.push_back({tick(q.time), 1, {(uint8_t)(0xB0 | ch), num, (uint8_t)std::max(0, std::min(127, q.value))}});
        };
        if (s.writeCC1) addCC(p.cc1, 1);
        if (s.writeCC11) addCC(p.cc11, 11);
        if (s.writeBend)
            for (auto& q : p.bend) { int v = std::max(0, std::min(16383, q.value + 8192)); evs.push_back({tick(q.time), 1, {(uint8_t)(0xE0 | ch), (uint8_t)(v & 0x7F), (uint8_t)(v >> 7)}}); }
        auto t = trackChunk(evs); file.insert(file.end(), t.begin(), t.end());
    }
    std::ofstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot write " + path);
    f.write((const char*)file.data(), (std::streamsize)file.size());
    f.close();
    if (!f) throw std::runtime_error("cannot write " + path);   // 1.84.1: a disk that fills up mid-file is an error too
}

// ------------------------------------------------------------------ reading

std::vector<Note> readMidiNotes(const std::string& path, MidiFileInfo* info) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open " + path);
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), {});
    auto r32 = [&](size_t p) { return (uint32_t)d[p] << 24 | d[p + 1] << 16 | d[p + 2] << 8 | d[p + 3]; };
    if (d.size() < 14 || d[0] != 'M' || d[1] != 'T' || d[2] != 'h' || d[3] != 'd') throw std::runtime_error(path + " is not a MIDI file");
    int division = d[12] << 8 | d[13];
    if (division & 0x8000) throw std::runtime_error("SMPTE-timed MIDI files are not supported");

    struct Raw { long tick; int type; int ch, pitch, vel; uint32_t tempo; };
    std::vector<Raw> raws;
    struct Sig { long tick; int num, den; };
    std::vector<Sig> sigs;
    size_t pos = 8 + r32(4);
    while (pos + 8 <= d.size()) {
        uint32_t len = r32(pos + 4);
        size_t p = pos + 8, end = std::min(d.size(), p + len);
        bool isTrack = d[pos] == 'M' && d[pos + 1] == 'T' && d[pos + 2] == 'r' && d[pos + 3] == 'k';
        long tick = 0; uint8_t status = 0;
        auto var = [&]() { uint32_t v = 0; while (p < end) { uint8_t b = d[p++]; v = (v << 7) | (b & 0x7F); if (!(b & 0x80)) break; } return v; };
        while (isTrack && p < end) {
            tick += var();
            if (p >= end) break;
            uint8_t b = d[p];
            if (b & 0x80) { status = b; ++p; }
            if (status == 0xFF) {
                uint8_t type = d[p++]; uint32_t l = var();
                if (type == 0x51 && l == 3) raws.push_back({tick, 2, 0, 0, 0, (uint32_t)d[p] << 16 | d[p + 1] << 8 | d[p + 2]});
                if (type == 0x58 && l >= 2 && p + 1 < end) sigs.push_back({tick, d[p], 1 << std::min(6, (int)d[p + 1])});
                p += l; status = 0;
            } else if (status == 0xF0 || status == 0xF7) { p += var(); status = 0; }
            else {
                int hi = status & 0xF0, ch = status & 0x0F;
                int nData = (hi == 0xC0 || hi == 0xD0) ? 1 : 2;
                int a = d[p], bb = nData == 2 ? d[p + 1] : 0; p += nData;
                if (hi == 0x90 && bb > 0) raws.push_back({tick, 1, ch, a, bb, 0});
                else if (hi == 0x80 || (hi == 0x90 && bb == 0)) raws.push_back({tick, 0, ch, a, 0, 0});
            }
        }
        pos += 8 + len;
    }
    std::stable_sort(raws.begin(), raws.end(), [](auto& x, auto& y) { return x.tick < y.tick || (x.tick == y.tick && x.type > y.type); });
    if (info && !sigs.empty()) {
        std::stable_sort(sigs.begin(), sigs.end(), [](auto& a, auto& b) { return a.tick < b.tick; });
        info->num = sigs[0].tick <= division / 4 ? sigs[0].num : 4;
        info->den = sigs[0].tick <= division / 4 ? sigs[0].den : 4;
        long t = 0; int bar = 0, num = info->num, den = info->den;
        for (auto& sg : sigs) {
            if (sg.tick <= division / 4) continue;
            const long perBar = std::max(1L, (long)num * division * 4 / std::max(1, den));
            const int b = bar + (int)std::lround((double)(sg.tick - t) / perBar);
            if (b <= bar || (sg.num == num && sg.den == den)) continue;
            t += (long)(b - bar) * perBar; bar = b; num = sg.num; den = sg.den;
            info->changes.push_back({bar, num, den});
        }
    }

    // tick -> seconds with tempo map
    double sec = 0; long lastTick = 0; double usPerQ = 500000;
    std::map<std::pair<int, int>, std::vector<Note>> open;
    std::vector<Note> out;
    for (auto& r : raws) {
        sec += (r.tick - lastTick) * usPerQ / 1e6 / division; lastTick = r.tick;
        if (r.type == 2) { usPerQ = r.tempo; if (info && info->bpm <= 0 && r.tempo > 0) info->bpm = 60e6 / r.tempo; }
        else if (r.type == 1) { Note n; n.start = sec; n.pitch = r.pitch; n.amplitude = r.vel / 127.0f; n.confidence = n.amplitude; open[{r.ch, r.pitch}].push_back(n); }
        else {
            auto& st = open[{r.ch, r.pitch}];
            if (!st.empty()) { Note n = st.front(); st.erase(st.begin()); n.end = sec; if (n.end > n.start) out.push_back(n); }
        }
    }
    std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.start < b.start; });
    return out;
}

} // namespace orch
