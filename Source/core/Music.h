// Reading the music: keys, chords and sections; editing it: transpose, set the
// key, correct a chord; opening MIDI files (Sonotation's "for Batuta" files
// and any other); arranging it for the orchestra; and turning the arrangement
// into what each Logic track receives (notes, key switches, controllers).
#pragma once
#include "Model.h"

namespace bt {

// ---------------------------------------------------------------- harmony
void analyse(Song&);                                   // keys and chords (keeps Sonotation's markers when present)
std::string chordLabel(const orch::Chord&, int tonic, int mode);
std::string keyText(int tonic, int mode);              // "D Dorian"
void transposeSong(Song&, int fromBar, int toBar, int fromTonic, int fromMode, int toTonic, int toMode);
void transposeDoc(Doc&, int fromBar, int toBar, int fromTonic, int fromMode, int toTonic, int toMode);   // 1.21: the song and your kept bars
int modalPitch(int pitch, int fromTonic, int fromMode, int toTonic, int toMode);
int keyShift(int fromTonic, int toTonic);   // 1.21: semitones to the new key (a tritone: up from a lower tonic, down from a higher)                           // 1.21: degree by degree, any modes
void shiftSong(Song&, int semitones);                  // the song strip's TRANSPOSE - / +
void setKey(Song&, int fromBar, int toBar, int tonic, int mode);   // just set the key
int offKeyNotes(Song&, int fromBar, int toBar, bool fix, const Song* before = nullptr);   // notes outside the key (passing notes aside); fix moves them in
void setChord(Song&, double start, const orch::Chord&);
void applyChordLengths(Song&);                         // 1.72: the chord lengths you set (Song::chordEnds), over the chords found
bool setChordBoundary(Song&, size_t leftChord, double at);   // 1.72: the line between chord `leftChord` and the next, dragged to `at`
// 1.72.1: the end of a chord with no chord after it (the last one, or one before a gap) dragged to `at`: longer (past the
// song's end: bars are added) or shorter. Your notes of that chord are held to its new end (or cut there)
bool setChordEnd(Doc&, size_t chord, double at);
// 1.72.1: your notes follow the chords you set: in [a, b), where the chord now differs from `before`, the notes you
// played for the harmony (chords, pads, bass; never the tune) move to the nearest notes of the new chord (the lowest
// one to its bass); a note held over a chord's edge is cut there; one chord held where there were two: one note
void fitNotesToChords(Song&, const std::vector<ChordSpan>& before, double a, double b);
// 1.72.3: the other way round: your notes name the chords. Where your chord, bass or pad notes changed since `before`
// (moved, added, deleted, lengthened), each chord they touch is named from the notes sounding in it (its bass from the
// lowest, extensions from the added notes) and kept as yours. The tune never renames a chord
void nameChordsFromNotes(Song&, const Song& before);
orch::Chord chordFromNotes(const Song&, double a, double b, const orch::Chord& was);
void clearChordLengths(Song&, int fromBar, int toBar); // 1.72: Batuta's own chord lengths again in these bars
bool parseChordName(const std::string&, orch::Chord&); // "B♭maj7", "F♯m7♭5", "Bdim/G"

// ---------------------------------------------------------------- sections
// Splits the song into sections: at key changes, and every 4 or 8 bars; sections with
// the same chords get the same letter. Idea and settings of existing sections are kept
// where they overlap.
std::vector<Section> proposeSections(const Song&, int firstIdea = 0);
int sectionAt(const Plan&, int bar);
void fitSections(Plan&, const Song&);
int sectionForNewBars(Doc&, int fromBar, int toBar, int idea);
int splitForBars(Doc&, int fromBar, int toBar, int idea, bool onTop);
bool ideaOnBars(Doc&, int fromBar, int toBar, int idea, bool onTop);   // 1.58: an idea on the bars you picked (whole sections, A.1, new bars)   // 1.58: an idea on a few bars inside a section: they become A.1 (its index; -1: not that case)   // 1.58: an idea on bars after the last section: they become a section with it
int addNewSection(Doc&, int bars, int idea);   // a new section after the last one (the first at bar 1); its index                  // keep sections inside the song after edits
// A section lasts `bars` bars: the ones after it move (shorter: the next one starts earlier).
void setSectionLength(Plan&, const Song&, int section, int bars);
float buildAt(const Plan&, const Song&, double beat);
// Copies bars [fromBar, fromBar + count) and inserts them at `atBar` (the song's end to
// add them after everything): the music, the chords, the section's idea and settings,
// your bar edits and the dynamics come along. Returns the new section's index.
int insertBars(Doc&, int atBar, int fromBar, int count);
// 1.28: `count` empty bars at `atBar` (0: before everything): all that follows moves later, the music, chords,
// sections, tempo and time signatures with it. The new bars are a section of their own, "Silence", with nothing in it.
// Returns that section's index.
int insertSilence(Doc&, int atBar, int count);
int insertEmptyBars(Doc&, int atBar, int count);   // 1.41: empty bars inside the music (the section around them grows; no Silence section)
int deleteBars(Doc&, int fromBar, int count);   // takes bars out of the song: what follows moves up; returns the bars removed
int deleteSection(Doc&, int section);           // a section and its bars
int addSectionCopy(Doc&, int section);          // + ADD SECTION: a copy of that section at the end
int duplicateSection(Doc&, int section);        // DUPLICATE: a copy right after it
int moveSection(Doc&, int section, int toBar, bool copy = false);   // 1.26: dragged to another place between sections (copy: Option-drag)
Plan livePlan(const Plan&, const Song&);
// the variation a part plays in a section: yours, or one Batuta picks (different each time the idea comes back)
int variationFor(const Plan&, int section, int part);
std::string secondVoiceName(int variation);
// the SMART second voice for one melody note: mostly a 3rd below, a 6th (or a 4th/5th) when that sounds
// better, a note of the chord on strong beats and long notes, never the melody's note, moving smoothly
int smartSecondVoice(int lead, const std::vector<int>& chordPcs, const std::vector<int>& scale, int prev, bool strong, int bassPc);   // "a 3rd below, on the chord", "a 6th above"...
// a take you recorded on Batuta's track goes into your sketch: split by the two hands of a pianist
// (left: lowest = bass, the rest harmony; right: highest = lead, the rest harmony), or all into one
// line; replacing those bars of the lines it plays into, or on top. Returns how many notes went in.
// 1.37: Smart, following your hands, one rule for live and for what you record (no split). Of the keys down
// together: one key alone is the tune (with no tune in the section: the bass); with two or more the lowest is the
// bass, the highest the tune (no tune in the section: a chord note), the rest the chords
void smartHands(const std::vector<int>& heldSorted, bool anyTune, std::vector<int>& low, std::vector<int>& mid, std::vector<int>& top);   // from your split
// 1.72.5: Smart follows your two hands: a split that moves with them (boundary: where the left hand ends; updated as you play)
void smartHands(const std::vector<int>& heldSorted, bool anyTune, std::vector<int>& low, std::vector<int>& mid, std::vector<int>& top, int& boundary);
int smartSplitNow(int yourSplit);                       // live: where Smart splits now (starts at your split)
void smartHandsLive(const std::vector<int>& heldSorted, bool anyTune, int yourSplit, std::vector<int>& low, std::vector<int>& mid, std::vector<int>& top, bool update);
int addTake(Song&, const std::vector<SNote>& take, std::vector<int>* linesTouched = nullptr, bool tune = true, bool smart = false, int melOct = 0, int bassOct = 0);   // 1.52: the octave knobs of the keyboard in two, kept   // 1.35: smart: follows your hands (lowest note the bass, highest the tune, the rest the chords)
// 1.9.1: how late a take sits behind the beat, in beats (0: on time, or not sure). Your onsets against the grid:
// the shift that puts most of them on eighths, quarters and downbeats, if it is clearly better than none.
double takeLateness(const Song&, const std::vector<SNote>& take, double firstBeat = -1);   // firstBeat: where a take after a count-in starts   // tune false: nothing goes to the tune (no split)
// the parts that play a line (its role in the idea) in a section
bool lineHasRole(int line, Role r);
// your mod wheel recorded with a take: in those bars it becomes the dynamics of the instruments that
// play the lines you recorded (nobody else's); `wheel` is (beat, 0..1), a step each time you moved it
void setMeterAt(Song&, int bar, int num, int den);   // 1.2: from this bar until the next change (bar 0: the whole song's)
void removeMeterAt(Song&, int bar);
bool chordsFromTune(const Song&);                                        // 1.2: the chords come from your tune alone (no chords or bass of yours)
std::vector<std::pair<LineRole, SNote>> suggestedChordNotes(const Song&); // 1.2: those chords as notes (chords around C4, the bass's root)
bool hasOwnChordsAndTune(const Song&);                                    // 1.64: your chords (Chords/Pad lines) and a tune
int replaceWithSuggestedChords(Song&);                                    // 1.64: Batuta's chords from your tune alone, in place of yours; how many notes
int keepSuggestedChords(Song&);                                          // 1.2: written into your Chords and Bass lines; how many notes
int wheelIntoCurves(Doc& d, const std::vector<int>& lines, const std::vector<std::pair<double, float>>& wheel, double from, double to);   // 1.2: 1 rhythm, 2 melody, 3 both
int recordWheel(Doc& d, const std::vector<int>& lines, const std::vector<std::pair<double, float>>& wheel, double from, double to);
// 1.50: your mod wheel recorded on one instrument: written into that instrument's own curve (Lights shows it and you
// draw over it like any curve); elsewhere its own curve keeps what it followed. Returns how many points it wrote
struct Arrangement;
int wheelIntoPart(Doc& d, const Arrangement& A, int p, const std::vector<std::pair<double, float>>& wheel, double from, double to);
// the line whose recorded wheel shapes part p (playing `role` in section si) at `beat`, and how; nullptr: Batuta's
const Line* wheelLine(const Doc&, int p, double beat, Role role, int si, LineDyn* how);
float wheelAt(const Line&, double beat);
// is this note already in your sketch (Logic playing back the region you recorded)?
bool inSketch(const Song&, double beat, int pitch, double tolerance = 0.06);
int newVariation(const Plan&, int section, int part, unsigned seed);   // one you haven't tried here
// The notes of one bar turned into a pattern that follows the chords (tone + shift per note).
std::vector<PatStep> patternFromBar(const Song&, int bar, const std::vector<ENote>& notes, int& base);
// 1.81 Make it an idea: your notes (from bar `bar`, up to 4 bars) as a figure on the chords, and how many bars it lasts
std::string patternToText(const std::vector<PatStep>&);   // 1.81: "at:len:tone:shift:vel;..."
std::vector<PatStep> patternFromText(const std::string&);
// 1.81: who plays these notes in the song (the instruments, and the articulation most of them have)
std::vector<int> whoPlays(const Doc&, const Arrangement&, const std::vector<SNote>& notes, Art* art);
// 1.81 Make it an idea: your figure, played by `parts` (its articulation, Auto: from how it moves); keepAround: with the
// bass and held parts of the idea where you played it
Idea ideaFromFigure(const Doc&, const std::vector<SNote>& notes, const std::string& name, const std::vector<int>& parts, Art art, bool keepAround);
std::vector<PatStep> figureFromNotes(const Song&, int bar, const std::vector<SNote>& notes, int& base, int& bars);        // the plan the LIVE column plays (one section: live)  // -1..1 how far a building section has grown (0 when not building)

// ---------------------------------------------------------------- MIDI files
struct MidiTrack { std::string name; std::vector<SNote> notes; int channel = 0; };
struct MidiRead {
    bool ok = false; std::string error;
    double bpm = 120; int num = 4, den = 4; std::vector<orch::MeterChange> meter;
    std::vector<MidiTrack> tracks;
    std::vector<std::pair<double, std::string>> markers;   // beat, text
    std::vector<std::pair<double, double>> tempos;           // beat, bpm (every tempo event, in order)
};
MidiRead readMidi(const std::string& path);
MidiRead readMidi(const uint8_t* data, size_t size);
// Builds the song from a file: one line per track, roles from Sonotation's track names
// (Lead, Voice 2, Bass, Pad...), keys and chords from its markers when they're there.
Song songFromMidi(const MidiRead&, const std::string& title);
LineRole roleFromTrackName(const std::string&);   // Other when the name doesn't say
// what each line is, from the names and then from the music: one piano part is split like two
// hands (lead, harmony, bass); of several lines the highest single-note one is the lead, the lowest
// the bass, chords are harmony, a line that moves with the lead is a second voice, one that moves
// on its own a counter-line. Lines from `from` on are looked at; a clear name always wins.
// Returns one sentence per line: "Track 2: bass (the lowest)".
std::vector<std::string> guessLineRoles(Song&, int from = 0);
// a MIDI file (or what you captured) added to your song at `at` beats, its lines guessed
std::vector<std::string> importIntoSong(Song&, const MidiRead&, double at);

// ---------------------------------------------------------------- the arrangement
struct PNote {
    double start = 0, len = 0.5; int pitch = 60, vel = 90;
    Art art = Art::Auto;          // after the automatic choice
    bool artAuto = true;          // chosen by Batuta (false: you chose it in Sections)
    bool artUser = false;         // 1.17: you chose it (the card): a legato you chose joins the notes
    bool flourish = false;        // 1.2: a flourish note (runs, sweeps, sparkle...)
    int srcVel = -1;              // the velocity of the sketch note it comes from (the lead line), -1 none
    bool fromSketch = false;      // its timing is yours (the tune, your lines, your close-up notes): never moved, and an
                                  // early legato note (Plan::earlyLegato) belongs to the section it leads into
    bool exact = false;           // "as it is": your velocity goes out untouched
    bool lenMeant = false;        // 1.75: its length is meant (a rhythm Magic piano wrote): read as written, never stretched
};
struct CellInfo {                 // what a part does in a section, resolved
    Role role = Role::Rest; Figure figure = Figure::Sustain; Rate rate = Rate::Eighth;
    int octave = 0, level = 2; Art art = Art::Auto;
    std::string layer;            // the idea's layer it comes from
    bool fromColour = false;      // the orchestra colour changed it
    int var = 1;                  // the variation of its figure that plays (1..kVariations)
    bool varAuto = true;          // Batuta picked it
    bool levelMine = false;       // you chose its level (p..ff)
    int line = -1;                // "as it is" from one line of yours only (the instrument you chose for it)
    bool yourRhythm = false;      // harmony: plays the rhythm of your chord line (it moves in short notes here)
    int world = 0;                // a world rhythm (worldRhythm) on the figure's grid; 0: none
    int moveShape = 0;            // 1.69.1: the idea's own shape for a movement in the key (Layer::moveShape)
    int asIsVoices = 0;           // 1.69.11: As is with Divisi a2 / a3 / Library: up to this many of the keys you play, exactly (0: Batuta voices it)
    bool fullChords = false;      // 1.2: your library divides this track (divisi = library): it gets the whole chord, not one tone
    int dblOct = 0;               // 1.2: doubled an octave above (1) or below (-1) too
    bool artUser = false;         // 1.17: the articulation is yours (the card, Sections), not the idea's
    int regSemis = 0;             // 1.59: the Register knob on chords: where their voicing sits, in semitones (smooth, not octave jumps)
    bool rateMine = false, figMine = false;   // 1.61: you chose how fast / the figure (the card): the drums play it
    int userOct = 0;              // 1.17: your octave (the card, Sections): the whole part moved by it at the end, written and live
    std::vector<PatStep> pattern; int patBase = 60, patBars = 1;   // 1.81: your figure (an idea you made from your notes): it plays on every chord
    // 1.9.8 Mixer: whose faders this track follows here, as it really plays (the ensemble, the colour, a lead or a
    // percussion idea on top can move a job to another instrument): the idea, and its group (0 rhythm, 1 lead, 2 pianos,
    // 3 percussion); -1 when it rests
    int mixIdea = -1, mixGroup = -1;
};
// rhythms from music around the world, one 4/4 bar on a grid of `steps` (16 sixteenths, 12 triplet eighths, 8 eighths):
// the steps that play (bits) and the accented ones
struct WorldRhythm { const char* name; int steps; unsigned hits, accents; };
const WorldRhythm* worldRhythm(int w);   // 1..; nullptr when none
struct ShapeMark {                // one dynamic shape on one part (a hairpin, fp, sfz...)
    double start = 0, end = 0; Shape kind = Shape::Flat;
    bool mine = false;            // you chose it in the close-up window
    int src = -1;                 // yours: its index in Plan::userShapes
    std::string why;              // "long notes: a swell inside the bar"
};
struct Arrangement {
    std::array<std::vector<PNote>, kParts> parts;
    std::array<std::vector<ShapeMark>, kParts> shapes;
    std::vector<std::array<CellInfo, kParts>> cells;   // per section
    std::array<int, kParts> changedByColour {};        // notes rewritten by the colour
    struct Phrase { double start = 0, peak = 0, end = 0; };
    std::vector<Phrase> phrases;                       // the melody's phrases: each rises to its peak
    struct Fill { int part = 0, bar = 0; std::string what; };
    std::vector<Fill> fills;                           // transitions Batuta added into bigger sections
    std::vector<std::vector<PNote>> perc;              // 1.4: the percussion beyond the orchestra's own (percCatalog() order)
    struct PercWhy { int perc = 0, section = 0; std::string what; };
    std::vector<PercWhy> percWhy;                      // what each one does where (shown in Outputs)
};
// 1.4: the whole arrangement for a document: what can sound (Doc::avail) taken into account, and the percussion written
Arrangement arrangeDoc(const Doc&, Colour);
std::vector<SNote> melodyGuide(const Doc&, const Arrangement&);   // 1.84.4: the melody you marked (group Melody) where there is no tune line
Arrangement arrangeDoc(const Doc&);
void silenceRests(const Doc&, Arrangement&);   // 1.28: Silence sections rest
void writeEffects(const Doc&, Arrangement&);   // 1.69.1: effects you played while recording, in the parts
std::vector<std::pair<int, std::vector<int>>> effectsIn(const Doc&, int section);   // 1.69.1: the effects recorded in a section (index in song.fx) and the instruments each plays on
Plan effectivePlan(const Doc&);          // the plan with the instruments that can't sound left out (their lines go to others)
void writePercussion(const Doc&, Arrangement&);
// 1.4.7: what a section asks of one percussion instrument (percCatalog()): -1 nothing (Batuta may pick it), 0 it rests,
// 1 it plays this figure (from the section's idea, or what you chose in Sections)
struct PercChoice { int state = -1; Figure figure = Figure::Pulse; Rate rate = Rate::Eighth; int level = 2; bool yours = false; int octave = 0; int moveShape = 0; Role role = Role::Auto; };   // 1.69.3: role (a bass woodwind's)   // 1.69.1: moveShape: the idea's own line
PercChoice percChoice(const Plan&, int section, int perc);
void windsToParts(Idea&);   // 1.69.4: an idea's bass clarinet and contrabassoon as its instruments (they were percussion-section ones)
bool sectionChoosesPerc(const Plan&, int section);   // the section's idea or you chose percussion there
const Idea& ideaAt(const Plan&, int index);
int ideaCount(const Plan&);
Idea tweaked(const Plan&, int index);
float tweakedEnergy(const Plan&, int index);           // its energy only (quick)                  // with your changes (energy, density...)
// an idea's kind: 0 full (tune and accompaniment), 1 rhythm (no tune: bass, chords, figures), 2 lead (only the tune
// and its second voice, colours), 3 percussion (only drums and timpani)
int ideaKind(const Idea&);
bool sectionHasPercIdea(const Plan&, int si);   // 1.5: a percussion idea there (Batuta adds none of its own)
const char* ideaKindName(int kind);    // "Full ensemble", "Rhythm", "Lead", "Percussion"
std::string ideaGroup(const Idea&);    // the second step of the funnel: a family (full), a figure (rhythm), an instrument (lead)...
// what a section plays: its idea, with the lead idea's tune and second voice in place of the idea's own
Idea sectionIdea(const Plan&, const Section&);
std::vector<Clash> findClashes(const Plan&, bool unresolvedOnly);   // 1.2: instruments asked to play two parts at once, with a whole-part fix
void applyClashFix(Plan&, const Clash&, int choice);                // choice 0: the suggestion; 3 second track, 4 the tune takes it, 5 leave it
std::vector<int> flourishPartsFor(const Plan&, int section, const std::array<CellInfo, kParts>* cells);   // 1.2: who plays a section's flourish
// 1.2 Mixer: Kontakt's volume (CC7) per idea, in dB. A track in an idea is in one of four groups: 0 rhythm,
// 1 lead (it plays the tune), 2 pianos, 3 percussion; -1 not in the idea.
constexpr int kPercMixBase = 1000;   // 1.4: Mixer keys for the percussion beyond the orchestra (1000 + its place in percCatalog())
int mixGroup(const Plan&, int idea, int part, const CellInfo* played = nullptr);   // 1.9.8: `played`: the track as it really plays there
// the idea whose mix a track follows in a section. mode 0: the arrangement as it is; 1: the rhythm keeps the
// instruments it shares (their second tracks play the lead); 2: a second track (the lead)
int mixIdea(const Plan&, const Section&, int part, int mode, const CellInfo* played = nullptr);
// 1.9.8: every track of a section as it really plays (the same as the arrangement's), its Mixer owner and group set
std::array<CellInfo, kParts> sectionCells(const Song&, const Plan&, int section);
using SectionCells = std::vector<std::array<CellInfo, kParts>>;
int percMixIdea(const Plan&, const Section&);
int percOwner(const Plan&, const Section&, int percK);   // 1.9.9: whose PERC fader one percussion instrument follows there (the idea that asks for it)   // 1.9.5: whose PERC fader the percussion section follows there
float mixDb(const Plan&, int idea, int part, bool shortNote);   // its group + its own fine-tuning (+ the shorts), <= 0 dB
float mixDb(const Plan&, const Section* sec, int idea, int part, bool shortNote, const CellInfo* played = nullptr);   // 1.9.4: in this section (its own balance, else the idea's)
const IdeaTweak* mixTweak(const Plan&, const Section* sec, int idea);
int ccFromDb(float db);                                        // MIDI's volume curve: 0 dB = 127, -inf = 0
void applyPercEdits(const Doc&, Arrangement&);   // 1.23: your close-up bars for the percussion section
int addedDrumLevel(const Plan&, const Section&, int part, const CellInfo* played);   // 1.23: drums Batuta adds: the section's PERC fader (-1: untouched)
int levelFor(const Plan&, const Section&, int part, int mode, bool shortNote, const CellInfo* played = nullptr);
int busOf(const Plan&, const Section&, int part, int mode = 0, const CellInfo* played = nullptr);   // 1.83: its group fader in this section (0 Rhythm, 1 Melody, 2 Flourish, 3 Percussion): the dot you chose, else as it plays
float flourishLevelDb(const Plan&, int section, int flourish);   // 1.83: a flourish's notes: its own volume and the section's Flourish fader   // the CC7, or -1 when that idea's mix is untouched
bool levelsUsed(const Doc&, int output, int mode, const SectionCells* cells = nullptr);
int windOwner(const Doc&, const SectionCells* cells, int section);   // 1.9.9: whose faders a bass wind follows there             // does this track send a volume at all
int outputLevel(const Doc&, int output, int section, int mode, bool shortNote, const SectionCells* cells = nullptr, bool atNote = false);   // 1.23 atNote: a note is written here (a drum from a transition: the PERC fader)
// pick an idea for a section: a lead idea becomes its lead, any other its idea (the lead stays)
void chooseIdea(const Plan&, Section&, int idea);
bool takeOffRhythm(const Plan&, Section&);   // 1.58: the lead (or percussion) plays alone; false: nothing on top to keep
int mixSectionOf(const Plan&, int si);                         // 1.62: the section a fader writes (si -2: the LIVE column)
IdeaTweak& mixerBalance(Doc&, int si, int idea);                // the balance the Mixer writes there
void mixerSet(Doc&, int si, int idea, int group, float db);     // a group fader (0 rhythm, 1 lead, 2 pianos, 3 perc)
void mixerSetTrack(Doc&, int si, int idea, int part, float db); // a Fine-tune fader
void knobSetIdea(Doc&, int idea, int which, float v);           // a knob on an idea (0 energy, 1 density, 2 register, 3 swing)
void knobSet(Doc&, int si, int which, float v);                 // on the idea of a section
void carryIdea(Plan&, int from, int to);          // 1.61: a copy of an idea keeps the original's faders and knobs
void carryIdeaMix(Section&, int from, int to);    // and a section's own balance of it
bool ideaHasOwnTune(const Plan&, const Section&);   // 1.61: a full ensemble: its tune (Section::tuneOff) and its rhythm (rhythmOff) can come off
bool percussionOff(const Section&);            // 1.58
void setPercussionOff(Section&, bool off);    // 1.58: drums, timpani and the catalogue's percussion rest (off) or follow the idea
void pickIdea(const Plan&, Section&, int idea);   // 1.9.2: a section's idea as you pick it: a rhythm or ensemble replaces everything there
// part p is in both the section's rhythm idea and its lead idea (it needs a second track to play both)
bool sharedWithLead(const Plan&, const Section&, int p);
bool orchShared(const Plan&, const Section&, int p);   // 1.80: on your tune's voice and another one: the tune on its second track
int orchPartPlays(const Plan&, const Section&, int p);  // 1.80: where you orchestrated: 1 it plays, 0 not; -1 not orchestrated
std::string ideaLabel(const Plan&, const Section&);     // "Strings 8ths, accents on 1 and 3 + Violins lead + Big drums"
CellInfo resolveCell(const Plan&, const Song&, int section, int part, Colour colour);
// 1.19: a section's own colour, ensemble and knobs (over the song's)
bool partOnAt(const Plan&, int section, int part);
void setLead(const Plan&, Section&, int idea);   // 1.20: the lead slot (-1: none)
int ensembleAt(const Plan&, int section);   // 1.40: the ensemble playing a section (its own, or the song's; -1 your own players)
void applyEnsemble(Plan&, int ensemble);   // 1.20: choose an ensemble for the whole song (who is on)
Colour colourAt(const Plan&, int section, Colour songColour);
Idea sectionTweaked(const Plan&, int section, int idea);   // the idea with its knobs as they are in that section
void joinedJob(CellInfo&, int part);   // 1.17: the job of an instrument you switched on while trying ideas
// 1.17: an instrument on or off everywhere; switched on while it rests in the LIVE column, it joins it (Plan::joinLive)
void setPartOn(Plan&, const Song&, int part, bool on);
Arrangement arrange(const Song&, const Plan&);
Arrangement arrange(const Song&, const Plan&, Colour colourOverride);   // for Before / After
// helpers the arranger uses (and the 1.1 features)
int fitRange(int pitch, int p, int octave = 0);              // folded into the part's range
int nearestPc(int pc, int target, int p);                    // that pitch class nearest to target, in range
int velFor(int level);                                       // p..ff -> velocity
double strongBeat(double t, const Song&);                    // 1 downbeat, 0.5 mid-bar, 0 weak
std::vector<int> scaleOf(const Song&, int bar);              // the key's pitch classes
void chooseArticulations(std::vector<PNote>&, int part, double bpm, const CellInfo* cellsBySection, const Song&, const Plan&);

// The notes Batuta plays live for one part when you hold a chord (`held`, low to high).
struct LiveRecipe {
    bool artMine = false;         // 1.17: the articulation is yours (the card): live keeps it (no legato/sustain by how you play)
    std::vector<int> pitches;     // the voiced chord for this part, low to high
    Figure figure = Figure::Sustain; Rate rate = Rate::Eighth;
    Art art = Art::Sustain; int velocity = 90; bool playing = false;
    bool chordal = false;         // 1.9.7: held chord tones (chords, pads): the next chord moves each voice to its nearest note
    int fresh = -1;               // 1.61: a second voice: the index (in pitches) of the note under the key you just pressed
    bool exactKeys = false;       // 1.69.11: the keys you hold, exactly (As is with Divisi): live doesn't thin them to the song's count
    bool asIs = false;            // 1.69.9: the part plays as it is (your keys): a chord you hold is a chord, not a legato line
    bool line = false;            // a tune part (melody, second voice, counter-line, colour, as it is): a new key in the tune plays it again
    int pat = 0xff, patLen = 0;   // the figure's rhythm: step k plays when bit (k % patLen) is set (0: every step)
    int contour = 0;              // the figure's path through the chord (the idea's variation, 2-24; 0 or 1: the figure's own)
    double seqStep = 0; std::vector<uint16_t> seqMask; std::vector<uint8_t> seqDur;   // 1.69.2: the playback's own notes, step by step (indexes into pitches)
    uint64_t seqAcc = 0;          // 1.78: accented steps (Orchestrate's grid)
    bool seqOnBar = false;        // 1.82.9: your figure (made from your notes) keeps the bar's grid while the music plays, as the playback
};
// target: 0 the whole orchestra, 1 only the instruments of `line` (a LineRole), 2 split by range
// mono: the top key of each group of keys pressed together (a one-note instrument plays these, each until you let go)
std::vector<int> partsOfLine(const Song&, const Plan&, int section, int lineRole);   // 1.2: the instruments that answer one line live
bool liveHasTune(const Song&, const Plan&, int section);   // 1.9.6
const std::vector<std::string>& moodNames();   // 1.9.7
std::vector<std::string> ideaMoods(const Idea&);   // 1.9.7: how it feels
// 1.67: the filters of a scoring library: what it's for, how it moves, how strong it is
std::vector<Idea> withWritten(std::vector<Idea>);   // 1.67: the hand-written ideas (IdeasWritten.cpp, made from their recipes)
int writtenIdeaCount();
const std::vector<std::string>& useNames();
// 1.68: effects on keys (an octave of your keyboard): a hit, a swell, a riser... on the chord you hold, in the key
struct FxNote { int part = 0; double at = 0, len = 1; int pitch = 60, vel = 100; Art art = Art::Auto; int ccFrom = -1, ccTo = -1; bool held = false; };
const std::vector<std::string>& effectNames();   // by key: C, C#, D ... B
std::vector<int> yourPcs(const Song&, const ChordSpan&);   // 1.69.1: the notes you play for a chord (colours too), or none
std::vector<FxNote> effectNotes(const Song& s, int kind, const std::vector<int>& held, int bar, int velocity);
std::vector<int> liveScaleFor(const Song& s, int bar);
std::vector<std::string> ideaUses(const Idea&);
const std::vector<std::string>& feelNames();
std::string ideaFeel(const Idea&);
int ideaIntensity(const Idea&);
std::vector<int> similarIdeas(const Plan&, int idea, int n);   // 1.9.7: the most alike, the same kind
std::vector<int> oneFingerChord(const Song&, int bar, int key, int kind = 0, int black = 1);   // 1.9.7: one key, the key's chord (1.69.2: kind 0 triads, 1 7ths, 2 9ths, 3 sus2, 4 sus4; black: a key outside the scale 0 major, 1 passing diminished, 2 secondary dominant)
void oneFingerTake(const Song&, std::vector<SNote>& notes, int split, bool twoHands, int kind = 0, int black = 1);   // 1.16: a One finger take written as you heard it
// 1.13: a key you play, in the song's key at that bar. mode 1: the white keys are the key's notes (C = its first note, D its
// second...; a black key: a half step above the white key under it, when that's outside the key); mode 2: the nearest note of the key
int whiteKeyNote(const Song&, int bar, int key, int mode);
std::vector<int> voiceLead(const std::vector<int>& prev, const std::vector<int>& next, int low, int high);   // 1.9.7: the next chord, each voice to its nearest note
LiveRecipe liveFlourish(const Song&, const Plan&, int section, int part, const std::vector<int>& held, int velocity, int target, int line);   // 1.9.6: the section's flourish, live
bool flourishAllTheTime(const Plan&, int section);   // 1.57: the section's flourish plays all the time (its instruments leave their part for it)
LiveRecipe liveRecipe(const Song&, const Plan&, int section, int part, const std::vector<int>& held, int velocity, float build = 1.0f, int target = 0, int line = -1, const std::vector<int>& mono = {});
void setLiveBeat(double beat);
void resetLiveMemory();   // 1.69.3: the DAW starts: live starts fresh, as the playback does
std::vector<PNote> genLike(const Song&, const Plan&, int proxy, const CellInfo&, double t0, double t1);   // 1.69.3: a part's notes in a role (the bass woodwinds)
void setLivePressed(int key);   // 1.61: the key just pressed (-1: none), for the second voice of each tune note
void setLiveScale(const std::vector<int>& scale);   // 1.59: the key live plays in while the song has no notes (empty: the song's)   // 1.56: the song position live plays at (for the strong beats); -1: unknown
float liveEntry(Role, int part);   // how far up the mod wheel (0..1) a part joins when the wheel builds
int liveBuildStage(float build);   // changes whenever a part joins or the figures change

// ---------------------------------------------------------------- shapes and dynamics
// Writes the shapes for every part from the music (called by arrange()).
void writeShapes(const Song&, const Plan&, Arrangement&);
const ShapeMark* shapeAt(const Arrangement&, int part, double beat);
float shapeDelta(Shape, double x, double beatsLong);   // -1..1 around the curve, x 0..1 across the shape
// The dynamics a part plays at `beat`, 0..1: the Expression curve, shaped; or your
// hand-drawn mod wheel for that bar. cc11: for CC11 (shaped only if you asked for it).
int curveOf(const Plan&, const Arrangement&, int part, double beat, const Song&);         // 1.2: the curve it follows here: 0 rhythm, 1 melody, 2 flourish
inline bool followsMelody(const Plan& p, const Arrangement& A, int part, double beat, const Song& s) { return curveOf(p, A, part, beat, s) != 0; }
float dynamicsAt(const Doc&, const Arrangement&, int part, double beat, bool cc11 = false);   // smoothed (what's sent)
float dynamicsRaw(const Doc&, const Arrangement&, int part, double beat, bool cc11 = false, int skip = 0, float* drawn = nullptr);  // before smoothing; skip 1: sfz, 2: fp (the library plays them)
// 1.22: `drawn` gets the part of it that is your drawing (the Lights curve, your wheel): sent exactly. The rest (each
// section's level, the phrase, the shapes: Batuta's own) is softened so it glides
float sectionLevel(const Plan&, const Song&, double beat);
struct Warning {                  // something an orchestrator would mention, and its fix
    int kind = 0;                 // 0 the tune covered, 1 out of range, 2 muddy low chords, 3 too many players
    int section = -1, part = -1;
    int octave = 0;               // the fix: move this part by octaves in that section (0: no simple fix)
    std::string text;
};
std::vector<Warning> checkArrangement(const Doc&, const Arrangement&);
// ensembles: the whole orchestra, a string quartet, winds... The ideas are re-orchestrated for the
// players you have: the tune, the bass and the chords always find someone
struct Ensemble { const char* name; const char* says; std::vector<int> parts; };
const std::vector<Ensemble>& ensembles();
// your shapes: touching one makes the shapes of its bars yours (Batuta's there become your copies)
void ownShapeBars(Plan&, const Arrangement&, int part, int fromBar, int toBar, bool takeBatutas);
int takeShape(Plan&, const Arrangement&, const Song&, int part, const ShapeMark&);   // its index in userShapes
void addShape(Plan&, const Arrangement&, const Song&, int part, double start, double end, Shape kind);
void moveShape(Plan&, const Song&, int index, double start, double end);
void eraseShape(Plan&, int index);
void shapesToBatuta(Plan&, int part, int fromBar, int toBar, const Song&);   // part -1: every part
void applyWarningFix(Plan&, const Warning&);   // each section's level from its idea, flowing across the edges

// ---------------------------------------------------------------- what each track receives
enum class EvKind : uint8_t { Note = 0, CC = 1, Switch = 2, Program = 3 };
struct Event { double start = 0, len = 0; uint8_t kind = 0, data1 = 0, data2 = 0, chan = 0; bool sw = false; };   // sw: an articulation switch (never exported)
struct OutputScore { std::vector<Event> events; int switches = 0; };
const ArtMap* findMap(const std::vector<ArtMap>& maps, const std::string& id);
ArtMap mapFromNames(const std::string& id, const std::string& library, const std::string& instrument, const std::vector<std::string>& names, int cc, int* matched = nullptr);   // 1.9.7
// 1.5: the map for an instrument from what's loaded in it ("Kontakt 8 | Native Instruments | Symphony Series - Violins"):
// your own maps whose library or instrument the text names first, then the libraries Batuta knows. "": none fits.
// `why` says what it recognised. part: the output's part; perc: its percussion instrument (or -1).
std::string suggestMap(const std::vector<ArtMap>& maps, const std::string& loaded, int part, int perc, std::string* why = nullptr);
Art fallbackArt(const ArtMap&, Art);
// 1.11: how a library goes between sustain and legato. Its own key switches for each: Batuta picks the key (a chord:
// sustain; a line: legato). One key switch for both (or no legato key) and a legato CC: Batuta turns legato on and
// off with the CC.
inline bool legatoBySwitch(const ArtMap& m) {
    const size_t L = (size_t) Art::Legato, S = (size_t) Art::Sustain;
    if (m.by == SwitchBy::None || m.value[L] < 0 || m.value[S] < 0) return false;
    const bool same = m.value[L] == m.value[S] && m.vel[L] == m.vel[S] && m.value2[L] == m.value2[S] && (m.value2[L] < 0 || m.vel2[L] == m.vel2[S]);
    return !same;
}
inline bool legatoByCC(const ArtMap& m) { return m.legatoCC >= 0 && !legatoBySwitch(m); }
// Key switches (or CC / program / channel changes) go just before the note that needs them.
OutputScore scoreFor(const Doc&, const Arrangement&, int output, const std::vector<ArtMap>& maps, int levelMode = 0);
std::vector<std::pair<double, double>> pianoPedal(const Doc&, const Arrangement&, int part);   // 1.29: the sustain pedal's presses (Batuta's, or yours where you drew it)
void switchEvents(const ArtMap&, Art, double at, std::vector<Event>& out);   // the events that select `art`

// ---------------------------------------------------------------- MIDI files out
// The final result as a Standard MIDI File: one track per output, notes and controllers
// (CC1, CC11, CC64), never the articulation switches. Only [from, to) beats when to > from.
std::vector<uint8_t> writeOutputsMidi(const Doc&, const std::vector<int>& outputs, const std::vector<OutputScore>& scores, double from = 0, double to = -1);

// ---------------------------------------------------------------- 1.1: tempo map, markers, Logic template
// The tempo at each beat: the song's tempo changes (ramps are accelerandos / ritardandos), and an
// ending's ritardando. Seconds <-> beats for Batuta's own playback and the exported file.
struct TempoMap {
    TempoMap(const Song&, const Plan* = nullptr);
    double bpm(double beat) const;
    double seconds(double beat) const;
    double beatAt(double seconds) const;
    double step = 0.0625; std::vector<double> cum; std::vector<double> bpms; double baseBpm = 120;
};
double bpmAt(const Song&, double beat);                        // the song's own tempo map
// the tempo Logic played, heard beat by beat (beat, bpm), turned into a few points and ramps
std::vector<TempoPoint> simplifyTempo(const std::vector<std::pair<double, double>>& heard, double& startBpm);
std::vector<TempoPoint> tempoFromFile(const MidiRead&, double startBpm);
void setTempoSpan(Song&, double from, double to, double bpm);  // a section's own tempo
void addTempoRamp(Song&, double from, double to, double toBpm); // a ritardando / accelerando ending at `to`
void clearTempo(Song&, double from, double to);
// DRAG TEMPO MAP AND MARKERS: tempo, time signatures and the sections as markers, for Logic
std::vector<uint8_t> tempoMapMidi(const Doc&);
// markers (from Logic) become sections; ideas of the sections they cover are kept. Returns how many.
int sectionsFromMarkers(Doc&, const std::vector<std::pair<double, std::string>>& markers);
// the Logic template: 24 tracks named like Batuta's outputs, in order
std::vector<uint8_t> templateMidi(const Doc&);

// ---------------------------------------------------------------- 1.1: reharmonize
// 1.72: and the film score's feelings (Wonder... Love): chord moves film composers use, each one moved into your key
// (or onto your chord) and kept only where your tune fits it
enum class Mood { Richer = 0, Darker, Brighter, Modal, Simpler, Surprise,
                  Wonder, Heroic, Nostalgia, Sadness, Mystery, Menace, Tension, Peace, Love, Count };
constexpr int kFirstFilmMood = (int) Mood::Wonder;
const char* moodName(Mood);
const char* moodSays(Mood);                   // 1.72: a film feeling in a few words ("awe, discovery, magic")
struct ReharmOption {
    std::string label;
    std::vector<double> starts;               // each chord's start (beats)
    std::vector<orch::Chord> chords;
    std::vector<std::string> names;
    int changed = 0;                          // how many chords differ from yours
    std::vector<double> ends;                 // 1.72: each chord's end (beats), when the option sets the chords' lengths too (a film move)
    std::string says;                         // 1.72: what it feels like ("awe, discovery, a vast view")
};
struct FilmMove { const char* name; const char* chords; bool minor; const char* feels; Mood mood; };
const std::vector<FilmMove>& filmMoves();     // 1.72: the 64 moves, written in C (minor ones in C minor)
std::vector<ReharmOption> reharmonize(const Song&, int fromBar, int toBar, Mood, int count = 4);
void applyReharm(Song&, const ReharmOption&, bool fitYourNotes = true);
void fitEditsToChords(Plan&, const Song&, const std::vector<ChordSpan>& before, double a, double b);   // 1.84.5: your close-up bars follow new chords   // 1.72.1: your notes follow (the demos keep theirs)
ReharmOption currentChords(const Song&, int fromBar, int toBar);

// ---------------------------------------------------------------- 1.1: melody variations
enum class Variation { Heroic = 0, Tender, Minor, Waltz, Augmented, Fragment, Inverted, Ornamented, Count };
const char* variationName(Variation);
const char* variationSays(Variation);
bool variationKeepsLength(Variation);         // Waltz and Augmented need bars of their own
// your tune in [fromBar, toBar) its way, from beat 0 (a Waltz in 3/4 bars, Augmented twice as long)
std::vector<SNote> varyMelody(const Song&, int fromBar, int toBar, Variation);
// into `section` (its tune replaced, looped to fit), or -1: a new section at the end. Returns the section.
int applyVariation(Doc&, int fromBar, int toBar, Variation, int section);

// ---------------------------------------------------------------- 1.73: keep my voices
// your piano part in bars [a, b) split into its voices (top to bottom), the way an orchestrator reads a short score:
// as many voices as you hold notes at once (2..6), or `voices`; the top one is your tune when it was, the lowest your bass
struct VoiceSplit {
    int voices = 0, found = 0;                   // voices made; how many you hold at once
    std::vector<std::vector<SNote>> notes;       // per voice, top first
    std::vector<LineRole> roles;                 // what each voice is (Melody, Harmony, Bass)
    std::vector<std::pair<int, int>> range;      // lowest, highest
};
VoiceSplit findVoices(const Song&, int fromBar, int toBar, int voices = 0);
struct VoiceColour { const char* name; const char* says; std::vector<int> parts; int topDouble; };   // topDouble: a part doubling the top voice (-1 none)
const std::vector<VoiceColour>& voiceColours();
std::vector<int> voicePlayers(const VoiceSplit&, int colour);   // an instrument per voice (inner voices share one when there are more voices than instruments)
// the voices go to their instruments as lines of yours ("Voice 1 (top)"...), played exactly as written; your notes leave the
// lines they were in, in those bars. players[k]: the instrument for voice k, then any doubling it. ideaAround false: in those
// bars only your voices play. Returns the lines made; moved: notes folded by octaves into an instrument's range
int keepMyVoices(Doc&, int fromBar, int toBar, int voices, const std::vector<std::vector<int>>& players, bool ideaAround, int* moved = nullptr);
// 1.75 Magic piano: the voices you made (note by note), each to its instruments and in its rhythm (patterns[k], 0: as you
// played; the index in rhythmPatterns())
int applyVoices(Doc&, int fromBar, int toBar, const VoiceSplit&, const std::vector<std::vector<int>>& players, const std::vector<int>& patterns, bool ideaAround, int* moved = nullptr);
struct RHit { double at = 0, len = 0; int acc = 1, pick = 0; std::vector<int> shape; };   // 1.77: pick 3 the top note; shape: steps up the chord (pattern pick 6)    // in the cycle (beats); len -1: to the next hit; acc 0 soft 1 normal 2 accent; pick 0 chord 1 bass 2 chord without bass
struct RhythmPattern { std::string group, name, says; double cycle = 1; std::vector<RHit> hits; int pick = 0; };   // cycle -1: a bar; pick 1 up 2 down 3 up-down 5 broken (arpeggios)
const std::vector<RhythmPattern>& rhythmPatterns();
std::vector<SNote> renderPattern(const Song&, const std::vector<SNote>& heldNotes, int pattern, double t0, double t1);
// 1.77 the rhythm grid
std::vector<SNote> renderRhythm(const Song&, const std::vector<SNote>& heldNotes, const RhythmPattern&, double t0, double t1, bool colourNotes = true, const std::vector<int>* chordPcs = nullptr);   // chordPcs: the chord (live: your keys), else the song's
std::vector<SNote> renderCell(const Song&, const std::vector<SNote>& heldNotes, const OrchCell&, double t0, double t1, const std::vector<int>* chordPcs = nullptr);   // its grid, or its preset
void gridBeats(const Song&, int bar, int& beats, double& beatLen);    // the grid's beats in that bar (6/8: two dotted quarters)
RhythmPattern gridToPattern(const RGrid&, int beats, double beatLen);
RGrid presetToGrid(int pattern, int beats, double beatLen);          // a preset as a grid (to change it)
RGrid gridFromNotes(const Song&, const std::vector<SNote>& figure);  // a figure you played: its rhythm, accents, lengths and shape
RGrid emptyGrid(int beats, double beatLen, int bars, int div);
int gridSteps(const RGrid&);
std::vector<int> isolateBars(Doc&, int fromBar, int toBar);
// 1.79 HIT POINTS and the tempo helper
double hitBeat(const Song&, double sec);                             // where a hit point falls (beats), by the song's tempo
struct TempoGuess { double bpm = 120; int onDown = 0, onBeat = 0; double worstMs = 0; };
std::vector<TempoGuess> tempoForHits(const std::vector<double>& secs, int beatsPerBar, double lo = 60, double hi = 180, double frameSec = 1.0 / 24);
void applyHits(const Doc&, Arrangement&);
void applySends(const Doc&, Arrangement&);
void addSentToKeptBars(Doc&, int to, const std::vector<SNote>&);   // 1.83.7
float volumeAt(const Doc&, int part, double beat);   // 1.82: your drawn volume (0..1; 100/127 where you drew none)
bool hasVolume(const Doc&, int part);   // 1.82 Send to
std::vector<SNote> sendNotes(const Doc&, const Arrangement&, const Plan::Send&);   // what a send plays now (in the target's range)
int harmonyPitch(const Song&, int pitch, double at, int kind);   // 1.82: a note of a harmony (kind as Send)                           // the orchestra strikes each hit (an accent, the crash, the timpani)
// 1.76 ORCHESTRATE: your sketch stays as you played it; what plays is built from it each time
bool hasOrchestration(const Doc&);
Doc playedDoc(const Doc&);
int orchestrateBars(Doc&, int fromBar, int toBar, const VoiceSplit&, const std::vector<std::vector<int>>& players, const std::vector<int>& patterns, bool ideaAround, const std::vector<RGrid>* grids = nullptr);   // the voices there and who plays them, into the layer
void unorchestrate(Section&);
int dropKeptBars(Plan&, const std::vector<int>& parts, int a, int b);   // 1.84.6: your hand-written bars of these instruments go
std::vector<int> orchChangedParts(const Section& before, const Section& after);   // 1.84.6: the instruments of the voices that changed
std::vector<int> voicesDoing(const Plan&, int section, int job);   // 1.84.6: job 1 rhythm, 2 melody
std::vector<int> ideaParts(const Plan&, int idea);
void ideaTakesOver(Plan&, int section, int idea, int job);   // 1.84.6: a chosen idea replaces what did its job there
std::string ideaReplaces(const Plan&, int section, int idea, int job);   // 1.84.6: what it replaces (empty: nothing to ask)
// 1.78 live: your keys into your voices, each on its instruments in its rhythm (handled false: the idea answers)
std::vector<float> voiceCentres(const Doc&, int section);
LiveRecipe orchLive(const Song&, const Plan&, int section, int part, const std::vector<int>& keys, int velocity, double beat, const std::vector<float>& centres, bool& handled);                                      // a section back to its idea                                         // the song as it plays: your voices on the instruments you chose
std::vector<std::vector<SNote>> sketchVoices(const Doc&, int fromBar, int toBar);   // your sketch's notes there, by voice   // those bars as whole sections (split off as A.1, nothing else changes)

// ---------------------------------------------------------------- 1.73: my palette
// how a passage sounds, under a name, to use again in any song: its section's idea, lead and percussion (copies, so they
// come along), ensemble, colour, knobs, speed, flourish and every instrument you changed. Never your notes
struct PaletteEntry {
    std::string name;
    Section look;
    Idea idea, lead, perc; bool hasLead = false, hasPerc = false;
    IdeaTweak ideaTweak, leadTweak;
    int colour = 0, ensemble = 0, changed = 0;
};
PaletteEntry paletteFrom(const Doc&, int section, const std::string& name);
std::string paletteSummary(const PaletteEntry&);
int usePalette(Doc&, int fromBar, int toBar, const PaletteEntry&);   // the sections it went on

// ---------------------------------------------------------------- 1.1: transitions and endings
enum class Transition { None = 0, Riser, Swell, Pickup, DrumFill, SilenceHit, Modulation, StringRun, HarpGliss, BrassRip, FallingRun, Count };   // 1.73: the runs and glissandos
bool transitionIsRun(Transition);              // 1.73: a run or glissando (its notes follow Section::runScale, its length runBeats)
const char* runScaleName(int scale);           // 1.73: "The chord's scale", "Pentatonic", "Whole tone", "Chromatic", "Harmonic minor"
const char* runScaleSays(int scale);
constexpr int kRunScales = 5;
const char* transitionName(Transition);
const char* transitionSays(Transition);
enum class Ending { AsWritten = 0, BigHit, Fade, Rit, Picardy, Echo, Stinger, Count };
const char* endingName(Ending);
const char* endingSays(Ending);
// a modulation into `section`: the music from there on moves up `semitones`, with a dominant before it
void modulateInto(Doc&, int section, int semitones);
void addTransitions(const Song&, const Plan&, Arrangement&);
void applyEnding(const Song&, const Plan&, Arrangement&);

// ---------------------------------------------------------------- 1.1: divisi, why, score
void applyDivisi(const Song&, const Plan&, Arrangement&);
// "Viola, E4: the 3rd of C, just under the tune, because the idea is Lush strings..."
std::string whyNote(const Doc&, const Arrangement&, int part, const PNote&);
std::string whyCell(const Doc&, const Arrangement&, int section, int part);
// notation: a part's notes in bars, as notes and rests a score can show (12 units per beat)
struct NEvent {
    int bar = 0; int at = 0, units = 12;        // position in the bar and length, in 1/12 beats
    std::vector<int> pitches;                  // empty: a rest
    int type = 4;                              // 1 whole, 2 half, 4 quarter, 8, 16, 32
    int dots = 0; bool triplet = false;
    bool tieStart = false, tieStop = false;
    Art art = Art::Auto; int vel = 90;
};
// 1.74 Find the rhythm: what you meant to play, beat by beat (8ths, 16ths, 32nds, triplets, mixed), with your early or
// late playing taken out. starts/ends in beats (ends may be empty: lengths stay). Returns the snapped starts and ends.
struct RhythmPick { double from = 0, to = 0; int points = 1; bool compound = false; bool used = false; };   // points -3: quarter triplets
struct RhythmFound { std::vector<double> starts, ends; std::vector<RhythmPick> picks; double early = 0; int moved = 0; };   // early: seconds (+: ahead)
RhythmFound findRhythm(const Song&, const std::vector<double>& starts, const std::vector<double>& ends, bool fixTiming = true);
std::string rhythmSays(const RhythmPick&);
std::vector<NEvent> notation(const Song&, const std::vector<PNote>&, int fromBar, int toBar, int lowest = 0, int highest = 127);
int keyFifths(int tonic, int mode);            // the key signature: sharps (+) or flats (-)
// MusicXML for Sibelius, Dorico, MuseScore, Finale: every part that plays, with dynamics and articulations
std::string musicXml(const Doc&, const Arrangement&);

// ---------------------------------------------------------------- articulation maps
std::vector<ArtMap> presetMaps();                      // ready-made maps for popular libraries
std::string defaultMapFor(int part);                   // Symphony Series for each instrument

} // namespace bt
