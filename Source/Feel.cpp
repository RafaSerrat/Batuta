// PLAYING FEEL (from Outputs): how the whole orchestra plays (humanize, timing, balance, phrases,
// fills, the ritardando in exported MIDI) and, for one track at a time, its timing and CALIBRATE:
// where your library's mod wheel is softest and loudest, and how loud it is next to the others.
#include "Editor.h"

using namespace look;
using namespace bt;

namespace {
struct Slider { juce::Rectangle<float> r; float lo, hi; std::function<float()> get; std::function<void(float, bool)> set; };
}

class FeelCard : public Overlay {
public:
    FeelCard(BatutaEditor& e) : Overlay(e) {}

    void paint(juce::Graphics& g) override {
        hits.clear(); sliders.clear();
        card = juce::Rectangle<float>(160, 10, 960, 744).translated(moved.x, moved.y);   // 1.71.1: taller, for the sixth switch; 1.78: the seventh
        drawCard(g);
        auto& proc = ed.proc;
        const auto& d = proc.doc();
        const float L = card.getX() + 34, T = card.getY();
        // 1.70: as the other cards: a kicker, the title, what it does; gold sliders and switches
        g.setColour(juce::Colour(0xffE8B66B)); g.setFont(zetta(7, false, 0.24f)); tDrawText(g, "THE WHOLE SONG", juce::Rectangle<float>(L, T + 22, 300, 9), juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(20.0f, Weight::Semibold)); tDrawText(g, "Playing feel", juce::Rectangle<float>(L, T + 34, 400, 24), juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(12.0f)); tDrawText(g, "How the orchestra plays: timing, life, balance.", juce::Rectangle<float>(L, T + 58, 500, 16), juce::Justification::centredLeft);
        auto x = juce::Rectangle<float>(card.getRight() - 14 - 28, T + 19, 28, 28);
        chip(g, x, U8("\xe2\x9c\x95"), ChipStyle::Off, hov(x), 6, 7); hit(x, [this] { close(); }, "Close (Esc)");

        // ---- the whole orchestra
        const float CW = 420;
        float y = T + 92;
        sectionTitle(g, "The whole orchestra", {L, y, 300, 16}); y += 28;
        slider(g, {L, y, CW, 54}, "Humanize", U8("Players are never exactly together: a few ms of spread and a little life in the velocities. 0 is a machine."),
               0, 100, [&d] { return d.plan.humanize * 100; }, [this] (float v, bool undo) { ed.proc.edit("Humanize", [v] (Doc& dd) { dd.plan.humanize = v / 100; }, undo); },
               [] (float v) { return juce::String(juce::roundToInt(v)) + "%"; });
        y += 74;
        slider(g, {L, y, CW, 54}, "Timing, every track", U8("Everything a little early (\xe2\x88\x92) or late (+), on top of each track's own timing. Exported MIDI is shifted too."),
               -100, 100, [&d] { return (float) d.plan.timingMs; }, [this] (float v, bool undo) { ed.proc.edit("Timing", [v] (Doc& dd) { dd.plan.timingMs = juce::roundToInt(v); }, undo); },
               [] (float v) { return msText(juce::roundToInt(v)); });
        y += 70;
        // 1.24: a short line that fits, the whole explanation on hover (before: one long line, cut off)
        struct T2 { const char* name; const char* says; const char* tip; bool Plan::* f; };
        static const T2 toggles[] = {
            {"Balance the families", "Brass a little softer, woodwinds a little louder", "Brass a touch softer, woodwinds a touch louder, so nobody covers the others", &Plan::autoBalance},
            {"Phrases breathe", "Each phrase leans toward its highest note", "Each phrase of the tune leans toward its highest note and relaxes after it", &Plan::phrases},
            {"Fills into big sections", "A swell, roll or harp glissando into a bigger section", "A cymbal swell, a timpani roll or a harp glissando into a much bigger section, on players who are free", &Plan::fills},
            {"Ritardando in exported MIDI", "The exported MIDI slows over the last two bars", "The exported MIDI slows a little over the last two bars, like a conductor would", &Plan::ritExport},
            {"Keep my chord rhythm", "Short notes in your chords: the harmony keeps them", "Your chord line moves in short notes (staccato, pizzicato): the harmony plays your rhythm, not the idea's figure", &Plan::yourRhythm},
            {"Rest where I rest", "Lift your hands a beat or more: the harmony rests too", "Where you lift your hands for a beat or more (no chord, pad or bass note held), the harmony, pads and bass rest too, even in an arpeggio or a pulse. Your tune and the percussion keep playing. Sections where you played no chords are not touched.", &Plan::restWhereIRest}};
        for (auto& t : toggles) {
            auto r = juce::Rectangle<float>(L, y, CW, 46);
            const bool on = d.plan.*(t.f);
            g.setColour(juce::Colours::black.withAlpha(hov(r) ? 0.3f : 0.2f)); g.fillRoundedRectangle(r, 7);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.1f)); g.drawRoundedRectangle(r.reduced(0.5f), 7, 1);
            g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, U8(t.name), juce::Rectangle<float>(r.getX() + 14, r.getY() + 7, CW - 80, 16), juce::Justification::centredLeft, true);
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, U8(t.says), juce::Rectangle<float>(r.getX() + 14, r.getY() + 24, CW - 74, 14), juce::Justification::centredLeft, true);
            auto sw = juce::Rectangle<float>(r.getRight() - 46, r.getCentreY() - 8, 30, 16);
            goldSwitch(g, sw, on);
            auto f = t.f;
            hit(r, [this, f] { ed.proc.edit("Playing feel", [f] (Doc& dd) { dd.plan.*f = !(dd.plan.*f); }); }, U8(t.tip));
            y += 51;
        }
        {   // 1.77.1: Batuta's chords under a tune you play alone, on or off
            auto r = juce::Rectangle<float>(L, y, CW, 46);
            const bool on = d.song.tuneChords;
            g.setColour(juce::Colours::black.withAlpha(hov(r) ? 0.3f : 0.2f)); g.fillRoundedRectangle(r, 7);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.1f)); g.drawRoundedRectangle(r.reduced(0.5f), 7, 1);
            g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "Chords for a tune alone", juce::Rectangle<float>(r.getX() + 14, r.getY() + 7, CW - 80, 16), juce::Justification::centredLeft, true);
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, on ? U8("Batuta suggests chords where you play only a tune") : U8("Off: only what you played (no chords of Batutaâs)"), juce::Rectangle<float>(r.getX() + 14, r.getY() + 24, CW - 74, 14), juce::Justification::centredLeft, true);
            goldSwitch(g, juce::Rectangle<float>(r.getRight() - 46, r.getCentreY() - 8, 30, 16), on);
            hit(r, [this] { ed.proc.edit("Chords for a tune alone", [] (Doc& dd) { dd.song.tuneChords = !dd.song.tuneChords; analyse(dd.song); }); },
                U8("On: where you play only a tune (no chords or bass of yours), Batuta finds chords for it and the harmony plays them. Off: the harmony plays only chords you played or named; under a tune alone only the tune plays."));
            y += 51;
        }
        {   // you write legato early (woodwinds, brass, strings): Batuta keeps your timing and reads the note as the next idea's
            auto r = juce::Rectangle<float>(L, y, CW, 72);
            g.setColour(juce::Colours::black.withAlpha(0.2f)); g.fillRoundedRectangle(r, 7);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.1f)); g.drawRoundedRectangle(r.reduced(0.5f), 7, 1);
            g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "I write legato notes early", juce::Rectangle<float>(r.getX() + 14, r.getY() + 7, CW - 28, 16), juce::Justification::centredLeft, true);
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, U8("Winds, brass, strings: kept where you wrote them"), juce::Rectangle<float>(r.getX() + 14, r.getY() + 24, CW - 28, 14), juce::Justification::centredLeft, true);
            const char* nm[3] = {"Off", "Up to a 16th", "Up to an 8th"};
            const double val[3] = {0.0, 0.25, 0.5};
            float xx = r.getX() + 14;
            for (int i = 0; i < 3; ++i) {
                auto c = juce::Rectangle<float>(xx, r.getY() + 43, textWidth(ui(12.0f, Weight::Semibold), nm[i]) + 24, 22); xx += c.getWidth() + 6;
                const bool on = std::abs(d.plan.earlyLegato - val[i]) < 1e-6;
                chip(g, c, nm[i], on ? ChipStyle::On : ChipStyle::Off, hov(c), 6, 7);
                const double v = val[i];
                hit(c, [this, v] { ed.proc.edit("Legato written early", [v] (Doc& dd) { dd.plan.earlyLegato = v; }); },
                    i == 0 ? "Batuta sends legato notes early itself, by the library's timing (Backstage)" : "Your legato notes are already early: Batuta doesn't move them; one that early before an idea change belongs to the new idea");
            }
            y += 78;
        }

        // ---- one track
        const float R = L + CW + 50, RW = card.getRight() - 34 - R;
        y = T + 92;
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.08f)); g.fillRect(R - 25, T + 92, 1.0f, card.getBottom() - 24 - (T + 92));
        const int o = ed.selectedOutput;
        const auto& out = outputAt(d, o);
        const ArtMap* m = proc.map(out.mapId);
        sectionTitle(g, "One library", {R, y, 200, 16});
        auto prev = juce::Rectangle<float>(R + RW - 200, y - 6, 28, 26), next = juce::Rectangle<float>(R + RW - 28, y - 6, 28, 26);
        chip(g, prev, U8("\xe2\x80\xb9"), ChipStyle::Off, hov(prev), 6, 7); chip(g, next, U8("\xe2\x80\xba"), ChipStyle::Off, hov(next), 6, 7);
        hit(prev, [this] { ed.selectedOutput = (ed.selectedOutput + kParts - 1) % kParts; });
        hit(next, [this] { ed.selectedOutput = (ed.selectedOutput + 1) % kParts; });
        dot(g, {R + RW - 160, y + 7}, 4, partColour(out.part), 0.6f);
        label(g, s8(out.track), {R + RW - 150, y - 6, 118, 26}, 12, text, juce::Justification::centredLeft, Weight::Semibold);
        y += 26;
        label(g, m ? s8(m->company) + U8(" \xc2\xb7 ") + s8(m->library) : juce::String("Plain notes (no library map)"), {R, y, RW, 18}, 10.5f, juce::Colour(0xff8C7E72));
        y += 26;
        const int libMs = m ? m->trackMs : 0;
        slider(g, {R, y, RW, 54}, "Timing of this track", out.timingSet ? U8("Yours. The library's own: ") + msText(libMs) : U8("The library's own timing. Drag to change it for this track."),
               -250, 100, [&out, libMs] { return (float) (out.timingSet ? out.timingMs : libMs); },
               [this, o] (float v, bool undo) { ed.proc.edit("Track timing", [o, v] (Doc& dd) { outputAt(dd, o).timingSet = true; outputAt(dd, o).timingMs = juce::roundToInt(v); }, undo); },
               [] (float v) { return msText(juce::roundToInt(v)); });
        if (out.timingSet) {
            auto rs = juce::Rectangle<float>(R + RW - 130, y + 34, 130, 20);   // 1.72.8: beside "Yours…", under the slider (it sat on the ms value)
            chip(g, rs, "Use the library's", ChipStyle::Ghost, hov(rs), 6, 6.5f);
            hit(rs, [this, o] { ed.proc.edit("Track timing", [o] (Doc& dd) { outputAt(dd, o).timingSet = false; }); });
        }
        y += 80;
        // CALIBRATE
        sectionTitle(g, "Calibrate by ear", {R, y, 300, 16});
        if (out.calSet) {
            auto rs = juce::Rectangle<float>(R + RW - 130, y - 4, 130, 20);
            chip(g, rs, "Use the library's", ChipStyle::Ghost, hov(rs), 6, 6.5f);
            hit(rs, [this, o] { ed.proc.edit("Calibrate", [o] (Doc& dd) { outputAt(dd, o).calSet = false; }); });
        }
        y += 20;
        bodyText(g, U8("Press \xe2\x96\xb6 and listen (the DAW stopped). Softest: the lowest mod wheel where it still sounds like a real pianissimo. Loudest: where it's a full fortissimo without blasting."), {R, y, RW, 46}, 11);
        y += 52;
        const int lo = out.calSet ? out.ccLow : m ? m->ccLow : 0, hi = out.calSet ? out.ccHigh : m ? m->ccHigh : 127;
        const float tr = out.calSet ? out.trim : m ? m->trim : 0.0f;
        auto calEdit = [this, o, m] (bool undo, std::function<void(Output&)> f) {
            const int l0 = m ? m->ccLow : 0, h0 = m ? m->ccHigh : 127; const float t0 = m ? m->trim : 0.0f;
            ed.proc.edit("Calibrate", [o, f, l0, h0, t0] (Doc& dd) {
                auto& x = outputAt(dd, o);
                if (!x.calSet) { x.calSet = true; x.ccLow = l0; x.ccHigh = h0; x.trim = t0; }
                f(x);
                x.ccLow = std::clamp(x.ccLow, 0, 100); x.ccHigh = std::clamp(x.ccHigh, x.ccLow + 10, 127);
            }, undo);
        };
        const float SW = RW - 70;
        slider(g, {R, y, SW, 44}, "Softest", {}, 0, 100, [lo] { return (float) lo; },
               [calEdit] (float v, bool undo) { calEdit(undo, [v] (Output& x) { x.ccLow = juce::roundToInt(v); }); }, [] (float v) { return "CC1 " + juce::String(juce::roundToInt(v)); });
        playButton(g, {R + SW + 10, y + 14, 60, 26}, o, lo);
        y += 62;
        slider(g, {R, y, SW, 44}, "Loudest", {}, 40, 127, [hi] { return (float) hi; },
               [calEdit] (float v, bool undo) { calEdit(undo, [v] (Output& x) { x.ccHigh = juce::roundToInt(v); }); }, [] (float v) { return "CC1 " + juce::String(juce::roundToInt(v)); });
        playButton(g, {R + SW + 10, y + 14, 60, 26}, o, hi);
        y += 62;
        slider(g, {R, y, RW, 54}, "Next to the others", U8("Your library sounds louder (+) or softer (\xe2\x88\x92) than the rest at the same marking: Batuta evens it out."),
               -30, 30, [tr] { return tr * 100; }, [calEdit] (float v, bool undo) { calEdit(undo, [v] (Output& x) { x.trim = v / 100; }); },
               [] (float v) { const int k = juce::roundToInt(v); return k == 0 ? juce::String("even") : (k > 0 ? "+" : U8("\xe2\x88\x92")) + juce::String(std::abs(k)); });
        y += 76;
        bodyText(g, U8("Timing and calibration are for this track only."), {R, y, RW, 36}, 10.5f, juce::Colour(0xff8C7E72));
    }

    void mouseDown(const juce::MouseEvent& e) override {
        for (size_t i = 0; i < sliders.size(); ++i)
            if (sliders[i].r.expanded(0, 8).contains(e.position)) { active = (int) i; setFrom(e.position, true); return; }
        active = -1;
        overlayDown(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (active >= 0) { setFrom(e.position, false); return; } overlayDrag(e); }
    void mouseUp(const juce::MouseEvent& e) override { active = -1; Overlay::mouseUp(e); }
    bool busyAt(juce::Point<float> p) const override { for (auto& s : sliders) if (s.r.expanded(0, 8).contains(p)) return true; return false; }

private:
    std::vector<Slider> sliders;
    int active = -1;
    static juce::String msText(int ms) { return ms == 0 ? juce::String("on time") : (ms < 0 ? U8("\xe2\x88\x92") : juce::String("+")) + juce::String(std::abs(ms)) + " ms"; }
    void setFrom(juce::Point<float> p, bool undo) {
        if (active < 0 || active >= (int) sliders.size()) return;
        auto& s = sliders[(size_t) active];
        const float t = juce::jlimit(0.0f, 1.0f, (p.x - s.r.getX()) / std::max(1.0f, s.r.getWidth()));
        s.set(s.lo + (s.hi - s.lo) * t, undo);
        repaint();
    }
    // a caption and value above, the bar (its track is what you drag), the explanation under it
    void slider(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, const juce::String& says, float lo, float hi,
                std::function<float()> get, std::function<void(float, bool)> set, std::function<juce::String(float)> fmt) {
        const float v = get();
        // 1.70: as the sliders of Lights: the name and its value, a dark slot, a gold fill and a gold handle
        g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(10.5f)); tDrawText(g, name, juce::Rectangle<float>(r.getX(), r.getY(), r.getWidth() * 0.6f, 13), juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffE8B66B)); g.setFont(mono(9.5f)); tDrawText(g, fmt(v), juce::Rectangle<float>(r.getX() + r.getWidth() * 0.5f, r.getY(), r.getWidth() * 0.5f, 13), juce::Justification::centredRight);
        auto bar = juce::Rectangle<float>(r.getX(), r.getY() + 22, r.getWidth(), 6);
        g.setColour(juce::Colour(7, 4, 3)); g.fillRoundedRectangle(bar, 3);
        const float t = juce::jlimit(0.0f, 1.0f, (v - lo) / std::max(1e-6f, hi - lo));
        const float zero = lo < 0 && hi > 0 ? (0 - lo) / (hi - lo) : 0;
        const float a = std::min(zero, t), z = std::max(zero, t);
        if (z - a > 0.001f) { juce::ColourGradient gr(juce::Colour(154, 107, 44), bar.getX(), 0, juce::Colour(244, 214, 154), bar.getRight(), 0, false); g.setGradientFill(gr); g.fillRoundedRectangle(bar.getX() + 1 + (bar.getWidth() - 2) * a, bar.getY() + 1.5f, std::max(2.0f, (bar.getWidth() - 2) * (z - a)), 3, 1.5f); }
        if (zero > 0) { g.setColour(juce::Colour(0xff8C7E72)); g.fillRect(bar.getX() + bar.getWidth() * zero - 0.5f, bar.getY() - 3, 1.0f, 12.0f); }
        auto th = juce::Rectangle<float>(bar.getX() + bar.getWidth() * t - 6, bar.getY() - 7, 12, 20);
        th.setX(juce::jlimit(bar.getX() - 1, bar.getRight() - 11, th.getX()));
        { juce::ColourGradient gr(juce::Colour(251, 231, 189), 0, th.getY(), juce::Colour(169, 119, 47), 0, th.getBottom(), false); g.setGradientFill(gr); g.fillRoundedRectangle(th, 3); }
        if (says.isNotEmpty()) bodyText(g, says, {r.getX(), r.getY() + 36, r.getWidth(), 30}, 10, juce::Colour(0xff8C7E72));
        sliders.push_back({bar, lo, hi, std::move(get), std::move(set)});
    }
    static void goldSwitch(juce::Graphics& g, juce::Rectangle<float> sw, bool on) {   // as in Lights
        if (on) { juce::ColourGradient gr(juce::Colour(225, 182, 110), 0, sw.getY(), juce::Colour(169, 119, 47), 0, sw.getBottom(), false); g.setGradientFill(gr); g.fillRoundedRectangle(sw, 8);
                  g.setColour(juce::Colour(251, 231, 189)); g.fillEllipse(sw.getRight() - 14, sw.getY() + 2, 12, 12); }
        else { g.setColour(juce::Colour(7, 4, 3)); g.fillRoundedRectangle(sw, 8); g.setColour(juce::Colour(90, 76, 66)); g.fillEllipse(sw.getX() + 2, sw.getY() + 2, 12, 12); }
    }
    void playButton(juce::Graphics& g, juce::Rectangle<float> r, int o, int cc) {
        chip(g, r, U8("\xe2\x96\xb6 Play"), ChipStyle::Off, hov(r), 6, 7.5f);
        hit(r, [this, o, cc] { juce::String msg; ed.proc.testLevel(o, cc, msg); ed.toast(msg, 4); });
    }
};

std::unique_ptr<Overlay> makeFeelCard(BatutaEditor& e) { return std::make_unique<FeelCard>(e); }
