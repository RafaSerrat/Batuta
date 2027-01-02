#include <random>
#include <tuple>
// Checks for Batuta's music engine: reading files, keys and chords, sections,
// the arrangement, automatic articulations, key switches. Run by build_mac.sh.
#include "core/ArpPattern.h"
#include "core/Music.h"
#include <cmath>
#include <functional>
#include <cstdio>
#include <map>
#include <set>
using namespace bt;
static int failures = 0;
// the checks were written with output n playing part n (1.2's new songs order the outputs like the Logic template)
static bt::Doc byPart(bt::Doc d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } return d; }
static void check(bool ok, const std::string& w) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", w.c_str()); if (!ok) ++failures; }
static void checks1727() {
    using namespace bt;
    auto ideaNamedT = [] (const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
            {   // 1.72.7: "the violins answer in the gaps" (Horn anthem): with your tune they answer; with only chords they rest
                const int ha = ideaNamedT("Horn anthem");
                Doc hd = defaultDoc(); for (auto& sct : hd.plan.sections) { sct.idea = ha; sct.lead = -1; sct.perc = -1; }
                auto v1 = [&] (const Doc& x) { const auto A = arrange(x.song, x.plan); return (int) A.parts[(size_t) V1].size(); };
                const int withTune = v1(hd);
                Doc nt = hd; for (auto& l : nt.song.lines) if (l.role != LineRole::Harmony && l.role != LineRole::Bass) l.notes.clear();   // only chords and bass, as you recorded
                const int noTune = v1(nt);
                check(ha >= 0 && withTune > 0 && noTune == 0, "answers in the gaps: with a tune Violin I answers (" + std::to_string(withTune) + " notes), with only chords it rests (" + std::to_string(noTune) + ")");
            }
}
static void checks173() {
    using namespace bt;
    // a four-part chorale, as a pianist plays it: the tune on top, two inner notes, the bass (D major, 4 bars)
    auto chorale = [] () {
        Doc d = emptyDoc("New", 100, 4, 4, 8);
        const int sop[] = {78, 81, 79, 78, 76, 74, 73, 74}, alt[] = {74, 74, 74, 74, 73, 71, 69, 69}, ten[] = {69, 69, 71, 69, 67, 66, 64, 66}, bas[] = {50, 54, 55, 50, 54, 57, 52, 50};
        for (int i = 0; i < 8; ++i) {
            const double t = i * 2.0;
            d.song.lines[0].notes.push_back({t, 1.9, sop[i], 90, d.song.nextId++});
            d.song.lines[1].notes.push_back({t, 1.9, alt[i], 80, d.song.nextId++});
            d.song.lines[1].notes.push_back({t, 1.9, ten[i], 80, d.song.nextId++});
            d.song.lines[2].notes.push_back({t, 1.9, bas[i], 85, d.song.nextId++});
        }
        analyse(d.song); addNewSection(d, 4, 0); addNewSection(d, 4, 0);
        return d;
    };
    {
        Doc d = chorale();
        const auto v = findVoices(d.song, 0, 4);
        bool topOk = v.voices == 4 && v.notes[0].size() == 8 && v.notes[3].size() == 8;
        if (topOk) for (int i = 0; i < 8; ++i) topOk = topOk && v.notes[0][(size_t) i].pitch == d.song.lines[0].notes[(size_t) i].pitch && v.notes[3][(size_t) i].pitch == d.song.lines[2].notes[(size_t) i].pitch;
        bool inner = topOk; if (inner) for (int i = 0; i < 8; ++i) inner = inner && v.notes[1][(size_t) i].pitch > v.notes[2][(size_t) i].pitch;
        check(topOk && inner && v.roles[0] == LineRole::Melody && v.roles[3] == LineRole::Bass, "1.73 keep my voices: a 4-part chorale reads as 4 voices, the tune on top, the bass at the bottom, the inner ones in order");
        const auto ps = voicePlayers(v, 0);
        check(ps == std::vector<int> {V1, V2, Va, Vc}, "1.73 strings for 4 voices: violins I and II, violas, cellos");
        std::vector<std::vector<int>> pl; for (int p : ps) pl.push_back({p});
        size_t before = 0; for (auto& l : d.song.lines) before += l.notes.size();
        const auto chordsBefore = d.song.chords.size();
        int moved = 0;
        const int made = keepMyVoices(d, 0, 4, 0, pl, true, &moved);
        size_t after = 0; for (auto& l : d.song.lines) after += l.notes.size();
        const auto A = arrangeDoc(d);
        std::vector<int> v1; for (auto& n : A.parts[V1]) if (n.start < 16 - 1e-6) v1.push_back(n.pitch);
        std::vector<int> want; for (auto& n : v.notes[0]) want.push_back(n.pitch);
        std::vector<int> vc; for (auto& n : A.parts[Vc]) if (n.start < 16 - 1e-6) vc.push_back(n.pitch);
        check(made == 4 && after == before && d.song.chords.size() == chordsBefore && v1 == want && vc.size() == 8,
              "1.73 keep my voices: 4 lines, no note lost, the chords unchanged, Violin I plays the tune exactly, the cellos the bass (" + std::to_string(v1.size()) + " / " + std::to_string(vc.size()) + " notes)");
        // the bars after stay yours, in the old lines
        bool rest = false; for (auto& n : d.song.lines[0].notes) rest = rest || n.start >= 16 - 1e-6;
        check(!rest && d.song.lines[0].notes.empty(), "1.73 keep my voices: only the bars you picked (this chorale had none after)");
    }
    {   // more voices than instruments: inner voices share (divisi); woodwinds pick by register
        Doc d = chorale();
        const auto v = findVoices(d.song, 0, 4, 6);
        const auto ps = voicePlayers(v, 2);   // brass: 4 instruments, 6 voices
        check(ps.size() == 6 && ps.front() == Tp && ps.back() == Tu, "1.73 six voices on four brass: the trumpet on top, the tuba at the bottom, the inner voices share");
        std::vector<std::vector<int>> pl; for (int p : ps) pl.push_back({p});
        const int made = keepMyVoices(d, 0, 4, 6, pl, false);
        // 1.80: the others rest (they stay switched on in the Mixer: a run can use them), so count what plays
        const int si = sectionAt(d.plan, 0); auto A = arrangeDoc(d);
        int on = 0; for (int p = 0; p < kParts; ++p) { bool pl2 = false; for (auto& n : A.parts[(size_t) p]) pl2 = pl2 || (n.start >= d.song.barStart(d.plan.sections[(size_t) si].startBar) - 1e-6 && n.start < d.song.barStart(d.plan.sections[(size_t) si].endBar) - 1e-6); on += pl2 ? 1 : 0; }
        check(made >= 3 && made <= 4 && d.plan.sections[(size_t) si].ensembleSec == -1 && on <= 4, "1.73 keep my voices, the idea off: only your voices' instruments play there (" + std::to_string(made) + " lines, " + std::to_string(on) + " play)");
    }
    {   // the flute doubling the top voice
        Doc d = chorale();
        const auto v = findVoices(d.song, 0, 4);
        auto ps = voicePlayers(v, 3);
        std::vector<std::vector<int>> pl; for (int p : ps) pl.push_back({p}); pl[0].push_back(Fl);
        keepMyVoices(d, 0, 4, 0, pl, true);
        const auto A = arrangeDoc(d);
        std::vector<int> fl; for (auto& n : A.parts[Fl]) if (n.start < 16 - 1e-6) fl.push_back(n.pitch % 12);
        std::vector<int> want; for (auto& n : v.notes[0]) want.push_back(n.pitch % 12);
        check(fl == want, "1.73 strings + flute on top: the flute doubles the tune");
    }
    {   // my palette: saved from one section, used on another (and in another song)
        Doc d = chorale();
        auto ideaNamed = [] (const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
        const int ha = ideaNamed("Horn anthem");
        d.plan.sections[0].idea = ha; d.plan.sections[0].cells[(size_t) Hn].octave = 1; d.plan.sections[0].colourSec = (int) Colour::Epic; d.plan.sections[0].speed = 1;
        const auto e = paletteFrom(d, 0, "Anthem up an octave");
        const int n = usePalette(d, 4, 8, e);
        const auto& s1 = d.plan.sections[(size_t) sectionAt(d.plan, 4)];
        check(n == 1 && s1.idea == ha && s1.cells[(size_t) Hn].octave == 1 && s1.colourSec == (int) Colour::Epic && s1.speed == 1 && s1.startBar == 4 && s1.endBar == 8,
              "1.73 my palette: the idea, an instrument's octave, the colour and the speed come along, the bars stay");
        Doc other = emptyDoc("Other", 120, 4, 4, 8); addNewSection(other, 8, 0);
        Idea mine = ideaAt(d.plan, ha); mine.name = "My own anthem"; mine.mine = true; d.plan.mine.push_back(mine);
        d.plan.sections[0].idea = (int) builtInIdeas().size() + (int) d.plan.mine.size() - 1;
        const auto e2 = paletteFrom(d, 0, "Mine");
        const size_t mineBefore = other.plan.mine.size();
        usePalette(other, 2, 4, e2);
        const int si2 = sectionAt(other.plan, 2);
        check(other.plan.mine.size() == mineBefore + 1 && ideaAt(other.plan, other.plan.sections[(size_t) si2].idea).name == "My own anthem" && other.plan.sections.size() == 3,
              "1.73 my palette in another song: your own idea comes with it, and only bars 3-4 change (split off)");
        check(!paletteSummary(e).empty(), "1.73 my palette: a summary to show");
    }
    {   // the runs: into section 2, following the chords, landing on the new chord
        Doc d = chorale();
        d.plan.sections[1].transIn = (int) Transition::StringRun;
        auto A = arrangeDoc(d);
        const double ns = d.song.barStart(4);
        std::vector<PNote> run; for (auto& n : A.parts[V1]) if (n.start >= ns - 1.0 - 1e-6 && n.start < ns - 1e-6) run.push_back(n);
        bool up = run.size() >= 6; for (size_t i = 1; i < run.size(); ++i) up = up && run[i].pitch > run[i - 1].pitch;
        const auto sc = scaleOf(d.song, 3);
        bool inKey = up; for (auto& n : run) { const int pc = n.pitch % 12; inKey = inKey && std::find(sc.begin(), sc.end(), pc) != sc.end(); }
        check(up && inKey, "1.73 string run: Violin I rushes up into the downbeat, in the key (" + std::to_string(run.size()) + " notes)");
        d.plan.sections[1].runScale = 2;   // whole tone
        A = arrangeDoc(d);
        run.clear(); for (auto& n : A.parts[V1]) if (n.start >= ns - 1.0 - 1e-6 && n.start < ns - 1e-6) run.push_back(n);
        bool whole = run.size() >= 6; for (size_t i = 1; i < run.size(); ++i) whole = whole && run[i].pitch - run[i - 1].pitch == 2;
        check(whole, "1.73 the run's notes: whole tone steps when you choose Whole tone");
        for (int k : {(int) Transition::HarpGliss, (int) Transition::BrassRip, (int) Transition::FallingRun}) {
            Doc x = chorale(); x.plan.sections[1].transIn = k;
            const auto B = arrangeDoc(x);
            int got = 0; for (auto& f : B.fills) if (f.bar == 3) ++got;
            check(got > 0, std::string("1.73 ") + transitionName((Transition) k) + ": it plays into the section");
        }
    }
}

// 1.74 Find the rhythm: played phrases (timing spread, early playing, drift), mixed 8ths, 16ths, triplets
static void checks174() {
    struct Pat { std::vector<double> p; int fam; };
    const std::vector<Pat> pats = {
        {{0},0},{{0,0.5},1},{{0,0.25,0.5,0.75},1},{{0,0.5,0.75},1},{{0,0.25,0.5},1},{{0,0.75},1},{{0.5},1},{{0.25,0.5,0.75},1},
        {{0,1.0/3,2.0/3},2},{{0,2.0/3},2},{{1.0/3,2.0/3},2},{{0,1.0/6,2.0/6,3.0/6,4.0/6,5.0/6},2},{{0,1.0/3,0.5,2.0/3,5.0/6},2},
        {{0,0.125,0.25,0.375,0.5,0.625,0.75,0.875},1},{{},0}};
    auto run = [&] (double jit, double early, int trials, double& acc, double& plain, double& leg) {
        std::mt19937 rng(7); int ok = 0, tot = 0, okN = 0, okE = 0, totE = 0;
        for (int t = 0; t < trials; ++t) {
            bt::Song s; s.bpm = 80 + rng() % 70; s.bars = 4; const double ps = s.bpm / 60;
            std::normal_distribution<double> J(0, jit * ps);
            std::vector<double> truth, tend, st, en;
            int fam = (int) (rng() % 2) + 1; double drift = 0; const double dv = std::normal_distribution<double>(0, 0.004 * ps)(rng);
            for (int b = 0; b < 16; ++b) {
                if (rng() % 10 < 2) fam = 3 - fam;
                if (b % 2 == 0 && rng() % 12 == 0 && b < 15) { for (int k = 0; k < 3; ++k) { truth.push_back(b + k * 2.0 / 3); tend.push_back(b + (k + 1) * 2.0 / 3); } ++b; continue; }
                std::vector<int> c; std::vector<double> wt;
                for (int i = 0; i < (int) pats.size(); ++i) if (pats[(size_t) i].fam == fam || pats[(size_t) i].fam == 0) { c.push_back(i); wt.push_back(pats[(size_t) i].p.size() >= 6 ? 0.25 : 1.0); }
                std::discrete_distribution<int> pick(wt.begin(), wt.end());
                const auto& P = pats[(size_t) c[(size_t) pick(rng)]];
                for (size_t k = 0; k < P.p.size(); ++k) { const double tp = b + P.p[k], nx = k + 1 < P.p.size() ? b + P.p[k + 1] : b + 1.0; truth.push_back(tp); tend.push_back(rng() % 2 ? nx : tp + (nx - tp) / 2); }
            }
            for (size_t i = 0; i < truth.size(); ++i) { drift += dv * 0.1; st.push_back(std::max(0.0, truth[i] - early * ps + drift + J(rng))); en.push_back(tend[i] - early * ps + drift + J(rng)); }
            const auto R = bt::findRhythm(s, st, en, true);
            for (size_t i = 0; i < truth.size(); ++i) {
                ++tot; if (std::abs(R.starts[i] - truth[i]) < 1e-4) ++ok;
                if (std::abs(std::round(st[i] * 4) / 4 - truth[i]) < 1e-4) ++okN;
                if (i + 1 < truth.size() && truth[i + 1] > truth[i] + 1e-6) {
                    ++totE; const bool lg = std::abs(tend[i] - truth[i + 1]) < 1e-6, gl = std::abs(R.ends[i] - R.starts[i + 1]) < 1e-6;
                    if (lg == gl) ++okE;
                }
            }
        }
        acc = 100.0 * ok / tot; plain = 100.0 * okN / tot; leg = 100.0 * okE / std::max(1, totE);
    };
    double a, p, l;
    run(0.0, 0.0, 150, a, p, l);  check(a > 99.5 && l > 99.0, "1.74 Find the rhythm, played exactly: " + std::to_string(a) + "% of starts, " + std::to_string(l) + "% legato/detached kept");
    run(0.010, 0.03, 300, a, p, l); check(a > 99.0, "1.74 Find the rhythm, 10 ms spread, 30 ms early: " + std::to_string(a) + "% (a plain 1/16 quantize: " + std::to_string(p) + "%)");
    run(0.015, 0.03, 300, a, p, l); check(a > 97.0, "1.74 Find the rhythm, 15 ms spread, 30 ms early: " + std::to_string(a) + "%");
    check(l > 90.0, "1.74 lengths: legato and detached kept with 15 ms spread: " + std::to_string(l) + "%");
    {   // a phrase that mixes: two 16th beats, then a triplet beat, then 8ths, played 40 ms early at 100 bpm
        bt::Song s; s.bpm = 100; s.bars = 2; const double e = 0.040 * 100 / 60;
        std::vector<double> truth = {0, 0.25, 0.5, 0.75, 1, 1.25, 1.5, 1.75, 2, 2 + 1.0/3, 2 + 2.0/3, 3, 3.5, 4};
        std::vector<double> st; for (double x : truth) st.push_back(std::max(0.0, x - e));
        const auto R = bt::findRhythm(s, st, {}, true);
        bool all = true; for (size_t i = 0; i < truth.size(); ++i) all = all && std::abs(R.starts[i] - truth[i]) < 1e-6;
        check(all, "1.74 16ths, then 8th triplets, then 8ths, in one phrase: all on the beat they belong to");
        check(std::abs(R.early - 0.040) < 0.012, "1.74 it finds you played about 40 ms early: " + std::to_string((int) std::lround(R.early * 1000)) + " ms");
        bool trip = false; for (auto& pk : R.picks) if (pk.used && pk.points == 3 && pk.from <= 2 + 1e-6 && pk.to >= 3 - 1e-6) trip = true;
        check(trip, "1.74 it says beat 3 is 8th triplets");
    }
    {   // a quarter-note triplet over two beats, and chords: notes within 30 ms start together
        bt::Song s; s.bpm = 90; s.bars = 1;
        std::vector<double> st = {0.004, -0.0 + 0.012, 2.0 / 3 + 0.01, 4.0 / 3 - 0.012, 2.0, 2.006, 3.0};
        const auto R = bt::findRhythm(s, st, {}, true);
        check(std::abs(R.starts[0] - R.starts[1]) < 1e-9 && std::abs(R.starts[4] - R.starts[5]) < 1e-9, "1.74 a chord stays one chord");
        check(std::abs(R.starts[2] - 2.0 / 3) < 1e-6 && std::abs(R.starts[3] - 4.0 / 3) < 1e-6, "1.74 a quarter-note triplet over two beats is found");
    }
    {   // 1.84.6: a rolled chord (your report of 20 Dec 19:23): six notes over 165 ms, a note every 35 ms, all held: one chord, on the beat
        bt::Song s; s.bpm = 120; s.bars = 4;
        std::vector<double> st = {1.5, 3.561, 3.633, 3.705, 3.797, 3.866, 3.889}, en = {3.4, 7.3, 7.3, 7.3, 7.3, 7.3, 7.3};
        const auto R = bt::findRhythm(s, st, en, true);
        bool one = true; for (size_t i = 1; i < st.size(); ++i) one = one && std::abs(R.starts[i] - 4.0) < 1e-6;
        check(one, "1.84.6 a rolled chord is one chord, on the beat its last note lands (" + std::to_string(R.starts[1]) + ".." + std::to_string(R.starts[6]) + ")");
        // a quick tune, legato, isn't a chord
        std::vector<double> st2 = {0, 0.25, 0.5, 0.75, 1}, en2 = {0.25, 0.5, 0.75, 1, 2};
        const auto R2 = bt::findRhythm(s, st2, en2, true);
        bool apart = true; for (size_t i = 0; i < st2.size(); ++i) apart = apart && std::abs(R2.starts[i] - st2[i]) < 1e-6;
        check(apart, "1.84.6 a quick legato tune stays notes, not a chord");
    }
    {   // 6/8: its 8ths are the plain grid
        bt::Song s; s.bpm = 120; s.num = 6; s.den = 8; s.bars = 2;
        std::vector<double> st; for (int k = 0; k < 6; ++k) st.push_back(k * 0.5 + (k % 2 ? 0.02 : -0.015));
        const auto R = bt::findRhythm(s, st, {}, true);
        bool ok = true; for (int k = 0; k < 6; ++k) ok = ok && std::abs(R.starts[(size_t) k] - k * 0.5) < 1e-6;
        check(ok, "1.74 6/8: six 8ths land on the 8ths");
    }
    {   // carry on from your mod wheel: where it stops, Batuta keeps your level for a bar, then eases into its own
        bt::Doc d = demoDoc(9);
        bt::Line L; L.name = "Cello as is"; L.role = bt::LineRole::Melody; L.player = bt::Vc; L.notes.push_back({4.0, 24.0, 48, 90});
        d.song.lines.push_back(L); const int li = (int) d.song.lines.size() - 1;
        bt::recordWheel(d, {li}, {{4.0, 0.95f}}, 4.0, 8.0);
        auto A = arrangeDoc(d);
        bt::Doc d0 = d; d0.plan.carryWheel = false;
        const float in = bt::dynamicsRaw(d, A, bt::Vc, 7.9, false);
        const float c = bt::dynamicsRaw(d, A, bt::Vc, 8.5, false), n0 = bt::dynamicsRaw(d0, A, bt::Vc, 8.5, false);
        const double later = 8.0 + 4 * d.song.barLen(2) + 1;
        const float cl = bt::dynamicsRaw(d, A, bt::Vc, later, false), nl = bt::dynamicsRaw(d0, A, bt::Vc, later, false);
        const float v = bt::dynamicsRaw(d, A, bt::V1, 8.5, false), v0 = bt::dynamicsRaw(d0, A, bt::V1, 8.5, false);
        std::printf("    your wheel %.3f; just after: %.3f carried (%.3f without); 4 bars later %.3f (%.3f)\n", in, c, n0, cl, nl);
        check(std::abs(c - in) < std::abs(n0 - in) && std::abs(c - in) < 0.08f, "1.74 where your mod wheel stops, the cello carries on from your level instead of jumping");
        check(std::abs(cl - nl) < 1e-4f, "1.74 four bars later it is Batuta's own dynamics again");
        check(std::abs(v - v0) < 1e-4f, "1.74 the violins (not on your wheel) don't change");
    }
    {   // the score: a part played by hand is written as the rhythm you meant
        bt::Song s; s.bpm = 100; s.bars = 1;
        std::vector<bt::PNote> ps; const double tr[] = {0, 1.0/3, 2.0/3, 1, 1.5, 2, 3};
        for (double x : tr) { bt::PNote n; n.start = std::max(0.0, x - 0.03); n.len = 0.3; n.pitch = 72; ps.push_back(n); }
        const auto ev = bt::notation(s, ps, 0, 1);
        int trips = 0; for (auto& e : ev) if (e.triplet && !e.pitches.empty()) ++trips;
        check(trips == 3, "1.74 the score writes the played triplet as a triplet (" + std::to_string(trips) + " triplet notes)");
    }
}


// 1.74.1: articulations by phrase
static void checks174arts() {
    using namespace bt;
    Song s; s.bpm = 120; s.bars = 8; Plan pl;
    CellInfo mel; mel.role = Role::Melody; mel.figure = Figure::Sustain;
    CellInfo har; har.role = Role::Harmony; har.figure = Figure::Sustain;
    auto mk = [] (std::vector<std::array<double, 3>> x, int vel = 100) { std::vector<PNote> v; for (auto& a : x) { PNote n; n.start = a[0]; n.len = a[1]; n.pitch = (int) a[2]; n.vel = vel; v.push_back(n); } return v; };
    auto arts = [] (const std::vector<PNote>& v) { std::string r; for (auto& n : v) { r += artName(n.art); r += ' '; } return r; };
    auto all = [] (const std::vector<PNote>& v, Art a) { for (auto& n : v) if (n.art != a) return false; return true; };
    {   // a sung line with quick connected pickups and triplets: one slur, even though some notes are short and loud
        auto v = mk({{0, 1.5, 74}, {1.5, 0.5, 76}, {2, 1.0 / 3, 78}, {2 + 1.0 / 3, 1.0 / 3, 79}, {2 + 2.0 / 3, 1.0 / 3, 81}, {3, 2, 83}, {5, 1, 81}, {6, 2, 79}}, 118);
        chooseArticulations(v, V1, s.bpm, &mel, s, pl);
        check(all(v, Art::Legato), "1.74.1 a sung line (pickups and triplets connected, played loud) is one legato slur: " + arts(v));
        auto h = v; chooseArticulations(h, Hn, s.bpm, &mel, s, pl);
        check(all(h, Art::Legato), "1.74.1 the same line on the horn: legato, no marcato: " + arts(h));
    }
    {   // detached 8ths at 120: staccato, one bowing throughout; 16ths at 120: spiccato
        std::vector<std::array<double, 3>> e; for (int i = 0; i < 8; ++i) e.push_back({i * 0.5, 0.25, (double) (72 + (i % 4))});
        auto v = mk(e); chooseArticulations(v, V1, s.bpm, &mel, s, pl);
        check(all(v, Art::Staccato), "1.74.1 detached 8ths: staccato throughout: " + arts(v));
        std::vector<std::array<double, 3>> q; for (int i = 0; i < 12; ++i) q.push_back({i * 0.25, 0.12, (double) (72 + (i % 3))});
        auto w = mk(q); chooseArticulations(w, V1, s.bpm, &mel, s, pl);
        check(all(w, Art::Spiccato), "1.74.1 detached 16ths: spiccato throughout: " + arts(w));
    }
    {   // a sung phrase, a breath, then a detached phrase: each keeps its own
        auto v = mk({{0, 1, 74}, {1, 1, 76}, {2, 2, 78}, {4.5, 0.25, 79}, {5, 0.25, 78}, {5.5, 0.25, 76}, {6, 0.25, 74}});
        chooseArticulations(v, V1, s.bpm, &mel, s, pl);
        bool ok = v[0].art == Art::Legato && v[1].art == Art::Legato && v[2].art == Art::Legato && v[3].art == Art::Staccato && v[6].art == Art::Staccato;
        check(ok, "1.74.1 a sung phrase then a detached one: legato, then staccato: " + arts(v));
    }
    {   // chords held: sustain (a legato patch plays one note at a time)
        auto v = mk({{0, 2, 60}, {0, 2, 64}, {0, 2, 67}, {2, 2, 62}, {2, 2, 65}, {2, 2, 69}});
        chooseArticulations(v, Va, s.bpm, &har, s, pl);
        check(all(v, Art::Sustain), "1.74.1 held chords: sustain: " + arts(v));
    }
    {   // a long note off the beat among short ones: accented; a clearly louder short note on the beat: accented
        auto v = mk({{0, 0.25, 72}, {0.5, 0.25, 74}, {1, 0.25, 72}, {1.5, 1.0, 76}, {2.5, 0.25, 74}, {3, 0.25, 72}, {3.5, 0.25, 71}});
        chooseArticulations(v, V1, s.bpm, &mel, s, pl);
        check(v[3].art == Art::Marcato && v[0].art == Art::Staccato, "1.74.1 a syncopated long note among short ones: marcato: " + arts(v));
        auto w = mk({{0, 0.25, 72}, {0.5, 0.25, 74}, {1, 0.25, 76}, {1.5, 0.25, 74}, {2, 0.25, 79}, {2.5, 0.25, 74}});
        w[4].vel = 125; chooseArticulations(w, V1, s.bpm, &mel, s, pl);
        check(w[4].art == Art::Marcato && w[3].art == Art::Staccato, "1.74.1 a louder note on the beat in a detached phrase: marcato, the rest staccato: " + arts(w));
    }
    {   // a fast stepwise run played connected inside a detached passage: slurred
        auto v = mk({{0, 0.25, 72}, {0.5, 0.25, 74}, {1, 0.125, 72}, {1.125, 0.125, 74}, {1.25, 0.125, 76}, {1.375, 0.125, 77}, {1.5, 0.125, 79}, {2, 0.25, 79}, {2.5, 0.25, 76}});
        chooseArticulations(v, V1, s.bpm, &mel, s, pl);
        check(v[3].art == Art::Legato && v[5].art == Art::Legato && v[0].art == Art::Staccato, "1.74.1 a connected run inside a detached phrase is slurred: " + arts(v));
    }
    {   // 1.74.1: YOUR notes (played on a legato patch): how long you held them doesn't decide; the phrase does
        auto sk = [&] (std::vector<std::array<double, 3>> x) { auto v = mk(x); for (auto& n : v) n.fromSketch = true; return v; };
        auto v = sk({{0, 2, 74}, {2, 0.15, 76}, {2.5, 0.15, 78}, {3, 0.15, 76}, {3.5, 2.5, 74}});
        chooseArticulations(v, V1, s.bpm, &mel, s, pl);
        check(all(v, Art::Legato), "1.74.1 your sung line with quick notes you let go of early (a legato patch): still one slur: " + arts(v));
        auto r = sk({{0, 1, 74}, {1, 0.4, 76}, {1.25, 0.2, 76}, {1.5, 0.2, 76}, {1.75, 0.2, 76}, {2, 2, 78}});
        chooseArticulations(r, V1, s.bpm, &mel, s, pl);
        check(r[0].art == Art::Legato && r[2].art != Art::Legato && r[3].art != Art::Legato && r[5].art == Art::Legato, "1.74.1 your quick repeated notes are played short, the line around them legato: " + arts(r));
        auto a = sk({{0, 0.25, 60}, {0.25, 0.25, 67}, {0.5, 0.25, 72}, {0.75, 0.25, 76}, {1, 0.25, 72}, {1.25, 0.25, 67}});
        chooseArticulations(a, V1, s.bpm, &mel, s, pl);
        check(a[1].art == Art::Spiccato && a[3].art == Art::Spiccato, "1.74.1 your quick leaping arpeggio is spiccato: " + arts(a));
        auto b = sk({{0, 1, 74}, {1, 1, 76}, {2, 1, 78}, {5, 0.25, 79}, {5.5, 0.25, 78}, {6, 0.25, 76}, {6.5, 0.25, 74}});
        chooseArticulations(b, V1, s.bpm, &mel, s, pl);
        check(b[0].art == Art::Legato && b[2].art == Art::Legato, "1.74.1 a real rest (2 beats) still ends your phrase: " + arts(b));
    }
    {   // a sung line Batuta wrote with three clipped quick notes: those three short, the rest legato
        auto v = mk({{0, 2, 74}, {2, 0.15, 76}, {2.5, 0.15, 78}, {3, 0.15, 76}, {3.5, 2.5, 74}});
        chooseArticulations(v, V1, s.bpm, &mel, s, pl);
        check(v[0].art == Art::Legato && v[4].art == Art::Legato && v[2].art == Art::Staccato, "1.74.1 quick notes you clipped inside a sung line are short; the line stays legato: " + arts(v));
    }
}


// 1.75 Magic piano: rhythms for your voices

static void checks180() {
    using namespace bt;
    const auto& P = rhythmPatterns();
    auto find = [&] (const std::string& nm) { for (size_t i = 0; i < P.size(); ++i) if (P[i].name == nm) return (int) i; return -1; };
    auto setup = [&] () {
        Doc d = demoDoc(9);
        for (auto& l : d.song.lines) l.notes.clear();
        int id = 1;
        for (int bar = 0; bar < 4; ++bar) for (int q : {48, 60, 64, 72}) { SNote n; n.start = bar * 4; n.len = 4; n.pitch = q; n.vel = 80; n.id = id++; d.song.lines[1].notes.push_back(n); }
        d.song.nextId = id;
        analyse(d.song); fitSections(d.plan, d.song);
        while (d.plan.sections.size() > 1) d.plan.sections.pop_back();
        d.plan.sections[0].startBar = 0; d.plan.sections[0].endBar = 4;
        return d;
    };
    auto voices3 = [&] (const Doc& d) {
        VoiceSplit v = findVoices(d.song, 0, 4, 0);
        VoiceSplit m; m.voices = 3; m.found = 3; m.notes.resize(3); m.roles = {LineRole::Melody, LineRole::Harmony, LineRole::Bass}; m.range.resize(3);
        m.notes[0] = v.notes[0]; m.notes[1] = v.notes[1]; for (auto& n : v.notes[2]) m.notes[1].push_back(n); m.notes[2] = v.notes[3];
        return m;
    };
    auto count = [] (const Arrangement& A, int p) { return (int) A.parts[(size_t) p].size(); };
    // the report: an instrument added with + on the tune and on a rhythm voice
    {
        Doc d = setup(); auto m = voices3(d);
        const int e8 = find("8ths, accent on each beat");
        orchestrateBars(d, 0, 4, m, {{Fl, Va}, {Ob, Va, Hn}, {Cb}}, {0, e8 > 0 ? e8 : 0, 0}, false);
        auto A = arrangeDoc(d);
        const auto& c = A.cells[0];
        check(c[(size_t) Fl].mixGroup == 1 && c[(size_t) Va].mixGroup == 1, "1.80 the tune's instruments are in the Mixer's tune group (the flute, and the viola added with +)");
        check(c[(size_t) Ob].mixGroup == 0 && c[(size_t) Hn].mixGroup == 0, "1.80 the rhythm voice's instruments in the rhythm group");
        check(orchShared(d.plan, d.plan.sections[0], Va) && !orchShared(d.plan, d.plan.sections[0], Ob), "1.80 the viola on the tune and on the rhythm: Batuta asks for its second track");
        check(count(A, Va) == 4, "1.80 without a second track the viola plays the tune (" + std::to_string(count(A, Va)) + ")");
        Doc dr = d; dr.plan.rhythmWins = true; auto AR = arrangeDoc(dr);
        check(count(AR, Va) > 16, "1.80 its own track plays the rhythm while the second track plays the tune (" + std::to_string(count(AR, Va)) + ")");
        int legato = 0; for (auto& n : A.parts[(size_t) Hn]) legato += n.art == Art::Legato;
        check(!A.parts[(size_t) Hn].empty() && legato == 0, "1.80 the horn's 8ths aren't legato (the idea's articulation no longer wins over your rhythm)");
        // one track (divisi) instead
        d.plan.sections[0].orchSplit[Va] = 1;
        check(!orchShared(d.plan, d.plan.sections[0], Va), "1.80 one track: no second track asked");
        A = arrangeDoc(d);
        std::set<double> starts; for (auto& n : A.parts[(size_t) Va]) starts.insert(n.start);
        check(count(A, Va) > 16 && starts.size() > 4, "1.80 one track: the viola plays both voices (divisi, " + std::to_string(count(A, Va)) + " notes)");
    }
    // the Mixer's switches stay yours; the percussion idea you pick plays on top
    {
        Doc d = setup(); auto m = voices3(d);
        int Tp = -1; { auto A0 = arrangeDoc(d); for (int p = 0; p < kParts && Tp < 0; ++p) if (p != V1 && p != Va && p != Cb && !isDrum(p) && p != Ti && !isPiano(p) && !A0.parts[(size_t) p].empty() && A0.cells[0][(size_t) p].mixGroup == 0) Tp = p; }
        check(Tp >= 0, "1.80 an instrument with a part of its own in the idea");
        if (Tp >= 0) { auto A0 = arrangeDoc(d); std::printf("      before: %s %d notes, %s\n", part(Tp).name, (int) A0.parts[(size_t) Tp].size(), roleName(A0.cells[0][(size_t) Tp].role)); }
        if (Tp < 0) return;
        orchestrateBars(d, 0, 4, m, {{V1}, {Va}, {Cb}}, {0, 0, 0}, false);
        auto A = arrangeDoc(d);
        check(count(A, Tp) == 0, "1.80 only your voices: the " + std::string(part(Tp).name) + " rests");
        d.plan.sections[0].orchOn[Tp] = 1;
        check(orchPartPlays(d.plan, d.plan.sections[0], Tp) == 1 && orchPartPlays(d.plan, d.plan.sections[0], Tp == Hn ? Tb : Hn) == 0, "1.80 the Mixer shows it on, the others off");
        A = arrangeDoc(d);
        check(count(A, Tp) > 0, "1.80 switched on in the Mixer: the " + std::string(part(Tp).name) + " plays its part with your voices (" + std::to_string(count(A, Tp)) + ")");
        d.plan.sections[0].orchOn[V1] = 0;
        A = arrangeDoc(d);
        check(count(A, V1) == 0, "1.80 a voice's instrument switched off in the Mixer is silent");
        int pi = -1; for (int i = 0; i < ideaCount(d.plan) && pi < 0; ++i) if (ideaKind(ideaAt(d.plan, i)) == 3) pi = i;
        if (pi >= 0) {
            d.plan.sections[0].perc = pi;
            A = arrangeDoc(d);
            int drums = 0; for (int p = 0; p < kParts; ++p) if (isDrum(p) || p == Ti) drums += count(A, p);
            check(drums > 0, "1.80 a percussion idea on top of your orchestration plays (" + std::to_string(drums) + " hits, " + ideaAt(d.plan, pi).name + ")");
        } else check(false, "1.80 a percussion idea to test with");
    }
    // an arpeggio on a voice of one note goes over the whole chord
    {
        Doc d = setup(); auto m = voices3(d);
        const int arp = find("Arpeggio up, 8ths");
        orchestrateBars(d, 0, 4, m, {{V1}, {Va}, {Vc}}, {0, 0, arp}, false);
        auto A = arrangeDoc(d);
        std::set<int> pcs; for (auto& n : A.parts[(size_t) Vc]) pcs.insert(n.pitch % 12);
        check(pcs.size() >= 3, "1.80 the cellos' arpeggio (their voice: one note) climbs the chord (" + std::to_string(pcs.size()) + " notes of it)");
    }
    // live: Smart, as an idea: the top key is the tune, wherever you play it
    {
        Doc d = setup(); auto m = voices3(d);
        orchestrateBars(d, 0, 4, m, {{V1}, {Hn}, {Cb}}, {0, 0, 0}, false);
        const auto cs = voiceCentres(d, 0);
        bool h1 = false, h2 = false;
        auto r1 = orchLive(d.song, d.plan, 0, V1, {65}, 90, 0, cs, h1);   // a tune note low, near the horn's voice
        auto r2 = orchLive(d.song, d.plan, 0, Hn, {65}, 90, 0, cs, h2);
        check(r1.playing && !r2.playing, "1.80 live: one key is the tune: the violins play it, not the horn (nearest before)");
        check(!r1.pitches.empty() && r1.pitches[0] >= 70, "1.80 live: in the tune's register (" + std::to_string(r1.pitches.empty() ? -1 : r1.pitches[0]) + ")");
        bool h3 = false; auto r3 = orchLive(d.song, d.plan, 0, Hn, {48, 60, 64, 72}, 90, 0, cs, h3);
        check(r3.playing, "1.80 live: the keys between the tune and the bass go to the horn's voice");
    }
}

static void checks181() {
    using namespace bt;
    // your report: a spiccato figure (D D D F# G A Bb A G...) on one chord; made an idea, it plays on every chord
    Doc d = demoDoc(9);
    for (auto& l : d.song.lines) l.notes.clear();
    std::vector<SNote> fig; int id = 1;
    const int ps[] = {62, 62, 62, 66, 67, 69, 70, 69}; const double at[] = {0, 0.5, 1, 1.5, 1.75, 2, 2.5, 3};
    for (int i = 0; i < 8; ++i) { SNote n; n.start = at[i]; n.len = 0.25; n.pitch = ps[i]; n.vel = 100; n.id = id++; fig.push_back(n); d.song.lines[0].notes.push_back(n); }
    // chords: G minor in bar 1, then C minor, D major, G minor (whole bars)
    const int roots[][3] = {{55, 58, 62}, {48, 51, 55}, {50, 54, 57}, {55, 58, 62}};
    for (int b = 0; b < 4; ++b) for (int q : roots[b]) { SNote n; n.start = b * 4; n.len = 3.98; n.pitch = q; n.vel = 70; n.id = id++; d.song.lines[1].notes.push_back(n); }
    d.song.nextId = id;
    { KeySpan k; k.startBar = 0; k.endBar = d.song.bars; k.tonic = 7; k.mode = std::max(0, orch::findMode("Minor")); k.sure = 1; k.userSet = true; d.song.keyEdits = {k}; }   // G minor
    analyse(d.song); fitSections(d.plan, d.song);
    while (d.plan.sections.size() > 1) d.plan.sections.pop_back();
    d.plan.sections[0].startBar = 0; d.plan.sections[0].endBar = 4;
    int base = 0, bars = 0; auto steps = figureFromNotes(d.song, 0, fig, base, bars);
    check(steps.size() == 8 && bars == 1 && base == 62, "1.81 your figure: 8 steps over one bar, from D (" + std::to_string(steps.size()) + ", " + std::to_string(bars) + " bar)");
    Idea idea = ideaFromFigure(d, fig, "Spiccato drive", {Va}, Art::Staccato, false);
    check(idea.layers.size() == 1 && idea.layers[0].parts == std::vector<int> {Va} && idea.layers[0].art == Art::Staccato, "1.81 the idea: your figure on the violas, staccato");
    d.plan.mine.push_back(idea);
    const int ii = (int) builtInIdeas().size() + (int) d.plan.mine.size() - 1;
    chooseIdea(d.plan, d.plan.sections[0], ii);
    auto A = arrangeDoc(d);
    std::vector<int> bar1, bar2; for (auto& n : A.parts[(size_t) Va]) { if (n.start < 4 - 1e-6) bar1.push_back(n.pitch); else if (n.start < 8 - 1e-6) bar2.push_back(n.pitch); }
    check(bar1.size() == 8 && bar2.size() == 8, "1.81 it plays your figure in every bar (" + std::to_string(bar1.size()) + ", " + std::to_string(bar2.size()) + ")");
    check(bar1 == std::vector<int>(ps, ps + 8), "1.81 on the chord you played it on: your notes exactly");
    bool cmin = true; for (int q : bar2) { const int pc = q % 12; cmin = cmin && (pc == 0 || pc == 3 || pc == 7 || pc == 2 || pc == 5 || pc == 8 || pc == 10 || pc == 6 || pc == 11); }   // C minor's tones, the key's, and a lean into a chord tone
    { std::string t; for (int q : bar2) t += std::to_string(q) + " "; std::printf("      bar 2: %s; key:", t.c_str()); for (int q : scaleOf(d.song, 1)) std::printf(" %d", q); std::printf("; chord %s\n", d.song.chordAt(4.1) ? d.song.chordAt(4.1)->name.c_str() : "-"); }
    check(bar2 != bar1 && cmin, "1.81 on C minor it moves to C minor (the same shape on the new chord)");
    int shortN = 0; for (auto& n : A.parts[(size_t) Va]) shortN += n.art == Art::Staccato || n.art == Art::Spiccato;
    check(shortN == (int) A.parts[(size_t) Va].size(), "1.81 short notes, as you played them");
    // saved and opened again
    { auto back = patternFromText(patternToText(idea.layers[0].pattern)); bool same = back.size() == 8; for (size_t i = 0; same && i < 8; ++i) same = std::abs(back[i].at - idea.layers[0].pattern[i].at) < 1e-3 && back[i].tone == idea.layers[0].pattern[i].tone && back[i].shift == idea.layers[0].pattern[i].shift; check(same, "1.81 the figure, written and read back, is the same"); }
    // live: hold C minor: the violas play the figure on it
    std::vector<int> held = {48, 51, 55};
    auto r = liveRecipe(d.song, d.plan, 0, Va, held, 90, 0, 4, -1, {});
    check(r.playing && !r.pitches.empty(), "1.81 live: hold a chord, the violas play (" + std::to_string(r.pitches.size()) + " notes)");
    bool inC = true; for (int q : r.pitches) { const int pc = q % 12; inC = inC && (pc == 0 || pc == 3 || pc == 7 || pc == 2 || pc == 5 || pc == 8 || pc == 10 || pc == 6 || pc == 11); }
    { std::string t; for (int q : r.pitches) t += std::to_string(q) + " "; std::printf("      live: %s\n", t.c_str()); }
    check(inC, "1.81 live: on the chord you hold (C minor)");
    // with the idea around it
    Idea idea2 = ideaFromFigure(d, fig, "With around", {Va}, Art::Auto, true);
    check(!idea2.layers.empty(), "1.81 with the idea around it: " + std::to_string(idea2.layers.size()) + " layers");
}

static void checks182() {
    using namespace bt;
    // the new instruments: off in every song until you switch one on; on, it plays like its family's instrument
    {
        Doc d = demoDoc(9);
        check(!d.plan.partOn[(size_t) EH] && !d.plan.partOn[(size_t) ChS] && d.plan.partOn[(size_t) Ob], "1.82 the new instruments are off until you switch them on (English horn, sopranos)");
        auto A = arrangeDoc(d);
        int any = 0; for (int p = kParts182; p < kParts; ++p) any += (int) A.parts[(size_t) p].size();
        check(any == 0, "1.82 a song plays as before: none of the new instruments plays (" + std::to_string(any) + ")");
        applyEnsemble(d.plan, 0);
        bool still = true; for (int p = kParts182; p < kParts; ++p) still = still && !d.plan.partOn[(size_t) p];
        check(still, "1.82 the full orchestra doesn't bring them either");
        d.plan.partOn[(size_t) EH] = true;
        A = arrangeDoc(d);
        int eh0 = 0; for (auto& c : A.cells) eh0 += c[(size_t) EH].role != Role::Rest;
        check(eh0 == 0, "1.82 switched on, it waits for a job (an idea plays only the instruments it names)");
        for (auto& sx : d.plan.sections) sx.cells[(size_t) EH].role = Role::Harmony;   // its card: Harmony
        A = arrangeDoc(d);
        int eh = 0; for (auto& c : A.cells) eh += c[(size_t) EH].role != Role::Rest;
        check(eh > 0 && !A.parts[(size_t) EH].empty(), "1.82 given a job on its card, the English horn plays (" + std::to_string(eh) + " sections, " + std::to_string(A.parts[(size_t) EH].size()) + " notes)");
        bool inRange = true; for (auto& n : A.parts[(size_t) EH]) inRange = inRange && n.pitch >= part(EH).low && n.pitch <= part(EH).high;
        check(inRange, "1.82 in its range (E3 to A5)");
        check(scoreFamily(EH) == 0 && scoreFamily(Cimb) == 1 && scoreFamily(ChT) == 4 && scoreFamily(SVc) == 5 && scoreFamily(Cel) == 3 && [] { int dup = 0; for (int q = 0; q < kParts; ++q) dup += partDuplicate(q) ? 1 : 0; return (int) scoreParts().size() == kParts - dup && dup == 5; }(), "1.82 every instrument has its family and its place in the score");
    }
    // Send to: the violins' notes to the horn: the same, or a harmony; follows or its own copy; or moved
    {
        Doc d = demoDoc(9);
        auto A0 = arrangeDoc(d);
        int src = -1; for (int p : {V1, Fl, Ob, Cl, V2}) if (!A0.parts[(size_t) p].empty()) { src = p; break; }
        check(src >= 0, "1.82 an instrument with notes to send");
        if (src < 0) return;
        const double t0 = d.song.barStart(0), t1 = d.song.barStart(std::min(d.song.bars, 4));
        int nSrc = 0; for (auto& n : A0.parts[(size_t) src]) nSrc += n.start >= t0 && n.start < t1;
        const int to = EH; d.plan.partOn[(size_t) to] = true;
        Plan::Send sd; sd.fromPart = src; sd.to = to; sd.t0 = t0; sd.t1 = t1; sd.kind = 0;
        d.plan.sends.push_back(sd);
        auto A = arrangeDoc(d);
        int nTo = 0; for (auto& n : A.parts[(size_t) to]) nTo += n.start >= t0 && n.start < t1;
        check(nSrc > 0 && nTo >= nSrc, "1.82 Send to: the English horn plays the " + std::string(part(src).name) + "'s notes (" + std::to_string(nTo) + " of " + std::to_string(nSrc) + ")");
        bool same = true; for (auto& n : A.parts[(size_t) to]) if (n.start >= t0 && n.start < t1) { bool f = false; for (auto& m : A0.parts[(size_t) src]) f = f || (std::abs(m.start - n.start) < 2e-3 && (m.pitch - n.pitch) % 12 == 0); same = same && f; }
        check(same, "1.82 the same line (moved by octaves into its range)");
        // a third above, in the key
        d.plan.sends.back().kind = 1; A = arrangeDoc(d);
        const auto sc = scaleOf(d.song, 0);
        bool third = true; int cnt = 0;
        for (auto& n : A.parts[(size_t) to]) if (n.start >= t0 && n.start < t1) { ++cnt; third = third && std::find(sc.begin(), sc.end(), n.pitch % 12) != sc.end(); }
        check(cnt > 0 && third, "1.82 a harmony: a third above, every note in the key");
        // it follows: the source changes (another idea), the harmony changes with it
        auto before = A.parts[(size_t) to];
        { Doc e = d; e.plan.sections[0].var[(size_t) src] = 1; for (auto& sx : e.plan.sections) sx.idea = (sx.idea + 7) % std::max(1, (int) builtInIdeas().size()); auto Ae = arrangeDoc(e);
          auto now = sendNotes(e, Ae, e.plan.sends.back()); auto was = sendNotes(d, A, d.plan.sends.back());
          check(now.size() != was.size() || (!now.empty() && now[0].pitch != was[0].pitch) || now.empty(), "1.82 follows: when the source changes, the horn changes with it"); }
        // its own copy stays
        { Doc e = d; auto& se = e.plan.sends.back(); se.notes = sendNotes(e, A, se); se.follows = false;
          for (auto& sx : e.plan.sections) sx.idea = (sx.idea + 7) % std::max(1, (int) builtInIdeas().size());
          auto Ae = arrangeDoc(e); auto now = sendNotes(e, Ae, se);
          check(now.size() == se.notes.size() && (now.empty() || now[0].pitch == se.notes[0].pitch), "1.82 its own copy: it keeps the notes as you sent them"); }
        // moved: the source stops playing them
        d.plan.sends.back().kind = 0; d.plan.sends.back().move = true; A = arrangeDoc(d);
        int left = 0; for (auto& n : A.parts[(size_t) src]) left += n.start >= t0 && n.start < t1;
        check(left == 0, "1.82 moved: the " + std::string(part(src).name) + " stops playing them (" + std::to_string(left) + " left)");
    }
    // the volume you draw (the fader, CC7): only where you draw it
    {
        Doc d = demoDoc(9);
        check(!hasVolume(d, V1) && std::abs(volumeAt(d, V1, 1.0) - 100.0f / 127.0f) < 1e-4, "1.82 no volume drawn: the fader stays at 100");
        BarEdit e; e.part = V1; e.bar = 1; e.vol = {{0.0f, 0.2f}, {1.0f, 0.9f}}; d.plan.setEdit(e);
        const double bs = d.song.barStart(1), bl = d.song.barLen(1);
        check(hasVolume(d, V1) && std::abs(volumeAt(d, V1, bs + bl * 0.5) - 0.55f) < 0.01f && std::abs(volumeAt(d, V1, d.song.barStart(3)) - 100.0f / 127.0f) < 1e-4, "1.82 a fade drawn in bar 2: half way it's half way; other bars keep 100");
    }
}
static void checks179() {
    using namespace bt;
    // the tempo helper: hits on a 96 BPM bar line
    auto g = tempoForHits({2.5, 5.0, 10.0, 12.5}, 4);
    check(!g.empty() && std::abs(g[0].bpm - 96) < 0.05 && g[0].onDown == 4, "1.79 tempo helper: 96 BPM puts all 4 hits on downbeats (" + (g.empty() ? std::string("-") : std::to_string(g[0].bpm)) + ")");
    check(g.size() >= 2 && g[0].worstMs < 5, "1.79 tempo helper: more suggestions, the worst miss in ms");
    // a hit 1 frame off still counts
    auto g2 = tempoForHits({2.5, 5.03, 7.5}, 4);
    check(!g2.empty() && g2[0].onDown == 3, "1.79 tempo helper: within a frame counts");
    // the orchestra strikes a hit
    Doc d = demoDoc(9);
    auto A0 = arrangeDoc(d);
    int p0 = -1; double held = 0;
    for (int p = 0; p < kParts && p0 < 0; ++p) { if (isDrum(p) || p == Ti) continue; for (auto& n : A0.parts[(size_t) p]) if (n.len >= 2 && n.start >= 4) { p0 = p; held = n.start + n.len / 2; break; } }
    check(p0 >= 0, "1.79 a held note to hit");
    if (p0 < 0) return;
    Song::HitPoint h; h.sec = TempoMap(d.song).seconds(held); d.song.hits.push_back(h);
    auto A = arrangeDoc(d);
    const double b = hitBeat(d.song, h.sec);
    int on = 0; for (auto& n : A.parts[(size_t) p0]) if (std::abs(n.start - b) < 0.02) ++on;
    int cy = 0; for (auto& n : A.parts[(size_t) Cy]) if (std::abs(n.start - b) < 0.02) ++cy;
    check(on >= 1, "1.79 a hit: the held note is struck again on it (" + std::string(part(p0).name) + ")");
    check(cy == 1, "1.79 a hit: the cymbal crash");
    d.song.hits[0].accent = false; A = arrangeDoc(d);
    on = 0; for (auto& n : A.parts[(size_t) p0]) if (std::abs(n.start - b) < 0.02) ++on;
    check(on == 0, "1.79 a hit with its accent off: nothing struck");
}
static void checks178() {
    using namespace bt;
    const auto& P = rhythmPatterns();
    auto find = [&] (const std::string& nm) { for (size_t i = 0; i < P.size(); ++i) if (P[i].name == nm) return (int) i; return -1; };
    Doc d = demoDoc(9);
    for (auto& l : d.song.lines) l.notes.clear();
    int id = 1;
    for (int bar = 0; bar < 4; ++bar) for (int q : {48, 64, 67, 72}) { SNote n; n.start = bar * 4; n.len = 4; n.pitch = q; n.vel = 80; n.id = id++; d.song.lines[1].notes.push_back(n); }
    d.song.nextId = id; d.song.bpm = 120;
    analyse(d.song); fitSections(d.plan, d.song);
    while (d.plan.sections.size() > 1) d.plan.sections.pop_back();
    d.plan.sections[0].startBar = 0; d.plan.sections[0].endBar = 4;
    VoiceSplit v = findVoices(d.song, 0, 4, 0);
    VoiceSplit m; m.voices = 3; m.found = 3; m.notes.resize(3); m.roles = {LineRole::Melody, LineRole::Harmony, LineRole::Bass}; m.range.resize(3);
    m.notes[0] = v.notes[0]; m.notes[1] = v.notes[1]; for (auto& n : v.notes[2]) m.notes[1].push_back(n); m.notes[2] = v.notes[3];
    const int pat = find("16ths, accent every 3rd (3+3+3+3+2+2)");
    orchestrateBars(d, 0, 4, m, {{V1}, {Va}, {Cb}}, {0, pat, 0}, false);
    const auto cen = voiceCentres(d, 0);
    check(cen.size() == 3 && cen[0] > cen[1] && cen[1] > cen[2], "1.78 live: each voice's middle (top, inner, bass)");
    bool h = false;
    // you play another chord live: A minor (A2, C4, E4, A4)
    const std::vector<int> keys = {45, 60, 64, 69};
    auto r1 = orchLive(d.song, d.plan, 0, V1, keys, 90, 0, cen, h);
    check(h && r1.playing && r1.pitches == std::vector<int>({69}) && r1.line && r1.art == Art::Legato, "1.78 live: the top key on the violins, legato (your tune)");
    auto r2 = orchLive(d.song, d.plan, 0, Va, keys, 90, 0, cen, h);
    std::string acc; for (int k = 0; k < 16; ++k) acc += ((r2.seqAcc >> k) & 1) ? '>' : '.';
    check(h && r2.playing && r2.pitches == std::vector<int>({60, 64}) && r2.seqMask.size() == 16 && std::abs(r2.seqStep - 0.25) < 1e-9 && acc == ">..>..>..>..>.>.", "1.78 live: the inner keys on the violas in your 16ths, accents every 3rd (" + acc + ")");
    check(r2.art == Art::Spiccato, "1.78 live: fast 16ths on strings: spiccato");
    auto r3 = orchLive(d.song, d.plan, 0, Cb, keys, 90, 0, cen, h);
    check(h && r3.playing && r3.pitches.size() == 1 && r3.pitches[0] % 12 == 9, "1.78 live: the bottom key on the basses");
    auto r4 = orchLive(d.song, d.plan, 0, Hn, keys, 90, 0, cen, h);
    check(h && !r4.playing, "1.78 live: the horn in no voice, the idea not around: silent");
    d.plan.sections[0].ownAround = true;
    orchLive(d.song, d.plan, 0, Hn, keys, 90, 0, cen, h);
    check(!h, "1.78 live: the idea around it: the idea answers for the horn");
    // your figure, live, on the chord you hold
    std::vector<SNote> fig; { int pp[4] = {64, 67, 72, 67}; for (int i = 0; i < 4; ++i) { SNote n; n.start = i * 0.5; n.len = 0.45; n.pitch = pp[i]; n.vel = i == 0 ? 110 : 80; n.id = 900 + i; fig.push_back(n); } }
    d.plan.sections[0].orch[1].grid = gridFromNotes(d.song, fig);
    auto r5 = orchLive(d.song, d.plan, 0, Va, keys, 90, 0, cen, h);
    std::vector<int> seqP; for (size_t k = 0; k < r5.seqMask.size(); ++k) for (int i = 0; i < 12; ++i) if ((r5.seqMask[k] >> i) & 1) seqP.push_back(r5.pitches[(size_t) i]);
    std::string sp; for (int q : seqP) sp += std::to_string(q) + " ";
    check(seqP.size() >= 4 && seqP[0] % 12 == 0 && seqP[1] % 12 == 4 && seqP[2] % 12 == 9 && seqP[3] % 12 == 4, "1.78 live: your figure follows the chord you hold: C E A E on A minor's inner voice (" + sp + ")");
}
static void checks1771() {
    using namespace bt;
    Doc d = demoDoc(9);
    for (auto& l : d.song.lines) l.notes.clear();
    int tune = -1; for (int i = 0; i < (int) d.song.lines.size(); ++i) if (d.song.lines[(size_t) i].role == LineRole::Melody) { tune = i; break; }
    check(tune >= 0, "1.77.1 the song has a tune line");
    if (tune < 0) return;
    int id = 1; const int mel[8] = {72, 74, 76, 77, 79, 77, 76, 74};
    for (int i = 0; i < 16; ++i) { SNote n; n.start = i * 1.0; n.len = 0.9; n.pitch = mel[i % 8]; n.vel = 80; n.id = id++; d.song.lines[(size_t) tune].notes.push_back(n); }
    analyse(d.song); fitSections(d.plan, d.song);
    bool any = false; for (auto& c : d.song.chords) any |= c.chord.valid();
    check(any && chordsFromTune(d.song), "1.77.1 on: Batuta finds chords for a tune alone");
    d.song.tuneChords = false; analyse(d.song);
    bool still = false; for (auto& c : d.song.chords) still |= c.chord.valid();
    check(!still && !chordsFromTune(d.song), "1.77.1 off: no chords of Batuta's under the tune");
    auto A = arrangeDoc(d);
    int notes = 0; for (int p = 0; p < kParts; ++p) notes += (int) A.parts[(size_t) p].size();
    int harm = 0; for (int p : {Tb, Vc, Cb}) for (auto& x : A.parts[(size_t) p]) if (x.start < 16) ++harm;
    check(harm == 0, "1.77.1 off: no harmony or bass of Batuta's under the tune alone (" + std::to_string(notes) + " notes in all)");
    // a chord you name stays
    if (!d.song.chords.empty()) { d.song.chordEdits[std::lround(d.song.chords[0].start * 1000)] = orch::makeChord(0, "maj"); analyse(d.song); check(d.song.chords[0].chord.valid(), "1.77.1 off: a chord you named stays"); }
}
static void checks177() {
    using namespace bt;
    const auto& P = rhythmPatterns();
    auto find = [&] (const std::string& nm) { for (size_t i = 0; i < P.size(); ++i) if (P[i].name == nm) return (int) i; return -1; };
    Doc d = demoDoc(9);
    for (auto& l : d.song.lines) l.notes.clear();
    int id = 1;
    for (int bar = 0; bar < 4; ++bar) for (int q : {48, 60, 64, 67}) { SNote n; n.start = bar * 4; n.len = 4; n.pitch = q; n.vel = 80; n.id = id++; d.song.lines[1].notes.push_back(n); }
    d.song.nextId = id; analyse(d.song);
    std::vector<SNote> held; for (int q : {60, 64, 67}) { SNote n; n.start = 0; n.len = 16; n.pitch = q; n.vel = 80; held.push_back(n); }
    int beats; double bl; gridBeats(d.song, 0, beats, bl);
    check(beats == 4 && std::abs(bl - 1) < 1e-9, "1.77 grid: 4/4 has four beats");
    // a preset as a grid, and back: the same notes
    const int pat = find("16ths, accent every 3rd (3+3+3+3+2+2)");
    RGrid g = presetToGrid(pat, beats, bl);
    std::string st; for (auto x : g.steps) st += char('0' + x);
    check(g.divs == std::vector<int>({4, 4, 4, 4}) && st == "2112112112112121", "1.77 a preset fills the grid (16ths, accents 3+3+3+3+2+2): " + st);
    g.on = true; OrchCell c; c.grid = g;
    auto a1 = renderCell(d.song, held, c, 0, 16); auto a2 = renderPattern(d.song, held, pat, 0, 16);
    check(a1.size() == a2.size() && a1.size() == 64 * 3, "1.77 the grid plays as the preset (" + std::to_string(a1.size()) + ")");
    // beats divided differently: 8ths, 8ths, a triplet, 16ths
    RGrid m = emptyGrid(4, 1, 1, 4); m.divs = {2, 2, 3, 4}; m.steps.assign((size_t) gridSteps(m), 1); m.shape.assign(m.steps.size(), {}); m.on = true; m.pick = 1;
    c.grid = m; auto r = renderCell(d.song, held, c, 0, 4);
    check(r.size() == 11 && std::abs(r[4].start - 2.0) < 1e-6 && std::abs(r[5].start - 2.0 - 1.0 / 3) < 1e-4 && r[0].pitch == 67, "1.77 mixed beats: 2+2+3+4 = 11 hits, the triplet in beat 3, top note only (" + std::to_string(r.size()) + ")");
    // three over two beats
    RGrid t = emptyGrid(4, 1, 1, 2); t.divs = {33, 0, 2, 2}; t.steps.assign((size_t) gridSteps(t), 1); t.shape.assign(t.steps.size(), {}); t.on = true; t.pick = 2;
    c.grid = t; r = renderCell(d.song, held, c, 0, 4);
    check(r.size() == 7 && std::abs(r[1].start - 2.0 / 3) < 1e-4 && std::abs(r[2].start - 4.0 / 3) < 1e-4 && r[0].pitch == 60, "1.77 quarter-note triplets: three over beats 1-2, bottom note");
    // ties: longer notes
    RGrid ti = emptyGrid(4, 1, 1, 4); ti.steps.assign(16, 0); ti.shape.assign(16, {}); ti.steps[0] = 2; ti.steps[1] = 3; ti.steps[2] = 3; ti.steps[4] = 1; ti.on = true; ti.pick = 1;
    c.grid = ti; r = renderCell(d.song, held, c, 0, 4);
    check(r.size() == 2 && r[0].len > 0.7 && r[0].len < 0.76 && r[0].vel > r[1].vel, "1.77 held steps: a dotted 8th (accented), then a 16th");
    // swing
    RGrid sw = emptyGrid(4, 1, 1, 2); sw.steps.assign(8, 1); sw.shape.assign(8, {}); sw.swing = 50; sw.on = true; sw.pick = 1;
    c.grid = sw; r = renderCell(d.song, held, c, 0, 4);
    check(r.size() == 8 && std::abs(r[1].start - 0.75) < 1e-4, "1.77 swing: the second 8th later (0.75)");
    // two bars
    RGrid two = emptyGrid(4, 1, 2, 1); two.steps.assign(8, 0); two.shape.assign(8, {}); two.steps[0] = 1; two.steps[6] = 1; two.on = true; two.pick = 1;
    c.grid = two; r = renderCell(d.song, held, c, 0, 16);
    check(r.size() == 4 && std::abs(r[1].start - 6) < 1e-6 && std::abs(r[2].start - 8) < 1e-6, "1.77 a 2-bar grid repeats every 2 bars");
    // 6/8
    { Song s68 = d.song; s68.num = 6; s68.den = 8; int b2; double l2; gridBeats(s68, 0, b2, l2); check(b2 == 2 && std::abs(l2 - 1.5) < 1e-9, "1.77 6/8: two dotted-quarter beats"); }
    // a figure you played: its rhythm, accents and shape follow the chord
    std::vector<SNote> fig; { int pp[4] = {60, 64, 67, 64}; for (int i = 0; i < 4; ++i) { SNote n; n.start = i * 0.5; n.len = 0.45; n.pitch = pp[i]; n.vel = i == 0 ? 110 : 80; n.id = 900 + i; fig.push_back(n); } }
    RGrid f = gridFromNotes(d.song, fig);
    std::string fs; for (auto x : f.steps) fs += char('0' + x);
    check(f.on && f.pick == 6 && f.divs[0] == 2 && f.steps[0] == 2 && f.steps[1] == 1 && f.shape[0] == std::vector<int>({0}) && f.shape[1] == std::vector<int>({1}) && f.shape[2] == std::vector<int>({2}) && f.shape[3] == std::vector<int>({1}),
          "1.77 your figure: 8ths, the first accented, its shape up the chord 0 1 2 1 (" + fs + ")");
    c.grid = f; r = renderCell(d.song, held, c, 0, 4);
    check(r.size() == 4 && r[0].pitch == 60 && r[1].pitch == 64 && r[2].pitch == 67 && r[3].pitch == 64, "1.77 it plays your figure on C major");
    // on another chord (A minor from A3): A C E C
    { Song s2 = d.song; for (auto& cs : s2.chords) cs.chord = orch::makeChord(9, "min"); std::vector<SNote> h2; for (int q : {57, 60, 64}) { SNote n; n.start = 0; n.len = 16; n.pitch = q; n.vel = 80; h2.push_back(n); }
      r = renderCell(s2, h2, c, 0, 4); check(r.size() == 4 && r[0].pitch == 57 && r[1].pitch == 60 && r[2].pitch == 64 && r[3].pitch == 60, "1.77 your figure follows the chord: A C E C on A minor"); }
    // colour notes: a C maj7 voicing; off: root 3rd 5th only
    { Song s3 = d.song; for (auto& cs : s3.chords) cs.chord = orch::makeChord(0, "maj7"); std::vector<SNote> h3; for (int q : {60, 64, 67, 71}) { SNote n; n.start = 0; n.len = 16; n.pitch = q; n.vel = 80; h3.push_back(n); }
      RGrid up = f; up.shape = {{0}, {1}, {2}, {3}}; c.grid = up; r = renderCell(s3, h3, c, 0, 4);
      check(r.size() == 4 && r[3].pitch == 71, "1.77 colour notes on: the 7th joins your figure (B)");
      up.colour = false; c.grid = up; r = renderCell(s3, h3, c, 0, 4);
      check(r.size() == 4 && r[3].pitch == 72, "1.77 colour notes off: root, 3rd, 5th (C above)"); }
    // in Orchestrate: a voice played by its grid
    d.song.lines[1].notes.clear(); id = 1;
    for (int bar = 0; bar < 4; ++bar) for (int q : {48, 60, 64, 67}) { SNote n; n.start = bar * 4; n.len = 4; n.pitch = q; n.vel = 80; n.id = id++; d.song.lines[1].notes.push_back(n); }
    analyse(d.song); fitSections(d.plan, d.song);
    while (d.plan.sections.size() > 1) d.plan.sections.pop_back();
    d.plan.sections[0].startBar = 0; d.plan.sections[0].endBar = 4;
    VoiceSplit v = findVoices(d.song, 0, 4, 0);
    std::vector<std::vector<int>> pl((size_t) v.voices, std::vector<int> {Vc}); pl[0] = {V1};
    std::vector<int> pts((size_t) v.voices, 0); std::vector<RGrid> grs((size_t) v.voices);
    grs[0] = sw;   // the top voice in swung 8ths
    orchestrateBars(d, 0, 4, v, pl, pts, false, &grs);
    auto A = arrangeDoc(d);
    int nv = 0; for (auto& x : A.parts[(size_t) V1]) if (x.start < 16) ++nv;
    check(nv == 32, "1.77 Orchestrate plays a voice's grid: swung 8ths on the violins (" + std::to_string(nv) + ")");
}
static void checks176() {
    using namespace bt;
    const auto& P = rhythmPatterns();
    auto find = [&] (const std::string& nm) { for (size_t i = 0; i < P.size(); ++i) if (P[i].name == nm) return (int) i; return -1; };
    Doc d = demoDoc(9);
    for (auto& l : d.song.lines) l.notes.clear();
    int id = 1;
    for (int bar = 0; bar < 4; ++bar) for (int q : {48, 60, 64, 67}) { SNote n; n.start = bar * 4; n.len = 4; n.pitch = q; n.vel = 80; n.id = id++; d.song.lines[1].notes.push_back(n); }
    d.song.nextId = id;
    analyse(d.song); fitSections(d.plan, d.song);
    while (d.plan.sections.size() > 1) d.plan.sections.pop_back();
    d.plan.sections[0].startBar = 0; d.plan.sections[0].endBar = 2;
    { Section b = d.plan.sections[0]; b.name = "B"; b.startBar = 2; b.endBar = 4; d.plan.sections.push_back(b); }
    auto sketchCount = [&] { size_t c = 0; for (auto& l : d.song.lines) c += l.notes.size(); return c; };
    const size_t before = sketchCount();
    VoiceSplit v = findVoices(d.song, 0, 4, 0);
    VoiceSplit m; m.voices = 3; m.found = 3; m.notes.resize(3); m.roles = {LineRole::Melody, LineRole::Harmony, LineRole::Bass}; m.range.resize(3);
    m.notes[0] = v.notes[0]; m.notes[1] = v.notes[1]; for (auto& n : v.notes[2]) m.notes[1].push_back(n); m.notes[2] = v.notes[3];
    const int pat = find("16ths, accent every 3rd (3+3+3+3+2+2)");
    const int chosen = orchestrateBars(d, 0, 4, m, {{V1}, {Va}, {Cb}}, {0, pat, 0}, false);
    check(chosen == 3 && d.plan.orchVoices == 3 && d.plan.sections[0].orch.size() == 3 && d.plan.sections[1].orch.size() == 3, "1.76 Orchestrate: three voices, each section says who plays them");
    check(sketchCount() == before, "1.76 your sketch stays exactly as you played it (" + std::to_string(sketchCount()) + " notes)");
    auto A = arrangeDoc(d);
    auto count = [&] (int p, double a, double b) { int c = 0; for (auto& x : A.parts[(size_t) p]) if (x.start >= a - 1e-6 && x.start < b - 1e-6) ++c; return c; };
    check(count(V1, 0, 16) == 4 && count(Va, 0, 16) == 128 && count(Cb, 0, 16) == 4, "1.76 it plays: violins the tune, violas the inner notes in 16ths, basses the bass (" + std::to_string(count(V1, 0, 16)) + ", " + std::to_string(count(Va, 0, 16)) + ", " + std::to_string(count(Cb, 0, 16)) + ")");
    check(count(Hn, 0, 16) == 0 && count(Fl, 0, 16) == 0, "1.76 the idea doesn't play around them (off)");
    { std::map<int,int> arts; for (auto& x : A.parts[(size_t) Va]) arts[(int) x.art]++; std::string t; for (auto& [k, c] : arts) t += std::string(artName((Art) k)) + "x" + std::to_string(c) + " "; std::printf("ARTS176 Va: %s\n", t.c_str()); }
    // section B: the tune goes to the horn
    d.plan.sections[1].orch[0].players = {Hn};
    A = arrangeDoc(d);
    check(count(V1, 0, 8) == 2 && count(V1, 8, 16) == 0 && count(Hn, 8, 16) == 2, "1.76 change it any time: in B the horn takes the tune (" + std::to_string(count(Hn, 8, 16)) + ")");
    // the inner voice as you played in B
    d.plan.sections[1].orch[1].pattern = 0;
    A = arrangeDoc(d);
    check(count(Va, 8, 16) == 4 && count(Va, 0, 8) == 64, "1.76 in B the violas hold the inner notes as played; A keeps its 16ths");
    // a note you add later joins the voice nearest to it
    { SNote n; n.start = 2; n.len = 1; n.pitch = 62; n.vel = 80; n.id = d.song.nextId++; d.song.lines[1].notes.push_back(n); }
    A = arrangeDoc(d);
    check(count(Va, 0, 8) == 64 + 4, "1.76 a note you add later plays with the voice nearest to it (the violas, 4 more 16ths)");
    // a section back to its idea
    unorchestrate(d.plan.sections[1]);
    A = arrangeDoc(d);
    check(count(Hn, 8, 16) == 0 && d.plan.sections[1].orch.empty(), "1.76 B back to its idea");
    check(ideaLabel(d.plan, d.plan.sections[0]) == "Your orchestration", "1.76 Ideas names section A Your orchestration (alone)");
}
static void checks1751() {
    using namespace bt;
    Plan pl; Section a; a.name = "A"; a.startBar = 0; a.endBar = 8; a.idea = 0; pl.sections.push_back(a);
    const std::string idea = ideaAt(pl, 0).name;
    check(ideaLabel(pl, pl.sections[0]) == idea, "1.75.1 a section names its idea");
    pl.sections[0].ownName = "Your orchestration"; pl.sections[0].ownAround = true;
    check(ideaLabel(pl, pl.sections[0]) == "Your orchestration (" + idea + " around it)", "1.75.1 after Magic piano: Your orchestration, the idea around it");
    pl.sections[0].ownName = "Storm"; pl.sections[0].ownAround = false;
    check(ideaLabel(pl, pl.sections[0]) == "Storm", "1.75.1 your name for it, alone");
}
static void checks175() {
    using namespace bt;
    const auto& P = rhythmPatterns();
    auto find = [&] (const std::string& nm) { for (size_t i = 0; i < P.size(); ++i) if (P[i].name == nm) return (int) i; return -1; };
    check(P.size() >= 40, "1.75 the rhythm library has " + std::to_string(P.size()) + " patterns");
    std::set<std::string> groups; for (auto& p : P) groups.insert(p.group);
    check(groups.size() >= 9, "1.75 in " + std::to_string(groups.size()) + " groups");
    Song s; s.bpm = 120; s.bars = 4;
    std::vector<SNote> chord; for (int q : {60, 64, 67}) { SNote n; n.start = 0; n.len = 8; n.pitch = q; n.vel = 80; chord.push_back(n); }
    {   // 16ths, accent every 3rd (3+3+3+3+2+2): 16 per bar per note, accents on 16ths 1, 4, 7, 10, 13, 15
        const int k = find("16ths, accent every 3rd (3+3+3+3+2+2)");
        auto r = renderPattern(s, chord, k, 0, 8);
        int top = 0; std::vector<int> acc;
        for (auto& n : r) if (n.pitch == 67) { if (n.vel > 85) acc.push_back((int) std::lround(n.start * 4)); ++top; }
        check(top == 32, "1.75 16ths over two bars: 32 strikes on each chord note (" + std::to_string(top) + ")");
        check(acc == std::vector<int>({0, 3, 6, 9, 12, 14, 16, 19, 22, 25, 28, 30}), "1.75 accents every 3rd 16th, evened at the bar's end, restarting each bar");
    }
    {   // arpeggio up, 8ths: one note at a time, low to high
        auto r = renderPattern(s, chord, find("Arpeggio up, 8ths"), 0, 4);
        bool ok = r.size() == 8; for (size_t i = 0; i < r.size() && ok; ++i) ok = r[i].pitch == (int[]) {60, 64, 67}[i % 3];
        check(ok, "1.75 arpeggio up: C E G C E G C E");
    }
    {   // oom-pah: the bass on the beat, the rest of the chord on the and
        auto r = renderPattern(s, chord, find("Oom-pah (bass on the beat, chord on the and)"), 0, 1);
        bool ok = r.size() == 3 && r[0].pitch == 60 && std::abs(r[0].start) < 1e-9 && std::abs(r[1].start - 0.5) < 1e-9 && r[1].pitch != 60;
        check(ok, "1.75 oom-pah: the bass on the beat, the chord on the and");
    }
    {   // a chord that changes between the pattern's hits is struck when it comes
        std::vector<SNote> two; for (int q : {60, 64}) { SNote n; n.start = 0; n.len = 1.25; n.pitch = q; n.vel = 80; two.push_back(n); }
        for (int q : {62, 65}) { SNote n; n.start = 1.25; n.len = 2.75; n.pitch = q; n.vel = 80; two.push_back(n); }
        auto r = renderPattern(s, two, find("Quarter notes"), 0, 4);
        bool at = false; for (auto& n : r) if (std::abs(n.start - 1.25) < 1e-9 && n.pitch == 62) at = true;
        check(at, "1.75 a chord that changes off the beat is struck when it changes");
    }
    {   // the voices you make go to their instruments in their rhythm; their lengths are kept (spiccato, not stretched into legato)
        Doc d = demoDoc(9);
        for (auto& l : d.song.lines) l.notes.clear();
        int id = 1;
        for (int bar = 0; bar < 2; ++bar) for (int q : {48, 60, 64, 67}) { SNote n; n.start = bar * 4; n.len = 4; n.pitch = q; n.vel = 80; n.id = id++; d.song.lines[1].notes.push_back(n); }
        analyse(d.song); fitSections(d.plan, d.song);
        VoiceSplit v = findVoices(d.song, 0, 2, 0);
        check(v.voices == 4, "1.75 four voices found (" + std::to_string(v.voices) + ")");
        // you move the inner notes into one voice (as the card does): voice 1 top, voice 2 the two inner, voice 3 the bass
        VoiceSplit m; m.voices = 3; m.found = 3; m.notes.resize(3); m.roles = {LineRole::Melody, LineRole::Harmony, LineRole::Bass}; m.range.resize(3);
        m.notes[0] = v.notes[0]; m.notes[1] = v.notes[1]; for (auto& n : v.notes[2]) m.notes[1].push_back(n); m.notes[2] = v.notes[3];
        const int pat = find("16ths, accent every 3rd (3+3+3+3+2+2)");
        const int made = applyVoices(d, 0, 2, m, {{V1}, {Va}, {Vc}}, {0, pat, 0}, true);
        check(made == 3, "1.75 three lines made (" + std::to_string(made) + ")");
        const Line* inner = nullptr; for (auto& l : d.song.lines) if (l.player == Va) inner = &l;
        check(inner && !inner->pattern.empty() && inner->notes.size() == 64, "1.75 the violas play the two inner notes in 16ths (" + std::to_string(inner ? inner->notes.size() : 0) + " notes)");
        auto A = arrangeDoc(d);
        int spic = 0, leg = 0, n = 0; double maxLen = 0;
        for (auto& x : A.parts[(size_t) Va]) { ++n; spic += x.art == Art::Spiccato; leg += x.art == Art::Legato; maxLen = std::max(maxLen, x.len); }
        check(n > 0 && spic * 10 >= n * 9 && leg == 0 && maxLen < 0.25, "1.75 the violas' 16ths are spiccato, kept short (" + std::to_string(spic) + "/" + std::to_string(n) + " spiccato, longest " + std::to_string(maxLen) + ")");
        int vcN = 0; for (auto& x : A.parts[(size_t) Vc]) { (void) x; ++vcN; }
        check(vcN == 2, "1.75 the cellos hold the bass as played (" + std::to_string(vcN) + " notes)");
    }
}

static void checks186maps() {
    using namespace bt;
    const auto maps = presetMaps();
    std::string why;
    const auto* sh = findMap(maps, suggestMap(maps, "Apple | Studio Horns | Trumpet Section", Tp, -1, &why));
    check(sh && sh->id == "apple-studio-horns" && sh->value[(size_t) Art::Sustain] == 24 && sh->value[(size_t) Art::Staccato] == 29
          && sh->value[(size_t) Art::Marcato] == 28 && sh->value[(size_t) Art::Fall] == 33 && sh->value[(size_t) Art::Trill] == 38,
          "1.86 Logic Studio Horns: sustain 24, staccato 29, accented short 28, fall 33, shake/trill 38 (Apple's keyswitch table)");
    check(suggestMap(maps, "Apple | Studio Strings | Violins", V1, -1) == "apple-studio-strings", "1.86 Logic Studio Strings still found");
    const auto* vh = findMap(maps, suggestMap(maps, "Synchron Player | VSL | Synchron Strings Pro - Violins I", V1, -1, &why));
    check(vh && vh->id == "vsl-synchron" && vh->value[(size_t) Art::Legato] == 24, "1.86 Vienna Synchron Player: violins start at VSL's C1 (MIDI 24)");
    const auto* vl = findMap(maps, suggestMap(maps, "Synchron Player | VSL | Basses", Cb, -1, &why));
    check(vl && vl->id == "vsl-synchron-low" && vl->value[(size_t) Art::Legato] == 84, "1.86 Vienna Synchron Player: double basses start at VSL's C6 (MIDI 84)");
    check(suggestMap(maps, "Vienna Ensemble Pro | VSL", V1, -1) != "vsl-synchron", "1.86 Vienna Ensemble Pro (hosts any library) is not taken for the Synchron Player");
    check(suggestMap(maps, "Cinematic Studio Strings | Kontakt", V1, -1) == "css-strings", "1.86 other libraries unchanged (Cinematic Studio Strings)");
}
static void checks173maps() {
    using namespace bt;
    const auto maps = presetMaps();
    std::string why;
    const auto id = suggestMap(maps, "BBC Symphony Orchestra | Spitfire Audio | Violins 1", V1, -1, &why);
    const ArtMap* m = findMap(maps, id);
    check(m && id == "bbcso-pro-strings" && m->value[(size_t) Art::Legato] == 0 && m->value[(size_t) Art::Sustain] == 1 && m->value[(size_t) Art::Spiccato] == 4
          && m->value[(size_t) Art::Pizzicato] == 6 && m->value[(size_t) Art::Trill] == 10 && m->value[(size_t) Art::SulPont] == 18,
          "1.73 BBC SO Professional: Violins 1 on its own key switches (Legato C-2, Long C#-2, Spiccato E-2, Pizzicato F#-2, Trill minor 2nd A#-2, Long Sul Pont F#-1), as Spitfire shows");
    const auto fl = findMap(maps, suggestMap(maps, "BBC Symphony Orchestra | Spitfire Audio | Flute", Fl, -1, &why));
    check(fl && fl->id == "bbcso-pro-flute" && fl->value[(size_t) Art::Staccato] == 4 && fl->value[(size_t) Art::Marcato] == 6, "1.73 BBC SO Professional: the flute's staccato is its Staccatissimo (E-2)");
    const auto core = suggestMap(maps, "BBC Symphony Orchestra Core | Spitfire Audio", V1, -1, &why);
    check(core == "spitfire-uacc", "1.73 BBC SO Core (other techniques): still UACC, not Professional's key switches");
}
static void checks161() {
    {   // 1.69.5: the Register knob moved while you play the same chord: the next press is in the new register
        const auto& v = builtInIdeas(); int si = 0; for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Strings held chords") si = (int) i;
        Doc lv = emptyDoc("New", 120, 4, 4, 16); addNewSection(lv, 8, si); lv.plan.live.idea = si;
        auto press = [&] (float reg) { lv.plan.tweaks[si].reg = reg; return liveRecipe(lv.song, livePlan(lv.plan, lv.song), 0, V1, {50, 54, 57}, 80).pitches; };
        const auto a = press(0.5f), a2 = press(0.5f), b = press(0.95f), c = press(0.05f);
        auto mean = [] (const std::vector<int>& x) { double m = 0; for (int q : x) m += q; return x.empty() ? 0.0 : m / (double) x.size(); };
        auto played = [&] (float reg) { Doc w = lv; w.plan.tweaks[si].reg = reg; for (int k : {50, 54, 57}) w.song.lines[1].notes.push_back({0.0, 3.9, k, 80, w.song.nextId++}); analyse(w.song); const auto A = arrangeDoc(w); std::vector<int> q; for (auto& n : A.parts[V1]) if (n.start < 0.1) q.push_back(n.pitch); std::sort(q.begin(), q.end()); return q; };
        const auto pa = played(0.5f), pb = played(0.95f), pc = played(0.05f);
        check(!a.empty() && a == a2 && a == pa && b == pb && c == pc, "1.69.5 the Register knob: the same chord again follows it, as the playback (Violin I live " + std::to_string((int) mean(c)) + " / " + std::to_string((int) mean(a)) + " / " + std::to_string((int) mean(b)) + ", playback " + std::to_string((int) mean(pc)) + " / " + std::to_string((int) mean(pa)) + " / " + std::to_string((int) mean(pb)) + ")");
    }
    {   // 1.69.5: the piccolo, and one order for Backstage, Sections and the Mixer
        Doc o = emptyDoc("New", 120, 4, 4, 8);
        const auto ord = outputOrder(o);
        std::vector<int> parts; for (int q : ord) if (q < kParts) parts.push_back(o.outputs[(size_t) q].part);
        auto at = [&] (int p) { return (int) (std::find(parts.begin(), parts.end(), p) - parts.begin()); };
        // 1.82: with the new instruments, each in its family
        bool ww = true; { const int o[] = {Picc, Fl, AFl, BFl, Ob, EH, EbCl, Cl, BCl, CbCl, Bn, Cbn, Sax}; for (int i = 1; i < 13; ++i) ww = ww && at(o[i - 1]) + 1 == at(o[i]); }
        const bool groups = at(Pn1) == 0 && at(Pn2) == 1 && at(Hp) == 2 && at(Fr1) == 3 && at(SynB) < at(SVn) && at(SCb) + 1 == at(V1) && at(Cb) + 1 == at(Tp) && at(Cimb) + 1 == at(Picc) && at(Sax) + 1 == at(Fr2) && at(ChB) < at(Bd);
        std::string pn; std::vector<std::string> perc; for (int q : ord) if (outputGroup(o, q) == OutGroup::Percussion) { std::string nm = outputAt(o, q).perc >= 0 ? percCatalog()[(size_t) outputAt(o, q).perc].name : part(outputAt(o, q).part).name; for (auto& ch : nm) ch = (char) std::tolower((unsigned char) ch); perc.push_back(nm); }
        check(ww && groups && std::is_sorted(perc.begin(), perc.end()) && outputGroup(o, outputOfPart(o, Fr2)) == OutGroup::Choir,
              "1.69.5 one order: keys and harp, strings, brass, piccolo flute oboe clarinet bass clarinet bassoon contrabassoon, the choir, the percussion A to Z");
        Doc w = emptyDoc("New", 120, 4, 4, 8); for (int k2 : {60, 64, 67}) w.song.lines[1].notes.push_back({0.0, 15.9, k2, 80, w.song.nextId++}); analyse(w.song); addNewSection(w, 4, 0);
        w.plan.sections[0].cells[Picc].role = Role::Harmony; w.plan.sections[0].cells[Picc].figure = Figure::Sustain;
        const auto A = arrangeDoc(w); bool rng = !A.parts[Picc].empty(); for (auto& n : A.parts[Picc]) rng = rng && n.pitch >= part(Picc).low && n.pitch <= part(Picc).high;
        check(rng, "1.69.5 the piccolo plays when you give it a part, in its range (" + std::to_string(A.parts[Picc].size()) + " notes)");
    }
    {   // 1.69.4: a riser recorded into a song with no notes yet (your report of 23:19): its notes are in the parts
        const auto& v = builtInIdeas(); int ti = 0; for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Tides of the key") ti = (int) i;
        Doc e = emptyDoc("New", 120, 4, 4, 32); analyse(e.song); addNewSection(e, 4, ti);
        FxMark f; f.beat = 3.66; f.kind = 4; f.vel = 93; f.len = 0.34; f.keys = {62, 66, 69}; e.song.fx.push_back(f);
        const auto A = arrangeDoc(e); int n = 0; std::string who;
        for (int p = 0; p < kParts; ++p) { int c = 0; for (auto& x : A.parts[(size_t) p]) c += x.start >= 3.6 && x.start < 8.0; if (c) { n += c; who += std::string(part(p).name) + " " + std::to_string(c) + ", "; } }
        int listed = 0; for (auto& [fi, ps] : effectsIn(e, 0)) listed += (int) ps.size();
        std::printf("      riser: %s(%d instruments listed in Sections)\n", who.c_str(), listed);
        check(n > 0 && listed > 0, "1.69.4 a riser recorded into an empty song: its notes are in the parts");
    }
    {   // 1.69.3/1.69.4: the bass clarinet plays a role as the other woodwinds (a pad holds chord notes; as the bass it plays the bass)
        Doc w = emptyDoc("New", 120, 4, 4, 8); for (int k2 : {48, 52, 55}) w.song.lines[1].notes.push_back({0.0, 15.9, k2, 80, w.song.nextId++}); analyse(w.song); addNewSection(w, 4, 0);
        w.plan.sections[0].cells[BCl].role = Role::Pad; w.plan.sections[0].cells[BCl].figure = Figure::Sustain;
        const auto A = arrangeDoc(w); std::set<int> pcs; bool inRange = true;
        for (auto& n : A.parts[BCl]) { pcs.insert(n.pitch % 12); inRange = inRange && n.pitch >= part(BCl).low && n.pitch <= part(BCl).high; }
        check(!A.parts[BCl].empty() && inRange, "1.69.3 the bass clarinet as a pad: it plays, in its range (" + std::to_string(A.parts[BCl].size()) + " notes)");
        w.plan.sections[0].cells[BCl].role = Role::Bass; w.plan.sections[0].cells[BCl].figure = Figure::Auto;
        const auto B = arrangeDoc(w); bool root = !B.parts[BCl].empty(); for (auto& n : B.parts[BCl]) root = root && n.pitch % 12 == 0;
        check(root, "1.69.3 the bass clarinet as the bass: it plays the bass (C)");
        // 1.69.4: an idea that names the bass clarinet (it was its percussion): it is the layer's instrument
        const auto& v = builtInIdeas(); int named = 0, stillPerc = 0;
        for (auto& idea : v) for (auto& l : idea.layers) { named += std::find(l.parts.begin(), l.parts.end(), (int) BCl) != l.parts.end(); for (int k : l.perc) stillPerc += percIsWind(k); }
        check(named >= 8 && stillPerc == 0, "1.69.4 the ideas name the bass clarinet as an instrument (" + std::to_string(named) + " layers), none as percussion");
    }
    {   // 1.69.3: a chord held over two bars is held, not struck again at the barline; the same chord pressed again live stays put
        const auto& v = builtInIdeas(); int si = 0; for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Strings held chords") si = (int) i;
        Doc h = emptyDoc("New", 120, 4, 4, 8); for (int k : {38, 43, 47}) h.song.lines[1].notes.push_back({0.0, 7.9, k, 80, h.song.nextId++}); analyse(h.song); addNewSection(h, 8, si);
        const auto A = arrangeDoc(h); int bar2 = 0, bar1 = 0;
        for (int p : {V1, V2, Va, Vc}) for (auto& n : A.parts[(size_t) p]) { bar1 += n.start < 0.1; bar2 += n.start >= 3.9 && n.start < 4.1; }
        check(bar1 > 0 && bar2 == 0, "1.69.3 a chord held over two bars: the strings hold it (" + std::to_string(bar1) + " notes at bar 1, " + std::to_string(bar2) + " struck again at bar 2)");
        Doc lv = emptyDoc("New", 120, 4, 4, 16); addNewSection(lv, 8, si); lv.plan.live.idea = si;
        std::vector<int> first; bool same = true;
        for (int k = 0; k < 6; ++k) { setLiveBeat(k * 4.0); auto r = liveRecipe(lv.song, livePlan(lv.plan, lv.song), 0, V1, {38, 43, 47}, 80); if (k == 0) first = r.pitches; else same = same && r.pitches == first; }
        setLiveBeat(-1);
        check(same && !first.empty(), "1.69.3 the same chord pressed six times live: Violin I plays it in the same place every time");
    }
    {   // 1.69.2: One finger: the degree's chord in the key's seven notes, 7ths, 9ths, sus, and the black keys
        auto pcs = [] (std::vector<int> v) { std::string t; for (int q : v) t += std::to_string(((q % 12) + 12) % 12) + " "; return t; };
        Doc c = emptyDoc("New", 120, 4, 4, 8); analyse(c.song);
        Doc dm = emptyDoc("New", 120, 4, 4, 8); for (int q : {50, 54, 57}) dm.song.lines[1].notes.push_back({0.0, 15.9, q, 80, dm.song.nextId++}); analyse(dm.song);
        const bool ok = pcs(oneFingerChord(c.song, 0, 62)) == "2 5 9 " && pcs(oneFingerChord(c.song, 0, 67, 1)) == "7 11 2 5 " && pcs(oneFingerChord(c.song, 0, 64, 2)) == "4 7 11 2 "
                     && pcs(oneFingerChord(c.song, 0, 60, 2)) == "0 4 7 11 2 " && pcs(oneFingerChord(c.song, 0, 61, 0, 1)) == "1 4 7 10 " && pcs(oneFingerChord(c.song, 0, 61, 0, 2)) == "9 1 4 7 "
                     && pcs(oneFingerChord(c.song, 0, 70, 0, 1)) == "10 2 5 " && pcs(oneFingerChord(c.song, 0, 62, 3)) == "2 4 9 " && pcs(oneFingerChord(c.song, 0, 65, 4)) == "5 7 0 "
                     && pcs(oneFingerChord(dm.song, 0, 64)) == "4 7 11 " && pcs(oneFingerChord(dm.song, 0, 66)) == "6 9 1 ";
        std::printf("      C major: D %s| G7 %s| E9 %s| C#dim %s| C# dominant %s| A# %s| Dsus2 %s| F sus4 %s| D major song: E %s F# %s\n", pcs(oneFingerChord(c.song, 0, 62)).c_str(), pcs(oneFingerChord(c.song, 0, 67, 1)).c_str(), pcs(oneFingerChord(c.song, 0, 64, 2)).c_str(),
                    pcs(oneFingerChord(c.song, 0, 61, 0, 1)).c_str(), pcs(oneFingerChord(c.song, 0, 61, 0, 2)).c_str(), pcs(oneFingerChord(c.song, 0, 70, 0, 1)).c_str(), pcs(oneFingerChord(c.song, 0, 62, 3)).c_str(), pcs(oneFingerChord(c.song, 0, 65, 4)).c_str(),
                    pcs(oneFingerChord(dm.song, 0, 64)).c_str(), pcs(oneFingerChord(dm.song, 0, 66)).c_str());
        check(ok, "1.69.2 One finger: Dm in C, G7, Em7 (no flat 9), Cmaj9, C#dim7 and A7 on C#, B flat on A#, Dsus2, sus4 on F gives F-G-C (its 4th would be B, a tritone), and Em, F#m in a song of one D major chord (not chords in fourths)");
    }
    {   // 1.69.1: every idea that moves in the key moves its own way: no two ideas with the same moving parts (shape and speed)
        std::set<std::vector<std::tuple<int, int, int>>> seen; int n = 0, same = 0;
        for (auto& i : builtInIdeas()) { std::vector<std::tuple<int, int, int>> v; for (auto& l : i.layers) if (movesInKey(l.figure) && l.role != Role::Bass) v.push_back({(int) l.figure, l.moveShape, (int) l.rate}); if (v.empty()) continue; ++n; std::sort(v.begin(), v.end()); same += !seen.insert(v).second; }
        check(n > 300 && same == 0, "1.69.1 every idea that moves in the key has its own lines (" + std::to_string(n) + " ideas, " + std::to_string(same) + " the same as another)");
        std::set<std::vector<int>> lines; for (int kind = batuta::kArpKScaleWave; kind <= batuta::kArpKSighs; ++kind) for (int v = 1; v <= 96; ++v) { std::vector<int> q {kind}; for (int k = 0; k < 16; ++k) q.push_back(batuta::moveIndex(kind, v, k, 8)); lines.insert(q); }
        check(lines.size() == 4 * 96, "1.69.1 96 different lines for each movement in the key (" + std::to_string(lines.size()) + ")");
    }
    {   // 1.69.1: your note: Lost in the crowd and Ice cathedral played the same falling thirds on the piano: now each its own
        Doc nd = emptyDoc("New", 120, 4, 4, 32); for (int k : {48, 52, 55}) nd.song.lines[1].notes.push_back({0.0, 3.9, k, 80, nd.song.nextId++}); analyse(nd.song); addNewSection(nd, 4, 0);
        std::vector<int> line[2]; int w = 0;
        for (const char* nm : {"Lost in the crowd", "Ice cathedral"}) { Doc x = nd; for (int i = 0; i < ideaCount(x.plan); ++i) if (ideaAt(x.plan, i).name == nm) x.plan.sections[0].idea = i;
            const auto A = arrange(x.song, x.plan); for (auto& q : A.parts[(size_t) Pn1]) if (q.start < 4 && q.start > 0.01) line[w].push_back(q.pitch); ++w; }
        check(!line[0].empty() && !line[1].empty() && line[0] != line[1], "1.69.1 Lost in the crowd and Ice cathedral: the piano plays two different lines");
    }
    {   // 1.69.1: an arpeggio plays the notes you play: C minor with a 9th added: the D is in it
        Song s; s.bars = 2; Line h {"Chords", LineRole::Harmony, {}, true}; int id = 1;
        for (int k : {48, 51, 55, 58, 62}) h.notes.push_back(SNote {0, 8, k, 80, id++});
        Line b {"Bass", LineRole::Bass, {}, true}; b.notes.push_back(SNote {0, 8, 36, 80, id++});
        s.lines = {h, b}; analyse(s);
        Plan p; Section sec; sec.name = "A"; sec.startBar = 0; sec.endBar = 2; sec.idea = -1;
        Idea I; I.name = "t"; Layer L; L.name = "Harp"; L.role = Role::Harmony; L.figure = Figure::ArpUp; L.rate = Rate::Sixteenth; L.parts = {Hp}; I.layers = {L};
        I.mine = true; p.mine.push_back(I); sec.idea = ideaCount(p) - 1; p.sections = {sec};
        const auto A = arrange(s, p);
        std::set<int> pcs; for (auto& n : A.parts[(size_t) Hp]) pcs.insert(n.pitch % 12);
        check(pcs.count(2) && pcs.count(10) && pcs.count(0) && pcs.count(3) && pcs.count(7), "1.69.1 an arpeggio on C minor with a 7th and a 9th added plays them (B flat and D are in the harp's notes)");
    }
    {   // 1.67: moving through the key while you hold a chord (Scale wave, Turns, Falling thirds, Sighs)
        bool rounds = true;
        for (int kind = batuta::kArpKScaleWave; kind <= batuta::kArpKSighs; ++kind) {   // a whole round uses every step of its ladder from the bottom (live counts the same notes)
            std::set<int> used; for (long k = 0; k < 16; ++k) used.insert(batuta::arpIndex(kind, k, 11));
            const int top = *used.rbegin(); rounds = rounds && (int) used.size() == top + 1 && *used.begin() == 0;
        }
        check(rounds, "1.67 each moving-in-the-key pattern uses every step of its ladder in a round (live and playback count the same notes)");
        int ok = 0, tried = 0; std::string bad;
        for (int i = 0; i < ideaCount(Plan {}); ++i) {
            const Idea& x = builtInIdeas()[(size_t) i];
            if (x.group != "Moving in the key") continue;
            Doc d = emptyDoc("New", 120, 4, 4, 8); addNewSection(d, 4, i);
            for (int k : {48, 52, 55}) d.song.lines[1].notes.push_back({0.0, 15.9, k, 80, d.song.nextId++});   // C major held four bars, in C major
            analyse(d.song);
            const auto A = arrange(d.song, d.plan);
            std::set<int> pitches; bool inKey = true; int moving = 0;
            for (auto& l : x.layers) if (movesInKey(l.figure)) for (int p : l.parts) for (auto& n : A.parts[(size_t) p]) {
                pitches.insert(n.pitch); const int pc = n.pitch % 12; inKey = inKey && (pc == 0 || pc == 2 || pc == 4 || pc == 5 || pc == 7 || pc == 9 || pc == 11); ++moving; }
            ++tried; if (inKey && pitches.size() >= 4 && moving > 0) ++ok; else bad += " " + x.name;
        }
        std::printf("      moving in the key: %d of %d ideas move through C major on a held C chord%s\n", ok, tried, bad.c_str());
        check(tried >= 20 && ok == tried, "1.67 the moving-in-the-key ideas move through the key (four notes or more, all in the key) while you hold one chord");
        int tagged = 0; for (auto& x : builtInIdeas()) tagged += !ideaUses(x).empty() && ideaIntensity(x) >= 1 && ideaIntensity(x) <= 5 && !ideaFeel(x).empty();
        check(tagged == (int) builtInIdeas().size(), "1.67 every idea has a use, a feel and an intensity (the filters)");
    }
    {   // 1.64: your chords and a tune: replace them with Batuta's, from the tune
        Doc d = emptyDoc("New", 120, 4, 4, 16);
        const int tune[8] = {72, 76, 79, 76, 77, 81, 77, 72};
        for (int i = 0; i < 8; ++i) d.song.lines[0].notes.push_back({i * 2.0, 1.9, tune[i], 90, d.song.nextId++});
        for (int b = 0; b < 4; ++b) for (int k : {50, 53, 57}) d.song.lines[1].notes.push_back({b * 4.0, 3.9, k, 80, d.song.nextId++});   // D minor all along (yours)
        analyse(d.song);
        const bool asked = hasOwnChordsAndTune(d.song);
        const int n = replaceWithSuggestedChords(d.song); analyse(d.song);
        int dm = 0; for (auto& c : d.song.chords) if (c.chord.valid() && c.start < 16 && c.name == "Dm") ++dm;
        int mine = 0; for (auto& l : d.song.lines) if (l.role == LineRole::Harmony) for (auto& x : l.notes) mine += x.pitch == 50;
        std::printf("      your chords and a tune: asked %d, Batuta's chords %d notes, your D minor left in %d chords, your notes left %d\n", (int) asked, n, dm, mine);
        check(asked && n > 0 && dm == 0, "1.64 your own chords and a tune: keep yours, or replace them with Batuta's from the tune");
    }
    {   // 1.63: a chord held over two bars sounds in both, also where the song's chord changes under it (a corrected chord)
        Doc d = emptyDoc("New", 120, 4, 4, 16); addNewSection(d, 4, 0);
        for (int k : {55, 58, 62}) d.song.lines[1].notes.push_back({0.0, 7.9, k, 80, d.song.nextId++});
        for (int k : {58, 62, 65}) d.song.lines[1].notes.push_back({8.0, 7.9, k, 80, d.song.nextId++});
        analyse(d.song);
        int as = -1; for (int i = 0; i < ideaCount(d.plan); ++i) { for (auto& l : ideaAt(d.plan, i).layers) if (l.asPlayed && l.role == Role::Harmony) as = i; if (as >= 0) break; }
        d.plan.sections[0].idea = as;
        auto count = [&] (const Doc& x) { const auto A = arrange(x.song, x.plan); int bar2 = 0, bar4 = 0; for (int p = 0; p < kParts; ++p) for (auto& n : A.parts[(size_t) p]) { if (n.start < 8 && n.start + n.len > 4.5) ++bar2; if (n.start < 16 && n.start + n.len > 12.5) ++bar4; } return std::make_pair(bar2, bar4); };
        const auto a = count(d);
        Doc e = d; { orch::Chord c; c.root = 7; c.type = 0; for (int t = 0; t < (int) orch::chordTypes().size(); ++t) if (orch::chordTypes()[(size_t) t].suffix == "m9") c.type = t; c.bass = -1; e.song.chordEdits[4000] = c; analyse(e.song); }
        const auto b = count(e);
        std::printf("      a chord held two bars (%s): bars 2 and 4 sound %d, %d; with bar 2 corrected: %d, %d\n", as >= 0 ? ideaAt(d.plan, as).name.c_str() : "none", a.first, a.second, b.first, b.second);
        check(as >= 0 && a.first > 0 && a.second > 0 && b.first > 0 && b.second > 0, "1.63 a chord you hold over two bars sounds in both (also with a corrected chord under it)");
    }
    {   // 1.62: chords recorded legato (each held a moment into the next): every chord gets its own bass, an octave under it
        Doc d = emptyDoc("New", 120, 4, 4, 16); addNewSection(d, 8, 0);
        const int ch[4][3] = {{64, 67, 71}, {69, 72, 76}, {67, 71, 74}, {72, 76, 79}};
        std::vector<SNote> take; int id = 1;
        for (int c = 0; c < 4; ++c) for (int k : ch[c]) take.push_back({c * 8.0 - (c ? 0.06 : 0.0), 8.06, k, 80, id++});
        addTake(d.song, take, nullptr, false);   // a rhythm idea, no tune: the keyboard is the chords
        std::vector<int> bass; for (auto& l : d.song.lines) if (l.role == LineRole::Bass) for (auto& n : l.notes) bass.push_back(n.pitch);
        std::string got; for (int b : bass) got += std::to_string(b) + " ";
        std::printf("      legato chords E-, A-, G, C: Batuta's bass %s\n", got.c_str());
        check(bass == std::vector<int>({52, 57, 55, 60}), "1.62 chords recorded legato: each gets its own bass an octave under it");
    }
    {   // 1.62: every rhythm idea follows where you play: the same progression in three octaves, each part higher each time
        // (or already at the top / bottom of its range)
        int moved = 0, still = 0, tried = 0; std::map<std::string, int> who;
        auto make = [] (int oct) { Doc nd = emptyDoc("New", 120, 4, 4, 32); const int prog[4][3] = {{48, 52, 55}, {45, 48, 52}, {41, 45, 48}, {43, 47, 50}};
            for (int b = 0; b < 4; ++b) for (int k : prog[b]) nd.song.lines[1].notes.push_back({b * 4.0, 3.9, k + 12 * oct, 80, nd.song.nextId++});
            analyse(nd.song); addNewSection(nd, 4, 0); return nd; };
        const Doc d3 = make(0), d4 = make(1), d5 = make(2);
        for (int i = 1; i < ideaCount(d3.plan); ++i) {
            if (ideaKind(ideaAt(d3.plan, i)) != 1) continue;
            std::array<double, kParts> m[3]; int k = 0;
            // 1.69.1: this checks where each part sits as you play higher, so a movement in the key plays its first line here
            // (each idea's own line has its own average pitch; where it sits is the same: checked below, "the new lines")
            Idea same = ideaAt(d3.plan, i); bool moving = false; for (auto& l : same.layers) if (movesInKey(l.figure) && l.moveShape != 0) { l.moveShape = 0; moving = true; }
            same.mine = true;
            for (const Doc* dd : {&d3, &d4, &d5}) { Doc x = *dd; x.plan.sections[0].idea = i; if (moving) { x.plan.mine.push_back(same); x.plan.sections[0].idea = ideaCount(x.plan) - 1; } const auto A = arrange(x.song, x.plan);
                if (std::getenv("DBGIDEA") && ideaAt(x.plan, i).name == std::getenv("DBGIDEA")) { std::printf("   oct %d:", k); for (auto& q : A.parts[(size_t) Hn]) if (q.start < 8) std::printf(" %d@%.2f", q.pitch, q.start); std::printf("\n"); }
                for (int p = 0; p < kParts; ++p) { double sum = 0; int n = 0; for (auto& q : A.parts[(size_t) p]) { sum += q.pitch; ++n; } m[k][(size_t) p] = n ? sum / n : -1; } ++k; }
            Doc x = d4; x.plan.sections[0].idea = i; if (moving) { x.plan.mine.push_back(same); x.plan.sections[0].idea = ideaCount(x.plan) - 1; } const auto cells = sectionCells(x.song, x.plan, 0);
            for (int p = 0; p < kParts; ++p) {
                const Role r = cells[(size_t) p].role;
                if (!(r == Role::Harmony || r == Role::Pad || (r == Role::Rhythm && !isDrum(p) && p != Ti && part(p).family != Family::Percussion))) continue;
                if (m[0][(size_t) p] < 0 || m[1][(size_t) p] < 0 || m[2][(size_t) p] < 0) continue;
                ++tried;
                const auto& d = part(p);
                const bool up1 = m[1][(size_t) p] > m[0][(size_t) p] + 2.5 || m[0][(size_t) p] > std::min(d.high - 12, d.comfortHigh - 6), up2 = m[2][(size_t) p] > m[1][(size_t) p] + 2.5 || m[1][(size_t) p] > std::min(d.high - 14, d.comfortHigh - 8);
                const bool atFloor = m[0][(size_t) p] < std::max(d.low + 9, d.comfortLow + 9);   // playing low: already as low as it plays well (brass stays in its comfortable range)
                if ((up1 || atFloor) && up2) ++moved; else { ++still; char b[96]; std::snprintf(b, sizeof b, " %.0f>%.0f>%.0f %s", m[0][(size_t) p], m[1][(size_t) p], m[2][(size_t) p], roleName(r)); who[ideaAt(d3.plan, i).name + "/" + part(p).name + b]++; }
            }
        }
        std::printf("      where you play, three octaves: %d parts follow, %d don't", moved, still); int sh = 0; std::map<std::string, int> byPart; for (auto& [w, c] : who) byPart[w.substr(w.find('/') + 1, w.find(' ', w.find('/')) - w.find('/') - 1)]++; for (auto& [w, c] : byPart) std::printf(" [%s %d]", w.c_str(), c); for (auto& [w, c] : who) if (sh++ < 40) std::printf("\n        %s", w.c_str()); std::printf("\n");
        check(tried > 300 && still * 25 <= tried, "1.62 every rhythm idea's chords follow the octave you play in (brass, oboes and bells stay in their good range)");
        {   // 1.69.1: the new lines sit where the first line does: in three octaves, each moving part's lowest note moves as with its first line
            int partsN = 0, off = 0;
            for (int i = 1; i < ideaCount(d3.plan); ++i) {
                const Idea& I = ideaAt(d3.plan, i); bool mv = false; for (auto& l : I.layers) mv |= movesInKey(l.figure) && l.moveShape != 0;
                if (!mv || ideaKind(I) != 1) continue;
                Idea first = I; for (auto& l : first.layers) l.moveShape = 0; first.mine = true;
                int lo[2][3][kParts];
                for (int w = 0; w < 2; ++w) { int k = 0; for (const Doc* dd : {&d3, &d4, &d5}) { Doc x = *dd; x.plan.sections[0].idea = i; if (w) { x.plan.mine.push_back(first); x.plan.sections[0].idea = ideaCount(x.plan) - 1; }
                    const auto A = arrange(x.song, x.plan); for (int p = 0; p < kParts; ++p) { int mn = 999; for (auto& q : A.parts[(size_t) p]) mn = std::min(mn, q.pitch); lo[w][k][p] = mn; } ++k; } }
                for (int p = 0; p < kParts; ++p) { if (lo[0][0][p] == 999 || lo[1][0][p] == 999) continue; ++partsN;
                    if (std::abs((lo[0][1][p] - lo[0][0][p]) - (lo[1][1][p] - lo[1][0][p])) > 2 || std::abs((lo[0][2][p] - lo[0][1][p]) - (lo[1][2][p] - lo[1][1][p])) > 2) ++off; }
            }
            check(partsN > 300 && off == 0, "1.69.1 the new lines of the moving ideas follow your hands as their first line does (" + std::to_string(partsN) + " parts, " + std::to_string(off) + " that move otherwise)");
        }
    }
    {   // 1.61: the Mixer's faders reach every instrument that plays: added to the idea, second voices, in every kind of idea
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        for (int b = 0; b < 4; ++b) { nd.song.lines[0].notes.push_back({b * 4.0, 3.9, 74 + b, 90, nd.song.nextId++}); nd.song.lines[1].notes.push_back({b * 4.0, 3.9, 62, 80, nd.song.nextId++}); nd.song.lines[1].notes.push_back({b * 4.0, 3.9, 65, 80, nd.song.nextId++}); }
        analyse(nd.song); addNewSection(nd, 4, 0);
        int bad = 0, tried = 0; std::string first;
        for (int kind : {0, 1}) for (int lead : {0, 1}) for (Role add : {Role::SecondVoice, Role::Harmony, Role::Melody}) for (int g : {0, 1}) {
            Doc x = nd; auto& sec = x.plan.sections[0];
            int ri = -1, li = -1; for (int i = 0; i < ideaCount(x.plan); ++i) { const int k = ideaKind(ideaAt(x.plan, i)); if (ri < 0 && k == kind && i > 0) ri = i; if (li < 0 && k == 2) li = i; }
            sec.idea = ri; sec.lead = lead && kind == 1 ? li : -1;
            // an instrument the idea doesn't have: the flute (or the piccolo's neighbour), given a job
            int q = Fl; { bool in = false; for (auto& l : sectionIdea(x.plan, sec).layers) for (int pp : l.parts) in |= pp == q; if (in) q = Ob; }
            sec.cells[(size_t) q].role = add;
            auto cells = sectionCells(x.song, x.plan, 0);
            if (cells[(size_t) q].role == Role::Rest) continue;
            const int idea = cells[(size_t) q].mixIdea, grp = cells[(size_t) q].mixGroup;
            if (grp != g) continue;   // the fader its job belongs to
            sec.mix[idea].groupDb[(size_t) g] = -12.0f;
            const int lv = levelFor(x.plan, sec, q, 0, false, &cells[(size_t) q]);
            ++tried;
            // and the Mixer shows that fader for that idea in this section (the idea is the section's or its lead)
            const bool shown = idea == sec.idea || idea == sec.lead;
            if (lv != ccFromDb(-12.0f) || !shown) { ++bad; if (first.empty()) first = std::string("kind ") + std::to_string(kind) + " lead " + std::to_string(lead) + " " + roleName(add) + " group " + std::to_string(g) + ": level " + std::to_string(lv) + " idea " + std::to_string(idea) + (shown ? "" : " (not shown)"); }
        }
        std::printf("      added instruments and the Mixer: %d cases, %d not moved%s%s\n", tried, bad, first.empty() ? "" : "; first: ", first.c_str());
        check(tried >= 6 && bad == 0, "1.61 every instrument you add (a second voice, a harmony, a tune) follows its idea's fader in the Mixer");
    }
    {   // 1.61: a drum card: an ostinato, and how fast (1/4, 1/8, 1/16), is what the drum plays
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        for (int b = 0; b < 8; ++b) { nd.song.lines[0].notes.push_back({b * 4.0, 3.9, 74 + b % 3, 90, nd.song.nextId++}); nd.song.lines[1].notes.push_back({b * 4.0, 3.9, 62, 80, nd.song.nextId++}); nd.song.lines[1].notes.push_back({b * 4.0, 3.9, 65, 80, nd.song.nextId++}); }
        analyse(nd.song); addNewSection(nd, 8, 0);
        int bad = 0; std::string first;
        for (int dp : {Bd, Sn, Cy, Tm}) {
            int prev = -1;
            for (Rate r : {Rate::Quarter, Rate::Eighth, Rate::Sixteenth}) {
                Doc x = nd; auto& c = x.plan.sections[0].cells[(size_t) dp]; c.role = Role::Rhythm; c.figure = Figure::Ostinato; c.rate = r;
                const auto A = arrange(x.song, x.plan);
                int n = 0; for (auto& q : A.parts[(size_t) dp]) n += q.start >= x.song.barStart(1) - 1e-6 && q.start < x.song.barStart(2) - 1e-6 && q.art != Art::Roll;
                const int want = (int) std::lround(4.0 / rateBeats(r));
                if (n < want || n <= prev) { ++bad; if (first.empty()) first = std::string(part(dp).name) + " " + std::to_string(want) + " a bar asked, " + std::to_string(n); }
                prev = n;
            }
            Doc x = nd; auto& c = x.plan.sections[0].cells[(size_t) dp]; c.role = Role::Rhythm; c.figure = Figure::Tremolo;
            const auto A = arrange(x.song, x.plan); int rolls = 0; for (auto& q : A.parts[(size_t) dp]) rolls += q.art == Art::Roll;
            if (rolls < 4) { ++bad; if (first.empty()) first = std::string(part(dp).name) + " roll: " + std::to_string(rolls); }
        }
        std::printf("      drum cards: %d wrong%s%s\n", bad, first.empty() ? "" : "; first: ", first.c_str());
        check(bad == 0, "1.61 a drum card's ostinato and its 1/4, 1/8, 1/16 are what the bass drum, snare, cymbals and toms play");
    }
    {   // 1.61: the Register knob moves every instrument (chords smoothly, lines by an octave near the ends), also a lead's own knob
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        for (int b = 0; b < 4; ++b) { nd.song.lines[0].notes.push_back({b * 4.0, 1.9, 72 + b, 90, nd.song.nextId++}); nd.song.lines[0].notes.push_back({b * 4.0 + 2, 1.9, 76, 90, nd.song.nextId++}); for (int k : {60, 64, 67}) nd.song.lines[1].notes.push_back({b * 4.0, 3.9, k, 80, nd.song.nextId++}); }
        analyse(nd.song); addNewSection(nd, 4, 0);
        int ri = -1, li = -1; for (int i = 1; i < ideaCount(nd.plan); ++i) { const int k = ideaKind(ideaAt(nd.plan, i)); if (ri < 0 && k == 1) ri = i; if (li < 0 && k == 2) { for (auto& l : ideaAt(nd.plan, i).layers) if (l.role == Role::SecondVoice) li = i; } }
        nd.plan.sections[0].idea = ri; nd.plan.sections[0].lead = li;
        auto meanOf = [] (const Arrangement& A, int p) { double m = 0; int n = 0; for (auto& q : A.parts[(size_t) p]) { m += q.pitch; ++n; } return n ? m / n : -1.0; };
        const auto A0 = arrange(nd.song, nd.plan);
        int moved = 0, still = 0; std::string who;
        for (int how : {0, 1}) {   // 0 the section's idea's knob, 1 the lead's own knob (Ideas, the lead shown)
            Doc x = nd; if (how == 0) x.plan.tweaks[ri].reg = 0.9f; else x.plan.tweaks[li].reg = 0.9f;
            const auto A1 = arrange(x.song, x.plan); const auto cells = sectionCells(x.song, x.plan, 0);
            for (int p = 0; p < kParts; ++p) {
                if (isDrum(p) || p == Ti || A0.parts[(size_t) p].empty()) continue;
                const bool mine = how == 0 ? cells[(size_t) p].mixIdea == ri : cells[(size_t) p].mixIdea == li;
                if (!mine) continue;
                if (meanOf(A1, p) > meanOf(A0, p) + 2.0) ++moved; else { ++still; who += std::string(" ") + part(p).name + "(" + roleName(cells[(size_t) p].role) + ")"; }
            }
        }
        std::printf("      Register up: %d instruments moved, %d stayed:%s\n", moved, still, who.c_str());
        check(moved >= 4 && still <= 1, "1.61 the Register knob moves every instrument of its idea, the lead's knob its own instruments");
    }
    {   // 1.61: your hands' octave is steady in one hand position (C, F, G, A minor around C3: every chord low)
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        const int prog[4][3] = {{48, 52, 55}, {53, 57, 60}, {55, 59, 62}, {57, 60, 64}};
        for (int b = 0; b < 4; ++b) for (int k : prog[b]) nd.song.lines[1].notes.push_back({b * 4.0, 3.9, k, 80, nd.song.nextId++});
        analyse(nd.song); addNewSection(nd, 4, 0);
        int jumps = 0, tried = 0;
        for (int i = 1; i < ideaCount(nd.plan); ++i) {
            if (ideaKind(ideaAt(nd.plan, i)) != 1) continue;
            Doc x = nd; x.plan.sections[0].idea = i; const auto A = arrange(x.song, x.plan); const auto cells = sectionCells(x.song, x.plan, 0);
            for (int p = 0; p < kParts; ++p) {
                const Role r = cells[(size_t) p].role; if (!(r == Role::Harmony || r == Role::Pad) || isPiano(p)) continue;
                std::vector<double> m(4, 0); std::vector<int> n(4, 0);
                for (auto& q : A.parts[(size_t) p]) { const int b = x.song.barAt(q.start + 1e-6); if (b >= 0 && b < 4) { m[(size_t) b] += q.pitch; ++n[(size_t) b]; } }
                for (int b = 1; b < 4; ++b) if (n[(size_t) b] && n[(size_t) b - 1]) { ++tried; if (std::fabs(m[(size_t) b] / n[(size_t) b] - m[(size_t) b - 1] / n[(size_t) b - 1]) > 9.0) ++jumps; }
            }
            if (tried > 400) break;
        }
        std::printf("      one hand position: %d chord changes, %d octave jumps\n", tried, jumps);
        check(tried > 50 && jumps * 50 <= tried, "1.61 chords in one hand position keep one register (no octave that comes and goes)");
    }
    {   // 1.61: a full ensemble: take off its tune (lead) or its rhythm, saved with the song
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        for (int b = 0; b < 4; ++b) { nd.song.lines[0].notes.push_back({b * 4.0, 3.9, 74 + b, 90, nd.song.nextId++}); for (int k : {60, 64, 67}) nd.song.lines[1].notes.push_back({b * 4.0, 3.9, k, 80, nd.song.nextId++}); }
        analyse(nd.song); addNewSection(nd, 4, 0);
        int ei = -1; for (int i = 1; i < ideaCount(nd.plan) && ei < 0; ++i) if (ideaKind(ideaAt(nd.plan, i)) == 0) { Section t = nd.plan.sections[0]; t.idea = i; t.lead = -1; if (ideaHasOwnTune(nd.plan, t)) ei = i; }
        auto& s0 = nd.plan.sections[0]; s0.idea = ei; s0.lead = -1;
        auto roles = [] (const Doc& x, bool& tune, bool& rhythm) { tune = rhythm = false; const auto c = sectionCells(x.song, x.plan, 0); for (int p = 0; p < kParts; ++p) { const Role r = c[(size_t) p].role; if (r == Role::Melody || r == Role::SecondVoice || r == Role::Counter || r == Role::Colour) tune = true; else if (r != Role::Rest && !isDrum(p) && p != Ti) rhythm = true; } };
        bool t0, r0, t1, r1, t2, r2; roles(nd, t0, r0);
        Doc a = nd; a.plan.sections[0].tuneOff = true; roles(a, t1, r1);
        Doc b = nd; b.plan.sections[0].rhythmOff = true; roles(b, t2, r2);
        std::printf("      %s: tune %d rhythm %d; tune off: %d %d; rhythm off: %d %d\n", ei >= 0 ? ideaAt(nd.plan, ei).name.c_str() : "none", t0, r0, t1, r1, t2, r2);
        check(ei >= 0 && t0 && r0 && !t1 && r1 && t2 && !r2, "1.61 a full ensemble's tune or rhythm comes off (and the rest keeps playing)");
    }
}

// 1.72: half and double time, chord lengths dragged on the Podium, film-score reharmonizing
static void checks172() {
    {   // half / double time: the tune stays, the rhythm changes speed, the chords still fit, other sections untouched
        int changed = 0, tuneMoved = 0, outside = 0;
        for (int demo = 0; demo < 14; ++demo) {
            Doc d = demoDoc(demo); if (d.plan.sections.empty()) continue;
            const double a = d.song.barStart(d.plan.sections[0].startBar), b = d.song.barStart(d.plan.sections[0].endBar);
            const Arrangement A0 = arrangeDoc(d);
            for (int sp : {-1, 1}) {
                Doc e = d; e.plan.sections[0].speed = sp; e.plan.sections[0].percSpeed = sp;
                const Arrangement A1 = arrangeDoc(e);
                for (int p = 0; p < kParts; ++p) {
                    const Role r = A0.cells[0][(size_t) p].role;
                    int n0 = 0, n1 = 0, o0 = 0, o1 = 0;
                    for (auto& x : A0.parts[(size_t) p]) { n0 += x.start >= a && x.start < b; o0 += x.start >= b + 4; }
                    for (auto& x : A1.parts[(size_t) p]) { n1 += x.start >= a && x.start < b; o1 += x.start >= b + 4; }
                    const bool tune = r == Role::Melody || r == Role::Counter || r == Role::Countermelody || r == Role::SecondVoice || r == Role::AsWritten || r == Role::Colour;
                    if (tune && n0 != n1) ++tuneMoved;
                    if (!tune && n0 != n1) ++changed;
                    if (o0 != o1) ++outside;
                }
            }
        }
        std::printf("      1.72 speed: %d parts changed speed, %d tune parts moved, %d changed outside the section\n", changed, tuneMoved, outside);
        check(changed > 20 && tuneMoved == 0 && outside == 0, "1.72 half and double time: the rhythm changes speed, the tune and the other sections don't");
        check(speedFactor(-1) == 2.0 && speedFactor(1) == 0.5 && speedFactor(0) == 1.0, "1.72 the speeds");
    }
    {   // chord lengths: one chord over two, a line moved; kept through re-reading, bars added, transposing
        Doc d = demoDoc(3); Song& s = d.song; int i = -1;
        for (size_t k = 0; k + 1 < s.chords.size(); ++k) if (s.chords[k].bar == s.chords[k + 1].bar && s.chords[k].chord.valid() && s.chords[k + 1].chord.valid() && std::abs(s.chords[k].end - s.chords[k + 1].start) < 1e-3) { i = (int) k; break; }
        check(i >= 0, "1.72 a bar with two chords");
        if (i >= 0) {
            const ChordSpan A = s.chords[(size_t) i], B = s.chords[(size_t) i + 1];
            Song s1 = s; setChordBoundary(s1, (size_t) i, B.end);
            const ChordSpan* c = s1.chordAt(B.start + 0.1);
            check(c && c->chord == A.chord && std::abs(c->end - B.end) < 1e-3, "1.72 drag a chord over the next: it lasts the whole of both");
            Song s2 = s; setChordBoundary(s2, (size_t) i, A.end + 0.5);
            Song s3 = s2; analyse(s3); const ChordSpan* x = s3.chordAt(A.end + 0.4);
            check(x && x->chord == A.chord && std::abs(x->end - (A.end + 0.5)) < 1e-3, "1.72 a moved line stays after the chords are read again");
            Doc d4 = d; d4.song = s2; insertBars(d4, 0, 0, 1); const double L = s.barLen(0); const ChordSpan* y = d4.song.chordAt(A.end + 0.4 + L);
            check(y && std::abs(y->end - (A.end + 0.5 + L)) < 1e-3, "1.72 the moved line moves with bars added before it");
            Song s5 = s2; shiftSong(s5, 3); const ChordSpan* z = s5.chordAt(A.end + 0.4);
            check(z && z->chord.root == (A.chord.root + 3) % 12 && std::abs(z->end - (A.end + 0.5)) < 1e-3, "1.72 and is transposed with the song");
            Song s6 = s2; clearChordLengths(s6, 0, s6.bars); const ChordSpan* w = s6.chordAt(A.start + 0.01);
            check(w && std::abs(w->end - A.end) < 1e-3, "1.72 Batuta's chord lengths again");
        }
    }
    {   // film score: 64 moves, options for every feeling, applied exactly as shown, nothing outside the bars changes
        check(filmMoves().size() == 64, "1.72 the 64 film moves");
        int perMood[(int) Mood::Count] = {}, wrong = 0;
        for (int demo = 0; demo < 14; demo += 2) {
            Doc d = demoDoc(demo);
            for (int b = 0; b + 2 <= d.song.bars && b < 8; b += 2)
                for (int m = kFirstFilmMood; m < (int) Mood::Count; ++m)
                    for (auto& o : reharmonize(d.song, b, b + 2, (Mood) m, 4)) {
                        ++perMood[m];
                        Song s = d.song; applyReharm(s, o);
                        for (size_t i = 0; i < o.starts.size(); ++i) { const ChordSpan* c = s.chordAt(o.starts[i] + 1e-3); if (!(c && c->chord == o.chords[i] && std::abs(c->end - o.ends[i]) < 1e-3)) ++wrong; }
                    }
        }
        int few = 0; for (int m = kFirstFilmMood; m < (int) Mood::Count; ++m) few += perMood[m] < 10;
        check(wrong == 0, "1.72 a film move is applied exactly as shown");
        check(few == 0, "1.72 every film feeling finds moves that fit the tunes");
    }
}

// 1.72.1: your notes follow the chords you set; the last chord can be made longer; film moves start from your chord
static bool harm1721(LineRole r) { return r == LineRole::Harmony || r == LineRole::Bass || r == LineRole::Pad || r == LineRole::Other; }
// share of your harmony notes starting in [a,b) whose pitch class is in chord c (or its bass)
static double inChord1721(const Song& s, double a, double b, const orch::Chord& c, int& n) {
    auto pcs = orch::chordPcs(c); if (c.bass >= 0) pcs.push_back(c.bass); int in = 0; n = 0;
    for (auto& l : s.lines) if (harm1721(l.role)) for (auto& x : l.notes) if (x.start >= a - 1e-6 && x.start < b - 1e-6) { ++n; in += std::find(pcs.begin(), pcs.end(), x.pitch % 12) != pcs.end(); }
    return n ? (double) in / n : 1;
}
static std::vector<SNote> tune1721(const Song& s) { std::vector<SNote> v; for (auto& l : s.lines) if (!harm1721(l.role)) v.insert(v.end(), l.notes.begin(), l.notes.end()); return v; }
static bool sameTune1721(const Song& a, const Song& b) { auto x = tune1721(a), y = tune1721(b); if (x.size() != y.size()) return false; for (size_t i = 0; i < x.size(); ++i) if (x[i].pitch != y[i].pitch || std::abs(x[i].start - y[i].start) > 1e-6) return false; return true; }
// ---------------------------------------------------------------- 1.72.3 your notes name the chords
static Song song1723() {
    Song s; s.bars = 4;
    Line t; t.name = "Tune"; t.role = LineRole::Melody; Line c; c.name = "Chords"; c.role = LineRole::Harmony; Line b; b.name = "Bass"; b.role = LineRole::Bass;
    const int ch[4][3] = {{60, 64, 67}, {60, 65, 69}, {62, 67, 71}, {60, 64, 67}}, bs[4] = {36, 41, 43, 36}, mel[4] = {72, 77, 74, 72};
    for (int bar = 0; bar < 4; ++bar) {
        for (int k = 0; k < 3; ++k) c.notes.push_back({bar * 4.0, 3.98, ch[bar][k], 80, s.nextId++});
        b.notes.push_back({bar * 4.0, 3.98, bs[bar], 80, s.nextId++});
        t.notes.push_back({bar * 4.0, 1.98, mel[bar], 80, s.nextId++});
    }
    s.lines = {t, c, b}; analyse(s); return s;
}
static std::string nameAt1723(const Song& s, double beat) { const ChordSpan* x = s.chordAt(beat); return x ? orch::chordName(x->chord, false) : "-"; }
template <typename F> static void edit1723(Song& s, F f) { const Song before = s; f(s); for (auto& l : s.lines) std::sort(l.notes.begin(), l.notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; }); analyse(s); nameChordsFromNotes(s, before); }
static SNote* noteAt1723(Song& s, LineRole r, double beat, int pitch) { for (auto& l : s.lines) if (l.role == r) for (auto& n : l.notes) if (std::abs(n.start - beat) < 1e-6 && n.pitch == pitch) return &n; return nullptr; }
static void checks1723() {
    Song s0 = song1723();
    check(nameAt1723(s0, 0.5) == "C" && nameAt1723(s0, 4.5) == "F" && nameAt1723(s0, 8.5) == "G", "1.72.3 the test song reads C F G C (" + nameAt1723(s0, 0.5) + " " + nameAt1723(s0, 4.5) + " " + nameAt1723(s0, 8.5) + ")");
    {   // a chord set by a reharmonization (pinned), its notes moved to it; then the bass moved: the name follows
        Song s = s0; const auto before = s.chords; orch::Chord dm; parseChordName("Dm", dm);
        s.chordEdits[std::lround(4.0 * 1000)] = dm; analyse(s); fitNotesToChords(s, before, 4.0, 8.0); analyse(s);
        check(nameAt1723(s, 4.5) == "Dm", "1.72.3 the bar set to Dm (" + nameAt1723(s, 4.5) + ")");
        int bassP = -1; for (auto& l : s.lines) if (l.role == LineRole::Bass) for (auto& n : l.notes) if (std::abs(n.start - 4.0) < 1e-6) bassP = n.pitch;
        edit1723(s, [&] (Song& x) { if (auto* n = noteAt1723(x, LineRole::Bass, 4.0, bassP)) n->pitch = 41; });   // the bass to F
        check(nameAt1723(s, 4.5) == "Dm/F", "1.72.3 bass moved to F: Dm/F (" + nameAt1723(s, 4.5) + ")");
        edit1723(s, [&] (Song& x) { for (auto& l : x.lines) if (l.role == LineRole::Melody) for (auto& n : l.notes) if (std::abs(n.start - 4.0) < 1e-6) n.pitch += 2; });
        check(nameAt1723(s, 4.5) == "Dm/F", "1.72.3 a tune note moved: the chord stays (" + nameAt1723(s, 4.5) + ")");
    }
    {   // extensions: a 7th, a 4th, a 9th added inside the chord
        Song s = s0;
        edit1723(s, [&] (Song& x) { for (auto& l : x.lines) if (l.role == LineRole::Harmony) l.notes.push_back({0.0, 3.98, 71, 80, x.nextId++}); });
        check(nameAt1723(s, 0.5) == "Cmaj7", "1.72.3 B added to C: Cmaj7 (" + nameAt1723(s, 0.5) + ")");
        Song t = s0;
        edit1723(t, [&] (Song& x) { for (auto& l : x.lines) if (l.role == LineRole::Harmony) l.notes.push_back({0.0, 3.98, 65, 80, x.nextId++}); });
        check(nameAt1723(t, 0.5) == "Cadd11", "1.72.3 F added to C: Cadd11 (" + nameAt1723(t, 0.5) + ")");
        Song u = s0;
        edit1723(u, [&] (Song& x) { for (auto& l : x.lines) if (l.role == LineRole::Harmony) l.notes.push_back({0.0, 3.98, 74, 80, x.nextId++}); });
        check(nameAt1723(u, 0.5) == "Cadd9", "1.72.3 D added to C: Cadd9 (" + nameAt1723(u, 0.5) + ")");
        edit1723(u, [&] (Song& x) { for (auto& l : x.lines) if (l.role == LineRole::Harmony) l.notes.push_back({0.0, 3.98, 70, 80, x.nextId++}); });
        check(nameAt1723(u, 0.5) == "C9", "1.72.3 and B-flat too: C9 (" + nameAt1723(u, 0.5) + ")");
    }
    {   // the inside changed: G B D, the B down to B-flat: Gm
        Song s = s0;
        edit1723(s, [&] (Song& x) { if (auto* n = noteAt1723(x, LineRole::Harmony, 8.0, 71)) n->pitch = 70; });
        check(nameAt1723(s, 8.5) == "Gm", "1.72.3 G B D with B-flat: Gm (" + nameAt1723(s, 8.5) + ")");
        edit1723(s, [&] (Song& x) { if (auto* n = noteAt1723(x, LineRole::Bass, 12.0, 36)) n->pitch = 38; });
        check(nameAt1723(s, 12.5) == "C/D", "1.72.3 D under C E G: C/D (" + nameAt1723(s, 12.5) + ")");
        check(nameAt1723(s, 0.5) == "C" && nameAt1723(s, 4.5) == "F", "1.72.3 the other chords untouched");
    }
    {   // a note moved from one bar to the next: both chords named again
        Song s = s0;
        edit1723(s, [&] (Song& x) { if (auto* n = noteAt1723(x, LineRole::Harmony, 0.0, 67)) { n->start = 4.0; n->pitch = 72; } });
        check(nameAt1723(s, 4.5) == "F", "1.72.3 C into the F chord: still F (" + nameAt1723(s, 4.5) + ")");
    }
    // the demos: a tune note moved never renames a chord; nothing else changes when nothing of the harmony moved
    int ok = 0, n = 0;
    for (int demo = 0; demo < 14; ++demo) {
        Doc d = demoDoc(demo); Song s = d.song; const auto edits = s.chordEdits;
        edit1723(s, [&] (Song& x) { for (auto& l : x.lines) if (l.role == LineRole::Melody && !l.notes.empty()) { l.notes[l.notes.size() / 2].pitch += 1; break; } });
        ++n; ok += s.chordEdits == edits;
    }
    check(ok == n, "1.72.3 demos: a tune note moved renames no chord (" + std::to_string(ok) + "/" + std::to_string(n) + ")");
}
static void checks1721() {
    int tested = 0;
    for (int demo = 0; demo < 14; ++demo) {
        Doc d = demoDoc(demo); Song& s = d.song;
        int hn = 0; for (auto& l : s.lines) if (harm1721(l.role)) hn += (int) l.notes.size(); if (hn < 20) continue;
        ++tested;
        // 1: correct a chord (as the Podium does): your notes under it move to it
        size_t k = 0; for (size_t i = 2; i < s.chords.size(); ++i) if (s.chords[i].chord.valid() && s.chords[i].end - s.chords[i].start >= 2) { k = i; break; }
        const ChordSpan C = s.chords[k];
        orch::Chord nc = C.chord; nc.root = (nc.root + 3) % 12; nc.bass = -1;
        { Song t = s; const auto before = t.chords; t.chordEdits[std::lround(C.start * 1000)] = nc; analyse(t); fitNotesToChords(t, before, C.start, C.end); analyse(t);
          int n; const double f = inChord1721(t, C.start, C.end, nc, n);
          check(n == 0 || f >= 0.999, "demo " + std::to_string(demo) + " your notes move to the corrected chord");
          check(t.chordAt(C.start + 0.01)->chord == nc, "demo " + std::to_string(demo) + " the chord stays the one you chose");
          check(sameTune1721(s, t), "demo " + std::to_string(demo) + " the tune is untouched");
          int nb = 0; const double fb = inChord1721(t, 0, C.start, orch::Chord(), nb); (void) fb;
          bool outside = true; for (size_t li = 0; li < s.lines.size(); ++li) for (auto& x : s.lines[li].notes) if (x.start + x.len <= C.start - 1e-6 || x.start >= C.end + 1e-6) { bool f2 = false; for (auto& y : t.lines[li].notes) f2 |= y.pitch == x.pitch && std::abs(y.start - x.start) < 1e-6; outside &= f2; }
          check(outside, "demo " + std::to_string(demo) + " notes outside that chord untouched"); }
        // 2: a reharmonization: your notes follow every new chord
        { auto opts = reharmonize(s, 4, 6, Mood::Darker, 1);
          if (!opts.empty()) { Song t = s; applyReharm(t, opts[0]); int bad = 0;
            for (size_t i = 0; i < opts[0].starts.size(); ++i) { const ChordSpan* x = t.chordAt(opts[0].starts[i] + 1e-3); if (!x) continue; int n; if (inChord1721(t, x->start, x->end, x->chord, n) < 0.999 && n > 0) ++bad; }
            check(bad == 0, "demo " + std::to_string(demo) + " your notes follow a reharmonization (" + opts[0].label + ")"); check(sameTune1721(s, t), "demo " + std::to_string(demo) + " reharmonized: the tune untouched"); } }
        // 3: drag one chord over the next: your notes of the second become the first's, held
        { int i = -1; for (size_t q = 0; q + 1 < s.chords.size(); ++q) if (s.chords[q].chord.valid() && s.chords[q + 1].chord.valid() && std::abs(s.chords[q].end - s.chords[q + 1].start) < 1e-3 && !(s.chords[q].chord == s.chords[q + 1].chord) && s.chords[q].chord.root != s.chords[q + 1].chord.root) { i = (int) q; break; }
          if (i >= 0) { const ChordSpan A = s.chords[(size_t) i], B = s.chords[(size_t) i + 1]; Song t = s; int before = 0, after = 0;
            for (auto& l : s.lines) if (harm1721(l.role)) for (auto& x : l.notes) before += x.start < B.end && x.start + x.len > A.start;
            setChordBoundary(t, (size_t) i, B.end);
            for (auto& l : t.lines) if (harm1721(l.role)) for (auto& x : l.notes) after += x.start < B.end && x.start + x.len > A.start;
            int n; const double f = inChord1721(t, B.start, B.end, A.chord, n);
            check(n == 0 || f >= 0.999, "demo " + std::to_string(demo) + " dragged over: your notes there play the longer chord");
            check(after <= before, "demo " + std::to_string(demo) + " held notes joined, never more notes"); } }
        // 4: the last chord made longer: bars added, your notes held
        { Doc e = d; const size_t L = e.song.chords.size() - 1; const ChordSpan last = e.song.chords[L]; const double len0 = e.song.length(); const int bars0 = e.song.bars;
          const double to = len0 + e.song.barLen(e.song.bars - 1);
          check(setChordEnd(e, L, to), "demo " + std::to_string(demo) + " drag the last chord past the end");
          const ChordSpan* x = e.song.chordAt(to - 0.01);
          check(e.song.bars == bars0 + 1 && x && x->chord == last.chord && std::abs(x->end - to) < 1e-3, "demo " + std::to_string(demo) + " a bar added, the last chord lasts into it");
          int held = 0; for (auto& l : e.song.lines) if (harm1721(l.role)) for (auto& n2 : l.notes) held += std::abs(n2.start + n2.len - to) < 1e-3;
          check(held > 0 || [&]{ int k2 = 0; for (auto& l : d.song.lines) if (harm1721(l.role)) for (auto& n2 : l.notes) k2 += std::abs(n2.start + n2.len - len0) <= 0.25; return k2 == 0; }(), "demo " + std::to_string(demo) + " your notes held to the new end (" + std::to_string(held) + ")");
          Doc f = d; setChordEnd(f, L, last.end - 1.0); const ChordSpan* y = f.song.chordAt(last.start + 0.01);
          bool cut = true; for (auto& l : f.song.lines) if (harm1721(l.role)) for (auto& n2 : l.notes) cut &= n2.start + n2.len <= last.end - 1.0 + 1e-6 || n2.start < last.start - 1e-6;
          check(y && std::abs(y->end - (last.end - 1.0)) < 1e-3 && cut, "demo " + std::to_string(demo) + " the last chord shorter: your notes cut there"); }
        // 5: film moves start from your chord
        { int moved = 0, kept = 0; for (int m = kFirstFilmMood; m < (int) Mood::Count; ++m) for (auto& o : reharmonize(s, 4, 6, (Mood) m, 4)) { ++moved; const ChordSpan* f0 = s.chordAt(s.barStart(4) + 1e-3); kept += f0 && o.chords[0] == f0->chord; }
          check(moved == 0 || kept == moved, "demo " + std::to_string(demo) + " film moves keep your first chord (" + std::to_string(kept) + " of " + std::to_string(moved) + ")"); }
    }
    check(tested >= 6, "tested on " + std::to_string(tested) + " demos");
    }
int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "182") { checks182(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "181") { checks181(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "180") { checks180(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "179") { checks179(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "178") { checks178(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "1771") { checks1771(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "177") { checks177(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "176") { checks176(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "1751") { checks1751(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "175") { checks175(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "174") { checks174(); checks174arts(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "173") { checks173(); checks173maps(); checks186maps(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "1727") { checks1727(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    if (argc > 1 && std::string(argv[1]) == "161") { checks161(); std::printf("%d failed\n", failures); return failures ? 1 : 0; }
    Doc d = byPart(defaultDoc());
    std::string ch; for (auto& c : d.song.chords) ch += c.name + " ";
    std::printf("      chords: %s\n", ch.c_str());
    std::printf("      demo: %d bars, %.0f beats = %d:%02d at %.0f BPM; keys:", d.song.bars, d.song.length(), (int) (d.song.length() * 60 / d.song.bpm) / 60, (int) (d.song.length() * 60 / d.song.bpm) % 60, d.song.bpm);
    for (auto& k : d.song.keys) std::printf(" [%d-%d %s]", k.startBar + 1, k.endBar, keyText(k.tonic, k.mode).c_str());
    std::printf("\n");
    check(!d.song.keys.empty() && d.song.keys[0].tonic == 5, "test song key: " + keyText(d.song.keys[0].tonic, d.song.keys[0].mode));
    check(d.song.chords.size() >= 16, "test song: chords found (" + std::to_string(d.song.chords.size()) + ")");
    std::string secs; for (auto& s : d.plan.sections) secs += s.name + "(" + std::to_string(s.startBar + 1) + "-" + std::to_string(s.endBar) + ") ";
    std::printf("      sections: %s\n", secs.c_str());
    check(d.plan.sections.size() >= 3, "sections proposed");
    auto A = arrange(d.song, d.plan);
    int playing = 0; bool inRange = true; std::set<int> arts;
    for (int p = 0; p < kParts; ++p) {
        if (!A.parts[(size_t) p].empty()) ++playing;
        for (auto& n : A.parts[(size_t) p]) { inRange &= n.pitch >= part(p).low && n.pitch <= part(p).high; arts.insert((int) n.art); }
    }
    std::printf("      %d parts play; articulations used:", playing); for (int a : arts) std::printf(" %s", artName((Art) a)); std::printf("\n");
    check(playing >= 10, "the arrangement gives most parts something to play");
    check(inRange, "every note inside its instrument's range");
    check(arts.count((int) Art::Spiccato) && arts.count((int) Art::Legato), "spiccato and legato chosen automatically where they fit");
    // colours change the music
    auto W = arrange(d.song, d.plan, Colour::Warm);
    check(W.parts[Fl].empty() && !W.parts[Hn].empty(), "Warm: flutes rest, horns play");
    // key switches
    const auto maps = presetMaps();
    auto sc = scoreFor(d, A, V2, maps);
    int ks = 0; for (auto& e : sc.events) ks += e.kind == (uint8_t) EvKind::Switch;
    check(ks > 0 && sc.events.front().kind != (uint8_t) EvKind::Note, "violins II get key switches before their notes (" + std::to_string(ks) + ")");
    // live: a held D minor chord, arpeggio in the epic ostinato section
    auto r = liveRecipe(d.song, livePlan(d.plan, d.song), 0, V2, {50, 53, 57}, 100);   // the LIVE column: Epic ostinato
    std::printf("      live Dm, violins II: %s, %s, %d notes\n", figureName(r.figure), artName(r.art), (int) r.pitches.size());
    check(r.playing && r.art == Art::Spiccato, "live: violins II play the ostinato spiccato");
    // ---- 0.3: shapes, pianos, drums, free slots, bars you edited
    {
        std::map<Shape, int> kinds; int total = 0;
        for (int p = 0; p < kParts; ++p) for (auto& m : A.shapes[(size_t) p]) { kinds[m.kind]++; ++total; }
        std::printf("      shapes:"); for (auto& [k, n] : kinds) std::printf(" %s x%d", shapeMark(k), n); std::printf("\n");
        check(total > 10 && kinds.size() >= 3, "Batuta writes several kinds of shapes by itself");
        // a swell really moves the mod wheel inside its bar
        const ShapeMark* sw = nullptr; int swPart = -1;
        for (int p = 0; p < kParts && !sw; ++p) for (auto& m : A.shapes[(size_t) p]) if (m.kind == Shape::Swell) { sw = &m; swPart = p; break; }
        if (sw) {
            const float a = dynamicsAt(d, A, swPart, sw->start + 0.01), mid = dynamicsAt(d, A, swPart, (sw->start + sw->end) / 2), z = dynamicsAt(d, A, swPart, sw->end - 0.05);
            std::printf("      swell on %s: %.2f -> %.2f -> %.2f\n", part(swPart).name, a, mid, z);
            check(mid > a + 0.06f && mid > z + 0.06f, "a swell rises and falls inside the bar (gently)");
            auto sc2 = scoreFor(d, A, swPart, maps);
            int inside = 0; for (auto& e : sc2.events) inside += e.kind == (uint8_t) EvKind::CC && e.data1 == 1 && e.start > sw->start && e.start < sw->end;
            check(inside >= 6, "the swell is sent as mod wheel (CC1) moves (" + std::to_string(inside) + ")");
        } else check(false, "a swell somewhere");
        Doc off = d; off.plan.shapes.mode = 0; auto O = arrange(off.song, off.plan);
        int n0 = 0; for (auto& v : O.shapes) n0 += (int) v.size();
        check(n0 == 0, "Shapes off: none written");
        // pianos and drums
        Doc ep = d; for (auto& sec : ep.plan.sections) sec.idea = 1;   // a driving idea
        auto E = arrange(ep.song, ep.plan, Colour::Epic);
        std::printf("      Epic: piano 1 %d, piano 2 %d, bass drum %d, snare %d, cymbals %d, toms %d notes\n", (int) E.parts[Pn1].size(), (int) E.parts[Pn2].size(),
                    (int) E.parts[Bd].size(), (int) E.parts[Sn].size(), (int) E.parts[Cy].size(), (int) E.parts[Tm].size());
        // the pianos play like pianists: two hands, the pedal
        check(A.parts[Pn1].empty() && A.parts[Pn2].empty(), "1.2: the pianos stay silent when the idea doesn't name them");
        Doc pd = d; for (auto& sec : pd.plan.sections) { sec.cells[Pn1].role = Role::Harmony; sec.cells[Pn2].role = Role::Harmony; }
        const auto PA = arrange(pd.song, pd.plan);
        int low = 0, high = 0; for (auto& n : PA.parts[Pn1]) { low += n.pitch < 50; high += n.pitch >= 60; }
        std::printf("      piano 1: %d notes, %d in the left hand, %d in the right; piano 2: %d notes\n", (int) PA.parts[Pn1].size(), low, high, (int) PA.parts[Pn2].size());
        check(low > 10 && high > 20, "Piano 1 plays with two hands (bass and chords)");
        check(!PA.parts[Pn2].empty(), "Piano 2 plays its own piano part");
        auto sp = scoreFor(pd, PA, Pn1, maps); int ped = 0; for (auto& e : sp.events) ped += e.kind == (uint8_t) EvKind::CC && e.data1 == 64;
        check(ped >= 16, "the piano gets its sustain pedal (CC64) at the chord changes (" + std::to_string(ped) + ")");
        { Doc w = d; w.plan.sections[0].cells[Pn2].role = Role::AsWritten; auto W2 = arrange(w.song, w.plan); int n2 = 0; for (auto& n : W2.parts[Pn2]) n2 += n.start < w.song.barStart(w.plan.sections[0].endBar); check(n2 >= 8, "Piano 2 can still play your sketch as written"); }
        check(!E.parts[Bd].empty() && !E.parts[Sn].empty() && !E.parts[Cy].empty() && !E.parts[Tm].empty(), "Epic: bass drum, snare, cymbals and toms play");
        bool gm = true; for (auto& n : E.parts[Bd]) gm &= n.pitch == 36 || n.pitch == 35;
        check(gm, "the bass drum plays General MIDI kick notes");
        auto mine = maps; for (auto& mm : mine) if (mm.id == "gm-bassdrum") mm.value[(size_t) Art::Hit] = 24;
        auto sb = scoreFor(ep, E, Bd, mine); bool c0 = false; for (auto& e : sb.events) c0 |= e.kind == (uint8_t) EvKind::Note && e.data1 == 24;
        check(c0, "a drum map can send its own key (kick on C0 instead of C1)");
        {   // 1.69.9: a library that has the violins an octave lower: the lowest key you choose moves every note there
            Output x; x.part = V1; const int lo = part(V1).low;
            x.lowNote = lo - 12; check(x.libOctaves() == -1 && x.fitNote(lo) == lo - 12 && x.fitNote(lo + 19) == lo + 7, "the violins' lowest key an octave down: every note an octave down (the same music)");
            x.lowNote = lo + 12; check(x.libOctaves() == 1 && x.fitNote(lo + 5) == lo + 17, "an octave up: every note an octave up");
            x.lowNote = lo + 2; check(x.libOctaves() == 0 && x.fitNote(lo) == lo + 12, "a library missing its two lowest notes: no move, those notes go up an octave (as before)");
            x.lowNote = -1; x.highNote = part(V1).high - 12; check(x.libOctaves() == -1, "the highest key an octave down: every note an octave down");
            x.highNote = -1; x.lowNote = lo - 12; x.octShift = 1; check(x.fitNote(lo) == lo + 12, "the octave menu, when you choose one, wins");
            Output dr; dr.part = Bd; dr.lowNote = 12; check(dr.libOctaves() == 0, "drums: their keys are chosen one by one, no move");
            {   // 1.69.14 (your BBC ranges): a range you set a few keys off the instrument's is a range, not an octave move
                Output hn; hn.part = Hn; hn.lowNote = 28; hn.highNote = 77;
                Output tb; tb.part = Tb; tb.lowNote = 31; tb.highNote = 74;
                Output ti; ti.part = Ti; ti.lowNote = 48; ti.highNote = 74;
                Output h6; h6.part = Hn; h6.lowNote = part(Hn).low + 6;
                Output both; both.part = V1; both.lowNote = part(V1).low - 12; both.highNote = part(V1).high - 12;
                check(hn.libOctaves() == 0 && tb.libOctaves() == 0 && ti.libOctaves() == 0 && h6.libOctaves() == 0 && both.libOctaves() == -1 && hn.fitNote(60) == 60 && h6.fitNote(part(Hn).low) == part(Hn).low + 12,
                      "your horn (28-77), trombone (31-74), timpani (48-74) ranges: no octave move, notes kept inside; six keys off: a range; both keys an octave down: an octave down");
            }
        }
        {   // 1.69.15: a note you stretch past the end of a section rings on into the next one, whole (nothing cuts it there)
            Doc hd2 = demoDoc(9); const int endA = hd2.plan.sections[0].endBar;
            BarEdit he; he.part = Hn; he.bar = endA - 1; he.notes = true; he.list.push_back(ENote {0.0, 12.0, 65, 90}); hd2.plan.edits.push_back(he);
            auto HA = arrangeDoc(hd2); auto hsc = scoreFor(hd2, HA, outputOfPart(hd2, Hn), presetMaps());
            double longest = 0; for (auto& ev : hsc.events) if (ev.kind == (uint8_t) EvKind::Note && !ev.sw && ev.data1 == 65) longest = std::max(longest, ev.len);
            check(longest > 11.5, "a horn note stretched 12 beats from the section's last bar rings on into the next section, whole (" + std::to_string(longest) + " beats)");
        }
        {   // 1.69.15 (your report of 1 Dec, 20:10): the timpani with a key-per-articulation map (a drum map) keep their notes
            Doc tdoc = demoDoc(9);
            for (auto& sc : tdoc.plan.sections) { sc.cells[Ti].role = Role::Harmony; sc.cells[Ti].figure = Figure::Cascade; sc.cells[Ti].art = Art::Hit; }
            auto tmaps = presetMaps();
            ArtMap tm; tm.id = "mine-timp"; tm.by = SwitchBy::Note; tm.value.fill(-1); tm.value[(size_t) Art::Hit] = 0; tm.value[(size_t) Art::Roll] = 1; tmaps.push_back(tm);
            const int to = outputOfPart(tdoc, Ti); outputAt(tdoc, to).mapId = "mine-timp";
            auto TA = arrangeDoc(tdoc); auto tsc = scoreFor(tdoc, TA, to, tmaps);
            std::set<int> tk; for (auto& e : tsc.events) if (e.kind == (uint8_t) EvKind::Note && !e.sw) tk.insert(e.data1);
            check(tk.size() >= 4 && tk.count(0) == 0 && tk.count(1) == 0, "the timpani's cascade with a drum-style map: its own notes (" + std::to_string(tk.size()) + " keys), not the map's one key");
        }
        {   // 1.69.14: the horns' range you set in Backstage is the range Batuta writes and plays for: high keys don't fold an octave down
            Doc hd = defaultDoc();
            Idea mi = builtInIdeas()[0]; mi.name = "Horn tune"; mi.mine = true; mi.family = "Mine"; mi.layers.clear();
            { Layer l; l.name = "Tune"; l.role = Role::Melody; l.figure = Figure::Line; l.parts = {Hn}; mi.layers.push_back(l); }
            hd.plan.mine = {mi};
            for (auto& sc : hd.plan.sections) { sc.idea = (int) builtInIdeas().size(); sc.lead = -1; sc.perc = -1; }
            const int ho = outputOfPart(hd, Hn);
            auto line = [&] () { arrangeDoc(hd); std::vector<int> v; for (int k : {84, 88, 89, 91, 93, 96}) { auto r = liveRecipe(hd.song, hd.plan, 0, Hn, {k}, 90, 1.0f, 2, -1, {k}); v.push_back(r.pitches.empty() ? -1 : r.pitches[0]); } return v; };
            const auto own = line();
            outputAt(hd, ho).lowNote = 28; outputAt(hd, ho).highNote = 89;
            const auto wide = line();
            bool rising = true; for (size_t i = 1; i < wide.size(); ++i) rising &= wide[i] > wide[i - 1];
            check(own[3] < own[2] && rising && wide.back() > part(Hn).low, "the horn with your range up to 89: a rising tune keeps rising (with Batuta's own range it fell an octave at the top)");
            outputAt(hd, ho).lowNote = outputAt(hd, ho).highNote = -1; arrangeDoc(hd);
        }
        {   // 1.69.13: a held chord that stays the same over three bars is one long note (struck once), the tune untouched
            Doc td = defaultDoc(); Song& so = td.song; so.bars = 8;
            Line c {"Chords", LineRole::Harmony, {}, true}, b {"Bass", LineRole::Bass, {}, true}, t {"Tune", LineRole::Melody, {}, true};
            int id = 1; const int roots[8] = {0, 0, 0, 5, 7, 7, 0, 0};
            for (int bar = 0; bar < 8; ++bar) {
                const double st = so.barStart(bar), len = so.barLen(bar); const int r = roots[bar];
                for (int k : {60 + r, 64 + r, 67 + r}) c.notes.push_back(SNote {st, len * 0.98, k, 80, id++});
                b.notes.push_back(SNote {st, len * 0.98, 36 + r, 85, id++});
                t.notes.push_back(SNote {st, len / 2, 76, 90, id++}); t.notes.push_back(SNote {st + len / 2, len / 2, 76, 90, id++});
            }
            so.lines = {t, c, b}; so.nextId = id; analyse(so);
            Idea mi = builtInIdeas()[0]; mi.name = "Pads"; mi.mine = true; mi.family = "Mine"; mi.layers.clear();
            { Layer l; l.name = "Chords"; l.role = Role::Pad; l.figure = Figure::Sustain; l.parts = {V1, V2, Va}; mi.layers.push_back(l); }
            { Layer l; l.name = "Bass"; l.role = Role::Bass; l.figure = Figure::Sustain; l.parts = {Vc, Cb}; mi.layers.push_back(l); }
            { Layer l; l.name = "Tune"; l.role = Role::Melody; l.figure = Figure::Line; l.parts = {Fl}; mi.layers.push_back(l); }
            td.plan.mine = {mi};
            Section sec; sec.name = "A"; sec.startBar = 0; sec.endBar = 8; sec.idea = (int) builtInIdeas().size(); sec.lead = -1; sec.perc = -1;
            td.plan.sections = {sec};
            auto TA = arrangeDoc(td);
            const double bl = so.barLen(0);
            auto startsIn = [&] (int p, int bar) { int n = 0; for (auto& x : TA.parts[(size_t) p]) n += x.start >= bar * bl - 1e-6 && x.start < (bar + 1) * bl - 1e-6; return n; };
            bool longOne = false; for (auto& x : TA.parts[Va]) longOne |= x.start < 1e-6 && x.len > 2.9 * bl;
            check(startsIn(Va, 1) == 0 && startsIn(Va, 2) == 0 && startsIn(Vc, 1) == 0 && longOne && startsIn(Va, 3) > 0 && startsIn(Fl, 1) == 2,
                  "the same chord for three bars: the violas and cellos hold it once (no new attack in bars 2 and 3), struck again when it changes; the tune repeats its notes");
        }
        {   // 1.69.11 (your report of 1 Dec): an ensemble with one instrument off, the timpani on the rhythm: no other player takes the
            // stabs; and an instrument you rest yourself never covers another's job
            Doc cd = demoDoc(9); const int nb = (int) builtInIdeas().size();
            Idea mi = builtInIdeas()[0]; mi.name = "Strings held"; mi.mine = true; mi.family = "Mine"; mi.layers.clear();
            { Layer l; l.name = "Chords"; l.role = Role::Pad; l.figure = Figure::Sustain; l.parts = {V1, V2, Va}; mi.layers.push_back(l); }
            { Layer l; l.name = "Bass"; l.role = Role::Bass; l.figure = Figure::Sustain; l.parts = {Vc, Cb}; mi.layers.push_back(l); }
            cd.plan.mine = {mi};
            for (auto& sc : cd.plan.sections) { sc.idea = nb; sc.lead = -1; sc.perc = -1; sc.cells[Ti].role = Role::Rhythm; }
            cd.plan.partOn[Fr2] = false;
            auto CA = arrangeDoc(cd);
            int others = 0; std::string who; for (int q = 0; q < kParts; ++q) if (q != Ti && !isDrum(q) && CA.cells[0][(size_t) q].role == Role::Rhythm) { ++others; who += part(q).name; }
            check(others == 0, "the timpani on the rhythm, one instrument off: nobody else takes the stabs " + who);
            Doc rd2 = cd; rd2.plan.partOn[Vc] = rd2.plan.partOn[Cb] = false; for (auto& sc : rd2.plan.sections) sc.cells[Bn].role = Role::Rest;
            auto RA = arrangeDoc(rd2); int bassBy = -1; for (int q = 0; q < kParts; ++q) if (CA.cells.size() && RA.cells[0][(size_t) q].role == Role::Bass) bassBy = q;
            check(RA.cells[0][Bn].role == Role::Rest && bassBy >= 0, "cellos and basses off: another player takes the bass, never the bassoon you rested (" + std::string(bassBy >= 0 ? part(bassBy).name : "nobody") + ")");
        }
        {   // 1.69.11: As is with Divisi: Off, one note of your chord per section; a3, up to three of your keys (the bass instruments too)
            int ai = -1; for (int i = 0; i < (int) builtInIdeas().size(); ++i) if (builtInIdeas()[(size_t) i].name == "As is: violas and cellos sustain") ai = i;
            Doc ad = demoDoc(9); for (auto& sc : ad.plan.sections) { sc.idea = ai; sc.lead = -1; sc.perc = -1; }
            auto most = [&] (const Arrangement& X, int p) { std::map<long, int> at; int m = 0; for (auto& n : X.parts[(size_t) p]) m = std::max(m, ++at[std::lround(n.start * 100)]); return m; };
            auto A0 = arrangeDoc(ad); const int off = most(A0, Va);
            ad.plan.divisi[Va] = 3; ad.plan.divisi[Vc] = 3; auto A3 = arrangeDoc(ad);
            check(ai >= 0 && off == 1 && most(A3, Va) >= 2 && most(A3, Va) <= 3 && most(A3, Vc) >= 2 && most(A3, Vc) <= 3,
                  "As is: Divisi Off, one note per section; a3, up to three of your keys on the violas and the cellos (" + std::to_string(off) + ", " + std::to_string(most(A3, Va)) + ", " + std::to_string(most(A3, Vc)) + ")");
            Doc l3 = ad; for (auto& sc : l3.plan.sections) sc.idea = ai;
            const auto lr = liveRecipe(l3.song, l3.plan, 0, Va, {50, 54, 57}, 90, 1.0f, 0, -1, {});
            const auto lb = liveRecipe(l3.song, l3.plan, 0, Vc, {50, 54, 57}, 90, 1.0f, 0, -1, {});
            check(lr.pitches.size() == 3 && lb.pitches.size() == 3, "live, As is with a3: the violas and the cellos play the three keys you hold (" + std::to_string(lr.pitches.size()) + ", " + std::to_string(lb.pitches.size()) + ")");
        }
        {   // 1.69.10: every percussion instrument of the section plays the three keys you choose (Notes it plays), with its key map or without
            const auto& cat = percCatalog(); const auto mp = presetMaps(); int good = 0, n = 0; std::string bad;
            for (size_t k = 0; k < cat.size(); ++k) {
                if (percIsWind((int) k) || cat[k].tuned) continue;
                Doc pd = demoDoc(9); const int o = percOutput(pd, (int) k); if (o < 0) continue;
                PercCell pc; pc.mode = 1; pc.figure = Figure::Pulse; pc.rate = Rate::Eighth; pc.level = 3;
                for (auto& sc : pd.plan.sections) { sc.percCells.clear(); sc.percCells[(int) k] = pc; }
                outputAt(pd, o).drumNotes = {{20, 21, 22}};
                for (const char* m : {"ni-ss-perc-keys", ""}) {
                    outputAt(pd, o).mapId = m; ++n;
                    auto PA = arrangeDoc(pd); auto sc = scoreFor(pd, PA, o, mp); int in = 0, out = 0;
                    for (auto& e : sc.events) if (e.kind == (uint8_t) EvKind::Note && !e.sw) { if (e.data1 >= 20 && e.data1 <= 22) ++in; else ++out; }
                    if (in > 0 && out == 0) ++good; else bad += std::string(cat[k].name) + " ";
                }
            }
            check(n >= 40 && good == n, "every percussion instrument plays on the keys you choose, with its key map or without (" + std::to_string(good) + " of " + std::to_string(n) + ") " + bad);
        }
        {   // 1.69.9: the note you choose for the kick (Console > Notes it plays) is the one sent, in every octave, map or not
            std::printf("      bass drum map: %s\n", outputAt(ep, Bd).mapId.c_str());
            for (int want : {26, 38, 50, 62}) {
                Doc k = ep; outputAt(k, Bd).drumNotes = {{want, want, want}};
                auto sk = scoreFor(k, E, Bd, maps); int got = 0, other = 0;
                for (auto& e : sk.events) if (e.kind == (uint8_t) EvKind::Note && !e.sw) { if (e.data1 == want) ++got; else ++other; }
                check(got > 0 && other == 0, "the kick on your note " + std::to_string(want) + " (" + std::to_string(got) + " sent, " + std::to_string(other) + " on other keys)");
            }
        }
        std::set<int> drumArts; for (int dp : {Bd, Sn, Cy}) for (auto& n : E.parts[(size_t) dp]) drumArts.insert((int) n.art);
        std::printf("      drum articulations:"); for (int a : drumArts) std::printf(" %s", artName((Art) a)); std::printf("\n");
        check(drumArts.count((int) Art::Roll) && drumArts.count((int) Art::Hit), "the drums use hits and rolls (and accents, flams) by themselves");
        auto ss = scoreFor(ep, E, Sn, maps); int fast = 0; for (size_t i = 1; i < ss.events.size(); ++i) fast += ss.events[i].kind == 0 && ss.events[i - 1].kind == 0 && ss.events[i].start - ss.events[i - 1].start < 0.13;
        check(fast > 8, "no roll key in the kit: the snare roll is played as fast hits");
        auto rollMap = maps; for (auto& mm : rollMap) if (mm.id == "gm-snare") mm.value[(size_t) Art::Roll] = 40;
        auto sr = scoreFor(ep, E, Sn, rollMap); bool rk = false; int ccs = 0; for (auto& e : sr.events) { rk |= e.kind == 0 && e.data1 == 40; ccs += e.kind == 1 && e.data1 == 1; }
        check(rk && ccs > 4, "with a roll key, the roll is one held note shaped by the mod wheel");
        setFreeSlot(0, 1); check(std::string(part(Fr1).name) == "Choir", "a free slot can be a choir");
        setFreeSlot(0, 0);
        // a bar you edited is kept and its articulation is yours
        Doc ed = d; BarEdit be; be.part = V1; be.bar = 2; be.notes = true; be.list = {{0, 1, 74, 100, Art::Marcato}, {1, 1, 76, 90, Art::Auto}};
        be.shape = Shape::Sfz; ed.plan.setEdit(be);
        auto B = arrange(ed.song, ed.plan);
        int inBar = 0; Art first = Art::Auto; const double bs = ed.song.barStart(2), be2 = ed.song.barStart(3);
        for (auto& n : B.parts[V1]) if (n.start >= bs - 1e-6 && n.start < be2 - 1e-6) { if (!inBar) first = n.art; ++inBar; }
        check(inBar == 2 && first == Art::Marcato, "your notes replace Batuta's in that bar, with your articulation");
        const ShapeMark* m = shapeAt(B, V1, bs + 0.1);
        check(m && m->mine && m->kind == Shape::Sfz, "your shape for the bar wins");
        ed.plan.sections[0].idea = 5; auto B2 = arrange(ed.song, ed.plan);
        int kept = 0; for (auto& n : B2.parts[V1]) kept += n.start >= bs - 1e-6 && n.start < be2 - 1e-6;
        check(kept == 2, "your bar stays when the idea changes");
    }
    // ---- 0.5: how long a section lasts, and sections that build
    {
        Doc L = d; L.plan.sections = proposeSections(L.song);   // 4-bar sections, as Batuta finds them
        const int n0 = (int) L.plan.sections.size();
        setSectionLength(L.plan, L.song, 0, 12);
        std::string secs; for (auto& x : L.plan.sections) secs += x.name + "(" + std::to_string(x.startBar + 1) + "-" + std::to_string(x.endBar) + ") ";
        std::printf("      A for 12 bars: %s\n", secs.c_str());
        check(L.plan.sections[0].endBar == 12 && L.plan.sections[1].startBar == 12 && (int) L.plan.sections.size() <= n0, "a section can last 12 bars (the next ones move)");
        setSectionLength(L.plan, L.song, 0, 2);
        check(L.plan.sections[0].endBar == 2 && L.plan.sections[1].startBar == 2, "and 2 bars (the next one starts earlier)");
        Doc B = d; B.plan.sections = proposeSections(B.song); setSectionLength(B.plan, B.song, 0, 8);
        for (auto& x : B.plan.sections) x.idea = 1;
        B.plan.sections[0].build = 2;
        auto AB = arrange(B.song, B.plan);
        auto count = [&] (double a, double z) { int n = 0, v = 0; for (auto& part : AB.parts) for (auto& x : part) if (x.start >= a && x.start < z) { ++n; v += x.vel; } return std::make_pair(n, n ? v / n : 0); };
        const auto first = count(0, B.song.barStart(2)), last = count(B.song.barStart(6), B.song.barStart(8));
        std::printf("      building A: bars 1-2 %d notes (velocity %d), bars 7-8 %d notes (velocity %d)\n", first.first, first.second, last.first, last.second);
        check(last.first > first.first * 1.3 && last.second > first.second, "a building section starts thinner and softer and ends fuller and louder");
        const float d0 = dynamicsAt(B, AB, V1, 0.5), d1 = dynamicsAt(B, AB, V1, B.song.barStart(7) + 0.5);
        std::printf("      building A dynamics: bar 1 %.2f, bar 8 %.2f\n", d0, d1);
        check(d1 > d0 + 0.15f, "its dynamics rise across all 8 bars");
        int snareEarly = 0; for (auto& x : AB.parts[Sn]) snareEarly += x.start < B.song.barStart(5);
        check(snareEarly == 0, "the drums wait for the end of the build");
    }
    // ---- 0.6: legato timing, velocity, export
    {
        Doc c = d; c.outputs[V1].mapId = "css-strings";
        c.plan.earlyLegato = 0;   // "I write legato early" off: Batuta sends legato notes early itself
        auto AC = arrange(c.song, c.plan);
        auto sc = scoreFor(c, AC, V1, maps);
        // pair each legato note event with its arranged note
        int legatoNotes = 0, early = 0, overlaps = 0, keptVel = 0, fromSketch = 0; double maxEarlyMs = 0;
        std::vector<const Event*> nv; for (auto& e : sc.events) if (e.kind == (uint8_t) EvKind::Note) nv.push_back(&e);
        for (auto& n : AC.parts[V1]) {
            if (n.art != Art::Legato) continue;
            ++legatoNotes;
            const Event* best = nullptr;   // its event: the latest one of that pitch at or before it (not an earlier note of the same pitch)
            for (auto* e : nv) if (e->data1 == n.pitch && e->start <= n.start + 1e-6 && e->start > n.start - 1.0) best = e;
            if (const Event* e = best) {
                const double ms = (n.start - e->start) * 60000.0 / c.song.bpm;
                if (ms > 1) { ++early; maxEarlyMs = std::max(maxEarlyMs, ms); }
                if (n.srcVel >= 0) { ++fromSketch; if (e->data2 == n.srcVel) ++keptVel; }
            }
        }
        for (size_t i = 0; i + 1 < nv.size(); ++i) if (nv[i]->start + nv[i]->len > nv[i + 1]->start + 1e-6 && nv[i + 1]->start > nv[i]->start + 1e-3) ++overlaps;
        std::printf("      CSS violins I: %d legato notes, %d sent early (up to %.0f ms), %d overlapping, %d keep the sketch's velocity\n", legatoNotes, early, maxEarlyMs, overlaps, keptVel);
        check(legatoNotes > 4 && early >= legatoNotes - 1 && maxEarlyMs > 90 && maxEarlyMs < 340, "legato notes are sent early, by speed (Cinematic Studio: 60 to 333 ms)");
        check(overlaps >= legatoNotes / 2, "legato notes overlap so the library hears the connection");
        check(fromSketch > 4 && keptVel == fromSketch, "legato notes keep the velocity of your sketch's lead notes");
        int sw2 = 0; for (auto& e : sc.events) sw2 += e.sw && e.kind == (uint8_t) EvKind::CC && e.data1 == 58 && (e.data2 == 78 || e.data2 == 83);   // 1.74: CC58 legato on / off
        check(sw2 > 0, "Cinematic Studio's legato on / off (CC58 78 / 83) is sent with the articulation");
        // shorts: loudness in the velocity
        Doc q = d; q.plan.shapes.mode = 0;
        for (auto& v : q.expr.master) v = 0.2f;
        auto AQ = arrange(q.song, q.plan); auto lo = scoreFor(q, AQ, V2, maps);
        for (auto& v : q.expr.master) v = 0.9f;
        auto hi = scoreFor(q, AQ, V2, maps);
        auto shortVel = [&] (const OutputScore& o) { int n = 0, sum = 0; for (auto& e : o.events) if (e.kind == 0 && !e.sw && e.len < 0.5) { ++n; sum += e.data2; } return n ? sum / n : 0; };
        std::printf("      violins II shorts: velocity %d when soft, %d when loud\n", shortVel(lo), shortVel(hi));
        check(shortVel(hi) > shortVel(lo) + 40, "short notes get their loudness from the velocity");
        // export: the final MIDI, no key switches
        std::vector<int> outs; std::vector<OutputScore> scs;
        for (int o = 0; o < kParts; ++o) { auto x = scoreFor(c, AC, o, maps); if (!x.events.empty()) { outs.push_back(o); scs.push_back(x); } }
        Doc cc = c; cc.plan.exportSwitches = false;   // the clean file
        auto bytes = writeOutputsMidi(cc, outs, scs);
        auto back = readMidi(bytes.data(), bytes.size());
        int notesIn = 0, notesOut = 0, low = 0; for (auto& x : scs) for (auto& e : x.events) notesIn += e.kind == 0 && !e.sw;
        for (auto& t : back.tracks) for (auto& n : t.notes) { ++notesOut; low += n.pitch < 24; }
        std::printf("      export: %d tracks, %d notes (scores had %d)\n", (int) back.tracks.size(), notesOut, notesIn);
        check(back.ok && notesOut == notesIn, "export writes every note Batuta plays");
        int ksNotes = 0; for (auto& x : scs) for (auto& e : x.events) ksNotes += e.sw;
        check(ksNotes > 0 && low == 0, "the clean file: never the key switches");
        auto part = writeOutputsMidi(c, {V1}, {scoreFor(c, AC, V1, maps)}, c.song.barStart(8), c.song.barStart(12));
        auto pb = readMidi(part.data(), part.size());
        check(pb.ok && !pb.tracks.empty(), "export can be one output, only some bars");
    }
    // ---- 0.6: more sections, the LIVE column
    {
        Doc g = d;
        const int bars0 = g.song.bars, n0 = (int) g.plan.sections.size(), lastLen = g.plan.sections.back().endBar - g.plan.sections.back().startBar;
        int notes0 = 0; for (auto& l : g.song.lines) notes0 += (int) l.notes.size();
        const int added = addSectionCopy(g, (int) g.plan.sections.size() - 1);
        int notes1 = 0; for (auto& l : g.song.lines) notes1 += (int) l.notes.size();
        std::string secs; for (auto& x : g.plan.sections) secs += x.name + "(" + std::to_string(x.startBar + 1) + "-" + std::to_string(x.endBar) + ") ";
        std::printf("      + ADD SECTION: %s, %d bars, %d notes in the sketch (was %d)\n", secs.c_str(), g.song.bars, notes1, notes0);
        check(g.song.bars == bars0 + lastLen && (int) g.plan.sections.size() == n0 + 1 && notes1 > notes0 && g.plan.sections[(size_t) added].idea == g.plan.sections[(size_t) added - 1].idea,
              "+ ADD SECTION copies the last section's music and idea at the end");
        for (int k = 0; k < 6; ++k) addSectionCopy(g, 0);
        check(g.song.bars == bars0 + lastLen + 6 * (d.plan.sections[0].endBar - d.plan.sections[0].startBar), "and again and again (no limit)");
        Doc h = d;
        const int dup = duplicateSection(h, 0);
        check(dup == 1 && h.plan.sections[1].startBar == d.plan.sections[0].endBar && h.plan.sections[2].name == d.plan.sections[1].name, "DUPLICATE puts a copy right after the section");
        auto AH = arrange(h.song, h.plan); int inCopy = 0; for (auto& pp : AH.parts) for (auto& x : pp) inCopy += x.start >= h.song.barStart(h.plan.sections[1].startBar) && x.start < h.song.barStart(h.plan.sections[1].endBar);
        check(inCopy > 4, "the copy is arranged like the original");
        check(h.expr.master.size() >= (size_t) (h.song.length() * h.expr.pointsPerBeat), "the dynamics curve grows with the song");
        // the LIVE column
        Doc lv = d; lv.plan.live.idea = 1;
        const Plan lp = livePlan(lv.plan, lv.song);
        auto r = liveRecipe(lv.song, lp, 0, V2, {50, 53, 57}, 100);
        check(lp.sections.size() == 1 && r.playing, "the LIVE column arranges what you play with its own idea");
    }
    // ---- 0.6: your pattern for a whole section, phrase libraries
    {
        Doc pt = d;
        // bar 1 of violins II, as Batuta wrote it, with one note moved up: the pattern for section A
        const double b0 = pt.song.barStart(0), b1 = pt.song.barStart(1);
        std::vector<ENote> bar; for (auto& n : A.parts[Hp]) if (n.start >= b0 && n.start < b1) { ENote e; e.start = n.start - b0; e.len = n.len; e.pitch = n.pitch; e.vel = n.vel; bar.push_back(e); }
        if (!bar.empty()) bar.back().pitch += 12;
        int base = 60; auto steps = patternFromBar(pt.song, 0, bar, base);
        pt.plan.sections[0].pattern[Hp] = steps; pt.plan.sections[0].patternBase[Hp] = base;
        auto AP = arrange(pt.song, pt.plan);
        std::map<int, int> perBar; for (auto& n : AP.parts[Hp]) { const int b = pt.song.barAt(n.start + 1e-6); if (b < pt.plan.sections[0].endBar) perBar[b]++; }
        bool sameCount = true; int first = -1;
        for (auto& [b, c] : perBar) { int chordsHere = 0; for (auto& ch : pt.song.chords) chordsHere += ch.bar == b; if (chordsHere != 1) continue; if (first < 0) first = c; sameCount &= c == first && c >= (int) steps.size() - 1; }   // bars with one chord
        // in bar 2 the notes follow bar 2's chord
        const auto* ch2 = pt.song.chordAt(pt.song.barStart(1) + 0.01);
        bool chordTones = true; int checked = 0;
        if (ch2) { const auto pcs = orch::chordPcs(ch2->chord); for (auto& n : AP.parts[Hp]) if (n.start >= pt.song.barStart(1) && n.start < pt.song.barStart(1) + 0.9 && n.start < ch2->end) { ++checked; chordTones &= std::find(pcs.begin(), pcs.end(), n.pitch % 12) != pcs.end(); } }
        std::printf("      your pattern: %d steps, played in %d bars of A\n", (int) steps.size(), (int) perBar.size());
        check(!steps.empty() && perBar.size() >= 3 && sameCount, "a bar you edited becomes the pattern for every bar of the section");
        check(checked > 0 && chordTones, "and follows each bar's chord");
        // a phrase library: chords between C1 and G#2 plus the pattern keys
        Doc ph = d; ph.outputs[V1].mapId = "sonokinetic-ostinato";
        auto sp = scoreFor(ph, A, V1, maps);
        bool inRange = true; int chordsHeld = 0, patternKeys = 0;
        for (auto& e : sp.events) { if (e.kind == 0 && !e.sw) { inRange &= e.data1 >= 36 && e.data1 <= 56; ++chordsHeld; } if (e.sw && (e.data1 == 48 || e.data1 == 60)) ++patternKeys; }
        check(chordsHeld > 10 && inRange && patternKeys > 4, "a phrase library gets the chords between C1 and G#2, with its pattern keys");
    }
    // ---- 0.7: numbered variations
    {
        auto distinct = [&] (int part, Figure fig, Role role, int section) {
            std::set<std::string> seen;
            for (int v = 1; v <= kVariations; ++v) {
                Doc x = d;
                auto& c = x.plan.sections[(size_t) section].cells[(size_t) part]; c.role = role; c.figure = fig;
                x.plan.sections[(size_t) section].var[(size_t) part] = v;
                auto AX = arrange(x.song, x.plan);
                std::string sig; const double a = x.song.barStart(x.plan.sections[(size_t) section].startBar), b = x.song.barStart(x.plan.sections[(size_t) section].endBar);
                for (auto& n : AX.parts[(size_t) part]) if (n.start >= a && n.start < b) sig += std::to_string((int) std::lround(n.start * 8)) + ":" + std::to_string(n.pitch) + " ";
                seen.insert(sig);
            }
            return (int) seen.size();
        };
        const int arp = distinct(Hp, Figure::ArpUp, Role::Harmony, 0), walk = distinct(Cb, Figure::PizzWalk, Role::Bass, 0), pulse = distinct(V2, Figure::Pulse, Role::Harmony, 0),
                  ost = distinct(Va, Figure::Ostinato, Role::Harmony, 0), march = distinct(Vc, Figure::March, Role::Bass, 0), hits = distinct(Hn, Figure::Hits, Role::Harmony, 0);
        std::printf("      different variations out of %d: arpeggio %d, pizz walk %d, pulse %d, ostinato %d, march %d, hits %d\n", kVariations, arp, walk, pulse, ost, march, hits);
        check(arp >= 20 && walk >= 20 && pulse >= 20 && ost >= 20 && march >= 20 && hits >= 20, "every figure has at least 20 different variations");
        // the same number always plays the same notes
        Doc y = d; y.plan.sections[0].var[Hp] = 9; auto A1 = arrange(y.song, y.plan), A2 = arrange(y.song, y.plan);
        bool same = A1.parts[Hp].size() == A2.parts[Hp].size(); for (size_t i = 0; same && i < A1.parts[Hp].size(); ++i) same = A1.parts[Hp][i].pitch == A2.parts[Hp][i].pitch && A1.parts[Hp][i].start == A2.parts[Hp][i].start;
        check(same, "a variation's number always brings back the same notes");
        // a repeated idea gets another variation by itself
        check(variationFor(d.plan, 0, V2) != variationFor(d.plan, 1, V2) || d.plan.sections[0].idea != d.plan.sections[1].idea, "when an idea comes back, Batuta picks another variation");
        const int nv = newVariation(d.plan, 0, V2, 7);
        check(nv >= 1 && nv <= kVariations && nv != variationFor(d.plan, 0, V2), "NEW picks one you haven't heard there");
    }
    // ---- 0.7: "as it is" plays your MIDI exactly
    {
        Doc w = d; w.plan.sections[0].cells[Pn1].role = Role::AsWritten;
        auto W = arrange(w.song, w.plan);
        const double a = w.song.barStart(w.plan.sections[0].startBar), b = w.song.barStart(w.plan.sections[0].endBar);
        int want = 0, same = 0;
        for (auto& l : w.song.lines) if (l.on) for (auto& n : l.notes) if (n.start >= a && n.start < b) {
            ++want;
            for (auto& x : W.parts[Pn1]) if (std::abs(x.start - n.start) < 1e-6 && std::abs(x.len - n.len) < 1e-6 && x.pitch == n.pitch && x.vel == n.vel) { ++same; break; }
        }
        check(want > 10 && same == want, "as it is: Piano 1 plays every note exactly as written (" + std::to_string(same) + "/" + std::to_string(want) + ")");
    }
    // ---- 0.8: a second voice moves with the melody
    {
        auto ideaNamed = [] (const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
        Doc w = d; const int duet = ideaNamed("Duet in thirds"); check(duet >= 0, "the Duets ideas are there");
        for (auto& sec : w.plan.sections) sec.idea = duet;
        auto W = arrange(w.song, w.plan);
        int pairs = 0, thirds = 0, below = 0;
        for (auto& a : W.parts[Fl]) for (auto& b : W.parts[Cl]) if (std::abs(a.start - b.start) < 1e-6) {
            ++pairs; const int iv = ((a.pitch - b.pitch) % 12 + 12) % 12; thirds += iv == 3 || iv == 4 || iv == 8 || iv == 9; below += b.pitch < a.pitch;
        }
        std::printf("      duet in thirds: %d notes together, %d a third apart, %d below the flute\n", pairs, thirds, below);
        check(pairs > 100 && thirds > pairs * 0.8, "Duet in thirds (smart): the clarinet moves with the flute, a third or a sixth away");
        // every variation of the second voice gives a different line
        std::set<std::string> diff;
        for (int v = 1; v <= kVariations; ++v) {
            Doc x = w; x.plan.sections[1].var[Cl] = v;
            auto X = arrange(x.song, x.plan); std::string sig;
            for (auto& n : X.parts[Cl]) if (n.start >= x.song.barStart(x.plan.sections[1].startBar) && n.start < x.song.barStart(x.plan.sections[1].endBar)) sig += std::to_string(n.pitch) + ",";
            diff.insert(sig);
        }
        check((int) diff.size() >= 18, "the second voice has many different intervals (" + std::to_string(diff.size()) + " of 24)");
        // your own second voice line wins
        Doc y = w; Line mine {"Alto", LineRole::SecondVoice, {}, true};
        for (int b = 8; b < 16; ++b) mine.notes.push_back({b * 4.0, 3.9, 62, 80, y.song.nextId++});
        y.song.lines.push_back(mine); analyse(y.song);
        auto Y = arrange(y.song, y.plan); int same = 0, inA = 0;
        for (auto& n : Y.parts[Cl]) if (n.start >= 32 && n.start < 64) { ++inA; same += n.pitch % 12 == 62 % 12; }
        check(inA == 8 && same == 8, "a line you mark as Second voice is what the second voice plays (" + std::to_string(same) + "/" + std::to_string(inA) + ")");
    }
    // ---- 0.8: recording on Batuta's track goes into the sketch
    {
        Song r = d.song;
        const double b0 = r.barStart(4);
        // a pianist's two hands in bar 5: bass D2, left-hand chord F3 A3, right hand: melody D5 over B♭4
        std::vector<SNote> take = {{b0, 1.9, 38, 90}, {b0, 1.9, 53, 70}, {b0, 1.9, 57, 70}, {b0, 0.9, 74, 100}, {b0, 0.9, 70, 80}, {b0 + 1, 0.9, 72, 96}};
        auto count = [&] (LineRole role, double a, double z) { int n = 0; for (auto& l : r.lines) if (l.role == role) for (auto& x : l.notes) n += x.start >= a - 1e-6 && x.start < z - 1e-6; return n; };
        const int added = addTake(r, take);
        check(added == 6, "a take goes into the sketch (" + std::to_string(added) + " notes)");
        check(count(LineRole::Bass, b0, b0 + 4) == 1 && count(LineRole::Melody, b0, b0 + 4) == 2 && count(LineRole::Harmony, b0, b0 + 4) == 3,
              "split like two hands: lowest of the left = bass, highest of the right = lead, the rest harmony (and replaced the old bar)");
        // 1.72.5: Smart follows your two hands (your report of 10:17): the left hand bass and chords, the right hand the tune,
        // the split moving with them; the same in what you record and live
        {
            Song m = d.song; m.splitAt = 60;
            std::vector<SNote> t2 = {{b0, 1.9, 50, 90}, {b0, 1.9, 54, 70}, {b0, 1.9, 57, 70},     // D2 F#2 A2 alone: a chord, no tune
                                     {b0 + 2, 0.6, 74, 90}, {b0 + 2.5, 0.6, 78, 90},              // D4 held into F#4: both the tune
                                     {b0 + 4, 1.9, 43, 90}, {b0 + 4, 1.9, 47, 70}, {b0 + 4, 1.9, 79, 90},   // G1 B1 under G4: two hands
                                     {b0 + 6, 0.9, 45, 80}};                                       // A1 alone: the bass
            addTake(m, t2, nullptr, true, true);
            auto in = [&] (LineRole role, int pitch) { for (auto& l : m.lines) if (l.role == role) for (auto& x : l.notes) if (x.pitch == pitch && x.start >= b0 - 1e-6 && x.start < b0 + 8) return true; return false; };
            check(in(LineRole::Bass, 50) && in(LineRole::Harmony, 54) && in(LineRole::Harmony, 57) && !in(LineRole::Melody, 57)
                  && in(LineRole::Melody, 74) && in(LineRole::Melody, 78) && !in(LineRole::Harmony, 74)
                  && in(LineRole::Bass, 43) && in(LineRole::Harmony, 47) && in(LineRole::Melody, 79) && in(LineRole::Bass, 45),
                  "Smart recording: a chord alone stays a chord, a tune note held into the next stays the tune, a low key alone is the bass");
            std::vector<int> lo, md, tp; int bd = 60;
            smartHands({50, 54, 57}, true, lo, md, tp, bd); check(lo == std::vector<int> {50} && md == std::vector<int> {54, 57} && tp.empty(), "Smart live: D2 F#2 A2 alone is bass and chords (before: A2 went to the lead)");
            smartHands({74, 78}, true, lo, md, tp, bd); check(tp == std::vector<int> {74, 78} && lo.empty() && md.empty(), "Smart live: legato in the tune stays in the tune (before: it joined the chords)");
            smartHands({50, 54, 57, 74}, true, lo, md, tp, bd); check(lo == std::vector<int> {50} && md == std::vector<int> {54, 57} && tp == std::vector<int> {74}, "Smart live: both hands, split between them");
            smartHands({62}, true, lo, md, tp, bd); check(tp == std::vector<int> {62}, "Smart live: the tune dips low and stays the tune");
            smartHands({45}, true, lo, md, tp, bd); check(lo == std::vector<int> {45} && tp.empty(), "Smart live: a low key alone is the bass");
            bd = 72; smartHands({52, 55, 60, 64}, true, lo, md, tp, bd); check(tp.empty() && lo == std::vector<int> {52}, "Smart live: a left-hand chord reaching middle C stays a chord");
            bd = 72; smartHands({36, 52}, true, lo, md, tp, bd); check(tp.empty(), "Smart live: a wide left hand (a tenth) is not two hands");
        }
        // into one line, on top
        Song o = d.song; o.recReplace = false;
        int li = -1; for (int i = 0; i < (int) o.lines.size(); ++i) if (o.lines[(size_t) i].role == LineRole::Bass) li = i;
        o.recInto = li; const int before = (int) o.lines[(size_t) li].notes.size();
        addTake(o, {{b0, 1, 40, 90}, {b0 + 1, 1, 41, 90}});
        check((int) o.lines[(size_t) li].notes.size() == before + 2, "into one line, on top: the old notes stay");
        // Logic playing the region back: those notes are already there
        check(inSketch(r, b0 + 0.02, 74) && !inSketch(r, b0 + 0.5, 74), "notes Logic plays back are recognised (not played twice)");
        // a second voice line recorded on its own
        Song sv = d.song; Line alto {"Second voice", LineRole::SecondVoice, {}, true}; sv.lines.push_back(alto); sv.recInto = (int) sv.lines.size() - 1;
        addTake(sv, {{b0, 1, 65, 80}});
        check(sv.lines.back().notes.size() == 1 && sv.lines[0].notes.size() == d.song.lines[0].notes.size(), "recording into the second voice leaves the lead alone");
    }
    // ---- 0.9: the mod wheel moves smoothly (no jumps at shapes, builds or section edges)
    {
        auto Asm = arrange(d.song, d.plan);
        int worst = 0, parts = 0;
        for (int p : {V1, V2, Va, Vc, Hn, Fl}) {
            auto sc = scoreFor(d, Asm, p, maps);
            int last = -1; double lt = -1;
            for (auto& e : sc.events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 1) {
                if (last >= 0 && e.start - lt < 0.07) worst = std::max(worst, std::abs((int) e.data2 - last));
                last = e.data2; lt = e.start;
            }
            ++parts;
        }
        std::printf("      biggest mod wheel step in 1/16 of a beat: %d (of 127)\n", worst);
        // across section edges: no jump; quiet sections softer than the big ones
        float edgeJump = 0; std::string lv;
        for (size_t si = 1; si < d.plan.sections.size(); ++si) {
            const double e = d.song.barStart(d.plan.sections[si].startBar);
            edgeJump = std::max(edgeJump, std::abs(dynamicsAt(d, Asm, V1, e + 0.5) - dynamicsAt(d, Asm, V1, e - 0.5)));
        }
        for (auto& sec : d.plan.sections) { char b[48]; std::snprintf(b, sizeof b, "%s %.2f  ", sec.name.c_str(), sectionLevel(d.plan, d.song, d.song.barStart(sec.startBar) + (d.song.barStart(sec.endBar) - d.song.barStart(sec.startBar)) / 2)); lv += b; }
        std::printf("      section levels: %s\n      biggest change across a section edge (1 beat): %.3f\n", lv.c_str(), edgeJump);
        check(edgeJump < 0.06f, "sections flow into each other: no jump in the dynamics at the edges");
        check(sectionLevel(d.plan, d.song, d.song.barStart(60)) > sectionLevel(d.plan, d.song, d.song.barStart(4)) + 0.15f, "the heroic section is louder than the quiet dawn");
        check(worst <= 4, "the mod wheel never jumps: at most 4 steps per 1/16 beat");
    }
    // ---- 1.0: your runs and second voice always get an instrument
    {
        auto Ar = arrange(d.song, d.plan);
        // the Bridge (Longing) has no counter-line layer: Batuta adds one for the Runs line (bar 28)
        int bridge = -1; for (size_t i = 0; i < d.plan.sections.size(); ++i) if (d.plan.sections[i].name == "Bridge") bridge = (int) i;
        int who = -1; for (int p = 0; p < kParts; ++p) if (bridge >= 0 && Ar.cells[(size_t) bridge][(size_t) p].role == Role::Counter) who = p;
        int runNotes = 0; if (who >= 0) for (auto& n : Ar.parts[(size_t) who]) runNotes += n.start >= d.song.barStart(27) + 2 && n.start < d.song.barStart(28);
        std::printf("      bar 28 run: played by %s (%d notes)\n", who >= 0 ? part(who).name : "nobody", runNotes);
        check(who >= 0 && runNotes >= 6, "a run you wrote is played even when the idea has no counter-line layer");
        int heroic2 = -1; for (size_t i = 0; i < d.plan.sections.size(); ++i) if (d.plan.sections[i].name == "Heroic 2") heroic2 = (int) i;
        int sv = -1; for (int p = 0; p < kParts; ++p) if (heroic2 >= 0 && Ar.cells[(size_t) heroic2][(size_t) p].role == Role::SecondVoice) sv = p;
        std::printf("      Heroic 2 second voice: %s\n", sv >= 0 ? part(sv).name : "nobody");
        check(sv >= 0, "your second voice is played where the idea has no second voice layer");
    }
    // ---- 0.9: which line is what, when you open or import MIDI from somewhere else
    {
        auto roleOf = [] (const Song& x, const std::string& n) { for (auto& l : x.lines) if (l.name == n) return l.role; return LineRole::Count; };
        // one piano track with no name: split like two hands
        MidiRead one; one.ok = true; one.bpm = 102;
        MidiTrack pt; for (auto& l : d.song.lines) for (auto& n : l.notes) if (n.start < 64) pt.notes.push_back(n);
        std::sort(pt.notes.begin(), pt.notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
        one.tracks.push_back(pt);
        Song a = songFromMidi(one, "Piano");
        int lead = 0, bass = 0, harm = 0, leadRight = 0;
        for (auto& l : a.lines) for (auto& n : l.notes) { if (l.role == LineRole::Melody) { ++lead; for (auto& o : d.song.lines[0].notes) leadRight += o.start == n.start && o.pitch == n.pitch; } if (l.role == LineRole::Bass) ++bass; if (l.role == LineRole::Harmony) ++harm; }
        std::printf("      one piano track: lead %d (%d are the tune), harmony %d, bass %d, in %d lines\n", lead, leadRight, harm, bass, (int) a.lines.size());
        check(a.lines.size() == 3 && leadRight >= lead * 0.85 && bass >= 20, "one piano track is split like two hands: the tune is the lead, the lowest notes the bass");
        // several tracks with names that say nothing
        MidiRead many; many.ok = true;
        auto track = [&] (const char* nm, std::function<bool(const Line&)> pick, int shift, double dt) {
            MidiTrack t; t.name = nm;
            for (auto& l : d.song.lines) if (pick(l)) for (auto& n : l.notes) if (n.start < 64) { SNote x = n; x.pitch += shift; x.start += dt; t.notes.push_back(x); }
            many.tracks.push_back(t);
        };
        track("Violin", [] (const Line& l) { return l.role == LineRole::Melody; }, 0, 0);
        track("Strings", [] (const Line& l) { return l.role == LineRole::Harmony; }, 0, 0);
        track("Low", [] (const Line& l) { return l.role == LineRole::Bass; }, 0, 0);
        track("Viola", [] (const Line& l) { return l.role == LineRole::Melody; }, -4, 0);
        track("Oboe", [] (const Line& l) { return l.role == LineRole::Melody; }, -9, 0.5);
        Song b = songFromMidi(many, "Five tracks");
        check(roleOf(b, "Violin") == LineRole::Melody && roleOf(b, "Strings") == LineRole::Harmony && roleOf(b, "Low") == LineRole::Bass, "from the music: the highest line is the lead, chords are harmony, the lowest is the bass");
        check(roleOf(b, "Viola") == LineRole::SecondVoice && roleOf(b, "Oboe") == LineRole::Counter, "a line that moves with the lead is a second voice, one that moves on its own a counter-line");
        // names that say it
        check(roleFromTrackName("Voice 2") == LineRole::SecondVoice && roleFromTrackName("Counter melody") == LineRole::Counter && roleFromTrackName("Bass") == LineRole::Bass, "names: Voice 2, Counter, Bass");
        // importing into the song: added at bar 9, the lead goes into your lead line
        Song c = d.song; const size_t lines0 = c.lines.size(); const size_t lead0 = c.lines[0].notes.size();
        MidiRead im; im.ok = true; MidiTrack t1; t1.name = "Melody"; t1.notes = {{0, 1, 76, 90}, {1, 1, 74, 90}}; im.tracks.push_back(t1);
        importIntoSong(c, im, c.barStart(8));
        check(c.lines.size() == lines0 && c.lines[0].notes.size() == lead0 + 2, "IMPORT MIDI adds to your song: its melody joins your lead line");
    }
    // ---- 0.7: every idea plays, in every family
    {
        int silent = 0, outOfRange = 0; std::string bad;
        for (int i = 0; i < (int) builtInIdeas().size(); ++i) {
            Doc w = d; for (auto& s : w.plan.sections) s.idea = i;
            auto W = arrangeDoc(w);
            int total = 0;
            for (auto& v : W.perc) total += (int) v.size();   // 1.9.2: the percussion section counts (a percussion idea plays only it)
            for (int p = 0; p < kParts; ++p) for (auto& n : W.parts[(size_t) p]) { ++total; if (n.pitch < part(p).low || n.pitch > part(p).high) { if (outOfRange < 12) std::printf("      outside: %s %s pitch %d (%d-%d)\n", builtInIdeas()[(size_t) i].name.c_str(), part(p).name, n.pitch, part(p).low, part(p).high); ++outOfRange; } }
            if (total < 20) { ++silent; bad += builtInIdeas()[(size_t) i].name + " "; }
        }
        std::printf("      %d ideas in %d families\n", (int) builtInIdeas().size(), (int) ideaFamilies().size() - 1);
        check(builtInIdeas().size() >= 110, "more than 110 ideas");
        check(silent == 0, "every idea plays something" + (bad.empty() ? std::string() : ": " + bad));
        check(outOfRange == 0, "every idea stays inside the instruments' ranges (" + std::to_string(outOfRange) + " outside)");
    }
    // 1.4.3: the new arpeggios
    {
        auto named = [] (const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
        const int i3 = named("Broken 3rds machine");
        check(i3 >= 0 && named("Minimal 4ths") >= 0 && named("Random glass") >= 0 && named("Pedal engine") >= 0 && named("Glitch pulse") >= 0, "1.4.3 the new modern and hybrid ideas are in the library");
        check(named("Strings: arpeggio down-up 16ths") == 715 && named("Glitch pulse") == 765, "1.4.3 the new ideas come after the 715 earlier ones (your songs keep their ideas)");
        int gen = 0; for (auto& x : builtInIdeas()) for (auto& l : x.layers) gen += isNewArp(l.figure);
        check(gen >= 20, "1.4.3 the new arpeggios across the ensembles (" + std::to_string(gen) + " layers)");
        if (i3 >= 0) {
            Doc w = d; for (auto& sc : w.plan.sections) sc.idea = i3;
            auto W = arrange(w.song, w.plan);
            const auto& v2 = W.parts[(size_t) V2];
            int inScale = 0, alt = 0, pairs = 0;
            for (size_t k = 0; k < v2.size(); ++k) {
                const auto sc = scaleOf(w.song, w.song.barAt(v2[k].start + 1e-6));
                inScale += std::find(sc.begin(), sc.end(), v2[k].pitch % 12) != sc.end();
                if (k + 2 < v2.size() && v2[k + 1].start - v2[k].start < 0.3 && v2[k + 2].start - v2[k + 1].start < 0.3) { ++pairs; alt += (v2[k + 1].pitch > v2[k].pitch) != (v2[k + 2].pitch > v2[k + 1].pitch); }
            }
            { std::string t; for (size_t k = 0; k < 40 && k < v2.size(); ++k) t += std::to_string(v2[k].pitch) + (k + 1 < v2.size() && v2[k + 1].start - v2[k].start > 0.3 ? " | " : " "); std::printf("      broken 3rds, violins II: %s\n", t.c_str()); }
            check(v2.size() > 50 && inScale * 10 >= (int) v2.size() * 9, "1.4.3 broken 3rds: on the scale (" + std::to_string(inScale) + " of " + std::to_string(v2.size()) + ")");
            check(pairs > 20 && alt * 10 >= pairs * 6, "1.4.3 broken 3rds: up a third, back a step (" + std::to_string(alt) + " of " + std::to_string(pairs) + " turns)");
        }
        // every pattern differs from the plain arpeggio
        const Figure figs[] = {Figure::ArpDownUp, Figure::ArpThirds, Figure::ArpFourths, Figure::ArpRandom, Figure::ArpPedal, Figure::ArpInOut};
        std::set<std::vector<int>> seen;
        for (Figure f : {Figure::ArpUp, Figure::ArpDownUp, Figure::ArpThirds, Figure::ArpFourths, Figure::ArpRandom, Figure::ArpPedal, Figure::ArpInOut}) {
            Doc w = d; for (auto& sc : w.plan.sections) { sc.idea = named("Down-up waves"); sc.cells[(size_t) Hp].figure = f; }
            auto W = arrange(w.song, w.plan); std::vector<int> ps; for (size_t k = 0; k < W.parts[(size_t) Hp].size() && k < 24; ++k) ps.push_back(W.parts[(size_t) Hp][k].pitch);
            seen.insert(ps);
        }
        (void) figs;
        check(seen.size() == 7, "1.4.3 each arpeggio pattern plays differently (" + std::to_string(seen.size()) + " of 7)");
    }
    // 1.4.6: Sections > Octave and Double, live
    {
        auto named = [] (const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
        Doc w = d; const int hl = named("Modern epic");
        for (auto& sc : w.plan.sections) { sc.idea = hl; sc.lead = -1; }
        auto pitchesLive = [&] (const Doc& x) { auto r = liveRecipe(x.song, x.plan, 0, Hn, {48, 55, 74}, 100, 1.0f, 2, -1, {48, 74}); (void) 0; return r.pitches; };
        const auto base = pitchesLive(w);
        Doc up = w; up.plan.sections[0].cells[(size_t) Hn].octave = 1;
        const auto hi = pitchesLive(up);
        check(!base.empty() && !hi.empty() && hi.back() == base.back() + 12, "1.4.6 live: Sections > Octave 8va lifts the horns an octave (" + std::to_string(base.empty() ? -1 : base.back()) + " -> " + std::to_string(hi.empty() ? -1 : hi.back()) + ")");
        Doc dn = w; for (auto& sc : dn.plan.sections) sc.cells[(size_t) Hn].dbl = 2;
        const auto two = pitchesLive(dn);
        check(two.size() == base.size() * 2 || (two.size() > base.size() && two.front() == base.front() - 12), "1.4.6 live: Sections > Double + 8vb adds the octave below (" + std::to_string(two.size()) + " notes)");
        auto W = arrange(dn.song, dn.plan); auto B = arrange(w.song, w.plan);
        check(W.parts[(size_t) Hn].size() > B.parts[(size_t) Hn].size() * 3 / 2, "1.4.6 written: Double + 8vb doubles the horns (" + std::to_string(B.parts[(size_t) Hn].size()) + " -> " + std::to_string(W.parts[(size_t) Hn].size()) + ")");
    }
    // 1.4.6: playing only the harmony: the idea's whole accompaniment answers
    {
        auto named = [] (const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
        Doc w = d; const int bi = named("High strings: broken 16ths") >= 0 ? named("High strings: broken 16ths") : named("Strings: broken 16ths");
        for (auto& sc : w.plan.sections) { sc.idea = bi; sc.lead = -1; }
        int split = 0, only = 0; std::string who;
        for (int p : {V1, V2, Va, Vc, Cb}) {
            split += liveRecipe(w.song, w.plan, 0, p, {43, 55, 59, 62}, 100, 1.0f, 2).playing;
            const bool o = liveRecipe(w.song, w.plan, 0, p, {43, 55, 59, 62}, 100, 1.0f, 1, (int) LineRole::Harmony).playing; only += o; if (o) who += std::string(part(p).name) + " ";
        }
        check(bi >= 0 && only == split && only >= 3, "1.4.6 live, only the harmony: the same strings as split at C4 (" + std::to_string(only) + " of " + std::to_string(split) + ": " + who + ")");
    }
    // 1.4.6: the ensemble: who plays, live as written, and which players (soloists, small sections)
    {
        auto setEns = [] (Doc& x, const char* name) { for (size_t i = 0; i < ensembles().size(); ++i) if (ensembles()[i].name == std::string(name)) { x.plan.ensemble = (int) i; const auto& ps = ensembles()[i].parts; x.plan.partOn.fill(ps.empty()); for (int q : ps) x.plan.partOn[(size_t) q] = true; } };
        Doc q = d; setEns(q, "Piano trio");
        int liveTrio = 0; for (int p : {Pn1, V1, Vc}) liveTrio += liveRecipe(q.song, q.plan, 2, p, {48, 55, 64, 76}, 100, 1.0f, 2).playing;
        int others = 0; for (int p = 0; p < kParts; ++p) if (p != Pn1 && p != V1 && p != Vc) others += liveRecipe(q.song, q.plan, 2, p, {48, 55, 64, 76}, 100, 1.0f, 2).playing;
        check(liveTrio == 3 && others == 0, "1.4.6 live, a piano trio: piano, violin and cello take the jobs (" + std::to_string(liveTrio) + " of 3, " + std::to_string(others) + " others)");
        Doc sq = byPart(demoDoc(0)); setEns(sq, "String quartet");
        for (int p : {V1, V2, Va, Vc}) { Output o; o.part = p; o.version = 3; o.track = std::string(part(p).name) + " solo"; sq.extra.push_back(o); }
        Output sm; sm.part = V1; sm.version = 1; sm.track = "Violin I small"; sq.extra.push_back(sm);
        int solos = 0; for (int p : {V1, V2, Va, Vc}) solos += playersFor(sq, 0, p) == 3;
        check(solos == 4, "1.4.6 a string quartet plays the solo strings you have mapped (" + std::to_string(solos) + " of 4)");
        Doc cs = sq; setEns(cs, "Strings and piano");
        check(playersFor(cs, 0, V1) == 1 && playersFor(cs, 0, Va) == 3, "1.4.6 strings and piano: small sections where you have them, else the nearest (" + std::to_string(playersFor(cs, 0, V1)) + ", " + std::to_string(playersFor(cs, 0, Va)) + ")");
        Doc fo = sq; setEns(fo, "Full orchestra");
        check(playersFor(fo, 0, V1) == 0, "1.4.6 the full orchestra: the full sections");
        {   // 1.40: a string quartet chosen for one section only (Orchestra, this section): its soloists play there too
            Doc ss = fo; int qi = -1; for (size_t i = 0; i < ensembles().size(); ++i) if (ensembles()[i].name == std::string("String quartet")) qi = (int) i;
            ss.plan.sections[0].ensembleSec = qi; ss.plan.sections[0].partOnSec.fill(false); for (int p : {V1, V2, Va, Vc}) ss.plan.sections[0].partOnSec[(size_t) p] = true;
            int s0 = 0; for (int p : {V1, V2, Va, Vc}) s0 += playersFor(ss, 0, p) == 3;
            check(s0 == 4 && playersFor(ss, 1, V1) == 0, "1.40 a string quartet for one section plays your solo strings there (" + std::to_string(s0) + " of 4), the full sections elsewhere");
            // doubling: the first chair (here, the small section) on top of the section, in one section
            Doc db = fo; db.plan.sections[0].cells[(size_t) V1].also = 1 << 1;
            const int m0 = versionsPlaying(db, 0, V1), m1 = versionsPlaying(db, 1, V1);
            check(m0 == 0b011 && m1 == 0b001, "1.40 doubled: the small section plays Violin I together with the section, only where you asked (" + std::to_string(m0) + ", " + std::to_string(m1) + ")");
            Doc nd = fo; nd.plan.sections[0].cells[(size_t) Va].also = 1 << 2;   // no first-chair viola mapped: nothing more plays
            check(versionsPlaying(nd, 0, Va) == 0b001, "1.40 doubled by a version you don't have: nothing changes");
        }
    }
    // 1.4.7: percussion an idea or you choose, section by section
    {
        const auto& cat = percCatalog();
        auto kOf = [&] (const char* id) { for (size_t k = 0; k < cat.size(); ++k) if (std::string(cat[k].id) == id) return (int) k; return -1; };
        const int cab = kOf("cabasa"), mar = kOf("marimba"), sh = kOf("shakers");
        Doc w = demoDoc(9);
        auto inSec = [&] (const Arrangement& X, int k, int si) { int n = 0; const double a0 = w.song.barStart(w.plan.sections[(size_t) si].startBar), a1 = w.song.barStart(w.plan.sections[(size_t) si].endBar); for (auto& n2 : X.perc[(size_t) k]) n += n2.start >= a0 - 1e-6 && n2.start < a1 - 1e-6; return n; };
        auto othersIn = [&] (const Arrangement& X, int si, std::initializer_list<int> mine) { int n = 0; for (size_t k = 0; k < cat.size(); ++k) { if (percIsWind((int) k) || std::find(mine.begin(), mine.end(), (int) k) != mine.end()) continue; n += inSec(X, (int) k, si); } return n; };
        PercCell pc; pc.mode = 1; pc.figure = Figure::Pulse; pc.rate = Rate::Sixteenth; pc.level = 3;
        for (auto& sec : w.plan.sections) sec.percCells.clear();   // 1.15: the demo's own percussion choices out of the way
        w.plan.sections[1].percCells[cab] = pc;
        auto W = arrangeDoc(w);
        check(inSec(W, cab, 1) >= 16 * (w.plan.sections[1].endBar - w.plan.sections[1].startBar) - 2 && othersIn(W, 1, {cab}) == 0, "1.4.7 Sections: the cabasa you choose plays 16ths there, and Batuta adds no other percussion (" + std::to_string(inSec(W, cab, 1)) + " notes, " + std::to_string(othersIn(W, 1, {cab})) + " others)");
        // an idea of yours with shakers and the marimba in a layer
        Idea mine = builtInIdeas()[0]; mine.name = "Mine with percussion"; mine.mine = true; mine.family = "Mine";
        Layer pl; pl.name = "Percussion"; pl.role = Role::Rhythm; pl.figure = Figure::Ostinato; pl.rate = Rate::Eighth; pl.perc = {sh, mar}; mine.layers.push_back(pl);
        Doc v = demoDoc(9); v.plan.mine.push_back(mine); const int mi = (int) builtInIdeas().size();
        for (auto& sc : v.plan.sections) { sc.idea = mi; sc.lead = -1; sc.perc = -1; }
        auto V = arrangeDoc(v);
        bool inRange = true; for (auto& n : V.perc[(size_t) mar]) inRange &= n.pitch >= cat[(size_t) mar].low && n.pitch <= cat[(size_t) mar].high;
        check(inSec(V, sh, 0) > 8 && inSec(V, mar, 0) > 8 && inRange && othersIn(V, 0, {sh, mar}) == 0, "1.4.7 an idea with shakers and marimba in a layer: they play it, nothing else is added (" + std::to_string(inSec(V, sh, 0)) + ", " + std::to_string(inSec(V, mar, 0)) + ")");
        // resting: Batuta never picks it
        Doc r = demoDoc(9); PercCell rest; rest.mode = 2; for (auto& sc : r.plan.sections) for (size_t k = 0; k < cat.size(); ++k) sc.percCells[(int) k] = rest;
        auto R = arrangeDoc(r); int any = 0; for (size_t k = 0; k < cat.size(); ++k) any += (int) R.perc[k].size();
        check(any == 0, "1.4.7 every percussion instrument resting: none plays (" + std::to_string(any) + ")");
        // live: the idea's percussion plays, Batuta's own picks don't (no drums), and nothing chosen nothing extra
        check(percChoice(v.plan, 0, sh).state == 1 && percChoice(v.plan, 0, cab).state == -1 && percChoice(r.plan, 0, cab).state == 0, "1.4.7 the choice per section: the idea's, yours, or Batuta's");
    }
    // 1.4.11 (Rules 1, 3, 4): a percussion idea on a few bars joins the rhythm and the lead there: the rest plays on
    {
        const auto& cat = percCatalog();
        auto kOf = [&] (const char* id) { for (size_t k = 0; k < cat.size(); ++k) if (std::string(cat[k].id) == id) return (int) k; return -1; };
        const int sh = kOf("shakers");
        const int nb = (int) builtInIdeas().size();
        Idea rh = builtInIdeas()[0]; rh.name = "Rhythm with timpani"; rh.mine = true; rh.family = "Mine"; rh.layers.clear();
        { Layer l; l.name = "Strings"; l.role = Role::Harmony; l.figure = Figure::Pulse; l.rate = Rate::Eighth; l.parts = {V1, V2, Va}; rh.layers.push_back(l); }
        { Layer l; l.name = "Low"; l.role = Role::Bass; l.figure = Figure::Pulse; l.rate = Rate::Quarter; l.parts = {Cb, Ti}; rh.layers.push_back(l); }   // the timpani share a layer
        Idea pc = builtInIdeas()[0]; pc.name = "Snare and shakers"; pc.mine = true; pc.family = "Mine"; pc.layers.clear();
        { Layer l; l.name = "Kit"; l.role = Role::Rhythm; l.figure = Figure::Pulse; l.rate = Rate::Eighth; l.parts = {Sn}; l.perc = {sh}; pc.layers.push_back(l); }
        int leadIdea = -1; for (int i = 0; i < nb && leadIdea < 0; ++i) if (ideaKind(builtInIdeas()[(size_t) i]) == 2) leadIdea = i;
        Doc base = demoDoc(9); base.plan.mine = {rh, pc};
        const int R = nb, P = nb + 1;
        check(ideaKind(base.plan.mine[1]) == 3 && leadIdea >= 0, "1.4.11 test setup: a percussion idea and a lead idea");
        for (auto& sc : base.plan.sections) { sc.idea = R; sc.lead = leadIdea; sc.perc = -1; sc.percKept = false; sc.percPicked.clear(); }
        const int si = 1; const int b0 = base.plan.sections[si].startBar + 1;
        Doc withBars = base; withBars.plan.barIdea[b0] = P; withBars.plan.barIdea[b0 + 1] = P;
        auto A0 = arrangeDoc(base), A1 = arrangeDoc(withBars);
        const double t0 = base.song.barStart(b0), t1 = base.song.barStart(b0 + 2), tb = base.song.barStart(b0 - 1);
        auto count = [&] (const Arrangement& X, int p, double a, double b) { int n = 0; for (auto& q : X.parts[(size_t) p]) n += q.start >= a - 1e-6 && q.start < b - 1e-6; return n; };
        auto countK = [&] (const Arrangement& X, int k, double a, double b) { int n = 0; for (auto& q : X.perc[(size_t) k]) n += q.start >= a - 1e-6 && q.start < b - 1e-6; return n; };
        int leadP = -1; for (auto& l : ideaAt(base.plan, leadIdea).layers) if (!l.parts.empty()) { leadP = l.parts[0]; break; }
        bool same = true; std::string diff;
        for (int p = 0; p < kParts; ++p) { if (p == Ti || isDrum(p)) continue; const int x = count(A0, p, t0, t1), y = count(A1, p, t0, t1); if (x != y) { same = false; diff += std::string(part(p).name) + " " + std::to_string(x) + "->" + std::to_string(y) + " "; } }
        check(same, "1.4.11 Rule 1/4: a percussion idea on bars changes no other instrument there " + diff);
        check(count(A1, V1, t0, t1) > 0 && count(A1, Cb, t0, t1) > 0 && (leadP < 0 || count(A1, leadP, t0, t1) == count(A0, leadP, t0, t1)),
              "1.4.11 Rule 3: the rhythm (violins, basses) and the lead keep playing in those bars (" + std::to_string(count(A1, V1, t0, t1)) + ", " + std::to_string(count(A1, Cb, t0, t1)) + ")");
        check(count(A1, Sn, t0, t1) > 0 && sh >= 0 && countK(A1, sh, t0, t1) > 0, "1.4.11 the percussion idea plays there: snare and shakers (" + std::to_string(count(A1, Sn, t0, t1)) + ", " + std::to_string(countK(A1, sh, t0, t1)) + ")");
        check(count(A0, Ti, t0, t1) > 0 && count(A1, Ti, t0, t1) == 0 && count(A1, Ti, tb, t0) > 0, "1.4.11 Rule 3: the rhythm's own timpani make way there (and play in the bar before)");
        int others = 0; for (size_t k = 0; k < cat.size(); ++k) if (!percIsWind((int) k) && (int) k != sh) others += countK(A1, (int) k, t0, t1);
        check(others == 0, "1.4.11 Batuta adds no percussion of its own in those bars (" + std::to_string(others) + ")");
        // the same percussion idea on the whole section: the same result there
        Doc secWide = base; chooseIdea(secWide.plan, secWide.plan.sections[si], P);
        check(secWide.plan.sections[si].idea == R && secWide.plan.sections[si].perc == P && secWide.plan.sections[si].lead == leadIdea, "1.4.11 on a section: the percussion idea joins the rhythm and the lead");
        auto A2 = arrangeDoc(secWide);
        check(count(A2, V1, t0, t1) == count(A0, V1, t0, t1) && count(A2, Ti, t0, t1) == 0 && count(A2, Sn, t0, t1) > 0, "1.4.11 and the rhythm's timpani make way there too");
        // a rhythm idea on bars keeps the section's lead
        int otherRhythm = -1; for (int i = 0; i < nb && otherRhythm < 0; ++i) if (ideaKind(builtInIdeas()[(size_t) i]) == 1 && i != 0) otherRhythm = i;
        Doc rb = base; rb.plan.barIdea[b0] = otherRhythm;
        auto A3 = arrangeDoc(rb);
        const double t1b = base.song.barStart(b0 + 1);
        check(leadP < 0 || count(A3, leadP, t0, t1b) == count(A0, leadP, t0, t1b), "1.4.11 a rhythm idea on a bar keeps the section's lead playing");
    }
    // 1.5: the percussion ideas for the whole percussion section: each plays its own instruments, and nothing else
    {
        const auto& cat = percCatalog();
        int newIdeas = 0, good = 0; std::string bad;
        std::set<std::string> sets;
        for (int i = 0; i < 854 && i < (int) builtInIdeas().size(); ++i) {   // (the 1.5 set; 1.9.6's Modern percussion mixes the drums in)
            const Idea& id = builtInIdeas()[(size_t) i];
            if (ideaKind(id) != 3) continue;
            std::set<int> want; std::set<int> wantParts;
            for (auto& l : id.layers) { for (int k : l.perc) want.insert(k); for (int p : l.parts) wantParts.insert(p); }
            if (want.empty()) continue;   // the older ones: the orchestra's drums only
            ++newIdeas;
            Doc d = demoDoc(9);
            const int si = 1;
            chooseIdea(d.plan, d.plan.sections[(size_t) si], i);
            auto A = arrangeDoc(d);
            const double a0 = d.song.barStart(d.plan.sections[(size_t) si].startBar), a1 = d.song.barStart(d.plan.sections[(size_t) si].endBar);
            std::set<int> got; for (size_t k = 0; k < cat.size(); ++k) { if (percIsWind((int) k)) continue; for (auto& n : A.perc[k]) if (n.start >= a0 - 1e-6 && n.start < a1 - 1e-6) { got.insert((int) k); break; } }
            bool partsOk = true; for (int p : wantParts) { int n = 0; for (auto& x : A.parts[(size_t) p]) n += x.start >= a0 - 1e-6 && x.start < a1 - 1e-6; partsOk &= n > 0; }
            if (got == want && partsOk) ++good; else bad += id.name + " ";
            std::string sig; for (int k : got) sig += std::to_string(k) + ",";
            sets.insert(sig);
        }
        check(newIdeas >= 16 && good == newIdeas, "1.5 every new percussion idea plays exactly its own instruments (" + std::to_string(good) + " of " + std::to_string(newIdeas) + ") " + bad);
        check((int) sets.size() == newIdeas, "1.5 and no two of them play the same instruments (" + std::to_string(sets.size()) + " different)");
        check((int) builtInIdeas().size() >= 766 + 16 && builtInIdeas()[781].name == "Ship's bell and finger cymbals", "1.5 the new ideas come after the 766 before (a song keeps its ideas)");
    }
    // 1.5: the articulation map found from what's loaded in an instrument inside Batuta
    {
        auto maps = presetMaps();
        ArtMap mine = maps[0]; mine.id = "my-bbc"; mine.mine = true; mine.builtIn = false; mine.library = "BBC Symphony Orchestra Pro"; mine.instrument = "Violins 1";
        maps.push_back(mine);
        std::string why;
        const bool a = suggestMap(maps, "Kontakt 8 | Native Instruments | Symphony Series - String Ensemble", V1, -1, &why) == "ni-ss-strings";
        const bool b = suggestMap(maps, "Kontakt 8 | Native Instruments | Symphony Series - Brass Ensemble", Hn, -1) == "ni-ss-brass";
        const bool c = suggestMap(maps, "Kontakt 7 | Native Instruments | CSS Violins 1", V1, -1) == "css-strings";
        const bool e = suggestMap(maps, "BBC Symphony Orchestra Pro | Spitfire Audio | Violins 1", V1, -1) == "my-bbc";
        const bool f = suggestMap(maps, "Kontakt 8 | Native Instruments | NOVO Low Ensemble", Vc, -1) == "heavyocity-novo";
        const bool g = suggestMap(maps, "Kontakt 8 | Native Instruments | Process strings", V1, -1).empty();   // "css" inside a word isn't CSS
        const bool h = suggestMap(maps, "Some Synth | Someone", V1, -1).empty();
        std::printf("      maps: %d%d%d%d%d%d%d\n", a, b, c, e, f, g, h);
        check(a && b && c && e && f && g && h, "1.5 the map is found from what's loaded: Symphony Series by family, CSS, your own map first, nothing for an unknown instrument (" + why + ")");
    }
    // 1.5: the Signature collection: every instrument each idea names plays, and every idea sounds its own way
    {
        int n = 0, good = 0; std::string bad; std::set<std::string> prints;
        for (int i = 782; i < (int) builtInIdeas().size(); ++i) {
            const Idea& id = builtInIdeas()[(size_t) i];
            if (id.family != "Signature") continue;
            ++n;
            Doc d = demoDoc(9);
            const int si = 1;
            chooseIdea(d.plan, d.plan.sections[(size_t) si], i);
            auto A = arrangeDoc(d);
            const double a0 = d.song.barStart(d.plan.sections[(size_t) si].startBar), a1 = d.song.barStart(d.plan.sections[(size_t) si].endBar);
            bool ok = true; std::string missing;
            for (auto& l : id.layers) for (int p : l.parts) { int c = 0; for (auto& x : A.parts[(size_t) p]) c += x.start >= a0 - 1e-6 && x.start < a1 - 1e-6; if (c == 0) { ok = false; missing += std::string(part(p).name) + " "; } }
            std::string fp; for (int p = 0; p < kParts; ++p) { int c = 0; for (auto& x : A.parts[(size_t) p]) c += x.start >= a0 - 1e-6 && x.start < a1 - 1e-6; fp += std::to_string(c) + ","; }
            prints.insert(fp);
            if (ok) ++good; else bad += id.name + " (" + missing + ") ";
        }
        check(n >= 30 && good == n, "1.5 Signature: every instrument each idea names plays (" + std::to_string(good) + " of " + std::to_string(n) + ") " + bad);
        check((int) prints.size() == n, "1.5 Signature: each idea plays differently (" + std::to_string(prints.size()) + " of " + std::to_string(n) + ")");
        check(builtInIdeas()[782].name == "Pulse engine", "1.5 Signature comes after the percussion ideas");
    }
    // 1.5 (Rule 1): muting a percussion instrument only silences it: Batuta doesn't pick another one instead
    {
        Doc d = demoDoc(9);
        { int sh = -1; for (int i = 0; i < (int) builtInIdeas().size(); ++i) if (builtInIdeas()[(size_t) i].name == "Shakers and tambourine") sh = i; chooseIdea(d.plan, d.plan.sections[1], sh); }   // 1.9.2: the percussion an idea names
        auto A = arrangeDoc(d);
        int k = -1; for (size_t q = 0; q < A.perc.size() && k < 0; ++q) if (!percIsWind((int) q) && !A.perc[q].empty()) k = (int) q;
        Doc m = d; const int o = percOutput(m, k); if (o >= 0) outputAt(m, o).mute = true;
        auto B = arrangeDoc(m);
        bool same = k >= 0 && o >= 0; for (size_t q = 0; q < A.perc.size(); ++q) same &= A.perc[q].size() == B.perc[q].size();
        auto sc = scoreFor(m, B, o, presetMaps()); int notes = 0; for (auto& e : sc.events) notes += e.kind == (uint8_t) EvKind::Note;
        check(same && notes == 0, "1.5 muting a percussion instrument silences it and changes nothing else (" + std::to_string(notes) + " notes out)");
    }
    // 1.0: phrases, fills, ritardando, warnings, notes outside the key
    {
        Doc d = byPart(defaultDoc());
        auto A = arrange(d.song, d.plan);
        check(A.phrases.size() >= 10, "the melody's phrases found (" + std::to_string(A.phrases.size()) + ")");
        bool peaksInside = true; for (auto& ph : A.phrases) peaksInside &= ph.peak > ph.start && ph.peak < ph.end;
        check(peaksInside, "every phrase peaks inside itself");
        std::string fl; for (auto& f : A.fills) fl += std::string(part(f.part).name) + "@" + std::to_string(f.bar + 1) + " ";
        std::printf("      fills: %s\n", fl.c_str());
        check(!A.fills.empty(), "a transition fill into a bigger section");
        Doc off = d; off.plan.fills = false; auto B = arrange(off.song, off.plan);
        check(B.fills.empty(), "fills off: none added");
        // the phrase leans to its peak
        if (!A.phrases.empty()) {
            const auto& ph = A.phrases[A.phrases.size() / 2];
            Doc np = d; np.plan.phrases = false;
            const float withA = dynamicsRaw(d, A, V1, ph.peak) - dynamicsRaw(d, A, V1, ph.start + 0.01);
            const float withoutA = dynamicsRaw(np, A, V1, ph.peak) - dynamicsRaw(np, A, V1, ph.start + 0.01);
            check(withA > withoutA + 0.02f, "phrase dynamics: louder at the peak than without");
        }
        // ritardando
        std::vector<int> outs {V1}; std::vector<OutputScore> scs {scoreFor(d, A, V1, {})};
        auto bytes = writeOutputsMidi(d, outs, scs);
        int tempos = 0; for (size_t i = 0; i + 2 < bytes.size(); ++i) if (bytes[i] == 0xff && bytes[i + 1] == 0x51 && bytes[i + 2] == 3) ++tempos;
        check(tempos > 4, "exported MIDI slows down at the end (" + std::to_string(tempos) + " tempo events)");
        Doc nr = d; nr.plan.ritExport = false;
        auto b2 = writeOutputsMidi(nr, outs, scs);
        int t2 = 0; for (size_t i = 0; i + 2 < b2.size(); ++i) if (b2[i] == 0xff && b2[i + 1] == 0x51 && b2[i + 2] == 3) ++t2;
        check(t2 == 1, "ritardando off: one tempo");
        // warnings
        auto W = checkArrangement(d, A);
        for (auto& w : W) std::printf("      warning: %s%s\n", w.text.c_str(), w.octave ? (w.octave > 0 ? "  [fix: octave up]" : "  [fix: octave down]") : "");
        check(W.size() <= 8, "the demo gets only a few warnings (" + std::to_string(W.size()) + ")");
        Doc bad = d;
        for (int b = 0; b < 4; ++b) { BarEdit e; e.part = Hn; e.bar = b; e.notes = true; for (int k = 0; k < 4; ++k) { ENote n; n.start = k; n.len = 1; n.pitch = 76; n.vel = 90; e.list.push_back(n); } bad.plan.edits.push_back(e); }
        auto WA = checkArrangement(bad, arrange(bad.song, bad.plan));
        bool flagged = false; for (auto& w : WA) flagged |= w.part == Hn && w.section == 0 && w.kind == 1;
        check(flagged, "a horn written very high gets a warning");
        for (auto& w : WA) if (w.part == Hn && w.section == 0 && w.kind == 1 && w.octave) { applyWarningFix(bad.plan, w); break; }
        check(bad.plan.sections[0].cells[Hn].octave == -1, "its fix: an octave down");
        // key
        Song ks = d.song;
        const int offDemo = offKeyNotes(ks, 0, ks.bars, false);
        std::printf("      notes outside the key in the demo: %d\n", offDemo);
        const Song was = ks;
        setKey(ks, 8, 24, 3, 0);   // E flat major over the F major part
        const int offC = offKeyNotes(ks, 8, 24, false, &was);
        check(offC > 5, "setting E flat major on F major bars: notes pushed outside (" + std::to_string(offC) + ")");
        offKeyNotes(ks, 8, 24, true, &was);
        check(offKeyNotes(ks, 8, 24, false, &was) == 0, "moved into the key: none outside");
        Song tr = d.song; const Song was2 = tr;
        transposeSong(tr, 8, 24, 5, 0, 5, 1);   // the F major bars -> F Dorian (scale degree by degree)
        const int pushed = offKeyNotes(tr, 8, 24, false, &was2);
        check(pushed <= 2, "transposing into another mode pushes (almost) nothing outside (" + std::to_string(pushed) + ")");
    }
    // the accompaniment follows the chords you wrote (not chords read from the tune's passing notes)
    {
        Doc d = byPart(defaultDoc()); const Song& s = d.song; auto A = arrange(s, d.plan);
        const Line* ch = nullptr; const Line* bs = nullptr; for (auto& l : s.lines) { if (l.role == LineRole::Harmony) ch = &l; if (l.role == LineRole::Bass) bs = &l; }
        int bad = 0, tot = 0;
        for (size_t si = 0; si < d.plan.sections.size(); ++si) { auto& sec = d.plan.sections[si];
            for (int p = 0; p < kParts; ++p) { if (isDrum(p) || p == Ti) continue; auto r = A.cells[si][(size_t) p].role; if (r != Role::Harmony && r != Role::Pad) continue;
                for (auto& n : A.parts[(size_t) p]) { if (n.start < s.barStart(sec.startBar) || n.start >= s.barStart(sec.endBar)) continue;
                    std::vector<int> pcs; for (auto* l : {ch, bs}) for (auto& c : l->notes) if (c.start <= n.start + 1e-3 && c.start + c.len > n.start + 1e-3) pcs.push_back(c.pitch % 12);
                    if (pcs.empty()) continue; ++tot; bad += std::find(pcs.begin(), pcs.end(), n.pitch % 12) == pcs.end(); } } }
        check(tot > 800 && bad * 100 <= tot, "harmony parts play the written chords (" + std::to_string(bad) + " of " + std::to_string(tot) + " off)");
        int t0 = -1; for (size_t i = 0; i < d.plan.sections.size(); ++i) if (d.plan.sections[i].name == "Triumph") t0 = d.plan.sections[i].startBar;
        const ChordSpan* c = t0 >= 0 ? s.chordAt(s.barStart(t0 + 1) + 2.01) : nullptr;
        check(c && c->chord.root == 0 && c->name.rfind("C", 0) == 0 && c->name.find("sus") == std::string::npos, "Triumph bar 2, second half: C over G, not Gsus4 (" + std::string(c ? c->name : "-") + ")");
    }
    // the mod wheel as a build, live
    {
        Doc d = byPart(defaultDoc());
        const Plan lp = livePlan(d.plan, d.song);
        auto count = [&] (float b) { int n = 0; for (int p = 0; p < kParts; ++p) n += liveRecipe(d.song, lp, 0, p, {53, 57, 60}, 100, b).playing; return n; };
        const int lo = count(0.0f), mid = count(0.5f), hi = count(1.0f);
        std::printf("      live build: %d players at the bottom, %d halfway, %d at the top\n", lo, mid, hi);
        check(lo >= 1 && lo <= mid && mid <= hi && lo < hi, "the wheel brings players in as it rises");
        // only the line you draw into, and the smart split by range
        auto who = [&] (int target, int line, std::vector<int> keys) { std::string w; int n = 0; for (int p = 0; p < kParts; ++p) if (liveRecipe(d.song, lp, 0, p, keys, 100, 1.0f, target, line).playing) { ++n; w += std::string(part(p).name) + " "; } std::printf("      %s\n", w.c_str()); return n; };
        int bassOnly = 0; for (int p = 0; p < kParts; ++p) { auto r = liveRecipe(d.song, lp, 0, p, {53, 57, 60}, 100, 1.0f, 1, (int) LineRole::Bass); if (r.playing) bassOnly += resolveCell(lp, d.song, 0, p, lp.colour).role == Role::Bass ? 1 : -100; }
        check(bassOnly >= 1, "draw into Bass: only the bass instruments play live");
        const int lowOne = who(2, -1, {41});
        int lowBass = 0; for (int p = 0; p < kParts; ++p) if (liveRecipe(d.song, lp, 0, p, {41}, 100, 1.0f, 2).playing) lowBass += resolveCell(lp, d.song, 0, p, lp.colour).role == Role::Bass ? 0 : 1;
        check(lowOne >= 1 && lowBass == 0, "smart split: a low key plays only the bass instruments");
        const int full = who(2, -1, {41, 57, 60, 64, 72});
        check(full > lowOne, "smart split: bass, chords and tune together bring in the orchestra");
        auto mel = liveRecipe(d.song, lp, 0, V1, {41, 57, 64, 72}, 100, 1.0f, 2);
        if (resolveCell(lp, d.song, 0, V1, lp.colour).role == Role::Melody) check(mel.playing && mel.pitches[0] % 12 == 0, "smart split: the melody takes the top note");
        {   // 1.1: a note below the violins moves up an octave on them (never silent); one inside plays as it is
            Plan vp = lp; vp.sections[0].cells[V1].role = Role::Melody; vp.sections[0].cells[V1].octave = 0;
            auto lowV = liveRecipe(d.song, vp, 0, V1, {50}, 100);
            auto inV = liveRecipe(d.song, vp, 0, V1, {67}, 100);
            check(lowV.playing && lowV.pitches[0] == 62 && inV.playing && inV.pitches[0] == 67, "live: a note under the violins' range moves up an octave on them, one inside plays as it is");
        }
        {   // one instrument, exactly as you play
            auto one = liveRecipe(d.song, lp, 0, Fl, {50, 74, 79}, 90, 1.0f, 3, Fl);
            auto other = liveRecipe(d.song, lp, 0, V1, {50, 74, 79}, 90, 1.0f, 3, Fl);
            check(one.playing && one.pitches.size() == 1 && one.pitches[0] == 79 && !other.playing, "live on one instrument: only the flute, your top note as it is");
        }
        {   // a line you gave its own instrument
            Doc pd = byPart(defaultDoc()); int lead = 0; for (int i = 0; i < (int) pd.song.lines.size(); ++i) if (pd.song.lines[(size_t) i].role == LineRole::Melody) lead = i;
            pd.song.lines[(size_t) lead].player = Ob;
            auto PA = arrange(pd.song, pd.plan);
            int obNotes = 0, wrong = 0, otherMel = 0;
            const auto& ln = pd.song.lines[(size_t) lead];
            for (auto& n : PA.parts[Ob]) { ++obNotes; bool f = false; for (auto& m : ln.notes) if (std::abs(m.start - n.start) < 1e-6 && m.pitch == n.pitch) { f = true; break; } wrong += !f; }
            for (size_t si = 0; si < PA.cells.size(); ++si) for (int p = 0; p < kParts; ++p) if (p != Ob && PA.cells[si][(size_t) p].role == Role::Melody) ++otherMel;
            check(obNotes > 50 && wrong == 0 && otherMel == 0, "the lead played by the oboe: exactly your notes, nobody else on the tune (" + std::to_string(obNotes) + " notes, " + std::to_string(wrong) + " not yours)");
        }
        {   // the same D minor an octave higher: the orchestra goes up with it (where it fits)
            int up = 0, same = 0;
            for (int p = 0; p < kParts; ++p) {
                auto a = liveRecipe(d.song, lp, 0, p, {50, 53, 57}, 90), b = liveRecipe(d.song, lp, 0, p, {62, 65, 69}, 90), c2 = liveRecipe(d.song, lp, 0, p, {74, 77, 81}, 90);
                const Role rr = resolveCell(lp, d.song, 0, p, lp.colour).role;
                if (!b.playing || !c2.playing || (rr != Role::Harmony && rr != Role::Pad)) continue;
                if (c2.pitches.front() - b.pitches.front() == 12) ++up; else if (c2.pitches.front() == b.pitches.front()) ++same;
                (void) a;
            }
            std::printf("      D minor in D3 then D4: %d harmony parts go up an octave, %d stay (out of range)\n", up, same);
            check(up >= 2, "live: playing the chord an octave higher lifts the orchestra");
        }
        {   // live figures follow the chord you hold: minor, major, 7ths, 9ths
            Plan ap = lp; ap.sections[0].cells[V2].role = Role::Harmony; ap.sections[0].cells[V2].figure = Figure::ArpUp;
            auto pcsOf = [] (const LiveRecipe& r) { std::set<int> s; for (int q : r.pitches) s.insert(q % 12); return s; };
            auto m = pcsOf(liveRecipe(d.song, ap, 0, V2, {62, 65, 69}, 90)), M = pcsOf(liveRecipe(d.song, ap, 0, V2, {62, 66, 69}, 90));
            auto m9 = pcsOf(liveRecipe(d.song, ap, 0, V2, {50, 65, 69, 72, 76}, 90));
            check(m.count(5) && !m.count(6) && M.count(6) && !M.count(5), "live arpeggio: D minor plays F, D major plays F sharp");
            check(m9.size() == 5 && m9.count(0) && m9.count(4), "live arpeggio: Dm9 walks all five notes (the 7th and the 9th too)");
        }
        {   // chords with 7ths and 9ths in your chord line are read as such
            Song cs; cs.bpm = 100; cs.bars = 3;
            Line ch; ch.name = "Chords"; ch.role = LineRole::Harmony; Line bs; bs.name = "Bass"; bs.role = LineRole::Bass;
            auto add = [] (Line& l, double t, std::vector<int> ps) { for (int p : ps) { SNote n; n.start = t; n.len = 3.9; n.pitch = p; l.notes.push_back(n); } };
            add(ch, 0, {62, 65, 69, 72}); add(bs, 0, {38});            // Dm7
            add(ch, 4, {64, 67, 71, 74}); add(bs, 4, {36});            // Cmaj9 (C in the bass)
            add(ch, 8, {59, 62, 65, 67}); add(bs, 8, {43});            // G7
            cs.lines = {ch, bs}; analyse(cs);
            std::string names; for (auto& c : cs.chords) names += c.name + " ";
            check(cs.chords.size() >= 3 && cs.chords[0].name == "Dm7" && cs.chords.back().name == "G7" && names.find("maj9") != std::string::npos, "chords read with their 7ths and 9ths: " + names);
        }
        {   // smart, following your hands: the same shape anywhere splits the same way
            int bassP = -1, melP = -1;
            for (int p = 0; p < kParts; ++p) { const Role rr = resolveCell(lp, d.song, 0, p, lp.colour).role; if (rr == Role::Bass && bassP < 0) bassP = p; if (rr == Role::Melody && melP < 0) melP = p; }
            if (bassP >= 0) { auto b = liveRecipe(d.song, lp, 0, bassP, {53, 57, 60, 65}, 90, 1.0f, 4); check(b.playing && b.pitches[0] % 12 == 5, "smart, follows you: the lowest note (F, even up at F2) goes to the bass"); }
            int sv = 0; for (int p = 0; p < kParts; ++p) { const Role rr = resolveCell(lp, d.song, 0, p, lp.colour).role; if ((rr == Role::SecondVoice || rr == Role::Counter) && liveRecipe(d.song, lp, 0, p, {41, 57, 64, 72}, 90, 1.0f, 2).playing) ++sv; }
            check(sv == 0, "smart: second voices and counter-lines stay out");
            (void) melP;
        }
        check(liveBuildStage(0.0f) < liveBuildStage(0.5f) && liveBuildStage(0.5f) < liveBuildStage(1.0f), "build stages rise with the wheel");
    }
    // your chord line in short notes: the harmony keeps your rhythm
    {
        Doc d = byPart(defaultDoc());
        int si = 1;
        { auto A0 = arrange(d.song, d.plan); for (size_t k = 0; k < A0.cells.size(); ++k) { bool sus = false; for (int p = 0; p < kParts; ++p) if (!isPiano(p) && A0.cells[k][(size_t) p].role == Role::Harmony && A0.cells[k][(size_t) p].figure == Figure::Sustain) sus = true; if (sus) { si = (int) k; break; } } }
        const auto& sec = d.plan.sections[(size_t) si];
        const double a = d.song.barStart(sec.startBar), b = d.song.barStart(sec.endBar);
        for (auto& l : d.song.lines) if (l.role == LineRole::Harmony) {
            std::vector<SNote> out;
            for (auto& n : l.notes) {
                if (n.start < a - 1e-6 || n.start >= b - 1e-6) { out.push_back(n); continue; }
                for (double t = n.start; t < n.start + n.len - 0.1; t += 0.5) { SNote x = n; x.start = t; x.len = 0.25; x.id = d.song.nextId++; out.push_back(x); }   // staccato eighths
            }
            l.notes = out;
        }
        analyse(d.song);
        auto A = arrange(d.song, d.plan);
        std::set<long> yours; for (auto& l : d.song.lines) if (l.role == LineRole::Harmony) for (auto& n : l.notes) yours.insert(std::lround(n.start * 100));
        int checked = 0, off = 0;
        for (int p = 0; p < kParts; ++p) {
            if (isPiano(p) || isDrum(p) || A.cells[(size_t) si][(size_t) p].role != Role::Harmony) continue;
            for (auto& n : A.parts[(size_t) p]) if (n.start >= a && n.start < b) { ++checked; off += !yours.count(std::lround(n.start * 100)); }
        }
        check(checked > 20 && off == 0, "staccato chords of yours: the harmony plays your rhythm (" + std::to_string(checked) + " notes, " + std::to_string(off) + " off it)");
        Doc d2 = d; d2.plan.yourRhythm = false; auto B = arrange(d2.song, d2.plan);
        int off2 = 0, n2 = 0; for (int p = 0; p < kParts; ++p) { if (isPiano(p) || isDrum(p) || B.cells[(size_t) si][(size_t) p].role != Role::Harmony) continue; for (auto& n : B.parts[(size_t) p]) if (n.start >= a && n.start < b) { ++n2; off2 += !yours.count(std::lround(n.start * 100)); } }
        std::printf("      with KEEP MY CHORD RHYTHM off: %d harmony notes, %d off your rhythm (the idea's own figure)\n", n2, off2);
        check(n2 != checked, "with it off, the idea's figure plays instead");
    }
    // 1.0.1: ensembles re-orchestrate; exported MIDI carries the articulation changes; the demos
    {
        Doc d = byPart(defaultDoc());
        const auto& E = ensembles();
        for (size_t ei = 1; ei < E.size(); ++ei) {
            Doc q = d; q.plan.partOn.fill(false); for (int p : E[ei].parts) q.plan.partOn[(size_t) p] = true; q.plan.ensemble = (int) ei;
            auto A = arrange(q.song, q.plan);
            int noTune = 0, offPlays = 0;
            auto F = arrange(d.song, d.plan);
            for (size_t si = 0; si < A.cells.size(); ++si) {
                bool tune = false, fullTune = false;
                for (int p = 0; p < kParts; ++p) { tune |= A.cells[si][(size_t) p].role == Role::Melody || A.cells[si][(size_t) p].role == Role::AsWritten; fullTune |= F.cells[si][(size_t) p].role == Role::Melody; }
                noTune += fullTune && !tune;
            }
            for (int p = 0; p < kParts; ++p) if (!q.plan.partOn[(size_t) p]) offPlays += (int) A.parts[(size_t) p].size();
            check(noTune == 0 && offPlays == 0, std::string("ensemble ") + E[ei].name + ": the tune always has a player, nobody outside it plays (" + std::to_string(noTune) + " sections without the tune)");
        }
        auto A = arrange(d.song, d.plan);
        const auto maps = presetMaps();
        std::vector<int> outs {V2}; std::vector<OutputScore> scs {scoreFor(d, A, V2, maps)};
        auto withSw = writeOutputsMidi(d, outs, scs);
        Doc clean = d; clean.plan.exportSwitches = false;
        auto noSw = writeOutputsMidi(clean, outs, scs);
        auto lowNotes = [] (const std::vector<uint8_t>& b) { auto m = readMidi(b.data(), b.size()); int n = 0; for (auto& t : m.tracks) for (auto& x : t.notes) n += x.pitch < 36; return n; };
        check(lowNotes(withSw) > 3 && lowNotes(noSw) == 0, "exported MIDI carries the key switches (" + std::to_string(lowNotes(withSw)) + "), the clean file none");
        for (int k = 1; k < (int) demoNames().size(); ++k) {
            Doc dm = byPart(demoDoc(k)); auto DA = arrange(dm.song, dm.plan);
            int notes = 0, outR = 0; for (int p = 0; p < kParts; ++p) for (auto& n : DA.parts[(size_t) p]) { ++notes; if (!isDrum(p) && (n.pitch < part(p).low || n.pitch > part(p).high)) ++outR; }
            std::printf("      demo %d: %s, %d bars, %.0f BPM, %d/%d, %d notes, key %s\n", k, dm.song.title.c_str(), dm.song.bars, dm.song.bpm, dm.song.num, dm.song.den, notes, dm.song.keys.empty() ? "?" : keyText(dm.song.keys[0].tonic, dm.song.keys[0].mode).c_str());
            check(notes > 500 && outR == 0, "demo " + dm.song.title + " arranges (" + std::to_string(notes) + " notes, all in range)");
        }
    }
    // ---------------------------------------------------------------- 1.1
    {
        auto ideaNamed = [] (const std::string& n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return 0; };
        // tempo map
        Song t = d.song; t.bpm = 100; t.tempo.clear();
        addTempoRamp(t, 16, 32, 80);
        check(std::abs(bpmAt(t, 8) - 100) < 1e-6 && std::abs(bpmAt(t, 24) - 90) < 1.0 && std::abs(bpmAt(t, 32.5) - 100) < 1e-6, "tempo: a ritardando from bar 5 to bar 9, then back to 100");
        setTempoSpan(t, 40, 56, 120);
        check(std::abs(bpmAt(t, 44) - 120) < 1e-6 && std::abs(bpmAt(t, 60) - 100) < 1e-6, "tempo: a section at its own tempo");
        TempoMap tm(t);
        check(tm.seconds(16) > 9.59 && tm.seconds(16) < 9.61 && std::abs(tm.beatAt(tm.seconds(37.3)) - 37.3) < 1e-3, "tempo map: seconds and back");
        std::vector<std::pair<double, double>> heard; heard.push_back({0, 96});
        for (int b = 0; b < 64; ++b) heard.push_back({(double) b, b < 32 ? 96.0 : b < 40 ? 96.0 - (b - 31) * 2.0 : 80.0});
        double sb = 0; auto pts = simplifyTempo(heard, sb);
        bool ramp = false; for (auto& p : pts) ramp |= p.ramp;
        check(std::abs(sb - 96) < 1e-6 && ramp && pts.size() <= 4, "learn tempo map: a ritardando heard from Logic becomes a ramp (" + std::to_string(pts.size()) + " points)");
        Doc td = d; td.song.tempo = t.tempo;
        auto tmf = tempoMapMidi(td); auto tr = readMidi(tmf.data(), tmf.size());
        int marks = 0; for (auto& m : tr.markers) marks += !m.second.empty();
        check(marks == (int) td.plan.sections.size() && tr.tempos.size() >= 3, "drag tempo map: markers for every section (" + std::to_string(marks) + ") and the tempo changes (" + std::to_string(tr.tempos.size()) + ")");
        Doc md = d; const int ns = sectionsFromMarkers(md, {{0, "Intro"}, {16, "Verse"}, {48, "Chorus"}, {48.2, "Chorus"}});
        check(ns == 3 && md.plan.sections[1].name == "Verse" && md.plan.sections[1].startBar == 4 && md.plan.sections[2].startBar == 12, "learn markers: Intro, Verse, Chorus become sections");
        auto tpl = templateMidi(d); int trks = 0; for (size_t i = 0; i + 3 < tpl.size(); ++i) trks += tpl[i] == 'M' && tpl[i + 1] == 'T' && tpl[i + 2] == 'r' && tpl[i + 3] == 'k';
        check(trks == 1 + outputCount(d), "Logic template: a named track for every output (" + std::to_string(trks - 1) + ") and the tempo track");
        { int regionTracks = 0; for (size_t i = 0; i + 3 < tmf.size(); ++i) regionTracks += tmf[i] == 'M' && tmf[i + 1] == 'T' && tmf[i + 2] == 'r' && tmf[i + 3] == 'k';
          bool cc = false; for (size_t i = 0; i + 2 < tmf.size(); ++i) cc |= tmf[i] == 0xB0 && tmf[i + 1] == 7;
          regionTracks = regionTracks == 2 && cc ? 1 : 0;
          check(regionTracks >= 1, "tempo map file: a small region so Logic takes the file in (a file of tempo only is skipped)"); }
        { Doc t2 = td; auto tb = templateMidi(t2); auto rt = readMidi(tb.data(), tb.size()); int mk = 0; for (auto& m : rt.markers) mk += !m.second.empty();
          check(mk == (int) t2.plan.sections.size() && rt.tempos.size() >= 3, "Logic template carries the song's tempo map and its sections as markers (File > Open)"); }
        { Doc nd = emptyDoc("My song", 96, 3, 4, 32); auto NA = arrange(nd.song, nd.plan);
          size_t notes = 0; for (int p = 0; p < kParts; ++p) notes += NA.parts[(size_t) p].size();   // drums too: an empty song is silent
          bool flat = true; for (float v : nd.expr.master) flat &= std::abs(v - 0.55f) < 1e-4f;
          check(nd.song.bars == 32 && nd.song.num == 3 && nd.plan.sections.empty() && flat && nd.song.lines.size() == 3 && notes == 0
                && nd.outputs[0].part == Pn1 && nd.outputs[2].part == V1 && nd.outputs[23].part == Fr2,
                "new song: 32 empty bars in Logic's time signature, no sections, no expression drawn, outputs in the template's order");
          nd.song.lines[0].notes.push_back({0, 1, 72, 90, nd.song.nextId++}); analyse(nd.song);
          const int first = addNewSection(nd, 4, 0);
          auto NB = arrange(nd.song, nd.plan);
          size_t n2 = 0; for (int p = 0; p < kParts; ++p) if (!isDrum(p)) n2 += NB.parts[(size_t) p].size();
          check(first == 0 && nd.plan.sections.size() == 1 && nd.plan.sections[0].endBar == 4 && n2 > 0, "new song: the first section is 4 bars, and a note drawn in it is orchestrated"); }
        { Doc dd = byPart(demoDoc(1)); const int before = dd.song.bars, nsec = (int) dd.plan.sections.size();
          const auto sec1 = dd.plan.sections[1]; const int len = sec1.endBar - sec1.startBar;
          const std::string nextName = dd.plan.sections[2].name; const int nextStart = dd.plan.sections[2].startBar;
          size_t notesBefore = 0; for (auto& l : dd.song.lines) notesBefore += l.notes.size();
          const int gone = deleteSection(dd, 1);
          size_t notesAfter = 0; for (auto& l : dd.song.lines) notesAfter += l.notes.size();
          bool ok = gone == len && dd.song.bars == before - len && (int) dd.plan.sections.size() == nsec - 1 && dd.plan.sections[1].name == nextName && dd.plan.sections[1].startBar == nextStart - len && notesAfter < notesBefore;
          for (size_t i = 0; i + 1 < dd.plan.sections.size(); ++i) ok &= dd.plan.sections[i].endBar == dd.plan.sections[i + 1].startBar;
          ok &= dd.plan.sections.back().endBar == dd.song.bars;
          auto DA2 = arrange(dd.song, dd.plan); ok &= !DA2.parts[V1].empty() || !DA2.parts[Fl].empty();
          check(ok, "delete a section: its bars go, what follows moves up, the rest stays in place (" + std::to_string(gone) + " bars)");
          Doc one = emptyDoc("x", 120, 4, 4, 8); check(deleteSection(one, 0) == 0 && one.song.bars == 8, "the last section can't be deleted"); }
        {   // live matches the written arrangement: articulations from the idea's figures, every melody instrument heard
            const auto& iv = builtInIdeas();
            auto ideaNamedT = [&] (const char* n) { for (size_t i = 0; i < iv.size(); ++i) if (iv[i].name == n) return (int) i; return -1; };
            Doc td2 = byPart(defaultDoc()); for (auto& sct : td2.plan.sections) sct.idea = ideaNamedT("Trio sonata");
            auto pz = liveRecipe(td2.song, td2.plan, 1, Vc, {48, 52, 55, 76}, 100, 1.0f, 2, -1);
            check(pz.playing && pz.art == Art::Pizzicato, "live: Trio sonata's walking cellos play pizzicato, like the arrangement");
            Doc sd = byPart(defaultDoc()); for (auto& sct : sd.plan.sections) sct.idea = ideaNamedT("Storm");
            auto tb = liveRecipe(sd.song, sd.plan, 1, Tb, {48, 52, 55, 76}, 100, 1.0f, 2, -1);
            check(tb.playing && !tb.pitches.empty() && tb.pitches[0] == 64, "live: a tune above the trombones' range is played an octave lower, not dropped");
            {   // your velocity reaches the library untouched on anything held (portamento thresholds work as set)
                bool exact = true;
                for (int vel : {5, 12, 64, 115, 127}) {
                    auto mv = liveRecipe(td2.song, td2.plan, 1, V1, {48, 52, 55, 76}, vel, 1.0f, 2, -1, {48, 76});
                    exact &= mv.playing && mv.velocity == vel;
                }
                check(exact, "live: the tune goes to the library at exactly the velocity you play (5 to 127)");
            }
            {   // 1.2: a rhythm idea with a lead idea on top (and percussion): one hand each
                const int rh = ideaNamedT("Strings 8ths, accents on 1 and 3"), ld = ideaNamedT("Violins lead"), pc = ideaNamedT("Snare march");
                check(rh >= 0 && ld >= 0 && pc >= 0 && ideaKind(iv[(size_t) rh]) == 1 && ideaKind(iv[(size_t) ld]) == 2 && ideaKind(iv[(size_t) pc]) == 3,
                      "ideas come in kinds: rhythm, lead, percussion");
                check(ideaGroup(iv[(size_t) ld]) == "Strings" && ideaGroup(iv[(size_t) ideaNamedT("Pizzicato walk")]) == "Plucked" && ideaGroup(iv[(size_t) ideaNamedT("Horns lead")]) == "Brass"
                      && ideaGroup(iv[(size_t) ideaNamedT("Epic ostinato")]) == "Film", "the funnel's second step: a figure, an instrument, a family");
                Doc rd = byPart(defaultDoc()); for (auto& sct : rd.plan.sections) { sct.idea = rh; sct.lead = -1; sct.perc = -1; }
                auto alone = liveRecipe(rd.song, rd.plan, 1, V1, {48, 52, 55, 76}, 100, 1.0f, 2, -1, {55, 76});
                bool high = false; for (int q : alone.pitches) high |= q % 12 == 4 && q >= 64;
                const auto bassAlone = liveRecipe(rd.song, rd.plan, 1, Vc, {48, 52, 55, 76}, 100, 1.0f, 2, -1, {55, 76});
                check(alone.playing && alone.figure == Figure::Pulse && bassAlone.playing && bassAlone.pitches.front() % 12 == 0,
                      "live: a rhythm idea alone takes the whole keyboard (bass and chords, no tune)");
                for (auto& sct : rd.plan.sections) chooseIdea(rd.plan, sct, ld);
                check(rd.plan.sections[1].idea == rh && rd.plan.sections[1].lead == ld && ideaLabel(rd.plan, rd.plan.sections[1]) == "Strings 8ths, accents on 1 and 3 + Violins lead",
                      "a lead idea goes on top of the section's rhythm idea: \"" + ideaLabel(rd.plan, rd.plan.sections[1]) + "\"");
                auto v1 = liveRecipe(rd.song, rd.plan, 1, V1, {48, 52, 55, 76}, 100, 1.0f, 2, -1, {55, 76});
                {   // violins I are in the rhythm and in the lead: they need a second track; with one, the rhythm keeps them
                    Plan pr = rd.plan; pr.rhythmWins = true;
                    check(sharedWithLead(rd.plan, rd.plan.sections[1], V1) && !sharedWithLead(rd.plan, rd.plan.sections[1], Vc)
                          && resolveCell(rd.plan, rd.song, 1, V1, rd.plan.colour).role == Role::Melody && resolveCell(pr, rd.song, 1, V1, pr.colour).role == Role::Harmony,
                          "an instrument in the rhythm and the lead: the lead takes it, or with a second track the rhythm keeps it");
                }
                auto v2 = liveRecipe(rd.song, rd.plan, 1, V2, {48, 52, 55, 76}, 100, 1.0f, 2, -1, {55, 76});
                check(v1.playing && v1.pitches == std::vector<int> {76} && v1.line && v2.playing && v2.figure == Figure::Pulse && v2.art == Art::Staccato,
                      "live, two hands: violins I play your tune, violins II and violas the staccato eighths");
                auto RA = arrange(rd.song, rd.plan);
                const double b0 = rd.song.barStart(rd.plan.sections[1].startBar);
                int v1b = -1, v3b = -1, v2b = -1;
                for (auto& x : RA.parts[(size_t) V2]) { const double t = x.start - b0; if (std::abs(t) < 1e-3) v1b = x.vel; if (std::abs(t - 1) < 1e-3) v2b = x.vel; if (std::abs(t - 2) < 1e-3) v3b = x.vel; }
                check(v1b > v2b && v3b > v2b, "the eighths lean on beats 1 and 3 (" + std::to_string(v1b) + ", " + std::to_string(v2b) + ", " + std::to_string(v3b) + ")");
                bool tuneOnV1 = !RA.parts[(size_t) V1].empty() && RA.cells[1][(size_t) V1].role == Role::Melody;
                check(tuneOnV1 && RA.cells[1][(size_t) Va].role == Role::Harmony && RA.cells[1][(size_t) Cb].role == Role::Bass, "written out the same way: the tune on violins I, the eighths under it");
                Doc ed2 = byPart(defaultDoc()); for (auto& sct : ed2.plan.sections) { sct.idea = ideaNamedT("Epic ostinato"); sct.lead = -1; sct.perc = -1; chooseIdea(ed2.plan, sct, pc); }
                const auto si2 = sectionIdea(ed2.plan, ed2.plan.sections[1]);
                bool snare = false, timp = false; for (auto& l : si2.layers) for (int q : l.parts) { snare |= q == Sn; timp |= q == Ti; }
                check(snare && !timp && ideaLabel(ed2.plan, ed2.plan.sections[1]) == "Epic ostinato + Snare march", "a percussion idea replaces the idea's own drums and timpani");
            }
            {   // 1.2: modern rhythms, toms rather than snare
                auto positions = [&] (const char* idea, int p, double grid) {
                    Doc md = byPart(defaultDoc()); for (auto& sct : md.plan.sections) { sct.idea = ideaNamedT(idea); sct.lead = -1; sct.perc = -1; }
                    auto MA = arrange(md.song, md.plan);
                    const double b0 = md.song.barStart(md.plan.sections[1].startBar + 1), b1 = b0 + md.song.barLen(md.plan.sections[1].startBar + 1);
                    std::set<int> at; for (auto& x : MA.parts[(size_t) p]) if (x.start >= b0 - 1e-6 && x.start < b1 - 1e-6) at.insert((int) std::lround((x.start - b0) / grid));
                    std::string t; for (int k : at) t += std::to_string(k) + " ";
                    return t;
                };
                const auto gal = positions("Gallop ostinato", V2, 0.25), taiko = positions("Taiko hits 3+3+2", Tm, 0.5);
                const auto cinq = positions("Strings: cinquillo (Cuba)", V2, 0.25), hab = positions("Strings: habanera (Cuba)", Cb, 0.25);
                const auto gamA = positions("Violins: gamelan interlock (Bali)", V1, 0.25), gamB = positions("Violins: gamelan interlock (Bali)", V2, 0.25);
                check(cinq == "0 2 3 5 6 8 10 11 13 14 " && hab == "0 3 4 6 8 11 12 14 ", "world rhythms: the cinquillo in the violins, the habanera in the basses (" + cinq + "/ " + hab + ")");
                check(gamA == "0 2 4 6 8 10 12 14 " && gamB == "1 3 5 7 9 11 13 15 ", "gamelan interlock: violins I on the beat, violins II between");
                {   Doc wd = byPart(defaultDoc()); for (auto& sct : wd.plan.sections) { sct.idea = ideaNamedT("Strings: maqsum (Arabic)"); sct.lead = -1; sct.perc = -1; }
                    auto wr = liveRecipe(wd.song, wd.plan, 1, Va, {48, 52, 55}, 100, 1.0f, 2, -1);
                    check(wr.playing && wr.patLen == 8 && wr.pat == 0b1011011, "live: the maqsum plays its rhythm (doum tek . tek doum . tek)"); }
                {   // 1.2: an idea made for 7/8 in a song in 7/8: seven eighths, the bass on the groups 2+2+3
                    Doc sd = byPart(defaultDoc()); sd.song.num = 7; sd.song.den = 8; sd.song.meter.clear(); analyse(sd.song); fitSections(sd.plan, sd.song);
                    for (auto& sct : sd.plan.sections) { sct.idea = ideaNamedT("7/8: strings 2+2+3"); sct.lead = -1; sct.perc = -1; }
                    auto SA = arrange(sd.song, sd.plan);
                    const int bar = sd.plan.sections[1].startBar + 1;
                    const double b0 = sd.song.barStart(bar), b1 = sd.song.barStart(bar + 1);
                    std::set<int> top, low;
                    for (auto& x : SA.parts[(size_t) V2]) if (x.start >= b0 - 1e-6 && x.start < b1 - 1e-6) top.insert((int) std::lround((x.start - b0) / 0.5));
                    for (auto& x : SA.parts[(size_t) Cb]) if (x.start >= b0 - 1e-6 && x.start < b1 - 1e-6) low.insert((int) std::lround((x.start - b0) / 0.5));
                    std::string t, l; for (int k : top) t += std::to_string(k) + " "; for (int k : low) l += std::to_string(k) + " ";
                    check(t == "0 1 2 3 4 5 6 " && l == "0 2 4 ", "7/8: seven eighths on top, the bass on the groups 2+2+3 (" + t + "/ " + l + ")");
                }
                check(builtInIdeas().size() == 1218 + 20 + (size_t) writtenIdeaCount() + 526 && builtInIdeas().size() == 2500 && builtInIdeas()[1974].name.rfind("Air: ", 0) == 0 && builtInIdeas()[2499].name.rfind("Soli in ", 0) == 0 && builtInIdeas()[1217].name != "Tides of the key" && builtInIdeas()[1218].name == "Tides of the key" && builtInIdeas()[917].name != builtInIdeas()[918].name && builtInIdeas()[854].name == "Ponticello engine" && builtInIdeas()[714].family != "Modern" && builtInIdeas()[765].name == "Glitch pulse" && builtInIdeas()[814].name == "Open sky", "the library: 1218 ideas, then 1.67: 20 moving in the key and the hand-written ones (1.16: 300 full ensembles after the 918; 1.9.6: 64 Modern after the 854; 1.5: 16 percussion ideas after the 766, then 32 Signature, 1.9.1: 40 for the whole orchestra after the 814) (1.4.3: 51 new arpeggio ideas after the 715) (1.71: 526 after the 1,974: 2,500) (" + std::to_string(builtInIdeas().size()) + ")");
                check(gal == "0 2 3 4 6 7 8 10 11 12 14 15 ", "the gallop: long-short-short in sixteenths (" + gal + ")");
                check(taiko == "0 3 6 ", "3+3+2 on the toms (" + taiko + ")");
                Doc gd = byPart(defaultDoc()); for (auto& sct : gd.plan.sections) { sct.idea = ideaNamedT("Gallop ostinato"); sct.lead = -1; sct.perc = -1; }
                auto gr = liveRecipe(gd.song, gd.plan, 1, V2, {48, 52, 55}, 100, 1.0f, 2, -1);
                check(gr.playing && gr.patLen == 4 && gr.pat == 0b1101, "live: the gallop plays its rhythm too, not straight sixteenths");
                int snareIdeas = 0, tomIdeas = 0;
                for (auto& x : iv) { bool sn = false, tm = false; for (auto& l : x.layers) for (int q : l.parts) { sn |= q == Sn; tm |= q == Tm; } snareIdeas += sn; tomIdeas += tm; }
                check(tomIdeas > 2 * snareIdeas, "toms more than snare across the ideas (" + std::to_string(tomIdeas) + " with toms, " + std::to_string(snareIdeas) + " with snare)");
            }
            int silent = 0, checkedL = 0;
            for (size_t ii = 0; ii < iv.size(); ++ii) {
                Doc ad = byPart(defaultDoc()); for (auto& sct : ad.plan.sections) sct.idea = (int) ii;
                auto AA = arrange(ad.song, ad.plan);
                const double a0 = ad.song.barStart(ad.plan.sections[1].startBar), a1 = ad.song.barStart(ad.plan.sections[1].endBar);
                for (int p = 0; p < kParts; ++p) {
                    if (isDrum(p)) continue;
                    int n = 0; for (auto& x : AA.parts[(size_t) p]) n += x.start >= a0 && x.start < a1;
                    const Role rr = AA.cells[1][(size_t) p].role;
                    if (n < 4 || rr == Role::Counter || rr == Role::Countermelody) continue;
                    ++checkedL; if (!liveRecipe(ad.song, ad.plan, 1, p, {48, 52, 55, 64, 76}, 100, 1.0f, 2, -1).playing) { ++silent; std::printf("      silent live: %s in %s\n", part(p).name, iv[ii].name.c_str()); }
                }
            }
            check(silent == 0, "live: every instrument the idea uses answers your keyboard (" + std::to_string(checkedL) + " checked, " + std::to_string(silent) + " silent)");
        }
        {   // playback: a note of a new idea sent early is still the new idea's note (bar 9 here: Prologue -> Pastoral)
            auto maps2 = presetMaps();
            for (int scen = 0; scen < 2; ++scen) {
                Doc bd = byPart(defaultDoc()); bd.outputs[V1].mapId = "css-strings";
                for (int si : {0, 1}) { auto& cl = bd.plan.sections[(size_t) si].cells[V1]; cl.role = Role::Melody; cl.figure = Figure::Line; }
                bd.plan.sections[0].cells[V1].art = scen == 0 ? Art::Legato : Art::Staccato;   // 0: legato into legato, 1: staccato into legato
                bd.plan.sections[1].cells[V1].art = Art::Legato;
                bd.plan.humanize = 0; bd.plan.earlyLegato = 0;   // Batuta does the timing (the setting off)
                auto BA = arrange(bd.song, bd.plan);
                const ArtMap* cm = findMap(maps2, "css-strings");
                const double b8 = bd.song.barStart(bd.plan.sections[1].startBar), spb = 60.0 / bd.song.bpm;
                const PNote* first = nullptr; for (auto& x : BA.parts[V1]) if (x.start >= b8 - 1e-6) { first = &x; break; }
                auto sc = scoreFor(bd, BA, V1, maps2);
                const Event* ev = nullptr; double lastSwitchBefore = -1;
                for (auto& e : sc.events) {
                    if (e.sw && e.kind == (uint8_t) EvKind::CC && e.data1 == (uint8_t) cm->cc && e.data2 == (uint8_t) cm->value2[(size_t) Art::Legato]) lastSwitchBefore = e.start;   // 1.74: CC58 legato on
                    if (!e.sw && e.kind == (uint8_t) EvKind::Note && first && e.data1 == first->pitch && std::abs(e.start - first->start) < 0.5) { ev = &e; break; }
                }
                const double earlyMs = ev && first ? (first->start - ev->start) * spb * 1000 : -1;
                double want = 0;
                if (scen == 0) { want = cm->legatoZones.back().earlyMs; const int v = ev ? ev->data2 : 0; for (auto& z : cm->legatoZones) if (v <= z.upTo) { want = z.earlyMs; break; } }
                else want = cm->firstEarlyMs;
                std::printf("      %s: first note of the new section sent %.0f ms early (its own articulation says %.0f)%s\n", scen == 0 ? "legato into legato" : "staccato into legato", earlyMs, want,
                            scen == 1 ? (lastSwitchBefore >= 0 && ev && lastSwitchBefore < ev->start ? ", legato key switch before it" : ", NO legato key switch before it") : "");
                check(ev != nullptr && std::abs(earlyMs - want) < 3, std::string("playback: a new idea's first note is sent early by its own articulation's timing (") + (scen == 0 ? "legato transition" : "first legato note") + ")");
                if (scen == 1) check(ev && lastSwitchBefore >= 0 && lastSwitchBefore < ev->start - 1e-6 && lastSwitchBefore > b8 - 1.0, "playback: the new idea's key switch goes out just before its early note, not at the bar line");
            }
        }
        {   // you write legato early (the default): a tune note written an 8th before the new idea is the new idea's note
            auto maps3 = presetMaps();
            Doc wd = byPart(defaultDoc()); wd.outputs[V1].mapId = "css-strings"; wd.outputs[Fl].mapId = "ni-ss-woodwinds"; wd.plan.humanize = 0;
            const int sb = wd.plan.sections[1].startBar; const double b8 = wd.song.barStart(sb);
            for (int si = 0; si < (int) wd.plan.sections.size(); ++si) for (int p = 0; p < kParts; ++p) {   // the tune: flute, then violins I
                auto& cl = wd.plan.sections[(size_t) si].cells[(size_t) p];
                if (p == Fl) { cl.role = si == 0 ? Role::Melody : Role::Rest; cl.figure = Figure::Line; cl.art = Art::Staccato; }
                else if (p == V1) { cl.role = si == 1 ? Role::Melody : Role::Rest; cl.figure = Figure::Line; cl.art = Art::Legato; }
            }
            // the first tune note of the new section, written 0.4 beat early in your sketch
            int mi = -1; for (int li = 0; li < (int) wd.song.lines.size(); ++li) if (wd.song.lines[(size_t) li].role == LineRole::Melody) mi = li;
            SNote* firstN = nullptr;
            if (mi >= 0) for (auto& n : wd.song.lines[(size_t) mi].notes) if (n.start >= b8 - 1e-6 && (!firstN || n.start < firstN->start)) firstN = &n;
            if (firstN) {
                for (auto& n : wd.song.lines[(size_t) mi].notes) if (n.start < b8 - 1e-6 && n.start + n.len > b8 - 0.4) n.len = std::max(0.05, b8 - 0.4 - n.start);
                firstN->len += 0.4; firstN->start = b8 - 0.4;
                const int pitch = firstN->pitch;
                auto WA = arrange(wd.song, wd.plan);
                const PNote* vn = nullptr; for (auto& x : WA.parts[V1]) if (std::abs(x.start - (b8 - 0.4)) < 0.02) vn = &x;
                bool flPlays = false; for (auto& x : WA.parts[Fl]) flPlays |= std::abs(x.start - (b8 - 0.4)) < 0.02;
                auto sc2 = scoreFor(wd, WA, V1, maps3);
                const ArtMap* cm = findMap(maps3, "css-strings");
                const Event* ev = nullptr; double sw = -1;
                for (auto& e : sc2.events) {
                    if (e.sw && e.kind == (uint8_t) EvKind::CC && e.data1 == (uint8_t) cm->cc && e.data2 == (uint8_t) cm->value2[(size_t) Art::Legato]) sw = e.start;   // 1.74: CC58 legato on
                    if (!e.sw && e.kind == (uint8_t) EvKind::Note && vn && std::abs(e.start - vn->start) < 0.3) { ev = &e; break; }
                }
                std::printf("      written 0.4 beat early: violins I play it %s (%s), flute %s, sent at %+.0f ms from where you wrote it%s\n", vn ? "yes" : "NO", vn ? artName(vn->art) : "-", flPlays ? "ALSO plays it" : "doesn't",
                            ev && vn ? (ev->start - vn->start) * 60000.0 / wd.song.bpm : 999.0, sw >= 0 && ev && sw < ev->start ? ", legato key switch before it" : "");
                (void) pitch;
                check(vn && !flPlays && vn->art == Art::Legato, "a legato note you wrote an 8th early is the new idea's note: its instrument and its articulation");
                check(ev && std::abs(ev->start - vn->start) < 1e-6 && sw >= 0 && sw < ev->start, "and it's played where you wrote it (not moved again), with its key switch just before it");
            } else check(false, "the test song has a tune in its second section");
        }
        // a pickup run follows the chord under it (Celtic voyage bar 12: A major, so C#, not the key's C)
        { Doc cd = byPart(demoDoc(12)); auto CA = arrange(cd.song, cd.plan);
          const double a = cd.song.barStart(11) + 2, z = cd.song.barStart(12);
          int runNotes = 0, clashes = 0; bool tuneKept = false;
          for (int p = 0; p < kParts; ++p) for (auto& n : CA.parts[(size_t) p]) if (n.start >= a - 1e-6 && n.start < z - 1e-6) {
              ++runNotes; const auto* ch = cd.song.chordAt(n.start + 1e-3);
              // a chord tone's own note bent the wrong way (C against the C# of A major), not a passing step
              if (ch) for (int c : orch::chordPcs(ch->chord)) if ((n.pitch % 12) == ((c + 11) % 12) && c == ((ch->chord.root + 4) % 12)) ++clashes;
          }
          for (auto& n : CA.parts[(size_t) V1]) if (n.start < a && n.start + n.len > a + 0.5) tuneKept = true;
          check(runNotes >= 8 && clashes == 0, "pickup run: in the chord's scale, no semitone clash with the chord (" + std::to_string(clashes) + " of " + std::to_string(runNotes) + ")");
          check(tuneKept, "pickup run: the instrument carrying the tune keeps it");
          // your own notes in that bar stay: the transition leaves an edited bar alone
          int runner = -1; for (auto& f : CA.fills) if (f.bar == 11) { runner = f.part; break; }
          if (runner >= 0) {
              BarEdit be; be.part = runner; be.bar = 11; be.notes = true; ENote en; en.start = 0; en.len = 4; en.pitch = 62; en.vel = 80; be.list.push_back(en);
              cd.plan.edits.push_back(be); auto CB = arrange(cd.song, cd.plan);
              int inBar = 0; for (auto& n : CB.parts[(size_t) runner]) if (n.start >= cd.song.barStart(11) - 1e-6 && n.start < z - 1e-6) ++inBar;
              check(inBar == 1, "transition notes are editable: your close-up edit of the run's bar stays");
          } else check(false, "the run has a player"); }
        // exported MIDI carries the tempo map
        { Doc ed2 = td; std::vector<OutputScore> scs; std::vector<int> outs; auto AA = arrange(ed2.song, ed2.plan); for (int o : {V1, Vc}) { outs.push_back(o); scs.push_back(scoreFor(ed2, AA, o, maps)); }
          auto bytes = writeOutputsMidi(ed2, outs, scs); auto rr = readMidi(bytes.data(), bytes.size());
          check(rr.tempos.size() >= 4, "exported MIDI carries the tempo changes (" + std::to_string(rr.tempos.size()) + ")"); }
        // reharmonize
        int moods = 0; std::string say;
        for (int m = 0; m < (int) Mood::Count; ++m) {
            auto opts = reharmonize(d.song, 0, 4, (Mood) m, 4);
            if (!opts.empty() && opts[0].changed > 0) ++moods;
            if (!opts.empty()) { say += std::string(moodName((Mood) m)) + ": "; for (auto& n : opts[0].names) say += n + " "; say += "| "; }
        }
        std::printf("      reharmonize bars 1-4: %s\n", say.c_str());
        check(moods >= 5, "reharmonize: options for at least 5 of the 6 moods (" + std::to_string(moods) + ")");
        { Doc rd = d; auto o = reharmonize(rd.song, 0, 4, Mood::Richer, 4); if (!o.empty()) { applyReharm(rd.song, o[0]); const ChordSpan* c = rd.song.chordAt(o[0].starts[0] + 0.01); check(c && c->chord == o[0].chords[0], "reharmonize: the chosen chords are the song's now"); } }
        // variations
        int vk = 0;
        for (int v = 0; v < (int) Variation::Count; ++v) { auto n = varyMelody(d.song, 4, 8, (Variation) v); vk += !n.empty(); }
        check(vk == (int) Variation::Count, "melody variations: all 8 kinds write a tune");
        { Doc vd = d; const int bars0 = vd.song.bars; const int si = applyVariation(vd, 4, 8, Variation::Waltz, -1);
          bool three = false; for (auto& m : vd.song.meter) three |= m.num == 3 && m.bar == bars0;
          check(si >= 0 && vd.song.bars == bars0 + 4 && three && vd.plan.sections[(size_t) si].name.find("waltz") != std::string::npos, "variation: a waltz in 3/4 bars of its own at the end");
          const int bars1 = vd.song.bars; const int s2 = applyVariation(vd, 4, 8, Variation::Augmented, -1);
          check(s2 >= 0 && vd.song.bars == bars1 + 8, "variation: augmented takes twice the bars");
          const int s3 = applyVariation(vd, 4, 8, Variation::Heroic, 1);
          check(s3 == 1 && vd.song.bars == bars1 + 8, "variation: heroic into an existing section keeps its length");
          auto VA = arrange(vd.song, vd.plan); int nn = 0; for (auto& x : VA.parts) nn += (int) x.size();
          check(nn > 500, "the song with its variations arranges"); }
        // countermelody
        { Doc cd = d; const int idea = ideaNamed("Tune and countermelody");
          for (auto& sec : cd.plan.sections) sec.idea = idea;
          auto CA = arrange(cd.song, cd.plan);
          int cn = 0, clash = 0, below = 0;
          std::vector<SNote> mel; for (auto& l : cd.song.lines) if (l.role == LineRole::Melody) mel.insert(mel.end(), l.notes.begin(), l.notes.end());
          for (auto& n : CA.parts[Vc]) { ++cn; for (auto& m : mel) if (m.start <= n.start + 1e-3 && m.start + m.len > n.start + 1e-3) { if ((m.pitch - n.pitch) % 12 == 0) ++clash; if (n.pitch < m.pitch) ++below; } }
          std::printf("      countermelody: %d notes in the cellos, %d unisons/octaves with the tune, %d below it\n", cn, clash, below);
          check(cn > 40 && clash * 10 <= cn, "countermelody: the cellos have a tune of their own, almost never doubling the tune"); }
        // transitions and endings
        { Doc xd = d; xd.plan.sections[1].transIn = (int) Transition::Riser; xd.plan.sections[1].transBars = 1;
          auto XA = arrange(xd.song, xd.plan); const double ns2 = xd.song.barStart(xd.plan.sections[1].startBar), ts2 = xd.song.barStart(xd.plan.sections[1].startBar - 1);
          int trem = 0; for (auto& n : XA.parts[V1]) trem += n.start >= ts2 - 1e-6 && n.start < ns2 && n.art == Art::Tremolo;
          check(trem >= 2, "transition: a riser in tremolo into section 2");
          xd.plan.sections[2].transIn = (int) Transition::SilenceHit;
          XA = arrange(xd.song, xd.plan); const double n3 = xd.song.barStart(xd.plan.sections[2].startBar);
          int inGap = 0; for (auto& v : XA.parts) for (auto& n : v) inGap += n.start < n3 - 1e-6 && n.start + n.len > n3 - 1.0 + 1e-3;
          check(inGap == 0, "transition: silence, then hit (" + std::to_string(inGap) + " notes in the silence)");
          xd.plan.ending = (int) Ending::BigHit; XA = arrange(xd.song, xd.plan);
          const double L = xd.song.barStart(xd.song.bars - 1); int late = 0, hits = 0;
          for (auto& v : XA.parts) for (auto& n : v) { late += n.start > L + 1.01; hits += std::abs(n.start - L) < 1e-3; }
          check(late == 0 && hits >= 8, "ending: big final hit (" + std::to_string(hits) + " players on the last downbeat)");
          xd.plan.ending = (int) Ending::Fade; XA = arrange(xd.song, xd.plan);
          int dims = 0; for (auto& v : XA.shapes) for (auto& m : v) dims += m.kind == Shape::Dim && m.end >= xd.song.length() - 1e-3;
          check(dims >= 4, "ending: fade on a held chord");
          xd.plan.ending = (int) Ending::Rit; TempoMap rt(xd.song, &xd.plan);
          check(rt.bpm(xd.song.length() - 0.1) < xd.song.bpm * 0.8, "ending: ritardando slows the last bars");
          for (int e = 1; e < (int) Ending::Count; ++e) { xd.plan.ending = e; auto EA = arrange(xd.song, xd.plan); int nn = 0; for (auto& v : EA.parts) nn += (int) v.size(); check(nn > 300, std::string("ending: ") + endingName((Ending) e)); }
          for (int k = 1; k < (int) Transition::Count; ++k) { Doc yd = d; yd.plan.sections[1].transIn = k; auto YA = arrange(yd.song, yd.plan); int nn = 0; for (auto& v : YA.parts) nn += (int) v.size(); check(nn > 300, std::string("transition: ") + transitionName((Transition) k)); }
          Doc md2 = d; const int before = md2.song.keys.empty() ? 0 : md2.song.keyAtBar(md2.plan.sections[2].startBar)->tonic;
          modulateInto(md2, 2, 2); const KeySpan* kk = md2.song.keyAtBar(md2.plan.sections[2].startBar);
          check(kk && kk->tonic == (before + 2) % 12 && md2.plan.sections[2].transIn == (int) Transition::Modulation, "transition: modulation up a step"); }
        // divisi
        { Doc vd = d; vd.plan.divisi[V1] = 2; vd.plan.divisi[V2] = 2; vd.plan.divisi[Va] = 2;
          for (auto& sec : vd.plan.sections) sec.idea = ideaNamed("Lush strings");
          auto DA = arrange(vd.song, vd.plan); int over = 0;
          for (int p : {V1, V2, Va}) { const auto& v = DA.parts[(size_t) p]; for (size_t i = 0; i < v.size(); ++i) { int k = 0; for (size_t j = 0; j < v.size(); ++j) k += std::abs(v[j].start - v[i].start) < 1e-3; over += k > 2; } }
          check(over == 0, "divisi a2: no string section plays more than two notes at once"); }
        // why
        { std::string w; for (auto& n : A.parts[Va]) { w = whyNote(d, A, Va, n); break; }
          std::printf("      why: %s\n", w.c_str());
          check(w.find("Viola") == 0 && w.find("because") != std::string::npos, "why: one line about a viola note");
          check(!whyCell(d, A, 1, V1).empty(), "why: a cell in Sections"); }
        // score and MusicXML
        { auto ev = notation(d.song, A.parts[V1], 0, 4); int units = 0; for (auto& e : ev) units += e.units;
          check(units == 4 * 4 * 12, "notation: every bar adds up (" + std::to_string(units) + " / 192)");
          const auto xml = musicXml(d, A);
          int partsX = 0; for (size_t p = xml.find("<part id="); p != std::string::npos; p = xml.find("<part id=", p + 1)) ++partsX;
          check(xml.find("<score-partwise") != std::string::npos && partsX >= 10, "MusicXML: " + std::to_string(partsX) + " parts");
          FILE* f = std::fopen("/tmp/batuta-test.musicxml", "wb"); if (f) { std::fwrite(xml.data(), 1, xml.size(), f); std::fclose(f); } }
        // idea packs
        { int inPacks = 0; for (auto& i : builtInIdeas()) inPacks += !i.pack.empty();
          check(ideaPacks().size() == 3 && inPacks >= 12, "idea packs: 3 packs, " + std::to_string(inPacks) + " ideas"); }
    }
    // chord names from Sonotation
    orch::Chord c; check(parseChordName("B\xe2\x99\xadmaj7", c) && c.root == 10, "reads B\xe2\x99\xadmaj7");
    check(parseChordName("F\xe2\x99\xafm7\xe2\x99\xad" "5", c) && c.root == 6, "reads F\xe2\x99\xafm7\xe2\x99\xad" "5");
    check(parseChordName("Bdim/G", c) && c.bass == 7, "reads Bdim/G");
    // a real file
    if (argc > 1) {
        auto m = readMidi(argv[1]);
        check(m.ok, std::string("reads ") + argv[1] + " " + m.error);
        if (m.ok) {
            Song s = songFromMidi(m, "file");
            std::string names; for (auto& l : s.lines) names += l.name + " ";
            std::string kk; for (auto& k : s.keys) kk += keyText(k.tonic, k.mode) + " (bar " + std::to_string(k.startBar + 1) + ") ";
            std::string cc; for (size_t i = 0; i < std::min<size_t>(12, s.chords.size()); ++i) cc += s.chords[i].name + " ";
            std::printf("      %d bars, %.0f bpm, lines: %s\n      keys: %s\n      chords: %s\n", s.bars, s.bpm, names.c_str(), kk.c_str(), cc.c_str());
            Plan p; p.sections = proposeSections(s);
            auto a = arrange(s, p);
            int n = 0; for (auto& x : a.parts) n += (int) x.size();
            check(n > 100, "arranges the file: " + std::to_string(n) + " notes");
        }
    }
    {   // 1.2 Mixer: Kontakt's volume (CC7) per idea in dB, never dynamics; nothing sent until you mix; shorts per idea
        const auto lm = presetMaps();
        Doc L = byPart(defaultDoc());
        auto LA = arrange(L.song, L.plan);
        auto cc7 = [] (const OutputScore& sc, int& n, int& lo, int& hi) { n = 0; lo = 999; hi = -1; for (auto& e : sc.events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 7) { ++n; lo = std::min(lo, (int) e.data2); hi = std::max(hi, (int) e.data2); } };
        int n = 0, lo = 0, hi = 0;
        bool none = true; for (int o = 0; o < kParts; ++o) { cc7(scoreFor(L, LA, o, lm), n, lo, hi); none &= n == 0; }
        check(none, "mixer: no volume (CC7) sent until you mix");
        check(ccFromDb(0) == 100 && ccFromDb(-6) == 71 && ccFromDb(-120) == 0 && ccFromDb(-12) == 50 && ccFromDb(4) >= 125, "mixer: dB to CC7 with headroom (1.9.1: 0 dB 100, +4 dB 126, -6 dB 71, -12 dB 50, -inf 0)");
        int o0 = -1;
        for (int o = 0; o < kParts && o0 < 0; ++o) for (auto& x : LA.parts[(size_t) L.outputs[(size_t) o].part]) if (sectionAt(L.plan, L.song.barAt(x.start + 1e-6)) == 0) { o0 = o; break; }
        const int p0 = L.outputs[(size_t) o0].part, id0 = L.plan.sections[0].idea, g0 = mixGroup(L.plan, id0, p0);
        const auto base = scoreFor(L, LA, o0, lm);
        L.plan.tweaks[id0].groupDb[(size_t) std::max(0, g0)] = -6;
        const auto withLevel = scoreFor(L, LA, o0, lm);
        int first = -1; for (auto& e : withLevel.events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 7) { first = e.data2; break; }
        std::printf("      mixer: %s (group %d) in section A at -6 dB: first volume %d\n", part(p0).name, g0, first);
        check(first == 71, "mixer: section A's idea, its group at -6 dB -> its tracks' volume 71");
        L.plan.tweaks[id0].trackDb[p0] = -6;
        int first2 = -1; for (auto& e : scoreFor(L, LA, o0, lm).events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 7) { first2 = e.data2; break; }
        check(first2 == 50, "mixer: a track fine-tuned -6 dB on top of its group's -6 dB -> volume 50");
        auto strip = [] (const OutputScore& sc) { std::vector<std::tuple<double, int, int, int>> v; for (auto& e : sc.events) if (!(e.kind == (uint8_t) EvKind::CC && e.data1 == 7)) v.push_back({e.start, (int) e.kind, (int) e.data1, (int) e.data2}); return v; };
        check(strip(base) == strip(withLevel), "mixer: notes, velocities, mod wheel and expression stay exactly the same");
        // the shorts of an idea: violins II in a section where they play spiccato
        Doc S = byPart(defaultDoc());
        for (auto& sec : S.plan.sections) S.plan.tweaks[sec.idea].shortsDb = -6;
        cc7(scoreFor(S, LA, V2, lm), n, lo, hi);
        std::printf("      shorts at -6 dB: violins II volume %d..%d (%d changes)\n", lo, hi, n);
        check(n > 0 && lo == 71 && hi == 100, "mixer: an idea's shorts at -6 dB -> its short notes at volume 71, the rest at 100 (0 dB)");
        Doc D = byPart(defaultDoc());
        int rh = -1, ld = -1; { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) { if (v[i].name == "Strings 8ths, accents on 1 and 3") rh = (int) i; if (v[i].name == "Violins lead") ld = (int) i; } }
        for (auto& x : D.plan.sections) { x.idea = rh; x.lead = ld; x.perc = -1; }
        D.plan.tweaks[rh].groupDb[0] = -3; D.plan.tweaks[ld].groupDb[1] = -12;
        const auto& s0 = D.plan.sections[0];
        std::printf("      rhythm -3 dB, lead -12 dB: violins I %d (one track), %d (keeps the rhythm), %d (its second track); cellos %d\n", levelFor(D.plan, s0, V1, 0, false), levelFor(D.plan, s0, V1, 1, false), levelFor(D.plan, s0, V1, 2, false), levelFor(D.plan, s0, Vc, 0, false));
        check(levelFor(D.plan, s0, V1, 0, false) == ccFromDb(-12) && levelFor(D.plan, s0, V1, 1, false) == ccFromDb(-3) && levelFor(D.plan, s0, V1, 2, false) == ccFromDb(-12) && levelFor(D.plan, s0, Vc, 0, false) == ccFromDb(-3),
              "mixer: the lead's tracks at the lead's volume, the rhythm's at the rhythm's; with a second track each keeps its own");
    }
    {   // 1.2 Expression by the job: the rhythm curve and the melody curve; the wheel you record goes into the right one
        Doc M = demoDoc((int) demoNames().size() - 1);   // Moonlit flight: Moonrise has the horns' tune over the low strings, the violins rushing
        auto MA = arrange(M.song, M.plan);
        int mr = -1; for (int i = 0; i < (int) M.plan.sections.size(); ++i) if (M.plan.sections[(size_t) i].name == "Moonrise") mr = i;
        const double t = M.song.barStart(M.plan.sections[(size_t) std::max(0, mr)].startBar) + 4.5;
        const bool hn = followsMelody(M.plan, MA, Hn, t, M.song), vc = followsMelody(M.plan, MA, Vc, t, M.song), v1 = followsMelody(M.plan, MA, V1, t, M.song);
        std::printf("      Moonrise: horn %s, cello %s, violins I (the flourish) %s\n", hn ? "melody" : "rhythm", vc ? "melody" : "rhythm", v1 ? "melody" : "rhythm");
        check(mr >= 0 && hn && !vc && v1, "expression: in each section the tune and the flourish follow the melody curve, the rhythm the rhythm curve");
        M.expr.fit(M.song.length()); M.expr.master.assign(M.expr.master.size(), 0.2f); M.expr.melody.assign(M.expr.master.size(), 0.85f);
        const float dh = dynamicsAt(M, MA, Hn, t), dc = dynamicsAt(M, MA, Vc, t);
        std::printf("      rhythm curve 0.20, melody curve 0.85: horn %.2f, cello %.2f\n", dh, dc);
        check(dh > dc + 0.4f, "expression: the horns get the melody curve, the cellos the rhythm curve (one stream each)");
        // the tune moves from the violins (Night) to the horns (Moonrise): the melody curve goes with it
        const double tn = M.song.barStart(M.plan.sections[0].startBar) + 2.5;
        check(followsMelody(M.plan, MA, V1, tn, M.song) && !followsMelody(M.plan, MA, Hn, tn, M.song), "expression: in Night the violins carry the melody curve, the horns don't");
        // recording: the wheel into the curve of what you recorded
        Doc R = demoDoc((int) demoNames().size() - 1); R.expr.fit(R.song.length());
        const auto before = R.expr.master;
        int lead = -1, bass = -1; for (int i = 0; i < (int) R.song.lines.size(); ++i) { if (R.song.lines[(size_t) i].role == LineRole::Melody) lead = i; if (R.song.lines[(size_t) i].role == LineRole::Bass || R.song.lines[(size_t) i].role == LineRole::Harmony) bass = i; }
        std::vector<std::pair<double, float>> w {{8, 0.1f}, {10, 0.5f}, {12, 0.9f}};
        const int k1 = wheelIntoCurves(R, {lead}, w, 8, 14);
        const bool melOk = !R.expr.melody.empty() && std::abs(R.expr.melodyAt(12.5) - 0.9f) < 0.02f && R.expr.master == before;
        const int k2 = wheelIntoCurves(R, {bass}, w, 8, 14);
        const bool rhyOk = std::abs(R.expr.masterAt(10.5) - 0.5f) < 0.02f && std::abs(R.expr.masterAt(20) - before[(size_t) (20 * R.expr.pointsPerBeat)]) < 1e-4f;
        std::printf("      wheel recorded on the lead -> curve %d; on the bass -> curve %d\n", k1, k2);
        check(lead >= 0 && bass >= 0 && k1 == 2 && melOk && k2 == 1 && rhyOk, "recording: your mod wheel draws into the melody curve when you record the lead, the rhythm curve when you record the rhythm (only where you played)");
        check(Expression().ccMode == 0, "expression: CC1 only by default (Both sent the same curve twice)");
        {   // the demos keep their expression (drawn curves, not flat)
            int drawn = 0; const int nd = (int) demoNames().size();
            for (int k = 0; k < nd; ++k) { const Doc x = demoDoc(k); float lo = 1, hi = 0; for (float v : x.expr.master) { lo = std::min(lo, v); hi = std::max(hi, v); } drawn += hi - lo > 0.15f && !x.expr.melody.empty(); }
            std::printf("      demos with their expression drawn: %d of %d\n", drawn, nd);
            check(drawn == nd, "the demos keep their expression (rhythm and melody curves drawn)");
        }
        {   // the flourish curve: the violins rushing in Moonrise follow it (the melody's until you draw it)
            Doc F = demoDoc((int) demoNames().size() - 1); auto FA = arrange(F.song, F.plan); F.expr.fit(F.song.length());
            const int cv = curveOf(F.plan, FA, V1, t, F.song);
            const float same = std::abs(dynamicsAt(F, FA, V1, t) - dynamicsAt(F, FA, Hn, t));
            F.expr.melody.assign(F.expr.master.size(), 0.8f); F.expr.flourish.assign(F.expr.master.size(), 0.25f);
            const float fl = dynamicsAt(F, FA, V1, t), hn2 = dynamicsAt(F, FA, Hn, t);
            std::printf("      Moonrise: violins I on curve %d (2 = flourish); flourish 0.25 vs melody 0.80: violins I %.2f, horn %.2f\n", cv, fl, hn2);
            check(cv == 2 && hn2 > fl + 0.3f, "expression: the flourish has its own curve (the violins' runs softer while the horns' tune stays)");
            Doc R2 = demoDoc((int) demoNames().size() - 1); R2.expr.fit(R2.song.length());
            R2.song.lines.push_back(Line {"Flourish", LineRole::Flourish, {}, true});
            const auto mel0 = R2.expr.melody;
            const int k3 = wheelIntoCurves(R2, {(int) R2.song.lines.size() - 1}, {{8, 0.3f}}, 8, 12);
            check(k3 == 4 && !R2.expr.flourish.empty() && std::abs(R2.expr.flourishAt(9) - 0.3f) < 0.02f && R2.expr.melody == mel0, "recording your Flourish line: the mod wheel draws into the flourish curve only");
            (void) same;
        }
    }
    {   // 1.2 "As is": your notes in your rhythm, one articulation only
        const auto& v = builtInIdeas();
        int n = 0, rh = 0, ld = 0, sp = -1, spl = -1, bc = -1;
        for (int i = 0; i < (int) v.size(); ++i) if (v[(size_t) i].group == "As is") { ++n; (ideaKind(v[(size_t) i]) == 2 ? ld : rh)++;
            if (v[(size_t) i].name == "As is: strings spiccato") sp = i; if (v[(size_t) i].name == "As is lead: violins spiccato") spl = i; if (v[(size_t) i].name == "As is: basses and cellos pizzicato") bc = i; }
        std::printf("      As is: %d ideas (%d rhythm, %d lead); the first 600 keep their numbers (%s)\n", n, rh, ld, v[599].name.c_str());
        check(n >= 100 && rh > 40 && ld > 60 && sp >= 600 && spl >= 600 && bc >= 600, "As is: rhythm and lead ideas for every articulation, after the first 600");
        Doc D = byPart(defaultDoc());
        for (auto& l : D.song.lines) if (l.role != LineRole::Melody && l.role != LineRole::Harmony && l.role != LineRole::Bass && l.role != LineRole::Pad) l.on = false;   // your tune, chords and bass only
        analyse(D.song);
        for (auto& sec : D.plan.sections) { sec.idea = sp; sec.lead = -1; sec.perc = -1; sec.flourish = -1; sec.transIn = 0; }
        D.plan.ending = 0;
        auto A = arrange(D.song, D.plan);
        // the chords: on your chord line's attacks, spiccato only
        std::set<long> attacks; for (auto& l : D.song.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Pad)) for (auto& nn : l.notes) attacks.insert(std::lround(nn.start * 96));
        int notes = 0, onAttack = 0, spic = 0;
        for (int p : {V1, V2, Va}) for (auto& nn : A.parts[(size_t) p]) { ++notes; onAttack += attacks.count(std::lround(nn.start * 96)) > 0; spic += nn.art == Art::Spiccato; }
        int bass = 0, bassSp = 0; for (int p : {Vc, Cb}) for (auto& nn : A.parts[(size_t) p]) { ++bass; bassSp += nn.art == Art::Spiccato; }
        int others = 0; for (int p = 0; p < kParts; ++p) if (p != V1 && p != V2 && p != Va && p != Vc && p != Cb) others += (int) A.parts[(size_t) p].size();
        std::printf("      As is: strings spiccato: %d upper notes, %d on your attacks, %d spiccato; bass %d notes (%d spiccato); others %d\n", notes, onAttack, spic, bass, bassSp, others);
        check(notes > 50 && onAttack == notes && spic == notes && bass > 20 && bassSp == bass && others == 0, "As is: the strings play your chords on your attacks, spiccato only; cellos and basses your bass; nobody else");
        for (auto& sec : D.plan.sections) sec.idea = spl;
        auto B2 = arrange(D.song, D.plan);
        int tn = 0, ts = 0; for (auto& nn : B2.parts[V1]) { ++tn; ts += nn.art == Art::Spiccato; }
        check(tn > 30 && ts == tn, "As is lead: the violins play your tune, spiccato only (" + std::to_string(ts) + "/" + std::to_string(tn) + ")");
        // live: only spiccato, only those instruments
        Plan lp = D.plan; for (auto& sec : lp.sections) sec.idea = sp;
        int liveOn = 0, liveSp = 0, liveOther = 0;
        for (int p = 0; p < kParts; ++p) { auto r = liveRecipe(D.song, lp, 0, p, {48, 55, 64, 67}, 90); if (!r.playing) continue; if (p == V1 || p == V2 || p == Va || p == Vc || p == Cb) { ++liveOn; liveSp += r.art == Art::Spiccato; } else ++liveOther; }
        std::printf("      As is live: %d strings answer (%d spiccato), %d others\n", liveOn, liveSp, liveOther);
        check(liveOn >= 4 && liveSp == liveOn && liveOther == 0, "As is live: the strings answer your chord spiccato, nobody else");
        {   // letting go of a key: nobody starts a note you didn't play, every key you still hold sounds
            int st = -1; for (int i = 0; i < (int) v.size(); ++i) if (v[(size_t) i].name == "As is: strings staccato") st = i;
            Plan sp2 = D.plan; for (auto& sec : sp2.sections) sec.idea = st;
            const std::vector<int> chord {43, 55, 59, 62, 67}, after {43, 55, 62, 67};
            bool subset = true; std::set<int> covered, covered2;
            for (int p = 0; p < kParts; ++p) {
                const auto r1 = liveRecipe(D.song, sp2, 0, p, chord, 90), r2 = liveRecipe(D.song, sp2, 0, p, after, 90);
                for (int q : r1.pitches) covered.insert(q);
                for (int q : r2.pitches) { covered2.insert(q); if (std::find(r1.pitches.begin(), r1.pitches.end(), q) == r1.pitches.end()) subset = false; }
            }
            bool all = true; for (int k : chord) all &= covered.count(k) > 0;
            bool all2 = true; for (int k : after) all2 &= covered2.count(k) > 0;
            check(subset && all && all2 && !covered2.count(59), "As is live: letting go of a key only stops it (no note you didn't play), every key you hold sounds");
        }
    }
    {   // 1.3: divisi by your library, octave doubling, time signatures like Logic, Batuta's chords for a tune alone
        Doc D = byPart(defaultDoc());
        int held = -1; { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Strings held chords") held = (int) i; }
        for (auto& sec : D.plan.sections) { sec.idea = held; sec.lead = -1; sec.flourish = -1; }
        auto A0 = arrange(D.song, D.plan);
        auto maxTogether = [] (const std::vector<PNote>& v) { int best = 0; for (size_t i = 0; i < v.size(); ++i) { int k = 0; for (size_t j = i; j < v.size() && v[j].start - v[i].start < 0.02; ++j) ++k; best = std::max(best, k); } return best; };
        D.plan.divisi[V1] = 1;
        auto A1 = arrange(D.song, D.plan);
        std::printf("      divisi by the library: violins I at most %d notes at once (Batuta's own: %d)\n", maxTogether(A1.parts[V1]), maxTogether(A0.parts[V1]));
        check(maxTogether(A1.parts[V1]) >= 3 && maxTogether(A1.parts[V1]) > maxTogether(A0.parts[V1]), "divisi Library: the track gets whole chords (its library divides them), more than Batuta's own voicing");
        {   // and the auto-divisi CC turns on
            std::vector<ArtMap> cm = presetMaps(); ArtMap mm = *findMap(cm, "ni-ss-strings"); mm.id = "dv"; mm.divisiCC = 22; cm.push_back(mm);
            D.outputs[V1].mapId = "dv";
            const auto sc = scoreFor(D, A1, V1, cm); int on = 0; for (auto& e : sc.events) on += e.kind == (uint8_t) EvKind::CC && e.data1 == 22 && e.data2 == mm.divisiOn;
            check(on > 0, "divisi Library: Batuta sends your library's auto-divisi CC (on) where the track plays chords");
        }
        {   // octave doubling: a lead on violins, also an octave above
            Doc O = byPart(defaultDoc());
            Idea mine = ideaAt(O.plan, 0); for (auto& v2 : builtInIdeas()) if (v2.name == "Violins lead") mine = v2;
            mine.mine = true; mine.layers[0].dblOct = 1; O.plan.mine.push_back(mine);
            const int id = (int) builtInIdeas().size();
            for (auto& sec : O.plan.sections) { sec.idea = id; sec.lead = -1; sec.flourish = -1; }
            auto AO = arrange(O.song, O.plan); int pairs = 0, n = (int) AO.parts[V1].size();
            for (auto& x : AO.parts[V1]) for (auto& y : AO.parts[V1]) if (std::abs(x.start - y.start) < 1e-6 && y.pitch == x.pitch + 12) { ++pairs; break; }
            const auto r = liveRecipe(O.song, O.plan, 0, V1, {72}, 90, 1.0f, 0);
            std::printf("      octave doubling: violins I %d notes, %d with their octave above; live %d pitches\n", n, pairs, (int) r.pitches.size());
            check(n > 40 && pairs * 3 >= n && r.pitches.size() == 2, "octave doubling: the layer plays its line and an octave above, written and live");
        }
        {   // time signatures like Logic
            Song S = defaultDoc().song; const auto notes = S.lines[0].notes; const int n0 = S.numAt(0);
            setMeterAt(S, 4, 5, 4);
            const bool a = S.numAt(3) == n0 && S.numAt(4) == 5 && S.numAt(S.bars - 1) == 5;
            setMeterAt(S, 8, n0, S.den);
            const bool b = S.numAt(8) == n0 && S.numAt(7) == 5;
            setMeterAt(S, 0, 3, 4);
            const bool c = S.numAt(0) == 3 && S.numAt(5) == 5 && S.numAt(9) == n0;
            removeMeterAt(S, 4);
            bool same = S.lines[0].notes.size() == notes.size(); for (size_t i = 0; same && i < notes.size(); ++i) same = std::abs(S.lines[0].notes[i].start - notes[i].start) < 1e-9;
            check(a && b && c && S.numAt(5) == 3 && same, "time signatures like Logic: bar 1 sets the song, a change lasts until the next, your notes stay in time");
        }
        {   // a tune alone: Batuta's chords, shown and kept
            Song T = defaultDoc().song;
            for (auto& l : T.lines) if (l.role != LineRole::Melody) l.notes.clear();
            analyse(T);
            const bool sug = chordsFromTune(T); const auto ghost = suggestedChordNotes(T);
            const int kept = keepSuggestedChords(T); analyse(T);
            std::printf("      a tune alone: Batuta suggests chords %s, %d notes to show; kept %d notes\n", sug ? "yes" : "no", (int) ghost.size(), kept);
            check(sug && ghost.size() > 20 && kept == (int) ghost.size() && !chordsFromTune(T), "a tune alone: Batuta's chords show as notes, and Keep writes them into your Chords and Bass lines");
        }
    }
    {   // 1.2 lead first, rhythm after: the rhythm goes under the lead (never replaces it), and the check finds the shared cellos
        Doc D = byPart(defaultDoc());
        int rh = -1, ld = -1; { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) { if (v[i].name == "Strings 8ths, accents on 1 and 3") rh = (int) i; if (v[i].name == "Cellos lead") ld = (int) i; } }
        auto& s0 = D.plan.sections[0]; s0.idea = ld; s0.lead = -1; s0.perc = -1; s0.clashFix.clear();
        chooseIdea(D.plan, s0, rh);
        std::printf("      lead alone, then a rhythm: %s\n", ideaLabel(D.plan, s0).c_str());
        check(s0.idea == rh && s0.lead == ld, "lead first: adding a rhythm keeps the lead on top");
        bool vc = false; for (auto& c : findClashes(D.plan, true)) vc |= c.section == 0 && c.part == Vc && c.kind == 0;
        check(rh >= 0 && ld >= 0 && vc, "lead first: the cellos in both are found by the orchestrator's check");
    }
    {   // 1.2 the library's own controls by CC: legato on/off on the sustain slot, legato speed, auto-divisi
        Doc C = byPart(defaultDoc());
        auto CA = arrange(C.song, C.plan);
        std::vector<ArtMap> cm = presetMaps();
        ArtMap mm = *findMap(cm, "ni-ss-strings");
        mm.id = "test-ctl"; mm.value[(size_t) Art::Legato] = -1;   // sustain and legato in one slot
        mm.legatoCC = 20; mm.speedCC = 21; mm.divisiCC = 22;
        cm.push_back(mm);
        int best = V1, most = -1;   // the strings part with the most legato notes
        for (int p : {V1, V2, Va, Vc}) { int k = 0; for (auto& x : CA.parts[(size_t) p]) k += x.art == Art::Legato; if (k > most) { most = k; best = p; } }
        C.outputs[(size_t) best].mapId = "test-ctl";
        const auto sc = scoreFor(C, CA, best, cm);
        std::set<int> leg, spd, dv; int legKeys = 0;
        for (auto& e : sc.events) {
            if (e.kind == (uint8_t) EvKind::CC && e.data1 == 20) leg.insert(e.data2);
            if (e.kind == (uint8_t) EvKind::CC && e.data1 == 21) spd.insert(e.data2);
            if (e.kind == (uint8_t) EvKind::CC && e.data1 == 22) dv.insert(e.data2);
            if (e.kind == (uint8_t) EvKind::Switch && e.data1 == mm.value[(size_t) Art::Sustain]) ++legKeys;
        }
        std::printf("      library controls on %s (%d legato notes): legato CC20 values %d, speed CC21 values %d (%d..%d), divisi CC22 values %d\n", part(best).name, most,
                    (int) leg.size(), (int) spd.size(), spd.empty() ? -1 : *spd.begin(), spd.empty() ? -1 : *spd.rbegin(), (int) dv.size());
        check(most > 0 && leg.count(127) && leg.count(0) && legKeys > 0, "library controls: legato on the sustain slot -> its key, with legato on (127) for connected lines and off (0) for the rest");
        check(spd.size() >= 2, "library controls: the legato's speed follows how fast the line moves");
        check(!dv.empty(), "library controls: auto-divisi is set (on for chords, off for lines)");
        {   // a chord then a line, all legato: legato OFF and divisi ON for the chord, then legato ON and divisi OFF for the line
            Arrangement X = CA; auto& v = X.parts[(size_t) best]; v.clear();
            auto put = [&] (double t, double l, int pi) { PNote n; n.start = t; n.len = l; n.pitch = pi; n.vel = 90; n.art = Art::Legato; n.artAuto = false; v.push_back(n); };
            for (int pi : {60, 64, 67}) put(4, 2, pi);
            put(6, 0.5, 69); put(6.5, 0.5, 71); put(7, 1, 72);
            const auto xs = scoreFor(C, X, best, cm);
            std::vector<int> l20, d22; for (auto& e : xs.events) if (e.kind == (uint8_t) EvKind::CC) { if (e.data1 == 20) l20.push_back(e.data2); if (e.data1 == 22) d22.push_back(e.data2); }
            std::printf("      chord then line: legato CC20 %s, divisi CC22 %s\n", l20.size() >= 2 ? (std::to_string(l20[0]) + " then " + std::to_string(l20[1])).c_str() : "-", d22.size() >= 2 ? (std::to_string(d22[0]) + " then " + std::to_string(d22[1])).c_str() : "-");
            check(l20.size() >= 2 && l20[0] == mm.legatoOff && l20[1] == mm.legatoOn, "library controls: several notes at once turn the legato OFF (sustains on the same slot), the line turns it back ON");
            check(d22.size() >= 2 && d22[0] == mm.divisiOn && d22[1] == mm.divisiOff, "library controls: the chord turns the library's divisi ON, the line OFF");
        }
        {   // 1.11: a library with its own key for sustain and for legato: the chord plays the sustain key, the line the legato key (no legato CC)
            ArtMap own = mm; own.id = "test-own"; own.value[(size_t) Art::Legato] = own.value[(size_t) Art::Sustain] + 1; own.value2.fill(-1);
            std::vector<ArtMap> cm2 = cm; cm2.push_back(own);
            Doc C2 = C; C2.outputs[(size_t) best].mapId = "test-own";
            Arrangement X = CA; auto& v = X.parts[(size_t) best]; v.clear();
            auto put = [&] (double t, double l, int pi) { PNote n; n.start = t; n.len = l; n.pitch = pi; n.vel = 90; n.art = Art::Legato; n.artAuto = false; v.push_back(n); };
            for (int pi : {60, 64, 67}) put(4, 2, pi);
            put(6, 0.5, 69); put(6.5, 0.5, 71); put(7, 1, 72);
            const auto xs = scoreFor(C2, X, best, cm2);
            std::vector<int> keys; int cc20 = 0, d22on = 0;
            for (auto& e : xs.events) { if (e.kind == (uint8_t) EvKind::Switch) keys.push_back(e.data1); if (e.kind == (uint8_t) EvKind::CC && e.data1 == 20) ++cc20; if (e.kind == (uint8_t) EvKind::CC && e.data1 == 22 && e.data2 == own.divisiOn) ++d22on; }
            std::printf("      own keys: chord then line: keys %s, legato CC sent %d times\n", keys.size() >= 2 ? (std::to_string(keys[0]) + " then " + std::to_string(keys[1])).c_str() : "-", cc20);
            check(keys.size() >= 2 && keys[0] == own.value[(size_t) Art::Sustain] && keys[1] == own.value[(size_t) Art::Legato] && cc20 == 0 && d22on > 0,
                  "library controls: own keys for sustain and legato -> the chord plays the sustain key (divisi on), the line the legato key, no legato CC");
        }
        Doc N = byPart(defaultDoc()); auto none = scoreFor(N, CA, best, presetMaps());
        bool quiet = true; for (auto& e : none.events) quiet &= !(e.kind == (uint8_t) EvKind::CC && (e.data1 == 20 || e.data1 == 21 || e.data1 == 22));
        check(quiet, "library controls: nothing sent when a library has none");
    }
    {   // 1.13 your keys in the song's key: the white keys are its notes, or each key goes to the nearest one
        Song ks; KeySpan k; k.startBar = 0; k.endBar = 100; k.tonic = 5; k.mode = 1; ks.keys.push_back(k);   // F Dorian: F G Ab Bb C D Eb
        std::vector<int> w; for (int key : {60, 62, 64, 65, 67, 69, 71, 72}) w.push_back(whiteKeyNote(ks, 0, key, 1));
        const std::vector<int> wantW = {65, 67, 68, 70, 72, 74, 75, 77};
        std::printf("      F Dorian, white keys C4..C5 -> %d %d %d %d %d %d %d %d; C#4 -> %d, D#4 -> %d\n", w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], whiteKeyNote(ks, 0, 61, 1), whiteKeyNote(ks, 0, 63, 1));
        check(w == wantW && whiteKeyNote(ks, 0, 61, 1) == 66 && whiteKeyNote(ks, 0, 63, 1) == 67, "white keys: C plays the key's first note, D its second... (a black key: the note outside the key above)");
        std::printf("      nearest: E4 -> %d, A4 -> %d, B4 -> %d, F4 -> %d\n", whiteKeyNote(ks, 0, 64, 2), whiteKeyNote(ks, 0, 69, 2), whiteKeyNote(ks, 0, 71, 2), whiteKeyNote(ks, 0, 65, 2));
        check(whiteKeyNote(ks, 0, 64, 2) == 63 && whiteKeyNote(ks, 0, 69, 2) == 68 && whiteKeyNote(ks, 0, 71, 2) == 70 && whiteKeyNote(ks, 0, 65, 2) == 65, "nearest: a key outside the song's key goes to the nearest note of the key");
        check(whiteKeyNote(ks, 0, 64, 0) == 64, "off: every key plays itself");
    }
    {   // 1.2 Flourish: decoration in front of the music, never on the tune's instruments; your own line replaces Batuta's
        Doc F = demoDoc((int) demoNames().size() - 1);
        auto FA = arrange(F.song, F.plan);
        int withF = 0, played = 0; bool clean = true;
        for (int si = 0; si < (int) F.plan.sections.size(); ++si) {
            const auto& sec = F.plan.sections[(size_t) si];
            if (sec.flourish < 0) continue;
            ++withF;
            const double a = F.song.barStart(sec.startBar), z = F.song.barStart(sec.endBar);
            int n = 0;
            for (int p = 0; p < kParts; ++p) for (auto& x : FA.parts[(size_t) p]) if (x.flourish && x.start >= a - 1.0 - 1e-6 && x.start < z) {
                ++n; const Role r = FA.cells[(size_t) si][(size_t) p].role;
                if (x.start >= a && (r == Role::Melody || r == Role::SecondVoice)) clean = false;
            }
            played += n > 0;
        }
        std::printf("      flourish: %s, %d sections with a flourish, %d play it\n", F.song.title.c_str(), withF, played);
        check(withF >= 4 && played == withF, "flourish: every section with a flourish plays it");
        check(clean, "flourish: never on the instruments playing the tune");
        // your own flourish line, in "First flight": exactly your notes, on the flourish's instruments
        int ff = -1; for (int i = 0; i < (int) F.plan.sections.size(); ++i) if (F.plan.sections[(size_t) i].name == "First flight") ff = i;
        const double a = F.song.barStart(F.plan.sections[(size_t) ff].startBar);
        const auto chordsBefore = F.song.chords.size();
        Line l; l.name = "Flourish"; l.role = LineRole::Flourish; l.on = true;
        for (int k = 0; k < 3; ++k) { SNote x; x.start = a + 1 + k; x.len = 0.5; x.pitch = 84 + k * 2; x.vel = 80; x.id = 9000 + k; l.notes.push_back(x); }
        F.song.lines.push_back(l); analyse(F.song);
        auto FB = arrange(F.song, F.plan);
        int mineN = 0; for (auto& x : FB.parts[(size_t) Gl]) if (x.flourish && x.start >= a && x.start < a + 4) ++mineN;
        std::printf("      your flourish line in First flight: glockenspiel plays %d of its notes there\n", mineN);
        check(mineN == 3, "flourish: your own flourish line replaces Batuta's, played by the flourish's instruments");
        check(F.song.chords.size() == chordsBefore, "flourish: your flourish line never changes the chords Batuta reads");
        {   // the Mixer's Flourish fader: its notes at that volume (CC7), nothing sent until you move it
            Doc G = demoDoc((int) demoNames().size() - 1); auto GA = arrange(G.song, G.plan); const auto gm = presetMaps();
            int mr = -1; for (int i = 0; i < (int) G.plan.sections.size(); ++i) if (G.plan.sections[(size_t) i].name == "Moonrise") mr = i;
            int ov1 = 0; for (int o = 0; o < kParts; ++o) if (G.outputs[(size_t) o].part == V1) ov1 = o;
            auto vols = [&] (const Doc& D) { std::set<int> v; for (auto& e : scoreFor(D, GA, ov1, gm).events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 7) v.insert(e.data2); return v; };
            const auto before = vols(G);
            G.plan.flourishDb[G.plan.sections[(size_t) mr].flourish] = -6;
            const auto after = vols(G);
            std::printf("      flourish fader: violins I volumes before %d, after -6 dB: %s\n", (int) before.size(), after.count(90) ? "90 on the runs" : "?");
            check(before.empty() && after.count(71), "flourish: the Mixer's flourish fader sets its notes' volume, nothing before");
        }
    }
    {   // 1.2 the orchestrator's check: whole parts for whole sections
        Doc C = byPart(defaultDoc());
        auto idx = [] (const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
        const int rh = idx("Strings 8ths, accents on 1 and 3"), vl = idx("Violins lead"), cv = idx("Cellos, violas a 3rd above");
        for (auto& sc : C.plan.sections) { sc.idea = rh; sc.lead = -1; sc.perc = -1; }
        C.plan.sections[0].lead = vl; C.plan.sections[1].lead = cv;
        auto cl = findClashes(C.plan, true);
        std::string txt; for (auto& c : cl) txt += std::string(part(c.part).name) + "@" + std::to_string(c.section) + (c.kind ? " (2nd voice)" : "") + " -> " + (c.to >= 0 ? part(c.to).name : "2nd track") + "; ";
        std::printf("      clashes: %s\n", txt.c_str());
        auto find = [&] (int si, int p) -> const Clash* { for (auto& c : cl) if (c.section == si && c.part == p) return &c; return nullptr; };
        const Clash* a = find(0, V1); const Clash* b = find(1, Vc); const Clash* sv = find(1, Va);
        check(a && a->kind == 0 && a->to == V2, "check: violins lead over the strings' 8ths -> Violins I's 8ths move to Violins II (who already play them)");
        check(b && b->kind == 0 && b->to >= 0 && part(b->to).family == Family::Strings, "check: cellos lead -> the cellos' rhythm part moves to a string section");
        check(sv && sv->kind == 1 && sv->to >= 0 && part(sv->to).family != Family::Strings, "check: the violas' second voice moves whole to a free instrument that blends");
        for (auto& c : cl) applyClashFix(C.plan, c, 0);
        check(findClashes(C.plan, true).empty(), "check: all fixed, nothing left to ask");
        auto CA = arrange(C.song, C.plan);
        // section 0: violins I play only the tune; section 1: the second voice on its new instrument, the violas in the rhythm
        bool v1only = true, svMoved = false, vaRhythm = false;
        const Role r0 = CA.cells[0][(size_t) V1].role; v1only = r0 == Role::Melody;
        if (sv && sv->to >= 0) svMoved = CA.cells[1][(size_t) sv->to].role == Role::SecondVoice;
        vaRhythm = CA.cells[1][(size_t) Va].role != Role::SecondVoice && CA.cells[1][(size_t) Va].role != Role::Rest;
        std::printf("      after: A violins I %s; B second voice on %s, violas %s\n", roleName(r0), sv && sv->to >= 0 ? part(sv->to).name : "-", roleName(CA.cells[1][(size_t) Va].role));
        check(v1only && svMoved && vaRhythm, "check: after the fixes each instrument plays one part");
        bool shared = false; for (int p = 0; p < kParts; ++p) shared |= sharedWithLead(C.plan, C.plan.sections[0], p) || sharedWithLead(C.plan, C.plan.sections[1], p);
        check(!shared, "check: fixed parts no longer ask for a second track");
    }
    {   // 1.2 every idea, every keyboard mode: who answers your keyboard, and in range
        Doc E = byPart(defaultDoc());
        const int n = ideaCount(E.plan);
        int rh = 0; { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Strings 8ths, accents on 1 and 3") rh = (int) i; }
        const std::vector<int> held = {43, 50, 55, 59, 74};   // the bass, a chord, the tune from C4 (Logic's names)
        const std::vector<int> mono = {43, 74};
        int combos = 0, outOfRange = 0, wrongWho = 0, silentSplit = 0, oneInst = 0; std::string firstBad;
        auto bad = [&] (const std::string& w) { if (firstBad.empty()) firstBad = w; };
        for (int i = 0; i < n; ++i) {
            const Idea& id = ideaAt(E.plan, i);
            const int kind = ideaKind(id);
            Section live; live.name = "LIVE"; live.startBar = 0; live.endBar = E.song.bars;
            if (kind == 2) { live.idea = rh; live.lead = i; } else live.idea = i;
            Plan P = E.plan; P.sections = {live}; P.barIdea.clear();
            std::array<CellInfo, kParts> cells; for (int q = 0; q < kParts; ++q) cells[(size_t) q] = resolveCell(P, E.song, 0, q, P.colour);
            // both hands (split at C4)
            int playing = 0;
            for (int p = 0; p < kParts; ++p) {
                const auto r = liveRecipe(E.song, P, 0, p, held, 90, 1.0f, 2, -1, mono); ++combos;
                if (!r.playing) continue; ++playing;
                for (int q : r.pitches) if (q < part(p).low || q > part(p).high) { ++outOfRange; bad(id.name + ": " + part(p).name + " out of range (split)"); }
            }
            if (playing == 0 && kind != 3) { ++silentSplit; bad(id.name + ": nobody answers both hands"); }
            // one line at a time: only the instruments of that line
            for (LineRole lr : {LineRole::Melody, LineRole::Harmony, LineRole::Bass, LineRole::Flourish}) {
                const auto fparts = partsOfLine(E.song, P, 0, (int) lr);
                for (int p = 0; p < kParts; ++p) {
                    const auto r = liveRecipe(E.song, P, 0, p, held, 90, 1.0f, 1, (int) lr, mono); ++combos;
                    if (!r.playing) continue;
                    for (int q : r.pitches) if (q < part(p).low || q > part(p).high) { ++outOfRange; bad(id.name + ": " + part(p).name + " out of range (one line)"); }
                    const Role ro = cells[(size_t) p].role;
                    bool ok = true;
                    if (lr == LineRole::Melody) ok = ro == Role::Melody || ro == Role::SecondVoice;
                    else if (lr == LineRole::Harmony) ok = ro == Role::Harmony || ro == Role::Rhythm || ro == Role::Pad || ro == Role::Bass;   // 1.4.6: the whole accompaniment
                    else if (lr == LineRole::Bass) ok = ro == Role::Bass;
                    else ok = std::find(fparts.begin(), fparts.end(), p) != fparts.end();
                    if (!ok) { ++wrongWho; bad(id.name + ": " + part(p).name + " answers the " + lineRoleName(lr) + " line as " + roleName(ro)); }
                }
            }
            // one instrument: only it
            for (int p = 0; p < kParts; ++p) { const auto r = liveRecipe(E.song, P, 0, p, held, 90, 1.0f, 3, V1, mono); ++combos; if (r.playing && p != V1) { ++oneInst; bad(id.name + ": " + part(p).name + " answers 'only Violin I'"); } }
        }
        std::printf("      every idea live: %d combinations; out of range %d, wrong instrument %d, silent with both hands %d, one-instrument leaks %d%s%s\n", combos, outOfRange, wrongWho, silentSplit, oneInst, firstBad.empty() ? "" : "; first: ", firstBad.c_str());
        check(outOfRange == 0, "every idea live: every note inside its instrument's range");
        check(wrongWho == 0, "every idea live: one line at a time, only that line's instruments answer");
        check(oneInst == 0, "every idea live: one instrument, only it answers");
        check(silentSplit == 0, "every idea live: with both hands, someone always answers");
        // a lead's second voice live: the idea's interval (a 3rd above, a 3rd below...), not always SMART
        int svChecked = 0, svWrong = 0; std::string firstSv;
        for (int i = 0; i < n; ++i) {
            const Idea& id = ideaAt(E.plan, i);
            if (ideaKind(id) != 2) continue;
            for (auto& l : id.layers) {
                if (l.role != Role::SecondVoice || l.var < 2 || l.parts.empty()) continue;
                const std::string nm = secondVoiceName(l.var);
                const bool above = nm.find("3rd above") != std::string::npos, below = nm.find("3rd below") != std::string::npos;
                if (!above && !below) continue;
                Section live; live.idea = rh; live.lead = i; live.startBar = 0; live.endBar = E.song.bars;
                Plan P = E.plan; P.sections = {live};
                const auto r = liveRecipe(E.song, P, 0, l.parts[0], {74}, 90, 1.0f, 1, (int) LineRole::Melody, {74});
                if (!r.playing || r.pitches.empty()) continue;
                ++svChecked;
                const int iv = ((r.pitches.back() - 74) % 12 + 12) % 12;
                if (above ? (iv != 3 && iv != 4) : (iv != 8 && iv != 9)) { ++svWrong; if (firstSv.empty()) firstSv = id.name + " (" + nm + "): interval " + std::to_string(iv); }
            }
        }
        std::printf("      second voices live: %d checked, %d with the wrong interval%s%s\n", svChecked, svWrong, firstSv.empty() ? "" : "; first: ", firstSv.c_str());
        check(svChecked > 0 && svWrong == 0, "every idea live: a lead's second voice uses its idea's interval");
        // and written: every idea, its notes in range
        int arrOut = 0; std::string firstArr;
        Doc W = byPart(defaultDoc()); W.plan.sections.resize(std::min<size_t>(2, W.plan.sections.size()));
        for (int i = 0; i < n; ++i) {
            for (auto& sc : W.plan.sections) { sc.idea = ideaKind(ideaAt(W.plan, i)) == 2 ? rh : i; sc.lead = ideaKind(ideaAt(W.plan, i)) == 2 ? i : -1; sc.flourish = i % 7 - 1; }
            auto WA = arrange(W.song, W.plan);
            for (int p = 0; p < kParts; ++p) for (auto& x : WA.parts[(size_t) p]) if (x.pitch < part(p).low || x.pitch > part(p).high) { ++arrOut; if (firstArr.empty()) firstArr = ideaAt(W.plan, i).name + ": " + part(p).name + " " + std::to_string(x.pitch); }
        }
        std::printf("      every idea written (with a lead or a flourish): notes out of range %d%s%s\n", arrOut, firstArr.empty() ? "" : "; first: ", firstArr.c_str());
        check(arrOut == 0, "every idea written: every note inside its instrument's range");
    }
    // ================================================================ 1.4
    {
        const auto maps = presetMaps();
        // every articulation has a name, a short name and a fallback that stays in the instrument
        bool named = true; for (int a = 0; a < (int) Art::Count; ++a) named &= std::string(artName((Art) a)).size() > 2 && std::string(artShort((Art) a)).size() > 1;
        check(named, "1.4 articulations: every one has a name (" + std::to_string((int) Art::Count) + ")");
        check(artFitsPart(V1, Art::Sordino) && artFitsPart(V1, Art::Harmonics) && artFitsPart(Vc, Art::ColLegno) && artFitsPart(V1, Art::Bartok) && artFitsPart(Va, Art::SulPont) && artFitsPart(V2, Art::Glissando),
              "1.4 strings: con sordino, harmonics, col legno, Bartok, sul ponticello, glissando");
        check(artFitsPart(Hn, Art::Stopped) && !artFitsPart(Tp, Art::Stopped) && artFitsPart(Tp, Art::Sordino) && artFitsPart(Tb, Art::Fall) && artFitsPart(Fl, Art::Flutter) && !artFitsPart(Fl, Art::Pizzicato),
              "1.4 winds and brass: stopped only on horns, muted, falls, flutter tongue; no pizzicato on a flute");
        check(artFitsPart(Ti, Art::Roll) && artFitsPart(Ti, Art::Choke) && artFitsPart(Gl, Art::Roll) && artFitsPart(Hp, Art::Glissando) && artFitsPart(Hp, Art::Bisbigliando) && !artFitsPart(Pn1, Art::Roll),
              "1.4 timpani roll and damped, glockenspiel roll, harp glissando and bisbigliando, nothing on the piano");
        check(std::string(artNameFor(Tp, Art::Sordino)) == "Muted" && std::string(artNameFor(V1, Art::Sordino)) == "Con sordino" && std::string(artNameFor(Ti, Art::Choke)) == "Damped",
              "1.4 names by instrument: brass Muted, strings Con sordino, timpani Damped");
        {   // not in the library: the nearest one it has
            ArtMap m; m.by = SwitchBy::KeySwitch; m.value[(size_t) Art::Sustain] = 24; m.value[(size_t) Art::Spiccato] = 25; m.value[(size_t) Art::Pizzicato] = 26; m.value[(size_t) Art::Tremolo] = 27;
            check(fallbackArt(m, Art::Sordino) == Art::Sustain && fallbackArt(m, Art::ColLegno) == Art::Spiccato && fallbackArt(m, Art::Bartok) == Art::Pizzicato && fallbackArt(m, Art::SulPont) == Art::Tremolo && fallbackArt(m, Art::Flautando) == Art::Sustain,
                  "1.4 not mapped: con sordino plays Sustain, col legno Spiccato, Bartok Pizzicato, sul ponticello Tremolo, flautando Sustain");
            m.value[(size_t) Art::Sordino] = 30;
            check(fallbackArt(m, Art::Sordino) == Art::Sordino, "1.4 mapped: con sordino is your library's own");
        }
        {   // timpani rolls: kept in the arrangement, played as strokes when the library has no roll, held when it has one
            Doc t = byPart(demoDoc(2)); auto TA = arrange(t.song, t.plan);
            int rolls = 0; double at = -1, len = 0; for (auto& n : TA.parts[Ti]) if (n.art == Art::Roll) { ++rolls; if (at < 0) { at = n.start; len = n.len; } }
            check(rolls > 0, "1.4 timpani rolls stay rolls in the arrangement (" + std::to_string(rolls) + ")");
            int o = -1; for (int i = 0; i < kParts; ++i) if (t.outputs[(size_t) i].part == Ti) o = i;
            t.outputs[(size_t) o].mapId = "ni-ss-percussion";
            auto sc = scoreFor(t, TA, o, maps);
            int strokes = 0; for (auto& e : sc.events) if (e.kind == (uint8_t) EvKind::Note && e.start >= at - 1e-6 && e.start < at + len - 1e-6) ++strokes;
            check(strokes >= 8, "1.4 a timpani roll with no roll in the library: fast strokes (" + std::to_string(strokes) + " in " + std::to_string(len) + " beats)");
            ArtMap tm; tm.id = "test-timp"; tm.by = SwitchBy::KeySwitch; tm.value[(size_t) Art::Hit] = 24; tm.value[(size_t) Art::Roll] = 25;
            auto maps2 = maps; maps2.push_back(tm); t.outputs[(size_t) o].mapId = "test-timp";
            auto sc2 = scoreFor(t, TA, o, maps2);
            int held = 0, rollSw = 0, hitAfter = 0; double rollEnd = at + len;
            for (auto& e : sc2.events) {
                if (e.kind == (uint8_t) EvKind::Note && e.start >= at - 0.1 && e.start < rollEnd - 0.05) ++held;   // (the next hit, humanized, can land a hair early)
                if (e.kind == (uint8_t) EvKind::Switch && e.data1 == 25) ++rollSw;
                if (e.kind == (uint8_t) EvKind::Switch && e.data1 == 24 && e.start > at) ++hitAfter;
            }
            check(held == 1 && rollSw >= 1, "1.4 a timpani roll your library has: its key switch and one held note (" + std::to_string(held) + " held, " + std::to_string(rollSw) + " switches, at " + std::to_string(at) + " len " + std::to_string(len) + ")");
            check(hitAfter >= 1 || TA.parts[Ti].back().start <= at, "1.4 after the roll: back to normal hits");
        }
        // ---- percussion
        const auto& cat = percCatalog();
        check(cat.size() >= 34, "1.4 percussion: " + std::to_string(cat.size()) + " instruments beyond the orchestra's own");
        Doc pd = demoDoc(9); pd.plan.batutaPerc = true;   // 1.9.2: Batuta's own percussion is off by default; tested here with it on
        check((int) pd.extra.size() == (int) cat.size() - 2 && outputCount(pd) == kParts + (int) cat.size() - 2, "1.4 a new song: every percussion instrument has its own output (1.69.4: the bass winds are the orchestra's)");
        auto PA = arrangeDoc(pd);
        int writtenFor = 0, notes = 0; for (auto& v : PA.perc) { writtenFor += !v.empty(); notes += (int) v.size(); }
        check(writtenFor >= 6 && notes > 50, "1.4 Batuta writes for the percussion (" + std::to_string(writtenFor) + " instruments, " + std::to_string(notes) + " notes)");
        {   // not everything at once: a few instruments per section
            int worst = 0;
            for (size_t si = 0; si < pd.plan.sections.size(); ++si) {
                const double a = pd.song.barStart(pd.plan.sections[si].startBar), b = pd.song.barStart(pd.plan.sections[si].endBar);
                int here = 0; for (auto& v : PA.perc) { for (auto& n : v) if (n.start >= a && n.start < b) { ++here; break; } }
                worst = std::max(worst, here);
            }
            check(worst <= 7, "1.4 a few percussion instruments per section, not all at once (at most " + std::to_string(worst) + ")");
        }
        bool inRange = true; for (size_t k = 0; k < cat.size(); ++k) if (cat[k].tuned) for (auto& n : PA.perc[k]) inRange &= n.pitch >= cat[k].low && n.pitch <= cat[k].high;
        check(inRange, "1.4 tuned percussion stays in range");
        {   // its score: an output with notes
            int o = percOutput(pd, (int) [&] { for (size_t k = 0; k < cat.size(); ++k) if (!PA.perc[k].empty()) return k; return (size_t) 0; }());
            auto sc = scoreFor(pd, PA, o, maps);
            int nn = 0; for (auto& e : sc.events) nn += e.kind == (uint8_t) EvKind::Note;
            check(o >= kParts && nn > 0, "1.4 a percussion output plays its notes (" + std::to_string(nn) + ")");
        }
        {   // the instruments that sound are chosen first
            Doc q = pd; q.avail.assign((size_t) outputCount(q), 1);
            for (size_t k = 0; k < cat.size(); ++k) if (percOutput(q, (int) k) >= 0) q.avail[(size_t) percOutput(q, (int) k)] = 0;   // 1.86: -1 is "not switched on" (ASan)
            const int tri = [&] { for (size_t k = 0; k < cat.size(); ++k) if (std::string(cat[k].id) == "triangle") return (int) k; return 0; }();
            const int sh = [&] { for (size_t k = 0; k < cat.size(); ++k) if (std::string(cat[k].id) == "shakers") return (int) k; return 0; }();
            for (int k : {tri, sh}) if (percOutput(q, k) >= 0) q.avail[(size_t) percOutput(q, k)] = 1;
            auto QA = arrangeDoc(q);
            check(!QA.perc[(size_t) tri].empty() || !QA.perc[(size_t) sh].empty(), "1.4 with only a triangle and shakers, Batuta writes for them");
        }
        // ---- versions
        Doc vd = byPart(demoDoc(9)); vd.plan.colour = Colour::Chamber; vd.plan.batutaPerc = true;   // 1.9.2: with Batuta's own percussion and bass winds on
        Output solo; solo.part = V1; solo.version = 3; solo.track = "Violin I solo"; vd.extra.push_back(solo);
        const int vo = kParts + (int) vd.extra.size() - 1;
        check(outputLabel(vd, vo) == outputLabel(vd, outputOfPart(vd, V1)) + "c", "1.4 a version's number: the instrument's, with a letter (" + outputLabel(vd, vo) + ")");
        check(templateTrackName(vd, vo).rfind(outputLabel(vd, vo).size() == 2 ? "0" : "", 0) == 0, "1.4 the Logic template names it with its number first (" + templateTrackName(vd, vo) + ")");
        {   // 1.4.2: numbers in order down the list, versions under their instrument with a letter
            const auto ord = outputOrder(vd); int n = 0; bool seq = true, verOk = true;
            for (int o : ord) { const auto& x = outputAt(vd, o);
                if (x.perc < 0 && x.version > 0) verOk &= outputLabel(vd, o) == outputLabel(vd, outputOfPart(vd, x.part)) + "c";
                else seq &= outputLabel(vd, o) == std::to_string(++n); }
            check(seq && verOk && n == outputCount(vd) - 1, "1.4.2 outputs numbered 1, 2, 3... down the list, a version as 3c (" + std::to_string(n) + " numbers)");
            std::vector<std::string> pn; for (int o : ord) if (outputGroup(vd, o) == OutGroup::Percussion) { std::string s = outputAt(vd, o).perc >= 0 ? percCatalog()[(size_t) outputAt(vd, o).perc].name : part(outputAt(vd, o).part).name; for (auto& c : s) c = (char) std::tolower((unsigned char) c); pn.push_back(s); }
            check(pn.size() > 30 && std::is_sorted(pn.begin(), pn.end()), "1.4.2 the percussion in alphabetical order (" + pn.front() + ", " + pn[1] + ", " + pn[2] + "...)");
            // 1.69.4: the bass clarinet and the contrabassoon are instruments of the orchestra: their own outputs, under the clarinet and the bassoon
            const int ob = outputOfPart(vd, BCl), oc = outputOfPart(vd, Cbn);
            const auto pos = [&] (int o) { return (int) (std::find(ord.begin(), ord.end(), o) - ord.begin()); };
            check(ob >= 0 && oc >= 0 && outputGroup(vd, ob) == OutGroup::Woodwinds && outputGroup(vd, oc) == OutGroup::Woodwinds
                  && pos(ob) == pos(outputOfPart(vd, Cl)) + 1 && pos(oc) == pos(outputOfPart(vd, Bn)) + 1, "1.4.2 the bass clarinet under the clarinet, the contrabassoon under the bassoon, in the woodwinds");
            for (auto& sx : vd.plan.sections) { sx.cells[BCl].role = Role::Pad; sx.cells[BCl].figure = Figure::Sustain; sx.cells[Cbn].role = Role::Bass; }
            auto WA = arrangeDoc(vd);
            bool rng = true; int wn = 0; for (int w : {(int) BCl, (int) Cbn}) for (auto& nn : WA.parts[(size_t) w]) { ++wn; rng &= nn.pitch >= part(w).low && nn.pitch <= part(w).high; }
            std::printf("      bass clarinet %zu, contrabassoon %zu notes\n", WA.parts[BCl].size(), WA.parts[Cbn].size()); check(wn > 0 && rng, "1.4.2 Batuta writes for the bass winds, in their range (" + std::to_string(wn) + " notes)");
            auto sw = scoreFor(vd, WA, ob, maps); int sn = 0; for (auto& e : sw.events) sn += e.kind == (uint8_t) EvKind::Note;
            check(sn > 0 && outputAt(vd, ob).mapId == "ni-ss-woodwinds", "1.4.2 the bass winds play, with the woodwinds' key switches (" + std::to_string(sn) + " notes)");
            // the Symphony Series percussion keys: one key per articulation
            const ArtMap* pk = nullptr; for (auto& m : maps) if (m.id == "ni-ss-perc-keys") pk = &m;
            check(pk && pk->value[(size_t) Art::Hit] == 48 && pk->value[(size_t) Art::Edge] == 52 && pk->value[(size_t) Art::Roll] == 55 && pk->value[(size_t) Art::Swell] == 57 && pk->value[(size_t) Art::Flam] == 59,
                  "1.4.2 Symphony Series percussion: hits C2, edge E2, trem G2, cresc A2, flam B2");
            int keyed = -1; for (size_t i = 0; i < percCatalog().size() && keyed < 0; ++i) if (!percCatalog()[i].tuned && !WA.perc[i].empty()) keyed = (int) i;
            const int ko = percOutput(vd, keyed);
            check(ko >= 0 && outputAt(vd, ko).mapId == "ni-ss-perc-keys", "1.4.2 untuned percussion starts on the Symphony Series keys");
            if (ko >= 0) { auto sk = scoreFor(vd, WA, ko, maps); bool onlyKeys = true; int kn = 0;
                for (auto& e : sk.events) if (e.kind == (uint8_t) EvKind::Note) { ++kn; const int p = e.data1; onlyKeys &= p == 48 || p == 50 || p == 52 || p == 55 || p == 57 || p == 59; }
                check(kn > 0 && onlyKeys, "1.4.2 it plays on those keys only (" + std::to_string(kn) + " notes)"); }
            // a roll into the next section: the crescendo roll
            Doc rd = vd; auto RA = WA;
            const int ko2 = ko >= 0 ? ko : kParts; const int kk = outputAt(rd, ko2).perc;
            if (kk >= 0 && rd.plan.sections.size() > 1) {
                const double b1 = rd.song.barStart(rd.plan.sections[1].startBar);
                PNote r; r.start = b1 - 2.0; r.len = 2.0; r.artAuto = false; r.pitch = 60; r.vel = 90; r.art = Art::Roll;
                RA.perc[(size_t) kk] = {r};
                auto sr = scoreFor(rd, RA, ko2, maps); bool a2 = false; for (auto& e : sr.events) a2 |= e.kind == (uint8_t) EvKind::Note && e.data1 == 57;
                check(a2, "1.4.2 a roll into the next section uses the crescendo roll (A2)");
            }
        }
        auto VA = arrangeDoc(vd);
        int melSec = -1; for (size_t si = 0; si < vd.plan.sections.size(); ++si) if (VA.cells[si][V1].role == Role::Melody) { melSec = (int) si; break; }
        check(melSec >= 0 && playersFor(vd, melSec, V1) == 3, "1.4 Chamber: the violins' tune goes to the solo violin");
        auto so = scoreFor(vd, VA, vo, maps), en = scoreFor(vd, VA, outputOfPart(vd, V1), maps);
        int sn = 0, enIn = 0; const double ma = vd.song.barStart(vd.plan.sections[(size_t) std::max(0, melSec)].startBar), mb = vd.song.barStart(vd.plan.sections[(size_t) std::max(0, melSec)].endBar);
        for (auto& e : so.events) sn += e.kind == (uint8_t) EvKind::Note;
        for (auto& e : en.events) enIn += e.kind == (uint8_t) EvKind::Note && e.start >= ma + 0.1 && e.start < mb - 0.1;
        check(sn > 0 && enIn == 0, "1.4 the solo version plays it, the ensemble rests there (" + std::to_string(sn) + " notes)");
        { Doc b = vd; b.plan.colour = Colour::Balanced; check(playersFor(b, std::max(0, melSec), V1) == 0, "1.4 Balanced: the ensemble plays"); }
        { Doc c = vd; c.plan.sections[(size_t) std::max(0, melSec)].cells[V1].players = 1; check(playersFor(c, std::max(0, melSec), V1) == 0, "1.4 your choice wins: Ensemble in Chamber"); }
        { Doc c = vd; c.avail.assign((size_t) outputCount(c), 1); c.avail[(size_t) vo] = 0; check(playersFor(c, std::max(0, melSec), V1) == 0, "1.4 a solo version that can't sound: the ensemble plays it"); }
        // ---- arranging for what you have: the tune never goes to a silent instrument
        {
            Doc a = byPart(demoDoc(9)); a.extra.clear();
            auto AA = arrangeDoc(a);
            int s0 = -1, mp = -1; for (size_t si = 0; si < a.plan.sections.size() && s0 < 0; ++si) for (int p = 0; p < kParts; ++p) if (AA.cells[si][(size_t) p].role == Role::Melody) { s0 = (int) si; mp = p; break; }
            a.avail.assign((size_t) outputCount(a), 1);
            for (int o = 0; o < kParts; ++o) if (a.outputs[(size_t) o].part == mp) a.avail[(size_t) o] = 0;
            auto AB = arrangeDoc(a);
            int who = -1; for (int p = 0; p < kParts; ++p) if (AB.cells[(size_t) s0][(size_t) p].role == Role::Melody) { who = p; break; }
            check(mp >= 0 && who >= 0 && who != mp && AB.parts[(size_t) mp].empty(), std::string("1.4 the ") + (mp >= 0 ? part(mp).name : "?") + " can't sound: the tune goes to the " + (who >= 0 ? part(who).name : "nobody"));
        }
        {   // 1.4.1: the Mixer's PERC group (and each percussion fader) reaches the percussion section
            Doc m = demoDoc(9); m.plan.batutaPerc = true; auto MA = arrangeDoc(m);
            int k = -1; for (size_t q = 0; q < MA.perc.size() && k < 0; ++q) if (!MA.perc[q].empty()) k = (int) q;
            const int o = percOutput(m, k);
            const int si = sectionAt(m.plan, m.song.barAt(MA.perc[(size_t) std::max(0, k)].front().start + 1e-6));
            m.plan.tweaks[m.plan.sections[(size_t) si].idea].groupDb[3] = -12;
            auto sc = scoreFor(m, MA, o, maps);
            int cc7 = -1; for (auto& e : sc.events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 7) { cc7 = e.data2; break; }
            check(cc7 > 0 && cc7 < 127, "1.4.1 the Mixer's PERC group sets the percussion section's volume (CC7 " + std::to_string(cc7) + ")");
            m.plan.tweaks[m.plan.sections[(size_t) si].idea].trackDb[kPercMixBase + k] = -12;
            auto sc2 = scoreFor(m, MA, o, maps);
            int cc7b = -1; for (auto& e : sc2.events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 7) { cc7b = e.data2; break; }
            check(cc7b > 0 && cc7b < cc7, "1.4.1 and its own fader, on top (CC7 " + std::to_string(cc7b) + ")");
        }
        // ---- saved and opened again
        {
            Doc a = vd; a.plan.sections[0].cells[V1].players = 4; a.extra[0].linkedEver = true;
            check(a.extra.size() > cat.size() - 2, "1.4 versions and percussion in one project");
        }
    }
    // ================================================================ 1.9.1
    {
        // the order of instruments
        { const int B = kPercItem;
          int bc = -1, cb = -1, xy = -1, tri = -1; for (size_t k = 0; k < percCatalog().size(); ++k) { const std::string id = percCatalog()[k].id; if (id == "bassclarinet") bc = (int) k; if (id == "contrabassoon") cb = (int) k; if (id == "xylophone") xy = (int) k; if (id == "triangle") tri = (int) k; }
          auto o = scoreOrder({Sn, Vc, Fr2, Hp, Bn, Cl, Fl, Tp, Gl, Pn1, Ti, Fr1}, {tri, cb, bc, xy});
          std::string got; for (int it : o) got += (got.empty() ? "" : ", ") + std::string(it >= B ? percCatalog()[(size_t) (it - B)].name : part(it).name);
          std::printf("      score order: %s\n", got.c_str());
          const std::vector<int> want {Pn1, Hp, Fr1, Vc, Tp, Fl, Cl, B + bc, Bn, B + cb, Fr2, Gl, Sn, Ti, B + tri, B + xy};   // 1.84.3: Backstage's order
          check(o == want, "1.84.3 Ideas list instruments in Backstage's order: keys and harp, strings, brass, woodwinds (bass clarinet, contrabassoon after theirs), choir, percussion A to Z"); }
        // choosing ideas: what you pick is what plays, and a full-ensemble idea is the whole section again
        {
            Doc d = demoDoc(9); auto& sc = d.plan.sections[0];
            int ens = -1, ens2 = -1, rhy = -1, lead = -1, perc = -1;
            for (int i = 0; i < ideaCount(d.plan); ++i) { const int k = ideaKind(ideaAt(d.plan, i)); if (k == 0) { if (ens < 0) ens = i; else if (ens2 < 0) ens2 = i; } if (k == 1 && rhy < 0) rhy = i; if (k == 2 && lead < 0) lead = i; if (k == 3 && perc < 0) perc = i; }
            chooseIdea(d.plan, sc, rhy); chooseIdea(d.plan, sc, lead); chooseIdea(d.plan, sc, perc);
            const bool layered = sc.idea == rhy && sc.lead == lead && sc.perc == perc;
            chooseIdea(d.plan, sc, ens);
            const bool cleared = sc.idea == ens && sc.lead == -1 && sc.perc == -1;
            chooseIdea(d.plan, sc, ens2); const bool again = sc.idea == ens2;
            chooseIdea(d.plan, sc, rhy); const bool back = sc.idea == rhy;
            chooseIdea(d.plan, sc, ens); const bool notStuck = sc.idea == ens && sc.lead == -1;
            check(layered && cleared && again && back && notStuck, "1.9.1 the idea you pick plays: a rhythm + a lead + percussion, then a full ensemble alone, then any other (never stuck)");
        }
        // percussion only where the idea plays it: the marimba and tambourine don't join a strings idea after a take
        {
            int strings = -1; for (int i = 0; i < (int) builtInIdeas().size() && strings < 0; ++i) {
                const Idea& id = builtInIdeas()[(size_t) i]; if (ideaKind(id) != 0) continue;
                bool drums = false; for (auto& l : id.layers) { for (int p : l.parts) drums |= isDrum(p) || p == Ti; drums |= !l.perc.empty(); }
                if (!drums) strings = i; }
            Doc d = demoDoc(9);
            for (auto& x : d.plan.sections) { x.idea = strings; x.lead = -1; x.perc = -1; x.percCells.clear(); }
            auto A = arrangeDoc(d);
            size_t pn = 0; std::string who; for (size_t k = 0; k < A.perc.size(); ++k) if (!percIsWind((int) k) && !A.perc[k].empty()) { pn += A.perc[k].size(); who += std::string(" ") + percCatalog()[k].name; }
            if (pn) std::printf("      plays:%s\n", who.c_str());
            check(strings >= 0 && pn == 0, std::string("1.9.1 ") + (strings >= 0 ? builtInIdeas()[(size_t) strings].name : "?") + ": no percussion section joins an idea without percussion (" + std::to_string(pn) + " notes)");
        }
        // 1.9.2: no idea plays drums, timpani or percussion it doesn't name (songs: fills, flourishes, Batuta's own picks)
        {
            int bad = 0, checked = 0; std::string which;
            for (int i = 0; i < (int) builtInIdeas().size(); ++i) {
                const Idea& id = builtInIdeas()[(size_t) i]; if (ideaKind(id) == 3) continue;
                std::set<int> named; bool namedPerc = false;
                for (auto& l : id.layers) { for (int p : l.parts) named.insert(p); namedPerc |= !l.perc.empty(); }
                Doc d = demoDoc(9);
                for (auto& x : d.plan.sections) { x.idea = i; x.lead = -1; x.perc = -1; x.percCells.clear(); x.transIn = 0; x.flourish = -1; }   // no transitions or flourishes you chose
                auto A = arrangeDoc(d); ++checked;
                std::string extra;
                for (int p : {Bd, Sn, Cy, Tm, Ti}) if (!named.count(p) && !A.parts[(size_t) p].empty()) extra += std::string(part(p).name) + "(" + std::to_string(A.parts[(size_t) p].size()) + ") ";
                if (!namedPerc) for (size_t k = 0; k < A.perc.size(); ++k) if (!percIsWind((int) k) && !A.perc[k].empty()) extra += std::string(percCatalog()[k].name) + "(" + std::to_string(A.perc[k].size()) + ") ";
                if (!extra.empty()) { ++bad; if (bad <= 15) which += "\n        " + id.name + ": " + extra; }
            }
            std::printf("      %d ideas, %d with percussion they don't name%s\n", checked, bad, which.c_str());
            check(bad == 0, "1.9.2 no idea plays drums, timpani or percussion it doesn't name (" + std::to_string(bad) + ")");
        }
        // 1.9.2: percussion with no library in Logic: the orchestra's glockenspiel or cymbals play it instead
        {
            int mar = -1, idm = -1;
            for (size_t k = 0; k < percCatalog().size(); ++k) if (std::string(percCatalog()[k].id) == "marimba") mar = (int) k;
            for (int i = 0; i < (int) builtInIdeas().size() && idm < 0; ++i) for (auto& l : builtInIdeas()[(size_t) i].layers) if (std::find(l.perc.begin(), l.perc.end(), mar) != l.perc.end()) { idm = i; break; }
            Doc d = demoDoc(9);
            for (auto& x : d.plan.sections) { x.idea = idm; x.lead = -1; x.perc = -1; x.percCells.clear(); x.transIn = 0; x.flourish = -1; }
            auto A = arrangeDoc(d);
            const int og = outputOfPart(d, Gl);
            auto count = [&] (const Doc& dd) { int n = 0; for (auto& e : scoreFor(dd, A, og, maps).events) n += e.kind == (uint8_t) EvKind::Note; return n; };
            const int before = count(d);
            d.avail.assign((size_t) outputCount(d), 1); if (percOutput(d, mar) >= 0) d.avail[(size_t) percOutput(d, mar)] = 0;   // the marimba has no library, the glockenspiel has one
            const int after = count(d);
            std::printf("      %s: marimba %zu notes; glockenspiel plays %d notes, %d with the marimba standing in\n", idm >= 0 ? builtInIdeas()[(size_t) idm].name.c_str() : "?", A.perc[(size_t) mar].size(), before, after);
            check(idm >= 0 && !A.perc[(size_t) mar].empty() && after >= before + (int) A.perc[(size_t) mar].size() / 2, "1.9.2 a marimba with no library in Logic plays on the glockenspiel");
        }
        // 1.9.2: a take an eighth late after a count-in goes onto the beat (the grid alone can't tell an eighth late from on time)
        {
            Doc d = demoDoc(9); const auto& sg = d.song;
            std::vector<SNote> t; auto add = [&] (double at, int p) { SNote n; n.start = at; n.pitch = p; n.len = 0.4; n.vel = 90; t.push_back(n); };
            for (int b = 4; b < 6; ++b) { const double b0 = sg.barStart(b); add(b0, 60); add(b0 + 1, 62); add(b0 + 2, 64); add(b0 + 3, 65); }
            // 1.56: late means a little late (80 ms here); a take that starts on the off-beat is how you played it
            const double sh = 0.080 * sg.bpm / 60.0;
            auto late = t; for (auto& n : late) n.start += sh;
            auto off = t; for (auto& n : off) n.start += 0.5;
            const double b = takeLateness(sg, late, sg.barStart(4)), c = takeLateness(sg, t, sg.barStart(4)), e = takeLateness(sg, off, sg.barStart(4));
            std::printf("      80 ms late (%.3f beats), with the count-in %.3f; on time %.3f; starting on the off-beat %.3f\n", sh, b, c, e);
            check(std::abs(b - sh) < 0.03 && c == 0 && e == 0, "1.56 REC after a count-in: a take 80 ms late goes onto the beat; on time, or starting off the beat, stays as played");
        }
        // 1.9.4: each idea into its own place: a lead replaces the lead, a rhythm the rhythm, percussion the percussion; an ensemble everything
        {
            Doc d = demoDoc(9); auto& sc = d.plan.sections[0];
            std::vector<int> by[4]; for (int i = 0; i < ideaCount(d.plan); ++i) by[ideaKind(ideaAt(d.plan, i))].push_back(i);
            const int R1 = by[1][0], R2 = by[1][1], L1 = by[2][0], L2 = by[2][1], P1 = by[3][0], P2 = by[3][1], E = by[0][0];
            sc.idea = R1; sc.lead = L1; sc.perc = P1;
            pickIdea(d.plan, sc, P2); const bool a = sc.idea == R1 && sc.lead == L1 && sc.perc == P2;
            pickIdea(d.plan, sc, L2); const bool b = sc.idea == R1 && sc.lead == L2 && sc.perc == P2;
            pickIdea(d.plan, sc, R2); const bool c = sc.idea == R2 && sc.lead == L2 && sc.perc == P2;
            pickIdea(d.plan, sc, E);  const bool e = sc.idea == E && sc.lead < 0 && sc.perc < 0;
            pickIdea(d.plan, sc, P1); const bool f = sc.idea == E && sc.perc == P1;
            check(a && b && c && e && f, "1.9.4 percussion replaces only the percussion, a lead only the lead, a rhythm only the rhythm; a full ensemble everything");
        }
        // 1.9.4: a shape for everyone, anywhere on the timeline (crossing bar lines), moved anywhere
        {
            Doc d = demoDoc(9);
            UserShape u; u.part = -1; u.start = 5.5; u.end = 9.25; u.kind = Shape::Cresc; d.plan.userShapes.push_back(u);
            auto A = arrangeDoc(d);
            auto has = [&] (const Arrangement& X, double a, double z) { int n = 0; for (int p = 0; p < kParts; ++p) for (auto& m : X.shapes[(size_t) p]) n += m.mine && std::abs(m.start - a) < 1e-6 && std::abs(m.end - z) < 1e-6 && m.kind == Shape::Cresc; return n; };
            const int n1 = has(A, 5.5, 9.25);
            moveShape(d.plan, d.song, (int) d.plan.userShapes.size() - 1, 21.75, 26.5);
            auto B = arrangeDoc(d);
            const int n2 = has(B, 21.75, 26.5), n0 = has(B, 5.5, 9.25);
            check(n1 == kParts && n2 == kParts && n0 == 0, "1.9.4 a crescendo for everyone lands anywhere (across bar lines) and moves anywhere (" + std::to_string(n1) + ", " + std::to_string(n2) + ")");
        }
        // 1.48: one instrument recorded as is: your mod wheel shapes that instrument only, not the whole tune or rhythm
        {
            Doc d = demoDoc(9);
            Line L; L.name = "Cello as is"; L.role = LineRole::Melody; L.player = Vc; L.notes.push_back({4.0, 4.0, 48, 90});
            d.song.lines.push_back(L); const int li = (int) d.song.lines.size() - 1;
            const auto before = d.expr.master; const auto beforeM = d.expr.melody;
            recordWheel(d, {li}, {{4.0, 0.2f}, {6.0, 0.9f}}, 4.0, 8.0);
            const int si = sectionAt(d.plan, d.song.barAt(5.0));
            LineDyn how = LineDyn::Batuta;
            const Line* forCello = wheelLine(d, Vc, 5.0, Role::Melody, si, &how);
            const Line* forViolin = wheelLine(d, V1, 5.0, Role::Melody, si, &how);
            const Line* forViola = wheelLine(d, Va, 5.0, Role::Harmony, si, &how);
            check(forCello != nullptr && forViolin == nullptr && forViola == nullptr && d.expr.master == before && d.expr.melody == beforeM,
                  "1.48 one instrument as is: the wheel you played shapes only that instrument (the rhythm and melody curves stay)");
            auto A = arrangeDoc(d);
            Doc d0 = demoDoc(9); d0.song.lines.push_back(L); auto A0 = arrangeDoc(d0);
            const float c1 = dynamicsRaw(d, A, Vc, 4.5, false), c0 = dynamicsRaw(d0, A0, Vc, 4.5, false);
            const float v1 = dynamicsRaw(d, A, V1, 4.5, false), v0 = dynamicsRaw(d0, A0, V1, 4.5, false);
            std::printf("    cello %.3f (was %.3f), violins %.3f (was %.3f)\n", c1, c0, v1, v0);
            check(std::abs(c1 - c0) > 0.02f && std::abs(v1 - v0) < 1e-4f, "1.48 the cello's dynamics follow your wheel there; the violins' don't change");
        }
        // 1.41: bars added in the sketch join the section they land in; a section made longer gets empty bars in the score
        {
            Doc d = demoDoc(9);
            const size_t n0 = d.plan.sections.size(); const int bars0 = d.song.bars;
            const int a0 = d.plan.sections[0].startBar, e0 = d.plan.sections[0].endBar, s1 = d.plan.sections[1].startBar;
            insertEmptyBars(d, a0 + 2, 1);   // inside the first section
            const bool inside = d.plan.sections.size() == n0 && d.plan.sections[0].endBar == e0 + 1 && d.plan.sections[1].startBar == s1 + 1 && d.song.bars == bars0 + 1;
            const int e1 = d.plan.sections[0].endBar;
            insertEmptyBars(d, e1, 2);   // at its end (a longer section)
            const bool atEnd = d.plan.sections.size() == n0 && d.plan.sections[0].endBar == e1 + 2 && d.plan.sections[1].startBar == s1 + 3 && d.song.bars == bars0 + 3;
            deleteBars(d, d.plan.sections[0].endBar - 3, 3);   // shorter again
            const bool back = d.plan.sections.size() == n0 && d.plan.sections[0].endBar == e0 && d.plan.sections[1].startBar == s1 && d.song.bars == bars0;
            check(inside && atEnd && back, "1.41 empty bars join their section (inside or at its end), and taking them out puts everything back");
        }
        // 1.39: a shape chosen for a whole bar (the close-up's footer) can be picked up and moved to another bar
        {
            Doc d = demoDoc(9);
            const int p = V1, bar = 2;
            BarEdit e; e.part = p; e.bar = bar; e.shape = Shape::Cresc; d.plan.setEdit(e);
            auto A = arrangeDoc(d);
            const double bs = d.song.barStart(bar);
            const ShapeMark* m = nullptr; for (auto& x : A.shapes[(size_t) p]) if (x.mine && std::abs(x.start - bs) < 1e-6) m = &x;
            int idx = m ? takeShape(d.plan, A, d.song, p, *m) : -1;
            if (idx >= 0) moveShape(d.plan, d.song, idx, d.song.barStart(5), d.song.barStart(6));
            auto B = arrangeDoc(d);
            int at5 = 0, at2 = 0; for (auto& x : B.shapes[(size_t) p]) { at5 += x.mine && x.kind == Shape::Cresc && std::abs(x.start - d.song.barStart(5)) < 1e-6; at2 += x.mine && x.kind == Shape::Cresc && std::abs(x.start - bs) < 1e-6; }
            check(m && idx >= 0 && at5 == 1 && at2 == 0, "1.39 a whole bar's crescendo can be picked up and dragged to another bar");
        }
        // 1.9.4: a section's own balance: a fader moves only the section it's in
        {
            Doc d = demoDoc(9);
            const int id = d.plan.sections[0].idea; for (auto& x : d.plan.sections) { x.idea = id; x.lead = -1; x.perc = -1; }
            int p = -1; for (auto& l : ideaAt(d.plan, id).layers) if (!l.parts.empty() && mixGroup(d.plan, id, l.parts[0]) == 0) { p = l.parts[0]; break; }
            d.plan.sections[0].mix[id].groupDb[0] = -12;
            const int a = levelFor(d.plan, d.plan.sections[0], p, 0, false), b = levelFor(d.plan, d.plan.sections[1], p, 0, false);
            check(p >= 0 && a == ccFromDb(-12) && b == -1, "1.9.4 the Mixer in one section leaves the others as they are (" + std::to_string(a) + ", " + std::to_string(b) + ")");
        }
        // 1.9.4: every ensemble re-orchestrates every idea: only its players, and the tune, the bass and the chords always there
        {
            int bad = 0, total = 0; std::string which;
            for (size_t ei = 1; ei < ensembles().size(); ++ei) {
                const auto& E = ensembles()[ei];
                for (int i = 0; i < (int) builtInIdeas().size(); i += 11) {
                    const Idea& id = builtInIdeas()[(size_t) i]; if (ideaKind(id) != 0) continue;
                    Doc d = demoDoc(9);
                    for (auto& x : d.plan.sections) { x.idea = i; x.lead = -1; x.perc = -1; x.transIn = 0; x.flourish = -1; }
                    d.plan.ensemble = (int) ei; d.plan.partOn.fill(false); for (int q : E.parts) d.plan.partOn[(size_t) q] = true;
                    auto A = arrangeDoc(d); ++total;
                    std::string outside; bool tune = false, bass = false, chords = false;
                    for (int q = 0; q < kParts; ++q) {
                        if (A.parts[(size_t) q].empty()) continue;
                        if (!d.plan.partOn[(size_t) q]) outside += std::string(part(q).name) + " ";
                    }
                    for (size_t si = 0; si < A.cells.size(); ++si) for (int q = 0; q < kParts; ++q) { const Role r = A.cells[si][(size_t) q].role; if (!d.plan.partOn[(size_t) q]) continue; tune |= r == Role::Melody; bass |= r == Role::Bass; chords |= r == Role::Harmony || r == Role::Pad; }
                    bool wantsBass = false, wantsChords = false; for (auto& l : id.layers) { wantsBass |= l.role == Role::Bass; wantsChords |= l.role == Role::Harmony || l.role == Role::Pad; }
                    const bool ok = outside.empty() && tune && (!wantsBass || bass || E.parts.size() <= 3) && (!wantsChords || chords || E.parts.size() <= 3);
                    if (!ok) { ++bad; if (bad <= 12) which += "\n        " + std::string(E.name) + " / " + id.name + (outside.empty() ? "" : ": outside " + outside) + (tune ? "" : " no tune") + (!wantsBass || bass ? "" : " no bass") + (!wantsChords || chords ? "" : " no chords"); }
                }
            }
            std::printf("      ensembles: %d idea x ensemble pairs, %d wrong%s\n", total, bad, which.c_str());
            check(bad == 0, "1.9.4 every ensemble plays every idea with its own players: the tune, the bass and the chords always there");
            // and an ensemble without percussion has none of Batuta's either (a percussion idea you chose stays)
            Doc d = demoDoc(9); d.plan.batutaPerc = true;
            for (size_t k = 0; k < percCatalog().size(); ++k) if (!percIsWind((int) k)) { const int o = percOutput(d, (int) k); (void) o; }
            auto A0 = arrangeDoc(d); size_t before = 0; for (size_t k = 0; k < A0.perc.size(); ++k) if (!percIsWind((int) k)) before += A0.perc[k].size();
            int ei = -1; for (size_t k = 0; k < ensembles().size(); ++k) if (std::string(ensembles()[k].name) == "Strings and piano") ei = (int) k;
            d.plan.ensemble = ei; d.plan.partOn.fill(false); for (int q : ensembles()[(size_t) ei].parts) d.plan.partOn[(size_t) q] = true;
            for (auto& x : d.plan.sections) if (x.perc >= 0) x.perc = -1;
            auto A1 = arrangeDoc(d); size_t after = 0; for (size_t k = 0; k < A1.perc.size(); ++k) if (!percIsWind((int) k)) after += A1.perc[k].size();
            check(after == 0, "1.9.4 strings and piano: no percussion (" + std::to_string(before) + " notes before, " + std::to_string(after) + " after)");
            {   // 1.9.5: the brass ensemble too (its timpani isn't a percussion section), even with a percussion idea chosen
                Doc b = demoDoc(9); b.plan.batutaPerc = true;
                int bi = -1; for (size_t k = 0; k < ensembles().size(); ++k) if (std::string(ensembles()[k].name) == "Brass ensemble") bi = (int) k;
                b.plan.ensemble = bi; b.plan.partOn.fill(false); for (int q : ensembles()[(size_t) bi].parts) b.plan.partOn[(size_t) q] = true;
                for (int i = 0; i < (int) builtInIdeas().size(); ++i) if (ideaKind(builtInIdeas()[(size_t) i]) == 3) { b.plan.sections[1].perc = i; break; }
                auto B = arrangeDoc(b); size_t n = 0; for (size_t k = 0; k < B.perc.size(); ++k) if (!percIsWind((int) k)) n += B.perc[k].size();
                for (int q = 0; q < kParts; ++q) if (isDrum(q)) n += B.parts[(size_t) q].size();
                check(n == 0, "1.9.5 brass ensemble: no percussion section, no drums (" + std::to_string(n) + " notes)");
            }
        }
        // 1.9.5: every combination in a section (an ensemble or a rhythm, a lead, percussion, in any order, as they come or
        // edited into your own copies), in every ensemble: never a silent section, the accompaniment and the tune there
        {
            std::vector<int> byK[4]; for (int i = 0; i < (int) builtInIdeas().size(); ++i) byK[ideaKind(builtInIdeas()[(size_t) i])].push_back(i);
            auto isTune = [] (Role r) { return r == Role::Melody || r == Role::SecondVoice || r == Role::Countermelody || r == Role::AsWritten; };
            int tot = 0, bad = 0; std::string which;
            for (size_t ei = 0; ei < ensembles().size(); ++ei) for (int j = 0; j < 2; ++j) for (int edit = 0; edit < 3; ++edit) for (int len = 1; len <= 3; ++len) {
                int pick[4]; for (int k = 0; k < 4; ++k) pick[k] = byK[k][(size_t) ((j * 37 + k * 11 + (int) ei * 5) % (int) byK[k].size())];
                int n = 1; for (int q = 0; q < len; ++q) n *= 4;
                for (int code = 0; code < n; ++code) {
                    Doc d = demoDoc(9);
                    d.plan.ensemble = (int) ei; d.plan.partOn.fill(ensembles()[ei].parts.empty()); for (int q : ensembles()[ei].parts) d.plan.partOn[(size_t) q] = true;
                    const int si = 1; auto& S = d.plan.sections[si]; S.lead = -1; S.perc = -1; S.transIn = 0; S.flourish = -1;
                    int ids[4] = {pick[0], pick[1], pick[2], pick[3]};
                    if (edit > 0) for (int k = 0; k < 4; ++k) {
                        Idea c = tweaked(d.plan, ids[k]); c.mine = true; c.family = "Mine"; c.name += " (mine)";
                        auto unused = [&] (std::initializer_list<int> qs) { for (int q : qs) { bool u = false; for (auto& l2 : c.layers) for (int pp : l2.parts) u |= pp == q; if (!u) return q; } return -1; };
                        if (edit == 1 && !c.layers.empty()) {
                            Layer l = c.layers[0];
                            if (k == 1) { const int q = unused({Fl, Ob, V1, Tp, Cl}); if (q >= 0) { l.role = Role::Melody; l.figure = Figure::Line; l.parts = {q}; c.layers.push_back(l); } }
                            if (k == 2) { const int q = unused({Va, Hn, Cl, V2, Bn, Hp}); if (q >= 0) { l.role = Role::Harmony; l.figure = Figure::Sustain; l.parts = {q}; c.layers.push_back(l); } }
                            if (k == 0) c.layers[0].octave = 1;
                        }
                        if (edit == 2) {
                            if (k == 2 && !c.layers.empty()) c.layers[0].role = Role::Harmony;
                            if (k == 1) for (auto& l : c.layers) if (l.role == Role::Bass) { l.role = Role::Melody; break; }
                            if (k == 0) for (auto& l : c.layers) if (isTune(l.role)) { l.role = Role::Counter; break; }
                        }
                        d.plan.mine.push_back(c); ids[k] = (int) builtInIdeas().size() + (int) d.plan.mine.size() - 1;
                    }
                    int c = code; std::string seq; for (int q = 0; q < len; ++q) { const int k = c % 4; c /= 4; chooseIdea(d.plan, S, ids[k]); seq += "ERLP"[k]; }
                    auto A = arrangeDoc(d); ++tot;
                    const double t0 = d.song.barStart(S.startBar), t1 = d.song.barStart(S.endBar);
                    auto cnt = [&] (const std::vector<PNote>& v) { int m = 0; for (auto& x : v) if (x.start >= t0 - 1e-6 && x.start < t1 - 1e-6) ++m; return m; };
                    int total = 0, mel = 0, acc = 0;
                    for (int p = 0; p < kParts; ++p) { const int m = cnt(A.parts[(size_t) p]); total += m; if (isDrum(p) || p == Ti) continue; if (isTune(A.cells[si][(size_t) p].role)) mel += m; else acc += m; }
                    for (auto& v : A.perc) total += cnt(v);
                    const int mk = ideaKind(ideaAt(d.plan, S.idea));
                    std::string why;
                    if (total == 0) why += " silent";
                    if ((mk == 0 || mk == 1) && acc == 0) why += " no accompaniment";
                    if ((S.lead >= 0 || mk == 0 || mk == 2) && mel == 0) why += " no tune";
                    // live, the keyboard split at C4
                    bool lo = false, hi = false; std::vector<int> keys = {48, 55, 64, 72, 76};
                    for (int p = 0; p < kParts; ++p) { auto r = liveRecipe(d.song, d.plan, si, p, keys, 90, 1.0f, 2, -1, keys); if (!r.playing || r.pitches.empty()) continue; (isTune(A.cells[si][(size_t) p].role) ? hi : lo) = true; }
                    if ((mk == 0 || mk == 1) && !lo) why += " live: no accompaniment";
                    if ((S.lead >= 0 || mk == 0 || mk == 2) && !hi) why += " live: no tune";
                    if (!why.empty()) { ++bad; if (bad <= 10) which += "\n        " + std::string(ensembles()[ei].name) + " edit" + std::to_string(edit) + " " + seq + ":" + why; }
                }
            }
            std::printf("      combinations: %d, %d wrong%s\n", tot, bad, which.c_str());
            check(bad == 0, "1.9.5 every combination of ideas in a section, in every ensemble, edited or not: never silent, the accompaniment and the tune there (also live)");
        }
        // 1.9.5: the Mixer keeps working with a lead and percussion on top: every fader a card shows moves something there
        {
            int bad = 0, tot = 0; std::string which;
            for (int j = 0; j < 12; ++j) {
                Doc d = demoDoc(9); d.plan.batutaPerc = true;
                std::vector<int> byK[4]; for (int i = 0; i < (int) builtInIdeas().size(); ++i) byK[ideaKind(builtInIdeas()[(size_t) i])].push_back(i);
                const int si = 1; auto& S = d.plan.sections[si];
                chooseIdea(d.plan, S, byK[j % 2][(size_t) (j * 13) % byK[j % 2].size()]);
                chooseIdea(d.plan, S, byK[2][(size_t) (j * 7) % byK[2].size()]);
                if (j % 3 != 0) chooseIdea(d.plan, S, byK[3][(size_t) (j * 5) % byK[3].size()]);
                for (int idea : {S.idea, S.lead, S.perc}) {
                    if (idea < 0) continue;
                    for (int g = 0; g < 4; ++g) {
                        bool shows = false;
                        for (int p = 0; p < kParts; ++p) if (mixGroup(d.plan, idea, p) == g) for (int md = 0; md < 3; ++md) shows |= mixIdea(d.plan, S, p, md) == idea;
                        bool anyPerc = false; for (auto& x : d.extra) anyPerc |= x.perc >= 0 && !percIsWind(x.perc);
                        if (g == 3 && percMixIdea(d.plan, S) == idea && anyPerc) shows = true;
                        if (!shows) continue;
                        ++tot;
                        std::vector<int> before; for (int o = 0; o < outputCount(d); ++o) before.push_back(outputLevel(d, o, si, 0, false));
                        Doc e = d; auto& t = e.plan.sections[si].mix[idea]; t = IdeaTweak(); t.groupDb[(size_t) g] = -12;
                        bool moved = false; for (int o = 0; o < outputCount(e); ++o) moved |= outputLevel(e, o, si, 0, false) != before[(size_t) o] || outputLevel(e, o, si, 2, false) != outputLevel(d, o, si, 2, false);
                        if (!moved) { ++bad; if (bad <= 8) which += "\n        " + ideaAt(d.plan, idea).name + " group " + std::to_string(g); }
                    }
                }
            }
            std::printf("      mixer faders with a lead and percussion on top: %d, %d move nothing%s\n", tot, bad, which.c_str());
            check(tot > 20 && bad == 0, "1.9.5 with a lead and percussion on top, every fader the Mixer shows moves its tracks there");
        }
        // 1.9.8: the Mixer follows who really plays: in every ensemble, with a lead and percussion on top, each fader a
        // card shows moves exactly the tracks playing that part of that idea there (not the instruments the idea names
        // on paper, which the ensemble may have left resting), and every track that plays follows one of them
        {
            int tot = 0, bad = 0, badOld = 0, orphan = 0; std::string which;
            const auto& E = ensembles();
            std::vector<int> byK[4]; for (int i = 0; i < (int) builtInIdeas().size(); ++i) byK[ideaKind(builtInIdeas()[(size_t) i])].push_back(i);
            for (size_t ei = 0; ei < E.size(); ++ei) for (int j = 0; j < 6; ++j) {
                Doc d = demoDoc(9); d.plan.batutaPerc = true;
                if (ei > 0) { d.plan.ensemble = (int) ei; d.plan.partOn.fill(false); for (int q : E[ei].parts) d.plan.partOn[(size_t) q] = true; }
                const int si = 1; auto& S = d.plan.sections[(size_t) si];
                chooseIdea(d.plan, S, byK[j % 2][(size_t) (j * 17 + (int) ei * 5) % byK[j % 2].size()]);
                if (j >= 2) chooseIdea(d.plan, S, byK[2][(size_t) (j * 7 + (int) ei * 3) % byK[2].size()]);
                if (j >= 4) chooseIdea(d.plan, S, byK[3][(size_t) (j * 5 + (int) ei) % byK[3].size()]);
                const Arrangement A = arrangeDoc(d);
                const double t0 = d.song.barStart(S.startBar), t1 = d.song.barStart(S.endBar);
                std::array<bool, kParts> plays {};
                for (int p = 0; p < kParts; ++p) for (auto& n : A.parts[(size_t) p]) if (!n.flourish && n.start >= t0 - 1e-6 && n.start < t1 - 1e-6) { plays[(size_t) p] = true; break; }
                const auto pc = sectionCells(d.song, d.plan, si);
                for (int p = 0; p < kParts; ++p) if (plays[(size_t) p] && pc[(size_t) p].mixIdea < 0) { ++orphan; if (orphan <= 4) which += "\n        " + std::string(E[ei].name) + ": " + part(p).name + " plays but follows no fader"; }
                std::vector<int> ideas; for (int x : {S.idea, S.lead, S.perc}) if (x >= 0 && std::find(ideas.begin(), ideas.end(), x) == ideas.end()) ideas.push_back(x);
                for (int idea : ideas) for (int g = 0; g < 4; ++g) {
                    std::set<int> shown;
                    for (int o = 0; o < kParts && o < outputCount(d); ++o) {
                        const int p = outputAt(d, o).part;
                        int gp = mixGroup(d.plan, idea, p, &pc[(size_t) p]);
                        if (gp < 0 && S.lead == idea && sharedWithLead(d.plan, S, p)) gp = mixGroup(d.plan, idea, p);
                        if (gp == g) shown.insert(o);
                    }
                    if (shown.empty()) continue;
                    ++tot;
                    Doc e = d; auto& t = e.plan.sections[(size_t) si].mix[idea]; t = IdeaTweak(); t.groupDb[(size_t) g] = -12;
                    std::set<int> moved, movedOld;
                    for (int o = 0; o < kParts && o < outputCount(d); ++o) {
                        if (outputLevel(e, o, si, 0, false, &A.cells) != outputLevel(d, o, si, 0, false, &A.cells) || outputLevel(e, o, si, 2, false) != outputLevel(d, o, si, 2, false)) moved.insert(o);
                        if (outputLevel(e, o, si, 0, false) != outputLevel(d, o, si, 0, false) || outputLevel(e, o, si, 2, false) != outputLevel(d, o, si, 2, false)) movedOld.insert(o);
                    }
                    bool restsMove = false; for (int o : moved) restsMove |= !plays[(size_t) outputAt(d, o).part] && !(S.lead == idea && sharedWithLead(d.plan, S, outputAt(d, o).part));
                    bool playingMissed = false; for (int o : shown) playingMissed |= plays[(size_t) outputAt(d, o).part] && !moved.count(o);
                    if (moved.empty() || restsMove || playingMissed) { ++bad; if (bad <= 8) which += "\n        " + std::string(E[ei].name) + " / " + ideaAt(d.plan, idea).name + " group " + std::to_string(g) + (moved.empty() ? " moves nothing" : restsMove ? " moves resting tracks" : " misses a playing track");
                        if (bad <= 8) for (int o : moved) if (!plays[(size_t) outputAt(d, o).part]) which += std::string(" ") + part(outputAt(d, o).part).name + "(" + roleName(pc[(size_t) outputAt(d, o).part].role) + "," + pc[(size_t) outputAt(d, o).part].layer + ")"; }
                    bool oldWrong = movedOld.empty(); for (int o : shown) oldWrong |= plays[(size_t) outputAt(d, o).part] && !movedOld.count(o);
                    for (int o : movedOld) oldWrong |= !plays[(size_t) outputAt(d, o).part] && !(S.lead == idea && sharedWithLead(d.plan, S, outputAt(d, o).part));
                    badOld += oldWrong;
                }
            }
            std::printf("      mixer faders in every ensemble: %d, %d wrong (before 1.9.8: %d), %d playing tracks with no fader%s\n", tot, bad, badOld, orphan, which.c_str());
            check(tot > 100 && bad == 0 && orphan == 0, "1.9.8 the Mixer follows who really plays: every fader moves the tracks playing it there, in every ensemble");
        }
        // 1.9.9: the extra instruments (the percussion section, the bass winds) follow the Mixer too: every one that plays
        // in a section moves with a fader of an idea there (the one that asks for it, or whoever owns the bass)
        {
            int tot = 0, bad = 0; std::string which;
            std::vector<int> byK[4]; for (int i = 0; i < (int) builtInIdeas().size(); ++i) byK[ideaKind(builtInIdeas()[(size_t) i])].push_back(i);
            std::vector<int> withPerc; for (int i = 0; i < (int) builtInIdeas().size(); ++i) { bool any = false; for (auto& l : builtInIdeas()[(size_t) i].layers) any |= !l.perc.empty(); if (any) withPerc.push_back(i); }
            for (int j = 0; j < 24; ++j) {
                Doc d = demoDoc(9); d.plan.batutaPerc = true;
                const int si = 1; auto& S = d.plan.sections[(size_t) si];
                chooseIdea(d.plan, S, withPerc[(size_t) (j * 7) % withPerc.size()]);
                if (j % 3 == 1) chooseIdea(d.plan, S, byK[2][(size_t) (j * 5) % byK[2].size()]);
                if (j % 3 == 2) chooseIdea(d.plan, S, byK[3][(size_t) (j * 11) % byK[3].size()]);
                if (j % 4 == 3) { const auto& E = ensembles()[(size_t) (1 + j % 5)]; d.plan.ensemble = 1 + j % 5; d.plan.partOn.fill(false); for (int q : E.parts) d.plan.partOn[(size_t) q] = true; }
                const Arrangement A = arrangeDoc(d);
                const double t0 = d.song.barStart(S.startBar), t1 = d.song.barStart(S.endBar);
                for (int o = kParts; o < outputCount(d); ++o) {
                    const int k = outputAt(d, o).perc; if (k < 0 || (size_t) k >= A.perc.size()) continue;
                    bool plays = false; for (auto& n : A.perc[(size_t) k]) if (n.start >= t0 - 1e-6 && n.start < t1 - 1e-6) { plays = true; break; }
                    if (!plays) continue;
                    ++tot; bool moved = false;
                    const int before = outputLevel(d, o, si, 0, false, &A.cells);
                    for (int idea : {S.idea, S.lead, S.perc}) { if (idea < 0) continue; for (int g = 0; g < 4 && !moved; ++g) { Doc e = d; auto& t = e.plan.sections[(size_t) si].mix[idea]; t = IdeaTweak(); t.groupDb[(size_t) g] = -12; moved |= outputLevel(e, o, si, 0, false, &A.cells) != before; } }
                    if (!moved) { ++bad; if (bad <= 6) which += "\n        " + std::string(percCatalog()[(size_t) k].name) + " in " + ideaAt(d.plan, S.idea).name; }
                }
            }
            std::printf("      extra instruments playing: %d, %d no fader moves%s\n", tot, bad, which.c_str());
            check(tot > 10 && bad == 0, "1.9.9 every extra instrument that plays follows a Mixer fader of an idea in its section");
        }
        // 1.9.9: an instrument's mod wheel range in one section: its CC1 stays inside it there, and the rest of the song doesn't move
        {
            Doc d = demoDoc(9); const int si = 1;
            int p = -1; { const auto A0 = arrangeDoc(d); const double a = d.song.barStart(d.plan.sections[si].startBar), b = d.song.barStart(d.plan.sections[si].endBar);
                for (int q : {V1, V2, Va, Vc, Hn, Fl}) { for (auto& n : A0.parts[(size_t) q]) if (n.start >= a && n.start < b) { p = q; break; } if (p >= 0) break; } }
            const auto maps = presetMaps();
            auto cc1In = [&] (const Doc& x, int sec, int& lo, int& hi) {
                const auto A = arrangeDoc(x); const int o = outputOfPart(x, p); auto sc = scoreFor(x, A, o, maps);
                lo = 128; hi = -1; const double a = x.song.barStart(x.plan.sections[(size_t) sec].startBar) + 1.0, b = x.song.barStart(x.plan.sections[(size_t) sec].endBar);
                for (auto& e : sc.events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 1 && e.start >= a && e.start < b) { lo = std::min(lo, (int) e.data2); hi = std::max(hi, (int) e.data2); } };
            int lo0, hi0, lo1, hi1, olo0, ohi0, olo1, ohi1;
            cc1In(d, si, lo0, hi0); cc1In(d, si + 1, olo0, ohi0);
            Doc e = d; e.plan.sections[si].cells[(size_t) p].wheelLo = 40; e.plan.sections[si].cells[(size_t) p].wheelHi = 70;
            cc1In(e, si, lo1, hi1); cc1In(e, si + 1, olo1, ohi1);
            std::printf("      %s CC1 in its section: %d-%d, with 40-70%%: %d-%d; the next section %d-%d, then %d-%d\n", part(p).name, lo0, hi0, lo1, hi1, olo0, ohi0, olo1, ohi1);
            check(p >= 0 && hi1 >= 0 && lo1 >= (int) (127 * 0.4) - 2 && hi1 <= (int) (127 * 0.7) + 2 && olo0 == olo1 && ohi0 == ohi1, "1.9.9 an instrument's mod wheel range in a section: its dynamics stay inside it, only there");
        }
        // 1.9.5: Lights' knobs on the bars you picked, on one curve: nothing else moves
        {
            Doc d = demoDoc(9);
            const auto& sc = d.plan.sections[2];
            const double a = d.song.barStart(sc.startBar), b = d.song.barStart(sc.endBar);
            auto& adj = d.expr.adjustFor(a, b, 0, -1); adj.offset = 0.25f; adj.intensity = 1.5f;
            Doc base = demoDoc(9);
            const double in = (a + b) / 2, out = a - 4;
            const bool rhythmIn = std::abs(d.expr.at(V1, in, 0) - base.expr.at(V1, in, 0)) > 0.05f;
            const bool melodyIn = std::abs(d.expr.at(V1, in, 1) - base.expr.at(V1, in, 1)) > 1e-4f;
            const bool rhythmOut = std::abs(d.expr.at(V1, out, 0) - base.expr.at(V1, out, 0)) > 1e-4f;
            check(rhythmIn && !melodyIn && !rhythmOut, "1.9.5 Up/down and Intensity on one section's rhythm curve: only there, only that curve");
        }
        // 1.9.6: playing only the lead (or the tune with the keyboard in two), a line keeps its shape across the instrument's
        // whole range: it never falls back an octave while the instrument still has the next note up
        {
            int tried = 0, wraps = 0; std::string which;
            for (int i = 0; i < (int) builtInIdeas().size(); i += 3) {
                const int kd = ideaKind(builtInIdeas()[(size_t) i]); if (kd != 0 && kd != 2) continue;
                Doc d = demoDoc(9); for (auto& x : d.plan.sections) { x.idea = i; x.lead = -1; x.perc = -1; }
                for (int tg : {1, 2}) for (int p = 0; p < kParts; ++p) {
                    int prev = -1, prevKey = -1; bool any = false;
                    for (int k = (tg == 2 ? d.plan.splitLive : 60); k <= 100; ++k) {
                        auto r = liveRecipe(d.song, d.plan, 1, p, {k}, 90, 1.0f, tg, (int) LineRole::Melody, {k});
                        if (!r.playing || !r.line || r.pitches.empty()) { prev = -1; continue; }
                        const int y = r.pitches.back(); any = true;
                        if (prev >= 0 && prevKey == k - 1 && y < prev - 6 && y + 12 <= part(p).high && prev - 12 >= part(p).low)   /* fell back while it had the octave above; at the bottom, the notes below fold up */ { ++wraps; if (wraps <= 6) which += "\n        " + builtInIdeas()[(size_t) i].name + " " + part(p).name + " key " + std::to_string(k) + ": " + std::to_string(prev) + " -> " + std::to_string(y); }
                        prev = y; prevKey = k;
                    }
                    tried += any;
                }
            }
            std::printf("      live tunes: %d instrument runs, %d fall back an octave%s\n", tried, wraps, which.c_str());
            check(tried > 50 && wraps == 0, "1.9.6 live, only the lead: a tune keeps its shape across the instrument's whole range (no octave repeated)");
        }
        // 1.9.6: the flourish live: every kind gives its instruments something to play over your chord and tune
        {
            int kinds = 0;
            for (int f = 0; f < (int) builtInFlourishes().size(); ++f) {
                Doc d = demoDoc(9); auto& sc = d.plan.sections[1]; sc.flourish = f; sc.flourishBy = 4;   // the colours (free in most ideas)
                const auto& kind = builtInFlourishes()[(size_t) f].kind; (void) kind;
                bool got = false;
                for (int p = 0; p < kParts && !got; ++p) { auto r = liveFlourish(d.song, d.plan, 1, p, {53, 57, 60, 77}, 90, 2, -1); got = r.playing && !r.pitches.empty(); }
                if (!got) { sc.flourishBy = 5; sc.flourishParts = {Fl, Ob, Cl, Hp, Gl, Pn2}; for (int p = 0; p < kParts && !got; ++p) { auto r = liveFlourish(d.song, d.plan, 1, p, {53, 57, 60, 77}, 90, 2, -1); got = r.playing && !r.pitches.empty(); } }
                kinds += got;
            }
            check(kinds == (int) builtInFlourishes().size(), "1.9.6 every flourish plays live (" + std::to_string(kinds) + " of " + std::to_string(builtInFlourishes().size()) + ")");
        }
        // 1.9.6: the percussion curve: the drums and timpani follow it, nothing else does
        {
            Doc d = demoDoc(9); auto A = arrangeDoc(d);
            const double at = d.song.barStart(d.plan.sections[4].startBar) + 1.0;
            const float v0 = dynamicsAt(d, A, Ti, at), w0 = dynamicsAt(d, A, V1, at), b0 = dynamicsAt(d, A, Bd, at);
            d.expr.perc.assign(d.expr.master.size(), 0.95f);
            const float v1 = dynamicsAt(d, A, Ti, at), w1 = dynamicsAt(d, A, V1, at), b1 = dynamicsAt(d, A, Bd, at);
            check(v1 > v0 + 0.05f && b1 > b0 + 0.05f && std::abs(w1 - w0) < 1e-4f, "1.9.6 the percussion curve moves the drums and timpani only");
        }
        // 1.9.7: a map made from the names a plug-in shows on its own articulation control
        {
            const std::vector<std::string> nm = {"Legato", "Long", "Long CS", "Spiccato", "Staccatissimo", "Pizzicato", "Tremolo", "Trill (maj 2nd)", "Trill (min 2nd)", "Col Legno", "Harmonics", "Marcato", "Non Legato"};
            int matched = 0; const ArtMap m = mapFromNames("auto-x", "Test", "x", nm, 119, &matched);
            auto at = [&] (Art a) { return m.value[(size_t) a]; };
            check(at(Art::Legato) == 0 && at(Art::Sustain) == 1 && at(Art::Spiccato) == 3 && at(Art::Staccatissimo) == 4 && at(Art::Staccato) < 0 && at(Art::Pizzicato) == 5 && at(Art::Tremolo) == 6
                  && at(Art::TrillWhole) == 7 && at(Art::Trill) == 8 && at(Art::ColLegno) == 9 && at(Art::Harmonics) == 10 && at(Art::Marcato) == 11 && m.by == SwitchBy::CC && m.cc == 119 && matched == 11,
                  "1.9.7 a map read from a plug-in's own articulation names (" + std::to_string(matched) + " matched)");
        }
        // 1.9.7: voice leading, one finger, moods and similar ideas
        {
            const auto v = voiceLead({55, 60, 64}, {53, 57, 60}, 40, 90);   // C to F, three voices
            int moved = 0; for (size_t i = 0; i < v.size(); ++i) moved += std::abs(v[i] - std::vector<int> {55, 60, 64}[i]);
            Doc d = demoDoc(9);
            const auto of = oneFingerChord(d.song, d.plan.sections[1].startBar, 55);   // 1.69.2: G (in this D major song; F is outside the key now: a passing chord)
            const auto sc = scaleOf(d.song, d.plan.sections[1].startBar);
            bool inKey = of.size() == 3; for (int q : of) inKey &= std::find(sc.begin(), sc.end(), q % 12) != sc.end() || q == 55;
            check(v.size() == 3 && moved <= 4 && inKey, "1.9.7 voice leading (C to F moves " + std::to_string(moved) + " semitones in all) and one finger (the key's chord)");
            int withMood = 0, tot = 0; std::map<std::string, int> per;
            for (auto& x : builtInIdeas()) { const auto ms = ideaMoods(x); ++tot; withMood += !ms.empty(); for (auto& m : ms) per[m]++; }
            bool everyMood = true; for (auto& mn : moodNames()) everyMood &= per[mn] >= 10;
            const auto sim = similarIdeas(d.plan, 0, 8);
            bool sameKind = sim.size() == 8; for (int i : sim) sameKind &= ideaKind(builtInIdeas()[(size_t) i]) == ideaKind(builtInIdeas()[0]);
            std::printf("      moods: %d of %d ideas have one;", withMood, tot); for (auto& [k, n] : per) std::printf(" %s %d", k.c_str(), n); std::printf("\n");
            check(withMood * 10 >= tot * 8 && everyMood && sameKind, "1.9.7 most ideas have a mood, every mood has ideas, similar ideas are the same kind");
        }
        // every full-ensemble idea fires what it asks for
        {
            int ideas = 0, bad = 0; std::string which;
            for (int i = 0; i < (int) builtInIdeas().size(); ++i) {
                const Idea& id = builtInIdeas()[(size_t) i]; if (ideaKind(id) != 0) continue;
                ++ideas;
                Doc d = demoDoc(9);
                for (auto& x : d.plan.sections) { x.idea = i; x.lead = -1; x.perc = -1; }
                // as it comes: no instrument switched on by hand
                auto A = arrangeDoc(d);
                std::string miss;
                for (auto& l : id.layers) {
                    for (int p : l.parts) if (A.parts[(size_t) p].empty()) miss += std::string(miss.empty() ? "" : ", ") + part(p).name;
                    for (int k : l.perc) if (k < (int) A.perc.size() && A.perc[(size_t) k].empty()) miss += std::string(miss.empty() ? "" : ", ") + percCatalog()[(size_t) k].name;
                }
                if (!miss.empty()) { ++bad; if (bad <= 12) which += "\n        " + id.name + ": " + miss; }
            }
            std::string notFull; for (size_t i = 814; i < 854 && i < builtInIdeas().size(); ++i) if (ideaKind(builtInIdeas()[i]) != 0) notFull += " " + builtInIdeas()[i].name + "(" + std::to_string(ideaKind(builtInIdeas()[i])) + ")";
            check(notFull.empty(), "1.9.1 the 40 new ideas are all for the whole ensemble" + notFull);
            std::printf("      %d full-ensemble ideas, %d with silent instruments%s\n", ideas, bad, which.c_str());
            check(ideas >= 60 && bad == 0, "1.9.1 every full-ensemble idea (" + std::to_string(ideas) + ") plays every instrument it names");
        }
        // a late take goes onto the beat
        {
            Doc d = demoDoc(9); const auto& sg = d.song;
            std::vector<SNote> t;
            auto add = [&] (double at, int p) { SNote n; n.start = at; n.pitch = p; n.len = 0.4; n.vel = 90; t.push_back(n); };
            for (int b = 0; b < 4; ++b) { const double b0 = sg.barStart(b); add(b0, 48); add(b0, 52); add(b0, 55); add(b0 + 1, 60); add(b0 + 1.5, 62); add(b0 + 2, 64); add(b0 + 3, 67); add(b0 + 3.5, 65); }
            const double sh = 0.100 * sg.bpm / 60.0;   // 1.56: 100 ms behind
            auto late = t; for (auto& n : late) n.start += sh;
            auto sloppy = late; uint32_t r = 7; for (auto& n : sloppy) { r = r * 1664525u + 1013904223u; n.start += ((double) (r >> 8) / 16777216.0 - 0.5) * 0.04; }
            auto off = t; for (auto& n : off) n.start += 0.5;   // all on the "and"s, on purpose
            auto far = t; for (auto& n : far) n.start += 0.42;  // far behind: a syncopation, not a delay
            const double a = takeLateness(sg, t), b = takeLateness(sg, late), c = takeLateness(sg, sloppy), e = takeLateness(sg, off), f = takeLateness(sg, far);
            std::printf("      take lateness: on time %.3f, 100 ms late (%.3f) %.3f, loose %.3f, all off-beats %.3f, 0.42 beat behind %.3f\n", a, sh, b, c, e, f);
            check(a == 0 && std::abs(b - sh) < 0.02 && std::abs(c - sh) < 0.05 && e == 0 && f == 0, "1.56 a take 100 ms behind goes onto the beat; on time, on the off-beats, or a syncopation, stays as played");
        }
    }
    // 1.52: a tune you record sounds in playback exactly as it did live (the keyboard in two and Smart): every lead
    // instrument of every idea, the same notes, octave and all; with the Melody octave knob too
    {
        int pairs = 0, same = 0, ideasTried = 0; std::string firstBad;
        const auto& ideas = builtInIdeas();
        const std::vector<int> tune = {74, 76, 79, 81, 84, 79, 77, 74};   // C4 and up (Logic's names): the tune zone
        for (int mo : {0, 1, -1}) for (int ii = 0; ii < (int) ideas.size(); ++ii) {
            Doc w = d;
            for (auto& sc : w.plan.sections) { sc.lead = ii; }
            w.plan.melOct = mo;
            // the take, written as recording writes it (the knob's move kept)
            int li = -1; for (int k = 0; k < (int) w.song.lines.size(); ++k) if (w.song.lines[(size_t) k].role == LineRole::Melody) { li = k; break; }
            if (li < 0) { Line L; L.name = "Tune"; L.role = LineRole::Melody; L.on = true; w.song.lines.push_back(L); li = (int) w.song.lines.size() - 1; }
            for (auto& L : w.song.lines) if (L.role == LineRole::Melody || L.role == LineRole::SecondVoice) L.notes.clear();
            for (size_t k = 0; k < tune.size(); ++k) { SNote n; n.start = 0.5 + k * 1.0; n.len = 0.9; n.pitch = tune[k] + 12 * mo; n.vel = 90; n.id = 9000 + (int) k; w.song.lines[(size_t) li].notes.push_back(n); }
            analyse(w.song);
            const auto A = arrange(w.song, w.plan);
            bool any = false;
            for (int p = 0; p < kParts; ++p) {
                if (isDrum(p)) continue;
                const CellInfo c = resolveCell(w.plan, w.song, 0, p, w.plan.colour);
                if (c.role != Role::Melody || !(c.figure == Figure::Line || c.figure == Figure::Sustain || c.figure == Figure::Swell || c.figure == Figure::Tremolo)) continue;
                any = true;
                for (size_t k = 0; k < tune.size(); ++k) {
                    const double st = 0.5 + k * 1.0;
                  for (int tg : {2, 4}) {   // the keyboard in two, and Smart
                    if (tg == 4 && mo != 0) continue;   // the octave knobs belong to the keyboard in two
                    auto r = liveRecipe(w.song, w.plan, 0, p, {tune[k]}, 100, 1.0f, tg, -1, {tune[k]});
                    if (!r.playing || r.pitches.empty()) continue;
                    int written = -1; std::vector<int> wset;
                    for (auto& n : A.parts[(size_t) p]) if (std::abs(n.start - st) < 0.02 && n.vel > 0) { written = std::max(written, n.pitch); wset.push_back(n.pitch); }
                    if (written < 0) continue;
                    std::sort(wset.begin(), wset.end()); wset.erase(std::unique(wset.begin(), wset.end()), wset.end());
                    if (isPiano(p)) wset.erase(std::remove_if(wset.begin(), wset.end(), [&] (int q) { return q < r.pitches.front() - 2; }), wset.end());   // the piano's left hand isn't the tune
                    ++pairs; if (wset == r.pitches) ++same;
                    else if (wset != r.pitches) { static std::set<std::string> seenBad; const std::string key = part(p).name; if (seenBad.insert(key).second) { std::string a, b; for (int q : r.pitches) a += std::to_string(q) + " "; for (int q : wset) b += std::to_string(q) + " "; std::printf("      differs: %s, %s mo %d (live %s| played back %s| level %d oct %d fig %d)\n", ideas[(size_t) ii].name.c_str(), part(p).name, mo, a.c_str(), b.c_str(), c.level, c.octave, (int) c.figure); } } if (wset != r.pitches && firstBad.empty()) firstBad = std::string(ideas[(size_t) ii].name) + ", " + part(p).name + ": live " + std::to_string(r.pitches.back()) + " played back " + std::to_string(written);
                  }
                }
            }
            ideasTried += any;
        }
        check(pairs > 200 && same == pairs, "1.52 a recorded tune plays back in the octave you heard live: " + std::to_string(same) + " of " + std::to_string(pairs) + " notes (" + std::to_string(ideasTried) + " idea and octave cases)" + (firstBad.empty() ? std::string() : "; first wrong: " + firstBad));
    }
    // 1.52: the Mixer's flourish fader: the flourish's notes at its volume, the rest of the instrument as before
    {
        Doc w = d;
        for (auto& sc : w.plan.sections) sc.flourish = -1;
        if (!w.plan.sections.empty()) w.plan.sections[std::min<size_t>(1, w.plan.sections.size() - 1)].flourish = 0;
        const auto A0 = arrangeDoc(w);
        int fp = -1; for (int p = 0; p < kParts && fp < 0; ++p) for (auto& n : A0.parts[(size_t) p]) if (n.flourish) { fp = p; break; }
        w.plan.flourishDb[0] = -12.0f;
        const auto A = arrangeDoc(w);
        int flNotes = 0, flAtVol = 0, others = 0, othersFull = 0;
        if (fp >= 0) {
            const int o = outputOfPart(w, fp);
            const auto sc = scoreFor(w, A, o, {});
            int cc7 = 127;
            for (auto& e : sc.events) {
                if (e.kind == (uint8_t) EvKind::CC && e.data1 == 7) cc7 = e.data2;
                if (e.kind != (uint8_t) EvKind::Note) continue;
                bool isFl = false; for (auto& n : A.parts[(size_t) fp]) if (n.flourish && std::abs(n.start - e.start) < 0.05 && n.pitch == e.data1) isFl = true;
                if (isFl) { ++flNotes; flAtVol += cc7 == ccFromDb(-12.0f); } else { ++others; othersFull += cc7 >= ccFromDb(-0.5f); }
            }
        }
        int overl = 0; if (fp >= 0) for (auto& n : A.parts[(size_t) fp]) if (!n.flourish) for (auto& f2 : A.parts[(size_t) fp]) if (f2.flourish && n.start < f2.start + f2.len && n.start + n.len > f2.start) { ++overl; break; }
        std::printf("      other notes sounding during the flourish: %d\n", overl);
        std::printf("      flourish on %s: %d flourish notes, %d at -12 dB; %d other notes, %d untouched\n", fp >= 0 ? part(fp).name : "nobody", flNotes, flAtVol, others, othersFull);
        check(fp >= 0 && flNotes > 0 && flAtVol == flNotes && othersFull == others, "1.52 the flourish fader turns the flourish down (and only the flourish)");
    }
    {   // 1.58: an idea on 4 new bars after the last section: they become a section with it (it was kept on bars nobody played)
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        for (int b = 0; b < 8; ++b) nd.song.lines[0].notes.push_back({b * 4.0, 3.9, 72 + b, 90, nd.song.nextId++});
        analyse(nd.song); addNewSection(nd, 4, 0);
        int lead = -1, rhythm = -1; for (int i = 0; i < ideaCount(nd.plan); ++i) { if (lead < 0 && ideaKind(ideaAt(nd.plan, i)) == 2) lead = i; if (rhythm < 0 && i > 0 && ideaKind(ideaAt(nd.plan, i)) == 1) rhythm = i; }
        Doc r1 = nd; const int k1 = sectionForNewBars(r1, 4, 8, rhythm);
        Doc r2 = nd; const int k2 = sectionForNewBars(r2, 4, 8, lead);
        Doc r3 = nd; const int k3 = sectionForNewBars(r3, 0, 4, rhythm);   // inside a section: not this rule
        auto A1 = arrange(r1.song, r1.plan); size_t in58 = 0; for (int p = 0; p < kParts; ++p) for (auto& n : A1.parts[(size_t) p]) in58 += n.start >= 16 - 1e-6;
        check(k1 == 1 && r1.plan.sections.size() == 2 && r1.plan.sections[1].startBar == 4 && r1.plan.sections[1].endBar == 8 && r1.plan.sections[1].idea == rhythm && in58 > 0
              && k2 == 1 && r2.plan.sections[1].lead == lead && r2.plan.sections[1].idea == nd.plan.sections[0].idea && k3 == -1,
              "1.58 an idea on new bars after the last section makes them a section with it (a lead over the rhythm before), and they play");
    }
    {   // 1.58: an idea on 2 bars inside A: those bars become A.1 with it (Sections shows it, with its instruments); the rest stays A
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        for (int b = 0; b < 8; ++b) nd.song.lines[0].notes.push_back({b * 4.0, 3.9, 72 + b, 90, nd.song.nextId++});
        analyse(nd.song); addNewSection(nd, 8, 0);
        int lead = -1, rhythm = -1; for (int i = 0; i < ideaCount(nd.plan); ++i) { if (lead < 0 && ideaKind(ideaAt(nd.plan, i)) == 2) lead = i; if (rhythm < 0 && i > 0 && ideaKind(ideaAt(nd.plan, i)) == 1) rhythm = i; }
        Doc r1 = nd; const bool ok1 = ideaOnBars(r1, 2, 4, rhythm, false);
        const auto& v = r1.plan.sections;
        Doc r2 = r1; ideaOnBars(r2, 5, 6, rhythm, false);   // another one in A: A.2
        Doc r3 = nd; ideaOnBars(r3, 0, 8, rhythm, false);   // all of A: A takes it
        Doc r4 = nd; ideaOnBars(r4, 6, 8, lead, true);      // a lead on A's last 2 bars: A.1 with the lead over A's rhythm
        check(ok1 && v.size() == 3 && v[0].name == "A" && v[0].endBar == 2 && v[1].name == "A.1" && v[1].startBar == 2 && v[1].endBar == 4 && v[1].idea == rhythm && v[2].name == "A" && v[2].startBar == 4 && v[2].idea == 0
              && r2.plan.sections.size() == 5 && r2.plan.sections[3].name == "A.2" && r3.plan.sections.size() == 1 && r3.plan.sections[0].idea == rhythm
              && r4.plan.sections.size() == 2 && r4.plan.sections[1].name == "A.1" && r4.plan.sections[1].lead == lead && r4.plan.sections[1].idea == 0 && r1.plan.barIdea.empty(),
              "1.58 an idea on a few bars inside a section makes them A.1 (A.2 next), with the idea; all of a section: it takes the idea");
    }
    {   // 1.58: chords you play with no tune: D F# held, A, A#, G, A on top: D, D+, Dadd11, D (it read D for all 4 bars)
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        auto& ch = nd.song.lines[1].notes;
        ch.push_back({0, 16, 62, 77, nd.song.nextId++}); ch.push_back({0, 16, 66, 71, nd.song.nextId++});
        const int tops[4] = {69, 70, 67, 69}; for (int b = 0; b < 4; ++b) ch.push_back({b * 4.0, 3.8, tops[b], 80, nd.song.nextId++});
        analyse(nd.song);
        std::string got; for (auto& c : nd.song.chords) if (c.start < 16 - 1e-6) got += c.name + " ";
        std::printf("      held D F# with a moving top: %s\n", got.c_str());
        check(got.rfind("D D+ Dadd11 D ", 0) == 0, "1.58 chords you play with no tune are read as played (D, D+, Dadd11, D), so the playback follows them");
        // taking the rhythm or the percussion off a section
        addNewSection(nd, 4, 0); Section s0 = nd.plan.sections[0];
        int lead = -1; for (int i = 0; i < ideaCount(nd.plan); ++i) if (lead < 0 && ideaKind(ideaAt(nd.plan, i)) == 2) lead = i;
        Section a1 = s0; chooseIdea(nd.plan, a1, lead); const int rhythmWas = a1.idea; const bool took = takeOffRhythm(nd.plan, a1);
        Section a2 = s0; setPercussionOff(a2, true); const bool off = percussionOff(a2); setPercussionOff(a2, false);
        check(took && a1.idea == lead && a1.lead == -1 && rhythmWas == s0.idea && off && !percussionOff(a2) && !takeOffRhythm(nd.plan, s0),
              "1.58 take off the rhythm (the lead plays alone) and the percussion (and back on)");
    }
    {   // 1.59: a clarinet you add to the second voice follows the lead's fader in the Mixer
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        for (int b = 0; b < 4; ++b) { nd.song.lines[0].notes.push_back({b * 4.0, 3.9, 74 + b, 90, nd.song.nextId++}); nd.song.lines[1].notes.push_back({b * 4.0, 3.9, 62, 80, nd.song.nextId++}); }
        analyse(nd.song); addNewSection(nd, 4, 0);
        int lead = -1; for (int i = 0; i < ideaCount(nd.plan); ++i) if (lead < 0 && ideaKind(ideaAt(nd.plan, i)) == 2) { bool cl = false; for (auto& l : ideaAt(nd.plan, i).layers) for (int q : l.parts) cl |= q == Cl; if (!cl) lead = i; }
        auto& sec = nd.plan.sections[0]; chooseIdea(nd.plan, sec, lead);
        sec.cells[(size_t) Cl].role = Role::SecondVoice;
        auto cells = sectionCells(nd.song, nd.plan, 0);
        sec.mix[lead].groupDb[1] = -12.0f;   // the lead's LEAD fader down
        const int lv = levelFor(nd.plan, sec, Cl, 0, false, &cells[(size_t) Cl]);
        std::printf("      added clarinet: plays %s, follows idea %d (lead %d), level %d\n", roleName(cells[(size_t) Cl].role), cells[(size_t) Cl].mixIdea, lead, lv);
        check(cells[(size_t) Cl].mixIdea == lead && lv == ccFromDb(-12.0f), "1.59 an instrument you add to the second voice follows the lead idea's fader");
    }
    {   // 1.59: a cello plays the tune, the clarinet a 6th below it: below the cello (not a 3rd above), no octave jumps
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        const int tune[16] = {74, 76, 77, 79, 81, 79, 77, 76, 74, 72, 74, 76, 77, 79, 81, 83};
        for (int i = 0; i < 16; ++i) nd.song.lines[0].notes.push_back({i * 1.0, 0.95, tune[i], 90, nd.song.nextId++});
        for (int b = 0; b < 4; ++b) nd.song.lines[1].notes.push_back({b * 4.0, 3.9, 62, 80, nd.song.nextId++});
        analyse(nd.song); addNewSection(nd, 4, 0);
        auto& sec = nd.plan.sections[0];
        for (int p = 0; p < kParts; ++p) if (sec.cells[(size_t) p].role == Role::Auto) sec.cells[(size_t) p].role = Role::Rest;
        sec.cells[(size_t) Vc].role = Role::Melody; sec.cells[(size_t) Vc].figure = Figure::Line;
        sec.cells[(size_t) Cl].role = Role::SecondVoice; sec.var[(size_t) Cl] = 3;   // a 6th below
        auto A = arrange(nd.song, nd.plan);
        int below = 0, pairs = 0, jump = 0, prev = -1;
        for (auto& c : A.parts[(size_t) Cl]) { for (auto& v : A.parts[(size_t) Vc]) if (std::abs(v.start - c.start) < 0.01) { ++pairs; below += c.pitch < v.pitch; } if (prev >= 0) jump = std::max(jump, std::abs(c.pitch - prev)); prev = c.pitch; }
        std::printf("      cello tune, clarinet a 6th below: %d of %d notes below the cello, biggest leap %d\n", below, pairs, jump);
        { std::string t; for (auto& c : A.parts[(size_t) Cl]) for (auto& v : A.parts[(size_t) Vc]) if (std::abs(v.start - c.start) < 0.01) t += std::to_string(v.pitch) + "/" + std::to_string(c.pitch) + " "; std::printf("      cello/clarinet: %s\n", t.c_str()); }
        check(pairs >= 12 && below == pairs && jump <= 9, "1.59 a second voice a 6th below a cello is below the cello, with no octave jumps");
    }
    {   // 1.59: chords recorded below the split keep their 3 notes in Chords; the bass goes on its own line an octave down
        Doc nd = emptyDoc("New", 120, 4, 4, 32);
        nd.song.splitAt = 72; nd.song.recInto = -1; nd.song.recReplace = true;
        std::vector<SNote> take; int id = 1;
        for (int k : {50, 54, 57}) take.push_back({0, 3.9, k, 80, id++});
        for (int k : {55, 59, 62}) take.push_back({4, 3.9, k, 80, id++});
        addTake(nd.song, take, nullptr, true, false);
        int chordsN = 0; std::vector<int> bass;
        for (auto& l : nd.song.lines) { if (l.role == LineRole::Harmony) chordsN += (int) l.notes.size(); if (l.role == LineRole::Bass) for (auto& n : l.notes) bass.push_back(n.pitch); }
        // again, other chords: Batuta's bass follows them
        std::vector<SNote> take2; for (int k : {48, 52, 55}) take2.push_back({0, 3.9, k, 80, id++}); for (int k : {53, 57, 60}) take2.push_back({4, 3.9, k, 80, id++});
        addTake(nd.song, take2, nullptr, true, false);
        std::vector<int> bass2; for (auto& l : nd.song.lines) if (l.role == LineRole::Bass) for (auto& n : l.notes) bass2.push_back(n.pitch);
        std::printf("      chords notes %d, bass %d %d; after a new take: %zu bass notes\n", chordsN, bass.size() > 0 ? bass[0] : -1, bass.size() > 1 ? bass[1] : -1, bass2.size());
        check(chordsN == 6 && bass == std::vector<int> {38, 43} && bass2 == std::vector<int> {36, 41}, "1.59 recorded chords keep their notes; Batuta writes the bass an octave down on its own line (and again for a new take)");
    }
    checks161(); checks1727(); checks173(); checks173maps(); checks186maps(); checks174(); checks174arts(); checks175(); checks1751(); checks176(); checks177(); checks1771(); checks178(); checks179(); checks180(); checks181(); checks182();
    checks172();
    checks1721();
    checks1723();
    {   // 1.84.5: bars you wrote in an instrument's close-up follow a new chord (a corrected chord): their notes move into it
        Doc d = demoDoc(0); Song& s = d.song;
        size_t k = 0; for (size_t i = 2; i < s.chords.size(); ++i) if (s.chords[i].chord.valid() && s.chords[i].end - s.chords[i].start >= 2) { k = i; break; }
        const ChordSpan C = s.chords[k]; const int bar = s.barAt(C.start + 1e-6);
        BarEdit e; e.part = Va; e.bar = bar; e.notes = true;
        const auto pcs0 = orch::chordPcs(C.chord);
        ENote n1; n1.start = C.start - s.barStart(bar); n1.len = 1; n1.pitch = 48 + pcs0[0] + 12; e.list.push_back(n1);
        d.plan.edits.push_back(e);
        orch::Chord nc = C.chord; nc.root = (nc.root + 3) % 12; nc.bass = -1;
        const auto before = s.chords; s.chordEdits[std::lround(C.start * 1000)] = nc; analyse(s);
        fitEditsToChords(d.plan, s, before, C.start, C.end);
        const auto pcs = orch::chordPcs(nc); const int pc = d.plan.edits.back().list[0].pitch % 12;
        check(std::find(pcs.begin(), pcs.end(), pc) != pcs.end(), "1.84.5 your close-up bars follow a corrected chord (the viola's note moves into it)");
    }
    {   // 1.84.6: a rhythm in your orchestration plays to the end of the bar when you let go of the chord early (the ideas' rule)
        Song s; s.bpm = 120; s.bars = 2;
        std::vector<SNote> held; for (int q : {60, 64, 67}) { SNote x; x.start = 0; x.len = 2.6; x.pitch = q; x.vel = 80; held.push_back(x); }
        RhythmPattern pt; pt.cycle = 1.0; RHit h; h.at = 0; h.len = 0.4; pt.hits.push_back(h); RHit h2 = h; h2.at = 0.5; pt.hits.push_back(h2);
        const auto out = renderRhythm(s, held, pt, 0, 8, true, nullptr);
        double last = 0; for (auto& n : out) last = std::max(last, n.start);
        check(last >= 3.5 - 1e-6, "1.84.6 your chord let go at beat 2.6: its 8ths still play to the end of the bar (last at " + std::to_string(last) + ")");
        bool none = true; for (auto& n : out) none = none && n.start < 4 - 1e-6;
        check(none, "1.84.6 but not into the next bar, where you play nothing");
    }
    {   // 1.84.6: a chosen idea replaces what did its job: your bars for its instruments go, its instruments leave your voices
        Doc d = demoDoc(0);
        Section& sc = d.plan.sections[0];
        int lead = -1; for (int i = 0; i < ideaCount(d.plan); ++i) if (ideaKind(ideaAt(d.plan, i)) == 2) { const auto ps = ideaParts(d.plan, i); if (!ps.empty()) { lead = i; break; } }
        check(lead >= 0, "1.84.6 a lead idea to choose");
        if (lead >= 0) {
            const int p = ideaParts(d.plan, lead).front();
            OrchCell c0; c0.players = {p}; OrchCell c1; c1.players = {Cb}; sc.orch = {c0, c1};
            BarEdit e; e.part = p; e.bar = sc.startBar; e.notes = true; ENote n1; n1.start = 0; n1.len = 1; n1.pitch = 60; n1.vel = 80; e.list.push_back(n1); d.plan.edits.push_back(e);
            BarEdit e2 = e; e2.part = Cb; d.plan.edits.push_back(e2);
            check(!ideaReplaces(d.plan, 0, lead, 2).empty(), "1.84.6 it asks: something already plays there");
            ideaTakesOver(d.plan, 0, lead, 2);
            bool inVoice = false; for (auto& c : d.plan.sections[0].orch) for (int q : c.players) inVoice |= q == p;
            check(!inVoice, "1.84.6 the idea brings its own instruments: " + std::string(part(p).name) + " left your voice");
            check(d.plan.editAt(p, sc.startBar) == nullptr, "1.84.6 your old bars for it went (they no longer hide the idea)");
            check(d.plan.editAt(Cb, sc.startBar) != nullptr, "1.84.6 the other instruments keep theirs");
        }
    }
    {   // 1.86.2: a rhythm idea chosen with Replace never takes your melody voice's instrument (report of 2 Jan 11:33)
        Doc d = demoDoc(0);
        Section& sc = d.plan.sections[0];
        int rhy = -1; for (int i = 0; i < ideaCount(d.plan); ++i) if (ideaKind(ideaAt(d.plan, i)) == 1 && i != sc.idea && !ideaParts(d.plan, i).empty()) { rhy = i; break; }
        if (rhy >= 0) {
            const int p = ideaParts(d.plan, rhy).front();
            sc.cells[(size_t) p].group = 1;   // it carries the melody
            OrchCell c0; c0.players = {p}; sc.orch = {c0}; d.plan.orchVoices = std::max(d.plan.orchVoices, 1);
            ideaTakesOver(d.plan, 0, rhy, 1);
            bool kept = false; for (auto& c : d.plan.sections[0].orch) for (int q : c.players) kept |= q == p;
            check(kept, "1.86.2 Replace with a rhythm idea: " + std::string(part(p).name) + " keeps your melody");
        }
    }
    {   // 1.84.7: a new rhythm idea (ideas only) replaces your notes from the old rhythm; the melody's bars stay (report of 20 Dec 21:13)
        Doc d = demoDoc(0);
        Section& sc = d.plan.sections[0];
        int lead = -1; for (int i = 0; i < ideaCount(d.plan); ++i) if (ideaKind(ideaAt(d.plan, i)) == 2 && !ideaParts(d.plan, i).empty()) { lead = i; break; }
        int rhy = -1; for (int i = 0; i < ideaCount(d.plan); ++i) if (ideaKind(ideaAt(d.plan, i)) == 1 && i != sc.idea) { rhy = i; break; }
        if (lead >= 0 && rhy >= 0) {
            setLead(d.plan, sc, lead);
            const int mp = ideaParts(d.plan, lead).front();
            int other = -1; for (int q : {Cl, Fl, Ob, Bn, Va, Vc}) if (q != mp) { other = q; break; }
            BarEdit e; e.part = other; e.bar = sc.startBar; e.notes = true; ENote n1; n1.start = 0; n1.len = 0.2; n1.pitch = 60; n1.vel = 90; e.list.push_back(n1); d.plan.edits.push_back(e);
            BarEdit m = e; m.part = mp; m.list[0].pitch = 76; d.plan.edits.push_back(m);
            sc.orch.clear();
            check(ideaReplaces(d.plan, 0, rhy, 1) == "your notes", "1.84.7 ideas only, with your notes in the old rhythm: it asks");
            ideaTakesOver(d.plan, 0, rhy, 1);
            check(d.plan.editAt(other, sc.startBar) == nullptr, "1.84.7 Replace: your " + std::string(part(other).name) + " bars from the old rhythm go");
            check(d.plan.editAt(mp, sc.startBar) != nullptr, "1.84.7 the melody's bars (" + std::string(part(mp).name) + ") stay");
        }
    }
    {   // 1.84.7: a bar you kept whose last note already crossed the bar line (as Batuta played it) leaves the next bar alone
        Doc d; Arrangement A;
        int P = -1, B = -1;
        for (int dm = 0; dm < 10 && P < 0; ++dm) { d = demoDoc(dm); A = arrangeDoc(d);
        for (int p = 0; p < kParts && P < 0; ++p) if (!isDrum(p) && p != Ti) for (auto& n : A.parts[(size_t) p]) {
            const int b = d.song.barAt(n.start + 1e-6); const double be = d.song.barStart(b + 1);
            if (b + 1 < d.song.bars && n.start + n.len > be + 0.2) { bool nextHas = false; for (auto& o : A.parts[(size_t) p]) nextHas |= o.start >= be + 1e-3 && o.start < n.start + n.len - 1e-3 && o.pitch != n.pitch; if (nextHas) { P = p; B = b; break; } }
        } }
        if (P >= 0) {
            BarEdit e; e.part = P; e.bar = B; e.notes = true;
            const double bs = d.song.barStart(B), be = d.song.barStart(B + 1);
            for (auto& n : A.parts[(size_t) P]) if (n.start >= bs - 1e-6 && n.start < be - 1e-6) { ENote x; x.start = n.start - bs; x.len = n.len; x.pitch = n.pitch; x.vel = n.vel; e.list.push_back(x); }
            d.plan.edits.push_back(e);
            auto A2 = arrangeDoc(d);
            auto cnt = [&] (const Arrangement& X) { int c = 0; for (auto& n : X.parts[(size_t) P]) c += n.start >= be - 1e-6 && n.start < d.song.barStart(B + 2) - 1e-6; return c; };
            check(cnt(A2) == cnt(A), "1.84.7 keeping " + std::string(part(P).name) + "'s bar " + std::to_string(B + 1) + " as it was doesn't take notes out of the next bar (" + std::to_string(cnt(A2)) + " of " + std::to_string(cnt(A)) + ")");
        } else check(true, "1.84.7 (no note crossing a bar line in this demo)");
    }
    {   // 1.84.8: a line sent on: viola -> flute -> piano (report of 21 Dec 20:00): the piano plays what the flute got
        Doc d = demoDoc(0);
        auto A0 = arrangeDoc(d);
        const double t1 = d.song.barStart(d.song.bars);
        auto playing = [&] (int p) { for (auto& m : A0.parts[(size_t) p]) if (m.start < t1) return true; return false; };
        int src = -1, mid = -1, end = -1;
        for (int p = 0; p < kParts; ++p) if (!isDrum(p) && p != Ti && playing(p)) { src = p; break; }
        for (int p = 0; p < kParts && (mid < 0 || end < 0); ++p) if (p != src && !isDrum(p) && p != Ti && !playing(p) && part(p).low < part(src).high && part(p).high > part(src).low) { if (mid < 0) mid = p; else end = p; }
        if (src >= 0 && mid >= 0 && end >= 0) {
            Plan::Send a; a.fromPart = src; a.to = mid; a.t0 = 0; a.t1 = t1; a.follows = true; a.all = true;
            Plan::Send b = a; b.fromPart = mid; b.to = end;
            d.plan.partOn[(size_t) mid] = d.plan.partOn[(size_t) end] = true;
            d.plan.sends.push_back(b); d.plan.sends.push_back(a);   // in the wrong order on purpose
            auto A = arrangeDoc(d);
            int got = 0, gotMid = 0; for (auto& m : A.parts[(size_t) end]) got += m.start < t1; for (auto& m : A.parts[(size_t) mid]) gotMid += m.start < t1;
            check(gotMid > 0 && got > 0, "1.84.8 a line sent on reaches the last instrument (" + std::string(part(src).name) + " > " + std::string(part(mid).name) + " " + std::to_string(gotMid) + " > " + std::string(part(end).name) + " " + std::to_string(got) + ")");
        } else check(false, "1.84.8 three instruments for the chain");
    }
    {   // 1.84.6: a line sent to an instrument that already plays: Replace, or on its second track
        Doc d = demoDoc(9);
        auto A0 = arrangeDoc(d);
        int src = -1, to = -1;
        const double t0 = 0, t1 = d.song.barStart(std::min(d.song.bars, 4));
        auto playsHere = [&] (int p) { for (auto& m : A0.parts[(size_t) p]) if (m.start >= t0 && m.start < t1) return true; return false; };
        for (int p = 0; p < kParts; ++p) if (!isDrum(p) && p != Ti && playsHere(p)) { if (src < 0) src = p; else if (to < 0) { to = p; break; } }
        check(src >= 0 && to >= 0, "1.84.6 two instruments playing there");
        if (src >= 0 && to >= 0) {
            Plan::Send sd; sd.fromPart = src; sd.to = to; sd.t0 = t0; sd.t1 = t1; sd.mode = 1; sd.bar0 = 0; sd.bar1 = 4; d.plan.sends.push_back(sd);
            auto A = arrangeDoc(d);
            auto ns = sendNotes(d, A0, sd);
            int extra = 0; for (auto& m : A.parts[(size_t) to]) if (m.start >= t0 && m.start < t1) { bool f = false; for (auto& x : ns) f |= std::abs(x.start - m.start) < 2e-3; extra += !f; }
            check(extra == 0, "1.84.6 Replace: " + std::string(part(to).name) + " plays only the line there (" + std::to_string(extra) + " of its own notes left)");
            d.plan.sends.back().mode = 2;
            Doc dr = d; dr.plan.rhythmWins = true; auto AR = arrangeDoc(dr);
            int own = 0; for (auto& m : AR.parts[(size_t) to]) own += m.start >= t0 && m.start < t1;
            int was = 0; for (auto& m : A0.parts[(size_t) to]) was += m.start >= t0 && m.start < t1;
            check(own == was && was > 0, "1.84.6 Second track: its own track keeps its part (" + std::to_string(own) + " of " + std::to_string(was) + ")");
            check(sharedWithLead(d.plan, d.plan.sections[0], to), "1.84.6 Second track: Batuta asks for its second track");
        }
    }
    {   // 1.84.1: a MIDI file whose first tempo comes later starts at 120 (MIDI's default) and changes there
        auto file = [] (bool atStart) {
            std::vector<uint8_t> t;
            if (atStart) { t.insert(t.end(), {0x00, 0xFF, 0x51, 0x03, 0x0F, 0x42, 0x40}); t.insert(t.end(), {0x00, 0x90, 60, 90, 0x83, 0x60, 0x80, 60, 0}); }
            else { t.insert(t.end(), {0x00, 0x90, 60, 90, 0x87, 0x40, 0xFF, 0x51, 0x03, 0x0F, 0x42, 0x40, 0x00, 0x80, 60, 0}); }
            t.insert(t.end(), {0x00, 0xFF, 0x2F, 0x00});
            std::vector<uint8_t> f = {'M','T','h','d', 0,0,0,6, 0,0, 0,1, 0x01,0xE0, 'M','T','r','k', 0,0,0,(uint8_t) t.size()};
            f.insert(f.end(), t.begin(), t.end()); return f;
        };
        const auto a = file(true), b = file(false);
        const Song sa = songFromMidi(readMidi(a.data(), a.size()), "a"), sb = songFromMidi(readMidi(b.data(), b.size()), "b");
        check(std::abs(sa.bpm - 60) < 0.01 && sa.tempo.empty(), "1.84.1 MIDI in: a tempo at the start is the song's tempo (60)");
        check(std::abs(sb.bpm - 120) < 0.01 && sb.tempo.size() == 1 && std::abs(sb.tempo[0].beat - 2) < 1e-6 && std::abs(sb.tempo[0].bpm - 60) < 0.01,
              "1.84.1 MIDI in: no tempo at the start: 120, then 60 from beat 2 (" + std::to_string(sb.bpm) + ", " + std::to_string(sb.tempo.size()) + " changes)");
    }
    std::printf("\n%s (%d failed)\n", failures == 0 ? "ALL ENGINE CHECKS PASSED" : "SOME ENGINE CHECKS FAILED", failures);
    return failures ? 1 : 0;
}
