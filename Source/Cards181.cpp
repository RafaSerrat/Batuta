// Batuta 1.81: MAKE IT AN IDEA. Notes you played (a figure: a bar or a few) become an idea of yours: it plays that figure
// on every chord, in the song and live (hold a chord: it plays on it), on the instruments that played it.
#include "Editor.h"
#include "State.h"

using namespace bt;
using namespace look;

namespace {
juce::File packsFolder181() { return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Idea Packs"); }
// your library (Ideas > Packs > From your library): the same file and format as the Ideas page writes
bool keepInLibrary(const Idea& idea) {
    const auto f = packsFolder181().getChildFile("My library.batutapack");
    auto x = f.existsAsFile() ? juce::XmlDocument::parse(f) : nullptr;
    if (!x || !x->hasTagName("BatutaPack")) { x = std::make_unique<juce::XmlElement>("BatutaPack"); x->setAttribute("name", "My library"); x->setAttribute("version", "1.4.6"); }
    for (auto* e : x->getChildIterator()) if (e->getStringAttribute("name") == juce::String::fromUTF8(idea.name.c_str())) { x->removeChildElement(e, true); break; }
    auto* e = x->createNewChildElement("Idea");
    e->setAttribute("name", juce::String::fromUTF8(idea.name.c_str())); e->setAttribute("says", juce::String::fromUTF8(idea.says.c_str()));
    e->setAttribute("energy", idea.energy); e->setAttribute("density", idea.density); e->setAttribute("reg", idea.reg); e->setAttribute("swing", idea.swing);
    for (auto& l : idea.layers) {
        auto* le = e->createNewChildElement("Layer");
        le->setAttribute("name", juce::String::fromUTF8(l.name.c_str())); le->setAttribute("says", juce::String::fromUTF8(l.says.c_str()));
        le->setAttribute("role", (int) l.role); le->setAttribute("figure", (int) l.figure); le->setAttribute("rate", (int) l.rate);
        le->setAttribute("level", l.level); le->setAttribute("octave", l.octave); le->setAttribute("art", (int) l.art);
        juce::String ps; for (int p : l.parts) ps << (ps.isEmpty() ? "" : ",") << p;
        le->setAttribute("parts", ps);
        if (l.var != 0) le->setAttribute("var", l.var);
        if (l.dblOct != 0) le->setAttribute("dblOct", l.dblOct);
        if (l.asPlayed) le->setAttribute("asPlayed", true);
        if (!l.pattern.empty()) { le->setAttribute("pattern", juce::String(patternToText(l.pattern))); le->setAttribute("patBase", l.patBase); le->setAttribute("patBars", l.patBars); }
    }
    packsFolder181().createDirectory();
    return x->writeTo(f);
}
}

class MakeIdeaCard : public Overlay {
public:
    MakeIdeaCard(BatutaEditor& e, std::vector<SNote> ns) : Overlay(e), notes(std::move(ns)) {
        card = {190, 90, 900, 530};
        std::sort(notes.begin(), notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
        const auto& d = ed.proc.doc();
        parts = whoPlays(d, ed.proc.arrangement(), notes, &art);
        if (parts.empty()) parts = {V1};
        if (art == Art::Legato || art == Art::Sustain) art = Art::Auto;
        if (!notes.empty()) { bar0 = d.song.barAt(notes.front().start + 1e-6); bar1 = d.song.barAt(notes.back().start + 1e-6); si = sectionAt(d.plan, bar0); }
        if (si >= 0 && si < (int) d.plan.sections.size()) srcName = s8(sectionIdea(d.plan, d.plan.sections[(size_t) si]).name);
        name = "My figure";
        { int k = 1; auto taken = [&] (const juce::String& n) { for (auto& m : d.plan.mine) if (s8(m.name) == n) return true; return false; }; while (taken(name)) name = "My figure " + juce::String(++k); }
    }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        const auto& d = ed.proc.doc();
        const float L = card.getX() + 30, T = card.getY(), W = card.getWidth() - 60;
        cardHead(g, juce::String((int) notes.size()) + U8(" NOTES \xc2\xb7 ") + (bar1 > bar0 ? "BARS " + juce::String(bar0 + 1) + U8("\xe2\x80\x93") + juce::String(bar1 + 1) : "BAR " + juce::String(bar0 + 1)),
                 "Make it an idea", U8("Your figure plays on every chord, in the song and live (hold a chord: it plays on it). Your notes become the idea: they leave the sketch, the chords stay. In Ideas (Mine) and your library."));
        // the figure
        auto fr = juce::Rectangle<float>(L, T + 96, W, 120);
        optionBox(g, fr, false);
        if (!notes.empty()) {
            int lo = 127, hi = 0; for (auto& n : notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
            lo -= 2; hi += 2;
            const double t0 = d.song.barStart(bar0), t1 = std::max(d.song.barStart(bar1 + 1), t0 + 1);
            const float rh = (fr.getHeight() - 16) / (float) std::max(1, hi - lo + 1);
            for (int b = bar0; b <= bar1 + 1; ++b) { const float x = fr.getX() + 10 + (float) ((d.song.barStart(b) - t0) / (t1 - t0)) * (fr.getWidth() - 20); g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.1f)); g.drawVerticalLine((int) x, fr.getY() + 6, fr.getBottom() - 6); }
            for (auto& n : notes) {
                const float x = fr.getX() + 10 + (float) ((n.start - t0) / (t1 - t0)) * (fr.getWidth() - 20), w = std::max(4.0f, (float) (n.len / (t1 - t0)) * (fr.getWidth() - 20) - 1);
                g.setColour(juce::Colour(0xffE8B66B)); g.fillRoundedRectangle(x, fr.getY() + 8 + (hi - n.pitch) * rh, w, std::max(3.0f, rh - 1), 2);
            }
        }
        float y = fr.getBottom() + 18;
        auto label = [&] (const juce::String& t) { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f, Weight::Semibold)); tDrawText(g, t, juce::Rectangle<float>(L, y, 150, 30), juce::Justification::centredLeft); };
        // its name
        label("NAME");
        auto nr = juce::Rectangle<float>(L + 150, y, 320, 30);
        chip(g, nr, name + U8("  \xe2\x9c\x8e"), ChipStyle::Off, hov(nr), 6, 8.5f);
        hit(nr, [this] { ed.askText("Name of your idea", name, [this] (const juce::String& t) { if (t.trim().isNotEmpty()) name = t.trim(); repaint(); }); }, "Its name in Ideas (Mine) and in your library");
        y += 40;
        // who plays it
        label("PLAYED BY");
        juce::String who; for (size_t i = 0; i < parts.size(); ++i) who << (i ? " + " : "") << part(parts[i]).name;
        auto pr = juce::Rectangle<float>(L + 150, y, 320, 30);
        chip(g, pr, who + U8("  \xe2\x96\xbe"), ChipStyle::Off, hov(pr), 6, 8.5f);
        hit(pr, [this, pr] { playersMenu(pr); }, "The instruments that play your figure (it starts with the ones that played it)");
        y += 40;
        // its articulation
        label("ARTICULATION");
        auto ar = juce::Rectangle<float>(L + 150, y, 320, 30);
        chip(g, ar, (art == Art::Auto ? juce::String("From how it moves") : juce::String(artName(art))) + U8("  \xe2\x96\xbe"), ChipStyle::Off, hov(ar), 6, 8.5f);
        hit(ar, [this, ar] { artMenu(ar); }, "From how it moves: short notes staccato (fast strings spiccato), long ones held. Or one for every note");
        y += 40;
        // around it
        label("AROUND IT");
        {
            auto a1 = juce::Rectangle<float>(L + 150, y, 200, 30);
            chip(g, a1, "Only your figure", !around ? ChipStyle::On : ChipStyle::Off, hov(a1), 6, 8.5f);
            hit(a1, [this] { around = false; repaint(); }, "The idea is your figure alone");
            if (srcName.isNotEmpty()) {
                const juce::String t = "With the bass and held parts of " + srcName;
                auto a2 = juce::Rectangle<float>(a1.getRight() + 8, y, std::min(W - 158 - 200, textWidth(ui(11.5f), t) + 30), 30);
                chip(g, a2, t, around ? ChipStyle::On : ChipStyle::Off, hov(a2), 6, 8.5f);
                hit(a2, [this] { around = true; repaint(); }, "Your figure, with the bass, pads and held chords of the idea you played it over (on other instruments)");
            }
        }
        y += 40;
        // where it goes now
        label("USE IT");
        {
            const juce::String sn = si >= 0 && si < (int) d.plan.sections.size() ? "In section " + s8(d.plan.sections[(size_t) si].name) : juce::String("In this section");
            auto u1 = juce::Rectangle<float>(L + 150, y, textWidth(ui(11.5f), sn) + 50, 30);
            chip(g, u1, (inSection ? U8("\xe2\x9c\x93  ") : juce::String()) + sn, inSection ? ChipStyle::On : ChipStyle::Off, hov(u1), 6, 8.5f);
            hit(u1, [this] { inSection = !inSection; repaint(); }, "The section where you played it plays your new idea (your orchestration there, if any, goes back to the idea)");
            auto u2 = juce::Rectangle<float>(u1.getRight() + 8, y, 230, 30);
            chip(g, u2, (live ? U8("\xe2\x9c\x93  ") : juce::String()) + "Live: play chords with it", live ? ChipStyle::On : ChipStyle::Off, hov(u2), 6, 8.5f);
            hit(u2, [this] { live = !live; repaint(); }, "Your keyboard plays with it (LIVE): hold chords, the figure plays on each");
        }
        // buttons
        auto back = juce::Rectangle<float>(card.getRight() - 30 - 300, card.getBottom() - 48, 130, 32);
        auto use = juce::Rectangle<float>(card.getRight() - 30 - 160, card.getBottom() - 48, 160, 32);
        chip(g, back, "Cancel", ChipStyle::Off, hov(back), 6, 8.5f); hit(back, [this] { close(); });
        chip(g, use, "Make it", notes.empty() ? ChipStyle::Off : ChipStyle::On, hov(use), 6, 8.5f);
        if (!notes.empty()) hit(use, [this] { apply(); });
    }
    void playersMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader("Who plays your figure (tick one or several)");
        addInstrumentItems(m, 100, [] (int p) { return !isDrum(p) && p != Ti; }, [&] (int p) { return std::find(parts.begin(), parts.end(), p) != parts.end(); });
        ed.showMenu(m, where.translated(0, 4), [this] (int r) {
            if (r < 100 || r >= 100 + kParts) return;
            const int p = r - 100; auto it = std::find(parts.begin(), parts.end(), p);
            if (it != parts.end()) { if (parts.size() > 1) parts.erase(it); } else parts.push_back(p);
            repaint();
        });
    }
    void artMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader("Articulation");
        m.addItem(1, "From how it moves (short: staccato, fast strings: spiccato)", true, art == Art::Auto);
        for (Art a : {Art::Spiccato, Art::Staccato, Art::Staccatissimo, Art::Pizzicato, Art::Marcato, Art::Portato, Art::Legato, Art::Sustain}) {
            bool fits = false; for (int p : parts) fits |= artFitsPart(p, a);
            m.addItem(10 + (int) a, artName(a), fits, art == a);
        }
        ed.showMenu(m, where.translated(0, 4), [this] (int r) { if (r == 1) art = Art::Auto; else if (r >= 10) art = (Art) (r - 10); else return; repaint(); });
    }
    void apply() {
        const auto& d0 = ed.proc.doc();
        Idea idea = ideaFromFigure(d0, notes, name.toStdString(), parts, art, around);
        if (art != Art::Auto && !idea.layers.empty()) idea.layers[0].art = art;
        const int s0 = si; const bool inS = inSection, lv = live;
        auto& E = ed;
        close();
        int index = -1;
        // a lead on the same instruments would play over your figure (often it is the very line you played): it comes off
        auto clearLead = [] (const Plan& pl, Section& sc, const Idea& id) {
            if (sc.lead < 0 || sc.lead >= ideaCount(pl) || id.layers.empty()) return;
            bool shared = false; for (auto& l : ideaAt(pl, sc.lead).layers) for (int p : l.parts) shared |= std::find(id.layers[0].parts.begin(), id.layers[0].parts.end(), p) != id.layers[0].parts.end();
            if (shared) setLead(pl, sc, -1);
        };
        std::vector<int> ids; for (auto& n : notes) ids.push_back(n.id);
        const double f0 = notes.empty() ? 0 : notes.front().start, f1 = notes.empty() ? 0 : notes.back().start + notes.back().len;
        E.proc.edit("Make it an idea", [&index, idea, s0, inS, lv, clearLead, ids, f0, f1] (Doc& dd) {
            // 1.82: the chords Batuta read there stay (they may have come from these notes), then your notes go: you play
            // the idea now (Cmd+Z brings them back)
            for (auto& c : dd.song.chords) if (c.chord.valid() && c.end > f0 - 1e-6 && c.start < f1 + 1e-6) {
                const long k = std::lround(c.start * 1000.0);
                if (!dd.song.chordEdits.count(k)) { dd.song.chordEdits[k] = c.chord; dd.song.chordEnds[k] = c.end; }
            }
            for (auto& l : dd.song.lines) l.notes.erase(std::remove_if(l.notes.begin(), l.notes.end(), [&] (const SNote& n) { return std::find(ids.begin(), ids.end(), n.id) != ids.end(); }), l.notes.end());
            analyse(dd.song);
            for (auto it = dd.plan.mine.begin(); it != dd.plan.mine.end(); ++it) if (it->name == idea.name) { dd.plan.mine.erase(it); break; }
            dd.plan.mine.push_back(idea);
            index = (int) builtInIdeas().size() + (int) dd.plan.mine.size() - 1;
            if (inS && s0 >= 0 && s0 < (int) dd.plan.sections.size()) {
                auto& sc = dd.plan.sections[(size_t) s0];
                unorchestrate(sc); sc.ownName.clear();
                chooseIdea(dd.plan, sc, index); clearLead(dd.plan, sc, idea);
            }
            if (lv) {   // as Ideas' Try it live: your keyboard plays with it
                Section L;
                if (s0 >= 0 && s0 < (int) dd.plan.sections.size()) { L = dd.plan.sections[(size_t) s0]; unorchestrate(L); L.ownName.clear(); chooseIdea(dd.plan, L, index); clearLead(dd.plan, L, idea); }
                else { L.idea = index; L.lead = -1; L.perc = -1; }
                L.name = "LIVE";
                dd.plan.live = L; dd.plan.liveFollow = -1;
                dd.plan.liveFrom = s0 >= 0 && s0 < (int) dd.plan.sections.size() ? s0 : -1;
                if (dd.plan.liveTarget == 1 || dd.plan.liveTarget == 3) dd.plan.liveTarget = 4;
                dd.plan.magicRec = false;
            }
        });
        const bool kept = keepInLibrary(idea);
        E.toast(U8("\xe2\x80\x9c") + s8(idea.name) + U8("\xe2\x80\x9d is an idea: in Ideas (Mine)") + (kept ? U8(" and in your library (any song: Packs \xe2\x96\xbe \xe2\x80\xba From your library)") : juce::String())
                + (lv ? U8(". Hold chords: it plays on each.") : juce::String(".")) + U8(" Your notes became the idea (Cmd+Z brings them back)."), 8);
    }
    void auditSet(const char* what, int val) override {
        const juce::String w(what);
        if (w == "around") { around = val != 0; repaint(); }
        if (w == "apply") apply();
    }
private:
    std::vector<SNote> notes;
    std::vector<int> parts; Art art = Art::Auto;
    int bar0 = 0, bar1 = 0, si = -1;
    juce::String name, srcName;
    bool around = false, inSection = true, live = true;
};

std::unique_ptr<Overlay> makeIdeaCard(BatutaEditor& e, const std::vector<SNote>& notes) { return std::make_unique<MakeIdeaCard>(e, notes); }
