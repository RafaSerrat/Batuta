// Timing checks for the score and live players (what each Link plays).
#include "link/Players.h"
#include <cstdio>
#include <string>
using namespace batuta;
static int failures = 0;
static void check(bool ok, const std::string& w) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", w.c_str()); if (!ok) ++failures; }

int main() {
    // a score: key switch C0 then 8 eighths, CC1 ramp, key switch D0 at beat 4 then a long note
    std::vector<Event> ev;
    auto add = [&] (float st, float len, uint8_t kind, uint8_t a, uint8_t b) { Event e; e.start = st; e.length = len; e.kind = kind; e.data1 = a; e.data2 = b; ev.push_back(e); };
    add(0, 1.0f / 32, kSwitch, 24, 100);
    for (int i = 0; i < 8; ++i) { if (i == 0) add(0, 0, kCC, 1, 40); add(i * 0.5f, 0.25f, kNote, (uint8_t) (60 + i), 90); }
    add(4, 1.0f / 32, kSwitch, 26, 100); add(4, 0, kCC, 1, 90); add(4, 4, kNote, 72, 100);
    const double sr = 48000, bpm = 120; const int bs = 512; const double bps = bpm / 60 / sr;
    // straight playback
    {
        ScorePlayer p; std::vector<Midi> out; int ons = 0, sw = 0, cc = 0; bool switchBeforeNote = true; int lastSwitchSample = -1;
        for (double ppq = 0; ppq < 9; ppq += bs * bps) {
            out.clear(); p.process(ev.data(), (int) ev.size(), true, ppq, bpm, sr, bs, 0, out); sortMidi(out);
            for (auto& m : out) {
                if ((m.status & 0xF0) == 0x90 && m.d1 < 36) { ++sw; lastSwitchSample = m.sample; }
                else if ((m.status & 0xF0) == 0x90) { ++ons; if (m.d1 == 60 || m.d1 == 72) switchBeforeNote &= lastSwitchSample == m.sample; lastSwitchSample = -2; }
                if ((m.status & 0xF0) == 0xB0) ++cc;
            }
        }
        check(ons == 9 && sw == 2 && cc == 2, "plays 9 notes, 2 key switches, 2 controllers (" + std::to_string(ons) + ", " + std::to_string(sw) + ", " + std::to_string(cc) + ")");
        check(switchBeforeNote, "each key switch goes out on the same sample as its note, just before it");
    }
    // start in the middle of the long note: key switch D0 and CC1 90 are chased, the note sounds at once
    {
        ScorePlayer p; std::vector<Midi> out; p.process(ev.data(), (int) ev.size(), true, 5.0, bpm, sr, bs, 0, out); sortMidi(out);
        bool sw = false, cc = false, note = false;
        for (auto& m : out) { sw |= (m.status & 0xF0) == 0x90 && m.d1 == 26; cc |= (m.status & 0xF0) == 0xB0 && m.d2 == 90; note |= (m.status & 0xF0) == 0x90 && m.d1 == 72; }
        check(sw && cc && note, "Play from beat 5: the D0 key switch, the dynamics and the note under way are sent at once");
    }
    // live: an arpeggio in sixteenths locked to the song position, key switch first
    {
        LivePlayer lp; std::vector<Midi> out;
        LiveCopy c; c.serial = 1; c.count = 3; c.pitches[0] = 62; c.pitches[1] = 65; c.pitches[2] = 69; c.velocity = 90; c.figure = kArpUp; c.stepBeats = 0.25f;
        c.switchKind = kSwitch; c.switchData1 = 29; c.switchData2 = 100;
        std::vector<std::pair<double, int>> ons; bool firstIsSwitch = false; bool sawFirst = false;
        for (double ppq = 1.03; ppq < 3; ppq += bs * bps) {
            out.clear(); lp.process(c, true, ppq, bpm, sr, bs, 0, out); sortMidi(out);
            for (auto& m : out) if ((m.status & 0xF0) == 0x90) {
                if (!sawFirst) { firstIsSwitch = m.d1 == 29; sawFirst = true; }
                if (m.d1 >= 60) ons.push_back({ppq + m.sample * bps, m.d1});
            }
        }
        bool grid = true; for (auto& [t, p] : ons) grid &= std::abs(t / 0.25 - std::round(t / 0.25)) < 0.01;
        bool order = ons.size() >= 6 && ons[0].second == 62 && ons[1].second == 65 && ons[2].second == 69 && ons[3].second == 62;
        check(firstIsSwitch, "live: the spiccato key switch goes out before the first note");
        check(grid && order && ons.size() >= 7, "live: sixteenth arpeggio on the beat grid, up the chord (" + std::to_string(ons.size()) + " notes)");
        // let go
        c.serial = 2; c.count = 0; out.clear(); lp.process(c, true, 3.0, bpm, sr, bs, 0, out);
        int offs = 0; for (auto& m : out) offs += (m.status & 0xF0) == 0x80;
        check(offs >= 1, "live: letting go stops the arpeggio");
    }
    // live chord changes on an arpeggio in 8ths (Logic playing at 100 BPM): when does the new chord's first note sound?
    {
        const double bps100 = 100.0 / 60 / sr;
        auto firstNew = [&] (int timing, double pressAt) {
            LivePlayer lp; std::vector<Midi> out; LiveCopy a; a.serial = 1; a.count = 3; a.pitches[0] = 50; a.pitches[1] = 53; a.pitches[2] = 57; a.figure = kArpUp; a.stepBeats = 0.5f; a.timing = (uint8_t) timing;
            LiveCopy b = a; b.serial = 2; b.pitches[0] = 48; b.pitches[1] = 52; b.pitches[2] = 55;
            double when = -1; bool pressed = false;
            for (double ppq = 0; ppq < 4 && when < 0; ppq += bs * bps100) {
                const bool now = ppq + bs * bps100 > pressAt && !pressed;
                // the press lands inside this block: split it there, like Batuta's 12 ms window would
                if (now) {
                    const int cut = std::clamp((int) ((pressAt - ppq) / bps100), 0, bs);
                    out.clear(); lp.process(a, true, ppq, 100, sr, cut, 0, out);
                    out.clear(); lp.process(b, true, ppq + cut * bps100, 100, sr, bs - cut, 0, out);
                    for (auto& m : out) if ((m.status & 0xF0) == 0x90 && (m.d1 == 48 || m.d1 == 52 || m.d1 == 55)) { when = ppq + (cut + m.sample) * bps100; break; }
                    pressed = true; continue;
                }
                out.clear(); lp.process(pressed ? b : a, true, ppq, 100, sr, bs, 0, out);
                if (pressed) for (auto& m : out) if ((m.status & 0xF0) == 0x90 && (m.d1 == 48 || m.d1 == 52 || m.d1 == 55)) { when = ppq + m.sample * bps100; break; }
            }
            return when;
        };
        const double t1 = firstNew(0, 1.30), t2 = firstNew(1, 1.30), t3 = firstNew(0, 1.53);
        std::printf("      new chord pressed at beat 1.30: follow tempo %.3f, follow me %.3f; pressed a hair late at 1.53: %.3f\n", t1, t2, t3);
        check(std::abs(t1 - 1.5) < 0.02, "follow tempo: a new chord comes in on the arpeggio's next 8th");
        check(std::abs(t2 - 1.3) < 0.02, "follow me: a new chord starts the moment you play it");
        check(t3 >= 1.53 - 1e-3 && t3 < 1.56, "follow tempo: a chord a hair late joins at once, in time");
    }
    {   // a tune live is passed on as you play it: E pressed while C is still held (an overlap), then C let go
        LivePlayer lp; std::vector<Midi> all; const double bpsL = 100.0 / 60 / sr; double ppq = 0;
        LiveCopy a; a.serial = 1; a.count = 1; a.pitches[0] = 72; a.velocity = 60; a.figure = kHold; a.switchKind = kSwitch; a.switchData1 = 24;
        LiveCopy b = a; b.serial = 2; b.count = 2; b.pitches[0] = 72; b.pitches[1] = 76; b.velocity = 12;   // E at portamento velocity
        LiveCopy c = a; c.serial = 3; c.pitches[0] = 76; c.velocity = 12;                                      // C let go
        for (int k = 0; k < 9; ++k) { std::vector<Midi> o; lp.process(k < 3 ? a : k < 6 ? b : c, false, ppq, 100, sr, bs, 0, o); for (auto m : o) { m.sample += k * bs; all.push_back(m); } ppq += bs * bpsL; }
        int on76 = -1, off72 = -1, ons72 = 0, switches = 0, vel76 = -1;
        for (auto& m : all) {
            if ((m.status & 0xF0) == 0x90 && m.d1 == 24) ++switches;
            if ((m.status & 0xF0) == 0x90 && m.d1 == 72) ++ons72;
            if ((m.status & 0xF0) == 0x90 && m.d1 == 76 && on76 < 0) { on76 = m.sample; vel76 = m.d2; }
            if ((m.status & 0xF0) == 0x80 && m.d1 == 72 && off72 < 0) off72 = m.sample;
        }
        std::printf("      tune live: E on at %d (velocity %d), C off at %d, C struck %d time(s), key switches %d\n", on76, vel76, off72, ons72, switches);
        check(on76 == 3 * bs && off72 == 6 * bs, "live tune: each note from your key down to your key up (the overlap is yours, nothing stretched)");
        check(ons72 == 1 && vel76 == 12 && switches == 1, "live tune: a held note isn't struck again, your velocity as played, the key switch sent once");
    }
    {   // one chord held, the wheel rising: each new note of the arpeggio louder, no waiting for the next chord
        LivePlayer lp; const double bpsW = 100.0 / 60 / sr; double ppq = 0; std::vector<int> vels;
        LiveCopy c; c.serial = 7; c.count = 3; c.pitches[0] = 60; c.pitches[1] = 64; c.pitches[2] = 67; c.figure = kArpUp; c.stepBeats = 0.25f;
        for (int k = 0; k < 240; ++k) {
            c.velocity = (uint8_t) std::clamp(30 + k / 3, 1, 127);   // the wheel moving up while you hold the chord
            std::vector<Midi> o; lp.process(c, true, ppq, 100, sr, bs, 0, o); ppq += bs * bpsW;
            for (auto& m : o) if ((m.status & 0xF0) == 0x90) vels.push_back(m.d2);
        }
        int rises = 0; for (size_t i = 1; i < vels.size(); ++i) rises += vels[i] > vels[i - 1] + 2;
        std::printf("      arpeggio on one chord, wheel rising: %zu notes, velocities %d ... %d\n", vels.size(), vels.empty() ? 0 : vels.front(), vels.empty() ? 0 : vels.back());
        check(vels.size() > 8 && vels.back() > vels.front() + 40 && rises >= (int) vels.size() / 3, "live: a moving figure follows your mod wheel note by note (no jump at the next chord)");
    }
    {   // a cymbal crash live: struck at once (Logic playing, mid-step), at your velocity, left to ring when the chord changes
        LivePlayer lp; const double bpsC = 100.0 / 60 / sr; double ppq = 3.37; std::vector<Midi> all;
        LiveCopy hit; hit.serial = 1; hit.count = 1; hit.pitches[0] = 49; hit.velocity = 118; hit.figure = kHit; hit.timing = 1;
        LiveCopy none; none.serial = 2; none.count = 0;
        LiveCopy again = hit; again.serial = 3; again.velocity = 121;
        for (int k = 0; k < 160; ++k) {
            std::vector<Midi> o; lp.process(k < 2 ? hit : k < 60 ? none : again, true, ppq, 100, sr, bs, 0, o); ppq += bs * bpsC;
            for (auto m : o) { m.sample += k * bs; all.push_back(m); }
        }
        int first = -1, vel = 0, offAt = -1, ons = 0, vel2 = 0;
        for (auto& m : all) {
            if ((m.status & 0xF0) == 0x90 && m.d1 == 49) { if (first < 0) { first = m.sample; vel = m.d2; } else vel2 = m.d2; ++ons; }
            if ((m.status & 0xF0) == 0x80 && m.d1 == 49 && offAt < 0) offAt = m.sample;
        }
        std::printf("      crash: on at %d (velocity %d), off at %d (%.2f beats), struck %d times (second at %d)\n", first, vel, offAt, offAt * bpsC, ons, vel2);
        check(first >= 0 && first <= 2 && vel == 118, "live crash: struck the moment you play it, at your velocity (no waiting for the beat)");
        check(offAt > 30 * bs && ons == 2 && vel2 == 121, "live crash: rings on when the chord changes, struck again by the next one");
    }
    {   // the idea's rhythm live: a gallop (x.xx) in sixteenths, counted from the bar while Logic plays
        LivePlayer lp; const double bpsG = 100.0 / 60 / sr; double ppq = 0; std::vector<int> steps;
        LiveCopy c; c.serial = 9; c.count = 3; c.pitches[0] = 60; c.pitches[1] = 64; c.pitches[2] = 67; c.figure = kPulse; c.stepBeats = 0.25f; c.pat = 0b1101; c.patLen = 4;
        for (int k = 0; k < 400; ++k) { std::vector<Midi> o; lp.process(c, true, ppq, 100, sr, bs, 0, o); for (auto& m : o) if ((m.status & 0xF0) == 0x90 && m.d1 == 60) steps.push_back((int) std::lround((ppq + m.sample * bpsG) / 0.25)); ppq += bs * bpsG; }
        bool ok = steps.size() > 8; for (int st : steps) ok &= st % 4 != 1;
        int threes = 0; for (int st : steps) threes += st % 4 == 3;
        std::printf("      gallop live: %zu notes, none on the second sixteenth of a beat\n", steps.size());
        check(ok && threes > 2, "live: the gallop skips the second sixteenth of each beat (x.xx)");
    }
    // 1.2 the Mixer while the song plays: a new score (a fader moved) sends its volume at once, mid-note
    {
        std::vector<Event> a1 = ev, a2 = ev;
        auto vol = [] (std::vector<Event>& v, uint8_t x) { Event e; e.start = 4; e.length = 0; e.kind = kCC; e.data1 = 7; e.data2 = x; v.insert(v.begin() + 10, e); };
        vol(a1, 100); vol(a2, 64);
        ScorePlayer p; std::vector<Midi> out; double ppq = 4.5;
        p.scoreChanged(1); for (int i = 0; i < 4; ++i) { out.clear(); p.process(a1.data(), (int) a1.size(), true, ppq, bpm, sr, bs, 0, out); ppq += bs * bps; }
        p.scoreChanged(2); out.clear(); p.process(a2.data(), (int) a2.size(), true, ppq, bpm, sr, bs, 0, out);
        int got = -1; bool retrig = false; for (auto& m : out) { if ((m.status & 0xF0) == 0xB0 && m.d1 == 7) got = m.d2; retrig |= (m.status & 0xF0) == 0x90; }
        check(got == 64 && !retrig, "Mixer while playing: the new volume (CC7 64) goes out at once, mid-note, nothing re-struck (" + std::to_string(got) + ")");
    }
    {   // and live: the same chord held, a new level: CC7 at once, the notes go on
        LivePlayer lp; std::vector<Midi> out; LiveCopy c; c.serial = 5; c.count = 3; c.pitches[0] = 48; c.pitches[1] = 52; c.pitches[2] = 55; c.figure = kHold; c.level = 127; c.velocity = 90;
        double ppq = 0; const double bpsL = 120.0 / 60 / sr;
        for (int i = 0; i < 3; ++i) { out.clear(); lp.process(c, false, ppq, 120, sr, bs, 0, out); ppq += bs * bpsL; }
        c.level = 90; out.clear(); lp.process(c, false, ppq, 120, sr, bs, 0, out);
        int got = -1, ons = 0, offs = 0; for (auto& m : out) { if ((m.status & 0xF0) == 0xB0 && m.d1 == 7) got = m.d2; ons += (m.status & 0xF0) == 0x90; offs += (m.status & 0xF0) == 0x80; }
        check(got == 90 && ons == 0 && offs == 0, "Mixer live: holding a chord, the fader's new volume (CC7 90) at once, the chord keeps sounding");
    }
    {   // 1.18: a tune player asked to wait (delayMs) sends its key switch and notes that much later, in order, across blocks; let go
        const double sr = 48000; const int B = 256;
        LivePlayer lp; LiveCopy c; c.serial = 9; c.count = 1; c.pitches[0] = 72; c.figure = kHold; c.velocity = 80; c.timing = 1; c.switchKind = kSwitch; c.switchData1 = 24; c.switchData2 = 100; c.delayMs = 50;
        std::vector<Midi> all; long t = 0; double ppq = 0;
        for (int b = 0; b < 40; ++b) { std::vector<Midi> out; if (b == 20) { c.serial = 10; c.count = 0; } lp.process(c, false, ppq, 100, sr, B, 0, out); for (auto m : out) { m.sample += (int) t; all.push_back(m); } t += B; }
        long sw = -1, on = -1, off = -1;
        for (auto& m : all) { if ((m.status & 0xF0) == 0x90 && m.d1 == 24 && sw < 0) sw = m.sample; if ((m.status & 0xF0) == 0x90 && m.d1 == 72 && on < 0) on = m.sample; if ((m.status & 0xF0) == 0x80 && m.d1 == 72) off = m.sample; }
        const long want = (long) (0.05 * sr);
        check(sw >= want - 2 && sw <= want + 2 && on >= sw && off > on && off >= 20 * B + want - 2, "1.18: a player waiting 50 ms sends its switch at " + std::to_string(sw) + " (" + std::to_string(want) + "), note after it, let go 50 ms late too");
        LivePlayer lq; std::vector<Midi> out2; LiveCopy d = c; d.serial = 11; d.count = 1; d.delayMs = 300; lq.process(d, false, 0, 100, sr, B, 0, out2); lq.allOff(out2);
        bool stray = false; for (int b = 0; b < 100; ++b) { std::vector<Midi> o3; LiveCopy z; z.serial = 11; lq.process(z, false, 0, 100, sr, B, 0, o3); for (auto& m : o3) stray |= (m.status & 0xF0) == 0x90 && m.d1 == 72; }
        check(!stray, "1.18: all notes off drops what was waiting (no late note after it)");
    }
    std::printf("\n%s (%d failed)\n", failures == 0 ? "ALL TIMING CHECKS PASSED" : "SOME TIMING CHECKS FAILED", failures);
    return failures ? 1 : 0;
}
