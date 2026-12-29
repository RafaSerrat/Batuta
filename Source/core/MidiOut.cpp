// The final result as a Standard MIDI File (format 1, 960 ticks per beat): a track
// per output with every note Batuta plays and its controllers (mod wheel, expression,
// sustain pedal), and the articulation changes (key switches, UACC / CC values, program
// changes) unless you choose a clean file (Plan::exportSwitches).
#include "Music.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace bt {
namespace {
struct Track {
    std::vector<uint8_t> d;
    uint32_t last = 0;
    void delta(uint32_t t) {
        uint32_t v = t - std::min(t, last); last = std::max(last, t);
        uint8_t buf[5]; int n = 0;
        buf[n++] = (uint8_t) (v & 0x7f);
        while (v >>= 7) buf[n++] = (uint8_t) ((v & 0x7f) | 0x80);
        while (n) d.push_back(buf[--n]);
    }
    void meta(uint32_t t, uint8_t type, const std::string& s) { delta(t); d.push_back(0xff); d.push_back(type); d.push_back((uint8_t) std::min<size_t>(127, s.size())); d.insert(d.end(), s.begin(), s.begin() + (long) std::min<size_t>(127, s.size())); }
    void ev(uint32_t t, uint8_t a, uint8_t b, uint8_t c) { delta(t); d.push_back(a); d.push_back(b); if ((a & 0xF0) != 0xC0 && (a & 0xF0) != 0xD0) d.push_back(c); }
    void end(uint32_t t) { delta(t); d.push_back(0xff); d.push_back(0x2f); d.push_back(0); }
};
void be32(std::vector<uint8_t>& o, uint32_t v) { for (int s = 24; s >= 0; s -= 8) o.push_back((uint8_t) (v >> s)); }
}

std::vector<uint8_t> writeOutputsMidi(const Doc& doc, const std::vector<int>& outputs, const std::vector<OutputScore>& scores, double from, double to) {
    const int ppq = 960;
    const bool ranged = to > from;
    auto tick = [&] (double beat) { return (uint32_t) std::max(0.0, std::round((beat - from) * ppq)); };
    std::vector<Track> tracks;
    // ---- the conductor track: tempo, time signature, chords as markers
    {
        Track t;
        t.meta(0, 0x03, doc.song.title);
        auto tempo = [&] (uint32_t at, double bpm) {
            const uint32_t us = (uint32_t) std::lround(60000000.0 / std::max(20.0, bpm));
            t.delta(at); t.d.insert(t.d.end(), {0xff, 0x51, 0x03, (uint8_t) (us >> 16), (uint8_t) (us >> 8), (uint8_t) us});
        };
        // the tempo map: your tempo changes (ramps in small steps), an ending's ritardando, or a
        // gentle ritardando over the last bars like a conductor would take it
        const TempoMap tm(doc.song, &doc.plan);
        const double endBeat = doc.song.length();
        const bool oldRit = doc.plan.ritExport && doc.plan.ending == 0 && doc.song.bars >= 4 && (!ranged || to >= endBeat - 1e-6);
        const double rs = doc.song.barStart(std::max(0, doc.song.bars - 2));
        auto bpmHere = [&] (double b) {
            double v = tm.bpm(b);
            if (oldRit && b >= rs) { const double x = (b - rs) / std::max(0.5, endBeat - rs); v *= 1.0 - 0.18 * std::pow(std::clamp(x, 0.0, 1.0), 1.6); }
            return v;
        };
        std::vector<std::pair<double, double>> rit;   // beat, bpm: every change
        double cur = bpmHere(ranged ? from : 0);
        tempo(0, cur);
        for (double b = (ranged ? from : 0) + 0.25; b < (ranged ? to : endBeat) - 1e-6; b += 0.25) {
            const double v = bpmHere(b);
            if (std::abs(v - cur) > 0.05) { rit.push_back({b, v}); cur = v; }
        }
        // time signatures
        int den = 2; for (int v = doc.song.den; v > 1; v >>= 1) ++den; den -= 2;
        auto sigAt = [&] (uint32_t at, int num, int dd) { int p2 = 0; for (int v = dd; v > 1; v >>= 1) ++p2; t.delta(at); t.d.insert(t.d.end(), {0xff, 0x58, 0x04, (uint8_t) num, (uint8_t) p2, 24, 8}); };
        if (!ranged || from < 1e-6) { t.delta(0); t.d.insert(t.d.end(), {0xff, 0x58, 0x04, (uint8_t) doc.song.num, (uint8_t) den, 24, 8}); }
        else sigAt(0, doc.song.numAt(doc.song.barAt(from + 1e-6)), doc.song.denAt(doc.song.barAt(from + 1e-6)));
        for (auto& m : doc.song.meter) { const double b = doc.song.barStart(m.bar); if (!ranged || (b > from + 1e-6 && b < to)) rit.push_back({b, -(double) (m.num * 100 + m.den)}); }
        std::sort(rit.begin(), rit.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
        size_t ri = 0;
        auto ritUntil = [&] (double beat) {
            for (; ri < rit.size() && rit[ri].first <= beat + 1e-9; ++ri) {
                if (ranged && rit[ri].first < from) continue;
                if (rit[ri].second < 0) { const int code = (int) -rit[ri].second; sigAt(tick(rit[ri].first), code / 100, code % 100); }
                else tempo(tick(rit[ri].first), rit[ri].second);
            }
        };
        for (auto& c : doc.song.chords) {
            if (!c.chord.valid() || c.name.empty()) continue;
            if (ranged && (c.start < from - 1e-6 || c.start >= to)) continue;
            ritUntil(c.start);
            t.meta(tick(c.start), 0x06, c.name);
        }
        ritUntil(1e18);
        t.end(tick(ranged ? to : doc.song.length()));
        tracks.push_back(t);
    }
    // ---- one track per output
    for (size_t k = 0; k < outputs.size() && k < scores.size(); ++k) {
        const int o = outputs[k];
        Track t;
        // 1.71.2: a negative number is a second track (-1: the first): its instrument's name and " 2"
        if (o < 0) { const int par = -o - 1 < kDupTracks ? doc.dupOf[(size_t) (-o - 1)] : -1; t.meta(0, 0x03, (par >= 0 ? outputAt(doc, par).track : std::string("Second track")) + " 2"); }
        else t.meta(0, 0x03, outputAt(doc, o).track);
        struct E { uint32_t at; int order; uint8_t a, b, c; };
        std::vector<E> evs;
        std::map<int, int> lastBefore;   // controller -> value before the range starts
        const bool withSwitches = doc.plan.exportSwitches;
        const Event* switchBefore = nullptr;   // the articulation in force where the range starts
        for (auto& e : scores[k].events) {
            const bool isSwitch = e.sw || e.kind == (uint8_t) EvKind::Switch || e.kind == (uint8_t) EvKind::Program;
            if (isSwitch && !withSwitches) continue;   // a clean file: no articulation changes
            const uint8_t ch = (uint8_t) (e.chan & 0x0f);
            if (isSwitch) {   // the articulation changes: key switches, a CC value, a program change, before the notes
                if (ranged && e.start < from - 1e-6) { switchBefore = &e; continue; }
                if (ranged && e.start >= to) continue;
                const uint32_t at = tick(std::max(0.0, e.start));
                if (e.kind == (uint8_t) EvKind::Switch) {
                    evs.push_back({at, 1, (uint8_t) (0x90 | ch), e.data1, std::max<uint8_t>(1, e.data2)});
                    evs.push_back({at + std::max<uint32_t>(1, (uint32_t) std::lround(std::max(0.02, e.len) * ppq)), 0, (uint8_t) (0x80 | ch), e.data1, 0});
                } else if (e.kind == (uint8_t) EvKind::Program) evs.push_back({at, 1, (uint8_t) (0xC0 | ch), e.data1, 0});
                else evs.push_back({at, 1, (uint8_t) (0xB0 | ch), e.data1, e.data2});
                continue;
            }
            if (e.kind == (uint8_t) EvKind::CC) {
                if (ranged && e.start < from - 1e-9) { lastBefore[e.data1] = e.data2; continue; }
                if (ranged && e.start >= to) continue;
                evs.push_back({tick(e.start), 1, (uint8_t) (0xB0 | ch), e.data1, e.data2});
            } else {
                if (ranged && (e.start < from - 1e-6 || e.start >= to)) continue;
                const double end = ranged ? std::min(e.start + e.len, to) : e.start + e.len;
                evs.push_back({tick(e.start), 2, (uint8_t) (0x90 | ch), e.data1, std::max<uint8_t>(1, e.data2)});
                evs.push_back({std::max(tick(e.start) + 1, tick(end)), 0, (uint8_t) (0x80 | ch), e.data1, 0});
            }
        }
        for (auto& [cc, v] : lastBefore) evs.push_back({0, 1, 0xB0, (uint8_t) cc, (uint8_t) v});
        if (switchBefore) {   // the articulation in force where the range starts
            const auto& e = *switchBefore; const uint8_t ch = (uint8_t) (e.chan & 0x0f);
            if (e.kind == (uint8_t) EvKind::Switch) { evs.push_back({0, 1, (uint8_t) (0x90 | ch), e.data1, std::max<uint8_t>(1, e.data2)}); evs.push_back({1, 0, (uint8_t) (0x80 | ch), e.data1, 0}); }
            else if (e.kind == (uint8_t) EvKind::Program) evs.push_back({0, 1, (uint8_t) (0xC0 | ch), e.data1, 0});
            else evs.push_back({0, 1, (uint8_t) (0xB0 | ch), e.data1, e.data2});
        }
        std::stable_sort(evs.begin(), evs.end(), [] (const E& a, const E& b) { return a.at != b.at ? a.at < b.at : a.order < b.order; });
        uint32_t lastT = 0;
        for (auto& e : evs) { t.ev(e.at, e.a, e.b, e.c); lastT = std::max(lastT, e.at); }
        t.end(std::max(lastT, tick(ranged ? to : doc.song.length())));
        tracks.push_back(t);
    }
    std::vector<uint8_t> out = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1};
    out.push_back((uint8_t) (tracks.size() >> 8)); out.push_back((uint8_t) tracks.size());
    out.push_back((uint8_t) (ppq >> 8)); out.push_back((uint8_t) (ppq & 0xff));
    for (auto& t : tracks) { out.insert(out.end(), {'M', 'T', 'r', 'k'}); be32(out, (uint32_t) t.d.size()); out.insert(out.end(), t.d.begin(), t.d.end()); }
    return out;
}

} // namespace bt
