// The close-up window: one bar (or 2 or 4) of one instrument. Edit its notes,
// choose the articulation note by note, its velocities and its mod wheel, give
// it a shape in one click, hear it alone or with the orchestra. "Keep my edit"
// saves it into the song: it stays even when you later change the idea, the
// colour or the section. "Batuta's version" gives the bars back to Batuta.
#include "Editor.h"
#include "ShapeEdit.h"
#include "ZoomPill.h"
#include <map>
#include <set>

using namespace look;
using namespace bt;

namespace {
struct Ref { int bar = -1, idx = -1; bool operator==(const Ref& o) const { return bar == o.bar && idx == o.idx; } };
}

class CloseUp : public Overlay, private juce::Timer {
public:
    void openInScore(juce::Rectangle<float> area);   // 1.82
    CloseUp(BatutaEditor& e, int p, int b) : Overlay(e), proc(e.proc), part_(p), bar0(b), shapes(e.proc) {
        card = {60, 84, 1160, 586};   // 1.70: as the mockup (over the page; the top and bottom bars stay)
        shapes.xOf = [this] (double x) { return xOf(x); };
        shapes.beatAt = [this] (float x) { return beatAt(x); };
        shapes.showMenu = [this] (juce::PopupMenu& m, juce::Rectangle<float> r, std::function<void(int)> f) { ed.showMenu(m, r, std::move(f)); };
        shapes.toast = [this] (const juce::String& t) { ed.toast(t, 5); };
        shapes.arrangement = [this] () -> const Arrangement& { return draftArr; };
        shapes.changed = [this] { unkept = true; recompute(false); };
        showSectionOf(b);   // 1.59: the whole idea (its section), zoom in and out on it
        recompute(true);
        setWantsKeyboardFocus(false);
        startTimerHz(25);
        // 1.3: Sonotation's zoom, on the roll: time along the bottom, pitch down the right side
        hZoom.setTooltip("Zoom in time (Cmd + scroll, pinch)"); vZoom.setTooltip("Zoom in pitch (Option + scroll)");
        hZoom.onChange = [this] (float v) { const double closest = 1.0 / (16.0 * std::max(1, span)); const double want = zoomShown(v, 1.0, closest); zoomTime(want / std::max(1e-9, vz1 - vz0), (v0() + v1()) / 2); };
        vZoom.onChange = [this] (float v) { const int rows = (int) std::lround(zoomShown(v, 96.0, 12.0)); zoomPitch((float) rows / (float) std::max(1, hi - lo + 1), (lo + hi) / 2); };
        addAndMakeVisible(hZoom); addAndMakeVisible(vZoom);
    }
    ~CloseUp() override { proc.stopAudition(); }

    // ---------------------------------------------------------------- layout
    // 1.83: rowMode: opened in its row of the score (its tools in the right panel): the notes, then the lanes, nothing else
    bool rowMode = false;
    float RX() const { return rowMode ? card.getX() + 122 : card.getX() + 75; }
    float RW() const { return rowMode ? card.getWidth() - 122 - 12 : card.getWidth() - 100; }
    float rowLanesH() const { return 8 + 24 + 8 + 56 + 8 + (pianoLaneC() ? 70.0f : 110.0f) + (pianoLane() ? 30.0f : 0.0f) + 8; }   // 1.83.2: taller, to draw in
    juce::Rectangle<float> roll() const { if (rowMode) return {RX(), card.getY() + 34, RW(), std::max(70.0f, card.getHeight() - 34 - rowLanesH())}; return {RX(), card.getY() + 119, RW(), 230}; }
    juce::Rectangle<float> artLane() const { return {RX(), roll().getBottom() + (rowMode ? 8.0f : 10.0f), RW(), rowMode ? 24.0f : 26.0f}; }
    juce::Rectangle<float> velLane() const { return {RX(), artLane().getBottom() + (rowMode ? 8.0f : 10.0f), RW(), 56.0f}; }
    juce::Rectangle<float> modLane() const { return {RX(), velLane().getBottom() + (rowMode ? 8.0f : 10.0f), RW(), pianoLaneC() ? (rowMode ? 70.0f : 46.0f) : (rowMode ? 110.0f : 74.0f)}; }
    void setScoreArea(juce::Rectangle<float> row, juce::Rectangle<float> panel) override { card = row; panelR = panel; rowMode = true; repaint(); }
    void closeKeeping() override { closeAsked(); }   // 1.83.2: folding the row keeps your edits
    int scorePart() const override { return rowMode ? part_ : -1; }
    bool pianoLaneC() const { return !percLane() && isPiano(part_); }
    // 1.83.2: in its row the close-up is on the Podium's paper: cream, ink, the same colours as the score
    juce::Colour cW(float a) const { return rowMode ? juce::Colour(0xff2A1A0E).withAlpha(std::min(1.0f, a * 1.5f)) : juce::Colours::white.withAlpha(a); }
    juce::Colour cF(float a) const { return rowMode ? juce::Colour(0xff2A1A0E).withAlpha(std::min(1.0f, a * 1.1f)) : juce::Colour(0xffFAD9BB).withAlpha(a); }
    juce::Colour cK(float a) const { return rowMode ? juce::Colour(0xff2A1A0E).withAlpha(a * 0.22f) : juce::Colours::black.withAlpha(a); }
    juce::Colour cB() const { return rowMode ? juce::Colour(0xff6E6258) : juce::Colour(0xffB5A79A); }
    juce::Colour cT() const { return rowMode ? juce::Colour(0xff2A1A0E) : text; }
    // 1.70: a lane's well and its name, as the mockup
    void laneWell(juce::Graphics& g, juce::Rectangle<float> r) { g.setColour(rowMode ? juce::Colour(0xffE9DFCF) : juce::Colour(13, 8, 5)); g.fillRoundedRectangle(r, 6); g.setColour(cF(0.06f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1); }
    void laneName(juce::Graphics& g, const juce::String& t, float y, const juce::String& t2 = {}) {
        g.setColour(cB()); g.setFont(zetta(7, false, 0.1f)); tDrawFittedText(g, t, juce::Rectangle<float>(card.getX() + 10, y - 1, 65, 13).toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);
        if (t2.isNotEmpty()) tDrawFittedText(g, t2, juce::Rectangle<float>(card.getX() + 10, y + 12.5f, 65, 13).toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);
    }
    juce::Rectangle<float> shapeStrip() const { auto M = modLane(); return {M.getX(), M.getY() + 4, M.getWidth(), 16}; }
    // 1.39: the curve lives below the shapes strip (before, its top fifth sat under the strip: you couldn't draw there,
    // and a click up there picked the shapes instead)
    juce::Rectangle<float> curveArea() const { auto M = modLane(); return M.withTrimmedTop(24); }
    bool pianoLane() const { return !percLane() && isPiano(part_); }
    juce::Rectangle<float> pedalLane() const { return {RX(), modLane().getBottom() + 6, RW(), 22}; }   // 1.29: the sustain pedal (pianos)
    double t0() const { return song().barStart(bar0); }
    double t1() const { return song().barStart(std::min(song().bars, bar0 + span)); }
    // the part of the bars you see: zoom in with Cmd+scroll or a pinch, and the - + buttons
    // 1.69.15: a section's close-up shows the first bar after it too: a note of yours can ring on into the next section
    int tail = 0;
    double tEnd() const { return song().barStart(std::min(song().bars, bar0 + span + tail)); }
    double v0() const { return t0() + (tEnd() - t0()) * vz0; }
    double v1() const { return t0() + (tEnd() - t0()) * vz1; }
    float xOf(double beat) const { return RX() + (float) ((beat - v0()) / std::max(1e-6, v1() - v0())) * RW(); }
    double beatAt(float x) const { return v0() + (x - RX()) / RW() * (v1() - v0()); }
    bool busyAt(juce::Point<float> p) const override { return roll().expanded(0, 4).contains(p) || velLane().contains(p) || modLane().contains(p) || (pianoLane() && pedalLane().contains(p)); }
    // 1.16: the drums are a step sequencer: one row per sound (bass drum, snare, cymbals, toms...), one cell per step
    // 1.17: each row is one sound of THIS instrument as Backstage plays it: the toms' high, mid and low (on the keys you
    // chose), a library's articulations when each has its own key (hit, accent, edge, flam, roll...), the timpani's notes
    static Art hitOf(Art a) { return a == Art::Auto ? Art::Hit : a; }
    int rowOf(const ENote& n) const {
        if (rowsByArt) { const Art a = hitOf(n.art); for (size_t i = 0; i < drows.size(); ++i) if (drows[i].art == a) return (int) i; for (size_t i = 0; i < drows.size(); ++i) if (drows[i].art == Art::Hit) return (int) i; return drows.empty() ? -1 : 0; }
        for (size_t i = 0; i < drows.size(); ++i) if (drows[i].pitch == n.pitch) return (int) i;
        return -1;
    }
    int rowAt(float y) const { return drows.empty() ? -1 : juce::jlimit(0, (int) drows.size() - 1, (int) std::floor((y - roll().getY()) / rowH())); }
    float yRow(int i) const { return roll().getY() + (float) std::max(0, i) * rowH(); }
    float yNote(const ENote& n) const { return drum ? yRow(rowOf(n)) : yOf(n.pitch); }
    float yOf(int pitch) const { auto r = roll(); if (drum) { for (size_t i = 0; i < drows.size(); ++i) if (drows[i].pitch == pitch) return yRow((int) i); return r.getY(); } return r.getY() + (float) (hi - pitch) * rowH(); }
    float rowH() const { return drum ? roll().getHeight() / (float) std::max<size_t>(1, drows.size()) : roll().getHeight() / (float) (hi - lo + 1); }
    int pitchAt(float y) const {
        if (drum) { const int i = rowAt(y); return i < 0 ? 36 : drows[(size_t) i].pitch; }
        return juce::jlimit(lo, hi, hi - (int) std::floor((y - roll().getY()) / rowH()));
    }
    double stepLen() const { return snap > 0 ? snap : 0.25; }
    const Song& song() const { return proc.doc().song; }

    // ---------------------------------------------------------------- paint
    void paint(juce::Graphics& g) override {
        hits.clear();
        if (rowMode) {   // 1.83.2: the Podium's paper, a hairline around it
            g.setColour(juce::Colour(0xffF2EADD)); g.fillRoundedRectangle(card, 8);
            g.setColour(juce::Colour(0xff2A1A0E).withAlpha(0.16f)); g.drawRoundedRectangle(card.reduced(0.5f), 8, 1);
        } else drawCard(g);
        const auto& s = song();
        const auto pc = laneColour();
        const float L = card.getX() + 18;
        float y = card.getY();
        if (rowMode) {   // 1.83: in its row: the notes and the lanes; the tools are in the panel
            {   // 1.83.2: the zoom faders, as always
                auto R = roll();
                hZoom.setBounds((int) (R.getRight() - 172), (int) (R.getBottom() - 30), 160, 20);
                vZoom.setBounds((int) (R.getRight() - 30), (int) (R.getY() + 12), 20, (int) std::min(140.0f, R.getHeight() - 50));
                hZoom.setValue(zoomValue(vz1 - vz0, 1.0, 1.0 / (16.0 * std::max(1, span))));
                vZoom.setValue(zoomValue((double) (hi - lo + 1), 96.0, 12.0));
                hZoom.setVisible(true); vZoom.setVisible(!drum);
            }
            paintRoll(g); paintArtLane(g); paintVelocity(g);
            if (!percLane()) paintMod(g);
            if (pianoLane()) paintPedal(g);
            paintRowHead(g); paintPanel(g);
            if (modLast > -2 && !percLane()) {   // 1.83.2: the value you're drawing, 0 to 127
                const auto M = modLane(); const int v = juce::roundToInt(juce::jlimit(0.0f, 1.0f, modLastV) * 127);
                auto tag = juce::Rectangle<float>(juce::jlimit(M.getX(), M.getRight() - 52, mouse.x + 10), juce::jlimit(M.getY(), M.getBottom() - 18, mouse.y - 22), 46, 18);
                g.setColour(juce::Colour(0xff2A1A0E)); g.fillRoundedRectangle(tag, 4);
                g.setColour(juce::Colour(0xffF2EADD)); g.setFont(mono(10.0f)); tDrawText(g, juce::String(v), tag, juce::Justification::centred);
            }
            return;
        }
        // ---- header (1.70: as the mockup: its family's light, a kicker, the name, the bars between < and >)
        ellipseLight(g, card.reduced(1), 12, card.getX() + card.getWidth() * 0.2f, card.getY(), card.getWidth() * 0.6f, 110, pc.withAlpha(0.3f));
        const ChordSpan* ch = s.chordAt(t0());
        const int si = sectionAt(proc.doc().plan, bar0);
        {
            static const char* famN[] = {"STRINGS", "WOODWINDS", "BRASS", "KEYS & HARP", "PERCUSSION"};
            const Family fm = part(proxy()).family;
            const juce::String fam = percLane() ? juce::String("PERCUSSION") : juce::String(fm == Family::Strings ? famN[0] : fm == Family::Woodwind ? famN[1] : fm == Family::Brass ? famN[2] : fm == Family::Keys ? famN[3] : famN[4]);
            juce::String k = fam + U8(" \xc2\xb7 CLOSE-UP");
            if (si >= 0 && si < (int) proc.doc().plan.sections.size()) k << U8(" \xc2\xb7 ") << s8(proc.doc().plan.sections[(size_t) si].name).toUpperCase();
            g.setColour(pc); g.setFont(zetta(7, false, 0.22f)); tDrawText(g, k, juce::Rectangle<float>(L, y + 15, 500, 9), juce::Justification::centredLeft, true);
        }
        const float nw = textWidth(ui(20.0f, Weight::Semibold), laneName());
        auto pr = juce::Rectangle<float>(L, y + 28, nw + 18, 28);
        g.setColour(text); g.setFont(ui(20.0f, Weight::Semibold)); tDrawText(g, laneName(), pr.withWidth(nw + 2).withY(y + 30).withHeight(24), juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(12.0f)); tDrawText(g, U8("\xe2\x96\xbe"), juce::Rectangle<float>(pr.getX() + nw + 8, y + 34, 10, 15), juce::Justification::centredLeft);
        hit(pr, [this, pr] { partMenu(pr); }, "Another instrument, same bars");
        juce::String it = (span == 1 ? "Bar " + juce::String(bar0 + 1) : "Bars " + juce::String(bar0 + 1) + U8("\xe2\x80\x93") + juce::String(std::min(s.bars, bar0 + span)));
        if (ch) it << U8(" \xc2\xb7 ") << s8(ch->name);
        if (si >= 0 && si < (int) proc.doc().plan.sections.size()) it << U8(" \xc2\xb7 ") << s8(proc.doc().plan.sections[(size_t) si].name);
        auto prev = juce::Rectangle<float>(pr.getRight() + 6, y + 28, 28.6f, 28);
        auto info = juce::Rectangle<float>(prev.getRight() + 10, y + 28, textWidth(mono(9.5f), it) + 24, 28);
        auto next = juce::Rectangle<float>(info.getRight() + 10, y + 28, 28.6f, 28);
        chip(g, prev, U8("\xe2\x80\xb9"), ChipStyle::Off, hov(prev), 7, 10); chip(g, next, U8("\xe2\x80\xba"), ChipStyle::Off, hov(next), 7, 10);
        hit(prev, [this] { goSection(-1); }, "The section before"); hit(next, [this] { goSection(1); }, "The section after");
        if (splitHere()) {   // 1.71.3: the instrument, or its second track
            const juce::String n1 = laneName(), n2 = laneName() + " 2";
            const float w1 = textWidth(ui(11.5f, Weight::Medium), n1) + 26, w2 = textWidth(ui(11.5f, Weight::Medium), n2) + 26;
            auto a = juce::Rectangle<float>(next.getRight() + 18, y + 28, w1, 28), b2 = juce::Rectangle<float>(a.getRight() + 4, y + 28, w2, 28);
            chip(g, a, n1, second_ ? ChipStyle::Off : ChipStyle::On, hov(a), 7, 8);
            chip(g, b2, n2, second_ ? ChipStyle::On : ChipStyle::Off, hov(b2), 7, 8);
            hit(a, [this] { setSecond(false); }, n1 + U8(": its own part (the rhythm, where it has both). Your edits here are only its"));
            hit(b2, [this] { setSecond(true); }, n2 + U8(": its second track, the tune where ") + n1 + U8(" keeps the rhythm (it plays only there). Your edits here are only its"));
        }
        g.setColour(juce::Colours::white.withAlpha(0.035f)); g.fillRoundedRectangle(info, 7);
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.16f)); g.drawRoundedRectangle(info.reduced(0.5f), 7, 1);
        g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(mono(9.5f)); tDrawText(g, it, info, juce::Justification::centred, true);
        {
            auto R = roll();
            hZoom.setBounds((int) (R.getRight() - 172), (int) (R.getBottom() - 30), 160, 20);
            vZoom.setBounds((int) (R.getRight() - 30), (int) (R.getY() + 12), 20, 140);
            hZoom.setValue(zoomValue(vz1 - vz0, 1.0, 1.0 / (16.0 * std::max(1, span))));
            vZoom.setValue(zoomValue((double) (hi - lo + 1), 96.0, 12.0));
            vZoom.setVisible(!drum);
        }
        {   // the right of the header: hear it, solo, loop, fit, close
            const bool hearing = proc.auditioning() && proc.previewing();
            auto x = juce::Rectangle<float>(card.getRight() - 14 - 30, y + 19, 30, 28);
            auto fit = juce::Rectangle<float>(x.getX() - 6 - 37.9f, y + 19, 37.9f, 28);
            auto lp = juce::Rectangle<float>(fit.getX() - 6 - 52.5f, y + 19, 52.5f, 28);
            auto so = juce::Rectangle<float>(lp.getX() - 6 - 49, y + 19, 49, 28);
            auto hr = juce::Rectangle<float>(so.getX() - 6 - 76.5f, y + 19, 76.5f, 28);
            chip(g, hr, hearing ? juce::String("Stop") : U8("\xe2\x96\xb6 Hear it"), ChipStyle::On, hov(hr), 7, 8);
            hit(hr, [this] { hear(); }, "Hear these bars with your changes (Space)");
            chip(g, so, "Solo", solo ? ChipStyle::Cyan : ChipStyle::Off, hov(so), 7, 7.5f);
            hit(so, [this] { solo = !solo; if (proc.auditioning()) hear(true); }, "Solo: only this instrument (off: with the whole orchestra)");
            chip(g, lp, "Loop", loop ? ChipStyle::Cyan : ChipStyle::Off, hov(lp), 7, 7.5f);
            hit(lp, [this] { loop = !loop; if (proc.auditioning()) hear(true); }, "Hear these bars round and round");
            chip(g, fit, "Fit", ChipStyle::Off, hov(fit), 7, 7.5f);
            hit(fit, [this] { vz0 = 0; vz1 = 1; recompute(true); }, "Show all the bars and all the notes again");
            chip(g, x, U8("\xe2\x9c\x95"), ChipStyle::Off, hov(x), 7, 12); hit(x, [this] { closeAsked(); }, "Close (Esc)");
        }
        y += 73;
        // ---- tools
        const int nTools = drum ? 3 : 4;   // 1.18: ARTIC., the articulation brush (not on the drums: their rows are the sounds)
        const char* tn[4] = {"Select", "Pencil", "Erase", "Articulation"};
        const float tw[4] = {58.4f, 56.4f, 53.8f, 86.5f};
        float toolsW = 8; for (int i = 0; i < nTools; ++i) toolsW += tw[i] + (i ? 2.0f : 0.0f);
        auto tools = juce::Rectangle<float>(L, y, toolsW, 32);
        g.setColour(juce::Colours::black.withAlpha(0.4f)); g.fillRoundedRectangle(tools, 9);
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.1f)); g.drawRoundedRectangle(tools.reduced(0.5f), 9, 1);
        if (drum && tool == 3) tool = 0;
        { float tx = tools.getX() + 4;
          for (int i = 0; i < nTools; ++i) {
            auto r = juce::Rectangle<float>(tx, tools.getY() + 4, tw[i], 24); tx += tw[i] + 2;
            chip(g, r, tn[i], tool == i ? ChipStyle::On : ChipStyle::Ghost, hov(r), 6, 7.0f);
            hit(r, [this, i] { tool = i; }, i == 0 ? "Select and move notes (V)" : i == 1 ? "Draw notes (P)" : i == 2 ? "Erase notes (E)" : "Paint articulations on notes (A): pick one below the notes, then click or drag across notes, or drag a box around them");
          } }
        {   // 1.70: QUANTIZE and the grid in one menu (as the mockup)
            const juce::String gridT = snap >= 1 ? "1/4" : snap >= 0.5 ? "1/8" : snap >= 0.25 ? "1/16" : "off";
            const juce::String qt = "Quantize " + gridT + U8(" \xe2\x96\xbe");
            auto q = juce::Rectangle<float>(tools.getRight() + 8, y + 2, textWidth(ui(12.0f), qt) + 22, 28);
            chip(g, q, qt, ChipStyle::Off, hov(q), 7, 7.5f);
            hit(q, [this, q] {
                juce::PopupMenu m;
                m.addItem(1, "Quantize now: the notes you picked (none picked: every note you see)   Q");
                m.addItem(2, "Find the rhythm: Batuta works out the 8ths, 16ths and triplets you played");
                m.addSeparator(); m.addSectionHeader("The grid (the pencil and the moves snap to it)");
                m.addItem(11, "1/4", true, snap >= 1); m.addItem(12, "1/8", true, snap >= 0.5 && snap < 1); m.addItem(13, "1/16", true, snap >= 0.25 && snap < 0.5); m.addItem(14, "Off", true, snap <= 0);
                ed.showMenu(m, q, [this] (int r) { if (r == 1) quantizeSel(); else if (r == 2) findRhythmSel(); else if (r >= 11 && r <= 14) { snap = r == 11 ? 1.0 : r == 12 ? 0.5 : r == 13 ? 0.25 : 0.0; } repaint(); });
            }, "Quantize the notes, or set the grid");
            // the whole section plays this bar's pattern, following its chords
            const bool has = !percLane() && si >= 0 && si < (int) proc.doc().plan.sections.size() && !proc.doc().plan.sections[(size_t) si].pattern[(size_t) part_].empty();
            const juce::String pt = has ? juce::String("Update the section") : juce::String("Whole section");
            auto ws = juce::Rectangle<float>(q.getRight() + 8, y + 2, textWidth(ui(12.0f), pt) + 26, 28);
            chip(g, ws, pt, has ? ChipStyle::Cyan : ChipStyle::Off, hov(ws), 7, 7);
            hit(ws, [this] { usePattern(); }, "This bar becomes the pattern for the whole section: every bar plays it on its own chord");
            if (has) {
                auto xr = juce::Rectangle<float>(ws.getRight() + 6, y + 2, 28, 28);
                chip(g, xr, U8("\xc3\x97"), ChipStyle::Off, hov(xr), 7, 11);
                hit(xr, [this] { dropPattern(); }, "Back to the idea's own figure in this section");
            }
        }
        {   // the right: keys, why, write
            auto wr = juce::Rectangle<float>(card.getRight() - 14 - 63.2f, y + 2, 63.2f, 28);
            auto kk = juce::Rectangle<float>(wr.getX() - 6 - 51.4f, y + 2, 51.4f, 28);
            chip(g, wr, U8("Write \xe2\x96\xbe"), ChipStyle::Off, hov(wr), 7, 7.5f);
            hit(wr, [this, wr] { writeMenu(wr); }, "Write a run, an arpeggio, a slide, a trill or a tremolo over the notes you picked (or the last beat you see)");
            chip(g, kk, "Keys", ChipStyle::Off, hov(kk), 7, 8);   // 1.16: the shortcuts, as in the score
            hit(kk, [this, kk] { keysMenu(kk); }, "The keyboard shortcuts (the same as the score's)");
            if (dirty()) { g.setColour(juce::Colour(0xffE8B66B)); g.setFont(ui(10.5f)); tDrawText(g, U8("\xe2\x97\x8f not kept yet"), juce::Rectangle<float>(kk.getX() - 130, y + 2, 122, 28), juce::Justification::centredRight); }
            else if (pinnedHere()) { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(10.5f)); tDrawText(g, U8("\xe2\x97\x86 kept"), juce::Rectangle<float>(kk.getX() - 130, y + 2, 122, 28), juce::Justification::centredRight); }
        }

        paintRoll(g);
        paintArtLane(g);
        paintVelocity(g);
        if (!percLane()) paintMod(g);   // 1.23: the percussion section: its hits' velocities (no mod wheel)
        if (pianoLane()) paintPedal(g);   // 1.29
        // ---- footer: shapes and keeping
        const float fy = card.getBottom() - 49;   // 1.70: as the mockup: the shapes as words in one switch, then Batuta's version and Keep
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(zetta(7, false, 0.1f)); tDrawText(g, "SHAPE", juce::Rectangle<float>(L, fy + 11.5f, 52, 9), juce::Justification::centredLeft);
        const Shape kinds[7] = {Shape::Auto, Shape::Swell, Shape::Cresc, Shape::Dim, Shape::FpCresc, Shape::Sfz, Shape::Flat};
        const char* kn[7] = {"Auto", "Swell", "Crescendo", "Diminuendo", "fp", "sfz", "Flat"};
        const float kw[7] = {49.5f, 52.1f, 83.9f, 89.8f, 34.2f, 40.0f, 42.7f};
        const Shape cur = shapeInView();
        {
            float segW = 8; for (int i = 0; i < 7; ++i) segW += kw[i] + (i ? 2.0f : 0.0f);
            auto seg = juce::Rectangle<float>(RX() + 3, fy, segW, 32);
            g.setColour(juce::Colours::black.withAlpha(0.4f)); g.fillRoundedRectangle(seg, 9);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.1f)); g.drawRoundedRectangle(seg.reduced(0.5f), 9, 1);
        }
        float sx = RX() + 7;
        for (int i = 0; i < 7; ++i) {
            auto r = juce::Rectangle<float>(sx, fy + 4, kw[i], 24);
            const bool on = cur == kinds[i];
            if (on) { g.setColour(juce::Colour(0xffE9DFD2)); g.fillRoundedRectangle(r, 6); }
            else if (hov(r)) { g.setColour(juce::Colours::white.withAlpha(0.06f)); g.fillRoundedRectangle(r, 6); }
            const bool mark = kinds[i] == Shape::FpCresc || kinds[i] == Shape::Sfz;
            g.setColour(on ? juce::Colour(0xff1A0F0A) : juce::Colour(0xffB5A79A));
            g.setFont(mark ? ui(12.0f, Weight::Semibold).italicised() : ui(12.0f, on ? Weight::Semibold : Weight::Regular));
            tDrawText(g, kn[i], r, juce::Justification::centred);
            const Shape k = kinds[i];
            shapeChipR[(size_t) i] = r; shapeChipK[(size_t) i] = k;   // 1.52: pressed here, a click or a drag (mouseDown sees it first)
            juce::ignoreUnused(k);
            sx += kw[i] + 2;
        }
        if (chipDragging) {   // 1.52: the shape you carry, and the bar it would land on
            const double b = beatAt(mouse.x);
            if (b >= t0() && b < t1() && mouse.y < fy - 8) {
                const int bar = song().barAt(b + 1e-6);
                auto zone = juce::Rectangle<float>(xOf(song().barStart(bar)), roll().getY(), xOf(song().barStart(bar + 1)) - xOf(song().barStart(bar)), modLane().getBottom() - roll().getY());
                g.setColour(juce::Colour(0xff8FEBFF).withAlpha(0.10f)); g.fillRect(zone);
                g.setColour(juce::Colour(0xff8FEBFF).withAlpha(0.6f)); g.drawRect(zone, 1.0f);
            }
            auto gr = juce::Rectangle<float>(58, 36).withCentre(mouse);
            g.setColour(juce::Colour(0xff21170D).withAlpha(0.9f)); g.fillRoundedRectangle(gr, 4);
            g.setColour(juce::Colour(0xff8FEBFF)); g.drawRoundedRectangle(gr, 4, 1.2f);
            if (chipK == Shape::Auto || chipK == Shape::Flat) { g.setFont(ui(12.5f, Weight::Medium)); tDrawText(g, chipK == Shape::Auto ? "Auto" : "Flat", gr, juce::Justification::centred); }
            else { juce::Graphics::ScopedSaveState ss(g); shapeMarkDraw(g, gr.reduced(12, 9), chipK, true); }
        }
        auto keep = juce::Rectangle<float>(card.getRight() - 14 - 99.3f, fy + 2, 99.3f, 28), bv = juce::Rectangle<float>(keep.getX() - 6 - 115.2f, fy + 2, 115.2f, 28);
        if (autoKeep) {   // 1.82: in the score your edits are kept as you make them: Back to Batuta's, and Done
            bv = juce::Rectangle<float>(keep.getX() - 6 - 125.0f, fy + 2, 125.0f, 28);
            chip(g, bv, U8("Back to Batuta\xe2\x80\x99s"), ChipStyle::Off, hov(bv), 7, 8); hit(bv, [this] { batutasVersion(); }, "Give these bars back to Batuta: your notes, shape and mod wheel here are removed (Cmd+Z undoes)");
            chip(g, keep, "Done", ChipStyle::On, hov(keep), 7, 8.5f); hit(keep, [this] { closeAsked(); }, "Back to the score (your edits are kept)");
        } else {
        chip(g, bv, "Batuta's version", ChipStyle::Off, hov(bv), 7, 8); hit(bv, [this] { batutasVersion(); }, "Give these bars back to Batuta: your notes, shape and mod wheel here are removed");
        chip(g, keep, "Keep my edit", ChipStyle::On, hov(keep), 7, 8.5f); hit(keep, [this] { keepEdit(); }, "Save your changes into the song (they stay when the idea changes)");
        }
        if (why && whyText.isNotEmpty()) {   // the one line, by the note you clicked
            juce::AttributedString as; as.append(U8("Why this note?\n"), ui(12.0f, Weight::Semibold), juce::Colour(0xffE8B66B)); as.append(whyText, ui(12.0f), juce::Colour(0xffE9DFD2));
            as.setWordWrap(juce::AttributedString::byWord);
            juce::TextLayout tl; tl.createLayout(as, 380);
            auto b = juce::Rectangle<float>(whyAt.x + 14, whyAt.y - 10, 404, tl.getHeight() + 24);
            if (b.getRight() > card.getRight() - 10) b.setX(whyAt.x - 418);
            b.setY(juce::jlimit(card.getY() + 60, card.getBottom() - b.getHeight() - 70, b.getY()));
            juce::DropShadow(juce::Colours::black.withAlpha(0.6f), 20, {0, 8}).drawForRectangle(g, b.toNearestInt());
            g.setColour(juce::Colour(0xff1A110B)); g.fillRoundedRectangle(b, 8);
            g.setColour(juce::Colour(0xffE8B66B).withAlpha(0.6f)); g.drawRoundedRectangle(b.reduced(0.5f), 8, 1.0f);
            tl.draw(g, b.reduced(12, 12));
        } else if (why) { g.setColour(juce::Colour(0xffE8B66B)); g.setFont(ui(12, Weight::Medium)); tDrawText(g, "Click a note: why Batuta wrote it", roll().reduced(12, 8), juce::Justification::topRight); }
    }
    // ---------------------------------------------------------------- 1.83: in its row of the score
    void paperChip(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t) {   // 1.83.2: a button on the paper, as the score's
        g.setColour(juce::Colour(0xff2A1A0E).withAlpha(hov(r) ? 0.10f : 0.04f)); g.fillRoundedRectangle(r, 6);
        g.setColour(juce::Colour(0xff2A1A0E).withAlpha(0.28f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1);
        g.setColour(juce::Colour(0xff2A1A0E)); g.setFont(ui(13.0f)); tDrawText(g, t, r, juce::Justification::centred);
    }
    void paintRowHead(juce::Graphics& g) {
        const auto& s = song();
        const auto pc = laneColour();
        g.setColour(pc); g.fillRoundedRectangle(card.getX() + 4, card.getY() + 6, 4, card.getHeight() - 12, 2);
        g.setColour(cT()); g.setFont(ui(16.0f, Weight::Semibold)); tDrawText(g, laneName() + (second_ ? " 2" : ""), juce::Rectangle<float>(card.getX() + 16, card.getY() + 6, 84, 22), juce::Justification::centredLeft, true);
        const int si = sectionAt(proc.doc().plan, bar0);
        juce::String it = span == 1 ? "Bar " + juce::String(bar0 + 1) : "Bars " + juce::String(bar0 + 1) + U8("\xe2\x80\x93") + juce::String(std::min(s.bars, bar0 + span));
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));   // 1.83: the section, then its bars (two lines: the note names start at 104)
        if (si >= 0 && si < (int) proc.doc().plan.sections.size()) tDrawText(g, s8(proc.doc().plan.sections[(size_t) si].name), juce::Rectangle<float>(card.getX() + 16, card.getY() + 26, 80, 14), juce::Justification::centredLeft, true);
        tDrawText(g, it.toLowerCase(), juce::Rectangle<float>(card.getX() + 16, card.getY() + 40, 80, 14), juce::Justification::centredLeft, true);
        // the section before / after, then the zoom and fold
        auto prev = juce::Rectangle<float>(card.getX() + 16, card.getY() + 60, 24, 22), next = prev.translated(28, 0);
        paperChip(g, prev, U8("\xe2\x80\xb9")); paperChip(g, next, U8("\xe2\x80\xba"));
        hit(prev, [this] { goSection(-1); }, "The section before"); hit(next, [this] { goSection(1); }, "The section after");
        auto fold = juce::Rectangle<float>(card.getRight() - 10 - 18, card.getY() + 8, 18, 18);   // 1.83.2: zoom with the faders, as always (no - Fit +). 1.83.6: a smaller X
        { const bool hv = hov(fold); g.setColour(juce::Colour(0xff2A1A0E).withAlpha(hv ? 0.10f : 0.0f)); g.fillRoundedRectangle(fold, 4);
          g.setColour(juce::Colour(0xff2A1A0E).withAlpha(hv ? 0.9f : 0.55f)); g.setFont(ui(10.5f)); tDrawText(g, U8("\xe2\x9c\x95"), fold, juce::Justification::centred); } hit(fold, [this] { closeAsked(); }, "Fold it back into the score (your edits are kept)");
        {   // its name: another instrument, same bars
            auto nmR = juce::Rectangle<float>(card.getX() + 16, card.getY() + 6, 84, 22);
            hit(nmR, [this, nmR] { partMenu(nmR); }, "Another instrument, same bars");
        }
        if (dirty()) { g.setColour(acc(0xffE8B66B)); g.setFont(ui(10.0f)); tDrawText(g, U8("\xe2\x97\x8f saving"), juce::Rectangle<float>(fold.getX() - 96, card.getY() + 6, 90, 24), juce::Justification::centredRight); }
    }
    void quantMenu(juce::Rectangle<float> q) {
        juce::PopupMenu m;
        // 1.83.6: the same grids as Sketch, Auto too (Batuta finds the rhythm you played); picking one quantizes right away
        static const std::pair<const char*, double> grids[] = {{"1/4", 1.0}, {"1/8", 0.5}, {"1/16", 0.25}, {"1/32", 0.125}, {"1/4T", 2.0 / 3}, {"1/8T", 1.0 / 3}, {"1/16T", 1.0 / 6}};
        m.addSectionHeader(selection.empty() ? "Quantize every note you see to:" : "Quantize the notes you picked to:");
        m.addItem(10, "Auto: Batuta finds the rhythm you played (8ths, 16ths, triplets)", true, quantAuto);
        for (int i = 0; i < 7; ++i) m.addItem(20 + i, grids[i].first, true, !quantAuto && std::abs(snap - grids[i].second) < 1e-6);
        m.addSeparator();
        m.addItem(1, "Again, the same grid   Q");
        m.addItem(30, "Grid off (the pencil and moves don't snap)", true, snap <= 0 && !quantAuto);
        ed.showMenu(m, q, [this] (int r) {
            if (r == 10) { quantAuto = true; findRhythmSel(); }
            else if (r >= 20 && r < 27) { quantAuto = false; snap = grids[r - 20].second; quantizeSel(); }
            else if (r == 1) { if (quantAuto) findRhythmSel(); else quantizeSel(); }
            else if (r == 30) { quantAuto = false; snap = 0; }
            repaint();
        });
    }
    // the Send to menu: the instruments in the order of Backstage (the same line, a harmony, or moved)
    void buildSendMenu(juce::PopupMenu& st) {
        auto instruments = [this] (int base) { juce::PopupMenu x; addInstrumentItems(x, base, [this] (int p) { return !isDrum(p) && p != Ti && p != part_; }); return x; };
        juce::PopupMenu h;
        st.addSubMenu("The same line to", instruments(5000));
        const char* nm[5] = {"A third above (in the key)", "A third below", "A sixth below", "An octave below", "The chord note under it (a second voice)"};
        for (int k = 1; k <= 5; ++k) h.addSubMenu(nm[k - 1], instruments(5000 + k * 1000));
        st.addSubMenu("A harmony to", h);
        st.addSubMenu("Move them to", instruments(20000));
        st.addSeparator();
        st.addItem(4999, sendFollows ? U8("\xe2\x9c\x93 They follow these notes (click: their own copy)") : U8("\xe2\x9c\x93 Their own copy (click: they follow these notes)"));
    }
    void sendMenu(juce::Rectangle<float> where) {   // 1.84.3: "Send the picked notes to...": only where to send them (it opened the articulations first)
        if (selection.empty()) { ed.toast("Pick the notes first (click them, or drag a box around them).", 3); return; }
        juce::PopupMenu st; buildSendMenu(st);
        const auto targets = selection;
        ed.showMenu(st, where, [this, targets] (int r) {
            if (r <= 0) return;
            if (r == 4999) { sendFollows = !sendFollows; return; }
            if (r >= 5000) sendTo(r, targets);
        });
    }
    void moveToOtherTrack() {   // 1.83: a doubled instrument: the picked notes go to its other track (Violin I <-> Violin I 2)
        if (!splitHere()) return;
        if (selection.empty()) { ed.toast("Pick the notes first, then move them to the other track.", 3); return; }
        pushUndo();
        std::vector<std::pair<double, ENote>> v; for (auto& r : selection) if (auto* n = note(r)) v.push_back({song().barStart(r.bar) + n->start, *n});
        removeRefs(selection); selection.clear(); unkept = true; recompute(false);
        if (autoKeep) { unkept = false; keepEdit(true); }
        second_ = !second_; artCache.clear(); flourishAt.clear(); recompute(true);
        selection = insertAbs(v); for (auto& r : selection) touchBar(r.bar);
        unkept = true; recompute(false);
        if (autoKeep) { unkept = false; keepEdit(true); }
        ed.toast(juce::String((int) v.size()) + (v.size() == 1 ? " note" : " notes") + " moved to " + laneName() + (second_ ? " 2" : "") + U8(". Cmd+Z to undo."), 4);
    }
    void paintPanel(juce::Graphics& g) {
        if (panelR.isEmpty()) return;
        auto P = panelR;
        g.setColour(juce::Colour(0xff170E09)); g.fillRoundedRectangle(P, 12);
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.10f)); g.drawRoundedRectangle(P.reduced(0.5f), 12, 1);
        const float L = P.getX() + 18, W = P.getWidth() - 36;
        float y = P.getY() + 16;
        g.setColour(laneColour()); g.setFont(zetta(9.0f, false, 0.22f)); tDrawText(g, laneName().toUpperCase() + (second_ ? " 2" : ""), juce::Rectangle<float>(L, y, W, 14), juce::Justification::centredLeft, true); y += 20;
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f)); tDrawText(g, selection.empty() ? juce::String("No notes picked") : juce::String((int) selection.size()) + (selection.size() == 1 ? " note picked" : " notes picked"), juce::Rectangle<float>(L, y, W, 14), juce::Justification::centredLeft, true); y += 24;
        auto head = [&] (const char* t) { g.setColour(juce::Colour(0xff968A7E)); g.setFont(zetta(5.5f, false, 0.16f)); tDrawText(g, t, juce::Rectangle<float>(L, y, W, 10), juce::Justification::centredLeft); y += 15; };
        auto row3 = [&] (std::initializer_list<const char*> names, std::function<void(int, juce::Rectangle<float>)> f, std::function<bool(int)> on, const char* tip) {
            const int n = (int) names.size(); const float cw = (W - 4.0f * (n - 1)) / n; int i = 0;
            for (auto* t : names) { auto r = juce::Rectangle<float>(L + i * (cw + 4), y, cw, 24); chip(g, r, t, on(i) ? ChipStyle::On : ChipStyle::Off, hov(r), 6, 7); hit(r, [f, i, r] { f(i, r); }, tip); ++i; }
            y += 29;
        };
        head("EDIT");
        if (drum) row3({"Select", "Pencil", "Erase"}, [this] (int i, auto) { tool = i; }, [this] (int i) { return tool == i; }, "Select and move (V), draw (P), erase (E)");
        else row3({"Select", "Pencil", "Erase", "Artic."}, [this] (int i, auto) { tool = i; }, [this] (int i) { return tool == i; }, "Select and move (V), draw (P), erase (E), paint articulations (A)");
        y += 4; head("WRITE");
        static const int wk[6] = {1, 2, 3, 5, 6, 7};
        row3({"Run up", "Run down", "Arpeggio"}, [this] (int i, auto r) { startFigure(wk[i], r); }, [] (int) { return false; }, "A run or an arpeggio: drag where it goes (or over the notes you picked), then pick its notes");
        row3({"Slide", "Trill", "Tremolo"}, [this] (int i, auto r) { startFigure(wk[3 + i], r); }, [] (int) { return false; }, "A slide into the next note, or a trill or tremolo on the picked notes");
        y += 4; head("NOTES");
        {
            const bool has = !percLane() && sectionAt(proc.doc().plan, bar0) >= 0 && !proc.doc().plan.sections[(size_t) std::max(0, sectionAt(proc.doc().plan, bar0))].pattern[(size_t) std::clamp(part_, 0, kParts - 1)].empty();
            const juce::String gridT = snap >= 1 ? "1/4" : snap >= 0.5 ? "1/8" : snap >= 0.25 ? "1/16" : "off";
            const float cw = (W - 4) / 2;
            auto q = juce::Rectangle<float>(L, y, cw, 24), ws = q.translated(cw + 4, 0), st = juce::Rectangle<float>(L, y + 29, W, 24);
            chip(g, q, "Quantize " + gridT, ChipStyle::Off, hov(q), 6, 7); hit(q, [this, q] { quantMenu(q); }, "Quantize the notes, or set the grid");
            chip(g, ws, has ? "Update section" : "Whole section", has ? ChipStyle::Cyan : ChipStyle::Off, hov(ws), 6, 7); hit(ws, [this] { usePattern(); }, "This bar becomes the pattern for the whole section");
            if (!percLane() && !second_) { chip(g, st, "Send the picked notes to...", ChipStyle::Off, hov(st), 6, 7); hit(st, [this, st] { sendMenu(st); }, "The picked notes to another instrument: the same line, a harmony, or moved there"); y += 29; }
            y += 29;
        }
        if (splitHere()) {
            y += 4; head("TWO TRACKS");
            row3({"Track 1", "Track 2"}, [this] (int i, auto) { setSecond(i == 1); }, [this] (int i) { return (i == 1) == second_; }, "Edit its own part (track 1) or its second track (track 2)");
            auto mv = juce::Rectangle<float>(L, y, W, 24);
            chip(g, mv, second_ ? U8("Move the picked notes to track 1") : U8("Move the picked notes to track 2"), ChipStyle::Off, hov(mv), 6, 7); hit(mv, [this] { moveToOtherTrack(); }, "The notes you picked go to the other track");
            y += 29;
        }
        if (!percLane()) {
            y += 4; head("DYNAMICS");
            row3({"Mod wheel", "Volume"}, [this] (int i, auto) { volMode = i == 1; repaint(); }, [this] (int i) { return (i == 1) == volMode; }, "What you draw in the curve lane: the mod wheel (dynamics) or the volume");
            y += 4; head("SHAPE");
            const Shape kinds[7] = {Shape::Auto, Shape::Swell, Shape::Cresc, Shape::Dim, Shape::FpCresc, Shape::Sfz, Shape::Flat};
            const char* kn[7] = {"Auto", "Swell", "Cresc.", "Dim.", "fp", "sfz", "Flat"};
            const Shape cur = shapeInView();
            for (int i = 0; i < 7; ++i) {
                const int rw = i < 4 ? 4 : 3, col = i < 4 ? i : i - 4; const float cw = (W - 4.0f * (rw - 1)) / rw;
                auto r = juce::Rectangle<float>(L + col * (cw + 4), y + (i < 4 ? 0.0f : 29.0f), cw, 24);
                chip(g, r, kn[i], cur == kinds[i] ? ChipStyle::On : ChipStyle::Off, hov(r), 6, 7);
                shapeChipR[(size_t) i] = r; shapeChipK[(size_t) i] = kinds[i];
            }
            y += 58;
        }
        y += 4; head("LISTEN");
        {
            const bool hearing = proc.auditioning() && proc.previewing();
            const float cw = (W - 8) / 3;
            auto hr = juce::Rectangle<float>(L, y, cw, 24), so = hr.translated(cw + 4, 0), lp = so.translated(cw + 4, 0);
            chip(g, hr, hearing ? juce::String("Stop") : U8("\xe2\x96\xb6 Hear it"), ChipStyle::On, hov(hr), 6, 7); hit(hr, [this] { hear(); }, "Hear these bars with your changes (Space)");
            chip(g, so, "Solo", solo ? ChipStyle::Cyan : ChipStyle::Off, hov(so), 6, 7); hit(so, [this] { solo = !solo; if (proc.auditioning()) hear(true); }, "Only this instrument (off: with the whole orchestra)");
            chip(g, lp, "Loop", loop ? ChipStyle::Cyan : ChipStyle::Off, hov(lp), 6, 7); hit(lp, [this] { loop = !loop; if (proc.auditioning()) hear(true); }, "These bars round and round");
        }
        const float half = (W - 6) / 2;
        auto bv = juce::Rectangle<float>(L, P.getBottom() - 16 - 28, half, 28), dn = bv.translated(half + 6, 0);
        chip(g, bv, U8("Batuta\xe2\x80\x99s version"), ChipStyle::Off, hov(bv), 7, 7); hit(bv, [this] { batutasVersion(); }, "Give these bars back to Batuta: your notes, shape and mod wheel here are removed");
        chip(g, dn, "Done", ChipStyle::On, hov(dn), 7, 8); hit(dn, [this] { closeAsked(); }, "Back to the score (your edits are kept)");
    }
    void keysMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader("Keys in the close-up");
        const char* k[] = {"Cmd+Z / Shift+Cmd+Z  undo / redo (here)", "Cmd+A  select all you see", "Cmd+C  copy   Cmd+X  cut", "Cmd+V  paste where the mouse is (or the playhead)",
                           "Cmd+D  duplicate (right after)", "Delete  delete", "Q  quantize (the picked notes, or all you see)", "\xe2\x86\x90 \xe2\x86\x92  nudge by a step (Shift: a beat); nothing picked: the next bars",
                           "\xe2\x86\x91 \xe2\x86\x93  a semitone (Shift: an octave); drums: the next sound", "V  select   P  pencil   E  erase   A  articulation brush", "1-9  the brush's articulations on the notes you picked; right-click a note: its articulation", "Drums: click a step, Shift+click an accent, drag to paint", "G  glue the picked steps into one note   Shift+G  cut it apart",
                           "Space  hear it", "Enter  the section's first bar", "Esc  deselect, then close"};
        int i = 1; for (auto* t : k) m.addItem(i++, juce::String::fromUTF8(t), false);
        ed.showMenu(m, where, [] (int) {});
    }
    bool why = false;
    juce::String whyText;
    juce::Point<float> whyAt;
    void explain(juce::Point<float> p) {
        const Ref r = noteAt(p);
        if (r.bar < 0) { whyText.clear(); return; }
        auto it = drafts()->find(r.bar);
        if (it == drafts()->end()) return;
        const auto& n = it->second.list[(size_t) r.idx];
        const auto& s = song();
        const double at = s.barStart(r.bar) + n.start;
        const auto& A = proc.arrangement();
        bt::PNote pn; pn.start = at; pn.len = n.len; pn.pitch = n.pitch; pn.vel = n.vel; pn.art = n.art; pn.artAuto = true;
        for (auto& x : laneNotes(A)) if (std::abs(x.start - at) < 0.02 && x.pitch == n.pitch) { pn = x; break; }
        whyText = percLane() ? juce::String(U8("Batuta\xe2\x80\x99s percussion for this section: what its idea asks for, or Batuta\xe2\x80\x99s own pattern (Sections \xe2\x80\xba MORE).")) : juce::String::fromUTF8(bt::whyNote(proc.doc(), A, part_, pn).c_str());
        if (const bt::BarEdit* e = proc.doc().plan.editAt(part_, r.bar, second_); e && e->notes) whyText = U8("You wrote this bar by hand: Batuta keeps your notes here. ") + whyText;
        whyAt = p;
    }

    void paintRoll(juce::Graphics& g) {
        auto R = roll();
        const auto& s = song();
        const auto pc = laneColour();
        laneWell(g, R);   // 1.70: as the mockup
        if (drum) {   // 1.16: one row per sound, named
            // 1.84.2: the timpani (a row per note): when the rows are short, names only on C, E and G and on the notes it
            // plays (your report of 20 Dec 9:53: every row named, the names piled on each other)
            std::set<int> playedKeys; if (part_ == Ti) for (auto& [b, e] : *drafts()) for (auto& nn : e.list) playedKeys.insert(nn.pitch);
            for (size_t i = 0; i < drows.size(); ++i) {
                const float yy = yRow((int) i);
                const bool timpRow = part_ == Ti && !rowsByArt;
                if (timpRow ? !juce::MidiMessage::isMidiNoteBlack(drows[i].pitch) : i % 2 == 0) { g.setColour(cW(0.02f)); g.fillRect(R.getX() + 1, yy, R.getWidth() - 2, rowH()); }
                if (timpRow && rowH() < 15) {
                    const int pc12 = drows[i].pitch % 12; const bool plays = playedKeys.count(drows[i].pitch) > 0;
                    if (!plays && pc12 != 0 && pc12 != 4 && pc12 != 7) continue;
                    bool nearPlayed = false; if (!plays) for (int q : playedKeys) nearPlayed |= std::abs(q - drows[i].pitch) <= 1;
                    if (nearPlayed) continue;   // a name beside a played note's name would touch it
                    g.setColour(plays ? cB() : cB().withAlpha(0.55f)); g.setFont(plays ? ui(10.0f, Weight::Semibold) : ui(9.0f));
                    tDrawText(g, drows[i].name, juce::Rectangle<float>(card.getX() + 10, yy + rowH() * 0.5f - 7, R.getX() - card.getX() - 14, 14), juce::Justification::centredRight);
                    continue;
                }
                g.setColour(cB()); g.setFont(ui(rowH() < 13 ? 9.0f : 10.5f));
                tDrawFittedText(g, drows[i].name, juce::Rectangle<int>((int) (card.getX() + 10), (int) yy, (int) (R.getX() - card.getX() - 14), (int) rowH()), juce::Justification::centredRight, 2, 0.7f);
            }
        } else for (int k = lo; k <= hi; ++k) {
            const bool black = juce::MidiMessage::isMidiNoteBlack(k);
            const float yy = yOf(k);
            if (!black) { g.setColour(cW(0.02f)); g.fillRect(R.getX() + 1, yy, R.getWidth() - 2, rowH()); }
            if (k % 12 == 0 || (hi - lo < 30 && !black)) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, noteNameLogic(k), juce::Rectangle<float>(R.getX() - 50, yy - 2, 32, std::max(10.0f, rowH()) + 2), juce::Justification::centredRight); }
        }
        // 1.25: a click on the bar and beat numbers: the playback goes to that beat
        hit({R.getX(), R.getY() - 13, R.getWidth(), 13}, [this] { const auto& s = song(); const double b = std::max(0.0, beatAt(mouse.x)); const int bar = s.barAt(b + 1e-6);
                                                                ed.moveTo(s.barStart(bar) + std::floor((b - s.barStart(bar)) / s.beatLen(bar) + 1e-9) * s.beatLen(bar)); }, "Click a beat to go there");
        // beats and bars
        juce::Graphics::ScopedSaveState clipBars(g);
        g.reduceClipRegion(juce::Rectangle<float>(R.getX() - 1, R.getY() - 22, R.getWidth() + 2, modLane().getBottom() - R.getY() + 24).toNearestInt());
        for (int b = bar0; b <= std::min(s.bars, bar0 + span); ++b) {
            const double bs = s.barStart(b);
            g.setColour(cF(0.22f)); g.fillRect(xOf(bs), R.getY(), 1.0f, R.getHeight());
            if (b < std::min(s.bars, bar0 + span)) {
                const double sixteenth = s.beatLen(b) / 4;   // 1.70: the sixteenths faintly, the beats brighter
                if (xOf(bs + sixteenth) - xOf(bs) >= 6) for (int q = 1; q < s.numAt(b) * 4; ++q) { if (q % 4 == 0) continue; g.setColour(cF(0.03f)); g.fillRect(xOf(bs + q * sixteenth), R.getY(), 1.0f, R.getHeight()); }
                for (int q = 1; q < s.numAt(b); ++q) { g.setColour(cF(0.09f)); g.fillRect(xOf(bs + q * s.beatLen(b)), R.getY(), 1.0f, R.getHeight()); }
                // 1.39: the beats' numbers only when they fit (zoomed out: the bar's number alone, every few bars if need be)
                const float beatPx = xOf(bs + s.beatLen(b)) - xOf(bs), barPx = xOf(bs + s.barLen(b)) - xOf(bs);
                const int every = barPx >= 34 ? 1 : barPx >= 17 ? 2 : barPx >= 9 ? 4 : 8;
                if (beatPx >= 40) {
                    for (int q = 0; q < s.numAt(b); ++q) { g.setColour(q == 0 ? cT() : juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, juce::String(b + 1) + "." + juce::String(q + 1), juce::Rectangle<float>(xOf(bs + q * s.beatLen(b)) + 2, R.getY() - 15, 50, 13), juce::Justification::centredLeft); }
                } else if ((b - bar0) % every == 0) {
                    g.setColour(cT()); g.setFont(mono(9.5f)); tDrawText(g, juce::String(b + 1), juce::Rectangle<float>(xOf(bs) + 2, R.getY() - 15, 50, 13), juce::Justification::centredLeft);
                }
            }
        }
        // the chord tones, faintly: where the harmony is
        if (!drum) for (auto& c : s.chords) {
            if (c.end <= t0() || c.start >= t1() || !c.chord.valid()) continue;
            const auto pcs = orch::chordPcs(c.chord);
            for (int k = lo; k <= hi; ++k) if (std::find(pcs.begin(), pcs.end(), k % 12) != pcs.end()) {
                g.setColour(pc.withAlpha(0.05f)); g.fillRect(xOf(std::max(c.start, t0())), yOf(k), xOf(std::min(c.end, t1())) - xOf(std::max(c.start, t0())), rowH());
            }
        }
        // notes
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(R.toNearestInt());
        if (drum) {   // 1.16: the empty steps, so you see where to click
            const double st = stepLen();
            for (int b = bar0; b < std::min(s.bars, bar0 + span); ++b) {
                const double bs = s.barStart(b), bl = s.barLen(b);
                for (double t = 0; t < bl - 1e-6; t += st) {
                    const float x0 = xOf(bs + t), x1 = xOf(bs + t + st);
                    if (x1 < R.getX() || x0 > R.getRight()) continue;
                    const bool beat = std::abs(std::fmod(t, s.beatLen(b))) < 1e-6;
                    for (size_t rr = 0; rr < drows.size(); ++rr) { g.setColour(cW(beat ? 0.07f : 0.035f)); g.fillRoundedRectangle(juce::Rectangle<float>(x0 + 2, yRow((int) rr) + std::min(3.0f, rowH() * 0.15f), std::max(2.0f, x1 - x0 - 4), std::max(2.0f, rowH() - std::min(6.0f, rowH() * 0.3f))), 3); }
                }
            }
        }
        if (tail > 0 && !drum) {   // 1.69.15: the next section's first bar, shaded: a note of yours can be stretched into it
            const float xa = xOf(t1());
            if (xa < R.getRight()) {
                g.setColour(cK(0.32f)); g.fillRect(juce::Rectangle<float>(xa, R.getY(), R.getRight() - xa, R.getHeight()));
                g.setColour(cW(0.35f)); g.drawVerticalLine((int) xa, R.getY(), R.getBottom());
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(zetta(7, false, 0.2f)); const float w = R.getRight() - xa - 10; tDrawText(g, w > 330 ? U8("NEXT SECTION \u00b7 stretch a note into it to let it ring on") : w > 90 ? juce::String("NEXT SECTION") : juce::String("NEXT"), juce::Rectangle<float>(xa + 6, R.getY() + 4, std::max(30.0f, w), 14), juce::Justification::centredLeft);
            }
        }
        if (!drum && !percLane() && part_ >= 0 && part_ < kParts) {   // 1.69.15: a note from before this section that rings on into it, faint
            for (auto& n : draftArr.parts[(size_t) part_]) {
                if (n.start >= t0() - 1e-6 || n.start + n.len <= t0() + 1e-3) continue;
                const float xa = xOf(t0()), xb = xOf(std::min(n.start + n.len, tEnd()));
                g.setColour(rowMode ? onPaper(pc, 1.0f).withAlpha(0.4f) : pc.withAlpha(0.35f)); g.fillRoundedRectangle(juce::Rectangle<float>(xa, yOf(n.pitch) + 1, std::max(4.0f, xb - xa), std::max(3.0f, rowH() - 2)), 3);
            }
        }
        for (auto& [bar, e] : *drafts()) {
            if (bar < bar0 || bar >= bar0 + span) continue;
            const double bs = s.barStart(bar);
            const auto fl = flourishAt.find(bar);
            for (int i = 0; i < (int) e.list.size(); ++i) {
                const auto& n = e.list[(size_t) i];
                const double shown = drum ? std::min(n.len, stepLen()) : n.len;
                const double shownLen = drum && (n.art == Art::Roll || n.art == Art::Swell || n.len > stepLen() * 1.05) ? n.len : shown;   // 1.17: a roll shows how long it lasts (1.18: a glued note too)
                auto r = juce::Rectangle<float>(xOf(bs + n.start) + 1, yNote(n) + 1, std::max(4.0f, xOf(bs + n.start + shownLen) - xOf(bs + n.start) - 2), std::max(3.0f, rowH() - 2));
                if (drum) r = r.reduced(1, std::min(2.0f, rowH() * 0.1f));
                const bool sel = isSelected({bar, i});
                const float lvl = 0.55f + 0.45f * n.vel / 127.0f;
                const bool isFl = !e.notes && fl != flourishAt.end() && fl->second.count(i);
                g.setColour(sel ? (rowMode ? pc.darker(0.5f) : juce::Colour(0xffFFD0C7)) : isFl ? acc(0xffFFC94A).withMultipliedBrightness(lvl) : rowMode ? onPaper(pc, lvl) : pc.withMultipliedBrightness(lvl)); g.fillRoundedRectangle(r, 3);
                if (sel) { g.setColour(acc(0xffFFC94A)); g.drawRoundedRectangle(r.expanded(1), 3, 1.6f); }
                else if (isFl) { g.setColour(cW(0.7f)); g.drawRoundedRectangle(r, 3, 1.0f); }   // 1.16: a flourish note (gold)
                if (!drum && r.getWidth() >= 5) {   // 1.18: each note's articulation, as on a score: yours bright, Batuta's faint
                    Art a = n.art; const bool mine = a != Art::Auto;
                    if (!mine) { auto cb = artCache.find(bar); if (cb != artCache.end()) { auto ci = cb->second.find(i); if (ci != cb->second.end()) a = ci->second.first; } }
                    if (a != Art::Auto && a != Art::Sustain) {
                        g.setColour(mine ? juce::Colour(0xff1D140C) : cW(0.55f));
                        const float cx = r.getX() + std::min(9.0f, r.getWidth() / 2), cy = r.getCentreY(), hh = std::max(3.0f, std::min(r.getHeight() - 2, 9.0f));
                        if (a == Art::Staccato || a == Art::Staccatissimo) g.fillEllipse(cx - 1.8f, cy - 1.8f, 3.6f, 3.6f);
                        else if (a == Art::Spiccato) { juce::Path w; w.addTriangle(cx - 2.5f, cy - hh / 2, cx + 2.5f, cy - hh / 2, cx, cy + hh / 2); g.fillPath(w); }
                        else if (a == Art::Marcato || a == Art::Sfz) { juce::Path w; w.startNewSubPath(cx - 3, cy - hh / 2); w.lineTo(cx + 3, cy); w.lineTo(cx - 3, cy + hh / 2); g.strokePath(w, juce::PathStrokeType(1.3f)); }
                        else if (a == Art::Tremolo) for (int k = 0; k < 3; ++k) g.drawLine(cx - 3 + k * 2.5f, cy + hh / 2, cx + k * 2.5f, cy - hh / 2, 1.2f);
                        else if (a == Art::Legato || a == Art::Portato) { juce::Path w; w.startNewSubPath(r.getX() + 2, cy + hh * 0.3f); w.quadraticTo(r.getCentreX(), cy - hh * 0.6f, r.getRight() - 1, cy + hh * 0.3f); g.strokePath(w, juce::PathStrokeType(1.1f)); }
                        else if (r.getWidth() >= 20 && r.getHeight() >= 8) { g.setFont(ui(std::min(9.5f, r.getHeight()), Weight::Semibold)); tDrawText(g, artShort(a), r.withTrimmedLeft(3), juce::Justification::centredLeft, false); }
                        else g.fillRect(cx - 1, cy - 1, 2.0f, 2.0f);
                    }
                }
                if (drum && !rowsByArt) {   // 1.17: how it's struck: a roll's zigzag, a flam's grace note, an accent
                    g.setColour(juce::Colour(0xff1D140C).withAlpha(0.85f));
                    if (n.art == Art::Roll || n.art == Art::Swell) { juce::Path z; const float my = r.getCentreY(), a = std::min(3.0f, r.getHeight() * 0.3f); z.startNewSubPath(r.getX() + 2, my); int k = 0; for (float xz = r.getX() + 4; xz < r.getRight() - 2; xz += 3, ++k) z.lineTo(xz, my + ((k & 1) ? a : -a)); g.strokePath(z, juce::PathStrokeType(1.2f)); }
                    else if (n.art == Art::Flam) { g.fillEllipse(r.getX() + 1.5f, r.getY() + 1.5f, std::min(5.0f, r.getHeight() - 3), std::min(5.0f, r.getHeight() - 3)); }
                    else if (n.art == Art::Marcato || n.vel >= 118) { g.setFont(ui(std::min(11.0f, r.getHeight()), Weight::Semibold)); tDrawText(g, ">", r, juce::Justification::centred); }
                    else if (n.art == Art::Choke) { g.setFont(ui(std::min(10.0f, r.getHeight()), Weight::Semibold)); tDrawText(g, "+", r, juce::Justification::centred); }
                }
            }
        }
        if (!flourishAt.empty()) {   // 1.16: say so
            bool here = false; for (auto& [b, set] : flourishAt) here |= b >= bar0 && b < bar0 + span && !set.empty();
            if (here) { g.setColour(acc(0xffFFC94A)); g.setFont(mono(9.5f)); tDrawText(g, U8("\xe2\x97\x86 gold: the flourish (edit it like any note)"), juce::Rectangle<float>(R.getX() + 8, R.getY() + 4, 380, 14), juce::Justification::centredLeft); }
        }
        if (figPick > 0) {   // 1.83.6
            const auto R = roll();
            if (dragMode == 7) { const float xa = xOf(std::min(figA, figB)), xb = xOf(std::max(figA, figB)); auto band = juce::Rectangle<float>(xa, R.getY(), std::max(2.0f, xb - xa), R.getHeight()); g.setColour(acc(0xff7FE6FF).withAlpha(0.14f)); g.fillRect(band); g.setColour(acc(0xff7FE6FF)); g.drawRect(band, 1.5f); }
            const juce::String t = U8("Drag from where the run starts to where it lands  \xc2\xb7  Esc cancels");
            auto tr = juce::Rectangle<float>(R.getX() + 10, R.getY() + 8, textWidth(mono(11), t) + 20, 24);
            g.setColour(acc(0xff7FE6FF)); g.fillRoundedRectangle(tr, 5); g.setColour(juce::Colours::white); g.setFont(mono(11)); tDrawText(g, t, tr, juce::Justification::centred);
        }
        if (rubber) { g.setColour(acc(0xffE8B66B).withAlpha(0.12f)); g.fillRect(rubberRect); g.setColour(acc(0xffE8B66B).withAlpha(0.8f)); g.drawRect(rubberRect, 1); }
        {   // 1.25: stopped, the cursor shows too (dimmer): where the playback starts
            const bool moving = proc.previewing() || proc.hostPlaying();
            const double b = proc.playheadBeat();
            if (b >= t0() && b < t1()) { g.setColour(cW(moving ? 0.85f : 0.4f)); g.fillRect(xOf(b) - 0.75f, R.getY(), 1.5f, R.getHeight()); }
        }
    }

    // 1.83.6: a note's colour on the paper: deep enough to read (the instrument colours are pale, made for the dark card); softer = lighter
    static juce::Colour onPaper(juce::Colour c, float lvl) {
        const float b = juce::jlimit(0.35f, 0.72f, c.getBrightness() * 0.8f), sat = std::max(0.5f, c.getSaturation());
        return c.withSaturation(sat).withBrightness(b).interpolatedWith(juce::Colour(0xffF2EADD), juce::jlimit(0.0f, 0.45f, (1.0f - lvl) * 0.9f));
    }
    // 1.83.6: the bright accents (gold, cyan, coral) were made for the dark card: on the paper, their deeper shades
    juce::Colour acc(uint32_t c) const {
        if (!rowMode) return juce::Colour(c);
        switch (c) { case 0xffFFC94Au: return juce::Colour(0xffB07A10); case 0xff7FE6FFu: return juce::Colour(0xff1F8FA8); case 0xffE8B66Bu: return juce::Colour(0xffA8741E); case 0xffFF8C79u: return juce::Colour(0xffC8503A); default: return juce::Colour(c); }
    }
    // 1.83.6: an articulation chip: on the paper (its row) dark ink, dimmed; the chosen one dark with light letters
    void artChip(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool on, float fs) {
        if (!rowMode) { chip(g, r, t, on ? ChipStyle::Cyan : ChipStyle::Off, hov(r), 4, fs); return; }
        const auto ink = juce::Colour(0xff2A1A0E);
        g.setColour(on ? ink : ink.withAlpha(hov(r) ? 0.10f : 0.04f)); g.fillRoundedRectangle(r, 4);
        if (!on) { g.setColour(ink.withAlpha(0.22f)); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1); }
        g.setColour(on ? juce::Colour(0xffF2EADD) : ink.withAlpha(hov(r) ? 0.85f : 0.6f)); g.setFont(zetta(fs, on, 0.12f));
        tDrawText(g, t, r, juce::Justification::centred);
    }
    void paintArtLane(juce::Graphics& g) {
        auto A = artLane();
        laneName(g, "ARTIC.", A.getY() + 4); laneWell(g, A);
        juce::Graphics::ScopedSaveState clip(g); g.reduceClipRegion(A.expanded(1).toNearestInt());
        const Family fam = part(proxy()).family;
        if (drum) {   // 1.17: the drums and the timpani: what a click paints (each row is already a sound)
            float bx = A.getX();
            {   // 1.18: GLUE: one long note across the steps you paint (G glues picked steps, Shift+G cuts them apart)
                auto gr = juce::Rectangle<float>(bx, A.getY() + 2, 86, A.getHeight() - 4); bx += 94;
                artChip(g, gr, glue ? U8("\xe2\x97\x8f GLUE") : juce::String("GLUE"), glue, 7.0f);
                hit(gr, [this] { glue = !glue; repaint(); }, "On: drag across steps and they become one long note (the library holds the key: a flam, a roll, any sound that keeps going). G glues the steps you picked, Shift+G cuts them apart");
            }
            if (rowsByArt) { g.setColour(cB()); g.setFont(ui(11)); tDrawText(g, U8("each row is one of your library\xe2\x80\x99s articulations, on its key (Backstage)"), juce::Rectangle<float>(bx, A.getY(), A.getRight() - bx, A.getHeight()), juce::Justification::centredLeft); return; }
            g.setColour(cB()); g.setFont(ui(11)); tDrawText(g, "Paint:", juce::Rectangle<float>(bx, A.getY(), 44, A.getHeight()), juce::Justification::centredLeft); bx += 46;
            for (Art a : brushArts()) {
                const juce::String t = a == Art::Hit ? "Hit" : a == Art::Marcato ? "Accent" : a == Art::Flam ? "Flam" : a == Art::Roll ? "Roll" : a == Art::Choke ? "Choke" : juce::String(artName(a));
                const juce::String key = brushKey(a);
                auto r = juce::Rectangle<float>(bx, A.getY() + 2, textWidth(ui(11.0f, Weight::Medium), t + key) + 26, A.getHeight() - 4); bx += r.getWidth() + 6;
                artChip(g, r, t + key, brush == a, 7.0f);
                hit(r, [this, a] { brush = a; repaint(); }, a == Art::Roll ? juce::String("Drag across steps: one roll as long as you paint it") : a == Art::Marcato ? juce::String("Accented hits (Shift-click does it too)") : a == Art::Flam ? juce::String("A grace note just before the hit") : juce::String("Plain hits"));
            }
            return;
        }
        if (fam == Family::Keys || fam == Family::Percussion) {
            g.setColour(cB()); g.setFont(ui(11)); tDrawText(g, "plain notes: no articulations to switch on this instrument", A, juce::Justification::centredLeft);
            return;
        }
        if (tool == 3) {   // 1.18: the brush: the articulation a click (or a drag, or a box) puts on notes; 1-9 put them on the notes you picked
            const auto pal = palette();
            float bx = A.getX();
            for (size_t i = 0; i < pal.size(); ++i) {
                const Art a = pal[i];
                const juce::String t = (i < 9 ? juce::String((int) i + 1) + " " : juce::String()) + (a == Art::Auto ? juce::String("Auto") : juce::String(artShort(a))) + (a != Art::Auto && proc.artInLibrary(proxy(), a) ? U8(" \xe2\x9c\x93") : "");
                auto r = juce::Rectangle<float>(bx, A.getY() + 2, textWidth(ui(10.5f, Weight::Medium), t) + 18, A.getHeight() - 4);
                if (r.getRight() > A.getRight() - 70) break;
                bx += r.getWidth() + 4;
                artChip(g, r, t, artBrush == a, 6.6f);
                hit(r, [this, a] { artBrush = a; repaint(); }, a == Art::Auto ? juce::String("Back to Batuta's choice") : juce::String::fromUTF8(artNameFor(proxy(), a)));
            }
            auto mr = juce::Rectangle<float>(A.getRight() - 64, A.getY() + 2, 64, A.getHeight() - 4);
            artChip(g, mr, U8("More \xe2\x96\xbe"), false, 6.6f);
            hit(mr, [this, mr] {
                juce::PopupMenu m; m.addSectionHeader("Brush: every articulation of this instrument");
                m.addItem(1, "Auto: Batuta chooses", true, artBrush == Art::Auto);
                for (int a = 0; a < (int) Art::Count; ++a) if (artFitsPart(proxy(), (Art) a)) m.addItem(10 + a, proc.artChoiceLabel(proxy(), (Art) a), true, artBrush == (Art) a);
                ed.showMenu(m, mr, [this] (int r) { if (r == 1) artBrush = Art::Auto; else if (r >= 10) artBrush = (Art) (r - 10); repaint(); });
            }, "Every articulation this instrument has");
            return;
        }
        auto groups = artGroups();
        for (size_t gi = 0; gi < groups.size(); ++gi) {
            const auto& gr = groups[gi];
            const float xa = xOf(gr.start) + 1, xb = (gi + 1 < groups.size() ? xOf(groups[gi + 1].start) : xOf(t1())) - 3;
            auto r = juce::Rectangle<float>(xa + 3, A.getY() + 4, std::max(20.0f, xb - xa - 4), A.getHeight() - 8);   // 1.70: as the mockup
            const auto c = gr.mine ? acc(0xffE8B66B) : laneColour();
            g.setColour(c.withAlpha(gr.mine ? 0.2f : 0.14f)); g.fillRoundedRectangle(r, 4);
            g.setColour(c.withAlpha(0.45f)); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1);
            juce::String t = sentence(artLabel(proxy(), gr.art));
            // 1.24: a short group gets the short name (Stac, Marc), never a cut one; the whole name on hover
            const auto af = ui(10.5f, Weight::Semibold);
            if (textWidth(af, t) > r.getWidth() - 14) t = juce::String(artShort(gr.art));
            g.setColour(cT()); g.setFont(af);
            if (textWidth(af, t) > r.getWidth() - 8) { typo::Quiet q; tDrawText(g, t, r.reduced(4, 0), juce::Justification::centredLeft, true); }
            else tDrawText(g, t, r.reduced(r.getWidth() - 14 >= textWidth(af, t) ? 8.0f : 4.0f, 0), juce::Justification::centredLeft, true);
            {   // 1.82.5: "auto · key switch C0" only where it fits beside the name (it was drawn over it in short groups)
                const juce::String ks = switchText(gr.art);
                const auto sf = ui(9.0f);
                const juce::String full = (gr.mine ? "yours" : "auto") + (ks.isNotEmpty() ? U8(" \xc2\xb7 ") + ks : juce::String()) + U8(" \xe2\x96\xbe");
                const juce::String shortT = juce::String(gr.mine ? "yours" : "auto") + U8(" \xe2\x96\xbe");
                const float room = r.getWidth() - textWidth(af, t) - 26;
                const juce::String side = textWidth(sf, full) <= room ? full : textWidth(sf, shortT) <= room ? shortT : juce::String();
                if (side.isNotEmpty()) { g.setColour(gr.mine ? acc(0xffE8B66B) : cB()); g.setFont(sf); tDrawText(g, side, r.reduced(8, 0), juce::Justification::centredRight, false); }
            }
            const auto members = gr.members;
            hit(r, [this, r, members] { artMenu(r, members); }, "Choose the articulation for these notes (or the ones you selected)");
        }
        if (groups.empty()) { g.setColour(cB()); g.setFont(ui(11)); tDrawText(g, "no notes here", A, juce::Justification::centredLeft); }
    }

    void paintVelocity(juce::Graphics& g) {
        auto V = velLane();
        laneName(g, "VELOCITY", V.getY() + 4); laneWell(g, V);
        juce::Graphics::ScopedSaveState clip(g); g.reduceClipRegion(V.expanded(1, 6).toNearestInt());
        const auto& s = song();
        for (auto& [bar, e] : *drafts()) {
            if (bar < bar0 || bar >= bar0 + span) continue;
            for (int i = 0; i < (int) e.list.size(); ++i) {
                const auto& n = e.list[(size_t) i];
                const float x = xOf(s.barStart(bar) + n.start) + 3, h = (V.getHeight() - 8) * n.vel / 127.0f;
                const bool sel = isSelected({bar, i});
                const auto c = sel ? acc(0xffFFC94A) : acc(0xffFF8C79);
                g.setColour(c); g.fillRect(x - 1, V.getBottom() - 4 - h, 2.5f, h); g.fillEllipse(x - 4.5f, V.getBottom() - 4 - h - 4.5f, 9, 9);
            }
        }
        if (velBand) { const auto br = velBandRect.withY(V.getY()).withHeight(V.getHeight()); g.setColour(acc(0xffFFC94A).withAlpha(0.10f)); g.fillRect(br); g.setColour(acc(0xffFFC94A).withAlpha(0.6f)); g.drawRect(br, 1.0f); }
        if (velRef.bar >= 0 && velFrom.size() > 1) {   // what the drag does, while you drag
            const auto* n = note(velRef);
            if (n) { const juce::String t = juce::String((int) velFrom.size()) + (velSame ? " notes at " + juce::String(n->vel) : " notes together"); g.setColour(cT()); g.setFont(mono(10)); tDrawText(g, t, juce::Rectangle<float>(V.getRight() - 170, V.getY() + 2, 164, 14), juce::Justification::centredRight); }
        }
    }

    bool volMode = false;   // 1.82
    float volAt(double b) const {
        const int bar = song().barAt(b + 1e-9);
        auto it = drafts()->find(bar);
        if (it == drafts()->end() || it->second.vol.empty()) { const BarEdit* k = proc.doc().plan.editAt(part_, bar); if (!k || k->vol.empty()) return 100.0f / 127.0f; }
        return volumeAt(draftDoc, part_, b);
    }
    void paintVolume(juce::Graphics& g, juce::Rectangle<float> M) {
        juce::Graphics::ScopedSaveState clip(g); g.reduceClipRegion(M.toNearestInt());
        const auto C = curveArea(); const auto pc = rowMode ? onPaper(partColour(part_), 1.0f) : partColour(part_);   // 1.83.6: deep enough on the paper
        juce::Path p;
        for (int i = 0; i <= 240; ++i) {
            const double b = v0() + (v1() - v0()) * i / 240.0;
            const float v = volumeAt(draftDoc, part_, std::min(b, t1() - 1e-4));
            const float yy = C.getBottom() - 4 - v * (C.getHeight() - 8);
            if (i == 0) p.startNewSubPath(xOf(b), yy); else p.lineTo(xOf(b), yy);
        }
        g.setColour(pc.withAlpha(0.9f)); g.strokePath(p, juce::PathStrokeType(2.0f));
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.0f)); tDrawText(g, "draw the fader's moves here (100 where you draw none)", M.reduced(8, 4).withHeight(14), juce::Justification::centredLeft, true);
    }
    void paintMod(juce::Graphics& g) {
        auto M = modLane();
        if (rowMode) { if (volMode) laneName(g, "VOLUME", M.getY() + 4); else laneName(g, "MOD", M.getY() + 4, "WHEEL"); laneWell(g, M);   // 1.83: the switch is in the panel (Dynamics)
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, volMode ? "CC7" : "CC1", juce::Rectangle<float>(card.getX() + 10, M.getY() + (volMode ? 17.0f : 30.0f), 50, 13), juce::Justification::centredLeft); }
        else { if (volMode) laneName(g, "VOLUME", M.getY() + 4, ""); else laneName(g, "MOD", M.getY() + 4, "WHEEL");
        laneWell(g, M);
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, volMode ? "CC7" : "CC1", juce::Rectangle<float>(card.getX() + 18, M.getY() + 27, 50, 13), juce::Justification::centredLeft); }
        if (!rowMode) {   // 1.82: the lane draws the mod wheel (dynamics) or the volume (the fader, moving where you draw it)
            auto sw = juce::Rectangle<float>(card.getX() + 4, M.getY() + 44, 67, 18);
            chip(g, sw, volMode ? juce::String("Mod wheel") : juce::String("Volume"), ChipStyle::Off, hov(sw), 5, 6.5f);
            hit(sw, [this] { volMode = !volMode; repaint(); }, volMode ? "Draw the mod wheel (the dynamics) here instead" : "Draw the volume here instead (the fader moving: only where you draw it)");
        }
        if (volMode) { paintVolume(g, M); return; }
        juce::Graphics::ScopedSaveState clip(g); g.reduceClipRegion(M.expanded(1, 30).toNearestInt());
        const auto pc = rowMode ? onPaper(partColour(part_), 1.0f) : partColour(part_);   // 1.83.6: deep enough on the paper
        juce::Path p;
        const auto C = curveArea();
        const int steps = 240;
        for (int i = 0; i <= steps; ++i) {
            const double b = v0() + (v1() - v0()) * i / steps;
            const float v = dynamicsAt(draftDoc, draftArr, part_, std::min(b, t1() - 1e-4));
            const float yy = C.getBottom() - 4 - v * (C.getHeight() - 8);
            if (i == 0) p.startNewSubPath(xOf(b), yy); else p.lineTo(xOf(b), yy);
        }
        juce::Path fill = p; fill.lineTo(M.getRight(), M.getBottom()); fill.lineTo(M.getX(), M.getBottom()); fill.closeSubPath();
        g.setColour(pc.withAlpha(0.14f)); g.fillPath(fill);
        { juce::Path glow; juce::PathStrokeType(3.0f).createStrokedPath(glow, p); juce::DropShadow(pc.withAlpha(0.7f), 6, {0, 0}).drawForPath(g, glow); }   // 1.39: along the line only
        g.setColour(pc); g.strokePath(p, juce::PathStrokeType(2.2f));
        // your drawn points
        for (auto& [bar, e] : *drafts()) {
            if (bar < bar0 || bar >= bar0 + span || e.cc.empty()) continue;
            const double bs = song().barStart(bar), bl = song().barLen(bar);
            for (size_t i = 0; i < e.cc.size(); i += 4) { const float xx = xOf(bs + e.cc[i].first * bl), yy = C.getBottom() - 4 - e.cc[i].second * (C.getHeight() - 8); g.setColour(acc(0xff7FE6FF)); g.fillEllipse(xx - 2.5f, yy - 2.5f, 5, 5); }
        }
        // the shapes, as marks over the curve: drag, stretch, double-click to add, right-click
        g.setColour(rowMode ? juce::Colour(0xff2A1A0E).withAlpha(0.07f) : juce::Colour(0xff21170D).withAlpha(0.6f)); g.fillRoundedRectangle(shapeStrip().expanded(0, 2), 5);   // 1.83.2: paper in its row
        for (auto& m : draftArr.shapes[(size_t) part_]) {
            if (m.end <= v0() || m.start >= v1()) continue;
            auto r = juce::Rectangle<float>(xOf(std::max(m.start, v0())), M.getY() + 4, xOf(std::min(m.end, v1())) - xOf(std::max(m.start, v0())), 16);
            if (r.getWidth() > 12) shapeMarkDraw(g, r, m.kind, m.mine);
        }
        shapes.part = part_; shapes.strip = shapeStrip();
        shapes.paintSelection(g);
        if (M.contains(mouse)) {
            const double b = beatAt(mouse.x);
            const ShapeMark* sm = shapeAt(draftArr, part_, b);
            const juce::String t = juce::String(juce::roundToInt(dynamicsAt(draftDoc, draftArr, part_, b) * 127)) + (sm ? U8(" \xc2\xb7 ") + s8(sm->why) : juce::String()) + U8(" \xc2\xb7 drag to draw");
            auto lr = juce::Rectangle<float>(std::min(mouse.x + 12, M.getRight() - textWidth(mono(10), t) - 14), mouse.y - 26, textWidth(mono(10), t) + 14, 20);
            g.setColour(raised); g.fillRoundedRectangle(lr, 4); g.setColour(line2); g.drawRoundedRectangle(lr, 4, 1);
            g.setColour(cT()); g.setFont(mono(10)); tDrawText(g, t, lr, juce::Justification::centred);
        }
    }

    // ---------------------------------------------------------------- mouse
    void mouseDown(const juce::MouseEvent& e) override {
        mouse = e.position;
        if (second_ && (shapeStrip().expanded(0, 4).contains(e.position) || modLane().contains(e.position) || (pianoLane() && pedalLane().contains(e.position))
                        || std::any_of(shapeChipR.begin(), shapeChipR.end(), [&] (const juce::Rectangle<float>& r) { return r.contains(e.position); }))) { secondOnly(); return; }   // 1.71.3
        for (int i = 0; i < 7; ++i) if (shapeChipR[(size_t) i].contains(e.position)) { chipPressed = true; chipDragging = false; chipK = shapeChipK[(size_t) i]; return; }   // 1.52
        if (overlayDown(e)) return;
        auto R = roll();
        if (rowMode && e.position.x >= R.getX() && e.position.x <= R.getRight() && e.position.y >= R.getY() - 20 && e.position.y < R.getY()) {   // 1.83.6: its bar numbers: the playback goes there (double-click: plays from there)
            const double beat = juce::jlimit(0.0, song().length(), v0() + (double) ((e.position.x - RX()) / std::max(1.0f, RW())) * (v1() - v0()));
            if (e.getNumberOfClicks() > 1) ed.playFrom(beat); else ed.moveTo(beat);
            repaint(); return;
        }
        if (why && R.contains(e.position)) { explain(e.position); repaint(); return; }   // WHY? on: a click explains, it doesn't edit
        if (R.contains(e.position)) { rollDown(e); return; }
        if (!percLane()) { shapes.part = part_; shapes.strip = shapeStrip(); if (shapes.mouseDown(e)) { repaint(); return; } }
        if (velLane().contains(e.position)) {   // 1.40: pick velocities (click, Shift-click, or drag a box), then drag them all up or down
            const Ref r = nearestNote(e.position.x);
            if (r.bar < 0) { if (!e.mods.isShiftDown()) selection.clear(); velBand = true; velBandRect = {e.position, e.position}; velBandKeep = selection; repaint(); return; }
            if (e.mods.isShiftDown()) { if (isSelected(r)) { selection.erase(std::find(selection.begin(), selection.end(), r)); repaint(); return; } selection.push_back(r); }
            else if (!isSelected(r)) selection = {r};
            pushUndo(); velRef = r; velDownY = e.position.y; velSame = e.mods.isAltDown();
            velFrom.clear(); for (auto& x : selection) if (auto* n = note(x)) velFrom.push_back({x, n->vel});
            velDrag(e.position.y); repaint(); return;
        }
        if (modLane().contains(e.position) && !percLane() && !shapeStrip().expanded(0, 4).contains(e.position)) { pushUndo(); modLast = -1; modDraw(e.position); return; }
        if (pianoLane() && pedalLane().contains(e.position)) {   // 1.29: the sustain pedal: drag a press, click one to take it away
            if (e.mods.isPopupMenu()) { pedalMenu(pedalLane()); return; }
            pedalA = pedalB = snapBeat(beatAt(e.position.x)); pedalDragging = true; repaint(); return;
        }
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        mouse = e.position;
        if (chipPressed) { if (e.getDistanceFromDragStart() > 6) chipDragging = true; repaint(); return; }   // 1.52: carrying a shape
        if (overlayDrag(e)) return;
        if (shapes.mouseDrag(e)) { repaint(); return; }
        if (dragMode != 0) { rollDrag(e); repaint(); return; }
        if (velRef.bar >= 0) { velDrag(e.position.y); repaint(); return; }
        if (velBand) {   // 1.40: the box picks every note whose velocity stem it covers (across, the whole height)
            velBandRect = juce::Rectangle<float>(e.mouseDownPosition, e.position);
            selection = velBandKeep;
            const auto& s = song();
            for (auto& [bar, ed2] : *drafts()) {
                if (bar < bar0 || bar >= bar0 + span) continue;
                for (int i = 0; i < (int) ed2.list.size(); ++i) {
                    const float x = xOf(s.barStart(bar) + ed2.list[(size_t) i].start) + 3;
                    if (x >= velBandRect.getX() && x <= velBandRect.getRight() && !isSelected({bar, i})) selection.push_back({bar, i});
                }
            }
            repaint(); return;
        }
        if (modLast >= -0.5f && modLane().expanded(0, 30).contains(e.mouseDownPosition)) { modDraw(e.position); repaint(); return; }
        if (pedalDragging) { pedalB = snapBeat(beatAt(e.position.x)); repaint(); return; }
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if (chipPressed) {   // 1.52: dropped on a bar: that bar only; a click: every bar you see (as before)
            const bool dragged = chipDragging; chipPressed = chipDragging = false;
            if (!dragged) {
                setShape(chipK);
                ed.toast(chipK == Shape::Auto ? U8("Batuta's shapes in these bars.") : U8("This shape is on every bar you see. To put it on one bar, drag it onto that bar."), 5);
            } else {
                const double b = beatAt(e.position.x);
                const float fy = card.getBottom() - 56;
                if (b >= t0() && b < t1() && e.position.y < fy - 8) {
                    pushUndo();
                    const int bar = song().barAt(b + 1e-6);
                    ensureDraft(bar); auto& ebar = (*drafts())[bar]; ebar.shape = chipK; ebar.cc.clear();
                    recompute(false);
                    ed.toast(juce::String(U8("Bar ")) + juce::String(bar + 1) + U8(": ") + shapeName(chipK) + U8(". Press KEEP MY EDIT to save it."), 5);
                }
            }
            repaint(); return;
        }
        if (pedalDragging) {   // 1.29
            pedalDragging = false;
            const double a = std::min(pedalA, pedalB), b = std::max(pedalA, pedalB);
            if (b - a < stepLen() * 0.5) {   // a click: the press under it goes
                const double at = beatAt(e.position.x);
                pedalEdit(t0(), t1(), [at] (std::vector<std::pair<double, double>>& v) { v.erase(std::remove_if(v.begin(), v.end(), [at] (const std::pair<double, double>& q) { return at >= q.first && at < q.second; }), v.end()); });
            } else pedalEdit(t0(), t1(), [a, b] (std::vector<std::pair<double, double>>& v) {   // a new press: what it overlaps makes room
                std::vector<std::pair<double, double>> o;
                for (auto q : v) { if (q.second <= a || q.first >= b) o.push_back(q); else { if (q.first < a - 0.05) o.push_back({q.first, a - 0.02}); if (q.second > b + 0.05) o.push_back({b + 0.02, q.second}); } }
                o.push_back({a, b}); v = o; });
            repaint(); return;
        }
        if (dragMode == 7) {   // 1.83.6: the run's range: now its notes
            dragMode = 0;
            const double a = std::min(figA, figB), z = std::max(figA, figB);
            if (z - a < stepLen() * 0.5) { ed.toast(U8("Drag across the notes, from where the run starts to where it lands."), 4); repaint(); return; }
            const int k = figPick; figPick = 0;
            figureMenu(k, juce::Rectangle<float>(e.position.x, e.position.y, 1, 1), a, z);
            repaint(); return;
        }
        if (dragMode == 1 && dragFrom.size() == 1 && dragAbs.size() == 1 && fig.on && !selection.empty()) {   // 1.83.6: the run's first or last note moved: the run fits between
            if (refitRun(dragAbs[0], selection[0])) { dragMode = 0; moving = false; recompute(false); repaint(); return; }
        }
        moving = false; shapes.mouseUp();
        const bool changed = ((dragMode == 1 || dragMode == 2) ? dragLive : dragMode != 0) || velRef.bar >= 0 || modLast >= 0;
        if (dragMode == 4) { rubber = false; if (artBox) { artBox = false; if (!selection.empty()) setArt(selection, artBrush); } }
        dragMode = 0; velRef = {}; modLast = -2; velBand = false;
        if (changed) recompute(false);
        repaint();
    }
    void mouseMove(const juce::MouseEvent& e) override {
        Overlay::mouseMove(e);
        {   // 1.83.6: the readouts that follow the mouse (the curve's value): only their lanes repaint
            auto lanes = modLane(); if (pianoLane()) lanes = lanes.getUnion(pedalLane());
            if (lanes.expanded(0, 30).contains(e.position) || lanes.expanded(0, 30).contains(lastMoveAt)) repaint(lanes.expanded(8, 32).toNearestInt());
            lastMoveAt = e.position;
        }
        if (roll().contains(e.position) && tool == 0) {
            const Ref r = noteAt(e.position);
            if (r.bar >= 0 && nearRightEdge(r, e.position.x)) setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
            else if (r.bar >= 0) setMouseCursor(juce::MouseCursor::DraggingHandCursor);
            else setMouseCursor(juce::MouseCursor::CrosshairCursor);
        } else if (roll().contains(e.position)) setMouseCursor(tool == 1 ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::PointingHandCursor);
        else if (shapeStrip().expanded(0, 4).contains(e.position)) setMouseCursor(shapes.cursorAt(e.position));
    }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
        if (!card.contains(e.position)) return;
        const float dy = w.deltaY, dx = w.deltaX;
        if (e.mods.isCommandDown()) zoomTime(dy > 0 ? 1 / 1.2 : 1.2, beatAt(e.position.x));
        else if (e.mods.isAltDown()) zoomPitch(dy > 0 ? 1 / 1.15f : 1.15f, roll().contains(e.position) ? pitchAt(e.position.y) : (lo + hi) / 2);
        else if (e.mods.isShiftDown() || std::abs(dx) > std::abs(dy)) panTime(-(std::abs(dx) > std::abs(dy) ? dx : dy) * 0.5);
        else panPitch(dy > 0 ? 2 : -2);
        repaint();
    }
    void mouseMagnify(const juce::MouseEvent& e, float scale) override { zoomTime(1.0 / scale, beatAt(e.position.x)); repaint(); }
    bool key(const juce::KeyPress& k) override {
        if (figPick > 0 && k == juce::KeyPress::escapeKey) { figPick = 0; dragMode = 0; repaint(); return true; }   // 1.83.6: no run after all
        // 1.16: the score's shortcuts, here too
        const int kc = k.getKeyCode(); const auto mods = k.getModifiers();
        if (mods.isCommandDown()) {
            if (kc == 'Z') { if (mods.isShiftDown()) redo(); else undo(); return true; }
            if (kc == 'A') { selectAll(); return true; }
            if (kc == 'C') { copySel(); return true; }
            if (kc == 'X') { if (copySel()) deleteSelected(); return true; }
            if (kc == 'V') { pasteAt(pasteBeat()); return true; }
            if (kc == 'D') { duplicateSel(); return true; }
            return true;   // nothing else of the song's while the close-up is open
        }
        if (k == juce::KeyPress::returnKey) return true;   // 1.25: Enter: the playback to bar 1 (the editor does it); your bars stay in view
        if (kc == 'Q') { quantizeSel(); return true; }
        if (!drum && kc == 'A') { tool = 3; repaint(); return true; }   // 1.18: the articulation brush
        if (!drum && kc >= '1' && kc <= '9') {   // 1.18: the brush's articulations on the notes you picked
            const auto pal = palette(); const size_t i = (size_t) (kc - '1');
            if (i < pal.size()) { artBrush = pal[i]; if (!selection.empty()) { pushUndo(); setArt(selection, pal[i]); ed.toast(juce::String((int) selection.size()) + (selection.size() == 1 ? " note: " : " notes: ") + (pal[i] == Art::Auto ? juce::String("Batuta chooses") : juce::String::fromUTF8(artNameFor(proxy(), pal[i]))), 3); } }
            return true;
        }
        if (kc == 'G' && drum) { if (mods.isShiftDown()) unglueSel(); else glueSel(); return true; }   // 1.18: glue steps into one note, or cut them apart
        if (kc == juce::KeyPress::leftKey || kc == juce::KeyPress::rightKey) {
            if (selection.empty()) { go(bar0 + (kc == juce::KeyPress::rightKey ? span : -span)); return true; }   // no notes picked: the next bars
            nudgeSel((kc == juce::KeyPress::rightKey ? 1 : -1) * (mods.isShiftDown() ? song().beatLen(bar0) : stepLen())); return true;
        }
        if (k == juce::KeyPress::escapeKey && !selection.empty()) { selection.clear(); repaint(); return true; }
        if ((k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) && selection.empty() && shapes.deleteSelected()) { repaint(); return true; }
        if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) { deleteSelected(); return true; }
        if (k == juce::KeyPress::spaceKey) { hear(); return true; }
        if (k == juce::KeyPress::escapeKey) { closeAsked(); return true; }
        const auto c = juce::CharacterFunctions::toLowerCase(k.getTextCharacter());
        if (c == 'v') { tool = 0; repaint(); return true; }
        if (c == 'p') { tool = 1; repaint(); return true; }
        if (c == 'e') { tool = 2; repaint(); return true; }
        if (k.getKeyCode() == juce::KeyPress::upKey || k.getKeyCode() == juce::KeyPress::downKey) {
            if (selection.empty()) return true;
            pushUndo();
            const bool up = k.getKeyCode() == juce::KeyPress::upKey;
            if (drum) {   // a drum hit moves to the next sound
                for (auto& r : selection) if (auto* n = note(r)) { const int i = rowOf(*n); const int j = juce::jlimit(0, (int) drows.size() - 1, i + (up ? -1 : 1)); if (i >= 0) { n->pitch = drows[(size_t) j].pitch; if (rowsByArt) n->art = drows[(size_t) j].art == Art::Hit ? Art::Auto : drows[(size_t) j].art; } }
            } else {
                const int d = (up ? 1 : -1) * (k.getModifiers().isShiftDown() ? 12 : 1);
                for (auto& r : selection) if (auto* n = note(r)) n->pitch = juce::jlimit(0, 127, n->pitch + d);
            }
            touch(); recompute(false); return true;
        }
        return false;
    }

private:
    BatutaProcessor& proc;
    int part_, bar0, span = 1;   // 1.23: part_ >= kPercMixBase: an instrument of the percussion section (kPercMixBase + its place in percCatalog())
    bool percLane() const { return part_ >= kPercMixBase && part_ - kPercMixBase < (int) percCatalog().size(); }
    const PercDef* pdef() const { return percLane() ? &percCatalog()[(size_t) (part_ - kPercMixBase)] : nullptr; }
    bool tunedPerc() const { return percLane() && pdef()->tuned; }
    int proxy() const { return !percLane() ? part_ : tunedPerc() ? Gl : Sn; }   // what it is like (its articulations, its family): a tuned one the glockenspiel, the others a drum
    juce::Colour laneColour() const { return percLane() ? juce::Colour(pdef()->colour) : partColour(part_); }
    juce::String laneName() const { return percLane() ? juce::String(pdef()->name) : juce::String(part(part_).name); }
    const std::vector<PNote>& laneNotes(const Arrangement& a) const {
        static const std::vector<PNote> none;
        if (!percLane()) return a.parts[(size_t) part_];
        const size_t k = (size_t) (part_ - kPercMixBase);
        return k < a.perc.size() ? a.perc[k] : none;
    }
    int lo = 48, hi = 84;
    double vz0 = 0, vz1 = 1;      // the part of the span you see (0..1)
    ZoomPill hZoom {false}, vZoom {true};   // 1.3: Sonotation's zoom
    bool drum = false;
    int tool = 0;
    Art artBrush = Art::Staccato;   // 1.18: what the ARTIC. tool paints
    std::set<std::pair<int, int>> artPainted;   // notes this drag already painted
    std::vector<Art> palette() const {   // Auto, then this instrument's articulations, the ones your library has first
        std::vector<Art> in, out;
        for (int a = 0; a < (int) Art::Count; ++a) if (artFitsPart(proxy(), (Art) a)) (proc.artInLibrary(proxy(), (Art) a) ? in : out).push_back((Art) a);
        std::vector<Art> v {Art::Auto}; v.insert(v.end(), in.begin(), in.end()); v.insert(v.end(), out.begin(), out.end());
        return v;
    }
    void setArt(const std::vector<Ref>& refs, Art a) {   // 1.18: these notes get this articulation (Auto: Batuta's again)
        if (refs.empty()) return;
        pushUndo();   // 1.83.2: kept
        for (auto& t : refs) if (auto* n = note(t)) n->art = a;
        for (auto& t : refs) touchBar(t.bar);
        recompute(false);
    }
    double snap = 0.25; bool quantAuto = false; juce::Point<float> lastMoveAt;   // 1.83.6: Auto: quantize finds the rhythm
    bool solo = true, loop = true;
    // drafts: your version of each bar, per instrument (kept until you press KEEP MY EDIT)
    std::map<int, std::map<int, BarEdit>> all;
    std::map<int, std::map<int, std::pair<Art, bool>>> artCache;   // bar -> note index -> (articulation, chosen by Batuta)
    Doc draftDoc;
    Arrangement draftArr;
    std::vector<Ref> selection;
    // dragging
    std::vector<double> dragAbs;   // 1.39: where each dragged note started (song beats)
    int dragMode = 0;   // 1 move, 2 resize, 3 draw a new note's length, 4 rubber band
    bool dragLive = false;   // 1.84.2: a move or a stretch starts only once the mouse really moves (a click on a note changed nothing)
    juce::Point<float> downAt;
    std::vector<std::pair<Ref, ENote>> dragFrom;
    bool rubber = false; juce::Rectangle<float> rubberRect;
    Ref velRef;
    float velDownY = 0; bool velSame = false, velBand = false;   // 1.40
    juce::Rectangle<float> velBandRect; std::vector<Ref> velBandKeep;
    std::vector<std::pair<Ref, int>> velFrom;   // the velocities when you grabbed them
    float modLast = -2, modLastV = 0; double modLastB = 0;
    std::array<juce::Rectangle<float>, 7> shapeChipR {}; std::array<Shape, 7> shapeChipK {}; bool chipPressed = false, chipDragging = false; Shape chipK = Shape::Auto;   // 1.52: the shapes you can drag onto a bar   // 1.52: modLast: -2 not drawing, -1 a new stroke, 0.5 drawing
    // 1.29: the sustain pedal lane
    bool pedalDragging = false; double pedalA = 0, pedalB = 0;
    double snapBeat(double b) const { const double st = stepLen(); return juce::jlimit(t0(), t1(), t0() + std::round((b - t0()) / st) * st); }
    // the presses between a and b become yours (as they are now), then `fn` changes them; bar by bar into your edit
    void pedalEdit(double a, double b, std::function<void(std::vector<std::pair<double, double>>&)> fn) {
        pushUndo();
        std::vector<std::pair<double, double>> v;
        for (auto& q : pianoPedal(draftDoc, draftArr, part_)) if (q.second > a + 1e-6 && q.first < b - 1e-6) v.push_back({std::max(a, q.first), std::min(b, q.second)});
        fn(v);
        const auto& s = song();
        for (int bar = s.barAt(a + 1e-6); bar < s.bars && s.barStart(bar) < b - 1e-6; ++bar) {
            ensureDraft(bar);
            auto& e = (*drafts())[bar];
            const double bs = s.barStart(bar), be = s.barStart(bar + 1);
            e.pedalMine = true; e.pedal.clear();
            for (auto& q : v) { const double x = std::max(bs, q.first), y = std::min(be, q.second); if (y > x + 1e-3) e.pedal.push_back({(float) (x - bs), (float) (y - bs)}); }
        }
        recompute(false);
        ed.toast(U8("Your pedal here (KEEP MY EDIT saves it). Right-click the lane for more."), 4);
    }
    void pedalMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader(U8("Sustain pedal in these bars"));
        m.addItem(1, U8("Batuta\xe2\x80\x99s: lifted and pressed again at each chord change"));
        m.addItem(2, "Every bar"); m.addItem(3, "Every 2 beats"); m.addItem(4, "Every beat");
        m.addSeparator(); m.addItem(5, "No pedal");
        ed.showMenu(m, where, [this] (int r) {
            if (r <= 0) return;
            if (r == 1) {   // back to Batuta's
                pushUndo();
                for (int b = bar0; b < std::min(song().bars, bar0 + span); ++b) { ensureDraft(b); auto& e = (*drafts())[b]; e.pedalMine = false; e.pedal.clear(); }
                recompute(false); return;
            }
            const auto& s = song();
            pedalEdit(t0(), t1(), [&s, r, this] (std::vector<std::pair<double, double>>& v) {
                v.clear();
                if (r == 5) return;
                for (int b = bar0; b < std::min(s.bars, bar0 + span); ++b) {
                    const double bs = s.barStart(b), bl = s.barLen(b), step = r == 2 ? bl : r == 3 ? 2.0 * s.beatLen(b) : s.beatLen(b);
                    for (double x = 0; x < bl - 1e-6; x += step) v.push_back({bs + x + 0.06, bs + std::min(bl, x + step) - 0.02});
                }
            });
        });
    }
    void paintPedal(juce::Graphics& g) {
        auto P = pedalLane();
        laneName(g, "PEDAL", P.getY() + 1); laneWell(g, P);
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, "CC64", juce::Rectangle<float>(card.getX() + 18, P.getY() + 11, 50, 12), juce::Justification::centredLeft);
        juce::Graphics::ScopedSaveState clip(g); g.reduceClipRegion(P.toNearestInt());
        const auto& s = song();
        for (auto& [a, b] : pianoPedal(draftDoc, draftArr, part_)) {
            if (b <= v0() || a >= v1()) continue;
            const int bar = s.barAt(a + 1e-6);
            auto it = drafts()->find(bar); const bool mine = it != drafts()->end() && it->second.pedalMine;
            auto r = juce::Rectangle<float>(xOf(a), P.getY() + 4, std::max(3.0f, xOf(b) - xOf(a)), P.getHeight() - 8);
            const auto c = mine ? acc(0xff7FE6FF) : acc(0xffFFC94A).withAlpha(0.75f);
            g.setColour(c.withAlpha(0.28f)); g.fillRoundedRectangle(r, 3);
            g.setColour(c); g.drawRoundedRectangle(r, 3, 1.2f);
            g.fillRect(r.getX(), r.getY(), 2.0f, r.getHeight());   // where it goes down
        }
        if (pedalDragging) {
            const double a = std::min(pedalA, pedalB), b = std::max(pedalA, pedalB);
            auto r = juce::Rectangle<float>(xOf(a), P.getY() + 3, std::max(2.0f, xOf(b) - xOf(a)), P.getHeight() - 6);
            g.setColour(acc(0xff7FE6FF).withAlpha(0.45f)); g.fillRoundedRectangle(r, 3);
        }
        for (int b = bar0; b < std::min(s.bars, bar0 + span); ++b) { auto it = drafts()->find(b); if (it != drafts()->end() && it->second.pedalMine && it->second.pedal.empty()) { g.setColour(dim); g.setFont(mono(9)); tDrawText(g, "no pedal", juce::Rectangle<float>(xOf(s.barStart(b)) + 6, P.getY(), 80, P.getHeight()), juce::Justification::centredLeft); } }
        if (P.contains(mouse) && !pedalDragging) {
            const juce::String t = U8("drag: a press \xc2\xb7 click: take it away \xc2\xb7 right-click: more");
            auto lr = juce::Rectangle<float>(std::min(mouse.x + 12, P.getRight() - textWidth(mono(10), t) - 14), P.getY() - 24, textWidth(mono(10), t) + 14, 20);
            g.setColour(raised); g.fillRoundedRectangle(lr, 4); g.setColour(line2); g.drawRoundedRectangle(lr, 4, 1);
            g.setColour(cT()); g.setFont(mono(10)); tDrawText(g, t, lr, juce::Justification::centred);
        }
    }
    ShapeEditor shapes;

    // 1.16: the drums' rows, flourish notes, undo, the clipboard
    struct DRow { int pitch = 36; Art art = Art::Hit; juce::String name; };
    std::vector<DRow> drows;
    bool rowsByArt = false;      // the library has a key per articulation: the rows are its articulations
    Art brush = Art::Hit;        // what a click paints (rows by sound): hit, accent, flam, roll
    bool glue = false;           // 1.18: painting across steps makes one long note on that row
    std::vector<Art> brushArts() const {
        if (part_ == Ti) return {Art::Hit, Art::Marcato, Art::Roll};
        std::vector<Art> v {Art::Hit, Art::Marcato, Art::Flam, Art::Roll};
        if (const ArtMap* m = outMap(); m && m->value[(size_t) Art::Choke] >= 0) v.push_back(Art::Choke);
        return v;
    }
    int laneOutput() const { const auto& d = proc.doc(); return percLane() ? percOutput(d, part_ - kPercMixBase) : outputOfPart(d, part_); }
    const ArtMap* outMap() const { const auto& d = proc.doc(); const int o = laneOutput(); return o >= 0 ? proc.map(outputAt(d, o).mapId) : nullptr; }
    juce::String brushKey(Art a) const {   // the library's key for it, when it has one
        const ArtMap* m = outMap(); if (m == nullptr || m->by == SwitchBy::None) return {};
        const int v = m->value[(size_t) a]; if (v < 0) return a == Art::Roll ? juce::String(U8(" \xc2\xb7 as fast hits")) : juce::String();
        return m->by == SwitchBy::KeySwitch || m->by == SwitchBy::Note ? U8(" \xc2\xb7 ") + noteNameLogic(v) : juce::String();
    }
    std::map<int, std::set<int>> flourishAt;   // bar -> note indices that are the flourish (Batuta's)
    struct UndoStep { std::map<int, std::map<int, BarEdit>> all; std::vector<Ref> sel; };
    std::vector<UndoStep> undos, redos;
    std::vector<std::pair<double, ENote>> clip;   // absolute beat, note
    bool autoKeep = false, unkept = false;   // 1.82: in the score, edits are kept as you make them (Cmd+Z undoes)
    void pushUndo() { unkept = true; undos.push_back({all, selection}); if (undos.size() > 100) undos.erase(undos.begin()); redos.clear(); }
    void undo() { fig.on = false; if (undos.empty()) { ed.toast("Nothing to undo in the close-up.", 3); return; } redos.push_back({all, selection}); all = undos.back().all; selection = undos.back().sel; undos.pop_back(); recompute(false); }
    void redo() { if (redos.empty()) return; undos.push_back({all, selection}); all = redos.back().all; selection = redos.back().sel; redos.pop_back(); recompute(false); }
    static juce::String drumSoundName(int k) {
        static const std::map<int, const char*> gm = {{35, "Bass drum 2"}, {36, "Bass drum"}, {37, "Side stick"}, {38, "Snare"}, {39, "Clap"}, {40, "Snare (rim)"}, {41, "Floor tom low"},
            {42, "Hi-hat closed"}, {43, "Floor tom"}, {44, "Hi-hat pedal"}, {45, "Low tom"}, {46, "Hi-hat open"}, {47, "Mid tom"}, {48, "High-mid tom"}, {49, "Crash"}, {50, "High tom"},
            {51, "Ride"}, {52, "China"}, {53, "Ride bell"}, {54, "Tambourine"}, {55, "Splash"}, {56, "Cowbell"}, {57, "Crash 2"}, {59, "Ride 2"}};
        auto it = gm.find(k); return it != gm.end() ? juce::String(it->second) + "  " + noteNameLogic(k) : noteNameLogic(k);
    }
    void buildDrumRows() {
        drows.clear(); rowsByArt = false;
        const auto& d = proc.doc();
        if (part_ == Ti) {   // the timpani: one row per note it reaches, high on top
            // 1.84.2: the rows a timpani really has (D2 to A3, MIDI 38 to 57) within the range you gave it in Backstage, and every
            // note it plays: a library's whole key range (yours: up to B5) made 48 rows of names on top of each other
            int lo = std::max(part(Ti).low, 38), hi = std::min(part(Ti).high, 57);
            if (hi - lo < 4) { lo = part(Ti).low; hi = std::min(part(Ti).high, lo + 19); }
            for (auto& [b, e] : *drafts()) for (auto& nn : e.list) { lo = std::min(lo, nn.pitch); hi = std::max(hi, nn.pitch); }
            for (int k = hi; k >= lo; --k) drows.push_back({k, Art::Hit, noteNameLogic(k)});
        } else if (percLane()) {   // 1.23: a percussion-section instrument: one row per sound it has (its hit, its other sound, its roll or effect)
            static const char* nm[3] = {"Hit", "Other sound", "Roll / effect"};
            for (int k = 0; k < 3; ++k) {
                const int key = pdef()->keys[(size_t) k];
                if (key < 0) continue;
                bool dup = false; for (auto& r : drows) dup |= r.pitch == key; if (dup) continue;
                drows.push_back({key, k == 2 ? Art::Roll : Art::Hit, juce::String(nm[k]) + "  " + noteNameLogic(key)});
            }
        } else {
            const int o = outputOfPart(d, part_);
            const ArtMap* m = outMap();
            const int base = std::max(0, part(part_).hits[0]);
            if (m != nullptr && m->by == SwitchBy::Note) {   // each articulation its own key (Symphony Series and the like)
                rowsByArt = true;
                const Art order[] = {Art::Hit, Art::Marcato, Art::Edge, Art::Flam, Art::Roll, Art::Swell, Art::Choke};
                const bool hasHit = m->value[(size_t) Art::Hit] >= 0;
                for (Art a : order) {
                    const int v = m->value[(size_t) a];
                    const bool fake = v < 0 && hasHit && (a == Art::Roll || a == Art::Flam);   // Batuta plays them with the hit key
                    if (v < 0 && !fake) continue;
                    const juce::String nm = a == Art::Marcato ? "Accent" : a == Art::Swell ? "Crescendo roll" : a == Art::Hit ? "Hit" : juce::String(artName(a));
                    drows.push_back({base, a, nm + "  " + (fake ? (a == Art::Roll ? juce::String("(fast hits)") : juce::String("(grace note)")) : noteNameLogic(v))});
                }
                if (drows.empty()) rowsByArt = false;
            }
            if (!rowsByArt) {   // a kit: the sounds this slot plays, on the keys Backstage sends them to
                static const std::map<int, std::array<const char*, 3>> names = {{Bd, {{"Bass drum", "Bass drum 2", "Bass drum"}}}, {Sn, {{"Snare", "Rim shot", "Side stick"}}},
                                                                               {Cy, {{"Crash", "Crash 2", "Ride"}}}, {Tm, {{"Low tom", "Mid tom", "High tom"}}}};
                const auto& h = part(part_).hits;
                std::vector<int> order = {0, 1, 2};
                if (part_ == Tm) order = {2, 1, 0};   // the high tom on top
                for (int k : order) {
                    if (h[(size_t) k] < 0) continue;
                    bool dup = false; for (auto& r : drows) dup |= r.pitch == h[(size_t) k]; if (dup) continue;
                    const int mine = o >= 0 ? outputAt(d, o).drumNotes[(size_t) k] : -1;
                    auto it = names.find(part_);
                    const juce::String nm = it != names.end() ? juce::String(it->second[(size_t) k]) : drumSoundName(h[(size_t) k]).upToFirstOccurrenceOf("  ", false, false);
                    drows.push_back({h[(size_t) k], Art::Hit, nm + "  " + noteNameLogic(mine >= 0 ? mine : h[(size_t) k]) + (mine >= 0 ? juce::String(U8(" \xe2\x9c\x93")) : juce::String())});
                }
            }
        }
        // notes that are on none of these rows (from an older edit, a fill): a row of their own, so nothing is hidden
        for (auto& [b, e] : *drafts()) for (auto& n : e.list) if (rowOf(n) < 0) drows.push_back({n.pitch, rowsByArt ? hitOf(n.art) : Art::Hit, drumSoundName(n.pitch)});
        auto ba = brushArts(); if (std::find(ba.begin(), ba.end(), brush) == ba.end()) brush = Art::Hit;
    }
    // 1.18: glued steps: the hits you picked that follow each other on one row become one long note (the library holds that
    // key: a flam, a roll, any sound you want to keep going); Shift+G cuts a long note back into steps
    void glueSel() {
        if (selection.size() < 2) { ed.toast(U8("Pick the steps to glue (drag around them), then G. Or switch GLUE on and paint across the steps."), 5); return; }
        pushUndo();
        int glued = 0;
        std::map<int, std::vector<int>> byBar; for (auto& r : selection) byBar[r.bar].push_back(r.idx);
        for (auto& [bar, idx] : byBar) {
            auto& l = (*drafts())[bar].list;
            std::vector<int> ix = idx; std::sort(ix.begin(), ix.end(), [&] (int a, int b) { const int ra = rowOf(l[(size_t) a]), rb = rowOf(l[(size_t) b]); return ra != rb ? ra < rb : l[(size_t) a].start < l[(size_t) b].start; });
            std::vector<int> drop;
            for (size_t k = 1; k < ix.size(); ++k) {
                auto& a = l[(size_t) ix[k - 1]]; const auto& b = l[(size_t) ix[k]];
                if (rowOf(a) != rowOf(b) || b.start > a.start + a.len + stepLen() * 0.6) continue;
                a.len = std::max(a.len, b.start + b.len - a.start); drop.push_back(ix[k]); ix[k] = ix[k - 1]; ++glued;
            }
            std::sort(drop.rbegin(), drop.rend()); drop.erase(std::unique(drop.begin(), drop.end()), drop.end());
            for (int i : drop) l.erase(l.begin() + i);
            (*drafts())[bar].notes = true;
        }
        selection.clear(); recompute(false);
        ed.toast(glued > 0 ? U8("Glued: one note across those steps. Shift+G cuts it apart again.") : U8("Nothing to glue: pick steps next to each other on the same row."), 4);
    }
    void unglueSel() {
        pushUndo();
        int cut = 0; const double st = stepLen();
        std::map<int, std::vector<int>> byBar; for (auto& r : selection) byBar[r.bar].push_back(r.idx);
        for (auto& [bar, idx] : byBar) {
            auto& l = (*drafts())[bar].list; std::vector<ENote> add; std::vector<int> drop;
            for (int i : idx) { const auto n = l[(size_t) i]; if (n.len <= st * 1.05) continue; for (double t = 0; t < n.len - 1e-6; t += st) { ENote x = n; x.start = n.start + t; x.len = std::min(st, n.len - t) * 0.9; add.push_back(x); } drop.push_back(i); ++cut; }
            std::sort(drop.rbegin(), drop.rend()); for (int i : drop) l.erase(l.begin() + i);
            l.insert(l.end(), add.begin(), add.end()); (*drafts())[bar].notes = true;
        }
        selection.clear(); recompute(false);
        ed.toast(cut > 0 ? U8("Cut back into single steps.") : U8("Pick a glued (long) note first, then Shift+G."), 3);
    }
    void selectAll() { selection.clear(); for (auto& [b, e] : *drafts()) if (b >= bar0 && b < bar0 + span) for (int i = 0; i < (int) e.list.size(); ++i) selection.push_back({b, i}); repaint(); }
    bool copySel() {
        clip.clear();
        for (auto& r : selection) if (auto* n = note(r)) clip.push_back({song().barStart(r.bar) + n->start, *n});
        std::sort(clip.begin(), clip.end(), [] (auto& a, auto& b) { return a.first < b.first; });
        if (clip.empty()) { ed.toast("Pick notes first (drag around them, or Cmd+A).", 3); return false; }
        ed.toast(juce::String((int) clip.size()) + (clip.size() == 1 ? " note copied." : " notes copied.") + U8(" Cmd+V pastes where the mouse is (or at the playhead)."), 4);
        return true;
    }
    double pasteBeat() const {
        if (roll().contains(mouse)) { double b = beatAt(mouse.x); const int bar = song().barAt(b + 1e-6); return snap > 0 ? song().barStart(bar) + std::floor((b - song().barStart(bar)) / snap + 1e-9) * snap : b; }
        const double ph = proc.playheadBeat(); if (ph >= v0() && ph < v1()) return ph;
        return v0();
    }
    // notes put at absolute beats, each into its own bar (anything past the song's end is left out)
    std::vector<Ref> insertAbs(const std::vector<std::pair<double, ENote>>& notes) {
        std::vector<Ref> out;
        for (auto& [at, n0] : notes) {
            if (at < 0 || at >= song().length() - 1e-6) continue;
            const int bar = song().barAt(at + 1e-6);
            ensureDraft(bar);
            auto& e = (*drafts())[bar]; ENote n = n0; n.start = at - song().barStart(bar);
            e.list.push_back(n); e.notes = true; out.push_back({bar, (int) e.list.size() - 1});
        }
        return out;
    }
    void removeRefs(const std::vector<Ref>& refs) {
        std::map<int, std::vector<int>> byBar; for (auto& r : refs) byBar[r.bar].push_back(r.idx);
        for (auto& [bar, idx] : byBar) { std::sort(idx.rbegin(), idx.rend()); auto& l = (*drafts())[bar].list; for (int i : idx) if (i >= 0 && i < (int) l.size()) l.erase(l.begin() + i); touchBar(bar); }
    }
    void pasteAt(double at) {
        if (clip.empty()) { ed.toast("Copy notes first (Cmd+C).", 3); return; }
        pushUndo();
        std::vector<std::pair<double, ENote>> v; for (auto& [t, n] : clip) v.push_back({at + (t - clip.front().first), n});
        selection = insertAbs(v);
        recompute(false);
    }
    void duplicateSel() {
        if (selection.empty()) { ed.toast("Pick notes first, then Cmd+D puts a copy right after them.", 3); return; }
        double a = 1e18, z = -1; std::vector<std::pair<double, ENote>> v;
        for (auto& r : selection) if (auto* n = note(r)) { const double st = song().barStart(r.bar) + n->start; a = std::min(a, st); z = std::max(z, st + n->len); v.push_back({st, *n}); }
        if (v.empty()) return;
        const double beat = song().beatLen(song().barAt(a + 1e-6));
        const double len = std::max(beat, std::ceil((z - a) / beat - 1e-6) * beat);   // by whole beats
        pushUndo();
        for (auto& x : v) x.first += len;
        selection = insertAbs(v);
        recompute(false);
    }
    void quantizeSel() {
        const double q = stepLen();
        std::vector<Ref> targets = selection;
        if (targets.empty()) {   // 1.59: every note you see, Batuta's too (before: only bars you had already edited, so it often did nothing)
            for (int b = bar0; b < std::min(song().bars, bar0 + span); ++b) ensureDraft(b);
            for (auto& [b, e] : *drafts()) if (b >= bar0 && b < bar0 + span) for (int i = 0; i < (int) e.list.size(); ++i) targets.push_back({b, i});
        }
        if (targets.empty()) return;
        pushUndo();
        std::vector<std::pair<double, ENote>> v;
        for (auto& r : targets) if (auto* n = note(r)) {
            const double st = song().barStart(r.bar) + n->start, a = std::round(st / q) * q;
            ENote m = *n; const double en = std::round((st + n->len) / q) * q; m.len = std::max(q, en - a);   // 1.83.6: its end on the grid too
            v.push_back({a, m});
        }
        removeRefs(targets);
        const bool keepSel = !selection.empty();
        auto refs = insertAbs(v);
        selection = keepSel ? refs : std::vector<Ref> {};
        recompute(false);
        ed.toast(juce::String((int) v.size()) + " notes quantized to " + juce::String(q == 1 ? "quarters" : q == 0.5 ? "eighths" : q == 0.25 ? "sixteenths" : q == 0.125 ? "32nds" : "triplets") + ". Cmd+Z undoes it.", 3);
        if (autoKeep) { unkept = false; keepEdit(true); }   // 1.83.6: kept at once (as the other edits in its row)
    }
    // 1.74 Find the rhythm: the picked notes (none picked: every note you see), starts and lengths
    void findRhythmSel() {
        std::vector<Ref> targets = selection;
        if (targets.empty()) {
            for (int b = bar0; b < std::min(song().bars, bar0 + span); ++b) ensureDraft(b);
            for (auto& [b, e] : *drafts()) if (b >= bar0 && b < bar0 + span) for (int i = 0; i < (int) e.list.size(); ++i) targets.push_back({b, i});
        }
        if (targets.empty()) return;
        std::vector<double> a, z; std::vector<ENote> ns;
        for (auto& r : targets) if (auto* n = note(r)) { const double st = song().barStart(r.bar) + n->start; a.push_back(st); z.push_back(st + n->len); ns.push_back(*n); }
        if (ns.empty()) return;
        const auto R = findRhythm(song(), a, z, true);
        pushUndo();
        std::vector<std::pair<double, ENote>> v;
        for (size_t k = 0; k < ns.size(); ++k) { ENote n = ns[k]; n.len = std::max(1.0 / 64, R.ends[k] - R.starts[k]); v.push_back({R.starts[k], n}); }
        removeRefs(targets);
        const bool keepSel = !selection.empty();
        auto refs = insertAbs(v);
        selection = keepSel ? refs : std::vector<Ref> {};
        recompute(false);
        juce::String t;
        std::set<std::string> kinds; for (auto& p : R.picks) if (p.used && p.points != 1) kinds.insert(rhythmSays(p));
        for (auto& k : kinds) { if (t.isNotEmpty()) t << ", "; t << juce::String(k); }
        ed.toast("Found the rhythm" + (t.isNotEmpty() ? ": " + t : juce::String()) + ". Cmd+Z undoes it.", 4);
    }
    void nudgeSel(double by) {
        if (selection.empty()) return;
        pushUndo();
        std::vector<std::pair<double, ENote>> v;
        for (auto& r : selection) if (auto* n = note(r)) v.push_back({std::max(0.0, song().barStart(r.bar) + n->start + by), *n});
        removeRefs(selection);
        selection = insertAbs(v);
        recompute(false);
    }
    // 1.71.3: an instrument with its second track playing: second_ shows and edits "Violin I 2" (the tune), else the
    // instrument's own part (the rhythm). Each keeps its own drafts and its own edits
    bool second_ = false;
    static constexpr int kSecondKey = 1 << 20;
    int key() const { return part_ + (second_ ? kSecondKey : 0); }
    bool splitHere() const { return !percLane() && part_ >= 0 && part_ < kParts && proc.secondPlaying(part_); }
    int soloWhich() const { return splitHere() ? (second_ ? 2 : 1) : 0; }
    Arrangement baseArr;   // 1.71.3: the song's notes for the track shown (with its second track: the rhythm, or the tune)
    const Arrangement& base() const { return splitHere() ? baseArr : proc.arrangement(); }
    Arrangement viewArr(const Doc& doc) const {   // the arrangement of the track shown
        if (!splitHere()) return arrangeDoc(doc);
        Doc vd = doc; if (second_) vd.plan.editsSecond = true; else vd.plan.rhythmWins = true;
        Arrangement a = arrangeDoc(vd);
        if (second_) {   // the second track plays only where the instrument has both the rhythm and the tune
            auto& v = a.parts[(size_t) part_];
            v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& n) { const int si = sectionAt(vd.plan, vd.song.barAt(n.start + 1e-6)); return si < 0 || !sharedWithLead(vd.plan, vd.plan.sections[(size_t) si], part_); }), v.end());
        }
        return a;
    }
    void auditSet(const char* w, int v) override {
        if (juce::String(w) == "second") setSecond(v != 0);
        if (juce::String(w) == "runtest") {   // 1.83.6: the tests: a run over the second beat to the third of the first bar you see, then its last note moved
            const auto& s = song(); const double a = s.barStart(bar0) + 1, z = s.barStart(bar0) + 3;
            auto dump = [&] (const char* t) { juce::String o = t; for (auto& r : selection) if (auto* n = note(r)) o << " " << n->pitch << "@" << juce::String(s.barStart(r.bar) + n->start - s.barStart(bar0), 3); std::printf("%s\n", o.toRawUTF8()); };
            if (v == 1) { figPick = 1; repaint(); return; }
            writeFigure(1, v == 2 ? 0.25 : 0.0, a, z); dump("RUN");
            if (!selection.empty()) {
                const Ref last = selection.back(); ENote* n = note(last); const double from = s.barStart(last.bar) + n->start;
                n->pitch += 3; n->start += 0.5;
                if (refitRun(from, last)) dump("REFIT"); else std::printf("REFIT none\n");
                Ref first = selection.front(); ENote* f = note(first); const double ff = s.barStart(first.bar) + f->start; f->pitch -= 2;
                if (refitRun(ff, first)) dump("REFIT1"); else std::printf("REFIT1 none\n");
            }
            repaint();
        }
    }   // 1.71.3: the tests
    void setSecond(bool v) {
        if (v == second_) return;
        second_ = v; selection.clear(); artCache.clear(); flourishAt.clear();
        recompute(true);
        if (proc.auditioning() && hearingAll) hear(true);
        repaint();
    }
    void secondOnly() { ed.toast(laneName() + U8(" 2 follows ") + laneName() + U8("'s mod wheel, shapes and pedal: change them on ") + laneName() + U8(". Here: its notes, their articulations and velocities.")); }
    std::map<int, BarEdit>* drafts() { return &all[key()]; }
    const std::map<int, BarEdit>* drafts() const { auto it = all.find(key()); static const std::map<int, BarEdit> none; return it == all.end() ? &none : &it->second; }
    ENote* note(const Ref& r) {
        auto it = drafts()->find(r.bar);
        if (it == drafts()->end() || r.idx < 0 || r.idx >= (int) it->second.list.size()) return nullptr;
        return &it->second.list[(size_t) r.idx];
    }
    bool isSelected(const Ref& r) const { return std::find(selection.begin(), selection.end(), r) != selection.end(); }

    // the draft for a bar: your kept edit, or Batuta's notes
    void ensureDraft(int bar) {
        auto& m = *drafts();
        if (m.count(bar)) return;
        BarEdit e; e.part = part_; e.bar = bar; e.second = second_;   // (a percussion-section instrument: kPercMixBase + k)
        if (const BarEdit* kept = proc.doc().plan.editAt(part_, bar, second_)) e = *kept;
        if (!e.notes) fillFromArrangement(e, base());
        m[bar] = e;
    }
    void fillFromArrangement(BarEdit& e, const Arrangement& a) {
        e.list.clear();
        auto& fl = flourishAt[e.bar]; fl.clear();
        const double bs = song().barStart(e.bar), be = song().barStart(e.bar + 1);
        for (auto& n : laneNotes(a)) if (n.start >= bs - 1e-6 && n.start < be - 1e-6) {
            ENote x; x.start = n.start - bs; x.len = n.len; x.pitch = n.pitch; x.vel = n.vel; x.art = Art::Auto;
            if (n.flourish) fl.insert((int) e.list.size());   // 1.16: the flourish, shown in gold
            e.list.push_back(x);
        }
    }
    void touch() { for (auto& r : selection) { auto it = drafts()->find(r.bar); if (it != drafts()->end()) it->second.notes = true; } }
    void touchBar(int bar) { auto it = drafts()->find(bar); if (it != drafts()->end()) it->second.notes = true; }

    // rebuild the draft song: your drafts on top of the document
    void recompute(bool newView) {
        const auto& s = song();
        drum = percLane() ? !tunedPerc() : (isDrum(part_) || part_ == Ti);   // 1.17: the timpani too; 1.23: the percussion section's untuned instruments
        if (splitHere()) baseArr = viewArr(proc.doc());   // 1.71.3
        for (int b = bar0; b < std::min(s.bars, bar0 + span); ++b) ensureDraft(b);
        draftDoc = proc.doc();
        for (auto& [p, bars] : all) for (auto& [b, e] : bars) {
            const BarEdit* k = proc.doc().plan.editAt(e.part, b, e.second);
            if (k && k->shapesMine) e.shape = k->shape;   // 1.39: a shape you moved (it's in your shapes now): not the bar's old one again
            BarEdit x = e; x.shapesMine = k && k->shapesMine; draftDoc.plan.setEdit(x);
        }
        draftArr = viewArr(draftDoc);   // 1.71.3: the track shown (an instrument with its second track: its rhythm, or the tune); 1.23: the percussion section is written by arrangeDoc; 1.69.4: and the effects you recorded (an orchestra instrument's close-up showed no effect notes: it used the plain arrangement)
        if (drum) buildDrumRows();
        // bars that are still Batuta's follow the new arrangement; remember each note's articulation
        for (auto& [b, e] : *drafts()) {
            if (!e.notes) fillFromArrangement(e, draftArr);
            auto& cache = artCache[b]; cache.clear();
            const double bs = s.barStart(b);
            for (int i = 0; i < (int) e.list.size(); ++i) {
                const auto& n = e.list[(size_t) i];
                for (auto& an : laneNotes(draftArr)) if (std::abs(an.start - (bs + n.start)) < 1e-4 && an.pitch == n.pitch) { cache[i] = {an.art, an.artAuto && n.art == Art::Auto}; break; }
            }
        }
        if (!newView && proc.auditioning() && proc.previewing() && hearingAll) refreshPending = true;   // 1.17: heard while it plays (1.18: at most every 150 ms)
        if (newView) {
            int mn = 128, mx = -1;
            for (auto& [b, e] : *drafts()) if (b >= bar0 && b < bar0 + span) for (auto& n : e.list) { mn = std::min(mn, n.pitch); mx = std::max(mx, n.pitch); }
            const auto& d = part(proxy());
            if (drum) buildDrumRows();
            if (mx < 0) { mn = drum ? 35 : tunedPerc() ? (pdef()->low + pdef()->high) / 2 - 8 : (d.comfortLow + d.comfortHigh) / 2 - 8; mx = mn + 16; }
            lo = std::max(0, mn - 4); hi = std::min(127, mx + 4);
            while (hi - lo < 18) { if (lo > 0) --lo; if (hi < 127) ++hi; }
            selection.clear();
            vz0 = 0; vz1 = 1;
        }
        repaint();
    }
    bool dirty() const {
        for (auto& [p, bars] : all) for (auto& [b, e] : bars) {
            const BarEdit* kept = proc.doc().plan.editAt(e.part, b, e.second);   // 1.71.3: its own track's edit
            const bool mineNow = !e.empty();
            if (!kept) { if (mineNow) return true; continue; }
            if (kept->notes != e.notes || kept->shape != e.shape || kept->cc != e.cc || kept->vol != e.vol || kept->pedalMine != e.pedalMine || kept->pedal != e.pedal) return true;
            if (e.notes) {
                if (kept->list.size() != e.list.size()) return true;
                for (size_t i = 0; i < e.list.size(); ++i) { const auto& a = kept->list[i]; const auto& z = e.list[i]; if (a.start != z.start || a.len != z.len || a.pitch != z.pitch || a.vel != z.vel || a.art != z.art) return true; }
            }
        }
        return false;
    }
    bool pinnedHere() const { for (int b = bar0; b < bar0 + span; ++b) if (proc.doc().plan.editAt(part_, b, second_)) return true; return false; }
    Shape shapeInView() const {
        Shape s = Shape::Count;
        for (int b = bar0; b < bar0 + span && b < song().bars; ++b) { auto it = drafts()->find(b); const Shape k = it == drafts()->end() ? Shape::Auto : it->second.shape; if (s == Shape::Count) s = k; else if (s != k) return Shape::Count; }
        return s;
    }

    // ---- notes under the mouse
    Ref noteAt(juce::Point<float> p) const {
        const auto& s = song();
        for (auto& [bar, e] : *drafts()) {
            if (bar < bar0 || bar >= bar0 + span) continue;
            for (int i = (int) e.list.size() - 1; i >= 0; --i) {
                const auto& n = e.list[(size_t) i];
                auto r = juce::Rectangle<float>(xOf(s.barStart(bar) + n.start), yNote(n), std::max(6.0f, xOf(s.barStart(bar) + n.start + n.len) - xOf(s.barStart(bar) + n.start)), rowH());
                if (r.expanded(1, 1).contains(p)) return {bar, i};
            }
        }
        return {};
    }
    bool nearRightEdge(const Ref& r, float x) const {
        auto it = drafts()->find(r.bar); if (it == drafts()->end()) return false;
        const auto& n = it->second.list[(size_t) r.idx];
        return std::abs(xOf(song().barStart(r.bar) + n.start + n.len) - x) < 6;
    }
    Ref nearestNote(float x) const {
        Ref best; float bd = 10;
        for (auto& [bar, e] : *drafts()) {
            if (bar < bar0 || bar >= bar0 + span) continue;
            for (int i = 0; i < (int) e.list.size(); ++i) { const float d = std::abs(xOf(song().barStart(bar) + e.list[(size_t) i].start) + 3 - x); if (d < bd) { bd = d; best = {bar, i}; } }
        }
        return best;
    }
    double snapped(double beat, int bar) const {
        if (snap <= 0) return beat;
        const double bs = song().barStart(bar);
        return bs + std::round((beat - bs) / snap) * snap;
    }

    // 1.16: the drums' steps: click a step to add a hit (Shift: an accent), click a hit to take it away; drag to paint
    int seqPaint = 0;   // 1 adding, -1 removing
    std::set<std::pair<int, long>> seqDone;
    void seqAt(juce::Point<float> p, bool accent) {
        const double st = stepLen();
        const double b = std::clamp(beatAt(p.x), t0(), t1() - 1e-6);
        const int bar = song().barAt(b + 1e-6);
        ensureDraft(bar);
        const double within = b - song().barStart(bar);
        const double cell = std::floor(within / st + 1e-9) * st;
        const int row = rowAt(p.y);
        if (row < 0) return;
        const DRow R = drows[(size_t) row];
        const std::pair<int, long> key {row, (long) std::lround((song().barStart(bar) + cell) * 960.0)};
        if (seqDone.count(key)) return;
        seqDone.insert(key);
        auto& ed2 = (*drafts())[bar];
        int found = -1;
        for (int i = 0; i < (int) ed2.list.size(); ++i) { const auto& n = ed2.list[(size_t) i]; if (rowOf(n) == row && n.start < cell + st - 1e-6 && n.start + std::max(n.len, 1e-3) > cell + 1e-6) { found = i; break; } }
        if (seqPaint == 0) seqPaint = found >= 0 && !accent ? -1 : 1;
        const Art a = rowsByArt ? R.art : (accent ? Art::Marcato : brush);
        if (seqPaint < 0 && found >= 0) ed2.list.erase(ed2.list.begin() + found);
        else if (seqPaint > 0) {
            if (found >= 0) { auto& n = ed2.list[(size_t) found]; if (accent) n.vel = 124; if (!rowsByArt && a != Art::Hit) n.art = a; }
            else {
                // a roll painted across steps is one roll: it grows from the step before
                if ((glue || (a == Art::Roll && !rowsByArt)) && seqDone.size() > 1)   // 1.18: GLUE (and a roll): painting on grows the note you're painting
                    for (auto& n : ed2.list) if (rowOf(n) == row && std::abs(n.start + n.len - cell) < 0.02 * st + 0.02 && (glue || n.art == Art::Roll)) { n.len = cell + st - n.start; ed2.notes = true; return; }
                lastStep = {bar, cell, row};
                ENote n; n.start = cell; n.len = (a == Art::Roll || glue) ? st : st * 0.9; n.pitch = R.pitch; n.vel = (accent || a == Art::Marcato) ? 122 : 100;
                n.art = a == Art::Hit ? Art::Auto : a;
                ed2.list.push_back(n);
                lastStep = {bar, cell, row};
            }
        }
        ed2.notes = true;
        selection.clear();
    }
    struct LastStep { int bar = -1; double cell = 0; int row = -1; } lastStep;
    int figPick = 0; double figA = 0, figB = 0;   // 1.83.6: a run waiting for where it goes
    void rollDown(const juce::MouseEvent& e) {
        downAt = e.position;
        if (figPick > 0) { figA = figB = snapBeat(beatAt(e.position.x)); dragMode = 7; repaint(); return; }
        if (drum && tool != 2) {
            pushUndo(); seqPaint = 0; seqDone.clear(); lastStep = {}; seqAt(e.position, e.mods.isShiftDown()); dragMode = 5; recompute(false);
            // 1.17: you hear the step you clicked (while HEAR IT plays, the change goes into it at once instead)
            if (seqPaint > 0 && lastStep.bar >= 0 && !proc.auditioning() && !proc.hostPlaying()) {   // 1.18: only that hit, on its own output (no restart of the others)
                const double at = song().barStart(lastStep.bar) + lastStep.cell;
                proc.tapStep(draftDoc, part_, at, at + stepLen());
            }
            return;
        }
        if (tool == 3 && !drum) {   // 1.18: paint the articulation: a note (all you picked, if it's one of them), across notes as you drag, or a box
            pushUndo(); artPainted.clear();
            const Ref r0 = noteAt(e.position);
            if (r0.bar >= 0) {
                std::vector<Ref> t = isSelected(r0) ? selection : std::vector<Ref> {r0};
                for (auto& x : t) artPainted.insert({x.bar, x.idx});
                setArt(t, artBrush); dragMode = 6; return;
            }
            dragMode = 4; rubber = true; rubberRect = {e.position, e.position}; selection.clear(); artBox = true;
            repaint(); return;
        }
        const Ref r = noteAt(e.position);
        if (e.mods.isPopupMenu() && r.bar >= 0) {   // 1.18: right-click a note: its articulation (all you picked, if it's one of them)
            const std::vector<Ref> t = isSelected(r) ? selection : std::vector<Ref> {r};
            pushUndo(); artMenu(juce::Rectangle<float>(e.position.x, e.position.y, 1, 1), t); return;
        }
        if (tool == 2 || tool == 1 || r.bar >= 0) pushUndo();
        if (tool == 2) { if (r.bar >= 0) { auto& l = (*drafts())[r.bar].list; l.erase(l.begin() + r.idx); touchBar(r.bar); selection.clear(); recompute(false); } return; }
        const bool add = tool == 1 || (tool == 0 && e.getNumberOfClicks() > 1 && r.bar < 0);
        if (add && r.bar < 0 && beatAt(e.position.x) >= t1()) { ed.toast(U8("That's the next section: put the note in this one and stretch it to here to let it ring on."), 5); return; }   // 1.69.15
        if (add && r.bar < 0) {
            const double b = std::clamp(beatAt(e.position.x), t0(), t1() - 0.01);
            const int bar = song().barAt(b + 1e-6);
            ensureDraft(bar);
            auto& ed2 = (*drafts())[bar];
            ENote n; n.start = std::max(0.0, std::min(song().barLen(bar) - 0.05, (snap > 0 ? std::floor((b - song().barStart(bar)) / snap) * snap : b - song().barStart(bar))));
            n.len = snap > 0 ? snap : 0.5; n.pitch = pitchAt(e.position.y); n.vel = 96;
            ed2.list.push_back(n); ed2.notes = true;
            selection = {{bar, (int) ed2.list.size() - 1}};
            dragMode = 3; dragFrom = {{selection[0], n}};
            hearNote(n.pitch, n.vel);   // 1.52: you hear the note you place
            repaint(); return;
        }
        if (r.bar >= 0) {
            if (e.mods.isShiftDown()) { if (isSelected(r)) selection.erase(std::find(selection.begin(), selection.end(), r)); else selection.push_back(r); }
            else if (!isSelected(r)) selection = {r};
            dragMode = nearRightEdge(r, e.position.x) ? 2 : 1; dragLive = false;
            dragFrom.clear(); dragAbs.clear(); for (auto& s : selection) if (auto* n = note(s)) dragFrom.push_back({s, *n});
            heardDp = 0; heardAt = -1; if (auto* n0 = note(r)) { heardAt = song().barStart(r.bar) + n0->start; hearNote(n0->pitch, n0->vel, artOf(r)); }   // 1.52: and the note you pick up (1.53: or stretch)
            repaint(); return;
        }
        if (!e.mods.isShiftDown()) selection.clear();
        dragMode = 4; rubber = true; rubberRect = {e.position, e.position};
        repaint();
    }
    bool artBox = false;
    int heardDp = 0; double heardAt = -1;
    void hearNote(int pitch, int vel, Art art = Art::Auto) { if (!drum && !proc.auditioning()) proc.tapNote(draftDoc, part_, pitch, std::max(70, vel), second_, art); }   // 1.75.1: on the track you edit, with the note's articulation
    Art artOf(const Ref& r) { if (const ENote* n = note(r); n && n->art != Art::Auto) return n->art; auto cb = artCache.find(r.bar); if (cb != artCache.end()) { auto ci = cb->second.find(r.idx); if (ci != cb->second.end()) return ci->second.first; } return Art::Auto; }
    void rollDrag(const juce::MouseEvent& e) {
        const auto& s = song();
        // 1.84.2: a click on a note (to pick it or hear it) never rewrites it: before, the smallest wobble of the mouse snapped
        // it to the grid and made its bars yours (your report of 20 Dec 10:07: the horn's sent notes, kept that way, stopped
        // following the cello: a middle note went missing)
        if ((dragMode == 1 || dragMode == 2) && !dragLive) { if (e.getDistanceFromDragStart() < 4) return; dragLive = true; }
        if (dragMode == 6) {   // 1.18: the brush across notes
            const Ref r = noteAt(e.position);
            if (r.bar >= 0 && !artPainted.count({r.bar, r.idx})) { artPainted.insert({r.bar, r.idx}); if (auto* n = note(r)) { n->art = artBrush; touchBar(r.bar); } }
            return;
        }
        if (dragMode == 5) { if (roll().contains(e.position)) seqAt(e.position, e.mods.isShiftDown()); return; }
        if (dragMode == 7) { figB = snapBeat(beatAt(e.position.x)); return; }
        if (dragMode == 4) {
            rubberRect = juce::Rectangle<float>(downAt, e.position);
            selection.clear();
            for (auto& [bar, ed2] : *drafts()) {
                if (bar < bar0 || bar >= bar0 + span) continue;
                for (int i = 0; i < (int) ed2.list.size(); ++i) {
                    const auto& n = ed2.list[(size_t) i];
                    auto r = juce::Rectangle<float>(xOf(s.barStart(bar) + n.start), yNote(n), std::max(4.0f, xOf(s.barStart(bar) + n.start + n.len) - xOf(s.barStart(bar) + n.start)), rowH());
                    if (r.intersects(rubberRect)) selection.push_back({bar, i});
                }
            }
            return;
        }
        const double db = (e.position.x - downAt.x) / RW() * (v1() - v0());   // 1.39: in the beats you see (zoomed in too)
        const int dp = (int) std::lround((downAt.y - e.position.y) / rowH());
        if (dragMode == 1) {   // 1.39: a move can cross into another bar (a run at the end of the section to an earlier bar...)
            if (dragAbs.size() != dragFrom.size()) { dragAbs.clear(); for (auto& [ref, orig] : dragFrom) dragAbs.push_back(s.barStart(ref.bar) + orig.start); }
            // take the dragged notes out of where they are now (highest index first in each bar)
            std::vector<size_t> order(dragFrom.size()); for (size_t k = 0; k < order.size(); ++k) order[k] = k;
            std::sort(order.begin(), order.end(), [&] (size_t a, size_t b) { const auto& ra = dragFrom[a].first; const auto& rb = dragFrom[b].first; return ra.bar != rb.bar ? ra.bar > rb.bar : ra.idx > rb.idx; });
            for (size_t k : order) {
                const Ref r = dragFrom[k].first;
                auto it = drafts()->find(r.bar);
                if (it != drafts()->end() && r.idx >= 0 && r.idx < (int) it->second.list.size()) { it->second.list.erase(it->second.list.begin() + r.idx); it->second.notes = true; }
            }
            // and put them where they land
            std::vector<Ref> now;
            for (size_t k = 0; k < dragFrom.size(); ++k) {
                const ENote& orig = dragFrom[k].second;
                double at = std::clamp(dragAbs[k] + db, t0(), t1() - 0.03);
                int bar = std::clamp(s.barAt(at + 1e-6), bar0, std::min(s.bars, bar0 + span) - 1);
                double rel = at - s.barStart(bar);
                if (snap > 0) rel = std::round(rel / snap) * snap;
                if (rel >= s.barLen(bar) - 1e-6 && bar + 1 < std::min(s.bars, bar0 + span)) { rel -= s.barLen(bar); ++bar; }
                ensureDraft(bar);
                auto& L = (*drafts())[bar];
                ENote n = orig; n.start = std::clamp(rel, 0.0, std::max(0.0, s.barLen(bar) - 0.03)); n.pitch = juce::jlimit(0, 127, orig.pitch + dp);
                L.list.push_back(n); L.notes = true;
                now.push_back({bar, (int) L.list.size() - 1});
            }
            for (size_t k = 0; k < dragFrom.size(); ++k) dragFrom[k].first = now[k];
            selection = now;
            // 1.52: each new pitch as you move it; 1.53: and each new place in time (a step of the grid)
            const double landed = now.empty() ? -1.0 : [&] { const auto* n0 = note(now[0]); return n0 ? s.barStart(now[0].bar) + n0->start : -1.0; }();
            if (!dragFrom.empty() && (dp != heardDp || std::abs(landed - heardAt) > 1e-6)) {
                heardDp = dp; heardAt = landed;
                int top = 0; for (auto& [ref, orig] : dragFrom) top = std::max(top, orig.pitch);
                hearNote(juce::jlimit(0, 127, top + dp), dragFrom.front().second.vel, artOf(dragFrom.front().first));
            }
            return;
        }
        for (auto& [ref, orig] : dragFrom) {
            ENote* n = note(ref); if (!n) continue;
            const double bl = s.barLen(ref.bar);
            if (dragMode == 1) {
                double st = orig.start + db;
                if (snap > 0) st = std::round(st / snap) * snap;
                n->start = std::clamp(st, 0.0, std::max(0.0, bl - 0.03));
                n->pitch = juce::jlimit(0, 127, orig.pitch + dp);
            } else {
                double len = orig.len + db;
                if (snap > 0) len = std::max(snap, std::round(len / snap) * snap);
                n->len = std::clamp(len, 0.03, 16.0);
            }
            touchBar(ref.bar);
        }
    }
    void deleteSelected() {
        if (selection.empty()) return;
        pushUndo();
        std::map<int, std::vector<int>> byBar;
        for (auto& r : selection) byBar[r.bar].push_back(r.idx);
        for (auto& [bar, idx] : byBar) {
            std::sort(idx.rbegin(), idx.rend());
            auto& l = (*drafts())[bar].list;
            for (int i : idx) if (i >= 0 && i < (int) l.size()) l.erase(l.begin() + i);
            touchBar(bar);
        }
        selection.clear();
        recompute(false);
    }
    void velDrag(float y) {   // 1.40: one note: where you drag it; several: all move up or down together (Option: all to the same)
        auto V = velLane();
        const int v = juce::jlimit(1, 127, (int) std::lround((V.getBottom() - 4 - y) / (V.getHeight() - 8) * 127));
        const int dv = (int) std::lround((velDownY - y) / (V.getHeight() - 8) * 127);
        const bool together = velFrom.size() > 1 && !velSame;
        for (auto& [r, v0] : velFrom) if (auto* n = note(r)) { n->vel = juce::jlimit(1, 127, together ? v0 + dv : v); touchBar(r.bar); }
    }
    void volDraw(juce::Point<float> p) {   // 1.82: as the mod wheel, into the volume
        auto M = curveArea();
        const double b = std::clamp(beatAt(p.x), t0(), t1() - 1e-4);
        const float v = juce::jlimit(0.0f, 1.0f, (M.getBottom() - 4 - p.y) / (M.getHeight() - 8));
        const bool first = modLast < 0;
        const double fromB = first ? b : modLastB; const float fromV = first ? v : modLastV;
        const double lo = std::min(fromB, b), hi = std::max(fromB, b);
        for (int bar = song().barAt(lo + 1e-9); bar <= song().barAt(hi + 1e-9); ++bar) {
            ensureDraft(bar);
            auto& e = (*drafts())[bar];
            const double bs = song().barStart(bar), bl = song().barLen(bar);
            if (e.vol.empty()) for (int i = 0; i <= 32; ++i) e.vol.push_back({i / 32.0f, volumeAt(draftDoc, part_, std::min(bs + bl * i / 32.0, bs + bl - 1e-4))});
            const double half = bl / 64.0;
            for (auto& pt : e.vol) {
                const double at = bs + pt.first * bl;
                if (at < lo - half || at > hi + half) continue;
                const double tt = hi - lo < 1e-6 ? 1.0 : std::clamp((at - fromB) / (b - fromB), 0.0, 1.0);
                pt.second = juce::jlimit(0.0f, 1.0f, (float) (fromV + (v - fromV) * tt));
            }
            draftDoc.plan.setEdit(e);
        }
        modLast = 0.5f; modLastB = b; modLastV = v; unkept = true;
    }
    void modDraw(juce::Point<float> p) {
        // 1.52: the stroke in the song's beats, not each bar's own 0..1: crossing into the next bar used to draw the new bar
        // backwards, and a point just outside a short, fast stroke was stretched past it (the spikes)
        auto M = curveArea();
        if (volMode) { volDraw(p); return; }
        const double b = std::clamp(beatAt(p.x), t0(), t1() - 1e-4);
        const float v = juce::jlimit(0.0f, 1.0f, (M.getBottom() - 4 - p.y) / (M.getHeight() - 8));
        const bool first = modLast < 0;
        const double fromB = first ? b : modLastB; const float fromV = first ? v : modLastV;
        const double lo = std::min(fromB, b), hi = std::max(fromB, b);
        const int barA = song().barAt(lo + 1e-9), barZ = song().barAt(hi + 1e-9);
        for (int bar = barA; bar <= barZ; ++bar) {
            ensureDraft(bar);
            auto& e = (*drafts())[bar];
            const double bs = song().barStart(bar), bl = song().barLen(bar);
            if (e.cc.empty())   // start from what it plays now
                for (int i = 0; i <= 32; ++i) e.cc.push_back({i / 32.0f, dynamicsAt(draftDoc, draftArr, part_, std::min(bs + bl * i / 32.0, bs + bl - 1e-4))});
            const double half = bl / 64.0;   // a point this near the stroke takes it too (the points are 1/32 of a bar apart)
            for (auto& pt : e.cc) {
                const double at = bs + pt.first * bl;
                if (at < lo - half || at > hi + half) continue;
                const double tt = hi - lo < 1e-6 ? 1.0 : std::clamp((at - fromB) / (b - fromB), 0.0, 1.0);   // never past the stroke's ends
                pt.second = juce::jlimit(0.0f, 1.0f, (float) (fromV + (v - fromV) * tt));
            }
            draftDoc.plan.setEdit(e);
        }
        modLast = 0.5f; modLastB = b; modLastV = v;
    }

    // ---- articulation groups
    struct Group { double start = 0; Art art = Art::Auto; bool mine = false; std::vector<Ref> members; };
    std::vector<Group> artGroups() {
        std::vector<std::pair<double, Ref>> order;
        for (auto& [bar, e] : *drafts()) if (bar >= bar0 && bar < bar0 + span) for (int i = 0; i < (int) e.list.size(); ++i) order.push_back({song().barStart(bar) + e.list[(size_t) i].start, {bar, i}});
        std::sort(order.begin(), order.end(), [] (auto& a, auto& b) { return a.first < b.first; });
        std::vector<Group> out;
        for (auto& [t, r] : order) {
            Art a = Art::Sustain; bool autoA = true;
            auto ci = artCache[r.bar].find(r.idx);
            if (ci != artCache[r.bar].end()) { a = ci->second.first; autoA = ci->second.second; }
            if (const ENote* n = note(r); n && n->art != Art::Auto) { a = n->art; autoA = false; }
            if (out.empty() || out.back().art != a || out.back().mine != !autoA) { Group gr; gr.start = t; gr.art = a; gr.mine = !autoA; out.push_back(gr); }
            out.back().members.push_back(r);
        }
        return out;
    }
    juce::String switchText(Art a) const {
        for (auto& o : proc.doc().outputs) if (o.part == part_) {
            const ArtMap* m = proc.map(o.mapId);
            if (!m) return {};
            const Art f = fallbackArt(*m, a);
            const int v = f == Art::Auto ? -1 : m->value[(size_t) f];
            if (v < 0) return "not in your map";
            const juce::String pre = f != a ? juce::String(artShort(f)) + " " : juce::String();
            if (m->by == SwitchBy::KeySwitch) return pre + "key switch " + noteNameLogic(v);
            if (m->by == SwitchBy::CC) return pre + "CC" + juce::String(m->cc) + " " + juce::String(v);
            if (m->by == SwitchBy::Program) return pre + "program " + juce::String(v + 1);
            if (m->by == SwitchBy::Channel) return pre + "channel " + juce::String(v + 1);
            return {};
        }
        return {};
    }
    bool sendFollows = true;
    void sendTo(int r, const std::vector<Ref>& targets) {
        int kind = 0, to = -1; bool move = false;
        if (r >= 20000) { move = true; to = r - 20000; } else { kind = (r - 5000) / 1000; to = (r - 5000) % 1000; }
        if (to < 0 || to >= kParts || targets.empty()) return;
        if (autoKeep && unkept) { unkept = false; keepEdit(true); }
        Plan::Send sd; sd.fromPart = part_; sd.to = to; sd.kind = kind; sd.follows = sendFollows && !move; sd.move = move;
        sd.t0 = 1e18; sd.t1 = 0;
        for (auto& t : targets) if (auto* n = note(t)) { const double a = song().barStart(t.bar) + n->start; sd.t0 = std::min(sd.t0, a); sd.t1 = std::max(sd.t1, a + 1e-3); sd.picked.push_back({a, n->pitch}); SNote x; x.start = a; x.len = n->len; x.pitch = harmonyPitch(song(), n->pitch, a, kind); x.vel = n->vel; sd.notes.push_back(x); }
        if (sd.follows) {   // 1.84.2: every note it plays from the first you picked to the last: it follows all it plays there
            int inRange = 0; const auto& srcNotes = viewArr(proc.doc()).parts[(size_t) part_];
            for (auto& m : srcNotes) if (m.start >= sd.t0 - 1e-6 && m.start < sd.t1 - 1e-6) ++inRange;
            sd.all = (int) sd.picked.size() >= inRange;
        }
        if (sd.follows) { for (auto& t : sd.notes) for (auto& pk : sd.picked) if (std::abs(pk.first - t.start) < 2e-3) { t.pitch = pk.second; break; } }   // 1.83.7: a copy as picked, in case the source changes
        else sd.picked.clear();
        sd.bar0 = song().barAt(sd.t0 + 1e-6); sd.bar1 = song().barAt(std::max(sd.t0, sd.t1 - 1e-3) + 1e-6) + 1;
        // 1.84.6, your rule: onto an instrument that already plays there, it asks: Replace (the line takes its place there) or
        // Second track (its own part stays on its track; the line plays on its second track)
        bool plays = false;
        if (!move && proc.doc().plan.partOn[(size_t) to])
            for (auto& m : proc.arrangement().parts[(size_t) to]) if (m.start >= sd.t0 - 1e-6 && m.start < sd.t1 - 1e-6) { plays = true; break; }
        if (!plays) { sendNow(sd, move); return; }
        const juce::String nm = part(to).name;
        ed.askChoice(nm + U8(" already plays here"),
                     U8("Replace what ") + nm + U8(" plays there with this line, or play the line on its second track (its own part stays on its track, the line on the second, both heard)?"),
                     {"Cancel", "Second track", "Replace"}, [sp = juce::Component::SafePointer<juce::Component>(this), this, sd, move] (int r) mutable {
                         if (r <= 0 || !sp) return;
                         sd.mode = r == 2 ? 1 : 2;
                         sendNow(sd, move);
                     });
    }
    void sendNow(const Plan::Send& sd, bool move) {
        const int to = sd.to;
        const int p = to;
        const auto ns = sendNotes(proc.doc(), proc.arrangement(), sd);
        proc.edit(move ? "Move notes to an instrument" : "Send to", [sd, p, ns] (Doc& d) { d.plan.partOn[(size_t) p] = true;
            // 1.84.2: sent again from the same instrument to the same one, over the same bars: the new send replaces the old
            // (your report of 20 Dec 10:15: the violin sent twice to the flute; following both, it would play every note twice)
            auto& sv = d.plan.sends;
            sv.erase(std::remove_if(sv.begin(), sv.end(), [&] (const Plan::Send& o) { return !o.move && !sd.move && o.fromPart == sd.fromPart && o.fromLine == sd.fromLine && o.to == sd.to && o.t0 < sd.t1 && sd.t0 < o.t1;   /* 1.84.4: whatever it sent before (the same line, a harmony): the new send is what it plays now */ }), sv.end());
            d.plan.sends.push_back(sd); addSentToKeptBars(d, p, ns); });
        recompute(false);
        if (sd.mode == 1) { ed.toast(juce::String(part(to).name) + U8(" plays this line there now, instead of its part") + (sd.follows ? U8(", and follows it") : "") + U8(". Cmd+Z to undo."), 6); ed.checkClashes(); return; }
        if (sd.mode == 2) {
            bool loaded = false; const auto& dd = proc.doc();
            for (int c = 0; c < kDupTracks; ++c) { const int o = dd.dupOf[(size_t) c]; if (o >= 0 && o < kParts && outputAt(dd, o).part == to) loaded = true; }
            ed.toast(juce::String(part(to).name) + U8(" keeps its part; the line plays on its second track") + (loaded ? juce::String(".") : U8(": load it in Backstage \xe2\x80\xba ") + juce::String(part(to).name) + U8(" \xe2\x80\xba Playing \xe2\x80\xba Second track (until then its track plays the line)."))
                     + U8(" Cmd+Z to undo."), 8);
            ed.checkClashes(); return;
        }
        ed.toast(juce::String(part(to).name) + (move ? juce::String(" plays them now (") + laneName() + " stops). Cmd+Z to undo." : sd.follows ? juce::String(" plays them too, and follows them. Cmd+Z to undo.") : juce::String(" plays its own copy. Cmd+Z to undo.")), 6);
    }
    void artMenu(juce::Rectangle<float> where, std::vector<Ref> members) {
        std::vector<Ref> sel; for (auto& r : selection) if (std::find(members.begin(), members.end(), r) != members.end()) sel.push_back(r);
        const std::vector<Ref> targets = sel.empty() ? members : sel;
        juce::PopupMenu m;
        m.addSectionHeader(juce::String((int) targets.size()) + (targets.size() == 1 ? " note" : " notes"));
        m.addItem(1, "Auto: Batuta chooses");
        m.addSeparator();
        const Family fam = part(proxy()).family;
        for (int a = 0; a < (int) Art::Count; ++a) if (artFitsPart(proxy(), (Art) a)) m.addItem(10 + a, proc.artChoiceLabel(proxy(), (Art) a));
        if (!percLane() && !second_) {   // 1.82 Send to: these notes to other instruments
            juce::PopupMenu st; buildSendMenu(st);
            m.addSeparator(); m.addSubMenu("Send to", st);
        }
        ed.showMenu(m, where, [this, targets] (int r) {
            if (r <= 0) return;
            if (r == 4999) { sendFollows = !sendFollows; return; }
            if (r >= 5000) { sendTo(r, targets); return; }
            pushUndo();   // 1.83.2: an articulation you choose is an edit: kept (it was lost when the row folded)
            for (auto& t : targets) if (auto* n = note(t)) n->art = r == 1 ? Art::Auto : (Art) (r - 10);
            for (auto& t : targets) touchBar(t.bar);
            recompute(false);
        });
    }

    // ---- WRITE: runs, arpeggios, slides, trills, tremolo, written into the bars
    void writeMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader(selection.empty() ? "Write over the last beat you see" : "Write over the notes you picked");
        m.addItem(1, "Run up (the key's scale)"); m.addItem(2, "Run down (the key's scale)");
        m.addItem(3, "Arpeggio up (the chord)"); m.addItem(4, "Arpeggio down (the chord)");
        m.addItem(5, "Slide (chromatic, to the next note)");
        m.addSeparator();
        const Family fam = part(proxy()).family;
        m.addItem(6, "Trill (on the picked notes)", artFitsPart(proxy(), Art::Trill) || fam != Family::Percussion);
        m.addItem(7, "Tremolo (on the picked notes)", artFitsPart(proxy(), Art::Tremolo));
        ed.showMenu(m, where, [this, where] (int r) { if (r > 0) startFigure(r, where); });
    }
    void startFigure(int r, juce::Rectangle<float> where) {
        if (r >= 6) { writeFigure(r); return; }
        if (!selection.empty()) { figureMenu(r, where, -1, -1); return; }
        figPick = r; selection.clear();   // 1.83.6: from where to where: drag on the notes
        ed.toast(U8("Drag on the notes from where to where it goes. It starts from the note before and lands on the note after."), 6);
        repaint();
    }
    // 1.83.6: the note value of a run (Auto: as fast as it takes to fit)
    void figureMenu(int kind, juce::Rectangle<float> where, double a, double z) {
        juce::PopupMenu m; m.addSectionHeader("Notes of the run");
        static const double g[] = {0, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125, 1.0 / 12};
        static const char* nm[] = {"Auto (as fast as it takes to fit)", "1/8", "1/8 triplets", "1/16", "1/16 triplets (sextuplets)", "1/32", "1/32 triplets"};
        for (int i = 0; i < 7; ++i) m.addItem(1 + i, nm[i]);
        ed.showMenu(m, where, [this, kind, a, z] (int r) { if (r > 0) writeFigure(kind, g[r - 1], a, z); });
    }
    std::vector<int> scaleAt(double beat) const {
        const auto& s = song();
        const KeySpan* k = s.keyAtBar(s.barAt(beat + 1e-6));
        const auto& lib = orch::modeLibrary();
        const int mode = k && k->mode >= 0 && k->mode < (int) lib.size() ? k->mode : 0;
        std::vector<int> v; for (int st : lib[(size_t) mode].steps) v.push_back(((k ? k->tonic : 0) + st) % 12);
        return v;
    }
    void writeFigure(int kind, double grid = 0, double ra = -1, double rz = -1) {
        const auto& s = song();
        // the range: the one you dragged, the picked notes, or the last beat you see
        double a = 1e18, z = -1; int startPitch = -1;
        if (ra >= 0 && rz > ra) {
            a = ra; z = rz; double best = -1;
            for (auto& [bar, e] : *drafts()) for (auto& n : e.list) { const double st = s.barStart(bar) + n.start; if (st < a - 1e-6 && st > best) { best = st; startPitch = n.pitch; } }
        } else for (auto& r : selection) if (auto* n = note(r)) { const double st = s.barStart(r.bar) + n->start; if (st < a) { a = st; startPitch = n->pitch; } z = std::max(z, st + n->len); }
        if (selection.empty() && !(ra >= 0 && rz > ra)) {
            z = std::min(v1(), t1()); a = std::max(t0(), z - s.beatLen(s.barAt(std::max(0.0, z - 1e-3))));
            double best = -1;
            for (auto& [bar, e] : *drafts()) for (auto& n : e.list) { const double st = s.barStart(bar) + n.start; if (st < a && st > best) { best = st; startPitch = n.pitch; } }
        }
        if (z <= a) return;
        pushUndo();
        const auto& d = part(proxy());
        if (startPitch < 0) startPitch = tunedPerc() ? (pdef()->low + pdef()->high) / 2 : (d.comfortLow + d.comfortHigh) / 2;
        if (kind == 6 || kind == 7) {   // trill or tremolo: the library's own articulation on those notes
            const Art art = kind == 6 ? Art::Trill : Art::Tremolo;
            if (selection.empty()) { ed.toast("Pick the notes first (drag around them), then WRITE a trill or tremolo."); return; }
            for (auto& r : selection) if (auto* n = note(r)) n->art = art;
            for (auto& r : selection) touchBar(r.bar);
            recompute(false); return;
        }
        // where it goes to: the next note after the range
        int endPitch = -1; double nextAt = 1e18;
        for (auto& [bar, e] : *drafts()) for (auto& n : e.list) { const double st = s.barStart(bar) + n.start; if (st >= z - 1e-6 && st < nextAt) { nextAt = st; endPitch = n.pitch; } }
        const bool up = kind == 1 || kind == 3 || (kind == 5 && endPitch >= startPitch);
        if (endPitch < 0 || endPitch == startPitch) endPitch = startPitch + (up ? 12 : -12);
        if (kind == 1 || kind == 3) endPitch = std::max(endPitch, startPitch + 5); else if (kind == 2 || kind == 4) endPitch = std::min(endPitch, startPitch - 5);
        // the notes it walks through
        std::vector<int> pcsWanted;
        if (kind == 1 || kind == 2) pcsWanted = scaleAt(a);
        else if (kind == 3 || kind == 4) { const ChordSpan* c = s.chordAt(a + 1e-4); if (c && c->chord.valid()) pcsWanted = orch::chordPcs(c->chord); else pcsWanted = scaleAt(a); }
        std::vector<int> path;
        const int dir = endPitch >= startPitch ? 1 : -1;
        for (int k = startPitch; dir > 0 ? k < endPitch : k > endPitch; k += dir) {
            if (k < d.low || k > d.high) continue;   // only what the instrument can play
            if (kind == 5 || std::find(pcsWanted.begin(), pcsWanted.end(), k % 12) != pcsWanted.end()) path.push_back(k);
        }
        if (path.empty()) { ed.toast("That doesn't fit inside this instrument's range."); return; }
        const double len = z - a;
        double step = grid;
        if (step <= 0) {   // as fast as it takes: sixteenths, or faster when the run is long, never slower than eighths
            step = len / (double) path.size();
            for (double g : {0.5, 0.25, 1.0 / 6, 0.125, 1.0 / 12, 0.0625}) if (g <= step + 1e-6) { step = g; break; }
        }
        const int slots = std::max(1, (int) std::floor(len / step + 1e-6));
        const int count = std::min((int) path.size(), slots);
        const size_t skip = path.size() - (size_t) count;   // a long run starts further along, so it still lands right
        const int late = slots - count;                       // 1.83.6: a short run in a chosen value starts later, so it still lands on the next note
        // the notes picked (or in the range) are replaced
        std::map<int, std::vector<int>> gone;
        for (auto& [bar, e] : *drafts()) for (int i = 0; i < (int) e.list.size(); ++i) { const double st = s.barStart(bar) + e.list[(size_t) i].start; if (st >= a - 1e-6 && st < z - 1e-6) gone[bar].push_back(i); }
        for (auto& [bar, idx] : gone) { auto& l = (*drafts())[bar].list; for (auto it = idx.rbegin(); it != idx.rend(); ++it) l.erase(l.begin() + *it); touchBar(bar); }
        selection.clear();
        std::vector<std::pair<double, int>> run;
        for (int k = 0; k < count; ++k) run.push_back({a + (late + k) * step, path[skip + (size_t) k]});
        placeRun(run, step);
        fig = {kind, grid, step, run.front().first, run.back().first, run.front().second, run.back().second, true};
        recompute(false);
        ed.toast(juce::String(count) + U8(" notes written. Drag the first or the last note and the run fits between them. Hear it, then KEEP MY EDIT."), 6);
    }
    // 1.83.6: the run's notes into the bars (and picked)
    void placeRun(const std::vector<std::pair<double, int>>& run, double step, double holdFirst = 0) {
        const auto& s = song(); const int count = (int) run.size();
        for (int k = 0; k < count; ++k) {
            const double st = run[(size_t) k].first;
            const int bar = s.barAt(st + 1e-6);
            ensureDraft(bar);
            auto& e = (*drafts())[bar];
            ENote n; n.start = st - s.barStart(bar); n.len = (k == 0 && holdFirst > 0 ? holdFirst : step) * 0.95; n.pitch = run[(size_t) k].second; n.vel = 84 + (int) std::lround(16.0 * k / std::max(1, count - 1));
            e.list.push_back(n); e.notes = true; touchBar(bar);
            selection.push_back({bar, (int) e.list.size() - 1});
        }
    }
    // 1.83.6: the last run written: drag its first or last note and it is written again between them
    struct Fig { int kind = 0; double grid = 0, step = 0.25, first = 0, last = 0; int p0 = 60, p1 = 72; bool on = false; } fig;
    bool refitRun(double movedFrom, const Ref& now) {
        if (!fig.on || fig.kind < 1 || fig.kind > 5) return false;
        const bool isFirst = std::abs(movedFrom - fig.first) < 1e-4, isLast = std::abs(movedFrom - fig.last) < 1e-4;
        if (!isFirst && !isLast) return false;
        const ENote* m = note(now); if (!m) return false;
        const auto& s = song();
        const double at = s.barStart(now.bar) + m->start; const int pm = m->pitch;
        double a = isFirst ? at : fig.first, z = isLast ? at : fig.last; int p0 = isFirst ? pm : fig.p0, p1 = isLast ? pm : fig.p1;
        if (z < a + 1e-3) { fig.on = false; return false; }
        // the run's old notes (and the one you moved) go
        std::map<int, std::set<int>> gone; gone[now.bar].insert(now.idx);
        for (auto& [bar, e] : *drafts()) for (int i = 0; i < (int) e.list.size(); ++i) { const double st = s.barStart(bar) + e.list[(size_t) i].start; if (st >= fig.first - 1e-6 && st <= fig.last + 1e-6) gone[bar].insert(i); }
        for (auto& [bar, idx] : gone) { auto& l = (*drafts())[bar].list; for (auto it = idx.rbegin(); it != idx.rend(); ++it) if (*it < (int) l.size()) l.erase(l.begin() + *it); touchBar(bar); }
        // the notes between, both ends included
        const auto& d = part(proxy());
        std::vector<int> pcs;
        if (fig.kind == 1 || fig.kind == 2) pcs = scaleAt(a);
        else if (fig.kind == 3 || fig.kind == 4) { const ChordSpan* c = s.chordAt(a + 1e-4); if (c && c->chord.valid()) pcs = orch::chordPcs(c->chord); else pcs = scaleAt(a); }
        std::vector<int> path {p0};
        const int dir = p1 >= p0 ? 1 : -1;
        for (int k = p0 + dir; dir > 0 ? k < p1 : k > p1; k += dir) { if (k < d.low || k > d.high) continue; if (fig.kind == 5 || std::find(pcs.begin(), pcs.end(), k % 12) != pcs.end()) path.push_back(k); }
        if (p1 != p0) path.push_back(p1);
        const double span = z - a;
        std::vector<std::pair<double, int>> run; double step = fig.step, hold = 0;
        if (fig.grid > 0) {   // your note value: the run keeps it; a long one thins out, a short one waits on its first note and runs into the last
            step = fig.grid;
            const int slots = std::max(1, (int) std::lround(span / step)) + 1;
            std::vector<int> pth = path;
            if ((int) pth.size() > slots) { std::vector<int> t; for (int k = 0; k < slots; ++k) t.push_back(path[(size_t) std::lround((double) k * (path.size() - 1) / std::max(1, slots - 1))]); pth = t; }
            const int n = (int) pth.size();
            run.push_back({a, pth[0]});
            for (int k = 1; k < n; ++k) run.push_back({a + (slots - n + k) * step, pth[(size_t) k]});
            hold = n > 1 ? (slots - n + 1) * step : step;
        } else {               // Auto: even steps from the first note to the last
            const int n = (int) path.size();
            step = n > 1 ? span / (n - 1) : std::max(0.125, span);
            for (int k = 0; k < n; ++k) run.push_back({a + k * step, path[(size_t) k]});
        }
        selection.clear();
        placeRun(run, step, hold);
        fig.first = run.front().first; fig.last = run.back().first; fig.p0 = run.front().second; fig.p1 = run.back().second; fig.step = step;
        return true;
    }

    // ---- actions
    void setShape(Shape k) {
        if (second_) { secondOnly(); return; }   // 1.71.3
        pushUndo();
        for (int b = bar0; b < std::min(song().bars, bar0 + span); ++b) { ensureDraft(b); auto& e = (*drafts())[b]; e.shape = k == Shape::Auto ? Shape::Auto : k; e.cc.clear(); }
        recompute(false);
    }
    void batutasVersion() {
        pushUndo();
        for (int b = bar0; b < std::min(song().bars, bar0 + span); ++b) { BarEdit e; e.part = part_; e.bar = b; e.second = second_; (*drafts())[b] = e; }
        selection.clear();
        recompute(false);
        if (!autoKeep) ed.toast(U8("Batuta's version again. Press KEEP MY EDIT to save it into the song."));
    }
    void keepEdit(bool quiet = false) {
        auto snapshot = all;
        const juce::String what = "Close-up: " + laneName() + (second_ ? juce::String(" 2") : juce::String()) + " bar " + juce::String(bar0 + 1);
        std::vector<std::array<Role, kParts>> seen;   // 1.82.5: who plays where in the arrangement you see (not a simpler guess)
        for (auto& row : proc.arrangement().cells) { std::array<Role, kParts> r {}; for (int q = 0; q < kParts; ++q) r[(size_t) q] = row[(size_t) q].role; seen.push_back(r); }
        proc.edit(what, [snapshot, seen] (Doc& d) { for (auto& [key, bars] : snapshot) for (auto& [b, e] : bars) { BarEdit x = e; const int p = e.part; const BarEdit* k = d.plan.editAt(p, b, e.second); x.shapesMine = k && k->shapesMine;
            if (x.second) { x.shape = Shape::Auto; x.cc.clear(); x.vol.clear(); x.pedalMine = false; x.pedal.clear(); x.shapesMine = false; }   // 1.71.3: a second track's edit is its notes only
            // 1.62: notes written where the instrument rests are yours to play there; notes changed in its part follow its part
            if (k && k->notes) x.followsPart = k->followsPart;
            else if (x.notes && p >= 0 && p < kParts && !isDrum(p) && p != Ti) { const int si = sectionAt(d.plan, b); x.followsPart = si >= 0 && si < (int) seen.size() && seen[(size_t) si][(size_t) p] != Role::Rest; }   // 1.82.5: as the arrangement you see (your report: a run on a resting Violin II stayed silent)
            d.plan.setEdit(x); } });
        recompute(false);
        if (!quiet) ed.toast(U8("Kept. These bars are yours now: they stay when you change the idea or the colour."));
    }
    void usePattern() {
        const int si = sectionAt(proc.doc().plan, bar0);
        if (si < 0) return;
        ensureDraft(bar0);
        const auto notes = (*drafts())[bar0].list;
        if (percLane()) {   // 1.23: a percussion-section instrument: this bar in every bar of the section (it has no chords to follow)
            if (notes.empty()) { ed.toast("There are no hits in this bar to repeat."); return; }
            pushUndo();
            const auto& sec = proc.doc().plan.sections[(size_t) si];
            const double len0 = song().barLen(bar0);
            for (int b = sec.startBar; b < sec.endBar && b < song().bars; ++b) {
                ensureDraft(b); auto& e = (*drafts())[b];
                e.list.clear(); for (auto n : notes) if (n.start < song().barLen(b) - 1e-6 || song().barLen(b) >= len0) e.list.push_back(n);
                e.notes = true;
            }
            recompute(false);
            ed.toast("Every bar of " + s8(sec.name) + " plays this bar now (not kept yet: KEEP MY EDIT).", 5);
            return;
        }
        if (notes.empty()) { ed.toast("There are no notes in this bar to use as a pattern."); return; }
        int base = 60;
        const auto steps = patternFromBar(song(), bar0, notes, base);
        const int p = part_, b0 = bar0;
        proc.edit("Pattern for the section", [=] (Doc& d) {
            if (si >= (int) d.plan.sections.size()) return;
            auto& sec = d.plan.sections[(size_t) si];
            sec.pattern[(size_t) p] = steps; sec.patternBase[(size_t) p] = base;
            // the bars of this section play the pattern now (your shapes and mod wheel stay)
            for (auto& e : d.plan.edits) if (e.part == p && e.bar >= sec.startBar && e.bar < sec.endBar) { e.notes = false; e.list.clear(); }
            d.plan.edits.erase(std::remove_if(d.plan.edits.begin(), d.plan.edits.end(), [] (const BarEdit& e) { return e.empty(); }), d.plan.edits.end());
        });
        juce::ignoreUnused(b0);
        const auto& sec = proc.doc().plan.sections[(size_t) si];
        for (int b = sec.startBar; b < sec.endBar; ++b) { auto it = drafts()->find(b); if (it != drafts()->end()) { it->second.notes = false; it->second.list.clear(); } }
        recompute(false);
        ed.toast("Every bar of " + s8(sec.name) + " now plays this pattern on its own chord. Use > to check the next bars.");
    }
    void dropPattern() {
        if (percLane()) return;
        const int si = sectionAt(proc.doc().plan, bar0);
        const int p = part_;
        proc.edit("Back to the idea's figure", [=] (Doc& d) { if (si >= 0 && si < (int) d.plan.sections.size()) d.plan.sections[(size_t) si].pattern[(size_t) p].clear(); });
        recompute(false);
    }
    void hear(bool restart = false) {
        if (proc.auditioning() && proc.previewing() && !restart) { proc.stopAudition(); hearingAll = false; repaint(); return; }
        if (proc.hostPlaying()) { ed.toast("Stop your DAW first, then HEAR IT."); return; }
        proc.auditionDoc(draftDoc, solo ? part_ : -1, t0(), t1(), loop, soloWhich());
        hearingAll = true;
        repaint();
    }
    bool hearingAll = false;   // 1.17: HEAR IT is playing (not the one step you clicked)
    void setSpan(int n) {
        span = juce::jlimit(1, 64, n); tail = 0;
        bar0 = juce::jlimit(0, std::max(0, song().bars - span), bar0);
        vz0 = 0; vz1 = 1;
        recompute(true);
        if (proc.auditioning()) hear(true);
        repaint();
    }
    void zoomTime(double factor, double anchor) {
        const double T0 = t0(), T1 = t1(), L = std::max(1e-6, T1 - T0);
        const double a = (anchor - T0) / L;
        double w = juce::jlimit(1.0 / (16.0 * span), 1.0, (vz1 - vz0) * factor);   // in to a sixteenth, out to everything
        double z0 = a - (a - vz0) * w / std::max(1e-9, vz1 - vz0);
        z0 = juce::jlimit(0.0, 1.0 - w, z0);
        vz0 = z0; vz1 = z0 + w;
        repaint();
    }
    void panTime(double amountOfView) {
        const double w = vz1 - vz0;
        vz0 = juce::jlimit(0.0, 1.0 - w, vz0 + amountOfView * w * 0.1);
        vz1 = vz0 + w;
    }
    void zoomPitch(float factor, int anchor) {
        if (drum) return;
        const int rows = juce::jlimit(8, 128, (int) std::lround((hi - lo + 1) * factor));
        const float a = (float) (anchor - lo) / (float) std::max(1, hi - lo);
        int nlo = anchor - (int) std::lround(a * (rows - 1));
        nlo = juce::jlimit(0, 128 - rows, nlo);
        lo = nlo; hi = nlo + rows - 1;
        repaint();
    }
    void panPitch(int d) {
        if (drum) return;
        const int rows = hi - lo;
        lo = juce::jlimit(0, 127 - rows, lo + d); hi = lo + rows;
    }
    static void zoomIcon(juce::Graphics& g, juce::Rectangle<float> r, bool vertical, juce::Colour c) {
        const auto m = r.getCentre(); const float a = 8, h = 3.5f;
        juce::Path p;
        if (!vertical) {
            p.startNewSubPath(m.x - a, m.y); p.lineTo(m.x + a, m.y);
            g.setColour(c); g.strokePath(p, juce::PathStrokeType(1.4f));
            juce::Path t; t.addTriangle(m.x - a - 1, m.y, m.x - a + h, m.y - h, m.x - a + h, m.y + h); t.addTriangle(m.x + a + 1, m.y, m.x + a - h, m.y - h, m.x + a - h, m.y + h); g.fillPath(t);
        } else {
            p.startNewSubPath(m.x, m.y - a); p.lineTo(m.x, m.y + a);
            g.setColour(c); g.strokePath(p, juce::PathStrokeType(1.4f));
            juce::Path t; t.addTriangle(m.x, m.y - a - 1, m.x - h, m.y - a + h, m.x + h, m.y - a + h); t.addTriangle(m.x, m.y + a + 1, m.x - h, m.y + a - h, m.x + h, m.y + a - h); g.fillPath(t);
        }
    }
    // 1.59: the section (the idea) around a bar, whole; no section there: 4 bars
    void showSectionOf(int b) {
        const auto& pl = proc.doc().plan;
        const int si = sectionAt(pl, b);
        if (si >= 0 && si < (int) pl.sections.size()) { bar0 = pl.sections[(size_t) si].startBar; span = juce::jlimit(1, 64, pl.sections[(size_t) si].endBar - pl.sections[(size_t) si].startBar); tail = bar0 + span < song().bars && !percLane() && part_ < kParts && !isDrum(part_) ? 1 : 0; }
        else { span = 4; bar0 = juce::jlimit(0, std::max(0, song().bars - span), b - b % 4); tail = 0; }
        vz0 = 0; vz1 = 1;
    }
    void goSection(int dir) {   // the section before or after
        const auto& pl = proc.doc().plan;
        const int si = sectionAt(pl, bar0);
        int to = dir < 0 ? bar0 - 1 : bar0 + span;
        if (si >= 0 && dir < 0 && si > 0) to = pl.sections[(size_t) si - 1].startBar;
        if (to < 0 || to >= song().bars) return;
        showSectionOf(to); recompute(true);
        if (proc.auditioning()) hear(true);
        repaint();
    }
    void go(int bar) {
        bar0 = juce::jlimit(0, std::max(0, song().bars - span), bar);
        recompute(true);
        if (proc.auditioning()) hear(true);
    }
    void partMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m;
        addInstrumentItems(m, 1, nullptr, [this] (int p) { return p == part_; });
        {   // 1.23: the percussion section's instruments you have switched on
            std::vector<int> ks; for (auto& x : proc.doc().extra) if (x.perc >= 0 && !percIsWind(x.perc) && std::find(ks.begin(), ks.end(), x.perc) == ks.end()) ks.push_back(x.perc);
            if (!ks.empty()) { m.addSeparator(); m.addSectionHeader("Percussion section"); }
            for (int k : ks) m.addItem(1 + kPercMixBase + k, percCatalog()[(size_t) k].name, true, part_ == kPercMixBase + k);
        }
        ed.showMenu(m, where, [this] (int r) { if (r > 0) { part_ = r - 1; second_ = false; flourishAt.clear(); selection.clear(); recompute(true); if (proc.auditioning()) hear(true); } });
    }
    void closeAsked() {
        if (autoKeep) { if (unkept) { unkept = false; keepEdit(true); } close(); return; }   // 1.82: kept as you went
        if (dirty()) ed.toast(U8("Closed without keeping your changes. (KEEP MY EDIT saves them.)"), 5);
        close();
    }

    bool refreshPending = false; uint32_t lastRefresh = 0;
    void timerCallback() override {
        if (autoKeep && unkept && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) { unkept = false; keepEdit(true); }
        if (refreshPending && juce::Time::getMillisecondCounter() - lastRefresh >= 150) {
            refreshPending = false; lastRefresh = juce::Time::getMillisecondCounter();
            if (proc.auditioning() && proc.previewing() && hearingAll) proc.auditionRefresh(draftDoc, solo ? part_ : -1, soloWhich());
        }
        if (proc.previewing() || proc.hostPlaying() || wasMoving) repaint(); wasMoving = proc.previewing() || proc.hostPlaying();
    }
    bool wasMoving = false;
};

std::unique_ptr<Overlay> makeCloseUp(BatutaEditor& e, int part, int bar) { return std::make_unique<CloseUp>(e, part, bar); }
void CloseUp::openInScore(juce::Rectangle<float> area) { card = area; inScore = true; autoKeep = true; if (std::getenv("BATUTA_VOLMODE") != nullptr) volMode = true; recompute(true); }
std::unique_ptr<Overlay> makeCloseUpInScore(BatutaEditor& e, int part, int bar, juce::Rectangle<float> area) {
    auto c = std::make_unique<CloseUp>(e, part, bar);
    c->openInScore(area);
    return c;
}
