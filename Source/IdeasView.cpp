// 2 · Ideas: more than 110 ways for the orchestra to play your music, and your own.
// Pick one, see exactly what each instrument does in it, adjust it, and apply
// it to the bars you picked, a section, one bar, or the whole song.
#include <array>
#include "core/ArpPattern.h"
#include "Editor.h"
#include <set>

using namespace look;
using namespace bt;

class IdeasView : public View {
public:
    explicit IdeasView(BatutaEditor& e) : View(e) {}

    void selectionChanged() override {
        if (ed.hasSelection()) scope = ed.selTo - ed.selFrom == 1 ? 2 : 0;
        shown = -1;
    }

    int scopeIdea() const {
        const auto& p = proc.doc().plan;
        int bar = 0;
        if (scope == 0 && ed.hasSelection()) bar = ed.selFrom;
        else if (scope == 2 && ed.hasSelection()) bar = ed.selFrom;
        else if (scope == 1) { const int si = juce::jlimit(0, (int) p.sections.size() - 1, ed.selectedSection); return p.sections.empty() ? 0 : p.sections[(size_t) si].idea; }
        else if (scope == 3) return p.sections.empty() ? 0 : p.sections[0].idea;
        auto it = p.barIdea.find(bar);
        if (it != p.barIdea.end()) return it->second;
        const int si = sectionAt(p, bar);
        return si >= 0 ? p.sections[(size_t) si].idea : 0;
    }

    void auditSet(const char* what, int v) override { if (juce::String(what) == "shown") { shown = v; repaint(); } else if (juce::String(what) == "previewing") { shotPreview = v; repaint(); } else if (juce::String(what) == "searchenv") { search = juce::String::fromUTF8(std::getenv("BATUTA_DOCSEARCH") ? std::getenv("BATUTA_DOCSEARCH") : ""); repaint(); } }   // 1.70.5: the hover's "previewing" in a picture   // 1.70: the screenshots (an idea with many layers)
    void paint(juce::Graphics& g) override {
        beginHits();
        const auto& d = proc.doc();
        const auto& plan = d.plan;
        if (scope == 0 && !ed.hasSelection()) scope = 1;
        const int show = shown >= 0 ? shown : scopeIdea();
        auto azSorted = [] (std::vector<std::string> v) { std::sort(v.begin(), v.end(), [] (const std::string& a, const std::string& b) { return juce::String(a).compareIgnoreCase(juce::String(b)) < 0; }); return v; };   // 1.70: lists of names A to Z
        ed.ideaShown = show;   // 1.9.2: Energy, Density, Register, Swing at the bottom move this idea
        // ---------------------------------------------------------------- the library
        auto Lp = panelBox(g, {97, 4, 246, 582}, "").expanded(3, 0).withTop(44);
        if (std::getenv("BATUTA_INSTF")) { static bool once = false; if (!once) { once = true; for (auto f : {"Strings", "Brass", "Woodwinds", "Keys and harp", "Voices", "Percussion"}) { int all = 0, leads = 0; for (int i = 0; i < ideaCount(plan); ++i) { const Idea& x = ideaAt(plan, i); if (playedBy(x, f)) { ++all; if (ideaKind(x) == 2) ++leads; } } std::printf("INSTF %s %d leads %d\n", f, all, leads); } } }
        { g.setColour(text); g.setFont(ui(15.0f, Weight::Semibold)); tDrawText(g, "Ideas", juce::Rectangle<float>(Lp.getX(), 10, 120, 30), juce::Justification::centredLeft); }   // 1.70: as the mockup: three panels in the middle
        { const int n = ideaCount(plan); g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, n >= 1000 ? juce::String(n / 1000) + "," + juce::String(n % 1000).paddedLeft('0', 3) : juce::String(n), juce::Rectangle<float>(Lp.getRight() - 80, 24, 80, 13), juce::Justification::centredRight); }
        float y = Lp.getY();
        // the funnel: 1 what kind (rhythm, lead, percussion, full ensemble), 2 which (a figure, an instrument, a family)
        auto groupsOf = [&] (int kind) {
            std::vector<std::string> gs;
            if (kind == 0) { for (auto& f : ideaFamilies()) for (int i = 0; i < ideaCount(plan); ++i) { const Idea& x = ideaAt(plan, i); if (!x.mine && ideaKind(x) == 0 && x.family == f) { gs.push_back(f); break; } } }
            static const std::vector<std::string> fixed[4] = {{}, {"Moving in the key", "Signature", "Modern", "As is", "Pulses and stabs", "Layered loops", "World rhythms", "Meters", "Ostinatos and runs", "Arpeggios", "Plucked", "Dances", "Held chords"},
                                                              {"Signature", "Modern", "As is", "Strings", "Woodwinds", "Brass", "Keys and colours"}, {"Modern", "Drums", "Timpani", "Cymbals"}};   // 1.9.6: Modern near the top
            if (kind > 0) for (auto& gname : fixed[kind]) for (int i = 0; i < ideaCount(plan); ++i) { const Idea& x = ideaAt(plan, i); if (!x.mine && ideaKind(x) == kind && ideaGroup(x) == gname) { gs.push_back(gname); break; } }
            for (int i = 0; i < ideaCount(plan); ++i) { const Idea& x = ideaAt(plan, i); if ((kind < 0 || ideaKind(x) == kind) && std::find(gs.begin(), gs.end(), ideaGroup(x)) == gs.end() && (kind != 0 || x.mine)) gs.push_back(ideaGroup(x)); }
            return gs;
        };
        {
            auto row = [&] (const std::vector<std::pair<juce::String, std::function<void()>>>& items, int on, ChipStyle onStyle = ChipStyle::On) {
                float x = Lp.getX();
                for (size_t k = 0; k < items.size(); ++k) {
                    const auto t = items[k].first.toUpperCase();
                    const float w = textWidth(zetta(7, false, 0.14f), t) + 18;
                    if (x + w > Lp.getRight()) { x = Lp.getX(); y += 28; }
                    auto r = juce::Rectangle<float>(x, y, w, 22);
                    chip(g, r, t, (int) k == on ? onStyle : ChipStyle::Off, isHover(r), 6, 7);
                    if ((int) k != on) { auto f = items[k].second; hit(r, [f] { f(); }); }   // 1.9: what's chosen isn't a button
                    x += w + 6;
                }
                y += 28;
            };
            std::vector<std::pair<juce::String, std::function<void()>>> kinds;
            kinds.push_back({"All", [this] { kindPick = -1; family = "All"; scrollY = 0; }});
            for (int k : {1, 2, 3, 0}) kinds.push_back({ideaKindName(k), [this, k] { kindPick = k; family = "All"; scrollY = 0; }});
            const int onK = kindPick < 0 ? 0 : kindPick == 1 ? 1 : kindPick == 2 ? 2 : kindPick == 3 ? 3 : 4;
            {   // 1.70: one row, like a switch: All, Rhythm, Lead, Perc, Ensemble
                static const char* kn[5] = {"All", "Rhythm", "Lead", "Perc", "Ensemble"};
                auto seg = juce::Rectangle<float>(Lp.getX(), y + 36, Lp.getWidth(), 32); track(g, seg, 8);
                float tw = 0; for (auto* k : kn) tw += textWidth(ui(10.5f, Weight::Medium), k) + 12;
                float x = seg.getX() + 4; const float extra = (seg.getWidth() - 8 - tw - 8) / 5;
                for (int k = 0; k < 5; ++k) {
                    auto r = juce::Rectangle<float>(x, seg.getY() + 4, textWidth(ui(10.5f, Weight::Medium), kn[k]) + 12 + extra, 24); x += r.getWidth() + 2;
                    if (k == onK) { g.setColour(juce::Colour(0xffE9DFD2)); g.fillRoundedRectangle(r, 6); }
                    else if (isHover(r)) { g.setColour(juce::Colours::white.withAlpha(0.06f)); g.fillRoundedRectangle(r, 4); }
                    g.setColour(k == onK ? juce::Colour(0xff1A0F0A) : juce::Colour(0xffB5A79A)); g.setFont(ui(10.5f, k == onK ? Weight::Semibold : Weight::Medium));
                    tDrawText(g, kn[k], r, juce::Justification::centred);
                    if (k != onK) { auto f = kinds[(size_t) k].second; hit(r, [f] { f(); }, k == 0 ? juce::String("Every kind of idea") : juce::String(ideaKindName(k == 1 ? 1 : k == 2 ? 2 : k == 3 ? 3 : 0))); }
                }
            }
            {   // 1.9.7: search, favourites; 1.67: what it scores, how it moves, how strong, the mood
                float x = Lp.getX();
                const float half = (Lp.getWidth() - 5) / 2;
                auto sr = juce::Rectangle<float>(x, y + 3, Lp.getWidth(), 28);   // 1.70: a search field, the heart (favourites) at its end
                g.setColour(juce::Colours::black.withAlpha(0.3f)); g.fillRoundedRectangle(sr, 8);
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(isHover(sr) ? 0.3f : 0.16f)); g.drawRoundedRectangle(sr.reduced(0.5f), 8, 1);
                strokeIcon(g, "M10.5 18a7.5 7.5 0 1 0 0-15 7.5 7.5 0 0 0 0 15z M16 16l5 5", juce::Rectangle<float>(sr.getX() + 10, sr.getCentreY() - 6, 12, 12), dim, 1.6f);
                g.setColour(search.isEmpty() ? juce::Colour(0xff8C7E72) : text); g.setFont(ui(12.0f));
                tDrawText(g, search.isEmpty() ? U8("Find: brass, ostinato\xe2\x80\xa6") : U8("\xe2\x80\x9c") + search + U8("\xe2\x80\x9d  \xe2\x9c\x95"), sr.withTrimmedLeft(30).withTrimmedRight(34), juce::Justification::centredLeft);
                auto fr = juce::Rectangle<float>(sr.getRight() - 30, sr.getY(), 30, 28);
                g.setColour(favOnly ? juce::Colour(0xffFF7A8A) : juce::Colour(0xffB5A79A)); g.setFont(ui(12.0f)); tDrawText(g, favOnly ? U8("\xe2\x99\xa5") : U8("\xe2\x99\xa1"), fr, juce::Justification::centred);
                hit(fr, [this] { favOnly = !favOnly; scrollY = 0; repaint(); }, "Only your favourite ideas (the heart next to an idea's name)");
                hit(sr.withTrimmedRight(30), [this] {
                    if (search.isNotEmpty()) { search = {}; scrollY = 0; repaint(); return; }
                    ed.askText("Find ideas (words from the name, the instruments, the description, what it scores)", {}, [this] (const juce::String& t) { search = t.trim(); scrollY = 0; repaint(); });
                }, search.isEmpty() ? "Find ideas by a word: brass, pizzicato, ostinato, underscore, chase, harp..." : "Clear the search");
                y += 76;   // the field, then the kinds (drawn above)
                // a drop-down chip: its name, or what you picked
                auto pickChip = [&] (juce::Rectangle<float> r, const juce::String& name, const juce::String& now, const std::vector<std::string>& opts, std::function<void(juce::String)> set, const juce::String& tip) {
                    const bool any = now == "Any";
                    g.setColour(juce::Colours::black.withAlpha(0.25f)); g.fillRoundedRectangle(r, 6);
                    g.setColour(!any ? juce::Colour(0xffF3EADF).withAlpha(0.7f) : juce::Colour(0xffFAD9BB).withAlpha(isHover(r) ? 0.3f : 0.14f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1);
                    g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(10.5f)); tDrawText(g, name, r.withTrimmedLeft(9), juce::Justification::centredLeft);
                    g.setColour(any ? juce::Colour(0xff8C7E72) : text); tDrawFittedText(g, (any ? juce::String("any") : now) + U8(" \xe2\x96\xbe"), r.withTrimmedLeft(textWidth(ui(10.5f), name) + 14).withTrimmedRight(8).toNearestInt(), juce::Justification::centredRight, 1, 0.8f);   // 1.70: the name, and what you picked
                    hit(r, [this, r, name, now, opts, set] {
                        juce::PopupMenu m; m.addItem(1, "Any " + name.toLowerCase(), true, now == "Any");
                        for (size_t i = 0; i < opts.size(); ++i) m.addItem(2 + (int) i, s8(opts[i]), true, now == s8(opts[i]));
                        menu(m, r, [this, opts, set] (int res) { if (res == 1) set("Any"); else if (res >= 2) set(s8(opts[(size_t) (res - 2)])); scrollY = 0; repaint(); });
                    }, tip);
                };
                x = Lp.getX();
                pickChip({x, y, half, 28}, "Use", useF, azSorted(useNames()), [this] (juce::String v) { useF = v; }, "What it scores: underscore, drama, action, suspense, horror, fantasy, sci-fi, trailer, comedy...");
                pickChip({x + half + 5, y, half, 28}, "Feel", feelF, azSorted(feelNames()), [this] (juce::String v) { feelF = v; }, "How it moves: held, flowing, pulsing, driving, stabs, or moving through the key while you hold a chord");
                y += 33;
                static const std::vector<std::string> levels = {"1 whisper", "2 soft", "3 medium", "4 strong", "5 full force"};
                pickChip({x, y, half, 28}, "Intensity", levelF, levels, [this] (juce::String v) { levelF = v; }, "How strong: 1 a whisper to 5 everything");
                pickChip({x + half + 5, y, half, 28}, "Mood", mood, azSorted(moodNames()), [this] (juce::String v) { mood = v; }, "Ideas by how they feel: epic, heroic, driving, tense, dark, tender, calm, ethereal, playful, exotic");
                y += 33;
                {   // 1.70: the meter and the group, as drop-downs too (they were rows of buttons)
                    std::vector<std::string> ms;
                    for (int i = 0; i < ideaCount(plan); ++i) { const auto& m = ideaAt(plan, i).meter; if (!m.empty() && std::find(ms.begin(), ms.end(), m) == ms.end()) ms.push_back(m); }
                    std::sort(ms.begin(), ms.end(), [] (const std::string& a, const std::string& b) {
                        const int na = std::atoi(a.c_str()), nb = std::atoi(b.c_str()), da = std::atoi(a.substr(a.find('/') + 1).c_str()), db = std::atoi(b.substr(b.find('/') + 1).c_str());
                        return na != nb ? na < nb : da > db; });
                    pickChip({x, y, half, 28}, "Meter", meterPick, ms, [this] (juce::String v) { meterPick = v; if (v != "Any" && kindPick != 1) { kindPick = 1; family = "All"; } }, "Ideas made for a meter: 6/8, 7/8, 5/4...");
                    std::vector<std::string> gsv; if (kindPick >= 0) gsv = groupsOf(kindPick);
                    pickChip({x + half + 5, y, half, 28}, "Group", family == "All" ? juce::String("Any") : family, gsv, [this] (juce::String v) { family = v == "Any" ? juce::String("All") : v; }, kindPick >= 0 ? juce::String("Which figure, which instrument") : juce::String("Pick Rhythm, Lead, Perc or Ensemble first: then its groups"));
                    y += 33;
                    // 1.83.8: who plays it (it was lost in an update): leads for strings, rhythms for brass...
                    static const std::vector<std::string> fams = {"Keys and harp", "Strings", "Brass", "Woodwinds", "Voices", "Percussion"};   // 1.84.3: as Backstage
                    pickChip({x, y, Lp.getWidth(), 28}, "Instruments", instF, fams, [this] (juce::String v) { instF = v; }, "Ideas played by strings, brass, woodwinds, keys and harp, voices or percussion");
                    y += 40;
                }
            }
            // 1.70: the groups and the meters are the drop-downs above; a hairline, then the list
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.07f)); g.fillRect(Lp.getX(), y - 6, Lp.getWidth(), 1.0f);
            y += 3;
        }
        // where each idea is used
        std::map<int, juce::String> used;
        for (auto& s : plan.sections) for (int ix : {s.idea, s.lead, s.perc}) { if (ix < 0) continue; auto& u = used[ix]; if (!u.contains(s8(s.name))) u << (u.isEmpty() ? "" : ",") << s8(s.name); }
        for (auto& [b, i] : plan.barIdea) if (!used.count(i)) used[i] = "bar " + juce::String(b + 1);
        listTop = y; listBottom = Lp.getBottom() - 40;
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(juce::Rectangle<float>(Lp.getX() - 6, listTop, Lp.getWidth() + 12, listBottom - listTop).toNearestInt());
            float yy = listTop - scrollY;
            std::string lastFam;
            // the ideas kind by kind (rhythm, lead, percussion, full), and in each its groups
            std::vector<std::pair<std::string, int>> order;   // (heading, idea)
            const bool searching = search.isNotEmpty();   // 1.69.1: a search looks through the whole library, not only the group that's open
            for (int k : {1, 2, 3, 0}) {
                if (!searching && kindPick >= 0 && k != kindPick) continue;
                for (auto& gname : groupsOf(k)) {
                    if (!searching && family != "All" && family != s8(gname)) continue;
                    // the ideas made for this kind first (Rhythm, Lead, Percussion), then the others that fit
                    for (int pass = 0; pass < 2; ++pass)
                        for (int i = 0; i < ideaCount(plan); ++i) {
                            const Idea& x = ideaAt(plan, i);
                            if (ideaKind(x) != k || ideaGroup(x) != gname) continue;
                            const bool made = x.family == ideaKindName(k) || (k == 2 && x.family == "Lead");
                            if ((pass == 0) != made) continue;
                            order.push_back({kindPick < 0 || searching ? std::string(ideaKindName(k)) + " \xc2\xb7 " + gname : gname, i});
                        }
                }
            }
            rows.clear();
            for (auto& [heading, i] : order) {
                const Idea& idea = ideaAt(plan, i);
                if (!searching && meterPick != "Any" && s8(idea.meter) != meterPick) continue;   // made for the meter you picked
                if (!passes(idea) && i != show) continue;   // 1.9.7: search, favourites, mood
                const std::string fam = heading;
                if (!idea.pack.empty()) { auto pk = plan.packsOn.find(idea.pack); if (pk != plan.packsOn.end() && !pk->second && i != show) continue; }   // a pack you hid
                if (fam != lastFam) {
                    if (family == "All" || searching) {
                        int cnt = 0; for (auto& [h2, i2] : order) cnt += h2 == fam ? 1 : 0;
                        g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, s8(fam), juce::Rectangle<float>(Lp.getX(), yy, Lp.getWidth() - 30, 15), juce::Justification::centredLeft, true);
                        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, juce::String(cnt), juce::Rectangle<float>(Lp.getX(), yy + 2, Lp.getWidth(), 13), juce::Justification::centredRight);
                        yy += 17;
                    }
                    lastFam = fam;
                }
                const bool on = i == show;
                // 1.70: a long name takes two lines (before: cut off with "..."); the pack's name keeps its own room
                const bool fav0 = favs().count(s8(idea.name)) > 0;
                const float rightW0 = used.count(i) ? textWidth(ui(9.0f, Weight::Medium), "in " + used[i]) + 12 : fav0 ? 18.0f : !idea.pack.empty() ? textWidth(ui(9.0f), s8(idea.pack)) + 14 : 4.0f;
                const bool two = textWidth(ui(12.0f, on ? Weight::Medium : Weight::Regular), s8(idea.name)) > Lp.getWidth() + 12 - 8 - rightW0;
                auto r = juce::Rectangle<float>(Lp.getX() - 6, yy, Lp.getWidth() + 12, two ? 40.0f : 26.0f);
                if (on) { g.setColour(juce::Colour(0xffE8B66B).withAlpha(0.12f)); g.fillRoundedRectangle(r, 6); }
                else if (isHover(r) && r.getY() >= listTop) { g.setColour(juce::Colours::white.withAlpha(0.04f)); g.fillRoundedRectangle(r, 6); }
                const bool fav = favs().count(s8(idea.name)) > 0;
                // 1.70.5: while it plays on hover, "previewing" takes the place of the label at the right (never over the name)
                const bool prevw = (i == hoverIdea && proc.auditioning()) || i == shotPreview;
                const float rightW = prevw ? textWidth(ui(10.5f), "previewing") + 18 : rightW0;
                g.setColour(on ? juce::Colour(0xffF3EADF) : juce::Colour(0xffD9CDBF)); g.setFont(ui(12.0f, on ? Weight::Medium : Weight::Regular));
                if (prevw) { tDrawText(g, s8(idea.name), r.withTrimmedLeft(8).withTrimmedRight(rightW), juce::Justification::centredLeft, true); g.setColour(dim); g.setFont(ui(10.5f)); tDrawText(g, U8("previewing"), r.withTrimmedRight(10).withTrimmedLeft(r.getWidth() - rightW), juce::Justification::centredRight, true); }
                else if (two) tDrawFittedText(g, s8(idea.name), r.withTrimmedLeft(8).withTrimmedRight(rightW).reduced(0, 3).toNearestInt(), juce::Justification::centredLeft, 2);
                else tDrawText(g, s8(idea.name), r.withTrimmedLeft(8).withTrimmedRight(rightW), juce::Justification::centredLeft, true);
                if (prevw) {}
                else if (fav && !used.count(i)) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f)); tDrawText(g, U8("\xe2\x99\xa5"), r.withTrimmedRight(8), juce::Justification::centredRight); }   // 1.9.7
                if (!prevw && !used.count(i) && !idea.pack.empty() && !fav) {   // the pack it comes from
                    g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f));
                    tDrawText(g, s8(idea.pack), r.withTrimmedRight(8).withTrimmedLeft(r.getWidth() - rightW), juce::Justification::centredRight, true);
                }
                if (!prevw && used.count(i)) {   // where it plays
                    g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f, Weight::Medium));
                    tDrawText(g, "in " + used[i], r.withTrimmedRight(8), juce::Justification::centredRight, true);
                }
                if (r.getBottom() > listTop && r.getY() < listBottom) {
                    const auto vis = r.getIntersection({r.getX(), listTop, r.getWidth(), listBottom - listTop});
                    rows.push_back({vis, i});
                    hit(vis, [this, i] {
                        shown = i;
                        // 1.9.4: with live on, the idea you click in Ideas is what your keyboard plays (in its own place: a lead,
                        // a rhythm, percussion; an ensemble replaces all), whatever live was following before (the section at
                        // the cursor kept playing, so every idea you clicked sounded the same)
                        if (proc.liveOn.load()) {
                            const int si0 = tryOnSection();
                            if (proc.doc().plan.liveTarget == 1) ed.oneLineTab = 1;   // 1.71.2: leaving Ideas gives your One line back
                            proc.edit("Try an idea live", [i, si0] (Doc& d) { tryIdea(d, i, si0); if (d.plan.liveTarget == 1) d.plan.liveTarget = 2; });   // 1.69.1: trying an idea plays the idea (not only the line you recorded into)
                            leadStillOn();
                            proc.liveChoice.store(-1);
                        }
                    }, "Point at an idea to hear it; click to see its layers (playing LIVE: your keyboard plays it)");
                }
                yy += r.getHeight() + 2;
            }
            listHeight = yy + scrollY - listTop;
        }
        auto nw = juce::Rectangle<float>(Lp.getX(), 546, Lp.getWidth() - 73.6f, 28);
        chip(g, nw, "+ New from this one", ChipStyle::Off, isHover(nw), 6, 7);
        auto pk = juce::Rectangle<float>(Lp.getRight() - 67.6f, 546, 67.6f, 28);
        chip(g, pk, U8("Packs \xe2\x96\xbe"), ChipStyle::Off, isHover(pk), 6, 7);
        hit(pk, [this, pk] { packsMenu(pk); }, "Idea packs: ideas and colours that go together. Show or hide them, share yours, import a friend's");
        hit(nw, [this, show] { duplicate(show); }, "Copy the idea shown into your own ideas (Mine), to change it freely");

        // ---------------------------------------------------------------- the idea
        // 1.70: as the mockup: a soft light in the section's colour, the idea's name, a preview of its layers, then a card per layer
        const Idea idea = tweaked(plan, show);
        const int ssi = scope == 1 && !plan.sections.empty() ? juce::jlimit(0, (int) plan.sections.size() - 1, ed.selectedSection) : -1;
        const auto lightC = ssi >= 0 ? sectionColour(ssi) : juce::Colour(156, 136, 224);
        const juce::Rectangle<float> CB {355, 4, 484, 582};
        glassPanel(g, CB, 8);
        ellipseLight(g, CB.reduced(1), 8, CB.getCentreX(), CB.getY(), CB.getWidth() * 0.8f, CB.getHeight(), lightC.withAlpha(0.30f));
        const auto C = CB.reduced(18, 0);
        y = 21;
        const auto tw = plan.tweaks.find(show);
        const bool changes = tw != plan.tweaks.end() && (tw->second.energy >= 0 || tw->second.density >= 0 || tw->second.reg >= 0 || tw->second.swing >= 0);
        juce::String head = juce::String(ideaKindName(ideaKind(idea))).toUpperCase() + U8(" \xc2\xb7 ") + s8(ideaGroup(idea)).toUpperCase();
        const float btnsX = C.getRight();   // 1.70.5: the favourite, Similar and Save as mine sit in the preview's header: the title has the whole width
        // 1.70.5: a long description gets a third line (the preview moves down for it)
        const bool says3 = textWidth(ui(12.0f), s8(idea.says)) > C.getWidth() * 1.75f;
        const float pvTop = says3 ? 114.0f : 99.0f;
        if (textWidth(zetta(7, false, 0.3f), head) + 4 > btnsX - C.getX() - 72) head = s8(ideaGroup(idea)).toUpperCase();   // 1.70.1: the kind goes when the line is too long (its group stays)
        const float hw = std::min(btnsX - C.getX() - (changes ? 64.0f : 8.0f), textWidth(zetta(7, false, 0.3f), head) + 4);
        g.setColour(lightC.interpolatedWith(juce::Colours::white, 0.25f)); g.setFont(zetta(7, false, 0.3f));
        tDrawText(g, head, juce::Rectangle<float>(C.getX(), y, hw, 12), juce::Justification::centredLeft, true);
        if (changes) {   // after the text, never on it
            auto rs = juce::Rectangle<float>(C.getX() + hw + 8, y - 5, 52, 22);
            chip(g, rs, "Reset", ChipStyle::Ghost, isHover(rs), 6, 7);
            hit(rs, [this, show] { proc.edit("Reset idea", [show] (Doc& dd) { auto& t = dd.plan.tweaks[show]; t.energy = t.density = t.reg = t.swing = -1; if (!t.mixed()) dd.plan.tweaks.erase(show); }); }, "Back to the idea as it comes (your Console levels stay)");
        }
        g.setColour(text); g.setFont(ui(20.0f, Weight::Semibold));
        tDrawText(g, s8(idea.name), juce::Rectangle<float>(C.getX(), 33, C.getWidth(), 26), juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(12.0f));
        tDrawFittedText(g, s8(idea.says), juce::Rectangle<float>(C.getX(), 61, C.getWidth(), says3 ? 45.0f : 30.0f).toNearestInt(), juce::Justification::topLeft, says3 ? 3 : 2);   // 1.70: two lines when it needs them

        // the layers in score order (by their first instrument)
        std::vector<size_t> lord; for (size_t i = 0; i < idea.layers.size(); ++i) lord.push_back(i);
        { static const std::vector<int> all = [] { std::vector<int> ps, ks; for (int p = 0; p < kParts; ++p) ps.push_back(p); for (int k = 0; k < (int) percCatalog().size(); ++k) ks.push_back(k); return scoreOrder(ps, ks); }();
          auto first = [&] (size_t i) { const auto o = scoreOrder(idea.layers[i].parts, idea.layers[i].perc);
              return o.empty() ? (long) all.size() : (long) (std::find(all.begin(), all.end(), o.front()) - all.begin()); };
          std::stable_sort(lord.begin(), lord.end(), [&] (size_t a, size_t b) { return first(a) < first(b); }); }

        // 1.70: with many layers the preview gets shorter, so every layer card keeps its full size where it can
        const float cardsTop = juce::jlimit(185.0f, 255.0f, 505.0f - 66.0f * (float) lord.size()), cardsBottom = 505;
        {   // the preview: four bars, a lane per layer
            auto pv = juce::Rectangle<float>(C.getX(), pvTop, C.getWidth(), cardsTop - 16 - pvTop);
            g.setColour(juce::Colours::black.withAlpha(0.32f)); g.fillRoundedRectangle(pv, 8);
            g.setColour(juce::Colours::white.withAlpha(0.07f)); g.drawRoundedRectangle(pv.reduced(0.5f), 8, 1);
            for (int q = 1; q < 4; ++q) { g.setColour(juce::Colours::white.withAlpha(0.06f)); g.fillRect(pv.getX() + pv.getWidth() * q / 4.0f, pv.getY() + 30, 1.0f, pv.getHeight() - 38); }
            g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold));
            tDrawText(g, U8("Preview \xc2\xb7 4 bars"), juce::Rectangle<float>(pv.getX() + 11, pv.getY() + 10, 150, 16), juce::Justification::centredLeft);
            auto pb = juce::Rectangle<float>(pv.getRight() - 31, pv.getY() + 7, 22, 22);
            g.setColour(juce::Colour(0xffE9DFD2).withAlpha(isHover(pb) ? 1.0f : 0.9f)); g.fillEllipse(pb);
            { juce::Path tri; const float cx = pb.getCentreX() + 1, cy = pb.getCentreY(); tri.addTriangle(cx - 3.5f, cy - 5, cx - 3.5f, cy + 5, cx + 5, cy); g.setColour(juce::Colour(0xff1A110B)); g.fillPath(tri); }
            hit(pb, [this, show] { hearIt(show); }, "Hear this idea");
            const auto lanes = pv.reduced(10, 0).withTrimmedTop(34).withTrimmedBottom(10);
            const float lh = lanes.getHeight() / (float) std::max<size_t>(1, lord.size());
            for (size_t row = 0; row < lord.size(); ++row) {
                const Layer& l = idea.layers[lord[row]];
                const auto lr = juce::Rectangle<float>(lanes.getX(), lanes.getY() + row * lh, lanes.getWidth(), lh).reduced(0, std::min(3.0f, lh * 0.1f));
                for (int b = 0; b < 4; ++b) paintDashes(g, l, lr.withX(lr.getX() + lr.getWidth() * b / 4.0f).withWidth(lr.getWidth() / 4.0f).reduced(2, 0), roleColour(l.role));
            }
        }

        // 1.70.5: in the preview's header (drawn after it, so on top)
        {   // a favourite (for every song), and the ideas most like this one
            const float by = pvTop + 6, bRight = C.getRight() - 31 - 10;
            auto hr = juce::Rectangle<float>(bRight - 99.1f - 6 - 71.6f - 6 - 24, by, 24, 24);
            const bool fav = favs().count(s8(idea.name)) > 0;
            chip(g, hr, fav ? U8("\xe2\x99\xa5") : U8("\xe2\x99\xa1"), fav ? ChipStyle::Cyan : ChipStyle::Off, isHover(hr), 6, 9.0f);
            const juce::String nm = s8(idea.name);
            hit(hr, [this, nm] { toggleFav(nm); repaint(); }, fav ? "A favourite: click to take it off (FAVORITES at the top of the list shows them)" : "Keep it as a favourite, for every song");
            auto sm = juce::Rectangle<float>(hr.getRight() + 6, by, 71.6f, 24);
            chip(g, sm, U8("Similar \xe2\x96\xbe"), ChipStyle::Off, isHover(sm), 6, 7);
            hit(sm, [this, show, sm] {
                juce::PopupMenu m; m.addSectionHeader("Most like this one");
                const auto v = similarIdeas(proc.doc().plan, show, 12);
                for (int i : v) { const Idea& x = ideaAt(proc.doc().plan, i); juce::String ms; for (auto& t : ideaMoods(x)) ms << (ms.isEmpty() ? "" : ", ") << s8(t); m.addItem(1 + i, s8(x.name) + (ms.isNotEmpty() ? U8("  \xc2\xb7  ") + ms.toLowerCase() : juce::String())); }
                menu(m, sm, [this] (int r) { if (r > 0) { shown = r - 1; repaint(); } });
            }, "Ideas most like this one (the same kind)");
        }
        auto dup = juce::Rectangle<float>(C.getRight() - 31 - 10 - 99.1f, pvTop + 6, 99.1f, 24);
        chip(g, dup, idea.mine ? U8("Your idea \xe2\x96\xbe") : "Save as mine", ChipStyle::Off, isHover(dup), 6, 7);
        hit(dup, [this, show, dup] { if (ideaAt(proc.doc().plan, show).mine) mineMenu(show, dup); else duplicate(show); }, "Your own copy: change its instruments and layers freely; save it to your library for every song");
        // a card per layer
        const float step = std::min(70.0f, (cardsBottom - cardsTop) / (float) std::max<size_t>(1, lord.size()));
        const float ch = std::min(62.0f, step - 6);
        const bool roomy = ch >= 58;   // 1.70: two rows of buttons with room between them (at 56 they touched)
        const bool oneRow = ch < 44;   // 1.70: many layers: one row (name, its choices, Edit MIDI); its variation is in the section's card
        for (size_t row = 0; row < lord.size(); ++row) {
            const size_t li = lord[row];
            const Layer& l = idea.layers[li];
            const auto card = juce::Rectangle<float>(C.getX(), cardsTop + row * step, C.getWidth(), ch);
            g.setColour(juce::Colours::white.withAlpha(0.024f)); g.fillRoundedRectangle(card, 8);
            g.setColour(juce::Colours::white.withAlpha(0.07f)); g.drawRoundedRectangle(card.reduced(0.5f), 8, 1);
            const float row2 = roomy ? card.getBottom() - 26 : card.getBottom() - 22;
            const float chipH = roomy ? 22.0f : 18.0f;
            // what it plays: role, figure, articulation, octave (click to change)
            juce::String roleT = l.role == Role::AsWritten ? juce::String("As it is") : juce::String(roleName(l.role));
            juce::String figT = l.role == Role::SecondVoice ? (std::max(1, l.var) == 1 ? juce::String("Smart") : s8(secondVoiceName(l.var)).upToFirstOccurrenceOf(",", false, false)) + U8(" \xe2\x96\xbe")
                                : figureName(l.figure) + (l.rate != Rate::Auto && l.figure != Figure::Sustain && l.figure != Figure::Line ? juce::String(" ") + rateName(l.rate) : juce::String());
            const juce::String artT = l.art == Art::Auto ? juce::String("Art. auto") : juce::String(artShort(l.art));
            const juce::String on = (l.octave == 0 ? juce::String("As is") : l.octave > 0 ? "+" + juce::String(l.octave) + " oct" : juce::String(l.octave) + " oct") + (l.dblOct > 0 ? " +8va" : l.dblOct < 0 ? " +8vb" : "");
            const juce::String octT = on + U8(" \xe2\x96\xbe");
            const auto cf = ui(12.0f);
            const auto cf2 = roomy ? cf : ui(10.5f);
            // 1.70.5: the buttons get all the room the layer's name doesn't need (up to 120 kept for it), measured with Edit MIDI's width
            const float nameNeed = std::min(120.0f, textWidth(ui(12.0f, Weight::Semibold), s8(l.name)) + 4);
            const float maxW = card.getWidth() - 36 - nameNeed - (oneRow ? 75.0f : 0.0f);
            const float editW0 = textWidth(cf2, "Edit MIDI") + 18;
            auto needs = [&] { return std::array<float, 4> { textWidth(cf2, roleT) + 18, textWidth(cf2, figT) + 18, textWidth(cf2, artT) + 18, oneRow ? textWidth(cf2, octT) + 18 : std::max(editW0, textWidth(cf2, octT) + 18) }; };
            auto sum = [] (const std::array<float, 4>& a) { return a[0] + a[1] + a[2] + a[3] + 18; };
            auto nd = needs();
            if (sum(nd) > maxW) { figT = figT.replace(" triplet", "T"); nd = needs(); }
            if (sum(nd) > maxW) { figT = figT.replace("Arpeggio", "Arp.").replace("Ostinato", "Ostin."); nd = needs(); }
            if (sum(nd) > maxW) { roleT = roleT.replace("Countermelody", "Counter-mel."); nd = needs(); }
            if (sum(nd) > maxW) { figT = figT.replace("up-down", U8("\xe2\x86\x91\xe2\x86\x93")).replace("down-up", U8("\xe2\x86\x93\xe2\x86\x91")); nd = needs(); }   // 1.70.5: Arp. \u2191\u2193 1/16
            if (sum(nd) > maxW) { const float k = (maxW - 18) / (sum(nd) - 18); for (auto& v : nd) v = std::floor(v * k); }
            float cx = card.getRight() - 13 - (oneRow ? 75.0f : 0.0f);
            const float chipY = roomy ? card.getY() + 7 : oneRow ? card.getCentreY() - chipH / 2 : card.getY() + 4;
            auto place = [&] (float w) { cx -= w; auto r = juce::Rectangle<float>(cx, chipY, w, chipH); cx -= 6; return r; };
            const float editW = textWidth(cf2, "Edit MIDI") + 18;   // 1.70.2: Edit MIDI is the same size as the octave button above it
            if (!oneRow) nd[3] = std::max(nd[3], editW);
            const auto orr = place(nd[3]), ar = place(nd[2]), fr = place(nd[1]), rr = place(nd[0]);
            {   // the role, tinted in its colour
                if (typo::on) typo::box(g, rr, roleT);
                const auto rc = roleColour(l.role);
                g.setColour(rc.withAlpha(isHover(rr) ? 0.22f : 0.15f)); g.fillRoundedRectangle(rr, 6);
                g.setColour(rc.withAlpha(0.533f)); g.drawRoundedRectangle(rr.reduced(0.5f), 6, 1);
                g.setColour(rc.interpolatedWith(juce::Colour(0xffF3EADF), 0.55f)); g.setFont(cf2);
                tDrawText(g, roleT, rr, juce::Justification::centred, true);
            }
            chip(g, fr, figT, ChipStyle::Off, isHover(fr), 6, 7);
            chip(g, ar, artT, l.art != Art::Auto ? ChipStyle::Cyan : ChipStyle::Off, isHover(ar), 6, 7);
            chip(g, orr, octT, l.octave != 0 || l.dblOct != 0 ? ChipStyle::Cyan : ChipStyle::Off, isHover(orr), 6, 7);
            hit(rr, [this, show, li, rr] { layerMenu(show, (int) li, 0, rr); }, "The role of this layer");
            if (l.role == Role::SecondVoice) hit(fr, [this, show, li, fr] { intervalMenu(show, (int) li, fr); }, "The interval of the second voice: SMART (mostly 3rds, a 4th or 6th where it suits), or one you choose");
            else hit(fr, [this, show, li, fr] { layerMenu(show, (int) li, 1, fr); }, "What it plays: line, sustain, arpeggio, ostinato, runs...");
            hit(ar, [this, show, li, ar] { layerMenu(show, (int) li, 2, ar); }, "Articulation: auto lets Batuta choose from the notes; or pick one");
            hit(orr, [this, show, li, orr] { octaveMenu(show, (int) li, orr); }, "Which octave this layer's instruments play in");
            // its numbered variation here, and its exact MIDI
            const int vsec = varSection();
            const bool hasVar = vsec >= 0 && show == plan.sections[(size_t) vsec].idea && ((l.figure != Figure::Line && l.figure != Figure::Sustain) || l.role == Role::SecondVoice);
            auto mr = oneRow ? juce::Rectangle<float>(card.getRight() - 13 - 69, chipY, 69, chipH) : orr.withY(row2);
            chip(g, mr, "Edit MIDI", ChipStyle::Off, isHover(mr), 6, 7);
            hit(mr, [this, l] { editMidi(l); }, "Open the exact notes Batuta writes for this layer, to edit or fine-tune them");
            float partsRight = mr.getX() - 8;
            if (hasVar && !oneRow) { const float sw = 164; varStrip(g, {mr.getX() - 6 - sw, row2 + (roomy ? 1.0f : 0.0f), sw, roomy ? 20.0f : 18.0f}, vsec, l.parts, false); partsRight = mr.getX() - 14 - sw; }
            // the name, what it does, and who plays it
            const float tx = card.getX() + 15, nameW = rr.getX() - 8 - tx;
            g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold));
            tDrawText(g, s8(l.name), juce::Rectangle<float>(tx, oneRow ? card.getCentreY() - 8 : card.getY() + (roomy ? 9 : 5), nameW, 16), juce::Justification::centredLeft, true);
            // what it does: under its name when it fits there; else on hover (1.70: never cut off)
            const float saysW = nameW;   // 1.70.5: never under the buttons of the top row (it shows on hover when longer)
            if (roomy && textWidth(ui(10.5f), s8(l.says)) <= saysW) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, s8(l.says), juce::Rectangle<float>(tx, card.getY() + 26, saysW, 14), juce::Justification::centredLeft, true); }
            else if (l.says.size() > 0) hits.push_back({juce::Rectangle<float>(tx, card.getY() + 4, saysW, 36), [] (const juce::MouseEvent&) {}, s8(l.name) + ": " + s8(l.says), false});
            float px = tx;
            const float py = card.getBottom() - 12;
            const int rs = varSection();
            if (!oneRow) for (int it : scoreOrder(l.parts, l.perc)) {   // in score order, the percussion A to Z
                juce::String nm; juce::Colour dc; bool quiet = false;
                if (it >= kPercItem) {
                    const int k = it - kPercItem;
                    // no library of its own in Logic: who plays it instead, or that it's silent
                    const auto& dd = proc.doc(); const int own = percOutput(dd, k);
                    const bool missing = !dd.avail.empty() && (own < 0 || !dd.available(own));
                    const int so = percStandInOutput(dd, k);
                    nm = juce::String(percCatalog()[(size_t) k].name) + (!missing ? juce::String() : so >= 0 ? " (on the " + juce::String(part(outputAt(dd, so).part).name).toLowerCase() + ")" : juce::String(" (no library: silent)"));
                    dc = juce::Colour(percCatalog()[(size_t) k].colour); quiet = missing && so < 0;
                } else {
                    const bool rests = rs >= 0 && show == plan.sections[(size_t) rs].idea && plan.sections[(size_t) rs].cells[(size_t) it].role == Role::Rest;
                    nm = juce::String(part(it).name) + (rests ? " (rests)" : "");
                    dc = partColour(it); quiet = rests;
                }
                const float w = textWidth(ui(9.0f), nm);
                if (px + 9 + w > partsRight) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f)); tDrawText(g, U8("\xe2\x80\xa6"), juce::Rectangle<float>(px, py - 6, 12, 12), juce::Justification::centredLeft); break; }
                g.setColour(dc.withAlpha(quiet ? 0.3f : 1.0f)); g.fillEllipse(px, py - 2.5f, 5, 5);
                g.setColour(quiet ? faint : juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f));
                tDrawText(g, nm, juce::Rectangle<float>(px + 8, py - 6, w + 2, 12), juce::Justification::centredLeft);
                px += 8 + w + 9;
            }
            auto pr = oneRow ? juce::Rectangle<float>(tx, card.getY(), std::max(20.0f, nameW), card.getHeight()) : juce::Rectangle<float>(tx, py - 8, std::max(20.0f, partsRight - tx), 16);
            hit(pr, [this, show, li, pr] { partsMenu(show, (int) li, pr); }, "Which instruments play this layer");
        }
        // 1.70.5: a percussion idea whose instruments aren't among the players there would stay silent: say so, and offer to switch them on
        const auto offNow = ideaKind(ideaAt(plan, show)) == 3 ? offPlayers(plan, show, targetSections()) : std::vector<int>();
        if (!offNow.empty()) {
            auto sw = juce::Rectangle<float>(C.getRight() - 132, 500, 132, 26);
            g.setColour(juce::Colour(0xffE8A33D)); g.setFont(ui(10.5f));
            const float ww = C.getWidth() - 142;
            juce::String say = offList(offNow) + (offNow.size() == 1 ? " is" : " are") + U8(" off there, so it\xe2\x80\x99s silent.");
            if (textWidth(ui(10.5f), say) > ww) say = juce::String((int) offNow.size()) + U8(" of its instruments are off there, so it\xe2\x80\x99s silent.");
            tDrawText(g, say, juce::Rectangle<float>(C.getX(), 506, ww, 14), juce::Justification::centredLeft, true);
            hits.push_back({juce::Rectangle<float>(C.getX(), 500, ww, 26), [] (const juce::MouseEvent&) {}, offList(offNow) + U8(": switched off where this percussion plays (Stage \xe2\x80\xba the ensemble). Switch them on to hear it."), false});
            chip(g, sw, "Switch them on", ChipStyle::Amber, isHover(sw), 8, 8.5f);
            hit(sw, [this, show] { switchOnFor(show); }, "Switch these instruments on where this percussion plays, so you hear it");
        } else {
        // 1.72 SPEED: a rhythm or percussion idea (or a full ensemble's rhythm) in half time, as written, or double time,
        // in the sections it applies to (and live). The tune keeps its speed
        const int kindNow = ideaKind(ideaAt(plan, show));
        if (kindNow != 2) {
            const auto secs = targetSections();
            const bool percK = kindNow == 3;
            auto slotOf = [percK] (const Section& sc) -> int { return percK && sc.perc >= 0 ? sc.percSpeed : sc.speed; };
            const int cur = !secs.empty() ? slotOf(plan.sections[(size_t) secs.front()]) : slotOf(plan.live);
            juce::String where = secs.empty() ? juce::String("live") : secs.size() == 1 ? s8(plan.sections[(size_t) secs.front()].name) : juce::String((int) secs.size()) + " sections";
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));
            const juce::String lab = juce::String(percK ? "Percussion" : "Rhythm") + " speed in " + where;
            const float chipsW = 3 * 46 + 2 * 6;
            tDrawText(g, lab, juce::Rectangle<float>(C.getX(), 506, C.getWidth() - chipsW - 12, 14), juce::Justification::centredLeft, true);
            static const char* nm[3] = {"0.5x", "1x", "2x"};
            static const char* tip[3] = {"Half time: the rhythm's figures twice as long (one bar of the pattern over two). Your tune stays as it is",
                                         "As written", "Double time: the rhythm's figures twice as fast. Your tune stays as it is"};
            for (int i = 0; i < 3; ++i) {
                const int sp = i - 1;
                auto r = juce::Rectangle<float>(C.getRight() - chipsW + i * 52.0f, 500, 46, 26);
                chip(g, r, nm[i], cur == sp ? ChipStyle::On : ChipStyle::Off, isHover(r), 6, 7);
                hit(r, [this, sp, percK, secs] {
                    proc.edit(sp < 0 ? "Half time" : sp > 0 ? "Double time" : "As written", [sp, percK, secs] (Doc& dd) {
                        auto set = [&] (Section& sc) { if (percK && sc.perc >= 0) sc.percSpeed = sp; else sc.speed = sp; };
                        for (int si : secs) if (si >= 0 && si < (int) dd.plan.sections.size()) set(dd.plan.sections[(size_t) si]);
                        set(dd.plan.live);   // live plays it that way too
                    });
                    ed.toast(juce::String(speedName(sp)) + (secs.empty() ? juce::String(", live.") : juce::String(" here.")) + " Cmd+Z to undo.", 4);
                }, tip[i]);
            }
        } else {
        // no sliders here: the four knobs at the bottom of the window move this idea
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));
        tDrawText(g, "Energy, Density, Register and Swing: the four knobs below.", juce::Rectangle<float>(C.getX(), 506, C.getWidth(), 14), juce::Justification::centredLeft, true);
        }
        }
        // PLAY IT: your keyboard plays with it, live
        auto play = juce::Rectangle<float>(C.getX(), 536, 220, 34);
        const auto& lv = proc.doc().plan.live;
        const bool playingThis = proc.liveOn.load() && proc.liveChoice.load() == -1 && (lv.idea == show || lv.lead == show || lv.perc == show);
        chip(g, play, playingThis ? U8("\xe2\x99\xaa Playing") : U8("\xe2\x96\xb6 Play it"), playingThis ? ChipStyle::Cyan : ChipStyle::On, isHover(play), 8, 7.5f);
        hit(play, [this, show] {
            const int si0 = tryOnSection();
            if (proc.doc().plan.liveTarget == 1) ed.oneLineTab = 1;   // 1.71.2
            proc.edit("Try an idea live", [show, si0] (Doc& d) { tryIdea(d, show, si0); if (d.plan.liveTarget == 1) d.plan.liveTarget = 2; });   // a try-out: your sections stay as they are
            proc.liveChoice.store(-1); proc.setLive(true);
            {
                const auto& pl = proc.doc().plan;
                const juce::String inSec = si0 >= 0 && si0 < (int) pl.sections.size() ? U8(" (as it would sound in ") + s8(pl.sections[(size_t) si0].name) + ")" : juce::String();
                ed.toast(U8("Trying it: your keyboard plays \"") + s8(ideaLabel(pl, pl.live)) + "\"" + inSec + U8(". Nothing in your song changes until you press the button beside it."), 7);
            }
        }, "Play this idea yourself: your keyboard on Batuta's track, the orchestra answers in this idea");
        auto apply = juce::Rectangle<float>(C.getRight() - 220, 536, 220, 34);
        const bool inSection = ssi >= 0 && (plan.sections[(size_t) ssi].lead == show || plan.sections[(size_t) ssi].perc == show);
        const bool same = (show == scopeIdea() || inSection) && scope != 3 && !plan.sections.empty();
        const int kShow = ideaKind(ideaAt(plan, show));
        {   // one button: the idea goes into its own place there (a lead, a rhythm, percussion; an ensemble: everything)
            const juce::String where = ssi >= 0 ? s8(plan.sections[(size_t) ssi].name) : scopeName();
            const juce::String verb2 = kShow == 2 ? "Lead of " : kShow == 3 ? "Percussion of " : kShow == 1 ? "Rhythm of " : "Apply to ";
            chip(g, apply, same ? "In use: " + where : plan.sections.empty() ? juce::String("Start section A (4 bars) with it") : verb2 + where, same ? ChipStyle::Off : ChipStyle::Amber, isHover(apply), 8, 8.5f);
            if (!same) hit(apply, [this, show] { applyTo(show); }, kShow == 2 ? "Set it as the lead there: only the lead changes, the rhythm and percussion stay" : kShow == 3 ? "Set it as the percussion there: the rhythm and lead stay"
                                                                   : kShow == 1 ? "Set it as the rhythm there: the lead and percussion stay" : "The whole section plays this idea (everything there is replaced)");
        }

        // ---------------------------------------------------------------- where it goes
        auto Rp = panelBox(g, {851, 4, 332, 582}, "Apply to");
        {   // the scope: one segmented row
            auto seg = juce::Rectangle<float>(Rp.getX(), 46, Rp.getWidth(), 32); track(g, seg, 8);
            const int order[4] = {1, 0, 2, 3};
            const char* names[4] = {"Bars picked", "Section", "One bar", "Whole song"};
            const float iw = (seg.getWidth() - 8 - 6) / 4;
            for (int k = 0; k < 4; ++k) {
                const int i = order[k];
                auto r = juce::Rectangle<float>(seg.getX() + 4 + k * (iw + 2), seg.getY() + 4, iw, 24);
                const bool possible = (i != 0 && i != 2) || ed.hasSelection();
                if (scope == i) { g.setColour(juce::Colour(0xffE9DFD2)); g.fillRoundedRectangle(r, 6); }
                else if (isHover(r) && possible) { g.setColour(juce::Colours::white.withAlpha(0.05f)); g.fillRoundedRectangle(r, 6); }
                g.setColour(scope == i ? juce::Colour(0xff1A110B) : possible ? juce::Colour(0xffD9CDBF) : juce::Colour(0xff8C7E72).withAlpha(0.6f));
                g.setFont(ui(10.5f, scope == i ? Weight::Semibold : Weight::Medium)); tDrawText(g, names[i], r, juce::Justification::centred, true);
                if (possible && scope != i) hit(r, [this, i] { scope = i; shown = -1; }, i == 2 ? "One bar gets its own idea on top of its section's" : i == 0 ? "The bars you picked" : juce::String());
                else if (!possible) hit(r, [this, i] { ed.toast(i == 2 ? juce::String("Pick a bar first: click its number on the Podium or in Bar by bar below.") : juce::String("Pick bars first: drag across the bar numbers on the Podium or the Sections page."), 5); },
                                        i == 2 ? "Pick a bar first: click its number on the Podium or in Bar by bar below" : "Pick bars first: drag across the bar numbers on the Podium or the Sections page");
            }
        }
        sectionTitle(g, "Your song", {Rp.getX(), 94, 200, 16});
        y = 117;
        // every section fits: the cards get slimmer when the song has many
        const float listEnd = 430;
        const float sstep = juce::jlimit(26.0f, 52.0f, (listEnd - y) / (float) std::max<size_t>(1, plan.sections.size()));
        const bool slim = sstep < 46;
        for (size_t si = 0; si < plan.sections.size() && y + sstep - 6 <= listEnd + 1; ++si) {
            const auto& sec = plan.sections[si];
            auto r = juce::Rectangle<float>(Rp.getX(), y, Rp.getWidth(), sstep - 6);
            const bool on = scope == 1 && (int) si == ed.selectedSection;
            const auto sc = sectionColour((int) si);
            {
                juce::ColourGradient gr(sc.withAlpha(on ? 0.22f : 0.094f), r.getX(), 0, sc.withAlpha(0.0f), r.getX() + r.getWidth() * 0.7f, 0, false);
                g.setGradientFill(gr); g.fillRoundedRectangle(r, 6);
                g.setColour(sc.withAlpha(on ? 0.667f : isHover(r) ? 0.35f : 0.2f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1);
                juce::Graphics::ScopedSaveState ss(g); juce::Path cl; cl.addRoundedRectangle(r, 6); g.reduceClipRegion(cl);
                g.setColour(sc); g.fillRect(r.getX(), r.getY(), 3.0f, r.getHeight());
            }
            Section after = sec; if (on) chooseIdea(plan, after, show);
            const bool willChange = on && ideaLabel(plan, after) != ideaLabel(plan, sec);
            const juce::String ideaFull = s8(ideaLabel(plan, willChange ? after : sec)) + (willChange ? U8(" \xc2\xb7 was ") + s8(ideaLabel(plan, sec)) : juce::String());
            // 1.70: when "· was ..." doesn't fit, it goes (the whole on hover), not the new idea's name
            auto fitIdea = [&] (float w) {
                if (textWidth(ui(10.5f), ideaFull) <= w || !willChange) return ideaFull;
                const juce::String a = s8(ideaLabel(plan, after));
                if (textWidth(ui(10.5f), a) <= w || ideaKind(ideaAt(plan, show)) < 2) return a;
                return U8("+ ") + s8(ideaAt(plan, show).name);   // 1.70.5: a lead (or percussion) on top: its own name, the whole label on hover
            };
            const bool own = sec.lead < 0 && ideaHasOwnTune(plan, sec);   // a full ensemble: its own tune and rhythm can come off
            const bool rhythmOff = sec.lead >= 0 || sec.perc >= 0 || own;   // something on top that can play alone
            const juce::String barsText = U8("bars ") + juce::String(sec.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sec.endBar);
            // take the lead, the percussion or the rhythm off: small chips at the right of the selected card
            float rx = r.getRight() - 10;
            // 1.70.5: when the idea's name doesn't fit beside the chips, the chips go up to the first line (in place of the bars)
            float allChips = 0;
            if (on) {
                juce::StringArray cl; const bool offNow0 = sec.perc < 0 && percussionOff(sec);
                cl.add(offNow0 ? U8("+ Perc") : U8("\xe2\x88\x92 Perc"));
                if (own) { cl.add(sec.tuneOff ? U8("+ Lead") : U8("\xe2\x88\x92 Lead")); cl.add(sec.rhythmOff ? U8("+ Rhythm") : U8("\xe2\x88\x92 Rhythm")); }
                if (sec.lead >= 0) cl.add(U8("\xe2\x88\x92 Lead"));
                if (!sec.ownName.empty()) cl.add("Rename");
                if (rhythmOff && (sec.lead >= 0 || sec.perc >= 0)) cl.add(U8("\xe2\x88\x92 Rhythm"));
                for (auto& t : cl) allChips += textWidth(ui(9.0f, Weight::Medium), t) + 12 + 4;
            }
            const float besideW = r.getWidth() - 23 - (allChips > 0 ? allChips + 6 : 0);
            const bool chipsUp = on && !slim && allChips > 0 && textWidth(ui(10.5f), fitIdea(besideW)) > besideW;
            const float chipY = slim ? r.getCentreY() - 9 : chipsUp ? r.getY() + 6 : r.getY() + 24;
            if (slim && on) rx -= textWidth(ui(10.5f), barsText) + 8;
            const float chipsRight = rx;
            const size_t chipHits = hits.size();
            if (on) {
                const int sIdx = (int) si;
                auto chipAt = [&] (const juce::String& t) { const float w = textWidth(ui(9.0f, Weight::Medium), t) + 12; auto xr = juce::Rectangle<float>(rx - w, chipY, w, 18); rx -= w + 4;
                    g.setColour(juce::Colours::black.withAlpha(isHover(xr) ? 0.4f : 0.25f)); g.fillRoundedRectangle(xr, 5);
                    g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.18f)); g.drawRoundedRectangle(xr.reduced(0.5f), 5, 1);
                    g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(9.0f, Weight::Medium)); tDrawText(g, t, xr, juce::Justification::centred); return xr; };
                {   // percussion: the percussion idea on top, else the idea's own (off, or back on)
                    const bool offNow = sec.perc < 0 && percussionOff(sec);
                    const auto xr = chipAt(offNow ? U8("+ Perc") : U8("\xe2\x88\x92 Perc"));
                    hit(xr, [this, sIdx, offNow] { proc.edit(offNow ? "Percussion back on" : "Take off the percussion", [sIdx, offNow] (Doc& dd) { if (sIdx >= (int) dd.plan.sections.size()) return; auto& sc = dd.plan.sections[(size_t) sIdx]; if (sc.perc >= 0) sc.perc = -1; else setPercussionOff(sc, !offNow); }); },
                        offNow ? "Bring the percussion back in this section" : "Take the percussion off this section (a percussion idea on top, or the idea's own drums and timpani)");
                }
                if (own) {   // the ensemble's own tune, and its rhythm
                    const auto xr = chipAt(sec.tuneOff ? U8("+ Lead") : U8("\xe2\x88\x92 Lead"));
                    hit(xr, [this, sIdx] { proc.edit("The ensemble's tune", [sIdx] (Doc& dd) { if (sIdx < (int) dd.plan.sections.size()) { auto& sc = dd.plan.sections[(size_t) sIdx]; sc.tuneOff = !sc.tuneOff; if (sc.tuneOff) sc.rhythmOff = false; } }); },
                        sec.tuneOff ? "Bring the ensemble's tune back in this section" : "Take the ensemble's tune off this section (its rhythm keeps playing)");
                    const auto xr2 = chipAt(sec.rhythmOff ? U8("+ Rhythm") : U8("\xe2\x88\x92 Rhythm"));
                    hit(xr2, [this, sIdx] { proc.edit("The ensemble's rhythm", [sIdx] (Doc& dd) { if (sIdx < (int) dd.plan.sections.size()) { auto& sc = dd.plan.sections[(size_t) sIdx]; sc.rhythmOff = !sc.rhythmOff; if (sc.rhythmOff) sc.tuneOff = false; } }); },
                        sec.rhythmOff ? "Bring the ensemble's rhythm back in this section" : "Take the ensemble's rhythm (chords, bass, figures) off this section: its tune plays alone");
                }
                if (!sec.ownName.empty()) {   // 1.75.1: your orchestration (Magic piano): give it your name
                    const auto xr = chipAt("Rename");
                    hit(xr, [this, sIdx] {
                        const auto& pl = proc.doc().plan; if (sIdx >= (int) pl.sections.size()) return;
                        ed.askText("Name your orchestration", s8(pl.sections[(size_t) sIdx].ownName), [this, sIdx] (const juce::String& t) {
                            const std::string nm = t.trim().toStdString(); if (nm.empty()) return;
                            proc.edit("Name your orchestration", [sIdx, nm] (Doc& dd) { if (sIdx < (int) dd.plan.sections.size()) dd.plan.sections[(size_t) sIdx].ownName = nm; });
                        });
                    }, "Give your orchestration here (made with Orchestrate) your own name");
                }
                if (sec.lead >= 0) {
                    const auto xr = chipAt(U8("\xe2\x88\x92 Lead"));
                    hit(xr, [this, sIdx] { proc.edit("Take off the lead", [sIdx] (Doc& dd) { if (sIdx < (int) dd.plan.sections.size()) dd.plan.sections[(size_t) sIdx].lead = -1; }); }, "Take the lead idea off this section (its idea's own tune comes back)");
                }
                if (rhythmOff && (sec.lead >= 0 || sec.perc >= 0)) {
                    const auto xr = chipAt(U8("\xe2\x88\x92 Rhythm"));
                    hit(xr, [this, sIdx] { proc.edit("Take off the rhythm", [sIdx] (Doc& dd) { if (sIdx < (int) dd.plan.sections.size()) takeOffRhythm(dd.plan, dd.plan.sections[(size_t) sIdx]); }); }, "Take the rhythm idea off this section: the lead (or the percussion) plays alone");
                }
            }
            const float chipsW = chipsRight - rx;
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));
            if (slim) {
                g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, s8(sec.name), juce::Rectangle<float>(r.getX() + 13, r.getY(), 90, r.getHeight()), juce::Justification::centredLeft, true);
                g.setColour(willChange ? juce::Colour(0xffE8B66B) : juce::Colour(0xffD9CDBF)); g.setFont(ui(10.5f));
                tDrawText(g, fitIdea(r.getWidth() - 106 - 70 - chipsW), juce::Rectangle<float>(r.getX() + 106, r.getY(), r.getWidth() - 106 - 70 - chipsW, r.getHeight()), juce::Justification::centredLeft, true);
                g.setColour(juce::Colour(0xff8C7E72)); tDrawText(g, barsText, r.withTrimmedRight(10), juce::Justification::centredRight);
            } else {
                g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, s8(sec.name), juce::Rectangle<float>(r.getX() + 13, r.getY() + 7, chipsUp ? r.getWidth() - 23 - chipsW - 6 : r.getWidth() - 100, 16), juce::Justification::centredLeft, true);
                if (!chipsUp) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, barsText, juce::Rectangle<float>(r.getX(), r.getY() + 7, r.getWidth() - 10, 16), juce::Justification::centredRight); }
                const float iw = r.getWidth() - 23 - (chipsW > 0 && !chipsUp ? chipsW + 6 : 0);
                g.setColour(willChange ? juce::Colour(0xffE8B66B) : juce::Colour(0xffD9CDBF)); g.setFont(ui(10.5f));
                tDrawText(g, fitIdea(iw), juce::Rectangle<float>(r.getX() + 13, r.getY() + 25, iw, 15), juce::Justification::centredLeft, true);
            }
            hit(r, [this, si] { scope = 1; ed.selectedSection = (int) si; shown = -1; }, s8(sec.name) + U8(" \xc2\xb7 ") + barsText + U8(" \xc2\xb7 ") + ideaFull);
            // 1.70.2: the card's click goes under its buttons (- Rhythm, - Lead, - Perc): the last one registered answers, and
            // the card's came after them, so it took their clicks
            std::rotate(hits.begin() + (long) chipHits, hits.end() - 1, hits.end());
            y += sstep;
        }
        sectionTitle(g, "Bar by bar", {Rp.getX(), 439, 200, 16});
        const int bars = d.song.bars;
        const float bw = Rp.getWidth() / (float) std::max(1, bars);
        for (int b = 0; b < bars; ++b) {
            auto r = juce::Rectangle<float>(Rp.getX() + b * bw, 462, std::max(1.0f, bw - std::min(2.0f, bw * 0.3f)), 22);
            const int si = sectionAt(plan, b);
            const bool own = plan.barIdea.count(b) > 0;
            const bool sel = ed.hasSelection() && b >= ed.selFrom && b < ed.selTo;
            const auto sc = si >= 0 ? sectionColour(si) : juce::Colour(0xffB5A79A);
            g.setColour(sc.withAlpha(own ? 0.933f : isHover(r) ? 0.45f : 0.25f)); g.fillRoundedRectangle(r, 1.5f);
            if (sel) { g.setColour(juce::Colour(0xffF3EADF)); g.drawRoundedRectangle(r.expanded(0.5f), 1.5f, 1.2f); }
            hit(r, [this, b] { ed.select(b, b + 1); scope = 2; shown = -1; ed.moveTo(proc.doc().song.barStart(b)); }, "Bar " + juce::String(b + 1) + (own ? ": " + s8(ideaAt(proc.doc().plan, proc.doc().plan.barIdea.at(b)).name) : juce::String()));
        }
        bodyText(g, U8("A bright bar has its own idea, on top of its section's. Applying is one undo step (Cmd+Z)."), {Rp.getX(), 494, Rp.getWidth(), 32}, 10.5f, juce::Colour(0xff8C7E72));
    }

    // 1.70: the preview's notes: short dashes at the pattern's heights (long ones for held notes)
    void paintDashes(juce::Graphics& g, const Layer& l, juce::Rectangle<float> r, juce::Colour c) {
        g.setColour(c.withAlpha(0.85f));
        const bool held = l.figure == Figure::Sustain || l.figure == Figure::Swell || l.figure == Figure::Tremolo;
        if (held) { for (int k = 0; k < 3; ++k) g.fillRoundedRectangle(r.getX(), r.getY() + r.getHeight() * (0.25f + 0.22f * k), r.getWidth(), 2.5f, 1.0f); return; }
        const int steps = l.figure == Figure::Line ? 4 : 8;
        const float w = r.getWidth() / steps;
        for (int s = 0; s < steps; ++s) {
            bool on = true; float h = 0.5f;
            switch (l.figure) {
                case Figure::Line: h = 0.35f + 0.5f * std::abs(std::sin(s * 1.3f + r.getX() * 0.01f)); break;
                case Figure::Hits: on = s % 4 == 0; break;
                case Figure::Waltz: on = s % 4 != 0; break;
                case Figure::March: on = s % 2 == 0; break;
                case Figure::ArpUp: h = 0.15f + 0.7f * (s % 4) / 3.0f; break;
                case Figure::ArpDown: h = 0.85f - 0.7f * (s % 4) / 3.0f; break;
                case Figure::ArpUpDown: { const int m = s % 6; h = 0.15f + 0.7f * (m < 4 ? m : 6 - m) / 3.0f; break; }
                case Figure::ArpDownUp: case Figure::ArpThirds: case Figure::ArpFourths: case Figure::ArpRandom: case Figure::ArpPedal: case Figure::ArpInOut: case Figure::ScaleWave: case Figure::Turns: case Figure::Cascade: case Figure::Sighs:
                    h = 0.15f + 0.7f * (float) batuta::arpIndex(arpKindOf(l.figure), s, 5) / 4.0f; break;
                default: h = s % 2 == 0 ? 0.3f : 0.6f; break;
            }
            if (!on) continue;
            g.fillRoundedRectangle(r.getX() + s * w + 1, r.getBottom() - r.getHeight() * h, std::max(2.0f, w * (l.figure == Figure::Line ? 0.8f : 0.6f)), 2.5f, 1.0f);
        }
    }

    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
        if (e.position.x < 343 && e.position.y > listTop && e.position.y < listBottom) {
            scrollY = juce::jlimit(0.0f, std::max(0.0f, listHeight - (listBottom - listTop)), scrollY - w.deltaY * 120);
            repaint();
        }
    }
    void mouseDrag(const juce::MouseEvent& e) override { mouse = e.position; for (auto& h : hits) if (h.r.contains(e.mouseDownPosition) && h.tip == "Drag or click") { h.click(e); break; } }

    // 1.9: point at an idea and it plays (after a moment, so passing over the list doesn't start everything)
    void tick() override {
        const auto m = getMouseXYRelative().toFloat();
        int over = -1;
        if (isShowing() && isMouseOver(true)) for (auto& [r, i] : rows) if (r.contains(m)) over = i;
        const auto now = juce::Time::getMillisecondCounter();
        if (over != hoverIdea) { hoverIdea = over; hoverSince = now; heardIdea = -2; if (over < 0 && proc.auditioning()) proc.stopAudition(); }
        else if (over >= 0 && heardIdea != over && now - hoverSince > 350 && !proc.hostPlaying()) {
            heardIdea = over;
            if (proc.auditioning()) proc.stopAudition();
            if (proc.previewing()) proc.stopPreview();
            quietHear = true; hearIt(over); quietHear = false;
        }
        repaint();
    }
private:
    std::vector<std::pair<juce::Rectangle<float>, int>> rows;
    int shotPreview = -1;
    int hoverIdea = -1, heardIdea = -2; juce::uint32 hoverSince = 0; bool quietHear = false;
    juce::String family = "All";   // the funnel's second step (a group), "All"
    juce::String useF = "Any", feelF = "Any", levelF = "Any";   // 1.67: the scoring filters
    juce::String instF = "Any";   // 1.83.8: which instruments play it
    static bool playedBy(const Idea& x, const juce::String& fam) {
        const int f = fam == "Strings" ? 5 : fam == "Brass" ? 1 : fam == "Woodwinds" ? 0 : fam == "Percussion" ? 2 : fam == "Voices" ? 4 : 3;
        for (auto& l : x.layers) for (int p : l.parts) if (p >= 0 && p < kParts && scoreFamily(p) == f) return true;
        const juce::String word = f == 3 ? juce::String("Keys") : f == 4 ? juce::String("Voice") : f == 2 ? juce::String("Perc") : fam;
        const juce::String t = s8(ideaGroup(x)) + " " + s8(x.family) + " " + s8(x.name);
        if (t.containsIgnoreCase(word)) return true;
        if (f == 4 && t.containsIgnoreCase("Choir")) return true;
        if (f == 2) for (auto g : {"Drums", "Timpani", "Cymbals"}) if (t.containsIgnoreCase(g)) return true;
        return false;
    }
    int kindPick = -1;             // its first step: -1 all, else an idea kind
    juce::String meterPick = "Any";   // only the ideas made for this time signature ("7/8")
    juce::String search;           // 1.9.7: ideas whose name, words or layers have this
    bool favOnly = false;          // 1.9.7: only your favourites
    juce::String mood = "Any";     // 1.9.7: only ideas of this mood
    static juce::File favFile() { return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Favorite ideas.txt"); }
    static std::set<juce::String>& favs() {   // by name, for every song (Music > Batuta > Favorite ideas.txt)
        static std::set<juce::String> f = [] { std::set<juce::String> x; if (!audit::on) for (auto& l : juce::StringArray::fromLines(favFile().loadFileAsString())) if (l.trim().isNotEmpty()) x.insert(l.trim()); return x; }();
        return f;
    }
    static void toggleFav(const juce::String& name) {
        auto& f = favs(); if (f.count(name)) f.erase(name); else f.insert(name);
        if (audit::on) return;
        juce::StringArray a; for (auto& x : f) a.add(x);
        favFile().getParentDirectory().createDirectory(); favFile().replaceWithText(a.joinIntoString("\n"));
    }
    bool passes(const Idea& x) const {
        if (favOnly && !favs().count(s8(x.name))) return false;
        if (mood != "Any") { const auto m = ideaMoods(x); if (std::find(m.begin(), m.end(), mood.toStdString()) == m.end()) return false; }
        if (useF != "Any") { const auto u = ideaUses(x); if (std::find(u.begin(), u.end(), useF.toStdString()) == u.end()) return false; }   // 1.67
        if (feelF != "Any" && s8(ideaFeel(x)) != feelF) return false;
        if (levelF != "Any" && ideaIntensity(x) != levelF.getIntValue()) return false;
        if (instF != "Any" && !playedBy(x, instF)) return false;   // 1.83.8
        if (search.isNotEmpty()) {
            juce::String t = s8(x.name) + " " + s8(x.says) + " " + s8(x.family) + " " + s8(ideaGroup(x)) + " " + s8(ideaFeel(x));
            for (auto& u : ideaUses(x)) t << " " << s8(u);
            for (auto& l : x.layers) t << " " << s8(l.name) << " " << s8(l.says);
            for (auto& w : juce::StringArray::fromTokens(search, " ", "")) if (w.isNotEmpty() && !t.containsIgnoreCase(w)) return false;
        }
        return true;
    }
    int scope = 1, shown = -1;
    float scrollY = 0, listTop = 0, listBottom = 0, listHeight = 0;

    juce::String scopeName() const {
        const auto& p = proc.doc().plan;
        switch (scope) {
            case 0: return ed.hasSelection() ? (ed.selTo - ed.selFrom == 1 ? "bar " + juce::String(ed.selFrom + 1) : U8("bars ") + juce::String(ed.selFrom + 1) + U8("\xe2\x80\x93") + juce::String(ed.selTo)) : juce::String("the bars you pick");
            case 1: { const int si = juce::jlimit(0, (int) p.sections.size() - 1, ed.selectedSection); return p.sections.empty() ? juce::String("section") : "section " + s8(p.sections[(size_t) si].name) + U8(" \xc2\xb7 bars ") + juce::String(p.sections[(size_t) si].startBar + 1) + U8("\xe2\x80\x93") + juce::String(p.sections[(size_t) si].endBar); }
            case 2: return ed.hasSelection() ? "bar " + juce::String(ed.selFrom + 1) : juce::String("one bar");
            default: return "the whole song";
        }
    }
    // the section whose variations the layer strips change
    int varSection() const {
        const auto& p = proc.doc().plan;
        if (p.sections.empty()) return -1;
        if ((scope == 0 || scope == 2) && ed.hasSelection()) return sectionAt(p, ed.selFrom);
        return juce::jlimit(0, (int) p.sections.size() - 1, ed.selectedSection);
    }
    double scopeStartBeat() const {
        const auto& d = proc.doc();
        if ((scope == 0 || scope == 2) && ed.hasSelection()) return d.song.barStart(ed.selFrom);
        if (scope == 1 && !d.plan.sections.empty()) return d.song.barStart(d.plan.sections[(size_t) juce::jlimit(0, (int) d.plan.sections.size() - 1, ed.selectedSection)].startBar);
        return 0;
    }
    // the idea where it would go: what APPLY does, on a copy of the song
    static void applyIdea(Doc& d, int idea, int sc, int a, int b, int si, bool alone = false) {
        const bool addOn = !alone && ideaKind(ideaAt(d.plan, idea)) >= 2;   // a lead or percussion goes on top of the section's idea
        if (d.plan.sections.empty()) { addNewSection(d, 4, idea); return; }   // a new song: section A, 4 bars, with it
        if (alone) {   // 1.2: a lead alone: it becomes the idea there (no rhythm under it)
            auto only = [&] (Section& s) { if (s.silent) { s.silent = false; for (auto& c : s.cells) c = Cell(); } s.idea = idea; s.lead = -1; s.perc = -1; for (int x = s.startBar; x < s.endBar; ++x) d.plan.barIdea.erase(x); };
            if (sc == 3) for (auto& s : d.plan.sections) only(s);
            else if (sc == 1 && si >= 0 && si < (int) d.plan.sections.size()) only(d.plan.sections[(size_t) si]);
            else if (a >= 0) for (int x = a; x < b; ++x) d.plan.barIdea[x] = idea;
            return;
        }
        if (sc == 3) {   // 1.29: a Silence stays one (give it its own idea)
            for (auto& s : d.plan.sections) if (!s.silent) pickIdea(d.plan, s, idea);
            if (!addOn) for (auto it = d.plan.barIdea.begin(); it != d.plan.barIdea.end();) { const int sx = sectionAt(d.plan, it->first); if (sx >= 0 && d.plan.sections[(size_t) sx].silent) ++it; else it = d.plan.barIdea.erase(it); }
        }
        else if (sc == 1 && si >= 0 && si < (int) d.plan.sections.size()) {
            auto& s = d.plan.sections[(size_t) si]; pickIdea(d.plan, s, idea);
            if (!addOn) for (int x = s.startBar; x < s.endBar; ++x) d.plan.barIdea.erase(x);
        } else if (a >= 0) {
            {   // 1.29: bars inside a Silence: the Silence takes the idea (exactly it, alone)
                const int sx = sectionAt(d.plan, a);
                if (sx >= 0 && d.plan.sections[(size_t) sx].silent) { chooseIdea(d.plan, d.plan.sections[(size_t) sx], idea); return; }
            }
            if (ideaOnBars(d, a, b, idea, addOn)) return;   // 1.58: those bars become A.1 (or a whole section takes it), with the idea and its instruments
            if (addOn) { const int sx = sectionAt(d.plan, a); if (sx >= 0) chooseIdea(d.plan, d.plan.sections[(size_t) sx], idea); }   // bars take ideas; a lead goes on their section
            else for (int x = a; x < b; ++x) d.plan.barIdea[x] = idea;
        }
    }
    // a song with nothing written yet: four bars to hear an idea over (C, Am, F, G, with a tune and a bass)
    static void exampleSong(Doc& x, int idea) {
        Song& s = x.song;
        s.meter.clear(); s.tempo.clear(); s.keys.clear(); s.chords.clear(); s.chordEdits.clear(); s.chordEnds.clear();
        s.bars = 4;
        const int chords[4][3] = {{60, 64, 67}, {57, 60, 64}, {57, 60, 65}, {55, 59, 62}};
        const int bass[4] = {36, 45, 41, 43};
        const int tune[4][2] = {{76, 79}, {76, 72}, {77, 81}, {79, 74}};
        Line t {"Tune", LineRole::Melody, {}, true}, c {"Chords", LineRole::Harmony, {}, true}, b {"Bass", LineRole::Bass, {}, true};
        int id = 1;
        for (int bar = 0; bar < 4; ++bar) {
            const double st = s.barStart(bar), len = s.barLen(bar);
            for (int k : chords[bar]) c.notes.push_back(SNote {st, len * 0.98, k, 80, id++});
            b.notes.push_back(SNote {st, len * 0.98, bass[bar], 85, id++});
            t.notes.push_back(SNote {st, len * 0.48, tune[bar][0], 90, id++});
            t.notes.push_back(SNote {st + len * 0.5, len * 0.48, tune[bar][1], 90, id++});
        }
        s.lines = {t, c, b}; s.nextId = id; s.recInto = -1;
        analyse(s);
        x.plan.sections.clear(); x.plan.barIdea.clear(); x.plan.openEnd = true;
        addNewSection(x, 4, idea);
        x.expr.master.assign((size_t) std::max(2, (int) std::ceil(s.length() * x.expr.pointsPerBeat) + 1), 0.55f);
        x.expr.fit(s.length());
    }
    void hearIt(int idea) {
        if (proc.auditioning()) { proc.stopAudition(); repaint(); return; }
        if (proc.previewing()) { proc.stopPreview(); repaint(); return; }
        if (proc.hostPlaying()) { ed.toast("The DAW is playing. Stop your DAW to hear an idea in Batuta."); return; }
        Doc draft = proc.doc();
        bool notes = false; for (auto& l : draft.song.lines) notes |= l.on && !l.notes.empty();
        double from = 0, to = 0;
        if (!notes) {
            exampleSong(draft, idea); to = draft.song.length();
            if (!quietHear) ed.toast(U8("Nothing written in your song yet: \"") + s8(ideaAt(draft.plan, idea).name) + U8("\" over an example (C, Am, F, G). PLAY IT to play it yourself."), 6);
        } else if (draft.plan.sections.empty()) {   // notes but no sections yet: the idea on the whole song
            addNewSection(draft, draft.song.bars, idea); to = draft.song.length();
        } else {
            const int sc = scope, a = ed.selFrom, b = scope == 2 ? ed.selFrom + 1 : ed.selTo, si = juce::jlimit(0, (int) draft.plan.sections.size() - 1, ed.selectedSection);
            applyIdea(draft, idea, sc, a, b, si, true);   // 1.9.2: you hear the idea you point at, alone (not on top of what's there)
            from = scopeStartBeat();
            if ((sc == 0 || sc == 2) && ed.hasSelection()) to = draft.song.barStart(b);
            else if (sc == 1) to = draft.song.barStart(draft.plan.sections[(size_t) si].endBar);
            else to = draft.song.length();
        }
        proc.auditionDoc(draft, -1, from, std::max(from + 1.0, to), false);
        repaint();
    }
    // 1.9.5: PLAY IT is a try-out: your keyboard plays the idea as it would sound in the section you'd put it in (a lead
    // over that section's rhythm, percussion with it, an ensemble alone), and nothing in your song changes
    int tryOnSection() const {
        const auto& pl = proc.doc().plan;
        if (pl.sections.empty()) return -1;
        if (scope == 1) return juce::jlimit(0, (int) pl.sections.size() - 1, ed.selectedSection);
        if (ed.hasSelection()) { const int s0 = sectionAt(pl, ed.selFrom); if (s0 >= 0) return s0; }
        return juce::jlimit(0, (int) pl.sections.size() - 1, ed.selectedSection);
    }
    // 1.72.7 (your report of 12:50): a lead idea on top stays as you try others: say so, once per lead
    int toldLead = -1;
    void leadStillOn() {
        const auto& L = proc.doc().plan.live;
        if (L.lead < 0 || L.lead == L.idea || L.lead == toldLead) return;
        toldLead = L.lead;
        ed.toast(s8(ideaAt(proc.doc().plan, L.lead).name) + U8(" stays on top as the lead, with every idea you try. To take it off: \xe2\x88\x92 Lead on the section."), 7);
    }
    static void tryIdea(Doc& d, int idea, int si) {
        Section L;
        if (si >= 0 && si < (int) d.plan.sections.size()) { L = d.plan.sections[(size_t) si]; chooseIdea(d.plan, L, idea); }
        else { L.idea = idea; L.lead = -1; L.perc = -1; }
        L.name = "LIVE";
        d.plan.live = L; d.plan.liveFollow = -1;
        d.plan.liveFrom = si >= 0 && si < (int) d.plan.sections.size() ? si : -1;   // 1.17: its Mixer follows that section's, as it is now
    }
    // 1.70.5: the sections the idea goes to now (the scope), and its instruments switched off in any of them
    std::vector<int> targetSections() const {
        const auto& pl = proc.doc().plan; std::vector<int> v;
        if (pl.sections.empty()) return v;
        if (scope == 3) { for (int i = 0; i < (int) pl.sections.size(); ++i) if (!pl.sections[(size_t) i].silent) v.push_back(i); }
        else if (scope == 1) v.push_back(juce::jlimit(0, (int) pl.sections.size() - 1, ed.selectedSection));
        else if (ed.hasSelection()) { const int sx = sectionAt(pl, ed.selFrom); if (sx >= 0) v.push_back(sx); }
        return v;
    }
    static std::vector<int> offPlayers(const Plan& pl, int idea, const std::vector<int>& secs) {
        std::vector<int> off;
        if (idea < 0 || idea >= ideaCount(pl) || secs.empty()) return off;
        const Idea id = ideaAt(pl, idea);
        for (const auto& l : id.layers) for (int p : l.parts) {
            if (p < 0 || p >= kParts || std::find(off.begin(), off.end(), p) != off.end()) continue;
            for (int si : secs) if (!partOnAt(pl, si, p)) { off.push_back(p); break; }
        }
        return off;
    }
    static juce::String offList(const std::vector<int>& ps) {
        juce::String t;
        for (size_t i = 0; i < ps.size(); ++i) t << (i == 0 ? "" : i + 1 == ps.size() ? " and " : ", ") << part(ps[i]).name;
        return t;
    }
    void switchOnFor(int idea) {
        const auto secs = targetSections();
        const auto ps = offPlayers(proc.doc().plan, idea, secs);
        if (ps.empty()) return;
        proc.edit("Switch on the percussion", [secs, ps] (Doc& d) {
            bool song = false;
            for (int si : secs) {
                if (si < 0 || si >= (int) d.plan.sections.size()) continue;
                auto& s = d.plan.sections[(size_t) si];
                if (s.ensembleSec == -2) song = true;
                else for (int p : ps) { s.partOnSec[(size_t) p] = true; s.ensembleSec = -1; }
            }
            if (song) for (int p : ps) if (!d.plan.partOn[(size_t) p]) setPartOn(d.plan, d.song, p, true);
        });
        ed.toast(offList(ps) + (ps.size() == 1 ? " is" : " are") + U8(" on now. Cmd+Z to undo."), 5);
    }
    // 1.84.3, your rule: a section that already has an idea of this kind (a rhythm idea, a melody, a percussion) asks first:
    // "You already have a rhythm idea. Change it for this one?" Yes: the new idea plays it, with its own instruments. Where
    // you orchestrated with voices, the voices doing that job (your rhythm voices for a rhythm idea, your melody voice for a
    // melody) hand it to the idea; your other voices stay as they are.
    void applyTo(int idea, bool alone = false) {   // 1.84.6: Replace or Add on top (the editor asks, for the Podium too)
        ed.chooseIdeaAsking(targetSections(), idea, [this, idea, alone] { applyToNow(idea, alone); });
    }
    void applyToNow(int idea, bool alone) {
        const int sc = scope, a = ed.selFrom, b = scope == 2 ? ed.selFrom + 1 : ed.selTo, si = ed.selectedSection;
        proc.edit("Idea " + s8(ideaAt(proc.doc().plan, idea).name), [=] (Doc& d) { applyIdea(d, idea, sc, a, b, si, alone); if (d.plan.liveFollow == -1) d.plan.liveFollow = -2; });   // 1.4.6: live follows the sections you changed
        ed.checkClashes();   // 1.2: a rhythm and a lead asking one instrument for two parts: the orchestrator's check
        {
            const auto& pl = proc.doc().plan;
            const int sx = si >= 0 && si < (int) pl.sections.size() ? si : -1;
            if (sc == 1 && sx >= 0) ed.toast(s8(pl.sections[(size_t) sx].name) + U8(" plays ") + s8(ideaLabel(pl, pl.sections[(size_t) sx])) + U8(". Cmd+Z to undo."));
            else ed.toast(s8(ideaAt(pl, idea).name) + " on " + scopeName() + U8(". Cmd+Z to undo."));
            if (ideaKind(ideaAt(pl, idea)) == 3) {   // 1.70.5: silent because its instruments are switched off there
                const auto off = offPlayers(pl, idea, targetSections());
                if (!off.empty()) ed.toast(offList(off) + (off.size() == 1 ? " is" : " are") + U8(" switched off there, so this percussion is silent. Press \xe2\x80\x9cSwitch them on\xe2\x80\x9d under the idea."), 8);
            }
        }
        shown = -1;
    }
    void setTweak(int idea, int which, float v) {
        proc.edit("Adjust idea", [=] (Doc& d) {
            auto& t = d.plan.tweaks[idea];
            const Idea base = ideaAt(d.plan, idea);
            if (t.energy < 0) t.energy = base.energy;
            if (t.density < 0) t.density = base.density;
            if (t.reg < 0) t.reg = base.reg;
            if (t.swing < 0) t.swing = base.swing;
            (which == 0 ? t.energy : which == 1 ? t.density : which == 2 ? t.reg : t.swing) = v;
        });
    }
    // ---- idea packs
    void packsMenu(juce::Rectangle<float> where) {
        const auto& plan = proc.doc().plan;
        std::vector<std::string> packs(ideaPacks().begin(), ideaPacks().end());
        for (auto& i : plan.mine) if (!i.pack.empty() && std::find(packs.begin(), packs.end(), i.pack) == packs.end()) packs.push_back(i.pack);
        juce::PopupMenu m;
        m.addSectionHeader("Packs in the list");
        for (size_t k = 0; k < packs.size(); ++k) {
            auto it = plan.packsOn.find(packs[k]);
            int n = 0; for (int i = 0; i < ideaCount(plan); ++i) n += ideaAt(plan, i).pack == packs[k];
            m.addItem(1 + (int) k, s8(packs[k]) + "  (" + juce::String(n) + " ideas)", true, it == plan.packsOn.end() || it->second);
        }
        m.addSeparator();
        {   // 1.4.6
            const auto lib = libraryIdeas();
            juce::PopupMenu from;
            for (size_t k = 0; k < lib.size(); ++k) from.addItem(1000 + (int) k, s8(lib[k].name));
            if (lib.empty()) from.addItem(-1, U8("Nothing yet: on an idea of yours, YOUR IDEA \xe2\x96\xbe \xe2\x80\xba Save to your library"), false);
            m.addSubMenu("From your library", from);
        }
        {   // 1.14: take things out of your library, delete packs you saved
            const auto lib = libraryIdeas();
            juce::PopupMenu dl; for (size_t k = 0; k < lib.size(); ++k) dl.addItem(3000 + (int) k, s8(lib[k].name));
            m.addSubMenu("Delete from your library", dl, !lib.empty());
            juce::PopupMenu dp; auto pf = packsFolder().findChildFiles(juce::File::findFiles, false, "*.batutapack"); pf.sort();
            int n = 0; for (int k = 0; k < pf.size(); ++k) if (pf[k] != libraryFile()) { dp.addItem(4000 + k, pf[k].getFileNameWithoutExtension()); ++n; }
            m.addSubMenu("Delete a saved pack", dp, n > 0);
        }
        m.addItem(100, U8("Export your ideas (Mine) as a pack\xe2\x80\xa6"), !plan.mine.empty());
        m.addItem(101, U8("Import a pack\xe2\x80\xa6"));
        menu(m, where, [this, packs] (int r) {
            if (r >= 1 && r <= (int) packs.size()) {
                const auto name = packs[(size_t) r - 1];
                proc.edit("Idea pack", [name] (Doc& d) { auto it = d.plan.packsOn.find(name); const bool on = it == d.plan.packsOn.end() || it->second; d.plan.packsOn[name] = !on; });
            }
            if (r >= 4000) {
                auto pf = packsFolder().findChildFiles(juce::File::findFiles, false, "*.batutapack"); pf.sort();
                if (r - 4000 < pf.size()) { const auto f = pf[r - 4000]; ed.deleteOrKeep(f.getFileNameWithoutExtension(), "this idea pack", [this, f] { if (!f.moveToTrash()) f.deleteFile(); ed.toast(U8("Deleted the pack ") + f.getFileNameWithoutExtension() + U8(" (it's in the Trash)."), 5); }); }
                return;
            }
            if (r >= 3000) {
                const auto lib = libraryIdeas(); if (r - 3000 >= (int) lib.size()) return;
                const juce::String nm = s8(lib[(size_t) (r - 3000)].name);
                ed.deleteOrKeep(nm, "this idea from your library (songs that already use it keep it)", [this, nm] {
                    auto x = juce::XmlDocument::parse(libraryFile()); if (!x) return;
                    for (auto* e : x->getChildIterator()) if (e->getStringAttribute("name") == nm) { x->removeChildElement(e, true); break; }
                    x->writeTo(libraryFile()); ed.toast(U8("Took ") + nm + U8(" out of your library."), 5);
                });
                return;
            }
            if (r >= 1000) { const auto lib = libraryIdeas(); if (r - 1000 < (int) lib.size()) bringFromLibrary(lib[(size_t) (r - 1000)]); return; }
            if (r == 100) exportPack();
            if (r == 101) importPack();
        });
    }
    // 1.4.6: an idea in a pack or your library (everything about it: second voice intervals, octave doublings...)
    static void ideaToXml(juce::XmlElement& e, const Idea& idea) {
        e.setAttribute("name", s8(idea.name)); e.setAttribute("says", s8(idea.says)); e.setAttribute("energy", idea.energy); e.setAttribute("density", idea.density);
        e.setAttribute("reg", idea.reg); e.setAttribute("swing", idea.swing);
        for (auto& l : idea.layers) {
            auto* le = e.createNewChildElement("Layer");
            le->setAttribute("name", s8(l.name)); le->setAttribute("says", s8(l.says)); le->setAttribute("role", (int) l.role); le->setAttribute("figure", (int) l.figure);
            le->setAttribute("rate", (int) l.rate); le->setAttribute("level", l.level); le->setAttribute("octave", l.octave); le->setAttribute("art", (int) l.art);
            juce::String ps; for (int p : l.parts) ps << (ps.isEmpty() ? "" : ",") << p;
            le->setAttribute("parts", ps);
            if (l.var != 0) le->setAttribute("var", l.var);
            if (l.dblOct != 0) le->setAttribute("dblOct", l.dblOct);
            if (l.asPlayed) le->setAttribute("asPlayed", true);
            if (!l.perc.empty()) { juce::String pk; for (int k : l.perc) pk << (pk.isEmpty() ? "" : ",") << k; le->setAttribute("perc", pk); }
            if (!l.pattern.empty()) { le->setAttribute("pattern", juce::String(patternToText(l.pattern))); le->setAttribute("patBase", l.patBase); le->setAttribute("patBars", l.patBars); }   // 1.81
        }
    }
    static Idea ideaFromXml(const juce::XmlElement& e, const std::string& pack) {
        Idea idea; idea.family = "Mine"; idea.mine = true; idea.pack = pack;
        idea.name = e.getStringAttribute("name").toStdString(); idea.says = e.getStringAttribute("says").toStdString();
        idea.energy = (float) e.getDoubleAttribute("energy", 0.5); idea.density = (float) e.getDoubleAttribute("density", 0.5); idea.reg = (float) e.getDoubleAttribute("reg", 0.5); idea.swing = (float) e.getDoubleAttribute("swing", 0);
        for (auto* le : e.getChildIterator()) {
            Layer l; l.name = le->getStringAttribute("name").toStdString(); l.says = le->getStringAttribute("says").toStdString();
            l.role = (Role) juce::jlimit(-1, (int) Role::Count - 1, le->getIntAttribute("role")); l.figure = (Figure) juce::jlimit(-1, (int) Figure::Count - 1, le->getIntAttribute("figure"));
            l.rate = (Rate) le->getIntAttribute("rate", -1); l.level = le->getIntAttribute("level", 2); l.octave = le->getIntAttribute("octave"); l.art = (Art) le->getIntAttribute("art", -1);
            for (auto& t : juce::StringArray::fromTokens(le->getStringAttribute("parts"), ",", "")) { const int p = t.getIntValue(); if (p >= 0 && p < kParts) l.parts.push_back(p); }
            l.var = le->getIntAttribute("var", 0); l.dblOct = juce::jlimit(-1, 1, le->getIntAttribute("dblOct", 0)); l.asPlayed = le->getBoolAttribute("asPlayed", false);
            for (auto& t : juce::StringArray::fromTokens(le->getStringAttribute("perc"), ",", "")) { const int k = t.getIntValue(); if (k >= 0 && k < (int) percCatalog().size()) l.perc.push_back(k); }
            l.pattern = patternFromText(le->getStringAttribute("pattern").toStdString()); l.patBase = juce::jlimit(0, 127, le->getIntAttribute("patBase", 60)); l.patBars = juce::jlimit(1, 4, le->getIntAttribute("patBars", 1));   // 1.81
            idea.layers.push_back(l);
        }
        windsToParts(idea);   // 1.69.4: its bass winds are its instruments now
        return idea;
    }
    // 1.4.6: your library: ideas you keep for every song (Music > Batuta > Idea Packs > My library.batutapack)
    static juce::File libraryFile() { return packsFolder().getChildFile("My library.batutapack"); }
    static std::vector<Idea> libraryIdeas() {
        std::vector<Idea> v;
        auto x = libraryFile().existsAsFile() ? juce::XmlDocument::parse(libraryFile()) : nullptr;
        if (x && x->hasTagName("BatutaPack")) for (auto* e : x->getChildIterator()) { auto i = ideaFromXml(*e, ""); if (!i.layers.empty()) v.push_back(i); }
        return v;
    }
    void saveToLibrary(int show) {
        const Idea idea0 = tweaked(proc.doc().plan, show);
        bool exists = false; for (auto& q : libraryIdeas()) exists |= q.name == idea0.name;
        if (exists) { ed.replaceOrCancel(s8(idea0.name), "an idea in your library", [this, show] { writeToLibrary(show); }); return; }   // 1.14
        writeToLibrary(show);
    }
    void writeToLibrary(int show) {
        const Idea idea = tweaked(proc.doc().plan, show);
        auto x = libraryFile().existsAsFile() ? juce::XmlDocument::parse(libraryFile()) : nullptr;
        if (!x || !x->hasTagName("BatutaPack")) { x = std::make_unique<juce::XmlElement>("BatutaPack"); x->setAttribute("name", "My library"); x->setAttribute("version", "1.4.6"); }
        for (auto* e : x->getChildIterator()) if (e->getStringAttribute("name") == s8(idea.name)) { x->removeChildElement(e, true); break; }
        ideaToXml(*x->createNewChildElement("Idea"), idea);
        packsFolder().createDirectory();
        const bool ok = x->writeTo(libraryFile());
        ed.toast(ok ? U8("\xe2\x80\x9c") + s8(idea.name) + U8("\xe2\x80\x9d is in your library: in any song, Packs \xe2\x96\xbe \xe2\x80\xba From your library.") : juce::String("Batuta couldn't write your library (Music > Batuta > Idea Packs)."), 7);
    }
    void bringFromLibrary(const Idea& li) {
        const auto& plan = proc.doc().plan;
        for (size_t k = 0; k < plan.mine.size(); ++k) if (plan.mine[k].name == li.name) { shown = (int) builtInIdeas().size() + (int) k; family = "Mine"; kindPick = -1; ed.toast(U8("Already in this song (Mine)."), 4); return; }
        int index = 0;
        proc.edit("From your library", [&] (Doc& d) { d.plan.mine.push_back(li); index = (int) builtInIdeas().size() + (int) d.plan.mine.size() - 1; });
        shown = index; family = "Mine"; kindPick = -1;
        ed.toast(U8("\xe2\x80\x9c") + s8(li.name) + U8("\xe2\x80\x9d from your library, in this song's ideas (Mine)."), 5);
    }
    void mineMenu(int show, juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addItem(1, U8("Rename\xe2\x80\xa6"));
        m.addItem(2, U8("Save to your library (for every song)"));
        m.addSeparator();
        m.addItem(3, U8("Delete this idea\xe2\x80\xa6"));   // 1.14
        menu(m, where, [this, show] (int r) { if (r == 1) renameMine(show); if (r == 2) saveToLibrary(show); if (r == 3) deleteMine(show); });
    }
    void deleteMine(int i) {   // 1.14: one of your ideas, out of this song (the sections that used it go back to the first idea)
        const int base = (int) builtInIdeas().size(), m = i - base;
        if (m < 0 || m >= (int) proc.doc().plan.mine.size()) return;
        const juce::String nm = s8(proc.doc().plan.mine[(size_t) m].name);
        ed.deleteOrKeep(nm, U8("this idea from this song. Sections that use it play the first idea instead. Cmd+Z brings it back"), [this, base, m, nm] {
            proc.edit("Delete idea", [base, m] (Doc& d) {
                if (m >= (int) d.plan.mine.size()) return;
                d.plan.mine.erase(d.plan.mine.begin() + m);
                const int gone = base + m;
                auto fix = [gone] (int& x, int instead) { if (x == gone) x = instead; else if (x > gone) --x; };
                for (auto* sec : {&d.plan.live}) { fix(sec->idea, 0); fix(sec->lead, -1); fix(sec->perc, -1); }
                for (auto& sec : d.plan.sections) { fix(sec.idea, 0); fix(sec.lead, -1); fix(sec.perc, -1); }
            });
            ed.toast(U8("Deleted the idea ") + nm + U8(". Cmd+Z brings it back."), 5);
        });
    }
    static juce::File packsFolder() { return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Idea Packs"); }
    void exportPack() {
        ed.askText("Name of your pack", "My pack", [this] (const juce::String& t) {
            juce::XmlElement x("BatutaPack");
            x.setAttribute("name", t); x.setAttribute("version", "1.3");
            for (auto& idea : proc.doc().plan.mine) ideaToXml(*x.createNewChildElement("Idea"), idea);
            packsFolder().createDirectory();
            auto f = packsFolder().getChildFile(juce::File::createLegalFileName(t) + ".batutapack");
            auto xs = std::make_shared<juce::XmlElement>(x);
            auto write = [this, f, xs] {
                xs->writeTo(f);
                if (!audit::on) f.revealToUser();
                ed.toast(U8("Saved the pack ") + f.getFileName() + U8(" (Music \xe2\x80\xba Batuta \xe2\x80\xba Idea Packs): send it to a friend, who imports it from Packs \xe2\x96\xbe."), 8);
            };
            if (f.existsAsFile()) ed.replaceOrCancel(t, "an idea pack", write); else write();   // 1.14
        });
    }
    void importPack() {
        packChooser = std::make_unique<juce::FileChooser>("A Batuta idea pack", juce::File::getSpecialLocation(juce::File::userDesktopDirectory), "*.batutapack");
        if (!audit::on) packChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
            const auto f = fc.getResult();
            auto x = f.existsAsFile() ? juce::XmlDocument::parse(f) : nullptr;
            if (!x || !x->hasTagName("BatutaPack")) { if (f.existsAsFile()) ed.toast("That file isn't a Batuta idea pack."); return; }
            const auto packName = x->getStringAttribute("name", f.getFileNameWithoutExtension()).toStdString();
            std::vector<Idea> got;
            for (auto* e : x->getChildIterator()) { auto idea = ideaFromXml(*e, packName); if (!idea.layers.empty()) got.push_back(idea); }
            const int n = (int) got.size();
            proc.edit("Import idea pack", [got] (Doc& d) { for (auto& i : got) d.plan.mine.push_back(i); });
            family = "Mine"; kindPick = -1;
            ed.toast(juce::String(n) + " ideas from the pack " + s8(packName) + " (in Mine). Cmd+Z to undo.", 6);
        });
    }
    std::unique_ptr<juce::FileChooser> packChooser;
    int duplicate(int from, bool showMine = true) {
        Idea copy = tweaked(proc.doc().plan, from);
        copy.mine = true; copy.family = "Mine";
        copy.name = copy.name + " (mine)";
        int index = 0;
        proc.edit("New idea", [&] (Doc& d) { d.plan.mine.push_back(copy); index = (int) builtInIdeas().size() + (int) d.plan.mine.size() - 1; });
        shown = index; if (showMine) { family = "Mine"; kindPick = -1; }   // 1.9.4: changing a layer keeps the list as it was
        ed.toast(showMine ? U8("Saved in your ideas (Mine). Change its layers freely.") : U8("Your change made a copy of this idea (Mine), playing where the original played here. The original stays as it was."), 7);
        return index;
    }
    void renameMine(int i) {
        const int m = i - (int) builtInIdeas().size();
        ed.askText("Name of your idea", s8(ideaAt(proc.doc().plan, i).name), [this, m] (const juce::String& t) {
            proc.edit("Rename idea", [m, t] (Doc& d) { if (m >= 0 && m < (int) d.plan.mine.size()) d.plan.mine[(size_t) m].name = t.toStdString(); });
        });
    }
    // changing a layer: built-in ideas are copied into yours first
    template <typename F> void changeLayer(int idea, int li, F f) {
        int target = idea;
        if (!ideaAt(proc.doc().plan, idea).mine) {
            target = duplicate(idea, false);
            // the copy replaces the original wherever this view applies
            const int t = target;
            const int sc = scope, si = ed.selectedSection;
            // 1.4.6: your copy plays wherever the original played in what you're looking at (the section, the bars you
            // selected, the whole song) and in the LIVE column: as the idea, its lead or its percussion
            const int a0 = ed.selFrom, b0 = scope == 2 ? ed.selFrom + 1 : ed.selTo; const bool sel = ed.hasSelection();
            proc.edit("Use your copy", [=] (Doc& d) {
                carryIdea(d.plan, idea, t);   // 1.61: the faders and knobs you set on the original
                auto swap = [&] (Section& x) { if (x.idea == idea || x.lead == idea || x.perc == idea) carryIdeaMix(x, idea, t); if (x.idea == idea) x.idea = t; if (x.lead == idea) x.lead = t; if (x.perc == idea) x.perc = t; };
                for (int k = 0; k < (int) d.plan.sections.size(); ++k) {
                    auto& x = d.plan.sections[(size_t) k];
                    const bool here = sc == 3 || (sc == 1 && k == si) || ((sc == 0 || sc == 2) && sel && x.startBar < b0 && x.endBar > a0) || ((sc == 0 || sc == 2) && !sel && k == si);
                    if (here) swap(x);
                }
                for (auto& [bar, id] : d.plan.barIdea) if (id == idea && (sc == 3 || (sel && bar >= a0 && bar < b0))) id = t;
                swap(d.plan.live);
            }, false);
        }
        const int m = target - (int) builtInIdeas().size();
        proc.edit("Change layer", [=] (Doc& d) { if (m >= 0 && m < (int) d.plan.mine.size() && li < (int) d.plan.mine[(size_t) m].layers.size()) f(d.plan.mine[(size_t) m].layers[(size_t) li]); });
        shown = target;
    }
    void intervalMenu(int idea, int li, juce::Rectangle<float> where) {
        const auto& l = ideaAt(proc.doc().plan, idea).layers[(size_t) li];
        juce::PopupMenu m; m.addSectionHeader("The second voice plays");
        for (int v = 1; v <= kVariations; ++v) { m.addItem(v, s8(secondVoiceName(v)), true, std::max(1, l.var) == v); if (v == 1) m.addSeparator(); }
        menu(m, where, [this, idea, li] (int r) { if (r > 0) changeLayer(idea, li, [r] (Layer& x) { x.var = r; }); });
    }
    void octaveMenu(int idea, int li, juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader("This layer plays");
        const char* names[5] = {"2 octaves down", "1 octave down", "As written", "1 octave up", "2 octaves up"};
        const auto& ly = ideaAt(proc.doc().plan, idea).layers[(size_t) li];
        for (int k = -2; k <= 2; ++k) m.addItem(10 + k, names[k + 2], true, ly.octave == k);
        m.addSeparator(); m.addSectionHeader("And doubled (the same instruments, two octaves at once)");
        m.addItem(20, "No doubling", true, ly.dblOct == 0);
        m.addItem(21, "Also an octave above (8va)", true, ly.dblOct > 0);
        m.addItem(19, "Also an octave below (8vb)", true, ly.dblOct < 0);
        menu(m, where, [this, idea, li] (int r) {
            if (r >= 19 && r <= 21) { changeLayer(idea, li, [r] (Layer& l) { l.dblOct = r - 20; }); return; }
            if (r > 0) changeLayer(idea, li, [r] (Layer& l) { l.octave = r - 10; });
        });
    }
    void editMidi(const Layer& l) {
        const auto& d = proc.doc();
        int bar = 0;
        if ((scope == 0 || scope == 2) && ed.hasSelection()) bar = ed.selFrom;
        else if (!d.plan.sections.empty()) bar = d.plan.sections[(size_t) juce::jlimit(0, (int) d.plan.sections.size() - 1, ed.selectedSection)].startBar;
        // the first of its instruments that plays there
        int p = l.parts.empty() ? V1 : l.parts.front();
        const double a = d.song.barStart(bar), b = d.song.barStart(bar + 1);
        for (int q : l.parts) { bool plays = false; for (auto& n : proc.arrangement().parts[(size_t) q]) if (n.start >= a && n.start < b) { plays = true; break; } if (plays) { p = q; break; } }
        ed.showCloseUp(p, bar);
    }
    void layerMenu(int idea, int li, int what, juce::Rectangle<float> where) {
        juce::PopupMenu m;
        if (what == 0) { m.addSectionHeader("Role"); for (int r = 0; r < (int) Role::Count; ++r) m.addItem(1 + r, roleName((Role) r)); }
        if (what == 1) {
            m.addSectionHeader("What it plays");
            for (int f = 0; f < (int) Figure::Count; ++f) m.addItem(1 + f, figureName((Figure) f));
            m.addSeparator(); m.addSectionHeader("How fast (arpeggios, pulses, runs)");
            for (int r = 0; r < (int) Rate::Count; ++r) m.addItem(100 + r, rateName((Rate) r));
        }
        if (what == 2) {   // 1.3.1: the ones its instruments play, and what your library makes of each
            m.addSectionHeader("Articulation"); m.addItem(1, "Auto (Batuta chooses from the notes)");
            std::vector<int> ps;
            { const Idea& x = ideaAt(proc.doc().plan, idea); if (li >= 0 && li < (int) x.layers.size()) ps = x.layers[(size_t) li].parts; }
            for (int a = 0; a < (int) Art::Count; ++a) {
                int who = -1; for (int q : ps) if (artFitsPart(q, (Art) a)) { who = q; break; }
                if (ps.empty()) who = V1;
                if (who >= 0) m.addItem(2 + a, proc.artChoiceLabel(who, (Art) a));
            }
        }
        menu(m, where, [this, idea, li, what] (int r) {
            if (r <= 0) return;
            changeLayer(idea, li, [=] (Layer& l) {
                if (what == 0) l.role = (Role) (r - 1);
                if (what == 1 && r < 100) l.figure = (Figure) (r - 1);
                if (what == 1 && r >= 100) l.rate = (Rate) (r - 100);
                if (what == 2) l.art = r == 1 ? Art::Auto : (Art) (r - 2);
            });
        });
    }
    void partsMenu(int idea, int li, juce::Rectangle<float> where) {
        const Idea& id = ideaAt(proc.doc().plan, idea);
        if (li >= (int) id.layers.size()) return;
        const auto parts = id.layers[(size_t) li].parts;
        juce::PopupMenu m;
        // rest: only in this section, the idea stays as it is
        const int vsec = varSection();
        const auto& plan = proc.doc().plan;
        if (vsec >= 0) {
            const auto& sec = plan.sections[(size_t) vsec];
            m.addSectionHeader("Rest in section " + s8(sec.name) + " (the idea stays as it is)");
            bool allRest = true;
            for (int p : scoreOrder(parts, {})) { const bool rests = sec.cells[(size_t) p].role == Role::Rest; allRest &= rests; m.addItem(500 + p, juce::String(part(p).name) + " rests here", true, rests); }
            if (parts.size() > 1) m.addItem(499, "The whole layer rests here", true, allRest);
            m.addSeparator();
        }
        m.addSectionHeader("Instruments in this layer (changes the idea)");
        addInstrumentItems(m, 1, nullptr, [&] (int p) { return std::find(parts.begin(), parts.end(), p) != parts.end(); });
        {   // 1.4.7: the percussion beyond the orchestra's own, and the bass winds, play this layer's figure too
            const auto pk = id.layers[(size_t) li].perc;
            juce::PopupMenu more;   // 1.69.4: the bass winds are in the instruments above (the orchestra's own now)
            std::vector<int> ks; for (size_t k = 0; k < percCatalog().size(); ++k) if (!percIsWind((int) k)) ks.push_back((int) k);
            std::sort(ks.begin(), ks.end(), [] (int a, int b) { return juce::String(percCatalog()[(size_t) a].name).compareIgnoreCase(percCatalog()[(size_t) b].name) < 0; });
            for (int k : ks) more.addItem(2000 + k, percCatalog()[(size_t) k].name, true, std::find(pk.begin(), pk.end(), k) != pk.end());
            m.addSubMenu("Percussion (more)", more);
        }
        menu(m, where, [this, idea, li, parts, vsec] (int r) {
            if (r <= 0) return;
            if (r >= 499 && r < 500 + kParts && vsec >= 0) {   // 1.9: only the "rests here" items (the percussion ones are 2000 and up)
                std::vector<int> which; if (r == 499) which = parts; else which = {r - 500};
                const auto& sec0 = proc.doc().plan.sections[(size_t) vsec];
                bool allRest = true; for (int p : which) allRest &= sec0.cells[(size_t) p].role == Role::Rest;
                proc.edit(allRest ? "Play again" : "Rest here", [vsec, which, allRest] (Doc& d) {
                    if (vsec >= (int) d.plan.sections.size()) return;
                    for (int p : which) d.plan.sections[(size_t) vsec].cells[(size_t) p].role = allRest ? Role::Auto : Role::Rest;
                });
                ed.toast(allRest ? U8("Playing again in this section.") : U8("Resting in this section only. Cmd+Z to undo; Sections shows it as REST."));
                return;
            }
            if (r >= 2000) {   // 1.4.7
                const int k = r - 2000;
                changeLayer(idea, li, [k] (Layer& l) { auto it = std::find(l.perc.begin(), l.perc.end(), k); if (it != l.perc.end()) l.perc.erase(it); else l.perc.push_back(k); });
                return;
            }
            const int p = r - 1;
            const bool adding = std::find(parts.begin(), parts.end(), p) == parts.end();
            changeLayer(idea, li, [p] (Layer& l) {
                auto it = std::find(l.parts.begin(), l.parts.end(), p);
                if (it != l.parts.end()) l.parts.erase(it); else l.parts.push_back(p);
            });
            // 1.4.10: you added an instrument the ensemble had switched off (OFF): it's on again, it plays
            if (adding && p >= 0 && p < kParts && !proc.doc().plan.partOn[(size_t) p]) {
                proc.edit("Part on", [p] (Doc& d) { d.plan.partOn[(size_t) p] = true; bool all = true; for (bool b : d.plan.partOn) all &= b; d.plan.ensemble = all ? 0 : -1; }, false);
                ed.toast(juce::String(part(p).name) + U8(" was switched off by the ensemble you picked (Orchestra). It's on again and plays this layer. Cmd+Z to undo."), 8);
            }
        });
    }
    void paintPattern(juce::Graphics& g, const Layer& l, juce::Rectangle<float> r) {
        const auto c = l.parts.empty() ? audio : partColour(l.parts[0]);
        const int steps = 16;
        const float w = r.getWidth() / steps;
        for (int s = 0; s < steps; ++s) {
            bool on = true; float h = 1.0f;
            switch (l.figure) {
                case Figure::Sustain: case Figure::Swell: case Figure::Tremolo: on = true; h = l.figure == Figure::Swell ? 0.3f + 0.7f * (s % 8) / 7.0f : 0.8f; break;
                case Figure::Line: on = s % 3 != 2; h = 0.4f + 0.5f * std::abs(std::sin(s * 0.9f)); break;
                case Figure::Hits: on = s % 8 == 0; break;
                case Figure::Waltz: on = s % 4 != 0; h = 0.6f; break;
                case Figure::March: on = s % 4 == 0; h = s % 8 == 0 ? 1.0f : 0.7f; break;
                case Figure::Runs: on = s >= 12 || s == 0; h = s >= 12 ? 0.3f + (s - 12) * 0.2f : 0.8f; break;
                case Figure::ArpUp: h = 0.3f + 0.7f * (s % 4) / 3.0f; break;
                case Figure::ArpDown: h = 1.0f - 0.7f * (s % 4) / 3.0f; break;
                case Figure::ArpUpDown: { const int m = s % 6; h = 0.3f + 0.7f * (m < 4 ? m : 6 - m) / 3.0f; break; }
                case Figure::ArpDownUp: case Figure::ArpThirds: case Figure::ArpFourths: case Figure::ArpRandom: case Figure::ArpPedal: case Figure::ArpInOut: case Figure::ScaleWave: case Figure::Turns: case Figure::Cascade: case Figure::Sighs: 
                    h = 0.3f + 0.7f * (float) batuta::arpIndex(arpKindOf(l.figure), s, 5) / 4.0f; break;   // 1.4.3: the pattern itself
                default: h = s % 2 == 0 ? 1.0f : 0.6f; break;
            }
            const auto br = juce::Rectangle<float>(r.getX() + s * w + 1, r.getBottom() - r.getHeight() * h, w - 2, r.getHeight() * h);
            g.setColour(c.withAlpha(on ? 0.85f : 0.12f)); g.fillRoundedRectangle(br, 2);
        }
    }
};

std::unique_ptr<View> makeIdeas(BatutaEditor& e) { return std::make_unique<IdeasView>(e); }
