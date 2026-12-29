#include "orch/Orchestration.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>

namespace orch {

// ---------------------------------------------------------------- splitting

SplitReport splitVoices(std::vector<Note>& notes, const SplitSettings& s) {
    SplitReport rep;
    const int V = std::max(1, s.voices);
    std::sort(notes.begin(), notes.end(), [](auto& a, auto& b) { return a.start < b.start; });

    std::vector<int> lastPitch(V, -1);        // previous pitch of each voice
    std::vector<long> sounding(V, -1);        // index of the note currently held by each voice
    // Initial register guess: spread voices over the piece's pitch span.
    int lo = 127, hi = 0;
    for (auto& n : notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
    for (int v = 0; v < V; ++v) lastPitch[v] = V == 1 ? (lo + hi) / 2 : hi - (hi - lo) * v / (V - 1);

    // Register prior: where does each note sit among the notes sounding with it
    // (including notes that arrive while it still rings, e.g. the rest of an arpeggio)?
    // The lowest note of a sonority belongs to the bass, the highest to the top voice.
    std::vector<double> expected(notes.size(), -1.0);
    for (size_t i = 0; i < notes.size(); ++i) {
        std::vector<int> pitches;
        for (size_t j = 0; j < notes.size(); ++j) {
            const Note &a = notes[i], &b = notes[j];
            if (b.start > a.start + s.arpeggioLookahead) break;
            if (b.start < a.end && b.end > a.start) pitches.push_back(b.pitch);
        }
        std::sort(pitches.begin(), pitches.end());
        pitches.erase(std::unique(pitches.begin(), pitches.end()), pitches.end());
        if (pitches.size() < 2) continue;
        int below = (int)(std::lower_bound(pitches.begin(), pitches.end(), notes[i].pitch) - pitches.begin());
        int k = (int)pitches.size();
        expected[i] = (double)(k - 1 - below) * (V - 1) / (k - 1);   // 0 = top voice
    }

    const double INF = std::numeric_limits<double>::infinity();
    for (size_t g0 = 0; g0 < notes.size();) {
        size_t g1 = g0 + 1;
        while (g1 < notes.size() && notes[g1].start - notes[g0].start <= s.strumWindow) ++g1;
        std::vector<size_t> grp;
        for (size_t i = g0; i < g1; ++i) grp.push_back(i);
        std::sort(grp.begin(), grp.end(), [&](size_t a, size_t b) { return notes[a].pitch > notes[b].pitch; });
        const int K = (int)grp.size();
        const double t = notes[g0].start;
        if (K > 1) ++rep.chords;

        auto heldPitch = [&](int v) -> int {
            long id = sounding[v];
            return (id >= 0 && notes[id].end > t + 0.03) ? notes[id].pitch : -1;
        };
        auto cost = [&](int k, int v) {
            int q = notes[grp[k]].pitch;
            double c = s.leapWeight * std::abs(q - lastPitch[v]);
            if (heldPitch(v) >= 0) c += s.busyPenalty;
            if (expected[grp[k]] >= 0) c += s.registerWeight * std::fabs(v - expected[grp[k]]);
            for (int u = 0; u < V; ++u) {               // crossings vs voices still ringing
                int hp = heldPitch(u);
                if (u == v || hp < 0) continue;
                if (u < v && q > hp) c += s.crossPenalty + (q - hp);
                if (u > v && q < hp) c += s.crossPenalty + (hp - q);
            }
            if (K > 1 && k == 0 && v == 0) c -= s.outerBonus;
            if (K > 1 && k == K - 1 && v == V - 1) c -= s.outerBonus;
            return c;
        };

        // dp[k][v]: best cost having placed the first k notes (high->low) using voices < v
        std::vector<std::vector<double>> dp(K + 1, std::vector<double>(V + 1, INF));
        std::vector<std::vector<char>> how(K + 1, std::vector<char>(V + 1, 0));
        dp[0][0] = 0;
        for (int k = 0; k <= K; ++k)
            for (int v = 0; v <= V; ++v) {
                double cur = dp[k][v];
                if (cur == INF) continue;
                if (v < V && cur < dp[k][v + 1]) { dp[k][v + 1] = cur; how[k][v + 1] = 'S'; }            // skip voice
                if (k < K && cur + s.dropPenalty < dp[k + 1][v]) { dp[k + 1][v] = cur + s.dropPenalty; how[k + 1][v] = 'D'; }
                if (k < K && v < V) { double c = cur + cost(k, v); if (c < dp[k + 1][v + 1]) { dp[k + 1][v + 1] = c; how[k + 1][v + 1] = 'A'; } }
            }
        for (int k = K, v = V; k > 0 || v > 0;) {
            char h = how[k][v];
            if (h == 'S') --v;
            else if (h == 'D') { notes[grp[k - 1]].voice = -1; ++rep.dropped; --k; }
            else { size_t id = grp[k - 1]; notes[id].voice = v - 1; lastPitch[v - 1] = notes[id].pitch; sounding[v - 1] = (long)id; --k; --v; }
        }
        g0 = g1;
    }
    // each voice is a monophonic line: a new note ends the previous one
    for (int v = 0; v < V; ++v) {
        Note* prev = nullptr;
        for (auto& n : notes) {
            if (n.voice != v) continue;
            if (prev && prev->end > n.start - 0.005) prev->end = std::max(prev->start + 0.02, n.start - 0.005);
            prev = &n;
        }
    }
    return rep;
}

// ---------------------------------------------------------------- instruments

// Sounding ranges (what orchestral sample libraries expect), practical professional range.
static const std::vector<Instrument> kInstruments = {
    {"violin", 55, 100},   {"viola", 48, 88},      {"cello", 36, 81},      {"contrabass", 28, 67},
    {"flute", 60, 96},     {"oboe", 58, 91},       {"clarinet", 50, 91},   {"bassoon", 34, 75},
    {"horn", 35, 77},      {"trumpet", 54, 84},    {"trombone", 40, 72},   {"tuba", 26, 65},
    {"piccolo", 74, 108},  {"english-horn", 52, 81}, {"bass-clarinet", 38, 77}, {"contrabassoon", 22, 53},
    {"harp", 24, 103},     {"piano", 21, 108},     {"organ", 24, 96},      {"celesta", 60, 108},
    {"marimba", 45, 96},   {"vibraphone", 53, 89}, {"glockenspiel", 79, 108}, {"guitar", 40, 88}, {"bass-guitar", 28, 67},
    {"synth", 0, 127},     {"choir-soprano", 60, 81}, {"choir-alto", 53, 74}, {"choir-tenor", 48, 69}, {"choir-bass", 40, 62},
};

const Instrument* findInstrument(const std::string& name) {
    for (auto& i : kInstruments) if (i.name == name) return &i;
    return nullptr;
}
std::vector<std::string> instrumentNames() {
    std::vector<std::string> v;
    for (auto& i : kInstruments) v.push_back(i.name);
    return v;
}

int Ensemble::voices() const {
    int m = 0;
    for (auto& p : parts) m = std::max(m, p.sourceVoice + 1);
    return m;
}

Ensemble makeEnsemble(const std::string& spec) {
    Ensemble e; e.name = spec;
    if (spec == "strings")
        e.parts = {{"violin", 0, 0}, {"violin", 1, 0}, {"viola", 2, 0}, {"cello", 3, 0}, {"contrabass", 3, -1}};
    else if (spec == "quartet")
        e.parts = {{"violin", 0, 0}, {"violin", 1, 0}, {"viola", 2, 0}, {"cello", 3, 0}};
    else if (spec == "woodwinds")
        e.parts = {{"flute", 0, 1}, {"oboe", 1, 0}, {"clarinet", 2, 0}, {"bassoon", 3, 0}};
    else if (spec == "brass")
        e.parts = {{"trumpet", 0, 0}, {"horn", 1, 0}, {"trombone", 2, 0}, {"tuba", 3, -1}};
    else if (spec == "orchestra")
        e.parts = {{"flute", 0, 1}, {"violin", 0, 0}, {"violin", 1, 0}, {"horn", 1, 0}, {"viola", 2, 0},
                   {"cello", 3, 0}, {"contrabass", 3, -1}};
    else if (spec.rfind("solo:", 0) == 0)
        e.parts = {{spec.substr(5), 0, 0}};
    else {  // custom: "violin,viola,cello"
        std::stringstream ss(spec); std::string item; int v = 0;
        while (std::getline(ss, item, ',')) if (!item.empty()) e.parts.push_back({item, v++, 0});
    }
    for (auto& p : e.parts)
        if (!findInstrument(p.instrument)) throw std::runtime_error("unknown instrument: " + p.instrument);
    if (e.parts.empty()) throw std::runtime_error("empty ensemble: " + spec);
    return e;
}

// ---------------------------------------------------------------- orchestrate

std::vector<Part> orchestrate(const std::vector<Note>& voiced, const Ensemble& e) {
    static const char* roman[] = {"I", "II", "III", "IV", "V", "VI"};
    std::vector<Part> parts;
    std::map<std::string, int> seen;
    for (size_t pi = 0; pi < e.parts.size(); ++pi) {
        const PartSpec& spec = e.parts[pi];
        const Instrument* ins = findInstrument(spec.instrument);
        Part p; p.lowest = ins->lowest; p.highest = ins->highest; p.channel = (int)pi % 16;
        int same = 0;
        for (auto& o : e.parts) if (o.instrument == spec.instrument) ++same;
        std::string nm = ins->name; nm[0] = (char)std::toupper(nm[0]);
        int idx = seen[nm]++;
        p.name = same > 1 ? nm + " " + roman[std::min(idx, 5)] : nm;

        for (auto& n : voiced) if (spec.sourceVoice < 0 || n.voice == spec.sourceVoice) p.notes.push_back(n);
        int base = 12 * spec.octaveShift;
        if (!p.notes.empty()) {
            // whole-line octave choice: maximise notes in range, prefer the preset shift
            int bestShift = base; int bestIn = -1;
            for (int extra : {0, -12, 12, -24, 24}) {
                int in = 0;
                for (auto& n : p.notes) { int q = n.pitch + base + extra; in += (q >= ins->lowest && q <= ins->highest); }
                if (in > bestIn) { bestIn = in; bestShift = base + extra; }
            }
            for (auto& n : p.notes) {
                n.pitch += bestShift;
                while (n.pitch < ins->lowest) { n.pitch += 12; n.rangeFixed = true; }
                while (n.pitch > ins->highest) { n.pitch -= 12; n.rangeFixed = true; }
                if (n.rangeFixed) ++p.rangeFixes;
            }
            // octave fixes can stack two chord notes on the same key: keep one
            std::vector<Note> uniq;
            for (auto& n : p.notes) {
                bool dup = false;
                for (auto it = uniq.rbegin(); it != uniq.rend() && n.start - it->start < 0.1; ++it)
                    if (it->pitch == n.pitch && std::fabs(it->start - n.start) < 0.03) { it->velocity = std::max(it->velocity, n.velocity); it->end = std::max(it->end, n.end); dup = true; break; }
                if (!dup) uniq.push_back(n);
            }
            p.notes.swap(uniq);
        }
        parts.push_back(std::move(p));
    }
    return parts;
}

} // namespace orch
