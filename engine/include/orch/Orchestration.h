#pragma once
#include "Types.h"
#include <string>

namespace orch {

// ---------- Voice splitting: one guitar part -> N melodic lines ----------
// Notes are grouped by onset (a strum spreads over ~30-70 ms), then each group
// is matched to voices with a dynamic program that never crosses voices inside
// a chord and minimises leaps, cut-off notes and crossings against voices still
// sounding. Fingerpicked arpeggios become separate lines, not one blob.
struct SplitSettings {
    int voices = 4;
    double strumWindow = 0.07;   // seconds; notes starting within this window form one chord
    double leapWeight = 1.0;     // per semitone of movement
    double busyPenalty = 4.0;    // cutting off a note still ringing in that voice
    double crossPenalty = 8.0;   // landing above a higher voice / below a lower one
    double dropPenalty = 25.0;   // leaving a note out (only when a chord has more notes than voices)
    double outerBonus = 6.0;     // chords: top note -> top voice, bottom note -> bottom voice
    double registerWeight = 3.0; // per voice step away from the note's place in its sonority
    double arpeggioLookahead = 1.0; // seconds; later notes that ring with this one count as its chord
};
struct SplitReport { int dropped = 0, chords = 0; };
SplitReport splitVoices(std::vector<Note>& notes, const SplitSettings& s);

// ---------- Instruments and ensembles ----------
struct Instrument { std::string name; int lowest, highest; };  // sounding range, MIDI numbers
const Instrument* findInstrument(const std::string& name);
std::vector<std::string> instrumentNames();

struct PartSpec { std::string instrument; int sourceVoice; int octaveShift; };
struct Ensemble { std::string name; std::vector<PartSpec> parts; int voices() const; };
// Presets: strings, quartet, woodwinds, brass, orchestra; or "solo:<instrument>",
// or a custom list "violin,viola,cello" (one voice each, top to bottom).
Ensemble makeEnsemble(const std::string& spec);

// Builds parts from voiced notes: copies each part's source voice, applies its
// octave shift, then fits the line into the instrument's range (whole-line
// octave choice first, single notes only when unavoidable).
std::vector<Part> orchestrate(const std::vector<Note>& voicedNotes, const Ensemble& e);

} // namespace orch
