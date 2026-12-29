#include "orch/Harmony.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <set>

namespace orch {

namespace {
inline int pcMod(int x) { return ((x % 12) + 12) % 12; }
}

// ================================================================= scales

const std::vector<ModeInfo>& modeLibrary() {
    static const std::vector<ModeInfo> k = {
        // church modes (index 0..6, in scale order from Ionian)
        {"Major", "Church modes", "Ionian: the plain major scale", {0, 2, 4, 5, 7, 9, 11}, 1.00f, -1},
        {"Dorian", "Church modes", "Minor with a raised 6th", {0, 2, 3, 5, 7, 9, 10}, 0.55f, 9},
        {"Phrygian", "Church modes", "Minor with a lowered 2nd", {0, 1, 3, 5, 7, 8, 10}, 0.40f, 1},
        {"Lydian", "Church modes", "Major with a raised 4th", {0, 2, 4, 6, 7, 9, 11}, 0.45f, 6},
        {"Mixolydian", "Church modes", "Major with a lowered 7th", {0, 2, 4, 5, 7, 9, 10}, 0.55f, 10},
        {"Minor", "Church modes", "Aeolian: the natural minor scale", {0, 2, 3, 5, 7, 8, 10}, 0.95f, -1},
        {"Locrian", "Church modes", "Lowered 2nd and 5th: unstable, dark", {0, 1, 3, 5, 6, 8, 10}, 0.12f, 6},
        // harmonic minor and its modes
        {"Harmonic minor", "Harmonic minor", "Minor with a raised 7th", {0, 2, 3, 5, 7, 8, 11}, 0.50f, 11},
        {"Locrian ♮6", "Harmonic minor", "Locrian with a natural 6th", {0, 1, 3, 5, 6, 9, 10}, 0.06f, 9},
        {"Ionian ♯5", "Harmonic minor", "Major with a raised 5th", {0, 2, 4, 5, 8, 9, 11}, 0.06f, 8},
        {"Dorian ♯4", "Harmonic minor", "Ukrainian Dorian: Dorian with a raised 4th", {0, 2, 3, 6, 7, 9, 10}, 0.08f, 6},
        {"Phrygian dominant", "Harmonic minor", "Phrygian with a major 3rd: Spanish, flamenco", {0, 1, 4, 5, 7, 8, 10}, 0.30f, 4},
        {"Lydian ♯2", "Harmonic minor", "Lydian with a raised 2nd", {0, 3, 4, 6, 7, 9, 11}, 0.06f, 3},
        {"Ultralocrian", "Harmonic minor", "Altered with a double-flat 7th", {0, 1, 3, 4, 6, 8, 9}, 0.04f, 9},
        // melodic minor and its modes
        {"Melodic minor", "Melodic minor", "Minor with a raised 6th and 7th", {0, 2, 3, 5, 7, 9, 11}, 0.35f, 11},
        {"Dorian ♭2", "Melodic minor", "Dorian with a lowered 2nd", {0, 1, 3, 5, 7, 9, 10}, 0.06f, 1},
        {"Lydian augmented", "Melodic minor", "Lydian with a raised 5th", {0, 2, 4, 6, 8, 9, 11}, 0.06f, 8},
        {"Lydian dominant", "Melodic minor", "Raised 4th, lowered 7th: bright and bluesy", {0, 2, 4, 6, 7, 9, 10}, 0.18f, 6},
        {"Mixolydian ♭6", "Melodic minor", "Major with a lowered 6th and 7th", {0, 2, 4, 5, 7, 8, 10}, 0.10f, 8},
        {"Locrian ♮2", "Melodic minor", "Half-diminished: Locrian with a natural 2nd", {0, 2, 3, 5, 6, 8, 10}, 0.08f, 2},
        {"Altered", "Melodic minor", "Every tension of a dominant chord altered", {0, 1, 3, 4, 6, 8, 10}, 0.08f, 3},
        // symmetric
        {"Whole tone", "Symmetric", "Six whole steps: dreamy, no home note", {0, 2, 4, 6, 8, 10}, 0.12f, 8},
        {"Diminished (half-whole)", "Symmetric", "Half step, whole step: over dominant chords", {0, 1, 3, 4, 6, 7, 9, 10}, 0.08f, 1},
        {"Diminished (whole-half)", "Symmetric", "Whole step, half step: over diminished chords", {0, 2, 3, 5, 6, 8, 9, 11}, 0.08f, 11},
        {"Augmented", "Symmetric", "Minor 3rd, half step: two augmented triads", {0, 3, 4, 7, 8, 11}, 0.04f, 8},
        // pentatonic and blues
        {"Major pentatonic", "Pentatonic · blues", "Five notes, no half steps", {0, 2, 4, 7, 9}, 0.40f, -1},
        {"Minor pentatonic", "Pentatonic · blues", "The rock and blues five notes", {0, 3, 5, 7, 10}, 0.45f, -1},
        {"Blues", "Pentatonic · blues", "Minor pentatonic with the blue note", {0, 3, 5, 6, 7, 10}, 0.35f, 6},
        {"Major blues", "Pentatonic · blues", "Major pentatonic with the minor 3rd", {0, 2, 3, 4, 7, 9}, 0.14f, 3},
        {"Dominant blues", "Pentatonic · blues", "Major and minor 3rds and 7ths: the 12-bar blues", {0, 2, 3, 4, 5, 7, 9, 10, 11}, 0.20f, 3},
        // exotic
        {"Hungarian minor", "Exotic", "Harmonic minor with a raised 4th", {0, 2, 3, 6, 7, 8, 11}, 0.07f, 6},
        {"Double harmonic", "Exotic", "Byzantine: two augmented 2nds", {0, 1, 4, 5, 7, 8, 11}, 0.07f, 1},
        {"Neapolitan minor", "Exotic", "Harmonic minor with a lowered 2nd", {0, 1, 3, 5, 7, 8, 11}, 0.04f, 1},
        {"Neapolitan major", "Exotic", "Melodic minor with a lowered 2nd", {0, 1, 3, 5, 7, 9, 11}, 0.04f, 1},
        {"Hungarian major", "Exotic", "Raised 2nd and 4th, lowered 7th", {0, 3, 4, 6, 7, 9, 10}, 0.04f, 3},
        {"Persian", "Exotic", "Lowered 2nd and 5th, major 3rd", {0, 1, 4, 5, 6, 8, 11}, 0.03f, 6},
        {"Hirajōshi", "Exotic", "Japanese five-note scale", {0, 2, 3, 7, 8}, 0.05f, 8},
        {"In-sen", "Exotic", "Japanese five-note scale with a lowered 2nd", {0, 1, 5, 7, 10}, 0.05f, 1},
    };
    return k;
}

const std::vector<std::string>& modeFamilies() {
    static const std::vector<std::string> f = {"Church modes", "Harmonic minor", "Melodic minor", "Symmetric", "Pentatonic · blues", "Exotic"};
    return f;
}

int findMode(const std::string& name) {
    auto& L = modeLibrary();
    for (size_t i = 0; i < L.size(); ++i) if (L[i].name == name) return (int)i;
    return -1;
}

bool modeContains(int mode, int tonic, int pc) {
    auto& st = modeLibrary()[(size_t)mode].steps;
    return std::find(st.begin(), st.end(), pcMod(pc - tonic)) != st.end();
}

namespace {
int churchOffset(int mode) { static const int o[] = {0, 2, 4, 5, 7, 9, 11}; return mode >= 0 && mode < 7 ? o[mode] : -1; }
bool hasStep(int mode, int step) { return modeContains(mode, 0, step); }
// The major key whose signature fits this mode best.
int parentMajor(int tonic, int mode) {
    int off = churchOffset(mode);
    if (off >= 0) return pcMod(tonic - off);
    if (hasStep(mode, 3) && !hasStep(mode, 4)) return pcMod(tonic + 3);
    return tonic;
}
int sharpsOf(int majorPc, bool flats) {
    static const int s[] = {0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5};
    int v = s[pcMod(majorPc)];
    if (v == 6 && flats) v = -6;
    return v;
}
} // namespace

bool prefersFlats(int tonic, int mode) {
    int p = parentMajor(tonic, mode);
    const bool byParent = p == 5 || p == 10 || p == 3 || p == 8 || p == 1;
    if (mode >= 0 && churchOffset(mode) < 0) {   // 1.84.9: other modes take the spelling that gives each step its own letter (D Phrygian dominant: E-flat, not D-sharp)
        static const int ls[12] = {0,0,1,1,2,3,3,4,4,5,5,6}, lf[12] = {0,1,1,2,2,3,4,4,5,5,6,6};
        int us = 0, uf = 0, nS = 0, nF = 0;
        for (int k = 0; k < 12; ++k) if (k == 0 || hasStep(mode, k)) { const int pc = pcMod(tonic + k); if (us & (1 << ls[pc])) ++nS; us |= 1 << ls[pc]; if (uf & (1 << lf[pc])) ++nF; uf |= 1 << lf[pc]; }
        if (nS != nF) return nF < nS;
    }
    return byParent;
}

std::string pcName(int pc, bool flats) {
    static const char* s[] = {"C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B"};
    static const char* f[] = {"C", "D♭", "D", "E♭", "E", "F", "G♭", "G", "A♭", "A", "B♭", "B"};
    return (flats ? f : s)[pcMod(pc)];
}

std::string keyLabel(int tonic, int mode) {
    if (mode < 0) return "?";
    auto& m = modeLibrary()[(size_t)mode];
    std::string name = m.name;
    if (name == "Major") name = "major";
    else if (name == "Minor") name = "minor";
    return pcName(tonic, prefersFlats(tonic, mode)) + " " + name;
}

int Grid::numAt(int bar) const {
    int n = num;
    for (auto& c : changes) { if (c.bar > bar) break; if (c.bar > 0 && c.num > 0) n = c.num; }
    return n > 0 ? n : 4;
}
int Grid::denAt(int bar) const {
    int d = den;
    for (auto& c : changes) { if (c.bar > bar) break; if (c.bar > 0 && c.den > 0) d = c.den; }
    return d > 0 ? d : 4;
}
double Grid::barStart(int bar) const {
    if (bar <= 0) return 0.0;
    double t = 0; int b = 0;
    for (auto& c : changes) {
        if (c.bar <= 0) continue;
        if (c.bar >= bar) break;
        t += (c.bar - b) * barSecAt(b); b = c.bar;
    }
    return t + (bar - b) * barSecAt(b);
}
int Grid::barAt(double t) const {
    if (t <= 0) return 0;
    double s = 0; int b = 0;
    for (auto& c : changes) {
        if (c.bar <= b) continue;
        const double e = s + (c.bar - b) * barSecAt(b);
        if (t < e - 1e-9) return b + (int)std::floor((t - s) / barSecAt(b) + 1e-9);
        s = e; b = c.bar;
    }
    return b + (int)std::floor((t - s) / barSecAt(b) + 1e-9);
}

const char* rhythmLabel(ChordRhythm r) {
    switch (r) {
        case ChordRhythm::Auto: return "As played";
        case ChordRhythm::TwoBars: return "Every 2 bars";
        case ChordRhythm::OneBar: return "1 per bar";
        case ChordRhythm::TwoPerBar: return "2 per bar";
        case ChordRhythm::EveryBeat: return "Every beat";
    }
    return "";
}

// ================================================================= chords

const std::vector<ChordType>& chordTypes() {
    static const std::vector<ChordType> k = {
        {"maj", "", {0, 4, 7}, 0},         {"min", "m", {0, 3, 7}, 1},        {"5", "5", {0, 7}, 6},
        {"dim", "dim", {0, 3, 6}, 4},      {"aug", "+", {0, 4, 8}, 5},        {"sus2", "sus2", {0, 2, 7}, 3},
        {"sus4", "sus4", {0, 5, 7}, 3},    {"6", "6", {0, 4, 7, 9}, 0},       {"m6", "m6", {0, 3, 7, 9}, 1},
        {"7", "7", {0, 4, 7, 10}, 2},      {"maj7", "maj7", {0, 4, 7, 11}, 0}, {"m7", "m7", {0, 3, 7, 10}, 1},
        {"m7b5", "m7♭5", {0, 3, 6, 10}, 4}, {"dim7", "dim7", {0, 3, 6, 9}, 4}, {"mmaj7", "m(maj7)", {0, 3, 7, 11}, 1},
        {"7sus4", "7sus4", {0, 5, 7, 10}, 3}, {"add9", "add9", {0, 2, 4, 7}, 0}, {"madd9", "m(add9)", {0, 2, 3, 7}, 1},
        {"69", "6/9", {0, 2, 4, 7, 9}, 0}, {"9", "9", {0, 2, 4, 7, 10}, 2},   {"maj9", "maj9", {0, 2, 4, 7, 11}, 0},
        {"m9", "m9", {0, 2, 3, 7, 10}, 1}, {"m11", "m11", {0, 2, 3, 5, 7, 10}, 1}, {"13", "13", {0, 2, 4, 7, 9, 10}, 2},
        {"maj7s11", "maj7♯11", {0, 4, 6, 7, 11}, 0}, {"7b9", "7♭9", {0, 1, 4, 7, 10}, 2}, {"7s9", "7♯9", {0, 3, 4, 7, 10}, 2},
        {"7s11", "7♯11", {0, 4, 6, 7, 10}, 2}, {"7b13", "7♭13", {0, 4, 7, 8, 10}, 2}, {"aug7", "+7", {0, 4, 8, 10}, 2},
        {"add11", "add11", {0, 4, 5, 7}, 0},   // 1.58 (appended: songs keep chords by index): D F# G held, as you play it
    };
    return k;
}

int chordTypeIndex(const std::string& id) {
    auto& T = chordTypes();
    for (size_t i = 0; i < T.size(); ++i) if (T[i].id == id) return (int)i;
    return 0;
}

Chord makeChord(int root, const std::string& typeId, int bass) {
    Chord c; c.root = pcMod(root); c.type = chordTypeIndex(typeId); c.bass = bass < 0 ? -1 : pcMod(bass);
    if (c.bass == c.root) c.bass = -1;
    return c;
}

std::vector<int> chordPcs(const Chord& c) {
    std::vector<int> out;
    if (!c.valid()) return out;
    for (int iv : chordTypes()[(size_t)c.type].iv) out.push_back(pcMod(c.root + iv));
    if (c.bass >= 0 && std::find(out.begin(), out.end(), c.bass) == out.end()) out.push_back(c.bass);
    return out;
}

std::string chordName(const Chord& c, bool flats) {
    if (!c.valid()) return "–";
    std::string s = pcName(c.root, flats) + chordTypes()[(size_t)c.type].suffix;
    if (c.bass >= 0 && c.bass != c.root) s += "/" + pcName(c.bass, flats);
    return s;
}

namespace {
std::string degreeName(int rel, int mode) {
    static const char* d[] = {"I", "♭II", "II", "♭III", "III", "IV", "", "V", "♭VI", "VI", "♭VII", "VII"};
    if (rel == 6) return (mode >= 0 && hasStep(mode, 6) && !hasStep(mode, 5)) ? "♯IV" : "♭V";
    return d[rel];
}
std::string lower(std::string s) {
    for (auto& ch : s) if (ch == 'I') ch = 'i'; else if (ch == 'V') ch = 'v';
    return s;
}
std::string degreeNumber(int rel) {
    static const char* d[] = {"1", "♭2", "2", "♭3", "3", "4", "♯4", "5", "♭6", "6", "♭7", "7"};
    return d[pcMod(rel)];
}
} // namespace

std::string romanNumeral(const Chord& c, int tonic, int mode) {
    if (!c.valid()) return "";
    auto& t = chordTypes()[(size_t)c.type];
    const int rel = pcMod(c.root - tonic);
    std::string deg = degreeName(rel, mode);
    bool minorish = t.family == 1 || t.family == 4;
    std::string suf;
    static const std::map<std::string, std::string> s = {
        {"maj", ""}, {"min", ""}, {"5", "5"}, {"dim", "°"}, {"aug", "+"}, {"sus2", "sus2"}, {"sus4", "sus4"}, {"6", "6"},
        {"m6", "6"}, {"7", "7"}, {"maj7", "maj7"}, {"m7", "7"}, {"m7b5", "ø7"}, {"dim7", "°7"}, {"mmaj7", "(maj7)"},
        {"7sus4", "7sus4"}, {"add9", "add9"}, {"madd9", "add9"}, {"69", "6/9"}, {"9", "9"}, {"maj9", "maj9"}, {"m9", "9"},
        {"m11", "11"}, {"13", "13"}, {"maj7s11", "maj7♯11"}, {"7b9", "7♭9"}, {"7s9", "7♯9"}, {"7s11", "7♯11"},
        {"7b13", "7♭13"}, {"aug7", "+7"}, {"add11", "add11"}};
    auto it = s.find(t.id); if (it != s.end()) suf = it->second;
    std::string r = (minorish ? lower(deg) : deg) + suf;
    if (c.bass >= 0 && c.bass != c.root) r += "/" + degreeNumber(c.bass - tonic);
    return r;
}

const char* colourLabel(HarmonicColour c) {
    static const char* n[] = {"As played", "Bright", "Dark", "Warm", "Tense", "Open", "Lush"};
    return n[(int)c];
}
const char* colourHint(HarmonicColour c) {
    static const char* n[] = {"Your chords, unchanged", "Lydian colour, added 9ths", "Borrowed from minor, ♭9s",
                              "6ths and 9ths, voiced low", "Altered dominants", "Fourths and sus chords", "Maj7, 9, 11, 13"};
    return n[(int)c];
}

// ================================================================= melody fit

namespace {
// How a melody note sits on a chord it isn't part of: 1 tension, 2 avoid.
int clashClass(int family, int rel) {
    switch (family) {
        case 0: if (rel == 2 || rel == 6 || rel == 9 || rel == 11) return 1; return 2;               // major
        case 1: if (rel == 2 || rel == 5 || rel == 9 || rel == 10 || rel == 11) return 1; return 2;  // minor
        case 2: if (rel == 2 || rel == 9 || rel == 6 || rel == 1 || rel == 3 || rel == 8) return 1; return 2; // dominant
        case 3: if (rel == 2 || rel == 9 || rel == 10) return 1; return 2;                             // sus
        case 4: if (rel == 2 || rel == 5 || rel == 8 || rel == 11) return 1; return 2;                 // diminished
        case 5: if (rel == 2 || rel == 6 || rel == 10) return 1; return 2;                             // augmented
        default: if (rel == 1 || rel == 6 || rel == 8) return 2; return 1;                             // power chord
    }
}
} // namespace

namespace {
// Is this interval one of the chord's colour tones (9ths, 11ths, 13ths), rather than root, 3rd, 5th, 7th or a 6th?
bool isExtension(int rel, const std::vector<int>& iv) {
    auto has = [&](int x) { return std::find(iv.begin(), iv.end(), x) != iv.end(); };
    const bool third = has(3) || has(4), seventh = has(10) || has(11);
    switch (rel) {
        case 1: return true;
        case 2: return third;
        case 3: return has(4);
        case 5: return third;
        case 6: return has(7);
        case 8: return has(7) && seventh;
        case 9: return seventh;
        default: return false;
    }
}
} // namespace

float melodyFit(const Chord& c, const std::vector<Note>& lead, double start, double end, double beatSec) {
    if (!c.valid()) return 0;
    const auto pcs = chordPcs(c);
    const int fam = chordTypes()[(size_t)c.type].family;
    double ct = 0, ten = 0, avoid = 0, total = 0;
    for (auto& n : lead) {
        double ov = std::min(n.end, end) - std::max(n.start, start);
        if (ov <= 1e-4) continue;
        double w = ov / beatSec;
        double posInBeat = std::fmod(std::max(0.0, n.start - start) / beatSec, 1.0);
        bool strong = n.start >= start - 1e-3 && (n.start - start) < 0.08 * beatSec;   // on the slot's first beat
        if (strong) w *= 1.5;
        else if (posInBeat > 0.1 && posInBeat < 0.9 && ov < 0.6 * beatSec) w *= 0.5;    // passing note off the beat
        total += w;
        int pc = pcMod(n.pitch);
        if (std::find(pcs.begin(), pcs.end(), pc) != pcs.end()) { ct += w; continue; }
        int cls = clashClass(fam, pcMod(pc - c.root));
        // a half step against one of the chord's own colour tones (A over G7♭9's A♭) rubs
        {   // the "other" 7th or 3rd rubs against the one in the chord (C over Dm(maj7)'s C♯)
            const auto& iv = chordTypes()[(size_t)c.type].iv;
            auto has = [&](int x) { return std::find(iv.begin(), iv.end(), x) != iv.end(); };
            const int rel = pcMod(pc - c.root);
            if ((rel == 10 && has(11)) || (rel == 11 && has(10)) || (rel == 4 && has(3) && !has(4))) cls = 2;
        }
        if (cls == 1)
            for (int p : pcs) {
                const int d = pcMod(pc - p);
                if ((d == 1 || d == 11) && isExtension(pcMod(p - c.root), chordTypes()[(size_t)c.type].iv)) { cls = 2; break; }
            }
        if (cls == 1) ten += w;
        else {
            avoid += w;
            if (strong && ov >= 0.5 * beatSec) return -1.0f;
        }
    }
    if (total <= 0) return 0.75f;   // nothing to clash with
    return (float)std::max(-1.0, (ct + 0.75 * ten - 2.0 * avoid) / total);
}

// ================================================================= analysis

namespace {
struct BarFeat { double w[12] = {}, bass[12] = {}, down[12] = {}; double total = 0, bassTotal = 0, downTotal = 0; };

// lowest sounding note at time t (or -1); also how many notes sound
int lowestAt(const std::vector<Note>& notes, double t, int* count) {
    int low = 999, n = 0;
    for (auto& x : notes) if (x.start <= t && x.end > t) { low = std::min(low, x.pitch); ++n; }
    if (count) *count = n;
    return n ? low : -1;
}

double logp(int mode, int rel) {
    auto& st = modeLibrary()[(size_t)mode].steps;
    const double eps = 0.04;
    int k = (int)st.size();
    double keff = k < 7 ? 6.5 : (k > 7 ? 7.5 : k);
    bool in = std::find(st.begin(), st.end(), rel) != st.end();
    if (in) return std::log((1 - eps) / keff);
    if (modeLibrary()[(size_t)mode].name == "Minor" && rel == 11) return std::log((1 - eps) / keff) - 0.3;   // raised 7th: still minor
    if (modeLibrary()[(size_t)mode].name == "Minor" && rel == 9) return std::log((1 - eps) / keff) - 0.8;    // raised 6th (melodic)
    return std::log(eps / (12 - k));
}

double profile(int mode, int rel) {
    if (rel == 0) return 1.0;
    bool in = modeContains(mode, 0, rel);
    if (!in) return 0;
    if (rel == 7) return 0.55;
    if ((rel == 3 || rel == 4)) return 0.45;
    return 0.12;
}

constexpr double kSwitch = 6.0, kSameNotes = 11.0, kTau = 1.5;

std::vector<double> stateScores(const BarFeat& f, int nModes) {
    std::vector<double> e((size_t)nModes * 12, 0.0);
    if (f.total <= 1e-6) return e;
    const double cap = std::min(1.0, 6.0 / f.total);
    const double evTot = f.bassTotal + 0.5 * f.downTotal + 1e-6;
    for (int m = 0; m < nModes; ++m) {
        double lp[12], pr[12];
        for (int r = 0; r < 12; ++r) { lp[r] = logp(m, r); pr[r] = profile(m, r); }
        const bool fifth = modeContains(m, 0, 7);
        for (int t = 0; t < 12; ++t) {
            double L = 0, P = 0;
            for (int pc = 0; pc < 12; ++pc) {
                if (f.w[pc] <= 0) continue;
                int r = pcMod(pc - t);
                L += f.w[pc] * cap * lp[r];
                P += f.w[pc] * pr[r];
            }
            double tonicEv = (f.bass[t] + 0.5 * f.down[t] + (fifth ? 0.3 * f.bass[pcMod(t + 7)] : 0)) / evTot;
            e[(size_t)m * 12 + (size_t)t] = L + 3.0 * tonicEv * std::min(1.0, f.total / 2.0) + 1.5 * P / f.total;
        }
    }
    return e;
}

std::vector<int> diatonicSeventh(int tonic, int mode, int degree) {
    auto& st = modeLibrary()[(size_t)mode].steps;
    int k = (int)st.size();
    std::vector<int> pcs;
    for (int j = 0; j < 4; ++j) pcs.push_back(pcMod(tonic + st[(size_t)((degree + 2 * j) % k)]));
    return pcs;
}

// The chord type whose notes are exactly these (relative to root); -1 if none.
int identify(int root, const std::vector<int>& pcs) {
    std::set<int> rel; for (int p : pcs) rel.insert(pcMod(p - root));
    auto& T = chordTypes();
    for (size_t i = 0; i < T.size(); ++i) {
        std::set<int> r(T[i].iv.begin(), T[i].iv.end());
        if (r == rel) return (int)i;
    }
    return -1;
}

bool chordInMode(const Chord& c, int tonic, int mode) {
    for (int p : chordPcs(c)) if (!modeContains(mode, tonic, p)) return false;
    return true;
}
} // namespace

const KeySection* HarmonyAnalysis::keyAtBar(int bar) const {
    for (auto& k : keys) if (bar >= k.startBar && bar < k.endBar) return &k;
    return keys.empty() ? nullptr : (bar < keys.front().startBar ? &keys.front() : &keys.back());
}
const KeySection* HarmonyAnalysis::keyAt(double t) const { return keyAtBar(grid.barAt(t)); }
int HarmonyAnalysis::slotAt(double t) const {
    for (size_t i = 0; i < slots.size(); ++i) if (t >= slots[i].start - 1e-6 && t < slots[i].end - 1e-6) return (int)i;
    return -1;
}
bool HarmonyAnalysis::flats(int bar) const {
    auto* k = keyAtBar(bar);
    return k ? prefersFlats(k->tonic, k->mode) : false;
}

namespace {
Chord colourChord(const Chord& c, HarmonicColour col, const KeySection& key, const Chord& next,
                  const std::vector<Note>& lead, double s, double e, double beat) {
    if (col == HarmonicColour::None || !c.valid()) return c;
    const auto& T = chordTypes();
    const int fam = T[(size_t)c.type].family;
    const int rel = pcMod(c.root - key.tonic);
    std::vector<std::string> tryIds;
    switch (col) {
        case HarmonicColour::Bright:
            if (fam == 0) tryIds = (rel == 0 || rel == 5) ? std::vector<std::string>{"maj7s11", "maj9", "add9"} : std::vector<std::string>{"maj9", "add9"};
            else if (fam == 1) tryIds = {"madd9", "m9"};
            else if (fam == 2) tryIds = {"9", "13"};
            else if (fam == 6) tryIds = {"add9", "sus2"};
            break;
        case HarmonicColour::Dark:
            if (fam == 0 && rel == 5) tryIds = {"min", "m6"};
            else if (fam == 0 && rel == 0) tryIds = {"maj7"};
            else if (fam == 2) tryIds = {"7b13"};
            else if (fam == 1) tryIds = {"m7"};
            else if (fam == 6) tryIds = {"min"};
            break;
        case HarmonicColour::Warm:
            if (fam == 0) tryIds = {"69", "6"};
            else if (fam == 1) tryIds = {"m9", "m7"};
            else if (fam == 2) tryIds = {"9"};
            else if (fam == 6) tryIds = {"69", "6"};
            break;
        case HarmonicColour::Tense:
            if (fam == 2) tryIds = {"7b9", "7s9", "7s11", "7b13"};
            else if (fam == 0 && next.valid() && pcMod(next.root - c.root) == 5) tryIds = {"7b9", "7s9", "7"};
            else if (fam == 1) tryIds = {"m7"};
            break;
        case HarmonicColour::Open:
            if (fam == 0 || fam == 1 || fam == 6) tryIds = {"sus2", "sus4"};
            else if (fam == 2) tryIds = {"7sus4"};
            break;
        case HarmonicColour::Lush:
            if (fam == 0) tryIds = {"maj9", "maj7s11", "maj7"};
            else if (fam == 1) tryIds = {"m11", "m9"};
            else if (fam == 2) tryIds = {"13", "9"};
            else if (fam == 6) tryIds = {"maj9"};
            break;
        default: break;
    }
    // a colour may add tension, but never makes the melody sit worse than it did
    const float base = melodyFit(c, lead, s, e, beat);
    for (auto& id : tryIds) {
        Chord x = makeChord(c.root, id, c.bass);
        if (melodyFit(x, lead, s, e, beat) >= std::max(0.55f, base - 0.1f)) return x;
    }
    return c;
}
} // namespace

HarmonyAnalysis analyseHarmony(const std::vector<Note>& notesIn, const std::vector<Note>& lead, const Grid& gIn,
                               const HarmonyEdits& edits, HarmonicColour colour, const std::map<int, HarmonicColour>& slotColour) {
    HarmonyAnalysis A; A.grid = gIn;
    std::sort(A.grid.changes.begin(), A.grid.changes.end(), [](auto& a, auto& b) { return a.bar < b.bar; });
    const Grid& g = A.grid;
    std::vector<Note> notes = notesIn;
    double endT = 0; for (auto& n : notes) endT = std::max(endT, n.end);
    const double beat = g.beatSec();
    A.bars = std::max({1, endT > 1e-6 ? g.barAt(endT - 1e-6) + 1 : 1, edits.bars});
    const int B = A.bars;
    const int nModes = (int)modeLibrary().size(), S = nModes * 12;

    // ---- features per bar
    std::vector<BarFeat> F((size_t)B);
    for (auto& n : notes) {
        for (int b = std::max(0, g.barAt(n.start)); b < B && g.barStart(b) < n.end; ++b) {
            double s = g.barStart(b), e = g.barStart(b + 1);
            double ov = std::min(n.end, e) - std::max(n.start, s);
            if (ov <= 0) continue;
            const double bb = g.beatSecAt(b);
            double w = ov / bb;
            if (n.start >= s - 1e-6 && n.start < e) {
                double pos = (n.start - s) / bb;
                if (pos < 0.12) { w += 0.5; F[(size_t)b].down[pcMod(n.pitch)] += 1; F[(size_t)b].downTotal += 1; }
                else if (std::fabs(pos - std::round(pos)) < 0.12) w += 0.2;
            }
            F[(size_t)b].w[pcMod(n.pitch)] += w; F[(size_t)b].total += w;
        }
    }
    for (int b = 0; b < B; ++b)
        for (int k = 0; k < 8; ++k) {
            const double bs = g.barStart(b), bl = g.barStart(b + 1) - bs;
            double t = bs + (k + 0.5) * bl / 8;
            int cnt = 0, lo = lowestAt(notes, t, &cnt);
            if (lo < 0) continue;
            double w = (cnt >= 2 ? 1.0 : 0.35) / 8.0 * 4;
            F[(size_t)b].bass[pcMod(lo)] += w; F[(size_t)b].bassTotal += w;
        }
    // first and last notes say a lot about home
    if (!notes.empty()) {
        auto byStart = notes; std::sort(byStart.begin(), byStart.end(), [](auto& a, auto& b) { return a.start < b.start; });
        int lo0 = 999; for (auto& n : byStart) if (n.start < byStart.front().start + 0.08) lo0 = std::min(lo0, n.pitch);
        F[0].bass[pcMod(lo0)] += 1.0; F[0].bassTotal += 1.0;
        double lastEnd = endT; int loL = 999;
        for (auto& n : notes) if (n.end > lastEnd - 0.25 * g.barSec()) loL = std::min(loL, n.pitch);
        if (loL < 999) { auto& f = F[(size_t)std::min(B - 1, g.barAt(lastEnd - 1e-3))]; f.bass[pcMod(loL)] += 1.5; f.bassTotal += 1.5; }
    }

    std::vector<std::vector<double>> E((size_t)B);
    for (int b = 0; b < B; ++b) E[(size_t)b] = stateScores(F[(size_t)b], nModes);
    std::vector<double> logPrior((size_t)S);
    for (int s = 0; s < S; ++s) logPrior[(size_t)s] = std::log(modeLibrary()[(size_t)(s / 12)].prior);

    auto sectionScores = [&](int b0, int b1) {
        std::vector<double> sc((size_t)S);
        for (int s = 0; s < S; ++s) { double v = logPrior[(size_t)s]; for (int b = b0; b < b1; ++b) v += E[(size_t)b][(size_t)s]; sc[(size_t)s] = v; }
        return sc;
    };
    auto fillConfidence = [&](KeySection& k) {
        auto sc = sectionScores(k.startBar, k.endBar);
        // the scores add up bar by bar, so a long section would look certain about
        // anything; the temperature grows with its length to keep the numbers honest
        const double tau = kTau * std::sqrt((double)std::max(1, k.endBar - k.startBar));
        double mx = *std::max_element(sc.begin(), sc.end()), sum = 0;
        for (auto& v : sc) sum += std::exp((v - mx) / tau);
        int me = k.mode * 12 + k.tonic;
        k.confidence = (float)(std::exp((sc[(size_t)me] - mx) / tau) / sum);
        std::vector<int> order((size_t)S); std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int a, int b) { return sc[(size_t)a] > sc[(size_t)b]; });
        int found = 0;
        for (int s : order) {
            if (s == me) continue;
            float c = (float)(std::exp((sc[(size_t)s] - mx) / tau) / sum);
            if (found == 0) { k.runnerMode = s / 12; k.runnerTonic = s % 12; k.runnerConfidence = c; }
            else { k.runner2Mode = s / 12; k.runner2Tonic = s % 12; k.runner2Confidence = c; break; }
            ++found;
        }
    };

    if (!edits.keys.empty()) {
        A.keys = edits.keys;
        for (auto& k : A.keys) { k.startBar = std::max(0, std::min(B - 1, k.startBar)); k.endBar = std::max(k.startBar + 1, std::min(B, k.endBar)); k.userSet = true; }
        A.keys.back().endBar = B; A.keys.front().startBar = 0;
        for (auto& k : A.keys) { fillConfidence(k); k.userSet = true; }
    } else {
        // ---- Viterbi over (mode, tonic) per bar. Moving to other notes (a new
        // collection) is a real key change; the same notes with a new home note
        // needs much stronger evidence (bass lines wander between chord roots).
        std::vector<int> mask((size_t)S, 0);
        for (int s = 0; s < S; ++s) for (int st : modeLibrary()[(size_t)(s / 12)].steps) mask[(size_t)s] |= 1 << pcMod(st + s % 12);
        std::vector<double> V(logPrior);
        for (int s = 0; s < S; ++s) V[(size_t)s] += E[0][(size_t)s];
        std::vector<std::vector<int>> back((size_t)B, std::vector<int>((size_t)S, 0));
        for (int b = 1; b < B; ++b) {
            std::vector<double> NV((size_t)S);
            for (int s = 0; s < S; ++s) {
                double best = V[(size_t)s]; int arg = s;
                for (int p = 0; p < S; ++p) {
                    if (p == s) continue;
                    double c = V[(size_t)p] - (mask[(size_t)p] == mask[(size_t)s] ? kSameNotes : kSwitch) + logPrior[(size_t)s];
                    if (c > best) { best = c; arg = p; }
                }
                NV[(size_t)s] = best + E[(size_t)b][(size_t)s]; back[(size_t)b][(size_t)s] = arg;
            }
            V.swap(NV);
        }
        std::vector<int> path((size_t)B);
        path[(size_t)B - 1] = (int)(std::max_element(V.begin(), V.end()) - V.begin());
        for (int b = B - 1; b > 0; --b) path[(size_t)b - 1] = back[(size_t)b][(size_t)path[(size_t)b]];

        // sections, then fold away anything shorter than 2 bars
        auto build = [&]() {
            A.keys.clear();
            for (int b = 0; b < B; ++b) {
                if (A.keys.empty() || path[(size_t)b] != A.keys.back().mode * 12 + A.keys.back().tonic) {
                    KeySection k; k.startBar = b; k.endBar = b + 1; k.mode = path[(size_t)b] / 12; k.tonic = path[(size_t)b] % 12;
                    A.keys.push_back(k);
                } else A.keys.back().endBar = b + 1;
            }
        };
        build();
        for (int guard = 0; guard < 50 && B >= 4; ++guard) {
            int shortest = -1;
            for (size_t i = 0; i < A.keys.size(); ++i)
                if (A.keys[i].endBar - A.keys[i].startBar < 2 && A.keys.size() > 1) { shortest = (int)i; break; }
            if (shortest < 0) break;
            auto& k = A.keys[(size_t)shortest];
            int to = shortest > 0 ? shortest - 1 : shortest + 1;
            int st = A.keys[(size_t)to].mode * 12 + A.keys[(size_t)to].tonic;
            for (int b = k.startBar; b < k.endBar; ++b) path[(size_t)b] = st;
            build();
        }
        // a section's best label may differ once its bars are pooled
        for (auto& k : A.keys) {
            auto sc = sectionScores(k.startBar, k.endBar);
            int best = (int)(std::max_element(sc.begin(), sc.end()) - sc.begin());
            k.mode = best / 12; k.tonic = best % 12;
        }
        // merge neighbours that ended up the same
        for (size_t i = 1; i < A.keys.size();)
            if (A.keys[i].mode == A.keys[i - 1].mode && A.keys[i].tonic == A.keys[i - 1].tonic) { A.keys[i - 1].endBar = A.keys[i].endBar; A.keys.erase(A.keys.begin() + (long)i); }
            else ++i;
        for (auto& k : A.keys) fillConfidence(k);
    }

    // ---- chords per slot: each bar split by its chord rhythm
    struct SlotDef { double s, e; int bar, index; bool tied; };
    std::vector<SlotDef> defs;
    {
        bool pairOpen = false;   // "every 2 bars": the first of a pair is open
        for (int b = 0; b < B; ++b) {
            auto it = edits.rhythm.find(b);
            const ChordRhythm r = it == edits.rhythm.end() ? ChordRhythm::Auto : it->second;
            const double bs = g.barStart(b), be = g.barStart(b + 1);
            int n = r == ChordRhythm::TwoPerBar ? 2 : r == ChordRhythm::EveryBeat ? g.numAt(b)
                  : (r == ChordRhythm::OneBar || r == ChordRhythm::TwoBars) ? 1 : g.defaultSlots(b);
            // compound meters beat in dotted beats
            if (r == ChordRhythm::EveryBeat && g.denAt(b) == 8 && g.numAt(b) % 3 == 0 && g.numAt(b) > 3) n = g.numAt(b) / 3;
            n = std::max(1, n);
            bool tie = false;
            if (r == ChordRhythm::TwoBars) { tie = pairOpen; pairOpen = !pairOpen; } else pairOpen = false;
            auto sp = edits.split.find(b);
            if (sp != edits.split.end() && !sp->second.empty()) {   // chords of your own lengths, in half beats
                int total = 0; for (int u : sp->second) total += std::max(1, u);
                double t = bs; int k = 0;
                for (int u : sp->second) {
                    const double e = t + (be - bs) * std::max(1, u) / total;
                    defs.push_back({t, e, b, k++, false});
                    t = e;
                }
                continue;
            }
            for (int k = 0; k < n; ++k) defs.push_back({bs + (be - bs) * k / n, bs + (be - bs) * (k + 1) / n, b, k, tie && k == 0});
        }
    }
    const int NS = (int)defs.size();
    auto& T = chordTypes();
    const int NC = 12 * (int)T.size();
    std::vector<std::vector<double>> CS((size_t)NS, std::vector<double>((size_t)NC, -1e9));
    std::set<std::pair<long, int>> leadKey;
    for (auto& n : lead) leadKey.insert({std::lround(n.start * 1000), n.pitch});
    // 1.58: chords you play with no tune line: the "tune" is only their top note, so they are chords (accompanied), and
    // that top note counts in full. Before, 3 held notes with a moving top read as a tune alone: plain chords only, the top
    // halved, and D, D+ (A sharp on top), G/D, D was heard as D for 4 bars: the playback stayed on the first chord
    const bool accompanied = edits.impliedLead ? notes.size() >= lead.size() + 2 : notes.size() > lead.size() + 2;
    std::vector<bool> empty((size_t)NS, false);
    std::vector<int> bassOf((size_t)NS, -1);
    std::vector<double> bassShare((size_t)NS, 0);
    for (int si = 0; si < NS; ++si) {
        const double s = defs[(size_t)si].s, e = defs[(size_t)si].e, slotLen = e - s;
        double w[12] = {}, total = 0;
        for (auto& n : notes) {
            double ov = std::min(n.end, e) - std::max(n.start, s);
            if (ov <= 0) continue;
            double x = ov / beat;
            if (n.start >= s - 1e-6 && n.start < s + 0.12 * beat) x += 0.4;
            if (accompanied && !edits.impliedLead && leadKey.count({std::lround(n.start * 1000), n.pitch})) x *= 0.5;   // the tune decorates the chord
            w[pcMod(n.pitch)] += x; total += x;
        }
        if (total < 0.05) { empty[(size_t)si] = true; continue; }
        int distinct = 0; for (double v : w) distinct += v > 0.1;
        double bw[12] = {}, bt = 0; int polyHits = 0;
        for (int k = 0; k < 8; ++k) {
            double t = s + (k + 0.5) * slotLen / 8; int cnt = 0, lo = lowestAt(notes, t, &cnt);
            if (lo >= 0 && cnt >= 2) { bw[pcMod(lo)] += 1; bt += 1; ++polyHits; }
        }
        int bpc = -1; double bmax = 0;
        for (int p = 0; p < 12; ++p) if (bw[p] > bmax) { bmax = bw[p]; bpc = p; }
        double bshare = bt > 0 ? bmax / 8.0 : 0;
        bassOf[(size_t)si] = bpc; bassShare[(size_t)si] = bshare;
        const KeySection* key = A.keyAtBar(defs[(size_t)si].bar);
        const double thin = distinct >= 3 ? 1.0 : 0.25;
        for (int r = 0; r < 12; ++r)
            for (size_t ti = 0; ti < T.size(); ++ti) {
                auto& ct = T[ti];
                if (!accompanied) {   // a tune alone implies plain chords
                    static const std::set<std::string> plain = {"maj", "min", "dim", "7", "m7", "maj7", "m7b5"};
                    if (!plain.count(ct.id)) continue;
                }
                bool tone[12] = {};
                for (int iv : ct.iv) tone[pcMod(r + iv)] = true;
                double in = 0, out = 0, miss = 0;
                for (int p = 0; p < 12; ++p) {
                    if (tone[p]) in += w[p];
                    else if (w[p] > 0) out += w[p] * (clashClass(ct.family, pcMod(p - r)) == 1 ? 0.6 : 1.3);
                }
                for (int iv : ct.iv) if (w[pcMod(r + iv)] < 0.05) {
                    double c = iv == 0 ? 1.0 : (iv == 3 || iv == 4) ? 0.8 : iv == 7 ? 0.25 : (iv == 10 || iv == 11 || iv == 9) ? 0.7 : 0.9;
                    miss += c;
                }
                double sc = (in + 0.25 * w[r] - out) / total - 0.35 * miss * thin - 0.04 * ((int)ct.iv.size() - 3);
                // a chord that leaves out a note the accompaniment plays strongly is the wrong chord
                // (A over E is A/E, not Esus4), however well its root sits on the bass
                if (accompanied) for (int p = 0; p < 12; ++p) if (!tone[p] && w[p] >= 0.2 * total) sc -= 0.3;
                if (ct.id == "5" && distinct >= 3) sc -= 0.3;
                if (bpc >= 0) {
                    if (bpc == r) sc += 0.35 * bshare;
                    else if (tone[bpc]) sc += 0.05 * bshare;
                    else sc -= 0.4 * bshare;
                }
                if (key) {
                    // outside the key counts against a chord only for the notes you don't play: a borrowed
                    // chord you play (A major in D Mixolydian, its C sharp heard) is what you meant
                    int outs = 0; for (int iv : ct.iv) outs += !modeContains(key->mode, key->tonic, r + iv) && (!accompanied || w[pcMod(r + iv)] < 0.15 * total);
                    sc += outs == 0 ? 0.25 : -0.2 * outs;
                    if (distinct < 3 || !accompanied) {
                        int rel = pcMod(r - key->tonic);
                        sc += rel == 0 ? 0.15 : (rel == 5 || rel == 7) ? 0.1 : 0;
                        if (ct.iv.size() > 3) sc -= 0.15;   // a melody alone doesn't imply 7ths
                    }
                }
                CS[(size_t)si][(size_t)r * T.size() + ti] = sc;
            }
    }
    // Viterbi over chords (stay a little sticky)
    std::vector<int> cpath((size_t)NS, -1);
    {
        std::vector<double> V((size_t)NC, 0.0);
        std::vector<std::vector<int>> back((size_t)NS, std::vector<int>((size_t)NC, 0));
        bool started = false;
        const double sticky = accompanied ? 0.15 : 0.35;
        for (int si = 0; si < NS; ++si) {
            if (empty[(size_t)si]) { for (int c = 0; c < NC; ++c) back[(size_t)si][(size_t)c] = c; continue; }
            if (!started) { V = CS[(size_t)si]; started = true; for (int c = 0; c < NC; ++c) back[(size_t)si][(size_t)c] = c; continue; }
            int best = (int)(std::max_element(V.begin(), V.end()) - V.begin());
            std::vector<double> NV((size_t)NC);
            for (int c = 0; c < NC; ++c) {
                double stay = V[(size_t)c] + sticky, sw = V[(size_t)best];
                if (stay >= sw) { NV[(size_t)c] = stay; back[(size_t)si][(size_t)c] = c; }
                else { NV[(size_t)c] = sw; back[(size_t)si][(size_t)c] = best; }
                NV[(size_t)c] += CS[(size_t)si][(size_t)c];
            }
            V.swap(NV);
        }
        if (started) {
            int cur = (int)(std::max_element(V.begin(), V.end()) - V.begin());
            for (int si = NS - 1; si >= 0; --si) {
                if (empty[(size_t)si]) continue;
                cpath[(size_t)si] = cur;
                cur = back[(size_t)si][(size_t)cur];
            }
        }
    }
    // "every 2 bars": the pair takes the chord that suits both bars best
    for (int si = 1; si < NS; ++si) {
        if (!defs[(size_t)si].tied) continue;
        const int a = si - 1;
        if (empty[(size_t)a] && empty[(size_t)si]) continue;
        int bestC = -1; double best = -1e18;
        for (int c = 0; c < NC; ++c) {
            double v = (empty[(size_t)a] ? 0 : CS[(size_t)a][(size_t)c]) + (empty[(size_t)si] ? 0 : CS[(size_t)si][(size_t)c]);
            if (v > best) { best = v; bestC = c; }
        }
        cpath[(size_t)a] = cpath[(size_t)si] = bestC;
        if (empty[(size_t)a]) { empty[(size_t)a] = false; CS[(size_t)a] = CS[(size_t)si]; bassOf[(size_t)a] = bassOf[(size_t)si]; }
        if (empty[(size_t)si]) { empty[(size_t)si] = false; CS[(size_t)si] = CS[(size_t)a]; bassOf[(size_t)si] = bassOf[(size_t)a]; }
    }
    A.slots.resize((size_t)NS);
    for (int si = 0; si < NS; ++si) {
        auto& sl = A.slots[(size_t)si];
        sl.start = defs[(size_t)si].s; sl.end = defs[(size_t)si].e; sl.bar = defs[(size_t)si].bar; sl.index = defs[(size_t)si].index;
        sl.tied = defs[(size_t)si].tied;
        sl.empty = empty[(size_t)si];
        if (sl.empty || cpath[(size_t)si] < 0) continue;
        int c = cpath[(size_t)si];
        sl.detected.root = c / (int)T.size(); sl.detected.type = c % (int)T.size();
        int bpc = bassOf[(size_t)si];
        if (bpc >= 0 && bpc != sl.detected.root && bassShare[(size_t)si] > 0.3) {
            auto pcs = chordPcs(sl.detected);
            if (std::find(pcs.begin(), pcs.end(), bpc) != pcs.end()) sl.detected.bass = bpc;
        }
        if (sl.tied && si > 0 && A.slots[(size_t)si - 1].detected.valid()) sl.detected = A.slots[(size_t)si - 1].detected;   // one chord for the pair
        // confidence: margin to the runner-up
        auto row = CS[(size_t)si];
        double best = row[(size_t)c]; row[(size_t)c] = -1e9;
        double second = *std::max_element(row.begin(), row.end());
        sl.confidence = (float)std::max(0.0, std::min(1.0, 0.5 + (best - second)));
    }

    // ---- bars Continue wrote: read as played
    for (auto& kv : edits.written)
        if (kv.first >= 0 && kv.first < NS && kv.second.valid()) {
            auto& sl = A.slots[(size_t)kv.first];
            sl.detected = kv.second; sl.empty = false; sl.confidence = std::max(sl.confidence, 0.9f);
        }
    // ---- what you chose, then colour
    for (int si = 0; si < NS; ++si) {
        auto& sl = A.slots[(size_t)si];
        auto it = edits.chords.find(si);
        sl.chord = sl.detected;
        if (it != edits.chords.end()) sl.chord = it->second;
        else if (auto at = edits.chordsAt.find(std::lround(sl.start * 1000)); at != edits.chordsAt.end() && at->second.valid()) sl.chord = at->second;
        else if (sl.tied && si > 0 && edits.chords.count(si - 1)) sl.chord = edits.chords.at(si - 1);   // the pair keeps one chord
    }
    for (int si = 0; si < NS; ++si) {
        auto& sl = A.slots[(size_t)si];
        if (edits.chords.count(si) || !sl.chord.valid()) continue;
        auto sc = slotColour.find(si);
        const HarmonicColour col = sc != slotColour.end() ? sc->second : colour;
        if (col == HarmonicColour::None) continue;
        Chord next; for (int j = si + 1; j < NS; ++j) if (A.slots[(size_t)j].chord.valid() && A.slots[(size_t)j].chord != sl.chord) { next = A.slots[(size_t)j].chord; break; }
        const KeySection* k = A.keyAtBar(sl.bar);
        if (k) sl.chord = colourChord(sl.chord, col, *k, next, lead, sl.start, sl.end, g.beatSecAt(sl.bar));
    }
    for (int si = 0; si < NS; ++si) {
        auto& sl = A.slots[(size_t)si];
        sl.changed = sl.chord.valid() && sl.chord != sl.detected;
        const KeySection* k = A.keyAtBar(sl.bar);
        if (!k || !sl.chord.valid()) continue;
        sl.roman = romanNumeral(sl.chord, k->tonic, k->mode);
        sl.borrowed = !chordInMode(sl.chord, k->tonic, k->mode);
        if (sl.borrowed) {
            // secondary dominant?
            auto& ct = T[(size_t)sl.chord.type];
            Chord next; for (int j = si + 1; j < NS; ++j) if (A.slots[(size_t)j].chord.valid()) { next = A.slots[(size_t)j].chord; if (next != sl.chord) break; }
            if (ct.family == 2 && next.valid() && pcMod(next.root - sl.chord.root) == 5 && pcMod(next.root - k->tonic) != 0)
                sl.function = "V7/" + romanNumeral(makeChord(next.root, T[(size_t)next.type].family == 1 ? "min" : "maj"), k->tonic, k->mode);
            else {
                for (int m : {0, 5, 1, 4, 3, 2, 7})
                    if (m != k->mode && chordInMode(sl.chord, k->tonic, m)) { sl.function = "borrowed from " + keyLabel(k->tonic, m); break; }
                if (sl.function.empty()) sl.function = "chromatic";
            }
        }
    }

    // ---- pivot chords into each new section
    for (size_t i = 1; i < A.keys.size(); ++i) {
        auto& prev = A.keys[i - 1]; auto& cur = A.keys[i];
        int first = 0; while (first < NS && A.slots[(size_t)first].bar < cur.startBar) ++first;
        first = std::min(first, NS - 1);
        int lowest = first; while (lowest > 0 && A.slots[(size_t)lowest - 1].bar >= cur.startBar - 2) --lowest;
        for (int si = first; si >= lowest; --si) {
            auto& sl = A.slots[(size_t)si];
            if (!sl.chord.valid()) continue;
            if (chordInMode(sl.chord, prev.tonic, prev.mode) && chordInMode(sl.chord, cur.tonic, cur.mode)) {
                cur.pivotSlot = si;
                cur.pivot = chordName(sl.chord, prefersFlats(prev.tonic, prev.mode)) + ": " +
                            romanNumeral(sl.chord, prev.tonic, prev.mode) + " = " + romanNumeral(sl.chord, cur.tonic, cur.mode);
                break;
            }
        }
    }
    return A;
}

// ================================================================= reharmonisation

std::vector<Suggestion> suggestChords(const HarmonyAnalysis& A, int slot, const std::vector<Note>& lead) {
    std::vector<Suggestion> out;
    if (slot < 0 || slot >= (int)A.slots.size()) return out;
    const auto& sl = A.slots[(size_t)slot];
    const Chord cur = sl.chord.valid() ? sl.chord : sl.detected;
    if (!cur.valid()) return out;
    const KeySection* key = A.keyAtBar(sl.bar);
    if (!key) return out;
    const auto& T = chordTypes();
    const bool flats = prefersFlats(key->tonic, key->mode);
    const double beat = A.grid.beatSec();
    Chord next;
    for (size_t j = (size_t)slot + 1; j < A.slots.size(); ++j) if (A.slots[j].chord.valid() && A.slots[j].chord != cur) { next = A.slots[j].chord; break; }
    const int curFam = T[(size_t)cur.type].family;
    const auto curPcs = chordPcs(cur);
    const std::string curName = chordName(cur, flats);
    const std::string nextName = next.valid() ? chordName(next, flats) : "";

    struct Cand { Chord c; std::string cat; float bold; std::string desc; };
    std::vector<Cand> cands;
    auto shared = [&](const Chord& c) { int n = 0; for (int p : chordPcs(c)) n += std::find(curPcs.begin(), curPcs.end(), p) != curPcs.end(); return n; };

    // 1. extension: same root, richer
    {
        static const std::map<int, std::vector<std::string>> ext = {
            {0, {"maj7", "maj9", "69", "add9", "maj7s11"}}, {1, {"m7", "m9", "m11", "madd9"}}, {2, {"9", "13"}},
            {3, {"7sus4"}}, {4, {"m7b5"}}, {5, {"aug7"}}, {6, {"add9", "sus2"}}};
        auto it = ext.find(curFam);
        if (it != ext.end())
            for (auto& id : it->second) {
                Chord c = makeChord(cur.root, id, cur.bass);
                if (c != cur && T[(size_t)c.type].iv.size() > T[(size_t)cur.type].iv.size())
                    cands.push_back({c, "extension", 0.12f, "Same chord, richer: adds " + std::string(T[(size_t)c.type].iv.size() - T[(size_t)cur.type].iv.size() > 1 ? "colour notes" : "a colour note") + " on top."});
            }
    }
    // 2. inside the mode you're in (any mode, any size): every chord built only from its
    // notes. The ones holding the mode's give-away note are its signature chords.
    {
        const auto& mi = modeLibrary()[(size_t)key->mode];
        const int colourPc = mi.colourStep >= 0 && mi.colourStep < (int)mi.steps.size() ? pcMod(key->tonic + mi.steps[(size_t)mi.colourStep]) : -1;
        const bool curHasColour = colourPc >= 0 && std::find(curPcs.begin(), curPcs.end(), colourPc) != curPcs.end();
        static const char* kinds[] = {"maj", "min", "7", "maj7", "m7", "m7b5", "sus2", "sus4", "7sus4", "add9", "madd9", "6", "m6",
                                      "maj9", "m9", "9", "m11", "13", "69", "maj7s11", "dim", "aug"};
        for (int st : mi.steps) {
            const int root = pcMod(key->tonic + st);
            if (root == cur.root) continue;
            for (const char* id : kinds) {
                if (chordTypeIndex(id) < 0) continue;
                Chord c = makeChord(root, id);
                if (!chordInMode(c, key->tonic, key->mode)) continue;
                const auto pcs = chordPcs(c);
                const int sh = shared(c);
                // how far it moves: notes it doesn't share, and how far the root travels
                const int rootMove = std::min(pcMod(root - cur.root), 12 - pcMod(root - cur.root));
                const float far = std::min(1.0f, 1.0f - (float)sh / (float)std::max(pcs.size(), curPcs.size()) + 0.08f * (float)rootMove / 6.0f);
                const bool colour = colourPc >= 0 && !curHasColour && std::find(pcs.begin(), pcs.end(), colourPc) != pcs.end();
                if (colour)
                    cands.push_back({c, "modal colour", 0.26f + 0.2f * far, "Brings in " + pcName(colourPc, flats) + ", the note that makes it " + mi.name + "."});
                else if (sh >= 2)
                    cands.push_back({c, "diatonic substitute", 0.16f + 0.22f * far, "Shares " + std::to_string(sh) + " notes with " + curName + "; stays inside " + keyLabel(key->tonic, key->mode) + "."});
                else if (sh == 1)
                    cands.push_back({c, "in the mode", 0.42f + 0.1f * far, "Further from " + curName + ", still only notes of " + keyLabel(key->tonic, key->mode) + "."});
            }
        }
    }
    // 3. pedal: another diatonic chord over the same bass
    if (modeLibrary()[(size_t)key->mode].steps.size() == 7)
        for (int d = 0; d < 7; ++d) {
            auto pcs = diatonicSeventh(key->tonic, key->mode, d);
            std::vector<int> triad(pcs.begin(), pcs.begin() + 3);
            int ti = identify(triad[0], triad);
            if (ti < 0 || triad[0] == cur.root) continue;
            Chord c; c.root = triad[0]; c.type = ti; c.bass = cur.bassPc();
            if (std::find(triad.begin(), triad.end(), c.bass) != triad.end()) continue;   // not a pedal then
            cands.push_back({c, "pedal", 0.36f + 0.12f * (1.0f - (float)shared(c) / 3.0f), "Floating, modal: the bass stays on " + pcName(cur.bassPc(), flats) + "."});
        }
    // 4. suspended
    for (const char* id : {"sus4", "sus2", "7sus4"}) {
        Chord c = makeChord(cur.root, id, cur.bass);
        if (c != cur) cands.push_back({c, "suspended", chordInMode(c, key->tonic, key->mode) ? 0.3f : 0.52f, "Leaves out the 3rd: open, unresolved."});
    }
    // 5. borrowed from a parallel mode, same degree
    for (int m : {0, 5, 1, 4, 3, 2, 7}) {
        if (m == key->mode) continue;
        auto& st = modeLibrary()[(size_t)m].steps;
        int rel = pcMod(cur.root - key->tonic);
        auto pos = std::find(st.begin(), st.end(), rel);
        if (pos == st.end()) continue;
        auto pcs = diatonicSeventh(key->tonic, m, (int)(pos - st.begin()));
        for (int size : {4, 3}) {
            std::vector<int> v(pcs.begin(), pcs.begin() + size);
            int ti = identify(v[0], v);
            if (ti < 0) continue;
            Chord c; c.root = v[0]; c.type = ti;
            if (c == cur || chordInMode(c, key->tonic, key->mode)) continue;
            std::string from = keyLabel(key->tonic, m);
            cands.push_back({c, "borrowed", 0.55f, "Borrowed from " + from + ": a moment of its colour, then back."});
            break;
        }
    }
    if (next.valid()) {
        // 6. secondary dominant of the next chord
        Chord v7 = makeChord(next.root + 7, "7");
        if (v7 != cur) cands.push_back({v7, "secondary dominant", 0.60f, "Pulls hard into " + nextName + " next."});
        // 7. tritone substitute (of the dominant into the next chord)
        Chord tt = makeChord(next.root + 1, "7");
        if (tt != cur) cands.push_back({tt, "tritone substitute", 0.72f, "The same pull into " + nextName + ", with the bass sliding down a half step."});
        // passing diminished
        Chord dim = makeChord(next.root - 1, "dim7");
        if (dim != cur) cands.push_back({dim, "passing diminished", 0.66f, "Climbs a half step into " + nextName + "."});
    }
    // 8. chromatic mediants
    for (int d : {3, 4, 8, 9}) {
        Chord c = makeChord(cur.root + d, curFam == 1 ? "maj" : "maj7");
        if (chordInMode(c, key->tonic, key->mode)) continue;
        cands.push_back({c, "chromatic mediant", 0.85f, "A cinematic shift: one note in common, the rest moves."});
    }

    // keep the best fitting few of each kind (outside the mode is always the bolder half)
    std::map<std::string, std::vector<Suggestion>> best;
    for (auto& c : cands) {
        float f = melodyFit(c.c, lead, sl.start, sl.end, beat);
        if (f < 0.55f) continue;
        bool dup = false;
        for (auto& kv : best) for (auto& o : kv.second) dup |= o.chord == c.c;
        if (dup) continue;
        Suggestion s; s.chord = c.c; s.name = chordName(c.c, flats); s.roman = romanNumeral(c.c, key->tonic, key->mode);
        s.category = c.cat; s.description = c.desc; s.fit = f;
        s.boldness = chordInMode(c.c, key->tonic, key->mode) ? std::min(c.bold, 0.5f) : std::max(c.bold, 0.5f);
        best[c.cat].push_back(s);
    }
    for (auto& kv : best) {
        auto v = kv.second;
        std::stable_sort(v.begin(), v.end(), [](auto& x, auto& y) { return x.fit > y.fit; });
        for (size_t i = 0; i < v.size() && i < 3; ++i) out.push_back(v[i]);
    }
    std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.boldness < b.boldness; });
    return out;
}

std::map<int, Chord> autoReharmonise(const HarmonyAnalysis& A, int from, int to, float boldness, const std::vector<Note>& lead) {
    std::map<int, Chord> out;
    if (boldness < 0.08f) return out;
    from = std::max(0, from); to = std::min(to, (int)A.slots.size() - 1);
    HarmonyAnalysis W = A;   // so each choice sees the previous ones
    int firstValid = -1, lastValid = -1;
    for (int si = 0; si < (int)A.slots.size(); ++si) if (A.slots[(size_t)si].chord.valid()) { if (firstValid < 0) firstValid = si; lastValid = si; }
    std::string prevCat;
    bool prevChanged = false;
    for (int si = from; si <= to; ++si) {
        const auto& sl = A.slots[(size_t)si];
        if (!W.slots[(size_t)si].chord.valid()) continue;
        // a chord that repeats in the next slot of the same bar keeps one choice
        if (si > from && A.slots[(size_t)si].detected == A.slots[(size_t)si - 1].detected && sl.bar == A.slots[(size_t)si - 1].bar) {
            if (!out.count(si - 1)) continue;
            if (melodyFit(out[si - 1], lead, sl.start, sl.end, A.grid.beatSec()) >= 0.3f) { out[si] = out[si - 1]; W.slots[(size_t)si].chord = out[si]; continue; }
            // the melody moves somewhere the new chord doesn't fit: this half gets its own choice
        }
        // the home chord at the very start and the very end stays: it's what makes the key
        const KeySection* key = A.keyAtBar(sl.bar);
        const bool home = key && sl.chord.root == key->tonic && sl.chord.bassPc() == key->tonic;
        int groupEnd = si;
        while (groupEnd + 1 < (int)A.slots.size() && A.slots[(size_t)groupEnd + 1].bar == sl.bar && A.slots[(size_t)groupEnd + 1].detected == sl.detected) ++groupEnd;
        if (home && (si == firstValid || groupEnd >= lastValid)) { prevChanged = false; continue; }
        // gentle settings leave every other chord as played
        if (boldness < 0.5f && prevChanged) { prevChanged = false; continue; }
        auto sug = suggestChords(W, si, lead);
        const Suggestion* pick = nullptr; float bestD = 1e9;
        for (auto& sg : sug) {
            float d = std::fabs(sg.boldness - boldness) - 0.3f * sg.fit;
            if (sg.category == "pedal" && boldness < 0.6f) d += 0.25f;     // slash chords over your bass: a spice, not a meal
            if (sg.chord.bass >= 0 && sg.chord.bass != sg.chord.root) d += 0.1f;
            if (sg.category == prevCat) d += 0.15f;                          // variety
            if (d < bestD) { bestD = d; pick = &sg; }
        }
        if (pick && std::fabs(pick->boldness - boldness) < 0.3f) {
            out[si] = pick->chord; W.slots[(size_t)si].chord = pick->chord; prevCat = pick->category; prevChanged = true;
        } else prevChanged = false;
    }
    return out;
}

// ================================================================= voicing

std::vector<int> voiceChord(const Chord& c, Voicing v, int ceiling, const std::vector<int>& previous, bool hasBass) {
    std::vector<int> out;
    if (!c.valid()) return out;
    auto& ct = chordTypes()[(size_t)c.type];
    // tones by importance: 3rd (or sus), 7th/6th, root, extensions, 5th
    std::vector<int> ivs = ct.iv, order;
    auto take = [&](std::initializer_list<int> want) { for (int w : want) if (std::find(ivs.begin(), ivs.end(), w) != ivs.end() && std::find(order.begin(), order.end(), w) == order.end()) order.push_back(w); };
    take({3, 4}); take({10, 11}); take({9}); take({0}); take({2, 1}); take({6, 5}); take({8}); take({7});
    for (int iv : ivs) if (std::find(order.begin(), order.end(), iv) == order.end()) order.push_back(iv);
    const int N = v == Voicing::Spread ? 5 : 4;
    std::vector<int> pcs;
    for (int iv : order) {
        if ((int)pcs.size() >= N) break;
        if (iv == 0 && hasBass && (int)ivs.size() > N) continue;
        pcs.push_back(pcMod(c.root + iv));
    }
    while ((int)pcs.size() < N) pcs.push_back(pcMod(c.root + (pcs.size() == 3 ? 7 : 0)));
    if (v == Voicing::Spread) {
        // root low, the rest close above
        int r = c.bassPc(), low = 36 + pcMod(r - 36);
        if (low > 47) low -= 12;
        auto upper = voiceChord(c, Voicing::Close, ceiling, {}, true);
        out.push_back(low);
        for (int n : upper) if (n - low >= 10) out.push_back(n);
        std::sort(out.begin(), out.end());
        return out;
    }
    ceiling = std::max(55, std::min(84, ceiling));
    // close position: try each tone on top, keep the one nearest the previous chord
    std::vector<int> bestV; double bestCost = 1e18;
    for (size_t top = 0; top < pcs.size(); ++top) {
        std::vector<int> notesV;
        int t = ceiling - pcMod(ceiling - pcs[top]);
        notesV.push_back(t);
        std::vector<int> others;
        for (size_t j = 0; j < pcs.size(); ++j) if (j != top) others.push_back(pcs[j]);
        int curN = t;
        // fill downward, each tone as the nearest below the last
        std::vector<int> remaining = others;
        while (!remaining.empty()) {
            int bestJ = 0, bestNote = -999;
            for (size_t j = 0; j < remaining.size(); ++j) {
                int n = curN - 1 - pcMod(curN - 1 - remaining[j]);
                if (n > bestNote) { bestNote = n; bestJ = (int)j; }
            }
            notesV.push_back(bestNote); curN = bestNote;
            remaining.erase(remaining.begin() + bestJ);
        }
        std::sort(notesV.begin(), notesV.end());
        double cost = 0;
        if (previous.size() == notesV.size()) for (size_t j = 0; j < notesV.size(); ++j) cost += std::abs(notesV[j] - previous[j]);
        else cost = std::abs(notesV.back() - (ceiling - 2)) * 2.0;
        if (notesV.front() < 50) cost += (50 - notesV.front()) * 3.0;
        if (cost < bestCost) { bestCost = cost; bestV = notesV; }
    }
    out = bestV;   // ascending
    if (out.size() >= 4) {
        if (v == Voicing::Drop2) out[out.size() - 2] -= 12;
        else if (v == Voicing::Drop3) out[out.size() - 3] -= 12;
        else if (v == Voicing::Open) { out[out.size() - 2] -= 12; out[out.size() - 4] -= 12; }
    }
    for (auto& n : out) while (n < 40) n += 12;
    std::sort(out.begin(), out.end());
    return out;
}

// ================================================================= parts

namespace {
int toneRole(int iv) {   // 0 root, 1 third, 2 fifth, 3 seventh/sixth, 4 ninth, 5 fourth
    switch (iv) {
        case 0: return 0;
        case 3: case 4: return 1;
        case 6: case 7: case 8: return 2;
        case 9: case 10: case 11: return 3;
        case 1: case 2: return 4;
        default: return 5;
    }
}
// the chord tone of `to` doing the same job as `pc` did in `from`
int mapTone(int pc, const Chord& from, const Chord& to, bool isBass) {
    if (isBass && pc == from.bassPc()) return to.bassPc();
    const int role = toneRole(pcMod(pc - from.root));
    const auto& iv = chordTypes()[(size_t)to.type].iv;
    for (int x : iv) if (toneRole(x) == role) return pcMod(to.root + x);
    if (role == 3 || role == 4) for (int x : iv) if (toneRole(x) == 0) return pcMod(to.root + x);
    for (int x : iv) if (toneRole(x) == 2) return pcMod(to.root + x);
    return to.root;
}
int nearestPc(int pc, int near) {   // the pitch with this pitch class nearest to `near`
    int p = near - pcMod(near - pc);
    return (near - p > 6) ? p + 12 : p;
}
} // namespace


int leadVoiceIndex(LeadChoice c, int V) {
    if (V <= 1) return 0;
    switch (c) {
        case LeadChoice::Top: return 0;
        case LeadChoice::Voice2: return 1;
        case LeadChoice::Middle: return V / 2;
        case LeadChoice::Bass: return V - 1;
    }
    return 0;
}

namespace {
int scaleStep(int pitch, int steps, const KeySection* k) {
    // move `steps` scale steps (negative = down) inside the key's mode
    int n = pitch, dir = steps < 0 ? -1 : 1, left = std::abs(steps);
    for (int guard = 0; left > 0 && guard < 40; ++guard) {
        n += dir;
        if (!k || modeContains(k->mode, k->tonic, n)) --left;
    }
    return n;
}
int velocityNear(const std::vector<Note>& lead, double t) {
    int v = 80; double best = 1e9;
    for (auto& n : lead) { double d = n.start <= t && n.end > t ? 0 : std::min(std::fabs(n.start - t), std::fabs(n.end - t)); if (d < best) { best = d; v = n.velocity > 0 ? n.velocity : 80; } }
    return v;
}
Note mk(double s, double e, int p, int vel) { Note n; n.start = s; n.end = e; n.pitch = p; n.velocity = std::max(1, std::min(127, vel)); n.amplitude = n.velocity / 127.0f; return n; }
int leadAt(const std::vector<Note>& lead, double t) { for (auto& n : lead) if (n.start <= t + 1e-6 && n.end > t + 1e-6) return n.pitch; return -1; }
} // namespace

bool partFlag(const HarmonySettings& h, const std::string& key) {
    if (key == "harmony") return h.secondVoice;
    if (key == "pad") return h.pad;
    if (key == "counter") return h.counter;
    if (key == "fourpart") return h.fourPart;
    if (key == "bassline") return h.bassLine;
    return false;
}
bool partWanted(const HarmonySettings& h, const std::string& key) {
    if (partFlag(h, key)) return true;
    auto it = h.partSlots.find(key);
    if (it != h.partSlots.end()) for (auto& kv : it->second) if (kv.second) return true;
    return false;
}
std::string partKey(const std::string& inst) {
    if (inst == "harmony" || inst == "pad" || inst == "counter" || inst == "bassline") return inst;
    if (inst == "alto" || inst == "tenor" || inst == "choirbass") return "fourpart";
    return "";
}

std::vector<Part> buildHarmonyParts(const HarmonyAnalysis& A, const std::vector<Note>& voiced, int V,
                                    const HarmonySettings& h, std::vector<std::string>* msgs) {
    std::vector<Part> parts;
    V = std::max(1, V);
    const int li = leadVoiceIndex(h.lead, V);
    const double beat = A.grid.beatSec();
    const bool leadIsBass = V > 1 && li == V - 1;

    std::vector<std::vector<Note>> lines((size_t)V);
    for (auto& n : voiced) lines[(size_t)std::max(0, std::min(V - 1, n.voice < 0 ? 0 : n.voice))].push_back(n);
    std::vector<Note> lead = lines[(size_t)li];
    for (auto& n : lead) n.pitch = std::max(0, std::min(127, n.pitch + 12 * h.leadOctave));

    auto addPart = [&](const std::string& name, const std::string& inst, int role, std::vector<Note> notes) {
        Part p; p.name = name; p.instrument = inst; p.seat = inst; p.role = role; p.channel = (int)parts.size() % 16;
        std::sort(notes.begin(), notes.end(), [](auto& a, auto& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
        p.notes = std::move(notes);
        parts.push_back(std::move(p));
    };

    // slots whose chord was changed: played accompaniment gives way there
    bool anyChanged = false; for (auto& s : A.slots) anyChanged |= s.changed;

    addPart("Lead", "lead", 0, lead);
    // Your other lines. Where a chord changed, each note moves to the tone doing the same job
    // in the new chord (the root stays the root, the 3rd the 3rd), so your rhythm and pattern
    // stay and only the harmony changes. A note held into a changed chord is struck again there.
    auto revoice = [&](Note n, int slot, bool isBass) {
        if (slot < 0) return n;
        const auto& sl = A.slots[(size_t)slot];
        if (!sl.changed || !sl.chord.valid() || !sl.detected.valid()) return n;
        const auto from = chordPcs(sl.detected), to = chordPcs(sl.chord);
        const int pc = pcMod(n.pitch);
        int target;
        if (std::find(from.begin(), from.end(), pc) != from.end()) target = mapTone(pc, sl.detected, sl.chord, isBass);
        else if (std::find(to.begin(), to.end(), pc) != to.end()) target = pc;   // a passing note that still fits
        else {
            int best = to.front(), bd = 99;
            for (int t : to) { const int d = std::min(pcMod(t - pc), pcMod(pc - t)); if (d < bd) { bd = d; best = t; } }
            target = best;
        }
        n.pitch = std::max(0, std::min(127, nearestPc(target, n.pitch)));
        return n;
    };
    for (int v = 0; v < V; ++v) {
        if (v == li) continue;
        const bool isBass = v == V - 1;
        std::vector<Note> keep;
        for (const auto& n : lines[(size_t)v]) {
            // cut where the harmony changes under the note (into or out of a changed chord)
            std::vector<double> cuts{n.start};
            const int s0 = A.slotAt(n.start + 1e-4);
            for (int j = std::max(0, s0) + 1; j < (int)A.slots.size() && A.slots[(size_t)j].start < n.end - 0.02; ++j)
                if (s0 >= 0 && (A.slots[(size_t)j].changed || A.slots[(size_t)j - 1].changed) && A.slots[(size_t)j].chord != A.slots[(size_t)j - 1].chord)
                    cuts.push_back(A.slots[(size_t)j].start);
            cuts.push_back(n.end);
            for (size_t c = 0; c + 1 < cuts.size(); ++c) {
                Note piece = n; piece.start = cuts[c]; piece.end = cuts[c + 1];
                if (c > 0) piece.id = -1;
                if (piece.end - piece.start <= 0.02) continue;
                keep.push_back(revoice(piece, A.slotAt(piece.start + 1e-4), isBass));
            }
        }
        addPart(isBass ? "Bass" : "Voice " + std::to_string(v + 1), isBass ? "bass" : "voice", isBass ? 2 : 1, keep);
    }
    if (anyChanged && V > 1 && msgs) msgs->push_back("In the bars you reharmonised, your played lines move to the new chords");

    // merged chord spans
    struct Span { double s, e; Chord c; bool changed; };
    std::vector<Span> spans;
    for (auto& sl : A.slots) {
        if (!sl.chord.valid()) continue;
        if (!spans.empty() && spans.back().c == sl.chord && std::fabs(spans.back().e - sl.start) < 1e-6) { spans.back().e = sl.end; spans.back().changed |= sl.changed; }
        else spans.push_back({sl.start, sl.end, sl.chord, sl.changed});
    }

    // ---- pad
    const bool wantPad = partWanted(h, "pad");
    if (wantPad) {
        std::vector<Note> pad; std::vector<int> prev;
        const int warmShift = h.colour == HarmonicColour::Warm ? -4 : 0;
        for (auto& sp : spans) {
            if (!wantPad && !sp.changed) { prev.clear(); continue; }
            int ceiling = 74;
            if (!leadIsBass) {
                int lo = 999; for (auto& n : lead) if (n.end > sp.s && n.start < sp.e) lo = std::min(lo, n.pitch);
                if (lo < 999) ceiling = lo - 2;
            }
            ceiling += warmShift;
            auto vs = voiceChord(sp.c, h.voicing, ceiling, prev, h.bassLine || V > 1);
            int vel = (int)(velocityNear(lead, sp.s) * 0.7);
            for (int p : vs) pad.push_back(mk(sp.s, sp.e, p, vel));
            prev = vs;
        }
        addPart("Pad", "pad", 3, pad);
    }

    // ---- bass line (also fills the played bass where chords changed)
    auto bassNotes = [&](bool onlyChanged) {
        std::vector<Note> b; int prev = 40;
        for (auto& sp : spans) {
            int pc = sp.c.bassPc(), n = 36 + pcMod(pc - 36);
            if (std::abs(n + 12 - prev) < std::abs(n - prev) && n + 12 <= 52) n += 12;
            prev = n;
            if (onlyChanged && !sp.changed) continue;
            int vel = (int)(velocityNear(lead, sp.s) * 0.8);
            for (auto& sl : A.slots)   // one note per chord slot
                if (sl.start >= sp.s - 1e-6 && sl.start < sp.e - 1e-6) b.push_back(mk(sl.start, std::min(sp.e, sl.end), n, vel));
        }
        return b;
    };
    if (partWanted(h, "bassline")) addPart("Bass line", "bassline", 2, bassNotes(false));

    auto chordAt = [&](double t) -> Chord { int s = A.slotAt(t + 1e-4); return s >= 0 ? A.slots[(size_t)s].chord : Chord{}; };

    // ---- second voice: in 2nds, 3rds, 4ths, 5ths, 6ths or octaves with the lead, inside the
    // mode; below it (above when you ask, or when the lead is the bass)
    if (partWanted(h, "harmony")) {
        std::vector<Note> sv;
        const int ivAll = std::max(2, std::min(8, h.secondInterval));
        const int dirAll = (h.secondAbove || leadIsBass) ? 1 : -1;
        for (auto& n : lead) {
            int iv = ivAll, dir = dirAll;
            auto own = h.secondSlots.find(A.slotAt(n.start + 1e-4));   // chords with their own interval
            if (own != h.secondSlots.end()) { iv = std::max(2, std::min(8, own->second.first)); dir = (own->second.second || leadIsBass) ? 1 : -1; }
            const bool sweet = iv == 3 || iv == 6;   // 3rds and 6ths lean on chord tones; the others keep their interval
            const KeySection* k = A.keyAt(n.start);
            int t = iv == 8 ? n.pitch + 12 * dir : scaleStep(n.pitch, dir * (iv - 1), k);
            Chord c = chordAt(n.start);
            if (c.valid() && iv != 8) {
                auto pcs = chordPcs(c);
                bool isCT = std::find(pcs.begin(), pcs.end(), pcMod(t)) != pcs.end();
                int cls = isCT ? 0 : clashClass(chordTypes()[(size_t)c.type].family, pcMod(t - c.root));
                bool strong = std::fmod(n.start / beat, 1.0) < 0.1 && (n.end - n.start) >= 0.5 * beat;
                if (cls == 2 || (sweet && strong && !isCT)) {
                    int best = t, bd = 99;
                    for (int d = -2; d <= 2; ++d) {
                        int cand = t + d;
                        if ((cand - n.pitch) * dir <= 0) continue;   // stays on its side of the lead
                        if (std::find(pcs.begin(), pcs.end(), pcMod(cand)) != pcs.end() && std::abs(d) < bd) { bd = std::abs(d); best = cand; }
                    }
                    t = best;
                }
            }
            sv.push_back(mk(n.start, n.end, std::max(0, std::min(127, t)), (int)(n.velocity * 0.85)));
        }
        static const char* ivName[] = {"", "", "2nds", "3rds", "4ths", "5ths", "6ths", "7ths", "octaves"};
        addPart(std::string("Harmony (") + ivName[ivAll] + (dirAll > 0 ? " above)" : " below)"), "harmony", 1, sv);
    }

    // ---- counter-melody: moves while the lead holds, holds while the lead moves
    if (partWanted(h, "counter") && !lead.empty()) {
        std::vector<Note> cm;
        std::vector<int> lp; for (auto& n : lead) lp.push_back(n.pitch);
        std::sort(lp.begin(), lp.end());
        int med = lp[lp.size() / 2];
        int lo = std::max(48, med - 15), hi = std::min(76, med - 3);
        if (hi - lo < 5) lo = hi - 7;
        double endT = 0; for (auto& n : lead) endT = std::max(endT, n.end);
        int cur = -1, dir = -1, lastLead = -1;
        for (double t = 0; t < endT - 1e-6; t += beat) {
            Chord c = chordAt(t);
            if (!c.valid()) { cur = -1; continue; }
            const KeySection* k = A.keyAt(t);
            auto pcs = chordPcs(c);
            bool leadMoves = false;
            for (auto& n : lead) if (n.start >= t - 1e-6 && n.start < t + beat - 1e-6) { leadMoves = true; if (lastLead >= 0) dir = n.pitch > lastLead ? -1 : (n.pitch < lastLead ? 1 : dir); lastLead = n.pitch; }
            auto nearestCT = [&](int from) { int best = from, bd = 99; for (int d = -6; d <= 6; ++d) if (std::find(pcs.begin(), pcs.end(), pcMod(from + d)) != pcs.end() && std::abs(d) < bd && from + d >= lo && from + d <= hi) { bd = std::abs(d); best = from + d; } return best; };
            int ceilingNow = leadAt(lead, t + 1e-3); if (ceilingNow < 0) ceilingNow = 128;
            if (cur < 0) { cur = nearestCT((lo + hi) / 2); cm.push_back(mk(t, t + beat, cur, velocityNear(lead, t) * 3 / 4)); continue; }
            bool isCT = std::find(pcs.begin(), pcs.end(), pcMod(cur)) != pcs.end();
            int nextP = cur;
            if (leadMoves) { if (!isCT) nextP = nearestCT(cur); }
            else {
                nextP = scaleStep(cur, dir, k);
                if (nextP < lo || nextP > hi) { dir = -dir; nextP = scaleStep(cur, dir, k); }
                bool onBar = std::fabs(A.grid.barStart(A.grid.barAt(t + 1e-6)) - t) < 1e-3;
                if (onBar) nextP = nearestCT(nextP);
            }
            while (nextP >= ceilingNow - 1) nextP = scaleStep(nextP, -1, k);
            if (nextP == cur && !cm.empty() && std::fabs(cm.back().end - t) < 1e-6) cm.back().end = t + beat;
            else cm.push_back(mk(t, t + beat, nextP, velocityNear(lead, t) * 3 / 4));
            cur = nextP;
        }
        addPart("Counter-melody", "counter", 1, cm);
    }

    // ---- 4-part harmony: the lead on top, alto, tenor and bass below, by the rules
    if (partWanted(h, "fourpart") && !lead.empty()) {
        std::vector<Note> al, te, ba;
        int pA = -1, pT = -1, pB = -1, pS = -1;
        for (size_t i = 0; i < lead.size(); ++i) {
            const Note& s = lead[i];
            Chord c = chordAt(s.start);
            if (!c.valid()) { pA = pT = pB = -1; continue; }
            auto pcs = chordPcs(c);
            bool sIsCT = std::find(pcs.begin(), pcs.end(), pcMod(s.pitch)) != pcs.end();
            bool passing = !sIsCT && (s.end - s.start) < beat && std::fmod(s.start / beat, 1.0) > 0.1;
            if (passing && pA >= 0) { al.back().end = te.back().end = ba.back().end = s.end; pS = s.pitch; continue; }
            const KeySection* k = A.keyAt(s.start);
            const int lt = k ? pcMod(k->tonic - 1) : -1;
            const bool hasLT = k && modeContains(k->mode, k->tonic, lt);
            const int third = [&] { for (int p : pcs) { int r = pcMod(p - c.root); if (r == 3 || r == 4) return p; } return -1; }();
            int seventh = -1; for (int p : pcs) { int r = pcMod(p - c.root); if (r == 10 || r == 11 || (r == 9 && pcs.size() == 4 && chordTypes()[(size_t)c.type].family == 4)) seventh = p; }
            double best = 1e18; int bA = -1, bT = -1, bB = -1;
            for (int B2 = 38; B2 <= 60; ++B2) {
                if (pcMod(B2) != c.bassPc() && !(pcMod(B2) == third && c.bass < 0)) continue;
                for (int T2 = 48; T2 <= 67; ++T2) {
                    if (std::find(pcs.begin(), pcs.end(), pcMod(T2)) == pcs.end() || T2 <= B2 || T2 - B2 > 19) continue;
                    for (int A2 = 55; A2 <= 74; ++A2) {
                        if (std::find(pcs.begin(), pcs.end(), pcMod(A2)) == pcs.end() || A2 <= T2 || A2 >= s.pitch || s.pitch - A2 > 12 || A2 - T2 > 12) continue;
                        std::vector<int> v = {s.pitch, A2, T2, B2};
                        std::set<int> have; for (int x : v) have.insert(pcMod(x));
                        double cost = 0;
                        if (!have.count(c.root)) cost += 30;
                        if (third >= 0 && !have.count(third)) cost += 40;
                        if (seventh >= 0 && !have.count(seventh)) cost += 12;
                        if (pcMod(B2) != c.bassPc()) cost += 6;   // first inversion
                        int ltCount = 0; for (int x : v) ltCount += hasLT && pcMod(x) == lt;
                        if (ltCount > 1) cost += 25;
                        int thirdCount = 0; for (int x : v) thirdCount += pcMod(x) == third;
                        if (thirdCount > 1) cost += 4;
                        if (pA >= 0) {
                            cost += std::abs(A2 - pA) + std::abs(T2 - pT) + 0.5 * std::abs(B2 - pB);
                            int pv[4] = {pS, pA, pT, pB}, nv[4] = {s.pitch, A2, T2, B2};
                            for (int x = 0; x < 4; ++x) for (int y = x + 1; y < 4; ++y) {
                                int i0 = pcMod(pv[x] - pv[y]), i1 = pcMod(nv[x] - nv[y]);
                                bool moved = pv[x] != nv[x] && pv[y] != nv[y];
                                if (moved && i0 == i1 && (i1 == 7 || i1 == 0)) cost += 40;   // parallel 5ths / 8ves
                            }
                        } else cost += std::abs(A2 - (s.pitch - 5)) + std::abs(T2 - 57) + std::abs(B2 - 45) * 0.5;
                        if (cost < best) { best = cost; bA = A2; bT = T2; bB = B2; }
                    }
                }
            }
            if (bA < 0) { pA = pT = pB = -1; continue; }
            int vel = (int)(s.velocity * 0.8);
            al.push_back(mk(s.start, s.end, bA, vel)); te.push_back(mk(s.start, s.end, bT, vel)); ba.push_back(mk(s.start, s.end, bB, vel));
            pA = bA; pT = bT; pB = bB; pS = s.pitch;
        }
        // repeated notes held together
        for (auto* line : {&al, &te, &ba}) {
            std::vector<Note> merged;
            for (auto& n : *line) {
                if (!merged.empty() && merged.back().pitch == n.pitch && n.start - merged.back().end < 0.05 && A.grid.barAt(n.start + 1e-6) == A.grid.barAt(merged.back().start + 1e-6)) merged.back().end = n.end;
                else merged.push_back(n);
            }
            *line = merged;
        }
        addPart("Alto", "alto", 1, al); addPart("Tenor", "tenor", 1, te); addPart("Bass (4-part)", "choirbass", 2, ba);
    }

    int id = 0;
    for (auto& p : parts) for (auto& n : p.notes) if (n.id < 0) n.id = 100000 + id++;
    // switched on or off chord by chord; parts you edited by hand keep your notes
    for (auto& p : parts) {
        const std::string key = partKey(p.instrument);
        if (key.empty()) continue;
        const bool global = partFlag(h, key);
        auto it = h.partSlots.find(key);
        const bool autoPad = key == "pad" && !partWanted(h, "pad");   // only there because chords were changed
        if (!autoPad && (it != h.partSlots.end() || !global)) {
            p.notes.erase(std::remove_if(p.notes.begin(), p.notes.end(), [&](const Note& n) {
                const int s = A.slotAt(n.start + 1e-4);
                bool on = global;
                if (it != h.partSlots.end()) { auto f = it->second.find(s); if (f != it->second.end()) on = f->second; }
                return !on;
            }), p.notes.end());
        }
        auto fz = h.frozen.find(p.instrument);
        if (fz != h.frozen.end() && partWanted(h, key)) {
            p.notes = fz->second;
            std::sort(p.notes.begin(), p.notes.end(), [](auto& a, auto& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
        }
    }
    // added parts kept inside a range (by octaves)
    for (auto& p : parts) {
        auto r = h.ranges.find(p.instrument);
        if (r == h.ranges.end() || partKey(p.instrument).empty()) continue;
        const int lo = r->second.first, hi = r->second.second;
        if (hi - lo < 11) continue;
        for (auto& n : p.notes) { while (n.pitch < lo) n.pitch += 12; while (n.pitch > hi) n.pitch -= 12; }
        p.lowest = lo; p.highest = hi;
    }
    // muted bars: silent everywhere (notes ringing into them stop at the bar line)
    if (!h.mutedBars.empty())
        for (auto& p : parts) {
            std::vector<Note> keep;
            for (auto n : p.notes) {
                const int b0 = A.grid.barAt(n.start + 1e-6);
                if (h.mutedBars.count(b0)) continue;
                for (int b = b0 + 1; A.grid.barStart(b) < n.end - 1e-6; ++b)
                    if (h.mutedBars.count(b)) { n.end = A.grid.barStart(b); break; }
                if (n.end - n.start > 0.01) keep.push_back(n);
            }
            p.notes.swap(keep);
        }
    return parts;
}

// ================================================================= whole-piece edits

void remapSlots(const HarmonyAnalysis& before, const HarmonyAnalysis& after, HarmonySettings& h) {
    // for every new slot: the old slot that held its start
    std::vector<int> from(after.slots.size(), -1);
    for (size_t j = 0; j < after.slots.size(); ++j) from[j] = before.slotAt(after.slots[j].start + 1e-4);
    auto remap = [&](auto& m) {
        auto old = m; m.clear();
        for (size_t j = 0; j < from.size(); ++j) {
            if (from[j] < 0) continue;
            auto it = old.find(from[j]);
            if (it != old.end()) m[(int)j] = it->second;
        }
    };
    remap(h.edits.chords); remap(h.edits.written); remap(h.secondSlots); remap(h.slotColour);
    for (auto& kv : h.partSlots) remap(kv.second);
    // things kept by bar: the bar that now starts nearest the same time
    auto bar = [&](int b) { return std::max(0, after.grid.barAt(before.grid.barStart(b) + 1e-4)); };
    if (!h.edits.keys.empty()) {
        for (auto& k : h.edits.keys) { k.startBar = bar(k.startBar); k.endBar = std::max(k.startBar + 1, bar(k.endBar)); }
        h.edits.keys.front().startBar = 0;
        for (size_t i = 1; i < h.edits.keys.size(); ++i) h.edits.keys[i].startBar = std::max(h.edits.keys[i].startBar, h.edits.keys[i - 1].startBar + 1), h.edits.keys[i - 1].endBar = h.edits.keys[i].startBar;
    }
    std::set<int> muted; for (int b : h.mutedBars) muted.insert(bar(b)); h.mutedBars = muted;
    std::map<int, ChordRhythm> rh; for (auto& kv : h.edits.rhythm) rh[bar(kv.first)] = kv.second; h.edits.rhythm = rh;
    std::map<int, std::vector<int>> sp; for (auto& kv : h.edits.split) sp[bar(kv.first)] = kv.second; h.edits.split = sp;
    if (h.edits.bars > 0) h.edits.bars = std::max(1, bar(h.edits.bars));
    // chords placed by time become chords of the slots that start there
    for (auto& [ms, c] : h.edits.chordsAt) {   // times are kept to the millisecond: the slot that starts nearest
        int best = -1; double bd = 0.003;
        for (size_t j = 0; j < after.slots.size(); ++j) { const double d = std::abs(after.slots[j].start - ms / 1000.0); if (d < bd) { bd = d; best = (int)j; } }
        if (best >= 0) h.edits.chords[best] = c;
    }
    h.edits.chordsAt.clear();
}

const char* passLabel(PassKind k) {
    switch (k) {
        case PassKind::Hold: return "Hold";
        case PassKind::Step: return "Step";
        case PassKind::Dominant: return "Dominant";
        case PassKind::Diminished: return "Diminished";
        case PassKind::Suspended: return "Sus";
        case PassKind::Tritone: return "Tritone";
    }
    return "";
}

Chord passingChord(const HarmonyAnalysis& A, int slot, const Chord& cur, const Chord& next, PassKind kind) {
    if (!cur.valid()) return cur;
    const Chord to = next.valid() ? next : cur;
    switch (kind) {
        case PassKind::Hold: return cur;
        case PassKind::Dominant: return makeChord(to.root + 7, "7");                  // V7 of what comes next
        case PassKind::Diminished: return makeChord(to.root - 1, "dim7");             // a half step under it
        case PassKind::Suspended: return makeChord(to.root + 7, "7sus4");             // its dominant, suspended
        case PassKind::Tritone: return makeChord(to.root + 1, "7");                   // sliding down a half step into it
        case PassKind::Step: {
            // the chord of the mode one step from the next chord's root, on the side we come from
            const KeySection* k = slot >= 0 && slot < (int)A.slots.size() ? A.keyAtBar(A.slots[(size_t)slot].bar) : nullptr;
            if (!k) return cur;
            const auto& st = modeLibrary()[(size_t)k->mode].steps;
            if (st.size() != 7) return makeChord(to.root + 2, "min");
            int idx = -1;
            for (size_t i = 0; i < st.size(); ++i) if (pcMod(k->tonic + st[i]) == to.root) idx = (int)i;
            if (idx < 0) return makeChord(to.root + 2, "min");
            const bool up = pcMod(to.root - cur.root) <= 6;   // climbing into it: approach from below
            const int d = (idx + (up ? 6 : 1)) % 7;
            auto pcs = diatonicSeventh(k->tonic, k->mode, d);
            const bool rich = chordTypes()[(size_t)cur.type].iv.size() >= 4;
            const int ti = identify(pcs[0], rich ? pcs : std::vector<int>(pcs.begin(), pcs.begin() + 3));
            Chord c; c.root = pcs[0]; c.type = ti >= 0 ? ti : chordTypeIndex("min");
            return c;
        }
    }
    return cur;
}

int transposeShift(int fromTonic, int toTonic) {
    int d = pcMod(toTonic - fromTonic);
    return d > 5 ? d - 12 : d;
}

int transposePitch(int pitch, int fromTonic, int fromMode, int toTonic, int toMode) {
    const int shift = transposeShift(fromTonic, toTonic);
    if (fromMode < 0 || toMode < 0 || fromMode == toMode) return pitch + shift;
    const auto& a = modeLibrary()[(size_t)fromMode].steps;
    const auto& b = modeLibrary()[(size_t)toMode].steps;
    if (a.size() != b.size()) return pitch + shift;
    const int rel = pcMod(pitch - fromTonic);
    const int base = pitch - rel + shift;                 // the new tonic at or below
    int d = 0;
    for (size_t i = 0; i < a.size(); ++i) if (a[i] <= rel) d = (int)i;
    return base + b[(size_t)d] + (rel - a[(size_t)d]);
}

// ================================================================= continue

namespace {
struct Rng { unsigned s; float next() { s = s * 1664525u + 1013904223u; return (float)((s >> 8) & 0xFFFFFF) / 16777216.0f; } };
} // namespace

ContinuePlan planContinue(const HarmonyAnalysis& A, const std::vector<Note>& voiced, int V, int li, const ContinueOptions& o) {
    ContinuePlan P;
    P.firstBar = A.bars; P.bars = std::max(1, std::min(32, o.bars));
    if (A.slots.empty()) return P;
    const Grid& g = A.grid;
    const int lastBar = A.bars - 1;
    const KeySection* key = A.keyAtBar(lastBar);
    if (!key) return P;
    P.keyName = keyLabel(key->tonic, key->mode);
    const auto& T = chordTypes();
    const int tonic = key->tonic, mode = key->mode;
    const auto& steps = modeLibrary()[(size_t)mode].steps;

    // ---- what the piece is like: sevenths? how often do chords change?
    int valid = 0, rich = 0, changes = 0; Chord prevC;
    std::map<std::pair<int, int>, int> used;   // (root, type) the piece used in this key
    for (auto& sl : A.slots) {
        if (!sl.chord.valid()) continue;
        ++valid; rich += T[(size_t)sl.chord.type].iv.size() >= 4;
        if (sl.chord != prevC) ++changes;
        prevC = sl.chord;
        if (A.keyAtBar(sl.bar) == key) used[{sl.chord.root, sl.chord.type}]++;
    }
    const bool sevenths = valid > 0 && rich * 10 >= valid * 4;
    const float changesPerBar = (float)changes / (float)std::max(1, A.bars);
    Chord lastChord; for (auto& sl : A.slots) if (sl.chord.valid()) lastChord = sl.chord;
    Chord firstChord; for (auto& sl : A.slots) if (sl.chord.valid()) { firstChord = sl.chord; break; }

    // ---- new slots, laid out like the analysis would
    std::vector<int> group;   // which chord each new slot plays
    ChordRhythm lastR = ChordRhythm::Auto;
    for (auto& sl : A.slots) if (sl.bar == lastBar) { lastR = sl.tied ? ChordRhythm::TwoBars : lastR; }
    int groups = 0;
    for (int j = 0; j < P.bars; ++j) {
        const int b = P.firstBar + j;
        const double bs = g.barStart(b), be = g.barStart(b + 1);
        const int n = g.defaultSlots(b);
        const bool split = changesPerBar > 1.3f && n >= 2;
        for (int k = 0; k < n; ++k) {
            ChordSlot s; s.start = bs + (be - bs) * k / n; s.end = bs + (be - bs) * (k + 1) / n; s.bar = b; s.index = k;
            P.slots.push_back(s);
            group.push_back(split ? groups + k : groups);
        }
        groups += split ? n : 1;
    }

    // ---- the chords this key offers
    struct Cand { Chord c; bool inMode; };
    std::vector<Cand> vocab;
    auto addC = [&](const Chord& c, bool in) {
        for (auto& v : vocab) if (v.c == c) return;
        vocab.push_back({c, in});
    };
    if (steps.size() == 7)
        for (int d = 0; d < 7; ++d) {
            auto pcs = diatonicSeventh(tonic, mode, d);
            std::vector<int> pick = sevenths ? pcs : std::vector<int>(pcs.begin(), pcs.begin() + 3);
            int ti = identify(pcs[0], pick);
            if (ti < 0) ti = identify(pcs[0], std::vector<int>(pcs.begin(), pcs.begin() + 3));
            if (ti >= 0) { Chord c; c.root = pcs[0]; c.type = ti; addC(c, true); }
        }
    else
        for (int st : steps) {
            static const std::vector<const char*> kRichIds{"m7", "7", "maj7", "min", "maj"}, kPlainIds{"min", "maj", "sus4", "5"};
            for (const char* id : sevenths ? kRichIds : kPlainIds) {
                Chord c = makeChord(tonic + st, id);
                if (chordInMode(c, tonic, mode)) { addC(c, true); break; }
            }
        }
    if (o.surprise > 0.35f)   // borrowed from the parallel keys
        for (int m : {0, 5, 1, 4, 7}) {
            if (m == mode) continue;
            for (int d = 0; d < 7; ++d) {
                auto pcs = diatonicSeventh(tonic, m, d);
                std::vector<int> pick = sevenths ? pcs : std::vector<int>(pcs.begin(), pcs.begin() + 3);
                int ti = identify(pcs[0], pick);
                if (ti < 0) continue;
                Chord c; c.root = pcs[0]; c.type = ti;
                if (!chordInMode(c, tonic, mode) && T[(size_t)ti].family != 4) addC(c, false);
            }
        }
    if (vocab.empty()) addC(makeChord(tonic, "maj"), true);

    // ---- the ending
    auto tonicChord = [&]() {
        for (auto& v : vocab) if (v.inMode && v.c.root == tonic) return v.c;
        return makeChord(tonic, modeContains(mode, tonic, tonic + 3) && !modeContains(mode, tonic, tonic + 4) ? "min" : "maj");
    };
    auto dominant = [&]() {
        Chord v7 = makeChord(tonic + 7, sevenths ? "7" : "maj");
        if (chordInMode(v7, tonic, mode)) return v7;
        const std::string& mn = modeLibrary()[(size_t)mode].name;
        if (mn == "Minor" || mn == "Harmonic minor" || mn == "Melodic minor") return makeChord(tonic + 7, "7");   // the minor key's borrowed V7
        for (int r : {10, 5, 1})   // ♭VII, IV, ♭II: how modes without a leading note come home
            for (auto& v : vocab) if (v.inMode && v.c.root == pcMod(tonic + r)) return v.c;
        return vocab.front().c;
    };
    std::map<int, Chord> forced;   // group -> chord
    const int G = groups;
    if (o.ending == Ending::Cadence) { forced[G - 1] = tonicChord(); if (G >= 2) forced[G - 2] = dominant(); }
    else if (o.ending == Ending::Open) forced[G - 1] = dominant();
    else if (firstChord.valid()) {
        Chord v = makeChord(firstChord.root + 7, "7");
        forced[G - 1] = v;
        if (G >= 3) forced[G - 2] = makeChord(firstChord.root + 2, "m7");
    }

    // ---- the chords in between: a weighted walk
    Rng rng{o.seed * 2654435761u + (unsigned)A.bars * 97u + 7u};
    auto motion = [&](const Chord& a, const Chord& b) {
        if (!a.valid()) return 0.0f;
        const int r = pcMod(b.root - a.root);
        if (r == 0) return a == b ? -3.0f : -1.0f;
        switch (r) { case 5: return 1.0f; case 7: return 0.45f; case 2: return 0.5f; case 10: return 0.45f; case 9: return 0.55f; case 3: return 0.35f; case 8: return 0.4f; case 4: return 0.25f; default: return 0.0f; }
    };
    for (auto& [i, c] : o.fixed)   // chords you chose come first
        if (i >= 0 && i < (int)group.size() && c.valid()) forced[group[(size_t)i]] = c;
    std::vector<Chord> chosen((size_t)G);
    Chord prev = lastChord;
    for (int k = 0; k < G; ++k) {
        auto f = forced.find(k);
        if (f != forced.end()) { chosen[(size_t)k] = f->second; prev = f->second; continue; }
        auto nf = forced.find(k + 1);
        std::vector<float> w; float sum = 0;
        for (auto& v : vocab) {
            float sc = motion(prev, v.c);
            if (nf != forced.end()) sc += 0.8f * motion(v.c, nf->second);
            if (v.c.root == tonic && k > 0 && k < G - 2) sc -= 0.3f;        // home only now and then
            auto u = used.find({v.c.root, v.c.type});
            if (u != used.end()) sc += 0.9f * (1.0f - o.surprise);           // familiar: the piece's own chords
            if (!v.inMode) sc -= 1.6f * (1.0f - o.surprise);                 // surprising: borrowed chords
            else if (u == used.end()) sc += 0.6f * o.surprise;               // ...and the ones it hasn't used
            if (nf != forced.end() && v.c == nf->second) sc -= 1.5f;
            const float temp = 0.35f + 0.9f * o.surprise;
            float x = std::exp(sc / temp);
            w.push_back(x); sum += x;
        }
        float r = rng.next() * sum; size_t pick = 0;
        for (; pick + 1 < w.size(); ++pick) { if (r < w[pick]) break; r -= w[pick]; }
        chosen[(size_t)k] = vocab[pick].c; prev = vocab[pick].c;
    }
    const bool flats = prefersFlats(tonic, mode);
    for (size_t i = 0; i < P.slots.size(); ++i) {
        auto& s = P.slots[i];
        s.chord = s.detected = chosen[(size_t)group[i]];
        s.roman = romanNumeral(s.chord, tonic, mode);
        s.borrowed = !chordInMode(s.chord, tonic, mode);
        s.confidence = 1.0f;
        (void)flats;
    }

    // ---- your lines carry on (not the lead)
    if (V < 2) { P.lines.push_back("No accompaniment was played: the pad and bass line fill the new bars"); return P; }
    auto onsets = [&](int b) { int n = 0; for (auto& x : voiced) n += g.barAt(x.start + 1e-6) == b && x.voice != li; return n; };
    int srcEnd = lastBar;
    if (A.bars >= 3 && onsets(lastBar) * 2 < onsets(lastBar - 1)) srcEnd = lastBar - 1;   // the last bar is an ending: copy the bars before it
    auto chordAtOld = [&](double t) { int s = A.slotAt(t + 1e-4); return s >= 0 ? A.slots[(size_t)s].chord : Chord{}; };
    auto chordAtNew = [&](double t) { for (auto& s : P.slots) if (t >= s.start - 1e-6 && t < s.end - 1e-6) return s.chord; return P.slots.back().chord; };
    for (int v = 0; v < V; ++v) {
        if (v == li) continue;
        std::vector<Note> line; for (auto& n : voiced) if (n.voice == v) line.push_back(n);
        if (line.empty()) continue;
        auto pattern = [&](int b) { std::vector<long> on; for (auto& n : line) if (g.barAt(n.start + 1e-6) == b) on.push_back(std::lround((n.start - g.barStart(b)) / g.beatSecAt(b) * 4)); return on; };
        int period = 1;
        if (srcEnd >= 1 && pattern(srcEnd) != pattern(srcEnd - 1) && !pattern(srcEnd - 1).empty()) period = 2;
        std::vector<int> src;
        for (int b = srcEnd - period + 1; b <= srcEnd; ++b) src.push_back(std::max(0, b));
        bool any = false; for (int b : src) any |= !pattern(b).empty();
        const bool isBass = v == V - 1;
        const std::string name = isBass ? "Bass" : "Voice " + std::to_string(v + 1);
        if (!any) { P.lines.push_back(name + ": rests, as it did at the end"); continue; }
        int lastPitch = line.back().pitch;
        for (int j = 0; j < P.bars; ++j) {
            const int sb = src[(size_t)(j % (int)src.size())], nb = P.firstBar + j;
            const double s0 = g.barStart(sb), sl = g.barStart(sb + 1) - s0;
            const double n0 = g.barStart(nb), nl = g.barStart(nb + 1) - n0;
            for (auto& n : line) {
                if (g.barAt(n.start + 1e-6) != sb) continue;
                Note x = n;
                x.start = n0 + (n.start - s0) / sl * nl;
                x.end = std::min(n0 + nl * 2, x.start + (n.end - n.start) / sl * nl);
                if (j == P.bars - 1) x.end = std::min(x.end, n0 + nl);
                const Chord oc = chordAtOld(n.start), nc = chordAtNew(x.start);
                int pc = pcMod(n.pitch);
                if (oc.valid() && nc.valid()) {
                    const auto opcs = chordPcs(oc);
                    if (std::find(opcs.begin(), opcs.end(), pc) != opcs.end()) pc = mapTone(pc, oc, nc, isBass);
                    else {
                        // a passing note: the same steps from the chord tone below it
                        int below = n.pitch, steps = 0;
                        while (std::find(opcs.begin(), opcs.end(), pcMod(below)) == opcs.end() && steps < 6) { below = scaleStep(below, -1, key); ++steps; }
                        int base = nearestPc(mapTone(pcMod(below), oc, nc, isBass), below);
                        pc = pcMod(scaleStep(base, steps, key));
                    }
                }
                x.pitch = nearestPc(pc, n.pitch);
                if (isBass && std::abs(x.pitch - lastPitch) > 7) { int alt = x.pitch + (x.pitch > lastPitch ? -12 : 12); if (std::abs(alt - n.pitch) <= 9) x.pitch = alt; }
                x.pitch = std::max(0, std::min(127, x.pitch));
                lastPitch = x.pitch;
                x.lockedVoice = v; x.voice = v; x.id = -1; x.uncertain = false; x.confidence = 1.0f;
                P.notes.push_back(x);
            }
        }
        P.lines.push_back(name + (period == 2 ? ": its 2-bar pattern, on the new chords" : ": its last bar's pattern, on the new chords"));
    }
    std::sort(P.notes.begin(), P.notes.end(), [](auto& a, auto& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
    return P;
}

// ================================================================= MIDI file extras

void harmonyMeta(const HarmonyAnalysis& A, std::vector<KeySignatureEvent>& keys, std::vector<MarkerEvent>& marks) {
    keys.clear(); marks.clear();
    for (auto& k : A.keys) {
        bool fl = prefersFlats(k.tonic, k.mode);
        const std::string& n = modeLibrary()[(size_t)k.mode].name;
        bool minor = n == "Minor" || n == "Harmonic minor" || n == "Melodic minor";
        KeySignatureEvent e; e.time = A.grid.barStart(k.startBar); e.minor = minor;
        e.sharps = minor ? sharpsOf(k.tonic + 3, fl) : sharpsOf(parentMajor(k.tonic, k.mode), fl);
        keys.push_back(e);
        marks.push_back({e.time, "Key: " + keyLabel(k.tonic, k.mode)});
    }
    Chord last;
    for (auto& s : A.slots) {
        if (!s.chord.valid() || s.chord == last) continue;
        marks.push_back({s.start, chordName(s.chord, A.flats(s.bar))});
        last = s.chord;
    }
    std::stable_sort(marks.begin(), marks.end(), [](auto& a, auto& b) { return a.time < b.time; });
}

} // namespace orch
