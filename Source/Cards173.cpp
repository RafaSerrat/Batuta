// Batuta 1.73: the KEEP MY VOICES and MY PALETTE cards (Podium, the bars you picked).
#include "Editor.h"
#include "State.h"

using namespace bt;
using namespace look;

namespace {
const juce::Colour kVoice[] = {juce::Colour(0xffE85C46), juce::Colour(0xff50BE78), juce::Colour(0xff5A96EB), juce::Colour(0xffBE78DC), juce::Colour(0xffE6AA3C), juce::Colour(0xff5ACDCD)};
juce::String barsText(int a, int b) { return b - a == 1 ? "Bar " + juce::String(a + 1) : "Bars " + juce::String(a + 1) + U8("\xe2\x80\x93") + juce::String(b); }
juce::String noteName(int p) { static const char* n[] = {"C", "C\xe2\x99\xaf", "D", "E\xe2\x99\xad", "E", "F", "F\xe2\x99\xaf", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B"}; return juce::String::fromUTF8(n[((p % 12) + 12) % 12]) + juce::String(p / 12 - 2); }   // Logic's names: middle C (60) is C3
// the voices, each in its colour, from beat 0 over `beats`
void voicesRoll(juce::Graphics& g, juce::Rectangle<float> r, const VoiceSplit& v, double t0, double beats, double barLen) {
    g.setColour(juce::Colour(0xff21170D)); g.fillRoundedRectangle(r, 4);
    g.setColour(line); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1);
    if (v.voices <= 0 || beats <= 0) return;
    int lo = 127, hi = 0; for (auto& vv : v.notes) for (auto& n : vv) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
    lo -= 2; hi += 2;
    const float rowH = std::min(5.0f, (r.getHeight() - 8) / (float) std::max(1, hi - lo + 1));
    const float top = r.getCentreY() - rowH * (hi - lo + 1) / 2;
    for (double b = barLen; b < beats - 1e-6; b += barLen) { g.setColour(line); g.fillRect((float) (r.getX() + r.getWidth() * b / beats), r.getY() + 3, 1.0f, r.getHeight() - 6); }
    g.saveState(); g.reduceClipRegion(r.reduced(2).toNearestInt());
    for (int k = 0; k < v.voices; ++k) {
        g.setColour(kVoice[k % 6]);
        for (auto& n : v.notes[(size_t) k]) {
            const float x = r.getX() + 4 + (float) ((r.getWidth() - 8) * (n.start - t0) / beats), w = std::max(2.0f, (float) ((r.getWidth() - 8) * n.len / beats) - 1);
            g.fillRoundedRectangle(x, top + (hi - n.pitch) * rowH, w, std::max(2.0f, rowH - 1), 1.5);
        }
    }
    g.restoreState();
}
}

// ================================================================ KEEP MY VOICES
class KeepVoicesCard : public Overlay {
public:
    KeepVoicesCard(BatutaEditor& e, int a, int b) : Overlay(e), from(a), to(b) { card = {170, 56, 940, 680}; refresh(); }
    ~KeepVoicesCard() override { ed.proc.stopAudition(); }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        const auto& d = ed.proc.doc();
        const float L = card.getX() + 34, T = card.getY(), W = card.getWidth() - 68;
        const bool none = v.voices <= 0;
        cardHead(g, barsText(from, to), "Keep my voices",
                 none ? U8("One note at a time here: nothing to split. Pick bars where you play chords (your piano part).")
                      : juce::String(v.found) + U8(" voices found in your piano part. Each one goes to its own instrument, exactly as you played it."));
        // the orchestration colours
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f, Weight::Semibold));
        tDrawText(g, "ORCHESTRATION", juce::Rectangle<float>(L, T + 90, 110, 28), juce::Justification::centredLeft);
        float x = L + 118;
        const auto& cs = voiceColours();
        for (int c = 0; c <= (int) cs.size(); ++c) {
            const juce::String n = c < (int) cs.size() ? juce::String(cs[(size_t) c].name) : juce::String("Choose each");
            auto r = juce::Rectangle<float>(x, T + 90, textWidth(ui(11.5f, Weight::Semibold), n) + 24, 28);
            chip(g, r, n, (c == colour && !own) || (c == (int) cs.size() && own) ? ChipStyle::On : ChipStyle::Off, hov(r), 6, 8.0f);
            if (c < (int) cs.size()) hit(r, [this, c] { colour = c; own = false; mine.clear(); refresh(); }, juce::String(cs[(size_t) c].name) + ": " + cs[(size_t) c].says);
            else hit(r, [this] { own = true; repaint(); }, "Pick each voice's instrument yourself (the menus on the right)");
            x += r.getWidth() + 7;
        }
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f, Weight::Semibold));
        tDrawText(g, "VOICES", juce::Rectangle<float>(L, T + 126, 110, 28), juce::Justification::centredLeft);
        x = L + 118;
        for (int k = 0; k <= 6; ++k) {
            if (k == 1) continue;
            const juce::String n = k == 0 ? "Auto (" + juce::String(std::max(1, v.found)) + ")" : juce::String(k);
            auto r = juce::Rectangle<float>(x, T + 126, std::max(32.0f, textWidth(ui(11.5f, Weight::Semibold), n) + 24), 28);
            chip(g, r, n, want == k ? ChipStyle::On : ChipStyle::Off, hov(r), 6, 8.0f);
            hit(r, [this, k] { want = k; mine.clear(); refresh(); }, k == 0 ? juce::String("As many voices as you hold notes at once") : juce::String(k) + " voices (more than you hold: some stay quiet; fewer: the inner notes share a voice)");
            x += r.getWidth() + 7;
        }
        // the voices
        float y = T + 168;
        const float rowH = v.voices > 5 ? 46.0f : 50.0f;
        for (int k = 0; k < v.voices; ++k) {
            auto r = juce::Rectangle<float>(L, y, W, rowH);
            optionBox(g, r, false);
            g.setColour(kVoice[k % 6]); g.fillEllipse(r.getX() + 14, r.getCentreY() - 5, 10, 10);
            const juce::String nm = "Voice " + juce::String(k + 1) + (k == 0 ? U8(" \xc2\xb7 top") : k == v.voices - 1 ? U8(" \xc2\xb7 bottom") : "");
            g.setColour(text); g.setFont(ui(13.5f, Weight::Semibold)); tDrawText(g, nm, juce::Rectangle<float>(r.getX() + 34, r.getY() + 7, 300, 18), juce::Justification::centredLeft);
            const auto rg = v.range[(size_t) k];
            const juce::String sub = (v.roles[(size_t) k] == LineRole::Melody ? U8("your tune \xc2\xb7 ") : v.roles[(size_t) k] == LineRole::Bass ? U8("your bass \xc2\xb7 ") : juce::String())
                                   + (v.notes[(size_t) k].empty() ? juce::String("no notes here") : noteName(rg.first) + U8("\xe2\x80\x93") + noteName(rg.second)) + U8(" \xc2\xb7 ") + juce::String((int) v.notes[(size_t) k].size()) + " notes";
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.5f)); tDrawText(g, sub, juce::Rectangle<float>(r.getX() + 34, r.getY() + 25, 420, 16), juce::Justification::centredLeft, true);
            const int p = playerOf(k);
            auto dd = juce::Rectangle<float>(r.getX() + 428, r.getY() + (rowH - 28) / 2, 230, 28);
            chip(g, dd, juce::String(part(p).name) + U8("  \xe2\x96\xbe"), ChipStyle::Off, hov(dd), 6, 8.5f);
            hit(dd, [this, k, dd] { instrumentMenu(k, dd); }, "The instrument for this voice");
            int share = 0; for (int q = 0; q < v.voices; ++q) share += playerOf(q) == p ? 1 : 0;
            juce::String tag = share > 1 ? juce::String("divisi") : juce::String();
            if (k == 0 && !own && colour >= 0 && colour < (int) cs.size() && cs[(size_t) colour].topDouble >= 0) tag = juce::String("+ ") + part(cs[(size_t) colour].topDouble).name;
            const auto& pd = part(p); int out = 0; for (auto& n : v.notes[(size_t) k]) out += n.pitch < pd.low || n.pitch > pd.high ? 1 : 0;
            if (out > 0) tag = juce::String(out) + U8(" out of its range: moved an octave");
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(11.0f)); tDrawText(g, tag, juce::Rectangle<float>(dd.getRight() + 12, r.getY(), 200, rowH), juce::Justification::centredLeft, true);
            auto pl = juce::Rectangle<float>(r.getRight() - 44, r.getY() + (rowH - 28) / 2, 30, 28);
            const bool hearing = ed.proc.auditioning() && heard == k;
            chip(g, pl, hearing ? U8("\xe2\x96\xa0") : U8("\xe2\x96\xb6"), hearing ? ChipStyle::On : ChipStyle::Off, hov(pl), 6, 9);
            hit(pl, [this, k] { hear(k); }, "Hear this voice alone on its instrument (the DAW stopped)");
            y += rowH + 6;
        }
        // the voices together, and what happens
        auto tr = juce::Rectangle<float>(L, card.getBottom() - 150, W * 0.62f, 86);
        sectionTitle(g, "Your voices", tr.translated(0, -20).withHeight(15));
        voicesRoll(g, tr, v, d.song.barStart(from), d.song.barStart(to) - d.song.barStart(from), d.song.barLen(from));
        auto all = juce::Rectangle<float>(tr.getRight() - 40, tr.getY() - 24, 40, 20);
        const bool hearingAll = ed.proc.auditioning() && heard == -1;
        chip(g, all, hearingAll ? U8("\xe2\x96\xa0") : U8("\xe2\x96\xb6 All"), hearingAll ? ChipStyle::On : ChipStyle::Off, hov(all), 5, 8);
        hit(all, [this] { hear(-1); }, "Hear these bars with your voices (and the idea around them, when it's on)");
        const int si = sectionAt(d.plan, from);
        const juce::String idea = si >= 0 ? s8(ideaAt(d.plan, d.plan.sections[(size_t) si].idea).name) : juce::String("The idea");
        bodyText(g, around ? idea + U8(" keeps playing around your voices; only the instruments you chose play your notes (the idea's players for the tune and the bass rest). Change a voice's instrument later in Your lines. One undo (Cmd+Z) goes back.")
                           : U8("Only your voices play in these bars: the rest of the orchestra rests there. Change a voice's instrument later in Your lines. One undo (Cmd+Z) goes back."),
                 {tr.getRight() + 20, tr.getY(), W - tr.getWidth() - 20, 86}, 12);
        auto tg = juce::Rectangle<float>(L, card.getBottom() - 50, 300, 32);
        chip(g, tg, around ? U8("\xe2\x9c\x93  The idea plays around my voices") : U8("Only my voices play here"), ChipStyle::Off, hov(tg), 6, 8.5f);
        hit(tg, [this] { around = !around; repaint(); }, "On: the idea keeps its rhythm, colours and drums around your voices. Off: only your voices play in these bars");
        auto back = juce::Rectangle<float>(card.getRight() - 34 - 320, card.getBottom() - 50, 154, 32);
        auto use = juce::Rectangle<float>(card.getRight() - 34 - 158, card.getBottom() - 50, 158, 32);
        chip(g, back, "Back", ChipStyle::Off, hov(back), 6, 8.5f); hit(back, [this] { close(); });
        chip(g, use, "Keep my voices", none ? ChipStyle::Off : ChipStyle::On, hov(use), 6, 8.5f);
        if (!none) hit(use, [this] { apply(); });
    }
    bool key(const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { close(); return true; } return false; }
    void auditSet(const char* what, int val) override { if (juce::String(what) == "colour") { colour = val; refresh(); } if (juce::String(what) == "voices") { want = val; refresh(); } }
private:
    int from, to, colour = 0, want = 0, heard = -2;
    bool own = false, around = true;
    VoiceSplit v;
    std::vector<int> auto_, mine;   // Batuta's choice per voice; yours (-1: Batuta's)
    void refresh() {
        v = findVoices(ed.proc.doc().song, from, to, want);
        auto_ = voicePlayers(v, colour);
        mine.resize((size_t) std::max(0, v.voices), -1);
        repaint();
    }
    int playerOf(int k) const { if (k < (int) mine.size() && mine[(size_t) k] >= 0) return mine[(size_t) k]; return k < (int) auto_.size() ? auto_[(size_t) k] : V1; }
    std::vector<std::vector<int>> players() const {
        std::vector<std::vector<int>> out;
        const auto& cs = voiceColours();
        for (int k = 0; k < v.voices; ++k) {
            out.push_back({playerOf(k)});
            if (k == 0 && !own && colour >= 0 && colour < (int) cs.size() && cs[(size_t) colour].topDouble >= 0 && cs[(size_t) colour].topDouble != playerOf(0)) out.back().push_back(cs[(size_t) colour].topDouble);
        }
        return out;
    }
    void instrumentMenu(int k, juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader("Voice " + juce::String(k + 1) + " played by");
        addInstrumentItems(m, 100, [] (int p) { return !isDrum(p) && p != Ti; }, [&] (int p) { return playerOf(k) == p; });
        ed.showMenu(m, where.translated(0, 4), [this, k] (int r) { if (r >= 100 && r < 100 + kParts) { if ((int) mine.size() <= k) mine.resize((size_t) k + 1, -1); mine[(size_t) k] = r - 100; own = true; repaint(); } });
    }
    void hear(int k) {
        auto& p = ed.proc;
        if (p.auditioning() && heard == k) { p.stopAudition(); heard = -2; repaint(); return; }
        if (p.hostPlaying()) { ed.toast("Stop your DAW first, then listen."); return; }
        Doc draft = p.doc();
        auto pl = players();
        if (k >= 0) { for (int q = 0; q < (int) pl.size(); ++q) if (q != k && playerOf(q) != playerOf(k)) pl[(size_t) q].clear(); }
        if (keepMyVoices(draft, from, to, want, pl, k < 0 && around) <= 0) return;
        p.auditionDoc(draft, -1, draft.song.barStart(from), draft.song.barStart(to), true);
        heard = k; repaint();
    }
    void apply() {
        ed.proc.stopAudition();
        const auto pl = players(); const int a = from, b = to, w = want; const bool ar = around;
        juce::String who; { std::vector<int> seen; for (auto& x : pl) if (!x.empty() && std::find(seen.begin(), seen.end(), x[0]) == seen.end()) seen.push_back(x[0]); for (size_t i = 0; i < seen.size(); ++i) who << (i ? (i + 1 == seen.size() ? " and " : ", ") : "") << juce::String(part(seen[i]).name).toLowerCase(); }
        const int nv = v.voices;
        auto& E = ed;
        close();
        int made = 0, moved = 0;
        E.proc.edit("Keep my voices", [&made, &moved, a, b, w, pl, ar] (Doc& dd) { made = keepMyVoices(dd, a, b, w, pl, ar, &moved); });
        if (made <= 0) { E.toast("Nothing to split in these bars.", 4); return; }
        E.toast(U8("Kept your ") + juce::String(nv) + " voices: " + who + "." + (ar ? U8(" The idea keeps playing around them.") : U8(" Only your voices play here."))
                + (moved > 0 ? " " + juce::String(moved) + U8(" notes moved an octave to fit their instrument.") : juce::String()) + U8(" They\xe2\x80\x99re in Your lines (the lines menu): change an instrument there. Cmd+Z to undo."), 8);
    }
};

// ================================================================ MY PALETTE (saved on this computer, for every song)
namespace palette {
juce::File file() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Batuta").getChildFile("palette.xml"); }
void ideaTo(juce::XmlElement& e, const Idea& idea) {
    using namespace state;
    e.setAttribute("name", str(idea.name)); e.setAttribute("says", str(idea.says)); e.setAttribute("family", str(idea.family)); e.setAttribute("mine", idea.mine);
    e.setAttribute("energy", idea.energy); e.setAttribute("density", idea.density); e.setAttribute("reg", idea.reg); e.setAttribute("swing", idea.swing); e.setAttribute("pack", str(idea.pack));
    for (auto& l : idea.layers) {
        auto* le = e.createNewChildElement("Layer");
        le->setAttribute("name", str(l.name)); le->setAttribute("says", str(l.says)); le->setAttribute("role", (int) l.role); le->setAttribute("figure", (int) l.figure);
        le->setAttribute("rate", (int) l.rate); le->setAttribute("level", l.level); le->setAttribute("octave", l.octave); le->setAttribute("art", (int) l.art);
        le->setAttribute("parts", joinNums(l.parts, [] (int x) { return juce::String(x); }));
        le->setAttribute("var", l.var); le->setAttribute("world", l.world);
        if (l.asPlayed) le->setAttribute("asPlayed", true);
        if (l.dblOct != 0) le->setAttribute("dblOct", l.dblOct);
        if (l.moveShape != 0) le->setAttribute("shape", l.moveShape);
        if (!l.perc.empty()) le->setAttribute("perc", joinNums(l.perc, [] (int x) { return juce::String(x); }));
    }
}
Idea ideaFrom(const juce::XmlElement& e) {
    using namespace state;
    Idea idea; idea.name = std8(e.getStringAttribute("name")); idea.says = std8(e.getStringAttribute("says")); idea.family = std8(e.getStringAttribute("family")); idea.mine = e.getBoolAttribute("mine");
    idea.pack = std8(e.getStringAttribute("pack"));
    idea.energy = (float) e.getDoubleAttribute("energy", 0.5); idea.density = (float) e.getDoubleAttribute("density", 0.5); idea.reg = (float) e.getDoubleAttribute("reg", 0.5); idea.swing = (float) e.getDoubleAttribute("swing", 0);
    for (auto* le : e.getChildWithTagNameIterator("Layer")) {
        Layer l; l.name = std8(le->getStringAttribute("name")); l.says = std8(le->getStringAttribute("says")); l.role = (Role) le->getIntAttribute("role"); l.figure = (Figure) le->getIntAttribute("figure");
        l.rate = (Rate) le->getIntAttribute("rate", -1); l.level = le->getIntAttribute("level", 2); l.octave = le->getIntAttribute("octave"); l.art = (Art) le->getIntAttribute("art", -1);
        for (double x : splitNums(le->getStringAttribute("parts"))) if ((int) x >= 0 && (int) x < kParts) l.parts.push_back((int) x);
        l.var = le->getIntAttribute("var", 0); l.world = le->getIntAttribute("world", 0);
        l.asPlayed = le->getBoolAttribute("asPlayed", false); l.dblOct = juce::jlimit(-1, 1, le->getIntAttribute("dblOct", 0)); l.moveShape = juce::jlimit(0, 95, le->getIntAttribute("shape", 0));
        for (double x : splitNums(le->getStringAttribute("perc"))) if ((int) x >= 0 && (int) x < (int) percCatalog().size()) l.perc.push_back((int) x);
        idea.layers.push_back(l);
    }
    return idea;
}
void tweakTo(juce::XmlElement& e, const IdeaTweak& t) {
    e.setAttribute("energy", t.energy); e.setAttribute("density", t.density); e.setAttribute("reg", t.reg); e.setAttribute("swing", t.swing);
    e.setAttribute("groups", juce::String(t.groupDb[0]) + "," + juce::String(t.groupDb[1]) + "," + juce::String(t.groupDb[2]) + "," + juce::String(t.groupDb[3])); e.setAttribute("shorts", t.shortsDb);
    juce::String tr; for (auto& [p, db] : t.trackDb) tr << p << "=" << db << ","; e.setAttribute("tracks", tr);
}
IdeaTweak tweakFrom(const juce::XmlElement& e) {
    IdeaTweak t; t.energy = (float) e.getDoubleAttribute("energy", -1); t.density = (float) e.getDoubleAttribute("density", -1); t.reg = (float) e.getDoubleAttribute("reg", -1); t.swing = (float) e.getDoubleAttribute("swing", -1);
    const auto g = state::splitNums(e.getStringAttribute("groups")); for (size_t i = 0; i < 4 && i < g.size(); ++i) t.groupDb[i] = (float) juce::jlimit(-120.0, 4.0, g[i]);
    t.shortsDb = (float) juce::jlimit(-24.0, 0.0, e.getDoubleAttribute("shorts", 0));
    for (auto& pr : juce::StringArray::fromTokens(e.getStringAttribute("tracks"), ",", "")) if (pr.containsChar('=')) t.trackDb[pr.upToFirstOccurrenceOf("=", false, false).getIntValue()] = (float) juce::jlimit(-124.0, 124.0, pr.fromFirstOccurrenceOf("=", false, false).getDoubleValue());
    return t;
}
std::vector<PaletteEntry> load() {
    std::vector<PaletteEntry> out;
    auto x = juce::XmlDocument::parse(file());
    if (!x || !x->hasTagName("BatutaPalette")) return out;
    for (auto* e : x->getChildWithTagNameIterator("Entry")) {
        PaletteEntry p; p.name = state::std8(e->getStringAttribute("name"));
        p.colour = e->getIntAttribute("colour"); p.ensemble = e->getIntAttribute("ensemble"); p.changed = e->getIntAttribute("changed");
        auto& s = p.look;
        auto cells = juce::StringArray::fromTokens(e->getStringAttribute("cells"), ";", "");
        for (int i = 0; i < kParts && i < cells.size(); ++i) {
            auto f = juce::StringArray::fromTokens(cells[i], ":", ""); if (f.size() < 11) continue;
            auto& c = s.cells[(size_t) i];
            c.role = (Role) juce::jlimit(-1, (int) Role::Count - 1, f[0].getIntValue()); c.figure = (Figure) juce::jlimit(-1, (int) Figure::Count - 1, f[1].getIntValue()); c.art = (Art) juce::jlimit(-1, (int) Art::Count - 1, f[2].getIntValue());
            c.octave = juce::jlimit(-2, 2, f[3].getIntValue()); c.level = juce::jlimit(-1, 4, f[4].getIntValue()); c.players = juce::jlimit(0, 4, f[5].getIntValue()); c.dbl = juce::jlimit(0, 3, f[6].getIntValue());
            c.wheelLo = juce::jlimit(0, 100, f[7].getIntValue()); c.wheelHi = juce::jlimit(0, 100, f[8].getIntValue()); c.rate = (Rate) juce::jlimit(-1, (int) Rate::Count - 1, f[9].getIntValue()); c.also = juce::jlimit(0, 15, f[10].getIntValue());
        }
        const auto po = e->getStringAttribute("partOn"); for (int i = 0; i < kParts && i < po.length(); ++i) s.partOnSec[(size_t) i] = po[i] == '1';
        s.energySec = (float) e->getDoubleAttribute("energySec", -1); s.densitySec = (float) e->getDoubleAttribute("densitySec", -1); s.regSec = (float) e->getDoubleAttribute("regSec", -1); s.swingSec = (float) e->getDoubleAttribute("swingSec", -1);
        s.build = juce::jlimit(0, 2, e->getIntAttribute("build")); s.speed = juce::jlimit(-1, 1, e->getIntAttribute("speed")); s.percSpeed = juce::jlimit(-1, 1, e->getIntAttribute("percSpeed"));
        s.tuneOff = e->getBoolAttribute("tuneOff"); s.rhythmOff = e->getBoolAttribute("rhythmOff");
        s.flourish = juce::jlimit(-1, (int) builtInFlourishes().size() - 1, e->getIntAttribute("flourish", -1)); s.flourishBy = juce::jlimit(0, 5, e->getIntAttribute("flBy")); s.flourishWhere = juce::jlimit(-1, 4, e->getIntAttribute("flWhere", -1));
        for (double q : state::splitNums(e->getStringAttribute("flParts"))) if ((int) q >= 0 && (int) q < kParts) s.flourishParts.push_back((int) q);
        for (auto& t : juce::StringArray::fromTokens(e->getStringAttribute("percCells"), ";", "")) {
            auto f = juce::StringArray::fromTokens(t, ":", ""); if (f.size() < 7) continue;
            const int k = f[0].getIntValue(); if (k < 0 || k >= (int) percCatalog().size()) continue;
            PercCell c; c.mode = juce::jlimit(0, 2, f[1].getIntValue()); c.figure = (Figure) juce::jlimit(-1, (int) Figure::Count - 1, f[2].getIntValue()); c.rate = (Rate) juce::jlimit(-1, (int) Rate::Count - 1, f[3].getIntValue());
            c.level = juce::jlimit(-1, 4, f[4].getIntValue()); c.octave = juce::jlimit(-2, 2, f[5].getIntValue()); c.role = (Role) juce::jlimit(-1, (int) Role::Count - 1, f[6].getIntValue());
            s.percCells[k] = c;
        }
        for (auto* c : e->getChildIterator()) {
            if (c->hasTagName("Idea")) p.idea = ideaFrom(*c);
            else if (c->hasTagName("Lead")) { p.lead = ideaFrom(*c); p.hasLead = true; }
            else if (c->hasTagName("Perc")) { p.perc = ideaFrom(*c); p.hasPerc = true; }
            else if (c->hasTagName("IdeaTweak")) p.ideaTweak = tweakFrom(*c);
            else if (c->hasTagName("LeadTweak")) p.leadTweak = tweakFrom(*c);
        }
        if (!p.idea.layers.empty()) out.push_back(p);
    }
    return out;
}
bool save(const std::vector<PaletteEntry>& v) {
    juce::XmlElement x("BatutaPalette"); x.setAttribute("version", 1);
    for (auto& p : v) {
        auto* e = x.createNewChildElement("Entry");
        const auto& s = p.look;
        e->setAttribute("name", state::str(p.name)); e->setAttribute("colour", p.colour); e->setAttribute("ensemble", p.ensemble); e->setAttribute("changed", p.changed);
        juce::String cells; for (auto& c : s.cells) cells << (int) c.role << ":" << (int) c.figure << ":" << (int) c.art << ":" << c.octave << ":" << c.level << ":" << c.players << ":" << c.dbl << ":" << c.wheelLo << ":" << c.wheelHi << ":" << (int) c.rate << ":" << c.also << ";";
        e->setAttribute("cells", cells);
        juce::String po; for (int i = 0; i < kParts; ++i) po << (s.partOnSec[(size_t) i] ? "1" : "0"); e->setAttribute("partOn", po);
        e->setAttribute("energySec", s.energySec); e->setAttribute("densitySec", s.densitySec); e->setAttribute("regSec", s.regSec); e->setAttribute("swingSec", s.swingSec);
        e->setAttribute("build", s.build); e->setAttribute("speed", s.speed); e->setAttribute("percSpeed", s.percSpeed); e->setAttribute("tuneOff", s.tuneOff); e->setAttribute("rhythmOff", s.rhythmOff);
        e->setAttribute("flourish", s.flourish); e->setAttribute("flBy", s.flourishBy); e->setAttribute("flWhere", s.flourishWhere);
        e->setAttribute("flParts", state::joinNums(s.flourishParts, [] (int q) { return juce::String(q); }));
        juce::String pc; for (auto& [k, c] : s.percCells) pc << k << ":" << c.mode << ":" << (int) c.figure << ":" << (int) c.rate << ":" << c.level << ":" << c.octave << ":" << (int) c.role << ";";
        e->setAttribute("percCells", pc);
        ideaTo(*e->createNewChildElement("Idea"), p.idea);
        if (p.hasLead) ideaTo(*e->createNewChildElement("Lead"), p.lead);
        if (p.hasPerc) ideaTo(*e->createNewChildElement("Perc"), p.perc);
        tweakTo(*e->createNewChildElement("IdeaTweak"), p.ideaTweak);
        tweakTo(*e->createNewChildElement("LeadTweak"), p.leadTweak);
    }
    file().getParentDirectory().createDirectory();
    return x.writeTo(file());
}
}

class PaletteCard : public Overlay {
public:
    PaletteCard(BatutaEditor& e, int a, int b) : Overlay(e), from(a), to(b) { card = {170, 56, 940, 680}; entries = palette::load(); }
    ~PaletteCard() override { ed.proc.stopAudition(); }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        const auto& d = ed.proc.doc();
        const float L = card.getX() + 34, T = card.getY(), W = card.getWidth() - 68;
        cardHead(g, "My palette", "Your orchestrations, for every song", U8("Save how bars sound (the ideas, the players, your changes) and use it again in any song. Your notes never change."));
        const int si = sectionAt(d.plan, from);
        const auto now = si >= 0 ? paletteFrom(d, si, "") : PaletteEntry {};
        sectionTitle(g, "Save " + barsText(from, to).toLowerCase(), {L, T + 90, W, 15});
        auto sv = juce::Rectangle<float>(L, T + 112, 240, 32);
        chip(g, sv, U8("Save these bars as\xe2\x80\xa6"), si >= 0 ? ChipStyle::On : ChipStyle::Off, hov(sv), 6, 8.5f);
        if (si >= 0) hit(sv, [this] { saveAs(); }, "Give it a name: it's kept on this computer, in every song");
        {   // what it keeps
            float x = sv.getRight() + 14, y = T + 116;
            std::vector<juce::String> tags;
            if (si >= 0) {
                tags.push_back(U8("Idea \xc2\xb7 ") + s8(now.idea.name));
                if (now.hasLead) tags.push_back(U8("Lead \xc2\xb7 ") + s8(now.lead.name));
                if (now.hasPerc) tags.push_back(U8("Percussion \xc2\xb7 ") + s8(now.perc.name));
                if (now.ensemble >= 0 && now.ensemble < (int) ensembles().size()) tags.push_back(ensembles()[(size_t) now.ensemble].name);
                tags.push_back(U8("Colour \xc2\xb7 ") + juce::String(colourName((Colour) juce::jlimit(0, (int) Colour::Count - 1, now.colour))));
                if (now.look.speed) tags.push_back(speedName(now.look.speed));
                if (now.changed) tags.push_back(juce::String(now.changed) + (now.changed == 1 ? " instrument you changed" : " instruments you changed"));
            }
            for (auto& t : tags) {
                const float w = textWidth(ui(10.5f), t) + 20;
                if (x + w > L + W) { x = sv.getRight() + 14; y += 24; }
                if (y > T + 150) break;
                auto r = juce::Rectangle<float>(x, y, w, 20);
                g.setColour(juce::Colour(0xff20160F)); g.fillRoundedRectangle(r, 10); g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.14f)); g.drawRoundedRectangle(r.reduced(0.5f), 10, 1);
                g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(10.5f)); tDrawText(g, t, r, juce::Justification::centred);
                x += w + 6;
            }
        }
        float y = T + 186;
        sectionTitle(g, "Your palette", {L, y, 120, 15});
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(11.0f)); tDrawText(g, U8("\xc2\xb7  saved on this computer, in every song"), juce::Rectangle<float>(L + 92, y - 1, 400, 17), juce::Justification::centredLeft);
        y += 24;
        if (entries.empty()) bodyText(g, U8("Nothing saved yet. Pick bars that sound the way you like, then Save these bars as\xe2\x80\xa6"), {L, y + 6, W, 30}, 12.5f);
        const int maxRows = 7;
        for (int i = scroll; i < (int) entries.size() && i < scroll + maxRows; ++i) {
            const auto& e = entries[(size_t) i];
            auto r = juce::Rectangle<float>(L, y, W, 48);
            optionBox(g, r, i == justSaved);
            g.setColour(text); g.setFont(ui(13.5f, Weight::Semibold)); tDrawText(g, s8(e.name), juce::Rectangle<float>(r.getX() + 14, r.getY() + 6, 420, 18), juce::Justification::centredLeft, true);
            if (i == justSaved) { g.setColour(juce::Colour(0xffE8B66B)); g.setFont(ui(11.0f)); tDrawText(g, "just saved", juce::Rectangle<float>(r.getX() + 20 + textWidth(ui(13.5f, Weight::Semibold), s8(e.name)), r.getY() + 6, 100, 18), juce::Justification::centredLeft); }
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.5f)); tDrawText(g, s8(paletteSummary(e)), juce::Rectangle<float>(r.getX() + 14, r.getY() + 25, W - 280, 16), juce::Justification::centredLeft, true);
            auto pl = juce::Rectangle<float>(r.getRight() - 254, r.getY() + 10, 30, 28);
            const bool hearing = ed.proc.auditioning() && heard == i;
            chip(g, pl, hearing ? U8("\xe2\x96\xa0") : U8("\xe2\x96\xb6"), hearing ? ChipStyle::On : ChipStyle::Off, hov(pl), 6, 9);
            hit(pl, [this, i] { hear(i); }, "Hear these bars with it (the DAW stopped)");
            auto us = juce::Rectangle<float>(r.getRight() - 216, r.getY() + 10, 160, 28);
            chip(g, us, "Use on " + barsText(from, to).toLowerCase(), ChipStyle::Off, hov(us), 6, 8.5f);
            hit(us, [this, i] { use(i); }, "Put it on the bars you picked");
            auto more = juce::Rectangle<float>(r.getRight() - 46, r.getY() + 10, 32, 28);
            chip(g, more, U8("\xc2\xb7\xc2\xb7\xc2\xb7"), ChipStyle::Off, hov(more), 6, 9);
            hit(more, [this, i, more] { moreMenu(i, more); }, "Rename or delete");
            y += 56;
        }
        if ((int) entries.size() > maxRows) {
            auto up = juce::Rectangle<float>(L + W - 70, y + 2, 32, 24), dn = juce::Rectangle<float>(L + W - 32, y + 2, 32, 24);
            chip(g, up, U8("\xe2\x96\xb2"), ChipStyle::Off, hov(up), 5, 8); hit(up, [this] { scroll = std::max(0, scroll - maxRows); });
            chip(g, dn, U8("\xe2\x96\xbc"), ChipStyle::Off, hov(dn), 5, 8); hit(dn, [this] { scroll = std::min((int) entries.size() - 1, scroll + maxRows); });
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(11.0f)); tDrawText(g, juce::String(scroll + 1) + U8("\xe2\x80\x93") + juce::String(std::min((int) entries.size(), scroll + maxRows)) + " of " + juce::String((int) entries.size()), juce::Rectangle<float>(L, y + 2, 300, 24), juce::Justification::centredLeft);
        }
        bodyText(g, U8("Use puts the idea, its lead and percussion, the players and your instrument choices on the bars (a few bars of a section become their own, A.1). Your notes never change. One undo (Cmd+Z) goes back."),
                 {L, card.getBottom() - 56, W - 200, 40}, 11.5f);
        auto cl = juce::Rectangle<float>(card.getRight() - 34 - 158, card.getBottom() - 50, 158, 32);
        chip(g, cl, "Close", ChipStyle::Off, hov(cl), 6, 8.5f); hit(cl, [this] { close(); });
    }
    bool key(const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { close(); return true; } return false; }
private:
    int from, to, heard = -1, justSaved = -1, scroll = 0;
    std::vector<PaletteEntry> entries;
    void saveAs() {
        const auto& d = ed.proc.doc();
        const int si = sectionAt(d.plan, from);
        if (si < 0) return;
        const juce::String def = s8(ideaAt(d.plan, d.plan.sections[(size_t) si].idea).name) + (d.plan.sections[(size_t) si].lead >= 0 ? " + " + s8(ideaAt(d.plan, d.plan.sections[(size_t) si].lead).name) : juce::String());
        ed.askText("A name for this orchestration", def, [this, si] (const juce::String& t) {
            const auto nm = t.trim(); if (nm.isEmpty()) return;
            auto e = paletteFrom(ed.proc.doc(), si, nm.toStdString());
            entries.insert(entries.begin(), e); justSaved = 0; scroll = 0;
            if (!palette::save(entries)) ed.toast("Couldn't save the palette on this computer.", 5);
            else ed.toast(U8("Saved \xe2\x80\x9c") + nm + U8("\xe2\x80\x9d in your palette: it's there in every song."), 5);
            repaint();
        });
    }
    void use(int i) {
        if (i < 0 || i >= (int) entries.size()) return;
        ed.proc.stopAudition();
        const auto e = entries[(size_t) i]; const int a = from, b = to;
        auto& E = ed;
        close();
        int n = 0;
        E.proc.edit(U8("My palette: ") + s8(e.name), [&n, e, a, b] (Doc& dd) { n = usePalette(dd, a, b, e); });
        E.toast(n > 0 ? U8("\xe2\x80\x9c") + s8(e.name) + U8("\xe2\x80\x9d on ") + barsText(a, b).toLowerCase() + U8(". Cmd+Z to undo.") : juce::String("Those bars can't take it (a Silence)."), 6);
    }
    void hear(int i) {
        auto& p = ed.proc;
        if (p.auditioning() && heard == i) { p.stopAudition(); heard = -1; repaint(); return; }
        if (p.hostPlaying()) { ed.toast("Stop your DAW first, then listen."); return; }
        Doc draft = p.doc();
        usePalette(draft, from, to, entries[(size_t) i]);
        p.auditionDoc(draft, -1, draft.song.barStart(from), draft.song.barStart(to), true);
        heard = i; repaint();
    }
    void moreMenu(int i, juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addItem(1, U8("Rename\xe2\x80\xa6"));
        m.addItem(2, "Delete from my palette");
        ed.showMenu(m, where.translated(0, 4), [this, i] (int r) {
            if (i < 0 || i >= (int) entries.size()) return;
            if (r == 1) ed.askText("A new name", s8(entries[(size_t) i].name), [this, i] (const juce::String& t) { if (t.trim().isEmpty() || i >= (int) entries.size()) return; entries[(size_t) i].name = t.trim().toStdString(); palette::save(entries); repaint(); });
            if (r == 2) { const auto nm = s8(entries[(size_t) i].name); entries.erase(entries.begin() + i); justSaved = -1; palette::save(entries); ed.toast(U8("Deleted \xe2\x80\x9c") + nm + U8("\xe2\x80\x9d from your palette."), 4); repaint(); }
        });
    }
};

std::unique_ptr<Overlay> makeKeepVoicesCard(BatutaEditor& e, int a, int b) { return std::make_unique<KeepVoicesCard>(e, std::max(0, a), std::max(a + 1, b)); }
std::unique_ptr<Overlay> makePaletteCard(BatutaEditor& e, int a, int b) { return std::make_unique<PaletteCard>(e, std::max(0, a), std::max(a + 1, b)); }
