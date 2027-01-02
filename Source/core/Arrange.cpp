// The arranger: your music + the plan (sections, ideas, colour, your settings)
// -> what each of the 24 instruments plays, with an articulation on every note.
#include "Music.h"
#include "ArpPattern.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <atomic>
#include <map>
#include <set>

namespace bt {

// ---------------------------------------------------------------- ideas
int ideaCount(const Plan& p) { return (int) builtInIdeas().size() + (int) p.mine.size(); }
const Idea& ideaAt(const Plan& p, int i) {
    const auto& b = builtInIdeas();
    if (i >= 0 && i < (int) b.size()) return b[(size_t) i];
    const int m = i - (int) b.size();
    if (m >= 0 && m < (int) p.mine.size()) return p.mine[(size_t) m];
    return b.front();
}
Idea tweaked(const Plan& p, int i) {
    Idea d = ideaAt(p, i);
    auto it = p.tweaks.find(i);
    if (it != p.tweaks.end()) {
        if (it->second.energy >= 0) d.energy = it->second.energy;
        if (it->second.density >= 0) d.density = it->second.density;
        if (it->second.reg >= 0) d.reg = it->second.reg;
        if (it->second.swing >= 0) d.swing = it->second.swing;
    }
    return d;
}

bool partOnAt(const Plan& plan, int si, int p) {
    if (p < 0 || p >= kParts) return false;
    if (si >= 0 && si < (int) plan.sections.size() && plan.sections[(size_t) si].ensembleSec != -2) return plan.sections[(size_t) si].partOnSec[(size_t) p];
    return plan.partOn[(size_t) p];
}
Colour colourAt(const Plan& plan, int si, Colour songColour) {
    if (si >= 0 && si < (int) plan.sections.size() && plan.sections[(size_t) si].colourSec >= 0 && plan.sections[(size_t) si].colourSec < (int) Colour::Count) return (Colour) plan.sections[(size_t) si].colourSec;
    return songColour;
}
static void sectionKnobs(Idea& d, const Section& s) {
    if (s.energySec >= 0) d.energy = s.energySec;
    if (s.densitySec >= 0) d.density = s.densitySec;
    if (s.regSec >= 0) d.reg = s.regSec;
    if (s.swingSec >= 0) d.swing = s.swingSec;
}
Idea sectionTweaked(const Plan& plan, int si, int i) {
    Idea d = tweaked(plan, i);
    if (si >= 0 && si < (int) plan.sections.size()) sectionKnobs(d, plan.sections[(size_t) si]);
    return d;
}
float tweakedEnergy(const Plan& p, int i) {   // 1.4: the same as tweaked(p, i).energy, without copying the idea
    auto it = p.tweaks.find(i);
    if (it != p.tweaks.end() && it->second.energy >= 0) return it->second.energy;
    return ideaAt(p, i).energy;
}
static bool tuneRole(Role r) { return r == Role::Melody || r == Role::SecondVoice || r == Role::Counter || r == Role::Countermelody || r == Role::Colour; }
static bool percPart(int p) { return isDrum(p) || p == Ti; }
// 1.61: the register of your hands (the mean of the chord you hold against F4), in octaves, kept while your hands stay
// in one position: it moves only when the chord sits most of an octave away from where they were. Before, each chord
// was rounded on its own, so in one hand position G-B-D under middle C went down an octave and C-E-G next to it didn't:
// octaves that came and went. The same chord an octave higher or lower still always moves (99: no chord yet).
static int handsZone(double mean, int prev) {
    const double raw = (mean - 65.0) / 12.0;
    const int from = prev == 99 ? 0 : prev;
    if (std::fabs(raw - from) < 0.75) return from;
    return std::clamp((int) std::lround(raw), -2, 2);
}
int ideaKind(const Idea& id) {
    bool tune = false, other = false, melody = false, perc = !id.layers.empty();
    for (auto& l : id.layers) {
        if (tuneRole(l.role)) tune = true; else other = true;
        if (l.role == Role::Melody || l.role == Role::AsWritten) melody = true;   // as you play it: a whole ensemble
        for (int p : l.parts) if (!percPart(p)) perc = false;
        if (l.parts.empty() && l.perc.empty()) perc = false;   // 1.4.7: a layer of the percussion beyond the orchestra's is percussion too
    }
    if (perc && !tune) return 3;
    if (tune && !other) return 2;
    return melody ? 0 : 1;
}
// 1.9.7: moods, for finding an idea by how it feels (from its name and words, its energy and density, its instruments)
const std::vector<std::string>& moodNames() { static const std::vector<std::string> v = {"Epic", "Heroic", "Driving", "Tense", "Dark", "Tender", "Calm", "Ethereal", "Playful", "Exotic"}; return v; }
std::vector<std::string> ideaMoods(const Idea& id) {
    std::string t = id.name + " " + id.says + " " + id.family; for (auto& c : t) c = (char) std::tolower((unsigned char) c);
    auto any = [&t] (std::initializer_list<const char*> ws) { for (auto* w : ws) if (t.find(w) != std::string::npos) return true; return false; };
    bool brassTune = false, sparkle = false, world = false, moving = false, low = false, plucked = false;
    for (auto& l : id.layers) {
        for (int p : l.parts) { if (l.role == Role::Melody && (p == Hn || p == Tp || p == Tb)) brassTune = true; if (p == Gl || p == Hp || p == Pn2) sparkle |= l.role != Role::Bass; if ((p == Vc || p == Cb || p == Tu || p == Bn) && (l.role == Role::Melody)) low = true; }
        world |= l.world > 0;
        moving |= (l.figure == Figure::Ostinato || l.figure == Figure::Pulse) && (l.rate == Rate::Eighth || l.rate == Rate::Sixteenth || l.rate == Rate::SixteenthTriplet || l.rate == Rate::EighthTriplet || l.rate == Rate::ThirtySecond);
        plucked |= l.art == Art::Pizzicato || l.figure == Figure::PizzWalk;
    }
    const float e = id.energy, dn = id.density;
    std::vector<std::string> m;
    if (e >= 0.88f || any({"epic", "titan", "thunder", "trailer", "braam", "battle", "tutti", "colossal", "huge"})) m.push_back("Epic");
    if ((brassTune && e >= 0.6f) || any({"hero", "anthem", "call", "march", "quest", "victory", "triumph", "fanfare", "rebel", "stand"})) m.push_back("Heroic");
    if ((moving && dn >= 0.72f) || any({"drive", "motor", "engine", "chase", "pursuit", "run", "race", "gallop", "momentum", "storm", "machine"})) m.push_back("Driving");
    if (any({"tension", "suspense", "tick", "heartbeat", "creep", "horror", "cold", "something", "clock", "riser", "shepard", "spy", "ponticello"})) m.push_back("Tense");
    if ((low && e < 0.6f) || any({"dark", "void", "horror", "ominous", "doom", "matter", "night", "growl", "steel", "frozen", "menac", "sinister"})) m.push_back("Dark");
    if ((e <= 0.42f && !moving && !sparkle) || any({"tender", "memory", "lullaby", "elegy", "ballad", "lonely", "homecoming", "love", "longing", "hope"})) m.push_back("Tender");
    if ((e <= 0.32f && dn <= 0.55f) || any({"drift", "ambient", "calm", "still", "float", "snow", "breath", "ocean"})) m.push_back("Calm");
    if (sparkle && e <= 0.55f) m.push_back("Ethereal");
    else if (any({"shimmer", "glass", "harmonics", "celest", "aurora", "sky", "star", "wonder", "sparkle", "dream", "music box", "enchanted"})) m.push_back("Ethereal");
    if (plucked || any({"playful", "quirky", "bounce", "clockwork", "rubber", "dance", "waltz", "toy", "music box"})) m.push_back("Playful");
    if (world || any({"desert", "ancient", "ritual", "exotic", "latin", "baião", "baiao", "habanera", "maqsum", "kingdom", "tango", "bolero"})) m.push_back("Exotic");
    if (m.empty()) {   // nothing says it: by how it moves and how strong it is
        bool brass = false; for (auto& l : id.layers) for (int p : l.parts) brass |= part(p).family == Family::Brass;
        m.push_back(moving ? "Driving" : e < 0.5f ? "Calm" : e >= 0.75f ? "Epic" : brass ? "Heroic" : "Tender");
    }
    std::sort(m.begin(), m.end()); m.erase(std::unique(m.begin(), m.end()), m.end());
    return m;
}
// 1.67: what an idea scores. Your new ideas say it; the others are read from their family, moods, energy and instruments
const std::vector<std::string>& useNames() {
    static const std::vector<std::string> v = {"Underscore", "Drama", "Romance", "Inspirational", "Action", "Adventure", "Superhero", "War", "Western", "Suspense", "Mystery", "Crime", "Horror", "Fantasy", "Sci-fi", "Trailer", "Comedy", "Animation", "Games", "Holiday", "Documentary", "Period"};
    return v;
}
std::vector<std::string> ideaUses(const Idea& id) {
    if (!id.uses.empty()) return id.uses;
    std::vector<std::string> u;
    auto add = [&u] (const char* x) { if (std::find(u.begin(), u.end(), x) == u.end()) u.push_back(x); };
    const auto m = ideaMoods(id);
    auto has = [&m] (const char* x) { return std::find(m.begin(), m.end(), x) != m.end(); };
    std::string t = id.name + " " + id.says; for (auto& c : t) c = (char) std::tolower((unsigned char) c);
    auto any = [&t] (std::initializer_list<const char*> ws) { for (auto* w : ws) if (t.find(w) != std::string::npos) return true; return false; };
    const std::string& f = id.family;
    bool tune = false, brass = false, synth = false; for (auto& l : id.layers) { tune |= l.role == Role::Melody; for (int p : l.parts) { brass |= part(p).family == Family::Brass; synth |= p == Fr1 || p == Fr2; } }
    const float e = id.energy, dn = id.density;
    if (f == "Trailer") add("Trailer");
    if (f == "Horror") { add("Horror"); add("Suspense"); }
    if (f == "Action") add("Action");
    if (f == "Fantasy") add("Fantasy");
    if (f == "Ambient" || f == "Minimal") add("Underscore");
    if (f == "Minimal") add("Documentary");
    if (f == "Romantic" || f == "Ballad") { add("Romance"); add("Drama"); }
    if (f == "Classical" || f == "Baroque" || f == "Chamber") add("Period");
    if (f == "Film") add(e >= 0.7f ? "Adventure" : "Drama");
    if (f == "Hybrid" || f == "Modern") { if (synth || any({"synth", "pulse", "machine", "circuit", "signal", "orbit", "space"})) add("Sci-fi"); if (e >= 0.7f) add("Action"); }
    if (has("Tense")) add("Suspense");
    if (has("Dark") && e < 0.6f) add("Suspense");
    if (has("Epic") && e >= 0.85f) add("Trailer");
    if (has("Driving") && e >= 0.6f) add("Action");
    if (has("Heroic")) add("Adventure");
    if (has("Tender")) add("Drama");
    if (has("Ethereal")) add("Fantasy");
    if (has("Playful")) add("Comedy");
    if (any({"love", "romance", "waltz", "tender", "longing"})) add("Romance");
    if (any({"space", "galax", "cyber", "future", "robot", "laser"})) add("Sci-fi");
    if (any({"nature", "ocean", "wildlife", "discovery", "planet", "journey"})) add("Documentary");
    // a bed under dialogue: quiet, no tune of its own, not busy
    if (e <= 0.45f && dn <= 0.6f && !tune) add("Underscore");
    if (e <= 0.5f && !tune && !brass && (has("Calm") || has("Ethereal")) ) add("Documentary");
    if (u.empty()) add(e >= 0.75f ? "Action" : e <= 0.4f ? "Underscore" : "Drama");
    return u;
}
const std::vector<std::string>& feelNames() { static const std::vector<std::string> v = {"Held", "Flowing", "Pulsing", "Driving", "Stabs", "Moving in the key"}; return v; }
std::string ideaFeel(const Idea& id) {
    // the most moving layer that isn't the tune says how it feels
    int best = 0; std::string f = "Held";
    for (auto& l : id.layers) {
        if (l.role == Role::Melody || l.role == Role::Colour) continue;
        const bool fast = l.rate == Rate::Sixteenth || l.rate == Rate::SixteenthTriplet || l.rate == Rate::ThirtySecond;
        int sc = 0; std::string x;
        if (movesInKey(l.figure)) { sc = 6; x = "Moving in the key"; }
        else if (l.figure == Figure::Ostinato || ((l.figure == Figure::Pulse || l.figure == Figure::March) && fast)) { sc = 5; x = "Driving"; }
        else if (l.figure == Figure::Pulse || l.figure == Figure::March || l.figure == Figure::Waltz || l.figure == Figure::PizzWalk) { sc = 3; x = "Pulsing"; }
        else if (l.figure == Figure::Hits) { sc = 2; x = "Stabs"; }
        else if (isArpFigure(l.figure) || l.figure == Figure::Broken || l.figure == Figure::Alberti || l.figure == Figure::Runs) { sc = 4; x = fast && id.energy >= 0.7f ? "Driving" : "Flowing"; }
        else { sc = 1; x = "Held"; }
        if (sc > best) { best = sc; f = x; }
    }
    return f;
}
int ideaIntensity(const Idea& id) {
    if (id.intensity > 0) return std::clamp(id.intensity, 1, 5);
    const float v = id.energy * 0.7f + id.density * 0.3f;
    return v < 0.32f ? 1 : v < 0.48f ? 2 : v < 0.64f ? 3 : v < 0.8f ? 4 : 5;
}
// 1.9.7: the ideas most like this one (the same kind): energy, density, figures, instruments, moods
std::vector<int> similarIdeas(const Plan& plan, int idea, int n) {
    std::vector<int> v;
    if (idea < 0 || idea >= ideaCount(plan)) return v;
    auto feat = [&] (const Idea& x) {
        std::array<float, 40> f {}; float tot = 0;
        for (auto& l : x.layers) { const float w = 1.0f + (float) l.level * 0.2f; if ((int) l.figure >= 0 && (int) l.figure < 24) f[(size_t) l.figure] += w; for (int p : l.parts) f[24 + (size_t) part(p).family] += w * 0.5f; tot += w; }
        if (tot > 0) for (auto& q : f) q /= tot;
        return f;
    };
    const Idea& me = ideaAt(plan, idea); const int k = ideaKind(me); const auto fm = feat(me); const auto mm = ideaMoods(me);
    std::vector<std::pair<float, int>> sc;
    for (int i = 0; i < ideaCount(plan); ++i) {
        if (i == idea) continue;
        const Idea& x = ideaAt(plan, i); if (ideaKind(x) != k) continue;
        const auto fx = feat(x); float d = 0; for (size_t j = 0; j < fm.size(); ++j) d += std::abs(fm[j] - fx[j]);
        d += std::abs(me.energy - x.energy) * 2.0f + std::abs(me.density - x.density) * 2.0f;
        const auto xm = ideaMoods(x); for (auto& s : mm) if (std::find(xm.begin(), xm.end(), s) != xm.end()) d -= 0.25f;
        sc.push_back({d, i});
    }
    std::sort(sc.begin(), sc.end());
    for (size_t i = 0; i < sc.size() && (int) v.size() < n; ++i) v.push_back(sc[i].second);
    return v;
}
const char* ideaKindName(int k) { static const char* n[] = {"Full ensemble", "Rhythm", "Lead", "Percussion"}; return n[std::clamp(k, 0, 3)]; }
std::string ideaGroup(const Idea& id) {
    if (id.mine) return "Mine";
    if (!id.group.empty()) return id.group;
    const int k = ideaKind(id);
    if (k == 0) return id.family;
    if (k == 2) {   // by the instrument that plays the tune
        for (auto& l : id.layers) if (l.role == Role::Melody && !l.parts.empty()) {
            const int p = l.parts.front();
            switch (part(p).family) {
                case Family::Strings: return "Strings";
                case Family::Woodwind: return "Woodwinds";
                case Family::Brass: return "Brass";
                default: return "Keys and colours";
            }
        }
        return "Strings";
    }
    if (k == 3) {
        bool drums = false, timp = false;
        for (auto& l : id.layers) for (int p : l.parts) { if (p == Ti) timp = true; else if (p != Cy) drums = true; }
        return drums ? "Drums" : timp ? "Timpani" : "Cymbals";
    }
    for (auto& l : id.layers) if (movesInKey(l.figure) && l.role != Role::Bass) return "Moving in the key";   // 1.67
    for (auto& l : id.layers) if (l.world > 0) return "World rhythms";
    // rhythm: by the figure of its chords (the first layer that isn't the bass)
    for (auto& l : id.layers) {
        if (l.role == Role::Bass) continue;
        if (l.art == Art::Pizzicato || l.figure == Figure::PizzWalk) return "Plucked";
        switch (l.figure) {
            case Figure::Pulse: case Figure::Hits: case Figure::March: return "Pulses and stabs";
            case Figure::Ostinato: case Figure::Runs: return "Ostinatos and runs";
            case Figure::ArpUp: case Figure::ArpDown: case Figure::ArpUpDown: case Figure::Broken: case Figure::Alberti: case Figure::ArpDownUp: case Figure::ArpThirds: case Figure::ArpFourths: case Figure::ArpRandom: case Figure::ArpPedal: case Figure::ArpInOut: case Figure::ScaleWave: case Figure::Turns: case Figure::Cascade: case Figure::Sighs:  return "Arpeggios";
            case Figure::Waltz: return "Dances";
            default: return "Held chords";
        }
    }
    return "Held chords";
}
static const IdeaTweak* tweakOf(const Plan& plan, int idea) { auto it = plan.tweaks.find(idea); return it == plan.tweaks.end() ? nullptr : &it->second; }
Idea sectionIdea(const Plan& plan, const Section& s) {
    Idea idea = tweaked(plan, s.idea);
    sectionKnobs(idea, s);   // 1.19: this section's own knobs
    for (auto& l : idea.layers) l.src = s.idea;   // 1.9.8
    if (ideaKind(idea) == 2) for (auto& l : idea.layers) l.fromLead = true;   // a lead on its own: only its instruments
    const bool lead = s.lead >= 0 && s.lead < ideaCount(plan) && s.lead != s.idea;
    const bool perc = s.perc >= 0 && s.perc < ideaCount(plan) && s.perc != s.idea;
    // 1.61: a full ensemble (an idea with its own tune) without its tune, or without its rhythm (chords, bass, figures;
    // its percussion has its own switch). A lead on its own has nothing to take off
    if (ideaKind(idea) != 2 && (s.tuneOff || s.rhythmOff)) {
        bool tune = false, rest = false;
        for (auto& l : idea.layers) for (int p : l.parts) { if (tuneRole(l.role)) tune = true; else if (!percPart(p)) rest = true; }
        if (tune && rest) {   // only when something stays
            for (auto& l : idea.layers) {
                if (tuneRole(l.role)) { if (s.tuneOff && !lead) l.parts.clear(); }
                else if (s.rhythmOff) l.parts.erase(std::remove_if(l.parts.begin(), l.parts.end(), [] (int p) { return !percPart(p); }), l.parts.end());
            }
            idea.layers.erase(std::remove_if(idea.layers.begin(), idea.layers.end(), [] (const Layer& l) { return l.parts.empty() && l.perc.empty(); }), idea.layers.end());
        }
    }
    {   // 1.82.5: an instrument you put in a group (its dot) follows that group's light: Melody, Rhythm, Flourish, Percussion off
        auto off = [&] (int p) {
            if (p < 0 || p >= kParts) return false;
            const int gsel = s.cells[(size_t) p].group;
            return gsel >= 0 && (s.groupOff & (1 << gsel)) != 0;
        };
        for (auto& l : idea.layers) l.parts.erase(std::remove_if(l.parts.begin(), l.parts.end(), off), l.parts.end());
    }
    if (!lead && !perc) return idea;
    std::vector<Layer> out, added;
    // 1.61: a lead or percussion idea on top keeps its own knobs (Register, Energy, Density) when you turned them on it
    // (before, only the section's idea's knobs counted: the lead's Register knob moved nothing); the section's own knobs win
    auto ownKnobs = [&] (Layer& l, int i) {
        const IdeaTweak* t = tweakOf(plan, i); if (t == nullptr) return;
        if (t->reg >= 0 && s.regSec < 0) l.knobReg = t->reg;
        if (t->energy >= 0 && s.energySec < 0) l.knobEnergy = t->energy;
        if (t->density >= 0 && s.densitySec < 0) l.knobDensity = t->density;
    };
    if (lead) for (auto l : ideaAt(plan, s.lead).layers) { l.fromLead = true; l.src = s.lead; ownKnobs(l, s.lead); added.push_back(l); }    // the lead first: its instruments play the tune
    if (perc) for (auto l : ideaAt(plan, s.perc).layers) { l.src = s.perc; ownKnobs(l, s.perc); added.push_back(l); }
    if (lead) for (auto& [p, fx] : s.clashFix) {   // 1.2: whole-part fixes you chose (the orchestrator's check)
        const auto it = s.clashTo.find(p); const int q = it == s.clashTo.end() ? -1 : it->second;
        if (q < 0 || q >= kParts || (fx != 1 && fx != 2)) continue;
        auto swap = [p, q] (std::vector<int>& v) { auto i = std::find(v.begin(), v.end(), p); if (i == v.end()) return; if (std::find(v.begin(), v.end(), q) != v.end()) v.erase(i); else *i = q; };
        if (fx == 1) { for (auto& l : idea.layers) if (!tuneRole(l.role)) swap(l.parts); }   // its rhythm part moves to q
        else for (auto& l : added) if (l.fromLead) swap(l.parts);                          // the lead's part (a second voice) moves to q
    }
    std::vector<int> taken; for (auto& l : added) taken.insert(taken.end(), l.parts.begin(), l.parts.end());
    if (lead && plan.rhythmWins) {   // the rhythm keeps its instruments: the lead gives up the ones they share (their second tracks play it)
        std::vector<int> rhythmParts;
        for (auto& l : idea.layers) if (!tuneRole(l.role)) rhythmParts.insert(rhythmParts.end(), l.parts.begin(), l.parts.end());
        for (auto& l : added) l.parts.erase(std::remove_if(l.parts.begin(), l.parts.end(), [&] (int p) { return std::find(rhythmParts.begin(), rhythmParts.end(), p) != rhythmParts.end(); }), l.parts.end());
        added.erase(std::remove_if(added.begin(), added.end(), [] (const Layer& l) { return l.parts.empty(); }), added.end());
        taken.clear(); for (auto& l : added) taken.insert(taken.end(), l.parts.begin(), l.parts.end());
    }
    out = added;
    for (auto l : idea.layers) {
        if (lead && tuneRole(l.role)) continue;                                      // the idea's own tune gives way to the lead
        // and its drums to yours (1.4.11, Rule 3: every drum and the timpani of the rhythm make way, even in a layer
        // they share with other instruments; the rest of the layer keeps playing)
        if (perc && !tuneRole(l.role)) l.parts.erase(std::remove_if(l.parts.begin(), l.parts.end(), [] (int p) { return percPart(p); }), l.parts.end());
        l.parts.erase(std::remove_if(l.parts.begin(), l.parts.end(), [&] (int p) { return std::find(taken.begin(), taken.end(), p) != taken.end(); }), l.parts.end());
        if (!l.parts.empty()) out.push_back(l);
    }
    idea.layers = out;
    return idea;
}
int mixGroup(const Plan& plan, int idea, int p, const CellInfo* played) {
    if (idea < 0 || idea >= ideaCount(plan)) return -1;
    if (p >= kPercMixBase) return 3;
    if (played != nullptr) return played->mixIdea == idea ? played->mixGroup : -1;   // 1.9.8: as it really plays   // 1.4: the percussion section beyond the orchestra: the PERC group
    bool in = false, tune = false;
    for (auto& l : ideaAt(plan, idea).layers) if (std::find(l.parts.begin(), l.parts.end(), p) != l.parts.end()) { in = true; tune |= tuneRole(l.role); }
    if (!in) return -1;
    if (isPiano(p)) return 2;
    if (percPart(p)) return 3;
    return tune ? 1 : 0;
}
int mixIdea(const Plan& plan, const Section& s, int p, int mode, const CellInfo* played) {
    // 1.9.8: as the track really plays here (a job the ensemble or the colour moved to it follows its idea's faders)
    // (a track resting here follows nobody: no fader moves it)
    if (mode != 2 && played != nullptr) return played->mixIdea >= 0 && played->mixIdea < ideaCount(plan) ? played->mixIdea : -1;
    auto in = [&] (int idea, bool rhythmOnly) {
        if (idea < 0 || idea >= ideaCount(plan)) return false;
        for (auto& l : ideaAt(plan, idea).layers) if ((!rhythmOnly || !tuneRole(l.role)) && std::find(l.parts.begin(), l.parts.end(), p) != l.parts.end()) return true;
        return false;
    };
    const bool lead = s.lead >= 0 && s.lead < ideaCount(plan) && s.lead != s.idea;
    const bool perc = s.perc >= 0 && s.perc < ideaCount(plan) && s.perc != s.idea;
    if (mode == 2) return lead ? s.lead : -1;
    if (perc && in(s.perc, false)) return s.perc;
    if (lead && in(s.lead, false) && !((mode == 1 || plan.rhythmWins) && in(s.idea, true))) return s.lead;
    return s.idea >= 0 && s.idea < ideaCount(plan) ? s.idea : -1;
}
const IdeaTweak* mixTweak(const Plan& plan, const Section* sec, int idea) {   // 1.9.4: the section's own balance first
    if (sec != nullptr) { auto it = sec->mix.find(idea); if (it != sec->mix.end()) return &it->second; }
    return tweakOf(plan, idea);
}
float mixDb(const Plan& plan, int idea, int p, bool shortNote) { return mixDb(plan, nullptr, idea, p, shortNote); }
float mixDb(const Plan& plan, const Section* sec, int idea, int p, bool shortNote, const CellInfo* played) {
    const IdeaTweak* t = mixTweak(plan, sec, idea);
    if (t == nullptr) return 0;
    const int gp = played != nullptr && played->mixIdea == idea ? played->mixGroup : -1;   // 1.9.8
    const int g = std::max(0, gp >= 0 ? gp : mixGroup(plan, idea, p));
    float db = t->groupDb[(size_t) g];
    if (auto it = t->trackDb.find(p); it != t->trackDb.end()) db += it->second;
    if (shortNote) db += t->shortsDb;
    return std::clamp(db, -120.0f, 4.0f);
}
// 1.9.1: 0 dB is CC 100 (an instrument's usual level), so there's room up to +4 dB (127)
int ccFromDb(float db) {
    if (db <= -90.0f) return 0;
    return std::clamp((int) std::lround(100.0 * std::pow(10.0, std::min(4.15f, db) / 40.0)), 0, 127);
}
int busOf(const Plan& plan, const Section& s, int p, int mode, const CellInfo* played) {
    (void) plan;
    if (p >= kPercMixBase) return 3;
    if (p >= 0 && p < kParts && s.cells[(size_t) p].group >= 0 && s.cells[(size_t) p].group < 4) return s.cells[(size_t) p].group;
    if (mode == 2) return 1;   // a second track plays the lead's tune
    if (played != nullptr && played->mixGroup >= 0) return played->mixGroup == 1 ? 1 : played->mixGroup == 3 ? 3 : 0;   // as the Orchestrate panel shows it (the pianos: Rhythm)
    return p >= 0 && p < kParts && percPart(p) ? 3 : 0;
}
float flourishLevelDb(const Plan& plan, int si, int f) {
    auto it = f >= 0 ? plan.flourishDb.find(f) : plan.flourishDb.end();
    float db = it == plan.flourishDb.end() ? 0.0f : it->second;
    if (si >= 0 && si < (int) plan.sections.size()) db += plan.sections[(size_t) si].busDb[2];
    return std::clamp(db, -120.0f, 4.0f);
}
int levelFor(const Plan& plan, const Section& s, int p, int mode, bool shortNote, const CellInfo* played) {
    if (mode == 2) { if (!sharedWithLead(plan, s, p)) return -1; played = nullptr; }   // a second track: the lead's tune where it shares the instrument, as before
    const int idea = mixIdea(plan, s, p, mode, played);
    const IdeaTweak* t = mixTweak(plan, &s, idea);
    const float bus = s.busDb[(size_t) busOf(plan, s, p, mode, played)];   // 1.83: the section's group fader, on top
    const bool mixed = t != nullptr && t->mixed();
    if (!mixed && bus == 0) return -1;
    return ccFromDb(std::clamp((mixed ? mixDb(plan, &s, idea, p, shortNote, played) : 0.0f) + bus, -120.0f, 4.0f));
}
// 1.23: a drum (or the timpani) that Batuta's percussion writes where the section's idea has none: the PERC fader of the
// section (before: no fader reached it)
int addedDrumLevel(const Plan& plan, const Section& s, int p, const CellInfo* played) {
    if (!(isDrum(p) || p == Ti) || (played != nullptr && played->role != Role::Rest)) return -1;
    const int idea = percMixIdea(plan, s);
    const IdeaTweak* t = mixTweak(plan, &s, idea);
    const bool mixed = t != nullptr && t->mixed();
    if (!mixed && s.busDb[3] == 0) return -1;   // 1.83: the section's Percussion fader too
    float db = s.busDb[3];
    if (mixed) { db += t->groupDb[3]; if (auto it = t->trackDb.find(p); it != t->trackDb.end()) db += it->second; }
    return ccFromDb(std::clamp(db, -120.0f, 4.0f));
}
// 1.9.5: whose PERC fader the percussion section follows in a section: the percussion idea on top, else the section's idea
int percMixIdea(const Plan& plan, const Section& s) { return s.perc >= 0 && s.perc < ideaCount(plan) && s.perc != s.idea ? s.perc : s.idea; }
int percOwner(const Plan& plan, const Section& s, int k) {
    for (int idea : {s.perc, s.lead, s.idea}) {
        if (idea < 0 || idea >= ideaCount(plan)) continue;
        for (auto& l : ideaAt(plan, idea).layers) if (std::find(l.perc.begin(), l.perc.end(), k) != l.perc.end()) return idea;
    }
    return percMixIdea(plan, s);
}
static const CellInfo* playedIn(const SectionCells* cells, size_t si, int p) { return cells != nullptr && si < cells->size() && p >= 0 && p < kParts ? &(*cells)[si][(size_t) p] : nullptr; }
// 1.9.9: whose faders the bass winds follow in a section: the idea of the instrument playing the bass there
int windOwner(const Doc& d, const SectionCells* cells, int si) {
    if (si < 0 || si >= (int) d.plan.sections.size()) return -1;
    const auto& s = d.plan.sections[(size_t) si];
    if (cells != nullptr && (size_t) si < cells->size())
        for (int q : {Cb, Vc, Tu, Bn, Tb, Pn1}) { const auto& c = (*cells)[(size_t) si][(size_t) q]; if (c.role == Role::Bass && c.mixIdea >= 0) return c.mixIdea; }
    return s.idea;
}
bool levelsUsed(const Doc& d, int o, int mode, const SectionCells* cells) {
    if (o < 0 || o >= outputCount(d)) return false;
    // 1.62: once you've used the Mixer, every track carries its level, 0 dB too: a fader brought back to 0 dB plays at 0 dB
    // again (before, nothing was sent at 0 dB and the instrument stayed at the last level it had been given)
    for (auto& s : d.plan.sections) if (!s.mix.empty()) return true;
    for (auto& s : d.plan.sections) for (float b : s.busDb) if (b != 0) return true;   // 1.83: a section's group fader
    for (auto& [k, t] : d.plan.tweaks) if (t.mixed()) return true;
    if (outputAt(d, o).perc >= 0 && !percIsWind(outputAt(d, o).perc)) {   // 1.4: the percussion: the PERC group of the section's idea, and its own fader
        for (auto& s : d.plan.sections) { const IdeaTweak* t = mixTweak(d.plan, &s, percOwner(d.plan, s, outputAt(d, o).perc)); if (t && t->mixed()) return true; }
        return false;
    }
    if (outputAt(d, o).perc >= 0 && percIsWind(outputAt(d, o).perc)) {   // 1.9.9: a bass wind follows whoever owns the bass there
        for (size_t si = 0; si < d.plan.sections.size(); ++si) { const auto& s = d.plan.sections[si]; const IdeaTweak* t = mixTweak(d.plan, &s, windOwner(d, cells, (int) si)); if (t && t->mixed()) return true; }
        return false;
    }
    const int p = outputAt(d, o).part;
    for (size_t si = 0; si < d.plan.sections.size(); ++si) { const auto& s = d.plan.sections[si]; const IdeaTweak* t = mixTweak(d.plan, &s, mixIdea(d.plan, s, p, mode, mode == 2 ? nullptr : playedIn(cells, si, p))); if (t && t->mixed()) return true; }
    if (isDrum(p) || p == Ti) for (size_t si = 0; si < d.plan.sections.size(); ++si) if (addedDrumLevel(d.plan, d.plan.sections[si], p, playedIn(cells, si, p)) >= 0) return true;   // 1.23
    return false;
}
int outputLevel(const Doc& d, int o, int si, int mode, bool shortNote, const SectionCells* cells, bool atNote) {
    if (o < 0 || o >= outputCount(d)) return -1;
    if (outputAt(d, o).perc >= 0 && !percIsWind(outputAt(d, o).perc)) {
        if (si < 0 || si >= (int) d.plan.sections.size()) return ccFromDb(0);
        const auto& sec = d.plan.sections[(size_t) si];
        const int idea = percOwner(d.plan, sec, outputAt(d, o).perc);   // 1.9.9: the idea that asks for it (1.9.5: a percussion idea on top)
        const IdeaTweak* t = mixTweak(d.plan, &sec, idea);
        return ccFromDb(std::clamp((t == nullptr || !t->mixed() ? 0.0f : mixDb(d.plan, &sec, idea, kPercMixBase + outputAt(d, o).perc, false)) + sec.busDb[3], -120.0f, 4.0f));   // 1.83: and the section's Percussion fader
    }
    if (outputAt(d, o).perc >= 0 && percIsWind(outputAt(d, o).perc)) {   // 1.9.9: the bass clarinet, the contrabassoon: they double the bass, so the bass's faders
        if (si < 0 || si >= (int) d.plan.sections.size()) return ccFromDb(0);
        const auto& sec = d.plan.sections[(size_t) si];
        const int idea = windOwner(d, cells, si);
        const IdeaTweak* t = mixTweak(d.plan, &sec, idea);
        if (t == nullptr || !t->mixed()) return ccFromDb(std::clamp(sec.busDb[0], -120.0f, 4.0f));   // 1.83: the section's Rhythm fader (they double the bass)
        CellInfo c; c.mixIdea = idea; c.mixGroup = 0; c.role = Role::Bass;
        return ccFromDb(std::clamp(mixDb(d.plan, &sec, idea, kPercMixBase + outputAt(d, o).perc, shortNote, &c) + sec.busDb[0], -120.0f, 4.0f));
    }
    int v = si >= 0 && si < (int) d.plan.sections.size() ? levelFor(d.plan, d.plan.sections[(size_t) si], outputAt(d, o).part, mode, shortNote, playedIn(cells, (size_t) si, outputAt(d, o).part)) : -1;
    if (v < 0 && atNote && si >= 0 && si < (int) d.plan.sections.size()) v = addedDrumLevel(d.plan, d.plan.sections[(size_t) si], outputAt(d, o).part, playedIn(cells, (size_t) si, outputAt(d, o).part));
    return v < 0 ? ccFromDb(0) : v;   // an idea you haven't mixed: 0 dB (CC 100: headroom above it)
}
// ---------------------------------------------------------------- 1.2 the orchestrator's check
// An instrument asked for two parts at once in a section (the rhythm idea's part and the lead's tune or second
// voice). As orchestrators do: a whole part moves, for the whole section, never single notes. The tune keeps the
// instruments you chose; the rhythm part moves to the nearest instrument of the same family in range (one already
// playing it is best: it divides), a second voice to a free instrument that blends; else a second track (divisi).
std::vector<Clash> findClashes(const Plan& plan, bool unresolvedOnly) {
    std::vector<Clash> out;
    static const std::vector<std::vector<int>> families = {{V1, V2, Va, Vc, Cb, SVn, SVa, SVc, SCb}, {Tp, Hn, Tb, Tu, PTp, BTb, Cimb, Euph}, {Picc, Fl, Ob, Cl, Bn, BCl, Cbn, AFl, BFl, EH, EbCl, CbCl, Sax}};   // 1.82: and the new ones   // 1.69.4: the bass winds; 1.69.5: the piccolo
    auto overlap = [] (int a, int b) { const auto& x = part(a); const auto& y = part(b); return std::min(x.comfortHigh, y.comfortHigh) - std::max(x.comfortLow, y.comfortLow) >= 7; };
    for (int si = 0; si < (int) plan.sections.size(); ++si) {
        const auto& s = plan.sections[(size_t) si];
        if (s.lead < 0 || s.lead >= ideaCount(plan) || s.lead == s.idea) continue;
        std::vector<int> rhythm, tune, second, inLead, perc;
        for (auto& l : ideaAt(plan, s.idea).layers) if (!tuneRole(l.role)) rhythm.insert(rhythm.end(), l.parts.begin(), l.parts.end());
        for (auto& l : ideaAt(plan, s.lead).layers) { (l.role == Role::SecondVoice ? second : tune).insert((l.role == Role::SecondVoice ? second : tune).end(), l.parts.begin(), l.parts.end()); inLead.insert(inLead.end(), l.parts.begin(), l.parts.end()); }
        if (s.perc >= 0 && s.perc < ideaCount(plan)) for (auto& l : ideaAt(plan, s.perc).layers) perc.insert(perc.end(), l.parts.begin(), l.parts.end());
        auto has = [] (const std::vector<int>& v, int p) { return std::find(v.begin(), v.end(), p) != v.end(); };
        for (int p : rhythm) {
            if (!partOnAt(plan, si, p) || !(has(tune, p) || has(second, p))) continue;
            bool dup = false; for (auto& c : out) dup |= c.section == si && c.part == p; if (dup) continue;
            if (unresolvedOnly && s.clashFix.count(p)) continue;
            Clash c; c.section = si; c.part = p; c.kind = has(tune, p) ? 0 : 1;
            auto free = [&] (int q) { return q != p && partOnAt(plan, si, q) && !has(inLead, q) && !has(perc, q); };
            if (c.kind == 0) {   // the rhythm part moves: the same family, nearest first; one already playing the rhythm first
                for (auto& fam : families) {
                    const auto at = std::find(fam.begin(), fam.end(), p); if (at == fam.end()) continue;
                    std::vector<int> near(fam.begin(), fam.end());
                    std::stable_sort(near.begin(), near.end(), [&] (int a, int b) { return std::abs((int) (std::find(fam.begin(), fam.end(), a) - at)) < std::abs((int) (std::find(fam.begin(), fam.end(), b) - at)); });
                    for (int pass = 0; pass < 2 && c.to < 0; ++pass) for (int q : near) if (free(q) && overlap(p, q) && (pass == 0 ? has(rhythm, q) : !has(rhythm, q))) { c.to = q; break; }
                }
            } else {   // the second voice moves to a free instrument that blends
                for (int q : {Cl, Ob, Fl, Hn, Bn, Va, V2, Vc}) if (free(q) && !has(rhythm, q) && overlap(p, q)) { c.to = q; break; }
            }
            out.push_back(c);
        }
    }
    return out;
}
void applyClashFix(Plan& plan, const Clash& c, int choice) {
    if (c.section < 0 || c.section >= (int) plan.sections.size()) return;
    auto& s = plan.sections[(size_t) c.section];
    int fx = choice;
    if (choice == 0) fx = c.to >= 0 ? (c.kind == 0 ? 1 : 2) : 3;
    s.clashFix[c.part] = fx;
    if ((fx == 1 || fx == 2) && c.to >= 0) s.clashTo[c.part] = c.to; else s.clashTo.erase(c.part);
}
// 1.80: an instrument on your tune's voice and on another voice where you orchestrated (and you didn't ask for one
// track): its second track plays the tune, its own track the other voices
bool orchShared(const Plan& plan, const Section& s, int p) {
    if (p < 0 || p >= kParts || s.orch.empty()) return false;
    if (auto it = s.orchSplit.find(p); it != s.orchSplit.end() && it->second == 1) return false;
    bool tune = false, other = false;
    for (int k = 0; k < (int) s.orch.size(); ++k) {
        const auto& pl = s.orch[(size_t) k].players;
        if (std::find(pl.begin(), pl.end(), p) == pl.end()) continue;
        const bool t = k < (int) plan.voiceRole.size() && plan.voiceRole[(size_t) k] == (int) LineRole::Melody;
        (t ? tune : other) = true;
    }
    return tune && other;
}
bool sharedWithLead(const Plan& plan, const Section& s, int p) {
    if (orchShared(plan, s, p)) return true;
    // 1.84.6: a line you sent to it "as its second track" here: its own part stays on its track, the line plays on its second
    for (auto& sd : plan.sends) if (sd.mode == 2 && sd.to == p && sd.bar0 < s.endBar && sd.bar1 > s.startBar) return true;
    if (s.lead < 0 || s.lead >= ideaCount(plan) || s.lead == s.idea || p < 0 || p >= kParts || !plan.partOn[(size_t) p]) return false;
    if (auto it = s.clashFix.find(p); it != s.clashFix.end() && (it->second == 1 || it->second == 2 || it->second == 4)) return false;   // fixed: no longer shared
    bool inLead = false, inRhythm = false;
    for (auto& l : ideaAt(plan, s.lead).layers) inLead |= std::find(l.parts.begin(), l.parts.end(), p) != l.parts.end();
    for (auto& l : ideaAt(plan, s.idea).layers) if (!tuneRole(l.role)) inRhythm |= std::find(l.parts.begin(), l.parts.end(), p) != l.parts.end();
    return inLead && inRhythm;
}
// 1.15: a new idea plays as that idea: what you changed on the players for the old one (role, figure, how fast,
// articulation, octave, level, variations, your patterns, the mod wheel's range, the percussion) is let go. Who plays
// (ensemble, small section, solo) stays: that's your orchestra, not the idea
static void letGoOfChanges(Section& s) {
    // 1.86.2: an instrument you gave a job here (added it: a role of your own) keeps it when the section's idea changes.
    // Before, choosing another rhythm let go of every change, and the horns you had just added were gone (Rafael, 2 Jan)
    for (auto& c : s.cells) { if (c.role != Role::Auto && c.role != Role::Rest) continue; const int players = c.players; c = Cell {}; c.players = players; }
    s.var.fill(0); for (auto& v : s.varTried) v.clear(); s.varLock.fill(false);
    for (auto& pt : s.pattern) pt.clear();
    s.percCells.clear(); s.clashFix.clear(); s.clashTo.clear();
}
void chooseIdea(const Plan& plan, Section& s, int idea) {
    if (idea < 0 || idea >= ideaCount(plan)) return;
    if (s.silent) {   // 1.29: an idea for a Silence: exactly that idea, alone (it had kept the idea of the section it was copied from)
        s.silent = false; for (auto& c : s.cells) c = Cell();
        s.idea = idea; s.lead = -1; s.perc = -1;
        return;
    }
    if (idea != s.idea && idea != s.lead && idea != s.perc) letGoOfChanges(s);
    const int k = ideaKind(ideaAt(plan, idea)), mainK = s.idea >= 0 && s.idea < ideaCount(plan) ? ideaKind(ideaAt(plan, s.idea)) : 0;
    const bool hasLead = s.lead >= 0 && s.lead < ideaCount(plan) && s.lead != s.idea;
    const bool hasPerc = s.perc >= 0 && s.perc < ideaCount(plan) && s.perc != s.idea;
    // 1.9.1: what you choose is what plays. A full ensemble is complete: whatever was on top comes off
    // (before, a lead or percussion chosen earlier stayed on and kept firing, and the section looked stuck)
    if (k == 0) { s.idea = idea; s.lead = -1; s.perc = -1; return; }
    if (k == 2) {   // a lead: on top of a rhythm; it replaces a lead (on top, or playing alone)
        if (mainK == 2 || mainK == 0) { s.idea = mainK == 2 ? idea : s.idea; s.lead = mainK == 2 ? -1 : idea; if (mainK == 0) s.lead = idea; }
        else s.lead = idea;
        return;
    }
    if (k == 3) {   // percussion: with what's there; it replaces percussion (on top, or playing alone)
        if (mainK == 3) { s.idea = idea; s.perc = -1; } else s.perc = idea;
        return;
    }
    // a rhythm: replaces the rhythm (or the ensemble); a lead or percussion that played alone stays on top of it
    // (a bar's own idea keeps its section's lead). Picking an idea for a section: pickIdea, below
    if (mainK == 2 && !hasLead) s.lead = s.idea;
    if (mainK == 3 && !hasPerc) s.perc = s.idea;
    s.idea = idea;
}
// 1.58: take the rhythm off (the lead, or the percussion, plays alone), as the lead can be taken off
bool takeOffRhythm(const Plan& plan, Section& s) {
    (void) plan;
    if (s.lead >= 0 && s.lead != s.idea) { s.idea = s.lead; s.lead = -1; s.clashFix.clear(); s.clashTo.clear(); return true; }
    if (s.perc >= 0 && s.perc != s.idea) { s.idea = s.perc; s.perc = -1; return true; }
    return false;
}
// 1.62: what the Mixer's faders and the knobs write, here so the checks run exactly what the screens do
int mixSectionOf(const Plan& pl, int si) { return si == -2 ? (pl.liveFrom >= 0 && pl.liveFrom < (int) pl.sections.size() ? pl.liveFrom : -1) : si; }
IdeaTweak& mixerBalance(Doc& d, int si, int idea) {
    si = mixSectionOf(d.plan, si);
    if (si < 0 || si >= (int) d.plan.sections.size()) return d.plan.tweaks[idea];
    auto& m = d.plan.sections[(size_t) si].mix;
    auto it = m.find(idea);
    if (it != m.end()) return it->second;
    IdeaTweak t; auto g = d.plan.tweaks.find(idea);
    if (g != d.plan.tweaks.end()) { t.groupDb = g->second.groupDb; t.trackDb = g->second.trackDb; t.shortsDb = g->second.shortsDb; }
    return m[idea] = t;
}
void mixerSet(Doc& d, int si, int idea, int group, float db) { mixerBalance(d, si, idea).groupDb[(size_t) std::clamp(group, 0, 3)] = db; }
void mixerSetTrack(Doc& d, int si, int idea, int part, float db) { auto& t = mixerBalance(d, si, idea); const int g = std::max(0, mixGroup(d.plan, idea, part)); t.trackDb[part] = db - t.groupDb[(size_t) g]; }
void knobSetIdea(Doc& d, int idea, int which, float v) {
    if (idea < 0 || idea >= ideaCount(d.plan)) return;
    auto& t = d.plan.tweaks[idea];
    const Idea base = ideaAt(d.plan, idea);
    if (t.energy < 0) t.energy = base.energy;
    if (t.density < 0) t.density = base.density;
    if (t.reg < 0) t.reg = base.reg;
    if (t.swing < 0) t.swing = base.swing;
    (which == 0 ? t.energy : which == 1 ? t.density : which == 2 ? t.reg : t.swing) = v;
}
void knobSet(Doc& d, int si, int which, float v) { if (si >= 0 && si < (int) d.plan.sections.size()) knobSetIdea(d, d.plan.sections[(size_t) si].idea, which, v); }
// 1.61: your copy of an idea (you changed a layer: added an instrument, a second voice...) takes over the original's
// balance where it plays: the Mixer's faders (the idea's, and this section's own) and its knobs. Before, the copy
// started at 0 dB and the faders you had set no longer reached it
void carryIdea(Plan& plan, int from, int to) {
    if (from < 0 || to < 0 || from == to) return;
    if (auto it = plan.tweaks.find(from); it != plan.tweaks.end() && !plan.tweaks.count(to)) plan.tweaks[to] = it->second;
}
void carryIdeaMix(Section& x, int from, int to) {
    if (from < 0 || to < 0 || from == to) return;
    if (auto it = x.mix.find(from); it != x.mix.end() && !x.mix.count(to)) x.mix[to] = it->second;
}
// 1.61: a full ensemble's own tune and rhythm can come off in a section (the tune when no lead idea is on top)
bool ideaHasOwnTune(const Plan& plan, const Section& s) {
    if (s.idea < 0 || s.idea >= ideaCount(plan)) return false;
    const Idea& id = ideaAt(plan, s.idea);
    if (ideaKind(id) == 2) return false;
    bool tune = false, rest = false;
    for (auto& l : id.layers) for (int p : l.parts) { if (tuneRole(l.role)) tune = true; else if (!percPart(p)) rest = true; }
    return tune && rest;
}
// 1.58: the percussion off in a section: the drums and timpani rest, and every percussion of the catalogue; a percussion
// idea on top comes off. On again: they follow the idea (Auto)
bool percussionOff(const Section& s) {
    for (int p = 0; p < kParts; ++p) if (percPart(p) && s.cells[(size_t) p].role != Role::Rest) return false;
    return true;
}
void setPercussionOff(Section& s, bool off) {
    for (int p = 0; p < kParts; ++p) if (percPart(p)) s.cells[(size_t) p].role = off ? Role::Rest : Role::Auto;
    if (off) { s.perc = -1; for (int k = 0; k < (int) percCatalog().size(); ++k) s.percCells[k].mode = 2; }
    else for (auto it = s.percCells.begin(); it != s.percCells.end();) { if (it->second.mode == 2) it = s.percCells.erase(it); else ++it; }
}
// 1.20: the LEAD slot (the Podium's LEAD menu): a lead idea takes the lead's place, the way Ideas puts it there
// (before, the number was written straight in: on a lead playing alone two leads played, the old lead's fixes stayed)
void setLead(const Plan& plan, Section& s, int idea) {
    if (idea < 0 || idea >= ideaCount(plan)) {   // none: the rhythm idea's own tune, if it has one
        if (s.lead >= 0) { s.lead = -1; s.clashFix.clear(); s.clashTo.clear(); }
        return;
    }
    if (idea == s.lead || idea == s.idea) return;
    chooseIdea(plan, s, idea);
}
// 1.9.4: you pick an idea for a section: it takes its own place and nothing else. A lead replaces the lead, a
// rhythm the rhythm, percussion the percussion (the rest stays); a full ensemble replaces everything
void pickIdea(const Plan& plan, Section& s, int idea) { chooseIdea(plan, s, idea); }
std::string ideaLabel(const Plan& plan, const Section& s) {
    if (s.silent) return "Silence (the orchestra rests)";   // 1.28
    auto sp = [] (int v) { return v < 0 ? std::string(" 0.5x") : v > 0 ? std::string(" 2x") : std::string(); };   // 1.72: its speed
    std::string t = ideaAt(plan, s.idea).name + sp(s.speed);
    if (!s.ownName.empty()) t = s.ownName + (s.ownAround ? " (" + t + " around it)" : std::string());   // 1.75.1: Magic piano
    if (s.lead >= 0 && s.lead < ideaCount(plan) && s.lead != s.idea) { const std::string ln = ideaAt(plan, s.lead).name; t += " + " + ln + (ln.size() >= 4 && ln.compare(ln.size() - 4, 4, "lead") == 0 ? "" : " (lead)"); }   // 1.72.7: you see it stays on top
    if (s.perc >= 0 && s.perc < ideaCount(plan) && s.perc != s.idea) t += " + " + ideaAt(plan, s.perc).name + sp(s.percSpeed);
    if (s.flourish >= 0 && s.flourish < (int) builtInFlourishes().size()) t += " + " + builtInFlourishes()[(size_t) s.flourish].name + (s.flourishBy > 0 ? std::string(" (") + flourishByName(s.flourishBy) + ")" : std::string());
    return t;
}

// ---------------------------------------------------------------- one part in one section
static Rate defaultRate(Figure f) {
    switch (f) {
        case Figure::Pulse: case Figure::Ostinato: case Figure::ArpUp: case Figure::ArpDown: case Figure::ArpUpDown: case Figure::Broken: case Figure::ArpDownUp: case Figure::ArpThirds: case Figure::ArpFourths: case Figure::ArpRandom: case Figure::ArpPedal: case Figure::ArpInOut: case Figure::ScaleWave: case Figure::Turns: case Figure::Cascade: case Figure::Sighs:  return Rate::Eighth;
        case Figure::Alberti: case Figure::Runs: return Rate::Sixteenth;
        case Figure::PizzWalk: case Figure::March: return Rate::Quarter;
        default: return Rate::Quarter;
    }
}
static Rate faster(Rate r) { switch (r) { case Rate::Half: return Rate::Quarter; case Rate::Quarter: return Rate::Eighth; case Rate::Eighth: return Rate::Sixteenth; default: return r; } }
static Rate slower(Rate r) { switch (r) { case Rate::Sixteenth: return Rate::Eighth; case Rate::Eighth: return Rate::Quarter; case Rate::Quarter: return Rate::Half; default: return r; } }

static CellInfo fromIdea(const Idea& idea, int p);
// The pianos' part for an idea, the way a pianist would play it in that style.
// Piano 1 is the main piano part; Piano 2 adds a second one that doesn't get in its way.
[[maybe_unused]] static CellInfo pianoStyle(const Idea& idea, int p) {
    CellInfo c; c.role = Role::Harmony; c.rate = Rate::Eighth; c.level = idea.energy > 0.75f ? 3 : idea.energy < 0.3f ? 1 : 2;
    const std::string& f = idea.family;
    const bool main = p == Pn1;
    auto set = [&] (Role r, Figure fig, Rate rate, const char* says, int octave = 0) { c.role = r; c.figure = fig; c.rate = rate; c.layer = says; c.octave = octave; };
    if (f == "Ballad") { if (main) set(Role::Harmony, Figure::Broken, Rate::Eighth, "ballad piano: broken chords under the melody"); else set(Role::Melody, Figure::Line, Rate::Auto, "the melody up an octave, softly", 1); }
    else if (f == "Classical") { if (main) set(Role::Harmony, Figure::Alberti, Rate::Sixteenth, "classical piano: an Alberti bass"); else set(Role::Rest, Figure::Sustain, Rate::Auto, ""); }
    else if (f == "Romantic") { if (main) set(Role::Harmony, Figure::ArpUpDown, Rate::EighthTriplet, "romantic piano: wide arpeggios"); else set(Role::Melody, Figure::Line, Rate::Auto, "the melody in octaves", 0); }
    else if (f == "Baroque") { if (main) set(Role::Harmony, Figure::Broken, Rate::Sixteenth, "baroque keyboard: running broken chords"); else set(Role::Bass, Figure::Pulse, Rate::Eighth, "a walking continuo bass"); }
    else if (f == "Minimal") { if (main) set(Role::Harmony, Figure::Ostinato, Rate::Eighth, "minimal piano: a repeating pattern"); else set(Role::Harmony, Figure::ArpUp, Rate::Sixteenth, "a high shimmering pattern", 1); }
    else if (f == "Trailer") { if (main) set(Role::Harmony, Figure::Hits, Rate::Half, "trailer piano: low octave hits"); else set(Role::Harmony, Figure::Ostinato, Rate::Eighth, "a driving high ostinato", 1); }
    else if (f == "Chamber") { if (main) set(Role::Harmony, Figure::Sustain, Rate::Auto, "chamber piano: chords, held"); else set(Role::Rest, Figure::Sustain, Rate::Auto, ""); }
    else if (f == "Folk") { if (main) set(Role::Harmony, Figure::Waltz, Rate::Quarter, "folk piano: bass and chords"); else set(Role::Melody, Figure::Line, Rate::Auto, "the tune on top", 1); }
    else {   // Film and your own ideas
        if (main) set(Role::Harmony, idea.energy > 0.7f ? Figure::Pulse : Figure::ArpUp, Rate::Eighth, idea.energy > 0.7f ? "film piano: pulsing chords" : "film piano: flowing arpeggios");
        else set(idea.energy > 0.7f ? Role::Harmony : Role::Rest, Figure::Hits, Rate::Half, "low octave accents");
    }
    if (c.role == Role::Melody) c.level = std::max(0, c.level - 1);
    return c;
}
// pianos, drums and the free slots, when an idea doesn't name them
[[maybe_unused]] static CellInfo fromLike(const Idea& idea, int p) {
    CellInfo c; c.role = Role::Rest;
    if (isPiano(p)) return pianoStyle(idea, p);
    const int like = part(p).like;
    if (like < 0 || like >= kClassic) return c;
    // 1.2: a lead idea brings only its own instruments: the free slots (choir, celesta) don't double it
    for (auto& ly : idea.layers) if (ly.fromLead && std::find(ly.parts.begin(), ly.parts.end(), like) != ly.parts.end()) return c;
    const CellInfo l = fromIdea(idea, like);
    if (isDrum(p)) {
        const bool timp = l.role == Role::Rhythm;
        const float need = p == Cy ? 0.5f : p == Bd ? 0.55f : 0.62f;
        if (!timp && idea.energy < need) return c;
        c.role = Role::Rhythm; c.level = std::max(1, timp ? l.level : 2 + (idea.energy > 0.8f ? 1 : 0));
        c.figure = timp ? l.figure : (idea.energy > 0.75f ? Figure::Ostinato : Figure::Hits);
        if (idea.energy > 0.85f && p != Cy) c.figure = Figure::Ostinato;
        c.rate = timp ? l.rate : Rate::Eighth; c.layer = timp ? "with the timpani" : "the drive of the idea";
        return c;
    }
    c = l;
    if (c.role != Role::Rest) c.layer = l.layer + " (with " + part(like).name + ")";
    // a slot that isn't a string section (the choir) copying a plucked, bouncing or tremolo string
    // part: it sings that part's harmony as held chords instead of short syllables
    const bool stringOnly = l.art == Art::Pizzicato || l.art == Art::Spiccato || l.art == Art::Tremolo || l.figure == Figure::PizzWalk || l.figure == Figure::Tremolo;
    if (stringOnly && part(p).family != Family::Strings && (c.role == Role::Harmony || c.role == Role::Pad)) {
        c.figure = Figure::Sustain; c.rate = defaultRate(Figure::Sustain); c.art = Art::Auto;
        c.layer = l.layer + " (held chords, with " + part(like).name + ")";
    }
    return c;
}

static CellInfo fromIdea(const Idea& idea, int p) {
    CellInfo c; c.role = Role::Rest;
    bool named = false;
    for (auto& l : idea.layers) named |= std::find(l.parts.begin(), l.parts.end(), p) != l.parts.end();
    // 1.2: an idea plays only the instruments it names (what its card shows): no pianos, drums or
    // free tracks added on their own
    if (!named) return c;
    for (auto& l : idea.layers) {
        if (std::find(l.parts.begin(), l.parts.end(), p) == l.parts.end()) continue;
        c.role = l.role; c.figure = l.figure; c.rate = l.rate == Rate::Auto ? defaultRate(l.figure) : l.rate;
        c.level = l.level; c.octave = l.octave; c.art = l.art; c.layer = l.name; c.world = l.world; c.moveShape = l.moveShape;
        if (l.asPlayed) c.yourRhythm = true;   // 1.2 As is: your rhythm
        c.dblOct = l.dblOct;
        c.pattern = l.pattern; c.patBase = l.patBase; c.patBars = std::clamp(l.patBars, 1, 4);   // 1.81
        c.mixIdea = l.src;   // 1.9.8
        // the idea's sliders (1.61: a lead's own, on its layers)
        const float energy = l.knobEnergy >= 0 ? l.knobEnergy : idea.energy, density = l.knobDensity >= 0 ? l.knobDensity : idea.density;
        const float reg = l.knobReg >= 0 ? l.knobReg : idea.reg;
        if (energy > 0.75f) c.level = std::min(4, c.level + 1);
        if (energy < 0.25f) c.level = std::max(0, c.level - 1);
        const bool moving = c.figure == Figure::Pulse || c.figure == Figure::Ostinato || isArpFigure(c.figure) || c.figure == Figure::Broken;
        if (moving && density > 0.8f) c.rate = faster(c.rate);
        if (moving && density < 0.2f) c.rate = slower(c.rate);
        // 1.59: the Register knob. Chords (harmony, pads, rhythm figures) move smoothly, up to an octave either way: their
        // voicing is centred higher or lower and each part keeps the nearest chord notes. A tune moves by an octave near the
        // ends. Before, nothing moved between 20% and 80%, then everything jumped an octave at once
        {   const bool chordal = c.role == Role::Harmony || c.role == Role::Pad || (c.role == Role::Rhythm && part(p).family != Family::Percussion && !isDrum(p));
            if (chordal) c.regSemis = (int) std::lround((std::clamp(reg, 0.0f, 1.0f) - 0.5f) * 24.0f);
            else if (c.role != Role::Rhythm && c.role != Role::Rest) {   // 1.61: every line (the tune, a second voice, a countermelody, the bass) moves too, an
                // octave, from three quarters up or a quarter down (before, only the tune went up, at 80%: "one instrument, not the rest")
                if (reg > 0.75f) c.octave += 1;
                if (reg < 0.25f) c.octave -= 1;
            } }
        break;
    }
    return c;
}

static void applyColour(CellInfo& c, int p, Colour col, const Idea& idea) {
    const CellInfo before = c;
    auto rest = [&] { c.role = Role::Rest; };
    auto lead = [&] (int oct = 0) { c.role = Role::Melody; c.figure = Figure::Line; c.octave = oct; if (c.level < 2) c.level = 2; };
    if (isDrum(p)) {
        if (col == Colour::Warm || col == Colour::Transparent || col == Colour::Chamber) rest();
        else if (col == Colour::Epic) { c.role = Role::Rhythm; if (c.figure != Figure::Ostinato) c.figure = Figure::Hits; c.level = std::max(c.level, 3); }
        c.fromColour = c.role != before.role || c.figure != before.figure || c.level != before.level;
        return;
    }
    switch (col) {
        case Colour::Balanced: break;
        case Colour::Warm:
            if (p == Fl || p == Gl || p == Tp) rest();
            else if (p == V1 && c.role == Role::Melody) { c.role = Role::Harmony; c.figure = Figure::Sustain; c.octave = -1; }
            else if (p == Hn) lead();
            else if (p == Vc && c.role != Role::Rest) lead();
            else if (p == Va) lead(1);
            break;
        case Colour::Bright:
            if (p == Tb || p == Tu || p == Bn) rest();
            else if (p == Fl) lead(1);
            else if (p == V1) lead();
            else if (p == Gl) { c.role = Role::Colour; c.figure = Figure::Line; c.level = 1; }
            else if (p == Hp && c.role != Role::Rest) { c.figure = Figure::ArpUp; c.rate = Rate::Sixteenth; }
            break;
        case Colour::Dark:
            if (p == Fl || p == Gl || p == Tp) rest();
            else if ((p == V1 || p == V2) && c.role != Role::Rest) c.octave = -1;
            else if (p == Vc || p == Bn) lead(p == Bn ? 0 : 0);
            else if (p == Tb) { c.role = Role::Pad; c.figure = Figure::Sustain; c.level = std::max(c.level, 2); }
            break;
        case Colour::Transparent: {
            for (auto& l : idea.layers) {
                auto it = std::find(l.parts.begin(), l.parts.end(), p);
                if (it != l.parts.end() && it != l.parts.begin()) rest();
            }
            break;
        }
        case Colour::Epic:
            if (c.role == Role::Rest) {
                if (p == Hn || p == Tp) lead();
                else if (p == Tb) { c.role = Role::Pad; c.figure = Figure::Sustain; }
                else if (p == Tu) { c.role = Role::Bass; c.figure = Figure::Sustain; }
                else if (p == Ti) { c.role = Role::Rhythm; c.figure = Figure::Hits; c.rate = Rate::Half; }
                else if (p == Cb || p == Vc) { c.role = Role::Bass; c.figure = Figure::Sustain; }
                else if (p == V1 || p == V2 || p == Va) { c.role = Role::Harmony; c.figure = Figure::Sustain; }
                else if (p == Gl) { c.role = Role::Colour; c.figure = Figure::Line; }
            }
            if (p == Cb) c.octave = std::min(c.octave, 0) - (c.role == Role::Bass ? 0 : 0);
            if (c.role != Role::Rest) c.level = std::min(4, c.level + 1);
            break;
        case Colour::Chamber:
            if (part(p).family == Family::Brass || p == Ti || p == Gl || p == Ob || p == Bn) rest();
            break;
        default: break;
    }
    c.fromColour = c.role != before.role || c.octave != before.octave || c.figure != before.figure || c.level != before.level;
}

CellInfo resolveCell(const Plan& plan, const Song&, int si, int p, Colour col) {
    if (si < 0 || si >= (int) plan.sections.size()) { CellInfo c; c.role = Role::Rest; return c; }
    const Section& s = plan.sections[(size_t) si];
    col = colourAt(plan, si, col);   // 1.19: the section's own colour
    const Idea idea = sectionIdea(plan, s);
    CellInfo c = fromIdea(idea, p);
    applyColour(c, p, col, idea);
    const Cell& u = s.cells[(size_t) p];
    if (u.role != Role::Auto) {
        if (c.role == Role::Rest && u.role != Role::Rest) { c.figure = u.role == Role::Melody || u.role == Role::Counter || u.role == Role::SecondVoice ? Figure::Line : Figure::Sustain; c.rate = Rate::Eighth; c.level = 2; }
        c.role = u.role; c.fromColour = false;
    }
    if (u.figure != Figure::Auto) { c.figure = u.figure; c.figMine = true; if (c.rate == Rate::Auto) c.rate = defaultRate(u.figure); }
    if (u.rate != Rate::Auto) { c.rate = u.rate; c.rateMine = true; }   // 1.13: how fast, as you chose
    if (u.art != Art::Auto) { c.art = u.art; c.artUser = true; }
    c.userOct = u.octave;   // 1.17: applied to the whole part at the end (before, chords and bass were voiced back into range and lost it)
    if (u.dbl == 1) c.dblOct = 0; else if (u.dbl == 2) c.dblOct = -1; else if (u.dbl == 3) c.dblOct = 1;   // 1.4.6: Sections > Double
    if (u.level >= 0) c.level = u.level;
    c.levelMine = u.level >= 0;
    if (!partOnAt(plan, si, p)) c.role = Role::Rest;   // 1.19: the section's own ensemble
    else if (plan.liveView && plan.joinLive[(size_t) p] && c.role == Role::Rest && u.role == Role::Auto) joinedJob(c, p);   // 1.17: you switched it on while trying ideas
    return c;
}
// 1.17: an instrument you switched on while trying ideas, resting in the idea: a job of its family, quiet enough to blend
void joinedJob(CellInfo& c, int p) {
    c.fromColour = false; c.level = 2; c.art = Art::Auto; c.artUser = false; c.octave = 0; c.rate = Rate::Quarter; c.layer = "you switched it on";
    if (isDrum(p) || p == Ti) { c.role = Role::Rhythm; c.figure = p == Cy ? Figure::Hits : Figure::Pulse; return; }
    if (p == Cb || p == Tu) { c.role = Role::Bass; c.figure = Figure::Sustain; return; }
    if (p == Gl) { c.role = Role::Colour; c.figure = Figure::Sustain; return; }
    if (p == Hp) { c.role = Role::Harmony; c.figure = Figure::ArpUp; c.rate = Rate::Eighth; return; }
    c.role = isPiano(p) ? Role::Harmony : Role::Pad; c.figure = Figure::Sustain;
}

// ---------------------------------------------------------------- helpers
namespace {
struct Ctx {
    const Song& song;
    std::vector<SNote> melody, bass;
    double spb;   // seconds per beat
};
}

int fitRange(int pitch, int p, int octave) {
    const auto& d = part(p);
    pitch += octave * 12;
    while (pitch < d.low) pitch += 12;
    while (pitch > d.high) pitch -= 12;
    return std::clamp(pitch, d.low, d.high);
}
// the pitch with pitch class `pc` nearest to `target`, inside the part's range (comfort first)
int nearestPc(int pc, int target, int p) {
    const auto& d = part(p);
    int best = -1, bestD = 1 << 20;
    for (int o = 0; o < 11; ++o) {
        const int c = ((pc % 12) + 12) % 12 + 12 * o;
        if (c < d.low || c > d.high) continue;
        const int dist = std::abs(c - target) + (c < d.comfortLow || c > d.comfortHigh ? 7 : 0);
        if (dist < bestD) { bestD = dist; best = c; }
    }
    return best < 0 ? fitRange(target, p) : best;
}
int velFor(int level) { return std::clamp(38 + level * 20, 20, 124); }
double strongBeat(double t, const Song& s) {   // 1 = downbeat, 0.5 = mid-bar strong beat, 0 = weak
    const int bar = s.barAt(t + 1e-6);
    const double pos = t - s.barStart(bar);
    if (pos < 1e-3) return 1;
    if (s.numAt(bar) == 4 && std::abs(pos - 2) < 1e-3) return 0.5;
    return 0;
}
// 1.57: a note played by hand (live, or recorded and not quantized) is never exactly on the beat: within 30 ms
// at 120 (a 16th of a beat) of a strong beat it is on it, so live and the playback give the second voice the same notes
static double strongBeatNear(double t, const Song& s) {
    const double q = std::round(t * 4.0) / 4.0;
    return std::abs(q - t) <= 0.0625 ? strongBeat(q, s) : strongBeat(t, s);
}
std::vector<int> scaleOf(const Song& s, int bar) {
    const KeySpan* k = s.keyAtBar(bar);
    const auto& lib = orch::modeLibrary();
    const int mode = k && k->mode >= 0 && k->mode < (int) lib.size() ? k->mode : 0;
    std::vector<int> out;
    for (int st : lib[(size_t) mode].steps) out.push_back(((k ? k->tonic : 0) + st) % 12);
    return out;
}
// 1.59: the scale a second voice counts its interval in: seven notes. In a pentatonic key (five notes) "a 6th below"
// counted five steps and landed on the octave (a 3rd below gave a 4th): the full scale on the same home note holds them
std::vector<int> voiceScale(const Song& s, int bar) {
    auto sc = scaleOf(s, bar);
    if (sc.size() >= 7 || sc.empty()) return sc;
    const KeySpan* k = s.keyAtBar(bar); const int ton = k ? k->tonic : sc.front();
    const auto& lib = orch::modeLibrary();
    int best = -1; float bp = -1;
    for (size_t m = 0; m < lib.size(); ++m) {
        if (lib[m].steps.size() != 7) continue;
        bool all = true; for (int pc : sc) all = all && std::find(lib[m].steps.begin(), lib[m].steps.end(), ((pc - ton) % 12 + 12) % 12) != lib[m].steps.end();
        if (all && lib[m].prior > bp) { bp = lib[m].prior; best = (int) m; }
    }
    if (best < 0) return sc;
    std::vector<int> out; for (int st : lib[(size_t) best].steps) out.push_back((ton + st) % 12);
    return out;
}

// the melody of the song: the Lead line, or the top notes of everything that's on
// 1.64: the top notes of your chords, one at a time: what a colour instrument (glockenspiel, celesta, harp) sparkles on
// when the song has no tune
static std::vector<SNote> chordTopsOf(const Song& s) {
    std::vector<SNote> all, m;
    for (auto& l : s.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Other)) all.insert(all.end(), l.notes.begin(), l.notes.end());
    for (auto& n : all) {
        bool top = true;
        for (auto& o : all) if (o.pitch > n.pitch && o.start < n.start + n.len - 0.05 && o.start + o.len > n.start + 0.05) { top = false; break; }
        if (top) m.push_back(n);
    }
    std::sort(m.begin(), m.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
    std::vector<SNote> out;
    for (auto& n : m) {
        if (!out.empty() && n.start < out.back().start + 1e-3) { if (n.pitch > out.back().pitch) out.back() = n; continue; }
        if (!out.empty() && out.back().start + out.back().len > n.start) out.back().len = std::max(0.05, n.start - out.back().start);
        out.push_back(n);
    }
    return out;
}
static std::vector<SNote> melodyOf(const Song& s) {
    std::vector<SNote> m;
    for (auto& l : s.lines) if (l.on && l.role == LineRole::Melody) m.insert(m.end(), l.notes.begin(), l.notes.end());
    // 1.84.4: where there is no tune, the melody you marked (an instrument whose group is Melody)
    for (auto& g : s.guide) { bool over = false; for (auto& x : m) if (x.start < g.start + g.len - 1e-3 && x.start + x.len > g.start + 1e-3) { over = true; break; } if (!over) m.push_back(g); }
    if (!s.guide.empty()) std::sort(m.begin(), m.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
    // 1.62: with no tune line (you recorded chords only), the tune instruments rest, as they do live. Before, the playback made
    // a tune of the top notes of your chords: the violins and horns held notes you never heard live
    const bool tuneOfChords = false;
    if (m.empty() && tuneOfChords) {
        std::vector<SNote> all;
        for (auto& l : s.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Other)) all.insert(all.end(), l.notes.begin(), l.notes.end());
        for (auto& n : all) {
            bool top = true;
            for (auto& o : all) if (o.pitch > n.pitch && o.start < n.start + n.len - 0.05 && o.start + o.len > n.start + 0.05) { top = false; break; }
            if (top) m.push_back(n);
        }
    }
    std::sort(m.begin(), m.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
    // one note at a time
    std::vector<SNote> out;
    for (auto& n : m) {
        if (!out.empty() && n.start < out.back().start + 1e-3) { if (n.pitch > out.back().pitch) out.back() = n; continue; }
        if (!out.empty() && out.back().start + out.back().len > n.start) out.back().len = std::max(0.05, n.start - out.back().start);
        out.push_back(n);
    }
    return out;
}
// the notes of the lines of one kind (your second voice, your counter-line), one at a time
static std::vector<SNote> linesOf(const Song& s, LineRole r) {
    std::vector<SNote> m;
    for (auto& l : s.lines) if (l.on && l.role == r) m.insert(m.end(), l.notes.begin(), l.notes.end());
    std::sort(m.begin(), m.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
    return m;
}
// 1.72 HALF AND DOUBLE TIME. A part plays its figure on a song stretched (half time) or squeezed (double time) from
// the section's start: one bar of the figure then lasts two bars of your song (or half a bar). Its chords, key and your
// notes are moved with it, so every note still lands on the chord under it; the notes are then put back on your
// song's timeline. k: how much longer everything is (2 half time, 0.5 double time)
double speedFactor(int speed) { return speed < 0 ? 2.0 : speed > 0 ? 0.5 : 1.0; }
const char* speedName(int speed) { return speed < 0 ? "Half time" : speed > 0 ? "Double time" : "As written"; }
int partSpeed(const Section& s, int p) {
    const bool perc = isDrum(p) || p == Ti;
    return perc && s.perc >= 0 ? s.percSpeed : s.speed;
}
static Song warpSong(const Song& s, double t0, double k) {
    Song w = s;
    const int b0 = s.barAt(t0 + 1e-6);
    w.num = s.numAt(b0); w.den = s.denAt(b0); w.meter.clear();
    w.tempo.clear();
    w.bpm = std::max(10.0, s.bpm / k);
    const double bl = w.barLen(0);
    const double L = std::max(bl, (s.length() - t0) / k);
    w.bars = std::max(1, (int) std::ceil(L / bl - 1e-6));
    auto at = [&] (double t) { return (t - t0) / k; };
    for (auto& l : w.lines) {
        std::vector<SNote> v;
        for (auto n : l.notes) {
            if (n.start + n.len <= t0 + 1e-6) continue;
            double a = at(n.start), e = at(n.start + n.len);
            a = std::max(0.0, a);
            if (e - a < 0.01) continue;
            n.start = a; n.len = e - a; v.push_back(n);
        }
        l.notes = std::move(v);
        std::vector<std::pair<double, float>> wh; for (auto [b, x] : l.wheel) if (b >= t0) wh.push_back({at(b), x}); l.wheel = std::move(wh);
        std::vector<std::pair<double, double>> ws; for (auto [a, b] : l.wheelSpans) if (b > t0) ws.push_back({std::max(0.0, at(a)), at(b)}); l.wheelSpans = std::move(ws);
    }
    w.chords.clear();
    for (auto c : s.chords) {
        if (c.end <= t0 + 1e-6) continue;
        c.start = std::max(0.0, at(c.start)); c.end = at(c.end);
        if (c.end - c.start < 1e-3) continue;
        c.bar = w.barAt(c.start + 1e-6); w.chords.push_back(c);
    }
    auto vbar = [&] (int bar) { return std::clamp((int) std::floor(at(s.barStart(std::clamp(bar, 0, s.bars))) / bl + 1e-6), 0, w.bars); };
    w.keys.clear();
    for (auto ks : s.keys) {
        if (ks.endBar <= b0) continue;
        ks.startBar = vbar(std::max(ks.startBar, b0)); ks.endBar = ks.endBar >= s.bars ? w.bars : std::max(ks.startBar + 1, vbar(ks.endBar));
        w.keys.push_back(ks);
    }
    if (w.keys.empty() && !s.keys.empty()) { KeySpan k2 = s.keys.back(); k2.startBar = 0; k2.endBar = w.bars; w.keys.push_back(k2); }
    w.keyEdits.clear(); w.chordEdits.clear(); w.fx.clear();
    return w;
}
static std::vector<SNote> bassOf(const Song& s) {
    std::vector<SNote> b;
    for (auto& l : s.lines) if (l.on && l.role == LineRole::Bass) b.insert(b.end(), l.notes.begin(), l.notes.end());
    std::sort(b.begin(), b.end(), [] (const SNote& x, const SNote& y) { return x.start < y.start; });
    return b;
}

// ---------------------------------------------------------------- figures
namespace {
// 1.69.1: the chord as you voiced it: the notes of your chords line sounding when the chord starts (low to high).
// Arpeggios and the movements in the key take their shape from it (your inversion, your spacing, your top note).
static std::vector<int> playedVoicing(const Song& s, double t) {
    std::vector<int> v;
    for (auto& ln : s.lines) {
        if (ln.role != LineRole::Harmony || !ln.on) continue;
        for (auto& n : ln.notes) if (n.start <= t + 0.12 && n.start + n.len > t + 0.12) v.push_back(n.pitch);
    }
    std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}
// 1.69.1: the pitch classes you play for this chord (colours too: an added 7th, 9th, 11th), when they are this chord
// (its root and most of its notes in them; a corrected or reharmonized chord: none, Batuta's chord as before)
std::vector<int> yourPcsIn(const Song& s, const ChordSpan& ch) {
    auto pcs = orch::chordPcs(ch.chord); for (auto& q : pcs) q = ((q % 12) + 12) % 12;
    std::vector<int> mine; for (int q : playedVoicing(s, ch.start)) { const int pc = ((q % 12) + 12) % 12; if (std::find(mine.begin(), mine.end(), pc) == mine.end()) mine.push_back(pc); }
    int shared = 0; for (int q : pcs) shared += std::find(mine.begin(), mine.end(), q) != mine.end();
    const int root = ((ch.chord.root % 12) + 12) % 12;
    // 1.69.2: your notes together with the chord's: a chord you corrected or reharmonized (C major made Cmaj9) keeps its 7th
    // and 9th (1.69.1 played only your C-E-G there), and the colours you play stay in
    if (mine.size() >= 2 && std::find(mine.begin(), mine.end(), root) != mine.end() && shared * 2 >= (int) pcs.size()) {
        for (int q : pcs) if (std::find(mine.begin(), mine.end(), q) == mine.end()) mine.push_back(q);
        return mine;
    }
    return {};
}
// 1.69.1: a chord you hold across bars is one chord to an arpeggio: where it started (the song splits it bar by bar; live,
// holding it, the figure goes on from where it started, so the playback does too: the movements in the key were starting
// again every bar in the playback and not live). A new attack of yours starts it again.
static double runStart(const Song& s, const ChordSpan& ch) {
    size_t i = 0; while (i < s.chords.size() && &s.chords[i] != &ch) ++i;
    if (i >= s.chords.size()) return ch.start;
    auto pcsOf = [] (const ChordSpan& c) { auto v = orch::chordPcs(c.chord); for (auto& q : v) q = ((q % 12) + 12) % 12; std::sort(v.begin(), v.end()); return v; };
    auto attackAt = [&] (double t) { for (auto& ln : s.lines) if (ln.on && (ln.role == LineRole::Harmony || ln.role == LineRole::Bass)) for (auto& n : ln.notes) if (std::abs(n.start - t) < 0.1) return true; return false; };
    double start = ch.start;
    while (i > 0) {
        const auto& cur = s.chords[i]; const auto& prev = s.chords[i - 1];
        if (prev.end < cur.start - 1e-3 || pcsOf(prev) != pcsOf(cur) || prev.chord.bassPc() != cur.chord.bassPc() || attackAt(cur.start)) break;
        start = prev.start; --i;
    }
    return start;
}
// 1.69.11: As is with Divisi a2 / a3 / Library: the keys you play, up to `lim` of them. A bass part keeps the lowest; a
// chord part the top, the bottom, then down from the top
static std::vector<int> keepVoices(std::vector<int> v, int lim, bool low) {
    std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end());
    if ((int) v.size() <= lim) return v;
    std::vector<int> k;
    if (low) k.assign(v.begin(), v.begin() + lim);
    else { k.push_back(v.back()); if (lim > 1) k.push_back(v.front()); for (int i = (int) v.size() - 2; i > 0 && (int) k.size() < lim; --i) k.push_back(v[(size_t) i]); }
    std::sort(k.begin(), k.end()); return k;
}
static int foldInto(int q, int lo, int hi) { while (q < lo && q + 12 <= 127) q += 12; while (q > hi && q - 12 >= 0) q -= 12; return q; }
struct Gen {
    const Song& s; const std::vector<SNote>& melody; const std::vector<SNote>& bassLine;
    std::vector<PNote>& out; int p; const CellInfo& c; double t0, t1; float swing;
    int lastPitch = -1;
    double runStart = -1, runEnd = -1;   // the whole run when it's played in phases (a section that builds)
    int every = 2;                        // the variation develops every this many bars
    float cmBusy = 0.5f; bool cmContrary = true, cmGaps = true;   // countermelodies
    int melodyRef = 79;          // 1.52: where the live keyboard's tune is reckoned from (the split + a fifth): playback places a line the same way
    int handsRs = 99;            // 1.60: the register of your hands at the last chord (99: none yet): a new register starts the voicing again
    int leadShift = -1000;       // 1.59: how far the instrument playing the tune moves it (its octave): a second voice is a 6th below what you hear
    std::vector<int>* ladderOut = nullptr;   // 1.67: the ladder a scale figure walks (for live: the same ladder, so each step is the same note)
    int block(double t) const { const int b0 = s.barAt((runStart >= 0 ? runStart : t0) + 1e-6); return std::max(0, (s.barAt(t + 1e-6) - b0) / std::max(1, every)); }
    int var() const { return std::clamp(c.var, 1, kVariations); }

    bool exact = false;                   // "as it is": your timing, lengths and velocities, untouched
    bool lenMeant = false;                // 1.75: a Magic piano rhythm: its lengths are meant
    double early = 0;            // your early-written legato notes: up to this before the section start are this section's
    bool sketchTimed = false;    // this generator follows your notes' timing
    bool outside(double st) const { return st < t0 - early - 1e-6 || st >= t1 - early - 1e-6; }
    void add(double st, double len, int pitch, int vel, Art art = Art::Auto) {
        if (st < t0 - early - 1e-6 || st >= t1 - 1e-6 || pitch < 0) return;
        if (exact) { PNote n; n.start = st; n.len = std::max(0.01, len); n.pitch = std::clamp(pitch, 0, 127); n.vel = std::clamp(vel, 1, 127); n.art = art; n.exact = true; n.fromSketch = true; n.lenMeant = lenMeant; out.push_back(n); return; }
        // an octave down or up never takes an instrument outside its range: fold it back in
        if (!isDrum(p)) { const auto& d = part(p); while (pitch < d.low && pitch + 12 <= 127) pitch += 12; while (pitch > d.high && pitch - 12 >= 0) pitch -= 12; }
        // swing: off-beat eighths come a little late
        const double frac = st - std::floor(st + 1e-9);
        if (swing > 0 && std::abs(frac - 0.5) < 1e-3) { st += swing * 0.17; len = std::max(0.05, len - swing * 0.17); }
        len = std::min(len, t1 - st);
        if (len <= 0.01) return;
        PNote n; n.start = st; n.len = len; n.pitch = std::clamp(pitch, 0, 127); n.vel = std::clamp(vel, 1, 127); n.art = art; n.fromSketch = sketchTimed;
        out.push_back(n);
    }
    std::vector<int> chordTones(const ChordSpan& ch) { return orch::chordPcs(ch.chord); }

    // tones for the harmony parts: each harmony instrument takes a different chord tone
    int harmonyTone(const ChordSpan& ch, int index, int count, int target) {
        auto pcs = chordTones(ch);
        if (pcs.empty()) return -1;
        // the root is the bass's; upper parts prefer the 3rd, 5th, 7th
        std::vector<int> upper;
        for (size_t i = 1; i < pcs.size(); ++i) upper.push_back(pcs[i]);
        upper.push_back(pcs[0]);
        const int pc = upper[(size_t) (index % (int) upper.size())];
        (void) count;
        return nearestPc(pc, lastPitch >= 0 ? lastPitch : target, p);
    }

    std::vector<int> ladder(const ChordSpan& ch, int from, int notes) {
        auto pcs = chordTones(ch);
        std::vector<int> l;
        if (pcs.empty()) return l;
        std::set<int> set(pcs.begin(), pcs.end());
        for (int k = from; (int) l.size() < notes && k <= part(p).high; ++k) if (set.count(((k % 12) + 12) % 12)) l.push_back(k);
        return l;
    }
};
}

std::vector<int> yourPcs(const Song& s, const ChordSpan& ch) { return yourPcsIn(s, ch); }   // 1.69.1
// ---------------------------------------------------------------- numbered variations
int variationFor(const Plan& plan, int si, int p) {
    if (si < 0 || si >= (int) plan.sections.size()) return 1;
    const auto& sec = plan.sections[(size_t) si];
    if (sec.var[(size_t) p] > 0) return std::clamp(sec.var[(size_t) p], 1, kVariations);
    // an idea that asks for one (a duet in sixths) keeps it
    if (sec.idea >= 0 && sec.idea < ideaCount(plan))
        for (auto& l : sectionIdea(plan, sec).layers)
            if (l.var > 0 && std::find(l.parts.begin(), l.parts.end(), p) != l.parts.end()) return std::clamp(l.var, 1, kVariations);
    // Batuta picks: the first time an idea plays, its own pattern (1); each return of the idea, another one
    // (1.28: a silence doesn't count, and a section split around one counts once, so the music after it stays the same)
    int k = 0, prev = -1;
    for (int i = 0; i < si; ++i) {
        const auto& x = plan.sections[(size_t) i];
        if (x.silent) continue;
        const bool sameRun = prev >= 0 && plan.sections[(size_t) prev].idea == x.idea && plan.sections[(size_t) prev].name == x.name;
        if (x.idea == sec.idea && !sameRun) ++k;
        prev = i;
    }
    if (prev >= 0 && plan.sections[(size_t) prev].idea == sec.idea && plan.sections[(size_t) prev].name == sec.name && k > 0) --k;   // the second half of a split section: as its first half
    return k == 0 ? 1 : 1 + (k * 7 + p * 3) % kVariations;
}
int newVariation(const Plan& plan, int si, int p, unsigned seed) {
    std::vector<int> tried;
    if (si >= 0 && si < (int) plan.sections.size()) tried = plan.sections[(size_t) si].varTried[(size_t) p];
    tried.push_back(variationFor(plan, si, p));
    std::vector<int> fresh;
    for (int v = 1; v <= kVariations; ++v) if (std::find(tried.begin(), tried.end(), v) == tried.end()) fresh.push_back(v);
    if (fresh.empty()) for (int v = 1; v <= kVariations; ++v) fresh.push_back(v);
    seed = seed * 1103515245u + 12345u;
    return fresh[(size_t) ((seed >> 8) % fresh.size())];
}
namespace {
// arpeggio and broken-chord contours: steps through the chord's ladder (variation 1 is the figure's own)
const int kContour[kVariations][8] = {
    {0, 1, 2, 3, 4, 5, 6, 7}, {7, 6, 5, 4, 3, 2, 1, 0}, {0, 1, 2, 3, 4, 3, 2, 1}, {0, 2, 1, 3, 2, 4, 3, 5},
    {0, 2, 1, 2, 0, 2, 1, 2}, {0, 2, 4, 2, 0, 2, 4, 2}, {0, 1, 2, 1, 3, 2, 4, 3}, {0, 3, 1, 4, 2, 5, 3, 6},
    {0, 4, 2, 4, 1, 4, 2, 4}, {0, 2, 4, 6, 5, 3, 1, 3}, {4, 0, 4, 1, 4, 2, 4, 1}, {0, 1, 2, 4, 3, 2, 1, 2},
    {0, 4, 3, 2, 1, 4, 3, 2}, {2, 1, 0, 1, 2, 3, 4, 3}, {0, 0, 2, 2, 1, 1, 3, 3}, {0, 2, 1, 3, 2, 1, 0, 1},
    {0, 3, 2, 5, 4, 7, 6, 5}, {6, 4, 5, 3, 4, 2, 3, 1}, {0, 2, 4, 7, 4, 2, 0, 2}, {0, 5, 1, 5, 2, 5, 3, 5},
    {3, 2, 1, 0, 1, 2, 3, 4}, {0, 1, 0, 2, 0, 3, 0, 4}, {0, 2, 3, 1, 4, 5, 3, 6}, {0, 4, 1, 5, 2, 6, 3, 7}};
}
// steps as bits: B(0, 3, 6) = steps 0, 3 and 6
static constexpr unsigned B() { return 0; }
template <typename... T> static constexpr unsigned B(int a, T... r) { return (1u << a) | B(r...); }
static const WorldRhythm kWorld[] = {
    {"Cinquillo (Cuba)", 16, B(0, 2, 3, 5, 6, 8, 10, 11, 13, 14), B(0, 8)},
    {"Son clave 3-2 (Cuba)", 16, B(0, 3, 6, 10, 12), B(0, 10)},
    {"Bossa nova clave (Brazil)", 16, B(0, 3, 6, 10, 13), B(0)},
    {"Maqsum (Arabic)", 8, B(0, 1, 3, 4, 6), B(0, 4)},
    {"12/8 bell (West Africa)", 12, B(0, 2, 4, 5, 7, 9, 11), B(0)},
    {"Aksak 3+3+3+3+2+2 (Balkans)", 16, 0xffffu, B(0, 3, 6, 9, 12, 14)},
    {"Khanda 5+5+6 (India)", 16, 0xffffu, B(0, 5, 10)},
    {"Buler\xc3\xad" "as accents (Flamenco)", 12, 0xfffu, B(2, 5, 7, 9, 11)},
    {"Interlocking, on the beat (Bali)", 16, B(0, 2, 4, 6, 8, 10, 12, 14), B(0, 8)},
    {"Interlocking, off the beat (Bali)", 16, B(1, 3, 5, 7, 9, 11, 13, 15), 0u},
    {"Bai\xc3\xa3o (Brazil)", 16, B(0, 3, 6, 8, 11, 14), B(0, 8)},
    {"Habanera (Cuba)", 16, B(0, 3, 4, 6, 8, 11, 12, 14), B(0, 8)},
    // 13-: odd and compound meters, one bar each, on the meter's own grid
    {"3/8 in one", 3, 0x7u, B(0)},                                   // 13
    {"3/8 sixteenths", 6, 0x3fu, B(0)},                              // 14
    {"6/8 3+3", 6, 0x3fu, B(0, 3)},                                  // 15
    {"6/8 lilt", 6, B(0, 2, 3, 5), B(0, 3)},                         // 16
    {"6/8 hemiola 2+2+2", 6, 0x3fu, B(0, 2, 4)},                     // 17
    {"6/8 tarantella", 12, 0xfffu, B(0, 6)},                         // 18
    {"9/8 3+3+3", 9, 0x1ffu, B(0, 3, 6)},                            // 19
    {"9/8 2+2+2+3", 9, 0x1ffu, B(0, 2, 4, 6)},                       // 20
    {"12/8 3+3+3+3", 12, 0xfffu, B(0, 3, 6, 9)},                     // 21
    {"12/8 shuffle", 12, B(0, 2, 3, 5, 6, 8, 9, 11), B(0, 6)},       // 22
    {"5/8 3+2", 5, 0x1fu, B(0, 3)},                                  // 23
    {"5/8 2+3", 5, 0x1fu, B(0, 2)},                                  // 24
    {"5/4 3+2", 10, 0x3ffu, B(0, 6)},                                // 25
    {"5/4 2+3", 10, 0x3ffu, B(0, 4)},                                // 26
    {"5/4 sixteenths 3+3+2+3+3+2+2+2", 20, 0xfffffu, B(0, 3, 6, 8, 11, 14, 16, 18)},   // 27
    {"7/8 2+2+3", 7, 0x7fu, B(0, 2, 4)},                             // 28
    {"7/8 3+2+2", 7, 0x7fu, B(0, 3, 5)},                             // 29
    {"7/8 sixteenths 2+2+3", 14, 0x3fffu, B(0, 4, 8)},               // 30
    {"7/4 4+3", 14, 0x3fffu, B(0, 8)},                               // 31
    {"7/4 3+2+2", 14, 0x3fffu, B(0, 6, 10)},                         // 32
    {"6/4 3+3", 12, 0xfffu, B(0, 6)},                                // 33
    {"6/4 2+2+2", 12, 0xfffu, B(0, 4, 8)},                           // 34
    {"11/8 3+3+3+2", 11, 0x7ffu, B(0, 3, 6, 9)},                     // 35
    {"3/4 hemiola 2+2+2", 6, 0x3fu, B(0, 2, 4)},                     // 36
    {"3/4 sixteenths", 12, 0xfffu, B(0)},                            // 37
    {"6/8 off the beat", 6, B(1, 2, 4, 5), B(1, 4)},                 // 38
    {"5/4 comping 3+2", 10, B(0, 3, 6, 8), B(0, 6)},                 // 39
    {"7/8 sparse 2+2+3", 7, B(0, 2, 4), B(0)},                       // 40
    // 1.71: rhythms with air (rests inside the bar), for pulses, ostinatos and arpeggios; 4/4 on sixteenths
    {"Air: breathing eighths", 16, B(0, 2, 6, 8, 10, 14), B(0, 8)},                    // 41
    {"Air: tresillo", 16, B(0, 6, 12), B(0)},                                          // 42
    {"Air: long-short, gaps", 16, B(0, 3, 8, 11), B(0, 8)},                            // 43
    {"Air: push and rest", 16, B(0, 2, 3, 8, 10, 11), B(0, 8)},                        // 44
    {"Air: syncopated", 16, B(2, 6, 10, 12), B(6)},                                    // 45
    {"Air: bursts of three", 16, B(0, 1, 2, 8, 9, 10), B(0, 8)},                       // 46
    {"Air: off-beat breaths", 16, B(2, 6, 10, 14), B(2, 10)},                          // 47
    {"Air: heartbeat", 16, B(0, 2, 8, 10), B(0, 8)},                                   // 48
    {"Air: dotted push", 16, B(0, 3, 6, 10, 12), B(0, 10)},                            // 49
    {"Air: clockwork with gaps", 16, B(0, 1, 2, 3, 8, 9, 10, 11), B(0, 8)},            // 50
    {"Air: call and answer", 16, B(0, 2, 4, 12, 14), B(0, 12)},                        // 51
    {"Air: broken sixteenths", 16, B(0, 1, 3, 4, 8, 9, 11, 14), B(0, 8)},              // 52
    {"Air: sparse 3+2", 16, B(0, 6, 10), B(0)},                                        // 53
    {"Air: bounce and float", 16, B(0, 2, 5, 8, 13), B(0, 8)},                         // 54
    {"Run: gallop climb", 16, B(0, 2, 3, 4, 6, 7, 8, 10, 11, 12, 14, 15), B(0, 4, 8, 12)},   // 55
    {"Run: run and stop", 16, B(0, 1, 2, 3, 4, 5, 6, 8), B(0, 8)},                     // 56
    {"Run: bursts", 16, B(0, 1, 2, 4, 5, 6, 8, 9, 10, 12), B(0, 4, 8, 12)},            // 57
    {"Run: climb and land", 16, B(0, 1, 2, 3, 6, 8, 9, 10, 11, 14), B(0, 6, 8, 14)},   // 58
    {"Run: 3+3+2 with breaths", 16, B(0, 1, 2, 6, 7, 8, 12, 13), B(0, 6, 12)},        // 59
    {"Run: syncopated", 16, B(0, 3, 4, 7, 8, 11, 12, 14), B(0, 3, 7, 11)},             // 60
};
const WorldRhythm* worldRhythm(int w) { return w >= 1 && w <= (int) (sizeof(kWorld) / sizeof(kWorld[0])) ? &kWorld[w - 1] : nullptr; }
namespace {
// rhythms for pulses: which steps of a group of four play
const int kMask[8][4] = {{1, 1, 1, 1}, {1, 0, 1, 1}, {1, 1, 0, 1}, {1, 1, 1, 0}, {1, 0, 0, 1}, {1, 0, 1, 0}, {0, 1, 1, 1}, {1, 1, 0, 0}};
// walking bass shapes: 0 root, 1 third, 2 fifth, 3 sixth, 4 octave, 5 approach to the next root, 6 fifth below
const int kWalk[kVariations][4] = {
    {0, 1, 2, 5}, {0, 2, 4, 5}, {0, 4, 2, 5}, {0, 2, 1, 5}, {0, 1, 2, 3}, {0, 6, 0, 5}, {0, 2, 3, 5}, {0, 4, 3, 2},
    {0, 0, 2, 5}, {0, 2, 0, 5}, {0, 1, 0, 5}, {0, 3, 2, 1}, {4, 2, 1, 5}, {0, 2, 6, 5}, {0, 1, 3, 5}, {0, 4, 1, 5},
    {0, 6, 2, 5}, {0, 2, 4, 2}, {0, 1, 2, 4}, {0, 3, 4, 5}, {0, 2, 1, 0}, {6, 0, 2, 5}, {0, 4, 0, 5}, {0, 2, 5, 5}};
// hits and stabs: eighth-note positions in a 4/4 bar
const std::vector<int> kHits[kVariations] = {
    {0}, {0, 4}, {0, 3}, {0, 6}, {0, 3, 6}, {0, 2, 4, 6}, {0, 5}, {0, 3, 4}, {0, 7}, {0, 1, 4}, {0, 4, 6}, {0, 2, 5},
    {0, 3, 5, 7}, {0, 6, 7}, {1, 4}, {0, 4, 5}, {0, 2, 3}, {0, 3, 6, 7}, {0, 1, 2, 4}, {2, 6}, {0, 5, 6}, {0, 4, 7}, {0, 2, 6}, {0, 1, 3, 6}};
// bass patterns on the beats: 0 root, 1 fifth, 2 octave, -1 rest
const int kMarch[kVariations][4] = {
    {0, -1, 1, -1}, {0, 1, 0, 1}, {0, 0, 1, 1}, {0, -1, 0, 1}, {0, 2, 1, 2}, {0, -1, 2, -1}, {0, 1, 2, 1}, {0, 0, 0, 1},
    {0, -1, 1, 0}, {2, 0, 1, 0}, {0, 1, -1, 1}, {0, -1, -1, 1}, {0, 2, 0, 1}, {0, 0, 2, 1}, {1, 0, 1, 0}, {0, -1, 0, -1},
    {0, 1, 1, 0}, {0, 2, -1, 1}, {0, -1, 2, 1}, {0, 1, 0, 2}, {0, 0, -1, 1}, {2, 1, 0, -1}, {0, 2, 2, 1}, {0, 1, -1, 2}};
// how a figure develops every few bars: the same, again, shifted, then answered
int blockShape(int block) { static const int s[4] = {0, 0, 2, 3}; return s[block % 4]; }
}

// 1.52: ONE rule for the octave of a tune, live and in playback (before, live kept your notes where you played them and
// playback moved the whole line to the middle of the instrument: a clarinet sounded an octave or two higher while you
// recorded than afterwards). The instrument moves by whole octaves only if the keyboard's tune register doesn't suit it
// (its comfortable range first, then its whole range); then the idea's octave, stepping back towards 0 where a note
// wouldn't fit; then a note past the top or bottom folds in by an octave
static int fitShift(int ref, int p) {
    const auto& d = part(p);
    int best = 0, bestCost = 1 << 20;
    for (int k = -4; k <= 4; ++k) {
        const int x = ref + 12 * k;
        if (x < d.low || x > d.high) continue;
        const int cost = std::abs(k) * 10 + (x < d.comfortLow || x > d.comfortHigh ? 25 : 0);
        if (cost < bestCost) { bestCost = cost; best = k; }
    }
    return best * 12;
}
// 1.59: a second voice's octave: where it is, a 6th under the tune as the tune sounds, unless the instrument can't play it
// there (then the nearest octave it can). Before, it was placed from the keyboard's tune, not from the instrument playing
// it: under a cello lead, the clarinet "a 6th below" sounded a 3rd above, and it jumped octaves it didn't need
static int keepFit(int x, int p) {
    const auto& d = part(p);
    int best = 0, bestCost = 1 << 20;
    for (int k = -4; k <= 4; ++k) {
        const int y = x + 12 * k;
        if (y < d.low || y > d.high) continue;
        const int cost = std::abs(k) * 30 + (y < d.comfortLow || y > d.comfortHigh ? 25 : 0);
        if (cost < bestCost) { bestCost = cost; best = k; }
    }
    return best * 12;
}
static int tuneShiftOf(const std::array<CellInfo, kParts>& cells, int ref) {   // the tune's instrument and its octave move (-1000: no tune here)
    for (int q = 0; q < kParts; ++q) if (cells[(size_t) q].role == Role::Melody && !isPiano(q) && !isDrum(q)) return fitShift(ref, q) + 12 * cells[(size_t) q].octave;
    return -1000;
}
static int secondVoiceShift(int voiceRef, int leadShift, int p, int octave) {
    return leadShift + 12 * octave + keepFit(voiceRef + leadShift + 12 * octave, p);
}
static int placeTuneNote(int pitch, int base, int octave, int p) {
    const auto& d = part(p);
    int oc = octave; int q = pitch + base;
    while (oc != 0 && (q + 12 * oc > d.high || q + 12 * oc < d.low)) oc += oc > 0 ? -1 : 1;
    q += 12 * oc;
    while (q > d.high && q - 12 >= d.low) q -= 12;
    while (q < d.low && q + 12 <= d.high) q += 12;
    return q;
}

static void genMelody(Gen& g, int shift) {
    g.sketchTimed = true;   // your notes' timing (never moved)
    const bool sustain = g.c.figure == Figure::Sustain || g.c.figure == Figure::Swell || g.c.figure == Figure::Tremolo;
    for (size_t i = 0; i < g.melody.size(); ++i) {
        const auto& n = g.melody[i];
        if (g.outside(n.start)) continue;
        double len = n.len;
        if (sustain && i + 1 < g.melody.size()) len = std::max(len, g.melody[i + 1].start - n.start);
        const int pitch = placeTuneNote(n.pitch, shift, g.c.octave, g.p);   // 1.52: the same as live
        const size_t before = g.out.size();
        g.add(n.start, len, pitch, velFor(g.c.level) + (strongBeat(n.start, g.s) > 0.9 ? 6 : 0) + (n.vel - 90) / 4);
        if (g.out.size() > before) g.out.back().srcVel = n.vel;   // legato libraries choose the transition from this
    }
}

// a line you wrote yourself (second voice or counter-line), in the octave that suits the part
static bool genOwnLine(Gen& g, LineRole r) {
    g.sketchTimed = true;   // your notes' timing (never moved)
    const auto mine = linesOf(g.s, r);
    bool any = false;
    for (auto& n : mine) if (!g.outside(n.start)) { any = true; break; }
    if (!any) return false;
    const int shift = fitShift(g.melodyRef, g.p);   // 1.52: as live plays it
    for (auto& n : mine) {
        if (g.outside(n.start)) continue;
        const size_t before = g.out.size();
        g.add(n.start, n.len, placeTuneNote(n.pitch, shift, g.c.octave, g.p), velFor(g.c.level) + (n.vel - 90) / 4);
        if (g.out.size() > before) g.out.back().srcVel = n.vel;
    }
    return true;
}

// the second voice: the melody moved by an interval (2nds, 3rds, 4ths, 5ths, 6ths, 10ths), above
// or below, in the key; on the strong beats it can lean to the nearest chord tone. 24 variations.
struct SecondVoiceKind { int steps; int dir; bool chordTones; bool alternate; bool smart = false; };
static const SecondVoiceKind kSecond[kVariations] = {
    {2, -1, true, false, true},                                                                   // SMART: mostly 3rds, 6ths when needed, a 4th or 5th now and then
    {2, -1, true, false}, {5, -1, true, false}, {2, 1, true, false}, {5, 1, true, false},      // 3rd below, 6th below, 3rd above, 6th above
    {2, -1, false, false}, {3, -1, true, false}, {4, -1, true, false}, {1, 1, false, false},   // strict 3rds, 4th below, 5th below, 2nd above
    {1, -1, false, false}, {3, 1, true, false}, {9, -1, true, false}, {2, -1, true, true},     // 2nd below, 4th above, 10th below, 3rd/6th below
    {2, 1, false, false}, {5, -1, false, false}, {4, 1, true, false}, {9, 1, true, false},     // strict 3rd above, strict 6th below, 5th above, 10th above
    {3, -1, false, false}, {2, 1, true, true}, {1, -1, true, false}, {5, 1, false, false},     // strict 4th below, 3rd/6th above, 2nd below on chord tones, strict 6th above
    {4, -1, false, false}, {6, -1, true, false}, {1, 1, true, false}};                          // strict 5th below, 7th below, 2nd above on chord tones
std::string secondVoiceName(int v) {
    const SecondVoiceKind& k = kSecond[(size_t) (std::clamp(v, 1, kVariations) - 1)];
    if (k.smart) return "smart: mostly 3rds below, 6ths or a 4th when it sounds better, always on the chord";
    static const char* iv[] = {"unison", "a 2nd", "a 3rd", "a 4th", "a 5th", "a 6th", "a 7th", "an octave", "a 9th", "a 10th", "an 11th", "a 12th"};
    std::string s = std::string(iv[std::clamp(k.steps, 0, 11)]) + (k.dir < 0 ? " below" : " above");
    if (k.alternate) s = k.dir < 0 ? "3rds and 6ths below" : "3rds and 6ths above";
    return s + (k.chordTones ? ", on the chord" : ", strict");
}
static int moveInScale(const std::vector<int>& sc, int pitch, int steps) {
    if (sc.empty()) return pitch + steps * 2;
    // the nearest scale degree at or below the note, then step through the scale
    int p = pitch; for (int k = 0; k < 12 && std::find(sc.begin(), sc.end(), ((p % 12) + 12) % 12) == sc.end(); ++k) --p;
    const int dir = steps >= 0 ? 1 : -1;
    for (int k = 0; k < std::abs(steps); ++k) { do { p += dir; } while (std::find(sc.begin(), sc.end(), ((p % 12) + 12) % 12) == sc.end()); }
    return p;
}
int smartSecondVoice(int lead, const std::vector<int>& chordPcs, const std::vector<int>& scale, int prev, bool strong, int bassPc) {
    auto in = [] (const std::vector<int>& v, int p) { return std::find(v.begin(), v.end(), ((p % 12) + 12) % 12) != v.end(); };
    int best = lead - 4; double bestScore = 1e9;
    for (int q = lead - 10; q <= lead - 3; ++q) {
        const bool inScale = scale.empty() || in(scale, q), chord = !chordPcs.empty() && in(chordPcs, q);
        if (!inScale && !chord) continue;
        const int iv = lead - q;
        double score = iv == 3 || iv == 4 ? 0.0 : iv == 8 || iv == 9 ? 1.2 : iv == 5 ? 2.2 : iv == 7 ? 2.6 : 6.0;   // 3rds, then 6ths, then a 4th or 5th
        if (strong && !chord) score += 8;          // on the strong beats and long notes: a note of the chord
        if (!strong && !chord) score += 0.8;
        if (((q - lead) % 12 + 12) % 12 == 0) score += 10;   // never the melody's note
        if (bassPc >= 0 && ((q % 12) + 12) % 12 == bassPc && strong) score += 1.5;   // rather not double the bass
        if (prev >= 0) score += 0.12 * std::abs(q - prev);   // move smoothly
        if (score < bestScore) { bestScore = score; best = q; }
    }
    return best;
}
// 1.84.5: the octave a whole line moves by to sit in the instrument's range (then only the notes still outside fold), so a
// second voice never jumps an octave in the middle of a phrase
static int lineOctave(const std::vector<SNote>& v, int shift, const PartDef& d) {
    int best = 0, bestIn = -1;
    for (int e : {0, -12, 12}) { int in = 0; for (auto& n : v) { const int q = n.pitch + shift + e; if (q >= d.low && q <= d.high) ++in; } if (in > bestIn) { bestIn = in; best = e; } }
    return best;
}
static void genSecondVoice(Gen& g) {
    g.sketchTimed = true;   // your notes' timing (never moved)
    if (genOwnLine(g, LineRole::SecondVoice)) return;
    const SecondVoiceKind& k = kSecond[(size_t) (g.var() - 1)];
    const auto& d = part(g.p);
    if (k.smart) {
        std::vector<SNote> moved; int prev = -1;
        for (auto& n : g.melody) {
            if (g.outside(n.start)) continue;
            const ChordSpan* ch = g.s.chordAt(n.start);
            std::vector<int> pcs; int bassPc = -1;
            if (ch) { pcs = orch::chordPcs(ch->chord); bassPc = ch->chord.bass >= 0 ? ch->chord.bass : ch->chord.root; }
            const bool strong = strongBeatNear(n.start, g.s) > 0.4 || n.len >= 0.9;
            SNote x = n; x.pitch = smartSecondVoice(n.pitch, pcs, voiceScale(g.s, g.s.barAt(n.start + 1e-6)), prev, strong, bassPc);
            prev = x.pitch;
            moved.push_back(x);
        }
        const int vref = moveInScale(voiceScale(g.s, 0), g.melodyRef, k.dir * k.steps);
        const int shift = g.leadShift > -1000 ? secondVoiceShift(vref, g.leadShift, g.p, g.c.octave) : fitShift(vref + 12 * g.c.octave, g.p) + 12 * g.c.octave;   // 1.59: from the tune as it sounds (as live)
        for (auto& n : moved) { int q = n.pitch + shift + lineOctave(moved, shift, d); while (q > d.high && q - 12 >= d.low) q -= 12; while (q < d.low && q + 12 <= d.high) q += 12; g.add(n.start, n.len, q, velFor(g.c.level) - 2 + (n.vel - 90) / 4); }
        return;
    }
    // which octave: where the melody's harmony line sits best on this instrument
    std::vector<SNote> moved;
    for (size_t i = 0; i < g.melody.size(); ++i) {
        const auto& n = g.melody[i];
        if (g.outside(n.start)) continue;
        const int bar = g.s.barAt(n.start + 1e-6);
        const auto sc = voiceScale(g.s, bar);
        int steps = k.steps;
        if (k.alternate && (g.block(n.start) % 2 == 1)) steps = steps == 2 ? 5 : 2;   // 3rds, then 6ths, by phrase
        int p = moveInScale(sc, n.pitch, k.dir * steps);
        if (k.chordTones && strongBeatNear(n.start, g.s) > 0.4) {
            if (const ChordSpan* ch = g.s.chordAt(n.start)) {
                const auto pcs = orch::chordPcs(ch->chord);
                int best = p, bd = 99;
                for (int q = p - 2; q <= p + 2; ++q) if (std::find(pcs.begin(), pcs.end(), ((q % 12) + 12) % 12) != pcs.end() && std::abs(q - p) < bd && q != n.pitch) { bd = std::abs(q - p); best = q; }
                p = best;
            }
        }
        SNote x = n; x.pitch = p; moved.push_back(x);
    }
    if (moved.empty()) return;
    // the same octave move this instrument would give the melody, so the voice keeps its side of the tune
    const int vref = moveInScale(voiceScale(g.s, 0), g.melodyRef, k.dir * k.steps);
    const int shift = g.leadShift > -1000 ? secondVoiceShift(vref, g.leadShift, g.p, g.c.octave) : fitShift(vref + 12 * g.c.octave, g.p) + 12 * g.c.octave;   // 1.59: from the tune as it sounds (as live)
    for (auto& n : moved) { int q = n.pitch + shift + lineOctave(moved, shift, d); while (q > d.high && q - 12 >= d.low) q -= 12; while (q < d.low && q + 12 <= d.high) q += 12; g.add(n.start, n.len, q, velFor(g.c.level) - 2 + (n.vel - 90) / 4); }
}

static void genCounter(Gen& g) {
    if (genOwnLine(g, LineRole::Counter)) return;
    // 1.72.7 (your report of 12:50): an answer needs a tune: where there's none (you recorded only chords), it rests.
    // Before, the whole song was one long gap and Violin I held a D in every bar
    auto tuneNear = [&] (double a, double b) { for (auto& m : g.melody) if (m.start < b && m.start + m.len > a) return true; return false; };
    if (!tuneNear(g.t0, g.t1)) return;
    int prev = -1; int dir = 1;
    for (auto& ch : g.s.chords) {
        if (ch.end <= g.t0 || ch.start >= g.t1 || !ch.chord.valid()) continue;
        if (!tuneNear(ch.start - 4.0, ch.end + 1.0)) continue;   // far from any tune: no answer
        const auto pcs = orch::chordPcs(ch.chord);
        for (double t = std::max(ch.start, g.t0); t < std::min(ch.end, g.t1) - 1e-6; t += 1.0) {
            // answer where the melody holds or rests; when it moves on the beat, hold under it
            bool melodyHere = false; int melodyPitch = -1, melodyDir = 0;
            for (size_t i = 0; i < g.melody.size(); ++i) {
                const auto& m = g.melody[i];
                if (std::abs(m.start - t) < 0.06) { melodyHere = true; melodyPitch = m.pitch; if (i > 0) melodyDir = m.pitch > g.melody[i - 1].pitch ? 1 : m.pitch < g.melody[i - 1].pitch ? -1 : 0; }
            }
            const bool strong = strongBeat(t, g.s) > 0.4;
            if (melodyHere && !strong) continue;
            const auto& d = part(g.p);
            const int target = prev < 0 ? (d.comfortLow + d.comfortHigh) / 2 : prev + dir * 2;
            int best = -1, bestD = 99;
            for (int pc : pcs) {
                const int c = nearestPc(pc, target, g.p);
                if (melodyPitch >= 0 && std::abs(c - melodyPitch) % 12 == 0) continue;   // no octaves with the tune
                const int dd = std::abs(c - target);
                if (dd < bestD) { bestD = dd; best = c; }
            }
            if (best < 0) continue;
            if (melodyDir != 0) dir = -melodyDir;   // contrary motion
            else if (best >= d.comfortHigh - 2) dir = -1; else if (best <= d.comfortLow + 2) dir = 1;
            const double len = melodyHere ? 2.0 : 1.0;
            g.add(t, len * 0.98, best, velFor(g.c.level) - 4);
            prev = best;
            if (melodyHere) t += 1.0;
        }
    }
}

// a countermelody: a tune of its own against yours. It moves where the tune holds or rests and holds
// where the tune moves; it goes against the tune's direction; it lands on chord tones on the strong
// beats, steps through the key in between, stays on its own side of the tune (no unisons, no octaves,
// no parallel 5ths or octaves) and ends the section on a chord tone.
static void genCountermelody(Gen& g) {
    if (genOwnLine(g, LineRole::Counter)) return;
    const auto& d = part(g.p);
    std::vector<SNote> mel;
    for (auto& n : g.melody) if (n.start + n.len > g.t0 + 1e-6 && n.start < g.t1 - 1e-6) mel.push_back(n);
    if (mel.empty()) { genCounter(g); return; }
    std::vector<int> mp; for (auto& n : mel) mp.push_back(n.pitch);
    std::sort(mp.begin(), mp.end());
    const int melMid = mp[mp.size() / 2];
    const int centre = (d.comfortLow + d.comfortHigh) / 2 + g.c.octave * 12 + g.c.regSemis;   // 1.59: the Register knob
    const int side = centre <= melMid ? -1 : 1;   // below the tune (violas, cellos, horns) or above it
    auto melAt = [&] (double t) { int best = -1; for (auto& n : mel) if (n.start <= t + 1e-3 && n.start + n.len > t + 1e-3) best = n.pitch; return best; };
    auto onsets = [&] (double a, double z) { int k = 0; for (auto& n : mel) if (n.start >= a - 1e-3 && n.start < z - 1e-3) ++k; return k; };
    int prev = -1, prevMel = -1; size_t last = (size_t) -1;
    const int vel = velFor(g.c.level) - 4;
    for (double t = g.t0; t < g.t1 - 1e-6;) {
        const int bar = g.s.barAt(t + 1e-6);
        const double bl = g.s.beatLen(bar);
        const int on = onsets(t, t + bl);
        const int here = melAt(t);
        bool moves = on >= 2 || (on == 1 && here >= 0 && [&] { for (auto& n : mel) if (std::abs(n.start - t) < 1e-3) return n.len < bl - 1e-3; return false; }());
        const bool strong = strongBeat(t, g.s) > 0.4;
        std::vector<std::pair<double, double>> hits;
        if (g.cmGaps && moves && !strong && last != (size_t) -1 && last < g.out.size() && g.out[last].start + g.out[last].len >= t - 1e-3) {
            g.out[last].len = std::min(g.t1, t + bl) - g.out[last].start;   // the tune is busy: hold under it
            t += bl; continue;
        }
        if (!g.cmGaps || !moves) {
            if (g.cmBusy >= 0.7f) { hits = {{t, bl / 2}, {t + bl / 2, bl / 4}, {t + bl * 0.75, bl / 4}}; }
            else if (g.cmBusy >= 0.35f) hits = {{t, bl / 2}, {t + bl / 2, bl / 2}};
            else hits = {{t, bl}};
        } else hits = {{t, bl * (g.cmBusy < 0.35f ? 2.0 : 1.0)}};
        for (auto [ht, hl] : hits) {
            if (ht >= g.t1 - 1e-6) break;
            hl = std::min(hl, g.t1 - ht);
            const ChordSpan* ch = g.s.chordAt(ht + 1e-3);
            const auto pcs = ch && ch->chord.valid() ? orch::chordPcs(ch->chord) : std::vector<int> {};
            const auto sc = scaleOf(g.s, g.s.barAt(ht + 1e-6));
            const int m = melAt(ht);
            const int melDir = m >= 0 && prevMel >= 0 ? (m > prevMel ? 1 : m < prevMel ? -1 : 0) : 0;
            const bool hitStrong = strongBeat(ht, g.s) > 0.4 || std::abs(ht - std::round(ht)) < 1e-3;
            const bool lastOne = ht + hl >= g.t1 - 1e-3;
            int best = -1; double bestScore = 1e18;
            const int lo = std::max(d.low, d.comfortLow - 2), hi = std::min(d.high, d.comfortHigh + 2);
            for (int q = lo; q <= hi; ++q) {
                const bool inChord = !pcs.empty() && std::find(pcs.begin(), pcs.end(), q % 12) != pcs.end();
                const bool inKey = std::find(sc.begin(), sc.end(), q % 12) != sc.end();
                if (!inChord && !inKey) continue;
                double sc2 = inChord ? 0.0 : (hitStrong || lastOne ? 7.0 : 1.2);
                if (prev >= 0) {
                    const int mv = q - prev, am = std::abs(mv);
                    sc2 += am == 0 ? 2.2 : am <= 2 ? 0.0 : am <= 4 ? 0.8 : am <= 7 ? 2.0 : 6.0;
                    if (g.cmContrary && melDir != 0 && mv != 0) sc2 += (mv > 0) == (melDir > 0) ? 3.0 : -0.8;
                    if (m >= 0 && prevMel >= 0) {   // no parallel 5ths or octaves with the tune
                        const int i0 = ((prevMel - prev) % 12 + 12) % 12, i1 = ((m - q) % 12 + 12) % 12;
                        if (i0 == i1 && (i1 == 0 || i1 == 7) && mv != 0) sc2 += 6;
                    }
                } else sc2 += std::abs(q - centre) * 0.15;
                if (m >= 0) {
                    if (side < 0 && q > m - 3) sc2 += 9;
                    if (side > 0 && q < m + 3) sc2 += 9;
                    if (((q - m) % 12 + 12) % 12 == 0) sc2 += 6;
                }
                sc2 += std::abs(q - centre) * 0.04;
                if (sc2 < bestScore) { bestScore = sc2; best = q; }
            }
            if (best < 0) continue;
            if (last != (size_t) -1 && last < g.out.size() && g.out[last].pitch == best && std::abs(g.out[last].start + g.out[last].len - ht) < 0.05) {
                g.out[last].len = ht + hl - g.out[last].start;   // the same note again: tie it
            } else {
                const size_t before = g.out.size();
                g.add(ht, hl * 0.97, best, vel + (hitStrong ? 4 : 0));
                if (g.out.size() > before) last = g.out.size() - 1;
            }
            prev = best; if (m >= 0) prevMel = m;
        }
        t += bl;
    }
}

// your chord line's rhythm in [a, b): each attack (notes starting together), its length and velocity
struct Hit3 { double t, len; int vel; };
static std::vector<Hit3> yourAttacks(const Song& s, double a, double b) {
    std::vector<Hit3> v;
    for (auto& l : s.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Pad))
        for (auto& n : l.notes) if (n.start >= a - 1e-6 && n.start < b - 1e-6) {
            bool merged = false;
            for (auto& h : v) if (std::abs(h.t - n.start) < 0.03) { h.len = std::max(h.len, n.len); h.vel = std::max(h.vel, n.vel); merged = true; break; }
            if (!merged) v.push_back({n.start, n.len, n.vel});
        }
    std::sort(v.begin(), v.end(), [] (const Hit3& x, const Hit3& y) { return x.t < y.t; });
    return v;
}
// does your chord line move in short notes in these bars (staccato, pizzicato, a rhythm)?
static bool rhythmicChords(const Song& s, double a, double b) {
    const auto v = yourAttacks(s, a, b);
    if (v.size() < 4) return false;
    std::vector<double> lens; for (auto& h : v) lens.push_back(h.len);
    std::nth_element(lens.begin(), lens.begin() + (long) lens.size() / 2, lens.end());
    const double bars = std::max(1.0, (b - a) / std::max(1.0, s.barLen(s.barAt(a + 1e-6))));
    return lens[lens.size() / 2] <= 0.6 && (double) v.size() / bars >= 2.0;
}

// 1.69.3: a chord you hold across bars is one chord: the song reads it bar by bar, so a held part played it again at every
// barline (your report of 19:59: Strings held chords over G/D). Where the run goes on (the same chord, no new attack of
// yours) the notes already written are tied on instead
static bool tieHeld(Gen& g, const ChordSpan& ch, double a, double b, const std::vector<int>& pitches) {
    if (a <= g.t0 + 1e-6 || runStart(g.s, ch) >= ch.start - 1e-6) return false;
    bool any = false;
    for (auto& n : g.out)
        if (std::abs(n.start + n.len - a) < 0.08 && std::find(pitches.begin(), pitches.end(), n.pitch) != pitches.end()) { n.len = (b - n.start) - 0.02; any = true; }
    return any;
}
// 1.69.11: As is with Divisi: your chord keys (and bass keys) exactly as you played them, on your attacks
static bool genYourKeys(Gen& g, bool low) {
    const int lim = g.c.asIsVoices; if (lim <= 0) return false;
    const auto& d = part(g.p);
    struct K { double t, len; int vel; std::vector<int> ps; };
    std::vector<K> ks;
    for (auto& l : g.s.lines) {
        if (!l.on || !(l.role == LineRole::Harmony || l.role == LineRole::Bass || l.role == LineRole::Pad)) continue;
        for (auto& n : l.notes) {
            if (g.outside(n.start)) continue;
            K* hit = nullptr; for (auto& k : ks) if (std::abs(k.t - n.start) < 0.03) { hit = &k; break; }
            if (!hit) { ks.push_back({n.start, n.len, n.vel, {}}); hit = &ks.back(); }
            hit->len = std::max(hit->len, n.len); hit->ps.push_back(foldInto(n.pitch + 12 * g.c.octave, d.low, d.high));
        }
    }
    if (ks.empty()) return false;
    const int vel = velFor(g.c.level);
    for (auto& k : ks) for (int q : keepVoices(k.ps, lim, low)) if (q >= d.low && q <= d.high) g.add(k.t, k.len, q, std::clamp((vel + k.vel) / 2, 1, 127));
    return true;
}
static void genChordFigure(Gen& g, int index, int count, bool pad) {
    const auto& d = part(g.p);
    const bool chordsHere = d.chords || g.c.fullChords;   // 1.2: a library that divides gets whole chords
    const int centre = (d.comfortLow + d.comfortHigh) / 2 + g.c.octave * 12 + g.c.regSemis;   // 1.59: the Register knob
    const double step = rateBeats(g.c.rate);
    const int vel = velFor(g.c.level);
    // 1.59: the register follows your hands, as live: the same chord played an octave higher lifts the voicing an octave
    // (the mean of your chord notes against F4, as live reckons it). Before, only live did: the playback of what you played
    // low sat an octave higher than what you heard
    auto centreAt = [&] (double t) {
        double sum = 0; int n = 0;
        for (auto& l : g.s.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Pad)) for (auto& x : l.notes) if (x.start <= t + 0.05 && x.start + x.len > t + 0.05) { sum += x.pitch; ++n; }
        if (n == 0) return centre;
        const int rs = handsZone(sum / n, g.handsRs);
        // 1.60: your hands moved to another octave: the parts start from the new register (voice leading goes on within one)
        if (g.handsRs != 99 && rs != g.handsRs) g.lastPitch = -1;
        g.handsRs = rs;
        const int c2 = centre + 12 * rs;
        if (c2 >= d.low + 2 && c2 <= d.high - 5) return c2;
        // 1.62: your hands (and the Register knob) as far as the instrument goes. Before, a part that couldn't go the whole
        // octave stayed where it was: playing lower, some instruments didn't follow, and low hands with Register down
        // sounded as Register in the middle
        return d.high - 5 > d.low + 2 ? std::clamp(c2, d.low + 2, d.high - 5) : centre;
    };
    if (g.c.yourRhythm && genYourKeys(g, false)) return;   // 1.69.11
    if (g.c.yourRhythm) {   // your rhythm, the idea's voicing: each part takes its chord tones on your attacks
        const auto hits = yourAttacks(g.s, g.t0, g.t1);
        for (auto& h : hits) {
            // 1.63: a chord you hold over several bars sounds all the way: where the song's chord changes under it (your
            // corrected chord, a reharmonization) the parts move to the new chord; where it's the same chord they keep
            // holding. Before, the notes stopped where the first chord ended: the second bar of a held chord was silent
            const int v = std::clamp((vel + h.vel) / 2, 1, 127);
            const double end = h.t + h.len;
            double t = h.t; std::vector<int> prevPcs; size_t from = 0, to = 0;
            while (t < end - 0.05) {
                const ChordSpan* ch = g.s.chordAt(t + 1e-4);
                if (!ch || !ch->chord.valid()) break;
                const double segEnd = std::min(end, std::max(t + 0.05, ch->end));
                auto pcs = orch::chordPcs(ch->chord); std::sort(pcs.begin(), pcs.end());
                if (pcs == prevPcs && to > from) { for (size_t i = from; i < to && i < g.out.size(); ++i) g.out[i].len = std::max(g.out[i].len, segEnd - g.out[i].start); }
                else {
                    std::vector<int> tones; const int centre = centreAt(t);
                    if (chordsHere) tones = g.ladder(*ch, centre - 7, 4);
                    else {
                        tones.push_back(g.harmonyTone(*ch, index, count, centre));
                        if (pad) { const int t2 = g.harmonyTone(*ch, index + 1, count, tones[0] + 4); if (t2 != tones[0]) tones.push_back(t2); }
                    }
                    from = g.out.size();
                    for (int q : tones) g.add(t, std::max(0.05, segEnd - t), q, t == h.t ? v : std::max(1, v - 8));
                    to = g.out.size();
                    prevPcs = pcs;
                }
                t = segEnd;
            }
        }
        return;
    }
    for (size_t ci = 0; ci < g.s.chords.size(); ++ci) {
        const auto& ch = g.s.chords[ci];
        if (ch.end <= g.t0 || ch.start >= g.t1 || !ch.chord.valid()) continue;
        const double a = std::max(ch.start, g.t0), b = std::min(ch.end, g.t1);
        std::vector<int> tones; const int centre = centreAt(a);
        if (chordsHere && (g.c.figure == Figure::Sustain || g.c.figure == Figure::Pulse || g.c.figure == Figure::Swell || g.c.figure == Figure::Hits)) {
            tones = g.ladder(ch, centre - 7, 4);
        } else {
            const int t1 = g.harmonyTone(ch, index + (g.var() - 1) / 6, count, centre);
            g.lastPitch = t1;
            tones.push_back(t1);
            if (pad) {   // a pad holds two chord tones (a section like "horns a4")
                const int t2 = g.harmonyTone(ch, index + 1, count, t1 + 4);
                int q = t2 > t1 ? t2 : t2 + 12 <= d.high ? t2 + 12 : t2;
                // 1.69.4: the bass winds' low pad: not two notes a second apart down there (B1 and C2 growl as one): the
                // upper one an octave higher (a ninth), where it reaches (only theirs: every other pad sounds as before)
                if ((g.p == BCl || g.p == Cbn) && q != t1 && std::abs(q - t1) <= 2 && q + 12 <= d.high) q += 12;
                if (t2 != t1) tones.push_back(q);
            }
        }
        std::sort(tones.begin(), tones.end());
        tones.erase(std::unique(tones.begin(), tones.end()), tones.end());
        auto all = [&] (double st, double len, int v) { for (int t : tones) g.add(st, len, t, v); };
        switch (g.c.figure) {
            case Figure::Pulse: case Figure::March: case Figure::PizzWalk: {
                if (const WorldRhythm* w = g.c.figure == Figure::Pulse ? worldRhythm(g.c.world) : nullptr) {   // a world rhythm, from the bar
                    for (double t = a; t < b - 1e-6; t += step) {
                        const int bar = g.s.barAt(t + 1e-6);
                        const int k = (int) std::lround((t - g.s.barStart(bar)) / step) % w->steps;
                        if (!((w->hits >> k) & 1u)) continue;
                        all(t, step * 0.8, vel + (((w->accents >> k) & 1u) ? 12 : -4));
                    }
                    break;
                }
                const int v = g.var() - 1;
                int k = (int) std::lround((a - g.s.barStart(g.s.barAt(a + 1e-6))) / step);
                for (double t = a; t < b - 1e-6; t += step, ++k) {
                    const int shape = blockShape(g.block(t));
                    const int pos = (k + (shape == 2 ? 1 : 0)) % 4;
                    const bool blockStart = shape == 2 && std::abs(t - g.s.barStart(g.s.barAt(t + 1e-6))) < 1e-6 && g.block(t - 0.01) != g.block(t);   // 1.75.1 (as the bass)
                    if (v > 0 && !kMask[v % 8][pos] && !blockStart) continue;
                    const int acc = v / 8;   // where the accent falls: the strong beats, each group's start, or off the beat
                    const bool accent = acc == 0 ? strongBeat(t, g.s) >= 0.5 : acc == 1 ? pos == 0 : pos == 2;
                    all(t, step * 0.85, vel + (accent ? 8 : -4) + (shape == 3 && pos == 3 ? 6 : 0));
                }
                break;
            }
            case Figure::Ostinato: {
                const auto l = g.ladder(ch, tones.front() - 5, 4);
                static const int pat[8] = {0, 2, 1, 2, 0, 3, 1, 2};
                int k = 0;
                const WorldRhythm* w = worldRhythm(g.c.world);
                for (double t = a; t < b - 1e-6; t += step, ++k) {
                    bool accentW = false;
                    if (w) {   // a world rhythm: the pattern moves on its steps only
                        const int kb = (int) std::lround((t - g.s.barStart(g.s.barAt(t + 1e-6))) / step) % w->steps;
                        if (!((w->hits >> kb) & 1u)) { --k; continue; }
                        accentW = (w->accents >> kb) & 1u;
                    }
                    const int shape = blockShape(g.block(t));
                    const int kk = k + (shape == 2 ? 2 : 0);
                    int ix = g.var() == 1 ? pat[kk % 8] : kContour[g.var() - 1][kk % 8];
                    if (shape == 3) ix = 7 - ix;
                    const int pitch = l.empty() ? tones.front() : l[(size_t) (((ix % (int) l.size()) + (int) l.size()) % (int) l.size())];
                    const bool onBeat = w ? accentW : std::abs(t - std::round(t)) < 1e-3;
                    g.add(t, step * 0.8, pitch, vel + (onBeat ? 10 : -6));
                }
                break;
            }
            case Figure::ArpUp: case Figure::ArpDown: case Figure::ArpUpDown: case Figure::Broken: case Figure::Alberti: case Figure::ArpDownUp: case Figure::ArpThirds: case Figure::ArpFourths: case Figure::ArpRandom: case Figure::ArpPedal: case Figure::ArpInOut: case Figure::ScaleWave: case Figure::Turns: case Figure::Cascade: case Figure::Sighs:  {
                const int span = chordsHere ? 8 : 5;
                const int from = std::max(d.low, (chordsHere ? centre - 12 : tones.front() - 5));
                std::vector<int> l = g.ladder(ch, from, span);
                const std::vector<int> yours = yourPcsIn(g.s, ch);   // 1.69.1: the notes you play, colours too: the arpeggio uses exactly them
                if (!yours.empty()) {
                    std::vector<int> yl; for (int k = from; (int) yl.size() < span && k <= d.high; ++k) if (std::find(yours.begin(), yours.end(), ((k % 12) + 12) % 12) != yours.end()) yl.push_back(k);
                    if (yl.size() >= 3) l = yl;
                }
                if (isScaleArp(g.c.figure) && !l.empty()) {   // 1.4.3: in 3rds / 4ths: up the scale from the chord's note
                    const auto sc = scaleOf(g.s, ch.bar); std::vector<int> sl;
                    for (int q = l.front(); (int) sl.size() < span + 3 && q <= d.high; ++q) { const int pc = ((q % 12) + 12) % 12; if (std::find(sc.begin(), sc.end(), pc) != sc.end() || std::find(yours.begin(), yours.end(), pc) != yours.end()) sl.push_back(q); }   // 1.69.1: with your colours
                    if (sl.size() >= 4) l = sl;
                }
                if (g.ladderOut != nullptr && g.ladderOut->empty()) *g.ladderOut = l;   // 1.67
                if (l.empty()) break;
                const int n = (int) l.size();
                int k = (int) std::lround((a - runStart(g.s, ch)) / step);   // 1.69.1: from where the held chord started
                const WorldRhythm* wr = g.c.world >= 41 ? worldRhythm(g.c.world) : nullptr;   // 1.71: an arpeggio on a 1.71 rhythm with rests (only the new ideas ask)
                for (double t = a; t < b - 1e-6; t += step, ++k) {
                    int idx = 0;
                    int wAcc = 0;
                    if (wr) {   // the step counts on through the rests (as live), so the arpeggio carries on where it plays
                        const int kb = (int) std::lround((t - g.s.barStart(g.s.barAt(t + 1e-6))) / step) % wr->steps;
                        if (!((wr->hits >> kb) & 1u)) continue;
                        wAcc = ((wr->accents >> kb) & 1u) ? 8 : -2;
                    }
                    const int shape = blockShape(g.block(t));
                    if (movesInKey(g.c.figure) && batuta::moveVariation(g.c.moveShape, g.var()) > 1) {   // 1.69.1: the movement's own shapes (the idea's, moved on by the variation; live plays the same)
                        idx = batuta::moveIndex(arpKindOf(g.c.figure), batuta::moveVariation(g.c.moveShape, g.var()), k, n);
                        const bool onBeat2 = std::abs(t - std::round(t)) < 1e-3;
                        g.add(t, step * (chordsHere ? 1.6 : 0.95), l[(size_t) idx], vel + (onBeat2 ? 6 : -4) + wAcc);
                        continue;
                    }
                    if (g.var() > 1) {   // a numbered variation: its own contour through the chord
                        int ix = kContour[g.var() - 1][(k + (shape == 2 ? 2 : 0)) % 8];
                        if (g.c.figure == Figure::ArpDown) ix = 7 - ix;
                        if (shape == 3) ix = 7 - ix;
                        idx = ix % n;
                        const bool onBeat2 = std::abs(t - std::round(t)) < 1e-3;
                        g.add(t, step * (chordsHere ? 1.6 : 0.95), l[(size_t) idx], vel + (onBeat2 ? 6 : -4) + wAcc);
                        continue;
                    }
                    switch (g.c.figure) {
                        case Figure::ArpUp: idx = k % n; break;
                        case Figure::ArpDown: idx = n - 1 - k % n; break;
                        case Figure::ArpUpDown: { const int per = std::max(1, 2 * n - 2); const int m = k % per; idx = m < n ? m : per - m; break; }
                        case Figure::ArpDownUp: case Figure::ArpThirds: case Figure::ArpFourths: case Figure::ArpRandom: case Figure::ArpPedal: case Figure::ArpInOut: case Figure::ScaleWave: case Figure::Turns: case Figure::Cascade: case Figure::Sighs:  idx = batuta::arpIndex(arpKindOf(g.c.figure), k + (long) (ch.bar * 131) * (g.c.figure == Figure::ArpRandom), n); break;
                        case Figure::Broken: { static const int br[4] = {0, 2, 1, 3}; idx = br[k % 4] % n; break; }
                        default: { static const int al[4] = {0, 2, 1, 2}; idx = al[k % 4] % n; break; }
                    }
                    const bool onBeat = std::abs(t - std::round(t)) < 1e-3;
                    g.add(t, step * (chordsHere ? 1.6 : 0.95), l[(size_t) idx], vel + (onBeat ? 6 : -4) + wAcc);
                }
                break;
            }
            case Figure::Waltz: {
                const double beat = g.s.beatLen(ch.bar);
                const int v = g.var() - 1;
                for (double t = a; t < b - 1e-6; t += beat) {
                    if (strongBeat(t, g.s) >= 0.9) continue;
                    all(t, beat * (v % 3 == 2 ? 0.35 : 0.6), vel - 4);
                    if (v % 4 == 1) all(t + beat / 2, beat * 0.3, vel - 10);                 // with the "and"
                    if (v % 4 == 3 && tones.size() > 1) g.add(t + beat / 2, beat * 0.3, tones.back(), vel - 10);
                }
                break;
            }
            case Figure::Hits: {
                const double every = g.c.rate == Rate::Auto ? 4.0 : rateBeats(g.c.rate);
                if (g.c.rateMine && g.c.rate != Rate::Auto) {   // 1.84.2: the speed you chose in its card: a hit on every step (1/2 to 1/32, triplets too)
                    const double step = rateBeats(g.c.rate);
                    for (double t = a; t < b - 1e-6; t += step) all(t, std::min(0.45, step * 0.9), vel + (strongBeat(t, g.s) > 0.9 ? 10 : std::fmod(t - a + 1e-6, 1.0) < 2e-6 ? 4 : 0));
                    break;
                }
                if (g.var() > 1) {   // a numbered rhythm of hits in the bar
                    for (int bar = g.s.barAt(a + 1e-6); bar < g.s.bars && g.s.barStart(bar) < b - 1e-6; ++bar) {
                        const double bs = g.s.barStart(bar);
                        for (int e8 : kHits[g.var() - 1]) { const double t = bs + e8 * 0.5 * (g.s.barLen(bar) / 4.0); if (t >= a - 1e-6 && t < b - 1e-6) all(t, 0.35, vel + (e8 == 0 ? 10 : 2)); }
                    }
                    break;
                }
                if (g.c.rate == Rate::Eighth) { for (double t = a + 0.5; t < b - 1e-6; t += 1.0) all(t, 0.3, vel); }   // off-beat stabs
                else for (double t = a; t < b - 1e-6; t += std::max(1.0, every)) if (g.c.rate != Rate::Auto || strongBeat(t, g.s) > 0.9 || t == a) all(t, 0.45, vel + 10);
                break;
            }
            case Figure::Runs: {
                // hold the chord, then run up the scale into the next chord on the last beat
                const int rv = g.var() - 1;
                const double runStart = std::max(a, b - (rv % 2 == 1 ? 2.0 : 1.0));
                if (runStart - a > 0.2) all(a, runStart - a - 0.02, vel - 6);
                const auto scale = scaleOf(g.s, ch.bar);
                const ChordSpan* next = ci + 1 < g.s.chords.size() ? &g.s.chords[ci + 1] : nullptr;
                int target = tones.back();
                if (next && next->chord.valid()) target = nearestPc(orch::chordPcs(next->chord)[0], tones.back() + 5, g.p);
                const int steps = std::max(2, (int) std::lround((b - runStart) / step));
                std::vector<int> run;
                for (int k = target - 1; (int) run.size() < steps && k > target - 24; --k)
                    if (std::find(scale.begin(), scale.end(), ((k % 12) + 12) % 12) != scale.end()) run.insert(run.begin(), k);
                for (int k = 0; k < (int) run.size(); ++k) g.add(runStart + k * step, step * 0.9, std::clamp(run[(size_t) k], d.low, d.high), vel - 4 + k * 2);
                break;
            }
            default: {   // Sustain, Swell, Tremolo, Line: variations re-strike the chord in different places
                const int v = g.var() - 1;
                if (tieHeld(g, ch, a, b, tones)) break;   // 1.69.3: held on, not struck again (the variations strike on your new chords); 1.75.1: a swell too: one long swell over a chord held for bars
                if (v == 0 || b - a < 2.0 || g.c.figure == Figure::Tremolo) { all(a, (b - a) - 0.02, vel); break; }
                const double cut = v % 3 == 1 ? 2.0 : v % 3 == 2 ? (b - a) * 0.75 : (b - a) / 2;
                all(a, cut - 0.02, vel);
                all(a + cut, (b - a - cut) - 0.02, vel - (v % 2 ? 10 : 2));
                break;
            }
        }
    }
}

static void genBass(Gen& g) {
    const auto& d = part(g.p);
    const int home = d.comfortLow + 5 + g.c.octave * 12;
    const int vel = velFor(g.c.level);
    // 1.2 As is: your bass line as you play it, or the chord's bass on your attacks
    if (g.c.yourRhythm && genYourKeys(g, true)) return;   // 1.69.11: As is with Divisi: your low keys, up to a2 / a3
    if (g.c.yourRhythm) {
        if (!g.bassLine.empty()) { for (auto& n : g.bassLine) if (!g.outside(n.start)) g.add(n.start, n.len, nearestPc(n.pitch % 12, home, g.p), std::clamp((vel + n.vel) / 2, 1, 127)); return; }
        for (auto& h : yourAttacks(g.s, g.t0, g.t1)) {
            const ChordSpan* ch = g.s.chordAt(h.t + 1e-4);
            if (!ch || !ch->chord.valid()) continue;
            g.add(h.t, std::min(h.len, std::max(0.05, ch->end - h.t)), nearestPc(ch->chord.bassPc(), g.lastPitch >= 0 ? g.lastPitch : home, g.p), std::clamp((vel + h.vel) / 2, 1, 127));
        }
        return;
    }
    // the bass line you wrote, when there is one and the figure follows it
    if (g.c.figure == Figure::Line && !g.bassLine.empty()) {
        for (auto& n : g.bassLine) g.add(n.start, n.len, nearestPc(n.pitch % 12, home, g.p), vel);
        return;
    }
    const double step = rateBeats(g.c.rate);
    for (size_t ci = 0; ci < g.s.chords.size(); ++ci) {
        const auto& ch = g.s.chords[ci];
        if (ch.end <= g.t0 || ch.start >= g.t1 || !ch.chord.valid()) continue;
        const double a = std::max(ch.start, g.t0), b = std::min(ch.end, g.t1);
        const int root = nearestPc(ch.chord.bassPc(), g.lastPitch >= 0 ? g.lastPitch : home, g.p);
        g.lastPitch = root;
        const auto pcs = orch::chordPcs(ch.chord);
        const int fifth = nearestPc(pcs.size() > 2 ? pcs[2] : pcs.back(), root + 5, g.p);
        switch (g.c.figure) {
            case Figure::Pulse: case Figure::Ostinato: {
                if (const WorldRhythm* w = worldRhythm(g.c.world)) {   // the bass on a world rhythm (habanera, maqsum, baião...)
                    int hitsN = 0; for (int i = 0; i < w->steps; ++i) hitsN += (w->hits >> i) & 1u;
                    const unsigned plays = hitsN * 10 > w->steps * 6 && w->accents ? w->accents : w->hits;   // a dense one: the bass marks its groups
                    for (double t = a; t < b - 1e-6; t += step) {
                        const int kb = (int) std::lround((t - g.s.barStart(g.s.barAt(t + 1e-6))) / step) % w->steps;
                        if (!((plays >> kb) & 1u)) continue;
                        g.add(t, step * 0.85, kb >= w->steps / 2 && kb % 4 == 3 ? fifth : root, vel + (((w->accents >> kb) & 1u) ? 10 : -2));
                    }
                    break;
                }
                const int v = g.var() - 1;
                int k = (int) std::lround((a - g.s.barStart(g.s.barAt(a + 1e-6))) / step);
                for (double t = a; t < b - 1e-6; t += step, ++k) {
                    const bool shifted = blockShape(g.block(t)) == 2;
                    const int pos = (k + (shifted ? 1 : 0)) % 4;
                    // 1.75.1: the pattern pushed off the beat for a few bars still strikes their first downbeat (else a small
                    // silence opened at the barline where the push began: your report, bars 4-5)
                    const bool blockStart = shifted && std::abs(t - g.s.barStart(g.s.barAt(t + 1e-6))) < 1e-6 && g.block(t - 0.01) != g.block(t);
                    if (v > 0 && !kMask[v % 8][pos] && !blockStart) continue;
                    const int pitch = v / 8 == 2 && pos == 3 ? fifth : v / 8 == 1 && pos == 2 && root + 12 <= d.high ? root + 12 : root;
                    g.add(t, step * 0.8, pitch, vel + (strongBeat(t, g.s) > 0.9 ? 8 : -2));
                }
                break;
            }
            case Figure::March: {
                const double beat = g.s.beatLen(ch.bar);
                const auto& mp = kMarch[g.var() - 1];
                for (double t = a; t < b - 1e-6; t += beat) {
                    const int bi = (int) std::lround((t - g.s.barStart(g.s.barAt(t + 1e-6))) / beat) % 4;
                    int w = mp[bi];
                    if (blockShape(g.block(t)) == 3 && bi == 3) w = 2;   // the answer leaps up an octave
                    if (w < 0) continue;
                    const int pitch = w == 0 ? root : w == 1 ? fifth : (root + 12 <= d.high ? root + 12 : root);
                    g.add(t, beat * 0.9, pitch, vel + (bi == 0 ? 6 : 0));
                }
                break;
            }
            case Figure::PizzWalk: {
                const ChordSpan* next = ci + 1 < g.s.chords.size() ? &g.s.chords[ci + 1] : nullptr;
                const int nextRoot = next && next->chord.valid() ? nearestPc(next->chord.bassPc(), root, g.p) : root;
                const int third = nearestPc(pcs.size() > 1 ? pcs[1] : pcs[0], root + 3, g.p);
                const int sixth = nearestPc((root + 9) % 12, root + 9, g.p), oct = root + 12 <= d.high ? root + 12 : root;
                const int fifthBelow = root - 5 >= d.low ? root - 5 : fifth;
                const int deg[7] = {root, third, fifth, sixth, oct, nextRoot + (nextRoot > root ? -1 : 1), fifthBelow};
                const auto& w = kWalk[g.var() - 1];
                int k = 0;
                for (double t = a; t < b - 1e-6; t += step, ++k) {
                    int ix = w[k % 4];
                    if (blockShape(g.block(t)) == 3 && k % 4 == 1) ix = w[2], ix = ix == 5 ? 1 : ix;   // the answer turns it around
                    g.add(t, step * 0.7, deg[ix], vel + (k % 4 == 0 ? 6 : 0));
                }
                break;
            }
            case Figure::Waltz: case Figure::Hits: {
                const double beat = g.s.beatLen(ch.bar);
                const int v = g.var() - 1;
                int bars = 0;
                for (double t = a; t < b - 1e-6; t += beat) if (strongBeat(t, g.s) > 0.9 || t == a) {
                    const int pitch = v % 3 == 1 && (bars++ % 2) ? fifth : v % 3 == 2 && root + 12 <= d.high ? (bars++ % 2 ? root + 12 : root) : root;
                    g.add(t, beat * 0.8, pitch, vel + 4);
                    if (v >= 12 && t + 2 * beat < b - 1e-6) g.add(t + 2 * beat, beat * 0.6, fifth, vel - 6);
                }
                break;
            }
            default:   // Sustain, Swell, Tremolo, Line without a bass line
                if (tieHeld(g, ch, a, b, {root})) break;   // 1.69.3: held on across the barline (1.75.1: a swell too)
                g.add(a, (b - a) - 0.02, root, vel);
                break;
        }
    }
}

static void genRhythm(Gen& g) {
    const auto& d = part(g.p);
    const int vel = velFor(g.c.level) + 6;
    const bool drum = d.family == Family::Percussion;
    for (auto& ch : g.s.chords) {
        if (ch.end <= g.t0 || ch.start >= g.t1 || !ch.chord.valid()) continue;
        const double a = std::max(ch.start, g.t0), b = std::min(ch.end, g.t1);
        int pitch;
        if (drum) {   // timpani: the tonic or the dominant, whichever is in the chord
            const KeySpan* k = g.s.keyAtBar(ch.bar);
            const int tonic = k ? k->tonic : 0, dom = (tonic + 7) % 12;
            const auto pcs = orch::chordPcs(ch.chord);
            const int pc = std::find(pcs.begin(), pcs.end(), tonic) != pcs.end() ? tonic : std::find(pcs.begin(), pcs.end(), dom) != pcs.end() ? dom : ch.chord.bassPc();
            pitch = nearestPc(pc, 45, g.p);
        } else {
            int cen = (d.comfortLow + d.comfortHigh) / 2 + g.c.regSemis + 12 * g.c.octave;   // 1.59: the Register knob, the idea's octave (as live)
            while (cen > d.high - 2 && cen - 12 >= d.low) cen -= 12; while (cen < d.low + 2 && cen + 12 <= d.high) cen += 12;
            {   // 1.59: and your hands' register, as live (and as the chords)
                double sum = 0; int n = 0;
                for (auto& l : g.s.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Pad)) for (auto& x : l.notes) if (x.start <= a + 0.05 && x.start + x.len > a + 0.05) { sum += x.pitch; ++n; }
                if (n > 0) { const int rs = handsZone(sum / n, g.handsRs); g.handsRs = rs; const int c2 = cen + 12 * rs; if (c2 >= d.low + 2 && c2 <= d.high - 5) cen = c2; else if (d.high - 5 > d.low + 2) cen = std::clamp(c2, d.low + 2, d.high - 5); }   // 1.62: as the chords
            }
            pitch = nearestPc(ch.chord.bassPc(), cen, g.p);
        }
        // 1.84.2: the speed you chose in its card: a hit on every step, 1/2 to 1/32 and triplets (it went to one hit a bar)
        const bool yourSpeed = g.c.rateMine && g.c.rate != Rate::Auto;
        const double step = g.c.figure == Figure::Pulse || yourSpeed ? rateBeats(g.c.rate) : (g.c.rate == Rate::Half ? 2.0 : g.c.rate == Rate::Quarter ? 1.0 : g.c.rate == Rate::Eighth ? 1.0 : 4.0);
        const double off = g.c.figure != Figure::Pulse && !yourSpeed && g.c.rate == Rate::Eighth ? 0.5 : 0.0;
        for (double t = a + off; t < b - 1e-6; t += step) {
            if (g.c.figure != Figure::Pulse && g.c.rate != Rate::Eighth && step >= 4.0 && strongBeat(t, g.s) < 0.9 && t != a) continue;
            g.add(t, g.c.figure == Figure::Pulse || yourSpeed ? std::min(0.5, step * 0.9) : 0.5, pitch, vel + (strongBeat(t, g.s) > 0.9 ? 6 : -6));
        }
    }
}

// drums: the notes are General MIDI (kick 36, snare 38, crash 49, toms 45 / 47 / 50);
// each output can send its own notes instead (Outputs).
static void genDrums(Gen& g) {
    const auto& d = part(g.p);
    const int lv = std::clamp(g.c.level, 0, 4);
    const int base = 52 + lv * 16;
    const auto& h = d.hits;
    const bool driving = g.c.figure == Figure::Ostinato || g.c.figure == Figure::Pulse || g.c.figure == Figure::March;
    const double songEnd = g.s.length();
    for (int b = g.s.barAt(g.t0 + 1e-6); b < g.s.bars; ++b) {
        const double bs = g.s.barStart(b), be = g.s.barStart(b + 1);
        if (bs >= g.t1 - 1e-6) break;
        const double beat = g.s.beatLen(b);
        const int beats = g.s.numAt(b);
        const double r0 = g.runStart >= 0 ? g.runStart : g.t0, r1 = g.runEnd >= 0 ? g.runEnd : g.t1;
        const bool firstBar = bs <= r0 + 1e-6;
        const bool lastBar = be >= r1 - 1e-6, intoMore = lastBar && be < songEnd - 1e-6;   // a section (or a bar's own idea) ends here
        // 1.61: a steady figure you chose on the card (ostinato, pulse), or how fast (1/4, 1/8, 1/16...): the drum plays
        // exactly that grid (before, the kick, snare and cymbals kept their own pattern whatever the card said)
        if (g.c.figMine && (g.c.figure == Figure::Tremolo || g.c.figure == Figure::Swell)) {   // 1.61: Roll / Crescendo roll, as you chose
            const int hk = g.p == Cy ? 2 : 0;
            g.add(bs, be - bs, h[(size_t) hk], base + (g.c.figure == Figure::Swell ? -14 : -4), Art::Roll);
            continue;
        }
        if (g.c.figMine && g.c.figure == Figure::Waltz) {   // 1.61: one on the downbeat, the others after it
            for (int k = 0; k < beats; ++k) {
                const double t = bs + k * beat;
                if (g.p == Bd && k == 0) g.add(t, 0.25, h[0], base + 10);
                else if ((g.p == Sn || g.p == Cy) && k > 0) g.add(t, 0.15, h[g.p == Cy ? 2 : 0], base - 6);
                else if (g.p == Tm && k == 0) g.add(t, 0.25, h[2], base);
            }
            continue;
        }
        if (driving && (g.c.rateMine || g.c.figMine) && !(intoMore && lv >= 2 && (g.p == Sn || g.p == Tm))) {
            const double st = std::max(1.0 / 6.0, rateBeats(g.c.rate == Rate::Auto ? Rate::Eighth : g.c.rate));
            int k = 0;
            for (double t = bs; t < be - 1e-6; t += st, ++k) {
                const double inBeat = (t - bs) / beat;
                const bool onBeat = std::fabs(inBeat - std::round(inBeat)) < 1e-6;
                const int bi = (int) std::lround(inBeat);
                const bool down = k == 0, back = onBeat && beats >= 2 && bi % 2 == 1;
                const double len = std::min(0.25, st * 0.8);
                switch (g.p) {
                    case Bd: g.add(t, len, h[0], base + (down ? 12 : onBeat ? 0 : -12), down && lv >= 3 ? Art::Marcato : Art::Hit); break;
                    case Sn: g.add(t, std::min(0.15, len), h[0], base + (back ? 8 : onBeat ? -4 : -16), back && lv >= 3 ? Art::Marcato : Art::Hit); break;
                    case Cy: g.add(t, len, h[2], base + (onBeat ? 0 : -14), Art::Hit); break;   // the ride
                    case Tm: { static const int pat[8] = {0, 0, 1, 0, 2, 0, 1, 1}; g.add(t, len, h[(size_t) pat[k % 8]], base + (onBeat ? 6 : -10)); break; }
                    default: break;
                }
            }
            if (g.p == Cy && (firstBar || bs <= g.t0 + 1e-6)) g.add(bs, std::min(4.0, be - bs), h[0], base + 14, lv >= 3 ? Art::Marcato : Art::Hit);   // the crash where it starts
            if (g.p == Tm && lastBar && lv >= 2) { int i = 0; for (double t = be - beat; t < be - 1e-6; t += 0.25, ++i) g.add(t, 0.2, h[(size_t) (2 - std::min(2, i))], base + 4 + i * 4); }
            continue;
        }
        switch (g.p) {
            case Bd:
                if (g.var() > 1 && !(intoMore && lv >= 3)) {   // a numbered kick pattern
                    for (int e8 : kHits[g.var() - 1]) g.add(bs + e8 * 0.5 * (beat * beats / 4.0), 0.25, h[0], base + (e8 == 0 ? 12 : 0), e8 == 0 && lv >= 3 ? Art::Marcato : Art::Hit);
                    if (driving && lv >= 3) for (int k = 1; k < beats; ++k) g.add(bs + k * beat, 0.25, h[0], base - 6);
                    break;
                }
                if (intoMore && lv >= 3) { g.add(bs, std::max(beat, be - bs - beat), h[0], base + 6); g.add(be - beat, beat, h[0], base - 10, Art::Roll); break; }   // a low rumble into what's next
                if (driving) { for (int k = 0; k < beats; ++k) if (lv >= 3 || k % 2 == 0) g.add(bs + k * beat, 0.25, h[0], base + (k == 0 ? 10 : 0), k == 0 && lv >= 3 ? Art::Marcato : Art::Hit); }
                else { g.add(bs, 0.5, h[0], base + 12, g.c.figure == Figure::Hits ? Art::Marcato : Art::Hit); if (lv >= 3 && beats >= 4) g.add(bs + 2 * beat, 0.5, h[0], base); }
                break;
            case Sn:
                if (intoMore && lv >= 2) {   // a roll that grows into the next section (the mod wheel shapes it)
                    const double from = bs + std::max(0, beats - 2) * beat;
                    if (from > bs + 1e-6 && driving) for (double t = bs; t < from - 1e-6; t += beat / 2) g.add(t, 0.15, h[0], base - 8);
                    g.add(from, be - from, h[0], base - 10, Art::Roll);
                    break;
                }
                if (g.c.figure == Figure::March) { for (double t : {0.0, 1.0, 1.5, 2.0, 3.0}) if (t < beats * beat) g.add(bs + t * beat, 0.2, h[0], base + (t == 0 ? 8 : -6), t == 0 ? Art::Flam : Art::Hit); }
                else if (driving) {
                    const int v = g.var() - 1;
                    for (int k = 0; k < beats * 2; ++k) {
                        if (v > 0 && !kMask[v % 8][k % 4]) continue;
                        const bool acc = v / 8 == 0 ? (k / 2) % 2 && k % 2 == 0 : v / 8 == 1 ? k % 4 == 3 : k % 3 == 0;
                        g.add(bs + k * beat / 2, 0.15, h[0], base + (acc ? 6 : k % 2 ? -18 : -4), acc ? Art::Marcato : Art::Hit);
                    }
                }
                else if (g.c.figure == Figure::Hits) g.add(bs, 0.3, h[0], base + 8, Art::Flam);
                else if (beats >= 4) { g.add(bs + beat, 0.25, h[0], base); g.add(bs + 3 * beat, 0.25, h[0], base); }
                break;
            case Cy:
                if (firstBar || bs <= g.t0 + 1e-6 || (lv >= 3 && (b - g.s.barAt(r0 + 1e-6)) % 4 == 0)) g.add(bs, std::min(4.0, be - bs), h[0], base + 14, lv >= 3 ? Art::Marcato : Art::Hit);
                if (intoMore && lv >= 2 && !firstBar) g.add(bs, be - bs, h[2], base - 12, Art::Roll);   // a suspended cymbal swelling into the next section
                if (lastBar && lv >= 4 && g.c.figure == Figure::Hits && beats >= 4) g.add(bs + 3 * beat, 0.5, h[0], base + 10, Art::Choke);
                break;
            case Tm:
                if (driving) {   // a trailer pattern across the toms (in sixteenths when the idea asks)
                    static const int pat[8] = {0, 0, 1, 0, 2, 0, 1, 1};
                    const int per = g.c.rate == Rate::Sixteenth ? 4 : 2;
                    for (int k = 0; k < beats * per; ++k) {
                        const int t3 = g.var() == 1 ? pat[k % 8] : kContour[g.var() - 1][k % 8] % 3;
                        if (g.var() > 1 && !kMask[(g.var() - 1) % 8][k % 4]) continue;
                        g.add(bs + k * beat / per, per == 4 ? 0.12 : 0.2, h[(size_t) t3], base + (k % (2 * per) == 0 ? 10 : k % per == 0 ? 0 : -10));
                    }
                } else if (g.c.figure == Figure::Hits && g.var() > 1) {   // a numbered rhythm of hits, moving across the toms
                    int i = 0;
                    for (int e8 : kHits[g.var() - 1]) { const double t = bs + e8 * 0.5 * (beat * beats / 4.0); if (t < be - 1e-6) g.add(t, 0.3, h[(size_t) (i++ % 2 == 0 ? 0 : 1)], base + (e8 == 0 ? 10 : 2), e8 == 0 && lv >= 3 ? Art::Marcato : Art::Hit); }
                } else g.add(bs, 0.5, h[0], base + 6);
                if (lastBar && lv >= 2) { int i = 0; for (double t = be - beat; t < be - 1e-6; t += 0.25, ++i) g.add(t, 0.2, h[(size_t) (2 - std::min(2, i))], base + 4 + i * 4); }
                break;
            default: break;
        }
    }
}

// A pianist's two hands: the left hand plays the bass (held, octaves, Alberti,
// broken, waltz), the right hand the chords, an arpeggio or the melody.
static int pianoVoicing(const std::vector<int>& pcs, int around, int count, std::vector<int>& out) {
    out.clear();
    if (pcs.empty()) return 0;
    int k = around - 3;
    while ((int) out.size() < count && k < around + 24) { if (std::find(pcs.begin(), pcs.end(), ((k % 12) + 12) % 12) != pcs.end()) out.push_back(k); ++k; }
    return (int) out.size();
}
static void genPiano(Gen& g) {
    const CellInfo& c = g.c;
    const int vel = velFor(c.level), oct = c.octave * 12;
    const bool melody = c.role == Role::Melody, bassOnly = c.role == Role::Bass;
    const double step = rateBeats(c.rate == Rate::Auto ? Rate::Eighth : c.rate);
    for (size_t ci = 0; ci < g.s.chords.size(); ++ci) {
        const auto& ch = g.s.chords[ci];
        if (ch.end <= g.t0 || ch.start >= g.t1 || !ch.chord.valid()) continue;
        const double a = std::max(ch.start, g.t0), b = std::min(ch.end, g.t1), len = b - a;
        const auto pcs = orch::chordPcs(ch.chord);
        const int root = ch.chord.bassPc();
        // 1.62: the pianist's hands go where yours are (the register of the chord you played, as every other part), and the
        // Register knob moves the right hand. Before, the piano sat in one place however high or low you played
        int handsShift = 0;
        {   double sum = 0; int n = 0;
            for (auto& l : g.s.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Pad)) for (auto& x : l.notes) if (x.start <= a + 0.05 && x.start + x.len > a + 0.05) { sum += x.pitch; ++n; }
            if (n > 0) { g.handsRs = handsZone(sum / n, g.handsRs); handsShift = 12 * g.handsRs; } }
        const int bass = nearestPc(root, std::clamp(38 + oct + handsShift, 28, 55), g.p);
        std::vector<int> rh; pianoVoicing(pcs, std::clamp(62 + oct + handsShift + c.regSemis, 45, 86), pcs.size() > 3 ? 4 : 3, rh);
        // the left hand's other notes are chord tones: over a slash chord (D7/F#) the fifth above the bass
        // isn't one (C#), so it takes the chord's own fifth (A), or another note of the chord
        auto inChord = [&] (int pc) { return std::find(pcs.begin(), pcs.end(), ((pc % 12) + 12) % 12) != pcs.end(); };
        const int realRoot = ch.chord.root;
        const int fifthPc = inChord(root + 7) ? (root + 7) % 12 : inChord(realRoot + 7) ? (realRoot + 7) % 12 : realRoot;
        int thirdPc = pcs.size() > 1 ? pcs[1] : root;
        if (thirdPc == root % 12 || thirdPc == fifthPc) for (int q : pcs) if (q != root % 12 && q != fifthPc) { thirdPc = q; break; }
        const int fifth = nearestPc(fifthPc, bass + 7, g.p), third = nearestPc(thirdPc, bass + 12, g.p);
        // ---- left hand (the octave below only where it stays clear: not under F1)
        const int low8 = bass - 12 >= 29 ? bass - 12 : -1;
        auto lhHeld = [&] { g.add(a, len, bass, vel); if (c.level >= 3 && low8 > 0) g.add(a, len, low8, vel - 8); };
        if (melody && g.p == Pn2) goto rightHand;   // the second piano just sings the melody
        switch (c.figure) {
            case Figure::Alberti: {
                const int alb[4][4] = {{0, 2, 1, 2}, {0, 1, 2, 1}, {0, 2, 0, 1}, {2, 1, 0, 1}};
                const int* av = alb[(g.var() - 1) % 4];
                const int tone3[3] = {bass + 12, third, fifth + 12};
                const int pat[4] = {tone3[av[0]], tone3[av[1]], tone3[av[2]], tone3[av[3]]};
                int i = 0; for (double t = a; t < b - 1e-6; t += step, ++i) g.add(t, step * 0.95, std::min(pat[i % 4], 72 + oct), vel - 10 + (i % 4 == 0 ? 6 : 0));
                break;
            }
            case Figure::Waltz: case Figure::March: {
                const int beats = g.s.numAt(ch.bar);
                for (double t = a; t < b - 1e-6; t += g.s.beatLen(ch.bar)) {
                    const int beat = (int) std::lround((t - g.s.barStart(g.s.barAt(t + 1e-6))) / g.s.beatLen(ch.bar)) % std::max(1, beats);
                    if (beat == 0) g.add(t, 0.9, bass, vel + 4);
                    else if (c.figure == Figure::March && beat == 2) g.add(t, 0.9, fifth, vel);
                }
                break;
            }
            case Figure::Pulse: case Figure::Ostinato: for (double t = a; t < b - 1e-6; t += 1.0) { g.add(t, 0.9, bass, vel); if (low8 > 0 && c.level >= 2) g.add(t, 0.9, low8, vel - 6); } break;
            case Figure::Hits: if (low8 > 0) g.add(a, std::min(len, 2.0), low8, vel + 10); g.add(a, std::min(len, 2.0), bass, vel + 6); break;
            case Figure::Broken: case Figure::ArpUp: case Figure::ArpDown: case Figure::ArpUpDown: case Figure::ArpDownUp: case Figure::ArpThirds: case Figure::ArpFourths: case Figure::ArpRandom: case Figure::ArpPedal: case Figure::ArpInOut: case Figure::ScaleWave: case Figure::Turns: case Figure::Cascade: case Figure::Sighs:  {
                if (melody) { const int pat[3] = {bass, fifth, third}; int i = 0; for (double t = a; t < b - 1e-6; t += step, ++i) g.add(t, step * 1.8, pat[i % 3], vel - 12); }
                else lhHeld();
                break;
            }
            default: if (!melody) lhHeld(); else { const int pat[3] = {bass, fifth, third}; int i = 0; for (double t = a; t < b - 1e-6; t += 0.5, ++i) g.add(t, 0.9, pat[i % 3], vel - 12); } break;
        }
        rightHand:
        if (bassOnly) continue;
        // ---- right hand
        if (melody) continue;   // the melody comes after, from the song
        switch (c.figure) {
            case Figure::Alberti: case Figure::Sustain: case Figure::Swell: case Figure::Line: case Figure::Tremolo:
                // 1.86.2: a long chord is struck again halfway, and the first strike ends there: before, both rang on top of each other
                // (the same keys twice at once, the long notes you saw on Piano 1: your report of 11:03)
                if (c.figure == Figure::Sustain && len >= 4 && c.level >= 2) { for (int k : rh) { g.add(a, 2.0, k, vel - 6); g.add(a + 2, len - 2, k, vel - 14); } }
                else for (int k : rh) g.add(a, len, k, vel - 6);
                break;
            case Figure::Waltz: case Figure::March: {
                const int beats = g.s.numAt(ch.bar);
                for (double t = a; t < b - 1e-6; t += g.s.beatLen(ch.bar)) {
                    const int beat = (int) std::lround((t - g.s.barStart(g.s.barAt(t + 1e-6))) / g.s.beatLen(ch.bar)) % std::max(1, beats);
                    if (beat != 0 && (c.figure == Figure::Waltz || beat % 2 == 1)) for (int k : rh) g.add(t, 0.6, k, vel - 10);
                }
                break;
            }
            case Figure::Pulse: case Figure::Ostinato: {
                int i = 0;
                for (double t = a; t < b - 1e-6; t += step, ++i) {
                    if (g.var() > 1 && !kMask[(g.var() - 1) % 8][(i + (blockShape(g.block(t)) == 2 ? 1 : 0)) % 4]) continue;
                    if (c.figure == Figure::Ostinato) { const int k = rh[(size_t) (i % 4 == 3 ? rh.size() - 1 : i % 2 == 0 ? 0 : std::min<size_t>(1, rh.size() - 1))]; g.add(t, step * 0.9, k + 12, vel - 4 + (i % 4 == 0 ? 8 : 0)); }
                    else for (int k : rh) g.add(t, step * 0.8, k, vel - 8 + (i % 2 == 0 ? 6 : 0));
                }
                break;
            }
            case Figure::Hits: for (int k : rh) g.add(a, std::min(len, 1.0), k, vel + 6); break;
            case Figure::Runs: {
                for (int k : rh) g.add(a, std::max(0.5, len - 1), k, vel - 8);
                const auto scale = scaleOf(g.s, ch.bar);
                int n = rh.empty() ? 60 + oct : rh.front();
                for (double t = std::max(a, b - 1.0); t < b - 1e-6; t += 0.125) { do ++n; while (std::find(scale.begin(), scale.end(), n % 12) == scale.end()); g.add(t, 0.12, n, vel - 6); }
                break;
            }
            default: {   // arpeggios and broken chords across two octaves
                const std::vector<int> yours = yourPcsIn(g.s, ch);   // 1.69.1: your notes, colours too
                std::vector<int> ladder; pianoVoicing(yours.empty() ? pcs : yours, std::clamp(55 + oct + handsShift + c.regSemis, 38, 79), 8, ladder);   // 1.62: where your hands are
                if (ladder.empty()) break;
                if (isScaleArp(c.figure)) {   // 1.4.3: in 3rds / 4ths, up the scale
                    const auto sc = scaleOf(g.s, ch.bar); std::vector<int> sl;
                    for (int q = ladder.front(); (int) sl.size() < 11 && q <= 100; ++q) if (std::find(sc.begin(), sc.end(), q % 12) != sc.end() || std::find(yours.begin(), yours.end(), q % 12) != yours.end()) sl.push_back(q);
                    if (sl.size() >= 4) ladder = sl;
                }
                const int n = (int) ladder.size();
                int i = (int) std::lround((a - runStart(g.s, ch)) / step);   // 1.69.1: from where the held chord started
                for (double t = a; t < b - 1e-6; t += step, ++i) {
                    int idx;
                    if (movesInKey(c.figure) && batuta::moveVariation(c.moveShape, g.var()) > 1) idx = batuta::moveIndex(arpKindOf(c.figure), batuta::moveVariation(c.moveShape, g.var()), i, n);   // 1.69.1: its own line
                    else if (g.var() > 1) { int ix = kContour[g.var() - 1][(i + (blockShape(g.block(t)) == 2 ? 2 : 0)) % 8]; if (blockShape(g.block(t)) == 3) ix = 7 - ix; idx = ix % n; }
                    else if (c.figure == Figure::ArpDown) idx = n - 1 - i % n;
                    else if (c.figure == Figure::ArpUpDown) { const int cyc = std::max(1, 2 * n - 2); const int q = i % cyc; idx = q < n ? q : cyc - q; }
                    else if (c.figure == Figure::Broken) { static const int br[6] = {0, 2, 1, 3, 2, 4}; idx = br[i % 6] % n; }
                    else if (isNewArp(c.figure)) idx = batuta::arpIndex(arpKindOf(c.figure), i + (c.figure == Figure::ArpRandom ? ch.bar * 131 : 0), n);
                    else idx = i % n;
                    g.add(t, step * 1.6, ladder[(size_t) idx], vel - 8 + (i % 4 == 0 ? 6 : 0));
                }
                break;
            }
        }
    }
    // the melody in the right hand (in octaves when it's loud)
    if (melody) for (auto& n : g.melody) {
        if (n.start < g.t0 - 1e-6 || n.start >= g.t1 - 1e-6) continue;
        const int k = fitRange(n.pitch + oct, g.p);
        g.add(n.start, n.len, k, vel + 4);
        if (c.level >= 2 && c.octave <= 0) g.add(n.start, n.len, k + 12 <= part(g.p).high ? k + 12 : k, vel - 6);
    }
}

// your pattern, bar after bar, following each bar's chord
static std::vector<int> chordLadder(const std::vector<int>& pcs, int base, int count) {
    std::vector<int> out;
    for (int k = base; (int) out.size() < count && k < base + 72; ++k) if (std::find(pcs.begin(), pcs.end(), ((k % 12) + 12) % 12) != pcs.end()) out.push_back(k);
    return out;
}
static void genPattern(Gen& g, const std::vector<PatStep>& steps, int base, int cycleBars = 1) {
    cycleBars = std::clamp(cycleBars, 1, 4);
    int b0 = g.s.barAt(g.t0 + 1e-6);
    for (int b = b0; b < g.s.bars; b += cycleBars) {
        const double bs = g.s.barStart(b); double bl = 0; for (int q = 0; q < cycleBars; ++q) bl += g.s.barLen(b + q);
        if (bs >= g.t1 - 1e-6) break;
        for (auto& st : steps) {
            if (st.at >= bl - 1e-6) continue;
            const double t = bs + st.at;
            const ChordSpan* ch = g.s.chordAt(t + 1e-6);
            if (!ch || !ch->chord.valid()) continue;
            const auto lad = chordLadder(orch::chordPcs(ch->chord), base - 2, std::max(0, st.tone) + 1);
            if (lad.empty()) continue;
            const int ct = lad[(size_t) std::min<int>(st.tone, (int) lad.size() - 1)];
            int pitch = ct + st.shift + g.c.octave * 12;
            if (st.dia == 1 && st.shift > 0) {   // 1.81: steps of the key's scale above the chord tone
                const auto sc = scaleOf(g.s, b);
                int q = ct, k = 0; while (k < st.shift && q < ct + 24) { ++q; if (std::find(sc.begin(), sc.end(), ((q % 12) + 12) % 12) != sc.end()) ++k; }
                pitch = q + g.c.octave * 12;
            } else
            if (st.shift != 0 && st.root >= 0 && !(ch->chord.root == st.root && ch->chord.type == st.type)) {   // 1.81: on another chord, a note between its tones stays in the key
                const auto pcs = orch::chordPcs(ch->chord); const auto sc = scaleOf(g.s, b);
                auto ok = [&] (int q) { const int pc = ((q % 12) + 12) % 12; return std::find(pcs.begin(), pcs.end(), pc) != pcs.end() || std::find(sc.begin(), sc.end(), pc) != sc.end(); };
                if (!sc.empty() && !ok(pitch) && st.shift > 0) { const int dir = -1; if (ok(pitch + dir)) pitch += dir; else if (ok(pitch - dir)) pitch -= dir; }
            }
            g.add(t, std::min(st.len, bs + bl - t), fitRange(pitch, g.p), st.vel);
        }
    }
}
std::string patternToText(const std::vector<PatStep>& v) {
    std::string t; char b[96];
    for (auto& st : v) { std::snprintf(b, sizeof b, "%.4f:%.4f:%d:%d:%d:%d:%d:%d;", st.at, st.len, st.tone, st.shift, st.vel, st.root, st.type, st.dia); t += b; }
    return t;
}
std::vector<PatStep> patternFromText(const std::string& t) {
    std::vector<PatStep> v; size_t i = 0;
    while (i < t.size()) {
        const size_t j = t.find(';', i); const std::string one = t.substr(i, j == std::string::npos ? std::string::npos : j - i);
        PatStep st; if (std::sscanf(one.c_str(), "%lf:%lf:%d:%d:%d:%d:%d:%d", &st.at, &st.len, &st.tone, &st.shift, &st.vel, &st.root, &st.type, &st.dia) >= 5 && st.at >= 0 && st.len > 0) { st.vel = std::clamp(st.vel, 1, 127); st.tone = std::clamp(st.tone, 0, 40); v.push_back(st); }
        if (j == std::string::npos) break; i = j + 1;
    }
    return v;
}
std::vector<PatStep> figureFromNotes(const Song& s, int bar, const std::vector<SNote>& notes, int& base, int& bars) {
    std::vector<PatStep> out; bars = 1;
    if (notes.empty()) return out;
    const double bs = s.barStart(bar);
    double last = 0; for (auto& n : notes) last = std::max(last, n.start - bs);
    double acc = 0; bars = 0; while (bars < 4 && acc <= last + 1e-6) { acc += s.barLen(bar + bars); ++bars; }
    bars = std::clamp(bars, 1, 4);
    {   // 1.82.5: a last bar that only holds a note or two left over (the note you ended on) isn't part of the figure: the
        // figure is the bars before it (your report of 21:07: every third bar played just that one note)
        auto countIn = [&] (int k) { const double a = s.barStart(bar + k) - bs, z = a + s.barLen(bar + k); int c = 0; for (auto& n : notes) if (n.start - bs >= a - 1e-6 && n.start - bs < z - 1e-6) ++c; return c; };
        while (bars > 1) {
            int before = 0; for (int k = 0; k < bars - 1; ++k) before += countIn(k);
            const int lastN = countIn(bars - 1);
            if (lastN <= 2 && lastN * 4 < before / (bars - 1)) { --bars; acc -= s.barLen(bar + bars); } else break;
        }
    }
    base = 127; for (auto& n : notes) base = std::min(base, n.pitch);
    for (auto& n : notes) {
        if (n.start - bs < -1e-6 || n.start - bs >= acc - 1e-6) continue;
        const ChordSpan* ch = s.chordAt(n.start + 1e-6);
        PatStep st; st.at = n.start - bs; st.len = n.len; st.vel = n.vel;
        if (ch && ch->chord.valid()) { st.root = ch->chord.root; st.type = ch->chord.type; }
        if (ch && ch->chord.valid()) {
            const auto lad = chordLadder(orch::chordPcs(ch->chord), base - 2, 40);
            int best = 0, bd = 1000;
            for (int i = 0; i < (int) lad.size(); ++i) { const int dd = n.pitch - lad[(size_t) i]; if (dd >= 0 && dd < bd) { bd = dd; best = i; } }
            st.tone = best; st.shift = lad.empty() ? 0 : n.pitch - lad[(size_t) best];
            if (st.shift != 0 && !lad.empty()) {
                const auto sc = scaleOf(s, s.barAt(n.start + 1e-6));
                auto inSc = [&] (int q) { return std::find(sc.begin(), sc.end(), ((q % 12) + 12) % 12) != sc.end(); };
                if (inSc(n.pitch) && inSc(lad[(size_t) best])) {   // a note of the key: so many steps of the scale above the chord tone
                    int k = 0; for (int q = lad[(size_t) best] + 1; q <= n.pitch; ++q) if (inSc(q)) ++k;
                    st.shift = k; st.dia = 1;
                } else if (best + 1 < (int) lad.size() && lad[(size_t) best + 1] - n.pitch <= 2) { st.tone = best + 1; st.shift = n.pitch - lad[(size_t) best + 1]; }   // outside the key, just under a chord tone: it leans into it (F# into G)
            }
        } else { st.tone = 0; st.shift = n.pitch - base; }
        out.push_back(st);
    }
    std::sort(out.begin(), out.end(), [] (const PatStep& a, const PatStep& b) { return a.at < b.at; });
    return out;
}
std::vector<PatStep> patternFromBar(const Song& s, int bar, const std::vector<ENote>& notes, int& base) {
    std::vector<PatStep> out;
    if (notes.empty()) return out;
    base = 127; for (auto& n : notes) base = std::min(base, n.pitch);
    const double bs = s.barStart(bar);
    for (auto& n : notes) {
        const ChordSpan* ch = s.chordAt(bs + n.start + 1e-6);
        PatStep st; st.at = n.start; st.len = n.len; st.vel = n.vel;
        if (ch && ch->chord.valid()) {
            const auto lad = chordLadder(orch::chordPcs(ch->chord), base - 2, 40);
            int best = 0, bd = 1000;
            for (int i = 0; i < (int) lad.size(); ++i) { const int dd = n.pitch - lad[(size_t) i]; if (dd >= 0 && dd < bd) { bd = dd; best = i; } }
            st.tone = best; st.shift = lad.empty() ? 0 : n.pitch - lad[(size_t) best];
        } else { st.tone = 0; st.shift = n.pitch - base; }
        out.push_back(st);
    }
    return out;
}

// "as it is": your sketch exactly as you wrote it: the same notes, timing, lengths and
// velocities (a level you pick in the Sections card scales the velocities; an octave you pick moves it).
// Only notes outside what the instrument can play move by octaves.
static void genAsWritten(Gen& g) {
    g.sketchTimed = true;   // your notes' timing (never moved)
    const int scale = !g.c.levelMine || g.c.level == 2 ? 100 : g.c.level <= 1 ? 80 : 112;
    g.exact = true;
    for (int li = 0; li < (int) g.s.lines.size(); ++li) {
        const auto& l = g.s.lines[(size_t) li];
        if (!l.on || (g.c.line >= 0 && li != g.c.line)) continue;
        g.lenMeant = !l.pattern.empty();
        const double early0 = g.early;
        if (g.lenMeant) g.early = 0;   // a rhythm's last notes belong to their own section (not the next one's pickup)
        for (auto& n : l.notes) {
            if (g.outside(n.start)) continue;
            int pitch = n.pitch + g.c.octave * 12;
            const auto& d = part(g.p);
            if (g.c.line >= 0 && !isDrum(g.p) && (pitch < d.low || pitch > d.high)) continue;   // your instrument can't play it: silent
            if (!isDrum(g.p)) { while (pitch < d.low) pitch += 12; while (pitch > d.high) pitch -= 12; }
            g.add(n.start, n.len, pitch, n.vel * scale / 100);
        }
        g.early = early0;
    }
    g.exact = false; g.lenMeant = false;
}

static void genColour(Gen& g) {
    g.sketchTimed = true;   // your notes' timing (never moved)
    const auto& d = part(g.p);
    if (g.c.figure == Figure::Pulse) {
        for (auto& ch : g.s.chords) {
            if (ch.end <= g.t0 || ch.start >= g.t1 || !ch.chord.valid()) continue;
            const auto pcs = orch::chordPcs(ch.chord);
            const int pitch = nearestPc(pcs.back(), d.comfortLow + 8, g.p);
            for (double t = std::max(ch.start, g.t0); t < std::min(ch.end, g.t1) - 1e-6; t += rateBeats(g.c.rate)) g.add(t, 0.4, pitch, velFor(g.c.level));
        }
        return;
    }
    // doubles the melody's important notes: the strong beats and the long ones
    for (auto& n : g.melody) {
        if (g.outside(n.start)) continue;
        if (strongBeat(n.start, g.s) < 0.4 && n.len < 1.0) continue;
        g.add(n.start, std::min(n.len, 1.0), fitRange(n.pitch + 12, g.p, g.c.octave), velFor(g.c.level));
    }
}

// ---------------------------------------------------------------- articulations
void chooseArticulations(std::vector<PNote>& v, int p, double bpm, const CellInfo* cells, const Song& s, const Plan& plan) {
    const Family fam = part(p).family;
    // the section a note belongs to: your legato note written early leads into the next one
    const bool earlyFam = (fam == Family::Woodwind || fam == Family::Brass || fam == Family::Strings) && !isPiano(p);
    auto secOf = [&] (const PNote& n) { return sectionAt(plan, s.barAt(n.start + (n.fromSketch && !n.lenMeant && earlyFam ? std::clamp(plan.earlyLegato, 0.0, 0.5) : 0.0) + 1e-6)); };
    const double spb = 60.0 / std::max(20.0, bpm);
    std::sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
    // 1) what is already decided: drums, percussion and keys; yours (close-up); the section's (Sections > articulation)
    std::vector<char> open(v.size(), 0);
    for (size_t i = 0; i < v.size(); ++i) {
        auto& n = v[i];
        const CellInfo& c = cells[std::max(0, secOf(n))];
        if (fam == Family::Drums) { if (n.art == Art::Auto) n.art = Art::Hit; continue; }   // the drum part chose it
        if (fam == Family::Percussion || fam == Family::Keys) {   // 1.3.1: timpani rolls, harp glissandos... kept (yours, or a fill's)
            if (n.art != Art::Auto && artFitsPart(p, n.art)) continue;
            if (c.art != Art::Auto && artFitsPart(p, c.art)) { n.art = c.art; n.artAuto = false; n.artUser = c.artUser; continue; }
            n.art = Art::Auto; continue;
        }
        if (!n.artAuto && n.art != Art::Auto) continue;   // you chose it in the close-up window
        if (c.art != Art::Auto && artFitsPart(p, c.art)) { n.art = c.art; n.artAuto = false; n.artUser = c.artUser; continue; }
        open[i] = 1;
    }
    if (fam == Family::Drums || fam == Family::Percussion || fam == Family::Keys) return;

    // 1.74.1: articulations the way an orchestrator marks a part: by PHRASE first, then the notes that go against it.
    // 2) onsets (the notes of a chord are one onset)
    struct On { size_t a = 0, b = 0; double t = 0, end = 0; int top = 0, size = 0, vel = 0, si = 0; };
    std::vector<On> on;
    for (size_t i = 0; i < v.size();) {
        On o; o.a = i; o.t = v[i].start; o.si = secOf(v[i]);
        size_t j = i;
        while (j < v.size() && v[j].start < v[i].start + 1e-3) { o.end = std::max(o.end, v[j].start + v[j].len); o.top = std::max(o.top, v[j].pitch); o.vel = std::max(o.vel, v[j].vel); ++o.size; ++j; }
        o.b = j; on.push_back(o); i = j;
    }
    if (on.empty()) return;
    const size_t N = on.size();
    // what you played was played on one patch (often a legato patch): how long you held each key is what sounded right
    // there, not how the phrase is articulated. So for your notes the phrase is read from the music itself: the rhythm,
    // the shape of the line, where it breathes. Only a real rest (more than a beat, or half a second) is taken as one.
    // Notes Batuta writes keep their lengths: they are written on purpose.
    {
        const double beatSec = spb;
        for (size_t k = 0; k + 1 < N; ++k) {
            bool sk = true; for (size_t i = on[k].a; i < on[k].b; ++i) sk = sk && v[i].fromSketch && !v[i].lenMeant;
            if (!sk) continue;
            const double restSec = (on[k + 1].t - on[k].end) * spb;
            if (restSec < std::max(0.5, beatSec) && on[k + 1].si == on[k].si) on[k].end = std::max(on[k].end, on[k + 1].t);
        }
    }
    auto dur = [&] (size_t k) { return (on[k].end - on[k].t) * spb; };                                    // seconds
    auto gap = [&] (size_t k) { return k + 1 < N ? (on[k + 1].t - on[k].end) * spb : 1e9; };             // to the next onset (< 0: overlaps)
    auto ioi = [&] (size_t k) { return k + 1 < N ? (on[k + 1].t - on[k].t) * spb : dur(k); };
    auto setOn = [&] (size_t k, Art a) { for (size_t i = on[k].a; i < on[k].b; ++i) if (open[i] && artFits(fam, a)) { v[i].art = a; v[i].artAuto = true; } };
    auto artOf = [&] (size_t k) { for (size_t i = on[k].a; i < on[k].b; ++i) if (open[i]) return v[i].art; return Art::Auto; };
    auto shortFor = [&] (double medIoi) { return fam == Family::Strings && medIoi < 0.2 ? Art::Spiccato : Art::Staccato; };
    const bool accentFam = fam == Family::Strings || fam == Family::Brass;
    auto median = [] (std::vector<double> x) { if (x.empty()) return 0.0; std::sort(x.begin(), x.end()); return x[x.size() / 2]; };

    // 3) phrases: a rest (a breath: over 0.25 s) or a new section ends one
    size_t k0 = 0;
    while (k0 < N) {
        size_t k1 = k0;
        while (k1 + 1 < N && gap(k1) < 0.25 && on[k1 + 1].si == on[k0].si) ++k1;
        const CellInfo& c = cells[std::max(0, on[k0].si)];
        const bool lineRole = c.role == Role::Melody || c.role == Role::Counter || c.role == Role::SecondVoice || c.role == Role::Countermelody || c.role == Role::AsWritten;   // 1.75: your own line too
        const size_t n = k1 - k0 + 1;
        int conn = 0, chords = 0;
        std::vector<double> durs, iois, vels;
        for (size_t k = k0; k <= k1; ++k) {
            if (k < k1 && gap(k) <= 0.06) ++conn;
            if (on[k].size >= 2) ++chords;
            durs.push_back(dur(k)); vels.push_back(on[k].vel); if (k < k1) iois.push_back(ioi(k));
        }
        const double medDur = median(durs), medIoi = iois.empty() ? medDur : median(iois), medVel = median(vels);
        const bool mono = chords * 4 < (int) n;
        if (c.figure == Figure::Tremolo && fam == Family::Strings) { for (size_t k = k0; k <= k1; ++k) setOn(k, Art::Tremolo); k0 = k1 + 1; continue; }
        if (c.figure == Figure::PizzWalk && fam == Family::Strings) { for (size_t k = k0; k <= k1; ++k) setOn(k, Art::Pizzicato); k0 = k1 + 1; continue; }

        if (n == 1) {   // a note on its own
            const Art a = dur(k0) >= 0.35 ? Art::Sustain : (accentFam && on[k0].vel >= 115 && !lineRole ? Art::Marcato : shortFor(dur(k0)));
            setOn(k0, a);
            k0 = k1 + 1; continue;
        }
        // the phrase's character: connected (sung, bowed in one) or detached
        // weighed by time too: a phrase of long sung notes with a few quick detached ones between is still sung
        double tConn = 0, tAll = 0;
        auto linked = [&] (size_t k) { return (k < k1 && gap(k) <= 0.06) || (k > k0 && gap(k - 1) <= 0.06); };
        for (size_t k = k0; k <= k1; ++k) { const double d = std::min(dur(k), 2.0); tAll += d; if (linked(k) || dur(k) >= 0.5) tConn += d; }   // held notes sing too
        const bool lyric = conn * 10 >= (int) (n - 1) * 6 || tConn >= 0.6 * tAll || (medDur >= 0.6 && conn * 2 >= (int) (n - 1));
        Art base;
        if (lyric) base = lineRole && mono ? Art::Legato : Art::Sustain;
        else base = medDur < 0.35 ? shortFor(medIoi) : Art::Sustain;
        for (size_t k = k0; k <= k1; ++k) setOn(k, base);

        if (lyric) {
            // a sung phrase: its connected notes are slurred; a quick note you let go of is played plainly (not legato,
            // not clipped short) so the length you gave it is heard; only a run of 3 or more detached short notes is
            // played short
            for (size_t k = k0; k <= k1; ++k) if (!linked(k) && dur(k) < 0.35) setOn(k, Art::Sustain);
            // inside it, figures a player would detach whatever the patch: three or more quick repeated notes, or four or
            // more quick notes skipping (an arpeggio, with at least one leap of a 4th), are played short
            {
                auto quick = [&] (size_t k) { return k < k1 && ioi(k) < 0.3; };
                auto rep = [&] (size_t k) { return quick(k) && on[k + 1].top == on[k].top; };
                auto leap = [&] (size_t k) { return quick(k) && std::abs(on[k + 1].top - on[k].top) >= 3; };   // skips (an arpeggio)
                for (int pass = 0; pass < 2; ++pass) {
                    size_t r = k0;
                    while (r <= k1) {
                        auto f = [&] (size_t k) { return pass == 0 ? rep(k) : leap(k); };
                        if (!f(r)) { ++r; continue; }
                        size_t e = r; while (e <= k1 && f(e)) ++e;   // notes r..e
                        bool wide = pass == 0; for (size_t k = r; k < e; ++k) wide = wide || std::abs(on[k + 1].top - on[k].top) >= 5;
                        if (e - r + 1 >= (pass == 0 ? 3u : 4u) && wide) { std::vector<double> ii; for (size_t k = r; k < e; ++k) ii.push_back(ioi(k)); for (size_t k = r; k <= e; ++k) setOn(k, shortFor(median(ii))); }
                        r = e + 1;
                    }
                }
            }
            size_t r = k0;
            while (r <= k1) {
                size_t e = r;
                auto det = [&] (size_t k) { return dur(k) < 0.3 && (k < k1 ? gap(k) > 0.08 : (k > k0 && gap(k - 1) > 0.08)); };
                if (!det(r)) { ++r; continue; }
                while (e + 1 <= k1 && det(e + 1)) ++e;
                if (e - r + 1 >= 3) { std::vector<double> ii; for (size_t k = r; k <= e; ++k) ii.push_back(ioi(k)); for (size_t k = r; k <= e; ++k) setOn(k, shortFor(median(ii))); }
                r = e + 1;
            }
        } else {
            // a detached phrase: a quick stepwise run played connected is slurred; a long note among short ones is
            // held (accented if it is off the beat or louder); a clearly louder short note on the beat is accented
            if (lineRole && mono) {
                size_t r = k0;
                while (r <= k1) {
                    auto runNext = [&] (size_t k) { return k < k1 && gap(k) <= 0.06 && ioi(k) < 0.16 && std::abs(on[k + 1].top - on[k].top) <= 2; };
                    if (!runNext(r)) { ++r; continue; }
                    size_t e = r; while (e <= k1 && runNext(e)) ++e;   // e: the run's last note
                    if (e - r + 1 >= 4) for (size_t k = r; k <= e; ++k) setOn(k, Art::Legato);   // a slurred run
                    r = e + 1;
                }
            }
            for (size_t k = k0; k <= k1; ++k) {
                const Art cur = artOf(k);
                if (cur == Art::Legato) continue;
                const double frac = on[k].t - std::floor(on[k].t + 1e-9);
                if (medDur < 0.35 && dur(k) >= std::max(0.45, 2 * medDur)) {
                    const bool synco = frac > 0.05 && frac < 0.95;
                    setOn(k, accentFam && (synco || on[k].vel >= medVel + 15) ? Art::Marcato : Art::Sustain);
                } else if (accentFam && on[k].vel >= medVel + 18 && dur(k) < 0.6 && (frac < 0.05 || frac > 0.95)) setOn(k, Art::Marcato);
            }
        }
        k0 = k1 + 1;
    }
    // 4) no single-note flickers: one note against two neighbours that agree takes theirs (an accent stays)
    for (size_t k = 1; k + 1 < N; ++k) {
        const Art pa = artOf(k - 1), na = artOf(k + 1), ca = artOf(k);
        if (pa == Art::Auto || pa != na || ca == pa || ca == Art::Marcato) continue;
        if (on[k].si != on[k - 1].si || on[k].si != on[k + 1].si) continue;
        const bool longs = (pa == Art::Legato || pa == Art::Sustain) && (ca == Art::Legato || ca == Art::Sustain);
        const bool shorts = (pa == Art::Staccato || pa == Art::Spiccato) && (ca == Art::Staccato || ca == Art::Spiccato);
        if (longs || shorts) setOn(k, pa);
    }
    // 5) your notes Batuta reads as legato are held up to the next one, so the legato patch hears the connection
    //    (you may have let go early: the patch you played on doesn't decide how the phrase sounds)
    for (size_t k = 0; k + 1 < N; ++k) {
        if (artOf(k) != Art::Legato || artOf(k + 1) != Art::Legato || on[k].end < on[k + 1].t - 1e-9) continue;
        for (size_t i = on[k].a; i < on[k].b; ++i) if (open[i] && v[i].fromSketch && !v[i].lenMeant) v[i].len = std::max(v[i].len, on[k + 1].t - v[i].start);
    }
    (void) plan.byPhrase;
}

// ---------------------------------------------------------------- the whole arrangement
Arrangement arrange(const Song& s, const Plan& p) { return arrange(s, p, p.colour); }

// your Second voice and Counter-line (runs) lines always get an instrument: when a section's idea
// has no layer for them, Batuta picks one that suits the line's range and the section's mood
static void adoptOwnLines(const Song& s, const Plan& plan, int si, std::array<CellInfo, kParts>& cells, int ideaIndex, Colour colour) {
    const auto& sec = plan.sections[(size_t) si];
    const double t0 = s.barStart(sec.startBar), t1 = s.barStart(sec.endBar);
    const float energy = tweaked(plan, ideaIndex).energy;
    for (LineRole lr : {LineRole::SecondVoice, LineRole::Counter}) {
        const Role want = lr == LineRole::SecondVoice ? Role::SecondVoice : Role::Counter;
        std::vector<int> ps; double lenSum = 0;
        for (auto& l : s.lines) if (l.on && l.role == lr) for (auto& n : l.notes) if (n.start >= t0 - 1e-6 && n.start < t1 - 1e-6) { ps.push_back(n.pitch); lenSum += n.len; }
        if (ps.empty()) continue;
        bool has = false; for (auto& c : cells) has |= c.role == want;
        if (has) continue;
        std::sort(ps.begin(), ps.end());
        const int median = ps[ps.size() / 2];
        const bool fast = lenSum / (double) ps.size() < 0.4;   // runs
        std::vector<Family> melFam; for (int p = 0; p < kParts; ++p) if (cells[(size_t) p].role == Role::Melody) melFam.push_back(part(p).family);
        int best = -1; double bestScore = 1e9;
        // 1.9.2: only an instrument the section's idea names takes it (picking an idea never brings in others)
        std::array<bool, kParts> named {}; { const Idea si2 = sectionIdea(plan, sec); for (auto& l : si2.layers) for (int q : l.parts) if (q >= 0 && q < kParts) named[(size_t) q] = true; }
        for (int p = 0; p < kParts; ++p) {
            if (isDrum(p) || isPiano(p) || p == Ti || p == Gl || p >= Fr1) continue;
            if (!named[(size_t) p]) continue;
            if (!partOnAt(plan, si, p)) continue;                     // not in the ensemble
            if (sec.cells[(size_t) p].role != Role::Auto) continue;   // you chose what it does
            const Role r = cells[(size_t) p].role;
            if (r == Role::Melody || r == Role::Bass || r == Role::SecondVoice || r == Role::Counter || r == Role::AsWritten) continue;
            if (cells[(size_t) p].fromColour && r == Role::Rest) continue;   // the orchestra colour keeps it quiet
            { CellInfo probe; probe.role = Role::Harmony; probe.figure = Figure::Line; applyColour(probe, p, colour, tweaked(plan, ideaIndex)); if (probe.role == Role::Rest) continue; }
            const auto& d = part(p);
            const Family fam = d.family;
            double score = std::abs(median - (d.comfortLow + d.comfortHigh) / 2) / 6.0;
            if (median < d.comfortLow - 2 || median > d.comfortHigh + 2) score += 20;
            if (lr == LineRole::SecondVoice) { if (!melFam.empty() && fam == melFam.front()) score -= 6; }
            else {
                if (fam == Family::Strings) score -= 5;
                if (energy < 0.45 && fam == Family::Woodwind) score -= 4;
                if (p == Hp && fast && energy < 0.6) score -= 2;
                if (fam == Family::Brass) score += fast ? 8 : (energy > 0.8 ? -2 : 2);
            }
            if (r == Role::Rest) score -= 2; else if (r == Role::Harmony || r == Role::Pad) score += 1;
            if (score < bestScore) { bestScore = score; best = p; }
        }
        if (best < 0) continue;
        auto& c = cells[(size_t) best];
        c.role = want; c.figure = Figure::Line; c.art = Art::Auto; c.octave = 0; c.level = energy > 0.75 ? 3 : 2; c.fromColour = false;
        c.layer = lr == LineRole::SecondVoice ? "your Second voice line (Batuta added it)" : "your counter-line / runs (Batuta added it)";
    }
}

// the melody's phrases: a phrase ends at a rest of about a beat, at a long held note, or at a
// section edge; its peak is its highest note (the first time it gets there)
static std::vector<Arrangement::Phrase> findPhrases(const Song& s, const Plan& plan, const std::vector<SNote>& m) {
    std::vector<Arrangement::Phrase> out;
    size_t i = 0;
    while (i < m.size()) {
        size_t j = i;
        const int si = sectionAt(plan, s.barAt(m[i].start + 1e-6));
        while (j + 1 < m.size()) {
            const double gap = m[j + 1].start - (m[j].start + m[j].len);
            if (gap >= 0.9 || (m[j].len >= 1.9 && j > i + 2)) break;
            if (sectionAt(plan, s.barAt(m[j + 1].start + 1e-6)) != si) break;
            if (m[j + 1].start - m[i].start > 8 * s.barLen(0) + 1e-6) break;   // not longer than 8 bars
            ++j;
        }
        if (j >= i + 2 && m[j].start + m[j].len - m[i].start >= 2.0) {
            size_t top = i;
            for (size_t k = i; k <= j; ++k) if (m[k].pitch > m[top].pitch) top = k;
            Arrangement::Phrase ph; ph.start = m[i].start; ph.end = m[j].start + m[j].len;
            ph.peak = std::clamp(m[top].start + std::min(0.5, m[top].len * 0.5), ph.start + 0.25, ph.end - 0.25);
            out.push_back(ph);
        }
        i = j + 1;
    }
    return out;
}

// into a much bigger section: a suspended cymbal swell, a timpani roll, a harp glissando, on the
// instruments that are free in that last bar (never one you told to rest, never over your own notes)
static void addFills(const Song& s, const Plan& plan, Arrangement& A) {
    auto playsIn = [&] (int p, double a, double z) { for (auto& n : A.parts[(size_t) p]) if (n.start < z - 1e-6 && n.start + n.len > a + 1e-6) return true; return false; };
    for (size_t si = 0; si + 1 < plan.sections.size(); ++si) {
        const auto& sec = plan.sections[si];
        const auto& nxt = plan.sections[si + 1];
        if (nxt.transIn != 0) continue;   // you chose the transition into it
        const float e0 = tweaked(plan, sec.idea).energy, e1 = tweaked(plan, nxt.idea).energy;
        const float jump = e1 - e0;
        if (jump < 0.2f || sec.endBar - sec.startBar < 2) continue;
        {   // 1.29: a section playing exactly what you wrote ("As it is"): nothing added in it (your chord rests alone)
            bool asWritten = false;
            if (si < A.cells.size()) for (int p = 0; p < kParts; ++p) asWritten |= A.cells[si][(size_t) p].role == Role::AsWritten;
            if (asWritten) continue;
        }
        const int b = sec.endBar - 1;
        const double bs = s.barStart(b), be = s.barStart(b + 1), beat = s.beatLen(b);
        const double ns = s.barStart(nxt.startBar), nz = s.barStart(std::min(nxt.endBar, s.bars));
        auto freeHere = [&] (int p) {
            if (!partOnAt(plan, (int) si, p)) return false;                            // not in the ensemble
            if (!playsIn(p, ns, nz)) return false;                                 // 1.9.2: only an instrument the next section's idea plays
            if (sec.cells[(size_t) p].role == Role::Rest) return false;           // you said rest
            if (plan.editAt(p, b, plan.editsSecond) != nullptr) return false;   // your notes in that bar
            if (si < A.cells.size() && A.cells[si][(size_t) p].role == Role::AsWritten) return false;
            return !playsIn(p, bs, be);
        };
        const bool drumsNext = playsIn(Cy, ns, nz) || playsIn(Ti, ns, nz) || playsIn(Bd, ns, nz) || playsIn(Sn, ns, nz);
        const orch::Chord* nc = nullptr;
        if (const ChordSpan* c = s.chordAt(ns + 1e-3); c && c->chord.valid()) nc = &c->chord;
        int added = 0;
        if (drumsNext && freeHere(Cy)) {   // a suspended cymbal growing into the downbeat
            PNote n; n.start = std::max(bs, be - 4 * beat); n.len = be - n.start; n.pitch = part(Cy).hits[2]; n.vel = 72; n.art = Art::Roll;
            A.parts[Cy].push_back(n); A.fills.push_back({Cy, b, "a cymbal swell into the next section"}); ++added;
        }
        if (drumsNext && jump >= 0.3f && freeHere(Ti) && nc) {   // timpani roll on the next chord's root
            int r = nc->root; while (r < part(Ti).comfortLow) r += 12; while (r > part(Ti).comfortHigh) r -= 12;
            PNote n; n.start = std::max(bs, be - 2 * beat); n.len = be - n.start; n.pitch = r; n.vel = 70; n.art = Art::Roll;
            A.parts[Ti].push_back(n); A.fills.push_back({Ti, b, "a timpani roll into the next section"}); ++added;
        }
        if ((added == 0 || jump >= 0.35f) && freeHere(Hp) && nc && plan.colour != Colour::Dark) {   // a harp glissando up the next chord
            auto pcs = orch::chordPcs(*nc);
            std::vector<int> ps;
            for (int p = 43; p <= 88; ++p) if (std::find(pcs.begin(), pcs.end(), p % 12) != pcs.end()) ps.push_back(p);
            const int cnt = std::min<int>((int) ps.size(), 12);
            const size_t off = ps.size() - (size_t) cnt;
            for (int k = 0; k < cnt; ++k) {
                PNote n; n.len = beat / cnt; n.start = be - beat + k * n.len; n.pitch = ps[off + (size_t) k]; n.vel = 60 + k * 2;
                A.parts[Hp].push_back(n);
            }
            if (cnt > 0) A.fills.push_back({Hp, b, "a harp glissando into the next section"});
        }
    }
    for (auto& v : A.parts) std::sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start; });
}

const std::vector<Ensemble>& ensembles() {
    static const std::vector<Ensemble> e = {
        {"Full orchestra", "Everyone: strings, woodwinds, brass, percussion, harp, pianos", {}},
        {"String orchestra", "Violins I and II, violas, cellos, basses (and harp)", {V1, V2, Va, Vc, Cb, Hp}},
        {"String quartet", "Two violins, a viola and a cello: intimate, every line clear", {V1, V2, Va, Vc}},
        {"Chamber orchestra", "Strings, a pair of each woodwind, horns, harp: light and classical", {Fl, Ob, Cl, Bn, Hn, V1, V2, Va, Vc, Cb, Hp}},
        {"Woodwind quintet", "Flute, oboe, clarinet, bassoon and horn", {Fl, Ob, Cl, Bn, Hn}},
        {"Brass ensemble", "Horns, trumpets, trombones, tuba and timpani", {Hn, Tp, Tb, Tu, Ti}},
        {"Winds and brass", "A wind band: woodwinds, brass, timpani and drums", {Picc, Fl, Ob, Cl, Bn, BCl, Cbn, Hn, Tp, Tb, Tu, Ti, Bd, Sn, Cy}},   // 1.69.4: with the bass clarinet and the contrabassoon
        {"Strings and piano", "The strings with a piano: film and ballad", {V1, V2, Va, Vc, Cb, Pn1}},
        {"Piano trio", "Piano, violin and cello", {Pn1, V1, Vc}},
        {"Epic hybrid", "Strings, brass, choir and big drums (no woodwinds)", {Hn, Tp, Tb, Tu, Ti, V1, V2, Va, Vc, Cb, Bd, Cy, Tm, Fr2}}};
    return e;
}

void applyEnsemble(Plan& plan, int i) {   // 1.20: the one place an ensemble is chosen (Orchestra, the host's knob, the tests)
    if (i < 0 || i >= (int) ensembles().size()) return;
    plan.ensemble = i;
    const auto& ps = ensembles()[(size_t) i].parts;
    if (ps.empty()) { std::array<bool, kParts> keep = plan.partOn; plan.allOn(); for (int p = kParts182; p < kParts; ++p) plan.partOn[(size_t) p] = keep[(size_t) p]; }   // 1.82: the new instruments stay as you set them
    else { plan.partOn.fill(false); for (int p : ps) plan.partOn[(size_t) p] = true; }
    plan.joinLive.fill(false);   // switched on while trying ideas: the ensemble decides again
}
// the ensemble you picked has nobody for a job the idea needs (the tune, the bass, the chords...):
// the best player you have takes it, by range (the tune up high, the bass down low)
static bool soloEnsemble(const Plan& plan, int si);
static void coverRoles(const Song& s, const Plan& plan, int si, std::array<CellInfo, kParts>& cells, Colour colour) {
    bool allOn = true; for (int p = 0; p < kParts; ++p) allOn &= partOnAt(plan, si, p);   // 1.19: the section's own ensemble
    if (allOn) return;
    Plan full = plan; { auto keep = plan.partOn; full.allOn(); for (int p = kParts182; p < kParts; ++p) full.partOn[(size_t) p] = keep[(size_t) p]; }
    for (auto& sx : full.sections) sx.ensembleSec = -2;
    std::array<CellInfo, kParts> want;
    for (int p = 0; p < kParts; ++p) want[(size_t) p] = resolveCell(full, s, si, p, colour);
    auto has = [&] (Role r) { for (int p = 0; p < kParts; ++p) if (cells[(size_t) p].role == r && !(r == Role::Rhythm && (isDrum(p) || p == Ti))) return true; return false; };   // 1.9.5: the drums' pattern isn't the stabs
    // 1.69.11: only a job of an instrument that is OFF here needs covering. The timpani you put on the rhythm (on, and
    // playing it) counted as a missing rhythm, so a free player (the bassoon) took the stabs too: your report of 1 Dec
    auto source = [&] (Role r) -> const CellInfo* { for (int p = 0; p < kParts; ++p) if (want[(size_t) p].role == r && !isDrum(p) && !partOnAt(plan, si, p)) return &want[(size_t) p]; return nullptr; };
    auto centre = [] (int p) { return (part(p).comfortLow + part(p).comfortHigh) / 2; };
    // 1.69.11: an instrument you put on Rest yourself stays resting: it never takes or doubles another's job
    auto restedByYou = [&] (int p) { return si >= 0 && si < (int) plan.sections.size() && plan.sections[(size_t) si].cells[(size_t) p].role == Role::Rest; };
    for (Role r : {Role::Melody, Role::Bass, Role::Harmony, Role::Pad, Role::Rhythm, Role::SecondVoice, Role::Counter}) {   // 1.9.4: held chords (pads) too; 1.9.5: and the stabs
        if (has(r)) continue;
        if (r == Role::Rhythm && (has(Role::Harmony) || has(Role::Pad))) {   // the stabs only where the chords aren't there already, or there's a free player
            bool free = false; for (int p = 0; p < kParts; ++p) free |= partOnAt(plan, si, p) && !isDrum(p) && p != Ti && p != Gl && cells[(size_t) p].role == Role::Rest && !restedByYou(p);
            if (!free) continue;
        }
        if ((r == Role::Pad && has(Role::Harmony)) || (r == Role::Harmony && has(Role::Pad))) continue;   // the chords are there either way
        const CellInfo* src = source(r);
        if (!src) continue;
        // who can take it: players with nothing to do, then (for the tune and the bass) one of several on the chords
        std::vector<int> cand;
        for (int p = 0; p < kParts; ++p) if (partOnAt(plan, si, p) && !isDrum(p) && p != Ti && p != Gl && cells[(size_t) p].role == Role::Rest && !restedByYou(p)) cand.push_back(p);
        if (cand.empty() && (r == Role::Melody || r == Role::Bass || r == Role::SecondVoice)) {
            // the tune matters more than a counter-line or a colour; the chords give up a player when they have two or more
            for (int p = 0; p < kParts; ++p) if (!isDrum(p) && partOnAt(plan, si, p) && (cells[(size_t) p].role == Role::Counter || cells[(size_t) p].role == Role::Colour)) cand.push_back(p);
            int chords = 0; for (int p = 0; p < kParts; ++p) chords += cells[(size_t) p].role == Role::Harmony || cells[(size_t) p].role == Role::Pad;
            if (cand.empty() && chords >= 2) for (int p = 0; p < kParts; ++p) if (!isDrum(p) && partOnAt(plan, si, p) && (cells[(size_t) p].role == Role::Harmony || cells[(size_t) p].role == Role::Pad)) cand.push_back(p);
            // 1.9.5: and the stabs give one up when there are two or more (a string quartet on a stabbing idea still has the tune and the bass)
            int stabs = 0; for (int p = 0; p < kParts; ++p) stabs += !isDrum(p) && partOnAt(plan, si, p) && cells[(size_t) p].role == Role::Rhythm;
            if (cand.empty() && stabs >= 2) for (int p = 0; p < kParts; ++p) if (!isDrum(p) && partOnAt(plan, si, p) && cells[(size_t) p].role == Role::Rhythm) cand.push_back(p);
        }
        if (cand.empty() && r == Role::Rhythm) {   // 1.9.5: no accompaniment at all: one of two or more on the tune gives it up
            int tunes = 0; for (int p = 0; p < kParts; ++p) tunes += partOnAt(plan, si, p) && cells[(size_t) p].role == Role::Melody;
            if (tunes >= 2) { int low = -1; for (int p = 0; p < kParts; ++p) if (cells[(size_t) p].role == Role::Melody && partOnAt(plan, si, p) && !isDrum(p) && (low < 0 || part(p).comfortHigh < part(low).comfortHigh)) low = p; if (low >= 0) cand.push_back(low); }
        }
        if (cand.empty() && (r == Role::Harmony || r == Role::Pad)) {   // 1.9.4: the chords matter more than a colour or a counter-line;
            for (int p = 0; p < kParts; ++p) if (!isDrum(p) && partOnAt(plan, si, p) && (cells[(size_t) p].role == Role::Counter || cells[(size_t) p].role == Role::Colour)) cand.push_back(p);
            int tunes = 0; for (int p = 0; p < kParts; ++p) tunes += cells[(size_t) p].role == Role::Melody;   // and with two or more on the tune, one gives it up
            if (cand.empty() && tunes >= 2) { int low = -1; for (int p = 0; p < kParts; ++p) if (cells[(size_t) p].role == Role::Melody && partOnAt(plan, si, p) && (low < 0 || part(p).comfortHigh < part(low).comfortHigh)) low = p; if (low >= 0) cand.push_back(low); }
            // and with two or more instruments on the stabs, the lower one keeps the chords moving instead
            int stabs = 0; for (int p = 0; p < kParts; ++p) stabs += !isDrum(p) && partOnAt(plan, si, p) && cells[(size_t) p].role == Role::Rhythm;
            if (cand.empty() && stabs >= 2) { int low = -1; for (int p = 0; p < kParts; ++p) if (!isDrum(p) && partOnAt(plan, si, p) && cells[(size_t) p].role == Role::Rhythm && (low < 0 || centre(p) < centre(low))) low = p; if (low >= 0) cand.push_back(low); }
        }
        if (cand.empty()) continue;
        // 1.4: the nearest thing to the instrument that would have played it: the same family first (a horn's tune goes to
        // the trombone or the cellos before the celesta), then the register; keyboards, harp and the free slots last
        int from = -1; for (int p = 0; p < kParts; ++p) if (&want[(size_t) p] == src) from = p;
        auto score = [&] (int p) {
            double sc = 0;
            if (from >= 0) {
                const Family ff = part(from).family, pf = part(p).family;
                if (pf == ff) sc += 60;
                else if ((ff == Family::Brass && pf == Family::Strings) || (ff == Family::Woodwind && pf == Family::Strings) || (ff == Family::Strings && (pf == Family::Woodwind || pf == Family::Brass))) sc += 30;
                sc -= std::abs(centre(p) - centre(from)) * 0.8;
            }
            if (part(p).family == Family::Keys || p == Fr1 || p == Fr2) sc -= 40;
            if (r == Role::Melody) sc += centre(p) * 0.15;
            if (r == Role::Bass) sc -= centre(p) * 0.9;   // 1.9.4: the bass goes to the lowest player (the tuba, not the horn)
            if (r == Role::SecondVoice || r == Role::Counter) sc -= std::abs(centre(p) - 64) * 0.15;
            return sc;
        };
        int best = cand[0];
        for (int p : cand) if (score(p) > score(best)) best = p;
        auto& c = cells[(size_t) best];
        const int lvl = c.level;
        c = *src; c.level = std::max(lvl, src->level);
        c.fromColour = false;
        c.layer = std::string("takes the ") + roleName(r) + " (not in this ensemble)";
        // the melody goes to an octave the player has
        if (r == Role::Melody || r == Role::Bass) c.octave = 0;
    }
    // 1.9.4: everyone you put in the ensemble plays: a player left with nothing doubles the chords (or the tune)
    const CellInfo* chordSrc = nullptr;
    for (int p = 0; p < kParts && !chordSrc; ++p) if (!isDrum(p) && (cells[(size_t) p].role == Role::Harmony || cells[(size_t) p].role == Role::Pad)) chordSrc = &cells[(size_t) p];
    if (!chordSrc) chordSrc = source(Role::Harmony); if (!chordSrc) chordSrc = source(Role::Pad);
    for (int p = 0; p < kParts && !chordSrc; ++p) if (!isDrum(p) && p != Ti && cells[(size_t) p].role == Role::Rhythm) chordSrc = &cells[(size_t) p];   // 1.9.5: or the stabs
    const CellInfo* tuneSrc = nullptr;
    for (int p = 0; p < kParts && !tuneSrc; ++p) if (!isDrum(p) && cells[(size_t) p].role == Role::Melody) tuneSrc = &cells[(size_t) p];
    bool anyPlays = false; for (int p = 0; p < kParts; ++p) anyPlays |= cells[(size_t) p].role != Role::Rest;
    if (!anyPlays) return;
    // 1.20: only in an ensemble you chose (a quartet, a quintet, a chamber orchestra): with the orchestra nearly whole
    // (one or two instruments switched off), the players an idea leaves out rest as it wrote (before, a dozen
    // instruments doubled a cello lead)
    int onCount = 0; for (int p = 0; p < kParts; ++p) onCount += partOnAt(plan, si, p) && !isDrum(p) && p != Ti && p != Gl;
    if (onCount > 11) return;
    for (int p = 0; p < kParts; ++p) {
        if (!partOnAt(plan, si, p) || isDrum(p) || p == Ti || p == Gl || cells[(size_t) p].role != Role::Rest || restedByYou(p)) continue;
        if (want[(size_t) p].role != Role::Rest) continue;   // the idea rests it here on purpose
        const CellInfo* src = chordSrc ? chordSrc : tuneSrc;
        if (!src) continue;
        const CellInfo copy = *src; auto& c = cells[(size_t) p];
        const int lvl = c.level; c = copy; c.level = std::max(lvl, copy.level); c.fromColour = false; c.octave = 0;
        c.layer = std::string("doubles the ") + roleName(copy.role) + " (everyone in this ensemble plays)";
    }
}

// a line you gave its own instrument: that instrument plays it exactly as written (notes outside its
// range stay silent); the instruments that would have played that line in the idea rest there
static void applyPlayers(const Song& s, const Plan& plan, int si, std::array<CellInfo, kParts>& cells) {
    const auto& sec = plan.sections[(size_t) si];
    const double t0 = s.barStart(sec.startBar), t1 = s.barStart(sec.endBar);
    for (int li = 0; li < (int) s.lines.size(); ++li) {
        const auto& l = s.lines[(size_t) li];
        if (!l.on || l.player < 0 || l.player >= kParts || l.role == LineRole::Flourish) continue;
        if (!partOnAt(plan, si, l.player)) continue;   // 1.20: its instrument isn't in the ensemble here: the idea's players take the line
        { const Role mine = sec.cells[(size_t) l.player].role;   // 1.86.2: you gave that instrument another job on its card here: the card wins
          if (mine != Role::Auto && mine != Role::Rest && mine != Role::AsWritten) continue; }   // (your report of 11:10: the cello's new role did nothing)
        bool has = false; for (auto& n : l.notes) if (n.start >= t0 - 1e-6 && n.start < t1 - 1e-6) { has = true; break; }
        if (!has) continue;
        const bool solo = l.role == LineRole::Melody || l.role == LineRole::SecondVoice || l.role == LineRole::Counter || l.role == LineRole::Bass;
        if (solo) for (int q = 0; q < kParts; ++q) {
            if (q == l.player) continue;
            if (auto it = sec.orchOn.find(q); it != sec.orchOn.end() && it->second == 1) continue;   // 1.80: you switched it on in the Mixer: it plays its job with your voice (doubles it)
            if (sec.cells[(size_t) q].role != Role::Auto && sec.cells[(size_t) q].role != Role::Rest) continue;   // 1.86.2: you gave it this job on its card: it doubles your line (your report of 10:56: the horn made Melody played nothing)
            const Role r = cells[(size_t) q].role;
            const bool same = (l.role == LineRole::Melody && r == Role::Melody) || (l.role == LineRole::SecondVoice && r == Role::SecondVoice)
                           || (l.role == LineRole::Counter && r == Role::Counter) || (l.role == LineRole::Bass && r == Role::Bass);
            if (same) { cells[(size_t) q].role = Role::Rest; cells[(size_t) q].layer = "rests: your " + l.name + " is on the " + part(l.player).name; }
        }
        auto& c = cells[(size_t) l.player];
        if (l.orchRole >= 0 && c.role == Role::AsWritten && c.line >= 0 && c.line < (int) s.lines.size() && c.line != li) {
            // 1.80: an instrument on your tune and on other voices: the tune, or (its own track while its second track plays the tune) the others
            const auto& pv = s.lines[(size_t) c.line];
            if (pv.player == l.player && pv.orchRole >= 0) {
                const bool pt = pv.orchRole == (int8_t) LineRole::Melody, nt = l.orchRole == (int8_t) LineRole::Melody;
                if (pt != nt && pt == !plan.rhythmWins) continue;
            }
        }
        c.role = Role::AsWritten; c.line = li; c.octave = 0;
        c.layer = "your " + l.name + " (you chose this instrument)";
        if (l.orchRole >= 0 && !c.artUser) c.art = Art::Auto;   // 1.80: your orchestration's notes: articulations from how they move (8ths short, a tune legato), not the idea's
    }
}

// ---------------------------------------------------------------- 1.2 Flourish
// Decoration in front of the music, neither the melody nor the accompaniment: runs into a phrase,
// scales through a long note, a harp sweep, sparkle, trills, brass rips. Batuta writes it from your
// tune and chords, in the key, where the music leaves room; or it plays your own Flourish line.
const std::vector<Flourish>& builtInFlourishes() {
    static const std::vector<Flourish> v = {
        {"Rushing scales", "Fast scales up into each phrase: the horns sing, the strings rush", FlourishKind::RushingScales, 0, 1},
        {"Woodwind runs", "Quick scales fill the tune's long notes, from one note of the tune to the next", FlourishKind::WoodwindRuns, 1, 2},
        {"Harp glissando", "A sweep up into the next section", FlourishKind::HarpGliss, 4, 4},
        {"Sparkle", "Quick high arpeggios on the tune's long notes (celesta, glockenspiel)", FlourishKind::Sparkle, 1, 4},
        {"Trills", "A trill where the tune holds, an octave up", FlourishKind::Trills, 1, 2},
        {"Brass rips", "Horns rip up into the downbeat of the section", FlourishKind::BrassRips, 2, 3},
    };
    return v;
}
const char* flourishWhereName(int w) {
    static const char* n[] = {"Into each phrase", "On the tune's long notes", "Section starts", "All the time", "Section ends"};
    return n[std::clamp(w, 0, 4)];
}
const char* flourishByName(int b) {
    static const char* n[] = {"Its own instruments", "Strings", "Woodwinds", "Brass", "Colours", "Your choice"};
    return n[std::clamp(b, 0, 5)];
}
// the instruments a section's flourish is played by (never the ones playing its tune)
std::vector<int> flourishPartsFor(const Plan& plan, int si, const std::array<CellInfo, kParts>* cells) {
    std::vector<int> v;
    if (si < 0 || si >= (int) plan.sections.size()) return v;
    const auto& sec = plan.sections[(size_t) si];
    if (sec.flourish < 0 || sec.flourish >= (int) builtInFlourishes().size()) return v;
    const auto& f = builtInFlourishes()[(size_t) sec.flourish];
    int by = sec.flourishBy == 0 ? f.by : sec.flourishBy;
    if (f.kind == FlourishKind::HarpGliss && sec.flourishBy == 0) v = {Hp};
    else if (f.kind == FlourishKind::Sparkle && sec.flourishBy == 0) v = {Fr1, Gl};
    else if (f.kind == FlourishKind::Trills && sec.flourishBy == 0) v = {Fl};
    else if (by == 1) v = {V1, V2};
    else if (by == 2) v = {Fl, Cl};
    else if (by == 3) v = {Hn, Tp};
    else if (by == 4) v = {Fr1, Gl, Hp};
    else v = sec.flourishParts;
    v.erase(std::remove_if(v.begin(), v.end(), [&] (int p) { return p < 0 || p >= kParts || !partOnAt(plan, si, p); }), v.end());   // 1.16: an instrument switched off never plays a flourish either
    if (cells != nullptr) v.erase(std::remove_if(v.begin(), v.end(), [&] (int p) {
        const Role r = (*cells)[(size_t) p].role;
        return r == Role::Melody || r == Role::SecondVoice || r == Role::Counter || r == Role::Countermelody;
    }), v.end());
    return v;
}
static std::vector<int> fallbackFlourish(const Plan& plan, int section);
static void addFlourishes(const Song& s, const Plan& plan, Arrangement& A) {
    // your tune: the top note at each moment
    std::vector<SNote> tune;
    for (auto& l : s.lines) if (l.on && l.role == LineRole::Melody) tune.insert(tune.end(), l.notes.begin(), l.notes.end());
    std::sort(tune.begin(), tune.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start || (a.start == b.start && a.pitch > b.pitch); });
    { std::vector<SNote> top; for (auto& n : tune) if (top.empty() || n.start > top.back().start + 1e-3) top.push_back(n); tune = top; }
    std::vector<SNote> mine;   // your own Flourish line
    for (auto& l : s.lines) if (l.on && l.role == LineRole::Flourish) mine.insert(mine.end(), l.notes.begin(), l.notes.end());
    const double secPerBeat = 60.0 / std::max(20.0, s.bpm);
    auto chordAt = [&] (double t) -> std::vector<int> { for (auto& c : s.chords) if (t >= c.start - 1e-6 && t < c.end - 1e-6) return orch::chordPcs(c.chord); return {}; };
    for (int si = 0; si < (int) plan.sections.size() && si < (int) A.cells.size(); ++si) {
        const auto& sec = plan.sections[(size_t) si];
        const double a = s.barStart(sec.startBar), z = s.barStart(sec.endBar);
        bool anyMine = false; for (auto& n : mine) if (n.start >= a - 1e-6 && n.start < z - 1e-6) { anyMine = true; break; }
        const bool chosen = sec.flourish >= 0 && sec.flourish < (int) builtInFlourishes().size();
        if (!chosen && !anyMine) continue;
        const auto& f = builtInFlourishes()[(size_t) (chosen ? sec.flourish : 0)];
        auto parts = flourishPartsFor(plan, si, &A.cells[(size_t) si]);
        if (!chosen) {   // your own flourish line with no flourish picked: the violins (or who you chose), never the tune's
            Section tmp = sec; tmp.flourish = 0; if (tmp.flourishBy == 0) tmp.flourishBy = 1;
            Plan p2 = plan; p2.sections = {tmp};   // 1.20: with the song's ensemble (before: everyone counted as on, so the violins played it in a woodwind quintet)
            parts = flourishPartsFor(p2, 0, &A.cells[(size_t) si]);
            if (parts.empty() && anyMine) for (int q : fallbackFlourish(plan, si)) { const Role r = A.cells[(size_t) si][(size_t) q].role; if (r != Role::Melody && r != Role::SecondVoice && r != Role::Counter) parts.push_back(q); }
        }
        if (parts.empty()) continue;
        const auto sc = scaleOf(s, sec.startBar);
        const int where = sec.flourishWhere >= 0 ? sec.flourishWhere : f.where;
        const float energy = sectionTweaked(plan, (int) si, sec.idea).energy;
        const int vel = std::clamp((int) std::lround(52 + 48 * energy), 36, 112);
        // the notes, at one octave; each instrument plays them in its own range
        std::vector<PNote> out;
        auto note = [&] (double st, double len, int pitch, int v, Art art) { PNote n; n.start = st; n.len = len; n.pitch = pitch; n.vel = std::clamp(v, 1, 127); n.art = art; n.artAuto = false; n.flourish = true; out.push_back(n); };
        std::vector<std::pair<double, double>> spans;   // where the flourish plays (the instruments leave what else they play there)
        std::vector<SNote> yours; for (auto& n : mine) if (n.start >= a - 1e-6 && n.start < z - 1e-6) yours.push_back(n);
        if (!yours.empty()) {   // your own flourish line: exactly what you wrote
            for (auto& n : yours) { note(n.start, n.len, n.pitch, n.vel, Art::Auto); spans.push_back({n.start, n.start + n.len}); }
        } else {
            const double step = s.bpm <= 104 ? 0.125 : 0.25;   // 32nds at slower tempos, 16ths faster
            std::vector<SNote> inSec; for (auto& n : tune) if (n.start >= a - 1e-6 && n.start < z - 1e-6) inSec.push_back(n);
            // where: [from, to) and the tune note it leads to (or rides on)
            struct Spot { double from, to; int pitch; };
            std::vector<Spot> spots;
            if (where == 0) {   // into each phrase: before a tune note that follows a gap (or starts the section)
                for (size_t i = 0; i < inSec.size(); ++i) {
                    const double prevEnd = i == 0 ? -1e9 : inSec[i - 1].start + inSec[i - 1].len;
                    if (i == 0 || inSec[i].start - prevEnd >= 0.45 || inSec[i].start - inSec[i - 1].start >= 2.9) {
                        const double len = std::min(1.0, std::max(0.5, i == 0 ? 1.0 : inSec[i].start - inSec[i - 1].start - 0.25));
                        if (inSec[i].start - len >= a - 1.0) spots.push_back({inSec[i].start - len, inSec[i].start, inSec[i].pitch});
                    }
                }
            } else if (where == 1) {   // on the tune's long notes
                for (auto& n : inSec) if (n.len >= 1.4) spots.push_back({n.start + 0.5, std::min(n.start + n.len, n.start + 0.5 + 2.0), n.pitch});
            } else if (where == 2) {   // into the section
                const int p = inSec.empty() ? 72 : inSec.front().pitch;
                spots.push_back({std::max(0.0, a - 1.0), std::max(a, 0.0) + (a < 1.0 ? 1.0 : 0.0), p});
            } else if (where == 3) {   // all the time: wave after wave, a beat each
                for (double t = a; t < z - 1e-6; t += 1.0) { int p = 72; for (auto& n : inSec) if (n.start <= t + 1e-6) p = n.pitch; spots.push_back({t, std::min(z, t + 1.0), p}); }
            } else {   // section ends: into what's next
                int p = 72; for (auto& n : tune) if (n.start >= z - 1e-6) { p = n.pitch; break; }
                spots.push_back({z - 1.0, z, p});
            }
            int wave = 0;
            for (auto& sp : spots) {
                if (sp.to - sp.from < step * 2) continue;
                const int count = std::max(2, (int) std::lround((sp.to - sp.from) / step));
                const auto pcs = chordAt(sp.from + 1e-3);
                switch (f.kind) {
                    case FlourishKind::RushingScales: case FlourishKind::WoodwindRuns: {
                        // a scale up to the note (into a phrase) or around it (on long notes, all the time)
                        const bool up = where != 3 || wave % 2 == 0;
                        const int target = sp.pitch + (where == 1 || where == 3 ? 12 : 0);
                        int p = moveInScale(sc, target, up ? -count : count);
                        for (int k = 0; k < count; ++k) {
                            note(sp.from + k * step, step * 0.95, p, vel - 14 + 14 * k / std::max(1, count - 1), Art::Legato);
                            p = moveInScale(sc, p, up ? 1 : -1);
                        }
                        ++wave; break;
                    }
                    case FlourishKind::HarpGliss: {   // up two octaves in the scale
                        const double st = (sp.to - sp.from) / 15.0;
                        int p = moveInScale(sc, sp.pitch - 24, 0);
                        for (int k = 0; k < 15; ++k) { note(sp.from + k * st, std::max(0.25, sp.to - (sp.from + k * st)), p, vel - 10 + k, Art::Auto); p = moveInScale(sc, p, 1); }
                        break;
                    }
                    case FlourishKind::Sparkle: {   // the chord's tones, quick and high, up and back
                        std::vector<int> lad;
                        for (int q = sp.pitch + 12; q < sp.pitch + 36 && lad.size() < 6; ++q) if (pcs.empty() ? std::find(sc.begin(), sc.end(), q % 12) != sc.end() : std::find(pcs.begin(), pcs.end(), q % 12) != pcs.end()) lad.push_back(q);
                        if (lad.empty()) break;
                        const double st = std::max(0.25, step * 2);
                        for (int k = 0; sp.from + k * st < sp.to - 1e-6; ++k) { const int i = k % (2 * (int) lad.size() - 2 > 0 ? 2 * (int) lad.size() - 2 : 1); const int j = i < (int) lad.size() ? i : 2 * (int) lad.size() - 2 - i; note(sp.from + k * st, st * 1.8, lad[(size_t) std::clamp(j, 0, (int) lad.size() - 1)], vel - 12, Art::Auto); }
                        break;
                    }
                    case FlourishKind::Trills: {   // the note and the one above it in the scale, quickly, an octave up
                        const int lo = sp.pitch + 12, hi = moveInScale(sc, lo, 1);
                        const double st = std::max(0.125, step);
                        for (int k = 0; sp.from + k * st < sp.to - 1e-6; ++k) note(sp.from + k * st, st * 0.95, k % 2 ? hi : lo, vel - 16, Art::Legato);
                        break;
                    }
                    case FlourishKind::BrassRips: {   // a quick rip up into a strong chord tone on the beat
                        int top = sp.pitch - 12; if (!pcs.empty()) { for (int q = top; q < top + 12; ++q) if (std::find(pcs.begin(), pcs.end(), q % 12) != pcs.end()) { top = q; break; } }
                        const double st = 0.0625;
                        for (int k = 0; k < 5; ++k) note(sp.to - (5 - k) * st, st * 0.9, moveInScale(sc, top, k - 5), vel - 20 + 4 * k, Art::Auto);
                        note(sp.to, 0.5, top, std::min(127, vel + 14), Art::Marcato);
                        break;
                    }
                    default: break;
                }
                spans.push_back({sp.from, f.kind == FlourishKind::BrassRips ? sp.to + 0.5 : sp.to});
            }
        }
        (void) secPerBeat;
        if (out.empty()) continue;
        // each instrument: it leaves what else it plays where the flourish plays, then plays it in its range
        for (size_t k = 0; k < parts.size(); ++k) {
            const int p = parts[k];
            auto& v = A.parts[(size_t) p];
            v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& n) {
                for (auto& sp : spans) if (n.start < sp.second - 1e-6 && n.start + n.len > sp.first + 1e-6) return true;
                return false;
            }), v.end());
            const auto& d = part(p);
            int shift = 0;   // one octave move for the whole flourish, into the instrument's range
            { int lo = 127, hi = 0; for (auto& n : out) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
              while (lo + shift < d.low && hi + shift + 12 <= d.high) shift += 12;
              while (hi + shift > d.high && lo + shift - 12 >= d.low) shift -= 12;
              if (k > 0 && parts.size() > 1 && hi + shift + 12 <= d.high && d.family == part(parts[0]).family && p != parts[0]) shift += 0; }
            for (auto n : out) { n.pitch += shift; if (n.pitch < d.low || n.pitch > d.high) continue; v.push_back(n); }
            std::sort(v.begin(), v.end(), [] (const PNote& x, const PNote& y) { return x.start < y.start || (x.start == y.start && x.pitch < y.pitch); });
        }
    }
}

// 1.9.8 Mixer: each track's owner and group as it really plays (after the ensemble, the colour, your own lines)
static void finishMix(const Song& s, const Plan& plan, int si, std::array<CellInfo, kParts>& cells) {
    const int own = si >= 0 && si < (int) plan.sections.size() ? plan.sections[(size_t) si].idea : -1;
    for (int p = 0; p < kParts; ++p) {
        auto& c = cells[(size_t) p];
        if (c.role == Role::Rest) { c.mixIdea = c.mixGroup = -1; continue; }
        bool tune = tuneRole(c.role);
        if (c.role == Role::AsWritten && c.line >= 0 && c.line < (int) s.lines.size()) { const auto lr = s.lines[(size_t) c.line].orchRole >= 0 ? (LineRole) s.lines[(size_t) c.line].orchRole : s.lines[(size_t) c.line].role;   // 1.80: your orchestration: its voice's job (a tune doubled on another instrument is the tune too)
            tune = lr == LineRole::Melody || lr == LineRole::SecondVoice || lr == LineRole::Counter; }
        // 1.59: an instrument you gave a tune's job (a clarinet added to the second voice) follows the LEAD idea's faders when
        // the section has one: it plays with the lead. Before, it followed the rhythm idea, so the lead's fader didn't move it
        if (c.mixIdea < 0) {
            const bool leadOn = si >= 0 && si < (int) plan.sections.size() && plan.sections[(size_t) si].lead >= 0 && plan.sections[(size_t) si].lead < ideaCount(plan) && plan.sections[(size_t) si].lead != own;
            c.mixIdea = tune && leadOn ? plan.sections[(size_t) si].lead : own;
        }
        c.mixGroup = isPiano(p) ? 2 : percPart(p) ? 3 : tune ? 1 : 0;
        if (si >= 0 && si < (int) plan.sections.size()) {   // 1.82.5: the group you gave it (its dot): Rhythm, Melody (and Flourish) on LEAD, Percussion
            const int gsel = plan.sections[(size_t) si].cells[(size_t) p].group;
            if (gsel >= 0) c.mixGroup = gsel == 0 ? 0 : gsel == 3 ? 3 : 1;
            if (gsel >= 0 && (plan.sections[(size_t) si].groupOff & (1 << gsel)) != 0) { c.role = Role::Rest; c.mixIdea = c.mixGroup = -1; }   // its light is off here
        }
    }
}
std::array<CellInfo, kParts> sectionCells(const Song& s, const Plan& plan, int si) {
    std::array<CellInfo, kParts> cells;
    for (int p = 0; p < kParts; ++p) cells[(size_t) p] = resolveCell(plan, s, si, p, plan.colour);
    if (si < 0 || si >= (int) plan.sections.size()) return cells;
    coverRoles(s, plan, si, cells, colourAt(plan, si, plan.colour));
    adoptOwnLines(s, plan, si, cells, plan.sections[(size_t) si].idea, colourAt(plan, si, plan.colour));
    applyPlayers(s, plan, si, cells);
    finishMix(s, plan, si, cells);
    return cells;
}
// 1.71 "Rest where I rest" (Playing feel, off unless you switch it on): where you lift your hands for a beat or more
// (no note of your chord, pad or bass lines held) the parts playing harmony, pads and bass rest too. Sections where you
// hold nothing at all are left alone; your tune, second voices, colours and the percussion keep playing.
static void restWhereYouRest(const Song& s, const Plan& plan, Arrangement& A) {
    std::vector<std::pair<double, double>> held;
    for (auto& l : s.lines) if (l.on && (l.role == LineRole::Harmony || l.role == LineRole::Pad || l.role == LineRole::Bass))
        for (auto& n : l.notes) if (n.len > 0) held.push_back({n.start, n.start + n.len});
    if (held.empty()) return;
    std::sort(held.begin(), held.end());
    std::vector<std::pair<double, double>> m;   // what you hold, merged
    for (auto& h : held) { if (!m.empty() && h.first <= m.back().second + 1e-6) m.back().second = std::max(m.back().second, h.second); else m.push_back(h); }
    for (size_t si = 0; si < plan.sections.size() && si < A.cells.size(); ++si) {
        const auto& sec = plan.sections[si];
        const double a = s.barStart(sec.startBar), b = s.barStart(std::min(sec.endBar, s.bars));
        if (b <= a + 1e-6) continue;
        std::vector<std::pair<double, double>> in;
        for (auto& h : m) if (h.second > a + 1e-6 && h.first < b - 1e-6) in.push_back({std::max(a, h.first), std::min(b, h.second)});
        if (in.empty()) continue;   // you hold nothing here: as the idea writes it
        std::vector<std::pair<double, double>> gaps;
        double at = a;
        for (auto& h : in) { if (h.first - at >= 1.0 - 1e-6) gaps.push_back({at, h.first}); at = std::max(at, h.second); }
        if (b - at >= 1.0 - 1e-6) gaps.push_back({at, b});
        if (gaps.empty()) continue;
        for (int p = 0; p < kParts; ++p) {
            const Role r = A.cells[si][(size_t) p].role;
            if (r != Role::Harmony && r != Role::Pad && r != Role::Bass) continue;
            auto& v = A.parts[(size_t) p];
            std::vector<PNote> keep; keep.reserve(v.size());
            for (auto n : v) {
                if (n.start < a - 1e-6 || n.start >= b - 1e-6 || n.flourish) { keep.push_back(n); continue; }
                bool drop = false;
                for (auto& g : gaps) {
                    if (n.start >= g.first - 1e-3 && n.start < g.second - 0.06) { drop = true; break; }        // starts where you rest
                    if (n.start < g.first && n.start + n.len > g.first + 0.02) n.len = std::max(0.05, g.first - n.start - 0.02);   // rings into it: it stops with you
                }
                if (!drop) keep.push_back(n);
            }
            v.swap(keep);
        }
    }
}

Arrangement arrange(const Song& s, const Plan& plan, Colour colour) {
    Arrangement A;
    const auto melody = melodyOf(s);
    const auto bassLine = bassOf(s);
    Plan base = plan;   // for the colour comparison
    A.cells.resize(plan.sections.size());
    for (size_t si = 0; si < plan.sections.size(); ++si)
        for (int p = 0; p < kParts; ++p) {
            A.cells[si][(size_t) p] = resolveCell(plan, s, (int) si, p, colour);
            A.cells[si][(size_t) p].var = variationFor(plan, (int) si, p);
            A.cells[si][(size_t) p].varAuto = plan.sections[si].var[(size_t) p] <= 0;
        }
    for (size_t si = 0; si < plan.sections.size(); ++si) { coverRoles(s, plan, (int) si, A.cells[si], colourAt(plan, (int) si, colour)); adoptOwnLines(s, plan, (int) si, A.cells[si], plan.sections[si].idea, colourAt(plan, (int) si, colour)); applyPlayers(s, plan, (int) si, A.cells[si]); finishMix(s, plan, (int) si, A.cells[si]); }

    for (size_t si = 0; si < plan.sections.size(); ++si) {
        const Section& sec = plan.sections[si];
        // bars with an idea of their own split the section into runs
        std::vector<std::pair<int, int>> runs;   // [start bar, idea override or -1]
        for (int b = sec.startBar; b < sec.endBar; ++b) {
            auto it = plan.barIdea.find(b);
            const int idea = it != plan.barIdea.end() ? it->second : -1;
            if (runs.empty() || runs.back().second != idea) runs.push_back({b, idea});
        }
        for (size_t r = 0; r < runs.size(); ++r) {
            const int b0 = runs[r].first, b1 = r + 1 < runs.size() ? runs[r + 1].first : sec.endBar;
            std::array<CellInfo, kParts> cells = A.cells[si];
            // 1.4.11 (Rules 3 and 4): bars with an idea of their own keep everything of their section but that one
            // layer: a percussion idea joins the rhythm and lead, a lead goes on the rhythm, a rhythm under the lead
            int mainIdea = sec.idea;
            if (runs[r].second >= 0) {
                Plan one = plan;
                chooseIdea(one, one.sections[si], runs[r].second);
                mainIdea = one.sections[si].idea;
                for (int p = 0; p < kParts; ++p) { cells[(size_t) p] = resolveCell(one, s, (int) si, p, colour); cells[(size_t) p].var = A.cells[si][(size_t) p].var; }
                coverRoles(s, one, (int) si, cells, colourAt(one, (int) si, colour));
                adoptOwnLines(s, one, (int) si, cells, mainIdea, colourAt(one, (int) si, colour));
                applyPlayers(s, plan, (int) si, cells);
                finishMix(s, one, (int) si, cells);
            }
            const Idea idea = sectionTweaked(plan, (int) si, mainIdea);   // 1.19: the section's knobs
            const double runT0 = s.barStart(b0), runT1 = s.barStart(b1);
            // a section that builds is played in three phases: fewer players and softer at first,
            // everyone and louder at the end (the dynamics rise with it, see dynamicsAt)
            const int bars = b1 - b0;
            const int phases = sec.build > 0 && bars >= 3 ? 3 : 1;
            for (int ph = 0; ph < phases; ++ph) {
            const int pb0 = b0 + bars * ph / phases, pb1 = b0 + bars * (ph + 1) / phases;
            if (pb1 <= pb0) continue;
            const double t0 = s.barStart(pb0), t1 = s.barStart(pb1);
            std::array<CellInfo, kParts> pc = cells;
            struct Warped { bool made = false; Song song; std::vector<SNote> melody, bass; };
            std::array<Warped, 2> warped {};   // 1.72: the song in half and in double time, from this phase's start
            if (phases > 1) for (int p = 0; p < kParts; ++p) {
                auto& c = pc[(size_t) p];
                if (c.role == Role::Rest) continue;
                const bool carries = c.role == Role::Melody || c.role == Role::Bass || c.role == Role::AsWritten;
                const Family fam = part(p).family;
                if (ph == 0) {
                    if (isDrum(p) || (sec.build >= 2 && !carries && (fam == Family::Brass || fam == Family::Percussion))) { c.role = Role::Rest; continue; }
                    if (!carries) c.level = std::max(0, c.level - sec.build);
                } else if (ph == 1) {
                    if ((p == Cy || p == Sn || p == Tm) && sec.build >= 1) { c.role = Role::Rest; continue; }
                    if (!carries && sec.build >= 2) c.level = std::max(0, c.level - 1);
                } else {
                    c.level = std::min(4, c.level + 1);
                    const bool moving = c.figure == Figure::Pulse || c.figure == Figure::Ostinato || isArpFigure(c.figure) || c.figure == Figure::Broken;
                    if (sec.build >= 2 && moving) c.rate = faster(c.rate == Rate::Auto ? defaultRate(c.figure) : c.rate);
                }
            }
            // your chord line moves in short notes here: the harmony keeps your rhythm
            if (plan.yourRhythm && rhythmicChords(s, t0, t1))
                for (int p = 0; p < kParts; ++p) if (pc[(size_t) p].role == Role::Harmony && !isPiano(p) && !isDrum(p) && sec.pattern[(size_t) p].empty()) pc[(size_t) p].yourRhythm = true;
            for (int p = 0; p < kParts; ++p) if (plan.divisi[(size_t) p] == 1 && !soloEnsemble(plan, (int) si)) pc[(size_t) p].fullChords = true;   // 1.2: the library divides
            for (int p = 0; p < kParts; ++p) if (pc[(size_t) p].yourRhythm && plan.divisi[(size_t) p] != 0) pc[(size_t) p].asIsVoices = plan.divisi[(size_t) p] == 1 ? 16 : plan.divisi[(size_t) p];   // 1.69.11
            // harmony parts, high to low, take different chord tones
            std::vector<int> harm;
            for (int p = 0; p < kParts; ++p) if (pc[(size_t) p].role == Role::Harmony || pc[(size_t) p].role == Role::Pad) harm.push_back(p);
            std::sort(harm.begin(), harm.end(), [] (int a, int b) { return part(a).comfortHigh > part(b).comfortHigh; });
            for (int p = 0; p < kParts; ++p) {
                const CellInfo& c = pc[(size_t) p];
                if (c.role == Role::Rest) continue;
                // 1.72: half or double time (not the tune: it stays with yours)
                const int spd = partSpeed(sec, p);
                const bool warp = spd != 0 && c.role != Role::Melody && c.role != Role::Counter && c.role != Role::Countermelody && c.role != Role::SecondVoice && c.role != Role::AsWritten && c.role != Role::Colour;
                const double wk = speedFactor(spd);
                std::vector<PNote> warpOut;
                const Song* gs = &s; const std::vector<SNote>* gm = &melody; const std::vector<SNote>* gb = &bassLine;
                if (warp) {
                    auto& W = warped[spd < 0 ? 0 : 1];
                    if (!W.made) { W.song = warpSong(s, t0, wk); W.melody = melodyOf(W.song); W.bass = bassOf(W.song); W.made = true; }
                    gs = &W.song; gm = &W.melody; gb = &W.bass;
                }
                Gen g {*gs, *gm, *gb, warp ? warpOut : A.parts[(size_t) p], p, c, warp ? 0.0 : t0, warp ? (t1 - t0) / wk : t1, warp ? 0.0f : idea.swing};
                g.melodyRef = std::clamp(plan.splitLive + 7, 60, 84);
                g.leadShift = tuneShiftOf(pc, g.melodyRef);   // 1.59
                {   // your legato notes written early (woodwinds, brass, strings): one that early belongs to this section
                    const Family fm = part(p).family;
                    if ((fm == Family::Woodwind || fm == Family::Brass || fm == Family::Strings) && !isPiano(p)) g.early = std::clamp(plan.earlyLegato, 0.0, 0.5) / (warp ? wk : 1.0);
                }
                g.runStart = warp ? std::max(0.0, (runT0 - t0) / wk) : runT0; g.runEnd = warp ? (runT1 - t0) / wk : runT1; g.every = std::max(1, plan.varyEvery);
                struct Finish {   // 1.17: what this part wrote here: your octave on all of it (a note past the range folds back), then the doubling
                    std::vector<PNote>& v; size_t from; int userOct; int oct; int p;
                    ~Finish() {
                        if (from >= v.size() || isDrum(p)) return;
                        const auto& d = part(p);
                        if (userOct != 0) for (size_t i = from; i < v.size(); ++i) {
                            int q = v[i].pitch + 12 * userOct;
                            while (q > d.high && q - 12 >= d.low) q -= 12;
                            while (q < d.low && q + 12 <= d.high) q += 12;
                            if (q >= d.low && q <= d.high) v[i].pitch = q;
                        }
                        if (oct == 0) return;   // 1.2: the layer doubled an octave above or below on the same instruments (where they reach)
                        std::vector<PNote> add;
                        for (size_t i = from; i < v.size(); ++i) { PNote x = v[i]; x.pitch += 12 * oct; if (x.pitch >= d.low && x.pitch <= d.high) add.push_back(x); }
                        v.insert(v.end(), add.begin(), add.end());
                    }
                } finish {A.parts[(size_t) p], A.parts[(size_t) p].size(), c.userOct, c.dblOct, p};
                auto dispatch = [&] () {
                    if (runs[r].second < 0 && !sec.pattern[(size_t) p].empty()) { genPattern(g, sec.pattern[(size_t) p], sec.patternBase[(size_t) p]); return; }
                    if (!c.pattern.empty() && c.role != Role::AsWritten && c.role != Role::Rest && sec.cells[(size_t) p].figure == Figure::Auto) { genPattern(g, c.pattern, c.patBase, c.patBars); return; }   // 1.81: your figure, on every chord (1.82.5: unless you chose another figure for it on its card)
                    if (isPiano(p) && c.role != Role::AsWritten && c.role != Role::Colour) { genPiano(g); return; }
                    switch (c.role) {
                        case Role::Melody: {
                            if (c.figure == Figure::Line || c.figure == Figure::Sustain || c.figure == Figure::Swell || c.figure == Figure::Tremolo)
                                genMelody(g, fitShift(g.melodyRef, p));
                            else { CellInfo h = c; Gen g2 {g.s, g.melody, g.bassLine, g.out, p, h, g.t0, g.t1, g.swing}; genChordFigure(g2, 0, 1, false); }
                            break;
                        }
                        case Role::Counter: genCounter(g); break;
                        case Role::Countermelody: g.cmBusy = plan.cmBusy; g.cmContrary = plan.cmContrary; g.cmGaps = plan.cmGaps; genCountermelody(g); break;
                        case Role::SecondVoice: genSecondVoice(g); break;
                        case Role::Harmony: case Role::Pad: {
                            const int idx = (int) (std::find(harm.begin(), harm.end(), p) - harm.begin());
                            genChordFigure(g, idx, (int) harm.size(), c.role == Role::Pad && !part(p).chords);
                            break;
                        }
                        case Role::Bass: genBass(g); break;
                        case Role::Rhythm: if (isDrum(p)) genDrums(g); else if (part(p).family != Family::Percussion && walksChord(c.figure)) genChordFigure(g, 0, 1, false); else genRhythm(g); break;   // 1.57: a rhythm part asked for an arpeggio arpeggiates (it repeated its bass note)
                        case Role::AsWritten: genAsWritten(g); break;
                        case Role::Colour: {   // 1.64: no tune in the song: it sparkles on the top notes of your chords (it was silent in 1.63)
                            if (!g.melody.empty()) { genColour(g); break; }
                            const std::vector<SNote> tops = chordTopsOf(g.s);
                            Gen gc {g.s, tops, g.bassLine, g.out, p, c, g.t0, g.t1, g.swing};
                            gc.melodyRef = g.melodyRef; gc.runStart = g.runStart; gc.runEnd = g.runEnd; gc.every = g.every; gc.early = g.early;
                            genColour(gc); break;
                        }
                        default: break;
                    }
                };
                dispatch();
                if (warp) {   // 1.72: back onto your song's timeline (and the swing, on your eighths)
                    auto& dst = A.parts[(size_t) p];
                    for (auto n : warpOut) {
                        n.start = t0 + n.start * wk; n.len *= wk;
                        if (n.start >= t1 - 1e-6 || n.start < t0 - plan.earlyLegato - 1e-6) continue;
                        const double frac = n.start - std::floor(n.start + 1e-9);
                        if (idea.swing > 0 && std::abs(frac - 0.5) < 1e-3) { n.start += idea.swing * 0.17; n.len = std::max(0.05, n.len - idea.swing * 0.17); }
                        n.len = std::min(n.len, t1 - n.start);
                        if (n.len > 0.01) dst.push_back(n);
                    }
                }
            }
            }   // phases
        }
    }
    // bars you edited by hand: your notes replace Batuta's
    for (auto& e : plan.edits) {
        if (!e.notes || e.part < 0 || e.part >= kParts || e.bar < 0 || e.bar >= s.bars) continue;
        if (e.second != plan.editsSecond) continue;   // 1.71.3: the instrument's edits, or (arranging its second track) the second track's
        {   // 1.82.5: in a section you orchestrated, the bars you wrote by hand play, whoever your voices are on (your report
            // of 20:51: the contrabass's close-up edits vanished after Done: it had no voice there, so they waited forever)
            const int si0 = sectionAt(plan, e.bar);
            const bool orchHere = si0 >= 0 && si0 < (int) plan.sections.size() && !plan.sections[(size_t) si0].orch.empty();
            // 1.83.6: but an instrument you turned off here (Part on/off) rests, your bars too: they come back when you turn it
            // on (your report of 19:05: the horn kept playing its close-up bars after you made it rest)
            const bool offHere = si0 >= 0 && si0 < (int) plan.sections.size() && plan.sections[(size_t) si0].ensembleSec != -2 && !plan.sections[(size_t) si0].partOnSec[(size_t) e.part];   // turned off in this section (not only out of the song's ensemble: those bars stay gold)
            if (!orchHere && offHere) {   // (a flourish brings its instruments in: theirs still play)
                bool fl = false;
                if (si0 >= 0 && si0 < (int) plan.sections.size() && plan.sections[(size_t) si0].flourish >= 0 && si0 < (int) A.cells.size())
                    for (int q : flourishPartsFor(plan, si0, &A.cells[(size_t) si0])) fl |= q == e.part;
                if (!fl) continue;
            }
            if (orchHere) { const auto& oo = plan.sections[(size_t) si0].orchOn; if (auto it = oo.find(e.part); it != oo.end() && it->second == 0) continue; }
            if (false && !orchHere) {   // 1.82.5, your rule: what's written on the Podium is gold: your bars always play (they no longer wait
                // while the instrument rests or is out of the ensemble there)
                if (!partOnAt(plan, si0, e.part)) continue;   // 1.20: not in the ensemble there: your bars wait (they come back with it)
                const int si = si0;   // 1.62: notes you changed in an instrument's part follow its part: where its idea now rests it, they wait
                if (e.followsPart && !isDrum(e.part) && e.part != Ti && si >= 0 && si < (int) A.cells.size() && A.cells[(size_t) si][(size_t) e.part].role == Role::Rest) continue;
            }
        }
        if (false) {   // 1.62: notes you changed in an instrument's part follow its part: where its idea now rests it (you took the lead
            // off, chose another idea), they wait, and come back with it. Before, your edited horn bar kept playing
            const int si = sectionAt(plan, e.bar);
            if (e.followsPart && !isDrum(e.part) && e.part != Ti && si >= 0 && si < (int) A.cells.size() && A.cells[(size_t) si][(size_t) e.part].role == Role::Rest) continue;
        }
        auto& v = A.parts[(size_t) e.part];
        const double bs = s.barStart(e.bar), be = s.barStart(e.bar + 1);
        const auto orig = v;   // 1.84.7: what Batuta plays here, to tell a note you stretched from one that was already that long
        v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& n) { return n.start >= bs - 1e-6 && n.start < be - 1e-6; }), v.end());
        for (auto& n : e.list) {
            PNote x; x.start = bs + n.start; x.len = std::max(0.02, n.len); x.pitch = std::clamp(n.pitch, 0, 127); x.vel = std::clamp(n.vel, 1, 127); x.srcVel = x.vel; x.fromSketch = true;
            // 1.84.7: only a note you made longer: a note that already crossed the bar line as played (a downbeat played a little
            // early, held into the next bar) leaves the next bar's notes alone (your report of 20 Dec 21:08: deleting a note in
            // Violin I's bar 2 took out the first note of bar 3, which you hadn't touched)
            bool longer = true;
            for (auto& o : orig) if (std::abs(o.start - x.start) < 2e-3 && o.pitch == x.pitch && o.start + o.len >= x.start + x.len - 0.05) { longer = false; break; }
            if (longer && x.start + x.len > be + 1e-3 && !std::getenv("BATUTA_NOSTRETCH")) {   // 1.82.8: a note you stretched past its bar takes those bars: Batuta's notes inside it go (your
                // report of 11:07: the cello's long note was cut by Batuta's next D, so the stretch seemed not to work). Bars you wrote stay
                const double xe = x.start + x.len;
                v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& o2) {
                    if (o2.start < be - 1e-6 || o2.start >= xe - 1e-3) return false;
                    if (const BarEdit* e2 = plan.editAt(e.part, s.barAt(o2.start + 1e-6)); e2 && e2->notes) return false;
                    return true; }), v.end());
            }
            if (n.art != Art::Auto && artFitsPart(e.part, n.art)) { x.art = n.art; x.artAuto = false; x.artUser = true; }   // 1.18: yours (a legato you chose joins)
            v.push_back(x);
        }
        // 1.84.4: the card's Double (+ 8va, + 8vb) doubles your bars too (your report of 20 Dec 12:16: the horns' octave above
        // was missing in the bars you had written in the close-up; it played only in Batuta's bars)
        if (const int si = sectionAt(plan, e.bar); si >= 0 && si < (int) plan.sections.size() && !e.second) {
            const int dbl = plan.sections[(size_t) si].cells[(size_t) e.part].dbl;
            const int oct = dbl == 2 ? -1 : dbl == 3 ? 1 : 0;
            if (oct != 0 && !isDrum(e.part) && e.part != Ti) {
                const auto& pdd = part(e.part);
                std::vector<PNote> add;
                for (auto& x : v) {
                    if (x.start < bs - 1e-6 || x.start >= be - 1e-6) continue;
                    PNote y = x; y.pitch += 12 * oct;
                    if (y.pitch < pdd.low || y.pitch > pdd.high) continue;
                    bool there = false; for (auto& z : v) if (std::abs(z.start - y.start) < 2e-3 && z.pitch == y.pitch) { there = true; break; }
                    for (auto& z : add) if (std::abs(z.start - y.start) < 2e-3 && z.pitch == y.pitch) { there = true; break; }
                    if (!there) add.push_back(y);
                }
                v.insert(v.end(), add.begin(), add.end());
            }
        }
    }
    if (plan.phrases) A.phrases = findPhrases(s, plan, melody);
    if (plan.fills) addFills(s, plan, A);
    // 1.1: transitions you chose between sections, the ending, divisi strings
    addTransitions(s, plan, A);
    applyEnding(s, plan, A);
    applyDivisi(s, plan, A);
    {   // the drums play with your music, never on their own: bars where your sketch has nothing stay silent
        // (a new, empty song is silent). A swell or roll that leads into a bar with music stays.
        std::vector<char> music((size_t) std::max(1, s.bars + 1), 0);
        for (auto& l : s.lines) { if (!l.on) continue; for (auto& n : l.notes) {
            const int a = std::clamp(s.barAt(n.start + 1e-6), 0, s.bars), z = std::clamp(s.barAt(std::max(n.start, n.start + n.len - 1e-3)), 0, s.bars);
            for (int b = a; b <= z; ++b) music[(size_t) b] = 1; } }
        auto hasMusic = [&] (double t) { const int b = s.barAt(std::max(0.0, t) + 1e-6); return b >= 0 && b <= s.bars && music[(size_t) std::clamp(b, 0, s.bars)]; };
        for (int p = 0; p < kParts; ++p) {
            if (!isDrum(p)) continue;
            auto& v = A.parts[(size_t) p];
            v.erase(std::remove_if(v.begin(), v.end(), [&] (const PNote& n) {
                const int b = s.barAt(n.start + 1e-6);
                if (const BarEdit* e = plan.editAt(p, b); e && e->notes) return false;   // drums you wrote yourself
                return !hasMusic(n.start) && !hasMusic(n.start + n.len);
            }), v.end());
        }
    }
    {   // 1.69.13: held chords tie over the bar: the same note held on into the next bar (the same chord for three bars) is
        // one long note, struck once, not again at every bar line. Only held chords (Sustain, tremolo) of harmony, pads and
        // a held bass; never across a section, never your own notes (As is, a bar you edited), never a tune
        for (int p = 0; p < kParts; ++p) {
            if (isDrum(p) || A.cells.empty()) continue;
            auto& v = A.parts[(size_t) p];
            if (v.size() < 2) continue;
            auto heldHere = [&] (const PNote& n, int& si) {
                si = sectionAt(plan, s.barAt(n.start + 1e-6));
                if (si < 0 || si >= (int) A.cells.size() || n.flourish) return false;
                const CellInfo& c = A.cells[(size_t) si][(size_t) p];
                if (c.yourRhythm) return false;
                const bool role = c.role == Role::Harmony || c.role == Role::Pad || c.role == Role::Bass;
                const bool held = c.figure == Figure::Sustain || c.figure == Figure::Tremolo || c.figure == Figure::Swell;   // 1.75.1: a swell, too (it swelled again at every bar of a held chord)
                if (!role || !held) return false;
                if (const BarEdit* e = plan.editAt(p, s.barAt(n.start + 1e-6), plan.editsSecond); e && e->notes) return false;
                return true;
            };
            std::stable_sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
            std::vector<char> gone(v.size(), 0);
            for (size_t i = 0; i < v.size(); ++i) {
                if (gone[i]) continue;
                int si = -1; if (!heldHere(v[i], si)) continue;
                double lastStart = v[i].start;   // where the last tied piece began: its chord must be the next one's
                auto sameChord = [&] (double a, double b) {
                    const ChordSpan* x = s.chordAt(a + 1e-4); const ChordSpan* y = s.chordAt(b + 1e-4);
                    if (!x || !y || !x->chord.valid() || !y->chord.valid()) return false;
                    return x == y || (orch::chordPcs(x->chord) == orch::chordPcs(y->chord) && x->chord.bassPc() == y->chord.bassPc());
                };
                for (bool more = true; more;) {
                    more = false;
                    const double end = v[i].start + v[i].len;
                    for (size_t j = i + 1; j < v.size() && v[j].start < end + 0.1; ++j) {
                        if (gone[j] || v[j].pitch != v[i].pitch || v[j].art != v[i].art || std::abs(v[j].start - end) > 0.08) continue;
                        int sj = -1; if (!heldHere(v[j], sj) || sj != si) continue;
                        if (s.barAt(v[j].start + 1e-6) == s.barAt(lastStart + 1e-6)) continue;   // within a bar: struck again on purpose
                        if (!sameChord(lastStart, v[j].start)) continue;   // the chord changes: struck again
                        lastStart = v[j].start; v[i].len = v[j].start + v[j].len - v[i].start; gone[j] = 1; more = true; break;
                    }
                }
            }
            size_t k = 0; for (size_t i = 0; i < v.size(); ++i) if (!gone[i]) v[k++] = v[i];
            v.resize(k);
        }
    }
    if (plan.restWhereIRest) restWhereYouRest(s, plan, A);   // 1.71 (off: nothing changes)
    addFlourishes(s, plan, A);   // 1.2: runs, sweeps, sparkle... in front of the music
    const auto extraShapes = A.shapes;   // the crescendos and fades they need (writeShapes rebuilds the rest)
    // articulations, part by part
    for (int p = 0; p < kParts; ++p) {
        std::vector<CellInfo> bySection;
        for (auto& c : A.cells) bySection.push_back(c[(size_t) p]);
        if (bySection.empty()) bySection.push_back(CellInfo {});
        chooseArticulations(A.parts[(size_t) p], p, s.bpm, bySection.data(), s, plan);
    }
    writeShapes(s, plan, A);
    for (int p = 0; p < kParts; ++p) {
        const auto& x = extraShapes[(size_t) p];
        if (x.empty()) continue;
        auto& v = A.shapes[(size_t) p];
        // theirs replace Batuta's where they overlap (yours stay)
        v.erase(std::remove_if(v.begin(), v.end(), [&] (const ShapeMark& m) { if (m.mine) return false; for (auto& e : x) if (m.start < e.end - 1e-6 && m.end > e.start + 1e-6) return true; return false; }), v.end());
        v.insert(v.end(), x.begin(), x.end());
        std::sort(v.begin(), v.end(), [] (const ShapeMark& a, const ShapeMark& b) { return a.start < b.start; });
    }
    return A;
}

// ---------------------------------------------------------------- playing live
// the mod wheel as a build: the core first (tune, bass, the main chords), then pads and woodwind
// chords, the second voice and counter-line, horns, the rest of the brass, colours, timpani
float liveEntry(Role r, int p) {
    const Family f = part(p).family;
    if (r == Role::Melody || r == Role::Bass) return 0.0f;
    if (r == Role::Harmony && (f == Family::Strings || f == Family::Keys) && p != Gl && p != Hp) return 0.0f;
    if (r == Role::Pad && f == Family::Strings) return 0.15f;
    if (f == Family::Woodwind && (r == Role::Harmony || r == Role::Pad)) return 0.25f;
    if (r == Role::SecondVoice || r == Role::Counter) return 0.35f;
    if (p == Hn) return 0.45f;
    if (p == Tb || p == Tu) return 0.55f;
    if (p == Tp) return 0.62f;
    if (r == Role::Colour || p == Gl || p == Hp) return 0.7f;
    if (p == Ti || r == Role::Rhythm) return 0.8f;
    return 0.3f;
}
int liveBuildStage(float b) {
    static const float marks[] = {0.15f, 0.25f, 0.3f, 0.35f, 0.45f, 0.55f, 0.6f, 0.62f, 0.7f, 0.8f};
    int n = 0; for (float m : marks) n += b >= m;
    return n;
}

// the instruments of a line: the parts whose role in the idea is that line's
// 1.9.6: where a tune is played live, for the instruments' one octave move: C5 with the keyboard in two (an octave over
// the split, the middle of where a tune is played), Logic's C4 with the whole keyboard on the tune
static int liveMelodyRef(const Plan& plan, int target) { (void) target; return std::clamp(plan.splitLive + 7, 60, 84); }   // 1.52: the same in every mode, and in playback
static bool roleOfLine(Role r, int line) {
    switch ((LineRole) line) {
        case LineRole::Melody: return r == Role::Melody || r == Role::SecondVoice;   // 1.2: the tune brings its second voice (it follows what you play)
        // 1.4.6: the harmony is the idea's whole accompaniment: its chords, its pads and its bass (your lowest note),
        // as the idea has them (a rhythm idea of strings in broken 16ths: every string section, not only the violins)
        case LineRole::Harmony: return r == Role::Harmony || r == Role::Rhythm || r == Role::Pad || r == Role::Bass;
        case LineRole::Pad: return r == Role::Pad;
        case LineRole::Bass: return r == Role::Bass;
        case LineRole::SecondVoice: return r == Role::SecondVoice;
        case LineRole::Counter: return r == Role::Counter;
        default: return true;
    }
}
// 1.9.4: a string quartet, a piano trio, a woodwind quintet: one player each (no divided chords, one note on a string)
// 1.40: the ensemble that plays a section: its own (Orchestra, this section only) or the song's; -1 your own players
int ensembleAt(const Plan& plan, int si) {
    if (si >= 0 && si < (int) plan.sections.size()) { const int e = plan.sections[(size_t) si].ensembleSec; if (e != -2) return e; }
    return plan.ensemble;
}
static bool soloEnsemble(const Plan& plan, int si = -1) {
    const int ei = ensembleAt(plan, si);
    if (ei <= 0 || ei >= (int) ensembles().size()) return false;
    const std::string en = ensembles()[(size_t) ei].name;
    return en == "String quartet" || en == "Piano trio" || en == "Woodwind quintet";
}
// 1.4.6: the section's players live, as the written song has them: with an ensemble (a string quartet, piano and
// strings...) the players you have take the jobs of the ones you don't (the tune, the bass, the chords)
static std::array<CellInfo, kParts> liveCells(const Song& s, const Plan& plan, int section) {
    std::array<CellInfo, kParts> cells;
    for (int q = 0; q < kParts; ++q) cells[(size_t) q] = resolveCell(plan, s, section, q, plan.colour);
    if (section >= 0 && section < (int) plan.sections.size()) { coverRoles(s, plan, section, cells, colourAt(plan, section, plan.colour)); finishMix(s, plan, section, cells); }
    return cells;
}
// 1.9.7: voice leading, live: the voices of the chord before move to the nearest notes of the new chord (every note of
// the new chord kept where there are enough voices), as players do, instead of the whole block jumping. Drifting more
// than a fifth from where the chord sits by itself, it goes back there
std::vector<int> voiceLead(const std::vector<int>& prev, const std::vector<int>& next, int low, int high) {
    if (prev.empty() || next.empty()) return next;
    std::vector<int> pcs; for (int q : next) if (std::find(pcs.begin(), pcs.end(), ((q % 12) + 12) % 12) == pcs.end()) pcs.push_back(((q % 12) + 12) % 12);
    const size_t n = next.size();
    std::vector<int> voices(prev.begin(), prev.end()); std::sort(voices.begin(), voices.end());
    while (voices.size() < n) voices.push_back(voices.back() + 4);   // more voices now: the new ones above
    while (voices.size() > n) voices.erase(voices.begin() + (long) (voices.size() / 2));   // fewer: the middle ones go
    auto nearestWith = [&] (int from, int pc) { int best = -1, bd = 99; for (int q = from - 11; q <= from + 11; ++q) if (q >= low && q <= high && ((q % 12) + 12) % 12 == pc && std::abs(q - from) < bd) { bd = std::abs(q - from); best = q; } return best; };
    std::vector<int> out(n, -1); std::vector<bool> used(n, false);
    // every note of the chord first, each to the voice nearest it
    for (int pc : pcs) {
        if (std::count(used.begin(), used.end(), false) == 0) break;
        int bv = -1, bq = -1, bd = 99;
        for (size_t v = 0; v < n; ++v) if (!used[v]) { const int q = nearestWith(voices[v], pc); if (q >= 0 && std::abs(q - voices[v]) < bd) { bd = std::abs(q - voices[v]); bv = (int) v; bq = q; } }
        if (bv >= 0) { out[(size_t) bv] = bq; used[(size_t) bv] = true; }
    }
    for (size_t v = 0; v < n; ++v) if (!used[v]) {   // the rest: the nearest note of the chord
        int bq = -1, bd = 99; for (int pc : pcs) { const int q = nearestWith(voices[v], pc); if (q >= 0 && std::abs(q - voices[v]) < bd) { bd = std::abs(q - voices[v]); bq = q; } }
        out[v] = bq;
    }
    for (int q : out) if (q < 0) return next;
    std::sort(out.begin(), out.end()); out.erase(std::unique(out.begin(), out.end()), out.end());
    if (out.size() < std::min<size_t>(n, pcs.size())) return next;
    double a = 0, b = 0; for (int q : out) a += q; for (int q : next) b += q; a /= (double) out.size(); b /= (double) next.size();
    if (std::abs(a - b) > 7.0) return next;
    return out;
}
// 1.9.7: one finger, the key's chord: the note you play with the third and fifth the song's scale has above it
std::vector<int> oneFingerChord(const Song& s, int bar, int key, int kind, int black) {
    // 1.69.2: the key's seven-note scale (a song whose key reads as a pentatonic, such as one D major chord, gave chords in
    // fourths: D-F#-B, E-A-D), and before anything is recorded, the key live hears you play in
    const auto sc = liveScaleFor(s, std::max(0, bar));
    auto inSc = [&] (int q) { return std::find(sc.begin(), sc.end(), ((q % 12) + 12) % 12) != sc.end(); };
    if (sc.empty()) return {key, key + 4, key + 7};
    if (!inSc(key)) {   // a black key (a note outside the key): a passing chord into the chord a semitone up, or the major chord on it
        const int target = key + 1;
        const bool targetDim = inSc(target) && ((moveInScale(sc, target, 4) - target) == 6);   // the scale's diminished chord (B in C major): no passing chord into it
        if (black == 1 && inSc(target) && !targetDim) return {key, key + 3, key + 6, key + 9};            // C#: C#dim7 into Dm
        if (black == 2 && inSc(target) && !targetDim) { const int r = target - 5; return {r, r + 4, r + 7, r + 10}; }   // C#: A7 into Dm
        return {key, key + 4, key + 7};                                                                    // A# in C major: B flat major
    }
    const int third = moveInScale(sc, key, 2), fifth = moveInScale(sc, key, 4), seventh = moveInScale(sc, key, 6), ninth = moveInScale(sc, key, 8);
    std::vector<int> v;
    switch (kind) {
        case 1: v = {key, third, fifth, seventh}; break;                                    // 7th chords: Cmaj7, Dm7, G7, Bø7
        case 2: v = {key, third, fifth, seventh}; if (ninth - key != 13) v.push_back(ninth); break;   // 9th chords (no flat 9: Em7, Bø7 stay 7ths)
        case 3: { const int two = moveInScale(sc, key, 1); v = {key, two - key == 1 ? moveInScale(sc, key, 3) : two, fifth}; break; }   // sus2 (sus4 where the 2nd is a semitone)
        case 4: { const int four = moveInScale(sc, key, 3); v = {key, four - key == 6 ? moveInScale(sc, key, 1) : four, fifth}; break; }   // sus4 (sus2 where the 4th is augmented)
        default: v = {key, third, fifth}; break;
    }
    std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}
// 1.16: a take played with One finger: what you heard is what's written. Each key alone in the chord zone (nothing
// else there starting with it) gets the key's chord, the same notes, length and velocity
void oneFingerTake(const Song& s, std::vector<SNote>& notes, int split, bool twoHands, int kind, int black) {
    std::vector<SNote> add;
    auto zone = [&] (const SNote& n) { return !twoHands || n.pitch < split; };
    for (size_t i = 0; i < notes.size(); ++i) {
        const auto& n = notes[i];
        if (!zone(n)) continue;
        bool alone = true;
        for (size_t j = 0; j < notes.size() && alone; ++j)
            if (j != i && zone(notes[j]) && std::abs(notes[j].start - n.start) < 0.08) alone = false;   // a chord you played yourself stays as it is
        if (!alone) continue;
        for (int q : oneFingerChord(s, s.barAt(n.start + 1e-6), n.pitch, kind, black)) {
            if (q == n.pitch || q < 0 || q > 127 || (twoHands && q >= split)) continue;
            SNote x = n; x.pitch = q; x.id = 0; add.push_back(x);
        }
    }
    notes.insert(notes.end(), add.begin(), add.end());
    std::stable_sort(notes.begin(), notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
}
int whiteKeyNote(const Song& s, int bar, int key, int mode) {
    if (mode <= 0 || key < 0 || key > 127) return key;
    const auto sc = scaleOf(s, std::max(0, bar));
    if (sc.empty()) return key;
    auto inKey = [&] (int n) { const int pc = ((n % 12) + 12) % 12; return std::find(sc.begin(), sc.end(), pc) != sc.end(); };
    if (mode == 2) {   // the nearest note of the key (the lower one when two are as near)
        if (inKey(key)) return key;
        for (int d = 1; d < 12; ++d) { if (inKey(key - d)) return std::max(0, key - d); if (inKey(key + d)) return std::min(127, key + d); }
        return key;
    }
    static const int white[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};   // which white key (C D E F G A B), or the one under a black key
    static const bool black[12] = {false, true, false, true, false, false, true, false, true, false, true, false};
    const int pc = key % 12, oct = key / 12, n = (int) sc.size(), tonic = sc[0];
    const int base = 12 * oct + (tonic > 6 ? tonic - 12 : tonic);   // C goes to the key's first note nearest to it
    auto at = [&] (int deg) { return base + 12 * (deg / n) + ((sc[(size_t) (deg % n)] - tonic + 12) % 12); };
    if (n > 7) {   // 1.18: more than seven notes (the diminished scales): every key, black ones too, walks up the mode: none left out
        return std::clamp(at(std::min(n - 1, (int) std::lround(pc * (double) n / 12.0))), 0, 127);
    }
    // 1.18: fewer than seven (pentatonics, blues, whole tone): the seven white keys share the mode's notes, each C is its first note again
    const int d = n == 7 ? white[pc] : std::min(n - 1, (int) std::lround(white[pc] * (double) (n - 1) / 6.0));
    const int note = at(d);
    int out = note;
    if (black[pc] && !inKey(note + 1)) out = note + 1;   // a black key: the note outside the key just above
    return std::clamp(out, 0, 127);
}

// 1.9.6: does the section have a tune live (else the whole keyboard is the bass and chords)
bool liveHasTune(const Song& s, const Plan& plan, int section) {
    if (plan.sections.empty()) return false;
    const auto lc = liveCells(s, plan, std::clamp(section, 0, (int) plan.sections.size() - 1));
    for (int q = 0; q < kParts; ++q) if (!isDrum(q)) { const Role rq = lc[(size_t) q].role; if (rq == Role::Melody || rq == Role::SecondVoice || rq == Role::Colour) return true; }
    return false;
}
// when the idea has nobody for your second voice or counter-line, these take it
static int standInFor(const Song& s, const Plan& plan, int section) {
    for (int q : {Va, Cl, Hn, V2, Fl, Ob}) { const Role r = resolveCell(plan, s, section, q, plan.colour).role; if (r != Role::Rest && r != Role::Melody && r != Role::Bass) return q; }
    for (int q : {Va, Cl, Hn, V2, Fl, Ob, Vc, Bn, V1, Pn1, Hp, Tb}) if (partOnAt(plan, section, q)) return q;   // 1.20: someone in the ensemble
    return -1;
}
// 1.20: your own flourish with nobody named for it: violins, else the ensemble's highest agile players
static std::vector<int> fallbackFlourish(const Plan& plan, int section) {
    std::vector<int> v;
    for (int q : {V1, V2, Fl, Cl, Ob, Pn1, Hp, Va, Tp, Hn}) if (partOnAt(plan, section, q) && v.size() < 2) v.push_back(q);
    return v;
}

std::vector<int> partsOfLine(const Song& s, const Plan& plan, int section, int line) {
    std::vector<int> v;
    if (plan.sections.empty()) return v;
    section = std::clamp(section, 0, (int) plan.sections.size() - 1);
    if (line == (int) LineRole::Flourish) {
        std::array<CellInfo, kParts> cells; for (int q = 0; q < kParts; ++q) cells[(size_t) q] = resolveCell(plan, s, section, q, plan.colour);
        v = flourishPartsFor(plan, section, &cells); if (v.empty()) v = fallbackFlourish(plan, section);
        return v;
    }
    const auto lc = liveCells(s, plan, section);
    for (int q = 0; q < kParts; ++q) if (!isDrum(q)) { const Role rq = lc[(size_t) q].role; if (rq != Role::Rest && roleOfLine(rq, line)) v.push_back(q); }
    return v;
}
// 1.9.6: the section's flourish, live: its instruments (the ones resting there) decorate what you play: runs into
// and around your tune, a harp glissando through your chord, sparkle above it, a trill on your tune's note, brass rips.
// Before, a flourish played only in the written song, so with your keyboard nothing happened
bool flourishAllTheTime(const Plan& plan, int section) {
    if (section < 0 || section >= (int) plan.sections.size()) return false;
    const auto& sec = plan.sections[(size_t) section];
    if (sec.flourish < 0 || sec.flourish >= (int) builtInFlourishes().size()) return false;
    return (sec.flourishWhere >= 0 ? sec.flourishWhere : builtInFlourishes()[(size_t) sec.flourish].where) == 3;
}
LiveRecipe liveFlourish(const Song& s, const Plan& plan, int section, int p, const std::vector<int>& heldIn, int velocity, int target, int line) {
    LiveRecipe r;
    if (heldIn.empty() || plan.sections.empty() || isDrum(p) || target == 3) return r;
    if (target == 1 && line != (int) LineRole::Melody && line != (int) LineRole::Other && line >= 0) return r;   // your own flourish line plays as you play it
    section = std::clamp(section, 0, (int) plan.sections.size() - 1);
    const auto& sec = plan.sections[(size_t) section];
    if (sec.flourish < 0 || sec.flourish >= (int) builtInFlourishes().size()) return r;
    const auto lc = liveCells(s, plan, section);
    const auto who = flourishPartsFor(plan, section, &lc);
    // 1.57: "all the time": as in the playback, its instruments leave what they play for it (not only the resting ones)
    const Role rp = lc[(size_t) p].role;
    const bool all = flourishAllTheTime(plan, section) && rp != Role::Melody && rp != Role::SecondVoice && rp != Role::Counter && rp != Role::Countermelody && rp != Role::Colour;
    if (std::find(who.begin(), who.end(), p) == who.end() || (rp != Role::Rest && !all) || !partOnAt(plan, section, p)) return r;
    std::vector<int> held = heldIn; std::sort(held.begin(), held.end());
    std::vector<int> tune, chord;
    if (target == 2 && liveHasTune(s, plan, section)) { for (int k : held) (k >= plan.splitLive ? tune : chord).push_back(k); }
    else if (target == 1) tune = held;
    else { tune = {held.back()}; chord = held; }
    if (chord.empty()) chord = held;
    const int top = tune.empty() ? held.back() : tune.back();
    std::vector<int> pcs; for (int k : chord) if (std::find(pcs.begin(), pcs.end(), k % 12) == pcs.end()) pcs.push_back(k % 12);
    const auto sc = scaleOf(s, sec.startBar);
    const auto& d = part(p);
    // the tune's note in this instrument's range (one octave move for the whole instrument, as the tune does)
    int anchor = top; { const int ref = liveMelodyRef(plan, target); int best = 0, cost = 1 << 20; for (int k = -4; k <= 4; ++k) { const int x = ref + 12 * k; if (x < d.low || x > d.high) continue; const int c = std::abs(k) * 10 + (x < d.comfortLow || x > d.comfortHigh ? 25 : 0); if (c < cost) { cost = c; best = k; } } anchor = top + 12 * best; }
    while (anchor > d.high - 2 && anchor - 12 >= d.low) anchor -= 12;
    while (anchor < d.low + 5 && anchor + 12 <= d.high) anchor += 12;
    auto inScale = [&] (int q) { return std::find(sc.begin(), sc.end(), ((q % 12) + 12) % 12) != sc.end() || std::find(pcs.begin(), pcs.end(), ((q % 12) + 12) % 12) != pcs.end(); };
    auto inChord = [&] (int q) { return std::find(pcs.begin(), pcs.end(), ((q % 12) + 12) % 12) != pcs.end(); };
    auto collect = [&] (int from, int to, bool chordOnly, int maxN) { std::vector<int> v; for (int q = from; q <= to && (int) v.size() < maxN; ++q) if (q >= d.low && q <= d.high && (chordOnly ? inChord(q) : inScale(q))) v.push_back(q); return v; };
    const auto kind = builtInFlourishes()[(size_t) sec.flourish].kind;
    r.velocity = std::clamp((int) std::lround(velocity * 0.82), 1, 127);
    r.art = Art::Auto;
    switch (kind) {
        case FlourishKind::RushingScales:   // a scale rushing up to your note, every two beats
            r.pitches = collect(anchor - 12, anchor, false, 9); r.figure = Figure::ArpUp; r.rate = Rate::Sixteenth; r.pat = 0x00ff; r.patLen = 16; break;
        case FlourishKind::WoodwindRuns:    // runs around your note, up and back
            r.pitches = collect(anchor - 5, anchor + 7, false, 8); r.figure = Figure::ArpUpDown; r.rate = Rate::Sixteenth; r.pat = 0x0fff; r.patLen = 16; break;
        case FlourishKind::HarpGliss: {     // a glissando through your chord, low to high and back
            const int lo = std::max(d.low, d.comfortLow); r.pitches = collect(lo, lo + 30, true, 12); r.figure = Figure::ArpUpDown; r.rate = Rate::SixteenthTriplet; break; }
        case FlourishKind::Sparkle:         // your chord's notes high above, at random
            r.pitches = collect(std::max(anchor + 7, d.comfortLow), d.high, true, 6); r.figure = Figure::ArpRandom; r.rate = Rate::Sixteenth; r.pat = 0xb6b6; r.patLen = 16; break;
        case FlourishKind::Trills: {        // a trill on your note: it and the next note of the key above
            int up = anchor + 1; while (up < anchor + 3 && !inScale(up)) ++up;
            if (anchor >= d.low && up <= d.high) r.pitches = {anchor, up};
            r.figure = Figure::ArpUpDown; r.rate = Rate::SixteenthTriplet; break; }
        case FlourishKind::BrassRips:       // a rip up into your chord, once a bar
            r.pitches = collect(anchor - 12, anchor, true, 4); r.figure = Figure::ArpUp; r.rate = Rate::SixteenthTriplet; r.pat = 0x000f; r.patLen = 12; r.velocity = std::clamp(r.velocity + 10, 1, 127); break;
        default: break;
    }
    if (all && (kind == FlourishKind::RushingScales || kind == FlourishKind::WoodwindRuns)) { r.pat = 0xffff; r.patLen = 16; }   // 1.57: all the time: wave after wave, as the playback
    if (r.pitches.size() < 2 && kind != FlourishKind::Trills) { r.pitches.clear(); return r; }
    r.playing = !r.pitches.empty();
    return r;
}
void smartHands(const std::vector<int>& held, bool anyTune, std::vector<int>& low, std::vector<int>& mid, std::vector<int>& top, int& boundary) {
    // 1.72.5 (your report of 10:17): before, a chord alone gave its top note to the lead, and a tune note still down under
    // the next one joined the chords. Now: your left hand (bass and chords) and your right hand (the tune), wherever they are
    low.clear(); mid.clear(); top.clear();
    if (held.empty()) return;
    boundary = std::clamp(boundary, 40, 90);
    if (!anyTune) { low.push_back(held.front()); mid.assign(held.begin() + 1, held.end()); return; }
    std::vector<int> L, R;
    bool two = false;
    if (held.size() >= 2 && held.back() - held.front() > 14) {   // wider than a hand: split at the widest gap
        size_t at = 1; int gap = -1;
        for (size_t i = 1; i < held.size(); ++i) if (held[i] - held[i - 1] > gap) { gap = held[i] - held[i - 1]; at = i; }
        L.assign(held.begin(), held.begin() + (long) at); R.assign(held.begin() + (long) at, held.end());
        two = gap >= 5 && R.back() >= boundary;   // the upper group reaches your right hand's side (else: one left hand, spread wide)
        if (two) boundary = std::clamp(std::min(R.front(), L.back() + 3), 40, 90);
    }
    if (!two) {   // one hand: which one, by where it sits
        double mean = 0; for (int k : held) mean += k; mean /= (double) held.size();
        L.clear(); R.clear();
        if (mean >= boundary) { R = held; if (held.front() < boundary) boundary = std::max(40, held.front()); }
        else { L = held; if (held.back() >= boundary) boundary = std::min(90, held.back() + 1); }
    }
    if (!L.empty()) { low.push_back(L.front()); mid.assign(L.begin() + 1, L.end()); }
    top = R;   // every note of your right hand is the tune (as the keyboard in two): legato never joins the chords
}
void smartHands(const std::vector<int>& held, bool anyTune, std::vector<int>& low, std::vector<int>& mid, std::vector<int>& top) {
    int b = kMelodyFrom; smartHands(held, anyTune, low, mid, top, b);
}
static std::atomic<int> gSmartSplit {kMelodyFrom}, gSmartFrom {-1};
int smartSplitNow(int yourSplit) { if (yourSplit >= 0 && gSmartFrom.load() != yourSplit) { gSmartFrom.store(yourSplit); gSmartSplit.store(yourSplit); } return gSmartSplit.load(); }
void smartHandsLive(const std::vector<int>& held, bool anyTune, int yourSplit, std::vector<int>& low, std::vector<int>& mid, std::vector<int>& top, bool update) {
    int b = smartSplitNow(yourSplit);
    smartHands(held, anyTune, low, mid, top, b);
    if (update) gSmartSplit.store(b);
}
static std::atomic<int> gLiveGen {0};   // 1.69.3: live forgets where it last went when the DAW starts (as the playback starts fresh)
void resetLiveMemory() { gLiveGen.fetch_add(1, std::memory_order_relaxed); gSmartFrom.store(-1); }
static double liveGenKey() { return (double) gLiveGen.load(std::memory_order_relaxed) * 1.0e9; }
thread_local double gLiveBeat = -1;   // 1.56: where in the song live is now (strong beats), set by setLiveBeat
void setLiveBeat(double beat) { gLiveBeat = beat; }
thread_local int gLivePressed = -1;   // 1.61: the key pressed in this moment (-1 none): its second voice is worked out afresh
void setLivePressed(int key) { gLivePressed = key; }
// 1.59: the key live plays in before the song has any notes (nothing recorded yet): from the keys you have been playing
// (a scale run, broken 3rds). Before, it was C major whatever you played; the playback then used the key it read from
// your take
thread_local std::vector<int> gLiveScale;
void setLiveScale(const std::vector<int>& sc) { gLiveScale = sc; }
static bool songEmpty(const Song& s) { for (auto& l : s.lines) if (!l.notes.empty()) return false; return true; }
static std::vector<int> liveScaleAt(const Song& s, int bar, bool seven) {
    if (songEmpty(s) && !gLiveScale.empty()) return gLiveScale;
    return seven ? voiceScale(s, bar) : scaleOf(s, bar);
}
std::vector<int> liveScaleFor(const Song& s, int bar) { return liveScaleAt(s, bar, true); }   // 1.68: the effects' scale
// 1.60: live plays a held or moving chord with the playback's own code (genChordFigure), on the chord you hold now: one
// rule, so live and the playback can't voice it differently (which chord note, which octave, the register, how each part
// moves to the next chord, the variation for this bar). Before, live had a copy of those rules, and the copy drifted
// 1.72: live, on the chord you hold: half time plays the figure twice as long (its round too), double time twice as fast
static void liveSpeed(const Plan& plan, int section, int p, const CellInfo& c, std::vector<PNote>& ev, double& round) {
    if (section < 0 || section >= (int) plan.sections.size() || ev.empty()) return;
    if (c.role == Role::Melody || c.role == Role::Counter || c.role == Role::Countermelody || c.role == Role::SecondVoice || c.role == Role::AsWritten || c.role == Role::Colour) return;
    const int sp = partSpeed(plan.sections[(size_t) section], p);
    if (sp < 0) { for (auto& x : ev) { x.start *= 2; x.len *= 2; } round *= 2; }
    else if (sp > 0) {
        std::vector<PNote> v;
        for (auto x : ev) { x.start /= 2; x.len = std::max(0.02, x.len / 2); v.push_back(x); x.start += round / 2; v.push_back(x); }
        std::stable_sort(v.begin(), v.end(), [] (const PNote& a, const PNote& b) { return a.start < b.start; });
        ev = std::move(v);
    }
}
static std::vector<int> playbackNotesLive(const Song& s, const Plan& plan, int section, int p, const CellInfo& c, const std::array<CellInfo, kParts>& lc, const std::vector<int>& held, bool arp, std::vector<PNote>* evOut = nullptr, double* evFrom = nullptr) {
    if (held.empty() || section < 0 || section >= (int) plan.sections.size()) return {};
    std::set<int> ps; for (int h : held) ps.insert(((h % 12) + 12) % 12);
    // the chord you hold, as a chord the song would read: the root with a 3rd and a 5th (else your lowest), the type that
    // has exactly your notes (else the closest)
    int root = -1;
    for (int h : held) { const int r = ((h % 12) + 12) % 12; if ((ps.count((r + 3) % 12) || ps.count((r + 4) % 12)) && (ps.count((r + 7) % 12) || ps.count((r + 6) % 12) || ps.count((r + 8) % 12))) { root = r; break; } }
    if (root < 0) root = ((held.front() % 12) + 12) % 12;
    const auto& T = orch::chordTypes(); int bestT = 0; double bs = -1e9;
    for (size_t ti = 0; ti < T.size(); ++ti) {
        std::set<int> tp; for (int iv : T[ti].iv) tp.insert((root + iv) % 12);
        int in = 0, extra = 0, miss = 0; for (int q : ps) (tp.count(q) ? in : extra)++; for (int q : tp) miss += ps.count(q) ? 0 : 1;
        const double sc = in - 2.0 * extra - 0.6 * miss - 0.01 * (double) ti;
        if (sc > bs) { bs = sc; bestT = (int) ti; }
    }
    const auto& sec = plan.sections[(size_t) section];
    const int liveBar = gLiveBeat >= 0 ? s.barAt(gLiveBeat + 1e-6) : sec.startBar;
    const int inSec = std::max(0, liveBar - sec.startBar);
    // a little song: this chord where you are in the section (so the variation of this bar is the playback's), in the song's
    // key and meter there, your chord notes as its chords line (the register follows your hands)
    Song m; m.bpm = s.bpm; m.num = s.numAt(liveBar); m.den = s.denAt(liveBar); m.bars = inSec + 2 + (movesInKey(c.figure) ? 8 : 0);   // 1.67: room for a whole round
    {   KeySpan k; if (const KeySpan* ks = s.keyAtBar(liveBar)) k = *ks;
        if (songEmpty(s) && gLiveScale.size() == 7) {   // the key of what you've played: the mode that has exactly those notes
            k.tonic = gLiveScale[0]; k.mode = 0;
            const auto& lib = orch::modeLibrary();
            for (size_t mi = 0; mi < lib.size(); ++mi) { if (lib[mi].steps.size() != 7) continue; bool same = true; for (int st : lib[mi].steps) same = same && std::find(gLiveScale.begin(), gLiveScale.end(), (k.tonic + st) % 12) != gLiveScale.end(); if (same) { k.mode = (int) mi; break; } }
        }
        k.startBar = 0; k.endBar = m.bars; m.keys = {k}; }
    const double bl = m.barLen(0), a0 = inSec * bl, a1 = a0 + (movesInKey(c.figure) ? std::max(2 * bl, std::ceil(16.0 / bl) * bl) : 2 * bl);   // 1.67: a whole round of a moving-in-key pattern (every step of its ladder)
    m.bars = std::max(m.bars, (int) std::ceil(a1 / bl) + 1);
    { ChordSpan ch; ch.start = a0; ch.end = a1; ch.bar = inSec; ch.chord.root = root; ch.chord.type = bestT; m.chords = {ch}; }
    { Line h {"Chords", LineRole::Harmony, {}, true}; int id = 1; for (int k : held) h.notes.push_back(SNote {a0, a1 - a0, k, 80, id++}); m.lines = {h}; }
    std::vector<int> harmP; for (int q = 0; q < kParts; ++q) if (lc[(size_t) q].role == Role::Harmony || lc[(size_t) q].role == Role::Pad) harmP.push_back(q);
    std::sort(harmP.begin(), harmP.end(), [] (int x, int y) { return part(x).comfortHigh > part(y).comfortHigh; });
    const int index = (int) (std::find(harmP.begin(), harmP.end(), p) - harmP.begin());
    CellInfo cc = c; cc.var = variationFor(plan, section, p); cc.yourRhythm = false;
    // its voice-leading memory: the note it played on your last chord (a new phrase starts from its register)
    static thread_local std::array<int, kParts> lastLive {}; static thread_local std::array<double, kParts> lastBeat {};
    static thread_local std::array<long, kParts> lastKey {}; static thread_local std::array<std::vector<int>, kParts> lastOut {}; static thread_local std::array<int, kParts> lastAfter {};
    static thread_local std::array<std::vector<PNote>, kParts> lastEv {}; static thread_local std::array<double, kParts> lastFrom {};   // 1.69.2: the notes themselves, for live to play
    static thread_local bool init = false; if (!init) { lastLive.fill(-1); lastBeat.fill(-1); lastKey.fill(-1); lastAfter.fill(-1); init = true; }
    const size_t pi = (size_t) p;
    // the playback keeps a part's place through its section: so does live (a short gap between two chords doesn't reset it)
    const double where = section * 100000.0 + sec.idea * 10.0 + (sec.lead >= 0 ? 1 : 0) + liveGenKey();   // a new section, or another idea there: from its register again (as the playback)
    if (lastBeat[pi] != where) { lastLive[pi] = -1; lastKey[pi] = -1; }
    lastBeat[pi] = where;
    long key = (long) root * 64 + bestT; for (int h : held) key = key * 131 + h; key = key * 97 + inSec / std::max(1, plan.varyEvery); key = key * 31 + (int) c.figure * 7 + cc.var; key = key * 29 + c.octave + 5 + c.regSemis * 3;
    if (section >= 0 && section < (int) plan.sections.size()) key = key * 3 + partSpeed(plan.sections[(size_t) section], p) + 1;   // 1.72
    if (key == lastKey[pi]) { if (evOut) *evOut = lastEv[pi]; if (evFrom) *evFrom = lastFrom[pi]; return lastOut[pi]; }
    // 1.69.3: a chord is led on from the chord before it, not from itself while you are still pressing its keys. The keys of a
    // chord arrive a few milliseconds apart: each partial chord (D, then D B, then D G B) moved the next one on, so the same
    // chord came out an octave apart depending on the order your fingers landed (your notes of 20:01). Now, while the keys
    // you hold only grow or shrink (a chord forming, the same chord again, letting go of it), every step starts from where
    // the part was before that chord; a different chord starts from where the last one went
    static thread_local std::array<std::vector<int>, kParts> lastHeldV {}; static thread_local std::array<int, kParts> formLive {}; static thread_local std::array<int, kParts> formRs {};
    static thread_local std::array<int, kParts> lastRs {}; static thread_local bool rinit = false; if (!rinit) { lastRs.fill(99); rinit = true; }
    if (lastKey[pi] == -1) { lastRs[pi] = 99; lastHeldV[pi].clear(); }
    {   // 1.69.5: the Register knob or the card's octave moved: from the new register, not led on from the old one (the same
        // chord pressed again kept the old register until you played somewhere else: your note of 26 Nov, 12:16)
        static thread_local std::array<int, kParts> lastReg {}; static thread_local bool reginit = false; if (!reginit) { lastReg.fill(-9999); reginit = true; }
        const int reg = c.regSemis * 16 + c.octave;
        if (lastReg[pi] != -9999 && lastReg[pi] != reg) { lastHeldV[pi].clear(); lastAfter[pi] = -1; lastLive[pi] = -1; lastRs[pi] = 99; }
        lastReg[pi] = reg;
    }
    auto within = [] (const std::vector<int>& a, const std::vector<int>& b) { return std::includes(b.begin(), b.end(), a.begin(), a.end()); };   // sorted
    std::vector<int> hs = held; std::sort(hs.begin(), hs.end());
    const bool sameChord = !lastHeldV[pi].empty() && (within(lastHeldV[pi], hs) || within(hs, lastHeldV[pi]));
    if (!sameChord) { formLive[pi] = lastKey[pi] != -1 ? lastAfter[pi] : lastLive[pi]; formRs[pi] = lastRs[pi]; }
    lastLive[pi] = formLive[pi]; lastRs[pi] = formRs[pi];
    lastHeldV[pi] = hs;
    std::vector<SNote> none; std::vector<PNote> out;
    Gen g {m, none, none, out, p, cc, a0, a1, 0.0f};
    g.melodyRef = std::clamp(plan.splitLive + 7, 60, 84); g.runStart = 0; g.every = std::max(1, plan.varyEvery);
    g.lastPitch = lastLive[pi]; g.handsRs = lastRs[pi];
    std::vector<int> ladder;   // 1.67: a scale figure: the ladder it walks, as the playback has it (every step, in order)
    if (isScaleArp(c.figure)) g.ladderOut = &ladder;
    if (isPiano(p) && c.role != Role::AsWritten && c.role != Role::Colour) genPiano(g);   // 1.69.2: a piano plays the pianist's own way, as in the playback
    else if (!c.pattern.empty() && (section >= 0 && section < (int) plan.sections.size() ? plan.sections[(size_t) section].cells[(size_t) p] : plan.live.cells[(size_t) p]).figure == Figure::Auto) genPattern(g, c.pattern, c.patBase, c.patBars);   // 1.81: your figure, on the chord you hold (1.82.5: unless its card chose another)
    else genChordFigure(g, std::max(0, index), (int) harmP.size(), c.role == Role::Pad && !part(p).chords);
    lastRs[pi] = g.handsRs;
    std::vector<int> v;
    for (auto& n : out) if (arp ? (n.start < a1 - 1e-6) : (n.start < a0 + bl - 1e-6)) v.push_back(n.pitch);
    std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end());
    if (!ladder.empty() && !v.empty() && ladder.size() <= 12) {   // live counts the same ladder (a pattern or a variation that skips a step can't shift it)
        bool same = true; for (int q : v) same = same && std::find(ladder.begin(), ladder.end(), q) != ladder.end();
        if (same) v = ladder;
    }
    lastKey[pi] = key; lastOut[pi] = v; lastAfter[pi] = g.lastPitch >= 0 ? g.lastPitch : (v.empty() ? -1 : v.front());
    {   std::vector<PNote> ev; for (auto& n : out) if (n.start >= a0 - 1e-6 && n.start < a1 - 1e-6) { PNote x = n; x.start -= a0; ev.push_back(x); }
        double rd = a1 - a0; liveSpeed(plan, section, p, c, ev, rd);   // 1.72
        lastEv[pi] = ev; lastFrom[pi] = rd; if (evOut) *evOut = ev; if (evFrom) *evFrom = rd; }
    return v;
}
// 1.69.2: a bass or a rhythm part's notes, as the playback writes them on the chord you hold (genBass, genRhythm on a
// little song of that chord): live plays them step by step, as it does the chord parts' (playbackNotesLive)
static bool liveOwnNotes(const Song& s, const Plan& plan, int section, int p, const CellInfo& c, const std::vector<int>& held, int low, bool bass, std::vector<PNote>& ev, double& round) {
    if (held.empty() || section < 0 || section >= (int) plan.sections.size()) return false;
    std::set<int> ps; for (int h : held) ps.insert(((h % 12) + 12) % 12);
    int root = -1;
    for (int h : held) { const int r = ((h % 12) + 12) % 12; if ((ps.count((r + 3) % 12) || ps.count((r + 4) % 12)) && (ps.count((r + 7) % 12) || ps.count((r + 6) % 12) || ps.count((r + 8) % 12))) { root = r; break; } }
    if (root < 0) root = ((held.front() % 12) + 12) % 12;
    const auto& T = orch::chordTypes(); int bestT = 0; double bs = -1e9;
    for (size_t ti = 0; ti < T.size(); ++ti) {
        std::set<int> tp; for (int iv : T[ti].iv) tp.insert((root + iv) % 12);
        int in = 0, extra = 0, miss = 0; for (int q : ps) (tp.count(q) ? in : extra)++; for (int q : tp) miss += ps.count(q) ? 0 : 1;
        const double sc = in - 2.0 * extra - 0.6 * miss - 0.01 * (double) ti;
        if (sc > bs) { bs = sc; bestT = (int) ti; }
    }
    const auto& sec = plan.sections[(size_t) section];
    const int liveBar = gLiveBeat >= 0 ? s.barAt(gLiveBeat + 1e-6) : sec.startBar;
    const int inSec = std::max(0, liveBar - sec.startBar);
    Song m; m.bpm = s.bpm; m.num = s.numAt(liveBar); m.den = s.denAt(liveBar); m.bars = inSec + 3;
    {   KeySpan k; if (const KeySpan* ks = s.keyAtBar(liveBar)) k = *ks;
        if (songEmpty(s) && gLiveScale.size() == 7) { k.tonic = gLiveScale[0]; k.mode = 0; }
        k.startBar = 0; k.endBar = m.bars; m.keys = {k}; }
    const double bl = m.barLen(0), a0 = inSec * bl, a1 = a0 + 2 * bl;
    { ChordSpan ch; ch.start = a0; ch.end = a1; ch.bar = inSec; ch.chord.root = root; ch.chord.type = bestT; ch.chord.bass = ((low % 12) + 12) % 12; m.chords = {ch}; }
    { Line h {"Chords", LineRole::Harmony, {}, true}; int id = 1; for (int k : held) h.notes.push_back(SNote {a0, a1 - a0, k, 80, id++}); m.lines = {h}; }
    std::vector<SNote> none, bassLine; bassLine.push_back(SNote {a0, a1 - a0, low, 80, 999});
    CellInfo cc = c; cc.var = variationFor(plan, section, p); cc.yourRhythm = false;
    std::vector<PNote> out;
    Gen g {m, none, bassLine, out, p, cc, a0, a1, 0.0f};
    g.melodyRef = std::clamp(plan.splitLive + 7, 60, 84); g.runStart = 0; g.every = std::max(1, plan.varyEvery);
    if (bass) genBass(g); else genRhythm(g);
    ev.clear(); for (auto& n : out) if (n.start >= a0 - 1e-6 && n.start < a1 - 1e-6) { PNote x = n; x.start -= a0; ev.push_back(x); }
    round = a1 - a0;
    liveSpeed(plan, section, p, c, ev, round);   // 1.72
    {   // a walk's chromatic steps lead into the next chord, which live can't know while you hold this one: then live keeps its
        // simpler figure (as 1.69.1) rather than lead somewhere the song doesn't go
        std::set<int> ok = ps; for (int q : liveScaleFor(s, liveBar)) ok.insert(((q % 12) + 12) % 12);
        for (auto& n : ev) if (!ok.count(((n.pitch % 12) + 12) % 12)) return false;
    }
    return !ev.empty();
}
LiveRecipe liveRecipe(const Song& s, const Plan& plan, int section, int p, const std::vector<int>& heldIn, int velocity, float build, int target, int line, const std::vector<int>& mono) {
    LiveRecipe r;
    std::vector<PNote> seqEv; double seqRound = 0;   // 1.69.2: the playback's notes for this chord (from playbackNotesLive)
    if (heldIn.empty()) return r;
    std::vector<int> monoS = mono;   // the top of each group of keys pressed together (moved with its zone)
    if (isDrum(p)) return r;   // drums don't play chords live
    const auto lc = liveCells(s, plan, section);
    CellInfo c0 = lc[(size_t) p];
    std::vector<int> held = heldIn;
    std::sort(held.begin(), held.end());
    std::vector<int> chordKeys;   // 1.57: the chord under your tune (the second voice's chord on the strong beats)
    if (target == 1 && line == (int) LineRole::Flourish) {   // 1.2: your own flourish: the section's flourish instruments, exactly as you play
        std::array<CellInfo, kParts> cells; for (int q = 0; q < kParts; ++q) cells[(size_t) q] = resolveCell(plan, s, section, q, plan.colour);
        auto fp = flourishPartsFor(plan, section, &cells);
        if (fp.empty()) fp = fallbackFlourish(plan, section);
        if (std::find(fp.begin(), fp.end(), p) == fp.end()) return r;
        c0.role = Role::AsWritten; c0.octave = 0; c0.userOct = 0;
    } else if (target == 1 && line >= 0 && line != (int) LineRole::Other) {   // only the instruments of the line you draw into
        bool any = false;
        for (int q = 0; q < kParts && !any; ++q) if (!isDrum(q)) { const Role rq = lc[(size_t) q].role; any = rq != Role::Rest && roleOfLine(rq, line); }
        const bool own = line == (int) LineRole::SecondVoice || line == (int) LineRole::Counter;
        if (any) { if (c0.role == Role::Rest || !roleOfLine(c0.role, line)) return r; }
        else if (own && p == standInFor(s, plan, section)) c0.role = Role::Melody;
        else return r;
        if (own) c0.role = Role::Melody;   // your own second voice or counter-line: exactly what you play
    } else if (target == 3) {   // one instrument, exactly as you play (notes outside its range: silent)
        if (p != line) return r;
        const auto& d = part(p);
        std::vector<int> in; for (int k : held) if (k >= d.low && k <= d.high) in.push_back(k);
        if (in.empty()) return r;
        r.pitches = d.chords || d.family == Family::Strings ? in : std::vector<int> {in.back()};
        r.figure = Figure::Sustain; r.rate = Rate::Quarter;
        r.velocity = std::clamp(velocity, 1, 127);
        // 1.70.7: exactly your keys: the section's job for this instrument (its rhythm, how many notes it plays) is not
        // put on them (your report of 21:11: a chord held on Piano 1 came out as the section's piano part, one note), and
        // a chord you hold sounds as a chord
        r.exactKeys = true; r.asIs = true;
        Art a = d.family == Family::Strings || d.family == Family::Brass || d.family == Family::Woodwind ? (r.pitches.size() == 1 ? Art::Legato : Art::Sustain) : Art::Auto;
        if (!artFitsPart(p, a)) a = Art::Auto;
        r.art = a; r.playing = true;
        return r;
    } else if (target == 2 || target == 4) {
        // by register. 2, the keyboard in two (Logic's names, middle C = C3): below C4 the rhythm section
        // (your lowest note there is the bass, the rest the chords), C4 and up the melody (every note).
        // 4, follows your hands: your lowest note the bass, your highest the lead, the rest the chords.
        // The second voice follows the tune at the idea's interval; the counter-line stays out.
        std::vector<int> low, mid, top;
        if (target == 2) {
            // a rhythm idea with no lead on it (nobody plays a tune): the whole keyboard is the bass and chords
            bool anyTune = false;
            for (int q = 0; q < kParts && !anyTune; ++q) if (!isDrum(q)) { const Role rq = lc[(size_t) q].role; anyTune = rq == Role::Melody || rq == Role::SecondVoice || rq == Role::Colour; }
            const int split = anyTune ? plan.splitLive : 128;
            for (int k : held) (k >= split ? top : mid).push_back(k);
            if (!mid.empty()) { low.push_back(mid.front()); mid.erase(mid.begin()); }
            // the zones moved by octaves (knobs): the bass and chords, the melody
            for (auto& k : top) k += 12 * plan.melOct;
            for (auto& k : mid) k += 12 * plan.bassOct;
            for (auto& k : low) k += 12 * plan.bassOct;
            for (auto& k : monoS) k += 12 * (k >= split ? plan.melOct : plan.bassOct);
            if (c0.role == Role::SecondVoice) { if (top.empty()) return r; chordKeys = low; chordKeys.insert(chordKeys.end(), mid.begin(), mid.end()); held = top; goto zoned; }
        }
        else {   // 1.37: the Smart rule shared with recording (smartHands)
            bool anyTune = false;
            for (int q = 0; q < kParts && !anyTune; ++q) if (!isDrum(q)) { const Role rq = lc[(size_t) q].role; anyTune = rq == Role::Melody || rq == Role::SecondVoice || rq == Role::Colour; }
            smartHandsLive(held, anyTune, -1, low, mid, top, false);   // where the processor put it for these keys
            if (c0.role == Role::SecondVoice) { if (top.empty()) return r; chordKeys = low; chordKeys.insert(chordKeys.end(), mid.begin(), mid.end()); held = top; goto zoned; }   // 1.72.5: the second voice under your tune, as the keyboard in two
        }
        const Role rr = c0.role;
        if (rr == Role::Counter || rr == Role::SecondVoice) return r;
        if (rr == Role::Bass) { held = low; if (c0.yourRhythm && plan.divisi[(size_t) p] != 0) { held.insert(held.end(), mid.begin(), mid.end()); std::sort(held.begin(), held.end()); } }   // 1.69.11: As is with Divisi: the bass instruments get your chord keys too
        else if (rr == Role::Melody || rr == Role::Colour) held = top;
        else { held = mid; if (!held.empty()) held.insert(held.begin(), low.begin(), low.end()); std::sort(held.begin(), held.end()); }
        if (held.empty()) return r;
    }
    zoned:
    if (c0.role == Role::Rest) return r;
    if (build < 1.0f && build < liveEntry(c0.role, p)) return r;   // not yet: the wheel brings it in
    CellInfo c = c0;
    if (build < 1.0f) {   // the figures get busier as the wheel rises: held, then pulsing, then the idea's own
        const bool moving = c.figure != Figure::Sustain && c.figure != Figure::Swell && c.figure != Figure::Tremolo && c.figure != Figure::Line;
        if (moving && build < 0.3f) c.figure = Figure::Sustain;
        else if (moving && build < 0.6f) { c.figure = Figure::Pulse; c.rate = Rate::Quarter; }
    }
    std::vector<int> pcs;
    for (int h : held) { const int pc = h % 12; if (std::find(pcs.begin(), pcs.end(), pc) == pcs.end()) pcs.push_back(pc); }
    const auto& d = part(p);
    // the register follows your hands: the same chord an octave higher lifts the orchestra an octave
    // (each instrument only where it still fits; the others stay where they are)
    double mean = 0; for (int h : held) mean += h; mean /= (double) held.size();
    // 1.61: kept per part while your hands stay in one position, from the start of the section (and its idea), as the playback
    static thread_local std::array<int, kParts> zoneOf {}; static thread_local std::array<double, kParts> zoneWhere {}; static thread_local bool zinit = false;
    if (!zinit) { zoneOf.fill(99); zoneWhere.fill(-1); zinit = true; }
    {   const bool hasSec = section >= 0 && section < (int) plan.sections.size();
        const double where = (hasSec ? section * 100000.0 + plan.sections[(size_t) section].idea * 10.0 + (plan.sections[(size_t) section].lead >= 0 ? 1 : 0) : -7.0) + liveGenKey();
        if (zoneWhere[(size_t) p] != where) { zoneOf[(size_t) p] = 99; zoneWhere[(size_t) p] = where; } }
    // 1.69.3: the same chord pressed again goes where it went the first time (the zone's memory moved it an octave now and then)
    // (and a chord still forming, its keys arriving one by one, is that chord: its first key alone doesn't decide the zone)
    static thread_local std::array<std::vector<int>, kParts> zoneHeldV {}; static thread_local std::array<int, kParts> zoneBefore {};
    std::vector<int> hz = held; std::sort(hz.begin(), hz.end());
    auto withinZ = [] (const std::vector<int>& a, const std::vector<int>& b) { return std::includes(b.begin(), b.end(), a.begin(), a.end()); };
    if (zoneOf[(size_t) p] == 99) zoneHeldV[(size_t) p].clear();
    const bool sameChordZ = !zoneHeldV[(size_t) p].empty() && (withinZ(zoneHeldV[(size_t) p], hz) || withinZ(hz, zoneHeldV[(size_t) p]));
    if (!sameChordZ) zoneBefore[(size_t) p] = zoneOf[(size_t) p];
    const int regShift = handsZone(mean, zoneBefore[(size_t) p]); zoneOf[(size_t) p] = regShift;
    zoneHeldV[(size_t) p] = hz;
    auto lifted = [&] (int target, int margin) { const int t = target + 12 * regShift; if (t >= d.low + 2 && t <= d.high - margin) return t;
        return d.high - margin > d.low + 2 ? std::clamp(t, d.low + 2, d.high - margin) : target; };   // 1.62: as the playback
    // 1.15: your octave (the card, Sections) after the register of your hands: before, the hands' move could cancel it
    auto withOct = [&] (int t) { int q = t + 12 * c.octave; while (q > d.high - 2 && q - 12 >= d.low) q -= 12; while (q < d.low + 2 && q + 12 <= d.high) q += 12; return q; };
    const int centre = withOct(lifted((d.comfortLow + d.comfortHigh) / 2 + c.regSemis, 5));   // 1.59: the Register knob, as the playback
    const int top = held.back(), low = held.front();
    // a tune you play moves an instrument by whole octaves into its range (the horns under the
    // violins), never silences it; the comfortable range first, then the whole range
    auto intoRange = [&] (int q) {
        int best = 0, bestCost = 1 << 20;
        for (int k = -4; k <= 4; ++k) {
            const int x = q + 12 * k;
            if (x < d.low || x > d.high) continue;
            const int cost = std::abs(k) * 10 + (x < d.comfortLow || x > d.comfortHigh ? 25 : 0);
            if (cost < bestCost) { bestCost = cost; best = k; }
        }
        return best * 12;   // 0 with no fit: the caller drops the note
    };
    r.figure = c.figure; r.rate = c.rate == Rate::Auto ? defaultRate(c.figure) : c.rate;
    if (section >= 0 && section < (int) plan.sections.size() && c.role != Role::Melody && c.role != Role::Counter && c.role != Role::Countermelody && c.role != Role::SecondVoice && c.role != Role::AsWritten && c.role != Role::Colour) {
        const int sp = partSpeed(plan.sections[(size_t) section], p);   // 1.72: half or double time, live too
        if (sp < 0) r.rate = slower(r.rate); else if (sp > 0) r.rate = faster(r.rate);
    }
    r.velocity = std::clamp((velocity + velFor(c.level)) / 2, 1, 127);
    if (c.role == Role::Rhythm && !isDrum(p) && d.family != Family::Percussion && walksChord(c.figure)) c.role = Role::Harmony;   // 1.57: as the playback
    switch (c.role) {
        // the note you play, as it is: outside the instrument's range it stays silent (never moved to another octave)
        case Role::Melody: {
            // your tune as you play it: every key you hold is a note, from when you press it to when you let
            // go (overlap two and the library hears legato; its velocity threshold picks the portamento).
            // Strings and keys take every key; a wind or brass player takes the top of keys pressed together.
            // One octave move for the whole hand (from the top note), so the line stays as you play it.
            // 1.4.6: into range first, then your octave (Sections > Octave, the idea's octave): fitting it
            // afterwards undid it. Past the top or bottom of the instrument, the octave folds back one step
            // 1.9.6: the octave move is the instrument's, not each note's: worked out once from the middle of where you play
            // the tune (C5 with the keyboard in two), so a line keeps its shape across the whole range. Before, every note
            // found its own octave, and a tune going up past the comfortable range fell back an octave: one octave, repeated
            (void) plan.melOct;   // the Melody octave knob moved your keys already: the move below keeps it
            const int ref = liveMelodyRef(plan, target);
            int oc = c.octave; int shift = intoRange(ref) + 12 * oc;
            while (oc != 0 && (top + shift > d.high || top + shift < d.low)) { oc += oc > 0 ? -1 : 1; shift = intoRange(ref) + 12 * oc; }   // your octave, where the note you play still fits
            std::vector<int> keysNow;
            if (d.chords || (d.family == Family::Strings && !soloEnsemble(plan, section))) keysNow = held;
            else if (target == 1 || target == 2) { for (int k : monoS) if (std::find(held.begin(), held.end(), k) != held.end()) keysNow.push_back(k); }
            if (keysNow.empty()) keysNow = {top};
            for (int h : keysNow) { int q = h + shift; while (q > d.high && q - 12 >= d.low) q -= 12; while (q < d.low && q + 12 <= d.high) q += 12; if (q >= d.low && q <= d.high) r.pitches.push_back(q); }   // past its top or bottom: the nearest octave it has
            if (isPiano(p) && c.level >= 2 && c.octave <= 0) { const auto one = r.pitches; for (int q : one) if (q + 12 <= d.high) r.pitches.push_back(q + 12); }   // 1.52: loud, in octaves, as playback has it
            std::sort(r.pitches.begin(), r.pitches.end()); r.pitches.erase(std::unique(r.pitches.begin(), r.pitches.end()), r.pitches.end());
            r.figure = Figure::Sustain; break; }   // the tune is free: it sounds when you play it
        case Role::Counter: r.pitches = {nearestPc(held.size() > 1 ? held[held.size() - 2] % 12 : top % 12, centre, p)}; r.figure = Figure::Sustain; break;
        case Role::SecondVoice: {   // live: the interval of its variation under (or over) each note of your tune
            const SecondVoiceKind& k = kSecond[(size_t) (std::clamp(variationFor(plan, section, p), 1, kVariations) - 1)]   /* 1.2: the idea's interval (live had none: always SMART) */;
            std::vector<int> keysNow;
            if (target == 1 || target == 2) for (int x : monoS) if (std::find(held.begin(), held.end(), x) != held.end()) keysNow.push_back(x);
            if (keysNow.empty()) keysNow = {top};
            const int vref = moveInScale(liveScaleAt(s, 0, true), liveMelodyRef(plan, target), k.dir * k.steps);
            const int lshift = tuneShiftOf(lc, liveMelodyRef(plan, target));   // 1.59: from the tune as it sounds, as the playback
            const int shift = lshift > -1000 ? secondVoiceShift(vref, lshift, p, c.octave) - 12 * c.octave : intoRange(vref + 12 * c.octave);
            // 1.56: the same choice as the written song (genSecondVoice): SMART picks 3rds, 6ths or a 4th, on the chord on the
            // strong beats; "on the chord" moves to a chord note on the strong beats. Live only counted steps in the scale,
            // so on a fast line it played other notes than the playback
            const double beatNow = gLiveBeat;
            const bool strongNow = beatNow < 0 || strongBeatNear(beatNow, s) > 0.4;
            const auto scNow = liveScaleAt(s, beatNow >= 0 ? s.barAt(beatNow + 1e-6) : 0, true);
            // 1.57: the chord is the one your other hand holds (not the tune's own keys still down in a legato line);
            // with no chord held, the song's chord there
            std::vector<int> chordPcs; int bassPcNow = -1;
            {   std::vector<int> under = chordKeys;
                if (target != 2) for (int h : held) if (std::find(keysNow.begin(), keysNow.end(), h) == keysNow.end() && std::find(monoS.begin(), monoS.end(), h) == monoS.end()) under.push_back(h);
                std::sort(under.begin(), under.end());
                for (int h : under) { const int pc = ((h % 12) + 12) % 12; if (bassPcNow < 0) bassPcNow = pc; if (std::find(chordPcs.begin(), chordPcs.end(), pc) == chordPcs.end()) chordPcs.push_back(pc); }
                if (chordPcs.empty() && beatNow >= 0) if (const ChordSpan* ch = s.chordAt(beatNow)) if (ch->chord.valid()) { chordPcs = orch::chordPcs(ch->chord); bassPcNow = ch->chord.bass >= 0 ? ch->chord.bass : ch->chord.root; }
                if (chordPcs.empty()) chordPcs = pcs; }
            auto voiceOf = [&] (int x) {
                if (k.smart) return smartSecondVoice(x, chordPcs, scNow, -1, strongNow, bassPcNow);
                int pp = moveInScale(scNow, x, k.dir * k.steps);
                if (k.chordTones && strongNow) { int best = pp, bd = 99; for (int q = pp - 2; q <= pp + 2; ++q) if (std::find(chordPcs.begin(), chordPcs.end(), ((q % 12) + 12) % 12) != chordPcs.end() && std::abs(q - pp) < bd && q != x) { bd = std::abs(q - pp); best = q; } pp = best; }
                return pp;
            };
            // 1.61: each tune note gets its second voice once, when you press it (on the beat it starts on), and keeps it while
            // you hold it, as the playback writes one note under each note of the tune. Before, it was worked out again every
            // moment: a note pressed on the strong beat took a chord note, and a block later (no longer on the beat) the
            // scale step: on fast runs the second voice changed under a held note, and came in a moment late
            static thread_local std::array<std::map<int, int>, kParts> svMemo; static thread_local std::array<long, kParts> svSig {};
            {   const bool hs = section >= 0 && section < (int) plan.sections.size();
                const long sig = (long) section * 1000003L + (hs ? plan.sections[(size_t) section].idea + 7 : 0) * 7919L + (hs ? plan.sections[(size_t) section].lead + 7 : 0) * 104729L + (long) (&k - kSecond) * 31L + c.octave * 7L + shift;
                if (svSig[(size_t) p] != sig) { svMemo[(size_t) p].clear(); svSig[(size_t) p] = sig; }
                auto& memo = svMemo[(size_t) p];
                for (auto it = memo.begin(); it != memo.end();) { if (it->first == (gLivePressed < 0 ? -1000 : gLivePressed + (target == 2 && gLivePressed >= plan.splitLive ? 12 * plan.melOct : 0)) || std::find(keysNow.begin(), keysNow.end(), it->first) == keysNow.end()) it = memo.erase(it); else ++it; } }
            for (int x : keysNow) {
                auto& memo = svMemo[(size_t) p];
                int q;
                bool isNew = false;
                if (auto it = memo.find(x); it != memo.end()) q = it->second;
                else { q = voiceOf(x) + 12 * c.octave + shift; while (q > d.high && q - 12 >= d.low) q -= 12; while (q < d.low && q + 12 <= d.high) q += 12; memo[x] = q; isNew = true; }
                if (q >= d.low && q <= d.high) { r.pitches.push_back(q); if (isNew) r.fresh = q; } }
            std::sort(r.pitches.begin(), r.pitches.end()); r.pitches.erase(std::unique(r.pitches.begin(), r.pitches.end()), r.pitches.end());
            if (r.fresh >= 0) r.fresh = (int) (std::find(r.pitches.begin(), r.pitches.end(), r.fresh) - r.pitches.begin());   // its index
            r.figure = Figure::Sustain; break;
        }
        case Role::AsWritten: {   // as it is: exactly what you play (where the instrument reaches)
            for (int h : held) { const int q = h + 12 * c.octave; if (q >= d.low && q <= d.high) r.pitches.push_back(q); }
            r.figure = Figure::Sustain; break;
        }
        case Role::Bass:
            if (c.yourRhythm && plan.divisi[(size_t) p] != 0) {   // 1.69.11 As is with Divisi: your lowest keys, up to a2 / a3 (all: Library)
                std::vector<int> v; for (int h : held) v.push_back(foldInto(h + 12 * c.octave, d.low, d.high));
                for (int q : keepVoices(v, plan.divisi[(size_t) p] == 1 ? 16 : plan.divisi[(size_t) p], true)) if (q >= d.low && q <= d.high) r.pitches.push_back(q);
                r.exactKeys = true; r.figure = Figure::Sustain; break;
            }
            if (c.yourRhythm) {   // 1.2 As is: your lowest key, where the instrument has it (else the nearest octave): nothing re-voiced
                int q = low + 12 * c.octave; while (q < d.low) q += 12; while (q > d.high) q -= 12;
                if (q >= d.low && q <= d.high) r.pitches = {q};
                r.figure = Figure::Sustain; break;
            }
            {   // 1.60: as the playback's bass (genBass): from its home, then each chord's bass the nearest to the last one
                static thread_local std::array<int, kParts> lastBass {}; static thread_local std::array<int, kParts> lastBassSec {}; static thread_local std::array<int, kParts> lastBassPc {}; static thread_local bool binit = false;
                if (!binit) { lastBass.fill(-1); lastBassSec.fill(-99); lastBassPc.fill(-1); binit = true; }
                const size_t pi = (size_t) p;
                { const int where = (section >= 0 && section < (int) plan.sections.size() ? section * 100000 + plan.sections[(size_t) section].idea : -1) + 7919 * gLiveGen.load(std::memory_order_relaxed);
                  if (lastBassSec[pi] != where) { lastBass[pi] = -1; lastBassPc[pi] = -1; lastBassSec[pi] = where; } }
                const int pc = ((low % 12) + 12) % 12;
                static thread_local std::array<int, kParts> lastBassOut {};
                if (pc != lastBassPc[pi]) {   // a new bass note: from the last one (the same chord keeps it)
                    const int home = d.comfortLow + 5 + c.octave * 12;
                    const int q = nearestPc(pc, lastBassOut[pi] > 0 && lastBass[pi] >= 0 ? lastBassOut[pi] : home, p);
                    lastBassOut[pi] = q; lastBass[pi] = q; lastBassPc[pi] = pc;
                }
                r.pitches = {lastBassOut[pi]};
                if (c.figure != Figure::Sustain && c.figure != Figure::Swell && c.figure != Figure::Tremolo && c.figure != Figure::Line) {   // 1.69.2: its figure, as the playback writes it
                    std::vector<PNote> ev; double rd = 0;
                    if (liveOwnNotes(s, plan, section, p, c, heldIn, low, true, ev, rd)) {
                        int rootN = ev.front().pitch; for (auto& x : ev) if (((x.pitch - lastBassOut[pi]) % 12 + 12) % 12 == 0) { rootN = x.pitch; break; }
                        const int sh = 12 * (int) std::lround((lastBassOut[pi] - rootN) / 12.0);
                        for (auto& x : ev) { x.pitch += sh; while (x.pitch < d.low) x.pitch += 12; while (x.pitch > d.high) x.pitch -= 12; }
                        seqEv = ev; seqRound = rd;
                    }
                }
            }
            break;
        case Role::Rhythm: {
            if (d.family == Family::Percussion) {   // 1.60: timpani: the key's home note or its dominant, whichever your chord has (as the playback)
                int ton = -1;
                if (songEmpty(s) && gLiveScale.size() == 7) ton = gLiveScale[0];
                else if (const KeySpan* ks = s.keyAtBar(gLiveBeat >= 0 ? s.barAt(gLiveBeat + 1e-6) : 0)) ton = ks->tonic;
                int pc = low % 12;
                if (ton >= 0) { const int dom = (ton + 7) % 12; if (std::find(pcs.begin(), pcs.end(), ton) != pcs.end()) pc = ton; else if (std::find(pcs.begin(), pcs.end(), dom) != pcs.end()) pc = dom; }
                r.pitches = {nearestPc(pc, 45, p)};
            } else {
                r.pitches = {nearestPc(low % 12, centre, p)};
                if (c.figure != Figure::Sustain && c.figure != Figure::Swell && c.figure != Figure::Tremolo && c.figure != Figure::Line) {   // 1.69.2: stabs, pulses: as the playback writes them
                    std::vector<PNote> ev; double rd = 0;
                    if (liveOwnNotes(s, plan, section, p, c, heldIn, low, false, ev, rd)) { seqEv = ev; seqRound = rd; }
                }
            }
            break; }
        case Role::Colour: {
            // 1.57: as the playback (genColour): the tune's important notes only, the strong beats and the long ones. Live
            // can't know how long you'll hold a note, so a slow tune (the last note a beat or longer) counts as long; on a
            // fast line the colour sparkles on the strong beats instead of every note
            {   static thread_local std::array<double, kParts> lastOn {}; static thread_local std::array<int, kParts> lastTop {}; static thread_local std::array<double, kParts> lastGap {};
                static thread_local bool init = false; if (!init) { lastOn.fill(-1); lastTop.fill(-1); lastGap.fill(99); init = true; }
                const double bn = gLiveBeat;
                if (bn >= 0) {
                    const size_t pi = (size_t) p;
                    if (top != lastTop[pi]) { lastGap[pi] = lastOn[pi] >= 0 && bn > lastOn[pi] ? bn - lastOn[pi] : 99; lastOn[pi] = bn; lastTop[pi] = top; }
                    const bool strongHere = strongBeatNear(lastOn[pi], s) > 0.4;
                    if (!strongHere && lastGap[pi] < 0.9) return r;
                }
            }
            const int q = fitRange(top + 12, p, c.octave); if (q >= d.low && q <= d.high) r.pitches = {q}; r.figure = Figure::Sustain; break; }   // 1.57: the octave the playback gives it (genColour)
        case Role::Pad: case Role::Harmony: {
            r.chordal = !c.yourRhythm;
            if (c.yourRhythm) {   // 1.2 As is: exactly the keys you hold that this instrument reaches; letting go of one only stops it
                for (int h : held) { const int q = h + 12 * c.octave; if (q >= d.low && q <= d.high) r.pitches.push_back(q); }
                if (plan.divisi[(size_t) p] != 0) { r.pitches = keepVoices(r.pitches, plan.divisi[(size_t) p] == 1 ? 16 : plan.divisi[(size_t) p], false); r.exactKeys = true; }   // 1.69.11
                r.figure = Figure::Sustain; break;
            }
            // the chord across the part's range: for figures, a ladder of chord tones
            const bool moving = c.figure != Figure::Sustain && c.figure != Figure::Swell && c.figure != Figure::Tremolo && c.figure != Figure::Line;
            // a moving figure walks every note you hold (a 7th, a 9th...), whatever the idea's chords were
            const bool chordsHere = d.chords || (plan.divisi[(size_t) p] == 1 && !soloEnsemble(plan, section));   // 1.2: a library that divides gets whole chords (1.9.4: one player doesn't)
            {   // 1.60: held, pulsing and arpeggiated chords: the playback's own code on the chord you hold (playbackNotesLive)
                const bool still = c.figure == Figure::Sustain || c.figure == Figure::Swell || c.figure == Figure::Tremolo || c.figure == Figure::Pulse || c.figure == Figure::Hits || c.figure == Figure::March || c.figure == Figure::PizzWalk;
                const bool arp = !c.pattern.empty() || isArpFigure(c.figure) || isScaleArp(c.figure) || c.figure == Figure::Broken || c.figure == Figure::Alberti || c.figure == Figure::Ostinato || c.figure == Figure::Waltz || c.figure == Figure::Runs;
                if (still || arp) { auto v = playbackNotesLive(s, plan, section, p, c, lc, held, arp, &seqEv, &seqRound); if (!v.empty()) { r.pitches = v; break; } }
            }
            // 1.56: a pulse (and a march, stabs) strikes its notes together: as many as the song gives this part (one chord
            // tone, two for a pad; the whole chord only where the library divides). It was a ladder of four or more, all
            // struck at once: live played chords where the song plays one shimmering line
            const bool pulseLike = c.figure == Figure::Pulse || c.figure == Figure::March || c.figure == Figure::PizzWalk || c.figure == Figure::Hits;
            const int count = (moving && !pulseLike) ? std::max(chordsHere ? 8 : 4, (int) pcs.size() + 1) : (chordsHere ? std::max(4, (int) pcs.size()) : (c.role == Role::Pad ? 2 : 1));
            // each harmony part starts on a different chord tone
            static const int offset[kParts] = {2, 1, 1, 0, 1, 2, 2, 0, 0, 0, 0, 2, 1, 2, 0, 0};
            std::vector<int> upper(pcs.begin() + (pcs.size() > 2 ? 1 : 0), pcs.end());
            if (pcs.size() > 2) upper.push_back(pcs[0]);
            const int first = nearestPc(upper[(size_t) (offset[p] % (int) upper.size())], (moving && !pulseLike) ? centre - 5 : centre, p);
            for (int k = first; (int) r.pitches.size() < count && k <= d.high; ++k)
                if (std::find(pcs.begin(), pcs.end(), k % 12) != pcs.end()) r.pitches.push_back(k);
            if (isScaleArp(c.figure) && !r.pitches.empty() && section >= 0 && section < (int) plan.sections.size()) {   // 1.4.3: in 3rds / 4ths: the scale, with your chord's notes in it
                auto sc = liveScaleAt(s, gLiveBeat >= 0 ? s.barAt(gLiveBeat + 1e-6) : plan.sections[(size_t) section].startBar, false);   // 1.59: the bar you play in (as the playback), the key you play in
                for (int q : pcs) if (std::find(sc.begin(), sc.end(), q) == sc.end()) sc.push_back(q);
                std::vector<int> sl; for (int k = r.pitches.front(); (int) sl.size() < 11 && k <= d.high; ++k) if (std::find(sc.begin(), sc.end(), k % 12) != sc.end()) sl.push_back(k);
                if (sl.size() >= 4) r.pitches = sl;
            }
            break;
        }
        default: return r;
    }
    if (c.userOct != 0) {   // 1.17: your octave on what it plays (past the range, a note folds back)
        for (auto& q : r.pitches) { int x = q + 12 * c.userOct; while (x > d.high && x - 12 >= d.low) x -= 12; while (x < d.low && x + 12 <= d.high) x += 12; if (x >= d.low && x <= d.high) q = x; }
        std::sort(r.pitches.begin(), r.pitches.end()); r.pitches.erase(std::unique(r.pitches.begin(), r.pitches.end()), r.pitches.end());
    }
    if (c.dblOct != 0) {   // 1.2: doubled an octave above or below, live too
        std::vector<int> add;
        for (int q : r.pitches) { const int x = q + 12 * c.dblOct; if (x >= d.low && x <= d.high && std::find(r.pitches.begin(), r.pitches.end(), x) == r.pitches.end()) add.push_back(x); }
        r.pitches.insert(r.pitches.end(), add.begin(), add.end()); std::sort(r.pitches.begin(), r.pitches.end());
    }
    if (!seqEv.empty()) {   // 1.69.2: a run or a walk that leaves the key leads into the next chord, which live can't know yet: the simpler figure then
        std::set<int> ok; for (int h : heldIn) ok.insert(((h % 12) + 12) % 12);
        for (int q : liveScaleFor(s, gLiveBeat >= 0 ? s.barAt(gLiveBeat + 1e-6) : 0)) ok.insert(((q % 12) + 12) % 12);
        for (auto& n : seqEv) if (!ok.count(((n.pitch % 12) + 12) % 12)) { seqEv.clear(); break; }
        // one attack in the whole round is a held chord, not a figure (the piano's patterns in 3/4 came out so): the figure then
        std::set<long> on; for (auto& n : seqEv) on.insert(std::lround(n.start * 96));
        if (on.size() < 2 && isPiano(p)) seqEv.clear();
    }
    if (!seqEv.empty() && seqRound > 0 && r.figure != Figure::Sustain && r.figure != Figure::Swell && r.figure != Figure::Tremolo && r.figure != Figure::Line) {
        // 1.69.2: live plays the playback's own notes, step by step: the same line, not a pattern of its own (by the notes,
        // live and the playback differed on about 4 rhythm ideas in 10: string ostinatos, the piano's patterns...)
        std::vector<PNote> ev = seqEv;
        if (c.userOct != 0) for (auto& x : ev) { int q = x.pitch + 12 * c.userOct; while (q > d.high && q - 12 >= d.low) q -= 12; while (q < d.low && q + 12 <= d.high) q += 12; if (q >= d.low && q <= d.high) x.pitch = q; }
        if (c.dblOct != 0) { std::vector<PNote> add; for (auto x : ev) { x.pitch += 12 * c.dblOct; if (x.pitch >= d.low && x.pitch <= d.high) add.push_back(x); } ev.insert(ev.end(), add.begin(), add.end()); }
        {   // 1.82.9: the round repeats itself (your 1-bar figure over a 2-bar chord): live loops the one bar, so the steps can be
            // fine enough for your free timing (before: 2 bars on 64 steps, every note moved to the nearest 1/32: live was not the playback)
            auto same = [] (const PNote& a, const PNote& b, double sh) { return a.pitch == b.pitch && std::abs(a.start + sh - b.start) < 1e-3; };
            while (seqRound >= 2.0 - 1e-9 && std::fmod(seqRound, 2.0) < 1e-6) {
                const double half = seqRound / 2; std::vector<PNote> a, b;
                for (auto& x : ev) (x.start < half - 1e-6 ? a : b).push_back(x);
                bool rep = !a.empty() && a.size() == b.size();
                if (rep) { std::sort(a.begin(), a.end(), [] (const PNote& u, const PNote& v) { return u.start != v.start ? u.start < v.start : u.pitch < v.pitch; });
                           std::sort(b.begin(), b.end(), [] (const PNote& u, const PNote& v) { return u.start != v.start ? u.start < v.start : u.pitch < v.pitch; });
                           for (size_t i = 0; rep && i < a.size(); ++i) rep = same(a[i], b[i], half); }
                if (!rep) break;
                ev = a; seqRound = half;
            }
        }
        std::vector<int> ps; for (auto& x : ev) if (std::find(ps.begin(), ps.end(), x.pitch) == ps.end()) ps.push_back(x.pitch);
        std::sort(ps.begin(), ps.end());
        double grid = 0;
        std::vector<double> cands {rateBeats(r.rate), 0.25, 1.0 / 3.0, 1.0 / 6.0, 0.125};
        if (section >= 0 && section < (int) plan.sections.size() && partSpeed(plan.sections[(size_t) section], p) != 0) { cands.push_back(1.0 / 12.0); cands.push_back(0.5); }   // 1.72: double and half time
        if (ps.size() <= 12) for (double gcand : cands) {
            if (gcand <= 0 || seqRound / gcand > 64.5) continue;
            bool fits = true; for (auto& x : ev) { const double q = x.start / gcand; fits = fits && std::abs(q - std::round(q)) < 0.08; }
            if (fits) { grid = gcand; break; }
        }
        if (grid <= 0 && ps.size() <= 12) {   // 1.82.5: a figure you played freely (on no grid): each note on the nearest fine step, so live
            // still plays your sequence on the chord you hold (before: live gave up and played the idea's plain figure instead)
            double bestErr = 1e9;
            for (double gcand : {1.0 / 24.0, 1.0 / 16.0, 1.0 / 12.0, 1.0 / 8.0}) {
                if (seqRound / gcand > 64.5) continue;
                double err = 0; for (auto& x : ev) { const double q = x.start / gcand; err += std::abs(q - std::round(q)) * gcand; }
                if (err < bestErr - 1e-9) { bestErr = err; grid = gcand; }
            }
        }
        if (grid > 0) {
            r.seqStep = grid; const int n = std::max(1, (int) std::lround(seqRound / grid));
            r.seqMask.assign((size_t) n, 0); r.seqDur.assign((size_t) n, 1); r.seqAcc = 0;
            double vSum = 0; for (auto& x : ev) vSum += x.vel; const double vMean = ev.empty() ? 90 : vSum / (double) ev.size();
            for (auto& x : ev) {   // 1.82.9: your strong notes stay strong live (the playback's accents)
                const int k = (int) std::lround(x.start / grid); if (k >= 0 && k < n && k < 64 && x.vel > vMean + 6) r.seqAcc |= (1ull << k);
            }
            for (auto& x : ev) {
                const int k = (int) std::lround(x.start / grid); if (k < 0 || k >= n) continue;
                const int i = (int) (std::find(ps.begin(), ps.end(), x.pitch) - ps.begin());
                r.seqMask[(size_t) k] = (uint16_t) (r.seqMask[(size_t) k] | (1u << i));
                r.seqDur[(size_t) k] = (uint8_t) std::clamp((int) std::lround(x.len / grid), 1, 64);
            }
            r.pitches = ps;
            const double barB = s.barStart(1) - s.barStart(0);   // 1.82.9: a figure of whole bars: on the bar, as the playback
            r.seqOnBar = !c.pattern.empty() && barB > 0 && std::fmod(seqRound + 1e-9, barB) < 1e-6;
        }
    }
    const Figure idea = r.figure;   // the idea's own figure, before live simplifies it
    {   // the idea's numbered rhythm, live too: a gallop (x.xx), off the beat, 3+3+2 stabs
        const int v = variationFor(plan, section, p);
        if (const WorldRhythm* w = (idea == Figure::Pulse || idea == Figure::Ostinato) ? worldRhythm(c.world) : nullptr) {
            int hitsN = 0; for (int i = 0; i < w->steps; ++i) hitsN += (w->hits >> i) & 1u;
            r.pat = (int) (c.role == Role::Bass && hitsN * 10 > w->steps * 6 && w->accents ? w->accents : w->hits); r.patLen = w->steps;
            if (idea == Figure::Ostinato && v > 1) r.contour = v;
        } else if (const WorldRhythm* wa = c.world >= 41 && (isArpFigure(idea) || idea == Figure::Broken || idea == Figure::Alberti) ? worldRhythm(c.world) : nullptr) {
            // 1.71: an arpeggio on a rhythm with rests, live as the playback (only the ideas that ask; none before 1.71)
            r.pat = (int) wa->hits; r.patLen = wa->steps;
            if (movesInKey(idea)) { const int mv = batuta::moveVariation(c.moveShape, v); if (mv > 1) r.contour = mv; }
            else if (v > 1) r.contour = v;
        } else if (v > 1 && (idea == Figure::Pulse || idea == Figure::March)) {
            r.pat = 0; for (int k = 0; k < 4; ++k) if (kMask[(v - 1) % 8][k]) r.pat |= 1 << k;
            r.patLen = 4;
        } else if (movesInKey(idea)) {   // 1.69.1: the movement's shape, as the playback
            const int mv = batuta::moveVariation(c.moveShape, v); if (mv > 1) r.contour = mv;
        } else if (v > 1 && (idea == Figure::Ostinato || isArpFigure(idea) || idea == Figure::Broken || idea == Figure::Alberti)) {
            r.contour = v;
        } else if (v > 1 && idea == Figure::Hits) {
            r.pat = 0; for (int e8 : kHits[(size_t) (v - 1)]) r.pat |= 1 << e8;
            r.patLen = 8; r.rate = Rate::Eighth;
        }
    }
    if (r.figure == Figure::Line || r.figure == Figure::Swell) r.figure = Figure::Sustain;
    if (r.figure == Figure::March || r.figure == Figure::PizzWalk || r.figure == Figure::Waltz || r.figure == Figure::Hits || r.figure == Figure::Runs) r.figure = Figure::Pulse;
    // the articulation: yours, the one the idea's figure means (as in the written arrangement), or
    // chosen from how fast the figure moves
    const double stepSec = rateBeats(r.rate) * 60.0 / std::max(20.0, s.bpm);
    const bool lineRole = c.role == Role::Melody || c.role == Role::SecondVoice || c.role == Role::Counter || c.role == Role::Countermelody;
    Art a;
    if (c.art != Art::Auto && artFitsPart(p, c.art)) { a = c.art; r.artMine = c.artUser; }   // one this instrument can't play: decided like the arrangement does
    else if (idea == Figure::Tremolo && artFitsPart(p, Art::Tremolo)) a = Art::Tremolo;
    else if (idea == Figure::PizzWalk && artFitsPart(p, Art::Pizzicato)) a = Art::Pizzicato;
    else if (r.figure == Figure::Sustain) a = lineRole ? Art::Legato : Art::Sustain;
    else if (isArpFigure(idea) || idea == Figure::Broken || idea == Figure::Alberti)
        a = stepSec < 0.24 ? (d.family == Family::Strings ? Art::Spiccato : Art::Staccato) : Art::Sustain;   // arpeggios ring; fast ones are bowed off the string
    else {
        // the written arrangement's own rule, on the notes live plays (a pulse sounds 80% of its step)
        const double dur = stepSec * (r.figure == Figure::Pulse || r.figure == Figure::Ostinato ? 0.8 : 0.95), gap = stepSec - dur;
        const bool shortNote = dur < 0.3 || (rateBeats(r.rate) <= 0.5 && gap > 0.04);
        const bool connected = gap < 0.06;
        const int v = velFor(c.level);   // 1.13: how loud the idea wants it (not how hard you strike each chord: the articulation stays put from chord to chord)
        if (d.family == Family::Strings) a = shortNote ? (stepSec < 0.24 ? Art::Spiccato : (v >= 108 ? Art::Marcato : Art::Staccato)) : (v >= 112 && dur < 0.7 && !connected ? Art::Marcato : Art::Sustain);
        else if (d.family == Family::Brass) a = shortNote ? (v >= 100 ? Art::Marcato : Art::Staccato) : (v >= 112 && !connected && dur < 0.8 ? Art::Marcato : Art::Sustain);
        else a = shortNote ? Art::Staccato : Art::Sustain;
        if (idea == Figure::Hits && d.family != Family::Woodwind && artFitsPart(p, Art::Marcato)) a = Art::Marcato;
    }
    if (!artFitsPart(p, a)) a = d.family == Family::Percussion || d.family == Family::Keys ? Art::Auto : (a == Art::Spiccato || a == Art::Pizzicato ? Art::Staccato : Art::Sustain);
    r.art = a;
    if (r.pitches.size() > 12) {   // 1.16: a player holds at most 12 notes (a doubled seven-note chord, a long scale ladder): the widest spread of them
        std::vector<int> keep; const size_t n = r.pitches.size();
        for (size_t i = 0; i < 12; ++i) keep.push_back(r.pitches[(size_t) std::lround((double) i * (double) (n - 1) / 11.0)]);
        keep.erase(std::unique(keep.begin(), keep.end()), keep.end()); r.pitches = keep;
    }
    r.playing = !r.pitches.empty();
    r.line = c.role == Role::Melody || c.role == Role::SecondVoice || c.role == Role::Counter || c.role == Role::Colour || c.role == Role::AsWritten;
    r.asIs = c.role == Role::AsWritten;
    // a tune keeps the velocity you play: legato libraries pick the transition from it (portamento,
    // slow, fast); the mod wheel does the loudness
    // anything held (the tune, a held chord) goes to the library at exactly the velocity you played:
    // libraries choose portamento, legato speed and layers from it, with thresholds you set there.
    // Moving figures (arpeggios, ostinatos) are Batuta's notes: their loudness comes from your mod wheel.
    if (r.line || r.figure == Figure::Sustain) r.velocity = std::clamp(velocity, 1, 127);
    return r;
}

// 1.69.3: what a part would play in a role (a bass woodwind playing as the other woodwinds do: written as its partner
// instrument, the clarinet or the bassoon, would write it; the caller moves it into its own range)
std::vector<PNote> genLike(const Song& s, const Plan& plan, int proxy, const CellInfo& c, double t0, double t1) {
    std::vector<PNote> out;
    if (c.role == Role::Rest || c.role == Role::Auto) return out;
    const auto melody = melodyOf(s); const auto bassLine = bassOf(s);
    Gen g {s, melody, bassLine, out, proxy, c, t0, t1, 0.0f};
    g.melodyRef = std::clamp(plan.splitLive + 7, 60, 84); g.every = std::max(1, plan.varyEvery);
    switch (c.role) {
        case Role::Melody:
            if (c.figure == Figure::Line || c.figure == Figure::Sustain || c.figure == Figure::Swell || c.figure == Figure::Tremolo || c.figure == Figure::Auto) genMelody(g, fitShift(g.melodyRef, proxy));
            else genChordFigure(g, 0, 1, false);
            break;
        case Role::Counter: genCounter(g); break;
        case Role::Countermelody: genCountermelody(g); break;
        case Role::SecondVoice: genSecondVoice(g); break;
        case Role::Harmony: case Role::Pad: genChordFigure(g, 1, 3, c.role == Role::Pad); break;
        case Role::Bass: genBass(g); break;
        case Role::Rhythm: if (walksChord(c.figure)) genChordFigure(g, 0, 1, false); else genRhythm(g); break;
        case Role::Colour: if (!melody.empty()) genColour(g); break;
        default: break;
    }
    return out;
}

// ---------------------------------------------------------------- 1.81 MAKE IT AN IDEA
std::vector<int> whoPlays(const Doc& d, const Arrangement& A, const std::vector<SNote>& notes, Art* art) {
    std::vector<int> out; if (art) *art = Art::Auto;
    if (notes.empty()) return out;
    std::map<int, int> arts;
    for (int p = 0; p < kParts; ++p) {
        if (isDrum(p) || p == Ti || isPiano(p)) continue;
        int hit = 0;
        for (auto& n : notes) for (auto& x : A.parts[(size_t) p]) if (std::abs(x.start - n.start) < 0.04 && ((x.pitch - n.pitch) % 12 + 12) % 12 == 0) { ++hit; arts[(int) x.art]++; break; }
        if (hit * 2 >= (int) notes.size()) out.push_back(p);
    }
    if (art) { int best = 0; for (auto& [a, c] : arts) if (c > best && a != (int) Art::Auto) { best = c; *art = (Art) a; } }
    (void) d;
    return out;
}
Idea ideaFromFigure(const Doc& d, const std::vector<SNote>& notes0, const std::string& name, const std::vector<int>& parts, Art art, bool keepAround) {
    Idea idea; idea.family = "Mine"; idea.mine = true; idea.name = name.empty() ? std::string("My figure") : name;
    if (notes0.empty()) return idea;
    auto notes = notes0; std::sort(notes.begin(), notes.end(), [] (const SNote& a, const SNote& b) { return a.start < b.start; });
    const int bar = d.song.barAt(notes.front().start + 1e-6);
    Layer L; L.name = "Your figure"; L.role = Role::Harmony; L.figure = Figure::Ostinato; L.rate = Rate::Auto; L.level = 2;
    L.parts = parts.empty() ? std::vector<int> {V1} : parts;
    L.art = art == Art::Legato || art == Art::Sustain ? Art::Auto : art;   // held articulations: Batuta reads them from the notes
    L.pattern = figureFromNotes(d.song, bar, notes, L.patBase, L.patBars);
    double fast = 99; for (size_t i = 1; i < notes.size(); ++i) { const double g = notes[i].start - notes[i - 1].start; if (g > 0.05) fast = std::min(fast, g); }
    L.says = std::to_string((int) notes.size()) + " notes over " + std::to_string(L.patBars) + (L.patBars == 1 ? " bar" : " bars") + ", on every chord";
    idea.layers.push_back(L);
    idea.says = "Your figure on every chord (made from your notes)";
    idea.energy = fast < 0.3 ? 0.7f : 0.5f; idea.density = fast < 0.3 ? 0.75f : 0.5f;
    if (keepAround) {   // the bass and the held parts of the idea where you played it, on other instruments
        const int si = sectionAt(d.plan, bar);
        if (si >= 0 && si < (int) d.plan.sections.size()) {
            const Idea src = sectionIdea(d.plan, d.plan.sections[(size_t) si]);
            for (auto l : src.layers) {
                const bool held = l.role == Role::Bass || l.role == Role::Pad || (l.role == Role::Harmony && (l.figure == Figure::Sustain || l.figure == Figure::Swell || l.figure == Figure::Tremolo));
                if (!held) continue;
                l.parts.erase(std::remove_if(l.parts.begin(), l.parts.end(), [&] (int p) { return std::find(L.parts.begin(), L.parts.end(), p) != L.parts.end(); }), l.parts.end());
                if (l.parts.empty()) continue;
                l.fromLead = false; l.src = -1; idea.layers.push_back(l);
            }
            idea.says += ", with the bass and held parts of " + src.name;
        }
    }
    return idea;
}

} // namespace bt
