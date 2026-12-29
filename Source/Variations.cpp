// The numbered variations strip: every figure (a pizzicato walk, an arpeggio, a
// pulse...) has 24 numbered variations. NEW picks one you haven't tried here,
// the arrows step back and forward through the ones you tried, the heart keeps
// a favourite (in this song and in a file on your Mac, for every song), and the
// lock stops it changing. Every change is one undo step.
#include "Editor.h"
#include <set>

using namespace look;
using namespace bt;

namespace {
// favourites shared by every song: ~/Music/Batuta/Favorite Variations.xml
juce::File favFile() { return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Favorite Variations.xml"); }
std::set<int>& globalFavs() {
    static std::set<int> s;
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        if (auto x = juce::parseXML(favFile()))
            for (auto* e : x->getChildWithTagNameIterator("Favorite")) s.insert(e->getIntAttribute("figure") * 100 + e->getIntAttribute("number"));
    }
    return s;
}
void saveGlobalFavs() {
    juce::XmlElement x("BatutaFavoriteVariations");
    for (int c : globalFavs()) { auto* e = x.createNewChildElement("Favorite"); e->setAttribute("figure", c / 100); e->setAttribute("figureName", figureName((Figure) (c / 100))); e->setAttribute("number", c % 100); }
    favFile().getParentDirectory().createDirectory();
    x.writeTo(favFile());
}
int favCode(Figure f, int v) { return (int) f * 100 + v; }

void drawTriangle(juce::Graphics& g, juce::Rectangle<float> r, bool left, juce::Colour c) {
    juce::Path p; const auto m = r.getCentre(); const float s = 4.5f;
    if (left) p.addTriangle(m.x - s, m.y, m.x + s * 0.8f, m.y - s, m.x + s * 0.8f, m.y + s);
    else p.addTriangle(m.x + s, m.y, m.x - s * 0.8f, m.y - s, m.x - s * 0.8f, m.y + s);
    g.setColour(c); g.fillPath(p);
}
void drawHeart(juce::Graphics& g, juce::Rectangle<float> r, bool filled, juce::Colour c) {
    const auto m = r.getCentre(); const float s = 5.0f;
    juce::Path p;
    p.startNewSubPath(m.x, m.y + s);
    p.cubicTo(m.x - s * 2.0f, m.y - s * 0.1f, m.x - s * 0.9f, m.y - s * 1.6f, m.x, m.y - s * 0.5f);
    p.cubicTo(m.x + s * 0.9f, m.y - s * 1.6f, m.x + s * 2.0f, m.y - s * 0.1f, m.x, m.y + s);
    p.closeSubPath();
    g.setColour(c);
    if (filled) g.fillPath(p); else g.strokePath(p, juce::PathStrokeType(1.3f));
}
void drawLock(juce::Graphics& g, juce::Rectangle<float> r, bool closed, juce::Colour c) {
    const auto m = r.getCentre();
    g.setColour(c);
    g.fillRoundedRectangle(m.x - 5, m.y - 1, 10, 4, 1.5f);
    juce::Path a; a.addCentredArc(m.x + (closed ? 0.0f : 3.0f), m.y - 2, 3.3f, 3.6f, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
    g.strokePath(a, juce::PathStrokeType(1.4f));
}
void drawNew(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) {
    // a circular arrow
    const auto m = r.getCentre(); const float rad = 5.0f;
    juce::Path a; a.addCentredArc(m.x, m.y, rad, rad, 0, 0.5f, juce::MathConstants<float>::twoPi - 0.2f, true);
    g.setColour(c); g.strokePath(a, juce::PathStrokeType(1.4f));
    const float ex = m.x + rad * std::sin(juce::MathConstants<float>::twoPi - 0.2f), ey = m.y - rad * std::cos(juce::MathConstants<float>::twoPi - 0.2f);
    juce::Path h; h.addTriangle(ex - 3.5f, ey - 2.5f, ex + 2.0f, ey - 3.5f, ex + 0.5f, ey + 2.5f);
    g.fillPath(h);
}
} // namespace

void View::varStrip(juce::Graphics& g, juce::Rectangle<float> r, int si, std::vector<int> parts, bool wide) {
    const auto& d = proc.doc();
    const auto& A = proc.arrangement();
    if (si < 0 || si >= (int) d.plan.sections.size() || parts.empty() || si >= (int) A.cells.size()) return;
    // the first of the instruments that plays something here speaks for the strip
    int p0 = parts.front();
    for (int q : parts) if (A.cells[(size_t) si][(size_t) q].role != Role::Rest) { p0 = q; break; }
    const auto& sec = d.plan.sections[(size_t) si];
    const CellInfo& ci = A.cells[(size_t) si][(size_t) p0];
    const int cur = variationFor(d.plan, si, p0);
    const bool locked = sec.varLock[(size_t) p0];
    const bool mine = sec.var[(size_t) p0] > 0;
    const Figure fig = ci.figure;
    const bool fav = std::find(d.plan.favVars.begin(), d.plan.favVars.end(), favCode(fig, cur)) != d.plan.favVars.end() || globalFavs().count(favCode(fig, cur)) > 0;
    std::vector<int> tried = sec.varTried[(size_t) p0];
    if (tried.empty()) tried.push_back(cur);
    int at = -1; for (int i = (int) tried.size() - 1; i >= 0; --i) if (tried[(size_t) i] == cur) { at = i; break; }

    // ---- changes (one undo step each)
    auto setTo = [this, si, parts] (int v, const juce::String& what) {
        proc.edit(what, [si, parts, v] (Doc& dd) {
            if (si >= (int) dd.plan.sections.size()) return;
            auto& s = dd.plan.sections[(size_t) si];
            for (int q : parts) {
                if (s.varLock[(size_t) q]) continue;
                auto& t = s.varTried[(size_t) q];
                if (t.empty()) t.push_back(variationFor(dd.plan, si, q));
                s.var[(size_t) q] = v;
                if (v > 0 && std::find(t.begin(), t.end(), v) == t.end()) t.push_back(v);
                if (t.size() > 48) t.erase(t.begin());
            }
        });
    };
    auto makeNew = [this, si, p0, setTo] {
        const int v = newVariation(proc.doc().plan, si, p0, (unsigned) juce::Time::getMillisecondCounter());
        setTo(v, "New variation " + juce::String(v));
        ed.toast(U8("Variation ") + juce::String(v) + U8(". The arrows bring back the ones you tried; Cmd+Z undoes."));
    };
    const juce::Colour on = text, off = faint;
    const float h = r.getHeight();
    float x = r.getX();
    auto box = [&] (float w) { auto b = juce::Rectangle<float>(x, r.getY(), w, h); x += w + 4; return b; };

    // back
    auto rb = box(h);
    const bool canBack = !locked && at > 0;
    g.setColour(juce::Colour(0xff553A23).withAlpha(isHover(rb) && canBack ? 0.9f : 0.5f)); g.fillRoundedRectangle(rb, 5);
    drawTriangle(g, rb, true, canBack ? on : off);
    if (canBack) { const int v = tried[(size_t) at - 1]; hit(rb, [setTo, v] { setTo(v, "Variation " + juce::String(v)); }, "Back to variation " + juce::String(v) + ", the one you had before"); }
    else hit(rb, [this, locked] { ed.toast(locked ? juce::String("Locked: unlock it to change its variation.") : juce::String("This is the first variation you heard here: nothing before it yet."), 4); }, locked ? "Locked: unlock it to change" : "This is the first one you heard here");
    // the number (click: the list of all 24)
    auto rn = box(wide ? 92.0f : 44.0f);
    g.setColour(mine ? midi.withAlpha(isHover(rn) ? 0.30f : 0.20f) : juce::Colour(0xff553A23).withAlpha(isHover(rn) ? 0.9f : 0.6f)); g.fillRoundedRectangle(rn, 5);
    if (mine) { g.setColour(midi.withAlpha(0.7f)); g.drawRoundedRectangle(rn.reduced(0.5f), 5, 1); }
    g.setColour(text); g.setFont(zetta(wide ? 7.5f : 6.5f, false, 0.12f));
    tDrawText(g, (wide ? "VAR " : "V") + juce::String(cur) + (wide ? U8(" \xc2\xb7 ") + juce::String(kVariations) : juce::String()) + U8(" \xe2\x96\xbe"), rn, juce::Justification::centred);
    hit(rn, [this, si, p0, cur, fig, setTo, rn, locked] {
        const auto& dd = proc.doc();
        const auto& t = dd.plan.sections[(size_t) si].varTried[(size_t) p0];
        juce::PopupMenu m;
        const bool sv = proc.arrangement().cells[(size_t) si][(size_t) p0].role == Role::SecondVoice;
        m.addSectionHeader(sv ? juce::String("Second voice: 24 intervals") : juce::String(figureName(fig)) + U8(": 24 variations"));
        m.addItem(1000, U8("Batuta chooses (changes each time the idea comes back)"), !locked, dd.plan.sections[(size_t) si].var[(size_t) p0] <= 0);
        m.addSeparator();
        for (int v = 1; v <= kVariations; ++v) {
            const bool f = std::find(dd.plan.favVars.begin(), dd.plan.favVars.end(), favCode(fig, v)) != dd.plan.favVars.end() || globalFavs().count(favCode(fig, v)) > 0;
            const bool tr = std::find(t.begin(), t.end(), v) != t.end();
            m.addItem(v, U8("Variation ") + juce::String(v) + (sv ? U8(": ") + juce::String(secondVoiceName(v)) : v == 1 ? U8(" (the idea's own)") : juce::String()) + (f ? U8("   \xe2\x99\xa5 favourite") : juce::String()) + (tr && !f ? U8("   \xc2\xb7 tried") : juce::String()), !locked, v == cur);
        }
        m.addSeparator();
        m.addItem(1001, U8("Forget the ones I tried here"), !t.empty());
        menu(m, rn, [this, si, p0, setTo] (int res) {
            if (res >= 1 && res <= kVariations) setTo(res, "Variation " + juce::String(res));
            else if (res == 1000) setTo(0, "Batuta chooses the variation");
            else if (res == 1001) proc.edit("Forget tried variations", [si] (Doc& dd) { if (si < (int) dd.plan.sections.size()) for (auto& v : dd.plan.sections[(size_t) si].varTried) v.clear(); });
            juce::ignoreUnused(p0);
        });
    }, "Pick one of the 24 variations; your favourites have a heart");
    // forward (at the end of what you tried: a new one)
    auto rf = box(h);
    const bool hasNext = at >= 0 && at + 1 < (int) tried.size();
    g.setColour(juce::Colour(0xff553A23).withAlpha(isHover(rf) && !locked ? 0.9f : 0.5f)); g.fillRoundedRectangle(rf, 5);
    drawTriangle(g, rf, false, locked ? off : on);
    if (!locked) {
        if (hasNext) { const int v = tried[(size_t) at + 1]; hit(rf, [setTo, v] { setTo(v, "Variation " + juce::String(v)); }, "Forward to variation " + juce::String(v)); }
        else hit(rf, makeNew, "A new variation you haven't tried here");
    } else hit(rf, [] {}, "Locked: unlock it to change");
    // new
    auto rr = box(wide ? 64.0f : h);
    g.setColour(juce::Colour(0xff553A23).withAlpha(isHover(rr) && !locked ? 0.9f : 0.5f)); g.fillRoundedRectangle(rr, 5);
    if (wide) {
        drawNew(g, rr.withWidth(h), locked ? off : on);
        g.setColour(locked ? off : on); g.setFont(zetta(7, false, 0.12f)); tDrawText(g, "NEW", rr.withTrimmedLeft(h - 2), juce::Justification::centredLeft);
    } else drawNew(g, rr, locked ? off : on);
    if (!locked) hit(rr, makeNew, "A new variation at random, one you haven't tried here. The arrows bring back the others.");
    else hit(rr, [] {}, "Locked: unlock it to change");
    // favourite
    auto rh = box(h);
    g.setColour(juce::Colour(0xff553A23).withAlpha(isHover(rh) ? 0.9f : 0.5f)); g.fillRoundedRectangle(rh, 5);
    drawHeart(g, rh, fav, fav ? midi : dim);
    hit(rh, [this, fig, cur, fav] {
        const int c = favCode(fig, cur);
        proc.edit(fav ? "Not a favourite" : "Favourite variation", [c, fav] (Doc& dd) {
            auto& v = dd.plan.favVars;
            v.erase(std::remove(v.begin(), v.end(), c), v.end());
            if (!fav) v.push_back(c);
        });
        if (fav) globalFavs().erase(c); else globalFavs().insert(c);
        saveGlobalFavs();
        ed.toast(fav ? U8("No longer a favourite.") : juce::String(figureName(fig)) + U8(" variation ") + juce::String(cur) + U8(" is a favourite, in this song and in every song (it has a heart in the list)."));
    }, fav ? "A favourite: click to remove the heart" : "Keep this one as a favourite, here and in every song");
    // lock
    auto rl = box(h);
    g.setColour(locked ? audio.withAlpha(0.25f) : juce::Colour(0xff553A23).withAlpha(isHover(rl) ? 0.9f : 0.5f)); g.fillRoundedRectangle(rl, 5);
    drawLock(g, rl, locked, locked ? audio : dim);
    hit(rl, [this, si, parts, locked] {
        proc.edit(locked ? "Unlock variation" : "Lock variation", [si, parts, locked] (Doc& dd) {
            if (si >= (int) dd.plan.sections.size()) return;
            auto& s = dd.plan.sections[(size_t) si];
            for (int q : parts) {
                if (!locked && s.var[(size_t) q] <= 0) s.var[(size_t) q] = variationFor(dd.plan, si, q);   // freeze Batuta's pick
                s.varLock[(size_t) q] = !locked;
            }
        });
    }, locked ? "Locked: it won't change. Click to unlock" : "Lock it so nothing changes it by accident");
    if (wide) {
        g.setColour(dim); g.setFont(mono(9.5f));
        const juce::String t = (ci.role == Role::SecondVoice ? juce::String(secondVoiceName(cur)) + U8(" \xc2\xb7 ") : juce::String()) + juce::String((int) tried.size()) + " tried here" + (mine ? juce::String() : U8(" \xc2\xb7 Batuta's pick"));
        tDrawText(g, t, juce::Rectangle<float>(x + 6, r.getY(), r.getRight() - x - 6, h), juce::Justification::centredLeft, true);
    }
}
