#include <thread>
#include "Processor.h"
#include "SongShare.h"
#include "Transport.h"
#include "State.h"
#include "orch/MidiFile.h"
#ifndef U8
#define U8(s) juce::String(juce::CharPointer_UTF8(s))
#endif

using namespace bt;

BatutaProcessor::BatutaProcessor()
    : AudioProcessor(mixBuses())
{
    (void) bt::builtInIdeas();   // 1.82.1: the ideas list is built now, when Batuta opens (it takes ~250 KB of stack): never on the audio thread (it crashed Logic)
    d = emptyDoc("New song", 120, 4, 4, 32); openOnShowcase(d);   // 1.67: on an idea that moves through the key. 1.51: a new Batuta starts on a new, empty song (it opened on the demo song); your DAW's project brings its own back
    {   // 1.42: how middle C is named (the song menu's Note names), before the knobs name the split
        const auto f = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Batuta").getChildFile("middle c.txt");
        if (f.existsAsFile()) { const int v = f.loadFileAsString().trim().getIntValue(); if (v >= 3 && v <= 5) bt::middleCOctave() = v; }
    }
    makeKnobs();   // 1.1: the old "Live" switch is gone (live is always on): the knobs come first
    {   // 1.44: the first Batuta in this DAW takes the channel the Links read; every other one gets a channel of its own
        BatutaProcessor* none = nullptr;
        if (channelOwner().compare_exchange_strong(none, this)) shared = batuta::openChannel();
        else { shared = batuta::makePrivateChannel(); privateChannel = true; }
        if (shared == nullptr) { shared = batuta::makePrivateChannel(); privateChannel = true; }   // 1.56: the shared channel can't open: Batuta still plays (its instruments, live), only the Links can't hear it
    }
    if (shared != nullptr && !privateChannel) {
        // 1.4: a Batuta that crashed (Logic quit badly) never said goodbye: when no Batuta has been alive for a while,
        // start counting again, so the Links don't think it's still there
        const uint64_t seen = shared->batutaAliveNs.load();
        if (shared->batutaInstances.load() > 0 && (seen == 0 || batuta::nowNs() - seen > 10000000000ull)) shared->batutaInstances.store(0);
        shared->batutaInstances.fetch_add(1);
        shared->batutaAliveNs.store(batuta::nowNs());
    }
    reloadMaps();
    changed();
    recOn = wrapperType != wrapperType_Undefined || juce::SystemStats::getEnvironmentVariable("BATUTA_RECOVERY_DIR", {}).isNotEmpty();   // 1.69.15: not in the tests
    if (recOn) recPool = std::make_unique<juce::ThreadPool>(1);
    startTimerHz(20);
}

BatutaProcessor::~BatutaProcessor() {
    stopTimer();
    if (recOn) { if (recPool) recPool->removeAllJobs(false, 5000); saveRecovery(true); recPool.reset(); }   // 1.69.15: the last copy, with the instruments
    if (privateChannel) { delete shared; shared = nullptr; }   // 1.44: its own channel goes with it
    else if (shared != nullptr && shared->batutaInstances.fetch_sub(1) == 1) batuta::clearScore(*shared);
    { BatutaProcessor* me = this; channelOwner().compare_exchange_strong(me, nullptr); }
}

// ---------------------------------------------------------------- the document
void BatutaProcessor::edit(const juce::String& what, const std::function<void(Doc&)>& change, bool undoable) {
    const auto now = juce::Time::getMillisecondCounter();
    // 1.84.5: one Undo takes back one thing you did: edits merge only while you drag (a fader, a curve, a note), not clicks
    // that follow each other (before: two clicks on a card within a second came back together)
    const bool dragging = juce::MessageManager::existsAndIsCurrentThread() && juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown();
    const bool sameGesture = !undoStack.empty() && undoStack.back().name == what && now - lastEditMs < 1200 && dragging;
    lastEditMs = now;
    if (undoable && !sameGesture) {
        undoStack.push_back({what, d});
        if (undoStack.size() > 80) undoStack.erase(undoStack.begin());
        redoStack.clear();
    }
    logText("edit: " + what);
    ++editSerial;   // 1.14: the app knows the song changed since it was saved
    const auto outsBefore = d.outputs;
    change(d);
    syncLibraries(outsBefore);
    changed();
}
// A library is calibrated once (softest / loudest, louder than the others, timing): what you set on one
// track goes to every track on the same library; a track that moves to another library takes that
// library's calibration (yours if another track on it has one, else the library's own values).
void BatutaProcessor::syncLibraries(const std::array<bt::Output, bt::kParts>& before) {
    auto lib = [this] (const std::string& id) -> std::string {
        const ArtMap* m = map(id);
        if (m == nullptr) return {};
        std::string l = m->library;
        const std::string mine = " (mine)";
        if (l.size() > mine.size() && l.compare(l.size() - mine.size(), mine.size(), mine) == 0) l = l.substr(0, l.size() - mine.size());
        return l;
    };
    for (int o = 0; o < kParts; ++o) {
        auto& now = outputAt(d, o);
        const auto& was = before[(size_t) o];
        const std::string L = lib(now.mapId);
        const bool calChanged = now.calSet != was.calSet || now.ccLow != was.ccLow || now.ccHigh != was.ccHigh || now.trim != was.trim;
        const bool timeChanged = now.timingSet != was.timingSet || now.timingMs != was.timingMs;
        if (now.mapId != was.mapId && lib(was.mapId) != L && !calChanged && !timeChanged) {
            // a new library: its calibration, not the old one's
            now.calSet = false; now.timingSet = false;
            for (int q = 0; q < kParts; ++q) {
                const auto& other = outputAt(d, q);
                if (q == o || L.empty() || lib(other.mapId) != L) continue;
                if (other.calSet && !now.calSet) { now.calSet = true; now.ccLow = other.ccLow; now.ccHigh = other.ccHigh; now.trim = other.trim; }
                if (other.timingSet && !now.timingSet) { now.timingSet = true; now.timingMs = other.timingMs; }
            }
            continue;
        }
        // 1.2: a calibration or timing you change stays on this output (it went to every track of the library)
    }
}
bool BatutaProcessor::undo() {
    ++editSerial;
    if (undoStack.empty()) return false;
    redoStack.push_back({undoStack.back().name, d});
    d = undoStack.back().doc; undoStack.pop_back();
    changed(); return true;
}
bool BatutaProcessor::redo() {
    ++editSerial;
    if (redoStack.empty()) return false;
    undoStack.push_back({redoStack.back().name, d});
    d = redoStack.back().doc; redoStack.pop_back();
    changed(); return true;
}

void BatutaProcessor::changed() {
    shareDirty = true;   // 1.10
    if (auto* t = sdl::openTransport()) t->songSerial.fetch_add(1);   // 1.27
    setFreeSlot(0, d.freeKind[0]); setFreeSlot(1, d.freeKind[1]);
    liveChoice.store(d.plan.liveFollow);
    fitSections(d.plan, d.song);
    d.expr.fit(d.song.length());
    arr = arrangeDoc(d);   // 1.4: for what can sound, with the percussion
    {   // 1.4.9: the percussion Batuta picked in each section is kept from now on (until you ask it to pick again)
        bool any = false;
        for (size_t si = 0; si < d.plan.sections.size(); ++si) {
            auto& sec = d.plan.sections[si];
            if (sec.percKept) continue;
            const double a0 = d.song.barStart(sec.startBar), a1 = d.song.barStart(sec.endBar);
            sec.percPicked.clear();
            for (size_t k = 0; k < arr.perc.size(); ++k) {
                if (percChoice(d.plan, (int) si, (int) k).state == 1) continue;   // chosen by the idea or you: not Batuta's pick
                for (auto& n : arr.perc[k]) if (n.start >= a0 - 1e-6 && n.start < a1 - 1e-6) { sec.percPicked.push_back((int) k); break; }
            }
            sec.percKept = true; any = true;
        }
        juce::ignoreUnused(any);
    }
    // second tracks: an instrument in both a section's rhythm idea and its lead plays the rhythm on its own track
    // and the lead on its copy; without a copy, the lead
    std::array<bool, kParts> sharedPart {};
    for (auto& sec : d.plan.sections) for (int p = 0; p < kParts; ++p) sharedPart[(size_t) p] = sharedPart[(size_t) p] || sharedWithLead(d.plan, sec, p);
    std::array<int, kParts> dupFor; dupFor.fill(-1);
    // 1.4.10: only a second track that's there (its Link playing in the last few seconds): a copy you deleted, or one
    // Logic doesn't run, no longer takes the lead away from the instrument's own track
    for (int c = 0; c < kDupTracks; ++c) { const int o = d.dupOf[(size_t) c]; if (o >= 0 && o < kParts && dupLive[(size_t) c]) dupFor[(size_t) o] = c; }
    bool anyDup = false; for (int o = 0; o < kParts; ++o) anyDup = anyDup || (dupFor[(size_t) o] >= 0 && sharedPart[(size_t) outputAt(d, o).part]);
    Arrangement arrR, arrS;
    if (anyDup) { Doc dr = d; dr.plan.rhythmWins = true; arrR = arrangeDoc(dr); Doc ds = d; ds.plan.editsSecond = true; arrS = arrangeDoc(ds); }   // 1.71.3: arrS: the second tracks, with their own edits
    dupWanted = 0;
    // 1.4: every output's score (the 24, the versions, the percussion)
    {
        const int total = batuta::kDupBase;
        auto one = [&] (int o) {
            if (o >= outputCount(d)) { scores[(size_t) o] = OutputScore(); return; }
            if (o < kParts) { const int p = outputAt(d, o).part; const bool split = dupFor[(size_t) o] >= 0 && sharedPart[(size_t) p]; scores[(size_t) o] = scoreFor(d, split ? arrR : arr, o, allMaps, split ? 1 : 0); }
            else scores[(size_t) o] = scoreFor(d, arr, o, allMaps);
        };
        for (int o = 0; o < total; ++o) one(o);   // (one at a time: scoring on several threads at once wasn't safe)
    }
    for (int o = 0; o < kParts; ++o) { const int p = outputAt(d, o).part; if (sharedPart[(size_t) p] && dupFor[(size_t) o] < 0) dupWanted |= 1u << o; }
    for (int c = 0; c < kDupTracks; ++c) {
        const int o = d.dupOf[(size_t) c];
        auto& sc = scores[(size_t) (batuta::kDupBase + c)];
        sc = OutputScore();
        if (o < 0 || o >= kParts) continue;
        const int p = outputAt(d, o).part;
        Arrangement ad = anyDup ? arrS : arr;   // the lead's notes on this instrument, where it shares the instrument with the rhythm (1.71.3: and your edits for the second track)
        auto& v = ad.parts[(size_t) p];
        v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& n) {
            const int si = sectionAt(d.plan, d.song.barAt(n.start + 1e-6));
            return si < 0 || !sharedWithLead(d.plan, d.plan.sections[(size_t) si], p);
        }), v.end());
        sc = scoreFor(d, ad, o, allMaps, 2);
    }
    warns = checkArrangement(d, arr);
    publish();
}

void BatutaProcessor::publish() {
    // the audio thread's copy
    auto s = std::make_shared<Snapshot>();
    // 1.4: who plays each instrument in each section (the ensemble or a version), for live playing
    s->who.assign(d.plan.sections.size(), {});
    s->voiceCentre.clear();   // 1.78 Orchestrate live: each voice's middle, per section
    if (hasOrchestration(d)) for (int si = 0; si < (int) d.plan.sections.size(); ++si) s->voiceCentre.push_back(voiceCentres(d, si));
    for (size_t si = 0; si < d.plan.sections.size(); ++si) for (int p = 0; p < kParts; ++p) s->who[si][(size_t) p] = (int8_t) versionsPlaying(d, (int) si, p);   // 1.40: bits
    { Doc dl = d; dl.plan = livePlan(d.plan, d.song); for (int p = 0; p < kParts; ++p) s->whoLive[(size_t) p] = (int8_t) versionsPlaying(dl, 0, p); }
    // 1.4: the extra percussion live: in each section, the pattern it plays in its first bar there (a shaker's eighths,
    // the tambourine's backbeat...) on its key; tuned ones (marimba, vibraphone...) play the chord you hold
    // 1.4.2: live, you hear the idea's own instruments only. The extra percussion joins only where the idea plays
    // drums (its rhythm, on its key); the tuned ones (marimba, vibraphone...) and the bass winds never take your chord
    // 1.4.11: worked out for a plan and some bars: each section's first bars, and the bars with an idea of their own
    // 1.56: a bar's rhythm (bit k: a note on 16th k) in 16 steps or fewer: the bar itself; a long bar (5/4, 7/4, 12/8): the
    // part of it that repeats, else on 8ths when every note falls on one. False: it doesn't fit
    auto fitRhythm = [] (uint64_t full, int steps, uint32_t& pat, uint8_t& len, float& step) {
        step = 0.25f;
        if (steps <= 32) { pat = (uint32_t) full; len = (uint8_t) steps; return true; }   // up to 32 steps: a bar of 7/4 or 12/8 in 16ths
        for (int P = 1; P <= 32; ++P) { if (steps % P) continue; bool rep = true; for (int k = 0; k < steps && rep; ++k) rep = ((full >> k) & 1ull) == ((full >> (k % P)) & 1ull); if (rep) { pat = (uint32_t) (full & ((1ull << P) - 1)); len = (uint8_t) P; return true; } }
        bool on8 = steps % 2 == 0 && steps / 2 <= 32; for (int k = 0; k < steps && on8; ++k) if (((full >> k) & 1ull) && k % 2) on8 = false;
        if (on8) { pat = 0; for (int k = 0; k < steps; k += 2) if ((full >> k) & 1ull) pat |= (1u << (k / 2)); len = (uint8_t) (steps / 2); step = 0.5f; return true; }
        return false;
    };
    auto approxRhythm = [] (uint64_t full, int steps, uint32_t& pat, uint8_t& len, float& step) {   // the nearest 8ths (or beats)
        const int g = steps / 2 <= 32 ? 2 : 4; pat = 0; len = (uint8_t) std::min(32, (steps + g - 1) / g); step = 0.25f * g;
        for (int k = 0; k < steps; ++k) if ((full >> k) & 1ull) pat |= (1u << std::min(31, k / g));
    };
    auto percLiveFor = [&] (const Plan& pl, size_t si, int fromBar, int toBar, std::array<Snapshot::PercLive, kMaxExtra>& outL, const Arrangement& arr) {
        bool drums = false;
        if (si < arr.cells.size()) for (int p = 0; p < kParts; ++p) if (isDrum(p) && partOnAt(pl, (int) si, p) && arr.cells[si][(size_t) p].role != Role::Rest) drums = true;
        for (size_t i = 0; i < d.extra.size() && i < (size_t) kMaxExtra; ++i) {
            const auto& x = d.extra[i];
            if (x.perc < 0 || x.perc >= (int) arr.perc.size()) continue;
            const auto& pd = percCatalog()[(size_t) x.perc];
            const PercChoice ch = percChoice(pl, (int) si, x.perc);
            if (ch.state == 0) continue;
            if (ch.state < 0 && (!drums || pd.tuned || sectionHasPercIdea(pl, (int) si))) continue;   // 1.5: a percussion idea chose
            auto& L = outL[i];
            for (int b = fromBar; b < toBar && !L.on; ++b) {
                const double bs = d.song.barStart(b), bl = d.song.barLen(b);
                const int steps = std::clamp((int) std::lround(bl / 0.25), 1, 64);
                uint64_t full = 0; std::map<int, int> keys; int vel = 0, nIn = 0;
                std::vector<std::pair<int, int>> hits;   // 1.69.2: (step, key)
                for (auto& n : arr.perc[(size_t) x.perc]) {
                    if (n.start < bs - 1e-6 || n.start >= bs + bl - 1e-6) continue;
                    const int st = std::clamp((int) std::lround((n.start - bs) / 0.25), 0, steps - 1);
                    full |= 1ull << st; keys[n.pitch]++; vel += n.vel; ++nIn; hits.push_back({st, n.pitch});
                }
                if (nIn == 0) continue;
                uint32_t pat = 0; uint8_t plen = 0; float pstep = 0.25f;
                if (!fitRhythm(full, steps, pat, plen, pstep)) approxRhythm(full, steps, pat, plen, pstep);   // a long bar that fits nowhere: the nearest 8ths
                L.on = true; L.tuned = pd.tuned; L.kind = pd.kind; L.id = pd.id; L.low = pd.low; L.high = pd.high;
                int best = 60, bc = -1; for (auto& [k, c] : keys) if (c > bc) { bc = c; best = k; }
                if (const ArtMap* pm = map(x.mapId); !pd.tuned && pm && pm->by == SwitchBy::Note && pm->value[(size_t) Art::Hit] >= 0) best = pm->value[(size_t) Art::Hit];   // a key per articulation (Symphony Series): its hit key (1.69.15: not a tuned one: it keeps its notes)
                L.key = (uint8_t) std::clamp(best, 0, 127); L.pat = pat; L.patLen = plen; L.step = pstep; L.vel = (uint8_t) std::clamp(vel / nIn, 1, 127);
                if (!pd.tuned) {   // 1.69.2: the bars as the score has them (up to four), step by step (each sound on its own step)
                    const int nb = std::clamp(std::min(toBar - b, 64 / std::max(1, steps)), 1, 4);
                    std::map<int, int> kk; std::vector<std::pair<int, int>> hh;
                    for (int bb = b; bb < b + nb; ++bb) {
                        if (d.song.barLen(bb) != bl) break;
                        const double bs2 = d.song.barStart(bb);
                        for (auto& n : arr.perc[(size_t) x.perc]) { if (n.start < bs2 - 1e-6 || n.start >= bs2 + bl - 1e-6) continue; hh.push_back({(bb - b) * steps + std::clamp((int) std::lround((n.start - bs2) / 0.25), 0, steps - 1), n.pitch}); kk[n.pitch]++; }
                        L.seqLen = (uint8_t) ((bb - b + 1) * steps);
                    }
                    if (kk.size() <= 12 && L.seqLen > 0) {
                        L.nKeys = 0; for (auto& [k2, c2] : kk) L.keys[L.nKeys++] = (uint8_t) std::clamp(k2, 0, 127);
                        for (int i = 0; i < 64; ++i) L.seqMask[i] = 0;
                        for (auto& [st, k2] : hh) { int i = 0; while (i < L.nKeys && L.keys[i] != k2) ++i; if (i < L.nKeys && st < 64) L.seqMask[st] = (uint16_t) (L.seqMask[st] | (1u << i)); }
                    } else L.seqLen = 0;
                }
            }
        }
    };
    // 1.5: the orchestra's drums: the pattern each one plays in those bars of its score, on its key (the score has
    // the library's keys already)
    auto drumLiveFor = [&] (const std::vector<OutputScore>& sc, const Song& song, int fromBar, int toBar, std::array<Snapshot::PercLive, kParts>& outD) {
        for (int o = 0; o < kParts && o < (int) sc.size(); ++o) {
            if (!isDrum(outputAt(d, o).part)) continue;
            auto& L = outD[(size_t) o];
            for (int b = fromBar; b < toBar && !L.on; ++b) {
                const double bs = song.barStart(b), bl = song.barLen(b);
                const int steps = std::clamp((int) std::lround(bl / 0.25), 1, 64);
                uint64_t full = 0; std::map<int, int> keyN; int vel = 0, nIn = 0;
                std::vector<std::pair<int, int>> hits;   // 1.69.2: (step, key)
                for (auto& e : sc[(size_t) o].events) {
                    if (e.kind != (uint8_t) EvKind::Note || e.sw || e.start < bs - 1e-6 || e.start >= bs + bl - 1e-6) continue;
                    const int st = std::clamp((int) std::lround((e.start - bs) / 0.25), 0, steps - 1);
                    full |= 1ull << st; keyN[e.data1]++; vel += e.data2; ++nIn; hits.push_back({st, e.data1});
                }
                if (nIn == 0) continue;
                uint32_t pat = 0; uint8_t plen = 0; float pstep = 0.25f;
                if (!fitRhythm(full, steps, pat, plen, pstep)) approxRhythm(full, steps, pat, plen, pstep);
                L.on = true; L.tuned = false; L.id = "drum";
                int best = 36, bc = -1; for (auto& [k2, c2] : keyN) if (c2 > bc) { bc = c2; best = k2; }
                L.key = (uint8_t) std::clamp(best, 0, 127); L.pat = pat; L.patLen = plen; L.step = pstep; L.vel = (uint8_t) std::clamp(vel / nIn, 1, 127);
                {   // 1.69.2: the bars as the score has them (up to 64 steps: four bars of 16ths), every step's own drum (which tom on each hit)
                    const int nb = std::clamp(std::min(toBar - b, 64 / std::max(1, steps)), 1, 4);
                    std::map<int, int> kk; std::vector<std::pair<int, int>> hh;
                    for (int bb = b; bb < b + nb; ++bb) {
                        if (song.barLen(bb) != bl) break;
                        const double bs2 = song.barStart(bb);
                        for (auto& e : sc[(size_t) o].events) {
                            if (e.kind != (uint8_t) EvKind::Note || e.sw || e.start < bs2 - 1e-6 || e.start >= bs2 + bl - 1e-6) continue;
                            hh.push_back({(bb - b) * steps + std::clamp((int) std::lround((e.start - bs2) / 0.25), 0, steps - 1), e.data1}); kk[e.data1]++;
                        }
                        L.seqLen = (uint8_t) ((bb - b + 1) * steps);
                    }
                    if (kk.size() <= 12 && L.seqLen > 0) {
                        L.nKeys = 0; for (auto& [k2, c2] : kk) L.keys[L.nKeys++] = (uint8_t) std::clamp(k2, 0, 127);
                        for (int i = 0; i < 64; ++i) L.seqMask[i] = 0;
                        for (auto& [st, k2] : hh) { int i = 0; while (i < L.nKeys && L.keys[i] != k2) ++i; if (i < L.nKeys && st < 64) L.seqMask[st] = (uint16_t) (L.seqMask[st] | (1u << i)); }
                    } else L.seqLen = 0;
                }
            }
        }
    };
    // 1.5: what the percussion plays live in a spot (a section, a bar with its own idea, the LIVE column) comes from
    // four bars of that spot arranged over an example (a chord a bar): live percussion plays even where your song
    // has nothing written yet (the song's own drums stay silent there), and it's always that spot's ideas
    auto liveSample = [&] (const Plan& pl, int si, std::array<Snapshot::PercLive, kMaxExtra>& outP, std::array<Snapshot::PercLive, kParts>& outD, std::array<Snapshot::PartLive, kParts>& outT) {
        if (si < 0 || si >= (int) pl.sections.size()) return;
        // the cache: the same spot (ideas, your choices there, the ensemble, the libraries) is worked out once
        std::string key;
        {
            const Section& sec = pl.sections[(size_t) si];
            auto add = [&key] (long v) { key += std::to_string(v); key += ','; };
            add(sec.idea); add(sec.lead); add(sec.perc); add((int) pl.colour); add(pl.ensemble);
            add(d.song.numAt(sec.startBar)); add(d.song.denAt(sec.startBar));
            for (int i : {sec.idea, sec.lead, sec.perc}) if (i >= 0 && i < ideaCount(pl)) for (auto& l : ideaAt(pl, i).layers) { add((int) l.role); add((int) l.figure); add((int) l.rate); add(l.level); for (int q : l.parts) add(q); key += '/'; for (int q : l.perc) add(q); key += ';'; }
            for (auto& c : sec.cells) { add((int) c.role); add((int) c.figure); add(c.level); add((int) c.rate); add(c.octave); add((int) c.art); add(c.dbl); }   // 1.15: how fast, octave... changed live too (they were kept from before)
            for (int v : sec.var) add(v);                                                  // 1.15: the numbered variations
            for (auto& pt : sec.pattern) { add((int) pt.size()); for (auto& st : pt) { add((long) std::lround(st.at * 100)); add(st.tone); add(st.shift); add((long) std::lround(st.len * 100)); } }
            for (auto& [k2, pc] : sec.percCells) { add(k2); add(pc.mode); add((int) pc.figure); add((int) pc.rate); add(pc.level); }
            for (bool on : pl.partOn) key += on ? '1' : '0';
            add(sec.colourSec); add(sec.ensembleSec); for (bool on : sec.partOnSec) key += on ? '1' : '0';   // 1.20: the section's own ensemble, colour and knobs
            add((long) std::lround(sec.energySec * 100)); add((long) std::lround(sec.densitySec * 100)); add((long) std::lround(sec.regSec * 100)); add((long) std::lround(sec.swingSec * 100)); add(sec.tuneOff ? 1 : 0); add(sec.rhythmOff ? 1 : 0); add(sec.speed); add(sec.percSpeed);   // 1.72
            for (int o = 0; o < outputCount(d); ++o) { key += outputAt(d, o).mapId; add(outputAt(d, o).perc); add(outputAt(d, o).part); add(outputAt(d, o).mute ? 1 : 0); for (int dn : outputAt(d, o).drumNotes) add(dn); add(outputAt(d, o).octShift); add(outputAt(d, o).lowNote); add(outputAt(d, o).highNote); if (const ArtMap* mm = map(outputAt(d, o).mapId)) { add((int) mm->by); for (int v : mm->value) add(v); } }   // 1.69.11: the drums' keys follow your map's keys and Backstage's keys at once (a map's key you changed kept the old one live until the song was reopened)
        }
        if (auto it = liveSampleCache.find(key); it != liveSampleCache.end()) { outP = it->second.perc; outD = it->second.drums; outT = it->second.parts; return; }
        Doc m = d;
        m.plan = pl;
        Section sec = pl.sections[(size_t) si];
        sec.startBar = 0; sec.endBar = 4; sec.build = 0; sec.transIn = 0;
        m.plan.sections = {sec}; m.plan.barIdea.clear(); m.plan.edits.clear(); m.plan.openEnd = true;
        for (auto& x : m.plan.sections) { x.percKept = false; x.percPicked.clear(); }
        Song& so = m.song;
        so.num = d.song.numAt(pl.sections[(size_t) si].startBar); so.den = d.song.denAt(pl.sections[(size_t) si].startBar);
        so.meter.clear(); so.tempo.clear(); so.keys.clear(); so.chords.clear(); so.chordEdits.clear(); so.chordEnds.clear();
        so.bars = 4;
        Line t {"Tune", LineRole::Melody, {}, true}, c {"Chords", LineRole::Harmony, {}, true}, bl {"Bass", LineRole::Bass, {}, true};
        int id = 1;
        for (int bar = 0; bar < 4; ++bar) {
            const double st = so.barStart(bar), len = so.barLen(bar);
            for (int k : {60, 64, 67}) c.notes.push_back(SNote {st, len * 0.98, k, 80, id++});
            bl.notes.push_back(SNote {st, len * 0.98, 36, 85, id++});
            t.notes.push_back(SNote {st, len * 0.98, 76, 90, id++});
        }
        so.lines = {t, c, bl}; so.nextId = id; so.recInto = -1;
        analyse(so);
        m.expr.master.assign((size_t) std::max(2, (int) std::ceil(so.length() * m.expr.pointsPerBeat) + 1), 0.55f);
        m.expr.fit(so.length());
        const Arrangement am = arrangeDoc(m);
        outP = {}; outD = {};
        percLiveFor(m.plan, 0, 0, 4, outP, am);
        std::vector<OutputScore> sc; for (int o = 0; o < kParts && o < outputCount(m); ++o) sc.push_back(isDrum(outputAt(m, o).part) ? scoreFor(m, am, o, allMaps) : OutputScore());
        drumLiveFor(sc, so, 0, 4, outD);
        // 1.56: each instrument, as the song writes it in these bars (the second bar, else the third): its rhythm on 16ths,
        // how many notes it strikes together, whether it holds, the notes it chose (in C, for which to keep live)
        outT = {};
        for (int p = 0; p < kParts; ++p) {
            if (isDrum(p) || am.cells.empty()) continue;
            const Role ro = am.cells[0][(size_t) p].role;
            if (ro == Role::Melody || ro == Role::SecondVoice || ro == Role::Counter || ro == Role::Countermelody || ro == Role::Colour || ro == Role::Rest || ro == Role::AsWritten) continue;   // the tune follows your fingers
            for (int b : {1, 2, 0}) {   // (a held part ties over from the first bar: the example's chord doesn't change)
                const double bs = so.barStart(b), bl = so.barLen(b);
                const int steps = (int) std::lround(bl / 0.25);
                if (steps < 1 || steps > 64) break;
                std::map<int, std::vector<const PNote*>> at; std::vector<double> lens;
                for (auto& n : am.parts[(size_t) p]) if (n.start >= bs - 1e-6 && n.start < bs + bl - 1e-6 && !n.flourish) { at[std::clamp((int) std::lround((n.start - bs) / 0.25), 0, steps - 1)].push_back(&n); lens.push_back(n.len); }
                if (at.empty()) continue;
                auto& T = outT[(size_t) p];
                T.on = true; T.pat = 0; T.count = 0; T.step = 0.25f;
                uint64_t full = 0; std::map<int, int> sizes; for (auto& [st, v] : at) { full |= 1ull << st; ++sizes[(int) std::min<size_t>(6, v.size())]; }
                // 1.56: the bar's rhythm in 16 steps or fewer. A long bar (5/4, 7/4, 12/8): the part of it that repeats (a beat,
                // half a bar...), else on 8ths when every note falls on one; else no rhythm (only how many notes)
                if (!fitRhythm(full, steps, T.pat, T.patLen, T.step)) { T.pat = 0; T.patLen = 0; }
                { int bc = -1; for (auto& [n, c] : sizes) if (c > bc) { bc = c; T.count = (uint8_t) n; } }   // how many it usually strikes together
                std::sort(lens.begin(), lens.end()); T.held = at.size() <= 1 && lens[lens.size() / 2] >= bl * 0.5;   // one long note in the bar (a march's bass on 1 and 3 is a rhythm)
                std::vector<int> first; for (auto* n : at.begin()->second) first.push_back(n->pitch); std::sort(first.begin(), first.end());
                for (size_t i = 0; i < first.size() && i < T.tp.size(); ++i) T.tp[i] = (int8_t) std::clamp(first[i], 0, 127);
                break;
            }
        }
        if (liveSampleCache.size() > 256) liveSampleCache.clear();
        liveSampleCache[key] = {outP, outD, outT};
    };
    {   // 1.5: mute and solo: live too, not only the written song (a second track follows its output)
        bool anySolo = false; for (int o = 0; o < outputCount(d); ++o) anySolo |= outputAt(d, o).solo;
        for (int ch = 0; ch < batuta::kOutputs; ++ch) {
            const int o = ch < batuta::kDupBase ? ch : d.dupOf[(size_t) (ch - batuta::kDupBase)];
            if (o < 0 || o >= outputCount(d)) continue;
            s->outSilent[(size_t) ch] = outputAt(d, o).mute || (anySolo && !outputAt(d, o).solo);
        }
    }
    for (int o = 0; o < batuta::kDupBase && o < outputCount(d); ++o) { const auto& x = outputAt(d, o); s->outFit[(size_t) o] = {x.rangeSet(), x.libOctaves(), x.lowNote >= 0 ? x.lowNote : 0, x.highNote >= 0 ? x.highNote : 127}; }   // 1.15
    for (int xi = 0; xi < kMaxExtra; ++xi) { const int o = kParts + xi; s->extraPerc[(size_t) xi] = o < outputCount(d) ? outputAt(d, o).perc : -1; }
    for (int xi = 0; xi < kMaxExtra; ++xi) { const int o = kParts + xi; s->percStandOut[(size_t) xi] = o < outputCount(d) && outputAt(d, o).perc >= 0 ? percStandInOutput(d, outputAt(d, o).perc) : -1; }
    s->percLive.assign(d.plan.sections.size(), {});
    s->drumLive.assign(d.plan.sections.size(), {});
    s->partLive.assign(d.plan.sections.size(), {});
    { const Plan ep = effectivePlan(d); for (size_t si = 0; si < d.plan.sections.size(); ++si) liveSample(ep, (int) si, s->percLive[si], s->drumLive[si], s->partLive[si]); }
    { const Plan lp = livePlan(effectivePlan(d), d.song); liveSample(lp, 0, s->percLiveLive, s->drumLiveLive, s->partLiveLive); }   // the LIVE column (PLAY IT)
    for (int ch = 0; ch < batuta::kOutputs; ++ch) {
        // 0-23 the outputs, then the versions and the percussion, then the second tracks (a copy of an output's track)
        const int o = ch < kParts ? ch : ch < batuta::kDupBase ? (ch < outputCount(d) ? ch : -1) : d.dupOf[(size_t) (ch - batuta::kDupBase)];
        s->chanOf[(size_t) ch] = o;
        s->outVersion[(size_t) ch] = o >= 0 && o < outputCount(d) ? (int8_t) (outputAt(d, o).perc >= 0 ? -1 : outputAt(d, o).version) : 0;
        if (o < 0 || o >= outputCount(d)) continue;
        if (ch >= batuta::kDupBase && dupLive[(size_t) (ch - batuta::kDupBase)]) s->hasDup[(size_t) o] = true;
        auto& ev = s->events[(size_t) ch];
        for (auto& e : scores[(size_t) ch].events) {
            batuta::Event x; x.start = (float) e.start; x.length = (float) e.len; x.kind = e.kind; x.data1 = e.data1; x.data2 = e.data2; x.chan = e.chan;
            ev.push_back(x);
        }
        s->outputPart[(size_t) ch] = outputAt(d, o).part;
        for (auto& e : scores[(size_t) ch].events) if (e.kind == (uint8_t) EvKind::CC && e.data1 == 7) { s->songLevels[(size_t) ch] = true; break; }
        if (auto* m = map(outputAt(d, o).mapId)) { s->outputMap[(size_t) ch] = *m; s->hasMap[(size_t) ch] = true; }
        {   // the crash: the Hit key of the output's drum library (as the song plays it), else your drum note, else General MIDI
            const int p = outputAt(d, o).part; const int dn = outputAt(d, o).drumNotes[0];
            const auto& mm = s->outputMap[(size_t) ch];
            const int hitKey = s->hasMap[(size_t) ch] && mm.by == SwitchBy::Note ? (mm.value[(size_t) Art::Hit] >= 0 ? mm.value[(size_t) Art::Hit] : mm.value[(size_t) Art::Marcato]) : -1;
            s->crashNote[(size_t) ch] = dn >= 0 ? dn : hitKey >= 0 ? hitKey : part(p).hits[0];   // 1.69.9: your note first
        }
    }
    s->cells = arr.cells;
    for (auto& sec : d.plan.sections) s->sectionBars.push_back(sec.startBar);
    s->song.bpm = d.song.bpm; s->song.num = d.song.num; s->song.den = d.song.den; s->song.meter = d.song.meter; s->song.bars = d.song.bars;
    s->song.lines = d.song.lines; s->song.recReplace = d.song.recReplace; s->song.recInto = d.song.recInto;
    s->song.keys = d.song.keys;   // 1.13: the song's key on the audio side too (One finger built its chords in C major before; the white keys need it)
    s->plan = effectivePlan(d);   // 1.22: live plays with the instruments you have, as the song does (a job moves off an instrument with nothing loaded)
    // 1.75.1: Magic piano: while you record you hear a piano (Piano 1, your keys as you play them), not the idea:
    // the orchestration is what you make afterwards on the card. What's recorded doesn't change (Smart, as before)
    s->magicPiano = false;
    if (d.plan.magicRec && d.plan.liveTarget == 4 && !(d.song.recInto >= 0 && d.song.recInto < (int) d.song.lines.size())) { s->plan.liveTarget = 3; s->plan.liveInstrument = Pn1; s->magicPiano = true; }   // 1.78: but a section you orchestrated plays your orchestration
    s->live = livePlan(s->plan, d.song);
    s->planR = s->plan; s->planR.rhythmWins = true;
    s->liveR = s->live; s->liveR.rhythmWins = true;
    {   // 1.9.8: who really plays what in each plan, for the Mixer live
        auto all = [&] (const Plan& pl, std::vector<std::array<CellInfo, kParts>>& out) { out.clear(); for (int si = 0; si < (int) pl.sections.size(); ++si) out.push_back(sectionCells(d.song, pl, si)); };
        all(s->planR, s->cellsR); all(s->live, s->cellsLive); all(s->liveR, s->cellsLiveR);
    }
    for (auto& [bar, idea] : d.plan.barIdea) {   // an idea you dropped on one bar: live follows it there too
        const int si = sectionAt(d.plan, bar);
        if (si < 0 || si >= (int) d.plan.sections.size()) continue;
        // 1.4.11 (Rule 4): the bar keeps its section (your choices there, the other layers); its idea replaces one layer
        Plan bp = s->plan; chooseIdea(bp, bp.sections[(size_t) si], idea);   // 1.22: with the instruments you have
        liveSample(bp, si, s->percLiveBar[bar], s->drumLiveBar[bar], s->partLiveBar[bar]);   // its own percussion, live
        s->barPlans[bar] = std::move(bp);
    }
    { const juce::SpinLock::ScopedLockType l(snapLock); nextSnap = s; }

    hostRack.master.store(d.plan.masterDb <= -90 ? 0.0f : juce::Decibels::decibelsToGain(d.plan.masterDb));   // 1.25: the MASTER fader
    // the Link channel
    if (shared == nullptr) return;
    batuta::beginScoreWrite(*shared);
    shared->lengthBeats = (float) d.song.length();
    shared->bpm = (float) d.song.bpm;
    shared->startBeat = 0;
    {   // 1.1: the tempo map, beat by beat, for Batuta's own playback (Batuta and its Links agree on it)
        const bt::TempoMap tm(d.song, &d.plan);
        bool changes = false;
        const int nb = std::min(batuta::kTempoBeats, (int) std::ceil(d.song.length()) + 64);
        for (int i = 0; i < nb; ++i) { shared->tempoPerBeat[i] = (float) tm.bpm(i + 0.5); changes |= std::abs(shared->tempoPerBeat[i] - d.song.bpm) > 0.01; }
        shared->tempoBeats.store(changes ? (uint32_t) nb : 0u);
    }
    shared->wantsDup.store(dupWanted);
    for (int c = 0; c < kDupTracks; ++c) shared->dupParent[c].store(d.dupOf[(size_t) c]);
    {   // 1.4: the numbers Batuta shows ("3", "3a", "25") and the order new Links take the outputs in
        for (int ch = 0; ch < batuta::kOutputs; ++ch) std::memset(shared->outputLabels[ch], 0, sizeof(shared->outputLabels[ch]));
        for (int o = 0; o < outputCount(d) && o < batuta::kDupBase; ++o) std::snprintf(shared->outputLabels[o], sizeof(shared->outputLabels[o]), "%s", outputLabel(d, o).c_str());
        const auto order = outputOrder(d);
        std::memset(shared->outputFamily, 0, sizeof(shared->outputFamily)); std::memset(shared->outputKind, 0, sizeof(shared->outputKind));
        for (int o = 0; o < outputCount(d) && o < batuta::kDupBase; ++o) {
            const Output& x = outputAt(d, o);
            shared->outputFamily[o] = (uint8_t) (1 + (int) outputGroup(d, o));
            shared->outputKind[o] = (uint8_t) (x.perc >= 0 ? (percIsWind(x.perc) ? 5 : 4) : std::clamp(x.version, 0, 3));
        }
        int k = 0; for (int o : order) if (o < batuta::kDupBase && k < batuta::kOutputs) shared->claimOrder[k++] = (int16_t) o;
        for (; k < batuta::kOutputs; ++k) shared->claimOrder[k] = -1;
    }
    uint32_t cursor = 0;
    for (int ch = 0; ch < batuta::kOutputs; ++ch) {
        const int o = s->chanOf[(size_t) ch];
        const auto& ev = s->events[(size_t) ch];
        if (o < 0) { shared->eventCount[ch] = 0; shared->eventStart[ch] = 0; std::memset(shared->outputNames[ch], 0, sizeof(shared->outputNames[ch])); shared->pan[ch].store(0xff); continue; }
        {   // 1.23: the Mixer's pan, for every version of the instrument (live too: the Link sends it when it changes)
            const Output& po = outputAt(d, o);
            const int pv = po.perc < 0 && po.part >= 0 && po.part < kParts ? d.plan.pan[(size_t) po.part] : -1;
            shared->pan[ch].store(pv >= 0 ? (uint8_t) std::clamp(pv, 0, 127) : (uint8_t) 0xff);
        }
        const int n = batuta::putOutputEvents(*shared, ch, ev.data(), (int) ev.size(), cursor);
        if ((size_t) n < ev.size()) tooLong.store(true);   // the window says so: the Link can't play past this
        const Output& oo = outputAt(d, o);
        std::snprintf(shared->outputNames[ch], sizeof(shared->outputNames[ch]), ch < batuta::kDupBase ? "%s" : "%s 2", oo.track.c_str());
        // when you play this track yourself in Logic: a sustain (or legato) first, at a medium dynamic
        shared->thru[ch][0] = 0xff; shared->thru[ch][4] = 0xff;
        if (const ArtMap* mp = map(oo.mapId); mp && mp->by != SwitchBy::None && mp->by != SwitchBy::Note) {
            const Art a = mp->value[(size_t) Art::Sustain] >= 0 ? Art::Sustain : Art::Legato;
            std::vector<Event> sw; switchEvents(*mp, a, 0, sw);
            const int key = mp->value[(size_t) a];   // 1.4.6: the articulation's key first, then the second one (legato off by velocity)
            std::stable_sort(sw.begin(), sw.end(), [key] (const Event& x, const Event& y) { return (x.data1 == key) > (y.data1 == key); });
            shared->thru[ch][4] = 0xff;
            if (!sw.empty()) { shared->thru[ch][0] = sw[0].kind; shared->thru[ch][1] = sw[0].data1; shared->thru[ch][2] = sw[0].data2; shared->thru[ch][3] = sw[0].chan; }
            if (sw.size() > 1) { shared->thru[ch][4] = sw[1].kind; shared->thru[ch][5] = sw[1].data1; shared->thru[ch][6] = sw[1].data2; }
        }
        shared->thruCC1[ch] = (uint8_t) std::clamp(oo.calSet ? (oo.ccLow + oo.ccHigh) / 2 + 10 : 90, 1, 127);
    }
    batuta::endScoreWrite(*shared);
}

// 1.71.3: a draft's scores as the song plays them: an instrument with its second track playing keeps the rhythm (and
// your edits for it), its second track plays the tune (and your edits for it). Before, the second tracks were quiet while
// you auditioned and the instrument played the tune. soloWhich: 0 both, 1 the instrument only, 2 its second track only
void BatutaProcessor::writeDraftScores(const Doc& draft, int soloPart, int soloWhich) {
    const Arrangement a = arrangeDoc(draft);
    std::array<int, kParts> dupFor; dupFor.fill(-1);
    for (int c = 0; c < kDupTracks; ++c) { const int o = draft.dupOf[(size_t) c]; if (o >= 0 && o < kParts && dupLive[(size_t) c]) dupFor[(size_t) o] = c; }
    std::array<bool, kParts> sharedPart {};
    for (auto& sec : draft.plan.sections) for (int p = 0; p < kParts; ++p) sharedPart[(size_t) p] = sharedPart[(size_t) p] || sharedWithLead(draft.plan, sec, p);
    bool anyDup = false; for (int o = 0; o < kParts; ++o) anyDup = anyDup || (dupFor[(size_t) o] >= 0 && sharedPart[(size_t) outputAt(draft, o).part]);
    Arrangement aR, aS;
    if (anyDup) { Doc dr = draft; dr.plan.rhythmWins = true; aR = arrangeDoc(dr); Doc ds = draft; ds.plan.editsSecond = true; aS = arrangeDoc(ds); }
    auto soloed = [&] (int o) { return soloPart < 0 || (soloPart >= kPercMixBase ? outputAt(draft, o).perc == soloPart - kPercMixBase : (outputAt(draft, o).perc < 0 && outputAt(draft, o).part == soloPart)); };
    auto put = [&] (int ch, const OutputScore& sc, uint32_t& cursor) {
        std::vector<batuta::Event> ev;
        for (auto& e : sc.events) { batuta::Event x; x.start = (float) e.start; x.length = (float) e.len; x.kind = e.kind; x.data1 = e.data1; x.data2 = e.data2; x.chan = e.chan; ev.push_back(x); }
        batuta::putOutputEvents(*shared, ch, ev.data(), (int) ev.size(), cursor);
    };
    uint32_t cursor = 0;
    for (int o = 0; o < batuta::kOutputs; ++o) {
        OutputScore sc;
        if (o < outputCount(draft) && o < batuta::kDupBase && soloed(o)) {
            const bool split = o < kParts && dupFor[(size_t) o] >= 0 && sharedPart[(size_t) outputAt(draft, o).part];
            if (!(soloPart >= 0 && soloWhich == 2 && o < kParts && dupFor[(size_t) o] >= 0)) sc = scoreFor(draft, split ? aR : a, o, allMaps, split ? 1 : 0);
        } else if (o >= batuta::kDupBase && anyDup) {
            const int c = o - batuta::kDupBase, po = c < kDupTracks ? draft.dupOf[(size_t) c] : -1;
            if (po >= 0 && po < kParts && dupLive[(size_t) c] && soloed(po) && !(soloPart >= 0 && soloWhich == 1)) {
                const int p = outputAt(draft, po).part;
                Arrangement ad = aS; auto& v = ad.parts[(size_t) p];
                v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& n) { const int si = sectionAt(draft.plan, draft.song.barAt(n.start + 1e-6)); return si < 0 || !sharedWithLead(draft.plan, draft.plan.sections[(size_t) si], p); }), v.end());
                sc = scoreFor(draft, ad, po, allMaps, 2);
            }
        }
        put(o, sc, cursor);
    }
}
void BatutaProcessor::auditionDoc(const Doc& draft, int soloPart, double from, double to, bool loop, int soloWhich) {
    if (shared == nullptr || hostPlaying()) return;
    batuta::beginScoreWrite(*shared);
    shared->lengthBeats = (float) draft.song.length();
    writeDraftScores(draft, soloPart, soloWhich);
    batuta::endScoreWrite(*shared);
    auditionOn = true; auditionLoop = loop; auditionFrom = from; auditionTo = to;
    startPreview(from);
}
// 1.17: the close-up changed while HEAR IT plays: the new notes go out at once, the playhead keeps going
void BatutaProcessor::auditionRefresh(const Doc& draft, int soloPart, int soloWhich) {
    if (shared == nullptr || hostPlaying() || !auditionOn) return;
    batuta::beginScoreWrite(*shared);
    writeDraftScores(draft, soloPart, soloWhich);
    batuta::endScoreWrite(*shared);
}
void BatutaProcessor::tapStep(const Doc& draft, int p, double from, double to) {
    if (tapState.load() != 0 || hostPlaying()) return;
    const int o = p >= kPercMixBase ? percOutput(draft, p - kPercMixBase) : outputOfPart(draft, p);   // 1.23: a percussion-section instrument too
    if (o < 0 || o >= batuta::kOutputs) return;
    const Arrangement a = arrangeDoc(draft);
    const auto sc = scoreFor(draft, a, o, allMaps);
    batuta::LiveCopy c; c.figure = batuta::kHit; c.timing = 1; c.stepBeats = 1.0f;
    int vel = 1;
    for (auto& e : sc.events) {
        if (e.start >= to) break;
        if (e.kind == (uint8_t) EvKind::Switch && e.start < from + 0.01) { c.switchKind = batuta::kSwitch; c.switchData1 = e.data1; c.switchData2 = e.data2; }
        if (e.kind == (uint8_t) EvKind::Note && e.start >= from - 0.06 && c.count < 12) { c.pitches[c.count++] = e.data1; vel = std::max(vel, (int) e.data2); c.chan = e.chan; }
    }
    if (c.count == 0) return;
    c.velocity = (uint8_t) std::clamp(vel, 1, 127);
    tapCopy = c; tapOut = o;
    tapState.store(1, std::memory_order_release);
}
void BatutaProcessor::tapNote(const Doc& draft, int p, int pitch, int velocity, bool second, Art art) {
    if (tapState.load() == 1 || hostPlaying() || pitch < 0 || pitch > 127) return;   // a note still ringing is replaced by the next (moving a note through pitches)
    const int first = p >= kPercMixBase ? percOutput(draft, p - kPercMixBase) : outputOfPart(draft, p);
    if (first < 0 || first >= batuta::kOutputs) return;
    int o = first;
    // 1.75.1: editing the second track, its note is heard on the second track (it was heard on the instrument's first
    // track, with that track's articulation)
    if (second && first < kParts) for (int k = 0; k < kDupTracks; ++k) if (draft.dupOf[(size_t) k] == first && dupLive[(size_t) k]) { o = batuta::kDupBase + k; break; }
    batuta::LiveCopy c; c.figure = batuta::kHit; c.timing = 1; c.stepBeats = 0.5f;
    // 1.75.1: and with the note's own articulation (its key switch first), as it will play
    if (art != Art::Auto && first < (int) draft.outputs.size()) if (const ArtMap* m = map(outputAt(draft, first).mapId)) {
        const Art a = fallbackArt(*m, art);
        std::vector<Event> sw; switchEvents(*m, a, 0, sw);
        std::stable_sort(sw.begin(), sw.end(), [m, a] (const Event& x, const Event& y) { const int k = m->value[(size_t) a]; return (x.data1 == k) > (y.data1 == k); });
        if (!sw.empty()) { c.switchKind = sw[0].kind; c.switchData1 = sw[0].data1; c.switchData2 = sw[0].data2; }
        if (sw.size() > 1) { c.switch2Kind = sw[1].kind; c.switch2Data1 = sw[1].data1; c.switch2Data2 = sw[1].data2; }
        if (m->by == SwitchBy::Channel) c.chan = (uint8_t) std::clamp(m->value[(size_t) a], 0, 15);
    }
    c.pitches[0] = (uint8_t) pitch; c.count = 1; c.velocity = (uint8_t) std::clamp(velocity, 1, 127);
    tapCopy = c; tapOut = o;
    tapState.store(1, std::memory_order_release);
}
void BatutaProcessor::stopAudition() {
    if (!auditionOn) return;
    auditionOn = false;
    if (shared != nullptr) shared->previewOn.store(0);
    publish();
}

// Logic's timeline is the truth: while it plays, each bar's time signature (and the
// tempo of the first bar) comes from it. Like in Logic, a time signature lasts until the next one. Notes stay where they are, only the bar
// lines move; nothing goes into the undo list.
void BatutaProcessor::followHostTimeline() {
    if (!hostPlaying()) {
        hostSeenBar = -1;
        // 1.2: Logic's tempo while it's stopped (you changed it): a song with one tempo takes it at once. Not while
        // Batuta plays or records, not over a tempo map of the song's own; a demo keeps its tempo and says so.
        // 1.56: only when Logic's tempo itself changes (you changed it there): a tempo you set in Batuta stays (it was put
        // back to Logic's at once, so the song, live and REC could each end up on a different tempo)
        const double t = hostTempoAny.load();
        const Song& s = d.song;
        const bool hostMoved = t > 10 && std::abs(t - hostTempoFollowed) > 0.05;
        if (hostMoved && !previewing() && !captureArmed.load()) hostTempoFollowed = t;
        if (hostMoved && std::abs(t - s.bpm) > 0.05 && s.tempo.empty() && !previewing() && !captureArmed.load()) {
            if (s.keepTimeline) { if (!timelineWarned) { timelineWarned = true; timelineMismatch.store(true); } }
            else edit("Tempo from your DAW", [t] (Doc& doc) { doc.song.bpm = std::round(t * 100) / 100; analyse(doc.song); }, false);
        }
        return;
    }
    const int n = hostNum.load(), dd = hostDen.load();
    const double bp = hostBarPpq.load(), tempo = hostTempo.load();
    if (n <= 0 || dd <= 0 || bp < -1e-6) return;
    const double B = bp - startBeat();
    if (B < -1e-6) return;
    const Song& s = d.song;
    const int k = s.barAt(B + 1e-6);
    if (k == hostSeenBar || k >= s.bars + 64) return;
    if (std::abs(s.barStart(k) - B) > 0.02) return;   // Batuta's bars don't line up here yet (play from earlier)
    hostSeenBar = k;
    const bool meterDiffers = s.numAt(k) != n || s.denAt(k) != dd;
    const bool tempoDiffers = k == 0 && tempo > 10 && std::abs(tempo - s.bpm) > 0.05;
    // a demo keeps its own time signature and tempo: Logic should match it, not the other way round
    if (s.keepTimeline) {
        if (meterDiffers || (tempo > 10 && std::abs(tempo - s.bpm) > 0.05)) {
            if (!timelineWarned) { timelineWarned = true; timelineMismatch.store(true); }
            return;
        }
        if (k == 0) { timelineWarned = false; edit("The DAW matches the song", [] (Doc& doc) { doc.song.keepTimeline = false; }, false); }
        return;
    }
    if (!meterDiffers && !tempoDiffers) return;
    edit("Time signature from your DAW", [k, n, dd, tempo, meterDiffers, tempoDiffers] (Doc& doc) {
        auto& song = doc.song;
        if (tempoDiffers) song.bpm = std::round(tempo * 100) / 100;
        if (meterDiffers) {
            if (k == 0) { song.num = n; song.den = dd; }
            else {
                song.meter.erase(std::remove_if(song.meter.begin(), song.meter.end(), [k] (const orch::MeterChange& m) { return m.bar == k; }), song.meter.end());
                song.meter.push_back({k, n, dd});
            }
            std::sort(song.meter.begin(), song.meter.end(), [] (const orch::MeterChange& a, const orch::MeterChange& b) { return a.bar < b.bar; });
            // drop changes that change nothing
            std::vector<orch::MeterChange> clean; int pn = song.num, pd = song.den;
            for (auto& m : song.meter) if (m.bar > 0 && (m.num != pn || m.den != pd)) { clean.push_back(m); pn = m.num; pd = m.den; }
            song.meter = clean;
        }
        analyse(song);
    }, false);
}

// the take: notes arrive while Logic records and show in Sketch; when the recording stops they
// go into your sketch (one Cmd+Z), split or into one line, replacing or on top
void BatutaProcessor::followTake() {
    int a, as, b, bs;
    const int ready = recFifo.getNumReady();
    if (ready > 0) {
        recFifo.prepareToRead(ready, a, as, b, bs);
        auto use = [this] (const RecEv& e) {
            if (e.pitch == 255) {   // your mod wheel
                if (takeNow.startBeat < 0) { takeNow.startBeat = std::max(0.0, e.beat); takeNow.countInAt = recFrom.load(); }
                takeNow.wheel.push_back({std::max(0.0, e.beat), e.vel / 127.0f});
                if (e.on) { takeNow.wheelMoved = true; takeNow.active = true; }
                return;
            }
            if (e.pitch >= 200 && e.pitch < 212) {   // 1.69.1: an effect key: when you pressed it, how hard, how long you held it, and the chord under it
                takeNow.active = true;
                const int kind = e.pitch - 200;
                if (e.on) { bt::FxMark f; f.beat = std::max(0.0, e.beat); f.kind = kind; f.vel = std::max(1, (int) e.vel);
                            for (auto& [k, n] : takeNow.open) if (chordHand(d.plan, k)) f.keys.push_back(k);   // the keys you hold under it (as live: the chord hand when the keyboard is in two)
                            takeNow.fxOpen[kind] = (int) takeNow.fx.size(); takeNow.fx.push_back(f); }
                else if (auto it = takeNow.fxOpen.find(kind); it != takeNow.fxOpen.end()) { auto& f = takeNow.fx[(size_t) it->second]; f.len = std::max(0.0, e.beat - f.beat); takeNow.fxOpen.erase(it); }
                return;
            }
            takeNow.active = true;
            if (takeNow.startBeat < 0) { takeNow.startBeat = std::max(0.0, e.beat); takeNow.countInAt = recFrom.load(); }   // 1.9.2: where the count-in led
            if (e.on) { SNote n; n.start = std::max(0.0, e.beat); n.pitch = e.pitch; n.vel = std::max(1, (int) e.vel); n.len = 0.05; takeNow.open[e.pitch] = n; }
            else if (auto it = takeNow.open.find(e.pitch); it != takeNow.open.end()) {
                // 1.65: a key let go just after the playback stopped (its beat jumped back): the note lasts to where the take reached
                SNote n = it->second; const double endB = e.beat > n.start ? e.beat : std::max(e.beat, takeNow.lastBeat);
                n.len = std::max(0.03, endB - n.start); takeNow.notes.push_back(n); takeNow.open.erase(it); }
        };
        for (int i = 0; i < as; ++i) use(recBuf[(size_t) (a + i)]);
        for (int i = 0; i < bs; ++i) use(recBuf[(size_t) (b + i)]);
        recFifo.finishedRead(as + bs);
    }
    const bool stillGoing = hostRecording() || (captureArmed.load() && (hostPlaying() || previewing()));
    if (takeNow.active && stillGoing) takeNow.lastBeat = beatNow.load();   // where the take is now (a DAW cycle goes back: the latest, not the furthest)
    if (takeNow.active && !stillGoing) {
        const bool wasCapture = captureArmed.load();
        captureArmed.store(false);
        // 1.65: chords still held when the recording stops last to where it stopped. Before, the playback had already
        // stopped and the beat had gone back, so they were cut to a tenth of a beat (your second chord, 24 Nov 15:51)
        const double now = beatNow.load();
        for (auto& [k, n0] : takeNow.open) { SNote n = n0; n.len = std::max(0.1, (now > n.start ? now : std::max(now, takeNow.lastBeat)) - n.start); takeNow.notes.push_back(n); }
        for (auto& [k, i] : takeNow.fxOpen) { auto& f = takeNow.fx[(size_t) i]; f.len = std::max(0.1, (now > f.beat ? now : std::max(now, takeNow.lastBeat)) - f.beat); }   // 1.69.1: still held when it stopped
        auto notes = takeNow.notes;
        auto fxTake = takeNow.fx;
        auto wheel = takeNow.wheel; const bool moved = takeNow.wheelMoved; const double started = takeNow.startBeat; const double countInAt = takeNow.countInAt;
        takeNow = Take();
        const bool oneLine = d.song.recInto >= 0 && d.song.recInto < (int) d.song.lines.size();
        if (notes.empty() && !fxTake.empty()) edit("Recording effects", [&] (Doc& doc) { for (auto& f : fxTake) doc.song.fx.push_back(f); }, true);   // 1.69.1: only effects in this take
        if (!notes.empty() || (moved && oneLine)) {
            if (!notes.empty()) takesDone.fetch_add(1);   // 1.70.6
            int added = 0, lines = 0;
            std::stable_sort(wheel.begin(), wheel.end(), [] (const auto& x, const auto& y) { return x.first < y.first; });
            edit("Recording", [&] (Doc& doc) {
                std::vector<int> touched;
                // 1.59: what you heard is what plays back. Recording while live plays an idea you are trying (Ideas, PLAY IT:
                // the LIVE column), the bars you recorded take that idea; before, they kept the section's own idea, so the
                // playback was another orchestration than the one you played to
                if (!notes.empty() && doc.plan.liveFollow == -1 && doc.plan.live.idea >= 0 && doc.plan.live.idea < ideaCount(doc.plan)) {
                    double a0 = 1e18, a1 = -1; for (auto& n : notes) { a0 = std::min(a0, n.start); a1 = std::max(a1, n.start + n.len); }
                    const int b0 = doc.song.barAt(std::max(0.0, a0) + 1e-6), b1 = std::max(b0 + 1, doc.song.barAt(std::max(a0, a1 - 1e-3)) + 1);
                    if (doc.plan.sections.empty()) addNewSection(doc, std::max(4, b1), doc.plan.live.idea);
                    for (auto& sec : doc.plan.sections) {
                        if (sec.endBar <= b0 || sec.startBar >= b1 || sec.silent) continue;
                        sec.idea = doc.plan.live.idea; sec.lead = doc.plan.live.lead; sec.perc = doc.plan.live.perc; sec.tuneOff = doc.plan.live.tuneOff; sec.rhythmOff = doc.plan.live.rhythmOff;
                        for (int x = sec.startBar; x < sec.endBar; ++x) doc.plan.barIdea.erase(x);
                    }
                    if (doc.plan.sections.back().endBar < b1 && doc.plan.openEnd) {   // 1.83.6: a take past the last section makes it longer (before: a new section, B, on its own)
                        auto& lastS = doc.plan.sections.back(); lastS.endBar = b1;
                        if (!lastS.silent) { lastS.idea = doc.plan.live.idea; lastS.lead = doc.plan.live.lead; lastS.perc = doc.plan.live.perc; }
                    }
                    doc.plan.liveFollow = -2;   // live follows the song again: the same idea
                }
                // a section with a rhythm idea and no lead: everything you played is the bass and chords
                bool tune = true;
                if (!notes.empty() && !doc.plan.sections.empty()) {
                    double t0 = notes.front().start; for (auto& n : notes) t0 = std::min(t0, n.start);
                    const int si = std::max(0, sectionAt(doc.plan, doc.song.barAt(t0 + 1e-6)));
                    tune = false;
                    for (int q = 0; q < kParts && !tune; ++q) if (!isDrum(q)) { const Role rq = resolveCell(doc.plan, doc.song, si, q, doc.plan.colour).role; tune = rq == Role::Melody || rq == Role::SecondVoice || rq == Role::Colour; }
                }
                // 1.9.1: a take that sits behind the beat, all of it: moved onto the beat, and REC learns the delay
                takeAlignMs = 0;
                if (!notes.empty() && doc.plan.recAutoAlign) {
                    // REC after a count-in: the first beat you came in on
                    const double late = takeLateness(doc.song, notes, wasCapture && doc.plan.countIn > 0 && countInAt > -1.0e8 ? countInAt : -1.0);
                    if (late > 0) {
                        for (auto& nn : notes) nn.start = std::max(0.0, nn.start - late);
                        for (auto& w : wheel) w.first = std::max(0.0, w.first - late);
                        for (auto& f : fxTake) f.beat = std::max(0.0, f.beat - late);   // 1.69.1
                        const double ms = late * 60.0 / std::max(20.0, doc.song.bpm) * 1000.0;
                        takeAlignMs = (int) std::lround(ms);   // 1.56: this take only: REC no longer adds it to "Takes land late?" (it piled up, take after take)
                    }
                }
                // 1.16: recorded with One finger: the chords Batuta played are written, not only the keys you pressed
                // 1.52: written wherever you hear it: the keyboard in two, the whole orchestra, Smart, and your Chords line (it
                // was only the keyboard in two: recording into Chords with One finger wrote the one key you pressed)
                const bool intoChords = doc.plan.liveTarget == 1 && doc.song.recInto >= 0 && doc.song.recInto < (int) doc.song.lines.size() && doc.song.lines[(size_t) doc.song.recInto].role == LineRole::Harmony;
                if (!notes.empty() && doc.plan.oneFinger && (doc.plan.liveTarget == 0 || doc.plan.liveTarget == 2 || doc.plan.liveTarget == 4 || intoChords))
                    oneFingerTake(doc.song, notes, doc.plan.splitLive, doc.plan.liveTarget == 2 && tune, doc.plan.oneFingerKind, doc.plan.blackKeys);
                // 1.50: one instrument, as is: the take goes into that instrument's own line in Your lines ("Clarinet", played by
                // the clarinet; made the first time), never into the line you picked for other takes: recording the clarinet and
                // then the choir gives two lines, each on its own instrument (change "played by" there, like any line)
                const int pickedInto = doc.song.recInto;
                if (doc.plan.liveTarget == 3 && doc.plan.liveInstrument >= 0 && doc.plan.liveInstrument < kParts) {
                    const int inst = doc.plan.liveInstrument; int il = -1;
                    // the line you picked takes it if it is empty or already on this instrument; a line with notes on another
                    // instrument is never moved to this one (it was: the clarinet's line went over to the choir)
                    if (pickedInto >= 0 && pickedInto < (int) doc.song.lines.size()) {
                        const auto& P = doc.song.lines[(size_t) pickedInto];
                        if (P.player == inst || (P.player < 0 && P.notes.empty())) il = pickedInto;
                    }
                    if (il < 0) for (int li = 0; li < (int) doc.song.lines.size(); ++li) if (doc.song.lines[(size_t) li].player == inst && doc.song.lines[(size_t) li].role == LineRole::Other) il = li;
                    if (il < 0 && !notes.empty()) { Line L; L.name = part(inst).name; L.role = LineRole::Other; L.player = inst; doc.song.lines.push_back(L); il = (int) doc.song.lines.size() - 1; }
                    if (il >= 0) doc.song.recInto = il;
                }
                if (!fxTake.empty() || (doc.song.recReplace && !notes.empty())) {   // 1.69.1: your effects into the song (a take that replaces its bars replaces their effects too)
                    double a0 = 1e18, a1 = -1; for (auto& nn : notes) { a0 = std::min(a0, nn.start); a1 = std::max(a1, nn.start + nn.len); }
                    for (auto& f : fxTake) { a0 = std::min(a0, f.beat); a1 = std::max(a1, f.beat + std::max(0.1, f.len)); }
                    if (doc.song.recReplace && a1 > a0) doc.song.fx.erase(std::remove_if(doc.song.fx.begin(), doc.song.fx.end(), [&] (const FxMark& f) { return f.beat >= a0 - 1e-6 && f.beat < a1; }), doc.song.fx.end());
                    for (auto& f : fxTake) doc.song.fx.push_back(f);
                }
                if (!notes.empty()) added = addTake(doc.song, notes, &touched, tune, doc.plan.liveTarget == 4 && !(doc.song.recInto >= 0 && doc.song.recInto < (int) doc.song.lines.size()),
                                                    doc.plan.liveTarget == 2 ? doc.plan.melOct : 0, doc.plan.liveTarget == 2 ? doc.plan.bassOct : 0);   // 1.52: what you heard
                else touched = {doc.song.recInto};
                if (!notes.empty()) {   // 1.75: the take's bars
                    double a0 = 1e18, a1 = -1; for (auto& nn : notes) { a0 = std::min(a0, nn.start); a1 = std::max(a1, nn.start + nn.len); }
                    takeFromBar = doc.song.barAt(std::max(0.0, a0) + 1e-6); takeToBar = std::max(takeFromBar + 1, doc.song.barAt(std::max(a0, a1 - 1e-3)) + 1);
                } else { takeFromBar = takeToBar = -1; }
                if (doc.plan.liveTarget == 3 && doc.plan.liveVersion > 0 && takeFromBar >= 0 && doc.plan.liveInstrument >= 0 && doc.plan.liveInstrument < kParts)   // 1.82.8: recorded on its Solo: the Solo plays it there
                    for (auto& sc : doc.plan.sections) if (sc.startBar < takeToBar && sc.endBar > takeFromBar) sc.cells[(size_t) doc.plan.liveInstrument].players = doc.plan.liveVersion + 1;
                if (moved && !wheel.empty()) {   // your mod wheel: the dynamics of the lines you recorded, in the bars of the take
                    double t0 = started >= 0 ? started : wheel.front().first, t1 = now;
                    for (auto& n : notes) { t0 = std::min(t0, n.start); t1 = std::max(t1, n.start + n.len); }
                    const auto& sg = doc.song;
                    const int bA = sg.barAt(t0 + 1e-6), bZ = sg.barAt(std::max(t0, t1 - 1e-3)) + 1;
                    if (doc.plan.liveTarget == 3 && doc.plan.liveInstrument >= 0 && doc.plan.liveInstrument < kParts) {   // 1.48: one instrument, as is: your wheel shapes that instrument only
                        lines = wheelIntoPart(doc, arr, doc.plan.liveInstrument, wheel, sg.barStart(bA), sg.barStart(bZ)) > 0 ? 8 : 0;   // 1.50: 8: into that instrument's own curve (you can draw over it in Lights)
                    } else lines = wheelIntoCurves(doc, touched, wheel, sg.barStart(bA), sg.barStart(bZ));   // 1.2: into the rhythm or melody curve
                }
                // recorded on one instrument: its own line keeps the instrument; the line you picked for other takes stays picked
                if (doc.plan.liveTarget == 3) {
                    lastInstrumentLine = doc.song.recInto != pickedInto ? doc.song.recInto : -1;
                    if (doc.song.recInto >= 0 && doc.song.recInto < (int) doc.song.lines.size()) doc.song.lines[(size_t) doc.song.recInto].player = doc.plan.liveInstrument;
                    doc.song.recInto = pickedInto;
                }
                else lastInstrumentLine = -1;
                // 1.2: the first take in a song without sections: section A, with what you chose to record with
                if (doc.plan.sections.empty() && !notes.empty()) {
                    double t1 = 0; for (auto& n : notes) t1 = std::max(t1, n.start + n.len);
                    const int bars = std::max(4, ((doc.song.barAt(std::max(0.0, t1 - 1e-3)) + 1 + 3) / 4) * 4);
                    const int si = addNewSection(doc, bars, doc.plan.live.idea);
                    if (si >= 0) { auto& sc = doc.plan.sections[(size_t) si]; const auto& lv = doc.plan.live;
                        sc.lead = lv.lead; sc.perc = lv.perc; sc.flourish = lv.flourish; sc.flourishBy = lv.flourishBy; sc.flourishParts = lv.flourishParts; sc.flourishWhere = lv.flourishWhere; }
                }
                analyse(doc.song); doc.expr.fit(doc.song.length());
            });
            takeWheelLines = lines;
            if (onTake) onTake(wasCapture ? -added - 1 : added);
        }
    }
}

// ---------------------------------------------------------------- knobs
std::vector<std::string> BatutaProcessor::styles() const {
    std::vector<std::string> v;
    const int n = ideaCount(d.plan);
    for (int i = 0; i < n; ++i) {
        const Idea& id = ideaAt(d.plan, i);
        if (!id.pack.empty()) { auto it = d.plan.packsOn.find(id.pack); if (it != d.plan.packsOn.end() && !it->second) continue; }
        const std::string f = id.mine ? std::string("Mine") : id.family;
        if (std::find(v.begin(), v.end(), f) == v.end()) v.push_back(f);
    }
    return v;
}
std::vector<int> BatutaProcessor::ideasOfStyle(const std::string& st) const {
    std::vector<int> v;
    const int n = ideaCount(d.plan);
    for (int i = 0; i < n; ++i) {
        const Idea& id = ideaAt(d.plan, i);
        if (!id.pack.empty()) { auto it = d.plan.packsOn.find(id.pack); if (it != d.plan.packsOn.end() && !it->second) continue; }
        if ((id.mine ? std::string("Mine") : id.family) == st) v.push_back(i);
    }
    return v;
}
void BatutaProcessor::makeKnobs() {
    auto add = [this] (int k, juce::RangedAudioParameter* p) { addParameter(p); knobs[(size_t) k].p = p; };
    using PI = juce::AudioParameterInt; using PB = juce::AudioParameterBool; using PF = juce::AudioParameterFloat; using PC = juce::AudioParameterChoice;
    // 1.4.10: the knobs that shape the song (style, idea, section, colour, ensemble, octaves, split, follow, phrases, fills,
    // legato) can't be automated: Logic's automation (or a touched Smart Control) can't rewrite your song on Play
    auto attrI = [] (std::function<juce::String(int)> f) { return juce::AudioParameterIntAttributes().withStringFromValueFunction([f] (int v, int) { return f(v); }).withAutomatable(false); };
    const auto noAutoC = juce::AudioParameterChoiceAttributes().withAutomatable(false);
    const auto noAutoB = juce::AudioParameterBoolAttributes().withAutomatable(false);
    auto attrIA = [] (std::function<juce::String(int)> f) { return juce::AudioParameterIntAttributes().withStringFromValueFunction([f] (int v, int) { return f(v); }); };
    // page 1: play
    add(0, new PI(juce::ParameterID {"style", 1}, "Style", 0, 39, 0, attrI([this] (int v) { const auto st = styles(); return v < (int) st.size() ? juce::String(st[(size_t) v]) : juce::String("-"); })));
    add(1, new PI(juce::ParameterID {"idea", 1}, "Idea", 0, 63, 0, attrI([this] (int v) {
        const auto st = styles(); const int si = (int) std::lround(knobPlain(0));
        if (si >= (int) st.size()) return juce::String("-");
        const auto ids = ideasOfStyle(st[(size_t) si]);
        return v < (int) ids.size() ? juce::String(ideaAt(d.plan, ids[(size_t) v]).name) : juce::String("-"); })));
    add(2, new PI(juce::ParameterID {"section", 1}, "Section", 0, 40, 0, attrI([this] (int v) { return v == 0 ? juce::String("Live") : v - 1 < (int) d.plan.sections.size() ? juce::String(d.plan.sections[(size_t) v - 1].name) : juce::String("-"); })));
    { juce::StringArray cn; for (int c = 0; c < (int) Colour::Count; ++c) cn.add(colourName((Colour) c)); add(3, new PC(juce::ParameterID {"colour", 1}, "Colour", cn, 0, noAutoC)); }
    { juce::StringArray en; for (auto& e : ensembles()) en.add(e.name); add(4, new PC(juce::ParameterID {"ensemble", 1}, "Ensemble", en, 0, noAutoC)); }
    auto oct = [] (int v) { return v == 0 ? juce::String("Normal") : (v > 0 ? "+" : "") + juce::String(v) + " oct"; };
    add(5, new PI(juce::ParameterID {"bassOct", 1}, "Bass octave", -2, 2, 0, attrI(oct)));
    add(6, new PI(juce::ParameterID {"melodyOct", 1}, "Melody octave", -2, 2, 0, attrI(oct)));
    add(7, new PI(juce::ParameterID {"split", 1}, "Split", 36, 96, kMelodyFrom, attrI([] (int v) { static const char* n[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}; return juce::String(n[v % 12]) + juce::String(v / 12 - 2 + (bt::middleCOctave() - 3)); })));
    // page 2: feel
    add(8, new PI(juce::ParameterID {"dynamics", 1}, "Dynamics", 0, 127, 64));   // automatable
    add(9, new PF(juce::ParameterID {"humanize", 1}, "Humanize", juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 35.0f, juce::AudioParameterFloatAttributes().withLabel("%")));
    add(10, new PI(juce::ParameterID {"timing", 1}, "Timing", -100, 100, 0, attrIA([] (int v) { return v == 0 ? juce::String("on time") : juce::String(v) + " ms"; })));
    add(11, new PF(juce::ParameterID {"build", 1}, "Build", juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 100.0f, juce::AudioParameterFloatAttributes().withLabel("%")));
    add(12, new PC(juce::ParameterID {"follow", 1}, "Follow", juce::StringArray {"Follow tempo", "Free"}, 0, noAutoC));
    add(13, new PB(juce::ParameterID {"phrases", 1}, "Phrases", true, noAutoB));
    add(14, new PB(juce::ParameterID {"fills", 1}, "Fills", true, noAutoB));
    add(15, new PC(juce::ParameterID {"legatoEarly", 1}, "Legato early", juce::StringArray {"Off", "Up to a 16th", "Up to an 8th"}, 2, noAutoC));
    // page 3
    add(16, new PF(juce::ParameterID {"swing", 1}, "Swing", juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 0.0f, juce::AudioParameterFloatAttributes().withLabel("%")));
}
float BatutaProcessor::knobPlain(int k) const {
    const auto& pl = d.plan;
    switch (k) {
        case 0: { const auto st = styles(); const Idea& id = ideaAt(pl, pl.live.idea); const std::string f = id.mine ? std::string("Mine") : id.family;
                  for (size_t i = 0; i < st.size(); ++i) if (st[i] == f) return (float) i; return 0; }
        case 1: { const Idea& id = ideaAt(pl, pl.live.idea); const auto v = ideasOfStyle(id.mine ? std::string("Mine") : id.family);
                  for (size_t i = 0; i < v.size(); ++i) if (v[i] == pl.live.idea) return (float) i; return 0; }
        case 2: return (float) (pl.liveFollow < 0 ? 0 : pl.liveFollow + 1);
        case 3: return (float) (int) pl.colour;
        case 4: return (float) std::max(0, pl.ensemble);
        case 5: return (float) pl.bassOct;
        case 6: return (float) pl.melOct;
        case 7: return (float) pl.splitLive;
        case 8: return (float) knobDynamics;
        case 9: return pl.humanize * 100.0f;
        case 10: return (float) pl.timingMs;
        case 11: return pl.liveBuild * 100.0f;
        case 12: return (float) pl.liveTiming;
        case 13: return pl.phrases ? 1.0f : 0.0f;
        case 14: return pl.fills ? 1.0f : 0.0f;
        case 15: return pl.earlyLegato <= 0 ? 0.0f : pl.earlyLegato <= 0.25 + 1e-6 ? 1.0f : 2.0f;
        case 16: { auto it = pl.tweaks.find(pl.live.idea); const float sw = it != pl.tweaks.end() && it->second.swing >= 0 ? it->second.swing : ideaAt(pl, pl.live.idea).swing; return sw * 100.0f; }
        default: return 0;
    }
}
void BatutaProcessor::knobApply(int k, float v) {
    const int iv = (int) std::lround(v);
    switch (k) {
        case 0: { const auto st = styles(); if (iv >= (int) st.size()) return; const auto ids = ideasOfStyle(st[(size_t) iv]); if (ids.empty()) return;
                  const int to = ids.front(); { const Idea& cur = ideaAt(d.plan, d.plan.live.idea); if ((cur.mine ? std::string("Mine") : cur.family) == st[(size_t) iv]) return; }
                  edit("Live idea", [to] (Doc& dd) { chooseIdea(dd.plan, dd.plan.live, to); }); break; }
        case 1: { const auto st = styles(); const int si = (int) std::lround(knobPlain(0)); if (si >= (int) st.size()) return;
                  const auto ids = ideasOfStyle(st[(size_t) si]); if (ids.empty()) return; const int to = ids[(size_t) juce::jlimit(0, (int) ids.size() - 1, iv)];
                  edit("Live idea", [to] (Doc& dd) { chooseIdea(dd.plan, dd.plan.live, to); }); break; }
        case 2: { const int sec = iv <= 0 ? -1 : std::min(iv - 1, (int) d.plan.sections.size() - 1); liveChoice.store(sec); edit("Live follows", [sec] (Doc& dd) { dd.plan.liveFollow = sec; }); break; }
        case 3: edit("Orchestra colour", [iv] (Doc& dd) { dd.plan.colour = (Colour) juce::jlimit(0, (int) Colour::Count - 1, iv); }); break;
        case 4: { const int i = juce::jlimit(0, (int) ensembles().size() - 1, iv); if (i == d.plan.ensemble) return;
                  edit(juce::String("Ensemble: ") + ensembles()[(size_t) i].name, [i] (Doc& dd) { applyEnsemble(dd.plan, i); }); break; }
        case 5: edit("Bass octave", [iv] (Doc& dd) { dd.plan.bassOct = juce::jlimit(-2, 2, iv); }); break;
        case 6: edit("Melody octave", [iv] (Doc& dd) { dd.plan.melOct = juce::jlimit(-2, 2, iv); }); break;
        case 7: edit("Split", [iv] (Doc& dd) { dd.plan.splitLive = juce::jlimit(36, 96, iv); dd.song.splitAt = dd.plan.splitLive; }); break;
        case 8: knobDynamics = juce::jlimit(0, 127, iv); knobWheel.store(knobDynamics); break;
        case 9: edit("Humanize", [v] (Doc& dd) { dd.plan.humanize = juce::jlimit(0.0f, 1.0f, v / 100.0f); }); break;
        case 10: edit("Timing", [iv] (Doc& dd) { dd.plan.timingMs = juce::jlimit(-100, 100, iv); }); break;
        case 11: edit("Build", [v] (Doc& dd) { dd.plan.liveBuild = juce::jlimit(0.0f, 1.0f, v / 100.0f); }); break;
        case 12: edit("Live timing", [iv] (Doc& dd) { dd.plan.liveTiming = juce::jlimit(0, 1, iv); }); break;
        case 13: edit("Phrases", [iv] (Doc& dd) { dd.plan.phrases = iv != 0; }); break;
        case 14: edit("Fills", [iv] (Doc& dd) { dd.plan.fills = iv != 0; }); break;
        case 15: edit("Legato written early", [iv] (Doc& dd) { dd.plan.earlyLegato = iv <= 0 ? 0.0 : iv == 1 ? 0.25 : 0.5; }); break;
        case 16: edit("Swing", [v] (Doc& dd) { dd.plan.tweaks[dd.plan.live.idea].swing = juce::jlimit(0.0f, 1.0f, v / 100.0f); }); break;
        default: break;
    }
}
bool BatutaProcessor::knobShapesSong(int k) { return (k >= 0 && k <= 7) || (k >= 12 && k <= 15); }
void BatutaProcessor::syncKnobs() {
    for (int k = 0; k < (int) knobs.size(); ++k) {
        auto& kb = knobs[(size_t) k];
        if (kb.p == nullptr) continue;
        const float now = kb.p->getValue();
        if (kb.last >= 0 && std::abs(now - kb.last) > 1e-5f && k == 7) {   // 1.16: the split isn't a knob for controllers: a keyboard's 8th knob (Komplete Kontrol) moved it by accident
            kb.last = now; logText("A controller tried to move the split: kept it at " + juce::String(d.plan.splitLive));
        }
        else if (kb.last >= 0 && std::abs(now - kb.last) > 1e-5f) {   // Logic set it: a Smart Control, a controller, or automation
            kb.last = now;
            const float plain = kb.p->convertFrom0to1(now);
            const bool blocked = knobShapesSong(k) && hostPlaying();   // 1.4.10: never while Logic plays (that's automation)
            if (!blocked) knobApply(k, plain);
            ++hostKnobCount;
            logText((blocked ? "The DAW tried to change " : "The DAW changed ") + kb.p->getName(40) + " to " + kb.p->getText(now, 60));
            hostKnobText = juce::String(blocked ? juce::String("The DAW tried to change Batuta's ") : juce::String("The DAW changed Batuta's ")) + kb.p->getName(40) + juce::String(" to ")
                         + kb.p->getText(now, 60) + (blocked ? juce::String(" while playing: kept yours. If Batuta's track has automation in your DAW, delete it.")
                                                         : juce::String(" (a knob, automation or a controller). Cmd+Z to undo."));
        }
        // the document's value (changed in the window, by undo, or by the knob just now): the knob shows it.
        // 1.4.10: without telling Logic it was "moved" (that's what Logic records as automation and plays back)
        const float want = kb.p->convertTo0to1(juce::jlimit(kb.p->getNormalisableRange().start, kb.p->getNormalisableRange().end, knobPlain(k)));
        if (std::abs(want - kb.p->getValue()) > 1e-5f) { kb.p->setValue(want); knobsMoved = true; }
        kb.last = kb.p->getValue();
    }
    knobsMoved = false;   // Logic reads the values when it shows them; no "moved" message, so nothing to record
}

// 1.4.11: "Save a report": everything needed to see what went wrong, in one text file
juce::String BatutaProcessor::report() {
    juce::String r;
    auto line = [&r] (const juce::String& t) { r << t << "\n"; };
    const uint64_t now = batuta::nowNs();
    auto ago = [now] (uint64_t t) { return juce::String((double) (int64_t) (now - t) / 1.0e9, 3) + " s ago"; };
    line("BATUTA REPORT");
    line("(1.9.7: the keys you played and the song are at the end: Batuta's maker can replay them note for note)");
    {   // 1.9.2: recording timing: each click Batuta made and each key it recorded, against the beat
        line("Echoes stopped inside Batuta: " + juce::String(hostRack.echoesDropped.load()));
        line("RECORDING TIMING (takes moved earlier by " + juce::String(d.plan.recEarlyMs) + " ms; late takes on the beat: " + juce::String(d.plan.recAutoAlign ? "on" : "off") + ")");
        const uint32_t nn = tdbgN.load(); const uint32_t from = nn > tdbg.size() ? nn - (uint32_t) tdbg.size() : 0;
        for (uint32_t i = from; i < nn; ++i) {
            const auto& t = tdbg[i % tdbg.size()];
            const double off = t.beat - std::floor(t.beat + 0.5);
            line(juce::String(t.kind == 1 ? "  click " : "  key   ") + "beat " + juce::String(t.beat, 3) + " (" + (off >= 0 ? "+" : "") + juce::String(off, 3) + " from the beat), block at beat " + juce::String(t.blockBeat, 3)
                 + ", sample " + juce::String(t.sample) + " of " + juce::String(t.n) + (t.prev ? ", Batuta playing" : ", the DAW playing") + ", " + ago(t.ns));
        }
        line("");
    }
    line(juce::String("Batuta ") + BATUTA_VERSION + ", " + juce::Time::getCurrentTime().toString(true, true, true, true));
    line("Host: " + juce::String(juce::PluginHostType().getHostDescription()) + ", " + juce::SystemStats::getOperatingSystemName() + ", sample rate " + juce::String(getSampleRate()) + ", block " + juce::String(getBlockSize()));
    line("The DAW playing: " + juce::String(hostPlaying() ? "yes" : "no") + ", Batuta's playback: " + juce::String(previewing() ? "yes" : "no") + ", live: " + juce::String(liveOn.load() ? "on" : "off")
         + ", live follows " + juce::String(liveChoice.load()) + " (-2 cursor, -1 LIVE), follows the song while the DAW plays: " + juce::String(d.plan.liveFollowsSong ? "yes" : "no")
         + ", keyboard: " + juce::String(d.plan.liveTarget) + ", split " + juce::String(d.plan.splitLive));
    line("Shared channel: " + juce::String(shared != nullptr ? "open" : "NOT OPEN") + (shared != nullptr ? ", Batuta instances " + juce::String(shared->batutaInstances.load()) + ", last key heard on Batuta's track " + (shared->anyKeyNs.load() ? ago(shared->anyKeyNs.load()) : juce::String("never")) : juce::String()));
    line("");
    line("ORCHESTRA");
    { juce::String on; for (int p = 0; p < kParts; ++p) if (!d.plan.partOn[(size_t) p]) on << part(p).name << ", ";
      line("Ensemble " + juce::String(d.plan.ensemble >= 0 && d.plan.ensemble < (int) ensembles().size() ? ensembles()[(size_t) d.plan.ensemble].name : "your own") + ", colour " + colourName(d.plan.colour) + ", OFF: " + (on.isEmpty() ? juce::String("none") : on)); }
    line("");
    line("SECTIONS");
    for (size_t si = 0; si < d.plan.sections.size(); ++si) {
        const auto& sec = d.plan.sections[si];
        auto nm = [this] (int i) { return i >= 0 && i < ideaCount(d.plan) ? juce::String::fromUTF8(ideaAt(d.plan, i).name.c_str()) + " #" + juce::String(i) : juce::String("-"); };
        line(juce::String((int) si + 1) + ". " + juce::String::fromUTF8(sec.name.c_str()) + ", bars " + juce::String(sec.startBar + 1) + "-" + juce::String(sec.endBar) + ": idea " + nm(sec.idea) + ", lead " + nm(sec.lead) + ", percussion " + nm(sec.perc)
             + (sec.percKept ? ", percussion kept" : ""));
    }
    for (auto& [bar, idea] : d.plan.barIdea) line("bar " + juce::String(bar + 1) + " has its own idea #" + juce::String(idea) + " " + (idea >= 0 && idea < ideaCount(d.plan) ? juce::String::fromUTF8(ideaAt(d.plan, idea).name.c_str()) : juce::String()));
    line("");
    line("OUTPUTS (number, track, map, inside Batuta)");
    for (int o = 0; o < std::min(outputCount(d), batuta::kDupBase); ++o) {
        const auto& x = outputAt(d, o);
        line(juce::String(o + 1) + "  " + juce::String::fromUTF8(x.track.c_str()) + "  map " + juce::String(x.mapId) + (x.mute ? "  MUTED" : "") + (x.solo ? "  SOLO" : "")
             + "  " + (hostRack.has(o) ? hostRack.name(o) : juce::String("nothing loaded")));
    }
    for (int c = 0; c < kDupTracks; ++c) if (d.dupOf[(size_t) c] >= 0) line("second track " + juce::String(c + 1) + " for output " + juce::String(d.dupOf[(size_t) c] + 1) + (dupLive[(size_t) c] ? " (playing: " + hostRack.name(batuta::kDupBase + c) + ")" : " (nothing loaded)"));
    line("");
    line("WHAT HAPPENED (newest last)");
    std::vector<std::pair<uint64_t, juce::String>> all = textLog;
    const uint32_t w = evWrite.load();
    const uint32_t n = std::min<uint32_t>(w, (uint32_t) evLog.size());
    for (uint32_t i = w - n; i != w; ++i) {
        const auto e = evLog[i % evLog.size()];
        juce::String t;
        switch (e.kind) {
            case evKeyOn: t = "key " + juce::MidiMessage::getMidiNoteName(e.a, true, true, 3) + " down (vel " + juce::String(e.b) + ", ch " + juce::String(e.c) + ") on Batuta's track"; break;
            case evKeyOff: t = "key " + juce::MidiMessage::getMidiNoteName(e.a, true, true, 3) + " up on Batuta's track"; break;
            case evLinkKeyOn: t = "key " + juce::MidiMessage::getMidiNoteName(e.a, true, true, 3) + " down (vel " + juce::String(e.b) + ") from an armed track's Link"; break;
            case evLinkKeyOff: t = "key " + juce::MidiMessage::getMidiNoteName(e.a, true, true, 3) + " up from an armed track's Link"; break;
            case evDupDropped: t = "key " + juce::MidiMessage::getMidiNoteName(e.a, true, true, 3) + (e.b ? " down" : " up") + " arrived twice: the second ignored"; break;
            case evAllOff: t = juce::String("all notes off ") + (e.a == 1 ? "on Batuta's track" : "from a Link"); break;
            case evPlay: t = juce::String("Your DAW: ") + (e.a ? "RECORD" : "PLAY"); break;
            case evStop: t = "Your DAW: STOP"; break;
            case evLiveOuts: t = "live: " + juce::String(e.a) + " outputs playing, " + juce::String(e.b) + " keys held, section " + juce::String(e.c + 1); break;
            default: continue;
        }
        all.push_back({e.ns, t});
    }
    std::stable_sort(all.begin(), all.end(), [] (auto& x, auto& y) { return x.first < y.first; });
    if (all.size() > 1500) all.erase(all.begin(), all.end() - 1500);
    for (auto& [t, s] : all) line(ago(t) + "  " + s);
    line("");
    line("UNDO HISTORY (newest last)");
    for (auto& u : undoStack) line("  " + u.name);
    line("");
    line("INSTRUMENTS INSIDE BATUTA (output: plug-in, what it shows)");   // 1.58
    for (int o = 0; o < std::min(outputCount(d), HostRack::kSlots); ++o) if (hostRack.loaded(o)) line("  " + juce::String(o + 1) + ": " + hostRack.name(o) + "  " + hostRack.patchText(o).replaceCharacters("\r\n", "  ").substring(0, 160));
    line("");
    line("THE DOCUMENT");
    if (auto x = state::docToXml(d)) {
        auto* mapsXml = x->createNewChildElement("YourMaps");   // 1.58: your articulation maps too, so a replay plays your key switches exactly
        for (auto& m : allMaps) {
            bool used = false; for (int oi = 0; oi < outputCount(d); ++oi) used |= outputAt(d, oi).mapId == m.id;
            if ((m.mine || m.id.rfind("auto-", 0) == 0) && used) mapsXml->addChildElement(state::mapToXml(m).release());
        }
        r << x->toString();
    }
    {   // 1.9.7: the keys, to replay: seconds before the report, status, data 1, data 2, the beat, Logic / Batuta playing
        r << "\nREPLAY live " << (liveOn.load() ? 1 : 0) << " follows " << liveChoice.load() << " cursor " << juce::String(cursorNow.load(), 3) << " line " << liveLine.load() << "\n";
        const uint32_t nn = keyLogN.load(); const uint32_t from = nn > keyLog.size() ? nn - (uint32_t) keyLog.size() : 0;
        for (uint32_t i = from; i < nn; ++i) {
            const auto& k = keyLog[i % keyLog.size()];
            if (k.ns == 0 || now - k.ns > (uint64_t) 300 * 1000000000ull) continue;   // the last five minutes
            r << "KEY " << juce::String((double) (int64_t) (now - k.ns) / 1.0e9, 4) << " " << (int) k.st << " " << (int) k.d1 << " " << (int) k.d2 << " " << juce::String(k.beat, 3) << " " << (k.hostPlaying ? 1 : 0) << (k.batutaPlaying ? 1 : 0) << " " << juce::String(k.sec, 4) << "\n";
        }
        r << "END\n";
    }
    return r;
}
void BatutaProcessor::refreshSecondTracks() {
    if (shared != nullptr) {   // 1.4.10: which second tracks are there (their Link played in the last 5 s)
        bool moved = false; const uint64_t now = batuta::nowNs();
        for (int c = 0; c < kDupTracks; ++c) {
            const uint64_t t = shared->linkAliveNs[batuta::kDupBase + c].load(std::memory_order_relaxed);
            // 1.71.2: a second track plays inside Batuta (its instrument loaded), or (older projects) through its Link
            const bool here = d.dupOf[(size_t) c] >= 0 && (hostRack.has(batuta::kDupBase + c) || (t != 0 && now - t < 5000000000ull));
            if (here != dupLive[(size_t) c]) { dupLive[(size_t) c] = here; moved = true; logText("second track " + juce::String(c + 1) + (here ? " playing" : " stopped playing")); }
        }
        if (moved) changed();
    }
}
// 1.71.2: a second track inside Batuta: the same instrument and patch as its output, on the second track's own slot
int BatutaProcessor::makeSecondTrack(int o, juce::String& message) {
    if (o < 0 || o >= kParts) { message = "Only the orchestra's own instruments have a second track."; return -1; }
    const juce::String nm = juce::String::fromUTF8(outputAt(d, o).track.c_str());
    int c = secondTrackOf(o);
    if (c < 0) { for (int k = 0; k < kDupTracks && c < 0; ++k) if (d.dupOf[(size_t) k] < 0) c = k; }
    if (c < 0) { message = "There are already 8 second tracks (the most): remove one in Backstage first."; return -1; }
    if (d.dupOf[(size_t) c] != o) edit("Second track", [c, o] (Doc& dd) { dd.dupOf[(size_t) c] = o; });
    if (hostRack.has(batuta::kDupBase + c)) { message = nm + " 2 is there already."; return c; }
    if (hostRack.clone(o, batuta::kDupBase + c, [this] (bool ok, const juce::String&) { if (ok) { hostRack.markShared(shared); changed(); } })) {
        message = nm + U8(" 2: the same instrument and patch as ") + nm + U8(". It plays the tune where ") + nm + U8(" also plays the rhythm; ")
                + nm + U8(" keeps the rhythm. Backstage \xe2\x80\xba ") + nm + U8(" \xe2\x80\xba Playing shows it.");
    } else message = nm + U8(" 2 is made, but ") + nm + U8(" has no instrument loaded to copy: load one for it in Backstage, then Backstage \xe2\x80\xba ")
                + nm + U8(" \xe2\x80\xba Playing \xe2\x80\xba Second track \xe2\x80\xba Load it.");
    return c;
}
void BatutaProcessor::removeSecondTrack(int c) {
    if (c < 0 || c >= kDupTracks) return;
    hostRack.remove(batuta::kDupBase + c);
    edit("Remove second track", [c] (Doc& dd) { dd.dupOf[(size_t) c] = -1; });
}
// a copy of a track asks to be a second track (its output's lead)
void BatutaProcessor::acceptSecondTracks() {
    if (shared == nullptr) return;
    for (int c = 0; c < kDupTracks; ++c) {
        const int cl = shared->dupClaim[c].exchange(0);
        if (cl <= 0) continue;
        const int o = cl - 1;
        if (o >= kParts || d.dupOf[(size_t) c] >= 0) continue;
        edit("Second track", [c, o] (Doc& dd) { dd.dupOf[(size_t) c] = o; });
        dupMade.store(c + 1);
    }
}
// 1.2: the cursor for live playing; moving it after PLAY IT: live follows the section you stand on again
void BatutaProcessor::pollCursor() {
    if (std::abs(cursorBeat - cursorSeen) > 1e-6) {
        // 1.9.2: moving the cursor no longer takes you off the idea you chose with PLAY IT (it switched to the section there)
        cursorSeen = cursorBeat;
    }
    cursorNow.store(cursorBeat);
}
void BatutaProcessor::timerCallback() {
    if (recOn) {   // 1.69.15: Batuta's own copy, three seconds after the last change; the offer, once, two seconds in
        if (recFails->load() > 0 && editSerial == recSerial && juce::Time::getMillisecondCounter() - recRetryMs > 10000) {   // 1.84.1: the last copy failed: again, every 10 s
            recRetryMs = juce::Time::getMillisecondCounter(); recSerial = editSerial + 1;
        }
        if (recFails->load() >= 3 && !recWarned) { recWarned = true; recWarn = true; }
        if (recFails->load() == 0) recWarned = false;
        if (editSerial != recSerial && juce::Time::getMillisecondCounter() - lastEditMs > 3000) saveRecovery(false);
        if (!recChecked && juce::Time::getMillisecondCounter() - bornMs > 2000) { recChecked = true; checkRecovery(); }
    }
    if (shared != nullptr) shared->batutaAliveNs.store(batuta::nowNs(), std::memory_order_relaxed);   // 1.4: alive even while Logic doesn't run its track
    sdl::batutaHeartbeat();   // 1.46: Synthfonia follows only a Batuta that is open (not an old song file)
    syncKnobs();
    {   // 1.86: the copy for DAWs that save from another thread: 2 s after the last change (not on a clock: asking big
        // instruments for their patch can take a moment, so never while nothing changed)
        const auto nowMs = juce::Time::getMillisecondCounter();
        {   // 1.86.2: when the instruments may have changed
            bool win = false; for (int o = 0; o < HostRack::kSlots; ++o) win |= hostRack.windowOpen(o);
            const int cnt = hostRack.count();
            if (cnt != rackSeenCount || (rackSeenWindow && !win)) rackDirty = true;
            rackSeenCount = cnt; rackSeenWindow = win;
        }
        if ((editSerial != stateCacheSerial && nowMs - lastEditMs > 2000) || stateCacheMs == 0 || (rackDirty && nowMs - stateCacheMs > 5000)) refreshStateCache();
    }
    refreshSecondTracks();   // 1.71.2: no more second tracks claimed by a Batuta Link
    hostRack.markShared(shared);   // 1.5: the Links of outputs played inside Batuta stay quiet
    {   // 1.65: the DAW stopped after a pass with tempo changes: the song takes them (Sections shows them, Batuta plays them)
        const bool hp = hostPlaying();
        if (hostWasPlayingM && !hp && !learningTempo.load()) adoptHeardTempo();
        hostWasPlayingM = hp;
    }
    for (int c = 0; c < kDupTracks; ++c) {   // 1.71.2: a second track comes out where its instrument does, as loud
        const int o = d.dupOf[(size_t) c]; if (o < 0 || o >= outputCount(d)) continue;
        const auto& x = outputAt(d, o); const ArtMap* mp = map(x.mapId);
        hostRack.setMix(batuta::kDupBase + c, x.mix); hostRack.setTrimDb(batuta::kDupBase + c, 30.0f * (x.calSet ? x.trim : mp ? mp->trim : 0.0f));
    }
    for (int o = 0; o < std::min(outputCount(d), HostRack::kSlots); ++o) {
        hostRack.setMix(o, outputAt(d, o).mix);
        // 1.62: "louder or softer than the rest" (Backstage), on the sound of an instrument inside Batuta: -30..+30 is -9..+9 dB
        const auto& x = outputAt(d, o); const ArtMap* mp = map(x.mapId);
        hostRack.setTrimDb(o, 30.0f * (x.calSet ? x.trim : mp ? mp->trim : 0.0f));
    }
    if (++patchTick >= 30) { patchTick = 0; checkHostedMaps(); }   // about every second and a half
    if (++shareTick >= 20) { shareTick = 0; writeShared(); }         // 1.27: about every second, when something changed (Synthfonía follows)
    if (previewing()) transBpm.store(bpmAt(d.song, previewBeat()), std::memory_order_relaxed);   // 1.27: the tempo where Batuta plays on its own
    {   // 1.4.11: for the report: when each output's Link starts or stops playing
        for (int o = 0; o < std::min(outputCount(d), batuta::kDupBase); ++o) {
            const bool a = linkAlive(o);
            if (a != linkWas[(size_t) o]) { linkWas[(size_t) o] = a; logText("output " + juce::String(o + 1) + " " + juce::String::fromUTF8(outputAt(d, o).track.c_str()) + (a ? ": its Link plays" : ": its Link went silent (the DAW paused or removed it)")); }
        }
    }
    followHostTimeline();
    followTake();
    if (liveChoice.load() != d.plan.liveFollow) d.plan.liveFollow = liveChoice.load();   // you switched with your keyboard
    pollCursor();
    pollAvailability();
    if (!auditionOn && loopOn && loopTo > loopFrom && previewing() && !hostPlaying() && previewBeat() >= loopTo) startPreview(loopFrom);
    if (auditionOn) {
        if (!previewing() || hostPlaying()) { auditionOn = false; publish(); }
        else if (previewBeat() >= auditionTo) { if (auditionLoop) startPreview(auditionFrom); else stopAudition(); }
    }
    if (shared != nullptr && shared->lengthBeats == 0 && shared->batutaInstances.load() > 0) publish();   // another Batuta was removed
    if (testUntilNs != 0 && batuta::nowNs() > testUntilNs) { testUntilNs = 0; stopPreview(); publish(); }
}

bool BatutaProcessor::linkAlive(int o) const {
    if (hostRack.loaded(o)) return true;   // 1.5: played inside Batuta: it sounds, no Link needed
    if (shared == nullptr) return false;
    const uint64_t t = shared->linkAliveNs[o].load(std::memory_order_relaxed);
    return t != 0 && batuta::nowNs() - t < 1500000000ull;
}
std::vector<int> BatutaProcessor::sleepingLinks() {
    std::vector<int> v;
    for (int o = 0; o < kParts; ++o) {
        if (linkAlive(o)) { seenLink[(size_t) o] = true; continue; }
        if (liveNow[(size_t) o].count > 0) v.push_back(o);
    }
    // only when you use Links at all (some are running): then an output with notes and no Link is a sleeping track
    bool any = false; for (int o = 0; o < kParts; ++o) any |= linkAlive(o);
    if (!any) v.clear();
    return v;
}
int BatutaProcessor::linkedCount() const { int n = 0; for (int o = 0; o < std::min(outputCount(d), batuta::kDupBase); ++o) n += linkAlive(o) ? 1 : 0; return n; }
// 1.4: what can sound. An output a Batuta Link has played (now, or ever in this project) sounds; once you use Links at
// all, the others don't, and the lines meant for them go to instruments that do. No Links yet: everything counts.
void BatutaProcessor::pollAvailability() {
    if (shared == nullptr || auditionOn) return;
    const int n = std::min(outputCount(d), batuta::kDupBase);
    bool anyEver = false, newly = false;
    const bool app = wrapperType == wrapperType_Standalone;
    for (int o = 0; o < n; ++o) {
        Output& x = outputAt(d, o);
        // 1.15: an instrument inside Batuta taken away (or never there, in the app): that output doesn't sound any more, so
        // its notes go to one that does (a Small section with nothing loaded: the ensemble plays it)
        const bool hostedNow = hostRack.has(o);
        if (o < (int) wasHosted.size() && wasHosted[(size_t) o] && !hostedNow && !linkAlive(o)) x.linkedEver = false;
        if (o < (int) wasHosted.size()) wasHosted[(size_t) o] = hostedNow;
        if (app) { x.linkedEver = hostedNow; anyEver |= hostedNow; continue; }
        if (linkAlive(o) && !x.linkedEver) { x.linkedEver = true; newly = true; }
        anyEver |= x.linkedEver;
    }
    std::vector<char> now;
    if (anyEver) { now.resize((size_t) outputCount(d), 0); for (int o = 0; o < n; ++o) now[(size_t) o] = outputAt(d, o).linkedEver ? 1 : 0; }
    if (now != d.avail) { d.avail = now; changed(); }
    juce::ignoreUnused(newly);
}
void BatutaProcessor::forgetLinks() {   // start again: every output counts until Links play
    for (int o = 0; o < outputCount(d); ++o) outputAt(d, o).linkedEver = false;
    d.avail.clear();
    changed();
}
juce::String BatutaProcessor::linkTrackName(int o) const {
    if (shared == nullptr || !linkAlive(o)) return {};
    char buf[49] = {}; std::memcpy(buf, shared->linkTrackNames[o], 48);
    return juce::String::fromUTF8(buf);
}

// ---------------------------------------------------------------- files
bool BatutaProcessor::openFile(const juce::File& f, juce::String& message) {
    auto r = readMidi(f.getFullPathName().toStdString());
    if (!r.ok) { message = juce::String(r.error); return false; }
    auto title = f.getFileNameWithoutExtension();
    title = title.replace(" - for Batuta", "");
    Song s = songFromMidi(r, title.toStdString());
    startFreshSong();
    edit("Open " + f.getFileName(), [&] (Doc& doc) {
        doc.song = s;
        doc.plan.sections = proposeSections(doc.song);
        // 1.2: clean, like a new file: the sections found, your notes as they are (Piano 1), nothing chosen yet,
        // no expression drawn; you choose, section by section, a full ensemble or a rhythm + lead (+ flourish)
        int asIs = 0; for (int i = 0; i < ideaCount(doc.plan); ++i) if (ideaAt(doc.plan, i).name == "As it is (piano)") { asIs = i; break; }
        for (auto& sec : doc.plan.sections) { sec.idea = asIs; sec.lead = sec.perc = sec.flourish = -1; }
        doc.plan.barIdea.clear();
        doc.expr.master.assign((size_t) std::max(2, (int) std::ceil(doc.song.length() * doc.expr.pointsPerBeat) + 1), 0.55f);
        for (auto& p : doc.expr.parts) p.own.clear();
        doc.expr.fit(doc.song.length());
        doc.transposed = 0;
    });
    juce::String keys;
    for (auto& k : d.song.keys) keys << (keys.isEmpty() ? "" : ", ") << juce::String::fromUTF8(keyText(k.tonic, k.mode).c_str());
    message = "Opened " + title + ": " + juce::String(d.song.bars) + " bars, " + juce::String((int) d.song.lines.size()) + " lines, " + keys
              + (d.song.fromMarkers ? " (from Sonotation)" : "") + juce::String(". Nothing orchestrated yet: Piano 1 plays it as written. Choose an idea for each section (Sections or Ideas).");
    return true;
}
bool BatutaProcessor::importFile(const juce::File& f, double at, juce::String& message) {
    auto r = readMidi(f.getFullPathName().toStdString());
    if (!r.ok) { message = juce::String(r.error); return false; }
    std::vector<std::string> said;
    edit("Import " + f.getFileName(), [&] (Doc& doc) { said = importIntoSong(doc.song, r, std::max(0.0, at)); analyse(doc.song); doc.expr.fit(doc.song.length()); });
    juce::String what; for (auto& x : said) what << (what.isEmpty() ? "" : "; ") << juce::String::fromUTF8(x.c_str());
    message = "Added " + f.getFileNameWithoutExtension() + " at bar " + juce::String(d.song.barAt(at + 1e-6) + 1) + (what.isNotEmpty() ? ". " + what : juce::String()) + ". Cmd+Z to undo.";
    return true;
}
void BatutaProcessor::loadTestSong() { loadDemo(0); }
void BatutaProcessor::openOnShowcase(bt::Doc& d) {
    const auto& v = bt::builtInIdeas();
    for (size_t i = 0; i < v.size(); ++i) if (v[i].name == "Tides of the key") { d.plan.live.idea = (int) i; break; }
    if (d.plan.switchKeys != 24) d.plan.fxKeys = 24;   // 1.68: effects on the lowest octave (C0-B0), ready to play
}
void BatutaProcessor::startFreshSong() {
    savedSong = juce::File(); savedStamp = 0;   // the song open before keeps its file: the first Save of this one asks for a name
    recId = juce::Uuid().toString();            // and its own safety copies
}
void BatutaProcessor::newSong(const std::string& title, bool showcase) {
    timelineWarned = false; startFreshSong();
    const double bpm = hostTempoAny.load() > 10 ? hostTempoAny.load() : hostTempo.load() > 0 ? hostTempo.load() : 120.0;
    const int num = hostNum.load() > 0 ? hostNum.load() : 4, den = hostDen.load() > 0 ? hostDen.load() : 4;
    edit("New song", [=] (Doc& doc) { const auto o = doc.outputs; const auto ex = doc.extra; const auto fk = doc.freeKind; doc = emptyDoc(title, bpm, num, den, 32); doc.outputs = o; doc.extra = ex; doc.freeKind = fk; if (showcase) openOnShowcase(doc); });
}
void BatutaProcessor::loadDemo(int which) { timelineWarned = false; startFreshSong(); edit("Demo song", [which] (Doc& doc) { const auto o = doc.outputs; const auto ex = doc.extra; const auto fk = doc.freeKind; doc = demoDoc(which); doc.outputs = o; doc.extra = ex; doc.freeKind = fk; doc.song.keepTimeline = true; }); }

// 1.71.2: a second track playing inside Batuta goes into the MIDI right after its instrument ("Violin I 2")
void BatutaProcessor::addSecondTrack(int o, std::vector<int>& outs, std::vector<OutputScore>& sc) const {
    const int c = secondTrackOf(o);
    if (c < 0 || !dupLive[(size_t) c] || scores[(size_t) (batuta::kDupBase + c)].events.empty()) return;
    outs.push_back(-c - 1); sc.push_back(scores[(size_t) (batuta::kDupBase + c)]);
}
juce::File BatutaProcessor::exportMidi(const juce::File& where, int only, double from, double to) const {
    std::vector<int> outs; std::vector<OutputScore> sc;
    for (int o : outputOrder(d)) {   // 1.4: every output, in Batuta's order
        if (o >= batuta::kDupBase) continue;
        if (only >= 0 && o != only) continue;
        if (scores[(size_t) o].events.empty()) continue;
        outs.push_back(o); sc.push_back(scores[(size_t) o]);
        addSecondTrack(o, outs, sc);   // 1.71.2: right after its instrument
    }
    const auto bytes = writeOutputsMidi(d, outs, sc, from, to);
    if (!where.replaceWithData(bytes.data(), bytes.size())) return {};   // 1.84.1: no file: the caller says so (and doesn't drag an old one)
    return where;
}
juce::File BatutaProcessor::exportMidiPick(const juce::File& where, const std::array<bool, batuta::kDupBase>& pick) const {
    std::vector<int> outs; std::vector<OutputScore> sc;
    for (int o : outputOrder(d)) {   // 1.71.2: every output ticked (versions and extra percussion too), in Batuta's order
        if (o >= batuta::kDupBase || !pick[(size_t) o] || scores[(size_t) o].events.empty()) continue;
        outs.push_back(o); sc.push_back(scores[(size_t) o]);
        addSecondTrack(o, outs, sc);   // 1.71.2: right after its instrument
    }
    const auto bytes = writeOutputsMidi(d, outs, sc, 0, -1);
    if (!where.replaceWithData(bytes.data(), bytes.size())) return {};   // 1.84.1
    return where;
}
int BatutaProcessor::exportEach(const juce::File& folder, double from, double to) const {
    folder.createDirectory();
    int n = 0;
    for (int o : outputOrder(d)) {
        if (o >= batuta::kDupBase || scores[(size_t) o].events.empty()) continue;
        if (exportMidi(folder.getChildFile(juce::File::createLegalFileName(juce::String::fromUTF8(templateTrackName(d, o).c_str())) + ".mid"), o, from, to) != juce::File()) ++n;   // 1.84.1: only files written
    }
    return n;
}

// ---------------------------------------------------------------- 1.4.6: output templates (your libraries, set up once)
juce::File BatutaProcessor::templatesFolder() const {
    return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Output Templates");
}
bool BatutaProcessor::saveOutputTemplate(const juce::String& name, juce::String& message) {
    juce::XmlElement x("BatutaOutputs");
    x.setAttribute("name", name); x.setAttribute("version", "1.4.6");
    x.setAttribute("free", juce::String(d.freeKind[0]) + "," + juce::String(d.freeKind[1]));
    state::outputsToXml(d, *x.createNewChildElement("Outputs"));
    auto* mx = x.createNewChildElement("YourMaps");
    for (auto& m : allMaps) {
        bool used = false; for (int oi = 0; oi < outputCount(d); ++oi) used |= outputAt(d, oi).mapId == m.id;
        if (m.mine && used) mx->addChildElement(state::mapToXml(m).release());
    }
    if (hostRack.count() > 0) x.addChildElement(hostRack.toXml().release());   // 1.11: the instruments inside Batuta too: the template loads them
    templatesFolder().createDirectory();
    const auto f = templatesFolder().getChildFile(juce::File::createLegalFileName(name) + ".batutaoutputs");
    if (!x.writeTo(f)) { message = "Batuta couldn't write the template (Music > Batuta > Output Templates)."; return false; }
    message = "Saved the output template " + name + ": in any song, Backstage \xe2\x80\xba \xc2\xb7\xc2\xb7\xc2\xb7 \xe2\x80\xba Load an output template.";
    return true;
}
juce::Array<juce::File> BatutaProcessor::outputTemplates() const {
    auto v = templatesFolder().findChildFiles(juce::File::findFiles, false, "*.batutaoutputs");
    v.sort();
    return v;
}
bool BatutaProcessor::loadOutputTemplate(const juce::File& f, juce::String& message) {
    auto x = juce::XmlDocument::parse(f);
    if (x == nullptr || !x->hasTagName("BatutaOutputs")) { message = "That isn't a Batuta output template."; return false; }
    if (auto* mx = x->getChildByName("YourMaps"))   // its maps come with it, as this project's own copies
        for (auto* m : mx->getChildIterator()) {
            ArtMap am = state::mapFromXml(*m); am.mine = true; am.builtIn = false;
            bool found = false; for (auto& q : docMaps) if (q.id == am.id) { q = am; found = true; }
            if (!found) docMaps.push_back(am);
        }
    reloadMaps();
    auto* ox = x->getChildByName("Outputs");
    if (ox == nullptr) { message = "That template has no outputs."; return false; }
    const auto fr = x->getStringAttribute("free", "");
    edit("Output template " + x->getStringAttribute("name", f.getFileNameWithoutExtension()), [ox, fr] (Doc& dd) {
        state::outputsFromXml(*ox, dd);
        for (int oi = 0; oi < outputCount(dd); ++oi) outputAt(dd, oi).linkedEver = false;   // which tracks have Links is this project's own
        dd.avail.clear();
        if (fr.isNotEmpty()) { auto v = state::splitNums(fr); for (size_t i = 0; i < 2 && i < v.size(); ++i) dd.freeKind[i] = juce::jlimit(0, (int) freeChoices().size() - 1, (int) v[i]); }
    });
    message = "Your outputs now follow the template " + x->getStringAttribute("name", f.getFileNameWithoutExtension()) + ". Cmd+Z to undo.";
    if (auto* hx = x->getChildByName("Hosted")) {   // 1.11: and its instruments open inside Batuta, with their patches
        hostRack.fromXml(hx, d.outRemap);   // 1.69.4: an older template: the outputs' new numbers
        for (int o = 0; o < HostRack::kSlots; ++o) if (hostRack.has(o)) { patchSeen[(size_t) o].clear(); patchFresh[(size_t) o] = false; autoArtSet[(size_t) o] = false; }
        int n = 0; for (int o = 0; o < HostRack::kSlots; ++o) n += hostRack.has(o);
        message << " Its " << n << (n == 1 ? " instrument opens" : " instruments open") << " inside Batuta.";
    }
    return true;
}

// ---------------------------------------------------------------- maps
juce::File BatutaProcessor::mapsFolder() const {
    return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Articulation Maps");
}
void BatutaProcessor::reloadMaps() {
    allMaps = presetMaps();
    std::set<std::string> ids;
    for (auto& m : allMaps) ids.insert(m.id);
    // 1.4.6: this project's own copies first: a map you change in another song (the same file in Music > Batuta)
    // doesn't change this one
    for (auto& m : docMaps) if (!ids.count(m.id)) { allMaps.push_back(m); ids.insert(m.id); }
    for (auto& f : mapsFolder().findChildFiles(juce::File::findFiles, false, "*.batutamap")) {
        if (auto x = juce::XmlDocument::parse(f)) {
            ArtMap m = state::mapFromXml(*x);
            if (m.id.empty() || ids.count(m.id)) continue;
            m.mine = true; m.builtIn = false; ids.insert(m.id); allMaps.push_back(m);
        }
    }
    for (auto& m : docMaps) if (!ids.count(m.id)) { allMaps.push_back(m); ids.insert(m.id); }
}
int BatutaProcessor::mapSharers(int o) const {
    if (o < 0 || o >= outputCount(d)) return 0;
    int n = 0; for (int q = 0; q < outputCount(d); ++q) n += q != o && outputAt(d, q).mapId == outputAt(d, o).mapId;
    return n;
}
std::string BatutaProcessor::ownMapFor(int o) {
    if (o < 0 || o >= outputCount(d)) return {};
    const ArtMap* cur = map(outputAt(d, o).mapId);
    if (cur == nullptr) return {};
    if (cur->mine && mapSharers(o) == 0) return cur->id;
    const ArtMap m = *cur;
    juce::String base(m.library);
    if (m.mine && base.endsWithChar(')') && base.contains(" (")) base = base.upToLastOccurrenceOf(" (", false, false);
    const juce::String track(outputAt(d, o).track);
    const auto id = saveAsMine(m, base + " (" + (track.isNotEmpty() ? track : "output " + juce::String(outputLabel(d, o))) + ")");
    edit("Your map", [o, id] (Doc& dd) { outputAt(dd, o).mapId = id; });
    return id;
}
std::string BatutaProcessor::saveAsMine(const ArtMap& src, const juce::String& name) {
    ArtMap m = src;
    m.mine = true; m.builtIn = false;
    m.library = name.toStdString();
    m.company = "Your maps";
    static int serial = 0;   // two copies in the same millisecond still get their own ids
    m.id = "mine-" + juce::String(juce::Time::currentTimeMillis()).toStdString() + "-" + std::to_string(++serial);
    updateMine(m);
    return m.id;
}
void BatutaProcessor::deleteMine(const std::string& id, const std::string& replaceWith) {
    for (auto& f : mapsFolder().findChildFiles(juce::File::findFiles, false, "*.batutamap"))
        if (auto x = juce::XmlDocument::parse(f)) if (x->getStringAttribute("id") == juce::String(id)) { if (!f.moveToTrash()) f.deleteFile(); }
    docMaps.erase(std::remove_if(docMaps.begin(), docMaps.end(), [&] (const ArtMap& m) { return m.id == id; }), docMaps.end());
    for (auto it = learned.begin(); it != learned.end();) { if (it->second == id) it = learned.erase(it); else ++it; }   // and Batuta forgets choosing it
    reloadMaps();
    edit("Delete your map", [id, replaceWith] (Doc& dd) { for (int o = 0; o < outputCount(dd); ++o) if (outputAt(dd, o).mapId == id) outputAt(dd, o).mapId = replaceWith; });
}
void BatutaProcessor::updateMine(const ArtMap& m) {
    mapsFolder().createDirectory();
    auto file = mapsFolder().getChildFile(juce::File::createLegalFileName(juce::String(m.library) + " " + juce::String(m.id).getLastCharacters(6)) + ".batutamap");
    // one file per map: replace the old one with the same id
    for (auto& f : mapsFolder().findChildFiles(juce::File::findFiles, false, "*.batutamap"))
        if (auto x = juce::XmlDocument::parse(f)) if (x->getStringAttribute("id") == juce::String(m.id)) f.deleteFile();
    state::mapToXml(m)->writeTo(file);
    bool found = false;
    for (auto& x : docMaps) if (x.id == m.id) { x = m; found = true; }
    if (!found) docMaps.push_back(m);
    reloadMaps();
    for (auto& x : allMaps) if (x.id == m.id) x = m;
    changed();
}

static Art artFromName(const juce::String& name) {   // 1.82: an articulation's name (Logic, Cubase) to Batuta's
    const auto n = name.toLowerCase();
    Art a = Art::Auto;
    // 1.3.1: the specific ones first ("tremolo sul pont" is sul ponticello, "con sord legato" con sordino)
    if (n.contains("sul pont") || n.contains("ponticello")) a = Art::SulPont;
    else if (n.contains("sul tasto") || n.contains("tasto")) a = Art::SulTasto;
    else if (n.contains("flaut")) a = Art::Flautando;
    else if (n.contains("harmonic") || n.contains("harm.")) a = Art::Harmonics;
    else if (n.contains("col legno") || n.contains("legno")) a = Art::ColLegno;
    else if (n.contains("bartok") || n.contains(juce::String(juce::CharPointer_UTF8("bart\xc3\xb3k"))) || n.contains("snap")) a = Art::Bartok;
    else if (n.contains("bisbig")) a = Art::Bisbigliando;
    else if (n.contains("gliss") || n.contains("portamento")) a = Art::Glissando;
    else if (n.contains("flutter")) a = Art::Flutter;
    else if (n.contains("stopped")) a = Art::Stopped;
    else if (n.contains("con sord") || n.contains("sordin") || n.contains("mute") || n.contains("cs ")) a = Art::Sordino;
    else if (n.contains("rip")) a = Art::Rip;
    else if (n.contains("fall") || n.contains("doit")) a = Art::Fall;
    else if (n.contains("staccatissimo")) a = Art::Staccatissimo;
    else if (n.contains("portato") || n.contains("tenuto")) a = Art::Portato;
    else if (n.contains("double") || n.contains("triple") || n.contains("repet")) a = Art::Repetitions;
    else if (n.contains("swell") || n.contains("cresc")) a = Art::Swell;
    else if (n.contains("roll")) a = Art::Roll;
    else if (n.contains("damp") || n.contains("etouf") || n.contains("choke")) a = Art::Choke;
    else if ((n.contains("trill") || n.contains("tr ")) && (n.contains("maj") || n.contains("whole") || n.contains("wt") || n.contains("2nd") && !n.contains("min"))) a = Art::TrillWhole;
    else if (n.contains("sfz") || n.contains("sforz")) a = Art::Sfz;
    else if (n.contains("fp") || n.contains("fortepiano")) a = Art::Fp;
    else if (n.contains("legato")) a = Art::Legato;
    else if (n.contains("spicc")) a = Art::Spiccato;
    else if (n.contains("stacc") || n.contains("short")) a = Art::Staccato;
    else if (n.contains("marc")) a = Art::Marcato;
    else if (n.contains("pizz")) a = Art::Pizzicato;
    else if (n.contains("trem")) a = Art::Tremolo;
    else if (n.contains("trill")) a = Art::Trill;
    else if (n.contains("sus") || n.contains("long") || n.contains("arco")) a = Art::Sustain;
    return a;
}
bool BatutaProcessor::importLogicArticulationSet(const juce::File& f, juce::String& message) {
    auto x = juce::XmlDocument::parse(f);
    if (x == nullptr) { message = "That file isn't a Logic articulation set."; return false; }
    ArtMap m; m.by = SwitchBy::KeySwitch; m.company = "Your maps"; m.library = f.getFileNameWithoutExtension().toStdString(); m.instrument = "Imported from your DAW";
    int found = 0;
    // a plist: dicts with keys and values next to each other
    std::function<void(juce::XmlElement&)> walk = [&] (juce::XmlElement& e) {
        if (e.hasTagName("dict")) {
            juce::String name; int note = -1; juce::String status; int cc = -1, value = -1;
            for (int i = 0; i + 1 < e.getNumChildElements(); ++i) {
                auto* k = e.getChildElement(i); auto* v = e.getChildElement(i + 1);
                if (!k->hasTagName("key")) continue;
                const auto key = k->getAllSubText();
                if (key == "Name") name = v->getAllSubText();
                if (key == "Output" && v->hasTagName("array")) {
                    for (auto* od : v->getChildIterator()) {
                        for (int j = 0; j + 1 < od->getNumChildElements(); ++j) {
                            auto* ok = od->getChildElement(j); auto* ov = od->getChildElement(j + 1);
                            if (!ok->hasTagName("key")) continue;
                            const auto kk = ok->getAllSubText();
                            if (kk == "MB1") note = ov->getAllSubText().getIntValue();
                            if (kk == "Status") status = ov->getAllSubText();
                            if (kk == "ValueLow") value = ov->getAllSubText().getIntValue();
                        }
                        break;
                    }
                }
            }
            if (name.isNotEmpty() && note >= 0) {
                const Art a = artFromName(name);
                if (a != Art::Auto && m.value[(size_t) a] < 0) {
                    if (status.containsIgnoreCase("Controller")) { m.by = SwitchBy::CC; m.cc = note; m.value[(size_t) a] = value >= 0 ? value : 0; }
                    else m.value[(size_t) a] = note;
                    ++found;
                }
            }
            juce::ignoreUnused(cc);
        }
        for (auto* c : e.getChildIterator()) walk(*c);
    };
    walk(*x);
    if (found == 0) { message = "No articulations Batuta knows were found in that set."; return false; }
    lastImported = saveAsMine(m, juce::String(m.library));
    message = "Imported " + juce::String(found) + " articulations from " + f.getFileName();
    return true;
}

// 1.82: a Cubase expression map (.expressionmap): its sound slots, each with its name and the MIDI it sends
bool BatutaProcessor::importCubaseExpressionMap(const juce::File& f, juce::String& message) {
    auto x = juce::XmlDocument::parse(f);
    if (x == nullptr) { message = "That file isn't a Cubase expression map."; return false; }
    ArtMap m; m.by = SwitchBy::KeySwitch; m.company = "Your maps"; m.library = f.getFileNameWithoutExtension().toStdString(); m.instrument = "Imported from Cubase";
    int found = 0;
    std::function<void(juce::XmlElement&)> walk = [&] (juce::XmlElement& e) {
        if (e.hasTagName("obj") && e.getStringAttribute("class") == "PSoundSlot") {
            juce::String name; int status = -1, d1 = -1, d2 = -1;
            std::function<void(juce::XmlElement&)> look = [&] (juce::XmlElement& q) {
                if (name.isEmpty() && q.hasTagName("string") && (q.getStringAttribute("name") == "text" || q.getStringAttribute("name") == "name") && q.getStringAttribute("value").isNotEmpty()) name = q.getStringAttribute("value");
                if (status < 0 && q.hasTagName("obj") && q.getStringAttribute("class") == "POutputEvent") {
                    for (auto* c : q.getChildIterator()) if (c->hasTagName("int")) {
                        const auto nm = c->getStringAttribute("name"); const int v = c->getIntAttribute("value");
                        if (nm == "status") status = v; if (nm == "data1") d1 = v; if (nm == "data2") d2 = v;
                    }
                }
                for (auto* c : q.getChildIterator()) look(*c);
            };
            look(e);
            const Art a = artFromName(name);
            if (a != Art::Auto && m.value[(size_t) a] < 0 && status >= 0 && d1 >= 0) {
                const int st = status & 0xF0;
                if (st == 0x90) { m.value[(size_t) a] = d1; if (d2 > 0) m.vel[(size_t) a] = d2; ++found; }
                else if (st == 0xB0) { m.by = SwitchBy::CC; m.cc = d1; m.value[(size_t) a] = std::max(0, d2); ++found; }
                else if (st == 0xC0) { m.by = SwitchBy::Program; m.value[(size_t) a] = d1; ++found; }
            }
            return;
        }
        for (auto* c : e.getChildIterator()) walk(*c);
    };
    walk(*x);
    if (found == 0) { message = "No articulations Batuta knows were found in that expression map."; return false; }
    lastImported = saveAsMine(m, juce::String(m.library));
    message = "Imported " + juce::String(found) + " articulations from " + f.getFileName();
    return true;
}
bool BatutaProcessor::artInLibrary(int p, Art a) const {
    if (a == Art::Auto) return false;
    for (auto& o : d.outputs) if (o.part == p) if (auto* m = map(o.mapId)) if (!m->phrase && m->by != SwitchBy::None && m->value[(size_t) a] >= 0) return true;
    return false;
}
juce::String BatutaProcessor::artChoiceLabel(int p, Art a) const {
    const juce::String name = juce::String::fromUTF8(artNameFor(p, a));
    const ArtMap* m = nullptr;
    for (auto& o : d.outputs) if (o.part == p) { if (auto* mm = map(o.mapId)) { m = mm; break; } }
    if (m == nullptr || m->phrase || m->by == SwitchBy::None) return name;
    if (m->by != SwitchBy::Note && m->value[(size_t) a] >= 0) return name + juce::String::fromUTF8("  \xe2\x9c\x93");
    if (m->by == SwitchBy::Note && m->value[(size_t) a] >= 0) return name + juce::String::fromUTF8("  \xe2\x9c\x93");
    const Art fb = fallbackArt(*m, a);
    if ((a == Art::Roll || a == Art::Bisbigliando) && fb != a) return name + juce::String::fromUTF8("  \xe2\x86\x92 Batuta writes the strokes");
    return name + juce::String::fromUTF8("  \xe2\x86\x92 ") + (fb == Art::Auto ? juce::String("plain notes") : juce::String::fromUTF8(artNameFor(p, fb)));
}

// ---------------------------------------------------------------- learn and test
bool BatutaProcessor::takeLearned(int& kind, int& d1, int& d2) {
    const int k = learnedKind.exchange(-1);
    if (k < 0) return false;
    kind = k; d1 = learnedD1.load(); d2 = learnedD2.load();
    return true;
}

bool BatutaProcessor::testOutput(int o, juce::String& message) {
    if (hostPlaying()) { message = "Stop your DAW first, then press TEST IT."; return false; }
    if (shared == nullptr) { message = "The Link channel isn't available."; return false; }
    const ArtMap* m = map(outputAt(d, o).mapId);
    const int p = outputAt(d, o).part;
    const int centre = (part(p).comfortLow + part(p).comfortHigh) / 2;
    std::vector<batuta::Event> ev;
    double t = 0.5;
    int played = 0;
    for (int a = 0; a < (int) Art::Count; ++a) {
        if (m != nullptr && m->value[(size_t) a] < 0 && m->by != SwitchBy::Channel) continue;
        if (m == nullptr && a > 0) break;
        std::vector<Event> sw;
        if (m != nullptr) switchEvents(*m, (Art) a, t, sw);
        for (auto& e : sw) { batuta::Event x; x.start = (float) e.start; x.length = (float) e.len; x.kind = e.kind; x.data1 = e.data1; x.data2 = e.data2; ev.push_back(x); }
        if (m != nullptr && m->by == SwitchBy::Note) {   // drums: the articulation's own key, four times (a roll: held)
            const int dn0 = outputAt(d, o).drumNotes[0];   // 1.69.11: your kit's note for the hit (Notes it plays)
            const int key = std::clamp(a == (int) Art::Hit && dn0 >= 0 ? dn0 : m->value[(size_t) a], 0, 127);
            const bool roll = a == (int) Art::Roll;
            for (int k = 0; k < (roll ? 1 : 4); ++k) { batuta::Event x; x.start = (float) (t + k * 0.5); x.length = roll ? 3.0f : 0.25f; x.kind = batuta::kNote; x.data1 = (uint8_t) key; x.data2 = (uint8_t) (80 + k * 10); ev.push_back(x); }
            t += roll ? 4.5 : 2.5; ++played; continue;
        }
        const bool shortArt = a == (int) Art::Staccato || a == (int) Art::Spiccato || a == (int) Art::Pizzicato || a == (int) Art::Marcato;
        const int chan = m != nullptr && m->by == SwitchBy::Channel ? std::clamp(m->value[(size_t) a], 0, 15) : 0;
        const int phrase[4] = {0, 2, 4, 7};
        for (int k = 0; k < 4; ++k) {
            batuta::Event x; x.start = (float) (t + k * (shortArt ? 0.5 : 1.0)); x.length = shortArt ? 0.25f : 0.95f;
            x.kind = batuta::kNote; x.data1 = (uint8_t) std::clamp(centre + phrase[k], 0, 127); x.data2 = 96; x.chan = (uint8_t) chan;
            ev.push_back(x);
        }
        t += shortArt ? 2.5 : 4.5;
        ++played;
    }
    { const auto& ox = outputAt(d, o); if (ox.rangeSet()) for (auto& x : ev) if (x.kind == batuta::kNote) x.data1 = (uint8_t) ox.fitNote(x.data1); }   // 1.69.11: TEST IT plays on your library's keys (the Octave menu, Lowest, Highest), as the song does
    batuta::beginScoreWrite(*shared);
    for (int i = 0; i < batuta::kOutputs; ++i) shared->eventCount[i] = 0;
    { uint32_t cursor = 0; batuta::putOutputEvents(*shared, o, ev.data(), (int) ev.size(), cursor); }
    shared->lengthBeats = (float) t;
    batuta::endScoreWrite(*shared);
    startPreview(0);
    testUntilNs = batuta::nowNs() + (uint64_t) ((t * 60.0 / std::max(20.0, d.song.bpm) + 0.5) * 1e9);
    message = "Playing " + juce::String(played) + " articulations on " + juce::String(outputAt(d, o).track) + juce::String(juce::CharPointer_UTF8("\xe2\x80\xa6"));
    return true;
}

// CALIBRATE: a held note (a chord on instruments that play chords) with the mod wheel at `cc`,
// so you can hear where your library is softest and loudest
bool BatutaProcessor::testLevel(int o, int cc, juce::String& message) {
    if (hostPlaying()) { message = "Stop your DAW first, then play it."; return false; }
    if (shared == nullptr) { message = "The Link channel isn't available."; return false; }
    const ArtMap* m = map(outputAt(d, o).mapId);
    const int p = outputAt(d, o).part;
    const int centre = (part(p).comfortLow + part(p).comfortHigh) / 2;
    std::vector<batuta::Event> ev;
    auto add = [&] (float at, float len, uint8_t kind, int d1, int d2) { batuta::Event x; x.start = at; x.length = len; x.kind = kind; x.data1 = (uint8_t) std::clamp(d1, 0, 127); x.data2 = (uint8_t) std::clamp(d2, 0, 127); ev.push_back(x); };
    if (m != nullptr && m->by != SwitchBy::Note) {
        const Art a = m->value[(size_t) Art::Sustain] >= 0 ? Art::Sustain : Art::Legato;
        std::vector<Event> sw; switchEvents(*m, a, 0.1, sw);
        for (auto& e : sw) add((float) e.start, (float) e.len, e.kind, e.data1, e.data2);
    }
    add(0.05f, 0, batuta::kCC, 1, cc);
    add(0.05f, 0, batuta::kCC, 11, 127);
    const bool chord = part(p).chords || part(p).family == Family::Strings;
    const float len = 3.5f;
    if (isDrum(p)) add(0.25f, len, batuta::kNote, outputAt(d, o).drumNotes[2] >= 0 ? outputAt(d, o).drumNotes[2] : outputAt(d, o).drumNotes[0] >= 0 ? outputAt(d, o).drumNotes[0] : m != nullptr && m->by == SwitchBy::Note && m->value[(size_t) Art::Hit] >= 0 ? m->value[(size_t) Art::Hit] : part(p).hits[2], std::max(1, cc));   // 1.69.9: your kit's note
    else {
        add(0.25f, len, batuta::kNote, centre, 90);
        if (chord) { add(0.25f, len, batuta::kNote, centre + 4, 90); add(0.25f, len, batuta::kNote, centre + 7, 90); }
    }
    { const auto& ox = outputAt(d, o); if (ox.rangeSet()) for (auto& x : ev) if (x.kind == batuta::kNote) x.data1 = (uint8_t) ox.fitNote(x.data1); }   // 1.69.11: TEST IT plays on your library's keys (the Octave menu, Lowest, Highest), as the song does
    batuta::beginScoreWrite(*shared);
    for (int i = 0; i < batuta::kOutputs; ++i) shared->eventCount[i] = 0;
    { uint32_t cursor = 0; batuta::putOutputEvents(*shared, o, ev.data(), (int) ev.size(), cursor); }
    shared->lengthBeats = 4.0f;
    batuta::endScoreWrite(*shared);
    startPreview(0);
    testUntilNs = batuta::nowNs() + (uint64_t) ((4.0 * 60.0 / std::max(20.0, d.song.bpm) + 0.5) * 1e9);
    message = "Playing " + juce::String(outputAt(d, o).track) + " with the mod wheel at " + juce::String(cc) + juce::String(juce::CharPointer_UTF8("\xe2\x80\xa6"));
    return true;
}

// ---------------------------------------------------------------- LEARN TEMPO MAP
int BatutaProcessor::finishLearnTempo() {
    learningTempo.store(false);
    const int n = std::min(heardCount.load(std::memory_order_acquire), (int) heardTempo.size());
    if (n < 4) return -1;
    std::vector<std::pair<double, double>> heard;
    for (int i = 0; i < n; ++i) if (heardTempo[(size_t) i].first >= -0.01f) heard.push_back({heardTempo[(size_t) i].first, heardTempo[(size_t) i].second});
    double start = d.song.bpm;
    auto pts = bt::simplifyTempo(heard, start);
    // what Logic played from the start: the song's first tempo; changes before where you started are kept
    const double from = heard.empty() ? 0 : heard.front().first;
    edit("Learn tempo map", [&] (bt::Doc& doc) {
        if (from < 0.5) doc.song.bpm = std::round(start * 100) / 100;
        bt::clearTempo(doc.song, std::max(0.0, from), heard.back().first + 1);
        for (auto& p : pts) doc.song.tempo.push_back(p);
        std::sort(doc.song.tempo.begin(), doc.song.tempo.end(), [] (const bt::TempoPoint& a, const bt::TempoPoint& b) { return a.beat < b.beat; });
        doc.song.keepTimeline = false;
    });
    return (int) pts.size();
}

// 1.65: what the DAW played on its last pass: where its tempo changed within it and the song's doesn't, the song takes it
int BatutaProcessor::adoptHeardTempo() {
    const int n = std::min(heardCount.load(std::memory_order_acquire), (int) heardTempo.size());
    if (n < 8 || d.song.keepTimeline) return 0;
    double lo = 1e9, hi = 0; bool differs = false;
    for (int i = 0; i < n; ++i) {
        const auto& h = heardTempo[(size_t) i];
        if (h.first < -0.01f) continue;
        lo = std::min(lo, (double) h.second); hi = std::max(hi, (double) h.second);
        if (std::abs(h.second - bt::bpmAt(d.song, h.first)) > 0.6) differs = true;
    }
    if (!differs || hi - lo < 0.6) return 0;   // one tempo all along: as before (1.56: the song's tempo is yours)
    const int k = finishLearnTempo();
    if (k >= 0) logText("the DAW's tempo changes taken into the song (" + juce::String(k) + " points)");
    return k;
}

// ---------------------------------------------------------------- preview
void BatutaProcessor::startPreview(double from) {
    cursorBeat = from;
    if (shared == nullptr) return;
    shared->previewStartBeatBits.store(batuta::bitsOf(from));
    shared->previewStartNs.store(batuta::nowNs());
    shared->previewOn.store(1);
}
void BatutaProcessor::beginCountIn(double from) {
    const int ci = std::max(1, d.plan.countIn);
    recFrom.store(from);
    countInLeftBeats.store(ci);
    startPreview(from - ci);   // the count-in beats come first, on the same clock as the music
    anchorPreview.store(true);   // 1.9.4: and the clock starts when Batuta's first block plays, so the first click is never late or lost
}
void BatutaProcessor::stopPreview() {
    if (shared == nullptr) return;
    if (shared->previewOn.load()) cursorBeat = previewBeat();
    shared->previewOn.store(0);
    if (testUntilNs) { testUntilNs = 0; publish(); }
}
bool BatutaProcessor::previewing() const { return shared != nullptr && shared->previewOn.load() != 0; }
double BatutaProcessor::previewBeat() const {
    if (shared == nullptr) return cursorBeat;
    const double from = batuta::doubleOf(shared->previewStartBeatBits.load());
    const double sec = (double) (batuta::nowNs() - shared->previewStartNs.load()) * 1e-9;
    return batuta::previewBeatAt(*shared, from, sec, d.song.bpm);
}

// ---------------------------------------------------------------- audio
void BatutaProcessor::prepareToPlay(double sampleRate, int blockSize) {
    rate = sampleRate;
    hostRack.prepare(sampleRate, blockSize);
    hostRack.outGain = wrapperType == wrapperType_Standalone ? juce::Decibels::decibelsToGain(-8.0f) : 1.0f;   // 1.13: on its own the instruments clipped
    for (auto& p : players) p.reset();
    midiOut.reserve(8192);
    deferredOff.reserve(128);
    out.ensureSize(16384);
}
juce::File BatutaProcessor::learnedFile() { return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Maps you chose.xml"); }
void BatutaProcessor::learnMap(int o, const std::string& mapId) {
    if (!hostRack.loaded(o)) return;
    const auto t = hostRack.patchText(o);
    if (t.isEmpty()) return;
    patchSeen[(size_t) o] = t;
    if (!HostRack::patchKnown(t)) return;   // 1.14: "Kontakt" alone is every library: never remember a map for it
    learned[t + "|" + juce::String(outputAt(d, o).part)] = mapId;   // 1.86.2: per instrument: a plug-in that shows only its name ("BBC Symphony
    // Orchestra") for every instrument taught the glockenspiel the bass drum's map (your report of 11:20: notes you didn't write)
    juce::XmlElement x("BatutaMaps");
    for (auto& [k, v] : learned) { auto* e = x.createNewChildElement("Patch"); e->setAttribute("loaded", k); e->setAttribute("map", juce::String(v)); }
    const auto f = learnedFile(); f.getParentDirectory().createDirectory(); x.writeTo(f);
}
void BatutaProcessor::checkHostedMaps() {
    if (!learnedRead) {
        learnedRead = true;
        if (auto x = juce::XmlDocument::parse(learnedFile())) for (auto* e : x->getChildIterator())
            if (HostRack::patchKnown(e->getStringAttribute("loaded").upToLastOccurrenceOf("|", false, false).isNotEmpty() ? e->getStringAttribute("loaded").upToLastOccurrenceOf("|", false, false) : e->getStringAttribute("loaded"))) learned[e->getStringAttribute("loaded")] = e->getStringAttribute("map").toStdString();   // 1.14: old choices for "Kontakt" alone are forgotten
    }
    for (int o = 0; o < std::min(outputCount(d), HostRack::kSlots); ++o) {
        if (!hostRack.loaded(o)) { patchSeen[(size_t) o].clear(); autoArtSet[(size_t) o] = false; continue; }
        if (!autoArtSet[(size_t) o]) {   // 1.9.7: a map read from the plug-in's own control: Batuta turns that control (after opening a project too)
            autoArtSet[(size_t) o] = true;
            const auto& mid = outputAt(d, o).mapId;
            if (mid.rfind("auto-", 0) == 0) { const auto pa = hostRack.articulationParam(o); hostRack.useArticulationParam(o, pa.param, pa.steps); }
            else hostRack.useArticulationParam(o, -1, 0);
        }
        // what's loaded is read when it may have changed: just loaded, or its window is open (you're choosing a patch)
        if (!patchFresh[(size_t) o] && !hostRack.windowOpen(o) && patchSeen[(size_t) o].isNotEmpty()) continue;
        const auto t = hostRack.patchText(o);
        const bool first = patchSeen[(size_t) o].isEmpty();
        if (t == patchSeen[(size_t) o]) continue;
        patchSeen[(size_t) o] = t; rackDirty = true;
        if (first && !patchFresh[(size_t) o]) continue;   // a project opening: its maps are already chosen
        patchFresh[(size_t) o] = false;
        const auto& x = outputAt(d, o);
        std::string why, id;
        const bool known = HostRack::patchKnown(t);
        const juce::String key = t + "|" + juce::String(x.part);
        juce::String useKey = learned.count(key) ? key : juce::String();
        // choices learned before 1.86.2 (one per plug-in, whatever the instrument) are not reused
        const bool chosenBefore = known && useKey.isNotEmpty() && bt::findMap(allMaps, learned[useKey]);
        if (chosenBefore) { id = learned[useKey]; why = "the map you chose for it before"; }
        else id = bt::suggestMap(allMaps, t.toStdString(), x.part, x.perc, &why);
        if (!chosenBefore) {   // 1.9.7: the plug-in's own articulation names come first when it shows them (the surest map there is)
            const auto pa = hostRack.articulationParam(o);
            if (pa.param >= 0) {
                std::vector<std::string> nm; for (auto& q : pa.names) nm.push_back(q.toStdString());
                const std::string plug = hostRack.name(o).toStdString();
                std::string slug = "auto-"; for (char c : plug + "-" + pa.paramName.toStdString()) slug += std::isalnum((unsigned char) c) ? (char) std::tolower((unsigned char) c) : '-';
                slug += "-" + std::to_string(std::hash<std::string>{} (pa.names.joinIntoString("|").toStdString()) % 100000);
                int matched = 0;
                bt::ArtMap am = bt::mapFromNames(slug, plug, std::string("its own ") + pa.paramName.toStdString() + " control (" + std::to_string(pa.steps) + " articulations)", nm, HostRack::kArtCC, &matched);
                if (matched >= 3 || (matched >= 2 && (id.empty() || id.rfind("generic", 0) == 0))) {
                    bool have = false; for (auto& q : allMaps) if (q.id == am.id) { q = am; have = true; }
                    if (!have) allMaps.push_back(am);
                    bool inDoc = false; for (auto& q : docMaps) if (q.id == am.id) { q = am; inDoc = true; }
                    if (!inDoc) docMaps.push_back(am);
                    id = am.id; why = std::to_string(matched) + " articulations named on " + plug + "'s own " + pa.paramName.toStdString() + " control";
                    hostRack.useArticulationParam(o, pa.param, pa.steps);
                }
            }
        }
        if (id.rfind("auto-", 0) != 0) hostRack.useArticulationParam(o, -1, 0);
        if (id.empty() && !known && hostRack.windowOpen(o) == false) {   // 1.14: say so, instead of guessing
            ++hostKnobCount;
            hostKnobText = juce::String(outputLabel(d, o)) + " " + juce::String(x.track) + juce::String(juce::CharPointer_UTF8(": Batuta can't see which library is loaded in ")) + hostRack.name(o)
                         + juce::String(juce::CharPointer_UTF8(" yet. Choose its map under \"Your library\" in Backstage."));
        }
        if (id.empty() || id == x.mapId) continue;
        const auto* m = bt::findMap(allMaps, id);
        edit("Map found", [o, id] (Doc& dd) { outputAt(dd, o).mapId = id; });
        ++hostKnobCount;
        hostKnobText = juce::String(outputLabel(d, o)) + " " + juce::String(x.track) + juce::String(juce::CharPointer_UTF8(": Batuta recognised ")) + juce::String(why) + juce::String(juce::CharPointer_UTF8(" and chose the map ")) + juce::String(m->library) + juce::String(juce::CharPointer_UTF8(" \xc2\xb7 ")) + juce::String(m->instrument)
                     + juce::String(juce::CharPointer_UTF8(". Not right? Choose another under \"Your library\" in Backstage: Batuta remembers it for this patch."));
    }
}
bool BatutaProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto& o = l.getMainOutputChannelSet();
    if (!(o == juce::AudioChannelSet::stereo() || o == juce::AudioChannelSet::mono())) return false;
    for (int b = 1; b < l.outputBuses.size(); ++b) { const auto& x = l.outputBuses.getReference(b); if (!(x.isDisabled() || x == juce::AudioChannelSet::stereo())) return false; }   // 1.5: the others, stereo
    return l.inputBuses.isEmpty();
}
// 1.5: the main output (1-2), then 15 more for mixing (3-4 ... 31-32): off until Logic's Multi-Output (or another DAW) turns them on
juce::AudioProcessor::BusesProperties BatutaProcessor::mixBuses() {
    auto b = BusesProperties().withOutput("Main", juce::AudioChannelSet::stereo(), true);
    for (int i = 1; i < kMixOuts; ++i) b = b.withOutput(mixOutName(i), juce::AudioChannelSet::stereo(), false);
    return b;
}
juce::String BatutaProcessor::mixOutName(int i) { return juce::String(i * 2 + 1) + "-" + juce::String(i * 2 + 2); }
bool BatutaProcessor::mixOutOn(int i) const { if (i <= 0) return true; auto* b = getBus(false, i); return b != nullptr && b->isEnabled(); }

// 1.56: live plays an instrument as the written song does in that spot: the same rhythm in the bar (on live's own grid)
// and as many notes struck together (the ones nearest to those the song chose). A held part keeps its notes
void BatutaProcessor::applyWritten(batuta::LiveCopy& c, const Snapshot::PartLive& T, const std::vector<int>& chordKeys, bool chordal) {
    const bool pulse = c.figure == batuta::kPulse;
    // 1.59: the same note of the chord as the playback. The song's arranger gives this part a note by its job in the chord
    // (the horns the 3rd: E over C, C over A minor, A over F...); live took another chord note (the 5th). The template
    // (learned over C major) says which: its root, 3rd, 5th or 7th; live takes that one of the chord you hold, nearest the
    // template's register
    (void) chordKeys; (void) chordal;   // 1.59: live now voices chords with the playback's own rule (Arrange.cpp), so no remap here
    if (false) {
        std::set<int> pcs; for (int k : chordKeys) pcs.insert(((k % 12) + 12) % 12);
        int root = -1;
        for (int k : chordKeys) { const int r = ((k % 12) + 12) % 12; const bool third = pcs.count((r + 3) % 12) || pcs.count((r + 4) % 12); const bool fifth = pcs.count((r + 7) % 12) || pcs.count((r + 6) % 12) || pcs.count((r + 8) % 12); if (third && fifth) { root = r; break; } }
        if (root >= 0) {
            auto degreePc = [&] (int tpc) -> int {   // C major: C root, E 3rd, G 5th, B or B flat 7th
                auto has = [&] (int iv) { return pcs.count((root + iv) % 12) > 0; };
                if (tpc == 0) return root;
                if (tpc == 4) return has(4) ? (root + 4) % 12 : has(3) ? (root + 3) % 12 : -1;
                if (tpc == 7) return has(7) ? (root + 7) % 12 : has(6) ? (root + 6) % 12 : has(8) ? (root + 8) % 12 : -1;
                if (tpc == 10 || tpc == 11) return has(10) ? (root + 10) % 12 : has(11) ? (root + 11) % 12 : -1;
                return -1;
            };
            std::vector<int> want;
            for (int i = 0; i < T.count && i < (int) T.tp.size(); ++i) {
                const int t = T.tp[(size_t) i]; if (t <= 0) { want.clear(); break; }
                const int pc = degreePc(t % 12); if (pc < 0) { want.clear(); break; }
                int best = -1; for (int q = t - 6; q <= t + 6; ++q) if (((q % 12) + 12) % 12 == pc && (best < 0 || std::abs(q - t) < std::abs(best - t))) best = q;
                if (best >= 0) want.push_back(best);
            }
            if (!want.empty() && (int) want.size() == std::min<int>(T.count, (int) T.tp.size())) {
                std::sort(want.begin(), want.end()); want.erase(std::unique(want.begin(), want.end()), want.end());
                c.count = (uint8_t) std::min<size_t>(want.size(), sizeof(c.pitches)); for (int i = 0; i < c.count; ++i) c.pitches[i] = (uint8_t) std::clamp(want[(size_t) i], 0, 127);
            }
        }
    }
    if ((pulse || c.figure == batuta::kHold) && T.count > 0 && c.count > T.count) {
        std::vector<int> have; for (int i = 0; i < c.count; ++i) have.push_back(c.pitches[i]);
        std::vector<int> keep;
        for (int i = 0; i < T.count && !have.empty(); ++i) {
            const int want = T.tp[(size_t) i] > 0 ? T.tp[(size_t) i] : have.front();
            size_t bi = 0; for (size_t k = 1; k < have.size(); ++k) if (std::abs(have[k] - want) < std::abs(have[bi] - want)) bi = k;
            keep.push_back(have[bi]); have.erase(have.begin() + (long) bi);
        }
        std::sort(keep.begin(), keep.end());
        c.count = (uint8_t) keep.size(); for (size_t i = 0; i < keep.size(); ++i) c.pitches[i] = (uint8_t) keep[i];
    }
    if (T.held || c.figure == batuta::kHold || T.patLen == 0) return;
    // the song's rhythm on live's own step: a step plays where the song has a note within it
    const double ratio = c.stepBeats / T.step;
    if (ratio < 1 - 1e-3) {   // live moves faster than the song's notes ever fall (8ths in a long bar): live takes the song's grid
        const double up = T.step / c.stepBeats;
        if (std::abs(up - std::round(up)) > 1e-3) return;
        c.stepBeats = T.step; c.pat = T.pat; c.patLen = T.patLen; return;
    }
    const int r = (int) std::lround(ratio);
    if (r < 1 || std::abs(ratio - r) > 1e-3 || T.patLen % r != 0) return;   // triplets, or a step the bar doesn't divide into: as it was
    const int len = T.patLen / r;
    uint32_t pat = 0;
    for (int k = 0; k < len; ++k) for (int j = 0; j < r; ++j) if ((T.pat >> (k * r + j)) & 1u) { pat |= (1u << k); break; }
    if (pat == 0) return;
    c.pat = pat; c.patLen = (uint8_t) len;
}

void BatutaProcessor::arrangeLive(const Snapshot& s, bool hostIsPlaying, double beat) {
    std::vector<int> keys;
    for (int k = 0; k < 128; ++k) if (held[(size_t) k]) keys.push_back(k);
    {   // 1.56: where in the bar live is (strong beats decide the second voice's notes, as in the song): the song's position
        // while it plays; on our own, counted from your first keys after a rest, in the song's tempo
        if (keys.empty()) liveOriginSample = -1; else if (liveOriginSample < 0) liveOriginSample = sampleClock;
        const double ownBeat = liveOriginSample >= 0 ? (double) (sampleClock - liveOriginSample) / std::max(1.0, rate) * std::max(20.0, s.song.bpm) / 60.0 : -1.0;
        bt::setLiveBeat(hostIsPlaying ? std::max(0.0, beat) : ownBeat);
    }
    {   // 1.59: the key of what you have been playing (the last half minute or so), for live while the song has no notes yet
        const double dt = lastPcClock >= 0 ? std::clamp((double) (sampleClock - lastPcClock) / std::max(1.0, rate), 0.0, 1.0) : 0.0; lastPcClock = sampleClock;
        const double decay = std::pow(0.5, dt / 20.0);   // halves in 20 s
        for (auto& w : livePcW) w *= decay;
        for (int k : keys) livePcW[(size_t) (k % 12)] += dt;
        double total = 0; for (double w : livePcW) total += w;
        std::vector<int> sc;
        if (total > 0.5) {
            static const int scales[3][7] = {{0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 8, 11}};   // major, minor, harmonic minor
            double best = -1e9; int bt0 = 0, bm = 0;
            for (int t = 0; t < 12; ++t) for (int mi = 0; mi < 3; ++mi) {
                double in = 0; for (int i = 0; i < 7; ++i) in += livePcW[(size_t) ((t + scales[mi][i]) % 12)];
                const double score = 2 * in - total + 0.15 * livePcW[(size_t) t] - (mi == 1 ? 0.01 : mi == 2 ? 0.05 * total : 0);   // the home note heard a lot; major when equal, harmonic minor only when it fits better
                if (score > best) { best = score; bt0 = t; bm = mi; }
            }
            for (int i = 0; i < 7; ++i) sc.push_back((bt0 + scales[bm][i]) % 12);
        }
        bt::setLiveScale(sc);
    }
    // 1.52: not on one instrument (exactly as you play) nor into a line that isn't chords (a tune line plays your tune): what
    // you hear is what the take writes
    const bool fingerHere = s.plan.liveTarget != 3 && !(s.plan.liveTarget == 1 && liveLine.load() != (int) LineRole::Harmony);
    if (s.plan.oneFinger && fingerHere && !keys.empty()) {   // 1.9.7: one key in the chord zone: the key's chord on it
        const bool two = s.plan.liveTarget == 2 && liveHasTuneNow;
        std::vector<int> zone; for (int k : keys) if (!two || k < s.plan.splitLive) zone.push_back(k);
        if (zone.size() == 1) {
            const int bar = s.song.barAt(std::max(0.0, hostIsPlaying ? beat : cursorNow.load()));
            for (int q : oneFingerChord(s.song, bar, zone[0], s.plan.oneFingerKind, s.plan.blackKeys)) if (q != zone[0] && (!two || q < s.plan.splitLive) && std::find(keys.begin(), keys.end(), q) == keys.end()) keys.push_back(q);
            std::sort(keys.begin(), keys.end());
        }
    }
    // which arrangement answers your keyboard: the song under the playhead, the LIVE column, or a section you chose
    const bt::Plan* plan = &s.live;
    int section = 0;
    const int choice = liveChoice.load();
    // 1.9.6: one key of a chord let go, the rest still down: the chord keeps sounding as it was (no new note, no
    // restart) until you add a key and the chord changes, as The Orchestra does. Your tune still lets go of its note,
    // and letting go of every key of the chord stops it
    // 1.63: not with one instrument as you play it: each key is a key (one let go stops, struck again sounds again)
    const bool holdChord = releasePending && !pendingHasOn && !keys.empty() && s.plan.liveTarget != 3;
    int liveBar = -1;   // 1.4.11: a bar with an idea of its own
    if (hostIsPlaying && s.plan.liveFollowsSong && choice != -1 && !s.sectionBars.empty()) {   // Logic or Batuta playing: the idea under the playhead (1.9.2: unless you chose an idea with PLAY IT: that one, always)
        const int bar = s.song.barAt(std::max(0.0, beat));
        plan = &s.plan;
        for (size_t i = 0; i < s.sectionBars.size(); ++i) if (bar >= s.sectionBars[i]) section = (int) i;
        if (auto it = s.barPlans.find(bar); it != s.barPlans.end()) { plan = &it->second; liveBar = bar; }
    } else if (choice >= 0 && choice < (int) s.plan.sections.size()) { plan = &s.plan; section = choice; }
    else if (choice == -2 && !s.sectionBars.empty()) {   // 1.2: Logic stopped: the section the cursor stands on (and a bar with its own idea)
        const int bar = s.song.barAt(std::max(0.0, cursorNow.load()));
        plan = &s.plan;
        for (size_t i = 0; i < s.sectionBars.size(); ++i) if (bar >= s.sectionBars[i]) section = (int) i;
        if (auto it = s.barPlans.find(bar); it != s.barPlans.end()) { plan = &it->second; liveBar = bar; }
    }
    section = std::clamp(section, 0, std::max(0, (int) plan->sections.size() - 1));
    const uint32_t serial = liveSerial.fetch_add(1) + 1;
    // 1.67: the chord you hold (its keys below the split): a figure that walks the key's scale starts again on a new chord,
    // as the playback starts it on each chord of the song (C then A minor can give the same notes: it still starts again)
    uint64_t chordSig = 1469598103934665603ull;
    if (s.plan.liveTarget == 4) {   // 1.72.5: Smart: where your hands are now (the split moves with them)
        liveHasTuneNow = plan->sections.empty() || liveHasTune(s.song, *plan, section);
        std::vector<int> ks = keys; std::sort(ks.begin(), ks.end()); std::vector<int> lo, md, tp;
        bt::smartHandsLive(ks, liveHasTuneNow, s.plan.splitLive, lo, md, tp, true);
    }
    for (int k : keys) if (chordHand(s.plan, k)) { chordSig ^= (uint64_t) (k + 1); chordSig *= 1099511628211ull; }
    // a key you just pressed in the tune (from C4 up with the keyboard in two; otherwise your top note):
    // every tune part plays it together, even one whose note stays the same (the second voice under it)
    const int pressed = newKey; newKey = -1;
    bt::setLivePressed(pressed);   // 1.61
    // keys pressed together (within 40 ms) are one chord: a one-note instrument plays the top of each
    std::vector<int> focus;
    {
        const int64_t together = (int64_t) (getSampleRate() > 0 ? getSampleRate() * 0.04 : 1920);
        for (int k : keys) {
            bool topOfGroup = true;
            for (int j : keys) if (j > k && std::llabs(pressAt[(size_t) j] - pressAt[(size_t) k]) <= together) { topOfGroup = false; break; }
            if (topOfGroup) focus.push_back(k);
        }
    }
    const bool tuneKey = pressed >= 0 && !keys.empty() && (s.plan.liveTarget == 2 || s.plan.liveTarget == 4 ? !chordHand(s.plan, pressed) : pressed == keys.back() || s.plan.liveTarget == 1 || s.plan.liveTarget == 3);
    std::array<bool, batuta::kOutputs> retrigger {};
    std::array<int, batuta::kOutputs> restrike; restrike.fill(-1);   // 1.61: a second voice repeating its note under a new tune note
    const int crash = crashVel; crashVel = 0;
    if (crash > 0) {
        int to = -1; for (int o = 0; o < batuta::kDupBase && to < 0; ++o) if (s.outputPart[(size_t) o] == Cy && s.outVersion[(size_t) o] >= 0) to = o;   // 1.53: the Cymbals output itself
        crashSeenVel.store(crash);
        crashSeen.store(to < 0 ? -1 : 1000 * (to + 1) + std::clamp(s.crashNote[(size_t) to], 0, 127));
    }
    uint8_t swingNow = 0;   // 1.9.2: the Swing knob of the idea you play, live too
    float energyMul = 1.0f, densityMul = 1.0f; // 1.9.2: and its Energy knob: the dynamics of everything that answers your keys
    if (!plan->sections.empty()) {
        const auto& sc0 = plan->sections[(size_t) section];
        const int ii = sc0.idea; if (ii >= 0 && ii < ideaCount(*plan)) swingNow = (uint8_t) std::clamp((int) std::lround(tweaked(*plan, ii).swing * 100.0f), 0, 100);
        for (int jj : {sc0.idea, sc0.lead, sc0.perc}) {
            if (jj < 0 || jj >= ideaCount(*plan)) continue;
            auto it = plan->tweaks.find(jj);
            if (it != plan->tweaks.end() && it->second.energy >= 0) { energyMul = std::pow(2.0f, (it->second.energy - ideaAt(*plan, jj).energy) * 0.9f); break; }
        }
        for (int jj : {sc0.idea, sc0.perc}) {   // and Density: how busy the moving figures are (twice as fast, or half)
            if (jj < 0 || jj >= ideaCount(*plan)) continue;
            auto it = plan->tweaks.find(jj);
            if (it != plan->tweaks.end() && it->second.density >= 0) { const float dd = it->second.density - ideaAt(*plan, jj).density; densityMul = dd > 0.25f ? 0.5f : dd < -0.25f ? 2.0f : 1.0f; break; }
        }
    }
    // 1.9.6: the percussion plays with the accompaniment only: not while you play only the lead (one line, or one
    // instrument), and with the keyboard in two only while a key below the split is down (a tune alone doesn't fire it)
    bool percLive = true;
    {   // 1.9.7: building with the wheel (or the Build knob), the percussion comes in last, with the timpani
        const float b0 = s.plan.liveWheel >= 1 && liveWheel >= 0 ? liveWheel / 127.0f : s.plan.liveBuild;
        if (b0 < 0.8f) percLive = false;
    }
    {
        const int tg = s.plan.liveTarget;
        if (tg == 3) percLive = false;
        else if (tg == 1) { const int ln = liveLine.load(); percLive = percLive && (ln == (int) LineRole::Harmony || ln == (int) LineRole::Other || ln < 0); }
        else if (tg == 4 && liveHasTuneNow) { bool low = false; for (int k : keys) if (chordHand(s.plan, k)) low = true; percLive = percLive && low; }   // 1.72.5: your tune alone doesn't fire it
        else if (tg == 2 && !plan->sections.empty() && (liveHasTuneNow = liveHasTune(s.song, *plan, section))) { bool low = false; for (int k : keys) if (k < s.plan.splitLive) low = true; percLive = percLive && low; }
    }
    auto energize = [energyMul, densityMul] (batuta::LiveCopy& x) {
        if (energyMul != 1.0f && x.count > 0) x.velocity = (uint8_t) std::clamp((int) std::lround(x.velocity * energyMul), 1, 127);
        if (densityMul != 1.0f && x.count > 0 && x.figure != batuta::kHold && x.figure != batuta::kHit) x.stepBeats = std::clamp(x.stepBeats * densityMul, 0.125f, 2.0f);
    };
    std::array<int, batuta::kOutputs> tuneLat; tuneLat.fill(-1);   // 1.18: how late each tune player's library speaks (ms)
    std::array<bool, batuta::kOutputs> toWrite {};
    for (int o = 0; o < batuta::kOutputs; ++o) {
        // 1.52: a crash is only the cymbals: everyone else goes on as they were (the key struck again for it read as a new
        // chord: the drums and the rest of the percussion fired with the crash)
        // 1.53: only the percussion stays out (the drums, timpani and the rest): the orchestra goes on as before, so the bass
        // still moves to your next low note after the crash (skipping everyone held it where it was)
        // 1.53: the percussion of the catalogue (mark tree, gong, triangle...) is filed under the cymbals too: none of it crashes
        if (crash > 0 && o < batuta::kDupBase && !(s.outputPart[(size_t) o] == Cy && s.outVersion[(size_t) o] >= 0)) {
            const int pp = s.outputPart[(size_t) o];
            const bool percLike = s.outVersion[(size_t) o] < 0 || pp < 0 || pp >= kParts || isDrum(pp) || pp == Ti || part(pp).family == Family::Percussion || part(pp).family == Family::Drums;
            if (percLike) continue;
        }
        bool lineOut = false;   // 1.9.6: a tune player (it lets go of the key you let go)
        batuta::LiveCopy c; c.serial = serial; c.count = 0; c.timing = (uint8_t) (recordingNow ? 1 : s.plan.liveTiming); c.swing = swingNow;   // 1.4.9: while you record, at once
        // a second track plays its instrument's lead where it shares it with the rhythm; its output keeps the rhythm
        const bool dupCh = o >= batuta::kDupBase, used = s.chanOf[(size_t) o] >= 0;
        bt::LiveRecipe orchR; bool orchH = false, orchSec = false;   // 1.78 (below)
        const Plan* use = plan;
        if (!dupCh && s.hasDup[(size_t) o]) use = plan == &s.live ? &s.liveR : plan == &s.plan ? &s.planR : plan;
        bool plays = used && !s.outSilent[(size_t) o] && (!dupCh || (section < (int) plan->sections.size() && sharedWithLead(*plan, plan->sections[(size_t) section], s.outputPart[(size_t) o])));
        if (plays && !dupCh) {   // 1.4: the percussion beyond the orchestra plays the song only; an instrument plays live on the version that plays it here
            const int ver = s.outVersion[(size_t) o];
            const int p = s.outputPart[(size_t) o];
            if (ver < 0) {   // percussion: what it plays in this section, on your chord
                plays = false;
                const int xi = o - kParts;
                const auto barIt = liveBar >= 0 ? s.percLiveBar.find(liveBar) : s.percLiveBar.end();
                const bool inLive = plan == &s.live || plan == &s.liveR;   // 1.5: PLAY IT, the LIVE column
                if (percLive && !keys.empty() && (plan == &s.plan || inLive || barIt != s.percLiveBar.end()) && (inLive || section < (int) s.percLive.size()) && xi >= 0 && xi < kMaxExtra) {
                    const auto& L = barIt != s.percLiveBar.end() ? barIt->second[(size_t) xi] : inLive ? s.percLiveLive[(size_t) xi] : s.percLive[(size_t) section][(size_t) xi];
                    if (L.on) {
                        c.seqLen = 0;
                        if (!L.tuned) { c.count = 1; c.pitches[0] = L.key; c.figure = batuta::kPulse; c.pat = L.pat; c.patLen = L.patLen;
                            if (L.seqLen > 0 && L.nKeys > 0) { c.count = L.nKeys; for (int i = 0; i < L.nKeys; ++i) c.pitches[i] = L.keys[i]; c.seqLen = L.seqLen; c.seqFromBar = 1; c.seqStep = 0.25f; for (int i = 0; i < 64; ++i) { c.seqMask[i] = L.seqMask[i]; c.seqDur[i] = 1; } } }   // 1.69.2
                        else {   // the chord you hold, in its range
                            std::vector<int> ps; for (int k : keys) { int q = k; while (q < L.low && q + 12 <= 127) q += 12; while (q > L.high && q - 12 >= 0) q -= 12; if (std::find(ps.begin(), ps.end(), q) == ps.end()) ps.push_back(q); }
                            std::sort(ps.begin(), ps.end());
                            const std::string id = L.id;
                            if (id == "xylophone" || id == "crotales") ps = {ps.back()};
                            if (id == "bassclarinet" || id == "contrabassoon") ps = {ps.front()};   // the bass winds: your lowest key
                            if (id == "tubularbells") ps = {ps.front()};
                            c.count = (uint8_t) std::min<size_t>(12, ps.size()); for (int i2 = 0; i2 < c.count; ++i2) c.pitches[i2] = (uint8_t) ps[(size_t) i2];
                            c.figure = id == "marimba" ? batuta::kBroken : id == "vibraphone" || id == "bassclarinet" || id == "contrabassoon" ? batuta::kHold : batuta::kPulse;
                            if (c.figure == batuta::kPulse) { c.pat = L.pat; c.patLen = L.patLen; }
                        }
                        c.stepBeats = c.figure == batuta::kBroken ? 0.5f : L.step;
                        c.velocity = (uint8_t) std::clamp((int) L.vel + (lastVelocity - 90) / 3, 1, 127);
                        energize(c);
                        {   // 1.9.5: the Mixer, live too: the PERC fader of the section's percussion (its idea on top, or its idea)
                            const int pk = s.extraPerc[(size_t) xi];
                            if (pk >= 0 && section < (int) plan->sections.size()) {
                                const auto& sc = plan->sections[(size_t) section]; const int mi = percOwner(*plan, sc, pk);
                                const IdeaTweak* t = mixTweak(*plan, &sc, mi);
                                const bool mixed = t != nullptr && t->mixed();
                                if (mixed || sc.busDb[3] != 0) c.level = (uint8_t) std::clamp(ccFromDb(std::clamp((mixed ? mixDb(*plan, &sc, mi, kPercMixBase + pk, false) : 0.0f) + sc.busDb[3], -120.0f, 4.0f)), 0, 127);   // 1.83: and the section's Percussion fader
                            }
                        }
                        {   // 1.9.2: no library of its own: the orchestra's glockenspiel, snare, toms or cymbals play it (if free)
                            const int so = s.percStandOut[(size_t) xi];
                            if (so >= 0 && so < batuta::kOutputs && !(liveNow[(size_t) so].serial == serial && liveNow[(size_t) so].count > 0)) {
                                batuta::LiveCopy x = c; const int sp = s.outputPart[(size_t) so];
                                if (L.tuned) for (int i2 = 0; i2 < x.count; ++i2) { int q = x.pitches[i2]; while (q < part(sp).low && q + 12 <= 127) q += 12; while (q > part(sp).high && q - 12 >= 0) q -= 12; x.pitches[i2] = (uint8_t) q; }
                                else { x.count = 1; x.pitches[0] = (uint8_t) std::max(0, part(sp).hits[0]); }
                                x.switchKind = 0xff; x.switch2Kind = 0xff; x.chan = 0;
                                if (shared != nullptr) batuta::writeLive(*shared, so, x);
                                liveNow[(size_t) so] = x;
                            }
                        }
                        goto settle;   // 1.9.4: like every player: unchanged, it keeps going (a key in the tune doesn't restart it)
                    }
                }
            }
            else if (p >= 0 && p < kParts && isDrum(p)) {   // 1.5: the orchestra's drums play their pattern live, on their key
                plays = false;
                const auto barIt = liveBar >= 0 ? s.drumLiveBar.find(liveBar) : s.drumLiveBar.end();
                const bool inLive = plan == &s.live || plan == &s.liveR;
                const Snapshot::PercLive* L = nullptr;
                if (o < kParts) {
                    if (barIt != s.drumLiveBar.end()) L = &barIt->second[(size_t) o];
                    else if (inLive) L = &s.drumLiveLive[(size_t) o];
                    else if (plan == &s.plan && section < (int) s.drumLive.size()) L = &s.drumLive[(size_t) section][(size_t) o];
                }
                if (percLive && !keys.empty() && L != nullptr && L->on) {
                    c.count = 1; c.pitches[0] = L->key; c.figure = batuta::kPulse; c.pat = L->pat; c.patLen = L->patLen; c.stepBeats = L->step;
                    c.seqLen = 0;
                    if (L->seqLen > 0 && L->nKeys > 0) { c.count = L->nKeys; for (int i = 0; i < L->nKeys; ++i) c.pitches[i] = L->keys[i]; c.seqLen = L->seqLen; c.seqFromBar = 1; c.seqStep = 0.25f; for (int i = 0; i < 64; ++i) { c.seqMask[i] = L->seqMask[i]; c.seqDur[i] = 1; } }   // 1.69.2
                    c.velocity = (uint8_t) std::clamp((int) L->vel + (lastVelocity - 90) / 3, 1, 127);
                    energize(c);
                    if (section < (int) plan->sections.size()) { int lv = levelFor(*plan, plan->sections[(size_t) section], p, 0, false, s.played(plan, section, p)); if (lv < 0) lv = addedDrumLevel(*plan, plan->sections[(size_t) section], p, s.played(plan, section, p)); if (lv >= 0) c.level = (uint8_t) std::clamp(lv, 0, 127); }   // 1.9.5: the Mixer, live (1.23: drums Batuta adds: PERC)
                    goto settle;   // 1.9.4: the same
                }
            }
            else if (p >= 0 && p < kParts) {
                const int who = plan == &s.live || plan == &s.liveR ? s.whoLive[(size_t) p] : section < (int) s.who.size() ? s.who[(size_t) section][(size_t) p] : 1;
                plays = ((who >> std::clamp(ver, 0, 3)) & 1) != 0;   // 1.40: a bit for each version that plays (doubling)
                if (s.plan.liveTarget == 3 && s.plan.liveVersion > 0 && p == s.plan.liveInstrument) plays = ver == s.plan.liveVersion;   // 1.82.8: one version only ("Violin I Solo")
            }
        }
        // 1.78 ORCHESTRATE, live: in a section you orchestrated, your keys go to your voices, each on its instruments
        // in its rhythm (your grid follows the chord you hold); instruments in no voice: the idea around it, or silent
        orchSec = plan == &s.plan && section < (int) s.voiceCentre.size() && !s.voiceCentre[(size_t) section].empty();
        if (!keys.empty() && !dupCh && used && !s.outSilent[(size_t) o] && plan == &s.plan && s.plan.liveTarget != 1 && (s.plan.liveTarget != 3 || s.magicPiano)
            && s.outVersion[(size_t) o] == 0 && section < (int) s.voiceCentre.size() && !s.voiceCentre[(size_t) section].empty()) {
            const int p = s.outputPart[(size_t) o];
            if (p >= 0 && p < kParts && !isDrum(p)) {
                orchR = orchLive(s.song, s.plan, section, p, keys, lastVelocity, hostIsPlaying ? beat : cursorNow.load(), s.voiceCentre[(size_t) section], orchH);
                if (orchH) plays = orchR.playing;
            }
        }
        if (s.magicPiano && orchSec && !orchH) plays = false;   // 1.78: recording as Orchestrate, in a section you orchestrated: no piano on top
        if (!keys.empty() && !plan->sections.empty() && plays) {   // 1.2: a new song (no sections yet) plays live too
            const int p = s.outputPart[(size_t) o];
            const float build = s.plan.liveWheel >= 1 && liveWheel >= 0 ? liveWheel / 127.0f : s.plan.liveBuild;   // the mod wheel (build mode) or the Build knob
            auto r = orchH ? orchR : liveRecipe(s.song, *use, section, p, keys, lastVelocity, build, s.plan.liveTarget, s.plan.liveTarget == 3 ? s.plan.liveInstrument : liveLine.load(), focus);
            bool fromFlourish = false;
            if (!orchH && (!r.playing || flourishAllTheTime(*use, section)) && !dupCh) {   // 1.9.6: the flourish, live (1.57: "all the time" in place of the part, as the playback)
                auto f = liveFlourish(s.song, *use, section, p, keys, lastVelocity, s.plan.liveTarget, liveLine.load());
                if (f.playing) { r = f; fromFlourish = true; } }
            lineOut = r.line;
            if (r.line && tuneKey) retrigger[(size_t) o] = true;
            if (r.line && tuneKey && r.fresh >= 0) restrike[(size_t) o] = r.fresh;
            if (r.playing && r.chordal && !dupCh && liveNow[(size_t) o].count > 0 && liveNow[(size_t) o].serial != 0
                && (r.figure == Figure::Sustain || r.figure == Figure::Swell || r.figure == Figure::Tremolo || r.figure == Figure::Pulse || r.figure == Figure::Hits)) {   // 1.9.7: voice leading
                std::vector<int> prevP; for (int i = 0; i < liveNow[(size_t) o].count; ++i) prevP.push_back(liveNow[(size_t) o].pitches[i]);
                r.pitches = voiceLead(prevP, r.pitches, part(p).low, part(p).high);
            }
            if (r.playing) {
                c.count = (uint8_t) std::min<size_t>(12, r.pitches.size());
                for (int i = 0; i < c.count; ++i) c.pitches[i] = (uint8_t) r.pitches[(size_t) i];
                c.velocity = (uint8_t) r.velocity;
                switch (r.figure) {
                    case Figure::Pulse: c.figure = batuta::kPulse; break;
                    case Figure::ArpUp: c.figure = batuta::kArpUp; break;
                    case Figure::ArpDown: c.figure = batuta::kArpDown; break;
                    case Figure::ArpUpDown: c.figure = batuta::kArpUpDown; break;
                    case Figure::ArpDownUp: c.figure = batuta::kArpDownUp; break;     // 1.4.3
                    case Figure::ArpThirds: c.figure = batuta::kArpThirds; break;
                    case Figure::ArpFourths: c.figure = batuta::kArpFourths; break;
                    case Figure::ArpRandom: c.figure = batuta::kArpRandom; break;
                    case Figure::ArpPedal: c.figure = batuta::kArpPedal; break;
                    case Figure::ArpInOut: c.figure = batuta::kArpInOut; break;
                    case Figure::ScaleWave: c.figure = batuta::kScaleWave; break;   // 1.67
                    case Figure::Turns: c.figure = batuta::kTurns; break;
                    case Figure::Cascade: c.figure = batuta::kCascade; break;
                    case Figure::Sighs: c.figure = batuta::kSighs; break;
                    case Figure::Broken: c.figure = batuta::kBroken; break;
                    case Figure::Alberti: c.figure = batuta::kAlberti; break;
                    case Figure::Ostinato: c.figure = batuta::kOstinato; break;
                    default: c.figure = batuta::kHold; break;
                }
                c.stepBeats = (float) rateBeats(r.rate);
                energize(c);
                c.pat = (uint32_t) r.pat; c.patLen = (uint8_t) r.patLen; c.contour = (uint8_t) r.contour;
                c.seqLen = 0; c.seqAcc = 0;
                if (!r.seqMask.empty() && r.seqMask.size() <= 64 && !fromFlourish) {   // 1.69.2: the playback's own notes, step by step
                    c.seqLen = (uint8_t) r.seqMask.size(); c.seqFromBar = orchH || r.seqOnBar ? 1 : 0; c.seqStep = (float) r.seqStep; c.seqAcc = r.seqAcc;   // 1.78: your grid, on the bar
                    for (size_t i = 0; i < r.seqMask.size(); ++i) { c.seqMask[i] = r.seqMask[i]; c.seqDur[i] = r.seqDur[i]; }
                }
                if (c.seqLen == 0 && !r.line && !r.exactKeys && !fromFlourish && !dupCh && p >= 0 && p < kParts) {   // 1.56: as the song plays it here (rhythm, notes at once)
                    const bool inLiveCol = plan == &s.live || plan == &s.liveR;
                    const auto barT = liveBar >= 0 ? s.partLiveBar.find(liveBar) : s.partLiveBar.end();
                    const Snapshot::PartLive* T = barT != s.partLiveBar.end() ? &barT->second[(size_t) p] : inLiveCol ? &s.partLiveLive[(size_t) p] : section >= 0 && section < (int) s.partLive.size() ? &s.partLive[(size_t) section][(size_t) p] : nullptr;
                    if (T != nullptr && T->on) {
                        std::vector<int> ck; for (int k : keys) if (chordHand(s.plan, k)) ck.push_back(k);   // the chord you hold (below the split)
                        applyWritten(c, *T, ck, r.chordal);
                    }
                }
                // 1.2: notes at the same time (a held or repeated chord, not an arpeggio): legato off, divisi on
                // 1.18: a tune you play legato (two keys overlapping for a moment) is still a line: not a chord
                // 1.69.9: As it is plays your keys: a chord you hold is a chord (Sustain), not a tune (Legato, one note at a time
                // in most libraries, so only one of your chord's notes sounded). Only one new key over one still held is a
                // tune played legato
                const bool asIsChord = r.asIs && c.count > 1 && !(liveNow[(size_t) o].count == 1 && c.count == 2 && (c.pitches[0] == liveNow[(size_t) o].pitches[0] || c.pitches[1] == liveNow[(size_t) o].pitches[0]));
                const bool together = asIsChord || (!r.line && c.count > 1 && c.figure != batuta::kArpUp && c.figure != batuta::kArpDown && c.figure != batuta::kArpUpDown && c.figure != batuta::kBroken && c.figure != batuta::kAlberti && c.figure != batuta::kOstinato && c.figure < batuta::kArpDownUp);
                // 1.11: sustain or legato follows your playing. A chord plays sustain, your tune (one note at a time) plays legato:
                // by the library's own key switches when it has one for each, else by its legato CC
                Art want = r.art;
                if (s.hasMap[(size_t) o]) {   // 1.18: a chord always plays sustain (a legato patch plays one note at a time)
                    const auto& m = s.outputMap[(size_t) o];
                    if (together && want == Art::Legato && legatoBySwitch(m)) want = Art::Sustain;
                    else if (!r.artMine && !together && r.line && want == Art::Sustain && (legatoBySwitch(m) || legatoByCC(m))) want = Art::Legato;   // Auto: your tune plays legato (your Sustain stays Sustain)
                }
                if (s.hasMap[(size_t) o] && want != Art::Auto) {
                    const auto& m = s.outputMap[(size_t) o];
                    const Art a = fallbackArt(m, want);
                    std::vector<Event> sw; switchEvents(m, a, 0, sw);
                    // 1.4.6: the articulation's key first, then a second key with it (the legato on / off key by velocity)
                    std::stable_sort(sw.begin(), sw.end(), [&m, a] (const Event& x, const Event& y) { const int k = m.value[(size_t) a]; return (x.data1 == k) > (y.data1 == k); });
                    if (!sw.empty()) { c.switchKind = sw[0].kind; c.switchData1 = sw[0].data1; c.switchData2 = sw[0].data2; }
                    if (sw.size() > 1) { c.switch2Kind = sw[1].kind; c.switch2Data1 = sw[1].data1; c.switch2Data2 = sw[1].data2; }
                    if (m.by == SwitchBy::Channel && a != Art::Auto) c.chan = (uint8_t) std::clamp(m.value[(size_t) a], 0, 15);
                }
                if (r.line && s.hasMap[(size_t) o]) {   // 1.18: how late this articulation sounds in its library (Backstage's timing): the tune's players are lined up below
                    const auto& m = s.outputMap[(size_t) o];
                    const Art a = want == Art::Auto ? Art::Sustain : fallbackArt(m, want);
                    const bool leg = (a == Art::Legato || (legatoByCC(m) && want == Art::Legato)) && !together;
                    const bool trans = leg && liveNow[(size_t) o].count > 0 && liveNow[(size_t) o].figure == batuta::kHold;
                    int ms = m.earlyMs[(size_t) a];
                    if (trans) { ms = m.earlyMs[(size_t) Art::Legato]; if (!m.legatoZones.empty()) { ms = m.legatoZones.back().earlyMs; for (auto& z : m.legatoZones) if (c.velocity <= z.upTo) { ms = z.earlyMs; break; } } }
                    else if (leg) ms = m.firstEarlyMs >= 0 ? m.firstEarlyMs : m.earlyMs[(size_t) Art::Sustain];
                    tuneLat[(size_t) o] = std::clamp(ms, 0, 600);
                }
                if (s.hasMap[(size_t) o]) {   // 1.2: the library's controls, by CC
                    const auto& m = s.outputMap[(size_t) o];
                    const bool leg = want == Art::Legato && !together;   // legato: one note at a time (a chord plays with it off, as in the written part)
                    int k = 0;
                    auto put = [&] (int cc, int v) { if (cc >= 0 && cc < 128 && k < 3) { c.ctlCC[k] = (uint8_t) cc; c.ctlVal[k] = (uint8_t) std::clamp(v, 0, 127); ++k; } };
                    if (legatoByCC(m)) put(m.legatoCC, leg ? m.legatoOn : m.legatoOff);   // 1.11: one key for both: legato by its CC (its own keys: by key)
                    if (leg && m.speedCC >= 0) {   // how fast you play: the time between your last two key presses
                        int64_t a1 = -1, a2 = -1;
                        for (int key = 0; key < 128; ++key) { const int64_t t = pressAt[(size_t) key]; if (t > a1) { a2 = a1; a1 = t; } else if (t > a2) a2 = t; }
                        const double pace = a2 > 0 && getSampleRate() > 0 ? (double) (a1 - a2) / getSampleRate() : 1.0;
                        const double fast = std::clamp((0.6 - pace) / 0.45, 0.0, 1.0);
                        put(m.speedCC, (int) std::lround(m.speedSlow + (m.speedFast - m.speedSlow) * fast));
                    }
                    if (m.divisiCC >= 0) put(m.divisiCC, (m.divisiMode == 1 || (m.divisiMode == 0 && together)) ? m.divisiOn : m.divisiOff);
                }
                {   // 1.2 Mixer: the volume (CC7) of the idea this track plays here, its shorts as that idea sets them
                    const int mode = dupCh ? 2 : (use == &s.liveR || use == &s.planR) ? 1 : 0;
                    const Art a = s.hasMap[(size_t) o] && want != Art::Auto ? fallbackArt(s.outputMap[(size_t) o], want) : want;
                    const bool shortNote = a == Art::Staccato || a == Art::Spiccato || a == Art::Pizzicato || a == Art::Marcato;
                    int lv = section < (int) use->sections.size() ? levelFor(*use, use->sections[(size_t) section], p, mode, shortNote, s.played(use, section, p)) : -1;
                    if (shared != nullptr && section < (int) use->sections.size()) {   // 1.9.9: your wheel's range for this instrument in this section
                        const Cell& u = use->sections[(size_t) section].cells[(size_t) p];
                        shared->wheelLo[o].store((uint8_t) u.wheelLo, std::memory_order_relaxed); shared->wheelHi[o].store((uint8_t) (u.wheelSet() ? std::max(1, u.wheelHi) : 0), std::memory_order_relaxed);
                        if (!u.wheelSet()) shared->wheelLo[o].store(0, std::memory_order_relaxed);
                    }
                    if (lv >= 0 || s.songLevels[(size_t) o]) c.level = (uint8_t) std::clamp(lv < 0 ? ccFromDb(0) : lv, 0, 127);   // 1.62: 0 dB is CC7 100 (127 was +4 dB)
                    if (fromFlourish && section < (int) use->sections.size()) {   // 1.52: the Mixer's flourish fader, live too (it was only in the song)
                        const int f = use->sections[(size_t) section].flourish;
                        const auto it = f >= 0 ? s.plan.flourishDb.find(f) : s.plan.flourishDb.end();
                        const float fdb = std::clamp((it != s.plan.flourishDb.end() ? it->second : 0.0f) + use->sections[(size_t) section].busDb[2], -120.0f, 4.0f);   // 1.83: and the section's Flourish fader
                        if (fdb != 0) { c.level = (uint8_t) std::clamp(ccFromDb(fdb), 0, 127); c.velocity = fdb <= -59.0f ? (uint8_t) 0 : (uint8_t) std::clamp((int) std::lround(c.velocity * std::pow(10.0, fdb / 40.0)), 1, 127); if (c.velocity == 0) c.count = 0; }   // 1.53: softer too (and silent at the bottom)
                    }
                }
            }
        }
        // the cymbals crash, struck once at your velocity and left to ring
        if (crash > 0 && !dupCh && s.outputPart[(size_t) o] == Cy && s.outVersion[(size_t) o] >= 0) {
            c.count = 1; c.pitches[0] = (uint8_t) std::clamp(s.crashNote[(size_t) o], 0, 127);
            c.velocity = (uint8_t) std::clamp(crash, 1, 127); c.figure = batuta::kHit; c.timing = 1; c.stepBeats = 1.0f;
            liveNow[(size_t) o] = c;
            if (shared != nullptr) batuta::writeLive(*shared, o, c);
            continue;
        }
        // a player whose notes didn't change keeps going: a new note in the tune doesn't restart
        // the accompaniment, only a new chord under it does (a chord let go and played again does too)
        settle:
        if (o < (int) s.outFit.size() && s.outFit[(size_t) o].set && !(s.outputPart[(size_t) o] >= 0 && s.outputPart[(size_t) o] < kParts && isDrum(s.outputPart[(size_t) o]))) {   // 1.15: the library's own keys, live too
            const auto& F = s.outFit[(size_t) o];
            for (int i = 0; i < c.count; ++i) { int n = c.pitches[i] + 12 * F.oct; if (F.hi - F.lo >= 11) { while (n < F.lo) n += 12; while (n > F.hi) n -= 12; } c.pitches[i] = (uint8_t) std::clamp(n, 0, 127); }
        }
        if (holdChord && !lineOut && c.count > 0 && liveNow[(size_t) o].count > 0) continue;   // 1.9.6: the chord stays as it was
        {
            const auto& w = liveNow[(size_t) o];
            bool same = c.count > 0 && w.count == c.count && w.figure == c.figure && w.chan == c.chan && w.swing == c.swing && std::abs(w.stepBeats - c.stepBeats) < 1e-6 && w.pat == c.pat && w.patLen == c.patLen && w.contour == c.contour
                        && w.switchKind == c.switchKind && w.switchData1 == c.switchData1 && w.switchData2 == c.switchData2
                        && w.switch2Kind == c.switch2Kind && w.switch2Data1 == c.switch2Data1 && w.switch2Data2 == c.switch2Data2;
            // 1.9.4: the library's controls (legato speed follows how fast you play the tune) don't restart a player whose notes are the same
            for (int i = 0; same && i < c.count; ++i) same = w.pitches[i] == c.pitches[i];
            same = same && w.seqLen == c.seqLen && (c.seqLen == 0 || (std::memcmp(w.seqMask, c.seqMask, sizeof(uint16_t) * c.seqLen) == 0 && std::abs(w.seqStep - c.seqStep) < 1e-6));   // 1.69.2
            const bool scaleFig = c.figure == batuta::kArpThirds || c.figure == batuta::kArpFourths || (c.figure >= batuta::kScaleWave && c.figure <= batuta::kSighs);
            if (same && scaleFig && liveChordSig[(size_t) o] != chordSig) same = false;   // 1.67: a new chord: from its first step again
            if (same && !retrigger[(size_t) o]) {
                if (w.level != c.level) {   // 1.2: only the volume changed (the Mixer): the same notes, the new CC7
                    liveNow[(size_t) o].level = c.level;
                    if (shared != nullptr) batuta::writeLive(*shared, o, liveNow[(size_t) o]);
                }
                continue;
            }
        }
        // 1.61: a second voice under a new note of the tune plays its note again, even the same pitch it already plays (the
        // playback writes a note under each note of the tune). A held note isn't struck again on its own, so first the
        // slot without it (that note ends), then with it (it starts)
        if (restrike[(size_t) o] >= 0 && restrike[(size_t) o] < c.count && c.figure == batuta::kHold && liveNow[(size_t) o].count > 0 && shared != nullptr) {
            const uint8_t fp = c.pitches[restrike[(size_t) o]];
            auto& w = liveNow[(size_t) o];
            bool sounding = false; for (int i = 0; i < w.count; ++i) sounding |= w.pitches[i] == fp;
            if (sounding) {
                batuta::LiveCopy x = w; x.count = 0;
                for (int i = 0; i < w.count; ++i) if (w.pitches[i] != fp) x.pitches[x.count++] = w.pitches[i];
                if (x.count > 0) { x.serial = liveSerial.fetch_add(1) + 1; batuta::writeLive(*shared, o, x); }
                else { x.serial = liveSerial.fetch_add(1) + 1; x.count = 0; batuta::writeLive(*shared, o, x); }
            }
        }
        liveNow[(size_t) o] = c;
        liveChordSig[(size_t) o] = chordSig;
        toWrite[(size_t) o] = true;
    }
    {   // 1.18: the tune's players sound together: each library's articulation takes its own time to speak (a legato
        // transition is slower than a sustain), so the quicker ones wait for the slowest by the difference (Backstage's timing)
        int slowest = -1, players = 0;
        for (int o = 0; o < batuta::kOutputs; ++o) if (tuneLat[(size_t) o] >= 0 && liveNow[(size_t) o].count > 0) { slowest = std::max(slowest, tuneLat[(size_t) o]); ++players; }
        for (int o = 0; o < batuta::kOutputs; ++o) {
            if (!toWrite[(size_t) o]) continue;
            auto& w = liveNow[(size_t) o];
            w.delayMs = (uint16_t) (players >= 2 && tuneLat[(size_t) o] >= 0 && w.count > 0 ? std::clamp(slowest - tuneLat[(size_t) o], 0, 600) : 0);
            if (shared != nullptr) batuta::writeLive(*shared, o, w);
        }
    }
    {   // 1.4.11: for the report: how many outputs play live now, for how many keys
        int n = 0; for (auto& w : liveNow) n += w.count > 0;
        if (n != liveOutsWas) { liveOutsWas = n; logEv(evLiveOuts, n, (int) keys.size(), section); }
    }
}

// a short wooden tick: higher on the bar's first beat
void BatutaProcessor::renderClick(juce::AudioBuffer<float>& buffer, int n) {
    if (clickStart < 0 && clickEnv < 1e-4f) return;
    const float decay = (float) std::exp(-1.0 / (0.018 * std::max(1.0, rate)));
    for (int i = 0; i < n; ++i) {
        if (i == clickStart) { clickEnv = 1; clickPhase = 0; clickInc = (float) (juce::MathConstants<double>::twoPi * (clickAccent ? 1760.0 : 1245.0) / std::max(1.0, rate)); clickStart = -1; }
        if (clickEnv < 1e-4f) continue;
        const float v = std::sin(clickPhase) * clickEnv * (clickAccent ? 0.32f : 0.24f);
        clickPhase += clickInc; clickEnv *= decay;
        for (int c = 0; c < std::min(buffer.getNumChannels(), std::max(1, getMainBusNumOutputChannels())); ++c) buffer.addSample(c, i, v);
    }
    if (clickStart >= n) clickStart -= n; else clickStart = -1;
}

void BatutaProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    buffer.clear();
    out.clear();
    const int n = buffer.getNumSamples();
    if (shared != nullptr) shared->batutaAliveNs.store(batuta::nowNs(), std::memory_order_relaxed);
    if (auto* t = sdl::openTransport()) {   // 1.27: where Batuta plays on its own (Logic stopped), for Synthfonía
        const bool pv = !hostPlaying() && previewing();
        if (pv) { t->beat.store(previewBeat()); t->bpm.store(transBpm.load(std::memory_order_relaxed)); t->stampNs.store(sdl::transportNowNs(), std::memory_order_release); t->previewing.store(1, std::memory_order_release); }
        else if (transWas) t->previewing.store(0, std::memory_order_release);   // only the one that played says it stopped
        transWas = pv;
    }
    bool snapNew = false;
    { const juce::SpinLock::ScopedTryLockType l(snapLock); if (l.isLocked() && nextSnap) { snap = nextSnap; nextSnap.reset(); snapNew = true; } }
    if (!snap) { midi.clear(); return; }
    const Snapshot& s = *snap;
    {   // 1.4.8: your keyboard as Logic gives it to Batuta's track, and as it reaches armed Link tracks (they hand it over):
        // one keyboard, each key once
        const uint64_t nowK = batuta::nowNs();
        juce::MidiBuffer merged;
        auto take = [&] (const juce::MidiMessage& m, int pos, bool direct) {
            if (m.isAllNotesOff() || m.isAllSoundOff()) { dHeld.fill(0); logEv(evAllOff, direct ? 1 : 2); }
            if (m.isNoteOnOrOff()) {
                const int k = m.getNoteNumber() & 127;
                const uint8_t src = direct ? 1 : 2;
                if (m.isNoteOn()) {
                    if (dHeld[(size_t) k] && dHeld[(size_t) k] != src && nowK - dOnNs[(size_t) k] < 150000000ull) { logEv(evDupDropped, k, 1); return; }   // the same key from the other way
                    dHeld[(size_t) k] = src; dOnNs[(size_t) k] = nowK;
                    if (direct && shared != nullptr) { shared->keyNs[k].store(nowK, std::memory_order_relaxed); shared->anyKeyNs.store(nowK, std::memory_order_relaxed); }
                } else {
                    if (!dHeld[(size_t) k] && dOffSrc[(size_t) k] != src && nowK - dOffNs[(size_t) k] < 150000000ull) { logEv(evDupDropped, k, 0); return; }   // let go of already, the other way
                    dOffSrc[(size_t) k] = src;
                    dHeld[(size_t) k] = 0; dOffNs[(size_t) k] = nowK;
                }
                if (m.isNoteOn()) logEv(direct ? evKeyOn : evLinkKeyOn, k, m.getVelocity(), m.getChannel());
                else logEv(direct ? evKeyOff : evLinkKeyOff, k, 0, m.getChannel());
            }
            merged.addEvent(m, pos);
        };
        if (shared != nullptr) {
            const uint32_t w = shared->keyInWrite.load(std::memory_order_acquire);
            if (!keyInStarted) { keyInRead = w; keyInStarted = true; }
            if (w - keyInRead > (uint32_t) batuta::Shared::kKeyIn) keyInRead = w - (uint32_t) batuta::Shared::kKeyIn;
            for (; keyInRead != w; ++keyInRead) {
                auto& kin = shared->keyIn[keyInRead % (uint32_t) batuta::Shared::kKeyIn];
                if (kin.seq.load(std::memory_order_acquire) != keyInRead + 1) break;   // being written: next block
                const uint8_t st = kin.status, d1 = kin.d1, d2 = kin.d2;
                const int ty = st & 0xF0;
                if (ty == 0x90 || ty == 0x80 || ty == 0xB0 || ty == 0xE0) take(juce::MidiMessage(st, d1, d2), 0, false);
            }
        }
        for (const auto meta : midi) take(meta.getMessage(), meta.samplePosition, true);
        midi.swapWith(merged);
    }

    bool isPlaying = false, isRecording = false; double ppq = 0, bpm = s.song.bpm;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            hostPos = *pos;   // 1.5: for the instruments inside Batuta
            isPlaying = pos->getIsPlaying() || pos->getIsRecording();
            isRecording = pos->getIsRecording();
            if (auto v = pos->getPpqPosition()) ppq = *v;
            if (auto b = pos->getBpm()) { if (isPlaying) bpm = *b; hostTempoAny.store(*b, std::memory_order_relaxed); }
            // 1.56: Logic stopped: live keeps the song's tempo (the same clock as REC and Batuta's playback; live ran at Logic's)
            if (isPlaying) {
                if (auto ts = pos->getTimeSignature()) { hostNum.store(ts->numerator, std::memory_order_relaxed); hostDen.store(ts->denominator, std::memory_order_relaxed); }
                if (auto lb = pos->getPpqPositionOfLastBarStart()) hostBarPpq.store(*lb, std::memory_order_relaxed);
                hostTempo.store(bpm, std::memory_order_relaxed);
                // 1.65: every pass of the DAW is listened to (not only LEARN TEMPO MAP): a tempo change you make there reaches
                // Batuta's own playback too (before, it played the song at its old tempo while you edited)
                if (!hostWasPlayingA && !learningTempo.load(std::memory_order_relaxed)) { heardCount.store(0, std::memory_order_relaxed); lastHeardBeat = -1e9; }
                {
                    const double b = ppq - s.startBeat;
                    const int i = heardCount.load(std::memory_order_relaxed);
                    if (i < (int) heardTempo.size() && (b >= lastHeardBeat + 0.25 || b < lastHeardBeat - 1.0)) {
                        heardTempo[(size_t) i] = {(float) b, (float) bpm}; lastHeardBeat = b;
                        heardCount.store(i + 1, std::memory_order_release);
                    }
                }
            }
            hostWasPlayingA = isPlaying;
        }
    double beat = ppq - s.startBeat;
    // Batuta's own playback while Logic is stopped
    const bool prev = !isPlaying && shared != nullptr && shared->previewOn.load();
    if (prev && anchorPreview.exchange(false)) shared->previewStartNs.store(batuta::nowNs());   // 1.9.4: beat 1 of the count-in is this block's first sample
    if (prev) { beat = previewBeat(); bpm = batuta::tempoAtBeat(*shared, beat, s.song.bpm); }
    if (prev != previewWas) { for (auto& p : players) p.reset(); previewWas = prev; }
    {   const bool running = isPlaying || prev;   // 1.69.3: the song starts (Logic or Batuta's playback): live starts fresh too, as the playback does
        if (running && !liveRunWas) bt::resetLiveMemory();
        liveRunWas = running; }
    // 1.2: REC's count-in and click, Batuta's own sound on its track. The count-in is Batuta's playback starting
    // `countIn` beats early: the clicks come from the same clock as the music and the recording, beat by beat
    const double recStart = recFrom.load(std::memory_order_relaxed);
    {
        const bool counting = prev && captureArmed.load(std::memory_order_relaxed) && beat < recStart - 1e-6;
        countInLeftBeats.store(counting ? std::max(1, (int) std::ceil(recStart - beat - 1e-6)) : 0, std::memory_order_relaxed);
        if (prev && captureArmed.load(std::memory_order_relaxed) && (counting || s.plan.click)) {
            const double bps = std::max(20.0, bpm) / 60.0 / std::max(1.0, rate);
            const double grace = 0.06 * std::max(20.0, bpm) / 60.0;   // a beat passed a moment ago (the start) still clicks, now (1.9.4: 60 ms, not 15)
            for (double k = std::ceil(beat - grace - 1e-9); k < beat + n * bps; k += 1.0) {
                const int at = std::max(0, (int) std::lround((k - beat) / bps));
                if (at >= n) continue;
                tlog(1, k, beat, at, n, prev);
                if (k < recStart - 1e-6) startClick(at, std::abs(k - (recStart - std::max(1, s.plan.countIn))) < 1e-4);   // the count: the first one higher
                else if (s.plan.click) startClick(at, std::abs(s.song.barStart(s.song.barAt(k + 1e-6)) - k) < 1e-4);
            }
        }
        renderClick(buffer, n);
    }

    // ---- your keys: learn, or arrange live
    const int window = juce::jmax(1, (int) (rate * 0.008));   // 8 ms: a chord's keys together, a tune's notes at once
    if (s.plan.pedalUse != 2 && pianoPedal > 0) { pianoPedal = 0; if (shared != nullptr) for (int o = 0; o < kParts; ++o) shared->livePedal[o].store(0, std::memory_order_relaxed); }
    if (shared != nullptr) shared->liveWheelCC.store((uint8_t) s.plan.liveWheelCC, std::memory_order_relaxed);   // 1.38
    if (const int kw = knobWheel.exchange(-1); kw >= 0) {   // the Dynamics knob: as if you moved the mod wheel
        liveWheel = kw;
        const int mode = s.plan.liveWheel;
        if (shared != nullptr) { shared->liveCC1.store(mode == 1 ? -1 : kw); shared->liveWheelCC.store((uint8_t) s.plan.liveWheelCC); }
        if (mode >= 1) { const int stage = liveBuildStage(kw / 127.0f); if (stage != lastStage) { lastStage = stage; pendingAt = 0; wheelOnly = true; } }
    }
    // recording into the sketch: Logic records on Batuta's track, or Batuta's REC is on while Logic or Batuta plays
    const bool recNow = (isPlaying && !prev && (isRecording || captureArmed.load(std::memory_order_relaxed))) || (prev && captureArmed.load(std::memory_order_relaxed));
    recordingNow = recNow;   // 1.4.9: what you play sounds at once while you record (no waiting for the figure's next note)
    {   // recording starts: where your wheel already is (the take's dynamics start from it)
        const bool rec = recNow && !(prev && beat < recStart - 0.25);   // after the count-in
        if (rec && !recWas && liveWheel >= 0 && !(prev && beat < recStart - 0.25)) {
            int a, as, b, bs; recFifo.prepareToWrite(1, a, as, b, bs);
            if (as > 0) { recBuf[(size_t) a] = {std::max(beat, prev ? recStart : -1.0e9), (uint8_t) 255, (uint8_t) liveWheel, false}; recFifo.finishedWrite(1); }
        }
        recWas = rec;
    }
    if (tapReset.exchange(false)) { tapOffs.clear(); tapOffs.reserve(16); }
    for (const auto meta : midi) {
        auto m = meta.getMessage();
        if (m.isNoteOnOrOff() || m.isController() || m.isPitchWheel() || m.isAllNotesOff()) klog(m, beat + (double) meta.samplePosition / rate * bpm / 60.0, (double) (sampleClock + meta.samplePosition) / std::max(1.0, rate), isPlaying, prev);   // 1.9.7: for a replayable report
        if (tapping.load(std::memory_order_relaxed) > 0 && (m.isNoteOn() || m.isNoteOff())) {   // 1.4.6: you tap along with the song: how far behind the beat you land
            if (m.isNoteOn()) {
                const double at = beat + ((double) meta.samplePosition - 2.0 * n) / rate * bpm / 60.0;
                const double off = (at - std::floor(at + 0.25)) * 60.0 / std::max(20.0, bpm) * 1000.0;   // up to 3/4 of a beat late, 1/4 early
                tapOffs.push_back(off);
                if (tapping.fetch_sub(1) == 1) {
                    std::vector<double> v(tapOffs.begin() + std::min<size_t>(2, tapOffs.size()), tapOffs.end());   // the first two taps: finding the beat
                    if (v.empty()) v = tapOffs;
                    std::sort(v.begin(), v.end());
                    tapResultMs.store(std::clamp((int) std::lround(v[v.size() / 2]), 0, 1000));
                }
            }
            continue;   // taps aren't played or recorded
        }
        // (1.4.8: the Links learn which keys Batuta heard itself when your keyboard comes in, above)
        if (learnOutput.load() >= 0) {
            if (m.isNoteOn()) { learnedD1.store(m.getNoteNumber()); learnedD2.store(m.getVelocity()); learnedKind.store(0); }
            else if (m.isController()) { learnedD1.store(m.getControllerNumber()); learnedD2.store(m.getControllerValue()); learnedKind.store(1); }
            continue;
        }
        // while Logic records (or REC is on and Logic plays): what you play goes into the sketch,
        // with LIVE on or off (the switch keys, if you set them, aren't recorded)
        const bool switchKey = (s.plan.switchKeys >= 0 && (m.isNoteOn() || m.isNoteOff()) && m.getNoteNumber() >= s.plan.switchKeys && m.getNoteNumber() < s.plan.switchKeys + 12)
                            || (s.plan.fxKeys >= 0 && (m.isNoteOn() || m.isNoteOff()) && m.getNoteNumber() >= s.plan.fxKeys && m.getNoteNumber() < s.plan.fxKeys + 12);   // 1.68: the effect keys aren't recorded either
        // 1.13: your keys in the song's key (the white keys are its notes, or each key goes to the nearest one). What you
        // hear, what's recorded and what One finger builds its chord on are the notes of the key; a key lets go of the
        // note it started, even if the key changed meanwhile
        if (!switchKey && (m.isNoteOn() || m.isNoteOff())) {
            const int k = m.getNoteNumber();
            if (m.isNoteOn() && s.plan.whiteKeys > 0) {
                const int bar = s.song.barAt(std::max(0.0, isPlaying ? beat + (double) meta.samplePosition / rate * bpm / 60.0 : cursorNow.load()));
                const int to = whiteKeyNote(s.song, bar, k, s.plan.whiteKeys);
                if (whiteTo[(size_t) k] >= 0) --whiteRefs[(size_t) whiteTo[(size_t) k]];
                whiteTo[(size_t) k] = (int16_t) to; ++whiteRefs[(size_t) to];
                if (to != k) m = juce::MidiMessage::noteOn(m.getChannel(), to, m.getVelocity());
            } else if (m.isNoteOff() && whiteTo[(size_t) k] >= 0) {
                const int to = whiteTo[(size_t) k]; whiteTo[(size_t) k] = -1;
                if (--whiteRefs[(size_t) to] > 0) continue;   // another key you hold plays this note too: it keeps sounding
                whiteRefs[(size_t) to] = 0;
                if (to != k) m = juce::MidiMessage::noteOff(m.getChannel(), to);
            }
        }
        if (recNow && !switchKey && (m.isNoteOn() || m.isNoteOff())) {
            // 1.2: you play to what you hear, a sound card's round trip after Batuta made it (out, then your key back in):
            // that much earlier, plus what you set in REC's menu
            double at = beat + ((double) meta.samplePosition - 2.0 * n) / rate * bpm / 60.0 - s.plan.recEarlyMs / 1000.0 * bpm / 60.0;
            if (m.isNoteOn()) tlog(2, at, beat, meta.samplePosition, n, prev);
            if (prev && at < recStart) {   // the count-in: not recorded (a note a 16th early belongs to the first beat)
                // 1.56: "early" as you played it: the corrections above (the sound card's round trip, Takes land late?) don't
                // count against you. A note a hair before the first beat was dropped once they were added. And never
                // less than a quarter of a second
                const double slack = std::max(0.25, 0.25 * bpm / 60.0) + ((2.0 * n) / rate + s.plan.recEarlyMs / 1000.0) * bpm / 60.0;
                if (at < recStart - slack) continue;
                at = recStart;
            }
            int a, as, b, bs; recFifo.prepareToWrite(1, a, as, b, bs);
            if (as > 0) { recBuf[(size_t) a] = {at, (uint8_t) m.getNoteNumber(), (uint8_t) (m.isNoteOn() ? m.getVelocity() : 0), m.isNoteOn()}; recFifo.finishedWrite(1); }
        }
        // 1.69.1: an effect key while recording goes into the take too (as 200 + the effect), and from it into the song
        if (recNow && s.plan.fxKeys >= 0 && (m.isNoteOn() || m.isNoteOff()) && m.getNoteNumber() >= s.plan.fxKeys && m.getNoteNumber() < s.plan.fxKeys + 12) {
            double at = beat + ((double) meta.samplePosition - 2.0 * n) / rate * bpm / 60.0 - s.plan.recEarlyMs / 1000.0 * bpm / 60.0;
            if (!(prev && at < recStart - 0.25)) {
                at = std::max(at, prev ? recStart : at);
                int a, as, b, bs; recFifo.prepareToWrite(1, a, as, b, bs);
                if (as > 0) { recBuf[(size_t) a] = {at, (uint8_t) (200 + m.getNoteNumber() - s.plan.fxKeys), (uint8_t) (m.isNoteOn() ? m.getVelocity() : 0), m.isNoteOn()}; recFifo.finishedWrite(1); }
            }
        }
        if (!liveOn.load()) continue;
        // your sustain pedal as the pianos' sustain: it goes to the piano outputs only
        if (m.isController() && m.getControllerNumber() == 64 && s.plan.pedalUse == 2) {
            pianoPedal = m.getControllerValue();
            if (shared != nullptr) for (int o = 0; o < kParts; ++o) shared->livePedal[o].store(isPiano(s.outputPart[(size_t) o]) ? pianoPedal : 0, std::memory_order_relaxed);
            continue;
        }
        if (m.isController() && m.getControllerNumber() == 64 && s.plan.pedalUse == 0) continue;
        // your dynamics, live: the mod wheel, an expression pedal (CC11) and, if you choose, a continuous sustain pedal
        // (CC64): whichever you moved last sets the level
        if (m.isController() && (m.getControllerNumber() == 1 || m.getControllerNumber() == 11 || m.getControllerNumber() == 64)) {
            liveWheel = m.getControllerValue();
            if (recNow && !(prev && beat < recStart - 0.25)) {   // into the take: the dynamics of what you record
                const double at = std::max(beat + ((double) meta.samplePosition - 2.0 * n) / rate * bpm / 60.0 - s.plan.recEarlyMs / 1000.0 * bpm / 60.0, prev ? recStart : -1.0e9);
                int a, as, b, bs; recFifo.prepareToWrite(1, a, as, b, bs);
                if (as > 0) { recBuf[(size_t) a] = {at, (uint8_t) 255, (uint8_t) liveWheel, true}; recFifo.finishedWrite(1); }
            }
            const int mode = s.plan.liveWheel;
            // the wheel as dynamics (sent on to the Links), as a build (players join), or both
            if (shared != nullptr) { shared->liveCC1.store(mode == 1 ? -1 : liveWheel, std::memory_order_relaxed); shared->liveWheelCC.store((uint8_t) s.plan.liveWheelCC, std::memory_order_relaxed); }
            if (mode >= 1) {
                const int stage = liveBuildStage(liveWheel / 127.0f);
                if (stage != lastStage) { lastStage = stage; pendingAt = meta.samplePosition + window; wheelOnly = true; }
            }
            continue;
        }
        // 1.68: the effect keys: a hit, a swell, a riser... on the chord you hold, in the key (they don't play notes)
        if (s.plan.fxKeys >= 0 && (m.isNoteOn() || m.isNoteOff()) && m.getNoteNumber() >= s.plan.fxKeys && m.getNoteNumber() < s.plan.fxKeys + 12) {
            const int kind = m.getNoteNumber() - s.plan.fxKeys;
            if (shared != nullptr) {
                const uint64_t t0 = batuta::nowNs() + (uint64_t) ((double) meta.samplePosition / rate * 1e9);
                if (m.isNoteOn()) {
                    std::vector<int> chordKeys;
                    for (int j = 0; j < 128; ++j) if (phys[(size_t) j] && !(j >= s.plan.fxKeys && j < s.plan.fxKeys + 12) && !(s.plan.switchKeys >= 0 && j >= s.plan.switchKeys && j < s.plan.switchKeys + 12)
                                                     && chordHand(s.plan, j)) chordKeys.push_back(j);
                    const double here = isPlaying ? beat + (double) meta.samplePosition / rate * bpm / 60.0 : cursorNow.load();
                    const int bar = s.song.barAt(std::max(0.0, here));
                    const auto notes = bt::effectNotes(s.song, kind, chordKeys, bar, m.getVelocity());
                    const uint8_t group = (uint8_t) (1 + (fxGroupNext++ % 250));
                    fxGroupOfKey[(size_t) kind] = group;
                    const double secPerBeat = 60.0 / std::max(20.0, bpm);
                    for (const auto& fn : notes) {
                        int o = -1;   // the instrument's output: its section first, else the first version it has
                        for (int pass = 0; pass < 2 && o < 0; ++pass)
                            for (int q = 0; q < batuta::kDupBase && o < 0; ++q)
                                if (s.outputPart[(size_t) q] == fn.part && !s.outSilent[(size_t) q] && (pass == 0 ? s.outVersion[(size_t) q] == 0 : s.outVersion[(size_t) q] >= 0)) o = q;
                        if (o < 0) continue;
                        batuta::FxData d;
                        d.onNs = t0 + (uint64_t) (std::max(0.0, fn.at) * secPerBeat * 1e9);
                        d.offNs = d.onNs + (uint64_t) (std::max(0.05, fn.len) * secPerBeat * 1e9);
                        d.pitch = (uint8_t) std::clamp(fn.pitch, 0, 127); d.velocity = (uint8_t) std::clamp(fn.vel, 1, 127); d.group = group;
                        if (fn.ccFrom >= 0) { d.ccFrom = (uint8_t) std::clamp(fn.ccFrom, 0, 127); d.ccTo = (uint8_t) std::clamp(fn.ccTo >= 0 ? fn.ccTo : fn.ccFrom, 0, 127); }
                        if (s.hasMap[(size_t) o] && fn.art != Art::Auto) {
                            const auto& mp = s.outputMap[(size_t) o];
                            const Art a = fallbackArt(mp, fn.art);
                            std::vector<Event> sw; switchEvents(mp, a, 0, sw);
                            if (!sw.empty()) { d.switchKind = sw[0].kind; d.switchData1 = sw[0].data1; d.switchData2 = sw[0].data2; }
                            if (sw.size() > 1) { d.switch2Kind = sw[1].kind; d.switch2Data1 = sw[1].data1; d.switch2Data2 = sw[1].data2; }
                            if (mp.by == SwitchBy::Channel && a != Art::Auto) d.chan = (uint8_t) std::clamp(mp.value[(size_t) a], 0, 15);
                        }
                        batuta::writeFx(*shared, o, d);
                        fxOutputs[(size_t) o] = 1;
                    }
                } else if (fxGroupOfKey[(size_t) kind] != 0) {   // let go: an effect that lasts while you hold its key ends (the others play out)
                    const bool holds = kind == 7 || kind == 8 || kind == 11;
                    if (holds) for (int o = 0; o < batuta::kDupBase; ++o) if (fxOutputs[(size_t) o]) { batuta::FxData d; d.onNs = t0; d.offNs = 0; d.group = fxGroupOfKey[(size_t) kind]; batuta::writeFx(*shared, o, d); }
                    fxGroupOfKey[(size_t) kind] = 0;
                }
            }
            continue;
        }
        // the switch keys: LIVE, A, B... (they don't play)
        if (s.plan.switchKeys >= 0 && (m.isNoteOn() || m.isNoteOff()) && m.getNoteNumber() >= s.plan.switchKeys && m.getNoteNumber() < s.plan.switchKeys + 12) {
            if (m.isNoteOn()) {
                const int k = m.getNoteNumber() - s.plan.switchKeys;
                if (k == 0) liveChoice.store(-1); else if (k - 1 < (int) s.plan.sections.size()) liveChoice.store(k - 1);
                pendingAt = meta.samplePosition + window;   // what you're holding is arranged again in the new section
            }
            continue;
        }
        // while Logic plays: what you record goes into the sketch; what's already in it isn't played twice
        if (isPlaying && !prev && (m.isNoteOn() || m.isNoteOff())) {
            const double at = beat + (double) meta.samplePosition / rate * bpm / 60.0;
            const int k = m.getNoteNumber();
            // 1.9.2: a note in your sketch within half a beat (a take Batuta moved onto the beat no longer lines up
            // exactly with Logic's region of it): the song plays it already: not again live (that was the echo)
            if (!recNow && m.isNoteOn() && inSketch(s.song, at, k, 0.5)) { fromRegion[(size_t) k] = 1; continue; }
            if (m.isNoteOff() && fromRegion[(size_t) k]) { fromRegion[(size_t) k] = 0; continue; }
        }
        wheelOnly = false;
        auto chordZone = [&] (int j) { return chordHand(s.plan, j) || !liveHasTuneNow; };   // 1.9.7: where latch holds keys
        if (m.isNoteOn() && s.plan.liveLatch) {   // 1.9.7 latch: a new chord after you let go of the last one replaces it
            const int k = m.getNoteNumber();
            if (chordZone(k)) {
                bool down = false; for (int j = 0; j < 128; ++j) down |= j != k && phys[(size_t) j] && chordZone(j);
                if (!down) for (int j = 0; j < 128; ++j) if (held[(size_t) j] && !phys[(size_t) j] && chordZone(j)) held[(size_t) j] = 0;
            }
        }
        if (m.isNoteOn()) phys[(size_t) m.getNoteNumber()] = 1;
        else if (m.isNoteOff()) {
            phys[(size_t) m.getNoteNumber()] = 0;
            if (s.plan.liveLatch && chordZone(m.getNoteNumber())) continue;   // 1.9.7 latch: the chord keeps playing
        }
        if (m.isNoteOn()) {
            {   // the cymbals: your chord held, its lowest note let go and struck again hard
                const int k = m.getNoteNumber(), tgt = s.plan.liveTarget;
                const int64_t at = sampleClock + meta.samplePosition;
                const bool zone = tgt == 0 || ((tgt == 2 || tgt == 4) && chordHand(s.plan, k));
                if (s.plan.crashHit > 0 && m.getVelocity() >= s.plan.crashHit && zone && releaseAt[(size_t) k] > 0
                    && at - releaseAt[(size_t) k] <= (int64_t) (rate * 1.0)) {
                    bool chordHeld = false, lowest = true;
                    for (int j = 0; j < 128; ++j) {
                        if (j == k || !held[(size_t) j] || ((tgt == 2 || tgt == 4) && !chordHand(s.plan, j))) continue;
                        if (j < k) lowest = false;
                        if (pressAt[(size_t) j] <= releaseAt[(size_t) k]) chordHeld = true;   // still down from before you let go
                    }
                    if (chordHeld && lowest) crashVel = m.getVelocity();
                }
                else if (s.plan.crashHit > 0 && zone && releaseAt[(size_t) k] > 0 && at - releaseAt[(size_t) k] <= (int64_t) (rate * 1.0)) {
                    bool chordHeld = false, lowest = true;   // the gesture, not hard enough: say so
                    for (int j = 0; j < 128; ++j) {
                        if (j == k || !held[(size_t) j] || ((tgt == 2 || tgt == 4) && !chordHand(s.plan, j))) continue;
                        if (j < k) lowest = false;
                        if (pressAt[(size_t) j] <= releaseAt[(size_t) k]) chordHeld = true;
                    }
                    if (chordHeld && lowest) { crashSeenVel.store(m.getVelocity()); crashSeen.store(-(1000 + s.plan.crashHit)); }
                }
                releaseAt[(size_t) k] = 0;
                if (k == graceKey) graceKey = -1;   // struck again in time: the bass never moved
                else if (graceKey >= 0) { held[(size_t) graceKey] = 0; graceKey = -1; }   // another key: a new chord, the old bass goes now
            }
            held[(size_t) m.getNoteNumber()] = (uint8_t) juce::jmax(1, (int) m.getVelocity()); lastVelocity = juce::jmax(1, (int) m.getVelocity());
            newKey = juce::jmax(newKey, m.getNoteNumber()); pressAt[(size_t) m.getNoteNumber()] = sampleClock + meta.samplePosition;
            pendingHasOn = true;
            pendingAt = meta.samplePosition + window;   // a few ms, so the keys of a chord arrive as one chord
        }
        else if (m.isNoteOff()) {
            releaseAt[(size_t) m.getNoteNumber()] = sampleClock + meta.samplePosition;
            {   // the chord's lowest key let go while the rest stays down: the bass keeps it for half a second,
                // so striking it again for a crash doesn't move the bass; after that the bass follows your hands
                const int k = m.getNoteNumber(), tgt = s.plan.liveTarget;
                auto inZone = [&] (int j) { return tgt == 0 || ((tgt == 2 || tgt == 4) && chordHand(s.plan, j)); };
                int others = 0; bool lowest = true;
                for (int j = 0; j < 128; ++j) if (j != k && j != graceKey && held[(size_t) j] && inZone(j)) { ++others; if (j < k) lowest = false; }
                if (s.plan.crashHit > 0 && inZone(k) && held[(size_t) k] && lowest && others > 0) {
                    if (graceKey >= 0 && graceKey != k) { held[(size_t) graceKey] = 0; if (pendingAt < 0) pendingAt = meta.samplePosition; }
                    graceKey = k; graceUntil = sampleClock + meta.samplePosition + (int64_t) (rate * 0.5);
                    continue;
                }
                if (graceKey >= 0 && graceKey != k && others == 0) { held[(size_t) graceKey] = 0; graceKey = -1; }   // the whole chord let go
            }
            // a key let go while a new note is still on its way (fast legato: the next key down, then this one up)
            // waits for that note: the library gets them in the order you played, the overlap is yours
            if (pendingHasOn && pendingAt >= 0) deferredOff.push_back(m.getNoteNumber());
            else { held[(size_t) m.getNoteNumber()] = 0; if (pendingAt < 0) pendingAt = meta.samplePosition; releasePending = true; }
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { held.fill(0); phys.fill(0); deferredOff.clear(); graceKey = -1; pendingAt = meta.samplePosition; }
        else continue;
    }
    if (graceKey >= 0 && sampleClock + n >= graceUntil) {   // not struck again: now the bass follows the keys you hold
        held[(size_t) graceKey] = 0; graceKey = -1;
        if (pendingAt < 0) { pendingAt = juce::jlimit(0, juce::jmax(0, n - 1), (int) (graceUntil - sampleClock)); releasePending = true; }   // 1.9.6: a let-go: the chord stays
    }
    if (!liveOn.load()) { bool any = false; for (auto h : held) any |= h != 0; if (any) { held.fill(0); phys.fill(0); pendingAt = 0; } }
    if (!s.plan.liveLatch) {   // 1.9.7: latch switched off: what it was holding lets go
        bool any = false; for (int j = 0; j < 128; ++j) if (held[(size_t) j] && !phys[(size_t) j] && j != graceKey && std::find(deferredOff.begin(), deferredOff.end(), j) == deferredOff.end()) { held[(size_t) j] = 0; any = true; }
        if (any && pendingAt < 0) pendingAt = 0;
    }
    // while the song plays (Logic, or Batuta's own playback), what you hold follows the idea under the
    // playhead: crossing into another section, or a bar with its own idea, re-arranges what you hold
    const bool moving = isPlaying || prev;
    const bool following = ((moving && s.plan.liveFollowsSong && liveChoice.load() != -1) || (!moving && liveChoice.load() == -2)) && !s.sectionBars.empty();
    if (following && liveOn.load()) {
        const int bar = s.song.barAt(std::max(0.0, moving ? beat : cursorNow.load()));   // stopped: where the cursor stands
        int sec = 0; for (size_t i = 0; i < s.sectionBars.size(); ++i) if (bar >= s.sectionBars[i]) sec = (int) i;
        const int token = s.barPlans.count(bar) ? 100000 + bar : sec;
        if (token != liveToken) {
            liveToken = token;
            bool any = false; for (auto h : held) any |= h != 0;
            if (any && pendingAt < 0) pendingAt = 0;
        }
    } else liveToken = -1;
    if (snapNew && liveOn.load() && pendingAt < 0) {   // 1.2: the song changed (a Mixer fader...): what you hold follows it
        bool any = false; for (auto h : held) any |= h != 0;
        if (any) pendingAt = 0;
    }
    if (pendingAt >= 0) {
        if (pendingAt < n) {
            arrangeLive(s, isPlaying || prev, beat); pendingAt = -1; pendingHasOn = false; releasePending = false;
            // the keys let go meanwhile: right after (the next block), once the new note is out
            if (!deferredOff.empty()) { for (int k : deferredOff) held[(size_t) k] = 0; deferredOff.clear(); pendingAt = 0; }   // 0: the next block
        }
        else pendingAt -= n;
    }
    if (tapState.load(std::memory_order_acquire) == 1 && tapOut >= 0) {   // 1.18: a close-up step, struck on its own output and left to ring
        // 1.53: a note still ringing on another instrument is let go first (it was left on: a horn note stuck)
        if (tapRinging >= 0 && tapRinging != tapOut && liveNow[(size_t) tapRinging].figure == batuta::kHit && liveNow[(size_t) tapRinging].count > 0) {
            batuta::LiveCopy off; off.serial = liveSerial.fetch_add(1) + 1; liveNow[(size_t) tapRinging] = off;
            if (shared != nullptr) batuta::writeLive(*shared, tapRinging, off);
        }
        tapRinging = tapOut;
        batuta::LiveCopy c = tapCopy; c.serial = liveSerial.fetch_add(1) + 1;
        liveNow[(size_t) tapOut] = c;
        if (shared != nullptr) batuta::writeLive(*shared, tapOut, c);
        tapLetGo = sampleClock + (int64_t) (rate * 1.5);
        tapState.store(2, std::memory_order_release);
    } else if (tapState.load(std::memory_order_acquire) == 2 && sampleClock >= tapLetGo) {
        const int to = tapRinging >= 0 ? tapRinging : tapOut;   // 1.53: the one that rings (tapOut may already name the next)
        if (to >= 0 && liveNow[(size_t) to].figure == batuta::kHit && liveNow[(size_t) to].count > 0) {
            batuta::LiveCopy c; c.serial = liveSerial.fetch_add(1) + 1; liveNow[(size_t) to] = c;
            if (shared != nullptr) batuta::writeLive(*shared, to, c);
        }
        tapRinging = -1;
        tapState.store(0, std::memory_order_release);
    }
    uint64_t lo = 0, hi = 0;
    for (int k = 0; k < 128; ++k) if (held[(size_t) k]) { if (k < 64) lo |= 1ull << k; else hi |= 1ull << (k - 64); }
    heldLo.store(lo, std::memory_order_relaxed); heldHi.store(hi, std::memory_order_relaxed);

    // ---- every output on its own channel: the score, then what you play live
    midiOut.clear();
    // 1.1: your keyboard always plays live, and the song plays with it. While Logic records on
    // Batuta's track with REPLACE, the song goes quiet so you hear only your new take.
    // Recording only one line (or one instrument), only its instruments go quiet: you hear the rest of the song.
    const bool quiet = recNow && (isRecording || captureArmed.load(std::memory_order_relaxed)) && s.song.recReplace;
    std::array<bool, batuta::kOutputs> quietOut {};   // 1.4: one per output (there are more than 32)
    if (quiet) {
        int li = s.song.recInto;
        // 1.84.2: recording into the whole song when it already has its chords and bass: your take is the tune (that's where it
        // goes), so only the instruments playing the tune go quiet: the sections play on with you (your report of 20 Dec
        // 10:15: recording on the Orchestration page, nothing played back)
        if (li < 0) {
            bool accomp = false; int tune = -1;
            for (size_t k = 0; k < s.song.lines.size(); ++k) { const auto& l = s.song.lines[k]; if (l.role == LineRole::Melody && tune < 0) tune = (int) k; else if (!l.notes.empty()) accomp = true; }
            if (accomp && tune >= 0) li = tune;
        }
        int sec = 0; { const int bar = s.song.barAt(std::max(0.0, beat)); for (size_t i = 0; i < s.sectionBars.size(); ++i) if (bar >= s.sectionBars[i]) sec = (int) i; }
        for (int o = 0; o < batuta::kOutputs; ++o) {
            if (s.chanOf[(size_t) o] < 0) continue;
            const int p = s.outputPart[(size_t) o];
            bool q = true;
            if (s.plan.liveTarget == 3) q = p == s.plan.liveInstrument;
            else if (li >= 0 && li < (int) s.song.lines.size() && sec < (int) s.cells.size()) q = lineHasRole((int) s.song.lines[(size_t) li].role, s.cells[(size_t) sec][(size_t) p].role);
            if (q) quietOut[(size_t) o] = true;
        }
    }
    const bool scorePlays = (isPlaying || prev);
    if (shared != nullptr) for (int o = 0; o < batuta::kOutputs; ++o) shared->liveOnly[o].store(quietOut[(size_t) o] ? 1 : 0, std::memory_order_relaxed);
    for (int o = 0; o < 16; ++o) {   // Batuta's own MIDI out has 16 channels; outputs 17-24 play through their Links
        const auto& ev = s.events[(size_t) o];
        const size_t before = midiOut.size();
        players[(size_t) o].setYoursLive(liveNow[(size_t) o].count > 0);   // you play live here: the song's dynamics and switches stand aside
        players[(size_t) o].process(ev.data(), (int) ev.size(), scorePlays && !quietOut[(size_t) o], beat, bpm, rate, n, o, midiOut);
        {   // a moving figure's loudness follows your mod wheel (or pedal) as it plays, like on the Links
            batuta::LiveCopy lc = liveNow[(size_t) o];
            if (lc.count > 0 && lc.figure != batuta::kHold && lc.figure != batuta::kHit && liveWheel >= 0 && s.plan.liveWheel != 1) lc.velocity = (uint8_t) std::clamp(26 + liveWheel * 100 / 127, 1, 127);
            livePlayers[(size_t) o].process(lc, isPlaying, beat, bpm, rate, n, o, midiOut);
        }
        if (shared != nullptr) fxPlayers[(size_t) o].process(*shared, o, rate, n, o, midiOut);   // 1.68
        for (size_t i = before; i < midiOut.size(); ++i) if ((midiOut[i].status & 0xF0) == 0x90) outNotes[(size_t) o].fetch_add(1, std::memory_order_relaxed);
    }
    sampleClock += n;
    batuta::sortMidi(midiOut);
    if (shared != nullptr && !midiOut.empty()) {   // 1.4.7: the Links know Batuta's own notes when a track hears them too
        const uint64_t t = batuta::nowNs();
        for (auto& m : midiOut) {
            const int ty = m.status & 0xF0, ch = m.status & 15;
            if (ty == 0x90 || ty == 0x80) shared->ownOutNs[ch][m.d1 & 127].store(t, std::memory_order_relaxed);
            else if (ty == 0xB0 || ty == 0xC0 || ty == 0xE0) shared->ownCcNs[ch].store(t, std::memory_order_relaxed);
        }
    }
    for (auto& m : midiOut) {
        const int ty = m.status & 0xF0;
        if (ty == 0xC0) out.addEvent(juce::MidiMessage(m.status, m.d1), m.sample);
        else out.addEvent(juce::MidiMessage(m.status, m.d1, m.d2), m.sample);
    }
    midi.swapWith(out);
    // 1.5: the instruments inside Batuta play their outputs, on all the cores, into Batuta's own sound
    {   // 1.5: each instrument into its audio output (the main one when that output isn't on)
        HostRack::Outs outs {};
        for (int b = 0; b < kMixOuts && b < getBusCount(false); ++b) {
            auto* bus = getBus(false, b);
            if (bus == nullptr || !bus->isEnabled()) continue;
            const int c0 = bus->getChannelIndexInProcessBlockBuffer(0), nc = bus->getNumberOfChannels();
            if (nc <= 0 || c0 + nc > buffer.getNumChannels()) continue;
            outs.L[(size_t) b] = buffer.getWritePointer(c0); outs.R[(size_t) b] = nc > 1 ? buffer.getWritePointer(c0 + 1) : nullptr;
        }
        if (outs.L[0] == nullptr && buffer.getNumChannels() > 0) { outs.L[0] = buffer.getWritePointer(0); outs.R[0] = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr; }
        hostRack.process(shared, outs, n, isPlaying, ppq, bpm, hostPos);
    }
    if (!isPlaying) fromRegion.fill(0);
    playing.store(isPlaying, std::memory_order_relaxed);
    if (isPlaying != hostWasPlaying) { logEv(isPlaying ? evPlay : evStop, isRecording ? 1 : 0); hostWasPlaying = isPlaying; }
    recording.store(isRecording, std::memory_order_relaxed);
    beatNow.store(beat, std::memory_order_relaxed);
}

// ---------------------------------------------------------------- saved with the Logic project
std::unique_ptr<juce::XmlElement> BatutaProcessor::stateXml(bool withInstruments) {
    auto x = state::docToXml(d);
    x->setAttribute("recId", recId);   // 1.69.15: which song this is, for Batuta's own copies
    auto mapsXml = x->createNewChildElement("YourMaps");
    for (auto& m : allMaps) {
        bool used = false; for (int oi = 0; oi < outputCount(d); ++oi) used |= outputAt(d, oi).mapId == m.id;   // 1.4.6: the versions and percussion too
        if ((m.mine || m.id.rfind("auto-", 0) == 0) && used) mapsXml->addChildElement(state::mapToXml(m).release());   // 1.9.7: maps read from a plug-in too
    }
    if (withInstruments && hostRack.count() > 0) x->addChildElement(hostRack.toXml().release());   // 1.5: each instrument inside Batuta, with its patch
    return x;
}
void BatutaProcessor::getStateInformation(juce::MemoryBlock& dest) {
    // 1.86: the song is only read on the message thread. A DAW asking from another thread (an autosave) gets the
    // copy made there a moment ago, never a half-changed song (pluginval's "background thread state" crashed here)
    if (!juce::MessageManager::getInstance()->isThisTheMessageThread()) {
        const juce::SpinLock::ScopedLockType sl(stateCacheLock);
        dest = stateCache;
        return;
    }
    syncKnobs();   // 1.86: a knob the DAW set a moment ago is in the song before it's saved
    auto x = stateXml(false);
    rackCache = hostRack.count() > 0 ? hostRack.toXml() : nullptr; rackDirty = false;   // 1.86.2: a real save asks them all
    if (rackCache != nullptr) x->addChildElement(new juce::XmlElement(*rackCache));
    stateSavedAt = juce::Time::currentTimeMillis();   // 1.69.15: what the DAW has from now on
    x->setAttribute("savedAt", juce::String(stateSavedAt));
    copyXmlToBinary(*x, dest);
    { const juce::SpinLock::ScopedLockType sl(stateCacheLock); stateCache = dest; }
    stateCacheSerial = editSerial; stateCacheMs = juce::Time::getMillisecondCounter();
}
void BatutaProcessor::refreshStateCache() {   // 1.86: on the message thread, after changes
    // 1.86.2: the instruments' patches are asked for only when they may have changed (one loaded or removed, a plug-in window
    // closed, a patch read as new). Asking 50 BBC or Kontakt instruments after every edit froze Batuta and broke the sound
    // (your report of 11:06). Everything else in the song is copied after each change, as before
    if (rackDirty || rackCache == nullptr) {
        rackCache = hostRack.count() > 0 ? hostRack.toXml() : nullptr;
        rackDirty = false;
    }
    auto x = stateXml(false);
    if (rackCache != nullptr) x->addChildElement(new juce::XmlElement(*rackCache));
    x->setAttribute("savedAt", juce::String(juce::Time::currentTimeMillis()));
    juce::MemoryBlock mb; copyXmlToBinary(*x, mb);
    { const juce::SpinLock::ScopedLockType sl(stateCacheLock); stateCache = std::move(mb); }
    stateCacheSerial = editSerial; stateCacheMs = juce::Time::getMillisecondCounter();
}
void BatutaProcessor::setStateInformation(const void* data, int size) {
    if (!juce::MessageManager::getInstance()->isThisTheMessageThread()) {   // 1.86: loaded on the message thread, where the song lives
        auto mb = std::make_shared<juce::MemoryBlock>(data, (size_t) juce::jmax(0, size));
        { const juce::SpinLock::ScopedLockType sl(stateCacheLock); stateCache = *mb; }
        juce::MessageManager::callAsync([this, mb, alive = juce::WeakReference<BatutaProcessor>(this)] { if (alive != nullptr) loadState(mb->getData(), (int) mb->getSize()); });
        return;
    }
    loadState(data, size);
}
bool BatutaProcessor::loadState(const void* data, int size) {
    auto x = getXmlFromBinary(data, size);
    if (x == nullptr || !x->hasTagName("Batuta")) return false;
    Doc nd = defaultDoc();
    if (!state::docFromXml(*x, nd)) return false;
    docMaps.clear();
    if (auto* mx = x->getChildByName("YourMaps")) for (auto* m : mx->getChildIterator()) { ArtMap am = state::mapFromXml(*m); am.mine = true; am.builtIn = false; docMaps.push_back(am); }
    reloadMaps();

    for (auto& kb : knobs) if (kb.p != nullptr) kb.last = kb.p->getValue();   // 1.86: knobs the DAW moved before this song arrived don't overwrite it
    d = nd;
    undoStack.clear(); redoStack.clear();
    if (x->hasAttribute("recId")) recId = x->getStringAttribute("recId");   // 1.69.15
    stateSavedAt = x->getStringAttribute("savedAt", "0").getLargeIntValue();
    recSerial = editSerial;
    changed();
    syncKnobs();   // 1.86: the DAW's knobs show the loaded song at once
    if (x->getChildByName("Hosted") == nullptr && x->getBoolAttribute("recCopy", false)) return true;   // 1.69.15: a copy without them keeps the instruments loaded now
    {   // 1.5: the instruments inside Batuta (they open on the message thread)
        std::shared_ptr<juce::XmlElement> hx; if (auto* h = x->getChildByName("Hosted")) hx = std::make_shared<juce::XmlElement>(*h);
        const auto remap = nd.outRemap;   // 1.69.4: an older song: each instrument to its output's new number
        auto load = [this, hx, remap] { hostRack.fromXml(hx.get(), remap); hostRack.markShared(shared); };
        if (juce::MessageManager::getInstance()->isThisTheMessageThread()) load(); else juce::MessageManager::callAsync(load);
    }
    return true;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BatutaProcessor(); }

// ---------------------------------------------------------------- 1.10: your orchestra and song, for Synthfonía
// Every instrument but the percussion (Synthfonía has its own drums): its track, its articulation map, your calibration
// and, when Batuta plays it itself, the plug-in and its patch. And the song: each section's bars and its ideas, by name.
// 1.27: an idea as Synthfonía reads it (the same as Tools/ideaexport.cpp writes for the built-in ones)
static std::unique_ptr<juce::XmlElement> ideaShapeXml(const Idea& idea) {
    auto x = std::make_unique<juce::XmlElement>("Idea");
    juce::String moods; for (auto& m : ideaMoods(idea)) moods << (moods.isEmpty() ? "" : ",") << juce::String::fromUTF8(m.c_str());
    x->setAttribute("name", juce::String::fromUTF8(idea.name.c_str())); x->setAttribute("says", juce::String::fromUTF8(idea.says.c_str()));
    x->setAttribute("kind", ideaKind(idea)); x->setAttribute("group", juce::String::fromUTF8(ideaGroup(idea).c_str())); x->setAttribute("moods", moods);
    x->setAttribute("energy", idea.energy); x->setAttribute("density", idea.density); x->setAttribute("reg", idea.reg); x->setAttribute("swing", idea.swing);
    x->setAttribute("meter", juce::String::fromUTF8(idea.meter.c_str()));
    for (const auto& l : idea.layers) {
        int fam = 0, n = 0; double mid = 0;
        for (int p : l.parts) {
            if (p < 0 || p >= kParts) continue;
            const auto& pd = part(p); const std::string id = pd.id;
            if (id == "free1" || id == "free2") { fam |= 64; mid += 64; ++n; continue; }
            switch (pd.family) { case Family::Strings: fam |= 1; break; case Family::Brass: fam |= 2; break; case Family::Woodwind: fam |= 4; break;
                                 case Family::Keys: fam |= 8; break; case Family::Percussion: fam |= 16; break; case Family::Drums: fam |= 32; break; }
            mid += 0.5 * (pd.comfortLow + pd.comfortHigh); ++n;
        }
        if (!l.perc.empty()) fam |= 16;
        const double m = n ? mid / n + 12 * l.octave : 60;
        auto* e = x->createNewChildElement("Layer");
        e->setAttribute("role", (int) l.role); e->setAttribute("figure", (int) l.figure); e->setAttribute("rate", l.rate == Rate::Auto ? 0.0 : rateBeats(l.rate));
        e->setAttribute("fam", fam); e->setAttribute("reg", m < 52 ? -1 : m > 74 ? 1 : 0); e->setAttribute("art", l.art == Art::Auto ? "" : artName(l.art));
        e->setAttribute("octave", l.octave); e->setAttribute("level", l.level); e->setAttribute("players", n); e->setAttribute("perc", (int) l.perc.size());
    }
    return x;
}
void BatutaProcessor::writeShared() {
    juce::String sig; for (int o = 0; o < std::min(outputCount(d), HostRack::kSlots); ++o) sig << hostRack.name(o) << "|" << (int) hostRack.loaded(o) << ";";
    if (!shareDirty && sig == shareSig) return;
    // 1.53: the instruments loaded inside Batuta are asked for their state (their whole patch: megabytes for big libraries,
    // and slow) only when one is loaded or removed, not after every change to the song: that made every edit hang (the
    // spinning wheel) in the app with big instruments loaded
    const bool rackChanged = sig != shareSig || sharedHosted == nullptr;
    shareDirty = false; shareSig = sig;
    juce::XmlElement x("ScoreDesignLabOrchestra");
    x.setAttribute("from", "Batuta"); x.setAttribute("version", BATUTA_VERSION); x.setAttribute("saved", juce::Time::getCurrentTime().toISO8601(true));
    if (rackChanged) sharedHosted = hostRack.toXml();
    const auto& hosted = sharedHosted;
    std::array<bool, kParts> done {};
    for (int o = 0; o < kParts && o < outputCount(d); ++o) {
        const auto& out = outputAt(d, o); const int p = out.part;
        if (p < 0 || p >= kParts || done[(size_t) p] || isDrum(p) || p == Ti) continue;
        done[(size_t) p] = true;
        auto* e = x.createNewChildElement("Instrument");
        e->setAttribute("part", p); e->setAttribute("id", part(p).id); e->setAttribute("name", part(p).name); e->setAttribute("track", juce::String::fromUTF8(out.track.c_str()));
        if (const ArtMap* m = findMap(allMaps, out.mapId)) e->addChildElement(state::mapToXml(*m).release());
        if (out.calSet) { auto* c = e->createNewChildElement("Calibration"); c->setAttribute("ccLow", out.ccLow); c->setAttribute("ccHigh", out.ccHigh); c->setAttribute("trim", out.trim); }
        if (hosted) for (auto* h : hosted->getChildIterator()) if (h->getIntAttribute("output", -1) == o) { e->addChildElement(new juce::XmlElement(*h)); break; }
    }
    auto* song = x.createNewChildElement("Song");
    song->setAttribute("bpm", d.song.bpm); song->setAttribute("num", d.song.num); song->setAttribute("den", d.song.den); song->setAttribute("bars", d.song.bars);
    for (auto& sec : d.plan.sections) {
        auto* e = song->createNewChildElement("Section");
        e->setAttribute("name", juce::String::fromUTF8(sec.name.c_str())); e->setAttribute("startBar", sec.startBar); e->setAttribute("endBar", sec.endBar);
        e->setAttribute("startBeat", d.song.barStart(sec.startBar)); e->setAttribute("endBeat", d.song.barStart(sec.endBar));
        if (sec.idea >= 0 && sec.idea < ideaCount(d.plan)) e->setAttribute("idea", juce::String::fromUTF8(ideaAt(d.plan, sec.idea).name.c_str()));
        if (sec.lead >= 0 && sec.lead < ideaCount(d.plan)) e->setAttribute("lead", juce::String::fromUTF8(ideaAt(d.plan, sec.lead).name.c_str()));
        if (sec.perc >= 0 && sec.perc < ideaCount(d.plan)) e->setAttribute("perc", juce::String::fromUTF8(ideaAt(d.plan, sec.perc).name.c_str()));
        e->setAttribute("build", sec.build);
        if (sec.silent) e->setAttribute("silent", true);   // 1.29: Synthfonía rests there too
    }
    {   // 1.27: the song's chords and its tune, so Synthfonía plays them as the song plays
        auto* sc = x.createNewChildElement("Score");
        for (const auto& c : d.song.chords) {
            if (!c.chord.valid() || c.end <= c.start) continue;
            auto* e = sc->createNewChildElement("Chord");
            e->setAttribute("a", c.start); e->setAttribute("b", c.end); e->setAttribute("bass", c.chord.bassPc());
            juce::String pcs; for (int pc : orch::chordPcs(c.chord)) pcs << (pcs.isEmpty() ? "" : ",") << ((pc % 12) + 12) % 12;
            e->setAttribute("pcs", pcs); e->setAttribute("name", juce::String::fromUTF8(c.name.c_str()));
        }
        for (const auto& l : d.song.lines) {
            if (!l.on || l.role != LineRole::Melody) continue;
            for (const auto& n : l.notes) {
                auto* e = sc->createNewChildElement("Note");
                e->setAttribute("a", n.start); e->setAttribute("b", n.start + n.len); e->setAttribute("p", n.pitch); e->setAttribute("v", n.vel);
            }
        }
    }
    {   // 1.27: what each idea the sections use is (for the ideas you made: Synthfonía makes an ensemble from it)
        std::vector<int> used;
        for (auto& sec : d.plan.sections) for (int k : {sec.idea, sec.lead, sec.perc}) if (k >= 0 && k < ideaCount(d.plan) && std::find(used.begin(), used.end(), k) == used.end()) used.push_back(k);
        for (int k : used) x.addChildElement(ideaShapeXml(ideaAt(d.plan, k)).release());
    }
    // 1.53: written to the disk in the background (the text of big instruments' states is long: turning it into text,
    // comparing it with the file and writing it held up the window)
    auto job = std::make_shared<juce::XmlElement>(std::move(x));
    if (shareWriting.load()) { shareDirty = true; return; }   // one at a time: the next tick writes the latest
    shareWriting.store(true);
    std::thread([job, flag = shareWritingFlag()] {
        const auto f = sdl::sharedOrchestraFile();
        f.getParentDirectory().createDirectory();
        const auto text = job->toString();
        auto key = [] (const juce::String& t) { return t.fromFirstOccurrenceOf("saved=", false, false).fromFirstOccurrenceOf("\" ", false, false); };
        if (!(f.existsAsFile() && key(f.loadFileAsString()) == key(text))) f.replaceWithText(text);
        flag->store(false);
    }).detach();
}


// ---------------------------------------------------------------- 1.69.15: the safety net (Batuta's own copies of the song)
juce::File BatutaProcessor::recoveryFolder() {
    const auto env = juce::SystemStats::getEnvironmentVariable("BATUTA_RECOVERY_DIR", {});
    if (env.isNotEmpty()) return juce::File(env);
    return juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Batuta").getChildFile("Recovery");
}
bool BatutaProcessor::songIsEmpty() const {
    for (auto& l : d.song.lines) if (!l.notes.empty()) return false;
    return true;
}
void BatutaProcessor::saveRecovery(bool last) {
    if (!recOn) return;
    if (songIsEmpty() && !last) { recSerial = editSerial; return; }
    if (songIsEmpty()) return;
    if (last && editSerial == recSerial && recSerial == 0) return;   // a Batuta opened and closed without a change: nothing new to keep
    recSerial = editSerial;
    auto x = stateXml(last);   // the instruments' patches only in the last copy (they can be big, and slow to ask for)
    const auto now = juce::Time::currentTimeMillis();
    x->setAttribute("recCopy", true); x->setAttribute("recSavedAt", juce::String(now)); x->setAttribute("recClosed", last);
    x->setAttribute("recTitle", juce::String::fromUTF8(d.song.title.c_str())); x->setAttribute("recTrack", trackNameNow());
    const auto dir = recoveryFolder().getChildFile(juce::File::createLegalFileName(recId));
    const auto name = juce::Time(now).formatted("%Y-%m-%d %H-%M-%S") + (last ? " last" : "") + ".batuta";
    auto write = [dir, name, fails = recFails, xs = std::shared_ptr<juce::XmlElement>(x.release())] {
        if (!dir.createDirectory()) { fails->fetch_add(1); return; }   // 1.84.1: counted: the timer tries again and, if it keeps failing, says so
        juce::MemoryBlock mb; juce::AudioProcessor::copyXmlToBinary(*xs, mb);
        const auto tmp = dir.getChildFile(name + ".part");
        if (tmp.replaceWithData(mb.getData(), mb.getSize()) && tmp.moveFileTo(dir.getChildFile(name))) fails->store(0);
        else { tmp.deleteFile(); fails->fetch_add(1); return; }
        auto files = dir.findChildFiles(juce::File::findFiles, false, "*.batuta");   // the newest 30 of this song
        std::sort(files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName() > b.getFileName(); });
        for (int i = 30; i < files.size(); ++i) files.getReference(i).deleteFile();
        for (auto& other : dir.getParentDirectory().findChildFiles(juce::File::findDirectories, false))   // songs not touched for 30 days
            if (other.getLastModificationTime() < juce::Time::getCurrentTime() - juce::RelativeTime::days(30)) other.deleteRecursively();
    };
    if (last || recPool == nullptr) write(); else recPool->addJob(std::function<void()>(write));
}
std::vector<BatutaProcessor::Recovered> BatutaProcessor::recoveredSongs(int maxN) const {
    std::vector<Recovered> out;
    auto dirs = recoveryFolder().findChildFiles(juce::File::findDirectories, false);   // the songs changed last first: only as many as asked are read
    std::sort(dirs.begin(), dirs.end(), [] (const juce::File& a, const juce::File& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });
    for (auto& dir : dirs) {
        if ((int) out.size() >= maxN) break;
        auto files = dir.findChildFiles(juce::File::findFiles, false, "*.batuta");
        if (files.isEmpty()) continue;
        std::sort(files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName() > b.getFileName(); });
        juce::MemoryBlock mb; if (!files[0].loadFileAsData(mb)) continue;
        auto x = juce::AudioProcessor::getXmlFromBinary(mb.getData(), (int) mb.getSize());
        if (x == nullptr) continue;
        Recovered r; r.file = files[0]; r.title = x->getStringAttribute("recTitle"); r.track = x->getStringAttribute("recTrack");
        r.when = x->getStringAttribute("recSavedAt", "0").getLargeIntValue(); r.closed = x->getBoolAttribute("recClosed", false);
        r.sameSong = x->getStringAttribute("recId") == recId; r.withInstruments = x->getChildByName("Hosted") != nullptr;
        out.push_back(r);
    }
    std::sort(out.begin(), out.end(), [] (const Recovered& a, const Recovered& b) { return a.when > b.when; });
    if ((int) out.size() > maxN) out.resize((size_t) maxN);
    return out;
}
void BatutaProcessor::checkRecovery() {
    // 1.70.6: Batuta offers its own copy only when it opens empty and a song closed in the last hour: the track was
    // deleted in the DAW by mistake. Before, a song that opened with any difference from Batuta's newest copy of it
    // (an older version's save, a copy made after the DAW last saved) asked every time it opened. Those copies stay
    // in the song menu > Bring back a song
    recOffer.clear();
    const auto now = juce::Time::currentTimeMillis();
    if (songIsEmpty())
        for (auto& r : recoveredSongs(20)) if (!r.sameSong && r.closed && now - r.when < 60LL * 60 * 1000) { recOffer.push_back(r); break; }
}
bool BatutaProcessor::takeRecoveryOffer(Recovered& r) {
    if (recOfferTaken || recOffer.empty()) return false;
    recOfferTaken = true; r = recOffer.front(); return true;
}
bool BatutaProcessor::bringBack(const juce::File& f) {
    if (recOn && !songIsEmpty()) saveRecovery(false);   // the song open now is kept too
    juce::MemoryBlock mb;
    if (!f.loadFileAsData(mb) || mb.getSize() == 0) return false;
    auto x = getXmlFromBinary(mb.getData(), (int) mb.getSize());
    if (x == nullptr || !x->hasTagName("Batuta")) return false;
    const bool hadInstruments = x->getChildByName("Hosted") != nullptr;
    if (!hadInstruments && hostRack.count() == 0) {   // no instruments loaded now: the song's last copy with them, if any
        auto files = f.getParentDirectory().findChildFiles(juce::File::findFiles, false, "*last.batuta");
        std::sort(files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName() > b.getFileName(); });
        for (auto& lf : files) { juce::MemoryBlock lb; if (!lf.loadFileAsData(lb)) continue; auto lx = getXmlFromBinary(lb.getData(), (int) lb.getSize());
            if (lx != nullptr) if (auto* h = lx->getChildByName("Hosted")) { x->addChildElement(new juce::XmlElement(*h)); break; } }
    }
    juce::MemoryBlock out; copyXmlToBinary(*x, out);
    const auto idBefore = recId;
    if (!loadState(out.getData(), (int) out.getSize())) return false;   // 1.84.1
    if (recId != idBefore) { savedSong = juce::File(); savedStamp = 0; }   // another song's copy: Save asks for a name (never over the song that was open)
    ++editSerial;   // the DAW's copy is older now: it saves this one next time
    updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
    return true;
}
