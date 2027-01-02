// 1 · Sketch: your music. Edit the notes like in Sonotation (select, pencil,
// erase, move, resize, velocity), see the key and chords Batuta reads, pick
// bars and give them an idea in one click.
#include "Timeline.h"
#include "ZoomPill.h"
#include <set>
#include "orch/MidiFile.h"

using namespace look;
using namespace bt;

namespace {
// 1.38: eight clearly different colours (they read on the cream score and on the dark panels): vermilion, blue, green,
// purple, amber, teal, magenta, umber. Before, the first five were all reds and oranges and looked the same
const juce::Colour lineColours[] = {juce::Colour(0xffE0452B), juce::Colour(0xff2F6FD6), juce::Colour(0xff2E9E55), juce::Colour(0xff8E44C9),
                                    juce::Colour(0xffE39B12), juce::Colour(0xff0FA3A3), juce::Colour(0xffD6338A), juce::Colour(0xff7A6448)};
juce::Colour lineColour(int i) { return lineColours[i % 8]; }
// 1.76 Orchestrate: each voice's colour (as the Orchestrate card)
static const juce::Colour kVoiceCol[8] = {juce::Colour(0xffE85C46), juce::Colour(0xff50BE78), juce::Colour(0xff5A96EB), juce::Colour(0xffBE78DC), juce::Colour(0xffE6AA3C), juce::Colour(0xff5ACDCD), juce::Colour(0xffE678A0), juce::Colour(0xffA0B45A)};
const char* roleLabel(LineRole r) { return lineRoleName(r); }

struct NoteRef { int line, id; bool operator<(const NoteRef& o) const { return line < o.line || (line == o.line && id < o.id); } bool operator==(const NoteRef& o) const { return line == o.line && id == o.id; } };

// 1.2 Quantize: the grid (what drawing and moving snap to) and quantizing the selected notes, with a strength
struct QGrid { const char* name; double beats; };
const QGrid kGrids[] = {{"1/1", 4}, {"1/2", 2}, {"1/4", 1}, {"1/8", 0.5}, {"1/16", 0.25}, {"1/32", 0.125},
                        {"1/2T", 4.0 / 3}, {"1/4T", 2.0 / 3}, {"1/8T", 1.0 / 3}, {"1/16T", 1.0 / 6}, {"1/32T", 1.0 / 12}};
juce::String gridName(double g) { if (g < 0) return "Auto"; for (auto& q : kGrids) if (std::abs(q.beats - g) < 1e-6) return q.name; return "1/16"; }
}

class QuantizeCard : public Overlay {
public:
    std::function<double()> grid; std::function<void(double)> setGrid;
    std::function<bool()> snapOn; std::function<void(bool)> setSnap;
    std::function<float()> strength; std::function<void(float)> setStrength;
    std::function<int()> selected; std::function<void()> apply;
    explicit QuantizeCard(BatutaEditor& e) : Overlay(e) { card = {258, 150, 456, 344}; }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        const float L = card.getX() + 24, T = card.getY(), W = card.getWidth() - 48;
        g.setColour(audio); g.setFont(zetta(7, false, 0.3f)); tDrawText(g, "QUANTIZE", juce::Rectangle<float>(L, T + 20, 200, 12), juce::Justification::centredLeft);
        heading(g, "The grid", {L, T + 34, 300, 24}, 17);
        auto x = juce::Rectangle<float>(card.getRight() - 48, T + 18, 28, 28);
        chip(g, x, U8("\xc3\x97"), ChipStyle::Ghost, hov(x), 8, 11); hit(x, [this] { close(); });
        // the grid: straight and triplets
        const double gnow = grid();
        float y = T + 66;
        for (int row = 0; row < 2; ++row) {
            float cx = L;
            for (int i = row == 0 ? 0 : 6; i < (row == 0 ? 6 : 11); ++i) {
                auto r = juce::Rectangle<float>(cx, y, 62, 26); cx += 68;
                const bool on = std::abs(kGrids[i].beats - gnow) < 1e-6;
                chip(g, r, kGrids[i].name, on ? ChipStyle::Cyan : ChipStyle::Off, hov(r), 8, 7.5f);
                const double b = kGrids[i].beats;
                hit(r, [this, b] { setGrid(b); repaint(); });
            }
            y += 32;
        }
        {   // 1.74 Find the rhythm: Batuta works out the 8ths, 16ths and triplets you played, beat by beat
            auto r = juce::Rectangle<float>(L, y, W, 30);
            const bool on = gnow < 0;
            chip(g, r, U8("Auto: Batuta finds the 8ths, 16ths and triplets you played"), on ? ChipStyle::Cyan : ChipStyle::Off, hov(r), 8, 8.0f);
            hit(r, [this] { setGrid(-1); repaint(); });
            y += 38;
        }
        // snap while drawing and moving
        auto sn = juce::Rectangle<float>(L, y + 6, W, 26);
        const bool snap = snapOn();
        g.setColour(text); g.setFont(ui(12)); tDrawText(g, gnow < 0 ? "Snap to 1/16 while you draw and move notes" : "Snap to it while you draw and move notes", sn, juce::Justification::centredLeft);
        auto sw = juce::Rectangle<float>(sn.getRight() - 36, sn.getY() + 4, 34, 18);
        g.setColour(snap ? midi : line2); g.fillRoundedRectangle(sw, 4); g.setColour(text); g.fillEllipse(snap ? sw.getRight() - 16 : sw.getX() + 2, sw.getY() + 2, 14, 14);
        hit(sn, [this, snap] { setSnap(!snap); repaint(); });
        y += 44;
        // strength
        const float st = strength();
        g.setColour(text); g.setFont(ui(12)); tDrawText(g, "Strength", juce::Rectangle<float>(L, y, 120, 18), juce::Justification::centredLeft);
        g.setColour(muted); g.setFont(mono(11)); tDrawText(g, juce::String(juce::roundToInt(st * 100)) + "%", juce::Rectangle<float>(L, y, W, 18), juce::Justification::centredRight);
        strengthTrack = juce::Rectangle<float>(L, y + 28, W, 4);
        g.setColour(line2); g.fillRoundedRectangle(strengthTrack, 2);
        g.setColour(juce::Colour(0xff4FD8FF)); g.fillRoundedRectangle(strengthTrack.withWidth(strengthTrack.getWidth() * st), 2);
        g.setColour(text); g.fillEllipse(strengthTrack.getX() + strengthTrack.getWidth() * st - 8, strengthTrack.getCentreY() - 8, 16, 16);
        g.setColour(dim); g.setFont(ui(10)); tDrawText(g, gnow < 0 ? U8("Auto also fixes early playing and the lengths \xc2\xb7 50% keeps some feel") : U8("100%: right on the grid \xc2\xb7 50%: halfway there (keeps some of your feel)"), juce::Rectangle<float>(L, y + 40, W, 14), juce::Justification::centredLeft);
        y += 66;
        // apply
        const int n = selected();
        auto ap = juce::Rectangle<float>(L, y, W, 38);
        chip(g, ap, n > 0 ? (gnow < 0 ? "Find the rhythm of " : "Quantize ") + juce::String(n) + (n == 1 ? " note" : " notes") + "  (Q)" : juce::String("Select notes first: drag a box, or Cmd+A"), n > 0 ? ChipStyle::On : ChipStyle::Off, hov(ap), 12, 8);
        if (n > 0) hit(ap, [this] { apply(); repaint(); });
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (strengthTrack.expanded(4, 12).contains(e.position)) { slide(e.position.x); dragging = true; return; }
        dragging = false; overlayDown(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (dragging) { slide(e.position.x); return; } overlayDrag(e); }
    bool busyAt(juce::Point<float> p) const override { return strengthTrack.expanded(4, 12).contains(p); }
    bool key(const juce::KeyPress& k) override { if (k.getKeyCode() == 'Q' && selected() > 0) { apply(); repaint(); return true; } return false; }
private:
    juce::Rectangle<float> strengthTrack; bool dragging = false;
    void slide(float x) { setStrength(std::round(juce::jlimit(0.0f, 1.0f, (x - strengthTrack.getX()) / strengthTrack.getWidth()) * 20.0f) / 20.0f); repaint(); }
};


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
// 1.82.8: "one instrument, exactly as you play": every instrument of the score, in its order and families, each once
static inline void oneInstrumentMenu(juce::PopupMenu& one, int base, const Doc& d) {
    int lastF = -1;
    for (int p : backstageParts()) {   // 1.84.3: in Backstage's order
        if (isDrum(p)) continue;
        const int f = backstageGroup(p);
        if (f != lastF) { one.addSectionHeader(backstageGroupName(f)); lastF = f; }
        one.addItem(base + p, part(p).name, true, d.plan.liveTarget == 3 && d.plan.liveInstrument == p && d.plan.liveVersion == 0);
        static const char* vn[] = {"", "Small section", "First chair", "Solo"};
        for (int v = 1; v < kVersions && v <= 3; ++v) if (versionOutput(d, p, v) >= 0)   // its versions (Backstage: the tracks under it)
            one.addItem(5000 + v * 100 + p, juce::String(part(p).name) + " " + vn[v], true, d.plan.liveTarget == 3 && d.plan.liveInstrument == p && d.plan.liveVersion == v);
    }
}
class SketchView : public View {
public:
    explicit SketchView(BatutaEditor& e) : View(e) {
        tm.len = 32;
        // 1.3: Sonotation's zoom: time along the bottom of the roll, pitch down its right side
        hZoom.setTooltip("Zoom in time (Cmd + scroll, pinch)"); vZoom.setTooltip("Zoom in pitch: bigger or more notes (Option + scroll)");
        hZoom.onChange = [this] (float v) { userViewMs = juce::Time::getMillisecondCounter(); const auto& s = proc.doc().song; const double want = zoomShown(v, tl::viewTotal(s), 2.0); tl::zoom(tm, s, want / std::max(1e-6, tm.len), tm.start + tm.len / 2); repaint(); };
        vZoom.onChange = [this] (float v) { if (orchView) { rowZoom = std::pow(2.0f, (v - 0.25f) * 4.0f); repaint(); return; }   // 1.82.2: in Orchestration it sizes the rows
            const int rows = (int) std::lround(zoomShown(v, 96.0, 12.0)); zoomPitch((float) rows / (float) std::max(1, hiPitch - loPitch), (loPitch + hiPitch) / 2); };
        addAndMakeVisible(hZoom); addAndMakeVisible(vZoom);
        hZoom.onPaper = vZoom.onPaper = true;
    }

    enum class Tool { Select, Pencil, Erase };

    // ---------------------------------------------------------------- layout
    // 1.9: the conductor's score. A cream sheet over the lower half of the hall; the hall stays lit above it.
    float X0 = 88;                         // 1.82.2: where the bars start (wider in Orchestration: room for the instruments' names)
    static constexpr float PaperY = 2, RulerY = 70, KeyY = 84, ChordY = 112, RollY = 152;   // 1.70: as the mockup: the score reaches the top
    float XW = 1162;                       // the paper's width: narrower while the glass card on the right is open
    bool linesOpen = std::getenv("BATUTA_LINESOPEN") != nullptr, lowered = false;
    bool ownChordsKept = false;     // 1.64: you answered "Keep mine"
    // 1.70: the question about your own chords is asked once for what you recorded: answered (or left unanswered when you
    // go to another page) it stays answered until you record new chords or a new tune
    juce::String chordsAnswered; bool chordsAdopt = false, chordsAsking = false;
    int takesSeen = -1;   // 1.70.6: the question comes only after a recording (never when a song opens)
    static juce::String chordsKey(const Song& s) {
        int own = 0, tune = 0; for (auto& l : s.lines) { if (!l.on) continue; if (l.role == LineRole::Harmony || l.role == LineRole::Pad) own += (int) l.notes.size(); if (l.role == LineRole::Melody) tune += (int) l.notes.size(); }
        return s8(s.title) + "|" + juce::String(own) + "|" + juce::String(tune);
    }
    void visibilityChanged() override { if (!isVisible() && chordsAsking) { chordsAdopt = true; chordsAsking = false; } }
    bool ownChordsPicked = false;   // 1.38: you answered "Play my own"   // the env: for the screenshot tool
    bool panelShown() const { return true; }   // 1.70: the panel on the right is always there (Lines, Notes, Bars): the score never moves
    int pTab = 0;   // 1.70: the tab asked for when nothing is picked (0 Lines, 1 Notes, 2 Bars); 1.76: 3 Orchestrate
    int orchFirst = 0;   // 1.76: the first section shown in Orchestrate
    float rollBottom() const { return velLane ? 480.0f : 572.0f; }
    juce::Rectangle<float> roll() const { return {X0, RollY, XW, rollBottom() - RollY}; }
    juce::Rectangle<float> velArea() const { return {X0, 486, XW, 92}; }
    // buttons on the paper: white card with ink, ink when on
    void paperChip(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool on, bool hover) {
        g.setColour(on ? juce::Colour(0xff2A1C14) : juce::Colours::white.withAlpha(hover ? 0.8f : 0.5f)); g.fillRoundedRectangle(r, 6);   // 1.70: as the mockup
        g.setColour(on ? juce::Colour(0xff2A1C14) : juce::Colour(0xff3C2819).withAlpha(0.25f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1);
        g.setColour(on ? juce::Colour(0xffF3EADF) : juce::Colour(0xff2A1C14)); g.setFont(ui(12.0f));
        tDrawFittedText(g, t, r.reduced(6, 0).toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
    float rowH() const { return roll().getHeight() / (float) (hiPitch - loPitch); }
    float yOfPitch(int p) const { return roll().getBottom() - (float) (p - loPitch + 1) * rowH(); }
    int pitchAt(float y) const { return loPitch + (int) std::floor((roll().getBottom() - y) / rowH()); }
    double snapBeat(double b) const { if (snap <= 0) return b; return std::round(b / snap) * snap; }

    void tick() override {
        const auto& s = proc.doc().song;
        if (secEdge >= 0 && edgeMouseX >= 0) edgeGrow();   // 1.83.6: past the song's end while you hold the last section's edge
        else tl::fitView(tm, s);
        if ((proc.hostPlaying() || proc.previewing()) && juce::Time::getMillisecondCounter() - userViewMs > 6000) {   // follow the playhead (1.83.6: not for 6 s after you moved the view yourself: it bounced back)
            const double b = proc.playheadBeat();
            if (b > tm.start + tm.len * 0.92 || b < tm.start) tl::scroll(tm, s, b - tm.start - tm.len * 0.1);
        }
        if (orchView && ed.closeUpPart() >= 0 && !(proc.hostPlaying() || proc.previewing()) && secEdge < 0) return;   // 1.83.6: an instrument open covers the score: no need to redraw it 25 times a second (it lagged)
        repaint();
    }

    static inline const juce::Colour ink {0xff2A1A0E};   // 1.9: ink on the podium paper
    juce::String scoreName() const {
        const auto& d = proc.doc();
        const int si = sectionAt(d.plan, d.song.barAt(std::max(0.0, proc.playheadBeat())));
        return si >= 0 && (size_t) si < d.plan.sections.size() ? s8(d.plan.sections[(size_t) si].name) : s8(d.song.title);
    }
    void paint(juce::Graphics& g) override {
        beginHits(); velSliderR = {};
        {   // 1.84: the bottom bar's voice palette follows the view and what's picked
            const int pm = orchView ? 1 : voiceMode ? 2 : 0, sp = (int) selectedNotes.size();
            if (pm != ed.podiumMode || sp != ed.sketchPicked) { ed.podiumMode = pm; ed.sketchPicked = sp; juce::MessageManager::callAsync([sp2 = juce::Component::SafePointer<SketchView>(this)] { if (sp2) sp2->ed.repaintHeader(); }); }
        }
        const auto& d = proc.doc();
        const auto& s = d.song;
        if (!(secEdge >= 0 && edgeMouseX >= 0)) tl::fitView(tm, s);   // 1.83.6: not while the view grows past the song's end
        tm.x = X0; tm.w = XW;
        if (!fitted) fitPitches();
        X0 = orchView ? 140.0f : 88.0f; XW = 860.0f + 88.0f - X0;   // 1.70: the panel is always there. 1.82.2: Orchestration's names column is wider
        tm.x = X0; tm.w = XW;
        const float paperR = 962;
        if (lowered) {   // the score lowered: only its top edge, at the bottom of the hall
            auto edge = juce::Rectangle<float>(18, 542, paperR - 18, 44);
            juce::DropShadow(juce::Colours::black.withAlpha(0.5f), 20, {0, 6}).drawForRectangle(g, edge.toNearestInt());
            g.setColour(juce::Colour(0xffF2EBDD)); g.fillRoundedRectangle(edge, 4);
            label(g, U8("The score \xc2\xb7 ") + scoreName(), {34, 548, 400, 32}, 15, ink, juce::Justification::centredLeft, Weight::Semibold);
            auto up = juce::Rectangle<float>(paperR - 16 - 130, 549, 130, 30);
            paperChip(g, up, U8("\xe2\x96\xb4 raise the score"), false, isHover(up));
            hit(up, [this] { lowered = false; }, "Bring the score back up");
            if (panelShown()) paintPanel(g);
            hZoom.setVisible(false); vZoom.setVisible(false);
            return;
        }
        hZoom.setVisible(true); vZoom.setVisible(true);
        {   // the paper, like a real sheet on the stand
            auto paper = juce::Rectangle<float>(18, PaperY, paperR - 18, 584);   // 1.70: as the mockup: a flat cream sheet
            juce::DropShadow(juce::Colours::black.withAlpha(0.55f), 26, {0, 10}).drawForRectangle(g, paper.toNearestInt());
            g.setColour(juce::Colour(0xffF2EADD)); g.fillRoundedRectangle(paper, 10);
        }
        // ---- the tools, along the paper's top edge
        {
            const bool narrow = panelShown();
            float x = 34;
            const float ty = PaperY + 12, th = 28;
            juce::ignoreUnused(narrow);
            {   // 1.70: the title stays (the panel is always open now)
                const juce::String title = "The score";
                x = 32;
                g.setColour(ink); g.setFont(ui(15.0f, Weight::Semibold)); tDrawText(g, title, juce::Rectangle<float>(x, ty, 120, th), juce::Justification::centredLeft);
                x += textWidth(ui(15.0f, Weight::Semibold), title) + 14;
            }
            if (!orchView) {   // 1.82: the sketch's tools (in Orchestration: an instrument opened has its own)
            {   // 1.9: only the pencil. Without it the mouse picks and moves notes; Delete erases them
                auto r = juce::Rectangle<float>(x, ty, 62, th);
                paperChip(g, r, "Pencil", tool == Tool::Pencil, isHover(r));
                hit(r, [this] { tool = tool == Tool::Pencil ? Tool::Select : Tool::Pencil; }, "Draw notes (P). Off: click and drag to pick and move notes; Delete or Backspace erases them, right-click for more");
                x += 66;
            }
            x += 4;
            auto sn = juce::Rectangle<float>(x, ty, 104, th); x += 108;
            paperChip(g, sn, "Quantize " + gridName(qGrid) + U8(" \xe2\x96\xbe"), false, isHover(sn));
            if (snap > 0) { g.setColour(juce::Colour(0xff2C8FB0)); g.fillRect(sn.getX() + 6, sn.getBottom() - 3, sn.getWidth() - 12, 1.5f); }
            hit(sn, [this] { quantizeCard(); }, "The grid (1/4, 1/8, 1/16, triplets...), snapping while you draw and move, and quantizing the selected notes with a strength (Q)");
            auto ln = juce::Rectangle<float>(x, ty, 112, th); x += 116;
            const int dl = drawLineIndex();
            proc.liveLine.store(dl >= 0 ? (int) s.lines[(size_t) dl].role : -1);   // live: "only the instruments of this line"
            paperChip(g, ln, "", false, isHover(ln));
            if (dl >= 0) { g.setColour(lineColour(dl).darker(0.4f)); g.fillEllipse(ln.getX() + 9, ln.getCentreY() - 3.5f, 7, 7); }
            g.setColour(ink); g.setFont(ui(11.0f, Weight::Medium));
            tDrawFittedText(g, sentence(playLabel()) + U8(" \xe2\x96\xbe"), ln.withTrimmedLeft(dl >= 0 ? 20 : 8).withTrimmedRight(6).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
            hit(ln, [this, ln] { drawIntoMenu(ln); }, "What your keyboard plays live and the DAW's record fills: everything (split at " + noteNameLogic(proc.doc().plan.splitLive) + "), only one line (the tune, the second voice, the chords...) or one instrument. The pencil draws into the line (dot: "
                + (dl >= 0 ? s8(s.lines[(size_t) dl].name) : juce::String("the tune")) + ")");
            }
            {   // 1.82: Sketch (your lines) or Orchestration (every instrument, like a score). 1.84: and Voices (your sketch in voice colours)
                const float aw = textWidth(ui(12.0f), "Sketch") + 24, bw = textWidth(ui(12.0f), "Orchestration") + 24, cw = textWidth(ui(12.0f), "Voices") + 24;   // 1.82.5: as wide as their names, apart
                auto a = juce::Rectangle<float>(x, ty, aw, th), b = juce::Rectangle<float>(x + aw + 3, ty, bw, th), c = juce::Rectangle<float>(x + aw + 3 + bw + 3, ty, cw, th); x += aw + 3 + bw + 3 + cw + 4;
                paperChip(g, a, "Sketch", !orchView && !voiceMode, isHover(a)); paperChip(g, b, "Orchestration", orchView, isHover(b)); paperChip(g, c, "Voices", !orchView && voiceMode, isHover(c));
                hit(a, [this] { orchView = false; voiceMode = false; if (pTab == 3) pTab = 0; repaint(); }, "Your sketch: the lines you played (Tab)");
                hit(b, [this] { orchView = true; voiceMode = false; repaint(); }, "The orchestration: every instrument as a row, as it plays (Tab)");
                hit(c, [this] { enterVoices(); }, U8("Voices: your sketch in voice colours. Drag across notes, then press 1\xe2\x80\x93" "8 (or click a voice in the bottom bar) to say which voice they are; the panel shows who plays each one"));
            }
            if (!orchView) {
            auto vl = juce::Rectangle<float>(x, ty, 40, th); x += 44;
            paperChip(g, vl, "Vel", velLane, isHover(vl));
            hit(vl, [this] { velLane = !velLane; }, "Show the velocity lane: drag a stalk to change how hard a note is played");
            }
            auto fit = juce::Rectangle<float>(x, ty, 40, th); x += 44;
            paperChip(g, fit, "Fit", false, isHover(fit));
            hit(fit, [this] {
                const double s0 = tm.start, l0 = tm.len; const int lo0 = loPitch, hi0 = hiPitch;
                tl::zoom(tm, proc.doc().song, 1000, 0); fitPitches(); repaint();
                if (std::abs(tm.start - s0) < 1e-6 && std::abs(tm.len - l0) < 1e-6 && lo0 == loPitch && hi0 == hiPitch) ed.toast("Everything is already in view: the whole song and all your notes.", 3);
            }, "Show everything: the whole song and all your notes");
            auto lw = juce::Rectangle<float>(paperR - 16 - 118, ty, 118, th);
            // 1.70: no Lines button (the panel's Lines tab); on the right, which bars you see (Lower the score: in Keys)
            paintLights(g, paperR - 14, ty, th, x + 6);   // 1.82: the section's four lights (1.82.5: never over the tools)
            if (false) {
                const int b0 = std::max(0, s.barAt(tm.start)) + 1, b1 = std::min(s.bars, s.barAt(std::max(0.0, tm.start + tm.len - 1e-6)) + 1);
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));
                tDrawText(g, "bars " + juce::String(b0) + U8("\xe2\x80\x93") + juce::String(b1) + " of " + juce::String(s.bars), juce::Rectangle<float>(paperR - 14 - 200, ty, 200, th), juce::Justification::centredRight);
            }
        }
        // ---- ruler, key bar, chords
        // 1.47: where each section's name goes on the ruler (measured, as wide as its text): the bar numbers under it
        // step aside, so they never print through it
        std::vector<std::pair<size_t, juce::Rectangle<float>>> secNames;
        {
            const auto& plan = proc.doc().plan; const auto f = ui(10.5f, Weight::Semibold);
            for (size_t i = 0; i < plan.sections.size(); ++i) {
                const auto& sec = plan.sections[i];
                const double a = s.barStart(sec.startBar), b = s.barStart(sec.endBar);
                if (!tm.visible(a, b)) continue;
                const float xa = std::max(X0, tm.xOf(a)), xb = std::min(X0 + XW, tm.xOf(b));
                if (tm.xOf(a) < X0 - 1 || xb - xa <= 40) continue;
                const float w = std::min({juce::GlyphArrangement::getStringWidth(f, s8(sec.name)) + 4.0f, 160.0f, xb - xa - 30});
                secNames.push_back({i, juce::Rectangle<float>(xa + 6, RulerY - 17, w, 14)});
            }
        }
        {   // the bar numbers, in ink
            const float h = 16;
            float tsEnd = -1e9f;   // 1.83.2: where a time signature's label ends (the bar numbers under it wait)
            for (int b = 0; b < s.bars; ++b) {
                const double a = s.barStart(b), e = s.barStart(b + 1);
                if (!tm.visible(a, e)) continue;
                const float xa = tm.xOf(a), xb = tm.xOf(e);
                const bool in = ed.selFrom >= 0 && b >= ed.selFrom && b < ed.selTo;
                if (in) { g.setColour(juce::Colour(0xff2C8FB0).withAlpha(0.14f)); g.fillRect(juce::Rectangle<float>(xa, RulerY, xb - xa, h).getIntersection({X0, RulerY, XW, h})); }
                if (xa < X0 - 1) continue;
                g.setColour(ink.withAlpha(0.35f)); g.drawVerticalLine((int) xa, RulerY + h * 0.45f, RulerY + h);
                const auto numR = juce::Rectangle<float>(xa + 2, RulerY, 6.0f * (float) juce::String(b + 1).length() + 4.0f, h);
                const bool underName = false; juce::ignoreUnused(numR);   // 1.70: the names have their own row
                if ((xb - xa > 14 || b % 4 == 0) && !underName && xa + 3 >= tsEnd) { g.setColour(in ? juce::Colour(0xff1F6F8C) : juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, juce::String(b + 1), juce::Rectangle<float>(xa + 3, RulerY, 40, h), juce::Justification::centredLeft); }
                const bool firstShown = orchView && xa >= X0 - 1 && (b == 0 || tm.xOf(s.barStart(b - 1)) < X0 - 1);   // 1.83: Orchestration shows the time signature where the view starts, too
                if ((b > 0 && (s.numAt(b) != s.numAt(b - 1) || s.denAt(b) != s.denAt(b - 1))) || firstShown) { g.setColour(juce::Colour(0xffB5452F)); g.setFont(mono(8.5f)); const float tx = xa + 10 + 6.0f * (float) juce::String(b + 1).length(); tDrawText(g, juce::String(s.numAt(b)) + "/" + juce::String(s.denAt(b)), juce::Rectangle<float>(tx, RulerY, 40, h), juce::Justification::centredLeft); tsEnd = tx + 6.0f * (float) (juce::String(s.numAt(b)).length() + juce::String(s.denAt(b)).length() + 1) + 4; }
            }
        }
        // the sections: a thin band in each section's colour (the same as in Sections and Ideas), its name where it starts
        {
            const auto& plan = proc.doc().plan;
            for (size_t i = 0; i < plan.sections.size(); ++i) {
                const auto& sec = plan.sections[i];
                const double a = s.barStart(sec.startBar), b = s.barStart(sec.endBar);
                if (!tm.visible(a, b)) continue;
                const float xa = std::max(X0, tm.xOf(a)), xb = std::min(X0 + XW, tm.xOf(b));
                if (xb - xa < 3) continue;
                g.setColour(sectionColour((int) i)); g.fillRect(xa + 1, RulerY - 18, xb - xa - 2, 3.0f);
                for (auto& sn : secNames) if (sn.first == i) {
                    g.setColour(sectionColour((int) i).darker(0.35f)); g.setFont(ui(10.5f, Weight::Semibold));
                    tDrawText(g, s8(sec.name), sn.second, juce::Justification::centredLeft, true);
                    // 1.82: its four lights, after its name: the whole song's at a glance
                    const auto lt = lightsOf(plan, sec);
                    float dx = sn.second.getRight() + 5;
                    for (int k = 0; k < 4; ++k) if (dx + 6 < xb) { g.setColour(lightColour(k).darker(k == 0 ? 0.45f : 0.1f).withAlpha(lt[(size_t) k] ? 1.0f : 0.18f)); g.fillEllipse(dx, sn.second.getCentreY() - 2.5f, 5, 5); dx += 7; }
                }
            }
        }
        tl::loopBar(g, tm, proc.loopOn, proc.loopFrom, proc.loopTo, RulerY - 22);
        { std::vector<juce::Rectangle<float>> av; for (auto& sn : secNames) av.push_back(sn.second.expanded(2, 0));
          tl::tempoMarks(g, tm, s, RulerY, 16, juce::Colour(0xffB8601A), RulerY + 2, 17, av, juce::Colour(0xffF3EBDD)); }   // 1.65: the tempo changes on the Podium ruler
        if (!s.hits.empty()) {   // 1.79: your hit points: a red flag on the ruler and a thin line down the roll (click: the Hit points card)
            const bt::TempoMap tmap(s);
            for (auto& h : s.hits) {
                const double b = tmap.beatAt(h.sec);
                if (b < tm.start - 1e-6 || b > tm.start + tm.len + 1e-6) continue;
                const float hx = tm.xOf(b);
                g.setColour(juce::Colour(0xffE85C46).withAlpha(h.accent ? 0.55f : 0.3f)); g.fillRect(hx, (float) RulerY, 1.2f, (float) (getHeight() - RulerY - 60));
                juce::Path f; f.startNewSubPath(hx, (float) RulerY - 10); f.lineTo(hx + 9, (float) RulerY - 6); f.lineTo(hx, (float) RulerY - 2); f.closeSubPath();
                g.setColour(juce::Colour(0xffE85C46).withAlpha(h.accent ? 1.0f : 0.6f)); g.fillPath(f);
                hit(juce::Rectangle<float>(hx - 3, (float) RulerY - 12, 14, 12), [this] { ed.showOverlay(makeHitPointsCard(ed)); }, (h.name.empty() ? juce::String("A hit point") : s8(h.name)) + U8(" (") + juce::String(h.sec, 2) + U8(" s): click for the hit points"));
            }
        }
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(zetta(7, false, 0.1f));
        tDrawText(g, "KEY", juce::Rectangle<float>(30, KeyY, 54, 20), juce::Justification::centredLeft);
        tDrawText(g, "CHORD", juce::Rectangle<float>(30, ChordY, 54, 28), juce::Justification::centredLeft);
        for (auto& k : s.keys) {
            const double a = s.barStart(k.startBar), b = s.barStart(k.endBar);
            if (!tm.visible(a, b)) continue;
            auto r = juce::Rectangle<float>(std::max(X0, tm.xOf(a)), KeyY, std::min(X0 + XW, tm.xOf(b)) - std::max(X0, tm.xOf(a)), 20);
            if (isHover(r)) { g.setColour(ink.withAlpha(0.05f)); g.fillRoundedRectangle(r, 4); }
            g.setColour(k.userSet ? juce::Colour(0xffC0392B).withAlpha(0.35f) : ink.withAlpha(0.22f)); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1);
            g.setColour(juce::Colour(0xff2A1C14)); g.setFont(ui(12.0f, Weight::Semibold));
            tDrawText(g, s8(keyText(k.tonic, k.mode)), r.reduced(9, 0), juce::Justification::centredLeft, true);
            if (r.getWidth() > 200) {
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f));
                tDrawText(g, k.userSet ? juce::String(s.fromMarkers ? "from Sonotation" : "set by you") : juce::String(juce::roundToInt(k.sure * 100)) + "% sure", r.reduced(10, 0), juce::Justification::centredRight);
            }
            const int a0 = k.startBar, b0 = k.endBar;
            hit(r, [this, a0, b0] { ed.showKeyCard(a0, b0); }, "Click to change the key here (transpose or just set it)");
        }
        for (size_t ci = 0; ci < s.chords.size(); ++ci) {
            const auto& c = s.chords[ci];
            if (!c.chord.valid()) continue;
            // 1.70: a chord that lasts several bars is one box across them (before: the same name again in every bar)
            size_t last = ci;
            while (last + 1 < s.chords.size()) {
                const auto& nx = s.chords[last + 1];
                if (!nx.chord.valid() || nx.name != c.name || nx.roman != c.roman || nx.edited != c.edited || std::abs(nx.start - s.chords[last].end) > 1e-3) break;
                ++last;
            }
            const double cEnd = s.chords[last].end; const int lastBar = s.chords[last].bar;
            const size_t first = ci; ci = last;
            juce::ignoreUnused(first);
            if (!tm.visible(c.start, cEnd)) continue;
            const float xa = std::max(X0, tm.xOf(c.start)), xb = std::min(X0 + XW, tm.xOf(cEnd));
            auto r = juce::Rectangle<float>(xa + 1, ChordY, xb - xa - 3, 28);
            if (r.getWidth() < 6) continue;
            const bool picked = ed.hasSelection() && std::abs(c.start - pickedChordAt) < 1e-6 && c.bar >= ed.selFrom && c.bar < ed.selTo;   // 1.63: the chord you clicked
            const bool sel = ed.hasSelection() && lastBar >= ed.selFrom && c.bar < ed.selTo && (pickedChordAt < 0 || picked || ed.selTo - ed.selFrom > 1);
            if (sel || isHover(r)) { g.setColour(sel ? juce::Colour(0xff2C8FB0).withAlpha(0.14f) : ink.withAlpha(0.05f)); g.fillRoundedRectangle(r, 3); }
            g.setColour(ink.withAlpha(0.25f)); g.drawVerticalLine((int) r.getX() - 1, r.getY() + 4, r.getBottom() - 4);
            if (r.getWidth() > 26) {
                { typo::Quiet q; labelFit(g, s8(c.name), r.reduced(5, 0).withHeight(15), 12.0f, 9.0f, c.edited ? juce::Colour(0xffB5452F) : juce::Colour(0xff2A1C14), juce::Justification::centredLeft, Weight::Semibold); }   // 1.24: a little smaller in a short chord
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, s8(c.roman), r.reduced(5, 0).withTrimmedTop(15).withHeight(13), juce::Justification::centredLeft, true);
            }
            const int bar = c.bar, barEnd = lastBar + 1; const double cAt = c.start;
            hitE(r, [this, bar, barEnd, cAt, r] (const juce::MouseEvent& e) {
                if (e.mods.isShiftDown() && ed.hasSelection()) { ed.select(std::min(ed.selFrom, bar), std::max(ed.selTo, barEnd)); pickedChordAt = -1; }
                else { ed.select(bar, barEnd); pickedChordAt = barEnd - bar > 1 ? -1 : cAt; }   // 1.63: this chord, also when the bar has several (1.70: all its bars)
                selectedNotes.clear();
                if (e.getNumberOfClicks() > 1) chordMenu(r.translated(0, -150));   // double-click: correct this chord
                repaint();
            }, "Click a chord to pick it (Shift: add bars). Double-click: correct this chord. Drag the line between two chords: one lasts longer, the other shorter");
        }
        {   // 1.72: the line between two chords, under the mouse or being dragged
            const int he = dragKind == DragKind::ChordEdge ? -1 : chordEdgeAt(mouse);
            if (he >= 0) { const float x = tm.xOf(s.chords[(size_t) he].end); g.setColour(juce::Colour(0xff2C8FB0)); g.fillRoundedRectangle(x - 1.5f, ChordY + 3, 3, 22, 1.5f); }
            if (dragKind == DragKind::ChordEdge && chordDragAt >= 0) {
                const float x0 = tm.xOf(chordDragFrom), x1 = tm.xOf(chordDragAt);
                g.setColour(juce::Colour(0xff2C8FB0).withAlpha(0.16f)); g.fillRect(juce::Rectangle<float>(std::min(x0, x1), ChordY, std::abs(x1 - x0), rollBottom() - ChordY));
                g.setColour(juce::Colour(0xff2C8FB0)); g.fillRect(x1 - 1.0f, ChordY, 2.0f, rollBottom() - ChordY);
                const int b = s.barAt(chordDragAt + 1e-6); const double bl = std::max(1e-6, s.beatLen(b)); const double beat = (chordDragAt - s.barStart(b)) / bl + 1;
                juce::String lab = juce::String(b + 1) + "." + (std::abs(beat - std::round(beat)) < 1e-6 ? juce::String((int) std::lround(beat)) : juce::String(beat, 2));
                g.setFont(mono(10.0f)); const float w = textWidth(mono(10.0f), lab) + 10;
                auto lr = juce::Rectangle<float>(x1 + 4, ChordY - 16, w, 15);
                g.setColour(juce::Colour(0xff2C8FB0)); g.fillRoundedRectangle(lr, 3);
                g.setColour(juce::Colours::white); tDrawText(g, lab, lr, juce::Justification::centred);
            }
        }
        {   // 1.70: the beats (1.2, 1.3...) under the chords, when a bar is wide enough
            g.setColour(juce::Colour(0xffB0A08A)); g.setFont(mono(9.5f));
            for (int b = 0; b < s.bars; ++b) {
                const double a = s.barStart(b), e = s.barStart(b + 1), bl = s.beatLen(b);
                if (!tm.visible(a, e) || tm.xOf(e) - tm.xOf(a) < 100 || tm.xOf(a + bl) - tm.xOf(a) < 36) continue;   // 1.82.2: and each beat wide enough for its number
                int k = 2;
                for (double q = a + bl; q < e - 1e-6; q += bl, ++k) { const float qx = tm.xOf(q); if (qx > X0 && qx < X0 + XW - 20) tDrawText(g, juce::String(b + 1) + "." + juce::String(k), juce::Rectangle<float>(qx + 3, ChordY + 24, 30, 13), juce::Justification::centredLeft); }
            }
        }
        // ---- 1.82: the orchestration, every instrument as a row
        if (orchView) {
            {   // 1.82.2: the zoom, as in Sketch: time along the bottom (the same for both views), the rows' size down the side
                const auto SA = scoreArea(), T = tempoLane();
                hZoom.setBounds((int) (SA.getRight() - 196), (int) (SA.getBottom() - 24), 160, 20); juce::ignoreUnused(T);   // 1.83: in the score's corner (the tempo lane can be hidden)
                vZoom.setBounds((int) (SA.getRight() - 26), (int) (SA.getY() + 8), 20, 140);
                hZoom.setValue(zoomValue(tm.len, tl::viewTotal(s), 2.0));
                vZoom.setValue(std::log2(rowZoom) / 4.0f + 0.25f);
                hZoom.setVisible(true); vZoom.setVisible(true);
            }
            paintScore(g);
            if (ed.showCurves) paintCurveLanes(g);
            if (ed.showTempo) paintTempoLane(g);
            paintEdgeGhost(g);
            if (panelShown()) paintPanel(g);
            return;
        }
        // ---- the roll
        auto R = roll();
        hZoom.setBounds((int) (R.getRight() - 172), (int) (R.getBottom() - 30), 160, 20);
        vZoom.setBounds((int) (R.getRight() - 30), (int) (R.getY() + 12), 20, 140);
        hZoom.setValue(zoomValue(tm.len, tl::viewTotal(s), 2.0));
        vZoom.setValue(zoomValue((double) (hiPitch - loPitch), 96.0, 12.0));
        paintKeys(g, R);
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(R.toNearestInt());
            // grid
            for (int b = 0; b <= s.bars; ++b) {
                const double a = s.barStart(b);
                if (a < tm.start - 4 || a > tm.start + tm.len) continue;
                g.setColour(ink.withAlpha(0.32f)); g.drawVerticalLine((int) tm.xOf(a), R.getY(), R.getBottom());
                const double bl = s.beatLen(b);
                const double b1 = s.barStart(b + 1);
                const bool sixteenths = tm.xOf(a + bl) - tm.xOf(a) > 36;   // 1.70: the sixteenths, faint, when there is room
                if (sixteenths) for (double q = a + bl * 0.25; q < b1 - 1e-6; q += bl * 0.25) { g.setColour(ink.withAlpha(0.05f)); g.drawVerticalLine((int) tm.xOf(q), R.getY(), R.getBottom()); }
                for (double q = a + bl; q < b1 - 1e-6; q += bl) { g.setColour(ink.withAlpha(0.14f)); g.drawVerticalLine((int) tm.xOf(q), R.getY(), R.getBottom()); }
            }
            if (ed.hasSelection()) {
                const float xa = tm.xOf(s.barStart(ed.selFrom)), xb = tm.xOf(s.barStart(ed.selTo));
                g.setColour(juce::Colour(0xff2C8FB0).withAlpha(0.08f)); g.fillRect(xa, R.getY(), xb - xa, R.getHeight());
                g.setColour(juce::Colour(0xff2C8FB0).withAlpha(0.6f)); g.drawVerticalLine((int) xa, R.getY(), R.getBottom()); g.drawVerticalLine((int) xb, R.getY(), R.getBottom());
            }
            for (int p = loPitch; p < hiPitch; ++p) if (p % 12 == 0) { g.setColour(ink.withAlpha(0.18f)); g.drawHorizontalLine((int) (yOfPitch(p) + rowH()), R.getX(), R.getRight()); }
            // the orchestra, faintly
            if (false) {
                const auto& A = proc.arrangement();
                for (int p = 0; p < kParts; ++p)
                    for (auto& n : A.parts[(size_t) p]) {
                        if (!tm.visible(n.start, n.start + n.len) || n.pitch < loPitch || n.pitch >= hiPitch) continue;
                        g.setColour(partColour(p).darker(0.4f).withAlpha(0.28f));
                        g.fillRoundedRectangle(tm.xOf(n.start), yOfPitch(n.pitch) + 1, std::max(2.0f, (float) (n.len / tm.len) * tm.w - 1), std::max(2.0f, rowH() - 2), 1.5);
                    }
            }
            {   // 1.2: outside the range of the instruments that answer: dimmed
                juce::String who; const auto [lo, hi] = answerRange(who);
                if (lo >= 0) {
                    const float yTop = juce::jlimit(R.getY(), R.getBottom(), yOfPitch(std::min(hi, hiPitch - 1))), yBot = juce::jlimit(R.getY(), R.getBottom(), yOfPitch(std::max(lo, loPitch)) + rowH());
                    g.setColour(juce::Colour(0xff6B4E30).withAlpha(0.16f));
                    if (yTop > R.getY()) g.fillRect(R.withBottom(yTop));
                    if (yBot < R.getBottom()) g.fillRect(R.withTop(yBot));
                }
            }
            // 1.2: the chords Batuta reads from your tune (you have no chords or bass yet), faintly, as notes
            if (chordsFromTune(s)) {
                for (auto& [r, n] : suggestedChordNotes(s)) {
                    if (!tm.visible(n.start, n.start + n.len) || n.pitch < loPitch || n.pitch >= hiPitch) continue;
                    auto rr = noteRect(n);
                    const juce::Colour c = r == LineRole::Bass ? juce::Colour(0xffFACEA7) : juce::Colour(0xff9BEA6E);
                    g.setColour(c.withAlpha(0.16f)); g.fillRoundedRectangle(rr, 2.5);
                    g.setColour(c.withAlpha(0.55f)); g.drawRoundedRectangle(rr.reduced(0.5f), 2.5, 1.0f);
                }
            }
            // your notes
            for (int li = 0; li < (int) s.lines.size(); ++li) {
                const auto& l = s.lines[(size_t) li];
                const auto c = lineColour(li);
                for (auto& n0 : l.notes) {
                    SNote n = n0;
                    const bool sel = selectedNotes.count({li, n.id}) > 0;
                    if (sel && dragging) applyDrag(n);
                    if (!tm.visible(n.start, n.start + n.len) || n.pitch < loPitch || n.pitch >= hiPitch) continue;
                    auto r = noteRect(n);
                    const float a = l.on ? 1.0f : 0.22f;
                    if (sel) { g.setColour(ink.withAlpha(0.95f)); g.fillRoundedRectangle(r.expanded(1.6f), 3); }
                    auto c2 = c;   // 1.38: the line's own colour (no darkening: they stay apart)
                    if ((pTab == 3 || showVoices || voiceMode) && l.player < 0 && proc.doc().plan.orchVoices > 0) {   // 1.76 Orchestrate: each note in its voice's colour (1.83.5: in Sketch too, Voice colours on)
                        const auto& vo = proc.doc().plan.voiceOf; auto it = vo.find(n.id);
                        c2 = it != vo.end() ? kVoiceCol[it->second % 8] : juce::Colour(0xffB5A79A);
                        if (auto al = proc.doc().plan.voiceAlso.find(n.id); al != proc.doc().plan.voiceAlso.end()) {   // shared: half in each voice's colour
                            g.setColour(kVoiceCol[al->second % 8].withAlpha(a)); g.fillRoundedRectangle(r.withTrimmedTop(r.getHeight() * 0.5f), 2.5f);
                            g.setGradientFill(juce::ColourGradient(c2.brighter(0.15f).withAlpha(a), 0, r.getY(), c2.withAlpha(a), 0, r.getCentreY(), false));
                            g.fillRoundedRectangle(r.withHeight(r.getHeight() * 0.5f + 1), 2.5f);
                            continue;
                        }
                    }
                    g.setGradientFill(juce::ColourGradient(c2.brighter(0.15f).withAlpha(a), 0, r.getY(), c2.darker(0.15f).withAlpha(a), 0, r.getBottom(), false));
                    g.fillRoundedRectangle(r, 2.5);
                    g.setColour(ink.withAlpha(0.35f * a)); g.drawRoundedRectangle(r.reduced(0.4f), 2.5, 0.8f);
                }
            }
            if (voiceMode) paintVoiceTags(g, R);   // 1.84
            // the take you're recording right now
            {
                const auto& tk = proc.take();
                const double now = proc.playheadBeat();
                auto drawTake = [&] (const SNote& n) {
                    if (!tm.visible(n.start, n.start + n.len) || n.pitch < loPitch || n.pitch >= hiPitch) return;
                    auto r = noteRect(n);
                    juce::DropShadow(juce::Colour(0xffFF7AD9).withAlpha(0.8f), 8, {0, 0}).drawForRectangle(g, r.toNearestInt());
                    g.setColour(juce::Colour(0xffFFD0F5)); g.fillRoundedRectangle(r, 2.5);
                };
                for (auto& n : tk.notes) drawTake(n);
                for (auto& [k, n0] : tk.open) { SNote n = n0; n.len = std::max(0.05, now - n.start); drawTake(n); }
            }
            // rubber band and new note
            if (band) { auto br = juce::Rectangle<float>(bandFrom, bandTo); g.setColour(audio.withAlpha(0.12f)); g.fillRect(br); g.setColour(audio.withAlpha(0.7f)); g.drawRect(br, 1); }
            if (drawingNote) { auto r = noteRect(newNote); g.setColour(juce::Colour(0xffFFC94A)); g.fillRoundedRectangle(r, 2.5); }
            tl::playhead(g, tm, proc.playheadBeat(), R.getY(), R.getBottom(), proc.hostPlaying() || proc.previewing(), juce::Colour(0xffD9503F));
        }
        // 1.38: once you chose "Play my own" (or record into a Chords line), the question goes away until the suggestions
        // are gone and come back (a new tune with no chords under it)
        const bool suggesting = chordsFromTune(s);
        if (!suggesting) ownChordsPicked = false;
        if (!hasOwnChordsAndTune(s)) ownChordsKept = false;
        const auto& dq = proc.doc();
        const bool intoChords = dq.plan.liveTarget == 1 && dq.song.recInto >= 0 && dq.song.recInto < (int) dq.song.lines.size() && dq.song.lines[(size_t) dq.song.recInto].role == LineRole::Harmony;
        // 1.64: your own chords and a tune: keep yours, or Batuta's (from your tune). Before, Batuta kept asking whether to keep
        // its chords (for the bars where only your tune plays) as if you had none
        const bool ownAndTune = hasOwnChordsAndTune(s);
        if (chordsAdopt) { chordsAnswered = chordsKey(s); chordsAdopt = false; takesSeen = proc.takesDone.load(); }
        chordsAsking = false;
        const bool recNow = proc.hostRecording() || proc.capturing();
        if (takesSeen < 0) takesSeen = proc.takesDone.load();   // 1.70.6: what was there when the song opened is never asked about
        if (!recNow && proc.takesDone.load() != takesSeen && !ownAndTune) takesSeen = proc.takesDone.load();   // a take with no question to ask
        if (!recNow && proc.takesDone.load() != takesSeen && ownAndTune && !ownChordsKept && chordsAnswered != chordsKey(s) && !intoChords) {
            chordsAsking = true;
            auto br = juce::Rectangle<float>(R.getX() + 8, R.getY() + 8, 700, 34);
            g.setColour(juce::Colour(0xff0B1A14).withAlpha(0.94f)); g.fillRoundedRectangle(br, 4);
            g.setColour(juce::Colour(0xff9BEA6E).withAlpha(0.7f)); g.drawRoundedRectangle(br.reduced(0.5f), 4, 1);
            g.setColour(text); g.setFont(ui(11.5f, Weight::Medium));
            tDrawText(g, U8("You played your own chords: keep them, or use Batuta's?"), br.withTrimmedLeft(12).withTrimmedRight(246), juce::Justification::centredLeft, true);
            auto k1 = juce::Rectangle<float>(br.getRight() - 240, br.getY() + 5, 100, 24), k2 = juce::Rectangle<float>(br.getRight() - 134, br.getY() + 5, 126, 24);
            chip(g, k1, "Keep mine", ChipStyle::On, isHover(k1), 7, 7);
            chip(g, k2, U8("Batuta's chords"), ChipStyle::Off, isHover(k2), 7, 7);
            hit(k1, [this] { chordsAdopt = true; repaint(); }, "Your chords stay as you played them");
            hit(k2, [this] {
                int n = 0; proc.edit("Batuta's chords", [&n] (Doc& d) { n = replaceWithSuggestedChords(d.song); analyse(d.song); });
                chordsAdopt = true;
                ed.toast(n > 0 ? U8("Batuta's chords from your tune replace yours: the Chords and Bass lines (") + juce::String(n) + U8(" notes). Cmd+Z to undo.") : juce::String(U8("Batuta found no chords to suggest for your tune.")), 7);
            }, "Replace your Chords and Bass lines with chords Batuta writes for your tune (Cmd+Z to undo)");
        }
        else if (!(proc.hostRecording() || proc.capturing()) && suggesting && !ownChordsPicked && !intoChords) {   // 1.2: keep Batuta's chords, or play your own
            auto br = juce::Rectangle<float>(R.getX() + 8, R.getY() + 8, 660, 34);
            g.setColour(juce::Colour(0xff0B1A14).withAlpha(0.94f)); g.fillRoundedRectangle(br, 4);
            g.setColour(juce::Colour(0xff9BEA6E).withAlpha(0.7f)); g.drawRoundedRectangle(br.reduced(0.5f), 4, 1);
            g.setColour(text); g.setFont(ui(11.5f, Weight::Medium));
            tDrawText(g, U8("Batuta suggests these chords. Keep them, or play your own rhythm?"), br.withTrimmedLeft(12).withTrimmedRight(232), juce::Justification::centredLeft, true);
            auto k1 = juce::Rectangle<float>(br.getRight() - 226, br.getY() + 5, 100, 24), k2 = juce::Rectangle<float>(br.getRight() - 120, br.getY() + 5, 112, 24);
            chip(g, k1, "Keep them", ChipStyle::On, isHover(k1), 7, 7);
            chip(g, k2, "Play my own", ChipStyle::Off, isHover(k2), 7, 7);
            hit(k1, [this] {
                int n = 0; proc.edit("Keep Batuta's chords", [&n] (Doc& d) { n = keepSuggestedChords(d.song); analyse(d.song); });
                chordsAdopt = true;   // 1.70: Batuta's chords, kept: no question after it about "your own" chords
                ed.toast(U8("Batuta's chords are yours now: the Chords and Bass lines (") + juce::String(n) + U8(" notes). Change any of them. Cmd+Z to undo."), 6);
            }, "Write them into a Chords line and a Bass line: you see them and can change them");
            hit(k2, [this] {
                ownChordsPicked = true;
                recordInto(LineRole::Harmony, "Chords");
                ed.toast(U8("Your keyboard now plays your Chords line: press REC and play your rhythm section (the tune keeps playing)."), 7);
            }, "Record your own chords: the keyboard goes to your Chords line");
        }
        if (proc.hostRecording() || proc.capturing()) {
            const auto& sg = proc.doc().song;
            const juce::String where = sg.recInto >= 0 && sg.recInto < (int) sg.lines.size() ? "INTO " + s8(sg.lines[(size_t) sg.recInto].name).toUpperCase() : proc.doc().plan.liveTarget == 4 ? juce::String("SMART: BASS, CHORDS, LEAD") : juce::String("SPLIT AT ") + noteNameLogic(proc.doc().plan.splitLive);
            auto rr = juce::Rectangle<float>(R.getX() + 8, R.getY() + 8, 330, 24);
            g.setColour(juce::Colour(0xff2A0C12).withAlpha(0.9f)); g.fillRoundedRectangle(rr, 4);
            g.setColour(rec); g.drawRoundedRectangle(rr.reduced(0.5f), 4, 1);
            g.fillEllipse(rr.getX() + 10, rr.getCentreY() - 4, 8, 8);
            g.setColour(juce::Colour(0xffFFB3B3)); g.setFont(zetta(7, false, 0.16f));
            tDrawText(g, (proc.hostRecording() ? "RECORDING " : "CAPTURING ") + U8("\xc2\xb7 ") + where + U8(" \xc2\xb7 ") + (sg.recReplace ? "REPLACE" : "ON TOP"), rr.withTrimmedLeft(26), juce::Justification::centredLeft, true);
        }
        if (dragging && dragKind == DragKind::Move && !selectedNotes.empty()) {
            // label with the note, bar and velocity of the note you grabbed
            SNote n = grabbed; applyDrag(n);
            auto r = noteRect(n);
            const int bar = s.barAt(n.start + 1e-6);
            const double beatIn = (n.start - s.barStart(bar)) / s.beatLen(bar) + 1;
            const juce::String t = noteNameLogic(n.pitch) + U8(" \xc2\xb7 bar ") + juce::String(bar + 1) + "." + juce::String(beatIn, 2).trimCharactersAtEnd("0").trimCharactersAtEnd(".") + U8(" \xc2\xb7 vel ") + juce::String(n.vel);
            auto lr = juce::Rectangle<float>(r.getRight() + 10, r.getY() - 22, textWidth(mono(10), t) + 16, 20);
            g.setColour(raised); g.fillRoundedRectangle(lr, 4); g.setColour(line2); g.drawRoundedRectangle(lr, 4, 1);
            g.setColour(text); g.setFont(mono(10)); tDrawText(g, t, lr, juce::Justification::centred);
        }
        // ---- velocity lane
        if (velLane) {
            auto V = velArea();
            g.setColour(juce::Colour(0xff3C2819).withAlpha(0.06f)); g.fillRoundedRectangle(V, 5);
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(zetta(7, false, 0.1f)); tDrawText(g, "VEL", juce::Rectangle<float>(30, V.getY() + 8, 54, 12), juce::Justification::centredLeft);
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(V.toNearestInt());
            for (int li = 0; li < (int) s.lines.size(); ++li) {
                const auto& l = s.lines[(size_t) li];
                if (!l.on) continue;
                for (auto& n0 : l.notes) {
                    SNote n = n0;
                    const bool sel = selectedNotes.count({li, n.id}) > 0;
                    if (sel && dragging) applyDrag(n);
                    if (!tm.visible(n.start, n.start + 0.01)) continue;
                    const float x = tm.xOf(n.start) + 2, h = (float) n.vel / 127.0f * (V.getHeight() - 10);
                    const auto c = sel ? ink : lineColour(li).withAlpha(0.85f);
                    g.setColour(c); g.fillRect(x, V.getBottom() - h, 2.5f, h);
                    g.fillEllipse(x - 2.5f, V.getBottom() - h - 3.5f, 7, 7);
                }
            }
        }
        // ---- the glass card on the right: your lines, the bars you picked, the notes you picked
        paintEdgeGhost(g);
        if (panelShown()) paintPanel(g);
    }

    // ---------------------------------------------------------------- 1.76 ORCHESTRATE (the Podium's fourth tab)
    // your sketch's notes in their voices' colours; select notes and move them to a voice; each section and who plays
    // each voice there. Click a section's name: the Sections window. Click a voice, or Edit: the Orchestrate card
    // 1.83.5 VOICE COLOURS: instrument combinations for one voice (Batuta's, and the ones you save)
    struct VCol { juce::String name; std::vector<int> parts; };
    static juce::File vcolFile() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Batuta").getChildFile("voice colours.txt"); }
    static std::vector<VCol> builtInVCols() {
        return {{"Violins I and II", {V1, V2}}, {"Violins and flute", {V1, V2, Fl}}, {"Flute and oboe", {Fl, Ob}}, {"Flute, oboe and clarinet", {Fl, Ob, Cl}},
                {"Horn", {Hn}}, {"Horn and cello", {Hn, Vc}}, {"Trumpet and horn", {Tp, Hn}}, {"Violas and clarinet", {Va, Cl}},
                {"Cellos and bassoon", {Vc, Bn}}, {"Cellos and basses", {Vc, Cb}}, {"Low brass (trombone, tuba)", {Tb, Tu}}, {"All the strings", {V1, V2, Va, Vc, Cb}}};
    }
    static std::vector<VCol> myVCols() {
        std::vector<VCol> v;
        for (auto& line : juce::StringArray::fromLines(vcolFile().loadFileAsString())) {
            if (!line.contains("|")) continue;
            VCol c; c.name = line.upToFirstOccurrenceOf("|", false, false);
            for (auto& t : juce::StringArray::fromTokens(line.fromFirstOccurrenceOf("|", false, false), ",", "")) { const int p = t.getIntValue(); if (p >= 0 && p < kParts) c.parts.push_back(p); }
            if (!c.parts.empty() && c.name.isNotEmpty()) v.push_back(c);
        }
        return v;
    }
    static void saveVCol(const juce::String& name, const std::vector<int>& ps) {
        auto f = vcolFile(); f.getParentDirectory().createDirectory();
        juce::String line = name.removeCharacters("|\n") + "|"; for (size_t i = 0; i < ps.size(); ++i) line << (i ? "," : "") << ps[i];
        f.appendText(line + "\n");
    }
    void setVoicePlayers(int si, int k, std::vector<int> ps, const juce::String& what) {
        proc.edit(what, [si, k, ps] (Doc& dd) {
            auto& pl = dd.plan;
            if (si < 0 || si >= (int) pl.sections.size() || k < 0 || k >= pl.orchVoices) return;
            auto& sc = pl.sections[(size_t) si];
            const bool was = [&] { for (auto& c : sc.orch) if (!c.players.empty()) return true; return false; }();
            if ((int) sc.orch.size() < pl.orchVoices) sc.orch.resize((size_t) pl.orchVoices);
            sc.orch[(size_t) k].players = ps;
            if (!was && !ps.empty()) { sc.ownAround = true; if (sc.ownName.empty()) sc.ownName = "Your orchestration"; }   // the first voice you give: the idea plays around it
            bool any = false; for (auto& c : sc.orch) any |= !c.players.empty();
            if (!any) unorchestrate(sc);
        });
        repaint();
    }
    void voicePlayersMenu(int si, int k, juce::Rectangle<float> where) {
        const auto& pl = proc.doc().plan;
        if (si < 0 || si >= (int) pl.sections.size() || k < 0 || k >= pl.orchVoices) return;
        const auto& sc = pl.sections[(size_t) si];
        const std::vector<int> cur = k < (int) sc.orch.size() ? sc.orch[(size_t) k].players : std::vector<int> {};
        juce::PopupMenu m;
        m.addSectionHeader("Voice " + juce::String(k + 1) + " in " + s8(sc.name) + U8(": who plays it (the first leads)"));
        juce::PopupMenu cols; const auto bi = builtInVCols(); const auto mineC = myVCols();
        for (int i = 0; i < (int) bi.size(); ++i) cols.addItem(30000 + i, bi[(size_t) i].name);
        if (!mineC.empty()) { cols.addSeparator(); cols.addSectionHeader("Yours"); for (int i = 0; i < (int) mineC.size(); ++i) cols.addItem(31000 + i, mineC[(size_t) i].name); }
        m.addSubMenu("A colour", cols);
        m.addSeparator();
        addInstrumentItems(m, 1000, [] (int p) { return !isDrum(p) && p != Ti && !partDuplicate(p); }, [&] (int p) { return std::find(cur.begin(), cur.end(), p) != cur.end(); },
                           [&] (int p) { return juce::String(part(p).name) + (!cur.empty() && cur.front() == p ? U8("  (leads)") : juce::String()); });
        m.addSeparator();
        m.addItem(2, "Nobody: the idea plays this voice", true, cur.empty());
        if (!cur.empty()) m.addItem(3, U8("Save these instruments as a colourâ¦"));
        ed.showMenu(m, where, [this, si, k, cur, bi, mineC, where] (int r) {
            if (r <= 0) return;
            if (r == 2) { setVoicePlayers(si, k, {}, "Voice back to the idea"); return; }
            if (r == 3) {
                auto* aw = new juce::AlertWindow("Save as a colour", "Its name (e.g. Violins and flute)", juce::MessageBoxIconType::NoIcon);
                juce::String def; for (size_t i = 0; i < cur.size(); ++i) def << (i ? " + " : "") << part(cur[i]).name;
                aw->addTextEditor("n", def); aw->addButton("Save", 1); aw->addButton("Cancel", 0);
                aw->enterModalState(true, juce::ModalCallbackFunction::create([this, aw, cur] (int res) { if (res == 1) { const auto nm = aw->getTextEditorContents("n").trim(); if (nm.isNotEmpty()) { saveVCol(nm, cur); ed.toast(U8("Saved: ") + nm + U8(". It's under A colour, for any voice.")); } } }), true);
                return;
            }
            if (r >= 30000 && r < 30000 + (int) bi.size()) { setVoicePlayers(si, k, bi[(size_t) (r - 30000)].parts, "Voice colour: " + bi[(size_t) (r - 30000)].name); return; }
            if (r >= 31000 && r < 31000 + (int) mineC.size()) { setVoicePlayers(si, k, mineC[(size_t) (r - 31000)].parts, "Voice colour: " + mineC[(size_t) (r - 31000)].name); return; }
            if (r >= 1000 && r < 1000 + kParts) {
                auto ps = cur; const int p = r - 1000;
                auto it = std::find(ps.begin(), ps.end(), p);
                if (it != ps.end()) ps.erase(it); else ps.push_back(p);
                setVoicePlayers(si, k, ps, "Who plays the voice");
                juce::MessageManager::callAsync([sp = juce::Component::SafePointer<SketchView>(this), si, k, where] { if (sp) sp->voicePlayersMenu(si, k, where); });   // stays open: pick several
            }
        });
    }
    // 1.83.5 PIPETTE: a note of your sketch: its voice here, and who plays it
    void whoPlaysNote(const NoteRef& r, juce::Rectangle<float> where) {
        const auto& d = proc.doc();
        const SNote* n = find(r); if (n == nullptr) return;
        const int si = sectionAt(d.plan, d.song.barAt(n->start + 1e-6));
        auto it = d.plan.voiceOf.find(n->id);
        if (d.plan.orchVoices <= 0 || it == d.plan.voiceOf.end()) { ed.toast(U8("This note isn't in a voice yet: right-click > Orchestration > Voice 1, 2, 3â¦")); return; }
        voicePlayersMenu(si, it->second, where);
    }
    juce::String cellText(const OrchCell& c) const {
        if (c.players.empty()) return "the idea";
        juce::String t; for (size_t i = 0; i < c.players.size(); ++i) t << (i ? " + " : "") << part(c.players[i]).name;
        const auto& P = rhythmPatterns();
        t << U8("  \xc2\xb7  ") << (c.grid.on ? s8(c.grid.name.empty() ? std::string("your rhythm") : c.grid.name) : c.pattern > 0 && c.pattern < (int) P.size() ? juce::String(P[(size_t) c.pattern].name) : juce::String("as played"));
        return t;
    }
    void paintOrchestrate(juce::Graphics& g, float L, float y, float PW, float bottom) {
        const auto& d = proc.doc(); const auto& pl = d.plan;
        const int K = pl.orchVoices;
        g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(16.0f, Weight::Semibold)); tDrawText(g, "Voices", juce::Rectangle<float>(L, y, PW, 20), juce::Justification::centredLeft); y += 22;
        bodyText(g, "Your sketch stays as you played it. You choose who plays each voice.", {L, y, PW, 30}, 11, muted); y += 36;
        // the notes you picked: to a voice
        std::vector<int> ids; for (auto& r : selectedNotes) if (r.line >= 0 && r.line < (int) d.song.lines.size() && d.song.lines[(size_t) r.line].player < 0) ids.push_back(r.id);
        if (K > 0 && !ids.empty()) {
            y += 4;
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(zetta(7, false, 0.3f));
            tDrawText(g, juce::String((int) ids.size()) + (ids.size() == 1 ? " NOTE" : " NOTES") + U8("  \xe2\x86\x92  MOVE TO"), juce::Rectangle<float>(L, y, PW, 10), juce::Justification::centredLeft); y += 14;
            const int n = std::min(8, K + 1); const float cw = (PW - 4 * (n - 1)) / (float) std::min(n, 4);
            for (int k = 0; k < n; ++k) {
                auto r = juce::Rectangle<float>(L + (k % 4) * (cw + 4), y + (k / 4) * 26, cw, 22);
                const bool nw = k == K;
                chip(g, r, nw ? juce::String("+ New") : juce::String(), ChipStyle::Off, isHover(r), 5, 7.5f);
                if (!nw) {   // 1.80: the dot beside the name, not on it
                    const juce::String t = "V" + juce::String(k + 1); const auto f = ui(11.0f, Weight::Semibold);
                    const float tw = textWidth(f, t), x0 = r.getCentreX() - (tw + 12) / 2;
                    g.setColour(kVoiceCol[k % 8]); g.fillEllipse(x0, r.getCentreY() - 3.5f, 7, 7);
                    g.setColour(text); g.setFont(f); tDrawText(g, t, juce::Rectangle<float>(x0 + 12, r.getY(), tw + 4, r.getHeight()), juce::Justification::centredLeft);
                }
                hit(r, [this, ids, k] {
                    proc.edit("Move to voice", [ids, k] (Doc& dd) {
                        auto& p2 = dd.plan;
                        if (k >= p2.orchVoices) { p2.orchVoices = std::min(8, k + 1); p2.voiceRole.resize((size_t) p2.orchVoices, (int) LineRole::Harmony); for (auto& sc : p2.sections) if (!sc.orch.empty()) sc.orch.resize((size_t) p2.orchVoices); }
                        for (int id : ids) p2.voiceOf[id] = k;
                    });
                    repaint();
                }, nw ? juce::String("These notes become a voice of their own") : "These notes go to Voice " + juce::String(k + 1) + " (keys 1-8 do it too)");
            }
            y += ((n + 3) / 4) * 26 + 8;
        }
        if (K == 0) {
            bodyText(g, U8("No voices yet. Pick notes in your sketch, right-click > Orchestration > Voice 1, 2, 3\xe2\x80\xa6 (or keys 1 to 8). Or let Batuta find the voices:"), {L, y, PW, 58}, 11.5f, muted); y += 64;
            auto r = juce::Rectangle<float>(L, y, PW, 26);
            chip(g, r, ed.hasSelection() ? "Split the bars you picked into voices" : "Split this section into voices", ChipStyle::On, isHover(r), 6, 8);
            hit(r, [this] {
                int a = ed.selFrom, b = ed.selTo;
                if (!ed.hasSelection()) { const auto& p2 = proc.doc().plan; const int si = std::clamp(ed.selectedSection, 0, std::max(0, (int) p2.sections.size() - 1)); if (p2.sections.empty()) return; a = p2.sections[(size_t) si].startBar; b = p2.sections[(size_t) si].endBar; }
                ed.showOverlay(makeMagicPianoCard(ed, a, b));
            }, "Batuta finds the voices; you move notes between them and choose who plays each one");
            return;
        }
        // 1.84: one section at a time (where you are; the arrows for the others), each voice a card: who plays it, its rhythm
        const int ns = (int) pl.sections.size();
        if (ns == 0) return;
        const int si = sectionHere();
        const Section& sec = pl.sections[(size_t) si];
        const bool mine = [&] { for (auto& c : sec.orch) if (!c.players.empty()) return true; return false; }();
        {
            g.setColour(juce::Colour(0xffE8B66B)); g.setFont(zetta(7, false, 0.3f));
            tDrawText(g, "VOICES IN " + s8(sec.name).toUpperCase(), juce::Rectangle<float>(L, y + 4, PW - 60, 10), juce::Justification::centredLeft, true);
            auto pv = juce::Rectangle<float>(L + PW - 52, y, 24, 18), nx = juce::Rectangle<float>(L + PW - 24, y, 24, 18);
            chip(g, pv, U8("\xe2\x80\xb9"), si > 0 ? ChipStyle::Off : ChipStyle::Ghost, isHover(pv), 5, 10); hit(pv, [this, si] { voiceSec = std::max(0, si - 1); repaint(); }, "The section before");
            chip(g, nx, U8("\xe2\x80\xba"), si < ns - 1 ? ChipStyle::Off : ChipStyle::Ghost, isHover(nx), 5, 10); hit(nx, [this, si, ns] { voiceSec = std::min(ns - 1, si + 1); repaint(); }, "The section after");
            y += 18;
            g.setColour(muted); g.setFont(ui(10.0f));
            tDrawText(g, "bars " + juce::String(sec.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sec.endBar) + (mine ? juce::String() : U8("  \xc2\xb7  the idea plays the voices you leave empty")), juce::Rectangle<float>(L, y, PW, 14), juce::Justification::centredLeft, true);
            y += 20;
        }
        const auto& P = rhythmPatterns();
        for (int k = 0; k < K; ++k) {
            if (y + 50 > bottom - 70) { g.setColour(muted); g.setFont(ui(10.0f)); tDrawText(g, U8("\xe2\x80\xa6 more voices: scroll the score\xe2\x80\x99s panel"), juce::Rectangle<float>(L, y, PW, 14), juce::Justification::centredLeft); y += 18; break; }
            auto card = juce::Rectangle<float>(L, y, PW, 46);
            g.setColour(juce::Colour(0xff2A221C)); g.fillRoundedRectangle(card, 7);
            g.setColour(kVoiceCol[k % 8]); g.fillRoundedRectangle(card.withWidth(4), 2);
            const OrchCell c = k < (int) sec.orch.size() ? sec.orch[(size_t) k] : OrchCell {};
            g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(12.0f, Weight::Semibold));
            tDrawText(g, juce::String(k + 1) + "  Voice " + juce::String(k + 1), juce::Rectangle<float>(L + 12, y + 5, PW - 100, 17), juce::Justification::centredLeft);
            juce::String who; for (size_t i = 0; i < c.players.size(); ++i) who << (i ? " + " : "") << part(c.players[i]).name;
            g.setColour(c.players.empty() ? muted : juce::Colour(0xffCBBFB2)); g.setFont(ui(10.5f));
            tDrawText(g, who.isNotEmpty() ? who : juce::String("the idea plays it"), juce::Rectangle<float>(L + 12, y + 24, PW - 100, 16), juce::Justification::centredLeft, true);
            auto wb = juce::Rectangle<float>(card.getRight() - 82, y + 4, 76, 18), rb = juce::Rectangle<float>(card.getRight() - 82, y + 24, 76, 18);
            chip(g, wb, U8("Who \xe2\x96\xbe"), ChipStyle::Off, isHover(wb), 5, 7.5f);
            hit(wb, [this, si, k, wb] { voicePlayersMenu(si, k, wb); }, "Voice " + juce::String(k + 1) + U8(": who plays it here (instruments, or a colour)"));
            const juce::String rn = c.grid.on ? s8(c.grid.name.empty() ? std::string("Your rhythm") : c.grid.name) : c.pattern > 0 && c.pattern < (int) P.size() ? juce::String(P[(size_t) c.pattern].name) : juce::String("As played");
            chip(g, rb, rn + U8(" \xe2\x96\xbe"), ChipStyle::On, isHover(rb), 5, 7.5f);
            hit(rb, [this, si] { const auto& p2 = proc.doc().plan; if (si < (int) p2.sections.size()) ed.showOverlay(makeMagicPianoCard(ed, p2.sections[(size_t) si].startBar, p2.sections[(size_t) si].endBar)); }, "Voice " + juce::String(k + 1) + U8("'s rhythm here (as played, or a figure), and the other voices'"));
            y += 52;
        }
        y += 4;
        {
            const float hw = (PW - 6) / 2;
            auto ab = juce::Rectangle<float>(L, y, hw, 26), sb = juce::Rectangle<float>(L + hw + 6, y, hw, 26);
            chip(g, ab, "+ Add a voice", ChipStyle::Off, isHover(ab), 6, 8);
            hit(ab, [this, K] { moveToVoice(K); }, "The notes you picked become a new voice");
            chip(g, sb, "Split again", ChipStyle::Off, isHover(sb), 6, 8);
            hit(sb, [this, si] { const auto& p2 = proc.doc().plan; if (si < (int) p2.sections.size()) ed.showOverlay(makeMagicPianoCard(ed, p2.sections[(size_t) si].startBar, p2.sections[(size_t) si].endBar)); }, "Let Batuta find the voices in this section again, and move notes between them");
            y += 32;
            auto ib = juce::Rectangle<float>(L, y, PW, 24);
            if (mine) {
                chip(g, ib, "Back to the idea here", ChipStyle::Ghost, isHover(ib), 6, 7.5f);
                hit(ib, [this, si] { proc.edit("Back to the idea", [si] (Doc& dd) { if (si < (int) dd.plan.sections.size()) unorchestrate(dd.plan.sections[(size_t) si]); }); repaint(); }, "This section back to its idea (your voices stay for the others)");
            } else if (si > 0 && [&] { for (auto& c : pl.sections[(size_t) si - 1].orch) if (!c.players.empty()) return true; return false; }()) {
                chip(g, ib, "Same as the section before", ChipStyle::Ghost, isHover(ib), 6, 7.5f);
                hit(ib, [this, si] { proc.edit("Same as the section before", [si] (Doc& dd) { auto& v = dd.plan.sections; if (si <= 0 || si >= (int) v.size()) return; v[(size_t) si].orch = v[(size_t) si - 1].orch; v[(size_t) si].ownAround = v[(size_t) si - 1].ownAround; if (v[(size_t) si].ownName.empty()) v[(size_t) si].ownName = v[(size_t) si - 1].ownName.empty() ? "Your orchestration" : v[(size_t) si - 1].ownName; }); repaint(); }, "Who plays what here: the same as the section before");
            }
        }
    }


    // ---------------------------------------------------------------- 1.82 THE SCORE: Sketch (your lines) or Orchestration
    // (every instrument as a row, like a score). The panel on the right follows the section you're in (the pin keeps one)
    bool orchView = std::getenv("BATUTA_ORCHVIEW") != nullptr;
    float scoreRowsEnd = 0;
    std::set<int> foldedFam; bool showMoreRows = false; float rowScrollY = 0; float rowZoom = 1.0f; int pinnedSec = -1; float scorePanelScroll = 0;
    struct SRow { int kind; int p; int fam; float y, h; int ver = 0; };   // 1.82.8: kind 4 a version of p (Solo, First chair, Small section) under it   // kind 0 a family, 1 an instrument, 2 the "+ more" row
    std::vector<SRow> rowsDrawn;
    // 1.83: under the rows, only when the bottom bar asks: the four group curves (Melody, Rhythm, Flourish, Percussion), then the tempo
    static constexpr float kBigCurve = 190, kSmallCurve = 22, kSmallCurveWithBig = 18;   // 1.83.2: taller, to draw in
    float curvesH() const { if (!ed.showCurves) return 0; return bigCurve >= 0 ? 3 * kSmallCurveWithBig + kBigCurve + 4 * 2 : 4 * kSmallCurve + 4 * 2; }
    float bottomH() const { return (ed.showTempo ? 28.0f : 0.0f) + curvesH(); }
    juce::Rectangle<float> scoreArea() const { return {X0, RollY, XW, 572.0f - 4 - bottomH() - RollY}; }
    juce::Rectangle<float> tempoLane() const { return {X0, 572.0f - 26, XW, 24}; }   // 1.82: the tempo, under the rows
    static constexpr int laneCurve[4] = {1, 0, 2, 3};   // the lanes top to bottom: Melody, Rhythm, Flourish, Percussion (the curves: 0 rhythm, 1 melody, 2 flourish, 3 percussion)
    juce::Rectangle<float> curveLane(int i) const {
        float y = 572.0f - (ed.showTempo ? 28.0f : 0.0f) - curvesH() + 2;
        for (int k = 0; k < i; ++k) y += (bigCurve == k ? kBigCurve : bigCurve >= 0 ? kSmallCurveWithBig : kSmallCurve) + 2;
        return {X0, y, XW, bigCurve == i ? kBigCurve : bigCurve >= 0 ? kSmallCurveWithBig : kSmallCurve};
    }
    static juce::Colour curveInk(int i) { static const uint32_t c[4] = {0xffC8573A, 0xffB87A14, 0xff8455C2, 0xff2A8792}; return juce::Colour(c[i]); }
    int bigCurve = -1, curveDraw = -1, curveLast = -1; float curveLastV = 0; std::vector<float> curveDraft;
    float curveShown(int i, double beat) const {
        const auto& ex = proc.doc().expr; const int c = laneCurve[i];
        float v = ex.curveAt(c, beat);
        if (curveDraw == i && !curveDraft.empty()) { const double pos = beat * ex.pointsPerBeat; const size_t k = (size_t) juce::jlimit(0.0, (double) curveDraft.size() - 1, pos); v = curveDraft[k]; }
        return ex.shownAt(v, beat, c, -1);
    }
    void paintCurveLanes(juce::Graphics& g) {
        static const char* nm[4] = {"MELODY", "RHYTHM", "FLOURISH", "PERC."};
        for (int i = 0; i < 4; ++i) {
            const auto L = curveLane(i); const auto col = curveInk(i); const bool big = bigCurve == i;
            g.setColour(col.withAlpha(big ? 0.09f : 0.06f)); g.fillRoundedRectangle(L, 4);
            auto nmR = juce::Rectangle<float>(22, L.getY(), X0 - 26, std::min(18.0f, L.getHeight()));
            g.setColour(col.withAlpha(isHover(nmR) ? 1.0f : 0.85f)); g.setFont(zetta(6.5f, big, 0.2f)); tDrawText(g, nm[i], nmR, juce::Justification::centredLeft);
            if (big) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.0f)); tDrawText(g, "drawing here: every", juce::Rectangle<float>(22, L.getY() + 18, X0 - 26, 13), juce::Justification::centredLeft); tDrawText(g, juce::String(nm[i]).toLowerCase() + " instrument", juce::Rectangle<float>(22, L.getY() + 31, X0 - 26, 13), juce::Justification::centredLeft); }
            hit(nmR, [this, i] { bigCurve = bigCurve == i ? -1 : i; repaint(); }, big ? juce::String("Make it small again") : juce::String(U8("Make it big to draw it: what you draw is the dynamics (mod wheel) of every instrument in this group")));
            juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(L.toNearestInt());
            juce::Path p; bool first = true;
            for (int k = 0; k <= 240; ++k) {
                const double b = tm.start + tm.len * k / 240.0; if (b < 0) continue;
                const float x = tm.xOf(b), y = L.getBottom() - 2 - curveShown(i, b) * (L.getHeight() - 4);
                if (first) { p.startNewSubPath(x, y); first = false; } else p.lineTo(x, y);
            }
            if (big) { juce::Path f = p; f.lineTo(tm.xOf(tm.start + tm.len), L.getBottom()); f.lineTo(tm.xOf(std::max(0.0, tm.start)), L.getBottom()); f.closeSubPath(); g.setColour(col.withAlpha(0.12f)); g.fillPath(f); }
            g.setColour(col.withAlpha(0.9f)); g.strokePath(p, juce::PathStrokeType(big ? 1.8f : 1.3f));
            if (curveDraw == i && curveLast >= 0) {   // 1.83.2: the value you're drawing, 0 to 127
                const int v = juce::roundToInt(juce::jlimit(0.0f, 1.0f, proc.doc().expr.shownAt(curveLastV, tm.beatAt(mouse.x), laneCurve[i], -1)) * 127);
                auto tag = juce::Rectangle<float>(juce::jlimit(L.getX(), L.getRight() - 50, mouse.x + 10), juce::jlimit(L.getY(), std::max(L.getY(), L.getBottom() - 18), mouse.y - 22), 44, 18);
                g.setColour(ink); g.fillRoundedRectangle(tag, 4); g.setColour(juce::Colour(0xffF2EADD)); g.setFont(mono(10.0f)); tDrawText(g, juce::String(v), tag, juce::Justification::centred);
            }
            if (big) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(8.5f)); tDrawText(g, "ff", juce::Rectangle<float>(L.getRight() - 22, L.getY() + 2, 18, 10), juce::Justification::centredRight); tDrawText(g, "pp", juce::Rectangle<float>(L.getRight() - 22, L.getBottom() - 12, 18, 10), juce::Justification::centredRight); }
        }
    }
    int curveLaneAt(juce::Point<float> p) const { if (!orchView || !ed.showCurves) return -1; for (int i = 0; i < 4; ++i) if (curveLane(i).contains(p)) return i; return -1; }
    void curveDrawAt(juce::Point<float> p) {
        const auto& ex = proc.doc().expr; const int n = (int) ex.master.size(); if (n < 2 || curveDraw < 0) return;
        const auto L = curveLane(curveDraw);
        const double beat = std::max(0.0, tm.beatAt(p.x));
        const int idx = juce::jlimit(0, n - 1, (int) std::lround(beat * ex.pointsPerBeat));
        const float v = ex.unshownAt(juce::jlimit(0.0f, 1.0f, (L.getBottom() - 2 - p.y) / std::max(1.0f, L.getHeight() - 4)), beat, laneCurve[curveDraw], -1);
        const int from = curveLast < 0 ? idx : curveLast; const float fromV = curveLast < 0 ? v : curveLastV;
        for (int k = std::min(from, idx); k <= std::max(from, idx); ++k) curveDraft[(size_t) k] = from == idx ? v : fromV + (v - fromV) * (float) (k - from) / (float) (idx - from);
        curveLast = idx; curveLastV = v; repaint();
    }
    void curveStart(int i, juce::Point<float> p) {
        const auto& ex = proc.doc().expr; const int c = laneCurve[i];
        curveDraw = i; curveLast = -1; curveDraft.assign(ex.master.size(), 0.5f);
        for (size_t k = 0; k < curveDraft.size(); ++k) curveDraft[k] = ex.curveAt(c, (double) k / ex.pointsPerBeat);
        curveDrawAt(p);
    }
    void curveCommit() {
        if (curveDraw < 0) return;
        const auto c = curveDraft; const int cv = laneCurve[curveDraw]; static const char* nm[4] = {"rhythm", "melody", "flourish", "percussion"};
        curveDraw = -1; curveDraft.clear();
        proc.edit(juce::String("Draw the ") + nm[cv] + " curve", [c, cv] (Doc& dd) { if (cv == 0) dd.expr.master = c; else if (cv == 1) dd.expr.melody = c; else if (cv == 2) dd.expr.flourish = c; else dd.expr.perc = c; });
        repaint();
    }
    void paintTempoLane(juce::Graphics& g) {
        const auto& s = proc.doc().song; const auto T = tempoLane();
        g.setColour(juce::Colour(0xff3C2819).withAlpha(0.06f)); g.fillRoundedRectangle(T, 4);
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(zetta(6.5f, false, 0.2f)); tDrawText(g, "TEMPO", juce::Rectangle<float>(22, T.getY(), X0 - 26, T.getHeight()), juce::Justification::centredLeft);
        double lo = 1e9, hi = 0;
        for (double b = tm.start; b <= tm.start + tm.len; b += tm.len / 200) { const double v = bpmAt(s, b); lo = std::min(lo, v); hi = std::max(hi, v); }
        if (hi - lo < 10) { const double c = (lo + hi) / 2; lo = c - 5; hi = c + 5; }
        juce::Path p; bool first = true;
        for (int i = 0; i <= 200; ++i) {
            const double b = tm.start + tm.len * i / 200.0, v = bpmAt(s, b);
            const float x = tm.xOf(b), y = T.getBottom() - 4 - (float) ((v - lo) / (hi - lo)) * (T.getHeight() - 8);
            if (first) { p.startNewSubPath(x, y); first = false; } else p.lineTo(x, y);
        }
        g.setColour(ink.withAlpha(0.7f)); g.strokePath(p, juce::PathStrokeType(1.4f));
        double last = -1;
        for (int b = 0; b < s.bars; ++b) {
            const double a = s.barStart(b); if (!tm.visible(a, a + 0.01)) continue;
            const double v = bpmAt(s, a + 0.01);
            if (std::abs(v - last) > 0.5) { g.setColour(ink.withAlpha(0.75f)); g.setFont(mono(8.5f)); tDrawText(g, juce::String(juce::roundToInt(v)), juce::Rectangle<float>(tm.xOf(a) + 3, T.getY() + 1, 40, 10), juce::Justification::centredLeft); last = v; }
        }
        hit(T, [this] { tempoMenuAt(tm.beatAt(mouse.x), {mouse.x, mouse.y, 1, 1}); }, "The tempo: click for a section's tempo, a ritardando or an accelerando into the next section");
    }
    void tempoMenuAt(double beat, juce::Rectangle<float> where) {
        const auto& d = proc.doc();
        const int si = sectionAt(d.plan, d.song.barAt(std::max(0.0, beat)));
        if (si < 0 || si >= (int) d.plan.sections.size()) { ed.toast("A tempo belongs to a section: add a section first.", 5); return; }
        const auto& sec = d.plan.sections[(size_t) si];
        const double a = d.song.barStart(sec.startBar), z = d.song.barStart(sec.endBar);
        const double now = bpmAt(d.song, a + 0.01);
        juce::PopupMenu m;
        m.addSectionHeader(s8(sec.name) + U8(" \xc2\xb7 ") + juce::String(juce::roundToInt(now)) + " BPM");
        m.addItem(999, U8("Type this section's own tempo\xe2\x80\xa6"));
        m.addItem(1, "Ritardando into the next section (its last 2 bars)");
        m.addItem(2, "Accelerando into the next section (its last 2 bars)");
        m.addItem(3, "Back to the song's tempo here", !d.song.tempo.empty());
        m.addSeparator();
        m.addItem(6, "Clear every tempo change", !d.song.tempo.empty());
        menu(m, where, [this, a, z, now] (int r) {
            if (r == 999) { ed.askText("This section's tempo (BPM, 20 to 300)", juce::String(juce::roundToInt(now)), [this, a, z] (const juce::String& t) { const double v = t.retainCharacters("0123456789.,").replaceCharacter(',', '.').getDoubleValue(); if (v >= 20 && v <= 300) proc.edit("Section tempo", [a, z, v] (Doc& dd) { setTempoSpan(dd.song, a, z, v); }); }); return; }
            const double from = std::max(a, z - 2 * proc.doc().song.barLen(proc.doc().song.barAt(z - 0.01)));
            if (r == 1) proc.edit("Ritardando", [from, z, now] (Doc& dd) { addTempoRamp(dd.song, from, z, now * 0.82); });
            if (r == 2) proc.edit("Accelerando", [from, z, now] (Doc& dd) { addTempoRamp(dd.song, from, z, now * 1.15); });
            if (r == 3) proc.edit("Song tempo here", [a, z] (Doc& dd) { clearTempo(dd.song, a, z - 1e-3); });
            if (r == 6) proc.edit("Clear tempo changes", [] (Doc& dd) { dd.song.tempo.clear(); });
        });
    }
    static juce::Colour famColour(int p) {
        static const uint32_t hi[6] = {0xff9AD690, 0xffF3D27A, 0xff86B6F2, 0xffC9A9EF, 0xff8ED8CF, 0xffF39A8E};
        static const uint32_t lo[6] = {0xff3B7F38, 0xff986C1F, 0xff3866AE, 0xff8A69C6, 0xff2F8F86, 0xff7C2621};
        if (p >= kPercMixBase) { const auto& c = percCatalog()[(size_t) (p - kPercMixBase)]; return juce::Colour(lo[2]).interpolatedWith(juce::Colour(hi[2]), c.tuned ? 0.75f : 0.45f); }   // 1.82.4
        const int f = scoreFamily(p);
        const auto& d = part(p);
        float t = isDrum(p) || p == Ti ? 0.55f : juce::jlimit(0.0f, 1.0f, ((d.comfortLow + d.comfortHigh) * 0.5f - 38.0f) / 46.0f);   // lighter: higher
        return juce::Colour(lo[f]).interpolatedWith(juce::Colour(hi[f]), t);
    }
    // 1.82.4: the percussion beyond the orchestra's own (percCatalog()): rows keyed kPercMixBase + its place
    static bool isExtra(int p) { return p >= kPercMixBase; }
    static int famOf(int p) { return isExtra(p) ? 2 : scoreFamily(p); }
    static juce::String rowName(int p) { return isExtra(p) ? juce::String(percCatalog()[(size_t) (p - kPercMixBase)].name) : juce::String(part(p).name); }
    const std::vector<PNote>& rowNotes(int p) const {
        static const std::vector<PNote> none;
        const auto& A = proc.arrangement();
        if (isExtra(p)) { const size_t k = (size_t) (p - kPercMixBase); return k < A.perc.size() ? A.perc[k] : none; }
        return A.parts[(size_t) p];
    }
    // the extra percussion that plays anywhere (a row each, after the orchestra's own percussion)
    std::vector<int> playingExtras() const {
        std::vector<int> v; const auto& A = proc.arrangement();
        for (size_t k = 0; k < A.perc.size() && k < percCatalog().size(); ++k) if (!percIsWind((int) k) && !A.perc[k].empty()) v.push_back(kPercMixBase + (int) k);
        return v;
    }
    bool extraPlaysIn(int k, int si) const {
        const auto& d = proc.doc(); const auto& A = proc.arrangement();
        if (si < 0 || si >= (int) d.plan.sections.size() || k < 0 || (size_t) k >= A.perc.size()) return false;
        const double a = d.song.barStart(d.plan.sections[(size_t) si].startBar), z = d.song.barStart(d.plan.sections[(size_t) si].endBar);
        for (auto& n : A.perc[(size_t) k]) if (n.start >= a - 1e-6 && n.start < z - 1e-6) return true;
        return false;
    }
    void setExtraHere(int k, int si, bool on) {
        if (si < 0) return;
        proc.edit(on ? "Percussion on here" : "Percussion off here", [k, si, on] (Doc& dd) {
            if (si >= (int) dd.plan.sections.size()) return;
            if (on && percOutput(dd, k) < 0 && (int) dd.extra.size() < kMaxExtra) {   // its own output, as Backstage adds it
                Output x; x.perc = k; x.track = percCatalog()[(size_t) k].name; x.part = Cy; if (!percCatalog()[(size_t) k].tuned) x.mapId = "ni-ss-perc-keys";
                dd.extra.push_back(x);
            }
            auto& sc = dd.plan.sections[(size_t) si];
            if (on) setPercussionOff(sc, false);
            sc.percCells[k].mode = on ? 1 : 2;
        });
    }
    // "+ more percussion": every percussion instrument, by kind; a tick on the ones playing here
    void morePercMenu(juce::Rectangle<float> where) {
        const int si = panelSection();
        if (si < 0) { ed.toast("Percussion plays in a section: add a section first.", 5); return; }
        const auto& cat = percCatalog();
        juce::PopupMenu m; m.addSectionHeader("Percussion in " + s8(proc.doc().plan.sections[(size_t) si].name));
        for (int g = 0; g < (int) PercGroup::Count; ++g) {
            if ((PercGroup) g == PercGroup::Winds) continue;
            juce::PopupMenu sub;
            for (size_t k = 0; k < cat.size(); ++k) if ((int) cat[k].group == g && !percIsWind((int) k)) sub.addItem(1 + (int) k, cat[k].name, true, extraPlaysIn((int) k, si));
            if (sub.getNumItems() > 0) m.addSubMenu(percGroupName((PercGroup) g), sub);
        }
        menu(m, where, [this, si] (int r) {
            if (r <= 0) return;
            const int k = r - 1; const bool on = !extraPlaysIn(k, si);
            setExtraHere(k, si, on);
            if (on) openRow(kPercMixBase + k);   // its steps (a tuned one, its notes): write what it plays
        });
    }
    static const char* famName(int f) { static const char* n[] = {"WOODWINDS", "BRASS", "PERCUSSION", "KEYS & HARP", "VOICES", "STRINGS"}; return n[std::clamp(f, 0, 5)]; }
    int panelSection() const {
        const auto& pl = proc.doc().plan;
        if (pinnedSec >= 0 && pinnedSec < (int) pl.sections.size()) return pinnedSec;
        return sectionAt(pl, proc.doc().song.barAt(std::max(0.0, proc.cursorBeat)));
    }
    // who has notes anywhere (a row each); the rest behind "+ more"
    std::vector<int> playingParts() const {
        const auto& A = proc.arrangement(); std::vector<int> v;
        for (int p : scoreParts()) if (!A.parts[(size_t) p].empty()) v.push_back(p);
        return v;
    }
    // 1.83.6: the rows are the instruments that play in the sections on screen (a quartet section shows its four, not the whole orchestra)
    std::vector<int> playingInView() const {
        const auto& d = proc.doc(); const auto& pl = d.plan; const auto& sg = d.song; const auto& A = proc.arrangement();
        if (pl.sections.empty()) return playingParts();
        const int b0 = sg.barAt(std::max(0.0, tm.beatAt(X0 + 1))), b1 = sg.barAt(std::max(0.0, tm.beatAt(X0 + XW - 1)));
        int sa = sectionAt(pl, b0), sb = sectionAt(pl, b1); if (sa < 0 || sb < 0) return playingParts(); if (sa > sb) std::swap(sa, sb);
        const double from = sg.barStart(pl.sections[(size_t) sa].startBar), to = sg.barStart(pl.sections[(size_t) sb].endBar);
        std::vector<int> v;
        for (int p : scoreParts()) { for (auto& n : A.parts[(size_t) p]) if (n.start < to - 1e-6 && n.start + n.len > from + 1e-6) { v.push_back(p); break; } }
        if (v.empty()) return playingParts();   // past the song's end: as before
        return v;
    }
    void paintScore(juce::Graphics& g) {
        const auto& d = proc.doc(); const auto& s = d.song; const auto& A = proc.arrangement();
        const auto R = scoreArea();
        rowsDrawn.clear();
        std::vector<int> playing = playingInView();
        std::vector<int> more; for (int p : scoreParts()) if (std::find(playing.begin(), playing.end(), p) == playing.end()) more.push_back(p);
        std::vector<SRow> rows;
        int lastFam = -1;
        std::vector<int> shown = playing; if (showMoreRows) for (int p : more) shown.push_back(p);
        for (int p : playingExtras()) shown.push_back(p);   // 1.82.4: the extra percussion that plays
        {   const auto sp = scoreParts();
            auto key = [&sp] (int p) -> double {
                if (p >= kPercMixBase) { double last = (double) sp.size(); for (size_t i = 0; i < sp.size(); ++i) if (scoreFamily(sp[i]) == 2) last = (double) i; return last + 0.001 * (1 + p - kPercMixBase); }
                return (double) (std::find(sp.begin(), sp.end(), p) - sp.begin());
            };
            std::stable_sort(shown.begin(), shown.end(), [&key] (int a, int b) { return key(a) < key(b); });
        }
        bool percHead = false;
        for (size_t i = 0; i < shown.size(); ++i) {
            const int p = shown[i], f = famOf(p);
            if (f != lastFam) { rows.push_back({0, -1, f, 0, 0}); lastFam = f; if (f == 2) percHead = true; }
            if (!foldedFam.count(f)) {
                rows.push_back({1, p, f, 0, 0});
                if (!isExtra(p)) for (int v = 3; v >= 1; --v) {   // 1.82.8: a version that plays it too (+ solo on its card): its own row under it, with its notes
                    bool any = false; for (auto& sc2 : d.plan.sections) any |= (sc2.cells[(size_t) p].also & (1 << v)) != 0 || sc2.cells[(size_t) p].players == v + 1;
                    if (any) rows.push_back({4, p, f, 0, 0, v});
                }
            }
            const bool lastOfPerc = f == 2 && (i + 1 == shown.size() || famOf(shown[i + 1]) != 2);
            if (lastOfPerc && !foldedFam.count(2)) rows.push_back({3, -1, 2, 0, 0});   // 1.82.4: "+ more percussion"
        }
        if (!percHead) { rows.push_back({0, -1, 2, 0, 0}); if (!foldedFam.count(2)) rows.push_back({3, -1, 2, 0, 0}); }
        rows.push_back({2, -1, -1, 0, 0});
        int nInst = 0, nHead = 0; for (auto& r : rows) { if (r.kind == 1 || r.kind == 4) ++nInst; else { ++nHead; if (r.kind == 0 && foldedFam.count(r.fam)) ++nHead; } }   // ("+ more percussion" counts as a heading)
        const float headH = 15, avail = R.getHeight() - nHead * headH;
        // 1.83: an instrument open in its row: that row gets the room (its notes and lanes), the others move down
        const int openP = !orchView ? -1 : openWant >= 0 ? openWant : ed.closeUpPart();
        bool openShown = false; for (auto& r : rows) openShown |= r.kind == 1 && r.p == openP;
        const float rh = juce::jlimit(10.0f, 140.0f, juce::jlimit(15.0f, 34.0f, nInst ? avail / (float) nInst : 30.0f) * rowZoom);   // 1.82.2: times the zoom
        const float openH = rh;   // 1.83.2: the open instrument covers the whole score (below the ruler), not one tall row
        const float total = nHead * headH + nInst * rh + (openShown ? openH - rh : 0.0f);
        rowScrollY = juce::jlimit(0.0f, std::max(0.0f, total - R.getHeight()), rowScrollY);
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(juce::Rectangle<float>(18, R.getY(), R.getRight() - 18, R.getHeight()).toNearestInt());
        // the bars
        float rowsEnd = R.getY() - rowScrollY; for (auto& r : rows) { if (r.kind == 2) break; rowsEnd += r.kind == 1 && r.p == openP ? openH : r.kind == 1 || r.kind == 4 ? rh : r.kind == 0 && foldedFam.count(r.fam) ? headH + std::max(14.0f, rh * 0.8f) : r.kind == 3 ? headH + 3 : headH; }
        rowsEnd = juce::jlimit(R.getY(), R.getBottom(), rowsEnd);   // 1.82.5: the bar lines and the playhead stop where the instruments end (not through "+ more")
        scoreRowsEnd = rowsEnd;
        for (int b = 0; b < s.bars; ++b) {   // 1.83: the beats, faint (as in Sketch): the time signature is in the grid
            const double a = s.barStart(b), bl = s.beatLen(b); if (a > tm.start + tm.len || s.barStart(b + 1) < tm.start) continue;
            if (tm.xOf(a + bl) - tm.xOf(a) < 9) continue;
            for (int q = 1; q < s.numAt(b); ++q) { const float x = tm.xOf(a + q * bl); if (x < R.getX()) continue; g.setColour(ink.withAlpha(0.06f)); g.drawVerticalLine((int) x, R.getY(), rowsEnd); }
        }
        for (int b = 0; b <= s.bars; ++b) { const double a = s.barStart(b); if (a < tm.start - 4 || a > tm.start + tm.len || tm.xOf(a) < R.getX() - 0.5f) continue; g.setColour(ink.withAlpha(0.18f)); g.drawVerticalLine((int) tm.xOf(a), R.getY(), rowsEnd); }   // 1.82.5: never over the names
        float y = R.getY() - rowScrollY;
        for (auto& r : rows) {
            r.y = y; r.h = r.kind == 1 && r.p == openP ? openH : r.kind == 1 || r.kind == 4 ? rh : r.kind == 0 && foldedFam.count(r.fam) ? headH + std::max(14.0f, rh * 0.8f) : r.kind == 3 ? headH + 3 : headH;
            if (r.kind == 0) {
                const bool folded = foldedFam.count(r.fam) > 0;
                auto hr = juce::Rectangle<float>(20, y, R.getRight() - 20, headH);
                if (y + headH >= R.getY() && y <= R.getBottom()) {   // 1.82.2: a band of its own across the score (no bar lines through the name)
                    g.setColour(juce::Colour(0xffF2EADD)); g.fillRect(hr.withTrimmedTop(1));
                    g.setColour(ink.withAlpha(0.14f)); g.drawHorizontalLine((int) (y + headH - 1), hr.getX(), hr.getRight());
                }
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(zetta(6.0f, false, 0.08f));   // 1.82.3: inside the names column
                int n = 0; for (int p : shown) n += famOf(p) == r.fam;
                tDrawFittedText(g, juce::String(folded ? U8("\xe2\x96\xb8 ") : U8("\xe2\x96\xbe ")) + famName(r.fam) + (folded ? " (" + juce::String(n) + ")" : juce::String()), hr.withWidth(X0 - 26).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
                const int fam = r.fam;
                hit(hr.withWidth(R.getX() - 20 + 200), [this, fam] { if (foldedFam.count(fam)) foldedFam.erase(fam); else foldedFam.insert(fam); repaint(); }, folded ? "Show this family's instruments" : "Fold this family into one row");
                if (folded) {   // one row: all its instruments' notes together
                    for (int p : shown) if (famOf(p) == fam) drawRowNotes(g, p, juce::Rectangle<float>(R.getX(), y + headH, R.getWidth(), r.h - headH - 2), true);
                    g.setColour(ink.withAlpha(0.08f)); g.drawHorizontalLine((int) (y + r.h), R.getX(), R.getRight());
                }
            } else if (r.kind == 4) {   // 1.82.8: "Violin I Solo": the notes it doubles, only where it does
                const int p = r.p, v = r.ver;
                const auto row = juce::Rectangle<float>(R.getX(), y, R.getWidth(), rh);
                if (y + rh >= R.getY() && y <= R.getBottom()) {
                    juce::RectangleList<int> where;
                    for (size_t si = 0; si < d.plan.sections.size(); ++si) {
                        const auto& sec = d.plan.sections[si];
                        const double a = s.barStart(sec.startBar), b = s.barStart(sec.endBar);
                        const bool on = (sec.cells[(size_t) p].also & (1 << v)) != 0 || sec.cells[(size_t) p].players == v + 1;
                        const auto band = juce::Rectangle<float>(tm.xOf(a), y + 1, tm.xOf(b) - tm.xOf(a), rh - 2).getIntersection(row);
                        if (on) where.add(band.toNearestInt()); else { g.setColour(ink.withAlpha(0.06f)); g.fillRect(band); }
                    }
                    if (!where.isEmpty()) { juce::Graphics::ScopedSaveState s2(g); g.reduceClipRegion(where); drawRowNotes(g, p, row.reduced(0, 2), false); }
                    g.setColour(ink.withAlpha(0.08f)); g.drawHorizontalLine((int) (y + rh), R.getX(), R.getRight());
                    auto nm = juce::Rectangle<float>(20, y, R.getX() - 22, rh);
                    g.setColour(famColour(p).withAlpha(0.55f)); g.fillRoundedRectangle(nm.getX() + 6, y + 2, 3, rh - 4, 1.5f);
                    static const char* vn[] = {"", "Small section", "First chair", "Solo"};
                    g.setColour(ink); g.setFont(ui(rh < 18 ? 9.0f : 10.0f));
                    tDrawFittedText(g, rowName(p) + " " + vn[std::clamp(v, 0, 3)], nm.withTrimmedLeft(14).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
                    hit(nm, [this, p] { selectPart(p); }, rowName(p) + " " + vn[std::clamp(v, 0, 3)] + U8(": plays with it here (its card: who plays it)"));
                }
            } else if (r.kind == 1) {
                const int p = r.p;
                const auto row = juce::Rectangle<float>(R.getX(), y, R.getWidth(), rh);
                if (y + rh >= R.getY() && y <= R.getBottom()) {
                    // where it doesn't play in a section: grey
                    for (size_t si = 0; !isExtra(p) && si < d.plan.sections.size() && si < A.cells.size(); ++si) {
                        const auto& sec = d.plan.sections[si];
                        const double a = s.barStart(sec.startBar), b = s.barStart(sec.endBar);
                        if (!tm.visible(a, b)) continue;
                        const int oo = orchPartPlays(d.plan, sec, p);
                        const bool off = oo >= 0 ? oo == 0 : !partOnAt(d.plan, (int) si, p) || A.cells[si][(size_t) p].role == Role::Rest;
                        if (off) { g.setColour(ink.withAlpha(0.06f)); g.fillRect(juce::Rectangle<float>(tm.xOf(a), y + 1, tm.xOf(b) - tm.xOf(a), rh - 2).getIntersection(row)); }
                    }
                    drawRowNotes(g, p, row.reduced(0, 2), false);
                    // 1.84.6, your call: no mark on the bars you wrote by hand (the rules apply to them: a chosen idea, a change
                    // on the Orchestration page or a new chord reaches them)
                    g.setColour(ink.withAlpha(0.08f)); g.drawHorizontalLine((int) (y + rh), R.getX(), R.getRight());
                    // its name, in its family's colour
                    auto nm = juce::Rectangle<float>(20, y, R.getX() - 22, rh);
                    g.setColour(famColour(p)); g.fillRoundedRectangle(nm.getX(), y + 2, 4, rh - 4, 1.5f);
                    g.setColour(ink); g.setFont(ui(rh < 18 ? 9.5f : 10.5f, Weight::Medium));
                    juce::String alsoTxt;   // 1.82.5: versions that double it (its card: + a solo, + the first chair, + a small section): on its row
                    if (!isExtra(p)) { int bits = 0; for (auto& sc2 : d.plan.sections) { bits |= sc2.cells[(size_t) p].also; const int pl2 = sc2.cells[(size_t) p].players; if (pl2 >= 2) bits |= 1 << (pl2 - 1); }
                        if (bits & 8) alsoTxt << "+ solo "; if (bits & 4) alsoTxt << "+ chair "; if (bits & 2) alsoTxt << "+ small "; alsoTxt = alsoTxt.trim(); }
                    if (alsoTxt.isNotEmpty() && rh >= 15) {
                        const float aw = textWidth(ui(8.5f), alsoTxt) + 4;
                        g.setColour(famColour(p).darker(0.3f)); g.setFont(ui(8.5f, Weight::Medium)); tDrawText(g, alsoTxt, nm.withTrimmedLeft(nm.getWidth() - aw), juce::Justification::centredRight);
                        g.setColour(ink); g.setFont(ui(rh < 18 ? 9.5f : 10.5f, Weight::Medium));
                        tDrawFittedText(g, rowName(p), nm.withTrimmedLeft(8).withTrimmedRight(aw).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
                    } else
                    tDrawFittedText(g, rowName(p), nm.withTrimmedLeft(8).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
                    if (isExtra(p)) hit(nm, [this, p] { openRow(p); }, rowName(p) + U8(": click to open its steps (right-click: switch it off here)"));
                    else hit(nm, [this, p] { if (ed.closeUpPart() == p) ed.closeCloseUp(); else openRow(p); }, juce::String(part(p).name) + U8(": click to open it here (its notes, articulations, velocity and curve; its tools in the panel). Click again: it folds back"));
                    hit(row, [this] { const auto& sg = proc.doc().song; ed.moveTo(sg.barStart(sg.barAt(std::max(0.0, tm.beatAt(mouse.x)) + 1e-6))); repaint(); },
                        rowName(p) + U8(": click to go to this bar, double-click to open it here (edit its notes)"));   // 1.82.5: a click moves the playhead; a double-click opens
                }
            } else if (r.kind == 3) {   // 1.82.4: the rest of the percussion
                if (y + r.h >= R.getY() && y <= R.getBottom()) {
                    auto mr = juce::Rectangle<float>(24, y + 2, X0 - 30, r.h - 4);
                    g.setColour(juce::Colour(0xffE6DCCF)); g.fillRoundedRectangle(mr, 4);
                    g.setColour(ink); g.setFont(ui(9.5f, Weight::Medium));
                    tDrawFittedText(g, U8("+ more\xe2\x80\xa6"), mr.reduced(7, 0).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
                    hit(mr, [this, mr] { morePercMenu(mr); }, "Every percussion instrument (xylophone, triangle, tam-tam...): pick one to play in this section");
                }
            } else {
                if (more.empty()) { y += 0; continue; }
                auto mr = juce::Rectangle<float>(20, y + 3, R.getRight() - 24, 20);
                g.setColour(juce::Colour(0xffE6DCCF)); g.fillRoundedRectangle(mr, 5);
                juce::String names; int k = 0; for (int p : more) { if (k++ < 6) names << (names.isEmpty() ? "" : ", ") << part(p).name; }
                if ((int) more.size() > 6) names << U8(", \xe2\x80\xa6");
                g.setColour(ink); g.setFont(ui(10.5f));
                tDrawText(g, (showMoreRows ? juce::String(U8("\xe2\x88\x92 Hide the ")) + juce::String((int) more.size()) + " not playing here" : U8("+ ") + juce::String((int) more.size()) + U8(" more \xc2\xb7 ") + names + "  (not playing here: click to show them)"), mr.reduced(10, 0), juce::Justification::centredLeft, true);
                hit(mr, [this] { showMoreRows = !showMoreRows; repaint(); }, "The instruments that don't play in the sections on screen (switch one on in the panel to give it a job)");
                r.h = 26;
            }
            y += r.h;
            rowsDrawn.push_back(r);
        }
        if (openP >= 0) {   // 1.83: the open instrument sits in its row; its tools take the panel
            const juce::Rectangle<float> panel (972, PaperY, 1262 - 972, 584);
            juce::Rectangle<float> rowR;
            const bool there = openP >= 0 && openP < kParts;   // 1.83.2: it opens even where its row is hidden (it rests in these bars)
            if (there) rowR = juce::Rectangle<float>(20, KeyY - 2, R.getRight() - 20, R.getBottom() - (KeyY - 2));   // 1.83.2: all the score's height, for the notes and the lanes
            if (rowR.isEmpty()) { if (openWant < 0) ed.closeCloseUp(); openWant = -1; }
            else if (openWant >= 0) {
                const int p0 = openWant; openWant = -1; const auto bar0 = openBar; juce::MessageManager::callAsync([sp = juce::Component::SafePointer<SketchView>(this), p0, bar0, rowR, panel] { if (sp) sp->ed.showCloseUpInRow(p0, bar0, sp.getComponent(), rowR, panel); });
            } else {
                const auto vis = rowR;
                if (vis != lastOpenR) { lastOpenR = vis; juce::MessageManager::callAsync([sp = juce::Component::SafePointer<SketchView>(this), vis, panel] { if (sp) sp->ed.moveCloseUp(sp.getComponent(), vis, panel); }); }
            }
        }
        if (!orchView && ed.closeUpPart() >= 0) juce::MessageManager::callAsync([sp = juce::Component::SafePointer<SketchView>(this)] { if (sp) sp->ed.closeCloseUp(); });
        if (total > R.getHeight()) {   // a scroll bar
            const float bh = R.getHeight() * R.getHeight() / total, by = R.getY() + rowScrollY / total * R.getHeight();
            g.setColour(ink.withAlpha(0.2f)); g.fillRoundedRectangle(R.getRight() - 5, by, 3, bh, 1.5f);
        }
        tl::playhead(g, tm, proc.playheadBeat(), R.getY(), scoreRowsEnd, proc.hostPlaying() || proc.previewing(), juce::Colour(0xffD9503F));
        { const float cx = tm.xOf(proc.cursorBeat); if (cx >= R.getX() && cx <= R.getRight()) { g.setColour(juce::Colour(0xff2C8FB0).withAlpha(0.5f)); g.drawVerticalLine((int) cx, R.getY(), R.getBottom()); } }
    }
    // an instrument's notes in its row: its own range top to bottom
    void drawRowNotes(juce::Graphics& g, int p, juce::Rectangle<float> row, bool faint) {
        const auto& ns = rowNotes(p);
        if (ns.empty()) return;
        juce::Graphics::ScopedSaveState clipRow(g); g.reduceClipRegion(row.toNearestInt());   // 1.82.5: notes stay in the score (not over the names)
        int lo = 127, hi = 0;
        for (auto& n : ns) if (tm.visible(n.start, n.start + n.len)) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        if (lo > hi) return;
        if (hi - lo < 12) { const int c = (lo + hi) / 2; lo = c - 6; hi = c + 6; }
        const float nh = std::max(2.0f, std::min(5.0f, row.getHeight() / (float) (hi - lo + 1) * 2.2f));
        g.setColour(famColour(p).withAlpha(faint ? 0.6f : 1.0f));
        for (auto& n : ns) {
            if (!tm.visible(n.start, n.start + n.len)) continue;
            const float x = tm.xOf(n.start), w = std::max(2.0f, (float) (n.len / tm.len) * tm.w - 1);
            const float yy = row.getBottom() - nh - (float) (n.pitch - lo) / (float) std::max(1, hi - lo) * (row.getHeight() - nh);
            g.fillRoundedRectangle(x, yy, w, nh, 1.2f);
        }
    }
    int selectedPartPanel = -1;
    void selectPart(int p) { selectedPartPanel = p; repaint(); }
    // 1.82: an instrument's own menu in the score: open it, its card, solo, mute, its MIDI
    void rowMenu(int p, juce::Point<float> at) {
        juce::PopupMenu m; const auto& d = proc.doc();
        const int o = isExtra(p) ? percOutput(d, p - kPercMixBase) : outputOfPart(d, p);   // 1.82.4: the extra percussion's own output
        const bool solo = o >= 0 && outputAt(d, o).solo, mute = o >= 0 && outputAt(d, o).mute;
        m.addSectionHeader(rowName(p));
        m.addItem(1, "Open it here (edit its notes)");
        if (isExtra(p)) m.addItem(6, "Switch it off in this section", sectionAt(d.plan, d.song.barAt(std::max(0.0, tm.beatAt(at.x)))) >= 0); else m.addItem(2, "Its card (its job)");
        m.addSeparator(); m.addItem(3, "Solo", o >= 0, solo); m.addItem(4, "Mute", o >= 0, mute);
        m.addSeparator(); m.addItem(5, U8("Save its MIDI\xe2\x80\xa6 (or drag its name to your DAW)"), o >= 0);
        const double beat = tm.beatAt(at.x);
        ed.showMenu(m, {at.x, at.y + 120, 1, 1}, [this, p, o, beat] (int r) {
            if (r == 1) openRow(p, beat);
            if (r == 2) ed.openPlayerCard(p);
            if (r == 6) setExtraHere(p - kPercMixBase, sectionAt(proc.doc().plan, proc.doc().song.barAt(std::max(0.0, beat))), false);
            if ((r == 3 || r == 4) && o >= 0) proc.edit(r == 3 ? "Solo" : "Mute", [o, r] (Doc& dd) { auto& out = o < kParts ? dd.outputs[(size_t) o] : dd.extra[(size_t) (o - kParts)]; if (r == 3) out.solo = !out.solo; else out.mute = !out.mute; });
            if (r == 5 && o >= 0 && o < batuta::kDupBase) {
                std::array<bool, batuta::kDupBase> pick {}; pick[(size_t) o] = true;
                const auto dir = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("MIDI"); dir.createDirectory();
                auto f = dir.getChildFile(juce::File::createLegalFileName(s8(proc.doc().song.title) + " - " + rowName(p)) + ".mid");
                if (proc.exportMidiPick(f, pick) == juce::File()) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; }   // 1.84.1
                ed.toast(U8("Saved ") + f.getFileName() + U8(" in Music \xe2\x80\xba Batuta \xe2\x80\xba MIDI."), 6);
            }
        });
    }
    int openAtBar = -1;
    double auditOpenBeat = -1;
    int openWant = -1, openBar = 0; juce::Rectangle<float> lastOpenR;   // 1.83: the instrument to open in its row (next paint: the row has its room)
    void openRow(int p, double atBeat = -1) {
        const auto& d = proc.doc();
        int si = sectionAt(d.plan, d.song.barAt(atBeat >= 0 ? atBeat : std::max(0.0, tm.start + 0.01)));   // 1.83: the section you're looking at (a double-click: the one you clicked)
        if (si < 0) si = panelSection();
        const int bar = si >= 0 && si < (int) d.plan.sections.size() ? d.plan.sections[(size_t) si].startBar : std::max(0, d.song.barAt(std::max(0.0, proc.cursorBeat)));
        if (!orchView || isExtra(p)) { ed.showCloseUpInScore(p, bar, this, juce::Rectangle<float>(18, PaperY, 1262 - 18, 584)); return; }   // the extra percussion: its steps, as before
        if (si >= 0 && si < (int) d.plan.sections.size()) {   // 1.83: the score shows that section, so its bars sit over the open row's
            const auto& sc = d.plan.sections[(size_t) si]; tm.start = d.song.barStart(sc.startBar); tm.len = std::max(1e-3, d.song.barStart(sc.endBar) - tm.start);
        }
        ed.closeCloseUp(); openWant = p; openBar = bar; lastOpenR = {}; repaint();
    }
    // the four lights of a section: the tune (a lead idea), the rhythm, the flourish, the percussion
    std::array<bool, 4> lightsOf(const Plan& pl, const Section& sec) const {
        std::array<bool, 4> l {};
        l[0] = sec.lead >= 0 || (sec.idea >= 0 && sec.idea < ideaCount(pl) && ideaKind(ideaAt(pl, sec.idea)) == 2);
        l[1] = sec.idea >= 0 && sec.idea < ideaCount(pl) && ideaKind(ideaAt(pl, sec.idea)) <= 1;
        l[2] = sec.flourish >= 0;
        l[3] = sec.perc >= 0 || !percussionOff(sec);
        // 1.82.5: your groups (the dots): a light is on while its instruments play here
        static const int gOf[4] = {1, 0, 2, 3};   // light -> group (Melody, Rhythm, Flourish, Percussion)
        for (int i = 0; i < 4; ++i) if (sec.hasGroup(gOf[i])) l[(size_t) i] = (sec.groupOff & (1 << gOf[i])) == 0;
        return l;
    }
    static juce::Colour lightColour(int i) { static const uint32_t c[4] = {0xffF3E6D2, 0xffE8B66B, 0xffC9A9EF, 0xff86B6F2}; return juce::Colour(c[i]); }
    void toggleLight(int i, juce::Rectangle<float> where) {
        const int si = panelSection();
        const auto& pl = proc.doc().plan;
        if (si < 0 || si >= (int) pl.sections.size()) { ed.toast("Put the cursor in a section first (click on the ruler)."); return; }
        const bool on = lightsOf(pl, pl.sections[(size_t) si])[(size_t) i];
        {   // 1.82.5: a light with instruments you grouped under it here switches them (no idea to choose)
            static const int gOf[4] = {1, 0, 2, 3};
            const int gg = gOf[i];
            if (pl.sections[(size_t) si].hasGroup(gg)) {
                static const char* nm[4] = {"Melody", "Rhythm", "Flourish", "Percussion"};
                proc.edit(juce::String(nm[i]) + (on ? " off" : " on"), [si, gg, on] (Doc& d) { auto& sc = d.plan.sections[(size_t) si]; if (on) sc.groupOff |= 1 << gg; else sc.groupOff &= ~(1 << gg); });
                return;
            }
        }
        if (!on) { if (i == 0) pickMenu(1, where); else if (i == 1) pickMenu(0, where); else if (i == 2) pickMenu(2, where); else percMenu(where); return; }
        if (i == 0) proc.edit("Melody off", [si] (Doc& d) { setLead(d.plan, d.plan.sections[(size_t) si], -1); });
        else if (i == 1) { bool ok = false; proc.edit("Rhythm off", [si, &ok] (Doc& d) { ok = takeOffRhythm(d.plan, d.plan.sections[(size_t) si]); }); if (!ok) ed.toast("Nothing would be left playing here: switch on the melody or the percussion first."); }
        else if (i == 2) proc.edit("Flourish off", [si] (Doc& d) { d.plan.sections[(size_t) si].flourish = -1; });
        else proc.edit("Percussion off", [si] (Doc& d) { auto& sc = d.plan.sections[(size_t) si]; sc.perc = -1; setPercussionOff(sc, true); });
    }
    void percMenu(juce::Rectangle<float> where) {
        const auto& pl = proc.doc().plan; juce::PopupMenu m;
        m.addSectionHeader("Percussion here");
        m.addItem(1, "The idea's own percussion");
        for (int i = 0; i < ideaCount(pl); ++i) if (ideaKind(ideaAt(pl, i)) == 3) m.addItem(100 + i, s8(ideaAt(pl, i).name));
        const int si = panelSection();
        menu(m, where, [this, si] (int r) {
            if (r <= 0 || si < 0) return;
            proc.edit("Percussion on", [si, r] (Doc& d) { auto& sc = d.plan.sections[(size_t) si]; setPercussionOff(sc, false); if (r >= 100) chooseIdea(d.plan, sc, r - 100); });
        });
    }
    void paintEdgeGhost(juce::Graphics& g) {   // 1.82.5: where the section's end goes while you drag it
        if (secEdge < 0 || secEdgeBar < 0) return;
        const auto& s = proc.doc().song;
        const double beat = secEdgeBar <= s.bars ? s.barStart(secEdgeBar) : s.length() + (secEdgeBar - s.bars) * s.barLen(std::max(0, s.bars - 1));
        const float x = tm.xOf(beat);
        g.setColour(juce::Colour(0xff2C8FB0)); g.fillRect(x - 1.0f, (float) RulerY - 24, 2.0f, 572.0f - (RulerY - 24));
        auto lab = juce::Rectangle<float>(x + 4, (float) RulerY - 24, 104, 18);
        g.fillRoundedRectangle(lab, 4); g.setColour(juce::Colours::white); g.setFont(ui(10.0f, Weight::Medium));
        tDrawText(g, "ends after bar " + juce::String(secEdgeBar), lab, juce::Justification::centred);
    }
    void paintLights(juce::Graphics& g, float right, float ty, float th, float left = 0) {
        const auto& pl = proc.doc().plan; const int si = panelSection();
        if (si < 0 || si >= (int) pl.sections.size()) return;
        const auto L = lightsOf(pl, pl.sections[(size_t) si]);
        static const char* nm[4] = {"Melody", "Rhythm", "Flourish", "Percussion"};
        float need = 0; for (int i = 0; i < 4; ++i) need += textWidth(ui(10.0f), nm[i]) + 30;
        const bool compact = right - need < left;   // 1.82.5: no room beside the tools: the dots alone (their names on hover)
        float x = right;
        for (int i = 3; i >= 0; --i) {
            const float w = compact ? 24.0f : textWidth(ui(10.0f), nm[i]) + 26;
            x -= w + 4;
            auto r = juce::Rectangle<float>(x, ty, w, th);
            paperChip(g, r, "", false, isHover(r));
            g.setColour(lightColour(i).darker(i == 0 ? 0.35f : 0.0f).withAlpha(L[(size_t) i] ? 1.0f : 0.22f)); g.fillEllipse(compact ? r.getCentreX() - 4 : r.getX() + 7, r.getCentreY() - 4, 8, 8);
            if (!compact) { g.setColour(ink.withAlpha(L[(size_t) i] ? 1.0f : 0.45f)); g.setFont(ui(10.0f)); tDrawText(g, nm[i], r.withTrimmedLeft(20), juce::Justification::centredLeft); }
            hit(r, [this, i, r] { toggleLight(i, r); }, juce::String(nm[i]) + " in " + s8(pl.sections[(size_t) si].name) + (L[(size_t) i] ? ": on (click: off)" : ": off (click: choose one)"));
        }
        if (orchView && !compact) { const juce::String inName = "IN " + s8(pl.sections[(size_t) si].name).toUpperCase(); const float lw = std::min(150.0f, x - 4 - left); if (lw > 40) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(zetta(6.5f, false, 0.2f)); tDrawFittedText(g, inName, juce::Rectangle<float>(x - 4 - lw, ty, lw, th).toNearestInt(), juce::Justification::centredRight, 1, 0.7f); } }
    }
    // the panel in Orchestration: the section you're in, Orchestrate / Idea / Bars, every instrument by family
    int scoreTab = 1;
    // 1.83.2: a group's curve made big: its tools in the panel (as on the old Lights page): up / down, intensity, smooth, reset, the shapes
    void panelSlider(juce::Graphics& g, float x, float& y, float w, const juce::String& name, const juce::String& shown, float t, float zero, std::function<void(float)> set, const juce::String& tip) {
        g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(10.5f)); tDrawText(g, name, juce::Rectangle<float>(x, y, w - 50, 13), juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(mono(9.5f)); tDrawText(g, shown, juce::Rectangle<float>(x, y, w, 13), juce::Justification::centredRight);
        auto tr = juce::Rectangle<float>(x, y + 22, w, 6);
        g.setColour(juce::Colour(7, 4, 3)); g.fillRoundedRectangle(tr, 3);
        const int sid = (int) (std::hash<std::string> {} (name.toStdString()) & 0x7fffffff);   // 1.83.6: while you drag, the slider moves at once; the song follows when you let go (it lagged: every move re-arranged the song)
        if (pendSlider == sid) { t = pendV; }
        t = juce::jlimit(0.0f, 1.0f, t);
        const float a = std::min(zero, t), z = std::max(zero, t);
        if (z - a > 0.001f) { g.setColour(juce::Colour(0xffE8B66B)); g.fillRoundedRectangle(tr.getX() + 1 + (tr.getWidth() - 2) * a, tr.getY() + 1, (tr.getWidth() - 2) * (z - a), 4, 2); }
        if (zero > 0) { g.setColour(juce::Colour(0xff8C7E72)); g.fillRect(tr.getX() + tr.getWidth() * zero - 0.5f, tr.getY() - 3, 1.0f, 12.0f); }
        auto th = juce::Rectangle<float>(tr.getX() + tr.getWidth() * t - 6, tr.getY() - 7, 12, 20);
        th.setX(juce::jlimit(tr.getX() - 1, tr.getRight() - 11, th.getX()));
        g.setColour(juce::Colour(0xffF2D9A6)); g.fillRoundedRectangle(th, 3);
        hitE(tr.expanded(0, 12), [this, tr, set, sid] (const juce::MouseEvent& e) { pendSlider = sid; pendTrack = tr; pendV = juce::jlimit(0.0f, 1.0f, (e.position.x - tr.getX()) / tr.getWidth()); pendSet = set; repaint(); }, tip);
        y += 42;
    }
    int pendSlider = -1; float pendV = 0; std::function<void(float)> pendSet; juce::Rectangle<float> pendTrack;
    void paintCurvePanel(juce::Graphics& g) {
        auto P = panelBox(g, {972, 4, 290, 582}, "");
        const float L = P.getX(), PW = P.getWidth();
        float y = P.getY() + 4;
        static const char* nm[4] = {"MELODY", "RHYTHM", "FLOURISH", "PERCUSSION"};
        static const char* who[4] = {"every melody instrument", "every rhythm instrument", "every flourish instrument", "every percussion instrument"};
        const int i = bigCurve, cv = laneCurve[i];
        const auto& ex = proc.doc().expr;
        g.setColour(curveInk(i).brighter(0.5f)); g.setFont(zetta(7, false, 0.3f)); tDrawText(g, juce::String(nm[i]) + " CURVE", juce::Rectangle<float>(L, y, PW, 9), juce::Justification::centredLeft);
        g.setColour(text); g.setFont(ui(18.0f, Weight::Semibold)); tDrawText(g, "The " + juce::String(nm[i]).toLowerCase() + " curve", juce::Rectangle<float>(L, y + 13, PW, 24), juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawFittedText(g, "What you draw: the dynamics of " + juce::String(who[i]) + ".", juce::Rectangle<float>(L, y + 38, PW, 28).toNearestInt(), juce::Justification::topLeft, 2, 1.0f);
        y += 76;
        // 1.83.11: up/down and intensity change this curve in this section only (before: every curve, the whole song)
        const int psi = panelSection();
        const auto& secs = proc.doc().plan.sections; const auto& sg = proc.doc().song;
        const double sa = psi >= 0 && psi < (int) secs.size() ? sg.barStart(secs[(size_t) psi].startBar) : 0.0;
        const double sz = psi >= 0 && psi < (int) secs.size() ? sg.barStart(secs[(size_t) psi].endBar) : sg.length();
        const juce::String where = psi >= 0 && psi < (int) secs.size() ? "in " + s8(secs[(size_t) psi].name) : juce::String("in the song");
        g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "This curve " + where, juce::Rectangle<float>(L, y, PW, 15), juce::Justification::centredLeft);
        y += 27;
        auto shape = [this, cv, sa, sz] (const char* label, float shift, float scale) {
            proc.edit(label, [cv, sa, sz, shift, scale] (Doc& dd) {
                auto& e2 = dd.expr; auto& c = cv == 0 ? e2.master : cv == 1 ? e2.melody : cv == 2 ? e2.flourish : e2.perc;
                if (c.empty()) { c.resize(e2.master.size()); for (size_t k = 0; k < c.size(); ++k) c[k] = e2.curveAt(cv, (double) k / e2.pointsPerBeat); }
                const int k0 = std::max(0, (int) std::floor(sa * e2.pointsPerBeat)), k1 = std::min((int) c.size(), (int) std::ceil(sz * e2.pointsPerBeat));
                if (k1 <= k0) return;
                float mean = 0; for (int k = k0; k < k1; ++k) mean += c[(size_t) k]; mean /= (float) (k1 - k0);
                for (int k = k0; k < k1; ++k) c[(size_t) k] = juce::jlimit(0.0f, 1.0f, mean + (c[(size_t) k] - mean) * scale + shift);
            });
        };
        const bool live = pendSlider >= 0;
        // 1.84.2: Up / down shows where this curve sits in this section (its average, 0 to 127) and stays there when you let
        // go (your report of 20 Dec 10:07: the curve moved, the fader jumped back to 0 every time)
        float meanHere = 0.55f;
        {   int cnt = 0; float sum = 0;
            const auto& raw = cv == 0 ? ex.master : cv == 1 ? ex.melody : cv == 2 ? ex.flourish : ex.perc;   // as the edit sees it
            for (double b = sa; b < sz - 1e-6; b += 1.0 / std::max(1, ex.pointsPerBeat)) {
                const size_t k = (size_t) std::max(0.0, std::floor(b * ex.pointsPerBeat + 1e-6));
                sum += !raw.empty() && k < raw.size() ? raw[k] : ex.curveAt(cv, b); ++cnt; }
            if (cnt > 0) meanHere = sum / (float) cnt; }
        const bool liveHere = live && pendTrack.getY() < y + 30 && pendTrack.getY() >= y;
        panelSlider(g, L, y, PW, "Up / down", juce::String(juce::roundToInt((liveHere ? pendV : meanHere) * 127)),
                    meanHere, 0.55f, [shape, meanHere] (float v) { const float d = v - meanHere; if (std::abs(d) > 0.002f) shape("Curve up/down", d, 1.0f); }, "Where this curve sits in this section (its average, 0 to 127): drag to move it all up or down");
        panelSlider(g, L, y, PW, "Intensity", live && pendTrack.getY() < y + 30 && pendTrack.getY() >= y ? juce::String(juce::roundToInt(pendV * 200)) + "%" : juce::String("100%"),
                    0.5f, 0.5f, [shape] (float v) { const float k = v * 2.0f; if (std::abs(k - 1.0f) > 0.01f) shape("Curve intensity", 0.0f, k); }, U8("Less or more swing in this section: 0% flat, 100% as drawn, 200% twice"));
        if (std::abs(ex.offset) > 0.001f || std::abs(ex.intensity - 1.0f) > 0.001f) {   // 1.83.11: the old whole-song setting, still on in this song: one click clears it
            auto r = juce::Rectangle<float>(L, y - 6, PW, 26);
            chip(g, r, U8("Clear the old all-curves up/down (") + juce::String(juce::roundToInt(ex.offset * 127)) + ", " + juce::String(juce::roundToInt(ex.intensity * 100)) + "%)", ChipStyle::Off, isHover(r), 6, 7);
            hit(r, [this] { proc.edit("Clear all-curves up/down", [] (Doc& dd) { dd.expr.offset = 0; dd.expr.intensity = 1.0f; }); }, "Before 1.83.11 these sliders moved every curve in every section: this puts that back to none");
            y += 32;
        }
        if (cv == 1 && ex.melody.empty())
            panelSlider(g, L, y, PW, "Melody level (until you draw it)", juce::String(juce::roundToInt((0.55f + ex.gap) * 127)), ex.gap / 0.4f, 0.0f,
                        [this] (float v) { proc.edit("Melody level", [v] (Doc& dd) { dd.expr.gap = std::round(v * 0.4f * 127.0f) / 127.0f; }); }, {});
        g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "This curve", juce::Rectangle<float>(L, y, PW, 15), juce::Justification::centredLeft);
        y += 23;
        {
            const float w2 = (PW - 6) / 2;
            auto sm = juce::Rectangle<float>(L, y, w2, 28), rs = sm.translated(w2 + 6, 0);
            chip(g, sm, "Smooth", ChipStyle::Off, isHover(sm), 6, 8);
            chip(g, rs, "Reset", ChipStyle::Off, isHover(rs), 6, 8);
            hit(sm, [this, cv] { proc.edit("Smooth", [cv] (Doc& dd) {
                auto& e2 = dd.expr; auto& c = cv == 0 ? e2.master : cv == 1 ? e2.melody : cv == 2 ? e2.flourish : e2.perc;
                if (c.empty()) { c.resize(e2.master.size()); for (size_t k = 0; k < c.size(); ++k) c[k] = e2.curveAt(cv, (double) k / e2.pointsPerBeat); }
                const std::vector<float> o = c; const int w = std::max(1, e2.pointsPerBeat);
                for (size_t k = 0; k < c.size(); ++k) { float sum = 0; int n = 0; for (int q = -w; q <= w; ++q) { const int j = (int) k + q; if (j >= 0 && j < (int) c.size()) { sum += o[(size_t) j]; ++n; } } c[k] = sum / (float) n; }
            }); }, "Smooth this curve");
            hit(rs, [this, cv] { proc.edit("Reset dynamics", [cv] (Doc& dd) { if (cv == 3) dd.expr.perc.clear(); else if (cv == 2) dd.expr.flourish.clear(); else if (cv == 1) dd.expr.melody.clear(); else { dd.expr.master.clear(); dd.expr.fit(dd.song.length()); } }); },
                cv == 3 ? "Back to following the rhythm's curve" : cv == 2 ? "Back to following the melody's curve" : cv == 1 ? "The melody curve flat again" : "The rhythm curve flat again");
            y += 44;
        }
        {   // what it sends now
            const bool moving = (proc.hostPlaying() || proc.previewing()) && ex.on;
            const float v = moving ? ex.shownAt(ex.curveAt(cv, proc.playheadBeat()), proc.playheadBeat(), cv, -1) : 0.0f;
            g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(10.5f)); tDrawText(g, "Sending now", juce::Rectangle<float>(L, y, PW, 13), juce::Justification::centredLeft);
            g.setColour(moving ? text : juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, moving ? juce::String(juce::roundToInt(v * 127)) : U8("\xe2\x80\x94"), juce::Rectangle<float>(L, y, PW, 13), juce::Justification::centredRight);
            y += 30;
        }
        {   // the shapes Batuta writes into the curves
            const auto& sh = proc.doc().plan.shapes;
            g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "Shapes", juce::Rectangle<float>(L, y, PW, 15), juce::Justification::centredLeft);
            y += 22;
            auto seg = juce::Rectangle<float>(L, y, PW, 32); track(g, seg, 8);
            const char* modes[4] = {"Off", "Auto", "More", "Mine"};
            const char* tips[4] = {"No swells or crescendos (yours stay)", "Batuta decides where", "Bolder and more often", "Only the shapes you set"};
            const float cw = (PW - 8) / 4;
            for (int k = 0; k < 4; ++k) {
                auto r = juce::Rectangle<float>(seg.getX() + 4 + k * cw, seg.getY() + 4, cw - 3, 24);
                chip(g, r, modes[k], sh.mode == k ? ChipStyle::On : ChipStyle::Ghost, isHover(r), 6, 7);
                hit(r, [this, k] { proc.edit("Shapes", [k] (Doc& dd) { dd.plan.shapes.mode = k; }); }, tips[k]);
            }
            y += 46;
        }
        auto dn = juce::Rectangle<float>(L, P.getBottom() - 34, PW, 30);
        chip(g, dn, "Done", ChipStyle::On, isHover(dn), 7, 8);
        hit(dn, [this] { bigCurve = -1; repaint(); }, "Make the curve small again");
    }
    void paintScorePanel(juce::Graphics& g) {
        if (ed.showCurves && bigCurve >= 0) { paintCurvePanel(g); return; }   // 1.83.2
        const auto& d = proc.doc(); const auto& pl = d.plan; const auto& A = proc.arrangement();
        auto P = panelBox(g, {972, 4, 290, 582}, "");
        const float L = P.getX(), PW = P.getWidth();
        float y = P.getY() + 2;
        const int si = panelSection();
        const bool hasSec = si >= 0 && si < (int) pl.sections.size();
        {   // the section, its bars, the pin
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(zetta(6.0f, false, 0.25f)); tDrawText(g, "SECTION", juce::Rectangle<float>(L, y, 100, 12), juce::Justification::centredLeft);
            const juce::String nm = hasSec ? s8(pl.sections[(size_t) si].name) : juce::String("none");
            auto pin = juce::Rectangle<float>(L + PW - 26, y + 14, 24, 24);
            auto sm = juce::Rectangle<float>(pin.getX() - 84, y + 14, 80, 24);
            const float nmW = std::min(textWidth(ui(17.0f, Weight::Semibold), nm) + 4, sm.getX() - L - 70);
            g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(17.0f, Weight::Semibold)); tDrawText(g, nm, juce::Rectangle<float>(L, y + 13, nmW, 26), juce::Justification::centredLeft, true);
            if (hasSec) { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(mono(9.0f)); tDrawText(g, "bars " + juce::String(pl.sections[(size_t) si].startBar + 1) + U8("\xe2\x80\x93") + juce::String(pl.sections[(size_t) si].endBar), juce::Rectangle<float>(L + nmW + 6, y + 13, 66, 26), juce::Justification::centredLeft, true); }
            chip(g, pin, pinnedSec >= 0 ? U8("\xe2\x97\x8f") : U8("\xe2\x97\x8b"), pinnedSec >= 0 ? ChipStyle::Cyan : ChipStyle::Ghost, isHover(pin), 5, 7);
            hit(pin, [this, si] { pinnedSec = pinnedSec >= 0 ? -1 : si; repaint(); }, pinnedSec >= 0 ? "Pinned: the panel stays on this section (click: follow the cursor again)" : "Pin: keep the panel on this section (else it follows where you click)");
            if (hasSec) {
                chip(g, sm, U8("Section \xe2\x96\xbe"), ChipStyle::Ghost, isHover(sm), 5, 7);
                hit(sm, [this, sm, si] { sectionMenu(sm, si); }, "This section: build, transition, variation, ending, colour, rename, length, split, join, delete");
            }
        }
        y += 14;
        y += 32;
        {   // Orchestrate / Idea / Bars
            auto seg = juce::Rectangle<float>(L, y, PW, 32); track(g, seg, 8);
            static const char* tn[3] = {"Orchestrate", "Idea", "Bars"};
            const bool orchHere = hasSec && !pl.sections[(size_t) si].orch.empty();
            const int on = ed.hasSelection() ? 2 : scoreTab;
            for (int i = 0; i < 3; ++i) {
                const float tw = (PW - 8) / 3;
                auto r = juce::Rectangle<float>(seg.getX() + 4 + i * tw, seg.getY() + 3, tw, 26);
                chip(g, r, juce::String(tn[i]) + (i == 0 && orchHere ? U8(" \xe2\x97\x8f") : juce::String()), on == i ? ChipStyle::On : ChipStyle::Ghost, isHover(r), 6, 7.5f);
                hit(r, [this, i] { scoreTab = i; if (i != 2 && ed.hasSelection()) ed.clearSelection(); repaint(); },
                    i == 0 ? juce::String("Your orchestration of this section (the voices, who plays each)") : i == 1 ? juce::String("The idea that plays this section") : juce::String("Bars: chords, transpose, find the rhythm"));
            }
            y += 42;
            if (on == 2) { paintBarsPanel(g, L, y, PW, P); return; }
            auto box = juce::Rectangle<float>(L, y, PW, 72);   // 1.82.2: taller: the words wrap left of the button
            g.setColour(juce::Colours::white.withAlpha(0.05f)); g.fillRoundedRectangle(box, 8);
            if (on == 0) {
                const bool mine = hasSec && !pl.sections[(size_t) si].orch.empty();
                g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(12.5f, Weight::Medium));
                tDrawText(g, mine ? (pl.sections[(size_t) si].ownName.empty() ? juce::String("Your orchestration") : s8(pl.sections[(size_t) si].ownName)) + U8(" \xc2\xb7 ") + juce::String(pl.orchVoices) + " voices" : juce::String("Not orchestrated"), box.reduced(10, 0).withTrimmedRight(70).withTrimmedTop(4).withHeight(22), juce::Justification::centredLeft, true);
                g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(10.5f));
                tDrawFittedText(g, mine ? (pl.sections[(size_t) si].ownAround ? juce::String("The idea plays around your voices") : juce::String("Only your voices play here")) : juce::String("The idea plays it. Start: split your sketch into voices, pick who plays each"), box.reduced(10, 0).withTrimmedRight(70).withTrimmedTop(26).withHeight(42).toNearestInt(), juce::Justification::topLeft, 3, 0.9f);
                auto go = juce::Rectangle<float>(box.getRight() - 64, box.getCentreY() - 13, 56, 26);
                chip(g, go, mine ? U8("Edit \xe2\x96\xb8") : U8("Start \xe2\x96\xb8"), ChipStyle::On, isHover(go), 6, 7.5f);
                if (hasSec) hit(go, [this, si] { const auto& sc = proc.doc().plan.sections[(size_t) si]; ed.showOverlay(makeMagicPianoCard(ed, sc.startBar, sc.endBar)); }, "Open Orchestrate for this section");
            } else {
                const int idea = hasSec ? pl.sections[(size_t) si].idea : -1;
                g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(12.5f, Weight::Medium));
                tDrawText(g, idea >= 0 && idea < ideaCount(pl) ? s8(ideaAt(pl, idea).name) : juce::String("No idea"), box.reduced(10, 0).withTrimmedRight(70).withTrimmedTop(4).withHeight(22), juce::Justification::centredLeft, true);
                const int lead = hasSec ? pl.sections[(size_t) si].lead : -1;
                g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(10.5f));
                tDrawFittedText(g, lead >= 0 && lead < ideaCount(pl) ? "Lead: " + s8(ideaAt(pl, lead).name) : juce::String("No lead idea"), box.reduced(10, 0).withTrimmedRight(70).withTrimmedTop(26).withHeight(32).toNearestInt(), juce::Justification::topLeft, 2, 0.9f);
                auto ch = juce::Rectangle<float>(box.getRight() - 70, box.getCentreY() - 13, 62, 26);
                chip(g, ch, U8("Change \xe2\x96\xbe"), ChipStyle::On, isHover(ch), 6, 7.5f);
                hit(ch, [this, ch] { pickMenu(0, ch); }, "Another idea for this section");
            }
            y += 80;
            if (on == 0 && hasSec) {   // 1.82.5: the stage's choices for this section: who plays (the ensemble) and the colour
                const auto& sc = pl.sections[(size_t) si];
                const int ens = sc.ensembleSec >= 0 ? sc.ensembleSec : -2;
                const juce::String en = ens >= 0 && ens < (int) ensembles().size() ? juce::String(ensembles()[(size_t) ens].name) : juce::String("As the song");
                const juce::String cn = sc.colourSec >= 0 && sc.colourSec < (int) Colour::Count ? juce::String(colourName((Colour) sc.colourSec)) : juce::String("As the song");
                const float hw = (PW - 6) / 2;
                auto pr = juce::Rectangle<float>(L, y, hw, 40), cr = juce::Rectangle<float>(L + hw + 6, y, hw, 40);
                for (int k = 0; k < 2; ++k) {
                    const auto r = k == 0 ? pr : cr;
                    g.setColour(juce::Colours::white.withAlpha(isHover(r) ? 0.09f : 0.05f)); g.fillRoundedRectangle(r, 7);
                    g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f)); tDrawText(g, k == 0 ? "PLAYERS" : "COLOUR", r.reduced(9, 0).withHeight(18).translated(0, 3), juce::Justification::centredLeft);
                    g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(11.0f, Weight::Medium));
                    tDrawFittedText(g, (k == 0 ? en : cn) + U8(" \xe2\x96\xbe"), r.reduced(9, 0).withTrimmedTop(18).withHeight(18).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
                }
                hit(pr, [this, si, pr] {
                    juce::PopupMenu m; const auto& E = ensembles(); const auto& s0 = proc.doc().plan.sections[(size_t) si];
                    m.addSectionHeader("Who plays in " + s8(s0.name));
                    m.addItem(1000, "As the song", true, s0.ensembleSec == -2); m.addSeparator();
                    for (size_t i = 0; i < E.size(); ++i) m.addItem(1 + (int) i, juce::String(E[i].name) + U8("  \xc2\xb7  ") + E[i].says, true, s0.ensembleSec == (int) i);
                    menu(m, pr, [this, si] (int r) {
                        if (r <= 0) return;
                        const int i = r == 1000 ? -2 : r - 1;
                        proc.edit(i == -2 ? juce::String("Section ensemble: as the song") : juce::String("Section ensemble: ") + ensembles()[(size_t) i].name, [i, si] (Doc& dd) {
                            if (si >= (int) dd.plan.sections.size()) return;
                            auto& s2 = dd.plan.sections[(size_t) si];
                            s2.ensembleSec = i;
                            if (i < 0) return;
                            const auto& ps = ensembles()[(size_t) i].parts;
                            if (ps.empty()) { s2.partOnSec.fill(true); for (int q = kParts182; q < kParts; ++q) s2.partOnSec[(size_t) q] = dd.plan.partOn[(size_t) q]; }
                            else { s2.partOnSec.fill(false); for (int p : ps) s2.partOnSec[(size_t) p] = true; }
                        });
                    });
                }, "Who plays in this section: the whole orchestra, strings only, a chamber group... (as on the stage)");
                hit(cr, [this, si, cr] {
                    juce::PopupMenu m; const auto& s0 = proc.doc().plan.sections[(size_t) si];
                    m.addSectionHeader("The colour of " + s8(s0.name));
                    m.addItem(1000, "As the song (" + juce::String(colourName(proc.doc().plan.colour)) + ")", true, s0.colourSec < 0); m.addSeparator();
                    for (int i = 0; i < (int) Colour::Count; ++i) m.addItem(1 + i, juce::String(colourName((Colour) i)) + U8("  \xc2\xb7  ") + colourSays((Colour) i), true, s0.colourSec == i);
                    menu(m, cr, [this, si] (int r) {
                        if (r <= 0) return;
                        const int i = r == 1000 ? -1 : r - 1;
                        proc.edit(i < 0 ? juce::String("Section colour: as the song") : U8("Section colour ") + colourName((Colour) i), [i, si] (Doc& dd) { if (si < (int) dd.plan.sections.size()) dd.plan.sections[(size_t) si].colourSec = i; });
                    });
                }, "The colour of this section: warm, bright, dark, transparent, epic, chamber (as on the stage)");
                y += 48;
                if (si > 0) {   // 1.82.5: the transition into this section (from the one before), here too
                    auto tr = juce::Rectangle<float>(L, y, PW, 40);
                    g.setColour(juce::Colours::white.withAlpha(isHover(tr) ? 0.09f : 0.05f)); g.fillRoundedRectangle(tr, 7);
                    g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f)); tDrawText(g, "INTO " + s8(sc.name).toUpperCase() + " FROM " + s8(pl.sections[(size_t) si - 1].name).toUpperCase(), tr.reduced(9, 0).withHeight(18).translated(0, 3), juce::Justification::centredLeft, true);
                    g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(11.0f, Weight::Medium));
                    tDrawFittedText(g, juce::String(transitionName((Transition) std::clamp(sc.transIn, 0, (int) Transition::Count - 1))) + U8(" \xe2\x96\xbe"), tr.reduced(9, 0).withTrimmedTop(18).withHeight(18).toNearestInt(), juce::Justification::centredLeft, 1, 0.75f);
                    hit(tr, [this, si, tr] {
                        juce::PopupMenu m; const auto& s0 = proc.doc().plan.sections[(size_t) si];
                        m.addSectionHeader("The transition into " + s8(s0.name));
                        for (int k = 0; k < (int) Transition::Count; ++k) m.addItem(1 + k, juce::String(transitionName((Transition) k)) + U8("  \xc2\xb7  ") + transitionSays((Transition) k), true, s0.transIn == k);
                        menu(m, tr, [this, si] (int r) {
                            if (r <= 0) return;
                            const int k = r - 1;
                            if (k == (int) Transition::Modulation) { proc.edit("Modulation", [si] (Doc& d) { modulateInto(d, si, 2); }); ed.toast(U8("Up a step from here, through its dominant. Cmd+Z to undo."), 5); return; }
                            proc.edit("Transition", [si, k] (Doc& d) { if (si < (int) d.plan.sections.size()) d.plan.sections[(size_t) si].transIn = k; });
                        });
                    }, "How the music goes into this section from the one before: a riser, a swell, a drum fill, a pause, a modulation...");
                    y += 48;
                }
            }
        }
        // every instrument, by family: on here, what it does, its switch
        auto list = juce::Rectangle<float>(L, y, PW, P.getBottom() - y);
        scorePanelArea = list;
        if (scorePanelTotal > 0) scorePanelScroll = juce::jlimit(0.0f, std::max(0.0f, scorePanelTotal - list.getHeight()), scorePanelScroll);   // 1.82.4: never past the end
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(list.toNearestInt());
        float yy = y - scorePanelScroll; int lastF = -1;
        const auto playing = playingParts();
        for (int p : scoreParts()) {
            const bool plays = std::find(playing.begin(), playing.end(), p) != playing.end();
            const int oo = hasSec ? orchPartPlays(pl, pl.sections[(size_t) si], p) : -1;
            const bool on = hasSec ? (oo >= 0 ? oo == 1 : partOnAt(pl, si, p)) : pl.partOn[(size_t) p];
            if (!plays && !on && !showMoreRows && p != selectedPartPanel) continue;
            const int f = scoreFamily(p);
            if (f != lastF) { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(zetta(6.0f, false, 0.25f)); tDrawText(g, famName(f), juce::Rectangle<float>(L, yy + 6, PW, 12), juce::Justification::centredLeft); yy += 20; lastF = f; }
            auto r = juce::Rectangle<float>(L, yy, PW, 20);
            if (p == selectedPartPanel) { g.setColour(juce::Colours::white.withAlpha(0.07f)); g.fillRoundedRectangle(r, 5); }
            const bool heard = hasSec && si < (int) A.cells.size() && A.cells[(size_t) si][(size_t) p].role != Role::Rest && on;
            g.setColour(on ? famColour(p) : juce::Colour(0xff4A3F38)); g.fillEllipse(r.getX() + 4, r.getCentreY() - 3.5f, 7, 7);
            g.setColour(on ? juce::Colour(0xffF3EADF) : juce::Colour(0xff7A6E66)); g.setFont(ui(11.5f));
            tDrawText(g, part(p).name, r.withTrimmedLeft(17).withWidth(110), juce::Justification::centredLeft, true);
            juce::String job = !on ? (oo == 0 || (hasSec && pl.sections[(size_t) si].ensembleSec != -2) ? juce::String("off here") : juce::String("not here"))
                                   : heard ? juce::String(roleName(A.cells[(size_t) si][(size_t) p].role)) : juce::String("resting here");
            if (heard && A.cells[(size_t) si][(size_t) p].role == Role::AsWritten && A.cells[(size_t) si][(size_t) p].line >= 0) {
                const int li = A.cells[(size_t) si][(size_t) p].line; job = li < (int) d.song.lines.size() ? s8(d.song.lines[(size_t) li].name) : juce::String("your line");
            }
            {   // 1.82.9: beside it, its group (what its button says), not its job
                const int gs = hasSec ? pl.sections[(size_t) si].cells[(size_t) p].group : -1;
                const int au = hasSec && si < (int) A.cells.size() ? A.cells[(size_t) si][(size_t) p].mixGroup : -1;
                static const char* gn[4] = {"Rhythm", "Melody", "Flourish", "Percussion"};
                const int shownG = gs >= 0 ? gs : (au == 1 ? 1 : au == 3 ? 3 : au >= 0 ? 0 : -1);
                if (on) job = shownG >= 0 ? juce::String(gn[shownG]) : juce::String("Rhythm");
                g.setColour(gs >= 0 ? juce::Colour(0xffE9DFD2) : juce::Colour(0xffB5A79A)); g.setFont(ui(9.5f));
                tDrawText(g, job, juce::Rectangle<float>(r.getX() + 126, r.getY(), PW - 126 - 60, 20), juce::Justification::centredRight, true);
            }
            {   // 1.82.5: its group (Melody, Rhythm, Flourish, Percussion): the Mixer fader and the light it follows here
                const int gsel = hasSec ? pl.sections[(size_t) si].cells[(size_t) p].group : -1;
                const int auto0 = hasSec && si < (int) A.cells.size() ? A.cells[(size_t) si][(size_t) p].mixGroup : -1;   // as it plays: 0 RHYT 1 LEAD 2 PIAN 3 PERC
                auto lightOfGroup = [] (int gg) { return gg == 0 ? 1 : gg == 1 ? 0 : gg == 2 ? 2 : 3; };
                auto gb = juce::Rectangle<float>(r.getRight() - 52, r.getCentreY() - 7, 14, 14);
                if (gsel >= 0) { g.setColour(lightColour(lightOfGroup(gsel))); g.fillEllipse(gb.reduced(1.5f)); }
                else { g.setColour((auto0 >= 0 ? lightColour(auto0 == 1 ? 0 : auto0 == 3 ? 3 : 1) : juce::Colour(0xff7A6E66)).withAlpha(0.8f)); g.drawEllipse(gb.reduced(2.0f), 1.4f); }
                if (list.contains(r.getCentre()) && hasSec) hit(juce::Rectangle<float>(r.getX() + 126, r.getY(), gb.getRight() + 3 - (r.getX() + 126), r.getHeight()), [this, p, si, gb] {   // 1.83.6: its group's name opens it too (not only the dot)
                    juce::PopupMenu m; const auto& s0 = proc.doc().plan.sections[(size_t) si]; const int cur = s0.cells[(size_t) p].group;
                    m.addSectionHeader(juce::String(part(p).name) + U8(" \xc2\xb7 its group in ") + s8(s0.name));
                    static const char* nm[4] = {"Rhythm", "Melody", "Flourish", "Percussion"};
                    static const char* says[4] = {"its Mixer fader RHYT, the Rhythm light, the Rhythm curve", "its Mixer fader MELO, the Melody light, the Melody curve", "its Mixer fader FLOU, the Flourish light, the Flourish curve", "its Mixer fader PERC, the Percussion light, the Percussion curve"};
                    for (int k : {1, 0, 2, 3}) m.addItem(101 + k, juce::String(nm[k]) + U8("  \xc2\xb7  ") + says[k], true, cur == k);
                    m.addSeparator();
                    juce::PopupMenu all; for (int k : {1, 0, 2, 3}) all.addItem(201 + k, nm[k]);
                    m.addSubMenu("In every section", all);
                    menu(m, gb, [this, p, si] (int r) {
                        if (r <= 100 || r == 200) return;
                        const bool every = r >= 200; const int k = (every ? r - 200 : r - 100) - 1;
                        proc.edit("Group", [p, si, k, every] (Doc& dd) {
                            for (int i = 0; i < (int) dd.plan.sections.size(); ++i) if (every || i == si) dd.plan.sections[(size_t) i].cells[(size_t) p].group = k;
                        });
                    });
                }, U8("Its group here: Melody, Rhythm, Flourish or Percussion (the Mixer fader that moves it, the light that switches it). A ring: not chosen yet (Batuta's guess)"));
            }
            auto sw = juce::Rectangle<float>(r.getRight() - 32, r.getCentreY() - 8, 30, 16);
            g.setColour(on ? juce::Colour(0xffE8B66B) : juce::Colour(0xff3B2E26)); g.fillRoundedRectangle(sw, 8);
            g.setColour(on ? juce::Colours::white : juce::Colour(0xff776A60)); g.fillEllipse(on ? sw.getRight() - 14 : sw.getX() + 2, sw.getY() + 2, 12, 12);
            if (list.contains(r.getCentre())) {
                hit(sw, [this, p, si, on] {
                    if (si < 0) { proc.edit("Part on/off", [p] (Doc& dd) { setPartOn(dd.plan, dd.song, p, !dd.plan.partOn[(size_t) p]); }); return; }
                    proc.edit("Part on/off here", [p, si] (Doc& dd) {
                        if (si >= (int) dd.plan.sections.size()) return;
                        auto& s2 = dd.plan.sections[(size_t) si];
                        if (const int now = orchPartPlays(dd.plan, s2, p); now >= 0) { s2.orchOn[p] = now == 1 ? 0 : 1; return; }
                        if (!dd.plan.partOn[(size_t) p]) dd.plan.partOn[(size_t) p] = true;   // a new instrument: in the song now (on in this section only)
                        if (s2.ensembleSec == -2) { s2.partOnSec = dd.plan.partOn; for (int q = kParts182; q < kParts; ++q) if (q != p) s2.partOnSec[(size_t) q] = false; }
                        s2.ensembleSec = -1;
                        s2.partOnSec[(size_t) p] = !s2.partOnSec[(size_t) p];
                        if (s2.partOnSec[(size_t) p]) for (size_t o = 0; o < dd.plan.sections.size(); ++o) if ((int) o != si && dd.plan.sections[o].ensembleSec == -2 && newPart182(p)) { auto& so = dd.plan.sections[o]; so.partOnSec = dd.plan.partOn; so.ensembleSec = -1; so.partOnSec[(size_t) p] = false; }
                    });
                    if (!on) { selectedPartPanel = p; ed.openPlayerCard(p); }   // switched on: its card, to give it a job
                }, on ? juce::String("Switch it off in this section") : juce::String("Switch it on in this section (its card opens: give it a job)"));
                hit(r.withWidth(hasSec ? 124.0f : r.getWidth() - 40), [this, p] { selectPart(p); }, juce::String(part(p).name) + ": double-click for its card");   // 1.83.7: only its name (it covered the group button, which then never opened)
            }
            yy += 20;
        }
        {   // 1.82.4: the percussion beyond the orchestra's own: the ones that play here or anywhere, then "+ more percussion"
            if (lastF != 2) { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(zetta(6.0f, false, 0.25f)); tDrawText(g, famName(2), juce::Rectangle<float>(L, yy + 6, PW, 12), juce::Justification::centredLeft); yy += 20; }
            const auto& cat = percCatalog();
            for (size_t k = 0; k < cat.size(); ++k) {
                if (percIsWind((int) k)) continue;
                const bool here = hasSec && extraPlaysIn((int) k, si);
                const bool anywhere = k < A.perc.size() && !A.perc[k].empty();
                const int mode = hasSec && pl.sections[(size_t) si].percCells.count((int) k) ? pl.sections[(size_t) si].percCells.at((int) k).mode : 0;
                if (!here && !anywhere && mode != 1) continue;
                const bool on = here || mode == 1;
                const int pp = kPercMixBase + (int) k;
                auto r = juce::Rectangle<float>(L, yy, PW, 20);
                g.setColour(on ? famColour(pp) : juce::Colour(0xff4A3F38)); g.fillEllipse(r.getX() + 4, r.getCentreY() - 3.5f, 7, 7);
                g.setColour(on ? juce::Colour(0xffF3EADF) : juce::Colour(0xff7A6E66)); g.setFont(ui(11.5f));
                tDrawText(g, cat[k].name, r.withTrimmedLeft(17).withWidth(150), juce::Justification::centredLeft, true);
                g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.5f));
                tDrawText(g, here ? juce::String("plays here") : on ? juce::String("on here") : mode == 2 ? juce::String("off here") : juce::String("not here"), juce::Rectangle<float>(r.getX() + 160, r.getY(), PW - 160 - 40, 20), juce::Justification::centredRight, true);
                auto sw = juce::Rectangle<float>(r.getRight() - 32, r.getCentreY() - 8, 30, 16);
                g.setColour(on ? juce::Colour(0xffE8B66B) : juce::Colour(0xff3B2E26)); g.fillRoundedRectangle(sw, 8);
                g.setColour(on ? juce::Colours::white : juce::Colour(0xff776A60)); g.fillEllipse(on ? sw.getRight() - 14 : sw.getX() + 2, sw.getY() + 2, 12, 12);
                if (list.contains(r.getCentre())) {
                    hit(sw, [this, k, si, on, pp] { setExtraHere((int) k, si, !on); if (!on) openRow(pp); }, on ? juce::String("Switch it off in this section") : juce::String("Switch it on in this section (its steps open: write what it plays)"));
                    hit(r.withTrimmedRight(40), [this, pp] { openRow(pp); }, juce::String(cat[k].name) + ": open its steps");
                }
                yy += 20;
            }
            auto mr = juce::Rectangle<float>(L, yy + 3, PW, 22);
            if (list.contains(mr.getCentre())) {
                g.setColour(juce::Colours::white.withAlpha(isHover(mr) ? 0.10f : 0.05f)); g.fillRoundedRectangle(mr, 6);
                g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(11.0f, Weight::Medium));
                tDrawText(g, U8("+ more percussion\xe2\x80\xa6"), mr.reduced(10, 0), juce::Justification::centredLeft);
                hit(mr, [this, mr] { morePercMenu(mr); }, "Every percussion instrument: pick one to play in this section");
            }
            yy += 30;
        }
        scorePanelTotal = yy + scorePanelScroll - y;
    }
    juce::Rectangle<float> scorePanelArea; float scorePanelTotal = 0;
    void sectionMenu(juce::Rectangle<float> where, int si) { ed.sectionMenuAt(si, this, where); }
    // ---------------------------------------------------------------- right panel
    void paintPanel(juce::Graphics& g) {
        if (orchView) { paintScorePanel(g); return; }   // 1.82
        const auto& d = proc.doc();
        const auto& s = d.song;
        auto P = panelBox(g, {972, 4, 290, 582}, "");
        float y = P.getY() + 4;
        const float L = P.getX(), PW = P.getWidth();
        {   // 1.70: three tabs. Notes and Bars show what you picked; Lines your lines and how you record
            const int on = (pTab == 3 || voiceMode) ? 3 : ed.hasSelection() ? 2 : pTab == 1 ? 0 : pTab;   // 1.82: no Notes tab (right-click the notes)
            auto seg = juce::Rectangle<float>(L, y - 3, PW, 34); track(g, seg, 8);   // 1.70: as the mockup
            static const char* tn[4] = {"Lines", "Notes", "Bars", "Voices"};   // 1.84: Orchestrate is Voices
            for (int i = 0; i < 4; ++i) {
                if (i == 1) continue;   // 1.82: the Notes tab is gone: right-click the notes you picked
                const float tw = (PW - 8 - 92) / 2;   // 1.76: Orchestrate's tab is wider (its name fits)
                auto r = juce::Rectangle<float>(seg.getX() + 4 + (i == 0 ? 0 : i == 2 ? tw : 2 * tw), seg.getY() + 4, i == 3 ? 92.0f : tw, 26);
                chip(g, r, tn[i], on == i ? ChipStyle::On : ChipStyle::Ghost, isHover(r), 6, 7.5f);
                hit(r, [this, i] { pTab = i; if (i != 3) voiceMode = false; else voiceMode = true; if (i == 0) { selectedNotes.clear(); if (ed.hasSelection()) ed.clearSelection(); linesOpen = true; } repaint(); },
                    i == 0 ? juce::String("Your lines and how you record") : i == 1 ? juce::String("The notes you picked: click one, or drag around some") : i == 2 ? juce::String("The bars you picked: drag along the ruler")
                           : juce::String("Voices: your voices, and who plays each one, section by section"));
            }
            y += 47;
            if (on == 3) { paintOrchestrate(g, L, y, PW, P.getBottom()); return; }
            if (on != 0 && selectedNotes.empty() && !ed.hasSelection()) {
                bodyText(g, on == 1 ? "Click a note in the score, or drag around some notes: they show here, with what you can do to them." : "Drag along the bar numbers to pick some bars: they show here, with what you can do to them.", {L, y, PW, 60}, 12, muted);
                return;
            }
        }
        if (false && !selectedNotes.empty()) {   // 1.82: gone (right-click the notes). 1.70: as the mockup: the line and the bars, how many; velocity; move; length and time; line; delete
            const auto& sn = proc.doc().song;
            int firstLine = -1, b0 = 1 << 30, b1 = -1, avg = 0, cnt = 0;
            for (auto& r : selectedNotes) if (auto* n = find(r)) { avg += n->vel; ++cnt; if (firstLine < 0) firstLine = r.line; const int bb = sn.barAt(n->start); b0 = std::min(b0, bb); b1 = std::max(b1, bb); }
            avg = cnt ? avg / cnt : 90;
            if (velPreview >= 0) avg = velPreview;   // 1.72.8: while you drag
            const bool oneLine = [&] { for (auto& r : selectedNotes) if (r.line != firstLine) return false; return true; }();
            const juce::Colour lc = firstLine >= 0 && oneLine ? lineColour(firstLine) : juce::Colour(0xffB5A79A);
            g.setColour(lc); g.setFont(zetta(7, false, 0.3f));
            tDrawText(g, (firstLine >= 0 && oneLine ? s8(sn.lines[(size_t) firstLine].name).toUpperCase() : juce::String("SEVERAL LINES")) + U8(" \xc2\xb7 BARS ") + juce::String(b0 + 1) + (b1 > b0 ? U8("\xe2\x80\x93") + juce::String(b1 + 1) : juce::String()), juce::Rectangle<float>(L, y, PW, 9), juce::Justification::centredLeft, true);
            y += 13;
            g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(20.0f, Weight::Semibold)); tDrawText(g, juce::String((int) selectedNotes.size()) + (selectedNotes.size() == 1 ? " note" : " notes"), juce::Rectangle<float>(L, y, PW, 24), juce::Justification::centredLeft);
            y += 36;
            g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(12.0f)); tDrawText(g, "Velocity", juce::Rectangle<float>(L, y, PW, 15), juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xffE8B66B)); g.setFont(mono(9.5f)); tDrawText(g, juce::String(avg), juce::Rectangle<float>(L, y, PW, 15), juce::Justification::centredRight);
            y += 21;
            {   // a brass slider, as the Mixer's
                auto sl = juce::Rectangle<float>(L, y, PW, 5);
                g.setColour(juce::Colour(0xff070403)); g.fillRoundedRectangle(sl, 2.5f);
                const float fx = sl.getX() + sl.getWidth() * avg / 127.0f;
                g.setGradientFill(juce::ColourGradient(juce::Colour(0xff9A6B2C), sl.getX(), 0, juce::Colour(0xffF4D69A), fx, 0, false)); g.fillRoundedRectangle(sl.withWidth(fx - sl.getX()).reduced(0, 1), 1.5f);
                auto cap = juce::Rectangle<float>(fx - 6, sl.getCentreY() - 9, 12, 18);
                g.setGradientFill(juce::ColourGradient(juce::Colour(0xffFBE7BD), 0, cap.getY(), juce::Colour(0xffA9772F), 0, cap.getBottom(), false)); g.fillRoundedRectangle(cap, 3);
                velSliderR = sl;   // 1.72.8: click or drag (mouseDown/Drag/Up)
                hitE(sl.expanded(0, 12), [] (const juce::MouseEvent&) {}, "Set how hard the selected notes are played: click or drag");
            }
            y += 25;
            const float hw = (PW - 6) / 2;
            auto pair = [&] (const juce::String& a, std::function<void()> fa, const juce::String& ta, const juce::String& b, std::function<void()> fb, const juce::String& tb) {
                auto r1 = juce::Rectangle<float>(L, y, hw, 28), r2 = r1.translated(hw + 6, 0);
                chip(g, r1, a, ChipStyle::Off, isHover(r1), 6, 7); hit(r1, fa, ta);
                chip(g, r2, b, ChipStyle::Off, isHover(r2), 6, 7); hit(r2, fb, tb);
                y += 34;
            };
            sectionTitle(g, "Move", {L, y, PW, 15}); y += 23;
            pair(U8("\xe2\x86\x91 Semitone"), [this] { transposeSel(1); }, U8("Up a semitone (\xe2\x86\x91)"), U8("\xe2\x86\x93 Semitone"), [this] { transposeSel(-1); }, U8("Down a semitone (\xe2\x86\x93)"));
            pair(U8("\xe2\x86\x91 Octave"), [this] { transposeSel(12); }, U8("Up an octave (Shift+\xe2\x86\x91)"), U8("\xe2\x86\x93 Octave"), [this] { transposeSel(-12); }, U8("Down an octave (Shift+\xe2\x86\x93)"));
            y += 8;
            sectionTitle(g, "Length and time", {L, y, PW, 15}); y += 23;
            pair("Shorter", [this] { lengthSel(-1); }, "Shorter by the grid (" + gridName(snap > 0 ? snap : 0.125) + ")", "Longer", [this] { lengthSel(1); }, "Longer by the grid (" + gridName(snap > 0 ? snap : 0.125) + ")");
            pair("Quantize (Q)", [this] { quantizeSel(); }, qGrid < 0 ? juce::String("Batuta finds the rhythm you meant (8ths, 16ths, triplets) and puts them on it") : "Their starts toward the grid (" + gridName(qGrid) + ")", "Legato", [this] { legatoSel(); }, "Each note lasts until the next note of its line");
            y += 8;
            sectionTitle(g, "Line", {L, y, PW, 15}); y += 23;
            {
                auto r = juce::Rectangle<float>(L, y, PW, 28);
                g.setColour(juce::Colours::black.withAlpha(0.25f)); g.fillRoundedRectangle(r, 6);
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(isHover(r) ? 0.3f : 0.14f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1.0f);
                g.setColour(lc); g.fillEllipse(r.getX() + 11, r.getCentreY() - 3.5f, 7, 7);
                g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(12.0f)); tDrawText(g, firstLine >= 0 && oneLine ? s8(sn.lines[(size_t) firstLine].name) : juce::String("Several lines"), r.withTrimmedLeft(26), juce::Justification::centredLeft, true);
                g.setColour(juce::Colour(0xffE9DFD2)); tDrawText(g, U8("Move to \xe2\x96\xbe"), r.withTrimmedRight(11), juce::Justification::centredRight);
                hit(r, [this, r] {
                    juce::PopupMenu m; const auto& s2 = proc.doc().song;
                    for (int li = 0; li < (int) s2.lines.size(); ++li) m.addItem(100 + li, s8(s2.lines[(size_t) li].name) + U8("  \xc2\xb7  ") + roleLabel(s2.lines[(size_t) li].role));
                    menu(m, r, [this] (int res) { if (res >= 100) { moveToLine(res - 100); repaint(); } });
                }, "Move them to another line");
            }
            y += 40;
            {   // 1.81 MAKE IT AN IDEA: your figure on every chord, in the song and live
                auto mk = juce::Rectangle<float>(L, y, PW, 30);
                chip(g, mk, U8("\xe2\x9c\xa6  Make it an idea"), ChipStyle::On, isHover(mk), 6, 7.5f);
                hit(mk, [this] {
                    std::vector<SNote> ns; for (auto& r : selectedNotes) if (auto* n = find(r)) ns.push_back(*n);
                    if (ns.empty()) return;
                    ed.showOverlay(makeIdeaCard(ed, ns));
                }, "These notes become an idea of yours: the figure plays on every chord, in the song and live (hold a chord: it plays on it)");
            }
            {   // at the bottom: the keys, and Delete
                const float by = P.getBottom() - 30;
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));
                tDrawFittedText(g, U8("Drag to move (Option: a copy) \xc2\xb7 \xe2\x86\x91\xe2\x86\x93 transpose \xc2\xb7 Shift: an octave"), juce::Rectangle<float>(L, by - 44, PW, 32).toNearestInt(), juce::Justification::bottomLeft, 2, 1.0f);
                auto del = juce::Rectangle<float>(L, by, PW, 28);
                const auto red = juce::Colour(0xffE8705A);
                g.setColour(red.withAlpha(isHover(del) ? 0.18f : 0.08f)); g.fillRoundedRectangle(del, 6);
                g.setColour(red.withAlpha(0.6f)); g.drawRoundedRectangle(del.reduced(0.5f), 6, 1.0f);
                g.setColour(red); g.setFont(ui(12.0f)); tDrawText(g, "Delete", del, juce::Justification::centred);
                hit(del, [this] { deleteSel(); }, "Delete them (Delete key)");
            }
            return;
        }
        if (ed.hasSelection()) { paintBarsPanel(g, L, y, PW, P); return; }
        // the whole song: your lines and where recordings go (1.70: as the mockup)
        const juce::Colour creamT {0xffE9DFD2}, greyT {0xff8C7E72}, softT {0xffB5A79A};
        sectionTitle(g, "Your lines", {L, y, PW, 15}); y += 23;
        g.setColour(greyT); g.setFont(ui(12.0f)); tDrawText(g, s8(s.title) + U8(" \xc2\xb7 ") + juce::String(s.bars) + U8(" bars \xc2\xb7 ") + juce::String(juce::roundToInt(s.bpm)) + " BPM" + (s.fromMarkers ? U8(" \xc2\xb7 from Sonotation") : juce::String()), juce::Rectangle<float>(L, y, PW, 15), juce::Justification::centredLeft, true);
        y += 21;
        const int dl = drawLineIndex();
        const int nLines = (int) s.lines.size();
        const int fits = 3;   // three rows; the rest scroll (the wheel, or the list in the menu beside + New line)
        lineScroll = juce::jlimit(0, std::max(0, nLines - fits), lineScroll);
        linesArea = {L, y, PW, 40.0f * fits}; linesFit = fits;
        if (dl >= 0 && pendingShowLine) { if (dl < lineScroll) lineScroll = dl; if (dl >= lineScroll + fits) lineScroll = dl - fits + 1; pendingShowLine = false; }
        for (int li = lineScroll; li < nLines && li < lineScroll + fits; ++li) {
            const auto& l = s.lines[(size_t) li];
            auto row = juce::Rectangle<float>(L, y, PW, 34);
            const bool drawing = li == dl;
            const auto lc = lineColour(li);
            g.setColour(drawing ? lc.withAlpha(0.10f) : juce::Colours::black.withAlpha(0.2f)); g.fillRoundedRectangle(row, 7);
            g.setColour(drawing ? lc.withAlpha(0.6f) : juce::Colour(0xffFAD9BB).withAlpha(isHover(row) ? 0.25f : 0.10f)); g.drawRoundedRectangle(row.reduced(0.5f), 7, 1.0f);
            // its dot: full when it plays, a ring when it is off (click it)
            auto dotR = juce::Rectangle<float>(row.getX() + 11, row.getCentreY() - 3.5f, 7, 7);
            if (l.on) { g.setColour(lc); g.fillEllipse(dotR); } else { g.setColour(lc.withAlpha(0.8f)); g.drawEllipse(dotR.reduced(0.5f), 1.2f); }
            hit(dotR.expanded(6), [this, li] { proc.edit("Line on/off", [li] (Doc& dd) { dd.song.lines[(size_t) li].on = !dd.song.lines[(size_t) li].on; analyse(dd.song); }); },
                l.on ? juce::String("It plays: click to switch this line off (Batuta doesn't use it, nor read chords from it)") : juce::String("Off: click to switch this line on"));
            const juce::String roleT = juce::String(roleLabel(l.role)) + U8(" \xe2\x96\xbe");
            const float roleW = textWidth(ui(10.5f), roleT) + 2;
            auto pen = juce::Rectangle<float>(row.getRight() - 9 - 40, row.getY(), 40, 34);
            auto rr = juce::Rectangle<float>(pen.getX() - 8 - roleW, row.getY(), roleW, 34);
            g.setColour(l.on ? juce::Colour(0xffF3EADF) : greyT); g.setFont(ui(12.0f));
            juce::String nm = s8(l.name); if (l.player >= 0) nm << U8("  \xe2\x99\xaa ") << part(l.player).name;
            tDrawText(g, nm, juce::Rectangle<float>(row.getX() + 26, row.getY(), rr.getX() - row.getX() - 32, 34), juce::Justification::centredLeft, true);
            hitE(juce::Rectangle<float>(row.getX() + 22, row.getY(), rr.getX() - row.getX() - 24, 34), [this, li] (const juce::MouseEvent& e) { if (e.getNumberOfClicks() > 1) renameLine(li); else drawLine = li; }, "Click: the pencil draws into this line. Double-click: rename it");
            g.setColour(isHover(rr) ? creamT : softT); g.setFont(ui(10.5f)); tDrawText(g, roleT, rr, juce::Justification::centredRight);
            hit(rr, [this, li, rr] { roleMenu(li, rr); }, "What this line is: lead, second voice, counter-line, harmony, bass, pad, or other (Batuta ignores it)");
            g.setColour(drawing ? lc : greyT); g.setFont(zetta(7, false, 0.1f)); tDrawText(g, "DRAW", pen, juce::Justification::centred, false);
            hit(pen, [this, li] { drawLine = li; }, "The pencil draws into this line");
            y += 40;
        }
        y += 40.0f * (float) std::max(0, fits - std::min(nLines, fits));
        {   // + New line, and every line in a menu (it says how many; the wheel scrolls the rows)
            auto nl = juce::Rectangle<float>(L, y, PW - 76, 28), all = juce::Rectangle<float>(L + PW - 70, y, 70, 28);
            chip(g, nl, "+ New line", ChipStyle::Off, isHover(nl), 6, 7);
            hit(nl, [this] { addLineMenu(); }, "Add a line: a second voice, a counter-line, another harmony...");
            chip(g, all, juce::String(nLines) + (nLines == 1 ? " line" : " lines") + U8(" \xe2\x96\xbe"), ChipStyle::Off, isHover(all), 6, 7);
            hit(all, [this, all] {
                juce::PopupMenu m; const auto& s2 = proc.doc().song; const int dl2 = drawLineIndex();
                m.addSectionHeader("Your lines");
                for (int li = 0; li < (int) s2.lines.size(); ++li) m.addItem(1 + li, s8(s2.lines[(size_t) li].name) + (s2.lines[(size_t) li].on ? juce::String() : juce::String(" (off)")), true, li == dl2);
                menu(m, all, [this] (int r) { if (r > 0) { drawLine = r - 1; pendingShowLine = true; repaint(); } });
            }, "Every line: pick one to draw into (the list shows three; the wheel scrolls them)");
            y += 46;
        }
        // ---- 1.2 recording: what the orchestra plays (rhythm, lead, flourish) and how you record
        {
            const int si = recSection();
            const auto& d0 = proc.doc();
            const Section& tgt = si >= 0 ? d0.plan.sections[(size_t) si] : d0.plan.live;
            sectionTitle(g, si >= 0 ? "Recording into " + s8(tgt.name) + U8(" \xc2\xb7 bars ") + juce::String(tgt.startBar + 1) + U8("\xe2\x80\x93") + juce::String(tgt.endBar)
                                    : juce::String("Recording into a new section"), {L, y, PW, 15}); y += 23;
            const char* kinds[3] = {"Rhythm", "Lead", "Flourish"};
            const bool leadAlone = tgt.idea >= 0 && tgt.idea < ideaCount(d0.plan) && ideaKind(ideaAt(d0.plan, tgt.idea)) == 2;   // 1.20: a lead playing alone shows as the LEAD
            const juce::String names[3] = {
                leadAlone ? juce::String("none") : s8(ideaAt(d0.plan, tgt.idea).name),
                tgt.lead >= 0 && tgt.lead < ideaCount(d0.plan) && tgt.lead != tgt.idea ? s8(ideaAt(d0.plan, tgt.lead).name) : leadAlone ? s8(ideaAt(d0.plan, tgt.idea).name) : juce::String("none"),
                tgt.flourish >= 0 && tgt.flourish < (int) builtInFlourishes().size() ? s8(builtInFlourishes()[(size_t) tgt.flourish].name) + (tgt.flourishBy > 0 ? U8(" \xc2\xb7 ") + juce::String(flourishByName(tgt.flourishBy)).toLowerCase() : juce::String()) : juce::String("none")};
            for (int k = 0; k < 3; ++k) {
                auto r = juce::Rectangle<float>(L, y, PW, 28);
                g.setColour(juce::Colours::black.withAlpha(0.25f)); g.fillRoundedRectangle(r, 6);
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(isHover(r) ? 0.3f : 0.14f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1.0f);
                g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(12.0f)); tDrawText(g, kinds[k], r.withTrimmedLeft(11), juce::Justification::centredLeft);
                g.setColour(creamT); tDrawText(g, names[k] + U8(" \xe2\x96\xbe"), r.withTrimmedLeft(80).withTrimmedRight(11), juce::Justification::centredRight, true);
                hit(r, [this, k, r] { pickMenu(k, r); }, k == 0 ? "The rhythm idea (or a full ensemble): what plays your chords" : k == 1 ? "The lead idea: who plays your tune (legato or staccato, as you play it)" : "The flourish: runs, sweeps, sparkle around your tune (Batuta writes it, or you do)");
                y += 34;
            }
            y += 12;
            sectionTitle(g, "How you record", {L, y, PW, 15}); y += 23;
            // 1.35: three ways: split, Smart (follows your hands) or one line
            auto seg1 = juce::Rectangle<float>(L, y, PW, 64); track(g, seg1, 8);   // 1.75: two rows (Split, Smart / Magic piano, One line)
            const float cw = (PW - 8) / 2;
            auto a1 = juce::Rectangle<float>(L + 4, y + 4, cw, 26), a3 = a1.translated(cw, 0), a4 = a1.translated(0, 30), a2 = a4.translated(cw, 0);
            const bool magicRec = d0.plan.magicRec && d0.plan.liveTarget == 4 && !(d0.song.recInto >= 0 && d0.song.recInto < (int) d0.song.lines.size());
            const bool smartRec = !magicRec && d0.plan.liveTarget == 4 && !(d0.song.recInto >= 0 && d0.song.recInto < (int) d0.song.lines.size());
            chip(g, a4, "Orchestrate", magicRec ? ChipStyle::On : ChipStyle::Ghost, isHover(a4), 6, 7);   // 1.75
            hit(a4, [this] { proc.edit("Record: magic piano", [] (Doc& dd) { dd.song.recInto = -1; dd.plan.liveTarget = 4; dd.plan.magicRec = true; }); drawLine = -1;
                             ed.toast(U8("Orchestrate: play your piano part, the whole keyboard (you hear a piano). When you stop, Batuta finds its voices: move notes between them, choose who plays each one and in what rhythm, section by section."), 8); },
                "Orchestrate: record your piano part, then choose who plays each voice (note by note) and in what rhythm, section by section");
            const bool split = d0.plan.liveTarget != 1 && d0.plan.liveTarget != 3 && !smartRec && !magicRec;
            chip(g, a1, "Split " + noteNameLogic(d0.plan.splitLive), split ? ChipStyle::On : ChipStyle::Ghost, isHover(a1), 6, 7);
            chip(g, a3, "Smart", smartRec ? ChipStyle::On : ChipStyle::Ghost, isHover(a3), 6, 7);
            hit(a3, [this] { proc.edit("Record: smart", [] (Doc& dd) { dd.song.recInto = -1; dd.plan.liveTarget = 4; dd.plan.magicRec = false; }); drawLine = -1;
                             ed.toast(U8("Smart: anywhere on the keyboard, your lowest note goes into the Bass line, your highest into the Lead, the rest into the Chords. A key alone is the tune. The same as Smart live."), 7); },
                "Smart, follows your hands: no split. Your lowest note the bass, your highest the tune, the rest the chords, wherever you play them");
            const juce::String oneName = d0.plan.liveTarget == 3 ? juce::String(part(d0.plan.liveInstrument).name)
                                       : !split && d0.song.recInto >= 0 && d0.song.recInto < (int) d0.song.lines.size() ? s8(d0.song.lines[(size_t) d0.song.recInto].name) : juce::String("One line");
            chip(g, a2, oneName + U8(" \xe2\x96\xbe"), split || smartRec || magicRec ? ChipStyle::Ghost : ChipStyle::On, isHover(a2), 6, 7);
            hit(a1, [this] { proc.edit("Record: both hands", [] (Doc& dd) { dd.song.recInto = -1; dd.plan.liveTarget = 2; dd.plan.magicRec = false; }); drawLine = -1; },
                "Left hand below " + noteNameLogic(d0.plan.splitLive) + ": the chords for the rhythm idea (your lowest note the bass). Right hand from " + noteNameLogic(d0.plan.splitLive) + ": the tune for the lead idea");
            hit(a2, [this, a2] { oneLineMenu(a2); }, "The whole keyboard for one line: the rhythm, the lead, the bass, a second voice or your flourish");
            y += 70;
            auto seg2 = juce::Rectangle<float>(L, y, PW, 34); track(g, seg2, 8);
            auto r1 = juce::Rectangle<float>(L + 4, y + 4, (PW - 8) / 2, 26), r2 = r1.translated((PW - 8) / 2, 0);
            chip(g, r1, "Replace", s.recReplace ? ChipStyle::On : ChipStyle::Ghost, isHover(r1), 6, 7);
            chip(g, r2, "Add on top", s.recReplace ? ChipStyle::Ghost : ChipStyle::On, isHover(r2), 6, 7);
            hit(r1, [this] { proc.edit("Record: replace", [] (Doc& dd) { dd.song.recReplace = true; }); }, "A new take replaces those bars of the lines it plays into");
            hit(r2, [this] { proc.edit("Record: on top", [] (Doc& dd) { dd.song.recReplace = false; }); }, "A new take is added to what's there (overdub)");
            y += 42;
            auto cp = juce::Rectangle<float>(L, y, PW, 28);
            const bool armed = proc.captureArmed.load(), now = proc.capturing();
            chip(g, cp, now ? U8("\xe2\x97\x8f Capturing what the DAW plays\xe2\x80\xa6") : armed ? U8("Capture is on: press play in your DAW") : juce::String("Capture a region the DAW plays"), armed ? ChipStyle::On : ChipStyle::Off, isHover(cp), 6, 7);
            hit(cp, [this] { proc.captureArmed.store(!proc.captureArmed.load()); if (proc.captureArmed.load()) ed.toast(U8("Capture is on: play the region on Batuta's track in your DAW. When the DAW stops, its notes go into your sketch.")); }, "Paste a region onto Batuta's track in your DAW, press this and play it once: its notes go into your sketch (no need to record or export). Press REC at the top: 4 beats of click, then Batuta plays from the cursor and records; your mod wheel shapes only what you record.");
        }
    }

    // ---- 1.2 the recording panel: the section at the cursor (or the LIVE column in a song with no sections)
    int recSection() const {
        const auto& d = proc.doc();
        if (d.plan.sections.empty()) return -1;
        const int si = sectionAt(d.plan, d.song.barAt(std::max(0.0, proc.cursorBeat)));
        return si >= 0 ? si : (int) d.plan.sections.size() - 1;
    }
    // change the section you record into (and the LIVE column with it, so playing with Logic stopped sounds the same)
    void editRec(const juce::String& what, std::function<void(Section&)> f) {
        const int si = recSection();
        proc.edit(what, [si, f] (Doc& d) { if (si >= 0 && si < (int) d.plan.sections.size()) f(d.plan.sections[(size_t) si]); f(d.plan.live); d.plan.liveFollow = -2; });
    }
    void pickMenu(int k, juce::Rectangle<float> r) {
        const auto& plan = proc.doc().plan;
        juce::PopupMenu m;
        auto byGroup = [&] (int kind, juce::PopupMenu& into) {
            std::vector<std::string> groups;
            for (int i = 0; i < ideaCount(plan); ++i) { const Idea& x = ideaAt(plan, i); if (!x.mine && ideaKind(x) == kind && std::find(groups.begin(), groups.end(), ideaGroup(x)) == groups.end()) groups.push_back(ideaGroup(x)); }
            for (auto& gname : groups) {
                juce::PopupMenu sub;
                for (int i = 0; i < ideaCount(plan); ++i) { const Idea& x = ideaAt(plan, i); if (!x.mine && ideaKind(x) == kind && ideaGroup(x) == gname) sub.addItem(1 + i, s8(x.name)); }
                into.addSubMenu(s8(gname), sub);
            }
        };
        const int si = recSection();
        const Section& tgt = si >= 0 ? plan.sections[(size_t) si] : plan.live;
        if (k == 0) {
            m.addSectionHeader("Rhythm ideas");
            byGroup(1, m);
            juce::PopupMenu full; byGroup(0, full); m.addSubMenu("Full ensembles", full);
            juce::PopupMenu mine; for (int i = 0; i < ideaCount(plan); ++i) if (ideaAt(plan, i).mine) mine.addItem(1 + i, s8(ideaAt(plan, i).name));
            if (mine.getNumItems() > 0) m.addSubMenu("Mine", mine);
        } else if (k == 1) {
            m.addItem(100000, "None (the rhythm idea's own tune, if it has one)", true, tgt.lead < 0);
            m.addSectionHeader("Lead ideas");
            byGroup(2, m);
        } else {
            const auto& F = builtInFlourishes();
            m.addItem(200000, "None", true, tgt.flourish < 0);
            for (int i = 0; i < (int) F.size(); ++i) m.addItem(200001 + i, s8(F[(size_t) i].name) + U8("  \xc2\xb7  ") + s8(F[(size_t) i].says), true, tgt.flourish == i);
            if (tgt.flourish >= 0) {
                m.addSeparator();
                juce::PopupMenu by; for (int b = 0; b <= 4; ++b) by.addItem(201000 + b, flourishByName(b), true, tgt.flourishBy == b);
                m.addSubMenu("Played by", by);
                juce::PopupMenu wh; wh.addItem(202000, "Its own", true, tgt.flourishWhere < 0);
                for (int w = 0; w < 5; ++w) wh.addItem(202001 + w, flourishWhereName(w), true, tgt.flourishWhere == w);
                m.addSubMenu("Where", wh);
            }
            m.addItem(203000, U8("Write your own (record or draw your Flourish line)"));
        }
        menu(m, r, [this, k] (int res) {
            if (res <= 0) return;
            if (k == 0 && res < 100000) {   // 1.2: the rhythm goes under a lead you already have (never replaces it)
                const int idea = res - 1; const int si = recSection();
                ed.chooseIdeaAsking({si}, idea, [this, si, idea] {   // 1.84.6: Replace or Add on top, as in Ideas
                proc.edit("Rhythm idea", [si, idea] (Doc& d) {
                    if (si >= 0 && si < (int) d.plan.sections.size()) {
                        auto& sc = d.plan.sections[(size_t) si];   // 1.9.2: this is the RHYTHM slot: the LEAD slot stays as it is (a full ensemble fills both)
                        chooseIdea(d.plan, sc, idea);   // 1.9.4: into its own place
                        if (ideaKind(ideaAt(d.plan, idea)) <= 1) for (int x = sc.startBar; x < sc.endBar; ++x) d.plan.barIdea.erase(x);   // 1.4.6: bars that had their own idea take the new one too
                    }
                    chooseIdea(d.plan, d.plan.live, idea); d.plan.liveFollow = -2;
                });
                });
                return;
            }
            if (k == 1) {   // 1.20: the lead takes the lead's place, as in Ideas (a lead playing alone is replaced, not doubled; the old lead's fixes go)
                const int idea = res == 100000 ? -1 : res - 1;
                const int si = recSection();
                auto doIt = [this, si, idea] {
                    proc.edit("Lead idea", [si, idea] (Doc& d) {
                        if (si >= 0 && si < (int) d.plan.sections.size()) setLead(d.plan, d.plan.sections[(size_t) si], idea);
                        setLead(d.plan, d.plan.live, idea); d.plan.liveFollow = -2;
                    });
                };
                if (idea < 0) { doIt(); ed.checkClashes(); return; }
                ed.chooseIdeaAsking({si}, idea, doIt);   // 1.84.6: Replace or Add on top, as in Ideas
                return;
            }
            if (res >= 200000 && res < 201000) { const int f = res - 200001; editRec("Flourish", [f] (Section& s) { s.flourish = f; }); return; }
            if (res >= 201000 && res < 202000) { const int b = res - 201000; editRec("Flourish: played by", [b] (Section& s) { s.flourishBy = b; }); return; }
            if (res >= 202000 && res < 203000) { const int w = res - 202001; editRec("Flourish: where", [w] (Section& s) { s.flourishWhere = w; }); return; }
            if (res == 203000) recordInto(LineRole::Flourish, "Flourish");
        });
    }
    // one line at a time: the keyboard, the recording and the pencil on it (made when it isn't there yet)
    void recordInto(LineRole role, const char* name) {
        int li = -1;
        proc.edit(juce::String("Record into ") + name, [role, name, &li] (Doc& d) {
            for (int i = 0; i < (int) d.song.lines.size() && li < 0; ++i) if (d.song.lines[(size_t) i].role == role) li = i;
            if (li < 0) { Line l; l.name = name; l.role = role; l.on = true; d.song.lines.push_back(l); li = (int) d.song.lines.size() - 1; }
            d.song.recInto = li; d.plan.liveTarget = 1;
        });
        drawLine = li;
        ed.toast(juce::String("One line at a time: your whole keyboard plays and records ") + juce::String(name).toLowerCase() + U8(", and only its instruments answer."), 5);
    }
    void oneLineMenu(juce::Rectangle<float> r) {
        juce::PopupMenu m;
        m.addSectionHeader("The whole keyboard for one line");
        m.addItem(1, "Rhythm: your chords (the rhythm idea plays them)");
        m.addItem(2, "Lead: your tune (the lead idea plays it)");
        m.addItem(3, "Bass");
        m.addItem(4, "Second voice");
        m.addItem(5, "Flourish: your own runs");
        {   // 1.4.6: every one of your lines, by name
            const auto& d0 = proc.doc();
            m.addSeparator(); m.addSectionHeader("Into one of your lines");
            for (int li = 0; li < (int) d0.song.lines.size(); ++li)
                m.addItem(300 + li, s8(d0.song.lines[(size_t) li].name) + U8("  \xc2\xb7  ") + roleLabel(d0.song.lines[(size_t) li].role), true, d0.plan.liveTarget == 1 && d0.song.recInto == li);
        }
        m.addSeparator();
        juce::PopupMenu one; oneInstrumentMenu(one, 100, proc.doc());
        m.addSubMenu("Single instrument (exactly as you play)", one);
        menu(m, r, [this] (int res) {
            if (res >= 300 && res < 300 + (int) proc.doc().song.lines.size()) {
                const int li = res - 300;
                proc.edit("Record into a line", [li] (Doc& dd) { dd.song.recInto = li; dd.plan.liveTarget = 1; });
                drawLine = li; pendingShowLine = true;
                ed.toast(U8("One line at a time: your whole keyboard plays and records ") + s8(proc.doc().song.lines[(size_t) li].name) + U8(", and only its instruments answer."), 5);
                return;
            }
            if (res == 1) recordInto(LineRole::Harmony, "Chords");
            else if (res == 2) recordInto(LineRole::Melody, "Tune");
            else if (res == 3) recordInto(LineRole::Bass, "Bass");
            else if (res == 4) recordInto(LineRole::SecondVoice, "Second voice");
            else if (res == 5) recordInto(LineRole::Flourish, "Flourish");
            else if (res >= 100 && res < 100 + kParts) { const int p = res - 100; proc.edit("Live on one instrument", [p] (Doc& dd) { dd.plan.liveTarget = 3; dd.plan.liveInstrument = p; dd.plan.liveVersion = 0; }); }
            else if (res >= 5100 && res < 5400) { const int v = (res - 5000) / 100, p = (res - 5000) % 100; if (p < kParts) proc.edit("Live on one instrument", [p, v] (Doc& dd) { dd.plan.liveTarget = 3; dd.plan.liveInstrument = p; dd.plan.liveVersion = v; }); }
        });
    }

    void paintBarsPanel(juce::Graphics& g, float L, float y, float PW, juce::Rectangle<float> P) {
        const auto& d = proc.doc();
        const auto& s = d.song;
        const int a = ed.selFrom, b = ed.selTo;
        heading(g, b - a == 1 ? "Bar " + juce::String(a + 1) : "Bars " + juce::String(a + 1) + U8("\xe2\x80\x93") + juce::String(b), {L, y - 2, PW - 30, 26}, 19);
        auto x = juce::Rectangle<float>(L + PW - 22, y, 22, 22);
        g.setColour(dim); g.setFont(ui(16)); tDrawText(g, U8("\xc3\x97"), x, juce::Justification::centred); hit(x, [this] { ed.clearSelection(); }, "Back to the whole song (Esc)");
        y += 26;
        const KeySpan* k = s.keyAtBar(a);
        const int si = sectionAt(d.plan, a);
        label(g, ed.selectionText().fromFirstOccurrenceOf(U8("\xc2\xb7 "), false, false) + U8(" \xc2\xb7 ") + s8(keyText(k ? k->tonic : 0, k ? k->mode : 0))
                 + (si >= 0 ? U8(" \xc2\xb7 section ") + s8(d.plan.sections[(size_t) si].name) : juce::String()), {L, y, PW, 18}, 11.5f, muted);
        y += 30;
        // the idea here (choosing one is the Ideas window's job: it opens on these bars)
        sectionTitle(g, "Idea for these bars", {L, y, PW, 16}); y += 24;
        {
            const int now = currentIdea(a);
            const bool twoLines = textWidth(ui(11), s8(ideaAt(d.plan, now).says)) > PW - 20;   // 1.24: a long description on two lines
            auto r = juce::Rectangle<float>(L - 4, y, PW + 8, twoLines ? 62.0f : 48.0f);
            g.setColour(juce::Colour(0xff110B07).withAlpha(0.55f)); g.fillRoundedRectangle(r, 4);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.1f)); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1);
            label(g, s8(ideaAt(d.plan, now).name), {r.getX() + 14, r.getY() + 6, PW - 20, 18}, 13.5f, text, juce::Justification::centredLeft, Weight::Semibold);
            g.setColour(dim); g.setFont(ui(11)); tDrawFittedText(g, s8(ideaAt(d.plan, now).says), juce::Rectangle<float>(r.getX() + 14, r.getY() + 25, PW - 20, twoLines ? 30.0f : 16.0f).toNearestInt(), juce::Justification::topLeft, twoLines ? 2 : 1, 1.0f);
            y += twoLines ? 70.0f : 56.0f;
            auto go = juce::Rectangle<float>(L, y, PW, 34);
            chip(g, go, U8("Pick an idea for these bars \xe2\x86\x92"), ChipStyle::Off, isHover(go), 9, 8.5f);
            hit(go, [this] { ed.selectedSection = sectionAt(proc.doc().plan, ed.selFrom); ed.showTab(1); }, "Ideas opens on these bars: hear an idea, then apply it to them");
            y += 50;
        }
        sectionTitle(g, "The music in these bars", {L, y, PW, 16}); y += 24;
        const float bw = PW / 2 - 4;
        auto cell = [&] (int row, int col) { return juce::Rectangle<float>(L + col * (bw + 8), y + row * 40, bw, 32); };
        auto r1 = cell(0, 0), r2 = cell(0, 1), t1 = cell(1, 0), t2 = cell(1, 1), t3 = cell(2, 0), t4 = cell(2, 1);
        chip(g, r1, U8("Reharmonize\xe2\x80\xa6"), ChipStyle::Off, isHover(r1), 9, 8.0f); hit(r1, [this] { ed.showOverlay(makeReharmCard(ed, ed.selFrom, ed.selTo)); }, "Richer, darker, brighter or more modal chords under your tune: Batuta suggests a few, you pick one");
        chip(g, r2, U8("Variations\xe2\x80\xa6"), ChipStyle::Off, isHover(r2), 9, 8.0f); hit(r2, [this] { ed.showOverlay(makeVariationsCard(ed, ed.selFrom, ed.selTo)); }, "Your tune heroic, tender, in minor, as a waltz... to reuse it like a film theme");
        chip(g, t1, U8("Transpose\xe2\x80\xa6"), ChipStyle::Off, isHover(t1), 9, 8.0f); hit(t1, [this, t1] { transposeMenu(t1); }, "Move every note in these bars up or down");
        chip(g, t2, U8("Key from here\xe2\x80\xa6"), ChipStyle::Off, isHover(t2), 9, 8.0f); hit(t2, [this] { ed.showKeyCard(ed.selFrom, ed.selTo); }, "A key change: set or transpose the key of these bars");
        chip(g, t3, U8("Correct chord\xe2\x80\xa6"), ChipStyle::Off, isHover(t3), 9, 8.0f); hit(t3, [this, t3] { chordMenu(t3); }, "Batuta read a chord wrong? Tell it the right one");
        chip(g, t4, "In Sonotation", ChipStyle::Off, isHover(t4), 9, 8.0f); hit(t4, [this] { reworkInSonotation(); }, "Rework the harmony of these bars in Sonotation: reharmonise, passing chords, colours");
        {   // 1.41: add and delete bars
            auto t5 = cell(3, 0), t6 = cell(3, 1);
            chip(g, t5, U8("Add bars\xe2\x80\xa6"), ChipStyle::Off, isHover(t5), 9, 8.0f);
            hit(t5, [this, t5] { barsMenu(t5.translated(0, 120), ed.selFrom); }, "Empty bars before or after these, in the same section");
            chip(g, t6, b - a == 1 ? juce::String("Delete this bar") : juce::String("Delete these bars"), ChipStyle::Off, isHover(t6), 9, 8.0f);
            hit(t6, [this] { const int a2 = ed.selFrom, n = ed.selTo - ed.selFrom; ed.clearSelection(); ed.takeBarsOut(a2, n); }, "Take them out of the song: what follows moves earlier (Cmd+Z brings them back)");
        }
        {   // 1.73: your voices on instruments; your saved orchestrations
            auto t7 = cell(4, 0), t8 = cell(4, 1);
            chip(g, t7, U8("Orchestrate\xe2\x80\xa6"), ChipStyle::Off, isHover(t7), 9, 8.0f);   // 1.75 (it does what Keep my voices did, and more)
            hit(t7, [this] { ed.showOverlay(makeMagicPianoCard(ed, ed.selFrom, ed.selTo)); }, "Your piano part split into voices you choose note by note: each voice on its instruments, as you played it or in a rhythm");
            chip(g, t8, U8("My palette\xe2\x80\xa6"), ChipStyle::Off, isHover(t8), 9, 8.0f);
            hit(t8, [this] { ed.showOverlay(makePaletteCard(ed, ed.selFrom, ed.selTo)); }, "Save how these bars sound, or use an orchestration you saved (in every song)");
        }
        auto hear = juce::Rectangle<float>(L, P.getBottom() - 44, PW, 40);
        chip(g, hear, proc.previewing() ? juce::String("Stop") : U8("\xe2\x96\xb6 Hear these bars"), ChipStyle::Off, isHover(hear), 12, 8.5f);
        hit(hear, [this] { if (proc.previewing()) proc.stopPreview(); else ed.playFrom(proc.doc().song.barStart(ed.selFrom)); }, "Play these bars as they are now (the DAW stopped)");
    }

    // 1.41: bars: add empty ones before or after, delete them, a time signature
    void barsMenu(juce::Rectangle<float> where, int bar) {
        const bool inSel = ed.hasSelection() && bar >= ed.selFrom && bar < ed.selTo;
        const int a = inSel ? ed.selFrom : bar, b = inSel ? ed.selTo : bar + 1;
        juce::PopupMenu m;
        m.addSectionHeader(b - a == 1 ? "Bar " + juce::String(a + 1) : "Bars " + juce::String(a + 1) + U8("\xe2\x80\x93") + juce::String(b));
        m.addItem(1, "Add an empty bar before it");
        m.addItem(2, "Add an empty bar after it");
        m.addItem(3, U8("Add empty bars\xe2\x80\xa6 (how many, after it)"));
        m.addSeparator();
        m.addItem(4, b - a == 1 ? juce::String("Delete this bar (what follows moves earlier)") : "Delete these " + juce::String(b - a) + " bars (what follows moves earlier)", proc.doc().song.bars > b - a);
        m.addSeparator();
        m.addItem(5, U8("Time signature from this bar\xe2\x80\xa6"));
        ed.showMenu(m, where, [this, a, b, where] (int r) {
            if (r == 1) ed.addBarsHere(a, 1);
            else if (r == 2) ed.addBarsHere(b, 1);
            else if (r == 3) ed.askText("How many empty bars after bar " + juce::String(b) + "?", "1", [this, b] (const juce::String& t) { const int n = t.trim().getIntValue(); if (n >= 1) ed.addBarsHere(b, n); else ed.toast("Type a number of bars, like 2.", 4); });
            else if (r == 4) { ed.clearSelection(); ed.takeBarsOut(a, b - a); }
            else if (r == 5) ed.meterMenu(where, a);
            repaint();
        });
    }
    // ---------------------------------------------------------------- mouse
    enum class DragKind { None, Move, Resize, Band, Velocity, Bars, Draw, ChordEdge, VelSlider };
    // 1.72.8 (your message of 21:08): the Velocity slider of the notes you selected follows a drag (before: only a click)
    juce::Rectangle<float> velSliderR; int velPreview = -1;
    int velAt(float x) const { return juce::jlimit(1, 127, (int) std::lround((x - (velSliderR.getX())) / std::max(1.0f, velSliderR.getWidth()) * 127)); }
    // 1.72: the line between two chords on the CHORD row: drag it and one chord lasts longer, the other shorter (all the
    // way: one takes the other's place). Returns the chord on the line's left, or -1
    int chordEdgeAt(juce::Point<float> p) const {
        if (p.y < ChordY || p.y > ChordY + 28 || p.x < X0 || p.x > X0 + XW) return -1;
        const auto& s = proc.doc().song;
        int best = -1; float bd = 6;
        for (size_t i = 0; i < s.chords.size(); ++i) {
            const auto& a = s.chords[i];
            if (!a.chord.valid()) continue;
            if (i + 1 < s.chords.size()) {   // 1.72.1: also the end of a chord with none after it (the last, or before a gap)
                const auto& b = s.chords[i + 1];
                if (b.chord.valid() && std::abs(a.end - b.start) < 1e-3 && a.name == b.name && a.roman == b.roman && a.edited == b.edited) continue;   // one box: no line between them
            }
            if (!tm.visible(a.end - 0.01, a.end + 0.01)) continue;
            const float d = std::abs(tm.xOf(a.end) - p.x);
            if (d < bd) { bd = d; best = (int) i; }
        }
        return best;
    }
    double chordDragFrom = -1, chordDragAt = -1, chordDragMin = 0, chordDragMax = 0;   // 1.72: the line's start, where it is now, how far it can go
    bool chordDragOne = false;   // 1.72.1: the end of a chord with none after it
    void mouseMove(const juce::MouseEvent& e) override {
        View::mouseMove(e);
        setMouseCursor(chordEdgeAt(e.position) >= 0 || sectionEdgeAt(e.position) >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
    }
    int rowDragPart = -1; bool rowDragged = false;   // 1.82: drag an instrument's name to your DAW: its MIDI
    // 1.82.5: a section's edge on the strip with its name: drag it (whole bars; the next section gives or takes them, your music stays)
    int secEdge = -1, secEdgeBar = -1; float edgeMouseX = -1;
    void edgeGrow() {   // 1.83.6: the last section's end held at (or past) the view's right edge: the view shows more bars, the end follows
        const auto& pl = proc.doc().plan; const auto& s = proc.doc().song;
        if (secEdge < 0 || secEdge + 1 != (int) pl.sections.size() || edgeMouseX < X0 + XW - 14) return;
        const double bl = s.barLen(std::max(0, s.bars - 1));
        tm.len += bl * 0.5;   // half a bar wider each tick (~12 bars a second)
        const double beat = std::max(0.0, tm.beatAt(std::min(edgeMouseX, X0 + XW)));
        const int b = beat > s.length() ? s.bars + (int) std::lround((beat - s.length()) / std::max(1e-6, bl)) : s.barAt(beat + 1e-6) + 1;
        secEdgeBar = std::max(secEdgeBar, std::min(9999, b));
        repaint();
    }
    int sectionEdgeAt(juce::Point<float> p) const {
        if (p.y < RulerY - 24 || p.y >= RulerY - 2 || p.x < X0 || p.x > X0 + XW + 10) return -1;   // 1.83.6: the song's end can sit right on the view's edge: grab it there too
        const auto& pl = proc.doc().plan; const auto& s = proc.doc().song;
        for (int i = 0; i < (int) pl.sections.size(); ++i) { const float x = tm.xOf(s.barStart(pl.sections[(size_t) i].endBar)); if (std::abs(x - p.x) < 6) return i; }
        return -1;
    }
    void mouseDown(const juce::MouseEvent& e) override {
        mouse = e.position;
        curveDraw = -1;
        if (!e.mods.isPopupMenu()) if (const int cl = curveLaneAt(e.position); cl >= 0 && e.position.x >= X0) { curveStart(cl, e.position); return; }   // 1.83: draw a group's curve
        rowDragPart = -1; rowDragged = false; secEdge = -1; secEdgeBar = -1; edgeMouseX = -1;
        if (!e.mods.isPopupMenu()) if (const int se = sectionEdgeAt(e.position); se >= 0) { secEdge = se; secEdgeBar = proc.doc().plan.sections[(size_t) se].endBar; return; }
        if (orchView && e.position.x < X0 && !e.mods.isPopupMenu()) for (auto& r : rowsDrawn) if (r.kind == 1 && !isExtra(r.p) && e.position.y >= r.y && e.position.y < r.y + r.h) rowDragPart = r.p;
        if (orchView && e.mods.isPopupMenu() && scoreArea().contains(e.position)) {   // 1.82: right-click a row
            for (auto& r : rowsDrawn) if (r.kind == 1 && e.position.y >= r.y && e.position.y < r.y + r.h) { rowMenu(r.p, e.position); return; }
        }
        dragKind = DragKind::None; dragging = false; band = false; drawingNote = false; dragCopy = false;
        if (!lowered && !e.mods.isPopupMenu()) if (const int ci = chordEdgeAt(e.position); ci >= 0) {   // 1.72: a chord's length
            const auto& sg = proc.doc().song; const auto& cs = sg.chords;
            dragKind = DragKind::ChordEdge; chordDragFrom = chordDragAt = cs[(size_t) ci].end;
            chordDragMin = cs[(size_t) ci].start;
            chordDragOne = !(ci + 1 < (int) cs.size() && cs[(size_t) ci + 1].chord.valid() && std::abs(cs[(size_t) ci + 1].start - cs[(size_t) ci].end) < 1e-3);
            if (!chordDragOne) chordDragMax = cs[(size_t) ci + 1].end;
            else {   // 1.72.1: no chord after it: up to the next chord, or past the song's end (bars are added)
                chordDragMax = sg.length() + 8 * sg.barLen(std::max(0, sg.bars - 1));
                for (size_t k = (size_t) ci + 1; k < cs.size(); ++k) if (cs[k].chord.valid()) { chordDragMax = cs[k].start; break; }
                chordDragMin = cs[(size_t) ci].start + 0.5;
            }
            return;
        }
        if (!selectedNotes.empty() && !velSliderR.isEmpty() && velSliderR.expanded(8, 12).contains(e.position)) {   // 1.72.8
            dragKind = DragKind::VelSlider; velPreview = velAt(e.position.x); repaint(); return;
        }
        if (clickHits(e)) return;
        if (orchView && scoreArea().contains(e.position)) return;   // 1.82: the rows answer through their own buttons
        if (lowered || e.position.y < PaperY) return;   // 1.9: above the paper is the hall
        if (e.position.x >= 966) return;
        const auto& s = proc.doc().song;
        // 1.82: right-click a section on the ruler: its menu (rename, length, split, join, build, transition...)
        if (e.mods.isPopupMenu() && e.position.y >= RulerY - 24 && e.position.y < RulerY - 2 && e.position.x >= X0 && e.position.x < X0 + XW) {
            const int clickBar = s.barAt(std::max(0.0, tm.beatAt(e.position.x)));
            const int si = sectionAt(proc.doc().plan, clickBar);
            if (si >= 0) { ed.moveTo(s.barStart(clickBar)); ed.sectionMenuAt(si, this, {e.position.x, e.position.y, 1, 1}); return; }   // 1.82.5: the cursor there (Split at this bar)
        }
        // the ruler: pick bars, or move the cursor
        if (e.position.y >= RulerY - 2 && e.position.y < RulerY + 20 && e.position.x >= X0 && e.position.x < X0 + XW && e.mods.isPopupMenu()) {   // 1.2: a time signature from this bar
            const int bar = s.barAt(std::max(0.0, tm.beatAt(e.position.x)));
            barsMenu({e.position.x, e.position.y + 120, 1, 1}, bar);   // 1.41: add and delete bars here, or a time signature
            return;
        }
        if (e.position.y >= RulerY - 2 && e.position.y < RulerY + 20 && e.position.x >= X0 && e.position.x < X0 + XW) {
            dragKind = DragKind::Bars; barAnchor = s.barAt(std::max(0.0, tm.beatAt(e.position.x)));
            return;
        }
        auto R = roll();
        if (R.contains(e.position) && e.mods.isPopupMenu()) {
            NoteRef ref; bool edge = false;
            if (hitNote(e.position, ref, edge) && !selectedNotes.count(ref)) { selectedNotes.clear(); selectedNotes.insert(ref); }
            editMenu(e.position, tm.beatAt(e.position.x));
            return;
        }
        if (R.contains(e.position)) {
            NoteRef ref; bool edge = false;
            const bool onNote = hitNote(e.position, ref, edge);
            if (tool == Tool::Erase) { if (onNote) eraseNote(ref); return; }
            if (tool == Tool::Pencil && !onNote) { startDraw(e.position); return; }
            if (onNote) {
                if (e.mods.isShiftDown()) { if (selectedNotes.count(ref)) selectedNotes.erase(ref); else selectedNotes.insert(ref); }
                else if (!selectedNotes.count(ref)) { selectedNotes.clear(); selectedNotes.insert(ref); }
                if (auto* n = find(ref)) grabbed = *n;
                dragKind = edge ? DragKind::Resize : DragKind::Move;
                dragFrom = e.position; dragDBeat = 0; dragDPitch = 0; dragDLen = 0; dragDVel = 0;
                heardPitch = -1000; heardLine = ref.line; hear(grabbed.pitch, grabbed.vel, ref.line, grabbed.start);
                heardPitch = grabbed.pitch; heardStart = grabbed.start;
            } else {
                if (!e.mods.isShiftDown()) selectedNotes.clear();
                dragKind = DragKind::Band; bandFrom = bandTo = e.position;
            }
            repaint();
            return;
        }
        if (velLane && velArea().contains(e.position)) {
            NoteRef ref;
            if (hitVelocity(e.position, ref)) {
                if (!selectedNotes.count(ref)) { selectedNotes.clear(); selectedNotes.insert(ref); }
                if (auto* n = find(ref)) grabbed = *n;
                dragKind = DragKind::Velocity; dragFrom = e.position; dragDVel = 0;
            }
        }
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (pendSlider >= 0) { pendV = juce::jlimit(0.0f, 1.0f, (e.position.x - pendTrack.getX()) / std::max(1.0f, pendTrack.getWidth())); repaint(); return; }   // 1.83.6: the curve panel's slider follows the mouse
        if (curveDraw >= 0) { mouse = e.position; curveDrawAt(e.position); return; }
        if (secEdge >= 0) {   // 1.82.5: the section's end follows the mouse, bar by bar
            const auto& s = proc.doc().song; const auto& pl = proc.doc().plan;
            if (secEdge >= (int) pl.sections.size()) { secEdge = -1; return; }
            const double beat = std::max(0.0, tm.beatAt(e.position.x));
            int b = s.barAt(beat + 1e-6); if (b < s.bars && beat - s.barStart(b) > s.barLen(b) * 0.5) ++b;
            if (beat > s.length()) b = s.bars + (int) std::lround((beat - s.length()) / std::max(1e-6, s.barLen(std::max(0, s.bars - 1))));
            const auto& sec = pl.sections[(size_t) secEdge];
            const int hi = secEdge + 1 < (int) pl.sections.size() ? pl.sections[(size_t) secEdge + 1].endBar - 1 : 9999;
            secEdgeBar = juce::jlimit(sec.startBar + 1, hi, b);
            edgeMouseX = e.position.x;   // 1.83.6: held past the right edge, the view grows (tick)
            repaint(); return;
        }
        if (rowDragPart >= 0) {
            if (!rowDragged && e.getDistanceFromDragStart() > 6) {
                rowDragged = true;
                const auto& d = proc.doc();
                const int o = outputOfPart(d, rowDragPart);
                if (o >= 0) {
                    std::array<bool, batuta::kDupBase> pick {}; pick[(size_t) o] = true;
                    auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(juce::File::createLegalFileName(s8(d.song.title) + " - " + part(rowDragPart).name) + ".mid");
                    if (proc.exportMidiPick(f, pick) == juce::File()) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; }   // 1.84.1
                    if (!audit::on) juce::DragAndDropContainer::performExternalDragDropOfFiles(juce::StringArray(f.getFullPathName()), false, this);
                }
            }
            return;
        }
        mouse = e.position;
        const auto& s = proc.doc().song;
        switch (dragKind) {
            case DragKind::VelSlider: velPreview = velAt(e.position.x); repaint(); return;
            case DragKind::Bars: {
                const int b = s.barAt(std::max(0.0, tm.beatAt(e.position.x)));
                ed.select(std::min(barAnchor, b), std::max(barAnchor, b) + 1);
                selectedNotes.clear();
                break;
            }
            case DragKind::Move: {
                dragging = true;
                const double db = (e.position.x - dragFrom.x) / tm.w * tm.len;
                dragDBeat = snapBeat(grabbed.start + db) - grabbed.start;
                if (e.mods.isCtrlDown()) dragDBeat = db;   // Ctrl: off the grid
                dragCopy = e.mods.isAltDown();             // Option: a copy (like Logic)
                dragDPitch = (int) std::round((dragFrom.y - e.position.y) / rowH());
                if (grabbed.pitch + dragDPitch != heardPitch || std::abs(grabbed.start + dragDBeat - heardStart) > 1e-6) {   // 1.53: each new pitch or place, heard
                    const int was = heardPitch; heardPitch = grabbed.pitch; hearKeepShift(grabbed.pitch + dragDPitch, grabbed.vel);
                    juce::ignoreUnused(was); heardPitch = grabbed.pitch + dragDPitch; heardStart = grabbed.start + dragDBeat;
                }
                break;
            }
            case DragKind::Resize: {
                dragging = true;
                const double end = snapBeat(grabbed.start + grabbed.len + (e.position.x - dragFrom.x) / tm.w * tm.len);
                dragDLen = std::max(1.0 / 32, end - grabbed.start) - grabbed.len;
                break;
            }
            case DragKind::Velocity: dragging = true; dragDVel = (int) std::round((dragFrom.y - e.position.y) / 100.0f * 127); break;
            case DragKind::ChordEdge: {   // 1.72: to the half beat (Ctrl: the 16th)
                dragging = true;
                const double b = tm.beatAt(e.position.x), q = e.mods.isCtrlDown() ? 0.25 : 0.5;
                chordDragAt = std::clamp(std::round(b / q) * q, chordDragMin, chordDragMax);
                break;
            }
            case DragKind::Band: band = true; bandTo = e.position; break;
            case DragKind::Draw: {
                const double end = snapBeat(tm.beatAt(e.position.x));
                newNote.len = std::max(snap > 0 ? snap : 0.125, end - newNote.start);
                break;
            }
            default: break;
        }
        repaint();
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if (pendSlider >= 0) { auto f = pendSet; const float v = pendV; pendSlider = -1; pendSet = nullptr; if (f) f(v); repaint(); return; }   // 1.83.6: the curve panel's slider: let go, the song follows
        if (curveDraw >= 0) { curveCommit(); return; }
        if (secEdge >= 0) {
            const int i = secEdge, b = secEdgeBar; secEdge = -1; secEdgeBar = -1; edgeMouseX = -1;
            const size_t n0 = proc.doc().plan.sections.size();
            if (b >= 0 && i < (int) proc.doc().plan.sections.size() && b != proc.doc().plan.sections[(size_t) i].endBar)
                proc.edit("Move a section edge", [i, b] (Doc& d) {
                    auto& v = d.plan.sections; if (i >= (int) v.size()) return;
                    if (i + 1 < (int) v.size()) { const int e2 = juce::jlimit(v[(size_t) i].startBar + 1, v[(size_t) i + 1].endBar - 1, b); v[(size_t) i].endBar = e2; v[(size_t) i + 1].startBar = e2; }
                    else { const int old = v[(size_t) i].endBar; const int e2 = std::max(v[(size_t) i].startBar + 1, b); if (e2 > d.song.bars) { d.song.bars = e2; analyse(d.song); d.expr.fit(d.song.length()); } v[(size_t) i].endBar = e2; coverRest(d, i, old); }
                });
                { const auto& dd = proc.doc(); if (dd.plan.sections.size() > n0) ed.toast(U8("There's music after bar ") + juce::String(b) + U8(", so those bars are now section ") + s8(dd.plan.sections.back().name) + U8(". Cmd+Z to undo."), 6);
                  else if (i + 1 == (int) dd.plan.sections.size() && b == dd.song.bars && b < 9999) ed.toast(U8("The song now ends after bar ") + juce::String(b) + ".", 4); }   // 1.83.10
            repaint(); return;
        }
        const auto& s = proc.doc().song;
        switch (dragKind) {
            case DragKind::VelSlider: { const int v = velPreview; velPreview = -1; dragKind = DragKind::None; if (v >= 1) { setVelocity(v); ed.toast("Velocity " + juce::String(v) + " on " + juce::String((int) selectedNotes.size()) + (selectedNotes.size() == 1 ? " note." : " notes.") + " Cmd+Z to undo.", 3); } repaint(); return; }
            case DragKind::Bars:
                if (e.getDistanceFromDragStart() < 4) {   // a click: the cursor
                    ed.clearSelection();
                    const double beat = s.barStart(s.barAt(std::max(0.0, tm.beatAt(e.position.x)) + 1e-6));   // 1.25: the bar you clicked, from its start
                    if (e.getNumberOfClicks() > 1) ed.playFrom(beat); else ed.moveTo(beat);   // double-click: play from here
                }
                break;
            case DragKind::Move: case DragKind::Resize: case DragKind::Velocity:
                if (dragging && (dragDBeat != 0 || dragDPitch != 0 || dragDLen != 0 || dragDVel != 0)) commitDrag();
                break;
            case DragKind::Band: {
                if (e.getDistanceFromDragStart() < 4) {   // a click on an empty spot: the cursor goes there (double-click plays)
                    const double beat = std::max(0.0, tm.beatAt(e.position.x));
                    if (proc.previewing() || e.getNumberOfClicks() > 1) ed.playFrom(beat); else proc.cursorBeat = beat;
                    if (proc.hostPlaying()) ed.toast(U8("The DAW is playing: Batuta can't move the DAW's playhead. Stop your DAW, or click in your DAW's ruler."), 4);
                    break;
                }
                auto br = juce::Rectangle<float>(bandFrom, bandTo);
                for (int li = 0; li < (int) s.lines.size(); ++li) {
                    if (!s.lines[(size_t) li].on) continue;   // 1.2: only the lines you see (switched on)
                    for (auto& n : s.lines[(size_t) li].notes) if (noteRect(n).intersects(br)) selectedNotes.insert({li, n.id});
                }
                break;
            }
            case DragKind::Draw: commitDraw(); break;
            case DragKind::ChordEdge:
                if (dragging && std::abs(chordDragAt - chordDragFrom) > 1e-6 && chordDragOne) {   // 1.72.1: a chord with none after it
                    const double from = chordDragFrom, to = chordDragAt;
                    juce::String nm; for (auto& c : s.chords) if (std::abs(c.end - from) < 1e-3 && c.chord.valid()) nm = s8(c.name);
                    const bool past = to > s.length() + 1e-6;
                    proc.edit("Chord length", [from, to] (Doc& d) {
                        for (size_t i = 0; i < d.song.chords.size(); ++i) if (std::abs(d.song.chords[i].end - from) < 1e-3 && d.song.chords[i].chord.valid()) { setChordEnd(d, i, to); break; }
                    });
                    ed.toast(nm + (to > from ? U8(" longer, your notes held with it") : U8(" shorter, your notes cut with it")) + (past ? U8(" (bars added at the end)") : U8("")) + U8(". Cmd+Z to undo."), 5);
                } else
                if (dragging && std::abs(chordDragAt - chordDragFrom) > 1e-6) {
                    const double from = chordDragFrom, to = chordDragAt;
                    juce::String what;
                    {   const auto& cs = s.chords; size_t li = 0; for (size_t i = 0; i + 1 < cs.size(); ++i) if (std::abs(cs[i].end - from) < 1e-3) { li = i; break; }
                        if (li + 1 < cs.size()) {
                            const auto& L = cs[li]; const auto& R = cs[li + 1];
                            what = to >= R.end - 1e-6 ? s8(L.name) + " now lasts until " + s8(R.name) + U8("\xe2\x80\x99s end, in its place")
                                 : to <= L.start + 1e-6 ? s8(R.name) + U8(" now starts where ") + s8(L.name) + " did, in its place"
                                 : s8(L.name) + (to > from ? " longer, " : " shorter, ") + s8(R.name) + (to > from ? " shorter" : " longer");
                        } }
                    proc.edit("Chord lengths", [from, to] (Doc& d) {
                        for (size_t i = 0; i + 1 < d.song.chords.size(); ++i) if (std::abs(d.song.chords[i].end - from) < 1e-3) { setChordBoundary(d.song, i, to); break; }
                    });
                    ed.toast(what + U8(". Your notes and the orchestra follow. Cmd+Z to undo."), 5);
                }
                chordDragFrom = chordDragAt = -1;
                break;
            default: break;
        }
        dragging = false; band = false; drawingNote = false; dragKind = DragKind::None;
        repaint();
    }
    void mouseDoubleClick(const juce::MouseEvent& e) override {
        if (orchView) {   // 1.82: a double-click on an instrument's name (in the score or the panel): its card
            for (auto& r : rowsDrawn) if (r.kind == 1 && e.position.x < X0 && e.position.y >= r.y && e.position.y < r.y + r.h) { if (isExtra(r.p)) openRow(r.p); else ed.openPlayerCard(r.p); return; }
            if (orchView && scoreArea().contains(e.position)) for (auto& r : rowsDrawn) if (r.kind == 1 && e.position.y >= r.y && e.position.y < r.y + r.h) { openRow(r.p, tm.beatAt(e.position.x)); return; }   // 1.82.5: a double-click in a row opens it
            if (scorePanelArea.contains(e.position) && selectedPartPanel >= 0) { ed.openPlayerCard(selectedPartPanel); return; }
            return;
        }
        if (!roll().contains(e.position) || tool != Tool::Select) return;
        NoteRef r; bool edge;
        if (hitNote(e.position, r, edge)) return;
        startDraw(e.position); commitDraw();
    }
    juce::uint32 userViewMs = 0;   // 1.83.6: when you last moved the view yourself
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
        userViewMs = juce::Time::getMillisecondCounter();
        const auto& s = proc.doc().song;
        if (orchView && !e.mods.isCommandDown() && !e.mods.isShiftDown() && std::abs(w.deltaY) >= std::abs(w.deltaX)) {   // 1.82: the rows, and the panel's list, scroll
            if (scoreArea().contains(e.position)) { rowScrollY -= w.deltaY * 120; repaint(); return; }
            if (scorePanelArea.contains(e.position)) { scorePanelScroll = juce::jlimit(0.0f, std::max(0.0f, scorePanelTotal - scorePanelArea.getHeight()), scorePanelScroll - w.deltaY * 120); repaint(); return; }
        }
        if (e.mods.isCommandDown()) { tl::zoom(tm, s, w.deltaY > 0 ? 1 / 1.2 : 1.2, tm.beatAt(e.position.x)); repaint(); return; }
        if (orchView && e.mods.isAltDown()) { rowZoom = juce::jlimit(0.5f, 8.0f, rowZoom * (w.deltaY > 0 ? 1.15f : 1 / 1.15f)); repaint(); return; }   // 1.82.2: the rows' size
        if (e.mods.isAltDown()) { zoomPitch(w.deltaY > 0 ? 1 / 1.15f : 1.15f, roll().contains(e.position) ? pitchAt(e.position.y) : (loPitch + hiPitch) / 2); return; }
        if (std::abs(w.deltaX) > std::abs(w.deltaY) || e.mods.isShiftDown()) { tl::scroll(tm, s, -(e.mods.isShiftDown() ? w.deltaY : w.deltaX) * tm.len * 0.5); repaint(); return; }
        if (linesArea.contains(e.position) && linesFit < (int) s.lines.size()) { lineScroll = juce::jlimit(0, (int) s.lines.size() - linesFit, lineScroll + (w.deltaY > 0 ? -1 : 1)); repaint(); return; }
        if (roll().contains(e.position)) {
            const int step = w.deltaY > 0 ? 2 : -2;
            if (loPitch + step >= 0 && hiPitch + step <= 127) { loPitch += step; hiPitch += step; repaint(); }
        }
    }
    void mouseMagnify(const juce::MouseEvent& e, float scale) override { tl::zoom(tm, proc.doc().song, 1.0 / scale, tm.beatAt(e.position.x)); repaint(); }
    // taller or shorter notes: how many notes the roll shows (12 to 96)
    void zoomPitch(float factor, int anchor) {
        const int rows = juce::jlimit(12, 96, (int) std::lround((hiPitch - loPitch) * factor));
        const float a = (float) (anchor - loPitch) / (float) std::max(1, hiPitch - loPitch);
        int lo = anchor - (int) std::lround(a * rows);
        lo = juce::jlimit(0, 127 - rows, lo);
        loPitch = lo; hiPitch = lo + rows;
        repaint();
    }
    bool key(const juce::KeyPress& k) override {
        const auto c = k.getKeyCode();
        const auto mods = k.getModifiers();
        if (c == juce::KeyPress::tabKey && !mods.isAnyModifierKeyDown()) { orchView = !orchView; voiceMode = false; repaint(); return true; }   // 1.82: Sketch / Orchestration
        if (orchView && (c == 'F' || c == 'f') && !mods.isAnyModifierKeyDown()) {   // 1.82: fold or unfold every family
            if (foldedFam.empty()) for (int f = 0; f < 6; ++f) foldedFam.insert(f); else foldedFam.clear();
            repaint(); return true;
        }
        if (mods.isCommandDown()) {
            if (c == 'A') { selectAll(); return true; }
            if (c == 'C') { copySel(); return true; }
            if (c == 'X') { copySel(); deleteSel(); return true; }
            if (c == 'V') { paste(proc.playheadBeat()); return true; }
            if (c == 'D') { duplicateSel(); return true; }
            return false;
        }
        if (k == juce::KeyPress::returnKey) {   // 1.9.1: Enter, like Logic: back to bar 1
            proc.cursorBeat = 0;
            if (proc.previewing()) ed.playFrom(0);
            if (tm.start > 0) tl::scroll(tm, proc.doc().song, -tm.start);
            repaint(); return true;
        }
        if (c == 'V') { tool = Tool::Select; repaint(); return true; }
        if (c == 'P') { tool = Tool::Pencil; repaint(); return true; }
        if (c == 'E') { tool = Tool::Erase; repaint(); return true; }
        if (selectedNotes.empty()) return false;
        if (!orchView && c >= '1' && c <= '8' && !k.getModifiers().isAnyModifierKeyDown()) {   // 1.76 Orchestrate: keys 1-8 move the notes to that voice (1.83.4: on any tab of Sketch)
            moveToVoice(std::min((int) (c - '1'), proc.doc().plan.orchVoices));
            return true;
        }
        if (c == 'Q') { quantizeSel(); return true; }
        if (c == juce::KeyPress::deleteKey || c == juce::KeyPress::backspaceKey) { deleteSel(); return true; }
        if (c == juce::KeyPress::upKey) { transposeSel(k.getModifiers().isShiftDown() ? 12 : 1); return true; }
        if (c == juce::KeyPress::downKey) { transposeSel(k.getModifiers().isShiftDown() ? -12 : -1); return true; }
        if (c == juce::KeyPress::leftKey || c == juce::KeyPress::rightKey) { nudgeSel(c == juce::KeyPress::rightKey ? 1 : -1); return true; }
        if (c == juce::KeyPress::escapeKey) { selectedNotes.clear(); repaint(); return true; }
        return false;
    }
    void selectionChanged() override { pick = -1; repaint(); }

private:
    TimeMap tm;
    Tool tool = Tool::Select;
    ZoomPill hZoom {false}, vZoom {true};   // 1.3: Sonotation's zoom
    double snap = 0.25;                    // what drawing and moving snap to (0: off) = the grid when snapping is on
    double qGrid = -1; float qStrength = 1.0f;   // 1.2 Quantize: the grid (1.74: -1 Auto, Find the rhythm), and how far notes move toward it
    bool velLane = true, fitted = false;
    int loPitch = 36, hiPitch = 86;
    std::set<NoteRef> selectedNotes;
    double pickedChordAt = -1;   // 1.63: the chord you clicked (a bar can have several)
    DragKind dragKind = DragKind::None;
    bool dragging = false, band = false, drawingNote = false;
    juce::Point<float> dragFrom, bandFrom, bandTo;
    double dragDBeat = 0, dragDLen = 0; int dragDPitch = 0, dragDVel = 0;
    SNote grabbed, newNote; int newLine = 0;
    int drawLine = -1;                     // the line the pencil writes into (-1: the lead)
    int lineScroll = 0, linesFit = 99; bool pendingShowLine = false; juce::Rectangle<float> linesArea;   // 1.4.3: the lines list scrolls
    bool dragCopy = false;
    std::vector<std::pair<int, SNote>> clip; // copied notes: line, note (start from the first one)
    int barAnchor = 0, pick = -1;

    void fitPitches() {
        int lo = 127, hi = 0;
        for (auto& l : proc.doc().song.lines) for (auto& n : l.notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        if (lo > hi) { lo = 48; hi = 84; }
        const int span = std::max(36, hi - lo + 8);
        loPitch = std::max(12, (lo + hi) / 2 - span / 2); hiPitch = loPitch + span;
        fitted = true;
    }
    // 1.2: playing one line (or one instrument): the range of the instruments that answer, lo..hi (-1: everything)
    std::pair<int, int> answerRange(juce::String& who) const {
        const auto& d = proc.doc();
        std::vector<int> parts;
        if (d.plan.liveTarget == 3) parts.push_back(d.plan.liveInstrument);
        else if (d.plan.liveTarget == 1 && d.song.recInto >= 0 && d.song.recInto < (int) d.song.lines.size()) {
            const int role = (int) d.song.lines[(size_t) d.song.recInto].role;
            if (d.plan.sections.empty()) parts = partsOfLine(d.song, livePlan(d.plan, d.song), 0, role);
            else parts = partsOfLine(d.song, d.plan, std::max(0, sectionAt(d.plan, d.song.barAt(std::max(0.0, proc.playheadBeat())))), role);
        }
        if (parts.empty()) return {-1, -1};
        int lo = 127, hi = 0;
        for (int p : parts) { lo = std::min(lo, part(p).low); hi = std::max(hi, part(p).high); who << (who.isEmpty() ? "" : ", ") << part(p).name; }
        return {lo, hi};
    }
    void paintKeys(juce::Graphics& g, juce::Rectangle<float> R) {
        auto K = juce::Rectangle<float>(R.getX() - 48, R.getY(), 44, R.getHeight());
        {   // 1.2: outside the range of the instruments that answer: dimmed, with their names
            juce::String who; const auto [lo, hi] = answerRange(who);
            if (lo >= 0) {
                const float yTop = juce::jlimit(R.getY(), R.getBottom(), yOfPitch(std::min(hi, hiPitch - 1))), yBot = juce::jlimit(R.getY(), R.getBottom(), yOfPitch(std::max(lo, loPitch)) + rowH());
                g.setColour(audio.withAlpha(0.8f)); g.fillRoundedRectangle(K.getRight() + 1, yTop, 3, std::max(4.0f, yBot - yTop), 1.5);
                g.setColour(juce::Colour(0xff1F6F8C)); g.setFont(mono(8.5f));
                tDrawText(g, who + U8(" \xc2\xb7 ") + noteNameLogic(lo) + U8("\xe2\x80\x93") + noteNameLogic(hi), juce::Rectangle<float>(R.getX() + 8, std::max(R.getY() + 2, yTop + 2), R.getWidth() - 16, 12), juce::Justification::centredRight, true);
            }
        }
        g.setColour(juce::Colour(0xffE9DBCE).withAlpha(0.85f)); g.fillRoundedRectangle(K, 4);
        uint64_t lo = proc.heldLo.load(), hiBits = proc.heldHi.load();
        for (int p = loPitch; p < hiPitch; ++p) {
            const float y = yOfPitch(p);
            const bool black = ((1 << (p % 12)) & 0b010101001010) != 0;
            const bool held = p < 64 ? (lo >> p) & 1 : (hiBits >> (p - 64)) & 1;
            if (held) { g.setColour(midi); g.fillRect(K.getX(), y, K.getWidth(), rowH()); }
            else if (black) { g.setColour(juce::Colour(0xff2C1E12)); g.fillRect(K.getX(), y, 28.0f, rowH()); }
            if (p % 12 == 0 || p % 12 == 5) { g.setColour(juce::Colour(0xff8B7765)); g.fillRect(K.getX(), y + rowH() - 0.5f, K.getWidth(), 0.8f); }
            if (p % 12 == 0 && rowH() > 5) { g.setColour(juce::Colour(0xff3F2B19)); g.setFont(mono(7.5f)); tDrawText(g, noteNameLogic(p), juce::Rectangle<float>(K.getRight() - 22, y - 2, 20, rowH() + 4), juce::Justification::centredRight); }
        }
        {   // 1.17: where your keyboard splits (the note you chose): a line across the keys and the roll, named
            const auto& pl = proc.doc().plan;
            const int sp = pl.splitLive;
            if (pl.liveTarget == 2 && sp > loPitch && sp < hiPitch) {
                const float ys = yOfPitch(sp) + rowH();
                g.setColour(juce::Colour(0xffE0573E).withAlpha(0.85f)); g.fillRect(K.getX(), ys - 1.0f, K.getWidth(), 2.0f);
                const float dash[] = {5.0f, 4.0f};
                g.setColour(juce::Colour(0xffE0573E).withAlpha(0.35f)); g.drawDashedLine(juce::Line<float>(R.getX(), ys, R.getRight(), ys), dash, 2, 1.0f);
                g.setColour(juce::Colour(0xffB8432F)); g.setFont(mono(8.5f));
                tDrawText(g, U8("split \xc2\xb7 ") + noteNameLogic(sp), juce::Rectangle<float>(R.getX() + 6, ys - 13, 120, 12), juce::Justification::centredLeft);
            }
        }
    }
    juce::Rectangle<float> noteRect(const SNote& n) const {
        return {tm.xOf(n.start) + 0.5f, yOfPitch(n.pitch) + 1, std::max(3.0f, (float) (n.len / tm.len) * tm.w - 1.5f), std::max(2.0f, rowH() - 2)};
    }
    void applyDrag(SNote& n) const {
        if (dragKind == DragKind::Move) { n.start = std::max(0.0, n.start + dragDBeat); n.pitch = juce::jlimit(0, 127, n.pitch + dragDPitch); }
        if (dragKind == DragKind::Resize) n.len = std::max(1.0 / 32, n.len + dragDLen);
        if (dragKind == DragKind::Velocity) n.vel = juce::jlimit(1, 127, n.vel + dragDVel);
    }
    bool hitNote(juce::Point<float> p, NoteRef& out, bool& edge) const {
        const auto& s = proc.doc().song;
        for (int li = (int) s.lines.size() - 1; li >= 0; --li) {
            if (!s.lines[(size_t) li].on) continue;
            for (auto& n : s.lines[(size_t) li].notes) {
                auto r = noteRect(n).expanded(0, 1);
                if (r.contains(p)) { out = {li, n.id}; edge = p.x > r.getRight() - std::min(8.0f, r.getWidth() * 0.3f); return true; }
            }
        }
        return false;
    }
    bool hitVelocity(juce::Point<float> p, NoteRef& out) const {
        const auto& s = proc.doc().song;
        float best = 8; bool found = false;
        for (int li = 0; li < (int) s.lines.size(); ++li) {
            if (!s.lines[(size_t) li].on) continue;
            for (auto& n : s.lines[(size_t) li].notes) { const float dx = std::abs(tm.xOf(n.start) + 3 - p.x); if (dx < best) { best = dx; out = {li, n.id}; found = true; } }
        }
        return found;
    }
    const SNote* find(const NoteRef& r) const {
        const auto& s = proc.doc().song;
        if (r.line < 0 || r.line >= (int) s.lines.size()) return nullptr;
        for (auto& n : s.lines[(size_t) r.line].notes) if (n.id == r.id) return &n;
        return nullptr;
    }
    // 1.53: a note you pick up, move or draw sounds on the instrument that plays its line there (the line's own instrument,
    // else whoever plays that note in the orchestra, in the octave it plays it), as in the close-up
    int heardLine = -1, heardPitch = -1000; double heardStart = -1; int heardPart = -1, heardShift = 0;
    void hearKeepShift(int pitch, int vel) {   // while you drag: the same instrument and octave as when you picked it up
        if (proc.hostPlaying() || heardPart < 0) return;
        proc.tapNote(proc.doc(), heardPart, juce::jlimit(0, 127, pitch + heardShift), std::max(70, vel));
    }
    void auditSet(const char* w, int v) override {
        const juce::String k(w);
        if (k == "lowered") lowered = v != 0;
        if (k == "ptab") { pTab = v; repaint(); }   // 1.76 the pictures: a tab of the panel
        if (k == "selvoice") {   // 1.76 the pictures: the notes of voice v selected (Orchestrate)
            selectedNotes.clear(); const auto& d = proc.doc();
            for (int li = 0; li < (int) d.song.lines.size(); ++li) if (d.song.lines[(size_t) li].player < 0) for (auto& n : d.song.lines[(size_t) li].notes) { auto it = d.plan.voiceOf.find(n.id); if (it != d.plan.voiceOf.end() && it->second == v) selectedNotes.insert({li, n.id}); }
            repaint();
        }
        if (k == "orchview") { orchView = v != 0; if (orchView) voiceMode = false; repaint(); }   // 1.82
        if (k == "openrowbeat") auditOpenBeat = v / 1000.0;
        if (k == "pagefollow") {   // the demo video: the score turns pages as it does while playing (each frame is a fresh start, so without this it slid a little every frame)
            const double b = proc.playheadBeat(), L = tm.len; double st = 0;
            while (b > st + L * 0.92) st += L * 0.82;
            tm.start = st; tl::fitView(tm, proc.doc().song); repaint(); }   // the demo video: which section to open it at
        if (k == "openrow") { openRow(v, auditOpenBeat); }   // the demo video: an instrument opened in its row
        if (k == "voicemode") { if (v) enterVoices(); else { voiceMode = false; repaint(); } }   // 1.84
        if (k == "tovoice") { moveToVoice(v); }                                                   // 1.84: the bottom bar's palette
        if (k == "pickvoice") {                                                                   // 1.84: nothing picked: a voice's chip picks its notes
            selectedNotes.clear(); const auto& d = proc.doc();
            for (int li = 0; li < (int) d.song.lines.size(); ++li) { const auto& l = d.song.lines[(size_t) li]; if (l.player >= 0) continue; for (auto& n : l.notes) { auto it = d.plan.voiceOf.find(n.id); if (it != d.plan.voiceOf.end() && it->second == v) selectedNotes.insert({li, n.id}); } }
            if (selectedNotes.empty()) ed.toast("Voice " + juce::String(v + 1) + " has no notes yet.", 3);
            repaint();
        }
        if (k == "curves") { ed.showCurves = v != 0; repaint(); }   // 1.83
        if (k == "tempo") { ed.showTempo = v != 0; repaint(); }
        if (k == "zoomby") { tl::zoom(tm, proc.doc().song, v / 100.0, tm.start + tm.len / 2); repaint(); }   // 1.86.2: the paint timing check
        if (k == "bigcurve") { bigCurve = v; repaint(); }
        if (k == "openbar") { openAtBar = v; }   // 1.83: the next "openrow" opens at this bar (a card's Close-up)
        if (k == "openrow") { orchView = true; const auto& sg = proc.doc().song; if (openAtBar >= 0 && openAtBar < sg.bars) openRow(v, sg.barStart(openAtBar) + 1e-6); else openRow(v); openAtBar = -1;
           #if JUCE_MODAL_LOOPS_PERMITTED
            if (audit::on) for (int i = 0; i < 3; ++i) { (void) createComponentSnapshot(getLocalBounds()); juce::MessageManager::getInstance()->runDispatchLoopUntil(30); }   // the checks' pictures: the row opens before the picture
           #endif
        }   // 1.83: the row gets its room, then the instrument opens in it   // 1.82 the pictures: an instrument opened in the score
        if (k == "scoretab") { scoreTab = v; repaint(); }
        if (k == "rowscroll") { rowScrollY = (float) v; repaint(); }
        if (k == "panelscroll") { scorePanelScroll = (float) v; repaint(); }
        if (k == "showmore") { showMoreRows = v != 0; repaint(); }
        if (k == "rowzoom") { rowZoom = (float) v / 100.0f; repaint(); }
        if (k == "foldall") { for (int f = 0; f < 6; ++f) foldedFam.insert(f); foldedFam.erase(v); repaint(); }
        if (k == "seltune") {   // 1.81 the pictures: the tune's notes in the first v bars selected
            selectedNotes.clear(); const auto& d = proc.doc();
            for (int li = 0; li < (int) d.song.lines.size(); ++li) if (d.song.lines[(size_t) li].role == LineRole::Melody) for (auto& n : d.song.lines[(size_t) li].notes) if (n.start < d.song.barStart(v) - 1e-6) selectedNotes.insert({li, n.id});
            repaint();
        }
        if (k == "viewbar") { const auto& s = proc.doc().song; tl::scroll(tm, s, s.barStart(v) - tm.start); repaint(); }   // 1.72.1 the pictures: the view from bar v
        if (k == "chorddrag") {   // 1.72 the pictures: the line after chord v being dragged one beat on (-1: let go)
            const auto& cs = proc.doc().song.chords;
            if (v < 0 || v >= (int) cs.size()) { dragKind = DragKind::None; chordDragAt = chordDragFrom = -1; }
            else if (v + 1 >= (int) cs.size()) { dragKind = DragKind::ChordEdge; chordDragOne = true; chordDragFrom = cs[(size_t) v].end; chordDragMin = cs[(size_t) v].start; chordDragMax = chordDragFrom + 8; chordDragAt = chordDragFrom + 4.0; }   // 1.72.1: the last one, a bar longer
            else { dragKind = DragKind::ChordEdge; chordDragFrom = cs[(size_t) v].end; chordDragMin = cs[(size_t) v].start; chordDragMax = cs[(size_t) v + 1].end; chordDragAt = std::min(chordDragMax, chordDragFrom + 1.0); }
            repaint();
        }
        if (k == "chordsKept") { chordsAnswered = chordsKey(proc.doc().song); repaint(); }   // the pictures: the chords question already answered
        if (k == "selnotes") {   // the checks' pictures: a few notes of line v selected (-1: none)
            selectedNotes.clear();
            const auto& s = proc.doc().song;
            if (v >= 0 && v < (int) s.lines.size()) { int c = 0; for (auto& n : s.lines[(size_t) v].notes) { selectedNotes.insert({v, n.id}); if (++c >= 3) break; } }
        }
        if (k == "selline") {   // 1.74 the pictures: every note of line v selected
            selectedNotes.clear(); const auto& s = proc.doc().song;
            if (v >= 0 && v < (int) s.lines.size()) for (auto& n : s.lines[(size_t) v].notes) selectedNotes.insert({v, n.id});
            repaint();
        }
        if (k == "findrhythm") { findRhythmSel(); repaint(); }
        if (k == "lines") linesOpen = v != 0;
        repaint();
    }
    juce::Rectangle<float> auditRect(const char* w) const override {   // 1.53: the tests: the first note of the first line that has one
        if (juce::String(w) != "note") return {};
        const auto& s = proc.doc().song;
        for (auto& l : s.lines) if (l.on) for (auto& n : l.notes) { const auto r = noteRect(n); if (r.getWidth() > 4 && r.getX() > 0) return r; }
        return {};
    }
    void hear(int pitch, int vel, int line = -1, double at = -1) {
        if (proc.hostPlaying()) return;
        const auto& d = proc.doc();
        int p = -1, shift = 0;
        if (line >= 0 && line < (int) d.song.lines.size() && d.song.lines[(size_t) line].player >= 0) p = d.song.lines[(size_t) line].player;
        if (p < 0 && at >= 0) {   // who plays the note that was here
            const auto& A = proc.arrangement(); const int was = heardPitch > -1000 ? heardPitch : pitch;
            int best = 1 << 20;
            for (int q = 0; q < kParts && best > 0; ++q) for (auto& n : A.parts[(size_t) q]) {
                if (!n.fromSketch || std::abs(n.start - at) > 1e-3 || ((n.pitch - was) % 12 + 12) % 12 != 0) continue;
                const int c = std::abs(n.pitch - was) + (isDrum(q) ? 1000 : 0);
                if (c < best) { best = c; p = q; shift = n.pitch - was; }
            }
        }
        if (p < 0) { p = line >= 0 && line < (int) d.song.lines.size() && d.song.lines[(size_t) line].role == LineRole::Bass ? Vc : V1; }
        heardPart = p; heardShift = shift;
        proc.tapNote(d, p, juce::jlimit(0, 127, pitch + shift), std::max(70, vel));
    }
    template <typename F> void onSelected(const juce::String& what, F f) {
        auto sel = selectedNotes;
        proc.edit(what, [sel, f] (Doc& d) {
            const Song before = d.song;   // 1.72.3: your chord notes moved: the chords they touch are named from them
            for (auto& r : sel) {
                if (r.line < 0 || r.line >= (int) d.song.lines.size()) continue;
                for (auto& n : d.song.lines[(size_t) r.line].notes) if (n.id == r.id) f(n);
            }
            for (auto& l : d.song.lines) std::sort(l.notes.begin(), l.notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
            analyse(d.song);
            nameChordsFromNotes(d.song, before);
        });
    }
    void commitDrag() {
        const double db = dragDBeat, dl = dragDLen; const int dp = dragDPitch, dv = dragDVel; const auto kind = dragKind;
        if (kind == DragKind::Move && dragCopy) { copyMoved(db, dp); return; }
        onSelected(kind == DragKind::Move ? "Move notes" : kind == DragKind::Resize ? "Note length" : "Velocity", [=] (SNote& n) {
            if (kind == DragKind::Move) { n.start = std::max(0.0, n.start + db); n.pitch = juce::jlimit(0, 127, n.pitch + dp); }
            if (kind == DragKind::Resize) n.len = std::max(1.0 / 32, n.len + dl);
            if (kind == DragKind::Velocity) n.vel = juce::jlimit(1, 127, n.vel + dv);
        });
    }
    // 1.2: quantize the selected notes (only lines that are on): their starts toward the grid by the strength; lengths stay
    void quantizeSel() {
        dropHiddenFromSelection();
        if (selectedNotes.empty()) { ed.toast("Select notes first (drag a box around them, or Cmd+A)."); return; }
        if (qGrid < 0) { findRhythmSel(); return; }
        const double gq = qGrid; const float st = qStrength; const int n = (int) selectedNotes.size();
        onSelected("Quantize " + gridName(gq), [gq, st] (SNote& x) { const double q = std::round(x.start / gq) * gq; x.start = std::max(0.0, x.start + (q - x.start) * st); });
        ed.toast("Quantized " + juce::String(n) + (n == 1 ? " note" : " notes") + " to " + gridName(gq) + ", " + juce::String(juce::roundToInt(st * 100)) + U8("%. Cmd+Z to undo."), 4);
    }
    // 1.74 Find the rhythm: each line on its own (a hand's rhythm is its own), starts and lengths, by the strength
    void findRhythmSel() {
        auto sel = selectedNotes; const float st = qStrength; const int n = (int) sel.size();
        auto says = std::make_shared<juce::String>();
        proc.edit("Find the rhythm", [sel, st, says] (Doc& d) {
            const Song before = d.song;
            std::map<int, std::vector<int>> byLine;   // line -> note indexes
            for (auto& r : sel) {
                if (r.line < 0 || r.line >= (int) d.song.lines.size()) continue;
                auto& v = d.song.lines[(size_t) r.line].notes;
                for (int i = 0; i < (int) v.size(); ++i) if (v[(size_t) i].id == r.id) byLine[r.line].push_back(i);
            }
            std::map<std::string, std::set<int>> kinds; double early = 0; int lines = 0;
            for (auto& [li, ix] : byLine) {
                auto& v = d.song.lines[(size_t) li].notes;
                std::vector<double> a, z;
                for (int i : ix) { a.push_back(v[(size_t) i].start); z.push_back(v[(size_t) i].start + v[(size_t) i].len); }
                const auto R = findRhythm(d.song, a, z, true);
                for (size_t k = 0; k < ix.size(); ++k) {
                    auto& x = v[(size_t) ix[k]];
                    const double s0 = a[k] + (R.starts[k] - a[k]) * st, e0 = z[k] + (R.ends[k] - z[k]) * st;
                    x.start = std::max(0.0, s0); x.len = std::max(1.0 / 64, e0 - x.start);
                }
                for (auto& p : R.picks) if (p.used && p.points != 1) kinds[rhythmSays(p)].insert(d.song.barAt(p.from) + 1);
                early += R.early; ++lines;
            }
            for (auto& l : d.song.lines) std::sort(l.notes.begin(), l.notes.end(), [] (const SNote& p, const SNote& q) { return p.start < q.start; });
            analyse(d.song);
            nameChordsFromNotes(d.song, before);
            // what it found, for the toast: "16ths, 8th triplets (bar 3)"
            juce::String t;
            for (auto& [k, bars] : kinds) {
                if (t.isNotEmpty()) t << ", ";
                t << juce::String(k);
                const bool odd = k.find("triplet") != std::string::npos || k.find("duplet") != std::string::npos || k == "32nds";
                if (odd && bars.size() <= 3) { t << " (bar" << (bars.size() > 1 ? "s " : " "); int c = 0; for (int b : bars) { if (c++) t << ", "; t << b; } t << ")"; }
            }
            if (lines > 0) {
                const int ms = juce::roundToInt(early / lines * 1000);
                if (std::abs(ms) >= 8) t << (t.isEmpty() ? "" : ". ") << "You played " << std::abs(ms) << " ms " << (ms > 0 ? "early" : "late") << "; taken out";
            }
            *says = t;
        });
        ed.toast("Found the rhythm of " + juce::String(n) + (n == 1 ? " note" : " notes") + (says->isNotEmpty() ? ": " + *says : juce::String()) + ". Cmd+Z to undo.", 6);
    }
    void dropHiddenFromSelection() {
        const auto& s = proc.doc().song;
        for (auto it = selectedNotes.begin(); it != selectedNotes.end();) { if (it->line < 0 || it->line >= (int) s.lines.size() || !s.lines[(size_t) it->line].on) it = selectedNotes.erase(it); else ++it; }
    }
    void quantizeCard() {
        auto c = std::make_unique<QuantizeCard>(ed);
        auto sp = juce::Component::SafePointer<SketchView>(this);
        c->grid = [this] { return qGrid; };
        c->setGrid = [this] (double g) { qGrid = g; if (snap > 0) snap = g > 0 ? g : 0.25; repaint(); };
        c->snapOn = [this] { return snap > 0; };
        c->setSnap = [this] (bool on) { snap = on ? (qGrid > 0 ? qGrid : 0.25) : 0; repaint(); };
        c->strength = [this] { return qStrength; };
        c->setStrength = [this] (float v) { qStrength = v; };
        c->selected = [this] { dropHiddenFromSelection(); return (int) selectedNotes.size(); };
        c->apply = [sp] { if (sp) { sp->quantizeSel(); sp->repaint(); } };
        ed.showOverlay(std::move(c));
    }
    void keysMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader("Keys (click in Batuta first, so it has the keyboard)");
        const char* k[] = {"Cmd+C  copy", "Cmd+X  cut", "Cmd+V  paste at the playhead", "Cmd+D  duplicate (right after)", "Delete  delete", "Cmd+A  select all (lines that are on)",
                           "Option-drag  a copy", "Ctrl-drag  off the grid", "\xe2\x86\x91 \xe2\x86\x93  a semitone (Shift: an octave)", "\xe2\x86\x90 \xe2\x86\x92  nudge by the grid", "Q  quantize the selected notes",
                           "Shift-click  add to the selection", "V  select   P  pencil   E  erase", "Cmd+Z / Cmd+Shift+Z  undo / redo", "Space  play / stop", "Enter  back to bar 1", "Esc  deselect"};
        int i = 1; for (auto* t : k) m.addItem(i++, juce::String::fromUTF8(t), false);
        m.addSeparator(); m.addItem(-1, "Right-click notes: the same, from a menu", false);
        m.addSeparator(); m.addItem(900, U8("Lower the score (see the whole stage)"));   // 1.70: it was a button on the paper
        menu(m, where, [this] (int r) { if (r == 900) { lowered = true; repaint(); } });
    }
    // 1.70: shorter or longer by the grid; legato: each note until the next note of its line (the notes picked only)
    void lengthSel(int dir) { const double step = snap > 0 ? snap : 0.125; onSelected(dir > 0 ? "Longer notes" : "Shorter notes", [=] (SNote& n) { n.len = std::max(1.0 / 32, n.len + dir * step); }); }
    void legatoSel() {
        auto sel = selectedNotes;
        if (sel.empty()) return;
        proc.edit("Legato", [sel] (Doc& d) {
            for (auto& r : sel) {
                if (r.line < 0 || r.line >= (int) d.song.lines.size()) continue;
                auto& v = d.song.lines[(size_t) r.line].notes;
                for (auto& n : v) if (n.id == r.id) {
                    double next = -1;
                    for (auto& o : v) if (o.start > n.start + 1e-6 && (next < 0 || o.start < next)) next = o.start;
                    if (next > n.start) n.len = std::max(1.0 / 32, next - n.start);
                }
            }
            analyse(d.song);
        });
    }
    void transposeSel(int st) { onSelected("Transpose notes", [st] (SNote& n) { n.pitch = juce::jlimit(0, 127, n.pitch + st); }); }
    void nudgeSel(int dir) { const double step = snap > 0 ? snap : 0.125; onSelected("Nudge notes", [=] (SNote& n) { n.start = std::max(0.0, n.start + dir * step); }); }
    void setVelocity(int v) { onSelected("Velocity", [v] (SNote& n) { n.vel = v; }); }
    void deleteSel() {
        auto sel = selectedNotes;
        proc.edit("Delete notes", [sel] (Doc& d) {
            const Song before = d.song;
            for (int li = 0; li < (int) d.song.lines.size(); ++li) {
                auto& v = d.song.lines[(size_t) li].notes;
                v.erase(std::remove_if(v.begin(), v.end(), [&] (const SNote& n) { return sel.count({li, n.id}) > 0; }), v.end());
            }
            analyse(d.song);
            nameChordsFromNotes(d.song, before);
        });
        selectedNotes.clear();
    }
    void eraseNote(NoteRef r) { selectedNotes = {r}; deleteSel(); }
    void selectAll() {
        selectedNotes.clear();
        const auto& s = proc.doc().song;
        for (int li = 0; li < (int) s.lines.size(); ++li) if (s.lines[(size_t) li].on) for (auto& n : s.lines[(size_t) li].notes) selectedNotes.insert({li, n.id});
        repaint();
    }
    void startDraw(juce::Point<float> p) {
        const auto& s = proc.doc().song;
        if (s.lines.empty()) return;
        // into the line you chose (DRAW INTO)
        newLine = std::max(0, drawLineIndex());
        newNote = SNote(); newNote.start = std::max(0.0, snap > 0 ? std::floor(tm.beatAt(p.x) / snap) * snap : tm.beatAt(p.x));
        newNote.len = snap > 0 ? snap : 0.25; newNote.pitch = pitchAt(p.y); newNote.vel = 90;
        drawingNote = true; dragKind = DragKind::Draw;
        heardPitch = -1000; hear(newNote.pitch, newNote.vel, newLine, -1);   // 1.53: the note you draw, heard
    }
    void commitDraw() {
        const SNote n = newNote; const int li = newLine;
        int id = 0;
        proc.edit("Add a note", [n, li, &id] (Doc& d) {
            if (li >= (int) d.song.lines.size()) return;
            const Song before = d.song;
            SNote x = n; x.id = d.song.nextId++; id = x.id;
            auto& v = d.song.lines[(size_t) li].notes;
            v.push_back(x);
            std::sort(v.begin(), v.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
            analyse(d.song);
            nameChordsFromNotes(d.song, before);
        });
        selectedNotes = {{li, id}};
        drawingNote = false;
    }
    int drawLineIndex() const {
        const auto& s = proc.doc().song;
        if (s.lines.empty()) return -1;
        if (drawLine >= 0 && drawLine < (int) s.lines.size()) return drawLine;
        for (int li = 0; li < (int) s.lines.size(); ++li) if (s.lines[(size_t) li].role == LineRole::Melody) return li;
        return 0;
    }
    // what your keyboard plays live, what Logic's record fills, what the pencil draws into: one choice
    bool allLines() const { const auto& d = proc.doc(); return d.plan.liveTarget != 1 && d.plan.liveTarget != 3 && (d.song.recInto < 0 || d.song.recInto >= (int) d.song.lines.size()); }
    juce::String playLabel() const {
        const auto& d = proc.doc();
        if (d.plan.liveTarget == 3) return "ONLY " + juce::String(part(d.plan.liveInstrument).name).toUpperCase();
        if (allLines() && d.plan.liveTarget == 4) return juce::String("ALL: SMART");
        if (allLines()) return juce::String("ALL: SPLIT AT ") + noteNameLogic(d.plan.splitLive);
        const int li = d.song.recInto >= 0 && d.song.recInto < (int) d.song.lines.size() ? d.song.recInto : drawLineIndex();
        return li >= 0 ? "ONLY " + s8(d.song.lines[(size_t) li].name).toUpperCase() : juce::String("ALL: SPLIT AT ") + noteNameLogic(d.plan.splitLive);
    }
    void drawIntoMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader("Your keyboard plays and records, the pencil draws");
        const auto& d = proc.doc();
        const auto& s = d.song;
        const juce::String sp = noteNameLogic(d.plan.splitLive);
        m.addItem(3000, U8("Everything \xc2\xb7 split at ") + sp + U8(": bass and chords below, melody from ") + sp + " up", true, allLines() && d.plan.liveTarget != 3 && d.plan.liveTarget != 4);
        m.addItem(3001, "Everything, Smart: follows your two hands (left hand bass and chords, right hand the tune), the split moves with them", true, allLines() && d.plan.liveTarget == 4);
        {   // 1.16: where your keyboard splits (C4 unless you move it)
            juce::PopupMenu spm;
            for (int k = 48; k <= 84; ++k) spm.addItem(4000 + k, noteNameLogic(k) + (k == kMelodyFrom ? "  (Batuta's own)" : ""), true, d.plan.splitLive == k);
            m.addSubMenu(U8("Split at ") + sp + (d.plan.splitLive == kMelodyFrom ? juce::String() : U8("  (Batuta's own: ") + noteNameLogic(kMelodyFrom) + ")"), spm);
        }
        m.addSeparator();
        for (int li = 0; li < (int) s.lines.size(); ++li)
            m.addItem(li + 1, "Only " + s8(s.lines[(size_t) li].name) + U8("  \xc2\xb7  ") + roleLabel(s.lines[(size_t) li].role), true, !allLines() && d.plan.liveTarget == 1 && s.recInto == li);
        juce::PopupMenu one;
        oneInstrumentMenu(one, 2100, d);
        m.addSubMenu("One instrument, exactly as you play", one, true, juce::Image(), d.plan.liveTarget == 3);
        m.addSeparator(); m.addItem(1000, U8("New line\xe2\x80\xa6"));
        m.addSectionHeader("A new chord in an arpeggio or ostinato");
        m.addItem(3100, U8("Follow tempo: on the figure's next note (next 8th, next 16th\xe2\x80\xa6)"), true, d.plan.liveTiming == 0);
        m.addItem(3101, "Free: the moment I play it", true, d.plan.liveTiming == 1);
        ed.showMenu(m, where.translated(0, 120 + 32), [this] (int r) {
            if (r == 3100 || r == 3101) { const int t = r - 3100; proc.edit("Live timing", [t] (Doc& dd) { dd.plan.liveTiming = t; }); return; }
            if (r >= 4000 + 48 && r <= 4000 + 84) { const int k = r - 4000; proc.edit("Split", [k] (Doc& dd) { dd.plan.splitLive = k; dd.song.splitAt = k; }); ed.toast("Your keyboard splits at " + noteNameLogic(k) + ": below it bass and chords, from it up the melody.", 5); return; }
            if (r == 3001) {
                proc.edit("Play and record smart", [] (Doc& dd) { dd.plan.liveTarget = 4; dd.song.recInto = -1; });
                ed.toast(U8("Smart: your left hand is the bass and chords, your right hand the tune, wherever they are: the split moves with your hands (a chord alone stays a chord, a melody note held into the next stays the tune). Live and in what you record, the same way."), 7);
            } else if (r == 3000) {
                proc.edit("Play and record everything", [] (Doc& dd) { dd.plan.liveTarget = 2; dd.song.recInto = -1; });
                { const juce::String sp2 = noteNameLogic(proc.doc().plan.splitLive); ed.toast(U8("Everything: below ") + sp2 + U8(" your lowest note is the bass and the rest the chords; from ") + sp2 + U8(" up every note is the melody (the idea adds the second voice). Your DAW's record splits the same way."), 7); }
            } else if ((r >= 2100 && r < 2100 + kParts) || (r >= 5100 && r < 5400 && (r - 5000) % 100 < kParts)) {
                const int p = r >= 5100 ? (r - 5000) % 100 : r - 2100, v = r >= 5100 ? (r - 5000) / 100 : 0;
                proc.edit("Live on one instrument", [p, v] (Doc& dd) { dd.plan.liveTarget = 3; dd.plan.liveInstrument = p; dd.plan.liveVersion = v; });
                ed.toast(juce::String("Your keyboard plays only the ") + part(p).name + U8(", exactly as you play (notes outside its range stay silent)."), 6);
            } else if (r == 1000) addLineMenu();
            else if (r > 0) {
                const int li = r - 1; drawLine = li;
                proc.edit("Play and record one line", [li] (Doc& dd) { dd.plan.liveTarget = 1; dd.song.recInto = li; });
                const auto& nm = proc.doc().song.lines[(size_t) li].name;
                ed.toast("Only " + s8(nm) + U8(": your keyboard plays only its instruments, the DAW's record goes into it, and the pencil draws into it."), 6);
            }
            repaint();
        });
    }
    void recIntoMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader("Everything you record goes into");
        const auto& s = proc.doc().song;
        for (int li = 0; li < (int) s.lines.size(); ++li) m.addItem(li + 1, s8(s.lines[(size_t) li].name) + U8("  \xc2\xb7  ") + roleLabel(s.lines[(size_t) li].role), true, li == s.recInto);
        m.addSeparator();
        juce::PopupMenu nw;
        for (int r : {(int) LineRole::Melody, (int) LineRole::SecondVoice, (int) LineRole::Counter, (int) LineRole::Harmony, (int) LineRole::Bass, (int) LineRole::Flourish}) nw.addItem(500 + r, lineRoleName((LineRole) r));
        m.addSubMenu("A new line", nw);
        ed.showMenu(m, where.translated(0, 120 + 30), [this] (int r) {
            if (r >= 500) { const int role = r - 500; proc.edit("New line", [role] (Doc& dd) { Line l; l.name = lineRoleName((LineRole) role); l.role = (LineRole) role; dd.song.lines.push_back(l); dd.song.recInto = (int) dd.song.lines.size() - 1; dd.plan.liveTarget = 1; }); drawLine = (int) proc.doc().song.lines.size() - 1; }
            else if (r > 0) { const int li = r - 1; drawLine = li; proc.edit("Record into a line", [li] (Doc& dd) { dd.song.recInto = li; dd.plan.liveTarget = 1; }); }
        });
    }
    void addLineMenu() {
        juce::PopupMenu m;
        m.addSectionHeader("A new line: what is it?");
        for (int r : {(int) LineRole::Melody, (int) LineRole::SecondVoice, (int) LineRole::Counter, (int) LineRole::Harmony, (int) LineRole::Bass, (int) LineRole::Pad, (int) LineRole::Flourish, (int) LineRole::Other}) m.addItem(1 + r, lineRoleName((LineRole) r));
        ed.showMenu(m, {mouse.x, mouse.y + 120, 1, 1}, [this] (int r) {
            if (r <= 0) return;
            const int role = r - 1; int made = -1;
            proc.edit("New line", [role, &made] (Doc& dd) {
                int same = 0; for (auto& l : dd.song.lines) same += l.role == (LineRole) role ? 1 : 0;
                Line l; l.name = std::string(lineRoleName((LineRole) role)) + (same ? " " + std::to_string(same + 1) : std::string()); l.role = (LineRole) role;
                dd.song.lines.push_back(l); made = (int) dd.song.lines.size() - 1;
            });
            if (made >= 0) { drawLine = made; pendingShowLine = true; ed.toast(U8("New line. The pencil draws into it now; record into it with INTO ONE LINE.")); }
        });
    }
    void renameLine(int li) {
        ed.askText("Name of this line", s8(proc.doc().song.lines[(size_t) li].name), [this, li] (const juce::String& t) {
            proc.edit("Rename line", [li, t] (Doc& dd) { if (li < (int) dd.song.lines.size()) dd.song.lines[(size_t) li].name = t.toStdString(); });
        });
    }
    // ---- cut, copy, paste, duplicate (like Logic's piano roll)
    void copySel() {
        clip.clear();
        double first = 1e18;
        for (auto& r : selectedNotes) if (auto* n = find(r)) first = std::min(first, n->start);
        for (auto& r : selectedNotes) if (auto* n = find(r)) { SNote x = *n; x.start -= first; clip.push_back({r.line, x}); }
        if (!clip.empty()) ed.toast(juce::String((int) clip.size()) + U8(" notes copied. Cmd+V pastes them at the playhead."), 3);
    }
    void addNotes(const juce::String& what, std::vector<std::pair<int, SNote>> notes) {
        if (notes.empty()) return;
        std::set<NoteRef> made;
        proc.edit(what, [&notes, &made] (Doc& d) {
            const Song before = d.song;
            for (auto& [li0, n] : notes) {
                const int li = li0 >= 0 && li0 < (int) d.song.lines.size() ? li0 : 0;
                if (d.song.lines.empty()) return;
                SNote x = n; x.id = d.song.nextId++; x.start = std::max(0.0, x.start);
                d.song.lines[(size_t) li].notes.push_back(x); made.insert({li, x.id});
                while (d.song.barStart(d.song.bars) < x.start + x.len - 1e-6 && d.song.bars < 2048) ++d.song.bars;
            }
            for (auto& l : d.song.lines) std::sort(l.notes.begin(), l.notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
            analyse(d.song);
            nameChordsFromNotes(d.song, before);
            d.expr.fit(d.song.length());
        });
        selectedNotes = made;
    }
    void paste(double at) {
        if (clip.empty()) { ed.toast("Copy some notes first (select them, Cmd+C)."); return; }
        const double t = snapBeat(std::max(0.0, at));
        auto v = clip; for (auto& [li, n] : v) n.start += t;
        addNotes("Paste notes", v);
    }
    void duplicateSel() {
        if (selectedNotes.empty()) return;
        const auto& s = proc.doc().song;
        double a = 1e18, b = -1;
        for (auto& r : selectedNotes) if (auto* n = find(r)) { a = std::min(a, n->start); b = std::max(b, n->start + n->len); }
        // right after them, by whole bars (like Logic's repeat)
        const int bar = s.barAt(a + 1e-6); const double bs = s.barStart(bar);
        int bars = 1; while (s.barStart(bar + bars) < b - 1e-3 && bars < 64) ++bars;
        const double shift = s.barStart(bar + bars) - bs;
        std::vector<std::pair<int, SNote>> v;
        for (auto& r : selectedNotes) if (auto* n = find(r)) { SNote x = *n; x.start += shift; v.push_back({r.line, x}); }
        addNotes("Duplicate notes", v);
    }
    void copyMoved(double db, int dp) {
        std::vector<std::pair<int, SNote>> v;
        for (auto& r : selectedNotes) if (auto* n = find(r)) { SNote x = *n; x.start += db; x.pitch = juce::jlimit(0, 127, x.pitch + dp); v.push_back({r.line, x}); }
        addNotes("Copy notes", v);
    }
    // 1.83.4: the notes you picked go to a voice of your orchestration (right-click › Orchestration); on the Podium you then
    // choose who plays each voice
    bool showVoices = true;   // 1.83.5: Sketch shows each note in its voice's colour (when you have voices)
    bool voiceMode = std::getenv("BATUTA_VOICEMODE") != nullptr;   // 1.84: the Podium's Voices view
    void enterVoices() { orchView = false; voiceMode = true; showVoices = true; pTab = 3; voiceSec = -1; if (ed.closeUpPart() >= 0) ed.closeCloseUp(); repaint(); }
    int voiceSec = -1;   // 1.84: the section the Voices panel shows (-1: where you are)
    juce::String voiceWho(int si, int k) const {
        const auto& pl = proc.doc().plan;
        if (si < 0 || si >= (int) pl.sections.size()) return {};
        const auto& sec = pl.sections[(size_t) si];
        if (k >= (int) sec.orch.size() || sec.orch[(size_t) k].players.empty()) return {};
        juce::String t; const auto& ps = sec.orch[(size_t) k].players;
        for (size_t i = 0; i < ps.size() && i < 2; ++i) t << (i ? " + " : "") << part(ps[i]).name;
        if (ps.size() > 2) t << " +" << juce::String((int) ps.size() - 2);
        return t;
    }
    int sectionHere() const {
        const auto& pl = proc.doc().plan; if (pl.sections.empty()) return -1;
        if (voiceSec >= 0 && voiceSec < (int) pl.sections.size()) return voiceSec;
        const int b = proc.doc().song.barAt(std::max(0.0, tm.start + 1e-6));
        int si = sectionAt(pl, b); if (si < 0) si = std::clamp(ed.selectedSection, 0, (int) pl.sections.size() - 1);
        return si;
    }
    void paintVoiceTags(juce::Graphics& g, juce::Rectangle<float> R) {   // 1.84: each voice named where its notes start in view, with who plays it
        const auto& d = proc.doc(); const auto& s = d.song; const int K = d.plan.orchVoices;
        const int si = sectionHere();
        std::vector<float> used;
        for (int k = 0; k < K; ++k) {
            const SNote* first = nullptr;
            for (auto& l : s.lines) { if (l.player >= 0) continue; for (auto& n : l.notes) { auto it = d.plan.voiceOf.find(n.id); if (it == d.plan.voiceOf.end() || it->second != k) continue; if (!tm.visible(n.start, n.start + n.len) || n.pitch < loPitch || n.pitch >= hiPitch) continue; if (!first || n.start < first->start - 1e-6 || (std::abs(n.start - first->start) < 1e-6 && n.pitch > first->pitch)) first = &n; } }
            if (!first) continue;
            auto nr = noteRect(*first);
            float y = nr.getY() - 20;
            for (int guard = 0; guard < 8; ++guard) { bool clash = false; for (float u : used) if (std::abs(u - y) < 20) { clash = true; break; } if (!clash) break; y += 20; }
            y = juce::jlimit(R.getY() + 2, R.getBottom() - 20, y); used.push_back(y);
            const juce::String who = voiceWho(si, k);
            const juce::String t = juce::String(k + 1) + "  " + (who.isNotEmpty() ? who : juce::String("Voice ") + juce::String(k + 1));
            const auto f = ui(10.5f, Weight::Semibold); const float w = textWidth(f, t) + 26;
            auto r = juce::Rectangle<float>(R.getX() + 6, y, w, 18);
            g.setColour(juce::Colour(0xf01E1612)); g.fillRoundedRectangle(r, 5);
            g.setColour(kVoiceCol[k % 8]); g.fillEllipse(r.getX() + 7, r.getCentreY() - 3.5f, 7, 7);
            g.setColour(juce::Colour(0xffF3EADF)); g.setFont(f); tDrawText(g, t, r.withTrimmedLeft(19), juce::Justification::centredLeft);
            hit(r, [this, si, k, r] { if (si >= 0) voicePlayersMenu(si, k, r); }, "Voice " + juce::String(k + 1) + ": click to choose who plays it here");
        }
        if (selectedNotes.empty()) {
            const juce::String t = K == 0 ? U8("Drag across notes, then press 1\xe2\x80\x93" "8 to make them a voice \xc2\xb7 or Split into voices in the panel")
                                          : U8("Drag across notes, then press 1\xe2\x80\x93" "8 (or click a voice in the bottom bar) \xc2\xb7 right-click for more");
            const auto f = ui(11.0f); const float w = textWidth(f, t) + 28;
            auto r = juce::Rectangle<float>(R.getCentreX() - w / 2, R.getBottom() - 30, w, 22);
            g.setColour(juce::Colour(0xe01E1612)); g.fillRoundedRectangle(r, 6);
            g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(f); tDrawText(g, t, r, juce::Justification::centred);
        }
    }
    void alsoInVoice(int k) {   // 1.83.5: the picked notes are in a second voice too (-1: only their own again)
        std::vector<int> ids; for (auto& r : selectedNotes) if (r.line >= 0 && r.line < (int) proc.doc().song.lines.size() && proc.doc().song.lines[(size_t) r.line].player < 0) ids.push_back(r.id);
        if (ids.empty()) return;
        proc.edit(k < 0 ? "Only its own voice" : "Shared by two voices", [ids, k] (Doc& dd) { for (int id : ids) { if (k < 0) dd.plan.voiceAlso.erase(id); else { auto it = dd.plan.voiceOf.find(id); if (it != dd.plan.voiceOf.end() && it->second == k) dd.plan.voiceAlso.erase(id); else dd.plan.voiceAlso[id] = k; } } });
        if (k >= 0) ed.toast(juce::String((int) ids.size()) + (ids.size() == 1 ? " note" : " notes") + " also in Voice " + juce::String(k + 1) + U8(": both voices play it. Cmd+Z to undo."), 4);
        repaint();
    }
    void moveToVoice(int k) {
        std::vector<int> ids; for (auto& r : selectedNotes) if (r.line >= 0 && r.line < (int) proc.doc().song.lines.size() && proc.doc().song.lines[(size_t) r.line].player < 0) ids.push_back(r.id);
        if (ids.empty()) { ed.toast("Pick some notes of your sketch first."); return; }
        k = juce::jlimit(0, 7, k);
        proc.edit("Move to voice", [ids, k] (Doc& dd) {
            auto& p2 = dd.plan;
            if (k >= p2.orchVoices) { p2.orchVoices = std::min(8, k + 1); p2.voiceRole.resize((size_t) p2.orchVoices, (int) LineRole::Harmony); for (auto& sc : p2.sections) if (!sc.orch.empty()) sc.orch.resize((size_t) p2.orchVoices); }
            for (int id : ids) p2.voiceOf[id] = k;
        });
        ed.toast(juce::String((int) ids.size()) + (ids.size() == 1 ? " note" : " notes") + " in Voice " + juce::String(k + 1) + U8(". Orchestration (Podium): choose who plays each voice. Cmd+Z to undo."), 5);
        repaint();
    }
    void moveToLine(int target) {
        auto sel = selectedNotes;
        std::set<NoteRef> made;
        proc.edit("Move to line", [sel, target, &made] (Doc& d) {
            if (target < 0 || target >= (int) d.song.lines.size()) return;
            const Song before = d.song;
            std::vector<SNote> moving;
            for (int li = 0; li < (int) d.song.lines.size(); ++li) {
                auto& v = d.song.lines[(size_t) li].notes;
                for (auto& n : v) if (sel.count({li, n.id}) && li != target) moving.push_back(n);
                if (li != target) v.erase(std::remove_if(v.begin(), v.end(), [&] (const SNote& n) { return sel.count({li, n.id}) > 0; }), v.end());
            }
            auto& t = d.song.lines[(size_t) target].notes;
            for (auto& n : moving) { t.push_back(n); made.insert({target, n.id}); }
            std::sort(t.begin(), t.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
            analyse(d.song);
            nameChordsFromNotes(d.song, before);
        });
        for (auto& r : sel) if (r.line == target) made.insert(r);
        selectedNotes = made;
    }
    void editMenu(juce::Point<float> at, double beat) {
        juce::PopupMenu m;
        const bool has = !selectedNotes.empty();
        m.addItem(1, "Cut", has, false); m.addItem(2, "Copy", has, false); m.addItem(3, "Paste here", !clip.empty(), false);
        m.addItem(4, "Duplicate", has, false); m.addItem(5, "Delete", has, false); m.addItem(6, "Select all", true, false);
        m.addSeparator();
        juce::PopupMenu to; const auto& s = proc.doc().song;
        for (int li = 0; li < (int) s.lines.size(); ++li) to.addItem(100 + li, s8(s.lines[(size_t) li].name) + U8("  \xc2\xb7  ") + roleLabel(s.lines[(size_t) li].role));
        // 1.82: what the Notes panel did, here
        { juce::PopupMenu v; for (int k : {30, 50, 70, 90, 110, 127}) v.addItem(1000 + k, juce::String(k)); v.addSeparator(); v.addItem(990, "Softer (-10)"); v.addItem(991, "Louder (+10)"); m.addSubMenu("Velocity", v, has); }
        { juce::PopupMenu ud; ud.addItem(11, U8("Up a semitone  \xe2\x86\x91")); ud.addItem(12, U8("Down a semitone  \xe2\x86\x93")); ud.addItem(13, U8("Up an octave  \xe2\x87\xa7\xe2\x86\x91")); ud.addItem(14, U8("Down an octave  \xe2\x87\xa7\xe2\x86\x93")); m.addSubMenu("Up / down", ud, has); }
        m.addItem(15, "Longer", has); m.addItem(16, "Shorter", has); m.addItem(7, "Quantize (Q)", has, false); m.addItem(17, "Legato", has); m.addItem(18, "Find the rhythm", has);
        m.addSeparator();
        m.addSubMenu("Move to a line", to, has);
        {   // 1.83.4: to a voice of your orchestration
            juce::PopupMenu ov; const int nv = proc.doc().plan.orchVoices;
            for (int k = 0; k < std::min(8, nv + 1); ++k) ov.addItem(21000 + k, "Voice " + juce::String(k + 1) + (k == 0 ? " (the top)" : "") + (k >= nv ? "  (new)" : "") + (k < 8 ? "   " + juce::String(k + 1) : juce::String()));
            if (nv > 1) {   // 1.83.5: a note two voices share
                juce::PopupMenu al; for (int k = 0; k < nv; ++k) al.addItem(21100 + k, "Voice " + juce::String(k + 1));
                al.addSeparator(); al.addItem(21199, "Only its own voice again");
                ov.addSeparator(); ov.addSubMenu("Also in (shared by two voices)", al);
            }
            ov.addSeparator(); ov.addItem(21201, U8("Who plays this note hereâ¦"), has && nv > 0);
            ov.addItem(21200, "Voice colours in Sketch", true, showVoices);
            m.addSubMenu("Orchestration", ov, has || nv > 0);
        }
        { juce::PopupMenu st; sendMenu(st); m.addSubMenu(U8("Send to"), st, has); }
        m.addItem(19, U8("\xe2\x9c\xa6 Make it an idea"), has);
        m.addSeparator(); m.addItem(20, "Keyboard shortcuts...");
        ed.showMenu(m, {at.x, at.y + 120, 1, 1}, [this, beat] (int r) {
            if (r == 1) { copySel(); deleteSel(); }
            if (r == 2) copySel();
            if (r == 3) paste(beat);
            if (r == 4) duplicateSel();
            if (r == 5) deleteSel();
            if (r == 6) selectAll();
            if (r == 7) quantizeSel();
            if (r >= 1000 && r <= 1127) setVelocity(r - 1000);
            if (r == 990 || r == 991) { const int dv = r == 990 ? -10 : 10; onSelected("Velocity", [dv] (SNote& n) { n.vel = juce::jlimit(1, 127, n.vel + dv); }); }
            if (r == 11) transposeSel(1); if (r == 12) transposeSel(-1); if (r == 13) transposeSel(12); if (r == 14) transposeSel(-12);
            if (r == 15) lengthSel(1); if (r == 16) lengthSel(-1); if (r == 17) legatoSel(); if (r == 18) findRhythmSel();
            if (r == 19) { std::vector<SNote> ns; for (auto& rf : selectedNotes) if (auto* n = find(rf)) ns.push_back(*n); if (!ns.empty()) ed.showOverlay(makeIdeaCard(ed, ns)); }
            if (r == 20) keysMenu({mouse.x, mouse.y, 1, 1});
            if (r >= 5000 && r < 20100) doSend(r);
            if (r == 4999) { sendFollows = !sendFollows; ed.toast(sendFollows ? "Send to: the notes you send follow the original (change it, they change)." : "Send to: each instrument gets its own copy (edit it apart).", 4); }
            if (r >= 100 && r < 990) moveToLine(r - 100);
            if (r >= 21000 && r < 21008) moveToVoice(r - 21000);
            if ((r >= 21100 && r < 21108) || r == 21199) alsoInVoice(r == 21199 ? -1 : r - 21100);
            if (r == 21200) { showVoices = !showVoices; repaint(); }
            if (r == 21201 && !selectedNotes.empty()) whoPlaysNote(*selectedNotes.begin(), {mouse.x, mouse.y, 1, 1});
            repaint();
        });
    }
    // 1.82 SEND TO: the notes you picked, to other instruments: the same line, a harmony, or moved
    bool sendFollows = true;
    void sendMenu(juce::PopupMenu& st) {
        auto instruments = [] (int base) { juce::PopupMenu m; addInstrumentItems(m, base, [] (int p) { return !isDrum(p) && p != Ti; }); return m; };
        st.addSubMenu("The same line to", instruments(5000));
        { juce::PopupMenu h; const char* nm[5] = {"A third above (in the key)", "A third below", "A sixth below", "An octave below", "The chord note under it (a second voice)"};
          for (int k = 1; k <= 5; ++k) h.addSubMenu(nm[k - 1], instruments(5000 + k * 1000));
          st.addSubMenu("A harmony to", h); }
        st.addSubMenu("Move them to", instruments(20000));
        st.addSeparator();
        st.addItem(4999, sendFollows ? U8("\xe2\x9c\x93 They follow the original (click: their own copy)") : U8("\xe2\x9c\x93 Their own copy (click: they follow the original)"));
    }
    void doSend(int r) {
        int kind = 0, to = -1; bool move = false;
        if (r >= 20000) { move = true; to = r - 20000; }
        else { kind = (r - 5000) / 1000; to = (r - 5000) % 1000; }
        if (to < 0 || to >= kParts) return;
        // the notes, by line
        std::map<int, std::vector<SNote>> byLine;
        for (auto& rf : selectedNotes) if (auto* n = find(rf)) byLine[rf.line].push_back(*n);
        if (byLine.empty()) return;
        const bool fol = sendFollows && !move;
        const auto sel = selectedNotes;
        proc.edit(move ? "Move notes to an instrument" : "Send to", [byLine, to, kind, fol, move, sel] (Doc& d) {
            if (!d.plan.partOn[(size_t) to]) d.plan.partOn[(size_t) to] = true;
            for (auto& [li, ns] : byLine) {
                Plan::Send sd; sd.fromLine = li; sd.to = to; sd.kind = kind; sd.follows = fol;
                sd.t0 = 1e18; sd.t1 = 0; for (auto& n : ns) { sd.t0 = std::min(sd.t0, n.start); sd.t1 = std::max(sd.t1, n.start + 1e-3); sd.picked.push_back({n.start, n.pitch}); }
                if (!fol) { for (auto n : ns) { n.pitch = harmonyPitch(d.song, n.pitch, n.start, kind); sd.notes.push_back(n); } sd.picked.clear(); }
                d.plan.sends.push_back(sd);
                { std::vector<SNote> hs = ns; for (auto& n : hs) n.pitch = harmonyPitch(d.song, n.pitch, n.start, kind); const auto& pd = part(to); for (auto& n : hs) { while (n.pitch < pd.low) n.pitch += 12; while (n.pitch > pd.high) n.pitch -= 12; } addSentToKeptBars(d, to, hs); }
                if (move && li >= 0 && li < (int) d.song.lines.size()) {   // moved: off your line (the instrument plays them)
                    auto& L = d.song.lines[(size_t) li].notes;
                    L.erase(std::remove_if(L.begin(), L.end(), [&] (const SNote& n) { for (auto& r2 : sel) if (r2.line == li && r2.id == n.id) return true; return false; }), L.end());
                }
            }
        });
        if (move) selectedNotes.clear();
        ed.toast(juce::String(part(to).name) + (move ? " plays them now (they left your line). Cmd+Z to undo." : fol ? " plays them too, and follows them when you change them. Cmd+Z to undo." : " plays its own copy of them. Cmd+Z to undo."), 6);
    }
    void linesMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader("Lines you wrote: switch them on and off");
        const auto& s = proc.doc().song;
        for (int li = 0; li < (int) s.lines.size(); ++li) m.addItem(li + 1, s8(s.lines[(size_t) li].name) + U8("  \xc2\xb7  ") + roleLabel(s.lines[(size_t) li].role), true, s.lines[(size_t) li].on);
        ed.showMenu(m, where.translated(0, 120 + 32), [this] (int r) {
            if (r <= 0) return;
            const int li = r - 1;
            proc.edit("Line on/off", [li] (Doc& d) { if (li < (int) d.song.lines.size()) { d.song.lines[(size_t) li].on = !d.song.lines[(size_t) li].on; analyse(d.song); } });
        });
    }
    void roleMenu(int li, juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader("What this line is for Batuta");
        for (int r : {(int) LineRole::Melody, (int) LineRole::SecondVoice, (int) LineRole::Counter, (int) LineRole::Harmony, (int) LineRole::Bass, (int) LineRole::Pad, (int) LineRole::Flourish, (int) LineRole::Other})
            m.addItem(r + 1, juce::String(roleLabel((LineRole) r)) + (r == (int) LineRole::Other ? "  (Batuta ignores it)" : ""), true, (int) proc.doc().song.lines[(size_t) li].role == r);
        m.addSeparator();
        const int pl = proc.doc().song.lines[(size_t) li].player;
        juce::PopupMenu by;
        by.addItem(499, "The idea decides", true, pl < 0);
        by.addSeparator();
        addInstrumentItems(by, 500, [] (int p) { return !isDrum(p); }, [&] (int p) { return pl == p; });
        m.addSubMenu(pl >= 0 ? juce::String("Played by: ") + part(pl).name : juce::String("Played by a specific instrument"), by);
        ed.showMenu(m, where.translated(0, 120 + 22), [this, li] (int r) {
            if (r >= 499 && r < 500 + kParts) {
                const int p = r - 500;
                proc.edit("Line played by", [li, p] (Doc& d) { d.song.lines[(size_t) li].player = p; });
                if (p >= 0) ed.toast(juce::String("The ") + part(p).name + U8(" plays this line exactly as written. The instruments that had it in the idea rest there."), 6);
                return;
            }
            if (r > 0) proc.edit("Line role", [li, r] (Doc& d) { d.song.lines[(size_t) li].role = (LineRole) (r - 1); analyse(d.song); });
        });
    }
    void transposeMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader("Move every note in these bars");
        for (int st : {12, 7, 5, 2, 1, -1, -2, -5, -7, -12}) m.addItem(100 + st, (st > 0 ? "+" : U8("\xe2\x88\x92")) + juce::String(std::abs(st)) + (std::abs(st) == 12 ? " (an octave)" : std::abs(st) == 1 ? " semitone" : " semitones"));
        ed.showMenu(m, where.translated(0, 120 + 30), [this] (int r) {
            if (r == 0) return;
            const int st = r - 100, a = ed.selFrom, b = ed.selTo;
            proc.edit("Transpose bars", [=] (Doc& d) {
                const double t0 = d.song.barStart(a), t1 = d.song.barStart(b);
                for (auto& l : d.song.lines) for (auto& n : l.notes) if (n.start >= t0 - 1e-6 && n.start < t1 - 1e-6) n.pitch = juce::jlimit(0, 127, n.pitch + st);
                if (d.song.fromMarkers) for (auto& c : d.song.chords) if (c.start >= t0 - 1e-6 && c.start < t1 - 1e-6 && c.chord.valid()) { c.chord.root = ((c.chord.root + st) % 12 + 12) % 12; if (c.chord.bass >= 0) c.chord.bass = ((c.chord.bass + st) % 12 + 12) % 12; }
                analyse(d.song);
            });
            ed.toast(U8("Transposed. Cmd+Z to undo."));
        });
    }
    void chordMenu(juce::Rectangle<float> where) {
        const auto& s = proc.doc().song;
        const ChordSpan* first = nullptr;
        for (auto& c : s.chords) if (c.bar >= ed.selFrom && c.bar < ed.selTo && c.chord.valid() && std::abs(c.start - pickedChordAt) < 1e-6) { first = &c; break; }   // 1.63: the chord you picked
        if (!first) for (auto& c : s.chords) if (c.bar >= ed.selFrom && c.bar < ed.selTo && c.chord.valid()) { first = &c; break; }
        if (!first) return;
        const double at = first->start;
        std::vector<double> ats {at};   // 1.70: a chord over several bars (one box) is corrected in all of them
        for (size_t i = (size_t) (first - s.chords.data()) + 1; i < s.chords.size(); ++i) {
            const auto& nx = s.chords[i]; const auto& pv = s.chords[i - 1];
            if (!nx.chord.valid() || nx.bar >= ed.selTo || nx.name != first->name || nx.roman != first->roman || nx.edited != first->edited || std::abs(nx.start - pv.end) > 1e-3) break;
            ats.push_back(nx.start);
        }
        juce::PopupMenu m;
        { const double bs = s.barStart(first->bar), bl = std::max(1e-6, s.beatLen(first->bar)); const int beat = (int) std::lround((first->start - bs) / bl) + 1;
          m.addSectionHeader("The chord at bar " + juce::String(first->bar + 1) + (beat > 1 ? ", beat " + juce::String(beat) : juce::String()) + " (" + s8(first->name) + U8(") is really\xe2\x80\xa6")); }
        static const char* roots[] = {"C", "C\xe2\x99\xaf", "D", "E\xe2\x99\xad", "E", "F", "F\xe2\x99\xaf", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B"};
        const auto& types = orch::chordTypes();
        for (int r = 0; r < 12; ++r) {
            juce::PopupMenu sub;
            for (int t = 0; t < (int) types.size() && t < 30; ++t) sub.addItem(1000 + r * 64 + t, U8(roots[r]) + s8(types[(size_t) t].suffix));
            m.addSubMenu(U8(roots[r]), sub, true, nullptr, first->chord.root == r);
        }
        bool pinned = false;   // 1.72: chord lengths you set in these bars
        { const double a = s.barStart(ed.selFrom), b = s.barStart(ed.selTo); for (auto& [k, e] : s.chordEnds) { const double x = k / 1000.0; pinned |= x >= a - 1e-6 && x < b - 1e-6; } }
        if (pinned) { m.addSeparator(); m.addItem(7, U8("Batuta\xe2\x80\x99s chord lengths again in these bars")); }
        const int f0 = ed.selFrom, f1 = ed.selTo;
        ed.showMenu(m, where.translated(0, 120 + 30), [this, ats, f0, f1] (int res) {
            if (res == 7) { proc.edit("Batuta's chord lengths", [f0, f1] (Doc& d) { clearChordLengths(d.song, f0, f1); }); return; }
            if (res < 1000) return;
            orch::Chord c; c.root = (res - 1000) / 64; c.type = (res - 1000) % 64; c.bass = -1;
            proc.edit("Correct the chord", [ats, c] (Doc& d) {
                const std::vector<ChordSpan> before = d.song.chords;
                for (const double at : ats) {
                    if (d.song.fromMarkers) { for (auto& x : d.song.chords) if (std::abs(x.start - at) < 1e-6) x.chord = c; }
                    d.song.chordEdits[std::lround(at * 1000)] = c;
                }
                analyse(d.song);
                for (const double at : ats) if (const ChordSpan* x = d.song.chordAt(at + 1e-3)) { fitNotesToChords(d.song, before, x->start, x->end); fitEditsToChords(d.plan, d.song, before, x->start, x->end); }   // 1.72.1: your notes too (1.84.5: your close-up bars too)
                analyse(d.song);
            });
        });
    }
    void reworkInSonotation() {
        const auto& d = proc.doc();
        auto dir = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta"); dir.createDirectory();
        auto f = dir.getNonexistentChildFile(juce::File::createLegalFileName(s8(d.song.title)) + " bars " + juce::String(ed.selFrom + 1) + "-" + juce::String(ed.selTo) + " - for Sonotation", ".mid");
        // your lines, for these bars
        std::vector<orch::Part> parts;
        const double spb = 60.0 / d.song.bpm, t0 = d.song.barStart(ed.selFrom), t1 = d.song.barStart(ed.selTo);
        for (auto& l : d.song.lines) {
            orch::Part p; p.name = l.name;
            for (auto& n : l.notes) if (n.start >= t0 - 1e-6 && n.start < t1 - 1e-6) { orch::Note o; o.start = (n.start - t0) * spb; o.end = (n.start + n.len - t0) * spb; o.pitch = n.pitch; o.velocity = n.vel; o.amplitude = n.vel / 127.0f; p.notes.push_back(o); }
            if (!p.notes.empty()) parts.push_back(p);
        }
        orch::MidiWriteSettings ms; ms.tempoBpm = d.song.bpm; ms.timeSigNum = d.song.num; ms.timeSigDen = d.song.den;
        try { orch::writeMidi(f.getFullPathName().toStdString(), parts, ms); }   // 1.84.1: a file that can't be written is said, not a crash
        catch (...) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; }
        if (!audit::on) f.revealToUser();
        ed.toast("Saved these bars for Sonotation (Music > Batuta). In Sonotation press IMPORT, rework them, then SEND TO BATUTA.", 9);
    }
    int currentIdea(int bar) const {
        const auto& p = proc.doc().plan;
        auto it = p.barIdea.find(bar);
        if (it != p.barIdea.end()) return it->second;
        const int si = sectionAt(p, bar);
        return si >= 0 ? p.sections[(size_t) si].idea : 0;
    }
    std::vector<int> suggestIdeas(int a, int b) const {
        // how busy these bars are -> ideas with a matching energy, from different families
        const auto& s = proc.doc().song;
        int notes = 0; const double t0 = s.barStart(a), t1 = s.barStart(b);
        for (auto& l : s.lines) if (l.on) for (auto& n : l.notes) notes += n.start >= t0 && n.start < t1 ? 1 : 0;
        const float busy = juce::jlimit(0.0f, 1.0f, (float) (notes / std::max(1.0, t1 - t0)) / 6.0f);
        std::vector<std::pair<float, int>> ranked;
        const int n = ideaCount(proc.doc().plan);
        for (int i = 0; i < n; ++i) ranked.push_back({std::abs(ideaAt(proc.doc().plan, i).energy - (0.3f + 0.6f * busy)) + (i % 7) * 0.003f, i});
        std::sort(ranked.begin(), ranked.end());
        std::vector<int> out; std::set<std::string> fams;
        const int now = currentIdea(a);
        out.push_back(now); fams.insert(ideaAt(proc.doc().plan, now).family);
        for (auto& [score, i] : ranked) {
            if ((int) out.size() >= 6) break;
            if (i == now || fams.count(ideaAt(proc.doc().plan, i).family)) continue;
            out.push_back(i); fams.insert(ideaAt(proc.doc().plan, i).family);
        }
        return out;
    }
    void applyIdea(int idea) {
        const int a = ed.selFrom, b = ed.selTo;
        std::vector<int> secs; for (int x = a; x < b; ++x) { const int si = sectionAt(proc.doc().plan, x); if (si >= 0 && std::find(secs.begin(), secs.end(), si) == secs.end()) secs.push_back(si); }
        ed.chooseIdeaAsking(secs, idea, [this, idea] { applyIdeaNow(idea); });   // 1.84.6: Replace or Add on top, as in Ideas
    }
    void applyIdeaNow(int idea) {
        const int a = ed.selFrom, b = ed.selTo;
        const auto name = s8(ideaAt(proc.doc().plan, idea).name);
        proc.edit("Idea " + name, [=] (Doc& d) {
            if (ideaOnBars(d, a, b, idea, ideaKind(ideaAt(d.plan, idea)) >= 2)) return;   // 1.58: a whole section takes it, a few bars become A.1, new bars a new section
            const int si = sectionAt(d.plan, a);
            if (si >= 0 && ideaKind(ideaAt(d.plan, idea)) >= 2) chooseIdea(d.plan, d.plan.sections[(size_t) si], idea);   // a lead or percussion: on top of the section's idea
            else if (si >= 0 && d.plan.sections[(size_t) si].startBar == a && d.plan.sections[(size_t) si].endBar == b) {
                pickIdea(d.plan, d.plan.sections[(size_t) si], idea);   // 1.9.2: what you pick is what plays
                for (int x = a; x < b; ++x) d.plan.barIdea.erase(x);
            } else for (int x = a; x < b; ++x) d.plan.barIdea[x] = idea;
        });
        ed.checkClashes();
        ed.toast(name + U8(" on ") + ed.selectionText().fromFirstOccurrenceOf(U8("\xc2\xb7 "), false, false).upToFirstOccurrenceOf(U8(" \xc2\xb7"), false, false).toLowerCase() + U8(". Cmd+Z to undo."));
        pick = -1;
    }
};

std::unique_ptr<View> makeSketch(BatutaEditor& e) { return std::make_unique<SketchView>(e); }
