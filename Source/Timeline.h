// Shared by the windows with a timeline: beats <-> x, the bar ruler, chords.
#pragma once
#include "Editor.h"

struct TimeMap {
    float x = 0, w = 100; double start = 0, len = 32;
    float xOf(double beat) const { return x + (float) ((beat - start) / len) * w; }
    double beatAt(float px) const { return start + (double) ((px - x) / w) * len; }
    bool visible(double a, double b) const { return b > start && a < start + len; }
};

namespace tl {
using namespace look;

// 1.28: how far a timeline goes: the song and 4 empty bars after it, room to draw, record or drag past the end
// (the song grows when something goes there; before, nothing could go past the song's last bar)
constexpr int kSpareBars = 4;
inline double viewTotal(const bt::Song& s) { return std::max(4.0, s.length() + kSpareBars * s.barLen(std::max(0, s.bars - 1))); }
// 1.28: a section's length; longer than what's left of the song: the song grows (before, it stopped at the last bar)
// 1.41: a section longer or shorter moves the music with it, as in the score: longer adds empty bars at its end
// (everything after moves later), shorter takes its last bars out (everything after moves earlier)
inline void resizeSection(bt::Doc& d, int i, int bars) {
    if (i < 0 || i >= (int) d.plan.sections.size()) return;
    const auto& sc = d.plan.sections[(size_t) i];
    const int cur = sc.endBar - sc.startBar, end = sc.endBar;
    bars = std::max(1, bars);
    if (bars > cur) bt::insertEmptyBars(d, end, bars - cur);
    else if (bars < cur && d.song.bars > cur - bars) bt::deleteBars(d, end - (cur - bars), cur - bars);
}
inline void lengthenSection(bt::Doc& d, int i, int bars) {
    if (i < 0 || i >= (int) d.plan.sections.size()) return;
    const int need = d.plan.sections[(size_t) i].startBar + std::max(1, bars);
    if (need > d.song.bars) {
        d.song.bars = need; bt::analyse(d.song); d.expr.fit(d.song.length());
        d.plan.sections.back().endBar = need;   // the last section reaches the new end (the ones before it keep theirs)
    }
    bt::setSectionLength(d.plan, d.song, i, bars);
}
inline void fitView(TimeMap& t, const bt::Song& s, double wantLen = 32) {
    const double total = viewTotal(s);
    t.len = std::min(total, std::max(4.0, t.len <= 0 ? wantLen : t.len));
    t.start = juce::jlimit(0.0, std::max(0.0, total - t.len), t.start);
}
inline void zoom(TimeMap& t, const bt::Song& s, double factor, double anchorBeat) {
    const double total = viewTotal(s);
    const double nl = juce::jlimit(2.0, total, t.len * factor);
    const double rel = (anchorBeat - t.start) / t.len;
    t.len = nl;
    t.start = juce::jlimit(0.0, std::max(0.0, total - nl), anchorBeat - rel * nl);
}
inline void scroll(TimeMap& t, const bt::Song& s, double beats) {
    t.start = juce::jlimit(0.0, std::max(0.0, viewTotal(s) - t.len), t.start + beats);
}

// bar numbers (and the selection), at y, height h
// 1.65: the tempo changes (learned from the DAW or set by you) as marks: a line and "150 BPM"
inline void tempoMarks(juce::Graphics& g, const TimeMap& t, const bt::Song& s, float y, float h, juce::Colour col = juce::Colour(0xffFFB86B), float labelY = -1, float labelDx = 3,
                       const std::vector<juce::Rectangle<float>>& avoid = {}, juce::Colour bg = juce::Colours::transparentBlack) {
    float lastRight = -1e9f;
    for (size_t i = 0; i < s.tempo.size(); ++i) {   // 1.65: the tempo changes (learned from the DAW or set) show on the ruler
        const auto& tp = s.tempo[i];
        if (std::abs(tp.bpm - (i > 0 ? s.tempo[i - 1].bpm : s.bpm)) < 0.6) continue;
        if (!t.visible(tp.beat, tp.beat + 1)) continue;
        const float x = t.xOf(tp.beat);
        g.setColour(col); g.drawVerticalLine((int) x, y, y + h);
        if (labelY < -1.5f) continue;   // the Sections ruler: the tempo lane under it has the number
        // 1.66: just the number (a ramp ends with a tilde), clear of the section names and of the label before it
        const auto f = mono(9.5f);
        const juce::String txt = juce::String((int) std::lround(tp.bpm)) + (tp.ramp ? juce::String("~") : juce::String());
        const float w = textWidth(f, txt) + 6;
        auto r = juce::Rectangle<float>(x + labelDx, labelY >= 0 ? labelY : y, w, labelY >= 0 ? 12.0f : h * 0.5f);
        for (int pass = 0; pass < 3; ++pass) for (auto& av : avoid) if (av.intersects(r)) r.setX(av.getRight() + 3);
        if (r.getX() < lastRight + 4 || r.getRight() > t.x + t.w) continue;   // no room: the line alone
        lastRight = r.getRight();
        if (!bg.isTransparent()) { g.setColour(bg); g.fillRoundedRectangle(r, 2); }
        g.setColour(col); g.setFont(f);
        tDrawText(g, txt, r.withTrimmedLeft(3), juce::Justification::centredLeft);
    }
}
inline void ruler(juce::Graphics& g, const TimeMap& t, const bt::Song& s, float y, float h, int selFrom, int selTo, bool plain = false) {
    if (!plain) track(g, {t.x - 2, y, t.w + 4, h}, 6);
    // 1.70 (plain): as the Sections mockup: just the bar numbers, every other one when the bars are narrow
    const float barW = s.bars > 0 ? t.xOf(s.barStart(1)) - t.xOf(s.barStart(0)) : 30.0f;
    for (int b = 0; b < s.bars + kSpareBars; ++b) {
        const double a = s.barStart(b), e = s.barStart(b + 1);
        if (!t.visible(a, e)) continue;
        const float xa = t.xOf(a), xb = t.xOf(e);
        if (b >= s.bars) {   // 1.28: past the end: empty bars to go on into, faint
            g.setColour(line2.withAlpha(0.35f)); g.drawVerticalLine((int) xa, y + h * 0.45f, y + h);
            if (xb - xa > 14) { g.setColour(dim.withAlpha(0.45f)); g.setFont(mono(9.5f)); tDrawText(g, juce::String(b + 1), juce::Rectangle<float>(xa + 3, y, 40, h), juce::Justification::centredLeft); }
            continue;
        }
        if (b >= selFrom && b < selTo && selFrom >= 0) {
            g.setColour(audio.withAlpha(0.16f)); g.fillRect(juce::Rectangle<float>(xa, y, xb - xa, h).getIntersection({t.x, y, t.w, h}));
        }
        if (plain) {
            if (barW >= 26 || b % 2 == 0) { g.setColour(b >= selFrom && b < selTo ? juce::Colour(0xff7FE6FF) : juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, juce::String(b + 1), juce::Rectangle<float>(xa + 2, y, 40, h), juce::Justification::centredLeft); }
            continue;
        }
        g.setColour(line2.withAlpha(0.8f)); g.drawVerticalLine((int) xa, y + h * 0.45f, y + h);
        if (xb - xa > 14 || b % 4 == 0) { g.setColour(b >= selFrom && b < selTo ? juce::Colour(0xff7FE6FF) : dim); g.setFont(mono(9.5f)); tDrawText(g, juce::String(b + 1), juce::Rectangle<float>(xa + 3, y, 40, h), juce::Justification::centredLeft); }
        if (s.numAt(b) != (b > 0 ? s.numAt(b - 1) : s.num) || s.denAt(b) != (b > 0 ? s.denAt(b - 1) : s.den) || b == 0) {
            if (b > 0) { g.setColour(midi); g.setFont(mono(8.5f)); tDrawText(g, juce::String(s.numAt(b)) + "/" + juce::String(s.denAt(b)), juce::Rectangle<float>(xa + 18, y, 40, h), juce::Justification::centredLeft); }
        }
    }
    tempoMarks(g, t, s, y, h, juce::Colour(0xffFFB86B), -2);
    if (selFrom >= 0) {
        const float xa = std::max(t.x, t.xOf(s.barStart(selFrom))), xb = std::min(t.x + t.w, t.xOf(s.barStart(selTo)));
        if (xb > xa) { g.setColour(audio.withAlpha(0.7f)); g.drawRoundedRectangle(juce::Rectangle<float>(xa, y, xb - xa, h).reduced(0.5f), 4, 1); }
    }
}
// LOOP: the bars Batuta's own playback goes round, a yellow bar over the ruler
inline void loopBar(juce::Graphics& g, const TimeMap& t, bool on, double a, double b, float y) {
    if (!on || b <= a || !t.visible(a, b)) return;
    const float xa = std::max(t.x, t.xOf(a)), xb = std::min(t.x + t.w, t.xOf(b));
    g.setColour(juce::Colour(0xffFFC94A).withAlpha(0.85f)); g.fillRoundedRectangle(xa, y, xb - xa, 3, 1.5f);
}
inline void playhead(juce::Graphics& g, const TimeMap& t, double beat, float y0, float y1, bool live, juce::Colour col = text) {
    if (beat < t.start || beat > t.start + t.len) return;
    const float x = t.xOf(beat);
    g.setColour(live ? col : col.withAlpha(0.45f));
    g.fillRect(x - 0.75f, y0, 1.5f, y1 - y0);
    if (live) { juce::Path p; p.addTriangle(x - 5, y0, x + 5, y0, x, y0 + 6); g.fillPath(p); }
}
} // namespace tl
