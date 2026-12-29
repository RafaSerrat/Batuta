// Core data types shared by every stage of the engine.
// The engine has no JUCE dependency so it can be dropped into the plugin,
// a command-line tool, or unit tests unchanged.
#pragma once
#include <string>
#include <vector>

namespace orch {

// A transcribed note, in seconds and concert (sounding) MIDI pitch.
struct Note {
    double start = 0.0;
    double end = 0.0;
    int pitch = 60;
    float amplitude = 0.0f;   // linear 0..1, how hard it was played
    float confidence = 1.0f;  // transcriber's belief the note is real (ghost-note filter)
    float attackDb = -1.0f;   // energy jump at the onset in the audio; -1 = unknown
    int velocity = 0;         // filled by DynamicsMapper
    int voice = -1;           // filled by VoiceSplitter (0 = highest voice)
    bool rangeFixed = false;  // set when octave-shifted to fit an instrument
    bool uncertain = false;   // the engine isn't sure: shown highlighted so it can be checked quickly
    int id = -1;              // stable identity for editing (survives re-voicing)
    int velocityOverride = -1; // set by hand in the editor; -1 = from your playing
    int lockedVoice = -1;     // written by Continue for one line: keeps that line instead of being re-split
};

// A time signature from this bar on (bar 0 = the first bar).
struct MeterChange { int bar = 0; int num = 4, den = 4; };

struct CCPoint { double time; int value; };          // 0..127
struct BendPoint { double time; int value; };        // -8192..8191

// One orchestral part = one MIDI track in Logic.
struct Part {
    std::string name;
    int channel = 0;
    int lowest = 0, highest = 127;   // sounding range of the instrument
    std::vector<Note> notes;
    std::vector<CCPoint> cc1;        // mod wheel (dynamics in most orchestral libraries)
    std::vector<CCPoint> cc11;       // expression
    std::vector<BendPoint> bend;
    int rangeFixes = 0;
    // filled by the arranger
    std::string instrument, seat;    // "violin", "violin1"
    int role = 0;                    // 0 melody, 1 harmony, 2 bass, 3 chords
    int sourceVoice = -1;            // the line it plays (-1 = every note)
    int octave = 0;                  // octaves above (+) or below (-) the line
    bool doubling = false;           // doubles a line another instrument carries
    bool resting = false;            // this colour leaves it silent
    int volume = -1, pan = -1;       // CC7 / CC10 at the start, -1 = not written
};

struct AudioBuffer {
    double sampleRate = 44100.0;
    std::vector<float> samples;      // mono
    double duration() const { return samples.size() / sampleRate; }
};

// Frame-wise loudness of the source recording.
struct Envelope {
    double hopSeconds = 0.0;
    std::vector<float> db;           // dBFS per frame
    float at(double t) const;        // linear interpolation, -120 outside
};

} // namespace orch
