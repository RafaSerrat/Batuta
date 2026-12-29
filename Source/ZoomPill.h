// 1.3: the zoom control from Sonotation 0.9.3, everywhere Batuta zooms: a pill over the view, - at one end and + at
// the other, a lit track and a puck to drag. Horizontal zooms in time, vertical in pitch (how many notes you see).
// 0 = everything, 1 = closest. The view sets it from its own zoom (scroll, pinch and the keys move it too).
#pragma once
#include "Look.h"

class ZoomPill : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit ZoomPill(bool isVertical) : vertical(isVertical) { setRepaintsOnMouseActivity(true); setWantsKeyboardFocus(false); setMouseClickGrabsKeyboardFocus(false); }
    std::function<void(float)> onChange;
    void setValue(float v) { v = juce::jlimit(0.0f, 1.0f, v); if (std::abs(v - value) > 1e-4f && !dragging) { value = v; repaint(); } }
    float getValue() const { return value; }
    bool onPaper = false;   // 1.9: on the Podium's cream paper it is drawn in ink
    void paint(juce::Graphics& g) override {
        // 1.9: thin and white, as in the mockup: a hairline, a small dot, a - and a +
        auto r = getLocalBounds().toFloat();
        const auto col = onPaper ? juce::Colour(0xff2A1A0E) : juce::Colours::white;
        const float a = isMouseOver() || dragging ? 0.95f : 0.7f;
        auto t = track();
        const float c = vertical ? r.getCentreX() : r.getCentreY();
        g.setColour(col.withAlpha(a));
        if (vertical) {
            g.fillRect(c - 3.0f, r.getBottom() - 9, 6.0f, 1.0f);
            g.fillRect(c - 3.0f, r.getY() + 8, 6.0f, 1.0f); g.fillRect(c - 0.5f, r.getY() + 5.5f, 1.0f, 6.0f);
            g.setColour(col.withAlpha(a * 0.35f)); g.fillRect(c - 0.5f, t.getY(), 1.0f, t.getHeight());
            const float y = t.getBottom() - value * t.getHeight();
            g.setColour(col.withAlpha(a)); g.fillRect(c - 0.5f, y, 1.0f, t.getBottom() - y);
            g.setColour(col); g.fillEllipse(c - 4, y - 4, 8, 8);
        } else {
            g.fillRect(r.getX() + 5, c - 0.5f, 6.0f, 1.0f);
            g.fillRect(r.getRight() - 11, c - 0.5f, 6.0f, 1.0f); g.fillRect(r.getRight() - 8.5f, c - 3.0f, 1.0f, 6.0f);
            g.setColour(col.withAlpha(a * 0.35f)); g.fillRect(t.getX(), c - 0.5f, t.getWidth(), 1.0f);
            const float x = t.getX() + value * t.getWidth();
            g.setColour(col.withAlpha(a)); g.fillRect(t.getX(), c - 0.5f, x - t.getX(), 1.0f);
            g.setColour(col); g.fillEllipse(x - 4, c - 4, 8, 8);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        auto r = getLocalBounds().toFloat();
        const bool minus = vertical ? e.position.y > r.getBottom() - 18 : e.position.x < r.getX() + 18;
        const bool plus = vertical ? e.position.y < r.getY() + 18 : e.position.x > r.getRight() - 18;
        if (minus || plus) value = juce::jlimit(0.0f, 1.0f, value + (plus ? 0.1f : -0.1f));
        else { value = valueAt(e.position); dragging = true; }
        repaint();
        if (onChange) onChange(value);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (!dragging) return; value = valueAt(e.position); repaint(); if (onChange) onChange(value); }
    void mouseUp(const juce::MouseEvent&) override { dragging = false; }
private:
    bool vertical, dragging = false;
    float value = 0;
    juce::Rectangle<float> track() const { auto r = getLocalBounds().toFloat(); return vertical ? r.reduced(0, 18) : r.reduced(18, 0); }
    float valueAt(juce::Point<float> p) const {
        auto t = track();
        return vertical ? juce::jlimit(0.0f, 1.0f, (t.getBottom() - p.y) / t.getHeight()) : juce::jlimit(0.0f, 1.0f, (p.x - t.getX()) / t.getWidth());
    }
};

// the mapping both ways: how much of the whole you see <-> 0..1 (log, so each step feels the same)
inline float zoomValue(double shown, double whole, double closest) {
    if (whole <= closest) return 0.0f;
    return (float) juce::jlimit(0.0, 1.0, std::log(whole / std::max(closest, shown)) / std::log(whole / closest));
}
inline double zoomShown(float v, double whole, double closest) {
    if (whole <= closest) return whole;
    return whole * std::pow(closest / whole, (double) v);
}
