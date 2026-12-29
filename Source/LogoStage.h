// 1.30 · The logo stage: the Stage window drawn as Batuta's logo. The logo's seats set into a dark walnut
// stage, a fine gold line for each riser, the podium and the baton. When a part plays, a warm stage light comes
// on over its seats and they light in the part's colour.
//
// Everything is placed in the same 1536 x 1024 picture space as the hall photo, so the camera (hallPoint,
// zoom, the family glides), the cards and the clicks work the same on both skins.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "core/Model.h"
#include "BinaryData.h"
#include <array>
#include <vector>
#include <cmath>

namespace logostage {

struct Seat { float x, y, r; };   // picture space (1536 x 1024)

// the stage plan (metres; the podium at 0,0, the back toward -z) mapped into the picture
constexpr float S = 52.0f, CX = 768.0f, PODY = 662.0f;   // the whole stage between the header and the song strip
inline juce::Point<float> toPic(float x, float z) { return {CX + x * S, PODY + z * S}; }
constexpr float RowR[6] = {3.0f, 4.15f, 5.3f, 6.6f, 7.85f, 9.1f};

// row, part, seats, from-angle, to-angle (0 = straight out from the podium, minus = left), as in the logo:
// strings in front, winds in the middle, brass right and percussion left at the back, harp and keys on the left
struct Wedge { int row, part, n; float a0, a1; };
inline const std::vector<Wedge>& wedges() {
    using namespace bt;
    static const std::vector<Wedge> w = {
        {1, V1, 4, -100, -52}, {1, V2, 3, -40, -14}, {1, Va, 3, -2, 24}, {1, Vc, 4, 42, 100},
        {2, V1, 5, -101, -51}, {2, V2, 4, -42, -10}, {2, Va, 4, -1, 33}, {2, Vc, 4, 46, 101},
        {3, V1, 5, -102, -54}, {3, V2, 5, -46, -8}, {3, Va, 3, 0, 26}, {3, Cb, 6, 40, 102},
        {4, Hp, 1, -98, -98}, {4, Fr1, 1, -84, -84}, {4, Fr2, 1, -70, -70}, {4, Fl, 3, -36, -10}, {4, Ob, 3, 10, 36}, {4, Hn, 4, 52, 98},
        {5, Pn1, 1, -97, -97}, {5, Pn2, 1, -82, -82}, {5, Gl, 1, -66, -66}, {5, Cl, 3, -36, -10}, {5, Bn, 3, 10, 36}, {5, Tp, 3, 50, 72}, {5, Tb, 3, 80, 100},
        {6, Bd, 1, -96, -96}, {6, Cy, 1, -84, -84}, {6, Tm, 1, -72, -72}, {6, Sn, 1, -60, -60}, {6, Ti, 2, -30, -16}, {6, Tu, 1, 40, 40}};
    return w;
}

inline const std::array<std::vector<Seat>, bt::kParts>& seats() {
    static const std::array<std::vector<Seat>, bt::kParts> s = [] {
        std::array<std::vector<Seat>, bt::kParts> out;
        for (const auto& w : wedges()) {
            const float r = RowR[w.row - 1];
            for (int k = 0; k < w.n; ++k) {
                const float a = juce::degreesToRadians(w.n > 1 ? w.a0 + (w.a1 - w.a0) * k / (w.n - 1) : w.a0);
                const auto p = toPic(r * std::sin(a), -r * std::cos(a));
                float rad = (0.24f + 0.03f * w.row) * S * 0.86f;   // 1.33: slightly smaller seats, finer
                if (w.n == 1) rad *= 1.25f;    // a single player (harp, a piano, timpani...): a slightly larger seat
                out[(size_t) w.part].push_back({p.x, p.y, rad});
            }
        }
        return out;
    }();
    return s;
}

// where a part is: the middle of its seats
inline juce::Point<float> pin(int p) {
    const auto& v = seats()[(size_t) juce::jlimit(0, bt::kParts - 1, p)];
    if (v.empty()) return {CX, PODY - 300};
    float x = 0, y = 0; for (auto& s : v) { x += s.x; y += s.y; }
    return {x / v.size(), y / v.size()};
}
// which side its name tag goes
inline char labelSide(int p) { const auto c = pin(p); return c.x < CX - 200 ? 'L' : c.x > CX + 200 ? 'R' : 'U'; }
inline juce::Rectangle<float> podium() { const auto c = toPic(0, 0.15f); return juce::Rectangle<float>(1.05f * S, 0.6f * S).withCentre(c); }

inline juce::Colour gold() { return juce::Colour(0xffE8C27A); }
inline juce::Colour warmMix(juce::Colour c, float t) { return c.interpolatedWith(juce::Colour(0xffE8B070), t); }

// the stage without its lights, drawn once at twice the picture size (sharp when the camera moves in)
inline const juce::Image& stageImage() {
    static const juce::Image img = [] {
        const float k = 2.0f;
        juce::Image im(juce::Image::RGB, (int) (1536 * k), (int) (1024 * k), true);
        juce::Graphics g(im);
        g.addTransform(juce::AffineTransform::scale(k));
        g.fillAll(juce::Colour(0xff0B0604));
        const auto floor = juce::ImageCache::getFromMemory(BinaryData::logo_floor_jpg, BinaryData::logo_floor_jpgSize);
        if (floor.isValid()) g.drawImage(floor, juce::Rectangle<float>(0, 0, 1536, 1024));
        // the risers: fine gold lines, like engraving
        const float rr[4] = {5.95f, 7.22f, 8.5f, 9.75f}, op[4] = {0.22f, 0.20f, 0.18f, 0.32f};
        for (int i = 0; i < 4; ++i) {
            juce::Path p;
            for (int a = -106; a <= 106; a += 2) {
                const float ar = juce::degreesToRadians((float) a);
                const auto q = toPic(rr[i] * std::sin(ar), -rr[i] * std::cos(ar));
                if (a == -106) p.startNewSubPath(q); else p.lineTo(q);
            }
            g.setColour(gold().withAlpha(op[i])); g.strokePath(p, juce::PathStrokeType(i == 3 ? 2.2f : 1.5f));
        }
        // every seat: a small brass-rimmed disc set into the stage (the logo's dots)
        for (int p = 0; p < bt::kParts; ++p)
            for (auto& s : seats()[(size_t) p]) {
                const auto r = juce::Rectangle<float>(s.r * 2, s.r * 2).withCentre({s.x, s.y});
                g.setColour(juce::Colour(0xff2a1a10).withAlpha(0.55f)); g.fillEllipse(r);
                g.setColour(gold().withAlpha(0.38f)); g.drawEllipse(r, 1.2f);
                g.setColour(juce::Colour(0xffEADBC8).withAlpha(0.16f)); g.fillEllipse(r.reduced(s.r * 0.45f));
            }
        // the podium: wood with a brass edge
        const auto pd = podium();
        g.setColour(juce::Colour(0xff5a3a22)); g.fillRoundedRectangle(pd, 4.0f);
        g.setColour(gold()); g.drawRoundedRectangle(pd, 4.0f, 1.6f);
        return im;
    }();
    return img;
}

} // namespace logostage
