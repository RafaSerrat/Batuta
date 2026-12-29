// 1.2 The orchestrator's check: right after you record, the instruments asked to play two parts at once
// (the rhythm idea's part and the lead's tune or second voice), each with a whole-part fix, as an orchestrator
// would at the first rehearsal. Your notes stay as you recorded them.
#include "Editor.h"

using namespace look;
using namespace bt;

class ClashCard : public Overlay {
public:
    explicit ClashCard(BatutaEditor& e) : Overlay(e) { card = {150, 104, 980, 676}; }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        const auto& d = ed.proc.doc();
        const auto clashes = findClashes(d.plan, true);
        if (clashes.empty()) { juce::MessageManager::callAsync([sp = juce::Component::SafePointer<ClashCard>(this)] { if (sp) sp->close(); }); return; }
        const float L = card.getX() + 34, T = card.getY(), W = card.getWidth() - 68;
        cardHead(g, "Before the orchestra plays", juce::String(clashes.size()) + (clashes.size() == 1 ? " instrument is" : " instruments are") + " asked to play two parts at once",
                 U8("As an orchestrator would: a whole part moves, for the whole section, never single notes. The tune keeps your instruments; your notes stay as recorded."));
        float y = T + 92;
        int shown = 0;
        for (const auto& c : clashes) {
            if (y + 132 > card.getBottom() - 70) break;
            const auto& sec = d.plan.sections[(size_t) c.section];
            auto r = juce::Rectangle<float>(L, y, W, 124);
            optionBox(g, r, false);
            const juce::String who = part(c.part).name, where = s8(sec.name) + " (bars " + juce::String(sec.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sec.endBar) + ")";
            g.setColour(juce::Colour(0xffE8B66B)); g.setFont(ui(13.0f, Weight::Semibold));
            const float ww = textWidth(ui(13.0f, Weight::Semibold), who);
            tDrawText(g, who, juce::Rectangle<float>(r.getX() + 16, r.getY() + 12, ww + 4, 18), juce::Justification::centredLeft);
            g.setColour(text);
            tDrawText(g, U8(" \xc2\xb7 ") + where + U8(": the rhythm's part and ") + (c.kind == 0 ? "the lead's tune" : "the lead's second voice"), juce::Rectangle<float>(r.getX() + 16 + ww, r.getY() + 12, r.getWidth() - 40 - ww, 18), juce::Justification::centredLeft, true);
            auto sr = juce::Rectangle<float>(r.getX() + 16, r.getY() + 38, r.getWidth() - 32, 40);
            g.setColour(juce::Colours::white.withAlpha(0.03f)); g.fillRoundedRectangle(sr, 6);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.1f)); g.drawRoundedRectangle(sr.reduced(0.5f), 6, 1);
            juce::String sug;
            auto sect = [] (int p) { return juce::String(part(p).name) + (part(p).family == Family::Strings || part(p).family == Family::Brass || part(p).family == Family::Woodwind ? " section" : ""); };
            if (c.to < 0) sug = U8("Suggested: a second track. ") + who + U8(" 2 plays the lead, ") + who + U8(" the rhythm: the section divided (thinner; at forte a wind can double it).");
            else if (c.kind == 0) {
                bool already = false; for (auto& l : ideaAt(d.plan, sec.idea).layers) if (std::find(l.parts.begin(), l.parts.end(), c.to) != l.parts.end()) already = true;
                sug = U8("Suggested: its rhythm part moves, whole, for all of ") + s8(sec.name) + U8(", to the ") + sect(c.to) + (already ? U8(", already playing it (now divided)") : juce::String()) + U8(". The ") + sect(c.part) + U8(" is free for the tune.");
            } else sug = U8("Suggested: the second voice is part of the melody, so it moves whole too: to the ") + sect(c.to) + U8(", for all of ") + s8(sec.name) + U8(" (free, and it blends).");
            g.setColour(text); g.setFont(ui(12.0f)); tDrawFittedText(g, sug, sr.reduced(12, 4).toNearestInt(), juce::Justification::centredLeft, 2);
            float cx = r.getX() + 16;
            auto choice = [&] (const juce::String& t, int ch, bool on) {
                const float w = textWidth(ui(12.0f, Weight::Semibold), t) + 24;
                auto cr = juce::Rectangle<float>(cx, r.getY() + 88, w, 24); cx += w + 6;
                chip(g, cr, t, on ? ChipStyle::On : ChipStyle::Off, hov(cr), 6, 6.5f);
                const Clash cc = c;
                hit(cr, [this, cc, ch] { fix(cc, ch); });
            };
            choice(U8("\xe2\x9c\x93 Do this"), 0, true);
            if (c.to >= 0) choice(who + " divisi (second track)", 3, false);
            if (c.kind == 0) choice("The tune takes it", 4, false);
            choice("Leave it", 5, false);
            y += 132; ++shown;
        }
        if (shown < (int) clashes.size()) {
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, juce::String((int) clashes.size() - shown) + U8(" more: they come next, or do all the suggestions."), juce::Rectangle<float>(L, y, W, 16), juce::Justification::centredLeft);
        }
        auto all = juce::Rectangle<float>(L, card.getBottom() - 50, 200, 32), later = juce::Rectangle<float>(all.getRight() + 8, all.getY(), 90, 32);
        chip(g, all, "Do all the suggestions", ChipStyle::On, hov(all), 6, 8);
        hit(all, [this] {
            const auto before = findClashes(ed.proc.doc().plan, true);
            ed.proc.edit("The orchestrator's check", [] (Doc& dd) { for (const auto& c : findClashes(dd.plan, true)) applyClashFix(dd.plan, c, 0); });
            int made = 0; for (const auto& c : before) if (c.to < 0) { juce::String msg; if (ed.proc.makeSecondTrack(outputOfPart(ed.proc.doc(), c.part), msg) >= 0) ++made; }   // 1.71.2: the second tracks, inside Batuta
            ed.toast(made > 0 ? U8("Done: each part moved whole, for its whole section; ") + juce::String(made) + U8(made == 1 ? " second track made (Backstage shows it). Cmd+Z to undo." : " second tracks made (Backstage shows them). Cmd+Z to undo.")
                              : U8("Done: each part moved whole, for its whole section. Cmd+Z to undo."), 7);
            close();
        });
        chip(g, later, "Later", ChipStyle::Off, hov(later), 6, 8); hit(later, [this] { close(); });
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));
        tDrawText(g, U8("Later: the check stays on Sections until you choose."), juce::Rectangle<float>(later.getRight() + 14, later.getY(), card.getRight() - later.getRight() - 48, 32), juce::Justification::centredLeft, true);
    }
private:
    void fix(const Clash& c, int choice) {
        ed.proc.edit("The orchestrator's check", [c, choice] (Doc& dd) { applyClashFix(dd.plan, c, choice); });
        if (choice == 3 || (choice == 0 && c.to < 0)) {   // 1.71.2: the second track is made here, inside Batuta, with the same instrument
            juce::String msg; ed.proc.makeSecondTrack(outputOfPart(ed.proc.doc(), c.part), msg); ed.toast(msg, 10);
        }
        repaint();
    }
};

std::unique_ptr<Overlay> makeClashCard(BatutaEditor& e) { return std::make_unique<ClashCard>(e); }
