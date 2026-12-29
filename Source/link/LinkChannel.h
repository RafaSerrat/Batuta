// The Batuta Link channel: a block of shared memory that Batuta and every
// Batuta Link on the computer can see, even across processes and plugin files.
//
//   score    24 outputs, written by Batuta, read by each Link by song position:
//            notes, key switches, controllers and program changes. Reading by
//            position makes track order irrelevant and offline bounces safe.
//   live     what each output plays while you hold a chord: the voiced notes,
//            the figure (arpeggio, pulse...) and the key switch to send first.
//            Each Link plays its figure itself, locked to the song position.
//   preview  Batuta's own playback while Logic is stopped (click a bar, play).
//   alive    heartbeats and the Logic track names the Links report.
//
// No locks: a sequence counter guards the score and each live slot. Audio-safe.
#pragma once
#include <cstdlib>
#include <atomic>
#include <string>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <cstring>

#if defined(__APPLE__) || defined(__linux__)
 #include <fcntl.h>
 #include <sys/mman.h>
 #include <sys/stat.h>
 #include <unistd.h>
#endif

namespace batuta {

// 1.4: 24 outputs, then up to 64 more (versions of instruments: a small section, the first chair, a soloist; and the
// percussion), then 8 second tracks (a copy of a track: the lead on that instrument)
constexpr int kMainOutputs = 52;   // 1.82: 25 more instruments   // 1.69.4: the bass clarinet and the contrabassoon joined the orchestra; 1.69.5: the piccolo
constexpr int kExtraChannels = 64;
constexpr int kDupBase = kMainOutputs + kExtraChannels;   // 88
constexpr int kDupChannels = 8;
constexpr int kOutputs = kDupBase + kDupChannels;         // 96
constexpr int kMaxEvents = 65536;         // per output (1.1: was 8192, too few for long songs: the rest went silent)
constexpr int kPoolEvents = 2 * 1024 * 1024;   // 1.4: every output's events in one pool (a long song for the whole orchestra fits)
constexpr uint32_t kMagic = 0x42415455;   // "BATU"
constexpr uint32_t kLayout = 36;           // bump when the layout changes (29: pan, 30: the live wheel's controller, 32: effects on keys, 33: the playback's own sequence, 34: 26 instruments, 35: 27, 36: 52)
// 1.9.2: with the layout (a new name: no old segment in the way). 1.56: made from kLayout itself, so the two can never
// disagree (a layout changed under the old name read past the end of the old, smaller segment)
inline const char* channelName() { static const std::string n = "/batuta-link-" + std::to_string(kLayout); return n.c_str(); }
constexpr int kTempoBeats = 4096;         // the tempo map, beat by beat (about 1000 bars of 4/4)   // macOS: 31 characters at most

enum Kind : uint8_t { kNote = 0, kCC = 1, kSwitch = 2, kProgram = 3 };

struct Event {
    float start = 0;      // beats (quarter notes) from the start of the song
    float length = 0;     // beats (notes and key switches)
    uint8_t kind = kNote, data1 = 60, data2 = 90, chan = 0;   // chan: added to the Link's MIDI channel
};

// figures a Link can play live (the same list as Batuta's)
enum LiveFigure : uint8_t { kHold = 0, kPulse, kArpUp, kArpDown, kArpUpDown, kBroken, kAlberti, kOstinato,
                             kHit,     // kHit: struck once and left to ring (a cymbal crash)
                             // 1.4.3: more arpeggios (ArpPattern.h)
                             kArpDownUp, kArpThirds, kArpFourths, kArpRandom, kArpPedal, kArpInOut,
                             kScaleWave, kTurns, kCascade, kSighs };   // 1.67 (in the order of ArpPattern.h)
struct LiveSlot {
    std::atomic<uint32_t> seq;    // odd while being written
    uint32_t serial;              // changes with every new chord
    uint8_t count;                // notes in `pitches`; 0 = let go
    uint8_t pitches[12];
    uint8_t velocity, figure;
    float stepBeats;              // figure rate, in beats
    uint8_t timing;               // a chord change: 0 follow tempo (on the figure's next step), 1 follow me (at once)
    uint8_t switchKind, switchData1, switchData2, chan;   // the articulation to select first (kind 0xff = none)
    uint8_t switch2Kind, switch2Data1, switch2Data2;      // 1.4.6: a second key with it (a legato on / off key by velocity: Cinematic Studio)
    uint32_t pat; uint8_t patLen; // the figure's rhythm: step k plays when bit (k % patLen) is set (patLen 0: every step; 1.56: up to 32 steps, a bar of 7/4 or 12/8 in 16ths)
    uint8_t contour;              // the figure's path through the chord (1-24, the idea's variation; 0: the figure's own)
    uint8_t level;                // 1.2: the track's volume (CC7) for this chord; 0xff: none
    uint8_t swing;                // 1.9.2: the idea's swing (0-100): the off-beat steps a little late
    uint8_t ctlCC[3], ctlVal[3];  // 1.2: the library's controls for this chord (legato on/off, legato speed, auto-divisi); CC 0xff: none
    uint16_t delayMs;             // 1.18: wait this long, so the tune's players sound together
    // 1.69.2: the playback's own notes for the chord you hold: step k (every seqStep beats from your chord) plays the
    // pitches whose bits are set in seqMask[k % seqLen], for seqDur steps. seqLen 0: the figure as before
    uint8_t seqLen, seqFromBar; float seqStep; uint16_t seqMask[64]; uint8_t seqDur[64];   // seqFromBar: counted from the bar while the DAW plays (the drums)
    uint64_t seqAcc;              // 1.78: the accented steps (bit k); 0: by the beat
    uint64_t ns;                  // when Batuta wrote it (steady clock): the queue keeps fast notes apart
};
// 1.68: effects on keys (a hit, a swell, a riser...): notes for one output at a steady-clock time, played once by
// whoever plays that output (a Link, or an instrument inside Batuta). offNs 0: a stop: the effect `group` ends now
struct FxData {
    uint64_t onNs = 0, offNs = 0;
    uint8_t pitch = 0, velocity = 0, chan = 0, group = 0;
    uint8_t ccFrom = 0xff, ccTo = 0xff;   // its dynamics (CC1 and CC11) from the start to the end (0xff: none)
    uint8_t switchKind = 0xff, switchData1 = 0, switchData2 = 0, switch2Kind = 0xff, switch2Data1 = 0, switch2Data2 = 0;
};
struct FxSlot { std::atomic<uint32_t> seq; FxData d; };
constexpr uint32_t kFxQ = 256;
constexpr uint32_t kLiveQ = 64;   // the live changes per output a Link can catch up on (Logic runs it in bigger blocks than Batuta)

struct Shared {
    std::atomic<uint32_t> magic;
    std::atomic<uint32_t> layout;
    // ---- score
    std::atomic<uint32_t> scoreSeq;
    std::atomic<int32_t> batutaInstances;
    float lengthBeats;                     // the song; 0 = no score
    float bpm;
    float startBeat;                       // where Batuta's bar 1 is in Logic's song (beats)
    uint32_t eventCount[kOutputs];
    uint32_t eventStart[kOutputs];              // 1.4: where each output's events start in the pool
    Event events[kPoolEvents];
    char outputNames[kOutputs][32];
    // ---- live
    LiveSlot live[kOutputs];
    LiveSlot liveQ[kOutputs][kLiveQ];             // every change, in order (the Link plays each one, spaced as you played them)
    std::atomic<uint32_t> liveQWrite[kOutputs];
    // ---- preview (Batuta playing on its own while Logic is stopped)
    std::atomic<uint32_t> previewOn;
    std::atomic<uint64_t> previewStartNs;
    std::atomic<uint64_t> previewStartBeatBits;   // double
    // ---- heartbeats (steady clock, ns) and the track names the Links report
    std::atomic<uint64_t> batutaAliveNs;
    std::atomic<uint64_t> keyNs[128];        // when Batuta last heard each key pressed (your keyboard, or a region on its track)
    std::atomic<uint64_t> anyKeyNs;          // when Batuta last heard any key
    // 1.4.7: what Batuta itself sent out of its own track (its MIDI out, channels 1-16): a track that gets it too (Logic's
    // Internal MIDI In set to Batuta's track) mustn't play it a second time through its Link
    std::atomic<uint64_t> ownOutNs[16][128];   // a note Batuta sent, by channel and pitch
    std::atomic<uint64_t> ownCcNs[16];         // a controller Batuta sent, by channel
    // 1.4.8: your keyboard reaching a Link's track (Logic sends it to every armed track, and not to Batuta's then): the
    // Link hands it to Batuta, which arranges it as if you played on its own track. Many Links write, Batuta reads.
    struct KeyIn { std::atomic<uint32_t> seq; uint8_t status, d1, d2; };
    static constexpr int kKeyIn = 512;
    KeyIn keyIn[kKeyIn];
    std::atomic<uint32_t> keyInWrite;
    std::atomic<int32_t> livePedal[kOutputs];   // your sustain pedal for the pianos, live (CC64 value; others stay 0)
    std::atomic<uint64_t> linkAliveNs[kOutputs];
    // ---- second tracks: a copy of a track becomes the second track of its output (the lead on that instrument)
    std::atomic<uint32_t> wantsDup;               // Batuta: outputs (bits) whose instrument plays a rhythm and a lead at once
    std::atomic<int32_t> dupParent[kDupChannels]; // Batuta: the output each second-track channel copies (-1: free)
    std::atomic<int32_t> dupClaim[kDupChannels];  // a Link: "I'm the copy of output n-1, give me this channel" (0: none)
    std::atomic<uint64_t> linkOwner[kOutputs];    // the Link that plays each output (an id), when it was made, when it last played
    std::atomic<uint64_t> linkOwnerBorn[kOutputs];
    std::atomic<uint64_t> linkOwnerSeen[kOutputs];
    std::atomic<uint64_t> freshClaimNs[kOutputs]; // a new Link just took this output (Links added to many tracks at once fill them in order)
    char linkTrackNames[kOutputs][48];
    std::atomic<uint32_t> linkNotes[kOutputs];    // notes sent, for the meters
    std::atomic<uint32_t> linkLevel[kOutputs];    // last velocity * 1000 + controller, for the meters
    // ---- your mod wheel while you play live (-1 = not moved yet)
    std::atomic<int32_t> liveCC1;
    // ---- playing an instrument track yourself: the articulation its Link selects first
    // (kind, data1, data2, channel offset; kind 0xff = nothing to select) and a starting dynamic
    uint8_t thru[kOutputs][7];   // 1.4.6: then a second key with it (kind, data1, data2; kind 0xff = none)
    uint8_t thruCC1[kOutputs];
    // ---- LIVE on: the Links play only what you play, not the sketch's arrangement
    std::atomic<uint8_t> liveOnly[kOutputs]; // 1.4: per output: recording its line (replace), its song part is quiet
    // ---- the tempo of each beat (tempo changes, ritardandos) for Batuta's own playback; 0 beats: `bpm` all along
    std::atomic<uint32_t> tempoBeats;
    float tempoPerBeat[kTempoBeats];
    // ---- 1.4: each output's number as Batuta shows it ("3", "3a", "25"; empty: not in use) and the order new Links
    // take them in (Batuta's order: an instrument, its versions, then the next; -1 ends the list)
    char outputLabels[kOutputs][8];
    int16_t claimOrder[kOutputs];
    // ---- 1.4.2: for the Link window's filters: each output's family (1 strings, 2 brass, 3 woodwinds, 4 percussion,
    // 5 keys and harp; 0 not in use) and what it is (0 the section, 1 small section, 2 first chair, 3 solo, 4 percussion
    // beyond the orchestra's own, 5 a bass wind)
    uint8_t outputFamily[kOutputs];
    uint8_t outputKind[kOutputs];
    // ---- 1.5: outputs Batuta plays on an instrument it hosts itself: their Links stay quiet
    std::atomic<uint8_t> hosted[kOutputs];
    // ---- 1.9.9: where your mod wheel sits for each output live (its range in the section you play: Sections > card)
    std::atomic<uint8_t> wheelLo[kOutputs], wheelHi[kOutputs];   // 0..100 (%); wheelHi 0 = never set: the whole range
    // ---- 1.23: each output's pan from the Mixer (CC10 0..127); 0xff: the library's own
    std::atomic<uint8_t> pan[kOutputs];
    // ---- 1.38: how your wheel's dynamics go out live: 0 CC1 (dynamics), 1 CC11 (expression), 2 both
    std::atomic<uint8_t> liveWheelCC;
    // ---- 1.68: effects on keys, per output, in order
    FxSlot fx[kOutputs][kFxQ];
    std::atomic<uint32_t> fxWrite[kOutputs];
};
// 1.9.9: your wheel into an output's range
inline int wheelFor(const Shared& s, int o, int wheel) {
    if (wheel < 0 || o < 0 || o >= kOutputs) return wheel;
    const int hi = s.wheelHi[o].load(std::memory_order_relaxed), lo = s.wheelLo[o].load(std::memory_order_relaxed);
    if (hi == 0 && lo == 0) return wheel;
    return (int) std::lround((lo + (hi - lo) * wheel / 127.0) * 127.0 / 100.0);
}

// 1.56: the tests can run the clock with the audio (faster than real time, exactly as it would pass); 0: the real clock
inline std::atomic<uint64_t>& testNowNs() { static std::atomic<uint64_t> t {0}; return t; }
inline uint64_t nowNs() {
    if (const uint64_t t = testNowNs().load(std::memory_order_relaxed)) return t;
    using namespace std::chrono;
    return (uint64_t) duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
}
inline uint64_t bitsOf(double d) { uint64_t b; std::memcpy(&b, &d, 8); return b; }
inline double doubleOf(uint64_t b) { double d; std::memcpy(&d, &b, 8); return d; }

// where Batuta's own playback is `sec` seconds after it started at beat `from`, through the tempo map
inline double previewBeatAt(const Shared& s, double from, double sec, double bpm) {
    const uint32_t n = s.tempoBeats.load(std::memory_order_relaxed);
    if (n == 0 || n > (uint32_t) kTempoBeats) return from + sec * bpm / 60.0;
    double b = from, left = sec;
    for (int guard = 0; guard < 200000 && left > 0; ++guard) {
        const int i = (int) std::floor(b);   // 1.2: before the start (a count-in) the first beat's tempo
        const double v = i < 0 ? s.tempoPerBeat[0] : i < (int) n ? s.tempoPerBeat[i] : s.tempoPerBeat[n - 1];
        const double t = v > 1 ? v : bpm;
        const double next = (double) i + 1, need = (next - b) * 60.0 / t;
        if (need >= left) return b + left * t / 60.0;
        left -= need; b = next;
    }
    return b;
}
inline double tempoAtBeat(const Shared& s, double beat, double bpm) {
    const uint32_t n = s.tempoBeats.load(std::memory_order_relaxed);
    if (n == 0 || n > (uint32_t) kTempoBeats) return bpm;
    const int i = beat < 0 ? 0 : (int) beat;
    const double v = i < (int) n ? s.tempoPerBeat[i] : s.tempoPerBeat[n - 1];
    return v > 1 ? v : bpm;
}

inline Shared* openChannel() {
    static Shared* shared = [] () -> Shared* {
#if defined(__APPLE__) || defined(__linux__)
        int fd = shm_open(std::getenv("BATUTA_TEST_CHANNEL") ? std::getenv("BATUTA_TEST_CHANNEL") : channelName(), O_RDWR | O_CREAT, 0666);
        if (fd < 0) return nullptr;
        struct stat st {};
        if (fstat(fd, &st) != 0) { close(fd); return nullptr; }
        if ((size_t) st.st_size < sizeof(Shared)) {
            if (ftruncate(fd, (off_t) sizeof(Shared)) != 0 && fstat(fd, &st) == 0 && (size_t) st.st_size < sizeof(Shared)) { close(fd); return nullptr; }
        }
        void* mem = mmap(nullptr, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);
        if (mem == MAP_FAILED) return nullptr;
        auto* s = static_cast<Shared*>(mem);
        uint32_t expected = 0;
        if (s->magic.compare_exchange_strong(expected, kMagic)) { s->layout.store(kLayout); s->liveCC1.store(-1); for (auto& d : s->dupParent) d.store(-1); for (auto& pn : s->pan) pn.store(0xff); }
        else if (expected != kMagic) return nullptr;
        if (s->layout.load() != kLayout) return nullptr;
        return s;
#else
        return nullptr;
#endif
    }();
    return shared;
}

// 1.44: a channel of its own, in this Batuta's memory only, for a second Batuta in the same DAW: its instruments,
// its live playing and its song stay its own (before, two Batutas in one project shared one channel: the second
// one's keys played the first one's instruments, and the first one went quiet). Batuta Link follows the first.
inline Shared* makePrivateChannel() {
    auto* s = new Shared();
    s->magic.store(kMagic); s->layout.store(kLayout); s->liveCC1.store(-1);
    for (auto& d : s->dupParent) d.store(-1);
    for (auto& pn : s->pan) pn.store(0xff);
    return s;
}
inline void beginScoreWrite(Shared& s) { s.scoreSeq.fetch_add(1, std::memory_order_acq_rel); }
inline void endScoreWrite(Shared& s) { s.scoreSeq.fetch_add(1, std::memory_order_acq_rel); }
inline void clearScore(Shared& s) {
    beginScoreWrite(s);
    for (int o = 0; o < kOutputs; ++o) s.eventCount[o] = 0;
    s.lengthBeats = 0;
    endScoreWrite(s);
    s.previewOn.store(0);
    for (auto& l : s.live) { l.seq.fetch_add(1); l.count = 0; l.serial++; l.seq.fetch_add(1); }
}

// 1.4: writing the score: each output's events go one after the other into the pool (between begin/endScoreWrite).
// Returns how many fitted.
inline int putOutputEvents(Shared& s, int o, const Event* ev, int n, uint32_t& cursor) {
    if (o < 0 || o >= kOutputs) return 0;
    if (n > kMaxEvents) n = kMaxEvents;
    if (cursor + (uint32_t) n > (uint32_t) kPoolEvents) n = (int) ((uint32_t) kPoolEvents - cursor);
    if (n < 0) n = 0;
    s.eventStart[o] = cursor;
    if (n > 0) std::memcpy(s.events + cursor, ev, sizeof(Event) * (size_t) n);
    s.eventCount[o] = (uint32_t) n;
    cursor += (uint32_t) n;
    return n;
}
// One output's part, copied only when the score changed.
struct OutputCopy {
    uint32_t seq = 0xffffffffu;
    int count = 0;
    float lengthBeats = 0, bpm = 120, startBeat = 0;
    Event events[kMaxEvents];
};
inline bool readOutput(Shared& s, int o, OutputCopy& out) {
    for (int attempt = 0; attempt < 4; ++attempt) {
        const uint32_t before = s.scoreSeq.load(std::memory_order_acquire);
        if (before & 1u) continue;
        if (before == out.seq) return true;
        const uint32_t st = s.eventStart[o] < (uint32_t) kPoolEvents ? s.eventStart[o] : 0u;
        int n = s.eventCount[o] > (uint32_t) kMaxEvents ? kMaxEvents : (int) s.eventCount[o];
        if (st + (uint32_t) n > (uint32_t) kPoolEvents) n = (int) ((uint32_t) kPoolEvents - st);
        std::memcpy(out.events, s.events + st, sizeof(Event) * (size_t) n);
        const float len = s.lengthBeats, bpm = s.bpm, sb = s.startBeat;
        std::atomic_thread_fence(std::memory_order_acquire);
        if (s.scoreSeq.load(std::memory_order_relaxed) == before) { out.count = n; out.lengthBeats = len; out.bpm = bpm; out.startBeat = sb; out.seq = before; return true; }
    }
    return out.seq != 0xffffffffu;
}

// live slots
struct LiveCopy { uint32_t serial = 0; uint8_t count = 0; uint8_t pitches[12] {}; uint8_t velocity = 90, figure = 0; float stepBeats = 0.5f; uint8_t timing = 0;
                  uint8_t switchKind = 0xff, switchData1 = 0, switchData2 = 0, chan = 0;
                  uint8_t switch2Kind = 0xff, switch2Data1 = 0, switch2Data2 = 0;
                  uint32_t pat = 0xffffffffu; uint8_t patLen = 0, contour = 0; uint8_t level = 0xff; uint8_t swing = 0;
                  uint8_t ctlCC[3] {0xff, 0xff, 0xff}, ctlVal[3] {}; uint16_t delayMs = 0;
                  uint8_t seqLen = 0, seqFromBar = 0; float seqStep = 0.25f; uint16_t seqMask[64] {}; uint8_t seqDur[64] {}; uint64_t seqAcc = 0; };   // 1.69.2: the playback's own sequence   // the figure's rhythm (a gallop, 3+3+2...), counted from the bar
inline void putSlot(LiveSlot& l, const LiveCopy& c, uint64_t ns) {
    l.seq.fetch_add(1, std::memory_order_acq_rel);
    l.seqAcc = c.seqAcc; l.seqLen = c.seqLen; l.seqFromBar = c.seqFromBar; l.seqStep = c.seqStep; std::memcpy(l.seqMask, c.seqMask, sizeof l.seqMask); std::memcpy(l.seqDur, c.seqDur, sizeof l.seqDur);   // 1.69.2
    l.serial = c.serial; l.count = c.count; std::memcpy(l.pitches, c.pitches, 12);
    l.velocity = c.velocity; l.figure = c.figure; l.stepBeats = c.stepBeats; l.timing = c.timing;
    l.switchKind = c.switchKind; l.switchData1 = c.switchData1; l.switchData2 = c.switchData2; l.chan = c.chan;
    l.switch2Kind = c.switch2Kind; l.switch2Data1 = c.switch2Data1; l.switch2Data2 = c.switch2Data2; l.pat = c.pat; l.patLen = c.patLen; l.contour = c.contour; l.level = c.level; l.swing = c.swing; std::memcpy(l.ctlCC, c.ctlCC, 3); std::memcpy(l.ctlVal, c.ctlVal, 3); l.delayMs = c.delayMs; l.ns = ns;
    l.seq.fetch_add(1, std::memory_order_acq_rel);
}
inline bool getSlot(LiveSlot& l, LiveCopy& c, uint64_t* ns = nullptr) {
    for (int attempt = 0; attempt < 4; ++attempt) {
        const uint32_t before = l.seq.load(std::memory_order_acquire);
        if (before & 1u) continue;
        LiveCopy t; t.serial = l.serial; t.count = l.count; std::memcpy(t.pitches, l.pitches, 12);
        t.seqAcc = l.seqAcc; t.seqLen = l.seqLen; t.seqFromBar = l.seqFromBar; t.seqStep = l.seqStep; std::memcpy(t.seqMask, l.seqMask, sizeof t.seqMask); std::memcpy(t.seqDur, l.seqDur, sizeof t.seqDur);   // 1.69.2
        t.velocity = l.velocity; t.figure = l.figure; t.stepBeats = l.stepBeats; t.timing = l.timing;
        t.switchKind = l.switchKind; t.switchData1 = l.switchData1; t.switchData2 = l.switchData2; t.chan = l.chan;
        t.switch2Kind = l.switch2Kind; t.switch2Data1 = l.switch2Data1; t.switch2Data2 = l.switch2Data2; t.pat = l.pat; t.patLen = l.patLen; t.contour = l.contour; t.level = l.level; t.swing = l.swing; std::memcpy(t.ctlCC, l.ctlCC, 3); std::memcpy(t.ctlVal, l.ctlVal, 3); t.delayMs = l.delayMs;
        const uint64_t when = l.ns;
        std::atomic_thread_fence(std::memory_order_acquire);
        if (l.seq.load(std::memory_order_relaxed) == before) { c = t; if (ns) *ns = when; return true; }
    }
    return false;
}
// the current slot, and the same change pushed on the output's queue (one writer: Batuta's audio thread)
inline void writeLive(Shared& s, int o, const LiveCopy& c) {
    const uint64_t ns = nowNs();
    putSlot(s.live[o], c, ns);
    const uint32_t w = s.liveQWrite[o].load(std::memory_order_relaxed);
    putSlot(s.liveQ[o][w % kLiveQ], c, ns);
    s.liveQWrite[o].store(w + 1, std::memory_order_release);
}
inline bool readLive(Shared& s, int o, LiveCopy& c) { return getSlot(s.live[o], c); }
// 1.4.8: a Link hands one of your keys (or your wheel) to Batuta
inline void sendKeyToBatuta(Shared& s, uint8_t status, uint8_t d1, uint8_t d2) {
    const uint32_t i = s.keyInWrite.fetch_add(1, std::memory_order_acq_rel);
    auto& k = s.keyIn[i % (uint32_t) Shared::kKeyIn];
    k.seq.store(0, std::memory_order_relaxed);
    k.status = status; k.d1 = d1; k.d2 = d2;
    k.seq.store(i + 1, std::memory_order_release);
}
// every change since `readIdx` (moves it on); a Link far behind skips to the last kLiveQ
template <typename Fn> inline void readLiveQueue(Shared& s, int o, uint32_t& readIdx, Fn&& each) {
    const uint32_t w = s.liveQWrite[o].load(std::memory_order_acquire);
    if (w - readIdx > kLiveQ) readIdx = w - kLiveQ;
    for (; readIdx != w; ++readIdx) { LiveCopy c; uint64_t ns = 0; if (getSlot(s.liveQ[o][readIdx % kLiveQ], c, &ns)) each(c, ns); }
}

// 1.68: an effect's note (or a stop) for output o
inline void writeFx(Shared& s, int o, const FxData& d) {
    const uint32_t w = s.fxWrite[o].load(std::memory_order_relaxed);
    auto& slot = s.fx[o][w % kFxQ];
    slot.seq.store(1, std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_release);
    slot.d = d;
    slot.seq.store(2 * (w + 1), std::memory_order_release);
    s.fxWrite[o].store(w + 1, std::memory_order_release);
}
template <typename Fn> inline void readFx(Shared& s, int o, uint32_t& readIdx, Fn&& each) {
    const uint32_t w = s.fxWrite[o].load(std::memory_order_acquire);
    if (w - readIdx > kFxQ) readIdx = w - kFxQ;
    for (; readIdx != w; ++readIdx) {
        auto& slot = s.fx[o][readIdx % kFxQ];
        const uint32_t a = slot.seq.load(std::memory_order_acquire);
        FxData d = slot.d;
        std::atomic_thread_fence(std::memory_order_acquire);
        if (a != 2 * (readIdx + 1) || slot.seq.load(std::memory_order_relaxed) != a) continue;   // overwritten meanwhile
        each(d);
    }
}

} // namespace batuta
