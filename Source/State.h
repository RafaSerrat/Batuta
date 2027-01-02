// Saving Batuta's document with the Logic project, and articulation maps as files.
#pragma once
#include <juce_core/juce_core.h>
#include "core/Music.h"

// 1.77 a rhythm grid in a song file: "on,bars,pick,swing,colour|divs|steps|shape|name(hex)"
inline juce::String gridToText(const bt::RGrid& g) {
    juce::String t; t << (g.on ? 1 : 0) << "," << g.bars << "," << g.pick << "," << g.swing << "," << (g.colour ? 1 : 0) << "|";
    for (size_t i = 0; i < g.divs.size(); ++i) t << (i ? "." : "") << g.divs[i];
    t << "|"; for (auto x : g.steps) t << (int) x;
    t << "|"; for (size_t i = 0; i < g.shape.size(); ++i) { if (i) t << ":"; for (size_t j = 0; j < g.shape[i].size(); ++j) t << (j ? "." : "") << g.shape[i][j]; }
    t << "|"; for (unsigned char ch : g.name) t << juce::String::toHexString((int) ch).paddedLeft('0', 2);
    return t;
}
inline juce::StringArray splitKeep(const juce::String& s, juce::juce_wchar c) {   // empty fields kept
    juce::StringArray out; int a = 0;
    for (;;) { const int i = s.indexOfChar(a, c); if (i < 0) { out.add(s.substring(a)); break; } out.add(s.substring(a, i)); a = i + 1; }
    return out;
}
inline bt::RGrid gridFromText(const juce::String& s) {
    bt::RGrid g; auto parts = splitKeep(s, '|'); while (parts.size() < 5) parts.add("");
    auto h = juce::StringArray::fromTokens(parts[0], ",", "");
    if (h.size() >= 5) { g.on = h[0].getIntValue() != 0; g.bars = juce::jlimit(1, 2, h[1].getIntValue()); g.pick = juce::jlimit(0, 6, h[2].getIntValue()); g.swing = juce::jlimit(0, 60, h[3].getIntValue()); g.colour = h[4].getIntValue() != 0; }
    for (auto& d : juce::StringArray::fromTokens(parts[1], ".", "")) if (d.isNotEmpty()) g.divs.push_back(d.getIntValue());
    for (auto ch : parts[2]) if (ch >= '0' && ch <= '3') g.steps.push_back((uint8_t) (ch - '0'));
    if (parts[3].isNotEmpty() || !g.steps.empty()) {
        auto st = splitKeep(parts[3], ':');
        for (auto& q : st) { std::vector<int> r; for (auto& x : juce::StringArray::fromTokens(q, ".", "")) if (x.isNotEmpty()) r.push_back(x.getIntValue()); g.shape.push_back(r); }
    }
    g.shape.resize(g.steps.size());
    std::string nm; for (int i = 0; i + 1 < parts[4].length(); i += 2) nm.push_back((char) parts[4].substring(i, i + 2).getHexValue32());
    g.name = nm;
    if ((int) g.steps.size() != bt::gridSteps(g)) g.on = false;   // damaged: the preset plays
    return g;
}

namespace state {
using namespace bt;

inline juce::String str(const std::string& s) { return juce::String::fromUTF8(s.c_str()); }
inline std::string std8(const juce::String& s) { return s.toStdString(); }

template <typename T, typename F> juce::String joinNums(const std::vector<T>& v, F f) {
    juce::String out; out.preallocateBytes(v.size() * 6);
    for (size_t i = 0; i < v.size(); ++i) { if (i) out << ","; out << f(v[i]); }
    return out;
}
inline std::vector<double> splitNums(const juce::String& s) {
    std::vector<double> v;
    for (auto& t : juce::StringArray::fromTokens(s, ",", "")) if (t.isNotEmpty()) v.push_back(t.getDoubleValue());
    return v;
}

inline std::unique_ptr<juce::XmlElement> mapToXml(const ArtMap& m) {
    auto x = std::make_unique<juce::XmlElement>("BatutaMap");
    x->setAttribute("id", str(m.id)); x->setAttribute("company", str(m.company)); x->setAttribute("library", str(m.library));
    x->setAttribute("instrument", str(m.instrument)); x->setAttribute("by", (int) m.by); x->setAttribute("cc", m.cc); x->setAttribute("note", str(m.note));
    auto list = [] (const std::array<int, (size_t) Art::Count>& a) { juce::String v; for (size_t i = 0; i < a.size(); ++i) v << (i ? "," : "") << a[i]; return v; };
    x->setAttribute("values", list(m.value)); x->setAttribute("vels", list(m.vel)); x->setAttribute("values2", list(m.value2)); x->setAttribute("vels2", list(m.vel2));
    x->setAttribute("early", list(m.earlyMs)); x->setAttribute("firstEarly", m.firstEarlyMs); x->setAttribute("overlap", m.overlapMs);
    x->setAttribute("legatoVel", m.legatoVelFromSketch); x->setAttribute("shortsVel", m.shortsByVelocity); x->setAttribute("checked", str(m.checked));
    juce::String z; for (auto& zz : m.legatoZones) z << zz.upTo << ":" << zz.earlyMs << ":" << str(zz.name) << ";";
    x->setAttribute("zones", z);
    x->setAttribute("trackMs", m.trackMs); x->setAttribute("ccLow", m.ccLow); x->setAttribute("ccHigh", m.ccHigh); x->setAttribute("trim", m.trim);
    x->setAttribute("speedCC", m.speedCC); x->setAttribute("speedSlow", m.speedSlow); x->setAttribute("speedFast", m.speedFast);
    x->setAttribute("legatoCC", m.legatoCC); x->setAttribute("legatoOff", m.legatoOff); x->setAttribute("legatoOn", m.legatoOn);
    x->setAttribute("divisiCC", m.divisiCC); x->setAttribute("divisiOff", m.divisiOff); x->setAttribute("divisiOn", m.divisiOn); x->setAttribute("divisiMode", m.divisiMode);
    x->setAttribute("phrase", m.phrase); x->setAttribute("chordLow", m.chordLow); x->setAttribute("chordHigh", m.chordHigh); x->setAttribute("patternLow", m.patternLow); x->setAttribute("patternHigh", m.patternHigh);
    return x;
}
inline ArtMap mapFromXml(const juce::XmlElement& x) {
    ArtMap m;
    m.id = std8(x.getStringAttribute("id")); m.company = std8(x.getStringAttribute("company")); m.library = std8(x.getStringAttribute("library"));
    m.instrument = std8(x.getStringAttribute("instrument")); m.by = (SwitchBy) juce::jlimit(0, 5, x.getIntAttribute("by", 0)); m.cc = x.getIntAttribute("cc", 32);
    m.note = std8(x.getStringAttribute("note"));
    auto read = [&] (const char* name, std::array<int, (size_t) Art::Count>& a) { auto v = splitNums(x.getStringAttribute(name)); for (size_t i = 0; i < a.size() && i < v.size(); ++i) a[i] = (int) v[i]; };
    read("values", m.value); read("vels", m.vel); read("values2", m.value2); read("vels2", m.vel2); read("early", m.earlyMs);
    m.phrase = x.getBoolAttribute("phrase"); m.chordLow = x.getIntAttribute("chordLow", 36); m.chordHigh = x.getIntAttribute("chordHigh", 56); m.patternLow = x.getIntAttribute("patternLow", -1); m.patternHigh = x.getIntAttribute("patternHigh", -1);
    m.trackMs = x.getIntAttribute("trackMs", 0); m.ccLow = x.getIntAttribute("ccLow", 0); m.ccHigh = x.getIntAttribute("ccHigh", 127); m.trim = (float) x.getDoubleAttribute("trim", 0);
    m.firstEarlyMs = x.getIntAttribute("firstEarly", -1); m.overlapMs = x.getIntAttribute("overlap", 40);
    m.legatoVelFromSketch = x.getBoolAttribute("legatoVel", true); m.shortsByVelocity = x.getBoolAttribute("shortsVel", true); m.checked = std8(x.getStringAttribute("checked"));
    for (auto& t : juce::StringArray::fromTokens(x.getStringAttribute("zones"), ";", "")) { auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() >= 2) m.legatoZones.push_back({f[0].getIntValue(), f[1].getIntValue(), std8(f.size() > 2 ? f[2] : juce::String())}); }
    auto cc = [&] (const char* n, int def) { return juce::jlimit(-1, 127, x.getIntAttribute(n, def)); };
    m.speedCC = cc("speedCC", -1); m.speedSlow = cc("speedSlow", 0); m.speedFast = cc("speedFast", 127);
    m.legatoCC = cc("legatoCC", -1); m.legatoOff = cc("legatoOff", 0); m.legatoOn = cc("legatoOn", 127);
    m.divisiCC = cc("divisiCC", -1); m.divisiOff = cc("divisiOff", 0); m.divisiOn = cc("divisiOn", 127); m.divisiMode = juce::jlimit(0, 2, x.getIntAttribute("divisiMode", 0));
    m.builtIn = false; m.mine = true;
    return m;
}

// 1.4.6: the outputs on their own (a project's, or an output template's)
inline void outputsToXml(const Doc& d, juce::XmlElement& o) {
    o.setAttribute("main", kParts);   // 1.69.4: 26 instrument outputs (24 before); 1.69.5: 27; 1.82: 52
    for (int oi = 0; oi < outputCount(d); ++oi) {   // the 24, then (1.4) the versions and the percussion
        const Output& out = outputAt(d, oi);
        auto* e = o.createNewChildElement("Output");
        if (oi >= kParts) { e->setAttribute("version", out.version); e->setAttribute("perc", out.perc); }
        if (out.linkedEver) e->setAttribute("linkedEver", true);
        if (out.retired) e->setAttribute("retired", true);   // 1.69.4
        if (out.mix > 0) e->setAttribute("mix", out.mix);
        if (out.rangeSet()) { e->setAttribute("octShift", out.octShift); e->setAttribute("lowNote", out.lowNote); e->setAttribute("highNote", out.highNote); }   // 1.15
        e->setAttribute("track", str(out.track)); e->setAttribute("part", out.part); e->setAttribute("map", str(out.mapId)); e->setAttribute("mute", out.mute); e->setAttribute("solo", out.solo);
        e->setAttribute("drums", juce::String(out.drumNotes[0]) + "," + juce::String(out.drumNotes[1]) + "," + juce::String(out.drumNotes[2]));
        e->setAttribute("maxVel", out.maxVel);
        e->setAttribute("timingSet", out.timingSet); e->setAttribute("timingMs", out.timingMs);
        e->setAttribute("calSet", out.calSet); e->setAttribute("ccLow", out.ccLow); e->setAttribute("ccHigh", out.ccHigh); e->setAttribute("trim", out.trim);
    }
}
inline void outputsFromXml(const juce::XmlElement& o, Doc& d) {
        int i = 0;
        d.extra.clear();   // 1.4: a project keeps the outputs it had (an older one: the 24)
        // 1.69.4: how many instrument outputs it was written with: 24 before the bass winds joined the orchestra (then
        // they were percussion-section outputs among the extra ones). The extra outputs move up by two; each bass wind's
        // settings go to its new output (25, 26), and its old place stays, unused, so every other output keeps its place
        const int main = juce::jlimit(1, kParts, o.getIntAttribute("main", 24));
        d.outRemap.clear();
        if (main < kParts) {
            Doc fresh; setDefaultOutputs(fresh);
            for (int q = main; q < kParts; ++q) d.outputs[(size_t) q] = fresh.outputs[(size_t) q];
        }
        for (auto* e : o.getChildIterator()) {
            if (i >= main + kMaxExtra) break;
            if (i >= main) d.extra.push_back(Output());
            auto& out = i < main ? d.outputs[(size_t) i] : d.extra.back();
            ++i;
            out.version = juce::jlimit(0, kVersions - 1, e->getIntAttribute("version", 0));
            out.perc = juce::jlimit(-1, (int) percCatalog().size() - 1, e->getIntAttribute("perc", -1));
            out.linkedEver = e->getBoolAttribute("linkedEver");
            out.retired = e->getBoolAttribute("retired");   // 1.69.4
            out.mix = juce::jlimit(0, kMixOuts - 1, e->getIntAttribute("mix", 0));
            out.octShift = juce::jlimit(-2, 2, e->getIntAttribute("octShift", 0)); out.lowNote = juce::jlimit(-1, 127, e->getIntAttribute("lowNote", -1)); out.highNote = juce::jlimit(-1, 127, e->getIntAttribute("highNote", -1));
            out.track = std8(e->getStringAttribute("track")); out.part = juce::jlimit(0, kParts - 1, e->getIntAttribute("part")); out.mapId = std8(e->getStringAttribute("map"));
            if (out.mapId.rfind("gm-", 0) == 0 && out.part != bt::Bd && out.part != bt::Sn && out.part != bt::Cy) out.mapId.clear();   // 1.86.2: a drum's map on a pitched instrument (learned by mistake): its notes as written
            out.mute = e->getBoolAttribute("mute"); out.solo = e->getBoolAttribute("solo");
            { auto dn = splitNums(e->getStringAttribute("drums", "-1,-1,-1")); for (size_t k = 0; k < 3 && k < dn.size(); ++k) out.drumNotes[k] = (int) dn[k]; }
            out.maxVel = juce::jlimit(0, 127, e->getIntAttribute("maxVel", 0));
            out.timingSet = e->getBoolAttribute("timingSet"); out.timingMs = juce::jlimit(-300, 150, e->getIntAttribute("timingMs", 0));
            out.calSet = e->getBoolAttribute("calSet"); out.ccLow = juce::jlimit(0, 127, e->getIntAttribute("ccLow", 0)); out.ccHigh = juce::jlimit(0, 127, e->getIntAttribute("ccHigh", 127)); out.trim = (float) e->getDoubleAttribute("trim", 0);
        }
        if (main < kParts) {   // 1.69.4: the old numbers, and the bass winds' settings on their own outputs now
            d.outRemap.resize((size_t) (main + kMaxExtra + kDupTracks), -1);
            for (int q = 0; q < main; ++q) d.outRemap[(size_t) q] = q;
            for (size_t x = 0; x < d.extra.size(); ++x) d.outRemap[(size_t) main + x] = kParts + (int) x;
            for (int c = 0; c < kDupTracks; ++c) d.outRemap[(size_t) (main + kMaxExtra + c)] = kParts + kMaxExtra + c;
            for (size_t x = 0; x < d.extra.size(); ++x) {
                auto& w = d.extra[x];
                if (w.perc < 0 || !percIsWind(w.perc) || w.retired) continue;   // (1.69.5: one already moved in 1.69.4 stays where it is)
                const int np = std::string(percCatalog()[(size_t) w.perc].id) == "bassclarinet" ? BCl : Cbn;
                auto& to = d.outputs[(size_t) np];   // output np is the part np (they are numbered alike)
                Output keep = w; keep.part = np; keep.perc = -1; keep.version = 0;
                if (keep.mapId.empty()) keep.mapId = to.mapId;
                to = keep;
                d.outRemap[(size_t) main + x] = np;   // what was loaded on it (inside Batuta) goes with it
                w.track = std::string(percCatalog()[(size_t) w.perc].name) + " (moved)"; w.mute = true; w.retired = true;
            }
        }
    }
inline std::unique_ptr<juce::XmlElement> docToXml(const Doc& d) {
    auto x = std::make_unique<juce::XmlElement>("Batuta");
    x->setAttribute("version", 6);   // 3: the keyboard split at C4 (1.1); 4: no sforzandos or fp unless you turn them on (1.2); 5: 26 instruments (1.69.4); 6: 27, the piccolo (1.69.5)
    // ---- song
    auto* s = x->createNewChildElement("Song");
    s->setAttribute("title", str(d.song.title)); s->setAttribute("keepTimeline", d.song.keepTimeline); s->setAttribute("bpm", d.song.bpm); s->setAttribute("num", d.song.num); s->setAttribute("den", d.song.den); if (!d.song.tuneChords) s->setAttribute("tuneChords", 0);
    s->setAttribute("bars", d.song.bars); s->setAttribute("nextId", d.song.nextId); s->setAttribute("fromMarkers", d.song.fromMarkers);
    s->setAttribute("recInto", d.song.recInto); s->setAttribute("recReplace", d.song.recReplace); s->setAttribute("splitAt", d.song.splitAt);
    s->setAttribute("transposed", d.transposed);
    s->setAttribute("free", juce::String(d.freeKind[0]) + "," + juce::String(d.freeKind[1]));
    for (auto& h : d.song.hits) { auto* e = s->createNewChildElement("Hit"); e->setAttribute("sec", h.sec); if (!h.name.empty()) e->setAttribute("name", juce::String::fromUTF8(h.name.c_str())); if (!h.accent) e->setAttribute("accent", 0); }   // 1.79
    for (auto& sd : d.plan.sends) {   // 1.82 Send to
        auto* e = s->createNewChildElement("Send");
        e->setAttribute("fromPart", sd.fromPart); e->setAttribute("fromLine", sd.fromLine); e->setAttribute("to", sd.to); e->setAttribute("kind", sd.kind);
        e->setAttribute("t0", sd.t0); e->setAttribute("t1", sd.t1); e->setAttribute("follows", sd.follows); e->setAttribute("move", sd.move); e->setAttribute("all", sd.all); if (sd.mode != 0) { e->setAttribute("mode", sd.mode); e->setAttribute("bar0", sd.bar0); e->setAttribute("bar1", sd.bar1); }
        juce::String pk; for (auto& [a, q] : sd.picked) pk << juce::String(a, 4) << ":" << q << ";"; e->setAttribute("picked", pk);
        juce::String ns; for (auto& n : sd.notes) ns << juce::String(n.start, 4) << ":" << juce::String(n.len, 4) << ":" << n.pitch << ":" << n.vel << ";"; e->setAttribute("notes", ns);
    }
    for (auto& m : d.song.meter) { auto* e = s->createNewChildElement("Meter"); e->setAttribute("bar", m.bar); e->setAttribute("num", m.num); e->setAttribute("den", m.den); }
    for (auto& f : d.song.fx) { auto* e = s->createNewChildElement("Fx"); e->setAttribute("beat", f.beat); e->setAttribute("kind", f.kind); e->setAttribute("vel", f.vel); e->setAttribute("len", f.len); juce::String k; for (int q : f.keys) k << (k.isEmpty() ? "" : ",") << q; e->setAttribute("keys", k); juce::String o; for (int q : f.off) o << (o.isEmpty() ? "" : ",") << q; if (o.isNotEmpty()) e->setAttribute("off", o); }   // 1.69.1
    for (auto& t : d.song.tempo) { auto* e = s->createNewChildElement("Tempo"); e->setAttribute("beat", t.beat); e->setAttribute("bpm", t.bpm); e->setAttribute("ramp", t.ramp); }
    for (auto& l : d.song.lines) {
        auto* e = s->createNewChildElement("Line");
        e->setAttribute("name", str(l.name)); e->setAttribute("role", (int) l.role); e->setAttribute("on", l.on); e->setAttribute("player", l.player); if (!l.pattern.empty()) e->setAttribute("pattern", str(l.pattern));
        juce::String notes; notes.preallocateBytes(l.notes.size() * 24);
        for (auto& n : l.notes) notes << juce::String(n.start, 4) << ":" << juce::String(n.len, 4) << ":" << n.pitch << ":" << n.vel << ":" << n.id << ";";
        e->setAttribute("notes", notes);
        if (!l.wheel.empty()) {
            juce::String w; for (auto& [b, x] : l.wheel) w << juce::String(b, 4) << ":" << juce::String(x, 3) << ";";
            juce::String sp; for (auto& [a, z] : l.wheelSpans) sp << juce::String(a, 4) << ":" << juce::String(z, 4) << ";";
            e->setAttribute("wheel", w); e->setAttribute("wheelSpans", sp);
        }
    }
    auto keySpan = [] (juce::XmlElement* e, const KeySpan& k) { e->setAttribute("start", k.startBar); e->setAttribute("end", k.endBar); e->setAttribute("tonic", k.tonic); e->setAttribute("mode", k.mode); e->setAttribute("sure", k.sure); };
    for (auto& k : d.song.keyEdits) keySpan(s->createNewChildElement("KeyEdit"), k);
    if (d.song.fromMarkers) {
        for (auto& k : d.song.keys) keySpan(s->createNewChildElement("Key"), k);
        for (auto& c : d.song.chords) {
            auto* e = s->createNewChildElement("Chord");
            e->setAttribute("start", c.start); e->setAttribute("end", c.end); e->setAttribute("bar", c.bar);
            e->setAttribute("root", c.chord.root); e->setAttribute("type", c.chord.type); e->setAttribute("bass", c.chord.bass);
        }
    }
    for (auto& [t, c] : d.song.chordEdits) { auto* e = s->createNewChildElement("ChordEdit"); e->setAttribute("at", (int) t); e->setAttribute("root", c.root); e->setAttribute("type", c.type); e->setAttribute("bass", c.bass); auto en = d.song.chordEnds.find(t); if (en != d.song.chordEnds.end()) e->setAttribute("end", en->second); }   // 1.72: its length, when you set it
    // ---- plan
    auto* p = x->createNewChildElement("Plan");
    p->setAttribute("builtIns", (int) builtInIdeas().size());
    p->setAttribute("colour", (int) d.plan.colour);
    juce::String on; for (int i = 0; i < kParts; ++i) on << (d.plan.partOn[(size_t) i] ? "1" : "0");
    p->setAttribute("partOn", on); p->setAttribute("ensemble", d.plan.ensemble);
    {   // 1.1
        juce::String ph, dv; for (int i = 0; i < kParts; ++i) { ph << (d.plan.byPhrase[(size_t) i] ? "1" : "0"); dv << d.plan.divisi[(size_t) i]; }
        p->setAttribute("byPhrase", ph); p->setAttribute("divisi", dv); p->setAttribute("ending", d.plan.ending);
        p->setAttribute("cmBusy", d.plan.cmBusy); p->setAttribute("cmContrary", d.plan.cmContrary); p->setAttribute("cmGaps", d.plan.cmGaps);
        juce::String off; for (auto& [k, v] : d.plan.packsOn) if (!v) off << str(k) << "|";
        p->setAttribute("packsOff", off);
    }
    auto writeSection = [&] (const Section& sec, const char* tag) {
        auto* e = p->createNewChildElement(tag);
        e->setAttribute("name", str(sec.name)); e->setAttribute("start", sec.startBar); e->setAttribute("end", sec.endBar); e->setAttribute("idea", sec.idea); if (sec.lead >= 0) e->setAttribute("lead", sec.lead); if (sec.perc >= 0) e->setAttribute("perc", sec.perc); e->setAttribute("build", sec.build); if (sec.silent) e->setAttribute("silent", true);
        if (sec.tuneOff) e->setAttribute("tuneOff", 1); if (sec.rhythmOff) e->setAttribute("rhythmOff", 1);   // 1.61
        if (sec.speed != 0) e->setAttribute("speed", sec.speed); if (sec.percSpeed != 0) e->setAttribute("percSpeed", sec.percSpeed);   // 1.72: half or double time
        if (sec.ownSettings()) {   // 1.19: the section's own colour, ensemble and knobs
            e->setAttribute("colourSec", sec.colourSec); e->setAttribute("ensembleSec", sec.ensembleSec);
            juce::String po; for (int q = 0; q < kParts; ++q) if (sec.partOnSec[(size_t) q]) po << q << ","; e->setAttribute("partOnSec", po);
            e->setAttribute("energySec", sec.energySec); e->setAttribute("densitySec", sec.densitySec); e->setAttribute("regSec", sec.regSec); e->setAttribute("swingSec", sec.swingSec);
        }
        if (sec.flourish >= 0) { e->setAttribute("flourish", sec.flourish); e->setAttribute("flBy", sec.flourishBy); e->setAttribute("flWhere", sec.flourishWhere); juce::String fp; for (int q : sec.flourishParts) fp << q << ","; e->setAttribute("flParts", fp); }
        if (!sec.clashFix.empty()) { juce::String fx; for (auto& [pp, v] : sec.clashFix) { auto it = sec.clashTo.find(pp); fx << pp << ":" << v << ":" << (it == sec.clashTo.end() ? -1 : it->second) << ";"; } e->setAttribute("fixes", fx); }
        e->setAttribute("transIn", sec.transIn); e->setAttribute("transBars", sec.transBars);
        if (!sec.orch.empty()) {   // 1.76 Orchestrate: per voice "part.part/pattern;"
            juce::String o; for (auto& c : sec.orch) { for (size_t i = 0; i < c.players.size(); ++i) o << (i ? "." : "") << c.players[i]; o << "/" << c.pattern; if (!c.grid.steps.empty()) o << "/" << gridToText(c.grid); o << ";"; }
            e->setAttribute("orch", o);
        }
        if (!sec.ownName.empty()) { e->setAttribute("own", juce::String::fromUTF8(sec.ownName.c_str())); e->setAttribute("ownAround", sec.ownAround ? 1 : 0); }   // 1.75.1
        if (sec.runScale != 0) e->setAttribute("runScale", sec.runScale); if (sec.runBeats != 1) e->setAttribute("runBeats", sec.runBeats);   // 1.73
        if (!sec.lineDyn.empty()) { juce::String ld; for (auto& [li, m] : sec.lineDyn) ld << li << ":" << (int) m << ";"; e->setAttribute("lineDyn", ld); }
        juce::String cells;
        for (auto& c : sec.cells) cells << (int) c.role << ":" << (int) c.figure << ":" << (int) c.art << ":" << c.octave << ":" << c.level << ":" << c.players << ":" << c.dbl << ":" << c.wheelLo << ":" << c.wheelHi << ":" << (int) c.rate << ":" << c.also << ":" << c.group << ";";
        e->setAttribute("cells", cells);
        if (sec.groupOff != 0) e->setAttribute("groupOff", sec.groupOff);   // 1.82.5
        for (int b = 0; b < 4; ++b) if (sec.busDb[(size_t) b] != 0) e->setAttribute("bus" + juce::String(b), (double) sec.busDb[(size_t) b]);   // 1.83: the Mixer's section faders
        if (sec.percKept) { e->setAttribute("percKept", true); e->setAttribute("percPicked", joinNums(sec.percPicked, [] (int v) { return juce::String(v); })); }   // 1.4.9
        if (!sec.mix.empty()) {   // 1.9.4: the section's own balance: idea|g0,g1,g2,g3|shorts|part=db,part=db;...
            juce::String mx;
            for (auto& [idea, t] : sec.mix) {
                mx << idea << "|" << t.groupDb[0] << "," << t.groupDb[1] << "," << t.groupDb[2] << "," << t.groupDb[3] << "|" << t.shortsDb << "|";
                for (auto& [pp, db] : t.trackDb) mx << pp << "=" << db << ",";
                mx << ";";
            }
            e->setAttribute("mix", mx);
        }
        if (!sec.percCells.empty()) {   // 1.4.7
            juce::String pc; for (auto& [k, c] : sec.percCells) pc << k << ":" << c.mode << ":" << (int) c.figure << ":" << (int) c.rate << ":" << c.level << ":" << c.octave << ":" << (int) c.role << ";";
            e->setAttribute("percCells", pc);
        }
        {   // numbered variations: what plays, what you tried, locks
            juce::String vs;
            for (int q = 0; q < kParts; ++q) {
                if (sec.var[(size_t) q] <= 0 && sec.varTried[(size_t) q].empty() && !sec.varLock[(size_t) q]) continue;
                vs << q << ":" << sec.var[(size_t) q] << ":" << (sec.varLock[(size_t) q] ? 1 : 0) << ":";
                for (size_t i = 0; i < sec.varTried[(size_t) q].size(); ++i) vs << (i ? "," : "") << sec.varTried[(size_t) q][i];
                vs << ";";
            }
            if (vs.isNotEmpty()) e->setAttribute("vars", vs);
        }
        for (int q = 0; q < kParts; ++q) if (!sec.pattern[(size_t) q].empty()) {
            auto* pe = e->createNewChildElement("Pattern");
            pe->setAttribute("part", q); pe->setAttribute("base", sec.patternBase[(size_t) q]);
            juce::String st; for (auto& x : sec.pattern[(size_t) q]) st << juce::String(x.at, 4) << ":" << juce::String(x.len, 4) << ":" << x.tone << ":" << x.shift << ":" << x.vel << ";";
            pe->setAttribute("steps", st);
        }
    };
    for (auto& sec : d.plan.sections) writeSection(sec, "Section");
    writeSection(d.plan.live, "Live");
    { juce::String pn; bool any = false; for (int q = 0; q < kParts; ++q) { pn << (q ? "," : "") << d.plan.pan[(size_t) q]; any |= d.plan.pan[(size_t) q] >= 0; } if (any) p->setAttribute("pan", pn); }   // 1.23
    if (d.plan.masterDb != 0) p->setAttribute("masterDb", (double) d.plan.masterDb);   // 1.25
    p->setAttribute("liveFrom", d.plan.liveFrom); { juce::String j; for (int q = 0; q < kParts; ++q) if (d.plan.joinLive[(size_t) q]) j << (j.isEmpty() ? "" : ",") << q; p->setAttribute("joinLive", j); }   // 1.17
    p->setAttribute("liveFollow", d.plan.liveFollow); p->setAttribute("liveFollowsSong", d.plan.liveFollowsSong); p->setAttribute("switchKeys", d.plan.switchKeys); p->setAttribute("fxKeys", d.plan.fxKeys); p->setAttribute("varyEvery", d.plan.varyEvery);
    p->setAttribute("humanize", d.plan.humanize); p->setAttribute("timingMs", d.plan.timingMs); p->setAttribute("autoBalance", d.plan.autoBalance);
    p->setAttribute("oneFingerKind", d.plan.oneFingerKind); p->setAttribute("blackKeys", d.plan.blackKeys);   // 1.69.2
    p->setAttribute("liveWheel", d.plan.liveWheel); p->setAttribute("liveWheelCC", d.plan.liveWheelCC); p->setAttribute("liveTarget", d.plan.liveTarget); p->setAttribute("liveInstrument", d.plan.liveInstrument); p->setAttribute("liveVersion", d.plan.liveVersion); p->setAttribute("liveTiming", d.plan.liveTiming); p->setAttribute("liveLatch", d.plan.liveLatch); p->setAttribute("oneFinger", d.plan.oneFinger); p->setAttribute("whiteKeys", d.plan.whiteKeys); p->setAttribute("earlyLegato", d.plan.earlyLegato); p->setAttribute("splitLive", d.plan.splitLive); p->setAttribute("bassOct", d.plan.bassOct); p->setAttribute("melOct", d.plan.melOct); p->setAttribute("liveBuild", d.plan.liveBuild); p->setAttribute("pedalUse", d.plan.pedalUse); p->setAttribute("crashHit", d.plan.crashHit); p->setAttribute("countIn", d.plan.countIn); p->setAttribute("recEarlyMs", d.plan.recEarlyMs); p->setAttribute("recEarlyV", 2); p->setAttribute("recAutoAlign", d.plan.recAutoAlign); p->setAttribute("batutaPerc", d.plan.batutaPerc); p->setAttribute("click", d.plan.click);
    { juce::String du; for (int c = 0; c < kDupTracks; ++c) du << d.dupOf[(size_t) c] << (c + 1 < kDupTracks ? "," : ""); p->setAttribute("dups", du); } p->setAttribute("recDyn", (int) d.plan.recDyn); p->setAttribute("openEnd", d.plan.openEnd); p->setAttribute("phrases", d.plan.phrases); if (!d.plan.carryWheel) p->setAttribute("carryWheel", false); if (d.plan.magicRec) p->setAttribute("magicRec", true);
    if (d.plan.orchVoices > 0) {   // 1.76 Orchestrate: your voices
        p->setAttribute("orchVoices", d.plan.orchVoices);
        juce::String vo; for (auto& [id, v] : d.plan.voiceOf) vo << id << ":" << v << ",";
        p->setAttribute("voiceOf", vo);
        if (!d.plan.voiceAlso.empty()) { juce::String va; for (auto& [id, v] : d.plan.voiceAlso) va << id << ":" << v << ","; p->setAttribute("voiceAlso", va); }   // 1.83.5
        juce::String vr; for (int r : d.plan.voiceRole) vr << r << ",";
        p->setAttribute("voiceRole", vr);
    } p->setAttribute("fills", d.plan.fills); p->setAttribute("ritExport", d.plan.ritExport); p->setAttribute("yourRhythm", d.plan.yourRhythm); p->setAttribute("restWhereIRest", d.plan.restWhereIRest); p->setAttribute("exportSwitches", d.plan.exportSwitches);
    { juce::String fv; for (int v : d.plan.favVars) fv << v << ","; p->setAttribute("favVars", fv); }
    {
        auto* sh = p->createNewChildElement("Shapes");
        sh->setAttribute("mode", d.plan.shapes.mode); sh->setAttribute("depth", d.plan.shapes.depth); sh->setAttribute("cc11", d.plan.shapes.cc11);
        juce::String al; for (bool a : d.plan.shapes.allow) al << (a ? "1" : "0");
        sh->setAttribute("allow", al);
    }
    for (auto& ed : d.plan.edits) {
        auto* e = p->createNewChildElement("BarEdit");
        e->setAttribute("part", ed.part); e->setAttribute("bar", ed.bar); if (ed.second) e->setAttribute("second", 1); e->setAttribute("notesMine", ed.notes); if (ed.followsPart) e->setAttribute("followsPart", 1); e->setAttribute("shape", (int) ed.shape); e->setAttribute("shapesMine", ed.shapesMine);
        juce::String n; for (auto& x : ed.list) n << juce::String(x.start, 4) << ":" << juce::String(x.len, 4) << ":" << x.pitch << ":" << x.vel << ":" << (int) x.art << ";";
        e->setAttribute("notes", n);
        juce::String c; for (auto& [t, v] : ed.cc) c << juce::String(t, 4) << ":" << juce::String(v, 3) << ";";
        e->setAttribute("cc", c);
        if (!ed.vol.empty()) { juce::String vv; for (auto& [t, v] : ed.vol) vv << juce::String(t, 4) << ":" << juce::String(v, 3) << ";"; e->setAttribute("vol", vv); }   // 1.82
        if (ed.pedalMine) { juce::String pd; for (auto& [a, b] : ed.pedal) pd << juce::String(a, 4) << ":" << juce::String(b, 4) << ";"; e->setAttribute("pedal", pd); e->setAttribute("pedalMine", true); }   // 1.29
    }
    for (auto& u : d.plan.userShapes) { auto* e = p->createNewChildElement("UserShape"); e->setAttribute("part", u.part); e->setAttribute("start", u.start); e->setAttribute("end", u.end); e->setAttribute("kind", (int) u.kind); }
    for (auto& [b, i] : d.plan.barIdea) { auto* e = p->createNewChildElement("BarIdea"); e->setAttribute("bar", b); e->setAttribute("idea", i); }
    for (auto& [i, v] : d.plan.flourishDb) if (v != 0) { auto* e = p->createNewChildElement("FlourishMix"); e->setAttribute("flourish", i); e->setAttribute("db", v); }   // 1.2
    for (auto& [i, t] : d.plan.tweaks) { auto* e = p->createNewChildElement("Tweak"); e->setAttribute("idea", i); e->setAttribute("energy", t.energy); e->setAttribute("density", t.density); e->setAttribute("reg", t.reg); e->setAttribute("swing", t.swing);
        if (t.mixed()) {   // 1.2 Mixer
            e->setAttribute("mixG", juce::String(t.groupDb[0]) + "," + juce::String(t.groupDb[1]) + "," + juce::String(t.groupDb[2]) + "," + juce::String(t.groupDb[3]));
            juce::String tr; for (auto& [pp, v] : t.trackDb) if (v != 0) tr << pp << ":" << v << ";";
            e->setAttribute("mixT", tr); e->setAttribute("mixS", t.shortsDb);
        } }
    for (auto& idea : d.plan.mine) {
        auto* e = p->createNewChildElement("MyIdea");
        e->setAttribute("name", str(idea.name)); e->setAttribute("says", str(idea.says)); e->setAttribute("energy", idea.energy); e->setAttribute("density", idea.density);
        e->setAttribute("reg", idea.reg); e->setAttribute("swing", idea.swing); e->setAttribute("pack", str(idea.pack));
        for (auto& l : idea.layers) {
            auto* le = e->createNewChildElement("Layer");
            le->setAttribute("name", str(l.name)); le->setAttribute("says", str(l.says)); le->setAttribute("role", (int) l.role); le->setAttribute("figure", (int) l.figure);
            le->setAttribute("rate", (int) l.rate); le->setAttribute("level", l.level); le->setAttribute("octave", l.octave); le->setAttribute("art", (int) l.art);
            le->setAttribute("parts", joinNums(l.parts, [] (int v) { return juce::String(v); }));
            if (l.asPlayed) le->setAttribute("asPlayed", true);
            if (l.dblOct != 0) le->setAttribute("dblOct", l.dblOct);
            if (l.moveShape != 0) le->setAttribute("shape", l.moveShape);   // 1.69.1
            if (!l.perc.empty()) le->setAttribute("perc", joinNums(l.perc, [] (int v) { return juce::String(v); }));   // 1.4.7
            if (!l.pattern.empty()) { le->setAttribute("pattern", patternToText(l.pattern)); le->setAttribute("patBase", l.patBase); le->setAttribute("patBars", l.patBars); }   // 1.81
        }
    }
    // ---- outputs
    { auto* ox = x->createNewChildElement("Outputs"); outputsToXml(d, *ox); ox->setAttribute("catalog", (int) percCatalog().size()); }   // 1.4.7: how many instruments it knew
    // ---- expression
    auto* ex = x->createNewChildElement("Expression");
    ex->setAttribute("on", d.expr.on); ex->setAttribute("cc", d.expr.ccMode); ex->setAttribute("ppb", d.expr.pointsPerBeat);
    ex->setAttribute("offset", d.expr.offset); ex->setAttribute("intensity", d.expr.intensity);
    for (auto& a : d.expr.adjusts) {   // 1.9.5: the knobs on a stretch
        auto* e = ex->createNewChildElement("Adjust");
        e->setAttribute("from", a.from); e->setAttribute("to", a.to); e->setAttribute("curve", a.curve); e->setAttribute("part", a.part);
        e->setAttribute("offset", a.offset); e->setAttribute("intensity", a.intensity); e->setAttribute("depth", a.depth);
    }
    ex->setAttribute("master", joinNums(d.expr.master, [] (float v) { return juce::String(v, 3); }));
    if (!d.expr.melody.empty()) ex->setAttribute("melody", joinNums(d.expr.melody, [] (float v) { return juce::String(v, 3); }));
    ex->setAttribute("gap", d.expr.gap);
    if (!d.expr.flourish.empty()) ex->setAttribute("flourish", joinNums(d.expr.flourish, [] (float v) { return juce::String(v, 3); }));
    if (!d.expr.perc.empty()) ex->setAttribute("perc", joinNums(d.expr.perc, [] (float v) { return juce::String(v, 3); }));   // 1.9.6
    for (int i = 0; i < kParts; ++i) {
        auto& pe = d.expr.parts[(size_t) i];
        auto* e = ex->createNewChildElement("Part");
        e->setAttribute("follow", pe.follow); e->setAttribute("offset", pe.offset); e->setAttribute("smooth", pe.smooth); e->setAttribute("velocity", pe.velocity); e->setAttribute("floor", pe.floor); e->setAttribute("ceiling", pe.ceiling);
        if (!pe.own.empty()) e->setAttribute("own", joinNums(pe.own, [] (float v) { return juce::String(v, 3); }));
    }
    return x;
}

// 1.69.4: a fader of a bass wind (it was a percussion-section key, 1000 + its place) is its instrument's now
inline int windKey(int key) { const int k = key - kPercMixBase; if (k >= 0 && percIsWind(k)) return std::string(percCatalog()[(size_t) k].id) == "bassclarinet" ? BCl : Cbn; return key; }
inline bool docFromXml(const juce::XmlElement& x, Doc& d) {
    auto* s = x.getChildByName("Song");
    if (s == nullptr) return false;
    Song song;
    song.title = std8(s->getStringAttribute("title")); song.keepTimeline = s->getBoolAttribute("keepTimeline"); song.bpm = s->getDoubleAttribute("bpm", 120); song.num = s->getIntAttribute("num", 4); song.den = s->getIntAttribute("den", 4); song.tuneChords = s->getIntAttribute("tuneChords", 1) != 0;
    song.bars = s->getIntAttribute("bars", 8); song.nextId = s->getIntAttribute("nextId", 1); song.fromMarkers = s->getBoolAttribute("fromMarkers", false);
    song.recInto = s->getIntAttribute("recInto", -1); song.recReplace = s->getBoolAttribute("recReplace", true); song.splitAt = juce::jlimit(24, 96, s->getIntAttribute("splitAt", kMelodyFrom)); if (x.getIntAttribute("version", 1) < 3 && song.splitAt == 60) song.splitAt = kMelodyFrom;
    d.transposed = s->getIntAttribute("transposed", 0);
    { auto f = splitNums(s->getStringAttribute("free", "0,1")); for (size_t i = 0; i < 2 && i < f.size(); ++i) d.freeKind[i] = juce::jlimit(0, (int) freeChoices().size() - 1, (int) f[i]); }
    d.plan.sends.clear();   // 1.82
    for (auto* e : s->getChildIterator()) {
        if (e->hasTagName("Hit")) { Song::HitPoint h; h.sec = std::max(0.0, e->getDoubleAttribute("sec")); h.name = e->getStringAttribute("name").toStdString(); h.accent = e->getIntAttribute("accent", 1) != 0; song.hits.push_back(h); }   // 1.79
        if (e->hasTagName("Send")) {   // 1.82
            Plan::Send sd; sd.fromPart = juce::jlimit(-1, kParts - 1, e->getIntAttribute("fromPart", -1)); sd.fromLine = e->getIntAttribute("fromLine", -1); sd.to = juce::jlimit(-1, kParts - 1, e->getIntAttribute("to", -1));
            sd.kind = juce::jlimit(0, 5, e->getIntAttribute("kind", 0)); sd.t0 = e->getDoubleAttribute("t0"); sd.t1 = e->getDoubleAttribute("t1"); sd.mode = juce::jlimit(0, 2, e->getIntAttribute("mode", 0)); sd.bar0 = e->getIntAttribute("bar0", -1); sd.bar1 = e->getIntAttribute("bar1", -1); sd.follows = e->getBoolAttribute("follows", true); sd.move = e->getBoolAttribute("move", false); sd.all = e->getBoolAttribute("all", sd.follows && sd.fromPart >= 0);   /* 1.84.2: a send from before follows all its source plays there (as you asked: like the cards) */
            for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("picked"), ";", "")) if (t.contains(":")) sd.picked.push_back({t.upToFirstOccurrenceOf(":", false, false).getDoubleValue(), t.fromFirstOccurrenceOf(":", false, false).getIntValue()});
            for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("notes"), ";", "")) { auto v = juce::StringArray::fromTokens(t, ":", ""); if (v.size() >= 4) { SNote n; n.start = v[0].getDoubleValue(); n.len = v[1].getDoubleValue(); n.pitch = juce::jlimit(0, 127, v[2].getIntValue()); n.vel = juce::jlimit(1, 127, v[3].getIntValue()); sd.notes.push_back(n); } }
            if (sd.to >= 0) d.plan.sends.push_back(sd);
        }
        if (e->hasTagName("Meter")) { orch::MeterChange m; m.bar = e->getIntAttribute("bar"); m.num = e->getIntAttribute("num", 4); m.den = e->getIntAttribute("den", 4); song.meter.push_back(m); }
        if (e->hasTagName("Fx")) { FxMark f; f.beat = std::max(0.0, e->getDoubleAttribute("beat")); f.kind = juce::jlimit(0, 11, e->getIntAttribute("kind")); f.vel = juce::jlimit(1, 127, e->getIntAttribute("vel", 100)); f.len = std::max(0.0, e->getDoubleAttribute("len")); for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("keys"), ",", "")) if (t.isNotEmpty()) f.keys.push_back(juce::jlimit(0, 127, t.getIntValue())); for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("off"), ",", "")) if (t.isNotEmpty()) f.off.push_back(juce::jlimit(0, kParts - 1, t.getIntValue())); song.fx.push_back(f); }   // 1.69.1
        if (e->hasTagName("Tempo")) { TempoPoint t; t.beat = std::max(0.0, e->getDoubleAttribute("beat")); t.bpm = juce::jlimit(10.0, 400.0, e->getDoubleAttribute("bpm", 120)); t.ramp = e->getBoolAttribute("ramp"); song.tempo.push_back(t); }
        else if (e->hasTagName("Line")) {
            Line l; l.name = std8(e->getStringAttribute("name")); l.role = (LineRole) juce::jlimit(0, (int) LineRole::Count - 1, e->getIntAttribute("role", 4)); l.on = e->getBoolAttribute("on", true); l.player = juce::jlimit(-1, kParts - 1, e->getIntAttribute("player", -1)); l.pattern = std8(e->getStringAttribute("pattern"));
            for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("notes"), ";", "")) {
                auto f = juce::StringArray::fromTokens(t, ":", "");
                if (f.size() < 4) continue;
                SNote n; n.start = f[0].getDoubleValue(); n.len = f[1].getDoubleValue(); n.pitch = f[2].getIntValue(); n.vel = f[3].getIntValue(); n.id = f.size() > 4 ? f[4].getIntValue() : song.nextId++;
                l.notes.push_back(n);
            }
            for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("wheel"), ";", "")) { auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() >= 2) l.wheel.push_back({f[0].getDoubleValue(), (float) f[1].getDoubleValue()}); }
            for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("wheelSpans"), ";", "")) { auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() >= 2) l.wheelSpans.push_back({f[0].getDoubleValue(), f[1].getDoubleValue()}); }
            song.lines.push_back(l);
        } else if (e->hasTagName("KeyEdit") || e->hasTagName("Key")) {
            KeySpan k; k.startBar = e->getIntAttribute("start"); k.endBar = e->getIntAttribute("end"); k.tonic = e->getIntAttribute("tonic"); k.mode = e->getIntAttribute("mode"); k.sure = (float) e->getDoubleAttribute("sure", 1); k.userSet = e->hasTagName("KeyEdit");
            (e->hasTagName("KeyEdit") ? song.keyEdits : song.keys).push_back(k);
        } else if (e->hasTagName("Chord")) {
            ChordSpan c; c.start = e->getDoubleAttribute("start"); c.end = e->getDoubleAttribute("end"); c.bar = e->getIntAttribute("bar");
            c.chord.root = e->getIntAttribute("root", -1); c.chord.type = e->getIntAttribute("type"); c.chord.bass = e->getIntAttribute("bass", -1);
            song.chords.push_back(c);
        } else if (e->hasTagName("ChordEdit")) {
            orch::Chord c; c.root = e->getIntAttribute("root", -1); c.type = e->getIntAttribute("type"); c.bass = e->getIntAttribute("bass", -1);
            song.chordEdits[(long) e->getIntAttribute("at")] = c;
            if (e->hasAttribute("end")) song.chordEnds[(long) e->getIntAttribute("at")] = e->getDoubleAttribute("end");   // 1.72
        }
    }
    analyse(song);
    d.song = song;
    if (auto* p = x.getChildByName("Plan")) {
        Plan plan;
        // your own ideas are numbered after the built-in ones: when a new version adds
        // built-in ideas, move the numbers of yours along so they still point at them
        const int oldBuiltIns = p->getIntAttribute("builtIns", 64), shiftMine = (int) builtInIdeas().size() - oldBuiltIns;
        auto fixIdea = [=] (int i) { return i >= oldBuiltIns ? i + shiftMine : i; };
        plan.colour = (Colour) juce::jlimit(0, (int) Colour::Count - 1, p->getIntAttribute("colour", 0));
        plan.live = d.plan.live;
        { const int lf = p->getIntAttribute("liveFollow", -2); plan.liveFollow = lf == -1 ? -2 : lf; }   // 1.2: the section at the cursor (LIVE was the default)
        // 1.5: these three were lost behind the comment above until now (they went back to their defaults on reopening)
        plan.masterDb = juce::jlimit(-120.0f, 6.0f, (float) p->getDoubleAttribute("masterDb", 0.0));   // 1.25
        plan.pan.fill(-1); { const auto pt = juce::StringArray::fromTokens(p->getStringAttribute("pan"), ",", ""); for (int q = 0; q < kParts && q < pt.size(); ++q) { const int v = pt[q].getIntValue(); plan.pan[(size_t) q] = pt[q].isEmpty() || v < 0 ? -1 : std::min(127, v); } }   // 1.23
        plan.liveFrom = p->getIntAttribute("liveFrom", -1); plan.joinLive.fill(false); for (auto& t : juce::StringArray::fromTokens(p->getStringAttribute("joinLive"), ",", "")) { const int q = t.getIntValue(); if (t.isNotEmpty() && q >= 0 && q < kParts) plan.joinLive[(size_t) q] = true; }   // 1.17
        plan.liveFollowsSong = p->getBoolAttribute("liveFollowsSong", true); plan.switchKeys = p->getIntAttribute("switchKeys", -1); plan.fxKeys = p->getIntAttribute("fxKeys", -1); plan.varyEvery = juce::jlimit(1, 16, p->getIntAttribute("varyEvery", 2));
        plan.humanize = (float) p->getDoubleAttribute("humanize", 0.35); plan.timingMs = juce::jlimit(-300, 150, p->getIntAttribute("timingMs", 0)); plan.autoBalance = p->getBoolAttribute("autoBalance", true);
        plan.oneFingerKind = juce::jlimit(0, 4, p->getIntAttribute("oneFingerKind", 0)); plan.blackKeys = juce::jlimit(0, 2, p->getIntAttribute("blackKeys", 1));   // 1.69.2
        plan.liveWheel = juce::jlimit(0, 2, p->getIntAttribute("liveWheel", 0)); plan.liveWheelCC = juce::jlimit(0, 2, p->getIntAttribute("liveWheelCC", 0)); plan.liveTarget = juce::jlimit(0, 4, p->getIntAttribute("liveTarget", 2)); if (x.getIntAttribute("version", 1) < 3 && plan.liveTarget == 0) plan.liveTarget = 2;   /* 1.1: the keyboard in two by default */ plan.liveInstrument = juce::jlimit(0, kParts - 1, p->getIntAttribute("liveInstrument", 0)); plan.liveVersion = juce::jlimit(0, 3, p->getIntAttribute("liveVersion", 0)); plan.liveTiming = juce::jlimit(0, 1, p->getIntAttribute("liveTiming", 0)); plan.liveLatch = p->getBoolAttribute("liveLatch", false); plan.oneFinger = p->getBoolAttribute("oneFinger", false); plan.whiteKeys = juce::jlimit(0, 2, p->getIntAttribute("whiteKeys", 0)); plan.earlyLegato = juce::jlimit(0.0, 0.5, p->getDoubleAttribute("earlyLegato", 0.5)); plan.splitLive = juce::jlimit(36, 96, p->getIntAttribute("splitLive", kMelodyFrom)); plan.bassOct = juce::jlimit(-2, 2, p->getIntAttribute("bassOct", 0)); plan.melOct = juce::jlimit(-2, 2, p->getIntAttribute("melOct", 0)); plan.liveBuild = (float) juce::jlimit(0.0, 1.0, p->getDoubleAttribute("liveBuild", 1.0)); plan.pedalUse = juce::jlimit(0, 2, p->getIntAttribute("pedalUse", 1)); plan.crashHit = juce::jlimit(0, 127, p->getIntAttribute("crashHit", 100)); plan.countIn = juce::jlimit(0, 8, p->getIntAttribute("countIn", 4)); plan.recEarlyMs = juce::jlimit(0, 1000, p->getIntAttribute("recEarlyMs", 0)); if (p->getIntAttribute("recEarlyV", 0) < 2) plan.recEarlyMs = 0;   /* 1.56: before, takes kept adding to it by themselves (an off-beat start read as late): back to none */ plan.recAutoAlign = p->getBoolAttribute("recAutoAlign", true); plan.batutaPerc = p->getBoolAttribute("batutaPerc", false); plan.click = p->getBoolAttribute("click", true);
        { const auto du = juce::StringArray::fromTokens(p->getStringAttribute("dups"), ",", ""); for (int c = 0; c < kDupTracks && c < du.size(); ++c) d.dupOf[(size_t) c] = juce::jlimit(-1, kParts - 1, du[c].getIntValue()); } plan.recDyn = (LineDyn) juce::jlimit(0, 2, p->getIntAttribute("recDyn", 2)); plan.openEnd = p->getBoolAttribute("openEnd", false); plan.phrases = p->getBoolAttribute("phrases", true); plan.carryWheel = p->getBoolAttribute("carryWheel", true); plan.magicRec = p->getBoolAttribute("magicRec", false);
        plan.orchVoices = juce::jlimit(0, 8, p->getIntAttribute("orchVoices", 0)); plan.voiceOf.clear(); plan.voiceRole.clear();   // 1.76
        for (auto& t : juce::StringArray::fromTokens(p->getStringAttribute("voiceOf"), ",", "")) if (t.contains(":")) plan.voiceOf[t.upToFirstOccurrenceOf(":", false, false).getIntValue()] = juce::jlimit(0, 7, t.fromFirstOccurrenceOf(":", false, false).getIntValue());
        plan.voiceAlso.clear();
        for (auto& t : juce::StringArray::fromTokens(p->getStringAttribute("voiceAlso"), ",", "")) if (t.contains(":")) plan.voiceAlso[t.upToFirstOccurrenceOf(":", false, false).getIntValue()] = juce::jlimit(0, 7, t.fromFirstOccurrenceOf(":", false, false).getIntValue());   // 1.83.5
        for (auto& t : juce::StringArray::fromTokens(p->getStringAttribute("voiceRole"), ",", "")) if (t.isNotEmpty()) plan.voiceRole.push_back(t.getIntValue()); plan.fills = p->getBoolAttribute("fills", true); plan.ritExport = p->getBoolAttribute("ritExport", true); plan.yourRhythm = p->getBoolAttribute("yourRhythm", true); plan.restWhereIRest = p->getBoolAttribute("restWhereIRest", false); plan.exportSwitches = p->getBoolAttribute("exportSwitches", true);
        for (double v : splitNums(p->getStringAttribute("favVars"))) plan.favVars.push_back((int) v);
        const auto on = p->getStringAttribute("partOn");
        for (int i = 0; i < kParts && i < on.length(); ++i) plan.partOn[(size_t) i] = on[i] == '1';
        plan.ensemble = juce::jlimit(-1, (int) ensembles().size() - 1, p->getIntAttribute("ensemble", 0));
        if (on.isNotEmpty() && on.length() < kParts && plan.ensemble >= 0) {   // 1.69.4: an older song: the bass winds in its ensemble as the new list has them
            const auto& ps = ensembles()[(size_t) plan.ensemble].parts;
            for (int i = on.length(); i < kParts; ++i) plan.partOn[(size_t) i] = !newPart182(i) && (ps.empty() || std::find(ps.begin(), ps.end(), i) != ps.end());
        }
        {   // 1.1
            const auto ph = p->getStringAttribute("byPhrase"), dv = p->getStringAttribute("divisi");
            for (int i = 0; i < kParts && i < ph.length(); ++i) plan.byPhrase[(size_t) i] = ph[i] == '1';
            for (int i = 0; i < kParts && i < dv.length(); ++i) plan.divisi[(size_t) i] = juce::jlimit(0, 3, (int) (dv[i] - '0'));
            plan.ending = juce::jlimit(0, (int) Ending::Count - 1, p->getIntAttribute("ending", 0));
            plan.cmBusy = (float) juce::jlimit(0.0, 1.0, p->getDoubleAttribute("cmBusy", 0.5)); plan.cmContrary = p->getBoolAttribute("cmContrary", true); plan.cmGaps = p->getBoolAttribute("cmGaps", true);
            for (auto& k : juce::StringArray::fromTokens(p->getStringAttribute("packsOff"), "|", "")) if (k.isNotEmpty()) plan.packsOn[std8(k)] = false;
        }
        for (auto* e : p->getChildIterator()) {
            if (e->hasTagName("Section") || e->hasTagName("Live")) {
                Section sec; sec.name = std8(e->getStringAttribute("name")); sec.startBar = e->getIntAttribute("start"); sec.endBar = e->getIntAttribute("end"); sec.idea = fixIdea(e->getIntAttribute("idea")); sec.lead = e->hasAttribute("lead") ? fixIdea(e->getIntAttribute("lead")) : -1; sec.perc = e->hasAttribute("perc") ? fixIdea(e->getIntAttribute("perc")) : -1; sec.build = juce::jlimit(0, 2, e->getIntAttribute("build", 0)); sec.silent = e->getBoolAttribute("silent", false);
                sec.flourish = juce::jlimit(-1, (int) builtInFlourishes().size() - 1, e->getIntAttribute("flourish", -1)); sec.flourishBy = juce::jlimit(0, 5, e->getIntAttribute("flBy", 0)); sec.flourishWhere = juce::jlimit(-1, 4, e->getIntAttribute("flWhere", -1));
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("flParts"), ",", "")) if (t.isNotEmpty()) { const int q = t.getIntValue(); if (q >= 0 && q < kParts) sec.flourishParts.push_back(q); }
                sec.colourSec = juce::jlimit(-1, (int) Colour::Count - 1, e->getIntAttribute("colourSec", -1)); sec.ensembleSec = juce::jlimit(-2, (int) ensembles().size() - 1, e->getIntAttribute("ensembleSec", -2));   // 1.19
                sec.partOnSec.fill(false); for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("partOnSec"), ",", "")) if (t.isNotEmpty()) { const int q = t.getIntValue(); if (q >= 0 && q < kParts) sec.partOnSec[(size_t) q] = true; }
                if (x.getIntAttribute("version", 1) < 5) { sec.partOnSec[(size_t) BCl] = true; sec.partOnSec[(size_t) Cbn] = true; }   // 1.69.4: an older song: they played wherever an idea named them
                sec.energySec = (float) e->getDoubleAttribute("energySec", -1); sec.densitySec = (float) e->getDoubleAttribute("densitySec", -1); sec.regSec = (float) e->getDoubleAttribute("regSec", -1); sec.swingSec = (float) e->getDoubleAttribute("swingSec", -1); sec.speed = std::clamp(e->getIntAttribute("speed", 0), -1, 1); sec.percSpeed = std::clamp(e->getIntAttribute("percSpeed", 0), -1, 1);   /* 1.72 */ sec.tuneOff = e->getIntAttribute("tuneOff") != 0; sec.rhythmOff = e->getIntAttribute("rhythmOff") != 0;
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("fixes"), ";", "")) {
                    auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() < 3) continue;
                    const int pp = f[0].getIntValue(), v = f[1].getIntValue(), to = f[2].getIntValue();
                    if (pp < 0 || pp >= kParts || v < 1 || v > 5) continue;
                    sec.clashFix[pp] = v; if (to >= 0 && to < kParts) sec.clashTo[pp] = to;
                }
                sec.orch.clear();   // 1.76
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("orch"), ";", "")) {
                    if (t.isEmpty()) continue;
                    OrchCell oc; const auto ps = t.upToFirstOccurrenceOf("/", false, false);
                    for (auto& q : juce::StringArray::fromTokens(ps, ".", "")) if (q.isNotEmpty()) { const int pp = q.getIntValue(); if (pp >= 0 && pp < kParts) oc.players.push_back(pp); }
                    const auto rest = t.fromFirstOccurrenceOf("/", false, false);
                    oc.pattern = std::max(0, rest.upToFirstOccurrenceOf("/", false, false).getIntValue());
                    if (rest.contains("/")) oc.grid = gridFromText(rest.fromFirstOccurrenceOf("/", false, false));   // 1.77
                    sec.orch.push_back(oc);
                }
                sec.ownName = e->getStringAttribute("own").toStdString(); sec.ownAround = e->getIntAttribute("ownAround", 1) != 0;   // 1.75.1
                sec.transIn = juce::jlimit(0, (int) Transition::Count - 1, e->getIntAttribute("transIn", 0)); sec.transBars = juce::jlimit(1, 8, e->getIntAttribute("transBars", 1)); sec.runScale = juce::jlimit(0, kRunScales - 1, e->getIntAttribute("runScale", 0)); sec.runBeats = juce::jlimit(1, 4, e->getIntAttribute("runBeats", 1));   // 1.73
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("lineDyn"), ";", "")) { auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() >= 2) sec.lineDyn[f[0].getIntValue()] = (LineDyn) juce::jlimit(0, 2, f[1].getIntValue()); }
                auto cells = juce::StringArray::fromTokens(e->getStringAttribute("cells"), ";", "");
                for (int i = 0; i < kParts && i < cells.size(); ++i) {
                    auto f = juce::StringArray::fromTokens(cells[i], ":", "");
                    if (f.size() < 5) continue;
                    auto& c = sec.cells[(size_t) i];
                    c.role = (Role) juce::jlimit(-1, (int) Role::Count - 1, f[0].getIntValue()); c.figure = (Figure) juce::jlimit(-1, (int) Figure::Count - 1, f[1].getIntValue()); c.art = (Art) f[2].getIntValue(); c.octave = f[3].getIntValue(); c.level = f[4].getIntValue();
                    c.players = f.size() > 5 ? juce::jlimit(0, 4, f[5].getIntValue()) : 0;
                    c.dbl = f.size() > 6 ? juce::jlimit(0, 3, f[6].getIntValue()) : 0;
                    c.wheelLo = f.size() > 8 ? juce::jlimit(0, 100, f[7].getIntValue()) : 0; c.wheelHi = f.size() > 8 ? juce::jlimit(0, 100, f[8].getIntValue()) : 100;   // 1.9.9
                    if (c.wheelHi < c.wheelLo) std::swap(c.wheelLo, c.wheelHi);
                    c.rate = f.size() > 9 ? (Rate) juce::jlimit(-1, (int) Rate::Count - 1, f[9].getIntValue()) : Rate::Auto;   // 1.13
                    c.also = f.size() > 10 ? juce::jlimit(0, 15, f[10].getIntValue()) : 0;   // 1.40
                    c.group = f.size() > 11 ? juce::jlimit(-1, 3, f[11].getIntValue()) : -1;   // 1.82.5
                }
                sec.percKept = e->getBoolAttribute("percKept", false);   // 1.4.9
                sec.groupOff = juce::jlimit(0, 15, e->getIntAttribute("groupOff", 0));   // 1.82.5
                for (int b = 0; b < 4; ++b) sec.busDb[(size_t) b] = (float) juce::jlimit(-120.0, 4.0, e->getDoubleAttribute("bus" + juce::String(b), 0.0));   // 1.83
                for (double v : splitNums(e->getStringAttribute("percPicked"))) if ((int) v >= 0 && (int) v < (int) percCatalog().size()) sec.percPicked.push_back((int) v);
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("mix"), ";", "")) {   // 1.9.4
                    auto f = juce::StringArray::fromTokens(t, "|", ""); if (f.size() < 4) continue;
                    IdeaTweak tw; auto g4 = juce::StringArray::fromTokens(f[1], ",", "");
                    for (int gi = 0; gi < 4 && gi < g4.size(); ++gi) tw.groupDb[(size_t) gi] = (float) juce::jlimit(-120.0, 4.0, g4[gi].getDoubleValue());
                    tw.shortsDb = (float) juce::jlimit(-24.0, 0.0, f[2].getDoubleValue());
                    for (auto& pr : juce::StringArray::fromTokens(f[3], ",", "")) if (pr.containsChar('=')) tw.trackDb[windKey(pr.upToFirstOccurrenceOf("=", false, false).getIntValue())] = (float) juce::jlimit(-124.0, 124.0, pr.fromFirstOccurrenceOf("=", false, false).getDoubleValue());
                    sec.mix[f[0].getIntValue()] = tw;
                }
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("percCells"), ";", "")) {   // 1.4.7
                    auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() < 5) continue;
                    const int k = f[0].getIntValue(); if (k < 0 || k >= (int) percCatalog().size()) continue;
                    PercCell c; c.mode = juce::jlimit(0, 2, f[1].getIntValue()); c.figure = (Figure) juce::jlimit(-1, (int) Figure::Count - 1, f[2].getIntValue());
                    c.rate = (Rate) juce::jlimit(-1, (int) Rate::Count - 1, f[3].getIntValue()); c.level = juce::jlimit(-1, 4, f[4].getIntValue());
                    if (f.size() >= 6) c.octave = juce::jlimit(-2, 2, f[5].getIntValue());   // 1.16
                    if (f.size() >= 7) c.role = (Role) juce::jlimit(-1, (int) Role::Count - 1, f[6].getIntValue());   // 1.69.3
                    if (percIsWind(k)) {   // 1.69.4: a bass wind's choices go to its card as an instrument of the orchestra
                        Cell& w = sec.cells[(size_t) (std::string(percCatalog()[(size_t) k].id) == "bassclarinet" ? BCl : Cbn)];
                        if (c.mode == 2) w.role = Role::Rest;
                        else if (c.mode == 1) { w.role = c.role == Role::Auto ? Role::Bass : c.role; w.figure = c.figure; w.rate = c.rate; w.level = c.level; w.octave = juce::jlimit(-1, 1, c.octave); }
                        continue;
                    }
                    sec.percCells[k] = c;
                }
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("vars"), ";", "")) {
                    auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() < 3) continue;
                    const int q = juce::jlimit(0, kParts - 1, f[0].getIntValue());
                    sec.var[(size_t) q] = juce::jlimit(0, kVariations, f[1].getIntValue()); sec.varLock[(size_t) q] = f[2].getIntValue() != 0;
                    if (f.size() > 3) for (double v : splitNums(f[3])) sec.varTried[(size_t) q].push_back((int) v);
                }
                for (auto* pe : e->getChildWithTagNameIterator("Pattern")) {
                    const int q = juce::jlimit(0, kParts - 1, pe->getIntAttribute("part"));
                    sec.patternBase[(size_t) q] = pe->getIntAttribute("base", 60);
                    for (auto& t : juce::StringArray::fromTokens(pe->getStringAttribute("steps"), ";", "")) {
                        auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() < 5) continue;
                        PatStep x; x.at = f[0].getDoubleValue(); x.len = f[1].getDoubleValue(); x.tone = f[2].getIntValue(); x.shift = f[3].getIntValue(); x.vel = f[4].getIntValue();
                        sec.pattern[(size_t) q].push_back(x);
                    }
                }
                if (e->hasTagName("Live")) plan.live = sec; else plan.sections.push_back(sec);
            } else if (e->hasTagName("Shapes")) {
                plan.shapes.mode = juce::jlimit(0, 3, e->getIntAttribute("mode", 1)); plan.shapes.depth = juce::jlimit(0.0f, 2.0f, (float) e->getDoubleAttribute("depth", 0.6)); plan.shapes.cc11 = e->getBoolAttribute("cc11");
                const auto al = e->getStringAttribute("allow");
                for (int i = 0; i < (int) plan.shapes.allow.size() && i < al.length(); ++i) plan.shapes.allow[(size_t) i] = al[i] == '1';
                if (x.getIntAttribute("version", 1) < 4) { plan.shapes.allow[(size_t) Shape::Sfz] = false; plan.shapes.allow[(size_t) Shape::FpCresc] = false; }   // 1.2
            } else if (e->hasTagName("BarEdit")) {
                BarEdit ed; { const int pp = e->getIntAttribute("part"); ed.part = pp >= kPercMixBase && pp < kPercMixBase + (int) percCatalog().size() ? pp : juce::jlimit(0, kParts - 1, pp); }   /* 1.23: the percussion section's too */ ed.bar = e->getIntAttribute("bar"); ed.notes = e->getBoolAttribute("notesMine");
                ed.followsPart = e->getIntAttribute("followsPart") != 0;   // 1.62
                ed.second = e->getIntAttribute("second") != 0;   // 1.71.3
                ed.shape = (Shape) juce::jlimit(-1, (int) Shape::Count - 1, e->getIntAttribute("shape", -1)); ed.shapesMine = e->getBoolAttribute("shapesMine");
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("notes"), ";", "")) {
                    auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() < 5) continue;
                    ENote n; n.start = f[0].getDoubleValue(); n.len = f[1].getDoubleValue(); n.pitch = f[2].getIntValue(); n.vel = f[3].getIntValue(); n.art = (Art) juce::jlimit(-1, (int) Art::Count - 1, f[4].getIntValue());
                    ed.list.push_back(n);
                }
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("cc"), ";", "")) {
                    auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() < 2) continue;
                    ed.cc.push_back({(float) f[0].getDoubleValue(), (float) f[1].getDoubleValue()});
                }
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("vol"), ";", "")) {   // 1.82
                    auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() < 2) continue;
                    ed.vol.push_back({(float) f[0].getDoubleValue(), (float) f[1].getDoubleValue()});
                }
                ed.pedalMine = e->getBoolAttribute("pedalMine", false);   // 1.29
                for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("pedal"), ";", "")) {
                    auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() < 2) continue;
                    ed.pedal.push_back({(float) f[0].getDoubleValue(), (float) f[1].getDoubleValue()});
                }
                if (!ed.empty()) plan.edits.push_back(ed);
            } else if (e->hasTagName("UserShape")) {
                UserShape u; u.part = juce::jlimit(-1, kParts - 1, e->getIntAttribute("part"));   /* 1.9.4: -1 for everyone */ u.start = std::max(0.0, e->getDoubleAttribute("start")); u.end = std::max(u.start + 0.1, e->getDoubleAttribute("end"));
                u.kind = (Shape) juce::jlimit(0, (int) Shape::Count - 1, e->getIntAttribute("kind", 1)); plan.userShapes.push_back(u);
            } else if (e->hasTagName("BarIdea")) plan.barIdea[e->getIntAttribute("bar")] = fixIdea(e->getIntAttribute("idea"));
            else if (e->hasTagName("FlourishMix")) { const int i = e->getIntAttribute("flourish", -1); if (i >= 0 && i < (int) builtInFlourishes().size()) plan.flourishDb[i] = juce::jlimit(-120.0f, 0.0f, (float) e->getDoubleAttribute("db", 0)); }
            else if (e->hasTagName("Tweak")) { IdeaTweak t; t.energy = (float) e->getDoubleAttribute("energy", -1); t.density = (float) e->getDoubleAttribute("density", -1); t.reg = (float) e->getDoubleAttribute("reg", -1); t.swing = (float) e->getDoubleAttribute("swing", -1); {   // 1.2 Mixer
                const auto g = juce::StringArray::fromTokens(e->getStringAttribute("mixG"), ",", ""); for (int k = 0; k < 4 && k < g.size(); ++k) t.groupDb[(size_t) k] = juce::jlimit(-120.0f, 0.0f, g[k].getFloatValue());
                for (auto& x : juce::StringArray::fromTokens(e->getStringAttribute("mixT"), ";", "")) if (x.contains(":")) { const int pp = x.upToFirstOccurrenceOf(":", false, false).getIntValue(); if (pp >= 0 && pp < kParts) t.trackDb[pp] = juce::jlimit(-120.0f, 120.0f, x.fromFirstOccurrenceOf(":", false, false).getFloatValue()); }
                t.shortsDb = juce::jlimit(-60.0f, 0.0f, (float) e->getDoubleAttribute("mixS", 0));
            } plan.tweaks[fixIdea(e->getIntAttribute("idea"))] = t; }
            else if (e->hasTagName("MyIdea")) {
                Idea idea; idea.family = "Mine"; idea.mine = true; idea.name = std8(e->getStringAttribute("name")); idea.says = std8(e->getStringAttribute("says")); idea.pack = std8(e->getStringAttribute("pack"));
                idea.energy = (float) e->getDoubleAttribute("energy", 0.5); idea.density = (float) e->getDoubleAttribute("density", 0.5); idea.reg = (float) e->getDoubleAttribute("reg", 0.5); idea.swing = (float) e->getDoubleAttribute("swing", 0);
                for (auto* le : e->getChildIterator()) {
                    Layer l; l.name = std8(le->getStringAttribute("name")); l.says = std8(le->getStringAttribute("says")); l.role = (Role) le->getIntAttribute("role"); l.figure = (Figure) le->getIntAttribute("figure");
                    l.rate = (Rate) le->getIntAttribute("rate", -1); l.level = le->getIntAttribute("level", 2); l.octave = le->getIntAttribute("octave"); l.art = (Art) le->getIntAttribute("art", -1);
                    for (double v : splitNums(le->getStringAttribute("parts"))) l.parts.push_back((int) v);
                    l.asPlayed = le->getBoolAttribute("asPlayed", false);
                    l.dblOct = juce::jlimit(-1, 1, le->getIntAttribute("dblOct", 0));
                    l.moveShape = juce::jlimit(0, 95, le->getIntAttribute("shape", 0));   // 1.69.1 (96 lines a movement: it was cut to 48)
                    for (double v : splitNums(le->getStringAttribute("perc"))) if ((int) v >= 0 && (int) v < (int) percCatalog().size()) l.perc.push_back((int) v);   // 1.4.7
                    l.pattern = patternFromText(le->getStringAttribute("pattern").toStdString()); l.patBase = juce::jlimit(0, 127, le->getIntAttribute("patBase", 60)); l.patBars = juce::jlimit(1, 4, le->getIntAttribute("patBars", 1));   // 1.81
                    idea.layers.push_back(l);
                }
                windsToParts(idea);   // 1.69.4: its bass winds are its instruments now
                plan.mine.push_back(idea);
            }
        }
        { auto keepSends = std::move(d.plan.sends); d.plan = plan; d.plan.sends = std::move(keepSends); }   // 1.82: the sends came with the song
    }
    if (auto* o = x.getChildByName("Outputs")) {
        outputsFromXml(*o, d);
        // 1.4.7: a song from before the whole percussion section (or before the bass winds): the instruments it didn't
        // know yet get their outputs, after the ones it has (their numbers stay), so it lines up with your template
        if (o->getIntAttribute("catalog", 0) < (int) percCatalog().size()) {
            Doc fresh; setDefaultOutputs(fresh);
            for (const auto& x2 : fresh.extra) if (percOutput(d, x2.perc) < 0 && (int) d.extra.size() < kMaxExtra) d.extra.push_back(x2);
        }
    }
    if (auto* ex = x.getChildByName("Expression")) {
        d.expr.on = ex->getBoolAttribute("on", true); d.expr.ccMode = ex->getIntAttribute("cc", 2); d.expr.pointsPerBeat = ex->getIntAttribute("ppb", 2);
        d.expr.offset = (float) ex->getDoubleAttribute("offset", 0); d.expr.intensity = (float) ex->getDoubleAttribute("intensity", 1);
        d.expr.adjusts.clear();
        for (auto* e : ex->getChildWithTagNameIterator("Adjust")) {
            ExprAdjust a; a.from = e->getDoubleAttribute("from"); a.to = e->getDoubleAttribute("to");
            a.curve = juce::jlimit(-1, 3, e->getIntAttribute("curve", -1)); a.part = juce::jlimit(-1, kParts - 1, e->getIntAttribute("part", -1));
            a.offset = (float) juce::jlimit(-0.5, 0.5, e->getDoubleAttribute("offset", 0)); a.intensity = (float) juce::jlimit(0.0, 2.0, e->getDoubleAttribute("intensity", 1));
            a.depth = (float) juce::jlimit(-1.0, 2.0, e->getDoubleAttribute("depth", -1));
            if (a.to > a.from) d.expr.adjusts.push_back(a);
        }
        d.expr.master.clear(); for (double v : splitNums(ex->getStringAttribute("master"))) d.expr.master.push_back((float) v);
        d.expr.melody.clear(); for (double v : splitNums(ex->getStringAttribute("melody"))) d.expr.melody.push_back((float) v);
        d.expr.gap = (float) ex->getDoubleAttribute("gap", 0.12);
        d.expr.flourish.clear(); for (double v : splitNums(ex->getStringAttribute("flourish"))) d.expr.flourish.push_back((float) v);
        d.expr.perc.clear(); for (double v : splitNums(ex->getStringAttribute("perc"))) d.expr.perc.push_back((float) v);
        int i = 0;
        for (auto* e : ex->getChildWithTagNameIterator("Part")) {   // 1.9.5: only the Part children (Adjust too now)
            if (i >= kParts) break;
            auto& pe = d.expr.parts[(size_t) i++];
            pe.follow = (float) e->getDoubleAttribute("follow", 1); pe.offset = (float) e->getDoubleAttribute("offset", 0); pe.smooth = (float) e->getDoubleAttribute("smooth", 0); pe.velocity = e->getBoolAttribute("velocity", true); pe.floor = juce::jlimit(0.0f, 0.9f, (float) e->getDoubleAttribute("floor", 0)); pe.ceiling = juce::jlimit(pe.floor + 0.1f, 1.0f, (float) e->getDoubleAttribute("ceiling", 1));
            pe.own.clear(); for (double v : splitNums(e->getStringAttribute("own"))) pe.own.push_back((float) v);
        }
        d.expr.setResolution(Expression().pointsPerBeat);   // 1.22: a song saved with the coarser curve (2 a beat): the same shape, finer
    }
    d.expr.fit(d.song.length());
    return true;
}

} // namespace state
