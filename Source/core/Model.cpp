#include "Model.h"
#include "Music.h"
#include <algorithm>
#include <atomic>
#include <cmath>

namespace bt {

const PartDef& part(int p) {
    static const PartDef d[kParts] = {
        {"flute", "Flute", 0xff9BEA6E, 60, 96, 62, 93, Family::Woodwind, 815, 395, 'L', false},
        {"oboe", "Oboe", 0xff3FD59B, 58, 91, 60, 86, Family::Woodwind, 905, 378, 'R', false},
        {"clarinet", "Clarinet", 0xff8EE8D2, 50, 91, 52, 86, Family::Woodwind, 1020, 410, 'R', false},
        {"bassoon", "Bassoon", 0xff63B85A, 34, 75, 36, 70, Family::Woodwind, 1160, 440, 'R', false},
        {"horn", "Horn", 0xffFFD45E, 34, 77, 41, 72, Family::Brass, 990, 215, 'L', false},
        {"trumpet", "Trumpet", 0xffFFF09A, 54, 84, 58, 81, Family::Brass, 1130, 228, 'R', false},
        {"trombone", "Trombone", 0xffF29E38, 40, 72, 43, 70, Family::Brass, 1290, 238, 'U', false},
        {"tuba", "Tuba", 0xffB8702A, 26, 65, 29, 58, Family::Brass, 1452, 262, 'L', false},
        {"timpani", "Timpani", 0xff6E8BF5, 38, 57, 40, 57, Family::Percussion, 388, 268, 'R', false},
        {"glock", "Glockenspiel", 0xffEBD1FF, 79, 108, 79, 105, Family::Keys, 505, 168, 'R', false},
        {"harp", "Harp", 0xffB69CFF, 24, 103, 31, 96, Family::Keys, 735, 215, 'R', true},
        {"violin1", "Violin I", 0xffFF6B5E, 55, 100, 55, 93, Family::Strings, 232, 640, 'R', false},
        {"violin2", "Violin II", 0xffFFCDB8, 55, 100, 55, 93, Family::Strings, 120, 545, 'R', false},
        {"viola", "Viola", 0xffFFBE5C, 48, 88, 48, 81, Family::Strings, 565, 478, 'R', false},
        {"cello", "Cello", 0xffEC5A92, 36, 81, 36, 74, Family::Strings, 1062, 640, 'L', false},
        {"contrabass", "Contrabass", 0xffB45BC8, 28, 67, 28, 60, Family::Strings, 1432, 652, 'L', false},
        {"piano1", "Piano 1", 0xffE9E2CF, 21, 108, 36, 96, Family::Keys, 700, 200, 'U', true, Hp},
        {"piano2", "Piano 2", 0xffBFB49A, 21, 108, 28, 100, Family::Keys, 765, 238, 'R', true, -1},
        {"bassdrum", "Bass drum", 0xff5868C8, 0, 127, 0, 127, Family::Drums, 150, 235, 'R', false, Ti, {{36, 35, 36}}},
        {"snare", "Snare", 0xff9AA8F0, 0, 127, 0, 127, Family::Drums, 250, 330, 'R', false, Ti, {{38, 40, 37}}},
        {"cymbals", "Cymbals", 0xffDDE6FF, 0, 127, 0, 127, Family::Drums, 281, 182, 'R', false, Ti, {{49, 57, 51}}},
        {"toms", "Toms", 0xff7F6FE0, 0, 127, 0, 127, Family::Drums, 470, 212, 'R', false, Ti, {{45, 47, 50}}},
        {"free1", "Free 1", 0xff7DE3C3, 0, 127, 0, 127, Family::Keys, 237, 353, 'R', true, -1},
        {"free2", "Free 2", 0xffFF9FD2, 0, 127, 0, 127, Family::Keys, 600, 122, 'U', true, -1},
        // 1.69.4: the bass woodwinds, as the others (their ranges as the percussion section had them)
        // (not in the hall photos: no spot of their own there, so a click near the clarinet or the bassoon stays theirs)
        {"bassclarinet", "Bass clarinet", 0xff5FC9A8, 34, 77, 38, 72, Family::Woodwind, -4000, -4000, 'R', false},
        {"contrabassoon", "Contrabassoon", 0xff4E9A48, 22, 53, 24, 50, Family::Woodwind, -4000, -4000, 'R', false},
        {"piccolo", "Piccolo", 0xffC8F59A, 74, 108, 76, 103, Family::Woodwind, -4000, -4000, 'R', false},
        // 1.82: more of the orchestra (off until you switch them on; each plays like its family's instrument when an idea doesn't name it)
        {"altoflute", "Alto flute", 0xffB5E89A, 55, 91, 57, 86, Family::Woodwind, -4000, -4000, 'R', false, Fl},
        {"bassflute", "Bass flute", 0xff86C772, 48, 84, 50, 79, Family::Woodwind, -4000, -4000, 'R', false, Fl},
        {"englishhorn", "English horn", 0xff52B98A, 52, 81, 53, 77, Family::Woodwind, -4000, -4000, 'R', false, Ob},
        {"ebclarinet", "E-flat clarinet", 0xffA6EBD9, 55, 94, 58, 89, Family::Woodwind, -4000, -4000, 'R', false, Cl},
        {"contrabassclarinet", "Contrabass clarinet", 0xff3E8C6E, 22, 58, 26, 55, Family::Woodwind, -4000, -4000, 'R', false, Bn},
        {"piccolotrumpet", "Piccolo trumpet", 0xffFFF6BF, 61, 91, 64, 86, Family::Brass, -4000, -4000, 'R', false, Tp},
        {"basstrombone", "Bass trombone", 0xffD7862A, 34, 67, 36, 65, Family::Brass, -4000, -4000, 'R', false, Tb},
        {"cimbasso", "Cimbasso", 0xff9A5A20, 26, 58, 28, 55, Family::Brass, -4000, -4000, 'R', false, Tu},
        {"euphonium", "Euphonium", 0xffE0A84A, 34, 70, 38, 67, Family::Brass, -4000, -4000, 'R', false, Tb},
        {"soloviolin", "Solo violin", 0xffFF8C80, 55, 100, 55, 93, Family::Strings, -4000, -4000, 'R', false, V1},
        {"soloviola", "Solo viola", 0xffFFCB7A, 48, 88, 48, 81, Family::Strings, -4000, -4000, 'R', false, Va},
        {"solocello", "Solo cello", 0xffF07AA6, 36, 81, 36, 74, Family::Strings, -4000, -4000, 'R', false, Vc},
        {"solobass", "Solo bass", 0xffC47AD4, 28, 67, 28, 60, Family::Strings, -4000, -4000, 'R', false, Cb},
        {"sopranos", "Sopranos", 0xff9EE6DC, 60, 81, 62, 79, Family::Woodwind, -4000, -4000, 'R', false, V1},
        {"altos", "Altos", 0xff6CCFC3, 53, 74, 55, 72, Family::Woodwind, -4000, -4000, 'R', false, V2},
        {"tenors", "Tenors", 0xff48B4A8, 48, 69, 50, 67, Family::Woodwind, -4000, -4000, 'R', false, Va},
        {"basses", "Basses", 0xff2F8F86, 40, 64, 41, 62, Family::Woodwind, -4000, -4000, 'R', false, Vc},
        {"celesta", "Celesta", 0xffE6D6FF, 60, 108, 64, 100, Family::Keys, -4000, -4000, 'R', true, Gl},
        {"organ", "Organ", 0xffCDB8F0, 24, 96, 36, 84, Family::Keys, -4000, -4000, 'R', true, Va},
        {"saxophone", "Saxophone", 0xff7FD7C0, 49, 81, 52, 78, Family::Woodwind, -4000, -4000, 'R', false, Cl},
        {"guitar", "Guitar", 0xffD0B48C, 40, 88, 45, 81, Family::Keys, -4000, -4000, 'R', true, Hp},
        {"electricbass", "Electric bass", 0xff9C7A55, 28, 60, 28, 55, Family::Keys, -4000, -4000, 'R', false, Cb},
        {"synthpad", "Synth pad", 0xffB0C4DE, 36, 96, 45, 84, Family::Keys, -4000, -4000, 'R', true, Va},
        {"synthbass", "Synth bass", 0xff7890B0, 24, 60, 28, 55, Family::Keys, -4000, -4000, 'R', false, Cb},
        {"harpsichord", "Harpsichord", 0xffC9B27A, 29, 89, 36, 84, Family::Keys, -4000, -4000, 'R', true, Hp}};   // 1.69.5: sounding pitch (written an octave lower)
    if (p == Fr1 || p == Fr2) {
        static thread_local PartDef f[2];
        const int slot = p - Fr1;
        f[slot] = freeChoices()[(size_t) freeSlot(slot)];
        f[slot].pinX = d[p].pinX; f[slot].pinY = d[p].pinY; f[slot].labelSide = d[p].labelSide; f[slot].colour = d[p].colour;
        f[slot].id = d[p].id;
        return f[slot];
    }
    const int q = std::clamp(p, 0, kParts - 1);
    {   // 1.69.14: the range you gave it in Backstage (Lowest, Highest) is the range Batuta writes for (a library's horns that go
        // higher keep their high notes; before, the engine folded them an octave down at Batuta's own limit)
        const int lo = partRangeLo(q), hi = partRangeHi(q);
        if (lo >= 0 || hi >= 0) {
            static thread_local PartDef o[kParts];
            o[q] = d[q];
            if (lo >= 0) o[q].low = lo;
            if (hi >= 0) o[q].high = hi;
            o[q].comfortLow = std::clamp(o[q].comfortLow, o[q].low, o[q].high); o[q].comfortHigh = std::clamp(o[q].comfortHigh, o[q].comfortLow, o[q].high);
            return o[q];
        }
    }
    return d[q];
}

namespace { std::array<std::atomic<int>, kParts> gRangeLo, gRangeHi; struct RangeInit { RangeInit() { for (auto& x : gRangeLo) x = -1; for (auto& x : gRangeHi) x = -1; } } gRangeInit; }
int partRangeLo(int p) { return p >= 0 && p < kParts ? gRangeLo[(size_t) p].load(std::memory_order_relaxed) : -1; }
int partRangeHi(int p) { return p >= 0 && p < kParts ? gRangeHi[(size_t) p].load(std::memory_order_relaxed) : -1; }
void setPartRanges(const Doc& d) {
    for (int p = 0; p < kParts; ++p) {
        int lo = -1, hi = -1;
        const int o = p == Fr1 || p == Fr2 || isDrum(p) ? -1 : outputOfPart(d, p);
        if (o >= 0) {
            const Output& x = outputAt(d, o);
            if (x.libOctaves() == 0) { lo = x.lowNote; hi = x.highNote; }   // an octave move: the library's keys, not its range
            if (lo >= 0 && hi >= 0 && hi - lo < 11) lo = hi = -1;
        }
        gRangeLo[(size_t) p].store(lo, std::memory_order_relaxed); gRangeHi[(size_t) p].store(hi, std::memory_order_relaxed);
    }
}

const std::vector<PartDef>& freeChoices() {
    static const std::vector<PartDef> c = {
        {"celesta", "Celesta", 0, 60, 108, 64, 100, Family::Keys, 0, 0, 'L', true, Gl},
        {"choir", "Choir", 0, 40, 81, 45, 76, Family::Woodwind, 0, 0, 'L', false, Va},
        {"organ", "Organ", 0, 24, 96, 36, 84, Family::Keys, 0, 0, 'L', true, Va},
        {"synthpad", "Synth pad", 0, 36, 96, 45, 84, Family::Keys, 0, 0, 'L', true, Va},
        {"guitar", "Guitar", 0, 40, 88, 45, 81, Family::Keys, 0, 0, 'L', true, Hp},
        {"ebass", "Electric bass", 0, 28, 60, 28, 55, Family::Keys, 0, 0, 'L', false, Cb},
        {"synthbass", "Synth bass", 0, 24, 60, 28, 55, Family::Keys, 0, 0, 'L', false, Cb},
        {"sax", "Saxophone", 0, 49, 81, 52, 78, Family::Woodwind, 0, 0, 'L', false, Cl},
        {"harpsichord", "Harpsichord", 0, 29, 89, 36, 84, Family::Keys, 0, 0, 'L', true, Hp},
        {"marimba", "Marimba", 0, 45, 96, 48, 91, Family::Keys, 0, 0, 'L', true, Hp},
        {"vibes", "Vibraphone", 0, 53, 89, 55, 86, Family::Keys, 0, 0, 'L', true, Gl},
        {"bells", "Tubular bells", 0, 60, 77, 60, 77, Family::Keys, 0, 0, 'L', false, Gl},
        {"soloviolin", "Solo violin", 0, 55, 100, 55, 93, Family::Strings, 0, 0, 'L', false, V1},
        {"solocello", "Solo cello", 0, 36, 81, 36, 74, Family::Strings, 0, 0, 'L', false, Vc}};
    return c;
}
static std::atomic<int> g_free[2] {{0}, {1}};
void setFreeSlot(int slot, int choice) { g_free[std::clamp(slot, 0, 1)].store(std::clamp(choice, 0, (int) freeChoices().size() - 1)); }
int freeSlot(int slot) { return g_free[std::clamp(slot, 0, 1)].load(); }
bool isDrum(int p) { return part(p).family == Family::Drums; }
bool isPiano(int p) { return p == Pn1 || p == Pn2; }

const char* roleName(Role r) {
    static const char* n[] = {"Melody", "Counter-line", "Harmony", "Bass", "Pad", "Rhythm", "Colour", "Rest", "As it is", "Second voice", "Countermelody"};
    return r == Role::Auto ? "Auto" : n[(int) r];
}
const char* lineRoleName(LineRole r) {
    static const char* n[] = {"Lead", "Harmony", "Bass", "Pad", "Other", "Second voice", "Counter-line", "Flourish"};
    return r >= LineRole::Melody && r < LineRole::Count ? n[(int) r] : "Other";
}
const char* roleSays(Role r) {
    static const char* n[] = {"carries the melody", "answers the melody", "fills the harmony", "holds the bass",
                              "sustains the chords", "keeps the pulse", "adds colour on top", "rests", "plays your MIDI exactly as you wrote it", "moves with the melody, a 3rd, 6th or other interval away", "a tune of its own against yours: contrary motion, moving where the melody holds"};
    return r == Role::Auto ? "follows the idea" : n[(int) r];
}
const char* figureName(Figure f) {
    static const char* n[] = {"Line", "Sustain", "Pulse", "Arpeggio up", "Arpeggio down", "Arpeggio up-down", "Broken chord", "Alberti",
                              "Ostinato", "Tremolo", "Pizz walk", "March", "Waltz", "Hits", "Runs", "Swell",
                              "Arpeggio down-up", "Arpeggio in 3rds", "Arpeggio in 4ths", "Arpeggio random", "Arpeggio pedal", "Arpeggio in-out",
                              "Scale wave", "Turns", "Falling thirds", "Sighs"};
    static_assert(sizeof(n) / sizeof(n[0]) == (size_t) Figure::Count, "a name for every figure");
    return f == Figure::Auto ? "Auto" : n[(int) f];
}
int arpKindOf(Figure f) {
    switch (f) {
        case Figure::ArpDown: return 1; case Figure::ArpUpDown: return 2; case Figure::ArpDownUp: return 3;
        case Figure::ArpThirds: return 4; case Figure::ArpFourths: return 5; case Figure::ArpRandom: return 6;
        case Figure::ArpPedal: return 7; case Figure::ArpInOut: return 8;
        case Figure::ScaleWave: return 9; case Figure::Turns: return 10; case Figure::Cascade: return 11; case Figure::Sighs: return 12; default: return 0;
    }
}
const char* rateName(Rate r) {
    static const char* n[] = {"1/4", "1/8", "1/8 triplet", "1/16", "1/16 triplet", "1/2", "1/32"};
    return r == Rate::Auto ? "Auto" : n[(int) r];
}
double rateBeats(Rate r) {
    switch (r) {
        case Rate::Quarter: return 1.0;
        case Rate::Eighth: return 0.5;
        case Rate::EighthTriplet: return 1.0 / 3.0;
        case Rate::Sixteenth: return 0.25;
        case Rate::SixteenthTriplet: return 1.0 / 6.0;
        case Rate::Half: return 2.0;
        case Rate::ThirtySecond: return 0.125;
        default: return 0.5;
    }
}
const char* artName(Art a) {
    static const char* n[] = {"Legato", "Sustain", "Staccato", "Spiccato", "Marcato", "Pizzicato", "Tremolo", "Trill", "Hit", "Flam", "Roll", "Choke", "Sforzando", "Fortepiano",
                              "Portato", "Staccatissimo", "Trill (whole tone)", "Con sordino", "Flautando", "Harmonics", "Sul ponticello", "Sul tasto", "Col legno", "Snap pizzicato",
                              "Glissando", "Repetitions", "Flutter tongue", "Rip", "Fall", "Stopped", "Swell", "Bisbigliando", "Edge"};
    static_assert(sizeof(n) / sizeof(n[0]) == (size_t) Art::Count, "a name for every articulation");
    return a == Art::Auto ? "Auto" : n[(int) a];
}
const char* artShort(Art a) {
    static const char* n[] = {"leg", "sus", "stac", "spic", "marc", "pizz", "trem", "trill", "hit", "flam", "roll", "choke", "sfz", "fp",
                              "port", "stacc!", "trill2", "sord", "flaut", "harm", "pont", "tasto", "legno", "bart",
                              "gliss", "reps", "flutt", "rip", "fall", "stop", "swell", "bisb", "edge"};
    static_assert(sizeof(n) / sizeof(n[0]) == (size_t) Art::Count, "a short name for every articulation");
    return a == Art::Auto ? "auto" : n[(int) a];
}
bool artFits(Family f, Art a) {
    switch (f) {
        case Family::Strings:
            return a <= Art::Trill || a == Art::Sfz || a == Art::Fp || a == Art::Portato || a == Art::TrillWhole || a == Art::Sordino || a == Art::Flautando
                || a == Art::Harmonics || a == Art::SulPont || a == Art::SulTasto || a == Art::ColLegno || a == Art::Bartok || a == Art::Glissando
                || a == Art::Repetitions || a == Art::Swell;
        case Family::Drums: return a == Art::Hit || a == Art::Marcato || a == Art::Flam || a == Art::Roll || a == Art::Choke || a == Art::Swell || a == Art::Edge;
        case Family::Brass:
            return a == Art::Legato || a == Art::Sustain || a == Art::Staccato || a == Art::Marcato || a == Art::Trill || a == Art::Sfz || a == Art::Fp
                || a == Art::Portato || a == Art::Staccatissimo || a == Art::TrillWhole || a == Art::Sordino || a == Art::Repetitions || a == Art::Flutter
                || a == Art::Rip || a == Art::Fall || a == Art::Stopped || a == Art::Swell;
        case Family::Woodwind:
            return a == Art::Legato || a == Art::Sustain || a == Art::Staccato || a == Art::Marcato || a == Art::Trill || a == Art::Sfz || a == Art::Fp
                || a == Art::Portato || a == Art::Staccatissimo || a == Art::TrillWhole || a == Art::Repetitions || a == Art::Flutter || a == Art::Rip || a == Art::Swell;
        case Family::Percussion: return a == Art::Hit || a == Art::Marcato || a == Art::Roll || a == Art::Flam || a == Art::Choke || a == Art::Swell || a == Art::Edge;   // timpani
        default: return false;   // keys: by instrument (artFitsPart)
    }
}
bool artFitsPart(int p, Art a) {
    if (a == Art::Auto || p < 0 || p >= kParts) return false;
    if (isPiano(p)) return false;                                          // pianos play the keys as they are
    if (p == Gl) return a == Art::Hit || a == Art::Marcato || a == Art::Roll || a == Art::Choke;
    if (p == Hp) return a == Art::Hit || a == Art::Harmonics || a == Art::Glissando || a == Art::Bisbigliando || a == Art::Choke;
    if (part(p).family == Family::Brass && a == Art::Stopped && p != Hn && part(p).like != Hn) return false;   // only horns stop the bell
    return artFits(part(p).family, a);
}
const char* artNameFor(int p, Art a) {
    const bool drum = isDrum(p);
    const bool perc = p == Ti || p == Gl || (p >= 0 && p < kParts && part(p).family == Family::Percussion);
    const bool harp = p == Hp;
    const bool brass = p >= 0 && p < kParts && part(p).family == Family::Brass;
    const bool winds = p >= 0 && p < kParts && part(p).family == Family::Woodwind;
    switch (a) {
        case Art::Marcato: return drum || perc ? "Accent" : "Marcato";
        case Art::Hit: return harp ? "Normal" : perc ? "Normal hit" : "Hit";
        case Art::Choke: return harp ? "Etouffe (muted)" : perc ? "Damped" : "Choke";
        case Art::Roll: return p == Gl ? "Roll (tremolo)" : "Roll";
        case Art::Sordino: return brass ? "Muted" : "Con sordino";
        case Art::Repetitions: return brass || winds ? "Double / triple tonguing" : "Repetitions (doubles, triples)";
        case Art::Stopped: return "Stopped (horns)";
        case Art::Glissando: return harp ? "Glissando (harp)" : "Glissando";
        case Art::Swell: return drum || perc ? "Crescendo roll" : "Swell";
        case Art::Edge: return "Edge hit";
        default: return artName(a);
    }
}
const char* colourName(Colour c) {
    static const char* n[] = {"Balanced", "Warm", "Bright", "Dark", "Transparent", "Epic", "Chamber"};
    return n[(int) c];
}
const char* colourSays(Colour c) {
    static const char* n[] = {
        "The idea as it is: strings carry the lines, woodwinds and brass support.",
        "Horns, violas and cellos take the tune; violins move down into their warm register; flutes, trumpets and glockenspiel rest.",
        "Flutes and violins high, the glockenspiel sparkles, low brass rests.",
        "Low strings, bassoons and trombones lead; violins down an octave; flutes and glockenspiel rest.",
        "One instrument per line, no doublings: clear and light.",
        "Everyone in: brass on the melody, timpani drive, basses an octave lower.",
        "Strings and a few woodwinds only, one player per line."};
    return n[(int) c];
}
const char* switchByName(SwitchBy s) {
    static const char* n[] = {"Key switch", "CC", "Program", "Channel", "Plain notes", "A key per articulation"};
    return n[(int) s];
}

// ---------------------------------------------------------------- song
int Song::numAt(int bar) const { int n = num; for (auto& m : meter) if (m.bar <= bar) n = m.num; return std::max(1, n); }
int Song::denAt(int bar) const { int d = den; for (auto& m : meter) if (m.bar <= bar) d = m.den; return d > 0 ? d : 4; }
double Song::barStart(int bar) const {
    if (meter.empty()) return std::max(0, bar) * barLen(0);   // 1.4: one time signature all along: no need to count
    double t = 0;
    for (int b = 0; b < bar; ++b) t += barLen(b);
    return t;
}
int Song::barAt(double beat) const {
    if (beat <= 0) return 0;
    if (meter.empty()) { const double l = barLen(0); return l > 0 ? std::min(4095, (int) std::floor(beat / l + 1e-9 / l)) : 0; }
    double t = 0;
    for (int b = 0; b < 4096; ++b) { const double l = barLen(b); if (beat < t + l - 1e-9) return b; t += l; }
    return 4095;
}
const KeySpan* Song::keyAtBar(int bar) const {
    for (auto& k : keys) if (bar >= k.startBar && bar < k.endBar) return &k;
    return keys.empty() ? nullptr : &keys.back();
}
const ChordSpan* Song::chordAt(double beat) const {
    for (auto& c : chords) if (beat >= c.start - 1e-6 && beat < c.end - 1e-6) return c.chord.valid() ? &c : nullptr;
    return nullptr;
}

// ---------------------------------------------------------------- expression
static float sample(const std::vector<float>& v, double pos);
void Expression::setResolution(int ppb) {
    ppb = std::max(1, ppb);
    if (ppb == pointsPerBeat) return;
    const int was = std::max(1, pointsPerBeat);
    auto re = [&] (std::vector<float>& v) {
        if (v.size() < 2) return;
        const double beats = (double) (v.size() - 1) / was;
        const size_t n = (size_t) std::max(2, (int) std::lround(beats * ppb) + 1);
        std::vector<float> o(n);
        for (size_t i = 0; i < n; ++i) o[i] = sample(v, (double) i * was / ppb);
        v = o;
    };
    re(master); re(melody); re(flourish); re(perc);
    for (auto& pe : parts) re(pe.own);
    pointsPerBeat = ppb;
}
void Expression::fit(double lengthBeats) {
    const size_t n = (size_t) std::max(2, (int) std::ceil(lengthBeats * pointsPerBeat) + 1);
    if (master.size() != n) {
        std::vector<float> m(n);
        for (size_t i = 0; i < n; ++i) {
            const float x = (float) i / (float) (n - 1);
            m[i] = master.empty() ? 0.55f   // flat until you draw it (1.2: no arc of Batuta's own)
                                  : master[std::min(master.size() - 1, (size_t) std::lround(x * (float) (master.size() - 1)))];
        }
        master = m;
    }
    if (!flourish.empty() && flourish.size() != n) {
        std::vector<float> m(n);
        for (size_t i = 0; i < n; ++i) { const float x = (float) i / (float) (n - 1); m[i] = flourish[std::min(flourish.size() - 1, (size_t) std::lround(x * (float) (flourish.size() - 1)))]; }
        flourish = m;
    }
    if (!melody.empty() && melody.size() != n) {
        std::vector<float> m(n);
        for (size_t i = 0; i < n; ++i) { const float x = (float) i / (float) (n - 1); m[i] = melody[std::min(melody.size() - 1, (size_t) std::lround(x * (float) (melody.size() - 1)))]; }
        melody = m;
    }
    if (!perc.empty() && perc.size() != n) {   // 1.9.6
        std::vector<float> m(n);
        for (size_t i = 0; i < n; ++i) { const float x = (float) i / (float) (n - 1); m[i] = perc[std::min(perc.size() - 1, (size_t) std::lround(x * (float) (perc.size() - 1)))]; }
        perc = m;
    }
    for (auto& p : parts) if (!p.own.empty() && p.own.size() != n) p.own.resize(n, 0.5f);
}
static float sample(const std::vector<float>& v, double pos) {
    if (v.empty()) return 0.6f;
    if (pos <= 0) return v.front();
    const size_t i = (size_t) pos;
    if (i + 1 >= v.size()) return v.back();
    const float t = (float) (pos - (double) i);
    return v[i] * (1 - t) + v[i + 1] * t;
}
float Expression::masterAt(double beat) const { return sample(master, beat * pointsPerBeat); }
float Expression::melodyAt(double beat) const {
    if (melody.empty()) return std::clamp(0.55f + gap, 0.0f, 1.0f);   // its own, flat, a step above the rhythm's start, until you draw it
    return sample(melody, beat * pointsPerBeat);
}
float Expression::flourishAt(double beat) const { return flourish.empty() ? melodyAt(beat) : sample(flourish, beat * pointsPerBeat); }
float Expression::percAt(double beat) const { return perc.empty() ? masterAt(beat) : sample(perc, beat * pointsPerBeat); }
float Expression::curveAt(int c, double beat) const { return c == 3 ? percAt(beat) : c == 2 ? flourishAt(beat) : c == 1 ? melodyAt(beat) : masterAt(beat); }
float Expression::at(int p, double beat, int which) const {
    const auto& pe = parts[(size_t) std::clamp(p, 0, kParts - 1)];
    const double pos = beat * pointsPerBeat;
    auto curve = [&] (double q) { return which == 3 ? percAt(q / pointsPerBeat) : which == 2 ? flourishAt(q / pointsPerBeat) : which == 1 ? melodyAt(q / pointsPerBeat) : sample(master, q); };
    float v;
    if (!pe.own.empty()) v = sample(pe.own, pos);
    else {
        float m = curve(pos);
        if (pe.smooth > 0) {
            const int w = (int) std::lround(pe.smooth * 4 * pointsPerBeat);   // 1.22: as long in time at any resolution (up to 4 beats each side)
            float s = 0; int c = 0;
            for (int k = -w; k <= w; ++k) { s += curve(pos + k); ++c; }
            m = s / (float) c;
        }
        v = 0.5f * (1 - pe.follow) + m * pe.follow;
    }
    v = shownAt(v, beat, which, p);   // the whole curve moved up/down and made wider/narrower (1.9.5: and the stretch you picked)
    return std::clamp(v + pe.offset, 0.0f, 1.0f);
}
const ExprAdjust* Expression::adjustAt(double beat, int curve, int part) const {
    const ExprAdjust* r = nullptr;
    for (auto& a : adjusts) if (beat >= a.from - 1e-9 && beat < a.to - 1e-9 && (a.curve < 0 || curve < 0 || a.curve == curve) && (a.part < 0 || a.part == part)) r = &a;
    return r;
}
ExprAdjust& Expression::adjustFor(double from, double to, int curve, int part) {
    for (auto& a : adjusts) if (std::abs(a.from - from) < 1e-6 && std::abs(a.to - to) < 1e-6 && a.curve == curve && a.part == part) return a;
    ExprAdjust a; a.from = from; a.to = to; a.curve = curve; a.part = part;
    // a new one starts where that stretch sounds now (Up/down and Intensity as they were there)
    if (const ExprAdjust* was = adjustAt(from, curve, part)) { a.offset = was->offset; a.intensity = was->intensity; a.depth = was->depth; }
    adjusts.push_back(a);
    return adjusts.back();
}
float Expression::shownAt(float v, double beat, int curve, int part) const {
    v = 0.5f + (v - 0.5f) * intensity + offset;
    if (const ExprAdjust* a = adjustAt(beat, curve, part)) v = 0.5f + (v - 0.5f) * a->intensity + a->offset;
    return std::clamp(v, 0.0f, 1.0f);
}
float Expression::unshownAt(float v, double beat, int curve, int part) const {
    if (const ExprAdjust* a = adjustAt(beat, curve, part)) v = 0.5f + (v - a->offset - 0.5f) / std::max(0.05f, a->intensity);
    return std::clamp(0.5f + (v - offset - 0.5f) / std::max(0.05f, intensity), 0.0f, 1.0f);
}

// ---------------------------------------------------------------- the demo song
// "Test song": an original epic-fantasy piece of about 3:30 at 88 BPM, in F (written below in D, then moved up a minor third). A misty prologue
// (D Dorian), a pastoral tune that comes back three times (D major), a longing bridge (B minor),
// the darkening (D minor), a heroic horn theme (D minor and Dorian), the triumph (D major with the
// Mixolydian C), a farewell and a quiet ending. Lines: Lead, Second voice, Runs, chords, bass.
namespace {
struct Ch { int root; int kind; double beats; };   // pitch class; 0 major, 1 minor, 2 dominant 7th, 3 sus4; how long
struct Nt { int pitch; double len; };                // in a row; pitch -1 = a rest
using Bar = std::vector<Nt>;
struct DemoPart { const char* name; int bars; int build; const char* idea; };
const DemoPart kDemo[] = {
    {"Prologue",   8, 1, "Shimmer"},
    {"Pastoral",   8, 0, "Enchanted forest"},
    {"Pastoral 2", 8, 1, "Woodwind duet"},
    {"Bridge",     8, 1, "Longing"},
    {"Darkening",  8, 2, "Tension pulse"},
    {"Heroic",     8, 0, "Heroic brass"},
    {"Heroic 2",   8, 2, "Epic ostinato"},
    {"Triumph",    8, 0, "Anthem in harmony"},
    {"Farewell",   8, 0, "Farewell"},
    {"Ending",     5, 0, "Floating"},
};
// D = 62 (D4). The pastoral tune, in D major
const int A3 = 57, B3 = 59, C4 = 60, Cs4 = 61, D4 = 62, E4 = 64, F4 = 65, Fs4 = 66, G4 = 67, A4 = 69, Bb4 = 70, B4 = 71, C5 = 72, Cs5 = 73, D5 = 74, E5 = 76, F5 = 77, Fs5 = 78, G5 = 79, A5 = 81, B5 = 83, D6 = 86;
const std::vector<Bar> kPastoral = {
    {{A4, 1.5}, {B4, 0.5}, {D5, 1}, {B4, 1}}, {{A4, 1}, {Fs4, 1}, {E4, 2}}, {{Fs4, 1.5}, {A4, 0.5}, {B4, 1}, {A4, 0.5}, {Fs4, 0.5}}, {{E4, 2}, {Fs4, 1}, {E4, 1}},
    {{A4, 1.5}, {B4, 0.5}, {D5, 1}, {E5, 1}}, {{Fs5, 1.5}, {E5, 0.5}, {D5, 2}}, {{B4, 1}, {A4, 1}, {Fs4, 1}, {E4, 1}}, {{D4, 4}}};
const std::vector<std::vector<Ch>> kPastoralCh = {{{2, 0, 4}}, {{9, 0, 4}}, {{11, 1, 4}}, {{9, 0, 4}}, {{2, 0, 4}}, {{11, 1, 4}}, {{7, 0, 2}, {9, 0, 2}}, {{2, 0, 4}}};
// the heroic horn theme: D minor, with the Dorian B natural when it rises
const std::vector<Bar> kHeroic = {
    {{D4, 2}, {A4, 1.5}, {G4, 0.5}}, {{F4, 1}, {G4, 1}, {A4, 2}}, {{C5, 2}, {Bb4, 1}, {A4, 1}}, {{A4, 4}},
    {{D4, 2}, {A4, 1.5}, {B4, 0.5}}, {{D5, 1.5}, {C5, 0.5}, {B4, 1}, {A4, 1}}, {{G4, 1}, {F4, 1}, {E4, 1}, {C4, 1}}, {{D4, 4}}};
const std::vector<std::vector<Ch>> kHeroicCh = {{{2, 1, 4}}, {{5, 0, 4}}, {{10, 0, 4}}, {{9, 0, 4}}, {{2, 1, 4}}, {{7, 0, 4}}, {{0, 0, 4}}, {{2, 1, 4}}};
}

Song testSong() {
    Song s;
    s.title = "Test song";
    s.bpm = 88;
    Line lead {"Lead", LineRole::Melody, {}, true}, second {"Second voice", LineRole::SecondVoice, {}, true}, runs {"Runs", LineRole::Counter, {}, true},
         chords {"Piano chords", LineRole::Harmony, {}, true}, bass {"Bass", LineRole::Bass, {}, true};
    auto add = [&] (Line& l, double at, double len, int pitch, int vel) { if (pitch >= 0) l.notes.push_back({at, std::max(0.05, len - 0.04), pitch, std::clamp(vel, 1, 127), s.nextId++}); };
    auto near = [] (int pc, int lo) { return lo + ((pc - lo) % 12 + 12) % 12; };
    // one bar of chords (each held `hits` times) and the bass under them
    auto chordBar = [&] (double t, const std::vector<Ch>& cs, int vel, int hits, bool fifth, int bassLo = 38) {
        double at = t;
        for (auto& c : cs) {
            const int third = c.kind == 3 ? c.root + 5 : c.root + (c.kind == 1 ? 3 : 4);
            const double each = c.beats / hits;
            for (int h = 0; h < hits; ++h) {
                for (int pc : {c.root % 12, third % 12, (c.root + 7) % 12}) add(chords, at + h * each, each, near(pc, 54), vel - (h % 2) * 3);
                if (c.kind == 2) add(chords, at + h * each, each, near(c.root + 10, 54), vel - 6);
            }
            const int r = near(c.root, bassLo);
            if (fifth && c.beats >= 4) { add(bass, at, 2, r, vel + 8); add(bass, at + 2, 2, near(c.root + 7, bassLo), vel + 4); }
            else add(bass, at, c.beats, r, vel + 8);
            at += c.beats;
        }
    };
    auto line = [&] (Line& l, double t, const Bar& b, int shift, int vel) {
        double at = t; for (auto& n : b) { add(l, at, n.len, n.pitch < 0 ? -1 : n.pitch + shift, vel + (at == t ? 6 : 0)); at += n.len; }
    };
    // a scale run in a key (pitch classes), from one note to another, evenly in `len` beats
    auto run = [&] (Line& l, const std::vector<int>& scale, int from, int to, double at, double len, int vel) {
        std::vector<int> ps; const int dir = to >= from ? 1 : -1;
        for (int p = from; dir > 0 ? p <= to : p >= to; p += dir) if (std::find(scale.begin(), scale.end(), p % 12) != scale.end()) ps.push_back(p);
        for (size_t k = 0; k < ps.size(); ++k) add(l, at + len * k / ps.size(), len / ps.size(), ps[k], vel + (int) k);
    };
    // the second voice: a third (or sixth) below, in D major
    const std::vector<int> Dmaj = {2, 4, 6, 7, 9, 11, 1}, Bmin = {11, 1, 2, 4, 6, 7, 9}, Dmin = {2, 4, 5, 7, 9, 10, 0}, Dmix = {2, 4, 6, 7, 9, 11, 0};
    // the second voice, as a good arranger would: the SMART rule, on the chord of that moment
    auto chordPcsAt = [] (const std::vector<Ch>& cs, double pos) {
        double at = 0; for (auto& c : cs) { if (pos < at + c.beats - 1e-6) { std::vector<int> v {c.root % 12, (c.kind == 3 ? c.root + 5 : c.root + (c.kind == 1 ? 3 : 4)) % 12, (c.root + 7) % 12}; if (c.kind == 2) v.push_back((c.root + 10) % 12); return std::make_pair(v, c.root % 12); } at += c.beats; }
        return std::make_pair(std::vector<int> {}, -1);
    };
    auto voiceUnder = [&] (double t, const Bar& b, int shift, const std::vector<Ch>& cs, const std::vector<int>& scale, int vel) {
        double at = 0; int prev = -1;
        for (auto& n : b) {
            if (n.pitch >= 0) {
                const auto pb = chordPcsAt(cs, at);
                const bool strong = n.len >= 0.9 || std::abs(at - std::round(at / 2) * 2) < 1e-6;
                const int q = smartSecondVoice(n.pitch + shift, pb.first, scale, prev, strong, pb.second); prev = q;
                add(second, t + at, n.len, q, vel);
            }
            at += n.len;
        }
    };

    double t = 0; int bar = 0;
    for (const auto& part : kDemo) {
        const std::string nm = part.name;
        for (int k = 0; k < part.bars; ++k, ++bar) {
            if (nm == "Prologue") {   // mist: D, C and B flat over a low D, horn calls far away (D Dorian)
                static const std::vector<std::vector<Ch>> pc = {{{2, 1, 4}}, {{2, 1, 4}}, {{0, 0, 4}}, {{2, 1, 4}}, {{10, 0, 4}}, {{0, 0, 4}}, {{7, 0, 4}}, {{9, 3, 2}, {9, 0, 2}}};
                chordBar(t, pc[(size_t) k], 46 + k * 3, 1, false);
                bass.notes.back().pitch = 38;   // the low D throughout
                static const std::vector<Bar> call = {{{-1, 4}}, {{D4, 1.5}, {A4, 2.5}}, {{-1, 4}}, {{G4, 1.5}, {A4, 0.5}, {D5, 2}}, {{-1, 4}}, {{E5, 1.5}, {D5, 0.5}, {C5, 2}}, {{B4, 4}}, {{A4, 4}}};
                line(lead, t, call[(size_t) k], 0, 64 + k * 2);
            } else if (nm == "Pastoral" || nm == "Pastoral 2") {   // the tune, D major; its second voice the second time
                chordBar(t, kPastoralCh[(size_t) k], 62 + (nm == "Pastoral 2" ? 6 : 0), 2, true);
                line(lead, t, kPastoral[(size_t) k], 0, 80 + (nm == "Pastoral 2" ? 6 : 0));
                if (nm == "Pastoral 2") voiceUnder(t, kPastoral[(size_t) k], 0, kPastoralCh[(size_t) k], Dmaj, 74);
                if (nm == "Pastoral 2" && k == 7) run(runs, Dmaj, D4, B4, t + 2, 2, 70);   // a little run up into the bridge
            } else if (nm == "Bridge") {   // B minor, longing: the tune turns inward; runs answer it
                static const std::vector<std::vector<Ch>> bc = {{{11, 1, 4}}, {{7, 0, 4}}, {{2, 0, 4}}, {{9, 0, 4}}, {{11, 1, 4}}, {{2, 0, 4}}, {{4, 1, 2}, {6, 0, 2}}, {{6, 0, 4}}};
                chordBar(t, bc[(size_t) k], 66 + k * 2, 2, false, 35);
                static const std::vector<Bar> bm = {{{Fs5 - 12, 2}, {E5 - 12, 1}, {D5 - 12, 1}}, {{B3, 2}, {D4, 2}}, {{A4, 2}, {Fs4, 1}, {A4, 1}}, {{E4, 4}},
                                                     {{Fs4, 1}, {G4, 1}, {A4, 2}}, {{B4, 1.5}, {A4, 0.5}, {Fs4, 2}}, {{G4, 1}, {Fs4, 1}, {E4, 1}, {Cs4, 1}}, {{Cs4, 4}}};
                line(lead, t, bm[(size_t) k], 0, 78 + k);
                if (k == 3 || k == 7) run(runs, Bmin, k == 3 ? B3 : Fs4, k == 3 ? Fs4 + 12 : Fs5, t + 2, 2, 72);
            } else if (nm == "Darkening") {   // D minor: a pulse underneath, the melody low and short
                static const std::vector<std::vector<Ch>> dc = {{{2, 1, 4}}, {{2, 1, 4}}, {{10, 0, 4}}, {{10, 0, 4}}, {{7, 1, 4}}, {{7, 1, 4}}, {{9, 0, 4}}, {{9, 2, 4}}};
                chordBar(t, dc[(size_t) k], 76 + k * 2, 8, false);   // eighths
                static const std::vector<Bar> dm = {{{D4, 1}, {E4, 1}, {F4, 2}}, {{A3, 4}}, {{D4, 1}, {E4, 1}, {F4, 1}, {G4, 1}}, {{F4, 4}},
                                                     {{G4, 1}, {A4, 1}, {Bb4, 2}}, {{Bb4, 2}, {G4, 2}}, {{G4, 1}, {E4, 1}, {Cs4, 2}}, {{E4, 2}, {A3, 2}}};
                line(lead, t, dm[(size_t) k], 0, 84 + k * 2);
                if (k == 7) run(runs, Dmin, A3, D5, t + 2, 2, 90);   // up into the heroic theme
            } else if (nm == "Heroic" || nm == "Heroic 2") {   // the horn theme; the second time an octave up, with a second voice and runs
                const bool two = nm == "Heroic 2";
                chordBar(t, kHeroicCh[(size_t) k], 92 + (two ? 8 : 0), 4, true);
                line(lead, t, kHeroic[(size_t) k], two ? 12 : 0, 100 + (two ? 8 : 0));
                if (two) voiceUnder(t, kHeroic[(size_t) k], 12, kHeroicCh[(size_t) k], k == 4 || k == 5 ? std::vector<int> {2, 4, 5, 7, 9, 11, 0} : Dmin, 92);
                if (two && (k == 3 || k == 7)) run(runs, k == 7 ? Dmix : Dmin, D4, k == 7 ? Fs5 : D5, t + 2, 2, 98);
            } else if (nm == "Triumph") {   // D major with the Mixolydian C: the pastoral tune, now for everyone
                static const std::vector<std::vector<Ch>> tc = {{{2, 0, 4}}, {{9, 0, 4}}, {{11, 1, 4}}, {{0, 0, 4}}, {{2, 0, 4}}, {{11, 1, 4}}, {{7, 0, 2}, {9, 0, 2}}, {{2, 0, 4}}};
                chordBar(t, tc[(size_t) k], 104, 4, true);
                const Bar mel = k == 3 ? Bar {{E4, 2}, {G4, 1}, {E4, 1}} : kPastoral[(size_t) k];   // over the C chord: G, not F sharp
                line(lead, t, mel, 12, 110);
                voiceUnder(t, mel, 12, tc[(size_t) k], k == 3 ? Dmix : Dmaj, 98);
                if (k == 3) run(runs, Dmix, D4, A5, t + 2, 2, 100);
                if (k == 7) run(runs, Dmaj, D6, D5, t, 2, 104);   // and down onto the last chord
            } else if (nm == "Farewell") {   // the tune again, gently and lower; the runs now slow and soft
                chordBar(t, kPastoralCh[(size_t) k], 56 - k * 2, 1, false);
                line(lead, t, kPastoral[(size_t) k], -12, 70 - k * 2);
                if (k == 3) line(runs, t, {{-1, 2}, {Fs4, 1}, {A4, 1}}, 0, 54);
            } else {   // Ending: D and G over D, the last notes long
                static const std::vector<std::vector<Ch>> ec = {{{2, 0, 4}}, {{7, 0, 4}}, {{2, 0, 4}}, {{7, 0, 4}}, {{2, 0, 4}}};
                chordBar(t, ec[(size_t) k], 48 - k * 3, 1, false);
                bass.notes.back().pitch = 38;
                static const std::vector<Bar> en = {{{A4, 4}}, {{B4, 2}, {D5, 2}}, {{A4, 4}}, {{G4, 2}, {E4, 2}}, {{D4, 4}}};
                line(lead, t, en[(size_t) k], 0, 62 - k * 4);
            }
            t += 4;
        }
    }
    s.bars = bar;
    s.lines = {lead, second, runs, chords, bass};
    // the keys and modes as the composer means them
    auto key = [&] (int from, int to, int tonic, const char* mode) { KeySpan k; k.startBar = from; k.endBar = to; k.tonic = tonic; k.mode = std::max(0, orch::findMode(mode)); k.sure = 1; k.userSet = true; s.keyEdits.push_back(k); };
    key(0, 8, 2, "Dorian"); key(8, 24, 2, "Major"); key(24, 32, 11, "Minor"); key(32, 48, 2, "Minor"); key(48, 56, 2, "Dorian"); key(56, 64, 2, "Mixolydian"); key(64, 77, 2, "Major");
    // written in D above, played in F: everything up a minor third
    constexpr int kUp = 3;
    for (auto& l : s.lines) for (auto& n : l.notes) n.pitch = std::clamp(n.pitch + kUp, 0, 127);
    for (auto& k : s.keyEdits) k.tonic = (k.tonic + kUp) % 12;
    return s;
}

// the outputs, in the order of the Logic template's tracks: pianos, strings, brass, woodwinds, harp, percussion,
// celesta (Free 1), glockenspiel, choir (Free 2)
const std::array<int, kParts>& defaultOutputOrder() {
    static const std::array<int, kParts> o {{Pn1, Pn2, V1, V2, Va, Vc, Cb, Tp, Hn, Tb, Tu, Fl, Cl, Ob, Bn, Hp, Bd, Tm, Sn, Ti, Cy, Fr1, Gl, Fr2, BCl, Cbn, Picc,
        AFl, BFl, EH, EbCl, CbCl, PTp, BTb, Cimb, Euph, SVn, SVa, SVc, SCb, ChS, ChA, ChT, ChB, Cel, Org, Sax, Gtr, EBs, SynP, SynB, Hpsd}};   // 1.82: the new ones last   // 1.69.4: the bass winds last (the outputs of older songs keep their numbers); 1.69.5: the piccolo after them
    return o;
}
void setDefaultOutputs(Doc& d) {
    for (int o = 0; o < kParts; ++o) {
        const int p = defaultOutputOrder()[(size_t) o];
        d.outputs[(size_t) o].part = p; d.outputs[(size_t) o].track = part(p).name; d.outputs[(size_t) o].mapId = defaultMapFor(p);
    }
    // 1.4: the whole percussion section, each its own output: Batuta writes for all of them (silent until you give one a library)
    d.extra.clear();
    for (size_t k = 0; k < percCatalog().size(); ++k) {
        if (percIsWind((int) k)) continue;   // 1.69.4: the bass winds are instruments of the orchestra now (outputs 25 and 26)
        Output x; x.perc = (int) k; x.track = percCatalog()[k].name;
        x.part = Cy; if (!percCatalog()[k].tuned) x.mapId = "ni-ss-perc-keys";   // Symphony Series Percussion's keys
        d.extra.push_back(x);
    }
}
int scoreFamily(int p) {
    if (p == Fr1 || p == Fr2) {   // 1.82.2: a free slot sits with what you chose for it (the choir with the voices)
        const auto& c = freeChoices()[(size_t) freeSlot(p == Fr1 ? 0 : 1)];
        const std::string id = c.id;
        if (id == "choir") return 4;
        if (id == "sax") return 0;
        if (id == "soloviolin" || id == "solocello") return 5;
        if (id == "marimba" || id == "vibes" || id == "bells") return 2;
        return 3;
    }
    switch (p) {
        case Picc: case Fl: case AFl: case BFl: case Ob: case EH: case EbCl: case Cl: case BCl: case CbCl: case Bn: case Cbn: case Sax: return 0;
        case PTp: case Tp: case Hn: case Tb: case BTb: case Euph: case Tu: case Cimb: return 1;
        case Ti: case Gl: case Bd: case Sn: case Cy: case Tm: return 2;   // 1.82.3: the glockenspiel with the percussion
        case Hp: case Cel: case Pn1: case Pn2: case Hpsd: case Org: case Gtr: case EBs: case SynP: case SynB: return 3;
        case ChS: case ChA: case ChT: case ChB: return 4;
        default: return 5;
    }
}
const std::vector<int>& scoreFamilyOrder() { static const std::vector<int> f = {5, 1, 0, 3, 4, 2}; return f; }   // 1.82.2: strings, brass, woodwinds, keys, voices, percussion
bool partDuplicate(int p) {
    if (p == SVn || p == SVa || p == SVc || p == SCb) return true;
    if (!newPart182(p)) return false;
    for (int slot = 0; slot < 2; ++slot) if (std::string(freeChoices()[(size_t) freeSlot(slot)].name) == std::string(part(p).name)) return true;
    return false;
}
std::vector<int> scoreParts() {
    // each family's instruments top to bottom; the free slots join the family of what you chose for them
    static const std::vector<int> base = {V1, V2, Va, Vc, Cb, SVn, SVa, SVc, SCb,
                                          Hn, PTp, Tp, Tb, BTb, Euph, Tu, Cimb,
                                          Picc, Fl, AFl, BFl, Ob, EH, EbCl, Cl, BCl, CbCl, Bn, Cbn, Sax,
                                          Pn1, Pn2, Hp, Cel, Hpsd, Org, Gtr, EBs, SynP, SynB,
                                          ChS, ChA, ChT, ChB,
                                          Ti, Gl, Bd, Sn, Cy, Tm, Fr1, Fr2};
    std::vector<int> v; v.reserve(base.size());
    for (int f : scoreFamilyOrder()) for (int p : base) if (scoreFamily(p) == f && !partDuplicate(p)) v.push_back(p);
    return v;
}
int outputOfPart(const Doc& d, int p) { for (int o = 0; o < kParts; ++o) if (d.outputs[(size_t) o].part == p) return o; return -1; }

Doc defaultDoc() {
    Doc d;
    d.song = testSong();
    analyse(d.song);
    setDefaultOutputs(d);
    // the demo's sections, each with its own idea
    auto ideaNamed = [] (const char* n) { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return 0; };
    int bar = 0;
    for (const auto& part : kDemo) {
        Section sec; sec.name = part.name; sec.startBar = bar; sec.endBar = bar + part.bars; sec.idea = ideaNamed(part.idea); sec.build = part.build;
        d.plan.sections.push_back(sec);
        bar += part.bars;
    }
    d.plan.live.name = "LIVE"; d.plan.live.idea = 0;
    d.expr.fit(d.song.length());
    return d;
}

Doc emptyDoc(const std::string& title, double bpm, int num, int den, int bars) {
    Doc d;
    Song& s = d.song;
    s.title = title.empty() ? std::string("New song") : title;
    s.bpm = bpm > 20 && bpm < 400 ? bpm : 120;
    s.num = num > 0 ? num : 4; s.den = den > 0 ? den : 4;
    s.bars = std::max(1, bars);
    s.lines = {Line {"Tune", LineRole::Melody, {}, true}, Line {"Chords", LineRole::Harmony, {}, true}, Line {"Bass", LineRole::Bass, {}, true}};
    analyse(s);
    setDefaultOutputs(d);
    // nothing chosen yet: no sections (add them in Sections), the expression flat until you draw it
    d.plan.openEnd = true;
    d.plan.live.name = "LIVE"; d.plan.live.idea = 0;
    { const auto& v = builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Tides of the key") { d.plan.live.idea = (int) i; break; } }   // 1.67: a new song opens on an idea that moves through the key while you hold a chord
    d.expr.master.assign((size_t) std::max(2, (int) std::ceil(s.length() * d.expr.pointsPerBeat) + 1), 0.55f);
    d.expr.fit(s.length());
    return d;
}

const char* shapeName(Shape s) {
    switch (s) {
        case Shape::Flat: return "Flat"; case Shape::Swell: return "Swell"; case Shape::Cresc: return "Crescendo"; case Shape::Dim: return "Diminuendo";
        case Shape::FpCresc: return "fp, then crescendo"; case Shape::Sfz: return "Sforzando"; case Shape::Pulse: return "Pulse"; default: return "Auto";
    }
}
const char* shapeMark(Shape s) {
    switch (s) {
        case Shape::Flat: return "flat"; case Shape::Swell: return "<>"; case Shape::Cresc: return "<"; case Shape::Dim: return ">";
        case Shape::FpCresc: return "fp <"; case Shape::Sfz: return "sfz"; case Shape::Pulse: return "pulse"; default: return "auto";
    }
}

} // namespace bt

// 1.9.1: score order, for every list of instruments in Ideas: winds (bass clarinet after clarinet,
// contrabassoon after bassoon), brass, strings, pianos, harp, celesta, glockenspiel, choir, then the
// percussion (timpani, drums, the percussion section) from A to Z. Items: a part, or kPercItem + percCatalog() index.
namespace bt {
// 1.84.3: every list and menu of instruments follows Backstage: keys and harp, strings, brass, woodwinds, the choir, then
// the percussion A to Z (as outputOrder() lays out the outputs)
double backstageRank(int p) {
    static const std::vector<std::vector<int>> groups = {
        {Pn1, Pn2, Hp, Fr1, Cel, Hpsd, Org, Gtr, EBs, SynP, SynB},
        {SVn, SVa, SVc, SCb, V1, V2, Va, Vc, Cb},
        {Tp, PTp, Hn, Tb, BTb, Euph, Tu, Cimb},
        {Picc, Fl, AFl, BFl, Ob, EH, EbCl, Cl, BCl, CbCl, Bn, Cbn, Sax},
        {Fr2, ChS, ChA, ChT, ChB}};
    if (isDrum(p) || p == Ti || p == Gl) return 1000;
    for (size_t g = 0; g < groups.size(); ++g) for (size_t i = 0; i < groups[g].size(); ++i) if (groups[g][i] == p) return (double) (g * 100 + i);
    return 1000;
}
int backstageGroup(int p) { const double r = backstageRank(p); return r >= 1000 ? 5 : (int) (r / 100); }
const char* backstageGroupName(int g) { static const char* n[] = {"Keys & harp", "Strings", "Brass", "Woodwinds", "Choir", "Percussion"}; return g == 4 ? part(Fr2).name : n[std::clamp(g, 0, 5)]; }
std::vector<int> backstageParts() {
    std::vector<int> v; for (int p = 0; p < kParts; ++p) if (!partDuplicate(p)) v.push_back(p);   // as Backstage lists them (solo strings: the section's Solo)
    std::stable_sort(v.begin(), v.end(), [] (int a, int b) {
        const double ra = backstageRank(a), rb = backstageRank(b);
        if (ra != rb) return ra < rb;
        std::string A = part(a).name, B = part(b).name;
        for (auto& c : A) c = (char) std::tolower((unsigned char) c);
        for (auto& c : B) c = (char) std::tolower((unsigned char) c);
        return A < B; });
    return v;
}
std::vector<int> scoreOrder(const std::vector<int>& parts, const std::vector<int>& perc) {
    auto nameOf = [] (int it) { return it >= kPercItem ? std::string(percCatalog()[(size_t) (it - kPercItem)].name) : std::string(part(it).name); };
    auto rank = [] (int it) -> double {   // 1.84.3: the order of Backstage (keys and harp, strings, brass, woodwinds, choir, percussion A to Z)
        if (it >= kPercItem) {
            const int k = it - kPercItem;
            if (k >= 0 && k < (int) percCatalog().size() && percCatalog()[(size_t) k].group == PercGroup::Winds)
                return std::string(percCatalog()[(size_t) k].id) == "bassclarinet" ? backstageRank(Cl) + 0.5 : backstageRank(Cbn) + 0.5;
            return 1000;
        }
        return backstageRank(it);
    };
    std::vector<int> v;
    for (int p : parts) if (p >= 0 && p < kParts && std::find(v.begin(), v.end(), p) == v.end()) v.push_back(p);
    for (int k : perc) if (k >= 0 && k < (int) percCatalog().size() && std::find(v.begin(), v.end(), kPercItem + k) == v.end()) v.push_back(kPercItem + k);
    std::stable_sort(v.begin(), v.end(), [&] (int a, int b) {
        const double ra = rank(a), rb = rank(b);
        if (ra != rb) return ra < rb;
        if (ra < 1000) return false;
        auto A = nameOf(a), B = nameOf(b);
        for (auto& c : A) c = (char) std::tolower((unsigned char) c);
        for (auto& c : B) c = (char) std::tolower((unsigned char) c);
        return A < B;
    });
    return v;
}
int percStandIn(int k) {
    if (k < 0 || k >= (int) percCatalog().size() || percIsWind(k)) return -1;
    const auto& c = percCatalog()[(size_t) k];
    if (c.tuned) return Gl;
    if (c.group == PercGroup::Drums) return std::string(c.id) == "fielddrum" ? Sn : Tm;
    if (c.group == PercGroup::Cymbals) return Cy;
    return -1;
}
int percStandInOutput(const Doc& d, int k) {
    if (d.avail.empty()) return -1;   // no Link has played yet: every output counts as there
    const int own = percOutput(d, k);
    if (own >= 0 && d.available(own)) return -1;
    const int p = percStandIn(k);
    if (p < 0) return -1;
    const int o = outputOfPart(d, p);
    return o >= 0 && d.available(o) ? o : -1;
}
} // namespace bt
