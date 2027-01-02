#include <functional>
#include <cstdlib>
// Batuta 1.4: the percussion section beyond the orchestra's own, versions of instruments (small section, first chair,
// solo), and arranging for the instruments you have.
//
// A percussionist doesn't play everything at once: each section gets a few instruments, chosen from how big it is,
// how it moves (driving, latin, in three), the colour, and where it goes next (a build into a bigger section, the
// climax, the end). Instruments that can sound (a Link plays them) are chosen first; the others are still written,
// silent until you give them a library.
#include <set>
#include "Music.h"
#include "ArpPattern.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>

namespace bt {

const char* versionName(int v) { static const char* n[] = {"Ensemble", "Small section", "First chair", "Solo"}; return n[std::clamp(v, 0, 3)]; }
const char* versionLetter(int v) { static const char* n[] = {"", "a", "b", "c"}; return n[std::clamp(v, 0, 3)]; }
const char* percGroupName(PercGroup g) { static const char* n[] = {"Tuned percussion", "Drums", "Cymbals and gongs", "Metal", "Wood and shakers", "Bass winds"}; return n[std::clamp((int) g, 0, 5)]; }

// what Batuta writes for each
enum PK { kXylo, kMarimba, kVibes, kCrotales, kBells, kFieldDrum, kRototoms, kTimbales, kPiatti, kSusCym, kSizzle, kGong, kTamTam, kFingerCym,
          kTriangle, kTambourine, kSleigh, kMarkTree, kChimes, kAnvil, kAgogo, kCowbell, kGankogui, kShipsBell,
          kCastanets, kClaves, kWoodblock, kTempleBlocks, kShaker, kCabasa, kGuiro, kRatchet, kVibraslap, kRainStick, kJawbone,
          kBassClarinet, kContrabassoon };

const std::vector<PercDef>& percCatalog() {
    using G = PercGroup;
    static const std::vector<PercDef> c = {
        {"xylophone", "Xylophone", 0xffF4D8A6, G::Tuned, true, 65, 108, {{-1, -1, -1}}, kXylo},
        {"marimba", "Marimba", 0xffD9A877, G::Tuned, true, 45, 96, {{-1, -1, -1}}, kMarimba},
        {"vibraphone", "Vibraphone", 0xffB9D7F2, G::Tuned, true, 53, 89, {{-1, -1, -1}}, kVibes},
        {"crotales", "Crotales", 0xffF2F0FF, G::Tuned, true, 84, 108, {{-1, -1, -1}}, kCrotales},
        {"tubularbells", "Tubular bells", 0xffE8D58C, G::Tuned, true, 60, 77, {{-1, -1, -1}}, kBells},
        {"fielddrum", "Field drum", 0xff9AA0C8, G::Drums, false, 0, 127, {{38, 40, 38}}, kFieldDrum},
        {"rototoms", "Rototoms", 0xff8C82E6, G::Drums, false, 0, 127, {{50, 47, 43}}, kRototoms},
        {"timbales", "Timbales", 0xffA493E8, G::Drums, false, 0, 127, {{65, 66, 65}}, kTimbales},
        {"piatti", "Piatti (clash cymbals)", 0xffE6ECFF, G::Cymbals, false, 0, 127, {{49, 57, 49}}, kPiatti},
        {"suscymbal", "Suspended cymbal", 0xffD8E2FF, G::Cymbals, false, 0, 127, {{51, 59, 51}}, kSusCym},
        {"sizzle", "Sizzle cymbal", 0xffC8D4F4, G::Cymbals, false, 0, 127, {{55, 52, 55}}, kSizzle},
        {"gong", "Gong", 0xffD6B76A, G::Cymbals, false, 0, 127, {{60, 61, 60}}, kGong},
        {"tamtam", "Tam-tam", 0xffB89A5A, G::Cymbals, false, 0, 127, {{60, 61, 60}}, kTamTam},
        {"fingercymbals", "Finger cymbals", 0xffF0E6C8, G::Cymbals, false, 0, 127, {{60, 62, 60}}, kFingerCym},
        {"triangle", "Triangle", 0xffEEF3FF, G::Metal, false, 0, 127, {{81, 80, 81}}, kTriangle},
        {"tambourine", "Tambourine", 0xffF6C67A, G::Metal, false, 0, 127, {{54, 54, 54}}, kTambourine},
        {"sleighbells", "Sleigh bells", 0xffFFE59A, G::Metal, false, 0, 127, {{83, 83, 83}}, kSleigh},
        {"marktree", "Mark tree", 0xffE0F4FF, G::Metal, false, 0, 127, {{84, 84, 84}}, kMarkTree},
        {"chimes", "Wind chimes", 0xffD2EEF6, G::Metal, false, 0, 127, {{84, 84, 84}}, kChimes},
        {"anvil", "Anvil", 0xffAEB4C0, G::Metal, false, 0, 127, {{60, 62, 60}}, kAnvil},
        {"agogo", "Agogo", 0xffE8C070, G::Metal, false, 0, 127, {{67, 68, 67}}, kAgogo},
        {"cowbell", "Cowbells", 0xffD7B060, G::Metal, false, 0, 127, {{56, 56, 56}}, kCowbell},
        {"gankogui", "Gankogui", 0xffC9A456, G::Metal, false, 0, 127, {{67, 68, 67}}, kGankogui},
        {"shipsbell", "Ship's bell", 0xffD9C68A, G::Metal, false, 0, 127, {{60, 60, 60}}, kShipsBell},
        {"castanets", "Castanets", 0xffC98E5E, G::Wood, false, 0, 127, {{85, 85, 85}}, kCastanets},
        {"claves", "Claves", 0xffD9A06A, G::Wood, false, 0, 127, {{75, 75, 75}}, kClaves},
        {"woodblocks", "Woodblocks", 0xffC6925C, G::Wood, false, 0, 127, {{76, 77, 76}}, kWoodblock},
        {"templeblocks", "Temple blocks", 0xffB8844E, G::Wood, false, 0, 127, {{60, 62, 64}}, kTempleBlocks},
        {"shakers", "Shakers", 0xffE6C89A, G::Wood, false, 0, 127, {{70, 70, 70}}, kShaker},
        {"cabasa", "Cabasa", 0xffDDBE8C, G::Wood, false, 0, 127, {{69, 69, 69}}, kCabasa},
        {"guiro", "Guiro", 0xffCFAE7C, G::Wood, false, 0, 127, {{73, 74, 74}}, kGuiro},
        {"ratchet", "Ratchet", 0xffA88A66, G::Wood, false, 0, 127, {{60, 60, 60}}, kRatchet},
        {"vibraslap", "Vibraslap", 0xffBFA27A, G::Wood, false, 0, 127, {{58, 58, 58}}, kVibraslap},
        {"rainstick", "Rain stick", 0xffB6A88A, G::Wood, false, 0, 127, {{60, 60, 60}}, kRainStick},
        {"jawbone", "Jawbone", 0xffC8B48E, G::Wood, false, 0, 127, {{60, 60, 60}}, kJawbone},
        // 1.4.2: the bass woodwinds (saved by their place in this list: new ones go at the end)
        {"bassclarinet", "Bass clarinet", 0xff5FC9A8, G::Winds, true, 34, 77, {{-1, -1, -1}}, kBassClarinet},
        {"contrabassoon", "Contrabassoon", 0xff4E9A48, G::Winds, true, 22, 53, {{-1, -1, -1}}, kContrabassoon}};
    return c;
}

// ---------------------------------------------------------------- outputs
int versionOutput(const Doc& d, int p, int v) {
    if (v <= 0) return outputOfPart(d, p);
    for (size_t i = 0; i < d.extra.size(); ++i) if (d.extra[i].perc < 0 && d.extra[i].part == p && d.extra[i].version == v) return kParts + (int) i;
    return -1;
}
std::vector<int> outputsOfPart(const Doc& d, int p) {
    std::vector<int> v;
    for (int o = 0; o < outputCount(d); ++o) { const Output& x = outputAt(d, o); if (x.perc < 0 && x.part == p) v.push_back(o); }
    return v;
}
void muteInstrument(Doc& d, int p, bool on) { for (int o : outputsOfPart(d, p)) outputAt(d, o).mute = on; }
void soloInstrument(Doc& d, int p, bool on) { for (int o : outputsOfPart(d, p)) outputAt(d, o).solo = on; }
bool instrumentMuted(const Doc& d, int p) { const auto v = outputsOfPart(d, p); if (v.empty()) return false; for (int o : v) if (!outputAt(d, o).mute) return false; return true; }
bool instrumentSoloed(const Doc& d, int p) { for (int o : outputsOfPart(d, p)) if (outputAt(d, o).solo) return true; return false; }
int seatingPan(int p) {   // from the conductor: first violins far left, cellos and basses right, winds and brass across the middle
    switch (p) {
        case V1: return 28; case V2: return 42; case Va: return 76; case Vc: return 90; case Cb: return 102;
        case Hp: return 34; case Pn1: return 40; case Pn2: return 88; case Fr1: return 46; case Gl: return 52;
        case Fl: return 54; case Ob: return 66; case Cl: return 50; case Bn: return 76;
        case Hn: return 44; case Tp: return 70; case Tb: return 82; case Tu: return 94;
        case Ti: return 60; case Bd: return 64; case Sn: return 70; case Cy: return 58; case Tm: return 66;
        default: return 64;
    }
}
int percOutput(const Doc& d, int k) {
    if (percIsWind(k)) return -1;   // 1.69.4: the bass winds are the orchestra's (their old outputs, if a song had them, are retired)
    for (size_t i = 0; i < d.extra.size(); ++i) if (d.extra[i].perc == k && !d.extra[i].retired) return kParts + (int) i;
    return -1;
}
std::string outputLabel(const Doc& d, int o) {
    // 1.4.2: numbered in order down the list (1, 2, 3...); a version is its instrument's number with a letter (3a, 3b, 3c)
    if (o < 0 || o >= outputCount(d)) return std::to_string(o + 1);
    const Output& x = outputAt(d, o);
    if (x.perc < 0 && x.version > 0) { const int main = outputOfPart(d, x.part); if (main >= 0) return outputLabel(d, main) + versionLetter(x.version); }
    int n = 0;
    for (int q : outputOrder(d)) {
        const Output& y = outputAt(d, q);
        if (y.perc < 0 && y.version > 0 && outputOfPart(d, y.part) >= 0) continue;
        ++n;
        if (q == o) return std::to_string(n);
    }
    return std::to_string(o + 1);
}
OutGroup outputGroup(const Doc& d, int o) {
    const Output& x = outputAt(d, o);
    if (x.perc >= 0) return percIsWind(x.perc) ? OutGroup::Woodwinds : OutGroup::Percussion;
    const int p = std::clamp(x.part, 0, kParts - 1);
    if (isDrum(p) || p == Ti || p == Gl) return OutGroup::Percussion;
    if (p == Fr2) return OutGroup::Choir;   // 1.69.5: its own group, after the woodwinds
    switch (part(p).family) {
        case Family::Strings: return OutGroup::Strings;
        case Family::Brass: return OutGroup::Brass;
        case Family::Woodwind: return OutGroup::Woodwinds;
        default: return OutGroup::Keys;
    }
}
const char* outGroupName(OutGroup g) { if (g == OutGroup::Choir) return part(Fr2).name; static const char* n[] = {"Strings", "Brass", "Woodwinds", "Percussion", "Keys and harp"}; return n[std::clamp((int) g, 0, 4)]; }
static std::string nameOf(const Doc& d, int o) {
    const Output& x = outputAt(d, o);
    std::string n = x.perc >= 0 ? percCatalog()[(size_t) x.perc].name : part(x.part).name;
    for (auto& c : n) c = (char) std::tolower((unsigned char) c);
    return n;
}
std::vector<int> outputOrder(const Doc& d) {
    // 1.69.5: one order for Backstage, Sections and the Mixer: keys and harp, strings, brass, woodwinds (piccolo to
    // contrabassoon), the choir on its own, then the percussion A to Z (the orchestra's own among the percussion
    // section's). Inside a group, by instrument; each output with its versions under it (3a, 3b, 3c)
    static const std::vector<std::vector<int>> groupParts = {
        {Pn1, Pn2, Hp, Fr1, Cel, Hpsd, Org, Gtr, EBs, SynP, SynB},   // keys and harp (1.82: and the new ones)
        {SVn, SVa, SVc, SCb, V1, V2, Va, Vc, Cb},  // strings
        {Tp, PTp, Hn, Tb, BTb, Euph, Tu, Cimb},    // brass
        {Picc, Fl, AFl, BFl, Ob, EH, EbCl, Cl, BCl, CbCl, Bn, Cbn, Sax},   // woodwinds
        {Fr2, ChS, ChA, ChT, ChB}};                // the choir
    std::vector<int> v;
    auto withVersions = [&] (int o) {
        if (std::find(v.begin(), v.end(), o) != v.end()) return;
        v.push_back(o);
        if (o >= kParts) return;
        const int p = d.outputs[(size_t) o].part;
        for (int ver = 1; ver < kVersions; ++ver) for (size_t i = 0; i < d.extra.size(); ++i) { const auto& x = d.extra[i]; if (x.perc < 0 && !x.retired && x.part == p && x.version == ver) v.push_back(kParts + (int) i); }
    };
    for (const auto& gp : groupParts) for (int p : gp) for (int o = 0; o < kParts; ++o) if (d.outputs[(size_t) o].part == p) withVersions(o);
    {   // the percussion, A to Z: the timpani, the drums, the glockenspiel and the percussion section together
        std::vector<int> ps;
        for (int o = 0; o < kParts; ++o) if (outputGroup(d, o) == OutGroup::Percussion && std::find(v.begin(), v.end(), o) == v.end()) ps.push_back(o);
        for (size_t i = 0; i < d.extra.size(); ++i) if (d.extra[i].perc >= 0 && !d.extra[i].retired && !percIsWind(d.extra[i].perc)) ps.push_back(kParts + (int) i);
        std::stable_sort(ps.begin(), ps.end(), [&] (int a, int b) { return nameOf(d, a) < nameOf(d, b); });
        for (int o : ps) withVersions(o);
    }
    for (int o = 0; o < kParts; ++o) withVersions(o);   // an output set to an instrument out of its group (anything else)
    for (size_t i = 0; i < d.extra.size(); ++i) if (!d.extra[i].retired && std::find(v.begin(), v.end(), kParts + (int) i) == v.end()) v.push_back(kParts + (int) i);
    return v;
}
std::string templateTrackName(const Doc& d, int o) {
    std::string n = outputLabel(d, o);
    // two digits, so Logic's track list and Batuta's read the same: "03", "03a", "25"
    size_t digits = 0; while (digits < n.size() && n[digits] >= '0' && n[digits] <= '9') ++digits;
    if (digits == 1) n = "0" + n;
    const Output& x = outputAt(d, o);
    std::string t = x.track;
    if (t.empty()) t = x.perc >= 0 ? percCatalog()[(size_t) x.perc].name : std::string(part(x.part).name) + (x.version > 0 ? std::string(" ") + versionName(x.version) : std::string());
    return n + " " + t;
}
// 1.40: every version that plays it in a section: the one playersFor picks, and those you added to double it (that you have)
int versionsPlaying(const Doc& d, int si, int p) {
    if (p < 0 || p >= kParts) return 1;
    int m = 1 << std::clamp(playersFor(d, si, p), 0, 3);
    if (!isDrum(p) && !isPiano(p) && si >= 0 && si < (int) d.plan.sections.size()) {
        const int also = d.plan.sections[(size_t) si].cells[(size_t) p].also;
        for (int v = 0; v < 4; ++v) if ((also >> v) & 1) { const int o = versionOutput(d, p, v); if (o >= 0 && d.available(o)) m |= 1 << v; }
    }
    return m;
}
int playersFor(const Doc& d, int si, int p) {
    if (p < 0 || p >= kParts || isDrum(p) || isPiano(p)) return 0;
    auto has = [&] (int v) { const int o = versionOutput(d, p, v); return o >= 0 && d.available(o); };
    int want = 0;
    if (si >= 0 && si < (int) d.plan.sections.size()) want = std::clamp(d.plan.sections[(size_t) si].cells[(size_t) p].players, 0, 4) - 1;   // -1 auto
    const int ens = ensembleAt(d.plan, si);   // 1.40: the section's own ensemble too (before: only the song's)
    if (want < 0 && ens >= 0 && ens < (int) ensembles().size()) {
        // 1.4.6: the ensemble decides who plays: a string quartet or a piano trio the soloists, a chamber orchestra or
        // strings and piano small sections (where you have them mapped; otherwise the nearest that sounds)
        const std::string en = ensembles()[(size_t) ens].name;
        std::vector<int> order;
        if (en == "String quartet" || en == "Piano trio" || en == "Woodwind quintet") order = {3, 2, 1};
        else if (en == "Chamber orchestra" || en == "Strings and piano") order = {1, 2, 3};
        if (!order.empty()) { for (int v : order) if (has(v)) return v; return 0; }
    }
    if (want < 0) {   // the colour decides
        const Colour col = colourAt(d.plan, si, d.plan.colour);   // 1.23: a section's own colour (Chamber, Transparent) decides there
        if (col != Colour::Chamber && col != Colour::Transparent) want = 0;
        else {
            Role r = Role::Rest;
            // a line (the tune, a counter-line, a second voice) wants a soloist; the rest a small section
            if (si >= 0 && si < (int) d.plan.sections.size()) r = resolveCell(d.plan, d.song, si, p, d.plan.colour).role;
            const bool line = r == Role::Melody || r == Role::Counter || r == Role::SecondVoice || r == Role::Countermelody;
            const std::vector<int> order = line ? std::vector<int> {3, 2, 1} : std::vector<int> {1, 2, 3};
            for (int v : order) if (has(v)) return v;
            return 0;
        }
    }
    if (want == 0) return has(0) || !(has(1) || has(2) || has(3)) ? 0 : (has(1) ? 1 : has(2) ? 2 : 3);   // no ensemble that sounds: the nearest version that does
    // a version you chose that can't sound: the next one that can (solo -> first chair -> small section -> ensemble)
    for (int v = want; v >= 1; --v) if (has(v)) return v;
    for (int v = want + 1; v <= 3; ++v) if (has(v)) return v;
    return 0;
}

// ---------------------------------------------------------------- arranging for what you have
Plan effectivePlan(const Doc& d) {
    Plan p = d.plan;
    if (d.avail.empty()) return p;
    for (int q = 0; q < kParts; ++q) {
        if (isDrum(q) || q == Ti || q == Gl) continue;   // percussion is written anyway (silent without a library)
        bool any = false;
        for (int o = 0; o < outputCount(d) && !any; ++o) { const Output& x = outputAt(d, o); if (x.perc < 0 && x.part == q && d.available(o)) any = true; }
        if (!any) { p.partOn[(size_t) q] = false; for (auto& sec : p.sections) sec.partOnSec[(size_t) q] = false; }   // 1.19: in every section's own ensemble too
    }
    return p;
}
// 1.69.1: the effects you played while recording, each instrument's notes as live made them, in the parts
// (so they play back, show in the score and go out in the MIDI). A bar you edited in Close-up keeps your notes.
// the effects you recorded in a section, and the instruments each one plays on (for Sections and the Mixer)
std::vector<std::pair<int, std::vector<int>>> effectsIn(const Doc& d, int si) {
    std::vector<std::pair<int, std::vector<int>>> out;
    if (si < 0 || si >= (int) d.plan.sections.size()) return out;
    const auto& s = d.song; const auto& sec = d.plan.sections[(size_t) si];
    const double a = s.barStart(sec.startBar), b = s.barStart(sec.endBar);
    for (size_t i = 0; i < s.fx.size(); ++i) {
        const auto& f = s.fx[i];
        if (f.beat < a - 1e-6 || f.beat >= b - 1e-6) continue;
        std::vector<int> ps;
        for (const auto& fn : effectNotes(s, f.kind, f.keys, s.barAt(f.beat), f.vel))
            if (fn.part >= 0 && fn.part < kParts && d.plan.partOn[(size_t) fn.part] && std::find(f.off.begin(), f.off.end(), fn.part) == f.off.end() && std::find(ps.begin(), ps.end(), fn.part) == ps.end()) ps.push_back(fn.part);
        out.push_back({(int) i, ps});
    }
    return out;
}
void writeEffects(const Doc& d, Arrangement& A) {
    const auto& s = d.song;
    for (const auto& f : s.fx) {
        const int bar = s.barAt(std::max(0.0, f.beat));
        for (const auto& fn : effectNotes(s, f.kind, f.keys, bar, f.vel)) {
            if (fn.part < 0 || fn.part >= kParts || !d.plan.partOn[(size_t) fn.part] || std::find(f.off.begin(), f.off.end(), fn.part) != f.off.end()) continue;
            bool edited = false;
            for (auto& e : d.plan.edits) if (e.notes && e.part == fn.part && e.bar == s.barAt(f.beat + fn.at + 1e-6) && e.second == d.plan.editsSecond) edited = true;   // 1.71.3
            if (edited) continue;
            PNote n; n.start = f.beat + std::max(0.0, fn.at);
            n.len = fn.held ? std::max(0.1, f.len) : std::max(0.05, fn.len);
            n.pitch = std::clamp(fn.pitch, 0, 127); n.vel = std::clamp(fn.vel, 1, 127); n.srcVel = n.vel; n.fromSketch = true;
            if (fn.art != Art::Auto) { n.art = fn.art; n.artAuto = false; }
            A.parts[(size_t) fn.part].push_back(n);
        }
    }
    if (!s.fx.empty()) for (auto& v : A.parts) std::stable_sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start; });
}
// 1.72: the percussion beyond the orchestra (the catalogue) in half or double time, section by section: its bars are
// stretched over twice as long (the first half of the section fills it) or squeezed into half (and played twice). A tuned
// one moves each note to the nearest note of the chord now under it
static void speedPercussion(const Doc& d, Arrangement& A) {
    const Song& s = d.song; const auto& cat = percCatalog();
    for (const auto& sec : d.plan.sections) {
        const int sp = sec.perc >= 0 ? sec.percSpeed : sec.speed;
        if (sp == 0 || sec.endBar <= sec.startBar) continue;
        const double t0 = s.barStart(sec.startBar), t1 = s.barStart(std::min(sec.endBar, s.bars)), L = t1 - t0;
        if (L <= 0) continue;
        for (size_t k = 0; k < A.perc.size() && k < cat.size(); ++k) {
            auto& v = A.perc[k];
            std::vector<PNote> keep, in;
            for (auto& n : v) (n.start >= t0 - 1e-6 && n.start < t1 - 1e-6 ? in : keep).push_back(n);
            if (in.empty()) continue;
            auto fit = [&] (PNote n) {
                if (!cat[k].tuned) return n;
                if (const ChordSpan* c = s.chordAt(n.start + 1e-3)) {
                    const auto pcs = orch::chordPcs(c->chord);
                    if (!pcs.empty()) for (int dd = 0; dd <= 6; ++dd) {
                        auto ok = [&] (int q) { return q >= 0 && q <= 127 && std::find(pcs.begin(), pcs.end(), ((q % 12) + 12) % 12) != pcs.end(); };
                        if (ok(n.pitch - dd)) { n.pitch -= dd; break; } if (ok(n.pitch + dd)) { n.pitch += dd; break; }
                    }
                }
                return n;
            };
            for (auto n : in) {
                if (sp < 0) {   // half time: the first half, twice as long
                    if (n.start >= t0 + L / 2 - 1e-6) continue;
                    n.start = t0 + (n.start - t0) * 2; n.len *= 2;
                    keep.push_back(fit(n));
                } else {        // double time: all of it in half the time, twice
                    n.start = t0 + (n.start - t0) / 2; n.len = std::max(0.02, n.len / 2);
                    keep.push_back(fit(n));
                    PNote m2 = n; m2.start += L / 2; if (m2.start < t1 - 1e-6) keep.push_back(fit(m2));
                }
            }
            std::stable_sort(keep.begin(), keep.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start; });
            v = std::move(keep);
        }
    }
}
// ---------------------------------------------------------------- 1.79 HIT POINTS
double hitBeat(const Song& s, double sec) { return TempoMap(s).beatAt(std::max(0.0, sec)); }
std::vector<TempoGuess> tempoForHits(const std::vector<double>& secs, int bpb, double lo, double hi, double frame) {
    std::vector<TempoGuess> all;
    if (secs.empty()) return all;
    bpb = std::max(1, bpb);
    for (double bpm = lo; bpm <= hi + 1e-9; bpm += 0.01) {
        const double bl = 60.0 / bpm;
        TempoGuess g; g.bpm = bpm; double score = 0, worst = 0;
        for (double t : secs) {
            const double pos = t / bl;
            const double dDown = std::abs(pos - std::round(pos / bpb) * bpb) * bl, dBeat = std::abs(pos - std::round(pos)) * bl;
            if (dDown <= frame) { ++g.onDown; score += 2 - dDown / frame * 0.5; }
            else if (dBeat <= frame) { ++g.onBeat; score += 1 - dBeat / frame * 0.5; }
            worst = std::max(worst, std::min(dDown, dBeat));
        }
        g.worstMs = worst * 1000;
        if (g.onDown + g.onBeat == 0) continue;
        g.bpm = std::round(bpm * 100) / 100;
        all.push_back(g);
        all.back().worstMs = score;   // (sorted by score below, then set back)
    }
    std::sort(all.begin(), all.end(), [] (const TempoGuess& a, const TempoGuess& b) { return a.worstMs > b.worstMs; });
    std::vector<TempoGuess> out;
    for (auto& g : all) {   // the best few, a little apart (not 112.00, 112.01, 112.02)
        bool near = false; for (auto& o : out) near |= std::abs(o.bpm - g.bpm) < 1.5;
        if (near) continue;
        out.push_back(g);
        if (out.size() >= 5) break;
    }
    for (auto& g : out) {   // the worst miss, in ms
        const double bl = 60.0 / g.bpm; double worst = 0;
        for (double t : secs) { const double pos = t / bl; worst = std::max(worst, std::min(std::abs(pos - std::round(pos / bpb) * bpb), std::abs(pos - std::round(pos))) * bl); }
        g.worstMs = worst * 1000;
    }
    return out;
}
// ---------------------------------------------------------------- 1.82 THE VOLUME YOU DRAW (the fader, CC7)
bool hasVolume(const Doc& d, int p) { for (auto& e : d.plan.edits) if (e.part == p && !e.second && !e.vol.empty()) return true; return false; }
float volumeAt(const Doc& d, int p, double beat) {
    const int bar = d.song.barAt(beat + 1e-9);
    const BarEdit* e = d.plan.editAt(p, bar);
    if (!e || e->vol.empty()) return 100.0f / 127.0f;
    const double bs = d.song.barStart(bar), bl = d.song.barLen(bar);
    const float x = (float) std::clamp((beat - bs) / std::max(1e-6, bl), 0.0, 1.0);
    const auto& v = e->vol;
    if (x <= v.front().first) return v.front().second;
    for (size_t i = 1; i < v.size(); ++i) if (x <= v[i].first) { const float t = (x - v[i - 1].first) / std::max(1e-6f, v[i].first - v[i - 1].first); return v[i - 1].second + (v[i].second - v[i - 1].second) * t; }
    return v.back().second;
}
// ---------------------------------------------------------------- 1.82 SEND TO
int harmonyPitch(const Song& s, int pitch, double at, int kind) {
    if (kind == 0) return pitch;
    if (kind == 4) return pitch - 12;
    const int bar = std::max(0, s.barAt(at + 1e-6));
    const auto sc = scaleOf(s, bar);
    auto inSc = [&] (int q) { return sc.empty() || std::find(sc.begin(), sc.end(), ((q % 12) + 12) % 12) != sc.end(); };
    if (kind == 5) {   // the chord note under it
        if (const ChordSpan* ch = s.chordAt(at + 1e-6); ch && ch->chord.valid()) { const auto pcs = orch::chordPcs(ch->chord); for (int q = pitch - 1; q >= pitch - 12; --q) if (std::find(pcs.begin(), pcs.end(), ((q % 12) + 12) % 12) != pcs.end()) return q; }
        kind = 2;
    }
    const int steps = kind == 1 ? 2 : kind == 2 ? -2 : -5;   // a third: two steps of the key's scale; a sixth below: five
    int q = pitch, k = 0; const int dir = steps > 0 ? 1 : -1;
    while (k < std::abs(steps) && std::abs(q - pitch) < 14) { q += dir; if (inSc(q)) ++k; }
    return q;
}
std::vector<SNote> sendNotes(const Doc& d, const Arrangement& A, const Plan::Send& sd) {
    std::vector<SNote> out;
    if (sd.to < 0 || sd.to >= kParts) return out;
    auto picked = [&] (double st, int p) { if (sd.picked.empty()) return true; for (auto& [a, q] : sd.picked) if (std::abs(a - st) < 2e-3 && q == p) return true; return false; };
    if (!sd.follows) out = sd.notes;
    else if (sd.fromPart >= 0 && sd.fromPart < kParts) {
        double tEnd = sd.t1;   // 1.84.2: all it played: up to the end of the last note you sent
        if (sd.all) for (auto& c : sd.notes) tEnd = std::max(tEnd, c.start + c.len - 1e-3);
        for (auto& n : A.parts[(size_t) sd.fromPart]) if (n.start >= sd.t0 - 1e-6 && n.start < tEnd - 1e-6 && (sd.all || picked(n.start, n.pitch))) { SNote x; x.start = n.start; x.len = n.len; x.pitch = n.pitch; x.vel = n.vel; out.push_back(x); }
        // 1.83.7: notes you picked that the source no longer plays (its idea changed): still sent, as you picked them
        // (1.84.2: not when you sent all it played there: then it plays what the source plays now, its new notes too)
        if (!sd.picked.empty() && !sd.all) {
            std::vector<std::pair<double, int>> pk = sd.picked; std::sort(pk.begin(), pk.end());
            for (size_t i = 0; i < pk.size(); ++i) {
                const auto [a, q] = pk[i];
                bool there = false; for (auto& x : out) if (std::abs(x.start - a) < 2e-3 && x.pitch == q) { there = true; break; }
                if (there) continue;
                SNote x; x.start = a; x.pitch = q; x.vel = 84; x.len = -1;
                for (auto& b : sd.notes) if (std::abs(b.start - a) < 2e-3 && b.pitch == q) { x.len = b.len; x.vel = b.vel; break; }   // the copy kept when you sent them
                if (x.len < 0) { double nx = a + 1.0; for (size_t j = i + 1; j < pk.size(); ++j) if (pk[j].first > a + 2e-3) { nx = pk[j].first; break; } x.len = std::clamp((nx - a) * 0.9, 0.1, 2.0); }
                out.push_back(x);
            }
            std::sort(out.begin(), out.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
        }
    } else if (sd.fromLine >= 0 && sd.fromLine < (int) d.song.lines.size()) {
        for (auto& n : d.song.lines[(size_t) sd.fromLine].notes) if (n.start >= sd.t0 - 1e-6 && n.start < sd.t1 - 1e-6 && picked(n.start, n.pitch)) out.push_back(n);
    }
    if (sd.follows) {
        std::sort(out.begin(), out.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
        int prevH = -1, prevSrc = -1; double prevEnd = -1;
        for (auto& n : out) {
            const int src = n.pitch;
            int h = harmonyPitch(d.song, src, n.start, sd.kind);
            // 1.84.4: "the chord note under it" as a real second voice: it holds its note while that note is still in the chord
            // and under the tune (within a sixth), instead of jumping to a new chord note under every passing note (your report
            // of 20 Dec 12:09: the flute hopped G, C, C, E, E, G under a violin run)
            if (sd.kind == 5 && prevH >= 0 && n.start - prevEnd < 0.6) {
                if (const ChordSpan* ch = d.song.chordAt(n.start + 1e-6); ch && ch->chord.valid()) {
                    const auto pcs = orch::chordPcs(ch->chord);
                    const bool inChord = std::find(pcs.begin(), pcs.end(), ((prevH % 12) + 12) % 12) != pcs.end();
                    if (inChord && prevH < src && src - prevH <= 9) h = prevH;
                }
            }
            prevH = h; prevSrc = src; prevEnd = n.start + n.len;
            n.pitch = h;
        }
        (void) prevSrc;
    }
    const auto& pd = part(sd.to);
    // 1.84.4: into its range as one line: the whole send moves by the octave that fits the most notes (then only the notes
    // still outside fold in). Before, each note folded alone: a line crossing the instrument's lowest note jumped an octave
    // in the middle of a run
    if (!out.empty()) {
        int best = 0, bestIn = -1;
        for (int sh : {0, 12, -12, 24, -24}) {
            int in = 0; for (auto& n : out) { const int q = n.pitch + sh; if (q >= pd.low && q <= pd.high) ++in; }
            if (in > bestIn) { bestIn = in; best = sh; }
        }
        for (auto& n : out) n.pitch = std::clamp(n.pitch + best, 0, 127);
    }
    for (auto& n : out) { while (n.pitch < pd.low && n.pitch + 12 <= 127) n.pitch += 12; while (n.pitch > pd.high && n.pitch - 12 >= 0) n.pitch -= 12; }   // into its range
    return out;
}
// 1.83.7: a send lands in bars you kept by hand too (the send is newer): its notes join yours there
void addSentToKeptBars(Doc& d, int to, const std::vector<SNote>& ns) {
    for (auto& n : ns) {
        const int bar = d.song.barAt(n.start + 1e-6);
        for (auto& e : d.plan.edits) if (e.part == to && e.bar == bar && !e.second && e.notes) {
            const double rel = n.start - d.song.barStart(bar);
            bool dup = false; for (auto& m : e.list) if (std::abs(m.start - rel) < 2e-3 && m.pitch == n.pitch) { dup = true; break; }
            if (!dup) { ENote x; x.start = rel; x.len = n.len; x.pitch = n.pitch; x.vel = n.vel; e.list.push_back(x); }
        }
    }
}
void applySends(const Doc& d, Arrangement& A) {
    if (d.plan.sends.empty()) return;
    const auto before = A;   // every send reads what the instruments played before any send
    // 1.84.8: a line sent on from an instrument that only plays what was sent to it (the viola's line on the flute, sent on to
    // the piano) carries those notes on: sends into an instrument come first, and what it sends on reads what it plays then
    // (your report of 21 Dec 20:00: the flute and the clarinet played the violas' and second violins' lines, and sent to Piano 1
    // they gave it nothing, because what they had of their own was nothing)
    const size_t S = d.plan.sends.size();
    std::vector<int> depth(S, -1);
    std::function<int(size_t, int)> depthOf = [&] (size_t i, int guard) -> int {
        if (depth[i] >= 0) return depth[i];
        if (guard > (int) S) return 0;   // a circle of sends: stop
        int dd = 0;
        for (size_t k = 0; k < S; ++k) if (k != i && d.plan.sends[k].to == d.plan.sends[i].fromPart && d.plan.sends[k].fromPart != d.plan.sends[i].to)
            dd = std::max(dd, 1 + depthOf(k, guard + 1));
        return depth[i] = dd;
    };
    std::vector<size_t> order(S); for (size_t i = 0; i < S; ++i) { order[i] = i; depthOf(i, 0); }
    std::stable_sort(order.begin(), order.end(), [&] (size_t a, size_t b) { return depth[a] < depth[b]; });
    Arrangement mix;   // what the instruments play once the sends into them are in (only for the ones that send on)
    bool mixed = false;
    for (size_t si : order) {
        const auto& sd = d.plan.sends[si];
        if (sd.to < 0 || sd.to >= kParts) continue;
        {   // 1.84.4: sent again from the same instrument to the same one over the same bars (a harmony after the same line): the
            // newer send is the one it plays (songs from before, where both stayed)
            bool newer = false;
            for (size_t k = si + 1; k < d.plan.sends.size(); ++k) { const auto& o = d.plan.sends[k]; if (!o.move && !sd.move && o.fromPart == sd.fromPart && o.fromLine == sd.fromLine && o.to == sd.to && o.t0 < sd.t1 && sd.t0 < o.t1) { newer = true; break; } }
            if (newer) continue;
        }
        // 1.84.6: on its second track: where its own track plays its part (a second track is there), it doesn't play the line
        if (sd.mode == 2 && d.plan.rhythmWins) continue;
        std::vector<SNote> ns;
        if (depth[si] > 0 && sd.fromPart >= 0 && sd.fromPart < kParts) {
            if (!mixed) { mix = before; mixed = true; }
            mix.parts[(size_t) sd.fromPart] = A.parts[(size_t) sd.fromPart];
            ns = sendNotes(d, mix, sd);
        } else ns = sendNotes(d, before, sd);
        auto& tp = A.parts[(size_t) sd.to];
        if (sd.mode == 1 || sd.mode == 2) {   // 1.84.6: replaces what it played there (Batuta's notes; bars you wrote for it stay)
            const auto& was = before.parts[(size_t) sd.to];
            double r0 = sd.t0, r1 = sd.t1;
            if (sd.mode == 2 && d.plan.editsSecond) {   // its second track plays only the line (in the sections it covers)
                const int s0 = sectionAt(d.plan, d.song.barAt(sd.t0 + 1e-6)), s1 = sectionAt(d.plan, d.song.barAt(std::max(sd.t0, sd.t1 - 1e-3) + 1e-6));
                if (s0 >= 0) r0 = std::min(r0, d.song.barStart(d.plan.sections[(size_t) s0].startBar));
                if (s1 >= 0) r1 = std::max(r1, d.song.barStart(d.plan.sections[(size_t) s1].endBar));
            }
            tp.erase(std::remove_if(tp.begin(), tp.end(), [&] (const PNote& m) {
                if (m.start < r0 - 1e-6 || m.start >= r1 - 1e-6) return false;
                const BarEdit* e = d.plan.editAt(sd.to, d.song.barAt(m.start + 1e-6)); if (e && e->notes) return false;
                for (auto& w : was) if (std::abs(w.start - m.start) < 1e-6 && w.pitch == m.pitch) return true;   // it played it before any send
                return false; }), tp.end());
        }
        // 1.84.2: a send that follows its source follows it into the bars you kept there too: the copies of its notes in those
        // bars (same place, same note name) make room for what the source plays now (your report of 20 Dec 10:07: the cello
        // reharmonized, the horn's kept bars kept the old notes and missed the new middle one). Notes you wrote there stay.
        auto keptHere = [&] (int bar) { const BarEdit* e = d.plan.editAt(sd.to, bar); return e != nullptr && e->notes; };
        std::vector<double> yoursAt;   // moments in the follower's kept bars where the note is yours
        if (sd.follows) {
            auto fromSend = [&] (const PNote& m) {
                if (m.start < sd.t0 - 1e-6 || m.start >= sd.t1 - 1e-6 || !keptHere(d.song.barAt(m.start + 1e-6))) return false;
                for (auto& [a, q] : sd.picked) if (std::abs(a - m.start) < 2e-3 && ((q - m.pitch) % 12 + 12) % 12 == 0) return true;
                for (auto& c : sd.notes) if (std::abs(c.start - m.start) < 2e-3 && ((c.pitch - m.pitch) % 12 + 12) % 12 == 0) return true;
                return false;
            };
            // 1.84.3: the follower is yours to change: in its kept bars, a note you changed (another pitch at the same moment)
            // or took out stays as you made it; the source's note at that moment doesn't come back on top
            for (auto& m : tp) if (m.start >= sd.t0 - 1e-6 && keptHere(d.song.barAt(m.start + 1e-6)) && !fromSend(m)) yoursAt.push_back(m.start);
            for (auto& [a, q] : sd.picked) {
                if (!keptHere(d.song.barAt(a + 1e-6))) continue;
                bool any = false; for (auto& m : tp) if (std::abs(m.start - a) < 2e-3) { any = true; break; }
                if (!any) yoursAt.push_back(a);   // you took it out
            }
            tp.erase(std::remove_if(tp.begin(), tp.end(), fromSend), tp.end());
        }
        for (auto& n : ns) {
            const int bar = d.song.barAt(n.start + 1e-6);
            if (!sd.follows && keptHere(bar)) continue;   // a bar you edited by hand there already has them
            if (sd.follows && keptHere(bar)) { bool mine = false; for (double t : yoursAt) if (std::abs(t - n.start) < 2e-3) { mine = true; break; } if (mine) continue; }
            PNote x; x.start = n.start; x.len = n.len; x.pitch = n.pitch; x.vel = n.vel;
            x.art = n.len < 0.3 ? (part(sd.to).family == Family::Strings ? Art::Spiccato : Art::Staccato) : n.len < 0.6 ? Art::Staccato : Art::Legato;
            if (!artFitsPart(sd.to, x.art)) x.art = Art::Sustain;
            if (sd.fromPart >= 0 && sd.fromPart < kParts) for (auto& m : before.parts[(size_t) sd.fromPart]) if (std::abs(m.start - n.start) < 2e-3) { if (artFitsPart(sd.to, m.art)) x.art = m.art; break; }
            bool twice = false;   // 1.84.2: two sends with the same note at the same moment: it plays once
            for (auto& m : tp) if (std::abs(m.start - x.start) < 2e-3 && m.pitch == x.pitch) { twice = true; break; }
            if (!twice) tp.push_back(x);
        }
        std::sort(tp.begin(), tp.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start; });
        if (sd.move && sd.fromPart >= 0 && sd.fromPart < kParts) {   // the source stops playing them
            auto& sp = A.parts[(size_t) sd.fromPart];
            sp.erase(std::remove_if(sp.begin(), sp.end(), [&] (const PNote& m) {
                if (m.start < sd.t0 - 1e-6 || m.start >= sd.t1 - 1e-6) return false;
                if (sd.picked.empty()) return true;
                for (auto& [a, q] : sd.picked) if (std::abs(a - m.start) < 2e-3 && q == m.pitch) return true;
                return false; }), sp.end());
        }
    }
}
void applyHits(const Doc& d, Arrangement& A) {
    const auto& s = d.song;
    if (s.hits.empty()) return;
    const TempoMap tm(s);
    for (auto& h : s.hits) {
        if (!h.accent) continue;
        const double b = tm.beatAt(std::max(0.0, h.sec));
        if (b >= s.length() + 1e-6) continue;
        bool anyone = false;
        for (int p = 0; p < kParts; ++p) {
            if (isDrum(p) || p == Ti) continue;
            auto& v = A.parts[(size_t) p];
            std::vector<PNote> add;
            for (auto& n : v) {
                const double e = n.start + n.len;
                if (std::abs(n.start - b) <= 0.07) {   // a note on the hit: accented
                    n.vel = std::min(127, n.vel + 22);
                    const auto fam = part(p).family;
                    if ((fam == Family::Strings || fam == Family::Brass) && n.len <= 1.01) n.art = Art::Marcato;
                    anyone = true;
                } else if (n.start < b - 0.07 && e > b + 0.12) {   // held across it: struck again on the hit
                    PNote x = n; x.start = b; x.len = e - b; x.vel = std::min(127, n.vel + 22);
                    n.len = b - n.start;
                    add.push_back(x); anyone = true;
                }
            }
            if (!add.empty()) { v.insert(v.end(), add.begin(), add.end()); std::sort(v.begin(), v.end(), [] (const PNote& a, const PNote& c) { return a.start < c.start || (a.start == c.start && a.pitch < c.pitch); }); }
        }
        if (!anyone) continue;   // nobody plays there: nothing to strike
        // the cymbal crash and a timpani stroke on the chord's root
        if (part(Cy).hits[0] >= 0) { PNote x; x.start = b; x.len = 2; x.pitch = part(Cy).hits[0]; x.vel = 112; x.art = Art::Auto; A.parts[(size_t) Cy].push_back(x); }
        if (const ChordSpan* cs = s.chordAt(b + 1e-6); cs && cs->chord.valid()) {
            int q = cs->chord.bassPc(); const auto& td = part(Ti); while (q < td.low) q += 12; while (q > td.high) q -= 12;
            if (q >= td.low) { PNote x; x.start = b; x.len = 1; x.pitch = q; x.vel = 112; x.art = Art::Auto; A.parts[(size_t) Ti].push_back(x); }
        }
        for (int p : {Cy, Ti}) std::sort(A.parts[(size_t) p].begin(), A.parts[(size_t) p].end(), [] (const PNote& a, const PNote& c) { return a.start < c.start; });
    }
}

static Arrangement arrangeDocOnce(const Doc& d0, Colour c);
// 1.84.4, your rule: the instrument you mark Melody (its group) is the melody where there is no tune line: a Melody card on
// the trumpets doubles it, a Second voice writes under it, as with a tune you recorded. Its notes are found in a first pass,
// then everything is arranged around them
std::vector<SNote> melodyGuide(const Doc& d, const Arrangement& A) {
    std::vector<SNote> g;
    const auto& s = d.song;
    for (const auto& sec : d.plan.sections) {
        const double a = s.barStart(sec.startBar), b = s.barStart(sec.endBar);
        bool tune = false; for (auto& l : s.lines) if (l.on && l.role == LineRole::Melody) for (auto& n : l.notes) if (n.start < b - 1e-6 && n.start + n.len > a + 1e-6) { tune = true; break; }
        if (tune) continue;
        int src = -1;
        for (int p : backstageParts()) if (sec.cells[(size_t) p].group == 1 && !isDrum(p) && p != Ti) {
            bool any = false; for (auto& n : A.parts[(size_t) p]) if (n.start >= a - 1e-6 && n.start < b - 1e-6) { any = true; break; }
            if (any) { src = p; break; }
        }
        if (src < 0) continue;
        // its top note at each moment (a chord: the highest). 1.84.5: the line you wrote, not the card's Double: with + 8va the
        // octave above is left out, with + 8vb the octave below (the trumpets copied the horns' doubled octave)
        const int dbl = sec.cells[(size_t) src].dbl;
        auto isDouble = [&] (const PNote& n) {
            if (dbl != 2 && dbl != 3) return false;
            for (auto& o : A.parts[(size_t) src]) if (std::abs(o.start - n.start) < 2e-3 && o.pitch == n.pitch + (dbl == 3 ? -12 : 12)) return true;
            return false;
        };
        for (auto& n : A.parts[(size_t) src]) {
            if (n.start < a - 1e-6 || n.start >= b - 1e-6 || isDouble(n)) continue;
            bool top = true; for (auto& o : A.parts[(size_t) src]) if (std::abs(o.start - n.start) < 2e-3 && o.pitch > n.pitch && !isDouble(o)) { top = false; break; }
            if (!top) continue;
            SNote x; x.start = n.start; x.len = n.len; x.pitch = n.pitch; x.vel = n.vel; g.push_back(x);
        }
    }
    return g;
}
Arrangement arrangeDoc(const Doc& d0, Colour c) {
    Arrangement A = arrangeDocOnce(d0, c);
    bool marked = false; for (auto& sec : d0.plan.sections) for (int p = 0; p < kParts && !marked; ++p) marked |= sec.cells[(size_t) p].group == 1;
    if (!marked) return A;
    auto guide = melodyGuide(d0, A);
    if (guide.empty()) return A;
    Doc d1 = d0; d1.song.guide = std::move(guide);
    return arrangeDocOnce(d1, c);
}
static Arrangement arrangeDocOnce(const Doc& d0, Colour c) {
    // 1.76 Orchestrate: what plays is your sketch with your voices on the instruments you chose (built here, each time)
    Doc played; const bool orch = hasOrchestration(d0); if (orch) played = playedDoc(d0);
    const Doc& d = orch ? played : d0;
    setPartRanges(d);   // 1.69.14
    Arrangement A = arrange(d.song, effectivePlan(d), c);
    writePercussion(d, A);
    speedPercussion(d, A);   // 1.72
    applyPercEdits(d, A);   // 1.23: bars you edited in a percussion instrument's close-up
    silenceRests(d, A);     // 1.28
    writeEffects(d, A);     // 1.69.1: effects you played while recording (after the silences: you played them there)
    applyHits(d, A);        // 1.79: your hit points
    applySends(d, A);       // 1.82: Send to
    {   // 1.82.8: a bass you hold in your sketch is held: an instrument playing the bass doesn't strike the same note again at each
        // chord change inside it (your report of 11:06: the cello struck its D every two bars under your held D)
        std::vector<std::pair<double, double>> held; std::vector<int> heldPc;
        for (auto& l : d.song.lines) if (l.on && l.role == LineRole::Bass) for (auto& n : l.notes) if (n.len > 0.1) { held.push_back({n.start, n.start + n.len}); heldPc.push_back(n.pitch % 12); }
        if (!held.empty() && !std::getenv("BATUTA_NOHOLD")) for (int p = 0; p < kParts; ++p) {
            auto& v = A.parts[(size_t) p]; if (v.size() < 2 || isDrum(p) || p == Ti) continue;
            bool bassAny = false; for (auto& cs : A.cells) bassAny |= cs[(size_t) p].role == Role::Bass;
            if (!bassAny) continue;   // only an instrument playing the bass (others keep their notes and their order untouched)
            std::stable_sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start; });
            for (size_t i = 0; i + 1 < v.size();) {
                auto& a = v[i]; const auto& b = v[i + 1];
                const int si = sectionAt(d.plan, d.song.barAt(b.start + 1e-6));
                const bool bassHere = si >= 0 && si < (int) A.cells.size() && A.cells[(size_t) si][(size_t) p].role == Role::Bass;
                bool join = bassHere && b.pitch == a.pitch && std::abs(a.start + a.len - b.start) < 0.06 && !b.artUser
                    && d.plan.editAt(p, d.song.barAt(b.start + 1e-6)) == nullptr;
                if (join) { join = false; for (size_t k = 0; k < held.size(); ++k) if (held[k].first <= a.start + 1e-3 && held[k].second >= b.start + 0.25 && heldPc[k] == a.pitch % 12) { join = true; break; } }
                if (join) { a.len = b.start + b.len - a.start; v.erase(v.begin() + (long) i + 1); } else ++i;
            }
        }
    }
    for (const auto& sec : d.plan.sections) {   // 1.82.5: a group you switched off with its light: its instruments rest there (all their notes)
        if (sec.groupOff == 0) continue;
        const double t0 = d.song.barStart(sec.startBar), t1 = d.song.barStart(sec.endBar);
        for (int p = 0; p < kParts; ++p) {
            const int gsel = sec.cells[(size_t) p].group;
            if (gsel < 0 || (sec.groupOff & (1 << gsel)) == 0) continue;
            auto& v = A.parts[(size_t) p];
            v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& n) { return n.start >= t0 - 1e-6 && n.start < t1 - 1e-6; }), v.end());
        }
    }
    for (int si = 0; si < (int) d0.plan.sections.size(); ++si) {   // 1.86.2: the ensemble you chose for a section is who plays there: an
        // instrument outside it rests, its sent lines and close-up bars included (your report of 11:18: a Woodwind quintet kept strings)
        const auto& sec = d0.plan.sections[(size_t) si];
        if (sec.ensembleSec == -2) continue;
        const double t0 = d.song.barStart(sec.startBar), t1 = d.song.barStart(sec.endBar);
        for (int p = 0; p < kParts; ++p) {
            if (sec.partOnSec[(size_t) p]) continue;
            auto& v = A.parts[(size_t) p];
            v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& n) { return n.start >= t0 - 1e-6 && n.start < t1 - 1e-6; }), v.end());
        }
    }
    return A;
}
// 1.28: a silence stays silent: nothing starts in it, and nothing rings on into it (fills and lead-ins too). Until you
// put notes of your own in it: then it plays like any section
void silenceRests(const Doc& d, Arrangement& A) {
    const auto& s = d.song;
    for (const auto& sec : d.plan.sections) {
        if (!sec.silent) continue;
        const double t0 = s.barStart(sec.startBar), t1 = s.barStart(sec.endBar);
        bool mine = false;
        for (auto& l : s.lines) for (auto& n : l.notes) if (n.start >= t0 - 1e-6 && n.start < t1 - 1e-6) { mine = true; break; }
        if (mine) continue;
        auto cut = [&] (std::vector<PNote>& v) {
            v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& n) { return n.start >= t0 - 1e-6 && n.start < t1 - 1e-6; }), v.end());
            for (auto& n : v) if (n.start < t0 - 1e-6 && n.start + n.len > t0) n.len = std::max(0.05, t0 - n.start);
        };
        for (auto& v : A.parts) cut(v);
        for (auto& v : A.perc) cut(v);
    }
}
// 1.23: the percussion section in the close-up: a bar you edited (part kPercMixBase + its place in percCatalog()) replaces
// what Batuta wrote for that instrument there, as an orchestra part's does
void applyPercEdits(const Doc& d, Arrangement& A) {
    const auto& s = d.song;
    for (auto& e : d.plan.edits) {
        if (!e.notes || e.part < kPercMixBase || e.bar < 0 || e.bar >= s.bars) continue;
        const int k = e.part - kPercMixBase;
        if (k < 0 || k >= (int) percCatalog().size()) continue;
        if (A.perc.size() < percCatalog().size()) A.perc.resize(percCatalog().size());
        auto& v = A.perc[(size_t) k];
        const double bs = s.barStart(e.bar), be = s.barStart(e.bar + 1);
        v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& n) { return n.start >= bs - 1e-6 && n.start < be - 1e-6; }), v.end());
        for (auto& n : e.list) {
            PNote x; x.start = bs + n.start; x.len = std::max(0.02, n.len); x.pitch = std::clamp(n.pitch, 0, 127); x.vel = std::clamp(n.vel, 1, 127); x.srcVel = x.vel; x.fromSketch = true;
            if (n.art != Art::Auto) { x.art = n.art; x.artAuto = false; x.artUser = true; }
            v.push_back(x);
        }
        std::sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start; });
    }
}
Arrangement arrangeDoc(const Doc& d) { return arrangeDoc(d, d.plan.colour); }

// ---------------------------------------------------------------- the percussion
namespace {
struct SecInfo { double t0, t1; int energy; bool driving, latin, triple, intoBigger, climax, first, last; int num; };
uint32_t mix(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
}

// ---------------------------------------------------------------- 1.4.7: percussion an idea or you choose
// 1.69.4: the bass clarinet and the contrabassoon are instruments of the orchestra: an idea that named them among its
// percussion (every idea before 1.69.4, and the ones you made) has them as its layer's instruments, as a flute would be
void windsToParts(Idea& idea) {
    for (auto& l : idea.layers) {
        for (size_t i = 0; i < l.perc.size();) {
            const int k = l.perc[i];
            if (!percIsWind(k)) { ++i; continue; }
            const int p = std::string(percCatalog()[(size_t) k].id) == "bassclarinet" ? BCl : Cbn;
            if (std::find(l.parts.begin(), l.parts.end(), p) == l.parts.end()) l.parts.push_back(p);
            l.perc.erase(l.perc.begin() + (long) i);
        }
    }
}
PercChoice percChoice(const Plan& plan, int si, int k) {
    PercChoice c;
    if (si < 0 || si >= (int) plan.sections.size() || k < 0 || k >= (int) percCatalog().size()) return c;
    const Section& sec = plan.sections[(size_t) si];
    const Idea idea = sectionIdea(plan, sec);
    for (auto& l : idea.layers)
        if (std::find(l.perc.begin(), l.perc.end(), k) != l.perc.end()) {
            c.state = 1; c.figure = l.figure == Figure::Auto ? Figure::Pulse : l.figure; c.rate = l.rate; c.level = std::clamp(l.level, 0, 4); c.moveShape = l.moveShape; c.role = l.role;
            break;
        }
    if (auto it = sec.percCells.find(k); it != sec.percCells.end()) {
        const PercCell& u = it->second;
        if (u.mode == 2) { c.state = 0; c.yours = true; }
        else if (u.mode == 1) {
            if (c.state != 1) { c.figure = Figure::Pulse; c.rate = Rate::Eighth; c.level = 2; }
            c.state = 1; c.yours = true;
            if (u.figure != Figure::Auto) c.figure = u.figure;
            if (u.rate != Rate::Auto) c.rate = u.rate;
            if (u.level >= 0) c.level = u.level;
            c.octave = u.octave;
            if (u.role != Role::Auto) c.role = u.role;
        }
    }
    if (c.rate == Rate::Auto) c.rate = Rate::Eighth;
    return c;
}
// 1.5 (Rule 3): a section with a percussion idea (on top, or as its idea): the ideas chose its percussion
bool sectionHasPercIdea(const Plan& plan, int si) {
    if (si < 0 || si >= (int) plan.sections.size()) return false;
    const Section& s = plan.sections[(size_t) si];
    if (s.perc >= 0 && s.perc < ideaCount(plan) && s.perc != s.idea) return true;
    return s.idea >= 0 && s.idea < ideaCount(plan) && ideaKind(ideaAt(plan, s.idea)) == 3;
}
bool sectionChoosesPerc(const Plan& plan, int si) {
    for (size_t k = 0; k < percCatalog().size(); ++k) if (percIsWind((int) k) == false && percChoice(plan, si, (int) k).state == 1) return true;
    return false;
}

void writePercussion(const Doc& d, Arrangement& A) {
    const auto& cat = percCatalog();
    A.perc.assign(cat.size(), {});
    A.percWhy.clear();
    const Song& s = d.song; const Plan& plan = d.plan;
    if (plan.sections.empty() || A.cells.size() != plan.sections.size()) return;
    // which instruments are switched on, and which of those can sound
    std::vector<int> outOf(cat.size(), -1);
    for (size_t k = 0; k < cat.size(); ++k) outOf[k] = percOutput(d, (int) k);
    auto on = [&] (int k) { return outOf[(size_t) k] >= 0 && !percIsWind(k); };   // 1.5: muting one only silences it (Batuta doesn't pick another instead); 1.69.4: the bass winds are the orchestra's now (written as its parts)
    auto sounds = [&] (int k) { return on(k) && d.available(outOf[(size_t) k]); };
    bool anyOn = false; for (size_t k = 0; k < cat.size(); ++k) anyOn |= on((int) k);
    // (the bass winds are written below, with the woodwinds)
    if (!anyOn) return;
    // ---- each section: how big, how it moves
    const int S = (int) plan.sections.size();
    std::vector<SecInfo> info((size_t) S);
    int maxE = 0;
    for (int si = 0; si < S; ++si) {
        const auto& sec = plan.sections[(size_t) si];
        auto& I = info[(size_t) si];
        I.t0 = s.barStart(sec.startBar); I.t1 = s.barStart(sec.endBar);
        int playing = 0, lv = 0; I.driving = false; I.latin = false;
        for (int p = 0; p < kParts; ++p) {
            const auto& c = A.cells[(size_t) si][(size_t) p];
            if (c.role == Role::Rest) continue;
            ++playing; lv += c.level;
            const bool mv = c.figure == Figure::Pulse || c.figure == Figure::Ostinato || c.figure == Figure::Hits || c.figure == Figure::March;
            if (mv && (c.rate == Rate::Eighth || c.rate == Rate::Sixteenth || c.rate == Rate::EighthTriplet || c.rate == Rate::SixteenthTriplet || c.rate == Rate::ThirtySecond || c.rate == Rate::Auto)) I.driving = true;
            if (c.world > 0) I.latin = true;
        }
        const float avg = playing ? (float) lv / (float) playing : 0.0f;
        I.energy = std::clamp((int) std::lround(avg + (playing >= 14 ? 1.0f : playing <= 5 ? -1.0f : 0.0f)), 0, 4);
        if (sec.build >= 2) I.energy = std::min(4, I.energy + 1);
        I.num = s.numAt(sec.startBar);
        const int den = s.denAt(sec.startBar);
        I.triple = I.num == 3 || (den == 8 && (I.num == 6 || I.num == 9 || I.num == 12));
        // 1.28: a silence isn't a section here: the first and the last are the first and last that play
        int firstPlays = 0; while (firstPlays < S - 1 && plan.sections[(size_t) firstPlays].silent) ++firstPlays;
        int lastPlays = S - 1; while (lastPlays > 0 && plan.sections[(size_t) lastPlays].silent) --lastPlays;
        I.first = si == firstPlays; I.last = si == lastPlays;
        if (!sec.silent) maxE = std::max(maxE, I.energy);
    }
    for (int si = 0; si < S; ++si) {
        auto& I = info[(size_t) si];
        int nx = si + 1; while (nx < S && plan.sections[(size_t) nx].silent) ++nx;
        I.intoBigger = nx < S && !plan.sections[(size_t) si].silent && info[(size_t) nx].energy > I.energy;
        I.climax = I.energy == maxE && maxE >= 3;
    }
    const Colour col = plan.colour;
    const bool bright = col == Colour::Bright, epic = col == Colour::Epic, dark = col == Colour::Dark, warm = col == Colour::Warm;
    // ---- helpers
    // 1.9.4: an ensemble with no percussion of its own (strings and piano, a string quartet...) has none of Batuta's
    // either; a section where you chose a percussion idea keeps it
    bool ensQuiet = false;
    if (plan.ensemble != 0) {   // 1.9.5: an ensemble (or your own choice of players) with none of the orchestra's drums switched on
        ensQuiet = true; for (int q = 0; q < kParts; ++q) if (isDrum(q) && plan.partOn[(size_t) q]) ensQuiet = false;   // (the brass's timpani isn't a percussion section)
    }
    std::vector<bool> secQuiet((size_t) S, ensQuiet);   // 1.9.5: the ensemble is who plays: no percussion section at all
    for (int si = 0; si < S && si < (int) plan.sections.size(); ++si) {   // 1.19: a section with an ensemble of its own decides for itself
        const auto& sc = plan.sections[(size_t) si];
        if (sc.ensembleSec == -2) continue;
        bool q = sc.ensembleSec != 0; if (q) for (int k = 0; k < kParts; ++k) if (isDrum(k) && sc.partOnSec[(size_t) k]) q = false;
        secQuiet[(size_t) si] = q;
    }
    auto add = [&] (int k, double st, double len, int pitch, int vel, Art art = Art::Auto) {
        if (st < 0 || len <= 0.01) return;
        if (ensQuiet && !percIsWind(k)) { int si = 0; for (int j = 0; j < S; ++j) if (st >= info[(size_t) j].t0 - 1e-6) si = j; if (secQuiet[(size_t) si]) return; }
        PNote n; n.start = st; n.len = len; n.pitch = std::clamp(pitch, 0, 127); n.vel = std::clamp(vel, 1, 127); n.art = art; n.artAuto = art == Art::Auto;
        A.perc[(size_t) k].push_back(n);
    };
    auto key = [&] (int k, int which) { const int o = outOf[(size_t) k]; if (o >= 0) { const int v = outputAt(d, o).drumNotes[(size_t) which]; if (v >= 0) return v; } return cat[(size_t) k].keys[(size_t) which]; };
    auto fold = [&] (int k, int pitch) { const auto& c = cat[(size_t) k]; while (pitch < c.low && pitch + 12 <= 127) pitch += 12; while (pitch > c.high && pitch - 12 >= 0) pitch -= 12; return pitch; };
    auto chordPcsAt = [&] (double t) { if (const ChordSpan* c = s.chordAt(t + 1e-3)) { auto y = yourPcs(s, *c); return y.empty() ? orch::chordPcs(c->chord) : y; } return std::vector<int> {}; };   // 1.69.1: your colours too
    auto why = [&] (int k, int si, const std::string& w) { A.percWhy.push_back({k, si, w}); };
    // the tune in a section (the first instrument that plays the melody)
    auto tuneIn = [&] (int si) {
        std::vector<PNote> m;
        for (int p = 0; p < kParts; ++p) if (A.cells[(size_t) si][(size_t) p].role == Role::Melody) {
            for (auto& n : A.parts[(size_t) p]) if (n.start >= info[(size_t) si].t0 - 1e-6 && n.start < info[(size_t) si].t1 - 1e-6) m.push_back(n);
            break;
        }
        return m;
    };
    // pick one from candidates: those that can sound first, then the ones switched on; the same choice every time
    int pickSection = -1;   // 1.4.7: the section being picked for (instruments resting there are never picked)
    auto pick = [&] (const std::vector<int>& cands, uint32_t seed) -> int {
        std::vector<int> a, b;
        for (int k : cands) {
            if (percIsWind(k)) continue;
            if (pickSection >= 0 && percChoice(plan, pickSection, k).state == 0) continue;
            if (pickSection >= 0) { const auto& sp = plan.sections[(size_t) pickSection]; if (sp.percKept && std::find(sp.percPicked.begin(), sp.percPicked.end(), k) == sp.percPicked.end()) continue; }   // 1.4.9: only what it picked before
            if (sounds(k)) a.push_back(k); else if (on(k)) b.push_back(k);
        }
        const auto& v = !a.empty() ? a : b;
        if (v.empty()) return -1;
        return v[mix(seed) % v.size()];
    };
    // ---- 1.4.7: what the ideas and you chose: written first, and where anything is chosen Batuta picks nothing else
    // 1.4.11 (Rules 3 and 4): bars with an idea of their own (a percussion idea on a few bars) choose their own
    // percussion, with the rest of their section; Batuta's own picks stay out of those bars
    std::map<std::pair<int, int>, Plan> barPlans;   // (section, idea) -> the plan with that idea chosen there
    auto planAt = [&] (int si, int b) -> const Plan& {
        auto it = plan.barIdea.find(b);
        if (it == plan.barIdea.end() || it->second < 0 || it->second >= ideaCount(plan)) return plan;
        auto key2 = std::make_pair(si, it->second);
        auto f = barPlans.find(key2);
        if (f == barPlans.end()) { Plan one = plan; chooseIdea(one, one.sections[(size_t) si], it->second); f = barPlans.emplace(key2, std::move(one)).first; }
        return f->second;
    };
    std::vector<bool> chosenHere((size_t) S, false);
    std::set<int> chosenBars;   // bars where the ideas or you chose the percussion
    for (int si = 0; si < S; ++si) {
        const auto& sec = plan.sections[(size_t) si];
        for (int b = sec.startBar; b < sec.endBar; ++b) {
            auto it = plan.barIdea.find(b);
            if (it != plan.barIdea.end() && it->second >= 0 && it->second < ideaCount(plan) && ideaKind(ideaAt(plan, it->second)) == 3) chosenBars.insert(b);   // a percussion idea here
            if (sectionChoosesPerc(planAt(si, b), si) || sectionHasPercIdea(planAt(si, b), si)) chosenBars.insert(b);
        }
    }
    for (int si = 0; si < S; ++si) {
        const auto& I = info[(size_t) si];
        const auto& sec = plan.sections[(size_t) si];
        bool allBars = true; for (int b = sec.startBar; b < sec.endBar; ++b) allBars &= chosenBars.count(b) > 0;
        if (allBars && sec.endBar > sec.startBar) chosenHere[(size_t) si] = true;
        for (size_t kk = 0; kk < cat.size(); ++kk) {
            const int k = (int) kk;
            if (percIsWind(k) || !on(k)) continue;
            const bool tuned = cat[kk].tuned;
            int n0 = 0; bool yours = false; Figure lastF = Figure::Auto;
            for (int b = sec.startBar; b < sec.endBar; ++b) {
                const PercChoice c = percChoice(planAt(si, b), si, k);
                if (c.state != 1) continue;
                auto fold = [&] (int kk2, int pitch) { const auto& cc = cat[(size_t) kk2]; pitch += 12 * c.octave; while (pitch < cc.low && pitch + 12 <= 127) pitch += 12; while (pitch > cc.high && pitch - 12 >= 0) pitch -= 12; return pitch; };   // 1.16: your octave
                yours |= c.yours; lastF = c.figure;
                const double step = std::max(0.125, rateBeats(c.rate));
                const int vel = std::clamp(44 + c.level * 16 + (I.energy - 2) * 4, 20, 127);
                const Figure f = c.figure;
                const bool held = f == Figure::Sustain || f == Figure::Swell || f == Figure::Tremolo;
                const double b0 = s.barStart(b), bl = s.barLen(b), bt = 4.0 / std::max(1, s.denAt(b));
                if (held) {   // a roll (or a held chord on a tuned one) each bar; a swell grows into the next bar
                    if (tuned && f == Figure::Sustain) { const auto pcs = chordPcsAt(b0); for (size_t q = 0; q < pcs.size() && q < 3; ++q) add(k, b0, bl * 0.98, fold(k, 60 + pcs[q]), vel); }
                    else add(k, b0, bl * 0.98, tuned ? fold(k, 60 + (chordPcsAt(b0).empty() ? 0 : chordPcsAt(b0)[0])) : key(k, 0), vel, f == Figure::Swell ? Art::Swell : Art::Roll);
                    ++n0; continue;
                }
                if (f == Figure::Hits || f == Figure::March || f == Figure::Waltz) {   // on the strong beats
                    const int beats = std::max(1, (int) std::lround(bl / bt));
                    for (int q = 0; q < beats; ++q) {
                        const bool strong = q == 0 || (beats == 4 && q == 2) || (beats == 6 && q == 3);
                        if (f == Figure::Waltz ? q == 0 : !strong) continue;
                        const double t = b0 + q * bt;
                        if (tuned) { const auto pcs = chordPcsAt(t); for (size_t z = 0; z < pcs.size() && z < 3; ++z) add(k, t, bt * 0.9, fold(k, 72 + pcs[z]), vel + (q == 0 ? 8 : 0)); }
                        else add(k, t, bt * 0.5, key(k, q == 0 ? 0 : 1), vel + (q == 0 ? 10 : 0), q == 0 ? Art::Marcato : Art::Hit);
                        ++n0;
                    }
                    continue;
                }
                if (tuned && f == Figure::Line) {   // the tune, in its range
                    for (auto& n : tuneIn(si)) if (n.start >= b0 - 1e-6 && n.start < b0 + bl - 1e-6) { add(k, n.start, n.len, fold(k, n.pitch), vel); ++n0; }
                    continue;
                }
                // steady figures (pulse, ostinato, arpeggios, runs...): the rate, accented on the beats
                long j = 0;
                for (double t = b0; t < b0 + bl - 1e-6; t += step, ++j) {
                    const bool onBeat = std::abs((t - b0) / bt - std::round((t - b0) / bt)) < 1e-6;
                    if (f == Figure::Ostinato && (j % 4) == 1) continue;   // a pattern, not just a stream: x.xx
                    if (tuned) {
                        const auto pcs = chordPcsAt(t);
                        if (pcs.empty()) continue;
                        std::vector<int> ladder; for (int o = 5; o <= 7 && ladder.size() < 8; ++o) for (int pc : pcs) { const int q = fold(k, 12 * o + pc); if (std::find(ladder.begin(), ladder.end(), q) == ladder.end()) ladder.push_back(q); }
                        std::sort(ladder.begin(), ladder.end());
                        const int idx = movesInKey(f) ? batuta::moveIndex(arpKindOf(f), batuta::moveVariation(c.moveShape, 1), j, (int) ladder.size()) : isArpFigure(f) ? batuta::arpIndex(arpKindOf(f), j, (int) ladder.size()) : f == Figure::Pulse ? 0 : (int) (j % (long) ladder.size());   // 1.69.1: a moving idea's own line
                        if (f == Figure::Pulse) { for (size_t z = 0; z < ladder.size() && z < 2; ++z) add(k, t, step * 0.8, ladder[z], vel + (onBeat ? 6 : -6)); }
                        else add(k, t, step * 0.9, ladder[(size_t) idx], vel + (onBeat ? 6 : -6));
                    } else add(k, t, step * 0.5, key(k, 0), vel + (onBeat ? 8 : -8), onBeat ? Art::Marcato : Art::Hit);
                    ++n0;
                }
            }
            if (n0) why(k, si, yours ? std::string("your choice: ") + figureName(lastF) : std::string("the idea: ") + figureName(lastF));
        }
    }
    std::vector<size_t> chosenCount(cat.size()); for (size_t k = 0; k < cat.size(); ++k) chosenCount[k] = A.perc[k].size();
    // ---- section by section
    for (int si = 0; si < S; ++si) {
        const auto& I = info[(size_t) si];
        const auto& sec = plan.sections[(size_t) si];
        pickSection = si;
        if (chosenHere[(size_t) si]) continue;   // 1.4.7: the idea or you chose the percussion here
        // 1.9.2: the percussion section plays only what an idea (or you, in Sections) asks for. Batuta adds none of its
        // own: picking an idea never fires instruments it doesn't name (before, a marimba or a tambourine joined
        // the same pattern over everything)
        if (!plan.batutaPerc) continue;
        // 1.4.9: from the idea's name (a copy of yours, "... (mine)", picks the same as the original)
        uint32_t ideaSeed = 0; { std::string nm = sec.idea >= 0 && sec.idea < ideaCount(plan) ? ideaAt(plan, sec.idea).name : std::string(); const auto cut = nm.find(" (mine)"); if (cut != std::string::npos) nm = nm.substr(0, cut); for (char ch : nm) ideaSeed = ideaSeed * 131u + (uint8_t) ch; }
        const uint32_t seed = (uint32_t) si * 7919u + (uint32_t) sec.startBar * 104729u + ideaSeed * 31u;
        const int bars = sec.endBar - sec.startBar;
        auto barT = [&] (int b) { return s.barStart(b); };
        auto beatLen = [&] (int b) { return 4.0 / std::max(1, s.denAt(b)); };
        const int base = 46 + I.energy * 16;   // velocity
        // 1. a sparkle in quiet sections
        if (I.energy <= 1 || (I.energy == 2 && (bright || col == Colour::Transparent))) {
            const int k = pick({kTriangle, kFingerCym, kCrotales, kVibes, kChimes, kSizzle}, seed + 1);
            if (k >= 0) {
                const int kind = cat[(size_t) k].kind;
                if (kind == kTriangle) { for (int b = sec.startBar; b < sec.endBar; b += 2) add(k, barT(b), 1.0, key(k, 0), base); why(k, si, "a ting every other bar"); }
                else if (kind == kFingerCym) { for (int b = sec.startBar; b < sec.endBar; b += 4) add(k, barT(b), 2.0, key(k, 0), base - 6); why(k, si, "a soft ring every four bars"); }
                else if (kind == kSizzle) { for (int b = sec.startBar; b < sec.endBar; b += 8) add(k, barT(b), 4.0, key(k, 0), base - 8); why(k, si, "a long shimmer at the phrase starts"); }
                else if (kind == kChimes) { add(k, I.t0, 4.0, key(k, 0), base - 6); why(k, si, "wind chimes as the section opens"); }
                else if (kind == kCrotales) {
                    for (auto& n : tuneIn(si)) { const double ph = n.start - std::floor(n.start + 1e-9); if (ph < 1e-3 && n.len >= 0.9) add(k, n.start, 1.5, fold(k, n.pitch + 24), base); }
                    why(k, si, "rings the tune's long notes, high");
                } else if (kind == kVibes) {
                    for (auto& ch : s.chords) {
                        if (ch.end <= I.t0 || ch.start >= I.t1 || !ch.chord.valid()) continue;
                        const auto pcs = orch::chordPcs(ch.chord);
                        int prev = 60; for (size_t i = 0; i < pcs.size() && i < 3; ++i) { int pp = fold(k, 60 + pcs[i]); if (pp < prev) pp += 12; prev = fold(k, pp); add(k, std::max(ch.start, I.t0), std::min(ch.end, I.t1) - std::max(ch.start, I.t0), prev, base - 10); }
                    }
                    why(k, si, "holds the chords, softly");
                }
            }
        }
        // 2. the groove in sections that move
        if (I.energy >= 2 && (I.driving || I.energy >= 3)) {
            const int n = I.energy >= 3 ? 2 : 1;
            int used = -1;
            for (int j = 0; j < n; ++j) {
                int k;
                if (I.triple) k = pick({kCastanets, kTambourine, kShaker, kWoodblock}, seed + 11 + (uint32_t) j * 5);
                else if (bright && I.energy >= 3) k = pick({kSleigh, kTambourine, kShaker}, seed + 11 + (uint32_t) j * 5);
                else k = pick({kShaker, kTambourine, kCabasa, kWoodblock}, seed + 11 + (uint32_t) j * 5);
                if (k < 0 || k == used) continue;
                used = k;
                const int kind = cat[(size_t) k].kind;
                const bool slow = s.bpm < 100;
                for (int b = sec.startBar; b < sec.endBar; ++b) {
                    const double bt = barT(b), bl = beatLen(b); const int beats = s.numAt(b);
                    if (kind == kShaker || kind == kCabasa) {
                        const double st = slow || kind == kCabasa ? bl / 4 : bl / 2;
                        int i = 0; for (double t = bt; t < bt + beats * bl - 1e-6; t += st, ++i) add(k, t, st * 0.8, key(k, 0), base - 12 + (i % 2 ? 6 : -4));
                    } else if (kind == kTambourine) {
                        for (int q = 1; q < beats; q += 2) add(k, bt + q * bl, bl / 2, key(k, 0), base + 4);
                        if (I.energy >= 4) for (int q = 0; q < beats * 2; ++q) if (q % 4 != 2) add(k, bt + q * bl / 2, bl / 4, key(k, 1), base - 16);
                    } else if (kind == kSleigh) {
                        for (int q = 0; q < beats * 2; ++q) add(k, bt + q * bl / 2, bl / 2 * 0.9, key(k, 0), base - 8 + (q % 2 ? -6 : 4));
                    } else if (kind == kWoodblock) {
                        for (int q = 0; q < beats; ++q) add(k, bt + q * bl, bl / 2, key(k, q == 0 ? 0 : 1), base + (q == 0 ? 6 : -6));
                    } else if (kind == kCastanets) {
                        add(k, bt, bl / 3, key(k, 0), base); add(k, bt + bl / 3, bl / 3, key(k, 0), base - 10); add(k, bt + 2 * bl / 3, bl / 3, key(k, 0), base - 6);
                        if (beats >= 3) add(k, bt + 2 * bl, bl / 2, key(k, 0), base - 4);
                    }
                }
                why(k, si, kind == kTambourine ? "on the backbeat" : kind == kWoodblock ? "on the beat" : kind == kCastanets ? "a Spanish figure on the downbeat" : kind == kSleigh ? "festive eighths" : "keeps the eighths moving");
            }
        }
        // 3. latin sections: the bells and the scrape
        if (I.latin && I.energy >= 2) {
            const int bell = pick({kAgogo, kCowbell, kGankogui}, seed + 21);
            if (bell >= 0) {
                for (int b = sec.startBar; b < sec.endBar; ++b) {
                    const double bt = barT(b), bl = beatLen(b); const int beats = s.numAt(b);
                    if (cat[(size_t) bell].kind == kCowbell) { for (int q = 0; q < beats; ++q) add(bell, bt + q * bl, bl / 2, key(bell, 0), base - (q ? 8 : 0)); }
                    else { static const double pat[] = {0, 1, 1.5, 2.5, 3}; int i = 0; for (double t : pat) if (t < beats) add(bell, bt + t * bl, bl / 2, key(bell, i++ % 2), base - (i % 2 ? 4 : 10)); }
                }
                why(bell, si, "the bell pattern");
            }
            const int cl = pick({kClaves, kGuiro, kTimbales}, seed + 23);
            if (cl >= 0) {
                const int kind = cat[(size_t) cl].kind;
                for (int b = sec.startBar; b < sec.endBar; ++b) {
                    const double bt = barT(b), bl = beatLen(b);
                    if (kind == kClaves) { static const double a[] = {0, 1.5, 3}, c2[] = {1, 2}; if ((b - sec.startBar) % 2 == 0) for (double t : a) add(cl, bt + t * bl, bl / 2, key(cl, 0), base); else for (double t : c2) add(cl, bt + t * bl, bl / 2, key(cl, 0), base); }
                    else if (kind == kGuiro) { add(cl, bt, bl, key(cl, 1), base - 10); add(cl, bt + 2 * bl, bl * 0.5, key(cl, 0), base - 14); add(cl, bt + 2.5 * bl, bl * 0.5, key(cl, 0), base - 14); }
                    else if (kind == kTimbales && (b - sec.startBar) % 4 == 3) { for (int q = 0; q < 4; ++q) add(cl, bt + 3 * bl + q * bl / 4, bl / 4, key(cl, q % 2), base - 4 + q * 3); }
                }
                why(cl, si, kind == kClaves ? "the clave, 3-2" : kind == kGuiro ? "the scrape" : "a fill every four bars");
            }
            const int acc = pick({kVibraslap, kJawbone}, seed + 25);
            if (acc >= 0) { for (int b = sec.startBar + 3; b < sec.endBar; b += 4) add(acc, barT(b) + (s.numAt(b) - 1) * beatLen(b), beatLen(b), key(acc, 0), base); why(acc, si, "an accent at the end of each phrase"); }
        }
        // 4. tuned percussion with the orchestra
        if (I.energy >= 2) {
            const int k = I.energy >= 3 && (bright || epic || I.driving) ? pick({kXylo, kMarimba}, seed + 31) : pick(std::vector<int> {kMarimba}, seed + 31);
            if (k >= 0 && cat[(size_t) k].kind == kXylo) {
                for (auto& n : tuneIn(si)) add(k, n.start, std::min(n.len, 0.4), fold(k, n.pitch + 12), base);
                why(k, si, "doubles the tune, an octave up, short");
            } else if (k >= 0) {
                for (int b = sec.startBar; b < sec.endBar; ++b) {
                    const double bt = barT(b), bl = beatLen(b); const int beats = s.numAt(b);
                    for (int q = 0; q < beats * 2; ++q) {
                        const double t = bt + q * bl / 2; const auto pcs = chordPcsAt(t); if (pcs.empty()) continue;
                        static const int order[] = {0, 2, 1, 2};
                        add(k, t, bl / 2 * 0.9, fold(k, 57 + pcs[(size_t) order[q % 4] % pcs.size()]), base - 10 + (q % 2 ? -4 : 2));
                    }
                }
                why(k, si, "broken chords in eighths");
            }
        }
        // 5. the big moments: the climax and the end
        if (I.climax || (I.energy >= 4 && epic)) {
            const int k = pick({kPiatti, kTamTam, kGong, kBells}, seed + 41);
            if (k >= 0) {
                const int kind = cat[(size_t) k].kind;
                if (kind == kBells) { const auto pcs = chordPcsAt(I.t0); const int root = pcs.empty() ? 0 : pcs[0]; add(k, I.t0, 4.0, fold(k, 60 + root), 110); add(k, I.t0, 4.0, fold(k, 67 + root), 96); why(k, si, "the bells on the climax"); }
                else if (kind == kPiatti) { for (int b = sec.startBar; b < sec.endBar; b += 4) add(k, barT(b), 2.0, key(k, 0), b == sec.startBar ? 120 : 100); why(k, si, "clash on the downbeats"); }
                else { add(k, I.t0, 6.0, key(k, 0), 112); why(k, si, kind == kGong ? "the gong opens the climax" : "the tam-tam under the climax"); }
            }
            if (epic || I.driving) {
                const int k2 = pick({kFieldDrum, kAnvil}, seed + 43);
                if (k2 >= 0 && cat[(size_t) k2].kind == kFieldDrum) {
                    for (int b = sec.startBar; b < sec.endBar; ++b) { const double bt = barT(b), bl = beatLen(b); for (int q = 0; q < s.numAt(b) * 2; ++q) add(k2, bt + q * bl / 2, bl / 4, key(k2, 0), base - 6 + (q == 0 ? 16 : q % 2 ? -6 : 4)); }
                    why(k2, si, "a field drum drives the eighths");
                } else if (k2 >= 0) { for (int b = sec.startBar + 1; b < sec.endBar; b += 2) add(k2, barT(b), 0.5, key(k2, 0), 112); why(k2, si, "the anvil, every other bar"); }
            }
        }
        if (I.last && bars > 0) {   // the final chord
            const double end = std::max(I.t0, I.t1 - beatLen(sec.endBar - 1) * s.numAt(sec.endBar - 1));
            const std::vector<int> endCands = dark || epic ? std::vector<int> {kTamTam, kGong, kBells} : warm ? std::vector<int> {kBells, kShipsBell, kMarkTree} : std::vector<int> {kBells, kMarkTree, kSusCym};
            const int k = pick(endCands, seed + 51);
            if (k >= 0) {
                const int kind = cat[(size_t) k].kind;
                if (kind == kBells) { const auto pcs = chordPcsAt(end); add(k, end, 4.0, fold(k, 60 + (pcs.empty() ? 0 : pcs[0])), 100); }
                else if (kind == kSusCym) add(k, end - 2.0, 2.0, key(k, 0), 70, Art::Roll);
                else add(k, end, 4.0, key(k, 0), kind == kMarkTree ? 70 : 104);
                why(k, si, "the last chord");
            }
        }
        // 6. into a bigger section: a swell, a gliss, a fill
        if (I.intoBigger && bars > 0) {
            const int lb = sec.endBar - 1; const double bt = barT(lb), bl = beatLen(lb); const int beats = s.numAt(lb);
            const int k = pick({kSusCym, kMarkTree, kRototoms, kTempleBlocks, kRatchet, kTimbales}, seed + 61);
            if (k >= 0) {
                const int kind = cat[(size_t) k].kind;
                if (kind == kSusCym) { add(k, bt, beats * bl, key(k, 0), 64, Art::Roll); why(k, si, "a cymbal swell into the next section"); }
                else if (kind == kMarkTree) { add(k, bt + std::max(0, beats - 2) * bl, 2 * bl, key(k, 0), 76); why(k, si, "a mark tree gliss into the next section"); }
                else if (kind == kRatchet) { add(k, bt + std::max(0, beats - 1) * bl, bl, key(k, 0), 96); why(k, si, "a ratchet into the next section"); }
                else {
                    for (int q = 0; q < 8; ++q) { const double t = bt + std::max(0, beats - 2) * bl + q * bl / 4; add(k, t, bl / 4, key(k, std::min(2, q / 3)), 70 + q * 5); }
                    why(k, si, "a fill into the next section");
                }
            }
        }
        // 7. a soft beginning
        if (I.first && I.energy <= 1) {
            const int k = pick({kRainStick, kChimes, kMarkTree}, seed + 71);
            if (k >= 0 && A.perc[(size_t) k].empty()) { add(k, I.t0, 4.0, key(k, 0), 60); why(k, si, "the opening colour"); }
        }
    }
    // 1.4.11: Batuta's own picks stay out of the bars where the ideas or you chose the percussion
    if (!chosenBars.empty()) for (size_t k = 0; k < cat.size(); ++k) {
        if (percIsWind((int) k)) continue;
        auto& v = A.perc[k];
        size_t w = chosenCount[k];
        for (size_t i = chosenCount[k]; i < v.size(); ++i) if (!chosenBars.count(s.barAt(v[i].start + 1e-6))) v[w++] = v[i];
        v.resize(w);
    }
    // 1.69.4: the bass clarinet and the contrabassoon are written as the orchestra's parts (they doubled the bass here)
    for (auto& v : A.perc) std::sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
}

} // namespace bt
