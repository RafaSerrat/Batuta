// A second pair of ears: things an orchestrator would mention after a read-through (the tune
// covered, players pushed out of their comfortable range, muddy low chords, too many players for a
// quiet idea), each with a simple fix when there is one.
#include "Music.h"
#include <algorithm>
#include <cmath>

namespace bt {
namespace {
bool pitched(int p) { const Family f = part(p).family; return f != Family::Drums && p != Fr1 && p != Fr2; }
struct Span { double a, z; };
}

std::vector<Warning> checkArrangement(const Doc& d, const Arrangement& A) {
    std::vector<Warning> out;
    const auto& s = d.song; const auto& plan = d.plan;
    for (size_t si = 0; si < plan.sections.size() && si < A.cells.size(); ++si) {
        const auto& sec = plan.sections[si];
        const double t0 = s.barStart(sec.startBar), t1 = s.barStart(std::min(sec.endBar, s.bars));
        if (t1 <= t0) continue;
        const auto& cells = A.cells[si];
        auto inSec = [&] (const PNote& n) { return n.start >= t0 - 1e-6 && n.start < t1 - 1e-6; };
        auto melodyAt = [&] (double t) {
            int top = -1;
            for (int p = 0; p < kParts; ++p) if (cells[(size_t) p].role == Role::Melody)
                for (auto& n : A.parts[(size_t) p]) { if (n.start > t) break; if (n.start + n.len > t) top = std::max(top, n.pitch); }
            return top;
        };
        // 1. the tune covered
        for (int p = 0; p < kParts; ++p) {
            const Role r = cells[(size_t) p].role;
            if (!pitched(p) || p == Gl || p == Hp) continue;
            if (r != Role::Harmony && r != Role::Pad && r != Role::Colour && r != Role::Rhythm) continue;
            double above = 0, total = 0; int lowest = 127;
            for (auto& n : A.parts[(size_t) p]) {
                if (!inSec(n)) continue;
                total += n.len; lowest = std::min(lowest, n.pitch);
                const int m = melodyAt(n.start + std::min(0.1, n.len * 0.5));
                if (m >= 0 && n.pitch > m + 2 && n.pitch < m + 14) above += n.len;
            }
            if (total >= 2 && above / total > 0.4 && lowest - 12 >= part(p).low) {
                Warning w; w.kind = 0; w.section = (int) si; w.part = p; w.octave = -1;
                w.text = std::string(part(p).name) + " plays above the tune in " + sec.name + ": the tune can get covered";
                out.push_back(w);
            }
        }
        // 2. outside the comfortable range
        for (int p = 0; p < kParts; ++p) {
            if (!pitched(p) || cells[(size_t) p].role == Role::AsWritten) continue;
            const auto& pd = part(p);
            int cnt = 0, hi = 0, lo = 0;
            for (auto& n : A.parts[(size_t) p]) if (inSec(n)) { ++cnt; if (n.pitch > pd.comfortHigh) ++hi; if (n.pitch < pd.comfortLow) ++lo; }
            if (cnt < 4) continue;
            if (hi * 10 > cnt * 3 || lo * 10 > cnt * 3) {
                Warning w; w.kind = 1; w.section = (int) si; w.part = p;
                const bool high = hi >= lo;
                w.octave = high ? -1 : 1;
                // only offer the octave when it helps
                int ok = 0, okMoved = 0;
                for (auto& n : A.parts[(size_t) p]) if (inSec(n)) {
                    ok += n.pitch >= pd.comfortLow && n.pitch <= pd.comfortHigh;
                    const int q = n.pitch + 12 * w.octave; okMoved += q >= pd.comfortLow && q <= pd.comfortHigh;
                }
                if (okMoved <= ok) w.octave = 0;
                w.text = std::string(pd.name) + (high ? " plays very high in " : " plays very low in ") + sec.name + ": it can sound strained";
                out.push_back(w);
            }
        }
        // 3. muddy low chords and 4. too many players for a quiet idea
        int beats = 0, muddy = 0; double crowd = 0;
        std::array<int, kParts> blame {};
        for (double t = t0 + 0.05; t < t1; t += 1.0) {
            ++beats;
            std::vector<std::pair<int, int>> low;   // pitch, part
            int players = 0;
            for (int p = 0; p < kParts; ++p) {
                bool on = false;
                for (auto& n : A.parts[(size_t) p]) {
                    if (n.start > t) break;
                    if (n.start + n.len > t) { on = true; if (pitched(p) && n.pitch < 52) low.push_back({n.pitch, p}); }
                }
                players += on;
            }
            crowd += players;
            bool bad = false;
            for (size_t i = 0; i < low.size(); ++i) for (size_t j = i + 1; j < low.size(); ++j) {
                const int iv = std::abs(low[i].first - low[j].first);
                if (iv >= 1 && iv <= 4) {
                    bad = true;
                    for (auto q : {low[i], low[j]}) { const Role r = cells[(size_t) q.second].role; if (r != Role::Bass) ++blame[(size_t) q.second]; }
                }
            }
            muddy += bad;
        }
        if (beats >= 4 && muddy * 4 > beats) {
            int culprit = -1;
            for (int p = 0; p < kParts; ++p) if (blame[(size_t) p] > 0 && (culprit < 0 || blame[(size_t) p] > blame[(size_t) culprit])) culprit = p;
            Warning w; w.kind = 2; w.section = (int) si; w.part = culprit; w.octave = 0;
            if (culprit >= 0) {   // an octave up, when the part is still comfortable there
                int n = 0, fits = 0;
                for (auto& x : A.parts[(size_t) culprit]) if (inSec(x)) { ++n; fits += x.pitch + 12 <= part(culprit).comfortHigh; }
                if (n > 0 && fits * 10 >= n * 8) w.octave = 1;
            }
            w.text = "Low chords sound muddy in " + sec.name + (culprit >= 0 ? std::string(": ") + part(culprit).name + " is close to the bass down low" : std::string(": notes close together under E3"));
            out.push_back(w);
        }
        if (beats >= 4 && crowd / beats > 11.0 && tweaked(plan, sec.idea).energy < 0.45f) {
            Warning w; w.kind = 3; w.section = (int) si;
            w.text = "Many instruments at once for a quiet idea in " + sec.name + ": try the Chamber or Transparent colour, or rest a few";
            out.push_back(w);
        }
    }
    return out;
}

void applyWarningFix(Plan& plan, const Warning& w) {
    if (w.section < 0 || w.section >= (int) plan.sections.size() || w.part < 0 || w.part >= kParts || w.octave == 0) return;
    auto& c = plan.sections[(size_t) w.section].cells[(size_t) w.part];
    c.octave = std::clamp(c.octave + w.octave, -2, 2);
}
}
