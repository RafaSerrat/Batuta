// 3 · Sections: the timeline of your song in sections (A, B, chorus...) that
// you move, name, split and join; and for each instrument in each section, its
// role, figure, articulation, octave and level. The articulation becomes a key
// switch on that instrument's Logic track (Outputs has the maps).
#include "Timeline.h"
#include "ZoomPill.h"

using namespace look;
// 1.40: the versions that could double a part in a section (you have them, and they aren't the one playing it already)
static int doublers(const bt::Doc& d, int si, int p) {
    int m = 0; const int mainV = bt::playersFor(d, si, p);
    for (int v = 0; v < 4; ++v) if (v != mainV && (v == 0 || bt::versionOutput(d, p, v) >= 0)) m |= 1 << v;
    return m;
}
using namespace bt;


// 1.82.8: the last section made shorter: the bars after it get a section of their own (the same idea), never none
// (your report of 11:09: A dragged back to bar 2 of 25: the rest of the song had no section, so nothing played there)
static inline void coverRest(Doc& d, int i, int oldEnd) {   // 1.83.10: the last section made shorter: the song ends with it when the bars after are empty; with music there, those bars become a new section
    (void) oldEnd; auto& v = d.plan.sections; if (i < 0 || i + 1 != (int) v.size()) return;
    const int e = v[(size_t) i].endBar;
    if (e >= d.song.bars) return;
    const double cut = d.song.barStart(e);
    bool music = false;
    for (auto& l : d.song.lines) { for (auto& n : l.notes) if (n.start >= cut - 1e-6) { music = true; break; } if (music) break; }
    if (!music) for (auto& [k, c] : d.song.chordEdits) { (void) c; if (k / 1000.0 >= cut - 1e-6) { music = true; break; } }
    if (!music) for (auto& be : d.plan.edits) if (be.bar >= e && !be.list.empty()) { music = true; break; }
    if (!music) {
        d.song.bars = e;
        for (auto it = d.song.chordEnds.begin(); it != d.song.chordEnds.end();) { if (it->first / 1000.0 >= cut - 1e-6) it = d.song.chordEnds.erase(it); else { it->second = std::min(it->second, cut); ++it; } }
        analyse(d.song); d.expr.fit(d.song.length());
        return;
    }
    Section copy = v[(size_t) i]; copy.startBar = e; copy.endBar = d.song.bars;
    char next = 'A'; for (auto& x : v) if (x.name.size() == 1 && x.name[0] >= next) next = (char) (x.name[0] + 1);
    copy.name = std::string(1, next);
    v.push_back(copy);
}
class SectionsView : public View {
public:
    // 1.72.4: where a card's Close-up opens: its section's first bar; with no sections yet (a new song: only LIVE), bar 1
    // (before: nothing opened at all in a song without sections)
    int closeUpBar(int target) const { const auto& pl = proc.doc().plan.sections; return target >= 0 && target < (int) pl.size() ? pl[(size_t) target].startBar : 0; }
    void auditSet(const char* w, int v) override {   // 1.69.4: the checks' pictures: a card open as a click opens it
        const juce::String k(w);
        if (k == "rowPage") { rowPage = v; sel = {-1, -1}; repaint(); return; }   // 1.72.4: the More pages
        if (k == "selSection") { sel.section = v; if (v >= 0) ed.selectedSection = v; cardScroll = 0; repaint(); }
        else if (k == "selPart") { sel.part = v; if (v >= 0 && v < kParts) ed.selectedPart = v; cardScroll = 0; repaint(); }
        else if (k == "liveCell" && v >= 0 && v < kParts) setCell(-2, v, [] (Cell& c) { c.octave = 1; });   // 1.71.2: the checks change a LIVE card as a click does
    }
    explicit SectionsView(BatutaEditor& e) : View(e) {
        tm.len = 0;
        hZoom.setTooltip("Zoom the timeline (Cmd + scroll, pinch); scroll or swipe sideways to move along");   // 1.3: Sonotation's zoom
        hZoom.onChange = [this] (float v) { const auto& s = proc.doc().song; const double want = zoomShown(v, tl::viewTotal(s), 4.0); tl::zoom(tm, s, want / std::max(1e-6, tm.len), tm.start + tm.len / 2); syncColumns(); repaint(); };
        addAndMakeVisible(hZoom);
        ed.cardOpen = [this] (int p, int si, juce::Point<float> at) { openCard(p, si, at); };
        ed.cardClose = [this] { stageMode = false; sel = {-1, -1}; };
        ed.stripAdd = [this] (juce::Rectangle<float> r) { addMenu(r.translated(0, -(float) BatutaEditor::Top)); };
        ed.stripSplit = [this] { splitAtCursor(); };
        ed.stripSectionMenu = [this] (int i, juce::Rectangle<float> r) { sectionMenu(i, r.translated(0, -(float) BatutaEditor::Top)); };
        ed.stripLive = [this] (juce::Rectangle<float> r) { liveMenu(r.translated(0, -(float) BatutaEditor::Top)); };
        ed.stripCheck = [this] (juce::Rectangle<float> r) { checkMenu(r.translated(0, -(float) BatutaEditor::Top)); };
        ed.stripTempo = [this] (int si, juce::Rectangle<float> r) { tempoMenu(si, r.translated(0, -(float) BatutaEditor::Top)); };
    }

    // 1.9: card mode. The grid isn't drawn: only a player's card, beside its chair on the stage.
    bool stageMode = false;
    juce::Point<float> anchor;   // the chair, in this view's coordinates
    void openCard(int p, int si, juce::Point<float> at) { sel = {p, si}; cardMove = {}; cardScroll = 0; anchor = at; stageMode = true; cardTop = -1; repaint(); }
    // 1.69.8: the card stays where it opened. It used to be placed from its own height, so when a choice made it shorter or
    // taller (Rest hides a row) the whole card jumped and the next click landed on another button (Rest, then Melody under
    // the mouse). Now its top is kept; it moves up only as far as it must when it grows past the bottom of the window
    mutable float cardTop = -1; mutable int cardTopFor = -1;
    float secCardTop = -1; int secCardTopFor = -1;   // 1.69.8: the Sections card's top, kept while it stays open
    juce::Rectangle<float> placeCard(float CW, float CH) const {
        const bool right = anchor.x < 640;
        const float x = right ? anchor.x + 40 : anchor.x - 40 - CW;
        const float lowest = std::max(48.0f, (float) getHeight() - 8 - CH);
        const int forWhat = sel.part * 1000 + sel.section;
        if (cardTop < 0 || cardTopFor != forWhat) { cardTop = juce::jlimit(48.0f, lowest, anchor.y - CH * 0.4f); cardTopFor = forWhat; }   // 1.9: below the family buttons
        else if (cardTop > lowest) cardTop = lowest;   // it grew past the bottom: up just enough
        return {juce::jlimit(8.0f, (float) getWidth() - 8 - CW, x), cardTop, CW, CH};
    }
    static constexpr float X0 = 256, XW = 916, RulerY = 16, BlockY = 33, ChordsY = 69, TempoY = 81, TempoH = 14, HeadY = 101, GridY = 151, RowH = 14, NameX = 107;   // 1.70: as the approved mockup (27 rows in groups)
    static constexpr float BlockH = 34, HeadH = 42, FootY = 567;
    std::vector<float> rowTops;   // 1.70: each row's top on this page (a small gap between the groups)
    float rowTop(int r) const { return r >= 0 && r < (int) rowTops.size() ? rowTops[(size_t) r] : GridY + r * RowH; }
    // 1.70: a cell of the grid, as the mockup: a soft fill in the role's colour, a bar at its left, the role, and what it plays at the right.
    // Nobody plays (Rest): an empty cell; pointing at it says how to give the instrument a job
    // reserve: room kept free at the right end for the cell's marks (your change, bars you edited): 1.70.1 the words stop
    // before them (before, the marks sat on top of the words)
    void cellTag(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, juce::Colour c, bool strong, const juce::String& right, const juce::String& who = {}, float reserve = 0) {
        if (t.equalsIgnoreCase("Rest")) {
            if (isHover(r) && who.isNotEmpty()) {
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.3f)); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1);
                g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f)); tDrawText(g, "+ give " + who + " a job", r.reduced(8, 0), juce::Justification::centredLeft, true);
            }
            return;
        }
        g.setColour(c.withAlpha(strong ? 0.2f : 0.14f)); g.fillRoundedRectangle(r, 4);
        { juce::Graphics::ScopedSaveState ss(g); juce::Path cl; cl.addRoundedRectangle(r, 4); g.reduceClipRegion(cl); g.setColour(c); g.fillRect(r.getX(), r.getY(), 2.0f, r.getHeight()); }
        g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold));
        const float tw = textWidth(ui(12.0f, Weight::Semibold), sentence(t));
        tDrawText(g, sentence(t), r.withTrimmedLeft(8).withTrimmedRight(4 + reserve).expanded(0, 1), juce::Justification::centredLeft, true);
        if (right.isNotEmpty()) { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(12.0f)); tDrawText(g, right, r.withTrimmedLeft(8 + tw + 8).withTrimmedRight(7 + reserve).expanded(0, 1), juce::Justification::centredRight, true); }
    }
    // the marks at a cell's right end, in the room cellTag kept for them: the dot (yours, or the colour's), the bars you edited
    static float markRoom(bool dotOn, int pinned) { return (dotOn ? 9.0f : 0.0f) + (pinned > 0 ? textWidth(mono(9.5f), U8("\xe2\x97\x86") + juce::String(pinned)) + 5 : 0.0f); }
    void cellMarks(juce::Graphics& g, juce::Rectangle<float> r, bool dotOn, juce::Colour dotC, int pinned) {
        float x = r.getRight() - 5;
        if (dotOn) { g.setColour(dotC); g.fillEllipse(x - 2.5f, r.getCentreY() - 2.5f, 5, 5); x -= 9; }
        if (pinned > 0) { const auto t = U8("\xe2\x97\x86") + juce::String(pinned); const float w = textWidth(mono(9.5f), t); g.setColour(juce::Colour(0xffE8B66B)); g.setFont(mono(9.5f)); tDrawText(g, t, juce::Rectangle<float>(x - w, r.getY(), w + 1, r.getHeight()), juce::Justification::centredRight); }
    }
    static constexpr int kRows = kParts;   // the orchestra page: every instrument (1.69.5: 27, with the piccolo)

    void tick() override { repaint(); }

    void paint(juce::Graphics& g) override {
        beginHits();
        edges.clear(); blocks.clear();
        const auto& d = proc.doc();
        const auto& s = d.song;
        const auto& plan = d.plan;
        if (tm.len <= 0) { tm.start = 0; tm.len = s.length(); }
        tl::fitView(tm, s, s.length());
        tm.x = X0; tm.w = XW;
        if (stageMode) {
            hZoom.setVisible(false);
            const int n = (int) plan.sections.size();
            if (sel.part < 0 || !((sel.section >= 0 && sel.section < n) || sel.section == -2)) { juce::MessageManager::callAsync([e = &ed] { e->closePlayerCard(); }); return; }
            tempoDrag = {};   // 1.70.1: the Sections page's buttons are not on screen: none of them answers a click
            if (sel.part >= 100) paintPercCard(g, 1, 0); else paintStageCard(g);
            return;
        }
        panelBox(g, {97, 4, 1086, 582}, "");
        hit({NameX, RulerY - 2, 0, 0}, [this] { ed.toast("Drag a section to move it with its music (Option-drag: a copy). Drag an edge to make it longer or shorter: the score gets or loses those bars too (Option-drag an edge: only the line between two sections moves). Double-click a name to rename it. Right-click a section for more (empty bars before or after it, transition into it, the ending, tempo). Click a cell below.", 7); }, "Drag a section to move it with its music (Option-drag: a copy). Drag an edge to make it longer or shorter. Double-click a name to rename it. Right-click a section for more (empty bars before or after it, transition into it, the ending, tempo). Click a cell below.");
        hZoom.setBounds((int) (X0 + XW - 126), (int) TempoY - 3, 120, 20);   // over the tempo lane's right end
        hZoom.setValue(zoomValue(tm.len, tl::viewTotal(s), 4.0));
        { const bool cardOpen = sel.part >= 0; if (hZoom.isVisible() == cardOpen) hZoom.setVisible(!cardOpen); }   // 1.4: not over an open card
        {   // the section tools: add, split, check (DUPLICATE and the rest are in each section's menu: right-click it)
            auto ad = juce::Rectangle<float>(NameX, 19, 126, 28), sp = juce::Rectangle<float>(NameX, 52, 51.7f, 28);
            chip(g, ad, "+ Add section", ChipStyle::On, isHover(ad), 6, 8.0f);
            hit(ad, [this, ad] { addMenu(ad); }, "New bars at the end of the song, copying the music of the section you choose");
            chip(g, sp, "Split", ChipStyle::Off, isHover(sp), 6, 8.0f);
            hit(sp, [this] { splitAtCursor(); }, "Split the section at the cursor (click a bar number to move the cursor)");
            // the tempo: its menu, and the tempo map to drag into Logic
            auto tr = juce::Rectangle<float>(NameX + 55.7f, 52, 70.3f, 28), dr = juce::Rectangle<float>(NameX, 85, 66, 28);
            chip(g, tr, U8("Tempo \xe2\x96\xbe"), ChipStyle::Off, isHover(tr), 6, 7.5f);
            hit(tr, [this, tr] { tempoMenu(sectionAtX(-1), tr); }, "Tempo changes: a section's own tempo, a ritardando or accelerando, the DAW's tempo map");
            chip(g, dr, U8("\xe2\xac\x87 Map"), ChipStyle::Off, isHover(dr), 6, 7.5f);
            tempoDrag = dr;
            hit(dr, [this] { ed.saveTempoMap(); }, "Drag into your DAW: the tempo map and the sections as markers (click to save the file)");
        }
        tl::ruler(g, tm, s, RulerY, 16, ed.selFrom, ed.selTo, true);
        tl::loopBar(g, tm, proc.loopOn, proc.loopFrom, proc.loopTo, RulerY - 4);
        // ---- sections
        for (size_t si = 0; si < plan.sections.size(); ++si) {
            const auto& sec = plan.sections[si];
            const double a = s.barStart(sec.startBar), b = s.barStart(sec.endBar);
            if (!tm.visible(a, b)) continue;
            const float xa = std::max(X0, tm.xOf(a)) + 1, xb = std::min(X0 + XW, tm.xOf(b)) - 2;
            auto r = juce::Rectangle<float>(xa, BlockY, xb - xa, BlockH);
            blocks.push_back({r, (int) si});   // 1.26: to drag the whole block
            const bool on = (int) si == ed.selectedSection;
            const auto c = sectionColour((int) si);
            {   // 1.70: as the mockup: a soft fall of its colour, its colour along the top (all round when picked)
                juce::ColourGradient gr(c.withAlpha(on ? 0.267f : 0.15f), 0, r.getY(), c.withAlpha(0.04f), 0, r.getBottom(), false);
                g.setGradientFill(gr); g.fillRoundedRectangle(r, 5);
                if (on) { g.setColour(c); g.drawRoundedRectangle(r.reduced(1.0f), 5, 2.0f); }
                else {
                    g.setColour(c.withAlpha(isHover(r) ? 0.5f : 0.3f)); g.drawRoundedRectangle(r.reduced(0.5f), 5, 1.0f);
                    juce::Graphics::ScopedSaveState ss(g); juce::Path cl; cl.addRoundedRectangle(r, 5); g.reduceClipRegion(cl);
                    g.setColour(c); g.fillRect(r.getX(), r.getY(), r.getWidth(), 2.0f);
                }
            }
            const float buildW = sec.build > 0 && r.getWidth() > 60 ? 20.0f : 0.0f;   // 1.70: room for its crescendo mark
            {   // the name, and its idea under it (pointing at it shows them whole)
                g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold));
                tDrawText(g, s8(sec.name), juce::Rectangle<float>(r.getX() + 8, r.getY() + 4.5f, r.getWidth() - 14 - buildW, 15), juce::Justification::centredLeft, true);
                if (r.getWidth() > 40) { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f)); tDrawText(g, fitIdeaLabel(s8(ideaLabel(plan, sec)), r.getWidth() - 14), juce::Rectangle<float>(r.getX() + 8, r.getY() + 20.5f, r.getWidth() - 14, 11), juce::Justification::centredLeft, true); }
            }
            if (sec.transIn != 0 && tm.xOf(a) >= X0 - 1) {   // a transition into it: a diamond on its edge
                juce::Path dm; const float cx = r.getX() - 1, cy = BlockY - 2; dm.addQuadrilateral(cx, cy - 5, cx + 5, cy, cx, cy + 5, cx - 5, cy);
                g.setColour(midi); g.fillPath(dm);
            }
            if (buildW > 0) {   // it builds: a crescendo mark at the top right (1.70: before, a line across the block, over its name)
                const float x1 = r.getRight() - 22, x2 = r.getRight() - 8, cy = r.getY() + 12;
                juce::Path ramp; ramp.startNewSubPath(x2, cy - 4); ramp.lineTo(x1, cy); ramp.lineTo(x2, cy + 4);
                g.setColour(juce::Colour(0xffFF8C79).withAlpha(0.85f)); g.strokePath(ramp, juce::PathStrokeType(sec.build >= 2 ? 1.8f : 1.2f));
            }
            const int i = (int) si;
            hitE(r, [this, i] (const juce::MouseEvent& e) {
                ed.selectedSection = i;
                if (e.getNumberOfClicks() > 1) rename(i);
                else if (e.mods.isPopupMenu()) sectionMenu(i);
            }, s8(sec.name) + U8(" \xc2\xb7 bars ") + juce::String(sec.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sec.endBar) + U8(" \xc2\xb7 ") + s8(ideaLabel(plan, sec))
               + (sec.transIn ? U8(" \xc2\xb7 into it: ") + juce::String(transitionName((Transition) sec.transIn)) : juce::String()) + ". Click to pick, drag to move it with its music (Option: a copy), double-click to rename, right-click for more.");
            if (sec.transIn != 0 && tm.xOf(a) >= X0 - 1) {   // the diamond: change the transition or edit its notes
                auto dr = juce::Rectangle<float>(r.getX() - 8, BlockY - 9, 14, 14);
                hit(dr, [this, i, dr] { transitionMenu(i, dr); }, "Into " + s8(sec.name) + ": " + juce::String(transitionName((Transition) sec.transIn)) + ". Click to change it or edit its notes.");
            }
            // the edge to drag (after the last section too, in a song you build section by section)
            if (si + 1 < plan.sections.size() || plan.openEnd) {
                auto edge = juce::Rectangle<float>(xb - 2, BlockY - 4, 8, 36);
                const bool overEdge = isHover(juce::Rectangle<float>(xb + 2 - 12, BlockY - 6, 24, BlockH + 12));
                if (overEdge || dragEdge == i) { g.setColour(juce::Colour(0xffF3EADF)); g.fillRoundedRectangle(edge.withHeight(BlockH + 8).reduced(1.5f, 0), 3); }   // 1.70: shown where you can grab it
                // easy to grab: a wide zone around the line (the end of this block and the start of the next)
                edges.push_back({juce::Rectangle<float>(xb + 2 - 12, BlockY - 6, 24, BlockH + 12), i});
            }
        }
        if (moveActive && moveArm >= 0 && moveArm < (int) plan.sections.size()) {   // 1.26: the block you drag, and where it lands
            const auto& ms = plan.sections[(size_t) moveArm];
            const float w = tm.xOf(s.barStart(ms.endBar)) - tm.xOf(s.barStart(ms.startBar));
            const auto c = sectionColour(moveArm);
            const bool copy = juce::ModifierKeys::currentModifiers.isAltDown();
            if (moveTarget >= 0) {
                const float tx = tm.xOf(s.barStart(moveTarget));
                g.setColour(juce::Colour(0xffFFC94A)); g.fillRoundedRectangle(tx - 1.5f, RulerY - 2, 3, BlockY + BlockH + 6 - RulerY, 1.5f);
                juce::Path tri; tri.addTriangle(tx - 6, RulerY - 4, tx + 6, RulerY - 4, tx, RulerY + 4); g.fillPath(tri);
            }
            auto gr = juce::Rectangle<float>(moveX - moveGrab, BlockY - 3, std::max(30.0f, w), BlockH);
            g.setColour(c.withAlpha(0.32f)); g.fillRoundedRectangle(gr, 4);
            g.setColour(c); g.drawRoundedRectangle(gr.reduced(0.5f), 4, 1.5f);
            labelFit(g, s8(ms.name) + (copy ? U8("  + copy") : juce::String()), gr.reduced(8, 0), 12, 10.5f, text, juce::Justification::centredLeft, Weight::Semibold);
        }
        // chords
        for (size_t ci = 0; ci < s.chords.size(); ++ci) {
            const auto& c = s.chords[ci];
            if (!c.chord.valid()) continue;
            // 1.70: a chord over several bars: its name once, across them
            double cEnd = c.end;
            while (ci + 1 < s.chords.size() && s.chords[ci + 1].chord.valid() && s.chords[ci + 1].name == c.name && std::abs(s.chords[ci + 1].start - cEnd) < 1e-3) cEnd = s.chords[++ci].end;
            if (!tm.visible(c.start, cEnd)) continue;
            const float xa = tm.xOf(c.start), xb = tm.xOf(cEnd);
            if (xb - xa < 18) continue;
            { typo::Quiet q; g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, s8(c.name), juce::Rectangle<float>(xa + 2, ChordsY, xb - xa - 3, 11), juce::Justification::centredLeft, true); }   // a short chord in a narrow bar: shortened on purpose
        }
        paintTempoLane(g);
        tl::playhead(g, tm, proc.playheadBeat(), RulerY, TempoY + TempoH, proc.hostPlaying() || proc.previewing());
        if (ghostBar > 0) { const float gx = tm.xOf(s.barStart(ghostBar)); g.setColour(audio); g.fillRect(gx - 1.0f, BlockY - 6, 2.0f, BlockH + 12); }
        // click the chords row or the space under the sections: play from there
        hitE({X0, ChordsY - 1, XW, 10}, [this] (const juce::MouseEvent& e) { playHere(e.position.x); }, "Click to play from here");

        // ---- the grid
        const int n = (int) plan.sections.size();
        const int cols = std::min(3, std::max(1, n));            // song sections shown (the LIVE column comes first)
        // the columns follow the section you pick, but you can scroll away from it (arrows, a swipe, the timeline)
        if (ed.selectedSection != followedSection) {
            followedSection = ed.selectedSection;
            if (ed.selectedSection < colStart) colStart = ed.selectedSection;
            if (ed.selectedSection >= colStart + cols) colStart = ed.selectedSection - cols + 1;
        }
        colStart = juce::jlimit(0, std::max(0, n - cols), colStart);
        // the timeline shows the sections in the columns
        if (n > 0 && colStart != shownCol) {
            shownCol = colStart;
            const double a = s.barStart(plan.sections[(size_t) colStart].startBar), z = s.barStart(plan.sections[(size_t) std::min(n - 1, colStart + cols - 1)].endBar);
            if (a < tm.start || z > tm.start + tm.len) { tm.start = a - (tm.len - std::min(tm.len, z - a)) * 0.1; tl::fitView(tm, s, tm.len); }
        }
        const float cw = (XW - 8 * cols) / (cols + 1);
        const auto& A = proc.arrangement();
        const Plan lp = livePlan(effectivePlan(proc.doc()), s);   // 1.22: with the instruments you have
        std::array<CellInfo, kParts> liveCells;
        for (int p = 0; p < kParts; ++p) liveCells[(size_t) p] = resolveCell(lp, s, 0, p, plan.colour);
        auto colX = [&] (int c) { return X0 + c * (cw + 8); };   // c = 0 is LIVE
        {   // ---- the LIVE column's head
            auto hr = juce::Rectangle<float>(colX(0), HeadY, cw, HeadH);
            const int follow = proc.liveChoice.load();
            const juce::Colour lc {0xffEDE2D8};
            { juce::ColourGradient gr(lc.withAlpha(follow == -1 ? 0.2f : 0.133f), 0, hr.getY(), lc.withAlpha(0.03f), 0, hr.getBottom(), false); g.setGradientFill(gr); g.fillRoundedRectangle(hr, 7); }
            g.setColour(lc.withAlpha(follow == -1 ? 0.6f : 0.25f)); g.drawRoundedRectangle(hr.reduced(0.5f), 7, 1.0f);
            const juce::String followT = follow == -2 ? U8("Cursor \xe2\x96\xbe") : follow < 0 ? U8("Live \xe2\x96\xbe") : (s8(follow < n ? plan.sections[(size_t) follow].name : std::string("?")) + U8(" \xe2\x96\xbe"));
            const float iw = textWidth(ui(12.0f), U8("Idea \xe2\x96\xbe")) + 18, fw = textWidth(ui(12.0f), followT) + 18;
            auto fr = juce::Rectangle<float>(hr.getRight() - 9 - fw, hr.getY() + 10, fw, 22), ir = juce::Rectangle<float>(fr.getX() - 4 - iw, hr.getY() + 10, iw, 22);
            g.setColour(lc); g.fillEllipse(hr.getX() + 11, hr.getY() + 10.5f, 6, 6);
            g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "Live", juce::Rectangle<float>(hr.getX() + 21, hr.getY() + 6, ir.getX() - hr.getX() - 25, 15), juce::Justification::centredLeft, true);
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f)); tDrawText(g, s8(ideaLabel(plan, plan.live)), juce::Rectangle<float>(hr.getX() + 11, hr.getY() + 23, ir.getX() - hr.getX() - 15, 13), juce::Justification::centredLeft, true);
            chip(g, ir, U8("Idea \xe2\x96\xbe"), ChipStyle::Off, isHover(ir), 6, 6.5f);
            chip(g, fr, followT, ChipStyle::Off, isHover(fr), 6, 6.5f);
            hit(ir, [this, ir] { liveIdeaMenu(ir); }, "The idea the LIVE column uses for what you play");
            hit(fr, [this, fr] { liveMenu(fr); }, "What your keyboard plays with: the LIVE column or a section; switch keys; while the DAW plays");
            hit(hr.withRight(ir.getX() - 2), [this] { proc.edit("Live follows LIVE", [] (Doc& d) { d.plan.liveFollow = -1; }); }, "Your keyboard plays with the LIVE column (the DAW stopped)");
            // your mod wheel, live
            const int wheel = proc.channel() != nullptr ? proc.channel()->liveCC1.load() : -1;
            if (wheel >= 0) { auto wr = juce::Rectangle<float>(hr.getX() + 10, hr.getBottom() - 4, (hr.getWidth() - 20) * wheel / 127.0f, 2); g.setColour(juce::Colour(0xffFF8C79)); g.fillRect(wr); }
            if (plan.liveWheel >= 1) { g.setColour(juce::Colour(0xffFFC94A)); g.setFont(ui(9.0f)); tDrawText(g, "wheel builds", juce::Rectangle<float>(ir.getX() - 70, hr.getY() + 23, 66, 13), juce::Justification::centredRight); }
        }
        for (int c = 0; c < cols && colStart + c < n; ++c) {
            const int si = colStart + c;
            const auto& sec = plan.sections[(size_t) si];
            auto hr = juce::Rectangle<float>(colX(c + 1), HeadY, cw, HeadH);
            const bool on = si == ed.selectedSection;
            const auto sc = sectionColour(si);
            if (on) { g.setColour(sc.withAlpha(0.05f)); g.fillRoundedRectangle(colX(c + 1), GridY - 2, cw, FootY - 6 - (GridY - 2), 6); }   // 1.70: the picked section's column, softly lit
            { juce::ColourGradient gr(sc.withAlpha(on ? 0.25f : 0.133f), 0, hr.getY(), sc.withAlpha(0.03f), 0, hr.getBottom(), false); g.setGradientFill(gr); g.fillRoundedRectangle(hr, 7); }
            g.setColour(sc.withAlpha(on ? 0.6f : 0.25f)); g.drawRoundedRectangle(hr.reduced(0.5f), 7, 1);
            {   // the section your keyboard plays with: the one you chose, or (by default) the one the cursor stands on
                const int lc = proc.liveChoice.load();
                const int cb = s.barAt(std::max(0.0, proc.cursorBeat));
                if (lc == si || (lc == -2 && cb >= sec.startBar && cb < sec.endBar)) { g.setColour(juce::Colour(0xffFF7A66)); g.fillEllipse(hr.getX() + 3, hr.getY() + 3, 5, 5); }
            }
            const int len = sec.endBar - sec.startBar;
            const juce::String lenT = juce::String(len) + (len == 1 ? " bar" : " bars") + U8(" \xe2\x96\xbe");
            const juce::String buildT = sec.build == 0 ? juce::String("Build") : sec.build == 1 ? U8("\xe2\x86\x97 Gentle") : U8("\xe2\x86\x97 Strong");
            const float bw2 = textWidth(ui(12.0f), buildT) + 18, lw2 = textWidth(ui(12.0f), lenT) + 18;
            auto br = juce::Rectangle<float>(hr.getRight() - 9 - bw2, hr.getY() + 10, bw2, 22), lr = juce::Rectangle<float>(br.getX() - 4 - lw2, hr.getY() + 10, lw2, 22);
            g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold));
            tDrawText(g, s8(sec.name), juce::Rectangle<float>(hr.getX() + 11, hr.getY() + 7, lr.getX() - hr.getX() - 15, 15), juce::Justification::centredLeft, true);
            const bool last = si + 1 == n && plan.ending != 0;
            g.setColour(last ? juce::Colour(0xffFFB38A) : juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f)); { typo::Quiet q2; tDrawText(g, last ? U8("ends: ") + juce::String(endingName((Ending) plan.ending)) : fitIdeaLabel(s8(ideaLabel(plan, sec)) + (plan.colour != Colour::Balanced ? U8(" \xc2\xb7 ") + juce::String(colourName(plan.colour)) : juce::String()), lr.getX() - hr.getX() - 15), juce::Rectangle<float>(hr.getX() + 11, hr.getY() + 24, lr.getX() - hr.getX() - 15, 11), juce::Justification::centredLeft, true); }   // a narrow section: the idea's name in full on hover
            hitE(hr, [this, si, hr] (const juce::MouseEvent& e) {   // 1.9: a section's head opens its idea in Ideas
                ed.selectedSection = si;
                if (e.mods.isPopupMenu()) { sectionMenu(si, hr); return; }
                ed.showTab(1);
            }, s8(sec.name) + U8(" \xc2\xb7 bars ") + juce::String(sec.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sec.endBar) + U8(" \xc2\xb7 ") + s8(ideaLabel(plan, sec)) + U8(". Click: choose this section's idea (Ideas). Right-click: rename, duplicate, join, delete, tempo, transition, ending"));
            {   // how long it lasts, and whether it builds
                chip(g, lr, lenT, ChipStyle::Off, isHover(lr), 6, 6.0f);
                chip(g, br, buildT, sec.build > 0 ? ChipStyle::Cyan : ChipStyle::Off, isHover(br), 6, 6.0f);
                hit(lr, [this, si, lr] { lengthMenu(si, lr); }, "How many bars this section lasts (the sections after it move)");
                hit(br, [this, si, br] { buildMenu(si, br); }, "Build: the section grows from its start to its end (fewer players and softer at first, everyone and louder at the end)");
            }
            if (proc.hostPlaying() || proc.previewing()) {
                const int bar = s.barAt(std::max(0.0, proc.playheadBeat()));
                if (bar >= sec.startBar && bar < sec.endBar) { g.setColour(text.withAlpha(0.7f)); g.drawRoundedRectangle(hr.expanded(2), 8, 1.2f); }
            }
        }
        // the TRANSITION slot between two sections side by side: click it to choose
        for (int c = 1; c < cols && colStart + c < n; ++c) {
            const int si = colStart + c;
            const auto& sec = plan.sections[(size_t) si];
            const float gx = colX(c + 1) - 4;
            auto r = juce::Rectangle<float>(gx - 7, HeadY + HeadH / 2 - 7, 14, 14);
            juce::Path dm; dm.addQuadrilateral(r.getCentreX(), r.getY(), r.getRight(), r.getCentreY(), r.getCentreX(), r.getBottom(), r.getX(), r.getCentreY());
            g.setColour(juce::Colour(0xff160E09)); g.fillPath(dm);
            g.setColour(sec.transIn ? midi : (isHover(r) ? juce::Colour(0xffF3EADF) : juce::Colour(0xffFAD9BB).withAlpha(0.25f))); if (sec.transIn) g.fillPath(dm); else g.strokePath(dm, juce::PathStrokeType(1.0f));
            hit(r, [this, si, r] { transitionMenu(si, r); }, sec.transIn ? "Into " + s8(sec.name) + ": " + juce::String(transitionName((Transition) sec.transIn)) + " (" + juce::String(transitionSays((Transition) sec.transIn)) + "). Click to change." : "Transition into " + s8(sec.name) + U8(": a riser, a swell, a run, a drum fill, silence then hit, a modulation\xe2\x80\xa6"));
        }
        if (n > cols) {
            auto lft = juce::Rectangle<float>(NameX + 70, 85, 26, 28), rgt = juce::Rectangle<float>(NameX + 100, 85, 26, 28);
            chip(g, lft, U8("\xe2\x80\xb9"), ChipStyle::Off, isHover(lft), 6, 8); chip(g, rgt, U8("\xe2\x80\xba"), ChipStyle::Off, isHover(rgt), 6, 8);
            hit(lft, [this] { colStart = std::max(0, colStart - 1); }); hit(rgt, [this] { colStart++; });
        }
        if (rowPage > 0) paintMoreRows(g, cols, cw, n);
        const Plan lpMain = rowPage > 0 ? Plan {} : livePlan(plan, s);
        const auto rowsMain = mainRows();
        auto grp = [] (int q) { if (q >= kPercItem) return 5; if (q == Pn1 || q == Pn2 || q == Hp || q == Fr1) return 0; if (q >= V1 && q <= Cb) return 1; if (q == Fr2) return 4; if (part(q).family == Family::Brass) return 2; if (part(q).family == Family::Woodwind) return 3; return 5; };
        rowTops.clear();
        if (rowPage == 0) { float yy = GridY; for (int r = 0; r < (int) rowsMain.size(); ++r) { if (r > 0 && grp(rowsMain[(size_t) r]) != grp(rowsMain[(size_t) r - 1])) yy += 5; rowTops.push_back(yy); yy += RowH; } }
        if (rowPage == 0) for (int r = 0; r < (int) rowsMain.size(); ++r) {   // 1.48: in score order: the bass winds below the bassoons, the timpani with the percussion
            const int item = rowsMain[(size_t) r];
            if (item >= kPercItem) { paintPercRow(g, item - kPercItem, r, cols, cw, n, lpMain); continue; }
            const int p = item;
            const float y = rowTop(r);
            {   // 1.69.5: a line between the groups (keys and harp, strings, brass, woodwinds, choir, percussion)
                if (r > 0 && grp(p) != grp(rowsMain[(size_t) r - 1])) { g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.06f)); g.fillRect(NameX, y - 3, X0 + XW + 3 - NameX, 1.0f); }
            }
            g.setColour(partColour(p)); g.fillEllipse(NameX + 2, y + RowH / 2 - 2.5f, 5, 5);
            g.setColour(plan.partOn[(size_t) p] ? juce::Colour(0xffD9CDBF) : dim); g.setFont(ui(10.5f)); tDrawText(g, part(p).name, juce::Rectangle<float>(NameX + 12, y, 110, RowH), juce::Justification::centredLeft, true);
            if (!plan.partOn[(size_t) p]) {   // 1.4.10: say why, and a click turns it on
                const auto offR = juce::Rectangle<float>(NameX + 96, y + 1, 30, RowH - 2);
                g.setColour(isHover(offR) ? midi : dim); g.setFont(mono(8.5f)); tDrawText(g, "OFF", offR, juce::Justification::centred);
                hit(offR, [this, p] { proc.edit("Part on", [p] (Doc& d) { setPartOn(d.plan, d.song, p, true); });
                                      ed.toast(juce::String(part(p).name) + U8(" is on again. Cmd+Z to undo."), 5); },
                    juce::String(part(p).name) + U8(" is switched off by the ensemble picked in Orchestra: it never plays. Click to switch it on."));
            }
            {   // the LIVE column's cell
                const CellInfo& ci = liveCells[(size_t) p];
                const Cell& user = plan.live.cells[(size_t) p];
                auto r = juce::Rectangle<float>(colX(0) + 2, y + 0.5f, cw - 4, RowH - 1);
                juce::String right;
                if (ci.role != Role::Rest && ci.figure != Figure::Line && ci.figure != Figure::Sustain) right << juce::String(figureName(ci.figure)).toLowerCase();
                const bool userSet = user.role != Role::Auto || user.figure != Figure::Auto || user.art != Art::Auto || user.octave != 0 || user.level >= 0;
                cellTag(g, r, roleName(ci.role), roleColour(ci.role), sel.part == p && sel.section == -2, right, part(p).name, ci.role != Role::Rest ? markRoom(userSet, 0) : 0.0f);
                if (userSet) cellMarks(g, r, true, midi, 0);
                if (sel.part == p && sel.section == -2) { g.setColour(text); g.drawRoundedRectangle(r.expanded(1.5f), 4, 1.6f); }
                hit(r, [this, p] { sel = {p, -2}; ed.selectedPart = p; }, "How " + juce::String(part(p).name) + " answers your keyboard live");
            }
            for (int c = 0; c < cols && colStart + c < n; ++c) {
                const int si = colStart + c;
                if ((size_t) si >= A.cells.size()) continue;
                const CellInfo& ci = A.cells[(size_t) si][(size_t) p];
                const Cell& user = plan.sections[(size_t) si].cells[(size_t) p];
                auto r = juce::Rectangle<float>(colX(c + 1) + 2, y + 0.5f, cw - 4, RowH - 1);
                juce::String right;
                if (ci.role != Role::Rest) {
                    if (ci.figure != Figure::Line && ci.figure != Figure::Sustain) right << juce::String(figureName(ci.figure)).toLowerCase();
                    const Art a = mainArt(si, p);
                    if (a != Art::Auto) right << (right.isEmpty() ? "" : U8(" \xc2\xb7 ")) << artShort(a);
                    if (ci.octave != 0) right << " " << (ci.octave > 0 ? "8va" : "8vb");
                }
                // 1.2: this instrument plays the section's flourish (in its gaps, or instead of resting)
                const auto fparts = flourishPartsFor(plan, si, &A.cells[(size_t) si]);
                const bool fl = std::find(fparts.begin(), fparts.end(), p) != fparts.end();
                juce::String fxNames;   // 1.69.1: effects you recorded here that this instrument plays
                for (auto& [fi, ps] : effectsIn(d, si)) if (std::find(ps.begin(), ps.end(), p) != ps.end()) { const auto nm = juce::String(effectNames()[(size_t) std::clamp(d.song.fx[(size_t) fi].kind, 0, 11)]).toLowerCase(); if (!fxNames.contains(nm)) fxNames << (fxNames.isEmpty() ? "" : ", ") << nm; }
                const juce::Colour flC {0xff4FB8C8};
                const bool userSet = user.role != Role::Auto || user.figure != Figure::Auto || user.art != Art::Auto || user.octave != 0 || user.level >= 0;
                int pinned = 0; for (auto& be : plan.edits) pinned += be.part == p && be.bar >= plan.sections[(size_t) si].startBar && be.bar < plan.sections[(size_t) si].endBar;
                const bool dotOn = userSet || ci.fromColour;
                const float room = markRoom(dotOn, pinned);
                if (fxNames.isNotEmpty() && ci.role == Role::Rest && !fl) cellTag(g, r, "Effects", flC, sel.part == p && sel.section == si, fxNames, {}, room);
                else if (fl && ci.role == Role::Rest) cellTag(g, r, "Flourish", flC, sel.part == p && sel.section == si, juce::String(builtInFlourishes()[(size_t) std::max(0, plan.sections[(size_t) si].flourish)].name).toLowerCase(), {}, room);
                else {
                    if (fl) right << (right.isEmpty() ? "" : U8(" \xc2\xb7 ")) << "+ flourish";
                    if (fxNames.isNotEmpty()) right << (right.isEmpty() ? "" : U8(" \xc2\xb7 ")) << "+ effects";
                    cellTag(g, r, roleName(ci.role), roleColour(ci.role), sel.part == p && sel.section == si, right, si == ed.selectedSection ? juce::String(part(p).name) : juce::String(), room);
                }
                cellMarks(g, r, dotOn, userSet ? midi : juce::Colour(0xffFFD45E), pinned);   // 1.70.1: your change (coral) or the colour's (yellow), and the bars you edited, after the words
                if (sel.part == p && sel.section == si) { g.setColour(text); g.drawRoundedRectangle(r.expanded(1.5f), 4, 1.6f); }
                hitE(r, [this, p, si] (const juce::MouseEvent& e) {
                    sel = {p, si}; ed.selectedSection = si; ed.selectedPart = p; cardScroll = 0;
                    if (e.getNumberOfClicks() > 1) {   // 1.69.3: where this instrument plays an effect you recorded, close up on that bar
                        const auto& dd = proc.doc(); int bar = dd.plan.sections[(size_t) si].startBar;
                        for (auto& [fi, ps] : effectsIn(dd, si)) if (std::find(ps.begin(), ps.end(), p) != ps.end()) { bar = dd.song.barAt(dd.song.fx[(size_t) fi].beat + 1e-6); break; }
                        sel = {-1, -1}; ed.showCloseUp(p, bar);
                    }
                }, s8(ci.layer.empty() ? std::string() : "From the idea: " + ci.layer) + juce::String(" (double-click: open its first bar close up)"));
            }
        }
        // how full each section is
        const float fy = FootY;
        {   // CHECK: what an orchestrator would mention, with a fix where there is one
            const auto& W = proc.warnings();
            const int nc = (int) findClashes(proc.doc().plan, true).size();   // 1.2: the orchestrator's check
            auto cr = juce::Rectangle<float>(NameX, 118, 126, 28);
            const juce::String ct = nc > 0 ? U8("\xe2\x9a\xa0 ") + juce::String(nc) + (nc == 1 ? " clash" : " clashes") : W.empty() ? juce::String("All good") : juce::String((int) W.size()) + ((int) W.size() == 1 ? " thing to check" : " things to check");
            if (W.empty() && nc == 0) chip(g, cr, ct, ChipStyle::Off, isHover(cr), 6, 7.0f);
            else {   // 1.70: amber, as the mockup
                const auto am = juce::Colour(0xffE8B66B);
                g.setColour(juce::Colours::white.withAlpha(isHover(cr) ? 0.07f : 0.03f)); g.fillRoundedRectangle(cr, 6);
                g.setColour(am.withAlpha(isHover(cr) ? 0.8f : 0.5f)); g.drawRoundedRectangle(cr.reduced(0.5f), 6, 1);
                g.setColour(am); g.setFont(ui(12.0f)); tDrawFittedText(g, ct, cr.reduced(6, 0).toNearestInt(), juce::Justification::centred, 1, 0.85f);
            }
            hit(cr, [this, cr] { checkMenu(cr); }, "A second pair of ears: the tune covered, notes too high or low, muddy low chords, too many players for a quiet idea");
        }
        {   // 1.4.7: which rows: the orchestra, or the percussion beyond it and the bass winds (two pages)
            const auto order = moreOrder();
            const int pages = 1 + ((int) order.size() + kParts - 1) / kParts;
            float xx = NameX;
            if (pages > 2) {   // 1.70: Orchestra, and More with its pages in a menu (as the mockup)
                auto o = juce::Rectangle<float>(NameX, fy - 7, 72, 22), m = juce::Rectangle<float>(NameX + 76, fy - 7, 54.8f, 22);
                chip(g, o, "Orchestra", rowPage == 0 ? ChipStyle::On : ChipStyle::Off, isHover(o), 6, 6.0f);
                hit(o, [this] { rowPage = 0; sel = {-1, -1}; }, "The orchestra's 27 instruments, in the order of Backstage");
                const juce::String mt = rowPage > 0 ? "More " + juce::String(rowPage) + U8(" \xe2\x96\xbe") : U8("More \xe2\x96\xbe");
                if (rowPage > 0) m.setWidth(textWidth(ui(12.0f, Weight::Semibold), mt) + 18);
                chip(g, m, mt, rowPage > 0 ? ChipStyle::On : ChipStyle::Off, isHover(m), 6, 6.0f);
                hit(m, [this, m, pages] {
                    juce::PopupMenu pm; for (int pg = 1; pg < pages; ++pg) pm.addItem(pg, "More " + juce::String(pg), true, rowPage == pg);
                    menu(pm, m, [this] (int r) { if (r > 0) { rowPage = r; sel = {-1, -1}; repaint(); } });
                }, "The percussion beyond the orchestra's own");
            }
            else for (int pg = 0; pg < pages; ++pg) {
                const juce::String t = pg == 0 ? juce::String("Orchestra") : pages == 2 ? juce::String("More") : "More " + juce::String(pg);
                auto r = juce::Rectangle<float>(xx, fy - 7, pg == 0 ? 72.0f : textWidth(ui(12.0f), t) + 22, 22); xx += r.getWidth() + 4;
                chip(g, r, t, rowPage == pg ? ChipStyle::On : ChipStyle::Off, isHover(r), 6, 6.0f);
                hit(r, [this, pg] { rowPage = pg; sel = {-1, -1}; }, pg == 0 ? juce::String("The orchestra's 27 instruments, in the order of Backstage") : juce::String("The percussion beyond the orchestra's own"));
            }
        }
        for (int c = 0; c < cols && colStart + c < n; ++c) {
            const int si = colStart + c; if ((size_t) si >= A.cells.size()) continue;
            int playing = 0, of = 0;
            if (rowPage == 0) for (int p = 0; p < kParts; ++p) { if (partDuplicate(p)) continue; ++of; playing += A.cells[(size_t) si][(size_t) p].role != Role::Rest ? 1 : 0; }
            else { const auto order = moreOrder(); of = (int) order.size(); for (int k : order) playing += percNotesIn(k, si) > 0; }
            const float x = colX(c + 1);
            g.setColour(juce::Colours::white.withAlpha(0.07f)); g.fillRoundedRectangle(x, fy, cw - 80, 3, 1.5f);
            g.setColour(sectionColour(si)); g.fillRoundedRectangle(x, fy, (cw - 80) * playing / (float) std::max(1, of), 3, 1.5f);
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f)); tDrawText(g, juce::String(playing) + " of " + juce::String(of) + " play", juce::Rectangle<float>(x + cw - 80, fy - 5, 80, 13), juce::Justification::centredRight);
        }
        if (rowPage == 0) {   // 1.70: the LIVE column's count too
            int playing = 0; for (int p = 0; p < kParts; ++p) playing += liveCells[(size_t) p].role != Role::Rest ? 1 : 0;
            const float x = colX(0);
            g.setColour(juce::Colours::white.withAlpha(0.07f)); g.fillRoundedRectangle(x, fy, cw - 80, 3, 1.5f);
            g.setColour(juce::Colour(0xffEDE2D8)); g.fillRoundedRectangle(x, fy, (cw - 80) * playing / (float) kParts, 3, 1.5f);
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f)); tDrawText(g, juce::String(playing) + " of " + juce::String([] { int k = 0; for (int q = 0; q < kParts; ++q) k += partDuplicate(q) ? 0 : 1; return k; }()) + " play", juce::Rectangle<float>(x + cw - 80, fy - 5, 80, 13), juce::Justification::centredRight);
        }
        if (sel.part >= 100 && ((sel.section >= 0 && sel.section < n) || sel.section == -2)) paintPercCard(g, cols, cw);
        else if (sel.part >= 0 && sel.part < kParts && ((sel.section >= 0 && sel.section < n) || sel.section == -2)) paintCard(g, cols, cw);
        else { secCardTopFor = -1; cardTopFor = -1; }   // 1.69.8: no card open: the next one is placed afresh
    }

    // 1.70: the player's card, as the approved mockup: one card in the middle of the hall, two columns. Left: its job,
    // who plays it, octave, level, double, variation. Right: the figure and the articulation, in groups, A to Z, Auto
    // first. Every option of the card before is here (the rarer ones in menus: More, How fast, the second voice...)
    bool cardMore = false;
    juce::Rectangle<float> wheelBar; int wheelP = -1, wheelSi = -3, wheelDrag = 0, wheelLoT = 0, wheelHiT = 100, wheelGrabLo = 0, wheelGrabHi = 100; float wheelGrabX = 0;   // 1.17
    static juce::Colour familyLight(int p) {
        switch (part(p).family) {
            case Family::Strings: return juce::Colour(0xffF0A08A);
            case Family::Woodwind: return juce::Colour(0xff9FD6F0);
            case Family::Brass: return juce::Colour(0xffE8B66B);
            case Family::Keys: return juce::Colour(0xffC9B8F0);
            default: return juce::Colour(0xff8FA6D8);
        }
    }
    static const char* familyWord(int p) {
        switch (part(p).family) { case Family::Strings: return "STRINGS"; case Family::Woodwind: return "WOODWINDS"; case Family::Brass: return "BRASS"; case Family::Keys: return "KEYS & HARP"; default: return "PERCUSSION"; }
    }
    void paintStageCard(juce::Graphics& g) {
        const auto& d = proc.doc();
        const int p = sel.part, si = sel.section;
        const bool isLive = si == -2;
        cardHits = hits.size();
        const auto& sec = isLive ? d.plan.live : d.plan.sections[(size_t) si];
        const CellInfo ci = isLive ? resolveCell(livePlan(effectivePlan(d), d.song), d.song, 0, p, d.plan.colour) : proc.arrangement().cells[(size_t) si][(size_t) p];
        const Cell& u = sec.cells[(size_t) p];
        const bool drumSlot = isDrum(p);
        const bool versionsHere = !isLive && !drumSlot && !isPiano(p);
        const juce::Colour cream {0xffE9DFD2}, ink {0xff1A0F0A}, grey {0xff8C7E72}, chipText {0xffD9CDBF};
        // the hall dims behind the card (the player list and the family buttons stay as they are)
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRect(226.0f, 0.0f, (float) getWidth() - 226, (float) getHeight()); g.fillRect(0.0f, 48.0f + 33.0f * 11, 226.0f, (float) getHeight());
        card = {232, 16, 840, 574};
        if (typo::on) typo::frame(this);   // the card covers the grid: its texts are checked against each other
        const auto C = card;
        juce::DropShadow(juce::Colours::black.withAlpha(0.6f), 60, {0, 24}).drawForRectangle(g, C.toNearestInt());
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1A110B), 0, C.getY(), juce::Colour(0xff120B07), 0, C.getBottom(), false)); g.fillRoundedRectangle(C, 12);
        ellipseLight(g, C, 12, C.getX() + 0.3f * 844 - 2, C.getY() + 1, 0.7f * 844, 120, familyLight(p).withAlpha(0.28f));   // the family's light on its top
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.12f)); g.drawRoundedRectangle(C.reduced(0.5f), 12, 1.0f);
        auto chipAt = [&] (juce::Rectangle<float> r, const juce::String& t, bool on, std::function<void(juce::Rectangle<float>)> f, const juce::String& tip = {}) {
            const bool hv = isHover(r); if (typo::on) typo::box(g, r, t);
            if (on) { g.setColour(cream); g.fillRoundedRectangle(r, 5); }
            else { g.setColour(juce::Colours::white.withAlpha(hv ? 0.06f : 0.024f)); g.fillRoundedRectangle(r, 5); g.setColour(juce::Colour(0xffFAD9BB).withAlpha(hv ? 0.3f : 0.13f)); g.drawRoundedRectangle(r.reduced(0.5f), 5, 1.0f); }
            g.setColour(on ? ink : chipText); g.setFont(ui(12.0f, on ? Weight::Semibold : Weight::Regular));
            tDrawText(g, t, r.reduced(3, 0), juce::Justification::centred, true);
            hit(r, [f, r] { f(r); }, tip);
        };
        auto titleAt = [&] (float x, float y, const juce::String& t, float w = 320) { g.setColour(cream); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, t, juce::Rectangle<float>(x, y, w, 15), juce::Justification::centredLeft); };
        auto noteAt = [&] (float x, float y, float w, const juce::String& t) { g.setColour(grey); g.setFont(ui(10.5f)); tDrawText(g, t, juce::Rectangle<float>(x, y, w, 13), juce::Justification::centredLeft, true); };
        // a grid: n columns over a width, rows 26 apart (a chip is 22 high). 1.70: a name too long for one cell takes two
        // (or more): never squeezed, never cut
        auto spans = [] (float w, int cols, const juce::StringArray& ts) {
            const float cw = (w - 4 * (cols - 1)) / cols;
            std::vector<std::pair<int, int>> at;   // (row, first column) of each, and the rows in all in .back() is not kept: see rowsOf
            std::vector<std::vector<bool>> used;   // the cells taken, row by row: a short name fills a hole a long one left
            for (auto& t : ts) {
                const float need = textWidth(ui(12.0f, Weight::Semibold), t) + 10;
                int sp = 1; while (sp < cols && sp * cw + (sp - 1) * 4 < need) ++sp;
                bool placed = false;
                for (size_t r = 0; !placed; ++r) {
                    if (r == used.size()) used.push_back(std::vector<bool>((size_t) cols, false));
                    for (int c = 0; c + sp <= cols && !placed; ++c) {
                        bool free = true; for (int k = 0; k < sp; ++k) free = free && !used[r][(size_t) (c + k)];
                        if (!free) continue;
                        for (int k = 0; k < sp; ++k) used[r][(size_t) (c + k)] = true;
                        at.push_back({(int) r, c | (sp << 8)}); placed = true;
                    }
                }
            }
            return at;
        };
        auto rowsOf = [&] (float w, int cols, const juce::StringArray& ts) { int n = 0; for (auto& x : spans(w, cols, ts)) n = std::max(n, x.first + 1); return n; };
        float gridPitch = 26, gridChip = 22;   // 1.70: a very long right column (strings: many articulations) packs a little closer
        auto grid = [&] (float x, float& y, float w, int cols, const std::vector<std::tuple<juce::String, bool, std::function<void(juce::Rectangle<float>)>, juce::String>>& items) {
            const float cw = (w - 4 * (cols - 1)) / cols;
            juce::StringArray ts; for (auto& it : items) ts.add(std::get<0>(it));
            const auto at = spans(w, cols, ts);
            for (size_t i = 0; i < items.size(); ++i) {
                const auto& [t, on, f, tip] = items[i];
                const int c = at[i].second & 0xff, sp = at[i].second >> 8;
                chipAt({x + (cw + 4) * (float) c, y + gridPitch * (float) at[i].first, cw * sp + 4 * (sp - 1), gridChip}, t, on, f, tip);
            }
            int nRows = 0; for (auto& x : at) nRows = std::max(nRows, x.first + 1);
            y += gridPitch * (float) nRows - 4;
        };
        using Items = std::vector<std::tuple<juce::String, bool, std::function<void(juce::Rectangle<float>)>, juce::String>>;
        // ---- the head
        {
            const int oi = outputOfPart(d, p);
            const bool in = d.plan.partOn[(size_t) p] && ci.role != Role::Rest;
            g.setColour(familyLight(p)); g.setFont(zetta(7, false, 0.3f));
            const juce::String kick = juce::String(familyWord(p)) + U8(" \xc2\xb7 ") + (isLive ? juce::String("LIVE") : s8(sec.name).toUpperCase()) + (isLive ? juce::String() : U8(" \xc2\xb7 BARS ") + juce::String(sec.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sec.endBar));
            tDrawText(g, kick, juce::Rectangle<float>(C.getX() + 18, C.getY() + 15, 400, 13), juce::Justification::centredLeft, true);
            g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(20.0f, Weight::Semibold)); tDrawText(g, part(p).name, juce::Rectangle<float>(C.getX() + 18, C.getY() + 30, 340, 24), juce::Justification::centredLeft, true);
            const ArtMap* mp = oi >= 0 ? proc.map(outputAt(d, oi).mapId) : nullptr;
            juce::String sub = in ? juce::String("It plays here") : juce::String("It rests here");
            if (mp) sub << U8(" \xc2\xb7 ") << s8(mp->library);
            if (oi >= 0) sub << U8(" \xc2\xb7 ") << s8(outputAt(d, oi).track);
            if (proc.secondPlaying(p) && sharedWithLead(d.plan, sec, p)) sub << U8(" \xc2\xb7 + ") << part(p).name << U8(" 2 plays the tune here");   // 1.71.3
            noteAt(C.getX() + 18, C.getY() + 56, 340, sub);
            const juce::String why = isLive ? juce::String("When you hold a chord, this instrument plays it this way. Batuta picks the articulation from how fast it moves, and your mod wheel shapes it.")
                                            : s8(whyCell(d, proc.arrangement(), si, p)) + " " + articulationLine(si, p);
            hits.push_back({juce::Rectangle<float>(C.getX() + 18, C.getY() + 30, 340, 40), [] (const juce::MouseEvent&) {}, U8("Why: ") + why + "  " + outputLine(p), false});
            // the buttons on the right: plays or rests, Mix, Backstage, Reset, Close-up, close
            const float by = C.getY() + 19;
            float bx = C.getRight() - 14 - 28;
            auto headBtn = [&] (const juce::String& t, float w, bool on, std::function<void()> f, const juce::String& tip) {
                auto r = juce::Rectangle<float>(bx - w, by, w, 28); bx -= w + 6;
                const bool hv = isHover(r);
                g.setColour(on ? cream : juce::Colour(0xff140C08).withAlpha(hv ? 0.9f : 0.7f)); g.fillRoundedRectangle(r, 6);
                if (!on) { g.setColour(juce::Colour(0xffFAD9BB).withAlpha(hv ? 0.35f : 0.18f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1.0f); }
                g.setColour(on ? ink : cream); g.setFont(ui(12.0f, on ? Weight::Semibold : Weight::Regular)); tDrawText(g, t, r, juce::Justification::centred);
                hit(r, f, tip);
            };
            {   // close
                auto r = juce::Rectangle<float>(C.getRight() - 14 - 28, by, 28, 28);
                g.setColour(juce::Colour(0xff140C08).withAlpha(isHover(r) ? 0.9f : 0.7f)); g.fillRoundedRectangle(r, 6);
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.18f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1.0f);
                g.setColour(cream); g.setFont(ui(12.0f)); tDrawText(g, U8("\xe2\x9c\x95"), r, juce::Justification::centred);
                hit(r, [this] { sel = {-1, -1}; ed.closePlayerCard(); }, "Close (Esc)");
                bx = r.getX() - 6;
            }
            const int target = isLive ? juce::jlimit(0, std::max(0, (int) d.plan.sections.size() - 1), ed.selectedSection) : si;
            headBtn(U8("Close-up \xe2\x80\xba"), 86.2f, false, [this, p, target] { sel = {-1, -1}; ed.closePlayerCard(); ed.showCloseUp(p, closeUpBar(target)); }, "Open this instrument's bars close up: notes, articulations, mod wheel");
            headBtn("Reset", 56, false, [this, p, si] { setCell(si, p, [] (Cell& c) { c = Cell(); }); }, "Back to what the idea does");
            headBtn("Backstage", 82, false, [this] { sel = {-1, -1}; ed.closePlayerCard(); ed.showTab(5); }, "Its output: library, articulation map, the instrument that plays it");
            headBtn("Mix", 46, false, [this] { sel = {-1, -1}; ed.closePlayerCard(); ed.showTab(6); }, "Console: its level in this idea");
            {   // 1.70.6: what the card changes: the section (the song, what plays back) or LIVE (only what your keys play)
                const int secT = isLive ? juce::jlimit(0, std::max(0, (int) d.plan.sections.size() - 1), ed.selectedSection) : si;
                if (!d.plan.sections.empty()) {
                    const juce::String sn = U8("Section ") + s8(d.plan.sections[(size_t) secT].name);
                    const float w1 = std::min(170.0f, textWidth(ui(12.0f, Weight::Semibold), sn) + 24), w2 = 56;
                    auto r2 = juce::Rectangle<float>(C.getRight() - 14 - w2, C.getY() + 54, w2, 26), r1 = juce::Rectangle<float>(r2.getX() - 4 - w1, r2.getY(), w1, 26);
                    chip(g, r1, sn, !isLive ? ChipStyle::On : ChipStyle::Off, isHover(r1), 7, 7);
                    chip(g, r2, "LIVE", isLive ? ChipStyle::On : ChipStyle::Off, isHover(r2), 7, 7);
                    hit(r1, [this, secT] { sel.section = secT; ed.selectedSection = secT; repaint(); }, "Change this section of the song: what you hear when it plays back");
                    hit(r2, [this] { sel.section = -2; repaint(); }, "Change only what your keys play live (LIVE, while you try ideas): the song keeps its own");
                }
            }
            headBtn(in ? U8("\xe2\x97\x8f Playing") : U8("\xe2\x97\x8b Resting"), 88, false, [this, p, si, in] {
                if (in) { setCell(si, p, [] (Cell& c) { c.role = Role::Rest; }); return; }
                proc.edit(juce::String(part(p).name) + " plays", [p, si] (Doc& dd) {
                    if (!dd.plan.partOn[(size_t) p]) setPartOn(dd.plan, dd.song, p, true);
                    Cell& c = si == -2 ? dd.plan.live.cells[(size_t) p] : dd.plan.sections[(size_t) std::max(0, si)].cells[(size_t) p];
                    if (c.role == Role::Rest) c.role = Role::Auto;
                    const Plan pl = si == -2 ? livePlan(dd.plan, dd.song) : dd.plan;
                    if (resolveCell(pl, dd.song, si == -2 ? 0 : si, p, dd.plan.colour).role == Role::Rest) { CellInfo j; joinedJob(j, p); c.role = j.role; c.figure = j.figure; }
                    if (si == -2) dd.plan.liveFollow = -1;
                });
            }, in ? juce::String("It plays here: click to rest it (here only)") : juce::String("It rests here: click and it plays (a job that fits it)"));
        }
        // the right column's height, first: the mod wheel range goes under it if there is room, else beside the variation.
        // 1.70: the articulations measured as they are drawn (a long name takes two cells), three across or, when that is
        // too tall, four
        const float aRG = C.getX() + 475, aRW = C.getRight() - 19 - aRG;
        auto isLongA = [] (Art a) { return a == Art::Legato || a == Art::Sustain || a == Art::Portato || a == Art::Flautando || a == Art::Harmonics || a == Art::SulPont || a == Art::SulTasto || a == Art::Sordino; };
        auto isShortA = [] (Art a) { return a == Art::Staccato || a == Art::Staccatissimo || a == Art::Spiccato || a == Art::Marcato || a == Art::Pizzicato || a == Art::Sfz || a == Art::Fp || a == Art::ColLegno || a == Art::Bartok || a == Art::Hit || a == Art::Flam || a == Art::Choke; };
        auto artName = [this, p] (Art a) { juce::String n = juce::String::fromUTF8(artNameFor(p, a)); if (n.contains(" (")) n = n.replace(" (", ", ").replace(")", ""); return n + (proc.artInLibrary(p, a) ? juce::String::fromUTF8(" \xe2\x9c\x93") : juce::String()); };
        std::vector<Art> gE, gL, gS;
        for (int a = 0; a < (int) Art::Count; ++a) if (artFitsPart(p, (Art) a)) (isLongA((Art) a) ? gL : isShortA((Art) a) ? gS : gE).push_back((Art) a);
        for (auto* gr : {&gE, &gL, &gS}) std::sort(gr->begin(), gr->end(), [&] (Art a, Art b) { return juce::String::fromUTF8(artNameFor(p, a)).compareIgnoreCase(juce::String::fromUTF8(artNameFor(p, b))) < 0; });
        auto shortFig = [] (Figure f) { juce::String n = figureName(f); if (n.startsWith("Arpeggio ")) { n = n.substring(9); n = n.substring(0, 1).toUpperCase() + n.substring(1); } return n; };
        auto drumFig = [] (Figure f) { return f == Figure::Tremolo ? juce::String("Roll") : f == Figure::Swell ? juce::String("Crescendo roll") : juce::String(figureName(f)); };
        const std::vector<std::vector<Figure>> figGroups = drumSlot ? std::vector<std::vector<Figure>> {{Figure::Pulse, Figure::Ostinato, Figure::Hits, Figure::March, Figure::Waltz, Figure::Tremolo, Figure::Swell}}
            : std::vector<std::vector<Figure>> {{Figure::ArpUp, Figure::ArpDown, Figure::ArpUpDown, Figure::ArpDownUp, Figure::ArpThirds, Figure::ArpFourths, Figure::ArpPedal, Figure::ArpInOut, Figure::ArpRandom},
                                                {Figure::Sustain, Figure::Swell, Figure::Tremolo}, {Figure::Line, Figure::Runs, Figure::ScaleWave, Figure::Turns, Figure::Cascade, Figure::Sighs},
                                                {Figure::Pulse, Figure::Ostinato, Figure::Broken, Figure::Hits, Figure::March, Figure::Waltz, Figure::PizzWalk}};
        auto groupRows = [&] (float pitch, int cols, const juce::StringArray& ns) { return pitch * rowsOf(aRW, cols, ns) - 4 + 9; };
        auto artsH = [&] (float pitch, int cols) {
            if (gE.empty() && gL.empty() && gS.empty()) return 0.0f;
            float h = 5 + pitch + 1;
            for (auto* gr : {&gE, &gL, &gS}) if (!gr->empty()) { juce::StringArray ns; for (auto a : *gr) ns.add(artName(a)); h += groupRows(pitch, cols, ns); }
            return h;
        };
        // 1.82.8: how fast, as a row of its own under the figures (it was a small "Speed" menu you could miss)
        const Figure figEarly = u.figure != Figure::Auto ? u.figure : ci.figure;
        const bool movingEarly = figEarly != Figure::Sustain && figEarly != Figure::Line && figEarly != Figure::Swell && figEarly != Figure::Runs && (ci.role != Role::Rest || u.figure != Figure::Auto);   // your figure: its speed, whatever plays now
        static const Rate speedRates[] = {Rate::Half, Rate::Quarter, Rate::Eighth, Rate::EighthTriplet, Rate::Sixteenth, Rate::SixteenthTriplet, Rate::ThirtySecond};
        juce::StringArray speedNames {"Auto"}; for (auto r2 : speedRates) speedNames.add(rateName(r2));
        auto figsH = [&] (float pitch, int cols) {
            float h = pitch + 1;
            if (movingEarly) h += groupRows(pitch, cols, speedNames);
            for (auto& fg : figGroups) { juce::StringArray ns; for (auto f : fg) ns.add(drumSlot ? drumFig(f) : shortFig(f)); h += groupRows(pitch, cols, ns); }
            return h;
        };
        const float rightTop = C.getY() + 87, rightEnd = C.getBottom() - 16;
        // 1.70: the first way it all fits: three across, then four (articulations, then figures), then a little closer, then five
        struct Pack { float pitch, chip; int figCols, artCols; };
        static const Pack packs[] = {{26, 22, 3, 3}, {26, 22, 3, 4}, {26, 22, 4, 4}, {24, 20, 4, 4}, {24, 20, 5, 4}, {24, 20, 5, 5}, {22, 19, 5, 5}};
        Pack pk = packs[std::size(packs) - 1];
        for (const auto& c : packs) if (rightTop + figsH(c.pitch, c.figCols) + artsH(c.pitch, c.artCols) + (drumSlot ? 0.0f : 54.0f) <= rightEnd) { pk = c; break; }
        if (rightTop + figsH(pk.pitch, pk.figCols) + artsH(pk.pitch, pk.artCols) + 54 > rightEnd)   // with the mod wheel beside the variation: the first that fits without it
            for (const auto& c : packs) if (rightTop + figsH(c.pitch, c.figCols) + artsH(c.pitch, c.artCols) <= rightEnd) { pk = c; break; }
        const int artCols = pk.artCols;
        const bool wheelLeft = !drumSlot && rightTop + figsH(pk.pitch, pk.figCols) + artsH(pk.pitch, pk.artCols) + 54 > rightEnd;
        float varY = 0;
        // ---- the left column
        const float L = C.getX() + 18, LW = 320;
        float y = C.getY() + 87;
        // 1.70: measured first, so it always fits the card: when it is too tall the two notes go (their words are in the
        // buttons' tips), then the gaps get smaller
        bool notes = true; float gap = 16;
        if (!drumSlot) {
            const int offer = versionsHere ? doublers(d, si, p) : 0;
            juce::StringArray job {"Auto"};
            for (Role r : {Role::Bass, Role::Colour, Role::Counter, Role::Harmony, Role::Melody, Role::Pad, Role::Rest, Role::Rhythm}) job.add(sentence(roleName(r)));
            job.add(U8("Countermelody \xe2\x96\xbe"));
            juce::StringArray who {"Auto", "Ensemble", U8("Small section \xe2\x9c\x93"), U8("First chair \xe2\x9c\x93"), U8("Solo \xe2\x9c\x93")};
            juce::StringArray also; { const char* an[4] = {"+ Ensemble", "+ Small section", "+ First chair", "+ Solo"}; for (int v = 0; v < 4; ++v) if ((offer >> v) & 1) also.add(an[v]); }
            auto leftH = [&] (bool nt, float gp) {
                float h = 23 + 26.0f * rowsOf(LW, 4, job) - 4 + (nt ? 35 : gp);
                if (versionsHere) h += 23 + 26.0f * rowsOf(LW, 3, who) - 4 + 6 + (also.isEmpty() ? 0.0f : 2 + 26.0f * rowsOf(LW, 4, also) - 4 + 6) + (nt ? 27 : gp - 6);
                h += 3 * (23 + 22 + gp);   // octave, level, double
                return h + 23 + 26;          // the variation
            };
            const float room = C.getBottom() - 16 - y;
            if (leftH(true, 16) > room) { notes = false; if (leftH(false, 16) > room) gap = juce::jmax(8.0f, 16 - (leftH(false, 16) - room) / 4); }
        }
        if (drumSlot) {
            titleAt(L, y, "Here"); y += 23;
            const int here = u.role == Role::Auto ? 0 : u.role == Role::Rest ? 2 : 1;
            const char* hn[3] = {"Auto", "Plays", "Rests"};
            Items it; for (int i = 0; i < 3; ++i) it.push_back({hn[i], here == i, [this, p, si, i] (auto) { setCell(si, p, [i] (Cell& c) { c.role = i == 0 ? Role::Auto : i == 1 ? Role::Rhythm : Role::Rest; }); }, i == 0 ? juce::String("The idea decides (or Batuta picks)") : juce::String()});
            grid(L, y, LW, 3, it); y += 26;
        } else {
            titleAt(L, y, "Its job"); y += 23;
            static const Role quick[8] = {Role::Bass, Role::Colour, Role::Counter, Role::Harmony, Role::Melody, Role::Pad, Role::Rest, Role::Rhythm};   // A to Z
            bool inQuick = u.role == Role::Auto; for (auto r : quick) inQuick |= u.role == r;
            Items it;
            it.push_back({"Auto", u.role == Role::Auto, [this, p, si] (auto) { setCell(si, p, [] (Cell& c) { c.role = Role::Auto; }); }, "The idea decides"});
            for (auto r : quick) it.push_back({sentence(roleName(r)), u.role == r, [this, p, si, r] (auto) { setCell(si, p, [r] (Cell& c) { c.role = c.role == r ? Role::Auto : r; }); }, roleSays(r)});
            it.push_back({inQuick ? juce::String(U8("More \xe2\x96\xbe")) : sentence(roleName(u.role)) + U8(" \xe2\x96\xbe"), !inQuick, [this, p, si] (juce::Rectangle<float> r) {
                juce::PopupMenu m; const auto& pl = proc.doc().plan; const Role cur = si == -2 ? pl.live.cells[(size_t) p].role : pl.sections[(size_t) si].cells[(size_t) p].role;
                for (Role k : {Role::AsWritten, Role::Countermelody, Role::SecondVoice}) m.addItem(2 + (int) k, sentence(roleName(k)) + U8("  \xc2\xb7  ") + roleSays(k), true, cur == k);
                menu(m, r, [this, p, si] (int res) { if (res > 0) setCell(si, p, [res] (Cell& c) { c.role = (Role) (res - 2); }); });
            }, "Every other role: as it is, countermelody, second voice"});
            grid(L, y, LW, 4, it);
            if (notes) { y += 6; noteAt(L, y, LW, "More: As it is, Countermelody, Second voice"); y += 29; } else y += gap;
            // 1.84.5: one instrument, one story: marked Melody (its group, on the Orchestration page) while its job here is
            // something else (the horns' Bass, playing your melody in bars you wrote): said here, so the card and the stage agree
            if (!isLive && u.group == 1 && ci.role != Role::Melody) {
                g.setColour(juce::Colour(0xffE8C27A)); g.setFont(ui(10.5f, Weight::Semibold));
                const float ty = y - (notes ? 4.0f : 0.0f);
                tDrawText(g, U8("Your melody: you marked it Melody (Orchestration)."), juce::Rectangle<float>(L, ty, LW, 13), juce::Justification::centredLeft, true);
                g.setColour(grey); g.setFont(ui(10.5f));
                tDrawText(g, U8("Melody, Second voice and Counter cards follow it."), juce::Rectangle<float>(L, ty + 15, LW, 13), juce::Justification::centredLeft, true);
                y += 34;
            }
        }
        if (versionsHere) {
            titleAt(L, y, "Who plays it"); y += 23;
            const char* pn[5] = {"Auto", "Ensemble", "Small section", "First chair", "Solo"};
            const int pv = juce::jlimit(0, 4, u.players);
            Items it;
            for (int i = 0; i < 5; ++i) {
                juce::String t = pn[i]; if (i >= 2 && versionOutput(d, p, i - 1) >= 0) t << U8(" \xe2\x9c\x93");
                it.push_back({t, pv == i, [this, p, si, i] (auto) { setCell(si, p, [i] (Cell& c) { c.players = i; }); },
                              i == 0 ? juce::String("The ensemble or the orchestra colour decides") : i >= 2 && versionOutput(d, p, i - 1) < 0 ? U8("No such version yet: Backstage \xe2\x80\xba + Add") : juce::String()});
            }
            grid(L, y, LW, 3, it); y += 6;
            const int offer = doublers(d, si, p);
            if (offer != 0) {   // 1.40: doubled by another version
                const char* an[4] = {"+ Ensemble", "+ Small section", "+ First chair", "+ Solo"};
                Items al;
                for (int v = 0; v < 4; ++v) if ((offer >> v) & 1) al.push_back({an[v], ((u.also >> v) & 1) != 0, [this, p, si, v] (auto) { setCell(si, p, [v] (Cell& c) { c.also ^= 1 << v; }); }, juce::String(versionName(v)) + " plays this part too, in this section: doubled, more present"});
                y += 2; grid(L, y, LW, 4, al); y += 6;
            }
            if (notes) { noteAt(L, y, LW, "From the whole section to one player."); y += 27; } else y += gap - 6;
        }
        {
            titleAt(L, y, "Octave"); y += 23;
            static const char* octs[5] = {"15mb", "8vb", "Normal", "8va", "15ma"};
            Items it; for (int i = 0; i < 5; ++i) it.push_back({octs[i], u.octave == i - 2, [this, p, si, i] (auto) { setCell(si, p, [i] (Cell& c) { c.octave = i - 2; }); }, i == 2 ? juce::String("Where the idea puts it") : juce::String("The instrument never leaves its range (past it, it folds back)")});
            grid(L, y, LW, 5, it); y += gap;
            titleAt(L, y, "Level"); y += 23;
            static const char* lv[6] = {"Auto", "p", "mp", "mf", "f", "ff"};
            Items il; for (int i = 0; i < 6; ++i) il.push_back({lv[i], u.level == i - 1, [this, p, si, i] (auto) { setCell(si, p, [i] (Cell& c) { c.level = i - 1; }); }, "How loud it plays here"});
            grid(L, y, LW, 6, il); y += gap;
            if (!drumSlot) {
                titleAt(L, y, "Double"); y += 23;
                const char* dn[4] = {"As the idea", "None", "+ 8vb", "+ 8va"};
                Items id; for (int i = 0; i < 4; ++i) id.push_back({dn[i], u.dbl == i, [this, p, si, i] (auto) { setCell(si, p, [i] (Cell& c) { c.dbl = i; }); }, {}});
                grid(L, y, LW, 4, id); y += gap;
            }
        }
        // the last row: the variation (or, for a second voice, its interval; for a countermelody, how it moves)
        auto dropAt = [&] (float x, float yy, float w, const juce::String& t, bool set, std::function<void(juce::Rectangle<float>)> f, const juce::String& tip) {
            if (wheelLeft) w = LW * 0.5f - 8;
            auto r = juce::Rectangle<float>(x, yy, w, 26);
            g.setColour(juce::Colours::black.withAlpha(0.25f)); g.fillRoundedRectangle(r, 6);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(isHover(r) ? 0.3f : 0.14f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1.0f);
            g.setColour(set ? cream : grey); g.setFont(ui(12.0f)); tDrawFittedText(g, t, r.reduced(10, 0).withTrimmedRight(16).toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);
            g.setColour(grey); tDrawText(g, U8("\xe2\x96\xbe"), r.withTrimmedRight(11), juce::Justification::centredRight);
            hit(r, [f, r] { f(r); }, tip);
        };
        const bool canVary = !isLive && !(ci.role == Role::Rest || ((ci.figure == Figure::Line || ci.figure == Figure::Sustain) && ci.role != Role::SecondVoice)) && ci.role != Role::SecondVoice;
        if (ci.role == Role::SecondVoice) {
            varY = y; titleAt(L, y, "Second voice", wheelLeft ? LW * 0.5f - 8 : LW); y += 23;
            const int now = std::max(1, ci.var);
            dropAt(L, y, LW, [&] { const float room = (wheelLeft ? LW * 0.5f - 8 : LW) - 36; juce::String n = secondVoiceName(now); if (textWidth(ui(12.0f), n) > room) n = n.upToFirstOccurrenceOf(",", false, false); if (textWidth(ui(12.0f), n) > room) n = n.upToFirstOccurrenceOf(":", false, false); return n.substring(0, 1).toUpperCase() + n.substring(1); }(), true, [this, si, p, now] (juce::Rectangle<float> r) {
                juce::PopupMenu m; for (int v = 1; v <= kVariations; ++v) { m.addItem(v, s8(secondVoiceName(v)), true, now == v); if (v == 1) m.addSeparator(); }
                menu(m, r, [this, si, p] (int v) { if (v > 0) proc.edit("Second voice", [si, p, v] (Doc& dd) { if (si == -2) dd.plan.live.var[(size_t) p] = v; else if (si >= 0 && si < (int) dd.plan.sections.size()) dd.plan.sections[(size_t) si].var[(size_t) p] = v; }); });
            }, "The interval it sings with the tune"); y += 34;
        } else if (ci.role == Role::Countermelody) {
            varY = y; titleAt(L, y, wheelLeft ? juce::String("Countermelody") : juce::String("Countermelody (every one in the song)"), wheelLeft ? LW * 0.5f - 8 : LW); y += 23;   // 1.70: beside the mod wheel, the short title
            const auto& pl = d.plan;
            const char* busy[3] = {"Calm", "Medium", "Busy"};
            juce::String t = busy[juce::jlimit(0, 2, (int) std::lround(pl.cmBusy * 2))]; if (pl.cmContrary) t << U8(" \xc2\xb7 against the tune"); if (pl.cmGaps) t << U8(" \xc2\xb7 in the gaps");
            {   // 1.70: in a narrow box, the short words, then how many more (all of it in the menu)
                const float room = (wheelLeft ? LW * 0.5f - 8 : LW) - 36;
                if (textWidth(ui(12.0f), t) > room) {
                    t = busy[juce::jlimit(0, 2, (int) std::lround(pl.cmBusy * 2))]; if (pl.cmContrary) t << U8(" \xc2\xb7 contrary"); if (pl.cmGaps) t << U8(" \xc2\xb7 gaps");
                    if (textWidth(ui(12.0f), t) > room) t = juce::String(busy[juce::jlimit(0, 2, (int) std::lround(pl.cmBusy * 2))]) + " +" + juce::String((pl.cmContrary ? 1 : 0) + (pl.cmGaps ? 1 : 0));
                }
            }
            dropAt(L, y, LW, t, true, [this] (juce::Rectangle<float> r) {
                const auto& p2 = proc.doc().plan; juce::PopupMenu m; const char* bz[3] = {"Calm", "Medium", "Busy"};
                for (int i = 0; i < 3; ++i) m.addItem(1 + i, bz[i], true, (int) std::lround(p2.cmBusy * 2) == i);
                m.addSeparator(); m.addItem(10, "Against the tune (contrary motion)", true, p2.cmContrary); m.addItem(11, "Moves in the gaps (where the tune holds)", true, p2.cmGaps);
                menu(m, r, [this] (int res) {
                    if (res >= 1 && res <= 3) proc.edit("Countermelody", [res] (Doc& dd) { dd.plan.cmBusy = (res - 1) * 0.5f; });
                    if (res == 10) proc.edit("Countermelody", [] (Doc& dd) { dd.plan.cmContrary = !dd.plan.cmContrary; });
                    if (res == 11) proc.edit("Countermelody", [] (Doc& dd) { dd.plan.cmGaps = !dd.plan.cmGaps; });
                });
            }, "How every countermelody in the song moves"); y += 34;
        } else {
            varY = y; titleAt(L, y, "Variation", wheelLeft ? LW * 0.5f - 8 : LW); y += 23;
            const int vn = isLive ? 0 : sec.var[(size_t) p];
            dropAt(L, y, LW, !canVary ? (ci.role == Role::Rest ? juce::String("It rests here") : juce::String(wheelLeft ? "None (a held line)" : "None for a held or written line")) : vn > 0 ? "Variation " + juce::String(vn) : juce::String("Batuta picks"), canVary && vn > 0, [this, p, si, canVary] (juce::Rectangle<float> r) {
                if (!canVary) return;
                juce::PopupMenu m; const int cur = proc.doc().plan.sections[(size_t) si].var[(size_t) p];
                m.addItem(1000, "Batuta picks", true, cur == 0);
                for (int v = 1; v <= kVariations; ++v) m.addItem(v, "Variation " + juce::String(v), true, cur == v);
                menu(m, r, [this, p, si] (int res) { if (res <= 0) return; const int v = res == 1000 ? 0 : res;
                    proc.edit("Variation", [si, p, v] (Doc& dd) { if (si >= 0 && si < (int) dd.plan.sections.size()) dd.plan.sections[(size_t) si].var[(size_t) p] = v; }); });
            }, "Its numbered variation in this section"); y += 34;
        }
        const float leftEnd = y;
        // ---- the divider and the right column
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.08f)); g.fillRect(C.getX() + 361, C.getY() + 87, 1.0f, 466.0f);
        const float RL = C.getX() + 381, RG = C.getX() + 475, RW = C.getRight() - 19 - RG;
        float ry = C.getY() + 87;
        auto groupLabel = [&] (float yy, const juce::String& t) { g.setColour(grey); g.setFont(ui(10.5f)); tDrawText(g, t, juce::Rectangle<float>(RL, yy, 84, 18), juce::Justification::centredLeft); };
        const float rightBottom = C.getBottom() - 16;
        const Figure figNow = u.figure != Figure::Auto ? u.figure : ci.figure;
        const bool moving = movingEarly;
        gridPitch = pk.pitch; gridChip = pk.chip;   // the right column, packed as measured
        {   // the figure
            g.setColour(cream); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, drumSlot ? "It plays" : "Figure", juce::Rectangle<float>(RL, ry + 3.5f, 84, 15), juce::Justification::centredLeft);
            const float cw = (RW - 8) / 3;
            chipAt({RG, ry, cw, gridChip}, "Auto", u.figure == Figure::Auto, [this, p, si] (auto) { setCell(si, p, [] (Cell& c) { c.figure = Figure::Auto; }); }, "The idea's figure");
            ry += gridPitch + 1;
            auto figGroup = [&] (const juce::String& name, std::vector<Figure> fs, std::function<juce::String(Figure)> nm) {
                std::sort(fs.begin(), fs.end(), [&] (Figure a, Figure b) { return nm(a).compareIgnoreCase(nm(b)) < 0; });
                groupLabel(ry, name);
                Items it; for (auto f : fs) it.push_back({nm(f), u.figure == f, [this, p, si, f, drumSlot] (auto) { setCell(si, p, [f, drumSlot] (Cell& c) { c.figure = c.figure == f ? Figure::Auto : f; if (drumSlot && c.role == Role::Auto) c.role = Role::Rhythm; }); }, {}});
                grid(RG, ry, RW, pk.figCols, it); ry += 9;
            };
            if (drumSlot) figGroup("Rhythm", figGroups[0], drumFig);
            else { const char* gn[4] = {"Arpeggio", "Held", "Lines", "Rhythm"}; for (size_t k = 0; k < 4 && k < figGroups.size(); ++k) figGroup(gn[k], figGroups[k], shortFig); }
            if (moving) {   // 1.82.8: how fast: every speed in view (Auto: as the idea says)
                groupLabel(ry, "Speed");
                // 1.84.5: Auto says what it plays: Hits on Auto at eighths are off-beat stabs, not the straight eighths 1/8 plays
                const bool offBeats = u.rate == Rate::Auto && ci.figure == Figure::Hits && ci.rate == Rate::Eighth;
                Items it; it.push_back({juce::String(offBeats ? "Auto: off-beats" : "Auto"), u.rate == Rate::Auto, [this, p, si] (auto) { setCell(si, p, [] (Cell& c) { c.rate = Rate::Auto; }); }, juce::String(offBeats ? "As the idea says: a hit on each off-beat (1/8: a hit on every eighth)" : "As the idea says")});
                for (auto r2 : speedRates) it.push_back({juce::String(rateName(r2)), u.rate == r2, [this, p, si, r2] (auto) { setCell(si, p, [r2] (Cell& c) { c.rate = c.rate == r2 ? Rate::Auto : r2; }); }, juce::String("How fast it moves")});
                grid(RG, ry, RW, pk.figCols, it); ry += 9;
            }
        }
        std::vector<Art> arts;
        for (int a = 0; a < (int) Art::Count; ++a) if (artFitsPart(p, (Art) a)) arts.push_back((Art) a);
        if (!arts.empty()) {   // the articulation: effects, long, short (A to Z); a tick: your library has it
            ry += 5;
            g.setColour(cream); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "Articulation", juce::Rectangle<float>(RL, ry + 3.5f, 90, 15), juce::Justification::centredLeft);
            const float cw = (RW - 8) / 3;
            chipAt({RG, ry, cw, gridChip}, "Auto", u.art == Art::Auto, [this, p, si] (auto) { setCell(si, p, [] (Cell& c) { c.art = Art::Auto; }); }, "Batuta picks by how it moves");
            ry += gridPitch + 1;
            const int cols = artCols;
            auto artGroup = [&] (const juce::String& name, std::vector<Art> as) {
                if (as.empty()) return;
                groupLabel(ry, name);
                Items it; for (auto a : as) it.push_back({artName(a), u.art == a, [this, p, si, a] (auto) { setCell(si, p, [a] (Cell& c) { c.art = c.art == a ? Art::Auto : a; }); }, proc.artInLibrary(p, a) ? juce::String("Your library has it") : juce::String()});
                grid(RG, ry, RW, cols, it); ry += 9;
            };
            artGroup("Effects", gE); artGroup("Long", gL); artGroup("Short", gS);
        }
        // 1.9.9: where the mod wheel takes it here (one fader, two ends), in the column with room for it
        if (!drumSlot) {
            const bool rightHasRoom = !wheelLeft;
            const float wx = rightHasRoom ? RL : L + LW * 0.5f + 4, wy0 = rightHasRoom ? ry + 4 : varY, ww = rightHasRoom ? C.getRight() - 19 - RL : LW * 0.5f - 4;
            {
                titleAt(wx, wy0, "Mod wheel range", ww);
                const bool mine = wheelDrag != 0 && wheelP == p && wheelSi == si;
                const int lo = mine ? wheelLoT : u.wheelLo, hi = mine ? wheelHiT : u.wheelHi;
                const float bx = wx + 6, bw = ww - 12 - 60, by = wy0 + 32;
                wheelBar = {bx, by - 9, bw, 22}; wheelP = mine ? wheelP : p; if (!mine) wheelSi = si;
                g.setColour(juce::Colour(0xff070403)); g.fillRoundedRectangle(bx, by - 1, bw, 5, 2.5f);
                const float xa = bx + bw * lo / 100.0f, xb = bx + bw * hi / 100.0f;
                g.setColour(familyLight(p)); g.fillRoundedRectangle(xa, by - 1, std::max(2.0f, xb - xa), 5, 2.5f);
                for (float xh : {xa, xb}) { g.setGradientFill(juce::ColourGradient(juce::Colour(0xffFBE7BD), 0, by - 8, juce::Colour(0xffA9772F), 0, by + 10, false)); g.fillRoundedRectangle(xh - 5, by - 8, 10, 18, 3); }
                g.setColour(juce::Colour(0xffE8B66B)); g.setFont(mono(9.5f)); tDrawText(g, juce::String(lo) + U8("\xe2\x80\x93") + juce::String(hi) + "%", juce::Rectangle<float>(bx + bw + 10, by - 7, 56, 16), juce::Justification::centredLeft);
                hits.push_back({wheelBar.expanded(6, 2), [] (const juce::MouseEvent&) {}, U8("Drag the ends: its softest and loudest with the mod wheel. Drag the middle: the whole range. Double-click: back to 0\xe2\x80\x93" "100%"), false});
            }
        }
        juce::ignoreUnused(cardMore);
    }
    void paintCard(juce::Graphics& g, int cols, float cw) {
        if (typo::on) typo::frame(this);   // a card over the grid
        const auto& d = proc.doc();
        const int p = sel.part, si = sel.section;
        const bool isLive = si == -2;
        cardHits = hits.size();   // the card's own clickable areas start here
        const auto& sec = isLive ? d.plan.live : d.plan.sections[(size_t) si];
        const CellInfo ci = isLive ? resolveCell(livePlan(effectivePlan(d), d.song), d.song, 0, p, d.plan.colour) : proc.arrangement().cells[(size_t) si][(size_t) p];
        const Cell& u = sec.cells[(size_t) p];
        const int col = isLive ? -1 : si - colStart;
        const bool left = col + 1 >= (cols + 1) / 2;
        juce::ignoreUnused(cw);
        // the choices, measured first so the card is tall enough for all of them
        juce::StringArray roles {"Auto"}; for (int r = 0; r < (int) Role::Count; ++r) roles.add(roleName((Role) r));
        static const Figure figs[] = {Figure::Line, Figure::Sustain, Figure::Pulse, Figure::ArpUp, Figure::ArpDown, Figure::ArpUpDown, Figure::ArpDownUp, Figure::ArpThirds, Figure::ArpFourths, Figure::ArpPedal, Figure::ArpInOut, Figure::ArpRandom, Figure::ScaleWave, Figure::Turns, Figure::Cascade, Figure::Sighs, Figure::Broken, Figure::Ostinato, Figure::Tremolo, Figure::PizzWalk, Figure::March, Figure::Waltz, Figure::Hits, Figure::Runs, Figure::Swell};
        juce::StringArray fnames {"Auto"}; int fcur = 0;
        for (size_t i = 0; i < std::size(figs); ++i) { fnames.add(figureName(figs[i])); if (u.figure == figs[i]) fcur = (int) i + 1; }
        const Family fam = part(p).family;
        juce::StringArray anames {"Auto"}; std::vector<Art> arts; int acur = 0;
        juce::ignoreUnused(fam);
        for (int a = 0; a < (int) Art::Count; ++a) if (artFitsPart(p, (Art) a)) {   // 1.3.1: \u2713 your library has it
            arts.push_back((Art) a); anames.add(juce::String::fromUTF8(artNameFor(p, (Art) a)) + (proc.artInLibrary(p, (Art) a) ? juce::String::fromUTF8(" \xe2\x9c\x93") : juce::String()));
            if (u.art == (Art) a) acur = (int) arts.size();
        }
        const float CW = stageMode ? 780.0f : 640.0f;
        // 1.69.1: the effects you recorded in this section that this instrument plays (or that you took it out of)
        std::vector<int> fxHere;
        if (!isLive) for (auto& [fi, ps] : effectsIn(d, si)) { const auto& fm = d.song.fx[(size_t) fi]; if (std::find(ps.begin(), ps.end(), p) != ps.end() || std::find(fm.off.begin(), fm.off.end(), p) != fm.off.end()) fxHere.push_back(fi); }
        auto rowHeight = [&] (const juce::StringArray& items) {
            float xx = 0; int lines = 1;
            for (auto& it : items) { const float w = textWidth(ui(11.5f, Weight::Medium), sentence(it)) + 22; if (xx + w > CW - 42) { xx = 0; ++lines; } xx += w + 6; }
            return 18.0f + 28.0f * (float) (lines - 1) + 34.0f;
        };
        const bool cm = ci.role == Role::Countermelody;
        // a second voice: which interval it sings with the tune, for this instrument in this section
        const bool sv = ci.role == Role::SecondVoice;   // in a section, and in the LIVE column
        static const int svVar[8] = {1, 2, 3, 4, 5, 7, 8, 13};
        juce::StringArray svNames {"Smart", "3rd below", "6th below", "3rd above", "6th above", "4th below", "5th below", U8("3rds & 6ths below"), U8("More \xe2\x96\xbe")};
        if (sv) {   // an interval that isn't one of the eight: its name on the More button
            const int v = std::max(1, ci.var); bool listed = false; for (int i = 0; i < 8; ++i) listed |= svVar[i] == v;
            if (!listed) svNames.set(8, juce::String(secondVoiceName(v)).upToFirstOccurrenceOf(",", false, false) + U8(" \xe2\x96\xbe"));
        }
        // 1.4: who plays it: the ensemble or one of its versions (Outputs \u203a + Add)
        const bool versionsHere = !isLive && !isDrum(p) && !isPiano(p);
        juce::StringArray pnames {"Auto (the ensemble or colour decides)", "Ensemble", "Small section", "First chair", "Solo"};
        if (versionsHere) for (int v = 1; v < kVersions; ++v) if (versionOutput(d, p, v) >= 0) pnames.set(v + 1, pnames[v + 1] + U8(" \xe2\x9c\x93"));
        // 1.13: the drum slots (bass drum, snare, cymbals, toms) get a drum's choices; every figure that moves gets "How fast"
        const bool drumSlot = isDrum(p);
        static const Figure dfigsA[] = {Figure::Pulse, Figure::Ostinato, Figure::Hits, Figure::March, Figure::Waltz, Figure::Tremolo, Figure::Swell};
        std::vector<Figure> dfigs(std::begin(dfigsA), std::end(dfigsA));
        juce::StringArray dnames {"Auto"}; int dcur = 0;
        for (size_t i = 0; i < dfigs.size(); ++i) { const Figure f = dfigs[i]; dnames.add(f == Figure::Tremolo ? juce::String("Roll") : f == Figure::Swell ? juce::String("Crescendo roll") : juce::String(figureName(f))); if (u.figure == f) dcur = (int) i + 1; }
        const Figure figNow = u.figure != Figure::Auto ? u.figure : ci.figure;
        const bool moving = figNow != Figure::Sustain && figNow != Figure::Line && figNow != Figure::Swell && figNow != Figure::Runs;
        juce::StringArray rateNames {"Auto"}; for (Rate rr : {Rate::Half, Rate::Quarter, Rate::Eighth, Rate::EighthTriplet, Rate::Sixteenth, Rate::SixteenthTriplet, Rate::ThirtySecond}) rateNames.add(rateName(rr));
        juce::StringArray alsoNames {"+ Ensemble", "+ Small section", "+ First chair", "+ Solo"};   // 1.40
        const float CH = (versionsHere ? rowHeight(pnames) + 22 + (doublers(d, si, p) != 0 ? rowHeight(alsoNames) + 22 : 0.0f) : 0.0f) + 50
                       + (drumSlot ? rowHeight({"Auto (the idea, or Batuta picks)", "Plays", "Rests"}) + rowHeight(dnames) : rowHeight(roles) + rowHeight(fnames) + (arts.empty() ? 0.0f : rowHeight(anames)))
                       + (moving ? rowHeight(rateNames) : 0.0f) + 54 + (sv ? rowHeight(svNames) : isLive ? 0.0f : 54.0f) + (cm ? 54.0f : 0.0f) + 100 + 54
                       + (float) fxHere.size() * 30.0f + (fxHere.empty() ? 0.0f : 26.0f) + 12;   // 1.70.5: the title's second line
        float cy = std::max(8.0f, std::min(300.0f, (float) getHeight() - 8 - CH));
        // 1.69.8: the card keeps the top it opened with while it shows the same player and section: it used to follow its
        // height, so Rest (which hides the countermelody's row) slid the whole card down and the next click hit another
        // button. A card that grows past the bottom scrolls, as before
        { const int forWhat = sel.part * 1000 + sel.section; if (secCardTopFor == forWhat && secCardTop >= 0) cy = secCardTop; else { secCardTop = cy; secCardTopFor = forWhat; } }
        card = left ? juce::Rectangle<float>(X0, cy, CW, CH) : juce::Rectangle<float>(X0 + XW - CW, cy, CW, CH);
        if (cols == 1) card = {X0 + XW - CW, cy, CW, CH};
        if (stageMode) card = placeCard(CW, CH);
        card = card.translated(cardMove.x, cardMove.y);   // you can drag it out of the way from any empty spot
        card.setPosition(juce::jlimit(8.0f - card.getWidth() + 120, (float) getWidth() - 120, card.getX()), juce::jlimit(0.0f, (float) getHeight() - 40, card.getY()));
        {   // 1.15: a card taller than the room: scroll it (wheel or trackpad over it); the Close-up is at its top too
            cardScrollMax = std::max(0.0f, card.getBottom() - ((float) getHeight() - 8));
            cardScroll = juce::jlimit(0.0f, cardScrollMax, cardScroll);
            card = card.translated(0, -cardScroll);
        }
        g.setColour(dim.withAlpha(0.6f)); g.fillRoundedRectangle(card.getCentreX() - 18, card.getY() + 6, 36, 3, 1.5f);
        juce::DropShadow(juce::Colours::black.withAlpha(0.65f), 40, {0, 16}).drawForRectangle(g, card.toNearestInt());
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2E1B11).withAlpha(0.88f), 0, card.getY(), juce::Colour(0xff180D08).withAlpha(0.90f), 0, card.getBottom(), false));
        g.fillRoundedRectangle(card, 3);
        g.setColour(juce::Colours::white.withAlpha(0.15f)); g.drawRoundedRectangle(card.reduced(0.5f), 3, 1);
        if (stageMode) {   // a thin line from the card to the chair
            const auto edge = juce::Point<float>(anchor.x < card.getX() ? card.getX() : card.getRight(), juce::jlimit(card.getY() + 20, card.getBottom() - 20, anchor.y));
            g.setColour(juce::Colours::white.withAlpha(0.35f)); g.drawLine({anchor, edge}, 1.0f);
            g.drawEllipse(juce::Rectangle<float>(14, 14).withCentre(anchor), 1.2f);
        }
        const float L = card.getX() + 22; float y = card.getY() + 16;
        dot(g, {L + 5, y + 11}, 5.5f, partColour(p), 0.8f);
        {   // 1.70.5: the title gets the whole top line up to the buttons (cut with \u2026 when a section name is long), its details under it
            const float tw = (cardScrollMax > 0 ? card.getRight() - 150 : card.getRight() - 36) - 10 - (L + 18);
            g.setColour(text); g.setFont(ui(15, Weight::Semibold));
            tDrawText(g, juce::String(part(p).name) + U8(" \xc2\xb7 ") + s8(sec.name), juce::Rectangle<float>(L + 18, y, tw, 22), juce::Justification::centredLeft, true);
            g.setColour(dim); g.setFont(ui(11));
            tDrawText(g, (isLive ? juce::String("what you play live") : U8("bars ") + juce::String(sec.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sec.endBar)) + (proc.secondPlaying(p) && sharedWithLead(proc.doc().plan, sec, p) ? U8(" \xc2\xb7 the rhythm here \xc2\xb7 + ") + juce::String(part(p).name) + U8(" 2 plays the lead (Close-up: both)")   // 1.71.3
                       : ci.layer.empty() ? juce::String() : U8(" \xc2\xb7 idea layer: ") + s8(ci.layer)),
                      juce::Rectangle<float>(L + 18, y + 22, card.getRight() - 22 - (L + 18), 16), juce::Justification::centredLeft, true);
        }
        auto x = juce::Rectangle<float>(card.getRight() - 36, y, 22, 22);
        g.setColour(dim); g.setFont(ui(16)); tDrawText(g, U8("\xc3\x97"), x, juce::Justification::centred); hit(x, [this] { sel = {-1, -1}; });
        if (cardScrollMax > 0) {   // 1.15: the card doesn't fit: its Close-up up here too, and a hint
            auto cu = juce::Rectangle<float>(card.getRight() - 150, y, 104, 22);
            const int target = isLive ? juce::jlimit(0, std::max(0, (int) d.plan.sections.size() - 1), ed.selectedSection) : si;
            chip(g, cu, U8("Close-up \xe2\x86\x92"), ChipStyle::On, isHover(cu), 9, 8.0f);
            hit(cu, [this, p, target] { sel = {-1, -1}; ed.showCloseUp(p, closeUpBar(target)); }, "Open this instrument's bars close up");
        }
        y += 46;
        if (!fxHere.empty()) {   // 1.69.1: the effects you recorded here: take this instrument out of one (or put it back), or delete it
            sectionTitle(g, "Effects you recorded here", {L, y, 300, 14}); y += 18;
            for (int fi : fxHere) {
                const auto& fm = d.song.fx[(size_t) fi];
                const bool out = std::find(fm.off.begin(), fm.off.end(), p) != fm.off.end();
                const juce::String nm = juce::String(effectNames()[(size_t) std::clamp(fm.kind, 0, 11)]) + U8(" \xc2\xb7 bar ") + juce::String(d.song.barAt(fm.beat) + 1);
                label(g, nm, {L, y, 200, 24}, 11.5f, out ? dim : text);
                auto a1 = juce::Rectangle<float>(L + 210, y, 190, 24), a2 = juce::Rectangle<float>(L + 408, y, 150, 24);
                const juce::String inst = part(p).name;
                chip(g, a1, out ? juce::String("Put the ") + inst + " back" : juce::String("Take the ") + inst + " out", ChipStyle::Off, isHover(a1), 3, 7.0f);
                hit(a1, [this, fi, p, out] { proc.edit(out ? "Effect: instrument back" : "Effect: instrument out", [fi, p, out] (Doc& dd) { if (fi >= (int) dd.song.fx.size()) return; auto& o = dd.song.fx[(size_t) fi].off; if (out) o.erase(std::remove(o.begin(), o.end(), p), o.end()); else o.push_back(p); }); },
                    out ? juce::String("This instrument plays this effect again") : juce::String("Only this instrument stops playing this effect; the others keep it"));
                chip(g, a2, "Delete the effect", ChipStyle::Off, isHover(a2), 3, 7.0f);
                hit(a2, [this, fi] { proc.edit("Delete an effect", [fi] (Doc& dd) { if (fi < (int) dd.song.fx.size()) dd.song.fx.erase(dd.song.fx.begin() + fi); }); ed.toast("The effect is deleted, on every instrument. Cmd+Z brings it back.", 5); },
                    "Delete this effect on every instrument (Cmd+Z brings it back). Its notes can also be edited in Close-up");
                y += 30;
            }
            y += 8;
        }
        auto row = [&] (const char* title, const juce::StringArray& items, int current, std::function<void(int)> pickFn, bool cyan) {
            sectionTitle(g, title, {L, y, 200, 14}); y += 18;
            float xx = L;
            for (int i = 0; i < items.size(); ++i) {
                const float w = textWidth(ui(11.5f, Weight::Medium), sentence(items[i])) + 22;
                if (xx + w > card.getRight() - 20) { xx = L; y += 28; }
                auto r = juce::Rectangle<float>(xx, y, w, 24);
                const bool on = i == current;
                juce::ignoreUnused(cyan);   // 1.9: the same squared buttons as everywhere, white when chosen
                chip(g, r, "", on ? ChipStyle::On : ChipStyle::Off, isHover(r), 3);
                g.setColour(on ? juce::Colour(0xff1D140C) : juce::Colour(0xffEDE2D8)); g.setFont(ui(11.5f, Weight::Medium)); tDrawText(g, sentence(items[i]), r, juce::Justification::centred);
                hit(r, [pickFn, i] { pickFn(i); });
                xx += w + 6;
            }
            y += 34;
        };
        if (versionsHere) {
            const int pv = juce::jlimit(0, 4, u.players);
            row("Players", pnames, pv, [this, p, si] (int i) { setCell(si, p, [i] (Cell& c) { c.players = i; }); }, true);
            const int who = playersFor(d, si, p);
            juce::String w = who > 0 ? juce::String(versionName(who)) + U8(" plays it here (output ") + s8(outputLabel(d, versionOutput(d, p, who))) + ")" : juce::String("The ensemble plays it here");
            if (pv >= 2 && versionOutput(d, p, pv - 1) < 0) w << U8(" \xc2\xb7 no ") << juce::String(versionName(pv - 1)).toLowerCase() << U8(" yet: Backstage \xe2\x80\xba + Add");
            label(g, w, {L, y - 8, CW - 44, 16}, 10.5f, dim);
            y += 22;
        }
        static const Rate rateV[] = {Rate::Half, Rate::Quarter, Rate::Eighth, Rate::EighthTriplet, Rate::Sixteenth, Rate::SixteenthTriplet, Rate::ThirtySecond};
        auto rateRow = [&] {   // 1.13: how fast, for every figure that moves
            juce::StringArray rn {"Auto"}; int rcur = 0;
            for (size_t i = 0; i < std::size(rateV); ++i) { rn.add(rateName(rateV[i])); if (u.rate == rateV[i]) rcur = (int) i + 1; }
            row("How fast", rn, rcur, [this, p, si] (int i) { setCell(si, p, [i] (Cell& c) { c.rate = i == 0 ? Rate::Auto : rateV[(size_t) i - 1]; }); }, false);
        };
        if (drumSlot) {   // 1.13: bass drum, snare, cymbals, toms: a drum's choices (as the other percussion), not a string player's
            const int here = u.role == Role::Auto ? 0 : u.role == Role::Rest ? 2 : 1;
            row("Here", {"Auto (the idea, or Batuta picks)", "Plays", "Rests"}, here, [this, p, si] (int i) { setCell(si, p, [i] (Cell& c) { c.role = i == 0 ? Role::Auto : i == 1 ? Role::Rhythm : Role::Rest; }); }, false);
            row("Plays", dnames, dcur, [this, p, si, dfigs] (int i) { setCell(si, p, [i, dfigs] (Cell& c) { c.figure = i == 0 ? Figure::Auto : dfigs[(size_t) i - 1]; if (c.role == Role::Auto && i > 0) c.role = Role::Rhythm; }); }, false);
            if (moving) rateRow();
        } else {
            // role
            row("Role", roles, u.role == Role::Auto ? 0 : (int) u.role + 1, [this, p, si] (int i) { setCell(si, p, [i] (Cell& c) { c.role = i == 0 ? Role::Auto : (Role) (i - 1); }); }, false);
            // figure
            row("Figure", fnames, fcur, [this, p, si] (int i) { setCell(si, p, [i] (Cell& c) { c.figure = i == 0 ? Figure::Auto : figs[(size_t) i - 1]; }); }, false);
            if (moving) rateRow();
            // articulation (only the ones this instrument has)
            if (!arts.empty()) row("Articulation", anames, acur, [this, p, si, arts] (int i) { setCell(si, p, [i, arts] (Cell& c) { c.art = i == 0 ? Art::Auto : arts[(size_t) i - 1]; }); }, true);
        }
        // octave and level on one line
        {
            sectionTitle(g, "Octave", {L, y, 200, 14}); sectionTitle(g, "Level", {L + 250, y, 200, 14}); y += 18;
            // two octaves down or up (the instrument never leaves its range: past it, it folds back)
            const char* octs[5] = {"15mb", "8vb", "Normal", "8va", "15ma"};
            float xx = L;
            for (int i = 0; i < 5; ++i) {
                auto r = juce::Rectangle<float>(xx, y, i == 2 ? 62.0f : 40.0f, 24); xx += r.getWidth() + 4;
                const bool on = u.octave == i - 2;
                chip(g, r, "", on ? ChipStyle::On : ChipStyle::Off, isHover(r), 3);
                g.setColour(on ? juce::Colour(0xff1D140C) : juce::Colour(0xffEDE2D8)); g.setFont(ui(11.0f, Weight::Medium)); tDrawText(g, juce::String(octs[i]), r, juce::Justification::centred);
                hit(r, [this, p, si, i] { setCell(si, p, [i] (Cell& c) { c.octave = i - 2; }); }, i == 0 ? "Two octaves down" : i == 1 ? "An octave down" : i == 3 ? "An octave up" : i == 4 ? "Two octaves up" : "Where the idea puts it");
            }
            const char* lv[6] = {"Auto", "p", "mp", "mf", "f", "ff"};
            xx = L + 250;
            for (int i = 0; i < 6; ++i) {
                auto r = juce::Rectangle<float>(xx, y, i == 0 ? 52.0f : 36.0f, 24); xx += r.getWidth() + 6;
                const bool on = (i == 0 && u.level < 0) || u.level == i - 1;
                chip(g, r, "", on ? ChipStyle::On : ChipStyle::Off, isHover(r), 3);
                g.setColour(on ? juce::Colour(0xff1D140C) : juce::Colour(0xffEDE2D8)); g.setFont(ui(11.5f, Weight::Medium)); tDrawText(g, juce::String(lv[i]), r, juce::Justification::centred);
                hit(r, [this, p, si, i] { setCell(si, p, [i] (Cell& c) { c.level = i - 1; }); });
            }
            y += 36;
            // 1.4.6: doubled an octave, here only (the idea stays as it is)
            sectionTitle(g, "Double", {L, y, 200, 14}); y += 18;
            const char* dn[4] = {"As the idea", "None", "+ 8vb", "+ 8va"};
            const char* tip[4] = {"Doubled as the idea has it", "Not doubled: the line once", "The line with the octave below too", "The line with the octave above too"};
            xx = L;
            for (int i = 0; i < 4; ++i) {
                auto r = juce::Rectangle<float>(xx, y, i == 0 ? 92.0f : 58.0f, 24); xx += r.getWidth() + 6;
                const bool on = u.dbl == i;
                chip(g, r, "", on ? ChipStyle::On : ChipStyle::Off, isHover(r), 3);
                g.setColour(on ? juce::Colour(0xff1D140C) : juce::Colour(0xffEDE2D8)); g.setFont(ui(11.0f, Weight::Medium)); tDrawText(g, juce::String(dn[i]), r, juce::Justification::centred);
                hit(r, [this, p, si, i] { setCell(si, p, [i] (Cell& c) { c.dbl = i; }); }, tip[i]);
            }
            y += 36;
        }
        // a countermelody: how it moves (for every countermelody in the song)
        if (cm) {
            sectionTitle(g, "Countermelody (every one in the song)", {L, y, 400, 14}); y += 18;
            const auto& pl = d.plan;
            const char* busy[3] = {"Calm", "Medium", "Busy"};
            float xx = L;
            for (int i = 0; i < 3; ++i) {
                auto r = juce::Rectangle<float>(xx, y, 72, 24); xx += 78;
                const bool on = (int) std::lround(pl.cmBusy * 2) == i;
                chip(g, r, busy[i], on ? ChipStyle::Cyan : ChipStyle::Off, isHover(r), 6, 7.5f);
                hit(r, [this, i] { proc.edit("Countermelody", [i] (Doc& dd) { dd.plan.cmBusy = i * 0.5f; }); });
            }
            auto c1 = juce::Rectangle<float>(xx + 12, y, 150, 24), c2 = juce::Rectangle<float>(xx + 168, y, 150, 24);
            chip(g, c1, "Against the tune", pl.cmContrary ? ChipStyle::Cyan : ChipStyle::Off, isHover(c1), 6, 7.5f);
            chip(g, c2, "Moves in the gaps", pl.cmGaps ? ChipStyle::Cyan : ChipStyle::Off, isHover(c2), 6, 7.5f);
            hit(c1, [this] { proc.edit("Countermelody", [] (Doc& dd) { dd.plan.cmContrary = !dd.plan.cmContrary; }); }, "Contrary motion: when the tune goes up, it goes down");
            hit(c2, [this] { proc.edit("Countermelody", [] (Doc& dd) { dd.plan.cmGaps = !dd.plan.cmGaps; }); }, "It moves where the tune holds or rests, and holds where the tune is busy");
            y += 36;
        }
        if (sv) {
            int cur = 8; for (int i = 0; i < 8; ++i) if (std::max(1, ci.var) == svVar[i]) cur = i;
            // si -2: the LIVE column (what you play live)
            auto setVar = [this, si, p] (int v) { proc.edit("Second voice", [si, p, v] (Doc& dd) {
                if (si == -2) dd.plan.live.var[(size_t) p] = v;
                else if (si >= 0 && si < (int) dd.plan.sections.size()) dd.plan.sections[(size_t) si].var[(size_t) p] = v; }); };
            const int now = std::max(1, ci.var);
            row("Second voice", svNames, cur, [this, setVar, now] (int i) {
                if (i < 8) { setVar(svVar[i]); return; }
                juce::PopupMenu m; m.addSectionHeader("Second voice: every interval");
                for (int v = 1; v <= kVariations; ++v) { m.addItem(v, s8(secondVoiceName(v)), true, now == v); if (v == 1) m.addSeparator(); }
                menu(m, juce::Rectangle<float>(mouse.x, mouse.y, 1, 1), [setVar] (int v) { if (v > 0) setVar(v); });
            }, true);
        }
        // its numbered variation in this section
        else if (!isLive) {
            sectionTitle(g, "Variation", {L, y, 200, 14}); y += 18;
            if (ci.role == Role::Rest || ((ci.figure == Figure::Line || ci.figure == Figure::Sustain) && ci.role != Role::SecondVoice)) {
                g.setColour(dim); g.setFont(ui(11)); tDrawText(g, ci.role == Role::Rest ? "It rests here." : "It plays the line or holds the chord, so there's nothing to vary.", juce::Rectangle<float>(L, y, 560, 24), juce::Justification::centredLeft);
            } else varStrip(g, {L, y, 560, 24}, si, {p}, true);
            y += 36;
        }
        // what Batuta does with it
        auto info = juce::Rectangle<float>(L, card.getBottom() - 104, card.getWidth() - 44 - 140, 88);   // 1.24: room for four lines (a long why was cut at three)
        g.setColour(juce::Colours::white.withAlpha(0.05f)); g.fillRoundedRectangle(info, 3);
        g.setColour(juce::Colours::white.withAlpha(0.18f)); g.drawRoundedRectangle(info.reduced(0.5f), 3, 1);
        g.setColour(dim); g.setFont(mono(9.5f)); tDrawText(g, outputLine(p), info.reduced(12, 6).withHeight(16), juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffEDE2D8)); g.setFont(ui(11.5f)); tDrawFittedText(g, isLive ? juce::String("When you hold a chord, this instrument plays it this way. Batuta picks the articulation from how fast it moves, and your mod wheel shapes it.") : U8("Why: ") + s8(whyCell(d, proc.arrangement(), si, p)) + " " + articulationLine(si, p), info.reduced(12, 6).withTrimmedTop(18).toNearestInt(), juce::Justification::topLeft, 4, 1.0f);
        auto reset = juce::Rectangle<float>(card.getRight() - 152, card.getBottom() - 90, 130, 30);
        auto close = juce::Rectangle<float>(card.getRight() - 152, card.getBottom() - 52, 130, 34);
        {   // live has no bars of its own: it opens the instrument in the section you picked (or the first)
            const int target = isLive ? juce::jlimit(0, std::max(0, (int) d.plan.sections.size() - 1), ed.selectedSection) : si;
            chip(g, close, U8("Close-up \xe2\x86\x92"), ChipStyle::On, isHover(close), 9, 8.0f);
            hit(close, [this, p, target] { sel = {-1, -1}; ed.showCloseUp(p, closeUpBar(target)); },
                isLive ? juce::String("Live has no written bars: this opens the instrument close up in the section you picked") : juce::String("Open this instrument's bars close up: notes, articulations, mod wheel"));
        }
        chip(g, reset, "Reset to idea", ChipStyle::Off, isHover(reset), 9, 8.0f);
        hit(reset, [this, p, si] { setCell(si, p, [] (Cell& c) { c = Cell(); }); });
    }

    void mouseDown(const juce::MouseEvent& e) override {
        mouse = e.position;
        // card first, then the edges
        if (stageMode && sel.part >= 0 && sel.part < kParts && !wheelBar.isEmpty() && wheelBar.expanded(6, 2).contains(e.position) && wheelP == sel.part) {   // 1.17: the mod wheel range fader
            const auto& d0 = proc.doc();
            const Cell& u = wheelSi == -2 ? d0.plan.live.cells[(size_t) wheelP] : d0.plan.sections[(size_t) juce::jlimit(0, std::max(0, (int) d0.plan.sections.size() - 1), wheelSi)].cells[(size_t) wheelP];
            if (e.getNumberOfClicks() > 1) { const int p0 = wheelP; setCell(wheelSi, p0, [] (Cell& c) { c.wheelLo = 0; c.wheelHi = 100; }); return; }
            wheelLoT = wheelGrabLo = u.wheelLo; wheelHiT = wheelGrabHi = u.wheelHi; wheelGrabX = e.position.x;
            const float xa = wheelBar.getX() + wheelBar.getWidth() * u.wheelLo / 100.0f, xb = wheelBar.getX() + wheelBar.getWidth() * u.wheelHi / 100.0f;
            const float da = std::abs(e.position.x - xa), db = std::abs(e.position.x - xb);
            wheelDrag = (da <= 10 || db <= 10) ? (da <= db ? 1 : 2) : (e.position.x > xa && e.position.x < xb ? 3 : (da < db ? 1 : 2));
            wheelMove(e.position.x); repaint(); return;
        }
        if (sel.part >= 0 && card.contains(e.position)) {
            // only the card's own buttons: what's underneath it doesn't take the click
            for (size_t i = hits.size(); i-- > cardHits;)
                if (hits[i].r.contains(e.position)) { auto f = hits[i].click; f(e); repaint(); return; }
            cardDrag = true; cardMoveAtDown = cardMove;   // any empty spot of the card moves it
            return;
        }
        if (stageMode) {   // 1.70.1: outside the card: the card closes and the Stage takes the click (another player opens
                           // its card). Before, the Sections page's hidden buttons answered: a click on Violin II in the list
                           // saved the tempo map (a MIDI file) instead of opening its card
            sel = {-1, -1}; ed.closePlayerCard();
            if (auto* v = ed.auditView(3)) { const auto ev = e.getEventRelativeTo(v); juce::MessageManager::callAsync([sp = juce::Component::SafePointer<juce::Component>(v), ev] { if (sp) sp->mouseDown(ev); }); }
            return;
        }
        for (auto& [r, i] : edges) if (r.contains(e.position)) { dragEdge = i; return; }
        // 1.26: a press on a section block: a click picks it (on release), a drag moves it
        if (!e.mods.isPopupMenu() && e.getNumberOfClicks() == 1)
            for (auto& [r, i] : blocks) if (r.contains(e.position) && !(e.position.x < r.getX() + 8 && e.position.y < BlockY + 6)) {
                moveArm = i; moveActive = false; moveTarget = -1; moveGrab = e.position.x - r.getX(); moveX = e.position.x; return;
            }
        mapArmed = tempoDrag.contains(e.position); mapDragged = false;
        if (mapArmed) return;   // the tempo map: drag it into Logic, or click to save it
        if (e.position.y >= RulerY - 2 && e.position.y < RulerY + 18 && e.position.x >= X0 && e.position.x < X0 + XW) {
            barAnchor = proc.doc().song.barAt(std::max(0.0, tm.beatAt(e.position.x))); dragBars = true; return;
        }
        if (stageMode) { sel = {-1, -1}; ed.closePlayerCard(); return; }
        if (!clickHits(e) && sel.part >= 0) { sel = {-1, -1}; repaint(); }
    }
    void wheelMove(float x) {   // 1.17: the range fader, while you drag it (kept on mouse up: one undo step)
        const int v = juce::jlimit(0, 100, (int) std::lround((x - wheelBar.getX()) / std::max(1.0f, wheelBar.getWidth()) * 100.0f));
        if (wheelDrag == 1) { wheelLoT = std::min(v, wheelHiT - 5); }
        else if (wheelDrag == 2) { wheelHiT = std::max(v, wheelLoT + 5); }
        else { const int dv = (int) std::lround((x - wheelGrabX) / std::max(1.0f, wheelBar.getWidth()) * 100.0f); const int w = wheelGrabHi - wheelGrabLo; wheelLoT = juce::jlimit(0, 100 - w, wheelGrabLo + dv); wheelHiT = wheelLoT + w; }
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (wheelDrag != 0) { wheelMove(e.position.x); repaint(); return; }
        const auto& s = proc.doc().song;
        if (cardDrag) { cardMove = cardMoveAtDown + (e.position - e.mouseDownPosition); repaint(); return; }
        if (mapArmed) {
            if (!mapDragged && e.getDistanceFromDragStart() > 6) {
                mapDragged = true;
                auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(juce::File::createLegalFileName(s8(proc.doc().song.title)) + " - tempo and markers.mid");
                const auto bytes = tempoMapMidi(proc.doc());
                if (!f.replaceWithData(bytes.data(), bytes.size())) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; }   // 1.84.1
                if (!audit::on) juce::DragAndDropContainer::performExternalDragDropOfFiles({f.getFullPathName()}, false, this);
            }
            return;
        }
        if (moveArm >= 0) {   // 1.26: dragging a section
            if (!moveActive && e.getDistanceFromDragStart() < 6) return;
            moveActive = true; moveX = e.position.x;
            const auto& pl = proc.doc().plan;
            if (moveArm >= (int) pl.sections.size()) return;
            // where it lands: the boundary between sections nearest to the block's left edge
            std::vector<int> bs; for (auto& x : pl.sections) bs.push_back(x.startBar); bs.push_back(pl.sections.back().endBar);
            const float left = moveX - moveGrab; int best = -1; float bd = 1e9f;
            for (int b : bs) { const float d = std::abs(tm.xOf(s.barStart(b)) - left); if (d < bd) { bd = d; best = b; } }
            const auto& ms = pl.sections[(size_t) moveArm];
            const bool copy = e.mods.isAltDown();
            moveTarget = (!copy && best >= ms.startBar && best <= ms.endBar) ? -1 : best;
            repaint(); return;
        }
        if (dragEdge >= 0) {
            const bool last = dragEdge + 1 >= (int) proc.doc().plan.sections.size();   // 1.28: the last one's end can go past the song's end (the song grows)
            const int bar = juce::jlimit(1, last ? s.bars + 64 : s.bars - 1, (int) std::lround(barFloat(tm.beatAt(e.position.x))));
            ghostBar = bar; repaint();
        } else if (dragBars) {
            const int b = s.barAt(std::max(0.0, tm.beatAt(e.position.x)));
            ed.select(std::min(barAnchor, b), std::max(barAnchor, b) + 1);
        }
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if (wheelDrag != 0) { const int lo = wheelLoT, hi = wheelHiT, p0 = wheelP, s0 = wheelSi; wheelDrag = 0; setCell(s0, p0, [lo, hi] (Cell& c) { c.wheelLo = lo; c.wheelHi = hi; }); repaint(); return; }
        if (mapArmed) { if (!mapDragged && tempoDrag.contains(e.position)) ed.saveTempoMap(); mapArmed = false; return; }
        if (moveArm >= 0) {   // 1.26: a drag moves the section (Option: a copy); a click picks it
            const int i = moveArm, to = moveTarget; const bool was = moveActive, copy = e.mods.isAltDown();
            moveArm = -1; moveActive = false; moveTarget = -1;
            if (!was) { clickHits(e); repaint(); return; }
            if (to >= 0) {
                int made = -1;
                const auto name = s8(proc.doc().plan.sections[(size_t) i].name);
                proc.edit(copy ? "Copy section" : "Move section", [i, to, copy, &made] (Doc& d) { made = moveSection(d, i, to, copy); });
                if (made >= 0) ed.selectedSection = made;
                const auto& pl = proc.doc().plan;
                const juce::String where = made >= 0 && made < (int) pl.sections.size() ? U8("bars ") + juce::String(pl.sections[(size_t) made].startBar + 1) + U8("\xe2\x80\x93") + juce::String(pl.sections[(size_t) made].endBar) : juce::String();
                ed.toast((copy ? U8("A copy of ") : juce::String()) + name + (copy ? U8(" is now at ") : U8(" moved to ")) + where + U8(", with its music. Cmd+Z to undo."), 5);
            }
            repaint(); return;
        }
        if (dragEdge >= 0 && ghostBar > 0) {
            const int i = dragEdge, bar = ghostBar; const bool onlyEdge = e.mods.isAltDown();
            proc.edit(onlyEdge ? "Move a section edge" : "Section length", [i, bar, onlyEdge] (Doc& d) {
                auto& v = d.plan.sections;
                if (i + 1 >= (int) v.size()) {   // the last section: its end (1.28: past the song's end, the song grows)
                    if (i >= (int) v.size()) return;
                    const int b = std::max(v[(size_t) i].startBar + 1, bar);
                    if (!onlyEdge && b < v[(size_t) i].endBar) { tl::resizeSection(d, i, b - v[(size_t) i].startBar); return; }   // 1.41: shorter: its last bars go
                    if (b > d.song.bars) { d.song.bars = b; analyse(d.song); d.expr.fit(d.song.length()); }
                    if (d.plan.openEnd || b >= d.song.bars) v[(size_t) i].endBar = std::min(b, d.song.bars);
                    fitSections(d.plan, d.song);
                    return;
                }
                if (!onlyEdge) {   // 1.41: longer or shorter, and the score with it (the sections after move, with their music)
                    const int b = std::max(v[(size_t) i].startBar + 1, bar);
                    tl::resizeSection(d, i, b - v[(size_t) i].startBar);
                    return;
                }
                const int lo = v[(size_t) i].startBar + 1, hi = v[(size_t) i + 1].endBar - 1;   // Option-drag: only the line between the two moves
                const int b = juce::jlimit(lo, hi, bar);
                v[(size_t) i].endBar = b; v[(size_t) i + 1].startBar = b;
            });
        } else if (dragEdge >= 0) {   // a click on the edge without dragging: what's under it (the block, the transition diamond)
            dragEdge = -1;
            clickHits(e);
        } else if (dragBars && e.getDistanceFromDragStart() < 4) {
            ed.clearSelection();
            const auto& sg = proc.doc().song;
            ed.moveTo(sg.barStart(sg.barAt(std::max(0.0, tm.beatAt(e.position.x)) + 1e-6)));   // 1.25: the bar you clicked, from its start
        }
        dragEdge = -1; ghostBar = -1; dragBars = false; cardDrag = false;
        repaint();
    }
    float cardScroll = 0, cardScrollMax = 0;   // 1.15
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
        if (sel.part >= 0 && card.contains(e.position) && cardScrollMax > 0) { cardScroll = juce::jlimit(0.0f, cardScrollMax, cardScroll - w.deltaY * 220.0f); repaint(); return; }
        const auto& s = proc.doc().song;
        const auto& plan = proc.doc().plan;
        const int n = (int) plan.sections.size();
        if (e.position.y > HeadY) {   // over the grid: a sideways swipe (or Shift+scroll) moves through the sections
            wheelAcc += (std::abs(w.deltaX) > std::abs(w.deltaY) || e.mods.isShiftDown()) ? (w.deltaX != 0 ? w.deltaX : w.deltaY) : 0;
            while (wheelAcc > 0.25f) { colStart = std::max(0, colStart - 1); wheelAcc -= 0.25f; }
            while (wheelAcc < -0.25f) { colStart = std::min(std::max(0, n - 1), colStart + 1); wheelAcc += 0.25f; }
            repaint(); return;
        }
        // over the timeline: scroll, Cmd+scroll or a pinch zooms; zoomed all the way out, scrolling zooms in first
        if (e.mods.isCommandDown()) tl::zoom(tm, s, w.deltaY > 0 ? 1 / 1.2 : 1.2, tm.beatAt(e.position.x));
        else {
            if (tm.len >= s.length() - 1e-6) tl::zoom(tm, s, 0.5, tm.beatAt(e.position.x));
            tl::scroll(tm, s, -(w.deltaX != 0 ? w.deltaX : w.deltaY) * tm.len * 0.4);
        }
        syncColumns();
        repaint();
    }
    void mouseMagnify(const juce::MouseEvent& e, float scale) override { tl::zoom(tm, proc.doc().song, 1.0 / scale, tm.beatAt(e.position.x)); syncColumns(); repaint(); }
    // the columns show the first section in the timeline's view
    void syncColumns() {
        const auto& d = proc.doc();
        const int si = sectionAt(d.plan, d.song.barAt(std::max(0.0, tm.start + tm.len * 0.05)));
        if (si >= 0) { colStart = si; shownCol = si; }
    }
    void mouseMove(const juce::MouseEvent& e) override {
        View::mouseMove(e);
        bool onEdge = false; for (auto& [r, i] : edges) onEdge |= r.contains(e.position);
        setMouseCursor(onEdge ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
    }

private:
    TimeMap tm;
    ZoomPill hZoom {false};   // 1.3: Sonotation's zoom
    struct { int part = -1, section = -1; } sel;   // part 100 + k: a percussion instrument beyond the orchestra's (percCatalog)
    int rowPage = 0;   // 1.4.7: 0 the orchestra (1.48: with the bass winds), 1 and 2 the percussion beyond it
    // the bass winds first, then the percussion A to Z
    static std::vector<int> moreOrder() {
        std::vector<int> v; const auto& cat = percCatalog();
        std::vector<int> p;   // 1.48: the bass winds are on the orchestra page now, below the bassoons
        for (size_t k = 0; k < cat.size(); ++k) if (!percIsWind((int) k)) p.push_back((int) k);
        std::sort(p.begin(), p.end(), [&cat] (int a, int b) { return juce::String(cat[(size_t) a].name).compareIgnoreCase(cat[(size_t) b].name) < 0; });
        v.insert(v.end(), p.begin(), p.end());
        return v;
    }
    // 1.69.5: the orchestra page's rows in the order of Backstage (keys and harp, strings, brass, woodwinds, the choir,
    // the percussion A to Z): one order everywhere
    std::vector<int> mainRows() const {
        const auto& d = proc.doc();
        std::vector<int> v;
        for (int o : outputOrder(d)) if (o < kParts) { const int p = d.outputs[(size_t) o].part; if (p >= 0 && p < kParts && !partDuplicate(p) && std::find(v.begin(), v.end(), p) == v.end()) v.push_back(p); }
        for (int p = 0; p < kParts; ++p) if (!partDuplicate(p) && std::find(v.begin(), v.end(), p) == v.end()) v.push_back(p);   // an instrument no output plays
        return v;
    }
    int percNotesIn(int k, int si) const {
        const auto& A = proc.arrangement(); const auto& d = proc.doc();
        if (k < 0 || (size_t) k >= A.perc.size() || si < 0 || si >= (int) d.plan.sections.size()) return 0;
        const double a = d.song.barStart(d.plan.sections[(size_t) si].startBar), b = d.song.barStart(d.plan.sections[(size_t) si].endBar);
        int n = 0; for (auto& x : A.perc[(size_t) k]) n += x.start >= a - 1e-6 && x.start < b - 1e-6;
        return n;
    }
    template <typename F> void setPerc(int si, int k, F f) {
        proc.edit(juce::String(percCatalog()[(size_t) k].name) + " in " + (si == -2 ? juce::String("LIVE") : s8(proc.doc().plan.sections[(size_t) si].name)), [=] (Doc& d) {
            Section* sec = si == -2 ? &d.plan.live : si >= 0 && si < (int) d.plan.sections.size() ? &d.plan.sections[(size_t) si] : nullptr;
            if (sec == nullptr) return;
            PercCell c = sec->percCells.count(k) ? sec->percCells[k] : PercCell {};
            f(c);
            if (c == PercCell {}) sec->percCells.erase(k); else sec->percCells[k] = c;
            if (si == -2) d.plan.liveFollow = -1; else if (d.plan.liveFollow == -1) d.plan.liveFollow = -2;
        });
    }
    static juce::String percTagText(const PercChoice& c) { return c.state == 0 ? juce::String("Rest") : c.state == 1 ? juce::String(figureName(c.figure)) : juce::String("Auto"); }
    void paintMoreRows(juce::Graphics& g, int cols, float cw, int n) {
        const auto order = moreOrder();
        const Plan lp = livePlan(proc.doc().plan, proc.doc().song);
        for (int r = 0; r < kParts; ++r) {
            const int idx = (rowPage - 1) * kParts + r;
            if (idx >= (int) order.size()) break;
            paintPercRow(g, order[(size_t) idx], r, cols, cw, n, lp);
        }
    }
    void paintPercRow(juce::Graphics& g, int k, int r, int cols, float cw, int n, const Plan& lp) {   // 1.48: one row of the percussion beyond the orchestra (or a bass wind)
        const auto& d = proc.doc(); const auto& plan = d.plan; const auto& cat = percCatalog();
        auto colX = [&] (int c) { return X0 + c * (cw + 8); };   // c = 0 is LIVE (as in paint)
        {
            const float y = rowTop(r);
            const bool hasOut = percOutput(d, k) >= 0;
            g.setColour(juce::Colour(cat[(size_t) k].colour)); g.fillEllipse(NameX + 2, y + RowH / 2 - 2.5f, 5, 5);
            g.setColour(hasOut ? juce::Colour(0xffD9CDBF) : dim); g.setFont(ui(10.5f)); tDrawText(g, cat[(size_t) k].name, juce::Rectangle<float>(NameX + 12, y, 84, RowH), juce::Justification::centredLeft, true);
            if (!hasOut) { g.setColour(dim); g.setFont(ui(9.0f)); tDrawText(g, "no output", juce::Rectangle<float>(NameX + 84, y, 42, RowH), juce::Justification::centredRight); }
            {   // LIVE
                const PercChoice c = percChoice(lp, 0, k);
                auto rr = juce::Rectangle<float>(colX(0) + 2, y + 0.5f, cw - 4, RowH - 1);
                const juce::String lt = percIsWind(k) ? juce::String(c.state == 1 ? roleName(c.role == Role::Auto ? Role::Bass : c.role) : "Rest") : percTagText(c);   // 1.69.3: as the other woodwinds show it
                cellTag(g, rr, lt, c.state == 1 ? roleColour(percIsWind(k) ? (c.role == Role::Auto ? Role::Bass : c.role) : Role::Rhythm) : dim, sel.part == 100 + k && sel.section == -2, c.state == 1 && !percIsWind(k) ? juce::String(rateName(c.rate)) : juce::String());
                if (plan.live.percCells.count(k)) dot(g, {rr.getRight() - 4, rr.getY() + 4}, 2.5f, midi, 0);
                if (sel.part == 100 + k && sel.section == -2) { g.setColour(text); g.drawRoundedRectangle(rr.expanded(1.5f), 4, 1.6f); }
                hit(rr, [this, k] { sel = {100 + k, -2}; }, juce::String(cat[(size_t) k].name) + U8(" live: what it plays with your keyboard"));
            }
            for (int c = 0; c < cols && colStart + c < n; ++c) {
                const int si = colStart + c;
                const PercChoice ch = percChoice(plan, si, k);
                const int notes = percNotesIn(k, si);
                auto rr = juce::Rectangle<float>(colX(c + 1) + 2, y + 0.5f, cw - 4, RowH - 1);
                juce::String t = ch.state >= 0 ? percTagText(ch) : notes > 0 ? juce::String("Batuta") : juce::String("Auto");
                const Role wRole = ch.state == 1 && ch.role != Role::Auto ? ch.role : Role::Bass;
                if (percIsWind(k)) t = ch.state == 1 || (ch.state < 0 && notes > 0) ? juce::String(roleName(wRole)) : juce::String("Rest");   // 1.69.3: as the other woodwinds show it (Bass when it plays, Rest when not)
                juce::String right = ch.state == 1 && !percIsWind(k) ? juce::String(rateName(ch.rate)) : notes > 0 && !percIsWind(k) ? juce::String(notes) + " notes" : juce::String();
                if (percIsWind(k) && t != "Rest") { if (ch.state == 1 && ch.figure != Figure::Sustain && ch.figure != Figure::Line && ch.figure != Figure::Pulse) right = juce::String(figureName(ch.figure)).toLowerCase(); if (ch.octave != 0) right << (right.isEmpty() ? "" : " ") << (ch.octave > 0 ? "8va" : "8vb"); }
                const juce::Colour col = percIsWind(k) ? (t != "Rest" ? roleColour(wRole) : dim) : ch.state == 1 || notes > 0 ? roleColour(Role::Rhythm) : dim;
                if (t == "Auto") { if (isHover(rr)) { g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.3f)); g.drawRoundedRectangle(rr.reduced(0.5f), 4, 1); g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f)); tDrawText(g, "Auto", rr.reduced(8, 0), juce::Justification::centredLeft); } }   // 1.70: Auto and silent: an empty cell, as a rest
                else cellTag(g, rr, t, col, sel.part == 100 + k && sel.section == si, right);
                if (plan.sections[(size_t) si].percCells.count(k)) dot(g, {rr.getRight() - 4, rr.getY() + 4}, 2.5f, midi, 0);
                if (sel.part == 100 + k && sel.section == si) { g.setColour(text); g.drawRoundedRectangle(rr.expanded(1.5f), 4, 1.6f); }
                hit(rr, [this, k, si] { sel = {100 + k, si}; ed.selectedSection = si; }, juce::String(cat[(size_t) k].name) + " in " + s8(plan.sections[(size_t) si].name) + U8(": Auto (the idea, or Batuta picks), plays what you choose, or rests"));
            }
        }
    }
    void paintPercCard(juce::Graphics& g, int cols, float cw) {
        if (typo::on) typo::frame(this);   // a card over the grid
        juce::ignoreUnused(cw);
        const auto& d = proc.doc(); const auto& cat = percCatalog();
        const int k = sel.part - 100, si = sel.section;
        if (k < 0 || k >= (int) cat.size()) return;
        const bool isLive = si == -2;
        cardHits = hits.size();
        const Section& sec = isLive ? d.plan.live : d.plan.sections[(size_t) si];
        const PercCell u = sec.percCells.count(k) ? sec.percCells.at(k) : PercCell {};
        const PercChoice ch = isLive ? percChoice(livePlan(d.plan, d.song), 0, k) : percChoice(d.plan, si, k);
        const bool tuned = cat[(size_t) k].tuned;
        const float CW = 620, CH = percIsWind(k) ? 540.0f : tuned ? 470.0f : 330.0f;   // 1.16: a tuned one has a melodic card (more to choose); 1.69.3: a bass woodwind, a woodwind's card
        const int col = isLive ? -1 : si - colStart;
        const bool left = col + 1 >= (cols + 1) / 2;
        float cy = std::max(8.0f, std::min(300.0f, (float) getHeight() - 8 - CH));
        // 1.69.8: the card keeps the top it opened with while it shows the same player and section: it used to follow its
        // height, so Rest (which hides the countermelody's row) slid the whole card down and the next click hit another
        // button. A card that grows past the bottom scrolls, as before
        { const int forWhat = sel.part * 1000 + sel.section; if (secCardTopFor == forWhat && secCardTop >= 0) cy = secCardTop; else { secCardTop = cy; secCardTopFor = forWhat; } }
        card = left ? juce::Rectangle<float>(X0, cy, CW, CH) : juce::Rectangle<float>(X0 + XW - CW, cy, CW, CH);
        if (stageMode) card = placeCard(CW, CH);
        card = card.translated(cardMove.x, cardMove.y);
        juce::DropShadow(juce::Colours::black.withAlpha(0.65f), 40, {0, 16}).drawForRectangle(g, card.toNearestInt());
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2E1B11).withAlpha(0.88f), 0, card.getY(), juce::Colour(0xff180D08).withAlpha(0.90f), 0, card.getBottom(), false));
        g.fillRoundedRectangle(card, 3);
        g.setColour(juce::Colours::white.withAlpha(0.15f)); g.drawRoundedRectangle(card.reduced(0.5f), 3, 1);
        if (stageMode) {   // a thin line from the card to the chair
            const auto edge = juce::Point<float>(anchor.x < card.getX() ? card.getX() : card.getRight(), juce::jlimit(card.getY() + 20, card.getBottom() - 20, anchor.y));
            g.setColour(juce::Colours::white.withAlpha(0.35f)); g.drawLine({anchor, edge}, 1.0f);
            g.drawEllipse(juce::Rectangle<float>(14, 14).withCentre(anchor), 1.2f);
        }
        const float L = card.getX() + 22; float y = card.getY() + 16;
        dot(g, {L + 5, y + 11}, 5.5f, juce::Colour(cat[(size_t) k].colour), 0.8f);
        label(g, juce::String(cat[(size_t) k].name) + U8(" \xc2\xb7 ") + s8(sec.name), {L + 18, y, 360, 22}, 15, text, juce::Justification::centredLeft, Weight::Semibold);
        label(g, isLive ? juce::String("what you play live") : U8("bars ") + juce::String(sec.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sec.endBar), {L + 18 + 260, y, 240, 22}, 11, dim);
        auto x = juce::Rectangle<float>(card.getRight() - 36, y, 22, 22);
        g.setColour(dim); g.setFont(ui(16)); tDrawText(g, U8("\xc3\x97"), x, juce::Justification::centred); hit(x, [this] { sel = {-1, -1}; });
        if (!percIsWind(k)) {   // 1.23: its bars close up, as the orchestra's drums have (a step per sound; a tuned one, its notes)
            auto cu = juce::Rectangle<float>(card.getRight() - 150, y, 104, 22);
            const int target = isLive ? juce::jlimit(0, std::max(0, (int) d.plan.sections.size() - 1), ed.selectedSection) : si;
            chip(g, cu, U8("Close-up \xe2\x86\x92"), ChipStyle::On, isHover(cu), 9, 8.0f);
            hit(cu, [this, k, target] { sel = {-1, -1}; ed.showCloseUp(kPercMixBase + k, closeUpBar(target)); }, "Open this instrument's bars close up");
        }
        y += 34;
        auto row = [&] (const char* title, const juce::StringArray& items, int current, std::function<void(int)> pickFn) {
            sectionTitle(g, title, {L, y, 200, 14}); y += 18;
            float xx = L;
            for (int i = 0; i < items.size(); ++i) {
                const float w = textWidth(ui(11.5f, Weight::Medium), items[i]) + 22;
                if (xx + w > card.getRight() - 20) { xx = L; y += 28; }
                auto r = juce::Rectangle<float>(xx, y, w, 24);
                const bool on = i == current;
                chip(g, r, "", on ? ChipStyle::On : ChipStyle::Off, isHover(r), 3);
                g.setColour(on ? juce::Colour(0xff1D140C) : juce::Colour(0xffEDE2D8)); g.setFont(ui(11.5f, Weight::Medium)); tDrawText(g, items[i], r, juce::Justification::centred);
                hit(r, [pickFn, i] { pickFn(i); });
                xx += w + 6;
            }
            y += 34;
        };
        const bool wind = percIsWind(k);
        if (wind) {   // 1.69.3: a bass woodwind's card, as the other woodwinds have: its role, what it plays, how fast, its octave, how loud
            row("Here", {"Auto (when the idea names it)", "Plays", "Rests"}, u.mode, [this, si, k] (int i) { setPerc(si, k, [i] (PercCell& c) { c.mode = i; }); });
            static const Role rr[] = {Role::Bass, Role::Harmony, Role::Pad, Role::Melody, Role::Counter, Role::Rhythm};
            juce::StringArray rn {"Auto"}; int rcur = 0;
            for (int i = 0; i < 6; ++i) { rn.add(roleName(rr[i])); if (u.role == rr[i]) rcur = i + 1; }
            row("Role", rn, rcur, [this, si, k] (int i) { setPerc(si, k, [i] (PercCell& c) { c.role = i == 0 ? Role::Auto : rr[i - 1]; if (c.mode == 0) c.mode = 1; }); });
            static const Figure wf[] = {Figure::Sustain, Figure::Line, Figure::Pulse, Figure::Ostinato, Figure::Hits, Figure::ArpUp, Figure::ArpDown, Figure::ArpUpDown, Figure::Broken, Figure::Alberti, Figure::Swell, Figure::Tremolo};
            juce::StringArray wn {"Auto"}; int wcur = 0;
            for (int i = 0; i < 12; ++i) { wn.add(wf[i] == Figure::Sustain ? juce::String("Held") : juce::String(figureName(wf[i]))); if (u.figure == wf[i]) wcur = i + 1; }
            row("Plays", wn, wcur, [this, si, k] (int i) { setPerc(si, k, [i] (PercCell& c) { c.figure = i == 0 ? Figure::Auto : wf[i - 1]; if (c.mode == 0) c.mode = 1; }); });
            static const Rate wr[] = {Rate::Quarter, Rate::Eighth, Rate::EighthTriplet, Rate::Sixteenth, Rate::ThirtySecond};
            juce::StringArray rtn {"Auto"}; int rtc = 0;
            for (int i = 0; i < 5; ++i) { rtn.add(rateName(wr[i])); if (u.rate == wr[i]) rtc = i + 1; }
            row("Speed", rtn, rtc, [this, si, k] (int i) { setPerc(si, k, [i] (PercCell& c) { c.rate = i == 0 ? Rate::Auto : wr[i - 1]; if (c.mode == 0) c.mode = 1; }); });
            row("Octave", {"8vb", "Normal", "8va"}, juce::jlimit(-1, 1, u.octave) + 1, [this, si, k] (int i) { setPerc(si, k, [i] (PercCell& c) { c.octave = i - 1; if (c.mode == 0) c.mode = 1; }); });
        } else
        row("Here", {"Auto (the idea, or Batuta picks)", "Plays", "Rests"}, u.mode, [this, si, k] (int i) { setPerc(si, k, [i] (PercCell& c) { c.mode = i; }); });
        if (!wind) {
            static const Figure ff[] = {Figure::Line, Figure::Sustain, Figure::ArpUp, Figure::ArpDown, Figure::ArpUpDown, Figure::ArpDownUp, Figure::ArpRandom, Figure::Broken, Figure::Alberti,
                                        Figure::Pulse, Figure::Ostinato, Figure::Hits, Figure::Tremolo, Figure::Swell};
            juce::StringArray fn {"Auto"}; std::vector<Figure> fv; int fcur = 0;
            for (Figure f : ff) {
                if (!tuned && (f == Figure::Line || isArpFigure(f) || f == Figure::Sustain || f == Figure::Broken || f == Figure::Alberti)) continue;
                fv.push_back(f);
                fn.add(f == Figure::Tremolo ? juce::String("Roll") : f == Figure::Swell ? juce::String("Crescendo roll") : f == Figure::Sustain ? juce::String("Held chord") : f == Figure::Line ? juce::String("The tune") : juce::String(figureName(f)));
                if (u.figure == f) fcur = (int) fv.size();
            }
            row("Plays", fn, fcur, [this, si, k, fv] (int i) { setPerc(si, k, [i, fv] (PercCell& c) { c.figure = i == 0 ? Figure::Auto : fv[(size_t) i - 1]; if (c.mode == 0) c.mode = 1; }); });
            static const Rate rv[] = {Rate::Quarter, Rate::Eighth, Rate::EighthTriplet, Rate::Sixteenth, Rate::SixteenthTriplet, Rate::ThirtySecond};
            juce::StringArray rn {"Auto"}; int rcur = 0;
            for (size_t i = 0; i < std::size(rv); ++i) { rn.add(rateName(rv[i])); if (u.rate == rv[i]) rcur = (int) i + 1; }
            row("How fast", rn, rcur, [this, si, k] (int i) { setPerc(si, k, [i] (PercCell& c) { c.rate = i == 0 ? Rate::Auto : rv[(size_t) i - 1]; if (c.mode == 0) c.mode = 1; }); });
        }
        if (tuned && !wind) row("Octave", {"15mb", "8vb", "Normal", "8va", "15ma"}, u.octave + 2, [this, si, k] (int i) { setPerc(si, k, [i] (PercCell& c) { c.octave = i - 2; if (c.mode == 0) c.mode = 1; }); });   // 1.16
        row("Level", {"Auto", "p", "mp", "mf", "f", "ff"}, u.level + 1, [this, si, k] (int i) { setPerc(si, k, [i] (PercCell& c) { c.level = i - 1; }); });
        // what it does here, and why
        juce::String what;
        if (ch.state == 0) what = "It rests here.";
        else if (ch.state == 1) what = (ch.yours ? juce::String("You chose: ") : juce::String("The idea has it: ")) + figureName(ch.figure) + " in " + rateName(ch.rate) + ".";
        else {
            juce::String w2; for (auto& wy : proc.arrangement().percWhy) if (wy.perc == k && wy.section == si) { w2 = s8(wy.what); break; }
            what = w2.isNotEmpty() ? U8("Batuta picked it here: ") + w2 + "." : (sectionChoosesPerc(d.plan, si) ? juce::String("The idea (or you) chose other percussion here: this one stays out.") : juce::String("Batuta didn't pick it here: it chooses a few percussion instruments per section."));
        }
        if (wind) {   // 1.69.3: in a woodwind's words: its role, what it plays
            const bool contra = std::string(cat[(size_t) k].id) == "contrabassoon";
            const Role r = ch.role == Role::Auto ? Role::Bass : ch.role;
            what = ch.state == 0 ? juce::String("It rests here.")
                 : ch.state == 1 ? (ch.yours ? juce::String("You chose: ") : juce::String("The idea has it: ")) + juce::String(roleName(r)).toLowerCase()
                                   + (r == Role::Bass ? juce::String(ch.figure == Figure::Sustain ? ", holding the bass notes long" : ", doubling the bass line") + (contra && ch.octave == 0 ? " an octave down" : "")
                                                      : juce::String(", written as the ") + (contra ? "bassoon" : "clarinet") + " would play it, an octave lower") + "."
                 : (percNotesIn(k, si) > 0 ? juce::String("Batuta has it double the bass line here (Batuta's own percussion is on).") : juce::String("It rests here: it plays when the idea names it, or when you choose Plays."));
        }
        if (percOutput(d, k) < 0) what << U8(" It has no output: Backstage \xe2\x80\xba + Add.");
        bodyText(g, what, {L, y, CW - 44, 40}, 11.5f, muted);
        if (!isLive && !wind) {   // 1.4.9: Batuta keeps what it picked here (editing the idea doesn't bring in other percussion): pick again
            auto pr = juce::Rectangle<float>(L, card.getBottom() - 46, 300, 28);
            chip(g, pr, U8("Batuta picks this section's percussion again"), ChipStyle::Off, isHover(pr), 8, 7.0f);
            hit(pr, [this, si] { proc.edit("Pick the percussion again", [si] (Doc& dd) { if (si >= 0 && si < (int) dd.plan.sections.size()) { dd.plan.sections[(size_t) si].percKept = false; dd.plan.sections[(size_t) si].percPicked.clear(); } });
                                 ed.toast(U8("Batuta picked this section's percussion again, for the idea as it is now. Cmd+Z goes back."), 6); },
                "Batuta keeps the percussion it picked in a section, so changing the idea doesn't bring in other instruments. This picks again for the idea as it is now.");
        }
    }
    juce::Rectangle<float> card;
    std::vector<std::pair<juce::Rectangle<float>, int>> edges, blocks;
    int moveArm = -1, moveTarget = -1; bool moveActive = false; float moveGrab = 0, moveX = 0;   // 1.26: a section dragged along the timeline
    int colStart = 0, dragEdge = -1, ghostBar = -1, barAnchor = 0;
    int followedSection = -1, shownCol = -1; float wheelAcc = 0;
    bool dragBars = false, cardDrag = false;
    juce::Point<float> cardMove, cardMoveAtDown;
    size_t cardHits = 0;

    double barFloat(double beat) const {
        const auto& s = proc.doc().song;
        const int b = s.barAt(std::max(0.0, beat));
        return b + (beat - s.barStart(b)) / s.barLen(b);
    }
    template <typename F> void setCell(int si, int p, F f) {
        if (si == -2 && proc.doc().plan.liveTarget == 1) { ed.oneLineTab = 2; ed.toast("Live plays the whole idea while you're here; leaving Sections, your keyboard plays one line again."); }   // 1.69.1; 1.71.2: and back to One line when you leave
        if (si == -2 && proc.doc().plan.liveTarget == 3) ed.toast("Live plays one instrument only (Live menu > One instrument): choose the keyboard in two to hear this.");
        proc.edit(juce::String(part(p).name) + " in " + (si == -2 ? juce::String("LIVE") : s8(proc.doc().plan.sections[(size_t) si].name)), [=] (Doc& d) {
            // 1.4.6: live plays what you just changed: the LIVE column, or the sections (the one at the cursor)
            if (si == -2) { f(d.plan.live.cells[(size_t) p]); d.plan.liveFollow = -1; if (d.plan.liveTarget == 1) d.plan.liveTarget = 2; }   // 1.69.1: a card you change in LIVE is heard (live was playing only the line you recorded into: your snare, 25 Nov 10:34)
            else if (si >= 0 && si < (int) d.plan.sections.size()) {
                auto& sc = d.plan.sections[(size_t) si];
                const Role before = sc.cells[(size_t) p].role;
                f(sc.cells[(size_t) p]); if (d.plan.liveFollow == -1) d.plan.liveFollow = -2;
                // 1.86.2: a new job for it here: the bars you had emptied or rewritten in its close-up for the old job go, so the new
                // one is heard (your report of 10:58: the contrabass made Harmony stayed silent, its bars emptied before)
                if (sc.cells[(size_t) p].role != before && sc.cells[(size_t) p].role != Role::Rest)
                    d.plan.edits.erase(std::remove_if(d.plan.edits.begin(), d.plan.edits.end(), [&] (const BarEdit& e) { return e.part == p && e.bar >= sc.startBar && e.bar < sc.endBar; }), d.plan.edits.end());
            }
            // 1.4.10: you gave a switched-off instrument (OFF) a job: it's on again
            const Cell& c = si == -2 ? d.plan.live.cells[(size_t) p] : d.plan.sections[(size_t) std::max(0, si)].cells[(size_t) p];
            if (p >= 0 && p < kParts && !d.plan.partOn[(size_t) p] && c.role != Role::Rest && c.role != Role::Auto && (si == -2 || si < (int) d.plan.sections.size())) {
                d.plan.partOn[(size_t) p] = true; bool all = true; for (bool b : d.plan.partOn) all &= b; d.plan.ensemble = all ? 0 : -1;
            }
        });
    }
    void playHere(float x) {
        const double beat = std::max(0.0, tm.beatAt(x));
        if (proc.hostPlaying()) { ed.toast("The DAW is playing: click in your DAW's ruler to move it."); return; }
        if (proc.previewing()) ed.playFrom(beat); else { proc.cursorBeat = beat; ed.toast("From bar " + juce::String(proc.doc().song.barAt(beat) + 1) + U8(": press Space (or \xe2\x96\xb6) to play.")); }
    }
    void addMenu(juce::Rectangle<float> where) {
        const auto& plan = proc.doc().plan;
        juce::PopupMenu m;
        m.addItem(900, plan.sections.empty() ? juce::String("The first section: 4 bars") : juce::String("A new section: 4 bars, after ") + s8(plan.sections.back().name));
        if (!plan.sections.empty()) m.addSectionHeader("Or a copy of");
        for (size_t i = 0; i < plan.sections.size(); ++i) m.addItem(1 + (int) i, s8(plan.sections[i].name) + U8(" \xc2\xb7 bars ") + juce::String(plan.sections[i].startBar + 1) + U8("\xe2\x80\x93") + juce::String(plan.sections[i].endBar) + U8(" \xc2\xb7 ") + s8(ideaLabel(plan, plan.sections[i])));
        menu(m, where, [this] (int r) {
            if (r <= 0) return;
            int made = -1;
            if (r == 900) {   // a new one: the LIVE column's idea to start with (choose it in Ideas)
                proc.edit("Add a section", [&made] (Doc& d) { made = addNewSection(d, 4, d.plan.live.idea); });
                if (made >= 0) { ed.selectedSection = made; colStart = made; ed.toast(U8("Added ") + s8(proc.doc().plan.sections[(size_t) made].name) + U8(": 4 bars. Choose its idea in Ideas; drag its edge to make it longer.")); }
                return;
            }
            proc.edit("Add a section", [r, &made] (Doc& d) { made = addSectionCopy(d, r - 1); });
            if (made >= 0) { ed.selectedSection = made; colStart = made; ed.toast("Added " + s8(proc.doc().plan.sections[(size_t) made].name) + ": the song is now " + juce::String(proc.doc().song.bars) + " bars. Change its idea in Ideas, or its instruments below."); }
        });
    }
    void duplicate(int i) {
        if (i < 0 || i >= (int) proc.doc().plan.sections.size()) return;
        int made = -1;
        proc.edit("Duplicate section", [i, &made] (Doc& d) { made = duplicateSection(d, i); });
        if (made >= 0) { ed.selectedSection = made; ed.toast("Copied " + s8(proc.doc().plan.sections[(size_t) i].name) + " right after itself."); }
    }
    void liveIdeaMenu(juce::Rectangle<float> where) {
        const auto& plan = proc.doc().plan;
        juce::PopupMenu m; m.addSectionHeader("The LIVE column plays");
        std::map<std::string, juce::PopupMenu> fam;
        // the funnel: what kind, which group, the idea (a lead or percussion goes on top of the idea)
        for (int k : {1, 2, 3, 0}) {
            juce::PopupMenu kindMenu; std::map<std::string, juce::PopupMenu> groups; std::vector<std::string> order;
            for (int i = 0; i < ideaCount(plan); ++i) {
                const auto& id = ideaAt(plan, i); if (ideaKind(id) != k) continue;
                const auto gname = ideaGroup(id); if (!groups.count(gname)) order.push_back(gname);
                groups[gname].addItem(1 + i, s8(id.name), true, plan.live.idea == i || plan.live.lead == i || plan.live.perc == i);
            }
            for (auto& gname : order) kindMenu.addSubMenu(s8(gname), groups[gname]);
            m.addSubMenu(ideaKindName(k), kindMenu);
        }
        if (plan.live.lead >= 0 || plan.live.perc >= 0) m.addSeparator();
        if (plan.live.lead >= 0) m.addItem(-10, "Take off the lead (" + s8(ideaAt(plan, plan.live.lead).name) + ")");
        if (plan.live.perc >= 0) m.addItem(-11, "Take off the percussion (" + s8(ideaAt(plan, plan.live.perc).name) + ")");
        else if (!percussionOff(plan.live)) m.addItem(-12, "Take off the percussion");   // 1.58
        else m.addItem(-13, "Percussion back on");
        if (plan.live.lead >= 0 || plan.live.perc >= 0) m.addItem(-14, "Take off the rhythm (the lead plays alone)");
        if (plan.live.lead < 0 && ideaHasOwnTune(plan, plan.live)) {   // 1.61: a full ensemble: its tune, its rhythm
            m.addItem(-15, plan.live.tuneOff ? "The ensemble's tune back on" : "Take off the ensemble's tune (the rhythm plays alone)");
            m.addItem(-16, plan.live.rhythmOff ? "The ensemble's rhythm back on" : "Take off the ensemble's rhythm (the tune plays alone)");
        }
        (void) fam;
        menu(m, where, [this] (int r) {
            // 1.4.6: changing the LIVE column is what you want to hear live now
            if (r == -10) { proc.edit("LIVE: no lead", [] (Doc& d) { d.plan.live.lead = -1; d.plan.liveFollow = -1; }); return; }
            if (r == -12 || r == -13) { proc.edit(r == -12 ? "LIVE: no percussion" : "LIVE: percussion back", [r] (Doc& d) { setPercussionOff(d.plan.live, r == -12); d.plan.liveFollow = -1; }); return; }
            if (r == -14) { proc.edit("LIVE: no rhythm", [] (Doc& d) { takeOffRhythm(d.plan, d.plan.live); d.plan.liveFollow = -1; }); return; }
            if (r == -15 || r == -16) { proc.edit(r == -15 ? "LIVE: the ensemble's tune" : "LIVE: the ensemble's rhythm", [r] (Doc& d) { auto& sc = d.plan.live;
                if (r == -15) { sc.tuneOff = !sc.tuneOff; if (sc.tuneOff) sc.rhythmOff = false; } else { sc.rhythmOff = !sc.rhythmOff; if (sc.rhythmOff) sc.tuneOff = false; } d.plan.liveFollow = -1; }); return; }
            if (r == -11) { proc.edit("LIVE: no percussion", [] (Doc& d) { d.plan.live.perc = -1; d.plan.liveFollow = -1; }); return; }
            if (r > 0) proc.edit("LIVE idea", [r] (Doc& d) { chooseIdea(d.plan, d.plan.live, r - 1); d.plan.liveFollow = -1; });   // 1.9.4: into its own place
        });
    }
    void checkMenu(juce::Rectangle<float> where) {
        const auto W = proc.warnings();
        if (!findClashes(proc.doc().plan, true).empty()) {   // 1.2: instruments asked for two parts: the orchestrator's check first
            juce::PopupMenu c; c.addItem(1, U8("Instruments asked to play two parts at once: see the fixes\xe2\x80\xa6"));
            if (!W.empty()) c.addItem(2, "The other checks (" + juce::String((int) W.size()) + U8(")\xe2\x80\xa6"));
            menu(c, where, [this, where] (int r) { if (r == 1) ed.showOverlay(makeClashCard(ed)); else if (r == 2) checkList(where); });
            return;
        }
        checkList(where);
    }
    void checkList(juce::Rectangle<float> where) {
        const auto W = proc.warnings();
        juce::PopupMenu m;
        if (W.empty()) {   // 1.9: said, not a menu with nothing to click
            ed.toast(proc.doc().plan.sections.empty() ? juce::String("Nothing to check yet: add a section first (+ in the bottom bar).")
                                                      : juce::String("Nothing to mention: the tune is clear, ranges are comfortable, the low chords are open."), 5);
            return;
        }
        m.addSectionHeader("Click one to fix it (Cmd+Z undoes)");
        for (size_t i = 0; i < W.size(); ++i) {
            const auto& w = W[i];
            const juce::String fix = w.octave != 0 && w.part >= 0 ? U8("  \xe2\x86\x92 ") + juce::String(part(w.part).name) + (w.octave > 0 ? " an octave up" : " an octave down") : juce::String(U8("  (no simple fix)"));
            m.addItem(1 + (int) i, s8(w.text) + fix, w.octave != 0);
        }
        menu(m, where, [this, W] (int r) {
            if (r <= 0 || r > (int) W.size()) return;
            const Warning w = W[(size_t) r - 1];
            proc.edit("Fix: " + s8(w.text), [w] (Doc& d) { applyWarningFix(d.plan, w); });
            ed.selectedSection = w.section;
        });
    }
    void liveMenu(juce::Rectangle<float> where) {
        // 1.70: a short list of topics, A to Z; each opens its own options; what is on now in amber on the right
        // (every option and every item number is the same as before)
        const auto& plan = proc.doc().plan;
        juce::PopupMenu m;
        m.addSectionHeader("Live: your keyboard");
        auto topic = [&] (const juce::String& name, juce::PopupMenu sub, const juce::String& now) {
            juce::PopupMenu::Item it(name); it.subMenu = std::make_unique<juce::PopupMenu>(std::move(sub)); it.shortcutKeyDescription = now; m.addItem(std::move(it));
        };
        {
            juce::PopupMenu x; x.addSectionHeader("A new chord in a figure");
            x.addItem(9000, U8("On the figure's next note (next 8th, next 16th\xe2\x80\xa6)"), true, plan.liveTiming == 0);
            x.addItem(9001, "The moment I play it", true, plan.liveTiming == 1);
            topic("Chord changes in figures", std::move(x), plan.liveTiming == 0 ? "On the beat" : "At once");
        }
        {
            juce::PopupMenu x; x.addSectionHeader("Let go of your chord's lowest note, strike it again hard");
            x.addItem(9100, "Off", true, plan.crashHit == 0);
            for (int v : {80, 90, 100, 110, 120}) x.addItem(9100 + v, "Velocity " + juce::String(v) + " or harder", true, plan.crashHit == v);
            topic("Cymbal crash", std::move(x), plan.crashHit > 0 ? "Velocity " + juce::String(plan.crashHit) : juce::String("Off"));
        }
        {   // 1.68: effects on keys
            juce::PopupMenu x; x.addSectionHeader("Effects on keys");
            x.addItem(9599, "Off", true, plan.fxKeys < 0);
            const auto& en = effectNames();
            for (int lo : {12, 24, 36, 96, 108}) {
                juce::String what; for (size_t i = 0; i < 3 && i < en.size(); ++i) what << noteNameLogic(lo + (int) i) << " " << s8(en[i]).toLowerCase() << ", ";
                x.addItem(9600 + lo, noteNameLogic(lo) + U8(" \xe2\x80\x93 ") + noteNameLogic(lo + 11) + "  (" + what + U8("\xe2\x80\xa6)"), true, plan.fxKeys == lo);
            }
            topic("Effects on keys", std::move(x), plan.fxKeys < 0 ? juce::String("Off") : noteNameLogic(plan.fxKeys) + U8("\xe2\x80\x93") + noteNameLogic(plan.fxKeys + 11));
        }
        {
            juce::PopupMenu x; x.addSectionHeader("Your keyboard plays with");
            x.addItem(5, "The section at the cursor (where you stand)", true, proc.liveChoice.load() == -2);
            x.addItem(1, "LIVE: the idea you pressed PLAY IT on", true, proc.liveChoice.load() == -1);
            for (size_t i = 0; i < plan.sections.size(); ++i) x.addItem(10 + (int) i, "Section " + s8(plan.sections[i].name), true, proc.liveChoice.load() == (int) i);
            x.addSectionHeader("While the DAW plays");
            x.addItem(2, "Follow the song (the section under the playhead)", true, plan.liveFollowsSong && proc.liveChoice.load() != -1);
            x.addItem(3, "Stay on my choice", true, !plan.liveFollowsSong);
            const int ch = proc.liveChoice.load();
            topic("Keyboard follows", std::move(x), ch == -2 ? juce::String("Cursor") : ch == -1 ? juce::String("LIVE") : ch >= 0 && ch < (int) plan.sections.size() ? s8(plan.sections[(size_t) ch].name) : juce::String());
        }
        {
            juce::PopupMenu x; x.addSectionHeader("Latch");
            x.addItem(9300, "On: the chord plays until your next one", true, plan.liveLatch);
            topic("Latch", std::move(x), plan.liveLatch ? "On" : "Off");
        }
        {   // 1.38: the wheel, and the controller its dynamics go out as
            juce::PopupMenu x; x.addSectionHeader("The mod wheel (or pedal) does");
            x.addItem(50, "Dynamics: softer and louder", true, plan.liveWheel == 0);
            x.addItem(51, "Build: players join as you push it up", true, plan.liveWheel == 1);
            x.addItem(52, "Both: players join and get louder", true, plan.liveWheel == 2);
            x.addSectionHeader("It goes out as");
            x.addItem(53, "CC1, dynamics (most libraries)", true, plan.liveWheelCC == 0);
            x.addItem(54, "CC11, expression (volume)", true, plan.liveWheelCC == 1);
            x.addItem(55, "CC1 and CC11", true, plan.liveWheelCC == 2);
            static const char* nm[3] = {"CC1", "CC11", "CC1 + CC11"}; static const char* wn[3] = {"Dynamics", "Build", "Both"};
            topic("Mod wheel", std::move(x), juce::String(wn[juce::jlimit(0, 2, plan.liveWheel)]) + U8(" \xc2\xb7 ") + nm[juce::jlimit(0, 2, plan.liveWheelCC)]);
        }
        {   // 1.69.2: one finger, what it plays, its black keys
            juce::PopupMenu x; x.addSectionHeader("One finger");
            x.addItem(9301, "On: one key plays its chord", true, plan.oneFinger);
            x.addSectionHeader("It plays");
            const char* kinds[5] = {"Triads (C, Dm, Em...)", "7th chords (Cmaj7, Dm7, G7...)", "9th chords (Cmaj9, Dm9, G9...)", "Sus2 (Csus2, Dsus2...)", "Sus4 (Csus4, Dsus4...)"};
            for (int i = 0; i < 5; ++i) x.addItem(9320 + i, kinds[i], true, plan.oneFingerKind == i);
            x.addSectionHeader("Black keys");
            x.addItem(9330, "The major chord on them", true, plan.blackKeys == 0);
            x.addItem(9331, U8("Passing diminished (C\xe2\x99\xaf\xc2\xb0" "7 into Dm)"), true, plan.blackKeys == 1);
            x.addItem(9332, "Secondary dominants (A7 into Dm)", true, plan.blackKeys == 2);
            topic("One finger", std::move(x), plan.oneFinger ? "On" : "Off");
        }
        {
            juce::PopupMenu x; x.addSectionHeader("What you play sounds on");
            x.addItem(60, "The whole orchestra", true, plan.liveTarget == 0);
            x.addItem(61, "The line Sketch draws into", true, plan.liveTarget == 1);
            x.addItem(62, "Keyboard in two (split at " + noteNameLogic(plan.splitLive) + ")", true, plan.liveTarget == 2);
            x.addItem(64, "Smart: follows your hands", true, plan.liveTarget == 4);
            juce::PopupMenu one;
            addInstrumentItems(one, 700, [] (int p) { return !isDrum(p); }, [&] (int p) { return plan.liveTarget == 3 && plan.liveInstrument == p; });
            x.addSubMenu("One instrument, exactly as you play", one, true, juce::Image(), plan.liveTarget == 3);
            const int t = plan.liveTarget;
            topic("Sounds on", std::move(x), t == 0 ? juce::String("Whole orchestra") : t == 1 ? juce::String("One line") : t == 2 ? "Split at " + noteNameLogic(plan.splitLive) : t == 4 ? juce::String("Smart") : juce::String(part(plan.liveInstrument).name));
        }
        {
            juce::PopupMenu x; x.addSectionHeader("Your sustain pedal does (the mod wheel always does dynamics)");
            x.addItem(57, "Dynamics: up soft, down loud", true, plan.pedalUse == 1);
            x.addItem(58, "Sustain for the pianos", true, plan.pedalUse == 2);
            x.addItem(56, "Off", true, plan.pedalUse == 0);
            topic("Sustain pedal", std::move(x), plan.pedalUse == 1 ? "Dynamics" : plan.pedalUse == 2 ? "Piano sustain" : "Off");
        }
        {
            juce::PopupMenu x; x.addSectionHeader("Switch sections with the lowest keys");
            x.addItem(4, "Off", true, plan.switchKeys < 0);
            for (int lo : {12, 24, 36, 48}) x.addItem(100 + lo, noteNameLogic(lo) + U8(" \xe2\x80\x93 ") + noteNameLogic(lo + 11) + "  (" + noteNameLogic(lo) + " = LIVE, " + noteNameLogic(lo + 1) + " = A ...)", true, plan.switchKeys == lo);
            topic("Switch keys", std::move(x), plan.switchKeys < 0 ? juce::String("Off") : noteNameLogic(plan.switchKeys) + U8("\xe2\x80\x93") + noteNameLogic(plan.switchKeys + 11));
        }
        {   // 1.13: your keys in the song's key
            juce::PopupMenu x; x.addSectionHeader("Your keys in the song's key");
            x.addItem(9310, "Off: every key plays itself", true, plan.whiteKeys == 0);
            x.addItem(9311, U8("White keys: C plays the key's 1st note\xe2\x80\xa6"), true, plan.whiteKeys == 1);
            x.addItem(9312, "Nearest note of the key", true, plan.whiteKeys == 2);
            topic("Your keys in the song's key", std::move(x), plan.whiteKeys == 0 ? "Off" : plan.whiteKeys == 1 ? "White keys" : "Nearest");
        }
        menu(m, where, [this] (int r) {
            if (r >= 9100 && r <= 9227) {
                const int v = r - 9100;
                proc.edit("Cymbal crash", [v] (Doc& d) { d.plan.crashHit = v; });
                if (v > 0) ed.toast(U8("Hold a chord, let go of its lowest note and strike it again at velocity ") + juce::String(v) + U8(" or harder: the cymbals crash. Their note is the crash note in Backstage (your drum note, or General MIDI)."), 8);
                return;
            }
            if (r == 9000 || r == 9001) { proc.edit("Live timing", [r] (Doc& d) { d.plan.liveTiming = r - 9000; }); return; }
            if (r == 9300) { proc.edit("Latch", [] (Doc& d) { d.plan.liveLatch = !d.plan.liveLatch; }); ed.toast(proc.doc().plan.liveLatch ? U8("Latch on: let go of a chord and it keeps playing until you play the next one. Your tune still lets go of each note. Switch it off to stop.") : U8("Latch off: the chord stops when you let go."), 7); return; }
            if (r >= 9310 && r <= 9312) {
                proc.edit("Keys in the song's key", [r] (Doc& d) { d.plan.whiteKeys = r - 9310; });
                const int w = r - 9310;
                ed.toast(w == 0 ? U8("Every key plays itself again.")
                       : w == 1 ? U8("White keys: they play the song's key on both sides of the split (C its first note, D its second\xe2\x80\xa6). The black keys play the notes outside the key, for passing notes. It follows the key of each section.")
                                : U8("Nearest: a key outside the song's key plays the nearest note of the key, on both sides of the split. It follows the key of each section."), 9);
                return;
            }
            if (r == 9599) { proc.edit("Effects on keys off", [] (Doc& d) { d.plan.fxKeys = -1; }); return; }
            if (r >= 9600 && r < 9800) {   // 1.68
                const int lo = r - 9600;
                proc.edit("Effects on keys", [lo] (Doc& d) { d.plan.fxKeys = lo; if (d.plan.switchKeys == lo) d.plan.switchKeys = -1; });
                juce::String t; const auto& en = effectNames(); for (size_t i = 0; i < en.size(); ++i) t << noteNameLogic(lo + (int) i) << " " << s8(en[i]).toLowerCase() << (i + 1 < en.size() ? ", " : ".");
                ed.toast(U8("Effects on keys: ") + t + U8(" On the chord you hold (else the song's chord), in the key. They don't play notes of their own."), 12);
                return;
            }
            if (r >= 9320 && r <= 9324) { proc.edit("One finger chords", [r] (Doc& d) { d.plan.oneFingerKind = r - 9320; d.plan.oneFinger = true; }); return; }   // 1.69.2
            if (r >= 9330 && r <= 9332) { proc.edit("One finger black keys", [r] (Doc& d) { d.plan.blackKeys = r - 9330; d.plan.oneFinger = true; }); return; }
            if (r == 9301) { proc.edit("One finger", [] (Doc& d) { d.plan.oneFinger = !d.plan.oneFinger; }); ed.toast(proc.doc().plan.oneFinger ? U8("One finger on: a single key below the split plays the key's chord on it (with the song's scale). Two or more keys play exactly what you hold.") : U8("One finger off."), 7); return; }
            if ((r >= 700 && r < 700 + kParts) || (r >= 60 && r <= 64)) ed.oneLineTab = -1;   // 1.71.2: your own choice stays
            if (r >= 700 && r < 700 + kParts) { const int p = r - 700; proc.edit("Live on one instrument", [p] (Doc& d) { d.plan.liveTarget = 3; d.plan.liveInstrument = p; }); return; }
            if (r >= 60 && r <= 64) { proc.edit("What live plays on", [r] (Doc& d) { d.plan.liveTarget = r - 60; if (r == 64) d.song.recInto = -1; }); return; }
            if (r >= 56 && r <= 58) {
                const int use = r - 56;
                proc.edit("Sustain pedal", [use] (Doc& d) { d.plan.pedalUse = use; });
                if (use == 1) ed.toast(U8("Your sustain pedal shapes the dynamics, with the mod wheel: whichever you move last. Up is soft, down is loud (a continuous, half-pedal pedal)."), 8);
                if (use == 2) ed.toast(U8("Your sustain pedal is the pianos' sustain pedal now. The mod wheel still does the dynamics."), 6);
                return;
            }
            if (r >= 53 && r <= 55) {
                const int v = r - 53;
                proc.edit("Live wheel controller", [v] (Doc& d) { d.plan.liveWheelCC = v; d.expr.ccMode = v; });   // 1.54: one choice (the curves too)
                ed.toast(v == 0 ? U8("Live, your mod wheel's dynamics go out as CC1 (dynamics), with CC11 full.") : v == 1 ? U8("Live, your mod wheel's dynamics go out as CC11 (expression); CC1 stays where the part starts.") : U8("Live, your mod wheel's dynamics go out as both CC1 and CC11."), 6);
                return;
            }
            if (r >= 50 && r <= 52) {
                proc.edit("Live mod wheel", [r] (Doc& d) { d.plan.liveWheel = r - 50; });
                if (r > 50) ed.toast(U8("Wheel down: the tune, bass and chords. Pushing it up brings in pads, woodwinds, the second voice, horns, brass, colours and timpani, and the figures get busier."), 7);
                return;
            }
            if (r == 1) proc.edit("Live follows LIVE", [] (Doc& d) { d.plan.liveFollow = -1; });
            if (r == 5) proc.edit("Live follows the cursor", [] (Doc& d) { d.plan.liveFollow = -2; });
            if (r >= 10 && r < 100) proc.edit("Live follows a section", [r] (Doc& d) { d.plan.liveFollow = r - 10; });
            if (r == 2 || r == 3) proc.edit("Live while the DAW plays", [r] (Doc& d) { d.plan.liveFollowsSong = r == 2; if (r == 2 && d.plan.liveFollow == -1) d.plan.liveFollow = -2; });   // 1.9.2: following the song leaves LIVE
            if (r == 4) proc.edit("Switch keys off", [] (Doc& d) { d.plan.switchKeys = -1; });
            if (r >= 100) { proc.edit("Switch keys", [r] (Doc& d) { d.plan.switchKeys = r - 100; if (d.plan.fxKeys == r - 100) d.plan.fxKeys = -1; }); ed.toast(noteNameLogic(r - 100) + " now switches to LIVE, the next keys to A, B, C... They don't play notes."); }
        });
    }
    Art mainArt(int si, int p) const {
        const auto& d = proc.doc();
        const auto& sec = d.plan.sections[(size_t) si];
        const double a = d.song.barStart(sec.startBar), b = d.song.barStart(sec.endBar);
        int count[(size_t) Art::Count] = {};
        for (auto& n : proc.arrangement().parts[(size_t) p]) if (n.start >= a && n.start < b && n.art != Art::Auto) count[(size_t) n.art]++;
        int best = -1, bestN = 0;
        for (int i = 0; i < (int) Art::Count; ++i) if (count[i] > bestN) { bestN = count[i]; best = i; }
        return best < 0 ? Art::Auto : (Art) best;
    }
    juce::String articulationLine(int si, int p) const {
        const auto& d = proc.doc();
        const auto& sec = d.plan.sections[(size_t) si];
        const double a = d.song.barStart(sec.startBar), b = d.song.barStart(sec.endBar);
        int count[(size_t) Art::Count] = {}; int total = 0; bool chosen = false;
        for (auto& n : proc.arrangement().parts[(size_t) p]) if (n.start >= a && n.start < b && n.art != Art::Auto) { count[(size_t) n.art]++; ++total; chosen |= !n.artAuto; }
        if (total == 0) return part(p).family == Family::Percussion || part(p).family == Family::Keys ? "Plain notes: no articulations to switch." : "Nothing to play here.";
        juce::String out = chosen ? "You chose: " : "Batuta chose: ";
        bool first = true;
        for (int i = 0; i < (int) Art::Count; ++i) if (count[i]) { out << (first ? "" : ", ") << juce::String(artName((Art) i)).toLowerCase() << " " << count[i]; first = false; }
        return out + " notes. It switches before each change.";
    }
    juce::String outputLine(int p) const {
        const auto& d = proc.doc();
        for (int o = 0; o < kParts; ++o) if (outputAt(d, o).part == p) {
            const auto* m = proc.map(outputAt(d, o).mapId);
            return "OUTPUT " + s8(outputLabel(d, o)) + U8(" \xc2\xb7 ") + s8(outputAt(d, o).track).toUpperCase() + U8(" \xc2\xb7 ") + (m ? s8(m->library).toUpperCase() : juce::String("PLAIN NOTES"));
        }
        return "NOT ON ANY OUTPUT (SEE OUTPUTS)";
    }
    void rename(int i) {
        ed.askText("Name of the section", s8(proc.doc().plan.sections[(size_t) i].name), [this, i] (const juce::String& t) {
            proc.edit("Rename section", [i, t] (Doc& d) { if (i < (int) d.plan.sections.size()) d.plan.sections[(size_t) i].name = t.toStdString(); });
        });
    }
    void splitAtCursor() {
        const auto& s = proc.doc().song;
        const int bar = s.barAt(std::max(0.0, proc.cursorBeat + 1e-6));
        const int si = sectionAt(proc.doc().plan, bar);
        if (si < 0) { ed.toast(proc.doc().plan.sections.empty() ? U8("There are no sections yet: add one (+ at the end of the sections), then split it.") : U8("The cursor isn't in a section: click a bar number inside one first."), 6); return; }
        const auto& sec = proc.doc().plan.sections[(size_t) si];
        if (bar <= sec.startBar) { ed.toast("Click a bar number inside a section first, then split."); return; }
        proc.edit("Split section", [si, bar] (Doc& d) {
            auto& v = d.plan.sections;
            Section copy = v[(size_t) si];
            copy.startBar = bar; v[(size_t) si].endBar = bar;
            char next = 'A'; for (auto& x : v) if (x.name.size() == 1 && x.name[0] >= next) next = (char) (x.name[0] + 1);
            copy.name = std::string(1, next);
            v.insert(v.begin() + si + 1, copy);
        });
        ed.selectedSection = si + 1;
    }
    void setLength(int i, int bars) {
        // 1.82.5: longer or shorter over the bars that are there (your music stays where it is): the next section gives its bars
        // or takes them; only past the song's end are bars added. Before, bars were added or taken out and the music moved
        // (your report of 20:51: A longer pushed your notes later). Empty bars (the menu) still adds bars
        proc.edit("Section length", [i, bars] (Doc& d) {
            auto& v = d.plan.sections; if (i < 0 || i >= (int) v.size()) return;
            const int want = v[(size_t) i].startBar + std::max(1, bars);
            if (i + 1 < (int) v.size()) {
                const int e = std::min(want, v[(size_t) i + 1].endBar - 1);
                v[(size_t) i].endBar = e; v[(size_t) i + 1].startBar = e;
            } else {
                const int old = v[(size_t) i].endBar;
                if (want > d.song.bars) { d.song.bars = want; analyse(d.song); d.expr.fit(d.song.length()); }
                v[(size_t) i].endBar = want;
                coverRest(d, i, old);
            }
        });
        ed.selectedSection = i;
        const auto& v = proc.doc().plan.sections;
        if (i < (int) v.size()) { const int got = v[(size_t) i].endBar - v[(size_t) i].startBar;
            if (got < bars && i + 1 < (int) v.size()) ed.toast(s8(v[(size_t) i].name) + " now lasts " + juce::String(got) + " bars: " + s8(v[(size_t) i + 1].name) + U8(" keeps its last bar. To go further: Join them, or Empty bars to add bars."), 7);
            else ed.toast(s8(v[(size_t) i].name) + " now lasts " + juce::String(got) + U8(" bars (your music stays where it is)."), 5); }
    }
    void setBuild(int i, int k) {
        proc.edit("Build", [i, k] (Doc& d) { if (i < (int) d.plan.sections.size()) d.plan.sections[(size_t) i].build = k; });
    }
    void askLength(int i) {
        const auto& v = proc.doc().plan.sections;
        if (i >= (int) v.size()) return;
        ed.askText("How many bars does " + s8(v[(size_t) i].name) + " last?", juce::String(v[(size_t) i].endBar - v[(size_t) i].startBar), [this, i] (const juce::String& t) {
            const int n = t.trim().getIntValue();
            if (n >= 1) setLength(i, n); else ed.toast("Type a number of bars, like 8.");
        });
    }
    void lengthMenu(int i, juce::Rectangle<float> where) {
        const auto& v = proc.doc().plan.sections;
        if (i >= (int) v.size()) return;
        juce::PopupMenu m; m.addSectionHeader(s8(v[(size_t) i].name) + " lasts");
        const int cur = v[(size_t) i].endBar - v[(size_t) i].startBar;
        for (int n : {1, 2, 4, 6, 8, 12, 16, 24, 32}) m.addItem(n, juce::String(n) + (n == 1 ? " bar" : " bars"), true, cur == n);   // 1.28: longer than the song: it grows
        m.addSeparator(); m.addItem(99, U8("Other number\xe2\x80\xa6"));
        menu(m, where, [this, i] (int r) { if (r == 99) askLength(i); else if (r > 0) setLength(i, r); });
    }
    void buildMenu(int i, juce::Rectangle<float> where) {
        const auto& v = proc.doc().plan.sections;
        if (i >= (int) v.size()) return;
        juce::PopupMenu m; m.addSectionHeader(s8(v[(size_t) i].name) + U8(": grow from start to end"));
        m.addItem(1, "No build", true, v[(size_t) i].build == 0);
        m.addItem(2, "Gentle: louder and fuller toward the end", true, v[(size_t) i].build == 1);
        m.addItem(3, "Strong: starts small, everyone in by the end", true, v[(size_t) i].build == 2);
        menu(m, where, [this, i] (int r) { if (r > 0) setBuild(i, r - 1); });
    }

    // ---- 1.1: tempo lane, transitions
    juce::Rectangle<float> tempoDrag;
    bool mapArmed = false, mapDragged = false;
    int sectionAtX(float xp) const {
        const auto& d = proc.doc();
        if (xp < 0) return juce::jlimit(0, std::max(0, (int) d.plan.sections.size() - 1), ed.selectedSection);
        return sectionAt(d.plan, d.song.barAt(std::max(0.0, tm.beatAt(xp))));
    }
    // 1.70: "Strings ballad + Horns lead + Harp glissando" in a box too short for it: "String ballad + 2 more" (the
    // whole on hover); only a box too short for even that ends in "..."
    static juce::String fitIdeaLabel(const juce::String& t, float w) {
        const auto f = ui(9.0f);
        if (textWidth(f, t) <= w) return t;
        juce::StringArray parts = juce::StringArray::fromTokens(t, "+", ""); for (auto& x : parts) x = x.trim();
        for (int keep = parts.size() - 1; keep >= 1; --keep) {
            juce::StringArray k; for (int i = 0; i < keep; ++i) k.add(parts[i]);
            const juce::String c = k.joinIntoString(" + ") + " + " + juce::String(parts.size() - keep) + " more";
            if (textWidth(f, c) <= w) return c;
        }
        return t;
    }
    void paintTempoLane(juce::Graphics& g) {
        const auto& s = proc.doc().song;
        const auto& plan = proc.doc().plan;
        const TempoMap tmap(s, &plan);
        auto lane = juce::Rectangle<float>(X0, TempoY, XW, TempoH);
        // 1.70: as the mockup: just the line, in coral, the number at its start
        // the range shown: around the song's tempos
        double lo = 1e9, hi = 0;
        for (double b = 0; b < s.length(); b += 0.5) { const double v = tmap.bpm(b); lo = std::min(lo, v); hi = std::max(hi, v); }
        if (hi - lo < 10) { const double m = (hi + lo) / 2; lo = m - 5; hi = m + 5; }
        auto yOf = [&] (double v) { return lane.getBottom() - 2 - (float) ((v - lo) / (hi - lo)) * (lane.getHeight() - 4); };
        juce::Path p; bool started = false;
        const double a = std::max(0.0, tm.start), z = std::min(s.length(), tm.start + tm.len);
        for (double b = a; b <= z + 1e-6; b += std::max(0.125, (z - a) / 400)) {
            const float x = tm.xOf(b), y = yOf(tmap.bpm(b));
            if (!started) { p.startNewSubPath(x, y); started = true; } else p.lineTo(x, y);
        }
        const bool changes = !s.tempo.empty() || plan.ending == (int) Ending::Rit;
        g.setColour(juce::Colour(0xffE8705A).withAlpha(changes ? 0.85f : 0.5f)); g.strokePath(p, juce::PathStrokeType(changes ? 1.4f : 1.0f));
        // the numbers where the tempo changes
        g.setFont(mono(9.5f));
        auto num = [&] (double b, double v) { if (!tm.visible(b, b + 0.01)) return;
            const juce::String t = juce::String(juce::roundToInt(v)); const float w = textWidth(mono(9.5f), t) + 4;
            const auto r = juce::Rectangle<float>(tm.xOf(b) - 2, yOf(v) - 5.5f, w, 11);
            g.setColour(juce::Colour(0xff150D08)); g.fillRect(r);
            g.setColour(juce::Colour(0xffE8705A)); tDrawText(g, t, r, juce::Justification::centred); };
        num(a, tmap.bpm(a + 0.01));
        for (auto& t : s.tempo) if (t.beat > a + 2 && !t.ramp) num(t.beat, t.bpm);
        if (proc.learningTempo.load()) { g.setColour(audio); g.setFont(ui(10.5f, Weight::Medium)); tDrawText(g, U8("Learning the DAW's tempo map\xe2\x80\xa6 press play in your DAW"), lane.reduced(8, 0), juce::Justification::centredRight); }
        hitE(lane, [this] (const juce::MouseEvent& e) { tempoMenu(sectionAtX(e.position.x), {e.position.x, e.position.y, 1, 1}); }, changes ? juce::String("The tempo map: click for a section's tempo, a ritardando or accelerando, or the DAW's") : juce::String("The tempo (steady). Click to give a section its own tempo, or slow down into the next one"));
    }
    void tempoMenu(int si, juce::Rectangle<float> where) {
        const auto& d = proc.doc();
        if (si < 0 || si >= (int) d.plan.sections.size()) { ed.toast(d.plan.sections.empty() ? U8("A tempo belongs to a section: add a section first.") : U8("Click over a section to change its tempo."), 6); return; }
        const auto& sec = d.plan.sections[(size_t) si];
        const double a = d.song.barStart(sec.startBar), z = d.song.barStart(sec.endBar);
        const double now = bpmAt(d.song, a + 0.01);
        juce::PopupMenu m;
        m.addSectionHeader(s8(sec.name) + U8(" \xc2\xb7 ") + juce::String(juce::roundToInt(now)) + " BPM");
        m.addItem(999, U8("Type this section's own tempo\xe2\x80\xa6"));   // 1.14: any tempo
        m.addItem(1, "Ritardando into the next section (slows over its last 2 bars)", si + 1 < (int) d.plan.sections.size() || true);
        m.addItem(2, "Accelerando into the next section (speeds up over its last 2 bars)");
        m.addItem(3, "Back to the song's tempo here", !d.song.tempo.empty());
        m.addSeparator();
        m.addItem(4, proc.learningTempo.load() ? juce::String("Stop learning the DAW's tempo map") : juce::String("Learn tempo map from your DAW (then press play in your DAW)"));
        m.addItem(5, U8("Save tempo map and markers for your DAW\xe2\x80\xa6"));
        m.addItem(6, "Clear every tempo change", !d.song.tempo.empty());
        menu(m, where, [this, a, z, now] (int r) {
            if (r == 999) { ed.askText("This section's tempo (BPM, 20 to 300)", juce::String(juce::roundToInt(now)), [this, a, z] (const juce::String& t) { const double v = t.retainCharacters("0123456789.,").replaceCharacter(',', '.').getDoubleValue(); if (v < 20 || v > 300) { ed.toast("A tempo between 20 and 300 BPM, please.", 5); return; } proc.edit("Section tempo", [a, z, v] (Doc& dd) { setTempoSpan(dd.song, a, z, v); }); }); return; }
            if (r >= 980) { const double v = now + (r - 1000); proc.edit("Section tempo", [a, z, v] (Doc& dd) { setTempoSpan(dd.song, a, z, v); }); return; }
            const double from = std::max(a, z - 2 * proc.doc().song.barLen(proc.doc().song.barAt(z - 0.01)));
            if (r == 1) proc.edit("Ritardando", [from, z, now] (Doc& dd) { addTempoRamp(dd.song, from, z, now * 0.82); });
            if (r == 2) proc.edit("Accelerando", [from, z, now] (Doc& dd) { addTempoRamp(dd.song, from, z, now * 1.15); });
            if (r == 3) proc.edit("Song tempo here", [a, z] (Doc& dd) { clearTempo(dd.song, a, z - 1e-3); });
            if (r == 4) ed.learnTempo();
            if (r == 5) ed.saveTempoMap();
            if (r == 6) proc.edit("Clear tempo changes", [] (Doc& dd) { dd.song.tempo.clear(); });
        });
    }
    void setTransition(int si, int k) {
        if (k == (int) Transition::Modulation) {
            proc.edit("Modulation", [si] (Doc& d) { modulateInto(d, si, 2); });
            ed.toast(U8("Up a step from here, through its dominant. Cmd+Z to undo."), 5);
            return;
        }
        proc.edit("Transition", [si, k] (Doc& d) { if (si < (int) d.plan.sections.size()) d.plan.sections[(size_t) si].transIn = k; });
    }
    // the first bar of the transition into section si (a riser or swell can take a few bars)
    int transitionStart(int si) const {
        const auto& plan = proc.doc().plan;
        if (si <= 0 || si >= (int) plan.sections.size()) return 0;
        const auto& sec = plan.sections[(size_t) si];
        const bool longOne = sec.transIn == (int) Transition::Riser || sec.transIn == (int) Transition::Swell;
        return std::max(plan.sections[(size_t) si - 1].startBar, sec.startBar - (longOne ? std::max(1, sec.transBars) : 1));
    }
    // who plays the transition into section si (Batuta notes them as fills on the bar before it)
    std::vector<int> transitionParts(int si) const {
        std::vector<int> out;
        const auto& plan = proc.doc().plan;
        if (si <= 0 || si >= (int) plan.sections.size()) return out;
        const int bar = plan.sections[(size_t) si].startBar - 1;
        for (auto& f : proc.arrangement().fills)
            if (f.bar == bar && std::find(out.begin(), out.end(), f.part) == out.end()) out.push_back(f.part);
        std::sort(out.begin(), out.end());
        return out;
    }
    // who plays the ending: everyone with notes in the last bar
    std::vector<int> endingParts() const {
        std::vector<int> out;
        const auto& d = proc.doc();
        if (d.plan.ending == 0 || d.song.bars < 1) return out;
        const double from = d.song.barStart(d.song.bars - 1);
        const auto& A = proc.arrangement();
        for (int p = 0; p < kParts; ++p)
            for (auto& n : A.parts[(size_t) p]) if (n.start >= from - 1e-6) { out.push_back(p); break; }
        return out;
    }
    void removeSection(int i) {
        const auto& plan = proc.doc().plan;
        if (i < 0 || i >= (int) plan.sections.size()) return;
        if (plan.sections.size() < 2) { ed.toast("A song keeps at least one section.", 4); return; }
        const juce::String name = s8(plan.sections[(size_t) i].name);
        int gone = 0;
        proc.edit("Delete section " + name, [i, &gone] (Doc& d) { gone = deleteSection(d, i); });
        sel = {-1, -1};
        ed.selectedSection = juce::jlimit(0, std::max(0, (int) proc.doc().plan.sections.size() - 1), i - 1);
        ed.toast("Deleted " + name + " (" + juce::String(gone) + (gone == 1 ? " bar" : " bars") + U8("): what came after it moved up. Cmd+Z brings it back."), 6);
    }
    // Delete / Backspace: an open card's instrument rests in that section; otherwise the picked section goes
    bool key(const juce::KeyPress& k) override {
        if (k != juce::KeyPress::deleteKey && k != juce::KeyPress::backspaceKey) return false;
        const auto& plan = proc.doc().plan;
        if (sel.part >= 100 && (sel.section == -2 || (sel.section >= 0 && sel.section < (int) plan.sections.size()))) {
            setPerc(sel.section, sel.part - 100, [] (PercCell& c) { c.mode = 2; });
            ed.toast(juce::String(percCatalog()[(size_t) (sel.part - 100)].name) + U8(" rests here. Cmd+Z brings it back."), 5);
            return true;
        }
        if (sel.part >= 0 && (sel.section == -2 || (sel.section >= 0 && sel.section < (int) plan.sections.size()))) {
            const int p = sel.part, si = sel.section;
            const juce::String where = si == -2 ? juce::String("LIVE") : s8(plan.sections[(size_t) si].name);
            setCell(si, p, [] (Cell& c) { c.role = Role::Rest; });
            ed.toast(juce::String(part(p).name) + U8(" rests in ") + where + U8(". Cmd+Z brings it back."), 5);
            return true;
        }
        removeSection(ed.selectedSection);
        return true;
    }
    void transitionMenu(int si, juce::Rectangle<float> where) {
        const auto& plan = proc.doc().plan;
        if (si <= 0 || si >= (int) plan.sections.size()) return;
        const auto& sec = plan.sections[(size_t) si];
        juce::PopupMenu m;
        // its notes are an idea to start from: open any instrument that plays it close up and change them
        auto who = transitionParts(si); std::stable_sort(who.begin(), who.end(), [] (int a, int b) { return backstageRank(a) < backstageRank(b); });   // 1.84.3: Backstage's order
        if (sec.transIn != 0 && !who.empty()) {
            m.addSectionHeader(U8("Edit its notes (close-up)"));
            for (int p : who) m.addItem(600 + p, juce::String(part(p).name));
            m.addSeparator();
        }
        m.addSectionHeader("Into " + s8(sec.name));
        for (int k = 0; k < (int) Transition::Count; ++k) m.addItem(1 + k, juce::String(transitionName((Transition) k)) + U8("  \xc2\xb7  ") + transitionSays((Transition) k), true, sec.transIn == k);
        m.addSeparator();
        juce::PopupMenu len; for (int b : {1, 2, 4}) len.addItem(50 + b, juce::String(b) + (b == 1 ? " bar" : " bars"), sec.transIn == (int) Transition::Riser || sec.transIn == (int) Transition::Swell, sec.transBars == b);
        m.addSubMenu("Length (riser, swell)", len);
        {   // 1.73: a run or glissando: its notes and how long it takes
            const bool run = transitionIsRun((Transition) sec.transIn);
            juce::PopupMenu sc; for (int k = 0; k < kRunScales; ++k) sc.addItem(70 + k, juce::String(runScaleName(k)) + U8("  \xc2\xb7  ") + runScaleSays(k), run, sec.runScale == k);
            m.addSubMenu(U8("The run's notes: ") + juce::String(runScaleName(sec.runScale)), sc, run);
            juce::PopupMenu rl; for (int b : {1, 2, 4}) rl.addItem(80 + b, b == 4 ? juce::String("1 bar") : juce::String(b) + (b == 1 ? " beat" : " beats"), run, sec.runBeats == b);
            m.addSubMenu(U8("The run's length: ") + (sec.runBeats == 4 ? juce::String("1 bar") : juce::String(sec.runBeats) + (sec.runBeats == 1 ? " beat" : " beats")), rl, run);
        }
        const int firstBar = transitionStart(si);
        menu(m, where, [this, si, firstBar] (int r) {
            if (r >= 600 && r < 600 + kParts) { sel = {-1, -1}; ed.showCloseUp(r - 600, firstBar); return; }
            if (r >= 1 && r <= (int) Transition::Count) setTransition(si, r - 1);
            if (r > 50 && r < 60) { const int b = r - 50; proc.edit("Transition length", [si, b] (Doc& d) { d.plan.sections[(size_t) si].transBars = b; }); }
            if (r >= 70 && r < 70 + kRunScales) { const int k = r - 70; proc.edit("The run's notes", [si, k] (Doc& d) { d.plan.sections[(size_t) si].runScale = k; }); }
            if (r > 80 && r <= 84) { const int b = r - 80; proc.edit("The run's length", [si, b] (Doc& d) { d.plan.sections[(size_t) si].runBeats = b; }); }
        });
    }
    // 1.2 Flourish choices from the section's menu
    static int flourishLine(Doc& d) {
        for (int li = 0; li < (int) d.song.lines.size(); ++li) if (d.song.lines[(size_t) li].role == LineRole::Flourish) return li;
        Line l; l.name = "Flourish"; l.role = LineRole::Flourish; l.on = true; d.song.lines.push_back(l);
        return (int) d.song.lines.size() - 1;
    }
    void flourishPick(int i, int r) {
        const int nF = (int) builtInFlourishes().size();
        auto sec = [i] (Doc& d) -> Section* { return i >= 0 && i < (int) d.plan.sections.size() ? &d.plan.sections[(size_t) i] : nullptr; };
        if (r >= 5000 && r <= 5000 + nF) {
            const int k = r - 5001;
            proc.edit("Flourish", [sec, k] (Doc& d) { if (auto* s = sec(d)) s->flourish = k; });
            const auto& s = proc.doc().plan.sections[(size_t) i];
            if (k >= 0) ed.toast(s8(s.name) + U8(": ") + s8(builtInFlourishes()[(size_t) k].name) + U8(" (") + juce::String(flourishByName(s.flourishBy)).toLowerCase() + U8("). Played by and Where in the same menu. Cmd+Z to undo."), 6);
            return;
        }
        if (r >= 5100 && r <= 5104) { const int b = r - 5100; proc.edit("Flourish: played by", [sec, b] (Doc& d) { if (auto* s = sec(d)) s->flourishBy = b; }); return; }
        if (r >= 5200 && r < 5200 + kParts) {
            const int p = r - 5200;
            proc.edit("Flourish: played by", [sec, p] (Doc& d) {
                auto* s = sec(d); if (!s) return;
                if (s->flourishBy != 5) { s->flourishBy = 5; s->flourishParts.clear(); }
                auto& v = s->flourishParts; auto it = std::find(v.begin(), v.end(), p);
                if (it != v.end()) v.erase(it); else v.push_back(p);
            });
            return;
        }
        if (r >= 5300 && r <= 5305) { const int w = r - 5301; proc.edit("Flourish: where", [sec, w] (Doc& d) { if (auto* s = sec(d)) s->flourishWhere = w; }); return; }
        if (r == 5400) {   // Batuta's notes become yours: your Flourish line, in this section
            const auto& A = proc.arrangement();
            const auto& d0 = proc.doc();
            if (i >= (int) A.cells.size()) return;
            const auto parts = flourishPartsFor(d0.plan, i, &A.cells[(size_t) i]);
            const double a = d0.song.barStart(d0.plan.sections[(size_t) i].startBar), z = d0.song.barStart(d0.plan.sections[(size_t) i].endBar);
            std::vector<SNote> notes;
            if (!parts.empty()) for (auto& n : A.parts[(size_t) parts[0]]) if (n.flourish && n.start >= a - 1.0 - 1e-6 && n.start < z - 1e-6) { SNote x; x.start = n.start; x.len = n.len; x.pitch = n.pitch; x.vel = n.vel; notes.push_back(x); }
            if (notes.empty()) { ed.toast("No flourish notes here to edit: pick a flourish first."); return; }
            proc.edit("Edit the flourish", [notes, a, z] (Doc& d) {
                const int li = flourishLine(d); auto& L = d.song.lines[(size_t) li];
                L.notes.erase(std::remove_if(L.notes.begin(), L.notes.end(), [&] (const SNote& n) { return n.start >= a - 1.0 - 1e-6 && n.start < z - 1e-6; }), L.notes.end());
                for (auto n : notes) { n.id = d.song.nextId++; L.notes.push_back(n); }
            });
            const auto& s = proc.doc().plan.sections[(size_t) i];
            ed.select(s.startBar, s.endBar); ed.showTab(0);
            ed.toast(U8("Batuta's flourish is now your Flourish line in ") + s8(s.name) + U8(": change any note in Sketch; the flourish's instruments play it."), 7);
            return;
        }
        if (r == 5401) {   // your own: a Flourish line, the keyboard on it
            proc.edit("Write a flourish", [] (Doc& d) { const int li = flourishLine(d); d.song.recInto = li; d.plan.liveTarget = 1; });
            const auto& s = proc.doc().plan.sections[(size_t) i];
            ed.select(s.startBar, s.endBar); ed.showTab(0);
            ed.toast(U8("Your Flourish line: draw it with the pencil or press REC and play it. The flourish's instruments play it (pick one in the section's Flourish menu)."), 7);
        }
    }
    void sectionMenu(int i, juce::Rectangle<float> where = {}) {
        const auto& plan = proc.doc().plan;
        if (i < 0 || i >= (int) plan.sections.size()) return;
        juce::PopupMenu lenM;
        // 1.70: four groups (this section, how it plays, copies and bars, delete alone at the bottom); same item numbers
        juce::PopupMenu m, hp, take, empt, join;
        const auto& sc0 = plan.sections[(size_t) i];
        join.addItem(2, "With the next one", i + 1 < (int) plan.sections.size());
        join.addItem(3, "With the one before", i > 0);
        {   // 1.28: a silence before or after it (the sections after it move later)
            juce::PopupMenu bef, aft;
            for (int n : {1, 2, 3, 4, 8}) { bef.addItem(800 + n, juce::String(n) + (n == 1 ? " bar" : " bars")); aft.addItem(820 + n, juce::String(n) + (n == 1 ? " bar" : " bars")); }
            bef.addSeparator(); bef.addItem(819, U8("Other number…")); aft.addSeparator(); aft.addItem(839, U8("Other number…"));
            empt.addSubMenu("Before it (it and what follows move later)", bef);
            empt.addSubMenu("After it (what follows moves later)", aft);
        }
        bool oldWheels = false; for (auto& L : proc.doc().song.lines) oldWheels |= !L.wheel.empty();
        if (oldWheels) {   // each line's dynamics in this section (songs from before 1.2, a wheel recorded on a line)
            juce::PopupMenu dyn;
            const auto& song = proc.doc().song;
            const auto& sec = plan.sections[(size_t) i];
            static const char* modes[3] = {"Batuta's", "Mine (my wheel, as played)", "Both (my wheel as the level, Batuta's shaping)"};
            for (int li = 0; li < (int) song.lines.size(); ++li) {
                const auto& L = song.lines[(size_t) li];
                auto it = sec.lineDyn.find(li);
                const int now = (int) (it != sec.lineDyn.end() ? it->second : plan.recDyn);
                juce::PopupMenu one;
                const bool has = !L.wheel.empty();
                for (int k = 0; k < 3; ++k) one.addItem(1000 + li * 3 + k, modes[k], has || k == 0, has ? now == k : k == 0);
                one.addSeparator();
                for (int k = 0; k < 3; ++k) one.addItem(2000 + li * 3 + k, juce::String("Every section: ") + modes[k], has);
                dyn.addSubMenu(s8(L.name) + (has ? juce::String() : juce::String(" (no wheel recorded)")), one);
            }
            hp.addSubMenu("Dynamics", dyn);
        }
        if (plan.sections[(size_t) i].lead >= 0) take.addItem(21, "The lead (" + s8(ideaAt(plan, plan.sections[(size_t) i].lead).name) + ")");
        if (plan.sections[(size_t) i].perc >= 0) take.addItem(22, "The percussion (" + s8(ideaAt(plan, plan.sections[(size_t) i].perc).name) + ")");
        else if (!percussionOff(plan.sections[(size_t) i])) take.addItem(23, "The percussion");   // 1.58: the idea's own drums too
        else take.addItem(24, "Percussion back on");
        if (plan.sections[(size_t) i].lead >= 0 || plan.sections[(size_t) i].perc >= 0) take.addItem(25, "The rhythm (the lead plays alone)");
        if (plan.sections[(size_t) i].lead < 0 && ideaHasOwnTune(plan, plan.sections[(size_t) i])) {   // 1.61: a full ensemble: its tune, its rhythm
            const auto& sc = plan.sections[(size_t) i];
            take.addItem(26, sc.tuneOff ? "The ensemble's tune back on" : "The ensemble's tune (the rhythm plays alone)");
            take.addItem(27, sc.rhythmOff ? "The ensemble's rhythm back on" : "The ensemble's rhythm (the tune plays alone)");
        }
        {   // 1.2 Flourish: runs, sweeps, sparkle... in front of the music, section by section
            const auto& sc = plan.sections[(size_t) i];
            const auto& F = builtInFlourishes();
            juce::PopupMenu fl;
            fl.addItem(5000, "None", true, sc.flourish < 0);
            for (int k = 0; k < (int) F.size(); ++k) fl.addItem(5001 + k, s8(F[(size_t) k].name) + U8("  \xc2\xb7  ") + s8(F[(size_t) k].says), true, sc.flourish == k);
            if (sc.flourish >= 0) {
                fl.addSeparator();
                juce::PopupMenu by; for (int b = 0; b <= 4; ++b) by.addItem(5100 + b, flourishByName(b), true, sc.flourishBy == b);
                juce::PopupMenu cu; addInstrumentItems(cu, 5200, [] (int p) { return !isDrum(p); }, [&] (int p) { return sc.flourishBy == 5 && std::find(sc.flourishParts.begin(), sc.flourishParts.end(), p) != sc.flourishParts.end(); });
                by.addSubMenu("Your choice", cu, true, juce::Image(), sc.flourishBy == 5);
                fl.addSubMenu("Played by, in " + s8(sc.name), by);
                juce::PopupMenu wh; wh.addItem(5300, "Its own", true, sc.flourishWhere < 0);
                for (int w = 0; w < 5; ++w) wh.addItem(5301 + w, flourishWhereName(w), true, sc.flourishWhere == w);
                fl.addSubMenu("Where", wh);
                fl.addItem(5400, U8("Edit these notes (they become your Flourish line)"));
            }
            fl.addItem(5401, U8("Write your own (a Flourish line in Sketch)"));
            { juce::PopupMenu::Item it("Flourish"); it.subMenu = std::make_unique<juce::PopupMenu>(fl); it.shortcutKeyDescription = sc.flourish >= 0 ? s8(F[(size_t) sc.flourish].name) : juce::String("None"); hp.addItem(std::move(it)); }
        }
        { juce::PopupMenu len; for (int n : {2, 4, 6, 8, 12, 16, 24, 32}) len.addItem(100 + n, juce::String(n) + " bars", true, plan.sections[(size_t) i].endBar - plan.sections[(size_t) i].startBar == n); len.addItem(99, U8("Other\xe2\x80\xa6")); lenM = len; }
        { juce::PopupMenu bu; const char* nm[3] = {"No build", "Gentle build", "Strong build"}; for (int k = 0; k < 3; ++k) bu.addItem(200 + k, nm[k], true, plan.sections[(size_t) i].build == k); juce::PopupMenu::Item it("Build"); it.subMenu = std::make_unique<juce::PopupMenu>(bu); static const char* bn[3] = {"Off", "Gentle", "Strong"}; it.shortcutKeyDescription = bn[juce::jlimit(0, 2, sc0.build)]; hp.addItem(std::move(it)); }
        if (i > 0) { juce::PopupMenu tr; for (int k = 0; k < (int) Transition::Count; ++k) tr.addItem(300 + k, juce::String(transitionName((Transition) k)) + U8("  \xc2\xb7  ") + transitionSays((Transition) k), true, plan.sections[(size_t) i].transIn == k); hp.addSubMenu("Transition into it", tr); }
        if (i + 1 == (int) plan.sections.size()) { juce::PopupMenu en; for (int k = 0; k < (int) Ending::Count; ++k) en.addItem(400 + k, juce::String(endingName((Ending) k)) + U8("  \xc2\xb7  ") + endingSays((Ending) k), true, plan.ending == k); hp.addSubMenu("How the song ends", en); }
        if (i + 1 == (int) plan.sections.size() && plan.ending != 0) {
            juce::PopupMenu en; auto ep = endingParts(); std::stable_sort(ep.begin(), ep.end(), [] (int a, int b) { return backstageRank(a) < backstageRank(b); }); for (int p : ep) en.addItem(600 + p, juce::String(part(p).name));
            hp.addSubMenu(U8("Edit the ending's notes (close-up)"), en, en.getNumItems() > 0);
        }
        if (i > 0 && plan.sections[(size_t) i].transIn != 0) {
            juce::PopupMenu tn; auto tp2 = transitionParts(i); std::stable_sort(tp2.begin(), tp2.end(), [] (int a, int b) { return backstageRank(a) < backstageRank(b); }); for (int p : tp2) tn.addItem(700 + p, juce::String(part(p).name));
            hp.addSubMenu(U8("Edit the transition's notes (close-up)"), tn, tn.getNumItems() > 0);
        }
        // assemble
        m.addSectionHeader("Section " + s8(sc0.name));
        { juce::PopupMenu::Item it(U8("Key\xe2\x80\xa6")); it.itemID = 8; m.addItem(std::move(it)); }
        { juce::PopupMenu::Item it("Length"); it.subMenu = std::make_unique<juce::PopupMenu>(lenM); it.shortcutKeyDescription = juce::String(sc0.endBar - sc0.startBar) + " bars"; m.addItem(std::move(it)); }
        m.addItem(4, "Pick its bars");
        {   // 1.82.5: split where you right-clicked (the cursor)
            const int cb = proc.doc().song.barAt(std::max(0.0, proc.cursorBeat + 1e-6));
            if (cb > sc0.startBar && cb < sc0.endBar) m.addItem(51, "Split at bar " + juce::String(cb + 1));
        }
        m.addItem(1, U8("Rename\xe2\x80\xa6"));
        m.addItem(9, U8("Tempo\xe2\x80\xa6"));
        m.addSectionHeader("How it plays");
        for (juce::PopupMenu::MenuItemIterator it(hp); it.next();) m.addItem(juce::PopupMenu::Item(it.getItem()));
        if (take.getNumItems() > 0) m.addSubMenu("Take off", take);
        m.addSectionHeader("Copies and bars");
        m.addItem(7, "Add a copy at the end");
        m.addItem(6, "Duplicate (right after it)");
        m.addSubMenu("Empty bars", empt);
        m.addSubMenu("Join", join, i > 0 || i + 1 < (int) plan.sections.size());
        m.addItem(5, "Find the sections again (from the music)");
        m.addSeparator();
        m.addItem(11, "Delete this section and its bars", plan.sections.size() > 1);
        menu(m, where.isEmpty() ? juce::Rectangle<float>(mouse.x, mouse.y, 1, 1) : where, [this, i] (int r) {
            if (r == 1) rename(i);
            if (r == 2 || r == 3) {
                const int a = r == 2 ? i : i - 1;
                proc.edit("Join sections", [a] (Doc& d) { auto& v = d.plan.sections; if (a + 1 < (int) v.size()) { v[(size_t) a].endBar = v[(size_t) a + 1].endBar; v.erase(v.begin() + a + 1); } });
                ed.selectedSection = std::max(0, a);
            }
            if (r == 4) { const auto& s = proc.doc().plan.sections[(size_t) i]; ed.select(s.startBar, s.endBar); }
            if (r == 51) splitAtCursor();
            if (r == 99) askLength(i);
            if (r == 6) duplicate(i);
            if (r >= 800 && r < 840) {   // 1.28
                const bool after = r >= 820; const int n = r - (after ? 820 : 800);
                const auto& sc = proc.doc().plan.sections[(size_t) i];
                const int at = after ? sc.endBar : sc.startBar;
                if (n == 19) ed.askText(juce::String("How many empty bars ") + (after ? "after " : "before ") + s8(sc.name) + "?", "2", [this, at] (const juce::String& t) {
                    const int k = t.trim().getIntValue(); if (k >= 1) ed.insertEmptyBars(at, k); else ed.toast("Type a number of bars, like 3."); });
                else ed.insertEmptyBars(at, n);
                return;
            }
            if (r == 11) removeSection(i);
            if (r >= 1000 && r < 3000) {
                const bool every = r >= 2000; const int li = ((r - (every ? 2000 : 1000)) / 3), k = (r - (every ? 2000 : 1000)) % 3;
                proc.edit("Line dynamics", [i, li, k, every] (Doc& d) {
                    for (int si = 0; si < (int) d.plan.sections.size(); ++si) if (every || si == i) d.plan.sections[(size_t) si].lineDyn[li] = (LineDyn) k;
                });
                return;
            }
            if (r >= 5000 && r < 5500) { flourishPick(i, r); return; }
            if (r == 23 || r == 24) proc.edit(r == 23 ? "Take off the percussion" : "Percussion back on", [i, r] (Doc& d) { if (i < (int) d.plan.sections.size()) setPercussionOff(d.plan.sections[(size_t) i], r == 23); });
            if (r == 25) proc.edit("Take off the rhythm", [i] (Doc& d) { if (i < (int) d.plan.sections.size()) takeOffRhythm(d.plan, d.plan.sections[(size_t) i]); });
            if (r == 26 || r == 27) proc.edit(r == 26 ? "The ensemble's tune" : "The ensemble's rhythm", [i, r] (Doc& d) { if (i >= (int) d.plan.sections.size()) return; auto& sc = d.plan.sections[(size_t) i];
                if (r == 26) { sc.tuneOff = !sc.tuneOff; if (sc.tuneOff) sc.rhythmOff = false; } else { sc.rhythmOff = !sc.rhythmOff; if (sc.rhythmOff) sc.tuneOff = false; } });
            if (r == 21 || r == 22) proc.edit(r == 21 ? "Take off the lead" : "Take off the percussion", [i, r] (Doc& d) { if (i < (int) d.plan.sections.size()) (r == 21 ? d.plan.sections[(size_t) i].lead : d.plan.sections[(size_t) i].perc) = -1; });
            if (r >= 300 && r < 300 + (int) Transition::Count) setTransition(i, r - 300);
            if (r >= 600 && r < 600 + kParts) { const auto& dd = proc.doc(); sel = {-1, -1}; ed.showCloseUp(r - 600, std::max(dd.plan.sections.back().startBar, dd.song.bars - 2)); return; }
            if (r >= 700 && r < 700 + kParts) { sel = {-1, -1}; ed.showCloseUp(r - 700, transitionStart(i)); return; }
            if (r >= 400 && r < 400 + (int) Ending::Count) { const int k = r - 400; proc.edit("Ending", [k] (Doc& d) { d.plan.ending = k; }); if (k) ed.toast(U8("The song ends: ") + juce::String(endingName((Ending) k)) + U8(". Batuta rewrites the last bars."), 5); }
            if (r == 9) tempoMenu(i, {mouse.x, mouse.y, 1, 1});
            if (r == 8) { const auto& s = proc.doc().plan.sections[(size_t) i]; ed.showKeyCard(s.startBar, s.endBar); }
            if (r == 7) { int made = -1; proc.edit("Add a section", [i, &made] (Doc& d) { made = addSectionCopy(d, i); }); if (made >= 0) ed.selectedSection = made; }
            if (r > 100 && r < 200) setLength(i, r - 100);
            if (r >= 200 && r < 203) setBuild(i, r - 200);
            if (r == 5) proc.edit("Find sections", [] (Doc& d) {
                auto old = d.plan.sections;
                d.plan.sections = proposeSections(d.song);
                for (auto& s : d.plan.sections) { for (auto& x : old) if (s.startBar >= x.startBar && s.startBar < x.endBar) { s.idea = x.idea; s.cells = x.cells; } }
            });
        });
    }
};

std::unique_ptr<View> makeSections(BatutaEditor& e) { return std::make_unique<SectionsView>(e); }
