#include "orch/Arranger.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace orch {

// ------------------------------------------------------------------ instruments
// Sounding ranges, MIDI numbers. Comfort = the register where the instrument
// sounds its best without strain (orchestration texts: Adler, Piston, Rimsky-Korsakov).
static const std::vector<InstrumentInfo> kInfo = {
    {"piccolo",       "Piccolo",        74, 108, 79, 103, Family::Woodwinds, false},
    {"flute",         "Flute",          60, 96,  62, 93,  Family::Woodwinds, false},
    {"oboe",          "Oboe",           58, 91,  60, 86,  Family::Woodwinds, false},
    {"english-horn",  "English horn",   52, 81,  55, 78,  Family::Woodwinds, false},
    {"clarinet",      "Clarinet",       50, 91,  52, 86,  Family::Woodwinds, false},
    {"bass-clarinet", "Bass clarinet",  34, 75,  38, 70,  Family::Woodwinds, false},
    {"bassoon",       "Bassoon",        34, 75,  36, 70,  Family::Woodwinds, false},
    {"contrabassoon", "Contrabassoon",  22, 53,  24, 50,  Family::Woodwinds, false},
    {"horn",          "Horn",           34, 77,  41, 72,  Family::Brass, false},
    {"trumpet",       "Trumpet",        54, 84,  58, 81,  Family::Brass, false},
    {"trombone",      "Trombone",       40, 72,  43, 70,  Family::Brass, false},
    {"bass-trombone", "Bass trombone",  34, 67,  36, 62,  Family::Brass, false},
    {"tuba",          "Tuba",           26, 65,  29, 58,  Family::Brass, false},
    {"glockenspiel",  "Glockenspiel",   79, 108, 79, 108, Family::Percussion, false},
    {"celesta",       "Celesta",        60, 108, 60, 100, Family::Keys, true},
    {"harp",          "Harp",           24, 103, 31, 96,  Family::Keys, true},
    {"piano",         "Piano",          21, 108, 28, 100, Family::Keys, true},
    {"organ",         "Organ",          24, 96,  28, 91,  Family::Keys, true},
    {"marimba",       "Marimba",        45, 96,  45, 91,  Family::Percussion, true},
    {"vibraphone",    "Vibraphone",     53, 89,  53, 89,  Family::Percussion, true},
    {"guitar",        "Guitar",         40, 88,  40, 81,  Family::Other, true},
    {"bass-guitar",   "Bass guitar",    28, 67,  28, 60,  Family::Other, false},
    {"synth",         "Synth",          0, 127,  24, 108, Family::Other, true},
    {"violin",        "Violin",         55, 100, 55, 93,  Family::Strings, false},
    {"viola",         "Viola",          48, 88,  48, 81,  Family::Strings, false},
    {"cello",         "Cello",          36, 81,  36, 74,  Family::Strings, false},
    {"contrabass",    "Contrabass",     28, 67,  28, 60,  Family::Strings, false},
    {"choir-soprano", "Sopranos",       60, 81,  62, 79,  Family::Voices, false},
    {"choir-alto",    "Altos",          53, 74,  55, 72,  Family::Voices, false},
    {"choir-tenor",   "Tenors",         48, 69,  50, 67,  Family::Voices, false},
    {"choir-bass",    "Basses",         40, 62,  41, 60,  Family::Voices, false},
};

const std::vector<InstrumentInfo>& allInstruments() { return kInfo; }
const InstrumentInfo* instrumentInfo(const std::string& id) {
    for (auto& i : kInfo) if (i.id == id) return &i;
    return nullptr;
}

// ------------------------------------------------------------------ presets

static Seat seat(const std::string& id, const std::string& ins, const std::string& label, bool on = true) {
    Seat s; s.id = id; s.instrument = ins; s.label = label; s.enabled = on; return s;
}

bool isEnsemblePreset(const std::string& p) {
    return p == "strings" || p == "quartet" || p == "chamber" || p == "woodwinds" || p == "brass" || p == "choir" || p == "orchestra";
}

std::vector<Seat> ensembleSeats(const std::string& p) {
    if (p == "strings")
        return {seat("violin1", "violin", "Violin I"), seat("violin2", "violin", "Violin II"), seat("viola", "viola", "Viola"),
                seat("cello", "cello", "Cello"), seat("contrabass", "contrabass", "Contrabass")};
    if (p == "quartet")
        return {seat("violin1", "violin", "Violin I"), seat("violin2", "violin", "Violin II"), seat("viola", "viola", "Viola"),
                seat("cello", "cello", "Cello")};
    if (p == "chamber")
        return {seat("flute", "flute", "Flute"), seat("clarinet", "clarinet", "Clarinet"), seat("horn", "horn", "Horn"),
                seat("violin1", "violin", "Violin"), seat("viola", "viola", "Viola"), seat("cello", "cello", "Cello"),
                seat("harp", "harp", "Harp", false), seat("piano", "piano", "Piano", false)};
    if (p == "woodwinds")
        return {seat("piccolo", "piccolo", "Piccolo", false), seat("flute", "flute", "Flute"), seat("oboe", "oboe", "Oboe"),
                seat("english-horn", "english-horn", "English horn", false), seat("clarinet", "clarinet", "Clarinet"),
                seat("bass-clarinet", "bass-clarinet", "Bass clarinet", false), seat("bassoon", "bassoon", "Bassoon"),
                seat("contrabassoon", "contrabassoon", "Contrabassoon", false)};
    if (p == "brass")
        return {seat("horn", "horn", "Horn"), seat("trumpet", "trumpet", "Trumpet"), seat("trombone", "trombone", "Trombone"),
                seat("bass-trombone", "bass-trombone", "Bass trombone", false), seat("tuba", "tuba", "Tuba")};
    if (p == "choir")
        return {seat("soprano", "choir-soprano", "Sopranos"), seat("alto", "choir-alto", "Altos"),
                seat("tenor", "choir-tenor", "Tenors"), seat("bass", "choir-bass", "Basses")};
    if (p == "orchestra")
        return {seat("piccolo", "piccolo", "Piccolo", false), seat("flute", "flute", "Flute"), seat("oboe", "oboe", "Oboe"),
                seat("english-horn", "english-horn", "English horn", false), seat("clarinet", "clarinet", "Clarinet"),
                seat("bass-clarinet", "bass-clarinet", "Bass clarinet", false), seat("bassoon", "bassoon", "Bassoon"),
                seat("contrabassoon", "contrabassoon", "Contrabassoon", false),
                seat("horn", "horn", "Horn"), seat("trumpet", "trumpet", "Trumpet"), seat("trombone", "trombone", "Trombone"),
                seat("bass-trombone", "bass-trombone", "Bass trombone", false), seat("tuba", "tuba", "Tuba"),
                seat("glockenspiel", "glockenspiel", "Glockenspiel", false), seat("celesta", "celesta", "Celesta", false),
                seat("harp", "harp", "Harp", false), seat("piano", "piano", "Piano", false),
                seat("violin1", "violin", "Violin I"), seat("violin2", "violin", "Violin II"), seat("viola", "viola", "Viola"),
                seat("cello", "cello", "Cello"), seat("contrabass", "contrabass", "Contrabass")};
    if (auto* i = instrumentInfo(p)) return {seat(p, p, i->label)};
    return {};
}

const char* colourName(Colour c) {
    switch (c) {
        case Colour::Balanced: return "Balanced";
        case Colour::Warm: return "Warm";
        case Colour::Bright: return "Bright";
        case Colour::Dark: return "Dark";
        case Colour::Transparent: return "Transparent";
        case Colour::Epic: return "Epic";
        case Colour::Chamber: return "Chamber";
    }
    return "";
}
const char* colourDescription(Colour c) {
    switch (c) {
        case Colour::Balanced: return "Strings lead, winds double the melody an octave up, basses an octave down.";
        case Colour::Warm: return "Horns, clarinets and violas carry the lines. No piccolo or bright trumpet.";
        case Colour::Bright: return "Flutes, piccolo and glockenspiel double the melody in octaves above; trumpets lead.";
        case Colour::Dark: return "Low register: violas, cellos, clarinets and horns take the melody an octave down.";
        case Colour::Transparent: return "Woodwind solos over light strings. No brass, few doublings.";
        case Colour::Epic: return "Tutti: melody in octaves across violins, winds and trumpets, low brass on the bass.";
        case Colour::Chamber: return "One instrument per line, no doublings. Clear and intimate.";
    }
    return "";
}

// ------------------------------------------------------------------ affinities

struct Affinity { float melody, harmony, bass; };
static Affinity baseAffinity(const std::string& ins) {
    static const std::map<std::string, Affinity> a = {
        {"piccolo", {0.55f, 0.05f, 0.0f}}, {"flute", {0.9f, 0.5f, 0.0f}}, {"oboe", {0.85f, 0.5f, 0.0f}},
        {"english-horn", {0.7f, 0.6f, 0.1f}}, {"clarinet", {0.8f, 0.8f, 0.2f}}, {"bass-clarinet", {0.2f, 0.6f, 0.7f}},
        {"bassoon", {0.3f, 0.6f, 0.85f}}, {"contrabassoon", {0.0f, 0.1f, 0.8f}},
        {"horn", {0.7f, 0.9f, 0.3f}}, {"trumpet", {0.85f, 0.5f, 0.0f}}, {"trombone", {0.3f, 0.75f, 0.7f}},
        {"bass-trombone", {0.05f, 0.4f, 0.85f}}, {"tuba", {0.0f, 0.1f, 0.9f}},
        {"glockenspiel", {0.5f, 0.0f, 0.0f}}, {"celesta", {0.6f, 0.3f, 0.0f}}, {"harp", {0.4f, 0.6f, 0.4f}},
        {"piano", {0.6f, 0.6f, 0.6f}}, {"organ", {0.5f, 0.7f, 0.7f}}, {"marimba", {0.6f, 0.4f, 0.2f}},
        {"vibraphone", {0.6f, 0.5f, 0.0f}}, {"guitar", {0.6f, 0.6f, 0.4f}}, {"bass-guitar", {0.0f, 0.1f, 0.9f}},
        {"synth", {0.7f, 0.7f, 0.7f}},
        {"violin", {0.95f, 0.8f, 0.0f}}, {"viola", {0.5f, 0.9f, 0.3f}}, {"cello", {0.6f, 0.6f, 0.95f}},
        {"contrabass", {0.0f, 0.05f, 0.9f}},
        {"choir-soprano", {0.95f, 0.5f, 0.0f}}, {"choir-alto", {0.4f, 0.95f, 0.0f}}, {"choir-tenor", {0.3f, 0.95f, 0.3f}},
        {"choir-bass", {0.0f, 0.3f, 0.95f}},
    };
    auto it = a.find(ins);
    return it != a.end() ? it->second : Affinity{0.5f, 0.5f, 0.5f};
}

// How a colour changes an instrument's appetite for each role. 0 = rests in this colour.
static Affinity colourMul(Colour c, const InstrumentInfo& i) {
    const std::string& id = i.id;
    auto is = [&](std::initializer_list<const char*> l) { for (auto* s : l) if (id == s) return true; return false; };
    switch (c) {
        case Colour::Balanced:
            if (is({"trumpet", "trombone", "tuba", "bass-trombone"})) return {0.8f, 0.8f, 0.8f};
            if (is({"piccolo", "glockenspiel"})) return {0.8f, 0.0f, 0.0f};
            return {1, 1, 1};
        case Colour::Warm:
            if (is({"piccolo", "glockenspiel", "celesta"})) return {0, 0, 0};
            if (is({"trumpet"})) return {0.4f, 0.6f, 0};
            if (is({"oboe"})) return {0.5f, 0.6f, 0};
            if (is({"flute"})) return {0.6f, 0.8f, 0};
            if (is({"horn", "clarinet"})) return {1.3f, 1.2f, 1};
            if (is({"cello", "viola"})) return {1.25f, 1.1f, 1};
            return {1, 1, 1};
        case Colour::Bright:
            if (is({"piccolo", "glockenspiel"})) return {1.6f, 0, 0};
            if (is({"flute", "trumpet"})) return {1.25f, 1, 0};
            if (is({"oboe", "celesta"})) return {1.1f, 1, 0};
            if (is({"bassoon", "contrabassoon", "tuba", "bass-trombone", "bass-clarinet"})) return {0, 0.4f, 0.8f};
            return {1, 1, 1};
        case Colour::Dark:
            if (is({"piccolo", "flute", "oboe", "trumpet", "glockenspiel", "celesta"})) return {0, 0, 0};
            if (is({"viola", "cello", "bass-clarinet"})) return {1.5f, 1.2f, 1};
            if (is({"clarinet", "horn", "english-horn"})) return {1.25f, 1.2f, 1};
            if (is({"violin"})) return {0.7f, 0.9f, 0};
            return {1, 1, 1.1f};
        case Colour::Transparent:
            if (i.family == Family::Brass && id != "horn") return {0, 0, 0};
            if (id == "horn") return {0.4f, 0.6f, 0};
            if (i.family == Family::Percussion || id == "contrabassoon" || id == "contrabass") return {0, 0, 0};
            if (i.family == Family::Woodwinds) return {1.3f, 1, 1};
            if (i.family == Family::Strings) return {0.8f, 1.1f, 1};
            return {1, 1, 1};
        case Colour::Epic:
            if (i.family == Family::Brass) return {1.3f, 1.3f, 1.3f};
            return {1.1f, 1.1f, 1.1f};
        case Colour::Chamber:
            if (is({"piccolo", "glockenspiel", "contrabassoon", "contrabass", "tuba", "bass-trombone"})) return {0, 0, 0};
            return {1, 1, 1};
    }
    return {1, 1, 1};
}

static float roleValue(const Affinity& a, Role r) { return r == Role::Melody ? a.melody : r == Role::Harmony ? a.harmony : a.bass; }

// ------------------------------------------------------------------ spacing

static int lowIntervalLimit(int interval) {
    // lowest pitch the lower note of this interval should sit on before the chord turns muddy
    static const int lim[12] = {0, 52, 51, 48, 46, 46, 47, 34, 41, 41, 41, 41};
    return interval > 0 && interval < 12 ? lim[interval] : 0;
}

int linesNeeded(const ArrangeSettings&, bool monoInput) { return monoInput ? 1 : 4; }

void applySpacing(std::vector<Note>& v, int V, Spacing spacing, ArrangeReport* rep) {
    if (V < 2) return;
    auto soundingIn = [&](int voice, double t) -> Note* {
        for (auto& n : v) if (n.voice == voice && n.start <= t + 0.03 && n.end > t + 0.01) return &n;
        return nullptr;
    };
    int moves = 0, fixes = 0;
    // 1. close / open / auto placement of the inner voices
    if (V >= 3) {
        for (auto& h : v) {
            if (h.voice <= 0 || h.voice >= V - 1) continue;
            const Note* m = soundingIn(0, h.start);
            const Note* b = soundingIn(V - 1, h.start);
            const int before = h.pitch;
            if (m) {
                if (spacing == Spacing::Close || spacing == Spacing::Open) {
                    while (h.pitch >= m->pitch) h.pitch -= 12;
                    while (h.pitch < m->pitch - 12) h.pitch += 12;
                    if (spacing == Spacing::Open && h.voice >= 2) h.pitch -= 12;   // drop the lower inner voice
                } else {
                    // Auto: no gap wider than an octave between the melody and the voice below it
                    if (h.voice == 1) while (m->pitch - h.pitch > 12 && h.pitch + 12 < m->pitch) h.pitch += 12;
                }
            }
            if (b) while (h.pitch <= b->pitch && h.pitch + 12 < (m ? m->pitch : 128)) h.pitch += 12;
            if (h.pitch != before) ++moves;
        }
    }
    // 2. low-interval limits: thirds and seconds low down become mud
    for (auto& n : v) {
        if (n.voice < 0) continue;
        for (auto& o : v) {
            if (&o == &n || o.voice < 0 || o.voice == n.voice) continue;
            if (!(o.start <= n.start + 0.03 && o.end > n.start + 0.01)) continue;
            Note& lo = o.pitch < n.pitch ? o : n;
            Note& up = o.pitch < n.pitch ? n : o;
            const int iv = up.pitch - lo.pitch;
            if (iv <= 0 || iv >= 12 || lo.pitch >= lowIntervalLimit(iv)) continue;
            const Note* m = soundingIn(0, n.start);
            if (up.voice != 0 && (!m || up.pitch + 12 < m->pitch || up.voice == V - 1)) { up.pitch += 12; ++fixes; }
            else if (lo.voice == V - 1 && lo.pitch - 12 >= 28) { lo.pitch -= 12; ++fixes; }
            else if (lo.voice != 0 && lo.voice != V - 1) { lo.pitch -= 12; ++fixes; }
        }
    }
    if (rep) { rep->spacingMoves += moves; rep->lowIntervalFixes += fixes; }
}

// ------------------------------------------------------------------ key and voice leading

KeyGuess detectKey(const std::vector<Note>& notes) {
    static const double major[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
    static const double minor[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
    double w[12] = {0};
    for (auto& n : notes) w[((n.pitch % 12) + 12) % 12] += std::max(0.05, n.end - n.start);
    auto corr = [&](const double* prof, int tonic) {
        double mx = 0, my = 0;
        for (int i = 0; i < 12; ++i) { mx += w[i]; my += prof[i]; }
        mx /= 12; my /= 12;
        double sxy = 0, sxx = 0, syy = 0;
        for (int i = 0; i < 12; ++i) {
            const double x = w[(i + tonic) % 12] - mx, y = prof[i] - my;
            sxy += x * y; sxx += x * x; syy += y * y;
        }
        return sxx > 0 && syy > 0 ? sxy / std::sqrt(sxx * syy) : 0.0;
    };
    KeyGuess best; double bc = -2;
    for (int t = 0; t < 12; ++t)
        for (int m = 0; m < 2; ++m) {
            const double c = corr(m ? minor : major, t);
            if (c > bc) { bc = c; best.tonic = t; best.minor = m == 1; }
        }
    best.strength = (float)bc;
    return best;
}

const char* keyName(int tonic, bool minor) {
    static const char* maj[12] = {"C major", "D-flat major", "D major", "E-flat major", "E major", "F major", "F-sharp major", "G major", "A-flat major", "A major", "B-flat major", "B major"};
    static const char* mnr[12] = {"C minor", "C-sharp minor", "D minor", "E-flat minor", "E minor", "F minor", "F-sharp minor", "G minor", "G-sharp minor", "A minor", "B-flat minor", "B minor"};
    return tonic < 0 ? "" : minor ? mnr[tonic % 12] : maj[tonic % 12];
}

void checkVoiceLeading(std::vector<Note>& v, int V, ArrangeReport* rep) {
    if (V < 2 || v.empty()) return;
    const KeyGuess key = detectKey(v);
    const int leading = (key.tonic + 11) % 12;   // the raised seventh in minor too
    // onsets where something new starts
    std::vector<double> onsets;
    {
        std::vector<double> t; for (auto& n : v) if (n.voice >= 0) t.push_back(n.start);
        std::sort(t.begin(), t.end());
        for (double x : t) if (onsets.empty() || x - onsets.back() > 0.05) onsets.push_back(x);
    }
    auto at = [&](int voice, double t) -> Note* {
        Note* best = nullptr;
        for (auto& n : v) if (n.voice == voice && n.start <= t + 0.05 && n.end > t + 0.01) { if (!best || n.start > best->start) best = &n; }
        return best;
    };
    auto inner = [&](int voice) { return voice > 0 && voice < V - 1; };
    int octaves = 0, fifths = 0, lt = 0;
    std::vector<Note*> prev((size_t)V, nullptr);
    for (double t : onsets) {
        std::vector<Note*> cur((size_t)V, nullptr);
        for (int a = 0; a < V; ++a) cur[(size_t)a] = at(a, t);
        // doubled leading tone, among notes starting here
        std::vector<int> onLt;
        for (int a = 0; a < V; ++a)
            if (cur[(size_t)a] && std::fabs(cur[(size_t)a]->start - t) < 0.06 && ((cur[(size_t)a]->pitch % 12) + 12) % 12 == leading) onLt.push_back(a);
        if (onLt.size() >= 2)
            for (int a : onLt) if (inner(a) && onLt.size() >= 2) { cur[(size_t)a]->voice = -1; cur[(size_t)a] = nullptr; ++lt; onLt.erase(std::find(onLt.begin(), onLt.end(), a)); break; }
        // parallels between every pair of lines that both move, in the same direction
        for (int a = 0; a < V; ++a)
            for (int b = a + 1; b < V; ++b) {
                Note *pa = prev[(size_t)a], *pb = prev[(size_t)b], *ca = cur[(size_t)a], *cb = cur[(size_t)b];
                if (!pa || !pb || !ca || !cb || ca == pa || cb == pb) continue;
                const int da = ca->pitch - pa->pitch, db = cb->pitch - pb->pitch;
                if (da == 0 || db == 0 || (da > 0) != (db > 0)) continue;
                const int i0 = std::abs(pa->pitch - pb->pitch) % 12, i1 = std::abs(ca->pitch - cb->pitch) % 12;
                if (i0 == 0 && i1 == 0) {
                    const int drop = inner(b) ? b : inner(a) ? a : -1;   // the outer voices stay
                    if (drop >= 0) { cur[(size_t)drop]->voice = -1; cur[(size_t)drop] = nullptr; ++octaves; }
                } else if (i0 == 7 && i1 == 7) {
                    ++fifths;
                }
            }
        for (int a = 0; a < V; ++a) if (cur[(size_t)a]) prev[(size_t)a] = cur[(size_t)a];
    }
    if (rep) {
        rep->tonic = key.tonic; rep->minor = key.minor;
        rep->parallelOctavesRemoved += octaves; rep->leadingToneFixes += lt; rep->parallelFifths += fifths;
    }
}

// ------------------------------------------------------------------ arrange

namespace {
struct Line { std::vector<const Note*> notes; Role role; int voice; double median = 60; };

float fitOf(const Line& l, int lowest, int highest, int cLow, int cHigh, int shift) {
    if (l.notes.empty()) return 0;
    float s = 0;
    for (auto* n : l.notes) {
        const int q = n->pitch + shift;
        if (q >= cLow && q <= cHigh) s += 1.0f;
        else if (q >= lowest && q <= highest) s += 0.6f;
    }
    return s / (float)l.notes.size();
}

std::vector<int> shiftsFor(const InstrumentInfo& i, Role r, bool primary, Colour c) {
    if (!primary && r == Role::Melody && (i.id == "piccolo" || i.id == "glockenspiel")) return {24, 12};
    if (!primary && r == Role::Melody && (i.id == "flute" || i.id == "celesta") && c != Colour::Warm) return {12, 0};
    if (r == Role::Bass && (i.id == "contrabass" || i.id == "contrabassoon")) return {-12, 0};
    if (c == Colour::Dark && r == Role::Melody) return {-12, 0, 12};
    return {0, -12, 12};
}
} // namespace

std::vector<Part> arrange(const std::vector<Note>& voiced, int V, const std::vector<Note>& allNotes,
                          const ArrangeSettings& s, ArrangeReport* rep) {
    ArrangeReport local; ArrangeReport& r = rep ? *rep : local;
    r.voices = V;

    // lines and their roles
    std::vector<Line> lines((size_t)std::max(1, V));
    for (int v = 0; v < (int)lines.size(); ++v) {
        lines[(size_t)v].voice = v;
        lines[(size_t)v].role = V == 1 || v == 0 ? Role::Melody : v == V - 1 ? Role::Bass : Role::Harmony;
    }
    for (auto& n : voiced) if (n.voice >= 0 && n.voice < (int)lines.size()) lines[(size_t)n.voice].notes.push_back(&n);
    for (auto& l : lines) {
        std::vector<int> p; for (auto* n : l.notes) p.push_back(n->pitch);
        if (!p.empty()) { std::nth_element(p.begin(), p.begin() + (long)p.size() / 2, p.end()); l.median = p[p.size() / 2]; }
    }

    struct Chair { size_t seat; const InstrumentInfo* info; int lo, hi, cLo, cHi; };
    std::vector<Chair> chairs;
    for (size_t i = 0; i < s.seats.size(); ++i) {
        const Seat& st = s.seats[i];
        if (!st.enabled) continue;
        const InstrumentInfo* info = instrumentInfo(st.instrument);
        if (!info) continue;
        Chair c{i, info, st.lowest >= 0 ? st.lowest : info->lowest, st.highest >= 0 ? st.highest : info->highest, 0, 0};
        if (c.hi < c.lo) std::swap(c.lo, c.hi);
        c.cLo = std::max(c.lo, info->comfortLow); c.cHi = std::min(c.hi, info->comfortHigh);
        if (c.cHi < c.cLo) { c.cLo = c.lo; c.cHi = c.hi; }
        chairs.push_back(c);
    }

    struct Job { int line = -2; int shift = 0; bool doubling = false; Role role = Role::Melody; };   // line -1 = every note
    std::map<size_t, Job> jobs;   // by seat index

    // chord instruments take the full chords when asked to (or when they're the only instrument)
    const bool single = chairs.size() == 1;
    for (auto& c : chairs)
        if (s.keepChords && (c.info->chords || single)) jobs[c.seat] = {-1, 0, false, Role::Chords};

    // With a single line, low instruments double it an octave down (their bass role).
    auto effectiveRole = [&](const Chair& c, const Line& l, bool primary) {
        const Affinity a = baseAffinity(c.info->id);
        return (!primary && lines.size() == 1 && a.bass > a.melody) ? Role::Bass : l.role;
    };
    auto score = [&](const Chair& c, const Line& l, bool primary, int& bestShift) {
        const Role role = effectiveRole(c, l, primary);
        const float aff = roleValue(baseAffinity(c.info->id), role) * roleValue(colourMul(s.colour, *c.info), role);
        if (aff <= 0.0f || l.notes.empty()) return -1.0f;
        float best = -1;
        const auto shifts = shiftsFor(*c.info, role, primary, s.colour);
        for (size_t k = 0; k < shifts.size(); ++k) {
            const float f = fitOf(l, c.lo, c.hi, c.cLo, c.cHi, shifts[k]);
            if (f < 0.3f) continue;
            float v = aff * f - (l.role == Role::Harmony ? 0.25f : 0.06f) * (float)k;   // inner voices stay put: octave moves cross other lines
            if (s.colour == Colour::Dark && l.role == Role::Melody && shifts[k] < 0) v += 0.15f;
            if (primary) {
                v -= std::fabs(((c.cLo + c.cHi) * 0.5f) - (float)(l.median + shifts[k])) / 60.0f;   // register match
                // the string section is the backbone of a balanced or tutti sound
                if (c.info->family == Family::Strings && (s.colour == Colour::Balanced || s.colour == Colour::Epic)) v += 0.12f;
            }
            if (v > best) { best = v; bestShift = shifts[k]; }
        }
        return best;
    };

    // 1. one primary instrument per line: melody, bass, then the inner voices top-down
    std::vector<int> order;
    if (!lines.empty()) order.push_back(0);
    if (lines.size() > 1) order.push_back((int)lines.size() - 1);
    for (int v = 1; v + 1 < (int)lines.size(); ++v) order.push_back(v);
    std::vector<bool> covered(lines.size(), false);
    for (int li : order) {
        const Line& l = lines[(size_t)li];
        float best = -1; size_t bestSeat = 0; int bestShift = 0;
        for (auto& c : chairs) {
            if (jobs.count(c.seat)) continue;
            int sh = 0; float v = score(c, l, true, sh);
            if (single && li == 0 && v < 0 && !l.notes.empty()) { v = 0.01f; sh = 0; }   // a lone instrument always takes the melody
            if (v > best) { best = v; bestSeat = c.seat; bestShift = sh; }
        }
        if (best > 0) { jobs[bestSeat] = {li, bestShift, false, l.role}; covered[(size_t)li] = true; }
    }

    // 2. the rest double a line, or rest, depending on the colour
    float threshold; int capMelody, capBass, capInner;
    switch (s.colour) {
        case Colour::Balanced:    threshold = V == 1 ? 0.15f : 0.45f; capMelody = V == 1 ? 99 : 2; capBass = 2; capInner = 1; break;
        case Colour::Warm:        threshold = 0.45f; capMelody = 2; capBass = 2; capInner = 2; break;
        case Colour::Bright:      threshold = 0.40f; capMelody = 4; capBass = 1; capInner = 1; break;
        case Colour::Dark:        threshold = 0.45f; capMelody = 2; capBass = 3; capInner = 2; break;
        case Colour::Transparent: threshold = 0.70f; capMelody = 1; capBass = 0; capInner = 0; break;
        case Colour::Epic:        threshold = 0.0f;  capMelody = 99; capBass = 99; capInner = 99; break;
        case Colour::Chamber:     threshold = 99.f;  capMelody = 0; capBass = 0; capInner = 0; break;
        default:                  threshold = 0.45f; capMelody = 2; capBass = 2; capInner = 1; break;
    }
    // A single line (Mono): doubling it is the whole arrangement, so allow more of it.
    if (lines.size() == 1 && s.colour != Colour::Chamber && s.colour != Colour::Transparent) capMelody = std::max(capMelody, 4);
    // Few instruments switched on: every one of them plays.
    if ((int)chairs.size() <= (int)lines.size() + 1) { threshold = std::min(threshold, 0.0f); capMelody = capBass = capInner = 99; }
    std::vector<int> doubles(lines.size(), 0);
    struct Opt { float v; int line, shift; };
    struct Waiting { const Chair* c; std::vector<Opt> opts; };
    std::vector<Waiting> waiting;
    for (auto& c : chairs) {
        if (jobs.count(c.seat)) continue;
        Waiting w{&c, {}};
        for (int li = 0; li < (int)lines.size(); ++li) {
            int sh = 0; float v = score(c, lines[(size_t)li], false, sh);
            if (v >= 0 && lines.size() > 1 && effectiveRole(c, lines[(size_t)li], false) == Role::Bass && (c.info->id == "contrabass" || c.info->id == "contrabassoon" || c.info->id == "tuba")) v += 0.2f;
            if (v >= 0) w.opts.push_back({v, li, sh});
        }
        std::sort(w.opts.begin(), w.opts.end(), [](const Opt& a, const Opt& b) { return a.v > b.v; });
        waiting.push_back(std::move(w));
    }
    // the instruments that suit a doubling best get it first
    std::stable_sort(waiting.begin(), waiting.end(), [](const Waiting& a, const Waiting& b) {
        return (a.opts.empty() ? -1.0f : a.opts[0].v) > (b.opts.empty() ? -1.0f : b.opts[0].v);
    });
    for (auto& w : waiting) {
        const Chair& c = *w.c;
        bool placed = false;
        for (auto& o : w.opts) {
            if (o.v < threshold) break;
            const Role role = lines[(size_t)o.line].role;
            const int cap = role == Role::Melody ? capMelody : role == Role::Bass ? capBass : capInner;
            if (doubles[(size_t)o.line] >= cap) continue;
            const bool doubling = covered[(size_t)o.line];
            jobs[c.seat] = {o.line, o.shift, doubling, role};
            covered[(size_t)o.line] = true;
            if (doubling) ++doubles[(size_t)o.line];
            placed = true; break;
        }
        if (!placed) ++r.resting;
    }
    for (size_t li = 0; li < lines.size(); ++li)
        if (!covered[li] && !lines[li].notes.empty())
            r.notes.push_back(std::string(li == 0 ? "The melody" : li + 1 == lines.size() ? "The bass line" : "An inner voice")
                              + " has no instrument: switch on one more, or try another colour");

    // 3. write the parts, in score order
    std::vector<Part> parts;
    int channel = 0;
    for (size_t i = 0; i < s.seats.size(); ++i) {
        const Seat& st = s.seats[i];
        if (!st.enabled) continue;
        const InstrumentInfo* info = instrumentInfo(st.instrument);
        if (!info) continue;
        Part p;
        p.name = st.label.empty() ? info->label : st.label;
        p.instrument = st.instrument; p.seat = st.id;
        p.channel = channel++ % 16;
        p.lowest = st.lowest >= 0 ? st.lowest : info->lowest;
        p.highest = st.highest >= 0 ? st.highest : info->highest;
        if (p.highest < p.lowest) std::swap(p.lowest, p.highest);
        auto it = jobs.find(i);
        if (it == jobs.end()) { p.resting = true; parts.push_back(std::move(p)); continue; }
        const Job& j = it->second;
        p.role = (int)j.role; p.sourceVoice = j.line; p.octave = j.shift / 12; p.doubling = j.doubling;
        if (j.line == -1) for (auto& n : allNotes) p.notes.push_back(n);
        else for (auto* n : lines[(size_t)j.line].notes) p.notes.push_back(*n);
        for (auto& n : p.notes) {
            n.pitch += j.shift;
            while (n.pitch < p.lowest && n.pitch + 12 <= 127) { n.pitch += 12; n.rangeFixed = true; }
            while (n.pitch > p.highest && n.pitch - 12 >= 0) { n.pitch -= 12; n.rangeFixed = true; }
            if (n.rangeFixed) ++p.rangeFixes;
        }
        std::sort(p.notes.begin(), p.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start || (a.start == b.start && a.pitch > b.pitch); });
        std::vector<Note> uniq;   // octave folding can stack two notes on one key
        for (auto& n : p.notes) {
            bool dup = false;
            for (auto u = uniq.rbegin(); u != uniq.rend() && n.start - u->start < 0.1; ++u)
                if (u->pitch == n.pitch && std::fabs(u->start - n.start) < 0.03) { u->velocity = std::max(u->velocity, n.velocity); u->end = std::max(u->end, n.end); dup = true; break; }
            if (!dup) uniq.push_back(n);
        }
        p.notes.swap(uniq);
        parts.push_back(std::move(p));
    }
    return parts;
}

} // namespace orch
