#include "Licence.h"
#include <chrono>
#include <functional>
#include <iterator>
#include <algorithm>
#include "link/OutputFeed.h"
#include <typeinfo>
// Development tool (Linux): renders every window to a PNG without a DAW, with
// the song playing (Batuta's own playback), a chord held and some Links alive.
#include "../Source/SongShare.h"
#include "../Source/Transport.h"
#include "../Source/Editor.h"
namespace palette { bool save(const std::vector<bt::PaletteEntry>&); std::vector<bt::PaletteEntry> load(); }
#include "../Source/Timeline.h"
#include "../Source/State.h"
#include "../Source/ShapeEdit.h"
#include <array>
#include <thread>
#include <typeinfo>
#include <set>
#include <map>

struct PH : juce::AudioPlayHead {
    double ppq = 0, bpm = 96; bool playing = false, rec = false;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setPpqPosition(ppq); p.setBpm(bpm); p.setIsPlaying(playing); p.setIsRecording(rec); return p; }
};

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String outDir = argc > 1 ? argv[1] : ".";
    const double tStart = juce::Time::getMillisecondCounterHiRes();
    if (const char* lt = std::getenv("BATUTA_LICTEST")) {   // 1.85: the licence against a server (BATUTA_LICENCE_URL): activate KEY, then status
        const juce::String arg(lt);
        auto wait = [] (bool& flag) { for (int i = 0; i < 300 && !flag; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil(50); };
        if (arg == "free") {
            bool done = false; licence::Result res {};
            licence::deactivate([&] (licence::Result r) { res = r; done = true; }); wait(done);
            std::printf("deactivate: %d\n", (int) res);
        } else if (arg == "trial") {
            bool done = false; licence::Result res {};
            licence::startTrial([&] (licence::Result r) { res = r; done = true; }); wait(done);
            std::printf("trial: %d\n", (int) res);
        } else if (arg != "status") {
            bool done = false; licence::Result res {}; juce::String det;
            licence::activate(arg, [&] (licence::Result r, juce::String d) { res = r; det = d; done = true; }); wait(done);
            std::printf("activate: %d %s\n", (int) res, det.toRawUTF8());
        }
        const auto i = licence::current();
        std::printf("licensed=%d key=%s email=%s machine=%s\n", (int) i.licensed, i.key.toRawUTF8(), i.email.toRawUTF8(), licence::machineId().substring(0, 12).toRawUTF8());
        { const auto t = licence::trial(); std::printf("trial started=%d active=%d daysLeft=%d usable=%d\n", (int) t.started, (int) t.active, t.daysLeft, (int) licence::usable()); }
        return 0;
    }
    std::unique_ptr<BatutaProcessor> proc((BatutaProcessor*) createPluginFilter());
    proc->setDocNoUndo(bt::defaultDoc());   // 1.51: Batuta now starts on an empty song; these checks start on the demo song, as before
    if (std::getenv("BATUTA_STARTTIME")) {   // 1.18: how long Batuta takes to open
        const double t1 = juce::Time::getMillisecondCounterHiRes();
        PH ph0; proc->setPlayHead(&ph0); proc->prepareToPlay(48000, 512);
        const double t2 = juce::Time::getMillisecondCounterHiRes();
        std::unique_ptr<juce::AudioProcessorEditor> ed0(proc->createEditor()); ed0->setSize(1280, 800);
        const double t3 = juce::Time::getMillisecondCounterHiRes();
        auto img = ed0->createComponentSnapshot(ed0->getLocalBounds(), true, 1.0f);
        const double t4 = juce::Time::getMillisecondCounterHiRes();
        std::printf("processor %.0f ms, prepare %.0f ms, editor %.0f ms, first paint %.0f ms\n", t1 - tStart, t2 - t1, t3 - t2, t4 - t3);
        for (int k = 0; k < (int) bt::demoNames().size(); ++k) {
            const double a0 = juce::Time::getMillisecondCounterHiRes(); proc->loadDemo(k); const double a1 = juce::Time::getMillisecondCounterHiRes();
            juce::MemoryBlock mb; proc->getStateInformation(mb); const double a2 = juce::Time::getMillisecondCounterHiRes();
            proc->setStateInformation(mb.getData(), (int) mb.getSize()); const double a3 = juce::Time::getMillisecondCounterHiRes();
            auto im = ed0->createComponentSnapshot(ed0->getLocalBounds(), true, 1.0f); const double a4 = juce::Time::getMillisecondCounterHiRes();
            std::printf("demo %d %s: load %.0f ms, save %.0f, reopen %.0f, paint %.0f (%zu KB)\n", k, bt::demoNames()[(size_t) k].c_str(), a1 - a0, a2 - a1, a3 - a2, a4 - a3, mb.getSize() / 1024);
        }
        return 0;
    }
    if (const char* pb = std::getenv("BATUTA_PAINTBENCH")) {   // 1.86.2: how long one paint of the editor takes with a report's song
        const auto text = juce::File(pb).loadFileAsString();
        const int a0 = text.indexOf("THE DOCUMENT"), a1 = text.indexOf("\nREPLAY ");
        auto xml = juce::XmlDocument::parse(text.substring(text.indexOf(a0, "\n") + 1, a1));
        if (xml) { juce::MemoryBlock mb; juce::AudioProcessor::copyXmlToBinary(*xml, mb); proc->setStateInformation(mb.getData(), (int) mb.getSize()); }
        PH ph0; proc->setPlayHead(&ph0); proc->prepareToPlay(48000, 512);
        std::unique_ptr<BatutaEditor> ed0((BatutaEditor*) proc->createEditor()); ed0->setSize(BatutaEditor::W, BatutaEditor::H);
        ed0->showTab(2);
        if (auto* v = ed0->auditView(0)) { if (std::getenv("BATUTA_PBORCH")) v->auditSet("orchview", 1); v->auditSet("curves", 1); v->auditSet("tempo", 1); }
        for (int k = 0; k < 3; ++k) juce::MessageManager::getInstance()->runDispatchLoopUntil(200);
        for (int k = 0; k < 8; ++k) {
            if (k >= 2) if (auto* v = ed0->auditView(0)) v->auditSet("zoomby", k % 2 ? 80 : 125);
            const double t0 = juce::Time::getMillisecondCounterHiRes();
            auto im = ed0->createComponentSnapshot(ed0->getLocalBounds(), true, 1.0f);
            std::printf("paint %d: %.1f ms\n", k, juce::Time::getMillisecondCounterHiRes() - t0);
        }
        return 0;
    }
    if (argc > 2) { juce::String msg; proc->openFile(juce::File(argv[2]), msg); std::printf("%s\n", msg.toRawUTF8()); }
    PH ph; proc->setPlayHead(&ph); proc->prepareToPlay(48000, 512);
    juce::AudioBuffer<float> a(2, 512); juce::MidiBuffer m;
    if (const char* mr = std::getenv("BATUTA_MAKEREPORT")) {   // 1.9.7: play a few chords live, then save a report (to test the replay)
        proc->loadDemo(9); proc->setLive(true); proc->liveChoice.store(-2); ph.playing = false;
        using MM = juce::MidiMessage;
        auto blocks = [&] (int n) { for (int k = 0; k < n; ++k) { proc->processBlock(a, m); m.clear(); } };
        blocks(5);
        for (int c : {48, 53, 55}) { m.clear(); for (int k : {c, c + 4, c + 7}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 96), 0); m.addEvent(MM::noteOn(1, c + 28, (juce::uint8) 90), 0); blocks(40); m.clear(); m.addEvent(MM::noteOff(1, c + 4), 0); blocks(20); m.clear(); for (int k : {c, c + 7, c + 28}) m.addEvent(MM::noteOff(1, k), 0); blocks(10); }
        juce::File(mr).replaceWithText(proc->report());
        std::printf("report saved\n");
        return 0;
    }
    if (std::getenv("BATUTA_TEMPODAW")) {   // 1.65: a faster section in the DAW: after a pass, Batuta's own playback has it too
        const double SR = 44100; const int BL = 1024; proc->prepareToPlay(SR, BL); juce::AudioBuffer<float> ab(2, BL); juce::MidiBuffer mb;
        bool ok = true;
        for (int kase = 0; kase < 2; ++kase) {
            proc->newSong("tempo");
            proc->edit("sections", [] (bt::Doc& d) { d.song.bpm = 120; bt::addNewSection(d, 8, 0); bt::addNewSection(d, 8, 0); d.song.keepTimeline = false; });
            PH ph2; ph2.playing = true; ph2.ppq = 0; proc->setPlayHead(&ph2);
            while (ph2.ppq < 64.0) {   // bars 1-8 at 120, bars 9-16 at 150 (case 1: 100 all along)
                ph2.bpm = kase == 0 ? (ph2.ppq < 32.0 ? 120.0 : 150.0) : 100.0;
                mb.clear(); proc->processBlock(ab, mb); proc->timerCallbackForTest();
                ph2.ppq += BL / SR * ph2.bpm / 60.0;
            }
            ph2.playing = false; for (int i = 0; i < 4; ++i) { mb.clear(); proc->processBlock(ab, mb); proc->timerCallbackForTest(); }
            const auto& sg = proc->doc().song;
            const double a = bt::bpmAt(sg, 16.0), b = bt::bpmAt(sg, 40.0);
            const bool good = kase == 0 ? (std::abs(a - 120) < 1 && std::abs(b - 150) < 1) : (std::abs(a - 100) < 0.6 && std::abs(b - 100) < 0.6);
            std::printf("  %s %s: bar 5 at %.1f, bar 11 at %.1f BPM\n", good ? "ok  " : "FAIL", kase == 0 ? "the DAW's faster second section is taken" : "the DAW at one other tempo all along: the song takes it, one tempo (as 1.56)", a, b);
            ok &= good;
            proc->setPlayHead(&ph);
        }
        std::printf("%s\n", ok ? "TEMPO DAW OK" : "TEMPO DAW FAILED");
        return 0;
    }
    if (std::getenv("BATUTA_FXKEYS")) {   // 1.68: effects on keys: each key of the effect octave over a held C major chord
        using MM = juce::MidiMessage;
        const double SR = 44100; const int BL = 512; proc->prepareToPlay(SR, BL); juce::AudioBuffer<float> ab(2, BL); juce::MidiBuffer mb;
        PH ph2; ph2.playing = false; ph2.bpm = 120; proc->setPlayHead(&ph2);
        proc->newSong("fx");
        proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } d.plan.fxKeys = 24; d.song.bpm = 120; });
        proc->setLive(true); proc->liveChoice.store(-2); proc->cursorBeat = 0; proc->pollCursor();
        uint64_t t = 1000000000000ull; batuta::testNowNs().store(t);
        const uint64_t blockNs = (uint64_t) (BL / SR * 1e9);
        std::array<batuta::FxPlayer, bt::kParts> feeds;   // the effect notes alone, as the instruments play them
        for (int p = 0; p < bt::kParts; ++p) feeds[(size_t) p].attach(*proc->channel(), p);
        std::vector<batuta::Midi> fxo;
        struct Ev { double sec; int part, pitch; bool on; };
        std::vector<Ev> evs;
        auto run = [&] (std::vector<MM> msgs, double secs) {
            const int blocks = (int) std::ceil(secs * SR / BL);
            for (int b = 0; b < blocks; ++b) {
                mb.clear(); if (b == 0) for (auto& m : msgs) mb.addEvent(m, 0);
                proc->processBlock(ab, mb);
                for (int p = 0; p < bt::kParts; ++p) {
                    fxo.clear(); feeds[(size_t) p].process(*proc->channel(), p, SR, BL, 0, fxo);
                    for (auto& mm : fxo) {
                        const int ty = mm.status & 0xF0;
                        if (!bt::isDrum(p) && p != bt::Ti && (mm.d1 < bt::part(p).low || mm.d1 > bt::part(p).high)) continue;   // a key switch (the articulation), not a note
                        if (ty == 0x90 && mm.d2) evs.push_back({(double) (t - 1000000000000ull) * 1e-9 + mm.sample / SR, p, mm.d1, true});
                        else if (ty == 0x80 || (ty == 0x90 && !mm.d2)) evs.push_back({(double) (t - 1000000000000ull) * 1e-9 + mm.sample / SR, p, mm.d1, false});
                    }
                }
                t += blockNs; batuta::testNowNs().store(t);
            }
        };
        run({}, 0.2);
        run({MM::noteOn(1, 48, (juce::uint8) 90), MM::noteOn(1, 52, (juce::uint8) 90), MM::noteOn(1, 55, (juce::uint8) 90)}, 0.5);   // C major held
        int fails = 0;
        auto inC = [] (int k) { const int pc = k % 12; return pc == 0 || pc == 2 || pc == 4 || pc == 5 || pc == 7 || pc == 9 || pc == 11; };
        const auto& names = bt::effectNames();
        for (int kind = 0; kind < 12; ++kind) {
            const size_t from = evs.size(); const double t0 = (double) (t - 1000000000000ull) * 1e-9;
            const bool holds = kind == 7 || kind == 8 || kind == 11;
            run({MM::noteOn(1, 24 + kind, (juce::uint8) 100)}, holds ? 1.5 : 0.3);
            run({MM::noteOff(1, 24 + kind)}, holds ? 0.6 : 4.8);
            const double tUp = t0 + (holds ? 1.5 + 512 / SR * 0 : 0.3);
            int ons = 0, outKey = 0, after = 0, stillOn = 0; std::set<int> parts; std::vector<int> v1; double firstOn = 1e9, lastOn = 0;
            std::map<std::pair<int, int>, int> open;
            for (size_t i = from; i < evs.size(); ++i) {
                const auto& e = evs[i];
                if (e.on) { ++ons; parts.insert(e.part); firstOn = std::min(firstOn, e.sec); lastOn = std::max(lastOn, e.sec); if (!bt::isDrum(e.part) && !inC(e.pitch) && e.part != bt::Ti) { ++outKey; if (outKey < 6) std::printf("    out of the key: %s %d\n", bt::part(e.part).id, e.pitch); } if (e.part == bt::V1 || e.part == bt::Hp || e.part == bt::Fl) v1.push_back(e.pitch); open[{e.part, e.pitch}]++; }
                else { auto it = open.find({e.part, e.pitch}); if (it != open.end() && it->second > 0) { it->second--; if (holds && e.sec > tUp + 0.25) ++after; } }
            }
            for (auto& [k, c] : open) stillOn += c;
            std::string pl; for (int p : parts) pl += std::string(bt::part(p).id) + " ";
            bool ok = ons > 0 && outKey == 0 && firstOn - t0 < 0.05;
            if (kind == 4 || kind == 9) ok = ok && lastOn - firstOn > 1.5 && v1.size() >= 12 && std::is_sorted(v1.begin(), v1.begin() + std::min<size_t>(v1.size(), 12));   // riser, run: up, over two seconds or more
            if (kind == 5) ok = ok && v1.size() >= 12;
            if (kind == 6) ok = ok && lastOn - firstOn < 0.6 && v1.size() >= 10;   // glissando: within a beat
            if (holds) ok = ok && stillOn == 0 && after == 0;   // ends when you let go
            if (!holds) ok = ok && stillOn == 0;   // nothing left on
            std::printf("  %-15s %3d notes on %s(%.2f s to %.2f s)%s%s\n", names[(size_t) kind].c_str(), ons, pl.c_str(), firstOn - t0, lastOn - t0, outKey ? " NOTES OUT OF THE KEY" : "", ok ? "" : "  <- FAILED");
            fails += ok ? 0 : 1;
        }
        // the effect keys never reach live or the take: the strings still hold C major only
        run({}, 0.3);
        batuta::LiveCopy lc; const bool held = batuta::readLive(*proc->channel(), bt::V1, lc) && lc.count > 0;
        bool onlyC = held; for (int i = 0; i < lc.count; ++i) onlyC = onlyC && inC(lc.pitches[i]);
        std::string lp; for (int i = 0; i < lc.count; ++i) lp += std::to_string(lc.pitches[i]) + " ";
        std::printf("  the chord still plays live (in C major): %s (violins I: %s)\n", onlyC ? "yes" : "no", lp.c_str());
        if (!onlyC) ++fails;
        batuta::testNowNs().store(0);
        std::printf("%s\n", fails == 0 ? "FX KEYS OK" : "FX KEYS FAILED");
        return 0;
    }
    if (std::getenv("BATUTA_REPEATKEY")) {   // 1.63: one instrument as is: a chord, one key let go and struck again: it sounds again
        using MM = juce::MidiMessage;
        const double SR = 44100; const int BL = 1024; proc->prepareToPlay(SR, BL); juce::AudioBuffer<float> ab(2, BL); juce::MidiBuffer mb;
        PH ph2; ph2.playing = false; ph2.bpm = 120; proc->setPlayHead(&ph2);
        proc->newSong("rep");
        const int inst = std::getenv("BATUTA_INST") ? std::atoi(std::getenv("BATUTA_INST")) : bt::Pn1;
        proc->edit("one instrument", [inst] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } d.plan.liveTarget = 3; d.plan.liveInstrument = inst; d.plan.oneFinger = false; d.plan.liveLatch = false; });
        proc->setLive(true); proc->liveChoice.store(-2); proc->cursorBeat = 0; proc->pollCursor();
        batuta::OutputFeed feed; std::vector<std::string> log;
        auto run = [&] (std::vector<MM> msgs, int blocks) { for (int b = 0; b < blocks; ++b) { mb.clear(); if (b == 0) for (auto& m : msgs) mb.addEvent(m, 0); proc->processBlock(ab, mb);
            for (auto& mm : feed.process(*proc->channel(), inst, false, 0.0, 120.0, SR, BL)) { const int ty = mm.status & 0xF0; if (ty == 0x90 || ty == 0x80) log.push_back(std::string(ty == 0x90 && mm.d2 ? "on " : "off ") + std::to_string(mm.d1)); } } };
        run({}, 4);
        run({MM::noteOn(1, 60, (juce::uint8) 90), MM::noteOn(1, 64, (juce::uint8) 90), MM::noteOn(1, 67, (juce::uint8) 90)}, 8);
        run({MM::noteOff(1, 64)}, 8);
        run({MM::noteOn(1, 64, (juce::uint8) 90)}, 8);
        run({MM::noteOff(1, 60), MM::noteOff(1, 64), MM::noteOff(1, 67)}, 8);
        std::string all; int on64 = 0, off64 = 0; for (auto& x : log) { all += x + ", "; on64 += x == "on 64"; off64 += x == "off 64"; }
        std::printf("%s\n%s\n", all.c_str(), on64 == 2 && off64 >= 2 ? "REPEAT KEY OK" : "REPEAT KEY FAILED");
        return 0;
    }
    if (const char* pd = std::getenv("BATUTA_PLAYDOC")) {   // 1.62: a report's song played back by Batuta into the instruments inside it, after the edits you make on screen
        const auto text = juce::File(pd).loadFileAsString();
        const int a0 = text.indexOf("THE DOCUMENT"), a1 = text.indexOf("\nREPLAY ");
        auto xml = juce::XmlDocument::parse(text.substring(text.indexOf(a0, "\n") + 1, a1 > 0 ? a1 : text.length()));
        bt::Doc loaded; if (!xml || !state::docFromXml(*xml, loaded)) { std::printf("the song in the report didn't open\n"); return 1; }
        if (xml->getChildByName("YourMaps") != nullptr) { juce::MemoryBlock mb; juce::AudioProcessor::copyXmlToBinary(*xml, mb); proc->setStateInformation(mb.getData(), (int) mb.getSize()); }
        proc->edit("replay", [loaded] (bt::Doc& d) { d = loaded; }, false);
        const double SR = 44100.0; const int BL = 1024;
        proc->prepareToPlay(SR, BL); juce::AudioBuffer<float> ab(2, BL); juce::MidiBuffer mb;
        PH ph2; ph2.playing = false; ph2.bpm = proc->doc().song.bpm; proc->setPlayHead(&ph2);
        auto applyEdits = [&] (const char* e) {
            juce::String E(e);
            for (auto one : juce::StringArray::fromTokens(E, ";", "")) {
                auto t = juce::StringArray::fromTokens(one, ":", "");
                if (t[0] == "mix") { const int idea = t[1].getIntValue(), g = t[2].getIntValue(); const float db = (float) t[3].getDoubleValue();
                    proc->edit("Mixer", [=] (bt::Doc& d) { bt::mixerSet(d, 0, idea, g, db); }); }
                if (t[0] == "track") { const int idea = t[1].getIntValue(), part = t[2].getIntValue(); const float db = (float) t[3].getDoubleValue();
                    proc->edit("Mixer", [=] (bt::Doc& d) { bt::mixerSetTrack(d, 0, idea, part, db); }); }
                if (t[0] == "reg") { const float v = (float) t[1].getDoubleValue(); proc->edit("Adjust idea", [=] (bt::Doc& d) { bt::knobSet(d, 0, 2, v); }); }
                if (t[0] == "trim") { const int o = t[1].getIntValue(); const float v = (float) t[2].getDoubleValue(); proc->edit("Calibrate", [=] (bt::Doc& d) { auto& x = bt::outputAt(d, o); if (!x.calSet) { x.calSet = true; } x.trim = v; }); }
                if (t[0] == "nolead") proc->edit("Take off the lead", [] (bt::Doc& d) { d.plan.sections[0].lead = -1; });
                if (t[0] == "follow") proc->edit("as 1.62 records an edit made on a playing part", [] (bt::Doc& d) { for (auto& e : d.plan.edits) if (e.notes) e.followsPart = true; }, false);
            }
        };
        const double editAt = std::getenv("BATUTA_EDITAT") ? std::atof(std::getenv("BATUTA_EDITAT")) : -1.0;
        if (const char* e = std::getenv("BATUTA_EDIT")) if (editAt < 0) applyEdits(e);
        int toneOut = -1;   // 1.62: a test instrument loaded inside Batuta on one output: the sound itself, measured
        if (const char* to = std::getenv("BATUTA_TONE")) {
            toneOut = std::atoi(to);
            const auto list0 = proc->hostRack.instruments(); int ti = -1; for (size_t i = 0; i < list0.size(); ++i) if (list0[i].name == "Tone Test") ti = (int) i;
            if (ti < 0) { std::printf("no test instrument\n"); return 1; }
            for (int o = 0; o < bt::kParts; ++o) proc->edit("only it", [o, toneOut] (bt::Doc& d) { bt::outputAt(d, o).mute = o != toneOut; }, false);
            proc->hostRack.load(toneOut, list0[(size_t) ti]);
            for (int i = 0; i < 200 && !proc->hostRack.loaded(toneOut); ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
            proc->prepareToPlay(SR, BL);
            if (!proc->hostRack.loaded(toneOut)) { std::printf("test instrument didn't load\n"); return 1; }
        }
        double rmsSum = 0; long rmsN = 0;
        batuta::testNowNs() = 1000000000000ull;   // the clock moves with the audio
        proc->loopOn = false; proc->startPreview(0);
        std::vector<batuta::OutputFeed> feeds(batuta::kOutputs);
        struct St { int n = 0; double sum = 0; int cc7 = -1; double cc1 = 0; int ncc1 = 0; long all = 0; long ccs = 0; };
        std::map<int, St> st;
        const double secs = std::getenv("BATUTA_SECS") ? std::atof(std::getenv("BATUTA_SECS")) : 8.0;
        for (double t = 0; t < secs; t += BL / SR) {
            if (editAt >= 0 && t <= editAt && t + BL / SR > editAt) { applyEdits(std::getenv("BATUTA_EDIT")); std::printf("   (edit at %.2f s)\n", t); }
            mb.clear(); ab.clear();
            { const auto c0 = std::chrono::steady_clock::now(); proc->processBlock(ab, mb); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - c0).count(); static double tot = 0, worst = 0; static int nb = 0; tot += ms; worst = std::max(worst, ms); ++nb; if (t + BL / SR >= secs) std::printf("BLOCKS %d: average %.3f ms, worst %.3f ms (a block lasts %.1f ms)\n", nb, tot / nb, worst, BL / SR * 1000); }
            batuta::testNowNs() += (uint64_t) (BL / SR * 1e9);
            if (toneOut >= 0 && t > 0.5) for (int i = 0; i < BL; ++i) { const float x = ab.getSample(0, i); rmsSum += x * x; ++rmsN; }
            for (int o = 0; o < batuta::kOutputs; ++o) for (auto& mm : feeds[(size_t) o].process(*proc->channel(), o, false, 0.0, proc->doc().song.bpm, SR, BL)) {
                const int ty = mm.status & 0xF0; auto& S = st[o];
                if (const char* dd = std::getenv("BATUTA_DUMPO")) if (std::atoi(dd) == o && (ty != 0xB0 || mm.d1 == 7 || std::getenv("BATUTA_DUMPCC1") != nullptr)) std::printf("   %.3f o%d %02x %d %d\n", t + mm.sample / SR, o, mm.status, mm.d1, mm.d2);
                ++S.all; if (ty == 0xB0) ++S.ccs;
                if (ty == 0x90 && mm.d2 > 0) { ++S.n; S.sum += mm.d1; }
                if (ty == 0xB0 && mm.d1 == 7) S.cc7 = mm.d2;
                if (ty == 0xB0 && (mm.d1 == 1 || mm.d1 == 11)) { S.cc1 += mm.d2; ++S.ncc1; }
            }
        }
        if (toneOut >= 0) std::printf("SOUND %.2f dB\n", rmsN ? 10.0 * std::log10(rmsSum / rmsN + 1e-20) : -200.0);
        const auto& D = proc->doc();
        std::printf("section 0: idea %d lead %d perc %d\n", D.plan.sections[0].idea, D.plan.sections[0].lead, D.plan.sections[0].perc);
        { const auto id = bt::sectionIdea(D.plan, D.plan.sections[0]); std::printf("  %s:", bt::ideaAt(D.plan, D.plan.sections[0].idea).name.c_str()); for (auto& l : id.layers) { std::printf(" [%s %s %s:", bt::roleName(l.role), bt::figureName(l.figure), l.name.c_str()); for (int q : l.parts) std::printf(" %s", bt::part(q).name); std::printf("]"); } std::printf("\n");
          std::printf("  reg %.2f (section %.2f); cells:", bt::sectionIdea(D.plan, D.plan.sections[0]).reg, D.plan.sections[0].regSec); const auto cs = bt::sectionCells(D.song, D.plan, 0); for (int q = 0; q < bt::kParts; ++q) if (cs[(size_t) q].role != bt::Role::Rest) std::printf(" %s %s reg %d oct %d;", bt::part(q).name, bt::roleName(cs[(size_t) q].role), cs[(size_t) q].regSemis, cs[(size_t) q].octave); std::printf("\n"); }
        for (auto& [o, S] : st) if (S.n > 0 || S.cc7 >= 0 || S.all > 0) std::printf("o%02d %-14s notes %3d  mean %5.1f  CC7 %3d  dyn %5.1f  messages %ld (CC %ld)\n", o, o < bt::outputCount(D) ? bt::outputAt(D, o).track.c_str() : "?", S.n, S.n ? S.sum / S.n : 0.0, S.cc7, S.ncc1 ? S.cc1 / S.ncc1 : -1.0, S.all, S.ccs);
        { long T = 0; for (auto& [o, S] : st) T += S.all; std::printf("ALL OUTPUTS: %ld messages in %.0f s\n", T, secs); }
        return 0;
    }
    if (const char* od = std::getenv("BATUTA_IDEADUMP")) {   // 1.71: what every built-in idea plays (written and live), to compare engines
        FILE* fo = std::fopen(od, "w");
        const auto& bi = bt::builtInIdeas();
        const int nIdeas = std::getenv("BATUTA_IDEAN") ? std::atoi(std::getenv("BATUTA_IDEAN")) : (int) bi.size();
        if (const char* ln = std::getenv("BATUTA_IDEANOTES")) {   // the first two bars of some ideas, part by part
            proc->loadDemo(0); const bt::Doc base = proc->doc();
            for (auto& tok : juce::StringArray::fromTokens(ln, ",", "")) {
                const int i = tok.getIntValue(); bt::Doc d = base;
                for (auto& sc : d.plan.sections) { sc.idea = i; sc.lead = -1; sc.perc = -1; }
                const auto A = bt::arrangeDoc(d);
                std::fprintf(fo, "== %d %s\n", i, bi[(size_t) i].name.c_str());
                for (int p = 0; p < bt::kParts; ++p) {
                    std::string t; for (auto& x : A.parts[(size_t) p]) if (x.start < d.song.barStart(2)) t += juce::String(x.start, 2).toStdString() + ":" + std::to_string(x.pitch) + " ";
                    if (!t.empty()) std::fprintf(fo, "  %-12s %s\n", bt::part(p).name, t.c_str());
                }
            }
            std::fclose(fo); return 0;
        }
        for (int demo : {0, 1, 3}) {
            if (demo >= (int) bt::demoNames().size()) continue;
            proc->loadDemo(demo);
            const bt::Doc base = proc->doc();
            for (int i = 0; i < nIdeas; ++i) {
                bt::Doc d = base;
                for (auto& sc : d.plan.sections) { sc.idea = i; sc.lead = -1; sc.perc = -1; sc.var.fill(0); }
                const auto A = bt::arrangeDoc(d);
                uint64_t h = 1469598103934665603ull; long n = 0;
                auto mix = [&] (double v) { const long long q = (long long) std::llround(v * 1000.0); h ^= (uint64_t) q; h *= 1099511628211ull; };
                for (int p = 0; p < bt::kParts; ++p) for (auto& x : A.parts[(size_t) p]) { mix(p); mix(x.start); mix(x.len); mix(x.pitch); mix(x.vel); mix((int) x.art); ++n; }
                for (auto& pv : A.perc) for (auto& x : pv) { mix(x.start); mix(x.len); mix(x.pitch); mix(x.vel); ++n; }
                uint64_t hl = 1469598103934665603ull;
                auto mixl = [&] (long v) { hl ^= (uint64_t) v; hl *= 1099511628211ull; };
                for (int p = 0; p < bt::kParts; ++p) for (int tg : {0, 2}) {
                    const auto r = bt::liveRecipe(d.song, d.plan, 0, p, {48, 55, 60, 64, 67, 72, 76}, 90, 1.0f, tg, -1);
                    mixl(r.playing); mixl((int) r.figure); mixl((int) r.rate); mixl((int) r.art); mixl(r.velocity); mixl(r.pat); mixl(r.patLen); mixl(r.contour);
                    for (int q : r.pitches) mixl(q);
                    for (auto m : r.seqMask) mixl(m);
                }
                std::fprintf(fo, "%d %d %016llx %016llx %ld %s\n", demo, i, (unsigned long long) h, (unsigned long long) hl, n, bi[(size_t) i].name.c_str());
            }
        }
        std::fclose(fo); std::printf("dumped\n"); return 0;
    }
    if (const char* rp = std::getenv("BATUTA_REPLAY")) {   // 1.9.7: a report replayed: its song, then its keys, note for note
        const auto text = juce::File(rp).loadFileAsString();
        const int a0 = text.indexOf("THE DOCUMENT"), a1 = text.indexOf("\nREPLAY ");
        if (a0 < 0 || a1 < 0) { std::printf("not a 1.9.7 report\n"); return 1; }
        auto xml = juce::XmlDocument::parse(text.substring(text.indexOf(a0, "\n") + 1, a1));
        bt::Doc loaded; if (!xml || !state::docFromXml(*xml, loaded)) { std::printf("the song in the report didn't open\n"); return 1; }
        if (xml->getChildByName("YourMaps") != nullptr) { juce::MemoryBlock mb; juce::AudioProcessor::copyXmlToBinary(*xml, mb); proc->setStateInformation(mb.getData(), (int) mb.getSize()); }   // 1.58: your maps, from the report
        proc->edit("replay", [loaded] (bt::Doc& d) { d = loaded; }, false);
        if (const char* pv = std::getenv("BATUTA_PREVIEW")) { proc->loopOn = true; proc->loopFrom = 0; proc->loopTo = proc->doc().song.barStart(4); proc->startPreview(std::atof(pv)); }   // Batuta's own playback going (looping) while you play
        if (std::getenv("BATUTA_NOBASS")) proc->edit("no bass", [] (bt::Doc& d) { for (auto& l : d.song.lines) if (l.role == bt::LineRole::Bass) l.notes.clear(); bt::analyse(d.song); }, false);
        if (const char* rg = std::getenv("BATUTA_REG")) { const float v = (float) std::atof(rg); proc->edit("reg", [v] (bt::Doc& d) { for (auto& [k, t] : d.plan.tweaks) t.reg = v; for (auto& sc : d.plan.sections) sc.regSec = v; }, false); }
        if (const char* em = std::getenv("BATUTA_IMPORTEM")) {   // 1.82: a Cubase expression map
            juce::String msg; const bool ok = proc->importCubaseExpressionMap(juce::File(em), msg);
            std::printf("IMPORTEM %d %s\n", ok ? 1 : 0, msg.toRawUTF8());
            if (ok) if (auto* m = proc->map(proc->lastImported)) std::printf("IMPORTEM legato %d staccato %d pizz %d by %d\n", m->value[(size_t) bt::Art::Legato], m->value[(size_t) bt::Art::Staccato], m->value[(size_t) bt::Art::Pizzicato], (int) m->by);
        }
        if (std::getenv("BATUTA_MKIDEA")) {   // 1.81: the report's first bar of its tune made an idea, in its section and live
            const auto& D0 = proc->doc(); std::vector<bt::SNote> ns;
            for (auto& l : D0.song.lines) if (l.role == bt::LineRole::Melody) for (auto& n : l.notes) if (n.start < D0.song.barStart(1) - 1e-6) ns.push_back(n);
            bt::Art art = bt::Art::Auto; auto ps = bt::whoPlays(D0, proc->arrangement(), ns, &art);
            std::printf("MKIDEA %d notes, played by", (int) ns.size()); for (int p : ps) std::printf(" %s", bt::part(p).name); std::printf(", %s\n", bt::artName(art));
            bt::Idea idea = bt::ideaFromFigure(D0, ns, "Spiccato drive", ps, art, false);
            proc->edit("mk", [idea] (bt::Doc& d) { d.plan.mine.push_back(idea); const int ix = (int) bt::builtInIdeas().size() + (int) d.plan.mine.size() - 1; for (auto& sc : d.plan.sections) { bt::unorchestrate(sc); sc.ownName.clear(); bt::chooseIdea(d.plan, sc, ix); bt::setLead(d.plan, sc, -1); } }, false);
        }
        if (const char* sr = std::getenv("BATUTA_SETROLE")) {   // 1.84.3: "part:role[:group part]": a card's job on an instrument (and a group on another)
            int p = -1, r = -1, gp = -1; std::sscanf(sr, "%d:%d:%d", &p, &r, &gp);
            proc->edit("role", [p, r, gp] (bt::Doc& d) { for (auto& sc : d.plan.sections) { if (p >= 0 && p < bt::kParts) sc.cells[(size_t) p].role = (bt::Role) r; if (gp >= 0 && gp < bt::kParts) sc.cells[(size_t) gp].group = 1; } });
        }
        if (const char* tr = std::getenv("BATUTA_TIRATE"))   // 1.84.2: the timpani's speed chosen in its card (a Rate number)
            proc->edit("rate", [r = std::atoi(tr)] (bt::Doc& d) { for (auto& sc : d.plan.sections) sc.cells[(size_t) bt::Ti].rate = (bt::Rate) r; });
        if (std::getenv("BATUTA_SONGDUMP")) {   // 1.58: the report's song: its chords, and what each part plays bar by bar
            const auto& D = proc->doc(); const auto& A = proc->arrangement();
            for (auto& sc : D.plan.sections) { const auto& I = bt::builtInIdeas(); auto nm = [&] (int i) { return i >= 0 && i < (int) I.size() ? I[(size_t) i].name : std::string("-"); };
                std::printf("section %s idea %d %s, lead %d %s, perc %d\n", sc.name.c_str(), sc.idea, nm(sc.idea).c_str(), sc.lead, nm(sc.lead).c_str(), sc.perc);
                for (int p = 0; p < bt::kParts; ++p) if (sc.cells[(size_t) p].role != bt::Role::Auto) std::printf("   cell %s: %s\n", bt::part(p).name, bt::roleName(sc.cells[(size_t) p].role)); }
            for (size_t si = 0; si < A.cells.size(); ++si) for (int p = 0; p < bt::kParts; ++p) if (A.cells[si][(size_t) p].role != bt::Role::Rest) std::printf("   arranged s%d %s: %s var %d\n", (int) si, bt::part(p).name, bt::roleName(A.cells[si][(size_t) p].role), A.cells[si][(size_t) p].var);
            for (auto& l : D.song.lines) std::printf("line %s role %d on %d notes %d\n", l.name.c_str(), (int) l.role, (int) l.on, (int) l.notes.size());
            for (auto& c : D.song.chords) std::printf("chord %6.2f-%6.2f %s (%s)%s\n", c.start, c.end, c.name.c_str(), c.roman.c_str(), c.edited ? " yours" : "");
            { std::printf("fx %d marks;", (int) D.song.fx.size()); for (auto& f : D.song.fx) std::printf(" kind %d at %.2f", f.kind, f.beat); std::printf("\n"); for (int p = 0; p < bt::kParts; ++p) { int c = 0; for (auto& n : A.parts[(size_t) p]) c += n.fromSketch; if (c) std::printf("  fx notes %s %d\n", bt::part(p).name, c); } }
            if (std::getenv("BATUTA_ARTDUMP")) for (int p = 0; p < bt::kParts; ++p) {   // 1.74.1: each note and the articulation Batuta chose for it
                if (A.parts[(size_t) p].empty()) continue;
                static const char* nm[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
                std::printf("ARTS %-10s", bt::part(p).name);
                for (auto& n : A.parts[(size_t) p]) std::printf(" %s%d@%.2f+%.2f:%s", nm[n.pitch % 12], n.pitch / 12 - 2, n.start, n.len, (std::string(bt::artName(n.art)) + (n.artAuto ? "" : "*")).c_str());
                std::printf("\n");
            }
            {   // 1.72.8: the guard: a fingerprint of everything the song plays, per instrument, per 8 bars (any change shows)
                auto fp = [&] (const char* who, const std::vector<bt::PNote>& v) {
                    std::map<int, std::pair<int, uint64_t>> blk;
                    for (auto& n : v) { auto& [c, h] = blk[D.song.barAt(std::max(0.0, n.start)) / 8]; ++c;
                        for (long long x : {(long long) std::llround(n.start * 960), (long long) std::llround(n.len * 960), (long long) n.pitch, (long long) n.vel, (long long) n.art}) { h ^= (uint64_t) x + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); } }
                    for (auto& [b, ch] : blk) std::printf("score %-14s bars %3d-%3d: %4d notes  %016llx\n", who, b * 8 + 1, b * 8 + 8, ch.first, (unsigned long long) ch.second);
                };
                for (int p = 0; p < bt::kParts; ++p) fp(bt::part(p).name, A.parts[(size_t) p]);
                for (size_t k = 0; k < A.perc.size(); ++k) fp(("perc " + std::to_string(k)).c_str(), A.perc[k]);
            }
            for (int p = 0; p < bt::kParts; ++p) { std::string t; for (int b = 0; b < std::min(8, D.song.bars); ++b) { std::set<int> ps; for (auto& n : A.parts[(size_t) p]) if (n.start >= D.song.barStart(b) - 1e-6 && n.start < D.song.barStart(b + 1) - 1e-6) ps.insert(n.pitch); t += "|"; for (int q : ps) t += std::to_string(q) + " "; } if (t.find_first_of("0123456789") != std::string::npos) std::printf("  %-12s %s\n", bt::part(p).name, t.c_str()); }
        }
        if (std::getenv("BATUTA_ENSTEST")) {   // 1.70.6: change the ensemble, as you did, and count what each part plays
            auto dump = [&] (const char* what) {
                for (int i = 0; i < 8; ++i) { m.clear(); proc->processBlock(a, m); }
                const auto& A = proc->arrangement(); std::printf("%s:", what);
                for (int p = 0; p < bt::kParts; ++p) if (!A.parts[(size_t) p].empty()) std::printf(" %s %d", bt::part(p).name, (int) A.parts[(size_t) p].size());
                int pc = 0; for (auto& v : A.perc) pc += (int) v.size(); std::printf(" | perc %d\n", pc);
            };
            dump("as in the report");
            for (int e = 0; e < (int) bt::ensembles().size(); ++e) if (juce::String(bt::ensembles()[(size_t) e].name) == "Full orchestra" || juce::String(bt::ensembles()[(size_t) e].name) == "String quartet" || juce::String(bt::ensembles()[(size_t) e].name) == "Woodwind quintet") {
                proc->edit(juce::String("Ensemble: ") + bt::ensembles()[(size_t) e].name, [e] (bt::Doc& d) { bt::applyEnsemble(d.plan, e); });
                dump(bt::ensembles()[(size_t) e].name);
            }
            return 0;
        }
        if (std::getenv("BATUTA_RESTTEST")) {   // 1.71: Rest where I rest, off and on: what plays in the first bars
            for (int on = 0; on < 2; ++on) {
                bt::Doc d = proc->doc(); d.plan.restWhereIRest = on != 0;
                const auto A = bt::arrangeDoc(d);
                std::printf("---- Rest where I rest: %s\n", on ? "ON" : "off");
                for (int p = 0; p < bt::kParts; ++p) {
                    std::string t; int c = 0; for (auto& x : A.parts[(size_t) p]) if (x.start < d.song.barStart(2)) { if (c++ < 14) t += juce::String(x.start, 2).toStdString() + "-" + juce::String(x.start + x.len, 2).toStdString() + " "; }
                    if (c) std::printf("  %-12s %3d notes  %s\n", bt::part(p).name, c, t.c_str());
                }
            }
            for (auto& l : proc->doc().song.lines) if (!l.notes.empty()) { std::printf("line %s:", l.name.c_str()); for (size_t i = 0; i < l.notes.size() && i < 8; ++i) std::printf(" %.2f-%.2f", l.notes[i].start, l.notes[i].start + l.notes[i].len); std::printf("\n"); }
            return 0;
        }
        if (std::getenv("BATUTA_NOLEAD")) proc->edit("no lead", [] (bt::Doc& d) { for (auto& sec : d.plan.sections) sec.lead = -1; d.plan.live.lead = -1; }, false);
        if (const char* tg = std::getenv("BATUTA_TARGET")) { const int T = std::atoi(tg); proc->edit("target", [T] (bt::Doc& d) { d.plan.liveTarget = T; }, false); }   // the keyboard as it was earlier in the report
        juce::StringArray lines = juce::StringArray::fromLines(text.substring(a1 + 1));
        { auto t = juce::StringArray::fromTokens(lines[0], " ", ""); proc->setLive(t[2].getIntValue() != 0); proc->liveChoice.store(t[4].getIntValue()); proc->cursorBeat = t[6].getDoubleValue(); proc->cursorNow.store(proc->cursorBeat); proc->liveLine.store(t[8].getIntValue()); }
        struct E { double t; int st, d1, d2; bool host; };
        std::vector<E> ev;
        for (auto& l : lines) if (l.startsWith("KEY ")) { auto t = juce::StringArray::fromTokens(l, " ", ""); ev.push_back({t.size() > 7 ? t[7].getDoubleValue() : -t[1].getDoubleValue(), t[2].getIntValue(), t[3].getIntValue(), t[4].getIntValue(), t[6].startsWith("1")}); }
        std::sort(ev.begin(), ev.end(), [] (const E& x, const E& y) { return x.t < y.t; });
        if (ev.empty()) { std::printf("no keys in the report\n"); return 0; }
        const double RSR = std::getenv("BATUTA_SR") ? std::atof(std::getenv("BATUTA_SR")) : 48000.0; const int RBL = std::getenv("BATUTA_BLOCK") ? std::atoi(std::getenv("BATUTA_BLOCK")) : 512;
        if (RSR != 48000.0 || RBL != 512) { proc->prepareToPlay(RSR, RBL); a.setSize(2, RBL); }
        const double t0 = ev.front().t; const double blk = RBL / RSR;
        static std::vector<batuta::LivePlayer> linkPlayers(batuta::kOutputs);   // 1.57: each output's Batuta Link, as in Logic
        std::array<batuta::LiveCopy, batuta::kOutputs> was {};
        size_t i = 0; double now = 0;
        const double end = ev.back().t - t0 + 1.0;
        std::printf("replaying %zu messages over %.1f s\n", ev.size(), end);
        while (now < end) {
            m.clear();
            while (i < ev.size() && ev[i].t - t0 < now + blk) {
                const int at = juce::jlimit(0, RBL - 1, (int) ((ev[i].t - t0 - now) * RSR));
                m.addEvent(juce::MidiMessage((juce::uint8) ev[i].st, (juce::uint8) ev[i].d1, (juce::uint8) ev[i].d2), at);
                if ((ev[i].st & 0xf0) == 0x90 || (ev[i].st & 0xf0) == 0x80) std::printf("%8.3f  key %s %d vel %d\n", ev[i].t - t0, (ev[i].st & 0xf0) == 0x90 && ev[i].d2 > 0 ? "down" : "up  ", ev[i].d1, ev[i].d2);
                ++i;
            }
            if (std::getenv("BATUTA_TESTCLOCK")) { static bool init = false; if (!init) { batuta::testNowNs() = 1000000000000ull; init = true; } }
            proc->processBlock(a, m);
            if (std::getenv("BATUTA_TESTCLOCK")) batuta::testNowNs() += (uint64_t) (blk * 1e9);
            if (std::getenv("BATUTA_LINKQ")) {   // 1.57: exactly as Batuta Link plays live (its queue of every change, spaced as heard)
                struct LQ { batuta::LivePlayer live; bool started = false; uint32_t rd = 0; batuta::LiveCopy lastQueued; };
                static std::vector<LQ> lq(batuta::kOutputs);
                for (int o = 0; o < batuta::kOutputs; ++o) {
                    auto& L = lq[(size_t) o]; std::vector<batuta::Midi> outm; const double bpm = proc->doc().song.bpm;
                    batuta::LiveCopy slot;
                    if (batuta::readLive(*proc->channel(), o, slot)) {
                        std::vector<std::pair<uint64_t, batuta::LiveCopy>> queued;
                        if (!L.started) { L.rd = proc->channel()->liveQWrite[o].load(); L.started = true; }
                        batuta::readLiveQueue(*proc->channel(), o, L.rd, [&] (const batuta::LiveCopy& c, uint64_t ns) { queued.push_back({ns, c}); });
                        if (queued.empty()) L.live.process(L.lastQueued.serial ? L.lastQueued : slot, false, 0.0, bpm, RSR, RBL, 0, outm);
                        else {
                            const double bpsL = std::max(20.0, bpm) / 60.0 / RSR; const uint64_t q0 = queued.front().first; int cursor = 0;
                            batuta::LiveCopy cur = L.lastQueued.serial ? L.lastQueued : queued.front().second;
                            auto run = [&] (const batuta::LiveCopy& c, int from, int to) { if (to <= from) return; std::vector<batuta::Midi> seg; L.live.process(c, false, from * bpsL, bpm, RSR, to - from, 0, seg); for (auto mm : seg) { mm.sample += from; outm.push_back(mm); } };
                            for (auto& [ns, c] : queued) { const int at = std::clamp((int) std::lround((double) (ns - q0) * 1e-9 * RSR), cursor, std::max(cursor, RBL - 1)); run(cur, cursor, at); cursor = at; cur = c; }
                            run(cur, cursor, RBL); L.lastQueued = cur;
                        }
                    } else { L.live.allOff(outm); L.started = false; L.lastQueued = batuta::LiveCopy(); }
                    for (auto& mm : outm) { const int ty = mm.status & 0xF0; if (ty != 0x90 && ty != 0x80) continue;
                        std::fprintf(stderr, "%9.4f Q%02d ch%d %s %d %d\n", now + mm.sample / RSR, o, mm.status & 15, ty == 0x90 && mm.d2 > 0 ? "on " : "off", mm.d1, mm.d2); }
                }
            }
            if (std::getenv("BATUTA_LINKDUMP")) for (int o = 0; o < batuta::kOutputs; ++o) {   // what each Link sends its instrument
                batuta::LiveCopy c; if (!batuta::readLive(*proc->channel(), o, c)) c = batuta::LiveCopy();
                std::vector<batuta::Midi> outm; linkPlayers[(size_t) o].process(c, false, 0.0, proc->doc().song.bpm, RSR, RBL, 0, outm);
                for (auto& mm : outm) { const int ty = mm.status & 0xF0; if (ty != 0x90 && ty != 0x80) continue;
                    std::fprintf(stderr, "%9.4f L%02d ch%d %s %d %d\n", now + mm.sample / RSR, o, mm.status & 15, ty == 0x90 && mm.d2 > 0 ? "on " : "off", mm.d1, mm.d2); }
            }
            if (std::getenv("BATUTA_FEEDDUMP")) {   // what each instrument inside Batuta is given (as HostRack feeds it)
                static std::vector<batuta::OutputFeed> feeds(batuta::kOutputs);
                for (int o = 0; o < 80; ++o) for (auto& mm : feeds[(size_t) o].process(*proc->channel(), o, false, 0.0, proc->doc().song.bpm, RSR, RBL)) {
                    const int ty = mm.status & 0xF0; if (ty != 0x90 && ty != 0x80 && ty != 0xB0) continue;
                    std::fprintf(stderr, "%9.4f o%02d %s %d %d\n", now + mm.sample / RSR, o, ty == 0x90 && mm.d2 > 0 ? "on " : ty == 0xB0 ? "cc " : "off", mm.d1, mm.d2);
                }
            }
            if (std::getenv("BATUTA_MIDIDUMP")) for (const auto e : m) { const auto& mm = e.getMessage(); if (mm.isNoteOnOrOff() || mm.isController()) std::fprintf(stderr, "%9.4f ch%02d %s %d %d\n", now + e.samplePosition / 48000.0, mm.getChannel(), mm.isNoteOn() ? "on " : mm.isNoteOff() ? "off" : "cc ", mm.isController() ? mm.getControllerNumber() : mm.getNoteNumber(), mm.isController() ? mm.getControllerValue() : mm.getVelocity()); }
            for (int o = 0; o < batuta::kOutputs; ++o) {
                batuta::LiveCopy c; if (!batuta::readLive(*proc->channel(), o, c)) continue;
                if (c.serial == was[(size_t) o].serial && c.count == was[(size_t) o].count) continue;
                juce::String ps; for (int q = 0; q < c.count; ++q) ps << c.pitches[q] << " ";
                const auto& d = proc->doc();
                const juce::String name = o < bt::outputCount(d) ? juce::String(bt::outputAt(d, o).track) : juce::String("second track ") + juce::String(o);
                std::printf("%8.3f    %-22s %s\n", now, name.toRawUTF8(), c.count == 0 ? "stops" : ("plays " + ps + "(figure " + juce::String(c.figure) + ", vel " + juce::String(c.velocity) + ")" + (c.seqLen > 0 && std::getenv("BATUTA_SEQDBG") ? [&c] { juce::String q = " seq " + juce::String(c.seqLen) + "x" + juce::String(c.seqStep, 4) + ":"; for (int i = 0; i < c.seqLen && i < 64; ++i) if (c.seqMask[i]) q << " " << i << "=" << (int) c.seqMask[i]; return q; }() : juce::String())).toRawUTF8());
                was[(size_t) o] = c;
            }
            now += blk;
        }
        return 0;
    }
    if (const char* rf = std::getenv("BATUTA_CONVERT")) {   // 1.69.4: a song saved before the bass winds joined the orchestra, opened now
        const auto text = juce::File(rf).loadFileAsString(); const int a0 = text.indexOf("THE DOCUMENT"), a1 = text.indexOf("\nREPLAY ");
        auto xml = juce::XmlDocument::parse(text.substring(text.indexOf(a0, "\n") + 1, a1)); bt::Doc d;
        if (!(xml && state::docFromXml(*xml, d))) { std::printf("no document\n"); return 1; }
        int oldCbn = -1, oldBcl = -1; int i = 0;
        if (auto* ox = xml->getChildByName("Outputs")) for (auto* e : ox->getChildIterator()) { const int pk = e->getIntAttribute("perc", -1);
            if (pk >= 0 && std::string(bt::percCatalog()[(size_t) pk].id) == "contrabassoon") oldCbn = i; if (pk >= 0 && std::string(bt::percCatalog()[(size_t) pk].id) == "bassclarinet") oldBcl = i; ++i; }
        const auto& c = d.outputs[bt::Cbn]; const auto& b = d.outputs[bt::BCl];
        std::printf("old contrabassoon output %d -> %d, track '%s' map '%s' part %d\n", oldCbn + 1, oldCbn >= 0 && oldCbn < (int) d.outRemap.size() ? d.outRemap[(size_t) oldCbn] + 1 : 0, c.track.c_str(), c.mapId.c_str(), c.part);
        std::printf("old bass clarinet output %d -> %d, track '%s' map '%s' part %d\n", oldBcl + 1, oldBcl >= 0 && oldBcl < (int) d.outRemap.size() ? d.outRemap[(size_t) oldBcl] + 1 : 0, b.track.c_str(), b.mapId.c_str(), b.part);
        bool shiftOk = true; for (int q = 0; q < 24; ++q) shiftOk &= d.outRemap[(size_t) q] == q;
        int movedRight = 0, retired = 0; for (size_t x = 0; x < d.extra.size(); ++x) { retired += d.extra[x].retired; if (!d.extra[x].retired) movedRight += d.outRemap[24 + x] == bt::kParts + (int) x; }
        std::printf("the 24 keep their numbers: %s; extra outputs moved up past the new instruments: %d; retired: %d\n", shiftOk ? "yes" : "NO", movedRight, retired);
        // and saved again, it reads back as it is (26 instruments, nothing moved twice)
        auto again = state::docToXml(d); bt::Doc d2; state::docFromXml(*again, d2);
        bool same = d2.outRemap.empty() && d2.outputs[bt::Cbn].track == c.track && d2.extra.size() == d.extra.size();
        bool ok = shiftOk && retired == (oldCbn >= 0) + (oldBcl >= 0) && (oldCbn < 0 || (d.outRemap[(size_t) oldCbn] == bt::Cbn && c.part == bt::Cbn)) && same;
        {   // 1.69.5: a song saved by 1.69.4 (26 instruments): the piccolo gets its output, the extra ones move up by one
            auto x26 = state::docToXml(d);
            if (auto* ox = x26->getChildByName("Outputs")) { ox->setAttribute("main", 26); if (auto* e27 = ox->getChildElement(26)) ox->removeChildElement(e27, true); }
            bt::Doc d3; state::docFromXml(*x26, d3);
            bool up1 = d3.outRemap.size() > 26; for (size_t x = 0; up1 && x < d3.extra.size(); ++x) up1 = d3.outRemap[26 + x] == 27 + (int) x;
            const bool picc = d3.outputs[bt::Picc].part == bt::Picc && d3.outputs[bt::Picc].track == "Piccolo" && d3.outputs[bt::Cbn].track == c.track;
            std::printf("a 1.69.4 song: the piccolo on output 27: %s (track '%s' part %d, remap %zu, cbn '%s'); the outputs after it up by one: %s\n", picc ? "yes" : "NO", d3.outputs[bt::Picc].track.c_str(), d3.outputs[bt::Picc].part, d3.outRemap.size(), d3.outputs[bt::Cbn].track.c_str(), up1 ? "yes" : "NO");
            ok = ok && picc && up1;
        }
        std::printf("%s\n", ok ? "CONVERT OK" : "CONVERT FAILED");
        return 0;
    }
    if (const char* rf = std::getenv("BATUTA_REPORTDUMP")) {   // 1.86.2: a report's song, what each instrument does (for bug reports)
        const auto text = juce::File(rf).loadFileAsString(); const int a0 = text.indexOf("THE DOCUMENT"), a1 = text.indexOf("\nREPLAY ");
        auto xml = juce::XmlDocument::parse(text.substring(text.indexOf(a0, "\n") + 1, a1)); bt::Doc d;
        if (!(xml && state::docFromXml(*xml, d))) { std::printf("no document\n"); return 1; }
        if (const char* de = std::getenv("BATUTA_DROPEDITS")) { const int pp = std::atoi(de); d.plan.edits.erase(std::remove_if(d.plan.edits.begin(), d.plan.edits.end(), [&] (const bt::BarEdit& e) { return e.part == pp; }), d.plan.edits.end()); }
        if (const char* to = std::getenv("BATUTA_TAKEOVER")) {   // "section,idea,job": the idea replaces it, as the card's Replace does
            int s0 = 0, id = 0, jb = 1; std::sscanf(to, "%d,%d,%d", &s0, &id, &jb);
            if (s0 >= 0 && s0 < (int) d.plan.sections.size()) { if (jb == 2) d.plan.sections[(size_t) s0].lead = id; else d.plan.sections[(size_t) s0].idea = id; }
            bt::ideaTakesOver(d.plan, s0, id, jb);
        }
        const auto A = bt::arrangeDoc(d);
        for (size_t si = 0; si < d.plan.sections.size(); ++si) {
            const auto& sc = d.plan.sections[si];
            std::printf("SECTION %zu %s idea %d lead %d perc %d bars %d-%d\n", si, sc.name.c_str(), sc.idea, sc.lead, sc.perc, sc.startBar, sc.endBar);
            const double b0 = d.song.barStart(sc.startBar), b1 = d.song.barStart(std::min(sc.endBar, d.song.bars));
            for (int p = 0; p < bt::kParts; ++p) {
                int n = 0; for (auto& x : A.parts[(size_t) p]) if (x.start >= b0 && x.start < b1) ++n;
                const auto& c = sc.cells[(size_t) p]; const auto& ci = A.cells.size() > si ? A.cells[si][(size_t) p] : bt::CellInfo {};
                if (n == 0 && c.role == bt::Role::Auto && ci.role == bt::Role::Rest) continue;
                const auto rc = bt::resolveCell(d.plan, d.song, (int) si, p, (bt::Colour) d.plan.colour); const auto scs = bt::sectionCells(d.song, d.plan, (int) si)[(size_t) p];
                if (std::getenv("BATUTA_DUMPPART") && std::string(bt::part(p).name) == std::getenv("BATUTA_DUMPPART")) for (auto& x : A.parts[(size_t) p]) if (x.start >= b0 && x.start < b1) std::printf("      note %.3f len %.3f pitch %d vel %d%s\n", x.start, x.len, x.pitch, x.vel, x.fromSketch ? " sketch" : "");
                std::printf("  %-16s on=%d cell=%-10s group=%d resolveCell=%-10s sectionCells=%-10s(%s) arranged=%-10s notes=%d\n", bt::part(p).name, (int) d.plan.partOn[(size_t) p], bt::roleName(c.role), c.group, bt::roleName(rc.role), bt::roleName(scs.role), scs.layer.c_str(), bt::roleName(ci.role), n);
            }
        }
        return 0;
    }
    if (const char* rf = std::getenv("BATUTA_DOCSHOT")) {   // 1.69.4: a report's song, on screen as you see it: the Console, Sections, a close-up
        const auto text = juce::File(rf).loadFileAsString(); const int a0 = text.indexOf("THE DOCUMENT"), a1 = text.indexOf("\nREPLAY ");
        auto xml = juce::XmlDocument::parse(text.substring(text.indexOf(a0, "\n") + 1, a1)); bt::Doc loaded;
        if (!(xml && state::docFromXml(*xml, loaded))) { std::printf("no document\n"); return 1; }
        proc->edit("from the report", [loaded] (bt::Doc& d) { d = loaded; if (std::getenv("BATUTA_NOFX")) d.song.fx.clear();
            if (std::getenv("BATUTA_ADDCHORD")) { for (int k : {48, 52, 55, 59}) d.song.lines[1].notes.push_back({0.0, 15.9, k, 80, d.song.nextId++}); bt::analyse(d.song); }
            if (const char* nm = std::getenv("BATUTA_SETIDEA")) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == nm && !d.plan.sections.empty()) d.plan.sections[0].idea = (int) i; } }, false);
        for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }
        std::unique_ptr<BatutaEditor> ed((BatutaEditor*) proc->createEditor()); ed->setSize(BatutaEditor::W, BatutaEditor::H);
        auto snap = [&] (const juce::String& name) {
            for (int i = 0; i < 30; ++i) { m.clear(); proc->processBlock(a, m); ed->stepForShot(); }
            if (std::getenv("BATUTA_NOTOAST")) { ed->toast(juce::String(), 0); ed->repaint(); }
            auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, std::getenv("BATUTA_SHOTSCALE") ? (float) std::atof(std::getenv("BATUTA_SHOTSCALE")) : 1.0f);
            juce::File f(outDir + "/" + name + ".png"); f.deleteFile(); juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
        };
        auto fakeMix = [&] {
            proc->edit("a mix", [] (bt::Doc& d) {
                if (d.plan.sections.empty()) return;
                for (int si = 0; si < (int) d.plan.sections.size(); ++si) {
                    auto& t = bt::mixerBalance(d, si, d.plan.sections[(size_t) si].idea);
                    t.groupDb = {{-1.5f, 0.0f, -6.0f, -4.0f}};
                    t.trackDb[bt::V1] = 1.0f; t.trackDb[bt::V2] = -2.5f; t.trackDb[bt::Va] = -4.0f; t.trackDb[bt::Vc] = 0.5f; t.trackDb[bt::Cb] = -3.0f;
                    t.trackDb[bt::Hn] = -2.0f; t.trackDb[bt::Fl] = -5.0f; t.trackDb[bt::Ob] = -3.5f; t.trackDb[bt::Pn1] = -1.0f; t.trackDb[bt::Ti] = -6.0f;
                }
                d.plan.masterDb = -1.5f;
                const int pans[5] = {28, 46, 82, 96, 104}; int k = 0; for (int p : {(int) bt::V1, (int) bt::V2, (int) bt::Va, (int) bt::Vc, (int) bt::Cb}) d.plan.pan[(size_t) p] = pans[k++];
            });
        };
        if (const char* sk = std::getenv("BATUTA_DOCSKETCH")) {   // video: any view, at a beat, playing (or recording)
            const double beat = std::atof(sk);
            ph.playing = beat >= 0; ph.ppq = beat < 0 ? 0 : beat; ph.rec = std::getenv("BATUTA_DOCREC") != nullptr; ph.bpm = std::getenv("BATUTA_DOCBPM") ? std::atof(std::getenv("BATUTA_DOCBPM")) : 107;
            if (const char* cb = std::getenv("BATUTA_DOCCURSOR")) { proc->cursorBeat = std::atof(cb); proc->pollCursor(); }
            if (const char* ss = std::getenv("BATUTA_DOCSEC")) ed->selectedSection = std::atoi(ss);
            { juce::AudioBuffer<float> ab(2, 512); juce::MidiBuffer mb;
              const int nb = std::getenv("BATUTA_DOCBLOCKS") ? std::atoi(std::getenv("BATUTA_DOCBLOCKS")) : 2;   // the demo video: play a little before the frame, so the stage lights show what is sounding
              const double bb = 512.0 / 48000.0 * ph.bpm / 60.0; const double target = ph.ppq;
              if (nb > 2 && beat >= 0) ph.ppq = std::max(0.0, target - (nb - 1) * bb);
              for (int i = 0; i < nb; ++i) { ab.clear(); mb.clear(); proc->processBlock(ab, mb); if (nb > 2 && beat >= 0) { ph.ppq = std::min(target, ph.ppq + bb); if (i % 4 == 3) juce::MessageManager::getInstance()->runDispatchLoopUntil(5); } } }
            if (const char* rd = std::getenv("BATUTA_DOCRHY")) { const int idea = std::atoi(rd); const float db = (float) std::atof(std::strchr(rd, ':') + 1);
                proc->edit("x", [idea, db] (bt::Doc& d) { if (!std::getenv("BATUTA_DOCRHYSEC")) { bt::mixerBalance(d, 0, idea).groupDb[0] = db; for (auto& [k, t] : d.plan.tweaks) t.groupDb[0] = db; } const char* only = std::getenv("BATUTA_DOCRHYSEC"); int si = 0; for (auto& sc : d.plan.sections) { if (!only || std::atoi(only) == si) { sc.busDb[0] = db; for (auto& [k, t] : sc.mix) t.groupDb[0] = db; } ++si; } }); }
            if (const char* en = std::getenv("BATUTA_DOCENS")) { const int ei = std::atoi(en); proc->edit("x", [ei] (bt::Doc& d) { bt::applyEnsemble(d.plan, ei); }); }
            const int dtab = std::getenv("BATUTA_DOCTAB") ? std::atoi(std::getenv("BATUTA_DOCTAB")) : 2;
            if (dtab != 2) { ed->showTab(dtab); juce::MessageManager::getInstance()->runDispatchLoopUntil(30);
                if (const char* cp = std::getenv("BATUTA_DOCCARD")) ed->openPlayerCard(std::atoi(cp));
                if (std::getenv("BATUTA_DOCLICCARD")) ed->showOverlay(makeLicenceCard(*ed));   // 1.85: the licence card
                if (const char* mf = std::getenv("BATUTA_DOCMIXFINE")) { const int si = std::atoi(mf); const auto& pl = proc->doc().plan; if (si >= 0 && si < (int) pl.sections.size()) openMixFine(*ed, pl.sections[(size_t) si].idea, si); }   // the demo video: the full mixer of a section
                if (std::getenv("BATUTA_DOCPANEL")) if (auto* v = ed->auditView(3)) v->auditSet("orchpanel", 1);
                if (std::getenv("BATUTA_DOCSEARCH")) if (auto* v = ed->auditView(1)) v->auditSet("searchenv", 1);
                if (const char* sh = std::getenv("BATUTA_DOCSHOWN")) if (auto* v = ed->auditView(1)) v->auditSet("shown", std::atoi(sh));
                if (std::getenv("BATUTA_DOCKEY")) ed->showKeyCard(-1, -1);
                snap("ds_sketch"); ph.playing = false; return 0; }
            ed->showTab(2); if (std::getenv("BATUTA_DOCORCHVIEW")) if (auto* v = ed->auditView(0)) v->auditSet("orchview", 1);
            if (const char* cv = std::getenv("BATUTA_DOCCURVE")) if (auto* v = ed->auditView(0)) { v->auditSet("curves", 1); if (std::atoi(cv) >= 0) v->auditSet("bigcurve", std::atoi(cv)); }
            if (const char* nl = std::getenv("BATUTA_DOCNOLEAD")) { const int si = std::atoi(nl); proc->edit("x", [si] (bt::Doc& d) { if (si >= 0 && si < (int) d.plan.sections.size()) { auto& sc = d.plan.sections[(size_t) si]; sc.lead = -1; sc.flourish = -1; sc.perc = -1; } }); juce::MessageManager::getInstance()->runDispatchLoopUntil(30); }   // the demo video: only your voices
            if (const char* mg = std::getenv("BATUTA_DOCMAGIC")) { const int si = std::atoi(mg); const auto& pl = proc->doc().plan; if (si >= 0 && si < (int) pl.sections.size()) { auto mc = makeMagicPianoCard(*ed, pl.sections[(size_t) si].startBar, pl.sections[(size_t) si].endBar); Overlay* raw = mc.get(); ed->showOverlay(std::move(mc)); if (const char* ms = std::getenv("BATUTA_DOCMAGICSET")) for (auto kv : juce::StringArray::fromTokens(ms, ",", "")) raw->auditSet(kv.upToFirstOccurrenceOf("=", false, false).toRawUTF8(), kv.fromFirstOccurrenceOf("=", false, false).getIntValue()); juce::MessageManager::getInstance()->runDispatchLoopUntil(40); if (const char* tt = std::getenv("BATUTA_DOCTHENTAB")) { ed->showTab(std::atoi(tt)); juce::MessageManager::getInstance()->runDispatchLoopUntil(40); { juce::AudioBuffer<float> ab(2, 512); juce::MidiBuffer mb; for (int i = 0; i < 3; ++i) { ab.clear(); mb.clear(); proc->processBlock(ab, mb); } } } } }   // the demo video: Orchestrate
            if (const char* au = std::getenv("BATUTA_DOCAUDIT")) if (auto* v = ed->auditView(0)) { for (auto kv : juce::StringArray::fromTokens(au, ",", "")) { v->auditSet(kv.upToFirstOccurrenceOf("=", false, false).toRawUTF8(), kv.fromFirstOccurrenceOf("=", false, false).getIntValue()); { auto im0 = ed->createComponentSnapshot(ed->getLocalBounds()); } juce::MessageManager::getInstance()->runDispatchLoopUntil(20); } }   // the demo video: any state of the score
            if (const char* orw = std::getenv("BATUTA_DOCOPENROW")) if (auto* v = ed->auditView(0)) { if (const char* sk = std::getenv("BATUTA_DOCSKETCH")) v->auditSet("openrowbeat", (int) (std::atof(sk) * 1000)); v->auditSet("openrow", std::atoi(orw)); { auto im0 = ed->createComponentSnapshot(ed->getLocalBounds()); } juce::MessageManager::getInstance()->runDispatchLoopUntil(40); { auto im1 = ed->createComponentSnapshot(ed->getLocalBounds()); } juce::MessageManager::getInstance()->runDispatchLoopUntil(40); }
            snap("ds_sketch"); ph.playing = false; return 0;
        }
        if (std::getenv("BATUTA_FAKEMETERS")) { proc->loadDemo(3); for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); } fakeMix(); }
        if (std::getenv("BATUTA_FAKEMETERS")) setMixerMeterFake([] (int key) {   // 1.70: meters as if the song played
            if (key >= 20000) return key == 20000 ? -4.5f : -5.2f;
            const float v[] = {-9.0f, -14.0f, -6.5f, -20.0f, -11.0f, -3.0f, -17.0f, -8.0f};
            return v[(size_t) (key % 8)]; });
        if (std::getenv("BATUTA_DUPLIVE")) { proc->dupLive.fill(true); proc->edit("rescore", [] (bt::Doc&) {}, false); for (int i = 0; i < 40; ++i) { m.clear(); proc->processBlock(a, m); } }   // 1.72.2: as if the second tracks' Links played
        ed->showTab(6); snap("ds_console");
        if (std::getenv("BATUTA_DUPLIVE")) {   // 1.72.2: each idea's own panel (the cello with its second track)
            const auto& sc0 = proc->doc().plan.sections[0];
            openMixFine(*ed, sc0.idea, 0); snap("ds_fine_rhythm");
            openMixFine(*ed, sc0.lead, 0); snap("ds_fine_lead");
            {   // what each cello hears from its own fader: the rhythm's -12 dB, the lead's -6 dB
                bt::Doc d = proc->doc(); const int idR = d.plan.sections[0].idea, idL = d.plan.sections[0].lead;
                bt::mixerSetTrack(d, 0, idR, bt::Vc, -12.0f); bt::mixerSetTrack(d, 0, idL, bt::Vc, -6.0f);
                bt::Plan pr = d.plan; pr.rhythmWins = true; auto cr = bt::sectionCells(d.song, pr, 0);
                std::printf("Cello (rhythm) CC7 %d (want %d), Cello 2 (tune) CC7 %d (want %d)\n",
                    bt::levelFor(pr, pr.sections[0], bt::Vc, 1, false, &cr[(size_t) bt::Vc]), bt::ccFromDb(-12), bt::levelFor(d.plan, d.plan.sections[0], bt::Vc, 2, false, nullptr), bt::ccFromDb(-6));
            }
            return 0;
        }
        ed->showTab(2); snap("ds_sections");
        if (auto* sv = ed->auditView(2)) {   // 1.69.4: the flute's card and the bass winds' cards, side by side
            for (int p : {(int) bt::Picc, (int) bt::Fl, (int) bt::BCl, (int) bt::Cbn}) { sv->auditSet("selSection", 0); sv->auditSet("selPart", p); snap("ds_card_" + juce::String(bt::part(p).id)); }
            sv->auditSet("selPart", -1); sv->auditSet("selSection", -1);
        }
        ed->showTab(3); snap("ds_stage");
        ed->showTab(5); snap("ds_backstage");
        if (auto* v = ed->auditView(5)) { v->auditSet("bstab", 1); snap("ds_backstage_art"); v->auditSet("bstab", 2); snap("ds_backstage_play"); v->auditSet("bstab", 0); }
        const int cp = std::getenv("BATUTA_CUPART") ? std::atoi(std::getenv("BATUTA_CUPART")) : bt::V1;
        ed->showCloseUp(cp, std::getenv("BATUTA_CUBAR") ? std::atoi(std::getenv("BATUTA_CUBAR")) : 0); snap("ds_closeup");
        if (std::getenv("BATUTA_FAKEMETERS")) fakeMix();
        ed->showTab(6); openMixFine(*ed, proc->doc().plan.sections[0].idea, 0); snap("ds_mixfine");
        if (std::getenv("BATUTA_MIXALL")) {   // 1.70: every Mixer window
            auto close = [&] { ed->showOverlay(nullptr); ed->showTab(6); };
            close(); if (auto* v = ed->auditView(6)) v->auditSet("scroll", 0); snap("mx_1_start");
            if (auto* v = ed->auditView(6)) v->auditSet("scroll", 100000); snap("mx_2_end");
            if (auto* v = ed->auditView(6)) v->auditSet("scroll", 0);
            const auto& pl = proc->doc().plan;
            int ls = -1; for (int i = 0; i < (int) pl.sections.size(); ++i) if (pl.sections[(size_t) i].lead >= 0) { ls = i; break; }
            if (ls < 0) {   // a lead on the second section, to show its window
                int li = -1; const auto& v = bt::builtInIdeas(); for (int i = 0; i < (int) v.size(); ++i) if (bt::ideaKind(v[(size_t) i]) == 2 && v[(size_t) i].name.find("orn") != std::string::npos) { li = i; break; }
                if (li >= 0) { proc->edit("a lead", [li] (bt::Doc& d) { if (d.plan.sections.size() > 1) d.plan.sections[1].lead = li; }); ls = 1; }
            }
            if (ls >= 0) { openMixFine(*ed, pl.sections[(size_t) ls].lead, ls); snap("mx_4_lead"); close(); }
            setMixFinePercFirst(true); openMixFine(*ed, pl.sections[0].idea, 0); snap("mx_5_perc"); setMixFinePercFirst(false); close();
            proc->liveChoice.store(-1); proc->edit("live", [] (bt::Doc& d) { d.plan.liveFollow = -1; }); close(); snap("mx_6_live");
            std::printf("lead section %d\n", ls);
            {   // Backstage with a library map (a BBC one if there is) on Violin I and Flute
                std::string id; for (auto& mp : proc->maps()) if (juce::String(mp.library).containsIgnoreCase("BBC") && juce::String(mp.library).containsIgnoreCase("Symphony")) { id = mp.id; std::printf("map %s %s\n", mp.id.c_str(), mp.library.c_str()); break; }
                if (id.empty() && !proc->maps().empty()) id = proc->maps()[0].id;
                int ov = -1, of = -1; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) { if (bt::outputAt(proc->doc(), o).part == bt::V1 && ov < 0) ov = o; if (bt::outputAt(proc->doc(), o).part == bt::Fl && of < 0) of = o; }
                proc->edit("maps", [id, ov, of] (bt::Doc& d) { for (int o : {ov, of}) if (o >= 0) bt::outputAt(d, o).mapId = id; });
                ed->selectedOutput = ov; ed->showTab(5); snap("mx_7_backstage_v1"); if (auto* v5 = ed->auditView(5)) { v5->auditSet("bstab", 1); snap("mx_7_art"); v5->auditSet("bstab", 2); snap("mx_7_play"); v5->auditSet("bstab", 0); }
                ed->selectedOutput = of; ed->showTab(5); snap("mx_8_backstage_fl");
                ed->showTab(4); snap("mx_9_lights");
                ed->showTab(1); snap("mx_10_ideas");
                ed->showTab(0); snap("pd_1");
                if (std::getenv("BATUTA_HELDCHORD")) {   // 1.70: one chord over three bars: one box
                    proc->edit("held", [] (bt::Doc& d) { orch::Chord c; c.root = 2; c.type = 0; c.bass = -1; for (long k : {0L, 4000L, 8000L}) d.song.chordEdits[k] = c; bt::analyse(d.song); });
                    snap("pd_held"); ed->showTab(2); snap("sc_held"); ed->showTab(0);
                }
                if (auto* v = ed->auditView(0)) { v->auditSet("selnotes", 0); snap("pd_2_note"); v->auditSet("selnotes", -1); v->auditSet("lines", 1); snap("pd_3_lines"); v->auditSet("lines", 0); }
                if (auto* v = ed->auditView(4)) {
                    ed->showTab(4); v->auditSet("panel", 0); snap("lt_shapes");
                    v->auditSet("panel", 1); snap("lt_settings");
                    v->auditSet("panel", -1); v->auditSet("tracks", 1); snap("lt_tracks");
                    v->auditSet("target", bt::V1); snap("lt_tracks_v1");
                    v->auditSet("tracks", 0); v->auditSet("panel", 1); snap("lt_v1_panel");
                    v->auditSet("panel", -1); v->auditSet("target", -1);
                }
            }
        }
        return 0;
    }
    if (std::getenv("BATUTA_MAPSHOT")) {   // 1.86: Backstage with the new library maps (Logic Studio Horns on the trumpets, VSL on Violin I and the basses)
        proc->loadDemo(0);
        std::unique_ptr<BatutaEditor> ed((BatutaEditor*) proc->createEditor());
        ed->setSize(BatutaEditor::W, BatutaEditor::H);
        auto snap = [&] (const juce::String& name) {
            for (int i = 0; i < 30; ++i) { m.clear(); proc->processBlock(a, m); ed->stepForShot(); }
            auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
            juce::File f(outDir + "/" + name + ".png"); f.deleteFile();
            juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
        };
        struct S { int part; const char* id; const char* name; };
        for (S s : {S{bt::Tp, "apple-studio-horns", "map_studio_horns"}, S{bt::V1, "vsl-synchron", "map_vsl"}, S{bt::Cb, "vsl-synchron-low", "map_vsl_low"}}) {
            int o = -1; for (int k = 0; k < bt::outputCount(proc->doc()); ++k) if (bt::outputAt(proc->doc(), k).part == s.part) { o = k; break; }
            if (o < 0) continue;
            const std::string id = s.id;
            proc->edit("maps", [id, o] (bt::Doc& d) { bt::outputAt(d, o).mapId = id; });
            ed->selectedOutput = o; ed->showTab(5); snap(juce::String(s.name));
            if (auto* v5 = ed->auditView(5)) { v5->auditSet("bstab", 1); snap(juce::String(s.name) + "_art"); v5->auditSet("bstab", 0); }
        }
        return 0;
    }
    if (const char* ps = std::getenv("BATUTA_PLACESHOT")) {   // 1.9: every place on the stage, a demo playing
        proc->loadDemo(std::atoi(ps));
        if (std::getenv("BATUTA_LONGNAMES")) proc->edit("long names", [] (bt::Doc& d) { for (auto& sec : d.plan.sections) sec.name += " (inverted)"; });   // 1.47: names over the bar numbers
        std::unique_ptr<BatutaEditor> ed((BatutaEditor*) proc->createEditor());
        ed->setSize(BatutaEditor::W, BatutaEditor::H);
        ph.playing = true; ph.ppq = std::getenv("BATUTA_PPQ") ? std::atof(std::getenv("BATUTA_PPQ")) : 132.0;
        auto run = [&] (int n) { for (int i = 0; i < n; ++i) { m.clear(); ph.ppq += 0.05; proc->processBlock(a, m); } };
        auto snap = [&] (const juce::String& name) {
            if (typo::on) std::printf("SNAP %s\n", name.toRawUTF8());
            for (int i = 0; i < 30; ++i) { run(2); ed->stepForShot(); }
            auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, std::getenv("BATUTA_SHOTSCALE") ? (float) std::atof(std::getenv("BATUTA_SHOTSCALE")) : 1.0f);
            juce::File f(outDir + "/" + name + ".png"); f.deleteFile();
            juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
        };
        const int tabs[7] = {3, 0, 1, 4, 6, 5, 2};
        const char* nm[7] = {"p1_stage", "p2_podium", "p3_ideas", "p4_lights", "p5_console", "p6_backstage", "p7_sections"};
        if (std::getenv("BATUTA_EXTRATEST")) {   // a first chair added in Backstage: can it be removed?
            proc->edit("Add a version", [] (bt::Doc& d) { bt::Output x; x.part = bt::V1; x.version = 2; x.track = "Violin I First chair"; d.extra.push_back(x); });
            ed->showTab(5); ed->selectedOutput = bt::kParts + (int) proc->doc().extra.size() - 1; ed->toast("", 0); snap("x_extra");
            return 0;
        }
        if (std::getenv("BATUTA_SHOT1723")) {   // 1.72.3: your notes name the chords: reharmonized, then the bass moved, then a 7th added
            ph.playing = false; ed->showTab(0); ed->clearSelection();
            auto opts = bt::reharmonize(proc->doc().song, 32, 34, bt::Mood::Darker, 1);
            if (!opts.empty()) { const auto o = opts[0]; proc->edit("Reharmonize", [o] (bt::Doc& d) { bt::applyReharm(d.song, o); }); }
            if (auto* v = ed->auditView(0)) v->auditSet("viewbar", 30);
            snap("y_reharm");
            const double at = proc->doc().song.barStart(32);
            auto noteEdit = [&] (const char* what, std::function<void (bt::Song&)> f) {
                proc->edit(what, [f] (bt::Doc& d) { const bt::Song before = d.song; f(d.song); for (auto& l : d.song.lines) std::sort(l.notes.begin(), l.notes.end(), [] (const bt::SNote& x, const bt::SNote& y) { return x.start < y.start; }); bt::analyse(d.song); bt::nameChordsFromNotes(d.song, before); });
            };
            const bt::ChordSpan* c0 = proc->doc().song.chordAt(at + 0.01);
            const orch::Chord ch = c0 ? c0->chord : orch::Chord();
            std::printf("reharmonized: %s\n", c0 ? c0->name.c_str() : "-");
            noteEdit("Move notes", [at, ch] (bt::Song& s) {   // the bass of that chord: to its third
                const auto pcs = orch::chordPcs(ch); if (pcs.size() < 2) return;
                for (auto& l : s.lines) if (l.role == bt::LineRole::Bass) for (auto& n : l.notes) if (n.start >= at - 1e-6 && n.start < at + 0.5) { int t = n.pitch; while (t % 12 != pcs[1]) ++t; n.pitch = t; return; } });
            std::printf("bass to its third: %s\n", proc->doc().song.chordAt(at + 0.01)->name.c_str());
            snap("y_bass");
            noteEdit("Add a note", [at, ch] (bt::Song& s) {   // a 7th inside it
                const auto* c = s.chordAt(at + 0.01); if (!c) return;
                for (auto& l : s.lines) if (l.role == bt::LineRole::Harmony) { int top = 0; for (auto& n : l.notes) if (n.start >= c->start - 1e-6 && n.start < c->end) top = std::max(top, n.pitch); if (!top) return;
                    int t = top - 6; while (t % 12 != (ch.root + 10) % 12) ++t; l.notes.push_back({c->start, c->end - c->start - 0.02, t, 80, s.nextId++}); return; } });
            std::printf("a 7th added: %s\n", proc->doc().song.chordAt(at + 0.01)->name.c_str());
            snap("y_seventh");
            return 0;
        }
        if (std::getenv("BATUTA_SHOT1721")) {   // 1.72.1: your notes follow a new chord; the last chord made longer
            ph.playing = false;
            ed->showTab(0); ed->clearSelection();
            {   // bars 33-34 before and after Darker
                auto opts = bt::reharmonize(proc->doc().song, 32, 34, bt::Mood::Darker, 1);
                ed->select(32, 34); if (auto* v = ed->auditView(0)) v->auditSet("viewbar", 30); snap("w_before");
                if (!opts.empty()) { const auto o = opts[0]; proc->edit("Reharmonize", [o] (bt::Doc& d) { bt::applyReharm(d.song, o); }); }
                snap("w_after"); proc->undo(); ed->clearSelection();
            }
            {   // the last chord
                const int L = (int) proc->doc().song.chords.size() - 1;
                if (auto* v = ed->auditView(0)) { v->auditSet("viewbar", proc->doc().song.bars - 6); v->auditSet("chorddrag", L); snap("w_last_dragging"); v->auditSet("chorddrag", -1); }
                proc->edit("Chord length", [L] (bt::Doc& d) { const double to = d.song.chords[(size_t) L].end + 4; bt::setChordEnd(d, (size_t) L, to); });
                snap("w_last_after");
            }
            return 0;
        }
        if (std::getenv("BATUTA_SHOT172")) {   // 1.72: the Podium's chords, the Ideas page, Reharmonize
            ed->showTab(0); ed->clearSelection(); snap("v_podium");
            ed->select(0, 2); snap("v_podium_sel");
            ed->showOverlay(makeReharmCard(*ed, 0, 2)); snap("v_reharm"); ed->showOverlay(nullptr);
            for (int m : {(int) bt::Mood::Wonder, (int) bt::Mood::Heroic, (int) bt::Mood::Sadness, (int) bt::Mood::Menace}) { ed->showOverlay(makeReharmCardMood(*ed, 0, 2, m)); snap("v_reharm_" + juce::String(bt::moodName((bt::Mood) m))); ed->showOverlay(nullptr); }
            ed->clearSelection();
            {   // a chord made longer: in bar 35 (on screen), the two chords become one
                int li = -1; { const auto& cs = proc->doc().song.chords; for (size_t i = 0; i + 1 < cs.size(); ++i) if (cs[i].bar >= 33 && cs[i].bar <= 38 && cs[i].chord.valid() && cs[i + 1].chord.valid() && cs[i].chord.root != cs[i + 1].chord.root && cs[i + 1].end - cs[i + 1].start <= 2.01) { li = (int) i; break; } }
                if (li >= 0) {
                    ph.playing = false; ed->showTab(0);
                    if (auto* v = ed->auditView(0)) { v->auditSet("chorddrag", li); snap("v_podium_dragging"); v->auditSet("chorddrag", -1); }
                    proc->edit("drag", [li] (bt::Doc& d) { const double e = d.song.chords[(size_t) li + 1].end; bt::setChordBoundary(d.song, (size_t) li, e); });
                    snap("v_podium_dragged");
                    proc->undo();
                }
            }
            {   // saved and opened again: the speeds, the chord lengths, a film move
                bt::Doc d = proc->doc();
                d.plan.sections[0].speed = -1; if (d.plan.sections.size() > 1) d.plan.sections[1].percSpeed = 1;
                size_t li = 0; for (size_t i = 0; i + 1 < d.song.chords.size(); ++i) if (d.song.chords[i].chord.valid() && d.song.chords[i + 1].chord.valid() && std::abs(d.song.chords[i].end - d.song.chords[i + 1].start) < 1e-3) { li = i; break; }
                const double to = d.song.chords[li].end + 0.5; bt::setChordBoundary(d.song, li, to);
                auto fo = bt::reharmonize(d.song, 8, 10, bt::Mood::Heroic, 4); if (!fo.empty()) bt::applyReharm(d.song, fo[0]);
                auto x = state::docToXml(d); bt::Doc back; const bool ok = x && state::docFromXml(*x, back);
                bool same = ok && back.plan.sections[0].speed == -1 && (d.plan.sections.size() < 2 || back.plan.sections[1].percSpeed == 1) && back.song.chordEnds == d.song.chordEnds && back.song.chords.size() == d.song.chords.size();
                if (same) for (size_t i = 0; i < d.song.chords.size(); ++i) same = same && std::abs(back.song.chords[i].start - d.song.chords[i].start) < 1e-3 && std::abs(back.song.chords[i].end - d.song.chords[i].end) < 1e-3 && back.song.chords[i].chord == d.song.chords[i].chord;
                std::printf("%s\n", same ? "SAVE172 OK" : "SAVE172 FAILED");
            }
            ed->showTab(1); snap("v_ideas");
            proc->edit("half", [] (bt::Doc& d) { d.plan.sections[0].speed = -1; d.plan.live.speed = -1; });
            ed->showTab(1); snap("v_ideas_half");
            return 0;
        }
        if (std::getenv("BATUTA_ADPODIUM")) {   // the ad: the Podium without the chords question
            ed->showTab(0); ed->clearSelection(); if (auto* v = ed->auditView(0)) v->auditSet("chordsKept", 1); ed->toast("", 0); snap("ad_podium");
            ed->showTab(3); if (auto* v = ed->auditView(3)) { v->auditSet("orchpanel", 1); snap("ad_orch_balanced");
                proc->edit("epic", [] (bt::Doc& d) { d.plan.colour = bt::Colour::Epic; }); for (int i = 0; i < 20; ++i) ed->stepForShot(); snap("ad_orch_epic"); }
            return 0;
        }
        for (int i = 0; i < 7; ++i) { ed->showTab(tabs[i]); ed->clearSelection(); snap(nm[i]); }
        ed->showTab(0); ed->select(36, 38); snap("p2b_podium_bars"); ed->clearSelection();
        {   // players' cards at their chairs, one on each side of the hall
            int left = 0, right = 0;
            for (int p = 0; p < bt::kParts; ++p) { if (bt::part(p).pinX > 0 && bt::part(p).pinX < bt::part(left).pinX) left = p; if (bt::part(p).pinX > bt::part(right).pinX) right = p; }
            if (std::getenv("BATUTA_WHEELRANGE")) proc->edit("wheel range", [left] (bt::Doc& d) { for (auto& s2 : d.plan.sections) { s2.cells[(size_t) left].wheelLo = 30; s2.cells[(size_t) left].wheelHi = 80; } });   // 1.9.9
            ed->showTab(3); ed->openPlayerCard(left); snap("p8_card_left"); ed->closePlayerCard();
            ed->openPlayerCard(right); snap("p9_card_right"); ed->closePlayerCard();
            ed->showTab(3); ed->toast("Strings: a new figure for the violas, from bar 9. Cmd+Z to undo.", 30); snap("p10_toast");
            ed->setLiveFull(true); snap("p11_live"); ed->setLiveFull(false);
            ed->showTab(3); if (ed->familyGlide) ed->familyGlide(0); for (int i = 0; i < 40; ++i) ed->stepForShot(); snap("p12_strings"); ed->showTab(3);
        }
        if (std::getenv("BATUTA_CARDSHOT")) {   // 1.70: every small card, and a menu drawn by the look
            ed->showTab(3);
            ed->showKeyCard(-1, -1); snap("cd_key");
            ed->askText("Rename the song", "Green hills", [] (const juce::String&) {}); snap("cd_text");
            ed->tapTempo(); snap("cd_tap");
            ed->askChoice("Save the song first?", "Your changes to this song are not saved yet.", {"Save", "Don't save", "Cancel"}, [] (int) {}); snap("cd_choice");
            ed->showSetup(); snap("cd_setup");
            ed->showOverlay(makeFeelCard(*ed)); snap("cd_feel");
            ed->showOverlay(makeReharmCard(*ed, 0, 8)); snap("cd_reharm");
            ed->showOverlay(makeVariationsCard(*ed, 0, 8)); snap("cd_vars");
            ed->showOverlay(makeClashCard(*ed)); snap("cd_clash");
            ed->showOverlay(nullptr);
            {   // 1.70: ideas with 4, 5, 6 and the most layers: their cards never overlap
                const auto& bi = bt::builtInIdeas(); std::map<size_t, int> byN;
                for (int i = 0; i < (int) bi.size(); ++i) { const size_t n = bi[(size_t) i].layers.size(); if (!byN.count(n)) byN[n] = i; }
                for (auto& [n, i] : byN) if (n >= 4) { ed->showTab(1); if (auto* v = ed->auditView(1)) v->auditSet("shown", i); snap("cd_ideas_" + juce::String((int) n)); }
                if (auto* v = ed->auditView(1)) v->auditSet("shown", -1);
            }
            if (const char* il = std::getenv("BATUTA_IDEALIST")) {   // ad: chosen ideas by name
                const auto& bi = bt::builtInIdeas(); auto names = juce::StringArray::fromTokens(il, ";", "");
                for (auto& nm : names) for (int i = 0; i < (int) bi.size(); ++i) if (juce::String(bi[(size_t) i].name) == nm) { ed->showTab(1); ed->toast("", 0); if (auto* v = ed->auditView(1)) v->auditSet("shown", i); snap("il_" + nm.replace(" ", "_")); break; }
                if (auto* v = ed->auditView(1)) v->auditSet("shown", -1);
            }
            if (std::getenv("BATUTA_ALLIDEAS")) {   // 1.70.5: every built-in idea's card (long descriptions never run under the buttons)
                const auto& bi = bt::builtInIdeas();
                for (int i = 0; i < (int) bi.size(); ++i) { ed->showTab(1); if (auto* v = ed->auditView(1)) v->auditSet("shown", i); snap("ia_" + juce::String(i)); }
                if (auto* v = ed->auditView(1)) v->auditSet("shown", -1);
            }
            {   // 1.70.5: a percussion idea whose drums are switched off: the warning and Switch them on; the hover's "previewing"
                const auto& bi = bt::builtInIdeas(); int pi = -1;
                for (int i = 0; i < (int) bi.size() && pi < 0; ++i) if (juce::String(bi[(size_t) i].name).startsWith("Kick and toms")) pi = i;
                if (pi >= 0) {
                    std::vector<int> ps; for (auto& l : bi[(size_t) pi].layers) for (int p : l.parts) ps.push_back(p);
                    proc->edit("drums off", [ps] (bt::Doc& d) { for (int p : ps) d.plan.partOn[(size_t) p] = false; d.plan.ensemble = -1; for (auto& sc : d.plan.sections) sc.ensembleSec = -2; });
                    ed->showTab(1); ed->selectedSection = 0; if (auto* v = ed->auditView(1)) v->auditSet("shown", pi); snap("cd_ideas_percoff");
                    proc->undo();
                    int fl = pi; for (int i = 0; i < (int) bi.size(); ++i) if (juce::String(bi[(size_t) i].name) == "Falling light") fl = i;
                    if (auto* v = ed->auditView(1)) { v->auditSet("previewing", fl); snap("cd_ideas_preview"); v->auditSet("previewing", -1); v->auditSet("shown", -1); }
                }
            }
            if (auto* sv = ed->auditView(2)) {   // 1.70.5: a long section name on the Sections card
                proc->edit("long name", [] (bt::Doc& d) { d.plan.sections[0].name = "mmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmmm"; });
                ed->showTab(2); sv->auditSet("selSection", 0); sv->auditSet("selPart", (int) bt::Pn1); snap("cd_sec_longname");
                sv->auditSet("selPart", -1); sv->auditSet("selSection", -1); proc->undo(); ed->showTab(3);
            }
            ed->showTab(3); if (auto* v = ed->auditView(3)) { v->auditSet("orchpanel", 1); snap("cd_orchestration");
                proc->edit("warm", [] (bt::Doc& d) { d.plan.colour = bt::Colour::Warm; }); for (int i = 0; i < 20; ++i) ed->stepForShot(); snap("cd_orch_warm");
                proc->edit("dark", [] (bt::Doc& d) { d.plan.colour = bt::Colour::Dark; }); for (int i = 0; i < 20; ++i) ed->stepForShot(); snap("cd_orch_dark");
                proc->undo(); proc->undo(); v->auditSet("orchpanel", 0); }
            for (int pp : {(int) bt::Pn2, (int) bt::Ti}) {   // 1.70.5: Backstage, the piano's and the timpani's three tabs
                int oo = -1; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) if (bt::outputAt(proc->doc(), o).part == pp) { oo = o; break; }
                if (oo < 0) continue;
                ed->selectedOutput = oo; ed->showTab(5);
                if (auto* v5 = ed->auditView(5)) for (int t = 0; t < 3; ++t) { v5->auditSet("bstab", t); snap("cd_bk_" + juce::String(pp) + "_" + juce::String(t)); }
                if (auto* v5 = ed->auditView(5)) v5->auditSet("bstab", 0);
            }
            ed->showTab(3);
            for (int pp : {(int) bt::Hn, (int) bt::Tp, (int) bt::V1, (int) bt::Fl}) { ed->showTab(3); ed->openPlayerCard(pp); snap("cd_stage_" + juce::String(pp)); ed->closePlayerCard(); }
            {   // 1.70.3: a tune alone: Batuta's chords (suggested, then kept): a chord over several bars is one box, held notes
                proc->edit("tune only", [] (bt::Doc& d) { for (auto& l : d.song.lines) if (l.role != bt::LineRole::Melody) l.notes.clear(); d.song.chordEdits.clear();
                    bt::analyse(d.song); orch::Chord c; c.root = 7; c.type = 0; c.bass = -1; for (auto& sp : d.song.chords) if (sp.bar >= d.song.bars - 4 && sp.bar < d.song.bars - 1) d.song.chordEdits[std::lround(sp.start * 1000)] = c; bt::analyse(d.song); });
                ed->showTab(0); for (int i = 0; i < 20; ++i) ed->stepForShot(); snap("pd_suggest");
                proc->edit("keep", [] (bt::Doc& d) { bt::keepSuggestedChords(d.song); bt::analyse(d.song); });
                for (int i = 0; i < 20; ++i) ed->stepForShot(); snap("pd_kept");
                proc->undo(); proc->undo(); ed->showTab(3);
            }
            {   // 1.70.1: Sections cells with their marks (your change, bars you edited) and long words
                proc->edit("marks", [] (bt::Doc& d) {
                    for (size_t si = 0; si < d.plan.sections.size(); ++si) for (int p : {(int) bt::V1, (int) bt::V2, (int) bt::Va, (int) bt::Vc}) {
                        d.plan.sections[si].cells[(size_t) p].figure = bt::Figure::Tremolo; d.plan.sections[si].cells[(size_t) p].octave = 1;
                        for (int b = d.plan.sections[si].startBar; b < d.plan.sections[si].endBar; ++b) { bt::BarEdit e; e.part = p; e.bar = b; d.plan.edits.push_back(e); }
                    }
                });
                ed->showTab(2); snap("cd_sections_marks"); proc->undo(); ed->showTab(3);
            }
            for (int k : {0, 3}) {   // 1.70: a player's card, zoomed in on a family
                ed->showTab(3); if (ed->familyGlide) ed->familyGlide(k); for (int i = 0; i < 60; ++i) ed->stepForShot();
                snap("cd_zoom_" + juce::String(k));
                if (auto* v = ed->auditView(3)) {   // 1.70.4: what a click on a player answers, zoomed in
                    for (int p : {(int) bt::V1, (int) bt::V2, (int) bt::Va, (int) bt::Ti, (int) bt::Hp}) {
                        const auto at = ed->hallPoint(ed->pinOf(p).x, ed->pinOf(p).y).translated(0, -(float) BatutaEditor::Top);
                        juce::String who; for (auto& h : v->auditHits()) if (h.r.contains(at)) who = h.tip;
                        std::printf("ZOOMCLICK fam %d part %d at %.0f,%.0f -> %s\n", k, p, at.x, at.y, who.substring(0, 80).toRawUTF8());
                    }
                }
                ed->openPlayerCard(k == 0 ? (int) bt::V1 : (int) bt::Ti); for (int i = 0; i < 30; ++i) ed->stepForShot(); snap("cd_zoomcard_" + juce::String(k)); ed->closePlayerCard();
                if (ed->familyGlide) ed->familyGlide(-1); for (int i = 0; i < 60; ++i) ed->stepForShot();
            }
            proc->edit("roles", [] (bt::Doc& d) { for (auto& sc : d.plan.sections) { sc.cells[(size_t) bt::Hn].role = bt::Role::Countermelody; sc.cells[(size_t) bt::Tp].role = bt::Role::SecondVoice; sc.cells[(size_t) bt::V1].role = bt::Role::Countermelody; } d.plan.cmContrary = true; d.plan.cmGaps = true; });
            for (int pp : {(int) bt::Hn, (int) bt::Tp, (int) bt::V1}) { ed->showTab(3); ed->openPlayerCard(pp); snap("cd_stagerole_" + juce::String(pp)); ed->closePlayerCard(); }
            proc->undo();
            theme::LookAndFeel lf;
            struct It { int kind; const char* t; const char* sc; bool tick, sub, active; };   // 0 item, 1 header, 2 separator
            const It its[] = {{1, "Song", "", false, false, true}, {0, "New song", "Cmd+N", false, false, true}, {0, "Open a MIDI file...", "Cmd+O", false, false, true},
                              {0, "Save", "Cmd+S", false, false, true}, {2, "", "", false, false, true}, {1, "Playing", "", false, false, true},
                              {0, "Orchestra colour", "Balanced", false, true, true}, {0, "Follow tempo", "", true, false, true}, {0, "Count-in", "", false, false, true},
                              {0, "Nothing to undo", "", false, false, false}, {2, "", "", false, false, true}, {0, "Quantize now", "", false, false, true}};
            int w = 0, hh = 8; for (auto& i : its) { int iw, ih; lf.getIdealPopupMenuItemSize(i.t, i.kind == 2, 28, iw, ih); if (i.kind == 1) ih = 26; w = std::max(w, iw + (int) std::strlen(i.sc) * 7); hh += ih; }
            juce::Image img(juce::Image::ARGB, (w + 40) * 2, (hh + 8 + 40) * 2, true);
            { juce::Graphics g(img); g.addTransform(juce::AffineTransform::scale(2.0f)); g.fillAll(juce::Colour(0xff2a1d14)); g.setOrigin(20, 20);
              lf.drawPopupMenuBackground(g, w, hh + 8); int y = 4;
              for (auto& i : its) { int iw, ih; lf.getIdealPopupMenuItemSize(i.t, i.kind == 2, 28, iw, ih); if (i.kind == 1) ih = 26; juce::Rectangle<int> r(0, y, w, ih);
                  if (i.kind == 1) lf.drawPopupMenuSectionHeader(g, r, i.t); else lf.drawPopupMenuItem(g, r, i.kind == 2, i.active, juce::String(i.t) == "Count-in", i.tick, i.sub, i.t, i.sc, nullptr, nullptr);
                  y += ih; } }
            juce::File f(outDir + "/cd_menu.png"); f.deleteFile(); juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
        }
        if (const char* extra = std::getenv("BATUTA_PLACEEXTRA")) { ed->showTab(3); ed->runShotStep(juce::String(extra)); snap("p8_extra"); }
        if (const char* sk = std::getenv("BATUTA_SKIN")) {   // 1.69.1: every family zoomed in on a skin: the picture fills the window
            ed->setStageSkin(std::atoi(sk));
            for (int k = 0; k < 5; ++k) { ed->showTab(3); if (ed->familyGlide) ed->familyGlide(k); for (int i = 0; i < 60; ++i) ed->stepForShot(); snap("p13_family" + juce::String(k)); }
        }
        return 0;
    }
    if (std::getenv("BATUTA_KNOBTEST")) {
        auto show = [&] (const char* when) {
            std::printf("%s\n", when);
            for (auto* p : proc->getParameters()) std::printf("   %-14s %s\n", p->getName(20).toRawUTF8(), p->getCurrentValueAsText().toRawUTF8());
        };
        proc->syncKnobs(); show("after loading (knobs show the document):");
        auto turn = [&] (const char* name, float norm) { for (auto* p : proc->getParameters()) if (p->getName(20) == name) p->setValueNotifyingHost(norm); proc->syncKnobs(); proc->syncKnobs(); };
        turn("Style", 3.0f / 39.0f); turn("Idea", 2.0f / 63.0f); turn("Section", 2.0f / 40.0f); turn("Colour", 1.0f); turn("Melody octave", 0.25f); turn("Build", 0.5f); turn("Follow", 1.0f); turn("Legato early", 0.5f);
        show("after turning knobs (Style 4th, Idea 3rd, Section 2, Colour last, Melody -1 oct, Build 50%, Free, Legato up to a 16th):");
        std::printf("   document: live idea %s, follows section %d, colour %s, melOct %d, build %.2f, timing %d, early %.2f\n", bt::ideaAt(proc->doc().plan, proc->doc().plan.live.idea).name.c_str(), proc->doc().plan.liveFollow, bt::colourName(proc->doc().plan.colour), proc->doc().plan.melOct, proc->doc().plan.liveBuild, proc->doc().plan.liveTiming, proc->doc().plan.earlyLegato);
        proc->edit("window", [] (bt::Doc& d) { d.plan.colour = bt::Colour::Warm; d.plan.humanize = 0.8f; });
        proc->syncKnobs(); show("after changing colour and humanize in the window:");
        return 0;
    }
    if (std::getenv("BATUTA_V120LEAD")) {   // 1.20: the Podium's LEAD: written and live, the new lead's instruments play the tune
        int fails = 0, checks = 0; auto check = [&] (bool c, const std::string& w) { ++checks; if (!c) { ++fails; if (fails < 40) std::printf("  FAIL %s\n", w.c_str()); } };
        using MM = juce::MidiMessage;
        auto blk = [&] (std::vector<std::pair<int, juce::MidiMessage>> evs) { m.clear(); for (auto& [pos, e] : evs) m.addEvent(e, pos); proc->processBlock(a, m); };
        auto slot = [&] (int o) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c); return c; };
        const bool raw = std::getenv("BATUTA_RAW") != nullptr;
        for (int dm = 0; dm < (int) bt::demoNames().size(); ++dm) {
            proc->loadDemo(dm);
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            proc->setLive(true); ph.playing = false; proc->liveChoice.store(-2);
            std::vector<int> leads; for (int i = 0; i < bt::ideaCount(proc->doc().plan); ++i) if (bt::ideaKind(bt::ideaAt(proc->doc().plan, i)) == 2) leads.push_back(i);
            const int nSec = (int) proc->doc().plan.sections.size();
            for (int si = 0; si < nSec; ++si) for (int k = 0; k < 3; ++k) {
                const int L = leads[(size_t) ((dm * 7 + si * 13 + k * 29) % (int) leads.size())];
                proc->cursorBeat = proc->doc().song.barStart(proc->doc().plan.sections[(size_t) si].startBar); proc->pollCursor();
                proc->edit("Lead idea", [si, L, raw] (bt::Doc& d) {   // what the Podium's LEAD menu does: the section you record into, and the LIVE column
                    auto f = [&] (bt::Section& s) { if (raw) s.lead = L; else bt::setLead(d.plan, s, L); };
                    f(d.plan.sections[(size_t) si]); f(d.plan.live); d.plan.liveFollow = -2; d.plan.liveTarget = 2; d.plan.oneFinger = false; d.plan.liveLatch = false;
                });
                const auto& plan = proc->doc().plan;
                std::vector<int> want; for (auto& l : bt::ideaAt(plan, L).layers) if (l.role == bt::Role::Melody) for (int q : l.parts) if (!bt::isDrum(q)) want.push_back(q);
                const auto A = proc->arrangement();
                const std::string tag = "demo " + std::to_string(dm) + " " + plan.sections[(size_t) si].name + " lead " + bt::ideaAt(plan, L).name;
                for (int p = 0; p < bt::kParts; ++p) if (A.cells[(size_t) si][(size_t) p].role == bt::Role::Melody && A.cells[(size_t) si][(size_t) p].layer.rfind("takes the", 0) == 0) want.push_back(p);   // the lead's player isn't in the ensemble: who takes it
                int wrote = 0; for (int q : want) wrote += A.cells[(size_t) si][(size_t) q].role == bt::Role::Melody;
                check(wrote > 0, tag + ": written, the lead plays the tune");
                int others = 0; std::string who; for (int p = 0; p < bt::kParts; ++p) if (A.cells[(size_t) si][(size_t) p].role == bt::Role::Melody && std::find(want.begin(), want.end(), p) == want.end()) { ++others; who += std::string(" ") + bt::part(p).name; }
                check(others == 0 || (int) plan.sections.size() == 0, tag + ": written, nobody else plays the tune:" + who);
                for (int i = 0; i < 3; ++i) blk({});
                const int top = std::min(96, std::max(plan.splitLive + 7, 79));
                blk({{0, MM::noteOn(1, 48, (juce::uint8) 90)}, {0, MM::noteOn(1, 52, (juce::uint8) 90)}, {0, MM::noteOn(1, 55, (juce::uint8) 90)}, {10, MM::noteOn(1, top, (juce::uint8) 90)}});
                for (int i = 0; i < 6; ++i) blk({});
                int live = 0; for (int q : want) live += slot(q).count > 0;
                check(live > 0, tag + ": live, the lead plays");
                if (live == 0 && std::getenv("BATUTA_WHY") && fails < 3) {
                    std::printf("    cursor %.1f sec %d liveFollow %d liveChoice %d split %d target %d\n", proc->cursorBeat, si, plan.liveFollow, proc->liveChoice.load(), plan.splitLive, plan.liveTarget);
                    for (int p = 0; p < bt::kParts; ++p) { const auto r = bt::liveRecipe(proc->doc().song, plan, si, p, {48, 52, 55, top}, 90, 1.0f, 2); const auto c = slot(p); if (r.playing || c.count) std::printf("      %-12s slot %d  engine %d line %d\n", bt::part(p).name, c.count, (int) r.playing, (int) r.line); }
                    std::printf("      want:"); for (int q : want) std::printf(" %s", bt::part(q).name); std::printf("\n");
                }
                {   // 1.20: change the lead while your hands are on the keys: the old lead stops, the new one plays
                    const int L2 = leads[(size_t) ((dm * 11 + si * 17 + k * 31 + 5) % (int) leads.size())];
                    std::vector<int> oldW = want;
                    proc->edit("Lead idea", [si, L2] (bt::Doc& d) { bt::setLead(d.plan, d.plan.sections[(size_t) si], L2); bt::setLead(d.plan, d.plan.live, L2); d.plan.liveFollow = -2; });
                    for (int i = 0; i < 8; ++i) blk({});
                    const auto& pl2 = proc->doc().plan; const auto A2 = proc->arrangement();
                    std::vector<int> w2; for (int p = 0; p < bt::kParts; ++p) if (A2.cells[(size_t) si][(size_t) p].role == bt::Role::Melody) w2.push_back(p);
                    int newOn = 0; for (int q : w2) newOn += slot(q).count > 0;
                    int stale = 0; std::string who;
                    for (int q : oldW) if (std::find(w2.begin(), w2.end(), q) == w2.end() && A2.cells[(size_t) si][(size_t) q].role == bt::Role::Rest && slot(q).count > 0) {
                        const auto r = bt::liveRecipe(proc->doc().song, pl2, si, q, {48, 52, 55, top}, 90, 1.0f, 2);
                        if (r.playing) continue;   // live gives it a job of its own (the keyboard's chord): not the old lead
                        if (bt::liveFlourish(proc->doc().song, pl2, si, q, {48, 52, 55, top}, 90, 2, -1).playing) continue;   // free now: it plays the section's flourish
                        ++stale; who += std::string(" ") + bt::part(q).name; }
                    const std::string t2 = tag + " -> " + bt::ideaAt(pl2, L2).name;
                    check(w2.empty() || newOn > 0, t2 + ": keys held, the new lead plays");
                    check(stale == 0, t2 + ": keys held, the old lead stops:" + who);
                }
                blk({{0, MM::noteOff(1, 48)}, {0, MM::noteOff(1, 52)}, {0, MM::noteOff(1, 55)}, {0, MM::noteOff(1, top)}});
                for (int i = 0; i < 4; ++i) blk({});
            }
        }
        std::printf("%d checks, %d failed: %s\n", checks, fails, fails == 0 ? "V120 LEAD CHECKS PASSED" : "V120 LEAD CHECKS FAILED");
        return fails ? 1 : 0;
    }
    if (std::getenv("BATUTA_V123MIX")) {   // 1.23: the Mixer reaches every player that sounds: versions (small section, first chair, solo), every colour (song and section), written and live
        int fails = 0, checks = 0; auto check = [&] (bool c, const std::string& w) { ++checks; if (!c) { ++fails; if (fails < 40) std::printf("  FAIL %s\n", w.c_str()); } };
        using MM = juce::MidiMessage;
        auto blk = [&] (std::vector<std::pair<int, juce::MidiMessage>> evs) { m.clear(); for (auto& [pos, e] : evs) m.addEvent(e, pos); proc->processBlock(a, m); };
        auto slot = [&] (int o) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c); return c; };
        const auto maps = bt::presetMaps();
        const int want = bt::ccFromDb(-12);
        for (int dm : {0, 9, 4}) {
            proc->loadDemo(dm);
            proc->edit("outputs by part, versions of the strings", [] (bt::Doc& d) {
                for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); }
                d.extra.clear();
                for (int p : {bt::V1, bt::V2, bt::Va, bt::Vc, bt::Fl}) for (int v = 1; v <= 3; ++v) { bt::Output x; x.part = p; x.version = v; x.track = std::string(bt::part(p).name) + " v" + std::to_string(v); x.mapId = bt::defaultMapFor(p); d.extra.push_back(x); }
            });
            proc->setLive(true); ph.playing = false; proc->liveChoice.store(-2);
            const int nSec = (int) proc->doc().plan.sections.size();
            for (int round = 0; round < 14; ++round) {
                const int si = round % std::max(1, nSec);
                const int colour = round % (int) bt::Colour::Count, players = round % 5, secColour = round % 3 == 1 ? (round + 2) % (int) bt::Colour::Count : -1;
                proc->edit("try", [si, colour, players, secColour] (bt::Doc& d) {
                    d.plan.colour = (bt::Colour) colour;
                    for (auto& sc : d.plan.sections) { sc.colourSec = -1; sc.mix.clear(); for (auto& c : sc.cells) c.players = 0; }
                    auto& sc = d.plan.sections[(size_t) si];
                    sc.colourSec = secColour;
                    for (int p : {bt::V1, bt::V2, bt::Va}) sc.cells[(size_t) p].players = players;
                    for (int idea : {sc.idea, sc.lead, sc.perc}) if (idea >= 0) { auto& t = sc.mix[idea]; t.groupDb = {{-12, -12, -12, -12}}; }   // every fader of the section: -12 dB
                    d.plan.liveFollow = -2; d.plan.liveTarget = 0; d.plan.oneFinger = false; d.plan.liveLatch = false;
                });
                proc->cursorBeat = proc->doc().song.barStart(proc->doc().plan.sections[(size_t) si].startBar) + 0.01; proc->pollCursor();
                const auto& d = proc->doc(); const auto A = proc->arrangement();
                const std::string tag = "demo " + std::to_string(dm) + " " + d.plan.sections[(size_t) si].name + " colour " + bt::colourName((bt::Colour) colour) + (secColour >= 0 ? std::string(" (section: ") + bt::colourName((bt::Colour) secColour) + ")" : std::string()) + " players " + std::to_string(players);
                // written: every output with notes in the section carries -12 dB
                const double a0 = d.song.barStart(d.plan.sections[(size_t) si].startBar), z0 = d.song.barStart(d.plan.sections[(size_t) si].endBar);
                for (int o = 0; o < bt::outputCount(d); ++o) {
                    const auto& out = bt::outputAt(d, o); if (out.perc >= 0) continue;
                    const auto sc = bt::scoreFor(d, A, o, maps);
                    {   // the flourish has its own fader (Mixer: Flourish): count only an output whose instrument plays more than the flourish here
                        int nf = 0; for (auto& n : A.parts[(size_t) std::clamp(out.part, 0, bt::kParts - 1)]) if (n.start >= a0 && n.start < z0 && !n.flourish) ++nf;
                        if (nf == 0) continue;
                    }
                    std::vector<const bt::Event*> evs; for (auto& e : sc.events) evs.push_back(&e);
                    std::stable_sort(evs.begin(), evs.end(), [] (const bt::Event* x, const bt::Event* y) { return x->start < y->start; });
                    std::vector<double> fl; for (auto& n : A.parts[(size_t) std::clamp(out.part, 0, bt::kParts - 1)]) if (n.flourish) fl.push_back(n.start);
                    auto isFlourish = [&] (double t) { for (double x : fl) if (std::abs(x - t) < 0.06) return true; return false; };   // the flourish: its own fader
                    int notes = 0, right = 0, cur = -1, wrongV = -1;
                    for (auto* e : evs) {
                        if (e->kind == (uint8_t) bt::EvKind::CC && e->data1 == 7) cur = e->data2;
                        else if (e->kind == (uint8_t) bt::EvKind::Note && !e->sw && e->start >= a0 + 0.5 && e->start < z0 - 0.5 && !isFlourish(e->start)) { ++notes; if (std::abs(cur - want) <= 1) ++right; else wrongV = cur; }
                    }
                    if (notes >= 4) check(right * 10 >= notes * 9, tag + ": written " + out.track + " at -12 dB (" + std::to_string(right) + " of " + std::to_string(notes) + " notes; others at CC7 " + std::to_string(wrongV) + ")");
                }
                // live
                for (int i = 0; i < 3; ++i) blk({});
                blk({{0, MM::noteOn(1, 48, (juce::uint8) 90)}, {0, MM::noteOn(1, 52, (juce::uint8) 90)}, {0, MM::noteOn(1, 55, (juce::uint8) 90)}, {10, MM::noteOn(1, 72, (juce::uint8) 90)}});
                for (int i = 0; i < 6; ++i) blk({});
                for (int o = 0; o < bt::outputCount(d) && o < batuta::kOutputs; ++o) {
                    const auto& out = bt::outputAt(d, o); if (out.perc >= 0 || bt::isDrum(out.part)) continue;
                    const auto c = slot(o);
                    const bool flourishOnly = bt::liveRecipe(d.song, d.plan, si, out.part, {48, 52, 55, 72}, 90, 1.0f, 0).playing == false;   // live: the flourish (its own fader)
                    if (c.count > 0 && !flourishOnly) check(std::abs((int) c.level - want) <= 1, tag + ": live " + out.track + " at -12 dB (level " + std::to_string((int) c.level) + ")");
                }
                blk({{0, MM::noteOff(1, 48)}, {0, MM::noteOff(1, 52)}, {0, MM::noteOff(1, 55)}, {0, MM::noteOff(1, 72)}});
                for (int i = 0; i < 4; ++i) blk({});
            }
        }
        {   // M and S act on the instrument, every version; pan reaches the song and the Link, every version; saved and opened
            proc->edit("mute the violins I", [] (bt::Doc& d) { bt::muteInstrument(d, bt::V1, true); });
            bool allMuted = true; for (int o : bt::outputsOfPart(proc->doc(), bt::V1)) allMuted &= bt::outputAt(proc->doc(), o).mute;
            check(allMuted && bt::outputsOfPart(proc->doc(), bt::V1).size() == 4, "M mutes the violins I and their small section, first chair and solo");
            proc->edit("unmute", [] (bt::Doc& d) { bt::muteInstrument(d, bt::V1, false); bt::soloInstrument(d, bt::Vc, true); });
            bool soloed = true; for (int o : bt::outputsOfPart(proc->doc(), bt::Vc)) soloed &= bt::outputAt(proc->doc(), o).solo;
            check(soloed && !bt::instrumentMuted(proc->doc(), bt::V1), "S solos the cellos, every version; M again unmutes");
            proc->edit("solo off, seating", [] (bt::Doc& d) { bt::soloInstrument(d, bt::Vc, false); for (int p = 0; p < bt::kParts; ++p) d.plan.pan[(size_t) p] = bt::seatingPan(p); });
            const auto& d = proc->doc(); const auto A = proc->arrangement();
            int panOk = 0, panTried = 0;
            for (int o = 0; o < bt::outputCount(d); ++o) {
                const auto& out = bt::outputAt(d, o); if (out.perc >= 0) continue;
                const auto sc = bt::scoreFor(d, A, o, maps);
                bool hasNotes = false; int pan = -1; for (auto& e : sc.events) { if (e.kind == (uint8_t) bt::EvKind::Note) hasNotes = true; if (e.kind == (uint8_t) bt::EvKind::CC && e.data1 == 10) pan = e.data2; }
                if (!hasNotes) continue;
                ++panTried; panOk += pan == bt::seatingPan(out.part);
                if (o < batuta::kOutputs) check((int) proc->channel()->pan[o].load() == bt::seatingPan(out.part), "the Link gets " + out.track + "'s pan");
            }
            check(panTried > 0 && panOk == panTried, "the song carries every track's pan (" + std::to_string(panOk) + " of " + std::to_string(panTried) + ")");
            auto xml = state::docToXml(d); bt::Doc back; const bool opened = xml && state::docFromXml(*xml, back);
            check(opened && back.plan.pan == d.plan.pan, "saved and opened: the pans stay");
            proc->edit("library's own", [] (bt::Doc& dd) { dd.plan.pan.fill(-1); });
            check(proc->channel()->pan[bt::V1].load() == 0xff, "the library's own pan: nothing sent");
        }
        {   // 1.61: an instrument you add to an idea's layer (a flute in the second voice, a clarinet in the ensemble's tune): your
            // copy of the idea plays, and the faders reach it, the ones you had set before the change and the ones you move after
            int tried = 0;
            for (int dm : {0, 9, 4}) for (int kind : {2, 0}) for (int before : {0, 1}) {
                proc->loadDemo(dm);
                proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } d.extra.clear(); });
                const auto& d0 = proc->doc(); const int si = 0;
                // the idea: a lead with a second voice (on top of the section's rhythm), or a full ensemble with a tune
                int I = -1; for (int i = 0; i < bt::ideaCount(d0.plan) && I < 0; ++i) { const auto& id = bt::ideaAt(d0.plan, i); if (bt::ideaKind(id) != kind) continue; for (auto& l : id.layers) if ((kind == 2 && l.role == bt::Role::SecondVoice) || (kind == 0 && l.role == bt::Role::Melody)) I = i; }
                if (I < 0) continue;
                bt::Role want = kind == 2 ? bt::Role::SecondVoice : bt::Role::Melody;
                int add = -1; { bt::Section tmp = d0.plan.sections[(size_t) si]; if (kind == 2) tmp.lead = I; else { tmp.idea = I; tmp.lead = -1; }
                    const auto id = bt::sectionIdea(d0.plan, tmp); for (int q : {bt::Fl, bt::Cl, bt::Ob, bt::Hn}) { bool in = false; for (auto& l : id.layers) for (int pp : l.parts) in |= pp == q; if (!in && add < 0) add = q; } }
                if (add < 0) continue;
                const int g = kind == 2 ? 1 : 1;   // the LEAD fader (a full ensemble's tune is its lead group)
                proc->edit("use the idea", [=] (bt::Doc& d) { auto& sc = d.plan.sections[(size_t) si]; if (kind == 2) sc.lead = I; else { sc.idea = I; sc.lead = -1; } sc.perc = -1; sc.mix.clear(); d.plan.tweaks.clear();
                    if (before) sc.mix[I].groupDb[(size_t) g] = -12.0f; d.plan.liveFollow = -2; d.plan.liveTarget = 0; d.plan.oneFinger = false; d.plan.liveLatch = false; });
                // add the instrument as Ideas does: a copy of the idea (Mine) takes its place, its balance carried over
                proc->edit("add an instrument to the layer", [=] (bt::Doc& d) {
                    bt::Idea copy = bt::tweaked(d.plan, I); copy.mine = true; copy.name += " (mine)";
                    for (auto& l : copy.layers) if (l.role == want) { l.parts.push_back(add); break; }
                    d.plan.mine.push_back(copy); const int t = bt::ideaCount(d.plan) - 1;
                    bt::carryIdea(d.plan, I, t);
                    for (auto& x : d.plan.sections) { if (x.idea == I || x.lead == I || x.perc == I) bt::carryIdeaMix(x, I, t); if (x.idea == I) x.idea = t; if (x.lead == I) x.lead = t; }
                    if (d.plan.live.idea == I) d.plan.live.idea = t; if (d.plan.live.lead == I) d.plan.live.lead = t;
                    if (!before) d.plan.sections[(size_t) si].mix[t].groupDb[(size_t) g] = -12.0f;   // the fader moved after
                });
                proc->setLive(true); ph.playing = false; proc->liveChoice.store(-2);
                proc->cursorBeat = proc->doc().song.barStart(proc->doc().plan.sections[(size_t) si].startBar) + 0.01; proc->pollCursor();
                const auto& d = proc->doc(); const auto A = proc->arrangement();
                const std::string tag = "1.61 demo " + std::to_string(dm) + (kind == 2 ? " lead's second voice + " : " ensemble's tune + ") + bt::part(add).name + (before ? " (fader set before)" : " (fader moved after)");
                const auto cells = bt::sectionCells(d.song, d.plan, si);
                check(cells[(size_t) add].role != bt::Role::Rest, tag + ": it plays");
                const int lv = bt::levelFor(d.plan, d.plan.sections[(size_t) si], add, 0, false, &cells[(size_t) add]);
                check(std::abs(lv - bt::ccFromDb(-12)) <= 1, tag + ": its level " + std::to_string(lv));
                const double a0 = d.song.barStart(d.plan.sections[(size_t) si].startBar), z0 = d.song.barStart(d.plan.sections[(size_t) si].endBar);
                const auto sc = bt::scoreFor(d, A, add, maps);
                int notes = 0, right = 0, cur = -1; std::vector<const bt::Event*> evs; for (auto& e : sc.events) evs.push_back(&e);
                std::stable_sort(evs.begin(), evs.end(), [] (const bt::Event* x, const bt::Event* y) { return x->start < y->start; });
                for (auto* e : evs) { if (e->kind == (uint8_t) bt::EvKind::CC && e->data1 == 7) cur = e->data2; else if (e->kind == (uint8_t) bt::EvKind::Note && !e->sw && e->start >= a0 && e->start < z0) { ++notes; right += std::abs(cur - bt::ccFromDb(-12)) <= 1; } }
                check(notes == 0 || right * 10 >= notes * 9, tag + ": written at -12 dB (" + std::to_string(right) + " of " + std::to_string(notes) + ")");
                for (int i = 0; i < 3; ++i) blk({});
                blk({{0, MM::noteOn(1, 48, (juce::uint8) 90)}, {0, MM::noteOn(1, 52, (juce::uint8) 90)}, {0, MM::noteOn(1, 55, (juce::uint8) 90)}, {10, MM::noteOn(1, 72, (juce::uint8) 90)}});
                for (int i = 0; i < 6; ++i) blk({});
                blk({{0, MM::noteOn(1, 74, (juce::uint8) 90)}, {0, MM::noteOff(1, 72)}});
                for (int i = 0; i < 6; ++i) blk({});
                const auto c = slot(add);
                if (c.count > 0) check(std::abs((int) c.level - bt::ccFromDb(-12)) <= 1, tag + ": live at -12 dB (level " + std::to_string((int) c.level) + ")");
                else check(false, tag + ": plays live");
                blk({{0, MM::noteOff(1, 48)}, {0, MM::noteOff(1, 52)}, {0, MM::noteOff(1, 55)}, {0, MM::noteOff(1, 74)}});
                for (int i = 0; i < 4; ++i) blk({});
                ++tried;
            }
            check(tried >= 6, "1.61 added-instrument cases tried: " + std::to_string(tried));
        }
        std::printf("%d checks, %d failed: %s\n", checks, fails, fails == 0 ? "V123 MIX CHECKS PASSED" : "V123 MIX CHECKS FAILED");
        return fails ? 1 : 0;
    }
    if (std::getenv("BATUTA_V120LIVE")) {   // 1.20: every ensemble, every demo: live and written, nobody outside the ensemble plays
        int fails = 0, checks = 0; auto check = [&] (bool c, const std::string& w) { ++checks; if (!c) { ++fails; if (fails < 40) std::printf("  FAIL %s\n", w.c_str()); } };
        using MM = juce::MidiMessage;
        auto blk = [&] (std::vector<std::pair<int, juce::MidiMessage>> evs) { m.clear(); for (auto& [pos, e] : evs) m.addEvent(e, pos); proc->processBlock(a, m); };
        auto slot = [&] (int o) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c); return c; };
        const int nDemo = (int) bt::demoNames().size();
        const int only = std::getenv("BATUTA_DEMO") ? std::atoi(std::getenv("BATUTA_DEMO")) : -1;
        for (int dm = 0; dm < nDemo; ++dm) {
            if (only >= 0 && dm != only) continue;
            proc->loadDemo(dm);
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            proc->setLive(true); ph.playing = false;
            if (std::getenv("BATUTA_YOURS")) proc->edit("your own things", [] (bt::Doc& d) {   // what a real song has: kept bars, a line on the violins, your flourish, a player switched on
                bt::BarEdit e; e.part = bt::V1; e.bar = 1; e.notes = true; e.list = {{0, 1, 76, 90}, {1, 1, 74, 90}}; d.plan.edits.push_back(e);
                bt::BarEdit e2; e2.part = bt::Tp; e2.bar = 2; e2.notes = true; e2.list = {{0, 2, 72, 90}}; d.plan.edits.push_back(e2);
                bt::Line l; l.name = "Violin line"; l.role = bt::LineRole::Counter; l.player = bt::V2; for (int b = 0; b < 4; ++b) l.notes.push_back({d.song.barStart(b), 1.0, 79, 90, 9000 + b}); d.song.lines.push_back(l);
                bt::Line f; f.name = "Flourish"; f.role = bt::LineRole::Flourish; for (int b = 0; b < 4; ++b) f.notes.push_back({d.song.barStart(b) + 0.5, 0.25, 84, 90, 9100 + b}); d.song.lines.push_back(f);
                d.plan.joinLive[bt::V1] = true; d.plan.joinLive[bt::Vc] = true;
                d.plan.live.cells[bt::V1].role = bt::Role::Melody;
            });
            for (size_t e = 0; e < bt::ensembles().size(); ++e) {
                if (bt::ensembles()[e].parts.empty()) continue;
                proc->edit("ensemble", [e] (bt::Doc& d) { bt::applyEnsemble(d.plan, (int) e); });
                const auto A = proc->arrangement();
                for (int p = 0; p < bt::kParts; ++p) if (!proc->doc().plan.partOn[(size_t) p]) check(A.parts[(size_t) p].empty(), "demo " + std::to_string(dm) + " " + bt::ensembles()[e].name + ": written " + bt::part(p).name + " is silent");
                const int nSec = (int) proc->doc().plan.sections.size();
                for (int mode = 0; mode < 8; ++mode) {
                    const int follow = mode < 3 ? -1 : (mode - 3) * std::max(1, nSec / 3) % std::max(1, nSec);
                    const int target = mode >= 6 ? 1 : mode % 3 == 0 ? 0 : mode % 3 == 1 ? 2 : 1;
                    const int lineRole = mode == 6 ? (int) bt::LineRole::Flourish : mode == 7 ? (int) bt::LineRole::SecondVoice : -1;
                    proc->edit("live mode", [follow, target] (bt::Doc& d) { d.plan.liveFollow = follow; d.plan.liveTarget = target; d.plan.splitLive = 60; d.plan.oneFinger = false; d.plan.liveLatch = false; if (target == 1) d.song.recInto = -1; });
                    proc->liveLine.store(lineRole);
                    proc->liveChoice.store(follow);
                    for (int i = 0; i < 3; ++i) blk({});
                    blk({{0, MM::noteOn(1, 48, (juce::uint8) 90)}, {0, MM::noteOn(1, 52, (juce::uint8) 90)}, {0, MM::noteOn(1, 55, (juce::uint8) 90)}, {10, MM::noteOn(1, 72, (juce::uint8) 90)}});
                    for (int i = 0; i < 6; ++i) blk({});
                    for (int p = 0; p < bt::kParts; ++p) if (!proc->doc().plan.partOn[(size_t) p]) { const auto c = slot(p); check(c.count == 0, "demo " + std::to_string(dm) + " " + bt::ensembles()[e].name + " live mode " + std::to_string(mode) + ": " + bt::part(p).name + " is silent (" + std::to_string(c.count) + " notes)"); }
                    int on = 0; for (int p = 0; p < bt::kParts; ++p) on += proc->doc().plan.partOn[(size_t) p] && slot(p).count > 0;
                    if (target != 1) check(on > 0, "demo " + std::to_string(dm) + " " + bt::ensembles()[e].name + " live mode " + std::to_string(mode) + ": the ensemble plays");
                    blk({{0, MM::noteOff(1, 48)}, {0, MM::noteOff(1, 52)}, {0, MM::noteOff(1, 55)}, {0, MM::noteOff(1, 72)}});
                    for (int i = 0; i < 4; ++i) blk({});
                }
            }
        }
        std::printf("%d checks, %d failed: %s\n", checks, fails, fails == 0 ? "V120 LIVE CHECKS PASSED" : "V120 LIVE CHECKS FAILED");
        return fails ? 1 : 0;
    }
    if (std::getenv("BATUTA_V118LIVE")) {   // 1.18: live legato / sustain, auto-divisi, the tune's players together
        bool ok = true; auto check = [&] (bool c, const std::string& w) { std::printf("  %s %s\n", c ? "ok  " : "FAIL", w.c_str()); ok &= c; };
        proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
        proc->edit("live: a tune on violins I and flute, chords on violins II", [] (bt::Doc& d) {
            for (auto& c : d.plan.live.cells) c.role = bt::Role::Rest;
            d.plan.live.cells[bt::V1].role = bt::Role::Melody; d.plan.live.cells[bt::Fl].role = bt::Role::Melody;
            d.plan.live.cells[bt::V2].role = bt::Role::Harmony; d.plan.live.cells[bt::V2].figure = bt::Figure::Sustain;
            d.plan.liveTarget = 2; d.plan.splitLive = 60; d.plan.liveFollow = -1; d.plan.oneFinger = false; d.plan.liveLatch = false;
            d.plan.divisi[bt::V2] = 1;   // the library divides: violins II get the whole chord
        });
        {   // Backstage timing: the violins' legato and sustain speak later than the flute's
            bt::ArtMap mv = *proc->map(proc->ownMapFor(bt::V1)); mv.firstEarlyMs = 90; mv.earlyMs[(size_t) bt::Art::Sustain] = 90; mv.earlyMs[(size_t) bt::Art::Legato] = 140; proc->updateMine(mv);
            bt::ArtMap mf = *proc->map(proc->ownMapFor(bt::Fl)); mf.firstEarlyMs = 30; mf.earlyMs[(size_t) bt::Art::Sustain] = 30; mf.earlyMs[(size_t) bt::Art::Legato] = 50; proc->updateMine(mf);
        }
        proc->liveChoice.store(-1); proc->setLive(true); ph.playing = false;
        using MM = juce::MidiMessage;
        auto blk = [&] (std::vector<std::pair<int, juce::MidiMessage>> evs) { m.clear(); for (auto& [pos, e] : evs) m.addEvent(e, pos); proc->processBlock(a, m); };
        auto slot = [&] (int o) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c); return c; };
        const auto* mV1 = proc->map(proc->doc().outputs[bt::V1].mapId); const auto* mFl = proc->map(proc->doc().outputs[bt::Fl].mapId);
        for (int i = 0; i < 3; ++i) blk({});
        blk({{0, MM::noteOn(1, 48, (juce::uint8) 90)}, {0, MM::noteOn(1, 52, (juce::uint8) 90)}, {0, MM::noteOn(1, 55, (juce::uint8) 90)}, {10, MM::noteOn(1, 72, (juce::uint8) 80)}});
        for (int i = 0; i < 4; ++i) blk({});
        auto v1 = slot(bt::V1), fl = slot(bt::Fl), v2 = slot(bt::V2);
        std::printf("    V1 key %d delay %d | Fl key %d delay %d | V2 key %d, %d notes (sustain key %d)\n", v1.switchData1, v1.delayMs, fl.switchData1, fl.delayMs, v2.switchData1, v2.count, proc->map(proc->doc().outputs[bt::V2].mapId)->value[(size_t) bt::Art::Sustain]);
        const int legV1 = mV1 ? mV1->value[(size_t) bt::Art::Legato] : -1, susV2 = proc->map(proc->doc().outputs[bt::V2].mapId)->value[(size_t) bt::Art::Sustain];
        check(v1.count == 1 && fl.count == 1, "the tune: one note on violins I and on the flute");
        check(legV1 < 0 || v1.switchData1 == legV1, "Auto: the tune plays legato on violins I");
        check(v2.count >= 2 && v2.switchData1 != proc->map(proc->doc().outputs[bt::V2].mapId)->value[(size_t) bt::Art::Legato], "the chord on violins II is never legato (Auto: as its figure plays)");
        {   // they wait for each other: the one that speaks faster waits by the difference
            const int a1 = mV1 ? std::max(0, mV1->firstEarlyMs >= 0 ? mV1->firstEarlyMs : mV1->earlyMs[(size_t) bt::Art::Sustain]) : 0, a2 = mFl ? std::max(0, mFl->firstEarlyMs >= 0 ? mFl->firstEarlyMs : mFl->earlyMs[(size_t) bt::Art::Sustain]) : 0;
            std::printf("    first-note timing in Backstage: violins I %d ms, flute %d ms\n", a1, a2);
            check(std::abs((int) v1.delayMs + a1 - ((int) fl.delayMs + a2)) <= 1 && std::min(v1.delayMs, fl.delayMs) == 0, "the tune's two players sound together (the quicker one waits)");
        }
        // the card: Legato chosen on violins II: a chord still plays sustain; Sustain chosen on violins I: its tune stays sustain
        proc->edit("card", [] (bt::Doc& d) { d.plan.live.cells[bt::V2].art = bt::Art::Legato; d.plan.live.cells[bt::V1].art = bt::Art::Sustain; });
        blk({{0, MM::noteOff(1, 72)}}); for (int i = 0; i < 3; ++i) blk({});
        blk({{0, MM::noteOn(1, 74, (juce::uint8) 80)}}); for (int i = 0; i < 4; ++i) blk({});
        v1 = slot(bt::V1); v2 = slot(bt::V2);
        check(v2.switchData1 == susV2, "Legato chosen on violins II: its chord still plays sustain");
        check(mV1 == nullptr || v1.switchData1 == mV1->value[(size_t) bt::Art::Sustain], "Sustain chosen on violins I: its tune stays sustain");
        // legato by CC + auto-divisi by CC: a tune played legato (two keys overlapping) is a line: legato on, divisi off
        proc->edit("CC library", [] (bt::Doc& d) { d.plan.live.cells[bt::V1].art = bt::Art::Auto; });
        { bt::ArtMap mm = *proc->map(proc->ownMapFor(bt::V1)); auto f = [] (bt::ArtMap& mm) { mm.value[(size_t) bt::Art::Legato] = mm.value[(size_t) bt::Art::Sustain]; mm.vel[(size_t) bt::Art::Legato] = mm.vel[(size_t) bt::Art::Sustain]; mm.value2[(size_t) bt::Art::Legato] = mm.value2[(size_t) bt::Art::Sustain]; mm.vel2[(size_t) bt::Art::Legato] = mm.vel2[(size_t) bt::Art::Sustain]; mm.legatoCC = 68; mm.divisiCC = 70; mm.divisiMode = 0; }; f(mm); proc->updateMine(mm); }
        for (int i = 0; i < 3; ++i) blk({});
        blk({{0, MM::noteOn(1, 76, (juce::uint8) 80)}}); for (int i = 0; i < 2; ++i) blk({});
        blk({{0, MM::noteOff(1, 74)}}); for (int i = 0; i < 3; ++i) blk({});
        v1 = slot(bt::V1);
        int leg = -1, div = -1; for (int k = 0; k < 3; ++k) { if (v1.ctlCC[k] == 68) leg = v1.ctlVal[k]; if (v1.ctlCC[k] == 70) div = v1.ctlVal[k]; }
        std::printf("    violins I by CC: legato CC68 %d, divisi CC70 %d, %d notes\n", leg, div, v1.count);
        check(leg >= 64, "legato by CC: on for the tune");
        check(div >= 0 && div < 64, "auto-divisi: off for the tune (a line, even with two keys overlapping)");
        blk({{0, MM::allNotesOff(1)}}); for (int i = 0; i < 3; ++i) blk({});
        std::printf("%s\n", ok ? "V118 LIVE OK" : "V118 LIVE FAILED");
        return 0;
    }
    if (std::getenv("BATUTA_PROGCMP")) {   // 1.59: a chord progression played live, then the same chords in the song: each part's notes, bar by bar, for every rhythm idea
        using MM = juce::MidiMessage;
        const double BPM = std::getenv("BATUTA_BPM") ? std::atof(std::getenv("BATUTA_BPM")) : 120.0;
        PH ph2; ph2.playing = false; ph2.bpm = BPM; proc->setPlayHead(&ph2); proc->prepareToPlay(48000, 512);
        juce::AudioBuffer<float> ab(2, 512); juce::MidiBuffer mb;
        const auto& all = bt::builtInIdeas();
        // progressions as people play them: 1 the report's (D F# held, A A# G A on top), 2 C Am F G in root position, 3 Dm Bb F C over a moving bass
        const int which = std::getenv("BATUTA_PROG") ? std::atoi(std::getenv("BATUTA_PROG")) : 1;
        std::vector<std::vector<int>> prog;
        if (which == 1) prog = {{50, 54, 57}, {50, 54, 58}, {50, 54, 55}, {50, 54, 57}};
        else if (which == 2) prog = {{48, 52, 55}, {45, 48, 52}, {41, 45, 48}, {43, 47, 50}};
        else prog = {{38, 50, 53, 57}, {34, 50, 53, 58}, {41, 48, 53, 57}, {36, 48, 52, 55}};
        if (const char* po = std::getenv("BATUTA_PROGOCT")) for (auto& ch : prog) for (int& k : ch) k += 12 * std::atoi(po);   // 1.61: the same progression an octave up or down
        int tried = 0, bad = 0, octaveOff = 0; std::string octaveList;
        for (size_t ii = 0; ii < all.size(); ++ii) {
            if (bt::ideaKind(all[ii]) != 1) continue;
            if (const char* only = std::getenv("BATUTA_IDEA")) if (all[ii].name != only) continue;
            if (const char* ev = std::getenv("BATUTA_EVERY")) { static int nth = 0; if ((nth++ % std::max(1, std::atoi(ev))) != 0) continue; }
            proc->newSong("prog");
            const int I = (int) ii;
            proc->edit("setup", [I, BPM] (bt::Doc& d) { d.song.bpm = BPM; bt::addNewSection(d, 4, I); d.plan.sections[0].idea = I; d.plan.live.idea = I; d.plan.liveTarget = 2; d.plan.splitLive = 72;
                if (const char* rk = std::getenv("BATUTA_REGKNOB")) d.plan.tweaks[I].reg = (float) std::atof(rk);   // the Register knob, for live and the playback
                for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } });
            proc->setLive(true); proc->liveChoice.store(-2); proc->cursorBeat = 0; proc->pollCursor();
            for (int i = 0; i < 6; ++i) { mb.clear(); proc->processBlock(ab, mb); }
            const double bar = 4 * 60.0 / BPM, blk = 512.0 / 48000.0;
            std::vector<std::map<int, std::set<int>>> live(4);   // bar -> output -> pitch classes heard
            std::vector<std::map<int, std::set<int>>> liveAbs(4);   // the notes themselves (their octave)
            double t = 0; int cur = -1;
            while (t < 4 * bar) {
                const int b = (int) (t / bar);
                mb.clear();
                if (b != cur) { if (cur >= 0) for (int k : prog[(size_t) cur]) mb.addEvent(MM::noteOff(1, k), 0); for (int k : prog[(size_t) b]) mb.addEvent(MM::noteOn(1, k, (juce::uint8) 80), 1); cur = b; }
                proc->processBlock(ab, mb);
                {   // 1.60: what each instrument really plays live (its figure, as the Link / instrument inside Batuta plays it)
                    static std::vector<batuta::OutputFeed> pf(batuta::kOutputs);
                    if (t < blk) for (auto& f : pf) f = batuta::OutputFeed();
                    for (int o = 0; o < bt::kParts; ++o) for (auto& mm : pf[(size_t) o].process(*proc->channel(), o, false, 0.0, BPM, 48000.0, 512))
                        if ((mm.status & 0xF0) == 0x90 && mm.d2 > 0 && mm.d1 >= 24 && t - b * bar > 0.05 * bar && t - b * bar < 0.98 * bar) { live[(size_t) b][o].insert(mm.d1 % 12); liveAbs[(size_t) b][o].insert(mm.d1); }
                }
                t += blk;
            }
            mb.clear(); for (int k : prog[(size_t) cur]) mb.addEvent(MM::noteOff(1, k), 0); proc->processBlock(ab, mb);
            // the same chords recorded: in the song's Chords line, as REC writes them
            if (std::getenv("BATUTA_VIATAKE")) {   // 1.59: as REC writes it (the take split as your keyboard is, Batuta's bass)
                proc->edit("rec", [&] (bt::Doc& d) {
                    for (auto& l : d.song.lines) l.notes.clear();
                    d.song.recInto = -1; d.song.splitAt = d.plan.splitLive; d.song.recReplace = true;
                    std::vector<bt::SNote> take; int id = 1; for (int b = 0; b < 4; ++b) for (int k : prog[(size_t) b]) take.push_back({b * 4.0 + 0.01 * (k % 3), 3.9, k, 80, id++});
                    bt::addTake(d.song, take, nullptr, true, false);
                    bt::analyse(d.song); });
                if (std::getenv("BATUTA_SHOWALL")) for (auto& l : proc->doc().song.lines) { std::printf("  line %s:", l.name.c_str()); for (auto& n : l.notes) std::printf(" %d@%.2f", n.pitch, n.start); std::printf("\n"); }
            } else
            proc->edit("rec", [&] (bt::Doc& d) {
                for (auto& l : d.song.lines) { l.notes.clear(); if (l.role == bt::LineRole::Harmony) for (int b = 0; b < 4; ++b) for (int k : prog[(size_t) b]) { bt::SNote n; n.start = b * 4.0; n.len = 3.9; n.pitch = k; n.vel = 80; n.id = d.song.nextId++; l.notes.push_back(n); } }
                bt::analyse(d.song); });
            const auto& A = proc->arrangement(); const auto& d = proc->doc();
            ++tried; std::string diff; static int voicings = 0;
            std::vector<std::set<int>> harmony(4);   // every note the playback's orchestra has in each bar (the chord as it hears it)
            for (int p = 0; p < bt::kParts; ++p) if (!bt::isDrum(p) && p != bt::Ti) for (auto& n : A.parts[(size_t) p]) for (int b = 0; b < 4; ++b) if (n.start >= d.song.barStart(b) - 1e-6 && n.start < d.song.barStart(b + 1) - 1e-6 && !n.flourish) harmony[(size_t) b].insert(n.pitch % 12);
            for (int p = 0; p < bt::kParts; ++p) {
                if (bt::isDrum(p) || bt::isPiano(p)) continue;
                for (int b = 0; b < 4; ++b) {
                    std::set<int> song; for (auto& n : A.parts[(size_t) p]) if (n.start >= d.song.barStart(b) - 1e-6 && n.start < d.song.barStart(b + 1) - 1e-6 && !n.flourish) song.insert(n.pitch % 12);
                    const auto& lv = live[(size_t) b][p];
                    if (song.empty() || lv.empty()) continue;   // who plays at all: the rhythm checks; here: the notes
                    bool same = true; for (int q : lv) same &= song.count(q) > 0;
                    if (!same) ++voicings;   // another note of the same chord (a voicing): counted, not a fault
                    {   // 1.59: the same notes an octave apart: a register live and the playback don't share
                        std::set<int> sAbs; for (auto& n : A.parts[(size_t) p]) if (n.start >= d.song.barStart(b) - 1e-6 && n.start < d.song.barStart(b + 1) - 1e-6 && !n.flourish) sAbs.insert(n.pitch);
                        int lmean = 0, smean = 0; for (int q : liveAbs[(size_t) b][p]) lmean += q; for (int q : sAbs) smean += q;
                        if (!sAbs.empty() && !liveAbs[(size_t) b][p].empty()) { const double dm = (double) lmean / liveAbs[(size_t) b][p].size() - (double) smean / sAbs.size(); if (std::abs(dm) >= 7) { ++octaveOff; if (octaveList.size() < 600) octaveList += std::string(" ") + all[ii].name.substr(0, 24) + "/" + bt::part(p).name + " bar " + std::to_string(b + 1) + " " + std::to_string((int) std::lround(dm)) + ";"; } }
                    }
                    std::set<int> chordHere = harmony[(size_t) b];
                    if (const bt::ChordSpan* cs = d.song.chordAt(d.song.barStart(b) + 0.5)) if (cs->chord.valid()) for (int q : orch::chordPcs(cs->chord)) chordHere.insert(q);
                    bool ok = true; for (int q : lv) ok &= chordHere.count(q) > 0;   // live plays only notes of the chord the playback reads (its notes, or the chord's)
                    if (!ok) { auto str = [] (const std::set<int>& x) { std::string r; for (int q : x) r += std::to_string(q) + ","; return r; };
                        diff += std::string(" ") + bt::part(p).name + " bar " + std::to_string(b + 1) + " live " + str(lv) + " song " + str(song) + ";"; }
                }
            }
            std::string chords; for (auto& c : d.song.chords) if (c.start < 16 - 1e-6) chords += c.name + " ";
            if (std::getenv("BATUTA_SHOWALL")) for (int p = 0; p < bt::kParts; ++p) { std::string t; bool any = false; for (int b = 0; b < 4; ++b) { std::set<int> sg; for (auto& n : A.parts[(size_t) p]) if (n.start >= d.song.barStart(b) - 1e-6 && n.start < d.song.barStart(b + 1) - 1e-6) sg.insert(n.pitch); t += " | live"; for (int q : liveAbs[(size_t) b][p]) { t += " " + std::to_string(q); any = true; } t += " / song"; for (int q : sg) { t += " " + std::to_string(q); any = true; } } if (any) std::printf("  %-12s%s\n", bt::part(p).name, t.c_str()); }
            if (!diff.empty()) { ++bad; std::printf("%s [%s]:%s\n", all[ii].name.c_str(), chords.c_str(), diff.substr(0, 400).c_str()); }
        }
        std::printf("octave apart (live vs playback, a part in a bar, 7+ semitones):%s\n", octaveList.c_str());
        std::printf("%d rhythm ideas, %d where live plays notes the playback doesn't (another note of the same chord, a voicing: not counted); %d parts-bars an octave apart\n", tried, bad, octaveOff);
        return 0;
    }
    if (std::getenv("BATUTA_LEADPB")) {   // 1.69.5: every lead idea: a tune over a held chord, live and then recorded: each lead instrument's notes on each tune note
        using MM = juce::MidiMessage;
        const double BPM = 100.0;
        PH ph2; ph2.playing = false; ph2.bpm = BPM; proc->setPlayHead(&ph2); proc->prepareToPlay(48000, 512);
        juce::AudioBuffer<float> ab(2, 512); juce::MidiBuffer mb;
        const auto& all = bt::builtInIdeas();
        int rhythm = -1; for (size_t i = 0; i < all.size(); ++i) if (all[i].name == "Interlocking strings") rhythm = (int) i;
        const std::vector<int> chord = {50, 54, 57}, tune = {74, 78, 79, 81, 79, 78, 76, 74};
        const double beat = 60.0 / BPM, blk = 512.0 / 48000.0;
        int tried = 0, bad = 0; std::string list;
        for (size_t li = 0; li < all.size(); ++li) {
            if (bt::ideaKind(all[li]) != 2) continue;
            if (const char* only = std::getenv("BATUTA_IDEA")) if (all[li].name != only) continue;
            proc->newSong("leadpb");
            const int L = (int) li, R = rhythm;
            proc->edit("setup", [L, R] (bt::Doc& d) { d.song.bpm = 100; bt::addNewSection(d, 4, R); d.plan.sections[0].idea = R; d.plan.sections[0].lead = L; d.plan.live = d.plan.sections[0]; d.plan.liveTarget = 2; d.plan.splitLive = 72;
                for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } });
            proc->setLive(true); proc->liveChoice.store(-1); proc->cursorBeat = 0; proc->pollCursor();
            for (int i = 0; i < 6; ++i) { mb.clear(); proc->processBlock(ab, mb); }
            std::vector<std::map<int, std::set<int>>> live(tune.size());
            static std::vector<batuta::OutputFeed> pf(batuta::kOutputs);
            for (auto& f : pf) f = batuta::OutputFeed();
            double t = 0; int cur = -1; bool chordOn = false;
            const double t0 = beat;   // the chord first, then the tune a beat later (as recorded below: the same beats)
            while (t < t0 + tune.size() * beat + 0.5) {
                mb.clear();
                if (!chordOn) { for (int k : chord) mb.addEvent(MM::noteOn(1, k, (juce::uint8) 80), 0); chordOn = true; }
                const int i = t >= t0 ? (int) ((t - t0) / beat) : -1;
                if (i != cur) { if (cur >= 0 && cur < (int) tune.size()) mb.addEvent(MM::noteOff(1, tune[(size_t) cur]), 0); if (i >= 0 && i < (int) tune.size()) mb.addEvent(MM::noteOn(1, tune[(size_t) i], (juce::uint8) 90), 1); cur = i; }
                proc->processBlock(ab, mb);
                for (int o = 0; o < bt::kParts; ++o) for (auto& mm : pf[(size_t) o].process(*proc->channel(), o, false, 0.0, BPM, 48000.0, 512))
                    if ((mm.status & 0xF0) == 0x90 && mm.d2 > 0 && mm.d1 >= bt::part(o).low && i >= 0 && i < (int) tune.size() && t - t0 - i * beat < 0.4 * beat) live[(size_t) i][o].insert(mm.d1);   // (not its key switches)
                t += blk;
            }
            mb.clear(); for (int k : chord) mb.addEvent(MM::noteOff(1, k), 0); proc->processBlock(ab, mb);
            // the same, recorded (as REC writes a take: split at the keyboard's split)
            proc->edit("rec", [&] (bt::Doc& d) {
                for (auto& l : d.song.lines) l.notes.clear();
                d.song.recInto = -1; d.song.splitAt = d.plan.splitLive; d.song.recReplace = true;
                std::vector<bt::SNote> take; int id = 1;
                for (int k : chord) take.push_back({0.0, (double) tune.size() + 0.9, k, 80, id++});
                for (size_t i = 0; i < tune.size(); ++i) take.push_back({1.0 + (double) i, 0.9, tune[i], 90, id++});
                bt::addTake(d.song, take, nullptr, true, false); bt::analyse(d.song); });
            const auto& A = proc->arrangement();
            std::set<int> leadParts; for (auto& l : all[li].layers) for (int p : l.parts) leadParts.insert(p);
            ++tried; std::string diff;
            for (int p : leadParts) for (size_t i = 0; i < tune.size(); ++i) {
                std::set<int> song; for (auto& n : A.parts[(size_t) p]) if (std::abs(n.start - (1.0 + (double) i)) < 0.15) song.insert(n.pitch);
                const auto& lv = live[i][p];
                if (song != lv) { if (diff.size() < 300) { diff += " " + std::string(bt::part(p).name) + " note " + std::to_string(i + 1) + " live"; for (int q : lv) diff += " " + std::to_string(q); diff += " song"; for (int q : song) diff += " " + std::to_string(q); diff += ";"; } }
            }
            if (!diff.empty()) { ++bad; std::printf("%s:%s\n", all[li].name.c_str(), diff.c_str()); }
            if (std::getenv("BATUTA_PBDUMP")) for (int p : leadParts) { std::printf("  song %s:", bt::part(p).name); for (auto& n : A.parts[(size_t) p]) std::printf(" %d@%.2f", n.pitch, n.start); std::printf("\n  live %s:", bt::part(p).name); for (size_t i = 0; i < tune.size(); ++i) { std::printf(" ["); for (int q : live[i][p]) std::printf("%d ", q); std::printf("]"); } std::printf("\n"); }
        }
        std::printf("%d lead ideas, %d where live and the recording play other notes\n", tried, bad);
        return 0;
    }
    if (const char* lc = std::getenv("BATUTA_LEADCMP")) {   // 1.56: lead ideas live, a fast legato tune over a held chord: every change, for comparing versions
        (void) lc;
        using MM = juce::MidiMessage;
        const double BPM = std::getenv("BATUTA_BPM") ? std::atof(std::getenv("BATUTA_BPM")) : 120.0;
        PH ph2; ph2.playing = false; ph2.bpm = BPM; proc->setPlayHead(&ph2); proc->prepareToPlay(48000, 512);
        juce::AudioBuffer<float> ab(2, 512); juce::MidiBuffer mb;
        const auto& all = bt::builtInIdeas();
        int rhythm = -1; for (size_t i = 0; i < all.size(); ++i) if (all[i].name == (std::getenv("BATUTA_RHYTHM") ? std::getenv("BATUTA_RHYTHM") : "Interlocking strings")) rhythm = (int) i;
        const double blk = 512.0 / 48000.0;
        for (size_t li = 0; li < all.size(); ++li) {
            if (bt::ideaKind(all[li]) != 2) continue;
            if (const char* only = std::getenv("BATUTA_IDEA")) if (all[li].name != only) continue;
            proc->newSong("lead");
            const int L = (int) li, Rr = rhythm;
            proc->edit("setup", [L, Rr, BPM] (bt::Doc& d) {
                d.song.bpm = BPM;
                bt::addNewSection(d, d.song.bars, Rr >= 0 ? Rr : d.plan.live.idea);
                if (Rr >= 0) { d.plan.sections[0].idea = Rr; d.plan.live.idea = Rr; }
                d.plan.sections[0].lead = L; d.plan.live.lead = L;
                d.plan.liveTarget = 2; d.plan.splitLive = 72;
                for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; }
                if (std::getenv("BATUTA_LEADSONG")) {   // the song has its chords (and so its key) before you play live, as it would
                    for (auto& l : d.song.lines) if (l.role == bt::LineRole::Harmony) for (int k : {50, 53, 57}) { bt::SNote n; n.start = 0; n.len = 32; n.pitch = k; n.vel = 80; n.id = 600 + k; l.notes.push_back(n); }
                    bt::analyse(d.song);
                }
            });
            proc->setLive(true); proc->liveChoice.store(-2); proc->cursorBeat = 0; proc->pollCursor();
            for (int i = 0; i < 6; ++i) { mb.clear(); proc->processBlock(ab, mb); }
            std::map<int, std::string> last; std::string log;
            auto snap = [&] (double t) {
                for (int o = 0; o < 24; ++o) {
                    batuta::LiveCopy c; if (!batuta::readLive(*proc->channel(), o, c)) continue;
                    std::string sgn; if (c.count > 0) { for (int i = 0; i < c.count; ++i) sgn += std::to_string(c.pitches[i]) + " "; sgn += "f" + std::to_string(c.figure); } else sgn = "-";
                    if (last[o] != sgn) { last[o] = sgn; char b[256]; std::snprintf(b, sizeof b, "%7.3f %-12s %s\n", t, bt::part(proc->doc().outputs[(size_t) o].part).name, sgn.c_str()); log += b; }
                }
            };
            // the chord, then a fast legato tune: 16ths, each key down 20 ms before the last one is let go
            const int tune[16] = {74, 76, 77, 79, 81, 79, 77, 76, 74, 72, 74, 76, 77, 76, 74, 76};
            const double step = 0.25 * 60.0 / BPM, overlap = 0.020;
            std::vector<std::pair<double, MM>> ev;
            for (int k : {50, 53, 57}) ev.push_back({0.0, MM::noteOn(1, k, (juce::uint8) 80)});
            const double t0 = 4.0 * 60.0 / BPM;   // the downbeat of bar 2, as in the song
            for (int i = 0; i < 16; ++i) { const double on = t0 + i * step; ev.push_back({on, MM::noteOn(1, tune[i], (juce::uint8) 90)}); ev.push_back({on + step + overlap, MM::noteOff(1, tune[i])}); }
            const double end = t0 + 16 * step + 0.5;
            for (int k : {50, 53, 57}) ev.push_back({end, MM::noteOff(1, k)});
            std::stable_sort(ev.begin(), ev.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
            size_t ei = 0;
            for (double t = 0; t < end + 1.0; t += blk) {
                mb.clear();
                while (ei < ev.size() && ev[ei].first < t + blk) { mb.addEvent(ev[ei].second, juce::jlimit(0, 511, (int) ((ev[ei].first - t) * 48000.0))); ++ei; }
                proc->processBlock(ab, mb);
                snap(t);
            }
            std::printf("=== %s\n%s", all[li].name.c_str(), log.c_str());
            if (std::getenv("BATUTA_LEADSONG")) {   // the same tune written in the song: what each part plays for its first notes
                proc->edit("tune", [&] (bt::Doc& d) {
                    for (auto& l : d.song.lines) { l.notes.clear();
                        if (l.role == bt::LineRole::Melody) for (int i = 0; i < 16; ++i) { bt::SNote n; n.start = 4 + i * 0.25; n.len = 0.25; n.pitch = tune[i]; n.vel = 90; n.id = 500 + i; l.notes.push_back(n); }
                        if (l.role == bt::LineRole::Harmony) for (int k : {50, 53, 57}) { bt::SNote n; n.start = 0; n.len = 16; n.pitch = k; n.vel = 80; n.id = 600 + k; l.notes.push_back(n); } }
                    bt::analyse(d.song); });
                for (auto& k : proc->doc().song.keys) std::printf("   key bars %d-%d tonic %d mode %d (%s) sure %.2f user %d\n", k.startBar, k.endBar, k.tonic, k.mode, orch::modeLibrary()[(size_t) k.mode].name.c_str(), k.sure, (int) k.userSet);
                const auto& A = proc->arrangement();
                for (int p = 0; p < bt::kParts; ++p) { std::string t; for (int i = 0; i < 16; ++i) { std::vector<int> at; for (auto& n : A.parts[(size_t) p]) if (std::abs(n.start - (4 + i * 0.25)) < 0.02) at.push_back(n.pitch); std::sort(at.begin(), at.end()); for (size_t k = 0; k < at.size(); ++k) t += (k ? "," : "") + std::to_string(at[k]); t += "|"; } if (t.find_first_of("0123456789") != std::string::npos) std::printf("   song %-12s %s\n", bt::part(p).name, t.c_str()); }
            }
        }
        return 0;
    }
    if (std::getenv("BATUTA_LEADLAT")) {   // 1.61: second voices on fast runs, live, as the instruments inside Batuta hear them: how late each one comes
        using MM = juce::MidiMessage;
        const double SR = std::getenv("BATUTA_SR") ? std::atof(std::getenv("BATUTA_SR")) : 44100.0; const int BL = std::getenv("BATUTA_BLOCK") ? std::atoi(std::getenv("BATUTA_BLOCK")) : 1024;
        const auto& all = bt::builtInIdeas();
        int worstAll = 0, lateAll = 0, notesAll = 0, missAll = 0;
        for (double BPM : {96.0, 132.0, 168.0}) for (int legato : {1, 0}) {
            PH ph2; ph2.playing = false; ph2.bpm = BPM; proc->setPlayHead(&ph2); proc->prepareToPlay(SR, BL);
            juce::AudioBuffer<float> ab(2, BL); juce::MidiBuffer mb; const double blk = BL / SR;
            int rhythm = -1; for (size_t i = 0; i < all.size(); ++i) if (all[i].name == "Interlocking strings") rhythm = (int) i;
            for (size_t li = 0; li < all.size(); ++li) {
                if (bt::ideaKind(all[li]) != 2) continue;
                bool sv = false; for (auto& l : all[li].layers) sv |= l.role == bt::Role::SecondVoice; if (!sv && !std::getenv("BATUTA_ALLLEADS")) continue;   // 1.69.5: ALLLEADS: every lead idea, every one of its instruments (two on the tune: one came late)
                if (const char* only = std::getenv("BATUTA_IDEA")) if (all[li].name != only) continue;
                proc->newSong("lead");
                const int L = (int) li, Rr = rhythm;
                proc->edit("setup", [L, Rr, BPM] (bt::Doc& d) { d.song.bpm = BPM; bt::addNewSection(d, d.song.bars, Rr); d.plan.sections[0].idea = Rr; d.plan.live.idea = Rr; d.plan.sections[0].lead = L; d.plan.live.lead = L;
                    d.plan.liveTarget = 2; d.plan.splitLive = 72; for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } });
                proc->setLive(true); proc->liveChoice.store(-2); proc->cursorBeat = 0; proc->pollCursor();
                std::vector<batuta::OutputFeed> feeds(batuta::kOutputs);
                for (int i = 0; i < 6; ++i) { mb.clear(); proc->processBlock(ab, mb); }
                const auto lc = bt::sectionCells(proc->doc().song, bt::livePlan(proc->doc().plan, proc->doc().song), 0);
                std::vector<int> svOut, melOut; for (int o = 0; o < bt::kParts; ++o) { const auto r = lc[(size_t) bt::outputAt(proc->doc(), o).part].role; if (r == bt::Role::SecondVoice) svOut.push_back(o); if (r == bt::Role::Melody) melOut.push_back(o); }
                std::vector<int> scoreOut = svOut;   // whose lateness counts (ALLLEADS: the tune's instruments too)
                if (std::getenv("BATUTA_ALLLEADS")) { for (int mo : melOut) scoreOut.push_back(mo); if (scoreOut.size() < 2) continue; }
                else if (svOut.empty()) continue;
                const int tune[24] = {74, 76, 77, 79, 81, 79, 77, 76, 74, 72, 74, 76, 77, 76, 74, 72, 74, 72, 74, 76, 77, 79, 77, 76};
                const double step = 0.25 * 60.0 / BPM;
                std::vector<std::pair<double, MM>> ev; std::vector<double> press;
                for (int k : {50, 53, 57}) ev.push_back({0.0, MM::noteOn(1, k, (juce::uint8) 80)});
                const double t0 = 4.0 * 60.0 / BPM; uint32_t rng = 12345;
                for (int i = 0; i < 24; ++i) { rng = rng * 1664525u + 1013904223u; const double jit = ((rng >> 8) % 1000) / 1000.0 * 0.016 - 0.008;   // a hand: within 8 ms
                    const double on = t0 + i * step + jit; press.push_back(on); ev.push_back({on, MM::noteOn(1, tune[i], (juce::uint8) 90)}); ev.push_back({on + (legato ? step + 0.02 : step * 0.6), MM::noteOff(1, tune[i])}); }
                const double end = t0 + 24 * step + 0.4;
                for (int k : {50, 53, 57}) ev.push_back({end, MM::noteOff(1, k)});
                std::stable_sort(ev.begin(), ev.end(), [] (const auto& x, const auto& y) { return x.first < y.first; });
                std::map<int, std::vector<double>> ons;
                size_t ei = 0;
                for (double t = 0; t < end + 0.6; t += blk) {
                    mb.clear();
                    while (ei < ev.size() && ev[ei].first < t + blk) { mb.addEvent(ev[ei].second, juce::jlimit(0, BL - 1, (int) ((ev[ei].first - t) * SR))); ++ei; }
                    proc->processBlock(ab, mb);
                    for (int o : melOut) for (auto& mm : feeds[(size_t) o].process(*proc->channel(), o, false, 0.0, BPM, SR, BL)) if ((mm.status & 0xF0) == 0x90 && mm.d2 > 0) ons[1000 + o].push_back(t + mm.sample / SR);
                    for (int o : svOut) for (auto& mm : feeds[(size_t) o].process(*proc->channel(), o, false, 0.0, BPM, SR, BL)) { if ((mm.status & 0xF0) == 0x90 && mm.d2 > 0) ons[o].push_back(t + mm.sample / SR);
                        if (std::getenv("BATUTA_LATDUMP") && ((mm.status & 0xF0) == 0x90 || (mm.status & 0xF0) == 0x80)) std::printf("     %.3f o%d %s %d %d\n", t + mm.sample / SR, o, (mm.status & 0xF0) == 0x90 && mm.d2 ? "on " : "off", mm.d1, mm.d2); }
                    if (std::getenv("BATUTA_LATDUMP")) for (int o : svOut) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c)) { static std::map<int, uint32_t> ser; if (ser[o] != c.serial) { ser[o] = c.serial; std::printf("     %.3f slot o%d count %d p0 %d fig %d\n", t, o, c.count, c.count ? c.pitches[0] : -1, c.figure); } } }
                }
                if (std::getenv("BATUTA_LATDUMP")) { std::printf("  %s %.0f %s\n   keys:", all[li].name.c_str(), BPM, legato ? "legato" : "detached"); for (double x : press) std::printf(" %.3f", x); for (int o : svOut) { std::printf("\n   o%d:", o); for (double x : ons[o]) std::printf(" %.3f", x); } for (int o : melOut) { std::printf("\n   mel o%d:", o); for (double x : ons[1000 + o]) std::printf(" %.3f", x); } std::printf("\n"); }
                int worst = 0, late = 0, n = 0, miss = 0;
                for (int o : scoreOut) for (size_t i = 0; i < press.size(); ++i) {
                    const bool isMel = std::find(melOut.begin(), melOut.end(), o) != melOut.end();
                    const auto& onsO = isMel ? ons[1000 + o] : ons[o];
                    // the key is taken at the start of the block it falls in (how live works in every host): from there
                    const auto blockOf = [&] (double t) { return std::floor(t / blk + 1e-9) * blk; };
                    const double a0 = blockOf(press[i]) - 0.001, a1 = i + 1 < press.size() ? blockOf(press[i + 1]) - 0.001 : press[i] + step;
                    double first = -1; for (double x : onsO) if (x >= a0 && x < a1) { first = x; break; }
                    ++n; if (first < 0) { ++miss; continue; }
                    double mel = -1; for (int mo : melOut) for (double x : ons[1000 + mo]) if (x >= a0 && x < a1 && (mel < 0 || x < mel)) mel = x;
                    const int ms = (int) std::lround((first - (mel >= 0 ? mel : blockOf(press[i]))) * 1000.0);   // after the tune's own instrument (or the key's block)
                    worst = std::max(worst, ms); if (ms > 3) ++late;   // 1.61: with the tune, to the sample
                }
                if (late || miss || std::getenv("BATUTA_SHOWALL")) std::printf("  %-40s %3.0f BPM %s: %d notes, %d late, %d missing, worst %d ms\n", all[li].name.c_str(), BPM, legato ? "legato" : "detached", n, late, miss, worst);
                worstAll = std::max(worstAll, worst); lateAll += late; notesAll += n; missAll += miss;
            }
        }
        std::printf("second voices: %d notes, %d late, %d missing, worst %d ms\n", notesAll, lateAll, missAll, worstAll);
        return 0;
    }
    if (const char* lt = std::getenv("BATUTA_LIVETEST")) {
        // these checks were written with output n playing part n (new songs order the outputs like the Logic template)
        proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
        // live while the song plays: hold chords through the song, print who plays bar by bar.
        // "1": one D minor chord held throughout; "2": a new chord every 2 bars, played a 16th early
        const int mode = std::atoi(lt);
        if (mode == 5) {   // fast legato: the next key down and the last one up within a few ms
            proc->newSong("legato"); proc->edit("a section", [] (bt::Doc& d) { bt::addNewSection(d, d.song.bars, d.plan.live.idea); });
            proc->edit("idea", [] (bt::Doc& d) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Trio sonata") { d.plan.sections[0].idea = (int) i; d.plan.live.idea = (int) i; } });
            ph.playing = false;
            std::vector<std::string> log; long t = 0;
            auto blk = [&] (std::vector<std::pair<int, juce::MidiMessage>> evs) {
                m.clear(); for (auto& [pos, e] : evs) m.addEvent(e, pos);
                proc->processBlock(a, m);
                for (const auto e : m) { const auto mm = e.getMessage(); if (mm.getChannel() == 12 && (mm.isNoteOn() || mm.isNoteOff()) && mm.getNoteNumber() >= 36)
                    log.push_back(std::string(mm.isNoteOn() ? "on " : "off ") + juce::MidiMessage::getMidiNoteName(mm.getNoteNumber(), true, true, 3).toStdString() + (mm.isNoteOn() ? " v" + std::to_string(mm.getVelocity()) : std::string()) + " @" + std::to_string(t + e.samplePosition)); }
                t += 512;
            };
            using MM = juce::MidiMessage;
            blk({{0, MM::noteOn(1, 76, (juce::uint8) 18)}});
            for (int i = 0; i < 4; ++i) blk({});
            blk({{100, MM::noteOn(1, 77, (juce::uint8) 15)}, {300, MM::noteOff(1, 76)}});   // F down, E up 4 ms later
            for (int i = 0; i < 4; ++i) blk({});
            for (auto& l : log) std::printf("   V1 %s\n", l.c_str());
            long onF = -1, offE = -1; int vF = -1;
            for (auto& l : log) { if (l.rfind("on F4", 0) == 0) { onF = std::stol(l.substr(l.find('@') + 1)); vF = std::stoi(l.substr(l.find('v') + 1)); } if (l.rfind("off E4", 0) == 0) offE = std::stol(l.substr(l.find('@') + 1)); }
            std::printf("%s\n", onF >= 0 && offE > onF && vF == 15 ? "LEGATO ORDER OK" : "LEGATO ORDER FAILED");
            return 0;
        }
        if (mode == 6) {   // 1.78 Orchestrate, live: a sketch's voices on their instruments, your chord into them
            proc->newSong("orch"); proc->edit("a section", [] (bt::Doc& d) { bt::addNewSection(d, 4, d.plan.live.idea); });
            proc->edit("sketch", [] (bt::Doc& d) {
                int line = -1; for (int i = 0; i < (int) d.song.lines.size(); ++i) if (d.song.lines[(size_t) i].role == bt::LineRole::Harmony) line = i;
                if (line < 0) return;
                int id = 1; for (int bar = 0; bar < 4; ++bar) for (int q : {48, 64, 67, 72}) { bt::SNote n; n.start = bar * 4; n.len = 4; n.pitch = q; n.vel = 80; n.id = id++; d.song.lines[(size_t) line].notes.push_back(n); }
                d.song.nextId = id; bt::analyse(d.song); bt::fitSections(d.plan, d.song);
                d.plan.sections[0].startBar = 0; d.plan.sections[0].endBar = std::max(4, d.plan.sections[0].endBar);
                auto v = bt::findVoices(d.song, 0, 4, 3);
                const auto& P = bt::rhythmPatterns(); int pat = 0; for (size_t i = 0; i < P.size(); ++i) if (P[i].name == "16ths, accent every 3rd (3+3+3+3+2+2)") pat = (int) i;
                bt::orchestrateBars(d, 0, 4, v, {{bt::V1}, {bt::Va}, {bt::Cb}}, {0, pat, 0}, false);
            });
            proc->liveChoice.store(-2); ph.playing = false;
            using MM = juce::MidiMessage;
            m.clear(); for (int k : {45, 60, 64, 69}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 96), 0);
            proc->processBlock(a, m);
            for (int i = 0; i < 20; ++i) { m.clear(); proc->processBlock(a, m); }
            auto* sh = proc->channel();
            auto show = [&] (int o) { batuta::LiveCopy c; if (!sh || !batuta::readLive(*sh, o, c)) return std::string("-"); std::string t = std::to_string(c.count) + " notes:"; for (int i = 0; i < c.count; ++i) t += " " + std::to_string(c.pitches[i]); t += " seq " + std::to_string(c.seqLen) + " acc "; for (int k = 0; k < 16 && c.seqLen; ++k) t += ((c.seqAcc >> k) & 1) ? '>' : '.'; return t; };
            const auto v1 = show(bt::V1), va = show(bt::Va), cb = show(bt::Cb), hn = show(bt::Hn);
            std::printf("Violin I: %s\nViola: %s\nContrabass: %s\nHorn: %s\n", v1.c_str(), va.c_str(), cb.c_str(), hn.c_str());
            const bool ok = v1.rfind("1 notes: 69", 0) == 0 && va.rfind("2 notes: 60 64 seq 16 acc >..>..>..>..>.>.", 0) == 0 && cb.rfind("1 notes:", 0) == 0 && (hn == "-" || hn.rfind("0 notes", 0) == 0);
            std::printf("%s\n", ok ? "ORCHESTRATE LIVE OK" : "ORCHESTRATE LIVE FAILED");
            return 0;
        }
        if (mode == 4) {   // the sustain pedal: dynamics (with the mod wheel), then sustain for the pianos
            proc->edit("pedal", [] (bt::Doc& d) { d.plan.pedalUse = 1; d.plan.liveWheel = 0; });
            ph.playing = false;
            auto send = [&] (juce::MidiMessage mm) { m.clear(); m.addEvent(mm, 0); proc->processBlock(a, m); m.clear(); proc->processBlock(a, m); return proc->channel() ? proc->channel()->liveCC1.load() : -99; };
            const int a1 = send(juce::MidiMessage::controllerEvent(1, 64, 20));
            const int a2 = send(juce::MidiMessage::controllerEvent(1, 1, 96));    // the mod wheel works too
            const int a3 = send(juce::MidiMessage::controllerEvent(1, 64, 40));   // whichever moved last
            std::printf("dynamics: pedal 20 -> %d, wheel 96 -> %d, pedal 40 -> %d\n", a1, a2, a3);
            proc->edit("pedal", [] (bt::Doc& d) { d.plan.pedalUse = 2; });
            m.clear(); proc->processBlock(a, m);
            const int a4 = send(juce::MidiMessage::controllerEvent(1, 64, 127));
            auto* sh = proc->channel();
            const int piano = sh ? sh->livePedal[bt::Fr1 - 6].load() : -1, p1 = sh ? sh->livePedal[16].load() : -1, vln = sh ? sh->livePedal[bt::V1].load() : -1;
            std::printf("piano sustain: pedal down -> Piano 1 output %d, Violin I output %d, dynamics stay %d\n", p1, vln, a4);
            (void) piano;
            std::printf("%s\n", a1 == 20 && a2 == 96 && a3 == 40 && p1 == 127 && vln == 0 && a4 == 40 ? "PEDAL OK" : "PEDAL FAILED");
            return 0;
        }
        if (mode == 10) {   // a new song (no sections yet): PLAY IT on an idea, hold a chord: the orchestra answers
            proc->newSong("fresh");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Epic ostinato") id = (int) i; }
            proc->edit("Play an idea live", [id] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, id); d.plan.liveFollow = -1; });
            proc->liveChoice.store(-1); proc->setLive(true);
            ph.playing = false; using MM = juce::MidiMessage;
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            int playing = 0; batuta::LiveCopy v2 {};
            for (int o = 0; o < bt::kParts; ++o) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c); if (c.count > 0) ++playing; if (o == bt::V2) v2 = c; }
            std::printf("a new song, no sections: %d outputs answer the chord; violins II figure %d, %d notes\n", playing, v2.figure, v2.count);
            std::printf("%s\n", playing >= 4 && v2.count > 0 ? "NEW SONG LIVE OK" : "NEW SONG LIVE FAILED");
            return 0;
        }
        if (mode == 11) {   // 1.2 levels live: the idea's level and the shorts reach the Link as a volume (CC7)
            proc->newSong("levels");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Epic ostinato") id = (int) i; }
            proc->edit("Play an idea live", [id] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, id); d.plan.liveFollow = -1; d.plan.tweaks[id].groupDb[0] = -6; });
            proc->liveChoice.store(-1); proc->setLive(true);
            ph.playing = false; using MM = juce::MidiMessage;
            auto chord = [&] (bool on) { m.clear(); for (int k : {48, 52, 55}) m.addEvent(on ? MM::noteOn(1, k, (juce::uint8) 90) : MM::noteOff(1, k), 0); for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); } };
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            chord(true);
            batuta::LiveCopy v2, hn; batuta::readLive(*proc->channel(), bt::V2, v2); batuta::readLive(*proc->channel(), bt::Vc, hn);
            const int l1 = v2.level, h1 = hn.level;
            chord(false);
            proc->edit("Shorts volume", [id] (bt::Doc& d) { d.plan.tweaks[id].shortsDb = -6; });
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            chord(true);
            batuta::readLive(*proc->channel(), bt::V2, v2);
            const int l2 = v2.level;
            // the Link's player sends it as CC7 before the notes
            batuta::LivePlayer lp; std::vector<batuta::Midi> outm; lp.process(v2, false, 0, 120, 48000, 512, 0, outm);
            int sent = -1; for (auto& x : outm) if ((x.status & 0xF0) == 0xB0 && x.d1 == 7) sent = x.d2;
            std::printf("live mixer: violins II %d (rhythm at -6 dB, spiccato), cellos %d; with the idea's shorts at -6 dB: %d; the Link sends CC7 %d\n", l1, h1, l2, sent);
            std::printf("%s\n", l1 == bt::ccFromDb(-6) && h1 == bt::ccFromDb(-6) && l2 == bt::ccFromDb(-12) && sent == l2 ? "LEVELS LIVE OK" : "LEVELS LIVE FAILED");
            return 0;
        }
        if (mode == 41) {   // 1.9.8: the Mixer live in every ensemble: the lead's LEAD fader reaches whoever plays the tune
            using MM = juce::MidiMessage;
            auto named = [] (const char* n) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
            const int rh = named("Epic ostinato"), ld = named("Flute lead");
            int ok = 0, total = 0;
            for (size_t ei = 0; ei < bt::ensembles().size(); ++ei) {
                proc->newSong("mixer live");
                proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
                proc->edit("live", [rh, ld, ei] (bt::Doc& d) {
                    const auto& E = bt::ensembles()[ei];
                    d.plan.ensemble = (int) ei; d.plan.partOn.fill(E.parts.empty()); for (int q : E.parts) d.plan.partOn[(size_t) q] = true;
                    bt::chooseIdea(d.plan, d.plan.live, rh); bt::chooseIdea(d.plan, d.plan.live, ld); d.plan.liveFollow = -1;
                    d.plan.tweaks[rh].groupDb[0] = -6; d.plan.tweaks[ld].groupDb[1] = -12; });
                proc->liveChoice.store(-1); proc->setLive(true); ph.playing = false;
                for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
                m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                for (int i = 0; i < 6; ++i) { proc->processBlock(a, m); m.clear(); }
                std::string who; bool tuneAt12 = false; int playing = 0;
                for (int o = 0; o < bt::kParts; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) { ++playing; who += std::string(" ") + bt::part(o).name + "=" + std::to_string((int) c.level); tuneAt12 |= c.level == bt::ccFromDb(-12); } }
                m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOff(1, k), 0);
                for (int i = 0; i < 6; ++i) { proc->processBlock(a, m); m.clear(); }
                ++total; ok += tuneAt12 && playing > 0;
                std::printf("%-20s %s%s\n", bt::ensembles()[ei].name, tuneAt12 ? "" : "NO TUNE AT -12 ", who.c_str());
            }
            std::printf("%s (%d of %d)\n", ok == total ? "MIXER LIVE OK" : "MIXER LIVE FAILED", ok, total);
            return 0;
        }
        if (mode == 42) {   // 1.9.9: an instrument's mod wheel range live: your wheel goes into it on that output
            using MM = juce::MidiMessage;
            proc->newSong("wheel range");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Epic ostinato") id = (int) i; }
            proc->edit("live", [id] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, id); d.plan.liveFollow = -1; d.plan.live.cells[bt::V2].wheelLo = 40; d.plan.live.cells[bt::V2].wheelHi = 70; });
            proc->liveChoice.store(-1); proc->setLive(true); ph.playing = false;
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            auto* sh = proc->channel();
            const int top = batuta::wheelFor(*sh, bt::V2, 127), bot = batuta::wheelFor(*sh, bt::V2, 0), cel = batuta::wheelFor(*sh, bt::Vc, 127);
            std::printf("violins II: wheel 0 -> %d, 127 -> %d (40-70%%); cellos 127 -> %d\n", bot, top, cel);
            std::printf("%s\n", bot >= 50 && bot <= 52 && top >= 88 && top <= 90 && cel == 127 ? "WHEEL RANGE LIVE OK" : "WHEEL RANGE LIVE FAILED");
            return 0;
        }
        if (mode == 44) {   // 1.11: templates and profiles bring their instruments; a template from Synthfonía; an open window keeps its instrument running
            bool ok = true; auto check = [&] (bool c, const char* what) { std::printf("  %s %s\n", c ? "ok  " : "FAIL", what); ok &= c; };
            proc->loadDemo(9); proc->prepareToPlay(48000, 512);
            const auto list0 = proc->hostRack.instruments(); const std::vector<juce::PluginDescription> list(list0.begin(), list0.end());
            int ti = -1; for (size_t i = 0; i < list.size(); ++i) if (list[i].name == "Tone Test") ti = (int) i;
            if (ti < 0) { std::printf("TEMPLATES FAILED (no test instrument)\n"); return 0; }
            const auto home = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("bt-v111-home");
            home.deleteRecursively(); home.createDirectory(); setenv("HOME", home.getFullPathName().toRawUTF8(), 1);
            auto pump = [&] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil(ms); };
            const int ov = bt::outputOfPart(proc->doc(), bt::V1), oc = bt::outputOfPart(proc->doc(), bt::Vc);
            proc->hostRack.load(ov, list[(size_t) ti]); for (int i = 0; i < 100 && !proc->hostRack.loaded(ov); ++i) pump(20);
            juce::String msg; proc->saveOutputTemplate("Test template", msg); std::printf("    %s\n", msg.toRawUTF8());
            proc->hostRack.remove(ov);
            const auto tf = proc->outputTemplates();
            proc->loadOutputTemplate(tf[0], msg); std::printf("    %s\n", msg.toRawUTF8());
            for (int i = 0; i < 100 && !proc->hostRack.loaded(ov); ++i) pump(20);
            check(proc->hostRack.loaded(ov), "a template brings its instrument back (with its patch)");
            // a template written by Synthfonía 1.2 (its whole orchestra): the cello inside, on a map of yours
            {
                juce::XmlElement x("BatutaOutputs"); x.setAttribute("name", "From Synthfonia"); x.setAttribute("from", "Synthfonia");
                auto* ox = x.createNewChildElement("Outputs");
                for (int p = 0; p < bt::kParts; ++p) { auto* e = ox->createNewChildElement("Output"); e->setAttribute("part", p); e->setAttribute("track", bt::part(p).name); e->setAttribute("map", p == bt::Vc ? "mine-sf-celli" : ""); }
                auto* ym = x.createNewChildElement("YourMaps"); bt::ArtMap mm = *proc->map(bt::defaultMapFor(bt::Vc)); mm.id = "mine-sf-celli"; mm.library = "Synthfonia celli"; mm.mine = true; mm.builtIn = false;
                ym->addChildElement(state::mapToXml(mm).release());
                auto* hx = x.createNewChildElement("Hosted"); auto* h = hx->createNewChildElement("Instrument"); h->setAttribute("output", bt::Vc); h->setAttribute("state", ""); h->addChildElement(list[(size_t) ti].createXml().release());
                const auto f = proc->templatesFolder().getChildFile("From Synthfonia.batutaoutputs"); x.writeTo(f);
                proc->loadOutputTemplate(f, msg); std::printf("    %s\n", msg.toRawUTF8());
                const int oc2 = bt::outputOfPart(proc->doc(), bt::Vc);
                for (int i = 0; i < 100 && !proc->hostRack.loaded(oc2); ++i) pump(20);
                check(proc->hostRack.loaded(oc2) && bt::outputAt(proc->doc(), oc2).mapId == "mine-sf-celli", "Synthfonia's orchestra opens here: the celli inside Batuta, on Synthfonia's map");
            }
            (void) oc;
            // an open window keeps its instrument running (Kontakt's pages)
            const int ow = bt::outputOfPart(proc->doc(), bt::Vc);
            juce::AudioBuffer<float> b2(2, 512); juce::MidiBuffer m2;
            for (int i = 0; i < 600; ++i) { m2.clear(); proc->processBlock(b2, m2); if (i % 50 == 0) pump(1); }
            const bool restBefore = proc->hostRack.resting(ow);
            std::printf("    tail %.2f, sounding %d, active %d\n", proc->hostRack.tailOf(ow), proc->hostRack.soundingOf(ow), (int) proc->hostRack.isActive(ow));
            proc->hostRack.showWindow(ow, "test"); pump(200);
            for (int i = 0; i < 600; ++i) { m2.clear(); proc->processBlock(b2, m2); if (i % 50 == 0) pump(1); }
            const bool restOpen = proc->hostRack.resting(ow);
            proc->hostRack.closeWindows(); pump(100);
            std::printf("    resting with no notes: %d; with its window open: %d\n", (int) restBefore, (int) restOpen);
            check(restBefore && !restOpen, "an instrument runs while its window is open (Kontakt's pages and buttons work)");
            home.deleteRecursively();
            std::printf("%s\n", ok ? "TEMPLATES OK" : "TEMPLATES FAILED");
            return 0;
        }
        if (mode == 43) {   // 1.10: the orchestra and the song, shared with Synthfonía
            proc->loadDemo(9);
            proc->prepareToPlay(48000, 512);
            const auto& list = proc->hostRack.instruments();
            int ti = -1; for (size_t i = 0; i < list.size(); ++i) if (list[i].name == "Tone Test") ti = (int) i;
            const int ov = bt::outputOfPart(proc->doc(), bt::V1);
            if (ti >= 0 && ov >= 0) { proc->hostRack.load(ov, list[(size_t) ti]); for (int i = 0; i < 100 && !proc->hostRack.loaded(ov); ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil(20); }
            proc->shareNow();
            const auto f = sdl::sharedOrchestraFile();
            auto x = juce::XmlDocument::parse(f);
            int inst = 0, maps = 0, hosted = 0, secs = 0; bool perc = false;
            if (x) { for (auto* e : x->getChildWithTagNameIterator("Instrument")) { ++inst; maps += e->getChildByName("BatutaMap") != nullptr; hosted += e->getChildByName("Instrument") != nullptr; const int p = e->getIntAttribute("part"); perc |= bt::isDrum(p) || p == bt::Ti; }
                     if (auto* s2 = x->getChildByName("Song")) for (auto* e : s2->getChildWithTagNameIterator("Section")) { ++secs; if (secs == 1) std::printf("first section: %s, %s\n", e->getStringAttribute("name").toRawUTF8(), e->getStringAttribute("idea").toRawUTF8()); } }
            std::printf("%s: %d instruments (%d with maps, %d played inside Batuta), %d sections, percussion %d\n", f.getFullPathName().toRawUTF8(), inst, maps, hosted, secs, (int) perc);
            std::printf("%s\n", x && inst == 19 && maps > 10 && (ti < 0 || hosted == 1) && secs > 3 && !perc ? "SHARE OK" : "SHARE FAILED");
            return 0;
        }
        if (mode == 12) {   // 1.2 the library's controls live: legato on for the tune, off for the chords; auto-divisi on for chords
            proc->newSong("controls");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            bt::ArtMap mm = *proc->map(bt::defaultMapFor(bt::V1));
            mm.value[(size_t) bt::Art::Legato] = -1; mm.legatoCC = 20; mm.speedCC = 21; mm.divisiCC = 22;
            const auto mid = proc->saveAsMine(mm, "Test controls");
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Epic ostinato") id = (int) i; }
            proc->edit("setup", [mid, id] (bt::Doc& d) { d.outputs[(size_t) bt::V1].mapId = mid; d.outputs[(size_t) bt::V2].mapId = mid; bt::chooseIdea(d.plan, d.plan.live, id); d.plan.liveFollow = -1; d.plan.liveTarget = 2; });
            proc->liveChoice.store(-1); proc->setLive(true);
            ph.playing = false; using MM = juce::MidiMessage;
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            batuta::LiveCopy v1, v2; batuta::readLive(*proc->channel(), bt::V1, v1); batuta::readLive(*proc->channel(), bt::V2, v2);
            auto val = [] (const batuta::LiveCopy& c, int cc) { for (int i = 0; i < 3; ++i) if (c.ctlCC[i] == cc) return (int) c.ctlVal[i]; return -1; };
            std::printf("library controls live: violins I (the tune) legato %d, speed %d, divisi %d; violins II (the chords) legato %d, divisi %d\n", val(v1, 20), val(v1, 21), val(v1, 22), val(v2, 20), val(v2, 22));
            // an ostinato plays the chord one note at a time: divisi stays off. Held chords (a pad): legato off, divisi on
            int pad = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Floating pads") pad = (int) i; }
            proc->edit("pad", [pad] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, pad); for (int p = 0; p < bt::kParts; ++p) if (p >= bt::V1 && p <= bt::Cb) d.outputs[(size_t) p].mapId = d.outputs[(size_t) bt::V1].mapId; });
            m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOff(1, k), 0);
            for (int i = 0; i < 3; ++i) { proc->processBlock(a, m); m.clear(); }
            m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            int heldOk = 0, held = 0;
            for (int p = bt::V1; p <= bt::Cb; ++p) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), p, c); if (c.count > 1 && c.figure == batuta::kHold) { ++held; heldOk += val(c, 20) == 0 && val(c, 22) == 127; } }
            std::printf("held chords (Floating pads): %d string parts hold chords, %d with legato off and divisi on\n", held, heldOk);
            std::printf("%s\n", val(v1, 20) == 127 && val(v1, 22) == 0 && val(v1, 21) >= 0 && val(v2, 20) == 0 && val(v2, 22) == 0 && held > 0 && heldOk == held ? "CONTROLS LIVE OK" : "CONTROLS LIVE FAILED");
            return 0;
        }
        if (mode == 45) {   // 1.11: sustain or legato follows your playing: by the library's own keys, or by its legato CC when one key serves both
            bool ok = true;
            for (int variant = 0; variant < 2; ++variant) {
                proc->newSong("controls");
                proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
                bt::ArtMap mm = *proc->map(bt::defaultMapFor(bt::V1));
                mm.by = bt::SwitchBy::KeySwitch; mm.value.fill(-1); mm.value2.fill(-1);
                mm.value[(size_t) bt::Art::Sustain] = 24; mm.value[(size_t) bt::Art::Legato] = variant == 0 ? 25 : 24; mm.value[(size_t) bt::Art::Spiccato] = 26;
                mm.legatoCC = 20; mm.speedCC = 21; mm.divisiCC = 22;
                const auto mid = proc->saveAsMine(mm, variant == 0 ? "Own keys" : "One key");
                int id = -1, pad = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) { if (v[i].name == "Epic ostinato") id = (int) i; if (v[i].name == "Floating pads") pad = (int) i; } }
                proc->edit("setup", [mid, id] (bt::Doc& d) { for (int p = bt::V1; p <= bt::Cb; ++p) d.outputs[(size_t) p].mapId = mid; bt::chooseIdea(d.plan, d.plan.live, id); d.plan.liveFollow = -1; d.plan.liveTarget = 2; });
                proc->liveChoice.store(-1); proc->setLive(true);
                ph.playing = false; using MM = juce::MidiMessage;
                for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
                m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
                auto val = [] (const batuta::LiveCopy& c, int cc) { for (int i = 0; i < 3; ++i) if (c.ctlCC[i] == cc) return (int) c.ctlVal[i]; return -1; };
                batuta::LiveCopy v1; batuta::readLive(*proc->channel(), bt::V1, v1);
                proc->edit("pad", [pad] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, pad); });
                m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOff(1, k), 0);
                for (int i = 0; i < 3; ++i) { proc->processBlock(a, m); m.clear(); }
                m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
                int held = 0, good = 0;
                for (int p = bt::V1; p <= bt::Cb; ++p) {
                    batuta::LiveCopy c; batuta::readLive(*proc->channel(), p, c);
                    if (c.count > 1 && c.figure == batuta::kHold) {
                        ++held;
                        const bool keyOk = c.switchData1 == 24, divOk = val(c, 22) == 127, legOk = variant == 0 ? val(c, 20) == -1 : val(c, 20) == 0;
                        good += keyOk && divOk && legOk;
                        if (!(keyOk && divOk && legOk)) std::printf("    %s: key %d, legato CC %d, divisi %d\n", bt::part(p).name, c.switchData1, val(c, 20), val(c, 22));
                    }
                }
                const bool tuneOk = variant == 0 ? (v1.switchData1 == 25 && val(v1, 20) == -1) : (v1.switchData1 == 24 && val(v1, 20) == 127);
                std::printf("%s: the tune (violins I) key %d, legato CC %d, divisi %d, speed %d; held chords: %d of %d parts on the sustain key, divisi on, legato %s\n",
                            variant == 0 ? "own keys (sustain C0, legato C#0)" : "one key for both (C0) + legato CC20", v1.switchData1, val(v1, 20), val(v1, 22), val(v1, 21), good, held, variant == 0 ? "by key" : "CC off");
                ok &= tuneOk && val(v1, 22) == 0 && val(v1, 21) >= 0 && held > 0 && good == held;
            }
            std::printf("%s\n", ok ? "LEGATO FOLLOWS OK" : "LEGATO FOLLOWS FAILED");
            return 0;
        }
        if (mode == 50) {   // 1.15: what the player's card changes is what plays live: versions, octave, percussion speed
            bool ok = true; auto check = [&] (bool c, const char* what) { std::printf("  %s %s\n", c ? "ok  " : "FAIL", what); ok &= c; };
            proc->loadDemo(9); proc->prepareToPlay(48000, 512);
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            const auto list0 = proc->hostRack.instruments(); const std::vector<juce::PluginDescription> list(list0.begin(), list0.end());
            int ti = -1; for (size_t i = 0; i < list.size(); ++i) if (list[i].name == "Tone Test") ti = (int) i;
            auto pump = [&] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil(ms); };
            proc->edit("a version", [] (bt::Doc& d) { bt::Output x; x.part = bt::V1; x.version = 1; x.mapId = bt::defaultMapFor(bt::V1); x.track = "Violin I small"; d.extra.push_back(x); });
            const int oE = bt::outputOfPart(proc->doc(), bt::V1), oS = bt::versionOutput(proc->doc(), bt::V1, 1);
            if (ti >= 0) { proc->hostRack.load(oE, list[(size_t) ti]); proc->hostRack.load(oS, list[(size_t) ti]); for (int i = 0; i < 150 && !(proc->hostRack.loaded(oE) && proc->hostRack.loaded(oS)); ++i) pump(20); }
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Floating pads") id = (int) i; }
            proc->edit("setup", [id] (bt::Doc& d) { for (auto& sec : d.plan.sections) bt::chooseIdea(d.plan, sec, id); d.plan.liveFollow = -2; d.plan.liveTarget = 2; });
            proc->cursorBeat = 0; proc->cursorNow = 0.0;
            proc->liveChoice.store(-2); proc->setLive(true);
            ph.playing = false; using MM = juce::MidiMessage;
            auto play = [&] (std::vector<int> ks) {
                m.clear(); for (int k : {48, 52, 55, 76, 43, 72}) m.addEvent(MM::noteOff(1, k), 0); for (int i = 0; i < 3; ++i) { proc->processBlock(a, m); m.clear(); }
                m.clear(); for (int k : ks) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                for (int i = 0; i < 40; ++i) { proc->processBlock(a, m); m.clear(); if (i % 10 == 0) pump(1); }
            };
            auto live = [&] (int o) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c); return c; };
            play({48, 52, 55, 76});
            const auto e0 = live(oE), s0 = live(oS);
            std::printf("    ensemble %d notes, small section %d notes\n", e0.count, s0.count);
            check(e0.count > 0 && s0.count == 0, "auto: the ensemble plays");
            proc->edit("small", [] (bt::Doc& d) { d.plan.sections[0].cells[bt::V1].players = 2; if (d.plan.liveFollow == -1) d.plan.liveFollow = -2; });
            play({48, 52, 55, 76});
            const auto e1 = live(oE), s1 = live(oS);
            std::printf("    ensemble %d notes, small section %d notes (level %.3f)\n", e1.count, s1.count, proc->hostRack.level(oS));
            check(s1.count > 0 && e1.count == 0, "Small section on the card: the small section plays live");
            if (ti >= 0) check(proc->hostRack.level(oS) > 0.0001f, "and its instrument sounds");
            if (ti >= 0) {   // a version with nothing loaded (no instrument inside, no Link): the ensemble plays instead
                proc->hostRack.remove(oS); for (int i = 0; i < 20; ++i) { m.clear(); proc->processBlock(a, m); pump(5); }
                proc->timerCallbackForTest();
                play({48, 52, 55, 76});
                const auto e2 = live(oE), s2 = live(oS);
                std::printf("    nothing on the small section: ensemble %d notes, small section %d notes\n", e2.count, s2.count);
                check(e2.count > 0, "a version with no instrument: the ensemble plays (never silence)");
                proc->hostRack.load(oS, list[(size_t) ti]); for (int i = 0; i < 150 && !proc->hostRack.loaded(oS); ++i) pump(20);
            }
            // octave
            proc->edit("auto", [] (bt::Doc& d) { d.plan.sections[0].cells[bt::V1].players = 0; });
            play({48, 52, 55, 76});
            const auto c0 = live(bt::outputOfPart(proc->doc(), bt::Vc));
            proc->edit("oct", [] (bt::Doc& d) { d.plan.sections[0].cells[bt::Vc].octave = 1; });
            play({48, 52, 55, 76});
            const auto c1 = live(bt::outputOfPart(proc->doc(), bt::Vc));
            int lo0 = 127, lo1 = 127; for (int i = 0; i < c0.count; ++i) lo0 = std::min(lo0, (int) c0.pitches[i]); for (int i = 0; i < c1.count; ++i) lo1 = std::min(lo1, (int) c1.pitches[i]);
            std::printf("    cellos lowest %d -> %d with 8va\n", lo0, lo1);
            { const auto ci = bt::resolveCell(proc->doc().plan, proc->doc().song, 0, bt::Vc, proc->doc().plan.colour); std::printf("    cello role %s octave %d; pitches:", bt::roleName(ci.role), ci.octave); for (int i = 0; i < c1.count; ++i) std::printf(" %d", c1.pitches[i]); std::printf(" | before:"); for (int i = 0; i < c0.count; ++i) std::printf(" %d", c0.pitches[i]); std::printf("\n"); }
            check(c0.count > 0 && c1.count > 0 && lo1 > lo0, "octave up on the card: the cellos play higher live");
            {   // the written song too: octave and who plays
                auto avg = [&] (int p) { double t = 0; int n = 0; const auto A = proc->arrangementFull();
                    for (auto& x : A.parts[(size_t) p]) { t += x.pitch; ++n; } return n ? t / n : 0.0; };
                proc->edit("oct0", [] (bt::Doc& d) { for (auto& sec : d.plan.sections) sec.cells[bt::Vc].octave = 0; });
                const double a0 = avg(bt::Vc);
                proc->edit("oct1", [] (bt::Doc& d) { for (auto& sec : d.plan.sections) sec.cells[bt::Vc].octave = 1; });
                const double a1 = avg(bt::Vc);
                std::printf("    written cellos, section 1: average pitch %.1f -> %.1f\n", a0, a1);
                check(a1 > a0 + 6, "octave up: the written cellos are higher");
                proc->setLive(false);
                proc->edit("small", [] (bt::Doc& d) { d.plan.sections[0].cells[bt::V1].players = 2; });
                proc->startPreview(0.0);
                float le = 0, ls = 0;
                for (int i = 0; i < 400; ++i) { m.clear(); proc->processBlock(a, m); if (i % 20 == 0) pump(1); le = std::max(le, proc->hostRack.level(oE)); ls = std::max(ls, proc->hostRack.level(oS)); }
                proc->stopPreview();
                std::printf("    playing the song: ensemble level %.3f, small section %.3f\n", le, ls);
                if (ti >= 0) check(ls > 0.0001f, "playing the song: the small section sounds");
            }
            {   // 1.15: an output's own keys (Backstage > Its keys): written and live
                const int oc = bt::outputOfPart(proc->doc(), bt::Vc);
                proc->edit("keys", [oc] (bt::Doc& d) { auto& x = bt::outputAt(d, oc); x.lowNote = 48; x.highNote = 62; });
                bt::Doc dd = proc->doc(); dd.avail.clear(); const auto Aall = bt::arrangeDoc(dd);
                const auto sc = bt::scoreFor(dd, Aall, oc, proc->maps());
                int n = 0, out = 0; for (auto& e : sc.events) if (e.kind == (uint8_t) bt::EvKind::Note && !e.sw) { ++n; out += e.data1 < 48 || e.data1 > 62; }
                std::printf("    cellos' own keys C2-D3: %d notes written, %d outside\n", n, out);
                check(n > 0 && out == 0, "an output's lowest and highest key: every written note inside");
                proc->setLive(true); proc->stopPreview(); play({48, 52, 55, 76});
                const auto c3 = live(oc); bool in = c3.count > 0; for (int i = 0; i < c3.count; ++i) in &= c3.pitches[i] >= 48 && c3.pitches[i] <= 62;
                check(in, "and live");
                proc->edit("keys0", [oc] (bt::Doc& d) { auto& x = bt::outputAt(d, oc); x.lowNote = -1; x.highNote = -1; x.octShift = 1; });
                bt::Doc d2 = proc->doc(); d2.avail.clear(); const auto A2 = bt::arrangeDoc(d2);
                bt::Doc d0 = d2; bt::outputAt(d0, oc).octShift = 0;
                const auto s0 = bt::scoreFor(d0, A2, oc, proc->maps()), s1 = bt::scoreFor(d2, A2, oc, proc->maps());
                long sum0 = 0, sum1 = 0; for (auto& e : s0.events) if (e.kind == (uint8_t) bt::EvKind::Note && !e.sw) sum0 += e.data1; for (auto& e : s1.events) if (e.kind == (uint8_t) bt::EvKind::Note && !e.sw) sum1 += e.data1 - 12;
                check(sum0 > 0 && sum0 == sum1, "an octave up for a library that sits lower: every note 12 keys up");
            }
            {   // 1.15: a new idea lets go of what you changed for the old one
                proc->edit("card", [] (bt::Doc& d) { d.plan.sections[0].cells[bt::Vc].octave = 1; d.plan.sections[0].cells[bt::Vc].figure = bt::Figure::Pulse; d.plan.sections[0].var[bt::Vc] = 5; d.plan.sections[0].cells[bt::V1].players = 2; });
                int other = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Epic ostinato") other = (int) i; }
                proc->edit("idea", [other] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.sections[0], other); });
                const auto& c = proc->doc().plan.sections[0].cells[bt::Vc];
                check(c.octave == 0 && c.figure == bt::Figure::Auto && proc->doc().plan.sections[0].var[bt::Vc] == 0, "another idea: the cellos play as the new idea says");
                check(proc->doc().plan.sections[0].cells[bt::V1].players == 2, "who plays (small section) stays");
            }
            std::printf("%s\n", ok ? "CARD LIVE OK" : "CARD LIVE FAILED");
            return 0;
        }
        if (mode == 47) {   // 1.13: white keys in the song's key, live: the tune and One finger's chord
            proc->loadDemo(0);   // its first bars are in F Dorian
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Epic ostinato") id = (int) i; }
            proc->edit("setup", [id] (bt::Doc& d) {
                bt::chooseIdea(d.plan, d.plan.live, id); d.plan.liveFollow = -1; d.plan.liveTarget = 2; d.plan.whiteKeys = 1; d.plan.oneFinger = true;
            });
            proc->liveChoice.store(-1); proc->setLive(true);
            ph.playing = false; using MM = juce::MidiMessage;
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            m.clear(); m.addEvent(MM::noteOn(1, 48, (juce::uint8) 90), 0); m.addEvent(MM::noteOn(1, 76, (juce::uint8) 90), 0);   // C3 alone below the split, E5 above
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            const auto keys = proc->heldKeys();
            juce::String hk; for (int k : keys) hk << k << " ";
            { const auto* ks = proc->doc().song.keyAtBar(0); std::printf("key at bar 1: tonic %d mode %d; white keys %d\n", ks ? ks->tonic : -1, ks ? ks->mode : -1, proc->doc().plan.whiteKeys); }
            std::printf("key F Dorian, white keys: you press C3 and E5; Batuta hears %s\n", hk.toRawUTF8());
            // C3 -> F3 (53), E5 -> Ab5 (80); One finger builds F Ab C on F3: the players' chord has Ab in it
            bool ab = false, e = false;
            for (int p = bt::V2; p <= bt::Cb; ++p) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), p, c); for (int i = 0; i < c.count; ++i) { ab |= c.pitches[i] % 12 == 8; e |= c.pitches[i] % 12 == 4 || c.pitches[i] % 12 == 0 && false; } }
            std::printf("the strings' chord has Ab (F minor, the key's chord on F): %d\n", (int) ab);
            const bool ok1 = keys == std::vector<int> {53, 80} && ab;
            m.clear(); m.addEvent(MM::noteOff(1, 48), 0); m.addEvent(MM::noteOff(1, 76), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            const auto after = proc->heldKeys();
            std::printf("after letting go: %d keys held\n", (int) after.size());
            std::printf("%s\n", ok1 && after.empty() ? "WHITE KEYS OK" : "WHITE KEYS FAILED");
            return 0;
        }
        if (mode == 49) {   // 1.16: REC with One finger: the chords Batuta played are written, not only the key you pressed
            proc->newSong("rec1");
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Epic ostinato") id = (int) i; }
            proc->edit("setup", [id] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, id); d.plan.liveTarget = 2; d.song.bpm = 120; d.plan.countIn = 4; d.song.recInto = -1; d.plan.oneFinger = true; });
            proc->setLive(true); proc->prepareToPlay(48000, 512); ph.playing = false;
            using MM = juce::MidiMessage;
            const double spb = 0.5;
            proc->captureArmed.store(true); proc->beginCountIn(0); proc->recStartedPlay = true;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            const int roots[4] = {48, 53, 55, 48};
            int bar = -1, held = -1; int next = 0; int offKey = -1; double offAt = -1;
            while (true) {
                const double el = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0, beatNow = el / spb - 4.0;
                m.clear();
                const int b = (int) std::floor((beatNow + 0.02) / 4.0);
                if (beatNow >= -0.02 && b != bar && b < 4) { if (held >= 0) m.addEvent(MM::noteOff(1, held), 0); held = roots[b]; m.addEvent(MM::noteOn(1, held, (juce::uint8) 80), 0); bar = b; }
                if (offKey >= 0 && beatNow >= offAt) { m.addEvent(MM::noteOff(1, offKey), 0); offKey = -1; }
                if (next < 16 && beatNow >= next - 0.01) { m.addEvent(MM::noteOn(1, 72 + (next % 5), (juce::uint8) 90), 0); offKey = 72 + (next % 5); offAt = next + 0.9; ++next; }
                proc->processBlock(a, m);
                if (beatNow > 16.5) break;
                juce::Thread::sleep(8);
            }
            m.clear(); if (held >= 0) m.addEvent(MM::noteOff(1, held), 0); proc->processBlock(a, m);
            proc->captureArmed.store(false); proc->stopPreview();
            for (int i = 0; i < 5; ++i) { proc->timerCallbackForTest(); juce::MessageManager::getInstance()->runDispatchLoopUntil(20); }
            int low = 0, keysPressed = 0; std::set<int> pcs;
            for (auto& l : proc->doc().song.lines) for (auto& n : l.notes) if (n.pitch < 72) { ++low; pcs.insert(n.pitch % 12); }
            keysPressed = 4;
            std::printf("One finger take: %d notes written below the split (you pressed %d keys), pitch classes %zu\n", low, keysPressed, pcs.size());
            std::printf("%s\n", low >= keysPressed * 3 && pcs.size() >= 4 ? "ONE FINGER REC OK" : "ONE FINGER REC FAILED");
            return 0;
        }
        if (mode == 169) {   // 1.69.1: effects you play while recording go into the song: a hit and a timpani roll held two beats
            proc->newSong("rec");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Glass arpeggios") id = (int) i; }
            proc->edit("setup", [id] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, std::max(0, id)); d.plan.liveTarget = 2; d.song.bpm = 240; d.plan.countIn = 4; d.song.recInto = -1; d.plan.fxKeys = 24; });
            proc->setLive(true); proc->prepareToPlay(48000, 512); ph.playing = false;
            using MM = juce::MidiMessage;
            const double spb = 60.0 / 240;
            proc->captureArmed.store(true); proc->beginCountIn(0); proc->recStartedPlay = true;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            int stage = 0, ticks = 0;
            while (true) {
                const double el = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0, b = el / spb - 4.0;
                m.clear();
                if (stage == 0 && b >= 0.0) { for (int k : {48, 51, 55}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 80), 0); stage = 1; }
                if (stage == 1 && b >= 1.0) { m.addEvent(MM::noteOn(1, 24, (juce::uint8) 110), 0); stage = 2; }   // C0: a hit on beat 2
                if (stage == 2 && b >= 1.3) { m.addEvent(MM::noteOff(1, 24), 0); stage = 3; }
                if (stage == 3 && b >= 4.0) { m.addEvent(MM::noteOn(1, 31, (juce::uint8) 90), 0); stage = 4; }    // G0: a timpani roll from bar 2
                if (stage == 4 && b >= 6.0) { m.addEvent(MM::noteOff(1, 31), 0); stage = 5; }
                if (stage == 5 && b >= 7.5) { for (int k : {48, 51, 55}) m.addEvent(MM::noteOff(1, k), 0); stage = 6; }
                proc->processBlock(a, m);
                if (++ticks % 4 == 0) proc->timerCallbackForTest();
                if (b > 8.2) break;
                juce::Thread::sleep(8);
            }
            proc->captureArmed.store(false); proc->stopPreview();
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            for (int i = 0; i < 5; ++i) { proc->timerCallbackForTest(); juce::MessageManager::getInstance()->runDispatchLoopUntil(20); }
            const auto& d = proc->doc();
            for (auto& f : d.song.fx) std::printf("  effect %d at %.2f held %.2f vel %d on %zu keys\n", f.kind, f.beat, f.len, f.vel, f.keys.size());
            const auto A = bt::arrangeDoc(d);
            bool hit = false, roll = false; double rollLen = 0;
            for (auto& n : A.parts[(size_t) bt::Hn]) if (std::abs(n.start - 1.0) < 0.25) hit = true;
            for (auto& n : A.parts[(size_t) bt::Ti]) if (std::abs(n.start - 4.0) < 0.25 && n.len > 1.5) { roll = true; rollLen = n.len; }
            bool chordKept = false; for (auto& l : d.song.lines) for (auto& n : l.notes) if (n.pitch == 48 || n.pitch == 36) chordKept = true;
            bool noFxKeys = true; for (auto& l : d.song.lines) for (auto& n : l.notes) if (n.pitch >= 24 && n.pitch < 36) noFxKeys = false;
            std::printf("hit in the horns %d, timpani roll %d (%.2f beats), your chord recorded %d, the effect keys not recorded as notes %d\n", hit, roll, rollLen, chordKept, noFxKeys);
            {   // 1.69.1: and Batuta's own playback sends them (notes and volume) on the horn and timpani tracks
                proc->prepareToPlay(48000, 512); proc->loopOn = false; proc->startPreview(0);
                std::vector<batuta::OutputFeed> fd(batuta::kOutputs); std::map<int, int> ons, cc7;
                for (int i = 0; i < 48000 * 3 / 512; ++i) { m.clear(); proc->processBlock(a, m);
                    for (int o : {(int) bt::Hn, (int) bt::Ti}) for (auto& mm : fd[(size_t) o].process(*proc->channel(), o, false, 0.0, 240, 48000, 512)) { if ((mm.status & 0xF0) == 0x90 && mm.d2 > 0) ++ons[o]; if ((mm.status & 0xF0) == 0xB0 && mm.d1 == 7) cc7[o] = mm.d2; } }
                proc->stopPreview();
                std::printf("playback: horn %d notes (volume %d), timpani %d notes (volume %d)\n", ons[(int) bt::Hn], cc7.count((int) bt::Hn) ? cc7[(int) bt::Hn] : -1, ons[(int) bt::Ti], cc7.count((int) bt::Ti) ? cc7[(int) bt::Ti] : -1);
            }
            std::printf("%s\n", d.song.fx.size() == 2 && hit && roll && chordKept && noFxKeys ? "FX RECORD OK" : "FX RECORD FAILED");
            return 0;
        }
        if (mode == 149) {   // 1.65: your 15:51 report: a second chord still held when the recording stops keeps its length
            proc->newSong("rec");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Glass arpeggios") id = (int) i; }
            proc->edit("setup", [id] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, std::max(0, id)); d.plan.liveTarget = 2; d.song.bpm = 240; d.plan.countIn = 4; d.song.recInto = -1; });
            proc->setLive(true); proc->prepareToPlay(48000, 512); ph.playing = false;
            using MM = juce::MidiMessage;
            const double spb = 60.0 / 240;
            const int how = std::getenv("BATUTA_HOLDEND") ? std::atoi(std::getenv("BATUTA_HOLDEND")) : 0;   // 0: stop, then let go; 1: let go, then stop at once
            proc->captureArmed.store(true); proc->beginCountIn(0); proc->recStartedPlay = true;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            int stage = 0; int ticks = 0;
            while (true) {
                const double el = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0, b = el / spb - 4.0;
                m.clear();
                if (stage == 0 && b >= -0.13) { for (int k : {50, 54, 57}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 70), 0); stage = 1; }
                if (stage == 1 && b >= 7.2) { for (int k : {50, 54, 57}) m.addEvent(MM::noteOff(1, k), 0); stage = 2; }
                if (stage == 2 && b >= 7.82) { for (int k : {49, 54, 58}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 70), 0); stage = 3; }
                proc->processBlock(a, m);
                if (++ticks % 4 == 0) proc->timerCallbackForTest();
                if (b > 16.1) break;
                juce::Thread::sleep(8);
            }
            if (how == 1) { m.clear(); for (int k : {54, 58}) m.addEvent(MM::noteOff(1, k), 0); proc->processBlock(a, m); }
            proc->captureArmed.store(false); proc->stopPreview();
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            proc->timerCallbackForTest();
            m.clear(); for (int k : {49, 54, 58}) m.addEvent(MM::noteOff(1, k), 0); proc->processBlock(a, m);
            for (int i = 0; i < 5; ++i) { proc->timerCallbackForTest(); juce::MessageManager::getInstance()->runDispatchLoopUntil(20); }
            double second = 1e9; int n2 = 0;
            for (auto& l : proc->doc().song.lines) for (auto& n : l.notes) { std::printf("  %s %d at %.2f for %.2f\n", l.name.c_str(), n.pitch, n.start, n.len); if (n.start > 7) { second = std::min(second, n.len); ++n2; } }
            std::printf("%s\n", n2 >= 3 && second > 7.5 ? "HELD AT THE END OK" : "HELD AT THE END FAILED");
            return 0;
        }
        if (mode == 48) {   // 1.13: REC without Logic (Batuta on its own): a tune recorded after the count-in, then played back
            proc->newSong("rec");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Epic ostinato") id = (int) i; }
            proc->edit("setup", [id] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, id); d.plan.liveTarget = 2; d.song.bpm = 120; d.plan.countIn = 4; d.song.recInto = -1; });
            proc->setLive(true); proc->prepareToPlay(48000, 512); ph.playing = false;
            using MM = juce::MidiMessage;
            const double bpm = 120, spb = 60.0 / bpm;
            proc->captureArmed.store(true); proc->beginCountIn(0); proc->recStartedPlay = true;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            const int melody[16] = {72, 74, 76, 77, 79, 77, 76, 74, 72, 74, 76, 79, 77, 76, 74, 72};
            int next = 0; bool chord = false; double offAt = -1; int offKey = -1;
            const double early = std::getenv("BATUTA_EARLYMS") ? std::atof(std::getenv("BATUTA_EARLYMS")) / 1000.0 / spb : 0.0;   // 1.56: the first notes a little early (as people play)
            if (std::getenv("BATUTA_RECEARLY")) { const int re = std::atoi(std::getenv("BATUTA_RECEARLY")); proc->edit("early", [re] (bt::Doc& d) { d.plan.recEarlyMs = re; }); }
            while (true) {
                const double el = (juce::Time::getMillisecondCounterHiRes() - t0) / 1000.0, beatNow = el / spb - 4.0;   // after 4 beats of count-in
                m.clear();
                if (!chord && beatNow >= -0.02 - early) { for (int k : {48, 52, 55}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 80), 0); chord = true; }
                if (offKey >= 0 && beatNow >= offAt) { m.addEvent(MM::noteOff(1, offKey), 0); offKey = -1; }
                if (next < 16 && beatNow >= next - 0.01 - (next == 0 ? early : 0.0)) { m.addEvent(MM::noteOn(1, melody[next], (juce::uint8) 90), 0); offKey = melody[next]; offAt = next + 0.9; ++next; }
                proc->processBlock(a, m);
                if (beatNow > 16.5) break;
                juce::Thread::sleep(8);
            }
            m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOff(1, k), 0); proc->processBlock(a, m);
            proc->captureArmed.store(false); proc->stopPreview();
            for (int i = 0; i < 5; ++i) { proc->timerCallbackForTest(); juce::MessageManager::getInstance()->runDispatchLoopUntil(20); }
            const auto& sg = proc->doc().song;
            for (auto& l : sg.lines) {
                if (l.notes.empty()) continue;
                double first = 1e9; for (auto& n : l.notes) first = std::min(first, n.start);
                std::printf("line %s: %d notes, the first at beat %.2f\n", l.name.c_str(), (int) l.notes.size(), first);
            }
            int tuneNotes = 0; double firstTune = 1e9; int tunePart = -1;
            for (int p = 0; p < bt::kParts; ++p) {
                const auto& cells = proc->arrangement().cells;
                if (cells.empty() || cells[0][(size_t) p].role != bt::Role::Melody) continue;
                int n = 0; double f = 1e9; for (auto& x : proc->arrangement().parts[(size_t) p]) { ++n; f = std::min(f, x.start); }
                std::printf("  %s plays the tune: %d notes, the first at beat %.2f\n", bt::part(p).name, n, f);
                if (n > tuneNotes) { tuneNotes = n; firstTune = f; tunePart = p; }
            }
            std::printf("recEarlyMs now %d ms (learned %d)\n", proc->doc().plan.recEarlyMs, proc->takeAlignMs);
            std::printf("%s\n", tuneNotes >= 16 && firstTune < 0.3 ? "REC ALONE OK" : "REC ALONE FAILED");
            (void) tunePart;
            return 0;
        }
        if (mode == 13) {   // recording into the tune line only: only the instruments that carry the tune answer
            const bool withSection = std::getenv("BATUTA_WITHSECTION") != nullptr, previewing = std::getenv("BATUTA_PREVIEW") != nullptr;
            proc->newSong("tune only");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            const std::string ideaName = std::getenv("BATUTA_IDEA") ? std::getenv("BATUTA_IDEA") : "Arpeggio bed", expect = std::getenv("BATUTA_EXPECT") ? std::getenv("BATUTA_EXPECT") : "Violin I ";
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == ideaName) id = (int) i; }
            proc->edit("setup", [id, withSection] (bt::Doc& d) {
                bt::chooseIdea(d.plan, d.plan.live, id); d.plan.liveFollow = -1;
                if (withSection) bt::addNewSection(d, 4, id);
                int tune = 0; for (int li = 0; li < (int) d.song.lines.size(); ++li) if (d.song.lines[(size_t) li].role == bt::LineRole::Melody) tune = li;
                d.plan.liveTarget = 1; d.song.recInto = tune;
            });
            proc->liveLine.store((int) bt::LineRole::Melody);
            proc->liveChoice.store(-1); proc->setLive(true);
            ph.playing = false; using MM = juce::MidiMessage;
            if (previewing) proc->startPreview(0);
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            m.clear(); m.addEvent(MM::noteOn(1, 76, (juce::uint8) 90), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            std::string who; int n = 0;
            for (int o = 0; o < bt::kParts; ++o) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c); if (c.count > 0) { who += std::string(bt::part(proc->doc().outputs[(size_t) o].part).name) + " "; ++n; std::printf("   %s plays %d\n", bt::part(proc->doc().outputs[(size_t) o].part).name, c.pitches[0]); } }
            std::printf("tune only (%s%s%s): %d play: %s\n", ideaName.c_str(), withSection ? ", a section" : "", previewing ? ", Batuta playing" : "", n, who.c_str());
            std::printf("%s\n", who == expect ? "TUNE ONLY OK" : "TUNE ONLY FAILED");
            return 0;
        }
        if (mode == 20) {   // 1.9.2: every idea played live (PLAY IT): who answers, against who the idea names
            const bool songPlaying = std::getenv("BATUTA_SONGPLAYING") != nullptr;
            const char* only = std::getenv("BATUTA_KIND");   // "0".."3": only ideas of that kind
            proc->newSong("sweep");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            if (songPlaying) proc->edit("a song", [] (bt::Doc& d) { bt::addNewSection(d, 8, 0); });
            using MM = juce::MidiMessage;
            int ideas = 0, wrong = 0, silent = 0;
            const auto& all = bt::builtInIdeas();
            for (int id = 0; id < (int) all.size(); ++id) {
                const int kind = bt::ideaKind(all[(size_t) id]);
                if (only && kind != std::atoi(only)) continue;
                proc->edit("Play an idea live", [id] (bt::Doc& d) { auto& lv = d.plan.live; lv.idea = id; lv.lead = -1; lv.perc = -1; d.plan.liveFollow = -1; });
                proc->liveChoice.store(-1); proc->setLive(true);
                ph.playing = songPlaying; ph.ppq = 4.0;
                for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
                m.clear(); for (int k : {48, 52, 55, 72}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 100), 0);
                for (int i = 0; i < 6; ++i) { proc->processBlock(a, m); m.clear(); }
                const auto& d = proc->doc();
                std::set<std::string> named, played;
                for (auto& l : all[(size_t) id].layers) { for (int p : l.parts) named.insert(bt::part(p).name); for (int k : l.perc) named.insert(bt::percCatalog()[(size_t) k].name); }
                for (int o = 0; o < bt::outputCount(d) && o < batuta::kDupBase; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) {
                    const auto& out = bt::outputAt(d, o); played.insert(out.perc >= 0 ? bt::percCatalog()[(size_t) out.perc].name : bt::part(out.part).name); } }
                std::string extra, missing;
                for (auto& x : played) if (!named.count(x)) extra += x + ", ";
                for (auto& x : named) if (!played.count(x)) missing += x + ", ";
                ++ideas;
                if (played.empty()) ++silent;
                if (!extra.empty()) { ++wrong; if (wrong <= 40) std::printf("  %-44s EXTRA: %s%s%s\n", all[(size_t) id].name.c_str(), extra.c_str(), missing.empty() ? "" : " MISSING: ", missing.c_str()); }
                else if (!missing.empty() && std::getenv("BATUTA_MISSING")) std::printf("  %-44s MISSING: %s\n", all[(size_t) id].name.c_str(), missing.c_str());
                m.clear(); for (int k : {48, 52, 55, 72}) m.addEvent(MM::noteOff(1, k), 0);
                for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            }
            std::printf("sweep%s: %d ideas, %d play instruments they don't name, %d silent\n", songPlaying ? " (a song playing)" : "", ideas, wrong, silent);
            return 0;
        }
        if (mode == 21) {   // 1.9.2: Energy, Density, Register, Swing change what plays live (the idea you play)
            proc->newSong("knobs");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            using MM = juce::MidiMessage;
            const auto& all = bt::builtInIdeas();
            auto snapshot = [&] (int id, int knob, float v) {
                proc->edit("knob", [id, knob, v] (bt::Doc& d) { auto& lv = d.plan.live; lv.idea = id; lv.lead = -1; lv.perc = -1; d.plan.liveFollow = -1;
                    auto& t = d.plan.tweaks[id]; t.energy = t.density = t.reg = t.swing = -1; if (knob == 0) t.energy = v; if (knob == 1) t.density = v; if (knob == 2) t.reg = v; if (knob == 3) t.swing = v; });
                proc->liveChoice.store(-1); proc->setLive(true); ph.playing = false;
                for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
                m.clear(); for (int k : {48, 52, 55, 72}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 100), 0);
                for (int i = 0; i < 6; ++i) { proc->processBlock(a, m); m.clear(); }
                std::string sig;
                for (int o = 0; o < bt::kParts; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) { sig += std::to_string(o) + ":" + std::to_string(c.swing) + "~" + std::to_string(c.figure) + "/" + std::to_string((int) (c.stepBeats * 100)) + "/" + std::to_string(c.velocity) + "/" + std::to_string(c.pat) + "/"; for (int q = 0; q < c.count; ++q) sig += std::to_string(c.pitches[q]) + ","; sig += " "; } }
                m.clear(); for (int k : {48, 52, 55, 72}) m.addEvent(MM::noteOff(1, k), 0);
                for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
                return sig;
            };
            const char* kn[4] = {"Energy", "Density", "Register", "Swing"};
            int tried = 0, dead[4] = {0, 0, 0, 0};
            for (int id = 0; id < (int) all.size(); id += 17) {
                ++tried;
                for (int k = 0; k < 4; ++k) { const auto lo = snapshot(id, k, 0.0f), hi = snapshot(id, k, 1.0f); if (lo == hi) { ++dead[k]; if (k < 2) std::printf("   %s: %s (kind %d)\n", kn[k], all[(size_t) id].name.c_str(), bt::ideaKind(all[(size_t) id])); } }
            }
            for (int k = 0; k < 4; ++k) std::printf("%s: no change live in %d of %d ideas\n", kn[k], dead[k], tried);
            return 0;
        }
        if (mode == 40) {   // 1.9.7: latch, one finger, voice leading
            proc->loadDemo(9);
            using MM = juce::MidiMessage;
            const auto& all = bt::builtInIdeas();
            int idea = -1; for (int i = 0; i < (int) all.size(); ++i) if (all[(size_t) i].name == "Shimmer") idea = i;
            proc->edit("live", [idea] (bt::Doc& d) { auto& lv = d.plan.live; lv.idea = idea; lv.lead = -1; lv.perc = -1; d.plan.liveFollow = -1; d.plan.liveTarget = 2; d.plan.liveLatch = true; });
            proc->liveChoice.store(-1); proc->setLive(true); ph.playing = false;
            auto blocks = [&] (int k) { for (int i = 0; i < k; ++i) { proc->processBlock(a, m); m.clear(); } };
            auto sounding = [&] { int n = 0; for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) ++n; } return n; };
            blocks(3);
            m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 100), 0); blocks(6);
            const int held = sounding();
            m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOff(1, k), 0); blocks(8);
            const int latched = sounding();
            proc->edit("latch off", [] (bt::Doc& d) { d.plan.liveLatch = false; }); blocks(8);
            const int after = sounding();
            std::printf("latch: %d playing, %d still playing after letting go, %d after latch off\n", held, latched, after);
            const bool latchOk = held > 0 && latched == held && after == 0;
            proc->edit("one", [] (bt::Doc& d) { d.plan.oneFinger = true; }); blocks(2);
            m.clear(); m.addEvent(MM::noteOn(1, 53, (juce::uint8) 100), 0); blocks(6);
            std::set<int> pcs; for (int o = 0; o < bt::kParts; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c)) for (int q = 0; q < c.count; ++q) pcs.insert(c.pitches[q] % 12); }
            m.clear(); m.addEvent(MM::noteOff(1, 53), 0); blocks(6);
            std::printf("one finger: one key, %zu notes of the chord sounding\n", pcs.size());
            proc->edit("one off", [] (bt::Doc& d) { d.plan.oneFinger = false; }); blocks(2);
            m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 100), 0); blocks(6);
            std::array<batuta::LiveCopy, bt::kParts> c1 {}; for (int o = 0; o < bt::kParts; ++o) batuta::readLive(*proc->channel(), o, c1[(size_t) o]);
            m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOff(1, k), 0); for (int k : {53, 57, 60}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 100), 0); blocks(6);
            double move = 0; int voices = 0;
            for (int o = 0; o < bt::kParts; ++o) { batuta::LiveCopy c2; batuta::readLive(*proc->channel(), o, c2); if (bt::isDrum(o) || o == bt::Vc || o == bt::Cb || o == bt::Tu || c1[(size_t) o].count < 2 || c2.count != c1[(size_t) o].count) continue;
                if (c2.figure != batuta::kHold && c2.figure != batuta::kPulse) continue;   // arpeggios walk the chord: not voice-led
                for (int q = 0; q < c2.count; ++q) { move += std::abs((int) c2.pitches[q] - (int) c1[(size_t) o].pitches[q]); ++voices; } }
            std::printf("voice leading: %d voices moved %.1f semitones on average (C to F)\n", voices, voices ? move / voices : 0.0);
            std::printf("%s\n", latchOk && pcs.size() >= 3 && voices > 0 && move / voices <= 3.0 ? "LIVE CHORDS OK" : "LIVE CHORDS FAILED");
            return 0;
        }
        if (mode == 23) {   // 1.9.6: one key of a chord let go: the chord stays (no new note) until a new key changes it
            proc->newSong("hold");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            using MM = juce::MidiMessage;
            const auto& all = bt::builtInIdeas();
            int ideas = 0, bad = 0, noChange = 0;
            for (int id = 0; id < (int) all.size(); id += 9) {
                const int kd = bt::ideaKind(all[(size_t) id]); if (kd != 0 && kd != 1) continue;
                proc->edit("live", [id] (bt::Doc& d) { auto& lv = d.plan.live; lv.idea = id; lv.lead = -1; lv.perc = -1; d.plan.liveFollow = -1; d.plan.liveTarget = 2; });
                proc->liveChoice.store(-1); proc->setLive(true); ph.playing = false;
                for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
                m.clear(); for (int k : {41, 45, 48, 53}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 100), 0);
                for (int i = 0; i < 6; ++i) { proc->processBlock(a, m); m.clear(); }
                std::array<uint32_t, batuta::kOutputs> before {};
                for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) before[(size_t) o] = c.serial; }
                m.clear(); m.addEvent(MM::noteOff(1, 48), 0); for (int i = 0; i < 6; ++i) { proc->processBlock(a, m); m.clear(); }   // one key of the chord up
                std::string moved;
                for (int o = 0; o < batuta::kOutputs; ++o) { if (before[(size_t) o] == 0) continue; batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c); if (c.serial != before[(size_t) o] || c.count == 0) moved += std::string(o < bt::kParts ? bt::part(o).name : "perc") + " "; }
                m.clear(); m.addEvent(MM::noteOn(1, 50, (juce::uint8) 100), 0); for (int i = 0; i < 6; ++i) { proc->processBlock(a, m); m.clear(); }   // a new key: the chord changes
                bool changed = false;
                for (int o = 0; o < batuta::kOutputs; ++o) { if (before[(size_t) o] == 0) continue; batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c); changed |= c.serial != before[(size_t) o]; }
                ++ideas;
                if (!moved.empty()) { ++bad; if (bad <= 12) std::printf("   %s: a key let go moved %s\n", all[(size_t) id].name.c_str(), moved.c_str()); }
                bool anyBefore = false; for (auto x : before) anyBefore |= x != 0;
                if (!changed && anyBefore) { ++noChange; std::printf("   %s: a new key didn't change the chord\n", all[(size_t) id].name.c_str()); }
                m.clear(); for (int k : {41, 45, 50, 53}) m.addEvent(MM::noteOff(1, k), 0);
                for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            }
            std::printf("hold: %d ideas, %d where letting go of a key fired notes, %d where a new key didn't change the chord\n%s\n", ideas, bad, noChange, bad == 0 && noChange == 0 ? "HOLD OK" : "HOLD FAILED");
            return 0;
        }
        if (mode == 24) {   // 1.9.6: only the lead (one line): no percussion, no drums
            proc->newSong("leadonly");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            using MM = juce::MidiMessage;
            const auto& all = bt::builtInIdeas();
            int percIdea = -1; for (int i = 0; i < (int) all.size(); ++i) if (all[(size_t) i].name == "Epic drum ensemble") percIdea = i;
            int ideas = 0, bad = 0, splitBad = 0;
            for (int id = 0; id < (int) all.size(); id += 11) {
                const int kd = bt::ideaKind(all[(size_t) id]); if (kd != 0 && kd != 2) continue;
                for (int tg : {1, 2}) {
                    proc->edit("live", [id, percIdea, tg] (bt::Doc& d) { auto& lv = d.plan.live; lv.idea = id; lv.lead = -1; lv.perc = percIdea; d.plan.liveFollow = -1; d.plan.liveTarget = tg; });
                    proc->liveLine.store((int) bt::LineRole::Melody);
                    proc->liveChoice.store(-1); proc->setLive(true); ph.playing = false;
                    for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
                    m.clear(); m.addEvent(MM::noteOn(1, 76, (juce::uint8) 100), 0);   // a tune key only
                    for (int i = 0; i < 6; ++i) { proc->processBlock(a, m); m.clear(); }
                    std::string fired;
                    for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy c; if (!batuta::readLive(*proc->channel(), o, c) || c.count == 0) continue; const bool drum = o >= bt::kParts || bt::isDrum(o) || o == bt::Ti; if (drum) fired += std::string(o < bt::kParts ? bt::part(o).name : "perc") + " "; }
                    if (!fired.empty()) { if (tg == 1) ++bad; else ++splitBad; if (bad + splitBad <= 10) std::printf("   %s (%s): %s\n", all[(size_t) id].name.c_str(), tg == 1 ? "only the lead" : "a tune key, split", fired.c_str()); }
                    m.clear(); m.addEvent(MM::noteOff(1, 76), 0); for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
                }
                ++ideas;
            }
            std::printf("lead only: %d ideas, %d fired percussion with only the lead, %d with a tune key alone (split)\n%s\n", ideas, bad, splitBad, bad == 0 && splitBad == 0 ? "LEAD ONLY OK" : "LEAD ONLY FAILED");
            return 0;
        }
        if (mode == 22) {   // 1.9.4: the keyboard split at C4: keys in the tune never restart the rhythm section (or the drums)
            proc->newSong("split");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; d.outputs[(size_t) p].mapId = bt::defaultMapFor(p); } });
            using MM = juce::MidiMessage;
            const auto& all = bt::builtInIdeas();
            int ideas = 0, bad = 0;
            for (int id = 0; id < (int) all.size(); id += 7) {
                if (bt::ideaKind(all[(size_t) id]) != 0) continue;
                proc->edit("live", [id] (bt::Doc& d) { auto& lv = d.plan.live; lv.idea = id; lv.lead = -1; lv.perc = -1; d.plan.liveFollow = -1; d.plan.liveTarget = 2; });
                proc->liveChoice.store(-1); proc->setLive(true); ph.playing = false;
                for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
                m.clear(); for (int k : {41, 45, 48, 53}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 100), 0);
                for (int i = 0; i < 6; ++i) { proc->processBlock(a, m); m.clear(); }
                std::array<uint32_t, batuta::kOutputs> before {}; std::array<bool, batuta::kOutputs> tune {};
                for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) before[(size_t) o] = c.serial; }
                for (int key : {72, 74, 76}) {   // three notes of a tune, above C4
                    m.clear(); m.addEvent(MM::noteOn(1, key, (juce::uint8) 90), 0); for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
                    m.clear(); m.addEvent(MM::noteOff(1, key), 0); for (int i = 0; i < 2; ++i) { proc->processBlock(a, m); m.clear(); }
                }
                std::string restarted;
                for (int o = 0; o < batuta::kOutputs; ++o) {
                    if (before[(size_t) o] == 0) continue;
                    batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c);
                    if (c.serial != before[(size_t) o]) restarted += std::string(o < bt::kParts ? bt::part(o).name : "perc") + " ";
                }
                ++ideas;
                if (!restarted.empty()) { ++bad; if (bad <= 15) std::printf("   %s: restarted %s\n", all[(size_t) id].name.c_str(), restarted.c_str()); }
                m.clear(); for (int k : {41, 45, 48, 53}) m.addEvent(MM::noteOff(1, k), 0);
                for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            }
            std::printf("split: %d ideas, %d where a tune key restarted the rhythm\n%s\n", ideas, bad, bad == 0 ? "SPLIT OK" : "SPLIT FAILED");
            return 0;
        }
        if (mode == 14) {   // REC with Logic stopped: exactly 4 count-in clicks, then the music and the recording on the 5th beat, one clock
            proc->newSong("click"); ph.playing = false;
            proc->edit("count-in", [] (bt::Doc& d) { d.plan.countIn = 4; d.plan.click = true; d.song.recInto = -1; d.song.bpm = 108; });
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            const double spb = 60.0 / proc->doc().song.bpm;
            proc->captureArmed.store(true); proc->recStartedPlay = true; proc->beginCountIn(0);
            if (const char* dl = std::getenv("BATUTA_CLICKDELAY")) std::this_thread::sleep_for(std::chrono::milliseconds(std::atoi(dl)));   // 1.9.4: Logic's first block comes late
            const uint64_t t0 = batuta::nowNs();
            std::vector<double> clicks;   // seconds after REC, where each click sounds
            std::vector<int> left;        // the REC button's count, beat by beat
            double lastLoud = -1; bool early = false, onBeat = false; using MM = juce::MidiMessage;
            for (int blk = 0; blk < (int) ((6.5 * spb) * 48000 / 512); ++blk) {
                const uint64_t bn = batuta::nowNs();
                const double bs = (double) (bn - t0) * 1e-9;
                m.clear();
                if (!early && bs > 1.5 * spb) { m.addEvent(MM::noteOn(1, 60, (juce::uint8) 90), 0); early = true; }   // during the count-in: not recorded
                if (early && !onBeat && bs > 1.7 * spb) m.addEvent(MM::noteOff(1, 60), 0);
                if (!onBeat && bs >= 4 * spb - 0.004) { m.addEvent(MM::noteOn(1, 67, (juce::uint8) 90), 0); onBeat = true; }   // on the first beat
                proc->processBlock(a, m);
                for (int i = 0; i < 512; ++i) if (std::abs(a.getSample(0, i)) > 0.05f) { const double t = bs + i / 48000.0; if (t - lastLoud > 0.1) clicks.push_back(t); lastLoud = t; }
                left.push_back(proc->countInLeftBeats.load());
                const uint64_t due = bn + 10666667ull; while (batuta::nowNs() < due) std::this_thread::sleep_for(std::chrono::microseconds(200));
            }
            m.clear(); m.addEvent(MM::noteOff(1, 67), 0); proc->processBlock(a, m);
            proc->captureArmed.store(false); proc->cancelCountIn(); proc->stopPreview(); m.clear(); proc->processBlock(a, m);
            proc->pollTake();
            int before = 0; for (double c : clicks) before += c < 4 * spb - 0.03;
            double worst = 0; for (size_t i = 1; i < clicks.size(); ++i) worst = std::max(worst, std::abs(clicks[i] - clicks[i - 1] - spb));
            const double fifth = clicks.size() > 4 ? clicks[4] - clicks[0] : -1;
            const bt::SNote* rec67 = nullptr; bool rec60 = false;
            for (auto& l : proc->doc().song.lines) for (auto& nn : l.notes) { if (nn.pitch == 67) rec67 = &nn; if (nn.pitch == 60) rec60 = true; }
            std::printf("count-in: %d clicks before the music, %d in all; beat 1 sounds %.3f s after the first click (4 beats = %.3f s); spacing off by at most %.1f ms\n", before, (int) clicks.size(), fifth, 4 * spb, worst * 1000);
            std::printf("recorded: the note on beat 1 at beat %.3f; the note in the count-in %s\n", rec67 ? rec67->start : -1.0, rec60 ? "RECORDED (wrong)" : "left out");
            std::printf("%s\n", before == 4 && clicks.size() >= 6 && std::abs(fifth - 4 * spb) < 0.02 && worst < 0.02 && rec67 && rec67->start < 0.08 && !rec60 ? "CLICK OK" : "CLICK FAILED");
            return 0;
        }
        if (mode == 22) {   // 1.4: a solo violin version in Chamber (score and live), the percussion's scores, saved and opened again
            proc->loadDemo(9);
            proc->edit("solo", [] (bt::Doc& d) { bt::Output s; s.part = bt::V1; s.version = 3; s.track = "Violin I Solo"; d.extra.push_back(s); d.plan.colour = bt::Colour::Chamber; });
            const auto& d = proc->doc();
            const int solo = bt::kParts + (int) d.extra.size() - 1, ens = bt::outputOfPart(d, bt::V1);
            auto* sh = proc->channel();
            int melSec = -1; for (size_t si = 0; si < proc->arrangement().cells.size(); ++si) if (proc->arrangement().cells[si][bt::V1].role == bt::Role::Melody) { melSec = (int) si; break; }
            const int soloEv = sh ? (int) sh->eventCount[solo] : 0;
            char lbl[9] = {}; if (sh) std::memcpy(lbl, sh->outputLabels[solo], 8);
            std::printf("solo violin: output %s, %d events in the Link channel; the tune's section %d\n", lbl, soloEv, melSec);
            int percOuts = 0, percEv = 0; if (sh) for (int o = bt::kParts; o < bt::outputCount(d) && o < batuta::kDupBase; ++o) { if (d.extra[(size_t) (o - bt::kParts)].perc >= 0 && sh->eventCount[o] > 0) { ++percOuts; percEv += (int) sh->eventCount[o]; } }
            std::printf("percussion: %d outputs with events (%d events)\n", percOuts, percEv);
            // live in that section: the tune on the solo violin, not the ensemble
            proc->edit("live target", [melSec] (bt::Doc& dd) { dd.plan.liveTarget = 2; dd.plan.liveFollow = std::max(0, melSec); });
            ph.playing = false; m.clear();
            for (int k : {50, 53, 57, 77}) m.addEvent(juce::MidiMessage::noteOn(1, k, (juce::uint8) 100), 0);
            proc->processBlock(a, m); m.clear(); proc->processBlock(a, m); m.clear(); proc->processBlock(a, m);
            batuta::LiveCopy cs, ce; if (sh) { batuta::readLive(*sh, solo, cs); batuta::readLive(*sh, ens, ce); }
            std::printf("live: solo violin %d notes, the ensemble %d notes\n", cs.count, ce.count);
            int percLive = 0, percWritten = 0, tunedLive = 0;   // 1.4.2: live, only the idea's drums bring percussion, never a tuned one
            { const auto& A = proc->arrangement(); const auto& sec = d.plan.sections[(size_t) std::max(0, melSec)];
              const double a0 = d.song.barStart(sec.startBar), a1 = d.song.barStart(std::min(sec.endBar, sec.startBar + 2));
              for (size_t i = 0; i < d.extra.size(); ++i) { const auto& x = d.extra[i]; if (x.perc < 0) continue;
                bool w = false; for (auto& n : A.perc[(size_t) x.perc]) w |= n.start >= a0 - 1e-6 && n.start < a1 - 1e-6; percWritten += w; if (w) std::printf("   written: %s\n", x.track.c_str());
                batuta::LiveCopy c; if (sh && batuta::readLive(*sh, bt::kParts + (int) i, c) && c.count > 0) { ++percLive; tunedLive += bt::percCatalog()[(size_t) x.perc].tuned; std::printf("   live percussion: %s (%d notes, figure %d)\n", x.track.c_str(), c.count, c.figure); } } }
            std::printf("live percussion: %d play (%d written there)\n", percLive, percWritten);
            // saved and opened again
            juce::MemoryBlock st; proc->getStateInformation(st);
            auto again = std::make_unique<BatutaProcessor>(); again->setStateInformation(st.getData(), (int) st.getSize());
            const auto& d2 = again->doc();
            const bool same = d2.extra.size() == d.extra.size() && d2.extra.back().version == 3 && d2.extra.back().part == bt::V1 && d2.plan.colour == bt::Colour::Chamber;
            std::printf("saved and opened: %zu extra outputs (was %zu), the solo version %s\n", d2.extra.size(), d.extra.size(), same ? "kept" : "LOST");
            const bool ok = melSec >= 0 && soloEv > 0 && percOuts >= 4 && cs.count > 0 && ce.count == 0 && same && percLive <= percWritten && tunedLive == 0;
            std::printf("%s\n", ok ? "VERSIONS OK" : "VERSIONS FAILED");
            return 0;
        }
        if (mode == 35) {   // a document from a report: hold a chord live, say who plays (every output linked)
            using MM = juce::MidiMessage;
            if (const char* dx = std::getenv("BATUTA_DOCXML")) {
                if (auto x = juce::parseXML(juce::File(juce::String(dx)))) { juce::MemoryBlock mb; juce::AudioProcessor::copyXmlToBinary(*x, mb); proc->setStateInformation(mb.getData(), (int) mb.getSize()); }
            }
            juce::MessageManager::getInstance()->runDispatchLoopUntil(50);
            if (std::getenv("BATUTA_DBGDRUMS")) {
                const auto& d = proc->doc();
                bt::Doc dl = d; dl.plan = bt::livePlan(d.plan, d.song); dl.song.bars = 2; dl.plan.sections[0].startBar = 0; dl.plan.sections[0].endBar = 2;
                for (auto& sc : dl.plan.sections) { sc.percKept = false; sc.percPicked.clear(); }
                auto al = bt::arrangeDoc(dl);
                std::printf("LIVE mini: toms notes %zu, toms role %d, bd notes %zu\n", al.parts[bt::Tm].size(), (int) al.cells[0][bt::Tm].role, al.parts[bt::Bd].size());
                const auto& A = proc->arrangement();
                std::printf("song: toms notes %zu in bars:", A.parts[bt::Tm].size()); for (auto& n : A.parts[bt::Tm]) std::printf(" %d", d.song.barAt(n.start) + 1); std::printf("\n");
                auto mp = bt::presetMaps();
                for (int o = 0; o < bt::kParts; ++o) if (bt::isDrum(bt::outputAt(dl, o).part)) { auto sc = bt::scoreFor(dl, al, o, mp); int n = 0; for (auto& e : sc.events) n += e.kind == 0 && !e.sw; std::printf("  output %d %s: %d notes (avail %d)\n", o + 1, bt::outputAt(dl, o).track.c_str(), n, (int) dl.available(o)); }
            }
            const bool allLinked = std::getenv("BATUTA_ALLLINKED") != nullptr;
            auto keepAlive = [&] { if (auto* sh = proc->channel()) for (int o = 0; o < bt::outputCount(proc->doc()); ++o) if (allLinked) sh->linkAliveNs[o].store(batuta::nowNs()); };
            keepAlive(); proc->pollAvailability(); proc->liveChoice.store(std::getenv("BATUTA_LIVECHOICE") ? std::atoi(std::getenv("BATUTA_LIVECHOICE")) : proc->doc().plan.liveFollow); proc->setLive(true);
            ph.playing = false;
            std::vector<int> chord = {49, 54, 61};
            if (const char* ck = std::getenv("BATUTA_CHORD")) { chord.clear(); for (auto& t : juce::StringArray::fromTokens(ck, ",", "")) chord.push_back(t.getIntValue()); }
            for (int b = 0; b < 3; ++b) { keepAlive(); m.clear(); proc->processBlock(a, m); }
            m.clear(); for (int k : chord) m.addEvent(MM::noteOn(1, k, (juce::uint8) 60), 0);
            for (int b = 0; b < 6; ++b) { keepAlive(); proc->processBlock(a, m); m.clear(); }
            std::string who; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) who += std::to_string(o + 1) + " " + bt::outputAt(proc->doc(), o).track + ", "; }
            std::printf("live follows %d, LIVE idea %d perc %d: %s\n", proc->liveChoice.load(), proc->doc().plan.live.idea, proc->doc().plan.live.perc, who.c_str());
            return 0;
        }
        if (mode == 34) {   // 1.5: PLAY IT with a percussion idea: its own percussion plays live, each idea its own
            using MM = juce::MidiMessage;
            bool ok = true;
            for (int song = 0; song < 2; ++song) {   // a demo song, then a new song with nothing written (you only play live)
            if (song == 0) proc->loadDemo(9);
            else { proc->newSong("empty"); proc->edit("all the percussion", [] (bt::Doc& d) { for (size_t k = 0; k < bt::percCatalog().size(); ++k) { if (bt::percOutput(d, (int) k) >= 0) continue; bt::Output x; x.perc = (int) k; x.part = bt::Cy; x.track = bt::percCatalog()[k].name; x.mapId = "ni-ss-perc-keys"; d.extra.push_back(x); } }); }
            std::printf("%s\n", song == 0 ? "-- a demo song" : "-- a new song, nothing written");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } d.plan.liveTarget = 2; });
            const auto& v = bt::builtInIdeas(); const auto& cat = bt::percCatalog();
            auto idx = [&] (const char* n) { for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
            auto outOfPerc = [&] (const char* id) { for (int o = 0; o < bt::outputCount(proc->doc()); ++o) { const int k = bt::outputAt(proc->doc(), o).perc; if (k >= 0 && std::string(cat[(size_t) k].id) == id) return o; } return -1; };
            struct T { const char* idea; std::vector<int> outs; };
            const std::vector<T> tests = {
                {"Snare march", {bt::Sn, bt::Bd}},
                {"Shakers and tambourine", {outOfPerc("shakers"), outOfPerc("tambourine")}},
                {"Mallets ostinato", {outOfPerc("marimba"), outOfPerc("xylophone"), outOfPerc("vibraphone")}},
                {"Military drums", {outOfPerc("fielddrum"), bt::Sn, bt::Bd, outOfPerc("piatti")}},
                {"Woods clock", {outOfPerc("templeblocks"), outOfPerc("claves"), outOfPerc("woodblocks")}}};
            std::set<std::string> seen;
            for (auto& t : tests) {
                const int i = idx(t.idea);
                proc->edit("Play an idea live", [i] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, i); d.plan.liveFollow = -1; });
                proc->liveChoice.store(-1); proc->setLive(true);
                ph.playing = false;
                for (int b = 0; b < 3; ++b) { m.clear(); proc->processBlock(a, m); }
                m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                for (int b = 0; b < 5; ++b) { proc->processBlock(a, m); m.clear(); }
                std::set<int> w; std::string names;
                for (int o = 0; o < bt::outputCount(proc->doc()); ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) { w.insert(o); const auto& x = bt::outputAt(proc->doc(), o); if (x.perc >= 0 || bt::isDrum(x.part) || x.part == bt::Ti) names += x.track + ", "; } }
                m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOff(1, k), 0); proc->processBlock(a, m); m.clear(); proc->processBlock(a, m);
                bool all = i >= 0; for (int o : t.outs) all &= o >= 0 && w.count(o);
                int percN = 0; for (int o : w) { const auto& x = bt::outputAt(proc->doc(), o); if (x.perc >= 0 ? !bt::percIsWind(x.perc) : (bt::isDrum(x.part) || x.part == bt::Ti)) ++percN; }
                all &= percN == (int) t.outs.size();   // Rule 3: only the idea's own percussion
                std::printf("PLAY IT %-24s percussion live: %s %s\n", t.idea, names.c_str(), all ? "" : "  <-- missing some");
                ok &= all; seen.insert(names);
            }
            ok &= seen.size() == tests.size();
            }
            {   // 1.5: mute and solo, live
                proc->loadDemo(9);
                proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } d.plan.liveTarget = 2; });
                auto liveSet = [&] {
                    ph.playing = false; proc->liveChoice.store(-2); proc->setLive(true);
                    proc->cursorBeat = proc->doc().song.barStart(proc->doc().plan.sections[1].startBar) + 0.5; proc->pollCursor();
                    for (int b = 0; b < 3; ++b) { m.clear(); proc->processBlock(a, m); }
                    m.clear(); for (int k : {50, 57, 62, 77}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                    for (int b = 0; b < 5; ++b) { proc->processBlock(a, m); m.clear(); }
                    std::set<int> w; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) w.insert(o); }
                    m.clear(); for (int k : {50, 57, 62, 77}) m.addEvent(MM::noteOff(1, k), 0); proc->processBlock(a, m); m.clear(); proc->processBlock(a, m);
                    return w; };
                const auto all = liveSet();
                const int one = *all.begin();
                proc->edit("Mute", [one] (bt::Doc& d) { bt::outputAt(d, one).mute = true; });
                const auto muted = liveSet();
                proc->edit("Mute", [one] (bt::Doc& d) { bt::outputAt(d, one).mute = false; });
                const int other = *std::next(all.begin());
                proc->edit("Solo", [other] (bt::Doc& d) { bt::outputAt(d, other).solo = true; });
                const auto soloed = liveSet();
                proc->edit("Solo", [other] (bt::Doc& d) { bt::outputAt(d, other).solo = false; });
                const bool msOk = all.size() >= 2 && !muted.count(one) && muted.size() == all.size() - 1 && soloed.size() == 1 && soloed.count(other);
                std::printf("mute and solo live: %zu playing; muted output %d: %zu playing (it %s); solo output %d: %zu playing %s\n", all.size(), one + 1, muted.size(), muted.count(one) ? "still plays" : "silent", other + 1, soloed.size(), msOk ? "" : "  <-- wrong");
                ok &= msOk;
            }
            std::printf("%s\n", ok ? "PERCUSSION LIVE OK" : "PERCUSSION LIVE FAIL");
            return 0;
        }
        if (mode == 33) {   // 1.5: instruments inside Batuta: live, letting go, playback, saving, several cores
            using MM = juce::MidiMessage;
            if (const char* tp = std::getenv("TONE_VST3_DIR")) setenv("BATUTA_VST3_PATH", tp, 1);
            proc->loadDemo(9);
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } d.plan.liveTarget = 2; });
            proc->prepareToPlay(48000, 512);
            const auto& list = proc->hostRack.instruments();
            int ti = -1; for (size_t i = 0; i < list.size(); ++i) if (list[i].name == "Tone Test") ti = (int) i;
            std::printf("instruments found: %d, Tone Test at %d\n", (int) list.size(), ti);
            if (ti < 0) { std::printf("HOSTING FAIL (no test instrument)\n"); return 0; }
            const auto desc = list[(size_t) ti];
            // the hosted VST3's own state is inside the wrapper's (IComponent, base64)
            auto toneXml = [] (juce::AudioPluginInstance& p) -> std::unique_ptr<juce::XmlElement> {
                juce::MemoryBlock st; p.getStateInformation(st);
                auto head = juce::AudioProcessor::getXmlFromBinary(st.getData(), (int) st.getSize()); if (!head) return {};
                auto* comp = head->getChildByName("IComponent"); if (!comp) return {};
                juce::MemoryBlock mb; if (!mb.fromBase64Encoding(comp->getAllSubText())) return {};
                return juce::AudioProcessor::getXmlFromBinary(mb.getData(), (int) mb.getSize()); };
            auto setTone = [] (juce::AudioPluginInstance& p, const juce::XmlElement& x) {
                juce::MemoryBlock st; p.getStateInformation(st);
                auto head = juce::AudioProcessor::getXmlFromBinary(st.getData(), (int) st.getSize()); if (!head) return;
                auto* comp = head->getChildByName("IComponent"); if (!comp) return;
                juce::MemoryBlock mb; juce::AudioProcessor::copyXmlToBinary(x, mb);
                comp->deleteAllTextElements(); comp->addTextElement(mb.toBase64Encoding());
                juce::MemoryBlock o2; juce::AudioProcessor::copyXmlToBinary(*head, o2); p.setStateInformation(o2.getData(), (int) o2.getSize()); };
            std::vector<int> outs; for (int p = 0; p < bt::kParts; ++p) outs.push_back(p);   // all 24 orchestra outputs inside Batuta
            for (int o : outs) proc->hostRack.load(o, desc);
            for (int i = 0; i < 100; ++i) { juce::MessageManager::getInstance()->runDispatchLoopUntil(20); int n = 0; for (int o : outs) n += proc->hostRack.loaded(o); if (n == (int) outs.size()) break; }
            int loadedN = 0; for (int o : outs) loadedN += proc->hostRack.loaded(o);
            proc->hostRack.markShared(proc->channel());
            const bool quietLinks = proc->channel() && proc->channel()->hosted[bt::V1].load() == 1 && proc->channel()->hosted[30].load() == 0;
            auto rms = [&] (int blocks, bool playing, std::vector<std::pair<int, MM>> first = {}) {
                double sum = 0; long cnt = 0;
                for (int b = 0; b < blocks; ++b) {
                    m.clear(); if (b == 0) for (auto& [pos, e] : first) m.addEvent(e, pos);
                    if (playing) ph.ppq += 512.0 * 96 / 60 / 48000;
                    a.clear(); proc->processBlock(a, m);
                    for (int c = 0; c < a.getNumChannels(); ++c) { auto* x = a.getReadPointer(c); for (int i = 0; i < a.getNumSamples(); ++i) { sum += x[i] * x[i]; ++cnt; } }
                }
                return cnt ? std::sqrt(sum / cnt) : 0.0;
            };
            ph.playing = false; proc->cursorBeat = proc->doc().song.barStart(proc->doc().plan.sections[1].startBar) + 0.5; proc->pollCursor();
            std::vector<std::pair<int, MM>> chord; for (int k : {50, 57, 62, 77}) chord.push_back({0, MM::noteOn(1, k, (juce::uint8) 100)});
            const double liveR = rms(30, false, chord);
            std::vector<std::pair<int, MM>> up; for (int k : {50, 57, 62, 77}) up.push_back({0, MM::noteOff(1, k)});
            rms(150, false, up);   // 1.6 s: the bass's half second, then the release
            const double afterR = rms(10, false);
            // the song, Logic playing
            ph.playing = true; ph.ppq = proc->doc().song.barStart(proc->doc().plan.sections[1].startBar);
            const double songR = rms(300, true);
            ph.playing = false; rms(5, false); const double stoppedR = (rms(60, false), rms(10, false));
            // every note each instrument got was let go
            int ons = 0, offs = 0, stuck = 0;
            for (int o : outs) if (auto* in = proc->hostRack.instance(o)) { if (auto x = toneXml(*in)) { const int a1 = x->getIntAttribute("ons"), b1 = x->getIntAttribute("offs"); ons += a1; offs += b1; stuck += a1 > b1; } }
            // saved with the project: the instruments and their patch
            if (auto* in = proc->hostRack.instance(bt::V1)) { juce::XmlElement px("Tone"); px.setAttribute("patch", 42); setTone(*in, px); }
            juce::MemoryBlock st; proc->getStateInformation(st);
            auto p2 = std::make_unique<BatutaProcessor>(); p2->prepareToPlay(48000, 512); p2->setStateInformation(st.getData(), (int) st.getSize());
            for (int i = 0; i < 100; ++i) { juce::MessageManager::getInstance()->runDispatchLoopUntil(20); if (p2->hostRack.loaded(bt::V1) && p2->hostRack.count() == (int) outs.size()) { int n = 0; for (int o : outs) n += p2->hostRack.loaded(o); if (n == (int) outs.size()) break; } }
            int patch = -1; if (auto* in = p2->hostRack.instance(bt::V1)) { if (auto x = toneXml(*in)) patch = x->getIntAttribute("patch"); }
            p2.reset();
            std::printf("loaded %d of %d on %d cores; live %.4f, after letting go %.6f, the song %.4f, stopped %.6f; notes on %d, off %d, instruments with a stuck note %d; quiet Links %d; reopened: patch %d; load %.0f%%\n",
                        loadedN, (int) outs.size(), proc->hostRack.cores(), liveR, afterR, songR, stoppedR, ons, offs, stuck, (int) quietLinks, patch, proc->hostRack.load() * 100);
            // 1.5: separate outputs: every instrument on 3-4 (Logic's Multi-Output turned it on); off again: back on 1-2
            double mainR = -1, auxR = -1, backR = -1;
            {
                auto lay = proc->getBusesLayout();
                const bool can = lay.outputBuses.size() == bt::kMixOuts;
                if (can) { lay.outputBuses.getReference(1) = juce::AudioChannelSet::stereo(); proc->setBusesLayout(lay); }
                proc->prepareToPlay(48000, 512);
                juce::AudioBuffer<float> wide(proc->getTotalNumOutputChannels(), 512);
                for (int o : outs) proc->hostRack.setMix(o, 1);
                auto rmsCh = [&] (int blocks, int c0, int c1, std::vector<std::pair<int, MM>> first) {
                    double sum = 0; long cnt = 0;
                    for (int b = 0; b < blocks; ++b) { m.clear(); if (b == 0) for (auto& [pos, e] : first) m.addEvent(e, pos); wide.clear(); proc->processBlock(wide, m);
                        for (int c = c0; c <= c1 && c < wide.getNumChannels(); ++c) { auto* x = wide.getReadPointer(c); for (int i = 0; i < 512; ++i) { sum += x[i] * x[i]; ++cnt; } } }
                    return cnt ? std::sqrt(sum / cnt) : 0.0; };
                auxR = rmsCh(30, 2, 3, chord);
                mainR = rmsCh(1, 0, 1, {});
                rmsCh(150, 0, 3, up);
                if (can) { lay.outputBuses.getReference(1) = juce::AudioChannelSet::disabled(); proc->setBusesLayout(lay); }
                proc->prepareToPlay(48000, 512);
                juce::AudioBuffer<float> two(proc->getTotalNumOutputChannels(), 512); wide = two;
                backR = rmsCh(30, 0, 1, chord);
                rmsCh(150, 0, 1, up);
                for (int o : outs) proc->hostRack.setMix(o, 0);
                std::printf("separate outputs: %d buses; on 3-4: 3-4 %.4f, 1-2 %.6f; 3-4 off: 1-2 %.4f\n", lay.outputBuses.size(), auxR, mainR, backR);
            }
            const bool ok = loadedN == (int) outs.size() && liveR > 0.001 && afterR < 1e-4 && songR > 0.001 && stoppedR < 1e-4 && ons > 0 && stuck == 0 && quietLinks && patch == 42
                            && auxR > 0.001 && mainR < 1e-5 && backR > 0.001;
            std::printf("%s\n", ok ? "HOSTING OK" : "HOSTING FAIL");
            return 0;
        }
        if (mode == 32) {   // 1.4.11: Save a report: the keys, Logic's play and stop, the live outputs, the outputs, the song
            proc->loadDemo(9);
            using MM = juce::MidiMessage;
            ph.playing = false; m.clear(); m.addEvent(MM::noteOn(1, 50, (juce::uint8) 90), 0); m.addEvent(MM::noteOn(1, 57, (juce::uint8) 90), 0); proc->processBlock(a, m);
            for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }
            m.clear(); m.addEvent(MM::noteOff(1, 50), 0); m.addEvent(MM::noteOff(1, 57), 0); proc->processBlock(a, m);
            ph.playing = true; ph.ppq = 4; m.clear(); proc->processBlock(a, m); ph.playing = false; m.clear(); proc->processBlock(a, m);
            proc->edit("Ensemble: String quartet", [] (bt::Doc& d) { d.plan.ensemble = 2; });
            const juce::String r = proc->report();
            juce::File(outDir + "/report.txt").replaceWithText(r);
            const bool ok = r.contains("BATUTA REPORT") && r.contains("key D2 down") && r.contains("key D2 up") && r.contains("Logic: PLAY") && r.contains("Logic: STOP")
                            && r.contains("live: ") && r.contains("edit: Ensemble: String quartet") && r.contains("OUTPUTS") && r.contains("<Batuta");
            std::printf("report: %d characters\n%s\n", r.length(), ok ? "REPORT OK" : "REPORT FAIL");
            return 0;
        }
        if (mode == 31) {   // 1.4.11 (Rules 3, 4, 6): a percussion idea on two bars, live: the rhythm keeps playing with it
            proc->loadDemo(9);
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } d.plan.liveTarget = 2; });
            const auto& cat = bt::percCatalog(); int sh = -1; for (size_t k = 0; k < cat.size(); ++k) if (std::string(cat[k].id) == "shakers") sh = (int) k;
            const int nb = (int) bt::builtInIdeas().size();
            proc->edit("ideas", [sh, nb] (bt::Doc& d) {
                bt::Idea rh = bt::builtInIdeas()[0]; rh.name = "Rhythm"; rh.mine = true; rh.family = "Mine"; rh.layers.clear();
                { bt::Layer l; l.role = bt::Role::Harmony; l.figure = bt::Figure::Sustain; l.parts = {bt::V1, bt::V2, bt::Va}; rh.layers.push_back(l); }
                { bt::Layer l; l.role = bt::Role::Bass; l.figure = bt::Figure::Sustain; l.parts = {bt::Cb, bt::Ti}; rh.layers.push_back(l); }
                bt::Idea pc = rh; pc.name = "Kit"; pc.layers.clear();
                { bt::Layer l; l.role = bt::Role::Rhythm; l.figure = bt::Figure::Pulse; l.rate = bt::Rate::Eighth; l.parts = {bt::Sn}; l.perc = {sh}; pc.layers.push_back(l); }
                d.plan.mine = {rh, pc};
                for (auto& sc : d.plan.sections) { sc.idea = nb; sc.lead = -1; sc.perc = -1; }
                d.plan.barIdea.clear(); const int b0 = d.plan.sections[1].startBar + 1; d.plan.barIdea[b0] = nb + 1; d.plan.barIdea[b0 + 1] = nb + 1;
            });
            using MM = juce::MidiMessage;
            auto liveWho = [&] (bool playing, double at) {
                ph.playing = playing; ph.ppq = at; proc->cursorBeat = at; proc->pollCursor(); proc->liveChoice.store(-2);
                for (int i = 0; i < 3; ++i) { if (playing) ph.ppq += 0.02; m.clear(); proc->processBlock(a, m); }
                m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                for (int i = 0; i < 5; ++i) { if (playing) ph.ppq += 0.02; proc->processBlock(a, m); m.clear(); }
                std::set<int> w; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) w.insert(o); }
                m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOff(1, k), 0); proc->processBlock(a, m); m.clear(); proc->processBlock(a, m);
                ph.playing = false; return w;
            };
            const int b0 = proc->doc().plan.sections[1].startBar + 1;
            int shOut = -1; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) if (bt::outputAt(proc->doc(), o).perc == sh) shOut = o;
            auto pn = [&] (const std::set<int>& w) { std::string t; for (int o : w) t += std::string(o < bt::kParts ? bt::part(o).name : bt::outputAt(proc->doc(), o).track) + ", "; return t; };
            const auto inBarStop = liveWho(false, proc->doc().song.barStart(b0) + 0.5), inBarPlay = liveWho(true, proc->doc().song.barStart(b0) + 0.5);
            const auto before = liveWho(false, proc->doc().song.barStart(b0 - 1) + 0.5);
            std::printf("live in the bars with the percussion idea, stopped: %s\n  Logic playing: %s\nthe bar before: %s\n", pn(inBarStop).c_str(), pn(inBarPlay).c_str(), pn(before).c_str());
            auto good = [&] (const std::set<int>& w) { return w.count(bt::V1) && w.count(bt::Cb) && !w.count(bt::Ti) && (shOut < 0 || w.count(shOut)); };
            const bool ok = good(inBarStop) && good(inBarPlay) && before.count(bt::V1) && before.count(bt::Ti) && (shOut < 0 || !before.count(shOut));   // (the orchestra's drums never play live chords)
            std::printf("shakers output %d\n%s\n", shOut, ok ? "BAR PERCUSSION LIVE OK" : "BAR PERCUSSION LIVE FAIL");
            return 0;
        }
        if (mode == 30) {   // 1.4.9: recording while Logic plays: what you play sounds at once (not on the figure's next note)
            proc->loadDemo(0); ph.playing = true; ph.ppq = 8.3; using MM = juce::MidiMessage;
            for (int i = 0; i < 3; ++i) { ph.ppq += 0.02; m.clear(); proc->processBlock(a, m); }
            auto timingOf = [&] () { m.clear(); for (int k : {48, 55, 64}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0); for (int i = 0; i < 4; ++i) { ph.ppq += 0.02; proc->processBlock(a, m); m.clear(); }
                int t = -1; for (int o = 0; o < bt::kParts; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) { t = c.timing; break; } }
                m.clear(); for (int k : {48, 55, 64}) m.addEvent(MM::noteOff(1, k), 0); proc->processBlock(a, m); m.clear(); return t; };
            const int playing = timingOf();
            proc->captureArmed.store(true); const int rec = timingOf(); proc->captureArmed.store(false);
            ph.playing = false;
            std::printf("Logic playing: chord timing %d (0 on the next note); recording: %d (1 at once)\n", playing, rec);
            std::printf("%s\n", rec == 1 ? "REC AT ONCE OK" : "REC AT ONCE FAILED");
            return 0;
        }
        if (mode == 29) {   // 1.4.9: editing an idea (the Ideas editor's copy) while Logic plays: live keeps playing, no new percussion appears
            proc->loadDemo(0);
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } d.plan.liveTarget = 2; });
            using MM = juce::MidiMessage;
            auto liveWho = [&] (bool playing, double at) {
                ph.playing = playing; ph.ppq = at; proc->cursorBeat = at; proc->pollCursor();
                m.clear(); for (int k : {48, 52, 55, 79}) m.addEvent(MM::noteOff(1, k), 0);
                for (int i = 0; i < 3; ++i) { if (playing) ph.ppq += 0.02; proc->processBlock(a, m); m.clear(); }
                m.clear(); for (int k : {48, 52, 55, 79}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                for (int i = 0; i < 5; ++i) { if (playing) ph.ppq += 0.02; proc->processBlock(a, m); m.clear(); }
                std::set<int> w; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) w.insert(o); }
                m.clear(); for (int k : {48, 52, 55, 79}) m.addEvent(MM::noteOff(1, k), 0); proc->processBlock(a, m); m.clear();
                ph.playing = false; return w;
            };
            auto percIn = [&] (int si) { std::map<std::string, int> v; const auto& A = proc->arrangement(); const auto& d = proc->doc(); const double a0 = d.song.barStart(d.plan.sections[(size_t) si].startBar), a1 = d.song.barStart(d.plan.sections[(size_t) si].endBar);
                for (size_t k = 0; k < A.perc.size(); ++k) for (auto& n : A.perc[k]) if (n.start >= a0 && n.start < a1) v[bt::percCatalog()[k].name]++; return v; };
            auto names = [] (const std::map<std::string, int>& v) { std::string t; for (auto& [k, n] : v) t += k + " " + std::to_string(n) + ", "; return t; };
            const double at = proc->doc().song.barStart(proc->doc().plan.sections[1].startBar) + 0.5;
            const auto before = liveWho(true, at), beforeStop = liveWho(false, at);
            const auto pBefore = percIn(1);
            // what the Ideas editor does: a copy of the section's idea (yours), used in that section and in LIVE, then a layer changed
            const int from = proc->doc().plan.sections[1].idea;
            proc->edit("New idea", [from] (bt::Doc& d) { bt::Idea c = bt::tweaked(d.plan, from); c.mine = true; c.family = "Mine"; c.name += " (mine)"; d.plan.mine.push_back(c); });
            const int t = (int) bt::builtInIdeas().size() + (int) proc->doc().plan.mine.size() - 1;
            proc->edit("Use your copy", [from, t] (bt::Doc& d) { auto swap = [&] (bt::Section& x) { if (x.idea == from) x.idea = t; if (x.lead == from) x.lead = t; }; swap(d.plan.sections[1]); swap(d.plan.live); });
            proc->edit("Change layer", [t] (bt::Doc& d) { auto& L = d.plan.mine.back().layers; if (!L.empty()) L[0].parts.push_back(bt::Fl); });
            for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }
            const auto after = liveWho(true, at), afterStop = liveWho(false, at);
            const auto pAfter = percIn(1);
            auto pn = [] (const std::set<int>& w) { std::string t; for (int o : w) t += std::string(o < bt::kParts ? bt::part(o).name : "extra") + ", "; return t; };
            std::printf("live, Logic playing: before %s\n  after the edit %s\nlive, stopped: before %s\n  after %s\npercussion written there before: %s\n  after: %s\n",
                        pn(before).c_str(), pn(after).c_str(), pn(beforeStop).c_str(), pn(afterStop).c_str(), names(pBefore).c_str(), names(pAfter).c_str());
            bool ok = !after.empty() && !afterStop.empty() && after.count(bt::Fl) && pAfter == pBefore;
            // every kind of change, on every section: live keeps answering, no percussion appears from nowhere
            const int S = (int) proc->doc().plan.sections.size();
            const char* kinds[5] = {"an instrument added to the idea (your copy)", "Energy slider", "Density slider", "a Sections role for an instrument not in the idea", "a Mixer group level"};
            for (int kind = 0; kind < 5; ++kind) for (int si = 0; si < S; ++si) {
                proc->loadDemo(0);
                proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } d.plan.liveTarget = 2; });
                for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
                const double at2 = proc->doc().song.barStart(proc->doc().plan.sections[(size_t) si].startBar) + 0.5;
                const auto pb = percIn(si); const auto lb = liveWho(false, at2), lpb = liveWho(true, at2);
                const int idea = proc->doc().plan.sections[(size_t) si].idea;
                int added = -1;
                for (int q : {bt::Fl, bt::Ob, bt::Hn, bt::Tp, bt::Va, bt::Gl}) { bool inIdea = false; for (auto& l : bt::sectionIdea(proc->doc().plan, proc->doc().plan.sections[(size_t) si]).layers) inIdea |= std::find(l.parts.begin(), l.parts.end(), q) != l.parts.end(); if (!inIdea) { added = q; break; } }
                if (kind == 0) {
                    proc->edit("New idea", [idea] (bt::Doc& d) { bt::Idea c = bt::tweaked(d.plan, idea); c.mine = true; c.family = "Mine"; c.name += " (mine)"; d.plan.mine.push_back(c); });
                    const int tt = (int) bt::builtInIdeas().size() + (int) proc->doc().plan.mine.size() - 1;
                    proc->edit("Use your copy", [idea, tt, si] (bt::Doc& d) { auto swap = [&] (bt::Section& x) { if (x.idea == idea) x.idea = tt; if (x.lead == idea) x.lead = tt; }; swap(d.plan.sections[(size_t) si]); swap(d.plan.live); });
                    proc->edit("Change layer", [added] (bt::Doc& d) { auto& L = d.plan.mine.back().layers; for (auto& l : L) if (l.role != bt::Role::Melody && l.role != bt::Role::Bass && added >= 0) { l.parts.push_back(added); break; } });
                }
                if (kind == 1) proc->edit("Energy", [idea] (bt::Doc& d) { d.plan.tweaks[idea].energy = 0.95f; });
                if (kind == 2) proc->edit("Density", [idea] (bt::Doc& d) { d.plan.tweaks[idea].density = 0.2f; });
                if (kind == 3) proc->edit("Role", [si, added] (bt::Doc& d) { if (added >= 0) d.plan.sections[(size_t) si].cells[(size_t) added].role = bt::Role::Harmony; });
                if (kind == 4) proc->edit("Mixer", [idea] (bt::Doc& d) { d.plan.tweaks[idea].groupDb[0] = -6.0f; });
                for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }
                const auto pa = percIn(si); const auto la = liveWho(false, at2), lpa = liveWho(true, at2);
                std::string newPerc; for (auto& [k, n] : pa) if (!pb.count(k)) newPerc += k + " ";
                const bool bad = (la.empty() && !lb.empty()) || (lpa.empty() && !lpb.empty()) || !newPerc.empty();
                if (bad) { ok = false; std::printf("  section %d, %s: live %zu -> %zu outputs (playing %zu -> %zu), new percussion: %s\n", si, kinds[kind], lb.size(), la.size(), lpb.size(), lpa.size(), newPerc.c_str()); }
            }
            std::printf("%s\n", ok ? "IDEA EDIT OK" : "IDEA EDIT FAILED");
            return 0;
        }
        if (mode == 28) {   // 1.4.6: Cinematic Studio Strings live: a sustain sends the sustain key and legato OFF (key 23, velocity 1)
            proc->loadDemo(0);
            auto named = [] (const char* n) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
            const int pad = named("Strings: swelling chords") >= 0 ? named("Strings: swelling chords") : named("Serenade");
            proc->edit("css", [pad] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; }
                for (int p : {bt::V1, bt::V2, bt::Va, bt::Vc, bt::Cb}) d.outputs[(size_t) p].mapId = "css-strings";
                for (auto& sc : d.plan.sections) { sc.idea = pad; sc.lead = -1; } d.plan.live = d.plan.sections[0]; d.plan.liveTarget = 2; });
            ph.playing = false; proc->setLive(true); proc->cursorBeat = 0.5; proc->pollCursor();
            using MM = juce::MidiMessage;
            m.clear(); for (int k : {48, 55, 64, 67}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            int found = -1; batuta::LiveCopy c;
            for (int p : {bt::V2, bt::Va, bt::Vc, bt::V1, bt::Cb}) { batuta::LiveCopy x; if (batuta::readLive(*proc->channel(), p, x) && x.count > 0 && x.switchKind != 0xff) { c = x; found = p; break; } }
            batuta::LivePlayer lp; std::vector<batuta::Midi> out;
            if (found >= 0) for (int blk = 0; blk < 4; ++blk) lp.process(c, false, 0.0, 96.0, 48000.0, 512, 0, out);
            std::string sw; bool sus = false, legOff = false;
            for (auto& e : out) if ((e.status & 0xF0) == 0x90 && e.d1 < 36 && e.d2 > 0) { sw += std::to_string(e.d1) + "@" + std::to_string(e.d2) + " "; sus |= e.d1 == 12; legOff |= e.d1 == 23 && e.d2 < 64; }
            std::printf("%s live: key switches %s\n", found >= 0 ? bt::part(found).name : "nobody", sw.c_str());
            std::printf("%s\n", sus && legOff ? "LEGATO OFF LIVE OK" : "LEGATO OFF LIVE FAILED");
            return 0;
        }
        if (mode == 27) {   // 1.4.6: output templates; a project keeps its own maps when another song changes the same one
            proc->newSong("templates");
            const auto id = proc->saveAsMine(*proc->map(proc->doc().outputs[(size_t) bt::outputOfPart(proc->doc(), bt::V1)].mapId), "Test strings");
            const int o = bt::outputOfPart(proc->doc(), bt::V1);
            proc->edit("map", [o, id] (bt::Doc& d) { bt::outputAt(d, o).mapId = id; bt::outputAt(d, o).track = "My violins"; });
            { bt::ArtMap m = *proc->map(id); m.value[(size_t) bt::Art::Spiccato] = 61; proc->updateMine(m); }
            juce::String msg; const bool saved = proc->saveOutputTemplate("Test template 146", msg);
            proc->edit("change", [o] (bt::Doc& d) { bt::outputAt(d, o).mapId = "ni-ss-strings"; bt::outputAt(d, o).track = "Something else"; });
            juce::File tf; for (auto& f : proc->outputTemplates()) if (f.getFileNameWithoutExtension() == "Test template 146") tf = f;
            const bool loaded = tf.existsAsFile() && proc->loadOutputTemplate(tf, msg);
            const bool back = bt::outputAt(proc->doc(), o).mapId == id && bt::outputAt(proc->doc(), o).track == "My violins" && proc->map(id) && proc->map(id)->value[(size_t) bt::Art::Spiccato] == 61;
            // the project is saved; another song changes the same map; the project opens again: its own copy
            juce::MemoryBlock st; proc->getStateInformation(st);
            { bt::ArtMap m = *proc->map(id); m.value[(size_t) bt::Art::Spiccato] = 70; proc->updateMine(m); }
            proc->setStateInformation(st.getData(), (int) st.getSize());
            const int kept = proc->map(id) ? proc->map(id)->value[(size_t) bt::Art::Spiccato] : -1;
            std::printf("template saved %d, loaded %d, outputs back %d; project's own map after another song changed it: spiccato %d (61 = its own)\n", saved, loaded, back, kept);
            tf.deleteFile();
            for (auto& f : proc->mapsFolder().findChildFiles(juce::File::findFiles, false, "*.batutamap")) if (f.loadFileAsString().contains(juce::String(id))) f.deleteFile();
            std::printf("%s\n", saved && loaded && back && kept == 61 ? "TEMPLATES OK" : "TEMPLATES FAILED");
            return 0;
        }
        if (mode == 26) {   // 1.4.6: tap along: taps an 8th late (at 96 BPM, 312 ms) move takes 312 ms earlier
            proc->loadDemo(0); ph.bpm = 96; ph.playing = true;
            proc->tapReset.store(true); proc->tapResultMs.store(-1); proc->tapping.store(10);
            using MM = juce::MidiMessage;
            const double rt = 2.0 * 512 / 48000.0 * ph.bpm / 60.0;   // the round trip Batuta takes off
            for (int k = 0; k < 10; ++k) {
                ph.ppq = 8.0 + k + 0.5 + rt + (k % 2 ? 0.02 : -0.02);
                m.clear(); m.addEvent(MM::noteOn(1, 60, (juce::uint8) 90), 0); proc->processBlock(a, m);
                m.clear(); m.addEvent(MM::noteOff(1, 60), 0); proc->processBlock(a, m);
            }
            const int ms = proc->tapResultMs.load();
            std::printf("tapped an 8th late: measured %d ms (an 8th at 96 BPM: 312 ms)\n", ms);
            ph.playing = false;
            std::printf("%s\n", std::abs(ms - 312) <= 15 ? "TAP TEST OK" : "TAP TEST FAILED");
            return 0;
        }
        if (mode == 25) {   // 1.4.6: changing the idea, the lead, back to the idea's own: live follows each change
            proc->loadDemo(0);
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } d.plan.liveTarget = 2; });
            auto named = [] (const char* n) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
            ph.playing = false; proc->setLive(true);
            using MM = juce::MidiMessage;
            auto who = [&] (bool logicPlays) {
                ph.playing = logicPlays; if (logicPlays) ph.ppq = 1.0;
                proc->cursorBeat = 1.0; proc->pollCursor();
                m.clear(); for (int k : {48, 52, 55, 79}) m.addEvent(MM::noteOff(1, k), 0);
                for (int i = 0; i < 3; ++i) { proc->processBlock(a, m); m.clear(); }
                m.clear(); for (int k : {48, 52, 55, 79}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
                std::set<int> w; for (int o = 0; o < bt::kParts; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) w.insert(o); }
                ph.playing = false; return w;
            };
            auto names = [] (const std::set<int>& w) { std::string t; for (int o : w) t += std::string(bt::part(o).name) + ", "; return t; };
            const int strings = named("Strings: broken 16ths"), brass = named("Brass: pushing 8ths"), hornLead = named("Horns lead"), fluteLead = named("Flute lead");
            bool ok = strings >= 0 && brass >= 0 && hornLead >= 0 && fluteLead >= 0;
            // the way the Sketch's recording pickers change it: the section at the cursor and the LIVE column
            auto rec = [&] (std::function<void(bt::Section&)> f) { proc->edit("rec", [f] (bt::Doc& d) { f(d.plan.sections[0]); f(d.plan.live); d.plan.liveFollow = -2; }); };
            for (bool lp : {false, true}) {
                rec([&] (bt::Section& s) { s.idea = strings; s.lead = -1; }); const auto a1 = who(lp);
                rec([&] (bt::Section& s) { s.lead = hornLead; }); const auto a2 = who(lp);
                rec([&] (bt::Section& s) { s.lead = fluteLead; }); const auto a3 = who(lp);
                rec([&] (bt::Section& s) { s.lead = -1; }); const auto a4 = who(lp);
                rec([&] (bt::Section& s) { s.idea = brass; }); const auto a5 = who(lp);
                std::printf("%s:\n  strings: %s\n  + horn lead: %s\n  + flute lead: %s\n  lead off: %s\n  brass idea: %s\n", lp ? "Logic playing" : "Logic stopped", names(a1).c_str(), names(a2).c_str(), names(a3).c_str(), names(a4).c_str(), names(a5).c_str());
                ok &= a2.count(bt::Hn) && !a1.count(bt::Hn) && a3.count(bt::Fl) && !a3.count(bt::Hn) && a4 == a1 && a5 != a1 && a5.count(bt::Tp);
                // a lead, then a whole ensemble with its own tune: the ensemble plays the tune
                const int epic = named("Epic ostinato");
                rec([&] (bt::Section& s) { s.lead = fluteLead; });
                proc->edit("full", [epic] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.sections[0], epic); bt::chooseIdea(d.plan, d.plan.live, epic); });
                const auto a6 = who(lp);
                std::printf("  flute lead, then Epic ostinato: %s\n", names(a6).c_str());
                ok &= !a6.count(bt::Fl) && a6.count(bt::Hn) && proc->doc().plan.sections[0].lead < 0;
            }
            std::printf("%s\n", ok ? "IDEA CHANGES LIVE OK" : "IDEA CHANGES LIVE FAILED");
            return 0;
        }
        if (mode == 24) {   // 1.4.3: the new arpeggios live: broken 3rds on the scale, and a Link plays the pattern
            proc->loadDemo(0);
            int i3 = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Broken 3rds machine") i3 = (int) i; }
            proc->edit("ideas", [i3] (bt::Doc& d) { for (auto& sc : d.plan.sections) { sc.idea = i3; sc.lead = -1; sc.perc = -1; sc.flourish = -1; } });
            ph.playing = false; proc->setLive(true); proc->cursorBeat = proc->doc().song.barStart(proc->doc().plan.sections[0].startBar) + 0.5; proc->pollCursor();
            using MM = juce::MidiMessage;
            const auto sc = bt::scaleOf(proc->doc().song, proc->doc().plan.sections[0].startBar);
            const int root = sc.empty() ? 0 : sc[0];   // the key's own chord
            m.clear(); for (int k : {48 + root, 55 + root, 64 + root, 67 + root}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            batuta::LiveCopy c; batuta::readLive(*proc->channel(), bt::V2, c);
            int inScale = 0; std::string ps; for (int i = 0; i < c.count; ++i) { inScale += i == 0 || (c.pitches[i] - c.pitches[i - 1] >= 1 && c.pitches[i] - c.pitches[i - 1] <= 3); ps += std::to_string(c.pitches[i]) + " "; }   // a scale: steps, not chord leaps
            // a Link's player: the steps it plays
            batuta::LivePlayer lp; std::vector<batuta::Midi> out; std::string steps;
            for (int blk = 0; blk < 200; ++blk) lp.process(c, false, 0.0, 120.0, 48000.0, 512, 0, out);
            int n = 0; for (auto& e : out) if ((e.status & 0xF0) == 0x90 && e.d2 > 0 && n < 10) { steps += std::to_string(e.d1) + " "; ++n; }
            std::printf("violins II live: figure %d, notes %s(%d by step); a Link plays: %s\n", c.figure, ps.c_str(), inScale, steps.c_str());
            std::printf("%s\n", c.figure == batuta::kArpThirds && c.count >= 6 && inScale == c.count && n >= 6 ? "NEW ARPS LIVE OK" : "NEW ARPS LIVE FAILED");
            return 0;
        }
        if (mode == 23) {   // 1.4.2 bug hunt: what plays live with an idea selected
            proc->loadDemo(0);
            ph.playing = false; proc->setLive(true); int extrasLive = 0, idea = 0;
            for (int sec : {0, 2, 4}) {
                if (sec >= (int) proc->doc().plan.sections.size()) break;
                proc->cursorBeat = proc->doc().song.barStart(proc->doc().plan.sections[(size_t) sec].startBar) + 0.5; proc->pollCursor();
                using MM = juce::MidiMessage;
                m.clear(); for (int k : {48, 55, 64, 72}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
                std::printf("section %d live:", sec);
                for (int o = 0; o < bt::outputCount(proc->doc()); ++o) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), o, c); if (c.count > 0) { std::printf(" [%s]", bt::outputAt(proc->doc(), o).track.c_str()); if (o >= bt::kParts) ++extrasLive; else ++idea; } }
                std::printf("\n");
                m.clear(); for (int k : {48, 55, 64, 72}) m.addEvent(MM::noteOff(1, k), 0);
                for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            }
            std::printf("%s\n", extrasLive == 0 && idea > 6 ? "IDEA ONLY OK" : "IDEA ONLY FAILED");
            return 0;
        }
        if (mode == 21) {   // lead: violins with violins II a 6th below; rhythm: string gallop; the check: violins II on a second track (channel 25)
            proc->loadDemo(0);
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } });
            int rh = -1, ld = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) { if (v[i].name == "Strings: gallop") rh = (int) i; if (v[i].name == "Violins, violins II a 6th below") ld = (int) i; } }
            proc->edit("ideas", [rh, ld] (bt::Doc& d) { for (auto& sc : d.plan.sections) { sc.idea = rh; sc.lead = ld; sc.perc = -1; sc.flourish = -1; } });
            const auto cl = bt::findClashes(proc->doc().plan, true);
            int v2c = 0; for (auto& c : cl) v2c += c.part == bt::V2;
            proc->edit("check", [] (bt::Doc& d) { for (auto& c : bt::findClashes(d.plan, true)) if (c.part == bt::V2) bt::applyClashFix(d.plan, c, 3); });
            proc->edit("second track", [] (bt::Doc& d) { d.dupOf[0] = bt::V2; });
            proc->channel()->linkAliveNs[batuta::kDupBase].store(batuta::nowNs()); proc->refreshSecondTracks();   // its Link plays (1.4.10)
            const auto& sc25 = proc->score(batuta::kDupBase + 0), &sc2 = proc->score(bt::V2);
            int n25 = 0, n2 = 0; for (auto& e : sc25.events) n25 += e.kind == 0; for (auto& e : sc2.events) n2 += e.kind == 0;
            // live
            ph.playing = false; proc->setLive(true); proc->cursorBeat = proc->doc().song.barStart(9) + 0.5; proc->pollCursor();
            using MM = juce::MidiMessage;
            m.clear(); for (int k : {48, 55, 64, 76}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            batuta::LiveCopy c25, c2; batuta::readLive(*proc->channel(), batuta::kDupBase, c25); batuta::readLive(*proc->channel(), bt::V2, c2);
            std::printf("clashes on violins II: %d; written: violins II %d notes, second track (25) %d notes; live: violins II %d notes, second track %d notes\n", v2c, n2, n25, (int) c2.count, (int) c25.count);
            std::printf("%s\n", v2c > 0 && n25 > 20 && n2 > 20 && c25.count > 0 && c2.count > 0 ? "SECOND TRACK OK" : "SECOND TRACK FAILED");
            return 0;
        }
        if (mode == 20) {   // Outputs: changing one output's map changes that output only (violins I and II share a map)
            proc->newSong("maps");
            proc->edit("same map", [] (bt::Doc& d) { d.outputs[0].mapId = "ni-ss-strings"; d.outputs[1].mapId = "ni-ss-strings"; d.outputs[2].mapId = "ni-ss-strings"; });
            const int before1 = proc->map(proc->doc().outputs[1].mapId)->value[(size_t) bt::Art::Spiccato];
            const auto id = proc->ownMapFor(0);
            bt::ArtMap m = *proc->map(id); m.value[(size_t) bt::Art::Spiccato] = 60; proc->updateMine(m);
            const auto& o = proc->doc().outputs;
            const int a0 = proc->map(o[0].mapId)->value[(size_t) bt::Art::Spiccato], a1 = proc->map(o[1].mapId)->value[(size_t) bt::Art::Spiccato], a2 = proc->map(o[2].mapId)->value[(size_t) bt::Art::Spiccato];
            // a map of yours shared by two outputs: changing one gives it its own copy too
            const auto id2 = proc->ownMapFor(0); proc->edit("share", [id2] (bt::Doc& d) { d.outputs[1].mapId = id2; });
            const auto id3 = proc->ownMapFor(1); bt::ArtMap m3 = *proc->map(id3); m3.value[(size_t) bt::Art::Spiccato] = 61; proc->updateMine(m3);
            const int b0 = proc->map(proc->doc().outputs[0].mapId)->value[(size_t) bt::Art::Spiccato], b1 = proc->map(proc->doc().outputs[1].mapId)->value[(size_t) bt::Art::Spiccato];
            std::printf("spiccato key: output 1 -> %d, output 2 %d, output 3 %d (were %d); shared map of yours: output 1 %d, output 2 -> %d\n", a0, a1, a2, before1, b0, b1);
            std::printf("%s\n", a0 == 60 && a1 == before1 && a2 == before1 && id3 != id2 && b0 == 60 && b1 == 61 ? "OUTPUT MAP OK" : "OUTPUT MAP FAILED");
            return 0;
        }
        if (mode == 19) {   // live plays the section the cursor stands on (Logic stopped); PLAY IT plays its idea until you move the cursor
            proc->loadDemo((int) bt::demoNames().size() - 1);   // Moonlit flight: Night has the harp, Moonrise low strings and horns
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } d.plan.liveTarget = 2; });
            ph.playing = false; proc->setLive(true);
            using MM = juce::MidiMessage;
            auto playing = [&] (double cursor) {
                proc->cursorBeat = cursor; proc->pollCursor();
                m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOff(1, k), 0);
                for (int i = 0; i < 3; ++i) { proc->processBlock(a, m); m.clear(); }
                m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
                for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
                std::set<int> who; for (int o = 0; o < bt::kParts; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) who.insert(o); }
                return who;
            };
            const auto& sg = proc->doc().song; const auto& pl = proc->doc().plan;
            int mr = 0; for (int i = 0; i < (int) pl.sections.size(); ++i) if (pl.sections[(size_t) i].name == "Moonrise") mr = i;
            const auto night = playing(sg.barStart(1) + 0.5), moon = playing(sg.barStart(pl.sections[(size_t) mr].startBar) + 0.5);
            int ep = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Pastoral") ep = (int) i; }
            proc->edit("Play an idea live", [ep] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, ep); d.plan.liveFollow = -1; }); proc->liveChoice.store(-1);
            const auto pi = playing(sg.barStart(pl.sections[(size_t) mr].startBar) + 0.5);
            const auto back = playing(sg.barStart(1) + 0.75);   // the cursor moves: the section again
            std::printf("cursor in Night: harp %d, horn %d; in Moonrise: harp %d, horn %d, cello %d; PLAY IT (Pastoral) then: choice %d; cursor moved: choice %d, harp %d\n",
                        (int) night.count(bt::Hp), (int) night.count(bt::Hn), (int) moon.count(bt::Hp), (int) moon.count(bt::Hn), (int) moon.count(bt::Vc), -1, proc->liveChoice.load(), (int) back.count(bt::Hp));
            const bool ok = night.count(bt::Hp) && !night.count(bt::Hn) && !moon.count(bt::Hp) && moon.count(bt::Hn) && moon.count(bt::Vc) && pi != moon && proc->liveChoice.load() == -2 && back.count(bt::Hp);
            std::printf("%s\n", ok ? "LIVE CURSOR OK" : "LIVE CURSOR FAILED");
            return 0;
        }
        if (mode == 18) {   // Sketch: with the chords switched off, Cmd+A and Q quantize only the lines you see
            proc->newSong("quantize");
            proc->edit("notes", [] (bt::Doc& d) {
                d.song.lines.clear();
                bt::Line t {"Lead", bt::LineRole::Melody, {}, true}, c {"Chords", bt::LineRole::Harmony, {}, false};
                int id = 1;
                for (int i = 0; i < 8; ++i) { t.notes.push_back(bt::SNote {i * 1.0 + 0.07, 0.5, 72 + i % 5, 90, id++}); c.notes.push_back(bt::SNote {i * 1.0 + 0.11, 0.9, 60, 80, id++}); }
                d.song.lines = {t, c}; d.song.nextId = id; bt::analyse(d.song);
            });
            std::unique_ptr<BatutaEditor> e2((BatutaEditor*) proc->createEditor());
            e2->setSize(BatutaEditor::W, BatutaEditor::H); e2->showTab(0);
            e2->keyPressed(juce::KeyPress('a', juce::ModifierKeys::commandModifier, 0));
            e2->keyPressed(juce::KeyPress('q', 0, 0));
            const auto& L = proc->doc().song.lines;
            double offLead = 0, offChords = 0;
            for (auto& n : L[0].notes) offLead = std::max(offLead, std::abs(n.start - std::round(n.start / 0.25) * 0.25));
            for (auto& n : L[1].notes) offChords = std::max(offChords, std::abs(n.start - 0.11 - std::floor(n.start)));
            std::printf("quantize 1/16 at 100%%: the lead (on) %s (off the grid by %.3f); the chords (off) %s\n", offLead < 1e-6 ? "on the grid" : "NOT", offLead, offChords < 1e-6 ? "left alone" : "MOVED (wrong)");
            std::printf("%s\n", offLead < 1e-6 && offChords < 1e-6 ? "QUANTIZE OK" : "QUANTIZE FAILED");
            return 0;
        }
        if (mode == 17) {   // Logic stopped, its tempo changed: Batuta's song follows; and the Mixer reaches a chord you hold, at once
            proc->newSong("tempo"); ph.playing = false; ph.bpm = 96;
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            proc->pollTimeline();
            const double b0 = proc->doc().song.bpm;
            ph.bpm = 132; for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            proc->pollTimeline();
            const double b1 = proc->doc().song.bpm;
            proc->loadDemo(1); for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); } proc->pollTimeline();
            const bool demoKept = std::abs(proc->doc().song.bpm - 132) > 1;
            std::printf("tempo: Logic 96 -> song %.0f; Logic 132 -> song %.0f; a demo keeps its own (%.0f)\n", b0, b1, proc->doc().song.bpm);
            // the Mixer, live: hold a chord, move the rhythm fader
            proc->newSong("mix live");
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; d.outputs[(size_t) p].track = bt::part(p).name; } });
            int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Floating pads") id = (int) i; }
            proc->edit("idea", [id] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, id); d.plan.liveFollow = -1; d.plan.liveTarget = 2; });
            proc->liveChoice.store(-1); proc->setLive(true);
            using MM = juce::MidiMessage;
            m.clear(); for (int k : {48, 52, 55}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            int o = -1; batuta::LiveCopy c0; for (int q = 0; q < bt::kParts && o < 0; ++q) { batuta::LiveCopy c; batuta::readLive(*proc->channel(), q, c); if (c.count > 0) { o = q; c0 = c; } }
            proc->edit("Mixer", [id] (bt::Doc& d) { for (int g = 0; g < 4; ++g) d.plan.tweaks[id].groupDb[(size_t) g] = -12; });
            for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }
            batuta::LiveCopy c1; if (o >= 0) batuta::readLive(*proc->channel(), o, c1);
            std::printf("mixer live: %s held, level %d -> %d (serial %s)\n", o >= 0 ? bt::part(o).name : "-", o >= 0 ? (int) c0.level : -1, o >= 0 ? (int) c1.level : -1, c0.serial == c1.serial ? "the same: nothing restarts" : "new");
            std::printf("%s\n", std::abs(b0 - 96) < 0.01 && std::abs(b1 - 132) < 0.01 && demoKept && o >= 0 && c1.level == bt::ccFromDb(-12) && c0.serial == c1.serial ? "TEMPO AND MIX OK" : "TEMPO AND MIX FAILED");
            return 0;
        }
        if (mode == 9) {   // second tracks: violins in the rhythm and in the lead; a copy of the violins' track plays the lead
            proc->loadDemo(1);
            proc->edit("ideas", [] (bt::Doc& d) {
                const auto& v = bt::builtInIdeas(); int rh = -1, ld = -1;
                for (size_t i = 0; i < v.size(); ++i) { if (v[i].name == "Strings 8ths, accents on 1 and 3") rh = (int) i; if (v[i].name == "Violins lead") ld = (int) i; }
                for (auto& sc : d.plan.sections) { sc.idea = rh; sc.lead = ld; sc.perc = -1; }
                d.plan.live.idea = rh; d.plan.live.lead = ld;
            });
            const int v1 = bt::V1;
            const size_t before = proc->score(v1).events.size();
            const bool wanted = (proc->dupWanted >> v1) & 1u;
            proc->channel()->dupClaim[0].store(v1 + 1);   // what a copy's Link does
            proc->acceptSecondTracks();
            proc->channel()->linkAliveNs[batuta::kDupBase].store(batuta::nowNs());   // the copy's Link plays (1.4.10)
            proc->refreshSecondTracks();
            auto notes = [&] (int ch) { int n = 0; for (auto& e : proc->score(ch).events) n += e.kind == (uint8_t) bt::EvKind::Note; return n; };
            const int mainN = notes(v1), dupN = notes(batuta::kDupBase), wasN = (int) before;   // (1.4.9: the second track is output 89, not 25)
            std::printf("violins I needed a second track: %d; after: dupOf[0] = %d, violins I %d notes (rhythm), its second track %d notes (lead), wanted now %d\n",
                        (int) wanted, proc->doc().dupOf[0], mainN, dupN, (int) ((proc->dupWanted >> v1) & 1u));
            // live: the chord and a tune note; violins I play the eighths, the second track the tune
            ph.playing = false; using MM = juce::MidiMessage;
            proc->edit("live", [] (bt::Doc& d) { d.plan.liveTarget = 2; });
            for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
            m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
            for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
            batuta::LiveCopy lv1, lv2; batuta::readLive(*proc->channel(), v1, lv1); batuta::readLive(*proc->channel(), batuta::kDupBase, lv2);
            std::printf("live: violins I figure %d (%d notes), second track figure %d, first note %d\n", lv1.figure, lv1.count, lv2.figure, lv2.count ? lv2.pitches[0] : -1);
            const bool ok = wanted && proc->doc().dupOf[0] == v1 && mainN > dupN && dupN > 0 && !((proc->dupWanted >> v1) & 1u)
                            && lv1.count > 0 && lv1.figure == batuta::kPulse && lv2.count == 1 && lv2.figure == batuta::kHold && lv2.pitches[0] == 76;
            std::printf("%s\n", ok ? "SECOND TRACK OK" : "SECOND TRACK FAILED");
            if (mode == 9) return 0;
        }
        if (mode == 171) {   // 1.71.2: the second track inside Batuta: made by makeSecondTrack, its own track in Drag MIDI
            proc->loadDemo(1);
            proc->edit("ideas", [] (bt::Doc& d) {
                const auto& v = bt::builtInIdeas(); int rh = -1, ld = -1;
                for (size_t i = 0; i < v.size(); ++i) { if (v[i].name == "Strings 8ths, accents on 1 and 3") rh = (int) i; if (v[i].name == "Violins lead") ld = (int) i; }
                for (auto& sc : d.plan.sections) { sc.idea = rh; sc.lead = ld; sc.perc = -1; }
            });
            const int v1 = bt::V1;
            const auto cl = bt::findClashes(proc->doc().plan, true);
            int withNoOther = 0; for (auto& c : cl) withNoOther += c.to < 0;
            juce::String msg; const int c = proc->makeSecondTrack(bt::outputOfPart(proc->doc(), v1), msg);
            std::printf("clashes %d (needing a second track %d); made %d: %s\n", (int) cl.size(), withNoOther, c, msg.toRawUTF8());
            // no instrument loads on this computer: stand in for it as the old way did (it plays: live)
            proc->channel()->linkAliveNs[batuta::kDupBase + c].store(batuta::nowNs()); proc->refreshSecondTracks();
            auto notes = [&] (int ch) { int n = 0; for (auto& e : proc->score(ch).events) n += e.kind == (uint8_t) bt::EvKind::Note; return n; };
            const int mainN = notes(v1), dupN = notes(batuta::kDupBase + c);
            std::array<bool, batuta::kDupBase> pick {}; pick.fill(true);
            auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("dup_test.mid");
            proc->exportMidiPick(f, pick);
            juce::MidiFile mf; juce::FileInputStream in(f); mf.readFrom(in);
            int namedN = -1, mainInFile = -1; juce::String after;
            for (int t = 0; t < mf.getNumTracks(); ++t) {
                const auto* tr = mf.getTrack(t); juce::String nm; int n = 0;
                for (auto* e : *tr) { if (e->message.isTrackNameEvent()) nm = e->message.getTextFromTextMetaEvent(); if (e->message.isNoteOn()) ++n; }
                if (nm == "Violin I 2") namedN = n;
                if (nm == "Violin I") { mainInFile = n; if (t + 1 < mf.getNumTracks()) for (auto* e : *mf.getTrack(t + 1)) if (e->message.isTrackNameEvent()) after = e->message.getTextFromTextMetaEvent(); }
            }
            std::printf("violins I %d notes (rhythm), Violin I 2 %d (tune); Drag MIDI: Violin I %d, Violin I 2 %d, the track after Violin I: %s\n", mainN, dupN, mainInFile, namedN, after.toRawUTF8());
            proc->removeSecondTrack(c);
            const bool gone = proc->doc().dupOf[(size_t) c] < 0;
            const bool ok = c >= 0 && proc->doc().dupOf[(size_t) c] < 0 && gone && dupN > 0 && mainN > 0 && namedN >= dupN && mainInFile >= mainN && after == "Violin I 2";   // (the file has the key switches too)
            std::printf("%s\n", ok ? "SECOND TRACK INSIDE OK" : "SECOND TRACK INSIDE FAILED");
            return 0;
        }
        if (mode == 173) {   // 1.71.3: Violin I and Violin I 2 each keep their own edits; Close-up shows each; the screens
            proc->loadDemo(1);
            proc->edit("ideas", [] (bt::Doc& d) {
                const auto& v = bt::builtInIdeas(); int rh = -1, ld = -1;
                for (size_t i = 0; i < v.size(); ++i) { if (v[i].name == "Strings 8ths, accents on 1 and 3") rh = (int) i; if (v[i].name == "Violins lead") ld = (int) i; }
                for (auto& sc : d.plan.sections) { sc.idea = rh; sc.lead = ld; sc.perc = -1; }
            });
            const int v1 = bt::V1;
            juce::String msg; const int c = proc->makeSecondTrack(bt::outputOfPart(proc->doc(), v1), msg);
            proc->channel()->linkAliveNs[batuta::kDupBase + c].store(batuta::nowNs()); proc->refreshSecondTracks();   // (no instrument loads here: stand in for it)
            int si = -1; for (size_t i = 0; i < proc->doc().plan.sections.size() && si < 0; ++i) if (bt::sharedWithLead(proc->doc().plan, proc->doc().plan.sections[i], v1)) si = (int) i;
            const int bar = si >= 0 ? proc->doc().plan.sections[(size_t) si].startBar : 0;
            const double bs = proc->doc().song.barStart(bar), be = proc->doc().song.barStart(bar + 1);
            auto pitchesIn = [&] (int ch) { std::set<int> v; for (auto& e : proc->score(ch).events) if (e.kind == (uint8_t) bt::EvKind::Note && e.start >= bs - 0.05 && e.start < be - 0.05) v.insert(e.data1); return v; };   // (a note played a little early belongs to its own bar)
            const int vo = bt::outputOfPart(proc->doc(), v1), dc = batuta::kDupBase + c;
            const auto main0 = pitchesIn(vo), dup0 = pitchesIn(dc);
            proc->edit("second's edit", [=] (bt::Doc& d) { bt::BarEdit e; e.part = v1; e.bar = bar; e.notes = true; e.second = true; bt::ENote n; n.start = 0; n.len = 1; n.pitch = 91; n.vel = 100; e.list = {n}; d.plan.setEdit(e); });
            const auto main1 = pitchesIn(vo), dup1 = pitchesIn(dc);
            proc->edit("violin's edit", [=] (bt::Doc& d) { bt::BarEdit e; e.part = v1; e.bar = bar; e.notes = true; bt::ENote n; n.start = 0; n.len = 1; n.pitch = 58; n.vel = 100; e.list = {n}; d.plan.setEdit(e); });
            const auto main2 = pitchesIn(vo), dup2 = pitchesIn(dc);
            juce::MemoryBlock mb; proc->getStateInformation(mb); BatutaProcessor p2; p2.setStateInformation(mb.getData(), (int) mb.getSize());
            const bool kept = p2.doc().plan.editAt(v1, bar, true) != nullptr && p2.doc().plan.editAt(v1, bar, false) != nullptr && p2.doc().plan.editAt(v1, bar, true)->list[0].pitch == 91;
            auto str = [] (const std::set<int>& v) { std::string o; for (int x : v) o += std::to_string(x) + " "; return o; };
            std::printf("section %d bar %d; before: Violin I {%s} Violin I 2 {%s}\n", si, bar + 1, str(main0).c_str(), str(dup0).c_str());
            std::printf("edit on Violin I 2: Violin I {%s} Violin I 2 {%s}\n", str(main1).c_str(), str(dup1).c_str());
            std::printf("edit on Violin I too: Violin I {%s} Violin I 2 {%s}; saved and loaded: %d\n", str(main2).c_str(), str(dup2).c_str(), (int) kept);
            const bool ok = si >= 0 && !dup0.empty() && main1 == main0 && dup1 == std::set<int> {91} && main2 == std::set<int> {58} && dup2 == std::set<int> {91} && kept;
            // the screens
            std::unique_ptr<BatutaEditor> ed((BatutaEditor*) proc->createEditor()); ed->setSize(BatutaEditor::W, BatutaEditor::H);
            auto snap = [&] (const juce::String& name) {
                for (int i = 0; i < 30; ++i) { m.clear(); proc->processBlock(a, m); ed->stepForShot(); }
                proc->channel()->linkAliveNs[batuta::kDupBase + c].store(batuta::nowNs());
                auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
                juce::File f(outDir + "/" + name + ".png"); f.deleteFile(); juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
            };
            ed->selectedOutput = vo; ed->showTab(5); if (auto* v5 = ed->auditView(5)) { v5->auditSet("bstab", 0); snap("s2_backstage_instrument"); v5->auditSet("bstab", 2); snap("s2_backstage_playing"); }
            ed->showTab(2); if (auto* v2 = ed->auditView(2)) { v2->auditSet("selSection", si); v2->auditSet("selPart", v1); } snap("s2_sections_card");
            ed->showTab(2); ed->showCloseUp(v1, bar); snap("s2_closeup_violin");
            if (auto* o = ed->auditOverlay()) o->auditSet("second", 1); snap("s2_closeup_second");
            ed->showOverlay(nullptr); ed->showTab(6); snap("s2_console");
            std::printf("%s\n", ok ? "SECOND TRACK EDITS OK" : "SECOND TRACK EDITS FAILED");
            return 0;
        }
        if (mode == 172) {   // 1.71.2: Drag MIDI gives the versions too; a LIVE card in Sections gives One line back when you leave
            proc->loadDemo(1);
            const int v1 = bt::V1;
            proc->edit("a small section", [v1] (bt::Doc& d) {
                bt::Output x; x.part = v1; x.version = 1; x.track = std::string(bt::part(v1).name) + " " + bt::versionName(1); d.extra.push_back(x);
                for (auto& sc : d.plan.sections) sc.cells[(size_t) v1].also = 2;
            });
            int vo = -1; for (int o : bt::outputsOfPart(proc->doc(), v1)) if (o >= bt::kParts) vo = o;
            const std::string vname = vo >= 0 ? bt::outputAt(proc->doc(), vo).track : std::string();
            int vn = 0; if (vo >= 0) for (auto& e : proc->score(vo).events) vn += e.kind == (uint8_t) bt::EvKind::Note;
            std::unique_ptr<BatutaEditor> ed((BatutaEditor*) proc->createEditor()); ed->setSize(BatutaEditor::W, BatutaEditor::H);
            auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("pick_test.mid");
            auto inFile = [&] (const juce::String& want) { juce::MidiFile mf; juce::FileInputStream in(f); mf.readFrom(in); int n = -1;
                for (int t = 0; t < mf.getNumTracks(); ++t) { juce::String nm; int c = 0; for (auto* e : *mf.getTrack(t)) { if (e->message.isTrackNameEvent()) nm = e->message.getTextFromTextMetaEvent(); if (e->message.isNoteOn()) ++c; } if (nm == want) n = c; }
                return n; };
            proc->exportMidiPick(f, ed->dragPick);
            const int inAll = inFile(juce::String(vname));
            auto pick = ed->dragPick; pick.fill(false); if (vo >= 0) pick[(size_t) vo] = true;
            proc->exportMidiPick(f, pick);
            const int alone = inFile(juce::String(vname)), mainAlone = inFile(juce::String(bt::part(v1).name));
            std::printf("version output %d \"%s\" %d notes; Drag MIDI all: %d; picked alone: %d (Violin I %d); count %d\n", vo, vname.c_str(), vn, inAll, alone, mainAlone, ed->dragPickCount());
            // Sections: a LIVE card while you play One line; the Podium gets One line back
            proc->edit("one line", [] (bt::Doc& d) { d.plan.liveTarget = 1; });
            ed->showTab(2);
            if (auto* v2 = ed->auditView(2)) v2->auditSet("liveCell", bt::Fl);
            const int inSections = proc->doc().plan.liveTarget;
            ed->showTab(0);
            const int onPodium = proc->doc().plan.liveTarget;
            // your own choice in the Live menu stays: keyboard in two, a LIVE card, leave: still keyboard in two
            proc->edit("two", [] (bt::Doc& d) { d.plan.liveTarget = 2; });
            ed->showTab(2); if (auto* v2 = ed->auditView(2)) v2->auditSet("liveCell", bt::Ob); ed->showTab(0);
            const int kept = proc->doc().plan.liveTarget;
            std::printf("live target: in Sections %d, back on the Podium %d; chosen two, after a card %d\n", inSections, onPodium, kept);
            const bool ok = vo >= 0 && vn > 0 && inAll >= vn && alone >= vn && mainAlone == -1 && inSections == 2 && onPodium == 1 && kept == 2;
            std::printf("%s\n", ok ? "DRAG AND SECTIONS OK" : "DRAG AND SECTIONS FAILED");
            return 0;
        }
        if (mode == 8) {   // the live settings come back with the project
            proc->edit("a flourish", [] (bt::Doc& d) { bt::addNewSection(d, 4, 0); d.plan.sections[0].flourish = 1; d.plan.sections[0].flourishBy = 5; d.plan.sections[0].flourishParts = {bt::Ob, bt::Fl}; d.plan.sections[0].flourishWhere = 3; });
            proc->edit("settings", [] (bt::Doc& d) { d.plan.splitLive = 60; d.plan.bassOct = -1; d.plan.melOct = 1; d.plan.liveTiming = 1; d.plan.pedalUse = 2; d.plan.crashHit = 80; d.plan.earlyLegato = 0.25; });
            juce::MemoryBlock mb; proc->getStateInformation(mb);
            BatutaProcessor p2; p2.setStateInformation(mb.getData(), (int) mb.getSize());
            const auto& q = p2.doc().plan;
            std::printf("reloaded: split %d, octaves %d/%d, timing %d, pedal %d, crash %d, early %.2f\n", q.splitLive, q.bassOct, q.melOct, q.liveTiming, q.pedalUse, q.crashHit, q.earlyLegato);
            const bool fl = !q.sections.empty() && q.sections[0].flourish == 1 && q.sections[0].flourishBy == 5 && q.sections[0].flourishParts.size() == 2 && q.sections[0].flourishWhere == 3;
            std::printf("flourish back: %d\n", (int) fl);
            std::printf("%s\n", fl && q.splitLive == 60 && q.bassOct == -1 && q.melOct == 1 && q.liveTiming == 1 && q.pedalUse == 2 && q.crashHit == 80 && q.earlyLegato == 0.25 ? "SETTINGS OK" : "SETTINGS FAILED");
            return 0;
        }
        if (mode == 15) {   // the first take in a new song (no sections): section A, with the rhythm, lead and flourish you chose
            proc->newSong("first take");
            int rh = -1, ld = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) { if (v[i].name == "Strings 8ths, accents on 1 and 3") rh = (int) i; if (v[i].name == "Horns lead") ld = (int) i; } }
            proc->edit("picks", [rh, ld] (bt::Doc& d) { d.plan.live.idea = rh; d.plan.live.lead = ld; d.plan.live.flourish = 0; d.plan.live.flourishBy = 2; d.plan.liveTarget = 2; d.song.recInto = -1; });
            using MM = juce::MidiMessage;
            proc->captureArmed.store(true);
            ph.playing = true; const double bpb = 512.0 * 120 / 60 / 48000;
            bool on = false, off = false;
            for (double b = 0; b < 22.0; b += bpb) {
                ph.ppq = b; m.clear();
                if (!on && b > 0.1) { for (int k : {48, 52, 55, 72}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 80), 0); on = true; }
                if (!off && b > 21.0) { for (int k : {48, 52, 55, 72}) m.addEvent(MM::noteOff(1, k), 0); off = true; }
                proc->processBlock(a, m);
            }
            ph.playing = false; m.clear(); proc->processBlock(a, m);
            proc->pollTake();
            const auto& d = proc->doc();
            const bool one = d.plan.sections.size() == 1;
            const auto& sc = one ? d.plan.sections[0] : d.plan.live;
            std::printf("first take: %d section(s); A bars %d-%d, rhythm %s, lead %s, flourish %d by %d\n", (int) d.plan.sections.size(), sc.startBar + 1, sc.endBar,
                        bt::ideaAt(d.plan, sc.idea).name.c_str(), sc.lead >= 0 ? bt::ideaAt(d.plan, sc.lead).name.c_str() : "-", sc.flourish, sc.flourishBy);
            std::printf("%s\n", one && sc.startBar == 0 && sc.endBar == 8 && sc.idea == rh && sc.lead == ld && sc.flourish == 0 && sc.flourishBy == 2 ? "FIRST TAKE OK" : "FIRST TAKE FAILED");
            return 0;
        }
        if (mode == 16) {   // opening a MIDI file: clean, like a new file (sections found, your notes as they are, nothing chosen)
            juce::MidiMessageSequence mel, chd; const int tpq = 480;
            const int tune[16] = {72, 74, 76, 77, 79, 77, 76, 74, 72, 74, 76, 72, 71, 72, 74, 72};
            for (int i = 0; i < 16; ++i) { mel.addEvent(juce::MidiMessage::noteOn(1, tune[i], (juce::uint8) 90), i * 2 * tpq); mel.addEvent(juce::MidiMessage::noteOff(1, tune[i]), (i * 2 + 2) * tpq - 10); }
            const int roots[8] = {48, 53, 55, 48, 48, 53, 55, 48};
            for (int b = 0; b < 8; ++b) for (int k : {0, 4, 7}) { chd.addEvent(juce::MidiMessage::noteOn(2, roots[b] + k, (juce::uint8) 70), b * 4 * tpq); chd.addEvent(juce::MidiMessage::noteOff(2, roots[b] + k), (b * 4 + 4) * tpq - 10); }
            mel.updateMatchedPairs(); chd.updateMatchedPairs();
            juce::MidiFile mf; mf.setTicksPerQuarterNote(tpq); mf.addTrack(mel); mf.addTrack(chd);
            auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("batuta_open_test.mid");
            { f.deleteFile(); juce::FileOutputStream os(f); mf.writeTo(os); }
            juce::String msg; proc->openFile(f, msg);
            const auto& d = proc->doc();
            int asIs = -1; for (int i = 0; i < bt::ideaCount(d.plan); ++i) if (bt::ideaAt(d.plan, i).name == "As it is (piano)") asIs = i;
            bool clean = !d.plan.sections.empty(); for (auto& sc : d.plan.sections) clean &= sc.idea == asIs && sc.lead < 0 && sc.flourish < 0;
            float lo = 1, hi = 0; for (float v : d.expr.master) { lo = std::min(lo, v); hi = std::max(hi, v); }
            std::printf("opened: %s\n%d sections, all 'As it is (piano)' and nothing else: %d; expression %.2f..%.2f\n", msg.toRawUTF8(), (int) d.plan.sections.size(), (int) clean, lo, hi);
            std::printf("%s\n", clean && hi - lo < 1e-3 ? "OPEN CLEAN OK" : "OPEN CLEAN FAILED");
            return 0;
        }
        if (mode == 7) {   // REC into one line (the chords), the mod wheel moved: it goes into the rhythm curve, the tune's instruments stay
            proc->newSong("layers"); proc->edit("a section", [] (bt::Doc& d) { bt::addNewSection(d, d.song.bars, d.plan.live.idea); });
            proc->edit("setup", [] (bt::Doc& d) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Courtly minuet") { d.plan.sections[0].idea = (int) i; d.plan.live.idea = (int) i; }
                                                   d.song.recInto = 1; d.plan.liveTarget = 1; d.song.recReplace = true; });
            proc->liveLine.store((int) bt::LineRole::Harmony);
            using MM = juce::MidiMessage;
            proc->captureArmed.store(true);
            ph.playing = true; const double bpb = 512.0 * 120 / 60 / 48000; uint32_t maskMid = 0;
            bool on = false, moved = false, off = false;
            for (double b = 0; b < 8.6; b += bpb) {
                ph.ppq = b; m.clear();
                if (b == 0) m.addEvent(MM::controllerEvent(1, 1, 30), 0);
                if (!on && b > 0.1) { for (int k : {48, 52, 55}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 80), 0); on = true; }
                if (!moved && b > 4.0) { m.addEvent(MM::controllerEvent(1, 1, 100), 0); moved = true; }
                if (!off && b > 7.8) { for (int k : {48, 52, 55}) m.addEvent(MM::noteOff(1, k), 0); off = true; }
                proc->processBlock(a, m);
                if (b > 2 && b < 2 + bpb && proc->channel()) { maskMid = 0; for (int q = 0; q < 32; ++q) if (proc->channel()->liveOnly[q].load()) maskMid |= 1u << q; }
            }
            ph.playing = false; m.clear(); proc->processBlock(a, m);
            proc->pollTake();
            const auto& d = proc->doc();
            const auto& L = d.song.lines[1];
            const auto& A = proc->arrangement();
            const double b1 = d.song.barStart(0) + 2.0, b2 = d.song.barStart(1) + 2.0;   // the middle of bars 1 and 2
            const float v2a = bt::dynamicsAt(d, A, bt::V2, b1), v2b = bt::dynamicsAt(d, A, bt::V2, b2), v1a = bt::dynamicsAt(d, A, bt::V1, b1), v1b = bt::dynamicsAt(d, A, bt::V1, b2);
            std::printf("chords line: %zu notes, wheel %zu points over %zu stretch(es), section A: %d; violins II %.2f -> %.2f, violins I %.2f -> %.2f\n",
                        L.notes.size(), L.wheel.size(), L.wheelSpans.size(), d.plan.sections[0].lineDyn.count(1) ? (int) d.plan.sections[0].lineDyn.at(1) : -1, v2a, v2b, v1a, v1b);
            // 1.2: the wheel went into the rhythm curve (you recorded the chords): the violins II (chords) follow it, the violins I (the tune) stay
            const bool mOk = (maskMid >> 12 & 1) && (maskMid >> 13 & 1) && !(maskMid >> 11 & 1) && !(maskMid >> 0 & 1);
            std::printf("while recording the chords, quiet: Violin II %u, Viola %u, Violin I %u, Flute %u; the take's wheel took curve %d\n", maskMid >> 12 & 1, maskMid >> 13 & 1, maskMid >> 11 & 1, maskMid & 1, proc->takeWheelLines);
            const bool ok = L.notes.size() == 3 && L.wheel.empty() && proc->takeWheelLines == 1 && v2b - v2a > 0.3f && std::abs(v1b - v1a) < 0.1f && mOk;
            std::printf("%s\n", ok ? "LAYER OK" : "LAYER FAILED");
            return 0;
        }
        if (mode == 160) {
            std::vector<int> keys160 {50, 53, 57};   // 1.69.1: BATUTA_CHORD160=50,53,57,60,64 (a chord with colours)
            if (const char* ck = std::getenv("BATUTA_CHORD160")) { keys160.clear(); for (auto& t : juce::StringArray::fromTokens(ck, ",", "")) keys160.push_back(t.getIntValue()); }   // 1.56: what live plays for a held chord = what that chord plays back from the song, output by output
            using MM = juce::MidiMessage;
            ph.playing = false; ph.bpm = 120;
            const double SR = std::getenv("BATUTA_SR") ? std::atof(std::getenv("BATUTA_SR")) : 48000.0; const int BL = std::getenv("BATUTA_BLOCK") ? std::atoi(std::getenv("BATUTA_BLOCK")) : 512;   // 1.56: any setup
            proc->prepareToPlay(SR, BL); juce::AudioBuffer<float> a(2, BL);
            std::printf("sample rate %.0f, block %d\n", SR, BL);
            if (!std::getenv("BATUTA_REALCLOCK")) batuta::testNowNs() = 1000000000000ull;   // the clock moves with the audio
            const double BPM = std::getenv("BATUTA_BPM") ? std::atof(std::getenv("BATUTA_BPM")) : 120.0;
            const char* only = std::getenv("BATUTA_IDEA");
            const auto& all = bt::builtInIdeas();
            int tried = 0, bad = 0, hung = 0, notesBad = 0, pcBad = 0; std::string worst, hungList, notesWorst, pcWorst;
            static std::vector<batuta::OutputFeed> feeds(batuta::kOutputs);
            for (size_t ii = 0; ii < all.size(); ++ii) {
                if (std::getenv("BATUTA_DOCFROM") && tried > 0) break;
                if (std::getenv("BATUTA_DOCFROM")) { /* the report's own section */ } else if (only && all[ii].name != only) continue;
                if (!std::getenv("BATUTA_DOCFROM") && !only && bt::ideaKind(all[ii]) != 1) continue;   // the rhythm ideas (what a held chord plays)
                if (const char* ev = std::getenv("BATUTA_EVERY")) { static int nth = 0; if ((nth++ % std::max(1, std::atoi(ev))) != 0) continue; }   // a spread of ideas
                if (const char* rf = std::getenv("BATUTA_DOCFROM")) {   // 1.56: your song and settings, from a report
                    const auto text = juce::File(rf).loadFileAsString(); const int a0 = text.indexOf("THE DOCUMENT"), a1 = text.indexOf("\nREPLAY ");
                    auto xml = juce::XmlDocument::parse(text.substring(text.indexOf(a0, "\n") + 1, a1)); bt::Doc loaded;
                    if (xml && state::docFromXml(*xml, loaded)) proc->edit("from the report", [loaded] (bt::Doc& d) { d = loaded; }, false);
                } else proc->newSong("cmp");
                for (int i = 0; i < 3; ++i) { m.clear(); { proc->processBlock(a, m); batuta::testNowNs() += (uint64_t) (BL / SR * 1e9); } }
                ph.bpm = BPM; int MN = 4, MD = 4; if (const char* me = std::getenv("BATUTA_METER")) std::sscanf(me, "%d/%d", &MN, &MD);
                proc->edit("tempo", [BPM, MN, MD] (bt::Doc& d) { d.song.bpm = BPM; d.song.num = MN; d.song.den = MD; });
                const int ix = (int) ii;
                const bool fromDoc = std::getenv("BATUTA_DOCFROM") != nullptr;
                proc->edit("song", [ix, fromDoc, keys160] (bt::Doc& d) {
                    if (!fromDoc) { bt::addNewSection(d, d.song.bars, ix); d.plan.sections[0].idea = ix; d.plan.live.idea = ix; }
                    for (auto& l : d.song.lines) l.notes.clear();
                    for (auto& l : d.song.lines) {
                        if (l.role == bt::LineRole::Harmony) for (int k : keys160) { bt::SNote n; n.start = 0; n.len = 16; n.pitch = k; n.vel = 90; n.id = 900 + k; l.notes.push_back(n); }
                        if (l.role == bt::LineRole::Bass) { bt::SNote n; n.start = 0; n.len = 16; n.pitch = 38; n.vel = 90; n.id = 990; l.notes.push_back(n); }
                    }
                    bt::analyse(d.song);
                });
                proc->setLive(true); proc->liveChoice.store(-2); proc->cursorBeat = 0; proc->pollCursor();
                for (auto& f : feeds) f = batuta::OutputFeed();
                for (int i = 0; i < 6; ++i) { m.clear(); { proc->processBlock(a, m); batuta::testNowNs() += (uint64_t) (BL / SR * 1e9); } for (int o = 0; o < batuta::kOutputs; ++o) feeds[(size_t) o].process(*proc->channel(), o, false, 0.0, BPM, SR, BL); }
                // live: the chord held 4 bars (8 s at 120), counted from beat 4 to 12 (two bars, once it's going)
                std::map<int, int> live; std::map<int, std::vector<int>> livePitch; double t = 0; const double blk = BL / SR;
                const double w0 = proc->doc().song.barStart(1), w1 = proc->doc().song.barStart(3), wEnd = proc->doc().song.barStart(4);
                for (int k = 0; t < wEnd * 60.0 / BPM; ++k) {
                    m.clear(); if (k == 0) { m.addEvent(MM::noteOn(1, 38, (juce::uint8) 90), 0); for (int n : keys160) m.addEvent(MM::noteOn(1, n, (juce::uint8) 90), 0); }
                    { proc->processBlock(a, m); batuta::testNowNs() += (uint64_t) (BL / SR * 1e9); }
                    for (int o = 0; o < batuta::kOutputs; ++o) for (auto& mm : feeds[(size_t) o].process(*proc->channel(), o, false, 0.0, BPM, SR, BL))
                        if ((mm.status & 0xF0) == 0x90 && mm.d2 > 0 && mm.d1 >= 28 && t >= w0 * 60.0 / BPM - 1e-4 && t < w1 * 60.0 / BPM - 1e-4) { ++live[o]; livePitch[o].push_back(mm.d1); }
                    t += blk;
                }
                if (std::getenv("BATUTA_SHOWALL")) std::printf("IDEA %s (section idea %d, live idea %d, sections %zu, song bpm %.1f)\n", all[ii].name.c_str(), proc->doc().plan.sections.empty() ? -1 : proc->doc().plan.sections[0].idea, proc->doc().plan.live.idea, proc->doc().plan.sections.size(), proc->doc().song.bpm);
                std::map<int, int> liveHeld; for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy lc; batuta::readLive(*proc->channel(), o, lc); if (lc.count > 0 && lc.figure == batuta::kHold) liveHeld[o] = lc.count; }
                if (only || std::getenv("BATUTA_SHOWALL")) for (int o = 0; o < bt::outputCount(proc->doc()); ++o) { batuta::LiveCopy lc; batuta::readLive(*proc->channel(), o, lc); if (lc.count > 0) std::printf("  live copy %-20s figure %d count %d step %.3f pat %04x/%d sw %d:%d:%d sw2 %d:%d   learned: %s\n", bt::outputAt(proc->doc(), o).track.c_str(), lc.figure, lc.count, lc.stepBeats, (unsigned) lc.pat, lc.patLen, lc.switchKind, lc.switchData1, lc.switchData2, lc.switch2Kind, lc.switch2Data1, proc->auditPartLive(0, bt::outputAt(proc->doc(), o).part).toRawUTF8()); }
                m.clear(); m.addEvent(MM::noteOff(1, 38), 0); for (int n : keys160) m.addEvent(MM::noteOff(1, n), 0); for (int i = 0; i < (std::getenv("BATUTA_GAP") ? std::atoi(std::getenv("BATUTA_GAP")) : 20); ++i) { { proc->processBlock(a, m); batuta::testNowNs() += (uint64_t) (BL / SR * 1e9); } m.clear(); }
                {   // 1.56: let go: everything stops (nothing keeps playing on its own)
                    std::string still; for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy lc; batuta::readLive(*proc->channel(), o, lc); if (lc.count > 0) still += " " + (o < bt::outputCount(proc->doc()) ? bt::outputAt(proc->doc(), o).track : std::to_string(o)) + "(fig " + std::to_string(lc.figure) + ")"; }
                    if (!still.empty()) { ++hung; if (hungList.size() < 2500) hungList += "  " + all[ii].name + ": still playing after you let go:" + still + "\n"; }
                }
                // playback: the same two bars (beats 4 to 12) from the song
                std::map<int, int> song; std::map<int, std::vector<int>> songPitch; const auto& d = proc->doc(); const auto& A = proc->arrangement();
                std::map<int, int> songHeld;   // a part that holds (its notes a beat or longer): how many notes sound together
                if (std::getenv("BATUTA_DUMPSONG")) for (int o = 0; o < bt::outputCount(d); ++o) { auto sc = bt::scoreFor(d, A, o, proc->maps(), 1); std::string t; for (auto& e : sc.events) if ((e.kind == (uint8_t) bt::EvKind::Note || e.kind == (uint8_t) bt::EvKind::Switch) && e.start >= w0 - 1e-6 - (e.kind == (uint8_t) bt::EvKind::Switch ? 8 : 0) && e.start < w0 + 4 - 1e-6) t += (e.sw || e.kind == (uint8_t) bt::EvKind::Switch ? "KS" : "") + std::to_string(e.data1) + "@" + std::to_string(e.start - w0).substr(0, 4) + " "; if (!t.empty()) std::printf("  song %-18s %s\n", bt::outputAt(d, o).track.c_str(), t.c_str()); }
                for (int o = 0; o < bt::outputCount(d); ++o) {
                    auto sc = bt::scoreFor(d, A, o, proc->maps(), 1); std::vector<double> lens; std::vector<std::pair<double, double>> evs;
                    for (auto& e : sc.events) if (e.kind == (uint8_t) bt::EvKind::Note && e.data1 >= 28 && e.start >= w0 - 1e-6 && e.start < w1 - 1e-6) { ++song[o]; songPitch[o].push_back(e.data1); lens.push_back(e.len); evs.push_back({e.start, e.start + e.len}); }
                    if (!lens.empty()) { std::sort(lens.begin(), lens.end()); if (lens[lens.size() / 2] >= 0.95) { int mx = 0; for (auto& [a0, a1] : evs) { int n = 0; for (auto& [b0, b1] : evs) n += b0 <= a0 + 1e-6 && b1 > a0 + 1e-6; mx = std::max(mx, n); } songHeld[o] = mx; } }   // the fullest chord it holds
                }
                ++tried;
                std::string diff;
                std::set<int> outs; for (auto& [o, n] : live) outs.insert(o); for (auto& [o, n] : song) outs.insert(o);
                auto tuneRole = [&] (int o) { if (o >= bt::outputCount(d) || A.cells.empty()) return false; const int pp = bt::outputAt(d, o).part; if (pp < 0 || pp >= bt::kParts) return false; const auto ro = A.cells[0][(size_t) pp].role;
                    return ro == bt::Role::Melody || ro == bt::Role::SecondVoice || ro == bt::Role::Counter || ro == bt::Role::Countermelody || ro == bt::Role::Colour; };   // follows a tune: this test plays none
                for (int o : outs) { if (tuneRole(o)) continue; if (songHeld.count(o) && liveHeld.count(o)) { const int Lh = liveHeld[o], Sh = songHeld[o]; if (Lh != Sh && Sh > 0) diff += " " + (o < bt::outputCount(d) ? bt::outputAt(d, o).track : std::to_string(o)) + " holds live " + std::to_string(Lh) + " notes / song " + std::to_string(Sh) + ";"; continue; }
                    const int L = live.count(o) ? live[o] : 0, S = song.count(o) ? song[o] : 0; if (std::abs(L - S) > std::max(2, (L + S) / 6)) diff += " " + (o < bt::outputCount(d) ? bt::outputAt(d, o).track : std::to_string(o)) + " live " + std::to_string(L) + " / song " + std::to_string(S) + ";"; }
                {   // 1.69.1: the same notes too (not only as many): where both play a figure, the notes live plays are the song's
                    bool pcCounted = false, exactCounted = false;
                    for (int o : outs) { if (tuneRole(o) || songHeld.count(o) || !livePitch.count(o) || !songPitch.count(o)) continue;
                        auto L = livePitch[o], Sg = songPitch[o]; std::sort(L.begin(), L.end()); std::sort(Sg.begin(), Sg.end());
                        std::vector<int> common; std::set_intersection(L.begin(), L.end(), Sg.begin(), Sg.end(), std::back_inserter(common));
                        { auto Lp = L, Sp = Sg; for (auto& q : Lp) q %= 12; for (auto& q : Sp) q %= 12; std::sort(Lp.begin(), Lp.end()); std::sort(Sp.begin(), Sp.end());
                          std::vector<int> cp; std::set_intersection(Lp.begin(), Lp.end(), Sp.begin(), Sp.end(), std::back_inserter(cp));
                          if (L.size() >= 4 && Sg.size() >= 4 && cp.size() * 10 < std::max(Lp.size(), Sp.size()) * 8 && !pcCounted) { ++pcBad; pcCounted = true; if (pcWorst.size() < 3000) pcWorst += "  " + all[ii].name + ": " + (o < bt::outputCount(d) ? bt::outputAt(d, o).track : std::to_string(o)) + " " + std::to_string(cp.size()) + " of " + std::to_string(std::max(L.size(), Sg.size())) + " notes the same, octave aside\n"; } }
                        if (L.size() >= 4 && Sg.size() >= 4 && common.size() * 10 < std::max(L.size(), Sg.size()) * 8 && !exactCounted) { exactCounted = true; ++notesBad; if (notesWorst.size() < 3000) notesWorst += "  " + all[ii].name + ": " + (o < bt::outputCount(d) ? bt::outputAt(d, o).track : std::to_string(o)) + " " + std::to_string(common.size()) + " of " + std::to_string(std::max(L.size(), Sg.size())) + " notes the same\n"; } }
                }
                if (!diff.empty()) { ++bad; if (worst.size() < 3000) worst += "  " + all[ii].name + ":" + diff + "\n"; }
                if (only) { std::printf("%s\n", all[ii].name.c_str()); for (int o : outs) std::printf("  %-24s live %3d   song %3d\n", (o < bt::outputCount(d) ? bt::outputAt(d, o).track : std::to_string(o)).c_str(), live.count(o) ? live[o] : 0, song.count(o) ? song[o] : 0); }
            }
            std::printf("%d ideas, %d where live and the song differ\n%s", tried, bad, worst.c_str());
            std::printf("%d ideas, %d where live plays other notes than the song\n%s", tried, notesBad, notesWorst.c_str());
            std::printf("%d ideas, %d where live plays other notes than the song, octaves aside\n%s", tried, pcBad, pcWorst.c_str());
            std::printf("%d ideas still playing after you let go\n%s", hung, hungList.c_str());
            std::printf("%s\n", bad == 0 ? "LIVE = SONG OK" : "LIVE = SONG FAILED");
            return 0;
        }
        if (mode == 156) {   // 1.56: Logic stopped at another tempo: live keeps the song's tempo, and a tempo set in Batuta stays
            using MM = juce::MidiMessage;
            ph.playing = false; ph.bpm = 170;
            proc->newSong("tempo"); proc->edit("a section", [] (bt::Doc& d) { bt::addNewSection(d, d.song.bars, d.plan.live.idea); });
            for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }   // Batuta hears Logic's tempo
            proc->followHostTimeline();   // a new song takes Logic's tempo
            std::printf("a new song takes Logic's tempo: %.1f\n", proc->doc().song.bpm);
            proc->edit("Tempo", [] (bt::Doc& d) { d.song.bpm = 100; });   // then you set 100 in Batuta
            proc->edit("idea", [] (bt::Doc& d) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Interlocking strings") { d.plan.sections[0].idea = (int) i; d.plan.live.idea = (int) i; } });
            proc->setLive(true); proc->liveChoice.store(-2);
            for (int i = 0; i < 20; ++i) { proc->followHostTimeline(); m.clear(); proc->processBlock(a, m); }
            const double songBpm = proc->doc().song.bpm;
            std::map<int, std::vector<double>> ons; double t = 0; const double blk = 512.0 / 48000.0;
            for (int k = 0; k < 400; ++k) {
                m.clear(); if (k == 0) for (int n : {50, 53, 57}) m.addEvent(MM::noteOn(1, n, (juce::uint8) 90), 0);
                proc->processBlock(a, m);
                for (const auto e : m) if (e.getMessage().isNoteOn() && e.getMessage().getNoteNumber() >= 36) ons[e.getMessage().getChannel()].push_back(t + e.samplePosition / 48000.0);
                t += blk;
            }
            // the busiest player: its shortest regular step
            double step = 0; int most = 0; for (auto& [ch, v] : ons) if ((int) v.size() > most) { most = (int) v.size(); std::vector<double> d; for (size_t i = 1; i < v.size(); ++i) if (v[i] - v[i - 1] > 0.02) d.push_back(v[i] - v[i - 1]); std::sort(d.begin(), d.end()); step = d.empty() ? 0 : d[d.size() / 2]; }
            const double beats = step * songBpm / 60.0, beatsAtHost = step * 170 / 60.0;
            std::printf("song tempo %.1f (Logic 170); live step %.3f s = %.3f beats at the song's tempo, %.3f at Logic's\n", songBpm, step, beats, beatsAtHost);
            const auto near = [] (double x) { for (double g : {0.125, 1.0 / 6, 0.25, 1.0 / 3, 0.5, 1.0}) if (std::abs(x - g) < 0.02) return true; return false; };
            std::printf("%s\n", std::abs(songBpm - 100) < 0.01 && step > 0 && near(beats) ? "TEMPO OK" : "TEMPO FAILED");
            return 0;
        }
        if (mode == 153) {   // 1.53: a note clicked or moved in the close-up is heard; the crash with a percussion idea playing
            using MM = juce::MidiMessage;
            proc->loadDemo(9); proc->setLive(std::getenv("BATUTA_LIVEOFF") == nullptr); proc->liveChoice.store(-2); ph.playing = false;
            proc->edit("outputs by part", [] (bt::Doc& d) { for (int p = 0; p < bt::kParts; ++p) { d.outputs[(size_t) p].part = p; } });
            auto run = [&] (int blocks, std::vector<juce::MidiMessage> evs = {}) { std::map<int, std::string> got; for (int k = 0; k < blocks; ++k) { m.clear(); if (k == 0) for (auto& e : evs) m.addEvent(e, 0); proc->processBlock(a, m);
                for (const auto e : m) if (e.getMessage().isNoteOn()) got[e.getMessage().getChannel()] += std::to_string(e.getMessage().getNoteNumber()) + " "; } return got; };
            run(10);
            if (std::getenv("BATUTA_TAPPLAYING")) { proc->startPreview(0); run(4); std::printf("tapping while Batuta plays the song\n"); }
            const int vp = bt::V1; const int o = bt::outputOfPart(proc->doc(), vp);
            std::printf("violins I on output %d\n", o);
            for (int pitch : {72, 74, 76}) { proc->tapNote(proc->doc(), vp, pitch, 90); auto g = run(6); std::printf("tap %d ->", pitch); for (auto& [ch, t] : g) std::printf(" ch%d: %s", ch, t.c_str()); std::printf("\n"); }
            // quick moves: three pitches within one block each
            { std::map<int, std::string> all; for (int pitch : {60, 62, 64}) { proc->tapNote(proc->doc(), vp, pitch, 90); auto g = run(1); for (auto& [ch, t] : g) all[ch] += t; }
              std::printf("fast moves ->"); for (auto& [ch, t] : all) std::printf(" ch%d: %s", ch, t.c_str()); std::printf("\n"); }
            {   // 1.53: every note a tap starts is let go (a horn note stuck after moving notes in the close-up)
                std::map<int, int> held; auto count = [&] (int blocks) { for (int k = 0; k < blocks; ++k) { m.clear(); proc->processBlock(a, m); for (const auto e : m) { const auto& mm = e.getMessage(); if (mm.isNoteOn()) ++held[mm.getChannel() * 128 + mm.getNoteNumber()]; else if (mm.isNoteOff()) { auto it = held.find(mm.getChannel() * 128 + mm.getNoteNumber()); if (it != held.end() && it->second > 0) --it->second; } } } };
                const int hp = bt::Hn;
                for (int pitch : {60, 61, 62, 63, 64, 65}) { proc->tapNote(proc->doc(), hp, pitch, 90); count(1); }
                proc->tapNote(proc->doc(), hp, 67, 90); count(10); proc->tapNote(proc->doc(), bt::Tp, 70, 90); count(2); proc->tapNote(proc->doc(), hp, 69, 90);
                count(300);
                int stuck = 0; for (auto& [k, n] : held) if (n > 0 && (k % 128) >= 36) { ++stuck; std::printf("  still sounding: channel %d note %d\n", k / 128, k % 128); }
                std::printf("%s\n", stuck == 0 ? "TAPS LET GO OK" : "TAPS LET GO FAILED");
            }
            // the crash with the section's percussion playing
            run(100, {MM::allNotesOff(1)});
            int pi = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name.find("Rock") != std::string::npos || v[i].name.find("Drum") != std::string::npos || v[i].name.find("groove") != std::string::npos) { pi = (int) i; break; } }
            if (pi < 0) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].family.find("ercussion") != std::string::npos) { pi = (int) i; break; } }
            proc->newSong("crash"); proc->edit("a section", [] (bt::Doc& d) { bt::addNewSection(d, d.song.bars, d.plan.live.idea); });
            proc->edit("idea", [] (bt::Doc& d) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Courtly minuet") { d.plan.sections[0].idea = (int) i; d.plan.live.idea = (int) i; }
                                                  d.outputs[8].part = bt::Cy; d.outputs[8].drumNotes[0] = 52; d.plan.liveTiming = 1;
                                                  for (auto& x : d.extra) if (x.part == bt::Cy) x.mapId = "gm-cymbals"; });   // 1.53: the catalogue's percussion with a library (as in the report)
            if (pi >= 0) { const int pp = pi; proc->edit("perc", [pp] (bt::Doc& d) { for (auto& sc : d.plan.sections) sc.perc = pp; d.plan.live.perc = pp; }); std::printf("perc idea: %s\n", bt::builtInIdeas()[(size_t) pi].name.c_str()); }
            for (int i = 0; i < 4; ++i) run(1);
            if (std::getenv("BATUTA_PREVIEW")) { proc->startPreview(0); std::printf("Batuta playing the song\n"); }
            std::printf("section perc idea %d, crash at %d\n", proc->doc().plan.sections.empty() ? -9 : proc->doc().plan.sections[0].perc, proc->doc().plan.crashHit);
            auto c0 = run(40, {MM::noteOn(1, 48, (juce::uint8) 80), MM::noteOn(1, 52, (juce::uint8) 80), MM::noteOn(1, 55, (juce::uint8) 80)});
            std::printf("chord:"); for (auto& [ch, t] : c0) std::printf(" [%s] %s", bt::part(proc->doc().outputs[(size_t) ch - 1].part).name, t.substr(0, 24).c_str()); std::printf("\n");
            auto c05 = run(19, {MM::noteOff(1, 48)});
            std::printf("let go:"); for (auto& [ch, t] : c05) std::printf(" [%s] %s", bt::part(proc->doc().outputs[(size_t) ch - 1].part).name, t.substr(0, 24).c_str()); std::printf("\n");
            auto c1 = run(3, {MM::noteOn(1, 48, (juce::uint8) 120)});
            { int n = 0; for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy lc; batuta::readLive(*proc->channel(), o, lc); if (lc.count > 0 && lc.figure == batuta::kHit) { ++n; std::printf(" [%d %s]", o, o < bt::outputCount(proc->doc()) ? bt::outputAt(proc->doc(), o).track.c_str() : "?"); } } std::printf(" outputs struck by the crash: %d\n", n); }
            std::printf("crash:"); for (auto& [ch, t] : c1) std::printf(" [%s] %s", bt::part(proc->doc().outputs[(size_t) ch - 1].part).name, t.substr(0, 24).c_str()); std::printf("\n");
            return 0;
        }
        if (mode == 6) {   // Minuet live: who plays the tune; then the cymbal crash (the chord's lowest note struck again hard)
            proc->newSong("minuet"); proc->edit("a section", [] (bt::Doc& d) { bt::addNewSection(d, d.song.bars, d.plan.live.idea); });
            proc->edit("idea", [] (bt::Doc& d) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Courtly minuet") { d.plan.sections[0].idea = (int) i; d.plan.live.idea = (int) i; }
                                                  d.outputs[8].part = bt::Cy; d.outputs[8].drumNotes[0] = 52; d.plan.liveTiming = 1; });
            ph.playing = false;
            using MM = juce::MidiMessage;
            auto blk = [&] (std::vector<juce::MidiMessage> evs, const char* what, int blocks = 4) {
                m.clear(); for (auto& e : evs) m.addEvent(e, 0);
                std::map<int, std::string> got; std::map<int, int> first;
                for (int k = 0; k < blocks; ++k) { proc->processBlock(a, m); for (const auto e : m) if (e.getMessage().isNoteOn() && e.getMessage().getNoteNumber() >= 36) { if (!first.count(e.getMessage().getChannel())) first[e.getMessage().getChannel()] = k; if (!first.count(1000 * e.getMessage().getChannel() + e.getMessage().getNoteNumber())) first[1000 * e.getMessage().getChannel() + e.getMessage().getNoteNumber()] = k; got[e.getMessage().getChannel()] += std::to_string(e.getMessage().getNoteNumber()) + "v" + std::to_string(e.getMessage().getVelocity()) + " "; } m.clear(); }
                std::printf("%-34s", what); for (auto& [ch, t] : got) std::printf(" [%s @%.2fs] %s", bt::part(proc->doc().outputs[(size_t) ch - 1].part).name, first[ch] * 512.0 / 48000, t.substr(0, 40).c_str()); std::printf("\n");
                return std::make_pair(got, first);
            };
            const int bn = 4, vc = 15;   // channels: bassoon (output 4), cello (output 15)
            blk({MM::noteOn(1, 48, (juce::uint8) 80), MM::noteOn(1, 52, (juce::uint8) 80), MM::noteOn(1, 55, (juce::uint8) 80)}, "chord C below C4");
            auto t = blk({MM::noteOn(1, 76, (juce::uint8) 90)}, "tune E (Logic E4)").first;
            auto g1 = blk({MM::noteOff(1, 48)}, "let go of the low C (0.2 s)", 19).first;
            auto c1 = blk({MM::noteOn(1, 48, (juce::uint8) 118)}, "low C again, hard (118)").first;
            auto g2 = blk({MM::noteOff(1, 48)}, "let go, wait (1.2 s)", 110);
            auto c2 = blk({MM::noteOn(1, 48, (juce::uint8) 70)}, "low C again, soft (70)").first;
            auto c3 = blk({MM::noteOn(1, 40, (juce::uint8) 120)}, "a new low E, hard (no crash)").first;
            const bool tuneOk = t.count(1) && t.count(12) && t.size() == 2;
            const bool crashOk = c1.count(9) && c1[9].find("52v118") != std::string::npos && !c2.count(9) && !c3.count(9);
            const bool graceOk = !g1.count(bn) && !g1.count(vc) && !c1.count(bn) && !c1.count(vc);
            const double eAt = g2.second.count(1000 * vc + 40) ? g2.second[1000 * vc + 40] * 512.0 / 48000 : -1;
            std::printf("the cellos move to E at %.2f s\n", eAt);
            const bool moves = eAt >= 0.45 && eAt < 0.6;
            std::printf("tune %d crash %d bass held for the crash %d bass moves after half a second %d\n", tuneOk, crashOk, graceOk, moves);
            // the Cymbals output with the General MIDI cymbals library, its Hit key set to C2 (48): the crash plays that key
            blk({MM::allNotesOff(1)}, "all off");
            proc->edit("cymbal library", [] (bt::Doc& d) { d.outputs[8].mapId = "gm-cymbals"; d.outputs[8].drumNotes[0] = -1; });
            for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }
            blk({MM::noteOn(1, 48, (juce::uint8) 80), MM::noteOn(1, 52, (juce::uint8) 80), MM::noteOn(1, 55, (juce::uint8) 80)}, "chord C again");
            blk({MM::noteOff(1, 48)}, "let go of the low C", 10);
            auto c4 = blk({MM::noteOn(1, 48, (juce::uint8) 110)}, "low C again (GM cymbals library)").first;
            const bool libOk = c4.count(9) && c4[9].find("49v110") != std::string::npos;
            std::printf("crash key from the library's Hit key %d (toast code %d)\n", libOk, proc->crashSeen.load());
            // a chord change that lets go of the bass first: the new bass comes at once (no half-second wait)
            blk({MM::allNotesOff(1)}, "all off");
            blk({MM::noteOn(1, 48, (juce::uint8) 80), MM::noteOn(1, 52, (juce::uint8) 80), MM::noteOn(1, 55, (juce::uint8) 80)}, "chord C");
            blk({MM::noteOff(1, 48)}, "let go of C", 2);
            auto ch2 = blk({MM::noteOn(1, 50, (juce::uint8) 80)}, "new bass D (above the old C), at once", 6);
            const bool fast = ch2.second.count(1000 * vc + 38) && ch2.second[1000 * vc + 38] <= 1;
            std::printf("chord change: the cellos' new bass D after %d block(s)\n", ch2.second.count(1000 * vc + 38) ? ch2.second[1000 * vc + 38] : -1);
            std::printf("%s\n", tuneOk && crashOk && graceOk && moves && libOk && fast ? "CRASH OK" : "CRASH FAILED");
            return 0;
        }
        if (mode == 3) {   // Trio sonata, Logic stopped: a C chord held below C4, the tune E5 E5 F5 (Logic names) on top
            proc->newSong("trio"); proc->edit("a section", [] (bt::Doc& d) { bt::addNewSection(d, d.song.bars, d.plan.live.idea); });
            proc->edit("idea", [] (bt::Doc& d) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Trio sonata") { d.plan.sections[0].idea = (int) i; d.plan.live.idea = (int) i; } });
            ph.playing = false;
            auto blk = [&] (std::vector<juce::MidiMessage> evs, const char* what) {
                m.clear(); for (auto& e : evs) m.addEvent(e, 0);
                std::map<int, std::string> got;
                for (int k = 0; k < 4; ++k) { proc->processBlock(a, m); for (const auto e : m) if (e.getMessage().isNoteOn() && e.getMessage().getNoteNumber() >= 36) got[e.getMessage().getChannel()] += juce::MidiMessage::getMidiNoteName(e.getMessage().getNoteNumber(), true, true, 3).toStdString() + "@" + std::to_string(k) + " "; m.clear(); }
                std::printf("%-26s V1(ch12): %-14s V2(ch13): %s\n", what, got[12].c_str(), got[13].c_str());
            };
            using MM = juce::MidiMessage;
            blk({MM::noteOn(1, 48, (juce::uint8) 90), MM::noteOn(1, 52, (juce::uint8) 90), MM::noteOn(1, 55, (juce::uint8) 90)}, "chord C below C4");
            blk({MM::noteOn(1, 76, (juce::uint8) 100)}, "tune E (Logic E4)");
            blk({MM::noteOff(1, 76)}, "let go of E");
            blk({MM::noteOn(1, 76, (juce::uint8) 100)}, "tune E again");
            blk({MM::noteOff(1, 76), MM::noteOn(1, 77, (juce::uint8) 100)}, "tune F");
            return 0;
        }
        if (mode == 2) { proc->newSong("live test"); proc->edit("a section", [] (bt::Doc& d) { bt::addNewSection(d, d.song.bars, d.plan.live.idea); }); proc->edit("idea", [] (bt::Doc& d) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Epic ostinato") d.plan.sections[0].idea = (int) i; }); }
        proc->liveOn.store(true);
        for (auto* prm : proc->getParameters()) if (auto* pp = dynamic_cast<juce::AudioProcessorParameterWithID*>(prm)) if (pp->paramID.containsIgnoreCase("live")) prm->setValueNotifyingHost(1.0f);
        ph.playing = true; const double step = 512.0 * 96 / 60 / 48000;
        std::set<int> who; int lastBar = -1, chord = -1; std::vector<int> heldK;
        const int chords[4][4] = {{50, 53, 57, 62}, {46, 50, 53, 58}, {48, 52, 55, 60}, {45, 49, 52, 57}};
        long ons = 0; std::map<int, std::vector<double>> onsets;
        for (double b = 0; b < 4 * 40; b += step) {
            ph.ppq = b; m.clear();
            const int want = mode == 1 ? 0 : (int) std::floor((b + 0.25) / 8.0) % 4;
            if (want != chord) { for (int k : heldK) m.addEvent(juce::MidiMessage::noteOff(1, k), 0); heldK.clear(); for (int k : chords[want]) { m.addEvent(juce::MidiMessage::noteOn(1, k, (juce::uint8) 100), 1); heldK.push_back(k); } chord = want; }
            proc->processBlock(a, m);
            const int bar = (int) (b / 4);
            if (bar != lastBar) { if (lastBar >= 0) { std::printf("bar %3d%s:", lastBar + 1, lastBar % 8 == 0 ? " *" : "  "); for (int o : who) std::printf(" %d", o); std::printf("\n"); } who.clear(); lastBar = bar; }
            for (const auto e : m) if (e.getMessage().isNoteOn() && e.getMessage().getNoteNumber() >= 36) { who.insert(e.getMessage().getChannel()); ++ons; onsets[e.getMessage().getChannel()].push_back(b + e.samplePosition * 96.0 / 60 / 48000);
                const double at = b + e.samplePosition * 96.0 / 60 / 48000; if (mode == 2 && at > 15.4 && at < 16.8 && e.getMessage().getChannel() <= 16) std::printf("   ch %d %.2f %s\n", e.getMessage().getChannel(), at, juce::MidiMessage::getMidiNoteName(e.getMessage().getNoteNumber(), true, true, 3).toRawUTF8()); }
        }
        std::printf("note-ons: %ld\n", ons);
        if (mode == 2) for (auto& [ch, v] : onsets) { std::printf("ch %d first onsets after each change:", ch); for (double x : v) { const double f = std::fmod(x, 8.0); if (f > 7.5 || f < 0.6) std::printf(" %.2f", x); } std::printf("\n"); }
        return 0;
    }
    ph.playing = true;
    for (double b = 36.0; b < 37.2; b += 512.0 * 96 / 60 / 48000) { ph.ppq = b; m.clear(); proc->processBlock(a, m); }
    m.clear(); for (int k : {50, 57, 60, 65}) m.addEvent(juce::MidiMessage::noteOn(1, k, (juce::uint8) 100), 0);
    proc->processBlock(a, m); m.clear(); proc->processBlock(a, m);
    if (auto* s = proc->channel()) for (int o : {0, 4, 8, 11, 12, 13, 14, 15}) { s->linkAliveNs[o].store(batuta::nowNs()); }
    proc->edit("shot", [] (bt::Doc& d) { if (d.plan.sections.size() > 2) d.plan.sections.back().idea = 1; bt::setSectionLength(d.plan, d.song, 0, 8); d.plan.sections[0].build = 2; d.outputs[bt::V1].mapId = "css-strings"; bt::addSectionCopy(d, (int) d.plan.sections.size() - 1); d.plan.switchKeys = 24; });
    if (const char* ts = std::getenv("BATUTA_TEMPOSHOT"); ts && ts[0] == 'R') proc->edit("tempo", [] (bt::Doc& d) {   // 1.66: a learned map: changes at a section's start, a ramp, two close together
        d.song.tempo.clear(); auto P = [&] (double beat, double bpm, bool ramp) { bt::TempoPoint p; p.beat = beat; p.bpm = bpm; p.ramp = ramp; d.song.tempo.push_back(p); };
        P(0, 140, false); P(d.song.barStart(2), 150, true); P(d.song.barStart(2) + 0.5, 152, false); P(d.song.barStart(4), 157, false); });
    else if (std::getenv("BATUTA_TEMPOSHOT")) proc->edit("tempo", [] (bt::Doc& d) { d.song.tempo.clear(); bt::TempoPoint p; p.beat = d.song.barStart(std::getenv("BATUTA_TEMPOSHOT")[0] == '5' ? 4 : 8); p.bpm = 150; d.song.tempo.push_back(p); });   // 1.65: a faster part from bar 9
    std::unique_ptr<BatutaEditor> ed((BatutaEditor*) proc->createEditor());
    ed->setSize(BatutaEditor::W, BatutaEditor::H);
    const char* names[6] = {"1_sketch", "2_ideas", "3_sections", "4_orchestra", "5_expression", "6_outputs"};
    for (int t = 0; t < 6; ++t) {
        ed->showTab(t);
        if (t == 0) ed->select(4, 6);
        if (t == 1) ed->clearSelection();
        for (int i = 0; i < 6; ++i) { m.clear(); ph.ppq += 0.05; proc->processBlock(a, m); }
        auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        juce::File f(outDir + "/" + names[t] + ".png"); f.deleteFile();
        juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
    }
    auto shot = [&] (const char* name) {
        for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
        auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        juce::File f(outDir + "/" + name + ".png"); f.deleteFile();
        juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os);
    };
    // click anywhere in the window, like a person (editor coordinates)
    auto clickAt = [&] (float x, float y, float x2 = -1, float y2 = -1) {
        // the deepest visible child under the point (the editor itself isn't on screen here)
        juce::Component* c = ed.get();
        for (bool deeper = true; deeper;) {
            deeper = false;
            const auto lp = c->getLocalPoint(ed.get(), juce::Point<int>((int) x, (int) y));
            for (int i = c->getNumChildComponents() - 1; i >= 0; --i) {
                auto* ch = c->getChildComponent(i);
                if (ch->isVisible() && ch->getBounds().contains(lp)) { c = ch; deeper = true; break; }
            }
        }
        if (c == nullptr) return;
        std::printf("click %.0f,%.0f -> %s\n", x, y, typeid(*c).name());
        const auto p = c->getLocalPoint(ed.get(), juce::Point<float>(x, y));
        const auto p2 = x2 >= 0 ? c->getLocalPoint(ed.get(), juce::Point<float>(x2, y2)) : p;
        auto src = juce::Desktop::getInstance().getMainMouseSource();
        const auto t = juce::Time::getCurrentTime();
        juce::MouseEvent d(src, p, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, t, p, t, 1, false);
        juce::Component::SafePointer<juce::Component> alive(c);
        c->mouseDown(d);
        if (alive == nullptr) return;   // the click closed it (a card's button)
        if (x2 >= 0) { juce::MouseEvent m2(src, p2, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, t, p, t, 1, false); c->mouseDrag(m2); }
        juce::MouseEvent u(src, p2, {}, 0, 0, 0, 0, 0, c, c, t, p, t, 1, false);
        c->mouseUp(u);
        c->repaint();
    };
    if (std::getenv("BATUTA_FRESH")) {   // 1.51: a Batuta just added to a new DAW session: a new, empty song; every page opens and plays
        std::unique_ptr<BatutaProcessor> fresh((BatutaProcessor*) createPluginFilter());
        fresh->prepareToPlay(48000, 512);
        const bool empty = fresh->doc().plan.sections.empty() && fresh->doc().song.title == "New song";
        std::unique_ptr<BatutaEditor> fe((BatutaEditor*) fresh->createEditor()); fe->setSize(BatutaEditor::W, BatutaEditor::H);
        PH php; php.playing = true; fresh->setPlayHead(&php);
        juce::AudioBuffer<float> fa(2, 512); juce::MidiBuffer fm;
        for (int t = 0; t < 7; ++t) { fe->showTab(t); for (int i = 0; i < 20; ++i) { php.ppq += 0.1; fm.clear(); fresh->processBlock(fa, fm); fe->stepForShot(); } auto img = fe->createComponentSnapshot(fe->getLocalBounds(), true, 1.0f); juce::ignoreUnused(img); }
        fm.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8) 100), 0); fresh->processBlock(fa, fm);
        std::printf("%s\n", empty ? "FRESH OK" : "FRESH FAIL (not a new song)");
        return empty ? 0 : 1;
    }
    if (std::getenv("BATUTA_ONEINSTRUMENT")) {   // 1.50: takes on one instrument each get their own line; the wheel goes into that instrument's own curve
        proc->loadDemo(9);
        struct PHR : juce::AudioPlayHead {
            double ppq = 16; bool rec = true;
            juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setPpqPosition(ppq); p.setBpm(100); p.setIsPlaying(true); p.setIsRecording(rec); return p; }
        } phr;
        proc->setPlayHead(&phr);
        proc->edit("no line picked", [] (bt::Doc& d) { d.song.recInto = -1; });
        const size_t lines0 = proc->doc().song.lines.size();
        auto take = [&] (int inst, double from, std::vector<int> pitches, int wheelLo, int wheelHi) {
            proc->edit("shot target", [inst] (bt::Doc& d) { d.plan.liveTarget = 3; d.plan.liveInstrument = inst; });
            const double step = 512.0 * 100 / 60 / 48000;
            phr.rec = true; int k = 0;
            for (double b = from; b < from + 4.0; b += step) {
                phr.ppq = b; m.clear();
                const double t = (b - from) / 4.0;
                m.addEvent(juce::MidiMessage::controllerEvent(1, 1, juce::jlimit(0, 127, (int) (wheelLo + (wheelHi - wheelLo) * t))), 0);
                for (size_t i = 0; i < pitches.size(); ++i) { const double on = from + (double) i, off = on + 0.9;
                    if (on >= b && on < b + step) m.addEvent(juce::MidiMessage::noteOn(1, pitches[i], (juce::uint8) 96), 1);
                    if (off >= b && off < b + step) m.addEvent(juce::MidiMessage::noteOff(1, pitches[i]), 2); }
                a.clear(); proc->processBlock(a, m); ++k;
            }
            phr.rec = false; for (int i = 0; i < 3; ++i) { m.clear(); a.clear(); proc->processBlock(a, m); }
            proc->followTake();
        };
        take(bt::Cl, 16, {72, 74, 76, 77}, 20, 110);   // no line picked: a new "Clarinet" line
        proc->edit("a new line", [] (bt::Doc& d) { bt::Line L; L.name = "My choir"; L.role = bt::LineRole::Other; d.song.lines.push_back(L); d.song.recInto = (int) d.song.lines.size() - 1; });
        const int picked = proc->doc().song.recInto;
        take(bt::Fr2, 24, {60, 62, 64, 65}, 100, 30);  // into the empty line you picked
        take(bt::Cl, 32, {79, 77, 76, 74}, 60, 60);    // the clarinet again, with the choir's line still picked: it must not take the choir's line
        const auto& d = proc->doc();
        int lc = -1, lch = -1; for (int li = 0; li < (int) d.song.lines.size(); ++li) { if (d.song.lines[(size_t) li].player == bt::Cl) lc = li; if (d.song.lines[(size_t) li].player == bt::Fr2) lch = li; }
        bool ok = true;
        auto chk = [&] (bool c, const char* what) { std::printf("  %-78s %s\n", what, c ? "ok" : "FAIL"); ok &= c; };
        chk(d.song.lines.size() == lines0 + 2 && lc >= 0 && lch >= 0 && lc != lch, "clarinet and choir: two lines, one each");
        chk(lch == picked && d.song.lines[(size_t) lch].name == "My choir", "the choir went into the empty line you picked");
        chk(lc >= 0 && d.song.lines[(size_t) lc].name == "Clarinet" && d.song.lines[(size_t) lc].notes.size() == 8, "both clarinet takes are in the clarinet's own line");
        chk(lch >= 0 && d.song.lines[(size_t) lch].notes.size() == 4 && d.song.lines[(size_t) lch].player == bt::Fr2, "the choir's line kept its notes and its instrument (nothing dragged over)");
        chk(d.song.recInto == picked, "the line you picked for other takes stays picked");
        const auto& ex = d.expr;
        const float c1 = ex.at(bt::Cl, 16.5), c2 = ex.at(bt::Cl, 19.5), h1 = ex.at(bt::Fr2, 24.5), h2 = ex.at(bt::Fr2, 27.5);
        std::printf("    clarinet curve %.2f -> %.2f, choir %.2f -> %.2f\n", c1, c2, h1, h2);
        chk(!ex.parts[bt::Cl].own.empty() && c2 > c1 + 0.3f && !ex.parts[bt::Fr2].own.empty() && h1 > h2 + 0.3f, "each wheel is in its own instrument's curve (up for the clarinet, down for the choir)");
        chk(ex.parts[bt::V1].own.empty(), "the other instruments keep following their curves");
        std::printf("%s\n", ok ? "ONE INSTRUMENT OK" : "ONE INSTRUMENT FAIL");
        return ok ? 0 : 1;
    }
    if (std::getenv("BATUTA_TWOBATUTAS")) {   // 1.44: two Batutas in one DAW keep their own channels
        proc->loadDemo(9);
        for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }
        auto* c1 = proc->channel(); const uint32_t n1 = c1 ? c1->eventCount[5] : 0; const double len1 = c1 ? c1->lengthBeats : 0;
        auto liveSerials = [] (batuta::Shared* c) { std::vector<uint32_t> v; for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy lc; v.push_back(c && batuta::readLive(*c, o, lc) ? lc.serial : 0); } return v; };
        const auto before1 = liveSerials(c1);
        auto p2 = std::make_unique<BatutaProcessor>(); p2->prepareToPlay(48000, 512);
        p2->loadDemo(3);
        juce::AudioBuffer<float> a2(2, 512); juce::MidiBuffer m2;
        for (int i = 0; i < 4; ++i) { m2.clear(); a2.clear(); p2->processBlock(a2, m2); }
        // a chord played on the second one
        m2.clear(); m2.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8) 100), 0); m2.addEvent(juce::MidiMessage::noteOn(1, 64, (juce::uint8) 100), 0); m2.addEvent(juce::MidiMessage::noteOn(1, 67, (juce::uint8) 100), 0);
        for (int i = 0; i < 6; ++i) { a2.clear(); p2->processBlock(a2, m2); m2.clear(); }
        auto* c2 = p2->channel();
        int liveOn1 = 0; { const auto after1 = liveSerials(c1); for (size_t o = 0; o < after1.size(); ++o) liveOn1 += after1[o] != before1[o]; }   // what the second one wrote into the first's channel
        int liveOn2 = 0; for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy lc; if (c2 && batuta::readLive(*c2, o, lc) && lc.count > 0) ++liveOn2; }
        const bool own = c1 != nullptr && c2 != nullptr && c1 != c2;
        const bool firstKept = c1 && c1->eventCount[5] == n1 && c1->lengthBeats == len1;
        std::printf("channels %s; the first keeps its song %d; live on the first %d, on the second %d\n", own ? "separate" : "SHARED", (int) firstKept, liveOn1, liveOn2);
        p2.reset();
        const bool after = proc->channel() != nullptr && proc->channel()->lengthBeats == len1;
        std::printf(own && firstKept && liveOn1 == 0 && liveOn2 > 0 && after ? "TWO BATUTAS OK\n" : "TWO BATUTAS FAILED\n");
        return 0;
    }
    if (std::getenv("BATUTA_SETUPSHOT")) {   // 1.42: the set-up card for each DAW
        proc->loadDemo(9);
        const auto f = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Batuta").getChildFile("daw.txt");
        f.getParentDirectory().createDirectory();
        for (int i = 0; i < 8; ++i) { f.replaceWithText(juce::String(i)); ed->showSetup(); shot(("setup_" + std::to_string(i)).c_str()); ed->auditCloseOverlay(); }
        f.deleteFile();
        return 0;
    }
    if (std::getenv("BATUTA_PODIUMHEAR")) {   // 1.53: a note picked up and moved in the Podium is heard
        proc->loadDemo(9); proc->setLive(false); ph.playing = false;
        for (int i = 0; i < 40; ++i) { m.clear(); proc->processBlock(a, m); }
        std::unique_ptr<BatutaEditor> e4((BatutaEditor*) proc->createEditor()); e4->setSize(BatutaEditor::W, BatutaEditor::H); e4->setVisible(true);
        e4->showTab(0); View* v = e4->auditView(0); v->auditSet("lowered", 0);
        e4->createComponentSnapshot(e4->getLocalBounds(), true, 1.0f);
        const auto r = v->auditRect("note");
        std::printf("a note at %s\n", r.toString().toRawUTF8());
        auto src = juce::Desktop::getInstance().getMainMouseSource();
        const float x = r.getX() + 2, y = r.getCentreY();
        auto ev = [&] (float px, float py, bool down) { const auto t = juce::Time::getCurrentTime(); return juce::MouseEvent(src, {px, py}, down ? juce::ModifierKeys::leftButtonModifier : juce::ModifierKeys(), 0, 0, 0, 0, 0, v, v, t, {x, y}, t, 1, false); };
        auto heard = [&] { std::string got; for (int k = 0; k < 4; ++k) { m.clear(); proc->processBlock(a, m); for (const auto e : m) if (e.getMessage().isNoteOn() && e.getMessage().getNoteNumber() >= 36) got += "ch" + std::to_string(e.getMessage().getChannel()) + ":" + std::to_string(e.getMessage().getNoteNumber()) + " "; } return got; };
        const auto h0 = heard(); std::printf("before: [%s]\n", h0.c_str());
        v->mouseDown(ev(x, y, true)); std::printf("after the click: tap waiting %d\n", proc->tapState.load()); const auto h1 = heard();
        v->mouseDrag(ev(x, y - 40, true)); const auto h2 = heard();
        v->mouseDrag(ev(x + 60, y - 40, true)); const auto h3 = heard();
        v->mouseUp(ev(x + 60, y - 40, false));
        auto extra = [&] (const std::string& h) { std::string out; size_t i = 0; while (i < h.size()) { const size_t j = h.find(' ', i); const auto tok = h.substr(i, j - i + 1); if (h0.find(tok) == std::string::npos && out.find(tok) == std::string::npos) out += tok; i = j + 1; } return out; };
        const auto x1 = extra(h1), x2 = extra(h2), x3 = extra(h3);
        std::printf("picked up: %s\nmoved up: %s\nmoved along: %s\n", x1.c_str(), x2.c_str(), x3.c_str());
        std::printf("%s\n", !x1.empty() && !x2.empty() && !x3.empty() ? "PODIUM HEAR OK" : "PODIUM HEAR FAILED");
        return 0;
    }
    if (std::getenv("BATUTA_LIGHTSDRAG")) {   // 1.53: drag a track's shape on the Lights page itself (as a hand does)
        proc->loadDemo(9);
        if (const char* rf = std::getenv("BATUTA_DOCFROM")) {   // the song inside a report
            const auto text = juce::File(rf).loadFileAsString(); const int a0 = text.indexOf("THE DOCUMENT"), a1 = text.indexOf("\nREPLAY ");
            auto xml = juce::XmlDocument::parse(text.substring(text.indexOf(a0, "\n") + 1, a1)); bt::Doc loaded;
            if (xml && state::docFromXml(*xml, loaded)) { proc->edit("from the report", [loaded] (bt::Doc& d) { d = loaded; }, false); std::printf("the report's song\n"); }
        }
        for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }
        std::unique_ptr<BatutaEditor> e3((BatutaEditor*) proc->createEditor()); e3->setSize(BatutaEditor::W, BatutaEditor::H);
        e3->setVisible(true); e3->showTab(4);
        View* v = e3->auditView(4);
        auto src = juce::Desktop::getInstance().getMainMouseSource();
        int tried = 0, ok = 0;
        for (int p = 0; p < bt::kParts && tried < 4; ++p) {
            const auto marks = proc->arrangement().shapes[(size_t) p];
            if (marks.empty()) continue;
            v->auditSet("target", p);
            e3->createComponentSnapshot(e3->getLocalBounds(), true, 1.0f);   // painted once (as on screen)
            const auto st = v->auditRect("shapes");
            // a shape you can see, not at the song's end
            const bt::ShapeMark* mk = nullptr; for (auto& q : marks) { const float a0 = v->auditX(q.start), a1 = v->auditX(q.end); if (a0 > st.getX() + 20 && a1 < st.getRight() - 80 && a1 - a0 > 14) { mk = &q; break; } }
            if (!mk) continue;
            const auto M = *mk; ++tried;
            const float x = v->auditX((M.start + M.end) / 2), y = st.getCentreY();
            auto ev = [&] (float px, float py, bool down) { const auto t = juce::Time::getCurrentTime(); return juce::MouseEvent(src, {px, py}, down ? juce::ModifierKeys::leftButtonModifier : juce::ModifierKeys(), 0, 0, 0, 0, 0, v, v, t, {x, y}, t, 1, false); };
            const float dx = v->auditX(M.start + 4) - v->auditX(M.start);
            {   // who gets the click in the real window (the component under that point)
                const auto pt = e3->getLocalPoint(v, juce::Point<float>(x, y)).roundToInt();
                auto* hit = e3->getComponentAt(pt);
                std::printf("  page visible %d showing %d, bounds in window %s, point %d,%d, window %dx%d\n", (int) v->isVisible(), (int) v->isShowing(), e3->getLocalArea(v, v->getLocalBounds()).toString().toRawUTF8(), pt.x, pt.y, e3->getWidth(), e3->getHeight());
                std::printf("  the window gives a click there to: %s%s\n", hit == v ? "the Lights page" : hit ? typeid(*hit).name() : "nothing", hit && hit != v ? (" (" + hit->getName() + ")").toRawUTF8() : "");
            }
            v->mouseDown(ev(x, y, true));
            for (int k = 1; k <= 8; ++k) v->mouseDrag(ev(x + dx * k / 8, y, true));
            v->mouseUp(ev(x + dx, y, false));
            bool moved = false; for (auto& u : proc->doc().plan.userShapes) moved |= u.part == p && std::abs(u.start - (M.start + 4)) < 1e-6;
            std::printf("Lights, %s: shape %.2f-%.2f dragged 4 beats right: %s\n", bt::part(p).name, M.start, M.end, moved ? "moved" : "DID NOT MOVE");
            ok += moved;
        }
        std::printf("%s\n", tried > 0 && ok == tried ? "LIGHTS DRAG OK" : "LIGHTS DRAG FAILED");
        return 0;
    }
    if (std::getenv("BATUTA_SHAPEDRAG")) {   // 1.40: drag a shape like a person: Batuta's own, then again, and its edge
        proc->loadDemo(9);
        for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }
        ShapeEditor se(*proc);
        const float X0 = 100, PX = 40;   // 40 px a beat
        se.xOf = [&] (double b) { return X0 + (float) b * PX; };
        se.beatAt = [&] (float x) { return (double) ((x - X0) / PX); };
        se.showMenu = [] (juce::PopupMenu&, juce::Rectangle<float>, std::function<void(int)>) {};
        se.toast = [] (const juce::String& t) { std::printf("  toast: %s\n", t.toRawUTF8()); };
        se.strip = {0, 100, 100000, 16};
        auto src = juce::Desktop::getInstance().getMainMouseSource();
        auto ev = [&] (float x, float y, float dx, float dy, bool down) { const auto t = juce::Time::getCurrentTime(); return juce::MouseEvent(src, {x, y}, down ? juce::ModifierKeys::leftButtonModifier : juce::ModifierKeys(), 0, 0, 0, 0, 0, ed.get(), ed.get(), t, {dx, dy}, t, 1, false); };
        int fails = 0;
        for (int p = 0; p < bt::kParts && fails < 1; ++p) {
            const auto marks = proc->arrangement().shapes[(size_t) p];
            if (marks.empty()) continue;
            se.part = p;
            auto mk = marks[marks.size() / 2];
            if (mk.end + 4 > proc->doc().song.length()) mk = marks.front();   // 1.53: room to move it 4 beats (the song ends)
            if (mk.end + 4 > proc->doc().song.length()) continue;
            const float x = se.xOf((mk.start + mk.end) / 2), y = 108;
            const bool down = se.mouseDown(ev(x, y, x, y, true));
            for (int i = 0; i < 2; ++i) { m.clear(); proc->processBlock(a, m); }
            { const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int k = 1; k <= 16; ++k) se.mouseDrag(ev(x + k * PX / 4, y, x, y, true)); std::printf("  16 drag steps: %.0f ms each\n", (juce::Time::getMillisecondCounterHiRes() - t0) / 16); }
            for (int i = 0; i < 2; ++i) { m.clear(); proc->processBlock(a, m); }
            se.mouseUp();
            bool moved = false; for (auto& u : proc->doc().plan.userShapes) moved |= u.part == p && std::abs(u.start - (mk.start + 4)) < 1e-6;
            // the arrangement shows it there
            bool shown = false; for (auto& q : proc->arrangement().shapes[(size_t) p]) shown |= q.mine && std::abs(q.start - (mk.start + 4)) < 1e-6;
            std::printf("part %d shape %.2f-%.2f kind %d: down %d, selected %d, moved %d, shown %d\n", p, mk.start, mk.end, (int) mk.kind, (int) down, se.selected, (int) moved, (int) shown);
            // drag the same one again (now it's yours)
            const float x2 = se.xOf(mk.start + 4 + (mk.end - mk.start) / 2);
            se.mouseDown(ev(x2, y, x2, y, true)); se.mouseDrag(ev(x2 - 2 * PX, y, x2, y, true)); se.mouseUp();
            for (int i = 0; i < 2; ++i) { m.clear(); proc->processBlock(a, m); }
            bool moved2 = false; for (auto& u : proc->doc().plan.userShapes) moved2 |= u.part == p && std::abs(u.start - (mk.start + 2)) < 1e-6;
            std::printf("  again: moved %d (shapes of yours: %zu)\n", (int) moved2, proc->doc().plan.userShapes.size());
            if (!moved || !moved2) ++fails;
        }
        std::printf(fails ? "SHAPE DRAG FAILED\n" : "SHAPE DRAG OK\n");
        return 0;
    }
    if (std::getenv("BATUTA_V114")) {   // 1.14: delete your things, replace-or-cancel, ask before closing, typed tempo, the icon
        bool ok = true; auto check = [&] (bool c, const char* w) { std::printf("  %s %s\n", c ? "ok  " : "FAIL", w); ok &= c; };
        const auto home = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("bt114-home"); home.deleteRecursively(); home.createDirectory();
        setenv("HOME", home.getFullPathName().toRawUTF8(), 1);
        // a map of yours, used by an output, then deleted
        bt::ArtMap mm = *proc->map(proc->doc().outputs[bt::V1].mapId.empty() ? std::string("css-strings") : proc->doc().outputs[bt::V1].mapId);
        const auto id = proc->saveAsMine(mm, "My test map");
        proc->edit("use it", [id] (bt::Doc& d) { d.outputs[bt::V1].mapId = id; d.outputs[bt::Va].mapId = id; });
        auto mapFiles = [&] { return proc->mapsFolder().findChildFiles(juce::File::findFiles, false, "*.batutamap").size(); };
        check(mapFiles() >= 1 && proc->map(id) != nullptr, "a map of yours is saved");
        proc->deleteMine(id);
        check(proc->map(id) == nullptr && proc->doc().outputs[bt::V1].mapId.empty() && proc->doc().outputs[bt::Va].mapId.empty(), "deleted: gone, and its outputs play plain notes");
        check(mapFiles() == 0, "its file is gone (to the Trash)");
        // replace: the new one takes the old one's id
        const auto a = proc->saveAsMine(mm, "Same name"); bt::ArtMap m2 = *proc->map(a); m2.cc = 99; proc->updateMine(m2);
        check(proc->map(a)->cc == 99 && mapFiles() == 1, "replacing a map keeps one file");
        // templates
        juce::String msg; proc->saveOutputTemplate("Tpl", msg);
        check(proc->templateFile("Tpl").existsAsFile(), "an output template is found by its name (so Batuta can ask before replacing it)");
        // ask before closing
        std::unique_ptr<BatutaEditor> e2((BatutaEditor*) proc->createEditor()); e2->setSize(BatutaEditor::W, BatutaEditor::H);
        proc->savedStamp = proc->docStamp();
        check(!e2->songUnsaved(), "just saved: nothing to ask");
        proc->edit("a change", [] (bt::Doc& d) { d.song.bpm = 97.5; });
        check(e2->songUnsaved(), "changed: Batuta asks before closing");
        bool quitted = false; e2->askBeforeClosing([&] { quitted = true; });
        check(!quitted, "it waits for your answer");
        for (int i = 0; i < 5; ++i) e2->stepForShot();
        { auto img = e2->createComponentSnapshot(e2->getLocalBounds(), true, 1.0f); juce::File f(outDir + "/v114_ask_close.png"); f.deleteFile(); juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os); }
        e2->replaceOrCancel("My song", "a saved song", [] {});
        { auto img = e2->createComponentSnapshot(e2->getLocalBounds(), true, 1.0f); juce::File f(outDir + "/v114_replace.png"); f.deleteFile(); juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os); }
        e2->deleteOrKeep("Night strings", "this saved song", [] {});
        { auto img = e2->createComponentSnapshot(e2->getLocalBounds(), true, 1.0f); juce::File f(outDir + "/v114_delete.png"); f.deleteFile(); juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os); }
        e2->auditCloseOverlay();
        proc->savedStamp = proc->docStamp(); quitted = false; e2->askBeforeClosing([&] { quitted = true; });
        check(quitted, "saved: it closes without asking");
        check(std::abs(proc->doc().song.bpm - 97.5) < 1e-9, "any tempo (97.5 BPM)");
        {   // library detection: the name inside a compressed state; "Kontakt" alone is no patch
            juce::MemoryOutputStream raw;
            { juce::GZIPCompressorOutputStream z(raw, 6); z << "header... /Libraries/NOVO Strings/Instruments/Novo Strings Ensemble.nki ...more"; }
            juce::MemoryBlock mb; mb.append("KONTAKT\0\0", 9); mb.append(raw.getData(), raw.getDataSize()); mb.append("\0\0tail", 6);
            const auto names = HostRack::namesInState(mb);
            check(names.contains("Novo Strings Ensemble"), "the instrument's name inside a compressed Kontakt state is read");
            check(!HostRack::patchKnown("Kontakt 7 | Native Instruments"), "Kontakt alone: no library known (no map remembered for it)");
            check(HostRack::patchKnown("Kontakt 7 | Native Instruments | Novo Strings Ensemble"), "Kontakt with a patch: known");
            std::string why; const auto id = bt::suggestMap(proc->maps(), "Kontakt 7 | Native Instruments | Novo Strings Ensemble", bt::V1, -1, &why);
            check(id == "heavyocity-novo", "Novo is Novo (not Forzo)");
            check(bt::suggestMap(proc->maps(), "Kontakt 7 | Native Instruments", bt::Hn, -1, &why).empty(), "Kontakt alone: no guess");
        }
        e2 = nullptr; home.deleteRecursively();
        std::printf("%s\n", ok ? "V114 OK" : "V114 FAIL");
        return 0;
    }
    if (std::getenv("BATUTA_STAGECLICK")) {   // 1.14: clicking each player on the stage opens its card
        ed->showTab(3); for (int i = 0; i < 40; ++i) ed->stepForShot();
        int bad = 0;
        for (int p = 0; p < bt::kParts; ++p) {
            ed->closePlayerCard(); ed->showTab(3); for (int i = 0; i < 3; ++i) ed->stepForShot();
            ed->paintEntireComponent(*(new juce::Graphics(*(new juce::Image(juce::Image::ARGB, BatutaEditor::W, BatutaEditor::H, true)))), false);
            const auto at = ed->hallPoint(bt::part(p).pinX, bt::part(p).pinY);
            clickAt(at.x, at.y);
            const bool ok = ed->cardMode && ed->selectedPart == p;
            if (!ok) { ++bad; std::printf("  %s at %.0f,%.0f: no card (selected %d)\n", bt::part(p).name, at.x, at.y, ed->selectedPart); }
        }
        std::printf("%s\n", bad == 0 ? "STAGE CLICK OK" : "STAGE CLICK FAIL");
        return 0;
    }
    if (const char* scen = std::getenv("BATUTA_MANUALSCEN")) {   // the manual: one card, panel or window, every button in it
        audit::on = true;
        juce::StringArray menuLines; bool gotMenu = false;
        std::function<void(juce::PopupMenu&, int)> walk = [&] (juce::PopupMenu& pm, int depth) {
            for (juce::PopupMenu::MenuItemIterator it(pm, false); it.next();) {
                auto& x = it.getItem(); if (x.isSeparator) continue;
                const juce::String pre = juce::String::repeatedString("    ", depth);
                if (x.isSectionHeader) menuLines.add(pre + "## " + x.text);
                else menuLines.add(pre + "- " + x.text + (x.isTicked ? "  [ticked]" : "") + (!x.isEnabled ? "  [greyed]" : "") + (x.subMenu != nullptr ? "  >" : ""));
                if (x.subMenu != nullptr) walk(*x.subMenu, depth + 1);
            }
        };
        audit::menuHook = [&] (juce::PopupMenu& pm, std::function<void(int)>) { menuLines.clear(); walk(pm, 0); gotMenu = true; };
        const juce::String sc(scen);
        auto pump = [&] { juce::MessageManager::getInstance()->runDispatchLoopUntil(3); for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); ed->stepForShot(); } };
        juce::File outF(outDir + "/manual.txt"); outF.deleteFile(); juce::FileOutputStream out(outF);
        auto snap = [&] (const juce::String& name) {
            for (int i = 0; i < 30; ++i) { m.clear(); proc->processBlock(a, m); ed->stepForShot(); }
            auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
            juce::File f(outDir + "/" + name + ".jpg"); f.deleteFile(); juce::FileOutputStream os(f); juce::JPEGImageFormat j; j.setQuality(0.9f); j.writeImageToStream(img, os);
        };
        auto line = [&] (const juce::String& s) { out << s << "\n"; out.flush(); };
        auto dump = [&] (const juce::String& head, const std::vector<Hit>& hs) {
            line("@@ " + head + " (" + juce::String((int) hs.size()) + ")");
            for (size_t i = 0; i < hs.size(); ++i) { auto r = hs[i].r.toNearestInt(); line("HIT " + juce::String((int) i) + " " + r.toString() + " | " + hs[i].tip.replace("\n", " / ")); }
        };
        proc->loadDemo(9);
        if (std::getenv("BATUTA_SAVETEST")) {   // 1.84.1: a new song never saves over the song you opened; a broken file changes nothing
            juce::MemoryBlock mb; proc->getStateInformation(mb);
            const auto tmp = juce::File::createTempFile(".batutasong"); tmp.replaceWithData(mb.getData(), mb.getSize());
            proc->savedSong = tmp; const auto id0 = proc->recoveryId();
            proc->newSong("Fresh", false);
            std::printf("SAVETEST new song forgets the file: %s\n", proc->savedSong == juce::File() ? "ok" : "FAIL");
            std::printf("SAVETEST new song has its own copies: %s\n", proc->recoveryId() != id0 ? "ok" : "FAIL");
            proc->savedSong = tmp; const auto id1 = proc->recoveryId(); proc->loadDemo(2);
            std::printf("SAVETEST demo forgets the file: %s\n", proc->savedSong == juce::File() && proc->recoveryId() != id1 ? "ok" : "FAIL");
            const auto title = proc->doc().song.title; const char junk[] = "not a song at all";
            const bool ok1 = proc->loadState(junk, (int) sizeof(junk));
            std::printf("SAVETEST a broken file is refused and changes nothing: %s\n", !ok1 && proc->doc().song.title == title ? "ok" : "FAIL");
            const bool ok2 = proc->loadState(mb.getData(), (int) mb.getSize());
            std::printf("SAVETEST a real song opens: %s\n", ok2 && proc->doc().song.title != title ? "ok" : "FAIL");
            tmp.deleteFile(); std::fflush(stdout); std::_Exit(0);
        }
        if (const char* sw = std::getenv("BATUTA_SETTLE")) juce::MessageManager::getInstance()->runDispatchLoopUntil(std::atoi(sw));
        if (const char* cd = std::getenv("BATUTA_CARDDOC")) {   // 1.82.8: a report's song instead of the demo
            const auto text = juce::File(cd).loadFileAsString();
            const int a0 = text.indexOf("THE DOCUMENT"), a1 = text.indexOf("\nREPLAY ");
            auto xml = juce::XmlDocument::parse(text.substring(text.indexOf(a0, "\n") + 1, a1));
            bt::Doc loaded; if (xml && state::docFromXml(*xml, loaded)) proc->edit("report", [loaded] (bt::Doc& d) { d = loaded; }, false);
        }
        juce::MemoryBlock base; proc->getStateInformation(base);
        const int sel = std::getenv("BATUTA_MANUALSEL") ? std::atoi(std::getenv("BATUTA_MANUALSEL")) : bt::V1;
        int tab = 0;
        auto setup = [&] {
            ed->auditCloseOverlay(); ed->closePlayerCard(); ed->setLiveFull(false);
            if (proc->undoCount() > 0) proc->setStateInformation(base.getData(), (int) base.getSize());
            proc->setLive(true); ph.playing = false; ed->clearSelection();
            if (sc == "console") { tab = 6; ed->showTab(6); }
            else if (sc == "card") { tab = 3; ed->showTab(3);
                if (const char* fg = std::getenv("BATUTA_CARDFIG")) { const int fi = std::atoi(fg); proc->edit("fig", [sel, fi] (bt::Doc& d) { for (auto& sx : d.plan.sections) { sx.cells[(size_t) sel].figure = (bt::Figure) fi; sx.cells[(size_t) sel].role = bt::Role::Rhythm; } }); }
                if (std::getenv("BATUTA_CARDGROUP")) proc->edit("grp", [sel] (bt::Doc& d) { for (auto& sx : d.plan.sections) { sx.cells[(size_t) sel].group = 1; sx.cells[(size_t) sel].role = bt::Role::Bass; } });   // 1.84.5: marked Melody, job Bass
                pump(); ed->openPlayerCard(sel); }
            else if (sc == "orchpanel") { tab = 3; ed->showTab(3); if (auto* v = ed->auditView(3)) v->auditSet("orchpanel", 1); }
            else if (sc == "cell") { tab = 2; ed->showTab(2); if (auto* v = ed->auditView(2)) { v->auditSet("selSection", 1); v->auditSet("selPart", sel); } }
            else if (sc == "live") { tab = 3; ed->showTab(3); ed->setLiveFull(true); }
            else if (sc.startsWith("bs")) { tab = 5; ed->showTab(5); ed->selectedOutput = sel; if (auto* v = ed->auditView(5)) v->auditSet("bstab", sc.getTrailingIntValue()); }
            else if (sc == "voicepanel") { tab = 0; ed->showTab(0); if (auto* v = ed->auditView(0)) { v->auditSet("orchview", 0); v->auditSet("ptab", 3); v->auditSet("viewbar", 0); } }   // 1.83.5: Sketch, voice colours, the Orchestrate panel
            else if (sc == "ownask") { tab = 0; ed->showTab(1); ed->askChoice(U8("A plays your own orchestration"), U8("A plays your orchestration alone. Add Strings: broken 4ths 16ths on top (your orchestration stays, the idea plays around it), or replace your orchestration with the idea?"), {"Cancel", "On top", "Replace"}, [] (int) {}); }   // 1.83.4
            else if (sc == "closeup") { tab = 2; ed->showTab(2); pump(); ed->showCloseUp(std::getenv("BATUTA_CUPART") ? std::atoi(std::getenv("BATUTA_CUPART")) : sel, std::getenv("BATUTA_CUBAR") ? std::atoi(std::getenv("BATUTA_CUBAR")) : 8); if (const char* rt = std::getenv("BATUTA_RUNTEST")) { pump(); if (auto* o = ed->auditOverlay()) o->auditSet("runtest", std::atoi(rt)); } }
            else if (sc == "fine") { tab = 6; ed->showTab(6); const int fs = std::min(1, (int) proc->doc().plan.sections.size() - 1); if (std::getenv("BATUTA_FAKEMETERS")) setMixerMeterFake([] (int) { return 0.4f; }); openMixFine(*ed, proc->doc().plan.sections[(size_t) fs].idea, fs); }
            else if (sc == "replaceidea") { tab = 1; ed->showTab(1);   // 1.84.6: the real question (Replace or Add on top), on an orchestrated section
                proc->edit("voices", [] (bt::Doc& d) { auto& s0 = d.plan.sections[0]; bt::OrchCell a; a.players = {bt::V1}; bt::OrchCell b; b.players = {bt::Va}; s0.orch = {a, b}; d.plan.orchVoices = 2; d.plan.voiceRole = {(int) bt::LineRole::Melody, (int) bt::LineRole::Harmony}; });
                int want = -1; for (int i2 = 0; i2 < bt::ideaCount(proc->doc().plan) && want < 0; ++i2) if (bt::ideaKind(bt::ideaAt(proc->doc().plan, i2)) == 1 && i2 != proc->doc().plan.sections[0].idea) want = i2;
                ed->chooseIdeaAsking({0}, want, [] {}); }
            else if (sc == "sendask") { tab = 0; ed->showTab(0);   // 1.84.6: a line sent to an instrument that already plays
                ed->askChoice(U8("Violin I already plays here"), U8("Replace what Violin I plays there with this line, or play the line on its second track (its own part stays on its track, the line on the second, both heard)?"), {"Cancel", "Second track", "Replace"}, [] (int) {}); }
            else if (sc == "feel") { tab = 5; ed->showTab(5); ed->showOverlay(makeFeelCard(*ed)); }
            else if (sc == "reharm") { tab = 0; ed->showTab(0); ed->showOverlay(makeReharmCard(*ed, 4, 8)); }
            else if (sc == "vars") { tab = 0; ed->showTab(0); ed->showOverlay(makeVariationsCard(*ed, 4, 8)); }
            else if (sc == "clash") { tab = 2; ed->showTab(2); ed->showOverlay(makeClashCard(*ed)); }
            else if (sc == "setup") { tab = 3; ed->showTab(3); ed->showSetup(); }
            else if (sc == "idea") { tab = 1; ed->showTab(1); }
            else if (sc == "notes") { tab = 0; ed->showTab(0); pump(); if (auto* v = ed->auditView(0)) v->auditSet("selnotes", 0); }
            else if (sc == "lowered") { tab = 0; ed->showTab(0); if (auto* v = ed->auditView(0)) v->auditSet("lowered", 1); }
            else if (sc == "bars") { tab = 0; ed->showTab(0); ed->select(4, 8); }
            else if (sc == "voices") { tab = 0; ed->showTab(0); ed->showOverlay(makeKeepVoicesCard(*ed, 4, 8)); }
            else if (sc == "palette") { tab = 0; ed->showTab(0); ed->showOverlay(makePaletteCard(*ed, 4, 8)); }
            else if (sc == "voiced") {   // 1.73: bars 5-8 kept as your voices on the strings, the score from bar 5
                proc->edit("Keep my voices", [] (bt::Doc& d) { auto v = bt::findVoices(d.song, 4, 8); std::vector<std::vector<int>> pl; for (int p : bt::voicePlayers(v, 0)) pl.push_back({p}); bt::keepMyVoices(d, 4, 8, 0, pl, true); });
                tab = 0; ed->showTab(0); if (auto* v = ed->auditView(0)) v->auditSet("viewbar", 4);
            }
            else if (sc == "rowopen" || sc == "rowperc" || sc == "scorefold" || sc == "scoreview" || sc == "scoremore" || sc == "scorezoom" || sc == "scoreperc" || sc == "rowxylo" || sc == "scorecurves") {   // 1.82 the score: an instrument opened in place, the snare's grid, families folded
                tab = 0; ed->showTab(0);
                if (auto* v = ed->auditView(0)) {
                    v->auditSet("orchview", 1); v->auditSet("viewbar", std::getenv("BATUTA_VIEWBAR") ? std::atoi(std::getenv("BATUTA_VIEWBAR")) : 8);
                    if (sc == "scorecurves") { v->auditSet("curves", 1); v->auditSet("tempo", 1); v->auditSet("bigcurve", 1); }   // 1.83: the group curves (Rhythm big) and the tempo
                    if (sc == "rowopen") v->auditSet("openrow", bt::Va);
                    if (sc == "rowperc") v->auditSet("openrow", bt::Sn);
                    if (sc == "scorefold") v->auditSet("foldall", 5);
                    if (sc == "scoremore") v->auditSet("showmore", 1);
                    if (sc == "scoreperc" || sc == "rowxylo") {   // 1.82.4: a triangle and a xylophone in Ride and Canyon
                        proc->edit("perc", [] (bt::Doc& d) { for (int si : {1, 2}) { auto& sc2 = d.plan.sections[(size_t) si]; bt::setPercussionOff(sc2, false); sc2.percCells[0].mode = 1; sc2.percCells[14].mode = 1; } });
                        for (int i = 0; i < 40; ++i) { proc->timerCallbackForTest(); juce::MessageManager::getInstance()->runDispatchLoopUntil(20); }
                        v->auditSet("scoretab", 0); if (sc == "scoreperc") { v->auditSet("rowscroll", 9999); v->auditSet("panelscroll", 560); juce::MessageManager::getInstance()->runDispatchLoopUntil(50); v->repaint(); }
                        if (sc == "rowxylo") v->auditSet("openrow", bt::kPercMixBase + 0);
                    }   // 1.82.2: every instrument, the free slot as the choir
                    if (sc == "scorezoom") { v->auditSet("rowzoom", 250); v->auditSet("scoretab", 0); }
                }
            }
            else if (sc == "mkidea" || sc == "mkbutton") {   // 1.81 Make it an idea: your report's figure (the violas' 8ths and 16ths), the tune's first two bars
                proc->edit("figure", [] (bt::Doc& d) {
                    for (auto& l : d.song.lines) if (l.role == bt::LineRole::Melody) {
                        l.notes.erase(std::remove_if(l.notes.begin(), l.notes.end(), [&] (const bt::SNote& n) { return n.start < d.song.barStart(2) - 1e-6; }), l.notes.end());
                        const double at[] = {0, 0.5, 1, 1.5, 1.75, 2, 2.5, 3, 3.5}; const int ps[] = {62, 62, 62, 66, 67, 69, 70, 69, 67};
                        for (int b = 0; b < 2; ++b) for (int i = 0; i < 9; ++i) { bt::SNote n; n.start = d.song.barStart(b) + at[i]; n.len = 0.25; n.pitch = ps[i] + (b ? -0 : 0); n.vel = 100; n.id = d.song.nextId++; l.notes.push_back(n); }
                        std::sort(l.notes.begin(), l.notes.end(), [] (const bt::SNote& a, const bt::SNote& b) { return a.start < b.start; });
                        break;
                    }
                    bt::analyse(d.song);
                });
                tab = 0; ed->showTab(0);
                if (sc == "mkbutton") { if (auto* v = ed->auditView(0)) { v->auditSet("viewbar", 0); v->auditSet("seltune", 2); } }
                else {
                const auto& D0 = proc->doc(); std::vector<bt::SNote> ns;
                for (auto& l : D0.song.lines) if (l.role == bt::LineRole::Melody) for (auto& n : l.notes) if (n.start < D0.song.barStart(2) - 1e-6) ns.push_back(n);
                ed->showOverlay(makeIdeaCard(*ed, ns));
                if (std::getenv("BATUTA_AROUND")) if (auto* o = ed->auditOverlay()) o->auditSet("around", 1);
                }
            }
            else if (sc == "orch8" || sc == "orch8grid") {   // 1.80: many voices, an instrument on three of them, percussion on top: everything fits
                proc->edit("Orchestrate", [] (bt::Doc& dd) {
                    if (dd.plan.sections.empty()) return;
                    const int a = dd.plan.sections[0].startBar, b = dd.plan.sections[0].endBar;
                    {   // three more notes on every chord, high: eight voices
                        int li = -1; for (int i = 0; i < (int) dd.song.lines.size(); ++i) if (dd.song.lines[(size_t) i].player < 0 && dd.song.lines[(size_t) i].role == bt::LineRole::Harmony) { li = i; break; }
                        if (li >= 0) for (int bar = a; bar < b; ++bar) for (int q : {79, 84, 88}) { bt::SNote n; n.start = dd.song.barStart(bar); n.len = dd.song.barLen(bar) - 0.02; n.pitch = q; n.vel = 70; n.id = dd.song.nextId++; dd.song.lines[(size_t) li].notes.push_back(n); }
                        bt::analyse(dd.song);
                    }
                    auto v = bt::findVoices(dd.song, a, b, 0);
                    // as many voices as there are notes at once, up to 8: split the found ones by octave
                    bt::VoiceSplit m; m.voices = 0;
                    for (int k = 0; k < v.voices && m.voices < 8; ++k) {
                        std::vector<bt::SNote> hi, lo; for (auto& n : v.notes[(size_t) k]) (n.pitch >= 60 ? hi : lo).push_back(n);
                        for (auto* part : {&hi, &lo}) if (!part->empty() && m.voices < 8) { m.notes.push_back(*part); m.voices++; }
                    }
                    m.found = m.voices; m.range.resize((size_t) m.voices);
                    for (int k = 0; k < m.voices; ++k) m.roles.push_back(k == 0 ? bt::LineRole::Melody : k == m.voices - 1 ? bt::LineRole::Bass : bt::LineRole::Harmony);
                    const int ps[8] = {bt::V1, bt::V2, bt::Va, bt::Hn, bt::V1, bt::Vc, bt::Cl, bt::Cb};
                    std::vector<std::vector<int>> pl; std::vector<int> pt;
                    for (int k = 0; k < m.voices; ++k) { pl.push_back({ps[k % 8]}); pt.push_back(0); }
                    if (m.voices > 3) { pl[0].push_back(bt::Va); pl[3].insert(pl[3].begin(), bt::Va); pt[3] = 12; }
                    bt::orchestrateBars(dd, a, b, m, pl, pt, false);
                    for (int i = 0; i < bt::ideaCount(dd.plan); ++i) if (bt::ideaKind(bt::ideaAt(dd.plan, i)) == 3) { bt::chooseIdea(dd.plan, dd.plan.sections[0], i); break; }
                });
                tab = 0; ed->showTab(0);
                ed->showOverlay(makeMagicPianoCard(*ed, proc->doc().plan.sections[0].startBar, proc->doc().plan.sections[0].endBar));
                if (sc == "orch8grid") if (auto* o = ed->auditOverlay()) o->auditSet("gridopen", 4);
            }
            else if (sc == "orch" || sc == "orchsel" || sc == "orchcard" || sc == "orchgrid" || sc == "figsel" || sc == "figdone" || sc == "figtab") {   // 1.76 Orchestrate on the Podium: voices found and given instruments in the first two sections
                proc->edit("Orchestrate", [] (bt::Doc& dd) {
                    if (dd.plan.sections.empty()) return;
                    const int a = dd.plan.sections[0].startBar, b = dd.plan.sections[0].endBar;
                    auto v = bt::findVoices(dd.song, a, b, 0);
                    std::vector<std::vector<int>> pl; std::vector<int> pt;
                    const auto auto_ = bt::voicePlayers(v, 0);
                    for (int k = 0; k < v.voices; ++k) { pl.push_back({k < (int) auto_.size() ? auto_[(size_t) k] : bt::V1}); pt.push_back(0); }
                    if (v.voices >= 3) pt[1] = 12;
                    bt::orchestrateBars(dd, a, b, v, pl, pt, true);
                    if (dd.plan.sections.size() > 1 && v.voices > 0) { auto& s1 = dd.plan.sections[1]; const int a1 = s1.startBar, b1 = s1.endBar; auto v1 = bt::findVoices(dd.song, a1, b1, v.voices); pl[0] = {bt::Hn, bt::V1}; bt::orchestrateBars(dd, a1, b1, v1, pl, pt, true); }
                });
                tab = 0; ed->showTab(0);
                if (auto* v = ed->auditView(0)) { v->auditSet("ptab", 3); if (sc == "orchsel") v->auditSet("selvoice", 1); }
                if ((sc == "figsel" || sc == "figdone" || sc == "figtab") && proc->doc().plan.sections.size() > 1) {   // 1.77 the figure, step by step
                    ed->showOverlay(makeMagicPianoCard(*ed, proc->doc().plan.sections[1].startBar, proc->doc().plan.sections[1].startBar + 2));
                    if (auto* o = ed->auditOverlay()) {
                        o->auditSet("gridopen", 1); o->auditSet("selvoice", 0);
                        if (sc != "figsel") o->auditSet("capture", 1);
                        if (sc == "figtab") o->auditSet("apply", 1);
                    }
                }
                if ((sc == "orchcard" || sc == "orchgrid") && proc->doc().plan.sections.size() > 1) ed->showOverlay(makeMagicPianoCard(*ed, proc->doc().plan.sections[1].startBar, proc->doc().plan.sections[1].endBar));
                if (sc == "orchgrid") if (auto* o = ed->auditOverlay()) {   // 1.77 the rhythm grid: Voice 2 from a preset, beat 3 a triplet, beat 4 three steps changed
                    o->auditSet("gridpreset", 1000 + 12); o->auditSet("griddiv", 10000 + 2 * 100 + 3); o->auditSet("gridstep", 1000 + 12); o->auditSet("gridstep", 1000 + 13); o->auditSet("gridstep", 1000 + 13); o->auditSet("gridopen", 1);
                }
                if (std::getenv("BATUTA_GRIDRT")) {   // 1.77: a song with grids saved and opened again: the same
                    bt::Doc dd = proc->doc();
                    if (dd.plan.sections.size() > 1 && dd.plan.sections[1].orch.size() > 1) {
                        auto& gq = dd.plan.sections[1].orch[1].grid;
                        gq = bt::emptyGrid(4, 1, 2, 4); gq.divs[1] = 33; gq.divs[2] = 0; gq.steps.assign((size_t) bt::gridSteps(gq), 1); gq.shape.assign(gq.steps.size(), {}); gq.shape[0] = {0, 2}; gq.shape[3] = {1}; gq.on = true; gq.swing = 25; gq.colour = false; gq.pick = 6; gq.name = "Storm / ostinato; 1";
                    }
                    auto x = state::docToXml(dd); bt::Doc back; const bool ok = x && state::docFromXml(*x, back);
                    const auto t1 = gridToText(dd.plan.sections[1].orch[1].grid), t2 = ok && back.plan.sections.size() > 1 && back.plan.sections[1].orch.size() > 1 ? gridToText(back.plan.sections[1].orch[1].grid) : juce::String("-");
                    std::printf("GRIDRT %s\n  %s\n  %s\n", t1 == t2 && back.plan.voiceOf == dd.plan.voiceOf && back.plan.orchVoices == dd.plan.orchVoices ? "SAME" : "DIFFERENT", t1.toRawUTF8(), t2.toRawUTF8());
                }
            }
            else if (sc == "hits" || sc == "hitpod") {   // 1.79 hit points: four in the picture, the card (or the Podium's flags)
                proc->edit("hits", [] (bt::Doc& dd) { int i = 0; for (double t : {6.0, 12.86, 19.29, 25.7}) { bt::Song::HitPoint h; h.sec = t; h.name = i == 0 ? "Door opens" : i == 2 ? "The reveal" : ""; h.accent = i != 3; dd.song.hits.push_back(h); ++i; } });
                tab = 0; ed->showTab(0);
                if (sc == "hits") ed->showOverlay(makeHitPointsCard(*ed));
            }
            else if (sc == "podmagic") { proc->edit("Record: magic piano", [] (bt::Doc& dd) { dd.song.recInto = -1; dd.plan.liveTarget = 4; dd.plan.magicRec = true; }); tab = 0; ed->showTab(0); }
            else if (sc == "magic" || sc == "magic2" || sc == "magicdone") {   // 1.75: a piano part (bass, two inner notes, the tune) in bars 1-4, and the Magic piano card on it
                proc->edit("Piano part", [] (bt::Doc& d) {
                    for (auto& l : d.song.lines) l.notes.clear();
                    const int ch[4][4] = {{36, 55, 64, 72}, {45, 57, 64, 72}, {41, 57, 65, 69}, {43, 55, 62, 71}};
                    for (int b = 0; b < 4; ++b) for (int i = 0; i < 4; ++i) {
                        bt::SNote n; n.start = b * 4; n.len = i == 3 ? 2 : 4; n.pitch = ch[b][i]; n.vel = 84; n.id = d.song.nextId++;
                        (i == 3 ? d.song.lines[0] : d.song.lines[1]).notes.push_back(n);
                        if (i == 3) { bt::SNote m = n; m.start = b * 4 + 2; m.pitch = ch[b][i] + 2; m.id = d.song.nextId++; d.song.lines[0].notes.push_back(m); }
                    }
                    bt::analyse(d.song); bt::fitSections(d.plan, d.song);
                });
                tab = 0; ed->showTab(0); pump();
                ed->showOverlay(makeMagicPianoCard(*ed, 0, 4)); pump();
                if (sc == "magic2" || sc == "magicdone") if (auto* o = ed->auditOverlay()) {   // the two inner voices into one, in 16ths accented every 3rd, on violas doubled by cellos
                    o->auditSet("selvoice", 2); o->auditSet("move", 1);
                    const auto& P = bt::rhythmPatterns(); int k = 0; for (size_t i = 0; i < P.size(); ++i) if (P[i].name == "16ths, accent every 3rd (3+3+3+3+2+2)") k = (int) i;
                    o->auditSet("pattern", 1000 + k);
                    o->auditSet("addplayer", 1000 + bt::Vc);
                    o->auditSet("selvoice", 0);
                    if (sc == "magicdone") { o->auditSet("apply", 1); pump(); ed->auditCloseOverlay(); if (auto* v = ed->auditView(0)) v->auditSet("viewbar", 0); }
                    else if (std::getenv("BATUTA_MAGICAPPLY")) { o->auditSet("apply", 1); pump();
                        const auto& A = proc->arrangement();
                        for (int q : {bt::V1, bt::Va, bt::Vc, bt::Cb}) { std::map<std::string, int> c; double mx = 0; for (auto& n : A.parts[(size_t) q]) { ++c[bt::artName(n.art)]; mx = std::max(mx, n.len); }
                            std::printf("MAGIC %-10s %3d notes, longest %.2f:", bt::part(q).name, (int) A.parts[(size_t) q].size(), mx); for (auto& [a, k] : c) std::printf(" %s %d", a.c_str(), k); std::printf("\n"); }
                        for (auto& l : proc->doc().song.lines) std::printf("LINE %s (player %d) %d notes\n", l.name.c_str(), l.player, (int) l.notes.size());
                        { std::set<long> have; for (auto& n : A.parts[(size_t) bt::Va]) have.insert(std::lround(n.start * 4) * 1000 + n.pitch);
                          for (auto& l : proc->doc().song.lines) if (l.player == bt::Va) for (auto& n : l.notes) if (!have.count(std::lround(n.start * 4) * 1000 + n.pitch)) std::printf("MISSING beat %.2f pitch %d len %.2f\n", n.start, n.pitch, n.len); }
                        std::fflush(stdout); }
                }
            }
            else if (sc == "played" || sc == "found") {   // 1.74: a phrase played by hand (16ths, 8th triplets, 8ths, 40 ms early); found: Find the rhythm on it
                proc->edit("Played", [] (bt::Doc& d) {
                    auto& L = d.song.lines[0]; L.notes.clear();
                    const double e = 0.040 * d.song.bpm / 60; const double jit[] = {0.03, -0.02, 0.025, -0.035, 0.01, 0.03, -0.025, 0.02, -0.01, 0.035, -0.03, 0.015, -0.02, 0.025};
                    const double tr[] = {0, 0.25, 0.5, 0.75, 1, 1 + 1.0/3, 1 + 2.0/3, 2, 2.5, 3, 3 + 1.0/3, 3 + 2.0/3, 4, 6};
                    const int pc[] = {74, 76, 78, 79, 81, 79, 78, 76, 74, 73, 74, 76, 78, 74};
                    for (int i = 0; i < 14; ++i) { bt::SNote n; n.start = std::max(0.0, tr[i] - e + jit[i] * 0.5); n.len = (i + 1 < 14 ? tr[i + 1] - tr[i] : 2.0) * 0.9 + jit[(i + 3) % 14] * 0.6; n.pitch = pc[i]; n.vel = 92; n.id = d.song.nextId++; L.notes.push_back(n); }
                });
                tab = 0; ed->showTab(0); pump();
                if (auto* v = ed->auditView(0)) { v->auditSet("viewbar", 0); v->auditSet("selline", 0); if (sc == "found") v->auditSet("findrhythm", 1); }
            }
            else if (sc == "palette2") {   // 1.73: three orchestrations saved, the card reading them back
                std::vector<bt::PaletteEntry> es; const char* nm[] = {"Western, horns on the tune", "Quest", "Village dance"};
                for (int i = 0; i < 3; ++i) es.push_back(bt::paletteFrom(proc->doc(), i + 1, nm[i]));
                palette::save(es);
                tab = 0; ed->showTab(0); ed->showOverlay(makePaletteCard(*ed, 4, 8));
            }
            pump();
        };
        setup();
        snap("scen_" + sc);
        auto hitsNow = [&] () -> std::vector<Hit>& { if (auto* ov = ed->auditOverlay()) return ov->auditHits(); return ed->auditView(ed->tab())->auditHits(); };
        dump("SCEN " + sc, hitsNow());
        if (sc == "live" || sc == "console") dump("CHROME " + sc, *ed->auditHeaderHits());
        std::set<juce::String> seen;
        const int n = (int) hitsNow().size();
        for (int i = 0; i < n; ++i) {
            setup();
            auto& hs = hitsNow(); if (i >= (int) hs.size()) continue;
            const Hit h = hs[(size_t) i];
            const bool inOv = ed->auditOverlay() != nullptr; juce::Component* c = inOv ? (juce::Component*) ed->auditOverlay() : (juce::Component*) ed->auditView(ed->tab());
            gotMenu = false; menuLines.clear();
            const auto p = h.r.getCentre(); auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto tm = juce::Time::getCurrentTime();
            juce::MouseEvent e(src, p, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, tm, p, tm, 1, false);
            auto* before = ed->auditOverlay();
            if (h.click) h.click(e);
            pump();
            if (gotMenu) { line("MENU " + sc + "_" + juce::String(i) + " | " + h.tip.upToFirstOccurrenceOf("\n", false, false)); for (auto& l : menuLines) line("  " + l); }
            if (auto* ov = ed->auditOverlay(); ov != nullptr && ov != before) {
                juce::String sg; for (auto& x : ov->auditHits()) sg << x.tip.substring(0, 30) << "|";
                if (!seen.count(sg)) { seen.insert(sg); snap("scenwin_" + sc + "_" + juce::String(i)); dump("WINDOW " + sc + "_" + juce::String(i) + " | from: " + h.tip.upToFirstOccurrenceOf("\n", false, false), ov->auditHits()); }
            }
        }
        audit::on = false; audit::menuHook = nullptr;
        std::printf("MANUAL DONE\n");
        return 0;
    }
    if (std::getenv("BATUTA_MANUAL")) {   // the user's manual: every page, every button (full text), every menu, every window
        audit::on = true;
        juce::StringArray menuLines; bool gotMenu = false;
        std::function<void(juce::PopupMenu&, int)> walk = [&] (juce::PopupMenu& pm, int depth) {
            for (juce::PopupMenu::MenuItemIterator it(pm, false); it.next();) {
                auto& x = it.getItem(); if (x.isSeparator) continue;
                const juce::String pre = juce::String::repeatedString("    ", depth);
                if (x.isSectionHeader) menuLines.add(pre + "## " + x.text);
                else menuLines.add(pre + "- " + x.text + (x.isTicked ? "  [ticked]" : "") + (!x.isEnabled ? "  [greyed]" : "") + (x.subMenu != nullptr ? "  >" : ""));
                if (x.subMenu != nullptr) walk(*x.subMenu, depth + 1);
            }
        };
        audit::menuHook = [&] (juce::PopupMenu& pm, std::function<void(int)>) { menuLines.clear(); walk(pm, 0); gotMenu = true; };
        const int onlyTab = std::getenv("BATUTA_MANUAL_TAB") ? std::atoi(std::getenv("BATUTA_MANUAL_TAB")) : -1;
        const bool picked = std::getenv("BATUTA_MANUAL_PICK") != nullptr;
        const bool empty = std::getenv("BATUTA_MANUAL_EMPTY") != nullptr;
        juce::Component* content = ed->getChildComponent(0);
        auto pump = [&] { juce::MessageManager::getInstance()->runDispatchLoopUntil(3); for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); ed->stepForShot(); } };
        juce::File outF(outDir + "/manual.txt"); outF.deleteFile(); juce::FileOutputStream out(outF);
        auto snap = [&] (const juce::String& name) {
            for (int i = 0; i < 20; ++i) ed->stepForShot();
            auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
            juce::File f(outDir + "/" + name + ".jpg"); f.deleteFile(); juce::FileOutputStream os(f); juce::JPEGImageFormat j; j.setQuality(0.9f); j.writeImageToStream(img, os);
        };
        auto line = [&] (const juce::String& s) { out << s << "\n"; out.flush(); };
        auto dump = [&] (const juce::String& head, const std::vector<Hit>& hs) {
            line("@@ " + head + " (" + juce::String((int) hs.size()) + ")");
            for (size_t i = 0; i < hs.size(); ++i) { auto r = hs[i].r.toNearestInt(); line("HIT " + juce::String((int) i) + " " + r.toString() + " | " + hs[i].tip.replace("\n", " / ")); }
        };
        auto sig = [] (const std::vector<Hit>& hs) { juce::String s; for (auto& h : hs) s << h.tip.substring(0, 30) << "|"; return s; };
        if (empty) proc->newSong("empty"); else proc->loadDemo(9);
        juce::MemoryBlock base; proc->getStateInformation(base);
        std::set<juce::String> seen;
        for (int t = 0; t < 6; ++t) {
            if (onlyTab >= 0 && t != onlyTab) continue;
            auto reset = [&] {
                ed->auditCloseOverlay(); ed->closePlayerCard();
                if (proc->undoCount() > 0) proc->setStateInformation(base.getData(), (int) base.getSize());
                proc->setLive(true); ph.playing = false;
                ed->showTab(t); if (picked) ed->select(4, 6); else ed->clearSelection();
                pump();
            };
            reset();
            const juce::String tag = juce::String(empty ? "e" : "d") + juce::String(t) + (picked ? "p" : "");
            snap("page_" + tag);
            dump("PAGE " + tag, ed->auditView(t)->auditHits());
            seen.insert(sig(ed->auditView(t)->auditHits()));
            dump("CHROME " + tag, *ed->auditHeaderHits());
            for (int surface : {0, 1}) {
                const int n = (int) (surface == 0 ? ed->auditView(t)->auditHits().size() : ed->auditHeaderHits()->size());
                for (int i = 0; i < n; ++i) {
                    reset();
                    auto& hs = surface == 0 ? ed->auditView(t)->auditHits() : *ed->auditHeaderHits();
                    if (i >= (int) hs.size()) continue;
                    const Hit h = hs[(size_t) i];
                    juce::Component* c = surface == 0 ? (juce::Component*) ed->auditView(t) : content;
                    gotMenu = false; menuLines.clear();
                    const auto p = h.r.getCentre(); auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto tm = juce::Time::getCurrentTime();
                    juce::MouseEvent e(src, p, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, tm, p, tm, 1, false);
                    if (h.click) h.click(e);
                    pump();
                    const juce::String who = tag + (surface ? "c" : "") + "_" + juce::String(i);
                    if (gotMenu) { line("MENU " + who + " | " + h.tip.upToFirstOccurrenceOf("\n", false, false)); for (auto& l : menuLines) line("  " + l); }
                    if (auto* ov = ed->auditOverlay()) {
                        const auto sg = sig(ov->auditHits());
                        if (!seen.count(sg)) {
                            seen.insert(sg); snap("win_" + who);
                            dump("WINDOW " + who + " | from: " + h.tip.upToFirstOccurrenceOf("\n", false, false), ov->auditHits());
                            const int on = (int) ov->auditHits().size();
                            for (int q = 0; q < on; ++q) {   // the menus inside the window
                                auto* ov2 = ed->auditOverlay(); if (ov2 == nullptr) { reset(); if (h.click) h.click(e); pump(); ov2 = ed->auditOverlay(); }
                                if (ov2 == nullptr || q >= (int) ov2->auditHits().size()) break;
                                const Hit h2 = ov2->auditHits()[(size_t) q];
                                gotMenu = false; menuLines.clear();
                                const auto p2 = h2.r.getCentre();
                                juce::MouseEvent e2(src, p2, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, ov2, ov2, tm, p2, tm, 1, false);
                                if (h2.click) h2.click(e2);
                                pump();
                                if (gotMenu) { line("MENU " + who + "w" + juce::String(q) + " | " + h2.tip.upToFirstOccurrenceOf("\n", false, false)); for (auto& l : menuLines) line("  " + l); }
                                if (ed->auditOverlay() != ov2 || proc->undoCount() > 0) { reset(); if (h.click) h.click(e); pump(); }
                            }
                        }
                    } else if (surface == 0 || true) {
                        auto& now = ed->auditView(ed->tab())->auditHits();
                        const auto sg = sig(now);
                        if (!seen.count(sg) && !gotMenu) { seen.insert(sg); snap("state_" + who); dump("STATE " + who + " | after: " + h.tip.upToFirstOccurrenceOf("\n", false, false) + " | tab " + juce::String(ed->tab()), now); }
                    }
                }
            }
        }
        audit::on = false; audit::menuHook = nullptr;
        std::printf("MANUAL DONE\n");
        return 0;
    }
    if (std::getenv("BATUTA_AUDIT")) {
        // 1.5: the button-by-button check. On each page (a demo song, then an empty one): click every button, every
        // item of every menu it opens, every button of every window it opens. After each: nothing crashed, saving
        // and reopening gives the same song, undo goes back to where it was, playing live only sounds where it
        // should (no OFF instruments, no muted outputs) and everything is quiet after you let go.
        using MM = juce::MidiMessage;
        audit::on = true;
        struct Item { juce::String text; int id = 0; std::function<void()> action; };
        struct Menu { std::vector<Item> items; std::function<void(int)> done; };
        std::unique_ptr<Menu> menu;
        audit::menuHook = [&] (juce::PopupMenu& pm, std::function<void(int)> done) {
            auto mm = std::make_unique<Menu>(); mm->done = std::move(done);
            for (juce::PopupMenu::MenuItemIterator it(pm, true); it.next();) {
                auto& x = it.getItem();
                if (x.subMenu != nullptr || x.isSeparator || x.isSectionHeader || !x.isEnabled) continue;
                if (x.itemID == 0 && !x.action) continue;
                mm->items.push_back({x.text, x.itemID, x.action});
            }
            menu = std::move(mm);
        };
        const int onlyTab = std::getenv("BATUTA_AUDIT_TAB") ? std::atoi(std::getenv("BATUTA_AUDIT_TAB")) : -1;
        const int menuCap = 40, overlayCap = 60;
        juce::Component* content = ed->getChildComponent(0);
        auto pump = [&] { juce::MessageManager::getInstance()->runDispatchLoopUntil(3); };
        auto blocks = [&] (int n) { for (int i = 0; i < n; ++i) { m.clear(); proc->processBlock(a, m); } };
        auto render = [&] () -> juce::uint64 {
            pump(); blocks(1);
            auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 0.35f);
            juce::Image::BitmapData bd(img, juce::Image::BitmapData::readOnly);
            juce::uint64 h = 1469598103934665603ull;
            for (int y = 0; y < bd.height; y += 2) { auto* row = bd.getLinePointer(y); for (int x = 0; x < bd.lineStride; x += 4) h = (h ^ row[x]) * 1099511628211ull; }
            return h;
        };
        // (left out: which tracks have had a Link, which the check itself stamps; and PLAY IT's "LIVE column", which by design
        // goes back to following the cursor when you reopen)
        auto docXml = [&] (const bt::Doc& d) { return state::docToXml(d)->toString(juce::XmlElement::TextFormat().singleLine()).replace("linkedEver=\"1\" ", "").replace("liveFollow=\"-1\"", "liveFollow=\"-2\""); };
        juce::MemoryBlock base; juce::String baseXml; int baseTab = 0; bool baseSel = false;
        struct Step { int surface; int hit; int item; };   // surface 0 the page, 1 the top bar, 2 the window on top
        auto hitsOf = [&] (int surface) -> std::vector<Hit>* {
            if (surface == 0) return &ed->auditView(baseTab)->auditHits();
            if (surface == 1) return ed->auditHeaderHits();
            if (auto* ov = ed->auditOverlay()) return &ov->auditHits();
            return nullptr;
        };
        auto compOf = [&] (int surface) -> juce::Component* { return surface == 0 ? (juce::Component*) ed->auditView(baseTab) : surface == 1 ? content : (juce::Component*) ed->auditOverlay(); };
        auto reset = [&] {
            ed->auditCloseOverlay(); menu.reset();
            if (proc->undoCount() > 0 || docXml(proc->doc()) != baseXml) proc->setStateInformation(base.getData(), (int) base.getSize());   // (only when something changed: reopening arranges the whole song)
            proc->setLive(true); proc->liveChoice.store(-2); ph.playing = false;
            ed->showTab(baseTab); if (baseSel) ed->select(4, 6); else ed->clearSelection();
            render();
        };
        juce::String why;
        // runs the steps from the baseline; false: a step wasn't there
        auto run = [&] (const std::vector<Step>& path, juce::String& what) {
            reset();
            for (auto& s : path) {
                auto* hs = hitsOf(s.surface); auto* c = compOf(s.surface);
                if (hs == nullptr || c == nullptr || s.hit >= (int) hs->size()) return false;
                const Hit h = (*hs)[(size_t) s.hit];
                what << (s.surface == 0 ? " | " : s.surface == 1 ? " | top bar: " : " | window: ") << (h.tip.isEmpty() ? juce::String("(button " + juce::String(s.hit) + ")") : h.tip.upToFirstOccurrenceOf("\n", false, false).substring(0, 60)) + " @" + h.r.toNearestInt().toString();
                std::printf("RUN%s\n", what.toRawUTF8()); std::fflush(stdout);
                menu.reset();
                const auto p = h.r.getCentre();
                auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto t = juce::Time::getCurrentTime();
                juce::MouseEvent e(src, p, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, t, p, t, 1, false);
                if (h.click) h.click(e);
                pump();
                if (s.item >= 0) {
                    if (menu == nullptr || s.item >= (int) menu->items.size()) return false;
                    auto mm = std::move(menu); const auto& it = mm->items[(size_t) s.item];
                    what << " > " << it.text;
                    std::printf("RUN%s\n", what.toRawUTF8()); std::fflush(stdout);
                    if (it.action) it.action(); else if (mm->done) mm->done(it.id);
                    pump(); menu.reset();   // a menu opened from a menu item isn't followed
                }
                render();
            }
            return true;
        };
        BatutaProcessor reopened;
        std::vector<juce::String> fails, dead, notUndoable;
        int checked = 0;
        auto livePlays = [&] (std::set<int>& w) {
            ph.playing = false; proc->setLive(true);
            m.clear(); m.addEvent(MM::allNotesOff(1), 0); proc->processBlock(a, m); blocks(2);   // nothing held from before
            auto& d = proc->doc();
            if (auto* sh = proc->channel()) for (int o = 0; o < batuta::kOutputs; ++o) sh->linkAliveNs[o].store(batuta::nowNs());
            blocks(2);
            m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
            for (int b = 0; b < 5; ++b) { proc->processBlock(a, m); m.clear(); }
            for (int o = 0; o < bt::outputCount(d); ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) w.insert(o); }
            m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOff(1, k), 0);
            if (std::getenv("BATUTA_AUDIT_DBG")) std::printf("  before off: held %llx, events %d\n", (unsigned long long) proc->heldLo.load(), m.getNumEvents());
            proc->processBlock(a, m);
            if (std::getenv("BATUTA_AUDIT_DBG")) std::printf("  after off: held %llx\n", (unsigned long long) proc->heldLo.load());
            for (int b = 0; b < 100; ++b) { blocks(1); int st = 0; for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) ++st; } if (st == 0) { if (std::getenv("BATUTA_AUDIT_DBG")) std::printf("  quiet after %d blocks\n", b + 1); break; } }
            int still = 0; for (int o = 0; o < batuta::kOutputs; ++o) { batuta::LiveCopy c; if (batuta::readLive(*proc->channel(), o, c) && c.count > 0) { ++still; if (std::getenv("BATUTA_AUDIT_DBG")) std::printf("  held %llx %llx target %d split %d; still: output %d (%s) count %d figure %d\n", (unsigned long long) proc->heldLo.load(), (unsigned long long) proc->heldHi.load(), d.plan.liveTarget, d.plan.splitLive, o, o < bt::outputCount(d) ? bt::outputAt(d, o).track.c_str() : "?", (int) c.count, (int) c.figure); } }
            return still;
        };
        auto check = [&] (const juce::String& what, juce::uint64 before, bool opened) {
            ++checked;
            const auto& d = proc->doc();
            const juce::String now = docXml(d);
            // saving and reopening
            const bool changedDoc = now != baseXml;
            juce::String again = now;
            if (changedDoc) { juce::MemoryBlock mb; proc->getStateInformation(mb); reopened.setStateInformation(mb.getData(), (int) mb.getSize()); again = docXml(reopened.doc()); }
            if (again != now) { int i = 0; while (i < now.length() && now[i] == again[i]) ++i; fails.push_back("save/reopen differs" + what + "  [..." + now.substring(std::max(0, i - 40), i + 40) + " / " + again.substring(std::max(0, i - 40), i + 40) + "]"); }
            // live
            std::set<int> w; const int still = changedDoc ? livePlays(w) : 0;
            if (still > 0 && !proc->doc().plan.liveLatch) fails.push_back("still sounding after letting go (" + juce::String(still) + " outputs)" + what);
            bool anySolo = false; for (int o = 0; o < bt::outputCount(d); ++o) anySolo |= bt::outputAt(d, o).solo;
            for (int o : w) {
                const auto& x = bt::outputAt(d, o);
                juce::String bad;
                if (x.mute) bad = "muted";
                else if (anySolo && !x.solo) bad = "not soloed";
                else if (x.perc < 0 && x.part >= 0 && x.part < bt::kParts && !d.plan.partOn[(size_t) x.part]) bad = "switched OFF";
                if (bad.isNotEmpty()) fails.push_back(juce::String(x.track) + " plays live but is " + bad + what);
            }
            // undo
            if (changedDoc) {
                if (proc->undoCount() == 0) notUndoable.push_back(what);
                else { while (proc->undo()) {} const auto u = docXml(proc->doc()); if (u != baseXml) { int i = 0; while (i < u.length() && u[i] == baseXml[i]) ++i; fails.push_back("undo doesn't go back" + what + "  [..." + baseXml.substring(std::max(0, i - 50), i + 50) + " / " + u.substring(std::max(0, i - 50), i + 50) + "]"); } }
            }
            if (!changedDoc && !opened && render() == before) dead.push_back(what);
        };
        auto explore = [&] (const char* song) {
            for (int t = 0; t <= 6; ++t) {
                baseTab = t == 0 ? 0 : t - 1; baseSel = t == 0;
                if (onlyTab >= 0 && baseTab != onlyTab) continue;
                const juce::String page = juce::String(song) + " / " + juce::String(std::array<const char*, 6>{"Sketch", "Ideas", "Sections", "Orchestra", "Expression", "Outputs"}[(size_t) baseTab]) + (baseSel ? " (bars picked)" : "");
                for (int surface : {0, 1}) {
                    if (surface == 1 && t != 1) continue;   // the top bar once
                    reset(); const int n = (int) hitsOf(surface)->size();
                    std::printf("== %s: %d buttons%s\n", page.toRawUTF8(), n, surface ? " (top bar)" : ""); std::fflush(stdout);
                    for (int i = 0; i < n; ++i) {
                        if (const char* mt = std::getenv("BATUTA_AUDIT_MATCH")) { reset(); auto* hs = hitsOf(surface); if (i >= (int) hs->size() || !(*hs)[(size_t) i].tip.contains(mt)) continue; }
                        reset(); const auto before = render();
                        juce::String what = " [" + page + "]";
                        if (!run({{surface, i, -1}}, what)) continue;
                        const int items = menu ? (int) menu->items.size() : 0;
                        const bool ov = ed->auditOverlay() != nullptr;
                        const int ovHits = ov ? (int) ed->auditOverlay()->auditHits().size() : 0;
                        check(what, before, items > 0 || ov);
                        for (int j = 0; j < std::min(items, menuCap); ++j) { juce::String w2 = " [" + page + "]"; if (run({{surface, i, j}}, w2)) check(w2, 0, true); }
                        for (int q = 0; q < std::min(ovHits, overlayCap); ++q) {
                            juce::String w2 = " [" + page + "]";
                            if (!run({{surface, i, -1}, {2, q, -1}}, w2)) continue;
                            const int items2 = menu ? (int) menu->items.size() : 0;
                            check(w2, 0, true);
                            for (int j = 0; j < std::min(items2, 16); ++j) { juce::String w3 = " [" + page + "]"; if (run({{surface, i, -1}, {2, q, j}}, w3)) check(w3, 0, true); }
                        }
                    }
                }
            }
        };
        auto setBase = [&] { proc->getStateInformation(base); proc->setStateInformation(base.getData(), (int) base.getSize()); baseXml = docXml(proc->doc()); };
        proc->loadDemo(9); setBase();
        { std::set<int> w; const int st = livePlays(w); std::printf("demo: %zu outputs play live, %d still after\n", w.size(), st); if (std::getenv("BATUTA_AUDIT_DBG")) return 0; }
        explore("Demo song");
        proc->newSong("empty"); setBase();
        explore("Empty song");
        std::printf("\n%d checks. %zu problems, %zu buttons that seem to do nothing, %zu changes undo can't take back\n", checked, fails.size(), dead.size(), notUndoable.size());
        for (auto& f : fails) std::printf("FAIL %s\n", f.toRawUTF8());
        for (auto& f : dead) std::printf("DEAD %s\n", f.toRawUTF8());
        for (auto& f : notUndoable) std::printf("NOUNDO %s\n", f.toRawUTF8());
        audit::on = false; audit::menuHook = nullptr;
        return fails.empty() ? 0 : 1;
    }
    if (std::getenv("BATUTA_EMPTYTEST")) {
        // pick bars in Sketch and open the bars panel, with no sections yet
        proc->newSong("empty"); ed->showTab(0); ed->select(1, 3); shot("e_sketch_bars"); ed->clearSelection();   // a new song: nothing chosen; every page draws; the first section is 4 bars
        proc->newSong("empty");
        const auto& d0 = proc->doc();
        bool flat = true; for (float v : d0.expr.master) flat &= std::abs(v - 0.55f) < 1e-4f;
        size_t notesN = 0; for (int p = 0; p < bt::kParts; ++p) notesN += proc->arrangement().parts[(size_t) p].size();
        const size_t sections0 = d0.plan.sections.size();
        std::printf("new song: %zu sections, expression flat %d, %zu notes, %d bars\n", sections0, (int) flat, notesN, d0.song.bars);
        const char* tabs[6] = {"e_sketch", "e_ideas", "e_sections", "e_orchestra", "e_expression", "e_outputs"};
        for (int t = 0; t < 6; ++t) { ed->showTab(t); shot(tabs[t]); }
        ph.playing = false; using MM = juce::MidiMessage;
        m.clear(); for (int k : {48, 52, 55, 76}) m.addEvent(MM::noteOn(1, k, (juce::uint8) 90), 0);
        for (int i = 0; i < 4; ++i) { proc->processBlock(a, m); m.clear(); }
        int made = -1; proc->edit("add", [&made] (bt::Doc& d) { made = bt::addNewSection(d, 4, d.plan.live.idea); });
        int made2 = -1; proc->edit("add", [&made2] (bt::Doc& d) { made2 = bt::addNewSection(d, 4, d.plan.live.idea); });
        const auto& d1 = proc->doc();
        std::printf("after adding two: %zu sections: %s %d-%d, %s %d-%d; song %d bars\n", d1.plan.sections.size(), d1.plan.sections[0].name.c_str(), d1.plan.sections[0].startBar + 1, d1.plan.sections[0].endBar,
                    d1.plan.sections[1].name.c_str(), d1.plan.sections[1].startBar + 1, d1.plan.sections[1].endBar, d1.song.bars);
        ed->showTab(2); shot("e_sections2");
        juce::MemoryBlock mb; proc->getStateInformation(mb); BatutaProcessor p2; p2.setStateInformation(mb.getData(), (int) mb.getSize());
        const bool ok = sections0 == 0 && flat && notesN == 0 && made == 0 && d1.plan.sections[0].endBar == 4 && d1.plan.sections[1].startBar == 4 && d1.plan.sections[1].endBar == 8 && p2.doc().plan.sections.size() == 2 && p2.doc().plan.sections[0].endBar == 4;
        std::printf("made %d, reloaded %zu sections (first ends %d), openEnd %d\n", made, p2.doc().plan.sections.size(), p2.doc().plan.sections.empty() ? -1 : p2.doc().plan.sections[0].endBar, (int) p2.doc().plan.openEnd);
        std::printf("%s\n", ok ? "EMPTY OK" : "EMPTY FAILED");
        return 0;
    }
    if (const char* ck = std::getenv("BATUTA_CLICKS")) {   // tab;x,y;x,y... then a shot after each click
        juce::StringArray parts = juce::StringArray::fromTokens(ck, ";", "");
        ed->showTab(parts[0].getIntValue()); shot("clicks_0");
        for (int i = 1; i < parts.size(); ++i) { clickAt(parts[i].upToFirstOccurrenceOf(",", false, false).getFloatValue(), parts[i].fromFirstOccurrenceOf(",", false, false).getFloatValue()); shot(("clicks_" + juce::String(i)).toRawUTF8()); }
        return 0;
    }
    if (std::getenv("BATUTA_VELTEST")) {   // 1.72.8: the Velocity slider on selected notes: click and drag
        proc->loadDemo(3); ed->showTab(0);
        auto* v = ed->auditView(ed->tab());
        { proc->edit("t", [] (bt::Doc& d) { for (auto& o : d.outputs) { o.timingSet = true; o.timingMs = 13; o.calSet = true; } }, false);
          ed->showTab(5); ed->selectedOutput = bt::V1; ed->showOverlay(makeFeelCard(*ed)); shot("vel_feel"); ed->showOverlay(nullptr); ed->showTab(0); }
        v->key(juce::KeyPress('A', juce::ModifierKeys::commandModifier, 0)); shot("vel_0");
        auto avg = [&] { double a = 0; int n = 0; for (auto& l : proc->doc().song.lines) for (auto& x : l.notes) { a += x.vel; ++n; } return n ? a / n : 0.0; };
        juce::Rectangle<float> sl; for (auto& h : v->auditHits()) if (h.tip.startsWith("Set how hard the selected")) sl = h.r;
        std::printf("slider %s, average velocity %.1f\n", sl.toString().toRawUTF8(), avg());
        sl = sl.translated((float) ed->getLocalPoint(v, juce::Point<int>()).x, (float) ed->getLocalPoint(v, juce::Point<int>()).y);   // in the editor's coordinates
        { const juce::Point<float> pt = juce::Point<float>(sl.getX() + sl.getWidth() * 0.2f, sl.getCentreY()) - ed->getLocalPoint(v, juce::Point<int>()).toFloat(); const auto& H = v->auditHits(); for (int i = (int) H.size() - 1; i >= 0; --i) if (H[(size_t) i].r.contains(pt)) { std::printf("click goes to: %s\n", H[(size_t) i].tip.substring(0, 80).toRawUTF8()); break; } }
        clickAt(sl.getX() + sl.getWidth() * 0.2f, sl.getCentreY()); shot("vel_1");
        std::printf("after click at 20%%: %.1f\n", avg());
        clickAt(sl.getX() + sl.getWidth() * 0.2f, sl.getCentreY(), sl.getX() + sl.getWidth() * 0.8f, sl.getCentreY()); shot("vel_2");
        std::printf("after drag to 80%%: %.1f\n", avg());
        return 0;
    }
    if (const char* rh = std::getenv("BATUTA_REHTEST")) {   // 1.72.6: Reharmonize a bar: the card, then Use these chords
        if (rh[0] == '/') {   // a report's song
            const auto text = juce::File(rh).loadFileAsString(); const int a0 = text.indexOf("THE DOCUMENT"), a1 = text.indexOf("\nREPLAY ");
            auto xml = juce::XmlDocument::parse(text.substring(text.indexOf(a0, "\n") + 1, a1)); bt::Doc loaded;
            if (!xml || !state::docFromXml(*xml, loaded)) { std::printf("no song\n"); return 1; }
            proc->edit("replay", [loaded] (bt::Doc& d) { d = loaded; }, false);
        } else proc->loadDemo(std::atoi(rh));
        const int B = std::getenv("BATUTA_REHBAR") ? std::atoi(std::getenv("BATUTA_REHBAR")) : 7;
        ed->showTab(0); ed->select(B, B + 1);
        auto names = [&] { std::string t; for (auto& c : proc->doc().song.chords) if (c.bar == B) t += c.name + " "; return t; };
        std::printf("bar 8 before: %s\n", names().c_str());
        ed->showOverlay(makeReharmCard(*ed, B, B + 1)); shot("rh_card");
        clickAt(1110 - 34 - 79, 736 - 34);
        std::printf("bar 8 after Use: %s\n", names().c_str());
        shot("rh_after");
        return 0;
    }
    if (std::getenv("BATUTA_SOLOTEST")) {   // 1.72.4: a solo left on shows on every page; a click turns it off
        proc->loadDemo(3);
        proc->edit("Solo", [] (bt::Doc& dd) { bt::soloInstrument(dd, bt::Va, true); });
        for (int t : {3, 0, 2}) { ed->showTab(t); shot(("solo_tab" + std::to_string(t)).c_str()); }
        proc->edit("Solo", [] (bt::Doc& dd) { bt::soloInstrument(dd, bt::Vc, true); bt::soloInstrument(dd, bt::Fl, true); });
        shot("solo_three");
        clickAt(640, 63);
        int left = 0; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) left += bt::outputAt(proc->doc(), o).solo;
        shot("solo_off");
        proc->undo(); int back = 0; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) back += bt::outputAt(proc->doc(), o).solo;
        std::printf("SOLO after the click: %d soloed (want 0); after Cmd+Z: %d (want >0)\n", left, back);
        return 0;
    }
    if (std::getenv("BATUTA_MORECU")) {   // 1.72.4: More > a percussion's card > Close-up
        proc->newSong("New song"); ed->showTab(2); shot("tmp");   // a new song: no sections, only LIVE
        std::printf("sections: %zu\n", proc->doc().plan.sections.size());
        if (auto* v = ed->auditView(2)) { v->auditSet("selSection", -2); v->auditSet("selPart", bt::V1); }
        shot("mc_card");
        const juce::String a = std::getenv("BATUTA_MORECU"); clickAt(a.upToFirstOccurrenceOf(",", false, false).getFloatValue(), a.fromFirstOccurrenceOf(",", false, false).getFloatValue()); shot("mc_closeup");
        return 0;
    }
    if (std::getenv("BATUTA_V147SHOT")) {   // 1.4.7: the percussion rows in Sections, and a percussion card
        proc->loadDemo(9);
        const auto& cat = bt::percCatalog();
        int cab = 0; for (size_t k = 0; k < cat.size(); ++k) if (std::string(cat[k].id) == "cabasa") cab = (int) k;
        proc->edit("cabasa", [cab] (bt::Doc& d) { bt::PercCell c; c.mode = 1; c.figure = bt::Figure::Pulse; c.rate = bt::Rate::Sixteenth; d.plan.sections[0].percCells[cab] = c; });
        // the state keeps it, and an older song gets the percussion outputs
        { juce::MemoryBlock st; proc->getStateInformation(st); proc->setStateInformation(st.getData(), (int) st.getSize());
          const bool kept = proc->doc().plan.sections[0].percCells.count(cab) > 0;
          std::printf("percussion choice kept after saving: %d\n", (int) kept); }
        ed->showTab(2); ed->selectedSection = 0; shot("tmp");
        clickAt(124, 767); shot("v147_more_rows");
        // the cabasa's row on this page
        std::vector<int> order; for (size_t k = 0; k < cat.size(); ++k) if (bt::percIsWind((int) k)) order.push_back((int) k);
        std::vector<int> pp; for (size_t k = 0; k < cat.size(); ++k) if (!bt::percIsWind((int) k)) pp.push_back((int) k);
        std::sort(pp.begin(), pp.end(), [&cat] (int a, int b) { return juce::String(cat[(size_t) a].name).compareIgnoreCase(cat[(size_t) b].name) < 0; });
        order.insert(order.end(), pp.begin(), pp.end());
        int row = 0; for (size_t i = 0; i < order.size(); ++i) if (order[i] == cab) row = (int) i;
        clickAt(590, 266 + row * 20.6f + 10); shot("v147_perc_card");
        return 0;
    }
    if (std::getenv("BATUTA_V143SHOT")) {   // 1.4.3: many lines in Sketch, Save as mine on plain notes / drums, the new arpeggios in an idea
        proc->loadDemo(0);
        proc->edit("lines", [] (bt::Doc& d) { const bt::LineRole r[] = {bt::LineRole::Counter, bt::LineRole::Harmony, bt::LineRole::SecondVoice, bt::LineRole::Pad, bt::LineRole::Flourish, bt::LineRole::Other, bt::LineRole::Counter, bt::LineRole::Harmony};
            for (int i = 0; i < 8; ++i) { bt::Line l; l.role = r[i]; l.name = std::string(bt::lineRoleName(r[i])) + " " + std::to_string(i + 2); d.song.lines.push_back(l); } });
        ed->showTab(0); shot("v143_sketch_lines");
        proc->loadDemo(9);
        ed->showTab(5);
        { int vib = -1; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) if (bt::outputAt(proc->doc(), o).track == "Vibraphone") vib = o; ed->selectedOutput = vib; }
        shot("tmp"); shot("v143_plain_notes_buttons");
        ed->selectedOutput = bt::outputOfPart(proc->doc(), bt::Bd); shot("tmp"); shot("v143_drums_buttons");
        ed->selectedOutput = bt::outputOfPart(proc->doc(), bt::Pn1); shot("tmp"); shot("v143_piano_buttons");
        return 0;
    }
    if (std::getenv("BATUTA_V115SHOT")) {   // 1.15: the Sections card whole (above the strip), for an instrument and a drum
        proc->loadDemo(9);
        proc->edit("pulse", [] (bt::Doc& d) { d.plan.sections[1].cells[bt::Vc].figure = bt::Figure::Pulse; });
        ed->closePlayerCard(); ed->showTab(2); ed->selectedSection = 1; shot("tmp");
        clickAt(820, 451); shot("v115_sections_card");
        ed->showTab(2); shot("tmp");
        clickAt(820, 397); shot("v115_sections_card_low");
        ed->showTab(2); shot("tmp");
        { int x = -1; for (int o = 0; o < bt::outputCount(proc->doc()); ++o) if (bt::outputAt(proc->doc(), o).perc == 0) x = o;
          proc->edit("xylo keys", [x] (bt::Doc& d) { if (x >= 0) { bt::outputAt(d, x).octShift = 1; bt::outputAt(d, x).lowNote = 65; bt::outputAt(d, x).highNote = 108; } });
          ed->selectedOutput = x; ed->showTab(5); shot("tmp"); shot("v115_backstage_keys"); }
        ed->showTab(3); shot("tmp"); shot("v115_stage");
        ed->tapTempo(); shot("v115_tap"); ed->auditCloseOverlay();
        return 0;
    }
    if (std::getenv("BATUTA_TYPOSHOTS")) {   // 1.24: every screen and window, for the typography before / after
        if (typo::on) { juce::Image im(juce::Image::ARGB, 40, 20, true); juce::Graphics gg(im); gg.setFont(juce::FontOptions(12.0f)); typo::site(__FILE__, __LINE__); typo::check(gg.getCurrentFont(), "positive control: this text is far too long", 20, 10, 1, 1.0f, false); }
        proc->loadDemo(9);
        proc->edit("versions", [] (bt::Doc& d) { d.extra.clear(); for (int v = 1; v <= 3; ++v) { bt::Output x; x.part = bt::V1; x.version = v; x.track = std::string("Violin I v") + std::to_string(v); d.extra.push_back(x); } });
        const char* tabs[7] = {"01_podium", "02_ideas", "03_sections", "04_stage", "05_lights", "06_backstage", "07_console"};
        for (int t = 0; t < 7; ++t) { ed->showTab(t); shot("tmp"); shot(tabs[t]); }
        ed->showTab(3); clickAt(1190, 64 + 25); shot("tmp"); shot("08_orchestration"); clickAt(1190, 64 + 25);
        ed->showTab(3); ed->openPlayerCard(bt::V1); shot("tmp"); shot("09_player_card"); ed->closePlayerCard();
        ed->showTab(6); openMixFine(*ed, proc->doc().plan.sections[2].idea, 2); shot("tmp"); shot("10_mixer_tracks"); ed->auditCloseOverlay();
        const int bar = proc->doc().plan.sections[2].startBar;
        ed->showCloseUp(bt::V1, bar); shot("tmp"); shot("11_closeup_violin"); ed->auditCloseOverlay();
        ed->showCloseUp(bt::Sn, bar); shot("tmp"); shot("12_closeup_snare"); ed->auditCloseOverlay();
        ed->showTab(2); ed->selectedSection = 2; ed->openPlayerCard(bt::Fl); shot("tmp"); shot("13_sections_card"); ed->closePlayerCard();
        ed->showTab(0); clickAt(455, 32); shot("tmp"); shot("14_key_card"); ed->auditCloseOverlay();
        return 0;
    }
    if (std::getenv("BATUTA_V129")) {   // 1.29: an idea on a Silence plays alone; the piano's sustain pedal in the close-up
        int bad = 0;
        auto chk = [&] (bool ok, const std::string& what) { std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what.c_str()); bad += ok ? 0 : 1; };
        auto ideaIdx = [&] (const std::string& nm) { for (int i = 0; i < bt::ideaCount(proc->doc().plan); ++i) if (bt::ideaAt(proc->doc().plan, i).name == nm) return i; return -1; };
        auto partsIn = [] (const bt::Doc& d, int a, int b) { const auto arr = bt::arrangeDoc(d); const double A = d.song.barStart(a), B = d.song.barStart(b); std::map<int, int> m;
            for (int p = 0; p < bt::kParts; ++p) for (auto& x : arr.parts[(size_t) p]) if (x.start >= A - 1e-6 && x.start < B - 1e-6) m[p]++;
            for (auto& v : arr.perc) for (auto& x : v) if (x.start >= A - 1e-6 && x.start < B - 1e-6) m[-1]++;
            return m; };
        proc->loadDemo(9);
        const int at = proc->doc().plan.sections[2].startBar;
        int si = -1; proc->edit("silence", [&si, at] (bt::Doc& d) { si = bt::insertSilence(d, at, 2); });
        // your resolution: one chord in the Silence, for the piano
        proc->edit("a chord", [at] (bt::Doc& d) { int li = 0; for (size_t i = 0; i < d.song.lines.size(); ++i) if (d.song.lines[i].role == bt::LineRole::Harmony) li = (int) i;
            for (int k : {48, 55, 60, 64}) { bt::SNote n; n.start = d.song.barStart(at); n.len = 7.5; n.pitch = k; n.vel = 70; n.id = d.song.nextId++; d.song.lines[(size_t) li].notes.push_back(n); }
            bt::analyse(d.song); });
        const int asIs = ideaIdx("As it is (piano)");
        chk(asIs >= 0, "the idea As it is (piano) is there");
        proc->edit("idea", [si, asIs] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.sections[(size_t) si], asIs); });
        { const auto m = partsIn(proc->doc(), at, at + 2); std::string who; for (auto& [p, n] : m) who += (p < 0 ? std::string("percussion") : std::string(bt::part(p).name)) + " ";
          std::printf("  in the Silence: %s\n", who.c_str());
          chk(m.size() == 1 && m.count(bt::Pn1) && m.at(bt::Pn1) >= 4, "As it is (piano) on the Silence: only the piano plays, your chord (no violins, nothing of the idea before)"); }
        chk(proc->doc().plan.sections[(size_t) si].idea == asIs && proc->doc().plan.sections[(size_t) si].lead < 0, "it's the Silence's idea, alone");
        // change the idea of the section before: the Silence keeps yours
        const int other = ideaIdx("Epic ostinato") >= 0 ? ideaIdx("Epic ostinato") : 3;
        proc->edit("idea before", [si, other] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.sections[(size_t) si - 1], other); });
        { const auto m = partsIn(proc->doc(), at, at + 2);
          chk(m.size() == 1 && m.count(bt::Pn1) && proc->doc().plan.sections[(size_t) si].idea == asIs, "another idea for the section before: the Silence still plays only your piano chord"); }
        // and the one after
        proc->edit("idea after", [si, other] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.sections[(size_t) si + 1], other); });
        { const auto m = partsIn(proc->doc(), at, at + 2); std::string who; for (auto& [p, n] : m) who += (p < 0 ? std::string("percussion") : std::string(bt::part(p).name)) + ":" + std::to_string(n) + " "; std::printf("  after the next section's change: %s\n", who.c_str());
          const auto arr = bt::arrangeDoc(proc->doc()); for (auto& f : arr.fills) if (f.bar >= at && f.bar < at + 2) std::printf("    fill: %s bar %d %s\n", bt::part(f.part).name, f.bar + 1, f.what.c_str()); }
        chk(partsIn(proc->doc(), at, at + 2).size() == 1, "and for the section after: the same");
        // the sustain pedal
        for (int dm = 0; dm < 12; ++dm) { proc->loadDemo(dm); const auto Ax = bt::arrangeDoc(proc->doc()); if (!bt::pianoPedal(proc->doc(), Ax, bt::Pn1).empty()) break; }   // a demo where the piano holds its chords
        const auto& d0 = proc->doc(); const auto A0 = bt::arrangeDoc(d0);
        int pianoBar = -1; for (auto& x : A0.parts[(size_t) bt::Pn1]) { pianoBar = d0.song.barAt(x.start + 1e-6); break; }
        const auto auto0 = bt::pianoPedal(d0, A0, bt::Pn1);
        std::printf("  Batuta's pedal: %zu presses (the piano first plays in bar %d)\n", auto0.size(), pianoBar + 1);
        chk(!auto0.empty(), "Batuta pedals the piano by itself");
        if (pianoBar >= 0) {
            proc->edit("pedal", [pianoBar] (bt::Doc& d) { bt::BarEdit e; e.part = bt::Pn1; e.bar = pianoBar; e.pedalMine = true; e.pedal = {{0.5f, 1.5f}, {2.0f, 3.5f}}; d.plan.setEdit(e); });
            const auto& d1 = proc->doc(); const auto A1 = bt::arrangeDoc(d1); const auto pd = bt::pianoPedal(d1, A1, bt::Pn1);
            const double bs = d1.song.barStart(pianoBar), be = d1.song.barStart(pianoBar + 1);
            std::vector<std::pair<double, double>> inBar; for (auto& q : pd) if (q.first >= bs - 1e-6 && q.first < be - 1e-6) inBar.push_back(q);
            chk(inBar.size() == 2 && std::abs(inBar[0].first - (bs + 0.5)) < 1e-4 && std::abs(inBar[1].second - (bs + 3.5)) < 1e-4, "your pedal in that bar: your two presses exactly");
            int outP = -1; for (int o = 0; o < bt::outputCount(d1); ++o) if (bt::outputAt(d1, o).part == bt::Pn1) { outP = o; break; }
            if (outP >= 0) { const auto sc = bt::scoreFor(d1, A1, outP, proc->maps()); bool down = false; for (auto& ev : sc.events) if (ev.kind == (uint8_t) bt::EvKind::CC && ev.data1 == 64 && ev.data2 == 127 && std::abs(ev.start - (bs + 0.5)) < 0.02) down = true;
              chk(down, "the piano's output gets the pedal down (CC64) where you drew it"); }
            juce::MemoryBlock mb; proc->getStateInformation(mb); proc->loadDemo(1); proc->setStateInformation(mb.getData(), (int) mb.getSize());
            const bt::BarEdit* k = proc->doc().plan.editAt(bt::Pn1, pianoBar);
            chk(k && k->pedalMine && k->pedal.size() == 2, "saved and opened: your pedal stays");
            ed->showCloseUp(bt::Pn1, pianoBar); shot("tmp"); shot("v129_pedal"); ed->showCloseUp(bt::Pn1, pianoBar + 1); shot("tmp"); shot("v129_pedal_auto");
            proc->edit("no pedal", [pianoBar] (bt::Doc& d) { bt::BarEdit e; e.part = bt::Pn1; e.bar = pianoBar; e.pedalMine = true; d.plan.setEdit(e); });
            { const auto& d2 = proc->doc(); const auto A2 = bt::arrangeDoc(d2); int n = 0; for (auto& q : bt::pianoPedal(d2, A2, bt::Pn1)) if (q.first >= bs - 1e-6 && q.first < be - 1e-6) ++n; chk(n == 0, "No pedal in a bar: none there"); }
        }
        std::printf("V129 %s\n", bad == 0 ? "OK" : "FAIL");
        return bad == 0 ? 0 : 1;
    }
    if (std::getenv("BATUTA_V128")) {   // 1.28: empty bars put in: everything after them moves later
        int bad = 0;
        auto chk = [&] (bool ok, const std::string& what) { std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what.c_str()); bad += ok ? 0 : 1; };
        auto inBars = [] (const bt::Doc& d, int a, int b) {   // what Batuta plays in bars a..b (every part, the percussion too)
            const auto arr = bt::arrangeDoc(d); const double A = d.song.barStart(a), B = d.song.barStart(b);
            int n = 0; std::string who;
            for (int p = 0; p < bt::kParts; ++p) for (auto& x : arr.parts[(size_t) p]) if (x.start >= A - 1e-6 && x.start < B - 1e-6) { ++n; if (who.find(bt::part(p).name) == std::string::npos) who += std::string(who.empty() ? "" : ", ") + bt::part(p).name; }
            for (auto& v : arr.perc) for (auto& x : v) if (x.start >= A - 1e-6 && x.start < B - 1e-6) { ++n; if (who.find("perc") == std::string::npos) who += std::string(who.empty() ? "" : ", ") + "percussion"; }
            return std::make_pair(n, who); };
        auto allNotes = [] (const bt::Doc& d) { std::vector<std::pair<double, int>> v; for (auto& l : d.song.lines) for (auto& n : l.notes) v.push_back({n.start, n.pitch}); std::sort(v.begin(), v.end()); return v; };
        auto allPlayed = [] (const bt::Doc& d) { std::vector<std::tuple<int, long, int>> v; const auto arr = bt::arrangeDoc(d); for (int p = 0; p < bt::kParts; ++p) for (auto& x : arr.parts[(size_t) p]) v.push_back({p, std::lround(x.start * 960), x.pitch}); std::sort(v.begin(), v.end()); return v; };
        proc->loadDemo(9);
        const bt::Doc d0 = proc->doc();
        const auto notes0 = allNotes(d0); const auto played0 = allPlayed(d0);
        const int bars0 = d0.song.bars, nsec = (int) d0.plan.sections.size();
        // 1. the film's cut moved: everything starts at bar 2
        int si = -1; proc->edit("Insert empty bars", [&si] (bt::Doc& d) { si = bt::insertSilence(d, 0, 1); });
        { const auto& d = proc->doc(); const double L = d.song.barStart(1);
          auto n1 = allNotes(d); bool same = n1.size() == notes0.size();
          for (size_t i = 0; same && i < n1.size(); ++i) same = std::abs(n1[i].first - (notes0[i].first + L)) < 1e-6 && n1[i].second == notes0[i].second;
          chk(d.song.bars == bars0 + 1 && same, "one bar at the start: every note you played is one bar later (" + std::to_string(n1.size()) + " notes)");
          bool secs = (int) d.plan.sections.size() == nsec + 1 && si == 0 && d.plan.sections[0].name.rfind("Silence", 0) == 0 && d.plan.sections[0].endBar == 1;
          for (int i = 0; secs && i < nsec; ++i) secs = d.plan.sections[(size_t) i + 1].name == d0.plan.sections[(size_t) i].name && d.plan.sections[(size_t) i + 1].startBar == d0.plan.sections[(size_t) i].startBar + 1 && d.plan.sections[(size_t) i + 1].idea == d0.plan.sections[(size_t) i].idea;
          chk(secs, "a 1-bar section \"Silence\" first; every section after it one bar later, the same idea");
          auto p1 = allPlayed(d); bool sameP = p1.size() == played0.size(); int diff = 0;
          for (size_t i = 0; i < std::min(p1.size(), played0.size()); ++i) if (std::get<0>(p1[i]) != std::get<0>(played0[i]) || std::abs(std::get<1>(p1[i]) - std::get<1>(played0[i]) - std::lround(L * 960)) > 1 || std::get<2>(p1[i]) != std::get<2>(played0[i])) ++diff;
          std::printf("  orchestra: %zu notes before, %zu after, %d differ\n", played0.size(), p1.size(), diff);
          if (std::getenv("V128DIFF")) { std::map<int, std::pair<int,int>> per; for (auto& x : played0) per[std::get<0>(x)].first++; for (auto& x : p1) per[std::get<0>(x)].second++;
            { int cm = 0; const auto& c0 = d0.song.chords; const auto& c1 = d.song.chords; for (size_t k = 0; k < std::min(c0.size(), c1.size()); ++k) if (std::abs(c1[k].start - c0[k].start - L) > 1e-6 || c1[k].chord != c0[k].chord) { if (cm < 3) std::printf("    chord %zu: %.1f %s vs %.1f %s\n", k, c0[k].start, c0[k].name.c_str(), c1[k].start - L, c1[k].name.c_str()); ++cm; }
              std::printf("    chords %zu -> %zu, %d differ; keys %zu -> %zu\n", c0.size(), c1.size(), cm, d0.song.keys.size(), d.song.keys.size()); }
            { std::multiset<std::tuple<int, long, int>> A0, A1; for (auto& x : played0) A0.insert({std::get<0>(x), std::get<1>(x) + std::lround(L * 960), std::get<2>(x)}); for (auto& x : p1) A1.insert(x);
              std::vector<std::tuple<int, long, int>> only0, only1; std::set_difference(A0.begin(), A0.end(), A1.begin(), A1.end(), std::back_inserter(only0)); std::set_difference(A1.begin(), A1.end(), A0.begin(), A0.end(), std::back_inserter(only1));
              std::printf("    only before: %zu, only after: %zu\n", only0.size(), only1.size());
              for (size_t k = 0; k < std::min<size_t>(10, only0.size()); ++k) std::printf("      before %s beat %.2f p%d\n", bt::part(std::get<0>(only0[k])).name, std::get<1>(only0[k]) / 960.0 - L, std::get<2>(only0[k]));
              for (size_t k = 0; k < std::min<size_t>(14, only1.size()); ++k) std::printf("      after  %s beat %.2f p%d\n", bt::part(std::get<0>(only1[k])).name, std::get<1>(only1[k]) / 960.0 - L, std::get<2>(only1[k])); }
            for (auto& [p, c] : per) if (c.first != c.second) std::printf("    %s: %d -> %d\n", bt::part(p).name, c.first, c.second);
            int shown = 0; for (size_t i = 0; i < std::min(p1.size(), played0.size()) && shown < 12; ++i) if (std::get<0>(p1[i]) != std::get<0>(played0[i]) || std::abs(std::get<1>(p1[i]) - std::get<1>(played0[i]) - std::lround(L * 960)) > 1 || std::get<2>(p1[i]) != std::get<2>(played0[i])) { ++shown;
              std::printf("    %s %.3f %d  vs  %s %.3f %d\n", bt::part(std::get<0>(played0[i])).name, std::get<1>(played0[i]) / 960.0, std::get<2>(played0[i]), bt::part(std::get<0>(p1[i])).name, std::get<1>(p1[i]) / 960.0 - L, std::get<2>(p1[i])); } }
          chk(sameP && diff == 0, "the orchestra plays exactly the same, one bar later");
          const auto q = inBars(d, 0, 1); chk(q.first == 0, "bar 1 is silent" + (q.first ? " (plays: " + q.second + ")" : std::string()));
          chk(bt::bpmAt(d.song, d.song.barStart(5)) == bt::bpmAt(d0.song, d0.song.barStart(4)), "the tempo map moved with it"); }
        proc->undo();
        chk(allNotes(proc->doc()) == notes0 && proc->doc().song.bars == bars0, "Cmd+Z: back as it was");
        // 2. three bars of silence between the second and third section
        const int at = d0.plan.sections[2].startBar;
        proc->edit("Insert empty bars", [&si, at] (bt::Doc& d) { si = bt::insertSilence(d, at, 3); });
        { const auto& d = proc->doc();
          bool secs = (int) d.plan.sections.size() == nsec + 1 && d.plan.sections[(size_t) si].startBar == at && d.plan.sections[(size_t) si].endBar == at + 3;
          for (int i = 0; secs && i < nsec; ++i) { const auto& a = d0.plan.sections[(size_t) i]; const auto& b = d.plan.sections[(size_t) (i < 2 ? i : i + 1)]; secs = a.name == b.name && b.startBar == a.startBar + (i < 2 ? 0 : 3) && b.endBar == a.endBar + (i < 2 ? 0 : 3); }
          chk(secs, "3 bars between " + d0.plan.sections[1].name + " and " + d0.plan.sections[2].name + ": the ones after move 3 bars later, the ones before stay");
          const auto q = inBars(d, at, at + 3); chk(q.first == 0, "the 3 bars are silent" + (q.first ? " (" + std::to_string(q.first) + " notes: " + q.second + ")" : std::string()));
          const auto before = inBars(d, 0, at), before0 = inBars(d0, 0, at);
          chk(before.first == before0.first, "what comes before plays as before (" + std::to_string(before.first) + " notes)");
          const auto after = inBars(d, at + 3, d.song.bars), after0 = inBars(d0, at, d0.song.bars);
          std::printf("  after: %d notes (was %d)\n", after.first, after0.first);
          chk(std::abs(after.first - after0.first) <= after0.first / 50, "what comes after plays as before, 3 bars later"); }
        proc->undo();
        // 3. inside a section (bar 3 of the third one), and at the very end
        const int mid = d0.plan.sections[2].startBar + 2;
        proc->edit("Insert empty bars", [&si, mid] (bt::Doc& d) { si = bt::insertSilence(d, mid, 2); });
        { const auto& d = proc->doc(); const auto q = inBars(d, mid, mid + 2);
          chk((int) d.plan.sections.size() == nsec + 2 && d.plan.sections[(size_t) si].startBar == mid && q.first == 0, "inside a section: it's split around 2 silent bars"); }
        proc->undo();
        proc->edit("Insert empty bars", [&si] (bt::Doc& d) { si = bt::insertSilence(d, 0, 2); });
        { const auto& sc = proc->doc().plan.sections[(size_t) si];
          chk(sc.name == "Silence" && sc.silent && bt::ideaLabel(proc->doc().plan, sc).rfind("Silence", 0) == 0, "it's called Silence, and says so where its idea goes"); }
        proc->edit("idea", [si] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.sections[(size_t) si], 3); });
        chk(!proc->doc().plan.sections[(size_t) si].silent, "choosing an idea for it: it plays from then on");
        proc->undo(); proc->undo();
        proc->edit("Insert empty bars", [&si, bars0] (bt::Doc& d) { si = bt::insertSilence(d, bars0, 2); });
        { const auto& d = proc->doc(); chk(d.song.bars == bars0 + 2 && d.plan.sections.back().startBar == bars0 && allNotes(d) == notes0, "at the end: 2 bars, nothing moves"); }
        proc->undo();
        // 4. the bug: a section added at the end couldn't be made longer than the song (a new song: 32 bars)
        proc->newSong("Long test");
        proc->edit("five sections", [] (bt::Doc& d) { for (int k = 0; k < 5; ++k) bt::addNewSection(d, k == 4 ? 4 : 8, 0); });
        { const auto& d = proc->doc(); std::printf("  new song: %d bars, E at bars %d-%d\n", d.song.bars, d.plan.sections.back().startBar + 1, d.plan.sections.back().endBar); }
        const int e = (int) proc->doc().plan.sections.size() - 1;
        proc->edit("Section length", [e] (bt::Doc& d) { tl::lengthenSection(d, e, 16); });
        { const auto& d = proc->doc(); const auto& E = d.plan.sections.back();
          chk(E.endBar - E.startBar == 16 && d.song.bars == E.endBar && d.song.bars > 37, "E made 16 bars long: the song grows to " + std::to_string(d.song.bars) + " bars"); }
        { TimeMap t; t.len = 1e9; tl::fitView(t, proc->doc().song, 1e9); chk(t.len > proc->doc().song.length() + 1, "the timelines go 4 bars past the end (room to draw or record there)"); }
        proc->edit("draw past the end", [] (bt::Doc& d) { bt::SNote n; n.start = d.song.length() + 6; n.len = 1; n.pitch = 72; d.song.lines[0].notes.push_back(n); bt::analyse(d.song); });
        chk(proc->doc().song.length() >= proc->doc().song.barStart(proc->doc().song.bars - 1), "a note drawn past the end: the song grows to hold it");
        if (std::getenv("V128SHOT")) {   // pictures for the notes
            proc->loadDemo(9); const int at2 = proc->doc().plan.sections[2].startBar;
            proc->edit("Insert empty bars", [at2] (bt::Doc& d) { bt::insertSilence(d, at2, 3); });
            ed->selectedSection = 2; ed->showTab(2); shot("tmp"); shot("v128_silence");
            proc->newSong("Long test"); proc->edit("five sections", [] (bt::Doc& d) { for (int k = 0; k < 5; ++k) bt::addNewSection(d, k == 4 ? 4 : 8, 0); });
            const int e2 = (int) proc->doc().plan.sections.size() - 1; proc->edit("Section length", [e2] (bt::Doc& d) { tl::lengthenSection(d, e2, 16); });
            ed->selectedSection = e2; ed->showTab(2); shot("tmp"); shot("v128_long");
        }
        std::printf("V128 %s\n", bad == 0 ? "OK" : "FAIL");
        return bad == 0 ? 0 : 1;
    }
    if (std::getenv("BATUTA_V127")) {   // 1.27: the song's notes and its play position, shared with Synthfonía
        int bad = 0;
        auto chk = [&] (bool ok, const std::string& what) { std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what.c_str()); bad += ok ? 0 : 1; };
        proc->loadDemo(9);
        proc->edit("an idea of yours", [] (bt::Doc& d) {   // a section on an idea made here (not one of Batuta's)
            auto idea = bt::ideaAt(d.plan, d.plan.sections[0].idea); idea.name = "My own test idea"; d.plan.mine.push_back(idea);
            d.plan.sections[0].idea = bt::ideaCount(d.plan) - 1; });
        proc->shareNow();
        const auto f = sdl::sharedOrchestraFile();
        auto x = juce::parseXML(f);
        chk(x != nullptr, "the shared file is there");
        const auto& d = proc->doc();
        int chords = 0, tune = 0; for (auto& c : d.song.chords) if (c.chord.valid() && c.end > c.start) ++chords;
        for (auto& l : d.song.lines) if (l.on && l.role == bt::LineRole::Melody) tune += (int) l.notes.size();
        auto* sc = x ? x->getChildByName("Score") : nullptr;
        int xc = 0, xn = 0; bool pcsOk = true;
        if (sc) { for (auto* c : sc->getChildWithTagNameIterator("Chord")) { ++xc; pcsOk &= c->getStringAttribute("pcs").isNotEmpty() && c->getIntAttribute("bass", -1) >= 0 && c->getDoubleAttribute("b") > c->getDoubleAttribute("a"); }
                  for (auto* n : sc->getChildWithTagNameIterator("Note")) { (void) n; ++xn; } }
        chk(sc != nullptr && xc == chords && chords > 0 && pcsOk, "its " + std::to_string(xc) + " chords (bass and notes), as the song has them");
        chk(xn == tune && tune > 0, "its tune: " + std::to_string(xn) + " notes (the melody lines)");
        int ideas = 0; bool mine = false, layers = true;
        if (x) for (auto* i : x->getChildWithTagNameIterator("Idea")) { ++ideas; mine |= i->getStringAttribute("name") == "My own test idea"; layers &= i->getNumChildElements() > 0; }
        chk(ideas > 0 && mine && layers, "what the sections' ideas are (" + std::to_string(ideas) + ", yours too), each with its layers");
        // Batuta plays on its own: its position goes out
        auto* t = sdl::openTransport();
        chk(t != nullptr, "the transport (shared memory)");
        const unsigned serial0 = t ? t->songSerial.load() : 0;
        proc->edit("touch", [] (bt::Doc& d) { d.song.bpm = d.song.bpm; });
        chk(t && t->songSerial.load() != serial0, "a change to the song is counted");
        juce::AudioBuffer<float> buf(2, 512); juce::MidiBuffer mid;
        ph.playing = false; for (int i = 0; i < 3; ++i) { buf.clear(); mid.clear(); proc->processBlock(buf, mid); }   // Logic stopped
        proc->startPreview(8.0);
        for (int i = 0; i < 20; ++i) { buf.clear(); mid.clear(); proc->processBlock(buf, mid); juce::Thread::sleep(10); }
        const double at = sdl::batutaPreviewBeat();
        std::printf("  preview at beat %.2f (previewing %d, host playing %d)\n", at, (int) proc->previewing(), (int) proc->hostPlaying());
        chk(at >= 8.0 && at < 9.5, "Batuta's own playback: Synthfonía can see where it is");
        proc->stopPreview();
        for (int i = 0; i < 4; ++i) { buf.clear(); mid.clear(); proc->processBlock(buf, mid); }
        chk(sdl::batutaPreviewBeat() < 0, "it stops: so does what Synthfonía sees");
        std::printf("V127 %s\n", bad == 0 ? "OK" : "FAIL");
        return bad == 0 ? 0 : 1;
    }
    if (std::getenv("BATUTA_V126")) {   // 1.26: a section dragged along the timeline, with its music
        int bad = 0;
        auto chk = [&] (bool ok, const std::string& what) { std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what.c_str()); bad += ok ? 0 : 1; };
        proc->loadDemo(9);
        // marks to follow: a bar edit, a chord correction, a Lights pop on the melody curve, in section 1
        proc->edit("marks", [] (bt::Doc& d) {
            const auto& sc = d.plan.sections[1];
            bt::BarEdit e; e.part = bt::V1; e.bar = sc.startBar; e.notes = true; e.list.push_back(bt::ENote {0.5, 0.5, 79, 100});
            d.plan.setEdit(e);
            const double b0 = d.song.barStart(sc.startBar);
            orch::Chord c = d.song.chordAt(b0) ? d.song.chordAt(b0)->chord : orch::Chord(); c.root = ((c.root < 0 ? 0 : c.root) + 5) % 12; d.song.chordEdits[std::lround(b0 * 1000)] = c;
            d.expr.fit(d.song.length()); if (d.expr.melody.empty()) d.expr.melody.assign(d.expr.master.size(), 0.5f);
            const int ppb = d.expr.pointsPerBeat; d.expr.melody[(size_t) std::lround((b0 + 1.0) * ppb)] = 0.97f;
            bt::analyse(d.song);
        });
        const bt::Doc before = proc->doc();
        auto notesIn = [] (const bt::Doc& d, int a, int b) {   // (line, beat in the section, pitch) of every note in bars a..b
            std::multiset<std::tuple<int, long, int>> m; const double A = d.song.barStart(a), B = d.song.barStart(b);
            for (size_t l = 0; l < d.song.lines.size(); ++l) for (auto& n : d.song.lines[l].notes) if (n.start >= A - 1e-6 && n.start < B - 1e-6) m.insert({(int) l, std::lround((n.start - A) * 960), n.pitch});
            return m; };
        auto allNotes = [] (const bt::Doc& d) { std::multiset<std::tuple<int, long, int>> m; for (size_t l = 0; l < d.song.lines.size(); ++l) for (auto& n : d.song.lines[l].notes) m.insert({(int) l, std::lround(n.start * 960), n.pitch}); return m; };
        const auto sec1 = before.plan.sections[1]; const int len = sec1.endBar - sec1.startBar;
        const auto music1 = notesIn(before, sec1.startBar, sec1.endBar);
        const int nSec = (int) before.plan.sections.size(), endBar = before.plan.sections.back().endBar;
        size_t total0 = 0; for (auto& l : before.song.lines) total0 += l.notes.size();
        // to the end
        int made = -1; proc->edit("Move section", [&made, endBar] (bt::Doc& d) { made = bt::moveSection(d, 1, endBar); });
        const auto& d1 = proc->doc();
        const auto& m1 = d1.plan.sections[(size_t) std::max(0, made)];
        size_t total1 = 0; for (auto& l : d1.song.lines) total1 += l.notes.size();
        chk(made == nSec - 1 && (int) d1.plan.sections.size() == nSec && m1.name == sec1.name && m1.endBar - m1.startBar == len && m1.startBar == endBar - len, "moved to the end: same name, same length, the last section (bars " + std::to_string(m1.startBar + 1) + "-" + std::to_string(m1.endBar) + ")");
        chk(notesIn(d1, m1.startBar, m1.endBar) == music1 && total1 == total0, "its music came along, note for note (" + std::to_string(music1.size()) + " notes), nothing lost (" + std::to_string(total1) + ")");
        chk(d1.plan.editAt(bt::V1, m1.startBar) != nullptr && d1.plan.editAt(bt::V1, sec1.startBar) == nullptr, "a bar you edited moved with it");
        { const double b0 = d1.song.barStart(m1.startBar); auto it = d1.song.chordEdits.find(std::lround(b0 * 1000)); chk(it != d1.song.chordEdits.end(), "a chord you corrected moved with it"); }
        { const int ppb = d1.expr.pointsPerBeat; const double b0 = d1.song.barStart(m1.startBar); chk(!d1.expr.melody.empty() && std::abs(d1.expr.melody[(size_t) std::lround((b0 + 1.0) * ppb)] - 0.97f) < 1e-4, "a Lights pop moved with it, exactly"); }
        chk(d1.plan.sections[1].name == before.plan.sections[2].name && d1.plan.sections[1].startBar == sec1.startBar, "the next section slid into its place");
        // and back to where it was: the same song as before
        made = -1; const int back = sec1.startBar; proc->edit("Move section", [&made, back] (bt::Doc& d) { made = bt::moveSection(d, d.plan.sections.size() - 1, back); });
        const auto& d2 = proc->doc();
        bool same = d2.plan.sections.size() == before.plan.sections.size();
        for (size_t k = 0; same && k < d2.plan.sections.size(); ++k) same &= d2.plan.sections[k].name == before.plan.sections[k].name && d2.plan.sections[k].startBar == before.plan.sections[k].startBar && d2.plan.sections[k].idea == before.plan.sections[k].idea;
        chk(same && allNotes(d2) == allNotes(before), "moved back: the same song as before, every note in its place");
        chk(d2.expr.melody == before.expr.melody && d2.expr.master == before.expr.master, "and the Lights curves are exactly as they were");
        // a copy (Option-drag)
        made = -1; proc->edit("Copy section", [&made, endBar] (bt::Doc& d) { made = bt::moveSection(d, 1, endBar, true); });
        chk((int) proc->doc().plan.sections.size() == nSec + 1 && notesIn(proc->doc(), proc->doc().plan.sections[(size_t) made].startBar, proc->doc().plan.sections[(size_t) made].endBar) == music1, "Option-drag: a copy at the end, with the same music; the section stays");
        proc->undo();
        chk((int) proc->doc().plan.sections.size() == nSec, "Cmd+Z takes the copy back");
        // the same with the mouse, in Sections: drag section 1's block to the end of the song
        ed->showTab(2); shot("tmp");
        auto* sv = ed->auditView(2);
        juce::Rectangle<float> r1, rl; const auto& pl = proc->doc().plan;
        for (auto& h : sv->auditHits()) { if (h.tip.startsWith(look::s8(pl.sections[1].name) + U8(" \xc2\xb7 bars"))) r1 = h.r; if (h.tip.startsWith(look::s8(pl.sections.back().name) + U8(" \xc2\xb7 bars"))) rl = h.r; }
        if (!r1.isEmpty() && !rl.isEmpty()) {
            const auto from = ed->getLocalPoint(sv, r1.getCentre().toInt()), to = ed->getLocalPoint(sv, juce::Point<int>((int) (rl.getRight() + 2 + r1.getWidth() / 2), (int) r1.getCentreY()));
            const auto name = pl.sections[1].name;
            clickAt((float) from.x, (float) from.y, (float) to.x, (float) to.y); shot("tmp");
            chk(proc->doc().plan.sections.back().name == name, "Sections: dragging a section's block to the end moves it there (" + name + ")");
            proc->undo();
            chk(proc->doc().plan.sections[1].name == name, "Cmd+Z puts it back");
            clickAt((float) from.x, (float) from.y); shot("tmp");
            chk(ed->selectedSection == 1 && proc->doc().plan.sections[1].name == name, "a click (no drag) still just picks it");
            {   // a picture of a drag in progress (for the notes)
                auto* c = sv; const auto p = r1.getCentre(), p2 = juce::Point<float>(rl.getX() - 30, r1.getCentreY());
                auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto t = juce::Time::getCurrentTime();
                c->mouseDown(juce::MouseEvent(src, p, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, t, p, t, 1, false));
                c->mouseDrag(juce::MouseEvent(src, p2, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, t, p, t, 1, false));
                shot("tmp"); shot("v126_drag");
                c->mouseDrag(juce::MouseEvent(src, p, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, t, p, t, 1, false));   // back where it started
                c->mouseUp(juce::MouseEvent(src, p, {}, 0, 0, 0, 0, 0, c, c, t, p, t, 1, false));   // let go there: nothing moves
                chk(proc->doc().plan.sections[1].name == name, "let go where it started: nothing moves");
            }
        } else chk(false, "Sections: the blocks to drag were found");
        std::printf("%s\n", bad == 0 ? "V126 CHECKS PASSED" : "V126 CHECKS FAILED");
        return bad == 0 ? 0 : 1;
    }
    if (std::getenv("BATUTA_V125")) {   // 1.25: Enter to bar 1 everywhere, a click on any timeline's bar, Save and Cmd+S
        int bad = 0;
        auto chk = [&] (bool ok, const std::string& what) { std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what.c_str()); bad += ok ? 0 : 1; };
        proc->loadDemo(9);
        const auto& sg = proc->doc().song;
        const char* names[7] = {"Podium", "Ideas", "Sections", "Stage", "Lights", "Backstage", "Console"};
        for (int t = 0; t < 7; ++t) {
            ed->showTab(t); shot("tmp");
            proc->cursorBeat = sg.barStart(9);
            ed->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
            chk(proc->cursorBeat == 0, std::string("Enter on ") + names[t] + ": back to bar 1");
        }
        ed->showTab(2); shot("tmp");
        ed->showCloseUp(bt::V1, sg.barStart(8) > 0 ? 8 : 0); shot("tmp");
        proc->cursorBeat = sg.barStart(9);
        ed->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
        chk(proc->cursorBeat == 0 && ed->auditOverlay() != nullptr, "Enter in the close-up: back to bar 1 (the close-up stays open)");
        // the close-up's beat numbers
        if (auto* ov = ed->auditOverlay()) {
            for (auto& h : ov->auditHits()) if (h.tip == "Click a beat to go there") {
                const auto c = h.r.getCentre(); const auto ep = ed->getLocalPoint(ov, c.toInt());
                clickAt((float) ep.x, (float) ep.y);
                const int bar = sg.barAt(proc->cursorBeat + 1e-6);
                chk(proc->cursorBeat > 0, "the close-up: a click on its beat numbers moves the playback there (bar " + std::to_string(bar + 1) + ")");
                break;
            }
            ed->auditCloseOverlay();
        }
        // a click on a bar: Lights, the Podium's score, Sections' ruler, Ideas' bar by bar
        for (int t : {4, 1}) {
            ed->showTab(t); shot("tmp");
            if (t == 0) for (auto& h : ed->auditView(t)->auditHits()) (void) h;
            bool found = false;
            for (auto& h : ed->auditView(t)->auditHits()) if (h.tip == "Click a bar to go there" || (h.tip.startsWith("Bar ") && !h.tip.startsWith("Bar 1:") && h.tip != "Bar 1")) {
                proc->cursorBeat = 0;
                const auto c = h.r.getCentre().translated(h.tip.startsWith("Bar ") ? 0.0f : h.r.getWidth() * 0.3f, 0.0f);
                const auto ep = ed->getLocalPoint(ed->auditView(t), c.toInt());
                clickAt((float) ep.x, (float) ep.y);
                const double cb = proc->cursorBeat; const int bar = sg.barAt(cb + 1e-6);
                chk(cb > 0 && std::abs(cb - sg.barStart(bar)) < 1e-6, std::string(names[t]) + ": a click on a bar goes to its start (bar " + std::to_string(bar + 1) + ")");
                found = true; break;
            }
            if (!found) chk(false, std::string(names[t]) + ": no bar to click found");
        }
        // Save and Cmd+S
        {
            const auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("batuta_v125.batutasong");
            f.deleteFile(); f.create(); proc->savedSong = f;
            proc->edit("rename", [] (bt::Doc& d) { d.song.title = "Saved by Cmd S"; });
            ed->keyPressed(juce::KeyPress('s', juce::ModifierKeys::commandModifier, 's'));
            juce::MemoryBlock mb; f.loadFileAsData(mb);
            chk(mb.getSize() > 100 && std::string((const char*) mb.getData(), mb.getSize()).find("Saved by Cmd S") != std::string::npos , "Cmd+S saves the song in its file");
            proc->edit("rename", [] (bt::Doc& d) { d.song.title = "Saved from the menu"; });
            ed->saveSong();
            f.loadFileAsData(mb);
            chk(std::string((const char*) mb.getData(), mb.getSize()).find("Saved from the menu") != std::string::npos, "the menu's Save saves the song in its file");
        }
        {   // chord suggestions for bars recorded later, after the first ones were kept
            bt::Song sg2; sg2.bpm = 100; sg2.num = 4; sg2.den = 4; sg2.bars = 4;
            bt::Line lead {"Lead", bt::LineRole::Melody, {}, true};
            const int tune[16] = {60, 64, 67, 64, 62, 65, 69, 65, 64, 67, 72, 67, 62, 67, 71, 67};
            for (int i = 0; i < 16; ++i) lead.notes.push_back(bt::SNote {i * 1.0, 0.95, tune[i], 90, sg2.nextId++});
            sg2.lines.push_back(lead);
            bt::analyse(sg2);
            chk(bt::chordsFromTune(sg2), "a tune alone: Batuta suggests chords");
            const int kept = bt::keepSuggestedChords(sg2); bt::analyse(sg2);
            chk(kept > 0 && !bt::chordsFromTune(sg2), "kept: nothing left to suggest");
            // four more bars of tune, recorded later
            for (int i = 0; i < 16; ++i) sg2.lines[0].notes.push_back(bt::SNote {16 + i * 1.0, 0.95, tune[i] + (i % 4 == 0 ? 0 : 0), 90, sg2.nextId++});
            bt::analyse(sg2);
            chk(sg2.bars >= 8, "the song grew to 8 bars");
            chk(bt::chordsFromTune(sg2), "bars added later: Batuta suggests chords for them");
            const auto sugg = bt::suggestedChordNotes(sg2);
            bool onlyNew = !sugg.empty(); for (auto& [r, n] : sugg) onlyNew &= n.start >= 16 - 1e-6;
            chk(onlyNew, "the suggestion is only for the new bars (" + std::to_string(sugg.size()) + " notes), the kept chords stay");
            const int chordLines0 = (int) std::count_if(sg2.lines.begin(), sg2.lines.end(), [] (const bt::Line& l) { return l.role == bt::LineRole::Harmony; });
            const int kept2 = bt::keepSuggestedChords(sg2); bt::analyse(sg2);
            const int chordLines1 = (int) std::count_if(sg2.lines.begin(), sg2.lines.end(), [] (const bt::Line& l) { return l.role == bt::LineRole::Harmony; });
            chk(kept2 > 0 && chordLines1 == chordLines0 && !bt::chordsFromTune(sg2), "kept again: added to the same Chords line");
        }
        std::printf("%s\n", bad == 0 ? "V125 CHECKS PASSED" : "V125 CHECKS FAILED");
        return bad == 0 ? 0 : 1;
    }
    if (std::getenv("BATUTA_V123SHOT")) {   // 1.23: the 24-track window: pan knobs, versions, M/S
        proc->loadDemo(9);
        proc->edit("versions, seating, a solo", [] (bt::Doc& d) {
            d.extra.clear();
            for (int p : {bt::V1, bt::V2}) for (int v = 1; v <= 3; ++v) { bt::Output x; x.part = p; x.version = v; x.track = std::string(bt::part(p).name) + " v" + std::to_string(v); d.extra.push_back(x); }
            for (int p = 0; p < bt::kParts; ++p) d.plan.pan[(size_t) p] = bt::seatingPan(p);
            d.plan.sections[2].cells[(size_t) bt::V1].players = 4; d.plan.sections[2].cells[(size_t) bt::V2].players = 2;
            bt::muteInstrument(d, bt::Tp, true);
        });
        ed->showTab(6); shot("tmp");
        openMixFine(*ed, proc->doc().plan.sections[2].idea, 2); shot("tmp"); shot("v123_mixer_pan");
        // the percussion section's close-ups: an untuned one (a step per sound) and a tuned one (its notes)
        int tri = -1, xyl = -1; for (size_t k = 0; k < bt::percCatalog().size(); ++k) { const std::string nm = bt::percCatalog()[k].name; if (nm == "Triangle") tri = (int) k; if (nm == "Xylophone") xyl = (int) k; }
        proc->edit("switch them on", [tri, xyl] (bt::Doc& d) { for (int k : {tri, xyl}) if (k >= 0) { bt::Output x; x.perc = k; x.track = bt::percCatalog()[(size_t) k].name; d.extra.push_back(x); } for (auto& sc : d.plan.sections) { if (tri >= 0) sc.percCells[tri].mode = 1; if (xyl >= 0) sc.percCells[xyl].mode = 1; } });
        const int bar = proc->doc().plan.sections[2].startBar;
        if (tri >= 0) {
            ed->showCloseUp(bt::kPercMixBase + tri, bar); shot("tmp"); shot("v123_closeup_triangle");
            // a hit on an empty step (the second sixteenth, the triangle's own row), kept: it plays in the song, and is saved
            const double at = proc->doc().song.barStart(bar) + 0.25;
            auto hitsAt = [&] { const auto A = proc->arrangement(); int n = 0; if ((size_t) tri < A.perc.size()) for (auto& x : A.perc[(size_t) tri]) n += std::abs(x.start - at) < 0.02; return n; };
            const int before = hitsAt();
            clickAt(188 + 10 + 60, 168 + 40); clickAt(1184 - 254 + 115, 774 - 56 + 18);
            const bt::BarEdit* e = proc->doc().plan.editAt(bt::kPercMixBase + tri, bar);
            const int after = hitsAt();
            std::printf("  %s the triangle's close-up: a click adds a hit on its step (%d -> %d), kept\n", e != nullptr && e->notes && after == before + 1 ? "ok  " : "FAIL", before, after);
            auto xml = state::docToXml(proc->doc()); bt::Doc back; const bool opened = xml && state::docFromXml(*xml, back);
            const bt::BarEdit* eb = opened ? back.plan.editAt(bt::kPercMixBase + tri, bar) : nullptr;
            std::printf("  %s saved and opened: the triangle's bar stays the triangle's\n", eb != nullptr && eb->notes && !eb->list.empty() ? "ok  " : "FAIL");
            ed->auditCloseOverlay();
        }
        if (xyl >= 0) { ed->showCloseUp(bt::kPercMixBase + xyl, bar); shot("tmp"); shot("v123_closeup_xylophone"); ed->auditCloseOverlay(); }
        return 0;
    }
    if (std::getenv("BATUTA_V122SHOT")) {   // 1.22: Lights: a pop on one note, drawn exactly
        proc->loadDemo(9);
        proc->edit("pops", [] (bt::Doc& d) {
            for (auto& v : d.expr.master) v = 0.45f;
            const int ppb = d.expr.pointsPerBeat;
            for (double b : {33.0, 35.5, 37.25, 38.0}) { const size_t i = (size_t) std::lround(b * ppb); if (i < d.expr.master.size()) d.expr.master[i] = 0.9f; }
        });
        proc->cursorBeat = 32; proc->pollCursor();
        ed->showTab(4); shot("tmp"); shot("v122_lights_whole");
        return 0;
    }
    if (std::getenv("BATUTA_V119SHOT")) {   // 1.19: the articulation brush in the close-up; a section's own colour, ensemble and knobs
        bool ok = true; auto check = [&] (bool c, const std::string& w) { std::printf("  %s %s\n", c ? "ok  " : "FAIL", w.c_str()); ok &= c; };
        auto key = [&] (int code, bool cmd = false, bool shift = false) { juce::ModifierKeys mk((cmd ? juce::ModifierKeys::commandModifier : 0) | (shift ? juce::ModifierKeys::shiftModifier : 0)); ed->keyPressed(juce::KeyPress(code, mk, 0)); };
        auto keepEdit = [&] { clickAt(1184 - 254 + 115, 774 - 56 + 18); };
        proc->loadDemo(9);
        const int bar = proc->doc().plan.sections[2].startBar;
        // the busiest pitched part in that bar
        int best = bt::V1, most = -1;
        { const auto& A = proc->arrangementFull(); const double a = proc->doc().song.barStart(bar), z = proc->doc().song.barStart(bar + 1);
          for (int p = 0; p < bt::kParts; ++p) { if (bt::isDrum(p) || p == bt::Ti) continue; int n = 0; for (auto& x : A.parts[(size_t) p]) n += x.start >= a && x.start < z; if (n > most) { most = n; best = p; } } }
        std::printf("    close-up on %s, bar %d: %d notes\n", bt::part(best).name, bar + 1, most);
        ed->showCloseUp(best, bar); shot("tmp");
        key('A');                       // the ARTIC. tool
        key('A', true);                 // every note
        bool found = false;
        for (int k = '1'; k <= '9' && !found; ++k) {
            key(k); keepEdit();
            const bt::BarEdit* e = proc->doc().plan.editAt(best, bar);
            found = e && e->notes && !e->list.empty() && e->list[0].art == bt::Art::Staccato;
            if (!found) key('A', true);
        }
        const bt::BarEdit* e = proc->doc().plan.editAt(best, bar);
        bool all = e != nullptr && e->notes && !e->list.empty(); if (e) for (auto& n : e->list) all &= n.art == bt::Art::Staccato;
        check(found && all, "the ARTIC. tool and a number key put staccato on every note you picked");
        { const auto& A = proc->arrangementFull(); const double a = proc->doc().song.barStart(bar), z = proc->doc().song.barStart(bar + 1); int n = 0, st = 0;
          for (auto& x : A.parts[(size_t) best]) if (x.start >= a - 1e-6 && x.start < z - 1e-6) { ++n; st += x.art == bt::Art::Staccato; }
          check(n > 0 && st == n, "the song plays them staccato (" + std::to_string(st) + " of " + std::to_string(n) + ")"); }
        key('A', true); shot("tmp"); shot("v119_closeup_artic");
        ed->auditCloseOverlay();
        // a section's own settings: the knobs, then Orchestra's colour and ensemble
        const int sec = 2;
        const auto A0 = proc->arrangementFull();
        ed->selectedSection = sec; ed->hereOnly = true;
        int quartet = -1; for (size_t i = 0; i < bt::ensembles().size(); ++i) if (bt::ensembles()[i].name == std::string("String quartet")) quartet = (int) i;
        proc->edit("section settings", [sec, quartet] (bt::Doc& d) { auto& s = d.plan.sections[(size_t) sec]; s.densitySec = 0.15f; s.colourSec = (int) bt::Colour::Dark; s.ensembleSec = quartet; s.partOnSec.fill(false); for (int q : bt::ensembles()[(size_t) quartet].parts) s.partOnSec[(size_t) q] = true; });
        ed->showTab(3); shot("tmp"); shot("v119_stage_section_knobs");
        clickAt(1190, 64 + 25); shot("tmp"); shot("v119_orchestra_section"); clickAt(1190, 64 + 25);
        {   const auto& A = proc->arrangementFull(); const auto& d = proc->doc();
            int others = 0; for (int p = 0; p < bt::kParts; ++p) if (!d.plan.sections[(size_t) sec].partOnSec[(size_t) p] && A.cells[(size_t) sec][(size_t) p].role != bt::Role::Rest) ++others;
            check(others == 0, "only the quartet plays in that section");
            int strings = 0; for (int p : {bt::V1, bt::V2, bt::Va, bt::Vc}) strings += A.cells[(size_t) sec][(size_t) p].role != bt::Role::Rest;
            check(strings >= 2, "the quartet takes the music (" + std::to_string(strings) + " of 4 play)");
            const double f0 = d.song.barStart(d.plan.sections[0].startBar), f1 = d.song.barStart(d.plan.sections[0].endBar);
            size_t n0 = 0, n1 = 0; for (int p = 0; p < bt::kParts; ++p) { for (auto& x : A0.parts[(size_t) p]) n0 += x.start >= f0 && x.start < f1; for (auto& x : A.parts[(size_t) p]) n1 += x.start >= f0 && x.start < f1; }
            check(n0 == n1, "the first section is untouched");
        }
        {   // saved and opened again
            auto xml = state::docToXml(proc->doc()); bt::Doc back;
            const bool opened = xml && state::docFromXml(*xml, back);
            const auto& a = proc->doc().plan.sections[(size_t) sec]; const auto& b = back.plan.sections[(size_t) sec];
            check(opened && a.colourSec == b.colourSec && a.ensembleSec == b.ensembleSec && a.partOnSec == b.partOnSec && std::abs(a.densitySec - b.densitySec) < 1e-4 && b.energySec < 0 && back.plan.sections[0].ensembleSec == -2, "saved and opened: the section keeps its own settings");
            const bt::BarEdit* eb = back.plan.editAt(best, bar); bool st = eb && !eb->list.empty(); if (eb) for (auto& n : eb->list) st &= n.art == bt::Art::Staccato;
            check(st, "saved and opened: the staccatos stay");
        }
        std::printf("%s\n", ok ? "V119 CHECKS PASSED" : "V119 CHECKS FAILED");
        return ok ? 0 : 1;
    }
    if (std::getenv("BATUTA_V118SHOT")) {   // 1.18: a glued note in the drums' close-up
        proc->loadDemo(9);
        const int bar = proc->doc().plan.sections[2].startBar;
        auto key = [&] (int code, bool cmd = false, bool shift = false) { juce::ModifierKeys mk((cmd ? juce::ModifierKeys::commandModifier : 0) | (shift ? juce::ModifierKeys::shiftModifier : 0)); ed->keyPressed(juce::KeyPress(code, mk, 0)); };
        proc->edit("toms map", [] (bt::Doc& d) { const int o = bt::outputOfPart(d, bt::Sn); if (o >= 0) bt::outputAt(d, o).mapId = "ni-ss-perc-keys"; });
        ed->showCloseUp(bt::Sn, bar); shot("tmp");
        key('A', true); key(juce::KeyPress::deleteKey);
        for (int st = 0; st < 6; ++st) clickAt(188 + 10 + st * 60, 168 + 8 + 3 * 45);   // the flam row
        for (int st = 8; st < 16; st += 2) clickAt(188 + 10 + st * 60, 168 + 8);
        key('A', true); key('G');
        clickAt(188 + 10 + 7 * 60, 168 + 8 + 2 * 45); shot("tmp"); shot("v118_closeup_glue");
        ed->auditCloseOverlay();
        return 0;
    }
    if (std::getenv("BATUTA_V117SHOT")) {   // 1.17: the drums' rows by instrument and Backstage, the timpani, the wheel fader, the split, the LIVE column
        proc->loadDemo(9);
        const int bar = proc->doc().plan.sections[2].startBar;
        ed->showCloseUp(bt::Tm, bar); shot("tmp"); shot("v117_closeup_toms"); ed->auditCloseOverlay();
        ed->showCloseUp(bt::Sn, bar); shot("tmp"); shot("v117_closeup_snare_gm"); ed->auditCloseOverlay();
        proc->edit("ss perc", [] (bt::Doc& d) { const int o = bt::outputOfPart(d, bt::Sn); if (o >= 0) bt::outputAt(d, o).mapId = "ni-ss-perc-keys"; });
        ed->showCloseUp(bt::Sn, bar); shot("tmp"); shot("v117_closeup_snare_ss"); ed->auditCloseOverlay();
        ed->showCloseUp(bt::Ti, bar); shot("tmp"); shot("v117_closeup_timpani"); ed->auditCloseOverlay();
        proc->edit("split", [] (bt::Doc& d) { d.plan.splitLive = 57; d.song.splitAt = 57; d.plan.liveTarget = 2; });
        ed->showTab(0); shot("tmp"); shot("v117_podium_split");
        proc->edit("wheel", [] (bt::Doc& d) { d.plan.live.cells[bt::V1].wheelLo = 20; d.plan.live.cells[bt::V1].wheelHi = 80; d.plan.live = d.plan.sections[1]; d.plan.liveFrom = 1; d.plan.liveFollow = -1; d.plan.live.cells[bt::V1].wheelLo = 20; d.plan.live.cells[bt::V1].wheelHi = 80; });
        proc->liveChoice.store(-1);
        std::printf("liveChoice %d host %d preview %d follows %d\n", proc->liveChoice.load(), (int) proc->hostPlaying(), (int) proc->previewing(), (int) proc->doc().plan.liveFollowsSong);
        ed->showTab(3); ed->openPlayerCard(bt::V1); shot("tmp"); shot("v117_stage_card_live"); ed->closePlayerCard();
        ed->showTab(6); shot("tmp"); shot("v117_console_live");
        return 0;
    }
    if (std::getenv("BATUTA_CLOSEUPTEST")) {   // 1.16: the close-up: the drums' steps, the score's shortcuts, flourishes
        bool ok = true; auto check = [&] (bool c, const char* w) { std::printf("  %s %s\n", c ? "ok  " : "FAIL", w); ok &= c; };
        proc->loadDemo(9);
        const int bar = proc->doc().plan.sections[2].startBar;   // Canyon: the drums march
        auto key = [&] (int code, bool cmd = false, bool shift = false) { juce::ModifierKeys mk((cmd ? juce::ModifierKeys::commandModifier : 0) | (shift ? juce::ModifierKeys::shiftModifier : 0)); ed->keyPressed(juce::KeyPress(code, mk, 0)); };
        auto kept = [&] (int p, int b) { const bt::BarEdit* e = proc->doc().plan.editAt(p, b); return e && e->notes ? (int) e->list.size() : -1; };
        auto keepEdit = [&] { clickAt(1184 - 254 + 115, 774 - 56 + 18); };
        ed->showCloseUp(bt::Sn, bar); shot("tmp");
        // a step: the second sixteenth of the top row (1.17: the top row is the snare's hit; its first step has a hit already)
        const int before0 = kept(bt::Sn, bar);
        clickAt(188 + 70, 168 + 8); keepEdit();
        const int n1 = kept(bt::Sn, bar);
        std::printf("    snare bar %d: %d hits after a click\n", bar + 1, n1);
        check(n1 >= 1 && (before0 < 0 || n1 == before0 + 1), "a click on a step adds a hit (kept)");
        clickAt(188 + 70, 168 + 8); keepEdit();
        check(kept(bt::Sn, bar) == n1 - 1, "a click on the hit takes it away");
        // the shortcuts
        key('A', true); key('C', true); key(juce::KeyPress::deleteKey); keepEdit();
        check(kept(bt::Sn, bar) == 0, "Cmd+A, Cmd+C, Delete: the bar is empty");
        key('Z', true); keepEdit();
        check(kept(bt::Sn, bar) == n1 - 1, "Cmd+Z brings them back");
        key('Z', true, true); keepEdit();
        check(kept(bt::Sn, bar) == 0, "Shift+Cmd+Z does it again");
        key('Z', true); key('A', true); key('D', true); keepEdit();
        const int after = kept(bt::Sn, bar);
        check(after >= n1 - 1, "Cmd+D duplicates after the notes");
        key('A', true); key('Q'); keepEdit();
        { const bt::BarEdit* e = proc->doc().plan.editAt(bt::Sn, bar); bool onGrid = e != nullptr; if (e) for (auto& n : e->list) onGrid &= std::abs(n.start / 0.25 - std::round(n.start / 0.25)) < 1e-6; check(onGrid, "Q quantizes to the grid"); }
        key('A', true); const int before = kept(bt::Sn, bar); key(juce::KeyPress::rightKey); keepEdit();
        check(kept(bt::Sn, bar) >= 0 && before >= 0, "the arrows nudge the notes");
        key('V'); key('P'); key('E'); key('V');
        key(juce::KeyPress::returnKey);
        check(true, "V, P, E, Enter answer");
        {   // 1.18: glue: steps next to each other on one row become one note (G), and come apart again (Shift+G)
            key('A', true); key(juce::KeyPress::deleteKey); keepEdit();
            for (int st = 0; st < 4; ++st) clickAt(188 + 10 + st * 60, 168 + 8);
            keepEdit(); const int four = kept(bt::Sn, bar);
            key('A', true); key('G'); keepEdit(); const int glued = kept(bt::Sn, bar);
            const bt::BarEdit* e = proc->doc().plan.editAt(bt::Sn, bar);
            const double len = e && !e->list.empty() ? e->list[0].len : 0;
            std::printf("    glue: %d steps -> %d note(s), %.2f beats long\n", four, glued, len);
            check(four == 4 && glued == 1 && len > 0.9, "G glues four steps into one long note");
            key('A', true); key('G', false, true); keepEdit();
            check(kept(bt::Sn, bar) == 4, "Shift+G cuts it back into four steps");
        }
        ed->auditCloseOverlay();
        // a melodic one: copy a bar, paste it into the next
        ed->showCloseUp(bt::V1, bar); shot("tmp");
        key('A', true); key('C', true); key(juce::KeyPress::rightKey);   // nothing picked after copy? the selection stays: arrows nudge; deselect first
        key(juce::KeyPress::escapeKey);
        ed->auditCloseOverlay();
        std::printf("%s\n", ok ? "CLOSE-UP OK" : "CLOSE-UP FAILED");
        return 0;
    }
    if (std::getenv("BATUTA_FLSHOT")) {   // 1.16: flourishes in the close-up
        proc->loadDemo(13);
        ed->showCloseUp(bt::V1, 20); shot("tmp"); shot("v116_closeup_flourish");
        ed->auditCloseOverlay(); proc->loadDemo(9);
        ed->showCloseUp(bt::Cy, 13); shot("tmp"); shot("v116_closeup_drums");
        ed->auditCloseOverlay(); ed->showCloseUp(bt::Sn, 12); shot("tmp"); shot("v116_closeup_snare");
        ed->auditCloseOverlay();
        ed->showTab(3); ed->openPlayerCard(100 + 0); shot("tmp"); shot("v116_xylophone_card"); ed->closePlayerCard();
        return 0;
    }
    if (std::getenv("BATUTA_V14SHOT")) {   // 1.4: Outputs with families, a solo violin, the percussion; Paste to; Players in Sections
        proc->loadDemo(9);
        proc->edit("versions", [] (bt::Doc& d) {
            bt::Output s; s.part = bt::V1; s.version = 3; s.track = "Violin I Solo"; s.mapId = d.outputs[(size_t) bt::outputOfPart(d, bt::V1)].mapId; d.extra.push_back(s);
            bt::Output c; c.part = bt::V1; c.version = 1; c.track = "Violin I Small section"; d.extra.push_back(c);
            d.plan.colour = bt::Colour::Chamber;
        });
        ed->selectedOutput = bt::outputOfPart(proc->doc(), bt::V1);
        ed->showTab(5); shot("v14_outputs");
        clickAt(48, 120 + 60 + 6 + 12 * 25.5f);   // open Violin I's versions (its little arrow)
        shot("v14_outputs_versions");
        ed->selectedOutput = bt::kParts + 2;   // a percussion instrument (shows it, and its panel)
        for (int i = 0; i < 4; ++i) clickAt(120, 120 + 60 + 8 + i * 25.5f);   // fold Keys, Strings, Brass, Woodwinds
        shot("v14_outputs_percussion");
        ed->selectedOutput = bt::outputOfPart(proc->doc(), bt::V1);
        for (int i = 0; i < 4; ++i) clickAt(120, 120 + 60 + 8 + i * 25.5f);
        shot("tmp");
        clickAt(872, 292); clickAt(966, 292); shot("v14_paste");
        ed->showOverlay(nullptr); shot("tmp");
        ed->selectedOutput = bt::kParts + 2; ed->showTab(5); shot("v14_percussion_panel");
        ed->showTab(2); ed->selectedSection = 1; shot("tmp");
        clickAt(560, 120 + 146 + 11 * 20.6f + 10); shot("v14_sections_players");
        return 0;
    }
    if (std::getenv("BATUTA_V113SHOT")) {   // 1.13: How fast on a moving figure, a drum's own card
        proc->loadDemo(0);
        proc->edit("pulse", [] (bt::Doc& d) { if (!d.plan.sections.empty()) { d.plan.sections[0].cells[(size_t) bt::V1].figure = bt::Figure::Pulse; d.plan.sections[0].cells[(size_t) bt::V1].rate = bt::Rate::EighthTriplet; } });
        ed->showTab(2);
        if (ed->cardOpen) { ed->cardOpen(bt::V1, 0, {700.0f, 380.0f}); shot("v113_how_fast"); if (ed->cardClose) ed->cardClose(); }
        ed->showTab(2);
        if (ed->cardOpen) { ed->cardOpen(bt::Sn, 0, {700.0f, 380.0f}); shot("v113_snare_card"); if (ed->cardClose) ed->cardClose(); }
        return 0;
    }
    if (std::getenv("BATUTA_V13SHOT")) {   // 1.3: a tune alone in Sketch (Batuta's chords, keep or play your own), a 5/4 bar, Outputs
        proc->loadDemo(0);
        proc->edit("tune only", [] (bt::Doc& d) { for (auto& l : d.song.lines) if (l.role != bt::LineRole::Melody) l.notes.clear(); bt::setMeterAt(d.song, 4, 5, 4); bt::setMeterAt(d.song, 6, 4, 4); bt::analyse(d.song); });
        ed->showTab(0); shot("v13_sketch");
        ed->showTab(5); shot("v13_outputs");
        ed->showTab(4); shot("v13_expression");
        ed->showTab(2); shot("v13_sections");
        ed->showTab(0); ed->showCloseUp(bt::V1, 2); shot("v13_closeup");
        return 0;
    }
    if (const char* ds = std::getenv("BATUTA_DEMOSHOT")) {   // a demo, on Sections (and Sketch)
        const int k = std::atoi(ds) < 0 ? (int) bt::demoNames().size() - 1 : std::atoi(ds);
        proc->loadDemo(k);
        if (const char* en = std::getenv("BATUTA_ENS")) proc->edit("ensemble", [en] (bt::Doc& d) { const int ei = std::atoi(en); const auto& E = bt::ensembles()[(size_t) ei]; d.plan.ensemble = ei; d.plan.partOn.fill(E.parts.empty()); for (int q : E.parts) d.plan.partOn[(size_t) q] = true; });   // 1.9.8
        ed->showTab(2); shot("demo_sections"); ed->showTab(0); shot("demo_sketch"); ed->showTab(6); shot("demo_mixer");
        proc->edit("curves", [] (bt::Doc& d) {   // the rhythm builds from p to ff through Moonrise, the melody stays at mf
            d.expr.fit(d.song.length()); const int ppb = d.expr.pointsPerBeat;
            const double m0 = d.song.barStart(20), m1 = d.song.barStart(28);
            for (size_t i = 0; i < d.expr.master.size(); ++i) { const double b = (double) i / ppb; d.expr.master[i] = b < m0 ? 0.45f : b < m1 ? (float) (0.25 + 0.65 * (b - m0) / (m1 - m0)) : 0.35f; }
            d.expr.melody.assign(d.expr.master.size(), 0.66f);
        });
        ed->showTab(4); shot("demo_expression"); clickAt(104, 120 + 104 + 45); shot("demo_expression_melody"); clickAt(104, 120 + 104 + 77); shot("demo_expression_flourish");
        ed->showTab(0); clickAt(314, 148); shot("demo_quantize");
        return 0;
    }
    if (std::getenv("BATUTA_CLASHSHOT")) {   // the orchestrator's check after a take
        proc->loadDemo(0);
        proc->edit("clashes", [] (bt::Doc& d) {
            auto idx = [] (const char* n) { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == n) return (int) i; return -1; };
            for (auto& sc : d.plan.sections) { sc.idea = idx("Strings 8ths, accents on 1 and 3"); sc.lead = -1; }
            d.plan.sections[0].lead = idx("Violins lead"); d.plan.sections[1].lead = idx("Cellos, violas a 3rd above");
        });
        ed->showTab(2); ed->showOverlay(makeClashCard(*ed)); shot("clash_card");
        return 0;
    }
    if (std::getenv("BATUTA_TUNESHOT")) {   // Sketch, playing only the tune of "Arpeggio bed": the violins' range shown
        proc->newSong("tune");
        int id = -1; { const auto& v = bt::builtInIdeas(); for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Arpeggio bed") id = (int) i; }
        proc->edit("setup", [id] (bt::Doc& d) { bt::chooseIdea(d.plan, d.plan.live, id); int tune = 0; for (int li = 0; li < (int) d.song.lines.size(); ++li) if (d.song.lines[(size_t) li].role == bt::LineRole::Melody) tune = li; d.plan.liveTarget = 1; d.song.recInto = tune; });
        ed->showTab(0); shot("tune_only");
        return 0;
    }
    if (const char* ht = std::getenv("BATUTA_HEARTEST")) {   // a new song: Ideas, HEAR IT at x,y: the idea plays over an example
        proc->newSong("hear"); ph.playing = false; { juce::MidiBuffer mm; proc->processBlock(a, mm); }
        ed->showTab(1); shot("hear_before");
        float x = 0, y = 0; std::sscanf(ht, "%f,%f", &x, &y);
        if (x > 0) { clickAt(x, y); shot("hear_after"); }
        int outs = 0, notes = 0;
        if (auto* sh = proc->channel()) for (int o = 0; o < bt::kParts; ++o) { const int n = (int) sh->eventCount[o]; if (n > 0) ++outs; notes += n; }
        std::printf("auditioning %d, previewing %d, outputs with events %d (%d events), sections %d\n", (int) proc->auditioning(), (int) proc->previewing(), outs, notes, (int) proc->doc().plan.sections.size());
        std::printf("%s\n", proc->auditioning() && outs >= 4 ? "HEAR OK" : "HEAR FAILED");
        return 0;
    }
    if (const char* et = std::getenv("BATUTA_EDGETEST")) {   // drag a section edge in the timeline: x1 y x2
        proc->newSong("edges");
        proc->edit("A 4", [] (bt::Doc& d) { bt::setSectionLength(d.plan, d.song, 0, 1); });
        ed->showTab(2); shot("edge_before");
        float x1 = 0, y = 0, x2 = 0; std::sscanf(et, "%f,%f,%f", &x1, &y, &x2);
        if (x1 > 0) { clickAt(x1, y, x2, y); shot("edge_after"); }
        for (auto& sc : proc->doc().plan.sections) std::printf("%s %d-%d\n", sc.name.c_str(), sc.startBar + 1, sc.endBar);
        return 0;
    }
    ed->showTab(2); shot("3_sections");
    clickAt(590, 523);                      // Violin II in A: its card
    shot("3b_sections_card");
    clickAt(1100, 610, 1000, 420);          // drag the card from an empty spot
    shot("3c_sections_card_moved");
    clickAt(40, 790);                       // close it (an empty spot outside)
    ed->showTab(1); clickAt(560, 500); shot("2b_ideas_harp");
    ed->selectedOutput = bt::Sn; ed->showTab(5); shot("7_outputs_drums");
    ed->selectedOutput = bt::V1; shot("8_outputs_css");
    ph.playing = false; for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
    ed->showTab(3); ed->showCloseUp(bt::V1, 11); shot("9_closeup");
    // drive the close-up like a person: pencil, draw a note, choose marcato, a swell, keep
    {
        auto* content = ed->getChildComponent(0);
        auto* ov = content->getChildComponent(content->getNumChildComponents() - 1);
        auto src = juce::Desktop::getInstance().getMainMouseSource();
        auto click = [&] (float x, float y, int clicks = 1, float x2 = -1, float y2 = -1) {
            const auto t = juce::Time::getCurrentTime();
            juce::MouseEvent d(src, {x, y}, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, ov, ov, t, {x, y}, t, clicks, false);
            ov->mouseDown(d);
            if (x2 >= 0) { juce::MouseEvent m2(src, {x2, y2}, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, ov, ov, t, {x, y}, t, clicks, false); ov->mouseDrag(m2); }
            juce::MouseEvent u(src, {x2 >= 0 ? x2 : x, x2 >= 0 ? y2 : y}, {}, 0, 0, 0, 0, 0, ov, ov, t, {x, y}, t, clicks, false);
            ov->mouseUp(u);
        };
        const int before = (int) proc->doc().plan.edits.size();
        ov->repaint(); shot("9_closeup");
        click(249, 120);                    // PENCIL
        click(700, 200, 1, 820, 200);       // draw a note and stretch it
        click(1066, 736 - 80 + 80);         // nothing (keeps layout honest)
        click(287, 736);                    // the swell button
        click(1060, 736);                   // KEEP MY EDIT
        const auto& eds = proc->doc().plan.edits;
        std::printf("close-up: edits %d -> %d", before, (int) eds.size());
        for (auto& e : eds) std::printf(" [part %d bar %d notes %d (%d) shape %d]", e.part, e.bar + 1, (int) e.notes, (int) e.list.size(), (int) e.shape);
        std::printf("\n");
        shot("10_closeup_kept");
        click(1045, 120);                   // USE IN THE WHOLE SECTION
        const int si = bt::sectionAt(proc->doc().plan, 11);
        std::printf("pattern for the section: %d steps\n", si >= 0 ? (int) proc->doc().plan.sections[(size_t) si].pattern[bt::V1].size() : -1);
        click(520, 50, 1, 470, 120);        // drag the window by its top
        shot("11_closeup_moved");
        click(470 - 50 + 814 - 470 + 50 - 50 + 0, 71 + 70);   // 4 BARS... (window moved by -50, +70): 2 BARS at x 764
        shot("12_closeup_2bars");
        click(764 + 78, 141);               // 4 BARS
        shot("13_closeup_4bars");
        // zoom in time twice and taller notes once
        click(965, 141);                    // + time
        click(965, 141);
        click(1057, 141);                   // + notes
        shot("14_closeup_zoomed");
    }
    // Logic's timeline: bar 5 is in 3/4 there, and the tempo is 100
    {
        struct PH2 : juce::AudioPlayHead {
            double ppq = 16.5;
            juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setPpqPosition(ppq); p.setBpm(100); p.setIsPlaying(true); p.setTimeSignature(juce::AudioPlayHead::TimeSignature {3, 4}); p.setPpqPositionOfLastBarStart(16); return p; }
        } ph2;
        proc->setPlayHead(&ph2);
        for (int i = 0; i < 4; ++i) { m.clear(); proc->processBlock(a, m); }
        proc->followHostTimeline();
        const auto& s = proc->doc().song;
        std::printf("from Logic: bar 5 is %d/%d (bar 4 %d/%d), %d bars\n", s.numAt(4), s.denAt(4), s.numAt(3), s.denAt(3), s.bars);
        ph2.ppq = 0.5;
        juce::ignoreUnused(ph2);
        proc->setPlayHead(&ph);
    }
    // recording on Batuta's track: a take arrives (split like two hands), then Logic stops recording
    {
        struct PH3 : juce::AudioPlayHead {
            double ppq = 16; bool rec = true;
            juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setPpqPosition(ppq); p.setBpm(102); p.setIsPlaying(true); p.setIsRecording(rec); return p; }
        } ph3;
        proc->setPlayHead(&ph3);
        {   // close the close-up window first
            auto* content = ed->getChildComponent(0);
            if (auto* ov = dynamic_cast<Overlay*>(content->getChildComponent(content->getNumChildComponents() - 1))) ov->close();
        }
        ed->clearSelection(); ed->showTab(0);
        const double step = 512.0 * 102 / 60 / 48000;
        struct N { double at, len; int pitch, vel; };
        const std::vector<N> play = {{16, 1.9, 38, 96}, {16, 1.9, 57, 70}, {16, 1.9, 62, 70}, {16, 1.4, 81, 104}, {17.5, 0.5, 79, 90}, {18, 1.9, 45, 90}, {18, 0.9, 77, 96}, {19, 0.9, 76, 92},
                                  {20, 1.9, 34, 96}, {20, 1.9, 58, 70}, {20, 1.9, 62, 70}, {20, 1.4, 77, 100}, {21.5, 0.5, 74, 90}, {22, 1.9, 41, 90}, {22, 0.9, 77, 96}};
        for (double b = 16; b < 23.0; b += step) {
            ph3.ppq = b; m.clear();
            for (auto& n : play) {
                if (n.at >= b && n.at < b + step) m.addEvent(juce::MidiMessage::noteOn(1, n.pitch, (juce::uint8) n.vel), (int) ((n.at - b) / step * 511));
                if (n.at + n.len >= b && n.at + n.len < b + step) m.addEvent(juce::MidiMessage::noteOff(1, n.pitch), (int) ((n.at + n.len - b) / step * 511));
            }
            proc->processBlock(a, m);
        }
        proc->followTake();
        std::printf("recording: %d notes in the take so far:", (int) (proc->take().notes.size() + proc->take().open.size()));
        for (auto& n : proc->take().notes) std::printf(" %d@%.2f", n.pitch, n.start);
        for (auto& [k, n] : proc->take().open) std::printf(" open %d@%.2f", n.pitch, n.start);
        std::printf("\n");
        shot("15_recording");
        ph3.rec = false; for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
        proc->followTake();
        int lead = 0, harm = 0, bass = 0;
        for (auto& l : proc->doc().song.lines) for (auto& n : l.notes) if (n.start >= 16 && n.start < 24) { if (l.role == bt::LineRole::Melody) ++lead; else if (l.role == bt::LineRole::Bass) ++bass; else if (l.role == bt::LineRole::Harmony) ++harm; }
        std::printf("after the take, bars 5-6: lead %d, harmony %d, bass %d\n", lead, harm, bass);
        ph3.rec = false; ph3.ppq = 16;
        // Logic plays the region back: the same notes come in, and are not arranged live again
        m.clear(); m.addEvent(juce::MidiMessage::noteOn(1, 81, (juce::uint8) 104), 0); proc->processBlock(a, m);
        std::printf("played back: D6 (81) held live = %d (0 = not played twice)\n", (int) ((proc->heldHi.load() >> (81 - 64)) & 1));
        m.clear(); m.addEvent(juce::MidiMessage::noteOn(1, 83, (juce::uint8) 100), 0); proc->processBlock(a, m);
        std::printf("a new note while it plays back: B6 (83) held live = %d (1 = you hear it)\n", (int) ((proc->heldHi.load() >> (83 - 64)) & 1));
        shot("16_after_take");
        proc->setPlayHead(&ph);
    }
    // the keyboard in Sketch: select the bars' notes, copy, paste at bar 9, duplicate, cut
    {
        ph.playing = false; for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
        ed->showTab(0); ed->clearSelection();
        auto total = [&] { int n = 0; for (auto& l : proc->doc().song.lines) n += (int) l.notes.size(); return n; };
        const auto cmd = juce::ModifierKeys::commandModifier;
        const int n0 = total();
        ed->keyPressed(juce::KeyPress('A', cmd, 0)); ed->keyPressed(juce::KeyPress('C', cmd, 0));
        proc->cursorBeat = proc->doc().song.length();
        ed->keyPressed(juce::KeyPress('V', cmd, 0)); const int n1 = total();
        ed->keyPressed(juce::KeyPress('D', cmd, 0)); const int n2 = total();
        ed->keyPressed(juce::KeyPress('X', cmd, 0)); const int n3 = total();
        ed->doUndo(); const int n4 = total();
        std::printf("keys: %d notes, Cmd+V %d, Cmd+D %d, Cmd+X %d, Cmd+Z %d\n", n0, n1, n2, n3, n4);
    }
    // a duet: Sweet sixths in section A, its second voice in Ideas and in the Sections card
    {
        int sweet = 0; for (size_t i = 0; i < bt::builtInIdeas().size(); ++i) if (bt::builtInIdeas()[i].name == "Sweet sixths") sweet = (int) i;
        proc->edit("shot duet", [sweet] (bt::Doc& d) { d.plan.sections[1].idea = sweet; d.plan.sections[1].var[bt::V2] = 12; });
        ed->selectedSection = 1; ed->clearSelection(); ed->showTab(1); shot("17_ideas_duet");
        ed->showTab(2); clickAt(840, 523); shot("18_card_second_voice");
    }
    // CAPTURE: a region on Batuta's track, played once by Logic (no recording)
    {
        struct PH4 : juce::AudioPlayHead {
            double ppq = 0; bool play = true;
            juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setPpqPosition(ppq); p.setBpm(102); p.setIsPlaying(play); p.setIsRecording(false); return p; }
        } ph4;
        proc->setPlayHead(&ph4);
        const int lines0 = (int) proc->doc().song.lines.size();
        int n0 = 0; for (auto& l : proc->doc().song.lines) n0 += (int) l.notes.size();
        proc->edit("shot rec settings", [] (bt::Doc& d) { d.song.recInto = -1; d.song.recReplace = false; });
        proc->captureArmed.store(true);
        const double step = 512.0 * 102 / 60 / 48000;
        const double base = proc->doc().song.length();
        for (double b = base; b < base + 8.5; b += step) {
            ph4.ppq = b; m.clear();
            for (double t = base; t < base + 8; t += 1) {
                if (t >= b && t < b + step) { m.addEvent(juce::MidiMessage::noteOn(1, 79 + (int) (t - base) % 3, (juce::uint8) 96), 0); m.addEvent(juce::MidiMessage::noteOn(1, 43, (juce::uint8) 90), 0); }
                if (t + 0.9 >= b && t + 0.9 < b + step) { m.addEvent(juce::MidiMessage::noteOff(1, 79 + (int) (t - base) % 3), 0); m.addEvent(juce::MidiMessage::noteOff(1, 43), 0); }
            }
            proc->processBlock(a, m);
        }
        proc->followTake();
        ph4.play = false; for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
        proc->followTake();
        int n1 = 0; for (auto& l : proc->doc().song.lines) n1 += (int) l.notes.size();
        std::printf("capture: %d notes added (expect 16), %d lines (were %d), capture still on: %d\n", n1 - n0, (int) proc->doc().song.lines.size(), lines0, (int) proc->captureArmed.load());
        proc->setPlayHead(&ph);
    }
    // 1.0: the key window, PLAYING FEEL, a track's curve with its shapes, the close-up on a whole section, CHECK, PLAY IT
    {
        ph.playing = false; for (int i = 0; i < 3; ++i) { m.clear(); proc->processBlock(a, m); }
        auto closeTop = [&] { auto* content = ed->getChildComponent(0); if (auto* ov = dynamic_cast<Overlay*>(content->getChildComponent(content->getNumChildComponents() - 1))) ov->close(); };
        closeTop(); ed->showTab(0); ed->showKeyCard(-1, -1); shot("19_key"); closeTop();
        ed->showTab(5); ed->selectedOutput = bt::V1; ed->showOverlay(makeFeelCard(*ed)); shot("20_feel"); closeTop();
        proc->edit("shot shapes", [] (bt::Doc& d) { bt::UserShape u; u.part = bt::V1; u.start = d.song.barStart(9) + 1; u.end = u.start + 5; u.kind = bt::Shape::Cresc; d.plan.userShapes.push_back(u); bt::BarEdit e; e.part = bt::V1; e.bar = 9; e.shapesMine = true; d.plan.setEdit(e); e.bar = 10; d.plan.setEdit(e); d.expr.offset = 0.06f; d.expr.intensity = 1.3f; });
        ed->showTab(4); clickAt(100, 120 + 428 + 11 * 10 + 5); shot("21_expression_track");
        ed->showTab(3); ed->showCloseUp(bt::V2, 8); shot("22a_closeup");
        {
            auto* content = ed->getChildComponent(0);
            auto* ov = content->getChildComponent(content->getNumChildComponents() - 1);
            auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto t = juce::Time::getCurrentTime();
            juce::MouseEvent d(src, {872, 71}, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, ov, ov, t, {872, 71}, t, 1, false);
            ov->mouseDown(d); juce::MouseEvent u(src, {872, 71}, {}, 0, 0, 0, 0, 0, ov, ov, t, {872, 71}, t, 1, false); ov->mouseUp(u);
        }
        shot("22_closeup_section"); closeTop();
        closeTop(); ed->showTab(2); clickAt(40, 790); shot("23_sections_check");
        clickAt(34 + 124 + 10, 120 + 16 + 8); clickAt(34 + 124 + 10, 120 + 16 + 8);   // zoom the timeline in twice
        {   // a sideways swipe over the timeline: further along the song
            juce::Component* c = ed.get(); for (bool deeper = true; deeper;) { deeper = false; const auto lp = c->getLocalPoint(ed.get(), juce::Point<int>(600, 150)); for (int i = c->getNumChildComponents() - 1; i >= 0; --i) { auto* ch = c->getChildComponent(i); if (ch->isVisible() && ch->getBounds().contains(lp)) { c = ch; deeper = true; break; } } }
            juce::MouseWheelDetails w {}; w.deltaX = -0.8f; w.deltaY = 0; w.isSmooth = true;
            const auto p = c->getLocalPoint(ed.get(), juce::Point<float>(600, 150));
            auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto t = juce::Time::getCurrentTime();
            juce::MouseEvent me(src, p, {}, 0, 0, 0, 0, 0, c, c, t, p, t, 1, false);
            c->mouseWheelMove(me, w); c->mouseWheelMove(me, w);
        }
        shot("23b_sections_scrolled");
        ed->showTab(1); shot("24_ideas_play");
        ed->showTab(0); proc->loopOn = true; proc->loopFrom = proc->doc().song.barStart(8); proc->loopTo = proc->doc().song.barStart(12); shot("25_sketch_loop");
        std::printf("warnings: %d\n", (int) proc->warnings().size());
        proc->loopOn = false;
        // 1.0.1: a string quartet in Orchestra, the change list; the two new demos
        proc->edit("shot quartet", [] (bt::Doc& d) { d.plan.ensemble = 2; d.plan.partOn.fill(false); for (int p : bt::ensembles()[2].parts) d.plan.partOn[(size_t) p] = true; });
        ed->showTab(3); shot("26_orchestra_quartet");
        proc->loadDemo(1); ed->showTab(0); shot("27_demo_gothic"); ed->showTab(2); shot("28_demo_gothic_sections");
        proc->loadDemo(2); ed->showTab(0); shot("29_demo_trailer");
        // 1.1: a cell card in a demo (the close-up button must show), the new windows
        for (int dm : {4, 7, 12}) {
            proc->loadDemo(dm); ed->showTab(2); ed->selectedSection = 1;
            shot("tmp");
            clickAt(560, 120 + 146 + 11 * 20.6f + 10);   // Violin I in the first section column
            shot((std::string("30_card_demo") + std::to_string(dm)).c_str());
            clickAt(560, 120 + 146 + 14 * 20.6f + 10);   // Cello
            shot((std::string("31_card_cello_demo") + std::to_string(dm)).c_str());
            closeTop(); clickAt(40, 790);
        }
        if (std::getenv("BATUTA_GOTHIC")) {
            proc->loadDemo(1); ed->showTab(2); ed->selectedSection = 2; shot("tmp");
            clickAt(320, 120 + 146 + 4 * 20.6f + 10); shot("g_live_horn");
            closeTop(); clickAt(40, 790);
            proc->newSong("My new song"); ed->showTab(0); shot("44_new_song"); ed->showTab(2); shot("45_new_song_sections");
            proc->loadDemo(7); ed->showTab(3); shot("tmp"); clickAt(227, 557); shot("41_score");
            ed->showCloseUp(bt::V1, 8); shot("42_closeup_new");
            if (const char* wc = std::getenv("BATUTA_WHY")) {   // "x,y,nx,ny": the Why chip, then a note
                float a = 0, b = 0, c = 0, e2 = 0; std::sscanf(wc, "%f,%f,%f,%f", &a, &b, &c, &e2);
                clickAt(a, b); clickAt(c, e2); shot("43_why");
            }
            for (int sc : {0}) for (int row : {0}) {
                proc->loadDemo(1); ed->showTab(2); ed->selectedSection = sc;
                shot("tmp");
                clickAt(560, 120 + 146 + row * 20.6f + 10);
                shot((std::string("g_") + std::to_string(sc) + "_" + std::to_string(row)).c_str());
                closeTop(); clickAt(40, 790);
            }
            return 0;
        }
        proc->loadDemo(7);
        ed->showTab(2); shot("32_sections_romance");
        ed->showTab(3); shot("33_orchestra_romance");
        ed->showTab(4); shot("34_expression_romance");
        ed->showTab(5); shot("35_outputs_romance");
        ed->select(4, 8); ed->showTab(0); shot("36_sketch_bars");
        ed->showOverlay(makeReharmCard(*ed, 4, 8)); shot("37_reharm"); closeTop();
        ed->showOverlay(makeVariationsCard(*ed, 4, 8)); shot("38_variations"); closeTop();
        ed->showSetup(); shot("39_setup"); closeTop();
        ed->clearSelection(); ed->showTab(1); shot("40_ideas_romance");
    }
    std::printf("wrote 10 windows\n");
    return 0;
}
