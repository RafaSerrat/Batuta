// Shapes: Batuta writes dynamics inside the bar, the way a conductor marks a
// score. Long notes swell, lines climb into a louder section with a
// crescendo, phrases and the song end with a diminuendo, held chords before a
// change get fp then crescendo, tutti hits get sfz. They're sent on the mod
// wheel (CC1), which crossfades between soft and loud samples in most
// orchestral libraries (Symphony Series too). Your shapes and the mod wheel
// you draw in the close-up window always win.
#include "Music.h"
#include <algorithm>
#include <cmath>

namespace bt {

static double smoothstep(double a, double b, double t) { t = std::clamp((t - a) / (b - a), 0.0, 1.0); return t * t * (3 - 2 * t); }

float shapeDelta(Shape k, double x, double beatsLong) {
    x = std::clamp(x, 0.0, 1.0);
    switch (k) {
        case Shape::Swell: return (float) (-0.45 + 1.1 * std::sin(M_PI * x));
        case Shape::Cresc: return (float) (-0.5 + 1.0 * smoothstep(0.0, 1.0, x));
        case Shape::Dim: return (float) (0.45 - 1.0 * smoothstep(0.0, 1.0, x));
        case Shape::FpCresc: {
            if (x < 0.05) return 0.6f;
            if (x < 0.14) return (float) (0.6 - 1.2 * smoothstep(0.05, 0.14, x));
            return (float) (-0.6 + 1.2 * smoothstep(0.14, 1.0, x));
        }
        case Shape::Sfz: {
            const double beats = x * beatsLong;     // the accent decays within about a beat
            if (beats < 0.06) return 0.8f;
            return (float) (0.8 - 1.05 * smoothstep(0.06, 0.9, beats));
        }
        case Shape::Pulse: { const double b = x * beatsLong; const double f = b - std::floor(b); return (float) (-0.25 + 0.6 * std::sin(M_PI * f)); }
        default: return 0.0f;
    }
}

const ShapeMark* shapeAt(const Arrangement& A, int p, double beat) {
    const auto& v = A.shapes[(size_t) p];   // in time order: look only near the beat
    auto it = std::upper_bound(v.begin(), v.end(), beat, [] (double b, const ShapeMark& m) { return b < m.start - 1e-9; });
    for (int k = 0; k < 3 && it != v.begin(); ++k) { --it; if (beat >= it->start - 1e-9 && beat < it->end) return &*it; }
    return nullptr;
}

static float energyOf(const Plan& plan, int si) {
    if (si < 0 || si >= (int) plan.sections.size()) return -1;
    return tweakedEnergy(plan, plan.sections[(size_t) si].idea);
}

void writeShapes(const Song& s, const Plan& plan, Arrangement& A) {
    const int mode = plan.shapes.mode;
    const bool more = mode == 2, autoOn = mode == 1 || mode == 2;
    auto allowed = [&] (Shape k) { return plan.shapes.allow[(size_t) k]; };
    for (int p = 0; p < kParts; ++p) {
        auto& marks = A.shapes[(size_t) p];
        marks.clear();
        const auto& notes = A.parts[(size_t) p];
        double coveredTo = -1;
        for (size_t i = 0; i < plan.userShapes.size(); ++i) {   // yours, where you put them
            const auto& u = plan.userShapes[i];
            if ((u.part != p && u.part >= 0) || u.end <= u.start) continue;   // 1.9.4: part -1: a shape for everyone (Lights, all curves)
            ShapeMark m; m.start = u.start; m.end = u.end; m.kind = u.kind; m.mine = true; m.src = (int) i; m.why = "your shape";
            marks.push_back(m);
        }
        for (int b = 0; b < s.bars; ++b) {
            const double bs = s.barStart(b), be = s.barStart(b + 1), bl = be - bs;
            if (const BarEdit* e = plan.editAt(p, b); e && e->shapesMine && e->shape == Shape::Auto) { coveredTo = std::max(coveredTo, be); continue; }
            // yours first
            if (const BarEdit* e = plan.editAt(p, b); e && e->shape != Shape::Auto) {
                ShapeMark m; m.start = bs; m.end = be; m.kind = e->shape; m.mine = true; m.why = "your shape";
                marks.push_back(m); coveredTo = be; continue;
            }
            if (!autoOn || bs < coveredTo - 1e-6) continue;
            std::vector<const PNote*> in;
            for (auto& n : notes) if (n.start >= bs - 1e-6 && n.start < be - 1e-6) in.push_back(&n);
            if (in.empty()) continue;
            const int si = sectionAt(plan, b);
            if (si < 0 || si >= (int) A.cells.size()) continue;
            const CellInfo& c = A.cells[(size_t) si][(size_t) p];
            if (c.role == Role::AsWritten) continue;   // "as it is": only the shapes you draw yourself
            const Section& sec = plan.sections[(size_t) si];
            const Family fam = part(p).family;
            if (fam == Family::Drums) {   // drums: only rolls follow the mod wheel
                for (auto* n : in) if (n->art == Art::Roll && allowed(Shape::Cresc)) {
                    ShapeMark m; m.start = n->start; m.end = n->start + n->len; m.kind = n->start + n->len >= be - 1e-6 ? Shape::Cresc : Shape::Swell;
                    m.why = m.kind == Shape::Cresc ? "a roll that grows into what's next" : "a roll that swells"; marks.push_back(m); coveredTo = m.end;
                }
                continue;
            }
            if (fam == Family::Percussion || fam == Family::Keys) continue;   // no mod wheel dynamics there
            auto add = [&] (double a, double z, Shape k, const char* why) {
                ShapeMark m; m.start = a; m.end = std::max(a + 0.25, z); m.kind = k; m.why = why;
                marks.push_back(m); coveredTo = m.end;
            };
            const PNote& first = *in.front();
            double longest = 0; for (auto* n : in) longest = std::max(longest, n->len);
            bool allShort = true; for (auto* n : in) allShort &= n->len <= 0.6;
            // 1. a tutti hit
            if (allowed(Shape::Sfz) && first.start - bs < 0.02 && (c.figure == Figure::Hits || ((int) in.size() <= 2 && allShort && first.vel >= 92))) {
                add(bs, bs + std::min(bl, 1.5), Shape::Sfz, "a hit on the downbeat: sforzando");
                continue;
            }
            const bool lastBar = b == sec.endBar - 1;
            const bool songEnd = b >= s.bars - (more ? 2 : 1);
            const float eNow = energyOf(plan, si), eNext = energyOf(plan, si + 1);
            const bool louderNext = lastBar && eNext >= 0 && eNext > eNow + 0.04f;
            const bool softerNext = lastBar && eNext >= 0 && eNext < eNow - 0.04f;
            const bool heldFromStart = first.start - bs < 0.02 && first.len >= bl * 0.75;
            // 2. into a louder section
            if (louderNext) {
                if (heldFromStart && allowed(Shape::FpCresc)) { add(bs, be, Shape::FpCresc, "a held chord before a louder section: fp, then crescendo"); continue; }
                if (allowed(Shape::Cresc)) {
                    const double from = more && b > sec.startBar && be - s.barStart(b - 1) <= 8.5 ? s.barStart(b - 1) : bs;
                    if (from < bs && !marks.empty() && marks.back().end > from) marks.pop_back();
                    add(from, be, Shape::Cresc, "into a louder section: crescendo"); continue;
                }
            }
            // 3. endings
            if ((songEnd || softerNext) && allowed(Shape::Dim)) { add(bs, be, Shape::Dim, songEnd ? "the end of the song: diminuendo" : "into a softer section: diminuendo"); continue; }
            const bool lineRole = c.role == Role::Melody || c.role == Role::Counter || c.role == Role::SecondVoice;
            const int inSec = b - sec.startBar;
            if (lineRole && allowed(Shape::Dim) && !lastBar && (inSec % (more ? 2 : 4)) == (more ? 1 : 3)) {
                const PNote& last = *in.back();
                if (last.len >= 1.0) { add(last.start, std::min(be, last.start + last.len), Shape::Dim, "the end of a phrase: diminuendo"); continue; }
            }
            // 4. long notes breathe
            if (allowed(Shape::Swell)) {
                const double need = more ? std::min(2.0, bl * 0.5) : bl * 0.75;
                const PNote* lng = nullptr;
                for (auto* n : in) if (n->len >= need - 1e-6) { lng = n; break; }
                if (lng) { add(lng->start, std::min(lng->start + lng->len, lng->start + 2 * bl), Shape::Swell, "long notes: a swell"); continue; }
            }
            // 5. ostinato pulse
            if (allowed(Shape::Pulse) && (c.figure == Figure::Pulse || c.figure == Figure::Ostinato)) { add(bs, be, Shape::Pulse, "a moving figure: a small swell on every beat"); continue; }
        }
    }
    for (auto& v : A.shapes) std::sort(v.begin(), v.end(), [] (const ShapeMark& a, const ShapeMark& b) { return a.start < b.start; });
    // 1.9.4: a shape for everyone takes its place: Batuta's own shapes under it give way, in every part
    for (const auto& u : plan.userShapes) {
        if (u.part >= 0 || u.end <= u.start) continue;
        for (auto& marks : A.shapes) marks.erase(std::remove_if(marks.begin(), marks.end(), [&] (const ShapeMark& m) { return !m.mine && m.start < u.end - 1e-6 && m.end > u.start + 1e-6; }), marks.end());
    }
}

// the level of a section at a beat inside it: from its idea's energy; a section that builds rises
// from a little under it to a little over it
static float levelInside(const Plan& plan, const Song& s, int si, double beat) {
    si = std::clamp(si, 0, (int) plan.sections.size() - 1);
    const auto& sec = plan.sections[(size_t) si];
    float L = 0.30f + 0.50f * tweakedEnergy(plan, sec.idea);
    if (sec.build > 0) {
        const double a = s.barStart(sec.startBar), z = s.barStart(sec.endBar);
        const double x = std::clamp((beat - a) / std::max(1e-6, z - a), 0.0, 1.0);
        L += (sec.build >= 2 ? 0.14f : 0.08f) * (float) (x * 2 - 1);
    }
    return std::clamp(L, 0.05f, 1.0f);
}
float sectionLevel(const Plan& plan, const Song& s, double beat) {
    if (plan.sections.empty()) return 0.55f;
    const int si = sectionAt(plan, s.barAt(std::max(0.0, beat)));
    if (si < 0) return 0.55f;
    const auto& sec = plan.sections[(size_t) si];
    const double a = s.barStart(sec.startBar), z = s.barStart(sec.endBar);
    const float here = levelInside(plan, s, si, beat);
    // across an edge: one bar each side, two when the change is big (a long crescendo or diminuendo)
    auto width = [&] (float x, float y, int edgeBar) { return s.barLen(std::max(0, edgeBar)) * (std::abs(x - y) > 0.18f ? 2.0 : 1.0); };
    auto ease = [] (double t) { t = std::clamp(t, 0.0, 1.0); return t * t * (3 - 2 * t); };
    if (si > 0) {
        const float from = levelInside(plan, s, si - 1, a - 1e-6), to = levelInside(plan, s, si, a + 1e-6);
        const double w = std::min(width(from, to, sec.startBar), (z - a) / 2);
        if (beat < a + w) return from + (here - from) * (float) ease(0.5 + (beat - a) / (2 * w));
    }
    if (si + 1 < (int) plan.sections.size()) {
        const float from = levelInside(plan, s, si, z - 1e-6), to = levelInside(plan, s, si + 1, z + 1e-6);
        const double w = std::min(width(from, to, sec.endBar), (z - a) / 2);
        if (beat > z - w) return here + (to - here) * (float) ease(0.5 - (z - beat) / (2 * w));
    }
    return here;
}

static float dynamicsRaw0(const Doc& d, const Arrangement& A, int p, double beat, bool cc11, int skip, float* levelOut = nullptr, float* curveOut = nullptr);
// 1.2: which curve an instrument follows here: the flourish curve while it plays the flourish (a run, a sweep);
// the melody curve while it plays the tune, its second voice or a counter-line in this section; the rhythm curve
// while it plays anything else (chords, figures, bass, pads, percussion)
int curveOf(const Plan& plan, const Arrangement& A, int p, double beat, const Song& s) {
    const int bar = std::clamp(s.barAt(std::max(0.0, beat)), 0, std::max(0, s.bars - 1));
    const int si = sectionAt(plan, bar);
    if (si < 0 || si >= (int) A.cells.size() || p < 0 || p >= kParts) return 0;
    {   // a flourish note sounding (or just ending) here
        const auto& v = A.parts[(size_t) p];
        auto it = std::upper_bound(v.begin(), v.end(), beat, [] (double b, const PNote& n) { return b < n.start; });
        for (int k = 0; k < 12 && it != v.begin(); ++k) { --it; if (it->flourish && it->start + it->len + 0.25 > beat) return 2; if (it->start < beat - 4) break; }
    }
    if (si < (int) plan.sections.size()) { const int g = plan.sections[(size_t) si].cells[(size_t) p].group; if (g >= 0 && g < 4) return g; }   // 1.83: the group you chose here (its dot): its curve (0 rhythm, 1 melody, 2 flourish, 3 percussion)
    if (isDrum(p) || p == Ti) return 3;   // 1.9.6: the drums and the timpani follow the percussion curve
    const Role r = A.cells[(size_t) si][(size_t) p].role;
    if (r == Role::Melody || r == Role::SecondVoice || r == Role::Counter || r == Role::Countermelody || r == Role::Colour) return 1;
    if (r != Role::Rest) return 0;
    for (int q : flourishPartsFor(plan, si, &A.cells[(size_t) si])) if (q == p) return 2;   // only the flourish here
    return 0;
}
// your recorded wheel where it shapes this part: Mine is your wheel as played; Both is your wheel as the level,
// with Batuta's shaping (phrases, swells, accents) on top of it
static bool yourWheel(const Doc& d, const Arrangement& A, int p, double beat, float batuta, float level, float& out) {
    const int bar = std::clamp(d.song.barAt(std::max(0.0, beat)), 0, std::max(0, d.song.bars - 1));
    const int si = sectionAt(d.plan, bar);
    if (si < 0 || si >= (int) A.cells.size()) return false;
    LineDyn how = LineDyn::Batuta;
    const Line* L = wheelLine(d, p, beat, A.cells[(size_t) si][(size_t) std::clamp(p, 0, kParts - 1)].role, si, &how);
    if (L == nullptr) return false;
    const float w = wheelAt(*L, beat);
    out = how == LineDyn::Mine ? w : std::clamp(w + (batuta - level), 0.02f, 1.0f);
    return true;
}
// 1.74: where your recorded wheel stops, Batuta carries on from where your hand was instead of jumping to its own
// level: it keeps your level for a bar, then eases into its own over three more. Just before your wheel starts, it eases
// toward your first value over a beat. Returns what to add to Batuta's own dynamics at `beat` (0: nothing to carry).
static float wheelHandoff(const Doc& d, const Arrangement& A, int p, double beat) {
    const auto& s = d.song;
    auto roleAt = [&] (double b, int& si) -> Role {
        const int bar = std::clamp(s.barAt(std::max(0.0, b)), 0, std::max(0, s.bars - 1));
        si = sectionAt(d.plan, bar);
        if (si < 0 || si >= (int) A.cells.size()) return Role::Rest;
        return A.cells[(size_t) si][(size_t) std::clamp(p, 0, kParts - 1)].role;
    };
    float best = 0; double bestDist = 1e9;
    for (const auto& L : s.lines) {
        if (L.wheel.empty() || L.wheelSpans.empty()) continue;
        if (L.player >= 0 && L.player != p) continue;
        for (auto& x : L.wheelSpans) {
            const double hold = s.barLen(std::max(0, s.barAt(x.second))), fade = 3 * hold;
            if (beat >= x.second - 1e-9 && beat < x.second + hold + fade) {          // after it
                int si; const Role r = roleAt(x.second - 1e-6, si);
                LineDyn how = LineDyn::Batuta;
                if (wheelLine(d, p, x.second - 1e-6, r, si, &how) != &L) continue;   // it shaped this part as it ended
                float lv = -1; dynamicsRaw0(d, A, p, x.second - 1e-6, false, 0, &lv);
                if (lv < 0) continue;
                const float diff = wheelAt(L, x.second - 1e-6) - lv;
                const double t = beat - x.second;
                const float keep = t < hold ? 1.0f : (float) (1.0 - smoothstep(x.second + hold, x.second + hold + fade, beat));
                if (t < bestDist) { bestDist = t; best = diff * keep; }
            } else if (beat >= x.first - 1.0 && beat < x.first - 1e-9) {             // just before it
                int si; const Role r = roleAt(x.first + 1e-6, si);
                LineDyn how = LineDyn::Batuta;
                if (wheelLine(d, p, x.first + 1e-6, r, si, &how) != &L) continue;
                float lv = -1; dynamicsRaw0(d, A, p, x.first + 1e-6, false, 0, &lv);
                if (lv < 0) continue;
                const float diff = wheelAt(L, x.first + 1e-6) - lv;
                const double t = x.first - beat;
                if (t < bestDist) { bestDist = t; best = diff * (float) smoothstep(x.first - 1.0, x.first, beat); }
            }
        }
    }
    return best;
}
// a track's floor and ceiling: its whole curve fitted between them
float dynamicsRaw(const Doc& d, const Arrangement& A, int p, double beat, bool cc11, int skip, float* drawn) {
    float level = -1, curve = -1;
    float v = dynamicsRaw0(d, A, p, beat, cc11, skip, &level, &curve);
    if (curve < 0) curve = v;   // your mod wheel in the bar: all yours
    if (level >= 0) {
        float y;
        if (yourWheel(d, A, p, beat, v, level, y)) { v = y; curve = y; }   // your recorded wheel: yours
        else if (!cc11 && d.plan.carryWheel) { const float h = wheelHandoff(d, A, p, beat); if (h != 0) v = std::clamp(v + h, 0.02f, 1.0f); }   // 1.74: carry on from it
    }
    const auto& pe = d.expr.parts[(size_t) std::clamp(p, 0, kParts - 1)];
    auto fit = [&] (float x) { return pe.floor <= 0.0f && pe.ceiling >= 1.0f ? x : pe.floor + (std::max(pe.floor + 0.05f, pe.ceiling) - pe.floor) * x; };
    if (drawn) *drawn = fit(curve);
    return fit(v);
}
static float dynamicsRaw0(const Doc& d, const Arrangement& A, int p, double beat, bool cc11, int skip, float* levelOut, float* curveOut) {
    const auto& s = d.song;
    const int bar = std::clamp(s.barAt(std::max(0.0, beat)), 0, std::max(0, s.bars - 1));
    if (!cc11) {
        if (const BarEdit* e = d.plan.editAt(p, bar); e && !e->cc.empty()) {   // your mod wheel for this bar
            const double bs = s.barStart(bar), bl = std::max(0.25, s.barLen(bar));
            const float x = (float) std::clamp((beat - bs) / bl, 0.0, 1.0);
            const auto& c = e->cc;
            if (x <= c.front().first) return c.front().second;
            for (size_t i = 1; i < c.size(); ++i)
                if (x <= c[i].first) { const float t = (x - c[i - 1].first) / std::max(1e-4f, c[i].first - c[i - 1].first); return c[i - 1].second + (c[i].second - c[i - 1].second) * t; }
            return c.back().second;
        }
    }
    float base;
    {   // the curve of its job here; where its job changes (a section edge), it glides from one curve to the other over about two beats each side
        const int before = curveOf(d.plan, A, p, beat - 2.0, s), after = curveOf(d.plan, A, p, beat + 2.0, s);
        if (before == after && curveOf(d.plan, A, p, beat, s) == before) base = d.expr.at(p, beat, before);
        else {
            int w[4] = {0, 0, 0, 0}; for (int k = -8; k <= 8; ++k) ++w[curveOf(d.plan, A, p, beat + k * 0.25, s)];
            base = 0; for (int c = 0; c < 4; ++c) if (w[c]) base += d.expr.at(p, beat, c) * (float) w[c] / 17.0f;
        }
    }
    if (curveOut) *curveOut = base;   // 1.22: your drawing, before Batuta's own level, phrase and shapes
    // each section's level follows its idea (quiet ideas softer, big ones louder), and the levels
    // flow into each other across the section edges; a track with its own drawn curve keeps it
    if (d.expr.parts[(size_t) p].own.empty()) base = std::clamp(base + (sectionLevel(d.plan, s, beat) - 0.55f) * 0.8f, 0.04f, 1.0f);
    if (levelOut) *levelOut = base;   // the level, before the phrase and the shapes (your wheel can take its place)
    // the phrase: the line leans toward its highest note and relaxes after it
    float depth = d.plan.shapes.depth;   // 1.9.5: the Depth knob on the bars you picked
    for (auto& a : d.expr.adjusts) if (a.depth >= 0 && beat >= a.from - 1e-9 && beat < a.to - 1e-9 && (a.part < 0 || a.part == p)) depth = a.depth;
    if (d.plan.phrases && d.expr.parts[(size_t) p].own.empty() && !A.phrases.empty()) {
        auto it = std::upper_bound(A.phrases.begin(), A.phrases.end(), beat, [] (double b, const Arrangement::Phrase& ph) { return b < ph.start; });
        if (it != A.phrases.begin()) {
            const auto& ph = *(it - 1);
            if (beat < ph.end) {
                const float amt = 0.05f * std::max(0.25f, depth);
                const float v = beat <= ph.peak ? (float) (-0.6 + 1.6 * smoothstep(ph.start, ph.peak, beat))
                                                : (float) (1.0 - 1.4 * smoothstep(ph.peak, ph.end, beat));
                base = std::clamp(base + amt * v, 0.03f, 1.0f);
            }
        }
    }
    if (cc11 && d.expr.ccMode == 0) return base;   // 1.1: the shapes follow the curve's choice (CC1, CC11 or both)
    const ShapeMark* m = shapeAt(A, p, beat);
    if (m == nullptr) return base;
    const float amount = depth * 0.30f * (d.plan.shapes.mode == 2 ? 1.3f : 1.0f);
    const double len = std::max(1e-3, m->end - m->start);
    Shape k = m->kind;
    if (k == Shape::Sfz && (skip & 1)) return base;              // the library's own sforzando plays it
    if (k == Shape::FpCresc && (skip & 2)) k = Shape::Cresc;     // the library's fortepiano, then the crescendo
    return std::clamp(base + amount * shapeDelta(k, (beat - m->start) / len, len), 0.02f, 1.0f);
}

// what's sent: your drawing exactly, and Batuta's own shaping on top of it, softened (1.22)
float dynamicsAt(const Doc& d, const Arrangement& A, int p, double beat, bool cc11) {
    const auto& s = d.song;
    const int bar = std::clamp(s.barAt(std::max(0.0, beat)), 0, std::max(0, s.bars - 1));
    if (!cc11) if (const BarEdit* e = d.plan.editAt(p, bar); e && !e->cc.empty()) return dynamicsRaw(d, A, p, beat, cc11);
    {   // your recorded wheel as you played it: exact
        const int si = sectionAt(d.plan, bar);
        LineDyn how = LineDyn::Batuta;
        if (si >= 0 && si < (int) A.cells.size() && wheelLine(d, p, beat, A.cells[(size_t) si][(size_t) std::clamp(p, 0, kParts - 1)].role, si, &how) && how == LineDyn::Mine) return dynamicsRaw(d, A, p, beat, cc11);
    }
    // 1.22: your drawing exactly; Batuta's own part (each section's level, the phrase, the shapes) softened over about a
    // beat each side as before, so it glides. Before 1.22 the whole thing was softened and a pop on one note spread out
    static const float w[9] = {0.05f, 0.09f, 0.12f, 0.15f, 0.18f, 0.15f, 0.12f, 0.09f, 0.05f};
    float drawnHere = 0;
    const float rawHere = dynamicsRaw(d, A, p, beat, cc11, 0, &drawnHere);
    float sum = 0, ws = 0;
    for (int k = -4; k <= 4; ++k) {
        const double b = beat + k * 0.25;
        if (b < 0 || b > s.length()) continue;
        float dr = 0; const float r = dynamicsRaw(d, A, p, b, cc11, 0, &dr);
        sum += w[k + 4] * (r - dr); ws += w[k + 4];
    }
    return std::clamp(drawnHere + (ws > 0 ? sum / ws : rawHere - drawnHere), 0.0f, 1.0f);
}

} // namespace bt

namespace bt {
void ownShapeBars(Plan& plan, const Arrangement& A, int p, int b0, int b1, bool take) {
    if (p < 0 || p >= kParts) return;
    for (int b = std::max(0, b0); b <= b1; ++b) {
        const BarEdit* cur = plan.editAt(p, b);
        if (cur && cur->shapesMine) continue;
        BarEdit e; if (cur) e = *cur; else { e.part = p; e.bar = b; }
        e.shapesMine = true;
        plan.setEdit(e);
    }
    (void) A; (void) take;
}
static int barOf(const Song& s, double beat) { return std::clamp(s.barAt(std::max(0.0, beat) + 1e-6), 0, std::max(0, s.bars - 1)); }
int takeShape(Plan& plan, const Arrangement& A, const Song& s, int p, const ShapeMark& m) {
    if (m.src >= 0 && m.src < (int) plan.userShapes.size()) return m.src;
    const int b0 = barOf(s, m.start), b1 = barOf(s, m.end - 1e-3);
    if (m.mine) {   // 1.39: a bar's own shape (picked for the whole bar): it becomes one of your shapes, so you can move it
        UserShape u; u.part = p; u.start = m.start; u.end = m.end; u.kind = m.kind;
        plan.userShapes.push_back(u);
        for (int b = b0; b <= b1; ++b) {
            BarEdit e; if (const BarEdit* cur = plan.editAt(p, b)) e = *cur; else { e.part = p; e.bar = b; }
            e.shape = Shape::Auto; e.shapesMine = true; plan.setEdit(e);
        }
        return (int) plan.userShapes.size() - 1;
    }
    // copy Batuta's shapes in those bars, then own the bars
    int found = -1;
    for (auto& x : A.shapes[(size_t) std::clamp(p, 0, kParts - 1)]) {
        if (x.mine) continue;
        const int xb = barOf(s, x.start);
        if (xb < b0 || xb > b1) continue;
        UserShape u; u.part = p; u.start = x.start; u.end = x.end; u.kind = x.kind;
        plan.userShapes.push_back(u);
        if (std::abs(x.start - m.start) < 1e-6 && x.kind == m.kind) found = (int) plan.userShapes.size() - 1;
    }
    ownShapeBars(plan, A, p, b0, b1, false);
    return found;
}
void addShape(Plan& plan, const Arrangement& A, const Song& s, int p, double a, double z, Shape k) {
    if (z <= a) z = a + 0.5;
    const int b0 = barOf(s, a), b1 = barOf(s, z - 1e-3);
    // Batuta's shapes in those bars become yours first; then the new one replaces what it covers
    for (auto& x : A.shapes[(size_t) std::clamp(p, 0, kParts - 1)]) {
        if (x.mine) continue;
        const int xb = barOf(s, x.start);
        if (xb < b0 || xb > b1) continue;
        if (x.start < z - 1e-6 && x.end > a + 1e-6) continue;   // under the new one: gone
        UserShape u; u.part = p; u.start = x.start; u.end = x.end; u.kind = x.kind; plan.userShapes.push_back(u);
    }
    auto& v = plan.userShapes;
    v.erase(std::remove_if(v.begin(), v.end(), [&] (const UserShape& u) { return u.part == p && u.start < z - 1e-6 && u.end > a + 1e-6; }), v.end());
    UserShape u; u.part = p; u.start = a; u.end = z; u.kind = k; v.push_back(u);
    ownShapeBars(plan, A, p, b0, b1, false);
}
void moveShape(Plan& plan, const Song& s, int i, double a, double z) {
    if (i < 0 || i >= (int) plan.userShapes.size()) return;
    auto& u = plan.userShapes[(size_t) i];
    // 1.53: pushed past the song's end it stops there, keeping its length (it shrank to nothing and vanished)
    const double len = std::max(0.25, z - a);
    if (z > s.length()) { z = s.length(); a = std::max(0.0, z - len); }
    a = std::max(0.0, a); z = std::min(s.length(), std::max(a + 0.25, z));
    u.start = a; u.end = z;
    if (u.part < 0) return;   // 1.9.4: a shape for everyone: no bars to own
    for (int b = barOf(s, a); b <= barOf(s, z - 1e-3); ++b) {   // where it lands is yours too
        const BarEdit* cur = plan.editAt(u.part, b);
        if (cur && cur->shapesMine) continue;
        BarEdit e; if (cur) e = *cur; else { e.part = u.part; e.bar = b; }
        e.shapesMine = true; plan.setEdit(e);
    }
}
void eraseShape(Plan& plan, int i) { if (i >= 0 && i < (int) plan.userShapes.size()) plan.userShapes.erase(plan.userShapes.begin() + i); }
void shapesToBatuta(Plan& plan, int p, int b0, int b1, const Song& s) {
    auto& v = plan.userShapes;
    v.erase(std::remove_if(v.begin(), v.end(), [&] (const UserShape& u) { const int b = barOf(s, u.start); return (p < 0 || u.part == p) && b >= b0 && b <= b1; }), v.end());
    for (auto& e : plan.edits) if ((p < 0 || e.part == p) && e.bar >= b0 && e.bar <= b1) e.shapesMine = false;

    plan.edits.erase(std::remove_if(plan.edits.begin(), plan.edits.end(), [] (const BarEdit& e) { return e.empty(); }), plan.edits.end());
}
}
