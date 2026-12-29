#include "Theme.h"
#include <set>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "BinaryData.h"
#include <map>

namespace theme {

namespace {
struct Faces {
    juce::Typeface::Ptr regular, medium, semibold, monoFace, zettaThin, zettaLight;
    Faces() {
        zettaThin  = juce::Typeface::createSystemTypefaceFor(BinaryData::LexendZetta200_ttf, (size_t)BinaryData::LexendZetta200_ttfSize);
        zettaLight = juce::Typeface::createSystemTypefaceFor(BinaryData::LexendZetta300_ttf, (size_t)BinaryData::LexendZetta300_ttfSize);
        regular  = juce::Typeface::createSystemTypefaceFor(BinaryData::InterRegular_ttf, (size_t)BinaryData::InterRegular_ttfSize);
        medium   = juce::Typeface::createSystemTypefaceFor(BinaryData::InterMedium_ttf, (size_t)BinaryData::InterMedium_ttfSize);
        semibold = juce::Typeface::createSystemTypefaceFor(BinaryData::InterSemiBold_ttf, (size_t)BinaryData::InterSemiBold_ttfSize);
        monoFace = juce::Typeface::createSystemTypefaceFor(BinaryData::JetBrainsMonoMedium_ttf, (size_t)BinaryData::JetBrainsMonoMedium_ttfSize);
    }
};
Faces& faces() { static Faces f; return f; }
}

juce::Font ui(float size, Weight w) {
    auto& f = faces();
    auto face = w == Weight::Semibold ? f.semibold : w == Weight::Medium ? f.medium : f.regular;
    // 1.70: every text on the one type scale of the mockups (tiny 9, small 10.5, body 12, top bar 13, heading 15, title 20):
    // before, screens had 8.5, 10, 11, 11.5, 12.5, 13.5, 14.5, 16, 18, 21 side by side
    // 1.70.1: two sizes only, as you asked: titles 15, everything else 12 (the very big numbers, the tap tempo's BPM and the
    // Live screen's section name, stay big)
    size = size <= 13.5f ? 12.0f : size <= 22.0f ? 15.0f : size;
    // Inter is drawn a touch tighter at display sizes
    return juce::Font(juce::FontOptions(face).withHeight(size * 1.2f).withKerningFactor(size >= 18 ? -0.02f : 0.0f));
}

juce::Font mono(float size) {
    size = size <= 22.0f ? 12.0f : size;   // 1.70.1: numbers at the one text size, 12
    return juce::Font(juce::FontOptions(faces().monoFace).withHeight(size * 1.2f));
}

juce::Font caps(float size) { return juce::Font(juce::FontOptions(faces().semibold).withHeight(size * 1.2f + 1.0f).withKerningFactor(0.04f)); }

float textWidth(const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth(f, s); }

juce::Font logoFont(float size, bool thin, float tracking) {
    return juce::Font(juce::FontOptions(thin ? faces().zettaThin : faces().zettaLight).withHeight(size * 1.25f).withKerningFactor(tracking));
}
// small labels: Inter Medium, a little tracking, at a size you can read (the old wide face ran very small)
float kZettaSize = 12.0f;   // 1.70.1: the capitals labels at the one text size
juce::Font zetta(float size, bool, float tracking) {
    // 1.70: the labels in Lexend Zetta, 7, with their spacing, as the approved mockups (Labels 7 in the type scale; at most 2.1 px between letters, as the mockups)
    // 1.70: one size, and two spacings only (before, each label had its own): the labels and kickers 2.1 px between letters,
    // the short labels of a narrow column (a lane's name, a strip's name) 0.9 px
    juce::ignoreUnused(size);
    // the short capitals of a narrow column (a lane's name, a strip's, DRAW, PLAYING): Inter capitals at the same 12 (Lexend
    // Zetta is a wide face: at 12 these no longer fit their columns)
    if (tracking < 0.15f) return ui(12.0f, Weight::Semibold).withExtraKerningFactor(0.02f);
    return juce::Font(juce::FontOptions(faces().zettaLight).withHeight(kZettaSize * 1.25f).withKerningFactor(0.12f));
}
juce::String sentence(const juce::String& in) {
    if (in.isEmpty() || in != in.toUpperCase()) return in;   // already has lower case: as written
    static const juce::StringArray keep {"MIDI", "CC", "CC1", "CC11", "CC64", "BPM", "UACC", "LFO", "OK", "II", "III", "IV", "VI", "VII", "XML", "DAW", "PDF", "MS", "DB", "ID"};
    static const juce::StringArray title {"LOGIC", "SONOTATION", "BATUTA", "SYMPHONY", "SERIES", "MUSICXML", "SIBELIUS", "DORICO", "MUSESCORE", "KONTAKT", "LIVE:",
                                          "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYDIAN", "LOCRIAN", "AEOLIAN", "IONIAN", "SPITFIRE", "CINEMATIC", "STUDIO"};
    juce::String out;
    auto words = juce::StringArray::fromTokens(in, " ", "");
    for (int i = 0; i < words.size(); ++i) {
        juce::String w = words[i];
        juce::String core = w.retainCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
        bool letters = false, digits = false; for (auto c : core) { if (juce::CharacterFunctions::isDigit(c)) digits = true; else letters = true; }
        if (w == "MUSICXML" || w == juce::String::fromUTF8("MUSICXML\xe2\x80\xa6")) w = w.replace("MUSICXML", "MusicXML");
        else if (keep.contains(core) || (digits && core.length() <= 3 && !w.startsWith("8V"))) {}           // CC1, 1/16, C-1, A2
        else if (core.length() == 1 && letters && w.length() <= 3 && i > 0) {}                              // a note name: F, F♯, B♭
        else if (title.contains(core)) w = w.substring(0, 1) + w.substring(1).toLowerCase();
        else w = w.toLowerCase();
        out << (i ? " " : "") << w;
    }
    // the first letter (after a symbol like + or an arrow) in capitals
    for (int i = 0; i < out.length(); ++i) if (juce::CharacterFunctions::isLetter(out[i])) { out = out.substring(0, i) + out.substring(i, i + 1).toUpperCase() + out.substring(i + 1); break; }
    return out;
}
void heading(juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, float size, juce::Colour c, juce::Justification j) {
    size = size >= 18.0f ? 20.0f : 15.0f;   // 1.70: the type scale: a title 20, a heading 15
    g.setColour(c); g.setFont(ui(size, Weight::Semibold));
    tDrawFittedText(g, sentence(t), r.toNearestInt(), j, 1, 0.85f);
}

void spaced(juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, const juce::Font& f, juce::Colour c,
            juce::Justification j, juce::Colour glowColour, int glowRadius) {
    juce::GlyphArrangement ga;
    ga.addFittedText(f, t, r.getX(), r.getY(), r.getWidth(), r.getHeight(), j, 1, 1.0f);
    juce::Path p; ga.createPath(p);
    if (glowRadius > 0 && !glowColour.isTransparent()) juce::DropShadow(glowColour, glowRadius, {0, 0}).drawForPath(g, p);
    g.setColour(c); g.fillPath(p);
}

void glassPanel(juce::Graphics& g, juce::Rectangle<float> r, float radius) {
    // 1.70: a panel as the approved mockups: solid, warm, a fine edge (no more glass)
    radius = juce::jmin(radius, 10.0f);
    juce::DropShadow(juce::Colours::black.withAlpha(0.4f), 30, {0, 10}).drawForRectangle(g, r.toNearestInt());
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1A110B), 0, r.getY(), juce::Colour(0xff120B07), 0, r.getBottom(), false));
    g.fillRoundedRectangle(r, radius);
    g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.10f));
    g.drawRoundedRectangle(r.reduced(0.5f), radius, 1.0f);
}

void track(juce::Graphics& g, juce::Rectangle<float> r, float radius) {
    // 1.70: the well behind a switch: dark, a faint edge
    radius = juce::jmin(radius, 8.0f);
    g.setColour(juce::Colours::black.withAlpha(0.3f)); g.fillRoundedRectangle(r, radius);
    g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.08f)); g.drawRoundedRectangle(r.reduced(0.5f), radius, 1.0f);
}

void chip(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, ChipStyle st, bool hover, float radius, float textSize) {
    // 1.70: the buttons of the approved mockups. Off: a faint fill and edge; On (and a switch that is on): cream;
    // Ghost: an unselected part of a switch; Amber: Drag MIDI
    radius = juce::jmin(radius, 6.0f);
    if (typo::on) typo::box(g, r, t);
    const juce::Colour cream {0xffE9DFD2}, edge = juce::Colour(0xffFAD9BB);
    switch (st) {
        case ChipStyle::Cyan:
        case ChipStyle::On:
            g.setColour(hover ? juce::Colour(0xffF6EDE2) : cream); g.fillRoundedRectangle(r, radius);
            break;
        case ChipStyle::Amber:
            g.setColour(hover ? amber.brighter(0.08f) : amber); g.fillRoundedRectangle(r, radius);
            break;
        case ChipStyle::Off:
            g.setColour(juce::Colours::white.withAlpha(hover ? 0.07f : 0.03f)); g.fillRoundedRectangle(r, radius);
            g.setColour(edge.withAlpha(hover ? 0.32f : 0.18f)); g.drawRoundedRectangle(r.reduced(0.5f), radius, 1.0f);
            break;
        case ChipStyle::Ghost:
            if (hover) { g.setColour(juce::Colours::white.withAlpha(0.06f)); g.fillRoundedRectangle(r, radius); }
            break;
    }
    if (t.isNotEmpty()) {
        const bool on = st == ChipStyle::On || st == ChipStyle::Cyan || st == ChipStyle::Amber;
        const juce::Colour c = on ? juce::Colour(0xff1A0F0A) : st == ChipStyle::Ghost ? juce::Colour(hover ? 0xffE9DFD2 : 0xffB5A79A) : juce::Colour(hover ? 0xffF3EADF : 0xffE9DFD2);
        bool word = false; int letters = 0; for (auto ch : t) if (juce::CharacterFunctions::isLetterOrDigit(ch)) { if (++letters >= 2) { word = true; break; } }
        const float rh = r.getHeight();
        const float h = !word ? juce::jlimit(12.0f, 14.0f, textSize * 1.3f + 2.6f) : rh >= 19 ? 12.0f : 10.5f;   // the type scale: buttons 12, small 10.5
        g.setColour(c); g.setFont(ui(h, on ? Weight::Semibold : Weight::Regular));
        tDrawFittedText(g, sentence(t), r.reduced(r.getWidth() < 26 ? 1.0f : 4.0f, 0).toNearestInt(), juce::Justification::centred, 1, 0.8f);   // a small square button (M, S): its letter has the room
    }
}

void plinth(juce::Graphics& g, juce::Rectangle<float> r) {
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    juce::Path p;
    p.startNewSubPath(x + 70, y + 2); p.lineTo(x + w - 70, y + 2);
    p.cubicTo(x + w - 54, y + 2, x + w - 46, y + 10, x + w - 40, y + 24);
    p.lineTo(x + w - 20, y + h - 10);
    p.cubicTo(x + w - 17, y + h - 4, x + w - 21, y + h, x + w - 28, y + h);
    p.lineTo(x + 28, y + h);
    p.cubicTo(x + 21, y + h, x + 17, y + h - 4, x + 20, y + h - 10);
    p.lineTo(x + 40, y + 24);
    p.cubicTo(x + 46, y + 10, x + 54, y + 2, x + 70, y + 2);
    p.closeSubPath();
    juce::DropShadow(juce::Colours::black.withAlpha(0.6f), 30, {0, 12}).drawForPath(g, p);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xf22A3B60), 0, y, juce::Colour(0xfa0E182C), 0, y + h, false));
    g.fillPath(p);
    g.setColour(juce::Colour(0xffAAC4FF).withAlpha(0.18f)); g.strokePath(p, juce::PathStrokeType(1.0f));
    g.setColour(juce::Colours::white.withAlpha(0.22f)); g.fillRect(x + 72, y + 2.5f, w - 144, 1.0f);
}

void sculpture(juce::Graphics& g, juce::Point<float> o, float scale) {
    auto T = juce::AffineTransform::scale(scale).translated(o);
    juce::Path wave = juce::Drawable::parseSVGPath("M10 92 C 40 92, 52 52, 78 52 S 112 128, 140 118 S 176 60, 198 78 S 226 104, 244 96");
    wave.applyTransform(T);
    juce::Path bars;
    for (auto b : {juce::Rectangle<float>(268, 80, 34, 20), juce::Rectangle<float>(314, 56, 34, 20), juce::Rectangle<float>(360, 32, 34, 20)})
        bars.addRoundedRectangle(b.transformedBy(T), 10 * scale);
    // bloom: wide soft strokes, then the bright core
    for (int i = 4; i >= 1; --i) {
        g.setColour(audio.withAlpha(0.07f));
        g.strokePath(wave, juce::PathStrokeType(4.0f * scale + (float)i * 7.0f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    juce::DropShadow(midi.withAlpha(0.85f), (int)(26 * scale), {0, 0}).drawForPath(g, bars);
    const auto b0 = wave.getBounds();
    juce::ColourGradient cg(audio.withAlpha(0.0f), b0.getX(), 0, midi.brighter(0.4f), b0.getRight() + 20 * scale, 0, false);
    cg.addColour(0.35, audio); cg.addColour(0.75, juce::Colour(0xffBFF1FF)); cg.addColour(0.9, juce::Colour(0xffFFD9D1));
    g.setGradientFill(cg);
    g.strokePath(wave, juce::PathStrokeType(4.0f * scale, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(juce::Colour(0xffFF8E7C)); g.fillPath(bars);
    g.setColour(juce::Colour(0xffFFE1DA).withAlpha(0.8f));
    for (auto b : {juce::Rectangle<float>(272, 83, 26, 4), juce::Rectangle<float>(318, 59, 26, 4), juce::Rectangle<float>(364, 35, 26, 4)})
        g.fillRoundedRectangle(b.transformedBy(T), 2 * scale);
}

void backdrop(juce::Graphics& g, float w, float h, bool hero) {
    juce::ignoreUnused(hero);
    // the warm dark of the stage: a low glow where the take lives, a faint coral lift above
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1C0F09), w * 0.5f, h * 0.72f, juce::Colour(0xff0B0604), w * 0.5f + w * 0.75f, h * 0.72f, true));
    g.fillAll();
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3A1F12).withAlpha(0.85f), w * 0.5f, h * 0.80f, juce::Colour(0xff3A1F12).withAlpha(0.0f), w * 0.5f + 640, h * 0.80f, true));
    g.fillEllipse(w * 0.5f - 700, h * 0.80f - 300, 1400, 600);
    g.setGradientFill(juce::ColourGradient(audio.withAlpha(0.07f), w * 0.5f, h * 0.76f, audio.withAlpha(0.0f), w * 0.5f + 520, h * 0.76f, true));
    g.fillEllipse(w * 0.5f - 520, h * 0.76f - 140, 1040, 280);
    g.setGradientFill(juce::ColourGradient(midi.withAlpha(0.05f), w * 0.5f, h * 0.30f, midi.withAlpha(0.0f), w * 0.5f + 640, h * 0.30f, true));
    g.fillEllipse(w * 0.5f - 640, h * 0.30f - 260, 1280, 520);
    // top and bottom shade, like the mockups
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0A0604).withAlpha(0.75f), 0, 0, juce::Colour(0xff0A0604).withAlpha(0.0f), 0, 80, false));
    g.fillRect(0.0f, 0.0f, w, 80.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0A0604).withAlpha(0.0f), 0, h - 110, juce::Colour(0xff0A0604).withAlpha(0.85f), 0, h, false));
    g.fillRect(0.0f, h - 110, w, 110.0f);
}

void playButton(juce::Graphics& g, juce::Point<float> c, float radius, bool playing, bool hover) {
    // a squared beige button, like the mockups
    auto r = juce::Rectangle<float>(c.x - radius, c.y - radius, radius * 2, radius * 2).reduced(radius * 0.12f);
    g.setColour(hover ? juce::Colours::white : text); g.fillRoundedRectangle(r, 4.0f);
    g.setColour(juce::Colour(0xff1A0F0A));
    if (playing) { g.fillRoundedRectangle(c.x - 6, c.y - 7, 4.5f, 14, 1.0f); g.fillRoundedRectangle(c.x + 1.5f, c.y - 7, 4.5f, 14, 1.0f); }
    else { juce::Path t; t.addTriangle(c.x - 4.5f, c.y - 7.5f, c.x - 4.5f, c.y + 7.5f, c.x + 8, c.y); g.fillPath(t); }
}

juce::Colour instrumentColour(const juce::String& id) {
    static const std::map<juce::String, juce::uint32> c = {
        // strings: coral, amber, raspberry, plum
        {"violin", 0xffFF6B5E}, {"viola", 0xffFFBE5C}, {"cello", 0xffEC5A92}, {"contrabass", 0xffB45BC8},
        // woodwinds: greens and teals
        {"piccolo", 0xffE2F27A}, {"flute", 0xff9BEA6E}, {"oboe", 0xff3FD59B}, {"english-horn", 0xff2BBFA8},
        {"clarinet", 0xff8EE8D2}, {"bass-clarinet", 0xff3AA383}, {"bassoon", 0xff63B85A}, {"contrabassoon", 0xff3F8C4C},
        // brass: golds
        {"horn", 0xffFFD45E}, {"trumpet", 0xffFFF09A}, {"trombone", 0xffF29E38}, {"bass-trombone", 0xffD9822B}, {"tuba", 0xffB8702A},
        // keys and percussion: violets and blues
        {"harp", 0xffB69CFF}, {"piano", 0xff8C9BFF}, {"celesta", 0xffD7BCFF}, {"glockenspiel", 0xffEBD1FF}, {"organ", 0xff7F7BEA},
        {"marimba", 0xffC79DFF}, {"vibraphone", 0xffA3B4FF},
        // voices: pinks
        {"choir-soprano", 0xffFF8FB8}, {"choir-alto", 0xffFFB3CF}, {"choir-tenor", 0xffE5739F}, {"choir-bass", 0xffB8557F},
        {"guitar", 0xffFF9E7A}, {"bass-guitar", 0xffB45BC8}, {"synth", 0xff9FD0FF},
        // Sonotation's output: your lines and the parts it adds
        {"lead", 0xffFF7A66}, {"voice", 0xffFFC1B2}, {"bass", 0xffEC5A92}, {"harmony", 0xffFFBE5C}, {"pad", 0xff8C9BFF},
        {"counter", 0xff3EE8A0}, {"bassline", 0xffB45BC8}, {"alto", 0xffFFD45E}, {"tenor", 0xff9BEA6E}, {"choirbass", 0xffB8557F}};
    auto it = c.find(id);
    return it != c.end() ? juce::Colour(it->second) : midi;
}

juce::Colour seatColour(const juce::String& seat, const juce::String& instrument) {
    const juce::Colour c = instrumentColour(instrument);
    // a second chair of the same instrument (Violin II) gets a lighter, softer shade
    if (seat.endsWith("2")) return c.withRotatedHue(0.035f).withMultipliedSaturation(0.55f).brighter(0.25f);
    return c;
}

juce::String pitchName(int p) {
    static const char* n[] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return juce::String(n[((p % 12) + 12) % 12]) + juce::String(p / 12 - 1);
}

juce::Path svgPath(const char* d, juce::Rectangle<float> into, float viewBox) {
    juce::Path p = juce::Drawable::parseSVGPath(d);
    const float s = juce::jmin(into.getWidth(), into.getHeight()) / viewBox;
    p.applyTransform(juce::AffineTransform::scale(s).translated(into.getCentreX() - viewBox * s * 0.5f,
                                                               into.getCentreY() - viewBox * s * 0.5f));
    return p;
}

void strokeIcon(juce::Graphics& g, const char* d, juce::Rectangle<float> into, juce::Colour c, float thickness) {
    g.setColour(c);
    g.strokePath(svgPath(d, into), juce::PathStrokeType(thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void label(juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, float size, juce::Colour c,
           juce::Justification j, Weight w) {
    // 1.24: labels on one scale (before: 9, 9.5, 10, 10.5, 11, 11.5... each screen its own)
    size = size <= 9.5f ? 9.0f : size <= 11.0f ? 10.5f : size <= 12.5f ? 12.0f : size < 14.0f ? 13.0f : size;   // 1.70: the type scale (9, 10.5, 12, 13)
    g.setColour(c);
    g.setFont(ui(size, w));
    tDrawText(g, t, r, j, true);
}

void labelFit(juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, float size, float minSize, juce::Colour c,
              juce::Justification j, Weight w) {
    g.setColour(c);
    // 1.70: only the sizes of the type scale (before: any half point between, so neighbours came out 11.5, 10, 9.5...)
    const float scale[] = {20.0f, 15.0f, 13.0f, 12.0f, 10.5f, 9.0f};
    float smallest = size;
    for (float s : scale) if (s <= size + 0.01f && s >= minSize - 0.6f) {
        smallest = s;
        if (textWidth(ui(s, w), t) <= r.getWidth()) { g.setFont(ui(s, w)); tDrawText(g, t, r, j, true); return; }
    }
    minSize = smallest;
    const auto f = ui(minSize, w);
    if (r.getHeight() >= f.getHeight() * 2.0f - 1.0f) {
        g.setFont(f);
        const auto vj = juce::Justification((j.getOnlyHorizontalFlags()) | juce::Justification::verticallyCentred);
        tDrawFittedText(g, t, r.toNearestInt(), vj, 2, 1.0f);
        return;
    }
    g.setFont(f); tDrawText(g, t, r, j, true);
}

void sectionTitle(juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r) {
    g.setColour(muted);
    g.setFont(ui(12.0f, Weight::Semibold));   // 1.70: a section's title: 12, bold, light
    g.setColour(juce::Colour(0xffE9DFD2));
    tDrawText(g, sentence(t), r, juce::Justification::centredLeft);
}

void card(juce::Graphics& g, juce::Rectangle<float> r, float radius, bool raisedLook) {
    juce::ignoreUnused(raisedLook);
    glassPanel(g, r, juce::jmin(radius, 8.0f));
}

void glow(juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour c, float strength) {
    for (int i = 3; i >= 1; --i) {
        g.setColour(c.withAlpha(0.06f * strength * (float)(4 - i)));
        g.drawRoundedRectangle(r.expanded((float)i * 2.0f), radius + (float)i * 2.0f, 2.0f);
    }
}

void dashedRect(juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour c, float thickness, float dash) {
    juce::Path p; p.addRoundedRectangle(r, radius);
    juce::Path d; const float dashes[] = {dash, dash * 0.8f};
    juce::PathStrokeType(thickness).createDashedStroke(d, p, dashes, 2);
    g.setColour(c); g.fillPath(d);
}

void drawLogo(juce::Graphics& g, juce::Rectangle<float> r) {
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1D3260), r.getX(), r.getY(), juce::Colour(0xff121F3C), r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle(r, r.getWidth() * 15.0f / 64.0f);
    g.setColour(juce::Colours::white.withAlpha(0.07f));
    g.drawRoundedRectangle(r.reduced(0.5f), r.getWidth() * 15.0f / 64.0f, 1.0f);
    auto inner = r.reduced(r.getWidth() * 0.1f);
    const float s = inner.getWidth() / 64.0f;
    auto T = juce::AffineTransform::scale(s).translated(inner.getX(), inner.getY());
    juce::Path wave = juce::Drawable::parseSVGPath("M5 34 C 8.5 13, 14 13, 17 32 C 19.5 47, 24.5 47, 27 34");
    wave.applyTransform(T);
    g.setColour(audio);
    g.strokePath(wave, juce::PathStrokeType(7.0f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(midi);
    const float bars[3][2] = {{30, 34}, {41, 25}, {52, 16}};
    for (auto& b : bars)
        g.fillRoundedRectangle(juce::Rectangle<float>(b[0], b[1], 10, 9).transformedBy(T), 4.5f * s);
}

LookAndFeel::LookAndFeel() {
    setColour(juce::ComboBox::backgroundColourId, panel2);
    setColour(juce::ComboBox::outlineColourId, line2);
    setColour(juce::ComboBox::textColourId, text);
    setColour(juce::ComboBox::arrowColourId, muted);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colours::transparentBlack);   // rounded, drawn below
    setColour(juce::PopupMenu::textColourId, text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colours::white.withAlpha(0.07f));
    setColour(juce::PopupMenu::highlightedTextColourId, text);
    setColour(juce::PopupMenu::headerTextColourId, dim);
    setColour(juce::TooltipWindow::backgroundColourId, juce::Colour(0xff1A110B));
    setColour(juce::TooltipWindow::textColourId, juce::Colour(0xffE9DFD2));
    setColour(juce::TooltipWindow::outlineColourId, juce::Colour(0xffFAD9BB).withAlpha(0.14f));
    setColour(juce::Label::textColourId, text);
    setColour(juce::Label::textWhenEditingColourId, text);
    // 1.70: a text field as the mockups: a dark well, a faint warm edge, gold when typing
    setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff0D0805));
    setColour(juce::TextEditor::textColourId, juce::Colour(0xffE9DFD2));
    setColour(juce::TextEditor::highlightColourId, amber.withAlpha(0.3f));
    setColour(juce::TextEditor::highlightedTextColourId, juce::Colour(0xffF3EADF));
    setColour(juce::TextEditor::outlineColourId, juce::Colour(0xffFAD9BB).withAlpha(0.14f));
    setColour(juce::TextEditor::focusedOutlineColourId, amber.withAlpha(0.7f));
    setColour(juce::CaretComponent::caretColourId, amber);
    setColour(juce::ScrollBar::thumbColourId, line2);
}

juce::Typeface::Ptr LookAndFeel::getTypefaceForFont(const juce::Font& f) {
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName()) return ui(13).getTypefacePtr();
    return LookAndFeel_V4::getTypefaceForFont(f);
}

void LookAndFeel::drawComboBox(juce::Graphics& g, int w, int h, bool down, int, int, int, int, juce::ComboBox& box) {
    // 1.70: a drop-down as the mockups: a dark well, a faint edge, a grey arrow
    auto r = juce::Rectangle<float>(0, 0, (float)w, (float)h).reduced(0.5f);
    g.setColour(juce::Colours::black.withAlpha(0.25f)); g.fillRoundedRectangle(r, 7.0f);
    g.setColour(juce::Colour(0xffFAD9BB).withAlpha(down || box.isMouseOver() ? 0.28f : 0.14f)); g.drawRoundedRectangle(r, 7.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float)w - 18, ay = h * 0.5f;
    arrow.startNewSubPath(ax - 3.5f, ay - 1.5f); arrow.lineTo(ax, ay + 2); arrow.lineTo(ax + 3.5f, ay - 1.5f);
    g.setColour(juce::Colour(0xff8C7E72));
    g.strokePath(arrow, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& l) {
    l.setBounds(12, 1, box.getWidth() - 36, box.getHeight() - 2);
    l.setFont(getComboBoxFont(box));
}

// 1.70: the menus in the new look: the panels' dark warm glass, Inter 12, the picked item with a gold tick, topics' values
// in amber, headers in Lexend Zetta caps
void LookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int w, int h) {
    auto r = juce::Rectangle<float>(0, 0, (float)w, (float)h).reduced(0.5f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1A110B), 0, 0, juce::Colour(0xff120B07), 0, (float)h, false));
    g.fillRoundedRectangle(r, 10.0f);
    g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.12f));
    g.drawRoundedRectangle(r, 10.0f, 1.0f);
}

void LookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked,
                                    bool hasSubMenu, const juce::String& t, const juce::String& shortcut, const juce::Drawable*, const juce::Colour* tc) {
    auto r = area.toFloat();
    if (isSeparator) {
        g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.08f));
        g.fillRect(r.getX() + 12, r.getCentreY(), r.getWidth() - 24, 1.0f);
        return;
    }
    auto box = r.reduced(6, 1);
    if (isHighlighted && isActive) { g.setColour(juce::Colours::white.withAlpha(0.07f)); g.fillRoundedRectangle(box, 6); }
    if (isTicked) {   // a gold tick
        juce::Path p; const float x = box.getX() + 10, y = box.getCentreY();
        p.startNewSubPath(x, y); p.lineTo(x + 3, y + 3); p.lineTo(x + 8.5f, y - 3.5f);
        g.setColour(amber); g.strokePath(p, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const juce::Colour c = !isActive ? juce::Colour(0xff8C7E72).withAlpha(0.7f) : tc != nullptr ? *tc : (isHighlighted ? juce::Colour(0xffF3EADF) : juce::Colour(0xffE9DFD2));
    g.setColour(c); g.setFont(ui(12.0f, isTicked ? Weight::Medium : Weight::Regular));
    const float right = shortcut.isNotEmpty() ? 22.0f + textWidth(hasSubMenu ? ui(10.5f) : mono(9.5f), shortcut) + (hasSubMenu ? 18.0f : 0.0f) : hasSubMenu ? 26.0f : 12.0f;
    auto tr = box.withTrimmedLeft(26).withTrimmedRight(right);
    tDrawText(g, t, tr.toNearestInt(), juce::Justification::centredLeft, true);   // never squeezed
    if (shortcut.isNotEmpty()) {   // 1.70: on a topic (a submenu), what is on now, in amber
        if (hasSubMenu) { g.setColour(amber); g.setFont(ui(10.5f)); tDrawText(g, shortcut, box.withTrimmedRight(26), juce::Justification::centredRight); }
        else { g.setColour(juce::Colour(0xff8C7E72)); g.setFont(mono(9.5f)); tDrawText(g, shortcut, box.withTrimmedRight(12), juce::Justification::centredRight); }
    }
    if (hasSubMenu) {
        juce::Path p; const float x = box.getRight() - 13, y = box.getCentreY();
        p.startNewSubPath(x - 2, y - 3.5f); p.lineTo(x + 1.5f, y); p.lineTo(x - 2, y + 3.5f);
        g.setColour(isHighlighted ? juce::Colour(0xffF3EADF) : juce::Colour(0xff8C7E72));
        g.strokePath(p, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void LookAndFeel::drawPopupMenuSectionHeader(juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name) {
    g.setColour(juce::Colour(0xffB5A79A)); g.setFont(zetta(7, false, 0.24f));
    tDrawText(g, name.toUpperCase(), area.withTrimmedLeft(32).withTrimmedRight(16).withTrimmedTop(6), juce::Justification::centredLeft, true);
}

void LookAndFeel::getIdealPopupMenuItemSize(const juce::String& t, bool isSeparator, int, int& w, int& h) {
    if (isSeparator) { w = 60; h = 9; return; }
    h = 28;
    w = (int)textWidth(ui(12.0f, Weight::Medium), t) + 96;   // room for the tick, a value or a shortcut, the arrow
}

void LookAndFeel::drawTooltip(juce::Graphics& g, const juce::String& t, int w, int h) {
    auto r = juce::Rectangle<float>(0, 0, (float)w, (float)h);
    g.setColour(juce::Colour(0xff1A110B)); g.fillRoundedRectangle(r, 7);
    g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.14f)); g.drawRoundedRectangle(r.reduced(0.5f), 7, 1);
    g.setColour(juce::Colour(0xffE9DFD2)); g.setFont(ui(12.0f));
    tDrawFittedText(g, t, r.reduced(10, 4).toNearestInt(), juce::Justification::centredLeft, 3, 1.0f);
}

juce::Rectangle<int> LookAndFeel::getTooltipBounds(const juce::String& t, juce::Point<int> pos, juce::Rectangle<int> parent) {
    const int w = juce::jmin(360, (int)textWidth(ui(12.0f), t) + 24);
    const int lines = (int)std::ceil(textWidth(ui(12.0f), t) / 320.0f);
    const int h = 12 + 16 * juce::jlimit(1, 3, lines);
    return juce::Rectangle<int>(pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 12,
                                pos.y > parent.getCentreY() ? pos.y - (h + 6) : pos.y + 18, w, h).constrainedWithin(parent);
}

void LookAndFeel::drawCallOutBoxBackground(juce::CallOutBox&, juce::Graphics& g, const juce::Path& path, juce::Image&) {
    g.setColour(juce::Colours::black.withAlpha(0.4f));
    g.fillPath(path, juce::AffineTransform::translation(0, 4));
    g.setColour(juce::Colour(0xff1A110B)); g.fillPath(path);
    g.setColour(juce::Colour(0xffFAD9BB).withAlpha(0.14f)); g.strokePath(path, juce::PathStrokeType(1.0f));
}

void LookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool) {
    juce::Rectangle<float> t = vertical ? juce::Rectangle<float>((float)x + w * 0.3f, (float)thumbStart, w * 0.4f, (float)thumbSize)
                                        : juce::Rectangle<float>((float)thumbStart, (float)y + h * 0.3f, (float)thumbSize, h * 0.4f);
    g.setColour(juce::Colour(0xffFAD9BB).withAlpha(over ? 0.3f : 0.16f));
    g.fillRoundedRectangle(t, juce::jmin(t.getWidth(), t.getHeight()) * 0.5f);
}

} // namespace theme

// 1.24: the typography check (see Theme.h)
namespace typo {
bool on = std::getenv("BATUTA_TYPO") != nullptr;
int quiet = 0;
static const char* siteFile = ""; static int siteLine = 0;
void site(const char* file, int line) { siteFile = file; siteLine = line; }
void check(const juce::Font& f, const juce::String& t, float w, float h, int lines, float minScale, bool fitted) {
    if (std::getenv("BATUTA_TYPOSIZES")) {   // 1.70.1: which sizes are drawn, where (the type audit)
        static std::set<juce::String> seenS; const char* fn0 = std::strrchr(siteFile, '/'); fn0 = fn0 ? fn0 + 1 : siteFile;
        const juce::String k = juce::String(f.getHeight(), 2) + "|" + f.getTypefaceName() + "|" + f.getTypefaceStyle() + "|" + fn0 + ":" + juce::String(siteLine);
        if (seenS.insert(k).second) { std::printf("SIZE %s | %s\n", k.toRawUTF8(), t.substring(0, 30).toRawUTF8()); std::fflush(stdout); }
    }
    if (quiet > 0) return;
    const juce::String s = t.trim();
    if (s.isEmpty() || w <= 2) return;
    static std::set<juce::String> seen;
    const float tw = juce::GlyphArrangement::getStringWidth(f, s), fh = f.getHeight();
    const float scale = minScale <= 0 ? 0.7f : minScale;
    juce::String kind;
    if (lines <= 1) {
        if (tw > w + 0.05f) kind = fitted ? (tw * scale <= w + 0.05f ? "SQUEEZED" : "CUT") : "CUT";   // 1.70: even a pixel over is a "..."
    } else if (tw > w * lines * 0.92f) kind = "MAYBE-CUT";
    if (kind.isEmpty() && fh > h + 3.0f && lines <= 1) kind = "TOO-TALL";
    if (kind.isEmpty()) return;
    const juce::String key = kind + "|" + juce::String(f.getHeight(), 1) + "|" + s;
    if (!seen.insert(key).second) return;
    const char* fn = std::strrchr(siteFile, '/'); fn = fn ? fn + 1 : siteFile;
    std::printf("TYPO %s | %s:%d | font %.1f | box %.0f x %.0f | text %.0f | %s\n", kind.toRawUTF8(), fn, siteLine, f.getHeight() / 1.2f, w, h, tw, s.substring(0, 90).toRawUTF8());
    std::fflush(stdout);
}
// 1.70: the texts of one paint, where their letters really are: two that overlap are reported
struct Drawn { juce::Rectangle<float> r; juce::String t, at; };
static std::vector<Drawn> drawnNow, boxesNow; static const void* frameOf = nullptr;
void frame(const void* who) { drawnNow.clear(); boxesNow.clear(); frameOf = who; }
void box(const juce::Graphics& g, juce::Rectangle<float> r, const juce::String& what) {
    const auto b = r.getIntersection(g.getClipBounds().toFloat());
    if (b.getWidth() < 2 || b.getHeight() < 2) return;
    const char* fn = std::strrchr(siteFile, '/'); fn = fn ? fn + 1 : siteFile;
    const juce::String at = juce::String(fn) + ":" + juce::String(siteLine);
    static std::set<juce::String> seen;
    for (auto& d : boxesNow) {
        const auto i = d.r.getIntersection(b);
        if (i.getWidth() > 1.0f && i.getHeight() > 1.0f) {
            const juce::String key = d.at + "|" + at + "|" + d.t + "|" + what;
            if (seen.insert(key).second) { std::printf("TYPO BOXES | %s \"%s\" | %s \"%s\"\n", d.at.toRawUTF8(), d.t.substring(0, 40).toRawUTF8(), at.toRawUTF8(), what.substring(0, 40).toRawUTF8()); std::fflush(stdout); }
        }
    }
    for (auto& d : drawnNow)   // a button drawn over a text already there
        if (d.r.intersects(b) && !b.expanded(1.5f).contains(d.r)) {
            const auto i = d.r.getIntersection(b);
            if (i.getWidth() > 1.5f && i.getHeight() > 1.5f) { const juce::String key = d.at + "|" + at + "|" + d.t + "|" + what; if (seen.insert(key).second) { std::printf("TYPO ONBUTTON | %s \"%s\" | %s \"%s\"\n", d.at.toRawUTF8(), d.t.substring(0, 40).toRawUTF8(), at.toRawUTF8(), what.substring(0, 40).toRawUTF8()); std::fflush(stdout); } }
        }
    boxesNow.push_back({b, what, at});
}
void drawn(const juce::Graphics& g, const juce::Font& f, const juce::String& t, juce::Rectangle<float> r, juce::Justification j, int lines) {
    // (a deliberate "..." is still checked for overlaps)
    const juce::String s = t.trim();
    if (s.isEmpty() || r.getWidth() <= 2) return;
    // 1.70.5: a text over several lines: as many lines as it really takes (before: two at most, so a long note running
    // under the buttons below it wasn't seen)
    const float fullW = juce::GlyphArrangement::getStringWidth(f, s);
    const int nLines = lines > 1 ? juce::jlimit(1, lines, (int) std::ceil(fullW * 1.08f / std::max(1.0f, r.getWidth()))) : 1;
    const float tw = std::min(r.getWidth(), fullW), th = nLines > 1 ? f.getHeight() * (float) (nLines - 1) + f.getAscent() * 0.8f : f.getAscent() * 0.8f;
    float x = r.getX(), y = r.getY();
    if (j.testFlags(juce::Justification::horizontallyCentred)) x = r.getCentreX() - tw / 2; else if (j.testFlags(juce::Justification::right)) x = r.getRight() - tw;
    if (j.testFlags(juce::Justification::verticallyCentred)) y = r.getCentreY() - th / 2; else if (j.testFlags(juce::Justification::bottom)) y = r.getBottom() - th;
    else if (nLines > 1) y = r.getY() + f.getHeight() * 0.1f;
    const juce::Rectangle<float> box = juce::Rectangle<float>(x, y, tw, th).getIntersection(g.getClipBounds().toFloat());
    if (box.isEmpty()) return;
    const char* fn = std::strrchr(siteFile, '/'); fn = fn ? fn + 1 : siteFile;
    const juce::String at = juce::String(fn) + ":" + juce::String(siteLine);
    static std::set<juce::String> seen;
    for (auto& d : drawnNow) {
        const auto i = d.r.getIntersection(box);
        if (i.getWidth() > 1.5f && i.getHeight() > 1.5f && !(d.t == s && std::abs(d.r.getX() - box.getX()) < 2 && std::abs(d.r.getY() - box.getY()) < 2)) {
            const juce::String key = d.at + "|" + at + "|" + d.t + "|" + s;
            if (seen.insert(key).second) { std::printf("TYPO OVERLAP | %s \"%s\" | %s \"%s\"\n", d.at.toRawUTF8(), d.t.substring(0, 40).toRawUTF8(), at.toRawUTF8(), s.substring(0, 40).toRawUTF8()); std::fflush(stdout); }
        }
    }
    for (auto& bx : boxesNow)   // 1.70.5: a text running into a button (not its own words, which sit inside it)
        if (bx.r.intersects(box) && !bx.r.expanded(1.5f).contains(box)) {
            const auto i = bx.r.getIntersection(box);
            if (i.getWidth() > 1.5f && i.getHeight() > 1.5f) { const juce::String key = bx.at + "|" + at + "|" + bx.t + "|" + s; if (seen.insert(key).second) { std::printf("TYPO ONBUTTON | %s \"%s\" | %s \"%s\"\n", bx.at.toRawUTF8(), bx.t.substring(0, 40).toRawUTF8(), at.toRawUTF8(), s.substring(0, 40).toRawUTF8()); std::fflush(stdout); } }
        }
    drawnNow.push_back({box, s, at});
}
}
