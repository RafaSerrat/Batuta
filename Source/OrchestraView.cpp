// 4 · Orchestra: the stage (each player lights up as it plays), the orchestra
// colour that rewrites the parts (Warm, Bright, Dark...), the score before and
// after, and the part you picked.
#include "Timeline.h"
#include "BinaryData.h"
#include "LogoStage.h"
#include "Icons.h"
#include "StageSkins.h"

using namespace look;
using namespace bt;

class OrchestraView : public View {
public:
    explicit OrchestraView(BatutaEditor& e) : View(e) {
        stage = juce::ImageCache::getFromMemory(BinaryData::stage_jpg, BinaryData::stage_jpgSize);
        level.fill(0);
        ed.familyGlide = [this] (int k) { if (k < 0) { familyView = -1; ed.showTab(3); } else glideTo(k); };
    }

    juce::Rectangle<float> well() const { return {34, 40, 688, 348}; }
    juce::Point<float> pin(int p) const {
        const auto w = well(); const float s = w.getWidth() / 1536.0f;
        const auto pp = ed.pinOf(p);
        return {w.getX() + pp.x * s, w.getY() + pp.y * s - 58.0f * (w.getWidth() / 748.0f)};
    }

    void tick() override {
        // lights: what each part is playing right now (score, preview or live)
        const auto& d = proc.doc();
        const double beat = proc.playheadBeat();
        const bool moving = proc.hostPlaying() || proc.previewing();
        std::array<float, kParts> now {}; now.fill(0);
        for (int o = 0; o < kParts; ++o) {
            const int p = outputAt(d, o).part;
            const uint32_t n = proc.outNotes[(size_t) o].load();
            if (n != seen[(size_t) o]) { seen[(size_t) o] = n; now[(size_t) p] = std::max(now[(size_t) p], 1.0f); }
            if (moving) for (auto& e : proc.score(o).events) {
                if (e.start > beat) break;
                if (e.kind == (uint8_t) EvKind::Note && e.start + e.len > beat) now[(size_t) p] = std::max(now[(size_t) p], 0.45f + 0.55f * e.data2 / 127.0f);
            }
        }
        for (int p = 0; p < kParts; ++p) level[(size_t) p] = std::max(now[(size_t) p], level[(size_t) p] * 0.86f);
        if (lastColour != d.plan.colour || lastDocStamp != stamp()) { before = proc.arrangementFull(); lastColour = d.plan.colour; lastDocStamp = stamp(); }
        repaint();
    }

    // 1.70: the Stage's pills over the hall (Hall, Orchestration): dark, rounded, as the mockup
    void stagePill(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool on) {
        const bool hv = isHover(r);
        g.setColour(on ? juce::Colour(0xffE9DFD2) : juce::Colour(0xff0E0906).withAlpha(hv ? 0.85f : 0.7f)); g.fillRoundedRectangle(r, 13);
        if (!on) { g.setColour(juce::Colour(0xffFAD9BB).withAlpha(hv ? 0.35f : 0.2f)); g.drawRoundedRectangle(r.reduced(0.5f), 13, 1.0f); }
        g.setColour(on ? juce::Colour(0xff1A0F0A) : juce::Colour(0xffE6DCD0)); g.setFont(ui(12.0f, on ? Weight::Semibold : Weight::Regular));
        tDrawText(g, t, r, juce::Justification::centred);
    }
    void paint(juce::Graphics& g) override {
        beginHits();
        const auto& d = proc.doc();
        const int sel = ed.selectedPart;
        const auto& A = proc.arrangement();
        if (before.cells.size() != A.cells.size()) before = proc.arrangementFull();
        // ---------------------------------------------------------------- the stage: the hall itself (drawn behind every place)
        const float k = (float) BatutaEditor::W / 1536.0f * ed.cam.z;
        auto pinV = [&] (int p) { const auto pp = ed.pinOf(p); return ed.hallPoint(pp.x, pp.y).translated(0, -(float) BatutaEditor::Top); };
        int playingNow = 0;
        const int si = std::max(0, sectionAt(d.plan, d.song.barAt(std::max(0.0, proc.playheadBeat()))));
        {
            // 1.14: click anywhere near a player (its chairs, its instrument), not only on its spot: the nearest one's card opens
            hits.push_back({getLocalBounds().toFloat(), [this, k, pinV] (const juce::MouseEvent& e) {
                int best = -1; float bd = 1e9f;
                if (ed.stageSkin != 1) {   // 1.34: the photo skins: each part answers in a box around its instruments, wider than them
                    const auto t0 = ed.hallPoint(0, 0).translated(0, -(float) BatutaEditor::Top);
                    best = photostage::pick(ed.stageSkin, {(e.position.x - t0.x) / k, (e.position.y - t0.y) / k}, 90.0f); bd = 0;
                } else for (int q = 0; q < kParts; ++q) { const float dd = pinV(q).getDistanceFrom(e.position); if (dd < bd) { bd = dd; best = q; } }
                if (best >= 0 && bd < 120.0f * k) { ed.selectedPart = best; ed.openPlayerCard(best); }
            }, "Click a player for its card", true});
            {   // 1.15: the conductor's stand: the Podium (your song, your keys)
                const auto pr = ed.podiumPic();
                const auto a0 = ed.hallPoint(pr.getX(), pr.getY()).translated(0, -(float) BatutaEditor::Top), a1 = ed.hallPoint(pr.getRight(), pr.getBottom()).translated(0, -(float) BatutaEditor::Top);
                hit(juce::Rectangle<float>(a0, a1), [this] { ed.closePlayerCard(); ed.showTab(0); }, "The conductor's stand: the Podium");
            }
#if BATUTA_SHOTBUILD
            static const bool shotNoLights = std::getenv("BATUTA_NOLIGHTS") != nullptr;   // screenshots only: the hall without any player lights
#else
            constexpr bool shotNoLights = false;
#endif
            if (ed.stageSkin == 1 && !shotNoLights) paintLogoLights(g, si, k);   // 1.30: the logo stage: stage lights on the seats
            // each player who sounds glows in the colour of its job; silent ones stay dark
            for (int p = 0; p < kParts; ++p) {
                const Role r = (size_t) si < A.cells.size() ? A.cells[(size_t) si][(size_t) p].role : Role::Rest;
                const float lv = level[(size_t) p];
                if (lv > 0.1f) ++playingNow;
                const auto at = pinV(p);
                const bool plays = r != Role::Rest && d.plan.partOn[(size_t) p];
                if (!shotNoLights && ed.stageSkin != 1 && (plays || lv > 0.05f)) paintPhotoLight(g, p, plays ? r : Role::Harmony, lv, k);   // 1.34
                if (p == sel) {
                    if (ed.stageSkin != 1 && !shotNoLights) paintPickedPool(g, p, k);   // (the logo stage rings its seats in paintLogoLights)   // 1.35: the picked player stands in a warm gold light on the floor
                }
                if (ed.stageSkin == 1) hit(juce::Rectangle<float>(34, 34).withCentre(at), [this, p] { ed.selectedPart = p; ed.openPlayerCard(p); }, juce::String(part(p).name) + ": click for its card");
            }
            if (ed.liveFull) return;   // 1.9 · Live: only the light
            if (familyView >= 0 && ed.camTarget.z < 1.05f) familyView = -1;   // the camera went back to the whole hall
            {   // 1.9: the families. Click one and the camera glides in; each version of a player has its seat
                static const char* fn[5] = {"Strings", "Woodwinds", "Brass", "Percussion", "Keys & harp"};
                float x = 18; const float y = 13;   // 1.70: as the mockup
                if (familyView >= 0) {
                    auto r = juce::Rectangle<float>(x, y, 98, 26); x += 104;
                    chip(g, r, U8("\xe2\x97\x80 Whole hall"), ChipStyle::Off, isHover(r), 3, 8.0f);
                    hit(r, [this] { familyView = -1; ed.showTab(3); }, "Back to the whole hall (Esc)");
                }
                static const icons::Icon* fi[5] = {&icons::familyStrings, &icons::familyWoodwinds, &icons::familyBrass, &icons::familyPercussion, &icons::familyKeysHarp};
                for (int k = 0; k < 5; ++k) {   // 1.70: round icons; the family you are in shows its name
                    const bool on = familyView == k;
                    auto r = juce::Rectangle<float>(x, y - 2, on ? 9 + 16 + 7 + textWidth(ui(12.0f, Weight::Semibold), fn[k]) + 12 : 30.0f, 30); x += r.getWidth() + 6;
                    const juce::Colour ic = on ? juce::Colour(0xff1A0F0A) : isHover(r) ? juce::Colour(0xffF3EADF) : juce::Colour(0xffD9CDBF);
                    if (on) { g.setColour(juce::Colour(0xffEADBC8)); g.fillRoundedRectangle(r, 15); }
                    else { g.setColour(juce::Colour(0xff140C08).withAlpha(isHover(r) ? 0.6f : 0.4f)); g.fillRoundedRectangle(r, 15); g.setColour(isHover(r) ? juce::Colour(0xff6A5038) : juce::Colour(0xff4A3828)); g.drawRoundedRectangle(r.reduced(0.5f), 15, 1.0f); }
                    const auto ir = on ? juce::Rectangle<float>(r.getX() + 9, r.getCentreY() - 8, 16, 16) : r.withSizeKeepingCentre(16, 16);
                    strokeIcon(g, fi[k]->line, ir, ic, 1.6f);
                    if (*fi[k]->fill) { g.setColour(ic); g.fillPath(svgPath(fi[k]->fill, ir)); }
                    if (on) { g.setColour(ic); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, fn[k], r.withTrimmedLeft(32), juce::Justification::centredLeft); }
                    hit(r, [this, k] { glideTo(k); }, juce::String(fn[k]) + ": go closer. Each version of each player (ensemble, small section, first chair, solo) has its seat");
                }
            }
            if (familyView >= 0) {   // the seats: each version with its output; click one and it plays this section
                const int sec = std::max(0, sectionAt(d.plan, d.song.barAt(std::max(0.0, proc.playheadBeat()))));
                const float ox[4] = {0, 80, 160, -50}, oy[4] = {0, -55, 10, 75};
                // 1.69.7: every tag is placed first, then pushed apart from the others, so no two ever overlap (in every look
                // and every family); a tag moved off its seat keeps a fine line to it
                struct Tag { juce::Rectangle<float> r; juce::Point<float> at; juce::String t; int p, v, now; bool on; };
                std::vector<Tag> tags;
                for (int p = 0; p < kParts; ++p) {
                    if (familyOf(p) != familyView) continue;
                    const int now = (size_t) sec < d.plan.sections.size() ? d.plan.sections[(size_t) sec].cells[(size_t) p].players : 0;
                    const int who = playersFor(d, sec, p);
                    for (int v = 0; v < (isDrum(p) || isPiano(p) ? 1 : kVersions); ++v) {
                        const int o = versionOutput(d, p, v);
                        if (v > 0 && o < 0) continue;
                        const auto at = ed.hallPoint(ed.pinOf(p).x + ox[v], ed.pinOf(p).y + oy[v]).translated(0, -(float) BatutaEditor::Top);
                        if (at.x < -200 || at.x > BatutaEditor::W + 200 || at.y < 40 || at.y > 580) continue;
                        const juce::String t = (o >= 0 ? s8(outputLabel(d, o)) + U8(" \xc2\xb7 ") : juce::String()) + part(p).name + (v > 0 || !(isDrum(p) || isPiano(p)) ? U8(" \xc2\xb7 ") + juce::String(versionName(v)).toLowerCase() : juce::String());
                        const float tw = textWidth(ui(11, Weight::Medium), t) + 28;
                        tags.push_back({juce::Rectangle<float>(juce::jlimit(8.0f, BatutaEditor::W - 8 - tw, at.x - tw / 2), at.y - 11, tw, 22), at, t, p, v, now, who == v});   // a seat just out of view: its tag at the edge
                    }
                }
                {   // push apart: each overlapping pair moves away from each other, up and down first (the smaller move), kept on the stage
                    const float gap = 4, top = 46, bottom = 578;
                    auto keepIn = [&] (juce::Rectangle<float>& r) { r.setX(juce::jlimit(8.0f, BatutaEditor::W - 8 - r.getWidth(), r.getX())); r.setY(juce::jlimit(top, bottom - r.getHeight(), r.getY())); };
                    for (int it = 0; it < 80; ++it) {
                        bool moved = false;
                        for (size_t i = 0; i < tags.size(); ++i)
                            for (size_t j = i + 1; j < tags.size(); ++j) {
                                auto& A2 = tags[i].r; auto& B2 = tags[j].r;
                                const auto ai = A2.expanded(gap / 2), bj = B2.expanded(gap / 2);
                                if (!ai.intersects(bj)) continue;
                                const float oyv = std::min(ai.getBottom(), bj.getBottom()) - std::max(ai.getY(), bj.getY());
                                const float oxv = std::min(ai.getRight(), bj.getRight()) - std::max(ai.getX(), bj.getX());
                                const bool aUpper = A2.getCentreY() < B2.getCentreY() || (A2.getCentreY() == B2.getCentreY() && i < j);
                                const bool aLeft = A2.getCentreX() < B2.getCentreX() || (A2.getCentreX() == B2.getCentreX() && i < j);
                                if (oyv <= oxv * 0.6f + 6) {   // apart up and down
                                    const float m = oyv / 2 + 0.5f;
                                    A2.translate(0, aUpper ? -m : m); B2.translate(0, aUpper ? m : -m);
                                    // at the top or the bottom of the stage: the other one takes the whole move
                                    keepIn(A2); keepIn(B2);
                                    if (A2.expanded(gap / 2).intersects(B2.expanded(gap / 2))) { if (aUpper) B2.setY(A2.getBottom() + gap); else A2.setY(B2.getBottom() + gap); keepIn(A2); keepIn(B2); }
                                } else {                       // apart side to side
                                    const float m = oxv / 2 + 0.5f;
                                    A2.translate(aLeft ? -m : m, 0); B2.translate(aLeft ? m : -m, 0);
                                    keepIn(A2); keepIn(B2);
                                }
                                moved = true;
                            }
                        if (!moved) break;
                    }
                    // the last pass (very crowded families): a tag still touching another goes to the nearest free place
                    std::vector<juce::Rectangle<float>> placed;
                    auto touches = [&] (const juce::Rectangle<float>& r) { for (const auto& q : placed) if (r.expanded(gap / 2).intersects(q.expanded(gap / 2))) return true; return false; };
                    for (auto& tg : tags) {
                        if (touches(tg.r)) {
                            bool done = false;
                            for (int step = 1; step < 60 && !done; ++step)
                                for (float dy : {step * 26.0f, -step * 26.0f, 0.0f}) {
                                    for (float dx : {0.0f, step * 40.0f, -step * 40.0f}) { auto c = tg.r.translated(dx, dy); keepIn(c); if (!touches(c)) { tg.r = c; done = true; break; } }
                                    if (done) break;
                                }
                        }
                        placed.push_back(tg.r);
                    }
                }
                for (const auto& tg : tags) {   // a tag off its seat: a fine line and a small dot on the seat
                    const auto c = juce::Point<float>(juce::jlimit(tg.r.getX(), tg.r.getRight(), tg.at.x), juce::jlimit(tg.r.getY(), tg.r.getBottom(), tg.at.y));
                    if (c.getDistanceFrom(tg.at) < 6) continue;
                    g.setColour(juce::Colours::white.withAlpha(0.32f)); g.drawLine(juce::Line<float>(tg.at, c), 1.0f);
                    g.setColour(juce::Colours::white.withAlpha(0.55f)); g.fillEllipse(juce::Rectangle<float>(5, 5).withCentre(tg.at));
                }
                for (const auto& tg : tags) {
                    const auto lr = tg.r; const int p = tg.p, v = tg.v, now = tg.now; const bool on = tg.on;
                    g.setColour(juce::Colour(0xff1D140C).withAlpha(0.8f)); g.fillRoundedRectangle(lr, 3);
                    g.setColour(on ? juce::Colour(0xff7FE6C8).withAlpha(0.9f) : juce::Colours::white.withAlpha(0.2f)); g.drawRoundedRectangle(lr.reduced(0.5f), 3, on ? 1.3f : 1.0f);
                    dot(g, {lr.getX() + 10, lr.getCentreY()}, 3, on ? juce::Colour(0xff7FE6C8) : faint, 0.3f);
                    label(g, tg.t, lr.withTrimmedLeft(12), 11, text, juce::Justification::centred, Weight::Medium);
                    // 1.70.4: a click on a player (its tag sits on its seat) opens its card, as in the whole hall. Before, it chose
                    // which version plays, so clicking a player zoomed in never opened its card; that choice is on the card
                    // (Who plays it)
                    juce::ignoreUnused(v, sec, now);
                    hit(lr, [this, p] { ed.selectedPart = p; ed.openPlayerCard(p); }, juce::String(part(p).name) + ": click for its card (Who plays it: on the card)");
                }
                return;
            }
            // 1.31: who's playing: a list at the top left, like the concept (no tags on the stage itself)
            {
                std::vector<int> who;
                // 1.84.4: everyone who sounds here, also an instrument playing notes sent to it, a double, your bars (your report of
                // 20 Dec 12:29: the trombones played and weren't listed); in Backstage's order, the tune first
                auto soundsHere = [&] (int p) {
                    if ((size_t) si >= d.plan.sections.size()) return false;
                    const auto& sc = d.plan.sections[(size_t) si];
                    const double a0 = d.song.barStart(sc.startBar), a1 = d.song.barStart(sc.endBar);
                    for (auto& n : A.parts[(size_t) p]) if (n.start < a1 - 1e-6 && n.start + n.len > a0 + 1e-6) return true;
                    return false;
                };
                for (int pass = 0; pass < 2; ++pass)
                    for (int p : backstageParts()) {
                        const Role r = (size_t) si < A.cells.size() ? A.cells[(size_t) si][(size_t) p].role : Role::Rest;
                        const bool plays = (r != Role::Rest && d.plan.partOn[(size_t) p]) || soundsHere(p);
                        if (!plays) continue;
                        const bool tune = r == Role::Melody || ((size_t) si < d.plan.sections.size() && d.plan.sections[(size_t) si].cells[(size_t) p].group == 1);
                        if (tune == (pass == 0)) who.push_back(p);
                    }
                const int maxRows = 11;
                float yy = 51;   // 1.70: as the mockup: rows 28 high, 5 apart
                for (size_t i = 0; i < who.size() && (int) i < maxRows; ++i) {
                    const int p = who[i];
                    const Role r = A.cells[(size_t) si][(size_t) p].role;
                    const int grp = (size_t) si < d.plan.sections.size() ? d.plan.sections[(size_t) si].cells[(size_t) p].group : -1;
                    static const char* gn[4] = {"rhythm", "melody", "flourish", "percussion"};
                    const juce::String nm = part(p).name, job = r == Role::Rest ? juce::String(grp >= 0 && grp <= 3 ? gn[grp] : "plays") : grp == 1 && r != Role::Melody ? juce::String("melody") : juce::String(roleName(r)).toLowerCase();   // 1.84.4: your group says what it is
                    const auto fb = ui(12.0f, Weight::Semibold), fr = ui(12.0f);
                    const float w = 23 + textWidth(fb, nm) + 7 + textWidth(fr, job) + 9;
                    auto lr = juce::Rectangle<float>(18, yy, w, 28); yy += 33;
                    const bool on = p == sel, hv = isHover(lr);
                    g.setColour(juce::Colour(0xff0E0906).withAlpha(0.78f)); g.fillRoundedRectangle(lr, 6);
                    g.setColour(on ? juce::Colour(0xffF3EADF).withAlpha(0.55f) : juce::Colour(0xffFAD9BB).withAlpha(hv ? 0.3f : 0.10f)); g.drawRoundedRectangle(lr.reduced(0.5f), 6, 1.0f);
                    g.setColour(partColour(p)); g.fillEllipse(lr.getX() + 9, lr.getCentreY() - 3.5f, 7, 7);
                    g.setColour(juce::Colour(0xffF3EADF)); g.setFont(fb); tDrawText(g, nm, juce::Rectangle<float>(lr.getX() + 23, lr.getY(), w, 28), juce::Justification::centredLeft);
                    g.setColour(juce::Colour(0xffB5A79A)); g.setFont(fr); tDrawText(g, job, juce::Rectangle<float>(lr.getX() + 23 + textWidth(fb, nm) + 7, lr.getY(), w, 28), juce::Justification::centredLeft);
                    hit(lr, [this, p] { ed.selectedPart = p; ed.openPlayerCard(p); }, nm + ": click for its card");
                }
                if ((int) who.size() > maxRows) {
                    g.setColour(muted); g.setFont(ui(11.5f));
                    tDrawText(g, "+ " + juce::String((int) who.size() - maxRows) + " more playing", juce::Rectangle<float>(22, yy, 200, 20), juce::Justification::centredLeft);
                }
                // what's going on, as one quiet line at the right of the family buttons
                const bool moving = proc.hostPlaying() || proc.previewing();
                int inHere = 0; for (int p = 0; p < kParts; ++p) inHere += (size_t) si < A.cells.size() && A.cells[(size_t) si][(size_t) p].role != Role::Rest;
                const juce::String st = ((size_t) si < d.plan.sections.size() ? s8(d.plan.sections[(size_t) si].name) + U8(" \xc2\xb7 ") : juce::String())
                                      + (moving ? juce::String(playingNow) : juce::String(inHere)) + " of " + juce::String(kParts) + " playing" + U8(" \xc2\xb7 click any player");
                juce::ignoreUnused(st);   // 1.70: no 'x of 27 playing' line (the list on the left says who plays)
            }
            {   // 1.30 / 1.31: the Stage's look, in a small menu
                const juce::String lt = ed.stageSkin == 1 ? U8("Logo \xe2\x96\xbe") : ed.stageSkin == 2 ? U8("Showroom \xe2\x96\xbe") : U8("Hall \xe2\x96\xbe");
                const float lw = textWidth(ui(12.0f), lt) + 28;
                auto lk = juce::Rectangle<float>(1264 - 115.1f - 6 - lw, 13, lw, 28);
                stagePill(g, lk, lt, false);
                hit(lk, [this, lk] {   // 1.34: three looks, your choice
                    juce::PopupMenu m;
                    m.addItem(3, "Showroom", true, ed.stageSkin == 2);
                    m.addItem(1, "Hall", true, ed.stageSkin == 0);
                    m.addItem(2, "Logo stage", true, ed.stageSkin == 1);
                    ed.showMenu(m, lk.translated(0, (float) BatutaEditor::Top), [this] (int r) { if (r > 0) ed.setStageSkin(r == 3 ? 2 : r - 1); });
                }, "The stage's look: the Showroom (one of each instrument), the Hall (the whole orchestra), or Batuta's logo with seats that light up as each part plays");
            }
            auto ob = juce::Rectangle<float>(1148.9f, 13, 115.1f, 28);
            stagePill(g, ob, panelOpen ? U8("Orchestration \xe2\x80\xb9") : U8("\xe2\x80\xba Orchestration"), panelOpen);
            hit(ob, [this] { panelOpen = !panelOpen; }, "The ensemble, the orchestra colour, what changed, the part you picked");
        }
        if (!scoreOpen) { if (panelOpen) paintOrchestration(g); return; }
        // ---------------------------------------------------------------- the score
        auto S = panelBox(g, {16, 292, 724, 292}, "Full score");
        {
            auto vs = juce::Rectangle<float>(S.getX() + 70, 422, 190, 30);
            track(g, vs, 10);
            const char* vm[2] = {"Piano roll", "Score"};
            for (int i = 0; i < 2; ++i) {
                auto r = juce::Rectangle<float>(vs.getX() + 3 + i * 92.0f, vs.getY() + 3, 92, 24);
                chip(g, r, vm[i], (i == 1) == scoreMode ? ChipStyle::On : ChipStyle::Ghost, isHover(r), 8, 7.5f);
                hit(r, [this, i] { scoreMode = i == 1; }, i == 0 ? "Every part as a piano roll, the whole song" : "Real notation, four bars at a time, by family (concert pitch)");
            }
            if (!scoreMode) {
                auto seg = juce::Rectangle<float>(S.getRight() - 240, 422, 240, 30);
                track(g, seg, 10);
                const char* m[3] = {"Before", "After", "Both"};
                for (int i = 0; i < 3; ++i) {
                    auto r = juce::Rectangle<float>(seg.getX() + 3 + i * 78.0f, seg.getY() + 3, 78, 24);
                    chip(g, r, m[i], compare == i ? ChipStyle::Cyan : ChipStyle::Ghost, isHover(r), 8, 7.5f);
                    hit(r, [this, i] { compare = i; }, i == 0 ? "The idea before the orchestra colour" : i == 1 ? "With the orchestra colour" : "Both: notes that went away are dashed");
                }
            } else {
                auto ex = juce::Rectangle<float>(S.getRight() - 170, 422, 170, 30);
                chip(g, ex, U8("Export MusicXML\xe2\x80\xa6"), ChipStyle::On, isHover(ex), 9, 8);
                hit(ex, [this] { exportXml(); }, "A MusicXML file of the whole score for notation software: every part, dynamics, articulations, transposing instruments");
                auto pv = juce::Rectangle<float>(ex.getX() - 64, 424, 28, 26), nx = juce::Rectangle<float>(ex.getX() - 32, 424, 28, 26);
                chip(g, pv, "<", ChipStyle::Off, isHover(pv), 6, 8); chip(g, nx, ">", ChipStyle::Off, isHover(nx), 6, 8);
                hit(pv, [this] { scoreBar = std::max(0, scoreBar - 4); followCursor = false; }, "Four bars back"); hit(nx, [this] { scoreBar += 4; followCursor = false; }, "Four bars on");
            }
        }
        if (scoreMode) { paintScore(g, S); if (panelOpen) paintOrchestration(g); return; }
        const auto& s = d.song;
        TimeMap t; t.x = S.getX() + 86; t.w = S.getWidth() - 86; t.start = 0; t.len = std::max(4.0, s.length());
        const float top = S.getY() + 6, h = S.getBottom() - top, rowH = h / kParts;
        track(g, {t.x - 4, top - 4, t.w + 8, h + 8}, 8);
        for (int b = 0; b <= s.bars; ++b) { g.setColour(line2.withAlpha(b % 4 == 0 ? 0.8f : 0.3f)); g.drawVerticalLine((int) t.xOf(s.barStart(b)), top, top + h); }
        auto lanes = [&] (const Arrangement& arr, bool dashed) {
            for (int p = 0; p < kParts; ++p) {
                const float y = top + p * rowH;
                const auto c = partColour(p);
                for (auto& n : arr.parts[(size_t) p]) {
                    const float x0 = t.xOf(n.start), wN = std::max(1.5f, (float) (n.len / t.len) * t.w - 0.5f);
                    auto r = juce::Rectangle<float>(x0, y + rowH * 0.22f, wN, rowH * 0.56f);
                    if (dashed) { g.setColour(c.withAlpha(0.5f)); g.drawRect(r, 0.8f); }
                    else { g.setColour(c.withAlpha(0.88f)); g.fillRect(r); }
                }
            }
        };
        if (compare == 0) lanes(before, false);
        else if (compare == 1) lanes(A, false);
        else { lanes(before, true); lanes(A, false); }
        for (int p = 0; p < kParts; ++p) label(g, part(p).name, {S.getX(), top + p * rowH, 84, rowH}, 7.5f, muted);
        tl::playhead(g, t, proc.playheadBeat(), top - 4, top + h + 4, proc.hostPlaying() || proc.previewing());
        for (auto& be : d.plan.edits) {   // bars you edited by hand: a small cyan pin
            if (be.part < 0 || be.part >= kParts || be.bar >= s.bars) continue;
            const float x = t.xOf(s.barStart(be.bar)), yy = top + be.part * rowH;
            g.setColour(juce::Colour(0xff7FE6FF)); g.fillRect(x, yy, std::max(2.0f, t.xOf(s.barStart(be.bar + 1)) - x), 1.5f);
            g.fillEllipse(x - 2, yy + rowH / 2 - 2, 4, 4);
        }
        hitE({t.x, top, t.w, h}, [this, t, top, rowH] (const juce::MouseEvent& e) {
            const double b = std::max(0.0, t.beatAt(e.position.x));
            if (e.getNumberOfClicks() > 1) { ed.showCloseUp(juce::jlimit(0, kParts - 1, (int) ((e.position.y - top) / rowH)), proc.doc().song.barAt(b)); return; }
            if (proc.previewing()) ed.playFrom(b); else proc.cursorBeat = b;
        }, "Click to move the cursor (Space plays from there). Double-click a bar of an instrument to open it close up");

        if (panelOpen) paintOrchestration(g);
    }
    void paintOrchestration(juce::Graphics& g) {
        const auto& d = proc.doc();
        const int sel = ed.selectedPart;
        const auto& A = proc.arrangement();
        // ---------------------------------------------------------------- orchestration
        auto P = panelBox(g, {752, 48, 512, 540}, "Orchestration");   // 1.41: below the buttons at the top (they show, not through the glass)
        {   // 1.41: a close button on the panel itself (and Esc); before, only the button hidden behind it closed it
            auto xr = juce::Rectangle<float>(752 + 512 - 42, 54, 28, 28);
            chip(g, xr, U8("\xe2\x9c\x95"), ChipStyle::Off, isHover(xr), 6, 7);   // 1.70: as every card
            hit(xr, [this] { panelOpen = false; }, "Close Orchestration (Esc)");
        }
        float y = P.getY();
        // 1.19: the whole song, or one section (the knobs share this choice)
        const int hs = ed.scopeSection();
        {
            const int nSec = (int) d.plan.sections.size();
            const int ss = nSec > 0 ? juce::jlimit(0, nSec - 1, ed.selectedSection) : -1;
            track(g, {P.getX(), y, ss >= 0 ? 206.0f : 104.0f, 30}, 8);   // 1.70: a switch, as the mockups
            auto a = juce::Rectangle<float>(P.getX() + 3, y + 3, 98, 24);
            chip(g, a, "Whole song", hs < 0 ? ChipStyle::On : ChipStyle::Ghost, isHover(a), 6, 7.5f);
            hit(a, [this] { ed.hereOnly = false; }, "Ensemble and colour for the whole song");
            if (ss >= 0) {
                auto b = juce::Rectangle<float>(a.getRight() + 4, y + 3, 98, 24);
                chip(g, b, U8("Only \xe2\x96\xbe"), hs >= 0 ? ChipStyle::On : ChipStyle::Ghost, isHover(b), 6, 7.5f);
                hit(b, [this, b] { sectionScopeMenu(b); }, "Ensemble and colour for one section only: pick which");
                if (hs >= 0) {
                    const auto& sc = d.plan.sections[(size_t) hs];
                    label(g, s8(sc.name) + U8(" \xc2\xb7 bars ") + juce::String(sc.startBar + 1) + U8("\xe2\x80\x93") + juce::String(sc.endBar), {b.getRight() + 14, y + 3, 150, 24}, 12, text, juce::Justification::centredLeft, Weight::Semibold);
                    if (sc.colourSec >= 0 || sc.ensembleSec != -2) {
                        auto rs = juce::Rectangle<float>(P.getRight() - 112, y + 3, 112, 24);
                        chip(g, rs, U8("\xe2\x86\xba Like the song"), ChipStyle::Off, isHover(rs), 6, 7.5f);
                        hit(rs, [this, hs] { proc.edit("Section: like the song", [hs] (Doc& dd) { if (hs < (int) dd.plan.sections.size()) { dd.plan.sections[(size_t) hs].colourSec = -1; dd.plan.sections[(size_t) hs].ensembleSec = -2; } }); compare = 1; },
                            "This section follows the song's ensemble and colour again");
                    }
                }
            }
            y += 38;
        }
        const Section* hsec = hs >= 0 ? &d.plan.sections[(size_t) hs] : nullptr;
        const bool secEns = hsec != nullptr && hsec->ensembleSec != -2;
        const Colour shownColour = hsec != nullptr ? colourAt(d.plan, hs, d.plan.colour) : d.plan.colour;
        {   // the ensemble: the whole orchestra, a string quartet, winds...
            auto er = juce::Rectangle<float>(P.getX(), y, P.getWidth(), 34);
            g.setColour(juce::Colours::black.withAlpha(isHover(er) ? 0.3f : 0.25f)); g.fillRoundedRectangle(er, 7);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(isHover(er) ? 0.28f : 0.14f)); g.drawRoundedRectangle(er.reduced(0.5f), 7, 1);
            int playingParts = 0; for (int p = 0; p < kParts; ++p) { const int oo = hsec != nullptr ? orchPartPlays(d.plan, *hsec, p) : -1; playingParts += (oo >= 0 ? oo == 1 : secEns ? hsec->partOnSec[(size_t) p] : d.plan.partOn[(size_t) p]) ? 1 : 0; }
            const int ens = secEns ? hsec->ensembleSec : d.plan.ensemble;
            juce::String en = ens >= 0 && ens < (int) ensembles().size() ? juce::String(ensembles()[(size_t) ens].name) : juce::String("Your choice of players");
            if (hsec != nullptr && !secEns) en = "As the song: " + en;
            label(g, en + U8(" \xc2\xb7 ") + juce::String(playingParts) + " of " + juce::String(kParts) + U8(" parts on  \xe2\x96\xbe"), {P.getX() + 14, y, P.getWidth() - 28, 34}, 12.0f, secEns ? juce::Colour(0xffE8B66B) : text, juce::Justification::centredLeft, Weight::Medium);
            hit(er, [this, er] { ensembleMenu(er); }, hsec != nullptr ? juce::String("The ensemble in this section only: Batuta re-orchestrates it for these players") : juce::String("The ensemble: the whole orchestra, a string quartet, a woodwind quintet, brass... Batuta re-orchestrates for the players you have"));
        }
        y += 44;
        sectionTitle(g, hsec != nullptr ? U8("Orchestra colour \xc2\xb7 ") + s8(hsec->name) + " only" : juce::String(U8("Orchestra colour \xc2\xb7 whole song")), {P.getX(), y, 400, 16}); y += 22;
        const float cw = (P.getWidth() - 3 * 6) / 4;
        for (int i = 0; i < (int) Colour::Count; ++i) {
            auto r = juce::Rectangle<float>(P.getX() + (i % 4) * (cw + 6), y + (i / 4) * 34, cw, 28);
            const bool onC = shownColour == (Colour) i;
            chip(g, r, juce::String(colourName((Colour) i)), onC ? ChipStyle::On : ChipStyle::Off, isHover(r), 6, 8);
            if (hsec != nullptr)
                hit(r, [this, i, hs] { proc.edit(U8("Section colour ") + colourName((Colour) i), [i, hs] (Doc& dd) { if (hs < (int) dd.plan.sections.size()) dd.plan.sections[(size_t) hs].colourSec = i; }); compare = 1; }, colourSays((Colour) i) + U8(" (this section only)"));
            else
                hit(r, [this, i] { proc.edit(U8("Orchestra colour ") + colourName((Colour) i), [i] (Doc& dd) { dd.plan.colour = (Colour) i; }); compare = 1; }, colourSays((Colour) i));
        }
        if (hsec != nullptr && (int) Colour::Count < 8) {   // the free slot: back to the song's colour
            const int i = (int) Colour::Count;
            auto r = juce::Rectangle<float>(P.getX() + (i % 4) * (cw + 6), y + (i / 4) * 34, cw, 28);
            chip(g, r, "As the song", hsec->colourSec < 0 ? ChipStyle::On : ChipStyle::Ghost, isHover(r), 6, 8);
            hit(r, [this, hs] { proc.edit("Section colour: as the song", [hs] (Doc& dd) { if (hs < (int) dd.plan.sections.size()) dd.plan.sections[(size_t) hs].colourSec = -1; }); compare = 1; }, juce::String("This section takes the song's colour (") + colourName(d.plan.colour) + ")");
        }
        y += 74;   // 1.70.2: closer, so the list of what changed has room (it showed one line)
        auto box = juce::Rectangle<float>(P.getX(), y, P.getWidth(), 84);
        g.setColour(juce::Colours::black.withAlpha(0.2f)); g.fillRoundedRectangle(box, 8); g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.12f)); g.drawRoundedRectangle(box.reduced(0.5f), 8, 1);
        label(g, colourName(shownColour), box.reduced(16, 10).withHeight(18), 13, text, juce::Justification::centredLeft, Weight::Semibold);
        bodyText(g, colourSays(shownColour), box.reduced(16, 10).withTrimmedTop(22).withTrimmedBottom(16), 12.0f);
        int changedParts = 0, changedNotes = 0;
        std::vector<std::pair<int, juce::String>> diffs;
        for (int p = 0; p < kParts; ++p) {
            const auto& a = before.parts[(size_t) p]; const auto& b = A.parts[(size_t) p];
            int same = 0;
            for (size_t i = 0, j = 0; i < a.size() && j < b.size();) {
                if (std::abs(a[i].start - b[j].start) < 1e-6 && a[i].pitch == b[j].pitch) { ++same; ++i; ++j; }
                else if (a[i].start < b[j].start) ++i; else ++j;
            }
            const int diff = (int) a.size() + (int) b.size() - 2 * same;
            if (diff > 0) {
                ++changedParts; changedNotes += diff;
                // its job where the playhead is (or the first section where it changed)
                size_t at = (size_t) std::max(0, sectionAt(d.plan, d.song.barAt(std::max(0.0, proc.playheadBeat()))));
                for (size_t k = 0; k < A.cells.size() && k < before.cells.size(); ++k) if (before.cells[k][(size_t) p].role != A.cells[k][(size_t) p].role) { if (at >= A.cells.size() || before.cells[at][(size_t) p].role == A.cells[at][(size_t) p].role) at = k; break; }
                const Role ra = at < before.cells.size() ? before.cells[at][(size_t) p].role : Role::Rest, rb = at < A.cells.size() ? A.cells[at][(size_t) p].role : Role::Rest;
                juce::String t = juce::String(roleName(ra)).toLowerCase() + U8(" \xe2\x86\x92 ") + (rb == Role::Rest ? juce::String("rests") : juce::String(roleName(rb)).toLowerCase());
                if (ra == rb) t = juce::String(roleName(rb)).toLowerCase() + ", moved";
                if (!d.plan.partOn[(size_t) p]) t = "not in this ensemble";
                else if (at < A.cells.size() && A.cells[at][(size_t) p].layer.rfind("takes the", 0) == 0) t = s8(A.cells[at][(size_t) p].layer);
                if (at < d.plan.sections.size()) t << U8("  \xc2\xb7  ") << s8(d.plan.sections[at].name);
                diffs.push_back({p, t});
            }
        }
        g.setColour(juce::Colour(0xffE8B66B)); g.setFont(ui(10.5f, Weight::Medium));
        const bool asIs = shownColour == Colour::Balanced && changedParts == 0;
        tDrawText(g, asIs ? juce::String("The ideas as they are") : juce::String(changedParts) + U8(" parts changed \xc2\xb7 ") + juce::String(changedNotes) + " notes rewritten", box.reduced(16, 8), juce::Justification::bottomLeft);
        y += 94;
        sectionTitle(g, "What changed (from the full orchestra, balanced)", {P.getX(), y, P.getWidth(), 16}); y += 20;
        // the list scrolls (mouse wheel or a swipe over it, or the arrows); empty, it's one line and the part moves up
        const float listBottom = diffs.empty() ? y + 40 : P.getBottom() - 120;
        listArea = {P.getX(), y, P.getWidth(), std::max(22.0f, listBottom - y)};
        const int rows = std::max(1, (int) (listArea.getHeight() / 22));
        diffScroll = juce::jlimit(0, std::max(0, (int) diffs.size() - rows), diffScroll);
        if (diffs.empty()) { auto m = juce::Rectangle<float>(P.getX(), y, P.getWidth(), 38); dashedRect(g, m, 9, line2, 1, 5); bodyText(g, "Nothing yet: pick a colour or an ensemble and Batuta shows here who plays what instead.", m.reduced(12, 4), 11.5f, muted); }
        for (int i = diffScroll; i < (int) diffs.size() && i < diffScroll + rows; ++i) {
            dot(g, {P.getX() + 5, y + 10}, 4, partColour(diffs[(size_t) i].first), 0.5f);
            label(g, part(diffs[(size_t) i].first).name, {P.getX() + 16, y, 110, 20}, 12, text);
            label(g, diffs[(size_t) i].second, {P.getX() + 126, y, P.getWidth() - 160, 20}, 12, muted);
            y += 22;
        }
        if ((int) diffs.size() > rows) {   // a scrollbar and arrows
            const float bx = listArea.getRight() - 6, total = (float) diffs.size();
            g.setColour(juce::Colours::black.withAlpha(0.3f)); g.fillRoundedRectangle(bx, listArea.getY(), 4, listArea.getHeight(), 2);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.3f)); g.fillRoundedRectangle(bx, listArea.getY() + listArea.getHeight() * diffScroll / total, 4, listArea.getHeight() * rows / total, 2);
            auto up = juce::Rectangle<float>(listArea.getRight() - 34, listArea.getY() - 22, 24, 18), dn = juce::Rectangle<float>(listArea.getRight() - 34, listArea.getBottom() + 2, 24, 18);
            chip(g, up, U8("\xe2\x96\xb2"), ChipStyle::Ghost, isHover(up), 5, 7); chip(g, dn, U8("\xe2\x96\xbc"), ChipStyle::Ghost, isHover(dn), 5, 7);
            hit(up, [this] { diffScroll = std::max(0, diffScroll - 3); }); hit(dn, [this] { diffScroll += 3; });
            label(g, juce::String(diffScroll + 1) + U8("\xe2\x80\x93") + juce::String(std::min((int) diffs.size(), diffScroll + rows)) + " of " + juce::String((int) diffs.size()), {P.getX() + 16, listArea.getBottom() + 2, 200, 18}, 10, dim);
        }
        // the part you picked: its name, on or off, where it plays (each section's job is in Sections)
        y = diffs.empty() ? listArea.getBottom() + 22 : P.getBottom() - 94;
        sectionTitle(g, "Selected part", {P.getX(), y, 300, 16}); y += 22;
        card(g, {P.getX(), y, P.getWidth(), 74}, 14);
        const float L = P.getX() + 16;
        dot(g, {L + 5, y + 17}, 6, partColour(sel), 0.8f);
        label(g, part(sel).name, {L + 18, y + 5, 220, 24}, 15, text, juce::Justification::centredLeft, Weight::Semibold);
        auto sw = juce::Rectangle<float>(P.getRight() - 56, y + 8, 34, 18);
        const int orchOn = hsec != nullptr ? orchPartPlays(d.plan, *hsec, sel) : -1;   // 1.80: where you orchestrated: what really plays
        const bool on = orchOn >= 0 ? orchOn == 1 : secEns ? hsec->partOnSec[(size_t) sel] : d.plan.partOn[(size_t) sel];
        if (on) { juce::ColourGradient gr(juce::Colour(225, 182, 110), 0, sw.getY(), juce::Colour(169, 119, 47), 0, sw.getBottom(), false); g.setGradientFill(gr); g.fillRoundedRectangle(sw, 9);   // 1.70: the gold switch
                  g.setColour(juce::Colour(251, 231, 189)); g.fillEllipse(sw.getRight() - 16, sw.getY() + 2, 14, 14); }
        else { g.setColour(juce::Colour(7, 4, 3)); g.fillRoundedRectangle(sw, 9); g.setColour(juce::Colour(90, 76, 66)); g.fillEllipse(sw.getX() + 2, sw.getY() + 2, 14, 14); }
        const int sp = sel;
        if (hsec != nullptr)   // 1.19: on or off in this section only
            hit(sw, [this, sp, hs] { proc.edit("Part on/off here", [sp, hs] (Doc& dd) {
                if (hs >= (int) dd.plan.sections.size()) return;
                auto& s2 = dd.plan.sections[(size_t) hs];
                if (const int now = orchPartPlays(dd.plan, s2, sp); now >= 0) { s2.orchOn[sp] = now == 1 ? 0 : 1; return; }   // 1.80: your orchestration keeps the switch (on: it plays its idea's part with your voices)
                if (s2.ensembleSec == -2) s2.partOnSec = dd.plan.partOn;
                s2.ensembleSec = -1;
                s2.partOnSec[(size_t) sp] = !s2.partOnSec[(size_t) sp];
            }); }, "Switch this instrument on or off in this section only");
        else hit(sw, [this, sp] { proc.edit("Part on/off", [sp] (Doc& dd) { setPartOn(dd.plan, dd.song, sp, !dd.plan.partOn[(size_t) sp]); }); if (proc.doc().plan.joinLive[(size_t) sp]) ed.toast(juce::String(part(sp).name) + U8(" is on and joins what you play live (it had no job in the idea you\xe2\x80\x99re trying). Switch it off to take it out."), 6); }, "Switch this instrument off everywhere (on again to bring it back)");
        int plays = 0; for (size_t si = 0; si < A.cells.size(); ++si) plays += A.cells[si][(size_t) sel].role != Role::Rest;
        int out = -1; for (int o = 0; o < kParts; ++o) if (outputAt(d, o).part == sel) { out = o; break; }
        const bool alive = out >= 0 && proc.hostRack.loaded(out);   // 1.71.2: what plays it inside Batuta (it was its Link)
        label(g, "Plays in " + juce::String(plays) + " of " + juce::String((int) A.cells.size()) + " sections", {L, y + 30, 260, 18}, 12.0f, muted);
        dot(g, {L + 4, y + 57}, 4, alive ? ok : faint, alive ? 0.8f : 0);
        label(g, out < 0 ? juce::String("Not on any output yet: Backstage \xe2\x80\xba + Add.") : alive ? "Output " + juce::String(out + 1) + ": " + proc.hostRack.name(out) + " plays it." : "Output " + juce::String(out + 1) + U8(": nothing loaded yet (Backstage \xe2\x80\xba + load an instrument)."),
              {L + 14, y + 48, P.getWidth() - 180, 18}, 11.5f, alive ? text : muted);
        auto open = juce::Rectangle<float>(P.getRight() - 136, y + 38, 120, 28);
        chip(g, open, U8("In Sections \xe2\x80\xba"), ChipStyle::Off, isHover(open), 6, 8);
        hit(open, [this] { ed.showTab(2); }, "What it plays in each section");
    }

    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
        if (scoreMode && scoreArea.contains(e.position)) { scoreScroll -= w.deltaY * 120; repaint(); return; }
        if (!listArea.contains(e.position)) return;
        wheelAcc += w.deltaY;
        while (wheelAcc > 0.15f) { diffScroll = std::max(0, diffScroll - 1); wheelAcc -= 0.15f; }
        while (wheelAcc < -0.15f) { ++diffScroll; wheelAcc += 0.15f; }
        repaint();
    }
private:
    bool scoreMode = false, followCursor = true;
public:
    bool panelOpen = false, scoreOpen = false, showTags = true;
    void auditSet(const char* what, int v) override { if (juce::String(what) == "orchpanel") { panelOpen = v != 0; repaint(); } }   // 1.70: the screenshots
    bool key(const juce::KeyPress& k) override {   // 1.41: Esc closes Orchestration
        if (k == juce::KeyPress::escapeKey && panelOpen) { panelOpen = false; repaint(); return true; }
        return false;
    }
    int familyView = -1;   // 1.9: the family the camera has glided into (0 strings, 1 woodwinds, 2 brass, 3 percussion, 4 keys and harp)
    static int familyOf(int p) {
        switch (part(p).family) { case Family::Strings: return 0; case Family::Woodwind: return 1; case Family::Brass: return 2; case Family::Percussion: case Family::Drums: return 3; case Family::Keys: return 4; }
        return -1;
    }
    // 1.35 · the picked player on the photo skins: a warm gold light on the floor under its instrument (one wide pool),
    // or under each instrument of its section (a small one under each chair)
    void paintPickedPool(juce::Graphics& g, int p, float k) {
        const auto& S = photostage::skin(ed.stageSkin);
        const auto& seats = S.seats[(size_t) p];
        if (seats.empty()) return;
        const juce::Colour gold(0xffE8C27A);
        const auto pool = [&] (juce::Point<float> pic, float rx, float ry, float a) {
            const auto cv = ed.hallPoint(pic.x, pic.y).translated(0, -(float) BatutaEditor::Top);
            const float R = rx * k;
            juce::Graphics::ScopedSaveState keep(g);
            g.addTransform(juce::AffineTransform::scale(1.0f, ry / rx, cv.x, cv.y));
            juce::ColourGradient gr(gold.withAlpha(a), cv.x, cv.y, gold.withAlpha(0.0f), cv.x + R, cv.y, true);
            gr.addColour(0.35, gold.withAlpha(a * 0.75f)); gr.addColour(0.65, gold.withAlpha(a * 0.30f)); gr.addColour(0.85, gold.withAlpha(a * 0.08f));
            g.setGradientFill(gr); g.fillEllipse(juce::Rectangle<float>(R * 2, R * 2).withCentre(cv));
        };
        const auto& b = S.box[(size_t) p];
        if (seats.size() == 1 || ed.stageSkin == 2) pool({(b.x0 + b.x1) * 0.5f, b.y1 - 10}, std::max(40.0f, (b.x1 - b.x0) * 0.8f), 18.0f, 0.62f);
        else for (auto& q : seats) pool(q.translated(0, 32), 32.0f, 12.0f, 0.62f);
    }

    // 1.34 · the photo skins' lights: a soft warm light over the instruments of each part that plays, tinted by its
    // job, fading out with no edge (no circles). A single instrument gets one light the size of its area; a section
    // gets a small one over each of its instruments.
    void paintPhotoLight(juce::Graphics& g, int p, Role r, float lv, float k) {
        const auto& S = photostage::skin(ed.stageSkin);
        const auto& seats = S.seats[(size_t) p];
        if (seats.empty()) return;
        const auto c = roleColour(r).interpolatedWith(juce::Colour(0xffFFE4B8), 0.30f);
        const auto blob = [&] (juce::Point<float> cv, float R, float squash, juce::Colour col, float a) {
            juce::Graphics::ScopedSaveState keep(g);
            g.addTransform(juce::AffineTransform::scale(1.0f, squash, cv.x, cv.y));
            juce::ColourGradient gr(col.withAlpha(a), cv.x, cv.y, col.withAlpha(0.0f), cv.x + R, cv.y, true);
            gr.addColour(0.25, col.withAlpha(a * 0.72f)); gr.addColour(0.52, col.withAlpha(a * 0.33f)); gr.addColour(0.78, col.withAlpha(a * 0.09f));
            g.setGradientFill(gr); g.fillEllipse(juce::Rectangle<float>(R * 2, R * 2).withCentre(cv));
        };
        const float core = ed.stageSkin == 2 ? 0.32f : 0.22f;
        const auto glow = [&] (juce::Point<float> pic, float rx, float ry, float a) {   // the tint, and a brighter warm core
            const auto cv = ed.hallPoint(pic.x, pic.y).translated(0, -(float) BatutaEditor::Top);
            blob(cv, rx * k, ry / rx, c, a);
            blob(cv, rx * k * 0.5f, ry / rx, juce::Colour(0xffFFF1D8), a * core);
        };
        const auto& b = S.box[(size_t) p];
        if (seats.size() == 1 || ed.stageSkin == 2) {
            const float rx = std::max(30.0f, (b.x1 - b.x0) * 0.62f), ry = std::max(30.0f, (b.y1 - b.y0) * 0.56f);
            glow({(b.x0 + b.x1) * 0.5f, (b.y0 + b.y1) * 0.5f}, rx, ry, 0.36f + 0.30f * lv);
        } else
            for (auto& q : seats) glow(q.translated(0, -8), 36.0f, 42.0f, 0.28f + 0.24f * lv);
        if (S.extra[(size_t) p].x1 > S.extra[(size_t) p].x0) {   // the gong, with the cymbals
            const auto& e = S.extra[(size_t) p];
            glow({(e.x0 + e.x1) * 0.5f, (e.y0 + e.y1) * 0.5f}, (e.x1 - e.x0) * 0.62f, (e.y1 - e.y0) * 0.56f, 0.36f + 0.30f * lv);
        }
    }

    // 1.30 · the logo stage's lights: a warm stage light over each part that plays, its seats lit in its colour,
    // a gold ring for the tune, and the baton turning toward whoever has the tune
    void paintLogoLights(juce::Graphics& g, int si, float k) {
        const auto& d = proc.doc(); const auto& A = proc.arrangement();
        auto scr = [&] (float x, float y) { return ed.hallPoint(x, y).translated(0, -(float) BatutaEditor::Top); };
        const auto& S = logostage::seats();
        int lead = -1; float leadLv = -1, best = -1; int loud = -1;
        std::array<float, kParts> on {}; std::array<bool, kParts> tune {};
        for (int p = 0; p < kParts; ++p) {
            const Role r = (size_t) si < A.cells.size() ? A.cells[(size_t) si][(size_t) p].role : Role::Rest;
            const bool plays = r != Role::Rest && d.plan.partOn[(size_t) p];
            const float lv = level[(size_t) p];
            on[(size_t) p] = lv > 0.05f ? 0.35f + 0.65f * std::min(1.0f, lv * 1.4f) : (plays ? 0.28f : 0.0f);
            tune[(size_t) p] = plays && r == Role::Melody;
            if (tune[(size_t) p] && lv > leadLv) { leadLv = lv; lead = p; }
            if (on[(size_t) p] > best) { best = on[(size_t) p]; loud = p; }
        }
        // the pools of warm light, under everything
        for (int p = 0; p < kParts; ++p) {
            const float a = on[(size_t) p]; if (a <= 0 || S[(size_t) p].empty()) continue;
            const auto c = logostage::pin(p); float ext = 0;
            for (auto& s : S[(size_t) p]) ext = std::max(ext, juce::Point<float>(s.x, s.y).getDistanceFrom(c) + s.r);
            const auto cc = scr(c.x, c.y); const float rad = (ext + 70.0f) * k;
            juce::ColourGradient gr(juce::Colour(0xffFFC27A).withAlpha(0.24f * a), cc.x, cc.y, juce::Colour(0xffFF9440).withAlpha(0.0f), cc.x + rad, cc.y, true);
            gr.addColour(0.55, juce::Colour(0xffFFA24E).withAlpha(0.11f * a));
            g.setGradientFill(gr); g.fillEllipse(juce::Rectangle<float>(rad * 2, rad * 2).withCentre(cc));
        }
        // the seats of the parts that play. 1.33: three calmer looks to choose from (no glossy balls)
        static const int style = [] { const char* e = std::getenv("BATUTA_LIGHTSTYLE"); return e ? std::atoi(e) : 1; }();
        for (int p = 0; p < kParts; ++p) {
            const float a = on[(size_t) p]; if (a <= 0) continue;
            const auto pc = partColour(p);
            for (auto& s : S[(size_t) p]) {
                const auto cc = scr(s.x, s.y); const float r = s.r * k;
                const auto box = [&] (float f) { return juce::Rectangle<float>(r * 2 * f, r * 2 * f).withCentre(cc); };
                if (style == 1) {          // Rings: the seat stays dark; a fine ring of its colour lights around it, a small dot in the middle
                    const auto col = pc.withMultipliedSaturation(0.85f);
                    g.setColour(col.withAlpha(0.10f * a)); g.drawEllipse(box(1.0f), 5.0f * k);
                    g.setColour(col.withAlpha(0.35f + 0.6f * a)); g.drawEllipse(box(0.96f), 1.5f);
                    g.setColour(col.withAlpha(0.25f + 0.65f * a)); g.fillEllipse(box(0.32f));
                } else if (style == 2) {   // Satin: a flat disc of a deep, quiet version of its colour, a fine gold rim
                    const auto col = pc.withMultipliedSaturation(0.6f).interpolatedWith(juce::Colour(0xff2A1A10), 0.35f);
                    g.setColour(col.withAlpha(0.55f + 0.45f * a)); g.fillEllipse(box(0.94f));
                    g.setColour(logostage::gold().withAlpha(0.25f + 0.45f * a)); g.drawEllipse(box(0.94f), 1.0f);
                } else if (style == 3) {   // Candlelight: every playing seat glows warm ivory; its colour only as a slim ring
                    g.setColour(juce::Colour(0xffFFD9A0).withAlpha(0.10f * a)); g.fillEllipse(box(1.5f));
                    g.setColour(juce::Colour(0xffF3DDB8).withAlpha(0.30f + 0.6f * a)); g.fillEllipse(box(0.62f));
                    g.setColour(pc.withAlpha(0.45f + 0.5f * a)); g.drawEllipse(box(0.92f), 1.4f);
                } else {                   // 1.30's look
                    const auto col = logostage::warmMix(pc, 0.22f);
                    g.setColour(col.withAlpha(0.15f * a)); g.fillEllipse(box(1.2f));
                    g.setColour(col.withAlpha(0.45f + 0.55f * a)); g.fillEllipse(box(1.0f));
                    g.setColour(juce::Colour(0xffFFE7B8).withAlpha(0.7f * a)); g.drawEllipse(box(1.0f), 1.0f);
                    g.setColour(juce::Colour(0xffFFF6E8).withAlpha(0.15f + 0.25f * a)); g.fillEllipse(juce::Rectangle<float>(r * 0.84f, r * 0.84f).withCentre(cc.translated(-r * 0.18f, -r * 0.22f)));
                }
                if (tune[(size_t) p]) { g.setColour(logostage::gold().withAlpha(0.7f)); g.drawEllipse(box(1.45f), 1.0f); }
            }
        }
        {   // 1.70.1: the part you picked: a white ring on each of its seats, centred on them (before: one ring at the part's
            // pin, which is between its seats, so it sat off the circles)
            const int ps = ed.selectedPart;
            if (ps >= 0 && ps < kParts)
                for (auto& s : S[(size_t) ps]) { const auto cc = scr(s.x, s.y); const float r = s.r * k; g.setColour(text.withAlpha(0.9f)); g.drawEllipse(juce::Rectangle<float>(r * 2.3f, r * 2.3f).withCentre(cc), 1.4f); }
        }
        // the baton: from the podium toward the tune (or the loudest part); at rest it points straight up
        const int tgt = lead >= 0 ? lead : (best > 0.3f ? loud : -1);
        const auto pd = logostage::podium();
        const juce::Point<float> base(pd.getCentreX(), pd.getY());
        const juce::Point<float> want = tgt >= 0 ? logostage::pin(tgt) : juce::Point<float>(base.x + 120, base.y - 260);
        batonAt += (want - batonAt) * 0.16f;
        const auto b0 = scr(base.x, base.y), b1 = scr(base.x + (batonAt.x - base.x) * 0.6f, base.y + (batonAt.y - base.y) * 0.6f);
        g.setColour(juce::Colour(0xffFFE9C4).withAlpha(0.25f)); g.drawLine({b0, b1}, 6.0f * k);
        g.setColour(juce::Colour(0xffFFF1D8)); g.drawLine({b0, b1}, 2.2f * k);
        g.fillEllipse(juce::Rectangle<float>(5 * k, 5 * k).withCentre(b1));
    }
    juce::Point<float> batonAt {888, 400};

    void glideTo(int k) {
        float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; int n = 0;
        for (int p = 0; p < kParts; ++p) { const auto pp = ed.pinOf(p); if (familyOf(p) == k && pp.x > 0) { x0 = std::min(x0, pp.x); x1 = std::max(x1, pp.x); y0 = std::min(y0, pp.y); y1 = std::max(y1, pp.y); ++n; } }
        if (n == 0) return;
        familyView = k;
        // close enough to see the seats, far enough to keep the whole family (and its versions' seats) in view
        const float z = juce::jlimit(1.3f, 2.2f, std::min(1000.0f / (std::max(80.0f, x1 - x0 + 200) * 0.8333f), 440.0f / (std::max(60.0f, y1 - y0 + 140) * 0.8333f)));
        float cx = (x0 + x1) * 0.5f + 50, cy = (y0 + y1) * 0.5f + 20;
        {   // 1.69.1: the picture always fills the window (near its edge the camera showed black beyond it: the showroom's woodwinds, the keys)
            const float kk = (float) BatutaEditor::W / 1536.0f * z;
            const float xLo = BatutaEditor::W * 0.5f / kk, xHi = 1536.0f - BatutaEditor::W * 0.5f / kk;
            const float yLo = 404.0f / kk, yHi = 1024.0f - ((float) BatutaEditor::H - 404.0f) / kk;
            if (xLo <= xHi) cx = juce::jlimit(xLo, xHi, cx);
            if (yLo <= yHi) cy = juce::jlimit(yLo, yHi, cy);
        }
        ed.camTarget = {cx, cy, z, 0.0f, 0.0f};
    }
private:
    int scoreBar = 0; float scoreScroll = 0;
    juce::Rectangle<float> scoreArea;
    void exportXml() {
        auto dir = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta"); dir.createDirectory();
        auto f = dir.getNonexistentChildFile(juce::File::createLegalFileName(s8(proc.doc().song.title)) + " - score", ".musicxml");
        if (!f.replaceWithText(juce::String::fromUTF8(musicXml(proc.doc(), proc.arrangement()).c_str()))) { ed.toast(U8("Couldn't write the score (is the disk full, or the folder locked?). Nothing was saved."), 6); return; }   // 1.84.1
        if (!audit::on) f.revealToUser();
        ed.toast(U8("Saved ") + f.getFileName() + U8(" in Music \xe2\x80\xba Batuta. Open it in your notation software."), 7);
    }
    // four bars of real notation, family by family (the parts that play there), concert pitch
    void paintScore(juce::Graphics& g, juce::Rectangle<float> S) {
        const auto& d = proc.doc(); const auto& s = d.song; const auto& A = proc.arrangement();
        if (followCursor && (proc.hostPlaying() || proc.previewing())) scoreBar = (s.barAt(std::max(0.0, proc.playheadBeat())) / 4) * 4;
        scoreBar = juce::jlimit(0, std::max(0, s.bars - 1), scoreBar);
        const int b0 = scoreBar, b1 = std::min(s.bars, b0 + 4);
        auto area = juce::Rectangle<float>(S.getX(), S.getY() + 2, S.getWidth(), S.getHeight() - 2);
        scoreArea = area;
        g.setColour(juce::Colour(0xff21170D)); g.fillRoundedRectangle(area, 4);
        std::vector<int> ps;
        const double a = s.barStart(b0), z = s.barStart(b1);
        for (int p = 0; p < kParts; ++p) { if (!d.plan.partOn[(size_t) p]) continue; for (auto& n : A.parts[(size_t) p]) if (n.start < z && n.start + n.len > a) { ps.push_back(p); break; } }
        const float staffH = 46, nameW = 84, x0 = area.getX() + nameW, wAll = area.getWidth() - nameW - 10;
        const float total = staffH * (float) ps.size();
        scoreScroll = juce::jlimit(0.0f, std::max(0.0f, total - area.getHeight() + 30), scoreScroll);
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(area.toNearestInt());
        // bar numbers
        double beats = z - a; if (beats <= 0) return;
        auto xOf = [&] (double beat) { return x0 + 34 + (float) ((beat - a) / beats) * (wAll - 40); };
        g.setColour(dim); g.setFont(mono(9.5f));
        for (int b = b0; b < b1; ++b) tDrawText(g, juce::String(b + 1), juce::Rectangle<float>(xOf(s.barStart(b)) + 2, area.getY() + 2, 30, 12), juce::Justification::centredLeft);
        {   // 1.25: a click on the bar numbers: the playback goes to that bar
            const float rx = x0 + 34, rw = wAll - 40;
            hitE({rx, area.getY(), rw, 16}, [this, a, beats, rx, rw] (const juce::MouseEvent& e) { const auto& sg = proc.doc().song; ed.moveTo(sg.barStart(sg.barAt(a + (double) ((e.position.x - rx) / rw) * beats + 1e-6))); }, "Click a bar to go there");
        }
        const KeySpan* k = s.keyAtBar(b0);
        const int fifths = k ? keyFifths(k->tonic, k->mode) : 0;
        const bool flats = fifths < 0;
#if JUCE_MAC
        const juce::Font clefFont(juce::FontOptions("Apple Symbols", 30.0f, juce::Font::plain));
#else
        const juce::Font clefFont(juce::FontOptions("FreeSerif", 30.0f, juce::Font::plain));
#endif
        static const int dia[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};          // C C# D D# E F F# G G# A A# B (sharps)
        static const int diaF[12] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};         // C Db D Eb E F Gb G Ab A Bb B (flats)
        auto diatonic = [&] (int pitch) { return (pitch / 12) * 7 + (flats ? diaF : dia)[pitch % 12]; };
        const auto sc = scaleOf(s, b0);
        float y = area.getY() + 20 - scoreScroll;
        Family lastFam = Family::Drums; bool first = true;
        for (int p : ps) {
            const auto& def = part(p);
            if (!first && def.family != lastFam) { g.setColour(line2); g.fillRect(area.getX() + 8, y - 6, area.getWidth() - 16, 1.0f); }
            first = false; lastFam = def.family;
            const float sp = 6.0f, bottom = y + 4 * sp + 10;
            if (bottom + 12 < area.getY() || y > area.getBottom()) { y += staffH; continue; }
            g.setColour(partColour(p)); g.fillEllipse(area.getX() + 8, bottom - 2 * sp - 3, 6, 6);
            g.setColour(muted); g.setFont(ui(10.5f, Weight::Medium)); tDrawText(g, def.name, juce::Rectangle<float>(area.getX() + 18, bottom - 2 * sp - 8, nameW - 18, 16), juce::Justification::centredLeft, true);
            const int centre = (def.comfortLow + def.comfortHigh) / 2;
            const int clef = isDrum(p) ? 3 : p == Va ? 2 : centre < 58 ? 1 : 0;   // treble, bass, alto, percussion
            const int bottomLinePitch = clef == 1 ? 43 : clef == 2 ? 53 : 64;          // G2, F3, E4
            g.setColour(juce::Colour(0xffE1D6CC).withAlpha(0.7f));
            for (int i = 0; i < 5; ++i) g.fillRect(x0, bottom - i * sp, wAll, 1.0f);
            for (int b = b0; b <= b1; ++b) g.fillRect(b == b1 ? x0 + wAll - 1 : xOf(s.barStart(b)) - 6, bottom - 4 * sp, 1.0f, 4 * sp + 1);
            g.setColour(text); g.setFont(clefFont);
            const juce::String clefCh = clef == 0 ? U8("\xf0\x9d\x84\x9e") : clef == 1 ? U8("\xf0\x9d\x84\xa2") : clef == 2 ? U8("\xf0\x9d\x84\xa1") : juce::String("||");
            tDrawText(g, clefCh, juce::Rectangle<float>(x0 + 2, bottom - 4 * sp - (clef == 0 ? 14 : 10), 26, 4 * sp + 24), juce::Justification::centred);
            const auto ev = notation(s, A.parts[(size_t) p], b0, b1);
            for (auto& e : ev) {
                const double beat = s.barStart(e.bar) + e.at / 12.0;
                const float nx = xOf(beat) + 4;
                const bool hollow = e.type <= 2;
                if (e.pitches.empty()) {   // a rest
                    g.setColour(dim);
                    if (e.type <= 2) g.fillRect(nx, bottom - (e.type == 1 ? 3 : 2) * sp, 8.0f, 3.0f);
                    else { g.setFont(ui(11, Weight::Semibold)); tDrawText(g, e.type == 4 ? "z" : "7", juce::Rectangle<float>(nx - 2, bottom - 3 * sp, 10, 2 * sp), juce::Justification::centred); }
                    continue;
                }
                float topY = 1e9f, lowY = -1e9f;
                for (int pitch : e.pitches) {
                    const int st = isDrum(p) ? 4 : diatonic(pitch) - diatonic(bottomLinePitch);
                    const float ny = bottom - st * sp / 2;
                    topY = std::min(topY, ny); lowY = std::max(lowY, ny);
                    g.setColour(juce::Colour(0xffE1D6CC).withAlpha(0.7f));   // ledger lines
                    for (int l = 10; l <= st; l += 2) g.fillRect(nx - 3, bottom - l * sp / 2, 13.0f, 1.0f);
                    for (int l = -2; l >= st; l -= 2) g.fillRect(nx - 3, bottom - l * sp / 2, 13.0f, 1.0f);
                    const auto nc = partColour(p).interpolatedWith(text, 0.55f);
                    juce::Path head; head.addEllipse(-3.6f, -2.6f, 7.2f, 5.2f); head.applyTransform(juce::AffineTransform::rotation(-0.35f).translated(nx + 3.6f, ny));
                    g.setColour(nc);
                    if (hollow) g.strokePath(head, juce::PathStrokeType(1.3f)); else g.fillPath(head);
                    if (!isDrum(p) && std::find(sc.begin(), sc.end(), pitch % 12) == sc.end()) {   // outside the key: its accidental
                        g.setFont(ui(11)); tDrawText(g, flats ? U8("\xe2\x99\xad") : U8("\xe2\x99\xaf"), juce::Rectangle<float>(nx - 11, ny - 8, 9, 14), juce::Justification::centred);
                    }
                    for (int dd = 0; dd < e.dots; ++dd) g.fillEllipse(nx + 9 + dd * 4, ny - 1.5f, 2.5f, 2.5f);
                }
                if (e.type >= 2) {   // stems (and flags)
                    const bool up = (topY + lowY) / 2 > bottom - 2 * sp;
                    const float sx = up ? nx + 6.6f : nx + 0.4f;
                    const float y1 = up ? topY - 20 : lowY + 20, y0 = up ? lowY : topY;
                    g.setColour(partColour(p).interpolatedWith(text, 0.55f)); g.fillRect(sx, std::min(y0, y1), 1.1f, std::abs(y1 - y0));
                    const int flags = e.type == 8 ? 1 : e.type == 16 ? 2 : e.type >= 32 ? 3 : 0;
                    for (int f = 0; f < flags; ++f) { juce::Path fl; const float fy = y1 + (up ? f * 4.0f : -f * 4.0f); fl.startNewSubPath(sx, fy); fl.quadraticTo(sx + 6, fy + (up ? 4 : -4), sx + 5, fy + (up ? 9 : -9)); g.strokePath(fl, juce::PathStrokeType(1.2f)); }
                    if (e.triplet) { g.setFont(ui(8.5f)); tDrawText(g, "3", juce::Rectangle<float>(sx - 4, up ? y1 - 11 : y1 + 1, 10, 10), juce::Justification::centred); }
                }
                if (e.art == Art::Staccato || e.art == Art::Spiccato) g.fillEllipse(nx + 2.4f, lowY + 6, 2.4f, 2.4f);
                if (e.art == Art::Marcato) { g.setFont(ui(10)); tDrawText(g, ">", juce::Rectangle<float>(nx - 1, topY - 16, 10, 10), juce::Justification::centred); }
                if (e.art == Art::Tremolo) for (int t = 0; t < 3; ++t) g.fillRect(nx, topY - 14 + t * 3.0f, 8.0f, 1.4f);
            }
            y += staffH;
        }
        if (ps.empty()) { g.setColour(dim); g.setFont(ui(12)); tDrawText(g, "Nobody plays in these bars.", area, juce::Justification::centred); }
        g.setColour(dim); g.setFont(ui(10.5f)); tDrawText(g, "Bars " + juce::String(b0 + 1) + U8("\xe2\x80\x93") + juce::String(b1) + U8(" \xc2\xb7 concert pitch \xc2\xb7 scroll for more parts"), area.reduced(10, 4), juce::Justification::bottomRight);
    }
    juce::Rectangle<float> listArea;
    int diffScroll = 0; float wheelAcc = 0;
    void sectionScopeMenu(juce::Rectangle<float> where) {   // 1.19: which section the ensemble and colour act on
        juce::PopupMenu m;
        m.addSectionHeader("Ensemble and colour for this section only");
        const auto& S = proc.doc().plan.sections;
        for (size_t i = 0; i < S.size(); ++i)
            m.addItem(1 + (int) i, s8(S[i].name) + (S[i].ownSettings() ? U8("  \xe2\x80\xa2 own settings") : ""), true, ed.hereOnly && ed.selectedSection == (int) i);
        menu(m, where, [this] (int r) { if (r <= 0) return; ed.hereOnly = true; ed.selectedSection = r - 1; diffScroll = 0; });
    }
    void ensembleMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader("The ensemble: Batuta re-orchestrates for these players");
        const auto& E = ensembles();
        const int hs = ed.scopeSection();
        if (hs >= 0) {   // 1.19: the ensemble of one section
            const auto& sc = proc.doc().plan.sections[(size_t) hs];
            m.addItem(1000, "As the song", true, sc.ensembleSec == -2);
            m.addSeparator();
            for (size_t i = 0; i < E.size(); ++i) m.addItem(1 + (int) i, juce::String(E[i].name) + U8("  \xc2\xb7  ") + E[i].says, true, sc.ensembleSec == (int) i);
            menu(m, where, [this, hs] (int r) {
                if (r <= 0) return;
                const int i = r == 1000 ? -2 : r - 1;
                proc.edit(i == -2 ? juce::String("Section ensemble: as the song") : juce::String("Section ensemble: ") + ensembles()[(size_t) i].name, [i, hs] (Doc& dd) {
                    if (hs >= (int) dd.plan.sections.size()) return;
                    auto& s2 = dd.plan.sections[(size_t) hs];
                    s2.ensembleSec = i;
                    if (i < 0) return;
                    const auto& ps = ensembles()[(size_t) i].parts;
                    if (ps.empty()) { s2.partOnSec.fill(true); for (int q = kParts182; q < kParts; ++q) s2.partOnSec[(size_t) q] = dd.plan.partOn[(size_t) q]; }
                    else { s2.partOnSec.fill(false); for (int p : ps) s2.partOnSec[(size_t) p] = true; }
                });
                diffScroll = 0; compare = 2;
            });
            return;
        }
        for (size_t i = 0; i < E.size(); ++i) m.addItem(1 + (int) i, juce::String(E[i].name) + U8("  \xc2\xb7  ") + E[i].says, true, proc.doc().plan.ensemble == (int) i);
        menu(m, where, [this] (int r) {
            if (r <= 0) return;
            const int i = r - 1;
            // 1.70.6: instruments you switched on yourself (on now, not in the ensemble you had) that the new one leaves out:
            // ask before they go quiet (before, a bass drum you added was switched off without a word)
            const auto& pl = proc.doc().plan; std::vector<int> mine;
            const auto& now = ensembles()[(size_t) i].parts;
            const bool hadOne = pl.ensemble >= 0 && pl.ensemble < (int) ensembles().size();
            if (!now.empty())
                for (int p = 0; p < kParts; ++p) {
                    if (!pl.partOn[(size_t) p] || std::find(now.begin(), now.end(), p) != now.end()) continue;
                    if (hadOne) { const auto& was = ensembles()[(size_t) pl.ensemble].parts; if (was.empty() || std::find(was.begin(), was.end(), p) != was.end()) continue; }
                    mine.push_back(p);
                }
            if (!mine.empty() && mine.size() <= 6) {
                juce::String names; for (size_t k = 0; k < mine.size(); ++k) names << (k == 0 ? "" : k + 1 == mine.size() ? " and " : ", ") << part(mine[k]).name;
                const juce::String en = ensembles()[(size_t) i].name;
                ed.askChoice(U8("Keep ") + names + "?", en + U8(" leaves out ") + names + U8(", which you switched on yourself. Keep ") + (mine.size() == 1 ? "it" : "them") + U8(" playing with the ") + en.toLowerCase() + "?",
                             {U8("Leave out"), U8("Keep")}, [this, i, mine] (int k) { chooseEnsemble(i, k == 1 ? mine : std::vector<int>()); });
                return;
            }
            chooseEnsemble(i, {});
        });
    }
    void chooseEnsemble(int i, std::vector<int> keep) {
        {
            proc.edit(juce::String("Ensemble: ") + ensembles()[(size_t) i].name, [i, keep] (Doc& dd) { applyEnsemble(dd.plan, i); for (int p : keep) dd.plan.partOn[(size_t) p] = true; });
            diffScroll = 0; compare = 2;
            // 1.9.4: say who actually plays: soloists / small sections where your library has them mapped
            const std::string en = ensembles()[(size_t) i].name;
            const bool soloists = en == "String quartet" || en == "Piano trio" || en == "Woodwind quintet", small = en == "Chamber orchestra" || en == "Strings and piano";
            juce::String who;
            if (soloists || small) {
                const Doc& dd = proc.doc(); int have = 0, want = 0;
                for (int p : ensembles()[(size_t) i].parts) { if (isDrum(p) || isPiano(p)) continue; ++want; const int o = versionOutput(dd, p, soloists ? 3 : 1); if (o >= 0 && dd.available(o)) ++have; }
                if (have == want && want > 0) who = soloists ? U8(" Played by your solo players.") : U8(" Played by your small sections.");
                else if (have > 0) who = soloists ? U8(" Your solo players where you have them; the rest on the full sections, one note each.") : U8(" Your small sections where you have them; the rest on the full sections.");
                else who = soloists ? U8(" You have no solo versions mapped (Backstage: + ADD on the instrument, Solo), so the full sections play it, one note each, no divided chords.") : U8(" You have no small-section versions mapped (Backstage: + ADD on the instrument, Small section), so the full sections play it.");
            }
            ed.toast(juce::String(en) + U8(": only these players. The tune, the bass and the chords go to them; no percussion unless the ensemble has some.") + who + (keep.empty() ? juce::String() : U8(" Your own additions keep playing too.")), 9);
        }
    }
    juce::Image stage;
    std::array<float, kParts> level;
    std::array<uint32_t, kParts> seen {};
    Arrangement before;
    Colour lastColour = Colour::Count;
    size_t lastDocStamp = 0;
    int compare = 1;
    size_t stamp() const {   // changes when the arrangement does
        size_t h = 0; for (auto& p : proc.arrangement().parts) h = h * 31 + p.size();
        return h ^ (size_t) proc.doc().plan.sections.size() * 7919;
    }
};

std::unique_ptr<View> makeOrchestra(BatutaEditor& e) { return std::make_unique<OrchestraView>(e); }
