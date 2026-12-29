// Batuta 1.1: the REHARMONIZE and VARIATIONS cards (Sketch, the bars you picked).
#include "Editor.h"

using namespace bt;
using namespace look;

namespace {
// a small piano roll of a tune: notes from beat 0 over `beats`
void miniRoll(juce::Graphics& g, juce::Rectangle<float> r, const std::vector<SNote>& notes, double beats, juce::Colour c, double barLen = 4) {
    g.setColour(juce::Colour(0xff21170D)); g.fillRoundedRectangle(r, 4);
    g.setColour(line); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1);
    if (notes.empty() || beats <= 0) return;
    int lo = 127, hi = 0; for (auto& n : notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
    lo -= 2; hi += 2;
    const float rowH = std::min(6.0f, (r.getHeight() - 8) / (float) std::max(1, hi - lo + 1));
    const float top = r.getCentreY() - rowH * (hi - lo + 1) / 2;
    for (double b = barLen; b < beats - 1e-6; b += barLen) { g.setColour(line); g.fillRect((float) (r.getX() + r.getWidth() * b / beats), r.getY() + 3, 1.0f, r.getHeight() - 6); }
    g.saveState(); g.reduceClipRegion(r.reduced(2).toNearestInt());   // 1.72.6: a note held past the bars stays in its box
    g.setColour(c);
    for (auto& n : notes) {
        const float x = r.getX() + 4 + (float) ((r.getWidth() - 8) * n.start / beats), w = std::max(2.0f, (float) ((r.getWidth() - 8) * n.len / beats) - 1);
        g.fillRoundedRectangle(x, top + (hi - n.pitch) * rowH, w, std::max(2.0f, rowH - 1), 1.5);
    }
    g.restoreState();
}
std::vector<SNote> tuneOf(const Song& s, int a, int b) {
    std::vector<SNote> m;
    const double t0 = s.barStart(a), t1 = s.barStart(b);
    for (auto& l : s.lines) if (l.on && l.role == LineRole::Melody) for (auto& n : l.notes) if (n.start >= t0 - 1e-6 && n.start < t1 - 1e-6) { SNote x = n; x.start -= t0; m.push_back(x); }
    return m;
}
}

// ================================================================ REHARMONIZE
class ReharmCard : public Overlay {
public:
    ReharmCard(BatutaEditor& e, int a, int b) : Overlay(e), from(a), to(b) { card = {170, 56, 940, 680}; refresh(); }
    ~ReharmCard() override { ed.proc.stopAudition(); }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        const auto& d = ed.proc.doc();
        const float L = card.getX() + 34, T = card.getY(), W = card.getWidth() - 68;
        const auto mine = currentChords(d.song, from, to);
        juce::String yours; for (auto& n : mine.names) yours << s8(n) << "  ";
        cardHead(g, (to - from == 1 ? "Bar " + juce::String(from + 1) : "Bars " + juce::String(from + 1) + U8("\xe2\x80\x93") + juce::String(to)), "Reharmonize", U8("Your chords: ") + yours.trim());
        // the moods
        float mx = L;
        for (int m = 0; m < kFirstFilmMood; ++m) {
            const juce::String n = moodName((Mood) m);
            auto r = juce::Rectangle<float>(mx, T + 90, textWidth(ui(12.0f, Weight::Semibold), n) + 28, 28);
            chip(g, r, n, m == mood ? ChipStyle::On : ChipStyle::Off, hov(r), 6, 8.5f);
            hit(r, [this, m] { mood = m; refresh(); });
            mx += r.getWidth() + 8;
        }
        {   // 1.72: the film score's feelings: chord moves film composers use, in your key, where your tune fits them
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f, Weight::Semibold));
            tDrawText(g, "FILM SCORE", juce::Rectangle<float>(L, T + 126, 80, 26), juce::Justification::centredLeft);
            float fx = L + 84;
            for (int m = kFirstFilmMood; m < (int) Mood::Count; ++m) {
                const juce::String n = moodName((Mood) m);
                auto r = juce::Rectangle<float>(fx, T + 126, textWidth(ui(11.0f, Weight::Semibold), n) + 22, 26);
                chip(g, r, n, m == mood ? ChipStyle::On : ChipStyle::Off, hov(r), 6, 8.0f);
                hit(r, [this, m] { mood = m; refresh(); }, juce::String(moodName((Mood) m)) + ": " + moodSays((Mood) m) + U8(". Film-score chord moves in your key, where your tune fits them (they may change how long the chords last)"));
                fx += r.getWidth() + 6;
            }
        }
        // the options: yours first, then Batuta's
        const bool film = mood >= kFirstFilmMood;
        float y = T + 168;
        auto row = [&] (int idx, const ReharmOption& o, const juce::String& tag) {
            auto r = juce::Rectangle<float>(L, y, W, 50);
            const bool sel = idx == chosen;
            optionBox(g, r, sel);
            const float tagW = film ? 236.0f : 120.0f;   // 1.72: a film move's name, and what it feels like under it
            if (film && idx >= 0 && !o.says.empty()) {
                g.setColour(text); g.setFont(ui(12.5f, Weight::Semibold)); tDrawText(g, tag, juce::Rectangle<float>(r.getX() + 14, r.getY() + 7, tagW - 18, 18), juce::Justification::centredLeft, true);
                g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f)); tDrawText(g, s8(o.says), juce::Rectangle<float>(r.getX() + 14, r.getY() + 25, tagW - 18, 16), juce::Justification::centredLeft, true);
            } else { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(12.0f)); tDrawText(g, tag, r.withWidth(tagW).withTrimmedLeft(14), juce::Justification::centredLeft, true); }
            const int n = (int) o.names.size();
            const float cw = std::min(120.0f, (W - tagW - 80) / (float) std::max(1, n));
            for (int i = 0; i < n; ++i) {
                bool changed = idx >= 0 && i < (int) mine.chords.size() && o.chords[(size_t) i] != mine.chords[(size_t) i];
                if (idx >= 0 && !o.ends.empty()) { const ChordSpan* was = d.song.chordAt(o.starts[(size_t) i] + 1e-3); changed = !(was && was->chord == o.chords[(size_t) i]); }
                g.setColour(changed ? text : muted); g.setFont(ui(cw < 70 ? 12.0f : 15.0f, changed ? Weight::Semibold : Weight::Regular));
                tDrawText(g, s8(o.names[(size_t) i]), juce::Rectangle<float>(r.getX() + tagW + 8 + i * cw, r.getY(), cw - 6, r.getHeight()), juce::Justification::centredLeft, true);
            }
            auto pl = juce::Rectangle<float>(r.getRight() - 44, r.getY() + 11, 30, 28);
            const bool hearing = ed.proc.auditioning() && heard == idx;
            chip(g, pl, hearing ? U8("\xe2\x96\xa0") : U8("\xe2\x96\xb6"), hearing ? ChipStyle::On : ChipStyle::Off, hov(pl), 6, 9);
            hit(pl, [this, idx] { hear(idx); }, "Hear these bars with these chords (the DAW stopped)");
            hit(r.withTrimmedRight(56), [this, idx] { chosen = idx; });
            y += 58;
        };
        row(-1, mine, "Your chords");
        if (options.empty()) { bodyText(g, film ? U8("None of these moves fit your tune here (its notes would clash). Try another feeling, or more bars.") : U8("No chords of this kind fit your tune here. Try another mood, or more bars."), {L + 14, y + 6, W, 30}, 13); y += 44; }
        for (int i = 0; i < (int) options.size(); ++i) row(i, options[(size_t) i], film ? s8(options[(size_t) i].label) : s8(options[(size_t) i].label) + U8("  \xc2\xb7  ") + juce::String(options[(size_t) i].changed) + " new");
        // the tune, to see what the chords go under
        const auto tune = tuneOf(d.song, from, to);
        auto tr = juce::Rectangle<float>(L, card.getBottom() - 150, W * 0.62f, 86);
        sectionTitle(g, "Your tune", tr.translated(0, -20).withHeight(15));
        miniRoll(g, tr, tune, d.song.barStart(to) - d.song.barStart(from), midi, d.song.barLen(from));
        bodyText(g, film ? U8("Every move keeps your tune: its notes stay chord tones or good colours. A move can change how long the chords last (drag them on the Podium after). The orchestra follows. One undo (Cmd+Z) goes back.")
                         : U8("Every option keeps your tune: its notes stay chord tones or good passing notes. The orchestra follows the chords you choose. One undo (Cmd+Z) goes back."), {tr.getRight() + 20, tr.getY(), W - tr.getWidth() - 20, 86}, 12);
        auto back = juce::Rectangle<float>(card.getRight() - 34 - 320, card.getBottom() - 50, 154, 32);
        auto use = juce::Rectangle<float>(card.getRight() - 34 - 158, card.getBottom() - 50, 158, 32);
        chip(g, back, "Back to my chords", ChipStyle::Off, hov(back), 6, 8.5f); hit(back, [this] { close(); });
        const bool can = chosen >= 0 && chosen < (int) options.size();
        chip(g, use, "Use these chords", can ? ChipStyle::On : ChipStyle::Off, hov(use), 6, 8.5f);
        if (can) hit(use, [this] {
            const auto o = options[(size_t) chosen];
            ed.proc.stopAudition();
            const int f0 = from, t0 = to; auto& E = ed;
            close();   // 1.72.6: first, so the window goes whatever the edit does
            E.proc.edit("Reharmonize", [o] (Doc& dd) { const auto before = dd.song.chords; applyReharm(dd.song, o); if (!o.starts.empty()) fitEditsToChords(dd.plan, dd.song, before, o.starts.front(), dd.song.barStart(dd.song.bars)); });   // 1.84.5: your close-up bars too
            E.toast((t0 - f0 == 1 ? U8("New chords in bar ") + juce::String(f0 + 1) : U8("New chords in bars ") + juce::String(f0 + 1) + U8("\xe2\x80\x93") + juce::String(t0)) + U8(": the orchestra follows them. Cmd+Z to undo."), 6);
        });
    }
    bool key(const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { close(); return true; } return false; }
    void setMoodForShot(int m) { mood = m; refresh(); }
private:
    int from, to, mood = 0, chosen = 0, heard = -2;
    std::vector<ReharmOption> options;
    // 1.84.4, your rule: the suggestions listen to the melody: your tune line, else the instrument you marked Melody, else the
    // top of the chords you hold (the melody on top of your piano part)
    void refresh() {
        const auto& d = ed.proc.doc();
        Song sx = d.song;
        bool tune = false; for (auto& l : sx.lines) if (l.on && l.role == LineRole::Melody && !l.notes.empty()) tune = true;
        if (!tune) {
            Line g; g.name = "the melody"; g.role = LineRole::Melody; g.on = true;
            for (auto& n : melodyGuide(d, ed.proc.arrangement())) g.notes.push_back(n);
            if (g.notes.empty()) {
                std::vector<SNote> held; for (auto& l : sx.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Pad)) held.insert(held.end(), l.notes.begin(), l.notes.end());
                for (auto& n : held) { int hi = -1, cnt = 0; const double t = n.start + 0.02; for (auto& m : held) if (m.start <= t && m.start + m.len > t) { hi = std::max(hi, m.pitch); ++cnt; } if (cnt >= 3 && n.pitch == hi) g.notes.push_back(n); }
            }
            if (!g.notes.empty()) sx.lines.push_back(g);
        }
        options = reharmonize(sx, from, to, (Mood) mood, 4); chosen = options.empty() ? -1 : 0; repaint();
    }
    void hear(int idx) {
        auto& p = ed.proc;
        if (p.auditioning() && heard == idx) { p.stopAudition(); heard = -2; return; }
        if (p.hostPlaying()) { ed.toast("Stop your DAW first, then listen."); return; }
        Doc draft = p.doc();
        if (idx >= 0 && idx < (int) options.size()) applyReharm(draft.song, options[(size_t) idx]);
        p.auditionDoc(draft, -1, draft.song.barStart(from), draft.song.barStart(to), true);
        heard = idx; chosen = idx;
    }
};

// ================================================================ VARIATIONS
class VariationsCard : public Overlay {
public:
    VariationsCard(BatutaEditor& e, int a, int b) : Overlay(e), from(a), to(b) { card = {120, 40, 1040, 720}; }
    ~VariationsCard() override { ed.proc.stopAudition(); }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        const auto& d = ed.proc.doc();
        const float L = card.getX() + 34, T = card.getY(), W = card.getWidth() - 68;
        const int si = sectionAt(d.plan, from);
        cardHead(g, "Your tune " + (to - from == 1 ? U8("\xc2\xb7 bar ") + juce::String(from + 1) : U8("\xc2\xb7 bars ") + juce::String(from + 1) + U8("\xe2\x80\x93") + juce::String(to)) + (si >= 0 ? U8(" \xc2\xb7 ") + s8(d.plan.sections[(size_t) si].name) : juce::String()),
                 "Variations of your tune", "Film composers reuse a theme across a score in many shapes. Pick one, hear it, and choose where it goes.");
        const double beats = d.song.barStart(to) - d.song.barStart(from);
        const float tw = (W - 16) / 2, th = 116;
        for (int v = 0; v < (int) Variation::Count; ++v) {
            auto r = juce::Rectangle<float>(L + (v % 2) * (tw + 16), T + 104 + (v / 2) * (th + 12), tw, th);
            const bool sel = v == chosen;
            optionBox(g, r, sel);
            g.setColour(text); g.setFont(ui(15.0f, Weight::Semibold)); tDrawText(g, variationName((Variation) v), juce::Rectangle<float>(r.getX() + 14, r.getY() + 8, 260, 20), juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(12.0f)); tDrawText(g, variationSays((Variation) v), juce::Rectangle<float>(r.getX() + 14, r.getY() + 28, tw - 70, 16), juce::Justification::centredLeft, true);
            const auto notes = varyMelody(d.song, from, to, (Variation) v);
            const double len = v == (int) Variation::Augmented ? beats * 2 : v == (int) Variation::Waltz ? beats * 0.75 : beats;
            miniRoll(g, {r.getX() + 12, r.getY() + 50, tw - 24, th - 60}, notes, len, midi, v == (int) Variation::Waltz ? 3 : 4);
            auto pl = juce::Rectangle<float>(r.getRight() - 44, r.getY() + 10, 30, 28);
            const bool hearing = ed.proc.auditioning() && heard == v;
            chip(g, pl, hearing ? U8("\xe2\x96\xa0") : U8("\xe2\x96\xb6"), hearing ? ChipStyle::On : ChipStyle::Off, hov(pl), 6, 9);
            hit(pl, [this, v] { hear(v); }, "Hear it with the orchestra (the DAW stopped)");
            hit(r.withTrimmedRight(56), [this, v] { chosen = v; if (!variationKeepsLength((Variation) chosen)) target = -1; });
        }
        // where it goes
        const bool own = !variationKeepsLength((Variation) chosen);
        const juce::String where = target < 0 || own || d.plan.sections.empty() ? juce::String("a new section at the end") : s8(d.plan.sections[(size_t) juce::jlimit(0, (int) d.plan.sections.size() - 1, target)].name);
        auto wr = juce::Rectangle<float>(L, card.getBottom() - 50, 330, 32);
        chip(g, wr, "Put it in: " + where + U8(" \xe2\x96\xbe"), ChipStyle::Off, hov(wr), 6, 8.5f);
        hit(wr, [this, wr, own] {
            juce::PopupMenu m;
            m.addItem(1, "A new section at the end (bars of its own)", true, target < 0);
            if (!own) { m.addSeparator(); m.addSectionHeader("Replace the tune of a section"); const auto& pl = ed.proc.doc().plan; for (size_t i = 0; i < pl.sections.size(); ++i) m.addItem(10 + (int) i, s8(pl.sections[i].name), true, target == (int) i); }
            else m.addItem(2, "(waltz and augmented need bars of their own)", false);
            ed.showMenu(m, wr.translated(0, -4), [this] (int r) { if (r == 1) target = -1; if (r >= 10) target = r - 10; repaint(); });
        });
        bodyText(g, own ? U8("This one makes new bars at the end: a copy of these bars, its chords stretched to fit.") : U8("Into a section: its tune is replaced (looped to fit), in that section's key and octave."), {wr.getRight() + 16, wr.getY() - 2, 360, 36}, 10.5f, juce::Colour(0xff8C7E72));
        auto use = juce::Rectangle<float>(card.getRight() - 34 - 170, card.getBottom() - 50, 170, 32);
        chip(g, use, "Use this variation", ChipStyle::On, hov(use), 6, 8.5f);
        hit(use, [this] {
            ed.proc.stopAudition();
            int si = -1; const int t = target; const auto v = (Variation) chosen; const int a = from, b = to;
            ed.proc.edit(juce::String("Variation: ") + variationName(v), [&si, t, v, a, b] (Doc& dd) { si = applyVariation(dd, a, b, v, t); });
            const auto& pl = ed.proc.doc().plan;
            if (si >= 0 && si < (int) pl.sections.size()) {
                ed.toast(juce::String(variationName(v)) + " variation in " + s8(pl.sections[(size_t) si].name) + U8(". Cmd+Z to undo."), 6);
                ed.select(pl.sections[(size_t) si].startBar, pl.sections[(size_t) si].endBar);
            } else ed.toast("There's no tune (a Lead line) in these bars to vary.", 5);
            close();
        });
    }
    bool key(const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { close(); return true; } return false; }
private:
    int from, to, chosen = 0, target = -1, heard = -1;
    void hear(int v) {
        auto& p = ed.proc;
        if (p.auditioning() && heard == v) { p.stopAudition(); heard = -1; return; }
        if (p.hostPlaying()) { ed.toast("Stop your DAW first, then listen."); return; }
        Doc draft = p.doc();
        const int si = applyVariation(draft, from, to, (Variation) v, -1);
        if (si < 0) { ed.toast("There's no tune (a Lead line) in these bars to vary.", 5); return; }
        const auto& sec = draft.plan.sections[(size_t) si];
        p.auditionDoc(draft, -1, draft.song.barStart(sec.startBar), draft.song.barStart(sec.endBar), true);
        heard = v; chosen = v;
    }
};

std::unique_ptr<Overlay> makeReharmCard(BatutaEditor& e, int a, int b) { return std::make_unique<ReharmCard>(e, std::max(0, a), std::max(a + 1, b)); }
std::unique_ptr<Overlay> makeReharmCardMood(BatutaEditor& e, int a, int b, int mood) { auto c = std::make_unique<ReharmCard>(e, std::max(0, a), std::max(a + 1, b)); c->setMoodForShot(mood); return c; }   // 1.72: the screenshots
std::unique_ptr<Overlay> makeVariationsCard(BatutaEditor& e, int a, int b) { return std::make_unique<VariationsCard>(e, std::max(0, a), std::max(a + 1, b)); }
