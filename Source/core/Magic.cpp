// 1.75: MAGIC PIANO. Your piano part split into voices you choose note by note, each voice played by the instruments you
// pick, in a rhythm from a library (held as you played, pulses, accented 16ths, gallops, syncopations, ostinatos,
// arpeggios, dance accompaniments, tremolo). The rhythm restarts each bar; a new chord between the pattern's hits is
// struck when it comes. The notes it writes keep their lengths (Batuta's articulation reads them as written).
#include "Music.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace bt {

namespace {
// a hit: where in the cycle, how long (-1: up to the next hit), how strong (0 soft, 1 normal, 2 accent), what it plays
// (pick: 0 the chord, 1 the bass only, 2 the chord without the bass)
RHit H(double at, double len, int acc = 1, int pick = 0) { return {at, len, acc, pick}; }
std::vector<RHit> even(double cycle, double step, double len, std::vector<int> acc = {}) {
    std::vector<RHit> v; int i = 0;
    for (double t = 0; t < cycle - 1e-9; t += step, ++i) v.push_back(H(t, len, acc.empty() ? 1 : acc[(size_t) i % acc.size()]));
    return v;
}
// accented 16ths from groups (3+3+2...): the first of each group accented
std::vector<RHit> groups16(std::vector<int> g, double len = 0.18) {
    std::vector<RHit> v; double t = 0;
    for (int n : g) for (int i = 0; i < n; ++i) { v.push_back(H(t, len, i == 0 ? 2 : 0)); t += 0.25; }
    return v;
}
std::vector<RhythmPattern> make() {
    std::vector<RhythmPattern> P;
    auto add = [&] (const char* group, const char* name, const char* says, double cycle, std::vector<RHit> hits, int pick = 0) {
        RhythmPattern p; p.group = group; p.name = name; p.says = says; p.cycle = cycle; p.hits = std::move(hits); p.pick = pick; P.push_back(p);
    };
    add("As you played", "As you played", "Your notes, exactly as you played them", 0, {});
    // held
    add("Held", "Held, struck again each bar", "Each chord held; struck again at every bar line", -1, {H(0, -1, 1)});
    add("Held", "Held, struck again each half bar", "Each chord held; struck again every half bar", 2, {H(0, -1, 1)});
    add("Held", "Struck on every beat, held", "A chord on every beat, held to the next", 1, {H(0, -1, 1)});
    // pulses
    add("Pulses", "Half notes", "", 2, {H(0, 1.8)});
    add("Pulses", "Quarter notes", "", 1, {H(0, 0.6)});
    add("Pulses", "8ths", "", 1, even(1, 0.5, 0.3, {1, 0}));
    add("Pulses", "8ths, accent on each beat", "", 1, even(1, 0.5, 0.3, {2, 0}));
    add("Pulses", "16ths", "", 1, even(1, 0.25, 0.17, {1, 0, 0, 0}));
    add("Pulses", "8th triplets", "", 1, even(1, 1.0 / 3, 0.22, {1, 0, 0}));
    add("Pulses", "16th triplets", "", 1, even(1, 1.0 / 6, 0.12, {1, 0, 0, 0, 0, 0}));
    // accented 16ths (cross-rhythms)
    add("Accented 16ths", "16ths, accent every 3rd (3+3+3+3+2+2)", "Accents every third 16th, evened out at the end of the bar", 4, groups16({3, 3, 3, 3, 2, 2}));
    add("Accented 16ths", "16ths 3+3+2 (each half bar)", "", 2, groups16({3, 3, 2}));
    add("Accented 16ths", "16ths 2+3+3", "", 2, groups16({2, 3, 3}));
    add("Accented 16ths", "16ths 3+3+3+3+4", "", 4, groups16({3, 3, 3, 3, 4}));
    add("Accented 16ths", "16ths 5+5+6", "", 4, groups16({5, 5, 6}));
    add("Accented 16ths", "16ths, accents on the off-beats", "", 1, {H(0, 0.17, 0), H(0.25, 0.17, 0), H(0.5, 0.17, 2), H(0.75, 0.17, 0)});
    add("Accented 16ths", "16ths, accents on the e and the a", "", 1, {H(0, 0.17, 0), H(0.25, 0.17, 2), H(0.5, 0.17, 0), H(0.75, 0.17, 2)});
    add("Accented 16ths", "16ths, accents on 1, 2& and 4", "A driving film ostinato", 4, [] { auto v = even(4, 0.25, 0.17, {0}); for (double a : {0.0, 1.5, 3.0}) for (auto& h : v) if (std::abs(h.at - a) < 1e-6) h.acc = 2; return v; }());
    add("Accented 16ths", "16ths growing through the bar", "Soft at the start of the bar, louder each beat", 4, [] { auto v = even(4, 0.25, 0.17, {0}); for (auto& h : v) h.acc = h.at < 1 ? 0 : h.at < 3 ? 1 : 2; return v; }());
    add("Accented 16ths", "8ths 3+3+2", "Accents on 1, the and of 2, and 4", 4, [] { auto v = even(4, 0.5, 0.3, {0}); for (double a : {0.0, 1.5, 3.0}) for (auto& h : v) if (std::abs(h.at - a) < 1e-6) h.acc = 2; return v; }());
    // gallops and dotted
    add("Gallops", "Gallop (8th, two 16ths)", "", 1, {H(0, 0.35, 2), H(0.5, 0.17, 0), H(0.75, 0.17, 0)});
    add("Gallops", "Reverse gallop (two 16ths, 8th)", "", 1, {H(0, 0.17, 2), H(0.25, 0.17, 0), H(0.5, 0.35, 1)});
    add("Gallops", "Triplet gallop (quarter, 8th triplet)", "", 1, {H(0, 0.55, 2), H(2.0 / 3, 0.25, 0)});
    add("Gallops", "Dotted (dotted 8th, 16th)", "", 1, {H(0, 0.55, 2), H(0.75, 0.2, 0)});
    add("Gallops", "Scotch snap (16th, dotted 8th)", "", 1, {H(0, 0.18, 2), H(0.25, 0.55, 1)});
    // syncopations
    add("Syncopations", "Tresillo (3+3+2)", "Chords on 1, the and of 2, and 4", 4, {H(0, 1.2, 2), H(1.5, 1.2, 2), H(3, 0.8, 2)});
    add("Syncopations", "Charleston", "1 and the and of 2", 4, {H(0, 1.2, 2), H(1.5, 0.4, 2)});
    add("Syncopations", "Off-beats (the ands)", "", 1, {H(0.5, 0.3, 1)});
    add("Syncopations", "Pushes (anticipating 1 and 3)", "Chords on the and of 2 and of 4, held over", 4, {H(1.5, 1.4, 2), H(3.5, 1.4, 2)});
    add("Syncopations", "Habanera (tango)", "", 2, {H(0, 0.6, 2), H(0.75, 0.2, 0), H(1, 0.4, 1), H(1.5, 0.4, 1)});
    add("Syncopations", "Son clave 3-2", "Over two bars", 8, {H(0, 0.4, 2), H(1.5, 0.4, 2), H(3, 0.4, 2), H(5, 0.4, 2), H(6, 0.4, 2)});
    add("Syncopations", "Bossa", "Over two bars", 8, {H(0, 0.4, 2), H(1.5, 0.4, 2), H(3, 0.4, 2), H(5, 0.4, 2), H(6.5, 0.4, 2)});
    // film ostinatos
    add("Ostinatos", "Heartbeat", "Two quick hits at the start of each half bar", 2, {H(0, 0.25, 2), H(0.375, 0.25, 1)});
    add("Ostinatos", "Driving 8ths, accents on 1 and 3", "", 2, even(2, 0.5, 0.3, {2, 0, 0, 0}));
    add("Ostinatos", "Spiccato 16ths, accent on each beat", "", 1, even(1, 0.25, 0.14, {2, 0, 0, 0}));
    add("Ostinatos", "Pulse with a push (8ths, accent on the and of 4)", "", 4, [] { auto v = even(4, 0.5, 0.3, {0}); v[0].acc = 2; v[7].acc = 2; return v; }());
    // arpeggios
    add("Arpeggios", "Arpeggio up, 8ths", "", 1, even(1, 0.5, 0.45), 1);
    add("Arpeggios", "Arpeggio down, 8ths", "", 1, even(1, 0.5, 0.45), 2);
    add("Arpeggios", "Arpeggio up and down, 8ths", "", 1, even(1, 0.5, 0.45), 3);
    add("Arpeggios", "Arpeggio up, 16ths", "", 1, even(1, 0.25, 0.23), 1);
    add("Arpeggios", "Arpeggio up and down, 16ths", "", 1, even(1, 0.25, 0.23), 3);
    add("Arpeggios", "Broken (low, high, middle, high), 8ths", "", 2, even(2, 0.5, 0.45), 5);
    add("Arpeggios", "Alberti, 16ths", "Low, high, middle, high", 1, even(1, 0.25, 0.23), 5);
    add("Arpeggios", "Arpeggio up, 8th triplets", "", 1, even(1, 1.0 / 3, 0.3), 1);
    // dance and accompaniment
    add("Accompaniment", "Oom-pah (bass on the beat, chord on the and)", "", 1, {H(0, 0.4, 1, 1), H(0.5, 0.3, 0, 2)});
    add("Accompaniment", "March (bass on 1 and 3, chord on 2 and 4)", "", 2, {H(0, 0.8, 1, 1), H(1, 0.6, 0, 2)});
    add("Accompaniment", "Waltz (bass on 1, chord on 2 and 3)", "In 3/4", 3, {H(0, 0.9, 1, 1), H(1, 0.6, 0, 2), H(2, 0.6, 0, 2)});
    add("Accompaniment", "Bass and held chord", "The bass struck on each beat, the chord held", 1, {H(0, 0.5, 1, 1), H(0, -1, 0, 2)});
    // tremolo
    add("Tremolo", "Measured tremolo, 16ths", "", 1, even(1, 0.25, 0.25, {1, 0, 0, 0}));
    add("Tremolo", "Measured tremolo, 32nds", "", 0.5, even(0.5, 0.125, 0.125, {1, 0, 0, 0}));
    return P;
}
}   // namespace

const std::vector<RhythmPattern>& rhythmPatterns() { static const auto p = make(); return p; }

std::vector<SNote> renderPattern(const Song& s, const std::vector<SNote>& notes, int pattern, double t0, double t1) {
    const auto& P = rhythmPatterns();
    if (pattern <= 0 || pattern >= (int) P.size() || notes.empty()) return notes;
    return renderRhythm(s, notes, P[(size_t) pattern], t0, t1, true);
}
std::vector<SNote> renderRhythm(const Song& s, const std::vector<SNote>& notesIn, const RhythmPattern& pt, double t0, double t1, bool colourNotes, const std::vector<int>* livePcs) {
    if (notesIn.empty() || pt.hits.empty()) return notesIn;
    // 1.84.6, the ideas' rule: a chord you let go of before the bar ends still plays its rhythm to the end of the bar (your
    // report of 20 Dec 19:23: the orchestration's rhythms stopped where your held chords did, a beat or two early). Up to the
    // next note you play, never past these bars. Live, your hands decide (what you hold plays)
    std::vector<SNote> notes = notesIn;
    if (!livePcs) {
        // where the voice falls silent inside a bar: the notes let go just before (a chord let go of a little unevenly) hold on
        // to the bar's end, or to the next note you play. A note let go of while others still sound stays as it is
        std::vector<std::pair<double, double>> iv; for (auto& n : notesIn) iv.push_back({n.start, n.start + n.len});
        std::sort(iv.begin(), iv.end());
        std::vector<std::pair<double, double>> un;
        for (auto& x : iv) { if (!un.empty() && x.first <= un.back().second + 1e-4) un.back().second = std::max(un.back().second, x.second); else un.push_back(x); }
        for (size_t k = 0; k < un.size(); ++k) {
            const double g0 = un[k].second;
            const int bar = s.barAt(g0 - 1e-4 + 1e-6);
            const double be = std::min(s.barStart(bar + 1), t1);
            if (g0 >= be - 1e-3) continue;
            const double until = std::min(be, k + 1 < un.size() ? un[k + 1].first : be);
            if (until <= g0 + 1e-3) continue;
            for (auto& n : notes) { const double e = n.start + n.len; if (e > g0 - 0.25 - 1e-6 && e <= g0 + 1e-6 && n.start < g0) n.len = until - n.start; }
        }
    }
    // the held chords: stretches where the same notes sound
    std::set<double> cuts {t0, t1};
    for (auto& n : notes) { if (n.start > t0 && n.start < t1) cuts.insert(n.start); const double e = n.start + n.len; if (e > t0 && e < t1) cuts.insert(e); }
    struct Seg { double a, b; std::vector<int> pitches; int vel; };
    std::vector<Seg> segs;
    for (auto it = cuts.begin(); std::next(it) != cuts.end(); ++it) {
        const double a = *it, b = *std::next(it);
        if (b - a < 1e-4) continue;
        Seg g{a, b, {}, 0};
        for (auto& n : notes) if (n.start <= a + 1e-6 && n.start + n.len > a + 1e-6) { g.pitches.push_back(n.pitch); g.vel = std::max(g.vel, n.vel); }
        std::sort(g.pitches.begin(), g.pitches.end()); g.pitches.erase(std::unique(g.pitches.begin(), g.pitches.end()), g.pitches.end());
        if (g.pitches.empty()) { segs.push_back(g); continue; }
        if (!segs.empty() && segs.back().pitches == g.pitches && std::abs(segs.back().b - a) < 1e-6) { segs.back().b = b; segs.back().vel = std::max(segs.back().vel, g.vel); continue; }
        segs.push_back(g);
    }
    // the pattern's hits, bar by bar
    struct Hit { double t, len; int acc, pick, idx; const std::vector<int>* shape = nullptr; };
    std::vector<Hit> hits;
    int idx = 0;
    const int nb = pt.cycle <= -1.5 ? (int) std::lround(-pt.cycle) : 1;   // 1.77: a grid of 2 bars repeats every 2 bars (from where these bars start)
    for (int bar = std::max(0, s.barAt(t0 + 1e-6)); bar < 100000; bar += nb) {
        const double b0 = s.barStart(bar); double bl = 0; for (int q = 0; q < nb; ++q) bl += s.barLen(bar + q);
        if (b0 >= t1 - 1e-9) break;
        const double cyc = pt.cycle < 0 ? bl : pt.cycle;
        for (double c0 = b0; c0 < b0 + bl - 1e-9; c0 += cyc)
            for (auto& h : pt.hits) {
                const double t = c0 + h.at;
                if (t >= b0 + bl - 1e-9 || t < t0 - 1e-9 || t >= t1 - 1e-9) continue;
                hits.push_back({t, h.len, h.acc, h.pick, idx++, &h.shape});
            }
    }
    std::sort(hits.begin(), hits.end(), [] (const Hit& x, const Hit& y) { return x.t < y.t || (x.t == y.t && x.pick < y.pick); });
    std::vector<SNote> out;
    auto emit = [&] (const Seg& g, const Hit& h, double nextT) {
        std::vector<int> ps;
        std::vector<int> pv = g.pitches;
        if (!colourNotes && !livePcs) if (const ChordSpan* cs = s.chordAt(h.t + 1e-6); cs && cs->chord.valid()) {   // 1.77: root, 3rd and 5th only
            auto pcs = orch::chordPcs(cs->chord); if (pcs.size() > 3) pcs.resize(3);
            std::vector<int> kept; for (int q : pv) if (std::find(pcs.begin(), pcs.end(), ((q % 12) + 12) % 12) != pcs.end()) kept.push_back(q);
            if (!kept.empty()) pv = kept;
        }
        if (pt.pick == 1 || pt.pick == 2 || pt.pick == 3 || pt.pick == 5) {   // 1.80: an arpeggio goes over the whole chord (from this voice's lowest note, an octave up), not only the notes of this voice
            std::vector<int> pcs;
            if (livePcs) pcs = *livePcs;
            else if (const ChordSpan* cs = s.chordAt(h.t + 1e-6); cs && cs->chord.valid()) pcs = orch::chordPcs(cs->chord);
            if (!colourNotes && pcs.size() > 3) pcs.resize(3);
            if (!pcs.empty() && !pv.empty()) {
                const int lo = pv.front(), hi = std::max(pv.back(), lo + 12);
                std::vector<int> lad;
                for (int q = lo; q <= hi && q <= 127; ++q) if (std::find(pcs.begin(), pcs.end(), q % 12) != pcs.end() || std::find(pv.begin(), pv.end(), q) != pv.end()) lad.push_back(q);
                if (lad.size() > pv.size()) pv = lad;
            }
        }
        const auto& p = pv; const int n = (int) p.size();
        if (pt.pick == 6 && h.shape && !h.shape->empty()) {   // 1.77: your figure's shape, as steps up this chord (from your voice's lowest note)
            std::vector<int> pcs;
            if (livePcs) pcs = *livePcs;   // 1.78 live: the chord you hold
            else if (const ChordSpan* cs = s.chordAt(h.t + 1e-6); cs && cs->chord.valid()) pcs = orch::chordPcs(cs->chord);
            if (pcs.empty()) for (int q : g.pitches) pcs.push_back(((q % 12) + 12) % 12);
            if (!colourNotes && pcs.size() > 3) pcs.resize(3);
            std::sort(pcs.begin(), pcs.end()); pcs.erase(std::unique(pcs.begin(), pcs.end()), pcs.end());
            std::vector<int> ladder;   // the chord's tones from the voice's lowest note up, four octaves
            const int base = g.pitches.front();
            for (int q = base - 11; q <= base + 48 && q <= 127; ++q) if (q >= 0 && std::find(pcs.begin(), pcs.end(), q % 12) != pcs.end()) ladder.push_back(q);
            size_t i0 = 0; for (size_t i = 0; i < ladder.size(); ++i) if (ladder[i] <= base) i0 = i;
            for (int r : *h.shape) if (!ladder.empty()) ps.push_back(ladder[std::min(ladder.size() - 1, i0 + (size_t) std::max(0, r))]);
            std::sort(ps.begin(), ps.end()); ps.erase(std::unique(ps.begin(), ps.end()), ps.end());
        } else
        switch (pt.pick) {
            case 1: ps = {p[(size_t) (h.idx % n)]}; break;
            case 2: ps = {p[(size_t) (n - 1 - h.idx % n)]}; break;
            case 3: { const int per = std::max(1, 2 * n - 2); int k = h.idx % per; if (k >= n) k = per - k; ps = {p[(size_t) std::clamp(k, 0, n - 1)]}; } break;
            case 5: { const int seq[4] = {0, n - 1, n / 2, n - 1}; ps = {p[(size_t) std::clamp(seq[h.idx % 4], 0, n - 1)]}; } break;
            default:
                if (h.pick == 1) ps = {p.front()};
                else if (h.pick == 3) ps = {p.back()};   // 1.77: the top note
                else if (h.pick == 2) ps = n > 1 ? std::vector<int>(p.begin() + 1, p.end()) : p;
                else ps = p;
        }
        double len = h.len < 0 ? nextT - h.t : h.len;
        len = std::max(0.05, std::min(len, g.b - h.t));
        const int vel = std::clamp(g.vel + (h.acc == 2 ? 14 : h.acc == 0 ? -12 : 0), 1, 127);
        for (int q : ps) { SNote x; x.start = h.t; x.len = len; x.pitch = q; x.vel = vel; out.push_back(x); }
    };
    for (size_t si = 0; si < segs.size(); ++si) {
        const auto& g = segs[si];
        if (g.pitches.empty()) continue;
        bool any = false;
        for (size_t hi = 0; hi < hits.size(); ++hi) {
            const auto& h = hits[hi];
            if (h.t < g.a - 1e-6 || h.t >= g.b - 1e-6) continue;
            if (!any && h.t > g.a + 1e-3) {   // the chord came between hits: struck when it comes
                Hit first = h; first.t = g.a; first.acc = 1; first.pick = 0; first.len = h.len < 0 ? -1 : std::min(h.len, h.t - g.a);
                if (h.t - g.a > 0.12) emit(g, first, h.t);
            }
            any = true;
            double nextT = g.b; for (size_t k = hi + 1; k < hits.size(); ++k) if (hits[k].t > h.t + 1e-6) { nextT = std::min(nextT, hits[k].t); break; }
            emit(g, h, nextT);
        }
        if (!any) { Hit first{g.a, -1, 1, 0, 0}; emit(g, first, g.b); }   // no hit inside it: held
    }
    std::sort(out.begin(), out.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start || (a.start == b.start && a.pitch > b.pitch); });
    return out;
}

// ---------------------------------------------------------------- 1.77 YOUR RHYTHM GRID
void gridBeats(const Song& s, int bar, int& beats, double& beatLen) {
    const int num = s.numAt(bar), den = s.denAt(bar);
    if (den == 8 && num % 3 == 0 && num >= 6) { beats = num / 3; beatLen = 1.5; return; }   // 6/8, 9/8, 12/8: dotted quarters
    beatLen = 4.0 / den; beats = std::max(1, num);
    if (den == 8) { beatLen = 0.5; }   // 5/8, 7/8: eighths
}
int gridSteps(const RGrid& g) { int n = 0; for (int d : g.divs) n += d == 33 ? 3 : std::max(0, d); return n; }
RGrid emptyGrid(int beats, double beatLen, int bars, int div) {
    (void) beatLen;
    RGrid g; g.bars = std::clamp(bars, 1, 2);
    g.divs.assign((size_t) (beats * g.bars), div);
    g.steps.assign((size_t) gridSteps(g), 0);
    g.shape.assign(g.steps.size(), {});
    return g;
}
// the steps' times in the grid (beats from its start) and lengths
static void stepTimes(const RGrid& g, double beatLen, std::vector<double>& at, std::vector<double>& len, std::vector<int>& sub, std::vector<int>& div) {
    double t = 0;
    for (size_t b = 0; b < g.divs.size(); ++b) {
        const int d = g.divs[b];
        if (d == 0) continue;   // inside a three-over-two
        const double span = d == 33 ? 2 * beatLen : beatLen;
        const int n = d == 33 ? 3 : d;
        for (int k = 0; k < n; ++k) { at.push_back(t + k * span / n); len.push_back(span / n); sub.push_back(k); div.push_back(d); }
        t += span;
    }
}
RhythmPattern gridToPattern(const RGrid& g, int beats, double beatLen) {
    (void) beats;
    RhythmPattern pt; pt.name = g.name.empty() ? "Your rhythm" : g.name; pt.group = "Yours";
    pt.cycle = g.bars >= 2 ? -2 : -1;
    pt.pick = g.pick == 3 ? 1 : g.pick == 4 ? 2 : g.pick == 5 ? 5 : g.pick == 6 ? 6 : 0;
    std::vector<double> at, len; std::vector<int> sub, div;
    stepTimes(g, beatLen, at, len, sub, div);
    const size_t n = std::min(at.size(), g.steps.size());
    for (size_t i = 0; i < n; ++i) {
        const int st = g.steps[i];
        if (st != 1 && st != 2) continue;
        double L = len[i];
        for (size_t j = i + 1; j < n && g.steps[j] == 3; ++j) L += len[j];   // held on through the ties
        RHit h; h.at = at[i]; h.len = std::max(0.05, L * (L > len[i] + 1e-6 ? 0.98 : 0.9)); h.acc = st == 2 ? 2 : 1;
        h.pick = g.pick == 1 ? 3 : g.pick == 2 ? 1 : 0;
        if (g.swing > 0 && (div[i] == 2 || div[i] == 4) && sub[i] % 2 == 1) { const double sh = len[i] * std::clamp(g.swing, 0, 60) / 100.0; h.at += sh; h.len = std::max(0.05, h.len - sh); }
        if (i < g.shape.size()) h.shape = g.shape[i];
        pt.hits.push_back(h);
    }
    return pt;
}
static int bestDiv(const std::vector<double>& offs, double beatLen) {
    // the plainest division that holds every offset in this beat
    for (int d : {1, 2, 4, 3, 6}) {
        bool ok = true;
        for (double o : offs) { const double q = o / (beatLen / d); if (std::abs(q - std::round(q)) > 0.18) { ok = false; break; } }
        if (ok) return d;
    }
    return 4;
}
RGrid presetToGrid(int pattern, int beats, double beatLen) {
    const auto& P = rhythmPatterns();
    RGrid g = emptyGrid(beats, beatLen, 1, 4);
    if (pattern <= 0 || pattern >= (int) P.size()) return g;
    const auto& pt = P[(size_t) pattern];
    g.name = pt.name;
    g.pick = pt.pick == 1 ? 3 : pt.pick == 2 ? 4 : pt.pick == 5 ? 5 : 0;
    const double bar = beats * beatLen;
    struct H { double t, len; int acc, pick; };
    std::vector<H> hs;
    const double cyc = pt.cycle < 0 ? bar : pt.cycle;
    for (double c0 = 0; c0 < bar - 1e-9; c0 += cyc) for (auto& h : pt.hits) { const double t = c0 + h.at; if (t < bar - 1e-9) hs.push_back({t, h.len, h.acc, h.pick}); }
    std::sort(hs.begin(), hs.end(), [] (const H& a, const H& b) { return a.t < b.t; });
    hs.erase(std::unique(hs.begin(), hs.end(), [] (const H& a, const H& b) { return std::abs(a.t - b.t) < 1e-6; }), hs.end());
    int picks1 = 0; for (auto& h : hs) picks1 += h.pick == 1 ? 1 : 0;
    if (g.pick == 0 && picks1 == (int) hs.size() && !hs.empty()) g.pick = 2;
    for (int b = 0; b < beats; ++b) {
        std::vector<double> offs; for (auto& h : hs) if (h.t >= b * beatLen - 1e-6 && h.t < (b + 1) * beatLen - 1e-6) offs.push_back(h.t - b * beatLen);
        g.divs[(size_t) b] = offs.empty() ? 1 : bestDiv(offs, beatLen);
    }
    g.steps.assign((size_t) gridSteps(g), 0); g.shape.assign(g.steps.size(), {});
    std::vector<double> at, len; std::vector<int> sub, div; stepTimes(g, beatLen, at, len, sub, div);
    for (size_t k = 0; k < hs.size(); ++k) {
        const auto& h = hs[k];
        size_t i = 0; double bd = 1e9; for (size_t j = 0; j < at.size(); ++j) if (std::abs(at[j] - h.t) < bd) { bd = std::abs(at[j] - h.t); i = j; }
        g.steps[i] = h.acc == 2 ? 2 : 1;
        const double next = k + 1 < hs.size() ? hs[k + 1].t : bar;
        const double L = h.len < 0 ? next - h.t : h.len;
        for (size_t j = i + 1; j < at.size() && at[j] < h.t + L - len[j] * 0.5 && at[j] < next - 1e-6; ++j) g.steps[j] = 3;
    }
    return g;
}
RGrid gridFromNotes(const Song& s, const std::vector<SNote>& fig) {
    RGrid g;
    if (fig.empty()) return g;
    double first = 1e18, last = -1e18; for (auto& n : fig) { first = std::min(first, n.start); last = std::max(last, n.start); }
    const int bar0 = s.barAt(first + 1e-6);
    int beats; double beatLen; gridBeats(s, bar0, beats, beatLen);
    const double b0 = s.barStart(bar0), barL = beats * beatLen;
    const int bars = last - b0 >= barL - 1e-6 ? 2 : 1;
    // onsets (chords: notes starting together), their loudness, their length
    struct On { double t, len; int vel; std::vector<int> pitches; };
    std::vector<On> ons;
    std::vector<SNote> f = fig; std::sort(f.begin(), f.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
    for (auto& n : f) {
        if (n.start - b0 >= bars * barL - 1e-6) break;
        if (!ons.empty() && n.start - ons.back().t < 0.06) { ons.back().pitches.push_back(n.pitch); ons.back().vel = std::max(ons.back().vel, n.vel); ons.back().len = std::max(ons.back().len, n.len); continue; }
        ons.push_back({n.start - b0, n.len, n.vel, {n.pitch}});
    }
    g = emptyGrid(beats, beatLen, bars, 4);
    for (int b = 0; b < beats * bars; ++b) {
        std::vector<double> offs; for (auto& o : ons) if (o.t >= b * beatLen - 0.06 && o.t < (b + 1) * beatLen - 0.06) offs.push_back(std::max(0.0, o.t - b * beatLen));
        g.divs[(size_t) b] = offs.empty() ? 1 : bestDiv(offs, beatLen);
    }
    g.steps.assign((size_t) gridSteps(g), 0); g.shape.assign(g.steps.size(), {});
    std::vector<double> at, len; std::vector<int> sub, div; stepTimes(g, beatLen, at, len, sub, div);
    std::vector<int> vels; for (auto& o : ons) vels.push_back(o.vel);
    std::sort(vels.begin(), vels.end()); const int med = vels.empty() ? 80 : vels[vels.size() / 2];
    // the shape: each note as steps up the chord that sounds there (its tones from the bottom, octave by octave)
    int lowest = 1 << 20;
    std::vector<std::vector<int>> ranks(ons.size());
    for (size_t k = 0; k < ons.size(); ++k) {
        const ChordSpan* cs = s.chordAt(b0 + ons[k].t + 1e-6);
        std::vector<int> pcs = cs && cs->chord.valid() ? orch::chordPcs(cs->chord) : std::vector<int> {};
        if (pcs.empty()) for (int q : ons[k].pitches) pcs.push_back(q % 12);
        std::sort(pcs.begin(), pcs.end()); pcs.erase(std::unique(pcs.begin(), pcs.end()), pcs.end());
        const int n = (int) pcs.size();
        for (int q : ons[k].pitches) {
            // the chord tone at or just below the note
            int best = 0, bestPitch = -1000;
            for (int oct = -1; oct <= 11; ++oct) for (int i = 0; i < n; ++i) { const int cand = oct * 12 + pcs[(size_t) i]; if (cand <= q && cand > bestPitch) { bestPitch = cand; best = oct * n + i; } }
            ranks[k].push_back(best); lowest = std::min(lowest, best);
        }
    }
    for (size_t k = 0; k < ons.size(); ++k) {
        size_t i = 0; double bd = 1e9; for (size_t j = 0; j < at.size(); ++j) if (std::abs(at[j] - ons[k].t) < bd) { bd = std::abs(at[j] - ons[k].t); i = j; }
        g.steps[i] = ons[k].vel >= med + 12 ? 2 : 1;
        std::vector<int> r = ranks[k]; for (int& x : r) x -= lowest; std::sort(r.begin(), r.end()); r.erase(std::unique(r.begin(), r.end()), r.end());
        g.shape[i] = r;
        const double next = k + 1 < ons.size() ? ons[k + 1].t : bars * barL;
        for (size_t j = i + 1; j < at.size() && at[j] < ons[k].t + ons[k].len - len[j] * 0.5 && at[j] < next - 1e-6; ++j) g.steps[j] = 3;
    }
    g.pick = 6; g.on = true; g.name = "Your figure";
    return g;
}
std::vector<SNote> renderCell(const Song& s, const std::vector<SNote>& notes, const OrchCell& c, double t0, double t1, const std::vector<int>* livePcs) {
    if (c.grid.on && !c.grid.steps.empty()) {
        int beats; double bl; gridBeats(s, s.barAt(t0 + 1e-6), beats, bl);
        return renderRhythm(s, notes, gridToPattern(c.grid, beats, bl), t0, t1, c.grid.colour, livePcs);
    }
    const auto& P = rhythmPatterns();
    if (c.pattern <= 0 || c.pattern >= (int) P.size() || notes.empty()) return notes;
    return renderRhythm(s, notes, P[(size_t) c.pattern], t0, t1, true, livePcs);
}

}   // namespace bt
