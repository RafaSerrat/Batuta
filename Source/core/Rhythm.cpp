// 1.74: Find the rhythm. A quantize that works out, beat by beat, what you meant to play: quarters, 8ths, 16ths, 32nds,
// 8th triplets, 16th triplets or quarter triplets, mixed in one phrase. Each beat is fitted against every grid; a grid
// costs more the busier it is, and changing grid between beats costs too (the context: a beat that is clearly in
// triplets makes an unclear one next to it lean to triplets). The best path through the whole phrase wins (dynamic
// programming). Playing early (slow sample attacks make people play ahead) or late is found and taken out first, for the
// whole phrase and then bar by bar (slow drift). Lengths go to the grid of the beat where the note ends.
#include "Music.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace bt {
namespace {

struct Div { int n; float cost; int fam; };   // points per segment; how busy; 0 plain, 1 straight, 2 triplet
// a quarter-note segment (simple meters)
const Div kSimple[6] = {{1, 0.0f, 0}, {2, 0.6f, 1}, {4, 1.4f, 1}, {3, 1.5f, 2}, {6, 2.8f, 2}, {8, 3.2f, 1}};
// a dotted-quarter segment (6/8, 9/8, 12/8): its 8ths are the plain grid, duplets are the odd ones
const Div kCompound[6] = {{1, 0.0f, 0}, {3, 0.6f, 1}, {6, 1.4f, 1}, {2, 1.7f, 2}, {4, 2.8f, 2}, {12, 3.2f, 1}};
constexpr int kQT = 6;          // the extra state: a quarter-note triplet over two quarter segments
constexpr int kStates = 7;
constexpr float kQTCost = 2.2f;

// tuned on thousands of played phrases (Tests: checks174): 99.6% of starts right with 10 ms of spread, 98% with 15 ms
constexpr float gT1 = 0.35f, gT2 = 0.6f, gSig = 0.030f, gSigMax = 0.06f, gFast = 40.0f;
double gSecPerBeat = 0.5;
// a grid too fast to play at this tempo costs more (a step under 70 ms)
double fastCost(double step) { const double sec = step * gSecPerBeat; return sec < 0.07 ? (0.07 - sec) * gFast : 0.0; }
struct Seg { double a = 0, L = 1; int bar = 0; bool compound = false; bool qtOk = false; };

int famOf(int s, bool compound) { if (s == kQT) return 2; return (compound ? kCompound : kSimple)[s].fam; }
float trans(int p, int s, bool compound) {
    if (p < 0 || p == s) return 0.0f;
    const int a = famOf(p, compound), b = famOf(s, compound);
    if (a == 0 || b == 0) return 0.15f;
    return a == b ? gT1 : gT2;
}

std::vector<Seg> segments(const Song& s, double until) {
    std::vector<Seg> v;
    const int bars = std::max(s.bars, 1);
    for (int b = 0; ; ++b) {
        const double a = s.barStart(std::min(b, bars)) + (b > bars ? (b - bars) * s.barLen(bars - 1) : 0.0);
        if (a > until + 4) break;
        const int bb = std::min(b, bars - 1);
        const int num = s.numAt(bb), den = s.denAt(bb);
        const double len = s.barLen(bb);
        const bool comp = den == 8 && num % 3 == 0 && num >= 6;
        double L = comp ? 1.5 : 1.0;
        if (!comp && std::abs(len / L - std::round(len / L)) > 1e-6) L = 0.5;
        const int k = std::max(1, (int) std::lround(len / L));
        for (int i = 0; i < k; ++i) {
            Seg g; g.a = a + i * L; g.L = L; g.bar = b; g.compound = comp;
            g.qtOk = !comp && L == 1.0 && i % 2 == 0 && i + 1 < k;
            v.push_back(g);
        }
        if (b > bars + 64) break;
    }
    return v;
}

struct Clu { double t = 0; std::vector<int> notes; };   // notes that start together (a chord)

struct Path { double cost = 0; std::vector<int> state; std::vector<double> snapped; };

// fit the clusters `ids` (shifted times u) to n points over [a, a+L)
double fit(const std::vector<int>& ids, const std::vector<double>& u, double a, double L, int n, double sigma, std::vector<double>* out) {
    double c = 0; long last = -1;
    const double step = L / n;
    for (int j : ids) {
        long k = std::lround((u[(size_t) j] - a) / step);
        k = std::clamp(k, 0L, (long) n);
        const double p = a + k * step, d = (u[(size_t) j] - p) / sigma;
        c += 0.5 * d * d;
        if (k == last) c += 6.0;   // two different starts on one point
        last = k;
        if (out) (*out)[(size_t) j] = p;
    }
    return c;
}

Path solve(const std::vector<Seg>& sg, const std::vector<double>& u, double sigma) {
    // clusters into segments: a start a little before a segment belongs to it (it lands on its first point)
    const double w = std::min(0.06, 1.2 * sigma);
    std::vector<std::vector<int>> in(sg.size());
    for (size_t j = 0; j < u.size(); ++j) {
        size_t i = 0;
        while (i + 1 < sg.size() && sg[i + 1].a <= u[j] + w) ++i;
        in[i].push_back((int) j);
    }
    const size_t N = sg.size();
    const double INF = std::numeric_limits<double>::infinity();
    std::vector<std::array<double, kStates>> best(N + 1);
    std::vector<std::array<int, kStates>> from(N + 1), len(N + 1);
    for (auto& r : best) r.fill(INF);
    best[0].fill(0.0);
    for (size_t i = 0; i < N; ++i) {
        const Seg& g = sg[i];
        const auto& D = g.compound ? kCompound : kSimple;
        const bool any = !in[i].empty();
        for (int p = 0; p < kStates; ++p) {
            if (best[i][(size_t) p] == INF) continue;
            for (int s = 0; s < 6; ++s) {
                const double c = best[i][(size_t) p] + fit(in[i], u, g.a, g.L, D[s].n, sigma, nullptr) + (any ? D[s].cost + fastCost(g.L / D[s].n) : 0.0) + trans(p, s, g.compound);
                if (c < best[i + 1][(size_t) s]) { best[i + 1][(size_t) s] = c; from[i + 1][(size_t) s] = p; len[i + 1][(size_t) s] = 1; }
            }
            if (g.qtOk && i + 1 < N) {
                std::vector<int> both = in[i]; both.insert(both.end(), in[i + 1].begin(), in[i + 1].end());
                const bool any2 = !both.empty();
                const double c = best[i][(size_t) p] + fit(both, u, g.a, 2.0, 3, sigma, nullptr) + (any2 ? kQTCost : 0.0f) + trans(p, kQT, false);
                if (c < best[i + 2][kQT]) { best[i + 2][kQT] = c; from[i + 2][kQT] = p; len[i + 2][kQT] = 2; }
            }
        }
    }
    Path P; P.state.assign(N, 0); P.snapped.assign(u.size(), 0.0);
    int s = 0; for (int k = 1; k < kStates; ++k) if (best[N][(size_t) k] < best[N][(size_t) s]) s = k;
    P.cost = best[N][(size_t) s];
    size_t i = N;
    while (i > 0) {
        const int l = len[i][(size_t) s], p = from[i][(size_t) s];
        for (int k = 0; k < l; ++k) P.state[i - 1 - (size_t) k] = s;
        i -= (size_t) l; s = p;
    }
    // the snapped points along the chosen path (a quarter triplet always starts on a segment that may start one)
    for (size_t k = 0; k < N; ++k) {
        const Seg& g = sg[k];
        if (P.state[k] == kQT && g.qtOk) {
            std::vector<int> both = in[k]; if (k + 1 < N) both.insert(both.end(), in[k + 1].begin(), in[k + 1].end());
            fit(both, u, g.a, 2.0, 3, sigma, &P.snapped);
            ++k;
        } else if (P.state[k] != kQT) {
            fit(in[k], u, g.a, g.L, (g.compound ? kCompound : kSimple)[P.state[k]].n, sigma, &P.snapped);
        }
    }
    return P;
}

}   // namespace

RhythmFound findRhythm(const Song& s, const std::vector<double>& starts, const std::vector<double>& ends, bool fixTiming) {
    RhythmFound R;
    const size_t n = starts.size();
    R.starts = starts; R.ends = ends;
    if (n == 0) return R;
    const double bpm = std::clamp(s.bpm, 30.0, 300.0);
    const double perSec = bpm / 60.0;                         // quarters per second
    const double sigma = std::clamp(gSig * perSec, 0.02, (double) gSigMax);
    gSecPerBeat = 1.0 / perSec;
    // chords: starts within 30 ms are one
    std::vector<int> ord(n); for (size_t i = 0; i < n; ++i) ord[i] = (int) i;
    std::sort(ord.begin(), ord.end(), [&] (int a, int b) { return starts[(size_t) a] < starts[(size_t) b]; });
    std::vector<Clu> cl;
    const double tol = 0.030 * perSec;
    for (int i : ord) {
        if (!cl.empty() && starts[(size_t) i] - starts[(size_t) cl.back().notes.front()] < tol) { cl.back().notes.push_back(i); continue; }
        Clu c; c.notes.push_back(i); cl.push_back(c);
    }
    // 1.84.6: a rolled chord is one chord too (your report of 20 Dec 19:23: your chords came in over 150 to 200 ms, a note every
    // 35 ms, so each note was read as its own 16th or triplet and Auto missed). Notes coming in one after another, each within
    // 70 ms of the one before, up to 250 ms in all, and all still held after the last one came in: one chord, on the beat where
    // its last note lands (a roll ends on the beat)
    std::vector<char> rolled(cl.size(), 0);
    if (ends.size() == n) {
        std::vector<Clu> joined;
        for (size_t j = 0; j < cl.size(); ++j) {
            if (!joined.empty()) {
                auto& b = joined.back();
                double first = 1e9, last = -1e9, minEnd = 1e9;
                for (int i : b.notes) { first = std::min(first, starts[(size_t) i]); last = std::max(last, starts[(size_t) i]); minEnd = std::min(minEnd, ends[(size_t) i]); }
                double cFirst = 1e9, cLast = -1e9, cEnd = 1e9;
                for (int i : cl[j].notes) { cFirst = std::min(cFirst, starts[(size_t) i]); cLast = std::max(cLast, starts[(size_t) i]); cEnd = std::min(cEnd, ends[(size_t) i]); }
                const bool near = cFirst - last < 0.070 * perSec, span = cLast - first < 0.250 * perSec;
                const bool held = std::min(minEnd, cEnd) > cLast + 0.120 * perSec;   // everything still sounding a while after the last note came in
                if (near && span && held) { b.notes.insert(b.notes.end(), cl[j].notes.begin(), cl[j].notes.end()); rolled[joined.size() - 1] = 1; continue; }
            }
            joined.push_back(cl[j]);
        }
        rolled.resize(joined.size());
        cl.swap(joined);
    }
    for (size_t j = 0; j < cl.size(); ++j) {
        auto& c = cl[j];
        double t = 0, last = -1e9; for (int i : c.notes) { t += starts[(size_t) i]; last = std::max(last, starts[(size_t) i]); }
        c.t = rolled[j] ? last : t / (double) c.notes.size();
    }
    double until = 0; for (auto& c : cl) until = std::max(until, c.t); for (double e : ends) until = std::max(until, e);
    const auto sg = segments(s, until + 1);
    std::vector<double> raw(cl.size()); for (size_t j = 0; j < cl.size(); ++j) raw[j] = cl[j].t;

    // 1) early or late, for the whole phrase: up to 100 ms early, 60 ms late
    double shift = 0; Path P;
    {
        double bestC = std::numeric_limits<double>::infinity();
        const double lo = fixTiming ? -0.060 * perSec : 0, hi = fixTiming ? 0.140 * perSec : 0;   // 1.84.6: up to 140 ms early (was 100: you play ahead of slow attacks)
        for (double sh = lo; sh <= hi + 1e-9; sh += std::max(0.004, sigma / 6)) {
            std::vector<double> u(raw); for (auto& x : u) x += sh;
            Path q = solve(sg, u, sigma);
            const double c = q.cost + 0.05 * (sh / sigma) * (sh / sigma);
            if (c < bestC) { bestC = c; P = q; shift = sh; }
        }
    }
    // 2) bar by bar (slow drift): what is left over in each bar, smoothed with its neighbours
    std::vector<double> barShift;
    if (fixTiming && cl.size() >= 6) {
        int maxBar = 0; for (auto& g : sg) maxBar = std::max(maxBar, g.bar);
        std::vector<double> sum((size_t) maxBar + 1, 0.0); std::vector<int> cnt((size_t) maxBar + 1, 0);
        auto barOf = [&] (double t) { int b = 0; for (auto& g : sg) if (g.a <= t + 1e-9) b = g.bar; return b; };
        for (size_t j = 0; j < cl.size(); ++j) { const int b = barOf(P.snapped[j]); sum[(size_t) b] += P.snapped[j] - (raw[j] + shift); ++cnt[(size_t) b]; }
        barShift.assign((size_t) maxBar + 1, 0.0);
        for (int b = 0; b <= maxBar; ++b) {
            double sm = 0; int c = 0;
            for (int d = -1; d <= 1; ++d) { const int k = b + d; if (k < 0 || k > maxBar) continue; const int wt = d == 0 ? 2 : 1; sm += sum[(size_t) k] * wt; c += cnt[(size_t) k] * wt; }
            if (c >= 4) barShift[(size_t) b] = std::clamp(sm / c, -1.5 * sigma, 1.5 * sigma);
        }
        std::vector<double> u(raw); for (size_t j = 0; j < u.size(); ++j) u[j] += shift + barShift[(size_t) barOf(raw[j] + shift)];
        Path q = solve(sg, u, sigma);
        if (q.cost < P.cost) P = q; else barShift.clear();
    }
    R.early = shift / perSec;   // seconds; + = you played early

    // the starts
    for (size_t j = 0; j < cl.size(); ++j) for (int i : cl[j].notes) R.starts[(size_t) i] = std::max(0.0, P.snapped[j]);
    // what each segment chose, joined into stretches
    for (size_t k = 0; k < sg.size(); ++k) {
        const int st = P.state[k];
        const int pts = st == kQT ? -3 : (sg[k].compound ? kCompound : kSimple)[st].n;
        if (!R.picks.empty() && R.picks.back().points == pts && std::abs(R.picks.back().to - sg[k].a) < 1e-6) { R.picks.back().to = sg[k].a + sg[k].L; continue; }
        R.picks.push_back({sg[k].a, sg[k].a + sg[k].L, pts, sg[k].compound});
    }
    // which segments actually had starts in them (for the summary)
    for (auto& p : R.picks) for (size_t j = 0; j < cl.size(); ++j) if (P.snapped[j] >= p.from - 1e-6 && P.snapped[j] < p.to - 1e-6) { p.used = true; break; }

    // the lengths: the end goes to the grid of the beat it falls in
    if (ends.size() == n) {
        auto stepAt = [&] (double t, double& a0) -> double {
            for (size_t k = 0; k < sg.size(); ++k) {
                if (t < sg[k].a - 1e-9 || t >= sg[k].a + sg[k].L - 1e-9) continue;
                if (P.state[k] == kQT) {
                    const size_t f = sg[k].qtOk || k == 0 ? k : k - 1;
                    a0 = sg[f].a; return 2.0 / 3.0;
                }
                a0 = sg[k].a; return sg[k].L / (sg[k].compound ? kCompound : kSimple)[P.state[k]].n;
            }
            a0 = 0; return 0.25;
        };
        // the next start of every note (in this group), for legato
        std::vector<double> nextStart(n, -1);
        for (size_t j = 0; j + 1 < cl.size(); ++j) for (int i : cl[j].notes) nextStart[(size_t) i] = P.snapped[j + 1];
        std::vector<double> rawNext(n, -1);
        for (size_t j = 0; j + 1 < cl.size(); ++j) for (int i : cl[j].notes) rawNext[(size_t) i] = raw[j + 1];
        for (size_t i = 0; i < n; ++i) {
            const double st = R.starts[i];
            double a0; const double stepS = stepAt(st, a0);
            const double e = ends[i] + shift;
            double ae; const double stepE = stepAt(std::max(e, st), ae);
            double q = ae + std::round((e - ae) / stepE) * stepE;
            // played almost up to the next note (or over it): legato to it. Clearly let go before it: it stays detached
            if (rawNext[i] >= 0) {
                const double gap = rawNext[i] - ends[i], ioi = std::max(1e-6, rawNext[i] - starts[i]);
                const bool legato = gap < std::min(0.35 * stepE, 0.2 * ioi) + 0.012 * perSec;
                if (legato) q = nextStart[i];
                else if (q > nextStart[i] - stepE / 2 + 1e-9) q = nextStart[i] - stepE / 2;
            }
            if (q < st + stepS / 2 - 1e-6) q = st + stepS / 2;
            R.ends[i] = q;
        }
    }
    for (size_t i = 0; i < n; ++i) if (std::abs(R.starts[i] - starts[i]) > 1e-6) ++R.moved;
    return R;
}

std::string rhythmSays(const RhythmPick& p) {
    if (p.points == -3) return "quarter triplets";
    if (p.compound) switch (p.points) { case 1: return "dotted quarters"; case 3: return "8ths"; case 6: return "16ths"; case 2: return "duplets"; case 4: return "16th duplets"; case 12: return "32nds"; default: return "the grid"; }
    switch (p.points) { case 1: return "quarters"; case 2: return "8ths"; case 4: return "16ths"; case 3: return "8th triplets"; case 6: return "16th triplets"; case 8: return "32nds"; default: return "the grid"; }
}

}   // namespace bt
