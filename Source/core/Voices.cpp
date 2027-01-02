// 1.73: KEEP MY VOICES (your piano part split into its voices, each on an instrument, exactly as you played it)
// and MY PALETTE (how bars sound, saved under a name and used again in any song).
#include "Music.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace bt {

namespace {
bool sourceRole(LineRole r) { return r == LineRole::Melody || r == LineRole::SecondVoice || r == LineRole::Counter || r == LineRole::Harmony || r == LineRole::Pad || r == LineRole::Bass; }
struct Src { SNote n; LineRole role; };
}

// ---------------------------------------------------------------- finding the voices
VoiceSplit findVoices(const Song& s, int a, int b, int want) {
    VoiceSplit v;
    const double t0 = s.barStart(a), t1 = s.barStart(b);
    std::vector<Src> all;
    for (auto& l : s.lines) {
        if (!l.on || l.player >= 0 || !sourceRole(l.role)) continue;
        for (auto& n : l.notes) if (n.start >= t0 - 1e-6 && n.start < t1 - 1e-6) all.push_back({n, l.role});
    }
    if (all.empty()) return v;
    std::sort(all.begin(), all.end(), [] (const Src& x, const Src& y) { return x.n.start < y.n.start - 1e-9 || (std::abs(x.n.start - y.n.start) < 1e-9 && x.n.pitch > y.n.pitch); });
    // onsets together (within a 32nd) are one chord
    std::vector<std::vector<int>> chords;
    for (int i = 0; i < (int) all.size(); ++i) {
        if (chords.empty() || all[(size_t) i].n.start - all[(size_t) chords.back().front()].n.start > 0.07) chords.push_back({});
        chords.back().push_back(i);
    }
    for (auto& c : chords) std::sort(c.begin(), c.end(), [&] (int x, int y) { return all[(size_t) x].n.pitch > all[(size_t) y].n.pitch; });
    // how many voices: the most notes you hold at once (2..6)
    int most = 0;
    for (auto& c : chords) {
        const double at = all[(size_t) c.front()].n.start + 0.02;
        int k = 0; for (auto& x : all) if (x.n.start <= at && x.n.start + x.n.len > at + 0.01) ++k;
        most = std::max(most, k);
    }
    v.found = std::clamp(most, 1, 6);
    const int K = want > 0 ? std::clamp(want, 2, 6) : std::max(2, v.found);
    v.voices = K;
    if (v.found < 2 && want <= 0) { v.voices = 0; return v; }   // one note at a time: nothing to split
    // where each voice usually sits: the chords with K notes, by rank (else every chord, by rank)
    std::vector<double> centre((size_t) K, 0); std::vector<int> cn((size_t) K, 0);
    for (int pass = 0; pass < 2; ++pass) {
        for (auto& c : chords) {
            if (pass == 0 && (int) c.size() != K) continue;
            for (int r = 0; r < (int) c.size() && r < K; ++r) {
                const int vi = (int) c.size() >= K ? r : (r == (int) c.size() - 1 ? K - 1 : r);
                centre[(size_t) vi] += all[(size_t) c[(size_t) r]].n.pitch; cn[(size_t) vi]++;
            }
        }
        bool ok = true; for (int k = 0; k < K; ++k) ok &= cn[(size_t) k] > 0;
        if (ok) break;
    }
    for (int k = 0; k < K; ++k) centre[(size_t) k] = cn[(size_t) k] ? centre[(size_t) k] / cn[(size_t) k] : 84 - k * 10;
    std::vector<double> last = centre, busy((size_t) K, -1e9);
    v.notes.assign((size_t) K, {});
    std::vector<std::map<LineRole, int>> roles((size_t) K);
    for (auto& c : chords) {
        const int m = (int) c.size();
        const double at = all[(size_t) c.front()].n.start;
        if (m >= K) {   // every voice gets a note: the top K-1 in order, the rest go to the lowest voice (or join the nearest)
            for (int r = 0; r < m; ++r) {
                int vi = r < K - 1 ? r : K - 1;
                if (r >= K - 1 && r < m - 1) {   // an inner extra note: the nearest inner voice (divisi)
                    double bd = 1e9; for (int k = 1; k < K - 1; ++k) { const double d = std::abs(all[(size_t) c[(size_t) r]].n.pitch - last[(size_t) k]); if (d < bd) { bd = d; vi = k; } }
                    if (K <= 2) vi = r == m - 1 ? K - 1 : 0;
                }
                if (r == m - 1) vi = K - 1;
                const auto& x = all[(size_t) c[(size_t) r]];
                v.notes[(size_t) vi].push_back(x.n); roles[(size_t) vi][x.role]++;
                last[(size_t) vi] = x.n.pitch; busy[(size_t) vi] = std::max(busy[(size_t) vi], x.n.start + x.n.len);
            }
            continue;
        }
        // fewer notes than voices: the order-keeping choice of voices that moves least (outer voices kept outer)
        std::vector<int> pick((size_t) m), best; double bestCost = 1e18;
        std::vector<int> idx((size_t) K); for (int k = 0; k < K; ++k) idx[(size_t) k] = k;
        std::vector<bool> sel((size_t) K, false); std::fill(sel.begin(), sel.begin() + m, true);
        std::sort(sel.begin(), sel.end(), std::greater<bool>());
        do {
            std::vector<int> vs; for (int k = 0; k < K; ++k) if (sel[(size_t) k]) vs.push_back(k);
            double cost = 0;
            for (int r = 0; r < m; ++r) {
                const int vi = vs[(size_t) r]; const int p = all[(size_t) c[(size_t) r]].n.pitch;
                cost += std::abs(p - last[(size_t) vi]) + 0.5 * std::abs(p - centre[(size_t) vi]);
                if (busy[(size_t) vi] > at + 0.12) cost += 14;   // that voice still holds a note
            }
            if (vs.front() != 0) cost += m >= 1 && all[(size_t) c.front()].n.pitch >= centre[0] - 3 ? 10 : 2;
            if (m >= 2 && vs.back() != K - 1) cost += 10;
            if (cost < bestCost) { bestCost = cost; best = vs; }
        } while (std::prev_permutation(sel.begin(), sel.end()));
        for (int r = 0; r < m; ++r) {
            const int vi = best[(size_t) r]; const auto& x = all[(size_t) c[(size_t) r]];
            v.notes[(size_t) vi].push_back(x.n); roles[(size_t) vi][x.role]++;
            last[(size_t) vi] = x.n.pitch; busy[(size_t) vi] = std::max(busy[(size_t) vi], x.n.start + x.n.len);
        }
    }
    // what each voice is: the top one the tune (if your tune was there), the lowest the bass (if your bass was), the rest harmony
    bool hadTune = false, hadBass = false;
    for (auto& x : all) { hadTune |= x.role == LineRole::Melody; hadBass |= x.role == LineRole::Bass; }
    v.roles.assign((size_t) K, LineRole::Harmony);
    if (hadTune && roles[0][LineRole::Melody] > 0) v.roles[0] = LineRole::Melody;
    if (hadBass && roles[(size_t) K - 1][LineRole::Bass] > 0) v.roles[(size_t) K - 1] = LineRole::Bass;
    for (int k = 0; k < K; ++k) {
        int lo = 127, hi = 0; for (auto& n : v.notes[(size_t) k]) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        v.range.push_back({lo, hi});
    }
    return v;
}

// ---------------------------------------------------------------- who plays them
const std::vector<VoiceColour>& voiceColours() {
    static const std::vector<VoiceColour> c = {
        {"Strings", "violins I and II, violas, cellos, basses", {V1, V2, Va, Vc, Cb}, -1},
        {"Woodwinds", "flute, oboe, clarinet, bassoon (bass clarinet, contrabassoon below)", {Fl, Ob, Cl, Bn, BCl, Cbn}, -1},
        {"Brass", "trumpet, horn, trombone, tuba", {Tp, Hn, Tb, Tu}, -1},
        {"Strings + flute on top", "the strings, the top voice doubled by the flute", {V1, V2, Va, Vc, Cb}, Fl},
        {"Horns and low strings", "the horn on top, violas, cellos and basses under it", {Hn, Va, Vc, Cb}, -1},
    };
    return c;
}
static double centreOf(int p) { const auto& d = part(p); return (d.comfortLow + d.comfortHigh) / 2.0; }
static double fitCost(const VoiceSplit& v, int k, int p) {
    const auto& d = part(p);
    double c = 0; int out = 0, mid = 0, n = 0;
    for (auto& x : v.notes[(size_t) k]) { if (x.pitch < d.low || x.pitch > d.high) ++out; mid += x.pitch; ++n; }
    if (n) c += std::abs(mid / (double) n - centreOf(p)) * 0.4;
    return c + out * 6.0;
}
std::vector<int> voicePlayers(const VoiceSplit& v, int colour) {
    std::vector<int> out;
    const int K = v.voices;
    if (K <= 0) return out;
    const auto& cs = voiceColours();
    auto list = cs[(size_t) std::clamp(colour, 0, (int) cs.size() - 1)].parts;
    std::stable_sort(list.begin(), list.end(), [] (int x, int y) { return centreOf(x) > centreOf(y); });   // high to low
    const int n = (int) list.size();
    if (K <= n) {   // the instruments (in order, high to low) that fit the voices best
        std::vector<bool> sel((size_t) n, false); std::fill(sel.begin(), sel.begin() + K, true);
        double best = 1e18;
        do {
            std::vector<int> ps; for (int i = 0; i < n; ++i) if (sel[(size_t) i]) ps.push_back(list[(size_t) i]);
            double c = 0; for (int k = 0; k < K; ++k) c += fitCost(v, k, ps[(size_t) k]);
            if (v.roles.back() == LineRole::Bass && ps.back() != list.back()) c += 2;   // the bass on the lowest
            if (c < best) { best = c; out = ps; }
        } while (std::prev_permutation(sel.begin(), sel.end()));
        return out;
    }
    // more voices than instruments: the outer voices keep their own, the inner ones share (divisi)
    out.assign((size_t) K, list[0]);
    out.back() = list.back();
    const int inner = K - 2, slots = std::max(1, n - 2);
    for (int k = 1; k < K - 1; ++k) out[(size_t) k] = list[(size_t) std::min(n - 2, 1 + (k - 1) * slots / std::max(1, inner))];
    return out;
}

// ---------------------------------------------------------------- bars as sections of their own (nothing else changes)
std::vector<int> isolateBars(Doc& d, int a, int b) {
    std::vector<int> got;
    auto& v = d.plan.sections;
    for (int x = a, guard = 0; x < b && guard < 256; ++guard) {
        const int si = sectionAt(d.plan, x);
        if (si < 0) break;
        const Section S = v[(size_t) si];
        const int e = std::min(b, S.endBar);
        if (x == S.startBar && e == S.endBar) { got.push_back(si); x = e; continue; }
        std::string base = S.name;
        { const auto dot = base.rfind('.'); if (dot != std::string::npos && dot + 1 < base.size() && std::all_of(base.begin() + (long) dot + 1, base.end(), [] (char c) { return std::isdigit((unsigned char) c) != 0; })) base = base.substr(0, dot); }
        int k = 1; for (bool used = true; used; ) { used = false; for (auto& q : v) used |= q.name == base + "." + std::to_string(k); if (used) ++k; }
        std::vector<Section> pieces; int mid = 0;
        if (x > S.startBar) { Section p = S; p.endBar = x; pieces.push_back(p); }
        { Section m = S; m.startBar = x; m.endBar = e; m.name = base + "." + std::to_string(k); m.transIn = 0; mid = (int) pieces.size(); pieces.push_back(m); }
        if (e < S.endBar) { Section q = S; q.startBar = e; q.transIn = 0; pieces.push_back(q); }
        v.erase(v.begin() + si);
        v.insert(v.begin() + si, pieces.begin(), pieces.end());
        const int added = (int) pieces.size() - 1;
        if (d.plan.liveFollow > si) d.plan.liveFollow += added;
        if (d.plan.liveFrom > si) d.plan.liveFrom += added;
        for (auto& g : got) if (g > si) g += added;
        got.push_back(si + mid);
        x = e;
    }
    return got;
}

// ---------------------------------------------------------------- keeping them
int keepMyVoices(Doc& d, int a, int b, int want, const std::vector<std::vector<int>>& players, bool ideaAround, int* moved) {
    return applyVoices(d, a, b, findVoices(d.song, a, b, want), players, {}, ideaAround, moved);
}
static int applyVoicesOnly(Doc& d, int a, int b, const VoiceSplit& v, const std::vector<std::vector<int>>& players, const std::vector<int>& patterns, bool ideaAround, int* moved, const std::set<int>* only, const std::vector<RGrid>* grids = nullptr);
int applyVoices(Doc& d, int a, int b, const VoiceSplit& v, const std::vector<std::vector<int>>& players, const std::vector<int>& patterns, bool ideaAround, int* moved) {
    return applyVoicesOnly(d, a, b, v, players, patterns, ideaAround, moved, nullptr);
}
// only: the notes (by id) that leave your lines (1.76 Orchestrate: the voices someone plays; the others stay with the idea)
static int applyVoicesOnly(Doc& d, int a, int b, const VoiceSplit& v, const std::vector<std::vector<int>>& players, const std::vector<int>& patterns, bool ideaAround, int* moved, const std::set<int>* only, const std::vector<RGrid>* grids) {
    auto& s = d.song;
    if (moved) *moved = 0;
    if (v.voices <= 0 || (int) players.size() < v.voices) return 0;
    const double t0 = s.barStart(a), t1 = s.barStart(b);
    // your notes leave the lines they were in (in these bars only)
    for (auto& l : s.lines) {
        if (!l.on || l.player >= 0 || !sourceRole(l.role)) continue;
        l.notes.erase(std::remove_if(l.notes.begin(), l.notes.end(), [&] (const SNote& n) { return n.start >= t0 - 1e-6 && n.start < t1 - 1e-6 && (only == nullptr || only->count(n.id) > 0); }), l.notes.end());
    }
    // 1.80: who plays which voices: every instrument of every voice (the first one, or one you added with +). An
    // instrument on several voices plays them as one line (divisi), or, where one of them is the tune, the tune on its
    // second track and the others on its own (sharedWithLead: Batuta asks for the second track). Before, only the
    // first instrument of a voice was looked at: an instrument added with + played only the last voice it was on
    const int siA = sectionAt(d.plan, a);
    const Section* SA = siA >= 0 && siA < (int) d.plan.sections.size() ? &d.plan.sections[(size_t) siA] : nullptr;
    std::vector<std::pair<int, std::vector<int>>> byPlayer;   // instrument, its voices (in the order you gave them)
    for (int k = 0; k < v.voices; ++k) for (int q : players[(size_t) k]) {
        if (q < 0 || q >= kParts) continue;
        auto it = std::find_if(byPlayer.begin(), byPlayer.end(), [q] (const auto& x) { return x.first == q; });
        if (it == byPlayer.end()) byPlayer.push_back({q, {k}}); else if (std::find(it->second.begin(), it->second.end(), k) == it->second.end()) it->second.push_back(k);
    }
    auto isTune = [&] (int k) { return v.roles[(size_t) k] == LineRole::Melody; };
    int nid = 0; for (auto& l : s.lines) for (auto& n : l.notes) nid = std::max(nid, n.id);
    // a voice's notes on one instrument: in its range, in its rhythm (your grid, or a preset)
    auto voiceNotes = [&] (int k, int q, std::string& patName) {
        const auto& pd = part(q);
        std::vector<SNote> ns;
        for (auto n : v.notes[(size_t) k]) {
            int pp = n.pitch; while (pp < pd.low && pp + 12 <= 127) pp += 12; while (pp > pd.high && pp - 12 >= 0) pp -= 12;   // folded into its range (else it would be silent)
            if (pp != n.pitch && moved && q == players[(size_t) k][0]) ++*moved;
            n.pitch = pp; ns.push_back(n);
        }
        const int pat = k < (int) patterns.size() ? patterns[(size_t) k] : 0;
        const RGrid* gr = grids && k < (int) grids->size() && (*grids)[(size_t) k].on && !(*grids)[(size_t) k].steps.empty() ? &(*grids)[(size_t) k] : nullptr;
        if (gr) { OrchCell c; c.grid = *gr; ns = renderCell(s, ns, c, t0, t1); patName = gr->name.empty() ? "Your rhythm" : gr->name; }
        else if (pat > 0 && pat < (int) rhythmPatterns().size()) { ns = renderPattern(s, ns, pat, t0, t1); patName = rhythmPatterns()[(size_t) pat].name; }
        for (auto& n : ns) { while (n.pitch < pd.low && n.pitch + 12 <= 127) n.pitch += 12; while (n.pitch > pd.high && n.pitch - 12 >= 0) n.pitch -= 12; }   // an arpeggio over the chord can climb past it
        return ns;
    };
    int made = 0;
    for (auto& [q, ks] : byPlayer) {
        bool tune = false, other = false; for (int k : ks) (isTune(k) ? tune : other) = true;
        int split = 0; if (SA) if (auto it = SA->orchSplit.find(q); it != SA->orchSplit.end()) split = it->second;
        std::vector<std::vector<int>> groups;
        if (tune && other && split != 1) { std::vector<int> t, o; for (int k : ks) (isTune(k) ? t : o).push_back(k); groups = {t, o}; }
        else groups = {ks};
        for (auto& G : groups) {
            Line L; L.on = true; L.player = q;
            const int k0 = G.front();
            if (G.size() == 1) L.name = "Voice " + std::to_string(k0 + 1) + (k0 == 0 ? " (top)" : k0 == v.voices - 1 ? " (bottom)" : "");
            else { L.name = "Voices "; for (size_t i = 0; i < G.size(); ++i) L.name += (i ? (i + 1 == G.size() ? " and " : ", ") : "") + std::to_string(G[i] + 1); L.name += " (divisi)"; }
            bool gTune = false; for (int k : G) gTune |= isTune(k);
            const bool lead = G.size() == 1 && players[(size_t) k0][0] == q;   // the voice's own instrument (the others double it)
            L.role = G.size() == 1 ? (lead ? v.roles[(size_t) k0] : LineRole::Other) : LineRole::Harmony;   // a doubling: Batuta's harmony reading ignores it
            L.orchRole = (int8_t) (gTune ? LineRole::Melody : G.size() == 1 ? v.roles[(size_t) k0] : LineRole::Harmony);
            std::string pn;
            for (int k : G) { std::string one; auto ns = voiceNotes(k, q, one); for (auto& n : ns) { n.id = ++nid; L.notes.push_back(n); } if (!one.empty() && pn.empty()) pn = one; }
            std::sort(L.notes.begin(), L.notes.end(), [] (const SNote& x, const SNote& y) { return x.start < y.start || (x.start == y.start && x.pitch > y.pitch); });
            if (!pn.empty()) { L.pattern = pn; L.name += " \xc2\xb7 " + pn; }
            if (!lead && G.size() == 1) L.name += std::string(" (") + part(q).name + ")";
            s.lines.push_back(L); ++made;
        }
    }
    std::vector<int> voicePlayers; for (auto& [q, ks] : byPlayer) voicePlayers.push_back(q);
    // the idea around them: on (it keeps playing; the instruments with your voices play them), or off (only your voices,
    // and what you put on top: the percussion idea you picked, the runs, an instrument you switched on in the Mixer).
    // 1.80: off no longer switches instruments off: the ones not in a voice rest (a run or a fill can still use them),
    // and the Mixer's switches stay yours
    std::vector<int> here;
    if (!ideaAround) here = isolateBars(d, a, b);
    else for (int si = 0; si < (int) d.plan.sections.size(); ++si) if (d.plan.sections[(size_t) si].startBar < b && d.plan.sections[(size_t) si].endBar > a) here.push_back(si);
    for (int si : here) {
        auto& sec = d.plan.sections[(size_t) si];
        if (sec.ensembleSec == -2) { sec.partOnSec = d.plan.partOn; sec.ensembleSec = -1; }
        for (int q : voicePlayers) sec.partOnSec[(size_t) q] = true;
        for (auto& [p, on] : sec.orchOn) if (p >= 0 && p < kParts) sec.partOnSec[(size_t) p] = on != 0;
        if (!ideaAround) {
            if (sec.perc < 0) setPercussionOff(sec, true);
            for (int p = 0; p < kParts; ++p) {
                if (std::find(voicePlayers.begin(), voicePlayers.end(), p) != voicePlayers.end()) continue;
                if (auto it = sec.orchOn.find(p); it != sec.orchOn.end() && it->second == 1) { if (sec.cells[(size_t) p].role == Role::Rest) sec.cells[(size_t) p].role = Role::Auto; continue; }   // you switched it on: it plays its part
                if ((isDrum(p) || p == Ti) && sec.perc >= 0) continue;   // the percussion idea you picked plays on top
                // 1.84.3, your rule: an instrument you gave a job with its card (a second voice for Violin II, a counter-line...)
                // plays it beside your voices, around them (the second voice under the voice you made the melody)
                if (sec.cells[(size_t) p].role != Role::Auto && sec.cells[(size_t) p].role != Role::Rest) { sec.partOnSec[(size_t) p] = true; continue; }
                sec.cells[(size_t) p].role = Role::Rest;
            }
        }
    }
    // 1.75.1: Ideas names it: the sections it covers say "Your orchestration" (rename it there), not only the idea's name
    if (made > 0) for (auto& sec : d.plan.sections)
        if (sec.startBar < b && sec.endBar > a) { if (sec.ownName.empty()) sec.ownName = "Your orchestration"; sec.ownAround = ideaAround; }
    analyse(s);
    fitSections(d.plan, s);
    return made;
}

// ---------------------------------------------------------------- 1.76 ORCHESTRATE: what you hear, built from your sketch
int orchPartPlays(const Plan& pl, const Section& sec, int p) {
    if (p < 0 || p >= kParts) return -1;
    bool any = false, inVoice = false;
    for (auto& c : sec.orch) { any |= !c.players.empty(); inVoice |= std::find(c.players.begin(), c.players.end(), p) != c.players.end(); }
    if (!any || pl.orchVoices <= 0) return -1;
    if (auto it = sec.orchOn.find(p); it != sec.orchOn.end()) return it->second != 0 ? 1 : 0;
    if (inVoice) return 1;
    if (sec.ownAround) return (sec.ensembleSec == -2 ? pl.partOn[(size_t) p] : sec.partOnSec[(size_t) p]) ? 1 : 0;
    return (isDrum(p) || p == Ti) && sec.perc >= 0 ? 1 : 0;
}
bool hasOrchestration(const Doc& d) {
    if (d.plan.orchVoices <= 0) return false;
    for (auto& sec : d.plan.sections) for (auto& c : sec.orch) if (!c.players.empty()) return true;
    return false;
}
// each note of your sketch in bars a..b and its voice: yours, or (a note you added since) the voice that sits nearest
std::vector<std::vector<SNote>> sketchVoices(const Doc& d, int a, int b) {
    const auto& s = d.song; const auto& pl = d.plan;
    const int K = std::max(0, pl.orchVoices);
    std::vector<std::vector<SNote>> out((size_t) K);
    if (K == 0) return out;
    const double t0 = s.barStart(a), t1 = s.barStart(b);
    std::vector<SNote> loose; std::vector<bool> looseBass; std::vector<SNote> all;
    std::vector<double> sum((size_t) K, 0); std::vector<int> cnt((size_t) K, 0);
    for (auto& l : s.lines) {
        if (!l.on || l.player >= 0 || !sourceRole(l.role)) continue;
        for (auto& n : l.notes) {
            if (n.start < t0 - 1e-6 || n.start >= t1 - 1e-6) continue;
            all.push_back(n);
            auto it = pl.voiceOf.find(n.id);
            if (it != pl.voiceOf.end() && it->second >= 0 && it->second < K) { out[(size_t) it->second].push_back(n); sum[(size_t) it->second] += n.pitch; cnt[(size_t) it->second]++; }
            else { loose.push_back(n); looseBass.push_back(l.role == LineRole::Bass); }
            if (auto al = pl.voiceAlso.find(n.id); al != pl.voiceAlso.end() && al->second >= 0 && al->second < K && (it == pl.voiceOf.end() || it->second != al->second)) out[(size_t) al->second].push_back(n);   // 1.83.5: shared by two voices
        }
    }
    // 1.83.6: a note not given a voice yet (played after you split the voices): the bass, or the lowest note sounding then, goes to
    // the lowest voice; the highest note then, to the top voice; the others to the nearest voice (your report of 19:48: the
    // contrabass, on the lowest voice, missed the bass notes you recorded later: they went to the voice above, by their average)
    int lowK = -1, highK = -1; double lowA = 1e9, highA = -1e9;
    for (int k = 0; k < K; ++k) if (cnt[(size_t) k]) { const double av = sum[(size_t) k] / cnt[(size_t) k]; if (av < lowA) { lowA = av; lowK = k; } if (av > highA) { highA = av; highK = k; } }
    for (size_t i = 0; i < loose.size(); ++i) {
        const auto& n = loose[i];
        bool lowest = true, highest = true; int with = 0;
        for (auto& o : all) if (o.id != n.id && o.start < n.start + 0.12 && o.start + o.len > n.start + 0.02) { ++with; if (o.pitch < n.pitch) lowest = false; if (o.pitch > n.pitch) highest = false; }
        int best = -1; double bd = 1e9;
        if (lowK >= 0 && (looseBass[i] || (lowest && with > 0))) best = lowK;
        else if (highK >= 0 && highest && with > 0) best = highK;
        else for (int k = 0; k < K; ++k) if (cnt[(size_t) k]) { const double dd = std::abs(n.pitch - sum[(size_t) k] / cnt[(size_t) k]); if (dd < bd) { bd = dd; best = k; } }
        if (best >= 0) out[(size_t) best].push_back(n);
    }
    for (auto& v : out) {
        std::sort(v.begin(), v.end(), [] (const SNote& x, const SNote& y) { return x.start < y.start || (x.start == y.start && x.pitch > y.pitch); });
        // 1.83.6: the same note twice in a voice (the chords and the bass line both play it): once, the longer
        std::vector<SNote> u;
        for (auto& n : v) { bool dup = false; for (auto& m : u) if (m.pitch == n.pitch && std::abs(m.start - n.start) < 0.06) { m.len = std::max(m.len, n.len); dup = true; break; } if (!dup) u.push_back(n); }
        v = u;
    }
    return out;
}
Doc playedDoc(const Doc& d) {
    if (!hasOrchestration(d)) return d;
    Doc x = d;
    const int K = d.plan.orchVoices;
    // the sections, last first (a section made whole by isolateBars keeps its index; nothing is split: whole sections)
    for (int si = (int) d.plan.sections.size() - 1; si >= 0; --si) {
        const Section& sec = d.plan.sections[(size_t) si];
        bool any = false; for (auto& c : sec.orch) any |= !c.players.empty();
        if (!any || sec.silent) continue;
        VoiceSplit v; v.voices = K; v.found = K;
        v.notes = sketchVoices(d, sec.startBar, sec.endBar);
        v.roles.assign((size_t) K, LineRole::Harmony);
        for (int k = 0; k < K && k < (int) d.plan.voiceRole.size(); ++k) v.roles[(size_t) k] = (LineRole) d.plan.voiceRole[(size_t) k];
        // 1.84.3, your rule: the group you chose for the instrument leading a voice (Melody, Rhythm...) is what the voice is:
        // made Melody, it is the tune the cards write around (a second voice, a counter-line); made Rhythm, it no longer is
        for (int k = 0; k < K && k < (int) sec.orch.size(); ++k) {
            const auto& ps = sec.orch[(size_t) k].players; if (ps.empty() || ps.front() < 0 || ps.front() >= kParts) continue;
            const int g = sec.cells[(size_t) ps.front()].group;
            if (g == 1) v.roles[(size_t) k] = LineRole::Melody;
            else if (g >= 0 && v.roles[(size_t) k] == LineRole::Melody) v.roles[(size_t) k] = LineRole::Harmony;
        }
        std::vector<std::vector<int>> players((size_t) K); std::vector<int> patterns((size_t) K, 0); std::vector<RGrid> grids((size_t) K);
        std::set<int> ids;
        for (int k = 0; k < K && k < (int) sec.orch.size(); ++k) {
            if (sec.orch[(size_t) k].players.empty()) continue;
            players[(size_t) k] = sec.orch[(size_t) k].players; patterns[(size_t) k] = sec.orch[(size_t) k].pattern; grids[(size_t) k] = sec.orch[(size_t) k].grid;
            for (auto& n : v.notes[(size_t) k]) ids.insert(n.id);
        }
        const std::string keepName = x.plan.sections[(size_t) si].ownName;
        applyVoicesOnly(x, sec.startBar, sec.endBar, v, players, patterns, sec.ownAround, nullptr, &ids, &grids);
        x.plan.sections[(size_t) si].ownName = keepName;
        {   // 1.86.2: the ensemble you chose for the section (after orchestrating) is who plays there: an instrument outside it rests,
            // even one carrying a voice (its voice goes to the idea's players). Before, the voices kept the strings on in a Woodwind
            // quintet (your report of 11:18)
            auto& xs = x.plan.sections[(size_t) si];
            if (xs.ensembleSec == -2) { xs.partOnSec = x.plan.partOn; xs.ensembleSec = -1; }
            for (int p = 0; p < kParts; ++p) if (!partOnAt(d.plan, si, p)) xs.partOnSec[(size_t) p] = false;
        }
    }
    x.song.keys = d.song.keys; x.song.chords = d.song.chords;   // the chords are your sketch's, not the patterns'
    return x;
}

// your choice for bars a..b, written into the layer: the voices of those notes, who plays each voice in the sections there
int orchestrateBars(Doc& d, int a, int b, const VoiceSplit& vs, const std::vector<std::vector<int>>& players, const std::vector<int>& patterns, bool around, const std::vector<RGrid>* grids) {
    auto& pl = d.plan; const auto& s = d.song;
    const int K = vs.voices;
    if (K <= 0) return 0;
    pl.orchVoices = std::clamp(std::max(pl.orchVoices, K), 0, 8);
    const double t0 = s.barStart(a), t1 = s.barStart(b);
    for (auto& l : s.lines) for (auto& n : l.notes) if (l.player < 0 && n.start >= t0 - 1e-6 && n.start < t1 - 1e-6) pl.voiceOf.erase(n.id);
    for (int k = 0; k < K && k < (int) vs.notes.size(); ++k) for (auto& n : vs.notes[(size_t) k]) pl.voiceOf[n.id] = k;
    pl.voiceRole.resize((size_t) pl.orchVoices, (int) LineRole::Harmony);
    for (int k = 0; k < K && k < (int) vs.roles.size(); ++k) pl.voiceRole[(size_t) k] = (int) vs.roles[(size_t) k];
    int chosen = 0;
    for (auto& sec : pl.sections) {
        if (sec.startBar >= b || sec.endBar <= a) continue;
        sec.orch.assign((size_t) pl.orchVoices, OrchCell {});
        for (int k = 0; k < K; ++k) {
            OrchCell c; if (k < (int) players.size()) c.players = players[(size_t) k]; if (k < (int) patterns.size()) c.pattern = patterns[(size_t) k]; if (grids && k < (int) grids->size()) c.grid = (*grids)[(size_t) k];
            sec.orch[(size_t) k] = c;
        }
        sec.ownAround = around;
        if (sec.ownName.empty()) sec.ownName = "Your orchestration";
    }
    for (int k = 0; k < K && k < (int) players.size(); ++k) chosen += players[(size_t) k].empty() ? 0 : 1;
    return chosen;
}
// a section back to its idea (your voices stay: other sections, or later)
// 1.84.6: the bars you wrote by hand for these instruments in bars [a, b) go: what you chose there now (a new idea, a change on
// the Orchestration page) plays them (your report of 20 Dec 19:23: the cellos kept their old close-up bars, so the lead
// idea you gave them, and the rhythm you changed, never reached them)
int dropKeptBars(Plan& pl, const std::vector<int>& parts, int a, int b) {
    const auto n0 = pl.edits.size();
    pl.edits.erase(std::remove_if(pl.edits.begin(), pl.edits.end(), [&] (const BarEdit& e) {
        return !e.second && e.bar >= a && e.bar < b && std::find(parts.begin(), parts.end(), e.part) != parts.end(); }), pl.edits.end());
    return (int) (n0 - pl.edits.size());
}
static std::string cellKey(const OrchCell& c) {
    std::string k = std::to_string(c.pattern) + "|" + (c.grid.on ? "1" : "0") + "|" + std::to_string(c.grid.pick) + "|" + std::to_string(c.grid.swing) + "|";
    for (auto v : c.grid.steps) k += (char) ('0' + v);
    for (int v : c.grid.divs) k += "," + std::to_string(v);
    return k;
}
std::vector<int> orchChangedParts(const Section& before, const Section& after) {
    std::vector<int> ps;
    const size_t K = std::max(before.orch.size(), after.orch.size());
    for (size_t k = 0; k < K; ++k) {
        const OrchCell none;
        const OrchCell& x = k < before.orch.size() ? before.orch[k] : none;
        const OrchCell& y = k < after.orch.size() ? after.orch[k] : none;
        if (x.players == y.players && cellKey(x) == cellKey(y)) continue;
        for (int q : x.players) if (std::find(ps.begin(), ps.end(), q) == ps.end()) ps.push_back(q);
        for (int q : y.players) if (std::find(ps.begin(), ps.end(), q) == ps.end()) ps.push_back(q);
    }
    return ps;
}
// 1.84.6: the voices of your orchestration in a section doing this job: 1 the rhythm (harmony, bass...), 2 the melody. The
// group you chose for the instrument leading the voice decides; not chosen: the voice's own role
std::vector<int> voicesDoing(const Plan& pl, int si, int job) {
    std::vector<int> v;
    if (si < 0 || si >= (int) pl.sections.size() || job < 1 || job > 2) return v;
    const auto& sc = pl.sections[(size_t) si];
    for (int k = 0; k < (int) sc.orch.size() && k < pl.orchVoices; ++k) {
        const auto& ps = sc.orch[(size_t) k].players;
        if (ps.empty()) continue;
        const int lead = ps.front();
        int g = lead >= 0 && lead < kParts ? sc.cells[(size_t) lead].group : -1;   // 0 rhythm, 1 melody, 2 flourish, 3 percussion
        if (g < 0) g = k < (int) pl.voiceRole.size() && pl.voiceRole[(size_t) k] == (int) LineRole::Melody ? 1 : 0;
        if ((job == 1 && g == 0) || (job == 2 && g == 1)) v.push_back(k);
    }
    return v;
}
std::vector<int> ideaParts(const Plan& pl, int idea) {
    std::vector<int> ps;
    if (idea < 0 || idea >= ideaCount(pl)) return ps;
    for (const auto& l : ideaAt(pl, idea).layers) for (int p : l.parts) if (p >= 0 && p < kParts && std::find(ps.begin(), ps.end(), p) == ps.end()) ps.push_back(p);
    return ps;
}
// 1.84.7: the instruments carrying the melody in a section: the lead idea's, the ones you marked Melody, your melody voices
static std::vector<int> melodyParts(const Plan& pl, int si) {
    std::vector<int> m;
    if (si < 0 || si >= (int) pl.sections.size()) return m;
    const auto& sc = pl.sections[(size_t) si];
    auto add = [&] (int q) { if (q >= 0 && q < kParts && std::find(m.begin(), m.end(), q) == m.end()) m.push_back(q); };
    if (sc.lead >= 0 && sc.lead < ideaCount(pl) && sc.lead != sc.idea) for (int q : ideaParts(pl, sc.lead)) add(q);
    for (int q = 0; q < kParts; ++q) if (sc.cells[(size_t) q].group == 1) add(q);
    for (int k : voicesDoing(pl, si, 2)) if (k < (int) sc.orch.size()) for (int q : sc.orch[(size_t) k].players) add(q);
    return m;
}
// 1.84.7: the instruments whose hand-written bars in this section belong to the job a new idea takes: for a melody, the melody's
// instruments; for a rhythm, every other pitched instrument (your notes there are the rhythm you had: your report of 20 Dec
// 21:13: the clarinet kept playing the arpeggio you had edited from the old rhythm idea, and the flute stayed silent where you
// had cleared its bars, after you chose Haunted mansion level). And the new idea's own instruments, always
static std::vector<int> keptForJob(const Plan& pl, int si, int idea, int job) {
    std::vector<int> ps;
    if (si < 0 || si >= (int) pl.sections.size()) return ps;
    const auto& sc = pl.sections[(size_t) si];
    const auto mel = melodyParts(pl, si), mine = ideaParts(pl, idea);
    for (const auto& e : pl.edits) {
        if (e.second || e.bar < sc.startBar || e.bar >= sc.endBar || (!e.notes && e.list.empty())) continue;
        if (!e.notes) continue;
        const int q = e.part;
        if (q < 0 || q >= kParts || isDrum(q) || std::find(ps.begin(), ps.end(), q) != ps.end()) continue;
        const bool isMel = std::find(mel.begin(), mel.end(), q) != mel.end();
        const bool ofIdea = std::find(mine.begin(), mine.end(), q) != mine.end();
        if ((job == 2 && (isMel || ofIdea)) || (job == 1 && !isMel && (ofIdea || q != Ti))) ps.push_back(q);   // a rhythm never takes the melody's bars
    }
    return ps;
}
// 1.84.6, your rule: an idea you choose replaces what was there for its job (the melody, the rhythm): your voices doing that
// job hand it over, its instruments leave the voices they were on (it brings its own), and the bars you had written by hand
// for all of them go (your report of 20 Dec 19:23: the lead idea on the cellos changed nothing: their voice and their
// close-up bars kept playing). Your other voices, and the other instruments' bars, stay
void ideaTakesOver(Plan& pl, int si, int idea, int job) {
    if (si < 0 || si >= (int) pl.sections.size() || job < 1 || job > 2) return;
    const auto keptJob = keptForJob(pl, si, idea, job);   // (before the voices change: who carries the melody now)
    const auto mel0 = melodyParts(pl, si);
    auto& sc = pl.sections[(size_t) si];
    std::vector<int> gone = ideaParts(pl, idea);
    if (job == 1) gone.erase(std::remove_if(gone.begin(), gone.end(), [&] (int q) { return std::find(mel0.begin(), mel0.end(), q) != mel0.end(); }), gone.end());
    for (int q : keptJob) if (std::find(gone.begin(), gone.end(), q) == gone.end()) gone.push_back(q);
    const auto melVoices = voicesDoing(pl, si, 2);
    if (!sc.orch.empty()) {
        for (int k : voicesDoing(pl, si, job)) if (k < (int) sc.orch.size()) {
            for (int q : sc.orch[(size_t) k].players) if (std::find(gone.begin(), gone.end(), q) == gone.end()) gone.push_back(q);
            sc.orch[(size_t) k].players.clear();
        }
        // 1.86.2, your rule: the idea replaces only what does its job. A rhythm idea never takes an instrument from your melody
        // voice (before, it took them, and the melody went with them: your report of 11:33). A melody idea still brings its own
        // instruments out of your other voices, so the melody it plays is heard
        const auto mine = ideaParts(pl, idea);
        for (int k = 0; k < (int) sc.orch.size(); ++k) {
            if (job == 1 && std::find(melVoices.begin(), melVoices.end(), k) != melVoices.end()) continue;
            auto& c = sc.orch[(size_t) k];
            c.players.erase(std::remove_if(c.players.begin(), c.players.end(), [&] (int q) { return std::find(mine.begin(), mine.end(), q) != mine.end(); }), c.players.end());
        }
        sc.ownAround = true;   // the idea plays around the voices you keep
        bool any = false; for (auto& c : sc.orch) any |= !c.players.empty();
        if (!any) unorchestrate(sc);
    }
    dropKeptBars(pl, gone, sc.startBar, sc.endBar);
}
// what the question names: the idea, the voices or your bars that the new idea replaces in this section (empty: nothing)
std::string ideaReplaces(const Plan& pl, int si, int idea, int job) {
    if (si < 0 || si >= (int) pl.sections.size() || job < 1 || job > 2) return {};
    const auto& sc = pl.sections[(size_t) si];
    const int cur = job == 1 ? sc.idea : sc.lead;
    if (sc.orch.empty())   // ideas only: no question, unless you wrote notes for that part (your notes are replaced too, if you say so)
        return keptForJob(pl, si, idea, job).empty() ? std::string() : std::string("your notes");
    if (cur >= 0 && cur != idea && cur < ideaCount(pl) && !(job == 2 && cur < 0)) return ideaAt(pl, cur).name;
    if (!voicesDoing(pl, si, job).empty()) return job == 2 ? "your melody voice" : "your rhythm voices";
    const auto mine = ideaParts(pl, idea);
    for (auto& c : sc.orch) for (int q : c.players) if (std::find(mine.begin(), mine.end(), q) != mine.end()) return "your orchestration";
    if (!keptForJob(pl, si, idea, job).empty()) return "your notes";
    return {};
}
void unorchestrate(Section& sec) { sec.orch.clear(); sec.ownName.clear(); sec.ownAround = true; }

// ---------------------------------------------------------------- 1.78 ORCHESTRATE, LIVE
// each voice's middle in a section (from your sketch there): where your live keys go. -1: a voice with no notes there
std::vector<float> voiceCentres(const Doc& d, int si) {
    std::vector<float> c((size_t) std::max(0, d.plan.orchVoices), -1.0f);
    if (si < 0 || si >= (int) d.plan.sections.size() || d.plan.orchVoices <= 0) return c;
    const auto& sec = d.plan.sections[(size_t) si];
    const auto v = sketchVoices(d, sec.startBar, sec.endBar);
    for (size_t k = 0; k < v.size() && k < c.size(); ++k) if (!v[k].empty()) { double t = 0; for (auto& n : v[k]) t += n.pitch; c[k] = (float) (t / v[k].size()); }
    return c;
}
static bool cellChosen(const Section& sec) { for (auto& c : sec.orch) if (!c.players.empty()) return true; return false; }
LiveRecipe orchLive(const Song& s, const Plan& plan, int section, int p, const std::vector<int>& keysIn, int velocity, double beat, const std::vector<float>& centres, bool& handled) {
    LiveRecipe r; handled = false;
    if (section < 0 || section >= (int) plan.sections.size() || keysIn.empty() || p < 0 || p >= kParts) return r;
    const Section& sec = plan.sections[(size_t) section];
    if (!cellChosen(sec)) return r;
    const int K = std::min((int) sec.orch.size(), (int) centres.size());
    // the voices this instrument plays here
    std::vector<int> mine;
    for (int k = 0; k < K; ++k) { const auto& pl = sec.orch[(size_t) k].players; if (std::find(pl.begin(), pl.end(), p) != pl.end()) mine.push_back(k); }
    if (mine.empty()) { auto it = sec.orchOn.find(p); handled = it != sec.orchOn.end() ? it->second == 0 : !sec.ownAround; return r; }   // 1.80: the Mixer's switch   // the idea around it plays it (or, off, nobody)
    handled = true;
    // 1.80: your keys into the voices as Smart plays them (as the ideas Batuta made): the highest key is the tune (the
    // tune's voice), the lowest the bass (the bass voice), the keys between them the chords (the other voices, high to
    // low). Before, each key went to the voice nearest to it, so one tune jumped between the violins and the horn
    std::vector<int> present; for (int k = 0; k < K; ++k) if (centres[(size_t) k] >= 0) present.push_back(k);
    std::sort(present.begin(), present.end(), [&] (int a, int b) { return centres[(size_t) a] > centres[(size_t) b]; });
    if (present.empty()) return r;
    std::vector<int> keys = keysIn; std::sort(keys.begin(), keys.end(), std::greater<int>());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    std::vector<std::vector<int>> byVoice((size_t) K);
    auto roleOf = [&] (int k) { return k < (int) plan.voiceRole.size() ? (LineRole) plan.voiceRole[(size_t) k] : LineRole::Harmony; };
    int mel = -1, bas = -1; std::vector<int> mid;
    for (int k : present) { const auto rl = roleOf(k); if (rl == LineRole::Melody && mel < 0) mel = k; else if (rl == LineRole::Bass && bas < 0) bas = k; }
    for (int k : present) if (k != mel && k != bas) mid.push_back(k);
    if (mel < 0) mel = present.front();
    if (bas < 0 && present.size() >= 2) bas = present.back();
    mid.erase(std::remove(mid.begin(), mid.end(), mel), mid.end()); mid.erase(std::remove(mid.begin(), mid.end(), bas), mid.end());
    // each key in its voice's register (where you wrote that voice): an octave up or down when it's far from it
    auto into = [&] (int q, int k) { const float c = centres[(size_t) k]; if (c < 0) return q; const int sh = (int) std::lround((c - q) / 12.0f); return std::clamp(q + 12 * sh, 0, 127); };
    const int nk = (int) keys.size();
    for (int i = 0; i < nk; ++i) {
        int v;
        if (i == 0) v = mel;                                    // the highest: the tune
        else if (i == nk - 1 && bas >= 0) v = bas;               // the lowest: the bass
        else if (!mid.empty()) v = mid[(size_t) std::min((int) mid.size() - 1, (i - 1) * (int) mid.size() / std::max(1, nk - (bas >= 0 ? 2 : 1)))];   // the chords
        else v = bas >= 0 ? bas : mel;
        if (v < 0) continue;
        byVoice[(size_t) v].push_back(into(keys[(size_t) i], v));
    }
    const auto& pd = part(p);
    auto fold = [&] (int q) { while (q < pd.low && q + 12 <= 127) q += 12; while (q > pd.high && q - 12 >= 0) q -= 12; return q; };
    std::vector<int> allPcs; for (int q : keys) allPcs.push_back(((q % 12) + 12) % 12);
    std::sort(allPcs.begin(), allPcs.end()); allPcs.erase(std::unique(allPcs.begin(), allPcs.end()), allPcs.end());
    const int bar = s.barAt(std::max(0.0, beat) + 1e-6);
    std::vector<SNote> ev; std::vector<int> heldOnly; bool rhythm = false; double cycle = 0; int baseVel = std::clamp(velocity, 1, 127);
    bool melody = false;
    for (int k : mine) {
        const auto& v = byVoice[(size_t) k];
        if (v.empty()) continue;
        const OrchCell& c = sec.orch[(size_t) k];
        const bool hasR = (c.grid.on && !c.grid.steps.empty()) || c.pattern > 0;
        if (k < (int) plan.voiceRole.size() && plan.voiceRole[(size_t) k] == (int) LineRole::Melody) melody = true;
        if (!hasR) { for (int q : v) heldOnly.push_back(fold(q)); continue; }
        rhythm = true;
        const int nb = c.grid.on ? std::clamp(c.grid.bars, 1, 2) : 1;
        int b0 = bar; if (nb == 2 && ((bar - sec.startBar) % 2 + 2) % 2 == 1) b0 = bar - 1;
        const double t0 = s.barStart(std::max(0, b0)); double len = 0; for (int q = 0; q < nb; ++q) len += s.barLen(std::max(0, b0) + q);
        cycle = std::max(cycle, len);
        std::vector<SNote> held; for (int q : v) { SNote n; n.start = t0; n.len = len; n.pitch = fold(q); n.vel = baseVel; held.push_back(n); }
        auto out = renderCell(s, held, c, t0, t0 + len, &allPcs);
        for (auto n : out) { n.start -= t0; ev.push_back(n); }
    }
    if (!rhythm) {   // as you played: your keys, held (a tune on its own: legato)
        std::sort(heldOnly.begin(), heldOnly.end()); heldOnly.erase(std::unique(heldOnly.begin(), heldOnly.end()), heldOnly.end());
        if (heldOnly.empty()) return r;
        r.pitches = heldOnly; r.playing = true; r.velocity = baseVel; r.asIs = true; r.exactKeys = true;
        r.chordal = heldOnly.size() > 1;
        r.line = melody && heldOnly.size() == 1;
        r.figure = Figure::Sustain; r.art = r.line ? Art::Legato : Art::Sustain;
        return r;
    }
    for (int q : heldOnly) { SNote n; n.start = 0; n.len = cycle; n.pitch = q; n.vel = baseVel; ev.push_back(n); }   // a held voice with a rhythmic one on the same instrument
    std::vector<int> ps; for (auto& n : ev) if (std::find(ps.begin(), ps.end(), n.pitch) == ps.end()) ps.push_back(n.pitch);
    std::sort(ps.begin(), ps.end());
    if (ps.empty() || ps.size() > 12 || cycle <= 0) return r;
    double step = 0;
    for (double g : {0.25, 1.0 / 6, 1.0 / 3, 0.5, 1.0, 1.0 / 12, 0.125}) {
        if (cycle / g > 64.5) continue;
        bool fits = true; for (auto& n : ev) { const double q = n.start / g; fits = fits && std::abs(q - std::round(q)) < 0.06; }
        if (fits) { step = g; break; }
    }
    if (step <= 0) return r;
    const int n = std::max(1, (int) std::lround(cycle / step));
    r.seqStep = step; r.seqMask.assign((size_t) n, 0); r.seqDur.assign((size_t) n, 1); r.seqAcc = 0;
    double longest = 0;
    for (auto& x : ev) {
        const int k = (int) std::lround(x.start / step); if (k < 0 || k >= n) continue;
        const int i = (int) (std::find(ps.begin(), ps.end(), x.pitch) - ps.begin());
        r.seqMask[(size_t) k] = (uint16_t) (r.seqMask[(size_t) k] | (1u << i));
        r.seqDur[(size_t) k] = (uint8_t) std::clamp((int) std::lround(x.len / step), 1, 64);
        if (x.vel > baseVel + 4 && k < 64) r.seqAcc |= (1ull << k);
        longest = std::max(longest, x.len);
    }
    // the articulation from the rhythm: short notes short (strings fast: spiccato), long ones held
    double secPerBeat = 60.0 / std::max(20.0, s.bpm);
    const bool shortN = longest <= 0.6 + 1e-6;
    if (!shortN) r.art = Art::Sustain;
    else if (pd.family == Family::Strings) r.art = step * secPerBeat < 0.2 + 1e-6 ? Art::Spiccato : Art::Staccato;
    else r.art = Art::Staccato;
    r.pitches = ps; r.playing = true; r.velocity = baseVel; r.figure = Figure::Pulse; r.rate = Rate::Sixteenth;
    r.chordal = false; r.exactKeys = true;
    return r;
}

// ---------------------------------------------------------------- my palette
static bool sameIdea(const Idea& x, const Idea& y) {
    if (x.name != y.name || x.layers.size() != y.layers.size()) return false;
    for (size_t i = 0; i < x.layers.size(); ++i) {
        const auto &p = x.layers[i], &q = y.layers[i];
        if (p.role != q.role || p.figure != q.figure || p.parts != q.parts || p.rate != q.rate) return false;
    }
    return true;
}
static int findOrAddIdea(Plan& plan, const Idea& want) {
    const int n = ideaCount(plan);
    for (int i = 0; i < n; ++i) if (sameIdea(ideaAt(plan, i), want)) return i;
    Idea m = want; m.mine = true; if (m.family.empty() || !want.mine) m.family = "Mine";
    plan.mine.push_back(m);
    return (int) builtInIdeas().size() + (int) plan.mine.size() - 1;
}
PaletteEntry paletteFrom(const Doc& d, int si, const std::string& name) {
    PaletteEntry e; e.name = name;
    if (si < 0 || si >= (int) d.plan.sections.size()) return e;
    const auto& sec = d.plan.sections[(size_t) si];
    e.look = sec; e.look.startBar = 0; e.look.endBar = 0; e.look.name = name;
    e.idea = ideaAt(d.plan, sec.idea);
    if (sec.lead >= 0) { e.hasLead = true; e.lead = ideaAt(d.plan, sec.lead); }
    if (sec.perc >= 0) { e.hasPerc = true; e.perc = ideaAt(d.plan, sec.perc); }
    auto tw = [&] (int idea, IdeaTweak& t) { auto it = d.plan.tweaks.find(idea); if (it != d.plan.tweaks.end()) t = it->second; auto m = sec.mix.find(idea); if (m != sec.mix.end()) { t.groupDb = m->second.groupDb; t.trackDb = m->second.trackDb; t.shortsDb = m->second.shortsDb; } };
    tw(sec.idea, e.ideaTweak); if (sec.lead >= 0) tw(sec.lead, e.leadTweak);
    e.look.mix.clear();
    e.colour = sec.colourSec >= 0 ? sec.colourSec : (int) d.plan.colour;
    e.ensemble = sec.ensembleSec != -2 ? sec.ensembleSec : d.plan.ensemble;
    if (sec.ensembleSec == -2) for (int p = 0; p < kParts; ++p) e.look.partOnSec[(size_t) p] = d.plan.partOn[(size_t) p];
    for (int p = 0; p < kParts; ++p) { const auto& c = sec.cells[(size_t) p]; if (c.role != Role::Auto || c.figure != Figure::Auto || c.art != Art::Auto || c.octave || c.level >= 0 || c.players || c.dbl || c.rate != Rate::Auto || c.also) ++e.changed; }
    return e;
}
std::string paletteSummary(const PaletteEntry& e) {
    std::string s = e.idea.name;
    if (e.hasLead) s += " + " + e.lead.name;
    if (e.hasPerc) s += " + " + e.perc.name;
    if (e.ensemble >= 0 && e.ensemble < (int) ensembles().size()) s += std::string(" \xc2\xb7 ") + ensembles()[(size_t) e.ensemble].name;
    s += std::string(" \xc2\xb7 ") + colourName((Colour) std::clamp(e.colour, 0, (int) Colour::Count - 1));
    if (e.look.speed) s += std::string(" \xc2\xb7 ") + speedName(e.look.speed);
    if (e.changed) s += " \xc2\xb7 " + std::to_string(e.changed) + (e.changed == 1 ? " instrument changed" : " instruments changed");
    return s;
}
int usePalette(Doc& d, int a, int b, const PaletteEntry& e) {
    if (d.plan.sections.empty() || b <= a) return 0;
    const int idea = findOrAddIdea(d.plan, e.idea);
    const int lead = e.hasLead ? findOrAddIdea(d.plan, e.lead) : -1;
    const int perc = e.hasPerc ? findOrAddIdea(d.plan, e.perc) : -1;
    int n = 0;
    for (int si : isolateBars(d, a, b)) {
        auto& sec = d.plan.sections[(size_t) si];
        if (sec.silent) continue;
        Section keep = sec;
        sec = e.look;
        sec.name = keep.name; sec.startBar = keep.startBar; sec.endBar = keep.endBar; sec.transIn = keep.transIn; sec.transBars = keep.transBars;
        sec.lineDyn = keep.lineDyn; sec.silent = false;
        sec.idea = idea; sec.lead = lead; sec.perc = perc;
        sec.colourSec = e.colour; sec.ensembleSec = e.ensemble < 0 ? -1 : e.ensemble;
        if (e.ensemble >= 0 && e.ensemble < (int) ensembles().size()) { const auto& ps = ensembles()[(size_t) e.ensemble].parts; for (int p = 0; p < kParts; ++p) sec.partOnSec[(size_t) p] = ps.empty() || std::find(ps.begin(), ps.end(), p) != ps.end(); }
        sec.mix.clear();
        auto putMix = [&] (int i, const IdeaTweak& t) { IdeaTweak m; m.groupDb = t.groupDb; m.trackDb = t.trackDb; m.shortsDb = t.shortsDb; if (m.mixed()) sec.mix[i] = m; };
        putMix(idea, e.ideaTweak); if (lead >= 0) putMix(lead, e.leadTweak);
        if (sec.energySec < 0 && e.ideaTweak.energy >= 0) sec.energySec = e.ideaTweak.energy;
        if (sec.densitySec < 0 && e.ideaTweak.density >= 0) sec.densitySec = e.ideaTweak.density;
        if (sec.regSec < 0 && e.ideaTweak.reg >= 0) sec.regSec = e.ideaTweak.reg;
        if (sec.swingSec < 0 && e.ideaTweak.swing >= 0) sec.swingSec = e.ideaTweak.swing;
        sec.percKept = false; sec.percPicked.clear();
        for (int x = sec.startBar; x < sec.endBar; ++x) d.plan.barIdea.erase(x);
        ++n;
    }
    return n;
}

} // namespace bt
