#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Midnight Coral. One rule everywhere: audio is cyan, MIDI is coral.
// Instruments get colours by family: strings warm corals, woodwinds greens,
// brass golds, keys and percussion violets, voices pinks.
namespace theme {
inline const juce::Colour bg      {0xff120A06};
inline const juce::Colour bg2     {0xff1A0F0A};
inline const juce::Colour panel   {0xff21140D};
inline const juce::Colour panel2  {0xff2A1A11};
inline const juce::Colour raised  {0xff352218};
inline const juce::Colour lane    {0xff160D08};
inline const juce::Colour line    {0xff2E2016};
inline const juce::Colour line2   {0xff4A3526};
inline const juce::Colour text    {0xffF3EADF};
inline const juce::Colour muted   {0xffD9CDBF};
inline const juce::Colour dim     {0xffB5A79A};
inline const juce::Colour faint   {0xff8C7E72};
inline const juce::Colour audio   {0xff4FD8FF};   // cyan: your sound
inline const juce::Colour midi    {0xffFF7A66};   // coral: the notes
inline const juce::Colour ink     {0xff1A0F0A};
inline const juce::Colour rec     {0xffFF5C5C};
inline const juce::Colour ok      {0xff3EE8A0};
inline const juce::Colour review  {0xffFF3D5E};   // notes to check, in review mode
inline const juce::Colour amber   {0xffE8B66B};   // 1.9: what's on
inline const juce::Colour quiet   {0xff4E3E33};   // notes that are not in focus
// legacy voice palette (top to bass)
inline const juce::Colour voices[4] = {juce::Colour(0xffFF7A66), juce::Colour(0xffFFB38A), juce::Colour(0xffFF8FB1), juce::Colour(0xffFFD07A)};

enum class Weight { Regular, Medium, Semibold };
juce::Font ui(float size, Weight w = Weight::Regular);
inline juce::Font ui(float size, bool bold) { return ui(size, bold ? Weight::Semibold : Weight::Regular); }
juce::Font mono(float size);
juce::Font caps(float size);   // spaced small caps for section titles
float textWidth(const juce::Font& f, const juce::String& s);

juce::Colour instrumentColour(const juce::String& instrumentId);
juce::Colour seatColour(const juce::String& seatId, const juce::String& instrumentId);
juce::String pitchName(int midi);

juce::Path svgPath(const char* d, juce::Rectangle<float> into, float viewBox = 24.0f);   // icon in a 24x24 box
void strokeIcon(juce::Graphics&, const char* d, juce::Rectangle<float> into, juce::Colour c, float thickness = 1.7f);
void label(juce::Graphics&, const juce::String& caption, juce::Rectangle<float> r, float size, juce::Colour c,
           juce::Justification j = juce::Justification::centredLeft, Weight w = Weight::Regular);
inline void label(juce::Graphics& g, const juce::String& c, juce::Rectangle<float> r, float size, juce::Colour col,
                  juce::Justification j, bool bold) { label(g, c, r, size, col, j, bold ? Weight::Semibold : Weight::Regular); }
void sectionTitle(juce::Graphics&, const juce::String& caption, juce::Rectangle<float> r);
// 1.24: a label that never cuts its words: a little smaller first (down to minSize), then on two lines if the box
// is tall enough, and only then "..." (the box too small for anything)
void labelFit(juce::Graphics&, const juce::String& caption, juce::Rectangle<float> r, float size, float minSize, juce::Colour c,
              juce::Justification j = juce::Justification::centredLeft, Weight w = Weight::Regular);
void card(juce::Graphics&, juce::Rectangle<float> r, float radius = 14.0f, bool raisedLook = false);
void glow(juce::Graphics&, juce::Rectangle<float> r, float radius, juce::Colour c, float strength = 1.0f);
void dashedRect(juce::Graphics&, juce::Rectangle<float> r, float radius, juce::Colour c, float thickness, float dash = 6.0f);
void drawLogo(juce::Graphics&, juce::Rectangle<float> r);   // A1: wave turning into rising note bars

// ---- v3 "atmosphere": wide display type, glass, chips, the light sculpture
juce::Font zetta(float size, bool thin = false, float tracking = 0.2f);   // 1.1: small labels in Inter (readable); the logo uses logoFont
juce::Font logoFont(float size, bool thin = false, float tracking = 0.2f); // Lexend Zetta, wide: only the logo
juce::String sentence(const juce::String&);   // "SNAP 1/16" -> "Snap 1/16", "DRAG MIDI" -> "Drag MIDI" (text already in lower case is kept)
void heading(juce::Graphics&, const juce::String& t, juce::Rectangle<float> r, float size = 17.0f, juce::Colour c = text, juce::Justification j = juce::Justification::centredLeft);
void spaced(juce::Graphics&, const juce::String& t, juce::Rectangle<float> r, const juce::Font& f, juce::Colour c,
            juce::Justification j = juce::Justification::centred, juce::Colour glowColour = {}, int glowRadius = 0);
void glassPanel(juce::Graphics&, juce::Rectangle<float> r, float radius = 26.0f);
void track(juce::Graphics&, juce::Rectangle<float> r, float radius = 11.0f);
enum class ChipStyle { Off, On, Cyan, Ghost, Amber };
void chip(juce::Graphics&, juce::Rectangle<float> r, const juce::String& t, ChipStyle st, bool hover = false, float radius = 9.0f, float textSize = 9.0f);
void plinth(juce::Graphics&, juce::Rectangle<float> r);
void sculpture(juce::Graphics&, juce::Point<float> origin, float scale = 1.0f);   // 420 x 150 at scale 1
void backdrop(juce::Graphics&, float w, float h, bool hero);
void playButton(juce::Graphics&, juce::Point<float> centre, float radius, bool playing, bool hover);

class LookAndFeel : public juce::LookAndFeel_V4 {
public:
    LookAndFeel();
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return ui(13.5f, Weight::Medium); }
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override { return ui(13.5f); }
    void drawPopupMenuBackground(juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                           bool hasSubMenu, const juce::String& text, const juce::String& shortcutKeyText, const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader(juce::Graphics&, const juce::Rectangle<int>& area, const juce::String& sectionName) override;
    void getIdealPopupMenuItemSize(const juce::String& text, bool isSeparator, int standardMenuItemHeight, int& idealWidth, int& idealHeight) override;
    int getPopupMenuBorderSize() override { return 7; }
    int getMenuWindowFlags() override { return 0; }
    juce::Font getLabelFont(juce::Label&) override { return ui(13.0f); }
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font&) override;
    void drawTooltip(juce::Graphics&, const juce::String&, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds(const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawCallOutBoxBackground(juce::CallOutBox&, juce::Graphics&, const juce::Path&, juce::Image&) override;
    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool down) override;
};
}

// 1.24: the typography check. Every text Batuta draws goes through these: with BATUTA_TYPO set (the audit), a text that
// doesn't fit its box is reported (cut off with "...", squeezed narrower than its font, or taller than its box)
namespace typo {
extern int quiet; struct Quiet { Quiet() { ++quiet; } ~Quiet() { --quiet; } };   // 1.24: a deliberate "..." (a narrow block, the whole name on hover)
extern bool on;
void site(const char* file, int line);
void check(const juce::Font& f, const juce::String& t, float w, float h, int lines, float minScale, bool fitted);
void frame(const void* who);
void box(const juce::Graphics& g, juce::Rectangle<float> r, const juce::String& what);   // 1.70: a button's box: two that overlap are reported
inline bool visible(const juce::Graphics& g, juce::Rectangle<float> r) { return g.getClipBounds().toFloat().intersects(r); }   // hidden or clipped away: not checked   // 1.70: a new paint: the texts drawn from here are checked against each other (overlaps)
void drawn(const juce::Graphics& g, const juce::Font& f, const juce::String& t, juce::Rectangle<float> r, juce::Justification j, int lines);
}
template <typename R>
inline void tDrawText(juce::Graphics& g, const juce::String& t, R r, juce::Justification j, bool ellipses = true) {
    if (typo::on && typo::visible(g, r.toFloat())) { typo::check(g.getCurrentFont(), t, (float) r.getWidth(), (float) r.getHeight(), 1, 1.0f, false); typo::drawn(g, g.getCurrentFont(), t, r.toFloat(), j, 1); }
    g.drawText(t, r, j, ellipses);
}
inline void tDrawText(juce::Graphics& g, const juce::String& t, int x, int y, int w, int h, juce::Justification j, bool ellipses = true) {
    if (typo::on && typo::visible(g, juce::Rectangle<int>(x, y, w, h).toFloat())) { typo::check(g.getCurrentFont(), t, (float) w, (float) h, 1, 1.0f, false); typo::drawn(g, g.getCurrentFont(), t, juce::Rectangle<int>(x, y, w, h).toFloat(), j, 1); }
    g.drawText(t, x, y, w, h, j, ellipses);
}
// 1.70: text is never squeezed narrower and never shrunk to an odd size: it keeps its font, wraps onto the lines it was
// given, and only a text with no room left ends in "..." (which the typography check reports, so the layout gets fixed)
inline void tDrawFittedText(juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, juce::Justification j, int lines, float minScale = 0.0f) {
    juce::ignoreUnused(minScale);
    if (typo::on && typo::visible(g, r.toFloat())) { typo::check(g.getCurrentFont(), t, (float) r.getWidth(), (float) r.getHeight(), lines, 1.0f, true); typo::drawn(g, g.getCurrentFont(), t, r.toFloat(), j, lines); }
    if (lines > 1) {   // room for its lines at its own size (JUCE would otherwise make the font smaller)
        const int need = (int) std::ceil(g.getCurrentFont().getHeight() * (float) lines) + 1;
        if (r.getHeight() < need) r = j.testFlags(juce::Justification::top) ? r.withHeight(need) : j.testFlags(juce::Justification::bottom) ? r.withTop(r.getBottom() - need) : r.withSizeKeepingCentre(r.getWidth(), need);
    }
    g.drawFittedText(t, r, j, lines, 1.0f);
}
inline void tDrawFittedText(juce::Graphics& g, const juce::String& t, int x, int y, int w, int h, juce::Justification j, int lines, float minScale = 0.0f) {
    tDrawFittedText(g, t, juce::Rectangle<int>(x, y, w, h), j, lines, minScale);
}
// 1.70: where each text is drawn, for the typography check's report
#define tDrawText(...) (typo::site(__FILE__, __LINE__), tDrawText(__VA_ARGS__))
#define tDrawFittedText(...) (typo::site(__FILE__, __LINE__), tDrawFittedText(__VA_ARGS__))
