// Batuta 1.1: the tempo map (Logic <-> Batuta), markers as sections, the Logic template,
// melody variations, transitions between sections, endings, divisi strings and
// "why did Batuta do that?".
#include "Music.h"
#include <algorithm>
#include <cmath>
#include <set>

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
    void meta(uint32_t t, uint8_t type, const std::string& s) {
        delta(t); d.push_back(0xff); d.push_back(type);
        const size_t n = std::min<size_t>(127, s.size());
        d.push_back((uint8_t) n); d.insert(d.end(), s.begin(), s.begin() + (long) n);
    }
    void tempo(uint32_t t, double bpm) {
        const uint32_t us = (uint32_t) std::lround(60000000.0 / std::max(10.0, bpm));
        delta(t); d.insert(d.end(), {0xff, 0x51, 0x03, (uint8_t) (us >> 16), (uint8_t) (us >> 8), (uint8_t) us});
    }
    void sig(uint32_t t, int num, int den) {
        int p = 0; for (int v = den; v > 1; v >>= 1) ++p;
        delta(t); d.insert(d.end(), {0xff, 0x58, 0x04, (uint8_t) num, (uint8_t) p, 24, 8});
    }
    void ev(uint32_t t, uint8_t a, uint8_t b, uint8_t c, bool two = false) { delta(t); d.push_back(a); d.push_back(b); if (!two) d.push_back(c); }
    void end(uint32_t t) { delta(t); d.push_back(0xff); d.push_back(0x2f); d.push_back(0); }
};
std::vector<uint8_t> smf(const std::vector<Track>& tracks, int ppq) {
    std::vector<uint8_t> out = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1};
    out.push_back((uint8_t) (tracks.size() >> 8)); out.push_back((uint8_t) tracks.size());
    out.push_back((uint8_t) (ppq >> 8)); out.push_back((uint8_t) (ppq & 0xff));
    for (auto& t : tracks) {
        out.insert(out.end(), {'M', 'T', 'r', 'k'});
        const uint32_t n = (uint32_t) t.d.size();
        for (int s = 24; s >= 0; s -= 8) out.push_back((uint8_t) (n >> s));
        out.insert(out.end(), t.d.begin(), t.d.end());
    }
    return out;
}
int pcOf(int p) { return ((p % 12) + 12) % 12; }
bool hasPc(const std::vector<int>& v, int p) { return std::find(v.begin(), v.end(), pcOf(p)) != v.end(); }
std::vector<int> scaleFor(int tonic, int mode) {
    const auto& lib = orch::modeLibrary();
    const int m = mode >= 0 && mode < (int) lib.size() ? mode : 0;
    std::vector<int> out; for (int st : lib[(size_t) m].steps) out.push_back((tonic + st) % 12);
    return out;
}
// the scale degree index of a pitch (counting through the scale, octaves included)
int degreeOf(const std::vector<int>& sc, int pitch) {
    int p = pitch; int k = 0;
    while (!hasPc(sc, p) && k++ < 12) --p;
    const int oct = (int) std::floor(p / 12.0);
    const int pc = pcOf(p);
    std::vector<int> sorted = sc; std::sort(sorted.begin(), sorted.end());
    const int idx = (int) (std::find(sorted.begin(), sorted.end(), pc) - sorted.begin());
    return oct * (int) sorted.size() + idx;
}
int pitchOfDegree(const std::vector<int>& sc, int deg) {
    std::vector<int> sorted = sc; std::sort(sorted.begin(), sorted.end());
    const int n = std::max(1, (int) sorted.size());
    const int oct = (int) std::floor((double) deg / n);
    const int idx = deg - oct * n;
    return oct * 12 + sorted[(size_t) idx];
}
bool isMinorMode(int mode) {
    const auto& lib = orch::modeLibrary();
    if (mode < 0 || mode >= (int) lib.size()) return false;
    const auto& st = lib[(size_t) mode].steps;
    return std::find(st.begin(), st.end(), 3) != st.end() && std::find(st.begin(), st.end(), 4) == st.end();
}
}

// ---------------------------------------------------------------- the tempo map
double bpmAt(const Song& s, double beat) {
    double prevBeat = 0, prevBpm = s.bpm;
    for (auto& t : s.tempo) {
        if (beat < t.beat - 1e-9) {
            if (t.ramp && t.beat > prevBeat + 1e-9) return prevBpm + (t.bpm - prevBpm) * (beat - prevBeat) / (t.beat - prevBeat);
            return prevBpm;
        }
        prevBeat = t.beat; prevBpm = t.bpm;
    }
    return prevBpm;
}

TempoMap::TempoMap(const Song& s, const Plan* plan) {
    baseBpm = s.bpm;
    const double len = std::max(1.0, s.length()) + 64;   // some room after the end
    const size_t n = (size_t) std::ceil(len / step) + 2;
    cum.resize(n + 1); bpms.resize(n + 1);
    const bool rit = plan && plan->ending == (int) Ending::Rit && s.bars >= 3;
    const double ritFrom = rit ? s.barStart(s.bars - 2) : 1e18, ritTo = s.length();
    cum[0] = 0;
    for (size_t i = 0; i <= n; ++i) {
        const double b = (double) i * step;
        double bpm = bpmAt(s, b);
        if (b >= ritFrom) { const double x = std::clamp((b - ritFrom) / std::max(0.5, ritTo - ritFrom), 0.0, 1.0); bpm *= 1.0 - 0.3 * std::pow(x, 1.4); }
        bpms[i] = std::max(10.0, bpm);
        if (i < n) cum[i + 1] = cum[i] + step * 60.0 / bpms[i];
    }
}
double TempoMap::bpm(double beat) const {
    if (bpms.empty()) return baseBpm;
    const size_t i = (size_t) std::clamp(beat / step, 0.0, (double) bpms.size() - 1);
    return bpms[i];
}
double TempoMap::seconds(double beat) const {
    if (cum.empty()) return beat * 60.0 / baseBpm;
    if (beat <= 0) return beat * 60.0 / bpms.front();
    const double f = beat / step;
    const size_t i = (size_t) f;
    if (i + 1 >= cum.size()) return cum.back() + (beat - (double) (cum.size() - 1) * step) * 60.0 / bpms.back();
    return cum[i] + (f - (double) i) * step * 60.0 / bpms[i];
}
double TempoMap::beatAt(double sec) const {
    if (cum.empty()) return sec * baseBpm / 60.0;
    if (sec <= 0) return sec * bpms.front() / 60.0;
    auto it = std::upper_bound(cum.begin(), cum.end(), sec);
    if (it == cum.end()) return (double) (cum.size() - 1) * step + (sec - cum.back()) * bpms.back() / 60.0;
    const size_t i = (size_t) (it - cum.begin()) - 1;
    return (double) i * step + (sec - cum[i]) * bpms[i] / 60.0;
}

std::vector<TempoPoint> simplifyTempo(const std::vector<std::pair<double, double>>& heardIn, double& startBpm) {
    std::vector<std::pair<double, double>> h = heardIn;
    std::sort(h.begin(), h.end());
    std::vector<TempoPoint> out;
    if (h.empty()) return out;
    startBpm = h.front().first < 0.5 ? h.front().second : startBpm;
    // the changes: where the tempo moves by more than a hair
    std::vector<std::pair<double, double>> ch;
    double cur = startBpm;
    for (auto& [b, v] : h) if (std::abs(v - cur) > 0.05) { ch.push_back({b, v}); cur = v; }
    // runs of small steps close together are a ramp: one point at its start, a ramp point at its end
    size_t i = 0;
    double prev = startBpm;
    while (i < ch.size()) {
        size_t j = i;
        const int dir = ch[i].second > prev ? 1 : -1;
        double last = ch[i].second;
        while (j + 1 < ch.size() && ch[j + 1].first - ch[j].first <= 2.01 && (ch[j + 1].second - last) * dir > 0 && std::abs(ch[j + 1].second - last) < 6) { ++j; last = ch[j].second; }
        if (j >= i + 2) {
            TempoPoint a; a.beat = std::max(0.0, ch[i].first - (ch[i + 1].first - ch[i].first)); a.bpm = prev; a.ramp = false;
            if (out.empty() || std::abs(out.back().bpm - prev) > 0.05 || out.back().beat < a.beat - 1e-6) out.push_back(a);
            TempoPoint z; z.beat = ch[j].first; z.bpm = ch[j].second; z.ramp = true; out.push_back(z);
        } else {
            for (size_t k = i; k <= j; ++k) { TempoPoint p; p.beat = ch[k].first; p.bpm = ch[k].second; out.push_back(p); }
        }
        prev = ch[j].second; i = j + 1;
    }
    for (auto& p : out) p.bpm = std::round(p.bpm * 100) / 100;
    out.erase(std::remove_if(out.begin(), out.end(), [] (const TempoPoint& p) { return p.beat < 1e-6 && !p.ramp; }), out.end());
    return out;
}

std::vector<TempoPoint> tempoFromFile(const MidiRead& r, double startBpm) {
    std::vector<TempoPoint> out;
    double cur = startBpm;
    for (auto& [b, v] : r.tempos) {
        if (b < 1e-6) continue;
        if (std::abs(v - cur) < 0.01) continue;
        TempoPoint p; p.beat = b; p.bpm = std::round(v * 100) / 100; out.push_back(p); cur = v;
    }
    // a file can't say "ramp": many small steps close together become one
    double sb = startBpm;
    std::vector<std::pair<double, double>> heard; heard.push_back({0, startBpm});
    for (auto& p : out) heard.push_back({p.beat, p.bpm});
    if (out.size() > 6) return simplifyTempo(heard, sb);
    return out;
}

void clearTempo(Song& s, double from, double to) {
    s.tempo.erase(std::remove_if(s.tempo.begin(), s.tempo.end(), [&] (const TempoPoint& p) { return p.beat >= from - 1e-6 && p.beat <= to + 1e-6; }), s.tempo.end());
}
static void addPoint(Song& s, TempoPoint p) {
    s.tempo.erase(std::remove_if(s.tempo.begin(), s.tempo.end(), [&] (const TempoPoint& q) { return std::abs(q.beat - p.beat) < 1e-6; }), s.tempo.end());
    if (p.beat < 1e-6 && !p.ramp) { s.bpm = p.bpm; return; }
    s.tempo.push_back(p);
    std::sort(s.tempo.begin(), s.tempo.end(), [] (const TempoPoint& a, const TempoPoint& b) { return a.beat < b.beat; });
}
void setTempoSpan(Song& s, double from, double to, double bpm) {
    const double after = bpmAt(s, to + 1e-6);
    clearTempo(s, from, to - 1e-6);
    addPoint(s, {from, bpm, false});
    if (to < s.length() - 1e-6 && std::abs(after - bpm) > 0.01) {
        bool has = false; for (auto& p : s.tempo) has |= std::abs(p.beat - to) < 1e-6;
        if (!has) addPoint(s, {to, after, false});
    }
}
void addTempoRamp(Song& s, double from, double to, double toBpm) {
    if (to <= from + 1e-6) return;
    const double start = bpmAt(s, from), after = bpmAt(s, to + 1e-6);
    s.tempo.erase(std::remove_if(s.tempo.begin(), s.tempo.end(), [&] (const TempoPoint& p) { return p.beat > from + 1e-6 && p.beat < to - 1e-6; }), s.tempo.end());
    addPoint(s, {from, start, false});
    TempoPoint z {to - 1e-3, toBpm, true};
    addPoint(s, z);
    addPoint(s, {to, after, false});   // the next section starts in its own tempo again
}

// the conductor track: the song's time signatures, its tempo map and its sections as markers
static Track conductorTrack(const Doc& d, int ppq, const std::string& name) {
    const Song& s = d.song;
    auto tick = [&] (double b) { return (uint32_t) std::max(0.0, std::round(b * ppq)); };
    Track t;
    t.meta(0, 0x03, name);
    t.sig(0, s.num, s.den);
    t.tempo(0, s.bpm);
    struct E { double beat; int kind; double v; int a, b; std::string text; };
    std::vector<E> ev;
    for (auto& m : s.meter) ev.push_back({s.barStart(m.bar), 0, 0, m.num, m.den, {}});
    // the tempo: points as they are, ramps in small steps (MIDI files have no ramps)
    const TempoMap tm(s, &d.plan);
    double last = s.bpm;
    for (double b = 0.25; b < s.length() - 1e-6; b += 0.25) {
        const double v = tm.bpm(b);
        if (std::abs(v - last) > 0.05) { ev.push_back({b, 1, v, 0, 0, {}}); last = v; }
    }
    for (auto& sec : d.plan.sections) ev.push_back({s.barStart(sec.startBar), 2, 0, 0, 0, sec.name});
    std::stable_sort(ev.begin(), ev.end(), [] (const E& a, const E& b) { return a.beat < b.beat; });
    for (auto& e : ev) {
        if (e.kind == 0) t.sig(tick(e.beat), e.a, e.b);
        else if (e.kind == 1) t.tempo(tick(e.beat), e.v);
        else t.meta(tick(e.beat), 0x06, e.text);
    }
    t.end(tick(s.length()));
    return t;
}

std::vector<uint8_t> tempoMapMidi(const Doc& d) {
    const int ppq = 960;
    const Track c = conductorTrack(d, ppq, d.song.title + " - tempo and markers");
    // Logic skips a file with nothing but tempo and markers in it: one small region it can land on
    // (a volume setting, no notes), so the file is taken in and Logic asks to import its tempo
    Track t;
    t.meta(0, 0x03, "Tempo map (delete me)");
    t.ev(0, 0xB0, 7, 100);
    t.end((uint32_t) (ppq * std::max(1.0, d.song.barLen(0))));
    return smf({c, t}, ppq);
}

int sectionsFromMarkers(Doc& d, const std::vector<std::pair<double, std::string>>& markersIn) {
    Song& s = d.song; Plan& plan = d.plan;
    // markers on bar lines (rounded to the nearest bar), not Sonotation's chords or keys
    std::vector<std::pair<int, std::string>> m;
    for (auto& [beat, text] : markersIn) {
        if (text.empty() || text.rfind("Key:", 0) == 0) continue;
        orch::Chord c; if (parseChordName(text, c)) continue;   // a chord name, not a section
        int bar = s.barAt(beat + 1e-6);
        if (bar + 1 <= s.bars && std::abs(s.barStart(bar + 1) - beat) < std::abs(s.barStart(bar) - beat)) ++bar;
        if (bar >= s.bars) continue;
        if (!m.empty() && m.back().first == bar) { m.back().second = text; continue; }
        m.push_back({bar, text});
    }
    std::sort(m.begin(), m.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
    m.erase(std::unique(m.begin(), m.end(), [] (const auto& a, const auto& b) { return a.first == b.first; }), m.end());
    if (m.empty()) return 0;
    if (m.front().first > 0) m.insert(m.begin(), {0, "Intro"});
    std::vector<Section> out;
    for (size_t i = 0; i < m.size(); ++i) {
        const int a = m[i].first, z = i + 1 < m.size() ? m[i + 1].first : s.bars;
        if (z <= a) continue;
        const int was = sectionAt(plan, a);
        Section sec = was >= 0 && was < (int) plan.sections.size() ? plan.sections[(size_t) was] : Section {};
        sec.name = m[i].second; sec.startBar = a; sec.endBar = z;
        out.push_back(sec);
    }
    plan.sections = out;
    fitSections(plan, s);
    return (int) out.size();
}

std::vector<uint8_t> templateMidi(const Doc& d) {
    const int ppq = 960;
    std::vector<Track> tracks;
    // the song's tempo map, time signatures and sections (markers) come along: open this file in Logic
    // (File > Open) and the new project has all of it
    tracks.push_back(conductorTrack(d, ppq, d.song.title));
    // General MIDI programs, so Logic starts each track on something close
    static const int gm[kParts] = {73, 68, 71, 70, 60, 56, 57, 58, 47, 9, 46, 40, 40, 41, 42, 43, 0, 0, 116, 118, 119, 117, 48, 52};
    // 1.4: every output in Batuta's order, named with its number ("03a Violin I Solo"): add Batuta Link to these tracks
    // and each one plays the output with its track's number
    for (int o : outputOrder(d)) {
        const Output& x = outputAt(d, o);
        Track t;
        t.meta(0, 0x03, templateTrackName(d, o));
        const bool perc = x.perc >= 0;
        const bool tunedPerc = perc && percCatalog()[(size_t) x.perc].tuned;
        t.meta(0, 0x04, perc ? std::string(percCatalog()[(size_t) x.perc].name) : std::string(part(x.part).name));
        const uint8_t ch = (uint8_t) ((perc && !tunedPerc) || (!perc && isDrum(x.part)) ? 9 : 0);
        int prog = perc ? 0 : gm[std::clamp(x.part, 0, kParts - 1)];
        if (tunedPerc) { static const int tp[] = {13, 12, 11, 9, 14}; prog = tp[std::clamp(x.perc, 0, 4)]; }
        t.ev(0, (uint8_t) (0xC0 | ch), (uint8_t) prog, 0, true);
        t.ev(0, (uint8_t) (0xB0 | ch), 7, 100);   // a region Logic keeps (a track with no events is skipped)
        t.end(ppq * 4);
        tracks.push_back(t);
    }
    return smf(tracks, ppq);
}

// ---------------------------------------------------------------- melody variations
const char* variationName(Variation v) {
    static const char* n[] = {"Heroic", "Tender", "Minor", "Waltz (3/4)", "Augmented", "Fragment", "Inverted", "Ornamented"};
    return n[std::clamp((int) v, 0, 7)];
}
const char* variationSays(Variation v) {
    static const char* n[] = {"wider leaps, dotted rhythms, louder", "longer notes, softer, a little lower", "the same shape in minor (in major if it's minor)",
                              "the tune in three, in bars of its own", "twice as slow, in bars of its own", "just the opening motif, in a sequence",
                              "upside down: where it went up it goes down", "turns and passing notes around it"};
    return n[std::clamp((int) v, 0, 7)];
}
bool variationKeepsLength(Variation v) { return v != Variation::Waltz && v != Variation::Augmented; }

static std::vector<SNote> tuneIn(const Song& s, double a, double b) {
    std::vector<SNote> m;
    for (auto& l : s.lines) if (l.on && l.role == LineRole::Melody) for (auto& n : l.notes) if (n.start >= a - 1e-6 && n.start < b - 1e-6) m.push_back(n);
    std::sort(m.begin(), m.end(), [] (const SNote& x, const SNote& y) { return x.start < y.start || (x.start == y.start && x.pitch > y.pitch); });
    std::vector<SNote> out;   // one note at a time (the top one)
    for (auto& n : m) { if (!out.empty() && std::abs(out.back().start - n.start) < 1e-3) continue; out.push_back(n); }
    for (auto& n : out) n.start -= a;
    return out;
}
// waltz: each 4/4 bar becomes a 3/4 bar; the first two beats keep their rhythm, the last two are squeezed into one
static double waltzPos(double x) { const double k = std::floor(x / 4 + 1e-9), w = x - 4 * k; return 3 * k + (w < 2 ? w : 2 + (w - 2) * 0.5); }

std::vector<SNote> varyMelody(const Song& s, int fromBar, int toBar, Variation v) {
    fromBar = std::clamp(fromBar, 0, std::max(0, s.bars - 1)); toBar = std::clamp(toBar, fromBar + 1, s.bars);
    const double a = s.barStart(fromBar), b = s.barStart(toBar), L = b - a;
    auto m = tuneIn(s, a, b);
    if (m.empty()) return m;
    const KeySpan* k = s.keyAtBar(fromBar);
    const int tonic = k ? k->tonic : 0, mode = k ? k->mode : 0;
    const auto sc = scaleFor(tonic, mode);
    switch (v) {
        case Variation::Heroic: {
            for (size_t i = 1; i < m.size(); ++i) {   // wider leaps: a 3rd to a 6th grows by a step, outward
                const int iv = m[i].pitch - m[i - 1].pitch;
                if (std::abs(iv) >= 3 && std::abs(iv) <= 7) {
                    const int deg = degreeOf(sc, m[i].pitch) + (iv > 0 ? 1 : -1);
                    m[i].pitch = pitchOfDegree(sc, deg);
                }
            }
            for (size_t i = 0; i + 1 < m.size(); ++i) {   // even pairs on the beat become dotted
                const double frac = m[i].start - std::floor(m[i].start + 1e-9);
                if (frac < 1e-3 && std::abs(m[i].len - 0.5) < 0.06 && std::abs(m[i + 1].start - m[i].start - 0.5) < 0.03 && m[i + 1].len <= 0.55) {
                    m[i].len = 0.72; m[i + 1].start = m[i].start + 0.75; m[i + 1].len = 0.25; ++i;
                }
            }
            for (auto& n : m) n.vel = std::min(124, n.vel + 16);
            if (!m.empty()) m.back().len = std::max(m.back().len, L - m.back().start);   // the last note rings
            break;
        }
        case Variation::Tender: {
            std::vector<SNote> o;
            for (auto& n : m) {
                const double frac = n.start - std::floor(n.start + 1e-9);
                if (!o.empty() && n.len < 0.5 && frac > 1e-3) { o.back().len = n.start + n.len - o.back().start; continue; }   // passing notes melt into the note before
                o.push_back(n);
            }
            for (size_t i = 0; i + 1 < o.size(); ++i) o[i].len = std::max(o[i].len, o[i + 1].start - o[i].start);   // no gaps: legato
            std::vector<int> ps; for (auto& n : o) ps.push_back(n.pitch);
            std::sort(ps.begin(), ps.end());
            const int down = ps[ps.size() / 2] >= 74 ? 12 : 0;
            for (auto& n : o) { n.vel = std::max(30, n.vel - 22); n.pitch -= down; }
            m = o;
            break;
        }
        case Variation::Minor: {
            const int to = isMinorMode(mode) ? std::max(0, orch::findMode("Major")) : std::max(0, orch::findMode("Minor"));
            for (auto& n : m) n.pitch = orch::transposePitch(n.pitch, tonic, mode, tonic, to);
            break;
        }
        case Variation::Waltz: {
            for (auto& n : m) { const double e = waltzPos(n.start + n.len); n.start = waltzPos(n.start); n.len = std::max(0.2, e - n.start); }
            break;
        }
        case Variation::Augmented: for (auto& n : m) { n.start *= 2; n.len *= 2; } break;
        case Variation::Fragment: {
            // the motif: the notes of the first two beats (at least 2 notes), then answered a step lower each time
            const double span = 2.0;
            std::vector<SNote> motif; for (auto& n : m) if (n.start < span - 1e-6) motif.push_back(n);
            if (motif.size() < 2) for (size_t i = 0; i < std::min<size_t>(3, m.size()); ++i) motif.push_back(m[i]);
            std::vector<SNote> o;
            for (int rep = 0; rep * span < L - 1e-6; ++rep) {
                for (auto n : motif) {
                    const double t = rep * span + n.start;
                    if (t >= L - 1e-6) break;
                    n.start = t; n.len = std::min(n.len, L - t);
                    n.pitch = pitchOfDegree(sc, degreeOf(sc, n.pitch) - rep);
                    o.push_back(n);
                }
            }
            m = o;
            break;
        }
        case Variation::Inverted: {
            const int pivot = degreeOf(sc, m.front().pitch);
            for (auto& n : m) n.pitch = pitchOfDegree(sc, 2 * pivot - degreeOf(sc, n.pitch));
            break;
        }
        case Variation::Ornamented: {
            std::vector<SNote> o;
            for (size_t i = 0; i < m.size(); ++i) {
                SNote n = m[i];
                const bool next = i + 1 < m.size();
                if (n.len >= 1.4) {   // a long note: a turn on it (note, upper, note, lower, note)
                    const int d0 = degreeOf(sc, n.pitch);
                    const double st = n.start;
                    const int seq[4] = {d0, d0 + 1, d0, d0 - 1};
                    for (int q = 0; q < 4; ++q) { SNote x = n; x.start = st + q * 0.125; x.len = 0.125; x.pitch = q == 0 ? n.pitch : pitchOfDegree(sc, seq[q]); o.push_back(x); }
                    n.start = st + 0.5; n.len -= 0.5; o.push_back(n);
                } else if (next && n.len >= 0.9 && std::abs(m[i + 1].pitch - n.pitch) >= 3 && std::abs(m[i + 1].pitch - n.pitch) <= 4) {   // a 3rd: a passing note
                    SNote x = n; n.len = n.len / 2; o.push_back(n);
                    x.start = n.start + n.len; x.len = n.len; x.pitch = pitchOfDegree(sc, degreeOf(sc, n.pitch) + (m[i + 1].pitch > n.pitch ? 1 : -1)); o.push_back(x);
                } else o.push_back(n);
            }
            m = o;
            break;
        }
        default: break;
    }
    std::sort(m.begin(), m.end(), [] (const SNote& x, const SNote& y) { return x.start < y.start; });
    return m;
}

// every line's notes (and your chords) in [a, a + len) of the song moved by f (a time map from the start)
template <typename F> static void remapRegion(Song& s, double a, double len, F f) {
    for (auto& l : s.lines) for (auto& n : l.notes) if (n.start >= a - 1e-6 && n.start < a + len - 1e-6) {
        const double e = f(n.start + n.len - a) + a; n.start = f(n.start - a) + a; n.len = std::max(0.05, e - n.start);
    }
    std::map<long, orch::Chord> ce;
    for (auto& [k, c] : s.chordEdits) {
        const double b = k / 1000.0;
        if (b >= a - 1e-6 && b < a + len - 1e-6) ce[std::lround((f(b - a) + a) * 1000)] = c; else ce[k] = c;
    }
    s.chordEdits = ce;
    std::map<long, double> en;   // 1.72: the chord lengths you set, with them
    for (auto& [k, e] : s.chordEnds) {
        const double b = k / 1000.0;
        if (b >= a - 1e-6 && b < a + len - 1e-6) en[std::lround((f(b - a) + a) * 1000)] = f(std::min(e, a + len) - a) + a; else en[k] = e;
    }
    s.chordEnds = en;
}

int applyVariation(Doc& d, int fromBar, int toBar, Variation v, int section) {
    Song& s = d.song;
    fromBar = std::clamp(fromBar, 0, std::max(0, s.bars - 1)); toBar = std::clamp(toBar, fromBar + 1, s.bars);
    const auto var = varyMelody(s, fromBar, toBar, v);
    if (var.empty()) return -1;
    int lead = -1; for (size_t i = 0; i < s.lines.size(); ++i) if (s.lines[i].role == LineRole::Melody && s.lines[i].on) { lead = (int) i; break; }
    if (lead < 0) return -1;
    const KeySpan* k0 = s.keyAtBar(fromBar);
    const int count = toBar - fromBar;
    const int srcSec = sectionAt(d.plan, fromBar);
    const std::string srcName = srcSec >= 0 && srcSec < (int) d.plan.sections.size() ? d.plan.sections[(size_t) srcSec].name : std::string("Theme");
    const int num0 = s.numAt(fromBar), den0 = s.denAt(fromBar);
    const double L = s.barStart(toBar) - s.barStart(fromBar);
    auto place = [&] (double t0, double t1, double loop, int shift) {
        auto& notes = s.lines[(size_t) lead].notes;
        notes.erase(std::remove_if(notes.begin(), notes.end(), [&] (const SNote& n) { return n.start >= t0 - 1e-6 && n.start < t1 - 1e-6; }), notes.end());
        for (double off = 0; t0 + off < t1 - 1e-6; off += loop) {
            for (auto n : var) {
                n.start += t0 + off;
                if (n.start >= t1 - 1e-6) break;
                n.len = std::min(n.len, t1 - n.start); n.pitch += shift; n.id = s.nextId++;
                notes.push_back(n);
            }
        }
        std::sort(notes.begin(), notes.end(), [] (const SNote& x, const SNote& y) { return x.start < y.start; });
    };
    if (section >= 0 && section < (int) d.plan.sections.size() && variationKeepsLength(v)) {
        const auto& sec = d.plan.sections[(size_t) section];
        const KeySpan* k1 = s.keyAtBar(sec.startBar);
        int shift = k0 && k1 ? (((k1->tonic - k0->tonic) % 12) + 12) % 12 : 0; if (shift > 6) shift -= 12;
        // in the octave the section's tune was in
        std::vector<int> was, now;
        for (auto& n : s.lines[(size_t) lead].notes) if (n.start >= s.barStart(sec.startBar) - 1e-6 && n.start < s.barStart(sec.endBar) - 1e-6) was.push_back(n.pitch);
        for (auto& n : var) now.push_back(n.pitch + shift);
        if (!was.empty() && !now.empty()) {
            std::sort(was.begin(), was.end()); std::sort(now.begin(), now.end());
            shift += 12 * (int) std::lround((was[was.size() / 2] - now[now.size() / 2]) / 12.0);
        }
        place(s.barStart(sec.startBar), s.barStart(sec.endBar), L, shift);
        analyse(s);
        return section;
    }
    // bars of its own at the end: a copy of the source bars (chords, other lines), then the tune replaced
    const int at = s.bars;
    int si = insertBars(d, at, fromBar, count);
    if (v == Variation::Augmented) {
        const int si2 = insertBars(d, s.bars, fromBar, count);
        const double a = s.barStart(at);
        // the first copy stretched over both: notes and chords twice as long
        for (auto& l : s.lines) l.notes.erase(std::remove_if(l.notes.begin(), l.notes.end(), [&] (const SNote& n) { return n.start >= a + L - 1e-6 && n.start < a + 2 * L - 1e-6; }), l.notes.end());
        for (auto it = s.chordEdits.begin(); it != s.chordEdits.end();) { const double b = it->first / 1000.0; if (b >= a + L - 1e-6 && b < a + 2 * L - 1e-6) it = s.chordEdits.erase(it); else ++it; }
        for (auto it = s.chordEnds.begin(); it != s.chordEnds.end();) { const double b = it->first / 1000.0; if (b >= a + L - 1e-6 && b < a + 2 * L - 1e-6) it = s.chordEnds.erase(it); else ++it; }   // 1.72
        remapRegion(s, a, L, [] (double x) { return x * 2; });
        if (si2 >= 0 && si >= 0 && si2 < (int) d.plan.sections.size()) { d.plan.sections[(size_t) si].endBar = d.plan.sections[(size_t) si2].endBar; d.plan.sections.erase(d.plan.sections.begin() + si2); }
    } else if (v == Variation::Waltz) {
        const double a = s.barStart(at);
        remapRegion(s, a, L, waltzPos);
        s.meter.erase(std::remove_if(s.meter.begin(), s.meter.end(), [&] (const orch::MeterChange& m) { return m.bar >= at; }), s.meter.end());
        s.meter.push_back({at, 3, 4});
        s.meter.push_back({at + count, num0, den0});   // bars added after it are in the song's time again
        std::sort(s.meter.begin(), s.meter.end(), [] (const orch::MeterChange& x, const orch::MeterChange& y) { return x.bar < y.bar; });
    }
    if (si < 0 || si >= (int) d.plan.sections.size()) return -1;
    auto& sec = d.plan.sections[(size_t) si];
    static const char* shortName[] = {"heroic", "tender", "minor", "waltz", "augmented", "fragment", "inverted", "ornamented"};
    sec.name = srcName + " (" + shortName[std::clamp((int) v, 0, 7)] + ")";
    const double t0 = s.barStart(sec.startBar), t1 = s.barStart(sec.endBar);
    place(t0, t1, std::max(1e-3, t1 - t0), 0);
    analyse(s);
    fitSections(d.plan, s);
    d.expr.fit(s.length());
    return si;
}

// ---------------------------------------------------------------- transitions and endings
const char* transitionName(Transition t) {
    static const char* n[] = {"None", "Riser", "Swell", "Pickup run", "Drum fill", "Silence, then hit", "Modulation", "String run", "Harp glissando", "Brass rip", "Falling run"};
    return n[std::clamp((int) t, 0, (int) Transition::Count - 1)];
}
const char* transitionSays(Transition t) {
    static const char* n[] = {"Batuta's own fills into bigger sections", "strings climbing in tremolo with a cymbal swell", "everyone grows into the next section",
                              "a quick scale run in the woodwinds and violins", "snare and toms into a crash", "a beat of silence, then everyone hits together",
                              "up a step into a new key, through its dominant",
                              "the violins rush up the scale into the downbeat", "a harp sweep on the chord into the downbeat",
                              "horns and trombones rip up into the hit", "the woodwinds cascade down into the new section"};
    return n[std::clamp((int) t, 0, (int) Transition::Count - 1)];
}
bool transitionIsRun(Transition t) { return t == Transition::StringRun || t == Transition::HarpGliss || t == Transition::BrassRip || t == Transition::FallingRun; }
const char* runScaleName(int k) { static const char* n[] = {"The chord's scale", "Pentatonic", "Whole tone", "Chromatic", "Harmonic minor"}; return n[std::clamp(k, 0, kRunScales - 1)]; }
const char* runScaleSays(int k) { static const char* n[] = {"in the key, bent to each chord", "no half steps: open, bright", "dreamy, magical", "every half step: a rush", "dark, exotic"}; return n[std::clamp(k, 0, kRunScales - 1)]; }
const char* endingName(Ending e) {
    static const char* n[] = {"As written", "Big final hit", "Fade on a held chord", "Ritardando to the tonic", "Picardy third", "Echo of the theme", "Stinger"};
    return n[std::clamp((int) e, 0, 6)];
}
const char* endingSays(Ending e) {
    static const char* n[] = {"the last bars as they are", "everyone on the tonic, short and loud, timpani and crash", "the tonic chord held over the last two bars, fading away",
                              "slowing down over the last two bars into a held tonic", "a minor song ends on the major chord",
                              "the opening of the tune, quiet, over a soft chord", "one short loud hit, then silence"};
    return n[std::clamp((int) e, 0, 6)];
}

void modulateInto(Doc& d, int section, int semitones) {
    if (section <= 0 || section >= (int) d.plan.sections.size() || semitones == 0) return;
    Song& s = d.song;
    const int from = d.plan.sections[(size_t) section].startBar;
    const KeySpan* k = s.keyAtBar(from);
    const int tonic = k ? k->tonic : 0, mode = k ? k->mode : 0;
    const int newTonic = (((tonic + semitones) % 12) + 12) % 12;
    transposeSong(s, from, s.bars, tonic, mode, newTonic, mode);
    setKey(s, from, s.bars, newTonic, mode);
    // the dominant of the new key on the last two beats before it
    const double ns = s.barStart(from), beat = s.beatLen(std::max(0, from - 1));
    const double at = std::max(s.barStart(std::max(0, from - 1)), ns - 2 * beat);
    setChord(s, at, orch::makeChord((newTonic + 7) % 12, "7"));
    d.plan.sections[(size_t) section].transIn = (int) Transition::Modulation;
}

namespace {
struct Ed {
    const Song& s; const Plan& plan; Arrangement& A;
    int sec = -1, sec2 = -1;   // 1.19: the sections whose ensembles decide (-1: the song's); each note lands only where its player is on
    bool on(int p) const { return p >= 0 && p < kParts && (partOnAt(plan, sec, p) || (sec2 >= 0 && partOnAt(plan, sec2, p))); }
    // a bar whose notes you wrote yourself (close-up): the transition and the ending leave it alone
    bool edited(int p, double t) const {
        const int b = s.barAt(t + 1e-6);
        for (auto& e : plan.edits) if (e.notes && e.part == p && e.bar == b && e.second == plan.editsSecond) return true;   // 1.71.3
        return false;
    }
    // part p's notes in [a, z): cut the ones that reach in, drop the ones that start there
    void clear(int p, double a, double z) {
        auto& v = A.parts[(size_t) p];
        std::vector<PNote> out;
        for (auto& n : v) {
            if (edited(p, n.start)) { out.push_back(n); continue; }
            if (n.start >= a - 1e-6 && n.start < z - 1e-6) continue;
            if (n.start < a && n.start + n.len > a + 1e-6) { PNote x = n; x.len = a - n.start; if (x.len > 0.03) out.push_back(x); continue; }
            out.push_back(n);
        }
        v = out;
    }
    bool plays(int p, double a, double z) const { for (auto& n : A.parts[(size_t) p]) if (n.start < z - 1e-6 && n.start + n.len > a + 1e-6) return true; return false; }
    void add(int p, double st, double len, int pitch, int vel, Art art = Art::Auto) {
        if (pitch < 0 || edited(p, st)) return;
        if (!partOnAt(plan, sectionAt(plan, s.barAt(st + 1e-6)), p)) return;   // 1.19: not in the ensemble of the section it lands in
        PNote n; n.start = st; n.len = std::max(0.03, len); n.pitch = std::clamp(pitch, 0, 127); n.vel = std::clamp(vel, 1, 127);
        if (art != Art::Auto && artFitsPart(p, art)) { n.art = art; n.artAuto = false; }
        A.parts[(size_t) p].push_back(n);
    }
    void shape(int p, double a, double z, Shape k) { ShapeMark m; m.start = a; m.end = z; m.kind = k; m.why = "the transition / ending"; A.shapes[(size_t) p].push_back(m); }
    void fill(int p, int bar, const std::string& what) { A.fills.push_back({p, bar, what}); }
};
// the tonic chord of the key at `bar`: root, 3rd, 5th (the 3rd major if `major`)
std::vector<int> tonicTriad(const Song& s, int bar, bool major, bool forceMajor = false) {
    const KeySpan* k = s.keyAtBar(bar);
    const int t = k ? k->tonic : 0;
    const bool minor = k && isMinorMode(k->mode) && !forceMajor;
    (void) major;
    return {t, (t + (minor ? 3 : 4)) % 12, (t + 7) % 12};
}
// everyone who played in [a, z) gets a tone of `pcs` (the low ones the root): a chord for the orchestra
void tutti(Ed& e, const std::vector<int>& pcs, double a, double z, double at, double len, int vel, Art art, std::vector<int>* who = nullptr) {
    std::vector<int> ps;
    for (int p = 0; p < kParts; ++p) if (!isDrum(p) && p != Ti && e.on(p) && e.plays(p, a, z)) ps.push_back(p);
    std::sort(ps.begin(), ps.end(), [] (int x, int y) { return part(x).comfortHigh > part(y).comfortHigh; });
    int k = 0;
    for (int p : ps) {
        const auto& d = part(p);
        const int centre = (d.comfortLow + d.comfortHigh) / 2;
        const bool low = d.comfortHigh < 62 || p == Cb || p == Tu || p == Bn;
        if (isPiano(p)) {   // a full chord in the right hand, the root below
            for (int q = 0; q < 3; ++q) e.add(p, at, len, nearestPc(pcs[(size_t) q], 66 + q * 4, p), vel - 10);
            e.add(p, at, len, nearestPc(pcs[0], 40, p), vel - 10);
        } else if (part(p).chords) {
            for (int q = 0; q < 3; ++q) e.add(p, at, len, nearestPc(pcs[(size_t) q], centre + q * 4, p), vel - 8);
        } else {
            const int pc = low ? pcs[0] : pcs[(size_t) (k++ % 3)];
            e.add(p, at, len, nearestPc(pc, centre, p), vel, art);
        }
        if (who) who->push_back(p);
    }
}
}

// the key's scale, bent to the chord sounding at `t`: over A in D Mixolydian, C becomes C#
// (the scale note a semitone from a chord tone moves onto it, keeping the steps even)
static std::vector<int> chordScale(const Song& s, const std::vector<int>& sc, double t) {
    std::vector<int> v = sc;
    const ChordSpan* ch = s.chordAt(t + 1e-3);
    if (!ch || !ch->chord.valid()) return v;
    for (int c : orch::chordPcs(ch->chord)) {
        if (hasPc(v, c)) continue;
        int best = -1, bestGap = 99;
        for (size_t i = 0; i < v.size(); ++i) {
            if (pcOf(c - v[i]) != 1 && pcOf(v[i] - c) != 1) continue;
            auto w = v; w[i] = pcOf(c); std::sort(w.begin(), w.end());
            int gap = 0; for (size_t j = 0; j < w.size(); ++j) gap = std::max(gap, pcOf(w[(j + 1) % w.size()] - w[j]));
            if (gap < bestGap) { bestGap = gap; best = (int) i; }
        }
        if (best >= 0) v[(size_t) best] = pcOf(c);
    }
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}
// a step-wise run from `steps` scale steps below `top` up to one step below it, each note in the chord's scale
static int runPitch(const Song& s, const std::vector<int>& sc, double t, int top, int stepsBelow) {
    const auto v = chordScale(s, sc, t);
    return pitchOfDegree(v, degreeOf(v, top) - stepsBelow);
}

// 1.73: the notes a run or glissando goes through at `t`, landing on `targetPc`: the chord's scale, pentatonic, whole tone,
// chromatic or harmonic minor (the last two from the key's tonic; the whole tone from the note it lands on)
static std::vector<int> runScaleAt(const Song& s, const std::vector<int>& sc, double t, int kind, int targetPc) {
    const KeySpan* k = s.keyAtBar(s.barAt(t + 1e-6));
    const int tonic = k ? k->tonic : 0; const bool minor = k && isMinorMode(k->mode);
    std::vector<int> v;
    switch (kind) {
        case 1: for (int x : minor ? std::vector<int> {0, 3, 5, 7, 10} : std::vector<int> {0, 2, 4, 7, 9}) v.push_back(pcOf(tonic + x)); break;
        case 2: for (int x = 0; x < 12; x += 2) v.push_back(pcOf(targetPc + x)); break;
        case 3: for (int x = 0; x < 12; ++x) v.push_back(x); break;
        case 4: for (int x : {0, 2, 3, 5, 7, 8, 11}) v.push_back(pcOf(tonic + x)); break;
        default: return chordScale(s, sc, t);
    }
    if (!hasPc(v, targetPc)) v.push_back(pcOf(targetPc));   // it always lands on its note
    std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}
// `n` notes from `a` to `z` stepping through the scale into `target` (up: from below; down: from above), the last one a step
// before it (the new section plays the target itself); folded into the part's range
static void runNotes(Ed& e, const Song& s, const std::vector<int>& sc, int kind, int p, double a, double z, int target, int n, bool up, int v0, int v1, Art art, bool land) {
    const auto& d = part(p);
    const double each = (z - a) / n;
    for (int q = 0; q < n; ++q) {
        const double t = a + q * each;
        const auto v = runScaleAt(s, sc, t, kind, pcOf(target));
        int pitch = pitchOfDegree(v, degreeOf(v, target) + (up ? -(n - q) : (n - q)));
        while (pitch < d.low) pitch += 12;
        while (pitch > d.high) pitch -= 12;
        e.add(p, t, each * 0.95, pitch, v0 + (v1 - v0) * q / std::max(1, n - 1), art);
    }
    if (land && !e.plays(p, z, z + 0.05)) e.add(p, z, std::min(1.0, s.beatLen(s.barAt(z + 1e-6))), target, std::max(v0, v1), Art::Marcato);
}

void addTransitions(const Song& s, const Plan& plan, Arrangement& A) {
    Ed e {s, plan, A};
    for (size_t si = 1; si < plan.sections.size(); ++si) {
        const auto& nxt = plan.sections[si];
        const auto kind = (Transition) nxt.transIn;
        if (kind == Transition::None) continue;
        const auto& prev = plan.sections[si - 1];
        e.sec = (int) si - 1; e.sec2 = (int) si;
        const int nb = nxt.startBar;
        if (nb <= 0 || nb > s.bars) continue;
        const int tb = std::max(prev.startBar, nb - std::max(1, nxt.transBars));
        const double ts = s.barStart(tb), ns = s.barStart(nb), beat = s.beatLen(nb - 1);
        const ChordSpan* nc = s.chordAt(ns + 1e-3);
        const ChordSpan* cc = s.chordAt(std::max(0.0, ns - 1e-3));
        const auto ncp = nc && nc->chord.valid() ? orch::chordPcs(nc->chord) : std::vector<int> {0, 4, 7};
        const auto sc = scaleOf(s, nb - 1);
        auto cymbalRoll = [&] (double a) { if (e.on(Cy)) { e.clear(Cy, a, ns); e.add(Cy, a, ns - a, part(Cy).hits[2], 70, Art::Roll); e.shape(Cy, a, ns, Shape::Cresc); e.fill(Cy, nb - 1, std::string(transitionName(kind)) + ": a cymbal swell"); } };
        switch (kind) {
            case Transition::Riser: {
                const int steps = std::max(2, (int) std::round((ns - ts) / (2 * beat)));
                const double each = (ns - ts) / steps;
                int k = 0;
                for (int p : {V1, V2, Va, Vc}) {
                    if (!e.on(p)) continue;
                    e.clear(p, ts, ns);
                    const auto& d = part(p);
                    const int target = nearestPc(ncp[(size_t) (k % (int) ncp.size())], d.comfortHigh - 3, p);
                    for (int q = 0; q < steps; ++q) {
                        int pitch = runPitch(s, sc, ts + q * each, target, steps - q);
                        while (pitch < d.low) pitch += 12;
                        e.add(p, ts + q * each, each * 0.98, pitch, 60 + 40 * q / steps, Art::Tremolo);
                    }
                    e.shape(p, ts, ns, Shape::Cresc);
                    e.fill(p, nb - 1, "Riser: strings climbing in tremolo");
                    ++k;
                }
                cymbalRoll(std::max(ts, ns - s.barLen(nb - 1)));
                break;
            }
            case Transition::Swell: case Transition::Modulation: {
                const double a = kind == Transition::Modulation ? std::max(ts, ns - s.barLen(nb - 1)) : ts;
                for (int p = 0; p < kParts; ++p) if (!isDrum(p) && e.on(p) && e.plays(p, a, ns)) { e.shape(p, a, ns, Shape::Cresc); e.fill(p, nb - 1, std::string(transitionName(kind)) + ": growing into the next section"); }
                if (e.on(Ti) && !e.plays(Ti, ns - beat * 2, ns)) {
                    e.clear(Ti, ns - 2 * beat, ns);
                    e.add(Ti, ns - 2 * beat, 2 * beat, nearestPc(ncp[0], 45, Ti), 72, Art::Roll); e.shape(Ti, ns - 2 * beat, ns, Shape::Cresc);
                }
                cymbalRoll(std::max(a, ns - s.barLen(nb - 1)));
                break;
            }
            case Transition::Pickup: {
                const double a = ns - 2 * beat;
                int k = 0;
                // the run goes to instruments that aren't carrying the tune (they keep it)
                std::vector<int> runners;
                for (int p : {Fl, Cl, V1, Ob, V2}) {
                    if (!e.on(p) || runners.size() >= 3) continue;
                    const Role r = si - 1 < A.cells.size() ? A.cells[si - 1][(size_t) p].role : Role::Auto;
                    if (r == Role::Melody || r == Role::SecondVoice || r == Role::Countermelody) continue;
                    runners.push_back(p);
                }
                for (int p : runners) {
                    e.clear(p, a, ns);
                    const auto& d = part(p);
                    const int top = nearestPc(ncp[(size_t) (k == 1 ? 1 % ncp.size() : 0)], d.comfortHigh - (k == 2 ? 10 : 4), p);
                    const int n = 8;
                    for (int q = 0; q < n; ++q) {
                        int pitch = runPitch(s, sc, a + q * (2 * beat / n), top, n - q);
                        while (pitch < d.low) pitch += 12;
                        e.add(p, a + q * (2 * beat / n), 2 * beat / n * 0.95, pitch, 70 + q * 4, Art::Legato);
                    }
                    e.shape(p, a, ns, Shape::Cresc);
                    e.fill(p, nb - 1, "Pickup run into the next section");
                    ++k;
                }
                break;
            }
            case Transition::DrumFill: {
                const double a = ns - 2 * beat;
                if (e.on(Sn) && !e.on(Tm)) { e.clear(Sn, a, ns); for (int q = 0; q < 2; ++q) e.add(Sn, a + q * beat / 2, beat / 4, part(Sn).hits[0], 80 + q * 6); for (int q = 0; q < 4; ++q) e.add(Sn, a + beat + q * beat / 4, beat / 8, part(Sn).hits[0], 92 + q * 8); e.fill(Sn, nb - 1, "Drum fill"); }
                if (e.on(Tm)) {   // high to low across the toms, the last beat in sixteenths
                    e.clear(Tm, a, ns);
                    for (int q = 0; q < 2; ++q) e.add(Tm, a + q * beat / 2, beat / 4, part(Tm).hits[2], 84 + q * 6);
                    for (int q = 0; q < 4; ++q) e.add(Tm, a + beat + q * beat / 4, beat / 8, part(Tm).hits[(size_t) (2 - std::min(2, q * 3 / 4))], 96 + q * 6);
                    e.fill(Tm, nb - 1, "Tom fill");
                }
                if (e.on(Cy)) e.add(Cy, ns, 2 * beat, part(Cy).hits[0], 112, Art::Hit);
                if (e.on(Bd)) e.add(Bd, ns, beat / 2, part(Bd).hits[0], 112, Art::Hit);
                break;
            }
            case Transition::SilenceHit: {
                const double a = ns - beat;
                for (int p = 0; p < kParts; ++p) e.clear(p, a, ns);
                for (int p = 0; p < kParts; ++p) {
                    if (isDrum(p)) continue;
                    for (auto& n : A.parts[(size_t) p]) if (std::abs(n.start - ns) < 0.05) {
                        n.vel = std::max(n.vel, 118);
                        if (artFitsPart(p, Art::Marcato) && !isPiano(p) && p != Hp && p != Gl) { n.art = Art::Marcato; n.artAuto = false; }
                    }
                }
                if (e.on(Cy)) e.add(Cy, ns, 2 * beat, part(Cy).hits[0], 118, Art::Hit);
                if (e.on(Bd)) e.add(Bd, ns, beat / 2, part(Bd).hits[0], 118, Art::Hit);
                if (e.on(Ti)) e.add(Ti, ns, beat / 2, nearestPc(ncp[0], 45, Ti), 116);
                for (int p : {Cy, Bd}) e.fill(p, nb - 1, "Silence, then hit");
                break;
            }
            case Transition::StringRun: case Transition::HarpGliss: case Transition::BrassRip: case Transition::FallingRun: {
                // 1.73: a run into the section, following the chords it passes through; its notes (Section::runScale) and length (runBeats)
                const double L = std::min(ns - s.barStart(prev.startBar), std::clamp(nxt.runBeats, 1, 4) * beat);
                const double a = ns - L;
                const int sk = std::clamp(nxt.runScale, 0, kRunScales - 1);
                const int per = std::clamp((int) std::lround(L / beat * 8), 6, 24);   // 32nds: a rush
                auto top = [&] (int p, int k, int below) { const auto& d = part(p); return nearestPc(ncp[(size_t) (k % (int) ncp.size())], d.comfortHigh - below, p); };
                if (kind == Transition::StringRun) {
                    int k = 0;
                    for (int p : {V1, V2, Va}) {
                        if (!e.on(p)) continue;
                        e.clear(p, a, ns);
                        const int t = p == Va ? top(p, 0, 7) : top(p, k == 0 ? 0 : 1, k == 0 ? 3 : 6);
                        runNotes(e, s, sc, sk, p, a, ns, t, per, true, 64, 104, Art::Legato, true);
                        e.shape(p, a, ns, Shape::Cresc);
                        e.fill(p, nb - 1, "String run into the next section");
                        ++k;
                    }
                } else if (kind == Transition::HarpGliss) {
                    const int p = e.on(Hp) ? Hp : e.on(Pn1) ? Pn1 : -1;
                    if (p >= 0) {
                        e.clear(p, a, ns);
                        const int t = top(p, 0, 6);
                        runNotes(e, s, sc, sk, p, a, ns, t, std::clamp(per * 2, 12, 36), true, 58, 96, Art::Auto, false);
                        e.fill(p, nb - 1, "Harp glissando into the next section");
                    }
                    if (e.on(Cy)) { e.clear(Cy, a, ns); e.add(Cy, a, ns - a, part(Cy).hits[2], 56, Art::Roll); e.shape(Cy, a, ns, Shape::Cresc); }
                } else if (kind == Transition::BrassRip) {
                    const double ra = std::max(a, ns - std::min(L, beat * 0.75));   // a rip is quick: the last part of the time
                    int k = 0;
                    for (int p : {Hn, Tb, Tp}) {
                        if (!e.on(p)) continue;
                        e.clear(p, ra, ns);
                        runNotes(e, s, sc, sk, p, ra, ns, top(p, k, p == Tp ? 4 : 6), 5, true, 80, 118, Art::Legato, true);
                        e.shape(p, ra, ns + beat, Shape::Sfz);
                        e.fill(p, nb - 1, "Brass rip into the next section");
                        ++k;
                    }
                } else {   // a falling run: the woodwinds one after another, down into the new chord
                    int k = 0;
                    for (int p : {Picc, Fl, Ob, Cl}) {
                        if (!e.on(p) || k >= 3) continue;
                        const double off = k * (L / per) * 2;   // each enters a little after the one above (a cascade)
                        e.clear(p, a, ns);
                        runNotes(e, s, sc, sk, p, a + off, ns, top(p, k, 8 + 4 * k), std::max(4, per - 2 * k), false, 96, 74, Art::Legato, false);
                        e.fill(p, nb - 1, "Falling run into the next section");
                        ++k;
                    }
                }
                break;
            }
            default: break;
        }
        (void) cc;
    }
    for (auto& v : A.parts) std::sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start; });
}

void applyEnding(const Song& s, const Plan& plan, Arrangement& A) {
    const auto kind = (Ending) plan.ending;
    if (kind == Ending::AsWritten || s.bars < 2) return;
    Ed e {s, plan, A};
    e.sec = sectionAt(plan, s.bars - 1);
    const int L = s.bars - 1;
    const double ls = s.barStart(L), le = s.length(), pb = s.barStart(std::max(0, L - 1)), beat = s.beatLen(L);
    const KeySpan* k = s.keyAtBar(L);
    const bool minor = k && isMinorMode(k->mode);
    auto triad = tonicTriad(s, L, !minor, kind == Ending::Picardy);
    auto clearAll = [&] (double a) { for (int p = 0; p < kParts; ++p) e.clear(p, a, le + 1); };
    switch (kind) {
        case Ending::BigHit: case Ending::Stinger: {
            // who plays in the bar before: they all hit
            clearAll(ls);
            const bool big = kind == Ending::BigHit;
            const double len = big ? beat : beat / 4;
            tutti(e, triad, pb, ls, ls, len, big ? 122 : 124, big ? Art::Marcato : Art::Staccato);
            // tutti() looks at who still plays in [pb, ls): that's everyone who played in the bar before
            // 1.9.2: the drums hit the end only if they were playing (an idea without them stays without them)
            Arrangement before = A; Ed was {s, plan, before};
            auto played = [&] (int p) { return was.plays(p, s.barStart(std::max(0, L - 2)), le + 1); };
            if (e.on(Ti) && played(Ti)) { if (big) { e.clear(Ti, ls - beat, ls); e.add(Ti, ls - beat, beat, nearestPc(triad[0], 45, Ti), 80, Art::Roll); e.shape(Ti, ls - beat, ls, Shape::Cresc); } e.add(Ti, ls, beat / 2, nearestPc(triad[0], 45, Ti), 120); }
            if (e.on(Cy) && played(Cy)) e.add(Cy, ls, big ? 4 * beat : beat / 2, part(Cy).hits[0], 120, big ? Art::Hit : Art::Choke);
            if (e.on(Bd) && played(Bd)) e.add(Bd, ls, beat / 2, part(Bd).hits[0], 120, Art::Hit);
            for (int p = 0; p < kParts; ++p) if (!isDrum(p)) e.shape(p, ls, ls + len, Shape::Sfz);
            e.fill(Cy, L, big ? "Ending: big final hit" : "Ending: stinger");
            break;
        }
        case Ending::Fade: case Ending::Rit: case Ending::Picardy: {
            const double a = kind == Ending::Fade ? pb : ls;   // the fade holds two bars, the others the last one
            const double before0 = kind == Ending::Fade ? s.barStart(std::max(0, L - 2)) : pb;
            Arrangement keep = A;
            clearAll(a);
            Ed probe {s, plan, keep};
            std::vector<int> ps;
            for (int p = 0; p < kParts; ++p) if (!isDrum(p) && p != Ti && p != Gl && e.on(p) && probe.plays(p, before0, a)) ps.push_back(p);
            // the held chord: the tune keeps its top on the tonic or the 3rd
            std::sort(ps.begin(), ps.end(), [] (int x, int y) { return part(x).comfortHigh > part(y).comfortHigh; });
            int kk = 0;
            for (int p : ps) {
                const auto& d = part(p);
                const int centre = (d.comfortLow + d.comfortHigh) / 2;
                const bool low = d.comfortHigh < 62 || p == Cb || p == Tu || p == Bn;
                const int vel = kind == Ending::Fade ? 64 : 84;
                if (isPiano(p) || d.chords) { for (int q = 0; q < 3; ++q) e.add(p, a, le - a, nearestPc(triad[(size_t) q], 60 + q * 4, p), vel - 8); if (isPiano(p)) e.add(p, a, le - a, nearestPc(triad[0], 40, p), vel - 8); }
                else e.add(p, a, le - a, nearestPc(low ? triad[0] : triad[(size_t) (kk++ % 3)], centre, p), vel, Art::Sustain);
                e.shape(p, a, le, kind == Ending::Fade ? Shape::Dim : Shape::Swell);
            }
            if (e.on(Ti) && kind != Ending::Fade && probe.plays(Ti, before0, a)) { e.add(Ti, a, le - a, nearestPc(triad[0], 45, Ti), 70, Art::Roll); e.shape(Ti, a, le, Shape::Dim); }
            if (!ps.empty()) e.fill(ps.front(), L, std::string("Ending: ") + endingName(kind));
            break;
        }
        case Ending::Echo: {
            const double a = pb;
            clearAll(a);
            // a soft chord in the low strings
            for (int p : {Va, Vc}) if (e.on(p)) { e.add(p, a, le - a, nearestPc(p == Vc ? triad[0] : triad[1], (part(p).comfortLow + part(p).comfortHigh) / 2, p), 46, Art::Sustain); e.shape(p, a, le, Shape::Dim); }
            // the opening of the tune on a solo instrument, quiet
            int solo = -1; for (int p : {Fl, Cl, Ob, V1, Pn1}) if (e.on(p)) { solo = p; break; }
            if (solo >= 0) {
                std::vector<SNote> m;
                for (auto& l : s.lines) if (l.on && l.role == LineRole::Melody) m.insert(m.end(), l.notes.begin(), l.notes.end());
                std::sort(m.begin(), m.end(), [] (const SNote& x, const SNote& y) { return x.start < y.start; });
                if (!m.empty()) {
                    const KeySpan* k0 = s.keyAtBar(s.barAt(m.front().start + 1e-6));
                    int shift = k0 && k ? (((k->tonic - k0->tonic) % 12) + 12) % 12 : 0; if (shift > 6) shift -= 12;
                    const double t0 = m.front().start, room = le - a - beat;
                    int n = 0;
                    for (auto& x : m) {
                        if (x.start - t0 >= room - 1e-6 || n >= 6) break;
                        e.add(solo, a + (x.start - t0), std::min(x.len, room - (x.start - t0)), fitRange(x.pitch + shift, solo), 52, Art::Legato);
                        ++n;
                    }
                    e.add(solo, a + room, beat, nearestPc(triad[0], (part(solo).comfortLow + part(solo).comfortHigh) / 2 + 5, solo), 46, Art::Sustain);
                    e.fill(solo, L, "Ending: an echo of the theme");
                }
            }
            break;
        }
        default: break;
    }
    for (auto& v : A.parts) std::sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start; });
}


// ---------------------------------------------------------------- divisi
void applyDivisi(const Song& s, const Plan& plan, Arrangement& A) {
    const int strings[5] = {V1, V2, Va, Vc, Cb};
    auto overlaps = [&] (int q, double a, double z) { for (auto& n : A.parts[(size_t) q]) if (n.start < z - 1e-6 && n.start + n.len > a + 1e-6) return true; return false; };
    for (int p : strings) {
        const int lim = plan.divisi[(size_t) p];
        if (lim < 2 || !plan.partOn[(size_t) p]) continue;
        auto& v = A.parts[(size_t) p];
        std::sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start || (a.start == b.start && a.pitch > b.pitch); });
        std::vector<PNote> keep, extra;
        for (size_t i = 0; i < v.size();) {
            size_t j = i; while (j < v.size() && std::abs(v[j].start - v[i].start) < 1e-3) ++j;
            if ((int) (j - i) <= lim) { for (size_t k = i; k < j; ++k) keep.push_back(v[k]); i = j; continue; }
            // which notes stay: the top, the bottom, then the 3rd and the 7th of the chord
            std::vector<PNote> g(v.begin() + (long) i, v.begin() + (long) j);
            const ChordSpan* ch = s.chordAt(g.front().start + 1e-3);
            const int root = ch && ch->chord.valid() ? ch->chord.root : -1;
            auto rank = [&] (size_t idx) {
                if (idx == 0) return 0;                  // the top
                if (idx == g.size() - 1) return 1;       // the bottom
                const int iv = root >= 0 ? pcOf(g[idx].pitch - root) : -1;
                if (iv == 3 || iv == 4) return 2;
                if (iv == 10 || iv == 11) return 3;
                return 4;
            };
            std::vector<size_t> order(g.size()); for (size_t k = 0; k < g.size(); ++k) order[k] = k;
            std::stable_sort(order.begin(), order.end(), [&] (size_t x, size_t y) { return rank(x) < rank(y); });
            for (size_t k = 0; k < order.size(); ++k) (k < (size_t) lim ? keep : extra).push_back(g[order[k]]);
            i = j;
        }
        v = keep;
        // the notes left over go to a string section that has room (silent then, the note in its range)
        for (auto& n : extra) {
            int best = -1, bestD = 1 << 20;
            for (int q : strings) {
                if (q == p || !partOnAt(plan, sectionAt(plan, s.barAt(n.start + 1e-6)), q)) continue;
                const auto& d = part(q);
                if (n.pitch < d.low || n.pitch > d.high) continue;
                if (overlaps(q, n.start, n.start + n.len)) continue;
                const int dist = std::abs(n.pitch - (d.comfortLow + d.comfortHigh) / 2);
                if (dist < bestD) { bestD = dist; best = q; }
            }
            if (best >= 0) A.parts[(size_t) best].push_back(n);
        }
    }
    for (auto& v : A.parts) std::sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start; });
}

// ---------------------------------------------------------------- why did Batuta do that?
static std::string noteName(int pitch, bool flats) {
    static const char* sh[] = {"C", "C\xe2\x99\xaf", "D", "D\xe2\x99\xaf", "E", "F", "F\xe2\x99\xaf", "G", "G\xe2\x99\xaf", "A", "A\xe2\x99\xaf", "B"};
    static const char* fl[] = {"C", "D\xe2\x99\xad", "D", "E\xe2\x99\xad", "E", "F", "G\xe2\x99\xad", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B"};
    return std::string((flats ? fl : sh)[pcOf(pitch)]) + std::to_string(pitch / 12 - 2 + (middleCOctave() - 3));   // Logic names: middle C is C3, as in the close-up
}
static std::string toneOf(const ChordSpan* ch, int pitch, const std::vector<int>& sc) {
    if (!ch || !ch->chord.valid()) return hasPc(sc, pitch) ? "a note of the key" : "a chromatic note";
    const auto pcs = orch::chordPcs(ch->chord);
    const int iv = pcOf(pitch - ch->chord.root);
    const bool in = hasPc(pcs, pitch);
    std::string what;
    if (!in) return std::string(hasPc(sc, pitch) ? "a passing note" : "a chromatic passing note") + " over " + ch->name;
    switch (iv) {
        case 0: what = "the root"; break;
        case 3: case 4: what = "the 3rd"; break;
        case 7: what = "the 5th"; break;
        case 6: what = "the \xe2\x99\xad" "5th"; break;
        case 8: what = "the \xe2\x99\xaf" "5th"; break;
        case 10: case 11: what = "the 7th"; break;
        case 9: what = "the 6th"; break;
        case 2: case 1: what = "the 9th"; break;
        case 5: what = "the 4th"; break;
        default: what = "a chord tone"; break;
    }
    return what + " of " + ch->name;
}
static std::string artWhy(const PNote& n, const CellInfo& c) {
    if (n.art == Art::Auto) return {};
    const std::string a = artName(n.art);
    if (!n.artAuto) return a + ": you chose it (or the transition did).";
    switch (n.art) {
        case Art::Legato: return a + ": the notes connect, a slur over the phrase.";
        case Art::Sustain: return a + ": a held note, not joined to the next.";
        case Art::Staccato: return a + ": a short note with room after it.";
        case Art::Spiccato: return a + ": short and fast, bounced bow.";
        case Art::Marcato: return a + ": loud and short, an accent.";
        case Art::Tremolo: return a + ": the figure is a tremolo.";
        case Art::Pizzicato: return a + ": " + (c.figure == Figure::PizzWalk ? "a walking pizzicato bass." : "plucked.");
        default: return a + ".";
    }
}
std::string whyNote(const Doc& d, const Arrangement& A, int p, const PNote& n) {
    const Song& s = d.song; const Plan& plan = d.plan;
    const int bar = s.barAt(n.start + 1e-6);
    const int si = sectionAt(plan, bar);
    const KeySpan* k = s.keyAtBar(bar);
    const bool flats = k ? orch::prefersFlats(k->tonic, k->mode) : false;
    std::string out = std::string(part(p).name) + ", " + (isDrum(p) ? std::string("a hit") : noteName(n.pitch, flats)) + ": ";
    for (auto& f : A.fills) if (f.part == p && f.bar == bar) return out + f.what + ".";
    if (const BarEdit* e = plan.editAt(p, bar); e && e->notes) return out + "you wrote this bar by hand in the close-up.";
    if (si < 0 || si >= (int) A.cells.size()) return out + "it plays here.";
    const CellInfo& c = A.cells[(size_t) si][(size_t) p];
    const auto& sec = plan.sections[(size_t) si];
    const std::string idea = ideaLabel(plan, sec);
    if (isDrum(p)) return out + std::string(roleName(c.role)) + " in " + sec.name + ", because the idea is " + idea + ".";
    const ChordSpan* ch = s.chordAt(n.start + 1e-3);
    const auto sc = scaleOf(s, bar);
    // the tune at that moment
    int mp = -1;
    for (auto& l : s.lines) if (l.on && l.role == LineRole::Melody) for (auto& m : l.notes) if (m.start <= n.start + 1e-3 && m.start + m.len > n.start + 1e-3) mp = std::max(mp, m.pitch);
    std::string rel;
    if (c.role == Role::Melody || c.role == Role::AsWritten) rel = c.role == Role::Melody ? "the tune itself" : "your own line, as you wrote it";
    else if (mp >= 0) {
        const int dlt = mp - n.pitch;
        if (dlt == 0) rel = "doubling the tune";
        else if (pcOf(dlt) == 0) rel = std::string("doubling the tune ") + (dlt > 0 ? "an octave or more below" : "an octave or more above");
        else if (dlt > 0 && dlt <= 9) rel = "just under the tune";
        else if (dlt > 0) rel = "under the tune";
        else rel = "above the tune";
    }
    std::string tone = c.role == Role::Melody || c.role == Role::AsWritten ? std::string() : toneOf(ch, n.pitch, sc);
    out += tone.empty() ? rel : tone + (rel.empty() ? std::string() : ", " + rel);
    out += ". " + std::string(roleName(c.role)) + " in " + sec.name + " (" + roleSays(c.role) + ")";
    out += c.fromColour ? std::string(", because of the orchestra colour ") + colourName(plan.colour) : ", because the idea is " + idea;
    if (!c.layer.empty() && c.layer.find("your") != std::string::npos) out += " (" + c.layer + ")";
    out += ".";
    const std::string aw = artWhy(n, c);
    if (!aw.empty()) out += " " + aw;
    return out;
}
std::string whyCell(const Doc& d, const Arrangement& A, int si, int p) {
    const Plan& plan = d.plan;
    if (si < 0 || si >= (int) A.cells.size() || si >= (int) plan.sections.size()) return {};
    const CellInfo& c = A.cells[(size_t) si][(size_t) p];
    const auto& sec = plan.sections[(size_t) si];
    std::string out = std::string(part(p).name) + " in " + sec.name + ": " + roleName(c.role) + " (" + roleSays(c.role) + ")";
    if (!plan.partOn[(size_t) p]) return out + ". It's not in the ensemble you picked in Orchestra.";
    if (sec.cells[(size_t) p].role != Role::Auto) out += ", because you chose it";
    else if (c.fromColour) out += std::string(", because the orchestra colour is ") + colourName(plan.colour);
    else if (!c.layer.empty()) out += ", from the idea " + ideaLabel(plan, sec) + ": " + c.layer;
    else out += ", from the idea " + ideaLabel(plan, sec);
    if (c.role != Role::Rest && c.role != Role::Melody) out += std::string(". Figure: ") + figureName(c.figure);
    return out + ".";
}

// ---------------------------------------------------------------- notation and MusicXML
int keyFifths(int tonic, int mode) {
    const auto sc = scaleFor(tonic, mode);
    int best = 0, bestScore = -1;
    for (int f = -7; f <= 7; ++f) {
        const int t = pcOf(f * 7);
        const int maj[7] = {0, 2, 4, 5, 7, 9, 11};
        int score = 0; for (int st : maj) score += hasPc(sc, t + st) ? 1 : 0;
        score = score * 2 - std::abs(f) / 4;   // fewer accidentals when tied
        if (score > bestScore) { bestScore = score; best = f; }
    }
    return best;
}
std::vector<NEvent> notation(const Song& s, const std::vector<PNote>& notesIn, int fromBar, int toBar, int lowest, int highest) {
    std::vector<NEvent> out;
    fromBar = std::max(0, fromBar); toBar = std::min(s.bars, toBar);
    // quantize to 1/12 beat; notes that start together are one chord (the shortest length)
    struct Q { int64_t a, z; std::vector<int> ps; Art art; int vel; };
    std::vector<Q> q;
    const double a0 = s.barStart(fromBar), z0 = s.barStart(toBar);
    // 1.74: notes played by hand (off the grid a score can write) go through Find the rhythm first, so the score shows the
    // 8ths, 16ths and triplets you meant rather than the nearest 1/12 of a beat. Notes already on the grid stay as they are.
    std::vector<PNote> found;
    {
        std::vector<size_t> idx; std::vector<double> st, en; bool off = false;
        for (size_t i = 0; i < notesIn.size(); ++i) {
            const auto& n = notesIn[i];
            if (n.pitch < lowest || n.pitch > highest) continue;
            if (n.start + n.len <= a0 + 1e-6 || n.start >= z0 - 1e-6) continue;
            idx.push_back(i); st.push_back(n.start); en.push_back(n.start + n.len);
            if (std::abs(n.start * 24 - std::round(n.start * 24)) > 0.02) off = true;
        }
        if (off) {
            const auto R = findRhythm(s, st, en, true);
            found = notesIn;
            for (size_t k = 0; k < idx.size(); ++k) { auto& n = found[idx[k]]; n.start = R.starts[k]; n.len = std::max(1.0 / 24, R.ends[k] - R.starts[k]); }
        }
    }
    for (auto& n : found.empty() ? notesIn : found) {
        if (n.pitch < lowest || n.pitch > highest) continue;
        if (n.start + n.len <= a0 + 1e-6 || n.start >= z0 - 1e-6) continue;
        const int64_t a = std::llround(n.start * 12), z = std::max(a + 1, (int64_t) std::llround((n.start + n.len) * 12));
        if (!q.empty() && q.back().a == a) { q.back().ps.push_back(n.pitch); q.back().z = std::min(q.back().z, z); continue; }
        q.push_back({a, z, {n.pitch}, n.art, n.vel});
    }
    std::sort(q.begin(), q.end(), [] (const Q& x, const Q& y) { return x.a < y.a; });
    for (size_t i = 0; i + 1 < q.size(); ++i) q[i].z = std::min(q[i].z, q[i + 1].a);   // one voice: a note ends where the next starts
    static const int vals[] = {48, 36, 24, 18, 12, 9, 6, 4, 3, 2, 1};
    auto fillSpan = [&] (int bar, int at, int units, const Q* src, bool tieIn, bool tieOut) {
        // split into notes a score can write, longest first
        std::vector<int> parts;
        int left = units;
        // in a bar, start on the beat when possible: write up to the next beat first
        while (left > 0) { for (int v : vals) if (v <= left) { parts.push_back(v); left -= v; break; } }
        for (size_t k = 0; k < parts.size(); ++k) {
            NEvent e; e.bar = bar; e.at = at; e.units = parts[k];
            switch (parts[k]) {
                case 48: e.type = 1; break; case 36: e.type = 2; e.dots = 1; break; case 24: e.type = 2; break;
                case 18: e.type = 4; e.dots = 1; break; case 12: e.type = 4; break; case 9: e.type = 8; e.dots = 1; break;
                case 6: e.type = 8; break; case 4: e.type = 8; e.triplet = true; break; case 3: e.type = 16; break;
                case 2: e.type = 16; e.triplet = true; break; default: e.type = 32; e.triplet = true; break;
            }
            if (src) {
                e.pitches = src->ps; std::sort(e.pitches.begin(), e.pitches.end());
                e.art = src->art; e.vel = src->vel;
                e.tieStop = k > 0 || tieIn; e.tieStart = k + 1 < parts.size() || tieOut;
            }
            out.push_back(e);
            at += parts[k];
        }
    };
    size_t qi = 0;
    for (int b = fromBar; b < toBar; ++b) {
        const int64_t bs = std::llround(s.barStart(b) * 12), be = std::llround(s.barStart(b + 1) * 12);
        int64_t t = bs;
        while (qi < q.size() && q[qi].z <= bs) ++qi;
        for (size_t k = qi; k < q.size() && q[k].a < be; ++k) {
            const int64_t a = std::max(q[k].a, bs), z = std::min(q[k].z, be);
            if (z <= t) continue;
            if (a > t) fillSpan(b, (int) (t - bs), (int) (a - t), nullptr, false, false);
            fillSpan(b, (int) (std::max(a, t) - bs), (int) (z - std::max(a, t)), &q[k], q[k].a < bs, q[k].z > be);
            t = z;
        }
        if (t < be) fillSpan(b, (int) (t - bs), (int) (be - t), nullptr, false, false);
    }
    return out;
}

static std::string xmlEsc(const std::string& in) {
    std::string o; for (char c : in) { if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '"') o += "&quot;"; else o += c; }
    return o;
}
std::string musicXml(const Doc& d, const Arrangement& A) {
    const Song& s = d.song;
    std::string x;
    x += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE score-partwise PUBLIC \"-//Recordare//DTD MusicXML 4.0 Partwise//EN\" \"http://www.musicxml.org/dtds/partwise.dtd\">\n";
    x += "<score-partwise version=\"4.0\">\n<work><work-title>" + xmlEsc(s.title) + "</work-title></work>\n";
    x += "<identification><encoding><software>Batuta 1.3 (Score Design Lab)</software></encoding></identification>\n<part-list>\n";
    std::vector<int> ps;
    {   // 1.69.4: the bass clarinet under the clarinet, the contrabassoon under the bassoon (score order)
        const std::vector<int>& order = scoreParts();   // 1.82: every instrument, in score order
        for (int p : order) if (!A.parts[(size_t) p].empty() && d.plan.partOn[(size_t) p]) ps.push_back(p);
    }
    // groups: woodwinds, brass, percussion, keys, strings (the score order)
    for (int p : ps) {
        x += "<score-part id=\"P" + std::to_string(p + 1) + "\"><part-name>" + xmlEsc(outputOfPart(d, p) < 0 || d.outputs[(size_t) outputOfPart(d, p)].track.empty() ? std::string(part(p).name) : d.outputs[(size_t) outputOfPart(d, p)].track) + "</part-name>";
        x += "<score-instrument id=\"P" + std::to_string(p + 1) + "-I1\"><instrument-name>" + xmlEsc(part(p).name) + "</instrument-name></score-instrument></score-part>\n";
    }
    x += "</part-list>\n";
    static const char* steps = "CCDDEFFGGAAB";
    static const int alterS[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
    static const char* stepsF = "CDDEEFGGAABB";
    static const int alterF[12] = {0, -1, 0, -1, 0, 0, -1, 0, -1, 0, -1, 0};
    auto typeName = [] (int t) { switch (t) { case 1: return "whole"; case 2: return "half"; case 4: return "quarter"; case 8: return "eighth"; case 16: return "16th"; default: return "32nd"; } };
    for (int p : ps) {
        const auto& def = part(p);
        // written pitch: clarinet and trumpet in B♭, horn in F, double bass an octave up, glockenspiel two down
        int written = 0, chrom = 0, diat = 0, octCh = 0;
        if (p == Cl || p == Tp) { written = 2; chrom = -2; diat = -1; }
        else if (p == Hn) { written = 7; chrom = -7; diat = -4; }
        else if (p == Cb) { written = 12; octCh = -1; }
        else if (p == BCl) { written = 14; chrom = -2; diat = -1; octCh = -1; }   // 1.69.4: the bass clarinet in B♭, a ninth below (treble clef)
        else if (p == Cbn) { written = 12; octCh = -1; }                          // the contrabassoon an octave below
        else if (p == Picc) { written = -12; octCh = 1; }                         // 1.69.5: the piccolo an octave above
        else if (p == Gl) { written = -24; octCh = 2; }
        // 1.82: the new instruments
        else if (p == AFl) { written = 5; chrom = -5; diat = -3; }                // alto flute in G
        else if (p == BFl || p == Gtr || p == EBs || p == SCb || p == ChT) { written = 12; octCh = -1; }   // an octave below what's written
        else if (p == EH) { written = 7; chrom = -7; diat = -4; }                 // English horn in F
        else if (p == EbCl) { written = -3; chrom = 3; diat = 2; }                // E-flat clarinet
        else if (p == CbCl) { written = 26; chrom = -2; diat = -1; octCh = -2; }  // contrabass clarinet in B-flat
        else if (p == PTp) { written = -10; chrom = 10; diat = 6; }               // piccolo trumpet in B-flat
        else if (p == Sax) { written = 9; chrom = -9; diat = -5; }                // alto saxophone in E-flat
        else if (p == Cel) { written = -12; octCh = 1; }                          // celesta an octave above
        const bool drum = isDrum(p);
        const bool piano = isPiano(p);
        const int centre = (def.comfortLow + def.comfortHigh) / 2;
        const std::string clef1 = drum ? "<clef><sign>percussion</sign></clef>" : piano ? "<clef number=\"1\"><sign>G</sign><line>2</line></clef><clef number=\"2\"><sign>F</sign><line>4</line></clef>"
                                : p == Va || p == SVa ? "<clef><sign>C</sign><line>3</line></clef>" : (centre + written < 58 ? "<clef><sign>F</sign><line>4</line></clef>" : "<clef><sign>G</sign><line>2</line></clef>");
        x += "<part id=\"P" + std::to_string(p + 1) + "\">\n";
        const int staves = piano ? 2 : 1;
        std::vector<std::vector<NEvent>> ev((size_t) staves);
        if (piano) { ev[0] = notation(s, A.parts[(size_t) p], 0, s.bars, 60, 127); ev[1] = notation(s, A.parts[(size_t) p], 0, s.bars, 0, 59); }
        else ev[0] = notation(s, A.parts[(size_t) p], 0, s.bars);
        std::vector<size_t> idx((size_t) staves, 0);
        int lastNum = -1, lastDen = -1, lastFifths = 99, lastLevel = -9;
        Art lastArt = Art::Auto;
        bool slur = false;
        for (int b = 0; b < s.bars; ++b) {
            x += "<measure number=\"" + std::to_string(b + 1) + "\">";
            const KeySpan* k = s.keyAtBar(b);
            int fifths = k ? keyFifths(k->tonic, k->mode) : 0;
            { int t = ((written % 12) + 12) % 12; int df = (t * 7) % 12; if (df > 6) df -= 12; fifths += df; }   // 1.82: any transposition (B-flat +2, F +1, E-flat +3, G -1)
            if (fifths > 7) fifths -= 12; if (fifths < -7) fifths += 12;
            const bool flats = fifths < 0;
            std::string attr;
            if (b == 0) attr += "<divisions>12</divisions>";
            if (fifths != lastFifths && !drum) { attr += "<key><fifths>" + std::to_string(fifths) + "</fifths></key>"; lastFifths = fifths; }
            if (s.numAt(b) != lastNum || s.denAt(b) != lastDen) { attr += "<time><beats>" + std::to_string(s.numAt(b)) + "</beats><beat-type>" + std::to_string(s.denAt(b)) + "</beat-type></time>"; lastNum = s.numAt(b); lastDen = s.denAt(b); }
            if (b == 0) {
                if (piano) attr += "<staves>2</staves>";
                attr += clef1;
                if (chrom != 0 || octCh != 0) attr += "<transpose>" + (diat ? "<diatonic>" + std::to_string(diat) + "</diatonic>" : std::string()) + "<chromatic>" + std::to_string(chrom) + "</chromatic>" + (octCh ? "<octave-change>" + std::to_string(octCh) + "</octave-change>" : std::string()) + "</transpose>";
            }
            if (!attr.empty()) x += "<attributes>" + attr + "</attributes>";
            // the section's level, as a dynamic at its start
            const int si = sectionAt(d.plan, b);
            if (si >= 0 && si < (int) A.cells.size() && d.plan.sections[(size_t) si].startBar == b) {
                const int lvl = A.cells[(size_t) si][(size_t) p].level;
                const CellInfo& c = A.cells[(size_t) si][(size_t) p];
                if (c.role != Role::Rest && lvl != lastLevel) {
                    static const char* dyn[] = {"p", "mp", "mf", "f", "ff"};
                    x += "<direction placement=\"below\"><direction-type><dynamics><" + std::string(dyn[std::clamp(lvl, 0, 4)]) + "/></dynamics></direction-type></direction>";
                    lastLevel = lvl;
                }
                if (d.plan.sections[(size_t) si].name.size() && p == ps.front())
                    x += "<direction placement=\"above\"><direction-type><rehearsal>" + xmlEsc(d.plan.sections[(size_t) si].name) + "</rehearsal></direction-type></direction>";
            }
            for (int st = 0; st < staves; ++st) {
                if (st > 0) x += "<backup><duration>" + std::to_string((int) std::lround(s.barLen(b) * 12)) + "</duration></backup>";
                auto& E = ev[(size_t) st];
                auto& i = idx[(size_t) st];
                while (i < E.size() && E[i].bar < b) ++i;
                for (; i < E.size() && E[i].bar == b; ++i) {
                    const NEvent& e = E[i];
                    // pizzicato / arco as text where it changes
                    if (!e.pitches.empty() && def.family == Family::Strings && ((e.art == Art::Pizzicato) != (lastArt == Art::Pizzicato))) {
                        x += std::string("<direction placement=\"above\"><direction-type><words>") + (e.art == Art::Pizzicato ? "pizz." : "arco") + "</words></direction-type></direction>";
                    }
                    if (!e.pitches.empty()) lastArt = e.art;
                    const bool legato = e.art == Art::Legato;
                    const NEvent* nx = i + 1 < E.size() ? &E[i + 1] : nullptr;
                    const bool nextLegato = nx && !nx->pitches.empty() && nx->art == Art::Legato;
                    if (e.pitches.empty()) {
                        x += "<note><rest" + std::string(e.units == (int) std::lround(s.barLen(b) * 12) ? " measure=\"yes\"" : "") + "/><duration>" + std::to_string(e.units) + "</duration><voice>" + std::to_string(st + 1) + "</voice>";
                        if (!(e.units == (int) std::lround(s.barLen(b) * 12))) { x += std::string("<type>") + typeName(e.type) + "</type>"; for (int dd = 0; dd < e.dots; ++dd) x += "<dot/>"; }
                        if (e.triplet) x += "<time-modification><actual-notes>3</actual-notes><normal-notes>2</normal-notes></time-modification>";
                        if (piano) x += "<staff>" + std::to_string(st + 1) + "</staff>";
                        x += "</note>";
                        if (slur) slur = false;
                        continue;
                    }
                    for (size_t q = 0; q < e.pitches.size(); ++q) {
                        const int wp = e.pitches[q] + written;
                        x += "<note>";
                        if (q > 0) x += "<chord/>";
                        if (drum) {
                            const int pc = pcOf(wp); const int oct = wp / 12 - 1;
                            x += std::string("<unpitched><display-step>") + steps[pc] + "</display-step><display-octave>" + std::to_string(oct) + "</display-octave></unpitched>";
                        } else {
                            const int pc = pcOf(wp); const int oct = wp / 12 - 1;
                            const char step = flats ? stepsF[pc] : steps[pc]; const int alter = flats ? alterF[pc] : alterS[pc];
                            x += std::string("<pitch><step>") + step + "</step>" + (alter ? "<alter>" + std::to_string(alter) + "</alter>" : std::string()) + "<octave>" + std::to_string(oct) + "</octave></pitch>";
                        }
                        x += "<duration>" + std::to_string(e.units) + "</duration>";
                        if (e.tieStop) x += "<tie type=\"stop\"/>";
                        if (e.tieStart) x += "<tie type=\"start\"/>";
                        x += "<voice>" + std::to_string(st + 1) + "</voice><type>" + typeName(e.type) + "</type>";
                        for (int dd = 0; dd < e.dots; ++dd) x += "<dot/>";
                        if (e.triplet) x += "<time-modification><actual-notes>3</actual-notes><normal-notes>2</normal-notes></time-modification>";
                        if (piano) x += "<staff>" + std::to_string(st + 1) + "</staff>";
                        std::string nt;
                        if (e.tieStop) nt += "<tied type=\"stop\"/>";
                        if (e.tieStart) nt += "<tied type=\"start\"/>";
                        if (q == 0) {
                            if (legato && !slur && nextLegato && !e.tieStart) { nt += "<slur type=\"start\" number=\"1\"/>"; slur = true; }
                            else if (slur && (!legato || !nextLegato) && !e.tieStart) { nt += "<slur type=\"stop\" number=\"1\"/>"; slur = false; }
                            std::string ar;
                            if (!e.tieStop) {
                                if (e.art == Art::Staccato || e.art == Art::Spiccato) ar += "<staccato/>";
                                if (e.art == Art::Marcato || e.art == Art::Sfz) ar += "<accent/>";
                            }
                            if (!ar.empty()) nt += "<articulations>" + ar + "</articulations>";
                            if (e.art == Art::Tremolo || e.art == Art::Roll) nt += "<ornaments><tremolo type=\"single\">3</tremolo></ornaments>";
                            if (e.art == Art::Trill && !e.tieStop) nt += "<ornaments><trill-mark/></ornaments>";
                        }
                        if (!nt.empty()) x += "<notations>" + nt + "</notations>";
                        x += "</note>";
                    }
                }
            }
            x += "</measure>\n";
        }
        x += "</part>\n";
    }
    x += "</score-partwise>\n";
    return x;
}

} // namespace bt
