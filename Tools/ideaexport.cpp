// Development tool: Batuta's ideas, written as a table Synthfonía compiles in (Source/BatutaIdeas.inc), so every idea
// has a Synthfonía ensemble made from what it really is: its kind, its layers (role, figure, rate, instruments,
// register, articulation), its energy, density, register, swing and moods.
//   g++ -std=c++17 -O1 -I Source -I engine/include Tools/ideaexport.cpp libbatutacore.a liborchmusic.a -o ideaexport
//   ./ideaexport > ../synthfonia/Source/BatutaIdeas.inc
#include "core/Music.h"
#include <cstdio>
#include <string>

using namespace bt;

static std::string esc(const std::string& s) {
    std::string o; for (unsigned char c : s) { if (c == '"' || c == '\\') { o += '\\'; o += (char) c; } else if (c < 32) o += ' '; else o += (char) c; }
    return o;
}

int main() {
    const auto& v = builtInIdeas();
    std::printf("// Made by Batuta's Tools/ideaexport.cpp from Batuta %s: %d ideas. Don't edit: run the tool again.\n", BATUTA_VERSION, (int) v.size());
    std::printf("// name, says, kind (0 full, 1 rhythm, 2 lead, 3 percussion), group, moods, energy, density, register, swing, meter,\n");
    std::printf("// layers: role, figure, rate (beats a step, 0 auto), families (1 strings 2 brass 4 woodwinds 8 keys 16 percussion\n");
    std::printf("// 32 drums 64 choir), register (-1 low, 0 middle, 1 high), articulation, octave, level, players, percussion items\n");
    for (const auto& idea : v) {
        std::string moods; for (auto& m : ideaMoods(idea)) moods += (moods.empty() ? "" : ",") + m;
        std::printf("I(\"%s\", \"%s\", %d, \"%s\", \"%s\", %.2ff, %.2ff, %.2ff, %.2ff, \"%s\", {", esc(idea.name).c_str(), esc(idea.says).c_str(), ideaKind(idea),
                    esc(ideaGroup(idea)).c_str(), esc(moods).c_str(), idea.energy, idea.density, idea.reg, idea.swing, esc(idea.meter).c_str());
        bool first = true;
        for (const auto& l : idea.layers) {
            int fam = 0, n = 0; double mid = 0;
            for (int p : l.parts) {
                if (p < 0 || p >= kParts) continue;
                const auto& d = part(p);
                const std::string id = d.id;
                if (id == "free1" || id == "free2") { fam |= 64; mid += 64; ++n; continue; }   // the free slots: a choir or celesta in most ideas
                switch (d.family) { case Family::Strings: fam |= 1; break; case Family::Brass: fam |= 2; break; case Family::Woodwind: fam |= 4; break;
                                    case Family::Keys: fam |= 8; break; case Family::Percussion: fam |= 16; break; case Family::Drums: fam |= 32; break; }
                mid += 0.5 * (d.comfortLow + d.comfortHigh); ++n;
            }
            if (!l.perc.empty()) fam |= 16;
            const double m = n ? mid / n + 12 * l.octave : 60;
            const int reg = m < 52 ? -1 : m > 74 ? 1 : 0;
            std::printf("%s{%d, %d, %.4ff, %d, %d, \"%s\", %d, %d, %d, %d}", first ? "" : ", ", (int) l.role, (int) l.figure, l.rate == Rate::Auto ? 0.0 : rateBeats(l.rate),
                        fam, reg, l.art == Art::Auto ? "" : artName(l.art), l.octave, l.level, n, (int) l.perc.size());
            first = false;
        }
        std::printf("}),\n");
    }
    return 0;
}
