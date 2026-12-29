// 7 · Mixer (1.2): your song's ideas, in the order they play (the LIVE idea last), each with four
// faders in dB: Rhythm, Lead, Pianos, Percussion. Click an idea's name: its 27 tracks to fine-tune,
// and its short notes against the rest. Volume only: Batuta sends the instrument's volume (CC7). Velocity,
// the mod wheel (CC1) and expression (CC11) never change.
#include "Editor.h"
#include <algorithm>
#include <map>

using namespace look;
using namespace bt;

namespace {
const char* kGroupNames[4] = {"RHYT", "LEAD", "PIAN", "PERC"};   // 1.70: four letters each
// 1.70.1: each group's colour: a dot by its name in Fine-tune's top row, a line under each of its faders (the names no
// longer fit under the narrow faders at the one text size)
static const juce::Colour kGroupColours[4] = {juce::Colour(0xffE8B66B), juce::Colour(0xffFF7A66), juce::Colour(0xffB69CFF), juce::Colour(0xff3FD59B)};

// 1.69.6: a track's short name in Fine-tune, as on a score (Vln I, Vla, Tpt, B.Cl...), so every name fits on one line
// over its own fader. A track you renamed keeps your name (made to fit).
juce::String scoreShort(const juce::String& track) {
    static const std::map<juce::String, const char*> byName = {
        {"Violin I", "Vln I"}, {"Violin II", "Vln II"}, {"Viola", "Vla"}, {"Cello", "Vc"}, {"Contrabass", "Cb"},
        {"Trumpet", "Tpt"}, {"Horn", "Hn"}, {"Trombone", "Tbn"}, {"Tuba", "Tba"},
        {"Piccolo", "Picc"}, {"Flute", "Fl"}, {"Oboe", "Ob"}, {"Clarinet", "Cl"}, {"Bass clarinet", "B.Cl"}, {"Basswinds", "B.Cl"},
        {"Bassoon", "Bsn"}, {"Contrabassoon", "Cbsn"},
        {"Piano 1", "Pno 1"}, {"Piano 2", "Pno 2"}, {"Harp", "Hp"}, {"Celesta", "Cel"}, {"Choir", "Choir"},
        {"Bass drum", "B.D."}, {"Snare", "S.D."}, {"Cymbals", "Cym"}, {"Toms", "Toms"}, {"Timpani", "Timp"}, {"Glockenspiel", "Glock"} };
    auto it = byName.find(track.trim());
    if (it != byName.end()) return it->second;
    return track;
}

// a console fader's scale (1.9.1): 0 dB sits below the top, with 4 dB of headroom above it; -inf at the bottom
const float kMarks[7][2] = {{4, 1.0f}, {0, 0.8f}, {-6, 0.62f}, {-12, 0.47f}, {-24, 0.28f}, {-48, 0.09f}, {-90, 0.0f}};
constexpr int kMarkCount = 7;
float posOf(float db) {
    if (db >= kMarks[0][0]) return 1;
    for (int i = 0; i < kMarkCount - 1; ++i) if (db >= kMarks[i + 1][0]) return kMarks[i + 1][1] + (kMarks[i][1] - kMarks[i + 1][1]) * (db - kMarks[i + 1][0]) / (kMarks[i][0] - kMarks[i + 1][0]);
    return 0;
}
float dbAt(float pos) {
    if (pos >= 1) return kMarks[0][0];
    if (pos <= 0.012f) return -120;
    for (int i = 0; i < kMarkCount - 1; ++i) if (pos >= kMarks[i + 1][1]) return kMarks[i + 1][0] + (kMarks[i][0] - kMarks[i + 1][0]) * (pos - kMarks[i + 1][1]) / (kMarks[i][1] - kMarks[i + 1][1]);
    return -120;
}
// 1.9.4: the balance a fader writes: the section's own for this idea (it starts as the balance it had), or the
// idea's (no section: the LIVE column)
// 1.17: the LIVE column (si -2): a try-out built on a section mixes with that section; otherwise the idea's own balance
int effSection(const Plan& pl, int si) { return mixSectionOf(pl, si); }
const Section* mixSec(const Plan& pl, int si) { si = effSection(pl, si); return si >= 0 && si < (int) pl.sections.size() ? &pl.sections[(size_t) si] : nullptr; }
IdeaTweak& sectionMix(Doc& d, int si, int idea) { return mixerBalance(d, si, idea); }   // 1.62: the engine's own (tested) code
// 1.9.8: how each track really plays in a section (the ensemble, the colour, a lead or percussion on top can move a
// job to another instrument; the faders follow it there). The LIVE column: the live plan
std::array<CellInfo, kParts> playedIn(const Doc& d, int si, bool rhythmWins = false, const Arrangement* arr = nullptr) {   // 1.72.2: rhythmWins: as an instrument's own track plays when its second track plays the tune
    // 1.22: with the instruments you have (an instrument with nothing loaded hands its job to one that has; before,
    // the Mixer showed the song's plan: faders for instruments that didn't play, none for the ones that took over)
    Plan ep = effectivePlan(d); if (rhythmWins) ep.rhythmWins = true;
    if (si >= 0 && si < (int) ep.sections.size()) {
        // 1.80: where you orchestrated, what really plays: your voices on their instruments (the arrangement's own cells)
        const bool orch = arr != nullptr && si < (int) arr->cells.size() && hasOrchestration(d) && !d.plan.sections[(size_t) si].orch.empty();
        auto pc = orch ? arr->cells[(size_t) si] : sectionCells(d.song, ep, si);
        // 1.69.1: an instrument that plays only the effects you recorded here has its fader (the rhythm's, or PERC for the
        // drums and the timpani: the faders the playback follows for it)
        for (auto& [i, ps] : effectsIn(d, si)) for (int p : ps) if (pc[(size_t) p].role == Role::Rest) {
            pc[(size_t) p].role = Role::Rhythm; pc[(size_t) p].mixIdea = ep.sections[(size_t) si].idea; pc[(size_t) p].mixGroup = (isDrum(p) || p == Ti) ? 3 : 0; }
        return pc;
    }
    Plan lp = livePlan(ep, d.song); if (rhythmWins) lp.rhythmWins = true;
    return sectionCells(d.song, lp, 0);
}
// the group a track is in for this idea here (-1: it doesn't play this idea); a shared instrument's second track plays the lead
int groupHere(const Plan& plan, const Section* sec, int idea, int p, const std::array<CellInfo, kParts>& pc) {
    const int g = mixGroup(plan, idea, p, &pc[(size_t) p]);
    if (g >= 0) return g;
    if (sec != nullptr && sec->lead == idea && sharedWithLead(plan, *sec, p)) return mixGroup(plan, idea, p);
    return -1;
}
float snapDb(float db) { return db <= -90 ? -120.0f : std::round(db * 2) / 2; }   // half-dB steps
juce::String dbText(float db) {
    if (db <= -90) return U8("\xe2\x88\x92\xe2\x88\x9e");
    if (std::abs(db) < 0.05f) return "0.0 dB";
    return (db < 0 ? U8("\xe2\x88\x92") : juce::String("+")) + juce::String(std::abs(db), 1) + " dB";
}
// the group of tracks a part belongs to in the Outputs (for the 24-track window)
juce::String familyOf(int p) {
    if (isPiano(p)) return "PIANOS";
    if (newPart182(p)) { static const char* f[] = {"WOODWINDS", "BRASS", "PERCUSSION", "COLOURS", "VOICES", "STRINGS"}; return f[scoreFamily(p)]; }   // 1.82
    if (p >= V1 && p <= Cb) return "STRINGS";
    if (p == Hn || p == Tp || p == Tb || p == Tu) return "BRASS";
    if (p == Picc || p == Fl || p == Ob || p == Cl || p == Bn || p == BCl || p == Cbn) return "WOODWINDS";   // 1.22: the harp is a colour; 1.69.4: the bass winds
    if (p == Bd || p == Sn || p == Cy || p == Tm || p == Ti) return "PERCUSSION";
    return "COLOURS";
}
// 1.70: the faders' look: a dark slot, a gold line filling it up to a brass cap; beside it, the meter
const juce::Colour goldT {0xffF4D69A}, goldB {0xff9A6B2C}, slotC {0xff0B0604}, slotLine {0xff3A2A1E}, tickC {0xff6E5440}, capLine {0xff3A2410};
// 1.70: the meters. A level (linear, the last block's peak) becomes dB, falls back slowly, and its peak holds 2 seconds
struct Meter { bool show = false; float l = -120, r = -120, peak = -120; bool stereo = false; };
struct MeterState { float db = -120, peak = -120; double peakAt = 0, at = 0; };
std::map<int, MeterState>& meterStates() { static std::map<int, MeterState> m; return m; }
std::function<float(int)>& meterFake() { static std::function<float(int)> f; return f; }   // screenshots: a key's level in dB
bool& mixFinePercFirstRef() { static bool b = false; return b; }   // the checks' pictures: Fine-tune opens on the percussion section
bool mixFinePercFirst() { return mixFinePercFirstRef(); }
float meterFall(int key, float lin) {
    const double now = juce::Time::getMillisecondCounterHiRes();
    float db = lin > 1.0e-6f ? 20.0f * std::log10(lin) : -120.0f;
    if (meterFake()) db = meterFake()(key);
    auto& st = meterStates()[key];
    const float dt = (float) juce::jlimit(0.0, 0.5, (now - st.at) / 1000.0); st.at = now;
    st.db = std::max(db, st.db - 26.0f * dt);   // falls 26 dB a second
    if (st.db >= st.peak || now - st.peakAt > 2000) { st.peak = st.db; st.peakAt = now; }
    return st.db;
}
float meterPeak(int key) { auto it = meterStates().find(key); return it == meterStates().end() ? -120.0f : it->second.peak; }
juce::Colour& faderFill() { static juce::Colour c {0xffE8B66B}; return c; }   // 1.70: the colour of the faders' line (the section's; gold for Master)
// a vertical fader: slot, the sound filling it, brass cap, scale (with ticks)
void drawFader(juce::Graphics& g, juce::Rectangle<float> tr, float db, bool on, int scale, const Meter& m = {}, float capW = 26) {   // scale: 1 ticks, 2 ticks and dB
    const float cx = tr.getCentreX();
    if (scale) {
        // 1.70: as the mockup: the marks in mono 9.5 by the first fader, a short tick by each
        g.setFont(mono(9.5f)); g.setColour(juce::Colour(0xff8C7E72));
        const char* t[kMarkCount] = {"+4", "0", "6", "12", "24", "48", "\xe2\x88\x9e"};
        for (int i = 0; i < kMarkCount; ++i) {
            const float y = tr.getBottom() - tr.getHeight() * kMarks[i][1];
            if (scale >= 2) { g.setColour(juce::Colour(0xff8C7E72)); tDrawText(g, juce::String(juce::CharPointer_UTF8(t[i])), juce::Rectangle<float>(cx - 35, y - 6.5f, 18, 13), juce::Justification::centredRight); }
            g.setColour(juce::Colour(110, 84, 64).withAlpha(0.8f)); g.fillRect(cx - 14, y - 0.5f, 5.0f, 1.0f);
        }
    }
    auto slot = juce::Rectangle<float>(cx - 3.5f, tr.getY(), 7, tr.getHeight());
    g.setColour(juce::Colour(7, 4, 3).withAlpha(on ? 1.0f : 0.5f)); g.fillRoundedRectangle(slot, 3.5f);
    auto drawMeter = [&] {
        if (m.show) {   // 1.70.4: the meter: what it plays now, after its fader, beside the slot; the peak of the last 2 s a fine line
        const auto mt = juce::Rectangle<float>(cx + 5.5f, tr.getY(), 3, tr.getHeight());
        g.setColour(juce::Colour(7, 4, 3)); g.fillRoundedRectangle(mt, 1.5f);
        const float lv = std::max(m.l, m.r);
        if (lv > -90) {
            const float ly = tr.getBottom() - tr.getHeight() * posOf(lv);
            juce::ColourGradient gr(juce::Colour(0xff3FD59B), 0, tr.getBottom(), juce::Colour(0xffE8705A), 0, tr.getBottom() - tr.getHeight() * posOf(4.0f), false);
            gr.addColour(juce::jlimit(0.0, 1.0, (double) (posOf(-6.0f) / std::max(0.01f, posOf(4.0f)))), juce::Colour(0xffE8D06B));
            gr.addColour(juce::jlimit(0.0, 1.0, (double) (posOf(0.0f) / std::max(0.01f, posOf(4.0f)))), juce::Colour(0xffE8A05A));
            g.setGradientFill(gr); g.fillRoundedRectangle(juce::Rectangle<float>(mt.getX(), ly, 3, tr.getBottom() - ly), 1.5f);
        }
        if (m.peak > -90) { const float py = tr.getBottom() - tr.getHeight() * posOf(m.peak); g.setColour(m.peak > 0 ? juce::Colour(0xffE8705A) : juce::Colour(0xffF3EADF).withAlpha(0.8f)); g.fillRect(mt.getX(), py - 0.5f, 3.0f, 1.5f); }
    }
    };
    if (!on) { drawMeter(); return; }   // 1.84.2: no fader of its own here, still its meter (it sounds)
    const float y = tr.getBottom() - tr.getHeight() * posOf(db);
    // 1.70: one line, in the section's colour, filling the slot up to the cap (the level you set)
    if (y < tr.getBottom() - 0.5f) {
        const juce::Colour fc = faderFill();
        const float h = tr.getBottom() - 2 - y;
        juce::ColourGradient gr(fc.withAlpha(0.4f), 0, tr.getBottom() - 2, fc, 0, tr.getBottom() - 2 - h * 0.7f, false);
        g.setGradientFill(gr); g.fillRoundedRectangle(juce::Rectangle<float>(cx - 1.5f, y, 3, h), 1.5f);
    }
    drawMeter();
    auto cap = juce::Rectangle<float>(cx - capW / 2, y - 10, capW, 20);
    g.setColour(juce::Colours::black.withAlpha(0.45f)); g.fillRoundedRectangle(cap.translated(0, 3).expanded(1, 1), 4);   // its shadow
    { juce::ColourGradient gr(juce::Colour(251, 231, 189), 0, cap.getY(), juce::Colour(169, 119, 47), 0, cap.getBottom(), false); gr.addColour(0.45, juce::Colour(225, 182, 110)); g.setGradientFill(gr); }
    g.fillRoundedRectangle(cap, 3);
    g.setColour(capLine); g.fillRect(cap.getX() + 4, y - 1, cap.getWidth() - 8, 2.0f);
}
// a horizontal slider in the same look
void drawHSlider(juce::Graphics& g, juce::Rectangle<float> tr, float frac, bool on) {
    frac = juce::jlimit(0.0f, 1.0f, frac);
    auto slot = tr.withSizeKeepingCentre(tr.getWidth() + 6, 7);
    g.setColour(slotC); g.fillRoundedRectangle(slot, 3);
    g.setColour(on ? slotLine : slotLine.withAlpha(0.5f)); g.drawRoundedRectangle(slot.reduced(0.5f), 3, 1);
    if (!on) return;
    const float x = tr.getX() + tr.getWidth() * frac, cy = tr.getCentreY();
    g.setGradientFill(juce::ColourGradient(goldB, tr.getX(), 0, goldT, x, 0, false));
    g.fillRoundedRectangle(juce::Rectangle<float>(tr.getX(), cy - 1.5f, x - tr.getX(), 3), 1.5f);
    auto cap = juce::Rectangle<float>(x - 7, cy - 10, 14, 20);
    g.setColour(juce::Colours::black.withAlpha(0.45f)); g.fillRoundedRectangle(cap.translated(0, 2).expanded(1, 1), 3);
    g.setGradientFill(juce::ColourGradient(goldT, 0, cap.getY(), goldB, 0, cap.getBottom(), false));
    g.fillRoundedRectangle(cap, 3);
    g.setColour(capLine); g.fillRect(x - 1, cap.getY() + 4, 2.0f, cap.getHeight() - 8);
}
// 1.70: a pan knob: brass, a gold arc from the centre to where it points (pv: 0..127, -1 the library's own)
void drawPan(juce::Graphics& g, juce::Point<float> c, int pv, float r = 8.5f) {
    const bool set = pv >= 0;
    const float amt = set ? (pv - 64) / 63.0f : 0.0f, a = juce::MathConstants<float>::pi * 0.75f * amt;
    juce::Path ring; ring.addCentredArc(c.x, c.y, r + 3.5f, r + 3.5f, 0, -juce::MathConstants<float>::pi * 0.75f, juce::MathConstants<float>::pi * 0.75f, true);
    g.setColour(slotLine); g.strokePath(ring, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (set && std::abs(amt) > 0.01f) {
        juce::Path arc; arc.addCentredArc(c.x, c.y, r + 3.5f, r + 3.5f, 0, std::min(0.0f, a), std::max(0.0f, a), true);
        g.setColour(goldT); g.strokePath(arc, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    auto k = juce::Rectangle<float>(c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour(juce::Colours::black.withAlpha(0.4f)); g.fillEllipse(k.translated(0, 2));
    g.setGradientFill(juce::ColourGradient(set ? goldT : juce::Colour(0xffB8A890), 0, k.getY(), set ? goldB : juce::Colour(0xff5E5142), 0, k.getBottom(), false));
    g.fillEllipse(k);
    g.setColour(capLine);
    g.drawLine(c.x + std::sin(a) * 2.5f, c.y - std::cos(a) * 2.5f, c.x + std::sin(a) * (r - 1.5f), c.y - std::cos(a) * (r - 1.5f), 2.0f);
}
juce::String panText(int pv) {
    if (pv < 0) return "lib";
    const int v = (int) std::lround((pv - 64) * 100.0 / 63.0);
    return v == 0 ? juce::String("C") : (v < 0 ? "L" : "R") + juce::String(std::abs(v));
}
} // namespace

// ---------------------------------------------------------------- the 24-track window
class MixFine : public Overlay, private juce::Timer {
public:
    MixFine(BatutaEditor& e, int idea_, int si_ = -1) : Overlay(e), idea(idea_), si(si_) { card = {70, 84, 1140, 584}; showPerc = mixFinePercFirst(); startTimerHz(25); }   // 1.70: the meters move
    void timerCallback() override { repaint(); }
    // 1.70: a track's meter: the sound of every output that plays this part, after its fader
    Meter partMeter(int p) const {
        const auto& d = ed.proc.doc(); float lin = 0;
        for (int o = 0; o < outputCount(d); ++o) if (outputAt(d, o).part == p) lin = std::max(lin, ed.proc.hostRack.levelPost(o));
        Meter m; m.show = true; m.l = m.r = meterFall(100 + p, lin); m.peak = meterPeak(100 + p); return m;
    }
    Meter outMeter(int o, int key) const {
        Meter m; m.show = true; m.l = m.r = meterFall(key, ed.proc.hostRack.levelPost(o)); m.peak = meterPeak(key); return m;
    }
    void paint(juce::Graphics& g) override {
        hits.clear(); faders.clear();
        faderFill() = si >= 0 ? sectionColour(si) : juce::Colour(0xffE8B66B); struct Back { ~Back() { faderFill() = juce::Colour(0xffE8B66B); } } back;
        drawCard(g);
        const auto& d = ed.proc.doc();
        const auto& plan = d.plan;
        if (idea < 0 || idea >= ideaCount(plan)) { close(); return; }
        auto pc = playedIn(d, si, false, &ed.proc.arrangement());   // 1.9.8
        {   // 1.72.2: an instrument whose second track plays the tune: its own track keeps the rhythm, on the rhythm idea's
            // faders (before: in the rhythm idea's panel it showed "rests" with no fader, though it played the rhythm)
            const Section* s0 = sec();
            if (s0 != nullptr && idea != s0->lead) {
                const auto pr = playedIn(d, si, true);
                for (int p = 0; p < kParts; ++p) if (ed.proc.secondPlaying(p) && sharedWithLead(plan, *s0, p)) pc[(size_t) p] = pr[(size_t) p];
            }
        }
        const float L = card.getX() + 18, T = card.getY();
        const int kind = ideaKind(ideaAt(plan, idea));
        const auto sc = si >= 0 ? sectionColour(si) : juce::Colour(0xffE8B66B);
        // 1.70: as the mockup: the section's light at the top, the kicker says where, the idea's name
        ellipseLight(g, card.reduced(1), 12, card.getX() + card.getWidth() * 0.25f, card.getY(), card.getWidth() * 0.6f, 130, sc.withAlpha(0.267f));
        {
            juce::String k = (kind == 0 ? juce::String("ENSEMBLE") : juce::String(ideaKindName(kind)).toUpperCase()) + U8(" \xc2\xb7 FINE-TUNE");
            if (const Section* sp = sec()) k << U8(" \xc2\xb7 ") << s8(sp->name).toUpperCase() << U8(" \xc2\xb7 BARS ") << juce::String(sp->startBar + 1) << U8("\xe2\x80\x93") << juce::String(sp->endBar);
            g.setColour(sc.interpolatedWith(juce::Colours::white, 0.25f)); g.setFont(zetta(7, false, 0.22f));
            tDrawText(g, k, juce::Rectangle<float>(L, T + 17, 600, 9), juce::Justification::centredLeft, true);
        }
        g.setColour(text); g.setFont(ui(20.0f, Weight::Semibold)); tDrawText(g, s8(ideaAt(plan, idea).name), juce::Rectangle<float>(L, T + 31, 600, 24), juce::Justification::centredLeft, true);
        // buttons
        auto done = juce::Rectangle<float>(card.getRight() - 14 - 54.4f, T + 19, 54.4f, 28), copy = juce::Rectangle<float>(done.getX() - 6.4f - 78.6f, T + 19, 78.6f, 28), reset = juce::Rectangle<float>(copy.getX() - 6.4f - 71.7f, T + 19, 71.7f, 28);
        chip(g, reset, "Reset all", ChipStyle::Off, hov(reset), 7, 7); hit(reset, [this] { edit([] (IdeaTweak& t) { t.groupDb = {{0, 0, 0, 0}}; t.trackDb.clear(); t.shortsDb = 0; }); }, "Everything back to 0 dB");
        chip(g, copy, U8("Copy to\xe2\x80\xa6"), ChipStyle::Off, hov(copy), 7, 7); hit(copy, [this, copy] { copyMenu(copy); }, "The same balance on another idea of your song");
        chip(g, done, "Done", ChipStyle::On, hov(done), 7, 7); hit(done, [this] { close(); });
        {   // 1.23: pan the orchestra as it sits (or back to each library's own)
            bool seated = true; for (int p = 0; p < kParts; ++p) seated &= d.plan.pan[(size_t) p] == seatingPan(p);
            auto seat = juce::Rectangle<float>(reset.getX() - 6.4f - 124.8f, T + 19, 124.8f, 28);
            chip(g, seat, seated ? U8("Seating \xe2\x9c\x93") : "Orchestra seating", seated ? ChipStyle::Cyan : ChipStyle::Off, hov(seat), 7, 7);
            hit(seat, [this, seated] { ed.proc.edit(seated ? "Pan: the libraries' own" : "Pan: orchestra seating", [seated] (Doc& dd) { for (int p = 0; p < kParts; ++p) dd.plan.pan[(size_t) p] = seated ? -1 : seatingPan(p); }); repaint(); },
                seated ? juce::String("Pan back to each library's own (many orchestral libraries are panned for their seat already)") : juce::String("Pan every instrument where it sits in an orchestra: first violins left, cellos and basses right, winds and brass across the middle"));
        }
        // the four group sliders, and the shorts (1.70: in one row, as the mockup)
        const IdeaTweak t = tweak();
        auto rowSlider = [&] (float gx, const juce::String& name, const juce::String& val, float frac, bool on) {
            int gi0 = -1; for (int k = 0; k < 4; ++k) if (name == kGroupNames[k]) gi0 = k;
            if (gi0 >= 0) { g.setColour(kGroupColours[gi0].withAlpha(on ? 1.0f : 0.4f)); g.fillRoundedRectangle(gx, T + 76.5f, 12, 3, 1.5f); }
            g.setColour(on ? juce::Colour(0xffB5A79A) : faint); g.setFont(zetta(7, false, 0.2f));
            tDrawText(g, name, juce::Rectangle<float>(gx + (gi0 >= 0 ? 18.0f : 0.0f), T + 71, 120, 13), juce::Justification::centredLeft);
            g.setColour(on ? juce::Colour(0xffD9CDBF) : faint); g.setFont(ui(10.5f)); tDrawText(g, val, juce::Rectangle<float>(gx, T + 71, 200, 13), juce::Justification::centredRight);
            auto tr = juce::Rectangle<float>(gx, T + 94, 200, 6);
            g.setColour(juce::Colour(7, 4, 3).withAlpha(on ? 1.0f : 0.5f)); g.fillRoundedRectangle(tr, 3);
            if (!on) return tr;
            frac = juce::jlimit(0.0f, 1.0f, frac);
            { juce::ColourGradient gr(juce::Colour(154, 107, 44), tr.getX(), 0, juce::Colour(244, 214, 154), tr.getRight(), 0, false); g.setGradientFill(gr); g.fillRoundedRectangle(tr.getX() + 1, tr.getY() + 1.5f, std::max(2.0f, (tr.getWidth() - 2) * frac), 3, 1.5f); }
            auto th = juce::Rectangle<float>(tr.getX() + tr.getWidth() * frac - 6, tr.getY() - 7, 12, 20);
            th.setX(juce::jlimit(tr.getX() - 1, tr.getRight() - 11, th.getX()));
            { juce::ColourGradient gr(juce::Colour(251, 231, 189), 0, th.getY(), juce::Colour(169, 119, 47), 0, th.getBottom(), false); g.setGradientFill(gr); g.fillRoundedRectangle(th, 3); }
            return tr;
        };
        const float rowStep = (card.getWidth() - 53 - 200) / 4;   // as the mockup (88, 313, 535, 757, 979)
        for (int gi = 0; gi < 4; ++gi) {
            bool has = false; for (int p = 0; p < kParts; ++p) has |= groupHere(plan, sec(), idea, p, pc) == gi;
            const auto tr = rowSlider(L + gi * rowStep, kGroupNames[gi], has ? dbText(t.groupDb[(size_t) gi]) : U8("\xe2\x80\x94"), posOf(t.groupDb[(size_t) gi]), has);
            if (has) faders.push_back({tr.expanded(6, 10), true, gi, -1, 0});
        }
        {
            const auto tr = rowSlider(L + 4 * rowStep, "SHORT", dbText(t.shortsDb), 1.0f + t.shortsDb / 24.0f, true);
            faders.push_back({tr.expanded(8, 12), true, -1, -1, 1});
            hit(tr.expanded(0, 14).withY(T + 69).withHeight(14), [] {}, "Shorts: staccato, spiccato, pizzicato and marcato in this idea, against its other notes (double-click the slider: the same as the rest)");
        }
        // 1.4: the orchestra's 24 tracks, or the percussion section beyond them
        bool anyPerc = false; for (auto& x : d.extra) anyPerc |= x.perc >= 0 && !percIsWind(x.perc);
        auto percToggle = [&] (juce::Rectangle<float> tg) {   // 1.70: in the Percussion box's corner (or back, over the section)
            chip(g, tg, showPerc ? U8("\xe2\x97\x82 The orchestra") : U8("Section \xe2\x96\xb8"), ChipStyle::Ghost, hov(tg), 6, 6.5f);
            hit(tg, [this] { showPerc = !showPerc; repaint(); }, "The percussion beyond the orchestra's own: xylophone, triangle, shakers... (under the PERC group)");
        };
        if (showPerc && anyPerc) {
            std::vector<int> ks; for (auto& x : d.extra) if (x.perc >= 0 && !percIsWind(x.perc) && std::find(ks.begin(), ks.end(), x.perc) == ks.end()) ks.push_back(x.perc);
            // 1.9.1: alphabetical, in up to two rows of wide strips, names readable
            std::sort(ks.begin(), ks.end(), [] (int a, int b) { return juce::String(percCatalog()[(size_t) a].name).compareIgnoreCase(juce::String(percCatalog()[(size_t) b].name)) < 0; });
            const int half = (int) (ks.size() + 1) / 2;   // two even rows when it takes two
            const float avail = card.getWidth() - 60;
            const float step = ks.size() * 64.0f <= avail ? 64.0f : std::max(54.0f, std::min(64.0f, avail / (float) std::max(1, half)));
            const int perRow = std::max(1, std::min((int) (avail / step), (int) ks.size() * 64.0f <= avail ? (int) ks.size() : half));
            const int rows = std::min(2, (int) ((ks.size() + (size_t) perRow - 1) / (size_t) perRow));
            const float rowH = rows > 1 ? 226.0f : 452.0f, fadH = rows > 1 ? 110.0f : 270.0f, gy0 = T + 117;
            const int shown = std::min((int) ks.size(), perRow * 2);
            auto box = juce::Rectangle<float>(L, gy0, std::min((float) ks.size(), (float) perRow) * step + 12, rowH * rows);
            g.setColour(juce::Colours::black.withAlpha(0.26f)); g.fillRoundedRectangle(box, 9);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.08f)); g.drawRoundedRectangle(box.reduced(0.5f), 9, 1);
            g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, U8("Percussion section \xc2\xb7 A to Z"), box.withHeight(15).translated(12, 11).withWidth(300), juce::Justification::centredLeft);
            percToggle({card.getRight() - 18 - 120, gy0 + 7, 120, 22});
            for (int i = 0; i < shown; ++i) {
                const int k = ks[(size_t) i], key = kPercMixBase + k, row = i / perRow, col = i % perRow;
                const float gy = gy0 + row * rowH, cx = L + 6 + (float) col * step + step / 2;
                g.setColour(juce::Colour(percCatalog()[(size_t) k].colour)); g.fillEllipse(cx - 3.5f, gy + 30, 7, 7);
                g.setColour(text); g.setFont(ui(10.5f, Weight::Medium));
                juce::String pn = percCatalog()[(size_t) k].name;   // 1.70: what's in brackets goes when the name doesn't fit two lines
                if (pn.contains(" (") && textWidth(ui(10.5f, Weight::Medium), pn) > (step - 4) * 1.8f) pn = pn.upToFirstOccurrenceOf(" (", false, false);
                { auto ws = juce::StringArray::fromTokens(pn, " ", ""); for (auto& w : ws) if (textWidth(ui(10.5f, Weight::Medium), w) > step - 4) w = w.substring(0, 4) + "."; pn = ws.joinIntoString(" "); }   // a word too long for its column: shortened (Susp. cymbal)
                tDrawFittedText(g, pn, juce::Rectangle<int>((int) (cx - step / 2 + 2), (int) gy + 40, (int) step - 4, 28), juce::Justification::centredTop, 2);
                auto tr = juce::Rectangle<float>(cx - 3, gy + 74, 6, fadH);
                const float v = mixDb(plan, sec(), idea, key, false);
                drawFader(g, tr, v, true, 0, outMeter(percOutput(d, k), 5000 + k), 22);
                g.setFont(mono(9.5f)); g.setColour(text);
                tDrawText(g, dbText(v), juce::Rectangle<float>(cx - 28, tr.getBottom() + 8, 56, 13), juce::Justification::centred);
                faders.push_back({tr.expanded(18, 10), false, 3, key, 0});
                muteSolo(g, cx, tr.getBottom() + 24, percOutput(d, k));   // 1.9.4
            }
            if ((int) ks.size() > shown) { g.setColour(dim); g.setFont(ui(10)); tDrawText(g, "+ " + juce::String((int) ks.size() - shown) + " more", box.translated(0, box.getHeight() + 4).withHeight(14), juce::Justification::centredLeft); }
        } else {
            // the 24 tracks, in the Outputs order, grouped
            const float gy = T + 117, gh = 452; float step = 36;   // 1.69.4: 26 tracks in the same width (39 for 24); 1.69.5: 27, in six groups
            float x = L;
            // 1.23: one box per family, the tracks in the Outputs' order inside it (before: runs of neighbours, so an
            // instrument placed among another family's got a narrow box of its own with its name cut off)
            // 1.69.5: the groups and the order of Backstage (keys and harp, strings, brass, woodwinds, the choir, the
            // percussion A to Z): the same everywhere
            std::vector<int> order;
            for (int oo : outputOrder(d)) if (oo < kParts) { const int pp = outputAt(d, oo).part; if ((newPart182(pp) && !d.plan.partOn[(size_t) pp] && !(oo < HostRack::kSlots && ed.proc.hostRack.loaded(oo))) || partDuplicate(pp)) continue; order.push_back(oo); }   // 1.82.9: a new instrument with a library loaded has its fader too   // 1.82: the new instruments only once you switch them on
            {   // 1.82.9: more tracks than fit at 36: each narrower (down to 24), so every fader shows
                int nG = 0; size_t i1 = 0; while (i1 < order.size()) { const OutGroup g1 = outputGroup(d, order[i1]); while (i1 < order.size() && outputGroup(d, order[i1]) == g1) ++i1; ++nG; }
                const float room = card.getRight() - 35 - L - nG * 12.0f - (nG - 1) * 6.0f;
                if (!order.empty() && order.size() * step > room) step = std::max(24.0f, room / (float) order.size());
            }
            float gapF = 8;   // 1.70: the boxes spread to the card's width
            { int nGroups = 0; size_t i0 = 0; while (i0 < order.size()) { const OutGroup og0 = outputGroup(d, order[i0]); while (i0 < order.size() && outputGroup(d, order[i0]) == og0) ++i0; ++nGroups; }
              const float used = order.size() * step + nGroups * 12.0f; if (nGroups > 1) gapF = juce::jlimit(6.0f, 14.0f, (card.getRight() - 35 - L - used) / (nGroups - 1)); }
            size_t oi = 0;
            while (oi < order.size()) {
                const OutGroup og = outputGroup(d, order[oi]);
                const juce::String fam = juce::String(outGroupName(og)).toUpperCase();
                size_t ei = oi; while (ei < order.size() && outputGroup(d, order[ei]) == og) ++ei;
                const int o = 0, e = (int) (ei - oi);
                const float w = (e - o) * step + 12;
                auto box = juce::Rectangle<float>(x, gy, w, gh);
                g.setColour(juce::Colours::black.withAlpha(0.26f)); g.fillRoundedRectangle(box, 9);
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.08f)); g.drawRoundedRectangle(box.reduced(0.5f), 9, 1);
                g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawFittedText(g, sentence(fam).replace(" and ", " & "), box.withHeight(15).translated(0, 11).reduced(2, 0).toNearestInt(), juce::Justification::centred, 1, 0.8f);   // 1.70: a section title, centred
                if (og == OutGroup::Percussion && anyPerc) percToggle({box.getRight() - 4 - 64, gy + 9, 64, 18});
                for (int j = o; j < e; ++j) {
                    const int k = order[oi + (size_t) j];
                    const int p = outputAt(d, k).part;
                    int grp = groupHere(plan, sec(), idea, p, pc);
                    // 1.84.2: an instrument that sounds here without a fader of this idea (notes sent to it, a card you gave it, the
                    // timpani of the percussion section); 1.84.4: it gets its fader too, in the group it plays in (your report of 20 Dec
                    // 12:25: the trombone's meter moved, its fader had no handle)
                    bool soundsHere = false;
                    if (grp < 0 && sec() != nullptr && p >= 0 && p < kParts) {
                        const auto& A = ed.proc.arrangement(); const auto& sg = d.song;
                        const double a0 = sg.barStart(sec()->startBar), a1 = sg.barStart(sec()->endBar);
                        for (auto& n : A.parts[(size_t) p]) if (n.start < a1 - 1e-6 && n.start + n.len > a0 + 1e-6) { soundsHere = true; break; }
                        if (soundsHere) { const int cg = sec()->cells[(size_t) p].group; grp = cg >= 0 && cg <= 3 ? cg : pc[(size_t) p].mixGroup >= 0 && pc[(size_t) p].mixGroup <= 3 ? pc[(size_t) p].mixGroup : 0; }
                    }
                    const float cx = x + 6 + j * step + step / 2;
                    // 1.70: as the mockup: the short name, a dot (lit where it plays), the pan knob, the fader, its value,
                    // its group, then M and S
                    g.setColour(grp >= 0 ? text : juce::Colour(0xff8C7E72)); g.setFont(ui(9, grp >= 0 ? Weight::Medium : Weight::Regular));
                    tDrawFittedText(g, scoreShort(s8(outputAt(d, k).track)), juce::Rectangle<int>((int) (cx - step / 2), (int) gy + 31, (int) step, 11), juce::Justification::centred, 1, 0.75f);
                    g.setColour(grp >= 0 ? juce::Colour(part(p).colour != 0 ? part(p).colour : 0xffFF9FD2u) : juce::Colour(58, 46, 38)); g.fillEllipse(cx - 2.5f, gy + 47, 5, 5);
                    if (ed.proc.secondPlaying(p)) {   // 1.71.3: its second track: on this fader too (it follows it)
                        g.setColour(juce::Colour(0xffF5D9A8)); g.setFont(mono(8.0f)); tDrawText(g, "+2", juce::Rectangle<float>(cx + 4, gy + 44, 16, 11), juce::Justification::centredLeft);
                        {   // 1.72.2: each track has its own fader: the rhythm in the rhythm idea's panel, the tune (" 2") in the lead's
                            const bool leadHere = sec() != nullptr && idea == sec()->lead;
                            hit(juce::Rectangle<float>(cx - step / 2, gy + 30, step, 26), [] {}, leadHere
                                ? part(p).name + U8(" 2 plays the tune: this fader is its own. ") + part(p).name + U8(" (the rhythm) has its fader in the rhythm idea's panel. Pan, M and S move both")
                                : part(p).name + U8(" keeps the rhythm: this fader is its own. ") + part(p).name + U8(" 2 (the tune) has its fader in the lead's panel. Pan, M and S move both")); }
                    }
                    {   // 1.23: pan (CC10), every version of the instrument; double-click: the library's own
                        const int pv = d.plan.pan[(size_t) std::clamp(p, 0, kParts - 1)];
                        const juce::Point<float> kc {cx, gy + 68};
                        auto kr = juce::Rectangle<float>(kc.x - 9, kc.y - 9, 18, 18);
                        drawPan(g, kc, pv, 9.0f);   // 1.70: brass, a gold arc to where it points
                        faders.push_back({kr.expanded(4, 2), true, -1, p, 2});
                    }
                    auto tr = juce::Rectangle<float>(cx - 3.5f, gy + 93, 7, 270);
                    const float v = mixDb(plan, sec(), p >= 0 && p < kParts ? ownerOf(p, &pc[(size_t) p]) : idea, p, false, &pc[(size_t) p]);   // 1.84.8: what it really plays at
                    // 1.84.2: an instrument that sounds here without a fader of this idea (notes sent to it, the timpani of the
                    // percussion section) still shows its meter, and "plays" instead of "rests" (your report of 20 Dec 10:08)
                    drawFader(g, tr, v, grp >= 0, 0, grp >= 0 || soundsHere ? partMeter(p) : Meter(), 24);
                    if (grp < 0 && soundsHere) { g.setFont(ui(9.0f)); g.setColour(juce::Colour(0xffB5A79A)); tDrawText(g, "plays", juce::Rectangle<float>(cx - 20, tr.getBottom() + 10, 40, 11), juce::Justification::centred); }
                    else if (grp >= 0) { g.setFont(mono(9.5f)); g.setColour(text); tDrawText(g, dbText(v).upToFirstOccurrenceOf(" dB", false, false), juce::Rectangle<float>(cx - 20, tr.getBottom() + 10, 40, 13), juce::Justification::centred); }
                    else { g.setFont(ui(9.0f)); g.setColour(juce::Colour(0xff8C7E72)); tDrawText(g, "rests", juce::Rectangle<float>(cx - 20, tr.getBottom() + 10, 40, 11), juce::Justification::centred); }
                    if (grp >= 0) {
                        static const char* tags[4] = {"RHYT", "LEAD", "PIAN", "PERC"};   // 1.70: as the groups
                        const int ver = sec() != nullptr ? playersFor(d, si, p) : 0;   // 1.23: which version plays it here (the faders reach every version)
                        static const char* vn[4] = {"", "SMALL", "1ST", "SOLO"};
                        auto tg = juce::Rectangle<float>(cx - 11, tr.getBottom() + 30, 22, 9);
                        juce::ignoreUnused(vn);
                        g.setColour(kGroupColours[grp]); g.fillRoundedRectangle(tg.getX(), tg.getCentreY() - 1.5f, tg.getWidth(), 3, 1.5f);   // its group, by colour
                        if (ver > 0) { g.setColour(juce::Colour(0xffF2C14E)); g.fillEllipse(tg.getCentreX() - 3, tg.getY() - 6, 6, 6); }      // another version plays it here
                        hit(tg.expanded(3, 4), [] {}, (ver > 0 ? juce::String(ver == 1 ? "A small section" : ver == 2 ? "The first chair" : "The soloist") + " plays it here, in the " : juce::String("In the ")) + juce::String(tags[grp]).toLowerCase() + " group");
                        faders.push_back({tr.expanded(14, 10), false, grp, p, 0});
                    }
                    muteSoloPart(g, cx, tr.getBottom() + 44, p);   // 1.23: the instrument, every version of it
                }
                x += w + gapF;
                oi = ei;
            }
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        for (auto& f : faders) if (f.r.contains(e.position)) {
            drag = &f - faders.data(); dragF = f;
            if (e.getNumberOfClicks() > 1) { reset(f); drag = -1; return; }
            set(f, e.position); return;
        }
        drag = -1;
        overlayDown(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (drag >= 0) { set(dragF, e.position); return; } overlayDrag(e); }
    void mouseUp(const juce::MouseEvent&) override { drag = -1; moving = false; panFrom = -1; }
    bool busyAt(juce::Point<float> p) const override { for (auto& f : faders) if (f.r.contains(p)) return true; return false; }
    // 1.9.4: mute and solo, per track (the output: the whole song)
    void muteSolo(juce::Graphics& g, float cx, float y, int o) {
        const auto& d = ed.proc.doc();
        if (o < 0 || o >= outputCount(d)) return;
        const auto& out = outputAt(d, o);
        auto mr = juce::Rectangle<float>(cx - 17, y, 16, 15), sr = juce::Rectangle<float>(cx + 1, y, 16, 15);
        g.setColour(out.mute ? juce::Colour(0xffE0573E) : juce::Colours::white.withAlpha(hov(mr) ? 0.16f : 0.08f)); g.fillRoundedRectangle(mr, 3);
        g.setColour(out.solo ? juce::Colour(0xffF2C14E) : juce::Colours::white.withAlpha(hov(sr) ? 0.16f : 0.08f)); g.fillRoundedRectangle(sr, 3);
        g.setFont(ui(8.5f, Weight::Semibold));
        g.setColour(out.mute ? juce::Colours::white : dim); tDrawText(g, "M", mr, juce::Justification::centred);
        g.setColour(out.solo ? juce::Colour(0xff1A0F0A) : dim); tDrawText(g, "S", sr, juce::Justification::centred);
        hit(mr, [this, o] { ed.proc.edit("Mute", [o] (Doc& dd) { if (o < outputCount(dd)) outputAt(dd, o).mute = !outputAt(dd, o).mute; }); repaint(); }, "Mute this track (in the whole song)");
        hit(sr, [this, o] { ed.proc.edit("Solo", [o] (Doc& dd) { if (o < outputCount(dd)) outputAt(dd, o).solo = !outputAt(dd, o).solo; }); repaint(); }, "Solo: only the soloed tracks play (in the whole song)");
    }
    // 1.23: M and S for an instrument: its own track and its versions (small section, first chair, solo) together
    void muteSoloPart(juce::Graphics& g, float cx, float y, int p) {
        const auto& d = ed.proc.doc();
        if (outputsOfPart(d, p).empty()) return;
        const bool mu = instrumentMuted(d, p), so = instrumentSoloed(d, p);
        auto mr = juce::Rectangle<float>(cx - 15, y, 14, 14), sr = juce::Rectangle<float>(cx + 1, y, 14, 14);
        g.setColour(mu ? juce::Colour(0xffE0573E) : juce::Colours::white.withAlpha(hov(mr) ? 0.14f : 0.06f)); g.fillRoundedRectangle(mr, 3);
        g.setColour(so ? juce::Colour(0xffF2C14E) : juce::Colours::white.withAlpha(hov(sr) ? 0.14f : 0.06f)); g.fillRoundedRectangle(sr, 3);
        g.setFont(ui(9, Weight::Semibold));
        g.setColour(mu ? juce::Colours::white : juce::Colour(0xff8C7E72)); tDrawText(g, "M", mr, juce::Justification::centred);
        g.setColour(so ? juce::Colour(0xff1A0F0A) : juce::Colour(0xff8C7E72)); tDrawText(g, "S", sr, juce::Justification::centred);
        hit(mr, [this, p, mu] { ed.proc.edit("Mute", [p, mu] (Doc& dd) { muteInstrument(dd, p, !mu); }); repaint(); }, "Mute this instrument, every version of it (in the whole song)");
        hit(sr, [this, p, so] { ed.proc.edit("Solo", [p, so] (Doc& dd) { soloInstrument(dd, p, !so); }); repaint(); }, "Solo: only the soloed instruments play (every version of them, in the whole song)");
    }
private:
    struct F { juce::Rectangle<float> r; bool horizontal; int group, part, kind; };   // kind 0 volume, 1 shorts, 2 pan (1.23)
    bool showPerc = false;
    std::vector<F> faders;
    int idea, si;
    long drag = -1; F dragF {};
    int panFrom = -1; juce::Point<float> panAt; bool panUndo = true;   // 1.23: a pan drag
    const Section* sec() const { return mixSec(ed.proc.doc().plan, si); }
    IdeaTweak tweak() const { const IdeaTweak* t = mixTweak(ed.proc.doc().plan, sec(), idea); return t == nullptr ? IdeaTweak() : *t; }
    void edit(std::function<void(IdeaTweak&)> f) { const int id = idea, s0 = si; ed.proc.edit("Console", [id, s0, f] (Doc& d) { f(sectionMix(d, s0, id)); }); repaint(); }   // 1.9.4: this section only
    // 1.84.8: the idea whose balance an instrument's fader really moves here: the one that plays it in this section (the
    // percussion idea for its drums, the lead for its tune), not always the panel's (your report of 21 Dec 20:06: the snare's
    // fader in the rhythm idea's panel went to -23 dB, and the snare, played by the percussion idea, stayed as loud)
    int ownerOf(int p, const CellInfo* played = nullptr) const {
        const Section* s = sec();
        if (s == nullptr || p < 0 || p >= kParts) return idea;
        const auto& pl = ed.proc.doc().plan;
        if ((isDrum(p) || p == Ti) && (played == nullptr || played->role == Role::Rest)) {   // a drum Batuta's percussion adds: the percussion idea's
            const int pi = percMixIdea(pl, *s);
            if (pi >= 0 && pi != idea && (played != nullptr || s->perc == pi)) return pi;
        }
        const int o = mixIdea(pl, *s, p, 0, played);
        return o >= 0 ? o : idea;
    }
    void editPart(int p, std::function<void(IdeaTweak&, int group)> f) {
        const int id = ownerOf(p), s0 = si;
        ed.proc.edit("Console", [id, s0, p, f] (Doc& d) { f(sectionMix(d, s0, id), std::max(0, mixGroup(d.plan, id, p))); }); repaint();
    }
    void set(const F& f, juce::Point<float> at) {
        const auto r = f.r;
        if (f.kind == 2) {   // 1.23: pan: drag left or right (or up and down) from where you clicked
            const int p = f.part;
            if (panFrom < 0) { panFrom = ed.proc.doc().plan.pan[(size_t) p] >= 0 ? ed.proc.doc().plan.pan[(size_t) p] : 64; panAt = at; panUndo = true; return; }
            const float dv = (at.x - panAt.x) + (panAt.y - at.y);
            const int v = juce::jlimit(0, 127, panFrom + (int) std::lround(dv * 0.9f));
            if (v == ed.proc.doc().plan.pan[(size_t) p]) return;
            ed.proc.edit("Pan", [p, v] (Doc& d) { d.plan.pan[(size_t) p] = v; }, panUndo); panUndo = false; repaint();   // 1.25: one undo step per drag
            return;
        }
        if (f.kind == 1) {   // shorts: 0 to -24 dB
            const float frac = juce::jlimit(0.0f, 1.0f, (at.x - (r.getX() + 8)) / (r.getWidth() - 16));
            const float db = std::round((frac - 1.0f) * 24.0f * 2) / 2;
            edit([db] (IdeaTweak& t) { t.shortsDb = db; });
            return;
        }
        const float pos = f.horizontal ? (at.x - (r.getX() + 6)) / (r.getWidth() - 12) : ((r.getBottom() - 10) - at.y) / (r.getHeight() - 20);
        const float db = snapDb(dbAt(juce::jlimit(0.0f, 1.0f, pos)));
        if (f.part < 0) { const int gi = f.group; edit([gi, db] (IdeaTweak& t) { t.groupDb[(size_t) gi] = db; }); }
        else { const int p = f.part; editPart(p, [p, db] (IdeaTweak& t, int gi) { t.trackDb[p] = db - t.groupDb[(size_t) gi]; }); }
    }
    void reset(const F& f) {
        if (f.kind == 2) { const int p = f.part; ed.proc.edit("Pan: the library's own", [p] (Doc& d) { d.plan.pan[(size_t) p] = -1; }); repaint(); return; }
        if (f.kind == 1) { edit([] (IdeaTweak& t) { t.shortsDb = 0; }); return; }
        if (f.part < 0) { const int gi = f.group; edit([gi] (IdeaTweak& t) { t.groupDb[(size_t) gi] = 0; }); }
        else { const int p = f.part; editPart(p, [p] (IdeaTweak& t, int) { t.trackDb.erase(p); }); }
    }
    void copyMenu(juce::Rectangle<float> r) {
        const auto& plan = ed.proc.doc().plan;
        std::vector<int> ids;
        auto add = [&] (int x) { if (x >= 0 && x < ideaCount(plan) && x != idea && std::find(ids.begin(), ids.end(), x) == ids.end()) ids.push_back(x); };
        for (auto& s : plan.sections) { add(s.idea); add(s.lead); add(s.perc); }
        add(plan.live.idea); add(plan.live.lead); add(plan.live.perc);
        juce::PopupMenu m; m.addSectionHeader("This balance on");
        for (size_t i = 0; i < ids.size(); ++i) m.addItem((int) i + 1, s8(ideaAt(plan, ids[i]).name));
        if (ids.empty()) m.addItem(-1, "Your song has no other ideas", false);
        else { m.addSeparator(); m.addItem(1000, "Every other idea of your song"); }
        const int id = idea;
        m.setLookAndFeel(&getLookAndFeel());   // 1.70.5: the menus' new look (this one had the default, grey-blue)
        m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(r).toNearestInt()), [this, ids, id] (int res) {
            if (res <= 0) return;
            std::vector<int> to; if (res == 1000) to = ids; else to.push_back(ids[(size_t) res - 1]);
            const int s0 = si;
            ed.proc.edit("Console: copy", [id, to, s0] (Doc& d) { const IdeaTweak src = sectionMix(d, s0, id); for (int x : to) { auto& t = sectionMix(d, s0, x); t.groupDb = src.groupDb; t.trackDb = src.trackDb; t.shortsDb = src.shortsDb; } });
            ed.toast(to.size() == 1 ? juce::String("The same balance on ") + s8(ideaAt(ed.proc.doc().plan, to[0]).name) + "." : juce::String("The same balance on every idea of your song."));
            repaint();
        });
    }
};

// ---------------------------------------------------------------- the Mixer
class MixerView : public View {
public:
    explicit MixerView(BatutaEditor& e) : View(e) {}
    void auditSet(const char* w, int v) override { if (juce::String(w) == "scroll") { scrollX = (float) v; repaint(); } }   // 1.70: the checks' pictures

    void paint(juce::Graphics& g) override {
        beginHits(); faders.clear(); playedCache.clear();
        const auto& d = proc.doc();
        const auto& plan = d.plan;
        auto P = panelBox(g, {97, 4, 1086, 582}, "");   // 1.70: as the mockup
        // 1.70: no title (the Console tab says where you are)
        // 1.70: no explanation line (the tooltips say it)
        const auto groups = songGroups();   // 1.2: by section, in the Sections' colours
        if (groups.empty()) {
            bodyText(g, U8("No sections in your song yet. Add one (Sections, or APPLY in Ideas): its ideas appear here, in its colour."), {P.getX(), P.getY() + 20, P.getWidth(), 40}, 12.5f, dim);
            return;
        }
        const float cw = 210, gap = 8, pad = 8, groupGap = 12, top = 21, hh = 37, ch = 480;
        view = {112, top, 1064 - 112, hh + ch + 3};   // 1.25: the MASTER strip on the right
        paintMaster(g, {1076, top, 92, hh + ch + 3});
        contentW = 0;
        for (auto& gr : groups) contentW += gr.items.size() * (cw + gap) - gap + 2 * pad + groupGap;
        contentW -= groupGap;
        scrollX = juce::jlimit(0.0f, std::max(0.0f, contentW - view.getWidth()), scrollX);
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(view.toNearestInt());
            float x = view.getX() - scrollX;
            for (auto& gr : groups) {
                const float gw = gr.items.size() * (cw + gap) - gap + 2 * pad;
                if (x < view.getRight() && x + gw > view.getX()) {
                    auto box = juce::Rectangle<float>(x, top, gw, hh + ch + 3);
                    {   // 1.70: as the mockup: its colour from the top, fading by the middle
                        juce::ColourGradient cg(gr.colour.withAlpha(0.133f), 0, box.getY(), juce::Colours::transparentBlack, 0, box.getBottom(), false);
                        cg.addColour(0.4, gr.colour.withAlpha(0.03f)); g.setGradientFill(cg); g.fillRoundedRectangle(box, 9);
                    }
                    g.setColour(gr.colour.withAlpha(0.25f)); g.drawRoundedRectangle(box.reduced(0.5f), 9, 1);
                    // the header, as in Sections: the dot, the name, its bars (and PLAYING where the music is)
                    auto hr = juce::Rectangle<float>(x + 1, top + 1, gw - 2, 30);
                    g.setColour(gr.colour); g.fillEllipse(hr.getX() + 12, hr.getCentreY() - 3.5f, 7, 7);
                    g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold));
                    const float nw = textWidth(ui(12.0f, Weight::Semibold), gr.name);
                    tDrawText(g, gr.name, hr.withTrimmedLeft(27).withWidth(nw + 4), juce::Justification::centredLeft, true);
                    const float ww = textWidth(ui(10.5f), gr.where);
                    g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));
                    tDrawText(g, gr.where, hr.withTrimmedLeft(27 + nw + 10).withTrimmedRight(10), juce::Justification::centredLeft, true);
                    if (gr.si >= 0 && gr.si == nowSection() && 27 + nw + 10 + ww + 14 + 70 < hr.getWidth()) {
                        g.setColour(gr.colour); g.setFont(zetta(7, false, 0.1f));
                        tDrawText(g, U8("\xe2\x97\x8f PLAYING"), juce::Rectangle<float>(hr.getX() + 27 + nw + 10 + ww + 14, hr.getY(), 90, hr.getHeight()), juce::Justification::centredLeft);
                    }
                    for (size_t i = 0; i < gr.items.size(); ++i) {
                        const auto c = juce::Rectangle<float>(x + pad + 1 + i * (cw + gap), top + hh, cw, ch);
                        if (c.getX() > view.getRight() || c.getRight() < view.getX()) continue;
                        if (gr.items[i].section) paintSection(g, c, gr.si, gr.colour, gr.si == nowSection());
                        else if (gr.items[i].flourish) paintFlourish(g, c, gr.items[i].id, gr.items[i].note, gr.colour);
                        else paintIdea(g, c, gr.items[i].id, gr.items[i].note, gr.colour, gr.si, gr.si >= 0 && gr.si == nowSection());
                    }
                }
                x += gw + groupGap;
            }
        }
        // scrolling
        if (contentW > view.getWidth()) {
            auto bar = juce::Rectangle<float>(view.getX(), view.getBottom() + 18, view.getWidth(), 3);
            g.setColour(juce::Colours::white.withAlpha(0.07f)); g.fillRoundedRectangle(bar, 1.5f);
            const float w = bar.getWidth() * view.getWidth() / contentW, x = bar.getX() + (bar.getWidth() - w) * scrollX / (contentW - view.getWidth());
            { juce::ColourGradient gr(juce::Colour(154, 107, 44), x, 0, juce::Colour(244, 214, 154), x + w, 0, false); g.setGradientFill(gr); g.fillRoundedRectangle(x, bar.getY(), w, 3, 1.5f); }
            hitE(bar.expanded(0, 6), [this, bar] (const juce::MouseEvent& e) { scrollTo((e.position.x - bar.getX()) / bar.getWidth()); }, {});
            auto arrow = [&] (bool right) {
                auto r = juce::Rectangle<float>(right ? view.getRight() - 40 : view.getX() + 6, view.getY() + 240, 34, 34);
                const bool can = right ? scrollX < contentW - view.getWidth() - 1 : scrollX > 1;
                if (!can || !(view.contains(mouse) && isMouseOver())) { if (can) hit(r, [this, right] { scrollX += right ? 226.0f * 2 : -226.0f * 2; repaint(); }); return; }   // 1.70: shown when you point at the mixer
                g.setColour(juce::Colour(0xff1A110B).withAlpha(0.95f)); g.fillEllipse(r);
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.25f)); g.drawEllipse(r.reduced(0.5f), 1);
                g.setColour(can ? text : faint); g.setFont(ui(16)); tDrawText(g, right ? U8("\xe2\x80\xba") : U8("\xe2\x80\xb9"), r, juce::Justification::centred);
                if (can) hit(r, [this, right] { scrollX += right ? 226.0f * 2 : -226.0f * 2; repaint(); });
            };
            arrow(false); arrow(true);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        mouse = e.position;
        for (auto& f : faders) if (f.r.contains(e.position)) {
            masterUndo = true;
            if (e.getNumberOfClicks() > 1) { setGroup(f.idea, f.group, 0, f.si); dragF = -1; return; }
            dragF = &f - faders.data(); drag = f; setFrom(drag, e.position.y); return;
        }
        dragF = -1;
        View::mouseDown(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override { mouse = e.position; if (dragF >= 0) setFrom(drag, e.position.y); }
    void mouseUp(const juce::MouseEvent&) override { dragF = -1; }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override {
        const float dx = std::abs(w.deltaX) > std::abs(w.deltaY) ? w.deltaX : w.deltaY;
        scrollX -= dx * 600.0f; repaint();
    }

private:
    struct F { juce::Rectangle<float> r; float y0, y1; int idea, group; int si = -1; };
    std::vector<F> faders;
    std::map<int, std::array<CellInfo, kParts>> playedCache;   // 1.9.8: per paint
    long dragF = -1; F drag {};
    static constexpr int kMasterId = -1000, kBusId = -2000; bool masterUndo = true;
    // 1.70: the section the music is in now: under the playhead (DAW or Batuta playing), else the one your keys play
    int nowSection() const {
        const auto& d = proc.doc(); double beat = -1;
        if (proc.hostPlaying()) beat = proc.hostBeat(); else if (proc.previewing()) beat = proc.previewBeat();
        if (beat >= 0) return sectionAt(d.plan, d.song.barAt(beat));
        const int lc = proc.liveChoice.load();
        if (lc == -1) return -2;
        if (lc >= 0) return lc;
        return sectionAt(d.plan, d.song.barAt(std::max(0.0, proc.cursorBeat)));
    }
    // 1.25: the master volume of everything Batuta plays (its instruments), after every section's balance
    void paintMaster(juce::Graphics& g, juce::Rectangle<float> box) {
        const float db = proc.doc().plan.masterDb;
        { juce::ColourGradient cg(juce::Colours::white.withAlpha(0.043f), 0, box.getY(), juce::Colours::black.withAlpha(0.18f), 0, box.getBottom(), false); cg.addColour(0.3, juce::Colours::white.withAlpha(0.016f)); g.setGradientFill(cg); g.fillRoundedRectangle(box, 8); }
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.09f)); g.drawRoundedRectangle(box.reduced(0.5f), 8, 1);
        g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "Master", juce::Rectangle<float>(box.getX(), box.getY() + 13, box.getWidth(), 15), juce::Justification::centred);
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f));
        tDrawText(g, "All the sound", juce::Rectangle<float>(box.getX(), box.getY() + 32, box.getWidth(), 13), juce::Justification::centred, true);
        auto tr = juce::Rectangle<float>(box.getCentreX() - 3.5f, box.getY() + 120, 7, 262);
        Meter m; m.show = false;   // 1.70: the louder of left and right
        m.show = true; m.l = meterFall(20000, proc.hostRack.masterPeakL.load()); m.r = meterFall(20001, proc.hostRack.masterPeakR.load()); m.peak = std::max(meterPeak(20000), meterPeak(20001));
        drawFader(g, tr, db, true, 2, m);
        g.setColour(text); g.setFont(ui(10.5f));
        tDrawText(g, dbText(db), juce::Rectangle<float>(box.getX(), tr.getBottom() + 12, box.getWidth(), 13), juce::Justification::centred);
        if (m.peak > -90) { g.setColour(amber); g.setFont(ui(10.5f)); tDrawText(g, "peak " + dbText(std::round(m.peak * 10) / 10), juce::Rectangle<float>(box.getX(), tr.getBottom() + 30, box.getWidth(), 13), juce::Justification::centred); }   // 1.70
        faders.push_back({tr.expanded(30, 10), tr.getY(), tr.getBottom(), kMasterId, 0, -1});
    }
    float scrollX = 0, contentW = 0;
    juce::Rectangle<float> view;

    void scrollTo(float frac) { scrollX = juce::jlimit(0.0f, 1.0f, frac) * std::max(0.0f, contentW - view.getWidth()); repaint(); }
    void setFrom(const F& f, float y) { setGroup(f.idea, f.group, snapDb(dbAt(juce::jlimit(0.0f, 1.0f, (f.y1 - y) / (f.y1 - f.y0)))), f.si); }
    void setGroup(int idea, int gi, float db, int si = -1) {
        if (idea == kMasterId) {   // 1.25: the MASTER fader: one undo step per drag
            if (proc.doc().plan.masterDb == db) return;
            proc.edit("Master volume", [db] (Doc& d) { d.plan.masterDb = db; }, masterUndo); masterUndo = false;
            repaint(); return;
        }
        if (idea == kBusId) {   // 1.83: a section's group fader
            const auto& pl = proc.doc().plan;
            if (si < 0 || si >= (int) pl.sections.size() || gi < 0 || gi > 3 || pl.sections[(size_t) si].busDb[(size_t) gi] == db) return;
            static const char* nm[4] = {"Rhythm", "Melody", "Flourish", "Percussion"};
            proc.edit(juce::String("Mixer: ") + nm[gi], [si, gi, db] (Doc& d) { d.plan.sections[(size_t) si].busDb[(size_t) gi] = db; });
            repaint(); return;
        }
        if (gi < 0) {   // a flourish's volume
            auto it = proc.doc().plan.flourishDb.find(idea);
            if ((it == proc.doc().plan.flourishDb.end() ? 0.0f : it->second) == db) return;
            proc.edit("Console: flourish", [idea, db] (Doc& d) { d.plan.flourishDb[idea] = db; });
            repaint(); return;
        }
        // 1.9.4: only this section: its own balance for this idea (starting from the balance it had)
        const auto& pl = proc.doc().plan;
        const Section* sec = mixSec(pl, si);
        if (const IdeaTweak* cur = mixTweak(pl, sec, idea); cur != nullptr && cur->groupDb[(size_t) gi] == db) return;
        if (sec == nullptr && db == 0 && mixTweak(pl, nullptr, idea) == nullptr) return;
        proc.edit("Console", [idea, gi, db, si] (Doc& d) { sectionMix(d, si, idea).groupDb[(size_t) gi] = db; });
        repaint();
    }
    // 1.70: who plays a group: a dot in the instrument's colour and its short name (as on a score), one per line, under its
    // fader; the dots in one column, the names lined up after them, the block centred (before: "Violin I, Violin II, Viola"
    // squeezed into the column's width, names running into the next column's)
    void paintWho(juce::Graphics& g, const std::vector<std::pair<juce::String, juce::Colour>>& v, float cx, float y, float colW) {
        const int maxLines = 5, shown = (int) v.size() > maxLines ? maxLines - 1 : (int) v.size();
        const auto f = ui(9.0f);
        float tw = 0; for (int i = 0; i < shown; ++i) tw = std::max(tw, textWidth(f, v[(size_t) i].first));
        tw = std::min(tw, colW + 4 - 8);
        const float x0 = cx - (tw + 8) / 2;
        g.setFont(f);
        for (int i = 0; i < shown; ++i) {
            const float ly = y + i * 13.0f;
            g.setColour(v[(size_t) i].second); g.fillEllipse(x0, ly + 3, 5, 5);
            g.setColour(juce::Colour(0xffD9CDBF)); tDrawText(g, v[(size_t) i].first, juce::Rectangle<float>(x0 + 8, ly, tw + 2, 11), juce::Justification::centredLeft);
        }
        if ((int) v.size() > shown) { g.setColour(faint); tDrawText(g, "+" + juce::String((int) v.size() - shown) + " more", juce::Rectangle<float>(x0 + 8, y + shown * 13.0f, colW + 24, 11), juce::Justification::centredLeft); }
    }
    // 1.70: a plate as the mockup: a dark glass, its section's line and light at the top (brighter where the music is)
    void plate(juce::Graphics& g, juce::Rectangle<float> c, juce::Colour sc, bool playing) {
        { juce::ColourGradient cg(juce::Colours::white.withAlpha(0.043f), 0, c.getY(), juce::Colours::black.withAlpha(0.18f), 0, c.getBottom(), false); cg.addColour(0.3, juce::Colours::white.withAlpha(0.016f)); g.setGradientFill(cg); g.fillRoundedRectangle(c, 8); }
        ellipseLight(g, c.withHeight(150).reduced(1, 1), 8, c.getCentreX(), c.getY() + 1, c.getWidth() * 0.8f, 150, sc.withAlpha(playing ? 0.29f : 0.165f));
        g.setColour(sc); g.fillRect(c.getX() + 11, c.getY() + 1, c.getWidth() - 22, 2.0f);
        g.setColour(playing ? sc.withAlpha(0.55f) : juce::Colour(0xffFAD9BB).withAlpha(0.09f)); g.drawRoundedRectangle(c.reduced(0.5f), 8, 1);
    }
    void fineButton(juce::Graphics& g, juce::Rectangle<float> fine) {
        g.setColour(juce::Colours::black.withAlpha(isHover(fine) ? 0.5f : 0.35f)); g.fillEllipse(fine);
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(isHover(fine) ? 0.4f : 0.25f)); g.drawEllipse(fine.reduced(0.5f), 1.0f);
        strokeIcon(g, "M6 4v16M12 4v16M18 4v16", fine.withSizeKeepingCentre(14, 14), juce::Colour(0xffE3D7CA), 1.6f);
        g.setColour(juce::Colour(0xffE3D7CA)); g.fillPath(svgPath("M4 13h4v3H4z M10 7h4v3h-4z M16 10h4v3h-4z", fine.withSizeKeepingCentre(14, 14)));
    }
    void paintIdea(juce::Graphics& g, juce::Rectangle<float> c, int idea, const juce::String& where, juce::Colour sc, int si, bool playing = false) {
        faderFill() = sc; struct Back { ~Back() { faderFill() = juce::Colour(0xffE8B66B); } } back;
        const auto& d = proc.doc();
        const auto& plan = d.plan;
        // 1.70: a plate as the mockup: the idea's kind and name on the left, a round button for Fine-tune
        plate(g, c, sc, playing);
        const int kind = ideaKind(ideaAt(plan, idea));
        g.setColour(sc); g.setFont(zetta(7, false, 0.22f));
        tDrawText(g, kind == 0 ? juce::String("ENSEMBLE") : juce::String(ideaKindName(kind)).toUpperCase(), juce::Rectangle<float>(c.getX() + 17, c.getY() + 19, c.getWidth() - 70, 9), juce::Justification::centredLeft);
        auto nm = juce::Rectangle<float>(c.getX() + 17, c.getY() + 31, c.getWidth() - 70, 40);
        g.setColour(text); g.setFont(ui(15.0f, Weight::Semibold));
        tDrawFittedText(g, s8(ideaAt(plan, idea).name), nm.toNearestInt(), juce::Justification::topLeft, 2, 0.9f);
        auto fine = juce::Rectangle<float>(c.getRight() - 43, c.getY() + 21, 30, 30);
        fineButton(g, fine);
        juce::ignoreUnused(where);
        hit(fine, [this, idea, si] { ed.showOverlay(std::make_unique<MixFine>(ed, idea, si)); }, "Fine-tune: its 27 tracks, one by one, mute and solo, its short notes (in this section)");
        hit(nm, [this, idea, si] { ed.showOverlay(std::make_unique<MixFine>(ed, idea, si)); }, "Fine-tune: its 27 tracks, one by one, mute and solo, its short notes (in this section)");
        // the four groups (1.9.4: this section's balance)
        const Section* secP = mixSec(plan, si);
        if (playedCache.find(si) == playedCache.end()) playedCache[si] = playedIn(d, si, false, &ed.proc.arrangement());   // 1.9.8
        const auto& pc = playedCache[si];
        const IdeaTweak* tp = mixTweak(plan, secP, idea);
        const IdeaTweak t = tp == nullptr ? IdeaTweak() : *tp;
        const float colW = (c.getWidth() - 20) / 4;   // 1.70: as the mockup
        bool labelled = false;   // 1.70: the dB marks once, by the first fader (the meters sit where they were)
        for (int gi = 0; gi < 4; ++gi) {
            juce::String who; int n = 0; float lin = 0;
            std::vector<std::pair<juce::String, juce::Colour>> whoList;   // 1.70: who plays it, one per line, as on a score   // 1.70: lin: the group's sound now (its meter)
            // 1.9.5: only the tracks this idea really plays in this section (a lead on top takes the ensemble's tune; a
            // percussion idea its drums): a fader that moves nothing doesn't show
            // 1.9.8: as each track really plays here (the ensemble may give the idea's tune or chords to other instruments)
            for (int o : outputOrder(d)) { if (o >= kParts) continue; const int p = outputAt(d, o).part;
                int gh = groupHere(plan, secP, idea, p, pc); bool asSecond = false;
                // 1.71.3: an instrument with its second track playing: it keeps the rhythm (here, on the rhythm's faders),
                // its second track ("Vln I 2") plays the lead (on the lead's)
                if (secP != nullptr && proc.secondPlaying(p) && sharedWithLead(plan, *secP, p)) {
                    if (idea == secP->lead) { gh = mixGroup(plan, idea, p); asSecond = true; }
                    else if (idea == secP->idea) gh = mixGroup(plan, idea, p);
                }
                if (gh == gi) { const juce::String tn = s8(outputAt(d, o).track); lin = std::max(lin, proc.hostRack.levelPost(o)); who << (n++ ? ", " : "") << tn << (asSecond ? " 2" : ""); whoList.push_back({scoreShort(tn) + (asSecond ? " 2" : ""), juce::Colour(part(p).colour != 0 ? part(p).colour : 0xffFF9FD2u)}); lin = std::max(lin, 0.0f); } }
            if (gi == 3 && secP != nullptr) {   // 1.9.9: the percussion this idea asks for (or all of it, for the section's own percussion)
                bool any = false;
                for (auto& x : d.extra) if (x.perc >= 0 && !percIsWind(x.perc) && percOwner(plan, *secP, x.perc) == idea && (percMixIdea(plan, *secP) == idea || percChoice(plan, effSection(plan, si), x.perc).state == 1)) any = true;
                if (any) { who << (n++ ? ", " : "") << "percussion section"; whoList.push_back({"Perc.", juce::Colour(0xff8FA6D8)}); for (int o = kParts; o < outputCount(d); ++o) lin = std::max(lin, proc.hostRack.levelPost(o)); }
            }
            if (gi == 0 && secP != nullptr) {   // 1.9.9: the bass winds double the bass: they follow its idea
                int own = secP->idea; for (int q : {Cb, Vc, Tu, Bn, Tb, Pn1}) if (pc[(size_t) q].role == Role::Bass && pc[(size_t) q].mixIdea >= 0) { own = pc[(size_t) q].mixIdea; break; }
                bool any = false; for (auto& x : d.extra) any |= x.perc >= 0 && percIsWind(x.perc);
                if (any && own == idea && plan.batutaPerc) { who << (n++ ? ", " : "") << "bass winds"; whoList.push_back({"B.winds", juce::Colour(0xffC9B27A)}); }
            }
            const bool has = n > 0;
            const float cx = c.getX() + 11 + colW * gi + colW / 2;   // 1.70: the same space left and right
            g.setColour(has ? juce::Colour(0xffD9CDBF) : faint.withAlpha(0.6f)); g.setFont(zetta(7, false, 0.1f));
            tDrawText(g, kGroupNames[gi], juce::Rectangle<float>(cx - 23, c.getY() + 97, 46, 9), juce::Justification::centred);
            auto tr = juce::Rectangle<float>(cx - 3.5f, c.getY() + 119, 7, 262);
            Meter m;   // 1.70: only where the music is now (the section playing, or the one your keys play)
            if (has && si == nowSection()) { const int key = 10000 + ((si + 5) * 2000 + idea) * 4 + gi; m.show = true; m.l = m.r = meterFall(key, lin); m.peak = meterPeak(key); }
            else if (has) m.show = true;   // an empty meter: nothing plays here now
            drawFader(g, tr, t.groupDb[(size_t) gi], has, has ? (labelled ? 1 : 2) : 0, m, 26); labelled |= has;
            g.setFont(ui(10.5f)); g.setColour(has ? text : faint);
            tDrawText(g, has ? dbText(t.groupDb[(size_t) gi]) : U8("\xe2\x80\x94"), juce::Rectangle<float>(cx - 28, tr.getBottom() + 12, 56, 13), juce::Justification::centred);
            if (has) {
                paintWho(g, whoList, cx, tr.getBottom() + 30, colW);
                faders.push_back({tr.expanded(16, 10), tr.getY(), tr.getBottom(), idea, gi, si});
            }
        }
    }
    // 1.83: a section's card: its idea and its lead together, and four faders, one per group (Melody, Rhythm, Flourish,
    // Percussion). Each instrument is on the fader of its group here: the dot you chose in Orchestrate, else as it plays.
    void paintSection(juce::Graphics& g, juce::Rectangle<float> c, int si, juce::Colour sc, bool playing) {
        faderFill() = sc; struct Back { ~Back() { faderFill() = juce::Colour(0xffE8B66B); } } back;
        const auto& d = proc.doc(); const auto& plan = d.plan;
        if (si < 0 || si >= (int) plan.sections.size()) return;
        const auto& sec = plan.sections[(size_t) si];
        plate(g, c, sc, playing);
        auto valid = [&] (int x) { return x >= 0 && x < ideaCount(plan); };
        juce::String nmT = valid(sec.idea) ? s8(ideaAt(plan, sec.idea).name) : juce::String("No idea yet");
        if (valid(sec.lead) && sec.lead != sec.idea) nmT << " + " << s8(ideaAt(plan, sec.lead).name);
        g.setColour(sc); g.setFont(zetta(7, false, 0.22f));
        tDrawText(g, valid(sec.lead) && sec.lead != sec.idea ? juce::String("IDEA + LEAD") : juce::String("IDEA"), juce::Rectangle<float>(c.getX() + 17, c.getY() + 19, c.getWidth() - 70, 9), juce::Justification::centredLeft);
        auto nm = juce::Rectangle<float>(c.getX() + 17, c.getY() + 31, c.getWidth() - 70, 40);
        g.setColour(text); g.setFont(ui(15.0f, Weight::Semibold));
        tDrawFittedText(g, nmT, nm.toNearestInt(), juce::Justification::topLeft, 2, 0.85f);
        if (valid(sec.idea)) {
            auto fine = juce::Rectangle<float>(c.getRight() - 43, c.getY() + 21, 30, 30);
            fineButton(g, fine);
            const int idea = sec.idea;
            hit(fine, [this, idea, si] { ed.showOverlay(std::make_unique<MixFine>(ed, idea, si)); }, "Each instrument, one by one: its own fader, mute and solo, its short notes (in this section)");
            hit(nm, [this, idea, si] { ed.showOverlay(std::make_unique<MixFine>(ed, idea, si)); }, "Each instrument, one by one: its own fader, mute and solo, its short notes (in this section)");
        }
        // who is on each group here
        if (playedCache.find(si) == playedCache.end()) playedCache[si] = playedIn(d, si, false, &ed.proc.arrangement());
        const auto& pc = playedCache[si];
        std::array<std::vector<std::pair<juce::String, juce::Colour>>, 4> who; std::array<float, 4> lin {{0, 0, 0, 0}};
        auto addWho = [&] (int b, const juce::String& n, juce::Colour col, float level) {
            for (auto& w : who[(size_t) b]) if (w.first == n) return;
            who[(size_t) b].push_back({n, col}); lin[(size_t) b] = std::max(lin[(size_t) b], level);
        };
        for (int o : outputOrder(d)) {
            if (o >= kParts) continue;
            const int p = outputAt(d, o).part;
            if (p < 0 || p >= kParts || partDuplicate(p)) continue;
            const juce::Colour col (part(p).colour != 0 ? part(p).colour : 0xffFF9FD2u);
            const juce::String tn = scoreShort(s8(outputAt(d, o).track));
            const bool plays = pc[(size_t) p].role != Role::Rest;
            if (plays) addWho(busOf(plan, sec, p, 0, &pc[(size_t) p]), tn, col, proc.hostRack.levelPost(o));
            if (proc.secondPlaying(p) && sharedWithLead(plan, sec, p)) addWho(busOf(plan, sec, p, 2, nullptr), tn + " 2", col, proc.hostRack.levelPost(o));
        }
        if (sec.flourish >= 0 && si < (int) proc.arrangement().cells.size())
            for (int p : flourishPartsFor(plan, si, &proc.arrangement().cells[(size_t) si])) { float lv = 0; for (int o = 0; o < outputCount(d) && o < HostRack::kSlots; ++o) if (outputAt(d, o).part == p) lv = std::max(lv, proc.hostRack.levelPost(o)); addWho(2, scoreShort(part(p).name), juce::Colour(part(p).colour != 0 ? part(p).colour : 0xffFF9FD2u), lv); }
        {   // the percussion section beyond the orchestra's own
            bool any = false; for (auto& x : d.extra) if (x.perc >= 0 && !percIsWind(x.perc) && percChoice(plan, effSection(plan, si), x.perc).state == 1) any = true;
            if (any) { float lv = 0; for (int o = kParts; o < outputCount(d) && o < HostRack::kSlots; ++o) lv = std::max(lv, proc.hostRack.levelPost(o)); addWho(3, "Perc.", juce::Colour(0xff8FA6D8), lv); }
        }
        static const int order[4] = {1, 0, 2, 3};   // as the lights and the curves: Melody, Rhythm, Flourish, Percussion
        static const char* lab[4] = {"MELO", "RHYT", "FLOU", "PERC"};
        const float colW = (c.getWidth() - 20) / 4;
        bool labelled = false;
        for (int k = 0; k < 4; ++k) {
            const int b = order[k]; const bool has = !who[(size_t) b].empty();
            const float cx = c.getX() + 11 + colW * k + colW / 2;
            g.setColour(has ? juce::Colour(0xffD9CDBF) : faint.withAlpha(0.6f)); g.setFont(zetta(7, false, 0.1f));
            tDrawText(g, lab[k], juce::Rectangle<float>(cx - 23, c.getY() + 97, 46, 9), juce::Justification::centred);
            auto tr = juce::Rectangle<float>(cx - 3.5f, c.getY() + 119, 7, 262);
            Meter m;
            if (has && playing) { const int key = 40000 + si * 4 + b; m.show = true; m.l = m.r = meterFall(key, lin[(size_t) b]); m.peak = meterPeak(key); }
            else if (has) m.show = true;
            const float db = sec.busDb[(size_t) b];
            drawFader(g, tr, db, has, has ? (labelled ? 1 : 2) : 0, m, 26); labelled |= has;
            g.setFont(ui(10.5f)); g.setColour(has ? text : faint);
            tDrawText(g, has ? dbText(db) : U8("\xe2\x80\x94"), juce::Rectangle<float>(cx - 28, tr.getBottom() + 12, 56, 13), juce::Justification::centred);
            if (has) { paintWho(g, who[(size_t) b], cx, tr.getBottom() + 30, colW); faders.push_back({tr.expanded(16, 10), tr.getY(), tr.getBottom(), kBusId, b, si}); }
        }
    }
    void paintFlourish(juce::Graphics& g, juce::Rectangle<float> c, int f, const juce::String& where, juce::Colour sc) {
        faderFill() = sc; struct Back { ~Back() { faderFill() = juce::Colour(0xffE8B66B); } } back;
        const auto& d = proc.doc();
        plate(g, c, sc, false);
        g.setColour(sc); g.setFont(zetta(7, false, 0.22f)); tDrawText(g, "FLOURISH", juce::Rectangle<float>(c.getX() + 17, c.getY() + 19, c.getWidth() - 34, 9), juce::Justification::centredLeft);
        g.setColour(text); g.setFont(ui(15.0f, Weight::Semibold));
        tDrawFittedText(g, s8(builtInFlourishes()[(size_t) f].name), juce::Rectangle<float>(c.getX() + 17, c.getY() + 31, c.getWidth() - 34, 40).toNearestInt(), juce::Justification::topLeft, 2, 0.9f);
        juce::ignoreUnused(where);
        // who plays it (where it's first used)
        juce::String who; std::vector<std::pair<juce::String, juce::Colour>> whoList; std::vector<int> flParts;
        const auto& A = proc.arrangement();
        for (int si = 0; si < (int) d.plan.sections.size() && who.isEmpty(); ++si) if (d.plan.sections[(size_t) si].flourish == f && si < (int) A.cells.size())
            for (int p : flourishPartsFor(d.plan, si, &A.cells[(size_t) si])) { who << (who.isEmpty() ? "" : ", ") << part(p).name; whoList.push_back({scoreShort(part(p).name), juce::Colour(part(p).colour != 0 ? part(p).colour : 0xffFF9FD2u)}); flParts.push_back(p); }
        auto it = d.plan.flourishDb.find(f);
        const float db = it == d.plan.flourishDb.end() ? 0.0f : it->second;
        g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(zetta(7, false, 0.1f)); tDrawText(g, "VOL", juce::Rectangle<float>(c.getX(), c.getY() + 97, c.getWidth(), 9), juce::Justification::centred);
        auto tr = juce::Rectangle<float>(c.getCentreX() - 3.5f, c.getY() + 119, 7, 262);
        {   // 1.82.8: its meter: the sound of the instruments that play it (where the music is in one of its sections)
            float lin = 0; const int ns = nowSection();
            const bool here = ns >= 0 && ns < (int) d.plan.sections.size() && d.plan.sections[(size_t) ns].flourish == f;
            if (here) for (int p : flParts) for (int o = 0; o < outputCount(d) && o < HostRack::kSlots; ++o) if (outputAt(d, o).part == p) lin = std::max(lin, proc.hostRack.levelPost(o));
            Meter m; m.show = true; m.l = m.r = meterFall(31000 + f, lin); m.peak = meterPeak(31000 + f);
            drawFader(g, tr, db, true, 2, m);
        }
        g.setFont(ui(10.5f)); g.setColour(text);
        tDrawText(g, dbText(db), juce::Rectangle<float>(c.getCentreX() - 30, tr.getBottom() + 12, 60, 13), juce::Justification::centred);
        paintWho(g, whoList, c.getCentreX(), tr.getBottom() + 30, c.getWidth() - 24);
        faders.push_back({tr.expanded(30, 10), tr.getY(), tr.getBottom(), f, -1, -1});
    }
    // 1.2: the song by section, in the order they play, each in its Sections colour: its rhythm (or
    // ensemble) idea, its lead, its percussion, ideas on single bars, its flourish. An idea in several
    // sections shows in each (one balance: moving it in one moves it everywhere it plays). LIVE last.
    struct Item { bool flourish; int id; juce::String note; bool section = false; };   // 1.83: section: the section's own card (its four group faders)
    struct Group { juce::String name, where; juce::Colour colour; std::vector<Item> items; int si = -1; };
    std::vector<Group> songGroups() const {
        const auto& plan = proc.doc().plan;
        std::vector<Group> v;
        auto valid = [&] (int x) { return x >= 0 && x < ideaCount(plan); };
        auto others = [&] (int idea, int self, bool flourish) {   // the other sections it plays in
            juce::String o;
            for (int k = 0; k < (int) plan.sections.size(); ++k) {
                if (k == self) continue;
                const auto& q = plan.sections[(size_t) k];
                const bool in = flourish ? q.flourish == idea : (q.idea == idea || q.lead == idea || q.perc == idea);
                if (in) o << (o.isEmpty() ? "also in " : ", ") << s8(q.name);
            }
            return o;
        };
        for (int si = 0; si < (int) plan.sections.size(); ++si) {
            const auto& s = plan.sections[(size_t) si];
            Group gr; gr.name = s8(s.name); gr.colour = sectionColour(si); gr.si = si;
            gr.where = "bars " + juce::String(s.startBar + 1) + U8("\xe2\x80\x93") + juce::String(s.endBar);
            auto add = [&] (int idea, juce::String note) {
                if (!valid(idea)) return;
                for (auto& it : gr.items) if (!it.flourish && it.id == idea) return;
                const auto o = others(idea, si, false);
                if (o.isNotEmpty()) note << (note.isEmpty() ? "" : U8(" \xc2\xb7 ")) << o;
                gr.items.push_back({false, idea, note});
            };
            juce::ignoreUnused(add);
            gr.items.push_back({false, si, {}, true});   // 1.83: one card for the section: its idea and its lead together, four group faders (Melody, Rhythm, Flourish, Percussion)
            if (!gr.items.empty()) v.push_back(gr);
        }
        // 1.17: the idea you're trying (PLAY IT): its own column, so its faders reach what your keys play
        if (plan.liveFollow == -1 || proc.liveChoice.load() == -1 || plan.sections.empty()) {
            const auto& L = plan.live;
            Group gr; gr.name = "LIVE"; gr.colour = juce::Colour(0xffEDE2D8); gr.si = -2;
            gr.where = plan.liveFrom >= 0 && plan.liveFrom < (int) plan.sections.size() ? U8("trying it \xc2\xb7 mixed with ") + s8(plan.sections[(size_t) plan.liveFrom].name) : juce::String("trying it");
            for (int idea : {L.idea, L.lead, L.perc}) { if (!valid(idea)) continue; bool dup = false; for (auto& it : gr.items) dup |= it.id == idea; if (!dup) gr.items.push_back({false, idea, {}}); }
            if (!gr.items.empty()) v.insert(v.begin(), gr);   // first, where you see it
        }
        return v;
    }
};

std::unique_ptr<View> makeMixer(BatutaEditor& e) { return std::make_unique<MixerView>(e); }

// 1.23: open the 24-track window on an idea in a section (tests and screenshots)
void openMixFine(BatutaEditor& e, int idea, int si) { e.showOverlay(std::make_unique<MixFine>(e, idea, si)); }
void setMixerMeterFake(std::function<float(int)> f) { meterFake() = std::move(f); meterStates().clear(); }
void setMixFinePercFirst(bool b) { mixFinePercFirstRef() = b; }
