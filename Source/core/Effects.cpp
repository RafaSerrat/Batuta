// 1.68: effects on keys. One octave of your keyboard plays orchestral effects on the chord you hold (or the song's chord
// there), in the key: hits, swells, a braam, risers, falls, a harp glissando, rolls. Each is a few notes per instrument,
// in beats from now; Batuta sends them out once (the effect queue of the Link channel), whatever else plays.
#include "Music.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace bt {

const std::vector<std::string>& effectNames() {
    static const std::vector<std::string> v = {"Hit", "Low boom", "Swell", "Braam", "Riser", "Fall", "Harp glissando", "Timpani roll", "Cymbal swell", "Woodwind run", "Stinger", "Tutti hold"};
    return v;
}

namespace {
// the chord's notes in a part's range, around the middle of where it sings best
std::vector<int> voiced(int p, const std::vector<int>& pcs, int count, int shift = 0) {
    const auto& d = part(p);
    std::vector<int> out;
    if (pcs.empty()) return out;
    const int mid = (d.comfortLow + d.comfortHigh) / 2 + shift;
    int start = mid - 6;
    for (int k = start; (int) out.size() < count && k <= d.high; ++k) if (k >= d.low && std::find(pcs.begin(), pcs.end(), ((k % 12) + 12) % 12) != pcs.end()) out.push_back(k);
    return out;
}
int rootIn(int p, int root, int shift = 0) {
    const auto& d = part(p);
    int k = d.comfortLow + shift; while (((k % 12) + 12) % 12 != root) ++k;
    while (k > d.high) k -= 12; while (k < d.low) k += 12;
    return k;
}
// the scale from `from` up, n notes (with the chord's notes in it)
std::vector<int> scaleUp(int from, const std::vector<int>& sc, int n, int hi) {
    std::vector<int> v;
    for (int k = from; (int) v.size() < n && k <= hi; ++k) if (std::find(sc.begin(), sc.end(), ((k % 12) + 12) % 12) != sc.end()) v.push_back(k);
    return v;
}
int drumKey(int p) { const int h = part(p).hits[0]; return h >= 0 ? h : 60; }
}

std::vector<FxNote> effectNotes(const Song& s, int kind, const std::vector<int>& heldIn, int bar, int velocity) {
    std::vector<FxNote> v;
    // the chord: the keys you hold, else the song's chord here
    std::vector<int> pcs; int root = -1;
    for (int k : heldIn) { const int q = ((k % 12) + 12) % 12; if (std::find(pcs.begin(), pcs.end(), q) == pcs.end()) pcs.push_back(q); }
    if (!heldIn.empty()) root = ((*std::min_element(heldIn.begin(), heldIn.end())) % 12 + 12) % 12;
    if (pcs.empty()) if (const ChordSpan* c = s.chordAt(s.barStart(std::max(0, bar)) + 0.01)) if (c->chord.valid()) {
        for (int q : orch::chordPcs(c->chord)) pcs.push_back(((q % 12) + 12) % 12);
        root = c->chord.bass >= 0 ? c->chord.bass : c->chord.root;
    }
    if (pcs.empty()) { const auto sc = liveScaleFor(s, std::max(0, bar)); if (!sc.empty()) { root = sc[0]; pcs = {sc[0], (sc[0] + (sc.size() > 2 ? (sc[2] - sc[0] + 12) % 12 : 4)) % 12, (sc[0] + 7) % 12}; } }
    if (pcs.empty()) { root = 0; pcs = {0, 4, 7}; }
    if (root < 0) root = pcs[0];
    std::vector<int> sc = liveScaleFor(s, std::max(0, bar));
    for (int q : pcs) if (std::find(sc.begin(), sc.end(), q) == sc.end()) sc.push_back(q);
    const double bl = s.barLen(std::max(0, bar));
    const int vel = std::clamp(velocity, 30, 127);
    auto add = [&] (int p, double at, double len, int pitch, int vl, Art a, int c0 = -1, int c1 = -1, bool held = false) {
        FxNote n; n.part = p; n.at = at; n.len = len; n.pitch = pitch; n.vel = std::clamp(vl, 1, 127); n.art = a; n.ccFrom = c0; n.ccTo = c1; n.held = held; v.push_back(n);
    };
    auto chord = [&] (int p, double at, double len, int count, int vl, Art a, int c0 = -1, int c1 = -1, bool held = false, int shift = 0) {
        for (int k : voiced(p, pcs, count, shift)) add(p, at, len, k, vl, a, c0, c1, held);
    };
    switch (kind) {
        case 0:   // Hit: the whole orchestra strikes your chord, the drums and a crash with it
            for (int p : {V1, V2, Va}) chord(p, 0, 0.5, 2, vel, Art::Marcato);
            for (int p : {Hn, Tp, Tb}) chord(p, 0, 0.5, 2, vel, Art::Marcato);
            for (int p : {Vc, Cb, Tu}) add(p, 0, 0.5, rootIn(p, root), vel, Art::Marcato);
            add(Ti, 0, 1.0, rootIn(Ti, root), vel, Art::Auto);
            add(Bd, 0, 1.0, drumKey(Bd), vel, Art::Auto);
            add(Cy, 0, 4.0, drumKey(Cy), vel, Art::Auto);
            break;
        case 1:   // Low boom: the bass drum, the toms, timpani and the low strings and brass on the root
            for (int p : {Vc, Cb, Tb, Tu}) add(p, 0, 1.5, rootIn(p, root), vel, Art::Marcato);
            add(Ti, 0, 2.0, rootIn(Ti, root), vel, Art::Auto);
            add(Bd, 0, 2.0, drumKey(Bd), vel, Art::Auto);
            add(Tm, 0, 1.0, drumKey(Tm), vel - 10, Art::Auto);
            break;
        case 2:   // Swell: brass and strings grow on your chord over a bar
            for (int p : {V1, V2, Va, Vc}) chord(p, 0, bl, 2, vel, Art::Sustain, 25, 120);
            for (int p : {Hn, Tb}) chord(p, 0, bl, 2, vel, Art::Sustain, 25, 120);
            add(Cb, 0, bl, rootIn(Cb, root), vel, Art::Sustain, 25, 120);
            break;
        case 3:   // Braam: low brass and basses, loud then holding, on the root and fifth
            for (int p : {Tb, Tu, Hn}) { add(p, 0, 2 * bl, rootIn(p, root), vel, Art::Sustain, 127, 70); add(p, 0, 2 * bl, rootIn(p, (root + 7) % 12), vel, Art::Sustain, 127, 70); }
            for (int p : {Vc, Cb}) add(p, 0, 2 * bl, rootIn(p, root), vel, Art::Sustain, 127, 70);
            add(Bd, 0, 2.0, drumKey(Bd), vel, Art::Auto);
            break;
        case 4: {   // Riser: the strings climb the scale in tremolo over two bars, growing; a cymbal and timpani roll with them
            const double len = 2 * bl;
            for (int p : {V1, V2, Va}) {
                const auto& d = part(p);
                auto up = scaleUp(std::max(d.low, d.comfortLow - 2), sc, 16, d.high);
                if (up.empty()) continue;
                const double step = len / (double) up.size();
                for (size_t i = 0; i < up.size(); ++i) add(p, step * (double) i, step, up[i], vel - 20 + (int) (30 * i / up.size()), Art::Tremolo, 30 + (int) (90 * i / up.size()), 30 + (int) (90 * (i + 1) / up.size()));
            }
            add(Vc, 0, len, rootIn(Vc, root), vel, Art::Tremolo, 30, 120);
            add(Cy, 0, len, drumKey(Cy), vel - 20, Art::Roll, 20, 127);
            add(Ti, 0, len, rootIn(Ti, root), vel - 20, Art::Roll, 20, 127);
            break;
        }
        case 5: {   // Fall: violins and flutes fall down the scale in sixteenths over a bar
            for (int p : {V1, V2, Fl}) {
                const auto& d = part(p);
                auto up = scaleUp(std::max(d.low, d.comfortHigh - 14), sc, 16, d.high);
                if (up.empty()) continue;
                std::reverse(up.begin(), up.end());
                const double step = bl / (double) up.size();
                for (size_t i = 0; i < up.size(); ++i) add(p, step * (double) i, step * 1.1, up[i], vel - (int) (30 * i / up.size()), p == Fl ? Art::Legato : Art::Spiccato);
            }
            break;
        }
        case 6: {   // Harp glissando: up two octaves of the scale in one beat, the celesta with it
            for (int p : {Hp, Pn2}) {
                const auto& d = part(p);
                auto up = scaleUp(std::max(d.low, d.comfortLow), sc, 15, d.high);
                if (up.empty()) continue;
                const double step = 1.0 / (double) up.size();
                for (size_t i = 0; i < up.size(); ++i) add(p, step * (double) i, 1.5, up[i], vel - 10, Art::Auto);
            }
            break;
        }
        case 7:   // Timpani roll: as long as you hold the key, growing
            add(Ti, 0, 64.0, rootIn(Ti, root), vel, Art::Roll, 30, 127, true);
            break;
        case 8:   // Cymbal swell: a suspended cymbal grows as long as you hold the key, the bass drum softly under it
            add(Cy, 0, 64.0, drumKey(Cy), vel, Art::Roll, 15, 127, true);
            break;
        case 9: {   // Woodwind run: flutes and clarinets run up the scale in sixteenths over a bar
            for (int p : {Fl, Cl, Ob}) {
                const auto& d = part(p);
                auto up = scaleUp(std::max(d.low, d.comfortLow), sc, 16, d.high);
                if (up.empty()) continue;
                const double step = bl / (double) up.size();
                for (size_t i = 0; i < up.size(); ++i) add(p, step * (double) i, step * 1.1, up[i], vel - 15 + (int) (20 * i / up.size()), Art::Legato);
            }
            break;
        }
        case 10:   // Stinger: short and loud, the brass and strings sforzando, timpani and a crash
            for (int p : {Hn, Tp, Tb}) chord(p, 0, 0.25, 3, 127, Art::Sfz);
            for (int p : {V1, V2, Va, Vc}) chord(p, 0, 0.25, 2, 127, Art::Marcato);
            add(Cb, 0, 0.25, rootIn(Cb, root), 127, Art::Marcato);
            add(Ti, 0, 0.5, rootIn(Ti, root), 127, Art::Auto);
            add(Cy, 0, 3.0, drumKey(Cy), 120, Art::Auto);
            break;
        case 11:   // Tutti hold: everyone holds your chord as long as you hold the key
            for (int p : {Fl, Ob, Cl, Hn, Tp, Tb, V1, V2, Va}) chord(p, 0, 64.0, 2, vel, Art::Sustain, 100, 100, true);
            for (int p : {Bn, Vc, Cb, Tu}) add(p, 0, 64.0, rootIn(p, root), vel, Art::Sustain, 100, 100, true);
            break;
        default: break;
    }
    return v;
}

} // namespace bt
