// 1.4 (Synthfonía) / 1.27 (Batuta): where Batuta's own playback is, for anything of Score Design Lab's on the same
// computer. Batuta plays on its own while Logic is stopped (click a bar, press play); Synthfonía follows it there too.
// A small block of shared memory, written by Batuta's audio thread every block, read by Synthfonía's. No locks.
// (The same file is in both projects: keep them the same.)
#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#if defined(_WIN32)
namespace sdl { void* openSharedBlockWin(const wchar_t* name, unsigned long size); }   // TransportWin.cpp (no windows.h here)
#endif
#if defined(__APPLE__) || defined(__linux__)
 #include <fcntl.h>
 #include <sys/mman.h>
 #include <sys/stat.h>
 #include <unistd.h>
#endif

namespace sdl {
struct Transport {
    std::atomic<uint32_t> magic;       // kTransportMagic once made
    std::atomic<uint32_t> previewing;  // 1: Batuta plays on its own (Logic stopped)
    std::atomic<uint64_t> stampNs;     // when beat was written (steady clock)
    std::atomic<double> beat, bpm;     // quarter notes from the song's start, and the tempo, at stampNs
    std::atomic<uint32_t> songSerial;  // goes up every time Batuta's song changes (its file is rewritten soon after)
    std::atomic<uint64_t> aliveNs;     // 1.46 / Synthfonia 1.7: Batuta is open (every Batuta writes this many times a second)
};
constexpr uint32_t kTransportMagic = 0x53444C54;   // "SDLT"
inline uint64_t transportNowNs() { return (uint64_t) std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
// the block (made by whichever opens it first); nullptr where there's no shared memory
inline Transport* openTransport() {
#if defined(__APPLE__) || defined(__linux__)
    static Transport* t = [] () -> Transport* {
        // 1.50 / Synthfonia 1.7.1: a new name (the block grew: aliveNs), and sized only when it is new. On a Mac a shared
        // block can be sized once: sizing it again failed, so the second one to open it (and every one, after the block
        // grew) got nothing and Synthfonia never saw Batuta ("Batuta isn't open")
        const int fd = shm_open("/sdl-transport-2", O_RDWR | O_CREAT, 0666);
        if (fd < 0) return nullptr;
        struct stat st {};
        if (fstat(fd, &st) != 0) { close(fd); return nullptr; }
        if ((size_t) st.st_size < sizeof(Transport)) {
            if (ftruncate(fd, (off_t) sizeof(Transport)) != 0 && (fstat(fd, &st) != 0 || (size_t) st.st_size < sizeof(Transport))) { close(fd); return nullptr; }
        }
        void* mem = mmap(nullptr, sizeof(Transport), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);
        if (mem == MAP_FAILED) return nullptr;
        auto* s = static_cast<Transport*>(mem);
        uint32_t expected = 0;
        if (s->magic.compare_exchange_strong(expected, kTransportMagic)) { s->previewing.store(0); s->stampNs.store(0); s->beat.store(0); s->bpm.store(120); s->songSerial.store(0); }
        return s->magic.load() == kTransportMagic ? s : nullptr;
    }();
    return t;
#elif defined(_WIN32)
    // 1.73: Windows: the same block, as a named mapping every Batuta and Synthfonía of this user opens
    static Transport* t = [] () -> Transport* {
        void* mem = openSharedBlockWin(L"Local\\sdl-transport-2", (unsigned long) sizeof(Transport));
        if (mem == nullptr) return nullptr;
        auto* s = static_cast<Transport*>(mem);   // a new mapping starts zeroed
        uint32_t expected = 0;
        if (s->magic.compare_exchange_strong(expected, kTransportMagic)) { s->previewing.store(0); s->stampNs.store(0); s->beat.store(0); s->bpm.store(120); s->songSerial.store(0); }
        return s->magic.load() == kTransportMagic ? s : nullptr;
    }();
    return t;
#else
    return nullptr;
#endif
}
// Batuta's playback position now, if it plays on its own (-1: it doesn't)
inline double batutaPreviewBeat(double* bpmOut = nullptr) {
    auto* t = openTransport();
    if (t == nullptr || t->previewing.load(std::memory_order_acquire) == 0) return -1;
    const uint64_t now = transportNowNs(), at = t->stampNs.load(std::memory_order_acquire);
    if (at == 0 || now < at || now - at > 300000000ull) return -1;   // nothing written for 0.3 s: it stopped (or quit)
    const double bpm = t->bpm.load(), b = t->beat.load();
    if (bpmOut) *bpmOut = bpm;
    return b + (double) (now - at) * 1e-9 * bpm / 60.0;
}
// 1.46 / Synthfonia 1.7: is a Batuta open right now? (its song file stays on disk after it closes: an old song, often a demo)
inline bool batutaAlive() {
    auto* t = openTransport();
    if (t == nullptr) return false;
    const uint64_t now = transportNowNs(), at = t->aliveNs.load(std::memory_order_acquire);
    return at != 0 && now >= at && now - at < 3000000000ull;
}
inline void batutaHeartbeat() { if (auto* t = openTransport()) t->aliveNs.store(transportNowNs(), std::memory_order_release); }
}
