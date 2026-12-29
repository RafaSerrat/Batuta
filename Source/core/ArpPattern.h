#pragma once
// 1.4.3: the arpeggio patterns, shared by the written song (Arrange.cpp) and live play (link/Players.h).
// Each returns which note of a ladder (low to high, n notes) step k plays.
#include <cstdint>
#include <algorithm>

namespace batuta {
enum ArpKind : uint8_t { kArpKUp = 0, kArpKDown, kArpKUpDown, kArpKDownUp, kArpKThirds, kArpKFourths, kArpKRandom, kArpKPedal, kArpKInOut,
               kArpKScaleWave, kArpKTurns, kArpKCascade, kArpKSighs };   // 1.67: moving through the key (on a scale ladder)

inline uint32_t arpHash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }

inline int arpIndex(int kind, long k, int n) {
    if (n <= 1) return 0;
    if (k < 0) k = -k;
    switch (kind) {
        case kArpKDown: return n - 1 - (int) (k % n);
        case kArpKUpDown: { const int per = 2 * n - 2; const int m = (int) (k % per); return m < n ? m : per - m; }
        case kArpKDownUp: { const int per = 2 * n - 2; const int m = (int) (k % per); return m < n ? n - 1 - m : n - 1 - (per - m); }
        case kArpKThirds: {   // up in broken thirds: 1 3 2 4 3 5 ... (on a scale: real thirds)
            if (n < 3) return (int) (k % n);
            const int span = n - 2; const long pair = k / 2;
            return (int) (pair % span) + (k % 2 ? 2 : 0);
        }
        case kArpKFourths: {  // up in broken fourths: 1 4 2 5 3 6 ...
            if (n < 4) return (int) (k % n);
            const int span = n - 3; const long pair = k / 2;
            return (int) (pair % span) + (k % 2 ? 3 : 0);
        }
        case kArpKRandom: {   // the notes in a random order: each round plays every note once, never one note twice in a row
            const int m = std::min(n, 16);
            auto perm = [m] (long block, int* out) {
                for (int i = 0; i < m; ++i) out[i] = i;
                for (int i = m - 1; i > 0; --i) { const int r = (int) (arpHash((uint32_t) block * 2654435761u + (uint32_t) i * 40503u + 7u) % (uint32_t) (i + 1)); std::swap(out[i], out[r]); }
            };
            int cur[16], prev[16];
            const long block = k / m; perm(block, cur);
            if (block > 0) { perm(block - 1, prev); if (cur[0] == prev[m - 1]) std::swap(cur[0], cur[m / 2]); }
            return cur[k % m];
        }
        case kArpKPedal: {    // the low note between each of the others: 1 2 1 3 1 4 ...
            if (k % 2 == 0) return 0;
            return 1 + (int) ((k / 2) % (n - 1));
        }
        case kArpKInOut: {    // from the outside in, then back out: 1 n 2 n-1 ... and back
            const int per = 2 * n - 2; const int m = (int) (k % per);
            const int j = m < n ? m : per - m;
            return j % 2 == 0 ? j / 2 : n - 1 - j / 2;
        }
        // 1.67: on the scale ladder (low to high, the chord's lowest note first: steps 0, 2, 4 are the chord's notes)
        case kArpKScaleWave: {   // up the scale and back down, across an octave: 1 2 3 4 5 6 7 8 7 6 ...
            const int top = std::min(n, 8); if (top < 2) return 0;
            const int per = 2 * top - 2; const int m = (int) (k % per); return m < top ? m : per - m;
        }
        case kArpKTurns: {       // round the 3rd, then the 5th, then the octave: the note, above, the note, below
            static const int t[16] = {2, 3, 2, 1, 4, 5, 4, 3, 2, 1, 0, 1, 7, 8, 7, 6};   // (every step 0-8 once in a round: live and the playback count the same ladder)
            const int i = t[k % 16]; return i < n ? i : n - 1 - (i - n) % n;
        }
        case kArpKCascade: {     // falling thirds from the top: 8 6 7 5 6 4 5 3 (then again)
            static const int c[16] = {7, 5, 6, 4, 5, 3, 4, 2, 3, 1, 2, 0, 4, 2, 3, 1};
            const int i = c[k % 16]; return i < n ? i : n - 1 - (i - n) % n;
        }
        case kArpKSighs: {       // each pair: the step above a chord note, then the chord note (4-3, 6-5, 9-8)
            static const int sg[16] = {1, 0, 3, 2, 5, 4, 8, 7, 6, 5, 4, 3, 1, 0, 3, 2};
            const int i = sg[k % 16]; return i < n ? i : n - 1 - (i - n) % n;
        }
        default: return (int) (k % n);
    }
}

// 1.69.1: each movement in the key has 24 shapes, not one: variation 1 is the shape above, variations 2-24 these
// (every moving idea has its own). Steps index the same scale ladder (0 is the chord's lowest note).
static const signed char kMoveWave[23][16] = {
    {0, 1, 2, 3, 4, 3, 2, 1, 2, 3, 4, 5, 6, 5, 4, 3},
    {4, 3, 2, 1, 0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3},
    {0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3, 4, 5, 6, 7},
    {7, 6, 5, 4, 3, 2, 1, 0, 1, 2, 3, 4, 3, 2, 1, 0},
    {0, 2, 1, 3, 2, 4, 3, 5, 4, 6, 5, 7, 6, 5, 4, 2},
    {7, 5, 6, 4, 5, 3, 4, 2, 3, 1, 2, 0, 2, 4, 5, 7},
    {0, 1, 2, 1, 2, 3, 4, 3, 4, 5, 6, 5, 6, 7, 8, 7},
    {2, 3, 4, 5, 4, 3, 2, 1, 0, 1, 2, 3, 2, 1, 0, 1},
    {4, 5, 6, 7, 8, 7, 6, 5, 4, 3, 2, 3, 4, 5, 4, 3},
    {0, 0, 1, 2, 3, 3, 4, 5, 6, 6, 5, 4, 3, 3, 2, 1},
    {0, 1, 2, 3, 4, 5, 4, 3, 2, 1, 0, 1, 2, 1, 0, 1},
    {7, 6, 5, 4, 5, 6, 7, 6, 5, 4, 3, 2, 3, 4, 5, 4},
    {0, 2, 4, 3, 2, 1, 0, 1, 2, 4, 6, 5, 4, 3, 2, 3},
    {4, 2, 0, 1, 2, 3, 4, 5, 6, 4, 2, 3, 4, 5, 6, 7},
    {0, 1, 0, 1, 2, 3, 2, 3, 4, 5, 4, 5, 6, 7, 6, 7},
    {7, 6, 7, 6, 5, 4, 5, 4, 3, 2, 3, 2, 1, 0, 1, 0},
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 7, 6, 5, 4, 3, 2, 1},
    {3, 2, 1, 0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3, 4},
    {0, 1, 2, 3, 2, 3, 4, 5, 4, 5, 6, 7, 6, 5, 3, 1},
    {2, 1, 0, 1, 2, 3, 4, 3, 2, 3, 4, 5, 6, 5, 4, 3},
    {4, 3, 4, 5, 6, 5, 6, 7, 6, 5, 4, 3, 2, 3, 2, 1},
    {0, 1, 2, 3, 4, 4, 3, 2, 1, 1, 2, 3, 4, 4, 5, 6},
    {6, 5, 4, 3, 2, 1, 0, 0, 1, 2, 3, 4, 5, 6, 7, 7}};
static const signed char kMoveTurns[23][16] = {
    {0, 1, 0, 1, 2, 3, 2, 1, 4, 5, 4, 3, 7, 8, 7, 6},
    {4, 3, 4, 5, 2, 1, 2, 3, 0, 1, 0, 1, 2, 3, 4, 3},
    {2, 1, 2, 3, 2, 1, 2, 3, 4, 3, 4, 5, 4, 3, 4, 5},
    {7, 6, 7, 8, 4, 3, 4, 5, 2, 1, 2, 3, 0, 1, 2, 3},
    {0, 1, 2, 1, 2, 3, 4, 3, 4, 5, 7, 5, 4, 3, 2, 1},
    {2, 3, 1, 2, 4, 5, 3, 4, 7, 8, 6, 7, 4, 5, 3, 4},
    {4, 5, 4, 3, 4, 5, 4, 3, 2, 3, 2, 1, 2, 3, 2, 1},
    {0, 1, 0, 1, 0, 2, 1, 2, 4, 3, 4, 2, 4, 7, 6, 7},
    {2, 3, 2, 3, 4, 5, 4, 5, 7, 8, 7, 8, 4, 5, 4, 3},
    {7, 8, 7, 6, 7, 6, 4, 5, 4, 3, 4, 2, 0, 1, 2, 4},
    {0, 2, 1, 2, 4, 2, 3, 4, 7, 4, 6, 7, 4, 2, 3, 2},
    {4, 3, 2, 3, 4, 5, 6, 5, 4, 3, 2, 1, 0, 1, 2, 3},
    {2, 1, 0, 1, 2, 1, 0, 1, 2, 3, 4, 3, 2, 3, 4, 5},
    {0, 1, 0, 1, 0, 1, 2, 1, 2, 3, 2, 3, 2, 3, 4, 3},
    {7, 6, 7, 6, 4, 5, 4, 5, 2, 1, 2, 1, 0, 1, 0, 1},
    {2, 4, 3, 2, 1, 2, 0, 2, 4, 7, 6, 5, 4, 5, 3, 4},
    {0, 1, 2, 3, 2, 1, 2, 3, 4, 5, 4, 3, 4, 5, 7, 6},
    {4, 5, 3, 4, 2, 3, 1, 2, 0, 1, 1, 0, 2, 4, 7, 4},
    {0, 0, 1, 0, 2, 2, 3, 2, 4, 4, 5, 4, 7, 7, 8, 7},
    {7, 8, 6, 7, 7, 8, 6, 7, 4, 5, 3, 4, 4, 5, 3, 4},
    {2, 1, 2, 4, 2, 1, 2, 4, 2, 3, 2, 0, 2, 3, 2, 0},
    {0, 1, 2, 4, 3, 2, 4, 5, 4, 3, 2, 1, 2, 3, 1, 2},
    {4, 3, 4, 7, 6, 7, 4, 3, 4, 2, 1, 2, 0, 1, 2, 3}};
static const signed char kMoveFall[23][16] = {
    {8, 6, 7, 5, 6, 4, 5, 3, 4, 2, 3, 1, 2, 0, 1, 0},
    {7, 5, 3, 1, 6, 4, 2, 0, 7, 5, 3, 1, 4, 2, 0, 2},
    {4, 2, 3, 1, 2, 0, 1, 0, 7, 5, 6, 4, 5, 3, 4, 2},
    {7, 5, 6, 4, 7, 5, 6, 4, 5, 3, 4, 2, 3, 1, 2, 0},
    {8, 7, 5, 6, 4, 5, 3, 4, 2, 3, 1, 2, 0, 1, 2, 4},
    {6, 4, 2, 4, 5, 3, 1, 3, 4, 2, 0, 2, 3, 1, 2, 0},
    {7, 6, 5, 3, 6, 5, 4, 2, 5, 4, 3, 1, 4, 3, 2, 0},
    {7, 5, 7, 4, 6, 4, 6, 3, 5, 3, 5, 2, 4, 2, 4, 0},
    {4, 2, 0, 2, 4, 2, 0, 2, 3, 1, 0, 1, 2, 0, 1, 0},
    {8, 6, 4, 2, 7, 5, 3, 1, 6, 4, 2, 0, 4, 2, 1, 0},
    {7, 5, 6, 4, 5, 3, 4, 2, 4, 6, 5, 7, 6, 4, 5, 3},
    {5, 3, 4, 2, 3, 1, 2, 0, 5, 3, 4, 2, 3, 1, 0, 0},
    {7, 7, 5, 5, 6, 6, 4, 4, 5, 5, 3, 3, 4, 4, 2, 2},
    {6, 4, 5, 3, 2, 4, 3, 1, 0, 2, 1, 3, 4, 2, 3, 1},
    {8, 5, 7, 4, 6, 3, 5, 2, 4, 1, 3, 0, 2, 0, 1, 0},
    {7, 5, 3, 5, 6, 4, 2, 4, 5, 3, 1, 3, 4, 2, 0, 0},
    {3, 1, 2, 0, 7, 5, 6, 4, 3, 1, 2, 0, 5, 3, 4, 2},
    {7, 5, 6, 7, 5, 3, 4, 5, 3, 1, 2, 3, 1, 0, 1, 2},
    {8, 6, 7, 5, 6, 4, 7, 5, 6, 4, 5, 3, 4, 2, 3, 1},
    {4, 6, 2, 4, 0, 2, 1, 3, 4, 6, 5, 7, 3, 5, 2, 4},
    {6, 4, 5, 3, 4, 2, 3, 1, 2, 1, 0, 1, 2, 3, 4, 5},
    {7, 5, 4, 2, 1, 3, 2, 0, 7, 5, 4, 2, 3, 1, 2, 0},
    {5, 3, 6, 4, 7, 5, 4, 2, 3, 1, 4, 2, 3, 1, 2, 0}};
static const signed char kMoveSighs[23][16] = {
    {1, 0, 1, 0, 3, 2, 3, 2, 5, 4, 5, 4, 8, 7, 8, 7},
    {8, 7, 5, 4, 3, 2, 1, 0, 8, 7, 5, 4, 3, 2, 1, 0},
    {1, 0, 1, 2, 3, 4, 6, 7, 8, 7, 5, 4, 3, 2, 1, 0},
    {5, 4, 3, 2, 5, 4, 3, 2, 1, 0, 3, 2, 5, 4, 8, 7},
    {1, 0, 0, 0, 3, 2, 2, 2, 5, 4, 4, 4, 3, 2, 2, 2},
    {3, 2, 5, 4, 3, 2, 1, 0, 3, 2, 5, 4, 8, 7, 5, 4},
    {6, 4, 5, 4, 3, 2, 3, 2, 1, 0, 1, 0, 3, 2, 1, 0},
    {1, 0, 3, 2, 1, 0, 3, 2, 5, 4, 3, 2, 1, 0, 1, 0},
    {8, 7, 8, 7, 6, 4, 5, 4, 3, 2, 3, 2, 1, 0, 1, 0},
    {1, 0, 5, 4, 3, 2, 8, 7, 5, 4, 3, 2, 1, 0, 2, 0},
    {1, 0, 1, 0, 1, 2, 3, 2, 3, 4, 5, 4, 6, 7, 8, 7},
    {5, 4, 4, 3, 2, 2, 1, 0, 5, 4, 4, 3, 2, 2, 3, 2},
    {3, 2, 3, 4, 5, 4, 5, 6, 8, 7, 6, 5, 4, 3, 2, 0},
    {8, 7, 6, 4, 5, 4, 3, 2, 3, 2, 1, 0, 1, 0, 2, 4},
    {1, 0, 3, 2, 5, 4, 8, 7, 9, 7, 6, 4, 5, 4, 3, 2},
    {3, 2, 2, 1, 1, 0, 0, 1, 0, 1, 2, 3, 4, 3, 2, 2},
    {5, 4, 1, 0, 5, 4, 1, 0, 6, 4, 3, 2, 6, 4, 3, 2},
    {8, 7, 7, 5, 5, 4, 4, 2, 2, 1, 1, 0, 2, 4, 7, 8},
    {1, 0, 0, 1, 3, 2, 2, 3, 5, 4, 4, 5, 3, 2, 2, 1},
    {4, 3, 4, 2, 3, 2, 3, 1, 2, 1, 2, 0, 1, 0, 1, 2},
    {6, 5, 6, 4, 7, 8, 7, 5, 6, 4, 5, 4, 3, 2, 1, 0},
    {2, 1, 2, 1, 0, 1, 0, 1, 2, 3, 2, 3, 4, 3, 4, 3},
    {5, 4, 3, 2, 1, 0, 1, 2, 3, 2, 5, 4, 6, 4, 8, 7}};
// 1.69.1: the shape that plays: the idea's own (0-23) moved on by the numbered variation (1 the idea's own), 1-24
// (25-96: the same 24 shapes started at another point of their round and one, two or three steps higher in the scale:
// other notes, the same character; 96 lines per movement)
inline int moveVariation(int moveShape, int variation) { return ((std::max(0, moveShape) + std::max(1, variation) - 1) % 96) + 1; }
inline int moveIndex(int kind, int variation, long k, int n) {
    if (n <= 1) return 0;
    if (k < 0) k = -k;
    int lift = 0;
    if (variation > 24) { static const int rot[4] = {0, 8, 4, 12}; const int g = std::min(3, (variation - 1) / 24); variation -= 24 * g; k += rot[g]; lift = g; }
    if (variation <= 1) { const int i = arpIndex(kind, k, n) + lift; return i < n ? i : n - 1 - (i - n) % n; }
    const signed char* row = nullptr; const int v = (variation - 2) % 23;
    switch (kind) {
        case kArpKScaleWave: row = kMoveWave[v]; break;
        case kArpKTurns: row = kMoveTurns[v]; break;
        case kArpKCascade: row = kMoveFall[v]; break;
        case kArpKSighs: row = kMoveSighs[v]; break;
        default: return arpIndex(kind, k, n);
    }
    const int i = row[k % 16] + lift;
    return i < n ? i : n - 1 - (i - n) % n;
}
}  // namespace batuta
