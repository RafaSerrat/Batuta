// Keys, chords and sections, using Sonotation's harmony engine.
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include "Music.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>
#include <iterator>
#include <array>
#include <map>

namespace bt {

static orch::Grid gridOf(const Song& s) {
    orch::Grid g; g.bpm = s.bpm; g.num = s.num; g.den = s.den; g.changes = s.meter; return g;
}
static double secOf(const Song& s, double beat) { return beat * 60.0 / std::max(1.0, s.bpm); }
static double beatOf(const Song& s, double sec) { return sec * std::max(1.0, s.bpm) / 60.0; }

std::string keyText(int tonic, int mode) { return tonic < 0 ? std::string("\xe2\x80\x94") : orch::keyLabel(tonic, mode); }

std::string chordLabel(const orch::Chord& c, int tonic, int mode) {
    if (!c.valid()) return {};
    return orch::chordName(c, orch::prefersFlats(std::max(0, tonic), std::max(0, mode)));
}

// ---------------------------------------------------------------- chord names
bool parseChordName(const std::string& in, orch::Chord& out) {
    std::string s = in;
    auto replaceAll = [&] (const std::string& a, const std::string& b) { size_t p; while ((p = s.find(a)) != std::string::npos) s.replace(p, a.size(), b); };
    replaceAll("\xe2\x99\xaf", "#"); replaceAll("\xe2\x99\xad", "b"); replaceAll("\xe2\x99\xae", "");
    if (s.empty()) return false;
    static const int base[7] = {9, 11, 0, 2, 4, 5, 7};   // A..G
    auto rootOf = [&] (const std::string& t, size_t& i) -> int {
        if (i >= t.size()) return -1;
        const char c = (char) std::toupper((unsigned char) t[i]);
        if (c < 'A' || c > 'G') return -1;
        int pc = base[c - 'A']; ++i;
        while (i < t.size() && (t[i] == '#' || t[i] == 'b')) { pc += t[i] == '#' ? 1 : -1; ++i; }
        return (pc % 12 + 12) % 12;
    };
    size_t i = 0;
    const int root = rootOf(s, i);
    if (root < 0) return false;
    std::string rest = s.substr(i), bassPart;
    const size_t slash = rest.rfind('/');
    if (slash != std::string::npos) { bassPart = rest.substr(slash + 1); rest = rest.substr(0, slash); }
    int bass = -1;
    if (!bassPart.empty()) { size_t j = 0; bass = rootOf(bassPart, j); if (j != bassPart.size()) { bass = -1; rest += "/" + bassPart; } }
    // the chord types, written the way Sonotation writes them
    const auto& types = orch::chordTypes();
    auto norm = [&] (std::string x) {
        std::string y;
        for (size_t k = 0; k < x.size(); ++k) {
            if ((unsigned char) x[k] == 0xe2 && k + 2 < x.size() && (unsigned char) x[k + 1] == 0x99) {
                y += (unsigned char) x[k + 2] == 0xaf ? '#' : (unsigned char) x[k + 2] == 0xad ? 'b' : ' '; k += 2; continue;
            }
            y += x[k];
        }
        return y;
    };
    int found = -1;
    for (size_t t = 0; t < types.size(); ++t) if (norm(types[t].suffix) == rest) { found = (int) t; break; }
    if (found < 0) {
        static const std::pair<const char*, const char*> aliases[] = {{"min", "m"}, {"-", "m"}, {"M7", "maj7"}, {"aug", "+"}, {"o", "dim"}, {"o7", "dim7"}, {"\xc3\xb8", "m7b5"}, {"sus", "sus4"}, {"maj", ""}};
        for (auto& a : aliases) if (rest == a.first) for (size_t t = 0; t < types.size(); ++t) if (norm(types[t].suffix) == a.second) found = (int) t;
    }
    if (found < 0) return false;
    out.root = root; out.type = found; out.bass = bass == root ? -1 : bass;
    return true;
}

// ---------------------------------------------------------------- analysis
static orch::HarmonyAnalysis harmonyOf(const Song& s, std::vector<orch::Note>& lead) {
    std::vector<orch::Note> all;
    // the chords are read from your chord lines (harmony, pads, bass): the tune, a second voice
    // and runs only count in bars where nothing else plays, so their passing notes never turn a
    // D into a D6 or an A into an Esus4
    std::vector<char> hasHarmony((size_t) s.bars + 1, 0);
    for (auto& l : s.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Pad || l.role == LineRole::Bass))
        for (auto& n : l.notes) for (int b = std::max(0, s.barAt(n.start + 1e-6)); b <= std::min(s.bars, s.barAt(std::max(n.start, n.start + n.len - 1e-3))); ++b) hasHarmony[(size_t) b] = 1;
    auto lineOnly = [] (LineRole r) { return r == LineRole::Melody || r == LineRole::SecondVoice || r == LineRole::Counter; };
    int voice = 0;
    for (auto& l : s.lines) {
        if (!l.on || l.role == LineRole::Flourish) { ++voice; continue; }   // 1.2: your runs never change the chords
        for (auto& n : l.notes) {
            if (lineOnly(l.role)) {
                const int b = std::clamp(s.barAt(n.start + 1e-6), 0, s.bars);
                if (hasHarmony[(size_t) b]) {
                    if (l.role == LineRole::Melody) { orch::Note o; o.start = secOf(s, n.start); o.end = secOf(s, n.start + n.len); o.pitch = n.pitch; o.amplitude = (float) n.vel / 127.0f; o.velocity = n.vel; o.voice = voice; o.id = n.id; lead.push_back(o); }
                    continue;
                }
            }
            orch::Note o; o.start = secOf(s, n.start); o.end = secOf(s, n.start + n.len); o.pitch = n.pitch;
            o.amplitude = (float) n.vel / 127.0f; o.velocity = n.vel; o.voice = voice; o.id = n.id;
            all.push_back(o);
            if (l.role == LineRole::Melody) lead.push_back(o);
        }
        ++voice;
    }
    std::sort(all.begin(), all.end(), [] (const orch::Note& a, const orch::Note& b) { return a.start < b.start; });
    const bool implied = lead.empty();   // 1.58
    if (lead.empty()) {   // no melody line: the top note of what's sounding
        for (auto& n : all) {
            bool top = true;
            for (auto& m : all) if (&m != &n && m.pitch > n.pitch && m.start < n.end - 0.02 && m.end > n.start + 0.02) { top = false; break; }
            if (top) lead.push_back(n);
        }
    }
    orch::HarmonyEdits ed;
    for (auto& k : s.keyEdits) {
        orch::KeySection ks; ks.startBar = k.startBar; ks.endBar = k.endBar; ks.tonic = k.tonic; ks.mode = k.mode; ks.confidence = 1; ks.userSet = true;
        ed.keys.push_back(ks);
    }
    ed.bars = s.bars;
    ed.impliedLead = implied;
    // 1.66: chords you play faster than two to a bar (your 16:08 report, bar 30: E minor, D minor, C, B diminished, a beat
    // each) were read two to a bar, so the playback played two chords where live played four. Where your chord lines
    // strike a new chord (two notes or more together, other notes than the chord before) on more than the two halves of
    // the bar, the bar is read at those attacks, to the half beat
    {
        struct Hit { double t; int pcs; int count; };
        std::vector<Hit> hits;
        for (auto& l : s.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Pad))
            for (auto& n : l.notes) hits.push_back({n.start, 1 << (n.pitch % 12), 1});
        std::sort(hits.begin(), hits.end(), [] (const Hit& a, const Hit& b) { return a.t < b.t; });
        std::vector<Hit> chords;   // notes struck together (within a sixteenth)
        for (auto& h : hits) {
            if (!chords.empty() && h.t - chords.back().t < 0.2) { chords.back().pcs |= h.pcs; chords.back().count++; }
            else chords.push_back(h);
        }
        std::map<int, std::vector<double>> at;   // bar -> where a new chord starts, in beats from the bar's start
        int prevPcs = 0;
        for (auto& c : chords) {
            if (c.count < 2) continue;
            const bool fresh = c.pcs != prevPcs; prevPcs = c.pcs;
            if (!fresh) continue;
            const int b = s.barAt(c.t + 0.3);   // played a little early: it belongs to the beat it leads into
            if (b < 0 || b >= s.bars) continue;
            const double pos = std::max(0.0, std::round((c.t - s.barStart(b)) * 2.0) / 2.0);
            if (pos < s.barLen(b) - 0.25) at[b].push_back(pos);
        }
        for (auto& [b, v] : at) {
            std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end());
            if (v.empty() || v.front() > 0.01) v.insert(v.begin(), 0.0);
            if (v.size() <= 2) continue;   // two chords a bar: read as before
            std::vector<int> halves;
            const double len = s.barLen(b);
            for (size_t i = 0; i < v.size(); ++i) {
                const double e = i + 1 < v.size() ? v[i + 1] : len;
                halves.push_back(std::max(1, (int) std::lround((e - v[i]) * 2.0)));
            }
            ed.split[b] = halves;
            // a chord struck a little before its beat is read from its beat (else its first moment colours the chord before)
            for (size_t i = 1; i < v.size(); ++i) {
                const double at = secOf(s, s.barStart(b) + v[i]), early = secOf(s, 0.3);
                for (auto& o : all) if (o.start < at && o.start > at - early && o.end > at) o.start = at;
            }
        }
        std::sort(all.begin(), all.end(), [] (const orch::Note& a, const orch::Note& b) { return a.start < b.start; });
    }
    return orch::analyseHarmony(all, lead, gridOf(s), ed);
}

// 1.72: each chord whose length you set takes its place, from its start to its end: chords Batuta found inside go,
// one that overlaps is cut back (or starts later). The chord is the one you set (chordEdits at its start)
void applyChordLengths(Song& s) {
    if (s.chordEnds.empty()) return;
    for (auto it = s.chordEnds.begin(); it != s.chordEnds.end(); ++it) {
        const double a = it->first / 1000.0, e = it->second;
        auto ce = s.chordEdits.find(it->first);
        if (ce == s.chordEdits.end() || e <= a + 1e-3 || a >= s.length() - 1e-6) continue;
        std::vector<ChordSpan> v;
        for (auto c : s.chords) {
            if (c.end <= a + 1e-6 || c.start >= e - 1e-6) { v.push_back(c); continue; }   // outside
            if (c.start < a - 1e-6) { ChordSpan l = c; l.end = a; v.push_back(l); }        // the part before
            if (c.end > e + 1e-6) { ChordSpan r = c; r.start = e; r.bar = s.barAt(e + 1e-6); v.push_back(r); }   // the part after
        }
        ChordSpan x; x.start = a; x.end = std::min(e, s.length()); x.bar = s.barAt(a + 1e-6); x.chord = ce->second; x.edited = true;
        v.push_back(x);
        std::sort(v.begin(), v.end(), [] (const ChordSpan& p, const ChordSpan& q) { return p.start < q.start; });
        s.chords = std::move(v);
    }
}
// ---------------------------------------------------------------- 1.72.1: your notes follow the chords you set
static bool harmonyLine(LineRole r) { return r == LineRole::Harmony || r == LineRole::Bass || r == LineRole::Pad || r == LineRole::Other; }
static const ChordSpan* chordIn(const std::vector<ChordSpan>& v, double t) {
    for (auto& c : v) if (t >= c.start - 1e-9 && t < c.end) return c.chord.valid() ? &c : nullptr;
    return nullptr;
}
static int fitPitch(int p, const orch::Chord& c, bool bass) {
    std::vector<int> pcs;
    if (bass) pcs.push_back(c.bass >= 0 ? c.bass : c.root); else pcs = orch::chordPcs(c);
    auto in = [&] (int q) { return std::find(pcs.begin(), pcs.end(), ((q % 12) + 12) % 12) != pcs.end(); };
    if (in(p)) return p;
    for (int d = 1; d <= 6; ++d) { if (in(p - d) && p - d >= 0) return p - d; if (in(p + d) && p + d <= 127) return p + d; }
    return p;
}
// 1.84.5: the bars you wrote in an instrument's close-up follow a new harmony too (a reharmonization, a corrected chord):
// each note under a chord that changed moves to the nearest note of the new chord (the lowest instrument's lowest note to
// its bass). Before, they kept their old notes and rubbed against the new chords. A tune instrument's notes stay (your rule:
// the melody as you wrote it), and the percussion's
void fitEditsToChords(Plan& p, const Song& s, const std::vector<ChordSpan>& before, double a, double b) {
    for (auto& e : p.edits) {
        if (!e.notes || isDrum(e.part) || e.part == Ti || e.part < 0 || e.part >= kParts) continue;
        const int si = sectionAt(p, e.bar);
        if (si >= 0 && si < (int) p.sections.size() && (p.sections[(size_t) si].cells[(size_t) e.part].group == 1 || p.sections[(size_t) si].cells[(size_t) e.part].role == Role::Melody)) continue;
        const double bs = s.barStart(e.bar);
        for (auto& n : e.list) {
            const double t = bs + n.start;
            if (t < a - 1e-6 || t >= b - 1e-6) continue;
            const ChordSpan* nc = chordIn(s.chords, t + 1e-4);
            const ChordSpan* oc = chordIn(before, t + 1e-4);
            if (!nc || !nc->chord.valid() || (oc && oc->chord == nc->chord)) continue;
            bool lowest = true; for (auto& m : e.list) if (std::abs(m.start - n.start) < 2e-3 && m.pitch < n.pitch) lowest = false;
            n.pitch = fitPitch(n.pitch, nc->chord, lowest && part(e.part).low < 48);
        }
    }
}
void fitNotesToChords(Song& s, const std::vector<ChordSpan>& before, double a, double b) {
    if (b <= a + 1e-6) return;
    std::vector<double> cuts {a, b};
    for (auto& c : s.chords) if (c.start > a + 1e-6 && c.start < b - 1e-6) cuts.push_back(c.start);
    std::sort(cuts.begin(), cuts.end());
    auto isCut = [&] (double t) { for (double c : cuts) if (std::abs(c - t) < 1e-6) return true; return false; };
    auto newStart = [&] (double t) { for (auto& c : s.chords) if (std::abs(c.start - t) < 1e-3) return true; return false; };
    auto oldStart = [&] (double t) { for (auto& c : before) if (std::abs(c.start - t) < 1e-3) return true; return false; };
    bool songTune = false; for (auto& l2 : s.lines) if (l2.on && l2.role == LineRole::Melody && !l2.notes.empty()) songTune = true;   // a song with no tune line: your melody is on top of your chords
    for (auto& l : s.lines) {
        if (!harmonyLine(l.role)) continue;
        const std::vector<SNote> orig = l.notes;
        auto lowestHere = [&] (const SNote& n) {   // the lowest of two or more notes you held there
            const double t = n.start + 0.02; int lo = 999, count = 0;
            for (auto& m : orig) if (m.start <= t && m.start + m.len > t) { lo = std::min(lo, m.pitch); ++count; }
            return count >= 2 && n.pitch == lo;
        };
        std::vector<SNote> out; out.reserve(orig.size() + 8);
        for (const auto& n : orig) {
            const double ns = n.start, ne = n.start + n.len;
            if (ne <= a + 1e-6 || ns >= b - 1e-6) { out.push_back(n); continue; }
            // 1.84.4, your rule: the melody stays as you wrote it. In a song with no tune line, the top of three or more notes you
            // hold (the melody on top of your piano part) keeps its notes; the chords under it follow the new harmony
            if (!songTune) { const double t = ns + 0.02; int hi = -1, cnt = 0; for (auto& m : orig) if (m.start <= t && m.start + m.len > t) { hi = std::max(hi, m.pitch); ++cnt; } if (cnt >= 3 && n.pitch == hi) { out.push_back(n); continue; } }
            const bool bass = l.role == LineRole::Bass || lowestHere(n);
            std::vector<double> pts {ns};
            for (double c : cuts) if (c > ns + 1e-6 && c < ne - 1e-6) pts.push_back(c);
            pts.push_back(ne);
            for (size_t k = 0; k + 1 < pts.size(); ++k) {
                SNote p = n; p.start = pts[k]; p.len = pts[k + 1] - pts[k];
                if (k > 0) p.id = s.nextId++;
                if (p.start >= a - 1e-6 && p.start < b - 1e-6) {
                    const ChordSpan* nc = chordIn(s.chords, p.start + 1e-4);
                    const ChordSpan* oc = chordIn(before, p.start + 1e-4);
                    if (nc && !(oc && oc->chord == nc->chord)) p.pitch = fitPitch(n.pitch, nc->chord, bass);
                }
                out.push_back(p);
            }
        }
        // the same note on both sides of a line that is no longer there (or of a cut that changed nothing): one note
        std::sort(out.begin(), out.end(), [] (const SNote& x, const SNote& y) { return x.pitch < y.pitch || (x.pitch == y.pitch && x.start < y.start); });
        std::vector<SNote> merged;
        for (auto& n : out) {
            if (!merged.empty()) {
                auto& m = merged.back();
                const double j = n.start, gap = j - (m.start + m.len);
                const bool inside = j > a - 1e-6 && j < b + 1e-6;
                const bool rejoin = m.pitch == n.pitch && std::abs(gap) < 1e-6 && isCut(j) && !newStart(j);   // a note we cut, its two halves the same again
                const bool lineGone = m.pitch == n.pitch && gap > -1e-6 && gap <= 0.25 && inside && oldStart(j) && !newStart(j);
                if (rejoin || lineGone) { m.len = n.start + n.len - m.start; continue; }
                if (m.pitch == n.pitch && std::abs(m.start - n.start) < 1e-6) { m.len = std::max(m.len, n.len); continue; }   // two of the same: one
            }
            merged.push_back(n);
        }
        std::sort(merged.begin(), merged.end(), [] (const SNote& x, const SNote& y) { return x.start < y.start || (x.start == y.start && x.pitch < y.pitch); });
        l.notes = std::move(merged);
    }
}
// 1.72: drag the line between chord `left` and the next one to `t` (beats): the left one ends there, the right one
// starts there. At the right one's end, the left one takes its place; at the left one's start, the right one takes its
bool setChordBoundary(Song& s, size_t left, double t) {
    if (left + 1 >= s.chords.size()) return false;
    const ChordSpan L = s.chords[left], R = s.chords[left + 1];
    if (std::abs(L.end - R.start) > 1e-3 || !L.chord.valid() || !R.chord.valid()) return false;
    t = std::clamp(t, L.start, R.end);
    if (std::abs(t - L.end) < 1e-6) return false;
    auto key = [] (double b) { return (long) std::lround(b * 1000); };
    auto unpin = [&] (double b) { s.chordEnds.erase(key(b)); };
    unpin(L.start); unpin(R.start);
    s.chordEdits.erase(key(R.start));
    if (t > L.start + 1e-6) { s.chordEdits[key(L.start)] = L.chord; s.chordEnds[key(L.start)] = t; }
    else s.chordEdits.erase(key(L.start));
    if (t < R.end - 1e-6) { s.chordEdits[key(t)] = R.chord; s.chordEnds[key(t)] = R.end; }
    const std::vector<ChordSpan> before = s.chords;
    analyse(s);
    fitNotesToChords(s, before, L.start, R.end);   // 1.72.1: your notes too
    analyse(s);
    return true;
}
// 1.72: the lengths Batuta finds again in these bars (the chords you corrected stay)
void clearChordLengths(Song& s, int fromBar, int toBar) {
    const double a = s.barStart(fromBar), b = s.barStart(toBar);
    for (auto it = s.chordEnds.begin(); it != s.chordEnds.end();) { const double x = it->first / 1000.0; if (x >= a - 1e-6 && x < b - 1e-6) { s.chordEdits.erase(it->first); it = s.chordEnds.erase(it); } else ++it; }
    analyse(s);
}
static void dropTuneChords(Song& s);   // 1.77.1
void analyse(Song& s) {
    s.bars = std::max(1, s.bars);
    // the song is at least as long as its notes
    double last = 0;
    for (auto& l : s.lines) for (auto& n : l.notes) last = std::max(last, n.start + n.len);
    while (s.barStart(s.bars) < last - 1e-6 && s.bars < 2048) ++s.bars;

    if (!s.fromMarkers) {
        std::vector<orch::Note> lead;
        const auto A = harmonyOf(s, lead);
        s.keys.clear();
        for (auto& k : A.keys) {
            KeySpan ks; ks.startBar = k.startBar; ks.endBar = k.endBar; ks.tonic = k.tonic; ks.mode = k.mode; ks.sure = k.confidence;
            ks.runnerTonic = k.runnerTonic; ks.runnerMode = k.runnerMode; ks.userSet = k.userSet;
            s.keys.push_back(ks);
        }
        s.chords.clear();
        for (auto& sl : A.slots) {
            ChordSpan c; c.start = beatOf(s, sl.start); c.end = beatOf(s, sl.end); c.bar = sl.bar; c.chord = sl.chord;
            if (!s.chords.empty() && (sl.tied || (s.chords.back().chord == c.chord && c.chord.valid() && s.chords.back().bar == c.bar))) { s.chords.back().end = c.end; continue; }
            s.chords.push_back(c);
        }
    } else {
        // Sonotation's file: keys and chords as written; apply keys you set on top
        for (auto& e : s.keyEdits)
            for (auto& k : s.keys) if (k.startBar >= e.startBar && k.startBar < e.endBar) { k.tonic = e.tonic; k.mode = e.mode; k.userSet = true; k.sure = 1; }
    }
    if (s.keys.empty()) { KeySpan k; k.endBar = s.bars; k.tonic = 0; k.mode = 0; s.keys.push_back(k); }
    s.keys.back().endBar = std::max(s.keys.back().endBar, s.bars);
    // your chord corrections
    for (auto& c : s.chords) {
        auto it = s.chordEdits.find(std::lround(c.start * 1000));
        if (it != s.chordEdits.end()) { c.chord = it->second; c.edited = true; }
    }
    applyChordLengths(s);   // 1.72: the chords you made longer or shorter
    if (!s.tuneChords) dropTuneChords(s);   // 1.77.1: no chords of Batuta's under a tune alone (yours, and those you named, stay)
    for (auto& c : s.chords) {
        const KeySpan* k = s.keyAtBar(c.bar);
        const int tonic = k ? k->tonic : 0, mode = k ? k->mode : 0;
        c.name = chordLabel(c.chord, tonic, mode);
        c.roman = c.chord.valid() ? orch::romanNumeral(c.chord, tonic, mode) : std::string();
    }
}

// ---------------------------------------------------------------- 1.72.3 your notes name the chord
orch::Chord chordFromNotes(const Song& s, double a, double b, const orch::Chord& was) {
    const double span = std::max(1e-6, b - a);
    std::array<double, 12> all {}, upper {};
    int bassPitch = 1000; double bassStartBest = 1e9;
    // the bass: the Bass line's note at the chord's start (else its longest there), or the lowest note at the start
    auto overlap = [&] (const SNote& n) { return std::max(0.0, std::min(b, n.start + n.len) - std::max(a, n.start)); };
    bool bassLine = false;
    for (auto& l : s.lines) if (l.role == LineRole::Bass) for (auto& n : l.notes) if (overlap(n) > 1e-6) bassLine = true;
    for (auto& l : s.lines) {
        if (!harmonyLine(l.role)) continue;
        for (auto& n : l.notes) {
            const double o = overlap(n); if (o <= 1e-6) continue;
            const bool cand = bassLine ? l.role == LineRole::Bass : true;
            if (cand) {
                const double st = std::max(0.0, n.start - a);   // the earlier it sounds in the chord, the more it is the bass
                if (st < bassStartBest - 0.26 || (std::abs(st - bassStartBest) <= 0.26 && n.pitch < bassPitch)) { bassStartBest = std::min(bassStartBest, st); bassPitch = n.pitch; }
            }
        }
    }
    for (auto& l : s.lines) {
        if (!harmonyLine(l.role)) continue;
        for (auto& n : l.notes) {
            const double o = overlap(n); if (o <= 1e-6) continue;
            double w = o / span;
            if (l.role == LineRole::Bass && n.pitch != bassPitch) w *= 0.35;   // a walking bass's passing notes: little weight
            const int pc = ((n.pitch % 12) + 12) % 12;
            all[(size_t) pc] += w;
            const bool isBassNote = bassLine ? l.role == LineRole::Bass : n.pitch == bassPitch;
            if (!isBassNote) upper[(size_t) pc] += w;
        }
    }
    const int bassPc = bassPitch < 1000 ? bassPitch % 12 : -1;
    auto setOf = [] (const std::array<double, 12>& w) { std::vector<int> v; for (int pc = 0; pc < 12; ++pc) if (w[(size_t) pc] >= 0.1) v.push_back(pc); return v; };
    const auto P = setOf(all), U = setOf(upper);
    if ((int) U.size() < 2) {   // only a bass (or one note above it): the chord stays, on that bass
        if (!was.valid() || bassPc < 0) return was;
        orch::Chord c = was; c.bass = bassPc == was.root ? -1 : bassPc; return c;
    }
    const auto& T = orch::chordTypes();
    double best = 1e18; orch::Chord out;
    auto tryOn = [&] (const std::vector<int>& Q, bool upperOnly) {
        for (int root : Q) for (int t = 0; t < (int) T.size(); ++t) {
            if (T[(size_t) t].id == "5") continue;   // a power chord only names two notes: not from a voicing
            std::vector<int> tones; for (int iv : T[(size_t) t].iv) tones.push_back((root + iv) % 12);
            int unexplained = 0; for (int pc : Q) if (std::find(tones.begin(), tones.end(), pc) == tones.end()) ++unexplained;
            double missing = 0; for (int iv : T[(size_t) t].iv) { const int pc = (root + iv) % 12; if (std::find(Q.begin(), Q.end(), pc) == Q.end()) missing += iv == 7 ? 2.5 : 3.0; }   // a missing fifth costs a little less (voicings leave it out), but a chord with nothing missing wins (Dm/F, not F6)
            double cost = 10.0 * unexplained + missing + 0.1 * (double) tones.size();
            if (bassPc >= 0 && bassPc != root) cost += 2.0;
            if (!upperOnly && bassPc >= 0 && std::find(tones.begin(), tones.end(), bassPc) == tones.end()) cost += 10.0;
            // the chord you had keeps its root while your notes allow it (B D F# A over D after a Bm: Bm7/D, not D6)
            if (was.valid() && was.root == root) cost -= was.type == t ? 3.0 : 2.5;
            if (cost < best - 1e-9) { best = cost; out.root = root; out.type = t; out.bass = bassPc >= 0 && bassPc != root ? bassPc : -1; }
        }
    };
    tryOn(P, false);
    tryOn(U, true);   // the chord above, on a bass outside it (C/D)
    return out.valid() ? out : was;
}
void nameChordsFromNotes(Song& s, const Song& before) {
    // where your harmony notes changed: the notes that are in one and not in the other (by time, length and pitch)
    using K = std::tuple<long, long, int>;
    auto keys = [] (const Song& x) { std::multiset<K> m; for (auto& l : x.lines) if (harmonyLine(l.role)) for (auto& n : l.notes) m.insert({std::lround(n.start * 1000), std::lround(n.len * 1000), n.pitch}); return m; };
    const auto A = keys(before), B = keys(s);
    std::vector<K> diff; std::set_symmetric_difference(A.begin(), A.end(), B.begin(), B.end(), std::back_inserter(diff));
    if (diff.empty()) return;
    std::vector<std::pair<double, double>> where;
    for (auto& [st, ln, p] : diff) { (void) p; where.push_back({st / 1000.0, (st + std::max<long>(ln, 1)) / 1000.0}); }
    bool changed = false;
    for (auto& c : s.chords) {
        bool touched = false; for (auto& [x, y] : where) if (x < c.end - 1e-6 && y > c.start + 1e-6) touched = true;
        if (!touched) continue;
        const ChordSpan* old = before.chordAt(c.start + 1e-3);   // the chord you had there before the edit (not what the analysis guessed since)
        const orch::Chord nc = chordFromNotes(s, c.start, c.end, old != nullptr && old->chord.valid() ? old->chord : c.chord);
        if (!nc.valid() || nc == c.chord) continue;
        s.chordEdits[std::lround(c.start * 1000)] = nc; changed = true;
    }
    if (changed) analyse(s);
}

void setChord(Song& s, double start, const orch::Chord& c) { s.chordEdits[std::lround(start * 1000)] = c; analyse(s); }   // (the Podium's Correct the chord fits your notes itself)
bool setChordEnd(Doc& d, size_t i, double t) {
    Song& s = d.song;
    if (i >= s.chords.size() || !s.chords[i].chord.valid()) return false;
    const ChordSpan L = s.chords[i];
    t = std::max(L.start + 0.25, t);
    if (std::abs(t - L.end) < 1e-6) return false;
    if (t > s.length() + 1e-6) {   // past the end: bars after it
        const double bl = s.barLen(std::max(0, s.bars - 1));
        insertEmptyBars(d, s.bars, std::max(1, (int) std::ceil((t - s.length()) / bl - 1e-6)));
    }
    const std::vector<ChordSpan> before = s.chords;
    auto key = [] (double b) { return (long) std::lround(b * 1000); };
    s.chordEdits[key(L.start)] = L.chord; s.chordEnds[key(L.start)] = t;
    for (auto& l : s.lines) {   // your notes of that chord: held to its new end, or cut there
        if (!harmonyLine(l.role)) continue;
        std::vector<SNote> v;
        for (auto n : l.notes) {
            const double e = n.start + n.len;
            if (t > L.end && n.start >= L.start - 1e-6 && n.start < L.end - 1e-6 && std::abs(e - L.end) <= 0.25) n.len = t - n.start;
            if (t < L.end) {
                if (n.start >= t - 1e-6 && n.start < L.end - 1e-6) continue;
                if (n.start < t && e > t) n.len = t - n.start;
            }
            v.push_back(n);
        }
        l.notes = std::move(v);
    }
    analyse(s);
    fitNotesToChords(s, before, L.start, std::max(t, L.end));
    analyse(s);
    return true;
}

// ---------------------------------------------------------------- keys
void setKey(Song& s, int fromBar, int toBar, int tonic, int mode) {
    // replace the key edits that overlap
    std::vector<KeySpan> kept;
    for (auto& k : s.keyEdits) if (k.endBar <= fromBar || k.startBar >= toBar) kept.push_back(k);
    KeySpan k; k.startBar = fromBar; k.endBar = toBar; k.tonic = tonic; k.mode = mode; k.sure = 1; k.userSet = true;
    kept.push_back(k);
    // the rest of the song keeps what was found
    for (auto& f : s.keys) {
        if (f.endBar <= fromBar || f.startBar >= toBar) {
            bool covered = false; for (auto& e : kept) covered |= f.startBar >= e.startBar && f.endBar <= e.endBar;
            if (!covered) { KeySpan c = f; c.userSet = true; kept.push_back(c); }
        } else {
            if (f.startBar < fromBar) { KeySpan c = f; c.endBar = fromBar; c.userSet = true; kept.push_back(c); }
            if (f.endBar > toBar) { KeySpan c = f; c.startBar = toBar; c.userSet = true; kept.push_back(c); }
        }
    }
    std::sort(kept.begin(), kept.end(), [] (const KeySpan& a, const KeySpan& b) { return a.startBar < b.startBar; });
    s.keyEdits = kept;
    if (s.fromMarkers) {
        std::vector<KeySpan> keys;
        for (auto& e : kept) keys.push_back(e);
        s.keys = keys;
    }
    analyse(s);
}

// 1.21: a note from one key and mode into another, degree by degree. Modes with as many notes: each degree to the
// same degree (C major to C minor: E to E flat, A to A flat, B to B flat). With a different number of notes (major
// to a pentatonic...) the degrees spread evenly over the new mode, so a note of the key stays a note of the key.
// A note between two degrees keeps its distance from the degree below.
// the shortest way to the new key; a tritone (as far up as down) goes up from a lower tonic and down from a higher one,
// so there and back cancel out (before, both ways went down: an octave lower after a round trip)
int keyShift(int fromTonic, int toTonic) {
    const int d = ((toTonic - fromTonic) % 12 + 12) % 12;
    if (d < 6) return d;
    if (d > 6) return d - 12;
    return ((toTonic % 12) + 12) % 12 > ((fromTonic % 12) + 12) % 12 ? 6 : -6;
}
int modalPitch(int pitch, int fromTonic, int fromMode, int toTonic, int toMode) {
    const int shift = keyShift(fromTonic, toTonic);
    const auto& lib = orch::modeLibrary();
    if (fromMode < 0 || toMode < 0 || fromMode >= (int) lib.size() || toMode >= (int) lib.size() || fromMode == toMode) return pitch + shift;
    const auto& a = lib[(size_t) fromMode].steps;
    const auto& b = lib[(size_t) toMode].steps;
    if (a.empty() || b.empty()) return pitch + shift;
    const int rel = ((pitch - fromTonic) % 12 + 12) % 12;
    const int base = pitch - rel + shift;   // the new tonic at or below
    int d = 0; for (size_t i = 0; i < a.size(); ++i) if (a[i] <= rel) d = (int) i;
    const int off = rel - a[(size_t) d];
    int e = d;
    if (a.size() != b.size()) e = a.size() > 1 ? (int) std::lround(d * (double) (b.size() - 1) / (double) (a.size() - 1)) : 0;
    e = std::clamp(e, 0, (int) b.size() - 1);
    int out = base + b[(size_t) e] + off;
    if (off > 0 && e + 1 < (int) b.size() && b[(size_t) e] + off >= b[(size_t) e + 1]) out = base + b[(size_t) e + 1] - 1;   // still between the two
    return out;
}
// the key the transposition takes a key to: the same move for every key in the range (a song that modulates keeps its
// plan), and the mode you chose where the song was in the mode it starts in
static void movedKey(int t, int m, int fromTonic, int fromMode, int toTonic, int toMode, int& nt, int& nm) {
    nt = ((t + keyShift(fromTonic, toTonic)) % 12 + 12) % 12;
    nm = m == fromMode ? toMode : m;
}
static orch::Chord movedChord(const orch::Chord& c, int t, int m, int nt, int nm) {
    if (!c.valid()) return c;
    auto pc = [&] (int x) { return ((modalPitch(60 + x, t, m, nt, nm)) % 12 + 12) % 12; };
    orch::Chord out = c;
    out.root = pc(c.root);
    if (c.bass >= 0) out.bass = pc(c.bass);
    if (m != nm) {   // the chord's quality follows the new mode: its tones, moved, name the chord they make
        std::vector<int> want; for (int x : orch::chordPcs(c)) want.push_back(((pc(x) - out.root) % 12 + 12) % 12);
        std::sort(want.begin(), want.end()); want.erase(std::unique(want.begin(), want.end()), want.end());
        const auto& T = orch::chordTypes();
        for (size_t i = 0; i < T.size(); ++i) {
            std::vector<int> iv; iv.push_back(0); for (int x : T[i].iv) iv.push_back(((x % 12) + 12) % 12);
            std::sort(iv.begin(), iv.end()); iv.erase(std::unique(iv.begin(), iv.end()), iv.end());
            if (iv == want) { out.type = (int) i; break; }
        }
    }
    return out;
}
void transposeSong(Song& s, int fromBar, int toBar, int fromTonic, int fromMode, int toTonic, int toMode) {
    fromBar = std::max(0, fromBar); toBar = std::min(toBar, s.bars);
    if (toBar <= fromBar) return;
    const double a = s.barStart(fromBar), b = s.barStart(toBar);
    // 1.21: each stretch in its own key (before: the whole range counted as the key at its start)
    struct Region { int from, to, t, m, nt, nm; };
    std::vector<Region> regions;
    for (int bar = fromBar; bar < toBar; ++bar) {
        const KeySpan* k = s.keyAtBar(bar);
        const int t = k ? k->tonic : fromTonic, m = k ? k->mode : fromMode;
        if (!regions.empty() && regions.back().t == t && regions.back().m == m && regions.back().to == bar) { regions.back().to = bar + 1; continue; }
        Region r; r.from = bar; r.to = bar + 1; r.t = t; r.m = m; movedKey(t, m, fromTonic, fromMode, toTonic, toMode, r.nt, r.nm);
        regions.push_back(r);
    }
    auto regionAt = [&] (double beat) -> const Region* { const int bar = s.barAt(beat + 1e-6); for (auto& r : regions) if (bar >= r.from && bar < r.to) return &r; return nullptr; };
    for (auto& l : s.lines)
        for (auto& n : l.notes)
            if (n.start >= a - 1e-6 && n.start < b - 1e-6)
                if (const Region* r = regionAt(n.start)) n.pitch = std::clamp(modalPitch(n.pitch, r->t, r->m, r->nt, r->nm), 0, 127);
    // the chords you set (and the ones from Logic's markers) move with the notes, and take the new mode's quality
    for (auto& [t, c] : s.chordEdits) {
        const double at = t / 1000.0;
        if (at < a - 1e-6 || at >= b - 1e-6) continue;
        if (const Region* r = regionAt(at)) c = movedChord(c, r->t, r->m, r->nt, r->nm);
    }
    if (s.fromMarkers)
        for (auto& c : s.chords) if (c.start >= a - 1e-6 && c.start < b - 1e-6 && c.chord.valid())
            if (const Region* r = regionAt(c.start)) c.chord = movedChord(c.chord, r->t, r->m, r->nt, r->nm);
    for (auto& r : regions) setKey(s, r.from, r.to, r.nt, r.nm);
}
// 1.21: the whole document: the song, and the bars you kept in the close-up (their notes are yours, in the old key)
void transposeDoc(Doc& d, int fromBar, int toBar, int fromTonic, int fromMode, int toTonic, int toMode) {
    fromBar = std::max(0, fromBar); toBar = std::min(toBar, d.song.bars);
    for (auto& e : d.plan.edits) {
        const bool tunedPerc = e.part >= kPercMixBase && e.part - kPercMixBase < (int) percCatalog().size() && percCatalog()[(size_t) (e.part - kPercMixBase)].tuned;   // 1.23: a xylophone you edited moves too
        if (!e.notes || e.bar < fromBar || e.bar >= toBar || ((e.part < 0 || e.part >= kParts || isDrum(e.part)) && !tunedPerc)) continue;
        const KeySpan* k = d.song.keyAtBar(e.bar);
        const int t = k ? k->tonic : fromTonic, m = k ? k->mode : fromMode;
        int nt, nm; movedKey(t, m, fromTonic, fromMode, toTonic, toMode, nt, nm);
        const int pLo = tunedPerc ? percCatalog()[(size_t) (e.part - kPercMixBase)].low : part(e.part).low, pHi = tunedPerc ? percCatalog()[(size_t) (e.part - kPercMixBase)].high : part(e.part).high;
        for (auto& n : e.list) {
            int q = modalPitch(n.pitch, t, m, nt, nm);
            while (q > pHi && q - 12 >= pLo) q -= 12;   // still in the instrument's range
            while (q < pLo && q + 12 <= pHi) q += 12;
            n.pitch = std::clamp(q, 0, 127);
        }
    }
    transposeSong(d.song, fromBar, toBar, fromTonic, fromMode, toTonic, toMode);
}

// notes outside the key of their bar. A short note stepping by a semitone between two notes of
// the key is a chromatic passing or neighbour note: that's music, it stays. With `before` (the
// song before a key change) only the notes the change pushed out of the key count: a borrowed
// chord that was already outside stays yours. fix: move them to the nearest note of the key
// (toward where the line goes next when both are as near)
static std::vector<int> keyScale(const Song& s, double beat) {
    std::vector<int> sc;
    const KeySpan* k = s.keyAtBar(s.barAt(beat + 1e-6));
    const auto& lib = orch::modeLibrary();
    const int mode = k && k->mode >= 0 && k->mode < (int) lib.size() ? k->mode : 0;
    for (int st : lib[(size_t) mode].steps) sc.push_back(((k ? k->tonic : 0) + st) % 12);
    return sc;
}
static bool inScale(const std::vector<int>& sc, int p) { return std::find(sc.begin(), sc.end(), ((p % 12) + 12) % 12) != sc.end(); }
int offKeyNotes(Song& s, int fromBar, int toBar, bool fix, const Song* before) {
    const double a = s.barStart(std::max(0, fromBar)), b = s.barStart(std::min(toBar, s.bars));
    int count = 0;
    for (size_t li = 0; li < s.lines.size(); ++li) {
        auto& l = s.lines[li];
        const Line* old = before && li < before->lines.size() && before->lines[li].notes.size() == l.notes.size() ? &before->lines[li] : nullptr;
        std::vector<size_t> v(l.notes.size());
        for (size_t i = 0; i < v.size(); ++i) v[i] = i;
        std::sort(v.begin(), v.end(), [&] (size_t x, size_t y) { return l.notes[x].start < l.notes[y].start; });
        for (size_t i = 0; i < v.size(); ++i) {
            SNote& n = l.notes[v[i]];
            if (n.start < a - 1e-6 || n.start >= b - 1e-6) continue;
            const auto sc = keyScale(s, n.start);
            if (inScale(sc, n.pitch)) continue;
            if (old) { const SNote& o = old->notes[v[i]]; if (!inScale(keyScale(*before, o.start), o.pitch)) continue; }
            const SNote* pr = nullptr; const SNote* nx = nullptr;
            for (size_t k = i; k-- > 0;) if (l.notes[v[k]].start < n.start - 1e-6) { pr = &l.notes[v[k]]; break; }
            for (size_t k = i + 1; k < v.size(); ++k) if (l.notes[v[k]].start > n.start + 1e-6) { nx = &l.notes[v[k]]; break; }
            if (n.len <= 0.5 + 1e-6 && pr && nx && inScale(sc, pr->pitch) && inScale(sc, nx->pitch) && std::abs(nx->pitch - n.pitch) == 1 && std::abs(pr->pitch - n.pitch) <= 2) continue;
            ++count;
            if (!fix) continue;
            const bool upNear = inScale(sc, n.pitch + 1), downNear = inScale(sc, n.pitch - 1);
            int to = n.pitch;
            if (upNear && downNear) to = nx && nx->pitch > n.pitch ? n.pitch + 1 : n.pitch - 1;
            else if (upNear) to = n.pitch + 1;
            else if (downNear) to = n.pitch - 1;
            else to = inScale(sc, n.pitch + 2) ? n.pitch + 2 : n.pitch - 2;
            n.pitch = std::clamp(to, 0, 127);
        }
    }
    if (fix && count > 0) analyse(s);
    return count;
}

void shiftSong(Song& s, int semis) {
    if (semis == 0) return;
    for (auto& l : s.lines) for (auto& n : l.notes) n.pitch = std::clamp(n.pitch + semis, 0, 127);
    auto mv = [&] (orch::Chord& c) { if (!c.valid()) return; c.root = ((c.root + semis) % 12 + 12) % 12; if (c.bass >= 0) c.bass = ((c.bass + semis) % 12 + 12) % 12; };
    for (auto& [t, c] : s.chordEdits) mv(c);
    if (s.fromMarkers) for (auto& c : s.chords) mv(c.chord);
    for (auto& k : s.keyEdits) k.tonic = ((k.tonic + semis) % 12 + 12) % 12;
    if (s.fromMarkers) for (auto& k : s.keys) k.tonic = ((k.tonic + semis) % 12 + 12) % 12;
    analyse(s);
}

// ---------------------------------------------------------------- sections
int sectionAt(const Plan& p, int bar) {
    for (size_t i = 0; i < p.sections.size(); ++i) if (bar >= p.sections[i].startBar && bar < p.sections[i].endBar) return (int) i;
    return p.sections.empty() ? -1 : (int) p.sections.size() - 1;
}

std::vector<Section> proposeSections(const Song& s, int firstIdea) {
    // boundaries: key changes, then phrases of 4 (short songs) or 8 bars
    std::set<int> cuts = {0, s.bars};
    for (auto& k : s.keys) if (k.startBar > 0 && k.startBar < s.bars) cuts.insert(k.startBar);
    const int phrase = s.bars <= 16 ? 4 : 8;
    std::vector<int> c(cuts.begin(), cuts.end());
    std::set<int> all = cuts;
    for (size_t i = 0; i + 1 < c.size(); ++i)
        for (int b = c[i] + phrase; b < c[i + 1] - 1; b += phrase) all.insert(b);
    c.assign(all.begin(), all.end());
    // the chords of each section, to give repeats the same letter
    auto chordsOf = [&] (int a, int b) {
        std::string sig;
        for (auto& ch : s.chords) if (ch.bar >= a && ch.bar < b) sig += ch.name + ",";
        return sig;
    };
    std::vector<Section> out;
    std::vector<std::string> sigs; std::vector<char> letters; char next = 'A';
    for (size_t i = 0; i + 1 < c.size(); ++i) {
        Section sec; sec.startBar = c[i]; sec.endBar = c[i + 1];
        const auto sig = chordsOf(sec.startBar, sec.endBar);
        char letter = 0;
        for (size_t j = 0; j < sigs.size(); ++j) if (sigs[j] == sig) letter = letters[j];
        if (!letter) letter = next++;
        sigs.push_back(sig); letters.push_back(letter);
        sec.name = std::string(1, letter);
        // a different idea for each new letter, the same idea for repeats
        sec.idea = firstIdea;
        out.push_back(sec);
    }
    // names: a short first section before a repeat is an intro, a short last one an outro
    if (out.size() >= 3 && out.front().endBar - out.front().startBar <= 2) out.front().name = "Intro";
    return out;
}

void fitSections(Plan& p, const Song& s) {
    if (p.sections.empty()) { if (!p.openEnd) p.sections = proposeSections(s); return; }
    std::vector<Section> out;
    for (auto sec : p.sections) {
        sec.startBar = std::clamp(sec.startBar, 0, s.bars);
        sec.endBar = std::clamp(sec.endBar, 0, s.bars);
        if (sec.endBar > sec.startBar) out.push_back(sec);
    }
    if (out.empty()) { p.sections = p.openEnd ? std::vector<Section> {} : proposeSections(s); return; }
    std::sort(out.begin(), out.end(), [] (const Section& a, const Section& b) { return a.startBar < b.startBar; });
    out.front().startBar = 0;
    for (size_t i = 0; i + 1 < out.size(); ++i) out[i].endBar = out[i + 1].startBar;
    if (!p.openEnd) out.back().endBar = s.bars;
    p.sections = out;
}

void setSectionLength(Plan& p, const Song& s, int i, int bars) {
    auto& v = p.sections;
    if (i < 0 || i >= (int) v.size()) return;
    const int end = std::clamp(v[(size_t) i].startBar + std::max(1, bars), v[(size_t) i].startBar + 1, s.bars);
    const int oldEnd = v[(size_t) i].endBar;
    v[(size_t) i].endBar = end;
    if (end > oldEnd) {   // longer: it takes bars from the sections after it
        for (size_t j = (size_t) i + 1; j < v.size();) {
            if (v[j].endBar <= end) { v.erase(v.begin() + (long) j); continue; }
            v[j].startBar = std::max(v[j].startBar, end);
            break;
        }
    } else if (end < oldEnd) {   // shorter: the next one starts earlier, or a new section fills the gap
        if ((size_t) i + 1 < v.size()) v[(size_t) i + 1].startBar = end;
        else { Section n = v[(size_t) i]; n.startBar = end; n.endBar = oldEnd; n.name = v[(size_t) i].name + "'"; n.build = 0; v.push_back(n); }
    }
    fitSections(p, s);
}

float buildAt(const Plan& p, const Song& s, double beat) {
    const int si = sectionAt(p, s.barAt(std::max(0.0, beat)));
    if (si < 0 || si >= (int) p.sections.size()) return 0;
    const auto& sec = p.sections[(size_t) si];
    if (sec.build <= 0) return 0;
    const double a = s.barStart(sec.startBar), z = s.barStart(sec.endBar);
    const double x = std::clamp((beat - a) / std::max(1e-6, z - a), 0.0, 1.0);
    return (float) (x * 2 - 1);
}

static std::string nextName(const Plan& p, const std::string& base) {
    std::string root = base; while (!root.empty() && std::isdigit((unsigned char) root.back())) root.pop_back();
    if (root.empty()) root = base;
    for (int k = 2; k < 999; ++k) {
        const std::string n = root + std::to_string(k);
        bool used = false; for (auto& x : p.sections) used |= x.name == n;
        if (!used) return n;
    }
    return root + "+";
}

int insertBars(Doc& d, int atBar, int fromBar, int count) {
    Song& s = d.song;
    atBar = std::clamp(atBar, 0, s.bars); fromBar = std::clamp(fromBar, 0, std::max(0, s.bars - 1));
    count = std::clamp(count, 1, s.bars - fromBar);
    const double A = s.barStart(atBar), F0 = s.barStart(fromBar), F1 = s.barStart(fromBar + count), L = F1 - F0;
    const int srcSec = sectionAt(d.plan, fromBar);
    const int srcNum = s.numAt(fromBar), srcDen = s.denAt(fromBar), atNum = s.numAt(atBar), atDen = s.denAt(atBar);
    // ---- the music
    for (auto& l : s.lines) {
        std::vector<SNote> copies;
        for (auto& n : l.notes) if (n.start >= F0 - 1e-6 && n.start < F1 - 1e-6) { SNote c = n; c.start = n.start - F0 + A; c.len = std::min(c.len, F1 - n.start); c.id = s.nextId++; copies.push_back(c); }
        for (auto& n : l.notes) if (n.start >= A - 1e-6) n.start += L;
        l.notes.insert(l.notes.end(), copies.begin(), copies.end());
        std::sort(l.notes.begin(), l.notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
    }
    for (auto& m : s.meter) if (m.bar >= atBar) m.bar += count;
    {   // the copies keep their own time signature; what follows keeps its own
        bool after = false; for (auto& m : s.meter) after |= m.bar == atBar + count;
        s.meter.push_back({atBar, srcNum, srcDen});
        if (!after) s.meter.push_back({atBar + count, atNum, atDen});
        std::stable_sort(s.meter.begin(), s.meter.end(), [] (const orch::MeterChange& x, const orch::MeterChange& y) { return x.bar < y.bar; });
        std::vector<orch::MeterChange> clean; int n = s.num, dd = s.den;
        for (auto& m : s.meter) {
            if (!clean.empty() && clean.back().bar == m.bar) { clean.back() = m; n = m.num; dd = m.den; continue; }
            if (m.num == n && m.den == dd) continue;
            clean.push_back(m); n = m.num; dd = m.den;
        }
        // a change that turned out the same as the one before it is dropped
        std::vector<orch::MeterChange> c2; n = s.num; dd = s.den;
        for (auto& m : clean) { if (m.bar <= 0) { s.num = m.num; s.den = m.den; n = m.num; dd = m.den; continue; } if (m.num == n && m.den == dd) continue; c2.push_back(m); n = m.num; dd = m.den; }
        s.meter = c2;
    }
    for (auto* ks : {&s.keyEdits}) for (auto& k : *ks) { if (k.startBar >= atBar) k.startBar += count; if (k.endBar > atBar) k.endBar += count; }
    if (s.fromMarkers) {   // Sonotation's keys and chords come along
        std::vector<ChordSpan> copies;
        for (auto& c : s.chords) if (c.start >= F0 - 1e-6 && c.start < F1 - 1e-6) { ChordSpan x = c; x.start = c.start - F0 + A; x.end = std::min(c.end, F1) - F0 + A; copies.push_back(x); }
        for (auto& c : s.chords) { if (c.start >= A - 1e-6) { c.start += L; c.end += L; } else if (c.end > A) c.end += L; }
        s.chords.insert(s.chords.end(), copies.begin(), copies.end());
        std::sort(s.chords.begin(), s.chords.end(), [] (const ChordSpan& a, const ChordSpan& b) { return a.start < b.start; });
        for (auto& k : s.keys) { if (k.startBar >= atBar) k.startBar += count; if (k.endBar > atBar) k.endBar += count; }
    }
    {
        std::map<long, orch::Chord> ce;
        for (auto& [t, c] : s.chordEdits) {
            const double b = t / 1000.0;
            ce[b >= A - 1e-6 ? (long) std::lround((b + L) * 1000) : t] = c;
            if (b >= F0 - 1e-6 && b < F1 - 1e-6) ce[(long) std::lround((b - F0 + A) * 1000)] = c;
        }
        s.chordEdits = ce;
        std::map<long, double> en;   // 1.72: the chord lengths you set move along (and are copied with their bars)
        for (auto& [t, e] : s.chordEnds) {
            const double b = t / 1000.0;
            if (b >= A - 1e-6) en[(long) std::lround((b + L) * 1000)] = e + L; else en[t] = std::min(e, A);
            if (b >= F0 - 1e-6 && b < F1 - 1e-6) en[(long) std::lround((b - F0 + A) * 1000)] = std::min(e, F1) - F0 + A;
        }
        s.chordEnds = en;
    }
    for (auto& t : s.tempo) if (t.beat >= A - 1e-6) t.beat += L;   // the tempo map moves along
    {   // 1.26: your shapes too: the ones after move along, the ones in the copied bars are copied
        std::vector<UserShape> add;
        for (auto& u : d.plan.userShapes) if (u.start >= F0 - 1e-6 && u.end <= F1 + 1e-6) { UserShape c = u; c.start = u.start - F0 + A; c.end = u.end - F0 + A; add.push_back(c); }
        for (auto& u : d.plan.userShapes) { if (u.start >= A - 1e-6) { u.start += L; u.end += L; } else if (u.end > A) u.end += L; }
        d.plan.userShapes.insert(d.plan.userShapes.end(), add.begin(), add.end());
    }
    s.bars += count;
    // ---- the plan
    Plan& p = d.plan;
    Section copy = srcSec >= 0 && srcSec < (int) p.sections.size() ? p.sections[(size_t) srcSec] : Section();
    for (auto& x : p.sections) { if (x.startBar >= atBar) { x.startBar += count; x.endBar += count; } else if (x.endBar > atBar) x.endBar += count; }
    // a section that the new bars fell inside is split around them
    std::vector<Section> out;
    for (auto& x : p.sections) {
        if (x.startBar < atBar && x.endBar > atBar + count) { Section a = x, b = x; a.endBar = atBar; b.startBar = atBar + count; out.push_back(a); out.push_back(b); }
        else out.push_back(x);
    }
    copy.startBar = atBar; copy.endBar = atBar + count; copy.name = nextName(p, copy.name.empty() ? "A" : copy.name);
    out.push_back(copy);
    std::sort(out.begin(), out.end(), [] (const Section& a, const Section& b) { return a.startBar < b.startBar; });
    p.sections = out;
    {
        std::map<int, int> bi;
        for (auto& [b, i] : p.barIdea) { bi[b >= atBar ? b + count : b] = i; if (b >= fromBar && b < fromBar + count) bi[b - fromBar + atBar] = i; }
        p.barIdea = bi;
        std::vector<BarEdit> eds;
        for (auto e : p.edits) {
            const int orig = e.bar;
            if (e.bar >= atBar) e.bar += count;
            eds.push_back(e);
            if (orig >= fromBar && orig < fromBar + count) { BarEdit c = e; c.bar = orig - fromBar + atBar; eds.push_back(c); }
        }
        p.edits = eds;
    }
    // ---- the dynamics: the copied stretch of the curves goes in too
    auto& ex = d.expr;
    const int ppb = std::max(1, ex.pointsPerBeat);
    auto splice = [&] (std::vector<float>& c) {
        if (c.empty()) return;
        const size_t a = (size_t) std::lround(A * ppb), f0 = (size_t) std::lround(F0 * ppb), f1 = (size_t) std::lround(F1 * ppb);
        if (f0 >= c.size()) return;
        std::vector<float> seg(c.begin() + (long) f0, c.begin() + (long) std::min(f1, c.size()));
        const size_t at = std::min(a, c.size());
        c.insert(c.begin() + (long) at, seg.begin(), seg.end());
        // no step where the copy starts and ends: ease across two beats each side
        auto seam = [&] (size_t idx) {
            const int w = 2 * ppb;
            const int lo = (int) idx - w, hi = (int) idx + w;
            if (lo < 0 || hi >= (int) c.size()) return;
            const float va = c[(size_t) lo], vb = c[(size_t) hi];
            for (int k = lo + 1; k < hi; ++k) { const float t = (float) (k - lo) / (float) (hi - lo); const float e = t * t * (3 - 2 * t); c[(size_t) k] = va + (vb - va) * e; }
        };
        seam(at); seam(at + seg.size());
    };
    splice(ex.master); splice(ex.melody); splice(ex.flourish); splice(ex.perc); for (auto& pe : ex.parts) splice(pe.own);   // 1.26: the melody, flourish and percussion curves too
    for (auto& ad : ex.adjusts) { if (ad.from >= A - 1e-6) { ad.from += L; ad.to += L; } else if (ad.to > A) ad.to += L; }
    analyse(s);
    fitSections(p, s);
    ex.fit(s.length());
    for (size_t i = 0; i < p.sections.size(); ++i) if (p.sections[i].startBar == atBar) return (int) i;
    return 0;
}

// 1.41: empty bars where you want them in the sketch: like a silence, but the bars join the section they land in
// (or the one before them; at the very start, the first section)
int insertEmptyBars(Doc& d, int atBar, int count) {
    const int si = insertSilence(d, atBar, count);
    auto& S = d.plan.sections;
    if (si < 0 || si >= (int) S.size() || !S[(size_t) si].silent || S[(size_t) si].startBar != std::clamp(atBar, 0, d.song.bars)) return si;
    const bool prev = si > 0, next = si + 1 < (int) S.size();
    int into = si;
    if (prev && next && S[(size_t) si - 1].name == S[(size_t) si + 1].name && S[(size_t) si - 1].endBar == S[(size_t) si].startBar && S[(size_t) si + 1].startBar == S[(size_t) si].endBar) {
        S[(size_t) si - 1].endBar = S[(size_t) si + 1].endBar;   // the section you put them in, whole again
        S.erase(S.begin() + si, S.begin() + si + 2); into = si - 1;
    } else if (prev) { S[(size_t) si - 1].endBar = S[(size_t) si].endBar; S.erase(S.begin() + si); into = si - 1; }
    else if (next) { S[(size_t) si + 1].startBar = S[(size_t) si].startBar; S.erase(S.begin() + si); into = si; }
    fitSections(d.plan, d.song);
    return into;
}
int insertSilence(Doc& d, int atBar, int count) {
    Song& s = d.song;
    atBar = std::clamp(atBar, 0, s.bars); count = std::clamp(count, 1, 512);
    // the empty bars borrow the time signature of what comes after them (at the end: the last bar's): that bar is
    // copied in, one bar at a time, and then emptied
    const int bars0 = s.bars;
    int si = -1;
    for (int made = 0; made < count; ++made) {
        const int at = atBar + made, src = atBar < bars0 ? atBar + made : std::max(0, atBar - 1);
        si = insertBars(d, at, src, 1);
    }
    const double A = s.barStart(atBar), B = s.barStart(atBar + count);
    // ---- nothing in them: no notes (and nothing held over into them), no chords, no edits
    for (auto& l : s.lines) {
        l.notes.erase(std::remove_if(l.notes.begin(), l.notes.end(), [&] (const SNote& n) { return n.start >= A - 1e-6 && n.start < B - 1e-6; }), l.notes.end());
        for (auto& n : l.notes) if (n.start < A - 1e-6 && n.start + n.len > A) n.len = A - n.start;
        if (!l.wheel.empty()) l.wheel.erase(std::remove_if(l.wheel.begin(), l.wheel.end(), [&] (const std::pair<double, float>& w) { return w.first >= A - 1e-6 && w.first < B - 1e-6; }), l.wheel.end());
    }
    for (auto it = s.chordEdits.begin(); it != s.chordEdits.end();) { const double b = it->first / 1000.0; if (b >= A - 1e-6 && b < B - 1e-6) it = s.chordEdits.erase(it); else ++it; }
    for (auto it = s.chordEnds.begin(); it != s.chordEnds.end();) { const double b = it->first / 1000.0; if (b >= A - 1e-6 && b < B - 1e-6) it = s.chordEnds.erase(it); else { if (b < A && it->second > A) it->second = A; ++it; } }   // 1.72
    if (s.fromMarkers) s.chords.erase(std::remove_if(s.chords.begin(), s.chords.end(), [&] (const ChordSpan& c) { return c.start >= A - 1e-6 && c.start < B - 1e-6; }), s.chords.end());
    Plan& p = d.plan;
    for (auto it = p.barIdea.begin(); it != p.barIdea.end();) { if (it->first >= atBar && it->first < atBar + count) it = p.barIdea.erase(it); else ++it; }
    p.edits.erase(std::remove_if(p.edits.begin(), p.edits.end(), [&] (const BarEdit& e) { return e.bar >= atBar && e.bar < atBar + count; }), p.edits.end());
    p.userShapes.erase(std::remove_if(p.userShapes.begin(), p.userShapes.end(), [&] (const UserShape& u) { return u.start >= A - 1e-6 && u.end <= B + 1e-6; }), p.userShapes.end());
    analyse(s);
    // ---- one section, "Silence", over all of them
    std::vector<Section> out; Section sil; bool have = false;
    for (auto& x : p.sections) {
        if (x.startBar >= atBar && x.endBar <= atBar + count) { if (!have) { sil = x; have = true; } continue; }
        out.push_back(x);
    }
    if (!have) { fitSections(p, s); d.expr.fit(s.length()); return si; }
    sil.startBar = atBar; sil.endBar = atBar + count;
    { bool used = false; for (auto& x : out) used |= x.name == "Silence"; sil.name = used ? nextName(p, "Silence") : std::string("Silence"); }
    sil.silent = true; for (auto& c : sil.cells) c.role = Role::Rest; sil.lead = sil.perc = -1; sil.flourish = -1; sil.build = 0; sil.transIn = 0;
    for (auto& pt : sil.pattern) pt.clear();
    sil.percCells.clear(); sil.clashFix.clear(); sil.clashTo.clear();
    out.push_back(sil);
    std::sort(out.begin(), out.end(), [] (const Section& a, const Section& b) { return a.startBar < b.startBar; });
    p.sections = out;
    fitSections(p, s);
    d.expr.fit(s.length());
    for (size_t i = 0; i < p.sections.size(); ++i) if (p.sections[i].startBar == atBar) return (int) i;
    return 0;
}

int deleteBars(Doc& d, int fromBar, int count) {
    Song& s = d.song;
    if (s.bars < 2) return 0;
    fromBar = std::clamp(fromBar, 0, s.bars - 1);
    count = std::clamp(count, 1, s.bars - fromBar);
    if (count >= s.bars) count = s.bars - 1;   // a song keeps at least one bar
    if (count <= 0) return 0;
    const int toBar = fromBar + count;
    const double F0 = s.barStart(fromBar), F1 = s.barStart(toBar), L = F1 - F0;
    const bool hasAfter = toBar < s.bars;
    const int afterNum = hasAfter ? s.numAt(toBar) : s.numAt(fromBar), afterDen = hasAfter ? s.denAt(toBar) : s.denAt(fromBar);
    const double afterBpm = bpmAt(s, F1);
    auto mapBar = [&] (int b) { return b < fromBar ? b : b < toBar ? fromBar : b - count; };
    auto mapBeat = [&] (double b) { return b < F0 ? b : b < F1 ? F0 : b - L; };
    // ---- the music
    for (auto& l : s.lines) {
        std::vector<SNote> keep;
        for (auto n : l.notes) {
            if (n.start >= F0 - 1e-6 && n.start < F1 - 1e-6) continue;
            if (n.start < F0 && n.start + n.len > F0) n.len = F0 - n.start;
            if (n.start >= F1 - 1e-6) n.start -= L;
            keep.push_back(n);
        }
        l.notes = keep;
    }
    {   // time signatures: what played after the cut carries on where it was
        std::vector<orch::MeterChange> v;
        for (auto m : s.meter) { if (m.bar >= fromBar && m.bar < toBar) continue; if (m.bar >= toBar) m.bar -= count; v.push_back(m); }
        if (hasAfter) v.push_back({fromBar, afterNum, afterDen});
        std::stable_sort(v.begin(), v.end(), [] (const orch::MeterChange& x, const orch::MeterChange& y) { return x.bar < y.bar; });
        std::vector<orch::MeterChange> clean; int n = s.num, dd = s.den;
        for (auto& m : v) {
            if (!clean.empty() && clean.back().bar == m.bar) { clean.back() = m; continue; }
            clean.push_back(m);
        }
        std::vector<orch::MeterChange> c2;
        for (auto& m : clean) { if (m.bar <= 0) { s.num = m.num; s.den = m.den; n = m.num; dd = m.den; continue; } if (m.num == n && m.den == dd) continue; c2.push_back(m); n = m.num; dd = m.den; }
        s.meter = c2;
    }
    auto spans = [&] (std::vector<KeySpan>& ks) {
        std::vector<KeySpan> out;
        for (auto k : ks) { k.startBar = mapBar(k.startBar); k.endBar = mapBar(k.endBar); if (k.endBar > k.startBar) out.push_back(k); }
        ks = out;
    };
    spans(s.keyEdits);
    if (s.fromMarkers) {
        std::vector<ChordSpan> cs;
        for (auto c : s.chords) { if (c.start >= F0 - 1e-6 && c.start < F1 - 1e-6) continue; c.start = mapBeat(c.start); c.end = mapBeat(c.end); if (c.end > c.start) cs.push_back(c); }
        s.chords = cs;
        spans(s.keys);
    }
    {
        std::map<long, orch::Chord> ce;
        for (auto& [t, c] : s.chordEdits) { const double b = t / 1000.0; if (b >= F0 - 1e-6 && b < F1 - 1e-6) continue; ce[(long) std::lround(mapBeat(b) * 1000)] = c; }
        s.chordEdits = ce;
        std::map<long, double> en;   // 1.72
        for (auto& [t, e] : s.chordEnds) { const double b = t / 1000.0; if (b >= F0 - 1e-6 && b < F1 - 1e-6) continue; const double nb = mapBeat(b), ne = mapBeat(e); if (ne > nb + 1e-3) en[(long) std::lround(nb * 1000)] = ne; }
        s.chordEnds = en;
    }
    if (!s.tempo.empty()) {   // the tempo map: the cut stretch goes, the tempo after it starts where the cut was
        std::vector<TempoPoint> tp;
        for (auto t : s.tempo) { if (t.beat >= F0 - 1e-6 && t.beat < F1 - 1e-6) continue; if (t.beat >= F1 - 1e-6) t.beat -= L; tp.push_back(t); }
        if (hasAfter && std::abs(bpmAt(s, F0 > 0 ? F0 - 1e-3 : 0) - afterBpm) > 0.01) tp.push_back({F0, afterBpm, false});
        std::stable_sort(tp.begin(), tp.end(), [] (const TempoPoint& a, const TempoPoint& b) { return a.beat < b.beat; });
        s.tempo = tp;
    }
    s.bars -= count;
    // ---- the plan
    Plan& p = d.plan;
    { std::vector<UserShape> us; for (auto u : p.userShapes) { if (u.start >= F0 - 1e-6 && u.end <= F1 + 1e-6) continue; u.start = mapBeat(u.start); u.end = mapBeat(u.end); if (u.end > u.start + 1e-6) us.push_back(u); } p.userShapes = us; }   // 1.26
    {
        std::vector<Section> out;
        for (auto x : p.sections) { x.startBar = mapBar(x.startBar); x.endBar = x.endBar >= toBar ? x.endBar - count : std::min(x.endBar, fromBar); if (x.endBar > x.startBar) out.push_back(x); }
        p.sections = out;
        std::map<int, int> bi;
        for (auto& [b, i] : p.barIdea) { if (b >= fromBar && b < toBar) continue; bi[b >= toBar ? b - count : b] = i; }
        p.barIdea = bi;
        std::vector<BarEdit> eds;
        for (auto e : p.edits) { if (e.bar >= fromBar && e.bar < toBar) continue; if (e.bar >= toBar) e.bar -= count; eds.push_back(e); }
        p.edits = eds;
    }
    // ---- the dynamics
    auto& ex = d.expr;
    const int ppb = std::max(1, ex.pointsPerBeat);
    auto cut = [&] (std::vector<float>& c) {
        const size_t f0 = (size_t) std::lround(F0 * ppb), f1 = (size_t) std::lround(F1 * ppb);
        if (f0 >= c.size()) return;
        c.erase(c.begin() + (long) f0, c.begin() + (long) std::min(f1, c.size()));
    };
    cut(ex.master); cut(ex.melody); cut(ex.flourish); cut(ex.perc); for (auto& pe : ex.parts) if (!pe.own.empty()) cut(pe.own);   // 1.26: every curve
    { std::vector<ExprAdjust> av; for (auto ad : ex.adjusts) { ad.from = mapBeat(ad.from); ad.to = mapBeat(ad.to); if (ad.to > ad.from + 1e-6) av.push_back(ad); } ex.adjusts = av; }
    analyse(s);
    fitSections(p, s);
    ex.fit(s.length());
    return count;
}

int deleteSection(Doc& d, int i) {
    if (i < 0 || i >= (int) d.plan.sections.size() || d.plan.sections.size() < 2) return 0;
    const auto x = d.plan.sections[(size_t) i];
    return deleteBars(d, x.startBar, x.endBar - x.startBar);
}

int addNewSection(Doc& d, int bars, int idea) {
    auto& v = d.plan.sections;
    const int at = v.empty() ? 0 : v.back().endBar;
    if (at + bars > d.song.bars) { d.song.bars = at + bars; analyse(d.song); d.expr.fit(d.song.length()); }
    Section sec; sec.startBar = at; sec.endBar = at + bars; sec.idea = idea;
    static const char* names[] = {"A", "B", "C", "D", "E", "F", "G", "H"};
    sec.name = v.size() < 8 ? names[v.size()] : "S" + std::to_string(v.size() + 1);
    v.push_back(sec);
    return (int) v.size() - 1;
}
// 1.58: an idea put on bars after the last section (4 new bars you recorded): those bars become a section with it. Before,
// the idea was kept on bars no section played, so clicking it did nothing
int sectionForNewBars(Doc& d, int a, int b, int idea) {
    auto& v = d.plan.sections;
    if (v.empty() || a < v.back().endBar || b <= a) return -1;
    const Section prev = v.back();
    const int k = addNewSection(d, b - prev.endBar, prev.idea);   // from the last section's end (no gap of bars playing nothing)
    auto& sec = d.plan.sections[(size_t) k];
    if (ideaKind(ideaAt(d.plan, idea)) >= 2) { sec.idea = prev.idea; sec.perc = prev.perc; chooseIdea(d.plan, sec, idea); }   // a lead or percussion over the rhythm before
    else pickIdea(d.plan, sec, idea);
    for (int x = sec.startBar; x < sec.endBar; ++x) d.plan.barIdea.erase(x);
    return k;
}
// 1.58: an idea for a few bars inside a section: those bars become their own section, named after it (A.1, A.2...), with
// that idea and its instruments, everywhere (Sections, the Mixer, live); the rest of the section stays as it was. Before,
// the idea was kept on the bars alone and Sections didn't show it
int splitForBars(Doc& d, int a, int b, int idea, bool onTop) {
    auto& v = d.plan.sections;
    const int si = sectionAt(d.plan, a);
    if (si < 0) return -1;
    const Section S = v[(size_t) si];
    b = std::min(b, S.endBar);
    if (b <= a || S.silent || (a == S.startBar && b == S.endBar)) return -1;
    std::string base = S.name;
    { const auto dot = base.rfind('.'); if (dot != std::string::npos && dot + 1 < base.size() && std::all_of(base.begin() + (long) dot + 1, base.end(), [] (char c) { return std::isdigit((unsigned char) c) != 0; })) base = base.substr(0, dot); }
    int k = 1; for (bool used = true; used; ) { used = false; for (auto& x : v) used |= x.name == base + "." + std::to_string(k); if (used) ++k; }
    std::vector<Section> pieces; int mid = 0;
    if (a > S.startBar) { Section p = S; p.endBar = a; pieces.push_back(p); }
    { Section m = S; m.startBar = a; m.endBar = b; m.name = base + "." + std::to_string(k); m.transIn = Section {}.transIn;
      if (onTop) chooseIdea(d.plan, m, idea); else pickIdea(d.plan, m, idea);
      mid = (int) pieces.size(); pieces.push_back(m); }
    if (b < S.endBar) { Section q = S; q.startBar = b; q.transIn = Section {}.transIn; pieces.push_back(q); }
    v.erase(v.begin() + si);
    v.insert(v.begin() + si, pieces.begin(), pieces.end());
    for (int x = a; x < b; ++x) d.plan.barIdea.erase(x);
    const int added = (int) pieces.size() - 1;
    if (d.plan.liveFollow > si) d.plan.liveFollow += added;
    if (d.plan.liveFrom > si) d.plan.liveFrom += added;
    return si + mid;
}
// 1.58: an idea on bars you picked: a whole section takes it; a few bars of a section become A.1; bars after the last
// section become a new one. False: nothing done (no sections, or bars inside a Silence)
bool ideaOnBars(Doc& d, int a, int b, int idea, bool onTop) {
    if (d.plan.sections.empty() || a < 0 || b <= a) return false;
    if (sectionForNewBars(d, a, b, idea) >= 0) return true;
    bool any = false;
    for (int x = a, guard = 0; x < b && guard < 256; ++guard) {
        const int sx = sectionAt(d.plan, x);
        if (sx < 0) { if (x >= d.plan.sections.back().endBar) { any |= sectionForNewBars(d, x, b, idea) >= 0; } break; }
        auto& sec = d.plan.sections[(size_t) sx];
        if (sec.silent) break;
        const int e = std::min(b, sec.endBar);
        if (x == sec.startBar && e == sec.endBar) {
            if (onTop) chooseIdea(d.plan, sec, idea); else pickIdea(d.plan, sec, idea);
            for (int y = sec.startBar; y < sec.endBar; ++y) d.plan.barIdea.erase(y);
        } else splitForBars(d, x, e, idea, onTop);
        any = true; x = e;
    }
    return any;
}
int addSectionCopy(Doc& d, int i) {
    if (i < 0 || i >= (int) d.plan.sections.size()) return -1;
    const auto& x = d.plan.sections[(size_t) i];
    return insertBars(d, d.song.bars, x.startBar, x.endBar - x.startBar);
}
// 1.26: a section dragged along the timeline: its bars go to another place between two sections (or to the end), the
// sections in between slide over. Everything in its bars comes along: the lines you recorded, the chords and keys,
// time signatures, your bar edits, ideas on single bars, the Lights curves, your recorded mod wheel, its tempo, the
// section's own settings and name. copy: a copy goes there and the section stays (Option-drag).
int moveSection(Doc& d, int i, int toBar, bool copy) {
    auto& v = d.plan.sections;
    if (i < 0 || i >= (int) v.size()) return -1;
    const Section orig = v[(size_t) i];
    const int a = orig.startBar, b = orig.endBar, count = b - a;
    if (count <= 0) return i;
    // only between sections (or after the last one)
    bool boundary = false; for (auto& x : v) boundary |= x.startBar == toBar; boundary |= toBar == v.back().endBar;
    if (!boundary) return i;
    if (copy) { const int k = insertBars(d, toBar, a, count); return k; }
    if (toBar >= a && toBar <= b) return i;   // where it already is
    Song& s = d.song;
    const double F0 = s.barStart(a), F1 = s.barStart(b), FT = s.barStart(toBar), L = F1 - F0;
    // the stretches of the song and where each goes (in beats; the bars keep their lengths)
    struct Seg { double o0, o1, n0; };
    std::vector<Seg> segs;
    const double END = std::max(s.length(), std::max(F1, FT)) + 1e6;
    if (toBar > b) segs = {{0, F0, 0}, {F0, F1, FT - L}, {F1, FT, F0}, {FT, END, FT}};
    else           segs = {{0, FT, 0}, {FT, F0, FT + L}, {F0, F1, FT}, {F1, END, F1}};
    auto mapBeat = [&] (double x) { for (auto& g : segs) if (x >= g.o0 - 1e-9 && x < g.o1 - 1e-9) return x - g.o0 + g.n0; return x; };
    // kept as they were, to be put back exactly (the insert and the cut smooth or re-time these at their seams)
    const auto expr0 = d.expr;
    std::vector<std::vector<std::pair<double, float>>> wheel0; std::vector<std::vector<std::pair<double, double>>> spans0;
    for (auto& l : s.lines) { wheel0.push_back(l.wheel); spans0.push_back(l.wheelSpans); }
    const auto tempo0 = s.tempo; const Song song0 = s;
    const auto shapes0 = d.plan.userShapes;
    // the move itself: a copy where it goes, then the original comes out
    int at;
    if (toBar > b) { insertBars(d, toBar, a, count); deleteBars(d, a, count); at = toBar - count; }
    else { insertBars(d, toBar, a, count); deleteBars(d, a + count, count); at = toBar; }
    // the section: its own name and settings
    for (auto& x : d.plan.sections) if (x.startBar == at) { const int sb = x.startBar, eb = x.endBar; x = orig; x.startBar = sb; x.endBar = eb; }
    // the Lights curves, exactly
    {
        const int ppb = std::max(1, expr0.pointsPerBeat);
        auto perm = [&] (const std::vector<float>& src, std::vector<float>& dst) {
            if (src.empty()) return;
            dst = src;
            for (auto& g : segs) {
                const long o0 = std::lround(g.o0 * ppb), o1 = std::min<long>((long) src.size(), std::lround(std::min(g.o1, (double) src.size() / ppb) * ppb)), n0 = std::lround(g.n0 * ppb);
                for (long k = o0; k < o1; ++k) { const long t = k - o0 + n0; if (t >= 0 && t < (long) dst.size()) dst[(size_t) t] = src[(size_t) k]; }
            }
        };
        for (int c = 0; c < 4; ++c) { auto& src = const_cast<Expression&>(expr0).curveVec(c); auto& dst = d.expr.curveVec(c); if (d.expr.pointsPerBeat == expr0.pointsPerBeat && dst.size() == src.size()) perm(src, dst); }
        { std::vector<ExprAdjust> av;   // the knobs on a stretch go with it
          for (auto ad : expr0.adjusts) for (auto& g : segs) { const double lo = std::max(ad.from, g.o0), hi = std::min(ad.to, g.o1); if (hi > lo + 1e-9) { ExprAdjust c = ad; c.from = lo - g.o0 + g.n0; c.to = hi - g.o0 + g.n0; av.push_back(c); } }
          d.expr.adjusts = av; }
        for (size_t k = 0; k < d.expr.parts.size() && k < expr0.parts.size(); ++k)
            if (d.expr.parts[k].own.size() == expr0.parts[k].own.size()) perm(expr0.parts[k].own, d.expr.parts[k].own);
    }
    // your recorded mod wheel
    for (size_t li = 0; li < s.lines.size() && li < wheel0.size(); ++li) {
        auto w = wheel0[li]; for (auto& [t, x] : w) t = mapBeat(t);
        std::sort(w.begin(), w.end(), [] (const std::pair<double, float>& p, const std::pair<double, float>& q) { return p.first < q.first; });
        s.lines[li].wheel = w;
        std::vector<std::pair<double, double>> sp;
        for (auto& [f, t] : spans0[li]) for (auto& g : segs) { const double lo = std::max(f, g.o0), hi = std::min(t, g.o1); if (hi > lo + 1e-9) sp.push_back({lo - g.o0 + g.n0, hi - g.o0 + g.n0}); }
        std::sort(sp.begin(), sp.end());
        s.lines[li].wheelSpans = sp;
    }
    {   // the shapes you placed (they can cross bar lines): each piece goes with its stretch
        std::vector<UserShape> us;
        for (auto& u : shapes0) for (auto& g : segs) { const double lo = std::max(u.start, g.o0), hi = std::min(u.end, g.o1); if (hi > lo + 1e-9) { UserShape c = u; c.start = lo - g.o0 + g.n0; c.end = hi - g.o0 + g.n0; us.push_back(c); } }
        d.plan.userShapes = us;
    }
    // the tempo map: each stretch keeps the tempo it had
    if (!tempo0.empty()) {
        std::vector<TempoPoint> tp;
        for (auto& g : segs) {
            if (g.o0 >= song0.length() + 1e-6) continue;
            if (g.o1 <= g.o0 + 1e-9) continue;
            tp.push_back({g.n0, bpmAt(song0, g.o0), false});
            for (auto t : tempo0) if (t.beat > g.o0 + 1e-6 && t.beat < g.o1 - 1e-6) { t.beat = t.beat - g.o0 + g.n0; tp.push_back(t); }
        }
        std::stable_sort(tp.begin(), tp.end(), [] (const TempoPoint& x, const TempoPoint& y) { return x.beat < y.beat; });
        std::vector<TempoPoint> clean;
        for (auto& t : tp) { if (!clean.empty() && std::abs(clean.back().beat - t.beat) < 1e-6) { clean.back() = t; continue; } if (!clean.empty() && !t.ramp && std::abs(clean.back().bpm - t.bpm) < 1e-6) continue; clean.push_back(t); }
        if (!clean.empty() && clean.front().beat < 1e-6 && std::abs(clean.front().bpm - s.bpm) < 1e-6 && clean.size() == 1) clean.clear();
        s.tempo = clean;
    }
    analyse(s);
    for (size_t k = 0; k < d.plan.sections.size(); ++k) if (d.plan.sections[k].startBar == at) return (int) k;
    return i;
}
int duplicateSection(Doc& d, int i) {
    if (i < 0 || i >= (int) d.plan.sections.size()) return -1;
    const auto& x = d.plan.sections[(size_t) i];
    return insertBars(d, x.endBar, x.startBar, x.endBar - x.startBar);
}

void setPartOn(Plan& plan, const Song& s, int p, bool on) {
    if (p < 0 || p >= kParts) return;
    plan.partOn[(size_t) p] = on;
    bool all = true; for (bool b : plan.partOn) all &= b; plan.ensemble = all ? 0 : -1;
    if (!on) { plan.joinLive[(size_t) p] = false; return; }
    Plan probe = plan; probe.joinLive[(size_t) p] = false;
    const Plan lp = livePlan(probe, s);
    plan.joinLive[(size_t) p] = resolveCell(lp, s, 0, p, plan.colour).role == Role::Rest;
}
Plan livePlan(const Plan& p, const Song& s) {
    Plan l = p;
    Section live = p.live; live.startBar = 0; live.endBar = std::max(1, s.bars); live.build = 0;
    if (live.name.empty()) live.name = "LIVE";
    // 1.17: a try-out follows the Mixer of the section it was built on as it is now (before: the balance it had when you
    // pressed PLAY IT stayed, and the faders you moved afterwards didn't reach what your keys played)
    if (p.liveFrom >= 0 && p.liveFrom < (int) p.sections.size()) live.mix = p.sections[(size_t) p.liveFrom].mix;
    else live.mix.clear();
    l.liveView = true;
    l.sections = {live};
    l.barIdea.clear();
    return l;
}

} // namespace bt

namespace bt {
// ---------------------------------------------------------------- recording into the sketch
static int lineFor(Song& s, LineRole r, const char* name) {
    for (int i = 0; i < (int) s.lines.size(); ++i) if (s.lines[(size_t) i].role == r) return i;
    Line l; l.name = name; l.role = r; l.on = true; s.lines.push_back(l);
    return (int) s.lines.size() - 1;
}
// 1.2: the chords Batuta reads from your tune alone (no chords or bass of yours yet): voiced as notes you can see
// and keep. The chords close around C4 (each chord moves to the nearest voicing of the next), the bass its root
// from C2 to B2. Each lasts as long as its chord.
// 1.2: time signatures the way Logic does them: bar 1's is the song's; one at a later bar lasts until the next one.
// Your notes stay where they are in time; the bar lines move.
void setMeterAt(Song& s, int bar, int num, int den) {
    num = std::clamp(num, 1, 32); den = den == 2 || den == 8 || den == 16 ? den : 4;
    if (bar <= 0) { s.num = num; s.den = den; }
    else {
        s.meter.erase(std::remove_if(s.meter.begin(), s.meter.end(), [bar] (const orch::MeterChange& m) { return m.bar == bar; }), s.meter.end());
        s.meter.push_back({bar, num, den});
    }
    std::sort(s.meter.begin(), s.meter.end(), [] (const orch::MeterChange& a, const orch::MeterChange& b) { return a.bar < b.bar; });
    std::vector<orch::MeterChange> clean; int pn = s.num, pd = s.den;   // a change that changes nothing goes
    for (auto& m : s.meter) if (m.bar > 0 && (m.num != pn || m.den != pd)) { clean.push_back(m); pn = m.num; pd = m.den; }
    s.meter = clean;
    analyse(s);
}
void removeMeterAt(Song& s, int bar) {
    s.meter.erase(std::remove_if(s.meter.begin(), s.meter.end(), [bar] (const orch::MeterChange& m) { return m.bar == bar; }), s.meter.end());
    analyse(s);
}
// 1.25: bar by bar. The bars where your own chords, pads or bass play keep them; the bars where only the tune plays
// (new bars you recorded later too) get Batuta's suggestion. Before, one chord line anywhere turned the suggestions off
// for the whole song, so bars added after keeping them got none.
static std::vector<char> ownChordBars(const Song& s) {
    std::vector<char> own((size_t) s.bars + 2, 0);
    for (auto& l : s.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Pad || l.role == LineRole::Bass))
        for (auto& n : l.notes) for (int b = std::max(0, s.barAt(n.start + 1e-6)); b <= std::min(s.bars, s.barAt(std::max(n.start, n.start + n.len - 1e-3))); ++b) own[(size_t) b] = 1;
    return own;
}
static bool tuneIn(const Song& s, double a, double z) {
    for (auto& l : s.lines) if (l.on && l.role == LineRole::Melody) for (auto& n : l.notes) if (n.start < z - 1e-6 && n.start + n.len > a + 1e-6) return true;
    return false;
}
static bool suggestHere(const Song& s, const ChordSpan& c, const std::vector<char>& own) {
    if (!c.chord.valid() || c.end <= c.start) return false;
    const int b0 = std::max(0, s.barAt(c.start + 1e-6)), b1 = std::min(s.bars, s.barAt(std::max(c.start, c.end - 1e-3)));
    for (int b = b0; b <= b1; ++b) if (own[(size_t) b]) return false;
    return tuneIn(s, c.start, c.end);
}
static void dropTuneChords(Song& s) {
    const auto own = ownChordBars(s);
    for (auto& c : s.chords) if (!c.edited && suggestHere(s, c, own)) c.chord = orch::Chord {};
}
bool chordsFromTune(const Song& s) {
    const auto own = ownChordBars(s);
    for (auto& c : s.chords) if (suggestHere(s, c, own)) return true;
    return false;
}
std::vector<std::pair<LineRole, SNote>> suggestedChordNotes(const Song& s) {
    std::vector<std::pair<LineRole, SNote>> v;
    std::vector<int> prev;
    const auto own = ownChordBars(s);
    size_t groupN = 0; double groupEnd = -1; orch::Chord groupChord;
    for (auto& c : s.chords) {
        if (!suggestHere(s, c, own)) { groupN = 0; continue; }   // 1.25: only where the tune plays alone
        auto pcs = orch::chordPcs(c.chord);
        // three or four tones closest to the last chord (or around E4)
        std::vector<int> best; int bestCost = 1 << 20;
        for (int base = 52; base <= 63; ++base) {
            std::vector<int> t;
            for (int pc : pcs) { int q = base; while (q % 12 != ((pc % 12) + 12) % 12) ++q; t.push_back(q); }
            std::sort(t.begin(), t.end());
            int cost = 0;
            if (prev.empty()) cost = std::abs(t.front() + t.back() - 2 * 62);
            else for (int q : t) { int m = 99; for (int r : prev) m = std::min(m, std::abs(q - r)); cost += m; }
            if (t.back() > 76) cost += 20;
            if (cost < bestCost) { bestCost = cost; best = t; }
        }
        // 1.70.3: the same chord going on into the next bar is held, one note across the bars (before: struck again in
        // every bar), as you would play it
        const bool same = groupN > 0 && std::abs(c.start - groupEnd) < 1e-3 && c.chord.root == groupChord.root && c.chord.type == groupChord.type && c.chord.bassPc() == groupChord.bassPc();
        if (same) {
            for (size_t k = v.size() - groupN; k < v.size(); ++k) v[k].second.len = std::max(0.1, c.end - v[k].second.start - 0.02);
            groupEnd = c.end;
            continue;
        }
        prev = best;
        const double len = std::max(0.1, c.end - c.start - 0.02);
        for (int q : best) v.push_back({LineRole::Harmony, SNote {c.start, len, q, 72, 0}});
        int b = 36; while (b % 12 != ((c.chord.bassPc() % 12) + 12) % 12) ++b;
        v.push_back({LineRole::Bass, SNote {c.start, len, b, 80, 0}});
        groupN = best.size() + 1; groupEnd = c.end; groupChord = c.chord;
    }
    return v;
}
int keepSuggestedChords(Song& s) {
    const auto v = suggestedChordNotes(s);
    if (v.empty()) return 0;
    auto lineFor = [&] (LineRole r, const char* name) {
        for (int i = 0; i < (int) s.lines.size(); ++i) if (s.lines[(size_t) i].role == r && s.lines[(size_t) i].on) return i;   // 1.25: your Chords / Bass line, the new bars added to it
        for (int i = 0; i < (int) s.lines.size(); ++i) if (s.lines[(size_t) i].role == r && s.lines[(size_t) i].notes.empty()) { s.lines[(size_t) i].on = true; return i; }
        s.lines.push_back(Line {name, r, {}, true}); return (int) s.lines.size() - 1;
    };
    const int ch = lineFor(LineRole::Harmony, "Chords"), bs = lineFor(LineRole::Bass, "Bass");
    int n = 0;
    for (auto& [r, x] : v) { SNote y = x; y.id = s.nextId++; s.lines[(size_t) (r == LineRole::Bass ? bs : ch)].notes.push_back(y); ++n; }
    for (auto& l : s.lines) std::sort(l.notes.begin(), l.notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
    return n;
}
// 1.64: you played your own chords and a tune: Batuta's chords from your tune alone, in place of yours (Chords and Bass)
bool hasOwnChordsAndTune(const Song& s) {
    bool own = false, tune = false;
    for (auto& l : s.lines) { if (!l.on || l.notes.empty()) continue; if (l.role == LineRole::Harmony || l.role == LineRole::Pad) own = true; if (l.role == LineRole::Melody) tune = true; }
    return own && tune;
}
int replaceWithSuggestedChords(Song& s) {
    Song t = s;
    for (auto& l : t.lines) if (l.role == LineRole::Harmony || l.role == LineRole::Pad || l.role == LineRole::Bass) l.notes.clear();
    t.chordEdits.clear(); t.chordEnds.clear();
    analyse(t);
    const int n = keepSuggestedChords(t);
    if (n == 0) return 0;
    s.lines = t.lines; s.nextId = std::max(s.nextId, t.nextId); s.chordEdits.clear(); s.chordEnds.clear();
    return n;
}
int addTake(Song& s, const std::vector<SNote>& take, std::vector<int>* linesTouched, bool tune, bool smart, int melOct, int bassOct) {
    if (take.empty()) return 0;
    // which line each note goes into
    std::vector<int> into(take.size(), -1);
    std::vector<int> moveBy(take.size(), 0);
    int smartB = s.splitAt;   // 1.72.5: Smart's split follows your hands through the take, from your split
    if (s.recInto >= 0 && s.recInto < (int) s.lines.size()) std::fill(into.begin(), into.end(), s.recInto);
    else {
        for (size_t i = 0; i < take.size(); ++i) {
            const auto& n = take[i];
            if (smart) {   // 1.37: Smart, the same rule as live (smartHands): the keys down together with this note
                std::vector<int> held;
                for (size_t j = 0; j < take.size(); ++j) {
                    const auto& o = take[j];
                    if (j == i || (o.start < n.start + n.len - 0.05 && o.start + o.len > n.start + 0.05)) held.push_back(o.pitch);
                }
                std::sort(held.begin(), held.end()); held.erase(std::unique(held.begin(), held.end()), held.end());
                std::vector<int> lo, md, tp; smartHands(held, tune, lo, md, tp, smartB);
                const auto has = [&] (const std::vector<int>& v) { return std::find(v.begin(), v.end(), n.pitch) != v.end(); };
                const LineRole r = has(tp) ? LineRole::Melody : has(lo) ? LineRole::Bass : LineRole::Harmony;
                into[i] = lineFor(s, r, r == LineRole::Melody ? "Lead" : r == LineRole::Bass ? "Bass" : "Harmony");
                continue;
            }
            const bool right = tune && n.pitch >= s.splitAt;
            // the notes sounding with it in the same hand
            bool lowest = true, highest = true;
            for (size_t j = 0; j < take.size(); ++j) {
                if (j == i) continue;
                const auto& o = take[j];
                if (tune && (o.pitch >= s.splitAt) != right) continue;
                const bool together = o.start < n.start + n.len - 0.05 && o.start + o.len > n.start + 0.05;
                if (!together) continue;
                if (o.pitch < n.pitch) lowest = false;
                if (o.pitch > n.pitch) highest = false;
            }
            // from the split up (Logic's C4) every note is the tune (the idea writes the second voice);
            // below it the lowest note is the bass and the rest the chords
            (void) highest;
            // 1.59: three or more keys together in the left hand are a chord: all of them stay in the Chords line, and Batuta
            // writes the bass on its own line an octave below (after). Two keys: the lower is the bass, as before
            int together = 0;
            for (size_t j = 0; j < take.size(); ++j) { if (j == i) continue; const auto& o = take[j]; if (tune && (o.pitch >= s.splitAt) != right) continue; together += o.start < n.start + n.len - 0.05 && o.start + o.len > n.start + 0.05; }
            // ...unless your lowest key is far under the others (a pianist's bass, an octave and more below the chord): it is the bass
            int nextUp = 128; for (size_t j = 0; j < take.size(); ++j) { if (j == i) continue; const auto& o = take[j]; if ((tune && (o.pitch >= s.splitAt) != right) || o.pitch <= n.pitch) continue; if (o.start < n.start + n.len - 0.05 && o.start + o.len > n.start + 0.05) nextUp = std::min(nextUp, o.pitch); }
            const bool ownBass = together < 2 || nextUp - n.pitch >= 10;
            const LineRole r = right ? LineRole::Melody : (lowest && ownBass ? LineRole::Bass : LineRole::Harmony);
            into[i] = lineFor(s, r, r == LineRole::Melody ? "Lead" : r == LineRole::Bass ? "Bass" : "Harmony");
            moveBy[i] = 12 * (right ? melOct : bassOct);
        }
    }
    if (linesTouched) { linesTouched->clear(); for (int li : into) if (li >= 0 && std::find(linesTouched->begin(), linesTouched->end(), li) == linesTouched->end()) linesTouched->push_back(li); }
    // replace: the bars of the take, in the lines it plays into
    double t0 = 1e18, t1 = -1;
    for (auto& n : take) { t0 = std::min(t0, n.start); t1 = std::max(t1, n.start + n.len); }
    const int b0 = s.barAt(t0 + 1e-6), b1 = s.barAt(std::max(t0, t1 - 1e-3)) + 1;
    const double from = s.barStart(b0), to = s.barStart(b1);
    // 1.59: the bass Batuta wrote under your chords there before (an octave under their lowest key) goes when you record
    // those bars again, so the new chords get their own
    bool takeHasChords = false; for (int li : into) takeHasChords |= li >= 0 && li < (int) s.lines.size() && s.lines[(size_t) li].role == LineRole::Harmony;
    if (s.recReplace && takeHasChords) {
        for (auto& bl : s.lines) {
            if (bl.role != LineRole::Bass) continue;
            bool playedInto = false; for (int li : into) playedInto |= li >= 0 && &s.lines[(size_t) li] == &bl;
            if (playedInto) continue;
            bl.notes.erase(std::remove_if(bl.notes.begin(), bl.notes.end(), [&] (const SNote& b) {
                if (b.start < from - 1e-6 || b.start >= to - 1e-6) return false;
                int lo = 127, cnt = 0;
                for (auto& l : s.lines) if (l.role == LineRole::Harmony) for (auto& o : l.notes) if (o.start <= b.start + 0.05 && o.start + o.len > b.start + 0.05) { lo = std::min(lo, o.pitch); ++cnt; }
                return cnt >= 3 && (b.pitch == lo - 12 || b.pitch == lo);
            }), bl.notes.end());
        }
    }
    if (s.recReplace) {
        std::vector<bool> touched(s.lines.size(), false);
        for (int li : into) if (li >= 0 && li < (int) touched.size()) touched[(size_t) li] = true;
        for (size_t li = 0; li < s.lines.size(); ++li) if (touched[li]) {
            auto& v = s.lines[li].notes;
            v.erase(std::remove_if(v.begin(), v.end(), [&] (const SNote& n) { return n.start >= from - 1e-6 && n.start < to - 1e-6; }), v.end());
        }
    }
    int added = 0;
    for (size_t i = 0; i < take.size(); ++i) {
        const int li = into[i]; if (li < 0 || li >= (int) s.lines.size()) continue;
        auto& v = s.lines[(size_t) li].notes;
        // the same note again (Logic playing the old region under the take): once is enough
        bool dup = false;
        for (auto& o : v) if (o.pitch == take[i].pitch + moveBy[i] && std::abs(o.start - take[i].start) < 0.03) { dup = true; break; }
        if (dup) continue;
        SNote x = take[i]; x.pitch = std::clamp(x.pitch + moveBy[i], 0, 127); x.id = s.nextId++; v.push_back(x); ++added;
    }
    {   // 1.59: chords you played (3 keys or more together) with no bass of yours there: the bass on its own line, an octave
        // under your lowest key, so it shows (in green) and you can change it. The chords keep all their notes
        int chordLine = -1; for (int li : into) if (li >= 0 && li < (int) s.lines.size() && s.lines[(size_t) li].role == LineRole::Harmony) { chordLine = li; break; }
        bool yoursBass = false;
        for (auto& l : s.lines) if (l.role == LineRole::Bass) for (auto& n : l.notes) yoursBass |= n.start >= from - 1e-6 && n.start < to - 1e-6;
        if (chordLine >= 0 && !yoursBass) {
            std::vector<SNote> mine; for (size_t i = 0; i < take.size(); ++i) if (into[i] == chordLine) { SNote x = take[i]; x.pitch += moveBy[i]; mine.push_back(x); }
            std::sort(mine.begin(), mine.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
            std::vector<SNote> bass;
            for (size_t i = 0; i < mine.size(); ++i) {   // each moment a new set of 3+ keys sounds: its lowest key, an octave down, until the next
                const double t = mine[i].start;
                // 1.62: the keys of this chord: not the last chord's, still held a moment into it (legato chord changes). Before,
                // the old chord's lowest key was taken again and the new chord got no bass of its own
                std::vector<const SNote*> on; for (auto& o : mine) if (o.start <= t + 0.05 && o.start + o.len > t + 0.3) on.push_back(&o);
                if (on.size() < 3) continue;
                int lo = 127; double end = t; for (auto* o : on) { lo = std::min(lo, o->pitch); end = std::max(end, o->start + o->len); }
                const int q = lo - 12 >= 28 ? lo - 12 : lo;
                if (!bass.empty() && bass.back().pitch == q && bass.back().start + bass.back().len > t - 0.05) continue;   // the same bass still sounding
                if (!bass.empty() && bass.back().start + bass.back().len > t) bass.back().len = std::max(0.05, t - bass.back().start);
                SNote b; b.start = t; b.len = std::max(0.05, end - t); b.pitch = q; b.vel = mine[i].vel; bass.push_back(b);
            }
            if (!bass.empty()) {
                const int bl = lineFor(s, LineRole::Bass, "Bass");
                auto& v = s.lines[(size_t) bl].notes;
                for (auto& b : bass) { SNote x = b; x.id = s.nextId++; v.push_back(x); }
                if (linesTouched && std::find(linesTouched->begin(), linesTouched->end(), bl) == linesTouched->end()) linesTouched->push_back(bl);
            }
        }
    }
    for (auto& l : s.lines) std::sort(l.notes.begin(), l.notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
    while (s.barStart(s.bars) < t1 - 1e-6 && s.bars < 2048) ++s.bars;
    return added;
}
bool inSketch(const Song& s, double beat, int pitch, double tol) {
    for (auto& l : s.lines) {
        if (!l.on) continue;
        auto it = std::lower_bound(l.notes.begin(), l.notes.end(), beat - tol, [] (const SNote& n, double b) { return n.start < b; });
        for (; it != l.notes.end() && it->start <= beat + tol; ++it) if (it->pitch == pitch) return true;
    }
    return false;
}
} // namespace bt

namespace bt {
// ---------------------------------------------------------------- what each line is
namespace {
struct LineFacts { double meanPitch = 0; double poly = 0; int notes = 0; };
LineFacts factsOf(const Line& l) {
    LineFacts f; f.notes = (int) l.notes.size();
    if (l.notes.empty()) return f;
    double sum = 0; int together = 0;
    for (size_t i = 0; i < l.notes.size(); ++i) {
        sum += l.notes[i].pitch;
        for (size_t j = 0; j < l.notes.size(); ++j) if (j != i) {
            const auto& a = l.notes[i]; const auto& b = l.notes[j];
            if (b.start > a.start + a.len) break;
            if (b.start < a.start + a.len - 0.05 && b.start + b.len > a.start + 0.05) { ++together; break; }
        }
    }
    f.meanPitch = sum / (double) l.notes.size(); f.poly = (double) together / (double) l.notes.size();
    return f;
}
// how many of b's notes start together with one of a's
double together(const Line& a, const Line& b) {
    if (b.notes.empty()) return 0;
    int hit = 0;
    for (auto& n : b.notes) {
        auto it = std::lower_bound(a.notes.begin(), a.notes.end(), n.start - 0.06, [] (const SNote& x, double t) { return x.start < t; });
        if (it != a.notes.end() && it->start <= n.start + 0.06) ++hit;
    }
    return (double) hit / (double) b.notes.size();
}
// one piano part into lead, harmony and bass, like two hands (split at splitAt)
void splitHands(Song& s, int li) {
    const Line src = s.lines[(size_t) li];
    Line lead {src.name + " (lead)", LineRole::Melody, {}, src.on}, harm {src.name + " (harmony)", LineRole::Harmony, {}, src.on}, bass {src.name + " (bass)", LineRole::Bass, {}, src.on};
    const auto& v = src.notes;
    for (size_t i = 0; i < v.size(); ++i) {
        const auto& n = v[i];
        const bool right = n.pitch >= s.splitAt;
        bool lowest = true, highest = true;
        for (size_t j = 0; j < v.size(); ++j) {
            if (j == i) continue;
            const auto& o = v[j];
            if ((o.pitch >= s.splitAt) != right) continue;
            if (!(o.start < n.start + n.len - 0.05 && o.start + o.len > n.start + 0.05)) continue;
            if (o.pitch < n.pitch) lowest = false;
            if (o.pitch > n.pitch) highest = false;
        }
        (right ? (highest ? lead : harm) : (lowest ? bass : harm)).notes.push_back(n);
    }
    s.lines.erase(s.lines.begin() + li);
    int at = li;
    for (auto* l : {&lead, &harm, &bass}) if (!l->notes.empty()) s.lines.insert(s.lines.begin() + at++, *l);
}
}

std::vector<std::string> guessLineRoles(Song& s, int from) {
    std::vector<std::string> said;
    from = std::clamp(from, 0, (int) s.lines.size());
    for (auto& l : s.lines) std::sort(l.notes.begin(), l.notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
    // the names first
    std::vector<bool> named(s.lines.size(), false);
    for (int i = from; i < (int) s.lines.size(); ++i) {
        const LineRole r = roleFromTrackName(s.lines[(size_t) i].name);
        if (r != LineRole::Other) { s.lines[(size_t) i].role = r; named[(size_t) i] = true; said.push_back(s.lines[(size_t) i].name + ": " + lineRoleName(r) + " (its name)"); }
    }
    std::vector<int> open;
    for (int i = from; i < (int) s.lines.size(); ++i) if (!named[(size_t) i] && !s.lines[(size_t) i].notes.empty()) open.push_back(i);
    if (open.empty()) return said;
    auto has = [&] (LineRole r) { for (auto& l : s.lines) if (l.role == r && !l.notes.empty()) return true; return false; };
    // a single part with chords and no names: a pianist's two hands
    if (open.size() == 1 && (int) s.lines.size() - from == 1) {
        const auto f = factsOf(s.lines[(size_t) open[0]]);
        if (f.poly > 0.25) {
            const std::string nm = s.lines[(size_t) open[0]].name;
            splitHands(s, open[0]);
            said.push_back(nm + ": split like two hands into lead, harmony and bass");
            return said;
        }
    }
    // several lines: chords are harmony; of the single-note lines, the highest is the lead, the lowest the bass
    std::vector<std::pair<double, int>> mono;
    for (int i : open) {
        const auto f = factsOf(s.lines[(size_t) i]);
        if (f.poly > 0.35) { s.lines[(size_t) i].role = LineRole::Harmony; said.push_back(s.lines[(size_t) i].name + ": harmony (it plays chords)"); }
        else mono.push_back({f.meanPitch, i});
    }
    std::sort(mono.begin(), mono.end());
    if (!mono.empty() && !has(LineRole::Bass) && (mono.size() > 1 || mono.front().first < 52)) {
        const int i = mono.front().second; s.lines[(size_t) i].role = LineRole::Bass; said.push_back(s.lines[(size_t) i].name + ": bass (the lowest)"); mono.erase(mono.begin());
    }
    if (!mono.empty() && !has(LineRole::Melody)) {
        const int i = mono.back().second; s.lines[(size_t) i].role = LineRole::Melody; said.push_back(s.lines[(size_t) i].name + ": lead (the highest)"); mono.pop_back();
    }
    // the rest: moving with the lead = second voice, on its own = counter-line
    const Line* lead = nullptr; for (auto& l : s.lines) if (l.role == LineRole::Melody && !l.notes.empty()) { lead = &l; break; }
    Line leadCopy; if (lead) leadCopy = *lead;
    for (auto& [mp, i] : mono) {
        auto& l = s.lines[(size_t) i];
        const double t = lead ? together(leadCopy, l) : 0;
        if (t > 0.6) { l.role = LineRole::SecondVoice; said.push_back(l.name + ": second voice (it moves with the lead)"); }
        else if (lead) { l.role = LineRole::Counter; said.push_back(l.name + ": counter-line (it moves on its own)"); }
        else { l.role = LineRole::Harmony; said.push_back(l.name + ": harmony"); }
    }
    return said;
}

std::vector<std::string> importIntoSong(Song& s, const MidiRead& r, double at) {
    const int from = (int) s.lines.size();
    for (auto& t : r.tracks) {
        Line l; l.name = t.name.empty() ? std::string("Imported ") + std::to_string(s.lines.size() - from + 1) : t.name;
        l.notes = t.notes; l.on = true;
        for (auto& n : l.notes) { n.start += at; n.id = s.nextId++; }
        if (!l.notes.empty()) s.lines.push_back(l);
    }
    auto said = guessLineRoles(s, from);
    // lines of the same kind as one you have: put them together (one lead, one bass...)
    for (int i = (int) s.lines.size() - 1; i >= from; --i) {
        const LineRole r = s.lines[(size_t) i].role;
        if (r == LineRole::Other || r == LineRole::Harmony) continue;
        for (int j = 0; j < from; ++j) if (s.lines[(size_t) j].role == r) {
            auto& dst = s.lines[(size_t) j].notes;
            dst.insert(dst.end(), s.lines[(size_t) i].notes.begin(), s.lines[(size_t) i].notes.end());
            std::sort(dst.begin(), dst.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
            s.lines.erase(s.lines.begin() + i);
            break;
        }
    }
    double last = 0; for (auto& l : s.lines) for (auto& n : l.notes) last = std::max(last, n.start + n.len);
    while (s.barStart(s.bars) < last - 1e-6 && s.bars < 2048) ++s.bars;
    return said;
}

// ---------------------------------------------------------------- 1.1: reharmonize
const char* moodName(Mood m) {
    static const char* n[] = {"Richer", "Darker", "Brighter", "More modal", "Simpler", "Surprise me",
                              "Wonder", "Heroic", "Nostalgia", "Sadness", "Mystery", "Menace", "Tension", "Peace", "Love"};
    return n[std::clamp((int) m, 0, (int) Mood::Count - 1)];
}
const char* moodSays(Mood m) {
    static const char* n[] = {"", "", "", "", "", "",
        "awe, discovery, magic", "triumph, victory, the hero", "longing, bittersweet, memory", "loss, grief, fate",
        "intrigue, unease, secrets", "danger, villains, dread", "action, urgency, escalation", "calm, hope, homecoming", "tenderness, romance"};
    return n[std::clamp((int) m, 0, (int) Mood::Count - 1)];
}
// ---------------------------------------------------------------- 1.72: film score moves
static std::string nameAt(const Song& s, const orch::Chord& c, double beat);
const std::vector<FilmMove>& filmMoves() {
    using M = Mood;
    static const std::vector<FilmMove> v = {
        // wonder, awe and magic
        {"Major third up", "C E", false, "awe, discovery, a vast view", M::Wonder},
        {"Major third down", "C Ab", false, "majesty, reverence, wonder", M::Wonder},
        {"Minor third down, major", "C A", false, "sudden uplift, joy, a new world", M::Wonder},
        {"Lydian lift", "C D C", false, "magic, flight, childhood wonder", M::Wonder},
        {"Fantasy fifth", "Cm F", true, "fantasy, setting off, a journey begins", M::Wonder},
        {"Hexatonic pole", "C Abm", false, "otherworldly, uncanny, the supernatural", M::Wonder},
        {"Major chords planing up", "C D E", false, "soaring, rising, take-off", M::Wonder},
        {"Augmented in between", "C C+ F", false, "dream, shimmer, transformation", M::Wonder},
        {"Whole-tone shift", "C+ D+", false, "dream, memory, floating", M::Wonder},
        // heroic and triumphant
        {"The rising borrowed cadence", "Ab Bb C", false, "triumph, victory, the hero arrives", M::Heroic},
        {"Hope with a threat", "C Ab F", false, "heroic, hopeful, danger on the horizon", M::Heroic},
        {"Minor-key hero", "Cm Ab F", true, "modern heroism, resolve", M::Heroic},
        {"Epic minor loop", "Cm Ab Eb Bb", true, "epic, driving, battle", M::Heroic},
        {"Mixolydian return", "C Bb F C", false, "adventure, rugged, the open road", M::Heroic},
        {"Bright II for V", "C D C", false, "fanfare, confidence, a lift", M::Heroic},
        {"Flat seven to home", "Bb C", false, "strength, arrival without sweetness", M::Heroic},
        {"Key up a half step", "C Db", false, "rising stakes, a bigger restatement", M::Heroic},
        {"Key up a whole step", "C D", false, "final triumph, catharsis", M::Heroic},
        {"Major chords a minor third up", "C Eb Gb", false, "scale, grandeur, a massive reveal", M::Heroic},
        // nostalgia, longing, bittersweet
        {"Major to minor iv", "C Fm", false, "bittersweet, longing, missing someone", M::Nostalgia},
        {"IV, iv, home", "F Fm C", false, "nostalgia, tender farewell", M::Nostalgia},
        {"Minor plagal", "Fm C", false, "bittersweet peace, home at last", M::Nostalgia},
        {"Tender third", "C Em F", false, "gentle, tender, innocent", M::Nostalgia},
        {"Secondary pull", "C E Am", false, "yearning, heartfelt", M::Nostalgia},
        {"Emotional loop", "Am F C G", false, "emotional, open-hearted", M::Nostalgia},
        {"Minor v", "C Gm", false, "melancholy, wistful, a fading day", M::Nostalgia},
        {"Lonely but warm", "Ab Gm Cm Gm", true, "solitude with warmth, space", M::Nostalgia},
        {"Picardy ending", "Cm C", true, "hope after sorrow, light breaks", M::Nostalgia},
        {"Backdoor home", "Fm7 Bb7 C", false, "warm homecoming, relief", M::Nostalgia},
        // sadness, loss and tragedy
        {"Major to minor, same root", "C Cm", false, "loss, a hope dying", M::Sadness},
        {"Neapolitan", "Cm Db", true, "tragedy, fate, grief", M::Sadness},
        {"Neapolitan cadence", "Db G Cm", true, "tragic ending, inevitability", M::Sadness},
        {"Minor plagal in minor", "Cm Fm Cm", true, "solemn, funeral, mourning", M::Sadness},
        {"Lament bass", "Cm Gm/Bb Fm/Ab G", true, "grief, lament", M::Sadness},
        {"Dramatic sorrow", "Cm Ab Fm G", true, "dramatic sorrow, heartbreak", M::Sadness},
        {"Falling flamenco line", "Cm Bb Ab G", true, "fate, passion, doom", M::Sadness},
        {"Deceptive in minor", "G Ab", true, "a blow, sudden sorrow", M::Sadness},
        // mystery and suspense
        {"Minor third up, minor", "Cm Ebm", true, "mystery, intrigue, spies", M::Mystery},
        {"Minor down a major third", "Cm Abm", true, "sinister magic, a spell, concealment", M::Mystery},
        {"Hovering flat six", "Cm Abmaj7 Cm", true, "suspended, searching, unease", M::Mystery},
        {"Pedal under change", "C Db/C Bb/C", false, "suspense, building dread", M::Mystery},
        {"Unresolved sus", "Csus2 Fsus2 Gsus4", false, "open question, waiting", M::Mystery},
        {"Minor planing", "Cm Dbm Dm", true, "creeping unease, investigation", M::Mystery},
        {"Minor to major-seventh V", "Cm Gmaj7", true, "eerie playfulness, satire", M::Mystery},
        // menace, danger and villains
        {"Tritone, minor", "Cm F#m", true, "menace, evil, the enemy", M::Menace},
        {"Tritone, major", "C F#", false, "alien power, otherness", M::Menace},
        {"Phrygian half step", "Cm Db Cm", true, "threat, dark ritual", M::Menace},
        {"Minor half step down", "Cm Bm Cm", true, "creeping dread, stalking", M::Menace},
        {"Diminished chain", "Co Ebo F#o", true, "panic, peril, chase", M::Menace},
        {"Two keys at once", "C Db/C", false, "chaos, horror, clash", M::Menace},
        {"Minor down a half step, major", "Cm B", true, "dark majesty, the villain's entrance", M::Menace},
        // tension and action
        {"Driving loop", "Cm Ab Bb", true, "action, momentum, urgency", M::Tension},
        {"Phrygian pedal", "Cm Db/C Cm", true, "tension, a fight about to start", M::Tension},
        {"Rising half steps", "Cm C#m Dm", true, "escalation, countdown", M::Tension},
        {"Rising thirds", "Cm Ebm F#m", true, "chase, rising panic", M::Tension},
        {"Stop on flat six", "Cm Ab", true, "impact, a cliffhanger", M::Tension},
        // peace, hope and resolution
        {"Amen", "F C", false, "peace, faith, calm", M::Peace},
        {"Open colours", "Cadd9 Fadd9", false, "landscape, openness, dawn", M::Peace},
        {"Deceptive surprise", "G Am", false, "a lump in the throat, unexpected emotion", M::Peace},
        {"Deceptive awe", "G Ab", false, "surprise awe, a door opening", M::Peace},
        {"Slow arrival", "Dm7 G7sus4 C", false, "gentle resolution, homecoming", M::Peace},
        // love and tenderness
        {"The falling inner voice", "C Cmaj7 C7 F", false, "tenderness, longing, romance", M::Love},
        {"Rising inner voice", "C C+ C6 C7", false, "hope, anticipation, falling in love", M::Love},
        {"Minor line cliche", "Cm Cmmaj7 Cm7 Cm6", true, "wistful romance, memory", M::Love},
    };
    return v;
}
// "Ab", "F#m", "Gm/Bb", "C+", "Co", "G7sus4", "Cmmaj7": a chord written in C
static bool parseFilmChord(const std::string& w, orch::Chord& c) {
    auto pcOf = [] (const std::string& t, size_t& i) -> int {
        static const int base[7] = {9, 11, 0, 2, 4, 5, 7};   // A..G
        if (i >= t.size() || t[i] < 'A' || t[i] > 'G') return -1;
        int pc = base[t[i] - 'A']; ++i;
        if (i < t.size() && t[i] == 'b') { --pc; ++i; } else if (i < t.size() && t[i] == '#') { ++pc; ++i; }
        return (pc % 12 + 12) % 12;
    };
    size_t i = 0; const int root = pcOf(w, i); if (root < 0) return false;
    const size_t sl = w.find('/', i);
    const std::string q = w.substr(i, sl == std::string::npos ? std::string::npos : sl - i);
    static const std::map<std::string, const char*> ids = {{"", "maj"}, {"m", "min"}, {"+", "aug"}, {"o", "dim"}, {"o7", "dim7"}, {"maj7", "maj7"}, {"m7", "m7"},
        {"7", "7"}, {"sus2", "sus2"}, {"sus4", "sus4"}, {"add9", "add9"}, {"6", "6"}, {"m6", "m6"}, {"mmaj7", "mmaj7"}, {"7sus4", "7sus4"}};
    auto it = ids.find(q); if (it == ids.end()) return false;
    const int t = orch::chordTypeIndex(it->second); if (t < 0) return false;
    c.root = root; c.type = t; c.bass = -1;
    if (sl != std::string::npos) { size_t j = sl + 1; const int b = pcOf(w, j); if (b >= 0 && b != root) c.bass = b; }
    return true;
}
// how well your tune sits on a chord over [a, b): 1 = every note a chord tone, lower with clashing notes (short notes off
// the beat count half: they pass)
static double tuneFit(const Song& s, const std::vector<SNote>& tune, const orch::Chord& c, double a, double b) {
    const auto pcs = orch::chordPcs(c);
    const auto& T = orch::chordTypes();
    const int fam = c.type >= 0 && c.type < (int) T.size() ? T[(size_t) c.type].family : 0;   // 0 major, 1 minor, 2 dominant, 3 sus, 4 dim, 5 aug
    double tot = 0, good = 0;
    for (auto& n : tune) {
        const double ov = std::min(b, n.start + n.len) - std::max(a, n.start);
        if (ov <= 1e-3) continue;
        const bool passing = n.len < 0.5 && strongBeat(n.start, s) < 0.5;
        const double w = ov * (passing ? 0.5 : 1.0);
        const int pc = ((n.pitch % 12) + 12) % 12, iv = ((pc - c.root) % 12 + 12) % 12;
        double q;
        if (std::find(pcs.begin(), pcs.end(), pc) != pcs.end()) q = 1.0;
        else switch (iv) {
            case 2: q = 0.75; break;                                    // a 9th
            case 9: q = fam == 4 ? 0.5 : 0.7; break;                    // a 6th / 13th
            case 5: q = fam == 1 || fam == 3 ? 0.7 : 0.15; break;       // an 11th: fine on minor, an avoid note on major
            case 11: q = fam == 0 ? 0.6 : fam == 1 ? 0.45 : 0.1; break; // a major 7th
            case 10: q = fam == 1 || fam == 3 ? 0.65 : fam == 2 ? 1.0 : 0.25; break;
            case 6: q = fam == 0 ? 0.5 : 0.1; break;                    // a #11 (Lydian)
            case 8: q = fam == 1 ? 0.4 : 0.15; break;
            default: q = 0.05; break;                                   // b9, a clash with the 3rd
        }
        tot += w; good += w * q;
    }
    return tot > 0 ? good / tot : 1.0;
}
static std::vector<ReharmOption> filmOptions(const Song& s, int fromBar, int toBar, Mood mood, int count) {
    std::vector<ReharmOption> out;
    const ReharmOption cur = currentChords(s, fromBar, toBar);
    const double A = s.barStart(fromBar), B = s.barStart(toBar);
    if (B <= A + 1e-6) return out;
    std::vector<SNote> tune; for (auto& l : s.lines) if (l.on && l.role == LineRole::Melody) for (auto& n : l.notes) if (n.start < B && n.start + n.len > A) tune.push_back(n);
    // your chords' places: each chord's start and end inside the bars
    std::vector<std::pair<double, double>> slots;
    for (auto& c : s.chords) if (c.chord.valid() && c.end > A + 1e-6 && c.start < B - 1e-6) slots.push_back({std::max(A, c.start), std::min(B, c.end)});
    if (slots.empty()) slots.push_back({A, B});
    const KeySpan* k = s.keyAtBar(fromBar);
    const int tonic = k ? k->tonic : 0; const bool minorKey = k && k->mode != 0;
    struct Cand { ReharmOption o; double fit; size_t order; };
    std::vector<Cand> cands;
    const auto& moves = filmMoves();
    for (size_t mi = 0; mi < moves.size(); ++mi) {
        const auto& mv = moves[mi];
        if (mv.mood != mood) continue;
        std::vector<orch::Chord> inC;
        { std::string w; const std::string all = std::string(mv.chords) + " ";
          for (char ch : all) { if (ch == ' ') { if (!w.empty()) { orch::Chord c; if (parseFilmChord(w, c)) inC.push_back(c); w.clear(); } } else w += ch; } }
        const int M = (int) inC.size();
        if (M == 0) continue;
        std::vector<bool> flatWritten;   // 1.72.1: which of the move's chords are written with a flat
        { std::string w; for (char ch : std::string(mv.chords) + " ") { if (ch == ' ') { if (!w.empty()) flatWritten.push_back(w.size() > 1 && w[1] == 'b'); w.clear(); } else w += ch; } }
        flatWritten.resize((size_t) M, false);
        // where the chords go: on your chords when there are as many, else the bars shared out evenly (to the beat)
        std::vector<std::pair<double, double>> places;
        const int N = (int) slots.size();
        if (N == M) places = slots;
        else if (N > M && N % M == 0) { const int g = N / M; for (int i = 0; i < M; ++i) places.push_back({slots[(size_t) (i * g)].first, slots[(size_t) (i * g + g - 1)].second}); }
        else {
            const double total = B - A; const double beat = s.beatLen(fromBar);
            if (total / beat < M - 1e-6) continue;   // more chords than beats
            double prev = A;
            for (int i = 1; i <= M; ++i) {
                double e = i == M ? B : A + std::round(total * i / M / beat) * beat;
                e = std::clamp(e, prev + beat, B - (M - i) * beat);
                places.push_back({prev, e}); prev = e;
            }
        }
        // 1.72.1: the move starts FROM the chord you have there: it stays as it is, and the move's other chords follow
        // from it (a major third up from your D is F sharp). Only moves that start on a chord like yours (major on a
        // major chord, minor on a minor one). With no chord there yet: from the key's home
        std::vector<int> anchors;
        auto addA = [&] (int r) { r = ((r % 12) + 12) % 12; if (std::find(anchors.begin(), anchors.end(), r) == anchors.end()) anchors.push_back(r); };
        const ChordSpan* first = s.chordAt(A + 1e-3);
        const bool keepFirst = first && first->chord.valid() && M >= 2;
        if (keepFirst) {
            auto fam = [] (const orch::Chord& c) { const auto& T = orch::chordTypes(); int f = c.type >= 0 && c.type < (int) T.size() ? T[(size_t) c.type].family : 0; return f == 2 ? 0 : f; };   // a 7th chord counts as major
            const int fu = fam(first->chord), fm = fam(inC.front());
            if (fu != fm && fu != 3 && fm != 3) continue;   // a move from a major chord doesn't start on your minor one (sus: either)
            addA(first->chord.root - inC.front().root);
        } else {
            if (mv.minor == minorKey) addA(tonic); else addA(mv.minor ? tonic + 9 : tonic + 3);
            addA(tonic);
        }
        Cand best; best.fit = -1;
        for (int R : anchors) {
            ReharmOption o; o.label = mv.name; o.says = mv.feels;
            double sum = 0, wsum = 0, worst = 1;
            for (int i = 0; i < M; ++i) {
                orch::Chord c = inC[(size_t) i]; c.root = (c.root + R) % 12; if (c.bass >= 0) c.bass = (c.bass + R) % 12;
                if (i == 0 && keepFirst) c = first->chord;   // yours, exactly (its 7th, its bass)
                const double a = places[(size_t) i].first, b = places[(size_t) i].second;
                const double f = tuneFit(s, tune, c, a, b);
                sum += f * (b - a); wsum += b - a; worst = std::min(worst, f);
                o.starts.push_back(a); o.ends.push_back(b); o.chords.push_back(c);
                {   // 1.72.1: a move written with a flat (Ab) is spelled with flats (Bb, not A#)
                    std::string nm = nameAt(s, c, a);
                    if (!(i == 0 && keepFirst) && flatWritten[(size_t) i]) {
                        static const std::pair<const char*, const char*> en[5] = {{"A\xe2\x99\xaf", "B\xe2\x99\xad"}, {"C\xe2\x99\xaf", "D\xe2\x99\xad"}, {"D\xe2\x99\xaf", "E\xe2\x99\xad"}, {"F\xe2\x99\xaf", "G\xe2\x99\xad"}, {"G\xe2\x99\xaf", "A\xe2\x99\xad"}};
                        for (auto [x, y] : en) { const std::string sx(x); if (nm.rfind(sx, 0) == 0) { nm = std::string(y) + nm.substr(sx.size()); break; } }
                        for (auto [x, y] : en) { const std::string sx = "/" + std::string(x); const size_t q = nm.find(sx); if (q != std::string::npos) { nm = nm.substr(0, q) + "/" + y + nm.substr(q + sx.size()); break; } }
                    }
                    o.names.push_back(nm);
                }
            }
            const double fit = wsum > 0 ? sum / wsum : 0;
            o.changed = 0;
            for (size_t i = 0; i < o.chords.size(); ++i) { const ChordSpan* was = s.chordAt(o.starts[i] + 1e-3); o.changed += !(was && was->chord == o.chords[i] && std::abs(was->start - o.starts[i]) < 1e-3); }
            if (o.changed == 0) continue;
            if (worst < 0.45 || fit < 0.62) continue;   // your tune would clash
            if (fit > best.fit) { best.o = o; best.fit = fit; best.order = mi; }
        }
        if (best.fit >= 0) cands.push_back(best);
    }
    std::stable_sort(cands.begin(), cands.end(), [] (const Cand& a, const Cand& b) { return a.fit > b.fit + 0.04 || (std::abs(a.fit - b.fit) <= 0.04 && a.order < b.order); });
    for (auto& c : cands) {
        bool dup = false; for (auto& x : out) dup |= x.chords == c.o.chords && x.starts == c.o.starts;
        if (!dup) out.push_back(c.o);
        if ((int) out.size() >= count) break;
    }
    return out;
}
ReharmOption currentChords(const Song& s, int fromBar, int toBar) {
    ReharmOption o; o.label = "Your chords";
    for (auto& c : s.chords) {
        if (c.bar < fromBar || c.bar >= toBar || !c.chord.valid()) continue;
        o.starts.push_back(c.start); o.chords.push_back(c.chord); o.names.push_back(c.name);
    }
    return o;
}
static std::string nameAt(const Song& s, const orch::Chord& c, double beat) {
    const KeySpan* k = s.keyAtBar(s.barAt(beat + 1e-6));
    return chordLabel(c, k ? k->tonic : 0, k ? k->mode : 0);
}
// 1.84.4, your rule: a reharmonization always listens to the melody: a chord that rubs a semitone against a melody note
// that lasts (or falls on the beat) is left out; the ones that sit with the melody come first
static std::vector<ReharmOption> withTheMelody(const Song& s, std::vector<ReharmOption> v, int fromBar, int toBar) {
    std::vector<SNote> mel;
    const double a = s.barStart(std::max(0, fromBar)), b = s.barStart(std::min(s.bars, toBar));
    for (auto& l : s.lines) if (l.on && l.role == LineRole::Melody) for (auto& n : l.notes) if (n.start < b - 1e-6 && n.start + n.len > a + 1e-6) mel.push_back(n);
    if (mel.empty() || v.empty()) return v;
    auto clashes = [&] (const ReharmOption& o) {
        int bad = 0;
        for (size_t i = 0; i < o.starts.size() && i < o.chords.size(); ++i) {
            if (!o.chords[i].valid()) continue;
            const double c0 = o.starts[i], c1 = i + 1 < o.starts.size() ? o.starts[i + 1] : (!o.ends.empty() && i < o.ends.size() ? o.ends[i] : b);
            const auto pcs = orch::chordPcs(o.chords[i]);
            auto in = [&] (int pc) { return std::find(pcs.begin(), pcs.end(), ((pc % 12) + 12) % 12) != pcs.end(); };
            for (auto& n : mel) {
                if (n.start + n.len <= c0 + 1e-3 || n.start >= c1 - 1e-3) continue;
                const double heard = std::min(n.start + n.len, c1) - std::max(n.start, c0);
                const bool onBeat = std::abs(n.start - std::round(n.start)) < 0.03;
                if (heard < 0.45 && !onBeat) continue;   // a passing note
                if (!in(n.pitch) && (in(n.pitch + 1) || in(n.pitch - 1))) ++bad;
            }
        }
        return bad;
    };
    std::vector<std::pair<int, size_t>> score; for (size_t i = 0; i < v.size(); ++i) score.push_back({clashes(v[i]), i});
    std::vector<ReharmOption> clean; for (auto& [c, i] : score) if (c == 0) clean.push_back(v[i]);
    if (!clean.empty()) return clean;
    std::stable_sort(score.begin(), score.end(), [] (const auto& x, const auto& y) { return x.first < y.first; });
    std::vector<ReharmOption> best; for (auto& [c, i] : score) if (c == score.front().first) best.push_back(v[i]);
    return best;
}
std::vector<ReharmOption> reharmonize(const Song& s, int fromBar, int toBar, Mood mood, int count) {
    if ((int) mood >= kFirstFilmMood) return withTheMelody(s, filmOptions(s, fromBar, toBar, mood, count), fromBar, toBar);   // 1.72
    std::vector<ReharmOption> out;
    const ReharmOption cur = currentChords(s, fromBar, toBar);
    if (cur.starts.empty()) return out;
    const auto& T = orch::chordTypes();
    auto family = [&] (const orch::Chord& c) { return c.type >= 0 && c.type < (int) T.size() ? T[(size_t) c.type].family : 0; };
    std::vector<std::vector<orch::Chord>> cands(cur.starts.size());
    if (mood == Mood::Simpler) {
        auto typeIdx = [&] (const char* id) { return orch::chordTypeIndex(id); };
        for (size_t i = 0; i < cur.chords.size(); ++i) {
            const auto& c = cur.chords[i];
            const int f = family(c);
            orch::Chord t; t.root = c.root; t.bass = -1;
            t.type = f == 1 ? typeIdx("min") : f == 4 ? typeIdx("dim") : typeIdx("maj");
            if (t.type < 0) t.type = 0;
            cands[i].push_back(t);
            const int p5 = typeIdx("5");
            if (p5 >= 0) { orch::Chord q = t; q.type = p5; cands[i].push_back(q); }
        }
    } else {
        std::vector<orch::Note> lead;
        auto A = harmonyOf(s, lead);
        // the slots carry the chords you see (with your corrections), so the suggestions start from them
        for (auto& sl : A.slots) if (const ChordSpan* c = s.chordAt(beatOf(s, (sl.start + sl.end) / 2)); c && c->chord.valid()) sl.chord = c->chord;
        for (size_t i = 0; i < cur.starts.size(); ++i) {
            const int slot = A.slotAt(secOf(s, cur.starts[i] + 1e-3));
            const KeySpan* k = s.keyAtBar(s.barAt(cur.starts[i] + 1e-6));
            const int tonic = k ? k->tonic : 0;
            auto sug = orch::suggestChords(A, slot, lead);
            std::vector<orch::Suggestion> keep;
            for (auto& g : sug) {
                if (g.fit < 0.45f || g.chord == cur.chords[i]) continue;
                const int f = family(g.chord);
                const int deg = ((g.chord.root - tonic) % 12 + 12) % 12;
                const std::string& cat = g.category;
                bool ok = false;
                switch (mood) {
                    case Mood::Richer: ok = cat == "extension" || cat == "diatonic substitute"; break;
                    case Mood::Darker: ok = f == 1 || f == 4 || cat == "borrowed" || deg == 1 || deg == 3 || deg == 8 || deg == 10; if (f == 0 && cat != "borrowed" && cat != "chromatic mediant") ok = false; break;
                    case Mood::Brighter: ok = (f == 0 || f == 2) && cat != "borrowed" && cat != "tritone substitute"; break;
                    case Mood::Modal: ok = (cat == "modal colour" || cat == "pedal" || cat == "suspended" || cat == "in the mode") && f != 2; break;
                    case Mood::Surprise: ok = cat == "chromatic mediant" || cat == "tritone substitute" || cat == "secondary dominant" || cat == "passing diminished" || cat == "borrowed"; break;
                    default: break;
                }
                if (ok) keep.push_back(g);
            }
            std::stable_sort(keep.begin(), keep.end(), [&] (const orch::Suggestion& a, const orch::Suggestion& b) {
                if (mood == Mood::Richer) return a.boldness < b.boldness;
                return a.fit > b.fit + 0.05f || (std::abs(a.fit - b.fit) <= 0.05f && a.boldness < b.boldness);
            });
            for (auto& g : keep) if (std::find(cands[i].begin(), cands[i].end(), g.chord) == cands[i].end()) cands[i].push_back(g.chord);
        }
    }
    for (int k = 0; k < count; ++k) {
        ReharmOption o; o.label = std::string(moodName(mood)) + " " + std::to_string(k + 1);
        for (size_t i = 0; i < cur.starts.size(); ++i) {
            orch::Chord c = cur.chords[i];
            const auto& v = cands[i];
            if (!v.empty()) {
                if (k == 0) c = v[0];
                else if (k == 1) c = v[std::min<size_t>(1, v.size() - 1)];
                else if (k == 2) { if (i % 2 == 1 || cur.starts.size() == 1) c = v[0]; }   // every other chord: a lighter touch
                else c = v[std::min<size_t>((size_t) k - 1, v.size() - 1)];
            }
            o.starts.push_back(cur.starts[i]); o.chords.push_back(c); o.names.push_back(nameAt(s, c, cur.starts[i]));
            o.changed += c != cur.chords[i];
        }
        if (o.changed == 0) continue;
        bool dup = false; for (auto& x : out) dup |= x.chords == o.chords;
        if (!dup) out.push_back(o);
    }
    return withTheMelody(s, out, fromBar, toBar);
}
void applyReharm(Song& s, const ReharmOption& o, bool fitYourNotes) {
    if (!o.ends.empty() && o.ends.size() == o.starts.size()) {   // 1.72: a film move sets where its chords fall too
        const double a = o.starts.front(), b = o.ends.back();
        for (auto it = s.chordEnds.begin(); it != s.chordEnds.end();) { const double x = it->first / 1000.0; if (x >= a - 1e-6 && x < b - 1e-6) { s.chordEdits.erase(it->first); it = s.chordEnds.erase(it); } else ++it; }
        for (size_t i = 0; i < o.starts.size() && i < o.chords.size(); ++i) { const long key = std::lround(o.starts[i] * 1000); s.chordEdits[key] = o.chords[i]; s.chordEnds[key] = o.ends[i]; }
        const std::vector<ChordSpan> before = s.chords;
        analyse(s);
        if (fitYourNotes) { fitNotesToChords(s, before, a, b); analyse(s); }   // 1.72.1: your notes too
        return;
    }
    const std::vector<ChordSpan> before = s.chords;
    for (size_t i = 0; i < o.starts.size() && i < o.chords.size(); ++i) s.chordEdits[std::lround(o.starts[i] * 1000)] = o.chords[i];
    analyse(s);
    if (fitYourNotes && !o.starts.empty()) {   // 1.72.1: your notes too
        double b = o.starts.back(); if (const ChordSpan* x = s.chordAt(b + 1e-3)) b = x->end; else b += 4;
        fitNotesToChords(s, before, o.starts.front(), b);
        analyse(s);
    }
}

} // namespace bt

namespace bt {
bool lineHasRole(int line, Role r) {
    switch ((LineRole) line) {
        case LineRole::Melody: return r == Role::Melody || r == Role::Colour || r == Role::AsWritten;
        case LineRole::Harmony: return r == Role::Harmony || r == Role::Pad || r == Role::Rhythm;
        case LineRole::Pad: return r == Role::Pad;
        case LineRole::Bass: return r == Role::Bass;
        case LineRole::SecondVoice: return r == Role::SecondVoice;
        case LineRole::Counter: return r == Role::Counter || r == Role::Countermelody;
        default: return r != Role::Rest;
    }
}
// 1.2: your mod wheel while you record goes into the curve of what you recorded: the tune, its second voice, a
// counter-line into the MELODY curve; your flourish into the FLOURISH curve; chords, bass, rhythm into the RHYTHM
// curve; both hands into both. Only the stretch you played changes. Returns a mask: 1 rhythm, 2 melody, 4 flourish.
int wheelIntoCurves(Doc& d, const std::vector<int>& lines, const std::vector<std::pair<double, float>>& wheel, double from, double to) {
    Song& s = d.song;
    if (wheel.empty() || to <= from || s.bars <= 0) return 0;
    int mask = 0;
    for (int li : lines) {
        if (li < 0 || li >= (int) s.lines.size()) continue;
        const LineRole r = s.lines[(size_t) li].role;
        mask |= r == LineRole::Flourish ? 4 : r == LineRole::Melody || r == LineRole::SecondVoice || r == LineRole::Counter ? 2 : 1;
    }
    if (mask == 0) mask = 3;
    auto& ex = d.expr;
    ex.fit(s.length());
    const int n = (int) ex.master.size(), ppb = std::max(1, ex.pointsPerBeat);
    if ((mask & 4) && ex.flourish.empty()) { ex.flourish.resize((size_t) n); for (int i = 0; i < n; ++i) ex.flourish[(size_t) i] = ex.flourishAt((double) i / ppb); }
    if ((mask & 2) && ex.melody.empty()) { ex.melody.resize((size_t) n); for (int i = 0; i < n; ++i) ex.melody[(size_t) i] = ex.melodyAt((double) i / ppb); }
    auto valueAt = [&] (double t) { float v = wheel.front().second; for (auto& [b, x] : wheel) { if (b > t + 1e-9) break; v = x; } return v; };
    const int a = std::clamp((int) std::ceil(from * ppb - 1e-9), 0, n - 1), z = std::clamp((int) std::ceil(to * ppb - 1e-9), 0, n);
    for (int i = a; i < z; ++i) {
        const float v = std::clamp(valueAt((double) i / ppb), 0.0f, 1.0f);
        if (mask & 1) ex.master[(size_t) i] = v;
        if (mask & 2) ex.melody[(size_t) i] = v;
        if (mask & 4) ex.flourish[(size_t) i] = v;
    }
    return mask;
}
int wheelIntoPart(Doc& d, const Arrangement& A, int p, const std::vector<std::pair<double, float>>& wheel, double from, double to) {
    Song& s = d.song;
    if (wheel.empty() || to <= from || s.bars <= 0 || p < 0 || p >= kParts) return 0;
    auto& ex = d.expr;
    ex.fit(s.length());
    const int n = (int) ex.master.size(), ppb = std::max(1, ex.pointsPerBeat);
    auto& pe = ex.parts[(size_t) p];
    if ((int) pe.own.size() != n) {   // its own curve starts as what it followed (by section: rhythm, melody, flourish or percussion)
        pe.own.assign((size_t) n, 0.5f);
        for (int i = 0; i < n; ++i) { const double b = (double) i / ppb; pe.own[(size_t) i] = ex.curveAt(curveOf(d.plan, A, p, b, s), b); }
    }
    auto valueAt = [&] (double t) { float v = wheel.front().second; for (auto& [b, x] : wheel) { if (b > t + 1e-9) break; v = x; } return v; };
    const int a = std::clamp((int) std::ceil(from * ppb - 1e-9), 0, n - 1), z = std::clamp((int) std::ceil(to * ppb - 1e-9), 0, n);
    for (int i = a; i < z; ++i) {
        const double b = (double) i / ppb;
        const float v = std::clamp(valueAt(b) - pe.offset, 0.0f, 1.0f);
        pe.own[(size_t) i] = ex.unshownAt(v, b, curveOf(d.plan, A, p, b, s), p);   // what is sent there is what you played
    }
    return z - a;
}
int recordWheel(Doc& d, const std::vector<int>& lines, const std::vector<std::pair<double, float>>& wheel, double from, double to) {
    Song& s = d.song;
    if (wheel.empty() || lines.empty() || to <= from || s.bars <= 0) return 0;
    auto valueAt = [&] (double t) { float v = wheel.front().second; for (auto& [b, x] : wheel) { if (b > t + 1e-9) break; v = x; } return v; };
    int written = 0;
    for (int li : lines) {
        if (li < 0 || li >= (int) s.lines.size()) continue;
        auto& L = s.lines[(size_t) li];
        // the new take replaces what the line had there; after it, what was there carries on
        auto& w = L.wheel;
        bool hadAfter = false; for (auto& x : L.wheelSpans) hadAfter |= x.second > to + 1e-9 && x.first < to + 1e-9;
        float oldAtTo = -1; for (auto& x : w) if (x.first <= to + 1e-9) oldAtTo = x.second;
        w.erase(std::remove_if(w.begin(), w.end(), [&] (const std::pair<double, float>& x) { return x.first >= from - 1e-9 && x.first < to - 1e-9; }), w.end());
        w.push_back({from, valueAt(from)});
        for (auto& [b, x] : wheel) if (b > from + 1e-9 && b < to - 1e-9) w.push_back({b, x});
        bool haveAtTo = false; for (auto& x : w) haveAtTo |= std::abs(x.first - to) < 1e-9;
        if (hadAfter && !haveAtTo && oldAtTo >= 0) w.push_back({to, oldAtTo});
        std::sort(w.begin(), w.end());
        auto& sp = L.wheelSpans;
        std::vector<std::pair<double, double>> out;
        for (auto x : sp) {   // the take's stretch replaces what it covers
            if (x.second <= from + 1e-9 || x.first >= to - 1e-9) { out.push_back(x); continue; }
            if (x.first < from) out.push_back({x.first, from});
            if (x.second > to) out.push_back({to, x.second});
        }
        out.push_back({from, to});
        std::sort(out.begin(), out.end());
        sp = out;
        // the sections it touched: this line's dynamics there are what the REC menu says
        for (int si = 0; si < (int) d.plan.sections.size(); ++si) {
            const double a = s.barStart(d.plan.sections[(size_t) si].startBar), z = s.barStart(d.plan.sections[(size_t) si].endBar);
            if (a < to - 1e-9 && z > from + 1e-9) d.plan.sections[(size_t) si].lineDyn[li] = d.plan.recDyn;
        }
        ++written;
    }
    return written;
}
// the recorded wheel that shapes part p at `beat`, and how (nullptr: Batuta's dynamics)
const Line* wheelLine(const Doc& d, int p, double beat, Role role, int si, LineDyn* how) {
    if (si < 0 || si >= (int) d.plan.sections.size()) return nullptr;
    const auto& sec = d.plan.sections[(size_t) si];
    for (int li = 0; li < (int) d.song.lines.size(); ++li) {
        const auto& L = d.song.lines[(size_t) li];
        if (L.wheel.empty()) continue;
        if (L.player >= 0) { if (L.player != p) continue; }   // 1.48: a line played by one instrument: its wheel is that instrument's only
        else if (!lineHasRole((int) L.role, role)) continue;
        bool covered = false; for (auto& x : L.wheelSpans) covered |= beat >= x.first - 1e-9 && beat < x.second - 1e-9;
        if (!covered) continue;
        auto it = sec.lineDyn.find(li);
        const LineDyn m = it != sec.lineDyn.end() ? it->second : d.plan.recDyn;
        if (m == LineDyn::Batuta) continue;
        if (how) *how = m;
        return &L;
    }
    return nullptr;
}
float wheelAt(const Line& L, double beat) {
    float v = L.wheel.empty() ? 0.5f : L.wheel.front().second;
    for (auto& [b, x] : L.wheel) { if (b > beat + 1e-9) break; v = x; }
    return v;
}
} // namespace bt

namespace bt {
double takeLateness(const Song& s, const std::vector<SNote>& take, double firstBeat) {
    // the onsets: notes that start together (a chord) count once
    std::vector<double> on; for (auto& n : take) on.push_back(n.start);
    std::sort(on.begin(), on.end());
    std::vector<double> o; for (double t : on) if (o.empty() || t - o.back() > 0.06) o.push_back(t);
    if (o.size() < (firstBeat >= 0 ? 2u : 6u)) return 0;
    auto score = [&] (double d) {
        double sc = 0;
        for (double t0 : o) {
            const double t = t0 - d;
            if (t < 0) continue;
            const double e8 = std::abs(t * 2 - std::round(t * 2)) / 2;      // beats from the nearest eighth
            const double e4 = std::abs(t - std::round(t));                   // from the nearest beat
            const int bar = s.barAt(std::max(0.0, t + 0.25));
            const double eb = std::abs(t - s.barStart(bar));                 // from the downbeat
            auto near = [] (double e) { return std::exp(-(e * e) / (2 * 0.035 * 0.035)); };   // within ~a 64th
            sc += near(e8) + 0.6 * near(e4) + 0.4 * near(eb);
        }
        return sc / (double) o.size();
    };
    const double s0 = score(0);
    // 1.56: late means a little late: at most 150 ms (and a third of a beat). A take that starts off the beat (a pickup,
    // a syncopation) is how you played it, not late: it was moved by up to three quarters of a beat
    const double maxLate = std::min(0.3, 0.150 * std::max(20.0, s.bpm) / 60.0);
    // 1.9.2: you recorded after a count-in, playing on the click: your first note belongs on the first beat. Late by
    // a quarter to three quarters of a beat (an eighth late fits the grid as well as on time, so the grid alone can't
    // tell): moved by that much, if the rest of the take fits the grid as well there
    if (firstBeat >= 0) {
        const double d0 = o.front() - firstBeat;
        if (d0 > 0.02 && d0 < maxLate) {
            double best = d0, bestS = score(d0);
            for (double d = d0 - 0.05; d <= std::min(maxLate, d0 + 0.05); d += 0.005) { if (d <= 0) continue; const double v = score(d); if (v > bestS) { bestS = v; best = d; } }
            if (bestS >= s0 * 0.9) return best;
        }
    }
    double best = 0, bestS = s0;
    for (double d = 0.04; d <= maxLate; d += 0.005) { const double v = score(d); if (v > bestS) { bestS = v; best = d; } }
    // clearly better, and most onsets on the grid once moved
    if (best >= 0.06 && bestS > s0 * 1.6 + 0.1 && bestS > 0.9) return best;
    return 0;
}
} // namespace bt
