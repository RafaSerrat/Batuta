// 1.5: the MIDI one output plays over a block, worked out the way Batuta Link does it (the song from the Link
// channel, Batuta's own playback while Logic is stopped, what you play live in order and spaced as you played it,
// your mod wheel and sustain pedal), for an instrument Batuta hosts itself. No track business: no claiming
// outputs, no second tracks, no "your keyboard on this track" (your keyboard reaches Batuta's track directly).
// Plain C++ (no JUCE). Audio thread only (or the worker playing that output).
#pragma once
#include "LinkChannel.h"
#include "Players.h"
#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace batuta {

class OutputFeed {
public:
    OutputFeed() : copy(std::make_unique<OutputCopy>()) { out.reserve(4096); queued.reserve(256); seg.reserve(1024); }

    void reset() { std::vector<Midi> sink; player.allOff(sink); live.allOff(sink); fx.allOff(sink, 0); guard.reset(); queueStarted = false; lastQueued = LiveCopy(); playingOutput = -1; wasPreview = false; wasYours = false; lastWheel = -1; lastPedal = -1; lastPan = -1; }

    // everything sounding stops (the instrument is being removed, or Batuta stops)
    const std::vector<Midi>& allOff() {
        out.clear(); player.allOff(out); live.allOff(out); fx.allOff(out, 0);
        for (int c = 0; c < 16; ++c) { out.push_back({0, (uint8_t) (0xB0 | c), 64, 0}); out.push_back({0, (uint8_t) (0xB0 | c), 123, 0}); }
        return out;
    }

    // output o over this block of n samples: `out`, sorted. playing/ppq/bpm: the host's play head.
    const std::vector<Midi>& process(Shared& s, int o, bool playing, double ppq, double bpm, double rate, int n) {
        out.clear();
        if (n <= 0 || o < 0 || o >= kOutputs) return out;
        if (o != playingOutput) { player.allOff(out); live.allOff(out); fx.allOff(out, 0); fx.attach(s, o); playingOutput = o; copy->seq = 0xffffffffu; queueStarted = false; lastQueued = LiveCopy(); lastPan = -1; }
        const bool haveScore = readOutput(s, o, *copy);
        const bool preview = !playing && s.previewOn.load() != 0;
        double beat = ppq - (haveScore ? copy->startBeat : 0);
        if (preview) {
            const double from = doubleOf(s.previewStartBeatBits.load());
            const double sec = (double) (nowNs() - s.previewStartNs.load()) * 1e-9;
            bpm = haveScore ? copy->bpm : bpm;
            beat = previewBeatAt(s, from, sec, bpm);
            bpm = tempoAtBeat(s, beat, bpm);
        }
        if (preview != wasPreview) { player.allOff(out); wasPreview = preview; }
        const bool liveOnly = s.liveOnly[o].load(std::memory_order_relaxed) != 0;
        {   // you play live on this output: the song's dynamics and articulation changes stay out of your way
            LiveCopy peek;
            const bool liveNow = readLive(s, o, peek) && peek.count > 0;
            if (liveNow) liveHoldNs = nowNs();
            const bool yours = liveNow || nowNs() - liveHoldNs < 400000000ull;
            if (yours && !wasYours) {
                const int wheel = s.liveCC1.load(std::memory_order_relaxed), wcc = s.liveWheelCC.load(std::memory_order_relaxed);
                const int w = std::clamp(wheel >= 0 ? wheelFor(s, o, wheel) : (int) s.thruCC1[o], 1, 127);   // 1.38: CC1, CC11 or both
                out.push_back({0, (uint8_t) 0xB0, 11, (uint8_t) (wcc >= 1 ? w : 127)});
                out.push_back({0, (uint8_t) 0xB0, 1, (uint8_t) (wcc == 1 ? std::clamp((int) s.thruCC1[o], 1, 127) : w)});
                lastWheel = wheel;
                live.resendSwitch();
            }
            wasYours = yours;
            player.setYoursLive(yours);
        }
        {   // 1.23: the Mixer's pan, when it changes (and when this output starts)
            const int pn = s.pan[o].load(std::memory_order_relaxed);
            if (pn != 0xff && pn != lastPan) { out.push_back({0, (uint8_t) 0xB0, 10, (uint8_t) pn}); lastPan = pn; }
            if (pn == 0xff) lastPan = -1;
        }
        if (haveScore) player.scoreChanged(copy->seq);
        if (haveScore && copy->count > 0 && !liveOnly) player.process(copy->events, copy->count, playing || preview, beat, bpm, rate, n, 0, out);
        else player.allOff(out);
        LiveCopy slot;
        if (readLive(s, o, slot)) {
            const int wheel = s.liveCC1.load(std::memory_order_relaxed);
            auto withWheel = [&] (LiveCopy c) {
                if (c.count > 0 && wheel >= 0 && c.figure != kHold && c.figure != kHit) c.velocity = (uint8_t) std::clamp(26 + wheel * 100 / 127, 1, 127);
                return c;
            };
            if (slot.count > 0 && wheel >= 0 && wheel != lastWheel) {
                const int wcc = s.liveWheelCC.load(std::memory_order_relaxed), w = std::clamp(wheelFor(s, o, wheel), 0, 127);   // 1.38: CC1, CC11 or both
                if (wcc != 1) out.push_back({0, (uint8_t) 0xB0, 1, (uint8_t) w});
                if (wcc >= 1) out.push_back({0, (uint8_t) 0xB0, 11, (uint8_t) w});
                lastWheel = wheel;
            }
            if (slot.count == 0) lastWheel = -1;
            {
                const int pd = s.livePedal[o].load(std::memory_order_relaxed);
                if (pd != lastPedal) { out.push_back({0, (uint8_t) 0xB0, 64, (uint8_t) std::clamp(pd, 0, 127)}); lastPedal = pd; }
            }
            queued.clear();
            if (!queueStarted) { queueRead = s.liveQWrite[o].load(std::memory_order_acquire); queueStarted = true; }
            readLiveQueue(s, o, queueRead, [&] (const LiveCopy& c, uint64_t ns) { queued.push_back({ns, c}); });
            if (queued.empty()) live.process(withWheel(lastQueued.serial ? lastQueued : slot), playing, beat, bpm, rate, n, 0, out);
            else {
                const double bpsL = std::max(20.0, bpm) / 60.0 / rate;
                const uint64_t t0 = queued.front().first;
                int cursor = 0;
                LiveCopy cur = lastQueued.serial ? lastQueued : queued.front().second;
                auto run = [&] (const LiveCopy& c, int from, int to) {
                    if (to <= from) return;
                    seg.clear(); live.process(withWheel(c), playing, beat + from * bpsL, bpm, rate, to - from, 0, seg);
                    for (auto m : seg) { m.sample += from; out.push_back(m); }
                };
                for (auto& [ns, c] : queued) {
                    const int at = std::clamp((int) ((double) (ns - t0) * 1e-9 * rate + 0.5), cursor, std::max(cursor, n - 1));
                    run(cur, cursor, at);
                    cursor = at; cur = c;
                }
                run(cur, cursor, n);
                lastQueued = cur;
            }
        } else { live.allOff(out); queueStarted = false; lastQueued = LiveCopy(); queued.clear(); }
        fx.process(s, o, rate, n, 0, out);   // 1.68: effects on keys
        sortMidi(out);
        {   // 1.58: nothing left sounding once nothing plays
            LiveCopy now; const bool liveHere = readLive(s, o, now) && now.count > 0;
            guard.track(out);
            const bool pedal = s.livePedal[o].load(std::memory_order_relaxed) >= 64;   // a piano's notes held by your pedal still sound
            guard.sweep(!(playing || preview) && !liveHere && !pedal && queued.empty() && !fx.busy() && nowNs() - liveHoldNs > 400000000ull, nowNs(), out);
        }
        return out;
    }

private:
    std::unique_ptr<OutputCopy> copy;
    ScorePlayer player;
    LivePlayer live;
    FxPlayer fx;        // 1.68
    StuckGuard guard;   // 1.58
    std::vector<Midi> out, seg;
    std::vector<std::pair<uint64_t, LiveCopy>> queued;
    uint32_t queueRead = 0; bool queueStarted = false;
    LiveCopy lastQueued;
    int playingOutput = -1, lastWheel = -1, lastPedal = -1, lastPan = -1;
    uint64_t liveHoldNs = 0; bool wasYours = false, wasPreview = false;
};

} // namespace batuta
