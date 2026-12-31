// What each Logic track receives: the part's notes, the key switch (or CC,
// program, channel) before every change of articulation, and the dynamics as
// CC1 / CC11. Also the ready-made articulation maps.
#include "Music.h"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace bt {

std::string suggestMap(const std::vector<ArtMap>& maps, const std::string& loaded, int p, int perc, std::string* why) {
    std::string t = loaded; for (auto& c : t) c = (char) std::tolower((unsigned char) c);
    auto has = [&t] (const char* w) { return t.find(w) != std::string::npos; };
    auto word = [&t] (const std::string& w) {   // as a word: "css", not inside "process"
        for (size_t at = t.find(w); at != std::string::npos; at = t.find(w, at + 1)) {
            const bool a = at == 0 || !std::isalnum((unsigned char) t[at - 1]), b = at + w.size() >= t.size() || !std::isalnum((unsigned char) t[at + w.size()]);
            if (a && b) return true;
        }
        return false; };
    auto ok = [&maps] (const char* id) { return findMap(maps, id) != nullptr; };
    auto say = [why] (const std::string& s) { if (why) *why = s; };
    // your own maps first: one whose library the text names (its instrument too, when several share the library);
    // an instrument name alone ("Violins 1") says too little
    {
        auto low = [] (std::string w) { for (auto& c : w) c = (char) std::tolower((unsigned char) c); while (!w.empty() && w.back() == ' ') w.pop_back(); return w; };
        const ArtMap* best = nullptr; size_t bestLen = 0;
        for (auto& m : maps) {
            if (!m.mine) continue;
            const auto lib = low(m.library), ins = low(m.instrument);
            if (lib.size() < 4 || !has(lib.c_str())) continue;
            const size_t len = lib.size() + (ins.size() >= 3 && has(ins.c_str()) ? ins.size() : 0);
            if (len > bestLen) { best = &m; bestLen = len; }
        }
        if (best) { say("your map " + best->library + " (" + best->instrument + ")"); return best->id; }
    }
    const bool percOut = perc >= 0;
    const Family f = percOut ? Family::Percussion : part(p).family;
    const bool strings = !percOut && f == Family::Strings, brass = !percOut && f == Family::Brass, winds = (!percOut && f == Family::Woodwind) || (percOut && percIsWind(perc));
    const bool drums = (percOut && !percIsWind(perc)) || (!percOut && f == Family::Drums);
    auto pick = [&] (const char* id, const char* what) -> std::string { if (!ok(id)) return {}; say(what); return id; };
    if (has("cinematic studio strings") || (word("css") && strings)) return pick("css-strings", "Cinematic Studio Strings");
    if (has("cinematic studio brass") || (word("csb") && brass)) return pick("csb-brass", "Cinematic Studio Brass");
    if (has("cinematic studio woodwinds") || (word("csw") && winds)) return pick("csw-woodwinds", "Cinematic Studio Woodwinds");
    if (word("novo") && !has("ensemble") && (has("violin") || has("viola") || has("cello") || has("bass"))) return pick("heavyocity-novo-sections", "Heavyocity NOVO (a section)");   // 1.83.9
    if (word("novo")) return pick("heavyocity-novo", "Heavyocity NOVO");
    if (word("forzo")) return pick("heavyocity-forzo", "Heavyocity FORZO");
    if (word("vento")) return pick("heavyocity-vento", "Heavyocity VENTO");
    if (has("symphony series") || has("symphony essentials")) {
        if (strings) return pick("ni-ss-strings", "Symphony Series strings");
        if (brass) return pick("ni-ss-brass", "Symphony Series brass");
        if (winds) return pick("ni-ss-woodwinds", "Symphony Series woodwinds");
        if (drums) return pick("ni-ss-perc-keys", "Symphony Series percussion");
        return pick("ni-ss-percussion", "Symphony Series percussion");
    }
    if (has("sonokinetic") && has("ostinato")) return pick("sonokinetic-ostinato", "Sonokinetic Ostinato");
    if (word("sine")) return pick("ot-sine-cc", "Orchestral Tools SINE");
    if (has("uacc") || has("albion") || ((has("spitfire") && (has("kontakt") || has(".nk"))) && !has("bbc symphony"))) return pick("spitfire-uacc", "Spitfire (UACC)");
    if (has("bbc symphony") && !has("discover") && !has("core")) {   // 1.73: BBC SO Professional's own key switches, by instrument
        const bool lead = has("leader");
        if (strings) return pick(lead ? "bbcso-pro-string-leaders" : "bbcso-pro-strings", lead ? "BBC SO Professional (a string leader)" : "BBC SO Professional (strings)");
        if (!percOut) switch (p) {
            case Fl: return pick("bbcso-pro-flute", "BBC SO Professional (flute)");
            case Picc: return pick("bbcso-pro-piccolo", "BBC SO Professional (piccolo)");
            case Ob: return pick("bbcso-pro-oboe", "BBC SO Professional (oboe)");
            case Cl: return pick("bbcso-pro-clarinet", "BBC SO Professional (clarinet)");
            case BCl: return pick("bbcso-pro-bass-clarinet", "BBC SO Professional (bass clarinet)");
            case Bn: return pick("bbcso-pro-bassoon", "BBC SO Professional (bassoon)");
            case Cbn: return pick("bbcso-pro-contrabassoon", "BBC SO Professional (contrabassoon)");
            case Hn: case Tp: return pick("bbcso-pro-horn", "BBC SO Professional (horn and trumpet)");
            case Tb: return pick("bbcso-pro-trombone", "BBC SO Professional (trombone)");
            case Tu: return pick("bbcso-pro-tuba", "BBC SO Professional (tuba)");
            case Ti: return pick("bbcso-pro-timpani", "BBC SO Professional (timpani)");
            default: break;
        }
    }
    if (has("bbc symphony") || has("abbey road one") || has("spitfire audio")) return pick("spitfire-uacc", "a Spitfire plug-in (set its technique switching to UACC in its settings)");   // 1.9.7
    if (has("studio strings") && (has("apple") || has("logic"))) return pick("apple-studio-strings", "Logic Studio Strings");
    if (has("studio horns") && (has("apple") || has("logic"))) return pick("apple-studio-horns", "Logic Studio Horns");   // 1.86
    // 1.86: Vienna Symphonic Library (Synchron Player): articulation key switches start at C1 (C6 for low instruments), in each
    // preset's own order, so this is a starting point to LEARN from; not Vienna Ensemble Pro, which hosts any library
    if ((has("synchron") || has("vienna symphonic") || word("vsl")) && !has("ensemble pro")) {
        const bool low = !percOut && (p == Cb || p == Bn || p == Cbn || p == Tu);
        return pick(low ? "vsl-synchron-low" : "vsl-synchron", low ? "Vienna Synchron Player (a low instrument)" : "Vienna Synchron Player");
    }
    return {};
}
// 1.9.7: a map made from the articulation names a plug-in shows on its own control ("Legato", "Long", "Spiccato"...):
// each of Batuta's articulations goes to the first name that means it; Batuta turns the control (CC 119, step n)
ArtMap mapFromNames(const std::string& id, const std::string& library, const std::string& instrument, const std::vector<std::string>& names, int cc, int* matched) {
    ArtMap m; m.id = id; m.company = "Read from the plug-in"; m.library = library; m.instrument = instrument; m.by = SwitchBy::CC; m.cc = cc;
    m.builtIn = false; m.mine = false;
    struct W { Art a; std::vector<const char*> w; };
    static const std::vector<W> words = {
        {Art::Legato, {"legato", "leg.", "slur", "perf"}}, {Art::Sustain, {"sustain", "long", "sus", "arco", "normal", "vib"}},
        {Art::Staccatissimo, {"staccatissimo"}}, {Art::Spiccato, {"spiccato", "spic", "short"}}, {Art::Staccato, {"staccato", "stacc", "stac"}},
        {Art::Marcato, {"marcato", "marc", "accent"}}, {Art::Pizzicato, {"pizz"}}, {Art::Bartok, {"bartok", "snap"}},
        {Art::TrillWhole, {"trill maj", "trill (maj", "trill whole", "whole tone trill", "trill 2"}}, {Art::Trill, {"trill"}},
        {Art::Tremolo, {"trem"}}, {Art::Harmonics, {"harmonic", "harm."}}, {Art::SulPont, {"pont"}}, {Art::SulTasto, {"tasto"}},
        {Art::ColLegno, {"legno"}}, {Art::Flautando, {"flaut"}}, {Art::Sordino, {"sord", "mute"}}, {Art::Portato, {"portato", "tenuto"}},
        {Art::Sfz, {"sfz", "sforz"}}, {Art::Fp, {"fortepiano", "fp "}}, {Art::Swell, {"swell", "cresc"}}, {Art::Flutter, {"flutter"}},
        {Art::Rip, {"rip"}}, {Art::Fall, {"fall"}}, {Art::Stopped, {"stopped", "cuivre"}}, {Art::Repetitions, {"repet", "double tongu", "triple tongu"}},
        {Art::Glissando, {"gliss"}}};
    int n = 0;
    std::vector<bool> taken(names.size(), false);
    for (auto& w : words) {
        if (m.value[(size_t) w.a] >= 0) continue;
        for (size_t i = 0; i < names.size(); ++i) {
            if (taken[i]) continue;
            std::string t = names[i]; for (auto& c : t) c = (char) std::tolower((unsigned char) c);
            bool hit = false; for (auto* x : w.w) if (t.find(x) != std::string::npos) { hit = true; break; }
            if (w.a == Art::Legato && t.find("non") != std::string::npos) hit = false;          // "non legato"
            if (w.a == Art::Staccato && t.find("staccatissimo") != std::string::npos) hit = false;
            if (hit) { m.value[(size_t) w.a] = (int) i; taken[i] = true; ++n; break; }
        }
    }
    if (matched) *matched = n;
    m.note = "Read from the plug-in's own articulation control: Batuta turns it for each articulation (no key switches). Check with TEST IT.";
    m.checked = "Made by Batuta from the names the plug-in shows.";
    return m;
}
const ArtMap* findMap(const std::vector<ArtMap>& maps, const std::string& id) {
    if (id.empty()) return nullptr;
    for (auto& m : maps) if (m.id == id) return &m;
    return nullptr;
}

// when a library doesn't have an articulation: the nearest one it has
Art fallbackArt(const ArtMap& m, Art a) {
    if (a == Art::Auto) return a;
    auto has = [&] (Art x) { return m.value[(size_t) x] >= 0; };
    if (has(a)) return a;
    static const Art chains[(size_t) Art::Count][4] = {
        /* Legato    */ {Art::Sustain, Art::Auto, Art::Auto, Art::Auto},
        /* Sustain   */ {Art::Legato, Art::Auto, Art::Auto, Art::Auto},
        /* Staccato  */ {Art::Spiccato, Art::Marcato, Art::Sustain, Art::Auto},
        /* Spiccato  */ {Art::Staccato, Art::Marcato, Art::Sustain, Art::Auto},
        /* Marcato   */ {Art::Staccato, Art::Sustain, Art::Hit, Art::Auto},
        /* Pizzicato */ {Art::Staccato, Art::Spiccato, Art::Auto, Art::Auto},
        /* Tremolo   */ {Art::Sustain, Art::Legato, Art::Auto, Art::Auto},
        /* Trill     */ {Art::Sustain, Art::Legato, Art::Auto, Art::Auto},
        /* Hit       */ {Art::Marcato, Art::Auto, Art::Auto, Art::Auto},
        /* Flam      */ {Art::Marcato, Art::Hit, Art::Auto, Art::Auto},
        /* Roll      */ {Art::Auto, Art::Auto, Art::Auto, Art::Auto},
        /* Choke     */ {Art::Auto, Art::Auto, Art::Auto, Art::Auto},
        /* Sfz       */ {Art::Marcato, Art::Auto, Art::Auto, Art::Auto},
        /* Fp        */ {Art::Auto, Art::Auto, Art::Auto, Art::Auto},
        // 1.3.1: when your library doesn't have it, the most similar one it has
        /* Portato       */ {Art::Sustain, Art::Legato, Art::Staccato, Art::Auto},
        /* Staccatissimo */ {Art::Staccato, Art::Spiccato, Art::Marcato, Art::Auto},
        /* TrillWhole    */ {Art::Trill, Art::Sustain, Art::Legato, Art::Auto},
        /* Sordino       */ {Art::Sustain, Art::Legato, Art::Auto, Art::Auto},
        /* Flautando     */ {Art::SulTasto, Art::Sordino, Art::Sustain, Art::Legato},
        /* Harmonics     */ {Art::Flautando, Art::Sustain, Art::Hit, Art::Auto},
        /* SulPont       */ {Art::Tremolo, Art::Sustain, Art::Auto, Art::Auto},
        /* SulTasto      */ {Art::Flautando, Art::Sordino, Art::Sustain, Art::Auto},
        /* ColLegno      */ {Art::Spiccato, Art::Staccato, Art::Pizzicato, Art::Auto},
        /* Bartok        */ {Art::Pizzicato, Art::Marcato, Art::Auto, Art::Auto},
        /* Glissando     */ {Art::Legato, Art::Sustain, Art::Hit, Art::Auto},
        /* Repetitions   */ {Art::Staccato, Art::Spiccato, Art::Auto, Art::Auto},
        /* Flutter       */ {Art::Tremolo, Art::Trill, Art::Sustain, Art::Auto},
        /* Rip           */ {Art::Marcato, Art::Sfz, Art::Sustain, Art::Auto},
        /* Fall          */ {Art::Marcato, Art::Staccato, Art::Sustain, Art::Auto},
        /* Stopped       */ {Art::Sordino, Art::Marcato, Art::Sustain, Art::Auto},
        /* Swell         */ {Art::Fp, Art::Sustain, Art::Legato, Art::Roll},
        /* Bisbigliando  */ {Art::Tremolo, Art::Roll, Art::Hit, Art::Auto},
        /* Edge          */ {Art::Hit, Art::Marcato, Art::Auto, Art::Auto}};
    for (Art f : chains[(size_t) a]) if (f != Art::Auto && has(f)) return f;
    return Art::Auto;
}

void switchEvents(const ArtMap& m, Art a, double at, std::vector<Event>& out) {
    if (a == Art::Auto) return;
    const int v = m.value[(size_t) a];
    if (v < 0) return;
    Event e; e.start = at; e.sw = true;
    switch (m.by) {
        case SwitchBy::KeySwitch:
            e.kind = (uint8_t) EvKind::Switch; e.data1 = (uint8_t) std::clamp(v, 0, 127); e.data2 = (uint8_t) std::clamp(m.vel[(size_t) a], 1, 127); e.len = 1.0 / 32;
            if (m.value2[(size_t) a] >= 0) { Event e2 = e; e2.data1 = (uint8_t) std::clamp(m.value2[(size_t) a], 0, 127); e2.data2 = (uint8_t) std::clamp(m.vel2[(size_t) a], 1, 127); out.push_back(e2); }
            break;
        case SwitchBy::CC:
            e.kind = (uint8_t) EvKind::CC; e.data1 = (uint8_t) std::clamp(m.cc, 0, 127); e.data2 = (uint8_t) std::clamp(v, 0, 127);
            if (m.value2[(size_t) a] >= 0) {   // 1.74: a second value on the same CC, sent right after (e.g. Cinematic Studio's legato on / off)
                out.push_back(e); Event e2 = e; e2.data2 = (uint8_t) std::clamp(m.value2[(size_t) a], 0, 127); out.push_back(e2); return;
            }
            break;
        case SwitchBy::Program: e.kind = (uint8_t) EvKind::Program; e.data1 = (uint8_t) std::clamp(v, 0, 127); break;
        default: return;   // Channel: the notes themselves move (see below)
    }
    out.push_back(e);
}

// 1.29: the pianos' sustain pedal, as presses (down, up) in beats: Batuta's (pressed just after each chord change
// and lifted at the next, where the piano plays and its figure isn't a dry one), except in the bars where you drew yours
std::vector<std::pair<double, double>> pianoPedal(const Doc& doc, const Arrangement& A, int p) {
    std::vector<std::pair<double, double>> out;
    if (p < 0 || p >= kParts || !isPiano(p)) return out;
    const auto& s = doc.song; const auto& notes = A.parts[(size_t) p];
    auto mine = [&] (int bar) { const BarEdit* e = doc.plan.editAt(p, bar); return e != nullptr && e->pedalMine; };
    for (size_t ci = 0; ci < s.chords.size(); ++ci) {
        const auto& ch = s.chords[ci];
        const int si = sectionAt(doc.plan, s.barAt(ch.start + 1e-6));
        if (si < 0 || si >= (int) A.cells.size()) continue;
        const Figure f = A.cells[(size_t) si][(size_t) p].figure;
        const bool dry = f == Figure::Pulse || f == Figure::Ostinato || f == Figure::Hits || f == Figure::March;
        bool plays = false;
        for (auto& n : notes) if (n.start >= ch.start - 1e-6 && n.start < ch.end - 1e-6) { plays = true; break; }
        if (!plays || dry) continue;
        const double a = ch.start + 0.06, b = ch.end;
        // the pieces outside your bars
        double from = -1;
        for (int bar = s.barAt(a); bar <= s.barAt(std::max(a, b - 1e-6)); ++bar) {
            const double bs = std::max(a, s.barStart(bar)), be = std::min(b, s.barStart(bar + 1));
            if (be <= bs) continue;
            if (mine(bar)) { if (from >= 0) { out.push_back({from, bs}); from = -1; } }
            else if (from < 0) from = bs;
        }
        if (from >= 0 && b > from + 1e-6) out.push_back({from, b});
    }
    for (auto& e : doc.plan.edits) {
        if (e.part != p || !e.pedalMine) continue;
        const double bs = s.barStart(e.bar), bl = s.barLen(e.bar);
        for (auto& [x, y] : e.pedal) { const double a = bs + std::clamp((double) x, 0.0, bl), b = bs + std::clamp((double) y, 0.0, bl); if (b > a + 1e-3) out.push_back({a, b}); }
    }
    std::sort(out.begin(), out.end());
    std::vector<std::pair<double, double>> merged;
    for (auto& q : out) { if (!merged.empty() && q.first < merged.back().second - 1e-6) merged.back().second = std::max(merged.back().second, q.second); else merged.push_back(q); }
    return merged;
}

OutputScore scoreFor(const Doc& doc, const Arrangement& A, int o, const std::vector<ArtMap>& maps, int levelMode) {
    OutputScore sc;
    if (o < 0 || o >= outputCount(doc)) return sc;
    const Output& out = outputAt(doc, o);
    const Output& out0 = out;
    bool anySolo = false; for (int i = 0; i < outputCount(doc); ++i) anySolo |= outputAt(doc, i).solo;
    if (out.mute || (anySolo && !out.solo)) return sc;
    // 1.4: a percussion instrument plays like the cymbals (or, tuned, like the glockenspiel): their dynamics, their kind of map
    const bool extraOut = out.perc >= 0 && out.perc < (int) percCatalog().size();
    const bool windOut = extraOut && percIsWind(out.perc);   // 1.4.2: a bass woodwind plays like the bassoon (its articulations, its dynamics)
    const bool percOut = extraOut && !windOut;
    const bool percTuned = percOut && percCatalog()[(size_t) out.perc].tuned;
    const int p = windOut ? Bn : percOut ? (percTuned ? Gl : Cy) : std::clamp(out.part, 0, kParts - 1);
    const ArtMap* map = findMap(maps, out.mapId);
    const int velCap = out.maxVel > 0 ? out.maxVel : (isPiano(p) ? 100 : 127);
    const Family fam = part(p).family;
    const double spbAll = 60.0 / std::max(20.0, doc.song.bpm);
    // the library plays the accents itself when it has them (better than the mod wheel)
    const bool ownSfz = map && !map->phrase && map->by != SwitchBy::Note && (map->value[(size_t) Art::Sfz] >= 0 || ((fam == Family::Brass || fam == Family::Woodwind) && map->value[(size_t) Art::Marcato] >= 0));
    const bool ownFp = map && !map->phrase && map->value[(size_t) Art::Fp] >= 0;
    // humanize: a few ms of spread and a little velocity life, the same every time you play it
    auto h01 = [] (uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return (float) (x & 0xFFFF) / 32767.5f - 1.0f; };
    const float hm = std::clamp(doc.plan.humanize, 0.0f, 1.0f);
    const double lag = fam == Family::Strings ? 4 : fam == Family::Brass ? 6 : fam == Family::Woodwind ? 2 : 0;   // big sections speak a little later
    // 1.4: the notes of this output: a percussion instrument's own; an instrument's in the sections where this version of
    // it plays (the ensemble, a small section, the first chair, a soloist)
    std::vector<PNote> own;
    bool filtered = false;
    if (extraOut) { if ((size_t) out.perc < A.perc.size()) own = A.perc[(size_t) out.perc]; filtered = true; }
    else {
        bool versions = false; for (auto& x : doc.extra) versions |= x.perc < 0 && x.part == p && x.version > 0;
        if (versions || out.version > 0) {
            filtered = true;
            std::vector<int> who(doc.plan.sections.size(), 1);
            for (size_t si = 0; si < who.size(); ++si) who[si] = versionsPlaying(doc, (int) si, p);   // 1.40: doubling too
            for (auto& n : A.parts[(size_t) p]) {
                const int si = sectionAt(doc.plan, doc.song.barAt(n.start + 1e-6));
                const int m = si >= 0 && si < (int) who.size() ? who[(size_t) si] : 1;
                if ((m >> std::clamp(out.version, 0, 3)) & 1) own.push_back(n);
            }
        }
    }
    // 1.9.2: percussion instruments without a library of their own play on this one (it stands in for them)
    std::vector<PNote> merged;
    const std::vector<PNote>* np = filtered ? &own : &A.parts[(size_t) p];
    if (!extraOut && out.version <= 0 && (p == Gl || p == Sn || p == Tm || p == Cy)) {
        bool any = false;
        for (size_t k = 0; k < A.perc.size(); ++k) {
            if (A.perc[k].empty() || percStandInOutput(doc, (int) k) != o) continue;
            if (!any) { merged = *np; any = true; }
            const auto& cat = percCatalog()[k];
            for (PNote n : A.perc[k]) {
                if (cat.tuned) { while (n.pitch < part(p).low) n.pitch += 12; while (n.pitch > part(p).high) n.pitch -= 12; }
                else { int idx = 0; for (int i = 0; i < 3; ++i) if (cat.keys[(size_t) i] == n.pitch) { idx = i; break; } n.pitch = part(p).hits[(size_t) idx]; }
                merged.push_back(n);
            }
        }
        if (any) { std::stable_sort(merged.begin(), merged.end(), [] (const PNote& x, const PNote& y) { return x.start < y.start; }); np = &merged; }
    }
    const auto& notes = *np;
    Art current = Art::Count;
    bool hasRoll = false;
    const PNote* prevN = nullptr; int prevEv = -1; bool prevLegato = false;
    // 1.2 levels: the track's volume (CC7) from the level of the idea it plays, its short notes lower;
    // nothing at all until you set a level (your library's own volume stands)
    // 1.2: flourish notes at their flourish's volume (Mixer: Flourish)
    auto flourishOf = [&] (const PNote& n) {
        for (double probe : {n.start + 1e-6, n.start + 1.0 + 1e-6}) {   // a run into a section belongs to it
            const int si = sectionAt(doc.plan, doc.song.barAt(probe));
            if (si >= 0 && doc.plan.sections[(size_t) si].flourish >= 0) return doc.plan.sections[(size_t) si].flourish;
        }
        return -1;
    };
    auto flourishDbOf = [&] (const PNote& n) {   // 1.83: its own volume and its section's Flourish fader
        for (double probe : {n.start + 1e-6, n.start + 1.0 + 1e-6}) {
            const int si = sectionAt(doc.plan, doc.song.barAt(probe));
            if (si >= 0 && doc.plan.sections[(size_t) si].flourish >= 0) return flourishLevelDb(doc.plan, si, doc.plan.sections[(size_t) si].flourish);
        }
        return 0.0f;
    };
    (void) flourishOf;
    bool flMix = false;
    for (auto& [k, v] : doc.plan.flourishDb) if (v != 0) flMix = true;
    for (auto& s : doc.plan.sections) if (s.busDb[2] != 0) flMix = true;
    if (flMix) { flMix = false; for (auto& n : A.parts[(size_t) std::clamp(out0.part, 0, kParts - 1)]) if (n.flourish) { flMix = true; break; } }
    const bool levels = levelsUsed(doc, o, levelMode, &A.cells) || flMix;
    int curLevel = -1;
    int curLegatoCtl = -1, curSpeedCtl = -1, curDivisiCtl = -1;   // 1.2: the library's controls last sent
    auto level = [&] (const PNote& n, bool shortNote, double at, int ch) {
        if (!levels) return;
        int v;
        if (n.flourish) v = ccFromDb(flourishDbOf(n));
        else v = outputLevel(doc, o, sectionAt(doc.plan, doc.song.barAt(n.start + 1e-6)), levelMode, shortNote, &A.cells, true);   // 1.9.8: as each track really plays
        if (v == curLevel) return;
        Event e; e.kind = (uint8_t) EvKind::CC; e.start = std::max(0.0, at); e.data1 = 7; e.data2 = (uint8_t) v; e.chan = (uint8_t) ch;
        sc.events.push_back(e); curLevel = v;
    };
    if (map && map->phrase) {   // a phrase library: hold the chord (and the pattern keys) wherever this part plays
        for (auto& ch : doc.song.chords) {
            if (!ch.chord.valid()) continue;
            int vel = 0;
            for (auto& n : notes) if (n.start >= ch.start - 1e-6 && n.start < ch.end - 1e-6) { vel = std::max(vel, n.vel); }
            if (vel == 0) continue;
            const auto pcs = orch::chordPcs(ch.chord);
            const int root = ch.chord.bassPc();
            std::vector<int> keys;
            for (int k = map->chordLow; k <= map->chordHigh && keys.size() < 4; ++k) if (k % 12 == root) { keys.push_back(k); break; }
            for (int pc : pcs) { if (pc == root) continue; for (int k = keys.empty() ? map->chordLow : keys[0]; k <= map->chordHigh; ++k) if (k % 12 == pc) { keys.push_back(k); break; } }
            for (int k : {map->patternLow, map->patternHigh}) if (k >= 0) { Event e; e.kind = (uint8_t) EvKind::Switch; e.sw = true; e.start = std::max(0.0, ch.start - 1.0 / 64); e.len = ch.end - ch.start; e.data1 = (uint8_t) k; e.data2 = 100; sc.events.push_back(e); }
            for (int k : keys) { Event e; e.kind = (uint8_t) EvKind::Note; e.start = ch.start; e.len = std::max(0.05, ch.end - ch.start - 0.02); e.data1 = (uint8_t) k; e.data2 = (uint8_t) std::clamp(vel, 1, 127); sc.events.push_back(e); }
        }
    }
    else for (auto& n : notes) {
        Art a = n.art;
        int chan = 0;
        // drums: each articulation is its own key. 1.69.15: only an instrument without pitches (drums, cymbals, untuned
        // percussion). The timpani, the glockenspiel and tuned percussion keep their notes: a key-per-articulation map on
        // them sent every note to the map's one key (your report of 1 Dec 20:10: the timpani's cascade played one note)
        if (map && map->by == SwitchBy::Note && (percOut ? !percTuned : isDrum(p))) {
            Art want = a == Art::Auto ? Art::Hit : a;
            // 1.4.2: a roll that grows into the next section: the library's crescendo roll when it has one
            if (want == Art::Roll && map->value[(size_t) Art::Swell] >= 0) {
                const int s0 = sectionAt(doc.plan, doc.song.barAt(n.start + 1e-6)), s1 = sectionAt(doc.plan, doc.song.barAt(n.start + n.len + 1e-3));
                if (s1 != s0) want = Art::Swell;
                else if (const ShapeMark* sm = shapeAt(A, p, n.start + 1e-4); sm && sm->kind == Shape::Cresc) want = Art::Swell;
            }
            const Art got = fallbackArt(*map, want);
            // 1.69.9: the note you chose in Console > Notes it plays (your kit) wins over the drum map's Hit key: before,
            // a drum with a key map (the bass drum, snare and cymbals have the General MIDI one) always played the map's
            // key, whatever note you chose there
            int yours = -1;
            if (isDrum(p) && !percOut) { const auto& h = part(p).hits; for (int k = 0; k < 3; ++k) if (h[(size_t) k] == n.pitch && out.drumNotes[(size_t) k] >= 0) { yours = out.drumNotes[(size_t) k]; break; } }
            else if (percOut) { for (int k = 0; k < 3; ++k) if (out.drumNotes[(size_t) k] >= 0 && out.drumNotes[(size_t) k] == n.pitch) { yours = n.pitch; break; } }
            const int hitKey = yours >= 0 ? yours : map->value[(size_t) Art::Hit];
            int vel = std::clamp(n.vel + (want == Art::Marcato && got != Art::Marcato ? 18 : 0), 1, 127);
            auto note = [&] (double st, double len, int key, int v) {
                Event e; e.kind = (uint8_t) EvKind::Note; e.start = std::max(0.0, st); e.len = len; e.data1 = (uint8_t) std::clamp(key, 0, 127); e.data2 = (uint8_t) std::clamp(v, 1, 127);
                sc.events.push_back(e);
            };
            level(n, false, n.start - 0.05, 0);   // before a flam's grace note too
            if (want == Art::Roll && got != Art::Roll) {   // no roll in your kit: Batuta plays it as fast single hits
                if (hitKey < 0) continue;
                const double step = doc.song.bpm > 110 ? 0.125 : 1.0 / 12;
                for (double t = n.start; t < n.start + n.len - 1e-6; t += step)
                    note(t, step * 0.8, hitKey, (int) std::lround(vel * (0.55 + 0.45 * dynamicsAt(doc, A, p, t))));
                continue;
            }
            if (want == Art::Flam && got != Art::Flam && hitKey >= 0) {   // a grace note just before
                note(n.start - 0.045, 0.04, hitKey, vel * 6 / 10);
                note(n.start, n.len, hitKey, vel);
                continue;
            }
            if (got == Art::Auto) continue;   // a choke your kit doesn't have
            hasRoll |= got == Art::Roll;
            note(n.start, n.len, yours >= 0 && (got == Art::Hit || percOut) ? yours : map->value[(size_t) got], vel);   // a percussion instrument's three keys are yours whatever the articulation (its third is the roll)
            continue;
        }
        // 1.3.1: timpani, glockenspiel, harp. Notes with no articulation of their own play the library's normal one
        // (after a roll, the hits come back); a roll (or the harp's bisbigliando) your library doesn't have is written
        // as fast strokes, growing with the dynamics like a player's
        const bool tuned = (!isDrum(p) && (p == Ti || p == Gl || p == Hp || fam == Family::Percussion)) || percOut;
        if (tuned && (a == Art::Roll || a == Art::Bisbigliando) && !(map && map->by != SwitchBy::None && fallbackArt(*map, a) == a)) {
            const double spb = 60.0 / std::max(20.0, doc.song.bpm);
            double step = 0.065 / spb;   // about 15 strokes a second
            { double best = 1e9, pick = 0.125; for (double g : {0.25, 1.0 / 6, 0.125, 1.0 / 12, 0.0625}) if (std::abs(g - step) < best) { best = std::abs(g - step); pick = g; } step = pick; }
            if (map && map->by != SwitchBy::None && current != Art::Hit && map->value[(size_t) Art::Hit] >= 0) { switchEvents(*map, Art::Hit, std::max(0.0, n.start - 1.0 / 128), sc.events); ++sc.switches; current = Art::Hit; }
            level(n, false, n.start - 1.0 / 128, chan);
            int k = 0;
            for (double t = n.start; t < n.start + n.len - 1e-6; t += step, ++k) {
                const float dyn = doc.expr.on ? dynamicsAt(doc, A, p, t) : 0.6f;
                const int v = std::clamp((int) std::lround(n.vel * (0.5 + 0.5 * dyn) + ((k & 1) ? -4 : 3)), 1, velCap);   // two hands, a little uneven
                Event e; e.kind = (uint8_t) EvKind::Note; e.start = t; e.len = step * 0.9; e.data1 = (uint8_t) std::clamp(n.pitch, 0, 127); e.data2 = (uint8_t) v; e.chan = (uint8_t) chan;
                sc.events.push_back(e);
            }
            continue;
        }
        if (tuned && a == Art::Flam && !(map && map->by != SwitchBy::None && fallbackArt(*map, a) == a)) {   // a grace stroke just before
            Event g; g.kind = (uint8_t) EvKind::Note; g.start = std::max(0.0, n.start - 0.045); g.len = 0.04; g.data1 = (uint8_t) std::clamp(n.pitch, 0, 127);
            g.data2 = (uint8_t) std::clamp(n.vel * 6 / 10, 1, 127); g.chan = (uint8_t) chan; sc.events.push_back(g);
            a = map && map->by != SwitchBy::None && map->value[(size_t) Art::Hit] >= 0 ? Art::Hit : Art::Auto;
        }
        if (tuned && a == Art::Auto && map && map->by != SwitchBy::None && map->value[(size_t) Art::Hit] >= 0) a = Art::Hit;
        if (map && !n.exact && (fam == Family::Brass || fam == Family::Woodwind || fam == Family::Strings)) {
            if (const ShapeMark* m = shapeAt(A, p, n.start + 1e-4); m && std::abs(m->start - n.start) < 0.06) {
                if (m->kind == Shape::Sfz && map->value[(size_t) Art::Sfz] >= 0) a = Art::Sfz;
                else if (m->kind == Shape::Sfz && fam != Family::Strings && map->value[(size_t) Art::Marcato] >= 0) a = Art::Marcato;
                else if (m->kind == Shape::FpCresc && ownFp) a = Art::Fp;
            }
        }
        // 1.2: several notes at once on this part (a chord): a library whose legato is a switch on the
        // sustain slot needs it OFF to play them (legato is one note at a time); auto-divisi turns ON
        bool together = false;
        {
            const size_t i = (size_t) (&n - notes.data());
            for (size_t j = i; j-- > 0 && !together;) { if (notes[j].start < n.start - 0.02) break; together = true; }
            for (size_t j = i + 1; j < notes.size() && !together; ++j) { if (notes[j].start > n.start + 0.02) break; together = true; }
        }
        // 1.11: a chord on a legato part plays sustain: by the library's own sustain key when it has one (its legato CC otherwise)
        if (map && together && a == Art::Legato && legatoBySwitch(*map)) a = Art::Sustain;
        const Art wanted = a;
        if (map && a != Art::Auto) a = fallbackArt(*map, a);
        const Art used = a;
        // ---- velocity: legato notes keep your sketch's (it picks the transition), short notes carry the loudness
        // (1.2: a library whose legato is a switch on the sustain slot plays legato too)
        const bool byCC = map && legatoByCC(*map);
        const bool legato = (used == Art::Legato || (byCC && wanted == Art::Legato)) && !together;
        const bool shortArt = used == Art::Staccato || used == Art::Spiccato || used == Art::Pizzicato || used == Art::Marcato;
        const double secPerBeat = 60.0 / std::max(20.0, doc.song.bpm);
        const bool connected = prevN != nullptr && n.start > prevN->start + 1e-3 && (n.start - (prevN->start + prevN->len)) * secPerBeat < 0.08;
        // your own notes (woodwinds, brass, strings, with "I write legato notes early"): legato only where you
        // overlap them, and nothing is stretched; Batuta's own lines: a tiny gap still joins
        const bool yours = n.fromSketch && doc.plan.earlyLegato > 0 && (fam == Family::Woodwind || fam == Family::Brass || fam == Family::Strings);
        const bool overlapping = prevN != nullptr && n.start > prevN->start + 1e-3 && n.start < prevN->start + prevN->len - 1e-4;
        // 1.17: a legato you chose joins the line where the notes nearly touch (1.18: a gap of a 16th at most; a breath stays a breath)
        const bool chosenLeg = n.artUser && wanted == Art::Legato && prevN != nullptr && n.start > prevN->start + 1e-3 && n.start - (prevN->start + prevN->len) <= 0.26;
        const bool transition = legato && prevLegato && (yours ? (overlapping || chosenLeg) : (connected || chosenLeg));
        int vel = n.vel;
        if (n.exact) {}   // as it is: your velocity
        else if (legato && n.srcVel >= 0 && (map == nullptr || map->legatoVelFromSketch)) vel = n.srcVel;
        else if (shortArt && doc.expr.on && (map == nullptr || map->shortsByVelocity)) vel = (int) std::lround(26 + 100 * dynamicsAt(doc, A, p, n.start + 0.02) + (n.vel - 90) * 0.4);
        else if (doc.expr.on && doc.expr.parts[(size_t) p].velocity) vel = (int) std::lround(vel * (0.72 + 0.56 * dynamicsAt(doc, A, p, n.start + 0.02)));
        if (together && (fam == Family::Brass || fam == Family::Woodwind || fam == Family::Strings)) {
            // 1.83.11: one section playing two or three notes at once is a divisi (the players split), not twice as loud: each note
            // a little softer, so a chord in the violas sounds as loud as their single note (your report of 20:34: louder there)
            const size_t i = (size_t) (&n - notes.data());
            int many = 1;
            for (size_t j = i; j-- > 0;) { if (notes[j].start < n.start - 0.03) break; if (notes[j].pitch != n.pitch) ++many; }
            for (size_t j = i + 1; j < notes.size(); ++j) { if (notes[j].start > n.start + 0.03) break; if (notes[j].pitch != n.pitch) ++many; }
            if (many > 1 && !std::getenv("BATUTA_NODIVISI")) vel = (int) std::lround(vel * (many == 2 ? 0.86 : many == 3 ? 0.80 : 0.76));
        }
        vel = std::clamp(vel, 1, 127);
        if (velCap < 127) {   // pianos (and outputs you limit): the top is eased in, then capped
            const int knee = velCap * 3 / 4;
            if (vel > knee) vel = knee + (vel - knee) * (velCap - knee) / std::max(1, 127 - knee);
            vel = std::clamp(vel, 1, velCap);
        }
        // ---- timing: sent a little early so the library sounds on time
        int ms = 0;
        // your notes on woodwinds, brass and strings are already where you want them (you write legato early): kept
        const bool yourTiming = n.fromSketch && doc.plan.earlyLegato > 0 && (fam == Family::Woodwind || fam == Family::Brass || fam == Family::Strings);
        if (map != nullptr && used != Art::Auto && !yourTiming) {
            if (transition && !map->legatoZones.empty()) { ms = map->legatoZones.back().earlyMs; for (auto& z : map->legatoZones) if (vel <= z.upTo) { ms = z.earlyMs; break; } }
            else if (transition) ms = map->earlyMs[(size_t) Art::Legato];
            else if (legato) ms = map->firstEarlyMs >= 0 ? map->firstEarlyMs : map->earlyMs[(size_t) Art::Sustain];
            else ms = map->earlyMs[(size_t) used];
        }
        double human = 0;
        if (hm > 0 && !n.exact) {
            const uint32_t onset = (uint32_t) std::lround(n.start * 96) * 2654435761u + (uint32_t) p * 40503u;   // a chord's notes move together
            human = hm * (11.0 * h01(onset) + 2.0 * h01(onset ^ ((uint32_t) n.pitch * 97u)) + lag);
            if (!(legato && n.srcVel >= 0)) vel = std::clamp(vel + (int) std::lround(hm * 7.0 * h01(onset * 31u + (uint32_t) n.pitch)), 1, velCap);   // legato velocity picks the transition: kept
        }
        const double early = (ms - human) / 1000.0 / secPerBeat;
        const double st = std::max(0.0, n.start - early);
        if (map && used != Art::Auto) {
            if (map->by == SwitchBy::Channel) chan = std::clamp(map->value[(size_t) used], 0, 15);
            else if (used != current) { switchEvents(*map, used, std::max(0.0, st - 1.0 / 128), sc.events); ++sc.switches; current = used; }
        }
        level(n, shortArt, st - 1.0 / 128, chan);
        // 1.2: the library's own controls, by CC: legato on / off, the legato's speed, auto-divisi
        if (map) {
            auto ctl = [&] (int cc, int v, int& cur, int minStep) {
                if (cc < 0 || (cur >= 0 && std::abs(v - cur) < minStep)) return;
                Event e; e.kind = (uint8_t) EvKind::CC; e.start = std::max(0.0, st - 1.0 / 128); e.data1 = (uint8_t) std::clamp(cc, 0, 127); e.data2 = (uint8_t) std::clamp(v, 0, 127); e.chan = (uint8_t) chan;
                sc.events.push_back(e); cur = v;
            };
            if (byCC) ctl(map->legatoCC, legato ? map->legatoOn : map->legatoOff, curLegatoCtl, 1);   // 1.11: only where one key serves both
            if (legato && map->speedCC >= 0) {   // how fast the line moves into this note: quick runs fast, long lines slow
                const double pace = (transition && prevN != nullptr ? n.start - prevN->start : n.len) * secPerBeat;
                const double fast = std::clamp((0.6 - pace) / 0.45, 0.0, 1.0);
                ctl(map->speedCC, (int) std::lround(map->speedSlow + (map->speedFast - map->speedSlow) * fast), curSpeedCtl, 6);
            }
            if (map->divisiCC >= 0) {
                const bool chord = map->divisiMode == 1 || (map->divisiMode == 0 && together);   // Batuta decides: on where this part plays chords, off for lines
                ctl(map->divisiCC, chord ? map->divisiOn : map->divisiOff, curDivisiCtl, 1);
            }
        }
        // 1.53: the Mixer's flourish fader moves the flourish's notes too (softer, and silent at the bottom): its volume
        // (CC7) alone did nothing in the libraries that don't listen to CC7
        if (n.flourish) {
            const float fdb = flourishDbOf(n);   // 1.83: with the section's Flourish fader
            if (fdb < 0) {
                if (fdb <= -59.0f) continue;
                vel = std::clamp((int) std::lround(vel * std::pow(10.0, fdb / 40.0)), 1, 127);
            }
        }
        // ---- legato: the previous note overlaps this one so the library hears the connection
        if (transition && prevEv >= 0 && (!yours || chosenLeg)) {
            auto& pe = sc.events[(size_t) prevEv];
            const double ov = (map ? map->overlapMs : 40) / 1000.0 / secPerBeat;
            if (pe.start + pe.len < st + ov) pe.len = st + ov - pe.start;
        }
        int pitch = n.pitch;
        if (isDrum(p) && !percOut) { const auto& h = part(p).hits; for (int k = 0; k < 3; ++k) if (h[(size_t) k] == n.pitch && out.drumNotes[(size_t) k] >= 0) { pitch = out.drumNotes[(size_t) k]; break; } }
        Event e; e.kind = (uint8_t) EvKind::Note; e.start = st; e.len = n.len + (n.start - st); e.data1 = (uint8_t) std::clamp(pitch, 0, 127); e.chan = (uint8_t) chan;
        e.data2 = (uint8_t) vel;
        sc.events.push_back(e);
        // a chord's other notes start together: only the line moves on
        if (prevN == nullptr || n.start > prevN->start + 1e-3 || n.pitch > prevN->pitch) { prevN = &n; prevEv = (int) sc.events.size() - 1; prevLegato = legato; }
    }
    {   // 1.23: the Mixer's pan, at the start of the song (Drag MIDI has it too)
        const int pv = out0.perc < 0 && out0.part >= 0 && out0.part < kParts ? doc.plan.pan[(size_t) out0.part] : -1;
        if (pv >= 0 && !notes.empty()) { Event e; e.kind = (uint8_t) EvKind::CC; e.start = 0; e.data1 = 10; e.data2 = (uint8_t) std::clamp(pv, 0, 127); sc.events.push_back(e); }
    }
    // dynamics: CC1 and / or CC11 when the value changes, on a 1/32 grid
    if (doc.expr.on && !notes.empty() && (!isDrum(p) || hasRoll)) {
        const double len = doc.song.length();
        // 1.22: on a 1/32 grid. Your drawing (the Lights curve, your wheel) goes out exactly; Batuta's own shaping on top
        // (each section's level, the phrase, the shapes) is smoothed with a bell over about a beat each side, so it
        // glides. Before 1.22 everything was smoothed, and a pop drawn on one note spread over the bar
        const double step = 1.0 / 32;
        const int N = std::max(1, (int) std::ceil(len / step));
        static std::vector<float> kernel = [] { std::vector<float> k; const double sig = 16; float sum = 0; for (int i = -48; i <= 48; ++i) { k.push_back((float) std::exp(-0.5 * i * i / (sig * sig))); sum += k.back(); } for (auto& x : k) x /= sum; return k; }();
        const int K = (int) kernel.size() / 2;
        std::vector<char> mine((size_t) N, 0);
        for (int i = 0; i < N; ++i) { const BarEdit* e = doc.plan.editAt(p, doc.song.barAt(i * step + 1e-9)); mine[(size_t) i] = e && !e->cc.empty(); }
        for (int k = 0; k < 2; ++k) {
            const int cc = k == 0 ? 1 : 11;
            if ((cc == 1 && doc.expr.ccMode == 1) || (cc == 11 && doc.expr.ccMode == 0)) continue;
            const bool asCC11 = cc == 11 && doc.expr.ccMode == 2;   // with CC11 alone, it carries the shapes
            std::vector<float> raw((size_t) N), out((size_t) N), drawn((size_t) N);
            const int skip = (ownSfz ? 1 : 0) | (ownFp ? 2 : 0);
            // 1.4: a percussion instrument plays now and then: its curve only around its notes (much quicker)
            std::vector<char> near;
            if (percOut) { near.assign((size_t) N, 0); for (auto& n : notes) { const int a0 = std::max(0, (int) ((n.start - 2.5) / step)), a1 = std::min(N - 1, (int) ((n.start + n.len + 2.5) / step)); for (int i = a0; i <= a1; ++i) near[(size_t) i] = 1; } }
            for (int i = 0; i < N; ++i) {
                if (near.empty() || near[(size_t) i]) raw[(size_t) i] = dynamicsRaw(doc, A, p, i * step, asCC11, skip, &drawn[(size_t) i]);
                else { raw[(size_t) i] = i > 0 ? raw[(size_t) i - 1] : 0.5f; drawn[(size_t) i] = i > 0 ? drawn[(size_t) i - 1] : 0.5f; }
            }
            for (int i = 0; i < N; ++i) {
                if (!near.empty() && !near[(size_t) i]) { out[(size_t) i] = i > 0 ? out[(size_t) i - 1] : raw[(size_t) i]; continue; }
                if (mine[(size_t) i] && !asCC11) { out[(size_t) i] = raw[(size_t) i]; continue; }
                float s = 0, ws = 0;   // Batuta's own part, smoothed; your drawing, exact
                for (int j = -K; j <= K; ++j) { const int q = i + j; if (q < 0 || q >= N) continue; const float w = kernel[(size_t) (j + K)]; s += w * (raw[(size_t) q] - drawn[(size_t) q]); ws += w; }
                out[(size_t) i] = std::clamp(drawn[(size_t) i] + s / ws, 0.0f, 1.0f);
            }
            // the library's useful range (calibration), its loudness, and the balance between families
            const int lo = out0.calSet ? out0.ccLow : map ? map->ccLow : 0, hi = out0.calSet ? out0.ccHigh : map ? map->ccHigh : 127;
            const float trim = (out0.calSet ? out0.trim : map ? map->trim : 0.0f)
                             + (doc.plan.autoBalance ? (p == Hn ? -0.04f : fam == Family::Brass ? -0.07f : fam == Family::Woodwind ? 0.03f : fam == Family::Percussion ? -0.03f : 0.0f) : 0.0f);
            int last = -1;
            for (int i = 0; i < N; ++i) {
                float x = std::clamp(out[(size_t) i] + trim, 0.0f, 1.0f);
                if ((cc == 1 || asCC11 || (cc == 11 && doc.expr.ccMode == 1)) && p >= 0 && p < kParts && !extraOut) {   // 1.82.9: also when the dynamics go out on CC11 only   // 1.9.9: the range you set for it in this section (Sections > its card > Mod wheel)
                    const int si = sectionAt(doc.plan, doc.song.barAt(i * step + 1e-9));
                    if (si >= 0 && si < (int) doc.plan.sections.size()) { const Cell& u = doc.plan.sections[(size_t) si].cells[(size_t) p]; if (u.wheelSet()) x = (u.wheelLo + (u.wheelHi - u.wheelLo) * x) / 100.0f; }
                }
                const int v = std::clamp((int) std::lround(lo + (hi - lo) * x), 0, 127);
                if (v == last) continue;
                last = v;
                Event e; e.kind = (uint8_t) EvKind::CC; e.start = i * step; e.data1 = (uint8_t) cc; e.data2 = (uint8_t) v;
                sc.events.push_back(e);
            }
        }
    }
    // 1.82: the volume you drew (CC7), only for an instrument where you drew it (elsewhere 100, the fader's own place)
    if (p >= 0 && p < kParts && !extraOut && !notes.empty() && hasVolume(doc, p)) {
        const double step = 1.0 / 32, len = doc.song.length();
        int last = -1;
        for (double b = 0; b < len; b += step) {
            const int v = std::clamp((int) std::lround(volumeAt(doc, p, b) * 127.0f), 0, 127);
            if (v == last) continue;
            last = v;
            Event e; e.kind = (uint8_t) EvKind::CC; e.start = b; e.data1 = 7; e.data2 = (uint8_t) v; sc.events.push_back(e);
        }
    }
    // pianos: the sustain pedal (CC64), lifted and pressed again at each chord change (1.29: or as you drew it)
    if (isPiano(p) && !notes.empty()) {
        double lastUp = -1;
        for (auto& [a, b] : pianoPedal(doc, A, p)) {
            Event up; up.kind = (uint8_t) EvKind::CC; up.data1 = 64; up.data2 = 0;
            if (lastUp < 0 || a - lastUp > 0.08) { up.start = std::max(0.0, a - 0.06); sc.events.push_back(up); }   // a clean start
            Event dn = up; dn.data2 = 127; dn.start = a; sc.events.push_back(dn);
            up.start = b; sc.events.push_back(up); lastUp = b;
        }
    }
    // the track's timing: yours, or the library's; plus the global one (exported MIDI has it too)
    {
        const int tms = (out.timingSet ? out.timingMs : map ? map->trackMs : 0) + doc.plan.timingMs;
        if (tms != 0) { const double sh = tms / 1000.0 / spbAll; for (auto& e : sc.events) e.start = std::max(0.0, e.start + sh); }
    }
    // in time order; at the same time, switches and controllers before the notes
    std::stable_sort(sc.events.begin(), sc.events.end(), [] (const Event& a, const Event& b) {
        if (std::abs(a.start - b.start) > 1e-9) return a.start < b.start;
        return (a.kind != (uint8_t) EvKind::Note) > (b.kind != (uint8_t) EvKind::Note);
    });
    if (out0.rangeSet()) for (auto& e : sc.events) if (e.kind == (uint8_t) EvKind::Note && !e.sw) e.data1 = (uint8_t) out0.fitNote(e.data1);   // 1.15: the library's own keys
    return sc;
}

// ---------------------------------------------------------------- ready-made maps
// Key switch numbers are MIDI notes. In Logic and Kontakt, C0 = 24 and C3 = 60.
static ArtMap ks(const char* id, const char* company, const char* lib, const char* inst, std::initializer_list<std::pair<Art, int>> v, const char* note) {
    ArtMap m; m.id = id; m.company = company; m.library = lib; m.instrument = inst; m.by = SwitchBy::KeySwitch; m.note = note;
    for (auto& [a, n] : v) m.value[(size_t) a] = n;
    return m;
}
std::vector<ArtMap> presetMaps() {
    std::vector<ArtMap> m;
    const char* ssNote = "Symphony Series sets key switches from C0 upwards in the order of the articulation slots. Press TEST IT to check, or LEARN to change one.";
    // Native Instruments Symphony Series (and Symphony Essentials)
    m.push_back(ks("ni-ss-strings", "Native Instruments", "Symphony Series", "String Ensemble (violins, violas, cellos, basses)",
                   {{Art::Legato, 24}, {Art::Sustain, 25}, {Art::Tremolo, 26}, {Art::Trill, 27}, {Art::Marcato, 28}, {Art::Spiccato, 29}, {Art::Staccato, 30}, {Art::Pizzicato, 31}}, ssNote));
    m.push_back(ks("ni-ss-brass", "Native Instruments", "Symphony Series", "Brass Ensemble (horns, trumpets, trombones, tuba)",
                   {{Art::Legato, 24}, {Art::Sustain, 25}, {Art::Marcato, 26}, {Art::Staccato, 27}, {Art::Trill, 28}}, ssNote));
    m.push_back(ks("ni-ss-woodwinds", "Native Instruments", "Symphony Series", "Woodwind Ensemble (flutes, oboes, clarinets, bassoons)",
                   {{Art::Legato, 24}, {Art::Sustain, 25}, {Art::Staccato, 26}, {Art::Marcato, 27}, {Art::Trill, 28}}, ssNote));
    m.push_back(ks("ni-ss-percussion", "Native Instruments", "Symphony Series", "Percussion (timpani, glockenspiel, harp)", {}, "Plays plain notes: no articulations to switch."));
    m.back().by = SwitchBy::None;
    // Spitfire: UACC on CC32 (values from Spitfire's UACC specification)
    {
        ArtMap u; u.id = "spitfire-uacc"; u.company = "Spitfire Audio"; u.library = "UACC: Albion ONE to V, Symphonic, Chamber, Studio series, Spitfire Symphony Orchestra (Kontakt)"; u.instrument = "Any patch with its articulations locked to UACC";
        u.by = SwitchBy::CC; u.cc = 32;
        u.value[(size_t) Art::Sustain] = 1; u.value[(size_t) Art::Legato] = 20; u.value[(size_t) Art::Tremolo] = 11; u.value[(size_t) Art::Trill] = 70;
        u.value[(size_t) Art::Staccato] = 40; u.value[(size_t) Art::Spiccato] = 42; u.value[(size_t) Art::Marcato] = 52; u.value[(size_t) Art::Pizzicato] = 56;
        u.legatoZones = {{19, 0, "portamento"}, {79, 0, "slurred"}, {127, 0, "bowed"}};
        u.note = "In Kontakt, open the patch's expert view, click the padlock and choose Lock to UACC (CC32). Legato speed by velocity: 1-19 portamento, 20-79 slurred, 80-127 bowed. Set the timing by ear.";
        u.checked = "UACC values: Spitfire's UACC specification. Legato velocities: Spitfire performance legato.";
        m.push_back(u);
    }
    // Cinematic Studio Series: timing and legato speeds from the developer's recommended delays
    {
        // 1.74: CC58, the switch Cinematic Studio's manuals give for every articulation (works from any point in the song).
        // The values are the middle of each range in the manual's table; legato on (76-80) / off (81-85) goes right after.
        ArtMap c; c.id = "css-strings"; c.company = "Cinematic Studio Series"; c.library = "Cinematic Studio Strings"; c.instrument = "Any section (Cinematic Studio Solo Strings too)";
        c.by = SwitchBy::CC; c.cc = 58;
        auto set = [] (ArtMap& x, Art a, int v, int v2 = -1) { x.value[(size_t) a] = v; x.value2[(size_t) a] = v2; };
        set(c, Art::Sustain, 3, 83); set(c, Art::Legato, 3, 78);           // 0-5 Sustain (low latency legato), legato off / on
        set(c, Art::Spiccato, 13); set(c, Art::Staccatissimo, 18); set(c, Art::Staccato, 23); set(c, Art::Sfz, 28);
        set(c, Art::Pizzicato, 33); set(c, Art::Bartok, 38); set(c, Art::ColLegno, 43);
        set(c, Art::Trill, 48); set(c, Art::TrillWhole, 48);                 // 46-50 Trills (the interval you write picks half or whole)
        set(c, Art::Harmonics, 53, 83); set(c, Art::Tremolo, 58, 83); set(c, Art::Marcato, 68, 83);   // 66-70 Marcato without overlay
        c.legatoZones = {{19, 333, "portamento"}, {64, 333, "slow"}, {100, 250, "medium"}, {127, 100, "fast"}};
        c.firstEarlyMs = 60;
        for (Art a : {Art::Sustain, Art::Staccato, Art::Spiccato, Art::Marcato, Art::Pizzicato, Art::Tremolo, Art::Trill}) c.earlyMs[(size_t) a] = 60;
        c.note = "CC58 (Cinematic Studio's own articulation CC; keep it at 58 in the Config page). Legato by velocity: 1-19 portamento, 20-64 slow, 65-100 medium, 101-127 fast, sent early (333 / 250 / 100 ms).";
        c.checked = "Cinematic Studio Strings manual: the Key Switch CC table (CC58) and the recommended delays.";
        m.push_back(c);
        ArtMap b = c; b.id = "csb-brass"; b.library = "Cinematic Studio Brass"; b.instrument = "Any patch"; b.value.fill(-1); b.value2.fill(-1); b.earlyMs.fill(0);
        set(b, Art::Sustain, 5, 83); set(b, Art::Legato, 5, 78);           // 0-10 Sustain, legato off / on
        set(b, Art::Repetitions, 13); set(b, Art::Staccatissimo, 18); set(b, Art::Staccato, 23); set(b, Art::Sfz, 28);
        set(b, Art::Rip, 43); set(b, Art::Trill, 48); set(b, Art::TrillWhole, 48); set(b, Art::Flutter, 53);
        set(b, Art::Sordino, 58, 83);                                        // 56-60 Muted long notes
        set(b, Art::Marcato, 68, 83);                                        // 66-70 Marcato without overlay
        b.legatoZones = {{64, 230, "slow"}, {100, 230, "medium"}, {127, 100, "fast"}}; b.firstEarlyMs = 100;
        for (Art a : {Art::Staccatissimo, Art::Staccato, Art::Sfz, Art::Repetitions}) b.earlyMs[(size_t) a] = 60;   // 1.83.9
        b.note = "CC58 (Cinematic Studio's own articulation CC). Legato sent early by speed (230 / 230 / 100 ms; trumpets: 180 for slow and medium).";
        b.checked = "Cinematic Studio Brass manual: the Key Switch CC table (CC58) and the recommended delays.";
        m.push_back(b);
        ArtMap w; w.id = "csw-woodwinds"; w.company = "Cinematic Studio Series"; w.library = "Cinematic Studio Woodwinds"; w.instrument = "Any patch (keyswitch mode)";
        w.by = SwitchBy::CC; w.cc = 58;   // 1.83.9: the manual's Key Switch CC table
        set(w, Art::Sustain, 8, 83); set(w, Art::Legato, 8, 78);           // 6-10 Sustain (expressive legato), legato off (81-85) / on (76-80)
        set(w, Art::Repetitions, 13); set(w, Art::Staccatissimo, 18); set(w, Art::Staccato, 23); set(w, Art::Spiccato, 18); set(w, Art::Sfz, 28);
        set(w, Art::Trill, 48); set(w, Art::TrillWhole, 48); set(w, Art::Flutter, 53);   // 46-50 Trills, 51-55 Flutter tongue (flutes only)
        set(w, Art::Marcato, 68, 83);                                        // 66-70 Marcato without overlay
        w.legatoZones = {{64, 220, "slow"}, {100, 130, "medium"}, {127, 90, "fast"}}; w.firstEarlyMs = 90;
        for (Art a : {Art::Staccatissimo, Art::Staccato, Art::Spiccato, Art::Sfz, Art::Repetitions}) w.earlyMs[(size_t) a] = 60;
        w.note = "CC58 (Cinematic Studio's own articulation CC; keep it at 58 in the Config page). Expressive legato by velocity: 0-64 slow, 65-100 medium, 101-127 fast, sent early (220 / 130 / 90 ms); short notes 60 ms early.";
        w.checked = "Cinematic Studio Woodwinds manual: the Key Switch CC table (CC58), the legato delays and the short-note delay (60 ms).";
        m.push_back(w);
    }
    // Apple: Logic's own Studio Strings (default key switches from Apple's Logic Pro guide)
    m.push_back(ks("apple-studio-strings", "Apple", "Logic Studio Strings", "Studio Strings (keyswitch mapping)",
                   {{Art::Sustain, 24}, {Art::Legato, 24}, {Art::Tremolo, 25}, {Art::Marcato, 26}, {Art::Spiccato, 29}, {Art::Staccato, 30}, {Art::Pizzicato, 31}, {Art::Trill, 32}},
                   "Logic's Studio Strings: C0 sustain, C#0 tremolo, D0 accented, F0 spiccato, F#0 staccato, G0 pizzicato, G#0 trill."));
    m.back().checked = "Apple's Logic Pro guide: Studio Strings keyswitch mapping.";
    // 1.86: Logic's own Studio Horns (brass and saxes). Only what sections and lead instruments both have, so it works on either:
    // the marcato is Expressive Short, the fall is Fall Medium, the trill is Shake (horns) / Trill (saxes)
    m.push_back(ks("apple-studio-horns", "Apple", "Logic Studio Horns", "Studio Horns (sections and lead instruments)",
                   {{Art::Sustain, 24}, {Art::Legato, 24}, {Art::Staccato, 29}, {Art::Spiccato, 29}, {Art::Staccatissimo, 29}, {Art::Marcato, 28},
                    {Art::Swell, 26}, {Art::Fall, 33}, {Art::Trill, 38}, {Art::TrillWhole, 38}},
                   "Logic's Studio Horns: C0 sustain, D0 expressive medium (swell), E0 expressive short (accent), F0 staccato, A0 fall, D1 shake or trill. If a switch doesn't respond, turn on MIDI Remote in Studio Horns' Articulation settings."));
    m.back().checked = "Apple's Logic Pro guide: Studio Horns keyswitch mapping (MIDI 24 to 38).";
    // 1.86: Vienna Symphonic Library, Synchron Player. Articulation key switches start at C1 in VSL's naming (middle C = C4),
    // which is MIDI 24, or C6 (MIDI 84) for double basses, bassoons, contrabassoon and tuba. The order is each preset's own,
    // so these are a starting point: LEARN once and save it as your map.
    {
        const char* vslNote = "Vienna Synchron Player presets put their articulation key switches from C1 (VSL's names, middle C = C4), or C6 for low instruments, in the order the player shows. Press TEST IT, then LEARN each articulation once and save it as your map.";
        m.push_back(ks("vsl-synchron", "Vienna Symphonic Library", "Synchron Player", "Any preset (key switches from VSL's C1)",
                       {{Art::Legato, 24}, {Art::Sustain, 25}, {Art::Staccato, 26}, {Art::Spiccato, 27}, {Art::Marcato, 28}, {Art::Pizzicato, 29}, {Art::Tremolo, 30}, {Art::Trill, 31}}, vslNote));
        m.back().checked = "VSL's library documents: articulation key switches start at C1 (C6 for low instruments) with middle C = C4.";
        m.push_back(ks("vsl-synchron-low", "Vienna Symphonic Library", "Synchron Player", "Low instruments (key switches from VSL's C6)",
                       {{Art::Legato, 84}, {Art::Sustain, 85}, {Art::Staccato, 86}, {Art::Spiccato, 87}, {Art::Marcato, 88}, {Art::Pizzicato, 89}, {Art::Tremolo, 90}, {Art::Trill, 91}}, vslNote));
        m.back().checked = "VSL's library documents: articulation key switches start at C6 for double basses and bassoons, with middle C = C4.";
    }
    // generic key switch layouts
    m.push_back(ks("generic-c0", "Any library", "Key switches from C0", "Legato, sustain, staccato, spiccato, marcato, pizzicato, tremolo, trill",
                   {{Art::Legato, 24}, {Art::Sustain, 25}, {Art::Staccato, 26}, {Art::Spiccato, 27}, {Art::Marcato, 28}, {Art::Pizzicato, 29}, {Art::Tremolo, 30}, {Art::Trill, 31}}, "A starting point: use LEARN to match your library."));
    m.push_back(ks("generic-c-2", "Any library", "Key switches from C-2 (MIDI 0)", "Same order, lowest octave",
                   {{Art::Legato, 0}, {Art::Sustain, 1}, {Art::Staccato, 2}, {Art::Spiccato, 3}, {Art::Marcato, 4}, {Art::Pizzicato, 5}, {Art::Tremolo, 6}, {Art::Trill, 7}}, "A starting point: use LEARN to match your library."));
    {
        ArtMap c; c.id = "generic-channels"; c.company = "Any library"; c.library = "One MIDI channel per articulation"; c.instrument = "Multi with each articulation on its own channel";
        c.by = SwitchBy::Channel;
        for (int a = 0; a < (int) Art::Count; ++a) c.value[(size_t) a] = a;
        c.note = "Legato on channel 1, sustain on 2, staccato on 3 and so on.";
        m.push_back(c);
    }
    // drums: a key per articulation (General MIDI to start with; LEARN your kit's keys)
    auto drums = [&] (const char* id, const char* inst, std::initializer_list<std::pair<Art, int>> v) {
        ArtMap d; d.id = id; d.company = "General MIDI"; d.library = "General MIDI drums"; d.instrument = inst; d.by = SwitchBy::Note;
        for (auto& [a, n] : v) d.value[(size_t) a] = n;
        d.note = "A key for each articulation. For Symphony Series Percussion, open the instrument's Mapping page in Kontakt and LEARN each one. Missing rolls are played as fast hits; missing flams get a grace note.";
        m.push_back(d);
    };
    // Heavyocity (NOVO, FORZO, VENTO): 8 articulation slots on key switches C-1 to G-1 (also F6 to C7).
    // The slots can be rearranged in the instrument, so the order below is the factory order as far as
    // the documentation shows: press TEST IT to check, LEARN to fix.
    {
        const char* hvNote = "Heavyocity's Traditional patches: 8 slots on C-1 to G-1 (and F6 to C7). The slot order can differ per patch: press TEST IT to check, LEARN to fix. Dynamics: the mod wheel.";
        m.push_back(ks("heavyocity-novo", "Heavyocity", "NOVO Modern Strings (Traditional)", "Low / High Ensemble",
                       {{Art::Sustain, 12}, {Art::Staccato, 13}, {Art::Marcato, 14}, {Art::Spiccato, 15}, {Art::Pizzicato, 16}, {Art::Legato, 17}, {Art::Tremolo, 18}}, hvNote));
        m.back().checked = "Key switch area: Heavyocity's Traditional engine (C-1 to G-1, F6 to C7). Slot order: reviews, not the manual.";
        m.back().earlyMs[(size_t) Art::Legato] = 30; m.back().earlyMs[(size_t) Art::Spiccato] = 20; m.back().earlyMs[(size_t) Art::Staccato] = 20; m.back().earlyMs[(size_t) Art::Sustain] = 30;   // 1.83.9
        // 1.83.9: the section instruments (Violin, Viola, Cello, Bass): the five articulations the manual lists for each, in its order
        m.push_back(ks("heavyocity-novo-sections", "Heavyocity", "NOVO Modern Strings (Traditional)", "Violin, Viola, Cello, Bass sections",
                       {{Art::Sustain, 12}, {Art::Legato, 13}, {Art::Tremolo, 14}, {Art::Spiccato, 15}, {Art::Staccato, 15}, {Art::Pizzicato, 16}}, hvNote));
        m.back().checked = "NOVO manual: each section has Long, Legato, Tremolo, Spiccato, Pizzicato, with key switches from C-1 (MIDI 12) and again from F6 (MIDI 101). The key order follows the manual's list: check with TEST IT. Timing: the published track-delay table.";
        m.back().earlyMs[(size_t) Art::Legato] = 30; m.back().earlyMs[(size_t) Art::Spiccato] = 20; m.back().earlyMs[(size_t) Art::Staccato] = 20; m.back().earlyMs[(size_t) Art::Sustain] = 30;
        m.push_back(ks("heavyocity-forzo", "Heavyocity", "FORZO Modern Brass (Traditional)", "Horns, trumpets, trombones, tubas",
                       {{Art::Sustain, 12}, {Art::Staccato, 13}, {Art::Marcato, 14}}, hvNote));
        m.back().checked = "Key switches C-1 to G-1 and F6 to C7: Sound On Sound's FORZO review. FORZO has no legato. Slot order: check.";
        m.back().earlyMs[(size_t) Art::Staccato] = 20; m.back().earlyMs[(size_t) Art::Sustain] = 10;   // 1.83.9: the published track-delay table
        m.push_back(ks("heavyocity-vento", "Heavyocity", "VENTO Modern Woodwinds (Traditional)", "Flutes, clarinets, ensembles",
                       {{Art::Sustain, 12}, {Art::Staccato, 13}}, hvNote));
        m.back().checked = "Key switches at the ends of the range: reviews. Slot order: check.";
    }
    // Orchestral Tools (SINE): key switches follow the order of the articulations in the instrument,
    // from the "KS Area Start" you set in SINE's Options View. These assume KS Area Start = C-2 (MIDI 0)
    // and every articulation loaded, in Orchestral Tools' published order (their helpdesk "Notes" pages).
    {
        struct OT { const char* id; const char* lib; const char* inst; const char* list; };
        static const OT ots[] = {
            {"ot-bs-violins-i", "Berlin Strings (SINE)", "Violins I", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Sustains Blurred|Espressivo Long|Espressivo Short|Portato Long|Portato Short|Portato Blurred|Martele Bold|Staccato|Staccato Blurred|Spiccato|Spiccato Serial|Spiccato Short|Spiccato Blurred|Staccato Bold|Pizzicato|Pizzicato Tremolo|Pizzicato Serial|Doubles|Triples|Tremolo|Tremolo Accented|Tremolo Short|Tremolo Short Decorative|Trills"},
            {"ot-bs-violins-ii", "Berlin Strings (SINE)", "Violins II", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Espressivo Long|Espressivo Short|Portato Long|Portato Short|Martele bold|Staccato|Staccato Bold|Staccato Blurred|Spiccato|Spiccato Serial|Pizzicato|Doubles|Triplets|Tremolo|Tremolo Accented|Tremolo Short|Tremolo Short Decorative|Trills"},
            {"ot-bs-violas", "Berlin Strings (SINE)", "Violas", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Espressivo Long|Espressivo Short|Portato Long|Portato Short|Martele Bold|Staccato|Staccato Bold|Staccato Blurred|Spiccato|Spiccato Serial|Pizzicato|Pizzicato Serial|Tremolo|Tremolo Accented|Tremolo Short|Tremolo Short Decorative|Trills"},
            {"ot-bs-celli", "Berlin Strings (SINE)", "Celli", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Espressivo Long|Espressivo Short|Portato Long|Portato Short|Martele Bold|Staccato|Staccato Blurred|Spiccato|Spiccato Serial|Pizzicato|Tremolo|Tremolo Accented|Tremolo Short|Tremolo Short Decorative|Trills"},
            {"ot-bs-basses", "Berlin Strings (SINE)", "Basses", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Espressivo Long|Espressivo Short|Portato Long|Portato Short|Martele Bold|Staccato|Staccato Bold|Spiccato|Spiccato Serial|Pizzicato|Tremolo|Tremolo Accented|Trills"},
            {"ot-bw-piccolo-flute", "Berlin Woodwinds (SINE)", "Piccolo Flute", "Sustains + Legato|Sustains|Sustains Accented|Marcato Long|Marcato Short|Staccato|Staccato Short|Repetitions 1/16|Repetitions 1/8 Triplet|Trills"},
            {"ot-bw-flute-1", "Berlin Woodwinds (SINE)", "Flute 1", "Sustains + Legato|Sustains|Portato Long|Portato Short|Sforzando|Staccato|Staccato Short|Doubles|Triples|Trills"},
            {"ot-bw-flute-2", "Berlin Woodwinds (SINE)", "Flute 2", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Marcato Long|Portato Long|Marcato Short|Portato Short|Staccato|Staccato Short|Repetitions 1/16|Repetitions 1/8 Triplet|Trills"},
            {"ot-bw-flute-3", "Berlin Woodwinds (SINE)", "Flute 3", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Marcato Long|Portato Long|Marcato Short|Portato Short|Staccato|Staccato Short|Repetitions 1/16|Repetitions 1/8 Triplet|Trills"},
            {"ot-bw-alto-flute", "Berlin Woodwinds (SINE)", "Alto Flute", "Sustains + Legato|Sustains|Sustains Soft|Portato Long|Portato Short|Staccato Short"},
            {"ot-bw-oboe-1", "Berlin Woodwinds (SINE)", "Oboe 1", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Marcato Long|Portato Long|Marcato Short|Portato Short|Staccato|Staccato Short|Repetitions 1/16|Repetitions 1/8 Triplet|Trills"},
            {"ot-bw-oboe-2", "Berlin Woodwinds (SINE)", "Oboe 2", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Marcato Long|Portato Long|Marcato Short|Portato Short|Staccato|Staccato Short|Repetitions 1/16|Repetitions 1/8 Triplet|Trills"},
            {"ot-bw-english-horn", "Berlin Woodwinds (SINE)", "English Horn", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Marcato Long|Portato Long|Marcato Short|Portato Short|Staccato|Staccato Short|Trills"},
            {"ot-bw-clarinet-1", "Berlin Woodwinds (SINE)", "Clarinet 1", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Marcato Long|Portato Long|Marcato Short|Portato Short|Staccato|Staccato Short|Repetitions 1/16|Repetitions 1/8 Triplet|Trills"},
            {"ot-bw-clarinet-2", "Berlin Woodwinds (SINE)", "Clarinet 2", "Sustains + Legato|Sustains|Marcato Long|Marcato Short|Staccato|Staccato Short|Doubles|Triples|Trills"},
            {"ot-bw-bassoon-1", "Berlin Woodwinds (SINE)", "Bassoon 1", "Sustains + Legato|Sustains|Portato Long|Portato Short|Sforzando|Fortepiano|Staccato|Staccato Short|Doubles|Triples|Trills"},
            {"ot-bw-bassoon-2", "Berlin Woodwinds (SINE)", "Bassoon 2", "Sustains + Legato|Sustains|Portato Long|Portato Short|Sforzando|Staccato|Staccato Short|Doubles|Triples|Trills"},
            {"ot-bb-trumpet-1", "Berlin Brass (SINE)", "Trumpet 1", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Marcato Long|Marcato Short|Staccato|Staccato Short|Repetitions 1/16 Phrase|Repetitions 1/16 Continuous|Repetitions Triplet Phrase|Repetitions Triplets Continuous|Fortepiano|Crescendo Long|Crescendo Short|Swells Long|Swells Short|Trills"},
            {"ot-bb-trumpet-2", "Berlin Brass (SINE)", "Trumpet 2", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Sustains Bold|Marcato Long|Marcato Short|Staccato|Staccato Short|Repetitions 1/16 Phrase|Repetitions 1/16 Continuous|Repetitions Triplets Phrase|Repetitions Triplets Continuous|Fortepiano|Crescendo Long|Crescendo Short|Swells Long|Swells Short|Trills"},
            {"ot-bb-trumpet-3", "Berlin Brass (SINE)", "Trumpet 3", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Marcato Long|Marcato Short|Staccato|Staccato Short|Repetitions 1/16 Phrase|Repetitions 1/16 Continuous|Repetitions Triplet Phrase|Repetitions Triplets Continuous|Fortepiano|Crescendo Long|Crescendo Short|Swells Long|Swells Short|Trills"},
            {"ot-bb-trumpet-ensemble", "Berlin Brass (SINE)", "Trumpet Ensemble", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Sustains Bold|Marcato Long|Marcato Short|Staccato|Staccato Short|Repetitions 1/16 Phrase|Repetitions 1/16 Continuous|Repetitions Triplets Phrase|Repetitions Triplets Continuous|Fortepiano|Crescendo Long|Crescendo Short|Swells Long|Swells Short|Trills"},
            {"ot-bb-horns-1-4-and-ensemble", "Berlin Brass (SINE)", "Horns 1-4 and Ensemble", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Sustains Bold|Marcato Long|Marcato Short|Staccato|Staccato Short|Repetitions 1/16 Phrase|Repetitions 1/16 Continuous|Repetitions Triplets Phrase|Repetitions Triplets Continuous|Fortepiano|Crescendo Long|Crescendo Short|Swells Long|Swells Short|Trills"},
            {"ot-bb-trombones-1--2--bass", "Berlin Brass (SINE)", "Trombones 1, 2, Bass", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Sustains Bold|Marcato Long|Marcato Short|Staccato|Staccato Short|Repetitions 1/16 Phrase|Repetitions 1/16 Continuous|Repetitions Triplets Phrase|Repetitions Triplets Continuous|Fortepiano|Crescendo Long|Crescendo Short|Swells Long|Swells Short|Trills"},
            {"ot-bb-trombone-ensemble", "Berlin Brass (SINE)", "Trombone Ensemble", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Marcato Long|Marcato Short|Staccato|Staccato Short|Repetitions 1/16 Phrase|Repetitions 1/16 Continuous|Repetitions Triplet Phrase|Repetitions Triplets Continuous|Fortepiano|Crescendo Long|Crescendo Short|Swells Long|Swells Short|Trills"},
            {"ot-bb-tuba", "Berlin Brass (SINE)", "Tuba", "Sustains + Legato|Sustains|Sustains Soft|Sustains Accented|Marcato Long|Marcato Short|Staccato|Staccato Short|Repetitions 1/16 Phrase|Repetitions 1/16 Continuous|Repetitions Triplet Phrase|Repetitions Triplets Continuous|Fortepiano|Crescendo Long|Crescendo Short|Swells Long|Swells Short|Trills"},
            {"ot-bo-strings", "Berlin Orchestra (SINE)", "Strings: violins, violas, celli, basses (and solos)", "Sustains + Legato|Sustains|Staccato|Spiccato|Pizzicato|Tremolo|Trills"},
            {"ot-bo-woodwinds", "Berlin Orchestra (SINE)", "Woodwinds: flutes, oboes, clarinets, bassoons", "Sustains + Legato|Sustains|Portato|Staccato|Staccato Short|Trills"},
            {"ot-bo-trumpets", "Berlin Orchestra (SINE)", "Trumpets", "Sustains + Legato|Sustains|Marcato Long|Marcato Short|Staccato|Staccato Short"},
            {"ot-bo-horns", "Berlin Orchestra (SINE)", "Horns, trombones, tuba", "Sustains + Legato|Sustains|Marcato Short|Staccato|Staccato Short"},
        };
        for (auto& o : ots) {
            ArtMap mp; mp.id = o.id; mp.company = "Orchestral Tools"; mp.library = o.lib; mp.instrument = o.inst; mp.by = SwitchBy::KeySwitch;
            std::vector<std::string> names; { std::string cur; for (const char* c = o.list; ; ++c) { if (*c == '|' || *c == 0) { names.push_back(cur); cur.clear(); if (*c == 0) break; } else cur += *c; } }
            auto find = [&] (std::initializer_list<const char*> want) { for (const char* w : want) for (size_t i = 0; i < names.size(); ++i) if (names[i] == w) return (int) i; return -1; };
            mp.value[(size_t) Art::Legato] = find({"Sustains + Legato", "Sustains +Legato", "Flute Sustains + Legato"});
            mp.value[(size_t) Art::Sustain] = find({"Sustains"});
            mp.value[(size_t) Art::Marcato] = find({"Marcato Short", "Martele Bold", "Martele bold", "Sustains Accented", "Sforzando"});
            mp.value[(size_t) Art::Staccato] = find({"Staccato", "Portato Short", "Portato"});
            mp.value[(size_t) Art::Spiccato] = find({"Spiccato", "Staccato Short"});
            mp.value[(size_t) Art::Pizzicato] = find({"Pizzicato"});
            mp.value[(size_t) Art::Tremolo] = find({"Tremolo"});
            mp.value[(size_t) Art::Trill] = find({"Trills"});
            mp.value[(size_t) Art::Portato] = find({"Portato Long", "Portato"});   // 1.3.1
            mp.value[(size_t) Art::Repetitions] = find({"Doubles", "Triples", "Triplets", "Repetitions 1/16", "Repetitions 1/16 Phrase", "Repetitions 1/16 Continuous"});
            mp.value[(size_t) Art::Harmonics] = find({"Harmonics"});
            mp.value[(size_t) Art::SulPont] = find({"Sul Pont", "Tremolo Sul Pont", "Sul Ponticello"});
            mp.value[(size_t) Art::ColLegno] = find({"Col Legno", "Col Legno Battuto"});
            mp.value[(size_t) Art::Bartok] = find({"Bartok", "Bartok Pizzicato", "Snap Pizzicato"});
            mp.value[(size_t) Art::Flautando] = find({"Flautando"});
            mp.value[(size_t) Art::Swell] = find({"Swells Long", "Swells", "Crescendo Long"});
            mp.value[(size_t) Art::Flutter] = find({"Flutter", "Flutter Tongue", "Fluttertongue"});
            mp.value[(size_t) Art::Sordino] = find({"Con Sordino", "Sustains Con Sordino"});
            mp.legatoZones = {{30, 0, "soft attack"}, {110, 0, "legato"}, {127, 0, "portamento"}};
            // 1.83.9: how early each articulation is sent (ms), from the published track-delay table. Woodwinds: the SINE
            // numbers. Strings and brass: only the Kontakt versions are measured; the table notes shorts and sustains stay
            // about the same in SINE, so only those are set (SINE's legato differs)
            {
                struct T { const char* id; int leg, shortest, stacc, marc, sus; };
                static const T ts[] = {
                    {"ot-bw-piccolo-flute", 110, 40, 40, 0, 60}, {"ot-bw-flute-1", 125, 40, 40, 0, 60}, {"ot-bw-flute-2", 125, 50, 50, 0, 60}, {"ot-bw-flute-3", 125, 40, 40, 0, 60},
                    {"ot-bw-alto-flute", 100, 40, 40, 0, 60}, {"ot-bw-oboe-1", 125, 30, 30, 0, 60}, {"ot-bw-oboe-2", 125, 30, 30, 0, 60}, {"ot-bw-english-horn", 125, 30, 30, 0, 60},
                    {"ot-bw-clarinet-1", 125, 30, 30, 30, 60}, {"ot-bw-clarinet-2", 125, 40, 40, 40, 60}, {"ot-bw-bassoon-1", 125, 50, 50, 50, 60}, {"ot-bw-bassoon-2", 125, 50, 50, 50, 60},
                    {"ot-bs-violins-i", 0, 30, 30, 0, 0}, {"ot-bs-violins-ii", 0, 40, 40, 0, 0}, {"ot-bs-violas", 0, 30, 30, 0, 0}, {"ot-bs-celli", 0, 30, 30, 0, 0}, {"ot-bs-basses", 0, 40, 50, 0, 0},
                    {"ot-bb-horns-1-4-and-ensemble", 0, 40, 40, 40, 0}, {"ot-bb-trumpet-1", 0, 40, 40, 40, 0}, {"ot-bb-trumpet-2", 0, 40, 40, 40, 0}, {"ot-bb-trumpet-3", 0, 40, 40, 40, 0},
                    {"ot-bb-trumpet-ensemble", 0, 20, 20, 0, 0}, {"ot-bb-trombones-1--2--bass", 0, 40, 0, 0, 0}};
                for (auto& t : ts) if (mp.id == t.id) {
                    mp.earlyMs[(size_t) Art::Legato] = t.leg; mp.earlyMs[(size_t) Art::Spiccato] = t.shortest; mp.earlyMs[(size_t) Art::Staccato] = t.stacc;
                    mp.earlyMs[(size_t) Art::Marcato] = t.marc; mp.earlyMs[(size_t) Art::Sustain] = t.sus;
                    mp.checked += " Timing: the published Virtual Instrument Track Delays table.";
                }
            }
            mp.note = "In SINE: Options View > KS Area Start (High and Low) = C-2, and load every articulation of the instrument. Then the key switches match. High velocity plays portamento, low velocity a soft attack. Press TEST IT to check.";
            mp.checked = "Articulation order: Orchestral Tools' helpdesk Notes. Velocity zones: approximate (match SINE's Patch Settings).";
            m.push_back(mp);
        }
    }
    // 1.73: Spitfire BBC Symphony Orchestra Professional (the dedicated plug-in). Its techniques sit on key switches from C-2
    // (MIDI 0) upwards, in the order the plug-in lists them (Spitfire's help article on Logic articulation sets shows Violins 1:
    // Legato C-2, Long C#-2 ... Spiccato CS G-1); the lists below are the manual's Appendix B, in that order
    {
        struct BB { const char* id; const char* inst; const char* list; };
        static const BB bbs[] = {
            {"bbcso-pro-strings", "Violins 1, Violins 2, Violas, Celli, Basses (sections)", "Legato|Long|Long CS|Long Flautando|Spiccato|Staccato|Pizzicato|Col Legno|Tremolo|Trill Major 2nd|Trill Minor 2nd|Long Sul Tasto|Long Harmonics|Short Harmonics|Bartok Pizzicato|Long Marcato Attack|Tremolo Sul Pont|Tremolo CS|Long Sul Pont|Spiccato CS"},
            {"bbcso-pro-string-leaders", "Violin 1, Violin 2, Viola, Cello, Bass Leader", "Legato|Long|Long CS|Long Flautando|Spiccato|Staccato|Pizzicato|Col Legno|Tremolo|Trill Major 2nd|Trill Minor 2nd|Long Sul Tasto|Long Harmonics|Short Harmonics|Bartok Pizzicato|Marcato"},
            {"bbcso-pro-flute", "Flute, Flutes a3", "Legato|Long|Trill Major 2nd|Trill Minor 2nd|Staccatissimo|Tenuto|Marcato|Long Flutter|Multi-tongue"},
            {"bbcso-pro-piccolo", "Piccolo", "Legato|Long|Trill Major 2nd|Trill Minor 2nd|Staccatissimo|Tenuto|Marcato|Long Flutter|Multi-tongue|Rips|Falls"},
            {"bbcso-pro-oboe", "Oboe, Oboes a3, Cor Anglais", "Legato|Long|Trill Major 2nd|Trill Minor 2nd|Staccatissimo|Tenuto|Marcato|Multi-tongue"},
            {"bbcso-pro-clarinet", "Clarinet, Clarinets a3", "Legato|Long|Trill Major 2nd|Trill Minor 2nd|Staccatissimo|Tenuto|Marcato|Long Flutter|Multi-tongue"},
            {"bbcso-pro-bass-clarinet", "Bass Clarinet, Contrabass Clarinet", "Legato|Long|Trill Major 2nd|Trill Minor 2nd|Staccatissimo|Marcato|Long Flutter"},
            {"bbcso-pro-bassoon", "Bassoon, Bassoons a3", "Legato|Long|Trill Major 2nd|Trill Minor 2nd|Staccatissimo|Tenuto|Marcato|Long Flutter"},
            {"bbcso-pro-contrabassoon", "Contrabassoon", "Legato|Long|Trill Major 2nd|Trill Minor 2nd|Staccatissimo|Marcato|Long Flutter"},
            {"bbcso-pro-horn", "Horn, Horns a4, Trumpet, Trumpets a3", "Legato|Long|Staccatissimo|Marcato|Long Cuivre|Long Sfz|Long Flutter|Multi-tongue|Trill Major 2nd|Trill Minor 2nd|Long (Muted)|Staccatissimo (Muted)|Marcato (Muted)"},
            {"bbcso-pro-trombone", "Tenor Trombone(s), Bass Trombones a2", "Legato|Long|Staccatissimo|Marcato|Long Cuivre|Long Sfz|Long Flutter|Multi-tongue|Long (Muted)|Staccatissimo (Muted)|Marcato (Muted)"},
            {"bbcso-pro-tuba", "Tuba", "Legato|Long|Staccatissimo|Marcato|Long Cuivre|Long Sfz|Long Flutter|Multi-tongue"},
            {"bbcso-pro-timpani", "Timpani", "Hits|Rolls|Hits Soft|Rolls Soft|Hits Hotrods|Long Rolls Hotrods|Hits Damped|Hits Super Damped|Hotrods Hits Damped|Hits Damped Soft"},
        };
        for (auto& o : bbs) {
            ArtMap mp; mp.id = o.id; mp.company = "Spitfire Audio"; mp.library = "BBC Symphony Orchestra Professional"; mp.instrument = o.inst; mp.by = SwitchBy::KeySwitch;
            std::vector<std::string> names; { std::string cur; for (const char* c = o.list; ; ++c) { if (*c == '|' || *c == 0) { names.push_back(cur); cur.clear(); if (*c == 0) break; } else cur += *c; } }
            auto find = [&] (std::initializer_list<const char*> want) { for (const char* w : want) for (size_t i = 0; i < names.size(); ++i) if (names[i] == w) return (int) i; return -1; };
            auto set = [&] (Art a, std::initializer_list<const char*> want) { mp.value[(size_t) a] = find(want); };
            set(Art::Legato, {"Legato"}); set(Art::Sustain, {"Long"});
            set(Art::Staccato, {"Staccato", "Staccatissimo"}); set(Art::Staccatissimo, {"Staccatissimo"}); set(Art::Spiccato, {"Spiccato", "Staccatissimo"});
            set(Art::Marcato, {"Marcato", "Long Marcato Attack"}); set(Art::Pizzicato, {"Pizzicato"}); set(Art::Bartok, {"Bartok Pizzicato"});
            set(Art::Tremolo, {"Tremolo"}); set(Art::Trill, {"Trill Minor 2nd"}); set(Art::TrillWhole, {"Trill Major 2nd"});
            set(Art::Sordino, {"Long CS", "Long (Muted)"}); set(Art::Flautando, {"Long Flautando"}); set(Art::SulTasto, {"Long Sul Tasto"}); set(Art::SulPont, {"Long Sul Pont"});
            set(Art::Harmonics, {"Long Harmonics"}); set(Art::ColLegno, {"Col Legno"}); set(Art::Portato, {"Tenuto"});
            set(Art::Flutter, {"Long Flutter"}); set(Art::Repetitions, {"Multi-tongue"}); set(Art::Sfz, {"Long Sfz"}); set(Art::Stopped, {"Long Cuivre"});
            set(Art::Rip, {"Rips"}); set(Art::Fall, {"Falls"});
            set(Art::Hit, {"Hits"}); set(Art::Roll, {"Rolls"});
            // 1.83.9: how early each technique is sent (ms), from the published track-delay table (users' measurements)
            static const std::map<std::string, std::vector<std::pair<const char*, int>>> bbcMs = {
                {"bbcso-pro-strings", {{"Legato", 120}, {"Long", 100}, {"Long CS", 100}, {"Long Flautando", 120}, {"Spiccato", 40}, {"Staccato", 50}, {"Pizzicato", 40}, {"Col Legno", 40}, {"Tremolo", 30}, {"Trill Major 2nd", 30}, {"Trill Minor 2nd", 30}, {"Long Sul Tasto", 100}, {"Long Sul Pont", 120}}},
                {"bbcso-pro-string-leaders", {{"Legato", 80}, {"Long", 90}, {"Long CS", 90}, {"Long Flautando", 120}, {"Spiccato", 30}, {"Staccato", 50}, {"Pizzicato", 30}, {"Col Legno", 30}, {"Tremolo", 40}, {"Trill Major 2nd", 40}, {"Trill Minor 2nd", 40}, {"Long Sul Tasto", 120}}},
                {"bbcso-pro-flute", {{"Legato", 80}, {"Long", 100}, {"Long Flutter", 40}, {"Staccatissimo", 40}, {"Tenuto", 60}, {"Marcato", 70}, {"Multi-tongue", 60}}},
                {"bbcso-pro-piccolo", {{"Legato", 80}, {"Long", 80}, {"Long Flutter", 20}, {"Trill Major 2nd", 20}, {"Trill Minor 2nd", 20}, {"Staccatissimo", 30}, {"Tenuto", 40}, {"Marcato", 40}, {"Multi-tongue", 60}, {"Rips", 30}, {"Falls", 30}}},
                {"bbcso-pro-oboe", {{"Legato", 80}, {"Long", 30}, {"Staccatissimo", 30}, {"Tenuto", 50}, {"Marcato", 30}, {"Multi-tongue", 30}}},
                {"bbcso-pro-clarinet", {{"Legato", 60}, {"Long", 40}, {"Long Flutter", 80}, {"Staccatissimo", 30}, {"Tenuto", 30}, {"Marcato", 80}, {"Multi-tongue", 20}}},
                {"bbcso-pro-bass-clarinet", {{"Legato", 70}, {"Long", 70}, {"Long Flutter", 90}, {"Trill Major 2nd", 40}, {"Trill Minor 2nd", 20}, {"Staccatissimo", 30}, {"Marcato", 40}}},
                {"bbcso-pro-bassoon", {{"Legato", 90}, {"Long", 80}, {"Long Flutter", 60}, {"Trill Major 2nd", 20}, {"Trill Minor 2nd", 30}, {"Staccatissimo", 10}, {"Tenuto", 20}, {"Marcato", 50}}},
                {"bbcso-pro-contrabassoon", {{"Legato", 140}, {"Long", 70}, {"Long Flutter", 60}, {"Trill Major 2nd", 30}, {"Trill Minor 2nd", 20}, {"Staccatissimo", 10}, {"Marcato", 80}}},
                {"bbcso-pro-horn", {{"Legato", 120}, {"Long", 60}, {"Staccatissimo", 30}, {"Marcato", 60}, {"Trill Major 2nd", 20}, {"Trill Minor 2nd", 20}, {"Long Flutter", 40}}},
                {"bbcso-pro-trombone", {{"Legato", 80}, {"Long", 90}, {"Staccatissimo", 40}, {"Marcato", 80}, {"Long Flutter", 40}}},
                {"bbcso-pro-tuba", {{"Legato", 80}, {"Long", 60}, {"Staccatissimo", 60}, {"Marcato", 70}}},
                {"bbcso-pro-timpani", {{"Hits", 25}, {"Hits Soft", 25}, {"Hits Damped", 20}}}};
            if (auto it = bbcMs.find(o.id); it != bbcMs.end())
                for (int a = 0; a < (int) Art::Count; ++a) { const int i = mp.value[(size_t) a]; if (i < 0 || i >= (int) names.size()) continue; for (auto& [nm, ms] : it->second) if (names[(size_t) i] == nm) mp.earlyMs[(size_t) a] = ms; }
            mp.note = "BBC SO's own key switches, from the lowest key (C-2 in Logic's names; BBC SO's keyboard calls the same key C-1) in the order the plug-in lists its techniques. Keep every technique switched on and the key switches where they are (moving or switching one off shifts the rest). Press TEST IT to check.";
            mp.checked = "Order: Spitfire's BBC Symphony Orchestra Professional manual (Appendix B). Key switches from C-2 in that order: Spitfire's help article (Logic articulation sets, BBC SO Violins 1). Timing: the published Virtual Instrument Track Delays table (users' measurements; Spitfire publishes none).";
            m.push_back(mp);
        }
    }
    // Sonokinetic phrase libraries: Batuta plays the chords, the library plays its phrases
    {
        ArtMap k; k.id = "sonokinetic-ostinato"; k.company = "Sonokinetic"; k.library = "Ostinato Strings (and other phrase libraries)"; k.instrument = "Chords C1-G#2, a pattern key held";
        k.by = SwitchBy::None; k.phrase = true; k.chordLow = 36; k.chordHigh = 56; k.patternLow = 48; k.patternHigh = 60;
        k.note = "Batuta holds each chord between C1 and G#2 wherever this part plays, with the low (C3) and high (C4) pattern keys. Change the pattern keys below; the mod wheel is the dynamics.";
        k.checked = "Key ranges: Sonokinetic's Ostinato Strings reference manual.";
        m.push_back(k);
    }
    // 1.0: more libraries. Their manuals don't print one fixed key per articulation (you arrange the
    // slots yourself), so these are starting points in the usual order: press TEST IT, then LEARN.
    {
        auto start = [&] (const char* id, const char* company, const char* lib, const char* inst, const char* note, const char* checked) {
            ArtMap x = ks(id, company, lib, inst, {{Art::Legato, 24}, {Art::Sustain, 25}, {Art::Staccato, 26}, {Art::Spiccato, 27}, {Art::Marcato, 28}, {Art::Pizzicato, 29}, {Art::Tremolo, 30}, {Art::Trill, 31}}, note);
            x.checked = checked; m.push_back(x);
        };
        start("ew-hollywood-orchestra", "EastWest", "Hollywood Orchestra (Opus and Diamond)", "Keyswitch (KS) instruments",
              "Keyswitch instruments switch on the blue keys below the range. EastWest crossfades its dynamics with CC11 (expression) and uses the mod wheel for vibrato in some patches: in Lights, send as Both or CC11.",
              "Not confirmed key by key: the order depends on the patch. Check with TEST IT and LEARN.");
        start("sonuscore-the-orchestra", "Sonuscore", "The Orchestra (Complete)", "\"All / Core / Extended Articulations\" instruments (C0-B0)",
              "Articulations switch on the keys C0 to B0 (the label above each key shows which). Dynamics: CC1 by default (Settings page).",
              "Key range C0-B0 and CC1 dynamics: Sonuscore's manual. Which key is which articulation: check with TEST IT.");
        start("ni-cremona-quartet", "Native Instruments", "Cremona Quartet", "Articulation rows on key switches (one per row)",
              "Each row of the articulation matrix has its own key switch (a red key in Kontakt). Put one articulation per row (sustain, legato, spiccato...), then LEARN each one here.",
              "Rows and key switches: Native Instruments' Cremona Quartet guide (the keys are yours to set).");
        start("ni-session-strings-pro", "Native Instruments", "Session Strings Pro 2", "Key Switch mode (nine slots)",
              "Key Switch mode has nine slots: load an articulation in each and give it a key, then LEARN them here. The white keys C-2 to A-2 are the animator's patterns, not articulations.",
              "Nine slots, keys you assign: Session Strings Pro 2 manual.");
        start("ot-sine", "Orchestral Tools", "SINE player: Berlin series, Metropolis Ark, Tallinn, Inspire", "Key switches in the order of the loaded articulations",
              "SINE gives the loaded articulations key switches in a row, starting at the KS area (Options). It can also switch by a CC (the range divided evenly) or by MIDI channel. Match the order here with LEARN.",
              "Consecutive key switches from the KS area start: Orchestral Tools' SINE guide. The start note and order depend on your setup.");
        // SINE by CC: the 0-127 range divided evenly between the articulations you load (here 8, in this order)
        ArtMap c; c.id = "ot-sine-cc"; c.company = "Orchestral Tools"; c.library = "SINE player, switching by CC"; c.instrument = "8 articulations loaded in this order";
        c.by = SwitchBy::CC; c.cc = 58;
        const Art order[8] = {Art::Legato, Art::Sustain, Art::Staccato, Art::Spiccato, Art::Marcato, Art::Pizzicato, Art::Tremolo, Art::Trill};
        for (int i = 0; i < 8; ++i) c.value[(size_t) order[i]] = i * 16 + 8;
        c.note = "In SINE's Options, set the Articulation Switch CC (here CC58) and load these 8 articulations in this order: each takes 16 values of the range.";
        c.checked = "Even spacing of the CC range: Orchestral Tools' SINE guide. The CC number and order are yours to match.";
        m.push_back(c);
    }
    {   // 1.4.2: Native Instruments Symphony Series Percussion: each instrument its own patch, the same keys on every one
        ArtMap d; d.id = "ni-ss-perc-keys"; d.company = "Native Instruments"; d.library = "Symphony Series Percussion"; d.instrument = "Drums, cymbals, metal, wood: hits C2, edge E2, trem G2, cresc A2, flam B2";
        d.by = SwitchBy::Note;
        d.value[(size_t) Art::Hit] = 48; d.value[(size_t) Art::Marcato] = 50; d.value[(size_t) Art::Edge] = 52; d.value[(size_t) Art::Roll] = 55; d.value[(size_t) Art::Swell] = 57; d.value[(size_t) Art::Flam] = 59;
        d.note = "Hits on C2 (accents on D2), edge on E2, tremolo roll on G2, crescendo roll on A2, flam on B2 (Kontakt's names: C3 is middle C). A roll into the next section uses the crescendo roll.";
        d.checked = "From the Symphony Series Percussion keyboard (your screenshot).";
        m.push_back(d);
    }
    drums("gm-bassdrum", "Bass drum (kick C1)", {{Art::Hit, 36}});
    drums("gm-snare", "Snare (D1)", {{Art::Hit, 38}});
    drums("gm-cymbals", "Cymbals (crash C#2)", {{Art::Hit, 49}});
    for (auto& x : m) { x.builtIn = true; x.mine = false; }
    return m;
}

std::string defaultMapFor(int p) {
    if (p == Bd) return "gm-bassdrum";
    if (p == Sn) return "gm-snare";
    if (p == Cy) return "gm-cymbals";
    if (p >= kClassic && part(p).family != Family::Strings && part(p).family != Family::Woodwind) return "";
    switch (part(p).family) {
        case Family::Strings: return "ni-ss-strings";
        case Family::Brass: return "ni-ss-brass";
        case Family::Woodwind: return "ni-ss-woodwinds";
        default: return "ni-ss-percussion";
    }
}

} // namespace bt
