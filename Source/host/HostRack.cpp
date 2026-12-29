#include "HostRack.h"
#include <algorithm>
#include <chrono>
#include <cmath>

// the play head the instruments see: Logic's, as it was at the start of this block
class HostRack::PlayHead : public juce::AudioPlayHead {
public:
    juce::AudioPlayHead::PositionInfo pos;
    juce::Optional<juce::AudioPlayHead::PositionInfo> getPosition() const override { return pos; }
};

// one instrument's own window (its patch, its settings), floating over Logic
namespace {
class InstrumentWindow : public juce::DocumentWindow {
public:
    InstrumentWindow(juce::AudioPluginInstance& p, const juce::String& title, std::function<void()> onClose)
        : juce::DocumentWindow(title, juce::Colour(0xff0E1830), juce::DocumentWindow::closeButton), closed(std::move(onClose)) {
        setUsingNativeTitleBar(true);
        juce::AudioProcessorEditor* ed = p.createEditorIfNeeded();
        if (ed == nullptr) ed = new juce::GenericAudioProcessorEditor(p);
        setContentOwned(ed, true);
        setResizable(ed->isResizable(), false);
        setAlwaysOnTop(true);
        // 1.9: with no screen to centre on (a machine with no display attached), it keeps its size instead of crashing
        if (juce::Desktop::getInstance().getDisplays().getPrimaryDisplay() != nullptr) centreWithSize(getWidth(), getHeight());
        setVisible(true);
        toFront(true);
    }
    ~InstrumentWindow() override { clearContentComponent(); }   // the editor goes before the plug-in can
    void closeButtonPressed() override { if (closed) closed(); }
private:
    std::function<void()> closed;
};
}

HostRack::HostRack() : playHead(std::make_unique<PlayHead>()) {
    for (auto& c : claimed) c.store(true);
   #if JUCE_PLUGINHOST_AU && JUCE_MAC
    formats.addFormat(std::make_unique<juce::AudioUnitPluginFormat>());
   #endif
   #if JUCE_PLUGINHOST_VST3
    formats.addFormat(std::make_unique<juce::VST3PluginFormat>());
   #endif
}

HostRack::~HostRack() {
    *alive = false;
    closeWindows();
    quit.store(true);
    for (auto& w : wake) w->signal();
    for (auto& t : workers) if (t.joinable()) t.join();
    const juce::SpinLock::ScopedLockType l(audioLock);
    for (auto& s : slots) s.inst.reset();
}

// ---------------------------------------------------------------- the instruments on this computer
const std::vector<juce::PluginDescription>& HostRack::instruments() {
    if (listed) return list;
    listed = true;
    list.clear();
    for (auto* f : formats.getFormats()) {
        if (f->getName() == "AudioUnit") {   // macOS's catalogue: nothing gets loaded
            for (auto& id : f->searchPathsForPlugins({}, true, true)) {
                if (!id.startsWith("AudioUnit:Synths/")) continue;
                juce::PluginDescription d;
                d.pluginFormatName = "AudioUnit"; d.fileOrIdentifier = id; d.isInstrument = true;
                const juce::String full = batutaAudioUnitName(id);   // "Native Instruments: Kontakt 8"
                if (full.containsChar(':')) { d.manufacturerName = full.upToFirstOccurrenceOf(":", false, false).trim(); d.name = full.fromFirstOccurrenceOf(":", false, false).trim(); }
                else d.name = full.isNotEmpty() ? full : f->getNameOfPluginFromIdentifier(id);
                if (d.manufacturerName.isEmpty()) d.manufacturerName = id.fromLastOccurrenceOf(",", false, false);
                d.descriptiveName = d.name;
                d.uniqueId = d.deprecatedUid = id.hashCode();
                if (d.name.startsWithIgnoreCase("Batuta")) continue;   // not Batuta itself
                if (d.name == "DLSMusicDevice") d.name = "Apple DLS Synth";
                list.push_back(d);
            }
        } else {   // VST3: the usual folders (each bundle is opened once to ask)
            auto paths = f->getDefaultLocationsToSearch();
            if (auto* extra = std::getenv("BATUTA_VST3_PATH")) paths.add(juce::File(juce::String(extra)));
            for (auto& file : f->searchPathsForPlugins(paths, true, false)) {
                juce::OwnedArray<juce::PluginDescription> found;
                f->findAllTypesForFile(found, file);
                for (auto* d : found) if (d->isInstrument && !d->name.startsWithIgnoreCase("Batuta")) list.push_back(*d);
            }
        }
    }
    std::sort(list.begin(), list.end(), [] (const auto& a, const auto& b) {
        if (a.manufacturerName.compareIgnoreCase(b.manufacturerName) != 0) return a.manufacturerName.compareIgnoreCase(b.manufacturerName) < 0;
        return a.name.compareIgnoreCase(b.name) < 0;
    });
    return list;
}

// ---------------------------------------------------------------- per output
juce::StringArray HostRack::namesInState(const juce::MemoryBlock& mb) {
    juce::StringArray out;
    auto scan = [&out] (const uint8_t* p, size_t n) {
        auto take = [&out] (juce::String t) {
            t = t.trim();
            const int dot = t.lastIndexOfIgnoreCase(".nk");
            if (dot < 0) return;
            t = t.substring(0, dot);
            t = t.fromLastOccurrenceOf("/", false, false).fromLastOccurrenceOf("\\", false, false).fromLastOccurrenceOf(":", false, false).trim();
            if (t.length() >= 2 && !out.contains(t)) out.add(t);
        };
        // plain text (UTF-8 / ASCII) and UTF-16 little-endian runs of printable characters
        std::string run;
        for (size_t i = 0; i <= n; ++i) {
            const int c = i < n ? p[i] : 0;
            if (c >= 32 && c < 127) run += (char) c;
            else { if (run.size() >= 5) take(juce::String(run)); run.clear(); }
        }
        for (int odd = 0; odd < 2; ++odd) {
            run.clear();
            for (size_t i = (size_t) odd; i + 1 <= n; i += 2) {
                const int c = i + 1 < n ? p[i] : 0, hi = i + 1 < n ? p[i + 1] : 1;
                if (hi == 0 && c >= 32 && c < 127) run += (char) c;
                else { if (run.size() >= 5) take(juce::String(run)); run.clear(); }
            }
        }
    };
    scan((const uint8_t*) mb.getData(), mb.getSize());
    // 1.14: Kontakt (and others) keep the instrument's name inside compressed blocks: open each one and look in it too
    auto inflateScan = [&scan] (const uint8_t* p, size_t n) {
        int tries = 0;
        for (size_t i = 0; i + 2 < n && tries < 400; ++i) {
            if (p[i] != 0x78 || !(p[i + 1] == 0x01 || p[i + 1] == 0x5E || p[i + 1] == 0x9C || p[i + 1] == 0xDA)) continue;
            if (((p[i] << 8) | p[i + 1]) % 31 != 0) continue;   // a real zlib header
            ++tries;
            juce::MemoryInputStream raw(p + i, n - i, false);
            juce::GZIPDecompressorInputStream z(&raw, false, juce::GZIPDecompressorInputStream::zlibFormat);
            juce::MemoryBlock out; char b[16384];
            for (;;) { const int r = z.read(b, sizeof(b)); if (r <= 0) break; out.append(b, (size_t) r); if (out.getSize() > (64u << 20)) break; }
            if (out.getSize() >= 16) scan((const uint8_t*) out.getData(), out.getSize());
        }
    };
    inflateScan((const uint8_t*) mb.getData(), mb.getSize());
    // a VST3 inside JUCE's wrapper: the instrument's own state is base64 inside it
    if (auto x = juce::AudioProcessor::getXmlFromBinary(mb.getData(), (int) mb.getSize()))
        for (auto* tag : {"IComponent", "IEditController"})
            if (auto* c = x->getChildByName(tag)) { juce::MemoryBlock in; if (in.fromBase64Encoding(c->getAllSubText())) { scan((const uint8_t*) in.getData(), in.getSize()); inflateScan((const uint8_t*) in.getData(), in.getSize()); } }
    return out;
}
juce::String HostRack::patchText(int o) const {
    if (!loaded(o)) return {};
    const auto& s = slots[(size_t) o];
    juce::StringArray t; t.add(s.desc->name); t.add(s.desc->manufacturerName);
    const int pg = s.inst->getCurrentProgram();
    if (s.inst->getNumPrograms() > 0) { const auto pn = s.inst->getProgramName(pg); if (pn.isNotEmpty() && !pn.equalsIgnoreCase("default")) t.add(pn); }
    juce::MemoryBlock mb; s.inst->getStateInformation(mb);
    t.addArray(namesInState(mb));
    return t.joinIntoString(" | ");
}
bool HostRack::patchKnown(const juce::String& t) {   // 1.14: more than the plug-in's name and maker: a patch or library was read
    return juce::StringArray::fromTokens(t, "|", "").size() > 2;
}
HostRack::ParamArts HostRack::articulationParam(int o) const {
    ParamArts r;
    if (!loaded(o)) return r;
    const auto& ps = slots[(size_t) o].inst->getParameters();
    int best = -1, bestScore = 0;
    for (int i = 0; i < ps.size(); ++i) {
        auto* p = ps[i]; if (p == nullptr) continue;
        const auto nm = p->getName(64).toLowerCase();
        int sc = nm.contains("articulation") ? 3 : nm.contains("technique") ? 3 : nm.contains("keyswitch") || nm.contains("key switch") ? 2 : nm.contains("artic") || nm.contains("patch select") ? 1 : 0;
        if (sc == 0) continue;
        const int steps = p->getNumSteps();
        if (steps < 2 || steps > 64) continue;
        if (sc > bestScore) { bestScore = sc; best = i; }
    }
    if (best < 0) return r;
    auto* p = ps[best];
    r.param = best; r.steps = p->getNumSteps(); r.paramName = p->getName(64);
    for (int k = 0; k < r.steps; ++k) r.names.add(p->getText((float) k / (float) std::max(1, r.steps - 1), 64).trim());
    return r;
}
void HostRack::useArticulationParam(int o, int param, int steps) {
    if (o < 0 || o >= kSlots) return;
    slots[(size_t) o].artSteps.store(steps); slots[(size_t) o].artParam.store(param);
}
juce::String HostRack::name(int o) const {
    if (!has(o)) return {};
    return slots[(size_t) o].desc->name;
}
juce::String HostRack::problem(int o) const {
    if (!has(o)) return {};
    const auto& s = slots[(size_t) o];
    if (s.inst) return {};
    if (s.pending > 0) return "Opening...";
    return s.error.isNotEmpty() ? s.error : juce::String("Not found on this computer");
}

void HostRack::prepareSlot(Slot& s) {
    if (!s.inst) return;
    auto& p = *s.inst;
    p.releaseResources();
    p.disableNonMainBuses();   // the main stereo output (Kontakt's others stay off for now)
    auto layout = p.getBusesLayout();
    if (!layout.outputBuses.isEmpty()) layout.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
    for (auto& in : layout.inputBuses) in = juce::AudioChannelSet::disabled();
    if (p.checkBusesLayoutSupported(layout)) p.setBusesLayout(layout);
    p.setPlayHead(playHead.get());
    p.setRateAndBufferSizeDetails(rate, block);
    p.prepareToPlay(rate, block);
    const int ch = juce::jmax(2, p.getTotalNumInputChannels(), p.getTotalNumOutputChannels());
    s.buf.setSize(ch, juce::jmax(block, 4096), false, true, true);
    s.midi.ensureSize(8192);
}

void HostRack::install(int o, std::unique_ptr<juce::AudioPluginInstance> inst) {
    auto& s = slots[(size_t) o];
    // the instrument's own settings saved with the project (its patch)
    if (inst && s.savedState.isNotEmpty()) {
        juce::MemoryBlock mb;
        if (mb.fromBase64Encoding(s.savedState) && mb.getSize() > 0) inst->setStateInformation(mb.getData(), (int) mb.getSize());
    }
    std::unique_ptr<juce::AudioPluginInstance> old;
    {
        const juce::SpinLock::ScopedLockType l(audioLock);
        old = std::move(s.inst);
        s.inst = std::move(inst);
        s.feed.reset(); s.echo.reset();
        for (auto& c : s.sounding) c.fill(false);
        s.soundingCount = 0; s.tailLeft = 0; s.wantsOff = false;
        if (prepared) prepareSlot(s);
    }
    old.reset();
    // the worker threads, once there's something to play
    if (workers.empty()) {
        const int n = juce::jlimit(0, 15, (int) std::thread::hardware_concurrency() - 1);
        for (int i = 0; i < n; ++i) {
            wake.push_back(std::make_unique<juce::WaitableEvent>());
            workers.emplace_back([this, i] { workerLoop(i); });
        }
    }
}

void HostRack::load(int o, const juce::PluginDescription& desc, std::function<void(bool, const juce::String&)> done, const juce::String& stateBase64) {
    if (o < 0 || o >= kSlots) return;
    auto& s = slots[(size_t) o];
    if (s.window) s.window.reset();
    s.desc = std::make_unique<juce::PluginDescription>(desc);
    s.savedState = stateBase64;
    s.error = {};
    ++s.pending;
    const uint32_t gen = ++s.generation;
    auto a = alive;
    formats.createPluginInstanceAsync(desc, rate, block, [this, a, o, gen, done] (std::unique_ptr<juce::AudioPluginInstance> p, const juce::String& err) {
        if (!*a) return;
        auto& sl = slots[(size_t) o];
        sl.pending = juce::jmax(0, sl.pending - 1);
        if (gen != sl.generation) return;   // something else was chosen meanwhile
        if (!p) { sl.error = err.isNotEmpty() ? err : juce::String("It didn't open"); if (done) done(false, sl.error); return; }
        install(o, std::move(p));
        if (done) done(true, {});
    });
}

bool HostRack::clone(int from, int to, std::function<void(bool, const juce::String&)> done) {
    if (!loaded(from) || to < 0 || to >= kSlots || from == to) return false;
    const juce::PluginDescription desc = *slots[(size_t) from].desc;
    juce::MemoryBlock mb; slots[(size_t) from].inst->getStateInformation(mb);
    load(to, desc, std::move(done), mb.getSize() > 0 ? mb.toBase64Encoding() : juce::String());
    return true;
}

void HostRack::remove(int o) {
    if (o < 0 || o >= kSlots) return;
    auto& s = slots[(size_t) o];
    s.window.reset(); s.shown.store(false);
    ++s.generation;
    std::unique_ptr<juce::AudioPluginInstance> old;
    {
        const juce::SpinLock::ScopedLockType l(audioLock);
        old = std::move(s.inst);
        s.desc.reset(); s.savedState = {}; s.error = {};
        s.feed.reset(); s.echo.reset();
        s.soundingCount = 0; s.tailLeft = 0;
    }
    if (old) old->releaseResources();
    old.reset();
}

void HostRack::showWindow(int o, const juce::String& title) {
    if (!loaded(o)) return;
    auto& s = slots[(size_t) o];
    if (s.window) { s.window->toFront(true); return; }
    // 1.9: no screen attached (a test machine): there is nowhere to show a plug-in window, so don't make one
    if (juce::Desktop::getInstance().getDisplays().getPrimaryDisplay() == nullptr) return;
    auto a = alive;
    s.window = std::make_unique<InstrumentWindow>(*s.inst, title, [this, a, o] {
        juce::MessageManager::callAsync([this, a, o] { if (*a) { slots[(size_t) o].window.reset(); slots[(size_t) o].shown.store(false); } });
    });
    s.shown.store(true);
}
void HostRack::closeWindows() { for (auto& s : slots) { s.window.reset(); s.shown.store(false); } }

// ---------------------------------------------------------------- saved with the project
std::unique_ptr<juce::XmlElement> HostRack::toXml() const {
    auto x = std::make_unique<juce::XmlElement>("Hosted");
    for (int o = 0; o < kSlots; ++o) {
        const auto& s = slots[(size_t) o];
        if (!s.desc) continue;
        auto* e = x->createNewChildElement("Instrument");
        e->setAttribute("output", o);
        if (auto dx = s.desc->createXml()) e->addChildElement(dx.release());
        juce::String st = s.savedState;
        if (s.inst) { juce::MemoryBlock mb; s.inst->getStateInformation(mb); st = mb.toBase64Encoding(); }
        e->setAttribute("state", st);
    }
    return x;
}
void HostRack::fromXml(const juce::XmlElement* x, const std::vector<int>& remap) {
    for (int o = 0; o < kSlots; ++o) if (has(o)) remove(o);
    if (x == nullptr) return;
    for (auto* e : x->getChildWithTagNameIterator("Instrument")) {
        int o = e->getIntAttribute("output", -1);
        if (!remap.empty()) o = o >= 0 && o < (int) remap.size() ? remap[(size_t) o] : -1;   // 1.69.4: an older song: the outputs' new numbers
        juce::PluginDescription d;
        auto* dx = e->getChildByName("PLUGIN");
        if (o < 0 || o >= kSlots || dx == nullptr || !d.loadFromXml(*dx)) continue;
        load(o, d, {}, e->getStringAttribute("state"));
    }
}
void HostRack::markShared(batuta::Shared* sh) const {
    if (sh == nullptr) return;
    for (int o = 0; o < kSlots; ++o) {
        const uint8_t v = has(o) ? 1 : 0;
        if (sh->hosted[o].load(std::memory_order_relaxed) != v) sh->hosted[o].store(v, std::memory_order_relaxed);
    }
}

// ---------------------------------------------------------------- audio
void HostRack::prepare(double sampleRate, int blockSize) {
    const juce::SpinLock::ScopedLockType l(audioLock);
    rate = sampleRate > 0 ? sampleRate : 48000;
    block = juce::jmax(32, blockSize);
    prepared = true;
    for (auto& s : slots) prepareSlot(s);
}
void HostRack::release() {
    const juce::SpinLock::ScopedLockType l(audioLock);
    for (auto& s : slots) if (s.inst) s.inst->releaseResources();
    prepared = false;
}

void HostRack::renderSlot(int o, batuta::Shared* shared, int n) {
    auto& s = slots[(size_t) o];
    s.active = false;
    if (!s.inst || shared == nullptr) return;
    const bool off = s.wantsOff;
    const auto& ev0 = off ? s.feed.allOff() : s.feed.process(*shared, o, jobPlaying, jobPpq, jobBpm, rate, n);
    s.wantsOff = false;
    s.evCopy.assign(ev0.begin(), ev0.end());
    if (off) s.echo.reset();
    else { const int before = s.echo.dropped; s.echo.filter(s.evCopy, batuta::nowNs(), rate); if (s.echo.dropped != before) echoesDropped.fetch_add(s.echo.dropped - before, std::memory_order_relaxed); }
    const auto& ev = s.evCopy;
    s.midi.clear();
    for (auto& m : ev) {
        const int ty = m.status & 0xF0, ch = m.status & 15;
        if (ty == 0x90 && m.d2 > 0) { if (!s.sounding[(size_t) ch][m.d1 & 127]) { s.sounding[(size_t) ch][m.d1 & 127] = true; ++s.soundingCount; } }
        else if (ty == 0x80 || ty == 0x90) { if (s.sounding[(size_t) ch][m.d1 & 127]) { s.sounding[(size_t) ch][m.d1 & 127] = false; --s.soundingCount; } }
        else if (ty == 0xB0 && (m.d1 == 123 || m.d1 == 120)) { for (auto& c : s.sounding) c.fill(false); s.soundingCount = 0; }
        const int at = juce::jlimit(0, juce::jmax(0, n - 1), m.sample);
        if (ty == 0xB0 && m.d1 == 10) continue;   // 1.25: the pan is Batuta's own (on the sound, below): the library keeps its own panning
        // 1.62: the volume too: the Mixer's level goes on the sound (0 dB is CC7 100), not to the library. Many libraries
        // (Symphony Series in Kontakt among them) ignore CC7: the faders reached the instrument and nothing moved
        if (ty == 0xB0 && m.d1 == 7) { s.vol = m.d2 == 0 ? 0.0f : std::pow((float) m.d2 / 100.0f, 2.0f); continue; }
        if (ty == 0xB0 && m.d1 == kArtCC && s.artParam.load() >= 0) {   // 1.9.7: Batuta's articulation: the plug-in's own control, turned to it
            const auto& ps = s.inst->getParameters(); const int pi = s.artParam.load(), st = std::max(2, s.artSteps.load());
            if (pi < ps.size() && ps[pi] != nullptr) ps[pi]->setValue((float) juce::jlimit(0, st - 1, (int) m.d2) / (float) (st - 1));
            continue;
        }
        if (ty == 0x90 && m.d2 > 0) s.notesIn.fetch_add(1, std::memory_order_relaxed);
        if (ty == 0xC0 || ty == 0xD0) s.midi.addEvent(juce::MidiMessage(m.status, m.d1), at);
        else s.midi.addEvent(juce::MidiMessage(m.status, m.d1, m.d2), at);
    }
    // 1.11: while its window is open it always runs: Kontakt runs a library's own pages and buttons (Mixer, Options...)
    // inside its audio, so a resting instrument didn't change page when you clicked
    const bool busy = !ev.empty() || s.soundingCount > 0 || s.shown.load(std::memory_order_relaxed);
    if (busy) s.tailLeft = 4.0;   // its reverb rings out after the last note
    else if (s.tailLeft <= 0) { s.meter.store(0.0f, std::memory_order_relaxed); return; }
    s.tailLeft -= n / rate;
    const int ch = s.buf.getNumChannels();
    if (s.buf.getNumSamples() < n) s.buf.setSize(ch, n, false, false, true);
    s.buf.clear(0, n);
    juce::AudioBuffer<float> piece;
    juce::MidiBuffer part;
    for (int pos = 0; pos < n; pos += block) {   // the plug-in was prepared for `block` samples: longer blocks go in pieces
        const int len = juce::jmin(block, n - pos);
        piece.setDataToReferTo(s.buf.getArrayOfWritePointers(), ch, pos, len);
        part.clear();
        part.addEvents(s.midi, pos, len, -pos);
        s.inst->processBlock(piece, part);
    }
    float pk = 0;
    for (int c = 0; c < juce::jmin(2, ch); ++c) pk = std::max(pk, s.buf.getMagnitude(c, 0, n));
    s.meter.store(pk, std::memory_order_relaxed);
    s.active = true;
}

void HostRack::workerLoop(int i) {
    while (!quit.load()) {
        wake[(size_t) i]->wait(100);
        if (quit.load()) break;
        const int count = jobCount;
        for (int j = 0; j < count; ++j)
            if (!claimed[(size_t) j].exchange(true, std::memory_order_acq_rel)) { renderSlot(jobs[(size_t) j], jobShared, jobN); jobsDone.fetch_add(1, std::memory_order_acq_rel); }
    }
}

// each instrument playing this block is a job: the worker threads and the audio thread take them one by one
// (each one only once), and the audio thread waits for the last
void HostRack::runJobs() {
    jobsDone.store(0, std::memory_order_release);
    for (int j = 0; j < jobCount; ++j) claimed[(size_t) j].store(false, std::memory_order_release);
    if (jobCount > 1) for (auto& w : wake) w->signal();
    for (int j = 0; j < jobCount; ++j)
        if (!claimed[(size_t) j].exchange(true, std::memory_order_acq_rel)) { renderSlot(jobs[(size_t) j], jobShared, jobN); jobsDone.fetch_add(1, std::memory_order_acq_rel); }
    while (jobsDone.load(std::memory_order_acquire) < jobCount) std::this_thread::yield();   // the last ones, on other cores
}

void HostRack::process(batuta::Shared* shared, const Outs& outs, int n, bool playing, double ppq, double bpm, const juce::AudioPlayHead::PositionInfo& pos) {
    const juce::SpinLock::ScopedTryLockType l(audioLock);
    if (!l.isLocked() || !prepared) return;
    const auto t0 = std::chrono::steady_clock::now();
    playHead->pos = pos;
    jobCount = 0;
    for (int o = 0; o < kSlots; ++o) if (slots[(size_t) o].inst) jobs[(size_t) jobCount++] = o;
    if (jobCount == 0) { playingCount.store(0); loadNow.store(0); masterPeakL.store(0.0f); masterPeakR.store(0.0f); return; }
    jobShared = shared; jobN = n; jobPlaying = playing; jobPpq = ppq; jobBpm = bpm;
    runJobs();
    int playingNowN = 0;
    for (int j = 0; j < jobCount; ++j) {
        auto& s = slots[(size_t) jobs[(size_t) j]];
        if (!s.active) { s.post.store(0.0f, std::memory_order_relaxed); continue; }
        int bus = mixOf[(size_t) jobs[(size_t) j]].load(std::memory_order_relaxed);
        if (bus >= 16 || outs.L[(size_t) bus] == nullptr) bus = 0;   // that output isn't on: the main one
        float* L = outs.L[(size_t) bus]; float* R = outs.R[(size_t) bus];
        if (L == nullptr) continue;
        ++playingNowN;
        const float* a = s.buf.getReadPointer(0);
        const float* b = s.buf.getNumChannels() > 1 ? s.buf.getReadPointer(1) : a;
        const float g = outGain.load(std::memory_order_relaxed), mg = master.load(std::memory_order_relaxed);
        // 1.25: the Mixer's pan, on the sound itself, so it works with every library and every DAW (before, a CC10 that
        // many libraries ignore). A balance, as Logic pans a stereo track: the other side goes down, this side stays
        const int o = jobs[(size_t) j];
        const int pv = shared != nullptr && o < batuta::kOutputs ? (int) shared->pan[o].load(std::memory_order_relaxed) : 0xff;
        // 1.52: a real stereo pan, not a balance: towards the left, the right side's sound moves over to the left (and the
        // other way round). The balance only turned the far side down: a third of the way across was under 2 dB, unheard
        const float pt = pv != 0xff ? juce::jlimit(-1.0f, 1.0f, (pv - 64) / 63.0f) : 0.0f;
        const float tdb = trimDb[(size_t) o].load(std::memory_order_relaxed), tg = tdb == 0.0f ? 1.0f : std::pow(10.0f, tdb / 20.0f);
        const float vt = s.vol * tg, v0 = s.volP;   // 1.62: the Mixer's level and the library's trim, on the sound
        const float p0 = s.panP, m0 = s.panM, inv = n > 0 ? 1.0f / (float) n : 1.0f;
        float pkPost = 0;   // 1.70.4: measured only (the meters)
        if (R) {
            for (int i = 0; i < n; ++i) {
                const float f = (float) i * inv, pp = p0 + (pt - p0) * f, mm = (m0 + (mg - m0) * f) * g * (v0 + (vt - v0) * f);   // glides, no click (the MASTER fader, the volume too)
                const float l = a[i], r = b[i];
                if (pp <= 0) { const float dl = mm * (l + r * -pp), dr = mm * r * (1.0f + pp); L[i] += dl; R[i] += dr; pkPost = std::max(pkPost, std::max(std::abs(dl), std::abs(dr))); }
                else { const float dr = mm * (r + l * pp), dl = mm * l * (1.0f - pp); R[i] += dr; L[i] += dl; pkPost = std::max(pkPost, std::max(std::abs(dl), std::abs(dr))); }
            }
        }
        else for (int i = 0; i < n; ++i) { const float dl = 0.5f * g * mg * vt * (a[i] + b[i]); L[i] += dl; pkPost = std::max(pkPost, std::abs(dl)); }
        s.post.store(pkPost, std::memory_order_relaxed);
        s.panP = pt; s.panM = mg; s.volP = vt;
    }
    playingCount.store(playingNowN);
    {   // 1.70.4: Batuta's whole output, for the Master meter (only measured)
        float pl = 0, pr = 0;
        for (int b = 0; b < 16; ++b) {
            if (outs.L[(size_t) b] == nullptr) continue;
            for (int i = 0; i < n; ++i) pl = std::max(pl, std::abs(outs.L[(size_t) b][i]));
            if (outs.R[(size_t) b] != nullptr) for (int i = 0; i < n; ++i) pr = std::max(pr, std::abs(outs.R[(size_t) b][i]));
        }
        masterPeakL.store(pl, std::memory_order_relaxed); masterPeakR.store(outs.R[0] != nullptr ? pr : pl, std::memory_order_relaxed);
    }
    const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    const double blockSec = n / rate;
    const float ld = blockSec > 0 ? (float) (took / blockSec) : 0.0f;
    loadNow.store(loadNow.load() * 0.9f + ld * 0.1f);
}

#if !JUCE_MAC
juce::String batutaAudioUnitName(const juce::String&) { return {}; }
#endif
