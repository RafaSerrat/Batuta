#pragma once
#include "Types.h"
#include <string>

namespace orch {

// Standard MIDI File, type 1, one track per part. Logic imports each
// track as its own instrument track. Times are written on a fixed tempo grid.
struct MidiKeySig { double time; int sharps; bool minor; };
struct MidiMarker { double time; std::string text; };
struct MidiWriteSettings {
    double tempoBpm = 120.0;
    int timeSigNum = 4, timeSigDen = 4;
    std::vector<MeterChange> meterChanges;   // later time signatures, by bar
    int ppq = 960;
    bool writeCC1 = true, writeCC11 = true, writeBend = true;
    std::vector<MidiKeySig> keys;      // key signatures (conductor track)
    std::vector<MidiMarker> markers;   // chord names and key changes (conductor track)
};
void writeMidi(const std::string& path, const std::vector<Part>& parts, const MidiWriteSettings& s);

// Reads every note from a MIDI file (any type, tempo changes honoured).
// Used for poly mode: import the notes from NeuralNote, Logic, Melodyne, etc.
// Velocity becomes amplitude so the dynamics stage can recalibrate it.
struct MidiFileInfo {
    double bpm = 0; int num = 0, den = 0;    // the first tempo and time signature, 0 = none
    std::vector<MeterChange> changes;        // later time signatures, by bar
};
std::vector<Note> readMidiNotes(const std::string& path, MidiFileInfo* info = nullptr);

} // namespace orch
