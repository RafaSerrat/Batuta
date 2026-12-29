// Batuta 1.79: HIT POINTS (moments in the picture the music hits) and the TEMPO HELPER.
#include "Editor.h"
#include "State.h"

using namespace bt;
using namespace look;

namespace {
// 0:12.50 (and the timecode at 24 frames)
juce::String timeText(double sec) {
    const int m = (int) (sec / 60); const double s = sec - m * 60;
    const int fr = (int) std::floor((sec - std::floor(sec)) * 24 + 1e-6);
    return juce::String(m) + ":" + juce::String(s, 2).paddedLeft('0', 5) + U8("  \xc2\xb7  ") + juce::String((int) sec / 3600).paddedLeft('0', 2) + ":" + juce::String(((int) sec / 60) % 60).paddedLeft('0', 2) + ":" + juce::String((int) sec % 60).paddedLeft('0', 2) + ":" + juce::String(fr).paddedLeft('0', 2);
}
// "12.5", "0:12.5", "1:02.25", "00:00:12:12" (timecode, 24 frames): seconds; -1 when it can't be read
double parseTime(juce::String t) {
    t = t.trim().replaceCharacter(',', '.');
    if (t.isEmpty()) return -1;
    auto parts = juce::StringArray::fromTokens(t, ":", "");
    for (auto& p : parts) if (!p.containsOnly("0123456789.")) return -1;
    if (parts.size() == 1) return t.getDoubleValue();
    if (parts.size() == 2) return parts[0].getIntValue() * 60.0 + parts[1].getDoubleValue();
    if (parts.size() == 3) return parts[0].getIntValue() * 3600.0 + parts[1].getIntValue() * 60.0 + parts[2].getDoubleValue();
    if (parts.size() == 4) return parts[0].getIntValue() * 3600.0 + parts[1].getIntValue() * 60.0 + parts[2].getIntValue() + parts[3].getIntValue() / 24.0;
    return -1;
}
}

class HitPointsCard : public Overlay {
public:
    explicit HitPointsCard(BatutaEditor& e) : Overlay(e) { card = {150, 40, 980, 700}; refreshGuesses(); }
    void refreshGuesses() {
        const auto& s = ed.proc.doc().song;
        std::vector<double> secs; for (auto& h : s.hits) secs.push_back(h.sec);
        guesses = tempoForHits(secs, std::max(1, s.num * 4 / std::max(1, s.den)));
        guessedFor = (int) s.hits.size();
    }
    void paint(juce::Graphics& g) override {
        hits.clear();
        drawCard(g);
        const auto& d = ed.proc.doc(); const auto& s = d.song;
        if ((int) s.hits.size() != guessedFor) refreshGuesses();
        const float L = card.getX() + 34, T = card.getY(), W = card.getWidth() - 68;
        cardHead(g, "The picture", "Hit points", U8("Moments in the picture the music must hit. The orchestra strikes them (an accent, the crash, the timpani); they stay at their time when the tempo changes. The tempo helper finds a tempo that puts them on downbeats."));
        float y = T + 108;
        // the list
        sectionTitle(g, juce::String((int) s.hits.size()) + (s.hits.size() == 1 ? " hit point" : " hit points"), {L, y, 300, 15}); y += 24;
        const TempoMap tm(s);
        const int bpb = std::max(1, s.num * 4 / std::max(1, s.den));
        const float listH = 278;
        auto list = juce::Rectangle<float>(L, y, W, listH);
        g.setColour(juce::Colours::black.withAlpha(0.18f)); g.fillRoundedRectangle(list, 7);
        if (s.hits.empty()) {
            bodyText(g, U8("No hit points yet. Add one at the cursor, type its time (12.5, 0:12.5 or a timecode 00:00:12:12), or read your DAW's markers from a MIDI file."), list.reduced(16, 14).withHeight(40), 12, juce::Colour(0xff8C7E72));
        }
        const int rows = (int) ((listH - 8) / 30);
        first = std::clamp(first, 0, std::max(0, (int) s.hits.size() - rows));
        for (int i = first; i < (int) s.hits.size() && i < first + rows; ++i) {
            const auto& h = s.hits[(size_t) i];
            auto r = juce::Rectangle<float>(L + 6, y + 4 + (i - first) * 30, W - 12, 28);
            if (hov(r)) { g.setColour(juce::Colours::white.withAlpha(0.04f)); g.fillRoundedRectangle(r, 5); }
            g.setColour(juce::Colour(0xffE85C46)); g.fillEllipse(r.getX() + 8, r.getCentreY() - 4, 8, 8);
            g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(12.0f, Weight::Semibold));
            tDrawText(g, timeText(h.sec), juce::Rectangle<float>(r.getX() + 24, r.getY(), 250, 28), juce::Justification::centredLeft);
            // where it falls at this tempo
            const double b = tm.beatAt(h.sec);
            int bar = s.barAt(b + 1e-6); double inBar = b - s.barStart(bar);
            if (s.barLen(bar) - inBar < 0.06) { ++bar; inBar -= s.barLen(bar - 1); }   // just before a barline: the next bar's downbeat
            const double beatIn = std::max(1.0, inBar + 1);
            const double off = std::abs(inBar - std::round(inBar));
            const bool down = std::abs(inBar) < 0.06;
            const juce::String where = "bar " + juce::String(bar + 1) + ", beat " + juce::String(beatIn, 2) + (down ? U8("  \xe2\x80\x94 on the downbeat") : off < 0.06 ? U8("  \xe2\x80\x94 on a beat") : juce::String());
            g.setColour(down ? juce::Colour(0xff8FCFA6) : juce::Colour(0xffB5A79A)); g.setFont(ui(11.0f));
            tDrawText(g, where, juce::Rectangle<float>(r.getX() + 280, r.getY(), 280, 28), juce::Justification::centredLeft, true);
            auto nm = juce::Rectangle<float>(r.getX() + 566, r.getY() + 3, 190, 22);
            chip(g, nm, h.name.empty() ? juce::String("Name it") : s8(h.name), ChipStyle::Off, hov(nm), 5, 7.5f);
            hit(nm, [this, i] { const auto& v = ed.proc.doc().song.hits; if (i >= (int) v.size()) return; ed.askText("Name this hit point", s8(v[(size_t) i].name), [this, i] (const juce::String& t) { ed.proc.edit("Name a hit point", [i, t] (Doc& dd) { if (i < (int) dd.song.hits.size()) dd.song.hits[(size_t) i].name = t.trim().toStdString(); }); }); }, "A name for it (the door slams, the reveal)");
            auto ac = juce::Rectangle<float>(nm.getRight() + 8, r.getY() + 3, 96, 22);
            chip(g, ac, h.accent ? U8("\xe2\x9c\x93 Strike it") : juce::String("Just a mark"), h.accent ? ChipStyle::On : ChipStyle::Off, hov(ac), 5, 7.5f);
            hit(ac, [this, i] { ed.proc.edit("Strike a hit point", [i] (Doc& dd) { if (i < (int) dd.song.hits.size()) dd.song.hits[(size_t) i].accent = !dd.song.hits[(size_t) i].accent; }); repaint(); }, "On: the orchestra strikes it (an accent on whoever plays, the crash, the timpani). Off: only a mark, for the tempo helper");
            auto go = juce::Rectangle<float>(ac.getRight() + 8, r.getY() + 3, 36, 22);
            chip(g, go, U8("\xe2\x96\xb6"), ChipStyle::Off, hov(go), 5, 8.0f);
            hit(go, [this, b] { ed.playFrom(std::max(0.0, b - 4)); }, "Hear it: from a bar before");
            auto x = juce::Rectangle<float>(go.getRight() + 6, r.getY() + 3, 26, 22);
            chip(g, x, U8("\xc3\x97"), ChipStyle::Off, hov(x), 5, 9.0f);
            hit(x, [this, i] { ed.proc.edit("Delete a hit point", [i] (Doc& dd) { if (i < (int) dd.song.hits.size()) dd.song.hits.erase(dd.song.hits.begin() + i); }); repaint(); }, "Delete it");
        }
        if ((int) s.hits.size() > rows) {
            auto up = juce::Rectangle<float>(list.getRight() - 60, list.getBottom() + 4, 26, 20), dn = juce::Rectangle<float>(list.getRight() - 30, list.getBottom() + 4, 26, 20);
            chip(g, up, U8("\xe2\x80\xb9"), ChipStyle::Off, hov(up), 5, 9); hit(up, [this] { first = std::max(0, first - 1); repaint(); });
            chip(g, dn, U8("\xe2\x80\xba"), ChipStyle::Off, hov(dn), 5, 9); hit(dn, [this] { ++first; repaint(); });
        }
        y += listH + 10;
        // add
        float x = L;
        auto addB = [&] (const juce::String& t, float w, std::function<void()> f, const juce::String& tip) { auto r = juce::Rectangle<float>(x, y, w, 28); chip(g, r, t, ChipStyle::Off, hov(r), 6, 8.0f); hit(r, f, tip); x += w + 8; };
        addB("+ At the cursor", 140, [this] {
            const auto& s2 = ed.proc.doc().song; const double sec = TempoMap(s2).seconds(std::max(0.0, ed.proc.cursorBeat));
            ed.proc.edit("Add a hit point", [sec] (Doc& dd) { Song::HitPoint h; h.sec = sec; dd.song.hits.push_back(h); std::sort(dd.song.hits.begin(), dd.song.hits.end(), [] (const Song::HitPoint& a, const Song::HitPoint& b) { return a.sec < b.sec; }); });
            repaint(); }, "A hit point where the cursor stands");
        addB(U8("+ By its time\xe2\x80\xa6"), 140, [this] {
            ed.askText("Its time: 12.5, 0:12.5, or a timecode 00:00:12:12", "", [this] (const juce::String& t) {
                const double sec = parseTime(t);
                if (sec < 0) { ed.toast("Couldn't read that time. Try 12.5, 0:12.5 or 00:00:12:12.", 5); return; }
                ed.proc.edit("Add a hit point", [sec] (Doc& dd) { Song::HitPoint h; h.sec = sec; dd.song.hits.push_back(h); std::sort(dd.song.hits.begin(), dd.song.hits.end(), [] (const Song::HitPoint& a, const Song::HitPoint& b) { return a.sec < b.sec; }); });
            }); }, "Type its time in the picture");
        addB(U8("From the DAW's markers\xe2\x80\xa6"), 190, [this] { fromMarkers(); }, "Read your DAW's markers from a MIDI file (DAW: export all tracks as a MIDI file): each marker becomes a hit point");
        if (!s.hits.empty()) addB("Delete all", 100, [this] { ed.proc.edit("Delete the hit points", [] (Doc& dd) { dd.song.hits.clear(); }); repaint(); }, "Every hit point goes (Cmd+Z brings them back)");
        y += 46;
        // the tempo helper
        sectionTitle(g, "Tempo helper", {L, y, 300, 15});
        g.setColour(juce::Colour(0xff8C7E72)); g.setFont(ui(11.0f));
        tDrawText(g, "Now " + juce::String(s.bpm, 2) + " BPM. A tempo that puts your hit points on downbeats (within a frame):", juce::Rectangle<float>(L + 120, y - 2, W - 120, 18), juce::Justification::centredLeft, true);
        y += 24;
        if (guesses.empty()) {
            bodyText(g, s.hits.empty() ? U8("Add hit points first.") : U8("No tempo between 60 and 180 BPM lands them within a frame."), {L, y, W, 20}, 11.5f, juce::Colour(0xff8C7E72));
        }
        for (size_t i = 0; i < guesses.size() && i < 5; ++i) {
            const auto& gq = guesses[i];
            auto r = juce::Rectangle<float>(L, y + i * 34, W, 30);
            g.setColour(juce::Colours::black.withAlpha(hov(r) ? 0.28f : 0.18f)); g.fillRoundedRectangle(r, 6);
            g.setColour(juce::Colour(0xffF3EADF)); g.setFont(ui(13.0f, Weight::Semibold)); tDrawText(g, juce::String(gq.bpm, 2) + " BPM", juce::Rectangle<float>(r.getX() + 14, r.getY(), 110, 30), juce::Justification::centredLeft);
            g.setColour(juce::Colour(0xffB5A79A)); g.setFont(ui(11.5f));
            juce::String t = juce::String(gq.onDown) + " of " + juce::String((int) s.hits.size()) + " on a downbeat";
            if (gq.onBeat > 0) t << ", " << gq.onBeat << " on a beat";
            t << U8("  \xc2\xb7  the farthest ") << juce::String(juce::roundToInt(gq.worstMs)) << " ms off";
            tDrawText(g, t, juce::Rectangle<float>(r.getX() + 130, r.getY(), W - 260, 30), juce::Justification::centredLeft, true);
            auto use = juce::Rectangle<float>(r.getRight() - 110, r.getY() + 4, 96, 22);
            chip(g, use, "Use it", ChipStyle::On, hov(use), 5, 8.0f);
            const double bpm = gq.bpm;
            hit(use, [this, bpm] {
                const bool hadMap = !ed.proc.doc().song.tempo.empty();
                ed.proc.edit("Tempo for the hit points", [bpm] (Doc& dd) { dd.song.bpm = bpm; dd.song.tempo.clear(); });
                ed.toast(juce::String(bpm, 2) + U8(" BPM: set your DAW to it too.") + (hadMap ? U8(" (The song's tempo changes are gone: Cmd+Z brings them back.)") : juce::String()) + U8(" Your hit points stayed at their times; the bars moved under them."), 9);
                repaint(); }, "The song at this tempo (set your DAW to it too). Your hit points keep their times; the bars move under them");
        }
    }
    void fromMarkers() {
        chooser = std::make_unique<juce::FileChooser>("A MIDI file with the DAW's markers", juce::File::getSpecialLocation(juce::File::userMusicDirectory), "*.mid;*.midi");
        if (audit::on) return;
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
            const auto f = fc.getResult(); if (!f.existsAsFile()) return;
            auto r = readMidi(f.getFullPathName().toStdString());
            Song tmp; tmp.bpm = r.bpm > 0 ? r.bpm : 120; if (!r.tempos.empty()) tmp.tempo = tempoFromFile(r, tmp.bpm);
            const TempoMap tm(tmp);
            std::vector<Song::HitPoint> add;
            for (auto& m : r.markers) { if (m.second.rfind("Key:", 0) == 0) continue; Song::HitPoint h; h.sec = tm.seconds(m.first); h.name = m.second; add.push_back(h); }
            if (add.empty()) { ed.toast(U8("No markers in that file. In your DAW: File \xe2\x80\xba Export \xe2\x80\xba All Tracks as MIDI File (the markers come with it)."), 10); return; }
            ed.proc.edit("Hit points from the DAW's markers", [add] (Doc& dd) { for (auto& h : add) dd.song.hits.push_back(h); std::sort(dd.song.hits.begin(), dd.song.hits.end(), [] (const Song::HitPoint& a, const Song::HitPoint& b) { return a.sec < b.sec; }); });
            ed.toast(juce::String((int) add.size()) + U8(" hit points from the DAW's markers. Cmd+Z to undo."), 6);
            repaint();
        });
    }
    void auditSet(const char* what, int val) override {
        const juce::String w(what);
        if (w == "addsec") { const double sec = val / 100.0; ed.proc.edit("Add a hit point", [sec] (Doc& dd) { Song::HitPoint h; h.sec = sec; dd.song.hits.push_back(h); std::sort(dd.song.hits.begin(), dd.song.hits.end(), [] (const Song::HitPoint& a, const Song::HitPoint& b) { return a.sec < b.sec; }); }); refreshGuesses(); repaint(); }
    }
private:
    std::vector<TempoGuess> guesses; int guessedFor = -1; int first = 0;
    std::unique_ptr<juce::FileChooser> chooser;
};

std::unique_ptr<Overlay> makeHitPointsCard(BatutaEditor& e) { return std::make_unique<HitPointsCard>(e); }
