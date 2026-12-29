#ifndef BT_NOINLINE
#if defined(_MSC_VER) && !defined(__clang__)
#define BT_NOINLINE __declspec(noinline)
#else
#define BT_NOINLINE __attribute__((noinline))
#endif
#endif
// The arrangement ideas: more than 125 ways for the orchestra to play your music.
// Each idea is a set of layers; each layer gives some instruments a role and a
// figure. Instruments that aren't in any layer rest.
#include "Model.h"
#include "Music.h"
#include <map>
#include <set>
#include <tuple>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <cctype>

namespace bt {
namespace {
using R = Role; using F = Figure; using Q = Rate; using A = Art;
Layer L(const char* n, const char* s, R r, F f, Q q, std::vector<int> p, int lvl = 2, int oct = 0, A a = A::Auto, int var = 0) {
    Layer x; x.name = n; x.says = s; x.role = r; x.figure = f; x.rate = q; x.parts = std::move(p); x.level = lvl; x.octave = oct; x.art = a; x.var = var; return x;
}
// a second voice: the interval is its variation (see kSecond in Arrange.cpp)
// a layer on a world rhythm (Arrange.cpp, worldRhythm)
Layer LW(const char* n, const char* s, R r, F f, Q q, std::vector<int> p, int lvl, A a, int world, int var = 0) { Layer l = L(n, s, r, f, q, std::move(p), lvl, 0, a, var); l.world = world; return l; }
Layer SV(const char* n, const char* s, std::vector<int> p, int var, int lvl = 2, A a = A::Auto) { return L(n, s, R::SecondVoice, F::Line, Q::Auto, std::move(p), lvl, 0, a, var); }
Idea I(const char* fam, const char* n, const char* s, std::vector<Layer> l, float energy, float density) {
    Idea i; i.family = fam; i.name = n; i.says = s; i.layers = std::move(l); i.energy = energy; i.density = density; return i;
}
Idea IP(const char* pack, const char* fam, const char* n, const char* s, std::vector<Layer> l, float energy, float density) {
    Idea i = I(fam, n, s, std::move(l), energy, density); i.pack = pack; return i;
}
const Q Au = Q::Auto, q4 = Q::Quarter, q8 = Q::Eighth, q8t = Q::EighthTriplet, q16 = Q::Sixteenth, q16t = Q::SixteenthTriplet, q2 = Q::Half;
}


// ---------------------------------------------------------------- 1.2: the idea library, generated
// Rhythm figures (cells) played by the ensembles they suit, lead pairings, and drum patterns, in the
// spirit of phrase libraries (pedal-note ostinatos, rocking and climbing sixteenths, gallops, 3+3+2,
// triplet swirls, arpeggio contours). Variation numbers pick the figure's contour or rhythm (Arrange.cpp).
// Appended in a fixed order, so the numbers saved in your projects stay the same.
namespace {
enum Fit : unsigned { S = 1, W = 2, B = 4, K = 8, P = 16 };   // bowed strings, woodwinds, brass, keys (piano, harp, mallets), pizzicato
struct CellDef { const char* name; F fig; Q rate; int var; unsigned fit; const char* says; };
struct EnsDef { const char* name; std::vector<int> top, pad, low; unsigned fit; A shortArt; const char* topSays; const char* lowSays; int level; };
// positions of hits in eighths: "1, 2&, 4"
const std::vector<int> kHitsN[24] = {
    {0}, {0, 4}, {0, 3}, {0, 6}, {0, 3, 6}, {0, 2, 4, 6}, {0, 5}, {0, 3, 4}, {0, 7}, {0, 1, 4}, {0, 4, 6}, {0, 2, 5},
    {0, 3, 5, 7}, {0, 6, 7}, {1, 4}, {0, 4, 5}, {0, 2, 3}, {0, 3, 6, 7}, {0, 1, 2, 4}, {2, 6}, {0, 5, 6}, {0, 4, 7}, {0, 2, 6}, {0, 1, 3, 6}};
std::string hitsName(int var) {
    std::string t;
    for (int e : kHitsN[(size_t) (var - 1)]) { if (!t.empty()) t += ", "; t += std::to_string(e / 2 + 1) + (e % 2 ? "&" : ""); }
    return t;
}
std::vector<Idea> withGenerated(std::vector<Idea> v) {
    auto has = [&] (const std::string& n) { for (auto& x : v) if (x.name == n) return true; return false; };
    static const CellDef cells[] = {
        {"pedal 16ths", F::Ostinato, q16, 22, S | W | K | P, "sixteenths that keep coming back to the root, the other notes climbing"},
        {"rocking 16ths", F::Ostinato, q16, 5, S | W | K, "sixteenths rocking between the root and the chord"},
        {"wide rocking 16ths", F::Ostinato, q16, 6, S | K, "sixteenths rocking across the whole chord"},
        {"climbing 16ths", F::Ostinato, q16, 4, S | W | K, "sixteenths climbing in a zig-zag"},
        {"turning 16ths", F::Ostinato, q16, 7, S | W, "sixteenths turning round each note as they climb"},
        {"top-note 16ths", F::Ostinato, q16, 9, S | K, "sixteenths that keep returning to the top note"},
        {"doubled 16ths", F::Ostinato, q16, 15, S | B, "sixteenths in pairs, each note twice"},
        {"circling 16ths", F::Ostinato, q16, 16, S | W | K, "sixteenths circling round the chord"},
        {"leaping 16ths", F::Ostinato, q16, 24, S | K, "sixteenths leaping between low and high"},
        {"falling 16ths", F::Ostinato, q16, 13, S | W, "sixteenths falling from the top again and again"},
        {"pedal 8ths", F::Ostinato, q8, 22, S | W | B | K | P, "eighths returning to the root between the other notes"},
        {"rise-and-fall 8ths", F::Ostinato, q8, 12, S | W | K | P, "eighths that rise and fall back"},
        {"valley 8ths", F::Ostinato, q8, 21, S | W | K | P, "eighths dipping down and climbing back"},
        {"octave-arch 8ths", F::Ostinato, q8, 19, S | K | P, "eighths arching up an octave and back"},
        {"rolling triplets", F::Ostinato, q8t, 3, S | W | K | P, "rolling triplet eighths, up and back"},
        {"pedal triplets", F::Ostinato, q8t, 22, S | W | B | K, "triplets returning to the root"},
        {"triplet swirl", F::Ostinato, q16t, 4, S | W | K, "swirling sixteenth triplets"},
        {"gallop", F::Pulse, q16, 2, S | B | W, "the gallop: long-short-short sixteenths"},
        {"reverse gallop", F::Pulse, q16, 3, S | B, "short-short-long sixteenths"},
        {"off-beat 16ths", F::Pulse, q16, 7, S | W, "sixteenths that skip each downbeat"},
        {"pushing 8ths", F::Pulse, q8, 17, S | B | K | P, "eighths leaning on the and"},
        {"3+3+2 stabs", F::Hits, q8, 5, S | B | K | P, "short chords on 1, 2& and 4"},
        {"3+2+2+1 stabs", F::Hits, q8, 13, S | B, "short chords on 1, 2&, 3& and 4&"},
        {"anticipations", F::Hits, q8, 24, S | B | K, "chords pushed ahead of the beat"},
        {"x..x pulse", F::Pulse, q16, 5, S | B, "sixteenths on the first and last of each group"},
        {"triplet pulse", F::Pulse, q8t, 1, S | W | B | K, "repeated triplet chords"},
        {"accented 16ths", F::Pulse, q16, 9, S | W, "steady sixteenths accented at each group"},
        {"arpeggio up", F::ArpUp, q8, 1, W | K | P, "eighths up the chord"},
        {"arpeggio down", F::ArpDown, q8, 1, W | K, "eighths down the chord"},
        {"arpeggio up and down 16ths", F::ArpUpDown, q16, 1, S | W | K, "sixteenths up and down the chord"},
        {"broken 16ths", F::Broken, q16, 1, S | K, "broken-chord sixteenths"},
        {"wave arpeggio", F::ArpUp, q8, 10, W | K, "an arpeggio like a wave: wide up, back down"},
        {"leaping arpeggio", F::ArpUp, q16, 8, S | K, "sixteenths leaping up through the chord"},
        {"triplet arpeggio", F::ArpUpDown, q8t, 1, W | K | P, "triplets up and down the chord"},
        {"climbing leaps", F::ArpUp, q16, 17, W | K, "sixteenths climbing in leaps"},
        {"running scales", F::Runs, q16, 1, S | W, "scale runs into each new chord"},
        {"trilled chords", F::Sustain, Au, 0, W | S, "trills on each chord"},
        {"swelling chords", F::Swell, Au, 0, B | S | W, "each chord swelling up"},
    };
    static const EnsDef ens[] = {
        {"Strings", {V1, V2, Va}, {}, {Vc, Cb}, S, A::Spiccato, "Violins and violas", "Cellos and basses", 3},
        {"High strings", {V1, V2}, {Va}, {Vc}, S, A::Spiccato, "Violins I and II", "Cellos", 2},
        {"Low strings", {Va, Vc}, {}, {Cb}, S, A::Spiccato, "Violas and cellos", "Basses", 3},
        {"Woodwinds", {Fl, Ob, Cl}, {}, {Bn}, W, A::Staccato, "Flutes, oboes, clarinets", "Bassoons", 2},
        {"Brass", {Hn, Tp}, {}, {Tb, Tu}, B, A::Staccato, "Horns and trumpets", "Trombones and tuba", 4},
        {"Piano", {Pn1}, {}, {Vc, Cb}, K, A::Auto, "Piano", "Cellos and basses, soft", 2},
        {"Harp", {Hp}, {Va, Vc}, {Cb}, K, A::Auto, "Harp", "Basses", 1},
        {"Pizzicato", {V1, V2, Va}, {}, {Vc, Cb}, P, A::Pizzicato, "Violins and violas, pizzicato", "Cellos and basses, pizzicato", 2},
        {"Strings and winds", {V2, Va, Cl, Fl}, {}, {Vc, Cb}, S | W, A::Staccato, "Violins II, violas, clarinets, flutes", "Cellos and basses", 3},
        {"Hybrid", {V2, Va}, {Fr1}, {Fr2, Cb}, S, A::Spiccato, "Violins II and violas", "Synth bass slot and basses", 3},
        {"Mallets", {Gl, Hp}, {}, {Cb}, K, A::Auto, "Glockenspiel and harp", "Basses", 1},
    };
    // ---- rhythm: each figure on each ensemble that suits it (an even selection, so the library is 500 ideas)
    std::vector<Idea> rhythm;
    for (auto& e : ens)
        for (auto& c : cells) {
            if (!(c.fit & e.fit)) continue;
            if (e.fit == (S | W) && c.fig != F::Ostinato && c.fig != F::Runs) continue;   // strings and winds together: ostinatos and runs
            if (std::string(e.name) == "Mallets" && c.rate == q16t) continue;
            const std::string name = std::string(e.name) + ": " + c.name;
            if (has(name)) continue;
            const bool held = c.fig == F::Sustain || c.fig == F::Swell;
            A art = held ? (c.fig == F::Sustain ? A::Trill : A::Auto) : e.shortArt;
            if (c.fig == F::Hits && e.shortArt == A::Spiccato) art = A::Marcato;
            if ((isArpFigure(c.fig) || c.fig == F::Broken) && c.rate == q8 && e.shortArt == A::Spiccato) art = A::Auto;
            std::vector<Layer> l;
            l.push_back(L("Figure", (std::string(e.topSays) + ", " + c.says).c_str(), held ? R::Pad : R::Harmony, c.fig, c.rate, e.top, e.level, 0, art, c.var));
            if (!e.pad.empty()) l.push_back(L("Pad", "Held underneath", R::Pad, F::Sustain, Au, e.pad, std::max(1, e.level - 1)));
            const bool lowMoves = !held && !isArpFigure(c.fig) && c.fig != F::Broken && e.fit != K && e.fit != P;
            if (c.fig == F::Hits) l.push_back(L("Bass", (std::string(e.lowSays) + ", with the stabs").c_str(), R::Bass, F::Hits, q8, e.low, e.level, 0, art, c.var));
            else if (e.fit == P) l.push_back(L("Bass", (std::string(e.lowSays) + " on the beat").c_str(), R::Bass, F::Pulse, q4, e.low, e.level, 0, A::Pizzicato, 1));
            else if (lowMoves) l.push_back(L("Bass", (std::string(e.lowSays) + ", eighths").c_str(), R::Bass, F::Pulse, c.rate == q8t || c.rate == q16t ? q8t : q8, e.low, e.level, 0, e.shortArt == A::Auto ? A::Staccato : e.shortArt, 1));
            else l.push_back(L("Bass", (std::string(e.lowSays) + " hold").c_str(), R::Bass, held && c.fig == F::Swell ? F::Swell : F::Sustain, Au, e.low, std::max(1, e.level - 1)));
            const float energy = std::min(0.95f, 0.25f + 0.15f * e.level + (c.rate == q16 || c.rate == q16t ? 0.15f : 0.0f));
            rhythm.push_back(I("Rhythm", name.c_str(), (std::string(e.topSays) + ": " + c.says + ".").c_str(), l, energy, c.rate == q16 || c.rate == q16t ? 0.8f : 0.6f));
        }
    const size_t rhythmAt = v.size();
    // ---- leads: an instrument on the tune, with a second voice or an octave
    struct LeadDef { int p; const char* name; int level; };
    struct Pair { int lead; const char* how; int partner; const char* partnerName; int var; int oct; };   // var > 0: second voice; else oct
    static const LeadDef leads[] = {{V1, "Violins", 3}, {Va, "Violas", 2}, {Vc, "Cellos", 3}, {Hn, "Horns", 3}, {Tp, "Trumpets", 4}, {Tb, "Trombones", 3},
                                    {Fl, "Flute", 2}, {Ob, "Oboe", 2}, {Cl, "Clarinet", 2}, {Bn, "Bassoon", 2}, {Pn1, "Piano", 2}, {Hp, "Harp", 2}, {Gl, "Glockenspiel", 2}};
    static const Pair pairs[] = {
        {V1, "a 6th below", V2, "violins II", 3, 0}, {V1, "a 10th below", Vc, "cellos", 12, 0}, {V1, "a 3rd above", Fl, "flute", 4, 0}, {V1, "a 6th below", Cl, "clarinet", 3, 0},
        {V1, "an octave above", Fl, "flute", 0, 1}, {V1, "an octave above", Gl, "glockenspiel", 0, 1}, {V1, "a 3rd below", Hn, "horns", 2, 0},
        {Va, "a 3rd below", Vc, "cellos", 2, 0}, {Va, "a 3rd above", V2, "violins II", 4, 0}, {Va, "an octave below", Vc, "cellos", 0, -1},
        {Vc, "a 6th above", V2, "violins II", 5, 0}, {Vc, "an octave below", Cb, "basses", 0, -1}, {Vc, "a 3rd above", Hn, "horns", 4, 0}, {Vc, "an octave above", V1, "violins", 0, 1},
        {Hn, "a 3rd below", Tb, "trombones", 2, 0}, {Hn, "a 6th above", Tp, "trumpets", 5, 0}, {Hn, "an octave above", V1, "violins", 0, 1}, {Hn, "a 3rd above", Va, "violas", 4, 0},
        {Tp, "a 3rd below", Hn, "horns", 2, 0}, {Tp, "a 6th below", Tb, "trombones", 3, 0}, {Tp, "an octave below", Tb, "trombones", 0, -1}, {Tp, "an octave below", Hn, "horns", 0, -1},
        {Tb, "an octave below", Tu, "tuba", 0, -1}, {Tb, "a 3rd above", Hn, "horns", 4, 0},
        {Fl, "a 6th below", Ob, "oboe", 3, 0}, {Fl, "an octave above", Gl, "glockenspiel", 0, 1}, {Fl, "a 10th below", Bn, "bassoon", 12, 0},
        {Ob, "a 3rd below", Cl, "clarinet", 2, 0}, {Ob, "a 3rd above", Fl, "flute", 4, 0}, {Ob, "an octave below", Bn, "bassoon", 0, -1},
        {Cl, "a 3rd below", Bn, "bassoon", 2, 0}, {Cl, "a 6th above", Fl, "flute", 5, 0}, {Cl, "an octave above", Fl, "flute", 0, 1},
        {Bn, "a 3rd above", Cl, "clarinet", 4, 0}, {Bn, "an octave above", Va, "violas", 0, 1},
        {Pn1, "an octave below", Vc, "cellos", 0, -1}, {Pn1, "a 3rd below", Cl, "clarinet", 2, 0}, {Pn1, "an octave above", Gl, "glockenspiel", 0, 1},
        {Hp, "an octave above", Fl, "flute", 0, 1}, {Hp, "a 3rd below", Va, "violas", 2, 0},
        {Gl, "an octave below", V1, "violins", 0, -1},
    };
    for (auto& ld : leads) {
        const std::string solo = std::string(ld.name) + " lead";
        if (!has(solo)) v.push_back(I("Lead", solo.c_str(), (std::string("The ") + ld.name + " play your tune.").c_str(), {L("Lead", ld.name, R::Melody, F::Line, Au, {ld.p}, ld.level)}, 0.3f + 0.12f * ld.level, 0.3f));
    }
    for (auto& pr : pairs) {
        const LeadDef* ld = nullptr; for (auto& x : leads) if (x.p == pr.lead) ld = &x;
        const std::string name = std::string(ld->name) + ", " + pr.partnerName + " " + pr.how;
        if (has(name)) continue;
        std::vector<Layer> l {L("Lead", ld->name, R::Melody, F::Line, Au, {pr.lead}, ld->level)};
        if (pr.var > 0) l.push_back(SV("Second voice", (std::string(pr.partnerName) + ", " + pr.how).c_str(), {pr.partner}, pr.var, ld->level));
        else l.push_back(L("Octave", (std::string(pr.partnerName) + ", " + pr.how).c_str(), R::Melody, F::Line, Au, {pr.partner}, ld->level, pr.oct));
        v.push_back(I("Lead", name.c_str(), (std::string(ld->name) + " on your tune, " + pr.partnerName + " " + pr.how + ".").c_str(), l, 0.3f + 0.12f * ld->level, 0.35f));
    }
    // ---- percussion: toms, kick and timpani rhythms
    static const int hitVars[] = {2, 3, 4, 5, 8, 10, 11, 12, 13, 18, 21, 23, 24, 20};
    for (int hv : hitVars) {
        const std::string rh = hitsName(hv);
        const std::string a = "Toms on " + rh, b = "Kick and toms on " + rh, c = "Timpani on " + rh;
        if (!has(a)) v.push_back(I("Percussion", a.c_str(), ("Toms on " + rh + ", moving between low and mid.").c_str(), {L("Toms", ("Toms on " + rh).c_str(), R::Rhythm, F::Hits, q8, {Tm}, 3, 0, A::Auto, hv)}, 0.7f, 0.4f));
        if (!has(b)) v.push_back(I("Percussion", b.c_str(), ("Bass drum and toms together on " + rh + ".").c_str(), {L("Hits", ("Bass drum and toms on " + rh).c_str(), R::Rhythm, F::Hits, q8, {Bd, Tm}, 3, 0, A::Auto, hv)}, 0.8f, 0.45f));
        if (hv == 2 || hv == 3 || hv == 5 || hv == 6 || hv == 10 || hv == 13) if (!has(c)) v.push_back(I("Percussion", c.c_str(), ("Timpani on " + rh + ", on the root of the chord.").c_str(), {L("Timpani", ("Timpani on " + rh).c_str(), R::Rhythm, F::Hits, q8, {Ti}, 3, 0, A::Auto, hv)}, 0.7f, 0.4f));
    }
    struct TomRun { const char* name; Q rate; int var; const char* says; };
    static const TomRun toms[] = {
        {"Toms: pedal 8ths", q8, 22, "eighths returning to the low tom"}, {"Toms: rocking 8ths", q8, 5, "eighths rocking low and high"},
        {"Toms: falling 8ths", q8, 13, "eighths falling from the high tom"}, {"Toms: doubled 8ths", q8, 15, "eighths in pairs on each tom"},
        {"Toms: rolling 16ths", q16, 3, "sixteenths rolling up and back"}, {"Toms: tribal 16ths", q16, 9, "sixteenths around the high tom"},
        {"Toms: circling 16ths", q16, 16, "sixteenths circling the toms"}, {"Toms: leaping 16ths", q16, 24, "sixteenths leaping low and high"},
    };
    for (auto& t : toms) if (!has(t.name)) v.push_back(I("Percussion", t.name, (std::string("Toms: ") + t.says + ", the kick on the beat.").c_str(),
        {L("Toms", t.says, R::Rhythm, F::Ostinato, t.rate, {Tm}, 3, 0, A::Auto, t.var), L("Kick", "Bass drum on the beat", R::Rhythm, F::Pulse, q4, {Bd}, 3)}, 0.85f, 0.75f));
    const size_t total = 500, keep = total > v.size() ? std::min(rhythm.size(), total - v.size()) : 0;
    std::vector<Idea> kept;
    for (size_t i = 0; i < rhythm.size(); ++i) if ((i + 1) * keep / rhythm.size() > i * keep / rhythm.size()) kept.push_back(rhythm[i]);
    v.insert(v.begin() + (long) rhythmAt, kept.begin(), kept.end());
    // two ideas with the same name: the later one says which family it is from
    for (size_t i = 0; i < v.size(); ++i)
        for (size_t j = 0; j < i; ++j)
            if (v[j].name == v[i].name) { v[i].name += v[j].family == v[i].family ? std::string(" II") : " (" + v[i].family + ")"; j = (size_t) -1; }
    return v;
}


// ---------------------------------------------------------------- 1.2: 100 more, after the first 500 (their numbers stay)
// Odd and compound meters (each idea says which), and layered rhythmic loops: several layers at different
// rates and rhythms stacked into one groove (gallops against off-beats, triplets against sixteenths,
// pulses under swells), for strings, brass and woodwinds.
std::vector<Idea> withExtra(std::vector<Idea> v) {
    struct Ens { const char* name; std::vector<int> top, pad, low; A art; const char* topSays; const char* lowSays; int level; };
    static const Ens strings {"Strings", {V1, V2, Va}, {}, {Vc, Cb}, A::Spiccato, "Violins and violas", "Cellos and basses", 3};
    static const Ens lowStr {"Low strings", {Va, Vc}, {}, {Cb}, A::Spiccato, "Violas and cellos", "Basses", 3};
    static const Ens brass {"Brass", {Hn, Tp}, {}, {Tb, Tu}, A::Staccato, "Horns and trumpets", "Trombones and tuba", 4};
    static const Ens winds {"Woodwinds", {Fl, Ob, Cl}, {}, {Bn}, A::Staccato, "Flutes, oboes, clarinets", "Bassoons", 2};
    static const Ens pizz {"Pizzicato", {V1, V2, Va}, {}, {Vc, Cb}, A::Pizzicato, "Violins and violas, pizzicato", "Cellos and basses, pizzicato", 2};
    static const Ens piano {"Piano", {Pn1}, {}, {Vc, Cb}, A::Auto, "Piano", "Cellos and basses", 2};
    static const Ens harp {"Harp", {Hp}, {Va, Vc}, {Cb}, A::Auto, "Harp", "Basses", 1};
    static const Ens hybrid {"Hybrid", {V2, Va}, {Fr1}, {Fr2, Cb}, A::Spiccato, "Violins II and violas", "Synth bass slot and basses", 3};
    struct MeterIdea { const char* meter; const char* name; int world; const Ens* e; F fig; int contour; const char* says; };
    static const MeterIdea meters[] = {
        {"3/8", "3/8: strings in one", 13, &strings, F::Pulse, 0, "one strong beat in each short bar"},
        {"3/8", "3/8: rocking 16ths", 14, &strings, F::Ostinato, 5, "sixteenths rocking in each bar of three"},
        {"3/8", "3/8: pizzicato", 13, &pizz, F::Pulse, 0, "plucked eighths, one beat in a bar"},
        {"3/8", "3/8: harp", 14, &harp, F::Ostinato, 3, "the harp rolling in sixteenths"},
        {"3/4", "3/4: hemiola strings", 36, &strings, F::Pulse, 0, "eighths in three groups of two across the bar of three"},
        {"3/4", "3/4: hemiola brass", 36, &brass, F::Pulse, 0, "brass in groups of two across the three beats"},
        {"3/4", "3/4: sixteenths ostinato", 37, &strings, F::Ostinato, 22, "sixteenths returning to the root, a bar of three"},
        {"3/4", "3/4: woodwind sixteenths", 37, &winds, F::Ostinato, 4, "climbing sixteenths in three"},
        {"3/4", "3/4: piano sixteenths", 37, &piano, F::Ostinato, 9, "sixteenths around the top note, in three"},
        {"6/8", "6/8: strings 3+3", 15, &strings, F::Pulse, 0, "two groups of three eighths"},
        {"6/8", "6/8: lilting strings", 16, &strings, F::Pulse, 0, "long-short, long-short: the lilt of 6/8"},
        {"6/8", "6/8: hemiola", 17, &strings, F::Pulse, 0, "the 6/8 bar felt in three twos"},
        {"6/8", "6/8: tarantella", 18, &strings, F::Ostinato, 5, "running sixteenths, a whirling dance"},
        {"6/8", "6/8: off-beat pizzicato", 38, &pizz, F::Pulse, 0, "plucked eighths between the beats"},
        {"6/8", "6/8: brass 3+3", 15, &brass, F::Pulse, 0, "brass eighths in two threes"},
        {"6/8", "6/8: woodwind rocking", 15, &winds, F::Ostinato, 3, "woodwinds rocking in 6/8"},
        {"6/8", "6/8: harp", 15, &harp, F::Ostinato, 3, "the harp rolling in 6/8"},
        {"6/4", "6/4: strings 3+3", 33, &strings, F::Ostinato, 22, "eighths in two threes of quarter notes"},
        {"6/4", "6/4: strings 2+2+2", 34, &strings, F::Pulse, 0, "three groups of two beats"},
        {"6/4", "6/4: brass 2+2+2", 34, &brass, F::Pulse, 0, "brass in three groups of two"},
        {"6/4", "6/4: piano 3+3", 33, &piano, F::Ostinato, 12, "rising and falling eighths, two threes"},
        {"5/8", "5/8: strings 3+2", 23, &strings, F::Pulse, 0, "five eighths, three and two"},
        {"5/8", "5/8: strings 2+3", 24, &strings, F::Ostinato, 22, "five eighths, two and three, around the root"},
        {"5/8", "5/8: woodwinds 3+2", 23, &winds, F::Ostinato, 4, "woodwinds in three and two"},
        {"5/8", "5/8: pizzicato 2+3", 24, &pizz, F::Pulse, 0, "plucked, two and three"},
        {"5/4", "5/4: strings 3+2", 25, &strings, F::Pulse, 0, "five beats, three and two"},
        {"5/4", "5/4: strings 2+3", 26, &strings, F::Ostinato, 22, "five beats, two and three"},
        {"5/4", "5/4: driving 16ths", 27, &strings, F::Ostinato, 4, "sixteenths grouped 3+3+2+3+3+2+2+2"},
        {"5/4", "5/4: brass 3+2", 25, &brass, F::Pulse, 0, "brass in three and two"},
        {"5/4", "5/4: piano comping", 39, &piano, F::Pulse, 0, "jazzy chords in a five-beat bar"},
        {"5/4", "5/4: low strings 16ths", 27, &lowStr, F::Ostinato, 22, "low sixteenths in fives"},
        {"7/8", "7/8: strings 2+2+3", 28, &strings, F::Pulse, 0, "seven eighths, two, two and three"},
        {"7/8", "7/8: strings 3+2+2", 29, &strings, F::Pulse, 0, "seven eighths, three, two and two"},
        {"7/8", "7/8: sixteenths 2+2+3", 30, &strings, F::Ostinato, 22, "sixteenths in a Balkan seven"},
        {"7/8", "7/8: brass 2+2+3", 28, &brass, F::Pulse, 0, "brass in two, two and three"},
        {"7/8", "7/8: woodwinds 3+2+2", 29, &winds, F::Ostinato, 5, "woodwinds rocking in three, two and two"},
        {"7/8", "7/8: sparse pizzicato", 40, &pizz, F::Pulse, 0, "a plucked note on each group of seven"},
        {"7/8", "7/8: hybrid sixteenths", 30, &hybrid, F::Ostinato, 4, "climbing sixteenths in seven over a synth"},
        {"7/4", "7/4: strings 4+3", 31, &strings, F::Pulse, 0, "seven beats, four and three"},
        {"7/4", "7/4: strings 3+2+2", 32, &strings, F::Ostinato, 22, "seven beats, three, two and two"},
        {"7/4", "7/4: brass 4+3", 31, &brass, F::Pulse, 0, "brass in four and three"},
        {"7/4", "7/4: piano 3+2+2", 32, &piano, F::Ostinato, 12, "piano eighths in three, two and two"},
        {"9/8", "9/8: strings 3+3+3", 19, &strings, F::Pulse, 0, "three groups of three"},
        {"9/8", "9/8: strings 2+2+2+3", 20, &strings, F::Ostinato, 22, "the Turkish nine: two, two, two and three"},
        {"9/8", "9/8: woodwinds 2+2+2+3", 20, &winds, F::Ostinato, 4, "woodwinds in the Turkish nine"},
        {"9/8", "9/8: pizzicato 3+3+3", 19, &pizz, F::Pulse, 0, "plucked, three threes"},
        {"11/8", "11/8: strings 3+3+3+2", 35, &strings, F::Pulse, 0, "eleven eighths, three, three, three and two"},
        {"11/8", "11/8: strings ostinato", 35, &strings, F::Ostinato, 22, "an ostinato in eleven"},
        {"12/8", "12/8: strings 3+3+3+3", 21, &strings, F::Ostinato, 3, "four groups of three, rolling"},
        {"12/8", "12/8: shuffle", 22, &strings, F::Pulse, 0, "the long-short shuffle of 12/8"},
        {"12/8", "12/8: brass shuffle", 22, &brass, F::Pulse, 0, "brass on the shuffle"},
        {"12/8", "12/8: harp", 21, &harp, F::Ostinato, 3, "the harp rolling in 12/8"},
    };
    for (auto& m : meters) {
        const Ens& e = *m.e;
        const auto* w = worldRhythm(m.world);
        const int num = std::atoi(m.meter), den = std::atoi(std::strchr(m.meter, '/') + 1);
        const double stepQ = num * 4.0 / den / w->steps;   // one step of the rhythm, in quarter notes
        const Q grid = stepQ < 0.3 ? q16 : q8;
        std::vector<Layer> l;
        l.push_back(LW("Figure", (std::string(e.topSays) + ", " + m.says).c_str(), R::Harmony, m.fig, grid, e.top, e.level, e.art, m.world, m.contour));
        if (!e.pad.empty()) l.push_back(L("Pad", "Held underneath", R::Pad, F::Sustain, Au, e.pad, std::max(1, e.level - 1)));
        l.push_back(LW("Bass", (std::string(e.lowSays) + ", on the groups").c_str(), R::Bass, F::Pulse, grid, e.low, e.level, e.art == A::Auto ? A::Staccato : e.art, m.world));
        Idea id = I("Rhythm", m.name, (std::string(e.topSays) + ": " + m.says + ".").c_str(), l, 0.3f + 0.12f * e.level, 0.6f);
        id.meter = m.meter; id.group = "Meters";
        v.push_back(id);
    }
    // ---- layered loops: rhythmic layers stacked into one groove
    auto loop = [&] (const char* name, const char* says, std::vector<Layer> l, float energy) {
        Idea id = I("Rhythm", name, says, std::move(l), energy, 0.75f); id.group = "Layered loops"; v.push_back(id);
    };
    // strings
    loop("Strings loop: gallop, off-beats, quarters", "Three layers: violins I gallop, violins II off the beat, violas on the quarters.", {
        L("Gallop", "Violins I, x.xx", R::Harmony, F::Pulse, q16, {V1}, 3, 0, A::Spiccato, 2), L("Off-beats", "Violins II", R::Harmony, F::Pulse, q8, {V2}, 3, 0, A::Spiccato, 7),
        L("Quarters", "Violas", R::Harmony, F::Pulse, q4, {Va}, 3, 0, A::Staccato, 1), L("Bass", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato, 1)}, 0.85f);
    loop("Strings loop: triplets against 16ths", "Violins in triplets, violas in sixteenths: three against four.", {
        L("Triplets", "Violins", R::Harmony, F::Pulse, q8t, {V1, V2}, 3, 0, A::Spiccato, 1), L("Sixteenths", "Violas", R::Harmony, F::Pulse, q16, {Va}, 3, 0, A::Spiccato, 1),
        L("Bass", "Cellos and basses on the beat", R::Bass, F::Pulse, q4, {Vc, Cb}, 3, 0, A::Staccato, 1)}, 0.8f);
    loop("Strings loop: breathing pulse", "Violins and violas swell on each chord while the cellos pulse underneath.", {
        L("Swells", "Violins and violas", R::Pad, F::Swell, Au, {V1, V2, Va}, 2), L("Pulse", "Cellos, spiccato eighths", R::Harmony, F::Pulse, q8, {Vc}, 3, 0, A::Spiccato, 1),
        L("Bass", "Basses hold", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.6f);
    loop("Strings loop: stutter and swell", "Violins stutter in sixteenths over violas and cellos swelling.", {
        L("Stutter", "Violins", R::Harmony, F::Pulse, q16, {V1, V2}, 3, 0, A::Spiccato, 1), L("Swells", "Violas and cellos", R::Pad, F::Swell, Au, {Va, Vc}, 2),
        L("Bass", "Basses, eighths", R::Bass, F::Pulse, q8, {Cb}, 3, 0, A::Spiccato, 1)}, 0.8f);
    loop("Strings loop: gated on the and", "Sixteenths leaning on the off-beats, the bass skipping the downbeat.", {
        L("Sixteenths", "Violins and violas", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, 0, A::Spiccato, 17), L("Bass", "Cellos and basses off the beat", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato, 7)}, 0.85f);
    loop("Strings loop: rocking over a drone", "Violins rock in sixteenths over a held drone.", {
        L("Rocking", "Violins", R::Harmony, F::Ostinato, q16, {V1, V2}, 3, 0, A::Spiccato, 5), L("Drone", "Violas and cellos hold", R::Pad, F::Sustain, Au, {Va, Vc}, 2),
        L("Bass", "Basses hold", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.65f);
    loop("Strings loop: pedal and off-beat violas", "Violins circle the root in sixteenths, violas answer off the beat.", {
        L("Pedal", "Violins", R::Harmony, F::Ostinato, q16, {V1, V2}, 3, 0, A::Spiccato, 22), L("Off-beats", "Violas", R::Harmony, F::Pulse, q8, {Va}, 3, 0, A::Spiccato, 7),
        L("Bass", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato, 1)}, 0.85f);
    loop("Strings loop: climbing over a gallop", "Upper strings climb in sixteenths over a galloping bass.", {
        L("Climbing", "Violins and violas", R::Harmony, F::Ostinato, q16, {V1, V2, Va}, 3, 0, A::Spiccato, 4), L("Gallop", "Cellos and basses, x.xx", R::Bass, F::Pulse, q16, {Vc, Cb}, 3, 0, A::Spiccato, 2)}, 0.9f);
    loop("Strings loop: pizzicato and spiccato", "Plucked violins on the eighths, violas rocking spiccato sixteenths.", {
        L("Pizz", "Violins pizzicato", R::Harmony, F::Pulse, q8, {V1, V2}, 2, 0, A::Pizzicato, 1), L("Rocking", "Violas, spiccato", R::Harmony, F::Ostinato, q16, {Va}, 2, 0, A::Spiccato, 5),
        L("Bass", "Cellos and basses pizzicato", R::Bass, F::Pulse, q4, {Vc, Cb}, 2, 0, A::Pizzicato, 1)}, 0.6f);
    loop("Strings loop: tremolo bed with a pulse", "Violins tremolo, violas and cellos pulse in eighths.", {
        L("Tremolo", "Violins", R::Pad, F::Tremolo, Au, {V1, V2}, 2, 0, A::Tremolo), L("Pulse", "Violas and cellos", R::Harmony, F::Pulse, q8, {Va, Vc}, 3, 0, A::Spiccato, 1),
        L("Bass", "Basses hold", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.7f);
    loop("Strings loop: three over two", "Violins I in triplets over the others in eighths.", {
        L("Triplets", "Violins I", R::Harmony, F::Pulse, q8t, {V1}, 3, 0, A::Spiccato, 1), L("Eighths", "Violins II and violas", R::Harmony, F::Pulse, q8, {V2, Va}, 3, 0, A::Spiccato, 1),
        L("Bass", "Cellos and basses on the beat", R::Bass, F::Pulse, q4, {Vc, Cb}, 3, 0, A::Staccato, 1)}, 0.75f);
    loop("Strings loop: sparse ticks", "The first and last sixteenth of each beat, lots of air.", {
        L("Ticks", "Violins and violas", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 2, 0, A::Spiccato, 5), L("Bass", "Cellos and basses on 1 and 3", R::Bass, F::Hits, q8, {Vc, Cb}, 2, 0, A::Staccato, 2)}, 0.55f);
    loop("Strings loop: reverse gallop and swells", "Violins II and violas in the reverse gallop, violins I swelling above.", {
        L("Reverse gallop", "Violins II and violas", R::Harmony, F::Pulse, q16, {V2, Va}, 3, 0, A::Spiccato, 3), L("Swell", "Violins I", R::Pad, F::Swell, Au, {V1}, 2),
        L("Bass", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato, 1)}, 0.8f);
    loop("Strings loop: leaps over trills", "Violins I leap in sixteenths over trilling violins II and violas.", {
        L("Leaps", "Violins I", R::Harmony, F::Ostinato, q16, {V1}, 3, 0, A::Spiccato, 24), L("Trills", "Violins II and violas", R::Pad, F::Sustain, Au, {V2, Va}, 2, 0, A::Trill),
        L("Bass", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato, 1)}, 0.75f);
    loop("Strings loop: low engine", "Violas and cellos churn sixteenths, basses gallop, the violins swell on top.", {
        L("Engine", "Violas and cellos", R::Harmony, F::Ostinato, q16, {Va, Vc}, 3, 0, A::Spiccato, 22), L("Gallop", "Basses", R::Bass, F::Pulse, q16, {Cb}, 3, 0, A::Spiccato, 2),
        L("Swells", "Violins", R::Pad, F::Swell, Au, {V1, V2}, 2)}, 0.85f);
    loop("Strings loop: ticking violins", "Soft ticking violins over a quiet string bed.", {
        L("Ticks", "Violins I, x..x", R::Harmony, F::Pulse, q16, {V1}, 1, 0, A::Staccato, 5), L("Bed", "Violins II and violas", R::Pad, F::Sustain, Au, {V2, Va}, 1),
        L("Bass", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.35f);
    // brass
    loop("Brass loop: gallop horns, off-beat trombones", "Horns gallop, trombones answer off the beat, the tuba on the quarters.", {
        L("Gallop", "Horns, x.xx", R::Harmony, F::Pulse, q16, {Hn}, 3, 0, A::Staccato, 2), L("Off-beats", "Trombones", R::Harmony, F::Pulse, q8, {Tb}, 3, 0, A::Staccato, 7),
        L("Bass", "Tuba on the beat", R::Bass, F::Pulse, q4, {Tu}, 3, 0, A::Staccato, 1)}, 0.9f);
    loop("Brass loop: 3+3+2 stabs and horn swells", "Trumpets and trombones stab 3+3+2 while the horns swell.", {
        L("Stabs", "Trumpets and trombones", R::Harmony, F::Hits, q8, {Tp, Tb}, 4, 0, A::Marcato, 5), L("Swells", "Horns", R::Pad, F::Swell, Au, {Hn}, 3),
        L("Bass", "Tuba, 3+3+2", R::Bass, F::Hits, q8, {Tu}, 4, 0, A::Marcato, 5)}, 0.95f);
    loop("Brass loop: triplets over eighths", "Trumpets in triplets over horns in eighths.", {
        L("Triplets", "Trumpets", R::Harmony, F::Pulse, q8t, {Tp}, 3, 0, A::Staccato, 1), L("Eighths", "Horns", R::Harmony, F::Pulse, q8, {Hn}, 3, 0, A::Staccato, 1),
        L("Bass", "Trombones and tuba, eighths", R::Bass, F::Pulse, q8, {Tb, Tu}, 3, 0, A::Staccato, 1)}, 0.85f);
    loop("Brass loop: low brass pulse", "Trombones pulse in eighths, the horns swell, the tuba holds the floor.", {
        L("Pulse", "Trombones", R::Harmony, F::Pulse, q8, {Tb}, 3, 0, A::Staccato, 1), L("Swells", "Horns", R::Pad, F::Swell, Au, {Hn}, 2),
        L("Bass", "Tuba on the beat", R::Bass, F::Pulse, q4, {Tu}, 3, 0, A::Staccato, 1)}, 0.75f);
    loop("Brass loop: anticipations", "Brass chords pushed ahead of the beat.", {
        L("Pushes", "Horns and trumpets", R::Harmony, F::Hits, q8, {Hn, Tp}, 4, 0, A::Marcato, 24), L("Bass", "Trombones and tuba", R::Bass, F::Hits, q8, {Tb, Tu}, 4, 0, A::Marcato, 24)}, 0.9f);
    loop("Brass loop: rising swells", "The whole brass section swelling on each chord.", {
        L("Swells", "Horns, trumpets, trombones", R::Pad, F::Swell, Au, {Hn, Tp, Tb}, 3), L("Bass", "Tuba swells", R::Bass, F::Swell, Au, {Tu}, 3)}, 0.7f);
    loop("Brass loop: rocking horns", "Horns rocking in eighths over a trombone pulse.", {
        L("Rocking", "Horns", R::Harmony, F::Ostinato, q8, {Hn}, 3, 0, A::Staccato, 5), L("Bass", "Trombones on the beat", R::Bass, F::Pulse, q4, {Tb}, 3, 0, A::Staccato, 1)}, 0.75f);
    loop("Brass loop: trumpet stutter", "Trumpets stutter in sixteenths over held horns.", {
        L("Stutter", "Trumpets", R::Harmony, F::Pulse, q16, {Tp}, 3, 0, A::Staccato, 1), L("Hold", "Horns", R::Pad, F::Sustain, Au, {Hn}, 2),
        L("Bass", "Trombones and tuba, eighths", R::Bass, F::Pulse, q8, {Tb, Tu}, 3, 0, A::Staccato, 1)}, 0.85f);
    loop("Brass loop: pushes on the and", "Horns and trumpets leaning on the off-beats.", {
        L("Pushes", "Horns and trumpets", R::Harmony, F::Pulse, q8, {Hn, Tp}, 3, 0, A::Staccato, 17), L("Bass", "Trombones and tuba, eighths", R::Bass, F::Pulse, q8, {Tb, Tu}, 3, 0, A::Staccato, 1)}, 0.85f);
    loop("Brass loop: 3+2+2+1", "Horns and trombones in a 3+2+2+1 pattern, the tuba with them.", {
        L("Stabs", "Horns and trombones", R::Harmony, F::Hits, q8, {Hn, Tb}, 4, 0, A::Marcato, 13), L("Bass", "Tuba", R::Bass, F::Hits, q8, {Tu}, 4, 0, A::Marcato, 13)}, 0.9f);
    loop("Brass loop: off-beat sixteenths", "Horns in sixteenths skipping each downbeat.", {
        L("Off-beats", "Horns", R::Harmony, F::Pulse, q16, {Hn}, 3, 0, A::Staccato, 7), L("Bass", "Trombones and tuba, eighths", R::Bass, F::Pulse, q8, {Tb, Tu}, 3, 0, A::Staccato, 1)}, 0.85f);
    loop("Brass loop: horn pedal and tuba", "Horns circle the root in eighths, trombones hold, the tuba on the beat.", {
        L("Pedal", "Horns", R::Harmony, F::Ostinato, q8, {Hn}, 3, 0, A::Staccato, 22), L("Hold", "Trombones", R::Pad, F::Sustain, Au, {Tb}, 2),
        L("Bass", "Tuba on the beat", R::Bass, F::Pulse, q4, {Tu}, 3, 0, A::Staccato, 1)}, 0.75f);
    loop("Brass loop: brass and strings engine", "Horns and the inner strings gallop together over a low pulse.", {
        L("Gallop", "Horns", R::Harmony, F::Pulse, q16, {Hn}, 3, 0, A::Staccato, 2), L("Strings", "Violins II and violas, x.xx", R::Harmony, F::Pulse, q16, {V2, Va}, 3, 0, A::Spiccato, 2),
        L("Bass", "Trombones, tuba and basses, eighths", R::Bass, F::Pulse, q8, {Tb, Tu, Cb}, 3, 0, A::Staccato, 1)}, 0.95f);
    loop("Brass loop: reverse gallop", "Horns and trumpets short-short-long.", {
        L("Reverse gallop", "Horns and trumpets", R::Harmony, F::Pulse, q16, {Hn, Tp}, 3, 0, A::Staccato, 3), L("Bass", "Trombones and tuba, eighths", R::Bass, F::Pulse, q8, {Tb, Tu}, 3, 0, A::Staccato, 1)}, 0.9f);
    loop("Brass loop: soft ticks", "Quiet trumpet ticks over soft horns.", {
        L("Ticks", "Trumpets, x..x", R::Harmony, F::Pulse, q8, {Tp}, 1, 0, A::Staccato, 5), L("Hold", "Horns", R::Pad, F::Sustain, Au, {Hn}, 1),
        L("Bass", "Trombones hold", R::Bass, F::Sustain, Au, {Tb}, 1)}, 0.35f);
    loop("Brass loop: triplet swirl", "Horns swirl in sixteenth triplets over triplet trombones.", {
        L("Swirl", "Horns", R::Harmony, F::Ostinato, q16t, {Hn}, 3, 0, A::Staccato, 4), L("Bass", "Trombones and tuba, triplets", R::Bass, F::Pulse, q8t, {Tb, Tu}, 3, 0, A::Staccato, 1)}, 0.85f);
    // woodwinds
    loop("Woodwind loop: 16ths and triplets", "Flute rocking in sixteenths, clarinet rolling in triplets, bassoon on the eighths.", {
        L("Sixteenths", "Flute", R::Harmony, F::Ostinato, q16, {Fl}, 2, 0, A::Staccato, 5), L("Triplets", "Clarinet", R::Harmony, F::Ostinato, q8t, {Cl}, 2, 0, A::Staccato, 3),
        L("Bass", "Bassoon, eighths", R::Bass, F::Pulse, q8, {Bn}, 2, 0, A::Staccato, 1)}, 0.65f);
    loop("Woodwind loop: staccato chatter", "Woodwinds chatter in accented sixteenths.", {
        L("Chatter", "Flutes, oboes, clarinets", R::Harmony, F::Pulse, q16, {Fl, Ob, Cl}, 2, 0, A::Staccato, 9), L("Bass", "Bassoons, eighths", R::Bass, F::Pulse, q8, {Bn}, 2, 0, A::Staccato, 1)}, 0.7f);
    loop("Woodwind loop: flute trills over clarinet pulse", "The flute trills while the clarinets pulse in eighths.", {
        L("Trills", "Flute", R::Pad, F::Sustain, Au, {Fl}, 2, 0, A::Trill), L("Pulse", "Clarinets", R::Harmony, F::Pulse, q8, {Cl}, 2, 0, A::Staccato, 1),
        L("Bass", "Bassoon holds", R::Bass, F::Sustain, Au, {Bn}, 2)}, 0.55f);
    loop("Woodwind loop: breaths", "The woodwinds breathe in and out on each chord.", {
        L("Breaths", "Flutes, oboes, clarinets", R::Pad, F::Swell, Au, {Fl, Ob, Cl}, 2), L("Bass", "Bassoons breathe", R::Bass, F::Swell, Au, {Bn}, 2)}, 0.35f);
    loop("Woodwind loop: rocking reeds", "Oboes and clarinets rocking in eighths.", {
        L("Rocking", "Oboes and clarinets", R::Harmony, F::Ostinato, q8, {Ob, Cl}, 2, 0, A::Staccato, 5), L("Bass", "Bassoons on the beat", R::Bass, F::Pulse, q4, {Bn}, 2, 0, A::Staccato, 1)}, 0.55f);
    loop("Woodwind loop: gallop", "Flutes and clarinets in the gallop rhythm.", {
        L("Gallop", "Flutes and clarinets, x.xx", R::Harmony, F::Pulse, q16, {Fl, Cl}, 2, 0, A::Staccato, 2), L("Bass", "Bassoons, eighths", R::Bass, F::Pulse, q8, {Bn}, 2, 0, A::Staccato, 1)}, 0.75f);
    loop("Woodwind loop: flute and oboe interlock", "Flute on the beat, oboe between: one line from two players.", {
        LW("On the beat", "Flute", R::Harmony, F::Ostinato, q16, {Fl}, 2, A::Staccato, 9, 4), LW("Between", "Oboe", R::Harmony, F::Ostinato, q16, {Ob}, 2, A::Staccato, 10, 13),
        L("Hold", "Clarinets", R::Pad, F::Sustain, Au, {Cl}, 1), L("Bass", "Bassoon holds", R::Bass, F::Sustain, Au, {Bn}, 1)}, 0.6f);
    loop("Woodwind loop: arpeggio waves", "Flutes and clarinets ripple up and down, the oboe holds.", {
        L("Waves", "Flutes and clarinets", R::Harmony, F::ArpUpDown, q16, {Fl, Cl}, 2), L("Hold", "Oboe", R::Pad, F::Sustain, Au, {Ob}, 1),
        L("Bass", "Bassoons, eighths", R::Bass, F::Pulse, q8, {Bn}, 2, 0, A::Staccato, 1)}, 0.6f);
    loop("Woodwind loop: bassoon engine", "The bassoon gallops at the bottom under held clarinets and oboes.", {
        L("Hold", "Clarinets and oboes", R::Pad, F::Sustain, Au, {Cl, Ob}, 1), L("Engine", "Bassoon, x.xx", R::Bass, F::Pulse, q16, {Bn}, 2, 0, A::Staccato, 2)}, 0.55f);
    loop("Woodwind loop: off-beats", "Woodwinds between the beats.", {
        L("Off-beats", "Flutes, oboes, clarinets", R::Harmony, F::Pulse, q8, {Fl, Ob, Cl}, 2, 0, A::Staccato, 7), L("Bass", "Bassoons on the beat", R::Bass, F::Pulse, q4, {Bn}, 2, 0, A::Staccato, 1)}, 0.6f);
    loop("Woodwind loop: triplet swirl", "Flutes and clarinets swirl in sixteenth triplets.", {
        L("Swirl", "Flutes and clarinets", R::Harmony, F::Ostinato, q16t, {Fl, Cl}, 2, 0, A::Staccato, 4), L("Bass", "Bassoons, triplets", R::Bass, F::Pulse, q8t, {Bn}, 2, 0, A::Staccato, 1)}, 0.7f);
    loop("Woodwind loop: clarinet pedal", "Clarinets circle the root in sixteenths under soft flutes and oboes.", {
        L("Pedal", "Clarinets", R::Harmony, F::Ostinato, q16, {Cl}, 2, 0, A::Staccato, 22), L("Hold", "Flutes and oboes", R::Pad, F::Sustain, Au, {Fl, Ob}, 1),
        L("Bass", "Bassoons hold", R::Bass, F::Sustain, Au, {Bn}, 1)}, 0.55f);
    loop("Woodwind loop: 3+3+2", "Short woodwind chords on 1, 2& and 4.", {
        L("Stabs", "Flutes, oboes, clarinets", R::Harmony, F::Hits, q8, {Fl, Ob, Cl}, 3, 0, A::Staccato, 5), L("Bass", "Bassoons, 3+3+2", R::Bass, F::Hits, q8, {Bn}, 3, 0, A::Staccato, 5)}, 0.7f);
    loop("Woodwind loop: winds and pizzicato", "Woodwinds in eighths, the violins plucked off the beat.", {
        L("Eighths", "Flutes and clarinets", R::Harmony, F::Pulse, q8, {Fl, Cl}, 2, 0, A::Staccato, 1), L("Pizz", "Violins pizzicato, off the beat", R::Harmony, F::Pulse, q8, {V1, V2}, 2, 0, A::Pizzicato, 7),
        L("Bass", "Basses pizzicato on the beat", R::Bass, F::Pulse, q4, {Cb}, 2, 0, A::Pizzicato, 1)}, 0.55f);
    loop("Woodwind loop: harp sparkle", "The flute circles the top note, the harp ripples, clarinets hold.", {
        L("Flute", "Flute", R::Harmony, F::Ostinato, q16, {Fl}, 2, 0, A::Staccato, 9), L("Harp", "Harp", R::Harmony, F::ArpUp, q8, {Hp}, 1),
        L("Hold", "Clarinets", R::Pad, F::Sustain, Au, {Cl}, 1), L("Bass", "Bassoon holds", R::Bass, F::Sustain, Au, {Bn}, 1)}, 0.5f);
    loop("Woodwind loop: 16ths on the and", "Woodwind sixteenths leaning on the off-beats.", {
        L("Sixteenths", "Flutes, oboes, clarinets", R::Harmony, F::Pulse, q16, {Fl, Ob, Cl}, 2, 0, A::Staccato, 17), L("Bass", "Bassoons, eighths", R::Bass, F::Pulse, q8, {Bn}, 2, 0, A::Staccato, 1)}, 0.7f);
    // a later idea with a name already used says which family it is from
    for (size_t i = 500; i < v.size(); ++i)
        for (size_t j = 0; j < i; ++j)
            if (v[j].name == v[i].name) { v[i].name += " II"; j = (size_t) -1; }
    return v;
}
}

// ---------------------------------------------------------------- 1.2: "As is", after the first 600 (their numbers stay)
// Your notes as you play them (the chords on your attacks, your bass line, your tune), with one articulation: spiccato
// strings that only play spiccato, pizzicato basses and cellos, marcato brass... Rhythm ideas for your chords and bass,
// lead ideas for your tune, in the combinations an orchestrator uses.
std::vector<Idea> withAsIs(std::vector<Idea> v) {
    struct ArtN { A a; const char* name; };
    struct Ens { const char* name; std::vector<int> top, low; std::vector<ArtN> arts; };
    const std::vector<ArtN> strR = {{A::Sustain, "sustain"}, {A::Staccato, "staccato"}, {A::Spiccato, "spiccato"}, {A::Marcato, "marcato"}, {A::Pizzicato, "pizzicato"}, {A::Tremolo, "tremolo"}, {A::Trill, "trills"}};
    const std::vector<ArtN> brR = {{A::Sustain, "sustain"}, {A::Staccato, "staccato"}, {A::Marcato, "marcato"}};
    const std::vector<ArtN> wwR = {{A::Sustain, "sustain"}, {A::Staccato, "staccato"}, {A::Trill, "trills"}};
    const std::vector<Ens> rhythm = {
        {"strings", {V1, V2, Va}, {Vc, Cb}, strR}, {"upper strings", {V1, V2, Va}, {}, strR}, {"basses and cellos", {}, {Vc, Cb}, strR},
        {"violas and cellos", {Va}, {Vc}, strR}, {"violins", {V1, V2}, {}, strR},
        {"brass", {Hn, Tp}, {Tb, Tu}, brR}, {"horns", {Hn}, {}, brR}, {"low brass", {Tb}, {Tu}, brR},
        {"woodwinds", {Fl, Ob, Cl}, {Bn}, wwR},
    };
    for (auto& e : rhythm) for (auto& ar : e.arts) {
        std::vector<Layer> l;
        if (!e.top.empty()) { Layer x = L("Chords", "Your chords, on your attacks", R::Harmony, F::Sustain, Au, e.top, 2, 0, ar.a); x.asPlayed = true; l.push_back(x); }
        if (!e.low.empty()) { Layer x = L("Bass", "Your bass line, as you play it", R::Bass, F::Line, Au, e.low, 2, 0, ar.a); x.asPlayed = true; l.push_back(x); }
        const std::string name = std::string("As is: ") + e.name + " " + ar.name;
        Idea id = I("As is", name.c_str(), (std::string("Your chords and bass exactly as you play them, ") + e.name + " " + ar.name + " only.").c_str(), l, 0.5f, 0.5f);
        id.group = "As is";
        v.push_back(id);
    }
    const std::vector<ArtN> strL = {{A::Legato, "legato"}, {A::Sustain, "sustain"}, {A::Staccato, "staccato"}, {A::Spiccato, "spiccato"}, {A::Marcato, "marcato"}, {A::Pizzicato, "pizzicato"}, {A::Tremolo, "tremolo"}, {A::Trill, "trills"}};
    const std::vector<ArtN> brL = {{A::Legato, "legato"}, {A::Sustain, "sustain"}, {A::Staccato, "staccato"}, {A::Marcato, "marcato"}};
    const std::vector<ArtN> wwL = {{A::Legato, "legato"}, {A::Sustain, "sustain"}, {A::Staccato, "staccato"}, {A::Trill, "trills"}};
    struct LeadE { const char* name; std::vector<int> parts; int octPart; std::vector<ArtN> arts; };   // octPart: an octave below on it (-1 none)
    const std::vector<LeadE> leads = {
        {"violins", {V1}, -1, strL}, {"all violins", {V1, V2}, -1, strL}, {"violas", {Va}, -1, strL}, {"cellos", {Vc}, -1, strL},
        {"violins and cellos in octaves", {V1}, Vc, strL},
        {"horns", {Hn}, -1, brL}, {"trumpets", {Tp}, -1, brL}, {"trombones", {Tb}, -1, brL},
        {"flute", {Fl}, -1, wwL}, {"oboe", {Ob}, -1, wwL}, {"clarinet", {Cl}, -1, wwL}, {"bassoon", {Bn}, -1, wwL},
    };
    for (auto& e : leads) for (auto& ar : e.arts) {
        std::vector<Layer> l {L("Tune", "Your tune, as you play it", R::Melody, F::Line, Au, e.parts, 2, 0, ar.a)};
        if (e.octPart >= 0) l.push_back(L("Octave", "An octave below", R::Melody, F::Line, Au, {e.octPart}, 2, -1, ar.a));
        const std::string name = std::string("As is lead: ") + e.name + " " + ar.name;
        Idea id = I("As is", name.c_str(), (std::string("Your tune exactly as you play it, ") + e.name + " " + ar.name + " only.").c_str(), l, 0.45f, 0.35f);
        id.group = "As is";
        v.push_back(id);
    }
    return v;
}

// ---------------------------------------------------------------- 1.4.3: the new arpeggios (after all the others:
// a song remembers its ideas by number, so new ones only ever go at the end)
std::vector<Idea> withArps(std::vector<Idea> v) {
    struct Cell { const char* name; F fig; Q rate; const char* says; bool strings, winds, keys; };
    static const Cell cells[] = {
        {"arpeggio down-up 16ths", F::ArpDownUp, q16, "sixteenths down the chord and back up", true, true, true},
        {"broken 3rds 16ths", F::ArpThirds, q16, "sixteenths climbing the scale in broken thirds", true, true, true},
        {"broken 3rds 8ths", F::ArpThirds, q8, "eighths climbing the scale in broken thirds", false, true, true},
        {"broken 4ths 16ths", F::ArpFourths, q16, "sixteenths climbing the scale in broken fourths", true, true, true},
        {"broken 4ths triplets", F::ArpFourths, q8t, "triplets in broken fourths", false, true, true},
        {"random 16ths", F::ArpRandom, q16, "the chord's notes in a random order", false, true, true},
        {"pedal arpeggio 16ths", F::ArpPedal, q16, "sixteenths returning to the low note between the others", true, true, true},
        {"in-out arpeggio 16ths", F::ArpInOut, q16, "the outside notes closing in, then opening out", true, true, true},
    };
    struct Ens { const char* name; std::vector<int> top, low; A art; const char* topSays; const char* lowSays; int level; int kind; };   // kind 0 strings, 1 winds, 2 keys
    static const std::vector<Ens> ens = {
        {"Strings", {V1, V2, Va}, {Vc, Cb}, A::Spiccato, "Violins and violas", "Cellos and basses", 3, 0},
        {"Low strings", {Va, Vc}, {Cb}, A::Spiccato, "Violas and cellos", "Basses", 3, 0},
        {"Woodwinds", {Fl, Ob, Cl}, {Bn}, A::Staccato, "Flutes, oboes, clarinets", "Bassoons", 2, 1},
        {"Piano", {Pn1}, {Vc, Cb}, A::Auto, "Piano", "Cellos and basses, soft", 2, 2},
        {"Harp", {Hp}, {Cb}, A::Auto, "Harp", "Basses", 1, 2},
        {"Mallets", {Gl, Hp}, {Cb}, A::Auto, "Glockenspiel and harp", "Basses", 1, 2},
    };
    for (auto& e : ens)
        for (auto& c : cells) {
            if ((e.kind == 0 && !c.strings) || (e.kind == 1 && !c.winds) || (e.kind == 2 && !c.keys)) continue;
            const std::string name = std::string(e.name) + ": " + c.name;
            const A art = c.rate == q8 && e.art == A::Spiccato ? A::Auto : e.art;
            std::vector<Layer> l {L("Figure", (std::string(e.topSays) + ", " + c.says).c_str(), R::Harmony, c.fig, c.rate, e.top, e.level, 0, art),
                                  L("Bass", (std::string(e.lowSays) + " hold").c_str(), R::Bass, F::Sustain, Au, e.low, std::max(1, e.level - 1))};
            v.push_back(I("Rhythm", name.c_str(), (std::string(e.topSays) + ": " + c.says + ".").c_str(), l, std::min(0.95f, 0.25f + 0.15f * e.level + (c.rate == q16 ? 0.15f : 0.0f)), c.rate == q16 ? 0.8f : 0.6f));
        }
    const std::vector<Idea> hand = {
        I("Modern", "Broken 3rds machine", "Spiccato strings climb the scale in broken thirds over a synth bass and a 3+3+2 kick.", {
            L("3rds", "Violins II and violas, broken 3rds", R::Harmony, F::ArpThirds, q16, {V2, Va}, 3, 0, A::Spiccato),
            L("Synth", "Synth pad slot holds", R::Pad, F::Sustain, Au, {Fr1}, 2),
            L("Synth bass", "Synth bass slot and basses, eighths", R::Bass, F::Pulse, q8, {Fr2, Cb}, 3, 0, A::Auto, 1),
            L("Kick", "Bass drum, 3+3+2", R::Rhythm, F::Hits, q8, {Bd}, 3, 0, A::Auto, 5)}, 0.8f, 0.8f),
        I("Modern", "Minimal 4ths", "Piano in broken fourths, clarinets in broken thirds against it, strings hold: minimalist and glassy.", {
            L("Piano", "Piano, broken 4ths", R::Harmony, F::ArpFourths, q8, {Pn1}, 2),
            L("Clarinets", "Clarinets, broken 3rds", R::Harmony, F::ArpThirds, q8t, {Cl}, 2, 0, A::Staccato),
            L("Strings", "Violas and cellos hold", R::Pad, F::Sustain, Au, {Va, Vc}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.45f, 0.75f),
        I("Modern", "Random glass", "Harp and glockenspiel scatter the chord in random sixteenths, strings swell underneath.", {
            L("Glass", "Harp and glockenspiel, random", R::Colour, F::ArpRandom, q16, {Hp, Gl}, 1, 1),
            L("Swells", "Violins and violas swell", R::Pad, F::Swell, Au, {V1, V2, Va}, 1),
            L("Bass", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.3f, 0.55f),
        I("Modern", "Pedal engine", "Cellos hammer a pedal arpeggio in sixteenths, horns on the tune, toms push.", {
            L("Melody", "Horns", R::Melody, F::Line, Au, {Hn}, 3),
            L("Engine", "Cellos, pedal arpeggio", R::Harmony, F::ArpPedal, q16, {Vc}, 3, 0, A::Spiccato),
            L("High", "Violins hold", R::Pad, F::Sustain, Au, {V1, V2}, 2),
            L("Bass", "Basses, eighths", R::Bass, F::Pulse, q8, {Cb}, 3, 0, A::Spiccato, 1),
            L("Toms", "Toms", R::Rhythm, F::Ostinato, q8, {Tm}, 2)}, 0.85f, 0.8f),
        I("Modern", "Closing in", "Flutes and clarinets spiral from the outside notes in and back out, the oboe sings.", {
            L("Melody", "Oboe", R::Melody, F::Line, Au, {Ob}, 2),
            L("Spiral", "Flutes and clarinets, in-out", R::Harmony, F::ArpInOut, q16, {Fl, Cl}, 2, 0, A::Staccato),
            L("Hold", "Strings hold", R::Pad, F::Sustain, Au, {Va, Vc}, 1),
            L("Bass", "Bassoon and basses", R::Bass, F::Sustain, Au, {Bn, Cb}, 1)}, 0.5f, 0.75f),
        I("Modern", "Down-up waves", "The harp and piano fall and rise in sixteenths, a soft string pad, a held low note.", {
            L("Waves", "Harp and piano, down-up", R::Harmony, F::ArpDownUp, q16, {Hp, Pn1}, 2),
            L("Pad", "Strings", R::Pad, F::Sustain, Au, {V2, Va, Vc}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.4f, 0.7f),
        I("Hybrid", "Synth arp in 4ths", "The synth slot runs broken fourths, strings pulse off the beat, synth bass and a big kick.", {
            L("Synth arp", "Synth pad slot, broken 4ths", R::Harmony, F::ArpFourths, q16, {Fr1}, 3),
            L("Off-beats", "Violins and violas off the beat", R::Harmony, F::Pulse, q8, {V1, V2, Va}, 2, 0, A::Spiccato, 7),
            L("Synth bass", "Synth bass slot and cellos", R::Bass, F::Pulse, q8, {Fr2, Vc}, 3, 0, A::Auto, 1),
            L("Kick", "Bass drum on the beat", R::Rhythm, F::Pulse, q4, {Bd}, 3)}, 0.8f, 0.85f),
        I("Hybrid", "Three against four", "Woodwinds in triplet arpeggios against strings in broken-thirds sixteenths: a polyrhythm shimmer.", {
            L("Triplets", "Flutes and clarinets, triplets up", R::Harmony, F::ArpUp, q8t, {Fl, Cl}, 2, 0, A::Staccato),
            L("Sixteenths", "Violins II, broken 3rds", R::Harmony, F::ArpThirds, q16, {V2}, 2, 0, A::Spiccato),
            L("Pad", "Horns hold", R::Pad, F::Sustain, Au, {Hn}, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.6f, 0.85f),
        I("Hybrid", "Glitch pulse", "Random sixteenths in the synth slot and pizzicato, a pedal arpeggio in the violas, toms in eighths.", {
            L("Glitch", "Synth pad slot, random", R::Colour, F::ArpRandom, q16, {Fr1}, 2),
            L("Pizz", "Violins pizzicato, random", R::Harmony, F::ArpRandom, q8, {V1, V2}, 2, 0, A::Pizzicato),
            L("Pedal", "Violas, pedal arpeggio", R::Harmony, F::ArpPedal, q16, {Va}, 2, 0, A::Spiccato),
            L("Synth bass", "Synth bass slot", R::Bass, F::Pulse, q8, {Fr2}, 3, 0, A::Auto, 1),
            L("Toms", "Toms", R::Rhythm, F::Ostinato, q8, {Tm}, 2)}, 0.75f, 0.85f)
    };
    v.insert(v.end(), hand.begin(), hand.end());
    return v;
}

// ---------------------------------------------------------------- 1.5: percussion ideas for the whole percussion
// section (the ones before only used the orchestra's timpani, bass drum, snare, cymbals and toms). After all the
// others: a song remembers its ideas by number.
std::vector<Idea> withPercussionSection(std::vector<Idea> v) {
    auto k = [] (const char* id) { const auto& c = percCatalog(); for (size_t i = 0; i < c.size(); ++i) if (std::strcmp(c[i].id, id) == 0) return (int) i; return -1; };
    // a layer of the percussion beyond the orchestra's own (and, if any, the orchestra's drums with it)
    auto P = [&] (const char* n, const char* says, F f, Q q, std::initializer_list<const char*> ids, int lvl, std::vector<int> parts = {}) {
        Layer l = L(n, says, R::Rhythm, f, q, std::move(parts), lvl);
        for (auto* id : ids) { const int x = k(id); if (x >= 0) l.perc.push_back(x); }
        return l;
    };
    const std::vector<Idea> hand = {
        I("Percussion", "Shakers and tambourine", "Shakers in sixteenths, the tambourine on the backbeat: a light, moving groove.", {
            P("Shakers", "Shakers, sixteenths", F::Pulse, q16, {"shakers"}, 2),
            P("Tambourine", "Tambourine on the beats", F::Pulse, q4, {"tambourine"}, 2)}, 0.55f, 0.7f),
        I("Percussion", "Hand percussion", "Cabasa, claves and woodblocks interlock in eighths and sixteenths.", {
            P("Cabasa", "Cabasa, sixteenths", F::Pulse, q16, {"cabasa"}, 2),
            P("Claves", "Claves, a pattern", F::Ostinato, q8, {"claves"}, 2),
            P("Woodblocks", "Woodblocks on the beats", F::Hits, q4, {"woodblocks"}, 2)}, 0.6f, 0.75f),
        I("Percussion", "Latin metals", "Agogo and cowbells in a pattern, shakers underneath, timbales on the strong beats.", {
            P("Agogo", "Agogo and cowbells, a pattern", F::Ostinato, q8, {"agogo", "cowbell"}, 2),
            P("Shakers", "Shakers, eighths", F::Pulse, q8, {"shakers"}, 1),
            P("Timbales", "Timbales on the strong beats", F::Hits, q8, {"timbales"}, 3)}, 0.7f, 0.8f),
        I("Percussion", "Sparkle metals", "Triangle on the beat, mark tree and wind chimes shimmering over the chords.", {
            P("Triangle", "Triangle, quarters", F::Pulse, q4, {"triangle"}, 1),
            P("Shimmer", "Mark tree and wind chimes", F::Swell, Au, {"marktree", "chimes"}, 1)}, 0.3f, 0.35f),
        I("Percussion", "Woods clock", "Temple blocks and woodblocks tick like a clock, claves on the strong beats.", {
            P("Blocks", "Temple blocks and woodblocks, eighths", F::Pulse, q8, {"templeblocks", "woodblocks"}, 2),
            P("Claves", "Claves on the strong beats", F::Hits, q4, {"claves"}, 2)}, 0.45f, 0.6f),
        I("Percussion", "Mallets ostinato", "Marimba and xylophone ostinato on your chords, the vibraphone holds.", {
            P("Marimba", "Marimba, sixteenths on the chord", F::Ostinato, q16, {"marimba"}, 2),
            P("Xylophone", "Xylophone, eighths", F::Pulse, q8, {"xylophone"}, 1),
            P("Vibraphone", "Vibraphone holds the chord", F::Sustain, Au, {"vibraphone"}, 1)}, 0.55f, 0.75f),
        I("Percussion", "Crystal mallets", "Crotales and xylophone sparkle in arpeggios, tubular bells on the downbeats.", {
            P("Crotales", "Crotales, arpeggio up", F::ArpUp, q8, {"crotales"}, 1),
            P("Xylophone", "Xylophone, arpeggio down", F::ArpDown, q16, {"xylophone"}, 1),
            P("Bells", "Tubular bells on the downbeats", F::Hits, q2, {"tubularbells"}, 2)}, 0.45f, 0.6f),
        I("Percussion", "Military drums", "Field drum and snare in a march, the bass drum on the beat, piatti on the strong beats.", {
            P("Field drum", "Field drum, a march", F::March, q8, {"fielddrum"}, 3, {Sn}),
            P("Bass drum", "Bass drum on the beat", F::Pulse, q4, {}, 3, {Bd}),
            P("Piatti", "Piatti on the strong beats", F::Hits, q2, {"piatti"}, 3)}, 0.8f, 0.7f),
        I("Percussion", "Gongs and swells", "A suspended cymbal and tam-tam swell into each chord, the gong on the downbeat.", {
            P("Swell", "Suspended cymbal and tam-tam swell", F::Swell, Au, {"suscymbal", "tamtam"}, 2),
            P("Gong", "Gong on the downbeat", F::Hits, q2, {"gong"}, 2)}, 0.5f, 0.3f),
        I("Percussion", "Hybrid hits", "Anvil, piatti and the big drums hit together; rototoms drive sixteenths in between.", {
            P("Hits", "Anvil and piatti on the strong beats", F::Hits, q8, {"anvil", "piatti"}, 4, {Bd}),
            P("Rototoms", "Rototoms, sixteenths", F::Ostinato, q16, {"rototoms"}, 3),
            P("Taiko", "Toms, eighths", F::Ostinato, q8, {}, 3, {Tm})}, 0.95f, 0.85f),
        I("Percussion", "Winter bells", "Sleigh bells in eighths, the triangle on the beat, a glittering mark tree.", {
            P("Sleigh bells", "Sleigh bells, eighths", F::Pulse, q8, {"sleighbells"}, 2),
            P("Triangle", "Triangle on the beats", F::Pulse, q4, {"triangle"}, 1),
            P("Mark tree", "Mark tree swells", F::Swell, Au, {"marktree"}, 1)}, 0.45f, 0.6f),
        I("Percussion", "Castanets dance", "Castanets in a quick pattern, the tambourine shakes, a guiro scrapes the off-beats.", {
            P("Castanets", "Castanets, sixteenths pattern", F::Ostinato, q16, {"castanets"}, 2),
            P("Tambourine", "Tambourine, eighths", F::Pulse, q8, {"tambourine"}, 2),
            P("Guiro", "Guiro on the beats", F::Hits, q4, {"guiro"}, 1)}, 0.7f, 0.8f),
        I("Percussion", "Suspense effects", "A rain stick and sizzle cymbal breathe, the vibraslap and ratchet now and then.", {
            P("Rain stick", "Rain stick and sizzle cymbal swell", F::Swell, Au, {"rainstick", "sizzle"}, 1),
            P("Effects", "Vibraslap and ratchet on the downbeats", F::Hits, q2, {"vibraslap", "ratchet"}, 1)}, 0.3f, 0.25f),
        I("Percussion", "Timpani and tam-tam", "Timpani on the strong beats, a tam-tam swell into the bar, the field drum rolls.", {
            P("Timpani", "Timpani on the strong beats", F::Hits, q2, {}, 3, {Ti}),
            P("Tam-tam", "Tam-tam swell", F::Swell, Au, {"tamtam"}, 2),
            P("Roll", "Field drum roll", F::Tremolo, Au, {"fielddrum"}, 2)}, 0.75f, 0.5f),
        I("Percussion", "Afro groove", "Gankogui bell pattern, shakers in sixteenths, the jawbone on the beat.", {
            P("Bell", "Gankogui, a pattern", F::Ostinato, q8, {"gankogui"}, 2),
            P("Shakers", "Shakers and cabasa, sixteenths", F::Pulse, q16, {"shakers", "cabasa"}, 2),
            P("Jawbone", "Jawbone on the beats", F::Hits, q4, {"jawbone"}, 1)}, 0.7f, 0.85f),
        I("Percussion", "Ship's bell and finger cymbals", "Finger cymbals on the beat, the ship's bell on the downbeats: an eastern colour.", {
            P("Finger cymbals", "Finger cymbals, quarters", F::Pulse, q4, {"fingercymbals"}, 1),
            P("Bell", "Ship's bell on the downbeats", F::Hits, q2, {"shipsbell"}, 1)}, 0.3f, 0.4f),
    };
    v.insert(v.end(), hand.begin(), hand.end());
    return v;
}

// 1.5: the Signature collection: modern, layered ideas (ostinatos with accents and rests, interlocking strings, world
// grooves under film harmony, octave doublings, the big drums with the low strings). Shown first. New ones at the end.
std::vector<Idea> withSignature(std::vector<Idea> v) {
    auto k = [] (const char* id) { const auto& c = percCatalog(); for (size_t i = 0; i < c.size(); ++i) if (std::strcmp(c[i].id, id) == 0) return (int) i; return -1; };
    auto O = [] (Layer l, int dbl) { l.dblOct = dbl; return l; };
    auto W = [&] (Layer l, std::initializer_list<const char*> ids) { for (auto* id : ids) { const int x = k(id); if (x >= 0) l.perc.push_back(x); } return l; };
    auto S = [] (Idea i) { i.group = "Signature"; return i; };
    const char* SG = "Signature";
    const std::vector<Idea> sig = {
        // ---- rhythm (your chords, any tune on top)
        S(I(SG, "Pulse engine", "Violins II and violas drive accented sixteenths, the low strings pump eighths, horns swell, timpani mark the bar.", {
            L("Motor", "Violins II and violas, accented sixteenths", R::Harmony, F::Ostinato, q16, {V2, Va}, 3, 0, A::Spiccato, 3),
            L("Pump", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Marcato),
            L("Swell", "Horns swell into each chord", R::Pad, F::Swell, Au, {Hn}, 2),
            L("Mark", "Timpani on the downbeat", R::Rhythm, F::Hits, q2, {Ti}, 3)}, 0.8f, 0.8f)),
        S(I(SG, "Clave motor", "The strings play the son clave in sixteenths, the low strings answer it, brass stabs the habanera.", {
            LW("Clave", "Violins and violas on the son clave", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, A::Spiccato, 2),
            LW("Bass", "Cellos and basses on the clave's accents", R::Bass, F::Hits, q16, {Vc, Cb}, 3, A::Marcato, 2),
            LW("Stabs", "Horns and trombones, habanera stabs", R::Rhythm, F::Hits, q16, {Hn, Tb}, 2, A::Staccato, 12)}, 0.75f, 0.75f)),
        S(I(SG, "Interlocking strings", "Violins I on the beat, violins II off it: one shimmering line of sixteenths; violas and cellos hold, basses pluck.", {
            LW("On", "Violins I, on the beat", R::Harmony, F::Pulse, q16, {V1}, 2, A::Spiccato, 9),
            LW("Off", "Violins II, off the beat", R::Harmony, F::Pulse, q16, {V2}, 2, A::Spiccato, 10),
            L("Hold", "Violas and cellos hold the chord", R::Pad, F::Sustain, Au, {Va, Vc}, 2),
            L("Pluck", "Basses pluck the beat", R::Bass, F::Pulse, q4, {Cb}, 2, 0, A::Pizzicato)}, 0.6f, 0.8f)),
        S(I(SG, "Glass arpeggios", "Harp climbs in sixteenths, glockenspiel falls in eighths, flutes and clarinets ripple; the strings hold softly.", {
            L("Harp", "Harp, up in sixteenths", R::Harmony, F::ArpUp, q16, {Hp}, 2),
            L("Glock", "Glockenspiel, down in eighths", R::Harmony, F::ArpDown, q8, {Gl}, 1),
            L("Ripple", "Flutes and clarinets, up and down in triplets", R::Harmony, F::ArpUpDown, q16t, {Fl, Cl}, 1),
            L("Bed", "Strings hold the chord", R::Pad, F::Sustain, Au, {V2, Va, Vc}, 1),
            L("Root", "Basses hold the root", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.4f, 0.7f)),
        S(I(SG, "Rising thirds", "Violins climb in broken thirds, violas and cellos rock in eighths, low brass grows under it.", {
            L("Climb", "Violins, broken thirds in sixteenths", R::Harmony, F::ArpThirds, q16, {V1, V2}, 3, 0, A::Legato),
            L("Rock", "Violas and cellos, broken chords", R::Harmony, F::Broken, q8, {Va, Vc}, 2),
            L("Grow", "Trombones and tuba swell", R::Pad, F::Swell, Au, {Tb, Tu}, 2),
            L("Bass", "Basses hold", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.65f, 0.75f)),
        S(I(SG, "Heartbeat", "Low strings and bass drum beat like a heart, a thin high tremolo above, the timpani in the distance.", {
            L("Beat", "Cellos and basses, the heartbeat", R::Bass, F::Pulse, q8, {Vc, Cb}, 2, 0, A::Marcato, 5),
            L("Drum", "Bass drum with them", R::Rhythm, F::Pulse, q8, {Bd}, 2, 0, A::Auto, 5),
            L("Thread", "Violins I, a thin tremolo high up", R::Pad, F::Tremolo, Au, {V1}, 1, 1, A::Tremolo),
            L("Distant", "Timpani on beat 1", R::Rhythm, F::Hits, q2, {Ti}, 1)}, 0.45f, 0.45f)),
        S(I(SG, "Bowed motor", "Violas and cellos turn an eighth-note figure, violins swell over it, trombones and tuba breathe in halves.", {
            L("Motor", "Violas and cellos, a turning figure", R::Harmony, F::Ostinato, q8, {Va, Vc}, 3, 0, A::Spiccato, 7),
            L("Swell", "Violins swell", R::Pad, F::Swell, Au, {V1, V2}, 2),
            L("Breathe", "Trombones and tuba, halves", R::Bass, F::Pulse, q2, {Tb, Tu, Cb}, 2)}, 0.6f, 0.65f)),
        S(I(SG, "Marcato chug", "Cellos and basses chug eighths an octave apart, horns and trombones punch a pattern, violins hold above.", {
            O(L("Chug", "Cellos and basses, eighths, with the octave below", R::Bass, F::Pulse, q8, {Vc, Cb}, 4, 0, A::Marcato), -1),
            L("Punch", "Horns and trombones, a pattern", R::Rhythm, F::Hits, q8, {Hn, Tb}, 3, 0, A::Marcato, 4),
            L("Hold", "Violins and violas hold", R::Pad, F::Sustain, Au, {V1, V2, Va}, 3)}, 0.85f, 0.7f)),
        S(I(SG, "Trailer braams", "Brass swell to a roar on each chord, low strings hold, the big drums and a crash hit the downbeat.", {
            L("Braam", "Horns, trombones and tuba swell", R::Pad, F::Swell, Au, {Hn, Tb, Tu}, 4),
            O(L("Low", "Cellos and basses hold, with the octave below", R::Bass, F::Sustain, Au, {Vc, Cb}, 4), -1),
            L("Boom", "Timpani, bass drum and toms on the downbeat", R::Rhythm, F::Hits, q2, {Ti, Bd, Tm}, 4),
            L("Crash", "Cymbals on the downbeat", R::Rhythm, F::Hits, q2, {Cy}, 3)}, 0.95f, 0.4f)),
        S(I(SG, "Shimmer bed", "Violins tremolo very softly, flutes and clarinets glitter in random sixteenths, harp rings over the bass.", {
            L("Tremolo", "Violins, a soft tremolo", R::Pad, F::Tremolo, Au, {V1, V2}, 1, 0, A::Tremolo),
            L("Glitter", "Flutes and clarinets, the chord in a random order", R::Harmony, F::ArpRandom, q16, {Fl, Cl}, 1, 0, A::Staccato),
            L("Ring", "Harp, the low note between the others", R::Harmony, F::ArpPedal, q8, {Hp}, 1),
            L("Bass", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.3f, 0.6f)),
        S(I(SG, "Baião run", "Pizzicato strings bounce on the baião, bassoons and cellos lock with it, clarinets and oboes stab.", {
            LW("Bounce", "Violins and violas, pizzicato baião", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 2, A::Pizzicato, 11),
            LW("Lock", "Bassoons, cellos and basses on it", R::Bass, F::Hits, q16, {Bn, Vc, Cb}, 2, A::Staccato, 11),
            L("Stabs", "Oboes and clarinets on the off-beats", R::Rhythm, F::Hits, q8, {Ob, Cl}, 1, 0, A::Staccato)}, 0.65f, 0.75f)),
        S(I(SG, "Habanera smoke", "Plucked low strings on the habanera, violas and violins II hold, a clarinet answers.", {
            LW("Habanera", "Cellos and basses, pizzicato habanera", R::Bass, F::Hits, q16, {Vc, Cb}, 2, A::Pizzicato, 12),
            L("Hold", "Violins II and violas hold", R::Pad, F::Sustain, Au, {V2, Va}, 1),
            L("Answer", "Clarinets on beat 2", R::Rhythm, F::Hits, q4, {Cl}, 1, 0, A::Staccato, 2)}, 0.45f, 0.5f)),
        S(I(SG, "Cinquillo fire", "Violins II and violas spit the cinquillo, brass hit its accents, basses drive eighths.", {
            LW("Cinquillo", "Violins II and violas, the cinquillo", R::Harmony, F::Pulse, q16, {V2, Va}, 3, A::Spiccato, 1),
            LW("Accents", "Trumpets and trombones on its accents", R::Rhythm, F::Hits, q16, {Tp, Tb}, 3, A::Marcato, 1),
            L("Drive", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato)}, 0.85f, 0.85f)),
        S(I(SG, "Pedal machine", "Strings hammer the low note between the others in sixteenths, bassoons and basses hold, horns warm it.", {
            L("Machine", "Violins and violas, pedal arpeggio", R::Harmony, F::ArpPedal, q16, {V1, V2, Va}, 3, 0, A::Spiccato),
            L("Hold", "Bassoons, cellos and basses hold", R::Bass, F::Sustain, Au, {Bn, Vc, Cb}, 2),
            L("Warm", "Horns hold the chord", R::Pad, F::Sustain, Au, {Hn}, 2)}, 0.7f, 0.8f)),
        S(I(SG, "Spiral", "Violins spiral from the outside notes in and back out, violas and cellos break the chord, basses hold.", {
            L("Spiral", "Violins, outside in and back", R::Harmony, F::ArpInOut, q16, {V1, V2}, 2, 0, A::Legato),
            L("Break", "Violas and cellos, broken chords", R::Harmony, F::Broken, q8, {Va, Vc}, 2),
            L("Bass", "Basses hold", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.55f, 0.75f)),
        S(I(SG, "Woodwind clockwork", "Flutes, oboes and clarinets tick an accented sixteenth pattern, bassoons and plucked strings keep time.", {
            L("Clockwork", "Flutes, oboes and clarinets, a pattern", R::Harmony, F::Ostinato, q16, {Fl, Ob, Cl}, 2, 0, A::Staccato, 5),
            L("Bassoons", "Bassoons, eighths", R::Bass, F::Pulse, q8, {Bn}, 2, 0, A::Staccato),
            L("Pluck", "Strings pluck the beat", R::Harmony, F::Pulse, q4, {V2, Va, Vc, Cb}, 1, 0, A::Pizzicato)}, 0.55f, 0.8f)),
        S(I(SG, "Low string fury", "Cellos and basses tear through sixteenths, trombones and tuba hit the beat, timpani roll.", {
            O(L("Fury", "Cellos and basses, sixteenths, with the octave below", R::Bass, F::Ostinato, q16, {Vc, Cb}, 4, 0, A::Spiccato, 9), -1),
            L("Hits", "Trombones and tuba on the beat", R::Rhythm, F::Hits, q4, {Tb, Tu}, 3, 0, A::Marcato),
            L("Roll", "Timpani roll", R::Rhythm, F::Tremolo, Au, {Ti}, 3),
            L("Hold", "Violins hold high", R::Pad, F::Sustain, Au, {V1, V2}, 3, 1)}, 0.9f, 0.8f)),
        S(I(SG, "Floating fifths", "Horns hold soft open chords, violins swell and fade, the harp breaks the chord slowly.", {
            L("Horns", "Horns, soft", R::Pad, F::Sustain, Au, {Hn}, 1),
            L("Swell", "Violins swell and fade", R::Pad, F::Swell, Au, {V1, V2}, 1),
            L("Harp", "Harp, broken chords in eighths", R::Harmony, F::Broken, q8, {Hp}, 1),
            L("Bass", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.25f, 0.4f)),
        S(I(SG, "Taiko engine", "Toms drive eighths, the bass drum on the beat, low strings chug with them, trombones hit.", {
            L("Taiko", "Toms, eighths", R::Rhythm, F::Ostinato, q8, {Tm}, 4, 0, A::Auto, 2),
            L("Kick", "Bass drum on the beat", R::Rhythm, F::Pulse, q4, {Bd}, 4),
            L("Chug", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Marcato),
            L("Hits", "Trombones on the downbeat", R::Rhythm, F::Hits, q2, {Tb}, 3, 0, A::Marcato)}, 0.9f, 0.75f)),
        S(I(SG, "Minimal cells", "Violins II, violas and marimba repeat small accented cells, cellos and basses hold: a slow-turning machine.", {
            W(L("Cells", "Violins II and violas, little cells", R::Harmony, F::Ostinato, q8, {V2, Va}, 2, 0, A::Staccato, 11), {"marimba"}),
            L("Hold", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 2),
            L("Top", "Violins I hold the top note", R::Pad, F::Sustain, Au, {V1}, 1, 1)}, 0.5f, 0.7f)),
        // ---- lead (a tune over any rhythm)
        S(I(SG, "Soaring octaves", "Violins I and II take the tune in octaves: the big film-score sound.", {
            O(L("Tune", "Violins I and II, in octaves", R::Melody, F::Line, Au, {V1, V2}, 3, 0, A::Legato), -1)}, 0.7f, 0.5f)),
        S(I(SG, "Horn anthem", "Horns sing the tune with the octave below, the violins answer in the gaps.", {
            O(L("Tune", "Horns, with the octave below", R::Melody, F::Line, Au, {Hn}, 4, 0, A::Legato), -1),
            L("Answer", "Violins answer in the gaps", R::Counter, F::Line, Au, {V1}, 2)}, 0.8f, 0.5f)),
        S(I(SG, "Celesta lullaby", "Flutes with the glockenspiel an octave up: a music box over your chords.", {
            L("Tune", "Flutes", R::Melody, F::Line, Au, {Fl}, 2),
            O(L("Box", "Glockenspiel, an octave up", R::Colour, F::Line, Au, {Gl}, 1), 1)}, 0.3f, 0.4f)),
        S(I(SG, "Cello confession", "Cellos sing the tune, violas follow a sixth below.", {
            L("Tune", "Cellos", R::Melody, F::Line, Au, {Vc}, 3, 0, A::Legato),
            SV("Second voice", "Violas, a sixth below", {Va}, 3, 2, A::Legato)}, 0.45f, 0.4f)),
        S(I(SG, "Trumpet herald", "Trumpets call the tune, horns echo it a third below.", {
            L("Tune", "Trumpets", R::Melody, F::Line, Au, {Tp}, 4, 0, A::Marcato),
            SV("Echo", "Horns, a third below", {Hn}, 2, 3)}, 0.85f, 0.45f)),
        S(I(SG, "Reed duet", "Oboe and clarinet sing together in thirds and sixths.", {
            L("Tune", "Oboes", R::Melody, F::Line, Au, {Ob}, 2),
            SV("Second voice", "Clarinets, smart: thirds and sixths", {Cl}, 1, 2)}, 0.4f, 0.4f)),
        // ---- full ensemble
        I(SG, "City rising", "Horns and violins I carry the tune; strings drive the son clave, low strings pump, timpani and toms mark it.", {
            L("Tune", "Horns and violins I", R::Melody, F::Line, Au, {Hn, V1}, 3),
            LW("Clave", "Violins II and violas, son clave", R::Harmony, F::Pulse, q16, {V2, Va}, 3, A::Spiccato, 2),
            L("Pump", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Marcato),
            L("Drums", "Timpani and toms on the downbeat", R::Rhythm, F::Hits, q2, {Ti, Tm}, 3)}, 0.8f, 0.75f),
        I(SG, "Northern lights", "Flutes and violins I float the tune, the harp ripples, strings shimmer in tremolo, the glockenspiel sparkles.", {
            L("Tune", "Flutes and violins I", R::Melody, F::Line, Au, {Fl, V1}, 2),
            L("Harp", "Harp, up and down", R::Harmony, F::ArpUpDown, q16, {Hp}, 1),
            L("Shimmer", "Violins II and violas, soft tremolo", R::Pad, F::Tremolo, Au, {V2, Va}, 1, 0, A::Tremolo),
            L("Bass", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 1),
            O(L("Sparkle", "Glockenspiel doubles the tune an octave up", R::Colour, F::Line, Au, {Gl}, 1), 1)}, 0.35f, 0.6f),
        I(SG, "Iron march", "Trumpets and horns call the tune; strings hammer sixteenths, low brass march, snare and bass drum drive.", {
            L("Tune", "Trumpets and horns", R::Melody, F::Line, Au, {Tp, Hn}, 4, 0, A::Marcato),
            L("Hammer", "Violins and violas, accented sixteenths", R::Harmony, F::Ostinato, q16, {V1, V2, Va}, 3, 0, A::Spiccato, 3),
            L("March", "Trombones, tuba, cellos and basses: root and fifth", R::Bass, F::March, Au, {Tb, Tu, Vc, Cb}, 3),
            L("Snare", "Snare, a march", R::Rhythm, F::March, q8, {Sn}, 3),
            L("Kick", "Bass drum on the beat", R::Rhythm, F::Pulse, q4, {Bd}, 3)}, 0.9f, 0.8f),
        I(SG, "Last stand", "Violins in octaves with the horns on the tune; violas and cellos turn eighths, low brass swell, timpani and cymbals hit.", {
            O(L("Tune", "Violins in octaves, horns with them", R::Melody, F::Line, Au, {V1, V2, Hn}, 4, 0, A::Legato), -1),
            L("Turn", "Violas and cellos, a turning figure", R::Harmony, F::Ostinato, q8, {Va, Vc}, 3, 0, A::Spiccato, 7),
            L("Swell", "Trombones and tuba swell", R::Pad, F::Swell, Au, {Tb, Tu}, 3),
            L("Bass", "Basses hold", R::Bass, F::Sustain, Au, {Cb}, 3),
            L("Hits", "Timpani and cymbals on the downbeat", R::Rhythm, F::Hits, q2, {Ti, Cy}, 4)}, 0.95f, 0.7f),
        I(SG, "Paper boats", "A clarinet sings, the harp breaks the chord, strings pluck, a flute adds colour on top.", {
            L("Tune", "Clarinets", R::Melody, F::Line, Au, {Cl}, 2),
            L("Harp", "Harp, broken chords", R::Harmony, F::Broken, q8, {Hp}, 2),
            L("Pluck", "Strings pluck the beat", R::Harmony, F::Pulse, q4, {V2, Va, Vc, Cb}, 1, 0, A::Pizzicato),
            O(L("Colour", "Flutes, an octave up", R::Colour, F::Line, Au, {Fl}, 1), 1)}, 0.35f, 0.5f),
        I(SG, "Night chase", "Horns carry the tune; strings spit the cinquillo, basses drive, the snare and toms race.", {
            L("Tune", "Horns", R::Melody, F::Line, Au, {Hn}, 4, 0, A::Marcato),
            LW("Cinquillo", "Violins and violas, the cinquillo", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, A::Spiccato, 1),
            L("Drive", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato),
            L("Snare", "Snare, sixteenths pattern", R::Rhythm, F::Ostinato, q16, {Sn}, 3, 0, A::Auto, 4),
            L("Toms", "Toms on the strong beats", R::Rhythm, F::Hits, q4, {Tm}, 3)}, 0.9f, 0.85f),
    };
    v.insert(v.end(), sig.begin(), sig.end());
    return v;
}

// ---------------------------------------------------------------- 1.9.1: more for the whole orchestra (after all the
// others: a song remembers its ideas by number). Each plays every instrument it names (coretests checks it).
std::vector<Idea> withEnsemble191(std::vector<Idea> v) {
    auto O = [] (Layer l, int dbl) { l.dblOct = dbl; return l; };
    const std::vector<Idea> more = {
        // ---- Film
        I("Film", "Open sky", "Horns and violas sing the tune in unison; violins shimmer high, the harp rolls, low strings and trombones hold.", {
            L("Tune", "Horns and violas", R::Melody, F::Line, Au, {Hn, Va}, 3, 0, A::Legato),
            L("Shimmer", "Violins, high tremolo", R::Pad, F::Tremolo, Au, {V1, V2}, 1, 1, A::Tremolo),
            L("Harp", "Harp, rolling up", R::Harmony, F::ArpUp, q16, {Hp}, 2),
            L("Low", "Trombones hold", R::Pad, F::Sustain, Au, {Tb}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.6f, 0.65f),
        I("Film", "Homecoming", "The oboe has the tune, clarinets and bassoons carry the chords, strings breathe, the harp answers.", {
            L("Tune", "Oboe", R::Melody, F::Line, Au, {Ob}, 2),
            L("Winds", "Clarinets and bassoons, held chords", R::Pad, F::Sustain, Au, {Cl, Bn}, 2),
            L("Strings", "Violins and violas swell", R::Pad, F::Swell, Au, {V1, V2, Va}, 1),
            L("Harp", "Harp, broken chords", R::Harmony, F::Broken, q8, {Hp}, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.4f, 0.55f),
        I("Film", "The long road", "Cellos sing; violas turn eighths; violins hold a high chord; horns and basses carry the bass.", {
            L("Tune", "Cellos", R::Melody, F::Line, Au, {Vc}, 3, 0, A::Legato),
            L("Motion", "Violas, broken eighths", R::Harmony, F::Broken, q8, {Va}, 2),
            L("High", "Violins hold", R::Pad, F::Sustain, Au, {V1, V2}, 1),
            L("Horns", "Horns, warm chords", R::Pad, F::Swell, Au, {Hn}, 2),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.5f, 0.6f),
        I("Film", "Starlit waltz", "Violins I waltz the tune; the low strings and harp play oom-pah-pah, flutes and glockenspiel sparkle.", {
            L("Tune", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            L("Waltz", "Violins II, violas and harp", R::Harmony, F::Waltz, Au, {V2, Va, Hp}, 2),
            L("Bass", "Cellos and basses on one", R::Bass, F::Waltz, Au, {Vc, Cb}, 2),
            O(L("Sparkle", "Flutes and glockenspiel, an octave up", R::Colour, F::Line, Au, {Fl, Gl}, 1), 1)}, 0.45f, 0.6f),
        I("Film", "Memory", "Piano alone with the tune; strings come in underneath, a clarinet answers.", {
            L("Tune", "Piano", R::Melody, F::Line, Au, {Pn1}, 2),
            L("Chords", "Piano 2, broken chords", R::Harmony, F::Broken, q8, {Pn2}, 1),
            L("Strings", "Violins II, violas and cellos hold", R::Pad, F::Sustain, Au, {V2, Va, Vc}, 1),
            SV("Answer", "Clarinet, a second voice", {Cl}, 2, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.3f, 0.45f),
        // ---- Trailer and action
        I("Trailer", "Titan rising", "Horns and trombones on the tune; strings hammer eighths; tuba and basses pound; timpani, bass drum and cymbals hit.", {
            L("Tune", "Horns and trombones", R::Melody, F::Line, Au, {Hn, Tb}, 4, 0, A::Marcato),
            L("Hammer", "Violins and violas, eighths", R::Harmony, F::Ostinato, q8, {V1, V2, Va}, 4, 0, A::Spiccato, 2),
            L("Pound", "Tuba, cellos and basses", R::Bass, F::Pulse, q8, {Tu, Vc, Cb}, 4, 0, A::Marcato),
            L("Hits", "Timpani, bass drum and cymbals", R::Rhythm, F::Hits, q2, {Ti, Bd, Cy}, 4)}, 1.0f, 0.85f),
        I("Trailer", "Ticking clock", "Horns on the tune; violins tick in sixteenths, the low strings pulse, trombones swell, the snare and toms build.", {
            L("Tune", "Horns", R::Melody, F::Line, Au, {Hn}, 3, 0, A::Marcato),
            L("Tick", "Violins, sixteenths", R::Harmony, F::Pulse, q16, {V1, V2}, 3, 0, A::Spiccato),
            L("Pulse", "Violas, cellos and basses, eighths", R::Bass, F::Pulse, q8, {Va, Vc, Cb}, 3, 0, A::Staccato),
            L("Swell", "Trombones and tuba swell", R::Pad, F::Swell, Au, {Tb, Tu}, 3),
            L("Snare", "Snare, a pattern", R::Rhythm, F::Ostinato, q16, {Sn}, 2, 0, A::Auto, 1),
            L("Toms", "Toms on the beats", R::Rhythm, F::Hits, q4, {Tm}, 3)}, 0.8f, 0.8f),
        I("Trailer", "Shield wall", "Trumpets call the tune; horns answer; strings in octaves drive; low brass and timpani on every beat.", {
            L("Tune", "Trumpets", R::Melody, F::Line, Au, {Tp}, 4, 0, A::Marcato),
            SV("Answer", "Horns, a second voice", {Hn}, 1, 3),
            O(L("Drive", "Violins and violas, eighths in octaves", R::Harmony, F::Ostinato, q8, {V1, V2, Va}, 3, 0, A::Spiccato, 5), -1),
            L("Low", "Trombones, tuba, cellos and basses", R::Bass, F::Pulse, q4, {Tb, Tu, Vc, Cb}, 4, 0, A::Marcato),
            L("Timpani", "Timpani on the beats", R::Rhythm, F::Pulse, q4, {Ti}, 3)}, 0.95f, 0.85f),
        I("Action", "Rooftops", "Strings race in sixteenths; horns stab the tune; bassoons and low strings drive; snare, toms and cymbals.", {
            L("Race", "Violins and violas, sixteenths", R::Harmony, F::Ostinato, q16, {V1, V2, Va}, 3, 0, A::Spiccato, 3),
            L("Tune", "Horns", R::Melody, F::Line, Au, {Hn}, 4, 0, A::Marcato),
            L("Drive", "Bassoons, cellos and basses, eighths", R::Bass, F::Pulse, q8, {Bn, Vc, Cb}, 3, 0, A::Staccato),
            L("Snare", "Snare, sixteenths", R::Rhythm, F::Ostinato, q16, {Sn}, 3, 0, A::Auto, 4),
            L("Toms and cymbals", "Toms and cymbals on the strong beats", R::Rhythm, F::Hits, q4, {Tm, Cy}, 3)}, 0.9f, 0.9f),
        I("Action", "Pursuit", "Trumpets and violins I on the tune; clarinets and violas spin; trombones bite; bass drum and snare push.", {
            L("Tune", "Trumpets and violins I", R::Melody, F::Line, Au, {Tp, V1}, 4),
            L("Spin", "Clarinets and violas, sixteenths", R::Harmony, F::ArpUpDown, q16, {Cl, Va}, 3),
            L("Bite", "Trombones, accents", R::Harmony, F::Hits, q4, {Tb}, 3, 0, A::Marcato),
            L("Bass", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato),
            L("Drums", "Bass drum and snare", R::Rhythm, F::March, q8, {Bd, Sn}, 3)}, 0.9f, 0.85f),
        I("Action", "Iron gears", "Trumpets on the tune; strings and bassoons lock together in eighths, horns hold, tuba and timpani on the beat.", {
            L("Tune", "Trumpets", R::Melody, F::Line, Au, {Tp}, 3, 0, A::Marcato),
            L("Gears", "Violins, violas and bassoons", R::Harmony, F::Ostinato, q8, {V1, V2, Va, Bn}, 3, 0, A::Staccato, 6),
            L("Horns", "Horns hold", R::Pad, F::Sustain, Au, {Hn}, 3),
            L("Bass", "Tuba, cellos and basses", R::Bass, F::Pulse, q4, {Tu, Vc, Cb}, 3, 0, A::Marcato),
            L("Timpani", "Timpani", R::Rhythm, F::Pulse, q4, {Ti}, 3)}, 0.8f, 0.8f),
        // ---- Fantasy and adventure
        I("Fantasy", "Dragon's flight", "Horns soar with the tune; strings sweep up in runs; flutes and harp glitter; low brass and timpani.", {
            L("Tune", "Horns", R::Melody, F::Line, Au, {Hn}, 4, 0, A::Legato),
            L("Runs", "Violins and violas, runs", R::Harmony, F::Runs, q16, {V1, V2, Va}, 3),
            L("Glitter", "Flutes and harp, up and down", R::Harmony, F::ArpUpDown, q16, {Fl, Hp}, 2),
            L("Low brass", "Trombones and tuba", R::Bass, F::Sustain, Au, {Tb, Tu}, 3),
            L("Bass", "Cellos and basses", R::Bass, F::Pulse, q4, {Vc, Cb}, 3),
            L("Timpani", "Timpani on the strong beats", R::Rhythm, F::Hits, q2, {Ti}, 3)}, 0.85f, 0.8f),
        I("Fantasy", "Enchanted wood", "A flute weaves the tune; clarinets bubble; violins tremolo far away; harp and glockenspiel ring.", {
            L("Tune", "Flute", R::Melody, F::Line, Au, {Fl}, 2),
            L("Bubble", "Clarinets, broken", R::Harmony, F::Alberti, q16, {Cl}, 1),
            L("Far", "Violins, soft tremolo", R::Pad, F::Tremolo, Au, {V1, V2}, 1, 0, A::Tremolo),
            L("Ring", "Harp and glockenspiel", R::Colour, F::Broken, q8, {Hp, Gl}, 1),
            L("Bass", "Violas and cellos hold", R::Bass, F::Sustain, Au, {Va, Vc}, 1)}, 0.3f, 0.6f),
        I("Fantasy", "The quest begins", "Trumpets and violins I on the tune; violas and cellos gallop; horns hold; the snare marches.", {
            L("Tune", "Trumpets and violins I", R::Melody, F::Line, Au, {Tp, V1}, 3),
            L("Gallop", "Violas and cellos, the gallop", R::Harmony, F::Ostinato, q16, {Va, Vc}, 3, 0, A::Spiccato, 2),
            L("Horns", "Horns hold", R::Pad, F::Sustain, Au, {Hn}, 2),
            L("Bass", "Basses and tuba", R::Bass, F::March, Au, {Cb, Tu}, 3),
            L("Snare", "Snare, a march", R::Rhythm, F::March, q8, {Sn}, 2)}, 0.75f, 0.75f),
        I("Fantasy", "Kingdom by the sea", "Violins in octaves on the tune; horns swell; the harp rolls; trombones and basses hold; cymbals swell in.", {
            O(L("Tune", "Violins in octaves", R::Melody, F::Line, Au, {V1, V2}, 3, 0, A::Legato), -1),
            L("Horns", "Horns swell", R::Pad, F::Swell, Au, {Hn}, 3),
            L("Harp", "Harp, rolling", R::Harmony, F::ArpUp, q16, {Hp}, 2),
            L("Low", "Violas, trombones, cellos and basses", R::Bass, F::Sustain, Au, {Va, Tb, Vc, Cb}, 2),
            L("Cymbals", "Cymbals on the downbeats", R::Rhythm, F::Hits, q2, {Cy}, 2)}, 0.7f, 0.65f),
        // ---- Horror and tension
        I("Horror", "Something in the house", "Violins scratch high tremolo; violas pulse; bassoons and cellos creep; the bass drum thuds far away.", {
            L("Scratch", "Violins, high tremolo", R::Pad, F::Tremolo, Au, {V1, V2}, 1, 1, A::Tremolo),
            L("Pulse", "Violas, quarter notes", R::Harmony, F::Pulse, q4, {Va}, 1),
            L("Creep", "Bassoons and cellos", R::Melody, F::Line, Au, {Bn, Vc}, 2),
            L("Bass", "Basses hold", R::Bass, F::Sustain, Au, {Cb}, 1),
            L("Thud", "Bass drum, the downbeat", R::Rhythm, F::Hits, q2, {Bd}, 2)}, 0.35f, 0.4f),
        I("Horror", "Cold breath", "A thin, high violin line; flutes and clarinets breathe slow swells; strings hold low; trombones growl; a cymbal swell on the bar.", {
            L("Breath", "Flutes and clarinets swell", R::Pad, F::Swell, Au, {Fl, Cl}, 1),
            L("Tune", "Violins I, high and thin", R::Melody, F::Line, Au, {V1}, 1),
            L("Cluster", "Violas and cellos hold", R::Pad, F::Sustain, Au, {Va, Vc}, 1),
            L("Growl", "Trombones and tuba swell", R::Bass, F::Swell, Au, {Tb, Tu}, 2),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1),
            L("Cymbal", "Cymbals, a swell on the bar", R::Rhythm, F::Hits, q2, {Cy}, 1, 0, A::Roll)}, 0.3f, 0.35f),
        I("Horror", "Heartbeat", "The low strings and bass drum beat like a heart; violins hold one high note; horns stopped and quiet.", {
            L("Heart", "Cellos and basses", R::Bass, F::Hits, q4, {Vc, Cb}, 2, 0, A::Marcato),
            L("Drum", "Bass drum with them", R::Rhythm, F::Hits, q4, {Bd}, 2),
            L("High", "Violins I hold", R::Pad, F::Sustain, Au, {V1}, 1, 1),
            L("Horns", "Horns, quiet chords", R::Pad, F::Sustain, Au, {Hn}, 1),
            L("Line", "Violas, the tune", R::Melody, F::Line, Au, {Va}, 2)}, 0.4f, 0.4f),
        // ---- Hybrid and modern
        I("Hybrid", "Pulse city", "Pianos pulse in eighths; strings play the tune and chords; low strings drive; toms and snare push.", {
            L("Pulse", "Pianos in eighths", R::Harmony, F::Pulse, q8, {Pn1, Pn2}, 3),
            L("Tune", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            L("Chords", "Violins II and violas hold", R::Pad, F::Sustain, Au, {V2, Va}, 2),
            L("Drive", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato),
            L("Drums", "Toms and snare", R::Rhythm, F::Ostinato, q16, {Tm, Sn}, 3, 0, A::Auto, 2)}, 0.8f, 0.8f),
        I("Hybrid", "Neon rain", "Piano arpeggios; violins and violas in slow swells; cellos on the tune; low brass and bass drum underneath.", {
            L("Arp", "Piano, up and down", R::Harmony, F::ArpUpDown, q16, {Pn1}, 2),
            L("Swell", "Violins and violas swell", R::Pad, F::Swell, Au, {V1, V2, Va}, 2),
            L("Tune", "Cellos", R::Melody, F::Line, Au, {Vc}, 3),
            L("Low", "Trombones, tuba and basses", R::Bass, F::Sustain, Au, {Tb, Tu, Cb}, 2),
            L("Drum", "Bass drum on the downbeat", R::Rhythm, F::Hits, q2, {Bd}, 2)}, 0.55f, 0.65f),
        I("Modern", "Interlocking", "Violins I and II, violas and the piano lock into one moving pattern; cellos and basses hold; horns the tune.", {
            L("Lock 1", "Violins I", R::Harmony, F::Ostinato, q16, {V1}, 2, 0, A::Spiccato, 4),
            L("Lock 2", "Violins II", R::Harmony, F::ArpDown, q16, {V2}, 2, 0, A::Spiccato),
            L("Lock 3", "Violas and piano", R::Harmony, F::Broken, q8, {Va, Pn1}, 2),
            L("Tune", "Horns", R::Melody, F::Line, Au, {Hn}, 3),
            L("Bass", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.6f, 0.8f),
        I("Modern", "Big sky ostinato", "The whole orchestra on one ostinato in eighths, the tune in trumpets and violins, timpani and cymbals.", {
            L("Tune", "Trumpets and violins I", R::Melody, F::Line, Au, {Tp, V1}, 4),
            L("Ostinato", "Violins II, violas, clarinets", R::Harmony, F::Ostinato, q8, {V2, Va, Cl}, 3, 0, A::Staccato, 1),
            L("Horns", "Horns swell", R::Pad, F::Swell, Au, {Hn}, 3),
            L("Bass", "Trombones, tuba, cellos and basses", R::Bass, F::Pulse, q8, {Tb, Tu, Vc, Cb}, 3),
            L("Hits", "Timpani and cymbals", R::Rhythm, F::Hits, q2, {Ti, Cy}, 3)}, 0.9f, 0.85f),
        // ---- Romantic and classical
        I("Romantic", "Moonlit balcony", "Violins I sing; violas and cellos rock in broken chords; clarinets hold; the harp sighs; basses on one.", {
            L("Tune", "Violins I", R::Melody, F::Line, Au, {V1}, 3, 0, A::Legato),
            L("Rocking", "Violas and cellos, broken", R::Harmony, F::Broken, q8, {Va, Vc}, 2),
            L("Winds", "Clarinets hold", R::Pad, F::Sustain, Au, {Cl}, 1),
            L("Harp", "Harp, rolled", R::Harmony, F::ArpUp, q8, {Hp}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.45f, 0.6f),
        I("Romantic", "Grand finale", "Everyone: violins, trumpets and horns on the tune, winds trill, strings tremolo, low brass, timpani roll and cymbals.", {
            L("Tune", "Violins I, trumpets and horns", R::Melody, F::Line, Au, {V1, Tp, Hn}, 4),
            L("Trill", "Flutes and oboes trill", R::Colour, F::Sustain, Au, {Fl, Ob}, 3, 0, A::Trill),
            L("Tremolo", "Violins II and violas, tremolo", R::Pad, F::Tremolo, Au, {V2, Va}, 3, 0, A::Tremolo),
            L("Bass", "Trombones, tuba, bassoons, cellos and basses", R::Bass, F::Sustain, Au, {Tb, Tu, Bn, Vc, Cb}, 4),
            L("Timpani", "Timpani roll", R::Rhythm, F::Sustain, Au, {Ti}, 3, 0, A::Roll),
            L("Cymbals", "Cymbals on the downbeat", R::Rhythm, F::Hits, q2, {Cy}, 3)}, 1.0f, 0.9f),
        I("Classical", "Clockmaker's minuet", "Oboes on the tune; violins in Alberti; violas and bassoons on the beats; cellos and basses walk.", {
            L("Tune", "Oboes", R::Melody, F::Line, Au, {Ob}, 2),
            L("Alberti", "Violins II, Alberti", R::Harmony, F::Alberti, q16, {V2}, 2),
            L("Beats", "Violas and bassoons", R::Harmony, F::Pulse, q4, {Va, Bn}, 2, 0, A::Staccato),
            SV("Second", "Violins I, a third below", {V1}, 1, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Pulse, q4, {Vc, Cb}, 2, 0, A::Staccato)}, 0.5f, 0.6f),
        I("Classical", "Sunday in the park", "Flutes and violins on the tune; clarinets and horns oom-pah; low strings march; glockenspiel tinkles.", {
            L("Tune", "Flutes and violins I", R::Melody, F::Line, Au, {Fl, V1}, 3),
            L("Oom-pah", "Clarinets, horns and violins II", R::Harmony, F::Waltz, Au, {Cl, Hn, V2}, 2),
            L("March", "Cellos and basses", R::Bass, F::March, Au, {Vc, Cb}, 2),
            O(L("Tinkle", "Glockenspiel, an octave up", R::Colour, F::Line, Au, {Gl}, 1), 1)}, 0.55f, 0.6f),
        // ---- Ambient and ballad
        I("Ambient", "Slow tide", "Strings in slow swells, flutes and clarinets breathe, the piano drops single notes, horns far away.", {
            L("Tide", "Violins and violas swell", R::Pad, F::Swell, Au, {V1, V2, Va}, 1),
            L("Breath", "Flutes and clarinets swell", R::Pad, F::Swell, Au, {Fl, Cl}, 1),
            L("Drops", "Piano, the tune", R::Melody, F::Line, Au, {Pn1}, 1),
            L("Horns", "Horns hold", R::Pad, F::Sustain, Au, {Hn}, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.15f, 0.35f),
        I("Ambient", "Glass garden", "Harp and glockenspiel in slow broken chords, vibraphone colour, violins hold, cellos the tune.", {
            L("Garden", "Harp and glockenspiel", R::Harmony, F::Broken, q8, {Hp, Gl}, 1),
            L("Hold", "Violins hold", R::Pad, F::Sustain, Au, {V1, V2}, 1),
            L("Tune", "Cellos", R::Melody, F::Line, Au, {Vc}, 2),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.2f, 0.45f),
        I("Ballad", "Last dance", "Piano and violins on the tune; violas and cellos hold; horns swell in the chorus; basses and harp.", {
            L("Tune", "Piano and violins I", R::Melody, F::Line, Au, {Pn1, V1}, 3),
            L("Hold", "Violins II, violas and cellos", R::Pad, F::Sustain, Au, {V2, Va, Vc}, 2),
            L("Horns", "Horns swell", R::Pad, F::Swell, Au, {Hn}, 2),
            L("Harp", "Harp, broken", R::Harmony, F::Broken, q8, {Hp}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.5f, 0.55f),
        I("Ballad", "Rain on the window", "A clarinet sings; the piano breaks the chords; strings hold softly; a bassoon underneath.", {
            L("Tune", "Clarinet", R::Melody, F::Line, Au, {Cl}, 2),
            L("Piano", "Piano, broken chords", R::Harmony, F::Broken, q8, {Pn1}, 2),
            L("Strings", "Violins and violas hold", R::Pad, F::Sustain, Au, {V1, V2, Va}, 1),
            L("Bass", "Bassoons, cellos and basses", R::Bass, F::Sustain, Au, {Bn, Vc, Cb}, 1)}, 0.3f, 0.45f),
        // ---- Chamber, folk, latin, jazz
        I("Chamber", "Garden quartet", "The string quartet: violins I the tune, II and viola the chords, cello the bass, all lightly.", {
            L("Tune", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Chords", "Violins II and violas, broken", R::Harmony, F::Broken, q8, {V2, Va}, 2),
            L("Bass", "Cellos", R::Bass, F::Pulse, q4, {Vc}, 2)}, 0.4f, 0.5f),
        I("Chamber", "Wind serenade", "Oboes and clarinets in duet, horns and bassoons on the chords, a light pizzicato bass.", {
            L("Tune", "Oboes", R::Melody, F::Line, Au, {Ob}, 2),
            SV("Duet", "Clarinets, a second voice", {Cl}, 1, 2),
            L("Chords", "Horns and bassoons", R::Harmony, F::Pulse, q4, {Hn, Bn}, 2, 0, A::Staccato),
            L("Bass", "Basses pizzicato", R::Bass, F::Pulse, q4, {Cb}, 2, 0, A::Pizzicato)}, 0.45f, 0.5f),
        I("Folk", "Village dance", "Violins on the tune, a flute doubles; violas and cellos drone; the strings stamp the beat with the bass drum.", {
            L("Tune", "Violins I and flute", R::Melody, F::Line, Au, {V1, Fl}, 3),
            L("Drone", "Violas and cellos", R::Pad, F::Sustain, Au, {Va, Vc}, 2),
            L("Stamp", "Violins II on the beat", R::Harmony, F::Pulse, q4, {V2}, 2, 0, A::Staccato),
            L("Bass", "Basses", R::Bass, F::March, Au, {Cb}, 2),
            L("Drum", "Bass drum", R::Rhythm, F::Pulse, q4, {Bd}, 2)}, 0.65f, 0.65f),
        I("Latin", "Plaza at night", "Trumpets on the tune; strings play the son clave in chords; the bass walks the tumbao; toms and snare.", {
            L("Tune", "Trumpets", R::Melody, F::Line, Au, {Tp}, 3),
            LW("Clave", "Violins and violas, the clave", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 2, A::Staccato, 1),
            L("Bass", "Cellos and basses", R::Bass, F::PizzWalk, Au, {Vc, Cb}, 2, 0, A::Pizzicato),
            L("Drums", "Toms and snare", R::Rhythm, F::Ostinato, q8, {Tm, Sn}, 2, 0, A::Auto, 3)}, 0.65f, 0.7f),
        I("Jazz", "Late show", "Trombones and clarinets on the tune; horns and violas pad; a walking pizzicato bass; brushes on the snare.", {
            L("Tune", "Trombones and clarinets", R::Melody, F::Line, Au, {Tb, Cl}, 3),
            L("Pad", "Horns and violas", R::Pad, F::Sustain, Au, {Hn, Va}, 2),
            L("Walk", "Basses, walking", R::Bass, F::PizzWalk, Au, {Cb}, 2, 0, A::Pizzicato),
            L("Brushes", "Snare", R::Rhythm, F::Pulse, q8t, {Sn}, 1),
            L("Piano", "Piano comps on the beats", R::Harmony, F::Pulse, q4, {Pn1}, 2)}, 0.5f, 0.6f),
        // ---- the whole orchestra, everyone in
        I("Signature", "Tutti: hymn", "The whole orchestra as a hymn: winds, brass and strings in chords, the tune on top, the basses walking slowly.", {
            L("Tune", "Violins I, flutes and trumpets", R::Melody, F::Line, Au, {V1, Fl, Tp}, 3),
            L("Winds", "Oboes, clarinets and bassoons", R::Pad, F::Sustain, Au, {Ob, Cl, Bn}, 2),
            L("Brass", "Horns and trombones", R::Pad, F::Sustain, Au, {Hn, Tb}, 3),
            L("Strings", "Violins II and violas", R::Pad, F::Sustain, Au, {V2, Va}, 2),
            L("Bass", "Tuba, cellos and basses", R::Bass, F::Sustain, Au, {Tu, Vc, Cb}, 3),
            L("Timpani", "Timpani on the downbeat", R::Rhythm, F::Hits, q2, {Ti}, 2)}, 0.7f, 0.7f),
        I("Signature", "Tutti: march", "The whole orchestra marching: brass on the tune, winds and strings in chords, low brass march, snare, bass drum, cymbals.", {
            L("Tune", "Trumpets and horns", R::Melody, F::Line, Au, {Tp, Hn}, 4, 0, A::Marcato),
            L("Chords", "Flutes, oboes, clarinets, violins and violas", R::Harmony, F::Pulse, q4, {Fl, Ob, Cl, V1, V2, Va}, 3, 0, A::Staccato),
            L("March", "Trombones, tuba, bassoons, cellos and basses", R::Bass, F::March, Au, {Tb, Tu, Bn, Vc, Cb}, 3),
            L("Snare", "Snare, a march", R::Rhythm, F::March, q8, {Sn}, 3),
            L("Drums", "Bass drum and cymbals", R::Rhythm, F::Pulse, q4, {Bd, Cy}, 3)}, 0.85f, 0.8f),
        I("Signature", "Tutti: flowing", "The whole orchestra flowing: strings in sixteenths, winds in eighths, horns the tune, low strings and harp.", {
            L("Tune", "Horns and violins I", R::Melody, F::Line, Au, {Hn, V1}, 3),
            L("Flow", "Violins II and violas, sixteenths", R::Harmony, F::ArpUpDown, q16, {V2, Va}, 2),
            L("Winds", "Flutes, oboes and clarinets, eighths", R::Harmony, F::Broken, q8, {Fl, Ob, Cl}, 2),
            L("Harp", "Harp", R::Harmony, F::ArpUp, q16, {Hp}, 1),
            L("Bass", "Bassoons, cellos and basses", R::Bass, F::Sustain, Au, {Bn, Vc, Cb}, 2),
            L("Low brass", "Trombones swell", R::Pad, F::Swell, Au, {Tb}, 2)}, 0.65f, 0.8f),
        I("Signature", "Tutti: thunder", "Everyone at full power: tune in octaves in violins, trumpets and horns; strings hammer; low brass; all the drums.", {
            O(L("Tune", "Violins, trumpets and horns in octaves", R::Melody, F::Line, Au, {V1, V2, Tp, Hn}, 4, 0, A::Marcato), -1),
            L("Hammer", "Violas and woodwinds, sixteenths", R::Harmony, F::Ostinato, q16, {Va, Fl, Ob, Cl}, 3, 0, A::Staccato, 3),
            L("Low", "Trombones, tuba, bassoons, cellos and basses", R::Bass, F::Pulse, q8, {Tb, Tu, Bn, Vc, Cb}, 4, 0, A::Marcato),
            L("Timpani", "Timpani", R::Rhythm, F::Pulse, q4, {Ti}, 4),
            L("Drums", "Bass drum, snare, cymbals and toms", R::Rhythm, F::Hits, q4, {Bd, Sn, Cy, Tm}, 4)}, 1.0f, 0.95f),
        I("Signature", "Tutti: dawn", "The whole orchestra waking: violins hold high, winds call, horns swell, piano and harp ripple, the low strings rise.", {
            L("High", "Violins hold, high", R::Pad, F::Sustain, Au, {V1, V2}, 1, 1),
            L("Call", "Flutes and oboes, the tune", R::Melody, F::Line, Au, {Fl, Ob}, 2),
            L("Horns", "Horns swell", R::Pad, F::Swell, Au, {Hn}, 2),
            L("Ripple", "Piano and harp", R::Harmony, F::ArpUpDown, q16, {Pn1, Hp}, 1),
            L("Rise", "Violas, cellos and basses swell", R::Bass, F::Swell, Au, {Va, Vc, Cb}, 2),
            L("Winds", "Clarinets and bassoons hold", R::Pad, F::Sustain, Au, {Cl, Bn}, 1)}, 0.4f, 0.65f),
    };
    v.insert(v.end(), more.begin(), more.end());
    return v;
}


// 1.9.6: the Modern collection: today's film, game and trailer scoring, in the spirit of ensemble-pattern instruments
// (several players each on their own figure and accent pattern, locking into one groove) and modern string, brass and
// hybrid libraries (sul ponticello pulses, col legno, braams and swells, rhythmic chord cycles, minimal arpeggios,
// 3-against-4, pedal points). New ones at the end: a song remembers its ideas by number.
std::vector<Idea> withModern196(std::vector<Idea> v) {
    auto k = [] (const char* id) { const auto& c = percCatalog(); for (size_t i = 0; i < c.size(); ++i) if (std::strcmp(c[i].id, id) == 0) return (int) i; return -1; };
    auto O = [] (Layer l, int dbl) { l.dblOct = dbl; return l; };
    auto W = [&] (Layer l, std::initializer_list<const char*> ids) { for (auto* id : ids) { const int x = k(id); if (x >= 0) l.perc.push_back(x); } return l; };
    auto P = [&] (const char* n, const char* says, F f, Q q, std::initializer_list<const char*> ids, int lvl, std::vector<int> parts = {}, int var = 0) {
        Layer l = L(n, says, R::Rhythm, f, q, std::move(parts), lvl, 0, A::Auto, var);
        for (auto* id : ids) { const int x = k(id); if (x >= 0) l.perc.push_back(x); }
        return l;
    };
    auto M = [] (Idea i) { i.group = "Modern"; return i; };
    const char* MO = "Modern";
    const std::vector<Idea> mod = {
        // ================= rhythm: your chords, any tune on top
        M(I(MO, "Ponticello engine", "Violins in glassy sul ponticello sixteenths, violas answer in eighths, cellos and basses pulse low: the modern string motor.", {
            L("Glass", "Violins, sul ponticello sixteenths", R::Harmony, F::Ostinato, q16, {V1, V2}, 2, 0, A::SulPont, 4),
            L("Answer", "Violas, accented eighths", R::Harmony, F::Ostinato, q8, {Va}, 2, 0, A::Spiccato, 12),
            L("Pulse", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato)}, 0.6f, 0.75f)),
        M(I(MO, "Col legno clock", "Violins and violas tick col legno in sixteenths, the harp and piano mark the off-beats, the low strings hold.", {
            L("Tick", "Violins and violas, col legno", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 2, 0, A::ColLegno, 9),
            L("Off-beats", "Harp and piano on the &s", R::Harmony, F::Hits, q8, {Hp, Pn1}, 2, 0, A::Auto, 15),
            L("Low", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.5f, 0.7f)),
        M(I(MO, "Polyrhythm engine", "Violins in triplet eighths against violas and clarinets in straight sixteenths; cellos and basses on the beat: the groove that never sits still.", {
            L("Threes", "Violins, triplet eighths", R::Harmony, F::Ostinato, q8t, {V1, V2}, 2, 0, A::Spiccato, 3),
            L("Fours", "Violas and clarinets, sixteenths", R::Harmony, F::Ostinato, q16, {Va, Cl}, 2, 0, A::Staccato, 22),
            L("Beat", "Cellos and basses, quarters", R::Bass, F::Pulse, q4, {Vc, Cb}, 3, 0, A::Marcato)}, 0.65f, 0.85f)),
        M(I(MO, "Glass cells", "Piano and marimba repeat a small arpeggio cell, violins hold, the cellos rock: minimalist and hypnotic.", {
            W(L("Cell", "Piano and marimba, a repeating cell", R::Harmony, F::ArpPedal, q8, {Pn1}, 2), {"marimba"}),
            L("Hold", "Violins hold", R::Pad, F::Sustain, Au, {V1, V2}, 1),
            L("Rock", "Cellos rocking eighths", R::Harmony, F::Ostinato, q8, {Vc}, 2, 0, A::Staccato, 5),
            L("Bass", "Basses hold", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.45f, 0.7f)),
        M(I(MO, "Organ of the void", "Pianos and harp in slow climbing arpeggios, violas and cellos hold a deep chord, the basses and contrabass pedal: vast and patient.", {
            L("Climb", "Pianos, slow climbing arpeggios", R::Harmony, F::ArpUp, q8, {Pn1, Pn2}, 2),
            L("Harp", "Harp, up and down", R::Harmony, F::ArpUpDown, q8t, {Hp}, 1),
            L("Deep", "Violas and cellos hold", R::Pad, F::Swell, Au, {Va, Vc}, 2),
            W(L("Pedal", "Basses hold the root", R::Bass, F::Sustain, Au, {Cb}, 2), {"contrabassoon"})}, 0.4f, 0.55f)),
        M(I(MO, "Desert drive", "Cellos and basses in a driving long-short-short gallop, violas push the off-beats, horns swell, low toms on the strong beats.", {
            L("Gallop", "Cellos and basses, the gallop", R::Bass, F::Pulse, q16, {Vc, Cb}, 3, 0, A::Spiccato, 2),
            L("Push", "Violas, off-beat eighths", R::Harmony, F::Pulse, q8, {Va}, 2, 0, A::Staccato, 17),
            L("Swell", "Horns swell", R::Pad, F::Swell, Au, {Hn}, 2),
            L("Toms", "Toms on the strong beats", R::Rhythm, F::Hits, q8, {Tm}, 3, 0, A::Auto, 5)}, 0.75f, 0.8f)),
        M(I(MO, "Braam pulse", "Trombones, tuba and horns blast a braam on each chord; the low strings hammer eighths underneath; the bass drum hits with the brass.", {
            L("Braam", "Horns, trombones and tuba, a blast on each chord", R::Harmony, F::Hits, q2, {Hn, Tb, Tu}, 4, 0, A::Marcato),
            L("Hammer", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 4, 0, A::Marcato),
            L("Drum", "Bass drum with the brass", R::Rhythm, F::Hits, q2, {Bd}, 4)}, 0.95f, 0.6f)),
        M(I(MO, "Shepard climb", "Violins, violas and woodwinds climb in endless sixteenth scales, the low strings tick: a rising tension that never resolves.", {
            L("Climb", "Violins and violas, climbing thirds", R::Harmony, F::ArpThirds, q16, {V1, V2, Va}, 2, 0, A::Spiccato),
            L("Winds", "Flutes and clarinets, climbing fourths", R::Harmony, F::ArpFourths, q16, {Fl, Cl}, 1, 0, A::Staccato),
            L("Tick", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato)}, 0.7f, 0.9f)),
        M(I(MO, "Pizzicato machine", "Strings in interlocking pizzicato: violins in sixteenths, violas on the &s, cellos walk, the harp doubles the top.", {
            L("Sixteenths", "Violins, pizzicato sixteenths", R::Harmony, F::Ostinato, q16, {V1, V2}, 2, 0, A::Pizzicato, 16),
            L("Ands", "Violas on the &s", R::Harmony, F::Pulse, q8, {Va}, 2, 0, A::Pizzicato, 17),
            L("Walk", "Cellos and basses walk", R::Bass, F::PizzWalk, q4, {Vc, Cb}, 2, 0, A::Pizzicato),
            L("Harp", "Harp doubles the top", R::Harmony, F::ArpUp, q8, {Hp}, 1)}, 0.5f, 0.8f)),
        M(I(MO, "Neon arps", "Two pianos run sixteenth arpeggios a beat apart, violins hold high, the cellos and basses pulse in eighths: retro-modern synth energy, orchestral.", {
            L("Arp 1", "Piano 1, sixteenths up and down", R::Harmony, F::ArpUpDown, q16, {Pn1}, 2),
            L("Arp 2", "Piano 2, sixteenths down and up", R::Harmony, F::ArpDownUp, q16, {Pn2}, 2),
            L("High", "Violins hold, high", R::Pad, F::Sustain, Au, {V1, V2}, 1, 1),
            L("Pulse", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Staccato)}, 0.65f, 0.85f)),
        M(I(MO, "Heartbeat low", "Cellos, basses and the bass drum beat a slow double heartbeat; violas tremolo far away: suspense.", {
            L("Heart", "Cellos and basses, a double beat", R::Bass, F::Hits, q8, {Vc, Cb}, 2, 0, A::Marcato, 2),
            L("Drum", "Bass drum with them", R::Rhythm, F::Hits, q8, {Bd}, 2, 0, A::Auto, 2),
            L("Far", "Violas, soft tremolo", R::Pad, F::Tremolo, Au, {Va}, 1, 0, A::Tremolo)}, 0.35f, 0.35f)),
        M(I(MO, "Riser strings", "Violins and violas tremolo and swell up through each chord, the cellos and basses hold, the suspended cymbal rolls in: everything leans forward.", {
            L("Rise", "Violins and violas, tremolo swells", R::Pad, F::Swell, Au, {V1, V2, Va}, 2, 0, A::Tremolo),
            L("Hold", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2),
            P("Cymbal", "Suspended cymbal, a roll into the bar", F::Hits, q2, {"suscymbal"}, 2)}, 0.55f, 0.5f)),
        M(I(MO, "Brass ostinato", "Horns and trombones in a marcato eighth-note riff, the tuba and basses lock with them, timpani on one: modern brass muscle.", {
            L("Riff", "Horns and trombones, a marcato riff", R::Harmony, F::Ostinato, q8, {Hn, Tb}, 3, 0, A::Marcato, 6),
            L("Low", "Tuba, cellos and basses", R::Bass, F::Pulse, q8, {Tu, Vc, Cb}, 3, 0, A::Marcato, 9),
            L("Timpani", "Timpani on one", R::Rhythm, F::Hits, q2, {Ti}, 3)}, 0.85f, 0.75f)),
        M(I(MO, "Woodwind flurry", "Flutes, oboes and clarinets in swirling sixteenth triplets, bassoons in staccato eighths, the strings hold: light and fast.", {
            L("Flurry", "Flutes and clarinets, swirling", R::Harmony, F::Ostinato, q16t, {Fl, Cl}, 2, 0, A::Staccato, 4),
            L("Oboes", "Oboes, rocking sixteenths", R::Harmony, F::Ostinato, q16, {Ob}, 1, 0, A::Staccato, 5),
            L("Bassoons", "Bassoons, staccato eighths", R::Bass, F::Pulse, q8, {Bn}, 2, 0, A::Staccato),
            L("Strings", "Strings hold", R::Pad, F::Sustain, Au, {V2, Va, Vc}, 1)}, 0.55f, 0.85f)),
        M(I(MO, "Glass harp", "Harp and celesta in a falling arpeggio, glockenspiel on the top note, violins in harmonics: a music-box glow.", {
            L("Harp", "Harp, falling", R::Harmony, F::ArpDown, q8, {Hp}, 2),
            L("Celesta", "Celesta, in and out", R::Harmony, F::ArpInOut, q16, {Pn2}, 1),
            L("Bell", "Glockenspiel on the top", R::Colour, F::Line, Au, {Gl}, 1, 1),
            L("Air", "Violins in harmonics", R::Pad, F::Sustain, Au, {V1, V2}, 1, 1, A::Harmonics),
            L("Bass", "Cellos hold", R::Bass, F::Sustain, Au, {Vc}, 1)}, 0.3f, 0.6f)),
        M(I(MO, "Odd-time drive", "Strings and low brass in 3+3+2 accents, the snare fills the gaps, the bass drum on the groups: off-kilter and driving.", {
            L("Accents", "Violins and violas, 3+3+2", R::Harmony, F::Hits, q8, {V1, V2, Va}, 3, 0, A::Marcato, 5),
            L("Low", "Trombones, cellos and basses, 3+3+2", R::Bass, F::Hits, q8, {Tb, Vc, Cb}, 3, 0, A::Marcato, 5),
            L("Snare", "Snare, sixteenths", R::Rhythm, F::Ostinato, q16, {Sn}, 2, 0, A::Auto, 4),
            L("Kick", "Bass drum on the groups", R::Rhythm, F::Hits, q8, {Bd}, 3, 0, A::Auto, 5)}, 0.85f, 0.8f)),
        M(I(MO, "Frozen pulse", "Violins in con sordino eighths, violas and cellos in soft harmonics, the vibraphone rings: cold, still, beautiful.", {
            L("Pulse", "Violins, muted eighths", R::Harmony, F::Pulse, q8, {V1, V2}, 1, 0, A::Sordino),
            L("Ice", "Violas and cellos, harmonics", R::Pad, F::Sustain, Au, {Va, Vc}, 1, 0, A::Harmonics),
            W(L("Vibes", "Vibraphone, broken chords", R::Harmony, F::Broken, q4, {}, 1), {"vibraphone"}),
            L("Bass", "Basses hold", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.3f, 0.5f)),
        M(I(MO, "Rhythmic chord cycle", "The strings play your chords in a sixteenth gate pattern (on, on, off, on), horns hold, the bass pulses: a pumping, gated texture.", {
            L("Gate", "Violins and violas, gated sixteenths", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 2, 0, A::Spiccato, 13),
            L("Horns", "Horns hold", R::Pad, F::Sustain, Au, {Hn}, 2),
            L("Bass", "Cellos and basses, gated eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato, 5)}, 0.6f, 0.75f)),
        M(I(MO, "Taiko march", "Low strings and trombones stamp a march; toms, bass drum and the field drum roll underneath: martial and huge.", {
            L("Stamp", "Trombones, cellos and basses", R::Bass, F::March, Au, {Tb, Vc, Cb}, 4, 0, A::Marcato),
            L("Chords", "Horns hold", R::Pad, F::Sustain, Au, {Hn}, 3),
            L("Toms", "Toms, a pattern", R::Rhythm, F::Ostinato, q8, {Tm, Bd}, 4, 0, A::Auto, 3),
            P("Field drum", "Field drum, sixteenths", F::Ostinato, q16, {"fielddrum"}, 3)}, 0.95f, 0.8f)),
        M(I(MO, "Lullaby machine", "Celesta and harp in rocking eighths, flutes breathe, violas hold, the cellos walk softly: gentle and turning.", {
            L("Rock", "Celesta and harp, rocking", R::Harmony, F::Ostinato, q8, {Pn2, Hp}, 1, 0, A::Auto, 12),
            L("Breath", "Flutes swell", R::Pad, F::Swell, Au, {Fl}, 1),
            L("Hold", "Violas hold", R::Pad, F::Sustain, Au, {Va}, 1),
            L("Walk", "Cellos, soft eighths", R::Bass, F::Pulse, q4, {Vc}, 1)}, 0.25f, 0.55f)),
        M(I(MO, "Spiccato storm", "All the strings in fast spiccato: violins in rocking sixteenths, violas in triplets, cellos and basses in eighths, the timpani rolls in.", {
            L("Violins", "Violins, rocking sixteenths", R::Harmony, F::Ostinato, q16, {V1, V2}, 3, 0, A::Spiccato, 6),
            L("Violas", "Violas, triplets", R::Harmony, F::Ostinato, q8t, {Va}, 3, 0, A::Spiccato, 3),
            L("Low", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato),
            L("Timpani", "Timpani, a roll into the bar", R::Rhythm, F::Hits, q2, {Ti}, 3, 0, A::Roll)}, 0.85f, 0.95f)),
        M(I(MO, "Hybrid toms groove", "Pianos pound low eighths, violins and violas stab off the beat, toms and snare build a groove, the shakers keep time.", {
            L("Pound", "Pianos, low eighths", R::Bass, F::Pulse, q8, {Pn1, Pn2}, 3, -1),
            L("Stabs", "Violins and violas, off-beat stabs", R::Harmony, F::Hits, q8, {V1, V2, Va}, 3, 0, A::Staccato, 15),
            L("Groove", "Toms and snare", R::Rhythm, F::Ostinato, q16, {Tm, Sn}, 3, 0, A::Auto, 2),
            P("Shakers", "Shakers, sixteenths", F::Pulse, q16, {"shakers"}, 2)}, 0.8f, 0.85f)),
        M(I(MO, "Ancient ritual", "Bassoons and cellos in a low modal riff, frame drums and the darbuka-like toms in a 3+3+2, the harp plucks, the gong at the bar.", {
            LW("Riff", "Bassoons and cellos, a low riff", R::Bass, F::Ostinato, q8, {Bn, Vc, Cb}, 3, A::Staccato, 0, 21),
            L("Harp", "Harp, plucked eighths", R::Harmony, F::Pulse, q8, {Hp}, 2, 0, A::Auto, 5),
            L("Drums", "Toms, 3+3+2", R::Rhythm, F::Hits, q8, {Tm}, 3, 0, A::Auto, 5),
            P("Gong", "Gong on the bar", F::Hits, q2, {"gong"}, 2)}, 0.6f, 0.65f)),
        M(I(MO, "Stutter brass", "Horns and trumpets in repeated sixteenth stabs, trombones swell, the low strings pump: the modern action brass sound.", {
            L("Stutter", "Horns and trumpets, sixteenth stabs", R::Harmony, F::Pulse, q16, {Hn, Tp}, 3, 0, A::Staccato, 7),
            L("Swell", "Trombones swell", R::Pad, F::Swell, Au, {Tb}, 3),
            L("Pump", "Tuba, cellos and basses, eighths", R::Bass, F::Pulse, q8, {Tu, Vc, Cb}, 3, 0, A::Marcato)}, 0.85f, 0.85f)),
        M(I(MO, "Drift", "Violins and violas swell and fade slowly, the harp touches the chord on one, the low strings hold: ambient, floating.", {
            L("Drift", "Violins and violas, slow swells", R::Pad, F::Swell, Au, {V1, V2, Va}, 1, 0, A::SulTasto),
            L("Touch", "Harp on one", R::Harmony, F::Hits, q2, {Hp}, 1),
            L("Hold", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.2f, 0.35f)),
        M(I(MO, "Momentum", "Violins in pedal sixteenths, violas in rising eighths, horns punch on 1 and 2&, cellos and basses drive: a scene that keeps moving.", {
            L("Pedal", "Violins, pedal sixteenths", R::Harmony, F::Ostinato, q16, {V1, V2}, 3, 0, A::Spiccato, 22),
            L("Rise", "Violas, rising eighths", R::Harmony, F::Ostinato, q8, {Va}, 2, 0, A::Staccato, 12),
            L("Punch", "Horns on 1 and 2&", R::Harmony, F::Hits, q8, {Hn}, 3, 0, A::Marcato, 3),
            L("Drive", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato)}, 0.8f, 0.85f)),
        M(I(MO, "Bell tower", "Piano, harp and tubular bells ring your chord in slow quarter notes, the strings hold underneath: a solemn, ringing pulse.", {
            L("Ring", "Piano and harp, quarter notes", R::Harmony, F::Pulse, q4, {Pn1, Hp}, 2),
            P("Bells", "Tubular bells on one", F::Hits, q2, {"tubularbells"}, 2),
            L("Strings", "Violins, violas and cellos hold", R::Pad, F::Sustain, Au, {V1, V2, Va, Vc}, 2),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.5f, 0.55f)),
        M(I(MO, "Rubber band", "Cellos and basses in a bouncing octave-arch pattern, violins pluck off-beats, the bassoon doubles the bass: playful and quirky.", {
            L("Bounce", "Cellos and basses, octave arches", R::Bass, F::Ostinato, q8, {Vc, Cb}, 2, 0, A::Staccato, 19),
            L("Plucks", "Violins, off-beat pizzicato", R::Harmony, F::Pulse, q8, {V1, V2}, 2, 0, A::Pizzicato, 17),
            L("Bassoon", "Bassoon, the bass", R::Bass, F::Pulse, q4, {Bn}, 2, 0, A::Staccato)}, 0.45f, 0.65f)),
        M(I(MO, "Dark matter", "Low pianos and harp rumble a falling arpeggio, cellos and basses hold, trombones and tuba swell, the tam-tam washes: deep and ominous.", {
            L("Rumble", "Pianos, low falling arpeggio", R::Harmony, F::ArpDown, q16, {Pn1, Pn2}, 2, -1),
            L("Hold", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2),
            L("Swell", "Trombones and tuba swell", R::Pad, F::Swell, Au, {Tb, Tu}, 2),
            P("Tam-tam", "Tam-tam on the bar", F::Hits, q2, {"tamtam"}, 2)}, 0.45f, 0.5f)),
        M(I(MO, "Sixteen bars of fire", "Everyone on a 3+2+2+1 stab pattern, violins and violas, horns and trombones together, the snare in sixteenths, toms on the accents.", {
            L("Stabs", "Violins, violas, horns and trombones", R::Harmony, F::Hits, q8, {V1, V2, Va, Hn, Tb}, 4, 0, A::Marcato, 13),
            L("Low", "Tuba, cellos and basses", R::Bass, F::Hits, q8, {Tu, Vc, Cb}, 4, 0, A::Marcato, 13),
            L("Snare", "Snare, sixteenths", R::Rhythm, F::Ostinato, q16, {Sn}, 3, 0, A::Auto, 1),
            L("Toms", "Toms on the accents", R::Rhythm, F::Hits, q8, {Tm, Bd}, 4, 0, A::Auto, 13)}, 1.0f, 0.85f)),

        // ================= full ensemble: the tune and everything under it
        M(I(MO, "Rise of the titans", "Horns and trombones on the tune in octaves, violins hammer pedal sixteenths, the low brass and strings pound, the big drums hit every chord.", {
            O(L("Tune", "Horns and trombones in octaves", R::Melody, F::Line, Au, {Hn, Tb}, 4, 0, A::Marcato), -1),
            L("Hammer", "Violins and violas, pedal sixteenths", R::Harmony, F::Ostinato, q16, {V1, V2, Va}, 4, 0, A::Spiccato, 22),
            L("Pound", "Tuba, cellos and basses, eighths", R::Bass, F::Pulse, q8, {Tu, Vc, Cb}, 4, 0, A::Marcato),
            L("Drums", "Bass drum, toms and cymbals on the chords", R::Rhythm, F::Hits, q2, {Bd, Tm, Cy}, 4)}, 1.0f, 0.9f)),
        M(I(MO, "Solo cello elegy", "A solo-sounding cello sings the tune; violins hold a high, soft chord; the piano answers with single notes; the basses hold.", {
            L("Tune", "Cellos", R::Melody, F::Line, Au, {Vc}, 2, 0, A::Legato),
            L("High", "Violins hold, soft", R::Pad, F::Sustain, Au, {V1, V2}, 1, 1, A::SulTasto),
            L("Piano", "Piano, broken chords", R::Harmony, F::Broken, q4, {Pn1}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.25f, 0.4f)),
        M(I(MO, "Galactic voyage", "Horns and violins I sing the tune, pianos run arpeggios, violas and cellos in pedal eighths, low brass swell, timpani and cymbals mark the phrases.", {
            L("Tune", "Horns and violins I", R::Melody, F::Line, Au, {Hn, V1}, 3, 0, A::Legato),
            L("Arps", "Pianos, sixteenths up and down", R::Harmony, F::ArpUpDown, q16, {Pn1, Pn2}, 2),
            L("Motion", "Violins II and violas, pedal eighths", R::Harmony, F::Ostinato, q8, {V2, Va}, 2, 0, A::Spiccato, 22),
            L("Swell", "Trombones and tuba swell", R::Pad, F::Swell, Au, {Tb, Tu}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato),
            L("Marks", "Timpani and cymbals on the bar", R::Rhythm, F::Hits, q2, {Ti, Cy}, 3)}, 0.8f, 0.85f)),
        M(I(MO, "Lonely piano", "Piano alone with the tune and soft broken chords; a cello holds the bass; violins enter as a whisper.", {
            L("Tune", "Piano", R::Melody, F::Line, Au, {Pn1}, 2),
            L("Chords", "Piano 2, broken chords", R::Harmony, F::Broken, q8, {Pn2}, 1),
            L("Whisper", "Violins, soft sustain", R::Pad, F::Swell, Au, {V1, V2}, 1, 0, A::SulTasto),
            L("Bass", "Cellos hold", R::Bass, F::Sustain, Au, {Vc}, 1)}, 0.2f, 0.4f)),
        M(I(MO, "Battle hymn", "Trumpets and horns call the tune, the strings answer in rushing sixteenths, trombones and tuba march, the snare and bass drum drive.", {
            L("Tune", "Trumpets and horns", R::Melody, F::Line, Au, {Tp, Hn}, 4, 0, A::Marcato),
            L("Rush", "Violins and violas, rushing sixteenths", R::Harmony, F::Ostinato, q16, {V1, V2, Va}, 3, 0, A::Spiccato, 4),
            L("March", "Trombones, tuba, cellos and basses", R::Bass, F::March, Au, {Tb, Tu, Vc, Cb}, 4, 0, A::Marcato),
            L("Drums", "Snare and bass drum", R::Rhythm, F::March, q8, {Sn, Bd}, 3)}, 0.95f, 0.85f)),
        M(I(MO, "Aurora", "Flutes and violins in octaves float the tune, the harp and celesta ripple, horns and violas warm the middle, the cellos and basses hold.", {
            O(L("Tune", "Flutes and violins in octaves", R::Melody, F::Line, Au, {Fl, V1}, 2, 0, A::Legato), 1),
            L("Ripple", "Harp and celesta", R::Harmony, F::ArpUpDown, q16, {Hp, Pn2}, 1),
            L("Warm", "Horns and violas", R::Pad, F::Swell, Au, {Hn, Va}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.4f, 0.6f)),
        M(I(MO, "Cyber chase", "Violins I and the trumpet on a staccato tune, pianos in sixteenth arps, low strings gallop, toms and snare in a broken groove.", {
            L("Tune", "Violins I and trumpets", R::Melody, F::Line, Au, {V1, Tp}, 3, 0, A::Staccato),
            L("Arps", "Pianos, sixteenths", R::Harmony, F::ArpUpDown, q16, {Pn1, Pn2}, 2),
            L("Gallop", "Violas, cellos and basses, the gallop", R::Bass, F::Pulse, q16, {Va, Vc, Cb}, 3, 0, A::Spiccato, 2),
            L("Groove", "Toms and snare", R::Rhythm, F::Ostinato, q16, {Tm, Sn}, 3, 0, A::Auto, 3)}, 0.9f, 0.9f)),
        M(I(MO, "Ocean's breath", "Violas and cellos sing the tune together, violins swell like waves, the harp rolls, horns breathe, the basses hold.", {
            L("Tune", "Violas and cellos", R::Melody, F::Line, Au, {Va, Vc}, 2, 0, A::Legato),
            L("Waves", "Violins, swells", R::Pad, F::Swell, Au, {V1, V2}, 2),
            L("Harp", "Harp, rolling", R::Harmony, F::ArpUp, q16t, {Hp}, 1),
            L("Breath", "Horns swell", R::Pad, F::Swell, Au, {Hn}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.4f, 0.5f)),
        M(I(MO, "Rebel anthem", "Violins and horns in octaves on the tune, violas and clarinets in driving eighths, trombones punch, the low strings and timpani on the beat.", {
            O(L("Tune", "Violins and horns in octaves", R::Melody, F::Line, Au, {V1, Hn}, 4), -1),
            L("Drive", "Violins II, violas and clarinets, eighths", R::Harmony, F::Ostinato, q8, {V2, Va, Cl}, 3, 0, A::Staccato, 12),
            L("Punch", "Trombones, 3+3+2", R::Harmony, F::Hits, q8, {Tb}, 3, 0, A::Marcato, 5),
            L("Bass", "Tuba, cellos and basses", R::Bass, F::Pulse, q4, {Tu, Vc, Cb}, 3, 0, A::Marcato),
            L("Timpani", "Timpani on the beat", R::Rhythm, F::Pulse, q4, {Ti}, 3)}, 0.9f, 0.8f)),
        M(I(MO, "Haunted music box", "Celesta and glockenspiel on the tune, the harp in falling arpeggios, violins in high harmonics, the cellos and basses drone.", {
            L("Tune", "Celesta", R::Melody, F::Line, Au, {Pn2}, 1),
            L("Bells", "Glockenspiel doubles it", R::Colour, F::Line, Au, {Gl}, 1),
            L("Harp", "Harp, falling", R::Harmony, F::ArpDown, q8, {Hp}, 1),
            L("Ghost", "Violins, high harmonics", R::Pad, F::Sustain, Au, {V1, V2}, 1, 1, A::Harmonics),
            L("Drone", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.2f, 0.45f)),
        M(I(MO, "Desert kingdom", "An oboe sings an exotic tune over violas and cellos in a low riff, the harp plucks, the frame drums and toms keep a 3+3+2, the strings hold high.", {
            L("Tune", "Oboe", R::Melody, F::Line, Au, {Ob}, 3),
            LW("Riff", "Violas and cellos, a low riff", R::Harmony, F::Ostinato, q8, {Va, Vc}, 2, A::Staccato, 0, 21),
            L("Harp", "Harp, plucked eighths", R::Harmony, F::Pulse, q8, {Hp}, 1, 0, A::Auto, 5),
            L("High", "Violins hold", R::Pad, F::Sustain, Au, {V1, V2}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2),
            L("Drums", "Toms, 3+3+2", R::Rhythm, F::Hits, q8, {Tm}, 2, 0, A::Auto, 5)}, 0.55f, 0.65f)),
        M(I(MO, "Inner fire", "Violins I sing the tune with passion, violins II and violas in rocking sixteenths, horns swell, the cellos and basses pulse: an emotional build.", {
            L("Tune", "Violins I", R::Melody, F::Line, Au, {V1}, 3, 0, A::Legato),
            L("Rock", "Violins II and violas, rocking sixteenths", R::Harmony, F::Ostinato, q16, {V2, Va}, 2, 0, A::Spiccato, 5),
            L("Horns", "Horns swell", R::Pad, F::Swell, Au, {Hn}, 2),
            L("Pulse", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3)}, 0.7f, 0.75f)),
        M(I(MO, "Clockwork city", "A clarinet on a quirky staccato tune, strings in pizzicato cells, bassoons bounce, the woodblocks tick.", {
            L("Tune", "Clarinet, staccato", R::Melody, F::Line, Au, {Cl}, 2, 0, A::Staccato),
            L("Cells", "Violins and violas, pizzicato cells", R::Harmony, F::Ostinato, q8, {V1, V2, Va}, 2, 0, A::Pizzicato, 11),
            L("Bounce", "Bassoons and cellos", R::Bass, F::Ostinato, q8, {Bn, Vc}, 2, 0, A::Staccato, 19),
            P("Tick", "Woodblocks, eighths", F::Pulse, q8, {"woodblocks"}, 1)}, 0.5f, 0.7f)),
        M(I(MO, "Final stand", "The whole brass section on the tune, the strings in tremolo, the low strings and tuba pound eighths, the timpani and cymbals crash on the chords.", {
            L("Tune", "Horns, trumpets and trombones", R::Melody, F::Line, Au, {Hn, Tp, Tb}, 4, 0, A::Marcato),
            L("Tremolo", "Violins and violas, tremolo", R::Pad, F::Tremolo, Au, {V1, V2, Va}, 3, 0, A::Tremolo),
            L("Pound", "Tuba, cellos and basses", R::Bass, F::Pulse, q8, {Tu, Vc, Cb}, 4, 0, A::Marcato),
            L("Crash", "Timpani and cymbals", R::Rhythm, F::Hits, q2, {Ti, Cy}, 4)}, 1.0f, 0.8f)),
        M(I(MO, "First snow", "A flute on the tune, the piano in slow arpeggios, violins and violas hold muted, the vibraphone and harp glisten, cellos hold.", {
            L("Tune", "Flute", R::Melody, F::Line, Au, {Fl}, 2),
            L("Piano", "Piano, slow arpeggios", R::Harmony, F::ArpUp, q8, {Pn1}, 1),
            L("Muted", "Violins and violas, muted", R::Pad, F::Sustain, Au, {V1, V2, Va}, 1, 0, A::Sordino),
            W(L("Glisten", "Harp and vibraphone", R::Harmony, F::Broken, q4, {Hp}, 1), {"vibraphone"}),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 1)}, 0.25f, 0.5f)),
        M(I(MO, "Steel and thunder", "Trombones and cellos on a low, heavy tune; violins and violas in stuttering sixteenths; horns braam; the toms and bass drum hammer.", {
            L("Tune", "Trombones and cellos, low", R::Melody, F::Line, Au, {Tb, Vc}, 4, 0, A::Marcato),
            L("Stutter", "Violins and violas, sixteenths", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, 0, A::Spiccato, 7),
            L("Braam", "Horns on each chord", R::Pad, F::Hits, q2, {Hn}, 4, 0, A::Marcato),
            L("Bass", "Tuba and basses", R::Bass, F::Pulse, q8, {Tu, Cb}, 4, 0, A::Marcato),
            L("Drums", "Toms and bass drum", R::Rhythm, F::Ostinato, q8, {Tm, Bd}, 4, 0, A::Auto, 3)}, 1.0f, 0.85f)),
        M(I(MO, "Hope rising", "Horns sing the tune, the violins climb in arpeggios, violas and clarinets hold, the piano rings, the low strings and timpani swell into the phrases.", {
            L("Tune", "Horns", R::Melody, F::Line, Au, {Hn}, 3, 0, A::Legato),
            L("Climb", "Violins, climbing arpeggios", R::Harmony, F::ArpUp, q16, {V1, V2}, 2),
            L("Hold", "Violas and clarinets", R::Pad, F::Sustain, Au, {Va, Cl}, 2),
            L("Piano", "Piano, ringing chords", R::Harmony, F::Pulse, q4, {Pn1}, 1),
            L("Bass", "Cellos and basses swell", R::Bass, F::Swell, Au, {Vc, Cb}, 2),
            L("Timpani", "Timpani, a roll into the bar", R::Rhythm, F::Hits, q2, {Ti}, 2, 0, A::Roll)}, 0.65f, 0.7f)),
        M(I(MO, "Spy games", "A muted trumpet on a cool tune, pizzicato strings walk, the vibraphone comps off-beats, the snare plays brushes-like sixteenths.", {
            L("Tune", "Trumpet, muted", R::Melody, F::Line, Au, {Tp}, 2, 0, A::Sordino),
            L("Walk", "Cellos and basses walk", R::Bass, F::PizzWalk, q4, {Vc, Cb}, 2, 0, A::Pizzicato),
            W(L("Comp", "Vibraphone and violas, off-beats", R::Harmony, F::Hits, q8, {Va}, 1, 0, A::Pizzicato, 15), {"vibraphone"}),
            L("Snare", "Snare, soft sixteenths", R::Rhythm, F::Ostinato, q16, {Sn}, 1, 0, A::Auto, 2)}, 0.5f, 0.6f)),

        // ================= leads: the tune, on top of any rhythm
        M(I(MO, "Soaring unison", "Violins I, violas and horns sing the tune together in octaves: the big, wide modern lead.", {
            O(L("Tune", "Violins I, violas and horns in octaves", R::Melody, F::Line, Au, {V1, Va, Hn}, 3, 0, A::Legato), -1)}, 0.75f, 0.5f)),
        M(I(MO, "Solo violin and harp echo", "A violin sings the tune; the harp echoes it an octave up.", {
            L("Tune", "Violins I", R::Melody, F::Line, Au, {V1}, 2, 0, A::Legato),
            L("Echo", "Harp, an octave up", R::Colour, F::Line, Au, {Hp}, 1, 1)}, 0.35f, 0.4f)),
        M(I(MO, "Brass call", "Trumpets on the tune, horns a third under: a bold, heroic call.", {
            L("Tune", "Trumpets", R::Melody, F::Line, Au, {Tp}, 4, 0, A::Marcato),
            SV("Under", "Horns, a second voice", {Hn}, 2, 3)}, 0.85f, 0.5f)),
        M(I(MO, "Flute and clarinet duet", "The flute on the tune, the clarinet a sixth under: light and lyrical.", {
            L("Tune", "Flute", R::Melody, F::Line, Au, {Fl}, 2),
            SV("Under", "Clarinet, a second voice", {Cl}, 3, 2)}, 0.4f, 0.45f)),
        M(I(MO, "Dark low lead", "Cellos and trombones on the tune, low and heavy, the bassoons doubling.", {
            L("Tune", "Cellos and trombones", R::Melody, F::Line, Au, {Vc, Tb}, 3, 0, A::Marcato),
            L("Double", "Bassoons double it", R::Colour, F::Line, Au, {Bn}, 2)}, 0.7f, 0.45f)),
        M(I(MO, "Celestial lead", "The celesta and glockenspiel ring the tune, flutes an octave under.", {
            L("Tune", "Celesta and glockenspiel", R::Melody, F::Line, Au, {Pn2, Gl}, 1),
            L("Under", "Flutes, an octave under", R::Colour, F::Line, Au, {Fl}, 1, -1)}, 0.3f, 0.4f)),
        M(I(MO, "Hero horns", "All the horns on the tune, the trombones answering in the gaps.", {
            L("Tune", "Horns", R::Melody, F::Line, Au, {Hn}, 4, 0, A::Legato),
            L("Answer", "Trombones answer", R::Counter, F::Line, Au, {Tb}, 3)}, 0.8f, 0.5f)),
        M(I(MO, "Piano and strings lead", "The piano plays the tune, the violins double it softly an octave up.", {
            L("Tune", "Piano", R::Melody, F::Line, Au, {Pn1}, 2),
            L("Double", "Violins, an octave up", R::Colour, F::Line, Au, {V1}, 1, 1)}, 0.35f, 0.4f)),
        M(I(MO, "Exotic oboe", "The oboe on the tune, the flute a fourth above it, the harp doubling the notes.", {
            L("Tune", "Oboe", R::Melody, F::Line, Au, {Ob}, 2),
            SV("Above", "Flute, a second voice", {Fl}, 4, 2),
            L("Harp", "Harp doubles it", R::Colour, F::Line, Au, {Hp}, 1)}, 0.45f, 0.45f)),
        M(I(MO, "Full strings lead", "Violins I and II in octaves on the tune, violas a third under: lush.", {
            O(L("Tune", "Violins I and II in octaves", R::Melody, F::Line, Au, {V1, V2}, 3, 0, A::Legato), -1),
            SV("Under", "Violas, a second voice", {Va}, 2, 2)}, 0.6f, 0.5f)),

        // ================= percussion: on top of any idea
        M(I(MO, "Epic drum ensemble", "Toms and the bass drum in a big pattern, the field drum in sixteenths, cymbals on the bar: the trailer drums.", {
            L("Toms", "Toms and bass drum, a pattern", R::Rhythm, F::Ostinato, q8, {Tm, Bd}, 4, 0, A::Auto, 3),
            P("Field drum", "Field drum, sixteenths", F::Ostinato, q16, {"fielddrum"}, 3),
            L("Cymbals", "Cymbals on the bar", R::Rhythm, F::Hits, q2, {Cy}, 3)}, 0.95f, 0.8f)),
        M(I(MO, "Ticking tension", "Rim-like woodblock sixteenths, the bass drum on one, a sizzle cymbal swell every bar: modern suspense percussion.", {
            P("Tick", "Woodblocks, sixteenths", F::Pulse, q16, {"woodblocks"}, 1),
            L("Kick", "Bass drum on one", R::Rhythm, F::Hits, q2, {Bd}, 2),
            P("Sizzle", "Sizzle cymbal on the bar", F::Hits, q2, {"sizzle"}, 1)}, 0.45f, 0.6f)),
        M(I(MO, "Hybrid groove kit", "Toms and snare in a broken sixteenth groove, the bass drum on the 3+3+2, shakers and tambourine on top.", {
            L("Groove", "Toms and snare", R::Rhythm, F::Ostinato, q16, {Tm, Sn}, 3, 0, A::Auto, 2),
            L("Kick", "Bass drum, 3+3+2", R::Rhythm, F::Hits, q8, {Bd}, 3, 0, A::Auto, 5),
            P("Top", "Shakers and tambourine", F::Pulse, q16, {"shakers", "tambourine"}, 2)}, 0.8f, 0.85f)),
        M(I(MO, "Timpani thunder", "The timpani roll and hit on the root of every chord, the bass drum with them, the tam-tam at the phrase.", {
            L("Timpani", "Timpani, hits and rolls", R::Rhythm, F::Hits, q8, {Ti}, 4, 0, A::Auto, 4),
            L("Drum", "Bass drum with them", R::Rhythm, F::Hits, q8, {Bd}, 3, 0, A::Auto, 4),
            P("Tam-tam", "Tam-tam on the bar", F::Hits, q2, {"tamtam"}, 2)}, 0.85f, 0.55f)),
        M(I(MO, "Anvil forge", "The anvil strikes on two and four, toms roll underneath, the bass drum on the beat: industrial and hard.", {
            P("Anvil", "Anvil on 2 and 4", F::Hits, q8, {"anvil"}, 3, {}, 2),
            L("Toms", "Toms, sixteenths", R::Rhythm, F::Ostinato, q16, {Tm}, 3, 0, A::Auto, 4),
            L("Kick", "Bass drum on the beat", R::Rhythm, F::Pulse, q4, {Bd}, 3)}, 0.85f, 0.75f)),
        M(I(MO, "Ritual hands", "Frame-drum toms in 3+3+2, shakers and the cabasa in sixteenths, finger cymbals on the bar.", {
            L("Drums", "Toms, 3+3+2", R::Rhythm, F::Hits, q8, {Tm}, 2, 0, A::Auto, 5),
            P("Shakers", "Shakers and cabasa", F::Pulse, q16, {"shakers", "cabasa"}, 1),
            P("Bells", "Finger cymbals on the bar", F::Hits, q2, {"fingercymbals"}, 1)}, 0.55f, 0.7f)),
    };
    v.insert(v.end(), mod.begin(), mod.end());
    return v;
}

// ---------------------------------------------------------------- 1.16: 300 more full ensembles
// A tune, an accompaniment, a bass and (often) a colour or the percussion, chosen to suit each style, so every
// style has many more complete orchestrations. Appended at the end: the numbers saved in your songs stay the same.
namespace {
struct Blk { const char* word; const char* says; Layer layer; float energy; };
Blk Mel(const char* w, const char* s, std::vector<int> p, int lvl = 3, A a = A::Legato, float e = 0.0f) { return {w, s, L("Tune", s, R::Melody, F::Line, Au, std::move(p), lvl, 0, a), e}; }
Blk Acc(const char* w, const char* s, R r, F f, Q q, std::vector<int> p, int lvl = 2, A a = A::Auto, float e = 0.0f, int oct = 0) { return {w, s, L("Accompaniment", s, r, f, q, std::move(p), lvl, oct, a), e}; }
Blk Bas(const char* w, const char* s, F f, Q q, std::vector<int> p, int lvl = 2, A a = A::Auto, float e = 0.0f) { return {w, s, L("Bass", s, R::Bass, f, q, std::move(p), lvl, 0, a), e}; }
Blk Ext(const char* w, const char* s, R r, F f, Q q, std::vector<int> p, int lvl = 2, A a = A::Auto, float e = 0.0f, int dbl = 0) { Layer l = L("Colour", s, r, f, q, std::move(p), lvl, 0, a); l.dblOct = dbl; return {w, s, l, e}; }
}
std::vector<Idea> withEnsembles116(std::vector<Idea> v) {
    auto has = [&] (const std::string& n) { for (auto& x : v) if (x.name == n) return true; return false; };
    // the building blocks
    const Blk mV1 = Mel("Violins", "violins I sing the tune", {V1}), mVV = Mel("Violins in unison", "all the violins sing the tune together", {V1, V2}),
              mHn = Mel("Horns", "the horns carry the tune", {Hn}), mHV = Mel("Horns and violins", "horns and violins I share the tune", {Hn, V1}, 3, A::Legato, 0.1f),
              mTp = Mel("Trumpet", "the trumpets take the tune", {Tp}, 3, A::Auto, 0.15f), mFV = Mel("Flute and violins", "flute and violins I sing it, an octave apart", {Fl, V1}),
              mOb = Mel("Oboe", "the oboe sings the tune", {Ob}, 2), mCl = Mel("Clarinet", "the clarinet sings the tune", {Cl}, 2),
              mVc = Mel("Cellos", "the cellos sing the tune", {Vc}), mVaC = Mel("Violas and clarinet", "violas and clarinet share the tune", {Va, Cl}, 2),
              mPn = Mel("Piano", "the piano plays the tune", {Pn1}, 2, A::Auto), mCh = Mel("Choir", "the choir sings the tune", {Fr2}, 3),
              mFl = Mel("Flute", "the flute sings the tune", {Fl}, 2), mTb = Mel("Trombones", "the trombones intone the tune", {Tb}, 3, A::Auto, 0.1f),
              mHVc = Mel("Horns and cellos", "horns and cellos share the tune", {Hn, Vc}), mBrass = Mel("Brass in unison", "horns and trumpets in unison", {Hn, Tp}, 4, A::Marcato, 0.2f),
              mOV = Mel("Oboe and violins", "the oboe and violins I share the tune", {Ob, V1}, 2), mGl = Mel("Glockenspiel and flute", "glockenspiel and flute ring out the tune", {Gl, Fl}, 2, A::Auto),
              mHp = Mel("Harp", "the harp plucks the tune", {Hp}, 2, A::Auto), mCe = Mel("Celesta", "the celesta chimes the tune", {Fr1}, 2, A::Auto);
    const Blk aHeld = Acc("held strings", "violins II and violas hold the chords", R::Pad, F::Sustain, Au, {V2, Va}, 2),
              aSpic = Acc("spiccato ostinato", "violins II and violas drive spiccato eighths", R::Harmony, F::Ostinato, q8, {V2, Va}, 3, A::Spiccato, 0.2f),
              aHarp = Acc("rippling harp", "the harp ripples up and down", R::Harmony, F::ArpUpDown, q16, {Hp}, 2),
              aPizz = Acc("pizzicato", "violins II and violas pluck the chords", R::Harmony, F::Pulse, q8, {V2, Va}, 2, A::Pizzicato, 0.05f),
              aTrem = Acc("tremolo strings", "violins II and violas shimmer in tremolo", R::Pad, F::Tremolo, Au, {V2, Va}, 1, A::Tremolo),
              aChor = Acc("brass chorale", "trombones hold a chorale", R::Pad, F::Sustain, Au, {Tb}, 2),
              aWArp = Acc("woodwind arpeggios", "clarinets and bassoons roll arpeggios", R::Harmony, F::ArpUp, q16, {Cl, Bn}, 2, A::Auto, 0.1f),
              aPno = Acc("piano broken chords", "the second piano breaks the chords", R::Harmony, F::Broken, q8, {Pn2}, 2),
              aSwell = Acc("swelling strings", "violins II and violas swell into each chord", R::Pad, F::Swell, Au, {V2, Va}, 2),
              aPulse = Acc("pulsing strings", "violins II and violas pulse in eighths", R::Harmony, F::Pulse, q8, {V2, Va}, 2, A::Staccato, 0.15f),
              aAlb = Acc("Alberti strings", "violins II and violas play Alberti sixteenths", R::Harmony, F::Alberti, q16, {V2, Va}, 2, A::Staccato, 0.1f),
              aWaltz = Acc("waltz", "violins II and violas on two and three", R::Harmony, F::Waltz, Au, {V2, Va}, 2),
              aCel = Acc("celesta arpeggios", "the celesta twinkles in arpeggios", R::Harmony, F::ArpUp, q8, {Fr1}, 1),
              aTrip = Acc("triplet strings", "violins II and violas roll in triplets", R::Harmony, F::Ostinato, q8t, {V2, Va}, 2, A::Spiccato, 0.15f),
              aStab = Acc("brass stabs", "trombones and trumpets stab the off-beats", R::Rhythm, F::Hits, q8, {Tb, Tp}, 3, A::Marcato, 0.25f),
              aWinds = Acc("held woodwinds", "clarinets and bassoons hold the chords", R::Pad, F::Sustain, Au, {Cl, Bn}, 2),
              aPnoArp = Acc("piano arpeggios", "the second piano rolls arpeggios", R::Harmony, F::ArpUpDown, q16, {Pn2}, 2),
              a16 = Acc("racing sixteenths", "violins II and violas race in sixteenths", R::Harmony, F::Ostinato, q16, {V2, Va}, 3, A::Spiccato, 0.3f),
              aHorn = Acc("horn pads", "the horns swell under the chords", R::Pad, F::Swell, Au, {Hn}, 2),
              aGuitarlike = Acc("plucked harp chords", "the harp strums the chords", R::Harmony, F::Pulse, q8, {Hp}, 2);
    const Blk bLong = Bas("long bass", "cellos and basses hold the bass", F::Sustain, Au, {Vc, Cb}),
              bPulse = Bas("pulsing bass", "cellos and basses pulse in eighths", F::Pulse, q8, {Vc, Cb}, 3, A::Spiccato, 0.15f),
              bMarch = Bas("march bass", "cellos, basses and tuba march: root on 1, fifth on 3", F::March, Au, {Vc, Cb, Tu}, 3, A::Auto, 0.1f),
              bWalk = Bas("walking pizzicato", "the basses walk in pizzicato", F::PizzWalk, Au, {Cb}, 2, A::Pizzicato),
              bSwell = Bas("swelling bass", "basses and tuba swell", F::Swell, Au, {Cb, Tu}, 2),
              bBsn = Bas("bassoon bass", "bassoons and basses hold the bass", F::Sustain, Au, {Bn, Cb}, 2),
              bWaltz = Bas("waltz bass", "cellos and basses on one", F::Waltz, Au, {Vc, Cb}, 2),
              b16 = Bas("driving bass", "cellos and basses drive sixteenths", F::Ostinato, q16, {Vc, Cb}, 3, A::Spiccato, 0.3f);
    const Blk eNone = {"", "", Layer {}, 0.0f},
              eTimp = Ext("timpani", "the timpani hit the downbeats", R::Rhythm, F::Hits, Au, {Ti}, 3, A::Auto, 0.1f),
              eDrums = Ext("drums", "bass drum and toms keep a groove", R::Rhythm, F::Ostinato, q16, {Bd, Tm}, 3, A::Auto, 0.25f),
              eSnare = Ext("snare march", "the snare marches", R::Rhythm, F::Pulse, q16, {Sn}, 2, A::Auto, 0.15f),
              eGlock = Ext("glockenspiel", "the glockenspiel doubles the top an octave up", R::Colour, F::Line, Au, {Gl}, 1, A::Auto, 0.0f, 1),
              eChoir = Ext("choir", "the choir swells on ah", R::Pad, F::Swell, Au, {Fr2}, 2),
              eHorns = Ext("horn swells", "the horns swell into the chords", R::Pad, F::Swell, Au, {Hn}, 2),
              eCym = Ext("cymbal swells", "cymbals swell into the phrases", R::Rhythm, F::Swell, Au, {Cy}, 2, A::Auto, 0.05f),
              eToms = Ext("toms", "the toms drive sixteenths", R::Rhythm, F::Ostinato, q16, {Tm}, 3, A::Auto, 0.3f),
              eHarp = Ext("harp", "the harp rolls arpeggios", R::Harmony, F::ArpUp, q8, {Hp}, 1),
              eCel = Ext("celesta", "the celesta sparkles an octave up", R::Colour, F::Line, Au, {Fr1}, 1, A::Auto, 0.0f, 1),
              eFlute = Ext("flute descant", "the flute adds a descant", R::Counter, F::Line, Au, {Fl}, 1),
              eBigDrums = Ext("big drums", "bass drum, toms and cymbals hit hard", R::Rhythm, F::Hits, q8, {Bd, Tm, Cy}, 4, A::Auto, 0.35f);
    struct Style { const char* family; std::vector<const Blk*> mel, acc, bass, ext; float base; };
    const std::vector<Style> styles = {
        {"Film", {&mHV, &mHn, &mVV, &mVc, &mFV, &mBrass, &mOb}, {&aSpic, &aHarp, &aTrem, &aSwell, &aTrip, &aHeld}, {&bLong, &bPulse, &bSwell}, {&eTimp, &eNone, &eChoir, &eGlock, &eCym}, 0.55f},
        {"Fantasy", {&mFV, &mHn, &mCl, &mGl, &mOb, &mCh, &mCe}, {&aHarp, &aCel, &aTrem, &aWArp, &aSwell, &aPizz}, {&bLong, &bSwell, &bBsn}, {&eGlock, &eNone, &eChoir, &eHarp, &eCel}, 0.45f},
        {"Action", {&mBrass, &mHV, &mTp, &mTb, &mVV, &mHVc}, {&a16, &aSpic, &aStab, &aTrip, &aPulse}, {&b16, &bPulse, &bMarch}, {&eDrums, &eToms, &eBigDrums, &eTimp, &eSnare}, 0.8f},
        {"Romantic", {&mVV, &mVc, &mHVc, &mOV, &mCl, &mPn}, {&aHeld, &aHarp, &aPnoArp, &aSwell, &aTrip, &aWinds}, {&bLong, &bBsn, &bSwell}, {&eNone, &eHorns, &eHarp, &eFlute}, 0.45f},
        {"Ballad", {&mPn, &mVc, &mOb, &mV1, &mCl, &mHn}, {&aPno, &aHeld, &aHarp, &aSwell, &aPnoArp, &aWinds}, {&bLong, &bBsn}, {&eNone, &eHorns, &eFlute, &eCel}, 0.35f},
        {"Classical", {&mV1, &mOb, &mFl, &mOV, &mCl, &mHn}, {&aAlb, &aPizz, &aHeld, &aWinds, &aPulse, &aWaltz}, {&bLong, &bWalk, &bBsn, &bMarch}, {&eNone, &eTimp, &eHorns, &eFlute}, 0.5f},
        {"Chamber", {&mV1, &mOb, &mCl, &mVc, &mFl, &mVaC}, {&aPizz, &aHeld, &aWinds, &aAlb, &aHarp, &aPno}, {&bWalk, &bLong, &bBsn}, {&eNone, &eFlute, &eHarp}, 0.35f},
        {"Folk", {&mFl, &mV1, &mCl, &mOb, &mFV, &mHp}, {&aGuitarlike, &aPizz, &aWaltz, &aHeld, &aWArp, &aTrip}, {&bWalk, &bLong, &bWaltz}, {&eNone, &eSnare, &eFlute, &eGlock}, 0.5f},
        {"Horror", {&mVc, &mCl, &mTb, &mCh, &mCe, &mVaC}, {&aTrem, &aSwell, &aPizz, &aHeld, &aWArp, &aChor}, {&bSwell, &bLong, &bPulse}, {&eCym, &eNone, &eToms, &eChoir, &eTimp}, 0.45f},
        {"Trailer", {&mBrass, &mHV, &mTb, &mCh, &mVV, &mHVc}, {&a16, &aSpic, &aSwell, &aStab, &aTrip}, {&b16, &bPulse, &bSwell}, {&eBigDrums, &eDrums, &eChoir, &eTimp, &eToms}, 0.85f},
        {"Hybrid", {&mVc, &mHn, &mPn, &mVV, &mTb, &mCh}, {&a16, &aPnoArp, &aPulse, &aTrem, &aSwell}, {&b16, &bPulse, &bLong}, {&eDrums, &eToms, &eCym, &eNone}, 0.7f},
        {"Minimal", {&mPn, &mV1, &mCl, &mVc, &mCe}, {&aPnoArp, &aPulse, &aTrip, &aHeld, &aCel, &aWArp}, {&bLong, &bPulse}, {&eNone, &eGlock, &eCel}, 0.4f},
        {"Ambient", {&mFl, &mCl, &mCh, &mVc, &mCe, &mHn}, {&aTrem, &aHeld, &aSwell, &aCel, &aHarp}, {&bLong, &bSwell}, {&eNone, &eGlock, &eChoir, &eCym}, 0.25f},
        {"Latin", {&mTp, &mFl, &mV1, &mCl, &mPn}, {&aGuitarlike, &aPizz, &aPulse, &aPno, &aStab}, {&bWalk, &bPulse, &bLong}, {&eDrums, &eSnare, &eNone}, 0.6f},
        {"Jazz", {&mCl, &mTp, &mPn, &mTb, &mVV}, {&aPno, &aHeld, &aStab, &aWinds, &aPizz}, {&bWalk, &bLong}, {&eSnare, &eNone, &eDrums}, 0.5f},
    };
    auto cap = [] (std::string t) { if (!t.empty()) t[0] = (char) std::toupper((unsigned char) t[0]); return t; };
    int made = 0;
    for (size_t si = 0; si < styles.size(); ++si) {
        const auto& st = styles[si];
        int here = 0;
        const int want = 20;
        // walk the combinations with a stride, so each style gets a varied set
        const size_t M = st.mel.size(), Ac = st.acc.size(), B = st.bass.size(), E = st.ext.size(), total = M * Ac * B * E;
        for (size_t k = 0, tries = 0; here < want && tries < total * 2; ++tries, k = (k + 7919) % std::max<size_t>(1, total)) {
            const size_t mi = k % M, ai = (k / M) % Ac, bi = (k / (M * Ac)) % B, ei = (k / (M * Ac * B)) % E;
            const Blk& m = *st.mel[mi]; const Blk& a = *st.acc[ai]; const Blk& b = *st.bass[bi]; const Blk& e = *st.ext[ei];
            std::vector<Layer> ls; std::vector<int> used;
            auto take = [&] (Layer l) {   // no instrument in two layers
                std::vector<int> keep; for (int q : l.parts) if (std::find(used.begin(), used.end(), q) == used.end()) keep.push_back(q);
                if (keep.empty()) return false;
                l.parts = keep; used.insert(used.end(), keep.begin(), keep.end()); ls.push_back(l); return true;
            };
            if (!take(m.layer) || !take(a.layer) || !take(b.layer)) continue;
            if (e.word[0] && !take(e.layer)) continue;
            std::string name = std::string(m.word) + " over " + a.word + (e.word[0] ? std::string(", ") + e.word : std::string());
            if (has(name)) continue;
            std::string says = cap(m.says) + "; " + a.says + "; " + b.says + (e.word[0] ? std::string("; ") + e.says : std::string()) + ".";
            const float energy = std::clamp(st.base + m.energy + a.energy + b.energy + e.energy - 0.15f, 0.1f, 0.98f);
            const float density = std::clamp(0.35f + 0.08f * (float) ls.size() + a.energy, 0.2f, 0.95f);
            v.push_back(I(st.family, name.c_str(), says.c_str(), ls, energy, density));
            ++here; ++made;
        }
    }
    (void) made;
    return v;
}

// ---------------------------------------------------------------- 1.67: you hold a chord, the orchestra moves through the key
// (Scale wave, Turns, Falling thirds, Sighs: on the key's scale, your chord's notes in it). Each says what it scores.
std::vector<Idea> withMoving167(std::vector<Idea> v) {
    auto M = [] (Idea i, std::vector<std::string> uses, int intensity) { i.group = "Moving in the key"; i.uses = std::move(uses); i.intensity = intensity; return i; };
    const char* MK = "Moving";
    const std::vector<Idea> add = {
        M(I(MK, "Tides of the key", "Violins rise and fall through the scale in sixteenths, violas turn round the chord, cellos and basses hold: hold one chord and the whole string section breathes in the key.", {
            L("Wave", "Violins, up and down the scale", R::Harmony, F::ScaleWave, q16, {V1, V2}, 2, 0, A::Legato),
            L("Turns", "Violas turning round the chord", R::Harmony, F::Turns, q8, {Va}, 2),
            L("Bass", "Cellos and basses hold the root", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.55f, 0.7f), {"Underscore", "Drama", "Documentary"}, 3),
        M(I(MK, "Falling light", "Harp and celesta fall in thirds through the key, flutes sigh above, the strings hold softly: wonder from a single chord.", {
            L("Cascade", "Harp, falling thirds", R::Harmony, F::Cascade, q16, {Hp}, 2),
            L("Celesta", "Celesta, falling thirds an octave up", R::Harmony, F::Cascade, q8, {Pn2}, 1, 1),
            L("Sighs", "Flutes, suspensions that resolve", R::Harmony, F::Sighs, q4, {Fl}, 1),
            L("Bed", "Violins and violas hold", R::Pad, F::Sustain, Au, {V1, V2, Va}, 1, 0, A::Flautando),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.35f, 0.6f), {"Fantasy", "Underscore", "Documentary"}, 2),
        M(I(MK, "Longing", "Violins sigh 4-3 and 6-5 over a held chord, the violas move in turns, cellos sing the low line: tender, aching, no tune needed.", {
            L("Sighs", "Violins I, suspensions resolving", R::Harmony, F::Sighs, q4, {V1}, 2, 0, A::Legato),
            L("Inner", "Violins II and violas turning", R::Harmony, F::Turns, q8, {V2, Va}, 1, 0, A::Legato),
            L("Bass", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.4f, 0.55f), {"Drama", "Romance", "Underscore"}, 2),
        M(I(MK, "Rising current", "Violins and violas surge up and down the scale in sixteenths, horns swell, cellos and basses pulse: momentum from one held chord.", {
            L("Surge", "Violins and violas, the scale in sixteenths", R::Harmony, F::ScaleWave, q16, {V1, V2, Va}, 3, 0, A::Spiccato),
            L("Horns", "Horns swell on the chord", R::Pad, F::Swell, Au, {Hn}, 3),
            L("Pulse", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato)}, 0.75f, 0.85f), {"Action", "Adventure"}, 4),
        M(I(MK, "Clockwork wonder", "Clarinets turn round the chord, flutes fall in thirds, pizzicato strings tick, the glockenspiel sparkles: a toyshop that moves by itself.", {
            L("Turns", "Clarinets turning", R::Harmony, F::Turns, q16, {Cl}, 2, 0, A::Staccato),
            L("Falls", "Flutes, falling thirds", R::Harmony, F::Cascade, q8, {Fl}, 2, 0, A::Staccato),
            L("Pizz", "Violins and violas pizzicato", R::Harmony, F::Pulse, q8, {V1, V2, Va}, 2, 0, A::Pizzicato),
            L("Bells", "Glockenspiel on the top", R::Harmony, F::ScaleWave, q8, {Gl}, 1),
            L("Bass", "Cellos and basses pizzicato", R::Bass, F::Pulse, q4, {Vc, Cb}, 2, 0, A::Pizzicato)}, 0.5f, 0.75f), {"Comedy", "Fantasy"}, 3),
        M(I(MK, "Shadow waltz", "Violas and cellos turn darkly round the chord, the violins sigh high and thin, the basses tread: suspense that never settles.", {
            L("Turns", "Violas and cellos, turning low", R::Harmony, F::Turns, q8, {Va, Vc}, 2, 0, A::Legato),
            L("Sighs", "Violins, high suspensions", R::Harmony, F::Sighs, q4, {V1, V2}, 1, 1, A::SulTasto),
            L("Bass", "Basses on the root", R::Bass, F::Pulse, q4, {Cb}, 2, 0, A::Pizzicato)}, 0.4f, 0.5f), {"Suspense", "Horror", "Underscore"}, 2),
        M(I(MK, "Heroes rising", "Trumpets and horns climb the scale in waves, the strings drive sixteenths in thirds, low brass and timpani hold the ground: epic from one chord.", {
            L("Brass", "Horns and trumpets, the scale in eighths", R::Harmony, F::ScaleWave, q8, {Hn, Tp}, 4, 0, A::Marcato),
            L("Strings", "Violins and violas, broken thirds", R::Harmony, F::ArpThirds, q16, {V1, V2, Va}, 3, 0, A::Spiccato),
            L("Low brass", "Trombones and tuba hold", R::Pad, F::Sustain, Au, {Tb, Tu}, 4),
            L("Bass", "Cellos and basses drive eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 4, 0, A::Spiccato),
            L("Timpani", "Timpani on the downbeats", R::Rhythm, F::Hits, Au, {Ti}, 4)}, 0.92f, 0.9f), {"Trailer", "Adventure", "Action"}, 5),
        M(I(MK, "Morning fields", "Oboe and clarinet sigh over the chord, the flutes wave up and down, violas and cellos hold: pastoral, open, unhurried.", {
            L("Oboe", "Oboe, sighs", R::Harmony, F::Sighs, q4, {Ob}, 2),
            L("Clarinet", "Clarinet, turning", R::Harmony, F::Turns, q8, {Cl}, 1),
            L("Flutes", "Flutes, a slow wave", R::Harmony, F::ScaleWave, q8, {Fl}, 1),
            L("Strings", "Violas and cellos hold", R::Pad, F::Sustain, Au, {Va, Vc}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.3f, 0.6f), {"Documentary", "Period", "Drama"}, 2),
        M(I(MK, "Data stream", "Synth slot and piano fall in thirds in sixteenths, violins tick col legno, cellos and basses pulse: cool, modern, precise.", {
            L("Stream", "Synth slot, falling thirds", R::Harmony, F::Cascade, q16, {Fr1}, 2),
            L("Piano", "Piano, the scale in waves", R::Harmony, F::ScaleWave, q8, {Pn1}, 2),
            L("Tick", "Violins, col legno", R::Harmony, F::Pulse, q16, {V1, V2}, 1, 0, A::ColLegno),
            L("Pulse", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 2, 0, A::Staccato)}, 0.55f, 0.8f), {"Sci-fi", "Underscore", "Documentary"}, 3),
        M(I(MK, "Whispering halls", "Violins in harmonics turn slowly round the chord, the harp sighs, violas hold sul tasto: a vast, hushed space.", {
            L("Harmonics", "Violins, harmonics turning", R::Harmony, F::Turns, q4, {V1, V2}, 1, 1, A::Harmonics),
            L("Harp", "Harp, sighs", R::Harmony, F::Sighs, q8, {Hp}, 1),
            L("Hold", "Violas sul tasto", R::Pad, F::Sustain, Au, {Va}, 1, 0, A::SulTasto),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.2f, 0.45f), {"Underscore", "Suspense", "Fantasy"}, 1),
        M(I(MK, "Courtly turns", "Violins turn in sixteenths like a harpsichord, the violas and cellos walk the scale, basses on the beat: baroque energy, your chords.", {
            L("Turns", "Violins, turns in sixteenths", R::Harmony, F::Turns, q16, {V1, V2}, 2, 0, A::Spiccato),
            L("Walk", "Violas and cellos, the scale", R::Harmony, F::ScaleWave, q8, {Va, Vc}, 2, 0, A::Portato),
            L("Bass", "Basses on the beat", R::Bass, F::Pulse, q4, {Cb}, 2, 0, A::Staccato)}, 0.55f, 0.75f), {"Period", "Comedy"}, 3),
        M(I(MK, "Cathedral cascade", "Horns and trombones sigh in suspensions, the violins fall in thirds, the cellos and basses hold a deep pedal: noble and wide.", {
            L("Brass", "Horns and trombones, suspensions", R::Harmony, F::Sighs, q2, {Hn, Tb}, 3),
            L("Falls", "Violins, falling thirds", R::Harmony, F::Cascade, q8, {V1, V2}, 2, 0, A::Legato),
            L("Pedal", "Cellos, basses and tuba hold", R::Bass, F::Sustain, Au, {Vc, Cb, Tu}, 3)}, 0.65f, 0.65f), {"Drama", "Period", "Fantasy"}, 4),
        M(I(MK, "Restless mind", "Clarinets and bassoons turn nervously in sixteenths, the violins sigh off-balance, cellos and basses pulse quietly: thriller underscore.", {
            L("Turns", "Clarinets and bassoons, nervous turns", R::Harmony, F::Turns, q16, {Cl, Bn}, 1, 0, A::Staccato),
            L("Sighs", "Violins, uneasy sighs", R::Harmony, F::Sighs, q8, {V1, V2}, 1, 0, A::SulPont),
            L("Pulse", "Cellos and basses, quiet eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 1, 0, A::Staccato)}, 0.4f, 0.7f), {"Suspense", "Underscore", "Drama"}, 2),
        M(I(MK, "Starfall", "Celesta and glockenspiel fall in thirds, the harp waves up and down, flutes and violins hold high: a sky full of light.", {
            L("Celesta", "Celesta, falling thirds", R::Harmony, F::Cascade, q16, {Pn2}, 2),
            L("Glock", "Glockenspiel, falling thirds", R::Harmony, F::Cascade, q8, {Gl}, 1),
            L("Harp", "Harp, the scale in waves", R::Harmony, F::ScaleWave, q16, {Hp}, 2),
            L("High", "Flutes and violins hold", R::Pad, F::Sustain, Au, {Fl, V1}, 1, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.4f, 0.75f), {"Fantasy", "Romance"}, 2),
        M(I(MK, "Pursuit in the key", "Violins race up and down the scale in sixteenths, violas and cellos turn, brass stabs, the basses and timpani drive: a chase from one chord.", {
            L("Race", "Violins, the scale in sixteenths", R::Harmony, F::ScaleWave, q16, {V1, V2}, 4, 0, A::Spiccato),
            L("Turns", "Violas and cellos, turning", R::Harmony, F::Turns, q16, {Va, Vc}, 3, 0, A::Spiccato),
            L("Stabs", "Horns and trombones", R::Rhythm, F::Hits, q8, {Hn, Tb}, 4, 0, A::Marcato, 5),
            L("Bass", "Basses drive eighths", R::Bass, F::Pulse, q8, {Cb}, 4, 0, A::Spiccato),
            L("Timpani", "Timpani", R::Rhythm, F::Hits, q8, {Ti}, 4, 0, A::Auto, 3)}, 0.9f, 0.95f), {"Action", "Trailer"}, 5),
        M(I(MK, "Lullaby turns", "The harp turns softly, a clarinet sighs, violas hold: gentle and warm, for the quietest scenes.", {
            L("Harp", "Harp, turning", R::Harmony, F::Turns, q8, {Hp}, 1),
            L("Clarinet", "Clarinet, sighs", R::Harmony, F::Sighs, q4, {Cl}, 1),
            L("Hold", "Violas hold", R::Pad, F::Sustain, Au, {Va}, 1, 0, A::Sordino),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 1)}, 0.15f, 0.45f), {"Underscore", "Romance", "Drama"}, 1),
        M(I(MK, "Dark descent", "Cellos and basses fall in thirds low in the key, the bassoons sigh, the violins hold a thin tremolo: something is coming.", {
            L("Descent", "Cellos, falling thirds low", R::Harmony, F::Cascade, q8, {Vc}, 2, -1, A::Legato),
            L("Bassoons", "Bassoons, sighs", R::Harmony, F::Sighs, q4, {Bn}, 1),
            L("Tremolo", "Violins, a thin tremolo", R::Pad, F::Tremolo, Au, {V1}, 1, 1, A::Tremolo),
            L("Bass", "Basses hold low", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.45f, 0.55f), {"Horror", "Suspense"}, 2),
        M(I(MK, "Golden hour", "Horns turn warmly round the chord, the violins wave slowly through the key, the cellos sing the bass: wide skies, a happy ending.", {
            L("Horns", "Horns, turning", R::Harmony, F::Turns, q4, {Hn}, 2),
            L("Violins", "Violins, a slow wave", R::Harmony, F::ScaleWave, q8, {V1, V2}, 2, 0, A::Legato),
            L("Violas", "Violas hold", R::Pad, F::Sustain, Au, {Va}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.55f, 0.65f), {"Drama", "Romance", "Adventure"}, 3),
        M(I(MK, "Fugue engine", "Violins, violas and cellos each move through the key a different way (wave, turns, falling thirds): counterpoint from one chord.", {
            L("Wave", "Violins I, the scale in waves", R::Harmony, F::ScaleWave, q16, {V1}, 2, 0, A::Spiccato),
            L("Turns", "Violins II, turns", R::Harmony, F::Turns, q16, {V2}, 2, 0, A::Spiccato),
            L("Thirds", "Violas, falling thirds", R::Harmony, F::Cascade, q8, {Va}, 2, 0, A::Staccato),
            L("Bass", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 2, 0, A::Staccato)}, 0.65f, 0.9f), {"Period", "Action", "Documentary"}, 4),
        M(I(MK, "Ice cathedral", "Piano and harp fall in thirds, the violins sigh in harmonics, the low strings hold: crystalline and cold.", {
            L("Piano", "Piano, falling thirds", R::Harmony, F::Cascade, q8, {Pn1}, 2),
            L("Harp", "Harp, the scale in waves", R::Harmony, F::ScaleWave, q16, {Hp}, 1),
            L("Sighs", "Violins, harmonics", R::Harmony, F::Sighs, q4, {V1, V2}, 1, 1, A::Harmonics),
            L("Low", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.35f, 0.6f), {"Fantasy", "Underscore", "Sci-fi"}, 2),
    };
    v.insert(v.end(), add.begin(), add.end());
    return v;
}

// ---------------------------------------------------------------- 1.71: 526 more, after the 1,974 (their numbers stay): 2,500
// Pulses with air (rests inside the bar, not wall-to-wall eighths or sixteenths), arpeggios on rhythms that combine runs
// and rests (action, adventure), and leads in three and four voices, the harmony in the key (soli).
static std::vector<Idea> withV171(std::vector<Idea> v) {
    std::set<std::string> names; for (auto& x : v) names.insert(x.name);
    std::vector<Idea> add;
    auto put = [&] (Idea id, const char* group, std::vector<std::string> uses, int intensity) {
        std::string n = id.name; for (int k = 2; names.count(n); ++k) n = id.name + " " + std::to_string(k);
        id.name = n; names.insert(n); id.group = group; id.uses = std::move(uses); id.intensity = intensity; add.push_back(std::move(id));
    };
    struct Ens { const char* name; std::vector<int> top, low; A art; int level; const char* topSays; const char* lowSays; };
    static const Ens strings {"Strings", {V1, V2, Va}, {Vc, Cb}, A::Spiccato, 3, "Violins and violas", "Cellos and basses"};
    static const Ens highStr {"High strings", {V1, V2}, {Vc}, A::Spiccato, 2, "Violins I and II", "Cellos"};
    static const Ens lowStr {"Low strings", {Va, Vc}, {Cb}, A::Spiccato, 3, "Violas and cellos", "Basses"};
    static const Ens pizz {"Pizzicato", {V1, V2, Va}, {Vc, Cb}, A::Pizzicato, 2, "Violins and violas, pizzicato", "Cellos and basses, pizzicato"};
    static const Ens brass {"Brass", {Hn, Tp}, {Tb, Tu}, A::Staccato, 4, "Horns and trumpets", "Trombones and tuba"};
    static const Ens winds {"Woodwinds", {Fl, Ob, Cl}, {Bn}, A::Staccato, 2, "Flutes, oboes, clarinets", "Bassoons"};
    static const Ens piano {"Piano", {Pn1}, {Vc, Cb}, A::Auto, 2, "Piano", "Cellos and basses, soft"};
    static const Ens harp {"Harp", {Hp}, {Cb}, A::Auto, 1, "Harp", "Basses"};
    static const Ens mallets {"Mallets", {Gl, Hp}, {Cb}, A::Auto, 1, "Glockenspiel and harp", "Basses"};
    static const Ens strWinds {"Strings and winds", {V2, Va, Cl, Fl}, {Vc, Cb}, A::Staccato, 3, "Violins II, violas, clarinets, flutes", "Cellos and basses"};
    static const Ens hybrid {"Hybrid", {V2, Va, Fr1}, {Fr2, Cb}, A::Spiccato, 3, "Violins II, violas and the synth slot", "Synth bass slot and basses"};
    struct Pat { int world; const char* name; const char* says; };
    static const Pat air[] = {
        {41, "breathing eighths", "eighths that stop to breathe"}, {42, "tresillo", "three long notes across the bar, 3+3+2"},
        {43, "long-short with gaps", "long-short pairs with space after"}, {44, "push and rest", "a push into each half bar, then silence"},
        {45, "syncopated air", "chords off the beat, with space around them"}, {46, "bursts of three", "three quick notes, then a breath"},
        {47, "off-beat breaths", "a chord on each and, silence on the beat"}, {48, "heartbeat", "two beats close together, then a pause"},
        {49, "dotted push", "dotted pushes that land on the and of three"}, {50, "clockwork with gaps", "four sixteenths, then the same space"},
        {51, "call and answer", "a phrase of three, then an answer at the end of the bar"}, {52, "broken sixteenths", "sixteenths with holes in them"},
        {53, "sparse 3+2", "only three chords in the bar: 3+3+2, wide apart"}, {54, "bounce and float", "a bounce, then the chord floats"}};
    static const Pat runs[] = {
        {55, "gallop climb", "a gallop that climbs"}, {56, "run and stop", "a run up, then it stops"}, {57, "bursts", "bursts of three, beat by beat"},
        {58, "climb and land", "a four-note climb that lands"}, {59, "3+3+2 with breaths", "groups of three, three and two, a breath between"},
        {60, "syncopated", "a syncopated run"}, {44, "push and rest", "a push into each half bar, then silence"}, {46, "bursts of three", "three quick notes, then a breath"},
        {50, "clockwork with gaps", "four sixteenths, then the same space"}, {52, "broken sixteenths", "sixteenths with holes in them"}};
    // ---- 180 pulses with air: 14 rhythms on 10 ensembles (140), and 10 of them as ostinatos on 4 (40)
    const Ens* pulseEns[] = {&strings, &highStr, &lowStr, &pizz, &brass, &winds, &piano, &harp, &strWinds, &hybrid};
    for (auto& pt : air)
        for (const Ens* e : pulseEns) {
            std::vector<Layer> l;
            l.push_back(LW("Figure", (std::string(e->topSays) + ", " + pt.says).c_str(), R::Harmony, F::Pulse, q16, e->top, e->level, e->art, pt.world));
            l.push_back(LW("Bass", (std::string(e->lowSays) + ", with them").c_str(), R::Bass, F::Pulse, q16, e->low, std::max(1, e->level - 1), e->art == A::Auto ? A::Staccato : e->art, pt.world));
            put(I("Rhythm", (std::string("Air: ") + e->name + ", " + pt.name).c_str(), (std::string(e->topSays) + ": " + pt.says + ". Room to breathe between the chords.").c_str(), l,
                  std::min(0.85f, 0.3f + 0.1f * e->level), 0.45f), "Pulses with air", {"Underscore", "Drama", "Suspense", "Documentary"}, e->level >= 3 ? 3 : 2);
        }
    const Ens* ostEns[] = {&strings, &winds, &piano, &harp};
    static const int ostAir[] = {41, 43, 44, 46, 48, 49, 50, 51, 52, 54};
    static const int ostContour[] = {22, 5, 12, 4, 21, 16, 19, 3, 7, 6};
    for (int k = 0; k < 10; ++k) {
        const Pat* pt = nullptr; for (auto& x : air) if (x.world == ostAir[k]) pt = &x;
        for (const Ens* e : ostEns) {
            std::vector<Layer> l;
            l.push_back(LW("Figure", (std::string(e->topSays) + ", a moving pattern: " + pt->says).c_str(), R::Harmony, F::Ostinato, q16, e->top, e->level, e->art, pt->world, ostContour[k]));
            l.push_back(L("Bass", (std::string(e->lowSays) + " hold").c_str(), R::Bass, F::Sustain, Au, e->low, std::max(1, e->level - 1)));
            put(I("Rhythm", (std::string("Air: ") + e->name + ", moving " + pt->name).c_str(), (std::string(e->topSays) + ": an ostinato that breathes, " + pt->says + ".").c_str(), l,
                  std::min(0.85f, 0.35f + 0.1f * e->level), 0.55f), "Pulses with air", {"Underscore", "Drama", "Adventure", "Mystery"}, 3);
        }
    }
    // ---- 200 arpeggios on rhythms: 10 movements, each on 10 rhythms, on two ensembles each
    struct Arp { F fig; const char* name; const char* says; };
    static const Arp arps[] = {
        {F::ArpUp, "up the chord", "up the chord"}, {F::ArpDown, "down the chord", "down the chord"}, {F::ArpUpDown, "up and down", "up and down the chord"},
        {F::ArpDownUp, "down and up", "down and back up the chord"}, {F::Broken, "broken chord", "a broken chord"}, {F::ArpThirds, "in thirds", "up the key in thirds"},
        {F::Cascade, "falling thirds", "falling thirds in the key"}, {F::ArpPedal, "pedal arpeggio", "an arpeggio round a pedal note"}, {F::ArpInOut, "in and out", "from the outside of the chord in, and out again"},
        {F::Turns, "turns", "turning round the notes of the key"}};
    const Ens* arpEns[] = {&strings, &winds, &piano, &harp, &mallets, &highStr, &strWinds, &hybrid};
    for (int fi = 0; fi < 10; ++fi)
        for (int pi = 0; pi < 10; ++pi)
            for (int which = 0; which < 2; ++which) {
                const Ens* e = arpEns[(size_t) ((fi * 10 + pi + which * 3) % 8)];
                const Arp& a = arps[fi]; const Pat& pt = runs[pi];
                const bool action = pi < 6;
                std::vector<Layer> l;
                l.push_back(LW("Figure", (std::string(e->topSays) + ", " + a.says + " on " + pt.says).c_str(), R::Harmony, a.fig, q16, e->top, e->level, e->art == A::Pizzicato ? A::Pizzicato : e->art, pt.world));
                if (e == &piano || e == &harp || e == &mallets) l.push_back(L("Pad", "Violas hold underneath, soft", R::Pad, F::Sustain, Au, {Va}, 1));
                l.push_back(LW("Bass", (std::string(e->lowSays) + ", on the accents").c_str(), R::Bass, F::Pulse, q16, e->low, e->level, e->art == A::Auto ? A::Staccato : e->art, pt.world));
                const std::vector<std::string> uses = action ? std::vector<std::string> {"Action", "Adventure", "Trailer", "Games"} : std::vector<std::string> {"Adventure", "Fantasy", "Animation", "Underscore"};
                put(I("Rhythm", (std::string("Arpeggio: ") + e->name + ", " + a.name + ", " + pt.name).c_str(),
                      (std::string(e->topSays) + ": " + a.says + ", on a rhythm with rests (" + pt.says + ").").c_str(), l,
                      action ? 0.8f : 0.6f, action ? 0.75f : 0.6f), "Rhythmic arpeggios", uses, action ? 4 : 3);
            }
    // ---- 146 leads in three and four voices, the harmony in the song's key
    struct Soli { std::vector<int> p; std::vector<const char*> n; int level; const char* family; };
    static const Soli soli[] = {
        {{Tp, Hn, Tb, Tu}, {"trumpets", "horns", "trombones", "tuba"}, 4, "Brass"},
        {{V1, V2, Va, Vc}, {"violins I", "violins II", "violas", "cellos"}, 3, "Strings"},
        {{Fl, Ob, Cl, Bn}, {"flute", "oboe", "clarinet", "bassoon"}, 2, "Woodwinds"},
        {{Hn, Va, Vc, Bn}, {"horns", "violas", "cellos", "bassoon"}, 3, "Horns and strings"},
        {{Fl, V1, Va, Vc}, {"flute", "violins", "violas", "cellos"}, 2, "Flute and strings"},
        {{Ob, Cl, Bn, Vc}, {"oboe", "clarinet", "bassoon", "cellos"}, 2, "Reeds"},
        {{Cl, Va, Vc, Bn}, {"clarinet", "violas", "cellos", "bassoon"}, 2, "Clarinet and strings"},
        {{Va, Vc, Bn, Cb}, {"violas", "cellos", "bassoon", "basses"}, 2, "Low strings"},
        {{Tp, V1, Hn, Tb}, {"trumpets", "violins", "horns", "trombones"}, 4, "Brass and strings"},
        {{Hn, Cl, Bn, Tb}, {"horns", "clarinet", "bassoon", "trombones"}, 3, "Horns and winds"},
        {{V1, Cl, Va, Vc}, {"violins", "clarinet", "violas", "cellos"}, 3, "Violins and clarinet"},
        {{Gl, Hp, Pn1, Va}, {"glockenspiel", "harp", "piano", "violas"}, 2, "Bells and keys"},
        {{Hn, Tb, Tu, Cb}, {"horns", "trombones", "tuba", "basses"}, 3, "Low brass"}};
    // voices under the tune (second-voice variations, Arrange.cpp kSecond): -1 = the tune an octave below
    struct Set { const char* name; const char* says; int v2, v3, v4; bool middle; };
    static const Set sets[] = {
        {"in 3rds and 6ths", "a 3rd and a 6th below the tune, on the chord", 2, 3, 12, false},
        {"close triads", "close triads under the tune: a 3rd and a 5th below", 2, 8, -1, false},
        {"strict parallels", "strict parallel 3rds and 6ths in the key", 6, 15, -1, false},
        {"tune in the middle", "one voice a 3rd above the tune, one a 3rd below", 4, 2, 8, true},
        {"smart harmony", "mostly 3rds, a 6th or a 4th when it sounds better, and a 10th below", 1, 12, -1, false},
        {"open voicing", "3rds and 6ths, and a 5th below", 13, 8, 12, false}};
    for (int gi = 0; gi < 13; ++gi) {
        const Soli& so = soli[gi];
        for (int si = 0; si < 6; ++si) {
            if (gi == 12 && si > 0) break;   // the low brass: the first only
            const Set& st = sets[si];
            for (int four = 0; four < 2; ++four) {
                std::vector<Layer> l;
                const int leadP = st.middle ? so.p[1] : so.p[0];
                const char* leadN = st.middle ? so.n[1] : so.n[0];
                l.push_back(L("Lead", (std::string(leadN) + ", the tune").c_str(), R::Melody, F::Line, Au, {leadP}, so.level));
                if (st.middle) {
                    l.push_back(SV("Voice above", (std::string(so.n[0]) + ", a 3rd above").c_str(), {so.p[0]}, st.v2, so.level));
                    l.push_back(SV("Voice below", (std::string(so.n[2]) + ", a 3rd below").c_str(), {so.p[2]}, st.v3, so.level));
                } else {
                    l.push_back(SV("Second voice", (std::string(so.n[1]) + ", " + secondVoiceName(st.v2)).c_str(), {so.p[1]}, st.v2, so.level));
                    l.push_back(SV("Third voice", (std::string(so.n[2]) + ", " + secondVoiceName(st.v3)).c_str(), {so.p[2]}, st.v3, so.level));
                }
                if (four) {
                    if (st.v4 < 0) l.push_back(L("Octave", (std::string(so.n[3]) + ", the tune an octave below").c_str(), R::Melody, F::Line, Au, {so.p[3]}, so.level, -1));
                    else l.push_back(SV("Fourth voice", (std::string(so.n[3]) + ", " + secondVoiceName(st.v4)).c_str(), {so.p[3]}, st.v4, so.level));
                }
                std::string who = four ? std::string(so.n[0]) + ", " + so.n[1] + ", " + so.n[2] + " and " + so.n[3] : std::string(so.n[0]) + ", " + so.n[1] + " and " + so.n[2];
                who[0] = (char) std::toupper((unsigned char) who[0]);
                const std::string name = std::string("Soli in ") + (four ? "4" : "3") + ": " + so.family + ", " + st.name;
                const std::vector<std::string> uses = so.level >= 4 ? std::vector<std::string> {"Adventure", "Superhero", "Inspirational", "Trailer"}
                                                     : gi == 2 || gi == 5 || gi == 11 ? std::vector<std::string> {"Fantasy", "Animation", "Period", "Comedy"}
                                                     : std::vector<std::string> {"Drama", "Romance", "Inspirational", "Fantasy"};
                put(I("Lead", name.c_str(), (who + " play your tune in " + (four ? "four" : "three") + " voices: " + st.says + ", always in the key.").c_str(), l,
                      0.3f + 0.12f * so.level, four ? 0.5f : 0.42f), "Harmonised leads", uses, so.level >= 4 ? 4 : 3);
            }
        }
    }
    v.insert(v.end(), add.begin(), add.end());
    return v;
}

// 1.69.1: every idea that moves in the key gets its own shapes (96 lines per movement): idea by idea in the library's order,
// each moving part takes the shape of its movement, at its speed, used least so far (two parts of one idea on the same
// movement never share one). The order only grows at the end, so an idea keeps its shapes when ideas are added.
// 1.69.4: the bass clarinet and the contrabassoon as the ideas' instruments, not their percussion
static std::vector<Idea> withWindParts(std::vector<Idea> v) { for (auto& idea : v) windsToParts(idea); return v; }
static std::vector<Idea> withOwnShapes(std::vector<Idea> v) {
    std::map<std::tuple<int, int, int>, int> used;   // (figure, shape, rate) -> how many parts have it
    std::map<std::pair<int, int>, int> usedFig;      // (figure, shape) -> how many
    std::set<std::vector<std::tuple<int, int, int>>> ideasSoFar;   // each idea's moving parts: no two ideas the same
    for (auto& idea : v) {
        std::set<std::pair<int, int>> mine;
        std::vector<size_t> moving;
        for (size_t li = 0; li < idea.layers.size(); ++li) {
            auto& l = idea.layers[li];
            if (!movesInKey(l.figure) || l.role == Role::Bass) continue;
            moving.push_back(li);
            int best = 0, bc = 1 << 30;
            for (int sh = 0; sh < 96; ++sh) {
                if (mine.count({(int) l.figure, sh})) continue;
                const int c = used[{(int) l.figure, sh, (int) l.rate}] * 1000 + usedFig[{(int) l.figure, sh}] * 4 + sh / 24;
                if (c < bc) { bc = c; best = sh; }
            }
            l.moveShape = best; mine.insert({(int) l.figure, best});
        }
        if (moving.empty()) continue;
        auto sig = [&] { std::vector<std::tuple<int, int, int>> s; for (size_t li : moving) s.push_back({(int) idea.layers[li].figure, idea.layers[li].moveShape, (int) idea.layers[li].rate}); std::sort(s.begin(), s.end()); return s; };
        // the same moving parts as an idea before it: its first moving part takes the next shape nobody has with these
        for (int tries = 0; tries < 96 && ideasSoFar.count(sig()); ++tries) {
            auto& l = idea.layers[moving.front()];
            int sh = (l.moveShape + 1) % 96;
            while (mine.count({(int) l.figure, sh}) && sh != l.moveShape) sh = (sh + 1) % 96;
            mine.erase({(int) l.figure, l.moveShape}); l.moveShape = sh; mine.insert({(int) l.figure, sh});
        }
        ideasSoFar.insert(sig());
        for (size_t li : moving) { auto& l = idea.layers[li]; ++used[{(int) l.figure, l.moveShape, (int) l.rate}]; ++usedFig[{(int) l.figure, l.moveShape}]; }
    }
    return v;
}
BT_NOINLINE static const std::vector<Idea>& builtInIdeasBuild() {   // 1.82.3: the list itself, built once (about 250 KB of stack: see builtInIdeas, at the end)
    static const std::vector<Idea> ideas = withWindParts(withOwnShapes(withV171(withWritten(withMoving167(withEnsembles116(withModern196(withEnsemble191(withSignature(withPercussionSection(withArps(withAsIs(withExtra(withGenerated({
        // ------------------------------------------------ Film
        I("Film", "Epic ostinato", "Strings drive eighths, brass swells into the downbeats, timpani hit.", {
            L("Melody", "Horns and violins I carry the tune", R::Melody, F::Line, Au, {Hn, V1}, 3),
            L("Ostinato", "Violins II and violas drive spiccato eighths", R::Harmony, F::Ostinato, q8, {V2, Va}, 3, 0, A::Spiccato),
            L("Bass", "Cellos and basses push the eighths with them", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato),
            L("Brass swell", "Trombones and tuba swell into each chord", R::Pad, F::Swell, Au, {Tb, Tu}, 3),
            L("Hits", "Timpani on the downbeats", R::Rhythm, F::Hits, Au, {Ti}, 4)}, 0.85f, 0.75f),
        I("Film", "Heroic brass", "Horns and trumpets take the tune in unison, the strings answer each phrase, low strings and tuba march.", {
            L("Melody", "Horns and trumpets in unison", R::Melody, F::Line, Au, {Hn, Tp}, 4, 0, A::Marcato),
            L("Answer", "Violins reply in the gaps of the tune", R::Counter, F::Line, Au, {V1, V2}, 3),
            L("Harmony", "Trombones and violas hold the chord", R::Harmony, F::Sustain, Au, {Tb, Va}, 3),
            L("March bass", "Cellos, basses, tuba: root on 1, fifth on 3", R::Bass, F::March, Au, {Vc, Cb, Tu}, 3),
            L("Hits", "Timpani on beat 1", R::Rhythm, F::Hits, Au, {Ti}, 4),
            L("Colour", "Glockenspiel doubles the top on the climax", R::Colour, F::Line, Au, {Gl}, 1)}, 0.9f, 0.7f),
        I("Film", "Tension pulse", "Low strings pulse, high violins hold a thin line, woodwinds stab off the beat.", {
            L("High line", "Violins I hold the top of each chord", R::Pad, F::Tremolo, Au, {V1}, 1, 1, A::Tremolo),
            L("Pulse", "Cellos and basses pulse in eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 2, 0, A::Spiccato),
            L("Stabs", "Clarinets and bassoons on the off-beats", R::Rhythm, F::Hits, q8, {Cl, Bn}, 2, 0, A::Staccato),
            L("Low brass", "Trombones swell under the chord", R::Pad, F::Swell, Au, {Tb}, 1)}, 0.55f, 0.5f),
        I("Film", "Wonder", "Harp and glockenspiel sparkle, flutes float, the strings bloom slowly.", {
            L("Melody", "Flutes and violins I, gently", R::Melody, F::Line, Au, {Fl, V1}, 2),
            L("Sparkle", "Harp arpeggios in sixteenths", R::Harmony, F::ArpUpDown, q16, {Hp}, 2),
            L("Bells", "Glockenspiel on the top notes", R::Colour, F::Line, Au, {Gl}, 1),
            L("Bloom", "Violins II, violas and cellos hold the chord", R::Pad, F::Swell, Au, {V2, Va, Vc}, 1),
            L("Bass", "Basses hold the root", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.35f, 0.55f),
        I("Film", "Chase", "Fast spiccato strings, stabbing brass, a running bass.", {
            L("Melody", "Violins I and flutes", R::Melody, F::Line, Au, {V1, Fl}, 3),
            L("Runs", "Violins II run into each chord", R::Harmony, F::Runs, q16, {V2}, 3),
            L("Ostinato", "Violas in sixteenths", R::Harmony, F::Ostinato, q16, {Va}, 3, 0, A::Spiccato),
            L("Stabs", "Horns and trombones on the strong beats", R::Rhythm, F::Hits, Au, {Hn, Tb}, 4, 0, A::Marcato),
            L("Bass", "Cellos and basses in eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato),
            L("Drums", "Timpani on every beat", R::Rhythm, F::Hits, q4, {Ti}, 3)}, 0.95f, 0.85f),
        I("Film", "Rising strings", "The strings climb the chords in arpeggios, the brass waits for the top.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            L("Climb", "Violins II and violas: arpeggios up", R::Harmony, F::ArpUp, q8, {V2, Va}, 2),
            L("Bass", "Cellos and basses sustain", R::Bass, F::Sustain, Au, {Vc, Cb}, 2),
            L("Swell", "Horns swell under the strings", R::Pad, F::Swell, Au, {Hn}, 2)}, 0.6f, 0.6f),
        I("Film", "Hope theme", "Oboe sings the tune over warm strings and soft horns.", {
            L("Melody", "Oboe, then the violins take over", R::Melody, F::Line, Au, {Ob, V1}, 2),
            L("Pad", "Horns in two parts", R::Pad, F::Sustain, Au, {Hn}, 1),
            L("Strings", "Violins II and violas hold the chord", R::Harmony, F::Sustain, Au, {V2, Va}, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2),
            L("Harp", "Harp rolls the chords", R::Harmony, F::ArpUp, q8, {Hp}, 1)}, 0.4f, 0.5f),
        I("Film", "Dark march", "Low brass and low strings march, a snarling melody underneath.", {
            L("Melody", "Trombones and cellos", R::Melody, F::Line, Au, {Tb, Vc}, 4, -1, A::Marcato),
            L("March", "Basses and tuba", R::Bass, F::March, Au, {Cb, Tu}, 3),
            L("Strings", "Violas and violins II pulse", R::Harmony, F::Pulse, q8, {Va, V2}, 2, -1, A::Staccato),
            L("Drums", "Timpani on 1 and 3", R::Rhythm, F::Hits, q2, {Ti}, 4)}, 0.8f, 0.6f),
        I("Film", "Floating pads", "Long, soft chords across the strings and woodwinds, almost still.", {
            L("Top", "Flutes hold the melody notes", R::Melody, F::Sustain, Au, {Fl}, 1),
            L("Pads", "Violins, violas and clarinets", R::Pad, F::Swell, Au, {V1, V2, Va, Cl}, 1),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 1)}, 0.15f, 0.4f),
        I("Film", "Victory", "Everyone plays: trumpets on top, a big wall of chords, timpani rolls.", {
            L("Melody", "Trumpets, horns and violins I", R::Melody, F::Line, Au, {Tp, Hn, V1, Fl}, 4),
            L("Chords", "Trombones, violas, violins II", R::Harmony, F::Sustain, Au, {Tb, Va, V2, Cl, Ob}, 4),
            L("Bass", "Cellos, basses, tuba, bassoons", R::Bass, F::Sustain, Au, {Vc, Cb, Tu, Bn}, 4),
            L("Drums", "Timpani rolls into each bar", R::Rhythm, F::Hits, q4, {Ti}, 4),
            L("Shine", "Glockenspiel and harp", R::Colour, F::Line, Au, {Gl, Hp}, 2)}, 1.0f, 1.0f),
        // ------------------------------------------------ Trailer
        I("Trailer", "Braams and hits", "Huge low brass chords on the downbeats, everything else waits.", {
            L("Braam", "Horns, trombones, tuba: long and loud", R::Pad, F::Swell, Au, {Hn, Tb, Tu}, 4, -1),
            L("Hits", "Timpani and low strings", R::Rhythm, F::Hits, q2, {Ti, Cb, Vc}, 4, 0, A::Marcato),
            L("High", "Violins hold a high note", R::Pad, F::Tremolo, Au, {V1}, 2, 1, A::Tremolo)}, 0.9f, 0.4f),
        I("Trailer", "Pulse build", "Sixteenth pulse in the strings, growing through the section.", {
            L("Pulse", "All strings in sixteenths", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, 0, A::Spiccato),
            L("Bass", "Cellos and basses in eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato),
            L("Swell", "Horns and trombones swell", R::Pad, F::Swell, Au, {Hn, Tb}, 3),
            L("Drums", "Timpani on the beat", R::Rhythm, F::Hits, q4, {Ti}, 3)}, 0.85f, 0.8f),
        I("Trailer", "Ostinato and choir of brass", "Spiccato ostinato with a slow brass chorale above it.", {
            L("Ostinato", "Violins and violas", R::Harmony, F::Ostinato, q16, {V1, V2, Va}, 3, 0, A::Spiccato),
            L("Chorale", "Horns and trombones sustain the chords", R::Pad, F::Sustain, Au, {Hn, Tb}, 3),
            L("Bass", "Cellos, basses and tuba", R::Bass, F::Pulse, q8, {Vc, Cb, Tu}, 3)}, 0.8f, 0.7f),
        I("Trailer", "Rise", "A slow crescendo: tremolo strings, swelling brass, timpani roll.", {
            L("Tremolo", "All violins and violas", R::Harmony, F::Tremolo, Au, {V1, V2, Va}, 2, 0, A::Tremolo),
            L("Brass", "Horns and trombones swell", R::Pad, F::Swell, Au, {Hn, Tb}, 3),
            L("Bass", "Cellos and basses", R::Bass, F::Tremolo, Au, {Vc, Cb}, 2, 0, A::Tremolo),
            L("Roll", "Timpani", R::Rhythm, F::Pulse, q16, {Ti}, 2)}, 0.7f, 0.6f),
        I("Trailer", "Staccato drive", "Everyone short and together on a driving rhythm.", {
            L("Melody", "Violins and horns", R::Melody, F::Line, Au, {V1, Hn}, 4, 0, A::Staccato),
            L("Drive", "Violins II, violas, trombones", R::Harmony, F::Ostinato, q8, {V2, Va, Tb}, 4, 0, A::Staccato),
            L("Bass", "Cellos, basses, tuba", R::Bass, F::Pulse, q8, {Vc, Cb, Tu}, 4, 0, A::Staccato),
            L("Drums", "Timpani", R::Rhythm, F::Hits, q8, {Ti}, 4)}, 0.95f, 0.9f),
        I("Trailer", "Low drone", "A held low drone with soft high strings, very little movement.", {
            L("Drone", "Basses, cellos and tuba hold the root", R::Bass, F::Swell, Au, {Cb, Vc, Tu}, 2),
            L("High", "Violins I very high and soft", R::Pad, F::Sustain, Au, {V1}, 1, 1)}, 0.3f, 0.3f),
        // ------------------------------------------------ Classical
        I("Classical", "Classical tutti", "A classical-era full orchestra: melody in violins and flutes, winds hold chords.", {
            L("Melody", "Violins I and flutes", R::Melody, F::Line, Au, {V1, Fl}, 3),
            L("Strings", "Violins II and violas in repeated eighths", R::Harmony, F::Pulse, q8, {V2, Va}, 2),
            L("Winds", "Oboes, clarinets, horns hold the chords", R::Pad, F::Sustain, Au, {Ob, Cl, Hn}, 2),
            L("Bass", "Cellos, basses and bassoons", R::Bass, F::Line, Au, {Vc, Cb, Bn}, 3),
            L("Timpani", "On the strong beats", R::Rhythm, F::Hits, q2, {Ti}, 3)}, 0.6f, 0.7f),
        I("Classical", "Alberti accompaniment", "The melody in the violins over a classic broken-chord figure.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Alberti", "Violas: low-high-middle-high", R::Harmony, F::Alberti, q8, {Va}, 2),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 2)}, 0.4f, 0.4f),
        I("Classical", "Minuet", "Elegant three-beat dance: bass on 1, chords on 2 and 3.", {
            L("Melody", "Violins I and oboes", R::Melody, F::Line, Au, {V1, Ob}, 2),
            L("Waltz", "Violins II and violas on 2 and 3", R::Harmony, F::Waltz, Au, {V2, Va}, 2, 0, A::Staccato),
            L("Bass", "Cellos and bassoons on 1", R::Bass, F::Waltz, Au, {Vc, Bn}, 2)}, 0.4f, 0.5f),
        I("Classical", "Pastoral", "Woodwinds sing over gentle string arpeggios.", {
            L("Melody", "Flutes and oboes", R::Melody, F::Line, Au, {Fl, Ob}, 2),
            L("Arpeggios", "Violins II and violas", R::Harmony, F::Broken, q8, {V2, Va}, 1),
            L("Horns", "A soft held fifth", R::Pad, F::Sustain, Au, {Hn}, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.3f, 0.5f),
        I("Classical", "Fanfare", "Trumpets and horns announce, the strings stab with them.", {
            L("Fanfare", "Trumpets and horns", R::Melody, F::Line, Au, {Tp, Hn}, 4, 0, A::Marcato),
            L("Stabs", "Strings on the chord changes", R::Harmony, F::Hits, Au, {V1, V2, Va}, 4, 0, A::Staccato),
            L("Bass", "Trombones, tuba, low strings", R::Bass, F::Sustain, Au, {Tb, Tu, Vc, Cb}, 4),
            L("Timpani", "Rolls into the downbeats", R::Rhythm, F::Hits, q4, {Ti}, 4)}, 0.9f, 0.6f),
        I("Classical", "String serenade", "Strings only, singing and warm.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Inner", "Violins II and violas", R::Harmony, F::Sustain, Au, {V2, Va}, 2),
            L("Counter", "Cellos answer the tune", R::Counter, F::Line, Au, {Vc}, 2),
            L("Bass", "Basses pizzicato", R::Bass, F::PizzWalk, q4, {Cb}, 2, 0, A::Pizzicato)}, 0.4f, 0.5f),
        I("Classical", "Woodwind chorale", "The woodwind choir alone, like a hymn.", {
            L("Melody", "Flutes and oboes", R::Melody, F::Line, Au, {Fl, Ob}, 2),
            L("Harmony", "Clarinets", R::Harmony, F::Sustain, Au, {Cl}, 2),
            L("Bass", "Bassoons", R::Bass, F::Sustain, Au, {Bn}, 2),
            L("Horn", "Horn joins the middle", R::Pad, F::Sustain, Au, {Hn}, 1)}, 0.3f, 0.4f),
        I("Classical", "Grand finale", "Everyone, loud and long, the bass marching.", {
            L("Melody", "Violins, flutes, trumpets", R::Melody, F::Line, Au, {V1, Fl, Tp}, 4),
            L("Harmony", "Violins II, violas, horns, clarinets, oboes", R::Harmony, F::Pulse, q8, {V2, Va, Hn, Cl, Ob}, 4),
            L("Bass", "Cellos, basses, trombones, tuba, bassoons", R::Bass, F::March, Au, {Vc, Cb, Tb, Tu, Bn}, 4),
            L("Drums", "Timpani", R::Rhythm, F::Hits, q4, {Ti}, 4)}, 1.0f, 1.0f),
        // ------------------------------------------------ Romantic
        I("Romantic", "Lush strings", "Violins in octaves, a warm cello line, horns in the middle.", {
            L("Melody", "Violins I and II in octaves", R::Melody, F::Line, Au, {V1, V2}, 3),
            L("Counter", "Cellos sing a counter-line", R::Counter, F::Line, Au, {Vc}, 3),
            L("Harmony", "Violas and horns", R::Harmony, F::Sustain, Au, {Va, Hn}, 2),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2),
            L("Harp", "Harp rolls the chords", R::Harmony, F::ArpUp, q16, {Hp}, 1)}, 0.55f, 0.6f),
        I("Romantic", "Waltz", "Oom-pah-pah in the low strings, the melody in the violins.", {
            L("Melody", "Violins I and flutes", R::Melody, F::Line, Au, {V1, Fl}, 2),
            L("Pah-pah", "Violins II and violas on 2 and 3", R::Harmony, F::Waltz, Au, {V2, Va}, 2, 0, A::Staccato),
            L("Oom", "Cellos and basses on 1", R::Bass, F::Waltz, Au, {Vc, Cb}, 2, 0, A::Pizzicato),
            L("Horns", "Soft chords", R::Pad, F::Sustain, Au, {Hn}, 1)}, 0.45f, 0.6f),
        I("Romantic", "Big tune", "The melody in octaves across the orchestra, the harmony underneath in triplets.", {
            L("Melody", "Violins, flutes and horns", R::Melody, F::Line, Au, {V1, Fl, Hn}, 4),
            L("Triplets", "Violins II and violas", R::Harmony, F::Pulse, q8t, {V2, Va}, 3),
            L("Bass", "Cellos, basses, bassoons", R::Bass, F::Sustain, Au, {Vc, Cb, Bn}, 3),
            L("Brass", "Trombones hold the chords", R::Pad, F::Swell, Au, {Tb}, 2),
            L("Harp", "Harp arpeggios", R::Harmony, F::ArpUpDown, q8t, {Hp}, 2)}, 0.8f, 0.8f),
        I("Romantic", "Nocturne", "A singing cello over soft strings and harp.", {
            L("Melody", "Cellos", R::Melody, F::Line, Au, {Vc}, 2),
            L("Strings", "Violins and violas, very soft", R::Pad, F::Sustain, Au, {V1, V2, Va}, 1),
            L("Harp", "Harp in broken chords", R::Harmony, F::Broken, q8, {Hp}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.25f, 0.45f),
        I("Romantic", "Yearning", "Violins high and long, horns answer, a pulsing bass.", {
            L("Melody", "Violins I high", R::Melody, F::Line, Au, {V1}, 3, 1),
            L("Answer", "Horns", R::Counter, F::Line, Au, {Hn}, 2),
            L("Inner", "Violins II and violas tremolo", R::Harmony, F::Tremolo, Au, {V2, Va}, 2, 0, A::Tremolo),
            L("Bass", "Cellos and basses pulse", R::Bass, F::Pulse, q4, {Vc, Cb}, 2)}, 0.6f, 0.6f),
        I("Romantic", "Love theme", "Flute and violins share the tune, warm harmony, harp arpeggios.", {
            L("Melody", "Flute, then violins I", R::Melody, F::Line, Au, {Fl, V1}, 2),
            L("Harmony", "Violas and clarinets", R::Harmony, F::Sustain, Au, {Va, Cl}, 2),
            L("Counter", "Cellos", R::Counter, F::Line, Au, {Vc}, 2),
            L("Harp", "Harp up and down", R::Harmony, F::ArpUpDown, q16, {Hp}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.45f, 0.55f),
        I("Romantic", "Storm", "Tremolo strings, rising runs, brass outbursts.", {
            L("Melody", "Horns and trombones", R::Melody, F::Line, Au, {Hn, Tb}, 4, 0, A::Marcato),
            L("Tremolo", "Violins and violas", R::Harmony, F::Tremolo, Au, {V1, V2, Va}, 3, 0, A::Tremolo),
            L("Runs", "Flutes and clarinets run up", R::Harmony, F::Runs, q16, {Fl, Cl}, 3),
            L("Bass", "Cellos and basses tremolo", R::Bass, F::Tremolo, Au, {Vc, Cb}, 3, 0, A::Tremolo),
            L("Thunder", "Timpani", R::Rhythm, F::Hits, q4, {Ti}, 4)}, 0.9f, 0.85f),
        I("Romantic", "Farewell", "Soft woodwinds, muted strings, the melody fading out.", {
            L("Melody", "Oboe and clarinets", R::Melody, F::Line, Au, {Ob, Cl}, 1),
            L("Strings", "Violins and violas, soft", R::Pad, F::Sustain, Au, {V1, V2, Va}, 1),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 1)}, 0.2f, 0.4f),
        // ------------------------------------------------ Baroque
        I("Baroque", "Concerto grosso", "Violins in running lines, a walking bass, harpsichord-like harp.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            L("Running", "Violins II in sixteenths", R::Harmony, F::Broken, q16, {V2}, 2),
            L("Inner", "Violas", R::Harmony, F::Pulse, q8, {Va}, 2, 0, A::Staccato),
            L("Walking bass", "Cellos and basses", R::Bass, F::PizzWalk, q8, {Vc, Cb}, 3, 0, A::Staccato),
            L("Continuo", "Harp plays the chords", R::Harmony, F::Pulse, q4, {Hp}, 1)}, 0.6f, 0.7f),
        I("Baroque", "Chorale", "Four voices in strings and woodwinds, like a chorale.", {
            L("Soprano", "Violins I and oboes", R::Melody, F::Line, Au, {V1, Ob}, 2),
            L("Alto", "Violins II and clarinets", R::Harmony, F::Sustain, Au, {V2, Cl}, 2),
            L("Tenor", "Violas", R::Harmony, F::Sustain, Au, {Va}, 2),
            L("Bass", "Cellos, basses, bassoons", R::Bass, F::Line, Au, {Vc, Cb, Bn}, 2)}, 0.4f, 0.5f),
        I("Baroque", "Air", "A slow, ornate melody over a steady walking bass.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Inner", "Violins II and violas", R::Harmony, F::Sustain, Au, {V2, Va}, 1),
            L("Walking bass", "Cellos and basses in eighths", R::Bass, F::PizzWalk, q8, {Vc, Cb}, 2, 0, A::Pizzicato)}, 0.3f, 0.5f),
        I("Baroque", "Allegro", "Bright and busy: violins in sixteenths, trumpet on top.", {
            L("Melody", "Trumpet and violins I", R::Melody, F::Line, Au, {Tp, V1}, 3),
            L("Sixteenths", "Violins II and violas", R::Harmony, F::ArpUpDown, q16, {V2, Va}, 3, 0, A::Spiccato),
            L("Bass", "Cellos, basses, bassoons", R::Bass, F::Pulse, q8, {Vc, Cb, Bn}, 3, 0, A::Staccato),
            L("Timpani", "On the strong beats", R::Rhythm, F::Hits, q2, {Ti}, 3)}, 0.75f, 0.8f),
        I("Baroque", "Siciliano", "A lilting 6/8 feel: dotted melody over gentle chords.", {
            L("Melody", "Flute and oboe", R::Melody, F::Line, Au, {Fl, Ob}, 2),
            L("Chords", "Strings on the beats", R::Harmony, F::Pulse, q8t, {V2, Va}, 1),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 1)}, 0.3f, 0.5f),
        I("Baroque", "Fugue texture", "The tune in one voice, the others answer it in turn.", {
            L("Subject", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            L("Answer", "Violas answer", R::Counter, F::Line, Au, {Va}, 3),
            L("Answer 2", "Cellos and bassoons", R::Counter, F::Line, Au, {Vc, Bn}, 3, -1),
            L("Bass", "Basses", R::Bass, F::Line, Au, {Cb}, 2)}, 0.6f, 0.6f),
        // ------------------------------------------------ Minimal
        I("Minimal", "Arpeggio bed", "Rolling arpeggios across the orchestra, long notes on top.", {
            L("Top", "Violins I hold the melody", R::Melody, F::Sustain, Au, {V1}, 2),
            L("Arpeggio", "Clarinets and violas in eighths", R::Harmony, F::ArpUpDown, q8, {Cl, Va}, 2),
            L("Harp", "Harp in sixteenths", R::Harmony, F::ArpUp, q16, {Hp}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.5f, 0.6f),
        I("Minimal", "Marimba pulse", "Tuned percussion keeps the motion, strings sustain.", {
            L("Pulse", "Glockenspiel and harp in eighths", R::Harmony, F::Broken, q8, {Gl, Hp}, 2),
            L("Strings", "Violins and violas sustain", R::Pad, F::Sustain, Au, {V1, V2, Va}, 1),
            L("Bass", "Cellos", R::Bass, F::Pulse, q4, {Vc}, 2)}, 0.45f, 0.5f),
        I("Minimal", "Glass", "Repeating broken chords in the winds, a slow bass line.", {
            L("Pattern", "Flutes and clarinets", R::Harmony, F::Broken, q8, {Fl, Cl}, 2),
            L("Pattern 2", "Violins II in sixteenths", R::Harmony, F::Alberti, q16, {V2}, 2),
            L("Melody", "Violins I", R::Melody, F::Sustain, Au, {V1}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.5f, 0.6f),
        I("Minimal", "Breathing chords", "The same chord swells and fades in the strings, nothing else.", {
            L("Chords", "All strings swell", R::Pad, F::Swell, Au, {V1, V2, Va, Vc}, 1),
            L("Bass", "Basses", R::Bass, F::Swell, Au, {Cb}, 1)}, 0.2f, 0.4f),
        I("Minimal", "Clockwork", "Short, precise pizzicato and staccato woodwinds.", {
            L("Melody", "Oboe staccato", R::Melody, F::Line, Au, {Ob}, 2, 0, A::Staccato),
            L("Pizz", "Violins and violas pizzicato in eighths", R::Harmony, F::Broken, q8, {V1, V2, Va}, 2, 0, A::Pizzicato),
            L("Bass", "Cellos and basses pizzicato", R::Bass, F::Pulse, q4, {Vc, Cb}, 2, 0, A::Pizzicato),
            L("Ticks", "Glockenspiel", R::Colour, F::Pulse, q4, {Gl}, 1)}, 0.5f, 0.6f),
        I("Minimal", "Ostinato cells", "Small repeating cells in different instruments, overlapping.", {
            L("Cell 1", "Violins II", R::Harmony, F::Ostinato, q8, {V2}, 2, 0, A::Spiccato),
            L("Cell 2", "Violas", R::Harmony, F::ArpDown, q8, {Va}, 2, 0, A::Spiccato),
            L("Cell 3", "Clarinets", R::Harmony, F::Alberti, q16, {Cl}, 2),
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Bass", "Cellos", R::Bass, F::Pulse, q4, {Vc}, 2)}, 0.55f, 0.7f),
        I("Minimal", "Stillness", "Just a high sustained line and a low drone.", {
            L("High", "Violins I", R::Melody, F::Sustain, Au, {V1}, 1),
            L("Drone", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.1f, 0.2f),
        // ------------------------------------------------ Ballad
        I("Ballad", "String ballad", "Pop-ballad strings: a singing line, held chords, soft bass.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Chords", "Violins II and violas", R::Pad, F::Sustain, Au, {V2, Va}, 1),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 2)}, 0.35f, 0.4f),
        I("Ballad", "Piano-ballad strings", "The strings support a piano part: soft pads and a cello counter-line.", {
            L("Pads", "Violins and violas", R::Pad, F::Swell, Au, {V1, V2, Va}, 1),
            L("Counter", "Cellos", R::Counter, F::Line, Au, {Vc}, 2),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.3f, 0.4f),
        I("Ballad", "Power ballad", "Big strings in octaves, horns pushing, a strong bass.", {
            L("Melody", "Violins I and II in octaves", R::Melody, F::Line, Au, {V1, V2}, 3),
            L("Harmony", "Violas and horns", R::Harmony, F::Sustain, Au, {Va, Hn}, 3),
            L("Bass", "Cellos and basses", R::Bass, F::Pulse, q4, {Vc, Cb}, 3),
            L("Timpani", "On the downbeats", R::Rhythm, F::Hits, Au, {Ti}, 2)}, 0.7f, 0.6f),
        I("Ballad", "Soft pulse", "Strings in gentle eighths under a woodwind tune.", {
            L("Melody", "Flute and clarinet", R::Melody, F::Line, Au, {Fl, Cl}, 2),
            L("Pulse", "Violins II and violas in eighths", R::Harmony, F::Pulse, q8, {V2, Va}, 1),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 1)}, 0.35f, 0.5f),
        I("Ballad", "Cinematic ballad", "Strings bloom under the tune, harp arpeggios, a horn answers.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Answer", "Horn", R::Counter, F::Line, Au, {Hn}, 2),
            L("Harp", "Harp up and down", R::Harmony, F::ArpUpDown, q8, {Hp}, 1),
            L("Strings", "Violins II and violas", R::Pad, F::Swell, Au, {V2, Va}, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.45f, 0.55f),
        I("Ballad", "Unplugged quartet", "A string quartet backing a singer.", {
            L("Violin I", "Answers the singer", R::Counter, F::Line, Au, {V1}, 2),
            L("Violin II", "Held notes", R::Harmony, F::Sustain, Au, {V2}, 1),
            L("Viola", "Held notes", R::Harmony, F::Sustain, Au, {Va}, 1),
            L("Cello", "The bass", R::Bass, F::Sustain, Au, {Vc}, 2)}, 0.3f, 0.4f),
        I("Ballad", "Gospel lift", "Warm brass and strings lift the chorus.", {
            L("Melody", "Violins I and trumpets", R::Melody, F::Line, Au, {V1, Tp}, 3),
            L("Chords", "Horns, trombones, violas", R::Pad, F::Sustain, Au, {Hn, Tb, Va}, 3),
            L("Bass", "Cellos, basses, tuba", R::Bass, F::Sustain, Au, {Vc, Cb, Tu}, 3)}, 0.7f, 0.6f),
        // ------------------------------------------------ Chamber
        I("Chamber", "String quartet", "Four voices, one player each, close and clear.", {
            L("Violin I", "The melody", R::Melody, F::Line, Au, {V1}, 2),
            L("Violin II", "Inner voice", R::Harmony, F::Sustain, Au, {V2}, 2),
            L("Viola", "Inner voice", R::Harmony, F::Sustain, Au, {Va}, 2),
            L("Cello", "The bass", R::Bass, F::Line, Au, {Vc}, 2)}, 0.4f, 0.4f),
        I("Chamber", "Wind quintet", "Flute, oboe, clarinet, horn and bassoon, light and woody.", {
            L("Melody", "Flute", R::Melody, F::Line, Au, {Fl}, 2),
            L("Counter", "Oboe", R::Counter, F::Line, Au, {Ob}, 2),
            L("Harmony", "Clarinet and horn", R::Harmony, F::Sustain, Au, {Cl, Hn}, 2),
            L("Bass", "Bassoon", R::Bass, F::Line, Au, {Bn}, 2)}, 0.4f, 0.4f),
        I("Chamber", "Brass quintet", "Two trumpets, horn, trombone and tuba.", {
            L("Melody", "Trumpet", R::Melody, F::Line, Au, {Tp}, 3),
            L("Harmony", "Horn and trombone", R::Harmony, F::Sustain, Au, {Hn, Tb}, 3),
            L("Bass", "Tuba", R::Bass, F::Line, Au, {Tu}, 3)}, 0.6f, 0.4f),
        I("Chamber", "Harp and flute", "An intimate duo: flute sings, harp arpeggiates.", {
            L("Melody", "Flute", R::Melody, F::Line, Au, {Fl}, 2),
            L("Harp", "Arpeggios", R::Harmony, F::ArpUpDown, q8, {Hp}, 2)}, 0.3f, 0.3f),
        I("Chamber", "Pizzicato strings", "All strings pizzicato, playful and light.", {
            L("Melody", "Violins I pizzicato", R::Melody, F::Line, Au, {V1}, 2, 0, A::Pizzicato),
            L("Chords", "Violins II and violas on the off-beats", R::Harmony, F::Waltz, Au, {V2, Va}, 2, 0, A::Pizzicato),
            L("Bass", "Cellos and basses", R::Bass, F::PizzWalk, q4, {Vc, Cb}, 2, 0, A::Pizzicato)}, 0.45f, 0.5f),
        I("Chamber", "Clarinet and strings", "A clarinet melody over a soft string trio.", {
            L("Melody", "Clarinet", R::Melody, F::Line, Au, {Cl}, 2),
            L("Strings", "Violins II and violas", R::Harmony, F::Sustain, Au, {V2, Va}, 1),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 1)}, 0.3f, 0.4f),
        // ------------------------------------------------ Folk
        I("Folk", "Celtic air", "A flute tune over a drone, harp in broken chords.", {
            L("Melody", "Flute and violins I", R::Melody, F::Line, Au, {Fl, V1}, 2),
            L("Harp", "Broken chords", R::Harmony, F::Broken, q8, {Hp}, 2),
            L("Drone", "Cellos and basses hold the root", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.35f, 0.4f),
        I("Folk", "Village dance", "Fiddles play the tune, oom-pah bass, woodwinds join in.", {
            L("Melody", "Violins I and oboes", R::Melody, F::Line, Au, {V1, Ob}, 3),
            L("Off-beats", "Violins II and violas", R::Harmony, F::Waltz, Au, {V2, Va}, 2, 0, A::Staccato),
            L("Bass", "Cellos and bassoons on the beat", R::Bass, F::March, Au, {Vc, Bn}, 3, 0, A::Staccato)}, 0.65f, 0.6f),
        I("Folk", "Western", "Open fifths, a big horn tune, galloping strings.", {
            L("Melody", "Horns", R::Melody, F::Line, Au, {Hn}, 3),
            L("Gallop", "Violins and violas in triplets", R::Harmony, F::Pulse, q8t, {V1, V2, Va}, 2, 0, A::Spiccato),
            L("Bass", "Cellos and basses", R::Bass, F::March, Au, {Vc, Cb}, 3),
            L("Timpani", "On 1 and 3", R::Rhythm, F::Hits, q2, {Ti}, 2)}, 0.7f, 0.6f),
        I("Folk", "Lullaby", "A soft rocking feel, glockenspiel and harp.", {
            L("Melody", "Flute", R::Melody, F::Line, Au, {Fl}, 1),
            L("Rocking", "Harp", R::Harmony, F::Broken, q8, {Hp}, 1),
            L("Bells", "Glockenspiel", R::Colour, F::Line, Au, {Gl}, 1),
            L("Strings", "Violas and cellos, very soft", R::Pad, F::Sustain, Au, {Va, Vc}, 0)}, 0.15f, 0.4f),
        I("Folk", "Mediterranean", "Plucked strings and a singing oboe over a dance rhythm.", {
            L("Melody", "Oboe", R::Melody, F::Line, Au, {Ob}, 2),
            L("Plucks", "Violins and violas pizzicato", R::Harmony, F::Pulse, q8, {V1, V2, Va}, 2, 0, A::Pizzicato),
            L("Bass", "Cellos and basses", R::Bass, F::PizzWalk, q4, {Vc, Cb}, 2, 0, A::Pizzicato),
            L("Harp", "Harp", R::Harmony, F::Broken, q16, {Hp}, 1)}, 0.5f, 0.6f),
        I("Folk", "Hymn", "Simple and broad: everyone in long chords, the tune on top.", {
            L("Melody", "Violins I, flutes, trumpets", R::Melody, F::Line, Au, {V1, Fl, Tp}, 3),
            L("Chords", "Violas, horns, clarinets", R::Harmony, F::Sustain, Au, {Va, Hn, Cl, V2}, 3),
            L("Bass", "Cellos, basses, trombones", R::Bass, F::Sustain, Au, {Vc, Cb, Tb}, 3)}, 0.55f, 0.7f),
        // ------------------------------------------------ Basics
        I("Basics", "As it is (piano)", "Piano 1 plays your MIDI exactly as you wrote it: same notes, timing, lengths and velocities. Everyone else rests.", {
            L("As it is", "Piano 1 plays exactly what you wrote", R::AsWritten, F::Line, Au, {Pn1}, 2)}, 0.5f, 0.5f),
        // ------------------------------------------------ Horror and tension
        I("Horror", "Creeping dread", "Low strings crawl, high violins hold a thin tremolo, low brass growls under it.", {
            L("High tremolo", "Violins I, very high and soft", R::Pad, F::Tremolo, Au, {V1}, 0, 1, A::Tremolo),
            L("Crawl", "Cellos and basses crawl in slow pulses", R::Bass, F::Pulse, q4, {Vc, Cb}, 1),
            L("Growl", "Trombones and tuba swell underneath", R::Pad, F::Swell, Au, {Tb, Tu}, 1),
            L("Drops", "Timpani, now and then", R::Rhythm, F::Hits, q2, {Ti}, 1)}, 0.3f, 0.3f),
        I("Horror", "Music box", "A fragile tune on celesta and glockenspiel over cold sustained strings.", {
            L("Tune", "Glockenspiel and the first free slot (celesta)", R::Melody, F::Line, Au, {Gl, Fr1}, 1),
            L("Cold", "Violas and cellos hold the chord, no vibrato", R::Pad, F::Sustain, Au, {Va, Vc}, 0),
            L("Bass", "Basses barely there", R::Bass, F::Sustain, Au, {Cb}, 0)}, 0.15f, 0.25f),
        I("Horror", "Stabbing strings", "Short, violent string stabs in odd places, a pounding low drum.", {
            L("Stabs", "All the strings", R::Rhythm, F::Hits, q8, {V1, V2, Va, Vc}, 4, 0, A::Marcato),
            L("Pound", "Bass drum and timpani", R::Rhythm, F::Hits, Au, {Bd, Ti}, 4),
            L("Bass", "Basses", R::Bass, F::Hits, Au, {Cb}, 4)}, 0.9f, 0.5f),
        I("Horror", "Heartbeat", "A low heartbeat pulse, a tense cluster that grows.", {
            L("Heartbeat", "Bass drum and basses", R::Rhythm, F::Pulse, q4, {Bd}, 2),
            L("Low pulse", "Cellos and basses", R::Bass, F::Pulse, q4, {Vc, Cb}, 2, 0, A::Staccato),
            L("Cluster", "Violins and violas swell", R::Pad, F::Swell, Au, {V1, V2, Va}, 1)}, 0.45f, 0.4f),
        I("Horror", "Something is wrong", "Woodwinds trill and flutter, strings shiver.", {
            L("Flutter", "Flutes and clarinets trill", R::Colour, F::Line, Au, {Fl, Cl}, 1, 0, A::Trill),
            L("Shiver", "Violins tremolo", R::Pad, F::Tremolo, Au, {V1, V2}, 1, 0, A::Tremolo),
            L("Bass", "Contrabassoon colour on the bassoons, basses", R::Bass, F::Sustain, Au, {Bn, Cb}, 1)}, 0.4f, 0.45f),
        I("Horror", "Chase in the dark", "Fast low ostinato, brass rips, toms.", {
            L("Ostinato", "Cellos and violas in sixteenths", R::Harmony, F::Ostinato, q16, {Vc, Va}, 3, -1, A::Spiccato),
            L("Rips", "Horns on the strong beats", R::Rhythm, F::Hits, Au, {Hn, Tb}, 4, 0, A::Marcato),
            L("Toms", "Toms and timpani", R::Rhythm, F::Ostinato, q8, {Tm, Ti}, 3),
            L("Bass", "Basses", R::Bass, F::Pulse, q8, {Cb}, 3, 0, A::Spiccato)}, 0.9f, 0.85f),
        // ------------------------------------------------ Fantasy and adventure
        I("Fantasy", "Flying", "Soaring horns and violins, harp glissandi, a bright pulse.", {
            L("Melody", "Horns and violins I", R::Melody, F::Line, Au, {Hn, V1}, 3),
            L("Sparkle", "Harp and piano arpeggios", R::Harmony, F::ArpUpDown, q16, {Hp, Pn1}, 2),
            L("Pulse", "Violins II and violas", R::Harmony, F::Pulse, q8, {V2, Va}, 2, 0, A::Spiccato),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 3),
            L("Bells", "Glockenspiel", R::Colour, F::Line, Au, {Gl}, 1)}, 0.75f, 0.7f),
        I("Fantasy", "Enchanted forest", "Woodwinds weave, strings shimmer, celesta glitters.", {
            L("Melody", "Flute, then the oboe", R::Melody, F::Line, Au, {Fl, Ob}, 2),
            L("Weave", "Clarinets in broken chords", R::Harmony, F::Broken, q8, {Cl}, 1),
            L("Shimmer", "Violins tremolo, softly", R::Pad, F::Tremolo, Au, {V1, V2}, 0, 1, A::Tremolo),
            L("Glitter", "Celesta (free slot 1) and harp", R::Colour, F::ArpUp, q16, {Fr1, Hp}, 1),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 1)}, 0.35f, 0.6f),
        I("Fantasy", "Quest", "A marching adventure: horns lead, snare marches, strings drive.", {
            L("Melody", "Horns and trumpets", R::Melody, F::Line, Au, {Hn, Tp}, 3),
            L("Drive", "Strings in eighths", R::Harmony, F::Pulse, q8, {V1, V2, Va}, 3, 0, A::Spiccato),
            L("March", "Snare and bass drum", R::Rhythm, F::March, Au, {Sn, Bd}, 3),
            L("Bass", "Cellos, basses, tuba", R::Bass, F::March, Au, {Vc, Cb, Tu}, 3)}, 0.8f, 0.7f),
        I("Fantasy", "Kingdom", "Majestic and broad: full brass chords, string runs, cymbals.", {
            L("Melody", "Trumpets and violins I", R::Melody, F::Line, Au, {Tp, V1}, 4),
            L("Brass", "Horns and trombones in chords", R::Harmony, F::Sustain, Au, {Hn, Tb}, 4),
            L("Runs", "Violins II and violas run up", R::Harmony, F::Runs, q16, {V2, Va}, 3),
            L("Bass", "Cellos, basses, tuba", R::Bass, F::Sustain, Au, {Vc, Cb, Tu}, 4),
            L("Cymbals", "Cymbals and timpani", R::Rhythm, F::Hits, Au, {Cy, Ti}, 4)}, 0.95f, 0.8f),
        I("Fantasy", "Fairy tale", "A light waltz with woodwinds and pizzicato.", {
            L("Melody", "Oboe and flute", R::Melody, F::Line, Au, {Ob, Fl}, 2),
            L("Waltz", "Violins II and violas on 2 and 3", R::Harmony, F::Waltz, Au, {V2, Va}, 2, 0, A::Pizzicato),
            L("Bass", "Cellos and basses on 1", R::Bass, F::Waltz, Au, {Vc, Cb}, 2, 0, A::Pizzicato),
            L("Harp", "Harp", R::Harmony, F::Broken, q8, {Hp}, 1)}, 0.45f, 0.55f),
        I("Fantasy", "Dragon", "Low brass roars, timpani rolls, strings tremolo.", {
            L("Roar", "Trombones, tuba and horns", R::Melody, F::Line, Au, {Tb, Tu, Hn}, 4, -1, A::Marcato),
            L("Tremolo", "Strings tremolo", R::Pad, F::Tremolo, Au, {V1, V2, Va}, 3, 0, A::Tremolo),
            L("Drums", "Timpani and toms", R::Rhythm, F::Hits, q4, {Ti, Tm}, 4),
            L("Bass", "Cellos and basses", R::Bass, F::Pulse, q8, {Vc, Cb}, 4)}, 0.95f, 0.75f),
        // ------------------------------------------------ Action
        I("Action", "Pursuit", "Relentless sixteenths, brass stabs, a driving kit.", {
            L("Sixteenths", "Violins II and violas", R::Harmony, F::Ostinato, q16, {V2, Va}, 3, 0, A::Spiccato),
            L("Melody", "Horns", R::Melody, F::Line, Au, {Hn}, 4),
            L("Stabs", "Trumpets and trombones", R::Rhythm, F::Hits, q8, {Tp, Tb}, 4, 0, A::Marcato),
            L("Kit", "Bass drum and toms", R::Rhythm, F::Ostinato, q8, {Bd, Tm}, 3),
            L("Bass", "Cellos and basses", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato)}, 0.95f, 0.9f),
        I("Action", "Countdown", "A ticking pulse that tightens: staccato woodwinds, a low drone.", {
            L("Tick", "Clarinets and bassoons", R::Rhythm, F::Pulse, q8, {Cl, Bn}, 2, 0, A::Staccato),
            L("Drone", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2),
            L("Tension", "Violins hold a high note", R::Pad, F::Sustain, Au, {V1}, 1, 1),
            L("Ticking", "Toms, ticking", R::Rhythm, F::Pulse, q8, {Tm}, 1)}, 0.6f, 0.5f),
        I("Action", "Battle", "Everyone fights: brass themes, string runs, drums everywhere.", {
            L("Melody", "Horns, trumpets", R::Melody, F::Line, Au, {Hn, Tp}, 4, 0, A::Marcato),
            L("Runs", "Violins run", R::Harmony, F::Runs, q16, {V1, V2}, 4),
            L("Ostinato", "Violas and cellos", R::Harmony, F::Ostinato, q8, {Va, Vc}, 4, 0, A::Spiccato),
            L("Drums", "Bass drum, toms, cymbals", R::Rhythm, F::Ostinato, q8, {Bd, Tm, Cy}, 4),
            L("Bass", "Basses, tuba, trombones", R::Bass, F::Pulse, q8, {Cb, Tu, Tb}, 4)}, 1.0f, 0.95f),
        I("Action", "Stealth", "Quiet and tight: pizzicato, muted pulses, a ticking hi drum.", {
            L("Pizz", "Violins and violas pizzicato", R::Harmony, F::Pulse, q8, {V1, V2, Va}, 1, 0, A::Pizzicato),
            L("Bass", "Basses walk pizzicato", R::Bass, F::PizzWalk, q4, {Cb, Vc}, 2, 0, A::Pizzicato),
            L("Colour", "Clarinet", R::Melody, F::Line, Au, {Cl}, 1)}, 0.35f, 0.45f),
        I("Action", "Victory lap", "Bright and fast: trumpets on top, everyone in.", {
            L("Melody", "Trumpets and violins", R::Melody, F::Line, Au, {Tp, V1}, 4),
            L("Chords", "Horns and violas", R::Harmony, F::Pulse, q8, {Hn, Va}, 3),
            L("Runs", "Flutes and violins II", R::Harmony, F::Runs, q16, {Fl, V2}, 3),
            L("Drums", "Snare and cymbals", R::Rhythm, F::March, Au, {Sn, Cy}, 3),
            L("Bass", "Cellos, basses, tuba", R::Bass, F::March, Au, {Vc, Cb, Tu}, 3)}, 0.9f, 0.85f),
        // ------------------------------------------------ Latin
        I("Latin", "Tango", "Sharp accents, a dragging bass, a passionate violin.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            L("Accents", "Violas and violins II on the tango rhythm", R::Rhythm, F::Hits, q8, {V2, Va}, 3, 0, A::Marcato),
            L("Bass", "Cellos and basses", R::Bass, F::March, Au, {Vc, Cb}, 3),
            L("Piano", "Piano chords", R::Harmony, F::Hits, q8, {Pn1}, 2)}, 0.7f, 0.6f),
        I("Latin", "Bossa", "Soft guitar-like plucks, a gentle flute, brushed pulse.", {
            L("Melody", "Flute", R::Melody, F::Line, Au, {Fl}, 1),
            L("Plucks", "Harp and the guitar slot", R::Harmony, F::Broken, q8, {Hp, Fr1}, 1),
            L("Bass", "Basses walk", R::Bass, F::PizzWalk, q4, {Cb}, 1, 0, A::Pizzicato),
            L("Pad", "Violas, very soft", R::Pad, F::Sustain, Au, {Va}, 0)}, 0.3f, 0.5f),
        I("Latin", "Fiesta", "Bright brass, clapping rhythms, running woodwinds.", {
            L("Melody", "Trumpets", R::Melody, F::Line, Au, {Tp}, 4),
            L("Runs", "Flutes and clarinets", R::Harmony, F::Runs, q16, {Fl, Cl}, 3),
            L("Rhythm", "Violas and cellos in syncopation", R::Rhythm, F::Hits, q8, {Va, Vc}, 3, 0, A::Staccato),
            L("Drums", "Snare and toms", R::Rhythm, F::Ostinato, q8, {Sn, Tm}, 3),
            L("Bass", "Basses", R::Bass, F::March, Au, {Cb}, 3)}, 0.85f, 0.8f),
        I("Latin", "Snare crescendo", "A slow build: a snare pattern, the tune passed around.", {
            L("Snare", "Snare, all the way", R::Rhythm, F::March, Au, {Sn}, 1),
            L("Melody", "Flute, then the oboe and clarinet", R::Melody, F::Line, Au, {Fl, Ob, Cl}, 2),
            L("Pulse", "Violas and cellos pizzicato", R::Harmony, F::Waltz, Au, {Va, Vc}, 1, 0, A::Pizzicato),
            L("Bass", "Basses", R::Bass, F::Hits, Au, {Cb}, 1, 0, A::Pizzicato)}, 0.4f, 0.45f),
        // ------------------------------------------------ Jazz-orchestral
        I("Jazz", "Big band swing", "Swinging brass stabs, a walking bass, saxophone tune.", {
            L("Melody", "Saxophone (free slot) and trumpets", R::Melody, F::Line, Au, {Fr2, Tp}, 3),
            L("Stabs", "Trombones and horns", R::Rhythm, F::Hits, q8, {Tb, Hn}, 3, 0, A::Marcato),
            L("Walk", "Basses walk", R::Bass, F::PizzWalk, q4, {Cb}, 3, 0, A::Pizzicato),
            L("Piano", "Piano comping", R::Harmony, F::Hits, q8, {Pn1}, 2),
            L("Drums", "Snare and cymbals", R::Rhythm, F::Pulse, q8, {Sn, Cy}, 2)}, 0.7f, 0.65f),
        I("Jazz", "Noir", "Smoky muted trumpet, soft strings, a walking bass.", {
            L("Melody", "Trumpet, softly", R::Melody, F::Line, Au, {Tp}, 1),
            L("Strings", "Violins and violas hold the chord", R::Pad, F::Sustain, Au, {V1, V2, Va}, 1),
            L("Walk", "Basses walk", R::Bass, F::PizzWalk, q4, {Cb}, 2, 0, A::Pizzicato),
            L("Piano", "Piano broken chords", R::Harmony, F::Broken, q8, {Pn1}, 1)}, 0.3f, 0.5f),
        I("Jazz", "Cool strings", "Close string harmony with gentle swing.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Harmony", "Violins II, violas, cellos", R::Harmony, F::Sustain, Au, {V2, Va, Vc}, 2),
            L("Bass", "Basses walk", R::Bass, F::PizzWalk, q4, {Cb}, 2, 0, A::Pizzicato)}, 0.45f, 0.55f),
        // ------------------------------------------------ Ambient
        I("Ambient", "Floating", "Long, slow swells, nothing hurries.", {
            L("Swells", "Violins and violas", R::Pad, F::Swell, Au, {V1, V2, Va}, 1),
            L("Air", "Flutes", R::Pad, F::Sustain, Au, {Fl}, 0, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 0),
            L("Pad", "Synth pad slot", R::Pad, F::Sustain, Au, {Fr1}, 1)}, 0.1f, 0.3f),
        I("Ambient", "Glass", "Bells and piano in slow patterns over a drone.", {
            L("Pattern", "Piano and vibraphone slot", R::Harmony, F::ArpUp, q8, {Pn1, Fr1}, 1),
            L("Bells", "Glockenspiel", R::Colour, F::Line, Au, {Gl}, 0),
            L("Drone", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 0)}, 0.15f, 0.4f),
        I("Ambient", "Breath", "Woodwinds breathe in and out in long chords.", {
            L("Chords", "Flutes, clarinets, bassoons", R::Pad, F::Swell, Au, {Fl, Cl, Bn}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 0)}, 0.15f, 0.35f),
        I("Ambient", "Shimmer", "High tremolo strings and harp harmonics.", {
            L("Shimmer", "Violins tremolo, very high", R::Pad, F::Tremolo, Au, {V1, V2}, 0, 1, A::Tremolo),
            L("Harp", "Harp", R::Harmony, F::ArpUpDown, q16, {Hp}, 0),
            L("Low", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 0)}, 0.2f, 0.45f),
        // ------------------------------------------------ Hybrid
        I("Hybrid", "Pulse machine", "Strings and synth bass lock into a pulse, big drums.", {
            L("Pulse", "Violins and violas in sixteenths", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, 0, A::Spiccato),
            L("Synth bass", "Synth bass slot and basses", R::Bass, F::Pulse, q8, {Fr2, Cb}, 3),
            L("Drums", "Bass drum, toms", R::Rhythm, F::Ostinato, q8, {Bd, Tm}, 3),
            L("Brass", "Horns swell", R::Pad, F::Swell, Au, {Hn}, 3)}, 0.85f, 0.8f),
        I("Hybrid", "Trailer drop", "Silence, then a huge hit on every downbeat.", {
            L("Hit", "Brass, low strings, drums", R::Rhythm, F::Hits, Au, {Hn, Tb, Tu, Vc, Cb, Bd, Ti, Cy}, 4, 0, A::Marcato),
            L("Ring", "Violins hold", R::Pad, F::Sustain, Au, {V1, V2}, 2, 1)}, 0.95f, 0.4f),
        I("Hybrid", "Riser", "Everything climbs: arpeggios get faster, the strings tremolo, the drums roll.", {
            L("Climb", "Violins and violas, arpeggios up", R::Harmony, F::ArpUp, q16, {V1, V2, Va}, 3),
            L("Tremolo", "Cellos", R::Pad, F::Tremolo, Au, {Vc}, 3, 0, A::Tremolo),
            L("Roll", "Toms and cymbals", R::Rhythm, F::Hits, Au, {Tm, Cy}, 3),
            L("Brass", "Horns and trombones swell", R::Pad, F::Swell, Au, {Hn, Tb}, 3)}, 0.85f, 0.85f),
        I("Hybrid", "Dark synth", "A synth pad and low strings, piano notes falling like rain.", {
            L("Pad", "Synth pad slot", R::Pad, F::Sustain, Au, {Fr1}, 2),
            L("Low strings", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2),
            L("Rain", "Piano, high", R::Colour, F::ArpDown, q8, {Pn1}, 1, 1)}, 0.4f, 0.45f),
        // ------------------------------------------------ more Classical, Romantic, Baroque, Minimal, Ballad, Chamber, Trailer, Film
        I("Classical", "Serenade", "Strings only, gentle and singing.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Accompaniment", "Violins II and violas, broken chords", R::Harmony, F::Broken, q8, {V2, Va}, 1),
            L("Bass", "Cellos and basses", R::Bass, F::March, Au, {Vc, Cb}, 2)}, 0.4f, 0.55f),
        I("Classical", "Courtly minuet", "A courtly dance in three: the flute and violins I sing.", {
            L("Melody", "Flute and violins I", R::Melody, F::Line, Au, {Fl, V1}, 2),
            L("Waltz", "Violins II and violas", R::Harmony, F::Waltz, Au, {V2, Va}, 2, 0, A::Staccato),
            L("Bass", "Cellos and bassoons", R::Bass, F::Waltz, Au, {Vc, Bn}, 2)}, 0.5f, 0.55f),
        I("Classical", "Symphony allegro", "Energetic strings, horns holding, woodwinds doubling.", {
            L("Melody", "Violins I and flutes", R::Melody, F::Line, Au, {V1, Fl}, 3),
            L("Drive", "Violins II and violas in eighths", R::Harmony, F::Pulse, q8, {V2, Va}, 3, 0, A::Staccato),
            L("Horns", "Horns hold", R::Pad, F::Sustain, Au, {Hn}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Pulse, q4, {Vc, Cb}, 3)}, 0.75f, 0.75f),
        I("Romantic", "Longing", "Wide, singing cellos, harp, and a soft horn.", {
            L("Melody", "Cellos", R::Melody, F::Line, Au, {Vc}, 3),
            L("Harp", "Harp", R::Harmony, F::ArpUpDown, q8t, {Hp}, 2),
            L("Horn", "Horn holds", R::Pad, F::Swell, Au, {Hn}, 1),
            L("Strings", "Violins and violas", R::Pad, F::Sustain, Au, {V1, V2, Va}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.5f, 0.6f),
        I("Romantic", "Passion", "Everything sings at once, strings in octaves.", {
            L("Melody", "Violins in octaves", R::Melody, F::Line, Au, {V1, V2}, 4),
            L("Harmony", "Horns and violas", R::Harmony, F::Sustain, Au, {Hn, Va}, 3),
            L("Arpeggios", "Harp and piano", R::Harmony, F::ArpUpDown, q8t, {Hp, Pn1}, 3),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 3)}, 0.85f, 0.75f),
        I("Baroque", "Concerto grosso", "Busy strings in sixteenths, a solo oboe.", {
            L("Solo", "Oboe", R::Melody, F::Line, Au, {Ob}, 3),
            L("Strings", "Violins in sixteenths", R::Harmony, F::Broken, q16, {V1, V2}, 2, 0, A::Spiccato),
            L("Continuo", "Cellos and harpsichord slot", R::Bass, F::Pulse, q8, {Vc, Fr1}, 2)}, 0.6f, 0.8f),
        I("Baroque", "Air", "A slow, noble line over a walking bass.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Inner", "Violins II and violas", R::Harmony, F::Sustain, Au, {V2, Va}, 1),
            L("Walk", "Cellos and basses walk", R::Bass, F::PizzWalk, q4, {Vc, Cb}, 2)}, 0.35f, 0.55f),
        I("Minimal", "Interlocking", "Two patterns that lock together, slowly changing.", {
            L("Pattern A", "Marimba slot and harp", R::Harmony, F::ArpUp, q8, {Fr1, Hp}, 2),
            L("Pattern B", "Clarinets and violas", R::Harmony, F::Broken, q8, {Cl, Va}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Pulse, q4, {Vc, Cb}, 2)}, 0.5f, 0.75f),
        I("Minimal", "Pulse field", "Even eighths everywhere, the harmony moves underneath.", {
            L("Pulse", "Violins, violas, piano", R::Harmony, F::Pulse, q8, {V1, V2, Va, Pn1}, 2, 0, A::Staccato),
            L("Long", "Horns", R::Pad, F::Sustain, Au, {Hn}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.5f, 0.8f),
        I("Ballad", "Candlelight", "Piano and a single cello, then the strings join.", {
            L("Piano", "Piano broken chords", R::Harmony, F::Broken, q8, {Pn1}, 1),
            L("Melody", "Cello", R::Melody, F::Line, Au, {Vc}, 2),
            L("Strings", "Violins and violas, soft", R::Pad, F::Sustain, Au, {V1, V2, Va}, 0)}, 0.25f, 0.45f),
        I("Ballad", "Power ballad", "Big drums, piano chords, soaring strings.", {
            L("Melody", "Violins and horns", R::Melody, F::Line, Au, {V1, Hn}, 3),
            L("Piano", "Piano pulsing chords", R::Harmony, F::Pulse, q8, {Pn1}, 3),
            L("Strings", "Violins II and violas", R::Pad, F::Sustain, Au, {V2, Va}, 2),
            L("Drums", "Bass drum, snare, cymbals", R::Rhythm, F::Pulse, q4, {Bd, Sn, Cy}, 3),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 3)}, 0.8f, 0.7f),
        I("Chamber", "Wind quintet", "Flute, oboe, clarinet, horn and bassoon, each with a line.", {
            L("Melody", "Flute", R::Melody, F::Line, Au, {Fl}, 2),
            L("Counter", "Oboe", R::Counter, F::Line, Au, {Ob}, 2),
            L("Inner", "Clarinet and horn", R::Harmony, F::Sustain, Au, {Cl, Hn}, 1),
            L("Bass", "Bassoon", R::Bass, F::March, Au, {Bn}, 2, 0, A::Staccato)}, 0.45f, 0.6f),
        I("Chamber", "Piano trio", "Piano, violin and cello in conversation.", {
            L("Piano", "Piano", R::Harmony, F::ArpUpDown, q8, {Pn1}, 2),
            L("Violin", "Violin I", R::Melody, F::Line, Au, {V1}, 2),
            L("Cello", "Cello answers", R::Counter, F::Line, Au, {Vc}, 2)}, 0.45f, 0.6f),
        I("Trailer", "Epic choir", "A choir (free slot 2) and full brass over pounding drums.", {
            L("Choir", "Choir slot sings the chords", R::Harmony, F::Sustain, Au, {Fr2}, 4),
            L("Brass", "Horns and trombones", R::Melody, F::Line, Au, {Hn, Tb}, 4, 0, A::Marcato),
            L("Strings", "Strings ostinato", R::Harmony, F::Ostinato, q8, {V1, V2, Va}, 4, 0, A::Spiccato),
            L("Drums", "Bass drum, toms, timpani, cymbals", R::Rhythm, F::Ostinato, q8, {Bd, Tm, Ti, Cy}, 4),
            L("Bass", "Cellos, basses, tuba", R::Bass, F::Pulse, q8, {Vc, Cb, Tu}, 4)}, 1.0f, 0.9f),
        I("Trailer", "Braams and pulses", "Low brass blasts on each chord, a ticking string pulse.", {
            L("Braams", "Trombones, tuba, horns", R::Pad, F::Hits, q2, {Tb, Tu, Hn}, 4, -1, A::Marcato),
            L("Pulse", "Violas and cellos", R::Harmony, F::Pulse, q16, {Va, Vc}, 3, 0, A::Spiccato),
            L("Drums", "Bass drum and toms", R::Rhythm, F::Hits, Au, {Bd, Tm}, 4)}, 0.9f, 0.7f),
        I("Film", "Spy theme", "Cool brass stabs, a sneaky bass, tremolo strings.", {
            L("Melody", "Trumpets", R::Melody, F::Line, Au, {Tp}, 3, 0, A::Marcato),
            L("Bass", "Basses and cellos walk", R::Bass, F::PizzWalk, q4, {Cb, Vc}, 3, 0, A::Pizzicato),
            L("Tremolo", "Violins", R::Pad, F::Tremolo, Au, {V1, V2}, 2, 0, A::Tremolo),
            L("Stabs", "Horns and trombones", R::Rhythm, F::Hits, q8, {Hn, Tb}, 3, 0, A::Marcato),
            L("Kit", "Snare", R::Rhythm, F::Pulse, q8, {Sn}, 2)}, 0.75f, 0.65f),
        I("Film", "Sunrise", "A slow bloom from a single flute to the full orchestra.", {
            L("Melody", "Flute, then violins", R::Melody, F::Line, Au, {Fl, V1}, 2),
            L("Bloom", "Horns and violas swell", R::Pad, F::Swell, Au, {Hn, Va}, 2),
            L("Harp", "Harp", R::Harmony, F::ArpUp, q8, {Hp}, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.45f, 0.55f),
        I("Film", "Farewell", "Tender strings and piano, a final rise.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Piano", "Piano broken chords", R::Harmony, F::Broken, q8, {Pn1}, 1),
            L("Strings", "Violins II, violas, cellos", R::Pad, F::Sustain, Au, {V2, Va, Vc}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.35f, 0.5f),
        // (0.8: new ideas go at the end, so the numbers saved in your projects stay the same)
        // ------------------------------------------------ duets: a second voice with the melody
        I("Duets", "Duet in thirds", "Flute sings the tune, the clarinet follows a third below; soft strings underneath.", {
            L("Melody", "Flute", R::Melody, F::Line, Au, {Fl}, 2),
            SV("Second voice", "Clarinet, smart: mostly a third below", {Cl}, 1),
            L("Strings", "Violas and cellos hold the chord", R::Pad, F::Sustain, Au, {Va, Vc}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.35f, 0.5f),
        I("Duets", "Sweet sixths", "Violins I and II in sixths, the warmest sound strings can make.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            SV("Second voice", "Violins II, a sixth below", {V2}, 3, 3),
            L("Inner", "Violas, broken chords", R::Harmony, F::Broken, q8, {Va}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.55f, 0.6f),
        I("Duets", "Trumpets in harmony", "Two brass voices: trumpets on the tune, horns a third under it, the strings drive.", {
            L("Melody", "Trumpets", R::Melody, F::Line, Au, {Tp}, 4),
            SV("Second voice", "Horns, a third below", {Hn}, 2, 4),
            L("Drive", "Strings in eighths", R::Harmony, F::Pulse, q8, {V1, V2, Va}, 3, 0, A::Spiccato),
            L("Bass", "Cellos, basses, trombones", R::Bass, F::March, Au, {Vc, Cb, Tb}, 3),
            L("Drums", "Toms and timpani", R::Rhythm, F::Hits, Au, {Tm, Ti}, 3)}, 0.85f, 0.75f),
        I("Duets", "Woodwind duet", "Oboe and flute weave together a sixth apart over pizzicato strings.", {
            L("Melody", "Oboe", R::Melody, F::Line, Au, {Ob}, 2),
            SV("Second voice", "Flute, a sixth above", {Fl}, 5),
            L("Pizz", "Violins and violas pizzicato", R::Harmony, F::Pulse, q8, {V2, Va}, 1, 0, A::Pizzicato),
            L("Bass", "Bassoon and cellos", R::Bass, F::March, Au, {Bn, Vc}, 2, 0, A::Staccato)}, 0.45f, 0.6f),
        I("Duets", "Cello and viola", "The cellos sing, the violas answer a third above; harp underneath.", {
            L("Melody", "Cellos", R::Melody, F::Line, Au, {Vc}, 3),
            SV("Second voice", "Violas, a third above", {Va}, 4),
            L("Harp", "Harp broken chords", R::Harmony, F::Broken, q8, {Hp}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.45f, 0.55f),
        I("Duets", "Trio sonata", "Two violins in close harmony over a walking bass, baroque style.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            SV("Second voice", "Violins II, smart: thirds, sixths, now and then a fourth", {V2}, 1),
            L("Walk", "Cellos walk", R::Bass, F::PizzWalk, q4, {Vc}, 2),
            L("Continuo", "Harpsichord slot", R::Harmony, F::Broken, q8, {Fr1}, 1)}, 0.5f, 0.65f),
        I("Duets", "Fiddles in harmony", "A folk tune on two fiddles a third apart, with a stomping bass.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            SV("Second voice", "Violins II, a third below", {V2}, 6, 3),
            L("Chords", "Violas on the off-beats", R::Harmony, F::Waltz, Au, {Va}, 2, 0, A::Staccato),
            L("Bass", "Cellos and basses", R::Bass, F::March, Au, {Vc, Cb}, 3)}, 0.65f, 0.6f),
        I("Duets", "Mariachi trumpets", "Two trumpets in bright thirds, strings strumming, a dancing bass.", {
            L("Melody", "Trumpets", R::Melody, F::Line, Au, {Tp}, 4),
            SV("Second voice", "Horns, a third below", {Hn}, 6, 4),
            L("Strum", "Violins and violas, short chords", R::Rhythm, F::Hits, q8, {V1, V2, Va}, 3, 0, A::Staccato),
            L("Bass", "Basses", R::Bass, F::Waltz, Au, {Cb, Vc}, 3)}, 0.8f, 0.7f),
        I("Duets", "Sax section", "A saxophone tune with clarinet harmony, piano comping and a walking bass.", {
            L("Melody", "Saxophone slot", R::Melody, F::Line, Au, {Fr2}, 3),
            SV("Second voice", "Clarinet, a third below", {Cl}, 2, 3),
            L("Piano", "Piano comping", R::Harmony, F::Hits, q8, {Pn1}, 2),
            L("Walk", "Basses walk", R::Bass, F::PizzWalk, q4, {Cb}, 3, 0, A::Pizzicato)}, 0.6f, 0.65f),
        I("Duets", "Anthem in harmony", "The big finish: horns and trumpets on the tune, trombones a sixth below, everyone drives.", {
            L("Melody", "Horns and trumpets", R::Melody, F::Line, Au, {Hn, Tp}, 4, 0, A::Marcato),
            SV("Second voice", "Trombones, a sixth below", {Tb}, 3, 4),
            L("Ostinato", "Strings", R::Harmony, F::Ostinato, q8, {V1, V2, Va}, 4, 0, A::Spiccato),
            L("Bass", "Cellos, basses, tuba", R::Bass, F::Pulse, q8, {Vc, Cb, Tu}, 4),
            L("Drums", "Bass drum, toms, cymbals", R::Rhythm, F::Ostinato, q8, {Bd, Tm, Cy}, 4)}, 1.0f, 0.9f),
        I("Duets", "Uneasy seconds", "Two violins a second apart: rubbing, tense, beautiful in a horror scene.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 1),
            SV("Second voice", "Violins II, a second below", {V2}, 10, 1),
            L("Low", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.3f, 0.35f),
        I("Duets", "Open fourths", "Horns a fourth apart: ancient, noble, a little mysterious.", {
            L("Melody", "Horns", R::Melody, F::Line, Au, {Hn}, 3),
            SV("Second voice", "Trombones, a fourth below", {Tb}, 7, 3),
            L("Strings", "Strings hold the chord", R::Pad, F::Swell, Au, {V2, Va, Vc}, 2),
            L("Bass", "Basses and tuba", R::Bass, F::Sustain, Au, {Cb, Tu}, 2)}, 0.55f, 0.5f),
        I("Duets", "Choir in harmony", "The choir sings the tune with a second voice a third below, the orchestra soft behind.", {
            L("Melody", "Choir slot", R::Melody, F::Line, Au, {Fr2}, 3),
            SV("Second voice", "Violas, smart: mostly thirds below", {Va}, 1, 2),
            L("Strings", "Violins, soft", R::Pad, F::Sustain, Au, {V1, V2}, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.5f, 0.5f),
        // ------------------------------------------------ 1.1: with a countermelody (main list)
        I("Romantic", "Tune and countermelody", "Violins sing the tune, cellos answer with a tune of their own, the rest hold the chords.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            L("Countermelody", "Cellos: their own tune against it", R::Countermelody, F::Line, Au, {Vc}, 3),
            L("Harmony", "Violins II and violas hold the chord", R::Pad, F::Sustain, Au, {V2, Va}, 2),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2),
            L("Warmth", "Horns underneath, soft", R::Pad, F::Swell, Au, {Hn}, 1)}, 0.55f, 0.55f),
        I("Classical", "Woodwind dialogue", "The flute has the tune, the clarinet a countermelody, strings accompany lightly.", {
            L("Melody", "Flute", R::Melody, F::Line, Au, {Fl}, 2),
            L("Countermelody", "Clarinet against it", R::Countermelody, F::Line, Au, {Cl}, 2),
            L("Accompaniment", "Violins II and violas: broken chords", R::Harmony, F::Broken, q8, {V2, Va}, 1),
            L("Bass", "Cellos and basses, short", R::Bass, F::March, Au, {Vc, Cb}, 2, 0, A::Pizzicato)}, 0.45f, 0.5f),
        // ------------------------------------------------ 1.1: idea packs
        IP("Dark fairy tale", "Fantasy", "Music box", "Celesta plays the tune like a music box, harp turns slowly, strings whisper.", {
            L("Melody", "Celesta", R::Melody, F::Line, Au, {Fr1, Gl}, 2, 1),
            L("Turning", "Harp arpeggios", R::Harmony, F::ArpUpDown, q8, {Hp}, 1),
            L("Whisper", "Violins II and violas, tremolo, very soft", R::Pad, F::Tremolo, Au, {V2, Va}, 0, 0, A::Tremolo),
            L("Bass", "Cellos pizzicato", R::Bass, F::Sustain, Au, {Vc}, 1, 0, A::Pizzicato)}, 0.25f, 0.4f),
        IP("Dark fairy tale", "Fantasy", "Waltzing pizzicato", "The strings waltz in pizzicato, a bassoon sings a crooked tune.", {
            L("Melody", "Bassoon and clarinet", R::Melody, F::Line, Au, {Bn, Cl}, 2),
            L("Waltz", "Strings: oom-pah-pah, plucked", R::Harmony, F::Waltz, Au, {V1, V2, Va}, 2, 0, A::Pizzicato),
            L("Bass", "Cellos and basses on 1", R::Bass, F::Waltz, Au, {Vc, Cb}, 2, 0, A::Pizzicato),
            L("Sparkle", "Glockenspiel on the top notes", R::Colour, F::Line, Au, {Gl}, 1)}, 0.45f, 0.5f),
        IP("Dark fairy tale", "Fantasy", "Choir of ghosts", "A choir hums the chords, the flute sings low, cellos tremble.", {
            L("Melody", "Flute, low and breathy", R::Melody, F::Line, Au, {Fl}, 1, -1),
            L("Choir", "Choir: oohs on the chord", R::Pad, F::Swell, Au, {Fr2}, 1),
            L("Tremble", "Cellos in tremolo", R::Bass, F::Tremolo, Au, {Vc}, 1, 0, A::Tremolo),
            L("Bells", "Celesta now and then", R::Colour, F::Line, Au, {Fr1}, 0)}, 0.2f, 0.35f),
        IP("Dark fairy tale", "Fantasy", "Haunted carousel", "Glockenspiel and celesta turn the tune, clarinets wheeze the chords, a waltz bass.", {
            L("Melody", "Glockenspiel and celesta", R::Melody, F::Line, Au, {Gl, Fr1}, 2),
            L("Chords", "Clarinets and bassoon", R::Harmony, F::Waltz, Au, {Cl, Bn}, 2, 0, A::Staccato),
            L("Countermelody", "Violas against the tune", R::Countermelody, F::Line, Au, {Va}, 1),
            L("Bass", "Tuba and basses", R::Bass, F::Waltz, Au, {Tu, Cb}, 2, 0, A::Staccato)}, 0.5f, 0.55f),
        IP("Dark fairy tale", "Fantasy", "Witch's march", "Bassoons and tuba march, the flute skips on top, the snare ticks.", {
            L("Melody", "Flute, staccato", R::Melody, F::Line, Au, {Fl}, 2, 0, A::Staccato),
            L("March", "Bassoon and tuba", R::Bass, F::March, Au, {Bn, Tu}, 3, 0, A::Staccato),
            L("Off-beats", "Violas pizzicato", R::Rhythm, F::Hits, q8, {Va}, 2, 0, A::Pizzicato),
            L("Snare", "Snare, light", R::Rhythm, F::Hits, q8, {Sn}, 1)}, 0.55f, 0.5f),
        IP("Epic hybrid", "Hybrid", "Taiko ostinato", "Big drums drive, low strings hammer sixteenths, the brass carries the tune.", {
            L("Melody", "Horns and trombones", R::Melody, F::Line, Au, {Hn, Tb}, 4, 0, A::Marcato),
            L("Ostinato", "Cellos and violas in sixteenths", R::Harmony, F::Ostinato, q16, {Va, Vc}, 3, 0, A::Spiccato),
            L("Bass", "Basses and tuba", R::Bass, F::Pulse, q8, {Cb, Tu}, 3),
            L("Drums", "Toms and bass drum", R::Rhythm, F::Hits, q8, {Tm, Bd}, 4),
            L("Cymbals", "Crashes on the downbeats", R::Rhythm, F::Hits, Au, {Cy}, 3)}, 0.95f, 0.8f),
        IP("Epic hybrid", "Hybrid", "Braams", "Huge low brass chords swell and hit, the strings grind underneath.", {
            L("Braams", "Horns, trombones, tuba: held and swelling", R::Pad, F::Swell, Au, {Hn, Tb, Tu}, 4),
            L("Grind", "Cellos and basses: ostinato", R::Bass, F::Ostinato, q8, {Vc, Cb}, 3, 0, A::Spiccato),
            L("High line", "Violins I hold the top", R::Melody, F::Line, Au, {V1}, 3),
            L("Hits", "Timpani and bass drum", R::Rhythm, F::Hits, Au, {Ti, Bd}, 4)}, 0.9f, 0.6f),
        IP("Epic hybrid", "Hybrid", "Heroic choir", "The choir sings the tune, the brass holds the chords, the drums push.", {
            L("Melody", "Choir and violins I", R::Melody, F::Line, Au, {Fr2, V1}, 4),
            L("Brass", "Horns and trombones", R::Harmony, F::Sustain, Au, {Hn, Tb}, 3),
            L("Ostinato", "Violins II and violas", R::Harmony, F::Ostinato, q8, {V2, Va}, 3, 0, A::Spiccato),
            L("Bass", "Cellos, basses, tuba", R::Bass, F::Pulse, q8, {Vc, Cb, Tu}, 3),
            L("Drums", "Toms, bass drum, cymbals", R::Rhythm, F::Hits, Au, {Tm, Bd, Cy}, 4)}, 1.0f, 0.85f),
        IP("Epic hybrid", "Hybrid", "Rising action", "Strings race up in sixteenths, horns call, the cymbals build.", {
            L("Melody", "Horns", R::Melody, F::Line, Au, {Hn}, 3),
            L("Race", "Violins and violas: arpeggios up", R::Harmony, F::ArpUp, q16, {V1, V2, Va}, 3),
            L("Bass", "Cellos and basses", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato),
            L("Build", "Cymbals and toms", R::Rhythm, F::Hits, q8, {Cy, Tm}, 3)}, 0.85f, 0.8f),
        IP("Golden-age film", "Film", "Lush strings", "Violins in octaves sing the tune, violas and cellos answer with a countermelody, harp and horns glow.", {
            L("Melody", "Violins I and II in octaves", R::Melody, F::Line, Au, {V1, V2}, 3),
            L("Countermelody", "Violas and cellos", R::Countermelody, F::Line, Au, {Va, Vc}, 3),
            L("Harp", "Harp arpeggios", R::Harmony, F::ArpUpDown, q8, {Hp}, 2),
            L("Glow", "Horns and clarinets hold the chord", R::Pad, F::Swell, Au, {Hn, Cl}, 2),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.65f, 0.65f),
        IP("Golden-age film", "Film", "Horn call", "The horns call the tune over trembling strings, timpani underline it.", {
            L("Melody", "Horns", R::Melody, F::Line, Au, {Hn}, 4),
            L("Tremble", "Violins and violas, tremolo", R::Pad, F::Tremolo, Au, {V1, V2, Va}, 2, 0, A::Tremolo),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 3),
            L("Timpani", "Timpani on the strong beats", R::Rhythm, F::Hits, Au, {Ti}, 3)}, 0.7f, 0.55f),
        IP("Golden-age film", "Film", "Sweeping romance", "Violins sweep the tune, the cello sings against it, woodwinds sigh the chords.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            L("Countermelody", "Cellos", R::Countermelody, F::Line, Au, {Vc}, 3),
            L("Sighs", "Flutes, oboes, clarinets", R::Harmony, F::Sustain, Au, {Fl, Ob, Cl}, 2),
            L("Harp", "Harp, broken chords", R::Harmony, F::Broken, q8, {Hp}, 2),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 2)}, 0.6f, 0.65f),
        IP("Golden-age film", "Film", "Main title fanfare", "Trumpets announce the tune, horns harmonise, strings rush in runs, timpani and cymbals.", {
            L("Melody", "Trumpets", R::Melody, F::Line, Au, {Tp}, 4, 0, A::Marcato),
            L("Harmony", "Horns", R::Harmony, F::Sustain, Au, {Hn}, 3),
            L("Runs", "Violins run into each chord", R::Harmony, F::Runs, q16, {V1, V2}, 3),
            L("Bass", "Trombones, tuba, low strings", R::Bass, F::March, Au, {Tb, Tu, Vc, Cb}, 3),
            L("Hits", "Timpani and cymbals", R::Rhythm, F::Hits, Au, {Ti, Cy}, 4)}, 0.95f, 0.8f),
        IP("Golden-age film", "Film", "Swashbuckler", "Flutes and violins dash through the tune, brass stabs, a galloping bass.", {
            L("Melody", "Flutes and violins I", R::Melody, F::Line, Au, {Fl, V1}, 3),
            L("Stabs", "Horns and trumpets", R::Rhythm, F::Hits, Au, {Hn, Tp}, 3, 0, A::Marcato),
            L("Gallop", "Violas and cellos", R::Harmony, F::Ostinato, q8, {Va, Vc}, 3, 0, A::Spiccato),
            L("Bass", "Basses and tuba", R::Bass, F::March, Au, {Cb, Tu}, 3),
            L("Snare", "Snare drum", R::Rhythm, F::Hits, q8, {Sn}, 2)}, 0.85f, 0.75f),
        // ------------------------------------------------ 1.2: rhythm ideas (bass, chords and figures, no tune) and lead
        // ideas (only the tune and its second voice). Put a lead on a rhythm idea: one hand plays each.
        I("Rhythm", "Strings 8ths, accents on 1 and 3", "The string section in staccato eighths, leaning on beats 1 and 3.", {
            L("Eighths", "Violins and violas, staccato eighths", R::Harmony, F::Pulse, q8, {V1, V2, Va}, 3, 0, A::Staccato, 1),   // variation 1: every eighth, accents on the strong beats
            L("Bass", "Cellos and basses with them", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Staccato, 1)}, 0.7f, 0.7f),
        I("Rhythm", "Strings 16ths ostinato", "Spiccato sixteenths in the strings, the low strings in eighths.", {
            L("Ostinato", "Violins and violas, spiccato sixteenths", R::Harmony, F::Ostinato, q16, {V1, V2, Va}, 3, 0, A::Spiccato),
            L("Bass", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato)}, 0.85f, 0.85f),
        I("Rhythm", "Strings held chords", "The strings hold each chord, warm and still.", {
            L("Chords", "Violins and violas hold", R::Pad, F::Sustain, Au, {V1, V2, Va}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.35f, 0.3f),
        I("Rhythm", "Pizzicato walk", "Plucked strings: chords on the beat, a walking bass.", {
            L("Chords", "Violins II and violas pizzicato", R::Harmony, F::Pulse, q4, {V2, Va}, 2, 0, A::Pizzicato),
            L("Bass", "Cellos and basses walk", R::Bass, F::PizzWalk, q4, {Vc, Cb}, 2, 0, A::Pizzicato)}, 0.45f, 0.5f),
        I("Rhythm", "Harp arpeggios", "The harp rolls up and down each chord over soft strings.", {
            L("Harp", "Harp arpeggios", R::Harmony, F::ArpUpDown, q8, {Hp}, 2),
            L("Strings", "Violas and cellos hold", R::Pad, F::Sustain, Au, {Va, Vc}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.35f, 0.5f),
        I("Rhythm", "Piano arpeggios", "Flowing piano arpeggios, the low strings underneath.", {
            L("Piano", "Piano arpeggios", R::Harmony, F::ArpUp, q8, {Pn1}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.4f, 0.55f),
        I("Rhythm", "Brass stabs", "Short, hard brass chords, timpani with them, a marching bass.", {
            L("Stabs", "Horns, trumpets, trombones", R::Rhythm, F::Hits, Au, {Hn, Tp, Tb}, 4, 0, A::Marcato),
            L("Bass", "Tuba and basses", R::Bass, F::March, Au, {Tu, Cb}, 3),
            L("Timpani", "Timpani hits", R::Rhythm, F::Hits, Au, {Ti}, 3)}, 0.9f, 0.6f),
        I("Rhythm", "Epic drive", "Strings and low brass drive eighths, drums underneath.", {
            L("Drive", "Violins II, violas and cellos, spiccato", R::Harmony, F::Ostinato, q8, {V2, Va, Vc}, 4, 0, A::Spiccato),
            L("Bass", "Basses and trombones", R::Bass, F::Pulse, q8, {Cb, Tb}, 4),
            L("Drums", "Bass drum and toms", R::Rhythm, F::Ostinato, q8, {Bd, Tm}, 3),
            L("Timpani", "On the downbeats", R::Rhythm, F::Hits, q2, {Ti}, 3)}, 0.95f, 0.85f),
        I("Rhythm", "Waltz", "Bass on 1, chords on 2 and 3.", {
            L("Chords", "Violins II and violas on 2 and 3", R::Harmony, F::Waltz, Au, {V2, Va}, 2, 0, A::Staccato),
            L("Bass", "Cellos and basses on 1", R::Bass, F::Waltz, Au, {Vc, Cb}, 2)}, 0.45f, 0.5f),
        I("Rhythm", "Alberti", "The classic broken chord: low, high, middle, high.", {
            L("Alberti", "Violas", R::Harmony, F::Alberti, q8, {Va}, 2),
            L("Bass", "Cellos", R::Bass, F::Sustain, Au, {Vc}, 2)}, 0.4f, 0.5f),
        I("Rhythm", "Woodwind chords", "The woodwinds and horns hold the chords, like a chorale.", {
            L("Chords", "Oboes, clarinets, horns", R::Pad, F::Sustain, Au, {Ob, Cl, Hn}, 2),
            L("Bass", "Bassoons and cellos", R::Bass, F::Sustain, Au, {Bn, Vc}, 2)}, 0.35f, 0.35f),
        I("Rhythm", "Tremolo tension", "Trembling strings, the low strings swell, the timpani roll.", {
            L("Tremolo", "Violins and violas tremolo", R::Pad, F::Tremolo, Au, {V1, V2, Va}, 3, 0, A::Tremolo),
            L("Bass", "Cellos and basses swell", R::Bass, F::Swell, Au, {Vc, Cb}, 3),
            L("Roll", "Timpani", R::Rhythm, F::Pulse, q16, {Ti}, 2)}, 0.75f, 0.6f),
        I("Rhythm", "March", "Chords on the beat, a marching bass and snare.", {
            L("Chords", "Violins II, violas, horns", R::Harmony, F::Pulse, q4, {V2, Va, Hn}, 3, 0, A::Staccato),
            L("Bass", "Cellos, basses, tuba", R::Bass, F::March, Au, {Vc, Cb, Tu}, 3),
            L("Snare", "Snare drum", R::Rhythm, F::Hits, q8, {Sn}, 2)}, 0.7f, 0.65f),
        I("Rhythm", "Gentle pulse", "Soft repeated eighths in the inner strings.", {
            L("Pulse", "Violins II and violas", R::Harmony, F::Pulse, q8, {V2, Va}, 1),
            L("Bass", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.3f, 0.5f),
        I("Lead", "Violins lead", "The first violins play your tune.", {
            L("Lead", "Violins I", R::Melody, F::Line, Au, {V1}, 3)}, 0.6f, 0.3f),
        I("Lead", "Violins, violas a 3rd below", "The first violins play your tune, the violas a third under it.", {
            L("Lead", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            SV("Second voice", "Violas, a third below", {Va}, 2, 3)}, 0.6f, 0.35f),
        I("Lead", "Violins, violas a 3rd above", "The first violins play your tune, the violas a third over it.", {
            L("Lead", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            SV("Second voice", "Violas, a third above", {Va}, 4, 3)}, 0.6f, 0.35f),
        I("Lead", "Violins in sixths", "Violins I on the tune, violins II a sixth below: the sweetest sound.", {
            L("Lead", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            SV("Second voice", "Violins II, a sixth below", {V2}, 3, 3)}, 0.55f, 0.35f),
        I("Lead", "Flute and violins", "Flute and first violins together on your tune.", {
            L("Lead", "Flute and violins I", R::Melody, F::Line, Au, {Fl, V1}, 3)}, 0.6f, 0.35f),
        I("Lead", "Violins and cellos in octaves", "The tune in the violins and an octave lower in the cellos.", {
            L("Lead", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            L("Octave", "Cellos, an octave lower", R::Melody, F::Line, Au, {Vc}, 3, -1)}, 0.7f, 0.4f),
        I("Lead", "Cellos lead", "The cellos sing your tune.", {
            L("Lead", "Cellos", R::Melody, F::Line, Au, {Vc}, 3)}, 0.55f, 0.3f),
        I("Lead", "Cellos, violas a 3rd above", "The cellos sing, the violas a third above.", {
            L("Lead", "Cellos", R::Melody, F::Line, Au, {Vc}, 3),
            SV("Second voice", "Violas, a third above", {Va}, 4, 3)}, 0.55f, 0.35f),
        I("Lead", "Horns lead", "The horns play your tune, heroic and warm.", {
            L("Lead", "Horns", R::Melody, F::Line, Au, {Hn}, 3)}, 0.7f, 0.3f),
        I("Lead", "Horns, trombones a 3rd below", "Horns on the tune, trombones a third under.", {
            L("Lead", "Horns", R::Melody, F::Line, Au, {Hn}, 4),
            SV("Second voice", "Trombones, a third below", {Tb}, 2, 4)}, 0.85f, 0.4f),
        I("Lead", "Trumpets lead", "Trumpets announce your tune.", {
            L("Lead", "Trumpets", R::Melody, F::Line, Au, {Tp}, 4)}, 0.85f, 0.3f),
        I("Lead", "Oboe lead", "A solo oboe sings your tune.", {
            L("Lead", "Oboe", R::Melody, F::Line, Au, {Ob}, 2)}, 0.4f, 0.25f),
        I("Lead", "Clarinet lead", "A clarinet sings your tune, round and soft.", {
            L("Lead", "Clarinet", R::Melody, F::Line, Au, {Cl}, 2)}, 0.4f, 0.25f),
        I("Lead", "Flute, clarinet a 3rd below", "Flute on your tune, the clarinet mostly a third below.", {
            L("Lead", "Flute", R::Melody, F::Line, Au, {Fl}, 2),
            SV("Second voice", "Clarinet, smart: mostly a third below", {Cl}, 1, 2)}, 0.45f, 0.35f),
        I("Lead", "Piano lead", "The piano plays your tune.", {
            L("Lead", "Piano", R::Melody, F::Line, Au, {Pn1}, 2)}, 0.4f, 0.3f),
        I("Lead", "Violins with glockenspiel", "Violins I on your tune, a glockenspiel sparkling an octave up.", {
            L("Lead", "Violins I", R::Melody, F::Line, Au, {V1}, 3),
            L("Sparkle", "Glockenspiel", R::Colour, F::Line, Au, {Gl}, 2)}, 0.55f, 0.35f),
        I("Percussion", "Big drums ostinato", "Bass drum and toms drive eighths, timpani on the downbeats.", {
            L("Drums", "Bass drum and toms", R::Rhythm, F::Ostinato, q8, {Bd, Tm}, 3),
            L("Timpani", "On the downbeats", R::Rhythm, F::Hits, q2, {Ti}, 3)}, 0.9f, 0.8f),
        I("Percussion", "Snare march", "A marching snare over the bass drum.", {
            L("Snare", "Snare drum", R::Rhythm, F::Hits, q8, {Sn}, 2),
            L("Bass drum", "On the beat", R::Rhythm, F::March, Au, {Bd}, 2)}, 0.65f, 0.6f),
        I("Percussion", "Epic hits", "Bass drum, timpani and cymbals hit together on the chord changes.", {
            L("Hits", "Bass drum, timpani, cymbals", R::Rhythm, F::Hits, Au, {Bd, Ti, Cy}, 4, 0, A::Marcato)}, 0.95f, 0.4f),
        I("Percussion", "Tribal toms", "Toms in sixteenths, the bass drum on the beat.", {
            L("Toms", "Toms", R::Rhythm, F::Ostinato, q16, {Tm}, 3),
            L("Bass drum", "On the beat", R::Rhythm, F::Pulse, q4, {Bd}, 3)}, 0.9f, 0.85f),
        I("Percussion", "Timpani pulse", "The timpani on every beat, on the root of the chord.", {
            L("Timpani", "Timpani", R::Rhythm, F::Pulse, q4, {Ti}, 2)}, 0.6f, 0.5f),
        I("Percussion", "Timpani rolls", "Timpani rolls under each chord, soft and dark.", {
            L("Timpani", "Timpani rolls", R::Rhythm, F::Pulse, q16, {Ti}, 1)}, 0.5f, 0.6f),
        I("Percussion", "Soft timpani", "A soft timpani note on each chord change.", {
            L("Timpani", "Timpani", R::Rhythm, F::Hits, Au, {Ti}, 1)}, 0.3f, 0.3f),
        I("Percussion", "Cymbal crashes", "A cymbal crash on each new chord.", {
            L("Cymbals", "Cymbals", R::Rhythm, F::Hits, Au, {Cy}, 3)}, 0.8f, 0.3f),
        // ------------------------------------------------ 1.2: modern scoring (variation numbers: Pulse 2 = the gallop
        // x.xx, Pulse 7 = off the beat, Pulse 17 = accents on the "and"; Hits 5 = 3+3+2, 3 = 1 and the "and" of 2,
        // 13 = 3+2+2+1, 24 = pushing; the toms move low, mid and high)
        I("Rhythm", "Gallop ostinato", "The modern film gallop: strings in sixteenths, long-short-short, low strings with them.", {
            L("Gallop", "Violins and violas, spiccato x.xx", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, 0, A::Spiccato, 2),
            L("Bass", "Cellos and basses, the same gallop", R::Bass, F::Pulse, q16, {Vc, Cb}, 3, 0, A::Spiccato, 2)}, 0.85f, 0.85f),
        I("Rhythm", "Syncopated stabs 3+3+2", "Short chords on 1, the and of 2 and 4: the rhythm of modern action music.", {
            L("Stabs", "Strings and horns, marcato 3+3+2", R::Harmony, F::Hits, q8, {V1, V2, Va, Hn}, 4, 0, A::Marcato, 5),
            L("Bass", "Cellos, basses, trombones with them", R::Bass, F::Hits, q8, {Vc, Cb, Tb}, 4, 0, A::Marcato, 5)}, 0.9f, 0.6f),
        I("Rhythm", "Low strings ostinato", "Cellos churn sixteenths under everything, basses on the eighths.", {
            L("Ostinato", "Cellos, spiccato sixteenths", R::Harmony, F::Ostinato, q16, {Vc}, 3, 0, A::Spiccato, 4),
            L("Bass", "Basses, eighths", R::Bass, F::Pulse, q8, {Cb}, 3, 0, A::Spiccato, 1)}, 0.8f, 0.8f),
        I("Rhythm", "Offbeat pulse", "Spiccato eighths that skip the downbeat: restless, modern tension.", {
            L("Pulse", "Violins II and violas off the beat", R::Harmony, F::Pulse, q8, {V2, Va}, 2, 0, A::Spiccato, 7),
            L("Bass", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.6f, 0.55f),
        I("Rhythm", "16ths, accents on the and", "Running sixteenths leaning on the off-beats, the low strings in eighths.", {
            L("Sixteenths", "Violins and violas, spiccato", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, 0, A::Spiccato, 17),
            L("Bass", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato, 1)}, 0.85f, 0.85f),
        I("Rhythm", "Minimal piano arpeggios", "Repeating piano arpeggios in the minimalist style, soft strings under them.", {
            L("Piano", "Piano, up and down", R::Harmony, F::ArpUpDown, q8, {Pn1}, 2),
            L("Strings", "Violas and cellos hold, softly", R::Pad, F::Sustain, Au, {Va, Vc}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.4f, 0.6f),
        I("Rhythm", "Felt piano and strings", "Intimate broken chords on the piano over a hush of strings.", {
            L("Piano", "Piano, broken chords, soft", R::Harmony, F::Broken, q8, {Pn1}, 1),
            L("Strings", "Violins II and violas", R::Pad, F::Sustain, Au, {V2, Va}, 1),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 1)}, 0.25f, 0.45f),
        I("Rhythm", "Hybrid pulse", "A synth pad and synth bass with a string gallop on top.", {
            L("Pad", "Synth pad slot", R::Pad, F::Sustain, Au, {Fr1}, 2),
            L("Gallop", "Violins II and violas, spiccato x.xx", R::Harmony, F::Pulse, q16, {V2, Va}, 3, 0, A::Spiccato, 2),
            L("Synth bass", "Synth bass slot and basses, eighths", R::Bass, F::Pulse, q8, {Fr2, Cb}, 3, 0, A::Auto, 1)}, 0.8f, 0.75f),
        I("Rhythm", "Brass gallop", "Horns in the gallop rhythm, trombones and tuba on the bass.", {
            L("Gallop", "Horns, staccato x.xx", R::Harmony, F::Pulse, q16, {Hn}, 3, 0, A::Staccato, 2),
            L("Bass", "Trombones and tuba", R::Bass, F::Pulse, q8, {Tb, Tu}, 3, 0, A::Staccato, 1)}, 0.85f, 0.7f),
        I("Rhythm", "Ambient swells", "The strings breathe in and out on each chord, a harp shimmering.", {
            L("Swells", "Violins and violas swell", R::Pad, F::Swell, Au, {V1, V2, Va}, 1),
            L("Harp", "Harp, slow arpeggios", R::Harmony, F::ArpUp, q8, {Hp}, 1),
            L("Bass", "Cellos and basses swell", R::Bass, F::Swell, Au, {Vc, Cb}, 1)}, 0.25f, 0.4f),
        I("Rhythm", "Plucked ostinato", "Pizzicato strings and harp weave a quiet, clockwork pattern.", {
            L("Pizz", "Violins pizzicato ostinato", R::Harmony, F::Ostinato, q8, {V1, V2}, 2, 0, A::Pizzicato, 6),
            L("Harp", "Harp, broken chords", R::Harmony, F::Broken, q16, {Hp}, 1),
            L("Bass", "Basses pizzicato", R::Bass, F::Pulse, q4, {Cb}, 2, 0, A::Pizzicato, 1)}, 0.45f, 0.65f),
        I("Lead", "Strings unison, huge", "Violins and violas together on your tune, the cellos an octave lower.", {
            L("Lead", "Violins and violas", R::Melody, F::Line, Au, {V1, V2, Va}, 4),
            L("Octave", "Cellos, an octave lower", R::Melody, F::Line, Au, {Vc}, 4, -1)}, 0.9f, 0.45f),
        I("Lead", "Horns, trombones an octave below", "The horns on your tune, trombones doubling it an octave lower: the epic sound.", {
            L("Lead", "Horns", R::Melody, F::Line, Au, {Hn}, 4),
            L("Octave", "Trombones, an octave lower", R::Melody, F::Line, Au, {Tb}, 4, -1)}, 0.9f, 0.4f),
        I("Lead", "Solo cello, intimate", "One soft cello voice on your tune.", {
            L("Lead", "Cellos, soft", R::Melody, F::Line, Au, {Vc}, 1)}, 0.3f, 0.25f),
        I("Lead", "Piano, viola a 3rd below", "Piano on your tune, a viola singing a third under it.", {
            L("Lead", "Piano", R::Melody, F::Line, Au, {Pn1}, 1),
            SV("Second voice", "Violas, a third below", {Va}, 2, 1)}, 0.3f, 0.35f),
        I("Lead", "Trumpets, horns a 5th below", "Trumpets on your tune, horns a fifth under: open, heroic.", {
            L("Lead", "Trumpets", R::Melody, F::Line, Au, {Tp}, 4),
            SV("Second voice", "Horns, a fifth below", {Hn}, 8, 4)}, 0.9f, 0.4f),
        I("Lead", "Woodwinds in octaves", "Flute on your tune, clarinet an octave lower.", {
            L("Lead", "Flute", R::Melody, F::Line, Au, {Fl}, 2),
            L("Octave", "Clarinet, an octave lower", R::Melody, F::Line, Au, {Cl}, 2, -1)}, 0.45f, 0.35f),
        I("Percussion", "Toms groove", "The toms carry the groove, low to high; a 3+3+2 kick under it.", {
            L("Toms", "Toms, eighths", R::Rhythm, F::Ostinato, q8, {Tm}, 3, 0, A::Auto, 1),
            L("Kick", "Bass drum, 3+3+2", R::Rhythm, F::Hits, q8, {Bd}, 3, 0, A::Auto, 5)}, 0.8f, 0.7f),
        I("Percussion", "Taiko hits 3+3+2", "Big drums and toms together on 1, the and of 2 and 4.", {
            L("Hits", "Bass drum and toms, 3+3+2", R::Rhythm, F::Hits, q8, {Bd, Tm}, 4, 0, A::Auto, 5),
            L("Cymbals", "On the downbeat", R::Rhythm, F::Hits, Au, {Cy}, 3)}, 0.95f, 0.5f),
        I("Percussion", "Low toms heartbeat", "Two low beats, a pause: a heartbeat in the toms and kick.", {
            L("Heartbeat", "Bass drum and toms", R::Rhythm, F::Hits, q8, {Bd, Tm}, 2, 0, A::Auto, 10)}, 0.5f, 0.35f),
        I("Percussion", "Sparse toms", "A few toms on 1 and the and of 2, lots of space.", {
            L("Toms", "Toms", R::Rhythm, F::Hits, q8, {Tm}, 2, 0, A::Auto, 3),
            L("Kick", "Bass drum on 1", R::Rhythm, F::Hits, Au, {Bd}, 2)}, 0.45f, 0.3f),
        I("Percussion", "Toms and timpani build", "Toms in eighths and the timpani pulsing: tension that grows.", {
            L("Toms", "Toms", R::Rhythm, F::Ostinato, q8, {Tm}, 3, 0, A::Auto, 3),
            L("Timpani", "Timpani on the beat", R::Rhythm, F::Pulse, q4, {Ti}, 3)}, 0.8f, 0.7f),
        I("Percussion", "Epic toms and cymbals", "Toms everywhere, the kick on the beat, crashes on the big moments.", {
            L("Toms", "Toms", R::Rhythm, F::Ostinato, q16, {Tm}, 4),
            L("Kick", "Bass drum on the beat", R::Rhythm, F::Pulse, q4, {Bd}, 4),
            L("Cymbals", "Cymbals", R::Rhythm, F::Hits, Au, {Cy}, 3)}, 0.95f, 0.85f),
        I("Modern", "Modern epic", "Horns on the tune over a string gallop, toms and a 3+3+2 kick.", {
            L("Melody", "Horns", R::Melody, F::Line, Au, {Hn}, 4),
            L("Gallop", "Violins and violas, spiccato x.xx", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, 0, A::Spiccato, 2),
            L("Bass", "Cellos and basses, the gallop", R::Bass, F::Pulse, q16, {Vc, Cb}, 3, 0, A::Spiccato, 2),
            L("Toms", "Toms", R::Rhythm, F::Ostinato, q8, {Tm}, 3, 0, A::Auto, 1),
            L("Kick", "Bass drum, 3+3+2", R::Rhythm, F::Hits, q8, {Bd}, 3, 0, A::Auto, 5)}, 0.95f, 0.85f),
        I("Modern", "Minimal piano and strings", "Violins sing over repeating piano arpeggios, soft strings under them.", {
            L("Melody", "Violins I", R::Melody, F::Line, Au, {V1}, 2),
            L("Piano", "Piano arpeggios", R::Harmony, F::ArpUpDown, q8, {Pn1}, 2),
            L("Strings", "Violas and cellos hold", R::Pad, F::Sustain, Au, {Va, Vc}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.4f, 0.6f),
        I("Modern", "Dark pulse thriller", "Cellos on the tune, off-beat spiccato and sparse toms: suspense.", {
            L("Melody", "Cellos", R::Melody, F::Line, Au, {Vc}, 2),
            L("Pulse", "Violins II and violas off the beat", R::Harmony, F::Pulse, q8, {V2, Va}, 2, 0, A::Spiccato, 7),
            L("Bass", "Basses, eighths", R::Bass, F::Pulse, q8, {Cb}, 2, 0, A::Spiccato, 1),
            L("Toms", "Sparse toms", R::Rhythm, F::Hits, q8, {Tm}, 2, 0, A::Auto, 3)}, 0.6f, 0.55f),
        I("Modern", "Hybrid action", "Horns on the tune, strings in sixteenths, synth bass, toms and a syncopated kick.", {
            L("Melody", "Horns", R::Melody, F::Line, Au, {Hn}, 4),
            L("Strings", "Violins and violas, spiccato sixteenths", R::Harmony, F::Ostinato, q16, {V1, V2, Va}, 3, 0, A::Spiccato),
            L("Synth bass", "Synth bass slot and basses", R::Bass, F::Pulse, q8, {Fr2, Cb}, 3, 0, A::Auto, 1),
            L("Toms", "Toms", R::Rhythm, F::Ostinato, q8, {Tm}, 3),
            L("Kick", "Bass drum, 3+3+2", R::Rhythm, F::Hits, q8, {Bd}, 4, 0, A::Auto, 5)}, 0.95f, 0.9f),
        I("Modern", "Syncopated brass and strings", "Trumpets on the tune, horns and trombones stab 3+3+2, a string gallop under it.", {
            L("Melody", "Trumpets", R::Melody, F::Line, Au, {Tp}, 4),
            L("Stabs", "Horns and trombones, 3+3+2", R::Rhythm, F::Hits, q8, {Hn, Tb}, 4, 0, A::Marcato, 5),
            L("Gallop", "Violins II and violas", R::Harmony, F::Pulse, q16, {V2, Va}, 3, 0, A::Spiccato, 2),
            L("Bass", "Cellos and basses, 3+3+2", R::Bass, F::Hits, q8, {Vc, Cb}, 4, 0, A::Marcato, 5),
            L("Toms", "Toms, 3+3+2", R::Rhythm, F::Hits, q8, {Tm}, 3, 0, A::Auto, 5)}, 0.95f, 0.7f),
        I("Modern", "Emotional build", "Violins on the tune, piano broken chords, horns swelling, a soft timpani pulse.", {
            L("Melody", "Violins I and II", R::Melody, F::Line, Au, {V1, V2}, 3),
            L("Piano", "Piano broken chords", R::Harmony, F::Broken, q8, {Pn1}, 2),
            L("Horns", "Horns swell", R::Pad, F::Swell, Au, {Hn}, 2),
            L("Bass", "Cellos and basses", R::Bass, F::Sustain, Au, {Vc, Cb}, 2),
            L("Timpani", "A soft pulse", R::Rhythm, F::Pulse, q4, {Ti}, 1)}, 0.6f, 0.6f),
        I("Modern", "Ambient wash", "A soft flute over swelling strings and a shimmering harp.", {
            L("Melody", "Flute, soft", R::Melody, F::Line, Au, {Fl}, 1),
            L("Swells", "Violins and violas swell", R::Pad, F::Swell, Au, {V1, V2, Va}, 1),
            L("Harp", "Harp arpeggios", R::Harmony, F::ArpUpDown, q8, {Hp}, 1),
            L("Bass", "Basses swell", R::Bass, F::Swell, Au, {Cb}, 1)}, 0.25f, 0.45f),
        I("Modern", "Pizzicato mystery", "A clarinet tune over a clockwork of pizzicato and harp, a few low toms.", {
            L("Melody", "Clarinet", R::Melody, F::Line, Au, {Cl}, 2),
            L("Pizz", "Violins pizzicato ostinato", R::Harmony, F::Ostinato, q8, {V1, V2}, 2, 0, A::Pizzicato, 6),
            L("Harp", "Harp", R::Harmony, F::Broken, q16, {Hp}, 1),
            L("Bass", "Basses walk, pizzicato", R::Bass, F::PizzWalk, q4, {Cb}, 2, 0, A::Pizzicato),
            L("Toms", "Low toms, sparse", R::Rhythm, F::Hits, q8, {Tm}, 1, 0, A::Auto, 3)}, 0.45f, 0.6f),
        // ------------------------------------------------ 1.2: world rhythms on the strings (world numbers: Arrange.cpp kWorld)
        I("Rhythm", "Strings: cinquillo (Cuba)", "The Cuban cinquillo in the strings, long-short-long, the low strings on the tresillo.", {
            LW("Cinquillo", "Violins and violas, spiccato cinquillo", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, A::Spiccato, 1),
            L("Tresillo", "Cellos and basses, 3+3+2", R::Bass, F::Hits, q8, {Vc, Cb}, 3, 0, A::Marcato, 5)}, 0.75f, 0.6f),
        I("Rhythm", "Strings: son clave (Cuba)", "Short string chords on the son clave, 3-2, the bass on the beat.", {
            LW("Clave", "Violins and violas, marcato on the clave", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 3, A::Marcato, 2),
            L("Bass", "Cellos and basses on 1 and 3", R::Bass, F::March, Au, {Vc, Cb}, 2, 0, A::Staccato)}, 0.65f, 0.5f),
        I("Rhythm", "Pizzicato: bossa nova clave (Brazil)", "Plucked chords on the bossa nova clave over a gentle root and fifth.", {
            LW("Clave", "Violins and violas pizzicato", R::Harmony, F::Pulse, q16, {V1, V2, Va}, 2, A::Pizzicato, 3),
            L("Bass", "Cellos and basses, root and fifth", R::Bass, F::March, Au, {Vc, Cb}, 2, 0, A::Pizzicato)}, 0.45f, 0.5f),
        I("Rhythm", "Strings: maqsum (Arabic)", "The maqsum rhythm, doum-tek-tek-doum-tek, in the strings and the low strings together.", {
            LW("Maqsum", "Violins and violas, staccato", R::Harmony, F::Pulse, q8, {V1, V2, Va}, 3, A::Staccato, 4),
            LW("Bass", "Cellos and basses on the same rhythm", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, A::Staccato, 4)}, 0.7f, 0.55f),
        I("Rhythm", "Strings: 12/8 bell (West Africa)", "A rocking string ostinato on the West African bell pattern, the bass on the beat.", {
            LW("Bell", "Violins and violas, spiccato", R::Harmony, F::Ostinato, q8t, {V1, V2, Va}, 3, A::Spiccato, 5, 5),
            L("Bass", "Cellos and basses on the beat", R::Bass, F::Pulse, q4, {Vc, Cb}, 3, 0, A::Staccato, 1)}, 0.7f, 0.6f),
        I("Rhythm", "Strings: aksak 3+3+3+3+2+2 (Balkans)", "Driving sixteenths grouped the Balkan way, limping and urgent, around a pedal note.", {
            LW("Aksak", "Violins and violas, spiccato", R::Harmony, F::Ostinato, q16, {V1, V2, Va}, 3, A::Spiccato, 6, 22),
            L("Bass", "Cellos and basses, eighths", R::Bass, F::Pulse, q8, {Vc, Cb}, 3, 0, A::Spiccato, 1)}, 0.85f, 0.85f),
        I("Rhythm", "Strings: khanda 5+5+6 (India)", "Sixteenths grouped in fives, as in Indian rhythm, over a held drone.", {
            LW("Khanda", "Violins and violas, spiccato", R::Harmony, F::Ostinato, q16, {V1, V2, Va}, 3, A::Spiccato, 7, 4),
            L("Drone", "Cellos and basses hold the drone", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.75f, 0.8f),
        I("Rhythm", "Strings: buler\xc3\xad" "as (Flamenco)", "Strummed string chords with the flamenco bulerías accents, the bass held.", {
            LW("Bulerias", "Violins and violas, spiccato", R::Harmony, F::Pulse, q8t, {V1, V2, Va}, 3, A::Spiccato, 8),
            L("Bass", "Cellos and basses hold", R::Bass, F::Sustain, Au, {Vc, Cb}, 2)}, 0.75f, 0.7f),
        I("Rhythm", "Violins: gamelan interlock (Bali)", "Violins I and II interlock like a gamelan: one on the beat, one between, a single moving line.", {
            LW("On the beat", "Violins I, on the beat", R::Harmony, F::Ostinato, q16, {V1}, 3, A::Spiccato, 9, 4),
            LW("Between", "Violins II, between", R::Harmony, F::Ostinato, q16, {V2}, 3, A::Spiccato, 10, 13),
            L("Gong", "Violas and cellos hold", R::Pad, F::Sustain, Au, {Va, Vc}, 1),
            L("Bass", "Basses", R::Bass, F::Sustain, Au, {Cb}, 1)}, 0.65f, 0.8f),
        I("Rhythm", "Strings: bai\xc3\xa3o (Brazil)", "The baião from northeast Brazil in the strings, the bass on its dotted rhythm.", {
            LW("Baiao", "Violins II and violas, staccato", R::Harmony, F::Pulse, q16, {V2, Va}, 3, A::Staccato, 11),
            LW("Bass", "Cellos and basses, baião", R::Bass, F::Pulse, q16, {Vc, Cb}, 3, A::Staccato, 11)}, 0.7f, 0.6f),
        I("Rhythm", "Strings: habanera (Cuba)", "Plucked chords on top, the habanera rhythm in the low strings.", {
            L("Chords", "Violins and violas pizzicato on the beat", R::Harmony, F::Pulse, q4, {V1, V2, Va}, 2, 0, A::Pizzicato, 1),
            LW("Habanera", "Cellos and basses, habanera", R::Bass, F::Pulse, q16, {Vc, Cb}, 3, A::Pizzicato, 12)}, 0.5f, 0.5f),
    }))))))))))))));
    return ideas;
}

const std::vector<std::string>& ideaPacks() {
    static const std::vector<std::string> p = {"Dark fairy tale", "Epic hybrid", "Golden-age film"};
    return p;
}
std::vector<std::string> ideaFamilies() {
    return {"Signature", "Basics", "Rhythm", "Lead", "Percussion", "Modern", "Duets", "Film", "Trailer", "Action", "Fantasy", "Horror", "Hybrid", "Classical", "Romantic", "Baroque", "Minimal", "Ambient", "Ballad", "Chamber", "Jazz", "Latin", "Folk",
            "Underscore", "Drama", "Romance", "Inspirational", "Adventure", "Superhero", "War", "Suspense", "Mystery", "Crime", "Sci-fi", "Games", "Animation", "Comedy", "Holiday", "Western", "Documentary", "Period", "Moving", "Mine"};
}

} // namespace bt

// 1.82.3: building the list takes about 250 KB of stack, and a function holding it takes that room every time it's called,
// even once the list exists. Logic's audio threads have 512 KB (it crashed Logic). So builtInIdeas is tiny: the list is built
// once on a thread of its own with 16 MB (Batuta asks for it when it opens, before any audio).
#if defined(__APPLE__) || defined(__linux__)
#include <pthread.h>
#endif
namespace bt {
const std::vector<Idea>& builtInIdeas() {
    static const std::vector<Idea>* ideas = [] {
        const std::vector<Idea>* out = nullptr;
#if defined(__APPLE__) || defined(__linux__)
        pthread_attr_t a; pthread_attr_init(&a); pthread_attr_setstacksize(&a, 16u << 20);
        pthread_t t;
        auto run = [](void* o) -> void* { *(const std::vector<Idea>**) o = &builtInIdeasBuild(); return nullptr; };
        if (pthread_create(&t, &a, run, &out) == 0) pthread_join(t, nullptr);
        pthread_attr_destroy(&a);
#endif
        if (out == nullptr) out = &builtInIdeasBuild();
        return out;
    }();
    return *ideas;
}
}   // namespace bt

