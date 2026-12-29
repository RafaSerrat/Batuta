// Opening MIDI files: Sonotation's "for Batuta" file (tracks named by role,
// key and chord markers) and any other Standard MIDI File.
#include "Music.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>

namespace bt {

MidiRead readMidi(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) { MidiRead r; r.error = "Can't open the file"; return r; }
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    return readMidi(d.data(), d.size());
}

MidiRead readMidi(const uint8_t* d, size_t n) {
    MidiRead r;
    auto be32 = [&] (size_t i) { return (uint32_t) d[i] << 24 | (uint32_t) d[i + 1] << 16 | (uint32_t) d[i + 2] << 8 | d[i + 3]; };
    auto be16 = [&] (size_t i) { return (uint16_t) (d[i] << 8 | d[i + 1]); };
    if (n < 14 || std::string((const char*) d, 4) != "MThd") { r.error = "This isn't a MIDI file"; return r; }
    const int ntrk = be16(10), division = be16(12);
    if (division & 0x8000) { r.error = "This MIDI file uses SMPTE time, which Batuta can't read yet"; return r; }
    const double ppq = division > 0 ? division : 480;
    size_t pos = 8 + be32(4);
    bool tempoSet = false, sigSet = false;
    std::vector<std::pair<double, std::pair<int, int>>> sigs;   // beat, num/den
    for (int t = 0; t < ntrk && pos + 8 <= n; ++t) {
        if (std::string((const char*) d + pos, 4) != "MTrk") break;
        const size_t len = be32(pos + 4), end = std::min(n, pos + 8 + len);
        size_t i = pos + 8;
        uint64_t tick = 0; uint8_t status = 0;
        MidiTrack trk;
        std::map<int, std::vector<std::pair<uint64_t, int>>> open;   // (channel << 8 | pitch) -> starts
        auto varlen = [&] () { uint32_t v = 0; for (int k = 0; k < 4 && i < end; ++k) { const uint8_t b = d[i++]; v = (v << 7) | (b & 0x7f); if (!(b & 0x80)) break; } return v; };
        int chanCount[16] = {};
        while (i < end) {
            tick += varlen();
            if (i >= end) break;
            uint8_t b = d[i];
            if (b & 0x80) { status = b; ++i; }
            else if (status == 0) break;
            if (status == 0xff) {
                const uint8_t type = d[i++]; const uint32_t l = varlen();
                if (i + l > end) break;
                const std::string text((const char*) d + i, l);
                const double beat = tick / ppq;
                if (type == 0x03 && trk.name.empty()) trk.name = text;
                else if (type == 0x06 || (type == 0x01 && text.rfind("Key:", 0) == 0)) r.markers.push_back({beat, text});
                else if (type == 0x51 && l == 3) { const uint32_t us = (uint32_t) d[i] << 16 | (uint32_t) d[i + 1] << 8 | d[i + 2]; if (us) { r.tempos.push_back({beat, 60000000.0 / us}); if (beat < 1e-6) r.bpm = 60000000.0 / us; }   /* 1.84.1: only a tempo at the very start sets it; before a later first tempo the file plays at 120 (MIDI's default) */ tempoSet = true; }
                else if (type == 0x58 && l >= 2) { sigs.push_back({beat, {d[i], 1 << d[i + 1]}}); sigSet = true; }
                i += l;
                if (type == 0x2f) break;
                status = 0;   // running status doesn't survive meta events
            } else if (status == 0xf0 || status == 0xf7) {
                const uint32_t l = varlen(); i += l; status = 0;
            } else {
                const int hi = status & 0xf0, ch = status & 0x0f;
                const int need = (hi == 0xc0 || hi == 0xd0) ? 1 : 2;
                if (i + (size_t) need > end) break;
                const int a = d[i], v = need > 1 ? d[i + 1] : 0;
                i += (size_t) need;
                if (hi == 0x90 && v > 0) { open[ch << 8 | a].push_back({tick, v}); ++chanCount[ch]; }
                else if (hi == 0x80 || (hi == 0x90 && v == 0)) {
                    auto& o = open[ch << 8 | a];
                    if (!o.empty()) {
                        const auto [st, vel] = o.front(); o.erase(o.begin());
                        SNote sn; sn.start = st / ppq; sn.len = std::max(1.0 / 64, (double) (tick - st) / ppq); sn.pitch = a; sn.vel = vel;
                        trk.notes.push_back(sn);
                    }
                }
            }
        }
        // notes never released end with the track
        for (auto& [k, o] : open) for (auto& [st, vel] : o) { SNote sn; sn.start = st / ppq; sn.len = std::max(0.25, (double) (tick - st) / ppq); sn.pitch = k & 0xff; sn.vel = vel; trk.notes.push_back(sn); }
        int best = 0; for (int c = 1; c < 16; ++c) if (chanCount[c] > chanCount[best]) best = c;
        trk.channel = best;
        std::sort(trk.notes.begin(), trk.notes.end(), [] (const SNote& x, const SNote& y) { return x.start < y.start || (x.start == y.start && x.pitch < y.pitch); });
        if (!trk.notes.empty()) r.tracks.push_back(trk);
        pos = pos + 8 + len;
    }
    std::sort(sigs.begin(), sigs.end());
    if (sigSet && !sigs.empty() && sigs.front().first < 1e-6) { r.num = sigs.front().second.first; r.den = sigs.front().second.second; }
    // later time signatures: convert beats to bars
    {
        Song tmp; tmp.num = r.num; tmp.den = r.den;
        for (auto& [beat, sig] : sigs) {
            if (beat < 1e-6) continue;
            const int bar = tmp.barAt(beat + 1e-6);
            if (std::abs(tmp.barStart(bar) - beat) > 1e-3) continue;   // only on bar lines
            orch::MeterChange m; m.bar = bar; m.num = sig.first; m.den = sig.second;
            tmp.meter.push_back(m); r.meter.push_back(m);
        }
    }
    std::sort(r.markers.begin(), r.markers.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
    r.ok = !r.tracks.empty();
    if (!r.ok && r.error.empty()) r.error = "There are no notes in this file";
    return r;
}

LineRole roleFromTrackName(const std::string& nIn) {
    std::string n; for (char c : nIn) n += (char) std::tolower((unsigned char) c);
    auto has = [&] (const char* w) { return n.find(w) != std::string::npos; };
    if (has("second") || has("2nd") || has("voice 2") || has("voice2") || has("harmony vocal") || has("duet")) return LineRole::SecondVoice;
    if (has("counter") || has("obbligato") || has("descant")) return LineRole::Counter;
    if (has("lead") || has("melody") || has("tune") || has("soprano") || has("theme")) return LineRole::Melody;
    if (has("bass") || has("bajo") || has("left hand")) return LineRole::Bass;
    if (has("pad")) return LineRole::Pad;
    if (has("harmony") || has("alto") || has("tenor") || has("chord") || has("inner") || has("comp") || has("acorde")) return LineRole::Harmony;
    return LineRole::Other;
}

Song songFromMidi(const MidiRead& r, const std::string& title) {
    Song s;
    s.title = title; s.bpm = r.bpm > 0 ? r.bpm : 120; s.num = r.num; s.den = r.den; s.meter = r.meter;
    s.tempo = tempoFromFile(r, s.bpm);
    for (auto& t : r.tracks) {
        Line l; l.name = t.name.empty() ? std::string("Track ") + std::to_string(s.lines.size() + 1) : t.name;
        l.role = roleFromTrackName(l.name);
        l.notes = t.notes;
        for (auto& nt : l.notes) nt.id = s.nextId++;
        s.lines.push_back(l);
    }
    guessLineRoles(s, 0);
    // one unnamed track (a piano part): Batuta finds the melody and bass in it while arranging
    double last = 0; for (auto& l : s.lines) for (auto& n : l.notes) last = std::max(last, n.start + n.len);
    s.bars = 1; while (s.barStart(s.bars) < last - 1e-6 && s.bars < 2048) ++s.bars;
    // Sonotation's markers: "Key: D Dorian" and chord names
    std::vector<std::pair<double, std::pair<int, int>>> keyMarks;
    std::vector<std::pair<double, orch::Chord>> chordMarks;
    for (auto& [beat, text] : r.markers) {
        if (text.rfind("Key:", 0) == 0) {
            std::string k = text.substr(4); while (!k.empty() && k.front() == ' ') k.erase(k.begin());
            orch::Chord root;
            const size_t sp = k.find(' ');
            if (sp == std::string::npos) continue;
            if (!parseChordName(k.substr(0, sp), root)) continue;
            const int mode = orch::findMode(k.substr(sp + 1));
            if (mode >= 0) keyMarks.push_back({beat, {root.root, mode}});
        } else {
            orch::Chord c;
            if (parseChordName(text, c)) chordMarks.push_back({beat, c});
        }
    }
    if (!keyMarks.empty() || !chordMarks.empty()) {
        s.fromMarkers = true;
        for (size_t i = 0; i < keyMarks.size(); ++i) {
            KeySpan k; k.startBar = s.barAt(keyMarks[i].first + 1e-6); k.endBar = i + 1 < keyMarks.size() ? s.barAt(keyMarks[i + 1].first + 1e-6) : s.bars;
            k.tonic = keyMarks[i].second.first; k.mode = keyMarks[i].second.second; k.sure = 1;
            if (!s.keys.empty() && k.startBar <= s.keys.back().startBar) s.keys.pop_back();
            s.keys.push_back(k);
        }
        if (!s.keys.empty()) s.keys.front().startBar = 0;
        for (size_t i = 0; i < chordMarks.size(); ++i) {
            ChordSpan c; c.start = chordMarks[i].first; c.end = i + 1 < chordMarks.size() ? chordMarks[i + 1].first : s.length();
            c.bar = s.barAt(c.start + 1e-6); c.chord = chordMarks[i].second;
            // a chord that crosses a bar line is shown in each bar
            double a = c.start;
            while (a < c.end - 1e-6) {
                const int bar = s.barAt(a + 1e-6);
                ChordSpan piece = c; piece.start = a; piece.bar = bar; piece.end = std::min(c.end, s.barStart(bar + 1));
                s.chords.push_back(piece);
                a = piece.end;
            }
        }
        if (s.keys.empty()) {   // chord markers but no key markers: find the keys, keep the chords as written
            auto chords = s.chords;
            s.fromMarkers = false; analyse(s);
            s.chords = chords; s.fromMarkers = true;
        }
    }
    analyse(s);
    return s;
}

} // namespace bt
