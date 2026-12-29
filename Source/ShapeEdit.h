// The shapes (swell, crescendo, diminuendo, fp, sfz, pulse) as objects you handle, in the
// Expression window and the close-up: drag one to move it, drag its edges to make it longer or
// shorter, double-click an empty spot to add one, right-click to change its kind or remove it,
// Delete removes the one you picked. The first touch makes the shapes of those bars yours.
#pragma once
#include "Editor.h"

class ShapeEditor {
public:
    ShapeEditor(BatutaProcessor& p) : proc(p) {}
    int part = 0;
    juce::Rectangle<float> strip;                    // where the marks are drawn
    std::function<float(double)> xOf;
    std::function<double(float)> beatAt;
    std::function<void(juce::PopupMenu&, juce::Rectangle<float>, std::function<void(int)>)> showMenu;
    std::function<void(const juce::String&)> toast;
    std::function<const bt::Arrangement&()> arrangement;   // what's drawn (default: the processor's)
    std::function<void()> changed;                         // after each change
    int selected = -1;                               // index in plan.userShapes
    mutable std::vector<bt::ShapeMark> everyoneCache;

    bool busy() const { return mode != 0; }

    // the mark under p; edge -1 left, +1 right, 0 inside
    // 1.9.4: part -1: the shapes for everyone (all curves); otherwise the part's own
    std::vector<bt::ShapeMark> everyone() const {
        std::vector<bt::ShapeMark> v; const auto& us = proc.doc().plan.userShapes;
        for (size_t i = 0; i < us.size(); ++i) if (us[i].part < 0) { bt::ShapeMark m; m.start = us[i].start; m.end = us[i].end; m.kind = us[i].kind; m.mine = true; m.src = (int) i; v.push_back(m); }
        return v;
    }
    const bt::ShapeMark* markAt(juce::Point<float> p, int& edge) const {
        edge = 0;
        if (!strip.expanded(0, 4).contains(p)) return nullptr;
        if (part < 0) { everyoneCache = everyone(); }
        const auto& marks = part < 0 ? everyoneCache : arr().shapes[(size_t) part];
        for (auto it = marks.rbegin(); it != marks.rend(); ++it) {
            const float a = xOf(it->start), z = xOf(it->end);
            if (p.x >= a - 5 && p.x <= z + 5) { edge = p.x < a + 6 ? -1 : p.x > z - 6 ? 1 : 0; return &*it; }
        }
        return nullptr;
    }

    // true if the click was on the shapes strip (handled here)
    bool mouseDown(const juce::MouseEvent& e) {
        if (!strip.expanded(0, 4).contains(e.position)) return false;
        int edge = 0;
        const bt::ShapeMark* m = markAt(e.position, edge);
        if (e.mods.isPopupMenu()) { menuAt(e.position, m); return true; }
        if (m == nullptr) {
            if (e.getNumberOfClicks() > 1) addAt(beatAt(e.position.x), bt::Shape::Swell);
            else selected = -1;
            return true;
        }
        const int idx = take(*m);
        if (idx < 0) return true;
        selected = idx;
        const auto& u = proc.doc().plan.userShapes[(size_t) idx];
        a0 = u.start; z0 = u.end; downBeat = beatAt(e.position.x);
        mode = edge < 0 ? 2 : edge > 0 ? 3 : 1;
        return true;
    }
    bool mouseDrag(const juce::MouseEvent& e) {
        if (mode == 0 || selected < 0) return false;
        double d = beatAt(e.position.x) - downBeat;
        d = std::round(d * 4) / 4;   // quarter beats
        double a = a0, z = z0;
        if (mode == 1) { a += d; z += d; } else if (mode == 2) a = std::min(z0 - 0.25, a0 + d); else z = std::max(a0 + 0.25, z0 + d);
        // 1.40: while you drag, only the outline follows the mouse (rewriting the whole song at every move took
        // about a sixth of a second each time: the shape seemed stuck); it lands when you let go
        pa = std::max(0.0, a); pz = std::max(pa + 0.25, z); pending = true;
        return true;
    }
    void mouseUp() {
        if (pending && selected >= 0 && selected < (int) proc.doc().plan.userShapes.size()) {
            const int i = selected; const double a = pa, z = pz;
            proc.edit("Move a shape", [i, a, z] (bt::Doc& dd) { bt::moveShape(dd.plan, dd.song, i, a, z); });
            done();
        }
        pending = false; mode = 0;
    }
    juce::MouseCursor cursorAt(juce::Point<float> p) const {
        int edge = 0;
        if (markAt(p, edge) == nullptr) return strip.contains(p) ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor;
        return edge != 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::DraggingHandCursor;
    }
    bool deleteSelected() {
        if (selected < 0 || selected >= (int) proc.doc().plan.userShapes.size()) return false;
        const int i = selected;
        proc.edit("Remove a shape", [i] (bt::Doc& dd) { bt::eraseShape(dd.plan, i); });
        selected = -1; done();
        return true;
    }
    // the one you picked, outlined
    void paintSelection(juce::Graphics& g) const {
        const auto& us = proc.doc().plan.userShapes;
        if (selected < 0 || selected >= (int) us.size() || us[(size_t) selected].part != part) return;
        const auto& u = us[(size_t) selected];
        const double a = pending ? pa : u.start, z = pending ? pz : u.end;
        auto r = juce::Rectangle<float>(xOf(a), strip.getY() - 2, xOf(z) - xOf(a), strip.getHeight() + 4);
        if (pending) { g.setColour(juce::Colour(0xffFFC94A).withAlpha(0.22f)); g.fillRoundedRectangle(r, 4); }   // where it will land
        g.setColour(juce::Colour(0xffFFC94A)); g.drawRoundedRectangle(r, 4, 1.6f);
        g.fillRect(r.getX() - 1, r.getY() + 3, 3.0f, r.getHeight() - 6); g.fillRect(r.getRight() - 2, r.getY() + 3, 3.0f, r.getHeight() - 6);
    }

private:
    BatutaProcessor& proc;
    int mode = 0;   // 1 move, 2 left edge, 3 right edge
    bool pending = false; double pa = 0, pz = 0;   // 1.40: the drag, until you let go
    const bt::Arrangement& arr() const { return arrangement ? arrangement() : proc.arrangement(); }
    void done() { if (changed) changed(); }
    double a0 = 0, z0 = 0, downBeat = 0;

    int take(const bt::ShapeMark& m) {
        if (m.src >= 0) return m.src;
        int got = -1;
        const int p = part; const bt::ShapeMark mk = m;
        const auto A = arr();
        proc.edit("Your shapes", [&got, p, mk, &A] (bt::Doc& dd) { got = bt::takeShape(dd.plan, A, dd.song, p, mk); });
        done();
        if (got >= 0 && toast) toast(juce::String::fromUTF8("The shapes in these bars are yours now. Right-click a shape for more."));
        return got;
    }
    void addAt(double beat, bt::Shape k) {
        const auto& s = proc.doc().song;
        if (part < 0) {   // 1.9.4: a shape for everyone, anywhere (two beats; drag it and its edges after)
            const double a = std::max(0.0, std::round(beat * 4) / 4), z = std::min(s.length(), a + (k == bt::Shape::Sfz ? 1.0 : 2.0));
            proc.edit("Add a shape for everyone", [a, z, k] (bt::Doc& dd) { bt::UserShape u; u.part = -1; u.start = a; u.end = z; u.kind = k; dd.plan.userShapes.push_back(u); });
            selected = (int) proc.doc().plan.userShapes.size() - 1; done(); return;
        }
        const int bar = std::clamp(s.barAt(std::max(0.0, beat)), 0, std::max(0, s.bars - 1));
        double a = std::floor(beat), z = a + (k == bt::Shape::Sfz ? 1.0 : 2.0);
        z = std::min(z, s.barStart(std::min(s.bars, bar + 2)));
        const int p = part; const auto A = arr();
        proc.edit("Add a shape", [p, a, z, k, &A] (bt::Doc& dd) { bt::addShape(dd.plan, A, dd.song, p, a, z, k); });
        done();
        auto& us = proc.doc().plan.userShapes;
        for (int i = (int) us.size() - 1; i >= 0; --i) if (us[(size_t) i].part == p && std::abs(us[(size_t) i].start - a) < 1e-6) { selected = i; break; }
    }
    void menuAt(juce::Point<float> p, const bt::ShapeMark* m) {
        juce::PopupMenu menu;
        const bt::Shape kinds[6] = {bt::Shape::Swell, bt::Shape::Cresc, bt::Shape::Dim, bt::Shape::FpCresc, bt::Shape::Sfz, bt::Shape::Pulse};
        menu.addSectionHeader(m ? juce::String("This shape is") : juce::String("Add a shape here"));
        for (int i = 0; i < 6; ++i) menu.addItem(1 + i, juce::String(bt::shapeName(kinds[i])) + "  " + bt::shapeMark(kinds[i]), true, m && m->kind == kinds[i]);
        if (m) { menu.addSeparator(); menu.addItem(20, "Remove it"); }
        menu.addSeparator();
        menu.addItem(30, "Batuta's shapes again in this bar");
        const double beat = beatAt(p.x);
        const bt::ShapeMark copy = m ? *m : bt::ShapeMark {};
        const bool has = m != nullptr;
        showMenu(menu, juce::Rectangle<float>(p.x, p.y, 1, 1), [this, kinds, beat, copy, has] (int r) {
            if (r <= 0) return;
            const auto& s = proc.doc().song;
            if (r == 30) {
                const int bar = s.barAt(std::max(0.0, beat)), p = part;
                if (p < 0) proc.edit("Batuta's shapes", [bar] (bt::Doc& dd) { auto& v = dd.plan.userShapes; const double a = dd.song.barStart(bar), z = dd.song.barStart(bar + 1);
                    v.erase(std::remove_if(v.begin(), v.end(), [&] (const bt::UserShape& u) { return u.part < 0 && u.start < z && u.end > a; }), v.end()); });
                else proc.edit("Batuta's shapes", [p, bar] (bt::Doc& dd) { bt::shapesToBatuta(dd.plan, p, bar, bar, dd.song); });
                selected = -1; done(); return;
            }
            if (!has) { if (r <= 6) addAt(beat, kinds[r - 1]); return; }
            const int i = take(copy);
            if (i < 0) return;
            if (r == 20) { selected = i; deleteSelected(); return; }
            const bt::Shape k = kinds[r - 1];
            proc.edit("Shape kind", [i, k] (bt::Doc& dd) { if (i < (int) dd.plan.userShapes.size()) dd.plan.userShapes[(size_t) i].kind = k; });
            selected = i; done();
        });
    }
};
