// 1.16: the launch checks. Every idea, every combination of ideas in a section, every instrument's choices, the
// percussion, the outputs' own keys, One finger takes, the score: thousands of combinations, each checked.
#include "core/Music.h"
#include <cstdio>
#include <cmath>
#include <map>
#include <set>
#include <random>
#include <string>
#include <functional>
#include <array>
#include <algorithm>
using namespace bt;

static int failures = 0, checks = 0;
static void check(bool ok, const std::string& w) { ++checks; if (!ok) { ++failures; if (failures < 60) std::printf("FAIL  %s\n", w.c_str()); } }
static void summary(const char* what, int before, int n) { std::printf("%-70s %6d checks  %s\n", what, n, failures == before ? "ok" : "FAILED"); }

// every note in an arrangement: in its instrument's range, inside the song, sensible length and velocity
static bool sane(const Doc& d, const Arrangement& A, std::string* why = nullptr) {
    const double end = d.song.length() + 8;
    for (int p = 0; p < kParts; ++p) for (auto& n : A.parts[(size_t) p]) {
        const auto& pd = part(p);
        const bool drumOk = isDrum(p);
        if (!std::isfinite(n.start) || !std::isfinite(n.len) || n.start < -1e-6 || n.start > end || n.len <= 0 || n.len > 64 || n.vel < 1 || n.vel > 127 || n.pitch < 0 || n.pitch > 127
            || (!drumOk && (n.pitch < pd.low || n.pitch > pd.high))) {
            if (why) *why = std::string(pd.name) + " note " + std::to_string(n.pitch) + " at " + std::to_string(n.start) + " len " + std::to_string(n.len) + " vel " + std::to_string(n.vel);
            return false;
        }
    }
    const auto& cat = percCatalog();
    for (size_t k = 0; k < A.perc.size() && k < cat.size(); ++k) for (auto& n : A.perc[k])
        if (!std::isfinite(n.start) || n.start < -1e-6 || n.start > end || n.len <= 0 || n.vel < 1 || n.vel > 127 || n.pitch < 0 || n.pitch > 127 || (cat[k].tuned && (n.pitch < cat[k].low || n.pitch > cat[k].high))) {
            if (why) *why = std::string(cat[k].name) + " note " + std::to_string(n.pitch);
            return false;
        }
    return true;
}
struct Sig { std::array<long, kParts> n {}, sum {}; bool operator==(const Sig& o) const { return n == o.n && sum == o.sum; } };
static Sig sig(const Arrangement& A) { Sig s; for (int p = 0; p < kParts; ++p) for (auto& x : A.parts[(size_t) p]) { s.n[(size_t) p]++; s.sum[(size_t) p] += x.pitch * 7 + (long) std::lround(x.start * 96); } return s; }

int main() {
    std::mt19937 rng(20261112);
    const auto& ideas = builtInIdeas();
    Plan base; const int N = ideaCount(base);
    std::vector<int> byKind[4];
    for (int i = 0; i < N; ++i) byKind[ideaKind(ideaAt(base, i))].push_back(i);
    std::printf("%d ideas: %zu full ensembles, %zu rhythms, %zu leads, %zu percussion\n\n", N, byKind[0].size(), byKind[1].size(), byKind[2].size(), byKind[3].size());
    auto pickOf = [&] (int kind) { const auto& v = byKind[kind]; return v[std::uniform_int_distribution<size_t>(0, v.size() - 1)(rng)]; };

    // ---- 1. changing ideas in a section: rhythm replaces rhythm, lead lead, percussion percussion, a full ensemble everything
    {
        const int before = failures, c0 = checks;
        for (int round = 0; round < 2000; ++round) {
            Section s; s.startBar = 0; s.endBar = 8;
            // a starting point: an ensemble, a rhythm, a rhythm with a lead and/or percussion, a lead alone, percussion alone
            const int start = round % 7;
            const int F0 = pickOf(0), R0 = pickOf(1), L0 = pickOf(2), P0 = pickOf(3);
            switch (start) {
                case 0: s.idea = F0; break;
                case 1: s.idea = R0; break;
                case 2: s.idea = R0; s.lead = L0; break;
                case 3: s.idea = R0; s.perc = P0; break;
                case 4: s.idea = R0; s.lead = L0; s.perc = P0; break;
                case 5: s.idea = L0; break;
                case 6: s.idea = P0; break;
            }
            s.cells[(size_t) Vc].octave = 1; s.cells[(size_t) V1].figure = Figure::Pulse; s.cells[(size_t) V1].players = 2; s.var[(size_t) Va] = 4;
            for (int kind = 0; kind < 4; ++kind) {
                const int X = pickOf(kind);
                Section t = s; chooseIdea(base, t, X);
                const int oldLead = start == 5 ? L0 : (start == 2 || start == 4) ? L0 : -1, oldPerc = start == 6 ? P0 : (start == 3 || start == 4) ? P0 : -1;
                const int oldRhythm = start == 1 || start == 2 || start == 3 || start == 4 ? R0 : start == 0 ? F0 : -1;
                std::string tag = "start " + std::to_string(start) + " + kind " + std::to_string(kind);
                if (kind == 0) check(t.idea == X && t.lead == -1 && t.perc == -1, tag + ": a full ensemble replaces everything");
                if (kind == 1) check(t.idea == X && t.lead == oldLead && t.perc == oldPerc, tag + ": a rhythm replaces the rhythm, the lead and percussion stay");
                if (kind == 2) {
                    if (start == 5) check(t.idea == X && t.lead == -1, tag + ": a lead replaces the lead playing alone");
                    else check(t.lead == X && t.idea == s.idea && t.perc == s.perc, tag + ": a lead replaces the lead, the rhythm stays");
                }
                if (kind == 3) {
                    if (start == 6) check(t.idea == X && t.perc == -1, tag + ": percussion replaces the percussion playing alone");
                    else check(t.perc == X && t.idea == s.idea && t.lead == s.lead, tag + ": percussion replaces the percussion, the rest stays");
                }
                (void) oldRhythm;
                if (X != s.idea && X != s.lead && X != s.perc) check(t.cells[(size_t) Vc].octave == 0 && t.cells[(size_t) V1].figure == Figure::Auto && t.var[(size_t) Va] == 0 && t.cells[(size_t) V1].players == 2, tag + ": changes for the old idea are let go, who plays stays");
                // and it plays exactly as a fresh section with those ideas would
                if (round % 4 == 0 && X != s.idea && X != s.lead && X != s.perc) {   // (picking the same idea again keeps your changes)
                    Doc a = demoDoc(0); a.plan.sections.resize(1); a.plan.sections[0] = t; a.plan.sections[0].startBar = 0; a.plan.sections[0].endBar = 8; a.plan.barIdea.clear(); a.plan.edits.clear();
                    Doc b = a; Section f; f.startBar = 0; f.endBar = 8; f.idea = t.idea; f.lead = t.lead; f.perc = t.perc; f.cells = {}; for (int p = 0; p < kParts; ++p) f.cells[(size_t) p].players = t.cells[(size_t) p].players; b.plan.sections[0] = f;
                    check(sig(arrange(a.song, a.plan)) == sig(arrange(b.song, b.plan)), tag + ": plays as the new idea, nothing left over from the old one");
                }
            }
        }
        summary("1. changing ideas: every kind over every kind (2000 rounds)", before, checks - c0);
    }
    // ---- 2. every idea, on its own, over a real song: notes sane; a full ensemble plays the instruments it names
    {
        const int before = failures, c0 = checks;
        Doc d = demoDoc(0);
        d.plan.sections.resize(std::min<size_t>(d.plan.sections.size(), 3)); d.song.bars = d.plan.sections.back().endBar; analyse(d.song);
        for (int i = 0; i < N; ++i) {
            Doc x = d; for (auto& s : x.plan.sections) { s.idea = i; s.lead = -1; s.perc = -1; }
            x.plan.barIdea.clear();
            const auto A = arrangeDoc(x);
            std::string why; check(sane(x, A, &why), "idea " + ideaAt(base, i).name + ": " + why);
            if (ideaKind(ideaAt(base, i)) == 0) {
                std::set<int> named; for (auto& l : ideaAt(base, i).layers) for (int p : l.parts) named.insert(p);
                int silent = 0; std::string who;
                for (int p : named) if (A.parts[(size_t) p].empty() && x.plan.partOn[(size_t) p]) { ++silent; who += std::string(" ") + part(p).name; }
                check(silent == 0, "full ensemble " + ideaAt(base, i).name + ": silent:" + who);
            }
        }
        summary("2. every idea arranged over a song (notes in range, nobody it names silent)", before, checks - c0);
    }
    // ---- 3. live: every idea, both keyboard modes, many chords: pitches in range, never more than 12
    {
        const int before = failures, c0 = checks;
        Doc d = demoDoc(9);
        const std::vector<std::vector<int>> chords = {{48, 52, 55}, {50, 53, 57, 72}, {43, 55, 59, 62, 74}, {36, 48, 55, 64, 67, 76}, {57}, {60, 64, 67, 71, 74, 77, 81}};
        for (int i = 0; i < N; i += 1) {
            Plan pl = d.plan; pl.sections.resize(1); pl.sections[0].idea = i; pl.sections[0].lead = -1; pl.sections[0].perc = -1;
            for (int target : {0, 2}) for (size_t c = (size_t) (i % 2); c < chords.size(); c += 2) for (int p = 0; p < kParts; ++p) {
                const auto r = liveRecipe(d.song, pl, 0, p, chords[c], 96, 0.7f, target);
                if (!r.playing) continue;
                bool ok = r.pitches.size() <= 12 && r.velocity >= 1 && r.velocity <= 127;
                if (!isDrum(p)) for (int q : r.pitches) ok &= q >= part(p).low && q <= part(p).high;
                check(ok, "live " + ideaAt(base, i).name + " " + part(p).name);
            }
        }
        summary("3. live: every idea x both keyboard modes x chords x 24 instruments", before, checks - c0);
    }
    // ---- 4. the player's card: random choices on random instruments (role, figure, how fast, octave, level, articulation, double)
    {
        const int before = failures, c0 = checks;
        Doc d = demoDoc(0);
        for (int round = 0; round < 600; ++round) {
            Doc x = d;
            for (int k = 0; k < 6; ++k) {
                auto& sec = x.plan.sections[std::uniform_int_distribution<size_t>(0, x.plan.sections.size() - 1)(rng)];
                const int p = std::uniform_int_distribution<int>(0, kParts - 1)(rng);
                auto& c = sec.cells[(size_t) p];
                c.role = (Role) std::uniform_int_distribution<int>(-1, (int) Role::Count - 1)(rng);
                c.figure = (Figure) std::uniform_int_distribution<int>(-1, (int) Figure::Count - 1)(rng);
                c.rate = (Rate) std::uniform_int_distribution<int>(-1, (int) Rate::Count - 1)(rng);
                c.octave = std::uniform_int_distribution<int>(-2, 2)(rng);
                c.level = std::uniform_int_distribution<int>(-1, 4)(rng);
                c.art = (Art) std::uniform_int_distribution<int>(-1, (int) Art::Count - 1)(rng);
                c.dbl = std::uniform_int_distribution<int>(0, 3)(rng);
                sec.var[(size_t) p] = std::uniform_int_distribution<int>(0, kVariations)(rng);
            }
            const auto A = arrangeDoc(x);
            std::string why; check(sane(x, A, &why), "random card choices, round " + std::to_string(round) + ": " + why);
            // and live with them
            const int si = std::uniform_int_distribution<int>(0, (int) x.plan.sections.size() - 1)(rng);
            for (int p = 0; p < kParts; ++p) { const auto r = liveRecipe(x.song, x.plan, si, p, {48, 55, 64, 72}, 90, 0.8f, 2); if (r.playing && !isDrum(p)) { bool ok = r.pitches.size() <= 12; for (int q : r.pitches) ok &= q >= part(p).low && q <= part(p).high; check(ok, "live after card choices"); } }
        }
        summary("4. the player's card: 600 rounds of random choices (written and live)", before, checks - c0);
    }
    // ---- 5. octave: up on the card is higher, written and live, for every pitched instrument
    {
        const int before = failures, c0 = checks;
        Doc d = demoDoc(0); d.plan.sections.resize(4);
        for (int p = 0; p < kParts; ++p) {
            if (isDrum(p)) continue;
            Doc a = d, b = d;
            for (auto& s : a.plan.sections) { s.cells[(size_t) p].role = Role::Harmony; s.cells[(size_t) p].figure = Figure::Sustain; }
            for (auto& s : b.plan.sections) { s.cells[(size_t) p].role = Role::Harmony; s.cells[(size_t) p].figure = Figure::Sustain; s.cells[(size_t) p].octave = 1; }
            a.plan.partOn[(size_t) p] = b.plan.partOn[(size_t) p] = true;
            auto avg = [&] (const Arrangement& A) { double t = 0; int n = 0; for (auto& x : A.parts[(size_t) p]) { t += x.pitch; ++n; } return n ? t / n : -1.0; };
            const double x0 = avg(arrangeDoc(a)), x1 = avg(arrangeDoc(b));
            check(x0 < 0 || x1 >= x0, std::string("octave up, written: ") + part(p).name);
            const auto r0 = liveRecipe(a.song, a.plan, 0, p, {48, 52, 55, 60}, 90, 0.8f, 0), r1 = liveRecipe(b.song, b.plan, 0, p, {48, 52, 55, 60}, 90, 0.8f, 0);
            if (r0.playing && r1.playing) { double s0 = 0, s1 = 0; for (int q : r0.pitches) s0 += q; for (int q : r1.pitches) s1 += q; check(s1 / r1.pitches.size() >= s0 / r0.pitches.size(), std::string("octave up, live: ") + part(p).name); }
        }
        summary("5. octave up: higher for every pitched instrument (written and live)", before, checks - c0);
    }
    // ---- 6. the percussion section: every instrument x every figure x every speed x octaves
    {
        const int before = failures, c0 = checks;
        Doc d = demoDoc(9); d.plan.sections.resize(2); d.song.bars = d.plan.sections.back().endBar; analyse(d.song);
        const auto& cat = percCatalog();
        const Figure figs[] = {Figure::Auto, Figure::Line, Figure::Sustain, Figure::Pulse, Figure::Ostinato, Figure::Hits, Figure::Tremolo, Figure::Swell, Figure::ArpUp, Figure::ArpDown, Figure::ArpUpDown, Figure::Broken, Figure::Alberti, Figure::March, Figure::Waltz};
        for (size_t k = 0; k < cat.size(); ++k) {
            if (percIsWind((int) k)) continue;
            for (Figure f : figs) for (int r = -1; r < (int) Rate::Count; r += 2) {
                Doc x = d; PercCell c; c.mode = 1; c.figure = f; c.rate = (Rate) r; c.level = 3; c.octave = (int) (k % 5) - 2;
                x.plan.sections[1].percCells[(int) k] = c;
                const auto A = arrangeDoc(x);
                std::string why; check(sane(x, A, &why), std::string(cat[k].name) + " " + figureName(f) + ": " + why);
                int inSec = 0; const double a0 = x.song.barStart(x.plan.sections[1].startBar), a1 = x.song.barStart(x.plan.sections[1].endBar);
                for (auto& n : A.perc[k]) inSec += n.start >= a0 - 1e-6 && n.start < a1 - 1e-6;
                check(inSec > 0, std::string(cat[k].name) + " plays when you choose it (" + figureName(f) + ")");
            }
        }
        summary("6. the percussion section: every instrument x figure x speed (x octave)", before, checks - c0);
    }
    // ---- 7. One finger takes are written as you heard them
    {
        const int before = failures, c0 = checks;
        Doc d = demoDoc(9);
        for (int round = 0; round < 300; ++round) {
            std::vector<SNote> t;
            const int bars = 4;
            for (int b = 0; b < bars; ++b) { SNote n; n.start = d.song.barStart(b); n.len = 1.9; n.pitch = 43 + (round + b * 5) % 20; n.vel = 90; t.push_back(n); SNote m; m.start = n.start + 1; m.len = 0.5; m.pitch = 74 + b; m.vel = 90; t.push_back(m); }
            auto take = t; oneFingerTake(d.song, take, 72, true);
            int below = 0, above = 0; for (auto& n : take) (n.pitch < 72 ? below : above)++;
            int want = 0; for (int b = 0; b < bars; ++b) want += (int) oneFingerChord(d.song, b, 43 + (round + b * 5) % 20).size();   // 1.69.2: a key outside the scale plays a 4-note passing chord
            check(below == want && above == bars, "One finger: each key becomes its chord, the tune stays (round " + std::to_string(round) + ")");
            // a chord you play yourself stays as it is
            std::vector<SNote> c2; for (int k : {48, 52, 55}) { SNote n; n.start = 0; n.len = 1; n.pitch = k; c2.push_back(n); }
            auto c3 = c2; oneFingerTake(d.song, c3, 72, true);
            check(c3.size() == 3, "One finger: a chord you play stays as it is");
        }
        summary("7. One finger: the chords Batuta plays are written in the take (300 rounds)", before, checks - c0);
    }
    // ---- 8. each output's own keys
    {
        const int before = failures, c0 = checks;
        for (int round = 0; round < 3000; ++round) {
            Output o; o.octShift = std::uniform_int_distribution<int>(-2, 2)(rng);
            const int lo = std::uniform_int_distribution<int>(0, 100)(rng), span = std::uniform_int_distribution<int>(11, 40)(rng);
            o.lowNote = lo; o.highNote = std::min(127, lo + span);
            const int n = std::uniform_int_distribution<int>(0, 127)(rng);
            const int f = o.fitNote(n);
            check(f >= 0 && f <= 127 && (o.highNote - o.lowNote < 11 || (f >= o.lowNote && f <= o.highNote)) && ((f - (n + 12 * o.octShift)) % 12 == 0 || f == 0 || f == 127), "own keys " + std::to_string(n) + " -> " + std::to_string(f));
        }
        summary("8. an output's own keys: every note inside, by octaves (3000 notes)", before, checks - c0);
    }
    // ---- 9. every demo: arranged, sane, scores for every output, MusicXML
    {
        const int before = failures, c0 = checks;
        const auto maps = presetMaps();
        for (size_t i = 0; i < demoNames().size(); ++i) {
            Doc d = demoDoc((int) i);
            const auto A = arrangeDoc(d);
            std::string why; check(sane(d, A, &why), "demo " + demoNames()[i] + ": " + why);
            int parts = 0; for (auto& v : A.parts) parts += !v.empty();
            check(parts >= 12, "demo " + demoNames()[i] + " uses the orchestra (" + std::to_string(parts) + " instruments)");
            for (int o = 0; o < outputCount(d); ++o) {
                const auto sc = scoreFor(d, A, o, maps);
                bool ok = true; double last = -1;
                for (auto& e : sc.events) { ok &= e.start >= last - 1e-9 && e.data1 <= 127 && e.data2 <= 127; last = e.start; }
                check(ok, "demo " + std::to_string(i) + " output " + std::to_string(o) + ": its track is in order and in range");
            }
            const auto xml = musicXml(d, A);
            check(xml.rfind("<?xml", 0) == 0 && xml.find("</score-partwise>") != std::string::npos && xml.size() > 1000, "demo " + demoNames()[i] + ": the MusicXML score");
        }
        summary("9. every demo: sane, every output's track, the MusicXML score", before, checks - c0);
    }
    // ---- 10. random songs: random sections and ideas (with leads and percussion), random colour and ensemble
    {
        const int before = failures, c0 = checks;
        for (int round = 0; round < 200; ++round) {
            Doc d = demoDoc(std::uniform_int_distribution<int>(0, (int) demoNames().size() - 1)(rng));
            for (auto& s : d.plan.sections) {
                const int kind = std::uniform_int_distribution<int>(0, 3)(rng);
                chooseIdea(d.plan, s, pickOf(kind == 0 ? 0 : 1));
                if (kind >= 2) chooseIdea(d.plan, s, pickOf(2));
                if (kind == 3) chooseIdea(d.plan, s, pickOf(3));
            }
            d.plan.colour = (Colour) std::uniform_int_distribution<int>(0, (int) Colour::Count - 1)(rng);
            d.plan.ensemble = std::uniform_int_distribution<int>(-1, (int) ensembles().size() - 1)(rng);
            if (d.plan.ensemble >= 0) { const auto& E = ensembles()[(size_t) d.plan.ensemble]; d.plan.partOn.fill(E.parts.empty()); for (int q : E.parts) d.plan.partOn[(size_t) q] = true; }
            const auto A = arrangeDoc(d);
            std::string why; check(sane(d, A, &why), "random song " + std::to_string(round) + ": " + why);
            for (int p = 0; p < kParts; ++p) if (!d.plan.partOn[(size_t) p]) check(A.parts[(size_t) p].empty(), std::string("an instrument switched off stays silent: ") + part(p).name);
        }
        summary("10. 200 random songs: ideas, leads, percussion, colours, ensembles", before, checks - c0);
    }

    {   // ---- 1.17: the player's card (octave, double, articulation), switched-on players, the Console, live and written
        const int before = failures, c0 = checks;
        Doc base = defaultDoc();
        for (int o = 0; o < kParts; ++o) { base.outputs[(size_t) o].part = o; base.outputs[(size_t) o].mapId = defaultMapFor(o); }
        const auto maps = presetMaps();
        const int N = ideaCount(base.plan);
        const std::vector<int> chord = {48, 55, 60, 64, 67, 76};
        int ideasDone = 0;
        for (int i = 0; i < N; i += 3) {   // a third of the ideas, every instrument in each
            Doc d = base; auto& sec = d.plan.sections[1]; sec.idea = i; sec.lead = -1; sec.perc = -1;
            const double a = d.song.barStart(sec.startBar), b = d.song.barStart(sec.endBar);
            const auto A = arrange(d.song, d.plan);
            for (int p = 0; p < kParts; ++p) {
                if (isDrum(p)) continue;
                std::vector<int> v0; for (auto& n : A.parts[(size_t) p]) if (n.start >= a && n.start < b && !n.flourish) v0.push_back(n.pitch);
                if (v0.empty()) continue;
                for (int oc : {1, -1}) {   // your octave moves the whole part (a note past the range folds back)
                    Doc e = d; e.plan.sections[1].cells[(size_t) p].octave = oc; const auto B = arrange(e.song, e.plan);
                    int moved = 0, total = 0;
                    for (auto& n : B.parts[(size_t) p]) if (n.start >= a && n.start < b && !n.flourish) { ++total; for (int q : v0) if (q + 12 * oc == n.pitch) { ++moved; break; } }
                    const auto& pd = part(p); int fits = 0; for (int q : v0) fits += q + 12 * oc >= pd.low && q + 12 * oc <= pd.high;
                    check(total > 0 && moved >= fits * 9 / 10, std::string("octave ") + (oc > 0 ? "up" : "down") + " moves " + pd.name + " in " + ideaAt(d.plan, i).name + " (" + std::to_string(moved) + " of " + std::to_string(fits) + ")");
                }
                {   // double: + the octave above where it fits; None: the line once
                    Doc e = d; e.plan.sections[1].cells[(size_t) p].dbl = 1; const auto B = arrange(e.song, e.plan);
                    int n1 = 0; for (auto& n : B.parts[(size_t) p]) if (n.start >= a && n.start < b && !n.flourish) ++n1;
                    Doc f = d; f.plan.sections[1].cells[(size_t) p].dbl = 3; const auto C = arrange(f.song, f.plan);
                    int n3 = 0; for (auto& n : C.parts[(size_t) p]) if (n.start >= a && n.start < b && !n.flourish) ++n3;
                    check(n3 >= n1, std::string("double +8va adds notes: ") + part(p).name + " in " + ideaAt(d.plan, i).name);
                }
                for (Art want : {Art::Legato, Art::Sustain}) if (artFitsPart(p, want)) {   // the articulation you chose is the one written
                    Doc e = d; e.plan.sections[1].cells[(size_t) p].art = want; const auto B = arrange(e.song, e.plan);
                    bool all = true; for (auto& n : B.parts[(size_t) p]) if (n.start >= a && n.start < b && !n.flourish && !n.fromSketch) all &= n.art == want && n.artUser;
                    check(all, std::string("your ") + artName(want) + " is written on " + part(p).name + " in " + ideaAt(d.plan, i).name);
                }
            }
            {   // live: the LIVE column plays this idea; your octave and double reach it
                Doc l = base; l.plan.live.idea = i; l.plan.live.lead = -1; l.plan.live.perc = -1;
                for (int p = 0; p < kParts; ++p) {
                    if (isDrum(p)) continue;
                    const auto r0 = liveRecipe(l.song, livePlan(l.plan, l.song), 0, p, chord, 100, 1.0f, 2);
                    if (!r0.playing) continue;
                    Doc e = l; e.plan.live.cells[(size_t) p].octave = 1; const auto r1 = liveRecipe(e.song, livePlan(e.plan, e.song), 0, p, chord, 100, 1.0f, 2);
                    const auto& pd = part(p); bool up = false; for (int q : r1.pitches) for (int z : r0.pitches) up |= q == z + 12;
                    bool room = false; for (int z : r0.pitches) room |= z + 12 <= pd.high;
                    check(!room || up || r1.pitches.empty(), std::string("live octave up: ") + pd.name + " in " + ideaAt(l.plan, i).name);
                    Doc f = l; f.plan.live.cells[(size_t) p].art = Art::Sustain; const auto r2 = liveRecipe(f.song, livePlan(f.plan, f.song), 0, p, chord, 100, 1.0f, 2);
                    if (artFitsPart(p, Art::Sustain)) check(r2.art == Art::Sustain && r2.artMine, std::string("live keeps your Sustain: ") + pd.name);
                }
                for (int p : {Fl, Ob, Hn, Tp, V1, Vc, Cb, Hp, Gl, Pn1, Bd}) {   // switched on while trying: it joins the LIVE column
                    Doc e = l; setPartOn(e.plan, e.song, p, false); setPartOn(e.plan, e.song, p, true);
                    const auto c = resolveCell(livePlan(e.plan, e.song), e.song, 0, p, e.plan.colour);
                    check(c.role != Role::Rest, std::string("switched on while trying ") + ideaAt(l.plan, i).name + ": " + part(p).name + " plays");
                    Doc f = e; setPartOn(f.plan, f.song, p, false);
                    check(resolveCell(livePlan(f.plan, f.song), f.song, 0, p, f.plan.colour).role == Role::Rest, std::string("switched off again: ") + part(p).name + " rests");
                }
            }
            ++ideasDone;
        }
        {   // the Console, live: a try-out built on a section follows that section's faders as they are now
            Doc d = base; d.plan.live = d.plan.sections[1]; d.plan.liveFrom = 1; d.plan.live.mix.clear();
            const int idea = d.plan.live.idea;
            IdeaTweak t; t.groupDb = {{-120, -120, -120, -120}}; d.plan.sections[1].mix[idea] = t;
            const Plan lp = livePlan(d.plan, d.song);
            const auto cells = sectionCells(d.song, lp, 0);
            int quiet = 0, playing = 0;
            for (int p = 0; p < kParts; ++p) if (cells[(size_t) p].role != Role::Rest) { ++playing; quiet += levelFor(lp, lp.sections[0], p, 0, false, &cells[(size_t) p]) == 0; }
            check(playing > 0 && quiet == playing, "the faders of the section a try-out is built on reach what your keys play (" + std::to_string(quiet) + " of " + std::to_string(playing) + ")");
            Doc e = base; e.plan.live.idea = 3; e.plan.liveFrom = -1; e.plan.live.mix[3] = t;   // an old copied balance doesn't hide the idea's own faders
            IdeaTweak z; e.plan.tweaks[3] = z; const Plan lp2 = livePlan(e.plan, e.song);
            check(lp2.sections[0].mix.empty(), "a try-out not built on a section uses the idea's own faders");
        }
        {   // a legato you chose joins the notes in the score (each note overlaps the next)
            Doc d = base; const int p = Cl; d.plan.sections[1].cells[(size_t) p].art = Art::Legato;
            const auto A = arrange(d.song, d.plan);
            const auto sc = scoreFor(d, A, p, maps);
            const double a = d.song.barStart(d.plan.sections[1].startBar), b = d.song.barStart(d.plan.sections[1].endBar);
            std::vector<std::pair<double, double>> ns; for (auto& e : sc.events) if (e.kind == (uint8_t) EvKind::Note && e.start >= a && e.start < b) ns.push_back({e.start, e.start + e.len});
            int joined = 0, pairs = 0;
            auto single = [&] (size_t k) { return (k == 0 || ns[k].first - ns[k - 1].first > 0.02) && (k + 1 >= ns.size() || ns[k + 1].first - ns[k].first > 0.02); };   // a line, not a chord (chords can't slur)
            for (size_t k = 1; k < ns.size(); ++k) { if (!single(k) || !single(k - 1)) continue; if (ns[k].first - ns[k - 1].second < 1.0) { ++pairs; joined += ns[k - 1].second >= ns[k].first; } }
            std::printf("      your Legato on the clarinet: %d of %d notes joined\n", joined, pairs);
            check(pairs > 0 && joined * 10 >= pairs * 9, "your Legato joins the clarinet's line (" + std::to_string(joined) + " of " + std::to_string(pairs) + ")");
        }
        std::printf("      %d ideas through the card, live and written\n", ideasDone);
        summary("11. 1.17: octave, double, articulation, switched-on players, live faders", before, checks - c0);
    }
    {   // ---- 1.17: every idea, every Console group pulled down: every track in it goes quiet
        const int before = failures, c0 = checks;
        Doc base = defaultDoc();
        for (int o = 0; o < kParts; ++o) { base.outputs[(size_t) o].part = o; base.outputs[(size_t) o].mapId = defaultMapFor(o); }
        const auto maps = presetMaps();
        for (int i = 0; i < ideaCount(base.plan); ++i) {
            Doc d = base; auto& s = d.plan.sections[1]; s.idea = i; s.lead = -1; s.perc = -1; s.flourish = -1; s.mix.clear();
            const auto A = arrange(d.song, d.plan);
            const double a = d.song.barStart(s.startBar), b = d.song.barStart(s.endBar);
            std::array<bool, 4> done {};
            for (int p = 0; p < kParts; ++p) {
                bool has = false; for (auto& n : A.parts[(size_t) p]) if (n.start >= a && n.start < b && !n.flourish) { has = true; break; }
                if (!has) continue;
                const auto& c = A.cells[1][(size_t) p];
                check(c.mixIdea == i && c.mixGroup >= 0, std::string("a playing track has a fader: ") + part(p).name + " in " + ideaAt(d.plan, i).name);
                if (c.mixGroup < 0 || done[(size_t) c.mixGroup]) continue;
                done[(size_t) c.mixGroup] = true;
                Doc e = d; IdeaTweak t; t.groupDb[(size_t) c.mixGroup] = -120; e.plan.sections[1].mix[i] = t;
                const auto B = arrange(e.song, e.plan);
                for (int q = 0; q < kParts; ++q) {
                    if (B.cells[1][(size_t) q].mixGroup != c.mixGroup) continue;
                    int lv = -1; bool loud = false;
                    for (auto& ev : scoreFor(e, B, q, maps).events) { if (ev.start >= b) break; if (ev.kind == (uint8_t) EvKind::CC && ev.data1 == 7) lv = ev.data2; if (ev.kind == (uint8_t) EvKind::Note && ev.start >= a + 0.05 && ev.start < b - 0.05 && lv != 0) loud = true; }
                    check(!loud, std::string("fader down silences ") + part(q).name + " in " + ideaAt(d.plan, i).name);
                }
            }
        }
        summary("12. 1.17: every idea, every Console group fader", before, checks - c0);
    }
    {   // ---- 1.18: white keys follow the key AND its mode: every mode, every key
        const int before = failures, c0 = checks;
        const auto& lib = orch::modeLibrary();
        for (int tonic = 0; tonic < 12; ++tonic) for (int mo = 0; mo < (int) lib.size(); ++mo) {
            Doc d = defaultDoc(); for (auto& k : d.song.keys) { k.tonic = tonic; k.mode = mo; }
            const auto sc = scaleOf(d.song, 0);
            std::set<int> reached; int last = -1; bool up = true, cTonic = true, inMode = true;
            for (int key = 48; key < 84; ++key) {
                const int out = whiteKeyNote(d.song, 0, key, 1);
                const bool black = ((1 << (key % 12)) & 0b010101001010) != 0;
                if (!black || sc.size() > 7) { up &= out >= last; last = std::max(last, out); reached.insert(out % 12); if (!black) inMode &= std::find(sc.begin(), sc.end(), out % 12) != sc.end(); }
                if (key % 12 == 0) cTonic &= out % 12 == tonic;
            }
            bool all = true; for (int pc : sc) all &= reached.count(pc) > 0;
            check(up && cTonic && inMode && all, "white keys in " + std::to_string(tonic) + " " + lib[(size_t) mo].name + ": in the mode, rising, C on its first note, every note of it reached");
        }
        summary("13. 1.18: white keys in every key and mode", before, checks - c0);
    }
    {   // ---- 1.19: a section's own colour, ensemble and knobs change that section only
        const int before = failures, c0 = checks;
        auto within = [] (const Doc& d, const Arrangement& A, int si) {   // the notes of one section, as a signature
            const double f0 = d.song.barStart(d.plan.sections[(size_t) si].startBar), f1 = d.song.barStart(d.plan.sections[(size_t) si].endBar);
            std::vector<std::array<long, 4>> v;   // in a fixed order (two notes at the same moment may swap)
            for (int p = 0; p < kParts; ++p) for (auto& x : A.parts[(size_t) p]) if (x.start >= f0 - 1e-9 && x.start < f1 - 1e-9) v.push_back({(long) std::lround(x.start * 96), (long) p, (long) x.pitch, (long) x.vel});
            std::sort(v.begin(), v.end());
            long sig = 0; for (auto& a : v) sig = sig * 31 + a[0] * 7 + a[1] * 1009 + a[2] * 13 + a[3];
            return std::make_pair((int) v.size(), sig);
        };
        int changedK = 0, triedK = 0, changedC = 0, triedC = 0;
        for (size_t i = 0; i < demoNames().size(); ++i) {
            const Doc d0 = demoDoc((int) i);
            const int ns = (int) d0.plan.sections.size();
            if (ns < 3) continue;
            const auto A0 = arrangeDoc(d0);
            for (int si = 0; si < ns; ++si) for (int kind = 0; kind < 4; ++kind) {
                Doc d = d0; auto& sc = d.plan.sections[(size_t) si];
                if (kind == 0) { sc.energySec = 1.0f; sc.densitySec = 1.0f; }
                if (kind == 1) { sc.densitySec = 0.0f; sc.regSec = 0.9f; }
                if (kind == 2) sc.colourSec = ((int) colourAt(d0.plan, si, d0.plan.colour) + 3) % (int) Colour::Count;
                int quartet = -1; for (size_t e = 0; e < ensembles().size(); ++e) if (ensembles()[e].name == std::string("String quartet")) quartet = (int) e;
                if (kind == 3) { if (quartet < 0) continue; sc.ensembleSec = quartet; sc.partOnSec.fill(false); for (int q : ensembles()[(size_t) quartet].parts) sc.partOnSec[(size_t) q] = true; }
                const auto A = arrangeDoc(d);
                const std::string tag = "demo " + demoNames()[i] + " section " + std::to_string(si) + " kind " + std::to_string(kind);
                std::string why; check(sane(d, A, &why), tag + ": " + why);
                for (int sj = 0; sj < ns; ++sj) if (std::abs(sj - si) >= 2) check(within(d, A, sj) == within(d0, A0, sj), tag + ": section " + std::to_string(sj) + " is untouched");
                const bool moved = within(d, A, si) != within(d0, A0, si);
                if (kind <= 1) { ++triedK; changedK += moved; } else if (kind == 2) { ++triedC; changedC += moved; }
                if (kind == 3) {
                    const auto& c = A.cells[(size_t) si];
                    for (int p = 0; p < kParts; ++p) if (!sc.partOnSec[(size_t) p] && !isDrum(p)) check(c[(size_t) p].role == Role::Rest, tag + ": not in this section's quartet, rests: " + part(p).name);
                    int on = 0; for (int p = 0; p < kParts; ++p) on += sc.partOnSec[(size_t) p] && c[(size_t) p].role != Role::Rest;
                    check(on > 0, tag + ": the quartet plays");
                }
            }
        }
        check(triedK > 0 && changedK * 10 >= triedK * 8, "a section's own knobs change its notes (" + std::to_string(changedK) + " of " + std::to_string(triedK) + ")");
        check(triedC > 0 && changedC * 10 >= triedC * 6, "a section's own colour changes its notes (" + std::to_string(changedC) + " of " + std::to_string(triedC) + ")");
        std::printf("    knobs changed %d of %d, colour %d of %d\n", changedK, triedK, changedC, triedC);
        summary("14. 1.19: a section's own colour, ensemble and knobs: only there", before, checks - c0);
    }
    {   // ---- 1.20: an ensemble silences everyone outside it: your lines on an instrument, your flourish (1.84.1: your bars written by hand still play: the Podium is gold)
        const int before = failures, c0 = checks;
        for (size_t dm = 0; dm < demoNames().size(); ++dm) for (size_t e = 1; e < ensembles().size(); ++e) {
            Doc d = demoDoc((int) dm);
            BarEdit be; be.part = V1; be.bar = 1; be.notes = true; be.list = {{0, 1, 76, 90}}; d.plan.edits.push_back(be);
            BarEdit bt2; bt2.part = Tp; bt2.bar = 2; bt2.notes = true; bt2.list = {{0, 2, 72, 90}}; d.plan.edits.push_back(bt2);
            Line l; l.name = "Line"; l.role = LineRole::Counter; l.player = V2; for (int b = 0; b < 4; ++b) l.notes.push_back({d.song.barStart(b), 1.0, 79, 90, 9000 + b}); d.song.lines.push_back(l);
            Line f; f.name = "Flourish"; f.role = LineRole::Flourish; for (int b = 0; b < 4; ++b) f.notes.push_back({d.song.barStart(b) + 0.5, 0.25, 84, 90, 9100 + b}); d.song.lines.push_back(f);
            applyEnsemble(d.plan, (int) e);
            const auto A = arrangeDoc(d);
            // 1.84.1: what you write on the Podium is gold: an instrument outside the song's ensemble still plays the bars you
            // wrote for it by hand (Violin I bar 2, Trumpet bar 3), and nothing else; everyone else outside it is silent
            auto onlyKept = [&] (const Arrangement& AA, int p, int bar, int pitch) {
                for (auto& n : AA.parts[(size_t) p]) if (n.start < d.song.barStart(bar) - 1e-6 || n.start >= d.song.barStart(bar + 1) - 1e-6 || n.pitch != pitch) return false;
                return true;
            };
            const std::string tagE = "demo " + std::to_string(dm) + " " + ensembles()[e].name;
            for (int p = 0; p < kParts; ++p) if (!d.plan.partOn[(size_t) p]) {
                if (p == V1) check(onlyKept(A, p, 1, 76), tagE + ": Violin I plays only your bar");
                else if (p == Tp) check(onlyKept(A, p, 2, 72), tagE + ": Trumpet plays only your bar");
                else check(A.parts[(size_t) p].empty(), tagE + ": " + part(p).name + " is silent");
            }
            {   // 1.83.6: turned off in the section itself, an instrument rests there, your bars too
                Doc d2 = d;
                for (int b : {1, 2}) { const int si = sectionAt(d2.plan, b); if (si < 0 || si >= (int) d2.plan.sections.size()) continue;
                    auto& sx = d2.plan.sections[(size_t) si]; if (!sx.orch.empty()) continue;
                    if (sx.ensembleSec == -2) { sx.ensembleSec = -1; sx.partOnSec = d2.plan.partOn; }
                    sx.partOnSec[(size_t) V1] = sx.partOnSec[(size_t) Tp] = false; }
                const auto A2 = arrangeDoc(d2);
                for (int p : {V1, Tp}) { const int b = p == V1 ? 1 : 2; const int si = sectionAt(d2.plan, b);
                    if (si < 0 || si >= (int) d2.plan.sections.size() || !d2.plan.sections[(size_t) si].orch.empty() || d2.plan.sections[(size_t) si].flourish >= 0) continue;
                    bool inBar = false; for (auto& n : A2.parts[(size_t) p]) inBar |= n.start >= d2.song.barStart(b) - 1e-6 && n.start < d2.song.barStart(b + 1) - 1e-6;
                    check(!inBar, tagE + ": " + part(p).name + " turned off in its section rests there, your bar too"); }
            }
            const Plan lp = livePlan(d.plan, d.song);
            for (int tg : {0, 1, 2}) for (int ln : {-1, (int) LineRole::Flourish, (int) LineRole::SecondVoice}) for (int p = 0; p < kParts; ++p) if (!d.plan.partOn[(size_t) p] && !isDrum(p)) {
                const auto r = liveRecipe(d.song, lp, 0, p, {48, 52, 55, 84}, 90, 1.0f, tg, ln);
                check(!r.playing, "demo " + std::to_string(dm) + " " + ensembles()[e].name + " live: " + part(p).name + " is silent");
            }
        }
        // and the Podium's LEAD: a lead playing alone is replaced, not doubled
        int replaced = 0, tried = 0;
        for (size_t dm = 0; dm < demoNames().size(); ++dm) {
            Doc d = demoDoc((int) dm);
            std::vector<int> leads; for (int i = 0; i < ideaCount(d.plan); ++i) if (ideaKind(ideaAt(d.plan, i)) == 2) leads.push_back(i);
            auto& sc = d.plan.sections[0];
            sc.idea = leads[dm % leads.size()]; sc.lead = -1; sc.perc = -1;
            const int L = leads[(dm * 7 + 3) % leads.size()]; if (L == sc.idea) continue;
            setLead(d.plan, sc, L); ++tried;
            replaced += sc.idea == L && sc.lead < 0;
        }
        check(tried > 0 && replaced == tried, "the LEAD menu replaces a lead playing alone (" + std::to_string(replaced) + " of " + std::to_string(tried) + ")");
        summary("15. 1.20: ensembles silence everyone else (lines, flourish; your bars play); LEAD replaces", before, checks - c0);
    }
    {   // ---- 1.21: moving the song to another key and mode: every demo, keys and modes, with your kept bars, your chords,
        // a One finger take and a second key
        const int before = failures, c0 = checks;
        const auto& lib = orch::modeLibrary();
        auto inKey = [] (const Song& sg, int bar, int pitch) { const auto sc = scaleOf(sg, bar); return std::find(sc.begin(), sc.end(), ((pitch % 12) + 12) % 12) != sc.end(); };
        int round = 0;
        for (size_t dm = 0; dm < demoNames().size(); ++dm) for (int k = 0; k < 24; ++k, ++round) {
            Doc d = demoDoc((int) dm);
            Song& sg = d.song;
            const int bars = sg.bars;
            const KeySpan* k0 = sg.keyAtBar(0);
            const int ft = k0 ? k0->tonic : 0, fm = k0 ? k0->mode : 0;
            const int tt = k < 12 ? (ft + k) % 12 : (ft + 1 + (round * 5) % 11) % 12;   // all twelve keys in its own mode, then
            const int tm = k < 12 ? fm : (int) ((round * 7 + k) % lib.size());        // twelve other modes
            // your things: a bar you kept on the violins, a chord you set (the III), a One finger take, a second key in the last quarter
            const auto sc1 = scaleOf(sg, 1);
            BarEdit be; be.part = V1; be.bar = 1; be.notes = true; for (int i = 0; i < (int) sc1.size() && i < 4; ++i) be.list.push_back({i * 0.5, 0.5, 72 + ((sc1[(size_t) i] - 72 % 12) + 12) % 12, 90}); d.plan.edits.push_back(be);
            const auto sc0 = scaleOf(sg, 0);
            const int deg = sc0.size() >= 7 ? 2 : 1;
            { orch::Chord ch; ch.root = sc0[(size_t) deg]; const int third = sc0[(size_t) ((deg + 2) % sc0.size())], fifth = sc0[(size_t) ((deg + 4) % sc0.size())];
              const int i3 = ((third - ch.root) % 12 + 12) % 12, i5 = ((fifth - ch.root) % 12 + 12) % 12;
              ch.type = orch::chordTypeIndex(i3 == 3 ? (i5 == 6 ? "dim" : "min") : (i5 == 8 ? "aug" : "maj")); if (ch.type < 0) ch.type = 0;
              sg.chordEdits[0] = ch; }
            { std::vector<SNote> take; for (int b = 0; b < std::min(4, bars); ++b) take.push_back({sg.barStart(b), sg.barLen(b) * 0.9, 48 + sc0[(size_t) (b % sc0.size())], 90, 0});
              oneFingerTake(sg, take, 128, false); Line l; l.name = "One finger"; l.role = LineRole::Harmony; l.notes = take; sg.lines.push_back(l); }
            const bool twoKeys = k % 3 == 1 && bars >= 8;
            if (twoKeys) setKey(sg, bars * 3 / 4, bars, (ft + 7) % 12, fm);
            analyse(sg);
            const Doc was = d;
            // before: which notes were in their key
            std::vector<std::vector<bool>> inBefore; for (auto& l : was.song.lines) { std::vector<bool> v; for (auto& n : l.notes) v.push_back(inKey(was.song, was.song.barAt(n.start + 1e-6), n.pitch)); inBefore.push_back(v); }
            transposeDoc(d, 0, bars, ft, fm, tt, tm);
            const std::string tag = "demo " + std::to_string(dm) + " " + keyText(ft, fm) + " -> " + keyText(tt, tm) + (twoKeys ? " (two keys)" : "");
            // the keys moved, each stretch by the same distance
            bool keysOk = true;
            for (int b = 0; b < bars; ++b) { const KeySpan* o = was.song.keyAtBar(b); const KeySpan* n = d.song.keyAtBar(b); if (!o || !n) continue; int et, em; et = ((o->tonic + keyShift(ft, tt)) % 12 + 12) % 12; em = o->mode == fm ? tm : o->mode; keysOk &= n->tonic == et && n->mode == em; }
            check(keysOk, tag + ": every bar's key moved the same distance");
            // notes of the key stay notes of the key
            int stayed = 0, total = 0;
            for (size_t li = 0; li < d.song.lines.size() && li < inBefore.size(); ++li) for (size_t i = 0; i < d.song.lines[li].notes.size() && i < inBefore[li].size(); ++i) {
                if (!inBefore[li][i]) continue; ++total; const auto& n = d.song.lines[li].notes[i]; stayed += inKey(d.song, d.song.barAt(n.start + 1e-6), n.pitch);
            }
            check(stayed == total, tag + ": notes of the key stay in the key (" + std::to_string(stayed) + " of " + std::to_string(total) + ")");
            // the same mode: every note moves by the same distance (within its stretch)
            if (tm == fm) {
                bool same = true; const int sh = keyShift(ft, tt);
                for (size_t li = 0; li < d.song.lines.size(); ++li) for (size_t i = 0; i < d.song.lines[li].notes.size(); ++i) { const int a0 = was.song.lines[li].notes[i].pitch, a1 = d.song.lines[li].notes[i].pitch; if (a0 + sh >= 0 && a0 + sh <= 127) same &= a1 == a0 + sh; }
                check(same, tag + ": the same mode: every note moves by the same distance");
                Doc back = d; transposeDoc(back, 0, bars, tt, tm, ft, fm);
                bool round = true; for (size_t li = 0; li < back.song.lines.size(); ++li) for (size_t i = 0; i < back.song.lines[li].notes.size(); ++i) round &= back.song.lines[li].notes[i].pitch == was.song.lines[li].notes[i].pitch;
                for (size_t ei = 0; ei < back.plan.edits.size(); ++ei) for (size_t i = 0; i < back.plan.edits[ei].list.size(); ++i) round &= back.plan.edits[ei].list[i].pitch == was.plan.edits[ei].list[i].pitch;
                check(round, tag + ": there and back gives every note back");
            }
            // your kept bar moved into the new key, in the violin's range
            { const BarEdit* e = nullptr; for (auto& x : d.plan.edits) if (x.part == V1 && x.bar == 1) e = &x;
              bool ok = e != nullptr; if (e) for (auto& n : e->list) ok &= inKey(d.song, 1, n.pitch) && n.pitch >= part(V1).low && n.pitch <= part(V1).high;
              bool moved = false; if (e) for (size_t i = 0; i < e->list.size(); ++i) moved |= e->list[i].pitch != be.list[i].pitch;
              check(ok && (moved || tt == ft), tag + ": your kept bar moves into the new key"); }
            // your chord: its tones in the new key, on the same degree
            { auto it = d.song.chordEdits.find(0); bool ok = it != d.song.chordEdits.end();
              if (ok) { const auto nsc = scaleOf(d.song, 0); for (int pc : orch::chordPcs(it->second)) ok &= std::find(nsc.begin(), nsc.end(), pc) != nsc.end();
                        if (lib[(size_t) tm].steps.size() == lib[(size_t) fm].steps.size() && nsc.size() > (size_t) deg) ok &= it->second.root == nsc[(size_t) deg]; }
              if (lib[(size_t) tm].steps.size() == lib[(size_t) fm].steps.size() && lib[(size_t) tm].steps.size() >= 7) check(ok, tag + ": your chord moves to the same degree, with the new mode's quality"); }
        }
        summary("16. 1.21: moving the song to other keys and modes (kept bars, your chords, two keys, One finger)", before, checks - c0);
    }
    {   // ---- 1.22: the Mixer and live follow the instruments you have; the Lights curve is sent as drawn
        const int before = failures, c0 = checks;
        std::mt19937 r2(22);
        int liveMoved = 0, liveTried = 0;
        for (size_t dm = 0; dm < demoNames().size(); ++dm) for (int round = 0; round < 6; ++round) {
            Doc d = demoDoc((int) dm);
            d.avail.assign((size_t) outputCount(d), 1);
            for (int k = 0; k < 4; ++k) d.avail[(size_t) std::uniform_int_distribution<int>(0, kParts - 1)(r2)] = 0;   // instruments with nothing loaded
            if (round % 2) d.plan.sections[0].cells[(size_t) Va].role = Role::Melody;
            const auto A = arrangeDoc(d);
            const Plan ep = effectivePlan(d);
            int diff = 0;
            for (size_t si = 0; si < d.plan.sections.size(); ++si) { const auto c = sectionCells(d.song, ep, (int) si); for (int p = 0; p < kParts; ++p) diff += (c[(size_t) p].role != Role::Rest) != (A.cells[si][(size_t) p].role != Role::Rest); }
            check(diff == 0, "demo " + std::to_string(dm) + ": the Mixer shows who really plays (" + std::to_string(diff) + " differ)");
            // live: the tune moves off an instrument with nothing loaded, as in the song
            for (size_t si = 0; si < d.plan.sections.size() && si < 3; ++si) {
                Plan pl = ep; pl.live = ep.sections[si]; const Plan lp = livePlan(pl, d.song);
                bool tuneOff = false; for (int p = 0; p < kParts; ++p) { const int o = outputOfPart(d, p); if (o >= 0 && !d.available(o) && sectionCells(d.song, d.plan, (int) si)[(size_t) p].role == Role::Melody) tuneOff = true; }
                if (!tuneOff) continue;
                ++liveTried;
                bool someone = false;
                for (int p = 0; p < kParts; ++p) { const int o = outputOfPart(d, p); if (o < 0 || !d.available(o)) continue; const auto r = liveRecipe(d.song, lp, 0, p, {48, 52, 55, 84}, 90, 1.0f, 2); someone |= r.playing && r.line; }
                liveMoved += someone;
            }
        }
        check(liveTried > 0 && liveMoved * 10 >= liveTried * 9, "live: the tune moves to an instrument you have (" + std::to_string(liveMoved) + " of " + std::to_string(liveTried) + ")");
        // an older song's curve (2 points a beat) keeps its shape at the new resolution
        {
            Expression e; e.pointsPerBeat = 2; e.master.resize(65); for (size_t i = 0; i < e.master.size(); ++i) e.master[i] = 0.5f + 0.4f * (float) std::sin(i * 0.7);
            const Expression old = e; e.setResolution(8);
            bool same = e.pointsPerBeat == 8 && e.master.size() == 257; for (double b = 0; b <= 32; b += 0.1) same &= std::abs(e.masterAt(b) - old.masterAt(b)) < 1e-4f;
            check(same, "an older song's curve keeps its shape at 8 points a beat");
        }
        // a pop drawn on one sixteenth note reaches Logic on that note, and comes back down by the next beat
        int pops = 0, popTried = 0;
        const auto maps = presetMaps();
        for (size_t dm = 0; dm < demoNames().size(); ++dm) {
            Doc d = demoDoc((int) dm);
            const auto A0 = arrangeDoc(d);
            int p = -1; double at = -1;
            for (int q : {V1, V2, Va, Vc, Fl, Cl, Hn}) { for (auto& n : A0.parts[(size_t) q]) if (n.start > 8 && n.len >= 0.25) { p = q; at = n.start; break; } if (p >= 0) break; }
            const int o = p >= 0 ? outputOfPart(d, p) : -1;
            if (o < 0) continue;
            auto& pe = d.expr.parts[(size_t) p];
            pe.own.assign(d.expr.master.size(), 0.3f);
            const size_t idx = (size_t) std::lround(at * d.expr.pointsPerBeat);
            if (idx >= pe.own.size()) continue;
            const auto Af = arrangeDoc(d);
            const auto flat = scoreFor(d, Af, o, maps);   // the same song without the pop
            pe.own[idx] = 0.95f;   // one point: a sixteenth note's pop
            const auto A = arrangeDoc(d);
            const auto sc = scoreFor(d, A, o, maps);
            auto ccAt = [&] (const auto& x, double b) { int v = -1; for (auto& e : x.events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 1 && e.start <= b + 1e-6) v = e.data2; return v; };
            int peak = -1; for (auto& e : sc.events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 1 && std::abs(e.start - at) <= 0.07) peak = std::max(peak, (int) e.data2);
            const int base = ccAt(flat, at), after = ccAt(sc, at + 0.5), afterFlat = ccAt(flat, at + 0.5), beforeP = ccAt(sc, at - 0.5), beforeFlat = ccAt(flat, at - 0.5);
            ++popTried;
            const bool ok = peak >= 0 && base >= 0 && after >= 0 && peak - base >= 40 && std::abs(after - afterFlat) <= 3 && std::abs(beforeP - beforeFlat) <= 3;
            pops += ok;
            if (!ok && popTried - pops < 4) std::printf("    pop in demo %zu on %s at beat %.2f: without %d, peak %d, half a beat later %d (without %d), before %d (without %d)\n", dm, part(p).name, at, base, peak, after, afterFlat, beforeP, beforeFlat);
        }
        check(popTried > 0 && pops == popTried, "a pop on one sixteenth reaches Logic on that note and comes back (" + std::to_string(pops) + " of " + std::to_string(popTried) + ")");
        summary("17. 1.22: Mixer and live with the instruments you have; Lights sent as drawn", before, checks - c0);
    }
    std::printf("\n%d checks, %d failed: %s\n", checks, failures, failures == 0 ? "LAUNCH CHECKS PASSED" : "LAUNCH CHECKS FAILED");
    return failures ? 1 : 0;
}
