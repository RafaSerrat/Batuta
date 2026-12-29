// Batuta's document: your music (the song), how it's orchestrated (the plan),
// where each part goes (the outputs) and the dynamics (expression).
// Plain C++17, no JUCE, so it can be tested on its own. Times are in beats
// (quarter notes) from the start of bar 1.
#pragma once
#include "orch/Harmony.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace bt {
// Logic's C4 (MIDI 72, an octave above middle C): from here up your keyboard plays the melody, below it the rhythm section
constexpr int kMelodyFrom = 72;


constexpr int kParts = 52;   // 1.82: 25 more (alto and bass flute, English horn, E-flat and contrabass clarinet, piccolo trumpet, bass trombone, cimbasso, euphonium, the solo strings, the choir's four voices, celesta, organ, saxophone, guitar, electric bass, synths, harpsichord), numbered after the 27 so songs keep their parts
constexpr int kParts182 = 27;   // the first of them (before 1.82: kParts was 27)   // 1.69.4: the bass clarinet and the contrabassoon are instruments of the orchestra (they were percussion-section slots); 1.69.5: the piccolo
inline int& middleCOctave() { static int v = 3; return v; }   // 1.42: how middle C (MIDI 60) is named: C3 (Logic, Cubase...), C4 or C5, as in your DAW
constexpr int kClassic = 16;            // the orchestra; 16..23 are pianos, drums and two free slots; 24, 25 (1.69.4): the bass clarinet, the contrabassoon (orchestra woodwinds, numbered last so songs keep their parts)
enum PartId { Fl, Ob, Cl, Bn, Hn, Tp, Tb, Tu, Ti, Gl, Hp, V1, V2, Va, Vc, Cb,
              Pn1, Pn2, Bd, Sn, Cy, Tm, Fr1, Fr2, BCl, Cbn, Picc,
              AFl, BFl, EH, EbCl, CbCl, PTp, BTb, Cimb, Euph, SVn, SVa, SVc, SCb, ChS, ChA, ChT, ChB, Cel, Org, Sax, Gtr, EBs, SynP, SynB, Hpsd };
inline bool newPart182(int p) { return p >= kParts182 && p < kParts; }
bool partDuplicate(int p);   // 1.82.8: an instrument listed twice: the solo strings (each string section's Solo, under it, is the one) and a new instrument a free slot already plays (Celesta)   // 1.82: off until you switch it on (a full orchestra doesn't bring them)
// 1.82: the score's families (the colours): 0 woodwinds, 1 brass, 2 percussion, 3 keys and harp, 4 voices, 5 strings
int scoreFamily(int p);
std::vector<int> scoreParts();   // every instrument, in score order (1.82.2: strings, brass, woodwinds, keys and harp, voices, percussion)
const std::vector<int>& scoreFamilyOrder();

enum class Family { Woodwind, Brass, Percussion, Keys, Strings, Drums };
struct PartDef {
    const char* id; const char* name; uint32_t colour;
    int low, high, comfortLow, comfortHigh;
    Family family;
    float pinX, pinY; char labelSide;   // where the player sits in the hall photo (1536 x 1024)
    bool chords;                        // can play several notes (harp)
    int like = -1;                      // plays like this part when an idea doesn't name it
    std::array<int, 3> hits {{-1, -1, -1}};   // drums: the notes it plays (General MIDI)
};
const PartDef& part(int p);
int partRangeLo(int p); int partRangeHi(int p);   // 1.69.14: Backstage's Lowest / Highest (-1: the instrument's own)
struct Doc; void setPartRanges(const Doc&);   // 1.69.14: read them from a song's outputs (arrangeDoc does)
// the two free slots: choose what they are
const std::vector<PartDef>& freeChoices();
void setFreeSlot(int slot, int choice);   // slot 0 or 1
int freeSlot(int slot);
bool isDrum(int p);
bool isPiano(int p);

// ---------------------------------------------------------------- roles, figures, articulations
enum class Role : int8_t { Auto = -1, Melody = 0, Counter, Harmony, Bass, Pad, Rhythm, Colour, Rest, AsWritten, SecondVoice, Countermelody, Count };
const char* roleName(Role);
const char* roleSays(Role);

enum class Figure : int8_t {
    Auto = -1,
    Line = 0,     // plays the line as written (melody, counter-line)
    Sustain,      // holds each chord
    Pulse,        // repeats the chord tone(s) at the rate
    ArpUp, ArpDown, ArpUpDown, Broken, Alberti,
    Ostinato,     // a driving repeated pattern with accents
    Tremolo,      // held, bowed tremolo
    PizzWalk,     // a walking pizzicato bass
    March,        // root on 1, fifth on 3
    Waltz,        // oom-pah-pah: bass on 1, chords on 2 and 3
    Hits,         // accents on the strong beats
    Runs,         // a scale run into the next chord
    Swell,        // long notes that grow
    // 1.4.3 (saved by number: new ones at the end): more arpeggios
    ArpDownUp,    // down the chord and back up
    ArpThirds,    // climbing the scale in broken thirds (1 3 2 4 3 5...)
    ArpFourths,   // climbing the scale in broken fourths (1 4 2 5 3 6...)
    ArpRandom,    // the chord's notes in a random order
    ArpPedal,     // the low note between each of the others
    ArpInOut,     // from the outside notes in, and back out
    // 1.67: you hold a chord, the parts move through the key (on the scale, your chord's notes in it)
    ScaleWave,    // up and down the scale across the chord
    Turns,        // turning round the chord's notes: the note, the one above, the note, the one below
    Cascade,      // falling in thirds down the scale, again and again
    Sighs,        // a note above the chord's note, then falling onto it (4-3, 6-5): suspensions that resolve
    Count
};
const char* figureName(Figure);
// 1.4.3: every arpeggio (they ring, move, and are written the same way)
inline bool isArpFigure(Figure f) { return f == Figure::ArpUp || f == Figure::ArpDown || f == Figure::ArpUpDown || (f >= Figure::ArpDownUp && f <= Figure::Sighs); }
inline bool isNewArp(Figure f) { return f >= Figure::ArpDownUp && f <= Figure::Sighs; }
inline bool isScaleArp(Figure f) { return f == Figure::ArpThirds || f == Figure::ArpFourths || (f >= Figure::ScaleWave && f <= Figure::Sighs); }
inline bool movesInKey(Figure f) { return f >= Figure::ScaleWave && f <= Figure::Sighs; }   // 1.67   // on the scale, not only the chord
// 1.57: a figure that walks the chord (an arpeggio, broken chords, Alberti): a rhythm part given one plays it as a chord figure
inline bool walksChord(Figure f) { return isArpFigure(f) || isScaleArp(f) || f == Figure::Broken || f == Figure::Alberti; }
int arpKindOf(Figure f);   // ArpPattern.h's kind
constexpr int kDupTracks = 8;            // second tracks (a lead and a rhythm on the same instrument)
constexpr int kVariations = 24;          // numbered variations of every figure

// note values for figures, in steps per beat
enum class Rate : int8_t { Auto = -1, Quarter = 0, Eighth, EighthTriplet, Sixteenth, SixteenthTriplet, Half, ThirtySecond, Count };   // 1.83.6: 1/32 (at the end: songs keep their numbers)
const char* rateName(Rate);
double rateBeats(Rate);

enum class Art : int8_t { Auto = -1, Legato = 0, Sustain, Staccato, Spiccato, Marcato, Pizzicato, Tremolo, Trill,
                          Hit, Flam, Roll, Choke,   // drums (Marcato = an accent)
                          Sfz, Fp,                  // accents a library plays itself (winds, brass, strings), better than the mod wheel
                          // 1.3.1 (saved in projects and maps by number: new ones go at the end)
                          Portato, Staccatissimo, TrillWhole,                       // strings, brass, winds
                          Sordino,                                                  // strings: con sordino; brass: muted
                          Flautando, Harmonics, SulPont, SulTasto, ColLegno, Bartok, // strings (harmonics: harp too)
                          Glissando,                                                // strings, harp
                          Repetitions,                                              // doubles / triples, double tonguing
                          Flutter, Rip, Fall, Stopped,                              // winds and brass (stopped: horns)
                          Swell,                                                    // a long note that grows (the library's own)
                          Bisbigliando,                                             // harp tremolo
                          Edge,                                                     // 1.4.2: drums and cymbals hit on the edge (Symphony Series)
                          Count };
const char* artName(Art);
const char* artShort(Art);
bool artFits(Family, Art);           // a brass section has no pizzicato
bool artFitsPart(int part, Art);     // 1.3.1: by instrument (timpani roll, harp glissando, horns stopped...)
const char* artNameFor(int part, Art);   // its name on that instrument (brass Sordino = "Muted", timpani Choke = "Damped")

// ---------------------------------------------------------------- the song
// what a line you wrote is (the numbers are saved in projects: new ones go at the end)
enum class LineRole : int8_t { Melody, Harmony, Bass, Pad, Other, SecondVoice, Counter, Flourish, Count };   // Flourish (1.2): your own runs, played by the section's flourish instruments
const char* lineRoleName(LineRole);
struct SNote { double start = 0, len = 0.5; int pitch = 60, vel = 90; int id = 0; };
struct Line {
    std::string name;
    LineRole role = LineRole::Other;
    std::vector<SNote> notes;
    bool on = true;
    int player = -1;              // the instrument you chose for this line (a part), -1: the idea decides
    std::string pattern;          // 1.75: the rhythm Magic piano wrote it in ("" none): its lengths are meant
    int8_t orchRole = -1;         // 1.80: a line of your orchestration (what you hear, never saved): its voice's job (a LineRole); -1: not one
    // your mod wheel recorded with this line: (beat, 0..1) steps, and the stretches of the song it covers
    std::vector<std::pair<double, float>> wheel;
    std::vector<std::pair<double, double>> wheelSpans;
};
enum class LineDyn : int8_t { Batuta = 0, Mine, Both };   // a line's dynamics in a section: Batuta's, your wheel, or both
struct KeySpan { int startBar = 0, endBar = 0, tonic = 0, mode = 0; float sure = 0; int runnerTonic = -1, runnerMode = -1; bool userSet = false; };
struct ChordSpan { double start = 0, end = 0; int bar = 0; orch::Chord chord; std::string name, roman; bool edited = false; };

// a tempo change: from `beat` on the tempo is `bpm`; ramp: it gets there gradually from the point before
// (an accelerando or a ritardando)
struct TempoPoint { double beat = 0, bpm = 120; bool ramp = false; };

// 1.69.1: an effect you played on the effect keys while recording: written into the song, so it plays back and
// shows in the score (each instrument's notes, made as live made them). len: how long you held the key (the rolls
// and the tutti hold last that long; the others play out)
struct FxMark { double beat = 0; int kind = 0; int vel = 100; double len = 0; std::vector<int> keys; std::vector<int> off; };   // off: instruments you took out of it (Sections)

struct Song {
    std::vector<SNote> guide;               // 1.84.4: the melody you marked with a group (Melody) where there is no tune line: the cards write
                                            // around it and with it (a Melody card doubles it); built each time, never saved
    std::string title = "Test song";
    bool keepTimeline = false;              // a demo (or a file) keeps its own tempo and time signature until Logic matches them
    double bpm = 120;
    int num = 4, den = 4;
    bool tuneChords = true;
    // 1.79 HIT POINTS: moments in the picture the music must hit, in seconds (they stay put in time when the tempo changes)
    struct HitPoint { double sec = 0; std::string name; bool accent = true; };
    std::vector<HitPoint> hits;   // 1.77.1: where you play a tune alone, Batuta finds chords for it (Backstage, Playing feel); off: only what you played
    std::vector<orch::MeterChange> meter;   // later time signatures
    std::vector<TempoPoint> tempo;          // tempo changes after the start (empty: `bpm` all along)
    int bars = 8;
    std::vector<Line> lines;
    int nextId = 1;
    // harmony: found from the notes, or from Sonotation's markers
    std::vector<KeySpan> keys;
    std::vector<ChordSpan> chords;
    bool fromMarkers = false;               // keys and chords came from Sonotation's file
    std::vector<KeySpan> keyEdits;          // keys you set ("just set the key")
    std::map<long, orch::Chord> chordEdits; // chord you corrected, by start (1/1000 beat)
    // 1.72: chords you made longer or shorter on the Podium (dragging the line between two): from its start (the same key
    // as chordEdits, which holds its chord) to here, in beats. It replaces whatever chords Batuta found there
    std::map<long, double> chordEnds;
    // recording on Batuta's track
    int recInto = -1;                       // -1: Batuta splits it like a pianist's two hands; else the line it all goes into
    bool recReplace = true;                 // true: a take replaces those bars of the lines it plays into; false: on top
    int splitAt = kMelodyFrom;              // the split between the hands: Logic's C4 (below: bass and chords, from it: the melody)
    std::vector<FxMark> fx;                 // 1.69.1: effects you played while recording

    int numAt(int bar) const;
    int denAt(int bar) const;
    double barLen(int bar) const { return numAt(bar) * 4.0 / denAt(bar); }
    double barStart(int bar) const;
    int barAt(double beat) const;
    double length() const { return barStart(bars); }
    double beatLen(int bar) const { return 4.0 / denAt(bar); }   // one beat of the time signature, in quarters
    const KeySpan* keyAtBar(int bar) const;
    const ChordSpan* chordAt(double beat) const;
};

// ---------------------------------------------------------------- the plan
struct IdeaTweak {
    float energy = -1, density = -1, reg = -1, swing = -1;
    // 1.2 Mixer: volumes in dB (Kontakt's volume, CC7; never dynamics). The idea's four groups (rhythm, lead,
    // pianos, percussion), each track on top of its group, and its short notes against the rest
    std::array<float, 4> groupDb {{0, 0, 0, 0}};
    std::map<int, float> trackDb;
    float shortsDb = 0;
    bool mixed() const { for (float g : groupDb) if (g != 0) return true; for (auto& [p, v] : trackDb) if (v != 0) return true; return shortsDb != 0; }
};
struct Cell {                     // one instrument in one section; Auto follows the idea
    Role role = Role::Auto;
    Figure figure = Figure::Auto;
    Rate rate = Rate::Auto;       // 1.13: how fast its figure goes (8ths, triplets, 16ths...): Auto as the idea has it
    Art art = Art::Auto;
    int octave = 0;               // -1, 0, +1 octaves on top of the idea's
    int level = -1;               // -1 auto, 0 p .. 4 ff
    int players = 0;              // 1.4: who plays it: 0 auto (the colour decides), 1 the ensemble, 2 a small section, 3 the first chair, 4 a solo player
    int dbl = 0;                  // 1.4.6: doubled an octave: 0 as the idea has it, 1 not doubled, 2 + the octave below, 3 + the octave above
    int also = 0;                 // 1.40: versions that play it too, doubling it (bits: 1 the ensemble, 2 a small section, 4 the first chair, 8 a solo)
    int group = -1;               // 1.82.5: your group for it here (the dot by its name): -1 as it plays, 0 Rhythm, 1 Melody, 2 Flourish, 3 Percussion.
                                  //   The Mixer's fader that moves it (Flourish: LEAD's) and the light that switches it
    int wheelLo = 0, wheelHi = 100;   // 1.9.9: where its dynamics (the mod wheel) sit in this section: from wheelLo% to wheelHi% of its range
    bool wheelSet() const { return wheelLo != 0 || wheelHi != 100; }
};
// your own pattern for an instrument in a section (from the close-up window): it follows
// each bar's chord. tone: which chord tone, counting up from `base`; shift: semitones off it.
struct PatStep { double at = 0, len = 0.25; int tone = 0, shift = 0, vel = 90; int root = -1, type = -1, dia = 0; };   // 1.81: dia 1: shift counts steps of the key's scale (else semitones); root, type: the chord it was played on (on another chord a note outside it and the key moves into the key)
// 1.4.7: one of the percussion beyond the orchestra's own (percCatalog()), in one section: as the idea has it (or as
// Batuta picks, when the idea has none), playing what you choose, or resting
struct PercCell {
    int mode = 0;                 // 0 auto, 1 plays, 2 rests
    Figure figure = Figure::Auto; // Auto: the idea's layer's figure (or a steady pulse)
    Rate rate = Rate::Auto;
    int level = -1;               // -1 auto, 0 p .. 4 ff
    int octave = 0;               // 1.16: a tuned one (xylophone, marimba, vibraphone...): up or down by octaves (in its range)
    Role role = Role::Auto;       // 1.69.3: a bass woodwind's role, as the other woodwinds have (Bass, Harmony, Pad...)
    bool operator==(const PercCell& o) const { return mode == o.mode && figure == o.figure && rate == o.rate && level == o.level && octave == o.octave && role == o.role; }
};
// 1.76 ORCHESTRATE: who plays one of your voices in a section, and how (your sketch itself never changes)
// 1.77 YOUR RHYTHM GRID: each beat divided (1, 2, 3, 4, 6; 33: three over this beat and the next, whose value is then
// 0), each step a rest (0), a note (1), an accented note (2) or held from the step before (3). Repeats every `bars`
struct RGrid {
    bool on = false;                      // the cell plays this grid (else its preset, `pattern`)
    int bars = 1;
    std::vector<int> divs;                // per beat, every bar of the grid
    std::vector<uint8_t> steps;           // per step
    std::vector<std::vector<int>> shape;  // per step: the notes as steps up your voice's chord (from a figure you played); empty: `pick`
    int pick = 0;                         // 0 the chord, 1 its top note, 2 its bottom note, 3 up, 4 down, 5 broken, 6 your figure's shape
    int swing = 0;                        // 0..60: every second 8th (or 16th) later
    bool colour = true;                   // the new chord's colour notes (7ths, 9ths) join in; off: root, 3rd, 5th
    std::string name;                     // a preset's name, or yours
};
struct OrchCell { std::vector<int> players; int pattern = 0; RGrid grid; };   // players: the first leads, the others double (empty: not chosen)
struct Section {
    std::string name;
    int startBar = 0, endBar = 4; // [start, end)
    int idea = 0;
    std::string ownName;          // 1.75.1: your orchestration here (Magic piano): its name in Ideas ("Your orchestration", or yours); empty: the idea's
    bool ownAround = true;        // with the idea playing around it (and its extras: counter-lines, runs, percussion)
    std::vector<OrchCell> orch;   // 1.76 Orchestrate: per voice (Voice 1 first) who plays it here; empty: the idea plays your sketch
    std::map<int, int> orchSplit; // 1.80: an instrument on several voices here: 1 one track (divisi), 2 the tune on its second track; none: Batuta's (2 when one is the tune)
    std::map<int, int> orchOn;    // 1.80: the Mixer's switches where you orchestrated: 1 on (it plays its idea's part with your voices), 0 off
    int lead = -1;                // a lead idea on top (its melody and second voice replace the idea's own); -1: none
    int perc = -1;                // a percussion idea with it (its drums and timpani replace the idea's own); -1: none
    std::array<Cell, kParts> cells {};
    int build = 0;                // 0 off, 1 gentle, 2 strong: the section grows from its start to its end
    bool silent = false;          // 1.28: empty bars put in ("Silence"): the orchestra rests there, and the music around it plays as
                                  // if it weren't there. Until you put notes in it: then it plays like any section
    std::array<std::vector<PatStep>, kParts> pattern {};   // your patterns (empty: the idea's figure)
    // numbered variations of each instrument's figure (1-24; 0 = Batuta picks one), what you tried, locks
    std::array<int, kParts> var {};
    std::array<std::vector<int>, kParts> varTried {};
    std::array<bool, kParts> varLock {};
    std::array<int, kParts> patternBase {};                 // the lowest note of each pattern
    int transIn = 0;              // the transition into this section (Transition), 0: Batuta's own fills
    int transBars = 1;            // how many bars before the section it takes
    std::map<int, LineDyn> lineDyn;   // each line's dynamics here (by line), when you chose; else Plan::recDyn
    // 1.2 Flourish: decoration around your tune (runs, scales, sweeps, sparkle, trills, rips), section by section
    int flourish = -1;            // which (builtInFlourishes), -1: none
    int flourishBy = 0;           // played by: 0 the flourish's own, 1 strings, 2 woodwinds, 3 brass, 4 colours, 5 your choice (flourishParts)
    std::vector<int> flourishParts;
    int flourishWhere = -1;       // -1 the flourish's own; 0 into each phrase, 1 on the tune's long notes, 2 section starts, 3 all the time, 4 section ends
    // 1.2 the orchestrator's check: an instrument asked for two parts here, and what you chose (by part): 1 its rhythm part
    // moves whole to clashTo, 2 the lead's second voice moves whole to clashTo, 3 a second track, 4 the tune takes it, 5 leave it
    std::map<int, int> clashFix, clashTo;
    std::map<int, PercCell> percCells;   // 1.4.7: by percCatalog() index
    // 1.19: this section's own settings, over the song's (-1 / -2: as the song)
    int colourSec = -1;                  // the orchestra colour here (Colour), -1: the song's
    int ensembleSec = -2;                // the ensemble here: -2 the song's, -1 your own choice of players (partOnSec), or an ensemble
    std::array<bool, kParts> partOnSec {};   // who plays here when ensembleSec != -2
    float energySec = -1, densitySec = -1, regSec = -1, swingSec = -1;   // the knobs here, over the ideas' own
    bool tuneOff = false, rhythmOff = false;   // 1.61: an idea with its own tune (a full ensemble): its tune, or its rhythm (chords, bass, figures), taken off here
    bool ownSettings() const { return colourSec >= 0 || ensembleSec != -2 || energySec >= 0 || densitySec >= 0 || regSec >= 0 || swingSec >= 0; }
    std::map<int, IdeaTweak> mix;        // 1.9.4: this section's own balance, per idea (the Mixer): only here, not every section with the idea
    // 1.4.9: the percussion Batuta picked here itself, kept: changing the idea (its instruments, its sliders) doesn't
    // bring in other percussion. Empty and not kept: Batuta picks (again)
    bool percKept = false;
    std::array<float, 4> busDb {{0, 0, 0, 0}};   // 1.83: the Mixer's section faders, by group (0 Rhythm, 1 Melody, 2 Flourish, 3 Percussion): on top of everything else
    int groupOff = 0;             // 1.82.5: your groups switched off here by their lights (bits: 1 Rhythm, 2 Melody, 4 Flourish, 8 Percussion)
    bool hasGroup(int g) const { for (auto& c : cells) if (c.group == g) return true; return false; }
    std::vector<int> percPicked;
    // 1.72: half time (-1), as written (0) or double time (1): the section's rhythm (its idea's chords, bass, figures and,
    // with no percussion idea, its drums) and its percussion idea. The tune never changes speed
    int speed = 0, percSpeed = 0;
    int runScale = 0;             // 1.73: the notes of a run or glissando into this section (runScaleName): 0 the chord's scale
    int runBeats = 1;             // 1.73: how long it takes: 1 or 2 beats, 4 a bar
};
double speedFactor(int speed);                   // 1.72: -1 -> 2 (half time: everything twice as long), 1 -> 0.5, 0 -> 1
const char* speedName(int speed);                // "Half time", "As written", "Double time"
int partSpeed(const Section& s, int p);          // 1.72: the speed a part plays at in this section (-1, 0, 1); 0 for the tune's roles is the caller's
struct Clash { int section = -1, part = -1, kind = 0, to = -1; };   // kind 0: the rhythm and the tune; 1: the rhythm and the lead's second voice. to: the suggested instrument (-1: a second track)
enum class FlourishKind : int8_t { RushingScales = 0, WoodwindRuns, HarpGliss, Sparkle, Trills, BrassRips, Count };
struct Flourish { std::string name, says; FlourishKind kind; int where; int by; };
const std::vector<Flourish>& builtInFlourishes();
const char* flourishWhereName(int where);
const char* flourishByName(int by);
enum class Colour : int8_t { Balanced = 0, Warm, Bright, Dark, Transparent, Epic, Chamber, Count };
const char* colourName(Colour);
const char* colourSays(Colour);

struct Layer {
    std::string name, says;
    Role role = Role::Harmony;
    Figure figure = Figure::Sustain;
    Rate rate = Rate::Auto;
    std::vector<int> parts;
    int level = 2;                // 0 p .. 4 ff
    int octave = 0;
    Art art = Art::Auto;
    int var = 0;                  // the idea's own variation of its figure (0: none; e.g. a second voice in 6ths)
    int world = 0;                // a rhythm from music around the world (worldRhythm), on the figure's grid; 0: none
    int moveShape = 0;            // 1.69.1: a movement in the key: its own shape (0 the first; the numbered variations count on from it)
    bool fromLead = false;        // 1.2: a layer of a lead idea added on top of the section's idea (not saved)
    int src = -1;                 // 1.9.8: the idea it comes from in a section (its Mixer faders; not saved)
    bool asPlayed = false;        // 1.2 "As is": your notes in your rhythm (chords on your attacks, your bass line), one articulation
    int dblOct = 0;               // 1.2: doubled an octave above (1) or below (-1) as well, on the same instruments; 0 none
    float knobReg = -1, knobEnergy = -1, knobDensity = -1;   // 1.61: the knobs of the idea it comes from, on top of the section's idea (not saved; -1: the section's)
    std::vector<int> perc;        // 1.4.7: the percussion beyond the orchestra's own (percCatalog()) that plays this layer's figure
    std::vector<PatStep> pattern; // 1.81 Make it an idea: your figure, as steps on the chord (empty: the layer's figure)
    int patBase = 60, patBars = 1;   // where it sits (its lowest note when you played it), and how many bars before it repeats
};
struct Idea {
    std::string family, name, says;
    std::vector<Layer> layers;
    float energy = 0.5f, density = 0.5f, reg = 0.5f, swing = 0.0f;
    bool mine = false;
    std::string pack;             // the idea pack it belongs to ("": Batuta's main list)
    std::string meter;            // made for this time signature ("7/8"); "": any
    std::string group;            // its place in the funnel's second step ("": from its kind and figures)
    std::vector<std::string> uses;   // 1.67: what it scores (Underscore, Action...): yours, else read from the idea (ideaUses)
    int intensity = 0;            // 1.67: 1 (a whisper) to 5 (everything); 0: read from its energy and density
};
const std::vector<Idea>& builtInIdeas();
const std::vector<std::string>& ideaPacks();   // the packs that come with Batuta
std::vector<std::string> ideaFamilies();

// ---------------------------------------------------------------- shapes: dynamics inside the bar
// Batuta writes them on the mod wheel (CC1) like a conductor's marks.
enum class Shape : int8_t { Auto = -1, Flat = 0, Swell, Cresc, Dim, FpCresc, Sfz, Pulse, Count };
const char* shapeName(Shape);     // "Swell"
const char* shapeMark(Shape);     // "<>", "<", ">", "fp <", "sfz"
struct Shapes {
    int mode = 1;                 // 0 off, 1 auto, 2 more, 3 only mine
    std::array<bool, (size_t) Shape::Count> allow;
    float depth = 0.6f;           // 0..1
    bool cc11 = false;            // shape CC11 (expression) too
    Shapes() { allow.fill(true); allow[(size_t) Shape::Pulse] = false; allow[(size_t) Shape::Sfz] = false; allow[(size_t) Shape::FpCresc] = false; }   // 1.2: no sforzandos or fp unless you ask
};
// what you changed in one bar of one instrument (the close-up window)
struct ENote { double start = 0, len = 0.5; int pitch = 60, vel = 90; Art art = Art::Auto; };   // start from the bar's start
struct BarEdit {
    int part = 0, bar = 0;
    bool notes = false;           // the notes are yours (list replaces Batuta's)
    bool followsPart = false;     // 1.62: changed in the instrument's own part: where its idea now rests it, your notes wait (false: they always play)
    std::vector<ENote> list;
    Shape shape = Shape::Auto;    // your shape for the bar
    std::vector<std::pair<float, float>> cc;   // your mod wheel: (0..1 across the bar, value 0..1); empty = not drawn
    std::vector<std::pair<float, float>> vol;  // 1.82: your volume (the fader, CC7), drawn: as cc; empty = not drawn
    bool shapesMine = false;      // the shapes in this bar are yours (Plan::userShapes): Batuta adds none here
    // 1.29: the pianos' sustain pedal, yours in this bar: each press (beats from the bar's start: down, up). Mine with
    // no presses: no pedal here. Not mine: Batuta's (lifted and pressed again at each chord change)
    bool pedalMine = false;
    std::vector<std::pair<float, float>> pedal;
    // 1.71.3: the notes of its second track ("Violin I 2": the tune, where the instrument keeps the rhythm), not of the
    // instrument itself. Only notes: its mod wheel, shapes and pedal follow the instrument's
    bool second = false;
    bool empty() const { return !notes && shape == Shape::Auto && cc.empty() && vol.empty() && !shapesMine && !pedalMine; }
};

struct UserShape { int part = 0; double start = 0, end = 1; Shape kind = Shape::Swell; };   // a shape you placed, moved or resized
struct Plan {
    std::vector<Section> sections;
    Shapes shapes;
    std::vector<UserShape> userShapes;     // your shapes, anywhere (they can cross bar lines)
    std::vector<BarEdit> edits;            // bars you edited by hand (kept when the idea changes)
    // 1.82 SEND TO: notes of an instrument (or of your line) that another instrument plays too: the same line, or a harmony
    // of it (kind 0 the same, 1 a third above, 2 a third below, 3 a sixth below, 4 an octave below, 5 the chord note under
    // it). follows: they change when the source changes; else `notes` (its own copy, edited apart). move: the source stops
    struct Send { int fromPart = -1, fromLine = -1, to = -1, kind = 0; double t0 = 0, t1 = 0; bool follows = true, move = false;
                  int mode = 0;       // 1.84.6: onto an instrument that already plays there: 0 added to what it plays, 1 replaces it, 2 on its second track
                  int bar0 = -1, bar1 = -1;   // 1.84.6: the bars it covers [bar0, bar1) (for the second track)
                  bool all = false;   // 1.84.2: you picked every note it played from t0 to t1: it follows all it plays there (new notes too)
                  std::vector<std::pair<double, int>> picked;   // the notes you picked (their start, pitch); empty: all in t0..t1
                  std::vector<SNote> notes; };
    std::vector<Send> sends;
    const BarEdit* editAt(int part, int bar, bool second = false) const { for (auto& e : edits) if (e.part == part && e.bar == bar && e.second == second) return &e; return nullptr; }
    void setEdit(const BarEdit& e) {
        for (auto it = edits.begin(); it != edits.end(); ++it) if (it->part == e.part && it->bar == e.bar && it->second == e.second) { if (e.empty()) edits.erase(it); else *it = e; return; }
        if (!e.empty()) edits.push_back(e);
    }
    // ---- live: how the orchestra answers your keyboard
    Section live;                          // the LIVE column: its own idea and settings
    int liveFrom = -1;                     // 1.17: the section a try-out (PLAY IT) is built on: its Mixer balance, as it is now (-1: none)
    std::array<int, kParts> pan = [] { std::array<int, kParts> a {}; a.fill(-1); return a; }();
    float masterDb = 0;   // 1.25: the master volume of the sound Batuta plays (its instruments), in dB (-120: off)   // 1.23: each instrument's pan (CC10 0..127, 64 centre); -1: the library's own
    std::array<bool, kParts> joinLive {};  // 1.17: instruments you switched on while trying ideas: they play in the LIVE column (a job of their family) until you switch them off
    bool liveView = false;                 // 1.17: this plan is the LIVE column as one section (livePlan); not saved
    int liveFollow = -2;                   // while Logic is stopped: -2 the section at the cursor (1.2), -1 LIVE (the idea you pressed PLAY IT on), or a section
    bool liveFollowsSong = true;           // while Logic plays: the section under the playhead (false: liveFollow)
    int pedalUse = 1;                      // your sustain pedal, live: 0 off, 1 dynamics (a continuous, half-pedal one: up soft,
                                           // down loud, like the mod wheel), 2 a real sustain pedal for the pianos. The mod
                                           // wheel and an expression pedal (CC11) always shape the dynamics too.
    int liveWheel = 0;                     // your mod wheel, live: 0 dynamics, 1 build (players join as it rises), 2 both
    int liveWheelCC = 0;                   // 1.38: the dynamics of your wheel go out as 0 CC1 (dynamics), 1 CC11 (expression), 2 both
    int liveTarget = 2;                    // what you play live sounds on: 0 the whole orchestra, 1 the instruments of the
                                           // line you draw into, 2 the keyboard in two (below C4: bass and chords, C4 up: melody),
                                           // 3 one instrument (liveInstrument), exactly as you play,
                                           // 4 smart, following your hands (lowest note bass, highest lead, the rest chords)
    int splitLive = kMelodyFrom;           // the keyboard in two: from this key up the melody (Logic's C4 by default)
    int bassOct = 0, melOct = 0;           // live: the bass-and-chords zone and the melody zone moved by octaves (-2..2)
    float liveBuild = 1.0f;                // live: how many players join (0..1, the Build knob; the mod wheel can do it too)
    LineDyn recDyn = LineDyn::Both;
    bool openEnd = false;                  // a song you start from nothing: sections only where you add them (none at first,
                                           // and the bars after the last one stay silent); else the sections cover the song
    bool editsSecond = false;              // 1.71.3: (not saved) arranging a second track: its own edits replace the instrument's
    bool rhythmWins = false;               // (not saved) an instrument in both the rhythm and the lead idea keeps the rhythm:
                                           // its second track plays the lead   // the dynamics of a line where you recorded your mod wheel (REC menu)
    int countIn = 4;
    bool batutaPerc = false;               // 1.9.2: Batuta adds percussion and bass winds of its own (off: only what the ideas name)
    bool recAutoAlign = true;              // 1.9.1: a take that is late all through goes onto the beat (and REC learns by how much)
    int recEarlyMs = 0;                    // 1.2: takes moved earlier by this (on top of the sound card's round trip, which Batuta takes off itself)                       // 1.2 REC with Logic stopped: beats of click before Batuta plays and records (0: none)
    bool click = true;                     // 1.2: a click on Batuta's track while Batuta plays and records
    int crashHit = 100;                    // live: let go of your chord's lowest note and strike it again this hard (or harder)
                                           // and the cymbals crash (0: off)
    bool liveLatch = false;                // 1.9.7: let go of a chord and it keeps playing, until you play the next one (the tune still lets go)
    bool oneFinger = false;                // 1.9.7: one key in the chord zone plays the key's chord on it (the song's scale)
    int oneFingerKind = 0;                 // 1.69.2: its chords: 0 triads, 1 7th chords, 2 9th chords, 3 sus2, 4 sus4
    int blackKeys = 1;                     // 1.69.2: a key outside the scale: 0 the major chord on it, 1 a diminished passing chord into the next one up, 2 the next one's dominant 7th
    int whiteKeys = 0;                     // 1.13: your keys in the song's key: 0 off, 1 the white keys are its notes (C = its first), 2 each key to the nearest note of the key
    int liveTiming = 0;                    // a chord change on a moving figure: 0 follow tempo (its next step), 1 follow me (at once)
    int liveInstrument = 0;                // the part for liveTarget 3
    int liveVersion = 0;                   // 1.82.8: 0 the instrument as its sections have it; 1 small section, 2 first chair, 3 solo: only that version plays and records
    int switchKeys = -1;                   // the lowest key of an octave that switches LIVE, A, B... (-1 off)
    int fxKeys = -1;                       // 1.68: the lowest key of an octave that plays effects (hit, swell, riser...; -1 off)
    int varyEvery = 2;                     // a figure's variation develops every this many bars
    std::vector<int> favVars;              // your favourite variations in this song: figure * 100 + number
    double earlyLegato = 0.5;              // you write legato notes early (woodwinds, brass, strings), up to this many beats
                                           // (0.5: an 8th; 0 off): Batuta doesn't move your notes, and one that early before
                                           // an idea change is the new idea's note (its instrument, articulation, key switch)
    float humanize = 0.35f;                // 0..1: a few ms of spread and a little velocity life, like players
    int timingMs = 0;                      // every track a little early (-) or late (+)
    bool autoBalance = true;               // brass a bit softer, woodwinds a bit louder, so nobody covers the others
    bool phrases = true;                   // each phrase rises to its highest note and relaxes after
    bool carryWheel = true;                // 1.74: where your recorded wheel stops, Batuta carries on from your level
    bool magicRec = false;                 // 1.75: record as Magic piano (Smart, then the card on the take's bars); 1.76: Orchestrate
    // 1.76 ORCHESTRATE: your voices. Each note of your sketch (by its id) belongs to a voice; the sections say who plays
    // each voice (Section::orch). What you hear is built from the sketch every time: change anything, any time
    int orchVoices = 0;                    // how many voices (0: none yet)
    std::map<int, int> voiceOf;            // note id -> voice (0 = Voice 1, the top)
    std::map<int, int> voiceAlso;          // 1.83.5: a note two voices share: its second voice
    std::vector<int> voiceRole;            // what each voice is (LineRole as int): the tune, harmony, the bass
    bool fills = true;                     // into a much bigger section: a cymbal swell, timpani roll or run
    bool ritExport = true;                 // exported MIDI slows a little at the end
    bool exportSwitches = true;            // exported MIDI carries the articulation changes (key switches, CC, program)
    bool yourRhythm = true;                // your chord line moves in short notes (staccato, pizzicato): the harmony keeps your rhythm
    bool restWhereIRest = false;           // 1.71: where you lift your hands for a beat or more (no chord, pad or bass note held), the
                                           // harmony, pads and bass rest too (off: as before; nothing else reads it)
    std::map<int, int> barIdea;            // a bar with its own idea on top of its section's
    Colour colour = Colour::Balanced;
    std::array<bool, kParts> partOn;       // switched off: never plays
    int ensemble = 0;                      // the ensemble picked in Orchestra (ensembles()), -1: your own choice of parts
    std::map<int, IdeaTweak> tweaks;       // your changes to an idea (by idea index)
    std::map<int, float> flourishDb;       // 1.2 Mixer: each flourish's volume in dB (by flourish), 0: untouched
    std::vector<Idea> mine;                // your own ideas (index = built-ins + i)
    // ---- 1.1
    int ending = 0;                        // how the song ends (Ending), 0: as written
    std::array<bool, kParts> byPhrase;     // articulations chosen by phrase (false: note by note)
    std::array<int, kParts> divisi {};     // strings: at most this many notes at once (2, 3), the rest go to sections with room; 0 off;
                                           // 1 (1.2) your library divides: the track gets whole chords and Batuta sends its auto-divisi CC
    float cmBusy = 0.5f;                   // countermelodies: how busy (0 calm .. 1 busy)
    bool cmContrary = true, cmGaps = true; // they move against the tune; they move where it holds
    std::map<std::string, bool> packsOn;   // idea packs shown in the list (missing: shown)
    Plan() { partOn.fill(true); for (int p = kParts182; p < kParts; ++p) partOn[(size_t) p] = false; byPhrase.fill(true); }   // 1.82: the new instruments: off until you switch them on
    void allOn() { partOn.fill(true); for (int p = kParts182; p < kParts; ++p) partOn[(size_t) p] = false; }
};

// ---------------------------------------------------------------- outputs and maps
enum class SwitchBy : int8_t { KeySwitch = 0, CC, Program, Channel, None, Note };   // Note: each articulation is its own key (drums)
const char* switchByName(SwitchBy);
struct ArtMap {
    std::string id, company, library, instrument;   // id: "ni-symphony-strings-violins"
    SwitchBy by = SwitchBy::KeySwitch;
    int cc = 32;                                    // the controller, for SwitchBy::CC
    std::array<int, (size_t) Art::Count> value;     // key, CC value, program or channel; -1 = not in this library
    std::array<int, (size_t) Art::Count> vel;       // the key switch's velocity (some libraries switch by velocity too)
    std::array<int, (size_t) Art::Count> value2;    // a second key switch sent with it (e.g. legato on / off), -1 = none
    std::array<int, (size_t) Art::Count> vel2;
    bool mine = false, builtIn = true;
    std::string note;                               // shown under the map ("check with TEST IT")
    // ---- timing: each articulation is sent a little early so it sounds on time
    std::array<int, (size_t) Art::Count> earlyMs;
    int firstEarlyMs = -1;                          // the first note of a legato phrase (-1: like Sustain)
    struct Zone { int upTo = 127; int earlyMs = 0; std::string name; };
    std::vector<Zone> legatoZones;                  // legato speed by velocity (e.g. 1-19 portamento, 20-64 slow...)
    int overlapMs = 40;                             // legato notes overlap this much so the library hears the connection
    int trackMs = 0;                                // the whole track a little early (-) or late (+), on top of each articulation's timing
    int ccLow = 0, ccHigh = 127;                    // where this library's mod wheel is useful: below it it's silent, above it it blasts
    float trim = 0;                                 // louder (+) or softer (-) than other libraries at the same marking (-0.3..0.3)
    bool legatoVelFromSketch = true;                // legato notes keep your sketch's velocity (it picks the transition)
    bool shortsByVelocity = true;                   // short notes: loudness in the velocity, not the mod wheel
    std::string checked;                            // where the preset comes from
    // ---- phrase libraries (Sonokinetic and similar): you play the chord, the library plays the phrase
    bool phrase = false;
    int chordLow = 36, chordHigh = 56;              // where the chord is played (Ostinato Strings: C1-G#2)
    int patternLow = -1, patternHigh = -1;          // pattern keys held with it (-1: none)
    // ---- 1.2: the library's own controls, by CC (-1: not in this library). Batuta sets them from the music
    int speedCC = -1, speedSlow = 0, speedFast = 127;   // legato speed: slow for long lines, fast for quick runs
    int legatoCC = -1, legatoOff = 0, legatoOn = 127;   // legato on / off, when sustain and legato share one articulation slot
    int divisiCC = -1, divisiOff = 0, divisiOn = 127;   // the library's auto-divisi
    int divisiMode = 0;                                  // 0 Batuta decides (on for chords, off for lines), 1 always on, 2 always off
    ArtMap() { value.fill(-1); vel.fill(100); value2.fill(-1); vel2.fill(100); earlyMs.fill(0); }
};
struct Output {
    std::string track;        // the Logic track's name
    int part = 0;             // which part it plays
    std::string mapId;        // "" = plain notes
    bool mute = false, solo = false;
    bool retired = false;     // 1.69.4: a bass wind's old percussion-section output (its settings moved to 25, 26): kept so the others keep their numbers, never shown or played
    std::array<int, 3> drumNotes {{-1, -1, -1}};   // drums: your notes instead of the General MIDI ones
    int maxVel = 0;           // the loudest velocity it sends (0: 100 for pianos, which sound harsh when hit too hard; 127 for the rest)
    bool timingSet = false; int timingMs = 0;    // your timing for this track (else the library's)
    bool calSet = false; int ccLow = 0, ccHigh = 127; float trim = 0;   // your calibration (else the library's)
    // ---- 1.4: more outputs than the 24 (Doc::extra): another version of an instrument, or a percussion instrument
    int version = 0;          // 0 the instrument's own output; 1 small section, 2 first chair, 3 solo (`part` is the instrument)
    int perc = -1;            // a percussion instrument (percCatalog()); -1: none
    bool linkedEver = false;  // a Batuta Link has played it (saved): Batuta counts on it being there
    int mix = 0;              // 1.5: played inside Batuta, the audio output it comes out of: 0 the main one (1-2), 1..15 the others (3-4...)
    // 1.15: the library's own keys. A xylophone (a celesta, a glockenspiel...) can sit an octave apart from one company to
    // another: move every note by octaves, and keep them between the lowest and highest key it has (by octaves, so the
    // music stays the same notes)
    int octShift = 0;         // -2..+2 octaves
    int lowNote = -1, highNote = -1;   // -1: the instrument's own range
    // 1.69.9: where your library puts the instrument. The instrument's range is always the same, but one library has the
    // violins' lowest note an octave lower or higher than another: the lowest (or highest) key you choose in Backstage
    // moves every note by that many octaves (to the nearest octave of the instrument's own lowest / highest note), and
    // the octave menu, when you choose one, wins
    int libOctaves() const {
        if (octShift != 0) return octShift;
        if (perc >= 0 || part < 0 || part >= kParts) return 0;
        const auto& d = bt::part(part);
        if (d.family == Family::Drums) return octShift;   // drums: their keys are chosen one by one (Notes it plays)
        // 1.69.14: only a whole octave (or two) away, give or take a couple of keys, is the library's own octave; anything
        // else is the range your library has (it folds notes into it, as before 1.69.9). With both keys set, they must say
        // the same octave. 1.69.9 rounded any 6 keys or more to an octave: a horn or trombone range you set moved the part
        auto oct = [] (int diff) { const int k = diff >= 0 ? (diff + 6) / 12 : -((-diff + 6) / 12); return k != 0 && std::abs(diff - 12 * k) <= 2 ? k : 0; };
        const int kl = lowNote >= 0 ? oct(lowNote - d.low) : 0, kh = highNote >= 0 ? oct(highNote - d.high) : 0;
        if (lowNote >= 0 && highNote >= 0) return kl == kh ? std::clamp(kl, -3, 3) : 0;
        return std::clamp(lowNote >= 0 ? kl : kh, -3, 3);
    }
    int fitNote(int n) const {
        n += 12 * libOctaves();
        const int lo = lowNote >= 0 ? lowNote : 0, hi = highNote >= 0 ? highNote : 127;
        if (hi - lo >= 11) { while (n < lo) n += 12; while (n > hi) n -= 12; }
        return n < 0 ? 0 : n > 127 ? 127 : n;
    }
    bool rangeSet() const { return octShift != 0 || lowNote >= 0 || highNote >= 0; }
};
constexpr int kMixOuts = 16;                // 1.5: Batuta's audio outputs (Logic: Multi-Output, 16 stereo)
// 1.4: the versions of an instrument
constexpr int kVersions = 4;                // 0 ensemble, 1 small section, 2 first chair, 3 solo
const char* versionName(int v);             // "Ensemble", "Small section", "First chair", "Solo"
const char* versionLetter(int v);           // "", "a", "b", "c" (Link 3a)
// ---- 1.4: the percussion section beyond the orchestra's own (timpani, glockenspiel, drums, cymbals, toms):
// the Symphony Series Percussion list. Each one is its own output (its own Logic track); Batuta writes for every one
// you switch on, and one with no library is simply silent.
enum class PercGroup : int8_t { Tuned, Drums, Cymbals, Metal, Wood, Winds, Count };   // Winds (1.4.2): the bass woodwinds (bass clarinet, contrabassoon)
const char* percGroupName(PercGroup);
struct PercDef {
    const char* id; const char* name; uint32_t colour;
    PercGroup group;
    bool tuned;                   // plays pitches (xylophone...); else keys
    int low, high;                // tuned: its range
    std::array<int, 3> keys;      // untuned: the keys it plays (General MIDI where there is one): normal, the other sound, a roll / effect
    int kind;                     // what Batuta writes for it (Perc.cpp)
};
const std::vector<PercDef>& percCatalog();
inline bool percIsWind(int k) { return k >= 0 && k < (int) percCatalog().size() && percCatalog()[(size_t) k].group == PercGroup::Winds; }
constexpr int kPercItem = 10000;   // 1.9.1: in scoreOrder(), a percussion-section instrument is kPercItem + its percCatalog() index
std::vector<int> scoreOrder(const std::vector<int>& parts, const std::vector<int>& perc);   // 1.84.3: in Backstage's order
double backstageRank(int p);              // 1.84.3: Backstage's order: keys and harp, strings, brass, woodwinds, choir, percussion A to Z
int backstageGroup(int p);                // 0 keys and harp ... 5 percussion
const char* backstageGroupName(int g);
std::vector<int> backstageParts();        // every instrument in that order
// 1.9.2: who plays a percussion instrument that has no library of its own in Logic: the glockenspiel (tuned), the
// snare or toms (drums), the cymbals (cymbals and gongs); -1: none (it stays silent until you give it one)
int percStandIn(int perc);

// ---------------------------------------------------------------- expression
struct PartExpr {
    float follow = 1.0f;      // 0..1 how closely it follows the master
    float offset = 0.0f;      // -0.5..0.5 louder / softer
    float smooth = 0.0f;      // 0..1
    std::vector<float> own;   // its own curve (same points as the master); empty = from the master
    bool velocity = true;     // velocity follows the curve too
    float floor = 0.0f, ceiling = 1.0f;   // never softer / louder than this (the curve is fitted between them)
};
// 1.9.5: Up/down, Intensity and Depth on a stretch of the song only (the bars you picked, or a section), on one
// curve (-1 every curve) or one track (-1 every track)
struct ExprAdjust { double from = 0, to = 0; int curve = -1, part = -1; float offset = 0, intensity = 1, depth = -1; };
struct Expression {
    bool on = true;
    int ccMode = 0;           // 0 CC1, 1 CC11, 2 both (1.2: CC1 by default: Both sent the same curve twice)
    int pointsPerBeat = 8;    // 1.22: 32nd notes (was 2: an 8th note, too coarse to make one note stand out)
    // 1.2: two curves, by the job: `master` is the RHYTHM curve (chords, figures, bass, pads, percussion) and
    // `melody` the MELODY curve (the tune, its second voice, counter-lines, the flourish). In each section an
    // instrument follows the curve of what it plays there. The two are independent: an empty melody curve is flat, `gap`
    // above the rhythm curve's starting level (the rhythm can build under a tune that stays).
    std::vector<float> master;
    std::vector<float> melody;
    std::vector<float> flourish;   // 1.2: the FLOURISH curve (runs, sweeps, sparkle); empty: it follows the melody curve
    std::vector<float> perc;       // 1.9.6: the PERCUSSION curve (the drums, the timpani, the percussion section); empty: it follows the rhythm curve
    float gap = 0.12f;
    std::array<PartExpr, kParts> parts {};
    float offset = 0;         // the whole curve up (+) or down (-), every track
    float intensity = 1;      // how far it moves: 0 flat .. 1 as drawn .. 2 twice as much
    std::vector<ExprAdjust> adjusts;   // 1.9.5: the knobs, on what you picked (later ones win)
    const ExprAdjust* adjustAt(double beat, int curve, int part) const;
    ExprAdjust& adjustFor(double from, double to, int curve, int part);   // that stretch's own (made if new)
    float shownAt(float v, double beat, int curve, int part) const;      // the global knobs and that stretch's, on a curve value
    float unshownAt(float v, double beat, int curve, int part) const;    // and back (what the pencil writes)
    float at(int part, double beat, int curve = 0) const;   // 0..1 (the track's own curve, or the one it follows: 0 rhythm, 1 melody, 2 flourish, 3 percussion)
    float masterAt(double beat) const;   // the rhythm curve
    float melodyAt(double beat) const;   // the melody curve
    float flourishAt(double beat) const; // the flourish curve (the melody's until you draw it)
    float percAt(double beat) const;     // 1.9.6: the percussion curve (the rhythm's until you draw it)
    float curveAt(int curve, double beat) const;   // 0 rhythm, 1 melody, 2 flourish, 3 percussion
    std::vector<float>& curveVec(int curve) { return curve == 3 ? perc : curve == 2 ? flourish : curve == 1 ? melody : master; }
    void fit(double lengthBeats);            // resize to the song
    void setResolution(int ppb);             // 1.22: every curve to `ppb` points a beat (older songs: 2), same shape
};

// ---------------------------------------------------------------- the whole document
struct Doc {
    Song song;
    Plan plan;
    std::array<Output, kParts> outputs;
    // second tracks: a copy of an output's Logic track (Batuta Link channels 25-32) plays that instrument's lead where
    // it is in both the section's rhythm idea and its lead; the output itself keeps the rhythm. -1: free
    std::array<int, kDupTracks> dupOf {{-1, -1, -1, -1, -1, -1, -1, -1}};
    Expression expr;
    int transposed = 0;       // semitones, shown in the song strip
    std::array<int, 2> freeKind {{0, 1}};   // what the two free slots are (freeChoices())
    // ---- 1.4: outputs after the 24: versions of instruments and percussion, in the order you see them (Batuta Link
    // channels 25 and up). Their index as an output is kParts + their place here.
    std::vector<Output> extra;
    // what can sound (not saved: Batuta works it out from the Links): one flag per output (0..kParts-1, then `extra`);
    // empty: everything. Lines meant for an instrument that can't sound go to one that can.
    std::vector<char> avail;
    std::vector<int> outRemap;   // 1.69.4: not saved: loading an older song, each old output number's new one (-1: none), for what was loaded inside Batuta
    bool available(int output) const { return avail.empty() || output < 0 || output >= (int) avail.size() || avail[(size_t) output] != 0; }
};
// 1.4: every output, the 24 and the extra ones
constexpr int kMaxExtra = 64;
inline int outputCount(const Doc& d) { return kParts + (int) d.extra.size(); }
inline const Output& outputAt(const Doc& d, int o) { return o < kParts ? d.outputs[(size_t) std::max(0, o)] : d.extra[(size_t) (o - kParts)]; }
inline Output& outputAt(Doc& d, int o) { return o < kParts ? d.outputs[(size_t) std::max(0, o)] : d.extra[(size_t) (o - kParts)]; }
int versionOutput(const Doc&, int part, int version);   // the output of that version of an instrument (-1: none); version 0: its own
int percOutput(const Doc&, int perc);                   // the output of a percussion instrument (-1: not switched on)
// 1.9.2: the output that stands in for it now (its own has never played; the stand-in has), or -1
int percStandInOutput(const Doc&, int perc);
// which version plays an instrument in a section: your choice (Cell.players), else the colour's (Chamber and Transparent:
// a solo player for the lines, a small section for the rest, when you have them), and only versions that can sound
int playersFor(const Doc&, int section, int part);       // 0..3
int versionsPlaying(const Doc& d, int section, int part);   // 1.40: bit v set for each version that plays it there (doubling included)
std::vector<int> outputsOfPart(const Doc&, int part);    // 1.23: an instrument's own output and its versions' (small section, first chair, solo)
void muteInstrument(Doc&, int part, bool on);            // 1.23: the Mixer's M and S: the instrument, every version of it
void soloInstrument(Doc&, int part, bool on);
bool instrumentMuted(const Doc&, int part);
bool instrumentSoloed(const Doc&, int part);
int seatingPan(int part);                                 // 1.23: classic orchestra seating (CC10)
std::string outputLabel(const Doc&, int output);         // "3", "3a", "25"
std::vector<int> outputOrder(const Doc&);                 // every output in the order you see them (and the Logic template's):
                                                          // by family, each instrument with its versions under it, the percussion together
enum class OutGroup : int8_t { Strings, Brass, Woodwinds, Percussion, Keys, Choir, Count };   // 1.69.5: Choir: the second free slot on its own (named as you set it)
OutGroup outputGroup(const Doc&, int output);
const char* outGroupName(OutGroup);
std::string templateTrackName(const Doc&, int output);    // "03a Violin I Solo": the number first, so Logic shows it
Doc defaultDoc();
const std::array<int, kParts>& defaultOutputOrder();   // output n plays this part (new songs)
void setDefaultOutputs(Doc&);
int outputOfPart(const Doc&, int part);                 // the first output that plays it (-1: none)
Doc emptyDoc(const std::string& title, double bpm, int num, int den, int bars);   // a new song: nothing written yet, one section             // the test song, its sections, 16 outputs
const std::vector<std::string>& demoNames();   // the demo songs (0 = the test song)
Doc demoDoc(int which);
Song testSong();

} // namespace bt
