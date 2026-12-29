// Orchestration by rules, not by copying lines.
//
// The voice splitter turns what you played into lines: the top line is the
// melody, the lowest is the bass, the ones in between are the harmony. The
// arranger then decides, for every instrument you've switched on, which line it
// plays, in which octave, and whether it rests, following standard
// orchestration practice:
//
//  * Roles: one instrument carries each line; others may double it in unison
//    or at the octave (flutes and piccolo above the violins, basses an octave
//    below the cellos).
//  * Colour: presets that change which families carry the melody, how much is
//    doubled, and in which octave (warm, bright, dark, transparent, epic,
//    chamber).
//  * Spacing: wide intervals at the bottom, close at the top (the harmonic
//    series), with the low-interval limits respected so low chords don't turn
//    to mud. Close / open voicing can be forced.
//  * Range: each instrument stays inside its range (yours, if you changed it),
//    preferring its comfortable register over its extremes.
#pragma once
#include "Types.h"
#include <string>
#include <vector>

namespace orch {

enum class Family { Strings, Woodwinds, Brass, Keys, Percussion, Voices, Other };

struct InstrumentInfo {
    std::string id, label;
    int lowest, highest;          // full sounding range (MIDI)
    int comfortLow, comfortHigh;  // where it sounds best
    Family family;
    bool chords;                  // can play full chords (piano, harp, organ...)
};
const InstrumentInfo* instrumentInfo(const std::string& id);
const std::vector<InstrumentInfo>& allInstruments();

// One chair in the ensemble: an instrument, whether it plays, and its range.
struct Seat {
    std::string id;               // unique within the ensemble: "violin1"
    std::string instrument;       // "violin"
    std::string label;            // "Violin I"
    bool enabled = true;
    int lowest = -1, highest = -1;   // -1 = the instrument's own range
};
// Presets: strings, quartet, chamber, woodwinds, brass, choir, orchestra,
// or any single instrument id. Seats that are usually silent in a preset
// (piccolo, contrabassoon...) are included but switched off.
std::vector<Seat> ensembleSeats(const std::string& preset);
bool isEnsemblePreset(const std::string& preset);

enum class Colour { Balanced, Warm, Bright, Dark, Transparent, Epic, Chamber };
enum class Spacing { Auto, Close, Open };
const char* colourName(Colour);
const char* colourDescription(Colour);

enum class Role { Melody = 0, Harmony = 1, Bass = 2, Chords = 3 };

struct ArrangeSettings {
    std::vector<Seat> seats;
    Colour colour = Colour::Balanced;
    Spacing spacing = Spacing::Auto;
    bool keepChords = false;      // chord instruments (piano, harp) get the full chords
};

struct ArrangeReport {
    int voices = 0, spacingMoves = 0, lowIntervalFixes = 0, resting = 0;
    int tonic = -1; bool minor = false;          // detected key
    int parallelOctavesRemoved = 0, leadingToneFixes = 0, parallelFifths = 0;
    std::vector<std::string> notes;
};

// How many lines the voice splitter should find for these settings.
int linesNeeded(const ArrangeSettings& s, bool monoInput);

// Voicing rules applied to the split lines (voice 0 = melody, voices-1 = bass).
void applySpacing(std::vector<Note>& voiced, int voices, Spacing spacing, ArrangeReport* rep);

// Key of the piece: Krumhansl-Schmuckler profiles against the pitch-class weight of the notes.
struct KeyGuess { int tonic = 0; bool minor = false; float strength = 0; };
KeyGuess detectKey(const std::vector<Note>& notes);
const char* keyName(int tonic, bool minor);

// Voice leading, as taught: no parallel octaves or unisons between two
// independent lines, no doubled leading tone. Both are fixed by letting the
// inner voice rest on that note (your harmony is never changed). Parallel
// fifths can't be removed without changing what you played, so they're counted.
void checkVoiceLeading(std::vector<Note>& voiced, int voices, ArrangeReport* rep);

// voiced: notes with voice indices from the splitter (or all voice 0 for a single line).
// allNotes: the unsplit notes (for chord instruments with keepChords).
std::vector<Part> arrange(const std::vector<Note>& voiced, int voices, const std::vector<Note>& allNotes,
                          const ArrangeSettings& s, ArrangeReport* rep = nullptr);

} // namespace orch
