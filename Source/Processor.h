// Batuta: the instrument on its own track. It keeps your document (the song,
// the plan, the outputs, the dynamics), arranges it, and makes it reachable:
//   - every Batuta Link reads its output from the Link channel
//   - its own MIDI output plays output N on channel N (Logic's Internal MIDI In)
//   - drag the parts out as MIDI
// Chords you play on its track are arranged live for every output.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/Music.h"
#include "link/LinkChannel.h"
#include "link/Players.h"
#include "host/HostRack.h"
#include <array>
#include <atomic>
#include <memory>
#include <map>
#include <functional>

class BatutaProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    BatutaProcessor();
    ~BatutaProcessor() override;

    // ---- plugin
    void prepareToPlay(double, int) override;
    void releaseResources() override { hostRack.release(); }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    using AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Batuta"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    bool loadState(const void*, int);   // 1.84.1: the same, saying whether the song could be read (nothing changes when it can't)
    void startFreshSong();              // 1.84.1: a song of its own: no file yet (the first Save asks for a name), its own safety copies
    bool takeRecoveryWarning() { return recWarn.exchange(false); }   // 1.84.1: the safety copies keep failing (said once)

    // ---- the document (message thread only)
    const bt::Doc& doc() const { return d; }
    // Every change goes through edit(): it keeps an undo step, re-arranges and publishes.
    void edit(const juce::String& what, const std::function<void(bt::Doc&)>& change, bool undoable = true);
    void setDocNoUndo(const bt::Doc& nd) { d = nd; changed(); }
    bool undo(); bool redo();
    bool canUndo() const { return !undoStack.empty(); }
    int undoCount() const { return (int) undoStack.size(); }
    bool canRedo() const { return !redoStack.empty(); }
    uint64_t docStamp() const { return editSerial; }   // 1.14: changes with every edit
    uint64_t editSerial = 0;
    std::array<bool, batuta::kDupBase> wasHosted {};   // 1.15
    // 1.69.15: the safety net. Batuta keeps its own copies of the song (Music > Batuta > Recovery), whatever the DAW saves:
    // a few seconds after you stop changing things (in the background), and a last one when the track goes. A Batuta that
    // comes back without its song (the DAW's undo of a deleted track, a project not saved) offers it back
    struct Recovered { juce::File file; juce::String title, track; juce::int64 when = 0; bool closed = false, sameSong = false, withInstruments = false; };
    std::vector<Recovered> recoveredSongs(int maxN = 12) const;               // the newest copies, every song
    bool bringBack(const juce::File& f);                                        // open a copy (keeps the instruments loaded now when it has none)
    bool takeRecoveryOffer(Recovered& r);                                       // once: a copy worth offering to this Batuta
    juce::String recoveryId() const { return recId; }
    void updateTrackProperties(const TrackProperties& t) override { const juce::ScopedLock sl(trackLock); trackName = t.name.value_or(juce::String()); }   // 1.69.15: the DAW track's name, for the copies
    juce::String trackNameNow() const { const juce::ScopedLock sl(trackLock); return trackName; }
    static juce::File recoveryFolder();
    juce::File savedSong; uint64_t savedStamp = 0;   // 1.14: the song file this song was last saved to or opened from (the app asks before closing)
    juce::String undoName() const { return undoStack.empty() ? juce::String() : undoStack.back().name; }
    bool openFile(const juce::File&, juce::String& message);
    void loadTestSong();
    void loadDemo(int which);   // demoNames()
    void newSong(const std::string& title, bool showcase = false);   // an empty song in Logic's tempo and time signature (1.67 showcase: on the opening idea)
    static void openOnShowcase(bt::Doc& d);   // 1.67: the idea Batuta opens on (one that moves through the key while you hold a chord)
    // ---- 1.1: LEARN TEMPO MAP: while Logic plays, Batuta writes down its tempo beat by beat
    std::atomic<bool> learningTempo {false};
    std::array<std::pair<float, float>, 16384> heardTempo {};
    std::atomic<int> heardCount {0};
    std::atomic<int> takesDone {0};   // 1.70.6: recordings finished (the chords question is asked only after one)
    double lastHeardBeat = -1e9;
    bool hostWasPlayingA = false, hostWasPlayingM = false;   // 1.65: the DAW's tempo changes, heard on every pass (audio, message thread)
    int adoptHeardTempo();                                   // 1.65: a pass of the DAW with tempo changes: the song takes them
    bool learnSawPlay = false;
    void startLearnTempo() { heardCount.store(0); lastHeardBeat = -1e9; learnSawPlay = false; learningTempo.store(true); }
    int finishLearnTempo();
    void syncLibraries(const std::array<bt::Output, bt::kParts>& before);   // calibration follows the library   // the tempo changes it heard (written into the song), -1 if it heard nothing
    std::atomic<bool> tooLong {false};   // a track has more events than a Link can hold
    std::atomic<bool> timelineMismatch {false};   // Logic's tempo / time signature differ from the demo's (the window says so once)
    bool timelineWarned = false;
    // The final result as MIDI: every output (or only one), notes and controllers, never the key switches.
    juce::File exportMidi(const juce::File& where, int onlyOutput = -1, double from = 0, double to = -1) const;
    juce::File exportMidiPick(const juce::File& where, const std::array<bool, batuta::kDupBase>& pick) const;   // 1.71.2: any output   // only the outputs ticked
    bool outputHasNotes(int o) const { return o >= 0 && o < batuta::kOutputs && !scores[(size_t) o].events.empty(); }
    int exportEach(const juce::File& folder, double from = 0, double to = -1) const;   // a file per output
    juce::String lastMessage;                               // shown in the header

    const bt::Arrangement& arrangement() const { return arr; }
    const std::vector<bt::Warning>& warnings() const { return warns; }   // CHECK in Sections
    bt::Arrangement arrangementWith(bt::Colour c) const { return bt::arrange(d.song, d.plan, c); }
    bt::Arrangement arrangementFull() const { bt::Plan p = d.plan; p.allOn(); return bt::arrange(d.song, p, bt::Colour::Balanced); }   // the whole orchestra, balanced
    const bt::OutputScore& score(int o) const { return scores[(size_t) std::clamp(o, 0, batuta::kOutputs - 1)]; }

    // ---- articulation maps: ready-made + yours (saved in Music/Batuta/Articulation Maps)
    const std::vector<bt::ArtMap>& maps() const { return allMaps; }
    void shareNow() { while (shareWritingPtr->load()) juce::Thread::sleep(2); shareDirty = true; writeShared(); while (shareWritingPtr->load()) juce::Thread::sleep(2); }   // 1.10: the tests (1.53: waits for the file)
    const bt::ArtMap* map(const std::string& id) const { return bt::findMap(allMaps, id); }
    std::string saveAsMine(const bt::ArtMap&, const juce::String& name);   // returns the new id
    int mapSharers(int output) const;      // 1.2: how many other outputs use this output's map
    std::string ownMapFor(int output);     // 1.2: this output on a map of its own (a copy when others share it, or it's ready-made); its id
    void updateMine(const bt::ArtMap&);
    void deleteMine(const std::string& id, const std::string& replaceWith = {});   // 1.14: a map of yours, gone (outputs move to replaceWith, or plain notes)
    juce::File templateFile(const juce::String& name) const { return templatesFolder().getChildFile(juce::File::createLegalFileName(name) + ".batutaoutputs"); }
    juce::File mapsFolder() const;
    // 1.4.6: output templates: your libraries and maps for every output, saved once, loaded in any song
    juce::File templatesFolder() const;
    bool saveOutputTemplate(const juce::String& name, juce::String& message);
    juce::Array<juce::File> outputTemplates() const;
    bool loadOutputTemplate(const juce::File& f, juce::String& message);
    bool importLogicArticulationSet(const juce::File&, juce::String& message);
    bool importCubaseExpressionMap(const juce::File&, juce::String& message);   // 1.82
    std::string lastImported;
    void reloadMaps();
    // 1.3.1: an articulation as the menus show it: "Con sordino  \u2713" when the library of the output playing this
    // instrument has it, "Con sordino  \u2192 Sustain" when it plays the nearest one instead (no map: just the name)
    juce::String artChoiceLabel(int part, bt::Art a) const;
    bool artInLibrary(int part, bt::Art a) const;   // the library of the output playing this instrument has it (mapped)

    // ---- learn and test (articulation maps)
    void startLearn(int output, bt::Art a) { learnOutput.store(output); learnArt.store((int) a); learnedKind.store(-1); }
    void stopLearn() { learnOutput.store(-1); }
    bool learning() const { return learnOutput.load() >= 0; }
    int learnTarget() const { return learnOutput.load(); }
    bt::Art learnArticulation() const { return (bt::Art) learnArt.load(); }
    bool takeLearned(int& kind, int& d1, int& d2);          // what you pressed: kind 0 key, 1 CC
    bool testOutput(int output, juce::String& message);     // plays each articulation on that output
    bool testLevel(int output, int cc, juce::String& message);
    std::atomic<int> liveLine {-1};   // the role of the line Sketch's pencil draws into (live: "only this line")   // a held chord at this mod wheel level (CALIBRATE)

    // ---- hearing a draft (the close-up window): plays `draft` without changing your document
    void tapStep(const bt::Doc& draft, int part, double from, double to);
    void tapNote(const bt::Doc& draft, int part, int pitch, int velocity, bool second = false, bt::Art art = bt::Art::Auto);   // 1.52: one note of the close-up heard as you place or move it   // 1.18: one step of the close-up, heard on its own output (nothing else restarts)
    void auditionRefresh(const bt::Doc& draft, int soloPart, int soloWhich = 0);   // 1.17: the same audition, its notes changed (no restart)
    void auditionDoc(const bt::Doc& draft, int soloPart, double from, double to, bool loop, int soloWhich = 0);   // 1.71.3 soloWhich: 0 both, 1 the instrument, 2 its second track
    void writeDraftScores(const bt::Doc& draft, int soloPart, int soloWhich);   // 1.71.3: with the second tracks, as the song plays them
    bool secondPlaying(int part) const { const int o = bt::outputOfPart(d, part); const int c = o >= 0 ? secondTrackOf(o) : -1; return c >= 0 && dupLive[(size_t) c]; }   // 1.71.3
    void stopAudition();
    bool auditioning() const { return auditionOn; }

    // ---- playing
    bool hostPlaying() const { return playing.load(); }
    bool hostRecording() const { return recording.load(); }
    std::atomic<int> tapping {0}, tapResultMs {-1};   // 1.4.6: measuring how late your takes land: taps still wanted; the result
    std::atomic<bool> tapReset {false};
    std::vector<double> tapOffs;                     // (the audio thread's)
    std::atomic<bool> captureArmed {false};
    // 1.4.8: one keyboard from Batuta's track and the Links' tracks: each key once
    std::array<uint8_t, 128> dHeld {}, dOffSrc {}; std::array<uint64_t, 128> dOnNs {}, dOffNs {};   // held by: 1 Batuta's track, 2 a Link
    uint32_t keyInRead = 0; bool keyInStarted = false;
    bool recordingNow = false;   // 1.4.9 (the audio thread's)   // CAPTURE: what Logic plays on Batuta's track goes into the sketch (no recording needed)
    bool capturing() const { return captureArmed.load() && (hostPlaying() || previewing()); }
    // 1.2 REC with a click: a count-in on Batuta's track, then Batuta plays from `from` and records
    // 1.2: REC's count-in is the start of Batuta's own playback, `countIn` beats before where you record: one clock
    // for the click, the count-in and the music (they can't drift apart). Nothing is recorded before `from`.
    void beginCountIn(double from);
    void cancelCountIn() { recFrom.store(-1.0e9); countInLeftBeats.store(0); }
    std::atomic<double> recFrom {-1.0e9};   // the beat recording starts at (after the count-in)
    std::atomic<double> hostTempoAny {0};    // Logic's tempo, playing or stopped
    std::atomic<int> countInLeftBeats {0};   // the beats still to count (0: none), for the REC button
    std::atomic<bool> anchorPreview { false };   // 1.9.4: the count-in starts on the first block Batuta plays (none of its clicks lost)
    bool recStartedPlay = false;   // Batuta's REC started Batuta's own playback (REC again stops it)
    bool importFile(const juce::File&, double atBeat, juce::String& message);   // add a MIDI file to this song
    // the take you're recording on Batuta's track right now (message thread): shown in Sketch, then added
    struct Take { std::vector<bt::SNote> notes; std::map<int, bt::SNote> open; bool active = false;
                  std::vector<std::pair<double, float>> wheel; bool wheelMoved = false; double startBeat = -1; double countInAt = -1.0e9;
                  double lastBeat = -1.0e9;
                  std::vector<bt::FxMark> fx; std::map<int, int> fxOpen; };   // 1.69.1: the effect keys you played while recording   // 1.65: the beat the take had reached when last seen going (a chord still held when it stops ends there)   // your mod wheel during the take
    struct TimingDbg { double beat = 0, blockBeat = 0; int sample = 0, n = 0; uint8_t kind = 0; bool prev = false; uint64_t ns = 0; };   // 1.9.2: clicks and recorded keys, for the report
    std::array<TimingDbg, 128> tdbg {}; std::atomic<uint32_t> tdbgN {0};
    void tlog(uint8_t kind, double beat, double blockBeat, int sample, int n, bool prev) { auto& t = tdbg[tdbgN.load(std::memory_order_relaxed) % tdbg.size()]; t = {beat, blockBeat, sample, n, kind, prev, batuta::nowNs()}; tdbgN.fetch_add(1, std::memory_order_relaxed); }
    // 1.9.7: every MIDI message you played lately (about the last 4000), for a report that can be replayed note for note
    struct KeyLog { uint64_t ns = 0; double beat = 0, sec = 0; uint8_t st = 0, d1 = 0, d2 = 0; bool hostPlaying = false, batutaPlaying = false; };
    std::array<KeyLog, 4096> keyLog {}; std::atomic<uint32_t> keyLogN {0};
    void klog(const juce::MidiMessage& m, double beat, double sec, bool host, bool own) {
        const auto* r = m.getRawData(); if (m.getRawDataSize() < 1) return;
        auto& k = keyLog[keyLogN.load(std::memory_order_relaxed) % keyLog.size()];
        k = {batuta::nowNs(), beat, sec, r[0], (uint8_t) (m.getRawDataSize() > 1 ? r[1] : 0), (uint8_t) (m.getRawDataSize() > 2 ? r[2] : 0), host, own};
        keyLogN.fetch_add(1, std::memory_order_relaxed);
    }
    int takeAlignMs = 0;      // 1.9.1: the last take was this late, and was moved onto the beat
    int lastInstrumentLine = -1;   // 1.50: the last take on one instrument went into this line (its name in the message)
    int takeFromBar = -1, takeToBar = -1;   // 1.75: the bars of the last take (Magic piano opens on them)
    int takeWheelLines = 0;   // the last take: which curve took your mod wheel (1 rhythm, 2 melody, 3 both, 4 flourish, 8 that one instrument's own; 0 none)
    const Take& take() const { return takeNow; }
    void pollTake() { followTake(); }
    void pollTimeline() { followHostTimeline(); }   // (the timer does it; tests call it)
    void pollCursor();   // (the timer does it; tests call it): the cursor for live playing   // (the editor's timer does it; tests call it)
    // 1.71.2: a second track inside Batuta: "Violin I 2", the same instrument, plays the lead where Violin I also has the
    // rhythm. Returns its number (0-7), -1 when there's no room; message says what happened
    int makeSecondTrack(int output, juce::String& message);
    void removeSecondTrack(int c);
    void addSecondTrack(int o, std::vector<int>& outs, std::vector<bt::OutputScore>& sc) const;
    int secondTrackOf(int output) const { for (int c = 0; c < bt::kDupTracks; ++c) if (d.dupOf[(size_t) c] == output) return c; return -1; }
    void acceptSecondTracks();         // a copy of a track that asked to be a second track (the timer does it; tests call it)
    double hostBeat() const { return beatNow.load(); }
    double previewBeat() const;
    bool previewing() const;
    void startPreview(double fromBeat);
    void stopPreview();
    double playheadBeat() const { return hostPlaying() ? hostBeat() : previewing() ? previewBeat() : cursorBeat; }
    double cursorBeat = 0;                                   // where you clicked last
    bool loopOn = false; double loopFrom = 0, loopTo = 0;    // LOOP: Batuta's own playback goes round these beats
    float startBeat() const { return 0.0f; }

    // live
    std::atomic<bool> liveOn {true};    // your keyboard plays live (always on since 1.1: there's no LIVE button)
    juce::AudioParameterBool* liveParam = nullptr; bool liveParamWas = false;
    // ---- knobs: 17 parameters for Logic's Smart Controls, automation and NKS knob pages, kept in step with the
    // document both ways (turn a knob: the window changes; change it in the window: the knob follows)
    struct Knob { juce::RangedAudioParameter* p = nullptr; float last = -1; };
    std::array<Knob, 17> knobs {};
    void makeKnobs();
    void syncKnobs();                      // message thread (timer)
    float knobPlain(int k) const;          // the value the document says
    void knobApply(int k, float plain);    // a knob moved: the document follows
    static bool knobShapesSong(int k);     // 1.4.10: not automatable, and never changed by Logic while it plays
    bool knobsMoved = false;
    int hostKnobCount = 0;                 // Logic changed (or tried to change) a knob: the window says so
    juce::String hostKnobText;
    std::vector<std::string> styles() const;              // idea families shown, in order
    std::vector<int> ideasOfStyle(const std::string&) const;
    std::atomic<int> knobWheel {-1};       // the Dynamics knob: like your mod wheel
    int knobDynamics = 64;
    int pianoPedal = 0;                    // your sustain pedal for the pianos (pedalUse 2)
    void setLive(bool on) { liveOn.store(on); if (liveParam && liveParam->get() != on) { liveParam->setValueNotifyingHost(on ? 1.0f : 0.0f); } liveParamWas = on; }
    std::atomic<int> liveChoice {-2};                        // what live playing follows while Logic is stopped: -2 the section at the cursor, -1 LIVE, or a section
    std::atomic<double> cursorNow {0};                       // 1.2: the cursor, for the audio thread (live follows the section you stand on)
    double cursorSeen = -1;
    std::atomic<uint64_t> heldLo {0}, heldHi {0};
    std::atomic<uint32_t> liveSerial {0};
    // 1.18: a step clicked in the close-up: the message thread fills it, the audio thread plays it (tapState 1: waiting)
    std::atomic<int> tapState {0}; batuta::LiveCopy tapCopy; int tapOut = -1; int64_t tapLetGo = -1; int tapRinging = -1;   // 1.53: the output whose tap rings now (audio thread)
    std::array<std::atomic<uint32_t>, bt::kParts> outNotes {};   // notes sent per output (meters)

    batuta::Shared* channel() const { return shared; }
    bool linkAlive(int output) const;
    int linkedCount() const;
    void pollAvailability();   // (the timer does it; tests call it)
    void forgetLinks();        // every output counts again until Links play
    // outputs Batuta is sending live notes to whose Link was running earlier and isn't now (Logic put the track to sleep)
    std::vector<int> sleepingLinks();
    std::array<bool, batuta::kOutputs> seenLink {};
    juce::String linkTrackName(int output) const;

    // what Logic's timeline says where it plays: time signature, the start of the bar, tempo
    std::atomic<int> hostNum {0}, hostDen {0};
    std::atomic<double> hostBarPpq {-1}, hostTempo {0};
    int hostSeenBar = -1;       // message thread: the last bar checked
    void followHostTimeline();
    void followTake();
    std::function<void(int)> onTake;   // the editor says "N notes recorded into your sketch"
private:
    bt::Doc d;
    struct Step { juce::String name; bt::Doc doc; };
    std::vector<Step> undoStack, redoStack;
    juce::uint32 lastEditMs = 0;
    // 1.69.15: the safety net
    juce::String recId = juce::Uuid().toString();
    // 1.86: the song for a DAW that asks from another thread (autosave, pluginval): a copy made on the message thread
    std::unique_ptr<juce::XmlElement> rackCache; bool rackDirty = true; int rackSeenCount = -1; bool rackSeenWindow = false;   // 1.86.2
    juce::SpinLock stateCacheLock; juce::MemoryBlock stateCache; uint64_t stateCacheSerial = ~(uint64_t) 0; juce::uint32 stateCacheMs = 0;
    void refreshStateCache();
    juce::int64 stateSavedAt = 0;                 // when the DAW last asked for the song (0: never, a new Batuta)
    uint64_t recSerial = 0;                       // the edit last copied
    std::shared_ptr<std::atomic<int>> recFails = std::make_shared<std::atomic<int>>(0);   // 1.84.1: copies that couldn't be written, in a row
    std::atomic<bool> recWarn { false }; bool recWarned = false; juce::uint32 recRetryMs = 0;
    juce::uint32 bornMs = juce::Time::getMillisecondCounter();
    bool recOn = false, recChecked = false, recOfferTaken = false;
    juce::CriticalSection trackLock; juce::String trackName;
    std::vector<Recovered> recOffer;
    std::unique_ptr<juce::ThreadPool> recPool;
    std::unique_ptr<juce::XmlElement> stateXml(bool withInstruments);
    void saveRecovery(bool last);
    void checkRecovery();
    bool songIsEmpty() const;
    bt::Arrangement arr;
    std::array<bt::OutputScore, batuta::kOutputs> scores;   // the 24 outputs, then the second tracks
    std::vector<bt::ArtMap> allMaps;
    std::array<bool, 128> autoArtSet {};   // 1.9.7: the plug-in's articulation control looked up for this slot
    std::vector<bt::ArtMap> docMaps;   // your maps this project uses (kept in the project)
    void changed();                    // re-arrange and publish
    void publish();
    void timerCallback() override;

    batuta::Shared* shared = nullptr;
    bool privateChannel = false;   // 1.44: a second Batuta in the same DAW: a channel of its own
    static std::atomic<BatutaProcessor*>& channelOwner() { static std::atomic<BatutaProcessor*> o {nullptr}; return o; }

    // ---- what the audio thread uses (swapped in under a spin lock)
    struct Snapshot {
        std::array<std::vector<batuta::Event>, batuta::kOutputs> events;
        std::vector<std::array<bt::CellInfo, bt::kParts>> cells;   // per section
        std::vector<std::vector<float>> voiceCentre;   // 1.78: per section, Orchestrate's voices' middles (empty: not orchestrated)
        bool magicPiano = false;                       // 1.78: recording as Orchestrate: a piano, except where you orchestrated
        std::vector<std::array<bt::CellInfo, bt::kParts>> cellsR, cellsLive, cellsLiveR;   // 1.9.8: the same for the other plans (the Mixer follows them)
        const bt::CellInfo* played(const bt::Plan* pl, int section, int p) const {   // 1.9.8: how a track really plays there
            const auto* v = pl == &plan ? &cells : pl == &planR ? &cellsR : pl == &live ? &cellsLive : pl == &liveR ? &cellsLiveR : nullptr;
            return v != nullptr && section >= 0 && section < (int) v->size() && p >= 0 && p < bt::kParts ? &(*v)[(size_t) section][(size_t) p] : nullptr;
        }
        std::vector<int> sectionBars;                               // start bar of each section
        std::array<int, batuta::kOutputs> outputPart {};
        std::array<int, batuta::kOutputs> chanOf {};                 // each channel's output (a second track: the output it copies; -1 unused)
        std::array<bool, batuta::kOutputs> hasDup {};                // an output with a second track: it keeps the rhythm
        std::array<int8_t, batuta::kOutputs> outVersion {};          // 1.4: the version an output is (0 the ensemble...; -1 percussion)
        std::vector<std::array<int8_t, bt::kParts>> who;            // 1.4: per section, which version plays each instrument (1.40: bits, one per version)
        std::array<int8_t, bt::kParts> whoLive {};                   // the same for the LIVE column
        // 1.4: what each extra percussion instrument plays live in each section (from what Batuta wrote there)
        struct PercLive { bool on = false; bool tuned = false; int kind = 0; const char* id = ""; uint8_t key = 60; uint32_t pat = 0xffffffffu; uint8_t patLen = 0; float step = 0.25f; int low = 0, high = 127; uint8_t vel = 80;  uint8_t nKeys = 0; uint8_t keys[12] {}; uint8_t seqLen = 0; uint16_t seqMask[64] {};   /* 1.69.2: each step's keys (the toms: high, middle, low) */ };
        std::vector<std::array<PercLive, bt::kMaxExtra>> percLive;
        std::map<int, std::array<PercLive, bt::kMaxExtra>> percLiveBar;   // 1.4.11: bars with an idea of their own
        std::array<PercLive, bt::kMaxExtra> percLiveLive {};
        // 1.56: what each instrument plays in the written song, in the same example bars: its rhythm in the bar (16ths),
        // how many notes it strikes together, whether it holds. Live plays the same, so live and playback match
        struct PartLive { bool on = false, held = false; uint32_t pat = 0; uint8_t patLen = 0; uint8_t count = 0; std::array<int8_t, 6> tp {}; float step = 0.25f; };   // step: the pattern's grid in beats (16ths; 8ths in long bars)
        std::vector<std::array<PartLive, bt::kParts>> partLive;
        std::map<int, std::array<PartLive, bt::kParts>> partLiveBar;
        std::array<PartLive, bt::kParts> partLiveLive {};
        std::array<int, bt::kMaxExtra> extraPerc {};      // 1.9.5: which percussion instrument each extra output is (-1: none)
        std::array<int, bt::kMaxExtra> percStandOut {};   // 1.9.2: the output that stands in for a percussion instrument with no library (-1: none)
        struct Fit { bool set = false; int oct = 0, lo = 0, hi = 127; };
        std::array<Fit, batuta::kDupBase> outFit {};                          // 1.15: each output's own keys
        std::array<bool, batuta::kOutputs> outSilent {};                  // 1.5: muted, or another output is soloed               // 1.5: the LIVE column (PLAY IT)
        // 1.5: the orchestra's drums live too (bass drum, snare, cymbals, toms): their pattern in the idea, on their key
        std::vector<std::array<PercLive, bt::kParts>> drumLive;
        std::map<int, std::array<PercLive, bt::kParts>> drumLiveBar;
        std::array<PercLive, bt::kParts> drumLiveLive {};
        std::array<bt::ArtMap, batuta::kOutputs> outputMap {};
        std::array<bool, batuta::kOutputs> hasMap {};
        std::array<int, batuta::kOutputs> crashNote {};
        std::array<bool, batuta::kOutputs> songLevels {};                 // and whether its song part sends a volume (CC7)                   // the cymbals' crash note on each output (your drum note, or General MIDI)
        bt::Song song;                                              // bars, bpm and your notes (to know what Logic plays back)
        bt::Plan plan;
        bt::Plan live;                                              // the LIVE column as a one-section plan
        bt::Plan planR, liveR;                                      // the same, the rhythm keeping its instruments (outputs with a second track)
        std::map<int, bt::Plan> barPlans;                           // bars with their own idea: the plan with that idea in its section
        double startBeat = 0;
    };
    std::shared_ptr<Snapshot> snap, nextSnap;
    std::vector<bt::Warning> warns;
    juce::SpinLock snapLock;
    std::array<batuta::ScorePlayer, bt::kParts> players;
    std::array<batuta::LivePlayer, bt::kParts> livePlayers;
    std::array<batuta::FxPlayer, 16> fxPlayers;   // 1.68: effects on keys, on Batuta's own MIDI out
    std::array<batuta::LiveCopy, batuta::kOutputs> liveNow {};
    std::vector<batuta::Midi> midiOut;
    juce::MidiBuffer out;
    double rate = 44100;
    std::atomic<bool> playing {false}, recording {false};
    // notes you play while Logic records: audio thread -> message thread
    struct RecEv { double beat; uint8_t pitch, vel; bool on; };
    std::array<RecEv, 4096> recBuf {};
    juce::AbstractFifo recFifo {4096};
    std::array<uint8_t, 128> fromRegion {};     // notes Logic plays back that are already in your sketch: not played twice
    Take takeNow;
    std::atomic<double> beatNow {0};
    std::array<uint8_t, 128> held {};
    std::array<uint8_t, 128> phys {};
    std::array<uint64_t, batuta::kOutputs> liveChordSig {};   // 1.67: the chord each output last started its figure on
    std::array<uint8_t, 12> fxGroupOfKey {}; uint32_t fxGroupNext = 0;   // 1.68: effects on keys: each key's last effect
    std::array<uint8_t, batuta::kOutputs> fxOutputs {};
    // 1.72.5: a key in your chord hand: below the split (keyboard in two), below where Smart's split is now (Smart), any key otherwise
    static bool chordHand(const bt::Plan& pl, int k) { return pl.liveTarget == 2 ? k < pl.splitLive : pl.liveTarget == 4 ? k < bt::smartSplitNow(pl.splitLive) : true; }
    bool liveHasTuneNow = true;            // 1.9.7: the idea your keys play has a tune (with the keyboard in two, the chords are below the split)      // 1.9.7: keys physically down (with latch, held keeps the chord you let go of)
    int pendingAt = -1, lastVelocity = 96, liveWheel = -1, lastStage = -1;
    std::array<int64_t, 128> pressAt {};   // when each key went down (samples): the newest leads a fast line
    int64_t sampleClock = 0;
    std::array<double, 12> livePcW {}; int64_t lastPcClock = -1;   // 1.59: how long each note has sounded under your hands lately (live's key before the song has one)
    int64_t liveOriginSample = -1;   // 1.56: when your keys went down after a rest (live's own bar, on our own)
    int newKey = -1;
    std::array<int64_t, 128> releaseAt {}; // when each key was let go (samples)
    int graceKey = -1; int64_t graceUntil = 0;   // the chord's lowest key, let go: still the bass for half a second (for a crash)
    int crashVel = 0;                      // a crash on its way to the cymbals (your velocity; 0: none)
public:
    // what the last crash did, for the screen: 1000 * (output + 1) + key, -1 no Cymbals output, -(1000 + velocity) struck too softly
    std::atomic<int> crashSeen {0}, crashSeenVel {0};
    // 1.4.11: "Save a report": what Batuta heard and did lately, to find a problem without guessing
    struct LogEv { uint64_t ns = 0; uint8_t kind = 0, a = 0, b = 0, c = 0; };
    enum LogKind : uint8_t { evKeyOn = 1, evKeyOff, evLinkKeyOn, evLinkKeyOff, evDupDropped, evAllOff, evPlay, evStop, evLiveOuts };
    std::array<LogEv, 4096> evLog {};
    std::atomic<uint32_t> evWrite {0};
    void logEv(uint8_t kind, int a = 0, int b = 0, int c = 0) noexcept {
        const uint32_t i = evWrite.fetch_add(1, std::memory_order_relaxed);
        auto& e = evLog[i % evLog.size()]; e.ns = batuta::nowNs(); e.kind = kind; e.a = (uint8_t) a; e.b = (uint8_t) b; e.c = (uint8_t) c;
    }
    std::vector<std::pair<uint64_t, juce::String>> textLog;   // message thread: edits, Logic's knob changes, links
    void logText(const juce::String& t) { textLog.push_back({batuta::nowNs(), t}); if (textLog.size() > 600) textLog.erase(textLog.begin(), textLog.begin() + 100); }
    juce::String report();             // the whole report, as text
    bool hostWasPlaying = false; int liveOutsWas = -1;
    std::array<bool, batuta::kOutputs> linkWas {};
    struct LiveSampled { std::array<Snapshot::PercLive, bt::kMaxExtra> perc; std::array<Snapshot::PercLive, bt::kParts> drums; std::array<Snapshot::PartLive, bt::kParts> parts; };
    std::map<std::string, LiveSampled> liveSampleCache;   // 1.5 (1.56: the instruments too)
    static void applyWritten(batuta::LiveCopy& c, const Snapshot::PartLive& T, const std::vector<int>& chordKeys = {}, bool chordal = false);   // 1.56 (1.59: the chord's same note)
public:
    juce::String auditPartLive(int section, int p) const {   // 1.56: the tests: what live learned from the song for a part
        auto sp = snap; if (!sp || section < 0 || section >= (int) sp->partLive.size() || p < 0 || p >= bt::kParts) return "none";
        const auto& T = sp->partLive[(size_t) section][(size_t) p];
        return juce::String(T.on ? "on" : "off") + (T.held ? " held" : "") + " count " + juce::String(T.count) + " pat " + juce::String::toHexString((int) T.pat) + "/" + juce::String(T.patLen) + " first " + juce::String(T.tp[0]) + "," + juce::String(T.tp[1]);
    }
    static BusesProperties mixBuses();
    static juce::String mixOutName(int i);          // 1.5: "3-4"
    bool mixOutOn(int i) const;                     // that audio output is on in Logic
    HostRack hostRack;
    void timerCallbackForTest() { timerCallback(); }   // the tests
    std::vector<int> heldKeys() const { std::vector<int> v; for (int k = 0; k < 128; ++k) if (held[(size_t) k]) v.push_back(k); return v; }   // the tests
    // 1.5: the articulation map for an instrument inside Batuta, found from what's loaded in it (and learned: the map
    // you choose for a patch is the one Batuta picks the next time you load that patch, in any project)
    void hostedLoadedFresh(int o) { if (o >= 0 && o < HostRack::kSlots) { patchSeen[(size_t) o].clear(); patchFresh[(size_t) o] = true; } }
    void learnMap(int o, const std::string& mapId);
    juce::String patchOf(int o) const { return o >= 0 && o < HostRack::kSlots ? patchSeen[(size_t) o] : juce::String(); }
    std::array<juce::String, HostRack::kSlots> patchSeen;
    std::array<bool, HostRack::kSlots> patchFresh {};
    std::map<juce::String, std::string> learned;
    bool learnedRead = false;
    int patchTick = 0;
    // 1.10: your orchestra and your song, shared with Synthfonía (a file, rewritten when they change)
    double hostTempoFollowed = 0;   // 1.56: Logic's tempo the song last took (it follows Logic's changes, not Batuta's own)
    bool shareDirty = true; int shareTick = 0; juce::String shareSig; std::unique_ptr<juce::XmlElement> sharedHosted;   // 1.53: the loaded instruments' states, kept
    std::shared_ptr<std::atomic<bool>> shareWritingPtr = std::make_shared<std::atomic<bool>>(false);   // 1.53: the file being written (in the background)
    std::atomic<bool>& shareWriting = *shareWritingPtr;
    std::shared_ptr<std::atomic<bool>> shareWritingFlag() const { return shareWritingPtr; }
    std::atomic<double> transBpm { 120 }; bool transWas = false;   // 1.27: Batuta's own playback, for Synthfonía
    void writeShared();
    void checkHostedMaps();
    std::array<int16_t, 128> whiteTo = [] { std::array<int16_t, 128> a; a.fill(-1); return a; }(); std::array<int, 128> whiteRefs {};   // 1.13: the note each key plays (in the song's key)
    static juce::File learnedFile();                 // 1.5: instruments inside Batuta (an output plays one instead of a Logic track)
    juce::AudioPlayHead::PositionInfo hostPos;
    std::array<bool, bt::kDupTracks> dupLive {};
    void refreshSecondTracks();   // (the timer does it; tests call it)   // 1.4.10: a second track whose Link plays (seen in the last 5 s)
    std::atomic<int> dupMade {0};      // a second track was made: channel + 1 (the window says so)
    uint32_t dupWanted = 0;            // outputs whose instrument plays a rhythm and a lead at once, with no second track
private:
    bool releasePending = false;           // 1.9.6: a key let go is waiting (the chord under it stays until a new key)
    bool pendingHasOn = false;             // a new key is waiting to be arranged
    std::vector<int> deferredOff;          // keys let go meanwhile: they follow it   // the last key you pressed since live was last arranged (-1: none): the tune parts play it together
    bool wheelOnly = false;   // a live re-arrange only because the wheel crossed a stage
    bool previewWas = false;
    bool liveRunWas = false;   // 1.69.3
    bool recWas = false;      // recording into the sketch on the last block (its first block notes where your wheel was)
    void arrangeLive(const Snapshot&, bool hostIsPlaying, double beat);
    int liveToken = -1;   // the section (and bar idea) under the playhead the live keyboard last followed

    std::atomic<int> learnOutput {-1}, learnArt {0}, learnedKind {-1}, learnedD1 {0}, learnedD2 {0};
    uint64_t testUntilNs = 0;
    int64_t lastClickAt = -1000000;
    float clickEnv = 0, clickPhase = 0, clickInc = 0; int clickStart = -1; bool clickAccent = false;
    void startClick(int at, bool accent) { if (sampleClock + at - lastClickAt < (int64_t) (rate * 0.12)) return; lastClickAt = sampleClock + at; clickStart = at; clickAccent = accent; }
    void renderClick(juce::AudioBuffer<float>&, int n);
    bool auditionOn = false, auditionLoop = false; double auditionFrom = 0, auditionTo = 0;

    JUCE_DECLARE_WEAK_REFERENCEABLE(BatutaProcessor)   // 1.86: a song arriving from another thread loads later, only if Batuta is still open
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BatutaProcessor)
};
