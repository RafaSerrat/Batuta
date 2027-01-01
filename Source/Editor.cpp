#include "BinaryData.h"
#ifndef BATUTA_VERSION
#define BATUTA_VERSION "dev"
#endif
#include "Editor.h"
#include "Licence.h"
#include "LogoStage.h"
#include "StageSkins.h"
#include "Icons.h"

using namespace look;
using namespace bt;

// ================================================================ view basics
View::View(BatutaEditor& e) : ed(e), proc(e.proc) { setWantsKeyboardFocus(false); setMouseClickGrabsKeyboardFocus(false); }
bool View::isHover(juce::Rectangle<float> r) const { return r.contains(mouse) && isMouseOver(); }
// 1.84.8: the menu opens by what you clicked, from where this view really is (your screenshot of 21 Dec 20:39: the section's
// menu opened outside Batuta's window, away from its button: the view sat elsewhere than the old fixed offset assumed)
void View::menu(juce::PopupMenu& m, juce::Rectangle<float> r, std::function<void(int)> done) {
    if (isShowing() && !audit::on) { ed.showMenuAt(m, localAreaToGlobal(r.toNearestInt()), std::move(done)); return; }
    ed.showMenu(m, r.translated(0, (float) BatutaEditor::Top), std::move(done));
}
bool View::clickHits(const juce::MouseEvent& e) {
    for (int i = (int) hits.size() - 1; i >= 0; --i)
        if (hits[(size_t) i].r.contains(e.position)) { auto f = hits[(size_t) i].click; f(e); repaint(); return true; }
    return false;
}
void View::mouseDown(const juce::MouseEvent& e) { clickHits(e); }
void View::mouseMove(const juce::MouseEvent& e) {
    mouse = e.position;
    int h = -1;
    for (int i = (int) hits.size() - 1; i >= 0; --i) if (hits[(size_t) i].r.contains(e.position)) { h = i; break; }
    if (h != hover) { hover = h; setTooltip(h >= 0 ? hits[(size_t) h].tip : juce::String()); repaint(); }
    setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

// ================================================================ overlays (Overlay is in Editor.h)
class KeyCard : public Overlay {
public:
    KeyCard(BatutaEditor& e, int from, int to) : Overlay(e), fromBar(from), toBar(to) {
        const auto& s = ed.proc.doc().song;
        const KeySpan* k = s.keyAtBar(std::max(0, from));
        curTonic = k ? k->tonic : 0; curMode = k ? k->mode : 0;
        tonic = curTonic; mode = curMode;
        scope = from < 0 ? 0 : (ed.hasSelection() && from == ed.selFrom && to == ed.selTo ? 2 : 1);
    }
    void paint(juce::Graphics& g) override {
        hits.clear();
        if (asking > 0) { paintAsk(g); return; }
        // the card grows with the list of modes, so nothing below it sits on top of the modes
        card = juce::Rectangle<float>(200, 24, 880, std::min(760.0f, modesHeight() + 396)).translated(moved.x, moved.y);
        drawCard(g);
        const auto& s = ed.proc.doc().song;
        const float L = card.getX() + 34;
        const KeySpan* k0 = s.keyAtBar(0);
        cardHead(g, "The key", "Key", U8("Now ") + s8(keyText(curTonic, curMode)) + (k0 && !k0->userSet ? U8(" \xc2\xb7 found, ") + juce::String(juce::roundToInt(k0->sure * 100)) + U8("% sure") : juce::String(U8(" \xc2\xb7 set by you"))));
        // applies to
        float y = card.getY() + 88;
        sectionTitle(g, "Applies to", {L, y, 200, 16});
        y += 22;
        const int sec = sectionAt(ed.proc.doc().plan, std::max(0, fromBar));
        const auto& plan = ed.proc.doc().plan;
        juce::StringArray scopes {"Whole song", sec >= 0 && sec < (int) plan.sections.size() ? "Section " + s8(plan.sections[(size_t) sec].name) : juce::String("This section")};
        if (ed.hasSelection()) scopes.add(ed.selectionText());
        track(g, {L, y, 140.0f * scopes.size() + 6, 36}, 11);
        for (int i = 0; i < scopes.size(); ++i) {
            auto r = juce::Rectangle<float>(L + 3 + i * 140.0f, y + 3, 136, 30);
            chip(g, r, scopes[i], scope == i ? ChipStyle::On : ChipStyle::Ghost, hov(r), 6, 7.5f);
            hit(r, [this, i] { scope = i; });
        }
        y += 54;
        sectionTitle(g, "Tonic", {L, y, 200, 16}); y += 22;
        static const char* names[] = {"C", "C\xe2\x99\xaf", "D", "E\xe2\x99\xad", "E", "F", "F\xe2\x99\xaf", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B"};
        for (int t = 0; t < 12; ++t) {
            auto r = juce::Rectangle<float>(L + t * 66.0f, y, 60, 34);
            chip(g, r, U8(names[t]), t == tonic ? ChipStyle::On : ChipStyle::Off, hov(r), 9);   // 1.24: the standard button (what's chosen: white, as everywhere)
            if (t == curTonic && t != tonic) { g.setColour(juce::Colour(0xffE8B66B).withAlpha(0.8f)); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1.2f); }
            hit(r, [this, t] { tonic = t; });
        }
        y += 50;
        // the 38 modes, by family
        const auto& lib = orch::modeLibrary();
        for (auto& fam : orch::modeFamilies()) {
            sectionTitle(g, s8(fam), {L, y, 400, 14}); y += 18;
            float xx = L;
            for (int m = 0; m < (int) lib.size(); ++m) {
                if (lib[(size_t) m].family != fam) continue;
                const auto nm = s8(lib[(size_t) m].name);
                const float w = textWidth(ui(12), nm) + 24;
                if (xx + w > card.getRight() - 30) { xx = L; y += 30; }
                auto r = juce::Rectangle<float>(xx, y, w, 26);
                const bool on = m == mode, cur = m == curMode && tonic == curTonic;
                chip(g, r, nm, on ? ChipStyle::On : ChipStyle::Off, hov(r), 4);   // 1.24: the standard button
                if (cur && !on) { g.setColour(juce::Colour(0xffE8B66B).withAlpha(0.8f)); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1.2f); }
                hit(r, [this, m] { mode = m; });
                xx += w + 7;
            }
            y += 36;
        }
        // what happens: under the modes, never over them
        auto info = juce::Rectangle<float>(L, std::max(y + 4, card.getBottom() - 140), card.getWidth() - 68, 64);
        optionBox(g, info, false);
        const auto from = s8(keyText(curTonic, curMode)), to = s8(keyText(tonic, mode));
        label(g, from + U8(" \xe2\x86\x92 ") + to, info.reduced(16, 8).withHeight(20), 13.0f, text, juce::Justification::centredLeft, Weight::Semibold);
        const int shift = orch::transposeShift(curTonic, tonic);
        juce::String expl;
        if (tonic == curTonic && mode == curMode) expl = "That's the key now. Pick another tonic or mode.";
        else expl = "Transpose moves the notes " + (shift == 0 ? juce::String("into the new mode") : juce::String(std::abs(shift)) + (std::abs(shift) == 1 ? " semitone " : " semitones ") + (shift > 0 ? "up" : "down"))
                  + (mode != curMode ? ", scale degree by scale degree" : "") + ". Just set the key keeps the notes and reads the harmony in the new key.";
        bodyText(g, expl, info.reduced(16, 8).withTrimmedTop(22), 12);
        auto trR = juce::Rectangle<float>(card.getRight() - 34 - (textWidth(ui(12.0f, Weight::Semibold), "Transpose to " + to) + 40), info.getBottom() + 16, textWidth(ui(12.0f, Weight::Semibold), "Transpose to " + to) + 40, 32);
        auto setR = juce::Rectangle<float>(trR.getX() - 8 - 140, info.getBottom() + 16, 140, 32);
        chip(g, setR, "Just set the key", ChipStyle::Off, hov(setR), 6, 9);
        chip(g, trR, "Transpose to " + to, ChipStyle::On, hov(trR), 6, 9);
        hit(setR, [this] { apply(false); });
        hit(trR, [this] { apply(true); });
    }
private:
    int fromBar, toBar, scope = 0, tonic = 0, mode = 0, curTonic = 0, curMode = 0;
    // the height the families of modes take (the same wrapping as paint)
    float modesHeight() const {
        const auto& lib = orch::modeLibrary();
        const float L = 234, R = 200 + 880 - 30;
        float h = 0;
        for (auto& fam : orch::modeFamilies()) {
            h += 18;
            float xx = L;
            for (auto& m : lib) {
                if (m.family != fam) continue;
                const float w = textWidth(ui(12), s8(m.name)) + 24;
                if (xx + w > R) { xx = L; h += 30; }
                xx += w + 7;
            }
            h += 36;
        }
        return h;
    }
    void range(int& a, int& b) const {
        const auto& d = ed.proc.doc();
        if (scope == 0) { a = 0; b = d.song.bars; return; }
        if (scope == 2 && ed.hasSelection()) { a = ed.selFrom; b = ed.selTo; return; }
        const int si = sectionAt(d.plan, std::max(0, fromBar));
        if (si >= 0) { a = d.plan.sections[(size_t) si].startBar; b = d.plan.sections[(size_t) si].endBar; } else { a = 0; b = d.song.bars; }
    }
    void apply(bool transpose) {
        int a, b; range(a, b);
        const int ft = curTonic, fm = curMode, tt = tonic, tm = mode;
        const auto name = s8(keyText(tonic, mode));
        before = ed.proc.doc().song;
        ed.proc.edit(transpose ? "Transpose to " + name : "Key " + name, [=] (Doc& d) {
            if (transpose) transposeDoc(d, a, b, ft, fm, tt, tm);   // 1.21: your kept bars move too
            else setKey(d.song, a, b, tt, tm);
        });
        ed.toast((transpose ? "Transposed to " : "Key set to ") + name + U8(". Cmd+Z to undo."));
        // some notes now fall outside the key: ask
        Song now = ed.proc.doc().song;
        const int off = offKeyNotes(now, a, b, false, &before);
        if (off <= 0) { close(); return; }
        asking = off; askFrom = a; askTo = b; keyName = name;
        repaint();
    }
    // "N notes fall outside D Dorian. Move them into the key?"
    int asking = 0, askFrom = 0, askTo = 0;
    juce::String keyName;
    Song before;
    void paintAsk(juce::Graphics& g) {
        card = juce::Rectangle<float>(340, 250, 600, 250).translated(moved.x, moved.y);
        drawCard(g);
        const float L = card.getX() + 34;
        cardHead(g, "The key", "Notes outside the key", juce::String(asking) + (asking == 1 ? " note falls" : " notes fall") + " outside " + keyName + ".");
        bodyText(g, U8("Move them to the nearest note of the key? Quick chromatic passing notes stay as they are. One Cmd+Z puts them back."),
                 {L, card.getY() + 92, card.getWidth() - 68, 50}, 12.5f);
        auto yesR = juce::Rectangle<float>(card.getRight() - 34 - 220, card.getBottom() - 54, 220, 32);
        auto noR = juce::Rectangle<float>(yesR.getX() - 8 - 130, card.getBottom() - 54, 130, 32);
        chip(g, noR, "No, keep them", ChipStyle::Off, hov(noR), 6, 9);
        chip(g, yesR, "Yes, move them into the key", ChipStyle::On, hov(yesR), 6, 9);
        hit(noR, [this] { close(); });
        hit(yesR, [this] {
            const int a = askFrom, b = askTo; const Song was = before;
            ed.proc.edit("Move notes into " + keyName, [=] (Doc& d) { offKeyNotes(d.song, a, b, true, &was); });
            ed.toast(juce::String(asking) + U8(" notes moved into the key. Cmd+Z to undo."));
            close();
        });
    }
};

class TextCard : public Overlay {
public:
    TextCard(BatutaEditor& e, const juce::String& t, const juce::String& initial, std::function<void(const juce::String&)> d) : Overlay(e), title(t), done(std::move(d)) {
        field.setText(initial, false);
        field.setFont(ui(13.0f));
        field.setJustification(juce::Justification::centredLeft);
        field.onReturnKey = [this] { finish(); };
        field.onEscapeKey = [this] { close(); };
        addAndMakeVisible(field);
    }
    void resized() override { card = {420, 280, 440, 200}; field.setBounds(card.reduced(30, 0).withTrimmedTop(72).withHeight(34).toNearestInt()); }
    void cardMoved() override { field.setBounds(card.reduced(30, 0).withTrimmedTop(72).withHeight(34).toNearestInt()); }
    void visibilityChanged() override { if (isVisible()) { field.grabKeyboardFocus(); field.selectAll(); } }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        {   // 1.24: a long question: the heading, and what's in brackets on a small line under it (before: cut off)
            const auto hb = card.reduced(30, 0).withTrimmedTop(24).withHeight(28);
            juce::String h = title, sub;
            if (textWidth(ui(21, Weight::Semibold), h) > hb.getWidth() && h.contains(" (")) { sub = h.fromFirstOccurrenceOf(" (", false, false).upToLastOccurrenceOf(")", false, false); h = h.upToFirstOccurrenceOf(" (", false, false); }
            heading(g, h, sub.isEmpty() ? hb : hb.translated(0, -8), 19);
            if (sub.isNotEmpty()) label(g, sub.substring(0, 1).toUpperCase() + sub.substring(1), hb.translated(0, 18).withHeight(18), 11.5f, muted);
        }
        auto okR = juce::Rectangle<float>(card.getRight() - 150, card.getBottom() - 54, 120, 32);
        auto cancel = juce::Rectangle<float>(card.getX() + 30, card.getBottom() - 54, 100, 32);
        chip(g, okR, "Done", ChipStyle::On, hov(okR), 12, 8.5f); hit(okR, [this] { finish(); });
        chip(g, cancel, "Cancel", ChipStyle::Off, hov(cancel), 12, 8.5f); hit(cancel, [this] { close(); });
    }
private:
    juce::String title; std::function<void(const juce::String&)> done;
    juce::TextEditor field;
    void finish() { auto t = field.getText().trim(); auto f = done; close(); if (t.isNotEmpty() && f) f(t); }
};

// 1.15: tap the tempo: click TAP (or press any key) on the beat, four times or more
class TapCard : public Overlay {
public:
    explicit TapCard(BatutaEditor& e) : Overlay(e) { card = {420, 250, 440, 260}; setWantsKeyboardFocus(true); }
    void visibilityChanged() override { if (isVisible()) grabKeyboardFocus(); }
    bool keyPressed(const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { close(); return true; } if (k == juce::KeyPress::returnKey) { use(); return true; } tap(); return true; }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        heading(g, "Tap the tempo", card.reduced(30, 0).withTrimmedTop(24).withHeight(28), 19);
        bodyText(g, "Click TAP on the beat (or press any key), four times or more.", card.reduced(30, 0).withTrimmedTop(58).withHeight(20), 12.5f);
        auto t = juce::Rectangle<float>(card.getX() + 30, card.getY() + 92, 180, 90);
        chip(g, t, "Tap", ChipStyle::On, hov(t), 8, 11.0f); hit(t, [this] { tap(); });
        g.setColour(juce::Colour(0xffF3EADF)); g.setFont(mono(30.0f));
        tDrawText(g, bpm > 0 ? juce::String(bpm, 1) + " BPM" : juce::String("--"), juce::Rectangle<float>(t.getRight() + 20, t.getY(), card.getRight() - t.getRight() - 50, 90), juce::Justification::centred);
        auto okR = juce::Rectangle<float>(card.getRight() - 150, card.getBottom() - 54, 120, 32);
        auto cancel = juce::Rectangle<float>(card.getX() + 30, card.getBottom() - 54, 100, 32);
        chip(g, okR, "Use it", bpm > 0 ? ChipStyle::On : ChipStyle::Off, hov(okR), 12, 8.5f); hit(okR, [this] { use(); });
        chip(g, cancel, "Cancel", ChipStyle::Off, hov(cancel), 12, 8.5f); hit(cancel, [this] { close(); });
    }
private:
    std::vector<double> taps; double bpm = 0;
    void tap() {
        const double now = juce::Time::getMillisecondCounterHiRes();
        if (!taps.empty() && now - taps.back() > 2500) taps.clear();   // a pause: start again
        taps.push_back(now); if (taps.size() > 8) taps.erase(taps.begin());
        if (taps.size() >= 2) { const double per = (taps.back() - taps.front()) / (double) (taps.size() - 1); bpm = juce::jlimit(20.0, 300.0, std::round(60000.0 / per * 10.0) / 10.0); }
        repaint();
    }
    void use() {
        if (bpm <= 0) return;
        const double v = bpm; ed.proc.edit("Tempo", [v] (Doc& dd) { dd.song.bpm = v; analyse(dd.song); });
        ed.toast("Tempo " + juce::String(v, 1) + " BPM. Cmd+Z goes back.", 4); close();
    }
};

// 1.14: a question with two or three answers (replace or cancel, delete or keep, save or not)
class ChoiceCard : public Overlay {
public:
    ChoiceCard(BatutaEditor& e, const juce::String& t, const juce::String& b, juce::StringArray bt, std::function<void(int)> d)
        : Overlay(e), title(t), body(b), buttons(std::move(bt)), done(std::move(d)) { card = {390, 270, 500, 210}; }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        heading(g, title, card.reduced(30, 0).withTrimmedTop(24).withHeight(28), 19);
        bodyText(g, body, card.reduced(30, 0).withTrimmedTop(60).withHeight(60), 13);
        float x = card.getRight() - 30;
        for (int i = buttons.size() - 1; i >= 0; --i) {
            const float w = std::max(96.0f, textWidth(ui(12, Weight::Semibold), buttons[i]) + 32);
            auto r = juce::Rectangle<float>(x - w, card.getBottom() - 54, w, 32); x -= w + 8;
            chip(g, r, buttons[i], i == buttons.size() - 1 ? ChipStyle::On : ChipStyle::Off, hov(r), 12, 8.5f);
            hit(r, [this, i] { auto f = done; close(); if (f) f(i); });
        }
    }
private:
    juce::String title, body; juce::StringArray buttons; std::function<void(int)> done;
};

// ================================================================ Set up your DAW: the template and four steps (1.42: for each DAW)
static juce::File dawFile() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Batuta").getChildFile("daw.txt"); }
class SetupCard : public Overlay {
public:
    explicit SetupCard(BatutaEditor& e) : Overlay(e) {
        card = {150, 64, 980, 660};
        const auto f = dawFile(); if (f.existsAsFile()) daw = juce::jlimit(0, kDaws - 1, f.loadFileAsString().trim().getIntValue());
    }
    static constexpr int kDaws = 8;
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        const float L = card.getX() + 34, T = card.getY();
        cardHead(g, "Set up your DAW", "Batuta plays your instruments, in any DAW", "Load your instruments inside Batuta: nothing to route, the same in every DAW. Pick yours for the two lines that differ.");
        // the DAWs
        static const char* names[kDaws] = {"Logic Pro", "Ableton Live", "Cubase / Nuendo", "Studio One", "Reaper", "Bitwig", "FL Studio", "Other / Pro Tools"};
        {
            float xx = L;
            for (int i = 0; i < kDaws; ++i) {
                const float w = textWidth(ui(12.0f, Weight::Semibold), names[i]) + 24;
                auto r = juce::Rectangle<float>(xx, T + 104, w, 28); xx += w + 6;
                chip(g, r, names[i], daw == i ? ChipStyle::On : ChipStyle::Off, hov(r), 6, 8.0f);
                hit(r, [this, i] { daw = i; if (!audit::on) { auto f = dawFile(); f.getParentDirectory().createDirectory(); f.replaceWithText(juce::String(i)); } repaint(); });
            }
        }
        struct Step { const char* t; const char* d; };
        // 1.43: the way that works the same in every DAW: your instruments inside Batuta (no tracks, no routing, no
        // Batuta Link); for mixing, Batuta's audio outputs by section; for full control, Drag MIDI onto your own tracks
        static const char* first[kDaws] = {
            "Instrument slot \xe2\x80\xba AU Instruments \xe2\x80\xba Score Design Lab \xe2\x80\xba Batuta, on a Software Instrument track. To mix by section, pick Batuta \xe2\x80\xba Multi-Output (16xStereo).",
            "Drag Batuta (Plug-Ins \xe2\x80\xba VST3 or Audio Units \xe2\x80\xba Score Design Lab) onto a MIDI track. Arm it or set Monitor to In, so your keyboard reaches it.",
            "Add Batuta as an Instrument track (VST3). Monitor on, so your keyboard reaches it.",
            "Drag Batuta (VST3) in as an Instrument track. Monitor on, so your keyboard reaches it.",
            "Add Batuta on a track (FX \xe2\x80\xba VST3i \xe2\x80\xba Batuta). Arm it with monitoring on, so your keyboard reaches it.",
            "Add Batuta (VST3) on an Instrument track. Arm it, so your keyboard reaches it.",
            "Add Batuta (VST3) to the Channel Rack and select it, so your keyboard reaches it.",
            "Any DAW: Batuta on an instrument track (VST3 or Audio Unit). Pro Tools has no Batuta yet (it needs AAX): use the Batuta app (Applications) with your keyboard and speakers." };
        static const char* outs[kDaws] = {
            "In Logic: the + under Batuta's channel in the Mixer adds each output.",
            "In Live: an Audio track per section, Audio From \xe2\x80\xba Batuta's track \xe2\x80\xba Batuta 3/4 (5/6...), Monitor \xe2\x80\xba In.",
            "In Cubase: activate Batuta's outputs 3-4, 5-6... (VST Instruments window, its outputs button): each gets a channel.",
            "In Studio One: in Batuta's instrument (its outputs list), activate 3-4, 5-6...: each gets a channel.",
            "In Reaper: right-click Batuta in its FX chain \xe2\x80\xba Build multichannel routing for output of selected FX.",
            "In Bitwig: show Batuta's extra outputs on its device (its chains) and give each its own channel.",
            "In FL Studio: Batuta's wrapper (the cog) \xe2\x80\xba Processing: send outputs 3-4, 5-6... to their own mixer tracks.",
            "In your DAW: the same way you turn on any instrument's extra outputs." };
        const juce::String s1 = U8(first[daw]);
        const juce::String s3 = U8("Backstage \xe2\x80\xba an instrument's Out \xe2\x96\xbe \xe2\x80\xba by section: strings 3-4, woodwinds 5-6, brass 7-8, percussion 9-10, keys and harp 11-12 (the rest 1-2). ") + U8(outs[daw]);
        const juce::String st[4][2] = {
            {"Batuta on an instrument track", s1},
            {"Load your instruments inside Batuta", U8("Backstage: click an instrument's \"Plays...\" line and pick your sample player or library and its patch. Batuta plays them itself: no tracks to route. Save it as a profile and every song starts ready.")},
            {"Mix by section (if you want)", s3},
            {"Every instrument on its own track: Drag MIDI", U8("Drag MIDI (bottom right) puts the orchestration as MIDI on your own tracks, one per instrument (named, as listed here), for full mix control.")} };
        float y = T + 148;
        for (int i = 0; i < 4; ++i) {
            auto row = juce::Rectangle<float>(L, y, 610, 92);
            g.setColour(line); g.fillRect(row.getX(), row.getBottom() - 1, row.getWidth(), 1.0f);
            auto n = juce::Rectangle<float>(L, y + 12, 30, 30);
            g.setColour(juce::Colour(0xffE8B66B).withAlpha(0.14f)); g.fillEllipse(n); g.setColour(juce::Colour(0xffE8B66B)); g.setFont(ui(13, Weight::Semibold)); tDrawText(g, juce::String(i + 1), n, juce::Justification::centred);
            g.setColour(text); g.setFont(ui(15, Weight::Semibold)); tDrawText(g, st[i][0], juce::Rectangle<float>(L + 46, y + 10, 560, 22), juce::Justification::centredLeft);
            const bool withButton = false;   // 1.71.2: no template any more (Drag MIDI makes the tracks, named)
            bodyText(g, st[i][1], {L + 46, y + 34, withButton ? 410.0f : 560.0f, 56}, 12.5f);
            if (withButton) {
                dragChip = juce::Rectangle<float>(L + 470, y + 18, 140, 36);
                chip(g, dragChip, U8("Save template"), ChipStyle::On, hov(dragChip), 9, 9);
                g.setColour(dim); g.setFont(ui(10.5f)); tDrawText(g, "or drag it into your DAW", dragChip.translated(0, 38).withHeight(16), juce::Justification::centred);
            }
            y += 96;
        }
        g.setColour(dim); g.setFont(ui(10.5f));   // 1.44
        tDrawText(g, U8("DAW names belong to their owners; Batuta isn't affiliated with them."), juce::Rectangle<float>(L, card.getBottom() - 34, 600, 16), juce::Justification::centredLeft);
        // the tracks it makes
        auto R = juce::Rectangle<float>(card.getRight() - 300, T + 148, 264, 480);
        g.setColour(juce::Colour(0xff21170D)); g.fillRoundedRectangle(R, 4);
        g.setColour(line2); g.drawRoundedRectangle(R.reduced(0.5f), 4, 1);
        g.setColour(dim); g.setFont(ui(11.5f, Weight::Medium)); tDrawText(g, "The tracks Drag MIDI gives you", R.reduced(16, 0).withHeight(34), juce::Justification::centredLeft);
        const auto& d = ed.proc.doc();
        {   // 1.4: every output, in Batuta's order, named as in the template (two columns when they're many)
            std::vector<int> order; for (int o : bt::outputOrder(d)) if (o < batuta::kDupBase && !outputAt(d, o).retired && !(o < bt::kParts && outputAt(d, o).perc < 0 && bt::partDuplicate(outputAt(d, o).part))) order.push_back(o);   // 1.71.2: the tracks Drag MIDI gives (every output: versions and extra percussion too)
            const int n = (int) order.size(), perCol = 30;
            const float colW = n > perCol ? 128.0f : 248.0f, rowH = std::min(18.6f, (R.getHeight() - 60.0f) / (float) std::min(n, perCol));
            for (int i = 0; i < n && i < 2 * perCol; ++i) {
                const int o = order[(size_t) i];
                const float xx = R.getX() + 12 + (i / perCol) * colW, yy = R.getY() + 36 + (i % perCol) * rowH;
                const auto& x = outputAt(d, o);
                g.setColour(x.perc >= 0 ? juce::Colour(bt::percCatalog()[(size_t) x.perc].colour) : partColour(x.part)); g.fillRoundedRectangle(xx + 2, yy + 5, 7, 4, 2);
                const auto tr = juce::Rectangle<float>(xx + 14, yy, colW - 16, rowH);
                g.setColour(muted); g.setFont(mono(n > perCol ? 9.0f : 11.0f));
                { typo::Quiet q; tDrawText(g, s8(x.track), tr, juce::Justification::centredLeft, true); }   // 1.24: two narrow columns: a long name ends in "...", whole on hover (1.71.2: named as Drag MIDI names them)
                hit(tr, [] {}, s8(x.track));
            }
            if (n > 2 * perCol) { g.setColour(dim); g.setFont(ui(10)); tDrawText(g, "+ " + juce::String(n - 2 * perCol) + " more", R.withTrimmedTop(R.getHeight() - 22).reduced(16, 0), juce::Justification::centredLeft); }
        }
    }
    void mouseDown(const juce::MouseEvent& e) override { armed = dragChip.contains(e.position); dragged = false; if (!armed) overlayDown(e); }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (!armed) { overlayDrag(e); return; }
        if (dragged || e.getDistanceFromDragStart() < 6) return;
        dragged = true;
        auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Batuta template.mid");
        const auto bytes = bt::templateMidi(ed.proc.doc());
        if (!f.replaceWithData(bytes.data(), bytes.size())) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; }   // 1.84.1
        if (!audit::on) juce::DragAndDropContainer::performExternalDragDropOfFiles({f.getFullPathName()}, false, this);
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if (armed && !dragged && dragChip.contains(e.position)) {
            auto dir = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta"); dir.createDirectory();
            auto f = dir.getChildFile("Batuta template.mid");
            const auto bytes = bt::templateMidi(ed.proc.doc());
            if (!f.replaceWithData(bytes.data(), bytes.size())) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); armed = false; return; }   // 1.84.1
            if (!audit::on) f.revealToUser();
            ed.toast(U8("Saved Batuta template.mid in Music \xe2\x80\xba Batuta. Open or import it in your DAW, or drag it in (tracks, tempo and markers)."), 8);
        }
        armed = false; moving = false;
    }
private:
    juce::Rectangle<float> dragChip;
    bool armed = false, dragged = false;
    int daw = 0;   // 1.42: the DAW you picked (remembered)
};
void BatutaEditor::showSetup() { showOverlay(std::make_unique<SetupCard>(*this)); }

// ================================================================ the content (1280 x 800, scaled)
class Content : public juce::Component {
public:
    // what's happening floats above the bar, over the places: a message, or the bars you picked
    void paintOverChildren(juce::Graphics& g) override {
        if (ed.liveFull) return;
        const float y = BatutaEditor::H - 48;
        {
            const bool sel = ed.hasSelection();
#if BATUTA_SHOT   // the test tool: a message stays on screen (the clock would make screenshots differ run to run)
            const bool toastOn = ed.toastText.isNotEmpty() && ed.toastUntil != 0;
#else
            const bool toastOn = ed.toastText.isNotEmpty() && juce::Time::getMillisecondCounter() < ed.toastUntil;
#endif
            if (toastOn) {
                // 1.24: one size; a long message gets more lines, growing upward (before: squeezed into two, cut off)
                const float full = textWidth(ui(11.5f), ed.toastText);
                const float tw = juce::jmin(620.0f, full + 32);
                const int lines = juce::jlimit(1, 4, (int) std::ceil(full * 1.08f / (tw - 28)));
                const float th = lines == 1 ? 34.0f : 14.0f + 14.5f * (float) lines;
                auto info = juce::Rectangle<float>(BatutaEditor::W * 0.5f - tw * 0.5f, 646 - th, tw, th);
                glassPanel(g, info, 6);
                g.setColour(amber.withAlpha(0.55f)); g.drawRoundedRectangle(info.reduced(0.5f), 6, 1);
                g.setColour(text); g.setFont(ui(11.5f));
                tDrawFittedText(g, ed.toastText, info.reduced(14, 4).toNearestInt(), juce::Justification::centred, lines, 1.0f);
            } else if (sel && (overlay == nullptr || !overlay->isVisible())) {   // 1.72.6: never over a window (Reharmonize...)
                const auto t = ed.selectionText() + U8("   \xc3\x97");
                const float tw = juce::jmin(420.0f, textWidth(ui(12.0f, Weight::Medium), t) + 30);
                auto r = juce::Rectangle<float>(BatutaEditor::W * 0.5f - tw * 0.5f, 614, tw, 30);
                glassPanel(g, r, 6);
                g.setColour(amber.withAlpha(0.6f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1);
                g.setColour(juce::Colour(0xffF5D9A8)); g.setFont(ui(12.0f, Weight::Medium));
                tDrawText(g, t, r.reduced(14, 0), juce::Justification::centred, true);
            }
        }
    }
private:
public:
    explicit Content(BatutaEditor& e) : ed(e) {}
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override {
        knobDrag = -1;
        if (bpmRect.contains(e.position)) { bpmDrag = true; bpmMoved = false; bpm0 = ed.proc.doc().song.bpm; return; }   // 1.15: drag it up and down, or click it
        for (int i = 0; i < (int) knobs.size(); ++i) if (knobs[(size_t) i].r.contains(e.position)) {
            knobDrag = i; knobV0 = knobs[(size_t) i].v;
            knobs[(size_t) i].set(knobV0, true);   // the undo step for this turn of the knob
            return;
        }
        for (int i = (int) hits.size() - 1; i >= 0; --i) if (hits[(size_t) i].r.contains(e.position)) { auto f = hits[(size_t) i].click; f(e); repaint(); return; }
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (bpmDrag) {   // 1.15: up faster, down slower; with Shift, in tenths
            const float dy = e.mouseDownPosition.y - e.position.y;
            if (!bpmMoved && std::abs(dy) < 3) return;
            bpmMoved = true;
            const double v = juce::jlimit(20.0, 300.0, e.mods.isShiftDown() ? std::round((bpm0 + dy * 0.05) * 10.0) / 10.0 : std::round(bpm0 + dy * 0.25));
            if (std::abs(v - ed.proc.doc().song.bpm) > 1e-9) ed.proc.edit("Tempo", [v] (Doc& dd) { dd.song.bpm = v; analyse(dd.song); });
            repaint(); return;
        }
        if (knobDrag >= 0 && knobDrag < (int) knobs.size()) {
            const float nv = juce::jlimit(0.0f, 1.0f, knobV0 + (e.mouseDownPosition.y - e.position.y) / 160.0f);
            knobs[(size_t) knobDrag].set(nv, false);
            repaint(); return;
        }
        if (!dragArmed || e.getDistanceFromDragStart() < 6 || dragStarted) return;
        if (!dragRect.contains(e.mouseDownPosition)) return;
        dragStarted = true;
        auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(juce::File::createLegalFileName(s8(ed.proc.doc().song.title)) + " - Batuta.mid");
        if (ed.proc.exportMidiPick(f, ed.dragPick) == juce::File()) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; }   // 1.84.1
        if (!audit::on) juce::DragAndDropContainer::performExternalDragDropOfFiles({f.getFullPathName()}, false, this);
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if (bpmDrag) { bpmDrag = false; if (!bpmMoved) tempoMenu(bpmRect); return; }
        if (knobDrag >= 0) { knobDrag = -1; return; }
        if (dragArmed && !dragStarted && dragRect.contains(e.position) && dragRect.contains(e.mouseDownPosition)) {
            auto dir = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta");
            dir.createDirectory();
            auto f = dir.getNonexistentChildFile(juce::File::createLegalFileName(s8(ed.proc.doc().song.title)) + " - Batuta", ".mid");
            if (ed.proc.exportMidiPick(f, ed.dragPick) == juce::File()) ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); else
            ed.toast("Saved " + f.getFileName() + " in Music > Batuta: " + juce::String(ed.dragPickCount()) + " tracks, one per output.", 6);
        }
        dragStarted = false;
    }
    void mouseMove(const juce::MouseEvent& e) override {
        mouse = e.position;
        bool h = false; juce::String tip;
        for (auto& x : hits) if (x.r.contains(mouse)) { h = true; tip = x.tip; }
        dragArmed = dragRect.contains(mouse);
        setMouseCursor(h ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        if (tip != lastTip) { lastTip = tip; ed.tips.displayTip(e.getScreenPosition(), tip); if (tip.isEmpty()) ed.tips.hideTip(); }
        repaint(0, 0, BatutaEditor::W, BatutaEditor::Top); repaint(0, BatutaEditor::H - 150, BatutaEditor::W, 150);
    }
    void mouseExit(const juce::MouseEvent&) override { mouse = {-1, -1}; repaint(); }
    std::unique_ptr<Overlay> overlay;
    void setOverlay(std::unique_ptr<Overlay> o) {
        if (!ed.activated && o && !o->isLicenceCard()) return;   // 1.85: nothing but the licence card until Batuta is activated
        overlay = std::move(o);
        if (overlay) {
#if BATUTA_SHOT   // the screenshot tool has no message loop: close at once
            overlay->onClose = [this] { overlay.reset(); repaint(); };
#else
            // 1.72.6: gone from the screen at once (your report of 11:36: Use these chords changed the chords and the window
            // stayed open), then deleted once the click is over
            overlay->onClose = [this] {
                if (overlay) { overlay->setVisible(false); overlay->setInterceptsMouseClicks(false, false); }
                repaint();
                juce::MessageManager::callAsync([sp = juce::Component::SafePointer<Content>(this), gone = overlay.get()] { if (sp && sp->overlay.get() == gone) { sp->overlay.reset(); sp->repaint(); } });
            };
#endif
            addAndMakeVisible(*overlay); overlay->setBounds(getLocalBounds());
        }
    }
    // 1.82.5: a small card (a name to type) over the card that's open: that card stays (hidden) and comes back when the
    // small one closes. Before, the small card replaced it, so typing a name in "Make it an idea" (or naming an
    // orchestration, a rhythm...) deleted the card that was waiting for the name, and Logic crashed on OK
    std::unique_ptr<Overlay> parked, dying;
    void setOverlayOnTop(std::unique_ptr<Overlay> o) {
        if (!ed.activated && o && !o->isLicenceCard()) return;
        if (!overlay || !overlay->isVisible()) { setOverlay(std::move(o)); return; }
        parked = std::move(overlay);
        parked->setVisible(false);
        overlay = std::move(o);
        overlay->onClose = [this] {
            dying = std::move(overlay);   // the small card: deleted once its click is over
            if (dying) { dying->setVisible(false); dying->setInterceptsMouseClicks(false, false); }
            overlay = std::move(parked);
            if (overlay) overlay->setVisible(true);
            repaint();
#if !BATUTA_SHOT
            juce::MessageManager::callAsync([sp = juce::Component::SafePointer<Content>(this)] { if (sp) sp->dying.reset(); });
#endif
        };
        addAndMakeVisible(*overlay); overlay->setBounds(getLocalBounds());
    }
public:
    std::vector<Hit>& auditHits() { return hits; }
    Overlay* auditOverlay() { return overlay.get(); }
    void auditCloseOverlay() { overlay.reset(); }
private:
    BatutaEditor& ed;
    std::vector<Hit> hits;
    juce::Point<float> mouse {-1, -1};
    juce::Rectangle<float> dragRect;
    juce::Rectangle<float> bpmRect; bool bpmDrag = false, bpmMoved = false; double bpm0 = 120;   // 1.15
    bool dragArmed = false, dragStarted = false;
    struct Knob { juce::Rectangle<float> r; float v; std::function<void(float, bool)> set; int steps = 0; };
    std::vector<Knob> knobs;
    int knobDrag = -1; float knobV0 = 0;
    juce::String lastTip;
    void hit(juce::Rectangle<float> r, std::function<void()> f, const juce::String& tip) { hits.push_back({r, [f] (const juce::MouseEvent&) { f(); }, tip, true}); }
    // LOOP: what Batuta's own playback goes round (Logic has its own cycle)
    void loopMenu(juce::Rectangle<float> where) {
        auto& p = ed.proc;
        const auto& d = p.doc();
        juce::PopupMenu m;
        m.addSectionHeader("Loop Batuta's playback (the DAW stopped)");
        m.addItem(1, "Off", true, !p.loopOn);
        m.addItem(2, ed.hasSelection() ? "The bars you picked (" + juce::String(ed.selFrom + 1) + U8("\xe2\x80\x93") + juce::String(ed.selTo) + ")" : juce::String("The bars you picked (pick bars on a timeline first)"), ed.hasSelection());
        const int bar = d.song.barAt(std::max(0.0, p.cursorBeat + 1e-6));
        const int si = sectionAt(d.plan, bar);
        m.addItem(3, si >= 0 && si < (int) d.plan.sections.size() ? "The section at the cursor: " + s8(d.plan.sections[(size_t) si].name) : juce::String("The section at the cursor"), si >= 0);
        m.addItem(4, "The bar at the cursor (" + juce::String(bar + 1) + ")");
        m.addItem(5, "Two bars from the cursor");
        m.addItem(6, "Four bars from the cursor");
        ed.showMenu(m, where, [this, bar, si] (int r) {
            auto& p = ed.proc; const auto& s = p.doc().song;
            if (r <= 0) return;
            if (r == 1) { p.loopOn = false; return; }
            int a = bar, b = bar + 1;
            if (r == 2) { a = ed.selFrom; b = ed.selTo; }
            if (r == 3 && si >= 0) { a = p.doc().plan.sections[(size_t) si].startBar; b = p.doc().plan.sections[(size_t) si].endBar; }
            if (r == 5) b = bar + 2;
            if (r == 6) b = bar + 4;
            b = std::min(b, s.bars);
            p.loopOn = true; p.loopFrom = s.barStart(a); p.loopTo = s.barStart(b);
            ed.toast("Looping bars " + juce::String(a + 1) + U8("\xe2\x80\x93") + juce::String(b) + U8(". Space plays. In your DAW, use its own cycle."), 5);
            if (p.previewing()) p.startPreview(p.loopFrom);
        });
    }
    // the tempo: a few common ones, Logic's tempo map, the tempo changes
    void tempoMenu(juce::Rectangle<float> where) {
        auto& p = ed.proc;
        const auto& s = p.doc().song;
        juce::PopupMenu m;
        m.addSectionHeader("Tempo of the song (your DAW's tempo is used while it plays)");
        m.addItem(10, U8("Type the tempo\xe2\x80\xa6 (now ") + juce::String(s.bpm, s.bpm == std::floor(s.bpm) ? 0 : 1) + " BPM)");   // 1.14: any tempo, not a list
        m.addItem(11, U8("Tap the tempo\xe2\x80\xa6"));   // 1.15
        m.addSeparator();
        m.addSectionHeader(s.tempo.empty() ? juce::String("No tempo changes") : juce::String((int) s.tempo.size()) + " tempo changes (Sections shows them)");
        m.addItem(1, p.learningTempo.load() ? juce::String("Stop learning the DAW's tempo map") : juce::String("Learn tempo map from your DAW (then press play in your DAW)"));
        m.addItem(2, U8("Save tempo map and markers for your DAW\xe2\x80\xa6"));
        m.addItem(3, "Clear the tempo changes", !s.tempo.empty());
        ed.showMenu(m, where, [this] (int r) {
            auto& p = ed.proc;
            if (r == 10) { askTempo(); return; }
            if (r == 11) { ed.tapTempo(); return; }
            if (r == 1) ed.learnTempo();
            if (r == 2) ed.saveTempoMap();
            if (r == 3) p.edit("Clear tempo changes", [] (Doc& dd) { dd.song.tempo.clear(); });
        });
    }
    void askTempo() {   // 1.14: type any tempo (20 to 300 BPM, decimals too)
        const double now = ed.proc.doc().song.bpm;
        ed.askText("Tempo of the song (BPM, 20 to 300)", juce::String(now, now == std::floor(now) ? 0 : 1), [this] (const juce::String& t) {
            const double v = t.retainCharacters("0123456789.,").replaceCharacter(',', '.').getDoubleValue();
            if (v < 20 || v > 300) { ed.toast("A tempo between 20 and 300 BPM, please.", 5); return; }
            ed.proc.edit("Tempo", [v] (Doc& dd) { dd.song.bpm = std::round(v * 10.0) / 10.0; analyse(dd.song); });
        });
    }
    bool hov(juce::Rectangle<float> r) const { return r.contains(mouse); }
};

static const char* tabNames[7] = {"Podium", "Ideas", "Sections", "Stage", "Lights", "Backstage", "Console"};
// 1.9: six places on the same stage (Sections is reached from the players and the strip)
// 1.63: and Sections, one click away (it was reached only through Ideas, the players or the strip)
static const int placeTab[7] = {3, 0, 1, 2, 4, 6, 5};
static const char* placeName[7] = {"Stage", "Podium", "Ideas", "Sections", "Lights", "Mixer", "Backstage"};   // 1.83: the Console is the Mixer

// 1.30: the Stage's look is kept between sessions, in a small file next to Batuta's songs
// 1.42: how middle C is named, as in your DAW (C3, C4 or C5), kept next to the stage look
static juce::File middleCFile() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Batuta").getChildFile("middle c.txt"); }
static void loadMiddleC() { const auto f = middleCFile(); if (f.existsAsFile()) { const int v = f.loadFileAsString().trim().getIntValue(); if (v >= 3 && v <= 5) bt::middleCOctave() = v; } }
static void saveMiddleC(int v) { bt::middleCOctave() = v; if (!audit::on) { auto f = middleCFile(); f.getParentDirectory().createDirectory(); f.replaceWithText(juce::String(v)); } }
static juce::File skinFile() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Batuta").getChildFile("stage look.txt"); }
// 1.34: three looks: 0 the Hall (the whole orchestra; 1.35: the first look, for a new user), 1 the logo stage, 2 the Showroom
static const char* skinName(int s) { return s == 1 ? "logo" : s == 2 ? "showroom" : "hall"; }
static int loadStageSkin() {
    const auto f = skinFile(); if (!f.existsAsFile()) return 0;
    const auto t = f.loadFileAsString().trim(); return t == "logo" ? 1 : t == "showroom" ? 2 : 0;
}
void BatutaEditor::setStageSkin(int s) {
    stageSkin = s == 1 || s == 2 ? s : 0;
    if (!audit::on) { auto f = skinFile(); f.getParentDirectory().createDirectory(); f.replaceWithText(skinName(stageSkin)); }
    if (content) content->repaint();
    for (auto& v : views) if (v) v->repaint();
}
juce::Point<float> BatutaEditor::pinOf(int p) const {
    if (stageSkin == 1) return logostage::pin(p);
    return photostage::pin(stageSkin, p);
}
char BatutaEditor::labelSideOf(int p) const { return stageSkin == 1 ? logostage::labelSide(p) : photostage::labelSide(stageSkin, p); }
juce::Rectangle<float> BatutaEditor::podiumPic() const {
    if (stageSkin == 1) return logostage::podium().expanded(40, 30);
    const auto& b = photostage::skin(stageSkin).podium;
    return b.empty() ? juce::Rectangle<float>(-4000, -4000, 1, 1) : juce::Rectangle<float>(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0);
}

void BatutaEditor::drawHall(juce::Graphics& g) {
    static const juce::Image stage = juce::ImageCache::getFromMemory(BinaryData::stage_jpg, BinaryData::stage_jpgSize);
    static const juce::Image showroom = juce::ImageCache::getFromMemory(BinaryData::showroom_jpg, BinaryData::showroom_jpgSize);
    g.fillAll(juce::Colour(0xff0B0604));
    const juce::Image& pic = stageSkin == 1 ? logostage::stageImage() : stageSkin == 2 ? showroom : stage;
    if (pic.isValid()) {
        const float k = (float) W / 1536.0f * cam.z;
        const auto tl = hallPoint(0, 0);
        g.drawImage(pic, juce::Rectangle<float>(tl.x, tl.y, 1536.0f * k, 1024.0f * k));
    }
    if (cam.dim > 0.001f) { g.setColour(juce::Colour(0xff0A0604).withAlpha(cam.dim)); g.fillAll(); }
    if (cam.cool > 0.001f) { g.setColour(juce::Colour(0xff10141A).withAlpha(cam.cool)); g.fillAll(); }
    // 1.70: the top and bottom bars are solid bands (drawn with the page)
}

void Content::paint(juce::Graphics& g) {
    const float W = (float) BatutaEditor::W, H = (float) BatutaEditor::H;
    hits.clear(); if (typo::on) typo::frame(this);
    ed.drawHall(g);
    if (ed.current == 4 && !ed.cardMode && !ed.liveFull) { g.setColour(juce::Colour(12, 8, 5)); g.fillRect(0.0f, 76.0f, W, 600.0f); }   // 1.70: Lights is a dark room (as the mockup)
    auto& proc = ed.proc;
    const auto& d = proc.doc();
    if (ed.liveFull) {   // 1.9 · Live: the hall only, the small white logo, the section, Esc
        g.setGradientFill(juce::ColourGradient(juce::Colours::black.withAlpha(0.55f), 0, 0, juce::Colours::black.withAlpha(0.0f), 0, 90, false)); g.fillRect(0.0f, 0.0f, W, 90.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colours::black.withAlpha(0.0f), 0, H - 150, juce::Colours::black.withAlpha(0.7f), 0, H, false)); g.fillRect(0.0f, H - 150, W, 150.0f);
        hallMark(g, {20, 14, 44, 34}, juce::Colours::white, true);
        g.setColour(juce::Colours::white.withAlpha(0.85f)); g.setFont(zetta(9, false, 0.5f)); tDrawText(g, "BATUTA", juce::Rectangle<float>(72, 14, 140, 34), juce::Justification::centredLeft);
        auto esc = juce::Rectangle<float>(W - 128, 16, 112, 30);
        chip(g, esc, U8("Esc \xc2\xb7 back"), ChipStyle::Off, hov(esc), 4, 8.0f);
        hit(esc, [this] { ed.setLiveFull(false); }, "Back to the stage (Esc)");
        const int bar = d.song.barAt(std::max(0.0, proc.playheadBeat()));
        const int si = sectionAt(d.plan, bar);
        const juce::String nm = si >= 0 && (size_t) si < d.plan.sections.size() ? s8(d.plan.sections[(size_t) si].name) : juce::String("Live");
        g.setColour(text); g.setFont(ui(26.0f, Weight::Semibold)); tDrawText(g, nm, juce::Rectangle<float>(0, H - 104, W, 36), juce::Justification::centred);
        g.setColour(dim); g.setFont(ui(12.0f));
        tDrawText(g, U8("Bar ") + juce::String(bar + 1) + U8("  \xc2\xb7  Space plays and stops  \xc2\xb7  play your keyboard: the orchestra follows  \xc2\xb7  Esc goes back"), juce::Rectangle<float>(0, H - 64, W, 20), juce::Justification::centred);
        return;
    }
    // ---- 1.70: the top bar, as the approved mockup: a solid band 72 high with a gold hairline under it.
    // Left: the song, then one pill (tempo, tempo map, time signature, key). Centre: the lit logo, on the piano.
    // Right: undo, redo, then the seven pages as round icons (the one you are on shows its name)
    const juce::Colour pillBg = juce::Colours::white.withAlpha(0.035f), pillLine = juce::Colour(0xffFAD9BB).withAlpha(0.16f), iconLine = juce::Colour(0xffFAD9BB).withAlpha(0.22f);
    const juce::Colour cream {0xffE9DFD2}, ink {0xff1A0F0A}, grey {0xff8C7E72}, soft {0xffB5A79A}, gold {0xffE8B66B};
    {
        juce::DropShadow(juce::Colours::black.withAlpha(0.5f), 24, {0, 8}).drawForRectangle(g, juce::Rectangle<int>(0, 0, (int) W, 72));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1C120C), 0, 0, juce::Colour(0xff0E0906), 0, 72, false)); g.fillRect(0.0f, 0.0f, W, 72.0f);
        g.setColour(juce::Colour(0xffE8B66B).withAlpha(0.22f)); g.fillRect(0.0f, 71.0f, W, 1.0f);
    }
    const float bY = 19, bH = 34;
    auto pill = [&] (juce::Rectangle<float> r, bool hover, float rad) {
        g.setColour(hover ? juce::Colours::white.withAlpha(0.07f) : pillBg); g.fillRoundedRectangle(r, rad);
        g.setColour(hover ? juce::Colour(0xffFAD9BB).withAlpha(0.3f) : pillLine); g.drawRoundedRectangle(r.reduced(0.5f), rad, 1.0f);
    };
    auto vsep = [&] (float x, float y, float h, juce::Colour c) { g.setColour(c); g.fillRect(x, y, 1.0f, h); };
    {
        auto r = juce::Rectangle<float>(16, bY, 170, bH);
        pill(r, hov(r), 17);
        g.setFont(ui(13.0f)); g.setColour(grey); tDrawText(g, U8("\xe2\x80\xb9 \xe2\x80\xba"), juce::Rectangle<float>(30, 28, 20, 16), juce::Justification::centredLeft);
        g.setColour(cream); g.setFont(ui(13.0f, Weight::Semibold));
        tDrawFittedText(g, s8(d.song.title), juce::Rectangle<int>(51, 28, 108, 16), juce::Justification::centredLeft, 1, 0.8f);
        g.setColour(grey); g.setFont(ui(13.0f)); tDrawText(g, U8("\xe2\x96\xbe"), juce::Rectangle<float>(164, 28, 10, 16), juce::Justification::centredLeft);
        hit(r, [this, r] { ed.songMenu(r); }, "Your song: new, open or import a MIDI file, demo songs, the DAW's tempo map, markers and template. You can also drop a MIDI file on this window.");
        const bool changes = !d.song.tempo.empty();
        const double nowBpm = changes ? bt::bpmAt(d.song, proc.playheadBeat()) : d.song.bpm;   // 1.65: the tempo where you are
        const juce::String bpmT = (std::abs(nowBpm - std::round(nowBpm)) < 0.05 ? juce::String(juce::roundToInt(nowBpm)) : juce::String(nowBpm, 1)) + " BPM";   // 1.86: String(x, 0) printed 83.0001
        auto P = juce::Rectangle<float>(194, bY, 260.7f, bH);
        auto bp = juce::Rectangle<float>(195, bY, 67.2f, bH), tw = juce::Rectangle<float>(263.2f, bY, 30.9f, bH), ts = juce::Rectangle<float>(295.1f, bY, 45.6f, bH), kr = juce::Rectangle<float>(341.7f, bY, 112.0f, bH);
        pill(P, false, 17);
        for (auto q : {bp, tw, ts, kr}) if (hov(q)) { juce::Graphics::ScopedSaveState ss(g); juce::Path cl; cl.addRoundedRectangle(P.reduced(1), 16); g.reduceClipRegion(cl); g.setColour(juce::Colours::white.withAlpha(0.05f)); g.fillRect(q); }
        vsep(262.2f, 27, 18, pillLine); vsep(294.1f, 27, 18, pillLine); vsep(340.7f, 27, 18, pillLine);
        g.setColour(cream); g.setFont(mono(12.0f)); tDrawFittedText(g, bpmT, bp.toNearestInt(), juce::Justification::centred, 1, 0.8f);
        bpmRect = bp;   // 1.15: drag up and down to change it; click for typing, tapping and the tempo map
        hits.push_back({bp, [this, bp] (const juce::MouseEvent&) { tempoMenu(bp); }, juce::String("Drag up or down to change the tempo (Shift: in tenths). Click: type it, tap it, or the tempo map.") + (changes ? juce::String(" ") + juce::String((int) d.song.tempo.size()) + " tempo changes." : juce::String()) + " When the DAW plays, the DAW's tempo is used.", true});
        g.setColour(changes ? gold : gold.withAlpha(0.55f)); g.setFont(ui(13.0f)); tDrawText(g, U8("\xe2\x88\xbf"), tw, juce::Justification::centred);
        hit(tw, [this, tw] { tempoMenu(tw); }, changes ? "The tempo map: " + juce::String((int) d.song.tempo.size()) + " tempo changes. Click: learn it from your DAW, save it, or clear it" : juce::String("The tempo map: learn it from your DAW, or save it for your DAW"));
        g.setColour(cream); g.setFont(mono(12.0f));
        tDrawText(g, juce::String(d.song.num) + "/" + juce::String(d.song.den) + (d.song.meter.empty() ? juce::String() : juce::String("+")), ts, juce::Justification::centred);
        hit(ts, [this, ts] { ed.meterMenu(ts, -1); }, "The time signature: the whole song's (from bar 1), or a change from a bar on (like your DAW).");
        const KeySpan* k = d.song.keyAtBar(0);
        juce::String kt = s8(keyText(k ? k->tonic : 0, k ? k->mode : 0)) + (d.song.keys.size() > 1 ? " +" + juce::String((int) d.song.keys.size() - 1) : juce::String());
        if (textWidth(ui(13.0f), kt) > 82.0f)   // 1.24: the short names where the long ones don't fit
            kt = kt.replace("Harmonic minor", "harm. minor").replace("Melodic minor", "mel. minor").replace("Mixolydian", "Mixolyd.").replace("Phrygian dominant", "Phryg. dom.");
        if (textWidth(ui(13.0f), kt) > 74.0f)   // 1.84.9: still too long: shorter again, never cut with dots
            kt = kt.replace("Phryg. dom.", "Phr. dom.").replace("harm. minor", "harm. min.").replace("mel. minor", "mel. min.");
        g.setColour(cream); g.setFont(ui(13.0f));
        tDrawFittedText(g, kt, juce::Rectangle<int>(354, 28, 80, 16), juce::Justification::centredLeft, 1, 0.7f);
        tDrawText(g, U8("\xe2\x96\xbe"), juce::Rectangle<float>(435.2f, 28, 10, 16), juce::Justification::centredLeft);
        hit(kr, [this] { ed.showKeyCard(-1, -1); }, "The key of the song: transpose into another key or mode, or just set it");
    }
    {   // the lit logo, centred on the window (and so on the piano)
        static const juce::Image logo = juce::ImageCache::getFromMemory(BinaryData::topbar_logo_png, BinaryData::topbar_logo_pngSize);
        {
            juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(0, 0, (int) W, 72);
            juce::ColourGradient glowG(juce::Colour(0xffF4D69A).withAlpha(0.20f), 640, 3, juce::Colour(0xffF4D69A).withAlpha(0.0f), 640 + 147, 3, true);
            g.setGradientFill(glowG); g.fillEllipse(430, -30, 420, 110);
        }
        if (logo.isValid()) {
            const float lh = 38.0f, lw = lh * logo.getWidth() / (float) logo.getHeight();
            const auto lr = juce::Rectangle<float>(640 - lw * 0.5f, 17, lw, lh);
            for (int i = 1; i <= 3; ++i) { g.setOpacity(0.10f); g.drawImage(logo, lr.expanded(1.5f * i), juce::RectanglePlacement::centred); }   // its glow
            g.setOpacity(1.0f); g.drawImage(logo, lr, juce::RectanglePlacement::centred);
        }
        g.setColour(soft.withAlpha(0.5f)); g.setFont(logoFont(7.0f, false, 0.35f));
        tDrawText(g, "SCORE DESIGN LAB", juce::Rectangle<float>(W - 300, 4, 282, 9), juce::Justification::centredRight);
    }
    {   // 1.72.4: a solo left on silences everything else: say so on every page, under the logo; a click turns it off
        juce::StringArray who; std::vector<int> parts;
        for (int o = 0; o < outputCount(d); ++o) {
            const auto& out = outputAt(d, o);
            if (!out.solo || out.retired) continue;
            const bool orch = o < kParts || (out.version > 0 && out.part >= 0 && out.part < kParts);
            if (orch) { if (std::find(parts.begin(), parts.end(), out.part) == parts.end()) { parts.push_back(out.part); who.add(part(out.part).name); } }
            else who.addIfNotAlreadyThere(out.track.empty() ? juce::String("track ") + juce::String(o + 1) : s8(out.track));
        }
        if (!who.isEmpty()) {
            const juce::String t = U8("SOLO \xc2\xb7 ") + (who.size() <= 2 ? who.joinIntoString(", ") : who[0] + ", " + who[1] + " +" + juce::String(who.size() - 2)) + U8("  \xc3\x97");
            const auto f = ui(11.0f, Weight::Semibold);
            const float w = std::min(260.0f, textWidth(f, t) + 20);
            const auto r = juce::Rectangle<float>(640 - w / 2, 55, w, 16);
            g.setColour(juce::Colour(0xffE0533F).withAlpha(hov(r) ? 1.0f : 0.88f)); g.fillRoundedRectangle(r, 8);
            g.setColour(juce::Colours::white); g.setFont(f); tDrawFittedText(g, t, r.reduced(8, 0).toNearestInt(), juce::Justification::centred, 1, 0.8f);
            hit(r, [this] { ed.proc.edit("Solo off", [] (Doc& dd) { for (int o = 0; o < outputCount(dd); ++o) outputAt(dd, o).solo = false; }); ed.toast("Solo off: everything plays again.", 3); },
                "Only the soloed play: everything else is silent. Click to turn every solo off (Cmd+Z brings it back)");
        }
    }
    {   // right: undo, redo | the seven pages
        static const icons::Icon* ic[7] = {&icons::pageStage, &icons::pagePodium, &icons::pageIdeas, &icons::pageSections, &icons::pageLights, &icons::pageConsole, &icons::pageBackstage};
        auto drawIcon = [&] (const icons::Icon& i, juce::Rectangle<float> into, juce::Colour c) {
            if (*i.line) strokeIcon(g, i.line, into, c, 1.6f);
            if (*i.fill) { g.setColour(c); g.fillPath(svgPath(i.fill, into)); }
        };
        int sel = -1; for (int i = 0; i < 7; ++i) if (ed.current == placeTab[i]) sel = i;
        const float selW = sel >= 0 ? 10 + 18 + 8 + textWidth(ui(13.0f, Weight::Semibold), placeName[sel]) + 14 : bH;
        const bool noSections = sel != 3;   // 1.82: no Sections page (its work is on the Podium's timeline and panel); it shows only when a card opens on it
        const bool noLights = sel != 4;     // 1.83: no Lights page either: its curves are under the Podium's score (the bottom bar's Curves)
        const int shownN = 6 - (noSections ? 1 : 0) - (noLights ? 1 : 0);
        float x = 1264 - (shownN * bH + selW + shownN * 6);
        const float tabsX = x;
        for (int i = 0; i < 7; ++i) {
            if ((i == 3 && noSections) || (i == 4 && noLights)) continue;
            const bool on = i == sel;
            auto r = juce::Rectangle<float>(x, bY, on ? selW : bH, bH);
            const int t = placeTab[i];
            if (on) {
                g.setColour(hov(r) && ed.cardMode ? juce::Colour(0xffF6EDE2) : cream); g.fillRoundedRectangle(r, 17);
                drawIcon(*ic[i], juce::Rectangle<float>(r.getX() + 10, 27, 18, 18), ink);
                g.setColour(ink); g.setFont(ui(13.0f, Weight::Semibold));
                tDrawText(g, placeName[i], juce::Rectangle<float>(r.getX() + 36, 28, r.getWidth() - 36, 16), juce::Justification::centredLeft);
            } else {
                g.setColour(juce::Colours::white.withAlpha(hov(r) ? 0.07f : 0.03f)); g.fillRoundedRectangle(r, 17);
                g.setColour(hov(r) ? juce::Colour(0xffFAD9BB).withAlpha(0.35f) : iconLine); g.drawRoundedRectangle(r.reduced(0.5f), 17, 1.0f);
                drawIcon(*ic[i], juce::Rectangle<float>(r.getX() + 8, 27, 18, 18), hov(r) ? juce::Colour(0xffF3EADF) : juce::Colour(0xffD9CDBF));
            }
            if (!on || ed.cardMode) hit(r, [this, t] { ed.showTab(t); }, juce::String(placeName[i]) + " (" + juce::String(i + 1) + ")");   // the name shows when you point at it
            x += r.getWidth() + 6;
        }
        vsep(tabsX - 13, 26, 20, juce::Colour(0xffFAD9BB).withAlpha(0.18f));
        auto rd = juce::Rectangle<float>(tabsX - 25 - bH, bY, bH, bH), u = rd.translated(-(bH + 6), 0);
        for (auto q : {u, rd}) {
            g.setColour(juce::Colours::white.withAlpha(hov(q) ? 0.07f : 0.03f)); g.fillRoundedRectangle(q, 17);
            g.setColour(hov(q) ? juce::Colour(0xffFAD9BB).withAlpha(0.35f) : iconLine); g.drawRoundedRectangle(q.reduced(0.5f), 17, 1.0f);
        }
        strokeIcon(g, "M9 14L4 9l5-5 M4 9h10a6 6 0 010 12h-3", u.withSizeKeepingCentre(15, 15), juce::Colour(0xffD9CDBF).withAlpha(proc.canUndo() ? 1.0f : 0.35f), 1.6f);
        strokeIcon(g, "M15 14l5-5-5-5 M20 9H10a6 6 0 000 12h3", rd.withSizeKeepingCentre(15, 15), juce::Colour(0xffD9CDBF).withAlpha(proc.canRedo() ? 1.0f : 0.35f), 1.6f);
        hit(u, [this] { if (ed.proc.canUndo()) ed.doUndo(); else ed.toast("Nothing to undo yet.", 3); }, proc.canUndo() ? "Undo " + proc.undoName() + "  (Cmd+Z)" : juce::String("Nothing to undo"));
        hit(rd, [this] { if (ed.proc.canRedo()) ed.doRedo(); else ed.toast("Nothing to redo.", 3); }, "Redo  (Shift+Cmd+Z)");
    }
    // ---- 1.70: the bottom bar, as the approved mockup: a solid band from 674. The sections (a line, a dot, the name,
    // its idea), then play, REC, Loop, Follow tempo and what your keys play; the knobs; Live, Drag MIDI
    knobs.clear();
    {
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff120B07), 0, 674, juce::Colour(0xff0B0705), 0, H, false)); g.fillRect(0.0f, 674.0f, W, H - 674);
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.08f)); g.fillRect(0.0f, 674.0f, W, 1.0f);
    }
    const int nSec = (int) d.plan.sections.size();
    const int curBar = d.song.barAt(std::max(0.0, proc.playheadBeat()));
    const int curSec = sectionAt(d.plan, curBar);
    {   // the strip: each section as wide as its bars (a short one keeps room for its name)
        const float x0 = 16, x1 = 1264, lineY = 683;
        if (nSec == 0) {
            g.setColour(juce::Colour(0xffF3EADF).withAlpha(0.22f)); g.fillRect(x0, lineY, x1 - x0, 1.0f);
            g.setColour(grey); g.setFont(ui(12.0f)); tDrawText(g, U8("No sections yet: + adds one"), juce::Rectangle<float>(x0, 690, 400, 15), juce::Justification::centredLeft);
        }
        std::vector<float> xs((size_t) nSec + 1, x0);
        if (nSec > 0) {
            const int b0 = d.plan.sections.front().startBar, b1 = std::max(b0 + 1, d.plan.sections.back().endBar);
            const float minW = 70, tot = x1 - x0 + 6;
            std::vector<float> w((size_t) nSec); float fixed = 0, flex = 0;
            for (int i = 0; i < nSec; ++i) { const auto& sc = d.plan.sections[(size_t) i]; w[(size_t) i] = tot * (sc.endBar - sc.startBar) / (float) (b1 - b0); }
            for (int pass = 0; pass < 3; ++pass) {   // the short ones get their minimum, the others share the rest
                fixed = 0; flex = 0;
                for (auto v : w) { if (v <= minW) fixed += minW; else flex += v; }
                const float k = flex > 0 ? (tot - fixed) / flex : 1.0f;
                for (auto& v : w) v = v <= minW ? minW : v * k;
            }
            for (int i = 0; i < nSec; ++i) xs[(size_t) i + 1] = xs[(size_t) i] + w[(size_t) i];
        }
        for (int i = 0; i < nSec; ++i) {
            const auto& sec = d.plan.sections[(size_t) i];
            auto r = juce::Rectangle<float>(xs[(size_t) i], lineY, xs[(size_t) i + 1] - xs[(size_t) i] - 6, 38);
            const bool on = i == curSec, picked = ed.selectedSection == i;
            g.setColour(juce::Colour(0xffF3EADF).withAlpha(picked && !on ? 0.6f : 0.22f)); g.fillRect(r.getX(), lineY, r.getWidth(), 1.0f);
            if (ed.hereOnly && picked) { g.setColour(audio); g.fillRect(r.getX(), lineY - 1, r.getWidth(), 2.0f); }   // 1.19: the section the knobs act on
            auto nameR = juce::Rectangle<float>(r.getX(), 690, r.getWidth(), 15), ideaR = juce::Rectangle<float>(r.getX(), 707, r.getWidth(), 13);
            g.setColour(sectionColour(i)); g.fillEllipse(r.getX(), 694, 7, 7);
            g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(12.0f, Weight::Semibold));
            tDrawText(g, s8(sec.name) + (sec.ownSettings() ? U8(" \xe2\x80\xa2") : ""), nameR.withTrimmedLeft(13), juce::Justification::centredLeft, true);
            const bool ih = hov(ideaR);
            g.setColour(ih ? juce::Colour(0xffF3EADF) : grey); g.setFont(ui(10.5f));
            tDrawText(g, ih ? juce::String(U8("Open in Sections \xe2\x86\x92")) : (sec.silent ? juce::String("Silence") : s8(ideaAt(d.plan, sec.idea).name)), ideaR, juce::Justification::centredLeft, true);
            hits.push_back({nameR.withTop(678), [this, i, nameR] (const juce::MouseEvent& ev) {
                const auto& dd = ed.proc.doc();
                if (i >= (int) dd.plan.sections.size()) return;
                if (ev.mods.isPopupMenu()) { if (ed.stripSectionMenu) ed.stripSectionMenu(i, nameR); return; }
                ed.selectedSection = i; ed.clearSelection();
                const double beat = dd.song.barStart(dd.plan.sections[(size_t) i].startBar);
                if (ed.proc.previewing()) ed.playFrom(beat); else ed.proc.cursorBeat = beat;
            }, s8(sec.name) + U8(": bars ") + juce::String(sec.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sec.endBar) + U8(". Click: go there (the knobs show this section). Right-click: its menu"), true});
            hits.push_back({ideaR, [this, i, ideaR] (const juce::MouseEvent& ev) {
                if (ev.mods.isPopupMenu()) { if (ed.stripSectionMenu) ed.stripSectionMenu(i, ideaR); return; }
                ed.selectedSection = i; ed.closePlayerCard(); ed.showTab(2);
            }, U8("This section on the Podium: who plays it, its idea and lead (Orchestrate)"), true});
        }
        if (nSec > 0) {   // where you are: the line fills up to it, and a short mark
            const int si = std::max(0, curSec);
            const auto& sec = d.plan.sections[(size_t) si];
            const double a0 = d.song.barStart(sec.startBar), a1 = d.song.barStart(sec.endBar);
            const float f = (float) juce::jlimit(0.0, 1.0, (proc.playheadBeat() - a0) / std::max(1e-6, a1 - a0));
            const float sx = xs[(size_t) si], sw2 = xs[(size_t) si + 1] - sx - 6, cx = sx + f * sw2;
            g.setColour(juce::Colour(0xffF3EADF)); g.fillRect(sx, lineY - 1, cx - sx, 2.0f);
            g.fillRoundedRectangle(cx - 1.0f, 678, 2.0f, 10.0f, 1.0f);
        }
    }
    {
        // play
        auto pl = juce::Rectangle<float>(16, 734, 40, 40);
        const bool playingNow = proc.previewing();
        g.setColour(hov(pl) ? juce::Colour(0xffF6EDE2) : cream); g.fillRoundedRectangle(pl, 9);
        juce::Path tri;
        if (playingNow || proc.hostPlaying()) { tri.addRectangle(pl.getCentreX() - 5, pl.getCentreY() - 6, 3.5f, 12); tri.addRectangle(pl.getCentreX() + 1.5f, pl.getCentreY() - 6, 3.5f, 12); }
        else tri.addTriangle(pl.getCentreX() - 4, pl.getCentreY() - 6, pl.getCentreX() - 4, pl.getCentreY() + 6, pl.getCentreX() + 6, pl.getCentreY());
        g.setColour(ink); g.fillPath(tri);
        hit(pl, [this] { ed.togglePlay(); }, proc.hostPlaying() ? "The DAW is playing" : "Play from the cursor while the DAW is stopped (Space).");
        // REC (and its menu), Loop, Follow tempo
        auto rc = juce::Rectangle<float>(64, 732, 59.7f, 26), rm = juce::Rectangle<float>(123.7f, 732, 24, 26), all = juce::Rectangle<float>(64, 732, 83.7f, 26);
        const bool armed = proc.captureArmed.load(), now = proc.capturing() || proc.hostRecording();
        const auto red = juce::Colour(0xffFF5C5C);
        pill(all, hov(all), 7);
        if (armed || now) { g.setColour(red.withAlpha(now ? 0.28f : 0.14f)); g.fillRoundedRectangle(rc.reduced(1), 6); }
        vsep(123.7f, 738, 14, pillLine);
        g.setColour(red); g.fillEllipse(75, 741, 8, 8);
        const int cnt = proc.countInLeftBeats.load();
        g.setColour(cream); g.setFont(ui(12.0f)); tDrawText(g, cnt > 0 ? juce::String(cnt) + U8("\xe2\x80\xa6") : juce::String("REC"), juce::Rectangle<float>(90, 737.5f, 34, 15), juce::Justification::centredLeft);
        tDrawText(g, U8("\xe2\x96\xbe"), juce::Rectangle<float>(124.7f, 737.5f, 22, 15), juce::Justification::centred);
        hit(rm, [this, rm] { ed.recMenu(rm); }, "Your mod wheel in the next take, count-in, takes landing late");
        hit(rc, [this] { ed.toggleRec(); }, armed ? juce::String("Recording into your sketch. Click to stop") : juce::String(U8("Record into your sketch: Batuta plays from the cursor and records what you play, with your mod wheel as its dynamics.")));
        auto onPill = [&] (juce::Rectangle<float> r, bool on) {
            if (on) { g.setColour(gold.withAlpha(hov(r) ? 0.2f : 0.12f)); g.fillRoundedRectangle(r, 7); g.setColour(gold.withAlpha(0.55f)); g.drawRoundedRectangle(r.reduced(0.5f), 7, 1.0f); }
            else pill(r, hov(r), 7);
        };
        auto lo = juce::Rectangle<float>(152.7f, 732, 52.5f, 26);
        onPill(lo, proc.loopOn); g.setColour(cream); g.setFont(ui(12.0f)); tDrawText(g, "Loop", lo, juce::Justification::centred);
        hit(lo, [this, lo] { loopMenu(lo); }, juce::String("Loop Batuta's own playback: the bars you picked, a section, or one bar"));
        const bool followTempo = d.plan.liveTiming == 0;
        auto ft = juce::Rectangle<float>(210.3f, 732, followTempo ? 99.7f : 52.0f, 26);
        onPill(ft, followTempo); g.setColour(cream); tDrawText(g, followTempo ? "Follow tempo" : "Free", ft, juce::Justification::centred);
        hit(ft, [this] {
            const int t = ed.proc.doc().plan.liveTiming == 0 ? 1 : 0;
            ed.proc.edit("Live timing", [t] (Doc& dd) { dd.plan.liveTiming = t; });
            ed.toast(t == 0 ? U8("Follow tempo: a new chord in a figure comes in on the figure's next note. Your tune is always free.") : U8("Free: a new chord changes the moment you play it, figures too."), 6);
        }, followTempo ? "Follow tempo: rhythm figures change chord on their next note. Click for Free" : "Free: every chord changes the moment you play it. Click for Follow tempo");
        if (ed.current == 0) {   // 1.83: the score's curves and tempo, shown only when you want them (on the Podium, in Orchestration)
            auto cv = juce::Rectangle<float>(ft.getRight() + 6, 732, 62, 26), tp = juce::Rectangle<float>(cv.getRight() + 6, 732, 60, 26);
            onPill(cv, ed.showCurves); g.setColour(cream); tDrawText(g, "Curves", cv, juce::Justification::centred);
            onPill(tp, ed.showTempo); g.setColour(cream); tDrawText(g, "Tempo", tp, juce::Justification::centred);
            auto show = [this] (bool curves) {
                if (curves) ed.showCurves = !ed.showCurves; else ed.showTempo = !ed.showTempo;
                if ((curves ? ed.showCurves : ed.showTempo) && ed.current != 0) ed.showTab(0);
                if (auto* v = ed.auditView(0)) { if (curves ? ed.showCurves : ed.showTempo) v->auditSet("orchview", 1); v->repaint(); }
                repaint();
            };
            hit(cv, [show] { show(true); }, ed.showCurves ? juce::String("Hide the curves") : juce::String(U8("The curves, under the score: one for each group (Melody, Rhythm, Flourish, Percussion). Click a curve's name to make it big and draw: every instrument in that group follows it")));
            hit(tp, [show] { show(false); }, ed.showTempo ? juce::String("Hide the tempo") : juce::String(U8("The tempo, under the score: a section's tempo, a ritardando or an accelerando")));
            // 1.84: the voice palette: in Sketch and Voices, your voices with who plays each one here. Notes picked: a click sends
            // them to that voice; nothing picked: a click picks that voice's notes. + makes a new voice
            const int K = d.plan.orchVoices;
            if (ed.podiumMode != 1 && (K > 0 || ed.podiumMode == 2)) {
                static const uint32_t vc[8] = {0xffE85C46, 0xff50BE78, 0xff5A96EB, 0xffBE78DC, 0xffE6AA3C, 0xff5ACDCD, 0xffE678A0, 0xffA0B45A};
                float x = tp.getRight() + 16; const float xEnd = 928;
                g.setColour(gold); g.setFont(ui(11.0f, Weight::Semibold)); tDrawText(g, "Voices", juce::Rectangle<float>(x, 732, 46, 26), juce::Justification::centredLeft); x += 48;
                const auto* sec = curSec >= 0 && curSec < nSec ? &d.plan.sections[(size_t) curSec] : nullptr;
                const auto f = ui(11.0f, Weight::Medium);
                for (int k = 0; k <= K && k < 8; ++k) {
                    const bool plus = k == K;
                    juce::String t = plus ? juce::String("+") : juce::String(k + 1);
                    if (!plus) {
                        juce::String who;
                        if (sec && k < (int) sec->orch.size() && !sec->orch[(size_t) k].players.empty()) { const auto& ps = sec->orch[(size_t) k].players; who = part(ps[0]).name; }
                        t << " " << (who.isNotEmpty() ? who : juce::String("Voice"));
                    }
                    float w = plus ? 26.0f : textWidth(f, t) + 30;
                    if (x + w > xEnd) { if (!plus) { w = std::max(30.0f, xEnd - x - 30); } else break; }
                    if (x + w > xEnd) break;
                    auto r = juce::Rectangle<float>(x, 732, w, 26);
                    pill(r, hov(r), 7);
                    g.setColour(cream); g.setFont(f);
                    if (plus) tDrawText(g, "+", r, juce::Justification::centred);
                    else { g.setColour(juce::Colour(vc[k % 8])); g.fillEllipse(r.getX() + 9, r.getCentreY() - 4, 8, 8); g.setColour(cream); tDrawFittedText(g, t, r.withTrimmedLeft(21).withTrimmedRight(6).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f); }
                    const bool picked = ed.sketchPicked > 0;
                    hit(r, [this, k, plus, picked] {
                        if (auto* v = ed.auditView(0)) { if (plus || picked) v->auditSet("tovoice", k); else v->auditSet("pickvoice", k); v->repaint(); }
                        repaint();
                    }, plus ? juce::String("The notes you picked become a new voice") : picked ? "The notes you picked go to Voice " + juce::String(k + 1) + U8(" (key ") + juce::String(k + 1) + ")" : "Pick Voice " + juce::String(k + 1) + U8("'s notes (then move them, or send them to another voice)"));
                    x += w + 5;
                }
            }
        }
        // what your keys play right now (1.9.7), one line under the buttons
        juce::String st = (curSec >= 0 && curSec < nSec ? s8(d.plan.sections[(size_t) curSec].name) + U8(" \xc2\xb7 ") : juce::String()) + "bar " + juce::String(curBar + 1);
        if (ed.hasSelection()) st = ed.selectionText();
        juce::String keys, how;
        const int ch = proc.liveChoice.load();
        const bool moving = proc.hostPlaying() || proc.previewing();
        if (!proc.liveOn.load()) keys = "Keys: Live is off";
        else if (d.plan.sections.empty() || ch == -1) { keys = U8("Keys \xe2\x96\xb8 ") + s8(ideaLabel(d.plan, d.plan.live)); how = "trying it"; }
        else {
            int si = curSec;
            if (!(moving && d.plan.liveFollowsSong) && ch >= 0 && ch < nSec) si = ch;
            if (si >= 0 && si < nSec) { keys = U8("Keys \xe2\x96\xb8 ") + s8(ideaLabel(d.plan, d.plan.sections[(size_t) si])); how = si != curSec ? s8(d.plan.sections[(size_t) si].name) + " (chosen)" : juce::String(moving && d.plan.liveFollowsSong ? "follows playhead" : "at the cursor"); }
            else keys = U8("Keys \xe2\x96\xb8 nothing here");
        }
        const int tg = d.plan.liveTarget;
        const juce::String split = noteNameLogic(d.plan.splitLive);
        const juce::String mode = tg == 2 ? "split at " + split : tg == 3 ? juce::String("only the ") + part(d.plan.liveInstrument).name : tg == 1 ? juce::String("one line") : tg == 4 ? juce::String("follows your hands") : juce::String("everything");
        if (d.plan.liveLatch) how << (how.isEmpty() ? "" : U8(" \xc2\xb7 ")) << "latch";
        const float stW = 300 - 64;
        juce::String keysShown = keys;
        if (textWidth(ui(10.5f, Weight::Medium), keysShown) > stW * 0.6f && keysShown.contains(" + ")) keysShown = keysShown.upToFirstOccurrenceOf(" + ", false, false) + U8(" + \xe2\x80\xa6");
        juce::StringArray parts; parts.add(st); parts.add(mode);
        juce::String rest = U8(" \xc2\xb7 ") + parts.joinIntoString(U8(" \xc2\xb7 "));
        const float kw = textWidth(ui(10.5f, Weight::Medium), keysShown);
        while (parts.size() > 1 && kw + textWidth(ui(10.5f), rest) > stW) { parts.remove(parts.size() - 1); rest = U8(" \xc2\xb7 ") + parts.joinIntoString(U8(" \xc2\xb7 ")); }
        g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(10.5f, Weight::Medium)); tDrawText(g, keysShown, juce::Rectangle<float>(64, 763, stW, 13), juce::Justification::centredLeft, true);
        g.setColour(soft); g.setFont(ui(10.5f)); tDrawText(g, rest, juce::Rectangle<float>(64 + kw, 763, std::max(0.0f, stW - kw), 13), juce::Justification::centredLeft, true);
        hits.push_back({juce::Rectangle<float>(64, 760, stW, 18), [] (const juce::MouseEvent&) {}, U8("What your keyboard plays now. ") + keys + U8(" \xc2\xb7 ") + st + U8(" \xc2\xb7 ") + mode + (how.isNotEmpty() ? U8(" \xc2\xb7 ") + how : juce::String()), false});
    }
    // ---- the knobs of this place
    {
        struct K { juce::String name; float v; std::function<void(float, bool)> set; juce::String tip; int steps = 0; };
        std::vector<K> ks; juce::String knobScope;
        const int si = juce::jlimit(-1, nSec - 1, ed.selectedSection >= 0 && ed.selectedSection < nSec ? ed.selectedSection : curSec);
        auto ideaKnob = [&] (int which, const char* nm, const char* tip) {
            const int place0 = ed.cardMode || ed.current == 2 ? 3 : ed.current;   // 1.70: the Sections page has the Stage's knobs (as the mockup)
            // 1.9.2: in Ideas, the knobs move the idea you're looking at; elsewhere, the one playing in the section
            const int idea = place0 == 1 && ed.ideaShown >= 0 && ed.ideaShown < ideaCount(d.plan) ? ed.ideaShown : si >= 0 ? d.plan.sections[(size_t) si].idea : -1;
            if (idea < 0) return;
            const int hs = place0 == 3 ? ed.scopeSection() : -1;   // 1.19: this section only
            if (hs >= 0) {
                const int sIdea = d.plan.sections[(size_t) hs].idea;
                if (sIdea < 0) return;
                const auto& sc = d.plan.sections[(size_t) hs];
                const Idea it = sectionTweaked(d.plan, hs, sIdea);
                const float v = which == 0 ? it.energy : which == 1 ? it.density : which == 2 ? it.reg : it.swing;
                const bool own = (which == 0 ? sc.energySec : which == 1 ? sc.densitySec : which == 2 ? sc.regSec : sc.swingSec) >= 0;
                ks.push_back({juce::String(nm) + (own ? U8(" \xe2\x80\xa2") : ""), v, [this, hs, which] (float nv, bool undo) {
                    ed.proc.edit(undo ? juce::String("Adjust this section") : juce::String(), [=] (Doc& dd) {
                        if (hs >= (int) dd.plan.sections.size()) return;
                        auto& s2 = dd.plan.sections[(size_t) hs];
                        (which == 0 ? s2.energySec : which == 1 ? s2.densitySec : which == 2 ? s2.regSec : s2.swingSec) = nv;
                    }, undo);
                }, juce::String(tip) + " in " + s8(sc.name) + U8(" only (the rest of the song keeps its own). Drag up or down")});
                return;
            }
            const Idea it = tweaked(d.plan, idea);
            const float v = which == 0 ? it.energy : which == 1 ? it.density : which == 2 ? it.reg : it.swing;
            ks.push_back({nm, v, [this, idea, which] (float nv, bool undo) {
                ed.proc.edit(undo ? juce::String("Adjust idea") : juce::String(), [=] (Doc& dd) { knobSetIdea(dd, idea, which, nv); }, undo);
            }, juce::String(tip) + " of " + s8(ideaAt(d.plan, idea).name) + (si >= 0 ? " (in " + s8(d.plan.sections[(size_t) si].name) + ")" : juce::String()) + U8(". Drag up or down")});
        };
        const int place = ed.cardMode || ed.current == 2 ? 3 : ed.current;   // 1.70: the Sections page has the Stage's knobs (as the mockup)
        if (place == 3 || place == 1) {
            ideaKnob(0, "Energy", "How hard and busy it plays");
            ideaKnob(1, "Density", "How many notes");
            ideaKnob(2, "Register", "How high or low it sits");
            ideaKnob(3, "Swing", "How much the 8ths swing");
        }
        if (place == 3 && si >= 0) {
            const int b = d.plan.sections[(size_t) si].build;
            ks.push_back({U8("Build \xc2\xb7 ") + (b == 0 ? "off" : b == 1 ? "gentle" : "strong"), b / 2.0f, [this, si] (float nv, bool undo) {
                const int nb = juce::jlimit(0, 2, (int) std::round(nv * 2));
                ed.proc.edit(undo ? juce::String("Build") : juce::String(), [si, nb] (Doc& dd) { if (si < (int) dd.plan.sections.size()) dd.plan.sections[(size_t) si].build = nb; }, undo);
            }, "Build: the section grows from its start to its end (off, gentle, strong)", 3});
        }
        if (place == 3 && ed.scopeSection() >= 0) {   // 1.19: the colour of this section
            const int hs = ed.scopeSection(), cn = (int) Colour::Count, c = (int) colourAt(d.plan, hs, d.plan.colour);
            const bool own = d.plan.sections[(size_t) hs].colourSec >= 0;
            ks.push_back({juce::String(U8("Colour \xc2\xb7 ")) + colourName((Colour) c) + (own ? U8(" \xe2\x80\xa2") : ""), c / (float) (cn - 1), [this, cn, hs] (float nv, bool undo) {
                const int nc = juce::jlimit(0, cn - 1, (int) std::round(nv * (cn - 1)));
                ed.proc.edit(undo ? juce::String("Section colour") : juce::String(), [nc, hs] (Doc& dd) { if (hs < (int) dd.plan.sections.size()) dd.plan.sections[(size_t) hs].colourSec = nc; }, undo);
            }, "The orchestra colour in this section only: Balanced, Warm, Bright, Dark, Transparent, Epic, Chamber", cn});
        }
        else if (place == 3) {
            const int cn = (int) Colour::Count, c = (int) d.plan.colour;
            ks.push_back({juce::String(U8("Colour \xc2\xb7 ")) + colourName(d.plan.colour), c / (float) (cn - 1), [this, cn] (float nv, bool undo) {
                const int nc = juce::jlimit(0, cn - 1, (int) std::round(nv * (cn - 1)));
                ed.proc.edit(undo ? juce::String("Orchestra colour") : juce::String(), [nc] (Doc& dd) { dd.plan.colour = (Colour) nc; }, undo);
            }, "The orchestra colour: Balanced, Warm, Bright, Dark, Transparent, Epic, Chamber", cn});
            ks.push_back({"Humanize", d.plan.humanize, [this] (float nv, bool undo) {
                ed.proc.edit(undo ? juce::String("Humanize") : juce::String(), [nv] (Doc& dd) { dd.plan.humanize = nv; }, undo);
            }, "A few ms of spread and a little velocity life, like players"});
        }
        if (place == 4) {
            // 1.9.5: on what you picked only: the bars you selected (else the section you're in), on the curve (or track) Lights shows
            double f0 = 0, f1 = d.song.length(); juce::String where = "whole song";
            if (ed.hasSelection()) { f0 = d.song.barStart(ed.selFrom); f1 = d.song.barStart(ed.selTo); where = "bars " + juce::String(ed.selFrom + 1) + U8("\xe2\x80\x93") + juce::String(ed.selTo); }
            else if (curSec >= 0 && curSec < (int) d.plan.sections.size()) {   // the section where you stand (the cursor)
                const auto& sc = d.plan.sections[(size_t) curSec]; f0 = d.song.barStart(sc.startBar); f1 = d.song.barStart(sc.endBar); where = s8(sc.name);
            }
            const int trk = ed.lightsTarget >= 0 ? ed.lightsTarget : -1, curve = trk >= 0 ? -1 : juce::jlimit(0, 3, ed.lightsCurve);
            const ExprAdjust* cur = nullptr;
            for (auto& a : d.expr.adjusts) if (std::abs(a.from - f0) < 1e-6 && std::abs(a.to - f1) < 1e-6 && a.curve == curve && a.part == trk) cur = &a;
            if (cur == nullptr) cur = d.expr.adjustAt(f0, curve, trk);
            const float off = cur ? cur->offset : 0.0f, inten = cur ? cur->intensity : 1.0f, dep = cur && cur->depth >= 0 ? cur->depth : d.plan.shapes.depth;
            static const char* cnames[4] = {"rhythm curve", "melody curve", "flourish curve", "percussion curve"};
            const juce::String what = (trk >= 0 ? juce::String(part(trk).name) : juce::String(cnames[curve])) + ", " + where;
            auto setA = [this, f0, f1, curve, trk] (const char* name, bool undo, std::function<void(ExprAdjust&)> fn) {
                ed.proc.edit(undo ? juce::String(name) : juce::String(), [f0, f1, curve, trk, fn] (Doc& dd) { fn(dd.expr.adjustFor(f0, f1, curve, trk)); }, undo);
            };
            ks.push_back({"Up/down", juce::jlimit(0.0f, 1.0f, off + 0.5f), [setA] (float nv, bool undo) { setA("Curve up or down here", undo, [nv] (ExprAdjust& a) { a.offset = nv - 0.5f; }); }, "Up or down: only the " + what});
            ks.push_back({"Intensity", juce::jlimit(0.0f, 1.0f, inten / 2.0f), [setA] (float nv, bool undo) { setA("Curve intensity here", undo, [nv] (ExprAdjust& a) { a.intensity = nv * 2.0f; }); }, "How far it moves (flat, as drawn, twice as much): only the " + what});
            ks.push_back({"Depth", juce::jlimit(0.0f, 1.0f, dep), [setA] (float nv, bool undo) { setA("Shapes depth here", undo, [nv] (ExprAdjust& a) { a.depth = nv; }); }, "How deep the shapes go (swells, crescendos): only in " + where});
            knobScope = U8("These knobs: the ") + what;
        }
        // 1.70: as the mockup: on the Stage the switch (Whole song / Only a section), then the knobs 58 apart; the group centred
        const bool sw = place == 3 && !ks.empty() && nSec > 0;
        const float step = 58, swW = 107.3f, gap = 16.0f;
        const float groupW = (sw ? swW + gap : 0.0f) + (ks.empty() ? 0.0f : (ks.size() - 1) * step + 34.0f);
        const float gx0 = 640 - groupW * 0.5f, cx0 = gx0 + (sw ? swW + gap : 0.0f) + 17;
        for (size_t k = 0; k < ks.size(); ++k) {
            const float cx = cx0 + step * k, cy = 744;
            auto r = juce::Rectangle<float>(cx - 29, 726, 58, 64);
            const float v = juce::jlimit(0.0f, 1.0f, ks[k].v);
            // today's knob, finished: a thin ring, a gold arc for the value, a gold pointer, the value under the name
            const float a0 = juce::MathConstants<float>::pi * -0.75f, ang = juce::MathConstants<float>::pi * (-0.75f + 1.5f * v);
            g.setColour(juce::Colours::black.withAlpha(0.18f)); g.fillEllipse(cx - 12, cy - 12, 24, 24);
            g.setColour(juce::Colour(0xffF3EADF).withAlpha(hov(r) ? 0.8f : 0.55f)); g.drawEllipse(cx - 12, cy - 12, 24, 24, 1.4f);
            if (v > 0.01f) { juce::Path arc; arc.addCentredArc(cx, cy, 15.5f, 15.5f, 0, a0, ang, true); g.setColour(gold.withAlpha(0.9f)); g.strokePath(arc, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
            g.setColour(gold); g.drawLine(cx + std::sin(ang) * 5, cy - std::cos(ang) * 5, cx + std::sin(ang) * 12, cy - std::cos(ang) * 12, 2.2f);
            juce::String nm = ks[k].name, val;
            if (nm.contains(U8(" \xc2\xb7 "))) { val = nm.fromFirstOccurrenceOf(U8(" \xc2\xb7 "), false, false); nm = nm.upToFirstOccurrenceOf(U8(" \xc2\xb7 "), false, false); }
            else val = juce::String(juce::roundToInt(v * 100)) + "%";
            g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(9.0f)); tDrawText(g, nm, juce::Rectangle<float>(cx - 29, 764, 58, 11), juce::Justification::centred, true);
            g.setColour(gold); g.setFont(mono(9.5f)); tDrawText(g, val, juce::Rectangle<float>(cx - 29, 776, 58, 13), juce::Justification::centred, true);
            knobs.push_back({r, v, ks[k].set, ks[k].steps});
            hits.push_back({r, [] (const juce::MouseEvent&) {}, ks[k].tip + (knobScope.isNotEmpty() ? U8(" \xc2\xb7 ") + knobScope : juce::String()), false});
        }
        if (sw) {   // 1.19: the knobs act on the whole song, or on this section only
            const int ss = juce::jlimit(0, nSec - 1, ed.selectedSection >= 0 ? ed.selectedSection : std::max(0, curSec));
            const auto& sc = d.plan.sections[(size_t) ss];
            const juce::String sn = s8(sc.name);
            auto box = juce::Rectangle<float>(gx0, 733, swW, 50);
            g.setColour(juce::Colours::black.withAlpha(0.4f)); g.fillRoundedRectangle(box, 9);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.10f)); g.drawRoundedRectangle(box.reduced(0.5f), 9, 1.0f);
            auto a = juce::Rectangle<float>(gx0 + 4, 737, swW - 8, 20), b = a.translated(0, 22);
            for (int i = 0; i < 2; ++i) {
                const auto r = i == 0 ? a : b; const bool on = i == 0 ? !ed.hereOnly : ed.hereOnly;
                if (on) { g.setColour(cream); g.fillRoundedRectangle(r, 6); } else if (hov(r)) { g.setColour(juce::Colours::white.withAlpha(0.06f)); g.fillRoundedRectangle(r, 6); }
                g.setColour(on ? ink : soft); g.setFont(ui(12.0f, on ? Weight::Semibold : Weight::Regular));
                tDrawFittedText(g, i == 0 ? juce::String("Whole song") : U8("Only ") + sn, r.reduced(4, 0).toNearestInt(), juce::Justification::centred, 1, 0.75f);
            }
            hit(a, [this] { ed.hereOnly = false; }, "The knobs change the whole song");
            hit(b, [this, ss] { ed.hereOnly = true; ed.selectedSection = ss; }, U8("The knobs (and Orchestra\xe2\x80\x99s colour and ensemble) change only ") + sn + U8(". Pick another section in the strip above or in Sections"));
            if (sc.ownSettings()) {   // a small round button before the switch: back to the song's settings
                auto rs = juce::Rectangle<float>(gx0 - 8 - 26, 745, 26, 26);
                g.setColour(juce::Colours::white.withAlpha(hov(rs) ? 0.07f : 0.03f)); g.fillEllipse(rs);
                g.setColour(pillLine); g.drawEllipse(rs.reduced(0.5f), 1.0f);
                g.setColour(cream); g.setFont(ui(13.0f)); tDrawText(g, U8("\xe2\x86\xba"), rs, juce::Justification::centred);
                hit(rs, [this, ss] { ed.proc.edit("Section: like the song", [ss] (Doc& dd) { if (ss < (int) dd.plan.sections.size()) { auto& s2 = dd.plan.sections[(size_t) ss]; s2.colourSec = -1; s2.ensembleSec = -2; s2.energySec = s2.densitySec = s2.regSec = s2.swingSec = -1; } }); },
                    sn + U8(" has its own settings (\xe2\x80\xa2). Click to make it follow the song again"));
            }
        }
    }
    // ---- right: the strip's tools (Live, add, split, check), Live full screen, Drag MIDI
    {
        auto T = juce::Rectangle<float>(936.6f, 737, 148.3f, 30);
        pill(T, false, 7);
        struct Tool { juce::Rectangle<float> r; juce::String t; };
        const Tool tl[4] = {{{937.6f, 737, 54.6f, 30}, U8("Live \xe2\x96\xbe")}, {{993.2f, 737, 28, 30}, "+"}, {{1022.2f, 737, 30.1f, 30}, U8("\xe2\x9c\x82")}, {{1053.2f, 737, 30.6f, 30}, U8("\xe2\x9c\x93")}};
        const bool liveOn = proc.liveChoice.load() == -1;
        for (int i = 0; i < 4; ++i) {
            if (hov(tl[i].r) || (i == 0 && liveOn)) { juce::Graphics::ScopedSaveState ss(g); juce::Path cl; cl.addRoundedRectangle(T.reduced(1), 6); g.reduceClipRegion(cl); g.setColour(i == 0 && liveOn ? gold.withAlpha(0.14f) : juce::Colours::white.withAlpha(0.06f)); g.fillRect(tl[i].r); }
            g.setColour(cream); g.setFont(ui(12.0f)); tDrawText(g, tl[i].t, tl[i].r, juce::Justification::centred);
        }
        vsep(992.2f, 743, 18, pillLine); vsep(1021.2f, 743, 18, pillLine); vsep(1052.2f, 743, 18, pillLine);
        hit(tl[0].r, [this, r = tl[0].r] { if (ed.stripLive) ed.stripLive(r); }, "Live: what plays when you play your keyboard with your DAW stopped");
        hit(tl[1].r, [this, r = tl[1].r] { if (ed.stripAdd) ed.stripAdd(r); }, "Add a section: an idea from the list, or one from your sketch");
        hit(tl[2].r, [this] { if (ed.stripSplit) ed.stripSplit(); }, "Split the section at the cursor");
        hit(tl[3].r, [this, r = tl[3].r] { if (ed.stripCheck) ed.stripCheck(r); }, "Check the arrangement: clashes, ranges, what's missing");
        auto lf = juce::Rectangle<float>(1090.9f, 737, 59, 30);
        pill(lf, hov(lf), 7); g.setColour(cream); g.setFont(ui(12.0f)); tDrawText(g, U8("Live \xe2\x9b\xb6"), lf, juce::Justification::centred);
        hit(lf, [this] { ed.setLiveFull(true); }, "Live, full screen: only the hall, for playing (Esc goes back)");
        auto dm = juce::Rectangle<float>(1155.8f, 737, 108.2f, 30);
        dragRect = {1155.8f, 737, 82.2f, 30};
        auto pick = juce::Rectangle<float>(1238, 737, 26, 30);
        g.setColour(hov(dm) ? gold.brighter(0.08f) : gold); g.fillRoundedRectangle(dm, 7);
        g.setColour(ink.withAlpha(0.3f)); g.fillRect(1238.0f, 743.0f, 1.0f, 18.0f);
        const bool all = ed.dragPickAll();
        g.setColour(ink); g.setFont(ui(12.0f, Weight::Semibold));
        tDrawText(g, all ? juce::String("Drag MIDI") : "Drag " + juce::String(ed.dragPickCount()), dragRect, juce::Justification::centred);
        tDrawText(g, U8("\xe2\x96\xbe"), juce::Rectangle<float>(1239, 744.5f, 24, 15), juce::Justification::centred);
        hit(dragRect, [] {}, "Drag into your DAW: one track per output you ticked (the arrow), key switches and dynamics included. Click to save the file in Music > Batuta.");
        hit(pick, [this, pick] { ed.dragPickMenu(pick); }, "Choose which tracks DRAG MIDI gives you: one, several or all");
    }
}

// ================================================================ the editor
void BatutaEditor::meterMenu(juce::Rectangle<float> where, int bar) {
    const auto& s = proc.doc().song;
    const int cursorBar = std::max(0, s.barAt(std::max(0.0, proc.cursorBeat)));
    static const int sigs[][2] = {{2, 4}, {3, 4}, {4, 4}, {5, 4}, {6, 4}, {7, 4}, {3, 8}, {5, 8}, {6, 8}, {7, 8}, {9, 8}, {12, 8}};
    juce::PopupMenu m;
    auto add = [&] (juce::PopupMenu& into, int at) {
        const int cn = s.numAt(std::max(0, at)), cd = s.denAt(std::max(0, at));
        for (int i = 0; i < 12; ++i) into.addItem(1000 * (at + 1) + i + 1, juce::String(sigs[i][0]) + "/" + juce::String(sigs[i][1]), true, cn == sigs[i][0] && cd == sigs[i][1]);
        into.addItem(1000 * (at + 1) + 99, U8("Other\xe2\x80\xa6"));
    };
    if (bar < 0) {
        m.addSectionHeader("Time signature (like your DAW: until the next change)");
        juce::PopupMenu whole; add(whole, 0); m.addSubMenu("The whole song, from bar 1", whole);
        if (cursorBar > 0) { juce::PopupMenu here; add(here, cursorBar); m.addSubMenu("From bar " + juce::String(cursorBar + 1) + " (the cursor) on", here); }
        if (!s.meter.empty()) {
            m.addSeparator(); m.addSectionHeader("Changes: click one to remove it");
            for (auto& c : s.meter) m.addItem(500000 + c.bar, "Bar " + juce::String(c.bar + 1) + ": " + juce::String(c.num) + "/" + juce::String(c.den));
        }
    } else {
        m.addSectionHeader("Time signature from bar " + juce::String(bar + 1) + " (until the next change)");
        add(m, bar);
        bool has = false; for (auto& c : s.meter) has |= c.bar == bar;
        if (has) { m.addSeparator(); m.addItem(500000 + bar, "Remove the change at bar " + juce::String(bar + 1)); }
    }
    showMenu(m, where, [this] (int r) {
        if (r <= 0) return;
        if (r >= 500000) { const int b = r - 500000; proc.edit("Remove time signature", [b] (Doc& d) { removeMeterAt(d.song, b); }); toast("Bar " + juce::String(b + 1) + U8(": back to the time signature before it. Cmd+Z to undo.")); return; }
        const int at = r / 1000 - 1, i = r % 1000 - 1;
        auto set = [this, at] (int num, int den) {
            proc.edit("Time signature", [at, num, den] (Doc& d) { setMeterAt(d.song, at, num, den); });
            toast(juce::String(num) + "/" + juce::String(den) + (at <= 0 ? U8(" for the whole song") : U8(" from bar ") + juce::String(at + 1) + U8(" until the next change")) + U8(". In your DAW, set the same so the bars line up. Cmd+Z to undo."), 7);
        };
        if (i == 98) {
            askText("Time signature (for example 5/4 or 7/8)", "5/4", [set] (const juce::String& t) {
                const int num = t.upToFirstOccurrenceOf("/", false, false).trim().getIntValue(), den = t.fromFirstOccurrenceOf("/", false, false).trim().getIntValue();
                if (num > 0 && (den == 2 || den == 4 || den == 8 || den == 16)) set(num, den);
            });
            return;
        }
        if (i >= 0 && i < 12) set(sigs[i][0], sigs[i][1]);
    });
}
void BatutaEditor::checkClashes() {
    juce::MessageManager::callAsync([sp = juce::Component::SafePointer<BatutaEditor>(this)] {
        if (sp && !sp->content->overlay && !findClashes(sp->proc.doc().plan, true).empty()) sp->showOverlay(makeClashCard(*sp));
    });
}
BatutaEditor::BatutaEditor(BatutaProcessor& p) : AudioProcessorEditor(p), proc(p) {
    setLookAndFeel(&lnf);
    content = std::make_unique<Content>(*this);
    addAndMakeVisible(*content);
    proc.onTake = [this] (int n) {
        if (n > 0 && proc.doc().plan.magicRec && proc.takeFromBar >= 0) {   // 1.75: Magic piano: the card on the bars you just played
            const int a = proc.takeFromBar, b = proc.takeToBar;
            juce::MessageManager::callAsync([sp = juce::Component::SafePointer<BatutaEditor>(this), a, b] { if (sp) sp->showOverlay(makeMagicPianoCard(*sp, a, b)); });
            return;
        }
        // 1.2 the orchestrator's check, right after you record
        juce::MessageManager::callAsync([sp = juce::Component::SafePointer<BatutaEditor>(this)] {
            if (sp && !sp->content->overlay && !findClashes(sp->proc.doc().plan, true).empty()) sp->showOverlay(makeClashCard(*sp));
            else if (sp && chordsFromTune(sp->proc.doc().song))   // 1.2: a tune alone: Batuta's chords play with it; say so
                sp->toast(U8("Batuta suggests chords for your tune (they play now, faint in Sketch). Keep them, or play your own rhythm section."), 9);
        });
        const auto& song = proc.doc().song;
        const int wc = proc.takeWheelLines;
        const int intoIdx = proc.lastInstrumentLine >= 0 ? proc.lastInstrumentLine : song.recInto;   // 1.50: a take on one instrument: its own line
        const juce::String curveName = wc == 8 ? U8("the dynamics of the ") + part(proc.doc().plan.liveInstrument).name + U8(" only (the other instruments keep theirs)") : wc == 3 ? juce::String("the Rhythm and Melody curves") : wc == 4 ? juce::String("the Flourish curve") : wc == 2 ? juce::String("the Melody curve") : juce::String("the Rhythm curve");
        if (n == 0 && wc > 0) { toast(U8("Your mod wheel drawn into ") + curveName + (wc == 8 ? juce::String() : U8(" (Lights)")) + U8(", in the bars you played. Cmd+Z to undo."), 8); return; }
        if (proc.takeAlignMs > 0 && n != 0) {
            const int ms = proc.takeAlignMs; proc.takeAlignMs = 0;
            toast(U8("Your take was ") + juce::String(ms) + U8(" ms behind the beat all through: moved onto it, and the next takes come in that much earlier (REC menu \xe2\x80\xba Takes land late). Cmd+Z undoes both."), 10);
            return;
        }
        const juce::String wheelNote = wc > 0 ? U8(" Your mod wheel is drawn into ") + curveName + (wc == 8 ? juce::String(".") : U8(" (Lights).")) : juce::String();
        if (n < 0) { const int c = -n - 1; toast("Recorded " + juce::String(c) + (c == 1 ? " note" : " notes") + " into your sketch" + (intoIdx >= 0 && intoIdx < (int) song.lines.size() ? (proc.lastInstrumentLine >= 0 ? U8(" (your line \xe2\x80\x9c") + juce::String::fromUTF8(song.lines[(size_t) intoIdx].name.c_str()) + U8("\xe2\x80\x9d in Your lines, played by the ") + part(song.lines[(size_t) intoIdx].player).name + U8(": change it there)") : " (" + juce::String::fromUTF8(song.lines[(size_t) intoIdx].name.c_str()) + ")") : (proc.doc().plan.liveTarget == 4 ? juce::String(", Smart (your lowest notes the bass, the highest the tune, the rest the chords)") : ", split at " + noteNameLogic(proc.doc().plan.splitLive) + " (melody above, bass and chords below)")) + U8(".") + wheelNote + U8(" Cmd+Z to undo."), 8); return; }
        toast(juce::String(n) + (n == 1 ? " note" : " notes") + " recorded into your sketch" + (intoIdx >= 0 && intoIdx < (int) song.lines.size() ? (proc.lastInstrumentLine >= 0 ? U8(" (your line \xe2\x80\x9c") + juce::String::fromUTF8(song.lines[(size_t) intoIdx].name.c_str()) + U8("\xe2\x80\x9d in Your lines, played by the ") + part(song.lines[(size_t) intoIdx].player).name + U8(": change it there)") : " (" + juce::String::fromUTF8(song.lines[(size_t) intoIdx].name.c_str()) + ")") : (proc.doc().plan.liveTarget == 4 ? juce::String(", Smart (your lowest notes the bass, the highest the tune, the rest the chords)") : ", split at " + noteNameLogic(proc.doc().plan.splitLive) + " (melody above, bass and chords below)")) + (song.recReplace ? ", replacing those bars" : ", on top") + U8(".") + wheelNote + U8(" Cmd+Z to undo."), 8);
    };
    stageSkin = loadStageSkin();   // 1.30
    loadMiddleC();                  // 1.42
    if (const char* sk = std::getenv("BATUTA_SKIN")) { const int v = std::atoi(sk); stageSkin = v == 1 || v == 2 ? v : 0; }   // for the screenshot tool
    content->setBounds(0, 0, W, H);
    licence::checkNowAndThen();   // 1.85: the 14-day check (silent; offline is fine)
    licence::checkForUpdate(BATUTA_VERSION, [sp = juce::Component::SafePointer<BatutaEditor>(this)] (juce::String v, juce::String) {   // 1.85: a free update is out
        if (sp) sp->toast("Batuta " + v + U8(" is out, free for you: the download link in your Batuta email gives you the new version."), 10);
    });
    views.push_back(makeSketch(*this));
    views.push_back(makeIdeas(*this));
    views.push_back(makeSections(*this));
    views.push_back(makeOrchestra(*this));
    views.push_back(makeExpression(*this));
    views.push_back(makeOutputs(*this));
    views.push_back(makeMixer(*this));
    for (auto& v : views) { content->addChildComponent(*v); v->setBounds(0, Top, W, ViewH); }
    setWantsKeyboardFocus(true);
    addMouseListener(&focusOnClick, true);
    setResizable(true, true);
    if (auto* c = getConstrainer()) { c->setFixedAspectRatio((double) W / H); c->setSizeLimits(960, 600, 1920, 1200); }
    setSize(W, H);
    showTab(current);
    startTimerHz(25);
#if !BATUTA_SHOT
    {   // the first time Batuta opens: how to set it up in Logic (once)
        auto f = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Batuta").getChildFile("setup-shown");
        if (!f.existsAsFile() && proc.wrapperType != juce::AudioProcessor::wrapperType_Standalone) {   // 1.11: not in Batuta on its own (no Logic there)
            f.getParentDirectory().createDirectory(); f.create();
            juce::Timer::callAfterDelay(500, [sp = juce::Component::SafePointer<BatutaEditor>(this)] { if (sp) sp->showSetup(); });
        }
    }
#endif
    licenceChanged();   // 1.85: not activated on this computer: the licence card first (the screenshot tool skips it)
}
BatutaEditor::~BatutaEditor() { removeMouseListener(&focusOnClick); proc.onTake = nullptr; stopTimer(); setLookAndFeel(nullptr); }

void BatutaEditor::resized() {
    const float s = (float) getWidth() / (float) W;
    content->setTransform(juce::AffineTransform::scale(s));
}
void BatutaEditor::showTab(int i) {
    if (i == 2 && !cardMode) {   // 1.83.3: the old Sections page is gone (it still showed from a few places: the idea name under a section in the strip, ...): the Podium, on that section
        const auto& pl = proc.doc().plan;
        if (selectedSection >= 0 && selectedSection < (int) pl.sections.size() && !proc.previewing() && !proc.hostPlaying()) proc.cursorBeat = proc.doc().song.barStart(pl.sections[(size_t) selectedSection].startBar);
        i = 0;
    }
    if (i != 0) closeCloseUp();   // 1.83: an instrument open in its row closes with the Podium
    const Cam was = camTarget;   // 1.70: a card opened from a family you went closer to keeps the camera there
    // 1.71.2: trying ideas plays the whole idea (your keyboard in two); leaving Ideas, your One line comes back
    // (before, it stayed split: back on the Podium, a tune played below C4 went to the chords)
    // (the same for a card changed in Sections' LIVE column)
    if (oneLineTab >= 0 && current == oneLineTab && juce::jlimit(0, 6, i) != current) {
        oneLineTab = -1;
        if (proc.doc().plan.liveTarget == 2) proc.edit("Back to one line", [] (Doc& d) { d.plan.liveTarget = 1; }, false);
    }
    current = juce::jlimit(0, 6, i);
    liveFull = false;
    // where the camera looks and how the hall is lit, for each place
    switch (current) {
        case 3: camTarget = {768, 520, 1.0f, 0.0f, 0.0f}; break;     // Stage
        case 0: camTarget = {768, 470, 1.0f, 0.04f, 0.0f}; break;    // Podium: the score rises over the lower half
        case 1: camTarget = {768, 520, 1.0f, 0.22f, 0.0f}; break;    // Ideas
        case 4: camTarget = {768, 520, 1.0f, 0.12f, 0.0f}; break;    // Lights
        case 6: camTarget = {768, 520, 1.0f, 0.18f, 0.0f}; break;    // Console
        case 5: camTarget = {768, 520, 1.0f, 0.45f, 0.30f}; break;   // Backstage: work lights
        default: camTarget = {768, 520, 1.0f, 0.45f, 0.0f}; break;   // the players' cards
    }
    if (current != 2 && cardMode) { cardMode = false; if (cardClose) cardClose(); }
    if (current == 2 && cardMode) camTarget = was.z > 1.05f ? Cam {was.cx, was.cy, was.z, 0.12f, 0.0f} : Cam {768, 520, 1.0f, 0.12f, 0.0f};   // a card at its chair: the stage stays lit (1.70: and as close as you were)
    layoutViews();
    for (size_t k = 0; k < views.size(); ++k) views[k]->setVisible((int) k == current || (cardMode && current == 2 && k == 3));
    if (cardMode && current == 2) views[2]->toFront(false);
    content->repaint();
}
// 1.9: the places end above the section strip (y 656). The pages kept from 1.6 (Ideas, the Sections grid, Console,
// Backstage) are drawn whole, a little smaller; the Podium's paper goes down to the knobs (it has no strip)
void BatutaEditor::layoutViews() {   // 1.70: every page at full size, between the bars (nothing scaled down any more)
    for (size_t k = 0; k < views.size(); ++k) { auto& v = *views[k]; v.setTransform({}); v.setBounds(0, Top, W, ViewH); }
}
void BatutaEditor::openPlayerCard(int p) {
    selectedPart = p;
    const auto& d = proc.doc();
    // 1.17: the card changes what your keys play right now: the idea you're trying (the LIVE column), the section you
    // chose for them, or the section under the playhead / the cursor (before: always a section, so while you tried
    // ideas the octave, the doubling, the articulation you picked didn't reach what you heard)
    const int n = (int) d.plan.sections.size(), ch = proc.liveChoice.load();
    const bool moving = proc.hostPlaying() || proc.previewing();
    int si;
    // 1.70.6: the card changes the song: the section you're in (the playhead's, or the cursor's). Before, after trying an
    // idea it changed only LIVE (what your keys play), so a piccolo rested on its card still played back: your report of
    // 4 Dec. LIVE is a switch on the card
    if (n == 0) si = -2;
    else if (ch >= 0 && ch < n && !(moving && d.plan.liveFollowsSong)) si = ch;
    else {
        si = sectionAt(d.plan, d.song.barAt(std::max(0.0, moving ? proc.playheadBeat() : proc.cursorBeat)));
        if (si < 0) si = juce::jlimit(0, std::max(0, n - 1), selectedSection);
    }
    if (si >= 0) selectedSection = si;
    const auto at = p >= 100 ? juce::Point<float>(240, 200) : hallPoint(pinOf(p).x, pinOf(p).y).translated(0, -(float) Top);
    if (!cardMode) cardReturnTab = current == 2 ? 3 : current;   // 1.82.5: back there when it closes
    cardMode = true;
    if (cardOpen) cardOpen(p, si, at);
    showTab(2);
}
void BatutaEditor::setLiveFull(bool on) {
    if (on) { closePlayerCard(); clearSelection(); showTab(3); camTarget = {768, 520, 1.0f, 0.0f, 0.0f}; }
    liveFull = on;
    for (size_t k = 0; k < views.size(); ++k) views[k]->setVisible(on ? k == 3 : (int) k == current);
    content->repaint();
}
void BatutaEditor::closePlayerCard() {
    if (!cardMode) return;
    const Cam was = camTarget;
    cardMode = false;
    if (cardClose) cardClose();
    showTab(cardReturnTab);   // 1.82.5: the screen you opened it from (the score, the stage...); before: always the stage
    if (cardReturnTab == 3 && was.z > 1.05f) camTarget = {was.cx, was.cy, was.z, 0.0f, 0.0f};   // 1.70: back to the family you were looking at (before: the whole hall)
}
void BatutaEditor::repaintHeader() { content->repaint(0, 0, W, Top); content->repaint(0, H - 160, W, 160); }   // 1.51: the sections strip and its moving line too (half-drawn lines stayed behind)   // 1.48: all of the bottom texts (the status lines at 716 and Live's footer at 696 were half outside: half-old, half-new letters)
void BatutaEditor::timerCallback() {
    {   // 1.70.6: a track inside Batuta that gets notes and makes no sound (nothing loaded in its instrument): say so, once
        const auto nowMs = juce::Time::getMillisecondCounter();
        const auto& d = proc.doc();
        for (int o = 0; o < std::min(outputCount(d), (int) HostRack::kSlots); ++o) {
            auto& w = silentWatch[(size_t) o];
            if (!proc.hostRack.loaded(o)) { w = {}; continue; }
            const int n = proc.hostRack.notesIn(o);
            if (proc.hostRack.level(o) > 1.0e-5f) { w.quiet = 0; w.since = 0; w.last = n; continue; }   // it sounds
            if (n > w.last) { if (w.quiet == 0) w.since = nowMs; w.quiet += n - w.last; w.last = n; }
            if (!w.told && w.quiet >= 4 && nowMs - w.since > 2500 && content != nullptr && !content->overlay) {
                w.told = true;
                const Output& x = outputAt(d, o);
                const juce::String name = !x.track.empty() ? juce::String::fromUTF8(x.track.c_str()) : x.perc >= 0 ? juce::String(percCatalog()[(size_t) x.perc].name) : juce::String(part(x.part).name) + (x.version > 0 ? juce::String(" ") + versionName(x.version) : juce::String());
                const bool version = x.perc < 0 && x.version > 0 && x.part >= 0 && x.part < kParts;
                if (version) {
                    const int p = x.part;
                    askChoice(name + U8(" makes no sound"),
                              U8("Batuta sends notes to ") + name + U8(" but its instrument makes no sound: no sound is loaded in it (Backstage › ") + name + U8(" › Test it). Load one, or let the full section play it."),
                              {U8("I'll load one"), U8("Use ") + juce::String(part(p).name) + U8(" instead")}, [this, p] (int i) {
                        if (i != 1) return;
                        proc.edit(U8("Use ") + juce::String(part(p).name), [p] (Doc& dd) { for (auto& sc : dd.plan.sections) sc.cells[(size_t) p].players = 1; dd.plan.live.cells[(size_t) p].players = 1; });
                        toast(juce::String(part(p).name) + U8(" plays it now (Who plays it: Ensemble, on its card). Cmd+Z to undo."), 6);
                    });
                } else toast(name + U8(" gets notes but makes no sound: is a sound loaded in its instrument? Backstage › ") + name + U8(" › Test it."), 9);
            }
        }
    }
    if (content != nullptr && !content->overlay) {   // 1.69.15: a Batuta that came back without its song: Batuta's own copy
        BatutaProcessor::Recovered r;
        if (proc.takeRecoveryOffer(r)) {
            const auto mins = (int) ((juce::Time::currentTimeMillis() - r.when) / 60000);
            const juce::String ago = mins < 1 ? juce::String("less than a minute ago") : mins == 1 ? juce::String("1 minute ago") : juce::String(mins) + " minutes ago";
            const juce::String what = U8("\u201c") + (r.title.isNotEmpty() ? r.title : juce::String("Your song")) + U8("\u201d") + (r.track.isNotEmpty() ? " (track " + r.track + ")" : juce::String());
            const juce::String body = r.sameSong
                ? U8("This Batuta has an older version of this song than the one you were working on (your DAW kept the last one it saved). Batuta kept its own copy: ") + what + ", " + ago + "."
                : U8("This Batuta opened empty, and a song closed a moment ago. Batuta kept its own copy: ") + what + ", " + ago + U8(". If its track was deleted by mistake, bring it back here.");
            const auto f = r.file;
            askChoice(U8("Bring your song back?"), body, {"Not now", "Bring it back"}, [this, f] (int i) {
                if (i != 1) { toast(U8("It's still there: song menu \u203a Bring back a song."), 6); return; }
                if (proc.bringBack(f)) { clearSelection(); showTab(current); toast(U8("Your song is back. Batuta keeps copies in Music \u203a Batuta \u203a Recovery."), 6); }
                else toast("Couldn't read that copy.", 6);
            });
        }
    }
    {   // the camera glides
        auto mv = [] (float& a, float b) { const float d = b - a; if (std::abs(d) < 0.002f) { a = b; return false; } a += d * 0.2f; return true; };
        bool m = false;
        m |= mv(cam.cx, camTarget.cx); m |= mv(cam.cy, camTarget.cy); m |= mv(cam.z, camTarget.z); m |= mv(cam.dim, camTarget.dim); m |= mv(cam.cool, camTarget.cool);
        if (m) content->repaint();
    }
    if (current >= 0 && content->overlay == nullptr) views[(size_t) current]->tick();
    if (const int ms = proc.tapResultMs.exchange(-1); ms >= 0) {   // 1.4.6: the tap test is done
        if (!proc.hostPlaying()) proc.stopPreview();
        proc.edit("Takes earlier (measured)", [ms] (Doc& d) { d.plan.recEarlyMs = ms; });
        toast(ms == 0 ? U8("You land on the beat: takes stay as you play them.") : U8("Your playing lands ") + juce::String(ms) + U8(" ms late on this setup: your takes move that much earlier (REC menu \xe2\x80\xba Takes land late?)."), 8);
    }
    static int n = 0;
    if (++n % 5 == 0) repaintHeader();
#if BATUTA_SHOT   // the test tool has no DAW: whether this shows depends on timing, so screenshots would differ run to run
    proc.timelineMismatch.store(false);
#endif
    if (proc.timelineMismatch.exchange(false)) {
        const auto& s = proc.doc().song;
        toast(U8("Set your DAW to ") + juce::String(s.num) + "/" + juce::String(s.den) + U8(" and ") + juce::String(juce::roundToInt(s.bpm)) + U8(" BPM (the song's own)") + (s.tempo.empty() && s.meter.empty() ? juce::String() : U8(", or drag its tempo map into your DAW (song menu \xe2\x80\xba Your DAW)")) + U8(" so Batuta's bars line up with the DAW's."), 12);
    }
    if (const int cs = proc.crashSeen.exchange(0); cs != 0) {   // the cymbal crash: what it did, so you can set it up
        const int v = proc.crashSeenVel.load();
        if (cs == -1) toast(U8("Cymbal crash: nothing plays the Cymbals. Backstage \xe2\x80\xba Cymbals \xe2\x80\xba + load an instrument (your cymbals)."), 12);
        else if (cs <= -1000) toast(U8("Cymbal crash: you struck it at velocity ") + juce::String(v) + U8(", it needs ") + juce::String(-cs - 1000) + U8(" or harder. Make it easier: Live menu \xe2\x80\xba Cymbal crash."), 8);
        else {
            const int o = cs / 1000 - 1, key = cs % 1000;
            toast(U8("Cymbal crash: ") + noteNameLogic(key) + " (" + juce::String(key) + U8(") at velocity ") + juce::String(v) + U8(" to output ") + juce::String(o + 1) + " " + s8(outputAt(proc.doc(), o).track)
                  + (proc.hostRack.has(o) ? juce::String() : juce::String(U8(". Nothing is loaded for it: Backstage \xe2\x80\xba ") + s8(outputAt(proc.doc(), o).track) + U8(" \xe2\x80\xba + load an instrument.")))
                  + U8(" Wrong sound or silent? Backstage \xe2\x80\xba ") + s8(outputAt(proc.doc(), o).track) + U8(" \xe2\x80\xba Hit: choose your library's crash key (or LEARN it)."), 10);
        }
    }
    {   // 1.4.10: Logic (automation, a Smart Control, a controller) changed one of Batuta's settings: say so, never silently
        static int seenHostKnob = 0;
        if (proc.hostKnobCount != seenHostKnob) { seenHostKnob = proc.hostKnobCount; if (proc.hostKnobText.isNotEmpty()) toast(proc.hostKnobText, 10); }
    }
    proc.dupMade.store(0);   // 1.71.2: (second tracks made through Batuta Link: gone)
    {   // an instrument in a rhythm and a lead at once, with no second track: say how to make one
        static uint32_t lastWanted = 0;
        const uint32_t want = proc.dupWanted;
        if (want != lastWanted) {
            lastWanted = want;
            if (want) {
                juce::StringArray names; for (int o = 0; o < kParts; ++o) if ((want >> o) & 1u) names.add(s8(outputAt(proc.doc(), o).track));
                toast(names.joinIntoString(", ") + U8(" play the rhythm and the tune at once (the tune wins). To hear both: Backstage \xe2\x80\xba ") + names[0] + U8(" \xe2\x80\xba Playing \xe2\x80\xba Second track (the same instrument plays the tune)."), 14);
            }
        }
    }
    proc.tooLong.store(false);   // 1.71.2: (it was about Batuta Link)
    if (proc.takeRecoveryWarning())   // 1.84.1
        toast(U8("Batuta can't write its safety copies (Music \xe2\x80\xba Batuta \xe2\x80\xba Recovery): is the disk full? Save your song (Cmd+S) to be safe."), 12);
    if (proc.learningTempo.load()) {   // LEARN TEMPO MAP: done when Logic stops after playing
        if (proc.hostPlaying()) proc.learnSawPlay = true;
        else if (proc.learnSawPlay) { const int n = proc.finishLearnTempo(); toast(n < 0 ? juce::String("The DAW played too little to learn its tempo. Try again from the start.") : "Learned the DAW's tempo map: " + juce::String(n) + (n == 1 ? " tempo change" : " tempo changes") + U8(". Cmd+Z to undo."), 7); }
    }
}
void BatutaEditor::select(int from, int to) {
    const auto bars = proc.doc().song.bars;
    if (from < 0 || to <= from) { selFrom = selTo = -1; }
    else { selFrom = juce::jlimit(0, bars - 1, from); selTo = juce::jlimit(selFrom + 1, bars, to); }
    for (auto& v : views) v->selectionChanged();
    content->repaint();
}
juce::String BatutaEditor::selectionText() const {
    if (!hasSelection()) return {};
    const auto& s = proc.doc().song;
    juce::String chords;
    for (auto& c : s.chords) if (c.bar >= selFrom && c.bar < selTo && c.chord.valid()) {
        const auto n = s8(c.name);
        if (!chords.endsWith(n + " ")) chords << n << " ";
        if (chords.length() > 28) { chords << U8("\xe2\x80\xa6"); break; }
    }
    return (selTo - selFrom == 1 ? "Bar " + juce::String(selFrom + 1) : "Bars " + juce::String(selFrom + 1) + U8("\xe2\x80\x93") + juce::String(selTo))
           + U8(" \xc2\xb7 ") + chords.trim();
}
juce::Rectangle<int> BatutaEditor::toScreen(juce::Rectangle<float> r, juce::Component* from) const {
    return from->localAreaToGlobal(r.toNearestInt());
}
std::vector<Hit>* BatutaEditor::auditHeaderHits() { return &content->auditHits(); }
Overlay* BatutaEditor::auditOverlay() { return content->auditOverlay(); }
void BatutaEditor::auditCloseOverlay() { content->auditCloseOverlay(); }
void BatutaEditor::showMenu(juce::PopupMenu& m, juce::Rectangle<float> where, std::function<void(int)> done) {
    if (audit::on) { if (audit::menuHook) audit::menuHook(m, std::move(done)); return; }
    m.setLookAndFeel(&lnf);
    showMenuAt(m, content->localAreaToGlobal(where.toNearestInt()), std::move(done));
}
void BatutaEditor::showMenuAt(juce::PopupMenu& m, juce::Rectangle<int> screen, std::function<void(int)> done) {
    if (audit::on) { if (audit::menuHook) audit::menuHook(m, std::move(done)); return; }
    if (juce::Desktop::getInstance().getDisplays().displays.isEmpty()) { if (done) done(0); return; }   // 1.86: no screen to show it on (headless checks): never crash
    m.setLookAndFeel(&lnf);
    // inside Batuta's window, next to what you clicked
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(screen).withParentComponent(this).withPreferredPopupDirection(juce::PopupMenu::Options::PopupDirection::downwards),
                    [done] (int r) { if (done) done(r); });
}
// 1.13/1.14: songs as files: ask a name, and ask before replacing one with the same name
void BatutaEditor::saveSong() {   // 1.25: Save / Cmd+S: the same file; the first time, its name
    if (!proc.savedSong.existsAsFile()) { saveSongAs(); return; }
    juce::MemoryBlock mb; proc.getStateInformation(mb);
    if (proc.savedSong.replaceWithData(mb.getData(), mb.getSize())) { proc.savedStamp = proc.docStamp(); toast(U8("Saved ") + proc.savedSong.getFileNameWithoutExtension() + ".", 3); repaintHeader(); }
    else toast("Couldn't save it in Music > Batuta > Songs.", 6);
}
void BatutaEditor::moveTo(double beat) {
    beat = juce::jmax(0.0, beat);
    if (proc.previewing()) playFrom(beat);
    else { proc.cursorBeat = beat; proc.pollCursor(); }
    if (proc.hostPlaying()) toast(U8("The DAW is playing: Batuta follows the DAW."), 3);
    repaint();
}
void BatutaEditor::goToStart() {   // 1.25: Enter, on every page and window: playback back to bar 1 (as in Logic)
    proc.cursorBeat = 0;
    proc.pollCursor();
    if (proc.previewing()) playFrom(0);
    else if (proc.hostPlaying()) toast(U8("The DAW is playing: Batuta follows the DAW (press Enter in your DAW to go to bar 1)."), 4);
    repaint();
}
void BatutaEditor::saveSongAs(std::function<void()> then) {
    askText("Save the song: its name", s8(proc.doc().song.title), [this, then] (const juce::String& t) {
        songsFolder().createDirectory();
        const juce::String name = t.trim().isEmpty() ? juce::String("My song") : t.trim();
        const auto f = songsFolder().getChildFile(juce::File::createLegalFileName(name) + ".batutasong");
        auto write = [this, f, then, name] {
            // 1.22: the song takes the name you saved it with (before: the file had it, the song button still said "New song")
            if (s8(proc.doc().song.title) != name) proc.edit("Name the song", [name] (Doc& d) { d.song.title = name.toStdString(); });
            juce::MemoryBlock mb; proc.getStateInformation(mb);
            if (f.replaceWithData(mb.getData(), mb.getSize())) { proc.savedSong = f; proc.savedStamp = proc.docStamp(); toast(U8("Saved ") + f.getFileNameWithoutExtension() + U8(" (Music \xe2\x80\xba Batuta \xe2\x80\xba Songs): the song, the ideas, the outputs and the instruments inside Batuta. Song menu \xe2\x80\xba Open a saved song brings it back."), 9); if (then) then(); }
            else toast("Couldn't save it in Music > Batuta > Songs.", 6);
        };
        if (f.existsAsFile()) replaceOrCancel(f.getFileNameWithoutExtension(), "a saved song", write);
        else write();
    });
}
void BatutaEditor::askBeforeClosing(std::function<void()> quit) {
    if (!songUnsaved()) { quit(); return; }
    const juce::String name = proc.savedSong.existsAsFile() ? proc.savedSong.getFileNameWithoutExtension() : s8(proc.doc().song.title);
    askChoice(U8("Save \xe2\x80\x9c") + name + U8("\xe2\x80\x9d before closing?"),
              U8("The song changed since you last saved it. If you don't save, the changes are lost."),
              {"Cancel", "Don't save", "Save"}, [this, quit] (int i) {
        if (i == 1) quit();
        if (i == 2) {
            if (proc.savedSong.existsAsFile()) {   // it has a file already: save it there
                juce::MemoryBlock mb; proc.getStateInformation(mb);
                if (proc.savedSong.replaceWithData(mb.getData(), mb.getSize())) { proc.savedStamp = proc.docStamp(); quit(); }
                else toast("Couldn't save it in Music > Batuta > Songs.", 6);
            } else saveSongAs(quit);
        }
    });
}
bool BatutaEditor::songUnsaved() const { return proc.docStamp() != proc.savedStamp; }
void BatutaEditor::tapTempo() { content->setOverlay(std::make_unique<TapCard>(*this)); }
void BatutaEditor::askChoice(const juce::String& title, const juce::String& body, const juce::StringArray& buttons, std::function<void(int)> done) {
    content->setOverlay(std::make_unique<ChoiceCard>(*this, title, body, buttons, std::move(done)));
}
// 1.84.6, your rule: choosing an idea where something already does its job (an idea of that kind, your voices, your notes)
// asks: Replace (the new idea takes the job, with its own instruments: what did it goes, your bars for them too) or Add on top
// (the new idea plays with what is there). Then the orchestrator's check, as always. Nothing there: it simply plays
void BatutaEditor::chooseIdeaAsking(const std::vector<int>& secs, int idea, std::function<void()> apply) {
    const auto& pl = proc.doc().plan;
    if (idea < 0 || idea >= ideaCount(pl) || !apply) { if (apply) { apply(); checkClashes(); } return; }
    const int kind = ideaKind(ideaAt(pl, idea));   // 0, 1 rhythm, 2 melody, 3 percussion
    const int job = kind == 3 ? 3 : kind == 2 ? 2 : 1;
    std::vector<int> have; juce::String what;
    if (job != 3) for (int si : secs) { const auto r = ideaReplaces(pl, si, idea, job); if (!r.empty()) { have.push_back(si); if (what.isEmpty()) what = s8(r); } }
    if (have.empty()) { apply(); checkClashes(); return; }
    const juce::String where = have.size() == 1 ? s8(pl.sections[(size_t) have[0]].name) : juce::String((int) have.size()) + " sections";
    const juce::String name = s8(ideaAt(pl, idea).name);
    const char* jobName = job == 2 ? "melody" : "rhythm";
    askChoice(where + U8(" already has its ") + jobName,
              where + U8(" plays ") + what + U8(". Replace it with ") + name + U8(" (it plays the ") + jobName + U8(" with its own instruments; what played it, and your notes for them, go), or add ")
                  + name + U8(" on top (both play)?"),
              {"Cancel", "Add on top", "Replace"}, [this, have, idea, job, apply] (int r) {
                  if (r <= 0) return;
                  apply();
                  if (r == 2) proc.edit("The idea replaces it", [have, idea, job] (Doc& d) { for (int si : have) ideaTakesOver(d.plan, si, idea, job); }, false);
                  checkClashes();
              });
}
void BatutaEditor::replaceOrCancel(const juce::String& name, const juce::String& kind, std::function<void()> write) {   // 1.14
    askChoice(U8("\xe2\x80\x9c") + name + U8("\xe2\x80\x9d already exists"), U8("There is already ") + kind + U8(" with this name. Replace it with this one, or cancel and choose another name?"),
              {"Cancel", "Replace"}, [write] (int i) { if (i == 1 && write) write(); });
}
void BatutaEditor::deleteOrKeep(const juce::String& name, const juce::String& kind, std::function<void()> del) {   // 1.14
    askChoice(U8("Delete \xe2\x80\x9c") + name + U8("\xe2\x80\x9d?"), U8("This deletes ") + kind + U8(". Its file goes to the Trash (you can still take it back from there)."),
              {"Keep it", "Delete"}, [del] (int i) { if (i == 1 && del) del(); });
}
void BatutaEditor::askText(const juce::String& title, const juce::String& initial, std::function<void(const juce::String&)> done) {
    auto card = std::make_unique<TextCard>(*this, title, initial, std::move(done));
    content->setOverlayOnTop(std::move(card));   // 1.82.5: over the card that asks (it waits for the name)
}
// which tracks DRAG MIDI gives you; the menu opens again after each tick so you can pick several
void BatutaEditor::dragPickMenu(juce::Rectangle<float> where) {
    juce::PopupMenu m;
    m.addSectionHeader("Tracks to drag into your DAW");
    m.addItem(1, "All tracks", true, dragPickAll());
    m.addItem(2, "None (then tick the ones you want)");
    m.addSeparator();
    int lastGroup = -1;   // 1.71.2: every output, in Backstage's order (versions under their instrument, the extra percussion too)
    for (int o : bt::outputOrder(proc.doc())) {
        if (o >= batuta::kDupBase || outputAt(proc.doc(), o).retired) continue;
        const int g = (int) bt::outputGroup(proc.doc(), o);
        if (lastGroup >= 0 && g != lastGroup) m.addSeparator();
        lastGroup = g;
        const bool has = proc.outputHasNotes(o);
        m.addItem(10 + o, s8(outputLabel(proc.doc(), o)) + "  " + juce::String::fromUTF8(outputAt(proc.doc(), o).track.c_str()) + (has ? juce::String() : "  (silent)"), has, dragPick[(size_t) o] && has);
    }
    m.addSeparator();
    m.addItem(3, "Done");
    showMenu(m, where.translated(0, 30), [this, where] (int r) {
        if (r == 1) dragPick.fill(true);
        else if (r == 2) dragPick.fill(false);
        else if (r >= 10) dragPick[(size_t) (r - 10)] = !dragPick[(size_t) (r - 10)];
        repaintHeader();
        if (r == 1 || r == 2 || r >= 10) dragPickMenu(where);
    });
}

void BatutaEditor::showOverlay(std::unique_ptr<Overlay> o) { content->setOverlay(std::move(o)); }
void BatutaEditor::licenceChanged() {
#if BATUTA_SHOT
    activated = true;   // the screenshot tool never asks
#else
    activated = licence::usable();
    if (activated && !licence::licensed()) { const auto t = licence::trial(); toast("Batuta trial: " + juce::String(t.daysLeft) + (t.daysLeft == 1 ? " day" : " days") + U8(" left. Song menu \xe2\x80\xba Licence\xe2\x80\xa6 to buy or enter your key."), 6); }
    if (!activated) juce::MessageManager::callAsync([sp = juce::Component::SafePointer<BatutaEditor>(this)] {
        if (sp && (!sp->content->overlay || !sp->content->overlay->isLicenceCard() || !sp->content->overlay->isVisible())) { sp->activated = true; sp->content->overlay.reset(); sp->activated = false; sp->content->setOverlay(makeLicenceCard(*sp)); }
    });
#endif
}
void BatutaEditor::showKeyCard(int from, int to) { content->setOverlay(std::make_unique<KeyCard>(*this, from, to)); }
void BatutaEditor::showCloseUpInScore(int p, int bar, juce::Component* from, juce::Rectangle<float> area) {
    if (bar < 0 || bar >= proc.doc().song.bars) bar = 0;
    const auto a = content->getLocalArea(from, area.toNearestInt()).toFloat();
    content->setOverlay(makeCloseUpInScore(*this, p, bar, a));
}
void BatutaEditor::showCloseUpInRow(int p, int bar, juce::Component* from, juce::Rectangle<float> row, juce::Rectangle<float> panel) {
    if (bar < 0 || bar >= proc.doc().song.bars) bar = 0;
    auto o = makeCloseUpInScore(*this, p, bar, content->getLocalArea(from, row.toNearestInt()).toFloat());
    o->setScoreArea(content->getLocalArea(from, row.toNearestInt()).toFloat(), content->getLocalArea(from, panel.toNearestInt()).toFloat());
    content->setOverlay(std::move(o));
}
void BatutaEditor::moveCloseUp(juce::Component* from, juce::Rectangle<float> row, juce::Rectangle<float> panel) {
    auto* o = content->overlay.get();
    if (o == nullptr || !o->isVisible() || !o->openInRow()) return;
    o->setScoreArea(content->getLocalArea(from, row.toNearestInt()).toFloat(), content->getLocalArea(from, panel.toNearestInt()).toFloat());
}
int BatutaEditor::closeUpPart() const {
    auto* o = content->overlay.get();
    return o != nullptr && o->isVisible() && o->openInRow() ? o->scorePart() : -1;
}
void BatutaEditor::closeCloseUp() { if (auto* o = content->overlay.get()) if (o->isVisible() && o->openInRow()) o->closeKeeping(); }   // 1.83.2: your edits are kept
void BatutaEditor::sectionMenuAt(int si, juce::Component* from, juce::Rectangle<float> r) {
    if (stripSectionMenu) stripSectionMenu(si, getLocalArea(from, r.toNearestInt()).toFloat());
}
void BatutaEditor::showCloseUp(int p, int bar) {
    if (bar < 0 || bar >= proc.doc().song.bars) bar = 0;
    // 1.82: no Close-up window: the instrument opens in the Podium's score (Orchestration), where its notes are
    showTab(0);
    if (auto* v = auditView(0)) {
        v->auditSet("orchview", 1);
        if (p >= 0 && p < kParts) { v->auditSet("openbar", bar); v->auditSet("openrow", p); return; }   // 1.83: it opens in its row of the score, its tools in the panel
        showCloseUpInScore(p, bar, v, juce::Rectangle<float>(18, 2, 1262 - 18, 584)); return;
    }
    content->setOverlay(makeCloseUp(*this, p, bar));
}

void BatutaEditor::openFileChooser() {
    auto start = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Sonotation");
    if (!start.isDirectory()) start = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    chooser = std::make_unique<juce::FileChooser>("Open a MIDI file", start, "*.mid;*.midi");
    if (!audit::on) chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
        auto f = fc.getResult();
        if (!f.existsAsFile()) return;
        juce::String msg;
        proc.openFile(f, msg);
        clearSelection();
        toast(msg, 7);
    });
}
bool BatutaEditor::isInterestedInFileDrag(const juce::StringArray& files) {
    for (auto& f : files) if (f.endsWithIgnoreCase(".mid") || f.endsWithIgnoreCase(".midi")) return true;
    return false;
}
void BatutaEditor::filesDropped(const juce::StringArray& files, int x, int y) {
    for (auto& f : files) if (f.endsWithIgnoreCase(".mid") || f.endsWithIgnoreCase(".midi")) {
        const juce::File file(f);
        juce::PopupMenu m;
        m.addSectionHeader(file.getFileName());
        m.addItem(1, "Add it to this song, at the playhead");
        m.addItem(2, "Add it at the start of the bars you picked", hasSelection());
        m.addItem(3, "Open it as a new song (replaces this one)");
        const float sc = (float) getWidth() / (float) W;
        showMenu(m, {x / sc, y / sc, 1, 1}, [this, file] (int r) {
            juce::String msg;
            if (r == 1) proc.importFile(file, proc.playheadBeat(), msg);
            else if (r == 2) proc.importFile(file, proc.doc().song.barStart(selFrom), msg);
            else if (r == 3) { proc.openFile(file, msg); clearSelection(); }
            else return;
            toast(msg, 9);
        });
        return;
    }
}
void BatutaEditor::importFileChooser() {
    auto start = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    chooser = std::make_unique<juce::FileChooser>("Import a MIDI file into this song", start, "*.mid;*.midi");
    if (!audit::on) chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
        auto f = fc.getResult();
        if (!f.existsAsFile()) return;
        juce::String msg;
        proc.importFile(f, hasSelection() ? proc.doc().song.barStart(selFrom) : proc.playheadBeat(), msg);
        toast(msg, 9);
    });
}
// ---------------------------------------------------------------- 1.28: empty bars in, bars out
void BatutaEditor::insertEmptyBars(int atBar, int count) {
    const auto& d0 = proc.doc();
    atBar = juce::jlimit(0, d0.song.bars, atBar); count = juce::jlimit(1, 256, count);
    int si = -1;
    proc.edit(count == 1 ? juce::String("1 empty bar") : juce::String(count) + " empty bars", [atBar, count, &si] (Doc& d) { si = insertSilence(d, atBar, count); });
    const auto& d = proc.doc();
    if (si >= 0 && si < (int) d.plan.sections.size()) selectedSection = si;
    const juce::String n = count == 1 ? juce::String("1 empty bar") : juce::String(count) + " empty bars";
    juce::String after;
    if (si + 1 < (int) d.plan.sections.size()) after = U8(": ") + s8(d.plan.sections[(size_t) si + 1].name) + U8(" and everything after it now start") + (d.plan.sections.size() - (size_t) si - 1 == 1 ? "s" : "") + " at bar " + juce::String(atBar + count + 1);
    toast(n + " at bar " + juce::String(atBar + 1) + after + U8(". Cmd+Z undoes it."), 7);
}
void BatutaEditor::addBarsHere(int atBar, int count) {   // 1.41
    atBar = juce::jlimit(0, proc.doc().song.bars, atBar); count = juce::jlimit(1, 256, count);
    proc.edit(count == 1 ? juce::String("Add a bar") : "Add " + juce::String(count) + " bars", [atBar, count] (Doc& d) { bt::insertEmptyBars(d, atBar, count); });
    toast((count == 1 ? juce::String("1 empty bar") : juce::String(count) + " empty bars") + " added at bar " + juce::String(atBar + 1) + U8(": what followed moved later. Cmd+Z undoes it."), 6);
}
void BatutaEditor::takeBarsOut(int fromBar, int count) {
    const auto& d0 = proc.doc();
    if (d0.song.bars < 2) { toast("A song keeps at least one bar.", 4); return; }
    fromBar = juce::jlimit(0, d0.song.bars - 1, fromBar); count = juce::jlimit(1, d0.song.bars - 1, count);
    int gone = 0;
    proc.edit("Take bars out", [fromBar, count, &gone] (Doc& d) { gone = deleteBars(d, fromBar, count); });
    selectedSection = juce::jlimit(0, std::max(0, (int) proc.doc().plan.sections.size() - 1), selectedSection);
    toast(juce::String(gone) + (gone == 1 ? " bar" : " bars") + U8(" taken out from bar ") + juce::String(fromBar + 1) + U8(": what followed moved earlier. Cmd+Z brings them back."), 7);
}
void BatutaEditor::askInsertBars(bool atStart) {
    if (atStart) {
        askText(U8("Move everything later: how many empty bars at the start? (Your music, chords, sections, tempo and time signatures all move later. 1 = it starts at bar 2.)"), "1", [this] (const juce::String& t) {
            const int n = t.trim().getIntValue();
            if (n >= 1) insertEmptyBars(0, n); else toast("Type a number of bars, like 1.");
        });
        return;
    }
    const int here = juce::jlimit(1, proc.doc().song.bars + 1, proc.doc().song.barAt(proc.playheadBeat()) + 1);
    askText(U8("Empty bars from which bar, and how many? Two numbers: “" "9 3” = 3 empty bars at bar 9; what was at bar 9 moves to bar 12. (Between two sections: the bar where the second one starts.)"), juce::String(here) + " 1", [this] (const juce::String& t) {
        auto w = juce::StringArray::fromTokens(t.trim(), " ,;x", "");
        w.removeEmptyStrings();
        const int at = w.size() > 0 ? w[0].getIntValue() : 0, n = w.size() > 1 ? w[1].getIntValue() : 1;
        if (at < 1 || at > proc.doc().song.bars + 1 || n < 1) { toast(U8("Type the bar and how many, like 9 3 (the song has ") + juce::String(proc.doc().song.bars) + " bars).", 6); return; }
        insertEmptyBars(at - 1, n);
    });
}
void BatutaEditor::askTakeBarsOut() {
    const int here = juce::jlimit(1, proc.doc().song.bars, proc.doc().song.barAt(proc.playheadBeat()) + 1);
    askText(U8("Take bars out: from which bar, and how many? Two numbers: “" "1 2” = bars 1 and 2 go (with what's in them); what followed moves 2 bars earlier."), juce::String(here) + " 1", [this] (const juce::String& t) {
        auto w = juce::StringArray::fromTokens(t.trim(), " ,;x", "");
        w.removeEmptyStrings();
        const int from = w.size() > 0 ? w[0].getIntValue() : 0, n = w.size() > 1 ? w[1].getIntValue() : 1;
        if (from < 1 || from > proc.doc().song.bars || n < 1) { toast(U8("Type the first bar and how many, like 1 2 (the song has ") + juce::String(proc.doc().song.bars) + " bars).", 6); return; }
        takeBarsOut(from - 1, n);
    });
}

void BatutaEditor::songMenu(juce::Rectangle<float> where) {
    // 1.70: grouped by job, short lines; the lists of names A to Z (the item numbers are the same as before)
    juce::PopupMenu m;
    auto az = [] (juce::Array<juce::File> v) { std::sort(v.begin(), v.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileNameWithoutExtension().compareIgnoreCase(b.getFileNameWithoutExtension()) < 0; }); return v; };
    const auto songFiles = az(songsFolder().findChildFiles(juce::File::findFiles, false, "*.batutasong"));
    const auto recs = proc.recoveredSongs(12);   // 1.69.15: Batuta's own copies
    m.addSectionHeader("Songs");
    m.addItem(10, U8("New song\xe2\x80\xa6"));
    {
        juce::PopupMenu op;
        op.addSectionHeader("Your saved songs (A to Z)");
        for (int i = 0; i < songFiles.size(); ++i) op.addItem(300 + i, songFiles[i].getFileNameWithoutExtension());
        if (songFiles.isEmpty()) op.addItem(-1, "None saved yet", false);
        op.addSeparator();
        op.addItem(1, U8("A MIDI file (a new song)\xe2\x80\xa6"));
        op.addItem(13, U8("Another file\xe2\x80\xa6"));
        m.addSubMenu("Open", op);
    }
    {
        juce::PopupMenu demos; demos.addSectionHeader("Demo songs (A to Z)");
        std::vector<int> order; for (int i = 0; i < (int) demoNames().size(); ++i) order.push_back(i);
        std::sort(order.begin(), order.end(), [] (int a, int b) { return s8(demoNames()[(size_t) a]).compareIgnoreCase(s8(demoNames()[(size_t) b])) < 0; });
        for (int i : order) demos.addItem(100 + i, s8(demoNames()[(size_t) i]));
        m.addSubMenu("Demo songs", demos);
    }
    {   // 1.25: a plain Save (Cmd+S does the same): the same file, or a name the first time
        juce::PopupMenu::Item sv(proc.savedSong.existsAsFile() ? juce::String("Save") : U8("Save\xe2\x80\xa6"));
        sv.itemID = 16; sv.shortcutKeyDescription = U8("\xe2\x8c\x98S"); m.addItem(sv);
    }
    m.addItem(12, U8("Save as\xe2\x80\xa6"));
    {
        juce::PopupMenu rm;
        rm.addSectionHeader(U8("Batuta's own copies (Music \u203a Batuta \u203a Recovery)"));
        for (int i = 0; i < (int) recs.size(); ++i) {
            const auto& r = recs[(size_t) i]; const juce::Time t(r.when);
            const bool today = t.formatted("%Y%m%d") == juce::Time::getCurrentTime().formatted("%Y%m%d");
            rm.addItem(700 + i, (r.title.isNotEmpty() ? r.title : juce::String("Untitled")) + (r.track.isNotEmpty() ? "  (" + r.track + ")" : juce::String()) + U8("  \u00b7  ") + (today ? "today " : t.formatted("%d %b ")) + t.formatted("%H:%M") + (r.sameSong ? U8("  \u00b7  this song") : juce::String()));
        }
        m.addSubMenu("Bring back a song", rm, !recs.empty());
    }
    {
        juce::PopupMenu del;   // 1.14: songs you don't want any more
        for (int i = 0; i < songFiles.size(); ++i) del.addItem(500 + i, songFiles[i].getFileNameWithoutExtension());
        m.addSubMenu("Delete a saved song", del, !songFiles.isEmpty());
    }
    m.addSectionHeader(U8("This song \xc2\xb7 ") + s8(proc.doc().song.title));
    {
        juce::PopupMenu bars; bars.addSectionHeader("Bars");   // 1.28
        bars.addItem(17, U8("Move everything later\xe2\x80\xa6 (empty bars at the start)"));
        bars.addItem(18, U8("Put empty bars in\xe2\x80\xa6 (from a bar on, everything moves later)"));
        bars.addItem(19, U8("Take bars out\xe2\x80\xa6 (what follows moves earlier)"));
        m.addSubMenu("Bars", bars);
    }
    m.addItem(5, U8("Import a MIDI file into it\xe2\x80\xa6"));
    {   // 1.42: note names as your DAW shows them
        juce::PopupMenu nn; const int mc = bt::middleCOctave();
        nn.addSectionHeader("Middle C (MIDI note 60) is called");
        for (int v = 3; v <= 5; ++v) nn.addItem(40 + v, "C" + juce::String(v) + (v == 3 ? "  (Batuta's own)" : ""), true, mc == v);
        juce::PopupMenu::Item it("Note names"); it.subMenu = std::make_unique<juce::PopupMenu>(nn); it.shortcutKeyDescription = "Middle C = C" + juce::String(mc); m.addItem(std::move(it));
    }
    m.addItem(4, U8("Rename\xe2\x80\xa6"));
    m.addSectionHeader("Send it out");
    m.addItem(15, U8("Export the score (MusicXML)\xe2\x80\xa6"));
    {
        juce::PopupMenu daw; daw.addSectionHeader("Your DAW");
        daw.addItem(6, proc.learningTempo.load() ? juce::String("Stop learning its tempo map") : juce::String("Learn its tempo map (then press play in your DAW)"));
        daw.addItem(7, U8("Learn its markers (a MIDI file)\xe2\x80\xa6"));
        daw.addItem(8, U8("Save tempo map and markers for it\xe2\x80\xa6"));
        daw.addItem(41, U8("Hit points and the tempo helper\xe2\x80\xa6"));   // 1.79
        daw.addItem(9, U8("Set it up\xe2\x80\xa6 (the steps for your DAW)"));
        m.addSubMenu("Your DAW", daw);
    }
    m.addSectionHeader("Help");
    m.addItem(11, U8("Save a report (something went wrong)\xe2\x80\xa6"));
    m.addItem(60, U8("Licence\xe2\x80\xa6"));   // 1.85
    showMenu(m, where.translated(0, 30), [this, songFiles, recs] (int r) {
        if (r == 60) { showOverlay(makeLicenceCard(*this)); return; }
        if (r >= 500 && r - 500 < songFiles.size()) { const auto f = songFiles[r - 500]; deleteOrKeep(f.getFileNameWithoutExtension(), "this saved song", [this, f] { if (!f.moveToTrash()) f.deleteFile(); toast(U8("Deleted ") + f.getFileNameWithoutExtension() + U8(" (it's in the Trash)."), 5); }); return; }
        if (r >= 700 && r - 700 < (int) recs.size()) {   // 1.69.15
            const auto f = recs[(size_t) (r - 700)].file;
            auto go = [this, f] { if (proc.bringBack(f)) { clearSelection(); showTab(current); toast(U8("Brought back. Cmd+Z doesn't undo this; your song before it is in the same list."), 6); } else toast("Couldn't read that copy.", 6); };
            askChoice(U8("Bring this song back?"), U8("It replaces the song open now (Batuta keeps a copy of that one too)."), {"Cancel", "Bring it back"}, [go] (int i) { if (i == 1) go(); });
            return;
        }
        if (r == 12) { saveSongAs(); return; }
        if (r == 16) { saveSong(); return; }
        if (r == 17 || r == 18) { askInsertBars(r == 17); return; }
        if (r == 19) { askTakeBarsOut(); return; }
        if (r >= 43 && r <= 45) { saveMiddleC(r - 40); toast("Middle C is C" + juce::String(r - 40) + U8(" now: every note name in Batuta follows (pick what your DAW shows)."), 5); repaintHeader(); if (content) content->repaint(); for (auto& v : views) if (v) v->repaint(); return; }
        if (r == 15) {   // 1.15: the whole score, every part that plays, with dynamics and articulations
            const auto dir = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Scores");
            dir.createDirectory();
            const auto f = dir.getChildFile(juce::File::createLegalFileName(s8(proc.doc().song.title)) + " - score.musicxml");
            auto write = [this, f] {
                if (f.replaceWithText(juce::String::fromUTF8(musicXml(proc.doc(), proc.arrangement()).c_str()))) {
                    if (!audit::on) f.revealToUser();
                    toast(U8("Saved ") + f.getFileName() + U8(" in Music \xe2\x80\xba Batuta \xe2\x80\xba Scores (Finder shows it). Open it in your notation software (File \xe2\x80\xba Open, or Import MusicXML)."), 10);
                } else toast("Couldn't save the score in Music > Batuta > Scores.", 6);
            };
            if (f.existsAsFile()) replaceOrCancel(f.getFileNameWithoutExtension(), "a score", write); else write();
            return;
        }
        if (r == 14) { saveSong(); return; }   // 1.84.1: a song with no file yet asks for its name
        if (false) askText("", "", [this] (const juce::String& t) {
            const auto f = songsFolder().getChildFile(t);
            juce::MemoryBlock mb; proc.getStateInformation(mb);
            if (f.replaceWithData(mb.getData(), mb.getSize())) toast(U8("Saved ") + f.getFileNameWithoutExtension() + U8(" (Music \xe2\x80\xba Batuta \xe2\x80\xba Songs): the song, the ideas, the outputs and the instruments inside Batuta. Song menu \xe2\x80\xba Open a saved song brings it back."), 9);
            else toast("Couldn't save it in Music > Batuta > Songs.", 6);
        });
        auto openSong = [this] (const juce::File& f) {
            juce::MemoryBlock mb;
            if (!f.loadFileAsData(mb) || mb.getSize() == 0) { toast("That file can't be read.", 6); return; }
            if (!proc.loadState(mb.getData(), (int) mb.getSize())) { toast(U8("That file isn't a Batuta song Batuta can read (it may be damaged). Your song is as it was."), 7); return; }   // 1.84.1
            clearSelection(); showTab(current);
            {   // 1.22: a song saved before it had a name (the button said "New song"): it takes its file's name
                const auto t0 = s8(proc.doc().song.title).trim();
                if (t0.isEmpty() || t0 == "New song") { const auto nm = f.getFileNameWithoutExtension(); proc.edit("Name the song", [nm] (Doc& d) { d.song.title = nm.toStdString(); }); }
            }
            proc.savedSong = f; proc.savedStamp = proc.docStamp();
            toast(U8("Opened ") + f.getFileNameWithoutExtension() + U8(": the song and its instruments (they open in a moment)."), 7);
        };
        if (r >= 300 && r - 300 < songFiles.size()) openSong(songFiles[r - 300]);
        if (r == 13) {
            chooser = std::make_unique<juce::FileChooser>("Open a Batuta song", songsFolder(), "*.batutasong");
            if (!audit::on) chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [openSong] (const juce::FileChooser& fc) { const auto f = fc.getResult(); if (f.existsAsFile()) openSong(f); });
        }
        if (r == 11) {   // 1.4.11: what Batuta heard and did lately, the outputs and links, and the song, in one file
            const auto dir = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Reports");
            dir.createDirectory();
            const auto f = dir.getChildFile("Batuta report " + juce::Time::getCurrentTime().formatted("%Y-%m-%d %H-%M-%S") + ".txt");
            if (f.replaceWithText(proc.report())) { if (!audit::on) f.revealToUser(); toast(U8("Report saved in Music \xe2\x80\xba Batuta \xe2\x80\xba Reports (Finder shows it). Send me that file and say what went wrong."), 10); }
            else toast("Couldn't save the report in Music > Batuta > Reports.", 6);
            return;
        }
        if (r == 1) openFileChooser();
        if (r == 5) importFileChooser();
        if (r == 10) askText("New song: its name", "New song", [this] (const juce::String& t) {
            proc.newSong(t.trim().toStdString(), true); clearSelection(); showTab(0);
            const auto& s = proc.doc().song;
            toast(U8("New song: 32 bars of ") + juce::String(s.num) + "/" + juce::String(s.den) + U8(" at ") + juce::String(juce::roundToInt(s.bpm)) + U8(" BPM, one section. Draw or record your tune and chords in Sketch (set its key in KEY); change the length and add sections in Sections. Cmd+Z goes back."), 12);
        });
        if (r >= 100 && r < 100 + (int) demoNames().size()) {
            proc.loadDemo(r - 100); clearSelection();
            const auto& s = proc.doc().song;
            toast("Demo: " + s8(demoNames()[(size_t) (r - 100)]) + U8(". In your DAW, set ") + juce::String(s.num) + "/" + juce::String(s.den) + U8(" and ") + juce::String(juce::roundToInt(s.bpm)) + U8(" BPM") + (s.tempo.empty() ? juce::String() : U8(" (or drag its tempo map in: song menu, the DAW)")) + U8(". Cmd+Z goes back to your song."), 9);
        }
        if (r == 6) learnTempo();
        if (r == 7) learnMarkersChooser();
        if (r == 41) showOverlay(makeHitPointsCard(*this));   // 1.79
        if (r == 8) saveTempoMap();
        if (r == 9) showSetup();
        if (r == 4) askText("Song name", s8(proc.doc().song.title), [this] (const juce::String& t) { proc.edit("Rename", [t] (Doc& d) { d.song.title = t.toStdString(); }); });
    });
}
void BatutaEditor::learnTempo() {
    if (proc.learningTempo.load()) {
        const int n = proc.finishLearnTempo();
        toast(n < 0 ? juce::String("Stopped. The DAW didn't play, so nothing was learned.") : "Learned the DAW's tempo map: " + juce::String(n) + (n == 1 ? " tempo change." : " tempo changes."), 6);
        return;
    }
    proc.startLearnTempo();
    toast(U8("Now press play in your DAW from the start and let it play through the tempo changes. Stop your DAW when you're done: Batuta writes the tempo map down."), 10);
}
void BatutaEditor::saveTempoMap() {
    auto dir = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta"); dir.createDirectory();
    auto f = dir.getNonexistentChildFile(juce::File::createLegalFileName(s8(proc.doc().song.title)) + " - tempo and markers", ".mid");
    const auto bytes = tempoMapMidi(proc.doc());
    if (!f.replaceWithData(bytes.data(), bytes.size())) { toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; }   // 1.84.1
    if (!audit::on) f.revealToUser();
    toast(U8("Saved ") + f.getFileName() + U8(". In your DAW, drag it onto the tracks at bar 1 and choose Import when the DAW asks about its tempo, then delete the small \"Tempo map\" track. For a new project with the markers too: File \xe2\x80\xba Open the DAW template (Song menu \xe2\x80\xba Set up your DAW)."), 14);
}
void BatutaEditor::learnMarkersChooser() {
    auto start = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    chooser = std::make_unique<juce::FileChooser>("A MIDI file with the DAW's markers", start, "*.mid;*.midi");
    if (!audit::on) chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
        const auto f = fc.getResult();
        if (!f.existsAsFile()) return;
        auto r = readMidi(f.getFullPathName().toStdString());
        int marks = 0; for (auto& m : r.markers) marks += !m.second.empty() && m.second.rfind("Key:", 0) != 0;
        if (marks == 0) { toast(U8("No markers in that file. In your DAW: File \xe2\x80\xba Export \xe2\x80\xba All Tracks as MIDI File (the markers and the tempo come with it)."), 10); return; }
        int n = 0; size_t tempos = 0;
        proc.edit("Sections from the DAW's markers", [&] (Doc& d) {
            n = sectionsFromMarkers(d, r.markers);
            if (!r.tempos.empty()) { d.song.tempo = tempoFromFile(r, d.song.bpm); tempos = d.song.tempo.size(); }
        });
        toast(juce::String(n) + " sections from the DAW's markers" + (tempos ? ", and its tempo map (" + juce::String((int) tempos) + " changes)" : juce::String()) + U8(". Cmd+Z to undo."), 7);
        showTab(2);
    });
}

void BatutaEditor::playFrom(double beat) {
    proc.cursorBeat = juce::jmax(0.0, beat);
    if (proc.hostPlaying()) { toast("The DAW is playing. Stop your DAW to play from here in Batuta."); return; }
    proc.startPreview(proc.cursorBeat);
}
void BatutaEditor::recMenu(juce::Rectangle<float> where) {
    juce::PopupMenu m; m.addSectionHeader("Your mod wheel in the next take");
    // 1.2: it draws into the curve of what you record (Expression): the lead, a second voice, a counter-line or a
    // flourish into the Melody curve; the rhythm or the bass into the Rhythm curve; both hands into both
    m.addItem(-1, U8("Drawn into the curve of what you record (Lights): the lead into the Melody curve, the rhythm into the Rhythm curve, your flourish into the Flourish curve"), false);
    m.addItem(30, U8("Where your mod wheel stops, Batuta carries on from your level (then eases into its own)"), true, proc.doc().plan.carryWheel);   // 1.74
    // 1.2: the click and the count-in (Batuta's own sound, on its track; with Logic playing, use Logic's metronome)
    const auto& pl = proc.doc().plan;
    m.addSectionHeader("Click (the DAW stopped: Batuta plays and records)");
    m.addItem(20, "Count-in: 4 beats", true, pl.countIn == 4);
    m.addItem(21, "Count-in: 2 beats", true, pl.countIn == 2);
    m.addItem(22, "No count-in", true, pl.countIn == 0);
    m.addItem(23, "Click while recording", true, pl.click);
    {   // 1.2: takes land late on your system? Batuta already takes off the sound card's round trip
        juce::PopupMenu early;
        early.addItem(28, U8("Put late takes on the beat by themselves (and learn the delay)"), true, pl.recAutoAlign);   // 1.9.1
        early.addItem(29, U8("Measure it: tap along with the song (10 taps)\xe2\x80\xa6"));   // 1.4.6
        early.addSeparator();
        bool listed = false;
        for (int ms : {0, 10, 20, 30, 50, 80, 120, 160, 200, 250, 300, 400, 500}) { early.addItem(1000 + ms, ms == 0 ? juce::String("No (as it is)") : juce::String(ms) + " ms earlier", true, pl.recEarlyMs == ms); listed |= pl.recEarlyMs == ms; }
        if (!listed) early.addItem(-2, juce::String(pl.recEarlyMs) + " ms earlier (measured)", false, true);
        m.addSubMenu("Takes land late? Move them earlier" + (pl.recEarlyMs > 0 ? " (" + juce::String(pl.recEarlyMs) + " ms)" : juce::String()), early);
    }
    showMenu(m, where, [this] (int r) {
        if (r >= 20 && r <= 22) { const int c = r == 20 ? 4 : r == 21 ? 2 : 0; proc.edit("Count-in", [c] (Doc& d) { d.plan.countIn = c; }); repaintHeader(); return; }
        if (r == 28) { proc.edit("Late takes on the beat", [] (Doc& d) { d.plan.recAutoAlign = !d.plan.recAutoAlign; }); return; }
        if (r == 30) { proc.edit("Carry on from your mod wheel", [] (Doc& d) { d.plan.carryWheel = !d.plan.carryWheel; }); return; }
        if (r == 23) { proc.edit("Click", [] (Doc& d) { d.plan.click = !d.plan.click; }); repaintHeader(); return; }
        if (r >= 1000 && r <= 1600) { const int ms = r - 1000; proc.edit("Takes earlier", [ms] (Doc& d) { d.plan.recEarlyMs = ms; }); return; }
        if (r == 29) {   // 1.4.6: Batuta plays the song from the cursor; you tap quarter notes on any key, as you'd play along
            proc.tapReset.store(true); proc.tapResultMs.store(-1); proc.tapping.store(10);
            if (!proc.hostPlaying()) proc.startPreview(proc.cursorBeat);
            toast(U8("Tap quarter notes along with what you hear, on any key: 10 taps. Batuta measures how late your playing lands and moves your takes earlier by that much."), 10);
            return;
        }
        if (r > 0) { const auto v = (LineDyn) (r - 1); proc.edit("Mod wheel in takes", [v] (Doc& d) { d.plan.recDyn = v; }); repaintHeader(); } });
}
// REC: Batuta records what you play into your sketch while Logic plays (press Play, not Record) or,
// with Logic stopped, while Batuta plays from the cursor. Click again to stop: the take goes in.
void BatutaEditor::toggleRec() {
    if (proc.captureArmed.load()) {
        proc.captureArmed.store(false);
        proc.cancelCountIn();
        if (proc.recStartedPlay && proc.previewing()) proc.stopPreview();
        proc.recStartedPlay = false;
        repaintHeader(); return;
    }
    const auto& sg = proc.doc().song;
    const juce::String where = sg.recInto >= 0 && sg.recInto < (int) sg.lines.size() ? "into " + juce::String::fromUTF8(sg.lines[(size_t) sg.recInto].name.c_str()) : (proc.doc().plan.liveTarget == 4 ? juce::String("Smart (your left hand the bass and chords, your right hand the tune)") : "split at " + noteNameLogic(proc.doc().plan.splitLive) + " (bass and chords below, the tune above)");
    proc.captureArmed.store(true);
    if (!proc.hostPlaying()) {
        double from = proc.cursorBeat >= sg.length() ? 0 : proc.cursorBeat;
        from = std::max(0.0, std::floor(from + 0.25));   // 1.9.4: recording starts on a beat, so the count-in's clicks are the beats of the grid
        const int ci = proc.doc().plan.countIn;
        if (proc.previewing()) from = proc.previewBeat();
        else if (ci > 0) proc.beginCountIn(from);   // 1.2: a count-in on the click first
        else proc.startPreview(from);
        proc.recStartedPlay = true;
        toast((ci > 0 && !proc.previewing() ? juce::String(ci) + U8(" beats of click, then recording ") : juce::String("Recording ")) + where + (sg.recReplace ? U8(", replacing") : U8(", on top")) + U8(". Your mod wheel shapes only what you record. Click REC or press Space to stop."), 8);
    } else toast(U8("Recording ") + where + U8(" while the DAW plays. Click REC again, or stop your DAW, to finish."), 7);
    repaintHeader();
}
void BatutaEditor::togglePlay() {
    if (proc.hostPlaying()) { toast("The DAW is playing: Batuta follows the DAW."); return; }
    double from = proc.cursorBeat >= proc.doc().song.length() ? 0 : proc.cursorBeat;
    if (proc.loopOn && proc.loopTo > proc.loopFrom && (from < proc.loopFrom || from >= proc.loopTo)) from = proc.loopFrom;
    if (proc.previewing()) proc.stopPreview(); else proc.startPreview(from);
    repaintHeader();
}
void BatutaEditor::doUndo() { if (proc.undo()) toast(U8("Undone.")); repaint(); }
void BatutaEditor::doRedo() { if (proc.redo()) toast(U8("Redone.")); repaint(); }

bool BatutaEditor::keyPressed(const juce::KeyPress& k0) {
    // 1.2: letters as capitals, however the system sends them (Cmd+a and Cmd+A are the same shortcut)
    const int kc = k0.getKeyCode();
    const juce::KeyPress k = kc >= 'a' && kc <= 'z' ? juce::KeyPress(kc - 'a' + 'A', k0.getModifiers(), k0.getTextCharacter()) : k0;
    {   // 1.25: Cmd+S saves, Enter goes back to bar 1: everywhere, windows open or not
        const auto m0 = k.getModifiers();
        if (m0.isCommandDown() && k.getKeyCode() == 'S') { saveSong(); return true; }
        if (k.getKeyCode() == juce::KeyPress::returnKey && !m0.isAnyModifierKeyDown()) {
            goToStart();
            if (content->overlay) content->overlay->key(k);   // a window that shows bars goes there too
            else views[(size_t) current]->key(k);              // (Sketch scrolls back to bar 1)
            return true;
        }
    }
    if (content->overlay) { if (content->overlay->key(k)) return true; if (k == juce::KeyPress::escapeKey) content->overlay->close(); return true; }
    const auto mods = k.getModifiers();
    if (mods.isCommandDown() && k.getKeyCode() == 'Z') { if (mods.isShiftDown()) doRedo(); else doUndo(); return true; }
    if (k == juce::KeyPress::escapeKey && liveFull) { setLiveFull(false); return true; }
    if (k == juce::KeyPress::escapeKey && cardMode) { closePlayerCard(); return true; }
    if (k == juce::KeyPress::escapeKey && current == 3 && camTarget.z > 1.05f) { showTab(3); return true; }
    if (k == juce::KeyPress::escapeKey) { clearSelection(); return true; }
    if (k == juce::KeyPress::spaceKey) { togglePlay(); return true; }
    if (views[(size_t) current]->key(k)) return true;
    if (k.getKeyCode() == juce::KeyPress::deleteKey || k.getKeyCode() == juce::KeyPress::backspaceKey) {   // 1.69.15: never on to the DAW
        toast(U8("Nothing is selected in Batuta: Delete did nothing (it doesn't go on to your DAW, where it could delete Batuta's track)."), 5);
        return true;
    }
    return false;
}

juce::AudioProcessorEditor* BatutaProcessor::createEditor() { return new BatutaEditor(*this); }
