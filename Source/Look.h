// Batuta's drawing helpers on top of Sonotation's theme: the same midnight look
// and instrument colours, plus Batuta's mark.
#pragma once
#include "Theme.h"
#include "core/Model.h"

#define U8(s) juce::String(juce::CharPointer_UTF8(s))

namespace look {
using namespace theme;

inline juce::String s8(const std::string& s) { return juce::String::fromUTF8(s.c_str()); }
inline juce::Colour partColour(int p) { return juce::Colour(bt::part(p).colour); }
// note names as your DAW shows them: middle C (60) = C3 by default (Logic, Cubase, Kontakt: key switches read C0,
// C#0...); 1.42: C4 or C5 if your DAW names it so (song menu > Note names)
inline juce::String noteNameLogic(int m) {
    static const char* n[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return juce::String(n[((m % 12) + 12) % 12]) + juce::String((int) std::floor(m / 12.0) - 2 + (bt::middleCOctave() - 3));
}

// The Batuta mark (logo v2): four cyan arcs, a coral baton rising from a coral pivot.
inline void batutaMark(juce::Graphics& g, juce::Rectangle<float> r, bool glowing = true) {
    const float s = r.getWidth() / 64.0f;
    auto T = juce::AffineTransform::scale(s).translated(r.getX(), r.getY());
    juce::Path arcs = juce::Drawable::parseSVGPath("M24 46 A8 8 0 0 1 40 46 M17 46 A15 15 0 0 1 47 46 M10 46 A22 22 0 0 1 54 46 M3 46 A29 29 0 0 1 61 46");
    arcs.applyTransform(T);
    juce::Path arcStroke;
    juce::PathStrokeType(4.4f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(arcStroke, arcs);
    if (glowing) juce::DropShadow(juce::Colour(0xff4FD8FF).withAlpha(0.8f), (int) (5 * s) + 2, {0, 0}).drawForPath(g, arcStroke);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3EC4EE), 0, r.getY() + 46 * s, juce::Colour(0xffC8F3FF), 0, r.getY() + 17 * s, false));
    g.fillPath(arcStroke);
    juce::Path baton; baton.startNewSubPath(32, 46); baton.lineTo(49, 7); baton.applyTransform(T);
    juce::Path batonStroke;
    juce::PathStrokeType(3.4f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(batonStroke, baton);
    if (glowing) juce::DropShadow(juce::Colour(0xffFF7A66).withAlpha(0.9f), (int) (5 * s) + 2, {0, 0}).drawForPath(g, batonStroke);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffFF7A66), r.getX() + 32 * s, r.getY() + 46 * s, juce::Colour(0xffFFE1DA), r.getX() + 49 * s, r.getY() + 7 * s, false));
    g.fillPath(batonStroke);
    if (glowing) { g.setColour(juce::Colours::white); g.fillEllipse(juce::Rectangle<float>(3.6f * s, 3.6f * s).withCentre({r.getX() + 49 * s, r.getY() + 7 * s})); }
    auto pivot = juce::Rectangle<float>(12 * s, 12 * s).withCentre({r.getX() + 32 * s, r.getY() + 46 * s});
    if (glowing) { juce::Path pv; pv.addEllipse(pivot); juce::DropShadow(juce::Colour(0xffFF7A66).withAlpha(0.9f), (int) (8 * s) + 2, {0, 0}).drawForPath(g, pv); }
    g.setColour(juce::Colour(0xffFF7A66)); g.fillEllipse(pivot);
}

// 1.9 the mark: the orchestra's seating plan as seats, the podium in the middle and the baton
// rising from it (C4), white with its glow inside Batuta. viewBox 112 x 76 like the brand files.
inline void hallMark(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour col = juce::Colours::white, bool glowing = true) {
    const float s = juce::jmin(r.getWidth() / 112.0f, r.getHeight() / 76.0f);
    const float ox = r.getCentreX() - 56 * s + 6 * s, oy = r.getCentreY() - 38 * s - 18 * s;
    auto P = [&] (float x, float y) { return juce::Point<float>(ox + x * s, oy + y * s); };
    const float cx = 50, cy = 84;
    const float rows[4][2] = {{14, 21}, {25, 32}, {36, 43}, {47, 54}};
    const std::vector<std::vector<float>> cuts = {{90}, {55, 90, 125}, {40, 72, 108, 140}, {30, 58, 90, 122, 150}};
    const float ang = 62.0f * juce::MathConstants<float>::pi / 180.0f, len = 60;
    const float ca = std::cos(ang), sa = std::sin(ang), w = 2.4f;
    juce::Path seats;
    for (int i = 0; i < 4; ++i) {
        const float rr = (rows[i][0] + rows[i][1]) / 2; const int n = 6 + i * 4; const float rad = (2.2f + i * 0.25f) * 1.15f;
        for (int j = 0; j <= n; ++j) {
            const float a = 4 + 172.0f * j / n;
            bool skip = false; for (float c : cuts[(size_t) i]) skip |= std::abs(a - c) < 4;
            if (skip) continue;
            const float ar = a * juce::MathConstants<float>::pi / 180.0f;
            const float px = cx + rr * std::cos(ar), py = cy - rr * std::sin(ar);
            const float t = juce::jlimit(0.0f, len, (px - cx) * ca - (py - cy) * sa);
            if (std::hypot(px - (cx + t * ca), py - (cy - t * sa)) < rad + w / 2 + 1.6f) continue;   // the seats make room for the baton
            const auto c = P(px, py); seats.addEllipse(c.x - rad * s, c.y - rad * s, rad * 2 * s, rad * 2 * s);
        }
    }
    juce::Path baton;
    { const auto a = P(cx + 3 * ca, cy - 6), b = P(cx + len * ca, cy - len * sa); baton.startNewSubPath(a); baton.lineTo(b); }
    juce::Path bs; juce::PathStrokeType(w * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(bs, baton);
    seats.addPath(bs);
    { const auto a = P(cx - 5, cy - 6); seats.addRoundedRectangle(a.x, a.y, 10 * s, 6 * s, 0.8f * s); }
    if (glowing) juce::DropShadow(col.withAlpha(0.55f), juce::jmax(2, (int) (5 * s)), {0, 0}).drawForPath(g, seats);
    g.setGradientFill(juce::ColourGradient(col.darker(0.18f), 0, P(0, cy).y, col, 0, P(0, cy - 54).y, false));
    g.fillPath(seats);
}

inline void dot(juce::Graphics& g, juce::Point<float> c, float radius, juce::Colour col, float glowAmount = 0.6f) {
    if (glowAmount > 0) {
        juce::Path p; p.addEllipse(juce::Rectangle<float>(radius * 2, radius * 2).withCentre(c));
        juce::DropShadow(col.withAlpha(glowAmount), (int) (radius * 2.5f) + 1, {0, 0}).drawForPath(g, p);
    }
    g.setColour(col); g.fillEllipse(juce::Rectangle<float>(radius * 2, radius * 2).withCentre(c));
}

// A rounded tag with a tinted border: role cells, small labels.
inline void tag(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, juce::Colour c, bool strong = false, float textSize = 8.0f, const juce::String& right = {}) {
    if (t.equalsIgnoreCase("REST")) {   // nobody plays here: a faint dot, so the cells that play stand out
        g.setColour(strong ? c.withAlpha(0.7f) : line2); g.fillEllipse(juce::Rectangle<float>(4.5f, 4.5f).withCentre(r.getCentre()));
        if (strong) { g.setColour(c.withAlpha(0.5f)); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1); }
        return;
    }
    g.setColour(c.withAlpha(strong ? 0.24f : 0.12f)); g.fillRoundedRectangle(r, 4);
    g.setColour(c.withAlpha(strong ? 0.85f : 0.45f)); g.drawRoundedRectangle(r.reduced(0.5f), 4, 1);
    g.setColour(text); g.setFont(ui(juce::jlimit(10.0f, 12.0f, textSize + 3.0f), Weight::Semibold));
    tDrawText(g, sentence(t), r.reduced(9, 0), juce::Justification::centredLeft, true);
    if (right.isNotEmpty()) { g.setColour(muted); g.setFont(ui(10.5f)); tDrawText(g, right, r.reduced(9, 0), juce::Justification::centredRight, true); }
}

// 1.70: a soft elliptical light (CSS radial-gradient(rx ry at cx cy, c a, transparent stop)), clipped to r
inline void ellipseLight(juce::Graphics& g, juce::Rectangle<float> clip, float radius, float cx, float cy, float rx, float ry, juce::Colour c, float stop = 0.72f) {
    juce::Graphics::ScopedSaveState ss(g);
    juce::Path cl; cl.addRoundedRectangle(clip, radius); g.reduceClipRegion(cl);
    g.addTransform(juce::AffineTransform::scale(1.0f, ry / rx, cx, cy));
    juce::ColourGradient cg(c, cx, cy, c.withAlpha(0.0f), cx + rx, cy, true);
    cg.addColour(stop, c.withAlpha(0.0f));
    g.setGradientFill(cg); g.fillEllipse(cx - rx, cy - rx, 2 * rx, 2 * rx);
}
inline juce::Rectangle<float> panelBox(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title) {
    glassPanel(g, r, 8);
    if (title.isNotEmpty()) {
        // 1.70: a panel's name is a heading: 15, bold, as written
        g.setColour(text); g.setFont(ui(15.0f, Weight::Semibold));
        tDrawFittedText(g, title, r.reduced(18, 0).withHeight(36).translated(0, 4).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
        return r.reduced(18, 0).withTrimmedTop(40).withTrimmedBottom(14);
    }
    return r.reduced(18, 14);
}
inline void bodyText(juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, float size = 12.0f, juce::Colour c = muted) {
    g.setColour(c); g.setFont(ui(size <= 12.2f ? 10.5f : 12.0f));   // 1.70: running text on the type scale (small 10.5, body 12)
    tDrawFittedText(g, t, r.toNearestInt(), juce::Justification::topLeft, 12, 1.0f);
}

// a drum's "marcato" is an accent
inline juce::String artLabel(int part, bt::Art a) { return juce::String(bt::artNameFor(part, a)); }

inline juce::Colour roleColour(bt::Role r) {
    using bt::Role;
    switch (r) {
        case Role::Melody: return midi;
        case Role::Counter: return juce::Colour(0xffFFB38A);
        case Role::Harmony: return juce::Colour(0xffFACEA7);
        case Role::Bass: return juce::Colour(0xffB45BC8);
        case Role::Pad: return juce::Colour(0xffFFD45E);
        case Role::Rhythm: return juce::Colour(0xffF0BB8D);
        case Role::Colour: return juce::Colour(0xffEBD1FF);
        case Role::AsWritten: return juce::Colour(0xffE9E2CF);
        case Role::SecondVoice: return juce::Colour(0xff8EE8D2);
        case Role::Countermelody: return juce::Colour(0xffFF9FD0);
        default: return faint;
    }
}
// a conductor's mark for a shape: hairpins, fp, sfz (yellow: Batuta's, cyan: yours)
inline void shapeMarkDraw(juce::Graphics& g, juce::Rectangle<float> r, bt::Shape k, bool mine) {
    const auto c = mine ? juce::Colour(0xff7FE6FF) : juce::Colour(0xffFFC94A);
    g.setColour(c);
    const float x1 = r.getX() + 2, x2 = r.getRight() - 2, cy = r.getCentreY(), h = std::min(7.0f, r.getHeight() / 2);
    juce::Path p;
    auto open = [&] (float a, float b) { p.startNewSubPath(b, cy - h); p.lineTo(a, cy); p.lineTo(b, cy + h); };   // < from a to b
    auto close = [&] (float a, float b) { p.startNewSubPath(a, cy - h); p.lineTo(b, cy); p.lineTo(a, cy + h); };
    auto word = [&] (const juce::String& t, float x) { g.setFont(juce::Font(juce::FontOptions("Georgia", 13.0f, juce::Font::bold | juce::Font::italic))); tDrawText(g, t, juce::Rectangle<float>(x, r.getY() - 2, 40, r.getHeight() + 4), juce::Justification::centredLeft); };
    switch (k) {
        case bt::Shape::Cresc: open(x1, x2); break;
        case bt::Shape::Dim: close(x1, x2); break;
        case bt::Shape::Swell: { const float m = (x1 + x2) / 2; open(x1, m); close(m, x2); break; }
        case bt::Shape::FpCresc: word("fp", x1); if (x2 - x1 > 40) open(x1 + 22, x2); break;
        case bt::Shape::Sfz: word("sfz", x1); break;
        case bt::Shape::Pulse: { const int n = std::max(1, (int) ((x2 - x1) / 22)); for (int i = 0; i < n; ++i) { const float a = x1 + (x2 - x1) * i / n, b = x1 + (x2 - x1) * (i + 1) / n, m = (a + b) / 2; p.startNewSubPath(a, cy); p.quadraticTo(m, cy - h, b, cy); } break; }
        default: break;
    }
    g.strokePath(p, juce::PathStrokeType(1.4f));
}

// a double arrow: <-> (time) or up-down (notes), for the zoom buttons
inline void zoomArrows(juce::Graphics& g, juce::Rectangle<float> r, bool vertical, juce::Colour c) {
    const auto m = r.getCentre(); const float a = 8, h = 3.5f;
    juce::Path p, t;
    if (!vertical) {
        p.startNewSubPath(m.x - a, m.y); p.lineTo(m.x + a, m.y);
        t.addTriangle(m.x - a - 1, m.y, m.x - a + h, m.y - h, m.x - a + h, m.y + h); t.addTriangle(m.x + a + 1, m.y, m.x + a - h, m.y - h, m.x + a - h, m.y + h);
    } else {
        p.startNewSubPath(m.x, m.y - a); p.lineTo(m.x, m.y + a);
        t.addTriangle(m.x, m.y - a - 1, m.x - h, m.y - a + h, m.x + h, m.y - a + h); t.addTriangle(m.x, m.y + a + 1, m.x - h, m.y + a - h, m.x + h, m.y + a - h);
    }
    g.setColour(c); g.strokePath(p, juce::PathStrokeType(1.4f)); g.fillPath(t);
}
inline juce::Colour sectionColour(int i) {
    static const juce::uint32 c[] = {0xffB69CFF, 0xffFFBE5C, 0xffFFD45E, 0xffFF6B5E, 0xff3FD59B, 0xff8EA6FF, 0xffEC5A92, 0xff4FD8FF};
    return juce::Colour(c[((i % 8) + 8) % 8]);
}
} // namespace look

// 1.24: the typography check names where each text is drawn (file:line), so a text that doesn't fit is found at once
#define label(...) (typo::site(__FILE__, __LINE__), label(__VA_ARGS__))
#define labelFit(...) (typo::site(__FILE__, __LINE__), labelFit(__VA_ARGS__))
#define tag(...) (typo::site(__FILE__, __LINE__), tag(__VA_ARGS__))
#define chip(...) (typo::site(__FILE__, __LINE__), chip(__VA_ARGS__))
#define heading(...) (typo::site(__FILE__, __LINE__), heading(__VA_ARGS__))
#define sectionTitle(...) (typo::site(__FILE__, __LINE__), sectionTitle(__VA_ARGS__))
#define bodyText(...) (typo::site(__FILE__, __LINE__), bodyText(__VA_ARGS__))
#define tDrawText(...) (typo::site(__FILE__, __LINE__), tDrawText(__VA_ARGS__))
#define tDrawFittedText(...) (typo::site(__FILE__, __LINE__), tDrawFittedText(__VA_ARGS__))
