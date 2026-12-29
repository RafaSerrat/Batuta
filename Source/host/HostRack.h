// 1.5: instruments inside Batuta. Any output can play an instrument plug-in Batuta loads itself (Kontakt,
// Spitfire, BBC SO...) instead of a Logic track. Batuta writes that output's notes, key switches and dynamics
// straight into it, the same way Batuta Link does, and mixes its sound into Batuta's own output. Outputs without
// an instrument still play through their Links; a Link on a hosted output stays quiet.
//
// From Sonotation's hosting (listing the instruments without loading them, loading, saving, their windows), plus:
// one instrument per output, and several processor cores: the instruments that are playing are shared out
// between worker threads each block, so 60 Kontakts don't all wait on one core.
//
// Threads: loading, removing and the windows are the message thread's; the audio thread plays what's loaded
// (a slot being swapped is skipped for that block, silent).
#pragma once
#include <cmath>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../link/OutputFeed.h"
#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <thread>
#include <vector>

class HostRack {
public:
    static constexpr int kSlots = batuta::kOutputs;   // every output, and (1.71.2) the 8 second tracks after them

    HostRack();
    ~HostRack();

    // ---- the instruments on this computer: on a Mac macOS's own list of Audio Units (instant, nothing loaded);
    // elsewhere the VST3 instruments in the usual folders
    const std::vector<juce::PluginDescription>& instruments();
    void rescan() { listed = false; }

    // ---- per output (message thread)
    void load(int output, const juce::PluginDescription& desc, std::function<void(bool ok, const juce::String& error)> done = {},
              const juce::String& stateBase64 = {});
    void remove(int output);
    // 1.71.2: the same instrument, with the same patch, on another output (a second track)
    bool clone(int from, int to, std::function<void(bool ok, const juce::String& error)> done = {});
    bool has(int output) const { return output >= 0 && output < kSlots && slots[(size_t) output].desc != nullptr; }
    bool loaded(int output) const { return output >= 0 && output < kSlots && slots[(size_t) output].inst != nullptr; }
    bool loading(int output) const { return output >= 0 && output < kSlots && slots[(size_t) output].pending > 0; }
    juce::String name(int output) const;      // "Kontakt 8" (empty: none)
    // 1.5: what is loaded in it, as far as Batuta can read it without help: the plug-in, its maker, its program, and
    // any instrument file names in its saved state ("Symphony Series - Violins.nki"). Message thread (reads its state).
    juce::String patchText(int output) const;
    // 1.9.7: a plug-in that names its articulations on a control of its own ("Technique", "Articulation"): their names, in
    // order, and that control. Batuta then switches articulations by turning it (CC 119 from Batuta: step n)
    struct ParamArts { int param = -1; int steps = 0; juce::String paramName; juce::StringArray names; };
    ParamArts articulationParam(int output) const;
    void useArticulationParam(int output, int param, int steps);   // -1: off
    static constexpr int kArtCC = 119;
    static bool patchKnown(const juce::String& patchText);   // 1.14: the text names a patch or library (not only the plug-in)
    static juce::StringArray namesInState(const juce::MemoryBlock& state);   // the .nki/.nkm/.nkb names inside a saved state
    juce::String problem(int output) const;   // "Not found on this computer"... (empty: fine)
    void showWindow(int output, const juce::String& title);
    void closeWindows();
    bool windowOpen(int output) const { return output >= 0 && output < kSlots && slots[(size_t) output].window != nullptr; }
    float level(int output) const { return output >= 0 && output < kSlots ? slots[(size_t) output].meter.load() : 0.0f; }
    // 1.70.4: the Mixer's meters: each instrument after its fader (the loudest sample of the last block), and Batuta's whole
    // output, left and right. Only read: nothing here changes the sound
    int notesIn(int output) const { return output >= 0 && output < kSlots ? slots[(size_t) output].notesIn.load(std::memory_order_relaxed) : 0; }
    float levelPost(int output) const { return output >= 0 && output < kSlots ? slots[(size_t) output].post.load(std::memory_order_relaxed) : 0.0f; }
    std::atomic<float> masterPeakL {0.0f}, masterPeakR {0.0f};
    bool isActive(int o) const { return slots[(size_t) o].active; }
    double tailOf(int o) const { return slots[(size_t) o].tailLeft; } int soundingOf(int o) const { return slots[(size_t) o].soundingCount; }
    bool resting(int o) const { return loaded(o) && slots[(size_t) o].tailLeft <= 0 && !slots[(size_t) o].shown.load(); }   // 1.11: the tests
    std::atomic<float> master { 1.0f };    // 1.25: the Console's MASTER fader
    std::atomic<float> outGain { 1.0f };   // 1.13: Batuta on its own: the instruments 8 dB down (no Logic mixer to take them down there)
    int count() const { int n = 0; for (int o = 0; o < kSlots; ++o) n += has(o) ? 1 : 0; return n; }
    int playingNow() const { return playingCount.load(); }
    float load() const { return loadNow.load(); }            // the share of the block's time the instruments took (0..1+)
    int cores() const { return (int) workers.size() + 1; }
    juce::AudioPluginInstance* instance(int output) const { return loaded(output) ? slots[(size_t) output].inst.get() : nullptr; }   // message thread

    // ---- saved with the project
    std::unique_ptr<juce::XmlElement> toXml() const;
    void fromXml(const juce::XmlElement* x, const std::vector<int>& remap = {});   // null: none; 1.69.4: remap: an older song's output numbers, the new ones
    void markShared(batuta::Shared* s) const;  // tells the Links which outputs play here

    // ---- audio thread
    void prepare(double sampleRate, int blockSize);
    void release();
    // plays every loaded instrument for this block and adds their sound into `buffer`
    struct Outs { std::array<float*, 16> L {}, R {}; };   // Batuta's audio outputs this block (null: off; R null: mono)
    void process(batuta::Shared* shared, const Outs& outs, int n, bool playing, double ppq, double bpm, const juce::AudioPlayHead::PositionInfo& pos);
    void setMix(int output, int bus) { if (output >= 0 && output < kSlots) mixOf[(size_t) output].store((uint8_t) std::clamp(bus, 0, 15), std::memory_order_relaxed); }   // message thread
    int mix(int output) const { return output >= 0 && output < kSlots ? (int) mixOf[(size_t) output].load() : 0; }
    // 1.62: "your library sounds louder or softer" (Backstage), in dB, on the sound of the instrument inside Batuta
    void setTrimDb(int output, float db) { if (output >= 0 && output < kSlots) trimDb[(size_t) output].store(std::clamp(db, -24.0f, 24.0f), std::memory_order_relaxed); }
    float volumeOf(int output) const { return output >= 0 && output < kSlots ? slots[(size_t) output].vol : 1.0f; }   // the Mixer's level now (1: 0 dB)

private:
    struct Slot {
        std::unique_ptr<juce::PluginDescription> desc;
        std::unique_ptr<juce::AudioPluginInstance> inst;
        juce::String error, savedState;
        int pending = 0;
        uint32_t generation = 0;
        std::unique_ptr<juce::DocumentWindow> window;
        batuta::OutputFeed feed;
        batuta::EchoGuard echo;       // 1.9.2: the same note struck twice within a moment: once
        std::vector<batuta::Midi> evCopy;
        juce::AudioBuffer<float> buf;
        juce::MidiBuffer midi;
        std::array<std::array<bool, 128>, 16> sounding {};
        int soundingCount = 0;
        double tailLeft = 0;          // seconds still worth playing after the last note (reverb tails)
        bool wantsOff = false;
        std::atomic<float> meter {0.0f};
        std::atomic<int> notesIn {0};   // 1.70.6: notes it was sent (a track that gets notes and makes no sound: Batuta says so)
        std::atomic<float> post {0.0f};   // 1.70.4: its level after the Mixer's fader, pan and Master (what you hear): the meters
        bool active = false;          // this block
        std::atomic<int> artParam {-1};   // 1.9.7: the plug-in's own articulation control (CC 119 turns it)
        std::atomic<int> artSteps {0};
        std::atomic<bool> shown {false};   // 1.11: its window is open: it keeps running (Kontakt's pages and buttons are run by its audio)
        float vol = 1.0f, volP = 1.0f;     // 1.62: the Mixer's volume (CC7 from Batuta), on the sound: libraries that ignore CC7 follow the faders too
        float panP = 0.0f, panM = 1.0f;   // 1.52: the Mixer's pan (-1 left .. 1 right) and the master, last block (to glide)
    };
    std::array<Slot, kSlots> slots;
    std::array<std::atomic<uint8_t>, kSlots> mixOf {};
    std::array<std::atomic<float>, kSlots> trimDb {};   // dB (0: as the library is)
public:
    std::atomic<int> echoesDropped {0};   // 1.9.2: for the report
private:
    juce::SpinLock audioLock;
    juce::AudioPluginFormatManager formats;
    std::vector<juce::PluginDescription> list;
    bool listed = false;
    double rate = 48000; int block = 512; bool prepared = false;
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);
    std::atomic<int> playingCount {0};
    std::atomic<float> loadNow {0.0f};
    void install(int output, std::unique_ptr<juce::AudioPluginInstance> inst);
    void prepareSlot(Slot&);
    void renderSlot(int o, batuta::Shared* shared, int n);

    // ---- the worker threads (one fewer than the cores: the audio thread works too)
    class PlayHead;
    std::unique_ptr<PlayHead> playHead;
    std::vector<std::thread> workers;
    std::vector<std::unique_ptr<juce::WaitableEvent>> wake;
    std::atomic<bool> quit {false};
    std::atomic<int> jobsDone {0};
    std::array<std::atomic<bool>, kSlots> claimed;   // a job taken this block (all true when idle)
    int jobCount = 0;
    std::array<int, kSlots> jobs {};
    batuta::Shared* jobShared = nullptr; int jobN = 0;
    bool jobPlaying = false; double jobPpq = 0, jobBpm = 120;
    void workerLoop(int index);
    void runJobs();
    JUCE_DECLARE_NON_COPYABLE(HostRack)
};

juce::String batutaAudioUnitName(const juce::String& identifier);   // Mac: "Maker: Name" without loading it
