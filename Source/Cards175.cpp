// Batuta 1.75: MAGIC PIANO. Your piano part, split into voices you choose note by note: drag a box over notes (or click,
// shift-click) and move them to a voice; each voice gets its instruments (one or several: the first leads, the others
// double it) and a rhythm from the library. The orchestration colours start you off; change anything after.
#include "Editor.h"
#include "State.h"
#include <set>

using namespace bt;
using namespace look;

namespace {
const juce::Colour kMV[] = {juce::Colour(0xffE85C46), juce::Colour(0xff50BE78), juce::Colour(0xff5A96EB), juce::Colour(0xffBE78DC), juce::Colour(0xffE6AA3C), juce::Colour(0xff5ACDCD), juce::Colour(0xffE678A0), juce::Colour(0xffA0B45A)};
constexpr int kMaxVoices = 8;
juce::String bars2(int a, int b) { return b - a == 1 ? "Bar " + juce::String(a + 1) : "Bars " + juce::String(a + 1) + U8("\xe2\x80\x93") + juce::String(b); }
juce::String nn(int p) { static const char* n[] = {"C", "C\xe2\x99\xaf", "D", "E\xe2\x99\xad", "E", "F", "F\xe2\x99\xaf", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B"}; return juce::String::fromUTF8(n[((p % 12) + 12) % 12]) + juce::String(p / 12 - 2); }
// 1.77 MY RHYTHMS: the grids you saved, for every song
namespace myrhythms {
juce::File file() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Batuta").getChildFile("rhythms.xml"); }
std::vector<RGrid> load() {
    std::vector<RGrid> out;
    if (auto x = juce::XmlDocument::parse(file())) for (auto* e : x->getChildIterator()) { auto g = gridFromText(e->getStringAttribute("grid")); if (!g.steps.empty()) { g.on = true; out.push_back(g); } }
    return out;
}
void save(const std::vector<RGrid>& v) {
    juce::XmlElement x("MyRhythms");
    for (auto& g : v) x.createNewChildElement("Rhythm")->setAttribute("grid", gridToText(g));
    file().getParentDirectory().createDirectory();
    x.writeTo(file());
}
}
// 1.82: your orchestrations, kept for every song (who plays each voice, its rhythm): Batuta/orchestrations.xml
namespace myorch {
struct Saved { juce::String name; std::vector<std::vector<int>> players; std::vector<int> patterns; std::vector<RGrid> grids; bool around = false; };
juce::File file() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Batuta").getChildFile("orchestrations.xml"); }
std::vector<Saved> load() {
    std::vector<Saved> out;
    if (auto x = juce::XmlDocument::parse(file())) for (auto* e : x->getChildIterator()) {
        Saved s; s.name = e->getStringAttribute("name"); s.around = e->getBoolAttribute("around");
        for (auto* v : e->getChildIterator()) {
            std::vector<int> ps; for (auto& t : juce::StringArray::fromTokens(v->getStringAttribute("players"), ",", "")) if (t.isNotEmpty() && t.getIntValue() >= 0 && t.getIntValue() < kParts) ps.push_back(t.getIntValue());
            s.players.push_back(ps); s.patterns.push_back(v->getIntAttribute("pattern")); s.grids.push_back(gridFromText(v->getStringAttribute("grid")));
        }
        if (!s.players.empty()) out.push_back(s);
    }
    return out;
}
void save(const std::vector<Saved>& v) {
    juce::XmlElement x("MyOrchestrations");
    for (auto& s : v) {
        auto* e = x.createNewChildElement("Orchestration"); e->setAttribute("name", s.name); e->setAttribute("around", s.around);
        for (size_t k = 0; k < s.players.size(); ++k) {
            auto* ve = e->createNewChildElement("Voice");
            juce::String ps; for (int p : s.players[k]) ps << (ps.isEmpty() ? "" : ",") << p;
            ve->setAttribute("players", ps); ve->setAttribute("pattern", k < s.patterns.size() ? s.patterns[k] : 0);
            if (k < s.grids.size() && !s.grids[k].steps.empty()) ve->setAttribute("grid", gridToText(s.grids[k]));
        }
    }
    file().getParentDirectory().createDirectory();
    x.writeTo(file());
}
}
using Key = std::pair<long, int>;   // a note: its start (1/960 beat) and pitch
Key keyOf(const SNote& n) { return {std::lround(n.start * 960), n.pitch}; }
}

class MagicPianoCard : public Overlay {
public:
    MagicPianoCard(BatutaEditor& e, int a, int b) : Overlay(e), from(a), to(b) { card = {90, 30, 1100, 740}; mine = loadMine(); if (!mine) detect(); loadTop(); }
    bool mine = false;   // 1.76: opened on your own choice
    std::map<int, int> splitMode;   // 1.80: an instrument on several voices: 1 one track (divisi), 2 the tune on its second track
    int percIdea = -1, runs = -1;   // 1.80: on top of your voices: a percussion idea, runs (a flourish); -1 none
    void loadTop() {
        const Doc& d = ed.proc.doc(); const int si = sectionAt(d.plan, from);
        if (si < 0 || si >= (int) d.plan.sections.size()) return;
        const auto& sc = d.plan.sections[(size_t) si];
        splitMode = sc.orchSplit; percIdea = sc.perc; runs = sc.flourish;
    }
    // 1.76: Orchestrate keeps your choice: the card opens on it (your voices, who plays them, their rhythms) to change it
    bool loadMine() {
        const Doc& d = ed.proc.doc();
        if (d.plan.orchVoices <= 0) return false;
        const auto& s = d.song; const double a = s.barStart(from), b = s.barStart(to);
        bool any = false;
        for (auto& l : s.lines) if (l.player < 0) for (auto& n : l.notes) if (n.start >= a - 1e-6 && n.start < b - 1e-6 && d.plan.voiceOf.count(n.id)) any = true;
        if (!any) return false;
        auto vs = sketchVoices(d, from, to);
        const int si = sectionAt(d.plan, from);
        const Section* sec = si >= 0 ? &d.plan.sections[(size_t) si] : nullptr;
        voices.clear(); players.clear(); patterns.clear(); grids.clear();
        for (int k = 0; k < (int) vs.size(); ++k) {
            if (vs[(size_t) k].empty()) continue;
            voices.push_back(vs[(size_t) k]);
            const OrchCell* c = sec && k < (int) sec->orch.size() ? &sec->orch[(size_t) k] : nullptr;
            players.push_back(c && !c->players.empty() ? c->players : std::vector<int> {V1});
            patterns.push_back(c ? c->pattern : 0);
            grids.push_back(c ? c->grid : RGrid {});
        }
        if (voices.empty()) return false;
        if (sec) around = sec->ownAround;
        lo = 127; hi = 0; for (auto& vv : voices) for (auto& n : vv) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        lo -= 2; hi += 2;
        return true;
    }
    ~MagicPianoCard() override { ed.proc.stopAudition(); }

    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        const auto& d = ed.proc.doc();
        const float L = card.getX() + 30, T = card.getY(), W = card.getWidth() - 60;
        const int nv = (int) voices.size();
        int total = 0; for (auto& v : voices) total += (int) v.size();
        cardHead(g, bars2(from, to), "Orchestrate",
                 total == 0 ? U8("No notes in these bars yet: record your piano part (Podium, How you record: Orchestrate), or pick other bars.")
                            : (mine ? U8("Your ") + juce::String(nv) + U8(" voices, as you left them: change anything. Your sketch never changes.")
                                   : juce::String(nv) + U8(" voices found. Drag a box over notes (or click them) and move them to a voice; give each voice its instruments and a rhythm.")));
        // the orchestration colours: a start
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f, Weight::Semibold));
        tDrawText(g, "START FROM", juce::Rectangle<float>(L, T + 86, 100, 26), juce::Justification::centredLeft);
        float x = L + 100;
        const auto& cs = voiceColours();
        for (int c = 0; c < (int) cs.size(); ++c) {
            const juce::String n = cs[(size_t) c].name;
            auto r = juce::Rectangle<float>(x, T + 86, textWidth(ui(11.0f, Weight::Semibold), n) + 22, 26);
            chip(g, r, n, std::find(colours.begin(), colours.end(), c) != colours.end() ? ChipStyle::On : ChipStyle::Off, hov(r), 6, 8.0f);
            hit(r, [this, c] {   // 1.76.1: they add up (Strings + Brass: each voice played by both), click again to take one off
                auto it = std::find(colours.begin(), colours.end(), c);
                if (it != colours.end()) { if (colours.size() > 1) colours.erase(it); } else colours.push_back(c);
                colour = colours.front(); startFromColour(); repaint();
            }, juce::String(cs[(size_t) c].name) + ": " + cs[(size_t) c].says + U8(". Click several to add them up (the first you picked leads); click again to take one off"));
            x += r.getWidth() + 6;
        }
        // how many voices to find
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f, Weight::Semibold));
        tDrawText(g, "FIND", juce::Rectangle<float>(L, T + 118, 100, 26), juce::Justification::centredLeft);
        x = L + 100;
        for (int k = 0; k <= 6; ++k) {
            if (k == 1) continue;
            const juce::String n = k == 0 ? juce::String("Auto") : juce::String(k) + " voices";
            auto r = juce::Rectangle<float>(x, T + 118, textWidth(ui(11.0f, Weight::Semibold), n) + 22, 26);
            chip(g, r, n, want == k ? ChipStyle::On : ChipStyle::Off, hov(r), 6, 8.0f);
            hit(r, [this, k] { want = k; mine = false; detect(); }, k == 0 ? juce::String("As many voices as you hold notes at once") : "Split into " + juce::String(k) + " voices (your moves start again)");
            x += r.getWidth() + 6;
        }
        // the roll
        // 1.80: everything fits the card, however many voices: the rows get slimmer, then the roll smaller
        const auto reps = repeats();
        float moveH = 26; { const auto f = ui(11.0f, Weight::Semibold); float xx = L + 330; for (int k = 0; k <= nv && k < kMaxVoices; ++k) { const float w = textWidth(f, k == nv ? juce::String("+ New voice") : "Voice " + juce::String(k + 1)) + (k == nv ? 24.0f : 40.0f); if (xx + w > L + W) { xx = L + 330; moveH += 31; } xx += w + 6; } }
        const float footTop = card.getBottom() - 56;
        showReps = gridOpen < 0 ? (int) std::min<size_t>(reps.size(), 3) : 0;
        const float extraH = 36 + 30.0f * showReps;   // ON TOP, and the instruments on several voices
        const float space = footTop - extraH - (T + 156) - 8 - moveH - 10 - (gridOpen >= 0 ? 174.0f : 0.0f);
        rowH = 40;
        const float rollMax = gridOpen >= 0 ? 92.0f : 236.0f, rollMin = gridOpen >= 0 ? 0.0f : 96.0f;
        for (float h : {40.0f, 34.0f, 30.0f, 26.0f}) { rowH = h; if (space - nv * (h + 5) >= rollMin) break; }
        const float rollH = std::clamp(space - nv * (rowH + 5), 0.0f, rollMax);
        roll = {L, T + 156, W, rollH};   // 1.77: smaller while a rhythm grid is open
        if (rollH >= 30) drawRoll(g, d);
        // move the selection
        float my = roll.getBottom() + 8;
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f, Weight::Semibold));
        tDrawText(g, sel.empty() ? juce::String("SELECT NOTES ABOVE, THEN MOVE THEM TO") : juce::String((int) sel.size()) + (sel.size() == 1 ? " NOTE" : " NOTES") + " SELECTED: MOVE TO", juce::Rectangle<float>(L, my, 330, 26), juce::Justification::centredLeft);
        x = L + 330;
        {   // 1.80: the dot beside the name (it sat on the name), and a second row when they don't fit
            const auto f = ui(11.0f, Weight::Semibold);
            for (int k = 0; k <= nv && k < kMaxVoices; ++k) {
                const bool nw = k == nv;
                const juce::String n = nw ? juce::String("+ New voice") : "Voice " + juce::String(k + 1);
                const float w = textWidth(f, n) + (nw ? 24.0f : 40.0f);
                if (x + w > L + W) { x = L + 330; my += 31; }
                auto r = juce::Rectangle<float>(x, my, w, 26);
                chip(g, r, nw ? n : juce::String(), ChipStyle::Off, hov(r), 6, 8.0f);
                if (!nw) {
                    g.setColour(kMV[k % kMaxVoices]); g.fillEllipse(r.getX() + 12, r.getCentreY() - 4, 8, 8);
                    g.setColour(text); g.setFont(f); tDrawText(g, n, r.withTrimmedLeft(27).withTrimmedRight(8), juce::Justification::centredLeft);
                }
                hit(r, [this, k] { moveSelection(k); }, nw ? juce::String("The selected notes become a voice of their own") : "The selected notes go to voice " + juce::String(k + 1));
                x += r.getWidth() + 6;
            }
        }
        // the voices
        float y = my + 36;
        for (int k = 0; k < nv; ++k) {
            auto r = juce::Rectangle<float>(L, y, W, rowH);
            optionBox(g, r, false);
            g.setColour(kMV[k % kMaxVoices]); g.fillEllipse(r.getX() + 12, r.getCentreY() - 5, 10, 10);
            int lo = 127, hi = 0; for (auto& n : voices[(size_t) k]) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
            const juce::String nm = "Voice " + juce::String(k + 1) + (k == 0 ? U8(" \xc2\xb7 top") : k == nv - 1 && nv > 1 ? U8(" \xc2\xb7 bottom") : "");
            g.setColour(text); g.setFont(ui(12.5f, Weight::Semibold)); tDrawText(g, nm, juce::Rectangle<float>(r.getX() + 30, r.getY(), 150, rowH), juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f));
            tDrawText(g, voices[(size_t) k].empty() ? juce::String("empty") : nn(lo) + U8("\xe2\x80\x93") + nn(hi) + U8(" \xc2\xb7 ") + juce::String((int) voices[(size_t) k].size()), juce::Rectangle<float>(r.getX() + 160, r.getY(), 120, rowH), juce::Justification::centredLeft, true);
            // its instruments
            juce::String who; for (size_t i = 0; i < players[(size_t) k].size(); ++i) who << (i ? " + " : "") << part(players[(size_t) k][i]).name;
            if (who.isEmpty()) who = "Nobody (silent)";
            auto ib = juce::Rectangle<float>(r.getX() + 286, r.getY() + (rowH - 26) / 2, 300, 26);
            chip(g, ib, who + U8("  \xe2\x96\xbe"), ChipStyle::Off, hov(ib), 6, 8.5f);
            hit(ib, [this, k, ib] { instrumentsMenu(k, ib); }, "Who plays this voice: tick one or several (the first leads, the others double it)");
            // its rhythm
            const auto& P = rhythmPatterns();
            const int pt = std::clamp(patterns[(size_t) k], 0, (int) P.size() - 1);
            auto rb = juce::Rectangle<float>(ib.getRight() + 8, ib.getY(), r.getRight() - 52 - ib.getRight() - 8, 26);
            const bool gOn = k < (int) grids.size() && grids[(size_t) k].on;
            const juce::String rn = gOn ? s8(grids[(size_t) k].name.empty() ? std::string("Your rhythm") : grids[(size_t) k].name) : juce::String(P[(size_t) pt].name);
            chip(g, rb, rn + (gridOpen == k ? U8("  \xe2\x96\xb4") : U8("  \xe2\x96\xbe")), pt > 0 || gOn ? ChipStyle::Cyan : ChipStyle::Off, hov(rb), 6, 8.5f);
            hit(rb, [this, k] { gridOpen = gridOpen == k ? -1 : k; repaint(); }, "This voice's rhythm: open its grid (presets, beats, accents, your figure)");
            auto pl = juce::Rectangle<float>(r.getRight() - 40, ib.getY(), 30, 26);
            const bool hearing = ed.proc.auditioning() && heard == k;
            chip(g, pl, hearing ? U8("\xe2\x96\xa0") : U8("\xe2\x96\xb6"), hearing ? ChipStyle::On : ChipStyle::Off, hov(pl), 6, 9);
            hit(pl, [this, k] { hear(k); }, "Hear this voice alone, in its rhythm (the DAW stopped)");
            y += rowH + 5;
            if (gridOpen == k) { paintGrid(g, k, juce::Rectangle<float>(L, y, W, 168)); y += 174; }
        }
        // 1.80: an instrument on several voices: one track (divisi), or the tune on its second track
        float ey = footTop - extraH;
        for (int i = 0; i < showReps; ++i) {
            const auto& [q, ks, tune] = reps[(size_t) i];
            juce::String vs; for (size_t j = 0; j < ks.size(); ++j) vs << (j ? (j + 1 == ks.size() ? " and " : ", ") : "") << juce::String(ks[j] + 1);
            g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(11.5f));
            tDrawText(g, juce::String(part(q).name) + " plays voices " + vs, juce::Rectangle<float>(L, ey, 330, 26), juce::Justification::centredLeft, true);
            int mode = 0; if (auto it = splitMode.find(q); it != splitMode.end()) mode = it->second;
            const bool second = tune && mode != 1;
            auto one = juce::Rectangle<float>(L + 340, ey, 170, 26), two = juce::Rectangle<float>(one.getRight() + 6, ey, 230, 26);
            chip(g, one, "One track (divisi)", !second ? ChipStyle::On : ChipStyle::Off, hov(one), 6, 8.0f);
            hit(one, [this, q = q] { splitMode[q] = 1; repaint(); }, "Its voices together on its own track: it plays them as a section splits (divisi)");
            if (tune) {
                chip(g, two, "The tune on a second track", second ? ChipStyle::On : ChipStyle::Off, hov(two), 6, 8.0f);
                hit(two, [this, q = q] { splitMode[q] = 2; repaint(); }, "The tune on a copy of its track (Batuta asks you to load it), the other voices on its own track: you hear both");
                if (second) { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f)); tDrawText(g, U8("Batuta asks for the second track after Make it"), juce::Rectangle<float>(two.getRight() + 10, ey, L + W - two.getRight() - 10, 26), juce::Justification::centredLeft, true); }
            } else { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f)); tDrawText(g, U8("No tune among them: one track plays them"), juce::Rectangle<float>(one.getRight() + 10, ey, 300, 26), juce::Justification::centredLeft, true); }
            ey += 30;
        }
        {   // 1.80 ON TOP: the extras of an idea over your voices, whatever plays around them
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f, Weight::Semibold));
            tDrawText(g, "ON TOP", juce::Rectangle<float>(L, ey, 100, 26), juce::Justification::centredLeft);
            const auto& pl = d.plan;
            const juce::String pn = percIdea >= 0 && percIdea < ideaCount(pl) ? s8(ideaAt(pl, percIdea).name) : juce::String("none");
            auto pr = juce::Rectangle<float>(L + 100, ey, 330, 26);
            chip(g, pr, U8("Percussion: ") + pn + U8("  \xe2\x96\xbe"), percIdea >= 0 ? ChipStyle::Cyan : ChipStyle::Off, hov(pr), 6, 8.0f);
            hit(pr, [this, pr] { percMenu(pr); }, "A percussion idea plays with your voices (also when only your voices play)");
            const auto& F = builtInFlourishes();
            const juce::String rn = runs >= 0 && runs < (int) F.size() ? juce::String(F[(size_t) runs].name) : juce::String("none");
            auto rr = juce::Rectangle<float>(pr.getRight() + 8, ey, 300, 26);
            chip(g, rr, U8("Runs: ") + rn + U8("  \xe2\x96\xbe"), runs >= 0 ? ChipStyle::Cyan : ChipStyle::Off, hov(rr), 6, 8.0f);
            hit(rr, [this, rr] { runsMenu(rr); }, "Runs, sweeps, sparkle or trills over your voices, in the key, where the music leaves room");
        }
        // footer
        auto tg = juce::Rectangle<float>(L, card.getBottom() - 48, 300, 32);
        chip(g, tg, around ? U8("\xe2\x9c\x93  The idea plays around my voices") : U8("Only my voices play here"), ChipStyle::Off, hov(tg), 6, 8.5f);
        hit(tg, [this] { around = !around; repaint(); }, "On: the idea keeps its colours and drums around your voices. Off: only your voices play in these bars");
        auto all = juce::Rectangle<float>(tg.getRight() + 10, tg.getY(), 110, 32);
        const bool hearingAll = ed.proc.auditioning() && heard == -1;
        chip(g, all, hearingAll ? U8("\xe2\x96\xa0  Stop") : U8("\xe2\x96\xb6  Hear all"), hearingAll ? ChipStyle::On : ChipStyle::Off, hov(all), 6, 8.5f);
        hit(all, [this] { hear(-1); }, "Hear these bars as they will sound");
        {   // 1.82: your orchestrations: keep this one, or use one you kept (in any section, any song)
            auto sv = juce::Rectangle<float>(all.getRight() + 10, all.getY(), 120, 32), ld = juce::Rectangle<float>(sv.getRight() + 6, all.getY(), 110, 32);
            chip(g, sv, U8("Keep as mine"), ChipStyle::Off, hov(sv), 6, 8.5f);
            hit(sv, [this] { keepAsMine(); }, "Keep this orchestration (who plays each voice, its rhythm) to use it in other sections and songs");
            chip(g, ld, U8("Mine \xe2\x96\xbe"), ChipStyle::Off, hov(ld), 6, 8.5f);
            hit(ld, [this, ld] { mineMenu(ld); }, "Use an orchestration you kept: its instruments and rhythms go to these voices, in order");
        }
        auto back = juce::Rectangle<float>(card.getRight() - 30 - 300, card.getBottom() - 48, 130, 32);
        auto use = juce::Rectangle<float>(card.getRight() - 30 - 160, card.getBottom() - 48, 160, 32);
        chip(g, back, "Back", ChipStyle::Off, hov(back), 6, 8.5f); hit(back, [this] { close(); });
        chip(g, use, "Make it", total > 0 ? ChipStyle::On : ChipStyle::Off, hov(use), 6, 8.5f);
        if (total > 0) hit(use, [this] { apply(); });
        if (boxing) { g.setColour(juce::Colours::white.withAlpha(0.12f)); g.fillRect(boxRect()); g.setColour(juce::Colours::white.withAlpha(0.6f)); g.drawRect(boxRect(), 1.0f); }
    }
    // ---------------------------------------------------------------- 1.77 THE RHYTHM GRID (one voice)
    void beatsHere(int& beats, double& bl) const { gridBeats(ed.proc.doc().song, from, beats, bl); }
    RGrid shown(int k) const {   // what the grid shows: yours, else the preset as a grid, else empty 16ths
        int beats; double bl; beatsHere(beats, bl);
        if (k < (int) grids.size() && !grids[(size_t) k].steps.empty()) return grids[(size_t) k];
        if (k < (int) patterns.size() && patterns[(size_t) k] > 0) return presetToGrid(patterns[(size_t) k], beats, bl);
        RGrid e = emptyGrid(beats, bl, 1, beats == 2 ? 3 : 4); e.name = "Your rhythm"; return e;
    }
    void editGrid(int k, std::function<void(RGrid&)> f) {
        grids.resize(voices.size());
        RGrid g = shown(k);
        const bool was = g.on;
        f(g);
        g.on = true;
        if (!was && !g.name.empty() && g.name.find("(yours)") == std::string::npos && g.name != "Your rhythm" && g.name != "Your figure") g.name += " (yours)";
        g.shape.resize(g.steps.size());
        grids[(size_t) k] = g;
        hearAgain();
        repaint();
    }
    void hearAgain() {   // listening: it plays the change at once
        auto& p = ed.proc;
        if (!p.auditioning() || heard < -1) return;
        const int k = heard; heard = -3; hear(k);
    }
    static int stepStart(const RGrid& g, int beat) { int n = 0; for (int b = 0; b < beat && b < (int) g.divs.size(); ++b) n += g.divs[(size_t) b] == 33 ? 3 : std::max(0, g.divs[(size_t) b]); return n; }
    static int stepCount(int d) { return d == 33 ? 3 : std::max(0, d); }
    static void setDiv(RGrid& g, int b, int d, int beatsPerBar) {
        if (b < 0 || b >= (int) g.divs.size()) return;
        std::vector<int> nd = g.divs;
        if (nd[(size_t) b] == 33 && b + 1 < (int) nd.size()) nd[(size_t) b + 1] = 4;   // leaving a three-over-two: the next beat back
        if (d == 33) {
            if (b + 1 >= (int) nd.size() || (b + 1) % beatsPerBar == 0) return;   // not across a barline
            if (nd[(size_t) b + 1] == 33 && b + 2 < (int) nd.size()) nd[(size_t) b + 2] = 4;
            nd[(size_t) b + 1] = 0;
        }
        nd[(size_t) b] = d;
        // the steps: unchanged beats keep theirs; a changed beat keeps its first step
        std::vector<uint8_t> ns; std::vector<std::vector<int>> sh;
        for (int q = 0; q < (int) nd.size(); ++q) {
            const int cnt = stepCount(nd[(size_t) q]);
            if (cnt == 0) continue;
            const int o0 = stepStart(g, q), oc = stepCount(g.divs[(size_t) q]);
            const bool same = nd[(size_t) q] == g.divs[(size_t) q] && !(q == b + 1 && d == 33);
            for (int i = 0; i < cnt; ++i) {
                const int src = o0 + i;
                uint8_t v = 0; std::vector<int> r;
                if ((same || i == 0) && i < oc && src < (int) g.steps.size()) { v = g.steps[(size_t) src]; if (src < (int) g.shape.size()) r = g.shape[(size_t) src]; }
                ns.push_back(v); sh.push_back(r);
            }
        }
        g.divs = nd; g.steps = ns; g.shape = sh;
    }
    void presetPicked(int k, int pat) {
        int beats; double bl; beatsHere(beats, bl);
        patterns[(size_t) k] = pat;
        grids.resize(voices.size());
        grids[(size_t) k] = pat > 0 ? presetToGrid(pat, beats, bl) : RGrid {};
        grids[(size_t) k].on = false;   // the preset itself plays, until you change a step
        hearAgain(); repaint();
    }
    void gridPresetMenu(int k, juce::Rectangle<float> where) {
        const auto& P = rhythmPatterns();
        juce::PopupMenu m;
        m.addItem(1000, "As you played", true, patterns[(size_t) k] == 0 && !(k < (int) grids.size() && grids[(size_t) k].on));
        const auto mine = myrhythms::load();
        if (!mine.empty()) {
            juce::PopupMenu sub;
            for (size_t i = 0; i < mine.size(); ++i) sub.addItem(5000 + (int) i, s8(mine[i].name.empty() ? std::string("My rhythm") : mine[i].name));
            m.addSubMenu("My rhythms", sub);
        }
        m.addSeparator();
        std::vector<std::string> groups;
        for (size_t i = 1; i < P.size(); ++i) if (std::find(groups.begin(), groups.end(), P[i].group) == groups.end()) groups.push_back(P[i].group);
        for (auto& gname : groups) {
            juce::PopupMenu sub;
            for (size_t i = 1; i < P.size(); ++i) if (P[i].group == gname) sub.addItem(1000 + (int) i, juce::String(P[i].name) + (P[i].says.empty() ? juce::String() : U8("  \xc2\xb7  ") + juce::String(P[i].says)), true, patterns[(size_t) k] == (int) i);
            m.addSubMenu(juce::String(gname), sub);
        }
        ed.showMenu(m, where.translated(0, 4), [this, k, mine] (int r) {
            if (r >= 5000 && r < 5000 + (int) mine.size()) { grids.resize(voices.size()); grids[(size_t) k] = mine[(size_t) (r - 5000)]; grids[(size_t) k].on = true; hearAgain(); repaint(); return; }
            if (r >= 1000 && r < 1000 + (int) rhythmPatterns().size()) presetPicked(k, r - 1000);
        });
    }
    void paintGrid(juce::Graphics& g, int k, juce::Rectangle<float> A) {
        optionBox(g, A, true);
        const RGrid G = shown(k);
        int beats; double bl; beatsHere(beats, bl);
        const float L0 = A.getX() + 14, W0 = A.getWidth() - 28;
        float y = A.getY() + 10;
        auto label = [&] (const juce::String& t, float yy) { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(10.0f, Weight::Semibold)); tDrawText(g, t, juce::Rectangle<float>(L0, yy, 80, 22), juce::Justification::centredLeft); };
        // preset, length, notes
        label("PRESET", y);
        auto pb = juce::Rectangle<float>(L0 + 80, y, 250, 22);
        chip(g, pb, s8(G.name.empty() ? std::string("As you played") : G.name) + U8("  \xe2\x96\xbe"), ChipStyle::Off, hov(pb), 5, 8.0f);
        hit(pb, [this, k, pb] { gridPresetMenu(k, pb); }, "Start from a preset (or one of My rhythms); then change any step");
        float x = pb.getRight() + 18;
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(10.0f, Weight::Semibold)); tDrawText(g, "LENGTH", juce::Rectangle<float>(x, y, 60, 22), juce::Justification::centredLeft); x += 56;
        for (int nb = 1; nb <= 2; ++nb) {
            auto r = juce::Rectangle<float>(x, y, 56, 22);
            chip(g, r, nb == 1 ? "1 bar" : "2 bars", G.bars == nb ? ChipStyle::On : ChipStyle::Off, hov(r), 5, 7.5f);
            hit(r, [this, k, nb, beats] { editGrid(k, [nb, beats] (RGrid& q) {
                if (q.bars == nb) return;
                if (nb == 2) { q.divs.insert(q.divs.end(), q.divs.begin(), q.divs.end()); auto st = q.steps; q.steps.insert(q.steps.end(), st.begin(), st.end()); auto sh = q.shape; sh.resize(st.size()); q.shape.resize(st.size()); q.shape.insert(q.shape.end(), sh.begin(), sh.end()); }
                else { const int n1 = stepStart(q, beats); q.divs.resize((size_t) beats); q.steps.resize((size_t) n1); q.shape.resize((size_t) n1); }
                q.bars = nb; }); }, nb == 1 ? juce::String("The rhythm repeats every bar") : juce::String("Two bars, then again"));
            x += 60;
        }
        x += 14;
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(10.0f, Weight::Semibold)); tDrawText(g, "NOTES", juce::Rectangle<float>(x, y, 50, 22), juce::Justification::centredLeft); x += 48;
        bool hasShape = false; for (auto& r : G.shape) hasShape |= !r.empty();
        static const char* pn[7] = {"Chord", "Top", "Low", "Up", "Down", "Broken", "Your figure"};
        for (int q = 0; q < 7; ++q) {
            if (q == 6 && !hasShape) continue;
            auto r = juce::Rectangle<float>(x, y, q == 6 ? 76.0f : 44.0f, 22);
            if (r.getRight() > A.getRight() - 10) break;
            chip(g, r, pn[q], G.pick == q ? ChipStyle::On : ChipStyle::Off, hov(r), 5, 7.5f);
            hit(r, [this, k, q] { editGrid(k, [q] (RGrid& z) { z.pick = q; }); }, q == 0 ? juce::String("Each hit plays the voice's chord") : q == 6 ? juce::String("Your figure's notes, as steps up each new chord") : "Each hit plays: " + juce::String(pn[q]).toLowerCase());
            x += r.getWidth() + 4;
        }
        // each beat
        y += 32;
        label("EACH BEAT", y);
        const int nbeats = (int) G.divs.size();
        const float gx = L0 + 80, gw = W0 - 80, bw = gw / (float) std::max(1, nbeats);
        static const int opts[6] = {1, 2, 3, 4, 6, 33};
        auto divName = [] (int dv) { return dv == 1 ? juce::String("Quarter") : dv == 2 ? juce::String("8ths") : dv == 3 ? juce::String("Triplet") : dv == 4 ? juce::String("16ths") : dv == 6 ? juce::String("16th triplets") : juce::String("3 over 2 beats"); };
        for (int b = 0; b < nbeats; ++b) {   // 1.78: one button per beat (its choices in a menu): it fits 2 bars too
            const float bx = gx + b * bw;
            const int dv = G.divs[(size_t) b];
            if (dv == 0) continue;   // inside a three-over-two (its button spans both beats)
            const float span = dv == 33 ? 2 * bw : bw;
            auto r = juce::Rectangle<float>(bx, y + 1, span - 6, 20);
            chip(g, r, divName(dv) + U8(" \xe2\x96\xbe"), ChipStyle::Off, hov(r), 4, 7.0f);
            const bool can32 = b + 1 < nbeats && (b + 1) % beats != 0;
            hit(r, [this, k, b, beats, can32, r, divName] {
                juce::PopupMenu m;
                for (int o = 0; o < 6; ++o) { if (opts[o] == 33 && !can32) continue; m.addItem(1 + o, divName(opts[o]), true, shown(k).divs[(size_t) b] == opts[o]); }
                ed.showMenu(m, r.translated(0, 4), [this, k, b, beats] (int res) { if (res < 1 || res > 6) return; const int dv2 = opts[res - 1]; editGrid(k, [b, dv2, beats] (RGrid& z) { setDiv(z, b, dv2, beats); }); });
            }, "Beat " + juce::String(b % beats + 1) + (G.bars > 1 ? " of bar " + juce::String(b / beats + 1) : juce::String()) + ": " + divName(dv) + ". Click for 8ths, a triplet, 16ths, 16th triplets, or three over two beats");
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(8.5f, Weight::Semibold));
            if (b % beats == 0 && G.bars > 1) tDrawText(g, "bar " + juce::String(b / beats + 1), juce::Rectangle<float>(bx, y + 22, 60, 12), juce::Justification::centredLeft);
        }
        // the steps
        y += 38;
        label("STEPS", y + 8);
        const auto col = kMV[k % kMaxVoices];
        int si = 0;
        for (int b = 0; b < nbeats; ++b) {
            const int dv = G.divs[(size_t) b];
            if (dv == 0) continue;
            const int n = stepCount(dv);
            const float span = dv == 33 ? 2 * bw : bw;
            const float sw = (span - 6) / (float) n;
            for (int i = 0; i < n; ++i, ++si) {
                if (si >= (int) G.steps.size()) break;
                auto r = juce::Rectangle<float>(gx + b * bw + i * sw, y, sw - 2, 38);
                const int stv = G.steps[(size_t) si];
                if (stv == 0) { g.setColour(juce::Colour(0xff2A211B)); g.fillRoundedRectangle(r, 3); g.setColour(juce::Colour(0xff4A3D33)); g.drawRoundedRectangle(r, 3, 1); }
                else if (stv == 3) { g.setColour(col.withAlpha(0.85f)); g.fillRoundedRectangle(r.withSizeKeepingCentre(r.getWidth() + 4, 8), 2); }
                else { g.setColour(stv == 2 ? col : col.withAlpha(0.5f)); g.fillRoundedRectangle(r, 3);
                       if (stv == 2) { g.setColour(juce::Colours::white); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, ">", r, juce::Justification::centred); } }
                if (hov(r)) { g.setColour(juce::Colours::white.withAlpha(0.15f)); g.fillRoundedRectangle(r, 3); }
                const int idx = si;
                hit(r, [this, k, idx] { editGrid(k, [idx] (RGrid& z) { if (idx < (int) z.steps.size()) { z.steps[(size_t) idx] = (uint8_t) ((z.steps[(size_t) idx] + 1) % 4); if (z.steps[(size_t) idx] == 1 && idx < (int) z.shape.size()) {} } }); },
                    stv == 0 ? juce::String("A rest: click for a note") : stv == 1 ? juce::String("A note: click to accent it") : stv == 2 ? juce::String("Accented: click to hold the note before through here") : juce::String("Held from the step before: click for a rest"));
            }
        }
        // swing, colour notes, your figure, save, all voices, clear
        y += 50;
        x = L0;
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(10.0f, Weight::Semibold)); tDrawText(g, "SWING", juce::Rectangle<float>(x, y, 50, 24), juce::Justification::centredLeft); x += 50;
        for (int sv : {0, 25, 50}) {
            auto r = juce::Rectangle<float>(x, y + 1, 44, 22);
            chip(g, r, sv == 0 ? juce::String("Off") : juce::String(sv) + "%", G.swing == sv ? ChipStyle::On : ChipStyle::Off, hov(r), 5, 7.5f);
            hit(r, [this, k, sv] { editGrid(k, [sv] (RGrid& z) { z.swing = sv; }); }, sv == 0 ? juce::String("Straight") : "Every second 8th or 16th a little later (" + juce::String(sv) + "%)");
            x += 48;
        }
        x += 8;
        auto cn = juce::Rectangle<float>(x, y + 1, 150, 22);
        chip(g, cn, G.colour ? U8("\xe2\x9c\x93 Colour notes") : U8("Root, 3rd, 5th"), ChipStyle::Off, hov(cn), 5, 7.5f);
        hit(cn, [this, k] { editGrid(k, [] (RGrid& z) { z.colour = !z.colour; }); }, "On: a new chord's colour notes (7ths, 9ths) join in. Off: root, 3rd and 5th");
        x = cn.getRight() + 16;
        auto cap = juce::Rectangle<float>(x, y, 230, 24);
        chip(g, cap, U8("\xe2\x97\x8f  From the notes you picked"), sel.empty() ? ChipStyle::Ghost : ChipStyle::Cyan, hov(cap), 5, 8.0f);
        hit(cap, [this, k] { captureFigure(k); }, "Pick the notes of a figure you played in the roll above (drag a box): its rhythm, accents and shape become this voice's rhythm, following every chord");
        auto sv = juce::Rectangle<float>(cap.getRight() + 6, y, 140, 24);
        chip(g, sv, "Save as my rhythm", ChipStyle::Off, hov(sv), 5, 8.0f);
        hit(sv, [this, k] { saveMine(k); }, "Keep it in My rhythms, for every song");
        auto al = juce::Rectangle<float>(sv.getRight() + 6, y, 130, 24);
        chip(g, al, "Same for all voices", ChipStyle::Off, hov(al), 5, 8.0f);
        hit(al, [this, k] { const RGrid z = shown(k); grids.resize(voices.size()); for (auto& q : grids) { q = z; q.on = true; } hearAgain(); repaint(); }, "Every voice here plays this rhythm");
        auto cl = juce::Rectangle<float>(al.getRight() + 6, y, 60, 24);
        if (cl.getRight() < A.getRight() - 8) {
            chip(g, cl, "Clear", ChipStyle::Off, hov(cl), 5, 8.0f);
            hit(cl, [this, k] { editGrid(k, [] (RGrid& z) { std::fill(z.steps.begin(), z.steps.end(), (uint8_t) 0); for (auto& r : z.shape) r.clear(); if (z.pick == 6) z.pick = 0; }); }, "All rests: start from nothing");
        }
    }
    void captureFigure(int k) {
        if (sel.empty()) { ed.toast("First pick the notes of your figure in the roll above: drag a box over them.", 5); return; }
        std::vector<SNote> fig; for (auto& v : voices) for (auto& n : v) if (sel.count(keyOf(n))) fig.push_back(n);
        RGrid g = gridFromNotes(ed.proc.doc().song, fig);
        if (g.steps.empty()) return;
        grids.resize(voices.size()); grids[(size_t) k] = g;
        sel.clear(); hearAgain(); repaint();
        ed.toast("Your figure is Voice " + juce::String(k + 1) + U8("\xe2\x80\x99s rhythm: its rhythm, accents and shape, on every chord. Save as my rhythm to use it in any song."), 7);
    }
    void saveMine(int k) {
        const RGrid z = shown(k);
        ed.askText("Name your rhythm", s8(z.name.empty() || z.name == "Your rhythm" ? std::string("My rhythm") : z.name), [this, z] (const juce::String& t) {
            auto v = myrhythms::load(); RGrid q = z; q.on = true; q.name = t.trim().isEmpty() ? std::string("My rhythm") : t.trim().toStdString();
            v.push_back(q); myrhythms::save(v);
            ed.toast(U8("Saved in My rhythms (the preset menu, at the top)."), 4);
        });
    }
    bool key(const juce::KeyPress& k) override {
        if (k == juce::KeyPress::escapeKey) { if (!sel.empty()) { sel.clear(); repaint(); return true; } close(); return true; }
        const int c = k.getTextCharacter();
        if (c >= '1' && c <= '8') { moveSelection(c - '1'); return true; }   // 1..8: the selection to that voice
        if (k == juce::KeyPress('a', juce::ModifierKeys::commandModifier, 0)) { sel.clear(); for (auto& v : voices) for (auto& n : v) sel.insert(keyOf(n)); repaint(); return true; }
        return false;
    }
    bool busyAt(juce::Point<float> p) const override { return roll.contains(p); }
    void mouseDown(const juce::MouseEvent& e) override {
        if (roll.contains(e.position)) {
            bool hitHere = false;
            for (int k = 0; k < (int) voices.size() && !hitHere; ++k)
                for (auto& n : voices[(size_t) k]) if (noteRect(n).expanded(1.5f).contains(e.position)) {
                    const Key q = keyOf(n);
                    if (e.mods.isShiftDown() || e.mods.isCommandDown()) { if (!sel.erase(q)) sel.insert(q); }
                    else if (!sel.count(q)) { sel.clear(); sel.insert(q); }
                    hitHere = true; break;
                }
            if (!hitHere) { if (!e.mods.isShiftDown()) sel.clear(); boxing = true; boxA = boxB = e.position; }
            repaint(); return;
        }
        overlayDown(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (boxing) { boxB = e.position; repaint(); return; } overlayDrag(e); }
    void mouseUp(const juce::MouseEvent& e) override {
        if (boxing) {
            boxing = false;
            const auto br = boxRect();
            if (br.getWidth() > 3 || br.getHeight() > 3) for (auto& v : voices) for (auto& n : v) if (br.intersects(noteRect(n))) sel.insert(keyOf(n));
            repaint(); return;
        }
        Overlay::mouseUp(e);
    }
    void auditSet(const char* what, int val) override {
        const juce::String w(what);
        if (w == "colour") { colour = val; colours = {val}; startFromColour(); repaint(); }
        if (w == "gridopen") { gridOpen = val; repaint(); }   // 1.77 the pictures
        if (w == "capture") { if (val >= 0 && val < (int) voices.size()) captureFigure(val); }
        if (w == "gridpreset") { const int k = val / 1000; if (k >= 0 && k < (int) voices.size()) presetPicked(k, val % 1000); }
        if (w == "gridstep") { const int k = val / 1000, i = val % 1000; if (k >= 0 && k < (int) voices.size()) editGrid(k, [i] (RGrid& z) { if (i < (int) z.steps.size()) z.steps[(size_t) i] = (uint8_t) ((z.steps[(size_t) i] + 1) % 4); }); }
        if (w == "griddiv") { const int k = val / 10000, b = (val / 100) % 100, dv = val % 100; int beats; double bl; beatsHere(beats, bl); if (k >= 0 && k < (int) voices.size()) editGrid(k, [b, dv, beats] (RGrid& z) { setDiv(z, b, dv, beats); }); }
        if (w == "addcolour") { if (std::find(colours.begin(), colours.end(), val) == colours.end()) colours.push_back(val); colour = colours.front(); startFromColour(); repaint(); }
        if (w == "voices") { want = val; detect(); }
        if (w == "selvoice") { sel.clear(); if (val >= 0 && val < (int) voices.size()) for (auto& n : voices[(size_t) val]) sel.insert(keyOf(n)); repaint(); }
        if (w == "move") moveSelection(val);
        if (w == "apply") apply();
        if (w == "pattern") { const int k = val / 1000, p = val % 1000; if (k >= 0 && k < (int) patterns.size()) { patterns[(size_t) k] = p; repaint(); } }
        if (w == "around") { around = val != 0; repaint(); }   // the demo video
        if (w == "setplayer") { const int k = val / 1000, p = val % 1000; if (k >= 0 && k < (int) players.size() && p < kParts) { players[(size_t) k] = {p}; repaint(); } }   // the demo video
        if (w == "addplayer") { const int k = val / 1000, p = val % 1000; if (k >= 0 && k < (int) players.size() && p < kParts) { players[(size_t) k].push_back(p); repaint(); } }
    }

private:
    int from, to, want = 0, colour = 0, heard = -2;
    std::vector<int> colours {0};   // 1.76.1: the families you start from, added up (the first leads)
    bool around = true, boxing = false;
    juce::Point<float> boxA, boxB;
    juce::Rectangle<float> roll;
    std::vector<std::vector<SNote>> voices;      // top first
    std::vector<std::vector<int>> players;       // per voice: the first leads, the others double it
    std::vector<int> patterns;                   // per voice: the rhythm (0: as you played)
    std::set<Key> sel;
    std::vector<RGrid> grids;   // 1.77: each voice's rhythm grid (on: it plays instead of the preset)
    int gridOpen = -1;          // 1.77: the voice whose grid is open
    int lo = 48, hi = 84;

    juce::Rectangle<float> boxRect() const { return juce::Rectangle<float>(boxA, boxB); }
    double t0() const { return ed.proc.doc().song.barStart(from); }
    double beats() const { return ed.proc.doc().song.barStart(to) - t0(); }
    juce::Rectangle<float> noteRect(const SNote& n) const {
        const float rowH = (roll.getHeight() - 12) / (float) std::max(1, hi - lo + 1);
        const float x = roll.getX() + 8 + (float) ((roll.getWidth() - 16) * (n.start - t0()) / beats());
        const float w = std::max(3.0f, (float) ((roll.getWidth() - 16) * n.len / beats()) - 1.5f);
        return {x, roll.getY() + 6 + (hi - n.pitch) * rowH, w, std::max(3.0f, rowH - 1)};
    }
    void drawRoll(juce::Graphics& g, const Doc& d) {
        g.setColour(juce::Colour(0xff21170D)); g.fillRoundedRectangle(roll, 5);
        g.setColour(line); g.drawRoundedRectangle(roll.reduced(0.5f), 5, 1);
        const auto& s = d.song;
        for (int b = from + 1; b < to; ++b) {
            const float xx = roll.getX() + 8 + (float) ((roll.getWidth() - 16) * (s.barStart(b) - t0()) / beats());
            g.setColour(line); g.fillRect(xx, roll.getY() + 4, 1.0f, roll.getHeight() - 8);
        }
        g.saveState(); g.reduceClipRegion(roll.reduced(2).toNearestInt());
        for (int k = 0; k < (int) voices.size(); ++k)
            for (auto& n : voices[(size_t) k]) {
                const auto r = noteRect(n);
                g.setColour(kMV[k % kMaxVoices]); g.fillRoundedRectangle(r, 2);
                if (sel.count(keyOf(n))) { g.setColour(juce::Colours::white); g.drawRoundedRectangle(r.expanded(1.0f), 2.5f, 1.6f); }
            }
        g.restoreState();
        if (voices.empty() || [&] { for (auto& v : voices) if (!v.empty()) return false; return true; }()) {
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(12.0f)); tDrawText(g, "No notes here", roll, juce::Justification::centred);
        }
    }
    void detect() {
        const auto v = findVoices(ed.proc.doc().song, from, to, want);
        voices = v.notes;
        grids.assign(voices.size(), {}); gridOpen = -1;
        sel.clear();
        lo = 127; hi = 0; for (auto& vv : voices) for (auto& n : vv) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        if (lo > hi) { lo = 48; hi = 84; }
        lo -= 2; hi += 2;
        startFromColour();
        repaint();
    }
    void startFromColour() {
        VoiceSplit vs = split();
        players.assign(voices.size(), {});
        patterns.resize(voices.size(), 0); grids.resize(voices.size());
        const auto& cs = voiceColours();
        for (int col : colours) {   // 1.76.1: each family adds its player to each voice (the first family leads)
            const auto auto_ = voicePlayers(vs, col);
            for (size_t k = 0; k < voices.size(); ++k) {
                auto add = [&] (int p) { if (p >= 0 && std::find(players[k].begin(), players[k].end(), p) == players[k].end()) players[k].push_back(p); };
                add(k < auto_.size() ? auto_[k] : V1);
                if (k == 0 && col >= 0 && col < (int) cs.size()) add(cs[(size_t) col].topDouble);
            }
        }
    }
    VoiceSplit split() const {
        VoiceSplit vs; vs.voices = (int) voices.size(); vs.found = vs.voices; vs.notes = voices;
        for (int k = 0; k < vs.voices; ++k) {
            vs.roles.push_back(k == 0 ? LineRole::Melody : k == vs.voices - 1 && vs.voices > 1 ? LineRole::Bass : LineRole::Harmony);
            int a = 127, b = 0; for (auto& n : voices[(size_t) k]) { a = std::min(a, n.pitch); b = std::max(b, n.pitch); }
            vs.range.push_back({a, b});
        }
        return vs;
    }
    // the selected notes go to voice k (k == count: a new voice); empty voices go; voices stay in order, top first
    void moveSelection(int k) {
        if (sel.empty()) { ed.toast("Select notes first: drag a box over them in the roll, or click them (shift-click adds).", 4); return; }
        if (k > (int) voices.size() || k >= kMaxVoices) return;
        if (k == (int) voices.size()) { voices.push_back({}); players.push_back({V1}); patterns.push_back(0); grids.push_back({}); }
        std::vector<SNote> moving;
        for (auto& v : voices) { for (auto& n : v) if (sel.count(keyOf(n))) moving.push_back(n); v.erase(std::remove_if(v.begin(), v.end(), [&] (const SNote& n) { return sel.count(keyOf(n)) > 0; }), v.end()); }
        for (auto& n : moving) voices[(size_t) k].push_back(n);
        std::sort(voices[(size_t) k].begin(), voices[(size_t) k].end(), [] (const SNote& a, const SNote& b) { return a.start < b.start || (a.start == b.start && a.pitch > b.pitch); });
        // empty voices go (with their instruments and rhythms)
        for (int q = (int) voices.size() - 1; q >= 0; --q) if (voices[(size_t) q].empty()) { voices.erase(voices.begin() + q); players.erase(players.begin() + q); patterns.erase(patterns.begin() + q); if (q < (int) grids.size()) grids.erase(grids.begin() + q); if (gridOpen == q) gridOpen = -1; }
        // top first: by average pitch, carrying instruments and rhythms with them
        std::vector<int> order(voices.size()); for (size_t i = 0; i < order.size(); ++i) order[i] = (int) i;
        auto avg = [&] (int q) { double s = 0; for (auto& n : voices[(size_t) q]) s += n.pitch; return voices[(size_t) q].empty() ? 0.0 : s / voices[(size_t) q].size(); };
        std::stable_sort(order.begin(), order.end(), [&] (int a, int b) { return avg(a) > avg(b); });
        std::vector<std::vector<SNote>> v2; std::vector<std::vector<int>> p2; std::vector<int> r2; std::vector<RGrid> g2;
        grids.resize(voices.size());
        for (int q : order) { v2.push_back(voices[(size_t) q]); p2.push_back(players[(size_t) q]); r2.push_back(patterns[(size_t) q]); g2.push_back(grids[(size_t) q]); }
        voices = v2; players = p2; patterns = r2; grids = g2; gridOpen = -1;
        sel.clear();
        repaint();
    }
    float rowH = 40; int showReps = 0;
    // 1.80: the instruments you gave several voices: which, its voices, and whether the tune (voice 1) is one of them
    std::vector<std::tuple<int, std::vector<int>, bool>> repeats() const {
        std::vector<std::tuple<int, std::vector<int>, bool>> out;
        for (int p = 0; p < kParts; ++p) {
            std::vector<int> ks; for (int k = 0; k < (int) players.size(); ++k) if (std::find(players[(size_t) k].begin(), players[(size_t) k].end(), p) != players[(size_t) k].end()) ks.push_back(k);
            if (ks.size() >= 2) out.push_back({p, ks, ks.front() == 0});
        }
        return out;
    }
    void keepAsMine() {
        ed.askText("Name of this orchestration", "My orchestration", [this] (const juce::String& t) {
            if (t.trim().isEmpty()) return;
            auto v = myorch::load();
            v.erase(std::remove_if(v.begin(), v.end(), [&] (const myorch::Saved& s) { return s.name == t.trim(); }), v.end());
            myorch::Saved s; s.name = t.trim(); s.players = players; s.patterns = patterns; s.grids = grids; s.around = around;
            v.push_back(s); myorch::save(v);
            ed.toast(U8("Kept: \xe2\x80\x9c") + s.name + U8("\xe2\x80\x9d. Use it in any section or song: Orchestrate \xe2\x80\xba Mine \xe2\x96\xbe."), 6);
        });
    }
    void mineMenu(juce::Rectangle<float> where) {
        const auto v = myorch::load();
        juce::PopupMenu m; m.addSectionHeader("Your orchestrations");
        if (v.empty()) m.addItem(-1, "None kept yet (Keep as mine)", false);
        for (int i = 0; i < (int) v.size(); ++i) m.addItem(1 + i, v[(size_t) i].name + "  (" + juce::String((int) v[(size_t) i].players.size()) + " voices)");
        ed.showMenu(m, where.translated(0, 4), [this, v] (int r) {
            if (r <= 0 || r > (int) v.size()) return;
            const auto& s = v[(size_t) r - 1];
            for (size_t k = 0; k < players.size() && k < s.players.size(); ++k) {
                players[k] = s.players[k];
                if (k < patterns.size()) patterns[k] = s.patterns[k];
                if (k < grids.size()) grids[k] = s.grids[k];
            }
            around = s.around;
            repaint();
            ed.toast(U8("\xe2\x80\x9c") + s.name + U8("\xe2\x80\x9d on your voices (in order). Make it to use it."), 5);
        });
    }
    void percMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m; const auto& pl = ed.proc.doc().plan;
        m.addSectionHeader("Percussion on top of your voices");
        m.addItem(1, "None", true, percIdea < 0);
        for (int i = 0; i < ideaCount(pl); ++i) if (ideaKind(ideaAt(pl, i)) == 3) m.addItem(100 + i, s8(ideaAt(pl, i).name), true, percIdea == i);
        ed.showMenu(m, where.translated(0, 4), [this] (int r) { if (r == 1) percIdea = -1; else if (r >= 100) percIdea = r - 100; else return; repaint(); });
    }
    void runsMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m; const auto& F = builtInFlourishes();
        m.addSectionHeader("Runs on top of your voices");
        m.addItem(1, "None", true, runs < 0);
        for (int i = 0; i < (int) F.size(); ++i) m.addItem(100 + i, juce::String(F[(size_t) i].name) + U8("  \xc2\xb7  ") + juce::String(F[(size_t) i].says), true, runs == i);
        ed.showMenu(m, where.translated(0, 4), [this] (int r) { if (r == 1) runs = -1; else if (r >= 100) runs = r - 100; else return; repaint(); });
    }
    void instrumentsMenu(int k, juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader("Voice " + juce::String(k + 1) + U8(": tick who plays it (the first leads, the others double it)"));
        const auto& cur = players[(size_t) k];
        addInstrumentItems(m, 100, [] (int p) { return !isDrum(p) && p != Ti; },   // 1.84.3: Backstage's order, under the groups' titles
                           [&cur] (int p) { return std::find(cur.begin(), cur.end(), p) != cur.end(); },
                           [&cur] (int p) { juce::String n = part(p).name; if (!cur.empty() && cur.front() == p) n << U8("  (leads)"); return n; });
        m.addSeparator();
        m.addItem(1, "Only this one: clear the others", !cur.empty());
        ed.showMenu(m, where.translated(0, 4), [this, k] (int r) {
            auto& c = players[(size_t) k];
            if (r == 1) { if (!c.empty()) c.resize(1); repaint(); return; }
            if (r < 100 || r >= 100 + kParts) return;
            const int p = r - 100;
            const auto it = std::find(c.begin(), c.end(), p);
            if (it != c.end()) c.erase(it); else c.push_back(p);
            repaint();
        });
    }
    void rhythmMenu(int k, juce::Rectangle<float> where) {
        const auto& P = rhythmPatterns();
        juce::PopupMenu m;
        m.addItem(1000, "As you played", true, patterns[(size_t) k] == 0);
        std::vector<std::string> groups;
        for (size_t i = 1; i < P.size(); ++i) if (std::find(groups.begin(), groups.end(), P[i].group) == groups.end()) groups.push_back(P[i].group);
        for (auto& gname : groups) {
            juce::PopupMenu sub;
            for (size_t i = 1; i < P.size(); ++i) if (P[i].group == gname) sub.addItem(1000 + (int) i, juce::String(P[i].name) + (P[i].says.empty() ? juce::String() : U8("  \xc2\xb7  ") + juce::String(P[i].says)), true, patterns[(size_t) k] == (int) i);
            m.addSubMenu(juce::String(gname), sub);
        }
        ed.showMenu(m, where.translated(0, 4), [this, k] (int r) { if (r >= 1000 && r < 1000 + (int) rhythmPatterns().size()) { patterns[(size_t) k] = r - 1000; repaint(); } });
    }
    std::vector<std::vector<int>> playersFor(int only) const {
        auto pl = players;
        if (only >= 0) for (int q = 0; q < (int) pl.size(); ++q) if (q != only) pl[(size_t) q].clear();
        return pl;
    }
    void hear(int k) {
        auto& p = ed.proc;
        if (p.auditioning() && heard == k) { p.stopAudition(); heard = -2; repaint(); return; }
        if (p.hostPlaying()) { ed.toast("Stop your DAW first, then listen."); return; }
        Doc draft = p.doc();
        grids.resize(voices.size());
        if (orchestrateBars(draft, from, to, split(), playersFor(k), patterns, k < 0 && around, &grids) <= 0) return;   // 1.76: heard as it will play
        p.auditionDoc(draft, -1, draft.song.barStart(from), draft.song.barStart(to), true);
        heard = k; repaint();
    }
    void apply() {
        ed.proc.stopAudition();
        grids.resize(voices.size());
        const auto vs = split(); const auto pl = players; const auto pt = patterns; const auto gr = grids; const int a = from, b = to; const bool ar = around;
        const auto sm = splitMode; const int pc = percIdea, rn = runs;
        bool askSecond = false; for (auto& [q, ks, tune] : repeats()) { auto it = sm.find(q); if (tune && (it == sm.end() || it->second != 1)) askSecond = true; }
        auto& E = ed;
        close();
        int made = 0;
        // 1.76: your sketch stays as you played it: your voices and who plays them are kept beside it (change them any time)
        E.proc.edit("Orchestrate", [&made, a, b, vs, pl, pt, gr, ar, sm, pc, rn] (Doc& dd) {
            std::vector<Section> before; for (auto& sc : dd.plan.sections) if (sc.startBar < b && sc.endBar > a) before.push_back(sc);
            made = orchestrateBars(dd, a, b, vs, pl, pt, ar, &gr);
            // 1.84.6, your rule: what you change here shows on the Podium: the instruments whose voice changed (who plays it,
            // its rhythm) lose the bars you had written for them by hand in these bars; the others keep theirs
            for (auto& old : before) for (auto& sc : dd.plan.sections) if (sc.startBar == old.startBar && sc.endBar == old.endBar) {
                const auto ch = orchChangedParts(old, sc);
                if (!ch.empty()) dropKeptBars(dd.plan, ch, std::max(a, sc.startBar), std::min(b, sc.endBar));
            }
            for (auto& sc : dd.plan.sections) if (sc.startBar < b && sc.endBar > a && !sc.orch.empty()) {   // 1.80: the tracks, and what plays on top
                sc.orchSplit = sm;
                if (pc != sc.perc) { if (pc >= 0) { setPercussionOff(sc, false); chooseIdea(dd.plan, sc, pc); } else sc.perc = -1; }
                sc.flourish = rn;
            }
            if (made > 0) { dd.plan.magicRec = false; dd.plan.liveTarget = 4; }   // 1.80: made: live plays it as Smart plays an idea (your hands: tune, chords, bass)
        });
        if (made <= 0) { E.toast("Nothing to play in these bars.", 4); return; }
        int pats = 0; for (int x : pt) pats += x > 0 ? 1 : 0;
        E.toast(U8("Orchestrate: ") + juce::String(vs.voices) + " voices on their instruments" + (pats > 0 ? ", " + juce::String(pats) + (pats == 1 ? " in a rhythm" : " in rhythms") : juce::String()) + "."
                + U8(" Your sketch is untouched: open Orchestrate again to change anything. Cmd+Z to undo.")
                + (askSecond ? U8(" An instrument plays the tune and another voice: load its second track (Backstage \xe2\x80\xba that instrument \xe2\x80\xba Playing \xe2\x80\xba Second track) to hear both.") : juce::String()), askSecond ? 12 : 8);
    }
};

std::unique_ptr<Overlay> makeMagicPianoCard(BatutaEditor& e, int a, int b) { return std::make_unique<MagicPianoCard>(e, std::max(0, a), std::max(a + 1, b)); }
