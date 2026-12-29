// Harmony: reads what was played (key, mode, key changes, chords) and builds
// new parts from it (a second voice, a pad, a counter-melody, 4-part harmony,
// a bass line), with reharmonisation and harmonic colours.
//
// Everything works on a bar grid (tempo + time signature, bar 1 at t = 0).
// Chords live in "slots": two per bar in 4/4, 6/8, 12/8; one per bar otherwise.
#pragma once
#include "Types.h"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace orch {

// ---------------------------------------------------------------- scales
struct ModeInfo {
    std::string name;          // "Dorian", "Phrygian dominant"
    std::string family;        // "Church modes", "Harmonic minor", ...
    std::string character;     // one line, for the UI
    std::vector<int> steps;    // pitch classes above the tonic, 0 first
    float prior;               // how common it is
    int colourStep;            // the note that gives the mode away (-1 = none)
};
const std::vector<ModeInfo>& modeLibrary();
const std::vector<std::string>& modeFamilies();
int findMode(const std::string& name);              // -1 if unknown
bool modeContains(int mode, int tonic, int pc);
bool prefersFlats(int tonic, int mode);
std::string pcName(int pc, bool flats);
std::string keyLabel(int tonic, int mode);          // "D Dorian", "A minor", "B♭ Lydian"

// ---------------------------------------------------------------- grid
// Tempo and time signature, with later time signatures bar by bar.
// bar 0 starts at t = 0. Beats follow the denominator (a quarter in 4/4, an eighth in 6/8).
struct Grid {
    double bpm = 120; int num = 4, den = 4;          // the first bar's time signature
    std::vector<MeterChange> changes;                // later ones, sorted by bar
    int numAt(int bar) const;
    int denAt(int bar) const;
    double beatSecAt(int bar) const { int d = denAt(bar); return 60.0 / (bpm > 1 ? bpm : 1) * 4.0 / (d > 0 ? d : 4); }
    double barSecAt(int bar) const { return beatSecAt(bar) * std::max(1, numAt(bar)); }
    double barStart(int bar) const;                  // seconds; bars past the end keep the last signature
    int barAt(double t) const;                       // floor; negative t = bar 0
    // the first bar's (kept for code that thinks in one meter)
    double beatSec() const { return beatSecAt(0); }
    double barSec() const { return barSecAt(0); }
    // chords per bar when nothing else is chosen: two in 4/4, 6/8, 8/8, 12/8, one otherwise
    int defaultSlots(int bar) const { int n = numAt(bar); return (n == 4 || n == 6 || n == 12 || n == 8) ? 2 : 1; }
    int slotsPerBar() const { return defaultSlots(0); }
    double slotSec() const { return barSec() / slotsPerBar(); }
};

// How often the chords change, chosen per bar. Auto = the default above.
enum class ChordRhythm { Auto = 0, TwoBars, OneBar, TwoPerBar, EveryBeat };
const char* rhythmLabel(ChordRhythm);

// ---------------------------------------------------------------- chords
struct ChordType {
    std::string id, suffix;       // "m7", "m7" ; suffix is what follows the root name
    std::vector<int> iv;          // intervals above the root
    int family;                   // 0 major, 1 minor, 2 dominant, 3 suspended, 4 diminished, 5 augmented
};
const std::vector<ChordType>& chordTypes();
int chordTypeIndex(const std::string& id);

struct Chord {
    int root = -1, type = 0, bass = -1;   // pitch classes; bass -1 = the root
    bool valid() const { return root >= 0; }
    bool operator==(const Chord& o) const { return root == o.root && type == o.type && bassPc() == o.bassPc(); }
    bool operator!=(const Chord& o) const { return !(*this == o); }
    int bassPc() const { return bass >= 0 ? bass : root; }
};
std::vector<int> chordPcs(const Chord&);
std::string chordName(const Chord&, bool flats);
std::string romanNumeral(const Chord&, int tonic, int mode);
Chord makeChord(int root, const std::string& typeId, int bass = -1);

// ---------------------------------------------------------------- analysis
struct KeySection {
    int startBar = 0, endBar = 0;         // [start, end)
    int tonic = 0, mode = 0;
    float confidence = 0;                 // 0..1
    int runnerTonic = -1, runnerMode = -1; float runnerConfidence = 0;
    int runner2Tonic = -1, runner2Mode = -1; float runner2Confidence = 0;
    std::string pivot;                    // into this section: "C: ♭VII = II"
    int pivotSlot = -1;
    bool userSet = false;
};

struct ChordSlot {
    double start = 0, end = 0;
    int bar = 0, index = 0;               // index in the bar
    bool tied = false;                    // "every 2 bars": holds the chord of the slot before
    Chord detected;                       // what was played (or implied by the melody)
    Chord chord;                          // after reharmonisation and colour
    bool changed = false;                 // chord != detected
    bool empty = false;                   // nothing sounding
    float confidence = 0;
    std::string roman, function;          // "IV7", "borrowed from D major", "V7/ii"
    bool borrowed = false;
};

struct HarmonyEdits {
    std::map<int, Chord> chords;          // slot index -> chosen chord
    std::vector<KeySection> keys;         // non-empty: the key map as set by hand
    std::map<int, ChordRhythm> rhythm;    // bar -> how often its chords change (missing = Auto)
    std::map<int, std::vector<int>> split;   // bar -> chord lengths in half beats (overrides rhythm): {6, 2} = dotted half + quarter in 4/4
    std::map<long, Chord> chordsAt;       // a chord for the slot that starts at this time (ms); set when chords are split or dragged
    std::map<int, Chord> written;         // slot -> the chord bars added by Continue were written on (read as played)
    int bars = 0;                         // at least this many bars (bars added by Continue)
    bool impliedLead = false;             // 1.58: no tune line: `lead` is only the top of your chords (a chord tone, not a decoration)
};

enum class HarmonicColour { None = 0, Bright, Dark, Warm, Tense, Open, Lush };
const char* colourLabel(HarmonicColour);
const char* colourHint(HarmonicColour);

struct HarmonyAnalysis {
    Grid grid;
    int bars = 0;
    std::vector<KeySection> keys;
    std::vector<ChordSlot> slots;
    const KeySection* keyAtBar(int bar) const;
    const KeySection* keyAt(double t) const;
    int slotAt(double t) const;
    bool flats(int bar) const;
};

// notes: the transcription (any voices). lead: the melody line (fit checks).
// colour: for the whole piece; slotColour: chords with a colour of their own (None there = plain).
HarmonyAnalysis analyseHarmony(const std::vector<Note>& notes, const std::vector<Note>& lead, const Grid& g,
                               const HarmonyEdits& edits = {}, HarmonicColour colour = HarmonicColour::None,
                               const std::map<int, HarmonicColour>& slotColour = {});

// ---------------------------------------------------------------- reharmonisation
struct Suggestion {
    Chord chord;
    std::string name, roman, category, description;
    float boldness = 0;     // 0 subtle .. 1 bold
    float fit = 0;          // how well the melody sits on it, 0..1
};
// Every suggestion fits the melody in that slot. Sorted from subtle to bold.
std::vector<Suggestion> suggestChords(const HarmonyAnalysis&, int slot, const std::vector<Note>& lead);
// Chooses a chord for every slot in [from, to] at about this boldness (0..1).
// Slots with nothing that fits keep their chord.
std::map<int, Chord> autoReharmonise(const HarmonyAnalysis&, int from, int to, float boldness, const std::vector<Note>& lead);
// How well a melody sits on a chord, 0..1; negative = an avoid note on a strong beat.
float melodyFit(const Chord&, const std::vector<Note>& lead, double start, double end, double beatSec);

// ---------------------------------------------------------------- new parts
enum class LeadChoice { Top = 0, Middle, Bass, Voice2 };
enum class Voicing { Close = 0, Open, Drop2, Drop3, Spread };

struct HarmonySettings {
    LeadChoice lead = LeadChoice::Top;
    int leadOctave = 0;
    Voicing voicing = Voicing::Drop2;
    bool secondVoice = false, pad = false, counter = false, fourPart = false, bassLine = false;
    int secondInterval = 3;          // the second voice: 2nds, 3rds, 4ths, 5ths, 6ths or 8 (octaves), inside the mode
    bool secondAbove = false;        // above the lead instead of below
    std::map<int, std::pair<int, bool>> secondSlots;   // chords with their own interval (interval, above)
    std::map<int, HarmonicColour> slotColour;          // chords with their own harmonic colour
    std::set<int> mutedBars;                           // bars left silent in every part
    std::map<std::string, std::pair<int, int>> ranges; // an added part kept inside these MIDI notes (key: instrument)
    // a part switched on (true) or off (false) for single chords, over its whole-piece switch.
    // Keys: "harmony", "pad", "counter", "fourpart", "bassline"; inner keys: chord slots.
    std::map<std::string, std::map<int, bool>> partSlots;
    // parts you edited by hand: these notes replace what Sonotation would write (key: the part's instrument id)
    std::map<std::string, std::vector<Note>> frozen;
    HarmonicColour colour = HarmonicColour::None;
    HarmonyEdits edits;
};

// Is this added part playing anywhere (its switch, or any chord where it's switched on)?
bool partWanted(const HarmonySettings&, const std::string& key);
bool partFlag(const HarmonySettings&, const std::string& key);   // the whole-piece switch
std::string partKey(const std::string& instrument);              // "alto" -> "fourpart", "lead" -> ""

// The played line chosen as the lead (voice indices from the splitter, 0 = top).
int leadVoiceIndex(LeadChoice, int voices);

// Parts in Sonotation's output: the lead, your other played lines, then the
// added parts that are switched on. Played lines in reharmonised slots give
// way to the pad (and the bass line) so nothing clashes with the new chord.
std::vector<Part> buildHarmonyParts(const HarmonyAnalysis&, const std::vector<Note>& voiced, int voices,
                                    const HarmonySettings&, std::vector<std::string>* notes = nullptr);

// Pad voicing for one chord: MIDI notes, low to high, top note at or below `ceiling`.
std::vector<int> voiceChord(const Chord&, Voicing, int ceiling, const std::vector<int>& previous, bool hasBass);

// ---------------------------------------------------------------- whole-piece edits
// Slot-keyed settings follow the music when the slots move (a new time signature or chord
// rhythm): each moves to the slot that now holds its start time.
void remapSlots(const HarmonyAnalysis& before, const HarmonyAnalysis& after, HarmonySettings&);

// Moves a pitch into another key. Same mode: a plain shift. Another mode with as many notes:
// each scale degree goes to the same degree (D Dorian -> D minor moves B to B♭); notes outside
// the scale shift with their neighbour.
int transposePitch(int pitch, int fromTonic, int fromMode, int toTonic, int toMode);
// The shift for the key change: the nearest way, -6..+5 semitones.
int transposeShift(int fromTonic, int toTonic);

// The chord to fill part of a split chord with, leading into `next`.
enum class PassKind { Hold = 0, Step, Dominant, Diminished, Suspended, Tritone };
const char* passLabel(PassKind);
Chord passingChord(const HarmonyAnalysis&, int slot, const Chord& current, const Chord& next, PassKind);

// ---------------------------------------------------------------- continue
enum class Ending { Cadence = 0, Open, Turnaround };
struct ContinueOptions {
    std::map<int, Chord> fixed;   // new slot -> a chord you chose for it (the walk goes around it)
    int bars = 4;
    Ending ending = Ending::Cadence;
    float surprise = 0.3f;        // 0 familiar .. 1 surprising
    unsigned seed = 1;            // "try others"
};
struct ContinuePlan {
    int firstBar = 0, bars = 0;
    std::vector<ChordSlot> slots;             // the new chords (start/end/bar filled)
    std::vector<Note> notes;                  // your accompaniment lines carried on (lockedVoice set)
    std::vector<std::string> lines;           // "Bass: keeps its rhythm" for the card
    std::string keyName;
};
// New bars after the last: chords that make sense in the last section's key, and each
// of your played lines (not the lead) continuing its pattern on them. No melody.
ContinuePlan planContinue(const HarmonyAnalysis&, const std::vector<Note>& voiced, int voices, int leadVoice,
                          const ContinueOptions&);

// For the MIDI file: key signatures and chord-name markers.
struct KeySignatureEvent { double time; int sharps; bool minor; };
struct MarkerEvent { double time; std::string text; };
void harmonyMeta(const HarmonyAnalysis&, std::vector<KeySignatureEvent>&, std::vector<MarkerEvent>&);

} // namespace orch
