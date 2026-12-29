// 6 · Outputs: the 24 tracks in Logic. Name them, choose which part each one
// plays, and give each one your library's articulation map: ready-made
// (Symphony Series, Spitfire UACC...) or your own. LEARN a key switch from your
// keyboard, TEST IT, import a Logic articulation set. Mute and solo, meters.
#include "Editor.h"
#include "State.h"
#include <set>

using namespace look;
using namespace bt;

class OutputsView : public View {
public:
    explicit OutputsView(BatutaEditor& e) : View(e) { level.fill(0); }

    static constexpr float RowY = 67, RowH = 28;   // 1.70: as the mockup

    void tick() override {
        // what you pressed while LEARN was listening
        int kind, d1, d2;
        if (proc.learning() && learnCtl > 0 && proc.takeLearned(kind, d1, d2)) {   // 1.2: a library control's CC
            const int o = proc.learnTarget(), which = learnCtl;
            proc.stopLearn(); learnCtl = 0;
            if (kind != 1) { ed.toast("That was a key. Move the controller (a fader, knob or pedal) that changes it in your library."); return; }
            setCtl(o, which, d1);
            ed.toast(juce::String(ctlName(which)) + " = CC" + juce::String(d1) + ".");
        }
        if (!proc.learning()) learnCtl = 0;
        if (proc.learning() && proc.takeLearned(kind, d1, d2)) {
            const int o = proc.learnTarget();
            const Art a = proc.learnArticulation();
            proc.stopLearn();
            changeMap(o, [=] (ArtMap& m) {
                if (kind == 0) { if (m.by != SwitchBy::KeySwitch && m.by != SwitchBy::Note) { m.by = SwitchBy::KeySwitch; m.value.fill(-1); } m.value[(size_t) a] = d1; }
                else { if (m.by != SwitchBy::CC || m.cc != d1) { m.by = SwitchBy::CC; m.cc = d1; m.value.fill(-1); } m.value[(size_t) a] = d2; }
            });
            ed.toast(juce::String(artName(a)) + " = " + (kind == 0 ? noteNameLogic(d1) : "CC" + juce::String(d1) + " " + juce::String(d2)) + U8(". Press TEST IT to hear it."));
        }
        // meters: notes going out on each output
        for (int o = 0; o < std::min(outputCount(proc.doc()), batuta::kOutputs); ++o) {
            const uint32_t n = o < kParts ? proc.outNotes[(size_t) o].load() : (proc.channel() ? proc.channel()->linkNotes[o].load() : 0u);
            const bool hit = n != seen[(size_t) o]; seen[(size_t) o] = n;
            float now = hit ? 1.0f : 0.0f;
            if (proc.hostPlaying() || proc.previewing()) {
                const double b = proc.playheadBeat();
                for (auto& e : proc.score(o).events) { if (e.start > b) break; if (e.kind == (uint8_t) EvKind::Note && e.start + e.len > b) now = std::max(now, e.data2 / 127.0f); }
            }
            level[(size_t) o] = std::max(now, level[(size_t) o] * 0.85f);
        }
        repaint();
    }

    void paint(juce::Graphics& g) override {
        beginHits();
        const auto& d = proc.doc();
        auto T = panelBox(g, {97, 4, 683, 583}, "");   // 1.70: as the mockup
        {   // 1.70: the orchestra, how many instruments play inside Batuta; three buttons
            int nLoaded = 0; for (int o = 0; o < std::min(outputCount(d), HostRack::kSlots); ++o) nLoaded += proc.hostRack.loaded(o) ? 1 : 0;
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(zetta(7, false, 0.22f)); tDrawText(g, "THE ORCHESTRA", juce::Rectangle<float>(115, 17, 200, 9), juce::Justification::centredLeft);
            g.setColour(nLoaded > 0 ? juce::Colour(62, 232, 160) : juce::Colour(90, 76, 66)); g.fillEllipse(115, 34.5f, 8, 8);
            g.setColour(text); g.setFont(ui(15.0f, Weight::Semibold)); tDrawText(g, juce::String(nLoaded) + " loaded", juce::Rectangle<float>(130, 29, 200, 19), juce::Justification::centredLeft);
            auto ss = juce::Rectangle<float>(762 - 36.4f, 18.5f, 36.4f, 28), ex = juce::Rectangle<float>(ss.getX() - 6 - 118, 18.5f, 118, 28), nm = juce::Rectangle<float>(ex.getX() - 6 - 60.3f, 18.5f, 60.3f, 28);
            chip(g, nm, "+ Add", ChipStyle::Off, isHover(nm), 9, 7); hit(nm, [this, nm] { addMenu(nm); }, "A small section, first chair or solo version of an instrument, or a percussion instrument");
            chip(g, ex, U8("\xe2\xac\x87 Export MIDI \xe2\x96\xbe"), ChipStyle::Off, isHover(ex), 9, 7);
            hit(ex, [this, ex] { exportMenu(ex); }, "The final MIDI: every note Batuta plays, its dynamics and its articulation changes (key switches)");
            chip(g, ss, U8("\xc2\xb7\xc2\xb7\xc2\xb7"), ChipStyle::Off, isHover(ss), 9, 7); hit(ss, [this, ss] { moreMenu(ss); }, "Playing feel, fold the families, output templates, remove every instrument");
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.07f)); g.fillRect(115.0f, 60.0f, 647.0f, 1.0f);
        }
        const float cols[] = {34, 70, 214, 344, 520, 636, 684};
        downloads.clear();
        // 1.70: no column titles: each row says the instrument, what plays it, and a light when it is loaded
        bool anySolo = false; for (int o = 0; o < outputCount(d); ++o) anySolo |= outputAt(d, o).solo;
        // 1.4: the families, each folding; an instrument's versions under it; the percussion together
        struct DRow { int o; int group; bool header; };
        std::vector<DRow> rowsD;
        {
            int lastG = -1;
            for (int o : outputOrder(d)) {
                const int gidx = (int) outputGroup(d, o);
                const Output& x = outputAt(d, o);
                if (o < kParts && x.perc < 0 && partDuplicate(x.part) && o != ed.selectedOutput) continue;   // 1.82.8: listed once
                if (gidx != lastG) { rowsD.push_back({-1, gidx, true}); lastG = gidx; }
                if (folded.count(gidx) && o != ed.selectedOutput) continue;
                if (x.perc < 0 && x.version > 0 && !openParts.count(x.part) && o != ed.selectedOutput) continue;   // a version: under its instrument, folded
                rowsD.push_back({o, gidx, false});
            }
        }
        const float listTop = RowY, listBottom = 583;
        const int fitRows = (int) ((listBottom - listTop) / RowH);
        listScroll = juce::jlimit(0, std::max(0, (int) rowsD.size() - fitRows), listScroll);
        outList = {107, listTop, 662, listBottom - listTop};
        for (int k = listScroll; k < (int) rowsD.size() && k < listScroll + fitRows; ++k) {
            const auto& R = rowsD[(size_t) k];
            const float y = RowY + (k - listScroll) * RowH;
            if (R.header) {
                auto hr = juce::Rectangle<float>(107, y, 662, RowH);
                int n = 0, linkedN = 0; for (int o = 0; o < outputCount(d); ++o) if (!outputAt(d, o).retired && !(o < kParts && outputAt(d, o).perc < 0 && partDuplicate(outputAt(d, o).part)) && (int) outputGroup(d, o) == R.group) { ++n; linkedN += o < HostRack::kSlots && proc.hostRack.loaded(o) ? 1 : 0; }
                const bool f = folded.count(R.group) > 0;
                // 1.70: as the mockup: the fold mark, the family's light, its name, how many are loaded
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, f ? U8("\xe2\x96\xb8") : U8("\xe2\x96\xbe"), juce::Rectangle<float>(115, y, 10, RowH), juce::Justification::centredLeft);
                { juce::Colour fc = juce::Colour(0xffF3EADF); for (int o2 : outputOrder(d)) if ((int) outputGroup(d, o2) == R.group) { const auto& x2 = outputAt(d, o2); fc = x2.perc >= 0 ? juce::Colour(percCatalog()[(size_t) x2.perc].colour) : partColour(x2.part); break; }
                  g.setColour(fc); g.fillEllipse(128.7f, y + RowH / 2 - 3, 6, 6); }
                const juce::String gn = outGroupName((OutGroup) R.group);
                g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, gn, juce::Rectangle<float>(142, y, 240, RowH), juce::Justification::centredLeft);
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, juce::String(linkedN) + " of " + juce::String(n) + " loaded", juce::Rectangle<float>(142 + textWidth(ui(12.0f, Weight::Semibold), gn) + 8, y, 200, RowH), juce::Justification::centredLeft);
                const int gi = R.group;
                hit(hr, [this, gi] { if (folded.count(gi)) folded.erase(gi); else folded.insert(gi); repaint(); }, "Fold or open this family");
                continue;
            }
            const int o = R.o;
            const auto& out = outputAt(d, o);
            const bool isPerc = out.perc >= 0, isVer = !isPerc && out.version > 0;
            auto row = juce::Rectangle<float>(107, y, 662, RowH);
            const bool sel = o == ed.selectedOutput;
            const bool silent = out.mute || (anySolo && !out.solo);
            if (sel) { g.setColour(juce::Colour(0xffE8B66B).withAlpha(0.08f)); g.fillRoundedRectangle(row, 6); g.setColour(juce::Colour(0xffE8B66B).withAlpha(0.55f)); g.drawRoundedRectangle(row.reduced(0.5f), 6, 1); }
            else if (isHover(row)) { g.setColour(juce::Colours::white.withAlpha(0.04f)); g.fillRoundedRectangle(row, 6); }
            hit(row, [this, o] { ed.selectedOutput = o; });
            const float cy = row.getCentreY();
            { const int pp = outputAt(d, o).part; const bool newWind = o < kParts && (pp == BCl || pp == Cbn || pp == Picc);   // 1.69.5: the orchestra's woodwinds read like the others
              g.setColour(o >= kClassic && !newWind ? juce::Colour(0xffE8B66B).withAlpha(0.8f) : juce::Colour(0xff8C7E72)); } g.setFont(mono(9.5f)); tDrawText(g, s8(outputLabel(d, o)), juce::Rectangle<float>(121, y, 22, RowH), juce::Justification::centredLeft);
            // track name: double-click to type it (a version sits under its instrument)
            const float indent = isVer ? 14.0f : 0.0f;
            auto nr = juce::Rectangle<float>(143 + indent, y + 1, 146 - indent, RowH - 2);
            bool hasVersions = false; if (!isPerc && !isVer) for (auto& x : d.extra) hasVersions |= x.perc < 0 && x.part == out.part && x.version > 0;
            if (hasVersions) {   // the instrument's versions fold under it
                auto car = juce::Rectangle<float>(133, y + 2, 9, RowH - 4);
                const int pp = out.part;
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(8.5f)); tDrawText(g, openParts.count(pp) ? U8("\xe2\x96\xbe") : U8("\xe2\x96\xb8"), car, juce::Justification::centred);
                hit(car, [this, pp] { if (openParts.count(pp)) openParts.erase(pp); else openParts.insert(pp); repaint(); }, "Show or hide its versions (small section, first chair, solo)");
            }
            {   // 1.70: its light and its name (12, medium)
                const auto pcol = isPerc ? juce::Colour(percCatalog()[(size_t) out.perc].colour) : partColour(out.part);
                g.setColour(silent ? pcol.withAlpha(0.35f) : pcol); g.fillEllipse(nr.getX(), nr.getCentreY() - 3, 6, 6);
                g.setColour(silent ? dim : text); g.setFont(ui(12.0f, Weight::Medium));
                tDrawText(g, (isVer ? U8("\xe2\x94\x94 ") : juce::String()) + s8(out.track) + (proc.secondTrackOf(o) >= 0 ? U8("  + ") + s8(out.track) + " 2" : juce::String()), nr.withTrimmedLeft(12), juce::Justification::centredLeft, true);   // 1.71.2: and its second track
            }
            hitE(nr, [this, o] (const juce::MouseEvent& e) { ed.selectedOutput = o; if (e.getNumberOfClicks() > 1) renameOutput(o); }, "Double-click to rename");
            // 1.70: what plays it (the instrument loaded inside Batuta), mute and solo, and a light: loaded or not
            {
                auto& hr = proc.hostRack;
                const bool inside = o < HostRack::kSlots && hr.has(o), loadedNow = o < HostRack::kSlots && hr.loaded(o);
                auto pr = juce::Rectangle<float>(293, y + 2, 397, RowH - 4);
                const ArtMap* mp = proc.map(out.mapId);
                const juce::String what = inside ? hr.name(o) : juce::String(U8("+ load an instrument"));
                const juce::String lib = mp ? noBrackets(s8(mp->library), 200, 10.5f) : juce::String();
                g.setColour(inside ? juce::Colour(0xffB5A79A) : juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, inside && lib.isNotEmpty() ? lib + U8(" \xc2\xb7 ") + what : what, pr, juce::Justification::centredLeft, true);
                hit(pr, [this, o, pr] { ed.selectedOutput = o; instrumentMenu(o, pr); }, inside ? juce::String("Plays inside Batuta: ") + what + ". Click to change it" : juce::String("Load an instrument inside Batuta for it (your sample libraries)"));
                const bool showMS = sel || out.mute || out.solo || isHover(row);
                auto mu = juce::Rectangle<float>(row.getRight() - 72, cy - 9, 18, 18), so = mu.translated(22, 0);
                if (showMS) {
                    chip(g, mu, "M", out.mute ? ChipStyle::On : ChipStyle::Off, isHover(mu), 5, 7.5f);
                    chip(g, so, "S", out.solo ? ChipStyle::Cyan : ChipStyle::Off, isHover(so), 5, 7.5f);
                    hit(mu, [this, o] { proc.edit("Mute", [o] (Doc& dd) { outputAt(dd, o).mute = !outputAt(dd, o).mute; }); }, "Mute: this output plays nothing (and isn't in the exported MIDI)");
                    hit(so, [this, o] { proc.edit("Solo", [o] (Doc& dd) { outputAt(dd, o).solo = !outputAt(dd, o).solo; }); }, "Solo: only soloed outputs play");
                }
                const juce::Point<float> lc(752.5f, cy);
                if (loadedNow) { g.setColour(juce::Colour(62, 232, 160)); g.fillEllipse(lc.x - 3.5f, lc.y - 3.5f, 7, 7); }
                else { g.setColour(juce::Colour(90, 76, 66)); g.drawEllipse(lc.x - 3.5f, lc.y - 3.5f, 7, 7, 1.0f); }
                hits.push_back({juce::Rectangle<float>(lc.x - 8, lc.y - 8, 16, 16), [] (const juce::MouseEvent&) {}, loadedNow ? juce::String("Loaded: an instrument plays it inside Batuta") : juce::String("Not loaded: nothing plays it yet"), false});
            }
        }
        if ((int) rowsD.size() > fitRows) {   // the list scrolls
            const float bx = 772, tot = (float) rowsD.size(), h = fitRows * RowH;
            g.setColour(juce::Colours::white.withAlpha(0.05f)); g.fillRoundedRectangle(bx, listTop, 3, h, 1.5f);
            g.setColour(juce::Colour(0xffE8B66B).withAlpha(0.7f)); g.fillRoundedRectangle(bx, listTop + h * listScroll / tot, 3, h * fitRows / tot, 1.5f);
        }
        paintMapPanel(g);
    }

    void paintMapPanel(juce::Graphics& g) {
        const auto& d = proc.doc();
        if (ed.selectedOutput < 0 || ed.selectedOutput >= outputCount(d)) ed.selectedOutput = 0;
        const int o = ed.selectedOutput;
        const auto& out = outputAt(d, o);
        const bool isPerc = out.perc >= 0, isVer = !isPerc && out.version > 0;
        // 1.70: as the mockup: the instrument's light at the top, the output and family, its name, loaded or not, M and S
        const juce::Rectangle<float> PB {790, 4, 393, 583};
        glassPanel(g, PB, 10);
        const auto pcol = isPerc ? juce::Colour(percCatalog()[(size_t) out.perc].colour) : partColour(out.part);
        ellipseLight(g, PB.reduced(1), 10, PB.getCentreX(), PB.getY() + 1, PB.getWidth() * 0.8f, 160, pcol.withAlpha(0.22f));
        const auto P = PB.reduced(18, 0).withTrimmedTop(21).withTrimmedBottom(19);
        float y = P.getY();
        const float L = P.getX(), PW = P.getWidth();
        {
            static const char* gN[] = {"STRINGS", "BRASS", "WOODWINDS", "PERCUSSION", "KEYS & HARP", "CHOIR"};
            const int gi = (int) outputGroup(d, o);
            juce::String k = "OUTPUT " + s8(outputLabel(d, o)) + (isVer ? U8(" \xc2\xb7 ") + juce::String(versionName(out.version)).toUpperCase() : juce::String()) + U8(" \xc2\xb7 ") + (gi >= 0 && gi < 6 ? gN[gi] : "");
            g.setColour(pcol); g.setFont(zetta(7, false, 0.22f)); tDrawText(g, k, juce::Rectangle<float>(L, y, PW - 80, 9), juce::Justification::centredLeft, true);
            g.setColour(text); g.setFont(ui(20.0f, Weight::Semibold)); tDrawText(g, s8(out.track), juce::Rectangle<float>(L, y + 14, PW - 80, 24), juce::Justification::centredLeft, true);
            const bool ld = o < HostRack::kSlots && proc.hostRack.loaded(o);
            if (ld) { g.setColour(juce::Colour(62, 232, 160)); g.fillEllipse(L, y + 45, 7, 7); } else { g.setColour(juce::Colour(90, 76, 66)); g.drawEllipse(L, y + 45, 7, 7, 1.0f); }
            const juce::String st = (isPerc ? juce::String(percCatalog()[(size_t) out.perc].name) + U8(" \xc2\xb7 ") : juce::String()) + (ld ? "Loaded" : "Not loaded") + (o < 16 ? U8(" \xc2\xb7 MIDI channel ") + juce::String(o + 1) : juce::String(U8(" \xc2\xb7 plays inside Batuta")));
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, st, juce::Rectangle<float>(L + 13, y + 42, PW - 13, 13), juce::Justification::centredLeft, true);
            auto mu = juce::Rectangle<float>(L + PW - 66, y + 2, 30, 28), so = juce::Rectangle<float>(L + PW - 30, y + 2, 30, 28);
            chip(g, mu, "M", out.mute ? ChipStyle::On : ChipStyle::Off, isHover(mu), 6, 7.5f);
            chip(g, so, "S", out.solo ? ChipStyle::Cyan : ChipStyle::Off, isHover(so), 6, 7.5f);
            hit(mu, [this, o] { proc.edit("Mute", [o] (Doc& dd) { outputAt(dd, o).mute = !outputAt(dd, o).mute; }); }, "Mute: this output plays nothing (and isn't in the exported MIDI)");
            hit(so, [this, o] { proc.edit("Solo", [o] (Doc& dd) { outputAt(dd, o).solo = !outputAt(dd, o).solo; }); }, "Solo: only soloed outputs play");
            y += 80;
        }
        // 1.70: three tabs: Instrument, Articulations, Playing. Every option stays; each tab shows its own part
        bool hidden = false; size_t hitMark = 0;
        auto showIf = [&] (bool on) {
            if (on == !hidden) return;
            if (!on) { g.saveState(); g.reduceClipRegion(juce::Rectangle<int>()); hidden = true; hitMark = hits.size(); }
            else { g.restoreState(); hidden = false; hits.resize(hitMark); }
        };
        {
            auto seg = juce::Rectangle<float>(L, y, PW, 34); track(g, seg, 8);
            static const char* tn[3] = {"Instrument", "Articulations", "Playing"};
            for (int i = 0; i < 3; ++i) {
                auto r = juce::Rectangle<float>(seg.getX() + 4 + i * (PW - 8) / 3, seg.getY() + 4, (PW - 8) / 3 - 2, 26);
                chip(g, r, tn[i], bsTab == i ? ChipStyle::On : ChipStyle::Ghost, isHover(r), 6, 7.5f);
                hit(r, [this, i] { bsTab = i; repaint(); });
            }
            y += 46;
        }
        const float topY = y;
        bool reached = false;
        showIf(bsTab == 0);
        auto dropBox = [&] (juce::Rectangle<float> r, const juce::String& t, bool arrow, juce::Colour dotC = juce::Colours::transparentBlack) {   // 1.70: a drop-down as the mockup
            g.setColour(juce::Colours::black.withAlpha(0.25f)); g.fillRoundedRectangle(r, 7);
            g.setColour(juce::Colour(0xffFAD9BB).withAlpha(isHover(r) && arrow ? 0.28f : 0.14f)); g.drawRoundedRectangle(r.reduced(0.5f), 7, 1);
            float tx = r.getX() + 13;
            if (!dotC.isTransparent()) { g.setColour(dotC); g.fillEllipse(tx, r.getCentreY() - 3, 6, 6); tx += 14; }
            g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f)); tDrawText(g, t, juce::Rectangle<float>(tx, r.getY(), r.getRight() - 30 - tx, r.getHeight()), juce::Justification::centredLeft, true);
            if (arrow) { g.setColour(juce::Colour(0xff8C7E72)); tDrawText(g, U8("\xe2\x96\xbe"), juce::Rectangle<float>(r.getRight() - 25, r.getY(), 12, r.getHeight()), juce::Justification::centred); }
        };
        {   // 1.5: the instrument inside Batuta (your sample libraries)
            auto& hr = proc.hostRack;
            const bool hosted = hr.has(o);
            sectionTitle(g, "Instrument", {L, y, 200, 15}); y += 23;
            auto ir = juce::Rectangle<float>(L, y, PW, 69);
            const juce::String pr = hr.problem(o);
            if (!hosted) {   // a dashed box: load one
                juce::Path box; box.addRoundedRectangle(ir.reduced(0.5f), 9);
                juce::Path dashed; const float dl[] = {4, 3}; juce::PathStrokeType(1.0f).createDashedStroke(dashed, box, dl, 2);
                if (isHover(ir)) { g.setColour(juce::Colours::white.withAlpha(0.03f)); g.fillRoundedRectangle(ir, 9); }
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.25f)); g.fillPath(dashed);
                g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, "Load an instrument", juce::Rectangle<float>(ir.getX() + 15, ir.getY() + 19, ir.getWidth() - 30, 15), juce::Justification::centred);
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, U8("Kontakt, BBC SO, Spitfire, Vienna\xe2\x80\xa6 it plays inside Batuta"), juce::Rectangle<float>(ir.getX() + 15, ir.getY() + 37, ir.getWidth() - 30, 13), juce::Justification::centred, true);
                hit(ir, [this, o, ir] { instrumentMenu(o, ir); }, "Play this output on an instrument inside Batuta (your sample libraries)");
            } else {
                g.setColour(juce::Colours::black.withAlpha(0.25f)); g.fillRoundedRectangle(ir, 9);
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.14f)); g.drawRoundedRectangle(ir.reduced(0.5f), 9, 1);
                const float bw = hr.loaded(o) ? 132.0f : 70.0f;
                g.setColour(text); g.setFont(ui(12.0f, Weight::Semibold)); tDrawText(g, hr.name(o) + U8(" \xe2\x96\xbe"), juce::Rectangle<float>(ir.getX() + 15, ir.getY() + 17, ir.getWidth() - 30 - bw, 15), juce::Justification::centredLeft, true);
                g.setColour(pr.isNotEmpty() ? juce::Colour(0xffE8B66B) : juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f));
                tDrawText(g, pr.isNotEmpty() ? pr : juce::String("Plays inside Batuta. Click to change it"), juce::Rectangle<float>(ir.getX() + 15, ir.getY() + 36, ir.getWidth() - 30 - bw, 13), juce::Justification::centredLeft, true);
                hit(ir.withTrimmedRight(bw + 8), [this, o, ir] { instrumentMenu(o, ir); }, "Play this output on an instrument inside Batuta (your sample libraries)");
                float bx = ir.getRight() - 12;
                if (hr.loaded(o)) {
                    auto orr = juce::Rectangle<float>(bx - 56, ir.getCentreY() - 14, 56, 28); bx -= 62;
                    chip(g, orr, "Open", hr.windowOpen(o) ? ChipStyle::On : ChipStyle::Off, isHover(orr), 6, 7.0f);
                    hit(orr, [this, o] { proc.hostRack.showWindow(o, "Batuta: " + s8(outputLabel(proc.doc(), o)) + " " + s8(outputAt(proc.doc(), o).track)); }, "Its own window: choose the patch");
                }
                {   // which of Batuta's audio outputs it comes out of (for mixing)
                    const int mx = out.mix;
                    auto mr = juce::Rectangle<float>(bx - 64, ir.getCentreY() - 14, 64, 28);
                    const bool on = proc.mixOutOn(mx);
                    chip(g, mr, BatutaProcessor::mixOutName(mx) + U8(" \xe2\x96\xbe"), mx == 0 || on ? ChipStyle::Off : ChipStyle::Amber, isHover(mr), 6, 7.0f);
                    hit(mr, [this, o, mr] { mixMenu(o, mr); }, mx == 0 || on ? juce::String("Which of Batuta's audio outputs it comes out of, for mixing it on its own in your DAW")
                                                                             : juce::String(U8("Output ") + BatutaProcessor::mixOutName(mx) + U8(" isn't on in your DAW yet: it comes out of 1-2 meanwhile. Turn on Batuta's extra outputs in your DAW (in Logic: insert it as Multi-Output, then + under its channel in the Mixer).")));
                }
            }
            y += 77;
        }
        if (isPerc || isVer) {   // 1.4: what Batuta does with it
            juce::String w;
            if (isPerc) {
                for (auto& pw : proc.arrangement().percWhy) if (pw.perc == out.perc && pw.section < (int) d.plan.sections.size()) { w << s8(d.plan.sections[(size_t) pw.section].name) << ": " << s8(pw.what) << U8(" \xc2\xb7 "); if (w.length() > 150) break; }
                if (w.isEmpty()) w = "Batuta hasn't written for it in this song: it picks a few percussion instruments per section, from how big the section is and where it goes.";
                else w = w.dropLastCharacters(3);
            } else w = U8("Plays ") + part(out.part).name + U8(" where the colour (Chamber, Transparent) or Sections \xe2\x80\xba Players chooses ") + juce::String(versionName(out.version)).toLowerCase() + U8("; the ensemble plays the rest.");
            bodyText(g, w, {L, y - 6, PW, 34}, 10.5f, dim);
            y += 34;
        }
        sectionTitle(g, "Your library", {L, y, 200, 15}); y += 23;
        const ArtMap* m = proc.map(out.mapId);
        auto mr = juce::Rectangle<float>(L, y, PW, 34);
        dropBox(mr, m ? s8(m->company) + U8(" \xc2\xb7 ") + s8(m->library) : juce::String("Plain notes (no switching)"), true);
        hit(mr, [this, o, mr] { mapMenu(o, mr); }, m ? s8(m->instrument) : juce::String("Your sample library: Batuta switches its articulations"));
        y += 49;
        juce::String plainNote;   // 1.70.5: why there is nothing to switch: on the Articulations tab (it ran under the buttons on Instrument)
        auto buttons = [&] {   // 1.4.3: on every map, plain notes and drums too
            showIf(true);
            if (bsTab != 0 && !reached) bodyText(g, bsTab == 1 ? (plainNote.isNotEmpty() ? plainNote : juce::String("This instrument plays plain notes: no articulations to switch. Pick its library in Instrument.")) : juce::String("Nothing to set here for this instrument."), {L, topY, PW, P.getBottom() - 34 - 12 - topY}, 12, muted);
            // 1.70: as the mockup: one button for copy, paste and profiles (and the rest of the map's tools), and Test it
            const float by0 = P.getBottom() - 34, bw = (PW - 8) / 2;
            auto b1 = juce::Rectangle<float>(L, by0, bw, 34), test = juce::Rectangle<float>(L + bw + 8, by0, bw, 34);
            chip(g, b1, U8("Copy \xc2\xb7 Paste \xc2\xb7 Profiles \xc2\xb7\xc2\xb7\xc2\xb7"), ChipStyle::Off, isHover(b1), 6, 7.5f);
            hit(b1, [this, o, b1, mine = m && m->mine, fam = juce::String(outGroupName(outputGroup(proc.doc(), o))).toLowerCase(), hasClip = clip.has] {
                juce::PopupMenu mm;
                mm.addItem(1, "Copy its articulations");
                mm.addItem(2, U8("Paste them to\xe2\x80\xa6"), hasClip);
                mm.addItem(3, "Apply to all " + fam + " (once)");
                mm.addSeparator();
                mm.addItem(4, mine ? U8("Rename the map\xe2\x80\xa6") : U8("Save the map as mine\xe2\x80\xa6"));
                mm.addItem(5, U8("Use this map on\xe2\x80\xa6"));
                mm.addItem(6, U8("Library profiles\xe2\x80\xa6"));
                mm.addItem(7, U8("Import a Logic articulation set or a Cubase expression map\xe2\x80\xa6"));
                menu(mm, b1, [this, o, b1] (int r) {
                    if (r == 1) copyMap(o);
                    else if (r == 2) pasteMenu(o);
                    else if (r == 3) applyToFamily(o);
                    else if (r == 4) saveOrRename(o);
                    else if (r == 5) useOnMenu(o, b1);
                    else if (r == 6) profileMenu(o, b1);
                    else if (r == 7) importSet();
                });
            }, "Copy and paste its articulations, the whole family at once, save the map as yours, library profiles, a Logic articulation set");
            chip(g, test, U8("\xe2\x96\xb6 Test it"), ChipStyle::On, isHover(test), 6, 7.5f);
            hit(test, [this, o] { juce::String msg; proc.testOutput(o, msg); ed.toast(msg, 6); }, "Plays a short phrase in each articulation on this output (the DAW stopped)");
        };

        if ((out.part == Tm || (isPerc && !percCatalog()[(size_t) out.perc].tuned)) && (m == nullptr || m->by != SwitchBy::Note)) { paintDrumNotes(g, o, L, y, PW); buttons(); return; }
        {   // 1.15: the library's own keys (a xylophone an octave up in one library, down in another): its octave, its lowest and highest key
            // 1.70: as the mockup: three boxes, a small name and the value
            sectionTitle(g, "Its keys", {L, y, 120, 15});
            if (out.rangeSet()) {
                auto rs = juce::Rectangle<float>(L + PW - 50, y - 3, 50, 20);
                chip(g, rs, "Reset", ChipStyle::Ghost, isHover(rs), 6, 7);
                hit(rs, [this, o] { proc.edit("Its keys", [o] (Doc& dd) { auto& x = outputAt(dd, o); x.octShift = 0; x.lowNote = x.highNote = -1; }); }, "Back to the instrument's own keys");
            }
            y += 23;
            const float bw = (PW - 12) / 3;
            auto keyBox = [&] (int i, const juce::String& nm, const juce::String& val, bool set, std::function<void(juce::Rectangle<float>)> f, const juce::String& tip) {
                auto r = juce::Rectangle<float>(L + i * (bw + 6), y, bw, 44);
                g.setColour(juce::Colours::black.withAlpha(isHover(r) ? 0.3f : 0.2f)); g.fillRoundedRectangle(r, 7);
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.12f)); g.drawRoundedRectangle(r.reduced(0.5f), 7, 1);
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f)); tDrawText(g, nm, juce::Rectangle<float>(r.getX() + 11, r.getY() + 8, r.getWidth() - 22, 11), juce::Justification::centredLeft);
                g.setColour(set ? juce::Colour(0xffE8B66B) : text); g.setFont(ui(12.0f)); tDrawText(g, val, juce::Rectangle<float>(r.getX() + 11, r.getY() + 21, r.getWidth() - 22, 15), juce::Justification::centredLeft, true);
                hit(r, [f, r] { f(r); }, tip);
            };
            const int lo0 = isPerc ? -1 : part(out.part).low, hi0 = isPerc ? -1 : part(out.part).high;
            keyBox(0, "Octave", out.octShift == 0 ? juce::String("as written") : (out.octShift > 0 ? "+" : "") + juce::String(out.octShift) + (std::abs(out.octShift) == 1 ? " octave" : " octaves"), out.octShift != 0, [this, o] (juce::Rectangle<float> r) {
                juce::PopupMenu mm; for (int k = -2; k <= 2; ++k) mm.addItem(10 + k, k == 0 ? juce::String("As written (no move)") : (k > 0 ? "+" : "") + juce::String(k) + (std::abs(k) == 1 ? " octave" : " octaves"), true, outputAt(proc.doc(), o).octShift == k);
                menu(mm, r, [this, o] (int res) { if (res > 0) proc.edit("Its keys", [o, res] (Doc& dd) { outputAt(dd, o).octShift = res - 10; }); });
            }, "Your library plays this instrument an octave higher or lower than written (some xylophones, celestas, glockenspiels, basses): Batuta moves every note");
            auto noteMenu = [this, o] (bool high, juce::Rectangle<float> r) {
                juce::PopupMenu mm; mm.addItem(1, high ? "As the instrument (no limit)" : "As the instrument (no limit)");
                for (int oct = 0; oct < 11; ++oct) { juce::PopupMenu sub; for (int k = 0; k < 12 && oct * 12 + k < 128; ++k) { const int n = oct * 12 + k; sub.addItem(1000 + n, noteNameLogic(n) + "  (" + juce::String(n) + ")", true, (high ? outputAt(proc.doc(), o).highNote : outputAt(proc.doc(), o).lowNote) == n); } mm.addSubMenu("Octave " + noteNameLogic(oct * 12), sub); }
                menu(mm, r, [this, o, high] (int res) {
                    if (res <= 0) return; const int v = res == 1 ? -1 : res - 1000;
                    proc.edit("Its keys", [o, high, v] (Doc& dd) { auto& x = outputAt(dd, o); if (high) x.highNote = v; else x.lowNote = v; });
                    const auto& x = outputAt(proc.doc(), o);
                    if (x.lowNote >= 0 && x.highNote >= 0 && x.highNote - x.lowNote < 11) ed.toast("Leave at least an octave between the lowest and the highest key: notes move by octaves into it.", 6);
                    else if (x.octShift == 0 && x.libOctaves() != 0) { const int k = x.libOctaves(); ed.toast(juce::String(U8("Your library has this instrument ")) + juce::String(std::abs(k)) + (std::abs(k) == 1 ? " octave " : " octaves ") + (k > 0 ? "higher" : "lower") + U8(" than its real notes: Batuta moves every note there. The music doesn't change."), 7); }   // 1.69.9
                });
            };
            keyBox(1, "Lowest", out.lowNote >= 0 ? noteNameLogic(out.lowNote) : lo0 >= 0 ? noteNameLogic(lo0) : juce::String("as the instrument"), out.lowNote >= 0, [noteMenu] (juce::Rectangle<float> r) { noteMenu(false, r); }, "The key your library puts this instrument's lowest note on: if it's an octave (or more) away from the real note, Batuta moves every note there (the same music, your library's keys)");
            keyBox(2, "Highest", out.highNote >= 0 ? noteNameLogic(out.highNote) : hi0 >= 0 ? noteNameLogic(hi0) : juce::String("as the instrument"), out.highNote >= 0, [noteMenu] (juce::Rectangle<float> r) { noteMenu(true, r); }, "The key your library puts this instrument's highest note on: if it's an octave (or more) away from the real note, Batuta moves every note there (the same music, your library's keys)");
            y += 63;
        }
        {   // what Batuta writes on it (a free slot: choose it)
            const bool free = out.part == Fr1 || out.part == Fr2;
            g.setColour(juce::Colour(0xffD9CDBF)); g.setFont(ui(12.0f)); tDrawText(g, free ? "This free slot plays" : "Plays", juce::Rectangle<float>(L, y, 200, 15), juce::Justification::centredLeft);
            y += 23;
            auto fr = juce::Rectangle<float>(L, y, PW, 34);
            const bool extra = o >= kParts;   // 1.70.5: a second track (small section, first chair, solo) or an extra percussion
            dropBox(fr, isPerc ? juce::String(percCatalog()[(size_t) out.perc].name) : juce::String(part(out.part).name) + (extra ? U8(" \xc2\xb7 ") + juce::String(versionName(out.version)).toLowerCase() : juce::String()), free || extra, pcol);
            if (free) hit(fr, [this, o, fr] { freeMenu(o, fr); }, "Choose the instrument: Batuta then writes for it");
            else if (extra) hit(fr, [this, o, fr] { extraMenu(o, fr); }, isPerc ? juce::String("This percussion: take it out (Batuta stops writing for it)") : juce::String("Which version this track plays, or take this track out"));   // (before 1.70.5 this menu could no longer be reached)
            else hit(fr, [] {}, "Batuta writes for this instrument on this output");
            y += 46;
        }
        if (m && m->phrase) {   // a phrase library
            bodyText(g, s8(m->note), {L, y + 4, PW, 54}, 11.5f, muted); y += 62;
            const juce::String names[2] = {"Low pattern key", "High pattern key"};
            for (int k = 0; k < 2; ++k) {
                auto row = juce::Rectangle<float>(L, y, PW, 27);
                g.setColour(juce::Colours::white.withAlpha(0.035f)); g.fillRoundedRectangle(row, 6);
                label(g, names[k], {row.getX() + 12, row.getY(), 160, 27}, 12, text);
                const int v = k == 0 ? m->patternLow : m->patternHigh;
                auto vr = juce::Rectangle<float>(row.getX() + 180, row.getY() + 4, 110, 19);
                g.setColour(juce::Colours::black.withAlpha(0.25f)); g.fillRoundedRectangle(vr, 5); g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.12f)); g.drawRoundedRectangle(vr.reduced(0.5f), 5, 1);
                g.setColour(juce::Colour(0xffE8B66B)); g.setFont(mono(9.5f)); tDrawText(g, v < 0 ? juce::String("none") : noteNameLogic(v) + "  (" + juce::String(v) + ")", vr, juce::Justification::centred);
                hit(vr, [this, o, k, vr] { patternKeyMenu(o, k, vr); }, "The pattern key Batuta holds with each chord");
                y += 30;
            }
            bodyText(g, s8(m->checked), {L, y + 4, PW, 30}, 9.5f, dim);
            buttons(); return;
        }
        if (isPiano(out.part) || out.maxVel > 0) {   // the loudest note it sends
            sectionTitle(g, "Loudest note", {L, y + 4, 200, 16});
            const int cur = out.maxVel > 0 ? out.maxVel : (isPiano(out.part) ? 100 : 127);
            float xx = L + 130;
            const float vw = (PW - 130 - 4 * 4) / 5;   // 1.70.5: the five inside the panel (before, the last one went past its edge)
            for (int v : {80, 90, 100, 110, 127}) {
                auto r = juce::Rectangle<float>(xx, y, vw, 24); xx += vw + 4;
                chip(g, r, juce::String(v), cur == v ? ChipStyle::Cyan : ChipStyle::Off, isHover(r), 7, 7.5f);
                hit(r, [this, o, v] { proc.edit("Loudest note", [o, v] (Doc& dd) { outputAt(dd, o).maxVel = v; }); }, "Velocities above about 3/4 of this are eased in, and nothing goes over it. Pianos sound harsh when hit too hard: 100 is a good start.");
            }
            y += 34;
        }
        if (isPiano(out.part) && (m == nullptr || m->by == SwitchBy::None)) {
            plainNote = "Batuta writes for the piano with two hands and sends the sustain pedal (CC64), lifting it at every chord change. Pianos play the keys as they are: no articulations to switch. Velocities are kept gentle (the loudest note, on Instrument).";
            buttons(); return;
        }
        if (m == nullptr || m->by == SwitchBy::None) {
            const bool tunedPerc = out.part == Ti || out.part == Gl || out.part == Hp || out.perc >= 0;
            if (m == nullptr && tunedPerc) { plainNote = U8("Plain notes: rolls are written as fast strokes. Your library has its own rolls, damped hits or other sounds? Choose Any library \xe2\x80\xba Key switches on Instrument and LEARN them."); buttons(); return; }
            plainNote = m == nullptr ? juce::String("Pick your library on Instrument. Batuta then chooses legato, staccato, spiccato and so on from the music, and switches your library before each change.")
                        : tunedPerc ? U8("This map plays plain notes (rolls are written as fast strokes). Your library has its own rolls, damped hits or harp effects? Choose Any library \xe2\x80\xba Key switches on Instrument and LEARN them.")
                                    : juce::String("This instrument plays plain notes: there's nothing to switch.");
            buttons(); return;
        }
        showIf(bsTab == 1); if (bsTab == 1) { y = topY; reached = true; }
        sectionTitle(g, "How it switches", {L, y, 300, 15}); y += 23;
        const char* by[4] = {"Key switch", "CC", "Program", "Channel"};
        auto pick = [&] (juce::Rectangle<float> r, const juce::String& t, bool on) {   // 1.70: as the mockup: picked amber, the others outlined
            g.setColour(on ? juce::Colour(0xffE8B66B).withAlpha(0.14f) : juce::Colours::white.withAlpha(isHover(r) ? 0.04f : 0.0f)); g.fillRoundedRectangle(r, 6);
            g.setColour(on ? juce::Colour(0xffE8B66B).withAlpha(0.6f) : juce::Colour(0xffFAD9BB).withAlpha(0.12f)); g.drawRoundedRectangle(r.reduced(0.5f), 6, 1);
            g.setColour(on ? text : juce::Colour(0xffB5A79A)); g.setFont(ui(12.0f)); tDrawText(g, t, r, juce::Justification::centred, true);
        };
        if (m->by == SwitchBy::Note) pick({L, y, PW, 28}, "A key for each articulation (drums)", true);
        else for (int i = 0; i < 4; ++i) {
            auto r = juce::Rectangle<float>(L + i * (PW + 4) / 4, y, (PW + 4) / 4 - 4, 28);
            pick(r, by[i], (int) m->by == i);
            hit(r, [this, o, i] { changeMap(o, [i] (ArtMap& mm) { if ((int) mm.by != i) { mm.by = (SwitchBy) i; } }); });
        }
        y += 33;
        if (m->by == SwitchBy::CC) {
            auto cr = juce::Rectangle<float>(L, y, 160, 24);
            chip(g, cr, "Controller CC" + juce::String(m->cc) + U8(" \xe2\x96\xbe"), ChipStyle::Off, isHover(cr), 6, 7.5f);
            hit(cr, [this, o, cr] { ccMenu(o, cr); });
            y += 30;
        }
        // the bottom: how it plays (phrasing, divisi) and the buttons, always visible; the list above scrolls
        const bool lineFam = fam0(out.part) == Family::Strings || fam0(out.part) == Family::Brass || fam0(out.part) == Family::Woodwind;
        const bool strings = out.part >= V1 && out.part <= Cb;
        const float bottomH = 44;   // 1.70: the two buttons (How it plays is in Playing)
        const bool hasNote = !m->note.empty() || !m->checked.empty();   // 1.24: the library's note on two lines (before: one, cut off)
        const float listTop = y + 17, listBottom = P.getBottom() - bottomH - (hasNote ? 58.0f : 46.0f);
        {   // 1.70: the columns' names
            g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f, Weight::Medium));
            tDrawText(g, "Articulation", juce::Rectangle<float>(L + 10, y, 160, 13), juce::Justification::centredLeft);
            tDrawText(g, "Sends", juce::Rectangle<float>(L + 171, y, 70, 13), juce::Justification::centredLeft);
            if (m->by != SwitchBy::Note) tDrawText(g, "Early", juce::Rectangle<float>(L + 241, y, 62, 13), juce::Justification::centredLeft);
            y += 17;
        }
        // which articulations this output's notes use
        int used[(size_t) Art::Count] = {};
        for (auto& n : proc.arrangement().parts[(size_t) out.part]) if (n.art != Art::Auto) used[(size_t) fallbackArt(*m, n.art)]++;
        const Family fam = part(out.part).family;
        std::vector<int> rows; for (int a = 0; a < (int) Art::Count; ++a) if (artFitsPart(out.part, (Art) a)) rows.push_back(a);   // 1.3.1: every one this instrument has
        if (lineFam && m->by != SwitchBy::Note) for (int w = 1; w <= 3; ++w) rows.push_back(1000 + w);   // 1.2: the library's controls (CC)
        int nArts = 0, nCtl = 0; for (int r : rows) (r > 1000 ? nCtl : nArts)++;
        const int fit = std::max(1, (int) ((listBottom - listTop - (nCtl > 0 ? 29.0f + nCtl * 26.0f : 0.0f) - 15) / 27));
        artScroll = juce::jlimit(0, std::max(0, nArts - fit), artScroll);
        artList = {L, listTop, PW, listBottom - listTop};
        bool ctlTitle = false;
        for (int k = 0; k < (int) rows.size(); ++k) {
            const int a = rows[(size_t) k];
            if (a < 1000 && (k < artScroll || k >= artScroll + fit)) continue;   // 1.70: the articulations scroll; the library's controls always show
            auto learnLink = [&] (juce::Rectangle<float> row, bool on) {   // 1.70: Learn, a quiet link at the right
                auto lr = juce::Rectangle<float>(row.getRight() - 54, row.getY(), 48, row.getHeight());
                g.setColour(on ? juce::Colour(0xffE8B66B) : isHover(lr) ? text : juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f));
                tDrawText(g, on ? "Listening" : "Learn", lr.withTrimmedRight(4), juce::Justification::centredRight);
                return lr;
            };
            if (a > 1000) {   // 1.2: a library control, by CC: Batuta sets it from the music
                if (!ctlTitle) { ctlTitle = true; y += 6; sectionTitle(g, "Library controls", {L, y, 300, 15}); y += 23; }   // 1.70: under their own title
                const int which = a - 1000;
                const int cc = which == 1 ? m->speedCC : which == 2 ? m->legatoCC : m->divisiCC;
                const bool listening = proc.learning() && learnCtl == which && proc.learnTarget() == o;
                auto row = juce::Rectangle<float>(L, y, PW, 26);
                if (which % 2 == 1) { g.setColour(juce::Colours::white.withAlpha(0.035f)); g.fillRoundedRectangle(row, 6); }
                if (listening) { g.setColour(juce::Colour(0xffE8B66B)); g.drawRoundedRectangle(row.reduced(0.5f), 6, 1.2f); }
                g.setColour(text); g.setFont(ui(12.0f)); tDrawText(g, ctlName(which), juce::Rectangle<float>(row.getX() + 10, row.getY(), 127, 26), juce::Justification::centredLeft, true);
                auto cr = juce::Rectangle<float>(row.getX() + 137, row.getY() + 4, 54, 19);
                if (listening) { g.setColour(juce::Colour(0xffE8B66B)); g.setFont(mono(9.5f)); tDrawText(g, U8("move it\xe2\x80\xa6"), cr, juce::Justification::centredLeft); }
                else if (cc < 0) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawText(g, "none", cr, juce::Justification::centredLeft); }
                else { g.setColour(juce::Colour(0xffE8B66B)); g.setFont(mono(9.5f)); tDrawText(g, "CC " + juce::String(cc), cr, juce::Justification::centredLeft); }
                hit(cr, [this, o, which, cr] { ctlMenu(o, which, cr); }, ctlTip(which));
                auto vr = juce::Rectangle<float>(row.getX() + 191, row.getY() + 4, row.getWidth() - 191 - 56, 19);
                if (which == 2 && legatoBySwitch(*m)) {   // 1.11: its own keys for sustain and legato: Batuta picks the key
                    g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f));
                    tDrawText(g, "own keys", vr, juce::Justification::centredLeft, true);
                    hits.push_back({vr, [] (const juce::MouseEvent&) {}, U8("Its own keys: chords \xe2\x86\x92 sustain, lines \xe2\x86\x92 legato. Batuta picks the key"), false});
                } else if (cc >= 0) {
                    g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(9.0f)); tDrawText(g, ctlValues(*m, which), vr, juce::Justification::centredLeft, true);
                    hit(vr, [this, o, which, vr] { valMenu(o, which, vr); }, "The values your library uses (and, for auto-divisi, when it's on)");
                }
                const auto lr = learnLink(row, listening);
                hit(lr, [this, o, which, listening] {
                    if (listening) { proc.stopLearn(); learnCtl = 0; return; }
                    learnCtl = which; proc.startLearn(o, Art::Legato);
                    ed.toast(U8("Select Batuta's track in your DAW and move the controller that changes ") + juce::String(ctlName(which)).toLowerCase() + U8(" in your library."), 8);
                }, "Move the controller on your keyboard: Batuta learns its CC number");
                y += 26;
                continue;
            }
            auto row = juce::Rectangle<float>(L, y, PW, 27);
            const bool learning = proc.learning() && proc.learnTarget() == o && proc.learnArticulation() == (Art) a;
            if ((k - artScroll) % 2 == 0) { g.setColour(juce::Colours::white.withAlpha(0.035f)); g.fillRoundedRectangle(row, 6); }
            if (learning) { g.setColour(juce::Colour(0xffE8B66B)); g.drawRoundedRectangle(row.reduced(0.5f), 6, 1.2f); }
            const int u = used[(size_t) a];
            g.setColour(text); g.setFont(ui(12.0f)); tDrawText(g, artLabel(out.part, (Art) a), juce::Rectangle<float>(row.getX() + 10, row.getY(), 158, 27), juce::Justification::centredLeft, true);
            if (u > 0) hit(juce::Rectangle<float>(row.getX() + 10, row.getY(), 150, 27), [] {}, juce::String(u) + (u == 1 ? " note plays it in this song" : " notes play it in this song"));
            const int v = m->value[(size_t) a];
            auto vr = juce::Rectangle<float>(row.getX() + 171, row.getY() + 4, 70, 19);
            const juce::String vt = learning ? U8("play it\xe2\x80\xa6") : v < 0 ? juce::String("not in it") : m->by == SwitchBy::KeySwitch || m->by == SwitchBy::Note ? noteNameLogic(v) + U8(" \xc2\xb7 ") + juce::String(v) : m->by == SwitchBy::CC ? "CC" + juce::String(m->cc) + " = " + juce::String(v) : m->by == SwitchBy::Program ? "program " + juce::String(v + 1) : "channel " + juce::String(v + 1);
            if (v < 0 && !learning) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); }
            else { g.setColour(juce::Colour(0xffE8B66B)); g.setFont(mono(9.5f)); }
            tDrawText(g, vt, vr, juce::Justification::centredLeft, true);
            hit(vr, [this, o, a, vr] { valueMenu(o, (Art) a, vr); }, "Click to choose, or use Learn");
            if (m->by != SwitchBy::Note) {   // sent early (ms) so it sounds on time
                auto er = juce::Rectangle<float>(row.getX() + 241, row.getY() + 4, 62, 19);
                const bool zones = a == (int) Art::Legato && !m->legatoZones.empty();
                const juce::String et = zones ? juce::String("by speed") : (m->earlyMs[(size_t) a] > 0 ? juce::String(m->earlyMs[(size_t) a]) + " ms" : juce::String("on time"));
                g.setColour(m->earlyMs[(size_t) a] > 0 || zones ? juce::Colour(0xffB5A79A) : juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f)); tDrawText(g, et, er, juce::Justification::centredLeft);
                hit(er, [this, o, a, er] { if (a == (int) Art::Legato) legatoMenu(o, er); else earlyMenu(o, (Art) a, er); }, "Sent this early so it sounds on time (the library's attack)");
            }
            const auto lr = learnLink(row, learning);
            hit(lr, [this, o, a, learning, pp = out.part] {
                if (learning) proc.stopLearn(); else { proc.startLearn(o, (Art) a); ed.toast(U8("Select Batuta's track in your DAW and press the key (or move the controller) that switches to ") + artLabel(pp, (Art) a).toLowerCase() + ".", 8); }
            }, "Press the key on your keyboard that switches your library to this articulation");
            y += 27;
            // 1.70: the articulations past the list say so (scroll for them)
            const bool lastArt = k + 1 >= (int) rows.size() || rows[(size_t) k + 1] > 1000 || k + 1 >= artScroll + fit;
            if (lastArt) {
                juce::StringArray more; int nMore = 0;
                for (int j = k + 1; j < (int) rows.size(); ++j) if (rows[(size_t) j] < 1000) { ++nMore; if (more.size() < 4) more.add(artLabel(out.part, (Art) rows[(size_t) j]).toLowerCase()); }
                if (nMore > 0) {
                    g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f));
                    tDrawText(g, "+ " + juce::String(nMore) + " more: " + more.joinIntoString(", ") + (nMore > more.size() ? U8("\xe2\x80\xa6") : juce::String()) + " (scroll)", juce::Rectangle<float>(L + 10, y, PW - 10, 15), juce::Justification::centredLeft, true);
                    y += 15;
                }
            }
        }
        y = listBottom + 4;
        y += 4;   // 1.70: overlap, legato velocity and shorts are in Playing
        if (hasNote) {
            // two lines; a longer note ends in "more", which shows all of it (never cut in the middle of a word)
            const juce::String full = s8(m->note) + (m->checked.empty() ? juce::String() : U8("  (") + s8(m->checked) + ")");
            const auto f = ui(10.5f);
            const auto nr = juce::Rectangle<float>(L, y - 4, PW, 26);
            juce::String shown = s8(m->note);
            bool more = false;
            auto fits = [&] (const juce::String& t) { juce::GlyphArrangement ga; ga.addFittedText(f, t, 0, 0, PW, 1000, juce::Justification::topLeft, 3, 1.0f);
                                                      int lines = 0; float lastY = -1; for (int i = 0; i < ga.getNumGlyphs(); ++i) { const float gy = ga.getGlyph(i).getBaselineY(); if (gy > lastY + 1) { ++lines; lastY = gy; } } return lines <= 2; };
            if (!fits(shown)) {
                more = true;
                juce::StringArray w; w.addTokens(shown, " ", "");
                while (w.size() > 1) { w.remove(w.size() - 1); if (fits(w.joinIntoString(" ") + U8("\xe2\x80\xa6 more"))) break; }
                shown = w.joinIntoString(" ").trimCharactersAtEnd(",;:") + U8("\xe2\x80\xa6 more");
            }
            juce::GlyphArrangement ga; ga.addFittedText(f, shown, nr.getX(), nr.getY(), nr.getWidth(), nr.getHeight(), juce::Justification::topLeft, 2, 1.0f);
            const int n = ga.getNumGlyphs();
            for (int i = 0; i < n; ++i) { g.setColour(more && i >= n - 4 ? juce::Colour(0xffE8B66B) : dim); ga.getGlyph(i).draw(g); }   // "more" in the link colour
            hit(nr, [this, full, more] { if (more) ed.toast(full, 12); }, full);
        }
        // 1.1: articulations by phrase; divisi strings (1.70: as the mockup: each with a title, a switch and a line saying what it does)
        showIf(bsTab == 2); if (bsTab == 2) reached = true;
        float yb = topY;
        auto note = [&] (const juce::String& t) { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(10.5f)); tDrawFittedText(g, t, juce::Rectangle<float>(L, yb, PW, 30).toNearestInt(), juce::Justification::topLeft, 2); };   // 1.70.1: two lines when it needs them
        if (lineFam) {
            sectionTitle(g, "Articulations change", {L, yb, 300, 15}); yb += 23;
            const bool ph = proc.doc().plan.byPhrase[(size_t) out.part];
            auto a1 = juce::Rectangle<float>(L, yb, (PW - 4) / 2, 28), a2 = juce::Rectangle<float>(L + (PW + 4) / 2, yb, (PW - 4) / 2, 28);
            pick(a1, "By phrase", ph); pick(a2, "Note by note", !ph);
            const int pp = out.part;
            hit(a1, [this, pp] { proc.edit("By phrase", [pp] (Doc& dd) { dd.plan.byPhrase[(size_t) pp] = true; }); }, "Legato across a slur, the same short bowing through a figure, accents on syncopations: fewer switches, more human");
            hit(a2, [this, pp] { proc.edit("Note by note", [pp] (Doc& dd) { dd.plan.byPhrase[(size_t) pp] = false; }); }, "Each note gets its own articulation from its length and loudness");
            yb += 35; note(ph ? "By phrase: one articulation for a whole phrase, the way a section plays." : "Note by note: each note gets its own, from its length and loudness.");
            yb += 42;
        }
        if (strings) {   // 1.2: who divides the chords: Batuta (off, a2, a3) or your library (its auto-divisi CC, whole chords on this track)
            sectionTitle(g, "Divisi", {L, yb, 300, 15}); yb += 23;
            const int dv = proc.doc().plan.divisi[(size_t) out.part];
            const char* nm[4] = {"Off", "a2", "a3", "Library"}; const int val[4] = {0, 2, 3, 1};
            for (int i = 0; i < 4; ++i) {
                auto r = juce::Rectangle<float>(L + i * (PW + 4) / 4, yb, (PW + 4) / 4 - 4, 28);
                pick(r, nm[i], dv == val[i]);
                const int pp = out.part, v2 = val[i];
                const bool hasCC = m->divisiCC >= 0;
                hit(r, [this, pp, v2, hasCC] {
                    if (v2 == 1 && !hasCC) { ed.toast(U8("First tell Batuta your library's auto-divisi CC: Articulations \xe2\x80\xba Library controls \xe2\x80\xba Auto-divisi \xe2\x80\xba Learn."), 7); return; }
                    proc.edit("Divisi", [pp, v2] (Doc& dd) { dd.plan.divisi[(size_t) pp] = v2; });
                }, i == 0 ? juce::String("Chords as Batuta voices them: one tone per section")
                 : i == 3 ? juce::String("Your library divides: this track gets the whole chord and Batuta turns your library's auto-divisi on (its CC) where it plays chords")
                          : "Batuta divides: at most " + juce::String(val[i]) + " notes at once on this patch, the rest go to the string sections that have room");
            }
            yb += 35;
            note(dv == 2 ? "a2: the section splits in two for chords (two notes)." : dv == 3 ? "a3: the section splits in three for chords (three notes)." : dv == 1 ? "Library: your library divides the chords (its auto-divisi)." : "Off: one note each; the chords go to the other sections.");
            yb += 42;
        }
        if (lineFam && !isPerc && !isVer) {   // 1.71.2: its second track inside Batuta ("Violin I 2"); the versions (a small section, the first chair, a soloist)
            // 1.71.3: side by side, one line under them (one under the other, the strings' panel ran past its bottom)
            const bool two = o < kParts;
            const float hw = two ? (PW - 8) / 2 : PW;
            const float xV = two ? L + hw + 8 : L;
            if (two) sectionTitle(g, "Second track", {L, yb, hw, 15});
            sectionTitle(g, "Versions", {xV, yb, hw, 15}); yb += 23;
            const juce::String nm = s8(out.track);
            int c = -1;
            if (two) {
                c = proc.secondTrackOf(o);
                const bool in = c >= 0 && proc.hostRack.has(batuta::kDupBase + c);
                auto sr = juce::Rectangle<float>(L, yb, hw, 34);
                dropBox(sr, c < 0 ? juce::String("Off") : in ? nm + U8(" 2 \xc2\xb7 ") + proc.hostRack.name(batuta::kDupBase + c) : nm + U8(" 2 \xc2\xb7 nothing loaded"), true);
                hit(sr, [this, sr, o] { secondTrackMenu(o, sr); }, "A second " + nm + " track, with the same instrument: it plays the tune where " + nm + " also plays the rhythm. Close-up edits each on its own");
            }
            juce::String vs; for (int v = 1; v < kVersions; ++v) if (versionOutput(d, out.part, v) >= 0) vs << (vs.isEmpty() ? "" : ", ") << versionName(v);
            auto vr = juce::Rectangle<float>(xV, yb, hw, 34);
            dropBox(vr, vs.isEmpty() ? juce::String("Off") : vs, true);
            hit(vr, [this, vr] { addMenu(vr); }, "Add a small section, the first chair or a soloist of this instrument: its own instrument inside Batuta and its own track in Drag MIDI and Export MIDI");
            yb += 41;
            note(!two ? juce::String("Another ") + part(out.part).name + " output: a small section, the first chair or a soloist."
                 : c >= 0 ? nm + " 2 plays the tune, " + nm + U8(" the rhythm (each its own fader in the Console; the same pan, mute and solo; Close-up edits each). Versions: a small section, the first chair or a soloist.")
                          : "Second track: a copy that plays the tune where " + nm + " also has the rhythm. Versions: a small section, the first chair or a soloist.");
            yb += 38;
        }
        if (m->by != SwitchBy::Note && artFits(fam, Art::Legato)) {   // legato and dynamics
            sectionTitle(g, "How it plays them", {L, yb, 300, 15}); yb += 23;
            const float bw = (PW - 12) / 3;
            auto box = [&] (int i, const juce::String& nm, const juce::String& val) {
                auto r = juce::Rectangle<float>(L + i * (bw + 6), yb, bw, 44);
                g.setColour(juce::Colours::black.withAlpha(isHover(r) ? 0.3f : 0.2f)); g.fillRoundedRectangle(r, 7);
                g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.12f)); g.drawRoundedRectangle(r.reduced(0.5f), 7, 1);
                g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(9.0f)); tDrawText(g, nm, juce::Rectangle<float>(r.getX() + 11, r.getY() + 8, r.getWidth() - 22, 11), juce::Justification::centredLeft);
                g.setColour(text); g.setFont(ui(12.0f)); tDrawText(g, val, juce::Rectangle<float>(r.getX() + 11, r.getY() + 21, r.getWidth() - 22, 15), juce::Justification::centredLeft, true);
                return r;
            };
            const auto ov = box(0, "Overlap", juce::String(m->overlapMs) + " ms");
            const auto lv = box(1, "Legato velocity", m->legatoVelFromSketch ? "from sketch" : "from curve");
            const auto sv = box(2, "Shorts by", m->shortsByVelocity ? "velocity" : "CC1");
            hit(ov, [this, o, ov] { overlapMenu(o, ov); }, "Legato notes overlap this much so the library hears the connection");
            hit(lv, [this, o] { changeMap(o, [] (ArtMap& mm) { mm.legatoVelFromSketch = !mm.legatoVelFromSketch; }); }, "Legato notes keep your sketch's velocity (many libraries pick legato speed or portamento from it), or follow the curve. Click to switch");
            hit(sv, [this, o] { changeMap(o, [] (ArtMap& mm) { mm.shortsByVelocity = !mm.shortsByVelocity; }); }, "Short notes get their loudness from velocity (most libraries), or from the mod wheel (CC1). Click to switch");
        }
        buttons();
    }

    static Family fam0(int p) { return part(p).family; }
    // 1.24: a long name loses what's in brackets when it doesn't fit ("Hollywood Orchestra (Opus and Diamond)": the whole name is in the panel)
    static juce::String noBrackets(const juce::String& t, float w, float size) {
        if (textWidth(ui(size), t) <= w || !t.contains(" (")) return t;
        return t.upToFirstOccurrenceOf(" (", false, false) + t.fromLastOccurrenceOf(")", false, false);
    }
    // ---- 1.2: the library's controls (1 legato speed, 2 legato on/off, 3 auto-divisi)
    int learnCtl = 0;
    int bsTab = 0;   // 1.70: the panel's tab (0 Instrument, 1 Articulations, 2 Playing)
    void auditSet(const char* k, int v) override { if (juce::String(k) == "bstab") bsTab = v; }
    static const char* ctlName(int w) { return w == 1 ? "Legato speed" : w == 2 ? "Legato on/off" : "Auto-divisi"; }
    static juce::String ctlTip(int w) {
        return w == 1 ? juce::String("The CC your library uses for legato speed: Batuta makes it fast in quick runs and slow in long lines")
             : w == 2 ? juce::String("For libraries with one key switch for sustain and legato: Batuta turns legato on for your lines, off for chords. Libraries with their own key for each: Batuta picks the key instead")
                      : juce::String("Your library's auto-divisi switch: Batuta turns it on where the track plays chords, off for lines (or always on or off)");
    }
    static juce::String ctlValues(const ArtMap& m, int w) {
        if (w == 1) return "slow " + juce::String(m.speedSlow) + U8(" → fast ") + juce::String(m.speedFast);
        if (w == 2) return "off " + juce::String(m.legatoOff) + U8(" · on ") + juce::String(m.legatoOn);
        return juce::String(m.divisiMode == 0 ? "chords on" : m.divisiMode == 1 ? "always on" : "always off") + U8(" · ") + juce::String(m.divisiOff) + "/" + juce::String(m.divisiOn);
    }
    void setCtl(int o, int w, int cc) {
        changeMap(o, [w, cc] (ArtMap& m) { (w == 1 ? m.speedCC : w == 2 ? m.legatoCC : m.divisiCC) = cc; });
        if (w == 3) {   // 1.2: the auto-divisi CC learned: this track lets your library divide (Divisi: Library); removed: Batuta again
            const int pp = outputAt(proc.doc(), o).part;
            proc.edit("Auto-divisi", [pp, cc] (Doc& dd) { if (cc >= 0) dd.plan.divisi[(size_t) pp] = 1; else if (dd.plan.divisi[(size_t) pp] == 1) dd.plan.divisi[(size_t) pp] = 0; });
        }
    }
    void ctlMenu(int o, int w, juce::Rectangle<float> r) {
        juce::PopupMenu m;
        m.addSectionHeader(ctlName(w));
        m.addItem(1, "Not in this library");
        m.addItem(2, U8("Learn it from your controller…"));
        juce::PopupMenu all;
        for (int b = 0; b < 128; b += 16) { juce::PopupMenu sub; for (int c = b; c < b + 16; ++c) sub.addItem(100 + c, "CC" + juce::String(c)); all.addSubMenu("CC" + juce::String(b) + U8("–") + juce::String(b + 15), sub); }
        m.addSubMenu("Controller", all);
        menu(m, r, [this, o, w] (int res) {
            if (res == 1) setCtl(o, w, -1);
            else if (res == 2) { learnCtl = w; proc.startLearn(o, Art::Legato); ed.toast(U8("Move the controller that changes ") + juce::String(ctlName(w)).toLowerCase() + " in your library.", 8); }
            else if (res >= 100) setCtl(o, w, res - 100);
        });
    }
    void valMenu(int o, int w, juce::Rectangle<float> r) {
        juce::PopupMenu m;
        if (w == 1) {
            m.addSectionHeader("Legato speed values");
            m.addItem(1, U8("Slow 0 → fast 127"));
            m.addItem(2, U8("Slow 127 → fast 0 (reversed)"));
            m.addItem(3, U8("Slow 32 → fast 96 (gentler)"));
            m.addItem(4, U8("Slow 0 → fast 64"));
        } else {
            m.addSectionHeader(w == 2 ? "Legato values" : "Auto-divisi values");
            m.addItem(1, U8("Off 0 · on 127"));
            m.addItem(2, U8("Off 127 · on 0 (reversed)"));
            m.addItem(3, U8("Off 0 · on 64"));
            m.addItem(4, U8("Off 63 · on 64"));
            if (w == 3) {
                m.addSectionHeader("When");
                m.addItem(10, "Batuta decides: on for chords, off for lines");
                m.addItem(11, "Always on");
                m.addItem(12, "Always off");
            }
        }
        menu(m, r, [this, o, w] (int res) {
            if (res <= 0) return;
            changeMap(o, [w, res] (ArtMap& mm) {
                if (res >= 10) { mm.divisiMode = res - 10; return; }
                const int lo[5] = {0, 0, 127, 32, 0}, hi[5] = {0, 127, 0, 96, 64};
                const int off[5] = {0, 0, 127, 0, 63}, on[5] = {0, 127, 0, 64, 64};
                if (w == 1) { mm.speedSlow = lo[res]; mm.speedFast = hi[res]; }
                else if (w == 2) { mm.legatoOff = off[res]; mm.legatoOn = on[res]; }
                else { mm.divisiOff = off[res]; mm.divisiOn = on[res]; }
            });
        });
    }
    juce::Rectangle<float> artList;
    int artScroll = 0; float artWheel = 0;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
        if (outList.contains(e.position)) {   // 1.4: the list of outputs scrolls
            listWheel += w.deltaY;
            while (listWheel > 0.12f) { listScroll = std::max(0, listScroll - 1); listWheel -= 0.12f; }
            while (listWheel < -0.12f) { ++listScroll; listWheel += 0.12f; }
            repaint(); return;
        }
        if (!artList.contains(e.position)) return;
        artWheel += w.deltaY;
        while (artWheel > 0.15f) { artScroll = std::max(0, artScroll - 1); artWheel -= 0.15f; }
        while (artWheel < -0.15f) { ++artScroll; artWheel += 0.15f; }
        repaint();
    }
    // ---- library profiles: a library set up once (map, timing, calibration), for every project; files to share
    static juce::File profilesFolder() { return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Library Profiles"); }
    void profileMenu(int o, juce::Rectangle<float> where) {
        const auto& out = outputAt(proc.doc(), o);
        const ArtMap* m = proc.map(out.mapId);
        juce::PopupMenu menuP;
        menuP.addItem(1, U8("Save this library as a profile\xe2\x80\xa6"), m != nullptr);
        juce::PopupMenu load;
        auto files = profilesFolder().findChildFiles(juce::File::findFiles, false, "*.batutaprofile");
        files.sort();
        for (int i = 0; i < files.size(); ++i) load.addItem(100 + i, files[i].getFileNameWithoutExtension());
        if (files.isEmpty()) load.addItem(99, "(none saved yet)", false);
        menuP.addSubMenu("Use a profile on this track", load);
        juce::PopupMenu delP;   // 1.14
        for (int i = 0; i < files.size(); ++i) delP.addItem(300 + i, files[i].getFileNameWithoutExtension());
        menuP.addSubMenu("Delete a profile", delP, !files.isEmpty());
        menuP.addSeparator();
        menuP.addItem(2, U8("Import a profile file\xe2\x80\xa6 (from a friend)"));
        menuP.addItem(3, "Show the profiles folder");
        menu(menuP, where, [this, o, files] (int r) {
            if (r == 1) saveProfile(o);
            if (r >= 300 && r - 300 < files.size()) { const auto f = files[r - 300]; ed.deleteOrKeep(f.getFileNameWithoutExtension(), "this library profile", [this, f] { if (!f.moveToTrash()) f.deleteFile(); ed.toast(U8("Deleted the profile ") + f.getFileNameWithoutExtension() + U8(" (it's in the Trash)."), 5); }); return; }
            if (r >= 100 && r - 100 < files.size()) loadProfile(o, files[r - 100]);
            if (r == 2) importProfile(o);
            if (r == 3) { profilesFolder().createDirectory(); if (!audit::on) profilesFolder().revealToUser(); }
        });
    }
    void saveProfile(int o) {
        const auto& out = outputAt(proc.doc(), o);
        const ArtMap* m = proc.map(out.mapId);
        if (!m) return;
        const ArtMap mm = *m; const Output o0 = out;
        const auto oo = [&] { struct R { bool timingSet; int timingMs; bool calSet; int ccLow, ccHigh; float trim; int index; } r {o0.timingSet, o0.timingMs, o0.calSet, o0.ccLow, o0.ccHigh, o0.trim, o}; return r; }();
        ed.askText("Profile name", s8(mm.company == "Your maps" ? mm.library : mm.company + " " + mm.library) + " " + s8(mm.instrument), [this, mm, oo] (const juce::String& t) {
            juce::XmlElement x("BatutaProfile");
            x.setAttribute("name", t); x.setAttribute("version", "1.3");
            x.setAttribute("timingSet", oo.timingSet); x.setAttribute("timingMs", oo.timingMs);
            x.setAttribute("calSet", oo.calSet); x.setAttribute("ccLow", oo.ccLow); x.setAttribute("ccHigh", oo.ccHigh); x.setAttribute("trim", oo.trim);
            x.addChildElement(state::mapToXml(mm).release());
            // 1.11: the instrument inside Batuta too (its plug-in and patch): the profile loads it
            if (auto hx = proc.hostRack.toXml()) for (auto* h : hx->getChildIterator()) if (h->getIntAttribute("output", -1) == oo.index) { x.addChildElement(new juce::XmlElement(*h)); break; }
            profilesFolder().createDirectory();
            auto f = profilesFolder().getChildFile(juce::File::createLegalFileName(t) + ".batutaprofile");
            auto xs = std::make_shared<juce::XmlElement>(x);
            auto write = [this, f, xs, t] {
                xs->writeTo(f);
                ed.toast(U8("Saved the profile ") + t + U8(" (Music \xe2\x80\xba Batuta \xe2\x80\xba Library Profiles). Send the file to a friend, or use it in any project: Profiles \xe2\x96\xbe."), 8);
            };
            if (f.existsAsFile()) ed.replaceOrCancel(t, "a library profile", write); else write();   // 1.14
        });
    }
    void loadProfile(int o, const juce::File& f) {
        auto x = juce::XmlDocument::parse(f);
        if (!x || !x->hasTagName("BatutaProfile")) { ed.toast("That file isn't a Batuta library profile."); return; }
        auto* mx = x->getChildByName("BatutaMap");
        if (!mx) mx = x->getChildElement(0);
        if (!mx) return;
        ArtMap m = state::mapFromXml(*mx);
        // the map becomes one of yours (once), then this track uses it with the profile's timing and calibration
        std::string id;
        for (auto& e : proc.maps()) if (e.mine && e.library == m.library && e.instrument == m.instrument) { id = e.id; break; }
        if (id.empty()) id = proc.saveAsMine(m, juce::String(m.library));
        const bool ts = x->getBoolAttribute("timingSet"), cs = x->getBoolAttribute("calSet");
        const int tms = x->getIntAttribute("timingMs"), lo = x->getIntAttribute("ccLow", 0), hi = x->getIntAttribute("ccHigh", 127);
        const float tr = (float) x->getDoubleAttribute("trim");
        proc.edit("Library profile", [o, id, ts, cs, tms, lo, hi, tr] (Doc& d) {
            auto& out = outputAt(d, o);
            out.mapId = id;
            out.timingSet = ts; out.timingMs = tms; out.calSet = cs; out.ccLow = lo; out.ccHigh = hi; out.trim = tr;
        });
        // 1.11: a profile that holds an instrument loads it inside Batuta, with its patch
        if (auto* hx = x->getChildByName("Instrument")) {
            juce::PluginDescription pd; auto* dx = hx->getChildByName("PLUGIN");
            if (dx != nullptr && pd.loadFromXml(*dx)) {
                proc.hostRack.load(o, pd, [this, o] (bool ok, const juce::String& err) { proc.hostRack.markShared(proc.channel()); if (!ok) ed.toast("Its instrument didn't open: " + err, 8); repaint(); }, hx->getStringAttribute("state"));
                ed.toast(U8("Profile ") + x->getStringAttribute("name") + U8(": its instrument opens inside Batuta, with its patch and map. Cmd+Z undoes the map."), 7);
                return;
            }
        }
        ed.toast(U8("Profile ") + x->getStringAttribute("name") + U8(" on this track only. Cmd+Z to undo."), 6);
    }
    void importProfile(int o) {
        chooser = std::make_unique<juce::FileChooser>("A Batuta library profile", juce::File::getSpecialLocation(juce::File::userDesktopDirectory), "*.batutaprofile");
        if (!audit::on) chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, o] (const juce::FileChooser& fc) {
            const auto f = fc.getResult();
            if (!f.existsAsFile()) return;
            profilesFolder().createDirectory();
            auto dst = profilesFolder().getChildFile(f.getFileName());
            f.copyFileTo(dst);
            loadProfile(o, dst);
        });
    }

    // 1.71.2: an instrument's second track inside Batuta
    void secondTrackMenu(int o, juce::Rectangle<float> where) {
        const int c = proc.secondTrackOf(o);
        const bool in = c >= 0 && proc.hostRack.has(batuta::kDupBase + c);
        const juce::String nm = s8(outputAt(proc.doc(), o).track);
        juce::PopupMenu m;
        if (c < 0) m.addItem(1, "Make " + nm + U8(" 2 (the same instrument and patch)"), proc.hostRack.loaded(o));
        else {
            if (!in) m.addItem(1, "Load it (the same instrument and patch as " + nm + ")", proc.hostRack.loaded(o));
            m.addItem(2, U8("Open its instrument (choose another patch)\xe2\x80\xa6"), in && proc.hostRack.loaded(batuta::kDupBase + c));
            m.addItem(3, "Remove " + nm + " 2 (" + nm + " plays both parts again)");
        }
        if (!proc.hostRack.loaded(o)) m.addItem(-1, "Load an instrument for " + nm + " first: the second track copies it", false);
        menu(m, where, [this, o, c, nm] (int r) {
            if (r == 1) { juce::String msg; proc.makeSecondTrack(o, msg); ed.toast(msg, 9); }
            if (r == 2 && c >= 0) proc.hostRack.showWindow(batuta::kDupBase + c, "Batuta: " + nm + " 2");
            if (r == 3 && c >= 0) { proc.removeSecondTrack(c); ed.toast(nm + U8(" 2 is removed: ") + nm + U8(" plays both parts again. Cmd+Z brings the track back (load its instrument again)."), 7); }
            repaint();
        });
    }
    void paintDrumNotes(juce::Graphics& g, int o, float L, float y, float PW) {
        const auto& out = outputAt(proc.doc(), o);
        const int p = out.part;
        const bool isPerc = out.perc >= 0;
        sectionTitle(g, U8("Notes it plays \xc2\xb7 your kit"), {L, y, 300, 16}); y += 22;
        static const char* names[5][3] = {{"Kick", "Kick 2", "Kick (soft)"}, {"Snare", "Snare 2", "Rim / side stick"}, {"Crash", "Crash 2", "Ride"}, {"Low tom", "Mid tom", "High tom"}, {"Normal", "The other sound", "Roll / effect"}};
        const int which = isPerc ? 4 : p == Bd ? 0 : p == Sn ? 1 : p == Cy ? 2 : 3;
        const std::array<int, 3> gm = isPerc ? percCatalog()[(size_t) out.perc].keys : part(p).hits;
        int used[3] = {};
        if (isPerc) { if ((size_t) out.perc < proc.arrangement().perc.size()) for (auto& n : proc.arrangement().perc[(size_t) out.perc]) for (int k = 0; k < 3; ++k) if (n.pitch == (out.drumNotes[(size_t) k] >= 0 ? out.drumNotes[(size_t) k] : gm[(size_t) k])) { used[k]++; break; } }
        else for (auto& n : proc.arrangement().parts[(size_t) p]) for (int k = 0; k < 3; ++k) if (n.pitch == part(p).hits[(size_t) k]) { used[k]++; break; }
        for (int k = 0; k < 3; ++k) {
            if (k > 0 && gm[(size_t) k] == gm[0] && out.drumNotes[(size_t) k] < 0) continue;
            auto row = juce::Rectangle<float>(L, y, PW, 29);
            g.setColour(juce::Colours::white.withAlpha(0.035f)); g.fillRoundedRectangle(row, 6);
            label(g, names[which][k], {row.getX() + 12, row.getY(), 120, 29}, 12.5f, text);
            const int v = out.drumNotes[(size_t) k] >= 0 ? out.drumNotes[(size_t) k] : gm[(size_t) k];
            auto vr = juce::Rectangle<float>(row.getX() + 136, row.getY() + 5, 92, 19);
            g.setColour(juce::Colours::black.withAlpha(0.25f)); g.fillRoundedRectangle(vr, 5); g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.12f)); g.drawRoundedRectangle(vr.reduced(0.5f), 5, 1);
            g.setColour(juce::Colour(0xffE8B66B)); g.setFont(mono(9.5f)); tDrawText(g, noteNameLogic(v) + "  (" + juce::String(v) + ")", vr, juce::Justification::centred);
            hit(vr, [this, o, k, vr] { drumMenu(o, k, vr); }, "The note your drum library plays this on");
            label(g, used[k] > 0 ? juce::String(used[k]) + " notes" : juce::String(), {row.getX() + 240, row.getY(), 90, 29}, 10.5f, dim);
            if (out.drumNotes[(size_t) k] >= 0) label(g, "yours", {row.getRight() - 60, row.getY(), 50, 29}, 10, juce::Colour(0xff7FE6FF), juce::Justification::centredRight);
            y += 32;
        }
        bodyText(g, isPerc ? juce::String("Batuta plays General MIDI keys where there is one. Many libraries put each instrument on its own keys: choose yours here (or pick a map above).")
                           : juce::String("Batuta writes General MIDI drum notes (kick C1, snare D1, crash C#2, toms A1 / B1 / D2). If your library uses other keys, choose them here."), {L, y + 6, PW, 60}, 10.5f, dim);
    }

    void mouseDown(const juce::MouseEvent& e) override {
        mouse = e.position; dragOut = -1; dragStarted = false;
        for (auto& [r, o] : downloads) if (r.contains(e.position)) { dragOut = o; return; }
        View::mouseDown(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (dragOut < 0 || dragStarted || e.getDistanceFromDragStart() < 6) return;
        dragStarted = true;
        auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(juce::File::createLegalFileName(s8(outputAt(proc.doc(), dragOut).track)) + ".mid");
        if (proc.exportMidi(f, dragOut) == juce::File()) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; }   // 1.84.1
        if (!audit::on) juce::DragAndDropContainer::performExternalDragDropOfFiles({f.getFullPathName()}, false, this);
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if (dragOut >= 0 && !dragStarted && e.getDistanceFromDragStart() < 6) {
            auto f = exportFolder().getNonexistentChildFile(songName() + " - " + juce::File::createLegalFileName(s8(outputAt(proc.doc(), dragOut).track)), ".mid");
            if (proc.exportMidi(f, dragOut) == juce::File()) ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); else
            ed.toast("Saved " + f.getFileName() + U8(" in Music \xe2\x80\xba Batuta. Or drag \xe2\xac\x87 MIDI straight into your DAW."), 6);
        }
        dragOut = -1; dragStarted = false;
    }

private:
    std::vector<std::pair<juce::Rectangle<float>, int>> downloads;
    int dragOut = -1; bool dragStarted = false;
    juce::File exportFolder() const { auto d = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta"); d.createDirectory(); return d; }
    juce::String songName() const { return juce::File::createLegalFileName(s8(proc.doc().song.title)); }
    void exportMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addSectionHeader(proc.doc().plan.exportSwitches ? "Export the final MIDI (with the articulation changes)" : "Export the final MIDI (clean: no articulation changes)");
        m.addItem(1, "All outputs: one file, a track each");
        m.addItem(2, "Each output as its own file");
        m.addItem(3, "Only " + s8(outputAt(proc.doc(), ed.selectedOutput).track));
        m.addItem(4, ed.hasSelection() ? U8("Only the bars you picked (") + juce::String(ed.selFrom + 1) + U8("\xe2\x80\x93") + juce::String(ed.selTo) + ")" : juce::String("Only the bars you picked (pick bars in Sketch or Sections first)"), ed.hasSelection());
        m.addSeparator();
        m.addItem(9, "Include the articulation changes (key switches, CC, program)", true, proc.doc().plan.exportSwitches);
        menu(m, where, [this] (int r) {
            if (r == 9) { proc.edit("Export articulations", [] (Doc& d) { d.plan.exportSwitches = !d.plan.exportSwitches; }); ed.toast(proc.doc().plan.exportSwitches ? U8("Exported MIDI now carries the key switches and articulation changes, so it plays right on your library.") : U8("Exported MIDI is clean: notes and dynamics only."), 6); return; }
            const auto& s = proc.doc().song;
            const double from = ed.hasSelection() ? s.barStart(ed.selFrom) : 0, to = ed.hasSelection() ? s.barStart(ed.selTo) : -1;
            if (r == 1) { auto f = exportFolder().getNonexistentChildFile(songName() + " - Batuta", ".mid"); if (proc.exportMidi(f) == juce::File()) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; } if (!audit::on) f.revealToUser(); ed.toast("Saved " + f.getFileName() + U8(" in Music \xe2\x80\xba Batuta: a track per output."), 6); }
            if (r == 2) { auto dir = exportFolder().getNonexistentChildFile(songName() + " - Batuta tracks", ""); const int n = proc.exportEach(dir); if (!audit::on) dir.revealToUser(); ed.toast(juce::String(n) + " files in Music " + U8("\xe2\x80\xba Batuta \xe2\x80\xba ") + dir.getFileName(), 6); }
            if (r == 3) { const int o = ed.selectedOutput; auto f = exportFolder().getNonexistentChildFile(songName() + " - " + juce::File::createLegalFileName(s8(outputAt(proc.doc(), o).track)), ".mid"); if (proc.exportMidi(f, o) == juce::File()) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; } if (!audit::on) f.revealToUser(); ed.toast("Saved " + f.getFileName(), 5); }
            if (r == 4) { auto f = exportFolder().getNonexistentChildFile(songName() + " - bars " + juce::String(ed.selFrom + 1) + "-" + juce::String(ed.selTo), ".mid"); if (proc.exportMidi(f, -1, from, to) == juce::File()) { ed.toast(U8("Couldn't write the MIDI file (is the disk full, or the folder locked?). Nothing was saved."), 6); return; } if (!audit::on) f.revealToUser(); ed.toast("Saved " + f.getFileName(), 5); }
        });
    }
    std::array<float, batuta::kOutputs> level;
    std::array<uint32_t, batuta::kOutputs> seen {};
    std::set<int> folded, openParts;          // 1.4: families folded; instruments whose versions show
    int listScroll = 0; float listWheel = 0;
    juce::Rectangle<float> outList;
    struct Clip { bool has = false; std::string mapId; int from = -1; } clip;   // COPY: an output's articulation map
    std::unique_ptr<juce::FileChooser> chooser;

    // a map you change becomes your own copy first (the ready-made one stays as it is)
    // a change in an output's map changes that output only: when other tracks use the same map (a ready-made one, or
    // one of yours), this track gets its own copy first and the others keep theirs ("Use this map on" shares it on purpose)
    template <typename F> void changeMap(int o, F f) {
        const ArtMap* cur = proc.map(outputAt(proc.doc(), o).mapId);
        if (cur == nullptr) return;
        ArtMap m = *cur;
        const juce::String track = s8(outputAt(proc.doc(), o).track);
        const int others = proc.mapSharers(o);
        if (!m.mine || others > 0) {
            m = *proc.map(proc.ownMapFor(o));
            ed.toast(others > 0 ? U8("Only ") + track + U8(" changes: it has its own copy of the map now, the ") + juce::String(others) + U8(others == 1 ? " other track keeps its own." : " other tracks keep theirs.")
                                : U8("Saved as your own map for ") + track + U8(" (the ready-made one stays as it was)."), 5);
        }
        f(m);
        proc.updateMine(m);
    }
    void renameOutput(int o) {
        ed.askText("Name of output " + s8(outputLabel(proc.doc(), o)), s8(outputAt(proc.doc(), o).track), [this, o] (const juce::String& t) {
            proc.edit("Rename output", [o, t] (Doc& d) { outputAt(d, o).track = t.toStdString(); });
        });
    }
    void partMenu(int o, juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader("Output " + s8(outputLabel(proc.doc(), o)) + " plays");
        addInstrumentItems(m, 1, nullptr, [&] (int p) { return outputAt(proc.doc(), o).part == p; });
        menu(m, where, [this, o] (int r) { if (r > 0) proc.edit("Output part", [o, r] (Doc& d) { outputAt(d, o).part = r - 1; }); });
    }
    void patternKeyMenu(int o, int which, juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addItem(1, "None");
        for (int oct = 2; oct < 9; ++oct) { juce::PopupMenu sub; for (int k = 0; k < 12; ++k) { const int n = oct * 12 + k; sub.addItem(1000 + n, noteNameLogic(n) + "  (" + juce::String(n) + ")"); } m.addSubMenu("Octave " + noteNameLogic(oct * 12), sub); }
        menu(m, where, [this, o, which] (int r) {
            if (r <= 0) return;
            const int v = r == 1 ? -1 : r - 1000;
            changeMap(o, [which, v] (ArtMap& mm) { if (which == 0) mm.patternLow = v; else mm.patternHigh = v; });
        });
    }
    void earlyMenu(int o, Art a, juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader(juce::String(artName(a)) + ": send it early by");
        const ArtMap* mp = proc.map(outputAt(proc.doc(), o).mapId);
        for (int ms : {0, 20, 30, 40, 60, 80, 100, 150, 200, 250, 333}) m.addItem(1 + ms, ms == 0 ? juce::String("On time (0 ms)") : juce::String(ms) + " ms", true, mp && mp->earlyMs[(size_t) a] == ms);
        menu(m, where, [this, o, a] (int r) { if (r > 0) changeMap(o, [a, r] (ArtMap& mm) { mm.earlyMs[(size_t) a] = r - 1; }); });
    }
    void overlapMenu(int o, juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader("Legato notes overlap by");
        const ArtMap* mp = proc.map(outputAt(proc.doc(), o).mapId);
        for (int ms : {0, 10, 20, 40, 60, 80, 120}) m.addItem(1 + ms, juce::String(ms) + " ms", true, mp && mp->overlapMs == ms);
        menu(m, where, [this, o] (int r) { if (r > 0) changeMap(o, [r] (ArtMap& mm) { mm.overlapMs = r - 1; }); });
    }
    void legatoMenu(int o, juce::Rectangle<float> where) {
        const ArtMap* mp = proc.map(outputAt(proc.doc(), o).mapId);
        if (!mp) return;
        juce::PopupMenu m;
        if (!mp->legatoZones.empty()) {
            m.addSectionHeader("Legato speed by velocity (from the preset)");
            int lo = 1;
            for (auto& z : mp->legatoZones) { m.addItem(-1, juce::String(lo) + U8("\xe2\x80\x93") + juce::String(z.upTo) + "  " + s8(z.name) + U8("  \xc2\xb7  sent ") + juce::String(z.earlyMs) + " ms early", false); lo = z.upTo + 1; }
            m.addSeparator();
            m.addItem(1, "One timing for every legato note instead");
        } else {
            m.addSectionHeader("Legato: send it early by");
            for (int ms : {0, 20, 40, 60, 80, 100, 150, 200, 250, 333}) m.addItem(100 + ms, juce::String(ms) + " ms", true, mp->earlyMs[(size_t) Art::Legato] == ms);
            m.addSeparator();
            m.addItem(2, "Speeds by velocity: portamento 1-19, slow, medium, fast");
            m.addItem(3, "Speeds by velocity: portamento 1-19, slurred, bowed");
        }
        menu(m, where, [this, o] (int r) {
            if (r == 1) changeMap(o, [] (ArtMap& mm) { mm.legatoZones.clear(); });
            if (r == 2) changeMap(o, [] (ArtMap& mm) { mm.legatoZones = {{19, 333, "portamento"}, {64, 333, "slow"}, {100, 250, "medium"}, {127, 100, "fast"}}; });
            if (r == 3) changeMap(o, [] (ArtMap& mm) { mm.legatoZones = {{19, 0, "portamento"}, {79, 0, "slurred"}, {127, 0, "bowed"}}; });
            if (r >= 100) changeMap(o, [r] (ArtMap& mm) { mm.earlyMs[(size_t) Art::Legato] = r - 100; });
        });
    }
    void freeMenu(int o, juce::Rectangle<float> where) {
        const int slot = outputAt(proc.doc(), o).part == Fr1 ? 0 : 1;
        juce::PopupMenu m; m.addSectionHeader("Free slot " + juce::String(slot + 1) + " is");
        const auto& c = freeChoices();
        for (size_t i = 0; i < c.size(); ++i) m.addItem(1 + (int) i, c[i].name, true, proc.doc().freeKind[(size_t) slot] == (int) i);
        menu(m, where, [this, slot] (int r) {
            if (r <= 0) return;
            const std::string oldName = part(slot == 0 ? Fr1 : Fr2).name;
            proc.edit("Free slot", [slot, r, oldName] (Doc& d) {
                d.freeKind[(size_t) slot] = r - 1;
                const std::string nn = freeChoices()[(size_t) (r - 1)].name;
                for (auto& out : d.outputs) if (out.part == (slot == 0 ? Fr1 : Fr2) && out.track == oldName) out.track = nn;   // the name follows, unless you typed one
                const auto& fc = freeChoices()[(size_t) (r - 1)];
                for (auto& out : d.outputs) if (out.part == (slot == 0 ? Fr1 : Fr2) && (fc.family == Family::Strings || fc.family == Family::Woodwind) && out.mapId.empty()) out.mapId = fc.family == Family::Strings ? "ni-ss-strings" : "ni-ss-woodwinds";
            });
        });
    }
    void drumMenu(int o, int k, juce::Rectangle<float> where) {
        juce::PopupMenu m;
        { const auto& oo = outputAt(proc.doc(), o); const int gmk = oo.perc >= 0 ? percCatalog()[(size_t) oo.perc].keys[(size_t) k] : part(oo.part).hits[(size_t) k];
          m.addItem(1, "General MIDI (" + noteNameLogic(gmk) + ")", true, oo.drumNotes[(size_t) k] < 0); }
        m.addSeparator();
        for (int oct = 0; oct < 6; ++oct) {
            juce::PopupMenu sub;
            for (int i = 0; i < 12; ++i) { const int n = oct * 12 + i; sub.addItem(1000 + n, noteNameLogic(n) + "  (" + juce::String(n) + ")", true, outputAt(proc.doc(), o).drumNotes[(size_t) k] == n); }
            m.addSubMenu("Octave " + noteNameLogic(oct * 12), sub);
        }
        menu(m, where, [this, o, k] (int r) {
            if (r == 1) proc.edit("Drum note", [o, k] (Doc& d) { outputAt(d, o).drumNotes[(size_t) k] = -1; });
            if (r >= 1000) proc.edit("Drum note", [o, k, r] (Doc& d) { outputAt(d, o).drumNotes[(size_t) k] = r - 1000; });
        });
    }
    // 1.5: Batuta's audio output an instrument inside Batuta comes out of
    static int familyOut(const Doc& d, int o) {
        const auto& x = outputAt(d, o);
        if (x.perc >= 0) return percIsWind(x.perc) ? 2 : 4;
        switch (part(x.part).family) {
            case Family::Strings: return 1;
            case Family::Woodwind: return 2;
            case Family::Brass: return 3;
            case Family::Percussion: case Family::Drums: return 4;
            case Family::Keys: return 5;
        }
        return 6;
    }
    void mixMenu(int o, juce::Rectangle<float> where) {
        juce::PopupMenu m;
        const int cur = outputAt(proc.doc(), o).mix;
        for (int b = 0; b < kMixOuts; ++b)
            m.addItem(1 + b, U8("Out ") + BatutaProcessor::mixOutName(b) + (b == 0 ? juce::String(U8("  \xc2\xb7  the main one")) : proc.mixOutOn(b) ? juce::String() : juce::String(U8("  \xc2\xb7  not on in your DAW yet"))), true, cur == b);
        m.addSeparator();
        m.addItem(100, U8("Every instrument inside Batuta by section: strings 3-4, woodwinds 5-6, brass 7-8, percussion 9-10, keys and harp 11-12"));
        m.addItem(101, U8("Every instrument inside Batuta on 1-2"));
        menu(m, where, [this, o] (int r) {
            if (r >= 1 && r <= kMixOuts) { proc.edit("Audio output", [o, r] (Doc& d) { outputAt(d, o).mix = r - 1; }); if (r > 1 && !proc.mixOutOn(r - 1)) ed.toast(U8("Now turn that output on in your DAW: Batuta's extra outputs (in Logic: Batuta inserted as Multi-Output, then + under its channel in the Mixer; elsewhere, activate its outputs). Until then it plays out of 1-2."), 10); }
            if (r == 100 || r == 101) {
                proc.edit("Audio outputs", [this, r] (Doc& d) { for (int x = 0; x < std::min(outputCount(d), HostRack::kSlots); ++x) if (proc.hostRack.has(x)) outputAt(d, x).mix = r == 100 ? familyOut(d, x) : 0; });
                if (r == 100) ed.toast(U8("Turn on Batuta's extra outputs in your DAW, one per section (in Logic: insert Batuta as Multi-Output (16xStereo), then + under its channel in the Mixer; elsewhere, activate its outputs)."), 10);
            }
        });
    }
    // 1.5: an instrument inside Batuta for this output (every instrument on this computer, by maker)
    void instrumentMenu(int o, juce::Rectangle<float> where) {
        auto& hr = proc.hostRack;
        juce::PopupMenu m;
        if (hr.has(o)) m.addItem(4, "Remove " + hr.name(o) + " (this output plays nothing inside Batuta)");   // 1.14
        m.addItem(1, "Nothing loaded (its notes only in Drag MIDI)", true, !hr.has(o));
        m.addSeparator();
        m.addSectionHeader("Load an instrument inside Batuta");
        const auto list = hr.instruments();
        std::map<juce::String, juce::PopupMenu> byMaker;
        for (size_t i = 0; i < list.size(); ++i) byMaker[list[i].manufacturerName.isEmpty() ? juce::String("Other") : list[i].manufacturerName].addItem(1000 + (int) i, list[i].name, true, hr.has(o) && hr.name(o) == list[i].name);
        for (auto& [mk, sub] : byMaker) m.addSubMenu(mk, sub);
        if (list.empty()) m.addItem(2, "No instruments found on this computer", false);
        m.addSeparator();
        m.addItem(3, "Look for instruments again (after installing one)");
        menu(m, where, [this, o, list] (int r) {
            auto& h = proc.hostRack;
            if (r == 1) { const bool had = h.has(o); h.remove(o); h.markShared(proc.channel()); repaint(); if (had) ed.toast("Nothing is loaded for this output now: its notes are only in Drag MIDI."); return; }
            if (r == 3) { h.rescan(); ed.toast("The list of instruments is read again the next time you open it."); return; }
            if (r == 4) { const auto nm = h.name(o); h.remove(o); h.markShared(proc.channel()); repaint(); ed.toast(nm + U8(" is removed from this output."), 5); return; }
            if (r >= 1000 && r - 1000 < (int) list.size()) {
                const auto d = list[(size_t) (r - 1000)];
                const juce::String title = "Batuta: " + s8(outputLabel(proc.doc(), o)) + " " + s8(outputAt(proc.doc(), o).track);
                h.load(o, d, [this, o, title, nm = d.name] (bool ok, const juce::String& err) {
                    proc.hostRack.markShared(proc.channel());
                    if (ok) proc.hostedLoadedFresh(o);   // its articulation map is found from the patch you load
                    if (ok) { ed.toast(nm + U8(" plays this output inside Batuta. Choose its patch in its window (it opens now)."), 9); proc.hostRack.showWindow(o, title); }
                    else ed.toast(nm + " didn't open: " + err, 8);
                    repaint();
                });
                repaint();
            }
        });
    }
    void mapMenu(int o, juce::Rectangle<float> where) {
        juce::PopupMenu m;
        m.addItem(1, "Plain notes (no switching)", true, outputAt(proc.doc(), o).mapId.empty());
        std::map<std::string, juce::PopupMenu> byCompany;
        const auto& maps = proc.maps();
        for (size_t i = 0; i < maps.size(); ++i)
            byCompany[maps[i].mine ? "Your maps" : maps[i].company].addItem(100 + (int) i, s8(maps[i].library) + U8(" \xc2\xb7 ") + s8(maps[i].instrument), true, maps[i].id == outputAt(proc.doc(), o).mapId);
        for (auto& [c, sub] : byCompany) m.addSubMenu(s8(c), sub);
        {   // 1.14: your own maps you don't want any more
            juce::PopupMenu del; int n = 0;
            for (size_t i = 0; i < maps.size(); ++i) if (maps[i].mine) { del.addItem(5000 + (int) i, s8(maps[i].library) + U8(" \xc2\xb7 ") + s8(maps[i].instrument)); ++n; }
            m.addSeparator();
            m.addSubMenu("Delete one of your maps", del, n > 0);
        }
        m.addSeparator();   // 1.44
        m.addItem(-7, U8("Library names belong to their owners; Batuta isn't affiliated with them. The maps are to help you set yours up."), false);
        menu(m, where, [this, o] (int r) {
            if (r >= 5000) {
                const auto& mp = proc.maps()[(size_t) (r - 5000)];
                const auto id = mp.id; const juce::String nm = s8(mp.library);
                ed.deleteOrKeep(nm, U8("this map of yours. The outputs that use it go back to plain notes (or their library's built-in map)"), [this, id, nm] { proc.deleteMine(id); ed.toast(U8("Deleted your map ") + nm + U8(" (its file is in the Trash)."), 5); repaint(); });
                return;
            }
            if (r == 1) { proc.edit("Map", [o] (Doc& d) { outputAt(d, o).mapId.clear(); }); proc.learnMap(o, ""); }
            if (r >= 100) {
                // 1.2: only this output (the others stay on theirs: "Use this map on" puts it on more tracks)
                const auto id = proc.maps()[(size_t) (r - 100)].id;
                proc.edit("Map", [o, id] (Doc& d) { outputAt(d, o).mapId = id; });
                if (proc.hostRack.loaded(o)) { proc.learnMap(o, id); ed.toast(U8("Batuta will choose this map whenever you load this patch inside Batuta."), 6); }
            }
        });
    }
    // the map for `p` in the same library as `chosen` (its instrument), or `chosen` itself when it's a whole-section map
    const ArtMap* sameLibraryFor(const ArtMap& chosen, int p) const {
        static const std::map<int, std::vector<const char*>> words = {
            {Fl, {"flute"}}, {Ob, {"oboe"}}, {Cl, {"clarinet"}}, {Bn, {"bassoon"}}, {Hn, {"horn"}}, {Tp, {"trumpet"}}, {Tb, {"trombone"}}, {Tu, {"tuba"}},
            {V1, {"violins 1", "violins i", "violin 1", "violin i", "1st violin", "violins"}}, {V2, {"violins 2", "violins ii", "violin 2", "violin ii", "2nd violin", "violins"}},
            {Va, {"viola"}}, {Vc, {"cello"}}, {Cb, {"contrabass", "double bass", "basses", "bass"}}};
        auto it = words.find(p);
        if (it == words.end()) return nullptr;
        const ArtMap* best = nullptr; size_t bestRank = 99;
        for (auto& m : proc.maps()) {
            if (m.company != chosen.company || m.library != chosen.library) continue;
            const auto inst = juce::String(m.instrument).toLowerCase();
            for (size_t k = 0; k < it->second.size(); ++k) {
                const juce::String w(it->second[k]);
                if (!inst.contains(w)) continue;
                if (p == Cb && inst.contains("bassoon")) continue;
                if ((p == V1 || p == V2) && inst.contains("viola")) continue;
                if (k < bestRank) { bestRank = k; best = &m; }
                break;
            }
        }
        if (best) return best;
        const auto ci = juce::String(chosen.instrument).toLowerCase();
        if (ci.contains("strings") || ci.contains("ensemble") || ci.contains("section") || ci.contains("brass") || ci.contains("woodwinds")) return &chosen;
        return nullptr;
    }
    void valueMenu(int o, Art a, juce::Rectangle<float> where) {
        const ArtMap* mp = proc.map(outputAt(proc.doc(), o).mapId);
        if (!mp) return;
        juce::PopupMenu m;
        m.addSectionHeader(juce::String(artName(a)) + " is");
        m.addItem(1, "Not in this library", true, mp->value[(size_t) a] < 0);
        m.addSeparator();
        if (mp->by == SwitchBy::Note) {
            for (int oct = 0; oct < 11; ++oct) {
                juce::PopupMenu sub;
                for (int k = 0; k < 12 && oct * 12 + k < 128; ++k) { const int n = oct * 12 + k; sub.addItem(1000 + n, noteNameLogic(n) + "  (" + juce::String(n) + ")", true, mp->value[(size_t) a] == n); }
                m.addSubMenu("Octave " + noteNameLogic(oct * 12), sub);
            }
        } else if (mp->by == SwitchBy::KeySwitch) {   // every octave: low instruments often have their keyswitches up high (C4 and above)
            for (int oct = 0; oct < 11; ++oct) {
                juce::PopupMenu sub;
                for (int k = 0; k < 12 && oct * 12 + k < 128; ++k) { const int n = oct * 12 + k; sub.addItem(1000 + n, noteNameLogic(n) + "  (" + juce::String(n) + ")", true, mp->value[(size_t) a] == n); }
                m.addSubMenu("Octave " + noteNameLogic(oct * 12), sub, true, nullptr, mp->value[(size_t) a] >= oct * 12 && mp->value[(size_t) a] < oct * 12 + 12);
            }
        } else {
            for (int blk = 0; blk < 8; ++blk) { juce::PopupMenu sub; for (int v = blk * 16; v < blk * 16 + 16; ++v) sub.addItem(1000 + v, juce::String(v), true, mp->value[(size_t) a] == v); m.addSubMenu(juce::String(blk * 16) + U8("\xe2\x80\x93") + juce::String(blk * 16 + 15), sub); }
        }
        menu(m, where, [this, o, a] (int r) {
            if (r == 1) changeMap(o, [a] (ArtMap& mm) { mm.value[(size_t) a] = -1; });
            if (r >= 1000) changeMap(o, [a, r] (ArtMap& mm) { mm.value[(size_t) a] = r - 1000; });
        });
    }
    void ccMenu(int o, juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader("The controller that switches articulations");
        for (int c : {32, 58, 119, 20, 21, 22, 70, 102}) m.addItem(c + 1, "CC" + juce::String(c) + (c == 32 ? " (UACC)" : ""));
        menu(m, where, [this, o] (int r) { if (r > 0) changeMap(o, [r] (ArtMap& mm) { mm.cc = r - 1; }); });
    }
    void saveOrRename(int o) {
        const ArtMap* mp = proc.map(outputAt(proc.doc(), o).mapId);
        ArtMap blank;   // 1.4.3: plain notes: your own map starts empty (learn its keys afterwards)
        if (!mp) { const Output& x = outputAt(proc.doc(), o); blank.id = "plain"; blank.company = "Mine"; blank.library = "My library";
                   blank.instrument = x.perc >= 0 ? percCatalog()[(size_t) x.perc].name : part(x.part).name; blank.by = SwitchBy::None; }
        const ArtMap copy = mp ? *mp : blank;
        ed.askText(copy.mine ? "Name of your map" : "Save as your own map", s8(copy.library) + (copy.mine ? "" : " (mine)"), [this, o, copy] (const juce::String& t) {
            // 1.14: another map of yours already has this name: replace it, or cancel
            const ArtMap* same = nullptr;
            for (auto& q : proc.maps()) if (q.mine && q.id != copy.id && juce::String(q.library).equalsIgnoreCase(t.trim()) && q.instrument == copy.instrument) { same = &q; break; }
            auto write = [this, o, copy, t, sameId = same ? same->id : std::string()] {
                if (!sameId.empty()) {   // the new one takes the old one's place (and its outputs)
                    ArtMap m = copy; m.id = sameId; m.mine = true; m.builtIn = false; m.company = "Your maps"; m.library = t.toStdString(); proc.updateMine(m);
                    if (copy.mine && copy.id != sameId) proc.deleteMine(copy.id, sameId);
                    proc.edit("Your map", [o, sameId] (Doc& d) { outputAt(d, o).mapId = sameId; });
                    return;
                }
                if (copy.mine) { ArtMap m = copy; m.library = t.toStdString(); proc.updateMine(m); }
                else { const auto id = proc.saveAsMine(copy, t); proc.edit("Your map", [o, id] (Doc& d) { outputAt(d, o).mapId = id; }); }
            };
            if (same) ed.replaceOrCancel(t, "a map of yours for this instrument", write); else write();
        });
    }
    void useOnMenu(int o, juce::Rectangle<float> where) {
        juce::PopupMenu m; m.addSectionHeader("Use this map on");
        const int p = outputAt(proc.doc(), o).part;
        m.addItem(1, "Every output of the same family (" + juce::String(part(p).family == Family::Strings ? "strings" : part(p).family == Family::Brass ? "brass" : part(p).family == Family::Woodwind ? "woodwinds" : "these") + ")");
        m.addItem(2, "Every output");
        const auto id = outputAt(proc.doc(), o).mapId;
        menu(m, where, [this, p, id] (int r) {
            if (r <= 0) return;
            proc.edit("Use map", [=] (Doc& d) { for (int q = 0; q < outputCount(d); ++q) { auto& out = outputAt(d, q); if (out.perc >= 0) continue; if (r == 2 || part(out.part).family == part(p).family) out.mapId = id; } });
        });
    }
    // ---- 1.4: more outputs: versions of an instrument, the percussion
    void addMenu(juce::Rectangle<float> where) {
        const auto& d = proc.doc();
        const int so = juce::jlimit(0, outputCount(d) - 1, ed.selectedOutput);
        const Output& sel = outputAt(d, so);
        juce::PopupMenu m;
        const bool roomy = (int) d.extra.size() < kMaxExtra;
        if (sel.perc < 0 && !isDrum(sel.part) && !isPiano(sel.part)) {
            m.addSectionHeader(juce::String("A version of ") + part(sel.part).name + U8(" (its own instrument and track)"));
            for (int v = 1; v < kVersions; ++v) m.addItem(10 + v, versionName(v), roomy && versionOutput(d, sel.part, v) < 0);
        } else m.addItem(-1, "Select an instrument (strings, brass, woodwinds...) to add its small section, first chair or solo", false);
        m.addSeparator();
        juce::PopupMenu perc; int missing = 0;   // 1.69.4: the bass winds are the orchestra's own outputs (25, 26): not added here
        for (size_t k = 0; k < percCatalog().size(); ++k) if (!percIsWind((int) k) && percOutput(d, (int) k) < 0) { perc.addItem(100 + (int) k, percCatalog()[k].name, roomy); ++missing; }
        if (perc.getNumItems() == 0) perc.addItem(-1, "Every percussion instrument is in already", false);
        m.addSubMenu("Percussion", perc);
        if (missing > 1) m.addItem(9, "All the missing percussion (" + juce::String(missing) + ")", roomy);
        menu(m, where, [this, so] (int r) {
            const auto& dd = proc.doc();
            if (r >= 11 && r < 10 + kVersions) {
                const int v = r - 10; const int pp = outputAt(dd, so).part;
                const std::string map = outputAt(dd, so).mapId;
                proc.edit("Add a version", [pp, v, map] (Doc& d) { Output x; x.part = pp; x.version = v; x.mapId = map; x.track = std::string(part(pp).name) + " " + versionName(v); d.extra.push_back(x); });
                openParts.insert(pp);
                ed.selectedOutput = kParts + (int) proc.doc().extra.size() - 1;
                ed.toast(U8("Added ") + part(pp).name + " " + versionName(v) + U8(" (output ") + s8(outputLabel(proc.doc(), ed.selectedOutput)) + U8("). Load its instrument (+ load an instrument). Chamber and Transparent use it by themselves; Sections \xe2\x80\xba Players picks it anywhere."), 9);
            }
            auto make = [] (int k) { Output x; x.perc = k; x.track = percCatalog()[(size_t) k].name;
                                     if (percIsWind(k)) { x.part = Bn; x.mapId = "ni-ss-woodwinds"; } else { x.part = Cy; if (!percCatalog()[(size_t) k].tuned) x.mapId = "ni-ss-perc-keys"; } return x; };
            if (r == 9) proc.edit("Add percussion", [make] (Doc& d) { for (size_t k = 0; k < percCatalog().size(); ++k) if (!percIsWind((int) k) && percOutput(d, (int) k) < 0 && (int) d.extra.size() < kMaxExtra) d.extra.push_back(make((int) k)); });
            if (r >= 100) { const int k = r - 100; proc.edit("Add an instrument", [k, make] (Doc& d) { d.extra.push_back(make(k)); }); ed.selectedOutput = kParts + (int) proc.doc().extra.size() - 1; }
        });
    }
    void extraMenu(int o, juce::Rectangle<float> where) {
        if (o < kParts) return;
        const auto& d = proc.doc();
        const Output& x = outputAt(d, o);
        juce::PopupMenu m;
        if (x.perc < 0) {
            m.addSectionHeader(juce::String(part(x.part).name) + " is played by");
            for (int v = 1; v < kVersions; ++v) m.addItem(10 + v, versionName(v), versionOutput(d, x.part, v) < 0 || x.version == v, x.version == v);
        } else m.addSectionHeader(percCatalog()[(size_t) x.perc].name);
        m.addSeparator();
        m.addItem(1, x.perc >= 0 ? juce::String("Take it out (Batuta stops writing for it)") : "Remove this track (" + juce::String(versionName(x.version)).toLowerCase() + ")");
        menu(m, where, [this, o] (int r) {
            if (r >= 11) { const int v = r - 10; proc.edit("Version", [o, v] (Doc& d) { auto& y = outputAt(d, o); const std::string old = std::string(part(y.part).name) + " " + versionName(y.version); if (y.track == old) y.track = std::string(part(y.part).name) + " " + versionName(v); y.version = v; }); }
            if (r == 1) { const int i = o - kParts; proc.edit("Take out", [i] (Doc& d) { if (i >= 0 && i < (int) d.extra.size()) d.extra.erase(d.extra.begin() + i); }); ed.selectedOutput = 0; }
        });
    }
    void moreMenu(juce::Rectangle<float> where) {
        juce::PopupMenu m;
        {   // 1.70: the playing feel and the second tracks, here (they were buttons on top)
            m.addItem(20, U8("Playing feel\xe2\x80\xa6 (humanize, timing, balance, calibrate)"));
            m.addSeparator();
        }
        m.addItem(3, "Fold every family"); m.addItem(4, "Open every family and version");
        // 1.4.6: output templates
        m.addSeparator();
        m.addItem(6, U8("Save these outputs as a template\xe2\x80\xa6 (with the instruments inside Batuta)"));
        const auto tf = proc.outputTemplates();
        juce::PopupMenu lt;
        for (int i = 0; i < tf.size(); ++i) lt.addItem(100 + i, tf[i].getFileNameWithoutExtension());
        if (tf.isEmpty()) lt.addItem(-1, "None yet: save one first", false);
        m.addSubMenu("Load an output template", lt);
        juce::PopupMenu dt;   // 1.14
        for (int i = 0; i < tf.size(); ++i) dt.addItem(300 + i, tf[i].getFileNameWithoutExtension());
        m.addSubMenu("Delete an output template", dt, !tf.isEmpty());
        // 1.14: the instruments loaded inside Batuta, all at once
        int nIn = 0; for (int x = 0; x < HostRack::kSlots; ++x) nIn += proc.hostRack.has(x);
        m.addSeparator();
        m.addItem(7, "Remove every instrument loaded inside Batuta (" + juce::String(nIn) + ")", nIn > 0);
        menu(m, where, [this, tf, where] (int r) {
            if (r == 20) { ed.showOverlay(makeFeelCard(ed)); return; }
            if (r == 6) {
                ed.askText("Name of the template", "My libraries", [this] (const juce::String& t) {
                    auto write = [this, t] { juce::String msg; proc.saveOutputTemplate(t, msg); ed.toast(msg, 7); };
                    if (proc.templateFile(t).existsAsFile()) ed.replaceOrCancel(t, "an output template", write); else write();   // 1.14
                });
                return;
            }
            if (r >= 300 && r - 300 < tf.size()) { const auto f = tf[r - 300]; ed.deleteOrKeep(f.getFileNameWithoutExtension(), "this output template", [this, f] { if (!f.moveToTrash()) f.deleteFile(); ed.toast(U8("Deleted the template ") + f.getFileNameWithoutExtension() + U8(" (it's in the Trash)."), 5); }); return; }
            if (r == 7) {
                ed.askChoice("Remove every instrument?", U8("Every instrument loaded inside Batuta closes, and its output is silent until you load another (Drag MIDI still gives its notes). Cmd+Z doesn't bring them back."),
                             {"Keep them", "Remove"}, [this] (int i) {
                    if (i != 1) return;
                    for (int x = 0; x < HostRack::kSlots; ++x) if (proc.hostRack.has(x)) proc.hostRack.remove(x);
                    proc.hostRack.markShared(proc.channel()); ed.toast("Every instrument inside Batuta is removed.", 5); repaint();
                });
                return;
            }
            if (r >= 100 && r - 100 < tf.size()) { juce::String msg; proc.loadOutputTemplate(tf[r - 100], msg); ed.toast(msg, 7); return; }
            if (r == 2) symphonyForAll();
            if (r == 3) { for (int gi = 0; gi < (int) OutGroup::Count; ++gi) folded.insert(gi); }
            if (r == 4) { folded.clear(); for (int p = 0; p < kParts; ++p) openParts.insert(p); }
            repaint();
        });
    }
    // ---- 1.4: copy an output's articulation map, paste it on others (each one changes on its own afterwards)
    void copyMap(int o) {
        const auto& out = outputAt(proc.doc(), o);
        if (out.mapId.empty()) { ed.toast("This output plays plain notes: there's no map to copy."); return; }
        clip = {true, out.mapId, o};
        ed.toast(U8("Copied the articulations of ") + s8(out.track) + U8(". Paste to\xe2\x80\xa6 puts them on other outputs."), 5);
    }
    void applyToFamily(int o) {
        const auto& d = proc.doc();
        const auto id = outputAt(d, o).mapId;
        if (id.empty()) { ed.toast("This output plays plain notes: choose its library first."); return; }
        const int gi = (int) outputGroup(d, o);
        int n = 0; for (int q = 0; q < outputCount(d); ++q) if (q != o && (int) outputGroup(d, q) == gi) ++n;
        proc.edit("Articulations on the family", [id, gi, o] (Doc& dd) { for (int q = 0; q < outputCount(dd); ++q) if (q != o && (int) outputGroup(dd, q) == gi) outputAt(dd, q).mapId = id; });
        ed.toast(U8("The same articulations on ") + juce::String(n) + " " + juce::String(outGroupName((OutGroup) gi)).toLowerCase() + U8(" outputs, once: change one later (the basses' key switches up on C4...) and only that one changes."), 8);
    }
    void pasteMenu(int o);
    void symphonyForAll() {
        proc.edit("Symphony Series maps", [] (Doc& d) { for (auto& out : d.outputs) out.mapId = defaultMapFor(out.part); });
        ed.toast("Every output uses its default map. Press TEST IT on one to check.");
    }
    void importSet() {
        auto start = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Audio Music Apps").getChildFile("Articulation Settings");
        if (!start.isDirectory()) start = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
        chooser = std::make_unique<juce::FileChooser>("A Logic articulation set or a Cubase expression map", start, "*.plist;*.expressionmap");
        if (!audit::on) chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
            auto f = fc.getResult(); if (!f.existsAsFile()) return;
            juce::String msg;
            if (f.hasFileExtension("expressionmap") ? proc.importCubaseExpressionMap(f, msg) : proc.importLogicArticulationSet(f, msg)) {
                const auto id = proc.lastImported;
                const int o = ed.selectedOutput;
                proc.edit("Imported map", [o, id] (Doc& d) { outputAt(d, o).mapId = id; });
            }
            ed.toast(msg, 6);
        });
    }
};

// ---- 1.4: PASTE TO...: tick where an output's articulations go; each one gets them once and changes on its own afterwards
class PasteCard : public Overlay {
public:
    PasteCard(BatutaEditor& e, int fromOutput, std::string mapId) : Overlay(e), from(fromOutput), id(std::move(mapId)) {
        const auto& d = ed.proc.doc();
        tick.assign((size_t) outputCount(d), false);
    }
    void paint(juce::Graphics& g) override {
        using namespace look;
        hits.clear();
        auto& proc = ed.proc;
        const auto& d = proc.doc();
        if ((int) tick.size() != outputCount(d)) tick.assign((size_t) outputCount(d), false);
        card = juce::Rectangle<float>(130, 24, 1020, 752).translated(moved.x, moved.y);
        drawCard(g);
        const float L = card.getX() + 32, T = card.getY();
        const ArtMap* m = proc.map(id);
        heading(g, "Paste articulations", {L, T + 22, 400, 28}, 20);
        label(g, "From " + s8(outputAt(d, std::min(from, outputCount(d) - 1)).track) + (m ? U8(" \xc2\xb7 ") + s8(m->library) : juce::String()), {L, T + 52, 600, 20}, 12.5f, muted);
        bodyText(g, U8("Tick where they go. Each one gets them once: change one later (the basses' key switches on C4) and the others stay as they are."), {L, T + 76, card.getWidth() - 64, 36}, 11.5f, dim);
        auto x = juce::Rectangle<float>(card.getRight() - 50, T + 22, 26, 26);
        g.setColour(dim); g.setFont(ui(16)); tDrawText(g, U8("\xc3\x97"), x, juce::Justification::centred); hit(x, [this] { close(); });   // 1.24: as on every card
        // the outputs in two columns, by family
        float cx = L, y = T + 122;
        const float colW = (card.getWidth() - 64) / 3, bottom = card.getBottom() - 70;
        int lastG = -1;
        for (int o : outputOrder(d)) {
            if (o == from) continue;
            const int gi = (int) outputGroup(d, o);
            if (gi != lastG) {
                if (y + 50 > bottom) { cx += colW; y = T + 122; }
                lastG = gi; y += 6;
                label(g, outGroupName((OutGroup) gi), {cx, y, colW - 120, 20}, 12, text, juce::Justification::centredLeft, Weight::Semibold);
                auto all = juce::Rectangle<float>(cx + colW - 118, y - 1, 104, 21);
                chip(g, all, "Tick all", ChipStyle::Off, hov(all), 6, 6.5f);
                hit(all, [this, gi] { const auto& dd = ed.proc.doc(); bool any = false; for (int q = 0; q < outputCount(dd); ++q) if (q != from && (int) outputGroup(dd, q) == gi) any |= !tick[(size_t) q];
                                      for (int q = 0; q < outputCount(dd); ++q) if (q != from && (int) outputGroup(dd, q) == gi) tick[(size_t) q] = any; repaint(); });
                y += 26;
            }
            if (y + 22 > bottom) { cx += colW; y = T + 122; }
            if (cx > L + 2 * colW + 1) break;   // (more than fits: the first ones)
            auto r = juce::Rectangle<float>(cx + 8, y, colW - 24, 21);
            auto box = juce::Rectangle<float>(r.getX(), r.getY() + 2, 16, 16);
            const bool on = tick[(size_t) o];
            g.setColour(on ? midi : midi.withAlpha(0.6f)); g.drawRoundedRectangle(box, 4, 1.4f);
            if (on) { g.setColour(midi); g.fillRoundedRectangle(box.reduced(2), 3); }
            const Output& out = outputAt(d, o);
            const ArtMap* om = proc.map(out.mapId);
            label(g, s8(outputLabel(d, o)) + "  " + s8(out.track), {r.getX() + 24, r.getY(), r.getWidth() * 0.6f, 20}, 11, text);
            label(g, om ? s8(om->library) : juce::String("plain notes"), {r.getX() + 24 + r.getWidth() * 0.6f, r.getY(), r.getWidth() * 0.4f - 24, 20}, 9.5f, dim);
            hit(r, [this, o] { tick[(size_t) o] = !tick[(size_t) o]; repaint(); });
            y += 21;
        }
        int n = 0; for (bool b : tick) n += b;
        auto cancel = juce::Rectangle<float>(card.getRight() - 360, card.getBottom() - 56, 120, 34), go = juce::Rectangle<float>(card.getRight() - 228, card.getBottom() - 56, 196, 34);
        chip(g, cancel, "Cancel", ChipStyle::Off, hov(cancel), 9, 7.5f); hit(cancel, [this] { close(); });
        chip(g, go, "Paste to " + juce::String(n) + (n == 1 ? " output" : " outputs"), n > 0 ? ChipStyle::On : ChipStyle::Off, hov(go), 9, 7.5f);
        hit(go, [this, n] {
            if (n == 0) return;
            const std::vector<bool> t = tick; const std::string mid = id;
            ed.proc.edit("Paste articulations", [t, mid] (Doc& dd) { for (int q = 0; q < outputCount(dd) && q < (int) t.size(); ++q) if (t[(size_t) q]) outputAt(dd, q).mapId = mid; });
            ed.toast(U8("Pasted on ") + juce::String(n) + U8(" outputs. Change any one of them later and only that one changes."), 6);
            close();
        });
    }
private:
    int from; std::string id;
    std::vector<bool> tick;
};
void OutputsView::pasteMenu(int o) {
    if (!clip.has) { ed.toast(U8("Copy an output's articulations first (\xe2\xa7\x89 Copy), then Paste to\xe2\x80\xa6")); return; }
    juce::ignoreUnused(o);
    ed.showOverlay(std::make_unique<PasteCard>(ed, clip.from, clip.mapId));
}
std::unique_ptr<View> makeOutputs(BatutaEditor& e) { return std::make_unique<OutputsView>(e); }
