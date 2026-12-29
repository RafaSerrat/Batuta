// Batuta's window: the header (song menu, undo, open, logo, the seven windows),
// the song strip (tempo, time signature, key, transpose, links, play, drag
// MIDI), and the windows themselves. Designed at 1280 x 800 and scaled.
#pragma once
#include "Processor.h"

#include <functional>
// 1.83.8: instruments in a menu, under their group's title; 1.84.3: in the order of Backstage (keys and harp, strings,
// brass, woodwinds, choir, percussion A to Z), the same in every menu
inline void addInstrumentItems(juce::PopupMenu& m, int base, const std::function<bool(int)>& include,
                               const std::function<bool(int)>& ticked = nullptr, const std::function<juce::String(int)>& label = nullptr) {
    int lastF = -1;
    for (int p : bt::backstageParts()) {
        if (include && !include(p)) continue;
        const int f = bt::backstageGroup(p);
        if (f != lastF) { m.addSectionHeader(bt::backstageGroupName(f)); lastF = f; }
        m.addItem(base + p, label ? label(p) : juce::String(bt::part(p).name), true, ticked ? ticked(p) : false);
    }
}
#include "Look.h"

class BatutaEditor;

// 1.5: the button-by-button check (Tools/shot.cpp, BATUTA_AUDIT): menus go to the test instead of the screen, and
// nothing opens files, Finder or drags
namespace audit {
inline bool on = false;
inline std::function<void(juce::PopupMenu&, std::function<void(int)>)> menuHook;
}

// a clickable area, rebuilt every time a view paints
struct Hit {
    juce::Rectangle<float> r;
    std::function<void(const juce::MouseEvent&)> click;
    juce::String tip;
    bool hand = true;
};

class View : public juce::Component, public juce::SettableTooltipClient {
public:
    View(BatutaEditor& e);
    virtual void tick() { repaint(); }          // ~25 times a second while visible
    virtual bool key(const juce::KeyPress&) { return false; }
    virtual void selectionChanged() {}
    virtual void auditSet(const char*, int) {}                                   // 1.53: the tests (a page's own state)
    virtual juce::Rectangle<float> auditRect(const char*) const { return {}; }
    virtual float auditX(double) const { return 0; }
    void mouseDown(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override { hover = -1; repaint(); }
protected:
    BatutaEditor& ed;
    BatutaProcessor& proc;
    std::vector<Hit> hits;
    int hover = -1;
    void beginHits() { if (typo::on) checkShadowed(); hits.clear(); if (typo::on) typo::frame(this); }
    // 1.70.2: the check: a button under a bigger area registered after it never gets its click (the last one answers)
    void checkShadowed() const {
        static std::set<juce::String> seen;
        for (size_t i = 0; i < hits.size(); ++i)
            for (size_t j = i + 1; j < hits.size(); ++j) {
                const auto& a = hits[i].r; const auto& b = hits[j].r;
                if (a.isEmpty() || !b.contains(a.getCentre()) || b.getWidth() * b.getHeight() < 1.5f * a.getWidth() * a.getHeight()) continue;
                const juce::String k = hits[i].tip.substring(0, 50) + "|" + hits[j].tip.substring(0, 50);
                if (seen.insert(k).second) { std::printf("TYPO SHADOWED | \"%s\" @%d,%d under \"%s\"\n", hits[i].tip.substring(0, 60).toRawUTF8(), (int) a.getX(), (int) a.getY(), hits[j].tip.substring(0, 60).toRawUTF8()); std::fflush(stdout); }
                break;
            }
    }
    void hit(juce::Rectangle<float> r, std::function<void()> f, const juce::String& tip = {}) { hits.push_back({r, [f] (const juce::MouseEvent&) { f(); }, tip, true}); }
    void hitE(juce::Rectangle<float> r, std::function<void(const juce::MouseEvent&)> f, const juce::String& tip = {}) { hits.push_back({r, std::move(f), tip, true}); }
    bool isHover(juce::Rectangle<float> r) const;
    void menu(juce::PopupMenu& m, juce::Rectangle<float> r, std::function<void(int)> done);
    juce::Point<float> mouse;
public:
    std::vector<Hit>& auditHits() { return hits; }   // 1.5: the button-by-button check
protected:
    // for views that handle dragging themselves: true if a hit took the click
    bool clickHits(const juce::MouseEvent&);
    // the numbered variations of what some instruments play in a section:
    //   < Var 7 >  NEW  heart  lock   (wide adds "3 tried" and a 1-24 menu)
    void varStrip(juce::Graphics&, juce::Rectangle<float> r, int section, std::vector<int> parts, bool wide);
};

std::unique_ptr<View> makeSketch(BatutaEditor&);
std::unique_ptr<View> makeIdeas(BatutaEditor&);
std::unique_ptr<View> makeSections(BatutaEditor&);
std::unique_ptr<View> makeOrchestra(BatutaEditor&);
std::unique_ptr<View> makeExpression(BatutaEditor&);
std::unique_ptr<View> makeOutputs(BatutaEditor&);
std::unique_ptr<View> makeMixer(BatutaEditor&);

// A card over a dimmed window: the key picker, a name to type, the close-up.
class Overlay : public juce::Component {
public:
    explicit Overlay(BatutaEditor& e) : ed(e) { setInterceptsMouseClicks(true, true); }
    ~Overlay() override = default;
    std::function<void()> onClose;
    virtual bool key(const juce::KeyPress&) { return false; }
    virtual void auditSet(const char*, int) {}   // 1.71.3: the tests (a window's own state)
    virtual bool isLicenceCard() const { return false; }   // 1.85: the one window shown before Batuta is activated
    void close() { auto f = onClose; if (f) f(); }
    virtual void closeKeeping() { close(); }   // 1.83.2: close, keeping what you changed (the Close-up keeps its edits)
    void mouseDown(const juce::MouseEvent& e) override { overlayDown(e); }
    void mouseDrag(const juce::MouseEvent& e) override { overlayDrag(e); }
    void mouseUp(const juce::MouseEvent&) override { moving = false; }
    bool overlayDown(const juce::MouseEvent& e) {
        moving = false;
        for (int i = (int) hits.size() - 1; i >= 0; --i) if (hits[(size_t) i].r.contains(e.position)) { auto f = hits[(size_t) i].click; f(e); repaint(); return true; }
        if (!card.contains(e.position) && !panelR.contains(e.position)) { close(); return true; }
        if (inScore) return panelR.contains(e.position);   // 1.83: in the score it stays where it is (no dragging the window)
        // drag the window from any empty spot (not from areas that use dragging, like a piano roll)
        if (!busyAt(e.position)) { moving = true; movedAtDown = moved; return true; }
        return false;
    }
    bool overlayDrag(const juce::MouseEvent& e) {
        if (!moving) return false;
        const auto d = e.position - e.mouseDownPosition;
        const auto old = moved;
        moved = movedAtDown + d;
        // keep its top bar on screen so you can always drag it back
        const auto home = card - (old);
        moved.x = juce::jlimit(-home.getRight() + 160.0f, 1280.0f - home.getX() - 160.0f, moved.x);
        moved.y = juce::jlimit(-home.getY(), 800.0f - home.getY() - 60.0f, moved.y);
        card.translate(moved.x - old.x, moved.y - old.y);
        cardMoved();
        repaint();
        return true;
    }
    virtual void cardMoved() {}
    // 1.83: an instrument opened in the score's row: only its row and the panel take clicks (the score around it still answers)
    bool hitTest(int x, int y) override { if (!inScore) return true; const juce::Point<float> p ((float) x, (float) y); return card.contains(p) || panelR.contains(p); }
    virtual void setScoreArea(juce::Rectangle<float> row, juce::Rectangle<float> panel) { card = row; panelR = panel; repaint(); }
    virtual int scorePart() const { return -1; }
    bool openInRow() const { return inScore; }
    virtual bool busyAt(juce::Point<float>) const { return false; }   // true where the window uses dragging itself
    void mouseMove(const juce::MouseEvent& e) override {   // 1.83.6: repaints only when what's under the mouse changes (a big open row lagged: it repainted on every move)
        mouse = e.position; int h = -1; for (int i = (int) hits.size() - 1; i >= 0; --i) if (hits[(size_t) i].r.contains(mouse)) { h = i; break; }
        if (h != lastHover) { lastHover = h; repaint(); }
        setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }
    int lastHover = -2;
protected:
    BatutaEditor& ed;
    std::vector<Hit> hits;
    juce::Rectangle<float> card;
    juce::Point<float> mouse;
    juce::Point<float> moved, movedAtDown;   // how far you dragged the window
    bool moving = false;
    void hit(juce::Rectangle<float> r, std::function<void()> f, const juce::String& tip = {}) { hits.push_back({r, [f] (const juce::MouseEvent&) { f(); }, tip, true}); }
    bool hov(juce::Rectangle<float> r) const { return r.contains(mouse); }
public:
    std::vector<Hit>& auditHits() { return hits; }
protected:
    juce::Rectangle<float> panelR;   // 1.83: in the score, the right panel it uses for its tools
    bool inScore = false;   // 1.82: opened in the Podium's place (an instrument of the score): the page isn't dimmed
    void drawCard(juce::Graphics& g) {
        if (typo::on) typo::frame(this);   // the card's texts are checked against each other, not the page under it
        // 1.70: as the mockups: the page under it dimmed (the top and bottom bars stay), a dark card
        if (!inScore) { g.setColour(juce::Colour(6, 4, 2).withAlpha(0.72f)); g.fillRect(0.0f, 72.0f, (float) getWidth(), 602.0f); }
        juce::DropShadow(juce::Colours::black.withAlpha(0.6f), 40, {0, 16}).drawForRectangle(g, card.toNearestInt());
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1A110B), 0, card.getY(), juce::Colour(0xff120B07), 0, card.getBottom(), false));
        g.fillRoundedRectangle(card, 12);
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.12f)); g.drawRoundedRectangle(card.reduced(0.5f), 12, 1);
    }
    // 1.70: every card's head as the mockups: a kicker (Zetta, amber), the title (20), one line under it (12), and the close
    // button at the top right; the content starts at card.getY() + 88
    void cardHead(juce::Graphics& g, const juce::String& kicker, const juce::String& title, const juce::String& sub, juce::Colour kickColour = juce::Colour(0xffE8B66B)) {
        const float L = card.getX() + 34, T = card.getY(), W = card.getWidth() - 34 - 60;
        if (kicker.isNotEmpty()) { g.setColour(kickColour); g.setFont(theme::zetta(7, false, 0.24f)); tDrawText(g, kicker.toUpperCase(), juce::Rectangle<float>(L, T + 22, W, 9), juce::Justification::centredLeft, true); }
        g.setColour(juce::Colour(0xffF3EADF)); g.setFont(theme::ui(20.0f, theme::Weight::Semibold)); tDrawText(g, title, juce::Rectangle<float>(L, T + 34, W, 24), juce::Justification::centredLeft, true);
        if (sub.isNotEmpty()) { g.setColour(juce::Colour(0xffB5A79A)); g.setFont(theme::ui(12.0f)); tDrawFittedText(g, sub, juce::Rectangle<float>(L, T + 60, card.getWidth() - 68, 16).toNearestInt(), juce::Justification::topLeft, 2); }
        auto x = juce::Rectangle<float>(card.getRight() - 14 - 28, T + 19, 28, 28);
        (theme::chip)(g, x, juce::String::fromUTF8("\xe2\x9c\x95"), theme::ChipStyle::Off, hov(x), 6, 7); hit(x, [this] { close(); }, "Close (Esc)");
    }
    // a choice in a card (an option, a variation): a dark well; the picked one in amber
    void optionBox(juce::Graphics& g, juce::Rectangle<float> r, bool sel) {
        g.setColour(sel ? juce::Colour(0xffE8B66B).withAlpha(0.07f) : juce::Colours::black.withAlpha(hov(r) ? 0.3f : 0.2f)); g.fillRoundedRectangle(r, 8);
        g.setColour(sel ? juce::Colour(0xffE8B66B).withAlpha(0.85f) : juce::Colour(0xffFAD9BB).withAlpha(0.12f)); g.drawRoundedRectangle(r.reduced(0.5f), 8, sel ? 1.4f : 1.0f);
    }
};

std::unique_ptr<Overlay> makeCloseUp(BatutaEditor&, int part, int bar);
std::unique_ptr<Overlay> makeCloseUpInScore(BatutaEditor&, int part, int bar, juce::Rectangle<float> area);   // 1.82: an instrument opened in the score (edits kept as you make them)
std::unique_ptr<Overlay> makeFeelCard(BatutaEditor&);   // PLAYING FEEL: humanize, timing, calibrate
std::unique_ptr<Overlay> makeReharmCard(BatutaEditor&, int fromBar, int toBar);       // 1.1 REHARMONIZE
std::unique_ptr<Overlay> makeReharmCardMood(BatutaEditor&, int fromBar, int toBar, int mood);   // 1.72: opened on a mood (the screenshots)
std::unique_ptr<Overlay> makeVariationsCard(BatutaEditor&, int fromBar, int toBar);   // 1.1 VARIATIONS
std::unique_ptr<Overlay> makeClashCard(BatutaEditor&);   // 1.2 the orchestrator's check
std::unique_ptr<Overlay> makeKeepVoicesCard(BatutaEditor&, int fromBar, int toBar);   // 1.73 KEEP MY VOICES
std::unique_ptr<Overlay> makeMagicPianoCard(BatutaEditor&, int fromBar, int toBar);   // 1.75 MAGIC PIANO
std::unique_ptr<Overlay> makePaletteCard(BatutaEditor&, int fromBar, int toBar);      // 1.73 MY PALETTE
std::unique_ptr<Overlay> makeHitPointsCard(BatutaEditor&);
std::unique_ptr<Overlay> makeLicenceCard(BatutaEditor&);   // 1.85: activate Batuta, or free this computer
std::unique_ptr<Overlay> makeIdeaCard(BatutaEditor&, const std::vector<bt::SNote>& notes);   // 1.81 MAKE IT AN IDEA                             // 1.79 HIT POINTS

class Content;

class BatutaEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer {
public:
    explicit BatutaEditor(BatutaProcessor&);
    ~BatutaEditor() override;
    void paint(juce::Graphics&) override {}
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&, int, int) override;

    static constexpr int W = 1280, H = 800, Top = 80, ViewH = 586;   // 1.70: the top bar is 72 high; every page lies between 80 and 666 (the bottom bar starts at 674)   // 1.9: one header row; the bottom bar takes the last 56
    BatutaProcessor& proc;

    // ---- the bars you picked (one selection for every window)
    int selFrom = -1, selTo = -1;
    int ideaShown = -1;                         // 1.9.2: the idea Ideas shows (its knobs move it)               // bars [from, to); -1 = the whole song
    bool hasSelection() const { return selFrom >= 0 && selTo > selFrom; }
    void select(int from, int to);
    void clearSelection() { select(-1, -1); }
    juce::String selectionText() const;
    int selectedPart = bt::V1;
    int selectedOutput = bt::V1;
    int selectedSection = 0;
    int podiumMode = 0, sketchPicked = 0;   // 1.84: the Podium's view (0 Sketch, 1 Orchestration, 2 Voices) and how many sketch notes are picked: the bottom bar's voice palette
    bool showCurves = false, showTempo = false;   // 1.83: the Podium score's curve lanes and tempo lane (the bottom bar's Curves and Tempo)
    int cardReturnTab = 3;   // 1.82.5: where a player card goes back to when it closes (the score or the stage you opened it from)
    bool hereOnly = false;                       // 1.19: the knobs, colour and ensemble act on the selected section only
    int scopeSection() const { const int n = (int) proc.doc().plan.sections.size(); return hereOnly && selectedSection >= 0 && selectedSection < n ? selectedSection : -1; }
    int lightsTarget = -1, lightsCurve = 0;      // 1.9.5: what Lights shows (a track, or which curve): its knobs act on that
    // 1.71.2: every output (the 27, their versions, the extra percussion), not only the 27
    std::array<bool, batuta::kDupBase> dragPick = [] { std::array<bool, batuta::kDupBase> a {}; a.fill(true); return a; }();   // the tracks DRAG MIDI gives you
    int dragOutputs() const { return std::min(batuta::kDupBase, bt::outputCount(proc.doc())); }
    int dragPickCount() const { int n = 0; for (int o = 0; o < dragOutputs(); ++o) n += dragPick[(size_t) o] && proc.outputHasNotes(o) ? 1 : 0; return n; }
    bool dragPickAll() const { for (int o = 0; o < dragOutputs(); ++o) if (!dragPick[(size_t) o] && proc.outputHasNotes(o)) return false; return true; }
    void dragPickMenu(juce::Rectangle<float> where);

    // ---- windows
    void showTab(int);
    void openPlayerCard(int part);
    void showCloseUpInScore(int part, int bar, juce::Component* from, juce::Rectangle<float> area);   // 1.82
    void showCloseUpInRow(int part, int bar, juce::Component* from, juce::Rectangle<float> row, juce::Rectangle<float> panel);   // 1.83: in its row
    void moveCloseUp(juce::Component* from, juce::Rectangle<float> row, juce::Rectangle<float> panel);   // 1.83: the row moved (scroll, zoom)
    int closeUpPart() const;      // 1.83: the instrument open in its row (-1: none)
    void closeCloseUp();          // 1.83
    void sectionMenuAt(int si, juce::Component* from, juce::Rectangle<float> r);   // 1.82: a section's menu, from the Podium
    void closePlayerCard();
    void layoutViews();
    std::function<void(int)> familyGlide;   // 1.9: the camera into a family (-1: the whole hall)
    bool liveFull = false;            // 1.9: Live, full screen: the hall only
    int oneLineTab = -1;    // 1.71.2: the page (1 Ideas, 2 Sections) where trying an idea or a LIVE card split your keyboard; leaving it gives your One line back
    void setLiveFull(bool on);
    bool cardMode = false;
    std::function<void(int, int, juce::Point<float>)> cardOpen;
    std::function<void()> cardClose, stripSplit;
    std::function<void(juce::Rectangle<float>)> stripAdd, stripLive, stripCheck;
    std::function<void(int, juce::Rectangle<float>)> stripSectionMenu, stripTempo;
    void stepForShot() { timerCallback(); }                  // the screenshot tool has no message loop
    std::function<void(const juce::String&)> runShotStep = [] (const juce::String&) {};   // 1.9: click a player on the stage: its card, at its chair
    int tab() const { return current; }
    void chooseIdeaAsking(const std::vector<int>& sections, int idea, std::function<void()> apply);   // 1.84.6: Replace or Add on top
    void checkClashes();   // 1.2: the orchestrator's check, when a choice asks an instrument for two parts
    void toast(const juce::String& t, int seconds = 4) { toastText = t; toastUntil = juce::Time::getMillisecondCounter() + (juce::uint32) seconds * 1000; repaintHeader(); }
    void repaintHeader();
    void askText(const juce::String& title, const juce::String& initial, std::function<void(const juce::String&)> done);
    struct SilentWatch { int last = 0, quiet = 0; juce::uint32 since = 0; bool told = false; };
    std::array<SilentWatch, HostRack::kSlots> silentWatch {};   // 1.70.6
    void askChoice(const juce::String& title, const juce::String& body, const juce::StringArray& buttons, std::function<void(int)> done);   // 1.14
    void replaceOrCancel(const juce::String& name, const juce::String& kind, std::function<void()> write);
    void deleteOrKeep(const juce::String& name, const juce::String& kind, std::function<void()> del);
    void saveSongAs(std::function<void()> then = {});   // 1.14
    void saveSong();    // 1.25: Save / Cmd+S
    void goToStart();   // 1.25: Enter: back to bar 1
    // 1.28: empty bars put in (everything from `atBar` on moves later), or bars taken out (what follows moves earlier)
    void insertEmptyBars(int atBar, int count);
    void takeBarsOut(int fromBar, int count);
    void addBarsHere(int atBar, int count);   // 1.41: empty bars in the sketch, in the section where they land
    void askInsertBars(bool atStart);
    void askTakeBarsOut();
    void moveTo(double beat);   // 1.25: a click on a bar of any timeline: the playback goes there
    void tapTempo();                                    // 1.15
    bool songUnsaved() const;
    void askBeforeClosing(std::function<void()> quit);   // 1.14: the app: save the song first?
    void showKeyCard(int fromBar, int toBar);   // -1, -1 = the whole song
    void showCloseUp(int part, int bar);        // one bar of one instrument, in its own window
    void showOverlay(std::unique_ptr<Overlay>);
    void licenceChanged();   // 1.85: activated or freed: the licence card comes back if Batuta isn't activated here
    bool activated = true;
    friend void openMixFine(BatutaEditor&, int idea, int si);
    void openFileChooser();
    void importFileChooser();      // add a MIDI file to this song (at the playhead, or the bars you picked)
    void playFrom(double beat);
    void meterMenu(juce::Rectangle<float> where, int bar);   // 1.2: time signature from a bar (0: the whole song)
    void togglePlay();
    void toggleRec();
    void recMenu(juce::Rectangle<float> where);
    void showMenu(juce::PopupMenu& m, juce::Rectangle<float> where, std::function<void(int)> done);
    void showMenuAt(juce::PopupMenu& m, juce::Rectangle<int> screen, std::function<void(int)> done);   // 1.84.8
    juce::Rectangle<int> toScreen(juce::Rectangle<float> r, juce::Component* from) const;
    void doUndo(); void doRedo();
    void songMenu(juce::Rectangle<float> where);
    void learnTempo();             // LEARN TEMPO MAP (or stop it)
    void saveTempoMap();           // tempo, time signatures and the sections as markers, for Logic
    void learnMarkersChooser();    // sections from a MIDI file with Logic's markers
    void showSetup();              // Set up Logic: the template and the steps

    // 1.9 the hall behind every place: where the camera looks (in the photo, 1536 x 1024), how lit it is
    struct Cam { float cx = 768, cy = 520, z = 1, dim = 0, cool = 0; };
    Cam cam, camTarget;
    juce::Point<float> hallPoint(float ix, float iy) const { const float k = (float) W / 1536.0f * cam.z; return {W * 0.5f + (ix - cam.cx) * k, 404.0f + (iy - cam.cy) * k}; }
    void drawHall(juce::Graphics&);
    // 1.30: the Stage's look (skin): 0 the hall (the photo, later the render), 1 the logo stage. Kept for next time.
    int stageSkin = 0;
    void setStageSkin(int s);
    juce::Point<float> pinOf(int p) const;      // where a player is, in the picture (1536 x 1024), on this skin
    char labelSideOf(int p) const;              // which side its name tag goes
    juce::Rectangle<float> podiumPic() const;   // the conductor's stand, in the picture
    theme::LookAndFeel lnf;
    // 1.5: the button-by-button check
    View* auditView(int i) { return i >= 0 && i < (int) views.size() ? views[(size_t) i].get() : nullptr; }
    std::vector<Hit>* auditHeaderHits();
    Overlay* auditOverlay();
    void auditCloseOverlay();
private:
    // a click anywhere in Batuta takes the keyboard from Logic, so Delete, the arrows and Cmd+Z
    // reach Batuta (in Logic they would edit Logic's regions instead)
    struct FocusOnClick : juce::MouseListener {
        juce::Component& owner;
        explicit FocusOnClick(juce::Component& c) : owner(c) {}
        void mouseDown(const juce::MouseEvent& e) override {
            if (e.eventComponent != nullptr && e.eventComponent != &owner && e.eventComponent->getWantsKeyboardFocus()) return;   // a text field keeps it
            if (!owner.hasKeyboardFocus(true)) owner.grabKeyboardFocus();
        }
    };
    FocusOnClick focusOnClick {*this};
    std::unique_ptr<Content> content;
    std::vector<std::unique_ptr<View>> views;
    int current = 3;
    juce::String toastText; juce::uint32 toastUntil = 0;
    std::unique_ptr<juce::FileChooser> chooser;
    static juce::File songsFolder() { return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Songs"); }   // 1.13
    juce::TooltipWindow tips {nullptr, 600};
    void timerCallback() override;
    friend 
class Content;
};
void openMixFine(BatutaEditor&, int idea, int si);   // 1.23: the Mixer's 24-track window
void setMixerMeterFake(std::function<float(int)> f);
void setMixFinePercFirst(bool);   // 1.70: screenshots   // 1.70: screenshots: the meters' levels in dB, by key
