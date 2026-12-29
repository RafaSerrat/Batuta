// Playing a score in time with the song position, and playing a live figure.
// Plain C++ (no JUCE), shared by Batuta (its own MIDI out) and Batuta Link.
#pragma once
#include "LinkChannel.h"
#include "../core/ArpPattern.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace batuta {

struct Midi {               // one MIDI message at a sample in the block
    int sample;
    uint8_t status, d1, d2; // status includes the channel (0..15)
};

// ---------------------------------------------------------------- the score
// Each block covers [p0, p1) beats. Notes and key switches start on their
// sample; sounding notes stop on theirs. On a fresh start or a jump, sounding
// notes are released and Batuta "chases": the last key switch, program and
// controller values before p0 are sent again, and notes already under way
// sound at once, so starting in the middle of the song is right straight away.
class ScorePlayer {
public:
    void reset() { sounding.clear(); wasPlaying = false; expected = 0; }
    // you play live on this output: the song's dynamics (CC1, CC11, its swells and sforzandos) and its articulation
    // changes stay out of the way; when you stop, the song's current ones come back at once
    void setYoursLive(bool on) { if (yoursLive && !on) needChase = true; yoursLive = on; }
    // 1.2: a new score from Batuta (a Mixer fader moved): its volume (CC7) where the song is now, at once,
    // instead of at each track's next note
    void scoreChanged(uint32_t seq) { if (seq != scoreSeq) { if (scoreSeq != 0xffffffffu) levelChase = true; scoreSeq = seq; } }

    void process(const Event* ev, int count, bool playing, double p0, double bpm, double sr, int n, int baseChan, std::vector<Midi>& out) {
        if (n <= 0) return;
        if (!playing || bpm <= 0 || sr <= 0) {
            if (wasPlaying) releaseAll(0, out);
            wasPlaying = false;
            return;
        }
        const double bps = bpm / 60.0 / sr;
        const double p1 = p0 + n * bps;
        const double tol = std::max(0.002, 4.0 * bps);
        auto at = [&] (double beat) { return std::clamp((int) std::floor((beat - p0) / bps), 0, n - 1); };
        if (!wasPlaying || std::fabs(p0 - expected) > tol) { releaseAll(0, out); chase(ev, count, p0, baseChan, out); needChase = false; }
        else if (needChase) { needChase = false; chase(ev, count, p0, baseChan, out, false); }   // after you played live: the song's state again
        if (levelChase) {
            levelChase = false;
            for (int i = firstAtOrAfter(ev, count, p0), k = 0; i-- > 0 && k < 20000; ++k)
                if (ev[i].kind == kCC && ev[i].data1 == 7) { out.push_back({0, (uint8_t) (0xB0 | ((baseChan + ev[i].chan) & 15)), 7, ev[i].data2}); break; }
        }
        for (auto it = sounding.begin(); it != sounding.end();) {
            if (it->end < p1) { out.push_back({at(it->end), (uint8_t) (0x80 | it->chan), (uint8_t) it->pitch, 0}); it = sounding.erase(it); }
            else ++it;
        }
        // events are sorted by start: find the first one in range
        int i = firstAtOrAfter(ev, count, p0);
        for (; i < count && ev[i].start < p1; ++i) {
            const Event& e = ev[i];
            const int s = at(e.start);
            const int ch = (baseChan + e.chan) & 15;
            if (yoursLive && (e.kind == kSwitch || (e.kind == kCC && (e.data1 == 1 || e.data1 == 11)))) continue;
            switch (e.kind) {
                case kCC: out.push_back({s, (uint8_t) (0xB0 | ch), e.data1, e.data2}); break;
                case kProgram: out.push_back({s, (uint8_t) (0xC0 | ch), e.data1, 0}); break;
                default: startNote(e, ch, s, p1, at, out); break;
            }
        }
        expected = p1; wasPlaying = true;
    }
    void allOff(std::vector<Midi>& out) { releaseAll(0, out); wasPlaying = false; }
    int soundingCount() const { return (int) sounding.size(); }

private:
    struct Sounding { int pitch; int chan; double end; };
    std::vector<Sounding> sounding;
    bool wasPlaying = false, yoursLive = false, needChase = false, levelChase = false;
    uint32_t scoreSeq = 0xffffffffu;
    double expected = 0;

    static int firstAtOrAfter(const Event* ev, int count, double t) {
        int lo = 0, hi = count;
        while (lo < hi) { const int m = (lo + hi) / 2; if (ev[m].start < t) lo = m + 1; else hi = m; }
        return lo;
    }
    void releaseAll(int s, std::vector<Midi>& out) {
        for (auto& x : sounding) out.push_back({s, (uint8_t) (0x80 | x.chan), (uint8_t) x.pitch, 0});
        sounding.clear();
    }
    template <typename At>
    void startNote(const Event& e, int ch, int s, double p1, At&& at, std::vector<Midi>& out) {
        for (auto it = sounding.begin(); it != sounding.end();) {   // the same note again: stop it first
            if (it->pitch == e.data1 && it->chan == ch) { out.push_back({s, (uint8_t) (0x80 | ch), e.data1, 0}); it = sounding.erase(it); }
            else ++it;
        }
        out.push_back({s, (uint8_t) (0x90 | ch), e.data1, std::max<uint8_t>(1, e.data2)});
        const double end = e.start + std::max(0.01f, e.length);
        if (end < p1 && at(end) > s) out.push_back({at(end), (uint8_t) (0x80 | ch), e.data1, 0});
        else sounding.push_back({e.data1, ch, end});
    }
    void chase(const Event* ev, int count, double p0, int baseChan, std::vector<Midi>& out, bool notesToo = true) {
        int lastSwitch = -1, lastProgram = -1;
        int lastCC[128]; for (int& c : lastCC) c = -1;
        const int upto = firstAtOrAfter(ev, count, p0);
        for (int i = 0; i < upto; ++i) {
            if (ev[i].kind == kSwitch) lastSwitch = i;
            else if (ev[i].kind == kProgram) lastProgram = i;
            else if (ev[i].kind == kCC) lastCC[ev[i].data1] = i;
        }
        if (lastProgram >= 0) out.push_back({0, (uint8_t) (0xC0 | ((baseChan + ev[lastProgram].chan) & 15)), ev[lastProgram].data1, 0});
        if (yoursLive) { lastCC[1] = lastCC[11] = -1; lastSwitch = -1; }   // you're playing live: yours stand
        for (int c = 0; c < 128; ++c) if (lastCC[c] >= 0) { const Event& e = ev[lastCC[c]]; out.push_back({0, (uint8_t) (0xB0 | ((baseChan + e.chan) & 15)), e.data1, e.data2}); }
        if (lastSwitch >= 0) {   // tap the key switch: on and straight off
            const Event& e = ev[lastSwitch]; const uint8_t ch = (uint8_t) ((baseChan + e.chan) & 15);
            out.push_back({0, (uint8_t) (0x90 | ch), e.data1, std::max<uint8_t>(1, e.data2)});
            out.push_back({std::min(1, 0) + 1, (uint8_t) (0x80 | ch), e.data1, 0});
        }
        // notes already under way (not key switches) sound now
        if (!notesToo) return;
        for (int i = std::max(0, upto - 2048); i < upto; ++i) {
            const Event& e = ev[i];
            if (e.kind != kNote) continue;
            const double end = e.start + e.length;
            if (e.start < p0 && end - p0 > 0.0625) {
                const int ch = (baseChan + e.chan) & 15;
                bool already = false; for (auto& x : sounding) already |= x.pitch == e.data1 && x.chan == ch;
                if (already) continue;
                out.push_back({1, (uint8_t) (0x90 | ch), e.data1, std::max<uint8_t>(1, e.data2)});
                sounding.push_back({e.data1, ch, end});
            }
        }
    }
};

// ---------------------------------------------------------------- a live figure
// Plays one output's live slot: when the chord changes, the old notes stop, the
// key switch goes out first, then the figure starts. Locked to the song
// position while Logic plays; on its own clock while it's stopped.
// 1.1: a chord change on a moving figure (an arpeggio, an ostinato, a pulse) follows the slot's timing:
// FOLLOW TEMPO, it comes in on the figure's next step (the next 8th if it plays 8ths, the next 16th
// if 16ths), and a chord a hair late joins on the step just gone; FOLLOW ME, at once. A held chord
// always changes at once.
class LivePlayer {
public:
    // 1.18: the slot can ask to wait (delayMs): the tune's quicker libraries wait for the slowest, so they sound together.
    // Everything this player sends moves by the same amount (keys, controls, notes), in order
    void process(const LiveCopy& slot, bool playing, double p0, double bpm, double sr, int n, int baseChan, std::vector<Midi>& out) {
        if (n <= 0 || sr <= 0) return;
        const size_t from = out.size();
        processNow(slot, playing, p0, bpm, sr, n, baseChan, out);
        const int64_t d = (int64_t) std::llround(std::min<int>(slot.delayMs, 600) * sr / 1000.0);
        if (d > 0 || !later.empty()) {
            for (size_t i = from; i < out.size(); ++i) {
                int64_t t = clock + out[i].sample + d;
                if (!later.empty()) t = std::max(t, later.back().first);   // never ahead of what's already waiting
                later.push_back({t, out[i]});
            }
            out.resize(from);
            size_t k = 0;
            for (; k < later.size() && later[k].first < clock + n; ++k) { Midi m = later[k].second; m.sample = (int) std::clamp<int64_t>(later[k].first - clock, 0, n - 1); out.push_back(m); }
            later.erase(later.begin(), later.begin() + (long) k);
        }
        clock += n;
    }
    void processNow(const LiveCopy& slot, bool playing, double p0, double bpm, double sr, int n, int baseChan, std::vector<Midi>& out) {
        const double bps = std::max(20.0, bpm) / 60.0 / sr;
        curBpm = bpm;
        const double pos0 = playing ? p0 : freeBeat;
        curPlaying = playing;
        const double pos1 = pos0 + n * bps;
        // Logic jumped (located, looped, started or stopped): no waiting, the figure starts again from here
        const bool jump = playing != wasPlaying || std::abs(pos0 - lastEnd) > 0.05;
        wasPlaying = playing;
        if (jump) {
            if (hasPend) { hasPend = false; apply(pend, -1, pos0, 0, playing, baseChan, out); }
            else if (cur.count > 0 && moving(cur)) { stopAll(0, out); origin = startAt(pos0, playing); }
        }
        if (slot.serial != serial) {
            serial = slot.serial;
            hasPend = false;
            if (slot.timing == 0 && cur.count > 0 && moving(cur) && !jump) {
                const double st = stepOf(cur);
                const double rel = playing ? pos0 : pos0 - origin;   // while Logic plays: the song's grid; stopped: the figure's own
                const double phase = rel - std::floor(rel / st + 1e-9) * st;
                if (phase < std::min(0.3 * st, 0.1)) {   // a hair late: the step just gone, its note now
                    apply(slot, pos0 - phase, pos0, 0, playing, baseChan, out);
                    render(pos0 - phase, 0, 1, std::max(phase, 1e-9), baseChan, out);
                }
                else { pend = slot; hasPend = true; pendAt = pos0 - phase + st; }                                      // early: on the next step
            } else apply(slot, slot.timing == 1 ? pos0 : -1, pos0, 0, playing, baseChan, out);                      // follow me (or from silence)
        }
        // 1.2: the same notes, a new volume (a Mixer fader moved while you hold them): CC7 at once, nothing restarts
        if (slot.serial == serial && cur.count > 0 && slot.level != cur.level) {
            cur.level = slot.level;
            if (cur.level != 0xff && (int) cur.level != sentLevel) { out.push_back({0, (uint8_t) (0xB0 | ((baseChan + cur.chan) & 15)), 7, cur.level}); sentLevel = cur.level; }
        }
        // the same chord, a new loudness (your mod wheel or pedal moving): the figure follows it note by note
        if (slot.serial == serial && slot.count > 0 && cur.count > 0 && cur.figure != kHold && cur.figure != kHit) cur.velocity = slot.velocity;
        if (hasPend && slot.serial == pend.serial) pend.velocity = slot.velocity;
        if (hasPend && pendAt < pos1) {
            const int s = std::clamp((int) std::lround((pendAt - pos0) / bps), 0, n);
            render(pos0, 0, s, bps, baseChan, out);
            hasPend = false;
            apply(pend, pendAt, pendAt, std::min(s, n - 1), playing, baseChan, out);
            render(pos0 + s * bps, s, n, bps, baseChan, out);
        } else render(pos0, 0, n, bps, baseChan, out);
        lastEnd = pos1;
        if (!playing) freeBeat = pos1;
    }
    void allOff(std::vector<Midi>& out) {
        for (auto& [t, m] : later) if ((m.status & 0xF0) == 0x80) { Midi x = m; x.sample = 0; out.push_back(x); }   // what was waiting: its note-offs now, its notes never
        later.clear();
        stopAll(0, out); cur.count = 0; hasPend = false; sent = LiveCopy();
    }
    void resendSwitch() { sent = LiveCopy(); sentLevel = -1; for (auto& c : sentCtl) c = -1; }

private:
    struct On { uint8_t pitch, chan; double end; };
    std::vector<std::pair<int64_t, Midi>> later;   // 1.18: waiting (the sample it goes out at, on this player's clock)
    int64_t clock = 0;
    std::vector<On> on;
    uint32_t serial = 0;
    LiveCopy cur, pend, sent;   // sent: the articulation switch last sent
    int sentLevel = -1;         // the volume (CC7) last sent
    int sentCtl[128];           // the library's controls (CC) last sent
    bool ctlInit = [this] { for (auto& c : sentCtl) c = -1; return true; }();
    double curBpm = 120;
    bool hasPend = false, wasPlaying = false, curPlaying = false;
    double origin = 0, pendAt = 0, freeBeat = 0, lastEnd = -1e9;

    static bool moving(const LiveCopy& c) { return c.figure != kHold && c.figure != kHit; }
    static double stepOf(const LiveCopy& c) { return std::max(1.0 / 32, (double) c.stepBeats); }
    // from silence: the next step on the grid while Logic plays, right away on our own clock
    double startAt(double pos, bool playing) const { const double st = stepOf(cur); return playing ? std::ceil(pos / st - 1e-6) * st : pos; }
    // the new slot takes over at song position `at` (-1: from silence), at sample s of this block
    void apply(const LiveCopy& slot, double at, double pos, int s, bool playing, int baseChan, std::vector<Midi>& out) {
        // held notes (your tune, a held chord) follow your keys exactly: a note you still hold keeps
        // sounding, one you let go ends, a new one starts, at the velocity you played. Nothing is
        // stretched or re-struck, so the library reacts to your playing (its legato, its portamento by
        // velocity). A key switch goes out only when the articulation changes.
        const bool follow = slot.count > 0 && slot.figure == kHold && cur.count > 0 && cur.figure == kHold && slot.chan == cur.chan;
        const bool sameSwitch = cur.count > 0 && slot.switchKind == sent.switchKind && slot.switchData1 == sent.switchData1 && slot.switchData2 == sent.switchData2 && slot.chan == sent.chan
                                && slot.switch2Kind == sent.switch2Kind && slot.switch2Data1 == sent.switch2Data1 && slot.switch2Data2 == sent.switch2Data2;
        if (follow) {
            for (auto it = on.begin(); it != on.end();) {
                bool keep = false; for (int i = 0; i < slot.count; ++i) keep |= slot.pitches[i] == it->pitch;
                if (!keep) { out.push_back({s, (uint8_t) (0x80 | it->chan), it->pitch, 0}); it = on.erase(it); } else ++it;
            }
        }
        else if (cur.figure != kHit || slot.figure == kHit) stopAll(s, out);   // a crash rings on by itself (its notes end on time)
        cur = slot;
        if (cur.count == 0) { sent = LiveCopy(); return; }
        const uint8_t ch = (uint8_t) ((baseChan + cur.chan) & 15);
        if (cur.level != 0xff && (int) cur.level != sentLevel) { out.push_back({s, (uint8_t) (0xB0 | ch), 7, cur.level}); sentLevel = cur.level; }   // its idea's level
        for (int i = 0; i < 3; ++i) if (cur.ctlCC[i] < 128 && sentCtl[cur.ctlCC[i]] != (int) cur.ctlVal[i]) { out.push_back({s, (uint8_t) (0xB0 | ch), cur.ctlCC[i], cur.ctlVal[i]}); sentCtl[cur.ctlCC[i]] = cur.ctlVal[i]; }
        if (!sameSwitch) {
            // 1.4.6: each key at its own velocity (a legato key by velocity: 1 off, 127 on), and a second key with it
            auto one = [&] (uint8_t kind, uint8_t d1, uint8_t d2) {
                if (kind == kSwitch) { out.push_back({s, (uint8_t) (0x90 | ch), d1, (uint8_t) (d2 > 0 ? d2 : 100)}); out.push_back({s + 1, (uint8_t) (0x80 | ch), d1, 0}); }
                else if (kind == kCC) out.push_back({s, (uint8_t) (0xB0 | ch), d1, d2});
                else if (kind == kProgram) out.push_back({s, (uint8_t) (0xC0 | ch), d1, 0});
            };
            one(cur.switchKind, cur.switchData1, cur.switchData2);
            one(cur.switch2Kind, cur.switch2Data1, cur.switch2Data2);
            sent = cur;
        }
        origin = at >= 0 ? at : startAt(pos, playing);
        if (cur.figure == kHit) {   // struck once, at the velocity you played, and left to ring
            for (int i = 0; i < cur.count; ++i) noteOn(sameSwitch ? s : s + 2, ch, cur.pitches[i], cur.velocity, origin + 2.0, out);
            return;
        }
        if (cur.figure == kHold) for (int i = 0; i < cur.count; ++i) {
            bool sounding = false; for (auto& x : on) sounding |= x.pitch == cur.pitches[i] && x.chan == ch;
            if (!sounding) noteOn(sameSwitch ? s : s + 2, ch, cur.pitches[i], cur.velocity, 1e18, out);
        }
    }
    // the figure from sample s0 to s1 (b0: the song position at s0)
    void render(double b0, int s0, int s1, double bps, int baseChan, std::vector<Midi>& out) {
        if (s1 <= s0) return;
        const double b1 = b0 + (s1 - s0) * bps;
        const int last = s1 - 1;
        for (auto it = on.begin(); it != on.end();) {
            if (it->end < b1) { out.push_back({std::clamp(s0 + (int) ((it->end - b0) / bps), s0, last), (uint8_t) (0x80 | it->chan), it->pitch, 0}); it = on.erase(it); }
            else ++it;
        }
        if (cur.count == 0 || cur.figure == kHold || cur.figure == kHit) return;
        const uint8_t ch = (uint8_t) ((baseChan + cur.chan) & 15);
        if (cur.seqLen > 0) {   // 1.69.2: the playback's own notes for this chord, step by step from when you played it
            const double sq = std::max(1.0 / 48, (double) cur.seqStep);
            const double swingB = cur.swing > 0 && sq <= 0.51 ? cur.swing / 100.0 * 0.34 * sq : 0.0;
            for (long k = (long) std::ceil((b0 - origin - swingB) / sq - 1e-9); origin + k * sq < b1 - 1e-9; ++k) {
                if (k < 0) continue;
                const long kk = cur.seqFromBar && curPlaying ? std::lround((origin + k * sq) / sq) : k;   // the drums: on the bar's grid while the DAW plays
                const uint16_t mask = cur.seqMask[(size_t) (((kk % cur.seqLen) + cur.seqLen) % cur.seqLen)];
                if (mask == 0) continue;
                const double t0 = origin + k * sq;
                const double t = t0 + ((k & 1) ? swingB : 0.0);
                if (t < b0 - 1e-9 || t >= b1 - 1e-9) continue;
                const int s = std::clamp(s0 + (int) ((t - b0) / bps), s0, last);
                const bool beat = std::fabs(t0 - origin - std::round(t0 - origin)) < 1e-6;
                const long ki = ((kk % cur.seqLen) + cur.seqLen) % cur.seqLen;
                const int vel = std::clamp((int) cur.velocity + (cur.seqAcc != 0 ? (((cur.seqAcc >> (ki & 63)) & 1u) ? 14 : -8) : (beat ? 8 : -6)), 1, 127);   // 1.78: your grid's accents
                const double end = t + sq * std::max(1, (int) cur.seqDur[(size_t) (((kk % cur.seqLen) + cur.seqLen) % cur.seqLen)]) * 0.92;
                for (int i = 0; i < cur.count && i < 12; ++i) if ((mask >> i) & 1) noteOn(s, ch, cur.pitches[i], vel, end, out);
            }
            return;
        }
        const double st = stepOf(cur);
        // 1.9.2: swing: the off-beat steps (eighths and faster) a little late, as the idea's Swing knob says
        const double swingBeats = cur.swing > 0 && st <= 0.51 ? cur.swing / 100.0 * 0.34 * st : 0.0;
        for (long k = (long) std::ceil((b0 - origin - swingBeats) / st - 1e-9); origin + k * st < b1 - 1e-9; ++k) {
            if (k < 0) continue;
            const double t0 = origin + k * st;
            const long par = curPlaying ? std::lround(t0 / st) : k;   // off-beats counted from the bar while Logic plays
            const double t = t0 + ((par & 1) ? swingBeats : 0.0);
            if (t < b0 - 1e-9 || t >= b1 - 1e-9) continue;
            if (cur.patLen > 0) {   // the idea's rhythm (a gallop, 3+3+2): counted from the bar while Logic plays, from the start on our own
                const long step = curPlaying ? std::lround(t0 / st) : k;
                if (!((cur.pat >> (int) (((step % cur.patLen) + cur.patLen) % cur.patLen)) & 1)) continue;
            }
            const int s = std::clamp(s0 + (int) ((t - b0) / bps), s0, last);
            const bool beat = std::fabs(t0 - std::round(t0)) < 1e-6;
            const int vel = std::clamp((int) cur.velocity + (beat ? 8 : -6), 1, 127);
            const double end = t + st * (cur.figure == kPulse || cur.figure == kOstinato ? 0.8 : 0.95);
            if (cur.figure == kPulse) { for (int i = 0; i < cur.count; ++i) noteOn(s, ch, cur.pitches[i], vel, end, out); continue; }
            noteOn(s, ch, cur.pitches[cur.contour > 1 ? contourPick(k) : pick(k)], vel, end, out);
        }
    }
    // the idea's own path through the chord (the same 24 contours the song is written with)
    int contourPick(long k) const {
        static const int c[24][8] = {
            {0, 1, 2, 3, 4, 5, 6, 7}, {7, 6, 5, 4, 3, 2, 1, 0}, {0, 1, 2, 3, 4, 3, 2, 1}, {0, 2, 1, 3, 2, 4, 3, 5},
            {0, 2, 1, 2, 0, 2, 1, 2}, {0, 2, 4, 2, 0, 2, 4, 2}, {0, 1, 2, 1, 3, 2, 4, 3}, {0, 3, 1, 4, 2, 5, 3, 6},
            {0, 4, 2, 4, 1, 4, 2, 4}, {0, 2, 4, 6, 5, 3, 1, 3}, {4, 0, 4, 1, 4, 2, 4, 1}, {0, 1, 2, 4, 3, 2, 1, 2},
            {0, 4, 3, 2, 1, 4, 3, 2}, {2, 1, 0, 1, 2, 3, 4, 3}, {0, 0, 2, 2, 1, 1, 3, 3}, {0, 2, 1, 3, 2, 1, 0, 1},
            {0, 3, 2, 5, 4, 7, 6, 5}, {6, 4, 5, 3, 4, 2, 3, 1}, {0, 2, 4, 7, 4, 2, 0, 2}, {0, 5, 1, 5, 2, 5, 3, 5},
            {3, 2, 1, 0, 1, 2, 3, 4}, {0, 1, 0, 2, 0, 3, 0, 4}, {0, 2, 3, 1, 4, 5, 3, 6}, {0, 4, 1, 5, 2, 6, 3, 7}};
        const int n = std::max<int>(1, cur.count);
        if (cur.figure >= kScaleWave && cur.figure <= kSighs) return moveIndex(3 + (cur.figure - kArpDownUp), cur.contour, k, n);   // 1.69.1: the movement's own shapes, as the song
        int ix = c[std::clamp((int) cur.contour, 1, 24) - 1][((k % 8) + 8) % 8];
        if (cur.figure == kArpDown) ix = 7 - ix;
        return ix % n;
    }
    int pick(long k) const {
        const int n = std::max<int>(1, cur.count);
        switch (cur.figure) {
            case kArpDown: return n - 1 - (int) (k % n);
            case kArpDownUp: case kArpThirds: case kArpFourths: case kArpRandom: case kArpPedal: case kArpInOut:   // 1.4.3
            case kScaleWave: case kTurns: case kCascade: case kSighs:   // 1.67
                return arpIndex(3 + (cur.figure - kArpDownUp), k, n);
            case kArpUpDown: { const int per = std::max(1, 2 * n - 2); const int m = (int) (k % per); return m < n ? m : per - m; }
            // with 7ths and 9ths (5 notes or more) the patterns reach every note of your chord
            case kBroken: { static const int b[4] = {0, 2, 1, 3}, b5[8] = {0, 2, 1, 3, 2, 4, 1, 3}; return n >= 5 ? b5[k % 8] % n : b[k % 4] % n; }
            case kAlberti: { static const int a[4] = {0, 2, 1, 2}, a5[8] = {0, 4, 2, 4, 1, 4, 3, 4}; return n >= 5 ? a5[k % 8] % n : a[k % 4] % n; }
            case kOstinato: { static const int o[8] = {0, 2, 1, 2, 0, 3, 1, 2}, o5[8] = {0, 2, 1, 3, 0, 4, 2, 3}; return n >= 5 ? o5[k % 8] % n : o[k % 8] % n; }
            default: return (int) (k % n);
        }
    }
    void noteOn(int s, uint8_t ch, uint8_t pitch, int vel, double end, std::vector<Midi>& out) {
        for (auto it = on.begin(); it != on.end();) { if (it->pitch == pitch && it->chan == ch) { out.push_back({s, (uint8_t) (0x80 | ch), pitch, 0}); it = on.erase(it); } else ++it; }
        out.push_back({s, (uint8_t) (0x90 | ch), pitch, (uint8_t) vel});
        on.push_back({pitch, ch, end});
    }
    void stopAll(int s, std::vector<Midi>& out) {
        for (auto& x : on) out.push_back({s, (uint8_t) (0x80 | x.chan), x.pitch, 0});
        on.clear();
    }
};

inline void sortMidi(std::vector<Midi>& v) {
    // on the same sample: note-offs first (a note struck again ends, then starts), then the rest in their order. 1.58: but a
    // key tapped on and straight off on one sample (a key switch) keeps its order: its off moved first left the key down
    std::vector<uint8_t> rank(v.size(), 1);
    for (size_t i = 0; i < v.size(); ++i) {
        if ((v[i].status & 0xF0) != 0x80) continue;
        bool tap = false;
        for (size_t j = 0; j < i && !tap; ++j) tap = v[j].sample == v[i].sample && (v[j].status & 0xF0) == 0x90 && v[j].d2 > 0 && (v[j].status & 0x0F) == (v[i].status & 0x0F) && v[j].d1 == v[i].d1;
        rank[i] = tap ? 2 : 0;
    }
    std::vector<size_t> idx(v.size()); for (size_t i = 0; i < idx.size(); ++i) idx[i] = i;
    std::stable_sort(idx.begin(), idx.end(), [&] (size_t a, size_t b) {
        if (v[a].sample != v[b].sample) return v[a].sample < v[b].sample;
        const int ra = rank[a] == 2 ? 1 : rank[a], rb = rank[b] == 2 ? 1 : rank[b];   // a tap's off stays where it was among the rest
        return ra < rb;
    });
    std::vector<Midi> out; out.reserve(v.size()); for (size_t i : idx) out.push_back(v[i]);
    v.swap(out);
}

// 1.58: nothing left sounding. When an output has had nothing to play for 0.4 s (no keys of yours, no playback), any note
// it sent and never let go is let go, and the instrument hears "all notes off" once: a note an instrument kept (a
// legato script, a key switch in its playing range) can't hang on after you stop
// ---------------------------------------------------------------- 1.68: effects on keys
// The notes of an effect (a riser, a hit, a swell) arrive with their steady-clock times: each goes out on its sample,
// with its articulation's key first and its dynamics (CC1 and CC11) moving from start to end. A stop ends a group.
class FxPlayer {
public:
    // start reading from now (old effects in the channel aren't played)
    void attach(Shared& s, int o) { readIdx = s.fxWrite[o].load(std::memory_order_acquire); attached = o; }
    void process(Shared& s, int o, double sr, int n, int baseChan, std::vector<Midi>& out) {
        if (n <= 0 || sr <= 0) return;
        if (attached != o) attach(s, o);
        const uint64_t now = nowNs(), span = (uint64_t) ((double) n * 1e9 / sr);
        auto sampleAt = [&] (uint64_t t) { return t <= now ? 0 : (int) std::min<uint64_t>((uint64_t) n - 1, (uint64_t) ((double) (t - now) * sr / 1e9)); };
        readFx(s, o, readIdx, [&] (const FxData& d) {
            if (d.offNs == 0) { stops.push_back({d.onNs, d.group}); return; }
            if (pending.size() < 512) pending.push_back(d);
        });
        // stops: the group's notes end at the stop, its notes still to come never start
        for (auto st = stops.begin(); st != stops.end();) {
            if (st->first >= now + span) { ++st; continue; }
            const int smp = sampleAt(st->first);
            for (auto it = sounding.begin(); it != sounding.end();) {
                if (it->d.group == st->second) { out.push_back({smp, (uint8_t) (0x80 | ((baseChan + it->d.chan) & 15)), it->d.pitch, 0}); it = sounding.erase(it); } else ++it;
            }
            pending.erase(std::remove_if(pending.begin(), pending.end(), [&] (const FxData& d) { return d.group == st->second && d.onNs >= st->first; }), pending.end());
            st = stops.erase(st);
        }
        // notes that start in this block (in time order)
        std::stable_sort(pending.begin(), pending.end(), [] (const FxData& a, const FxData& b) { return a.onNs < b.onNs; });
        size_t k = 0;
        for (; k < pending.size() && pending[k].onNs < now + span; ++k) {
            const FxData& d = pending[k];
            const int smp = sampleAt(d.onNs);
            const uint8_t ch = (uint8_t) ((baseChan + d.chan) & 15);
            auto one = [&] (uint8_t kind, uint8_t d1, uint8_t d2) {
                if (kind == kSwitch) { out.push_back({smp, (uint8_t) (0x90 | ch), d1, (uint8_t) (d2 > 0 ? d2 : 100)}); out.push_back({smp, (uint8_t) (0x80 | ch), d1, 0}); }
                else if (kind == kCC) out.push_back({smp, (uint8_t) (0xB0 | ch), d1, d2});
                else if (kind == kProgram) out.push_back({smp, (uint8_t) (0xC0 | ch), d1, 0});
            };
            const bool sameSwitch = d.switchKind == sentKind && d.switchData1 == sentD1 && d.switchData2 == sentD2 && d.chan == sentChan;
            if (!sameSwitch && d.switchKind != 0xff) { one(d.switchKind, d.switchData1, d.switchData2); if (d.switch2Kind != 0xff) one(d.switch2Kind, d.switch2Data1, d.switch2Data2); }
            sentKind = d.switchKind; sentD1 = d.switchData1; sentD2 = d.switchData2; sentChan = d.chan;
            if (d.ccFrom != 0xff) { out.push_back({smp, (uint8_t) (0xB0 | ch), 1, d.ccFrom}); out.push_back({smp, (uint8_t) (0xB0 | ch), 11, d.ccFrom}); }
            for (auto it = sounding.begin(); it != sounding.end();) {   // the same note again: the old one ends first
                if (it->d.pitch == d.pitch && it->d.chan == d.chan) { out.push_back({smp, (uint8_t) (0x80 | ch), d.pitch, 0}); it = sounding.erase(it); } else ++it;
            }
            out.push_back({smp, (uint8_t) (0x90 | ch), d.pitch, (uint8_t) std::clamp((int) d.velocity, 1, 127)});
            sounding.push_back({d, d.ccFrom});
        }
        pending.erase(pending.begin(), pending.begin() + (long) k);
        // dynamics moving (every block, a step at most), and notes that end in this block
        for (auto it = sounding.begin(); it != sounding.end();) {
            const uint8_t ch = (uint8_t) ((baseChan + it->d.chan) & 15);
            if (it->d.ccFrom != 0xff && it->d.ccTo != 0xff && it->d.offNs > it->d.onNs) {
                const double f = std::clamp((double) ((int64_t) (now + span / 2) - (int64_t) it->d.onNs) / (double) (it->d.offNs - it->d.onNs), 0.0, 1.0);
                const int v = (int) std::lround(it->d.ccFrom + (it->d.ccTo - it->d.ccFrom) * f);
                if (v != it->sentCC && std::abs(v - it->sentCC) >= 2) { out.push_back({0, (uint8_t) (0xB0 | ch), 1, (uint8_t) v}); out.push_back({0, (uint8_t) (0xB0 | ch), 11, (uint8_t) v}); it->sentCC = v; }
            }
            if (it->d.offNs < now + span) { out.push_back({sampleAt(it->d.offNs), (uint8_t) (0x80 | ch), it->d.pitch, 0}); it = sounding.erase(it); }
            else ++it;
        }
    }
    bool busy() const { return !sounding.empty() || !pending.empty(); }
    void allOff(std::vector<Midi>& out, int baseChan) {
        for (auto& x : sounding) out.push_back({0, (uint8_t) (0x80 | ((baseChan + x.d.chan) & 15)), x.d.pitch, 0});
        sounding.clear(); pending.clear(); stops.clear(); sentKind = 0xfe;
    }
private:
    struct Sounding { FxData d; int sentCC; };
    std::vector<FxData> pending;
    std::vector<Sounding> sounding;
    std::vector<std::pair<uint64_t, uint8_t>> stops;
    uint32_t readIdx = 0; int attached = -1;
    uint8_t sentKind = 0xfe, sentD1 = 0, sentD2 = 0, sentChan = 0;
};

struct StuckGuard {
    uint8_t on[16][128] {};
    uint16_t used = 0;   // the channels that played a note since the last time (only those hear "all notes off")
    uint64_t idleSince = 0; bool swept = false;
    void track(const std::vector<Midi>& v) {
        for (auto& m : v) { const int ty = m.status & 0xF0, ch = m.status & 15;
            if (ty == 0x90 && m.d2 > 0) { on[ch][m.d1 & 127] = 1; used |= (uint16_t) (1u << ch); }
            else if (ty == 0x80 || ty == 0x90) on[ch][m.d1 & 127] = 0;
            else if (ty == 0xB0 && (m.d1 == 123 || m.d1 == 120)) for (auto& k : on[ch]) k = 0; }
    }
    // idle: nothing should sound on this output now
    void sweep(bool idle, uint64_t nowT, std::vector<Midi>& out, bool allNotesOff = true) {
        if (!idle) { idleSince = 0; swept = false; return; }
        if (idleSince == 0) { idleSince = nowT; return; }
        if (swept || nowT - idleSince < 400000000ull) return;
        swept = true;
        for (int c = 0; c < 16; ++c) for (int k = 0; k < 128; ++k) if (on[c][k]) { out.push_back({0, (uint8_t) (0x80 | c), (uint8_t) k, 0}); on[c][k] = 0; }
        if (allNotesOff) for (int c = 0; c < 16; ++c) if (used & (1u << c)) out.push_back({0, (uint8_t) (0xB0 | c), 123, 0});
        used = 0;
    }
    void reset() { for (auto& c : on) for (auto& k : c) k = 0; used = 0; idleSince = 0; swept = false; }
};

// 1.9.2: no echoes. The same note on the same channel struck again while it's still sounding, less than 0.6 s
// after (the song and your live playing, or your keyboard reaching the track and Batuta both playing it): the
// second strike is dropped (and the extra note-off with it). A figure's repeated notes end before the next one
// starts, so they always pass; a key switch (on and off on the same sample) is never touched.
struct EchoGuard {
    uint64_t onNs[16][128] {};
    uint8_t sounding[16][128] {}, extraOff[16][128] {};
    int dropped = 0;
    void filter(std::vector<Midi>& v, uint64_t blockNs, double rate) {
        // key switches and other instant pairs: on and off for the same key on the same sample
        std::vector<char> instant(v.size(), 0);
        for (size_t i = 0; i < v.size(); ++i) {
            const int ty = v[i].status & 0xF0; if (ty != 0x90 || v[i].d2 == 0) continue;
            for (size_t j = 0; j < v.size(); ++j) if (j != i && v[j].sample == v[i].sample && (v[j].status & 0x0F) == (v[i].status & 0x0F) && v[j].d1 == v[i].d1
                                                   && ((v[j].status & 0xF0) == 0x80 || ((v[j].status & 0xF0) == 0x90 && v[j].d2 == 0))) { instant[i] = instant[j] = 1; }
        }
        std::vector<Midi> out; out.reserve(v.size());
        for (size_t i = 0; i < v.size(); ++i) {
            const auto& m = v[i];
            const int ty = m.status & 0xF0, ch = m.status & 0x0F, k = m.d1 & 127;
            const bool on = ty == 0x90 && m.d2 > 0, off = ty == 0x80 || (ty == 0x90 && m.d2 == 0);
            if (instant[i] || (!on && !off)) { out.push_back(m); continue; }
            const uint64_t t = blockNs + (uint64_t) ((double) m.sample / std::max(1.0, rate) * 1e9);
            if (on) {
                if (sounding[ch][k] > 0 && t >= onNs[ch][k] && t - onNs[ch][k] < 600000000ull) { ++extraOff[ch][k]; ++dropped; continue; }
                sounding[ch][k] = (uint8_t) std::min(255, sounding[ch][k] + 1); onNs[ch][k] = t; out.push_back(m);
            } else {
                if (extraOff[ch][k] > 0) { --extraOff[ch][k]; continue; }   // the dropped strike's note-off (the first one ends the note later)
                if (sounding[ch][k] > 0) --sounding[ch][k];
                out.push_back(m);
            }
        }
        v.swap(out);
    }
    void reset() { for (auto& a : sounding) for (auto& x : a) x = 0; for (auto& a : extraOff) for (auto& x : a) x = 0; }
};

} // namespace batuta
