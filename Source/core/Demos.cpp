// More demo songs (originals, written for Batuta): a gothic fairy-tale waltz
// fairy-tale scores, and an action trailer. The fantasy piece in F stays the test song (defaultDoc).
#include "Music.h"
#include <algorithm>
#include <cmath>

namespace bt {
namespace {
struct Ch { int root; int kind; double beats; int bass = -1; };   // 0 major, 1 minor, 2 dominant 7th, 3 sus4, 4 augmented,
                                                                 // 5 minor 7th, 6 major 7th, 7 diminished, 8 half-diminished, 9 minor 6th
struct Nt { int pitch; double len; };              // pitch -1: a rest
using Bar = std::vector<Nt>;
struct Part { const char* name; int bars; int build; const char* idea; };

// the lines and the little helpers every demo uses
struct Writer {
    Song s;
    Line lead {"Lead", LineRole::Melody, {}, true}, second {"Second voice", LineRole::SecondVoice, {}, true}, runs {"Runs", LineRole::Counter, {}, true},
         chords {"Chords", LineRole::Harmony, {}, true}, bass {"Bass", LineRole::Bass, {}, true};
    void add(Line& l, double at, double len, int pitch, int vel) { if (pitch >= 0) l.notes.push_back({at, std::max(0.05, len - 0.04), pitch, std::clamp(vel, 1, 127), s.nextId++}); }
    static int near(int pc, int lo) { return lo + ((pc - lo) % 12 + 12) % 12; }
    static std::vector<int> tones(const Ch& c) {
        static const std::vector<int> iv[10] = {{0, 4, 7}, {0, 3, 7}, {0, 4, 7, 10}, {0, 5, 7}, {0, 4, 8}, {0, 3, 7, 10}, {0, 4, 7, 11}, {0, 3, 6}, {0, 3, 6, 10}, {0, 3, 7, 9}};
        std::vector<int> v; for (int i : iv[std::clamp(c.kind, 0, 9)]) v.push_back((c.root + i) % 12);
        return v;
    }
    // chords: each held `hits` times across its length; the bass under them (pattern: 0 held, 1 root-fifth, 2 waltz)
    void chordBar(double t, const std::vector<Ch>& cs, int vel, int hits, int bassPattern, int bassLo = 36, int chordLo = 52) {
        double at = t;
        for (auto& c : cs) {
            const double each = c.beats / hits;
            for (int h = 0; h < hits; ++h) for (int pc : tones(c)) add(chords, at + h * each, each, near(pc, chordLo), vel - (h % 2) * 4);
            const int r = near(c.bass >= 0 ? c.bass : c.root, bassLo);
            if (bassPattern == 1 && c.beats >= 4) { add(bass, at, 2, r, vel + 8); add(bass, at + 2, 2, near(c.root + 7, bassLo), vel + 4); }
            else if (bassPattern == 2) { add(bass, at, 1, r, vel + 10); }
            else add(bass, at, c.beats, r, vel + 8);
            at += c.beats;
        }
    }
    void line(Line& l, double t, const Bar& b, int shift, int vel) { double at = t; for (auto& n : b) { add(l, at, n.len, n.pitch < 0 ? -1 : n.pitch + shift, vel + (at == t ? 6 : 0)); at += n.len; } }
    void run(Line& l, const std::vector<int>& scale, int from, int to, double at, double len, int vel) {
        std::vector<int> ps; const int dir = to >= from ? 1 : -1;
        for (int p = from; dir > 0 ? p <= to : p >= to; p += dir) if (std::find(scale.begin(), scale.end(), p % 12) != scale.end()) ps.push_back(p);
        for (size_t k = 0; k < ps.size(); ++k) add(l, at + len * k / ps.size(), len / ps.size(), ps[k], vel + (int) k);
    }
    // the second voice by the SMART rule, on the chord of that moment
    void voiceUnder(double t, const Bar& b, int shift, const std::vector<Ch>& cs, const std::vector<int>& scale, int vel) {
        double at = 0; int prev = -1;
        for (auto& n : b) {
            if (n.pitch >= 0) {
                double c0 = 0; const Ch* ch = &cs.front();
                for (auto& c : cs) { if (at < c0 + c.beats - 1e-6) { ch = &c; break; } c0 += c.beats; }
                const bool strong = n.len >= 0.9 || std::abs(at - std::round(at)) < 1e-6;
                const int q = smartSecondVoice(n.pitch + shift, tones(*ch), scale, prev, strong, ch->root % 12); prev = q;
                add(second, t + at, n.len, q, vel);
            }
            at += n.len;
        }
    }
    void key(int from, int to, int tonic, const char* mode) { KeySpan k; k.startBar = from; k.endBar = to; k.tonic = tonic; k.mode = std::max(0, orch::findMode(mode)); k.sure = 1; k.userSet = true; s.keyEdits.push_back(k); }
};

const int G3 = 55, A3 = 57, B3 = 59, C4 = 60, Cs4 = 61, D4 = 62, Ds4 = 63, E4 = 64, F4 = 65, Fs4 = 66, G4 = 67, Gs4 = 68, Ab4 = 68, A4 = 69, As4 = 70, Bb4 = 70, B4 = 71,
          C5 = 72, Cs5 = 73, D5 = 74, Ds5 = 75, Eb5 = 75, E5 = 76, F5 = 77, Fs5 = 78, G5 = 79, Ab5 = 80;
const int E_ = 4, F_ = 5, G_ = 7, A_ = 9, B_ = 11, C_ = 0, D_ = 2, Ab_ = 8, Bb_ = 10, Eb_ = 3;

// ---------------------------------------------------------------- 2. "Gothic carousel" (E minor, 3/4)
// A music-box waltz that grows into a grand, slightly crooked carousel: a rising minor arpeggio
// that slips down chromatically, the major chord where you expect minor, a choir, a clockwork
// middle with staccato woodwinds, a Phrygian shadow, and the music box again at the end.
const Part kGothic[] = {
    {"Music box", 8, 0, "Music box"},
    {"Waltz", 16, 0, "Waltz"},
    {"Choir", 16, 1, "Choir in harmony"},
    {"Clockwork", 16, 0, "Clockwork"},
    {"Shadow", 12, 2, "Creeping dread"},
    {"Grand waltz", 16, 0, "Big tune"},
    {"Coda", 8, 0, "Music box"},
};
const std::vector<Bar> kGTheme = {
    {{E4, 1}, {G4, 1}, {B4, 1}}, {{C5, 2}, {B4, 1}}, {{B4, 1}, {As4, 1}, {A4, 1}}, {{G4, 2}, {Fs4, 1}},
    {{E4, 1}, {G4, 1}, {B4, 1}}, {{E5, 2}, {Ds5, 1}}, {{D5, 1}, {Cs5, 1}, {C5, 1}}, {{B4, 3}},
    {{C5, 1.5}, {B4, 0.5}, {A4, 1}}, {{G4, 1}, {Fs4, 1}, {E4, 1}}, {{A4, 1.5}, {G4, 0.5}, {Fs4, 1}}, {{Ds4, 3}},
    {{E4, 1}, {G4, 1}, {B4, 1}}, {{E5, 1}, {Fs5, 1}, {G5, 1}}, {{Fs5, 1}, {Ds5, 1}, {B4, 1}}, {{E5, 3}}};
const std::vector<Ch> kGChords = {{E_, 1, 3}, {C_, 0, 3}, {E_, 1, 3}, {B_, 4, 3}, {E_, 1, 3}, {E_, 0, 3}, {D_, 2, 3}, {B_, 2, 3},
                                  {A_, 1, 3}, {E_, 1, 3}, {A_, 1, 3}, {B_, 2, 3}, {E_, 1, 3}, {C_, 0, 3}, {B_, 2, 3}, {E_, 1, 3}};
const std::vector<Bar> kGClock = {
    {{B4, .5}, {C5, .5}, {B4, .5}, {As4, .5}, {B4, 1}}, {{G4, .5}, {A4, .5}, {B4, .5}, {D5, .5}, {C5, 1}}, {{A4, .5}, {B4, .5}, {A4, .5}, {Gs4, .5}, {A4, 1}}, {{Fs4, .5}, {G4, .5}, {A4, .5}, {C5, .5}, {B4, 1}},
    {{B4, .5}, {C5, .5}, {B4, .5}, {As4, .5}, {B4, 1}}, {{G4, .5}, {B4, .5}, {E5, .5}, {G5, .5}, {Fs5, 1}}, {{E5, .5}, {Ds5, .5}, {E5, .5}, {B4, .5}, {G4, 1}}, {{E4, 3}}};
const std::vector<Ch> kGClockCh = {{E_, 1, 3}, {C_, 0, 3}, {A_, 1, 3}, {D_, 2, 3}, {E_, 1, 3}, {E_, 1, 3}, {B_, 2, 3}, {E_, 1, 3}};
const std::vector<Bar> kGShadow = {
    {{E4, 3}}, {{F4, 3}}, {{E4, 1.5}, {Ds4, 1.5}}, {{E4, 3}}, {{G4, 3}}, {{Ab4, 3}}, {{G4, 1.5}, {Fs4, 1.5}}, {{G4, 3}},
    {{B4, 3}}, {{C5, 3}}, {{B4, 1.5}, {As4, 1.5}}, {{B4, 3}}};
const std::vector<Ch> kGShadowCh = {{E_, 1, 3}, {F_, 0, 3}, {B_, 2, 3}, {E_, 1, 3}, {C_, 1, 3}, {Ab_, 0, 3}, {D_, 2, 3}, {E_, 1, 3},
                                    {E_, 1, 3}, {A_, 1, 3}, {B_, 2, 3}, {B_, 4, 3}};

Song gothicSong() {
    Writer w; Song& s = w.s;
    s.title = "Gothic carousel"; s.bpm = 138; s.num = 3; s.den = 4;
    const std::vector<int> Eharm = {4, 6, 7, 9, 11, 0, 3}, Emin = {4, 6, 7, 9, 11, 0, 2};
    double t = 0; int bar = 0;
    for (const auto& part : kGothic) {
        const std::string nm = part.name;
        for (int k = 0; k < part.bars; ++k, ++bar, t += 3) {
            if (nm == "Music box" || nm == "Coda") {   // the music box: the first half of the tune, high and fragile, over a low E
                const int i = nm == "Coda" ? (k < 4 ? k : 12 + (k - 4)) : k;
                w.chordBar(t, {kGChords[(size_t) i]}, 40 - (nm == "Coda" ? k * 2 : 0), 1, 0, 28);
                w.bass.notes.back().pitch = 40;
                w.line(w.lead, t, kGTheme[(size_t) i], 12, 58 - (nm == "Coda" ? k * 3 : 0));
            } else if (nm == "Waltz" || nm == "Grand waltz") {   // the waltz: bass on one, the tune in full; the second time grand, with a second voice and runs
                const bool grand = nm == "Grand waltz";
                const auto c = kGChords[(size_t) k];
                w.chordBar(t, {c}, grand ? 100 : 68, 1, 2, 36);
                w.line(w.lead, t, kGTheme[(size_t) k], grand ? 12 : 0, grand ? 112 : 82);
                if (grand) w.voiceUnder(t, kGTheme[(size_t) k], 12, {c}, Eharm, 100);
                if (grand && (k == 7 || k == 15)) w.run(w.runs, Eharm, k == 7 ? B3 : E4, k == 7 ? B4 + 12 : E5 + 12, t + 1, 2, 96);
            } else if (nm == "Choir") {   // the choir sings the tune, a second voice under it
                const auto c = kGChords[(size_t) k];
                w.chordBar(t, {c}, 74 + k, 1, 0, 36);
                w.line(w.lead, t, kGTheme[(size_t) k], 0, 86 + k);
                w.voiceUnder(t, kGTheme[(size_t) k], 0, {c}, Eharm, 80 + k);
            } else if (nm == "Clockwork") {   // a crooked little machine: staccato eighths, chromatic neighbours; the second time with runs
                const int i = k % 8;
                w.chordBar(t, {kGClockCh[(size_t) i]}, 70, 3, 0, 36);   // short chords on every beat
                w.line(w.lead, t, kGClock[(size_t) i], 0, 88);
                if (k >= 8 && (i == 3 || i == 7)) w.run(w.runs, Eharm, i == 3 ? D4 : B3, i == 3 ? A4 + 12 : E5, t + (i == 7 ? 0 : 1), 2, 84);
            } else {   // the shadow: E Phrygian, the tune slow and low, the F major chord where it hurts
                w.chordBar(t, {kGShadowCh[(size_t) k]}, 64 + k * 3, 1, 0, 28);
                w.line(w.lead, t, kGShadow[(size_t) k], -12, 74 + k * 3);
                if (k == 11) w.run(w.runs, Eharm, B3, B4 + 12, t, 3, 90);   // up into the grand waltz
            }
        }
    }
    s.bars = bar;
    s.lines = {w.lead, w.second, w.runs, w.chords, w.bass};
    w.key(0, 56, E_, "Harmonic minor"); w.key(56, 68, E_, "Phrygian"); w.key(68, 92, E_, "Harmonic minor");
    return s;
}

// ---------------------------------------------------------------- 3. "Ignition" (C minor, 4/4, a trailer)
// A low drone, a pulse that builds, braams, a rise, the drop into a big theme with choir, an action
// section, a breakdown, the final statement and two last hits.
const Part kTrailer[] = {
    {"Drone", 4, 0, "Low drone"},
    {"Pulse", 8, 2, "Pulse build"},
    {"Braams", 4, 0, "Braams and hits"},
    {"Rise", 4, 2, "Rise"},
    {"Theme", 8, 0, "Epic choir"},
    {"Action", 8, 0, "Battle"},
    {"Breakdown", 4, 0, "Trailer drop"},
    {"Final", 8, 1, "Ostinato and choir of brass"},
    {"Last hits", 2, 0, "Braams and hits"},
};
const std::vector<Bar> kTTheme = {
    {{C5, 1.5}, {G4, 0.5}, {C5, 1}, {D5, 1}}, {{Eb5, 2}, {D5, 1}, {C5, 1}}, {{Bb4, 1.5}, {Ab4, 0.5}, {Bb4, 1}, {C5, 1}}, {{G4, 4}},
    {{C5, 1.5}, {G4, 0.5}, {C5, 1}, {D5, 1}}, {{Eb5, 2}, {F5, 1}, {G5, 1}}, {{Ab5, 2}, {G5, 1}, {F5, 1}}, {{G5, 4}}};
const std::vector<std::vector<Ch>> kTThemeCh = {{{C_, 1, 4}}, {{Ab_, 0, 2}, {Bb_, 0, 2}}, {{Eb_, 0, 4}}, {{G_, 0, 4}}, {{C_, 1, 4}}, {{C_, 1, 4}}, {{F_, 1, 4}}, {{G_, 0, 4}}};
const std::vector<std::vector<Ch>> kTLoop = {{{C_, 1, 4}}, {{Ab_, 0, 4}}, {{Eb_, 0, 4}}, {{Bb_, 0, 4}}};

Song trailerSong() {
    Writer w; Song& s = w.s;
    s.title = "Ignition"; s.bpm = 112;
    const std::vector<int> Cmin = {0, 2, 3, 5, 7, 8, 10}, Charm = {0, 2, 3, 5, 7, 8, 11};
    // the motif: two notes and a fall, hinted before the theme says it
    const std::vector<Bar> motif = {{{C5, 3}, {-1, 1}}, {{Eb5, 2}, {D5, 2}}, {{-1, 4}}, {{G4, 4}}};
    double t = 0; int bar = 0;
    for (const auto& part : kTrailer) {
        const std::string nm = part.name;
        for (int k = 0; k < part.bars; ++k, ++bar, t += 4) {
            if (nm == "Drone") {
                w.chordBar(t, {{C_, 1, 4}}, 40 + k * 4, 1, 0, 24);
                if (k == 3) w.line(w.lead, t, {{-1, 2}, {C5, 2}}, 0, 50);
            } else if (nm == "Pulse") {   // the loop, in eighths, growing; the motif comes and goes
                w.chordBar(t, kTLoop[(size_t) (k % 4)], 56 + k * 5, 1, 0, 24);
                w.line(w.lead, t, motif[(size_t) (k % 4)], 0, 60 + k * 4);
            } else if (nm == "Braams") {   // huge chords on the downbeat, then nothing
                static const std::vector<Ch> bc = {{C_, 1, 4}, {Ab_, 0, 4}, {F_, 1, 4}, {G_, 0, 4}};
                w.add(w.chords, t, 1.5, Writer::near(bc[(size_t) k].root, 48), 120); for (int pc : Writer::tones(bc[(size_t) k])) w.add(w.chords, t, 1.5, Writer::near(pc, 55), 116);
                w.add(w.bass, t, 3, Writer::near(bc[(size_t) k].root, 24), 124);
            } else if (nm == "Rise") {   // the rise: the chords climb, faster and faster
                static const std::vector<std::vector<Ch>> rc = {{{Ab_, 0, 4}}, {{Bb_, 0, 4}}, {{C_, 1, 4}}, {{G_, 3, 2}, {G_, 0, 2}}};
                w.chordBar(t, rc[(size_t) k], 70 + k * 10, 4 << std::min(k, 2), 0, 24);
                if (k == 3) w.run(w.runs, Charm, G3, G5, t, 4, 90);
            } else if (nm == "Theme" || nm == "Final") {   // the theme; the last time an octave up, with a second voice
                const bool fin = nm == "Final";
                w.chordBar(t, kTThemeCh[(size_t) k], fin ? 110 : 96, 4, 1, 24);
                w.line(w.lead, t, kTTheme[(size_t) k], fin ? 12 : 0, fin ? 120 : 108);
                if (fin) w.voiceUnder(t, kTTheme[(size_t) k], 12, kTThemeCh[(size_t) k], Cmin, 108);
                if (k == 3 || k == 7) w.run(w.runs, k == 7 ? Charm : Cmin, C4, k == 7 ? G5 : C5 + 12, t + 2, 2, 100);
            } else if (nm == "Action") {   // running sixteenths in the chords, the theme in pieces
                w.chordBar(t, kTLoop[(size_t) (k % 4)], 100, 1, 1, 24);
                w.line(w.lead, t, kTTheme[(size_t) (k % 4)], 0, 104);
                if (k == 7) w.run(w.runs, Charm, G3, C5, t + 2, 2, 104);
            } else if (nm == "Breakdown") {   // silence and single hits
                if (k % 2 == 0) { for (int pc : Writer::tones({C_, 1, 4})) w.add(w.chords, t, 1, Writer::near(pc, 55), 118); w.add(w.bass, t, 2, 24, 124); }
                if (k == 3) w.line(w.lead, t, {{-1, 3}, {G4, 1}}, 0, 90);
            } else {   // last hits: C minor, twice
                for (int pc : Writer::tones({C_, 1, 4})) { w.add(w.chords, t, 1, Writer::near(pc, 55), 124); w.add(w.chords, t + 2, 2, Writer::near(pc, 55), 127); }
                w.add(w.bass, t, 1, 24, 127); w.add(w.bass, t + 2, 2, 24, 127);
                w.line(w.lead, t, k == 0 ? Bar {{C5, 1}, {-1, 1}, {C5, 2}} : Bar {{C5, 4}}, 0, 124);
            }
        }
    }
    s.bars = bar;
    s.lines = {w.lead, w.second, w.runs, w.chords, w.bass};
    w.key(0, bar, C_, "Minor");
    return s;
}

// ---------------------------------------------------------------- the other demos, written as text
// A tune: "F#5:2 E5:1 | A4:4" (bars split by |, r = a rest). Chords: "D | D/F# | G Bm" (several in a
// bar share it evenly). Each demo: two themes (A and B), a sketch of motif (M), and its sections.
int pitchOf(const std::string& t) {
    static const int base[7] = {9, 11, 0, 2, 4, 5, 7};   // A B C D E F G
    int pc = base[(t[0] - 'A') % 7]; size_t i = 1;
    while (i < t.size() && (t[i] == '#' || t[i] == 'b')) { pc += t[i] == '#' ? 1 : -1; ++i; }
    const int oct = std::atoi(t.c_str() + i);
    return (oct + 1) * 12 + pc;
}
std::vector<Bar> tune(const std::string& text) {
    std::vector<Bar> out(1);
    size_t i = 0;
    while (i < text.size()) {
        while (i < text.size() && text[i] == ' ') ++i;
        if (i >= text.size()) break;
        if (text[i] == '|') { out.emplace_back(); ++i; continue; }
        size_t j = i; while (j < text.size() && text[j] != ' ' && text[j] != '|') ++j;
        const std::string tok = text.substr(i, j - i); i = j;
        const auto c = tok.find(':');
        const std::string nm = tok.substr(0, c); const double len = std::atof(tok.c_str() + c + 1);
        out.back().push_back({nm == "r" ? -1 : pitchOf(nm), len});
    }
    return out;
}
std::vector<std::vector<Ch>> harmony(const std::string& text, double barBeats) {
    std::vector<std::vector<std::string>> bars(1);
    size_t i = 0;
    while (i < text.size()) {
        while (i < text.size() && text[i] == ' ') ++i;
        if (i >= text.size()) break;
        if (text[i] == '|') { bars.emplace_back(); ++i; continue; }
        size_t j = i; while (j < text.size() && text[j] != ' ' && text[j] != '|') ++j;
        bars.back().push_back(text.substr(i, j - i)); i = j;
    }
    std::vector<std::vector<Ch>> out;
    for (auto& b : bars) {
        std::vector<Ch> v;
        for (auto& sym : b) {
            Ch c; size_t k = 1;
            static const int base[7] = {9, 11, 0, 2, 4, 5, 7};
            c.root = base[(sym[0] - 'A') % 7];
            while (k < sym.size() && (sym[k] == '#' || sym[k] == 'b') && !(sym[k] == 'b' && k + 1 < sym.size() && sym[k + 1] == '5')) { c.root += sym[k] == '#' ? 1 : -1; ++k; }
            c.root = (c.root + 12) % 12;
            std::string q = sym.substr(k), bass;
            const auto sl = q.find('/'); if (sl != std::string::npos) { bass = q.substr(sl + 1); q = q.substr(0, sl); }
            c.kind = q == "m" ? 1 : q == "7" ? 2 : q == "sus" ? 3 : q == "+" ? 4 : q == "m7" ? 5 : q == "maj7" ? 6 : q == "dim" ? 7 : q == "m7b5" ? 8 : q == "m6" ? 9 : 0;
            if (!bass.empty()) c.bass = (pitchOf(bass + "0") % 12 + 12) % 12;
            c.beats = barBeats / (double) b.size();
            v.push_back(c);
        }
        out.push_back(v);
    }
    return out;
}

struct Sec {
    const char* name; const char* idea; int build;
    char theme;          // 'A', 'B' or 'M' (the motif)
    int shift, vel, hits, bass;   // octaves of the tune (semitones), loudness, chord repeats per bar, bass pattern (0 held, 1 root-fifth, 2 on the beat)
    bool second, runs, ostinato, lead;   // a second voice, a run into the next section, a ticking arpeggio (counter-line), the tune on
    int bars;            // 0: the whole theme; less: only its first bars; more: repeated
};
struct DemoSpec {
    const char* title; const char* label; double bpm; int num, den; int tonic; const char* mode;
    const char* themeA; const char* chordsA; const char* themeB; const char* chordsB; const char* motif; const char* chordsM;
    std::vector<Sec> secs;
};

Song songFrom(const DemoSpec& d) {
    Writer w; Song& s = w.s;
    s.title = d.title; s.bpm = d.bpm; s.num = d.num; s.den = d.den;
    const double bb = d.num * 4.0 / d.den;
    const auto A = tune(d.themeA), B = tune(d.themeB), M = tune(d.motif);
    const auto cA = harmony(d.chordsA, bb), cB = harmony(d.chordsB, bb), cM = harmony(d.chordsM, bb);
    const auto& lib = orch::modeLibrary();
    const int mode = std::max(0, orch::findMode(d.mode));
    std::vector<int> scale; for (int st : lib[(size_t) mode].steps) scale.push_back((d.tonic + st) % 12);
    double t = 0; int bar = 0;
    for (auto& sc : d.secs) {
        const auto& mel = sc.theme == 'A' ? A : sc.theme == 'B' ? B : M;
        const auto& chs = sc.theme == 'A' ? cA : sc.theme == 'B' ? cB : cM;
        const int n = sc.bars > 0 ? sc.bars : (int) mel.size();
        for (int k = 0; k < n; ++k, ++bar, t += bb) {
            const auto& m = mel[(size_t) k % mel.size()];
            const auto& c = chs[(size_t) k % chs.size()];
            w.chordBar(t, c, sc.vel, std::max(1, sc.hits), sc.bass, 36, 52);
            if (sc.lead) w.line(w.lead, t, m, sc.shift, sc.vel + 10);
            if (sc.second && sc.lead) w.voiceUnder(t, m, sc.shift, c, scale, sc.vel + 2);
            if (sc.ostinato) {   // a ticking arpeggio through the chord, in eighths
                const auto tn = Writer::tones(c.front());
                std::vector<int> lad; for (int p = 62; p <= 86 && lad.size() < 6; ++p) if (std::find(tn.begin(), tn.end(), p % 12) != tn.end()) lad.push_back(p);
                static const int pat[8] = {0, 1, 2, 3, 2, 1, 2, 1};
                for (int e = 0; e < (int) (bb * 2); ++e) w.add(w.runs, t + e * 0.5, 0.5, lad[(size_t) pat[e % 8] % lad.size()], sc.vel - 6 + (e % 2 ? 0 : 6));
            }
            if (sc.runs && k == n - 1) {   // a run up into what's next
                const int from = Writer::near(c.back().root, 60), to = from + 12;
                w.run(w.runs, scale, from, to, t + bb - 2, 2, sc.vel);
            }
        }
    }
    s.bars = bar;
    s.lines = {w.lead, w.second, w.runs, w.chords, w.bass};
    w.key(0, bar, d.tonic, d.mode);
    return s;
}

const std::vector<DemoSpec>& specs() {
    static const std::vector<DemoSpec> v = {
        // British period drama: stately strings, piano in motion, D major
        {"Green hills", "Green hills: a British period drama (D major, 84 BPM)", 84, 4, 4, 2, "Major",
         "F#5:2 E5:1 D5:1 | A4:3 B4:1 | D5:1.5 E5:0.5 F#5:1 G5:1 | F#5:4 | B4:2 A4:1 G4:1 | F#4:2 A4:2 | G4:1 F#4:1 E4:1 D4:1 | E4:4",
         "D | D/F# | G | Bm | G | D/A | Em7 | A",
         "D5:2 C#5:1 B4:1 | B4:3 D5:1 | A4:2 F#4:1 A4:1 | E5:4 | F#5:2 E5:1 D5:1 | D5:2 B4:2 | G4:1 B4:1 E5:1 D5:1 | C#5:4",
         "Bm | G | D | A | Bm | G | Em | A7",
         "F#5:4 | E5:4 | D5:4 | E5:4", "D | D/F# | G | A",
         {{"Opening", "Candlelight", 0, 'M', 0, 54, 4, 0, false, false, false, true, 4},
          {"Theme", "String ballad", 0, 'A', 0, 66, 4, 0, false, false, false, true, 0},
          {"Reflection", "Yearning", 1, 'B', 0, 72, 2, 0, false, true, false, true, 0},
          {"Theme 2", "Cinematic ballad", 0, 'A', 12, 84, 4, 1, true, false, false, true, 0},
          {"Climax", "Lush strings", 0, 'B', 12, 96, 2, 1, true, true, false, true, 0},
          {"Close", "Farewell", 0, 'A', 0, 56, 1, 0, false, false, false, true, 8}}},
        // a hope theme: piano notes alone, then the orchestra builds (C, vi IV I V)
        {"First light", "First light: a heroic build, from one piano to the full orchestra (A minor / C, 80 BPM)", 80, 4, 4, 9, "Minor",
         "A4:3 C5:1 | C5:2 B4:1 A4:1 | G4:3 E4:1 | D4:4 | A4:3 C5:1 | E5:2 D5:1 C5:1 | C5:2 B4:2 | B4:4",
         "Am | F | C | G | Am | F | C | G",
         "E5:4 | F5:2 E5:2 | E5:2 G5:2 | D5:4 | C5:4 | A4:2 C5:2 | E5:4 | D5:4",
         "Am | F | C | G | Am | F | C/E | G",
         "E4:4 | A4:4 | G4:2 E4:2 | D4:4", "Am | F | C | G",
         {{"Alone", "Stillness", 0, 'M', 0, 46, 1, 0, false, false, false, true, 8},
          {"Gathering", "Pulse build", 2, 'A', 0, 66, 2, 0, false, false, false, true, 0},
          {"Rising", "Rising strings", 1, 'B', 0, 80, 4, 1, false, true, false, true, 0},
          {"Ascent", "Epic choir", 0, 'A', 12, 104, 4, 1, true, false, false, true, 0},
          {"Summit", "Victory", 0, 'B', 12, 112, 4, 1, true, true, false, true, 0},
          {"After", "Floating", 0, 'M', 0, 50, 1, 0, false, false, false, true, 4}}},
        // space and time: a ticking arpeggio, long notes above, the organ-like strings swelling (A minor)
        {"Distant orbit", "Distant orbit: space and time, a ticking arpeggio and long notes (A minor, 96 BPM)", 96, 4, 4, 9, "Minor",
         "E5:4 | E5:2 D5:2 | C5:4 | C5:4 | E5:4 | G5:4 | D5:4 | D5:4",
         "Am | Am | F | F | C | C | G | G",
         "A5:4 | G5:4 | F5:4 | E5:4 | A5:4 | B5:4 | C6:4 | B5:4",
         "Am | Em/G | F | C/E | Am | G | F | E",
         "r:4 | r:4 | r:4 | r:4", "Am | Am | F | F",
         {{"Ticking", "Stillness", 0, 'M', 0, 48, 1, 0, false, false, true, false, 8},
          {"Approach", "Arpeggio bed", 1, 'A', 0, 62, 1, 0, false, false, true, true, 0},
          {"Horizon", "Breathing chords", 2, 'B', 0, 76, 1, 0, false, false, true, true, 0},
          {"Gravity", "Big tune", 0, 'A', 0, 100, 2, 1, true, false, true, true, 0},
          {"Fold", "Interlocking", 0, 'B', 0, 92, 2, 1, true, false, true, true, 0},
          {"Home", "Floating", 0, 'M', 0, 46, 1, 0, false, false, true, false, 4}}},
        // a city hero: driving strings, a big brass tune, D major and its minor shadow
        {"Skyline rush", "Skyline rush: superhero action over the city (D major, 140 BPM)", 140, 4, 4, 2, "Major",
         "D5:1.5 A4:0.5 D5:1 E5:1 | F#5:2 E5:1 D5:1 | B4:1.5 D5:0.5 G5:2 | A5:3 r:1 | D5:1.5 A4:0.5 D5:1 E5:1 | F#5:2 A5:1 F#5:1 | G5:2 E5:1 C#5:1 | D5:4",
         "D | Bm | G | A | D | F#m | A7 | D",
         "B4:0.5 C#5:0.5 D5:0.5 F#5:0.5 E5:1 D5:1 | B4:4 | G4:0.5 B4:0.5 E5:0.5 G5:0.5 F#5:1 E5:1 | A#4:4",
         "Bm | G | Em | F#",
         "B4:0.5 C#5:0.5 D5:0.5 F#5:0.5 E5:1 D5:1 | B4:4", "Bm | G",
         {{"Night", "Countdown", 1, 'M', 0, 70, 2, 0, false, false, false, true, 4},
          {"Run", "Pursuit", 0, 'A', 0, 92, 4, 2, false, true, false, true, 0},
          {"City", "Flying", 0, 'A', 12, 98, 4, 1, true, false, false, true, 0},
          {"Rooftops", "Chase", 0, 'A', 0, 96, 8, 2, false, true, false, true, 0},
          {"Fight", "Battle", 0, 'B', 0, 104, 8, 2, false, true, false, true, 8},
          {"Run 2", "Pursuit", 1, 'A', 0, 100, 4, 2, true, true, false, true, 0},
          {"Hero", "Victory lap", 0, 'A', 12, 112, 4, 2, true, true, false, true, 0},
          {"Last hits", "Braams and hits", 0, 'A', 0, 118, 1, 0, false, false, false, true, 2}}},
        // romance for piano and strings (E flat major, 72 BPM)
        {"Romance", "Romance: piano and strings, classical (E flat major, 72 BPM)", 72, 4, 4, 3, "Major",
         "G5:2 F5:1 Eb5:1 | Eb5:3 G4:1 | C5:2 Bb4:1 Ab4:1 | F4:4 | G4:1 Bb4:1 Eb5:1 G5:1 | F5:2 Eb5:1 C5:1 | Ab4:1 C5:1 F5:1 Eb5:1 | D5:4",
         "Eb | Cm | Ab | Bb | Eb/G | Ab | Fm7 | Bb7",
         "Eb5:2 D5:1 C5:1 | D5:2 Bb4:2 | C5:1.5 Eb5:0.5 Ab5:2 | F5:4 | G5:2 F5:1 Eb5:1 | Ab5:2 F5:1 C5:1 | D5:2 F5:1 Ab5:1 | G5:4",
         "Cm | Gm | Ab | Bb | Cm | Fm | Bb7 | Eb",
         "G5:4 | F5:4 | Eb5:4 | Eb5:4", "Eb | Bb/D | Cm | Ab",
         {{"Prelude", "Candlelight", 0, 'M', 0, 50, 1, 0, false, false, false, true, 4},
          {"Song", "Nocturne", 0, 'A', 0, 62, 2, 0, false, false, false, true, 0},
          {"Song 2", "Love theme", 0, 'A', 0, 72, 2, 0, true, false, false, true, 0},
          {"Storm", "Romantic", 1, 'B', 0, 84, 4, 1, false, true, false, true, 0},
          {"Song 3", "Lush strings", 0, 'A', 12, 92, 2, 1, true, false, false, true, 0},
          {"Postlude", "Farewell", 0, 'M', 0, 48, 1, 0, false, false, false, true, 4}}},
        // a serenade in the style of Mozart (G major, allegro)
        {"Serenata in G", "Serenata in G: a classical serenade (G major, 132 BPM)", 132, 4, 4, 7, "Major",
         "B4:1 D5:1 G5:1 B5:1 | A5:1 F#5:0.5 G5:0.5 A5:2 | G5:0.5 F#5:0.5 E5:0.5 D5:0.5 C5:1 B4:1 | C5:1 E5:1 D5:1 F#4:1 | G4:1 B4:1 D5:1 G5:1 | F#5:1 A5:1 G5:1 E5:1 | E5:0.5 D5:0.5 C#5:0.5 D5:0.5 E5:1 G5:1 | F#5:2 D5:2",
         "G | D7 | G | C D | G | D/F# Em | A7 | D",
         "E5:1 G5:1 B5:1 G5:1 | F#5:1 D#5:1 B4:2 | E5:0.5 F#5:0.5 G5:0.5 E5:0.5 B4:2 | C#5:1 E5:1 A5:1 G5:1 | F#5:1 A5:1 D5:1 F#5:1 | G5:1 B5:1 G5:1 D5:1 | C#5:0.5 D5:0.5 E5:0.5 F#5:0.5 G5:1 E5:1 | D5:4",
         "Em | B7 | Em | A7 | D | G | A7 | D",
         "G5:2 D5:2 | B4:2 G4:2 | D5:4 | G4:4", "G | G | D7 | G",
         {{"Allegro", "Classical tutti", 0, 'A', 0, 86, 4, 2, false, false, false, true, 0},
          {"Second theme", "Alberti accompaniment", 0, 'B', 0, 74, 4, 2, false, true, false, true, 0},
          {"Allegro 2", "Symphony allegro", 0, 'A', 0, 92, 4, 2, true, false, false, true, 0},
          {"Minore", "String serenade", 0, 'B', 0, 70, 2, 0, false, false, false, true, 0},
          {"Development", "Concerto grosso", 1, 'B', 0, 84, 4, 2, false, true, false, true, 0},
          {"Recapitulation", "Classical tutti", 0, 'A', 0, 94, 4, 2, true, false, false, true, 0},
          {"Finale", "Grand finale", 0, 'A', 12, 104, 4, 1, true, false, false, true, 0},
          {"Cadence", "Fanfare", 0, 'M', 0, 108, 2, 0, false, false, false, true, 4}}},
        // the old West: open fifths, a big horn tune, galloping strings (D major)
        {"Dust and glory", "Dust and glory: an old western (D major, 112 BPM)", 112, 4, 4, 2, "Major",
         "A4:1.5 D5:0.5 D5:2 | B4:1 D5:1 G5:2 | F#5:1.5 E5:0.5 D5:1 A4:1 | E5:4 | A4:1.5 D5:0.5 F#5:2 | G5:1 F#5:1 E5:1 D5:1 | E5:1.5 F#5:0.5 E5:1 C#5:1 | D5:4",
         "D | G | D | A | D | G | A | D",
         "F#4:0.5 B4:0.5 F#4:0.5 B4:0.5 D5:1 C#5:1 | B4:2 G4:2 | F#4:0.5 B4:0.5 D5:0.5 F#5:0.5 E5:1 D5:1 | C#5:4",
         "Bm | G | Bm | F#",
         "A4:4 | D5:4 | A4:4 | D4:4", "D | D | A | D",
         {{"Horizon", "Low drone", 0, 'M', 0, 52, 1, 0, false, false, false, true, 4},
          {"Ride", "Western", 0, 'A', 0, 84, 8, 2, false, false, false, true, 0},
          {"Canyon", "Quest", 0, 'B', 0, 88, 8, 2, false, true, false, true, 8},
          {"Saloon", "Village dance", 0, 'B', 0, 80, 4, 2, false, false, false, true, 8},
          {"Ride 2", "Western", 0, 'A', 0, 92, 8, 2, true, true, false, true, 0},
          {"Stampede", "Chase", 1, 'B', 0, 100, 8, 2, false, true, false, true, 8},
          {"Big sky", "Kingdom", 0, 'A', 12, 104, 4, 1, true, false, false, true, 0},
          {"Sundown", "Hymn", 0, 'M', 0, 60, 1, 0, false, false, false, true, 4}}},
        // classic noir: a smoky minor tune over 7th chords, swing (C minor, 84 BPM)
        {"Midnight on Fifth", "Midnight on Fifth: classic film noir (C minor, swing, 84 BPM)", 84, 4, 4, 0, "Dorian",
         "G4:1.5 Bb4:0.5 C5:1 Eb5:1 | D5:3 r:1 | C5:1.5 Ab4:0.5 F4:1 D4:1 | B3:4 | G4:1.5 Bb4:0.5 C5:1 G5:1 | Eb5:2 C5:2 | F5:1 Eb5:1 D5:1 Ab4:1 | G4:4",
         "Cm7 | Fm6 | Dm7b5 | G7 | Cm7 | Abmaj7 | Dm7b5 | G7",
         "Eb5:1 D5:1 C5:1 Bb4:1 | Ab4:3 C5:1 | Bb4:1 Ab4:1 G4:1 F4:1 | G4:4",
         "Abmaj7 | Fm7 | Bb7 | Ebmaj7",
         "C4:2 G3:2 | Ab3:2 G3:2", "Cm7 | Abmaj7",
         {{"Rain", "Noir", 0, 'M', 0, 54, 2, 2, false, false, false, true, 4},
          {"Smoke", "Noir", 0, 'A', 0, 66, 2, 2, false, false, false, true, 0},
          {"Dame", "Cool strings", 0, 'B', 0, 70, 2, 2, true, false, false, true, 8},
          {"Smoke 2", "Noir", 0, 'A', 0, 72, 2, 2, true, false, false, true, 0},
          {"Dame 2", "Cool strings", 0, 'B', 12, 78, 2, 2, true, true, false, true, 8},
          {"Chase", "Big band swing", 0, 'A', 12, 92, 4, 2, false, true, false, true, 0},
          {"Fade", "Noir", 0, 'A', 0, 52, 1, 0, false, false, false, true, 4}}},
        // in the style of Beethoven: a stormy C minor motif, a lyrical E flat answer, a fighting finish
        {"Fate in C", "Fate in C: a stormy classical symphony (C minor, 116 BPM)", 116, 4, 4, 0, "Harmonic minor",
         "C5:0.5 C5:0.5 Eb5:0.5 G5:0.5 C6:2 | B5:1 G5:1 F5:1 D5:1 | Eb5:0.5 Eb5:0.5 G5:0.5 C6:0.5 Eb6:2 | D6:1 C6:1 Ab5:2 | G5:1 Eb5:1 C5:1 Eb5:1 | D5:1 F5:1 B4:1 D5:1 | C5:1 Eb5:1 Ab5:1 C6:1 | B5:4",
         "Cm | G7 | Cm | Ddim | Cm/G | G7 | Ab | G",
         "G5:2 F5:1 Eb5:1 | D5:2 F5:2 | Eb5:1 D5:1 C5:1 G5:1 | Ab5:4 | G5:1.5 F5:0.5 Eb5:1 G5:1 | F5:2 D5:1 Bb4:1 | Eb5:4 | G4:2 Bb4:2",
         "Eb | Bb | Cm | Ab | Eb/Bb | Bb7 | Eb | Eb",
         "C5:0.5 C5:0.5 Eb5:0.5 G5:0.5 C6:2 | B5:4", "Cm | G7",
         {{"Motto", "Fanfare", 0, 'M', 0, 108, 1, 0, false, false, false, true, 4},
          {"Exposition", "Classical tutti", 0, 'A', 0, 96, 4, 1, false, true, false, true, 0},
          {"Second subject", "Hope theme", 0, 'B', 0, 70, 2, 0, true, false, false, true, 0},
          {"Development", "Storm", 2, 'A', -12, 90, 8, 1, false, true, false, true, 0},
          {"Recapitulation", "Grand finale", 0, 'A', 0, 112, 4, 1, true, false, false, true, 0},
          {"Second subject 2", "Lush strings", 0, 'B', 12, 100, 2, 1, true, true, false, true, 0},
          {"Coda", "Braams and hits", 0, 'M', 0, 120, 1, 0, false, false, false, true, 4}}},
        // my own: a Celtic voyage (D Mixolydian and major, 100 BPM)
        {"Celtic voyage", "Celtic voyage: a sea journey with fiddles and pipes (D major, 100 BPM)", 100, 4, 4, 2, "Mixolydian",
         "D5:1 E5:1 F#5:1 A5:1 | G5:2 E5:1 C5:1 | D5:1 B4:1 G4:1 B4:1 | A4:4 | D5:1 E5:1 F#5:1 A5:1 | B5:1 A5:1 G5:1 E5:1 | F#5:1 D5:1 B4:1 D5:1 | E5:4",
         "D | C | G | D | D | Em | Bm | A",
         "F#5:2 E5:1 D5:1 | B4:2 D5:2 | A4:1 B4:1 D5:1 E5:1 | C#5:4 | F#5:1 A5:1 F#5:1 E5:1 | D5:2 B4:2 | C#5:1 D5:1 E5:1 C#5:1 | D5:4",
         "Bm | G | D | A | Bm | G | A | D",
         "A4:4 | D5:4", "D | D",
         {{"Harbour", "Celtic air", 0, 'M', 0, 54, 1, 0, false, false, false, true, 4},
          {"Setting sail", "Celtic air", 0, 'A', 0, 70, 2, 0, false, false, false, true, 0},
          {"Open sea", "Village dance", 0, 'A', 0, 86, 8, 2, true, true, false, true, 0},
          {"Storm", "Storm", 1, 'B', 0, 92, 8, 1, false, true, false, true, 0},
          {"Landfall", "Fiddles in harmony", 0, 'B', 12, 100, 4, 1, true, false, false, true, 0},
          {"Home", "Hymn", 0, 'A', 0, 70, 1, 0, false, false, false, true, 8}}},
        // 1.2: a moonlit misterioso in the manner of a fantasy film score (an original tune): its lead moves
        // from violins and glockenspiel to flute, clarinet and finally horns, with a flourish in each section
        {"Moonlit flight", "Moonlit flight: a fantasy misterioso, rhythm + lead + flourish in each section (D minor, 3/4, 108 BPM)", 108, 3, 4, 2, "Minor",
         "D5:0.5 E5:0.5 F5:1 A5:1 | G#5:1.5 A5:0.5 E5:1 | F5:1 D5:1 C5:1 | D5:3 | Bb5:1.5 A5:0.5 G5:1 | F5:1 G5:0.5 A5:0.5 E5:1 | C#5:2 E5:1 | D5:3",
         "Dm | E | Bb | Dm | Gm | F | A7 | Dm",
         "F5:2 Bb5:1 | A5:1.5 G5:0.5 F5:1 | Gb5:2 Db6:1 | C6:1.5 Bb5:0.5 Ab5:1 | F5:2 D5:1 | E5:1 F5:1 G5:1 | A5:3 | A5:2 r:1",
         "Bb | F/A | Gb | Ab | Bb | C | A | A7",
         "D6:1.5 C#6:0.5 A5:1 | Bb5:3 | G5:1.5 A5:0.5 Bb5:1 | A5:3", "Dm | Gm | Gm | A",
         {{"Night", "Harp arpeggios", 0, 'M', 0, 50, 1, 0, false, false, false, true, 4},
          {"First flight", "Gentle pulse", 0, 'A', 0, 62, 2, 0, false, false, false, true, 0},
          {"Over the roofs", "Pizzicato walk", 1, 'B', 0, 74, 3, 1, false, false, false, true, 0},
          {"Moonrise", "Low strings ostinato", 0, 'A', 0, 100, 3, 1, false, false, false, true, 0},
          {"Home", "Shimmer", 0, 'M', 0, 48, 1, 0, false, false, false, true, 4}}},
    };
    return v;
}

Doc docFromSpec(const DemoSpec& d) {
    Doc doc;
    doc.song = songFrom(d);
    analyse(doc.song);
    setDefaultOutputs(doc);
    auto ideaNamed = [] (const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return 0; };
    const auto lens = [&] (const Sec& sc) { const auto t = tune(sc.theme == 'A' ? d.themeA : sc.theme == 'B' ? d.themeB : d.motif); return sc.bars > 0 ? sc.bars : (int) t.size(); };
    int bar = 0;
    for (auto& sc : d.secs) {
        Section sec; sec.name = sc.name; sec.startBar = bar; sec.endBar = bar + lens(sc); sec.idea = ideaNamed(sc.idea); sec.build = sc.build;
        doc.plan.sections.push_back(sec); bar = sec.endBar;
    }
    doc.plan.live.name = "LIVE"; doc.plan.live.idea = 0;
    doc.expr.fit(doc.song.length());
    return doc;
}

template <size_t N> Doc docFor(Song song, const Part (&parts)[N]) {
    Doc d;
    d.song = std::move(song);
    analyse(d.song);
    setDefaultOutputs(d);
    auto ideaNamed = [] (const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return 0; };
    int bar = 0;
    for (const auto& pt : parts) {
        Section sec; sec.name = pt.name; sec.startBar = bar; sec.endBar = bar + pt.bars; sec.idea = ideaNamed(pt.idea); sec.build = pt.build;
        d.plan.sections.push_back(sec);
        bar += pt.bars;
    }
    d.plan.live.name = "LIVE"; d.plan.live.idea = 0;
    d.expr.fit(d.song.length());
    return d;
}
} // namespace

const std::vector<std::string>& demoNames() {
    static const std::vector<std::string> v = [] {
        std::vector<std::string> n = {"Fantasy in F (88 BPM, 3:30)", "Gothic carousel: a dark fairy-tale waltz (E minor, 3/4, 138 BPM, 2:00)", "Ignition: an action trailer (C minor, 112 BPM, 1:50)"};
        for (auto& d : specs()) n.push_back(d.label);
        return n;
    }();
    return v;
}
// 1.1: the demos show the new things: transitions between sections, endings, tempo changes,
// variations of their themes, countermelodies, reharmonized repeats, divisi strings
static int ideaNamed(const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; }
static int secNamed(const Doc& d, const char* n) { for (size_t i = 0; i < d.plan.sections.size(); ++i) if (d.plan.sections[i].name == n) return (int) i; return -1; }
static void use11(Doc& d, int which) {
    auto trans = [&] (const char* sec, Transition t, int bars = 1) { const int i = secNamed(d, sec); if (i > 0) { d.plan.sections[(size_t) i].transIn = (int) t; d.plan.sections[(size_t) i].transBars = bars; } };
    auto idea = [&] (const char* sec, const char* name) { const int i = secNamed(d, sec), k = ideaNamed(name); if (i >= 0 && k >= 0) d.plan.sections[(size_t) i].idea = k; };
    auto barsOf = [&] (const char* sec, int& a, int& z) { const int i = secNamed(d, sec); if (i < 0) return false; a = d.plan.sections[(size_t) i].startBar; z = d.plan.sections[(size_t) i].endBar; return true; };
    auto vary = [&] (const char* from, const char* into, Variation v) { int a, z; const int t = secNamed(d, into); if (t >= 0 && barsOf(from, a, z)) applyVariation(d, a, z, v, t); };
    auto tempoFrom = [&] (const char* sec, double bpm) { int a, z; if (barsOf(sec, a, z)) setTempoSpan(d.song, d.song.barStart(a), d.song.length(), bpm); };
    auto ramp = [&] (const char* sec, double bpm) { int a, z; if (barsOf(sec, a, z)) addTempoRamp(d.song, d.song.barStart(std::max(a, z - 2)), d.song.barStart(z), bpm); };
    auto richer = [&] (const char* sec) { int a, z; if (barsOf(sec, a, z)) { auto o = reharmonize(d.song, a, z, Mood::Richer, 1); if (!o.empty()) applyReharm(d.song, o[0], false); } };
    switch (which) {
        case 1:   // Gothic carousel
            idea("Clockwork", "Haunted carousel");
            trans("Shadow", Transition::Swell, 2); trans("Grand waltz", Transition::SilenceHit);
            ramp("Shadow", 120); d.plan.ending = (int) Ending::Stinger; break;
        case 2:   // Ignition
            idea("Pulse", "Taiko ostinato");
            trans("Theme", Transition::Riser, 2); trans("Action", Transition::DrumFill); trans("Final", Transition::SilenceHit);
            d.plan.ending = (int) Ending::BigHit; break;
        case 3:   // Albion
            vary("Theme", "Close", Variation::Tender);
            trans("Climax", Transition::Swell, 2); ramp("Climax", 78);
            d.plan.divisi[V1] = d.plan.divisi[V2] = 2; d.plan.ending = (int) Ending::Fade; break;
        case 4:   // First light
            tempoFrom("Rising", 84); addTempoRamp(d.song, d.song.barStart(8), d.song.barStart(16), 84);
            vary("Rising", "Summit", Variation::Heroic);
            trans("Ascent", Transition::Riser, 2); trans("Summit", Transition::SilenceHit);
            d.plan.ending = (int) Ending::Fade; break;
        case 5:   // Distant orbit
            trans("Gravity", Transition::Swell, 2); trans("Fold", Transition::Riser);
            ramp("Fold", 88); d.plan.ending = (int) Ending::Fade; break;
        case 6:   // Skyline rush
            trans("Run", Transition::Pickup); trans("Fight", Transition::DrumFill); trans("Hero", Transition::SilenceHit);
            d.plan.ending = (int) Ending::BigHit; break;
        case 7:   // Romance
            idea("Song 2", "Tune and countermelody"); richer("Song 2");
            vary("Song", "Song 3", Variation::Ornamented);
            trans("Storm", Transition::Swell); ramp("Song 3", 66);
            d.plan.divisi[V1] = d.plan.divisi[V2] = d.plan.divisi[Va] = 2; d.plan.ending = (int) Ending::Rit; break;
        case 8:   // Serenata in G
            idea("Second theme", "Woodwind dialogue");
            trans("Recapitulation", Transition::Pickup); trans("Minore", Transition::Swell); ramp("Development", 126);
            d.plan.ending = (int) Ending::BigHit; break;
        case 9:   // Dust and glory
            idea("Big sky", "Horn call");
            trans("Stampede", Transition::DrumFill); trans("Big sky", Transition::Swell, 2);
            d.plan.ending = (int) Ending::Rit; break;
        case 10:  // Midnight on Fifth
            trans("Chase", Transition::DrumFill); trans("Fade", Transition::SilenceHit); ramp("Chase", 80);
            d.plan.ending = (int) Ending::Echo; break;
        case 11:  // Fate in C
            vary("Exposition", "Recapitulation", Variation::Heroic);
            trans("Development", Transition::SilenceHit); trans("Recapitulation", Transition::Swell, 2);
            d.plan.ending = (int) Ending::Picardy; break;
        case 12:  // Celtic voyage
            idea("Landfall", "Lush strings");
            trans("Open sea", Transition::Pickup); trans("Storm", Transition::DrumFill);
            { const int h = secNamed(d, "Home"); if (h > 0) modulateInto(d, h, 2); }
            d.plan.ending = (int) Ending::Rit; break;
        default: break;
    }
    analyse(d.song);
}

// 1.15: the demos use the whole orchestra Batuta has now: the percussion section beyond the orchestra's own
// (tuned and untuned), percussion ideas on top in the big moments, leads and flourishes where they belong
static void use115(Doc& d, int which) {
    auto pk = [] (const char* n) { for (size_t k = 0; k < percCatalog().size(); ++k) if (std::string(percCatalog()[k].name) == n) return (int) k; return -1; };
    auto flourishNamed = [] (const char* n) { const auto& v = builtInFlourishes(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
    auto perc = [&] (const char* sec, const char* inst, Figure f, int level = -1, Rate r = Rate::Auto) {   // this percussion plays here
        const int i = secNamed(d, sec), k = pk(inst); if (i < 0 || k < 0) return;
        PercCell c; c.mode = 1; c.figure = f; c.rate = r; c.level = level; d.plan.sections[(size_t) i].percCells[k] = c;
    };
    auto percIdea = [&] (const char* sec, const char* idea) { const int i = secNamed(d, sec), k = ideaNamed(idea); if (i >= 0 && k >= 0) d.plan.sections[(size_t) i].perc = k; };
    auto lead = [&] (const char* sec, const char* idea) { const int i = secNamed(d, sec), k = ideaNamed(idea); if (i >= 0 && k >= 0 && d.plan.sections[(size_t) i].lead < 0) d.plan.sections[(size_t) i].lead = k; };
    auto fl = [&] (const char* sec, const char* name, int by = 0, int where = -1) { const int i = secNamed(d, sec), f = flourishNamed(name); if (i >= 0 && f >= 0 && d.plan.sections[(size_t) i].flourish < 0) { auto& x = d.plan.sections[(size_t) i]; x.flourish = f; x.flourishBy = by; x.flourishWhere = where; } };
    // the instruments a demo left silent, where they belong
    auto cell = [&] (const char* sec, int p, Role r, Figure f, Rate rt = Rate::Auto, int level = -1, int octave = 0) {
        const int i = secNamed(d, sec); if (i < 0) return;
        auto& c = d.plan.sections[(size_t) i].cells[(size_t) p]; c.role = r; c.figure = f; c.rate = rt; c.level = level; c.octave = octave;
        d.plan.partOn[(size_t) p] = true;
    };
    switch (which) {
        case 0: cell("Prologue", Pn1, Role::Harmony, Figure::ArpUp, Rate::Eighth, 1); cell("Farewell", Pn1, Role::Harmony, Figure::Broken, Rate::Eighth, 1);
                cell("Heroic 2", Sn, Role::Rhythm, Figure::March); cell("Triumph", Fr2, Role::Pad, Figure::Sustain, Rate::Auto, 3); cell("Heroic 2", Fr2, Role::Pad, Figure::Swell, Rate::Auto, 3); break;
        case 1: cell("Music box", Pn1, Role::Harmony, Figure::ArpUpDown, Rate::Eighth, 1, 1); cell("Waltz", Ob, Role::Counter, Figure::Line);
                cell("Grand waltz", Tp, Role::Harmony, Figure::Hits); cell("Grand waltz", Tm, Role::Rhythm, Figure::Hits); cell("Shadow", Sn, Role::Rhythm, Figure::Tremolo, Rate::Auto, 1); break;
        case 2: cell("Pulse", Pn1, Role::Rhythm, Figure::Ostinato, Rate::Eighth, 2, -1); cell("Rise", Pn1, Role::Rhythm, Figure::Pulse, Rate::Sixteenth, 2, -1);
                cell("Action", Sn, Role::Rhythm, Figure::Pulse, Rate::Sixteenth, 3); cell("Final", Sn, Role::Rhythm, Figure::Pulse, Rate::Sixteenth, 3); cell("Drone", Hp, Role::Colour, Figure::Sustain, Rate::Auto, 1); break;
        case 3: cell("Opening", Fr1, Role::Colour, Figure::Sustain, Rate::Auto, 1); cell("Climax", Fr2, Role::Pad, Figure::Swell, Rate::Auto, 2); break;
        case 4: cell("Alone", Pn1, Role::Harmony, Figure::ArpUp, Rate::Eighth, 1); cell("Gathering", Pn1, Role::Harmony, Figure::Pulse, Rate::Eighth, 1);
                cell("Summit", Sn, Role::Rhythm, Figure::March); break;
        case 5: cell("Ticking", Pn1, Role::Rhythm, Figure::Pulse, Rate::Eighth, 1, 1); cell("Horizon", Gl, Role::Colour, Figure::Sustain, Rate::Auto, 1); cell("Gravity", Fr2, Role::Pad, Figure::Swell, Rate::Auto, 2); break;
        case 6: cell("Run", Sn, Role::Rhythm, Figure::Pulse, Rate::Sixteenth, 2); cell("Hero", Fr2, Role::Pad, Figure::Sustain, Rate::Auto, 3); break;
        case 9: cell("Saloon", Pn1, Role::Harmony, Figure::March, Rate::Auto, 2); cell("Sundown", Hp, Role::Harmony, Figure::ArpUp, Rate::Eighth, 1); cell("Big sky", Fr2, Role::Pad, Figure::Swell, Rate::Auto, 2); break;
        case 11: cell("Recapitulation", Fr2, Role::Pad, Figure::Sustain, Rate::Auto, 3); break;
        case 12: cell("Harbour", Gl, Role::Colour, Figure::Sustain, Rate::Auto, 1); cell("Landfall", Fr2, Role::Pad, Figure::Swell, Rate::Auto, 2); break;
        default: break;
    }
    switch (which) {
        case 0:   // Fantasy in F
            perc("Prologue", "Mark tree", Figure::Swell, 1); perc("Prologue", "Crotales", Figure::Hits, 1);
            fl("Pastoral", "Woodwind runs"); perc("Pastoral", "Triangle", Figure::Hits, 1);
            perc("Pastoral 2", "Vibraphone", Figure::ArpUp, 1);
            perc("Darkening", "Tam-tam", Figure::Swell, 2); percIdea("Darkening", "Timpani pulse");
            percIdea("Heroic", "Epic toms and cymbals"); perc("Heroic", "Piatti (clash cymbals)", Figure::Hits, 3);
            percIdea("Heroic 2", "Big drums ostinato"); perc("Heroic 2", "Field drum", Figure::Pulse, 2, Rate::Sixteenth);
            perc("Triumph", "Tubular bells", Figure::Hits, 3); perc("Triumph", "Piatti (clash cymbals)", Figure::Hits, 3); fl("Triumph", "Brass rips");
            perc("Farewell", "Vibraphone", Figure::Sustain, 1);
            perc("Ending", "Wind chimes", Figure::Swell, 1); perc("Ending", "Suspended cymbal", Figure::Swell, 1);
            break;
        case 1:   // Gothic carousel
            perc("Music box", "Crotales", Figure::ArpUp, 1); perc("Waltz", "Triangle", Figure::Hits, 1);
            perc("Clockwork", "Temple blocks", Figure::Pulse, 2, Rate::Eighth); perc("Clockwork", "Xylophone", Figure::ArpUpDown, 2);
            perc("Shadow", "Tam-tam", Figure::Swell, 2); percIdea("Shadow", "Timpani rolls");
            perc("Grand waltz", "Piatti (clash cymbals)", Figure::Hits, 3); perc("Grand waltz", "Tubular bells", Figure::Hits, 3); fl("Grand waltz", "Rushing scales", 1, 2);
            perc("Coda", "Crotales", Figure::ArpDown, 1);
            break;
        case 2:   // Ignition
            perc("Pulse", "Anvil", Figure::Hits, 2);
            perc("Braams", "Tam-tam", Figure::Hits, 3);
            perc("Rise", "Sizzle cymbal", Figure::Swell, 2); perc("Rise", "Ratchet", Figure::Swell, 2);
            percIdea("Theme", "Epic toms and cymbals");
            perc("Action", "Field drum", Figure::Pulse, 3, Rate::Sixteenth); perc("Action", "Anvil", Figure::Hits, 3);
            percIdea("Final", "Taiko hits 3+3+2"); perc("Final", "Piatti (clash cymbals)", Figure::Hits, 4); fl("Final", "Brass rips");
            break;
        case 3:   // Albion
            fl("Theme", "Harp glissando", 0, 2);
            percIdea("Climax", "Soft timpani"); perc("Climax", "Suspended cymbal", Figure::Swell, 2); perc("Climax", "Tubular bells", Figure::Hits, 2);
            perc("Close", "Crotales", Figure::Hits, 1);
            break;
        case 4:   // First light
            percIdea("Gathering", "Timpani pulse");
            perc("Rising", "Suspended cymbal", Figure::Swell, 2);
            percIdea("Ascent", "Toms and timpani build");
            perc("Summit", "Piatti (clash cymbals)", Figure::Hits, 4); perc("Summit", "Tubular bells", Figure::Hits, 3); fl("Summit", "Brass rips");
            perc("After", "Wind chimes", Figure::Swell, 1);
            break;
        case 5:   // Distant orbit
            perc("Ticking", "Claves", Figure::Pulse, 1, Rate::Eighth);
            perc("Approach", "Marimba", Figure::ArpUpDown, 1); perc("Horizon", "Crotales", Figure::Hits, 1);
            percIdea("Gravity", "Soft timpani"); perc("Gravity", "Tam-tam", Figure::Swell, 2);
            perc("Fold", "Vibraphone", Figure::ArpUp, 2, Rate::Sixteenth);
            perc("Home", "Mark tree", Figure::Swell, 1);
            break;
        case 6:   // Skyline rush
            perc("Run", "Field drum", Figure::Pulse, 2, Rate::Sixteenth);
            percIdea("Fight", "Big drums ostinato"); perc("Fight", "Anvil", Figure::Hits, 3); perc("Fight", "Piatti (clash cymbals)", Figure::Hits, 3);
            perc("Run 2", "Field drum", Figure::Pulse, 2, Rate::Sixteenth);
            percIdea("Hero", "Epic toms and cymbals"); fl("Hero", "Brass rips");
            break;
        case 7:   // Romance
            fl("Song 2", "Harp glissando", 0, 2);
            percIdea("Storm", "Timpani rolls"); perc("Storm", "Suspended cymbal", Figure::Swell, 2);
            perc("Song 3", "Vibraphone", Figure::Sustain, 1);
            break;
        case 8:   // Serenata in G
            percIdea("Allegro", "Timpani on 1, 3"); percIdea("Recapitulation", "Timpani on 1, 3");
            fl("Development", "Woodwind runs");
            perc("Finale", "Triangle", Figure::Hits, 2); fl("Finale", "Rushing scales", 1, 4);
            break;
        case 9:   // Dust and glory
            perc("Ride", "Woodblocks", Figure::Pulse, 2, Rate::Eighth);   // the horses
            perc("Ride 2", "Temple blocks", Figure::Pulse, 2, Rate::Eighth);
            perc("Saloon", "Tambourine", Figure::Hits, 2); perc("Saloon", "Vibraslap", Figure::Hits, 2);
            perc("Stampede", "Field drum", Figure::Pulse, 3, Rate::Sixteenth); perc("Stampede", "Anvil", Figure::Hits, 3);
            perc("Big sky", "Tubular bells", Figure::Hits, 2); perc("Big sky", "Suspended cymbal", Figure::Swell, 2);
            perc("Sundown", "Triangle", Figure::Hits, 1);
            break;
        case 10:  // Midnight on Fifth
            perc("Smoke", "Vibraphone", Figure::Sustain, 1); perc("Smoke 2", "Vibraphone", Figure::Sustain, 1);
            perc("Dame", "Sizzle cymbal", Figure::Pulse, 1, Rate::Quarter);
            perc("Chase", "Woodblocks", Figure::Pulse, 2, Rate::Eighth);
            perc("Fade", "Vibraphone", Figure::Sustain, 1);
            break;
        case 11:  // Fate in C
            percIdea("Development", "Timpani rolls");
            perc("Recapitulation", "Piatti (clash cymbals)", Figure::Hits, 3); perc("Recapitulation", "Tam-tam", Figure::Hits, 2);
            percIdea("Coda", "Epic hits");
            break;
        case 12:  // Celtic voyage
            perc("Setting sail", "Tambourine", Figure::Hits, 1);
            perc("Open sea", "Tambourine", Figure::Pulse, 2, Rate::Eighth); fl("Open sea", "Woodwind runs");
            percIdea("Storm", "Timpani rolls"); perc("Storm", "Tam-tam", Figure::Swell, 2); fl("Storm", "Rushing scales", 1, 3);
            perc("Landfall", "Tubular bells", Figure::Hits, 2);
            perc("Home", "Triangle", Figure::Hits, 1);
            break;
        case 13:  // Moonlit flight
            perc("Night", "Mark tree", Figure::Swell, 1); perc("Moonrise", "Crotales", Figure::Hits, 2); perc("Moonrise", "Suspended cymbal", Figure::Swell, 2);
            break;
        default: break;
    }
}

// 1.2: Moonlit flight: a rhythm idea, a lead idea and a flourish in each section
static void moonlit(Doc& d) {
    auto flourishNamed = [] (const char* n) { const auto& v = builtInFlourishes(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
    auto set = [&] (const char* sec, const char* lead, const char* fl, int by, int where) {
        const int i = secNamed(d, sec); if (i < 0) return;
        auto& s = d.plan.sections[(size_t) i];
        if (lead) s.lead = ideaNamed(lead);
        if (fl) { s.flourish = flourishNamed(fl); s.flourishBy = by; s.flourishWhere = where; }
    };
    set("Night", "Violins with glockenspiel", nullptr, 0, -1);
    set("First flight", "Flute and violins", "Sparkle", 0, -1);
    set("Over the roofs", "Clarinet lead", "Woodwind runs", 0, -1);
    set("Moonrise", "Horns lead", "Rushing scales", 1, 3);
    set("Home", "Clarinet lead", "Harp glissando", 0, 2);
    { const int i = secNamed(d, "Moonrise"); if (i > 0) { d.plan.sections[(size_t) i].transIn = (int) Transition::Swell; d.plan.sections[(size_t) i].transBars = 2; } }
    d.plan.ending = (int) Ending::Fade;
    d.plan.partOn[(size_t) Pn1] = d.plan.partOn[(size_t) Pn2] = d.plan.partOn[(size_t) Fr2] = false;   // no pianos or choir: celesta, glockenspiel, harp
    auto& L = d.song.lines; L.erase(std::remove_if(L.begin(), L.end(), [] (const Line& l) { return l.notes.empty(); }), L.end());   // the flourish writes the runs
}

// 1.2: the demos keep their expression, drawn: the rhythm curve the arc they always had (it grows through the song
// and relaxes at the end), the melody curve a step above it, breathing with each section; the flourish follows the
// melody. A section that builds rises through its bars on the rhythm curve, the tune staying where it is.
static void demoExpression(Doc& d) {
    auto& ex = d.expr;
    ex.master.clear(); ex.melody.clear(); ex.flourish.clear();
    const size_t n = (size_t) std::max(2, (int) std::ceil(d.song.length() * ex.pointsPerBeat) + 1);
    ex.master.resize(n); ex.melody.resize(n);
    for (size_t i = 0; i < n; ++i) {
        const float x = (float) i / (float) (n - 1);
        ex.master[i] = std::clamp(0.45f + 0.30f * std::sin(x * 2.6f) * x + 0.03f * std::sin(x * 9.0f), 0.1f, 0.95f);
    }
    for (const auto& sec : d.plan.sections) {   // a section that builds: the rhythm rises through it
        if (sec.build <= 0) continue;
        const size_t a = (size_t) std::lround(d.song.barStart(sec.startBar) * ex.pointsPerBeat), z = std::min(n, (size_t) std::lround(d.song.barStart(sec.endBar) * ex.pointsPerBeat));
        for (size_t i = a; i < z; ++i) { const float t = (float) (i - a) / (float) std::max<size_t>(1, z - a); ex.master[i] = std::clamp(ex.master[i] - 0.12f * sec.build + 0.28f * sec.build * t, 0.08f, 0.97f); }
    }
    for (size_t i = 0; i < n; ++i) {
        const double b = (double) i / ex.pointsPerBeat;
        float sw = 0;   // the tune breathes with its section: up toward the middle, back at the end
        for (const auto& sec : d.plan.sections) {
            const double a = d.song.barStart(sec.startBar), z = d.song.barStart(sec.endBar);
            if (b >= a && b < z) { const double t = (b - a) / std::max(1.0, z - a); sw = (float) (0.06 * std::sin(t * 3.14159)); break; }
        }
        ex.melody[i] = std::clamp(ex.master[0] + 0.12f + 0.5f * (ex.master[i] - ex.master[0]) + sw, 0.15f, 0.98f);
    }
    ex.fit(d.song.length());
}
Doc demoDoc(int which) {
    Doc d;
    if (which == 1) d = docFor(gothicSong(), kGothic);
    else if (which == 2) d = docFor(trailerSong(), kTrailer);
    else if (which >= 3 && which - 3 < (int) specs().size()) d = docFromSpec(specs()[(size_t) (which - 3)]);
    else { d = defaultDoc(); use115(d, 0); demoExpression(d); return d; }
    use11(d, which);
    if (which >= 3 && std::string(specs()[(size_t) (which - 3)].title) == "Moonlit flight") moonlit(d);
    use115(d, which);
    demoExpression(d);
    if (which >= 3 && std::string(specs()[(size_t) (which - 3)].title) == "Moonlit flight") {   // Moonrise: the rhythm builds from p to ff under the horns' tune
        for (const auto& sec : d.plan.sections) if (sec.name == "Moonrise") {
            const size_t a = (size_t) std::lround(d.song.barStart(sec.startBar) * d.expr.pointsPerBeat), z = std::min(d.expr.master.size(), (size_t) std::lround(d.song.barStart(sec.endBar) * d.expr.pointsPerBeat));
            for (size_t i = a; i < z; ++i) d.expr.master[i] = 0.25f + 0.65f * (float) (i - a) / (float) std::max<size_t>(1, z - a);
        }
    }
    return d;
}
} // namespace bt
