// 5 · Expression: the dynamics. 1.2: two curves, by the job: the RHYTHM curve for every instrument while it plays
// the rhythm (chords, figures, bass, pads, percussion) and the MELODY curve while it plays the tune, its second voice,
// a counter-line or the flourish. In each section the instruments doing that job follow it (the tune moves from the
// violins to the horns: so does the melody curve). Click an instrument to give it a curve of its own.
// Zoom the timeline in and out. Batuta sends it as CC1 and / or CC11, with the
// shapes it writes inside the bars (swells, crescendos, fp, sfz).
#include "Timeline.h"
#include "ShapeEdit.h"
#include "ZoomPill.h"

using namespace look;
using namespace bt;

class ExpressionView : public View {
public:
    explicit ExpressionView(BatutaEditor& e) : View(e), shapes(e.proc) {
        tm.len = 0;
        shapes.xOf = [this] (double b) { return tm.xOf(b); };
        shapes.beatAt = [this] (float x) { return tm.beatAt(x); };
        shapes.showMenu = [this] (juce::PopupMenu& m, juce::Rectangle<float> r, std::function<void(int)> f) { menu(m, r, std::move(f)); };
        shapes.toast = [this] (const juce::String& t) { ed.toast(t, 5); };
        hZoom.setTooltip("Zoom in time (Cmd + scroll, pinch)");   // 1.3: Sonotation's zoom
        hZoom.onChange = [this] (float v) { const auto& s = proc.doc().song; zoomMode = -1; const double want = zoomShown(v, tl::viewTotal(s), 2.0); tl::zoom(tm, s, want / std::max(1e-6, tm.len), tm.start + tm.len / 2); repaint(); };
        addAndMakeVisible(hZoom);
    }
    juce::Rectangle<float> shapeStrip() const { auto B = big(); return {B.getX(), B.getY() + 6, B.getWidth(), 18}; }

    // 1.9: the lights. The curves glow across the hall, no box; the shapes and the tracks open as glass cards
    float X0 = 77, XW = 880;
    bool panelOpen = true, tracksOpen = true;   // 1.70: the Shapes / Follow panel and the tracks are always open
    juce::Rectangle<float> big() const { return {X0, 99, XW, 250}; }   // 1.70: as the mockup
    juce::Rectangle<float> overview() const { return {X0, 93, XW, 4}; }
    float listY() const { return 372; }
    float laneH() const { return 9.0f; }

    void tick() override {
        const auto& s = proc.doc().song;
        if (tm.len <= 0) { tm.len = s.length(); tm.start = 0; }
        tl::fitView(tm, s, s.length());
        if (proc.hostPlaying() || proc.previewing()) {
            const double b = proc.playheadBeat();
            if (b > tm.start + tm.len * 0.95 || b < tm.start) tl::scroll(tm, s, b - tm.start - tm.len * 0.05);
        }
        repaint();
    }

    // -1 the rhythm curve, -2 the melody curve, 0.. a track (what it sends)
    float valueAt(int target, double beat) const {
        const auto& ex = proc.doc().expr;
        if (target >= 0) { if (drawing && target == draftTarget && !draft.empty()) return draftAt(beat); return dynamicsAt(proc.doc(), proc.arrangement(), target, beat); }
        float v;
        if (drawing && target == draftTarget && !draft.empty()) v = draftAt(beat);
        else v = ex.curveAt(-1 - target, beat);   // -1 rhythm, -2 melody, -3 flourish, -4 percussion (1.9.6)
        return ex.shownAt(v, beat, -1 - target, -1);   // 1.9.5: and the knobs on the stretch you picked
    }
    // 1.2: a curve as it is sent: Up/down and Intensity on it (the pencil writes back through them)
    float shown(float v) const { const auto& ex = proc.doc().expr; return std::clamp(0.5f + (v - 0.5f) * ex.intensity + ex.offset, 0.0f, 1.0f); }
    float unshown(float v) const { const auto& ex = proc.doc().expr; return std::clamp(0.5f + (v - ex.offset - 0.5f) / std::max(0.05f, ex.intensity), 0.0f, 1.0f); }
    int cur() const { return target >= 0 ? target : -1 - curveSel; }   // what the big lane shows: -1 rhythm, -2 melody, -3 flourish
    static juce::Colour curveColour(int c) { return c == -4 ? juce::Colour(0xff7FD1C7) : c == -3 ? juce::Colour(0xffC79BFF) : c == -2 ? juce::Colour(0xffFF9A7A) : juce::Colour(0xffF2C277); }   // 1.9: rhythm amber, melody coral, flourish lilac
    // the curve a track follows at this beat (by what it plays there)
    float followedAt(int p, double beat) const {
        const auto& d = proc.doc();
        return valueAt(-1 - curveOf(d.plan, proc.arrangement(), p, beat, d.song), beat);
    }
    // the curve you draw (the master, or a track's own): what your pencil changes
    float drawnAt(int who, double beat) const {
        const auto& ex = proc.doc().expr;
        if (drawing && who == draftTarget && !draft.empty()) return draftAt(beat);
        if (who <= -2 && who >= -4) return ex.curveAt(-1 - who, beat);
        return who < 0 ? ex.masterAt(beat) : ex.at(who, beat, curveOf(proc.doc().plan, proc.arrangement(), who, beat, proc.doc().song));
    }
    float draftAt(double beat) const {
        const double pos = beat * proc.doc().expr.pointsPerBeat;
        if (pos <= 0) return draft.front();
        const size_t i = (size_t) pos;
        if (i + 1 >= draft.size()) return draft.back();
        const float t = (float) (pos - (double) i);
        return draft[i] * (1 - t) + draft[i + 1] * t;
    }

    // 1.70: as the approved mockup: a dark room; the curve choice, CC and zoom on top; one panel with the sections, the
    // dynamics (pp to ff), the curve and who follows it; the Shapes / Follow panel at its right
    static juce::String lightShort(int p) {
        static const std::map<juce::String, const char*> byName = {
            {"Violin I", "Vln I"}, {"Violin II", "Vln II"}, {"Viola", "Vla"}, {"Cello", "Vc"}, {"Contrabass", "Cb"},
            {"Trumpet", "Tpt"}, {"Horn", "Hn"}, {"Trombone", "Tbn"}, {"Tuba", "Tba"},
            {"Piccolo", "Picc"}, {"Flute", "Fl"}, {"Oboe", "Ob"}, {"Clarinet", "Cl"}, {"Bass clarinet", "B.Cl"},
            {"Bassoon", "Bsn"}, {"Contrabassoon", "Cbsn"},
            {"Piano 1", "Pno 1"}, {"Piano 2", "Pno 2"}, {"Harp", "Hp"}, {"Celesta", "Cel"}, {"Choir", "Choir"},
            {"Bass drum", "B.D."}, {"Snare", "S.D."}, {"Cymbals", "Cym"}, {"Toms", "Toms"}, {"Timpani", "Timp"}, {"Glockenspiel", "Glock"} };
        const juce::String n = part(p).name;
        auto it = byName.find(n);
        return it != byName.end() ? juce::String(it->second) : n;
    }
    static const char* familyKicker(int p) {
        switch (part(p).family) { case Family::Strings: return "STRINGS"; case Family::Woodwind: return "WOODWINDS"; case Family::Brass: return "BRASS"; case Family::Keys: return "KEYS & HARP"; default: return "PERCUSSION"; }
    }
    // the mockup's buttons on the dark room: a dark fill, a faint edge
    void roomChip(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool hover) {
        g.setColour(juce::Colour(20, 12, 8).withAlpha(hover ? 0.9f : 0.6f)); g.fillRoundedRectangle(r, 6);
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(hover ? 0.32f : 0.18f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1);
        g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f)); tDrawText(g, t, r, juce::Justification::centred, true);
    }
    // a switch as the mockup: gold when on
    void goldSwitch(juce::Graphics& g, juce::Rectangle<float> sw, bool on) {
        if (on) { juce::ColourGradient gr(juce::Colour(225, 182, 110), 0, sw.getY(), juce::Colour(169, 119, 47), 0, sw.getBottom(), false); g.setGradientFill(gr); g.fillRoundedRectangle(sw, 8);
                  g.setColour(juce::Colour(251, 231, 189)); g.fillEllipse(sw.getRight() - 14, sw.getY() + 2, 12, 12); }
        else { g.setColour(juce::Colour(7, 4, 3)); g.fillRoundedRectangle(sw, 8); g.setColour(juce::Colour(90, 76, 66)); g.fillEllipse(sw.getX() + 2, sw.getY() + 2, 12, 12); }
    }

    void paint(juce::Graphics& g) override {
        ed.lightsTarget = target; ed.lightsCurve = curveSel;   // 1.9.5: the knobs below act on what you look at
        beginHits();
        const auto& d = proc.doc();
        const auto& s = d.song;
        const auto& ex = d.expr;
        if (tm.len <= 0) { tm.len = s.length(); tm.start = 0; }
        XW = 880.0f; X0 = 77.0f;
        tm.x = X0; tm.w = XW;
        tl::fitView(tm, s, s.length());
        tm.x = X0; tm.w = XW;
        g.fillAll(juce::Colour(12, 8, 5));   // 1.70: the room is dark here
        // ---- the top row: the curves (or the track), what's sent, then Smooth, Reset, Zoom
        static const char* cn[4] = {"Rhythm", "Melody", "Flourish", "Percussion"};
        {
            if (target < 0) {
                static const char* tips[4] = {"The rhythm curve. Chords, figures, bass, pads: every instrument while it plays the rhythm",
                                              "The melody curve. The tune, its second voice, counter-lines: every instrument while it carries the melody",
                                              "The flourish curve. Runs, sweeps, sparkle, trills: every instrument while it plays the flourish (it follows the melody until you draw it)",
                                              "The percussion curve. The drums, the timpani and the percussion section (it follows the rhythm curve until you draw it)"};
                const float ws[4] = {84.7f, 82.1f, 85.3f, 102.7f};
                auto seg = juce::Rectangle<float>(18, 6, 368.8f, 34);
                g.setColour(juce::Colour(10, 6, 4).withAlpha(0.75f)); g.fillRoundedRectangle(seg, 8);
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.1f)); g.drawRoundedRectangle(seg.reduced(0.5f), 8, 1);
                float x = 22;
                for (int k = 0; k < 4; ++k) {
                    auto r = juce::Rectangle<float>(x, 10, ws[k], 26); x += ws[k] + 2;
                    const bool on = curveSel == k;
                    if (on) { g.setColour(juce::Colour(0xffE9DFD2)); g.fillRoundedRectangle(r, 6); }
                    else if (isHover(r)) { g.setColour(juce::Colours::white.withAlpha(0.05f)); g.fillRoundedRectangle(r, 6); }
                    g.setColour(curveColour(-1 - k)); g.fillEllipse(r.getX() + 13, r.getCentreY() - 3.5f, 7, 7);
                    g.setColour(on ? juce::Colour(0xff1A0F0A) : juce::Colour(0xffB5A79A)); g.setFont(ui(12.0f, on ? Weight::Semibold : Weight::Regular));
                    tDrawText(g, cn[k], r.withTrimmedLeft(26), juce::Justification::centredLeft, true);
                    hit(r, [this, k] { curveSel = k; ed.lightsCurve = k; ed.repaint(); }, tips[k]);
                }
            } else {
                auto ac = juce::Rectangle<float>(18, 9, 90, 28);
                roomChip(g, ac, U8("\xe2\x80\xb9 All curves"), isHover(ac));
                hit(ac, [this] { target = -1; }, "Back to the rhythm, melody, flourish and percussion curves");
                const juce::String t = juce::String(part(target).name) + U8(" \xc2\xb7 its own curve");
                auto tr = juce::Rectangle<float>(ac.getRight() + 10, 9, textWidth(ui(12.0f), t) + 40, 28);
                const auto pc = partColour(target);
                g.setColour(pc.withAlpha(0.14f)); g.fillRoundedRectangle(tr, 6);
                g.setColour(pc.withAlpha(0.8f)); g.drawRoundedRectangle(tr.reduced(0.5f), 6, 1);
                g.setColour(pc); g.fillEllipse(tr.getX() + 13, tr.getCentreY() - 3.5f, 7, 7);
                g.setColour(text); g.setFont(ui(12.0f)); tDrawText(g, t, tr.withTrimmedLeft(26), juce::Justification::centredLeft, true);
                hit(tr, [] {}, "Draw on it: only this track changes. Dashed: the curve it follows. The marks on top are its shapes. Shift-drag moves the whole curve.");
            }
            {   // what's sent: the controller, and on / off (one menu)
                static const char* cc[3] = {"CC1", "CC11", "CC1 + CC11"};
                const juce::String t = (ex.on ? juce::String("Sending as ") : U8("Off \xc2\xb7 ")) + cc[ex.ccMode] + U8(" \xe2\x96\xbe");
                auto r = juce::Rectangle<float>(target < 0 ? 402.8f : 18 + 90 + 10 + textWidth(ui(12.0f), juce::String(part(target).name) + U8(" \xc2\xb7 its own curve")) + 40 + 16, 9, textWidth(ui(12.0f), t) + 44, 28);
                roomChip(g, r, {}, isHover(r));
                g.setColour(ex.on ? juce::Colour(62, 232, 160) : juce::Colour(90, 76, 66)); g.fillEllipse(r.getX() + 13, r.getCentreY() - 3.5f, 7, 7);
                g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f)); tDrawText(g, t, r.withTrimmedLeft(26), juce::Justification::centredLeft, true);
                hit(r, [this, r] {
                    juce::PopupMenu m; const int cm = proc.doc().expr.ccMode; const bool on = proc.doc().expr.on;
                    m.addItem(1, "CC1, the mod wheel: dynamics in most orchestral libraries", true, cm == 0);
                    m.addItem(2, "CC11, expression: volume swells", true, cm == 1);
                    m.addItem(3, "Both", true, cm == 2);
                    m.addSeparator();
                    m.addItem(10, on ? "Switch the curves off (nothing is sent)" : "Send the curves");
                    menu(m, r, [this] (int res) {
                        if (res >= 1 && res <= 3) { const int i = res - 1; proc.edit("Dynamics controller", [i] (Doc& dd) { dd.expr.ccMode = i; dd.plan.liveWheelCC = i; }); }   /* 1.54: one choice: your wheel live goes out the same way */
                        if (res == 10) proc.edit("Dynamics on/off", [] (Doc& dd) { dd.expr.on = !dd.expr.on; });
                    });
                }, "Which controller the curves are sent as, or switch them off");
            }
            auto sm = juce::Rectangle<float>(1018.5f, 9, 69.6f, 28), rs = juce::Rectangle<float>(1094.2f, 9, 57.8f, 28), zr = juce::Rectangle<float>(1158, 9, 104, 28);
            roomChip(g, sm, "Smooth", isHover(sm)); hit(sm, [this] { smooth(); }, "Smooth the curve you're editing");
            roomChip(g, rs, "Reset", isHover(rs)); hit(rs, [this] { reset(); }, target >= 0 ? "Back to following its curve" : curveSel == 3 ? "The percussion curve back to following the rhythm's" : curveSel == 2 ? "The flourish curve back to following the melody's" : curveSel == 1 ? "The melody curve flat again" : "The rhythm curve back to flat");
            static const char* zn[3] = {"Song", "Section", "4 bars"};
            roomChip(g, zr, juce::String("Zoom: ") + (zoomMode >= 0 ? zn[zoomMode] : "free") + U8(" \xe2\x96\xbe"), isHover(zr));
            hit(zr, [this, zr] {
                juce::PopupMenu m; for (int i = 0; i < 3; ++i) m.addItem(1 + i, zn[i], true, zoomMode == i);
                menu(m, zr, [this] (int res) { if (res > 0) setZoom(res - 1); });
            }, "Show the whole song, the section at the cursor, or 4 bars");
        }
        // ---- the panel
        const juce::Rectangle<float> panel {18, 48, 1244, 538};
        glassPanel(g, panel, 10);
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.08f)); g.fillRect(973.0f, panel.getY() + 1, 1.0f, panel.getHeight() - 2);
        const double at = big().contains(mouse) && isMouseOver() ? tm.beatAt(mouse.x) : proc.playheadBeat();
        const int atSec = sectionAt(d.plan, s.barAt(std::max(0.0, at)));
        auto B = big();
        // the sections along the top, in their colours
        for (size_t si = 0; si < d.plan.sections.size(); ++si) {
            const auto& sec = d.plan.sections[si];
            const double a = s.barStart(sec.startBar), z = s.barStart(sec.endBar);
            if (!tm.visible(a, z)) continue;
            const auto c = sectionColour((int) si);
            const float xa = std::max(X0, tm.xOf(a)), xz = std::min(X0 + XW, tm.xOf(z));
            auto r = juce::Rectangle<float>(xa, 49, xz - xa - 2, 42);
            juce::ColourGradient gr(c.withAlpha(0.19f), 0, r.getY(), c.withAlpha(0.03f), 0, r.getBottom(), false); g.setGradientFill(gr); g.fillRect(r);
            g.setColour(c); g.fillRect(r.getX(), r.getY(), r.getWidth(), 2.0f);
            if (r.getWidth() > 30) {
                g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, s8(sec.name), juce::Rectangle<float>(r.getX() + 10, r.getY() + 7, r.getWidth() - 14, 15), juce::Justification::centredLeft, true);
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, U8("bars ") + juce::String(sec.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sec.endBar), juce::Rectangle<float>(r.getX() + 10, r.getY() + 24, r.getWidth() - 14, 13), juce::Justification::centredLeft, true);
            }
            hit(r, [] {}, s8(sec.name) + U8(" \xc2\xb7 ") + s8(ideaLabel(d.plan, sec)));
        }
        // the whole song, with the window you're looking at (only when zoomed in)
        {
            auto o = overview();
            TimeMap all; all.x = o.getX(); all.w = o.getWidth(); all.start = 0; all.len = std::max(4.0, s.length());
            overviewMap = all;
            if (tm.len < s.length() - 1e-3) {
                g.setColour(juce::Colours::black.withAlpha(0.3f)); g.fillRoundedRectangle(o, 2);
                auto win = juce::Rectangle<float>(all.xOf(tm.start), o.getY(), (float) (tm.len / all.len) * o.getWidth(), o.getHeight());
                g.setColour(juce::Colour(0xffE9DFD2).withAlpha(0.5f)); g.fillRoundedRectangle(win, 2);
            }
        }
        // the dynamics, pp to ff
        {
            static const char* dyn[6] = {"ff", "f", "mf", "mp", "p", "pp"};
            static const float at6[6] = {0.9f, 0.72f, 0.54f, 0.38f, 0.22f, 0.08f};
            for (int i = 0; i < 6; ++i) {
                const float y = B.getBottom() - at6[i] * B.getHeight();
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.05f)); g.fillRect(X0, y, XW, 1.0f);
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(12.0f, Weight::Semibold).italicised());
                tDrawText(g, dyn[i], juce::Rectangle<float>(36, y - 8, 36, 15), juce::Justification::centredRight);
            }
        }
        hZoom.setBounds((int) (B.getRight() - 132), (int) (B.getBottom() - 26), 120, 20);
        hZoom.setValue(zoomValue(tm.len, tl::viewTotal(s), 2.0));
        hZoom.setVisible(tm.len < s.length() - 1e-3 || zoomMode != 0);
        const juce::Colour tc = target < 0 ? juce::Colour(0xffF4D69A).interpolatedWith(curveColour(cur()), curveSel == 0 ? 0.0f : 0.8f) : partColour(target);
        {   // the section lines, the one you're in lit
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(B.toNearestInt());
            for (size_t si = 0; si < d.plan.sections.size(); ++si) {
                const auto& sec = d.plan.sections[si];
                const double a = s.barStart(sec.startBar), z = s.barStart(sec.endBar);
                if (!tm.visible(a, z)) continue;
                const auto c = sectionColour((int) si);
                const float xa = tm.xOf(a), xz = tm.xOf(z);
                if ((int) si == atSec) { g.setColour(c.withAlpha(0.06f)); g.fillRect(juce::Rectangle<float>(xa, B.getY(), xz - xa, B.getHeight())); }
                if (si > 0) { g.setColour(c.withAlpha(0.333f)); g.fillRect(xa, B.getY(), 1.0f, B.getHeight()); }
            }
            tl::tempoMarks(g, tm, s, B.getY(), B.getHeight(), juce::Colour(0xffFFB86B).withAlpha(0.8f), B.getY() + 26);   // 1.65: the tempo changes in Lights too
        }
        juce::Colour dc;
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(B.toNearestInt());
            // 1.22: drawn exactly as it's sent, a point every two pixels, straight between them
            auto curve = [&] (int who) {
                const int pts = (int) std::ceil(tm.len * std::max(1, ex.pointsPerBeat)) + 1;
                const int steps = who >= 0 ? juce::jlimit(120, std::max(120, (int) B.getWidth()), pts * 2) : juce::jlimit(120, 8000, std::max(pts * 2, (int) (B.getWidth() / 2)));
                juce::Path p;
                if (who < 0 && pts <= 8000) {   // a curve: exactly on its points (a pop is one point), straight between them
                    const int ppb = std::max(1, ex.pointsPerBeat);
                    const long i0 = (long) std::floor(tm.start * ppb), i1 = (long) std::ceil((tm.start + tm.len) * ppb);
                    for (long i = i0; i <= i1; ++i) {
                        const double b = (double) i / ppb;
                        const float x = tm.xOf(b), y = B.getBottom() - valueAt(who, std::max(0.0, b)) * B.getHeight();
                        if (i == i0) p.startNewSubPath(x, y); else p.lineTo(x, y);
                    }
                    return p;
                }
                for (int i = 0; i <= steps; ++i) {
                    const double b = tm.start + tm.len * i / steps;
                    const float x = tm.xOf(b), y = B.getBottom() - valueAt(who, b) * B.getHeight();
                    if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
                }
                return p;
            };
            auto c = curve(cur());
            {   // 1.70: a soft light under the curve, as the mockup
                juce::Path fill = c; fill.lineTo(X0 + XW + 2, B.getBottom() + 2); fill.lineTo(X0 - 2, B.getBottom() + 2); fill.closeSubPath();
                juce::ColourGradient gr(tc.withAlpha(ex.on ? (target >= 0 ? 0.22f : 0.3f) : 0.08f), 0, B.getY(), tc.withAlpha(0.0f), 0, B.getBottom(), false);
                g.setGradientFill(gr); g.fillPath(fill);
            }
            {   // dashed: the other curve (or, for a track, the curve it follows in each section)
                juce::Path m;
                if (target >= 0) {
                    for (int i = 0; i <= 400; ++i) { const double b = tm.start + tm.len * i / 400; const float y = B.getBottom() - followedAt(target, b) * B.getHeight(); if (i == 0) m.startNewSubPath(tm.xOf(b), y); else m.lineTo(tm.xOf(b), y); }
                } else m = curve(cur() == -1 ? -2 : cur() == -4 ? -1 : cur() == -2 ? -1 : -2);
                juce::Path dashed; const float dl[] = {5, 5};
                juce::PathStrokeType(1.2f).createDashedStroke(dashed, m, dl, 2);
                dc = target >= 0 ? juce::Colour(0xffF4D69A) : curveColour(cur() == -1 ? -2 : cur() == -4 ? -1 : cur() == -2 ? -1 : -2);
                g.setColour(dc.withAlpha(0.8f)); g.fillPath(dashed);
            }
            if (target >= 0) {   // what you draw on (its curve before the shapes and smoothing), thin
                juce::Path own;
                for (int i = 0; i <= 400; ++i) { const double b = tm.start + tm.len * i / 400; const float y = B.getBottom() - drawnAt(target, b) * B.getHeight(); if (i == 0) own.startNewSubPath(tm.xOf(b), y); else own.lineTo(tm.xOf(b), y); }
                g.setColour(juce::Colour(0xffFFC94A).withAlpha(drawing ? 0.95f : 0.4f)); g.strokePath(own, juce::PathStrokeType(drawing ? 2.0f : 1.0f));
            }
            juce::DropShadow(tc.withAlpha(ex.on ? 0.55f : 0.15f), 8, {0, 0}).drawForPath(g, c);
            g.setColour(ex.on ? tc : faint); g.strokePath(c, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            {   // the shapes strip along the top of the curve
                auto st = shapeStrip();
                if (isHover(st.expanded(0, 3))) { g.setColour(juce::Colours::white.withAlpha(0.03f)); g.fillRoundedRectangle(st.expanded(0, 3), 5); }
                if (target >= 0) {
                    for (auto& m : proc.arrangement().shapes[(size_t) target]) {
                        if (!tm.visible(m.start, m.end)) continue;
                        auto r = juce::Rectangle<float>(tm.xOf(m.start), st.getY(), tm.xOf(m.end) - tm.xOf(m.start), st.getHeight());
                        if (r.getWidth() < 10) continue;
                        shapeMarkDraw(g, r, m.kind, m.mine);
                    }
                    shapes.part = target;
                } else {
                    shapes.part = -1;
                    for (auto& m : shapes.everyone()) {
                        if (!tm.visible(m.start, m.end)) continue;
                        auto r = juce::Rectangle<float>(tm.xOf(m.start), st.getY(), tm.xOf(m.end) - tm.xOf(m.start), st.getHeight());
                        if (r.getWidth() < 6) continue;
                        shapeMarkDraw(g, r, m.kind, true);
                    }
                }
                shapes.strip = st;
                shapes.paintSelection(g);
            }
            tl::playhead(g, tm, proc.playheadBeat(), B.getY(), B.getBottom(), proc.hostPlaying() || proc.previewing());
            if (B.contains(mouse) && isMouseOver() && !lifting) {
                const double b = tm.beatAt(mouse.x);
                const int bar = s.barAt(std::max(0.0, b));
                const ShapeMark* sm = target >= 0 ? shapeAt(proc.arrangement(), target, b) : nullptr;
                const juce::String t = "bar " + juce::String(bar + 1) + "." + juce::String((int) ((b - s.barStart(bar)) / s.beatLen(bar)) + 1) + U8(" \xc2\xb7 ")
                                       + (sm ? s8(sm->why) + U8(" \xc2\xb7 ") : juce::String())
                                       + juce::String(juce::roundToInt(valueAt(cur(), b) * 127)) + (target >= 0 ? U8(" \xc2\xb7 its curve ") + juce::String(juce::roundToInt(followedAt(target, b) * 127)) : juce::String());
                auto lr = juce::Rectangle<float>(mouse.x + 12, mouse.y - 26, textWidth(mono(9.5f), t) + 14, 20);
                if (lr.getRight() > B.getRight()) lr.setX(mouse.x - 12 - lr.getWidth());
                g.setColour(juce::Colour(0xff1A110B)); g.fillRoundedRectangle(lr, 5); g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.18f)); g.drawRoundedRectangle(lr, 5, 1);
                g.setColour(text); g.setFont(mono(9.5f)); tDrawText(g, t, lr, juce::Justification::centred);
            }
        }
        // the bar numbers under it (a click: go there; a double-click: that bar close up)
        {
            const float barW = s.bars > 0 ? tm.xOf(s.barStart(1)) - tm.xOf(s.barStart(0)) : 40.0f;
            int every = 1; for (int st : {1, 2, 4, 8, 16, 32}) { every = st; if (barW * st >= 36) break; }
            for (int b = 0; b < s.bars; ++b) {
                const double a = s.barStart(b);
                if (!tm.visible(a, s.barStart(b + 1)) || b % every != 0) continue;
                const float x = tm.xOf(a);
                if (x < X0 - 1) continue;
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, juce::String(b + 1), juce::Rectangle<float>(x + 3, 354, 30, 13), juce::Justification::centredLeft);
            }
            hitE({X0, 351, XW, 18}, [this] (const juce::MouseEvent& ev) {
                const auto& sg = proc.doc().song; const int bar = sg.barAt(std::max(0.0, tm.beatAt(ev.position.x)) + 1e-6);
                if (ev.getNumberOfClicks() > 1) ed.showCloseUp(target >= 0 ? target : std::max(0, ed.selectedPart), bar);
                else ed.moveTo(sg.barStart(bar));
            }, "Click a bar to go there; double-click it to open it close up");
        }
        {   // the legend
            float x = X0; const float y = 373;
            const juce::String a = target >= 0 ? juce::String(part(target).name) + "'s own curve" : juce::String(cn[curveSel]) + " curve (you edit it)";
            const int other = cur() == -1 ? 1 : cur() == -4 ? 0 : cur() == -2 ? 0 : 1;
            const juce::String b2 = target >= 0 ? juce::String("The ") + (curveOf(d.plan, proc.arrangement(), target, at, s) == 1 ? "melody" : curveOf(d.plan, proc.arrangement(), target, at, s) == 2 ? "flourish" : curveOf(d.plan, proc.arrangement(), target, at, s) == 3 ? "percussion" : "rhythm") + " curve it came from"
                                                : juce::String(cn[other]) + " curve, for comparison";
            g.setColour(tc); g.fillRect(x, y + 6, 16.0f, 2.0f);
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(10.5f)); tDrawText(g, a, juce::Rectangle<float>(x + 22, y, 200, 13), juce::Justification::centredLeft); x += 22 + textWidth(ui(10.5f), a) + 16;
            for (int k = 0; k < 4; ++k) { g.setColour(dc); g.fillRect(x + k * 4.5f, y + 6, 2.5f, 1.0f); }
            g.setColour(juce::Colour(0xffB5A79A)); tDrawText(g, b2, juce::Rectangle<float>(x + 22, y, 220, 13), juce::Justification::centredLeft); x += 22 + textWidth(ui(10.5f), b2) + 16;
            g.setColour(juce::Colour(0xff8C7E72)); tDrawText(g, U8("Double-click: a swell \xc2\xb7 Right-click: crescendo, diminuendo, fp, sfz, pulse"), juce::Rectangle<float>(x, y, X0 + XW - x, 13), juce::Justification::centredLeft, true);
        }
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.07f)); g.fillRect(36.0f, 401.0f, 926.0f, 1.0f);
        // ---- who follows each curve here (click one: its own curve)
        {
            const juce::String where = atSec >= 0 && atSec < (int) d.plan.sections.size() ? U8(" \xc2\xb7 in ") + s8(d.plan.sections[(size_t) atSec].name) : juce::String();
            g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "Who follows each curve" + where, juce::Rectangle<float>(36, 413, 600, 15), juce::Justification::centredLeft);
            for (int k = 0; k < 4; ++k) {
                const float y = 436 + k * 32.0f;
                auto lr = juce::Rectangle<float>(36, y, 96, 24);
                const bool on = target < 0 && curveSel == k;
                if (on) { g.setColour(juce::Colour(0xffE8B66B).withAlpha(0.12f)); g.fillRoundedRectangle(lr, 6); }
                else if (isHover(lr)) { g.setColour(juce::Colours::white.withAlpha(0.04f)); g.fillRoundedRectangle(lr, 6); }
                g.setColour(curveColour(-1 - k)); g.fillEllipse(lr.getX() + 9, lr.getCentreY() - 3.5f, 7, 7);
                g.setColour(text); g.setFont(ui(12.0f, Weight::Medium)); tDrawText(g, cn[k], lr.withTrimmedLeft(23), juce::Justification::centredLeft);
                hit(lr, [this, k] { target = -1; curveSel = k; ed.lightsCurve = k; ed.repaint(); }, juce::String("Show and draw the ") + juce::String(cn[k]).toLowerCase() + " curve");
                std::vector<int> who;
                for (int p = 0; p < kParts; ++p) {
                    if (atSec < 0 || atSec >= (int) proc.arrangement().cells.size()) break;
                    const auto& pe = ex.parts[(size_t) p];
                    const bool own = !pe.own.empty() || pe.offset != 0 || pe.follow < 1 || pe.smooth > 0 || pe.floor > 0 || pe.ceiling < 1;
                    const Role r = proc.arrangement().cells[(size_t) atSec][(size_t) p].role;
                    const int cv = curveOf(d.plan, proc.arrangement(), p, at, s);
                    if (r == Role::Rest && cv == 0 && !own && p != target) continue;
                    if (cv == k) who.push_back(p);
                }
                float x = 137;
                if (who.empty()) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, "nobody here", juce::Rectangle<float>(x, y + 1, 200, 22), juce::Justification::centredLeft); }
                for (int p : who) {
                    const auto& pe = ex.parts[(size_t) p];
                    const bool own = !pe.own.empty() || pe.offset != 0 || pe.follow < 1 || pe.smooth > 0 || pe.floor > 0 || pe.ceiling < 1;
                    const juce::String t = lightShort(p) + (own ? U8(" \xc2\xb7 own curve") : juce::String());
                    auto pr = juce::Rectangle<float>(x, y + 1, textWidth(ui(12.0f), t) + 30, 22);
                    if (pr.getRight() > 962) break;
                    x = pr.getRight() + 6;
                    const auto pc = partColour(p);
                    if (own || p == target) { g.setColour(pc.withAlpha(0.14f)); g.fillRoundedRectangle(pr, 11); g.setColour(pc.withAlpha(p == target ? 0.9f : 0.5f)); g.drawRoundedRectangle(pr.reduced(0.5f), 11, 1); }
                    else { g.setColour(juce::Colours::white.withAlpha(isHover(pr) ? 0.09f : 0.05f)); g.fillRoundedRectangle(pr, 11); g.setColour(juce::Colour(0xffFAD9BB).withAlpha(isHover(pr) ? 0.25f : 0.1f)); g.drawRoundedRectangle(pr.reduced(0.5f), 11, 1); }
                    g.setColour(pc); g.fillEllipse(pr.getX() + 10, pr.getCentreY() - 3, 6, 6);
                    g.setColour(own || p == target ? text : juce::Colour(0xffD9CDBF)); g.setFont(ui(12.0f)); tDrawText(g, t, pr.withTrimmedLeft(21), juce::Justification::centredLeft);
                    hit(pr, [this, p] { target = p; panelTab = 1; }, juce::String(part(p).name) + ": click to give it a curve of its own and draw it");
                }
            }
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));
            tDrawText(g, "Click an instrument: its own curve. Double-click a bar: it opens close up.", juce::Rectangle<float>(137, 566, 600, 13), juce::Justification::centredLeft);
        }

        // ---------------------------------------------------------------- right panel
        auto P = juce::Rectangle<float>(987, 63, 260, 515);
        if (target >= 0 && panelTab != 0) { paintTrack(g, P); return; }
        if (target >= 0) {   // the shapes, for this track: a way back to its settings
            auto bk = juce::Rectangle<float>(P.getX(), P.getY(), P.getWidth(), 28);
            roomChip(g, bk, U8("\xe2\x80\xb9 ") + juce::String(part(target).name) + U8(": its curve"), isHover(bk));
            hit(bk, [this] { panelTab = 1; });
            paintShapes(g, P.withTrimmedTop(44));
            return;
        }
        {
            auto seg = juce::Rectangle<float>(P.getX(), P.getY(), P.getWidth(), 32); track(g, seg, 8);
            const juce::String names[2] = {"Shapes", "Follow"};
            for (int i = 0; i < 2; ++i) {
                auto r = juce::Rectangle<float>(seg.getX() + 4 + i * 127.5f, seg.getY() + 4, 124.5f, 24);
                chip(g, r, names[i], panelTab == i ? ChipStyle::On : ChipStyle::Ghost, isHover(r), 6, 7);
                hit(r, [this, i] { panelTab = i; });
            }
            P = P.withTrimmedTop(44);
        }
        if (panelTab == 0) { paintShapes(g, P); return; }
        float y = P.getY();
        bodyText(g, "Each instrument gets the curve of what it plays in each section, as " + juce::String(ex.ccMode == 0 ? "CC1" : ex.ccMode == 1 ? "CC11" : "CC1 and CC11")
                    + U8(". Recording with the mod wheel draws into the curve of what you record."), {P.getX(), y, P.getWidth(), 48}, 10.5f, juce::Colour(0xff8C7E72));
        y += 61.7f;
        wholeCurve(g, P, y);
        if (ex.melody.empty()) {
            slider(g, P.getX(), y, P.getWidth(), "Melody level (until you draw it)", juce::String(juce::roundToInt((0.55f + ex.gap) * 127)), ex.gap / 0.4f, 0.0f,
                   [this] (float v) { proc.edit("Melody level", [v] (Doc& dd) { dd.expr.gap = std::round(v * 0.4f * 127.0f) / 127.0f; }); }, {});
        }
        g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "Sending now", juce::Rectangle<float>(P.getX(), y, 200, 15), juce::Justification::centredLeft);
        y += 23;
        {
            auto box = juce::Rectangle<float>(P.getX(), y, P.getWidth(), 32);
            g.setColour(juce::Colours::black.withAlpha(0.3f)); g.fillRoundedRectangle(box, 8);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.08f)); g.drawRoundedRectangle(box.reduced(0.5f), 8, 1);
            const bool moving = (proc.hostPlaying() || proc.previewing()) && ex.on;
            const float v = moving ? valueAt(cur(), proc.playheadBeat()) : 0.0f;
            auto bar = juce::Rectangle<float>(box.getX() + 12, box.getCentreY() - 1.5f, box.getWidth() - 60, 3);
            g.setColour(juce::Colour(7, 4, 3)); g.fillRoundedRectangle(bar, 1.5f);
            if (moving) { juce::ColourGradient gr(juce::Colour(154, 107, 44), bar.getX(), 0, juce::Colour(244, 214, 154), bar.getRight(), 0, false); g.setGradientFill(gr); g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * v), 1.5f); }
            g.setColour(moving ? text : faint); g.setFont(mono(9.5f)); tDrawText(g, moving ? juce::String(juce::roundToInt(v * 127)) : U8("\xe2\x80\x94"), box.withTrimmedRight(12), juce::Justification::centredRight);
            hit(box, [] {}, moving ? juce::String("What the ") + juce::String(cn[curveSel]).toLowerCase() + " curve sends now (0 to 127)" : juce::String("What the curve sends while the song plays"));
            y += 48;
        }
        g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(10.5f)); tDrawText(g, "Velocity can follow the curve too", juce::Rectangle<float>(P.getX(), y, P.getWidth(), 13), juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f)); tDrawText(g, "Per track: click an instrument below", juce::Rectangle<float>(P.getX(), y + 14, P.getWidth(), 13), juce::Justification::centredLeft);
    }

    // 1.70: a track's own curve, as the mockup: its family, its name, the sliders, then back and copy
    void paintTrack(juce::Graphics& g, juce::Rectangle<float> P) {
        const auto& ex = proc.doc().expr;
        const auto& pe = ex.parts[(size_t) target];
        g.setColour(partColour(target)); g.setFont(zetta(7, false, 0.35f));
        tDrawText(g, juce::String(familyKicker(target)) + U8(" \xc2\xb7 OWN CURVE"), juce::Rectangle<float>(P.getX(), P.getY(), P.getWidth(), 9), juce::Justification::centredLeft);
        g.setColour(text); g.setFont(ui(20.0f, Weight::Semibold)); tDrawText(g, part(target).name, juce::Rectangle<float>(P.getX(), P.getY() + 13, P.getWidth(), 24), juce::Justification::centredLeft, true);
        float y = P.getY() + 51;
        const int tgt0 = target;
        auto setPe = [this, tgt0] (const char* what, std::function<void(PartExpr&)> f) { proc.edit(what, [tgt0, f] (Doc& dd) { f(dd.expr.parts[(size_t) tgt0]); }); };
        slider(g, P.getX(), y, P.getWidth(), "Follows its curve", juce::String(juce::roundToInt(pe.follow * 100)) + "%", pe.follow, 0.0f,
               [setPe] (float v) { setPe("Track dynamics", [v] (PartExpr& p) { p.follow = v; }); }, {});
        slider(g, P.getX(), y, P.getWidth(), "Louder / softer", (pe.offset >= 0 ? "+" : U8("\xe2\x88\x92")) + juce::String(std::abs(juce::roundToInt(pe.offset * 127))), (pe.offset + 0.5f), 0.5f,
               [setPe] (float v) { setPe("Track dynamics", [v] (PartExpr& p) { p.offset = v - 0.5f; }); }, {});
        slider(g, P.getX(), y, P.getWidth(), "Smoothness", juce::String(juce::roundToInt(pe.smooth * 100)) + "%", pe.smooth, 0.0f,
               [setPe] (float v) { setPe("Track dynamics", [v] (PartExpr& p) { p.smooth = v; }); }, {});
        slider(g, P.getX(), y, P.getWidth(), "Floor (never softer)", juce::String(juce::roundToInt(pe.floor * 127)), pe.floor, 0.0f,
               [setPe] (float v) { setPe("Track floor", [v] (PartExpr& p) { p.floor = std::min(v, p.ceiling - 0.1f); p.floor = std::max(0.0f, p.floor); }); }, {});
        slider(g, P.getX(), y, P.getWidth(), "Ceiling (never louder)", juce::String(juce::roundToInt(pe.ceiling * 127)), pe.ceiling, 0.0f,
               [setPe] (float v) { setPe("Track ceiling", [v] (PartExpr& p) { p.ceiling = std::max(v, p.floor + 0.1f); p.ceiling = std::min(1.0f, p.ceiling); }); }, {});
        g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(10.5f)); tDrawText(g, "Velocity follows", juce::Rectangle<float>(P.getX(), y, 160, 16), juce::Justification::centredLeft);
        auto sw = juce::Rectangle<float>(P.getRight() - 30, y, 30, 16);
        goldSwitch(g, sw, pe.velocity);
        const int tgt = target;
        hit(sw.expanded(4), [this, tgt] { proc.edit("Velocity follows", [tgt] (Doc& dd) { dd.expr.parts[(size_t) tgt].velocity = !dd.expr.parts[(size_t) tgt].velocity; }); }, "Louder notes where the curve is high");
        y += 28;
        if (!pe.own.empty()) { g.setColour(juce::Colour(0xffE8B66B)); g.setFont(ui(9.0f)); tDrawFittedText(g, "It has its own curve now: the sliders above don't change it.", juce::Rectangle<float>(P.getX(), y - 6, P.getWidth(), 12).toNearestInt(), juce::Justification::centredLeft, 1, 0.9f); y += 10; }
        const int cv = curveOf(proc.doc().plan, proc.arrangement(), target, proc.playheadBeat(), proc.doc().song);
        auto rs = juce::Rectangle<float>(P.getX(), y, P.getWidth(), 28), cp = juce::Rectangle<float>(P.getX(), y + 34, P.getWidth(), 28);
        roomChip(g, rs, juce::String("Back to the ") + (cv == 1 ? "melody" : cv == 2 ? "flourish" : cv == 3 ? "percussion" : "rhythm") + " curve", isHover(rs)); hit(rs, [this] { reset(); }, "Back to following its curve (by what it plays in each section)");
        chip(g, cp, U8("Copy to\xe2\x80\xa6"), ChipStyle::On, isHover(cp), 6, 8); hit(cp, [this, cp] { copyMenu(cp); });
        auto sh = juce::Rectangle<float>(P.getX(), cp.getBottom() + 14, P.getWidth(), 24);
        chip(g, sh, U8("Its shapes \xe2\x80\xba"), ChipStyle::Ghost, isHover(sh), 6, 7);
        hit(sh, [this] { panelTab = 0; }, "The swells, crescendos and accents Batuta writes for this track");
    }

    // a slider in the right panel, as the mockup: drag or click; one undo step per drag
    void slider(juce::Graphics& g, float x, float& y, float w, const juce::String& name, const juce::String& shown, float t, float zero,
                std::function<void(float)> set, const juce::String& tip) {
        g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(10.5f)); tDrawText(g, name, juce::Rectangle<float>(x, y, w - 50, 13), juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(mono(9.5f)); tDrawText(g, shown, juce::Rectangle<float>(x, y, w, 13), juce::Justification::centredRight);
        auto tr = juce::Rectangle<float>(x, y + 22, w, 6);
        g.setColour(juce::Colour(7, 4, 3)); g.fillRoundedRectangle(tr, 3);
        t = juce::jlimit(0.0f, 1.0f, t);
        const float a = std::min(zero, t), z = std::max(zero, t);
        if (z - a > 0.001f) { juce::ColourGradient gr(juce::Colour(154, 107, 44), tr.getX(), 0, juce::Colour(244, 214, 154), tr.getRight(), 0, false); g.setGradientFill(gr); g.fillRoundedRectangle(tr.getX() + 1 + (tr.getWidth() - 2) * a, tr.getY() + 1.5f, std::max(2.0f, (tr.getWidth() - 2) * (z - a)), 3, 1.5f); }
        if (zero > 0) { g.setColour(juce::Colour(0xff8C7E72)); g.fillRect(tr.getX() + tr.getWidth() * zero - 0.5f, tr.getY() - 3, 1.0f, 12.0f); }
        auto th = juce::Rectangle<float>(tr.getX() + tr.getWidth() * t - 6, tr.getY() - 7, 12, 20);
        th.setX(juce::jlimit(tr.getX() - 1, tr.getRight() - 11, th.getX()));
        { juce::ColourGradient gr(juce::Colour(251, 231, 189), 0, th.getY(), juce::Colour(169, 119, 47), 0, th.getBottom(), false); g.setGradientFill(gr); g.fillRoundedRectangle(th, 3); }
        hitE(tr.expanded(0, 12), [tr, set] (const juce::MouseEvent& e) { set(juce::jlimit(0.0f, 1.0f, (e.position.x - tr.getX()) / tr.getWidth())); }, "Drag or click");
        if (tip.isNotEmpty()) hits.back().tip = "Drag or click";
        y += 42;
    }
    void wholeCurve(juce::Graphics& g, juce::Rectangle<float> P, float& y) {
        const auto& ex = proc.doc().expr;
        g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "Both curves, every track", juce::Rectangle<float>(P.getX(), y, 240, 15), juce::Justification::centredLeft);
        hit({P.getX(), y, 240, 15}, [] {}, U8("Or hold Shift and drag the curve up or down. Intensity: 0% flat, 100% as drawn, 200% twice the swing."));
        y += 29;
        slider(g, P.getX(), y, P.getWidth(), "Up / down", (ex.offset >= 0 ? "+" : U8("\xe2\x88\x92")) + juce::String(std::abs(juce::roundToInt(ex.offset * 127))),
               (ex.offset + 0.4f) / 0.8f, 0.5f, [this] (float v) { proc.edit("Curve up/down", [v] (Doc& dd) { dd.expr.offset = v * 0.8f - 0.4f; }); }, "Move it");
        slider(g, P.getX(), y, P.getWidth(), "Intensity", juce::String(juce::roundToInt(ex.intensity * 100)) + "%",
               ex.intensity / 2.0f, 0.0f, [this] (float v) { proc.edit("Curve intensity", [v] (Doc& dd) { dd.expr.intensity = std::round(v * 40.0f) / 20.0f; }); }, "Stretch it");
        y += 8;
    }

    void paintShapes(juce::Graphics& g, juce::Rectangle<float> P) {
        const auto& sh = proc.doc().plan.shapes;
        float y = P.getY();
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));
        tDrawFittedText(g, "Swells, crescendos and accents Batuta writes into the curves.", juce::Rectangle<float>(P.getX(), y, P.getWidth(), 30).toNearestInt(), juce::Justification::topLeft, 2, 1.0f);
        y += 42.4f;
        auto seg = juce::Rectangle<float>(P.getX(), y, P.getWidth(), 32); track(g, seg, 8);
        const char* modes[4] = {"Off", "Auto", "More", "Mine"};
        const char* tips[4] = {"No shapes (yours stay)", "Batuta decides where", "Bolder and more often", "Only the shapes you set in the close-up window"};
        for (int i = 0; i < 4; ++i) {
            auto r = juce::Rectangle<float>(seg.getX() + 4 + i * 63.75f, seg.getY() + 4, 60.8f, 24);
            const int m = i == 3 ? 3 : i;
            chip(g, r, modes[i], sh.mode == m ? ChipStyle::On : ChipStyle::Ghost, isHover(r), 6, 7);
            hit(r, [this, m] { proc.edit("Shapes", [m] (Doc& d) { d.plan.shapes.mode = m; }); }, tips[i]);
        }
        y += 43;
        const Shape kinds[6] = {Shape::Swell, Shape::Cresc, Shape::Dim, Shape::FpCresc, Shape::Sfz, Shape::Pulse};
        const char* says[6] = {"long notes breathe", "into a louder section", "phrase and song endings", "held chords before a change", "hits and accents", "a small swell on every beat"};
        for (int i = 0; i < 6; ++i) {
            const Shape k = kinds[i];
            g.setColour(text); g.setFont(ui(12.0f)); tDrawText(g, shapeName(k), juce::Rectangle<float>(P.getX(), y, 200, 15), juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f)); tDrawText(g, says[i], juce::Rectangle<float>(P.getX(), y + 15, 200, 11), juce::Justification::centredLeft);
            auto sw = juce::Rectangle<float>(P.getRight() - 30, y + 5, 30, 16);
            goldSwitch(g, sw, sh.allow[(size_t) k]);
            hit(sw.expanded(4), [this, k] { proc.edit("Shapes", [k] (Doc& d) { d.plan.shapes.allow[(size_t) k] = !d.plan.shapes.allow[(size_t) k]; }); }, juce::String(shapeName(k)) + ": " + says[i]);
            y += 37;
        }
        y += 3;
        slider(g, P.getX(), y, P.getWidth(), "Depth", juce::String(juce::roundToInt(sh.depth * 100)) + "%", sh.depth / 2.0f, 0.0f,
               [this] (float v) { proc.edit("Shape depth", [v] (Doc& d) { d.plan.shapes.depth = std::round(v * 40.0f) / 20.0f; }); }, {});
        auto rw = juce::Rectangle<float>(P.getX(), y + 4, P.getWidth(), 28);
        roomChip(g, rw, "Rewrite shapes here", isHover(rw));
        hit(rw, [this] { rewriteHere(); }, juce::String("Batuta's own shapes again in the bars you see (for this track, or all tracks); your drawn mod wheel there is cleared. The shapes go on ") + (proc.doc().expr.ccMode == 0 ? "CC1" : proc.doc().expr.ccMode == 1 ? "CC11" : "CC1 and CC11") + ", like the curve.");
    }

    void rewriteHere() {
        const auto& s = proc.doc().song;
        const int b0 = s.barAt(std::max(0.0, tm.start)), b1 = s.barAt(std::max(0.0, tm.start + tm.len - 1e-3));
        const int tgt = target;
        proc.edit("Rewrite shapes", [=] (Doc& d) {
            for (auto& e : d.plan.edits) if ((tgt < 0 || e.part == tgt) && e.bar >= b0 && e.bar <= b1) { e.shape = Shape::Auto; e.cc.clear(); }
            shapesToBatuta(d.plan, tgt, b0, b1, d.song);
            d.plan.edits.erase(std::remove_if(d.plan.edits.begin(), d.plan.edits.end(), [] (const BarEdit& e) { return e.empty(); }), d.plan.edits.end());
            if (d.plan.shapes.mode == 0 || d.plan.shapes.mode == 3) d.plan.shapes.mode = 1;
        });
        ed.toast("Shapes rewritten in bars " + juce::String(b0 + 1) + U8("\xe2\x80\x93") + juce::String(b1 + 1) + ".");
    }

    void mouseDown(const juce::MouseEvent& e) override {
        mouse = e.position;
        { shapes.part = target >= 0 ? target : -1; shapes.strip = shapeStrip(); if (shapes.mouseDown(e)) { repaint(); return; } }   // 1.9.4: all curves too
        if (big().expanded(4).contains(e.position) && e.mods.isShiftDown()) {   // Shift-drag: the whole curve up or down
            liftFrom = target < 0 ? proc.doc().expr.offset : proc.doc().expr.parts[(size_t) target].offset; lifting = true; return;
        }
        if (big().expanded(4).contains(e.position)) { startDraft(); drawing = true; lastIdx = -1; drawAt(e.position, true); return; }
        if (overview().expanded(0, 4).contains(e.position)) { draggingWindow = true; moveWindow(e.position.x); return; }
        clickHits(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        mouse = e.position;
        if (shapes.mouseDrag(e)) { repaint(); return; }
        if (lifting) {
            const float dv = (e.mouseDownPosition.y - e.position.y) / big().getHeight();
            const int tgt = target; const float v = juce::jlimit(tgt < 0 ? -0.4f : -0.5f, tgt < 0 ? 0.4f : 0.5f, liftFrom + dv);
            proc.edit("Move the curve", [tgt, v] (Doc& dd) { if (tgt < 0) dd.expr.offset = v; else dd.expr.parts[(size_t) tgt].offset = v; });
            return;
        }
        if (drawing) { drawAt(e.position, false); return; }
        if (draggingWindow) { moveWindow(e.position.x); return; }
        for (auto& h : hits) if (h.r.contains(e.mouseDownPosition) && h.tip == "Drag or click") { h.click(e); break; }
    }
    void mouseUp(const juce::MouseEvent&) override { shapes.mouseUp(); if (drawing) commitDraft(); drawing = false; lifting = false; draggingWindow = false; lastIdx = -1; }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
        const auto& s = proc.doc().song;
        if (e.mods.isCommandDown()) { zoomMode = -1; tl::zoom(tm, s, w.deltaY > 0 ? 1 / 1.2 : 1.2, tm.beatAt(e.position.x)); }
        else tl::scroll(tm, s, -(w.deltaX != 0 ? w.deltaX : w.deltaY) * tm.len * 0.4);
        repaint();
    }
    void mouseMagnify(const juce::MouseEvent& e, float scale) override { zoomMode = -1; tl::zoom(tm, proc.doc().song, 1.0 / scale, tm.beatAt(e.position.x)); repaint(); }
    void mouseMove(const juce::MouseEvent& e) override {
        View::mouseMove(e);
        if (shapeStrip().expanded(0, 4).contains(e.position)) { shapes.part = target >= 0 ? target : -1; setMouseCursor(shapes.cursorAt(e.position)); }
        else if (big().contains(e.position)) setMouseCursor(juce::MouseCursor::CrosshairCursor);
        repaint();
    }
    void auditSet(const char* w, int v) override {
        const juce::String k(w);
        if (k == "target") target = v;
        if (k == "panel") { panelOpen = true; if (v >= 0) panelTab = v; }   // the checks' pictures: Shapes (0), Settings (1)
        if (k == "tracks") tracksOpen = true;
        repaint();
    }
    juce::Rectangle<float> auditRect(const char* w) const override { return juce::String(w) == "shapes" ? shapeStrip() : juce::Rectangle<float>(); }
    float auditX(double b) const override { return tm.xOf(b); }
    bool key(const juce::KeyPress& k) override {
        if ((k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) && shapes.deleteSelected()) { repaint(); return true; }
        return false;
    }

private:
    TimeMap tm, overviewMap;
    ZoomPill hZoom {false};   // 1.3: Sonotation's zoom
    ShapeEditor shapes;
    static inline const juce::Colour kGreen {0xff5FE39A};
    // 1.2: does this track play at this beat (in the idea of that section)?
    bool playsAt(int p, double beat) const {
        const auto& d = proc.doc(); const auto& A = proc.arrangement();
        const int si = sectionAt(d.plan, d.song.barAt(std::max(0.0, beat)));
        if (si < 0 || si >= (int) A.cells.size()) return false;
        return A.cells[(size_t) si][(size_t) p].role != Role::Rest || curveOf(d.plan, A, p, beat, d.song) == 2;
    }
    // pick a track to zoom into: the ones playing here (this section's idea, this job) in green, first
    void trackMenu(juce::Rectangle<float> where, std::vector<int>, int si, double at, int job) {
        const auto& d = proc.doc();
        std::vector<int> here;   // every track doing this job here (with a curve of its own too)
        for (int p : backstageParts()) if (playsAt(p, at) && curveOf(d.plan, proc.arrangement(), p, at, d.song) == job) here.push_back(p);   // 1.84.3: Backstage's order
        juce::PopupMenu m;
        const juce::String jobName = job == 0 ? "the rhythm" : job == 1 ? "the melody" : job == 3 ? "the percussion" : "the flourish";
        if (si >= 0 && si < (int) d.plan.sections.size()) {
            const auto& sec = d.plan.sections[(size_t) si];
            m.addSectionHeader("Playing " + jobName + " in " + s8(sec.name) + ", bar " + juce::String(d.song.barAt(std::max(0.0, at)) + 1) + U8(" \xc2\xb7 ") + s8(ideaLabel(d.plan, sec)));
        } else m.addSectionHeader("Playing " + jobName + " here");
        for (int p : here) m.addColouredItem(1 + p, part(p).name, kGreen, true, p == target);
        if (here.empty()) m.addItem(-1, "Nobody here", false);
        m.addSeparator(); m.addSectionHeader("The others (not playing " + jobName + " here)");
        addInstrumentItems(m, 1, [&] (int p) { return std::find(here.begin(), here.end(), p) == here.end(); }, [this] (int p) { return p == target; });
        menu(m, where, [this] (int r) { if (r > 0) { target = r - 1; panelTab = 1; } });
    }
    int target = -1, zoomMode = 0, lastIdx = -1, panelTab = 0, curveSel = 0;   // curveSel: 0 the rhythm curve, 1 the melody's, 2 the flourish's
    float lastVal = 0;
    bool drawing = false, draggingWindow = false, lifting = false;
    float liftFrom = 0;
    std::vector<float> draft; int draftTarget = -1;   // the curve while you draw it: one undo step when you let go
    void startDraft() {
        const auto& ex = proc.doc().expr; const auto& d0 = proc.doc();
        draftTarget = cur();
        if (target < 0 && curveSel == 3) { draft.assign(ex.master.size(), 0.5f); for (size_t i = 0; i < draft.size(); ++i) draft[i] = ex.percAt((double) i / ex.pointsPerBeat); }
        else if (target < 0 && curveSel == 2) { draft.assign(ex.master.size(), 0.5f); for (size_t i = 0; i < draft.size(); ++i) draft[i] = ex.flourishAt((double) i / ex.pointsPerBeat); }
        else if (target < 0 && curveSel == 1) { draft.assign(ex.master.size(), 0.5f); for (size_t i = 0; i < draft.size(); ++i) draft[i] = ex.melodyAt((double) i / ex.pointsPerBeat); }
        else if (target < 0) draft = ex.master;
        else if (!ex.parts[(size_t) target].own.empty()) draft = ex.parts[(size_t) target].own;
        else {   // the track follows its curve: the drawing starts from what it plays
            draft.assign(ex.master.size(), 0.5f); for (size_t i = 0; i < draft.size(); ++i) { const double bt0 = (double) i / ex.pointsPerBeat; draft[i] = ex.unshownAt(followedAt(target, bt0), bt0, curveOf(d0.plan, proc.arrangement(), target, bt0, d0.song), target); }
            // 1.50: a wheel you recorded on this one instrument (Batuta 1.48-1.49 kept it on the line): it starts the drawing
            for (const auto& L : d0.song.lines) if (L.player == target && !L.wheel.empty())
                for (size_t i = 0; i < draft.size(); ++i) { const double bt0 = (double) i / ex.pointsPerBeat; bool in = false; for (auto& sp : L.wheelSpans) in |= bt0 >= sp.first - 1e-9 && bt0 < sp.second - 1e-9;
                    if (in) draft[i] = ex.unshownAt(wheelAt(L, bt0), bt0, curveOf(d0.plan, proc.arrangement(), target, bt0, d0.song), target); }
        }
        // 1.51: what you drew for this track in the close-up (its bars' mod wheel) is where the drawing starts: the two
        // are one curve (drawing here then replaces the close-up's, so it never snaps back to it)
        if (target >= 0) for (const auto& be : d0.plan.edits) {
            if (be.part != target || be.cc.empty()) continue;
            const double bs = d0.song.barStart(be.bar), bl = d0.song.barLen(be.bar);
            for (size_t i = 0; i < draft.size(); ++i) {
                const double bt0 = (double) i / ex.pointsPerBeat;
                if (bt0 < bs - 1e-9 || bt0 >= bs + bl - 1e-9) continue;
                const float x = (float) ((bt0 - bs) / bl);
                float v = be.cc.front().second;
                for (size_t k = 0; k + 1 < be.cc.size(); ++k) if (x >= be.cc[k].first && x <= be.cc[k + 1].first) { const float w = be.cc[k + 1].first - be.cc[k].first; v = w > 1e-6f ? be.cc[k].second + (be.cc[k + 1].second - be.cc[k].second) * (x - be.cc[k].first) / w : be.cc[k].second; break; }
                if (x > be.cc.back().first) v = be.cc.back().second;
                draft[i] = ex.unshownAt(v - ex.parts[(size_t) target].offset, bt0, curveOf(d0.plan, proc.arrangement(), target, bt0, d0.song), target);
            }
        }
    }
    void commitDraft() {
        if (draft.empty()) return;
        const auto c = draft; const int tgt = draftTarget;
        proc.edit(tgt == -4 ? "Draw the percussion curve" : tgt == -3 ? "Draw the flourish curve" : tgt == -2 ? "Draw the melody curve" : tgt < 0 ? "Draw the rhythm curve" : "Draw " + juce::String(part(tgt).name) + "'s curve", [c, tgt] (Doc& dd) {
            if (tgt == -4) dd.expr.perc = c;
            else if (tgt == -3) dd.expr.flourish = c;
            else if (tgt == -2) dd.expr.melody = c;
            else if (tgt < 0) dd.expr.master = c;
            else { auto& pe = dd.expr.parts[(size_t) tgt]; pe.own = c; pe.offset = 0;
                   for (auto& L : dd.song.lines) if (L.player == tgt) { L.wheel.clear(); L.wheelSpans.clear(); }   // 1.50: its own curve has it all now
                   for (auto& be : dd.plan.edits) if (be.part == tgt) be.cc.clear();   // 1.51: and the close-up's mod wheel for this track (it started the drawing)
                   dd.plan.edits.erase(std::remove_if(dd.plan.edits.begin(), dd.plan.edits.end(), [] (const BarEdit& be) { return be.empty(); }), dd.plan.edits.end()); }
        });
        draft.clear();
    }

    void setZoom(int m) {
        zoomMode = m;
        const auto& d = proc.doc();
        if (m == 0) { tm.start = 0; tm.len = d.song.length(); }
        else if (m == 1) {
            const int si = std::max(0, std::min(ed.selectedSection, (int) d.plan.sections.size() - 1));
            if (!d.plan.sections.empty()) { tm.start = d.song.barStart(d.plan.sections[(size_t) si].startBar); tm.len = d.song.barStart(d.plan.sections[(size_t) si].endBar) - tm.start; }
        } else { const int bar = d.song.barAt(std::max(0.0, proc.playheadBeat())); tm.start = d.song.barStart(bar); tm.len = d.song.barStart(std::min(d.song.bars, bar + 4)) - tm.start; }
        tl::fitView(tm, d.song, tm.len);
    }
    void moveWindow(float x) {
        const double b = overviewMap.beatAt(x) - tm.len / 2;
        tm.start = b; tl::fitView(tm, proc.doc().song, tm.len); zoomMode = -1; repaint();
    }
    void drawAt(juce::Point<float> p, bool first) {
        const auto& d = proc.doc();
        auto B = big();
        const int ppb = d.expr.pointsPerBeat;
        const int n = (int) d.expr.master.size();
        if (n < 2) return;
        const int idx = juce::jlimit(0, n - 1, (int) std::lround(tm.beatAt(p.x) * ppb));
        float v = juce::jlimit(0.0f, 1.0f, (B.getBottom() - p.y) / B.getHeight());
        if (target < 0) v = d.expr.unshownAt(v, tm.beatAt(p.x), curveSel, -1);   // the curves show Up/down and Intensity: what you draw is what's sent
        const int from = lastIdx < 0 ? idx : lastIdx; const float fromV = lastIdx < 0 ? v : lastVal;
        if (draft.size() != (size_t) n) draft.resize((size_t) n, v);
        const int a = std::min(from, idx), b = std::max(from, idx);
        for (int k = a; k <= b && k < (int) draft.size(); ++k) {
            const float t = b == a ? 1.0f : (float) (k - from) / (float) (idx - from);
            draft[(size_t) k] = from == idx ? v : fromV + (v - fromV) * t;
        }
        // soften the edges of what you drew into what was there (no step where the pencil starts or stops)
        juce::ignoreUnused(first, ppb);
        lastIdx = idx; lastVal = v;
        repaint();
    }
    void smooth() {
        const int tgt = cur();
        proc.edit("Smooth", [tgt] (Doc& dd) {
            auto& ex = dd.expr;
            if (tgt == -2 && ex.melody.empty()) { ex.melody.resize(ex.master.size()); for (size_t i = 0; i < ex.melody.size(); ++i) ex.melody[i] = ex.melodyAt((double) i / ex.pointsPerBeat); }
            if (tgt == -4 && ex.perc.empty()) { ex.perc.resize(ex.master.size()); for (size_t i = 0; i < ex.perc.size(); ++i) ex.perc[i] = ex.percAt((double) i / ex.pointsPerBeat); }
            if (tgt == -3 && ex.flourish.empty()) { ex.flourish.resize(ex.master.size()); for (size_t i = 0; i < ex.flourish.size(); ++i) ex.flourish[i] = ex.flourishAt((double) i / ex.pointsPerBeat); }
            auto& c = tgt == -4 ? ex.perc : tgt == -3 ? ex.flourish : tgt == -2 ? ex.melody : tgt < 0 ? ex.master : ex.parts[(size_t) tgt].own;
            if (tgt >= 0 && c.empty()) { ex.parts[(size_t) tgt].smooth = std::min(1.0f, ex.parts[(size_t) tgt].smooth + 0.25f); return; }
            std::vector<float> o = c;
            const int w = std::max(1, ex.pointsPerBeat);   // 1.22: about a beat each side at any resolution (before: 2 points, which was a beat)
            for (size_t i = 0; i < c.size(); ++i) { float s = 0; int n = 0; for (int k = -w; k <= w; ++k) { const int j = (int) i + k; if (j >= 0 && j < (int) c.size()) { s += o[(size_t) j]; ++n; } } c[i] = s / (float) n; }
        });
    }
    void reset() {
        const int tgt = cur();
        proc.edit("Reset dynamics", [tgt] (Doc& dd) {
            if (tgt == -4) dd.expr.perc.clear();
            else if (tgt == -3) dd.expr.flourish.clear();
            else if (tgt == -2) dd.expr.melody.clear();
            else if (tgt < 0) { dd.expr.master.clear(); dd.expr.fit(dd.song.length()); }
            else dd.expr.parts[(size_t) tgt] = PartExpr();
        });
    }
    void copyMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader("Copy " + juce::String(part(target).name) + "'s dynamics to");
        addInstrumentItems(m, 1, [this] (int p) { return p != target; });
        m.addSeparator(); m.addItem(100, "Its whole family");
        const int tgt = target;
        menu(m, where, [this, tgt] (int r) {
            if (r <= 0) return;
            proc.edit("Copy dynamics", [tgt, r] (Doc& dd) {
                for (int p = 0; p < kParts; ++p) {
                    if (p == tgt) continue;
                    if ((r == 100 && part(p).family == part(tgt).family) || r == p + 1) dd.expr.parts[(size_t) p] = dd.expr.parts[(size_t) tgt];
                }
            });
        });
    }
};

std::unique_ptr<View> makeExpression(BatutaEditor& e) { return std::make_unique<ExpressionView>(e); }
