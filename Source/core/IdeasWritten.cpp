// Generated from the hand-written idea recipes (Batuta 1.67+): do not edit here.
#include "Model.h"
#include "Music.h"
#include <cstring>

namespace bt {
namespace {
Layer WL(const char* n, const char* s, Role r, Figure f, Rate q, std::vector<int> p, int lvl, int oct, Art a, int var, std::initializer_list<const char*> perc, int world, int dbl) {
    Layer x; x.name = n; x.says = s; x.role = r; x.figure = f; x.rate = q; x.parts = std::move(p); x.level = lvl; x.octave = oct; x.art = a; x.var = var; x.world = world; x.dblOct = dbl;
    const auto& c = percCatalog(); for (auto* id : perc) for (size_t i = 0; i < c.size(); ++i) if (std::strcmp(c[i].id, id) == 0) x.perc.push_back((int) i);
    return x;
}
Idea WI(const char* fam, const char* n, const char* s, std::vector<Layer> l, float e, float d, std::vector<std::string> uses, int intensity, const char* group, const char* meter) {
    Idea i; i.family = fam; i.name = n; i.says = s; i.layers = std::move(l); i.energy = e; i.density = d; i.uses = std::move(uses); i.intensity = intensity; i.group = group; i.meter = meter; return i;
}
const Rate Au = Rate::Auto, q4 = Rate::Quarter, q8 = Rate::Eighth, q8t = Rate::EighthTriplet, q16 = Rate::Sixteenth, q16t = Rate::SixteenthTriplet, q2 = Rate::Half;
}

int writtenIdeaCount() { return 736; }
__attribute__((noinline)) static void written0(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Underscore", "Dialogue bed: warm", "Violas and cellos hold your chord softly, the basses barely there: a warm bed that never steps on a voice.", {
        WL("Bed", "Violas and cellos hold", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Bass", "Basses, very soft", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.15f, 0.3f, {"Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "Dialogue bed: air", "Violins hold high and thin, flautando; the cellos hold the root: open air under a scene.", {
        WL("Air", "Violins, flautando", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Flautando, 0, {}, 0, 0),
        WL("Root", "Cellos hold the root", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.12f, 0.25f, {"Underscore", "Documentary"}, 1, "", ""));
    w.push_back(WI("Underscore", "Dialogue bed: unease", "Violins hold sul ponticello, violas tremble, basses hold low: something unsaid in the room.", {
        WL("Glass", "Violins, sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Tremble", "Violas, a soft tremolo", Role::Pad, Figure::Tremolo, Au, {Va}, 1, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Low", "Basses hold", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.35f, {"Underscore", "Suspense"}, 1, "", ""));
    w.push_back(WI("Underscore", "Dialogue bed: pulse", "Cellos pulse in soft eighths, violas hold, the basses hold: a quiet heartbeat under talk.", {
        WL("Pulse", "Cellos, soft eighths", Role::Harmony, Figure::Pulse, q8, {Vc}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Hold", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses hold", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Underscore", "Drama", "Crime"}, 2, "", ""));
    w.push_back(WI("Underscore", "Piano and strings bed", "Piano rocks gently in eighths, the strings hold underneath: modern drama underscore.", {
        WL("Piano", "Piano, gentle eighths", Role::Harmony, Figure::Ostinato, q8, {Pn1}, 1, 0, Art::Auto, 5, {}, 0, 0),
        WL("Strings", "Violins and violas hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Underscore", "Drama"}, 2, "", ""));
    w.push_back(WI("Underscore", "Felt piano cells", "Piano repeats a small cell of your chord, the cellos hold: intimate, close-up, modern.", {
        WL("Cell", "Piano, a repeating cell", Role::Harmony, Figure::ArpPedal, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hold", "Cellos hold", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.22f, 0.45f, {"Underscore", "Drama", "Documentary"}, 1, "", ""));
    w.push_back(WI("Underscore", "Harp drift", "The harp drifts up and down your chord in slow eighths, violas and cellos hold: gentle motion, no weight.", {
        WL("Harp", "Harp, slow up and down", Role::Harmony, Figure::ArpUpDown, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hold", "Violas and cellos", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, 0, Art::Sordino, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Underscore", "Romance", "Fantasy"}, 1, "", ""));
    w.push_back(WI("Underscore", "Thinking", "Clarinets turn slowly round the chord, the cellos hold, a piano note now and then: a character lost in thought.", {
        WL("Clarinets", "Clarinets turning slowly", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano on the downbeat", Role::Harmony, Figure::Hits, Au, {Pn1}, 1, 0, Art::Auto, 1, {}, 0, 0),
        WL("Cellos", "Cellos hold", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Underscore", "Drama", "Mystery"}, 1, "", ""));
    w.push_back(WI("Underscore", "Wide open", "Horns hold the chord far away, the violins hold high, the basses hold: landscapes, distance, quiet awe.", {
        WL("Horns", "Horns hold, distant", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins hold high", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.35f, {"Underscore", "Documentary", "Western"}, 2, "", ""));
    w.push_back(WI("Underscore", "Night drive", "Synth slot pulses in eighths, cellos hold, the piano marks each chord: neon, night, a long road.", {
        WL("Synth", "Synth slot, eighths", Role::Harmony, Figure::Pulse, q8, {Fr1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano on each chord", Role::Harmony, Figure::Hits, Au, {Pn1}, 1, 0, Art::Auto, 1, {}, 0, 0),
        WL("Cellos", "Cellos hold", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Underscore", "Crime", "Sci-fi"}, 2, "", ""));
    w.push_back(WI("Underscore", "Grief", "The cellos hold low, violas sigh, the violins hold a single high line: loss, told quietly.", {
        WL("Sighs", "Violas, sighs", Role::Harmony, Figure::Sighs, q4, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins I hold high", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::Legato, 0, {}, 0, 0),
        WL("Low", "Cellos and basses hold", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.35f, {"Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "Tension under talk", "Violas tick in quiet sixteenths, the basses pulse in quarters, violins hold a cluster: a thriller scene under dialogue.", {
        WL("Tick", "Violas, quiet sixteenths", Role::Harmony, Figure::Ostinato, q16, {Va}, 1, 0, Art::Spiccato, 9, {}, 0, 0),
        WL("Hold", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Bass", "Basses, quarters", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Underscore", "Suspense", "Crime"}, 2, "", ""));
    w.push_back(WI("Underscore", "Hope, slowly rising", "Violins climb slowly through the key, violas and cellos hold, the harp turns: things will be all right.", {
        WL("Climb", "Violins, a slow scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hold", "Violas and cellos", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Underscore", "Drama", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Underscore", "Still water", "Celesta and harp ring a few notes of your chord, the strings hold in harmonics: almost silence.", {
        WL("Celesta", "Celesta, slow notes", Role::Harmony, Figure::ArpRandom, q4, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, slow notes", Role::Harmony, Figure::ArpUp, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Harmonics, 0, {}, 0, 0)}, 0.1f, 0.3f, {"Underscore", "Fantasy", "Documentary"}, 1, "", ""));
    w.push_back(WI("Underscore", "Investigation", "Pizzicato cellos walk, the bassoon plays short notes, the violins hold sul tasto: following a clue.", {
        WL("Walk", "Cellos, pizzicato walk", Role::Bass, Figure::PizzWalk, q4, {Vc}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Bassoon", "Bassoon, short notes", Role::Harmony, Figure::Pulse, q8, {Bn}, 1, 0, Art::Staccato, 3, {}, 0, 0),
        WL("Hold", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Underscore", "Mystery", "Crime", "Comedy"}, 2, "", ""));
    w.push_back(WI("Underscore", "Faded memory", "Piano falls gently in thirds through the key, the violas hold, the cellos sing the root: looking back.", {
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Underscore", "Drama", "Romance"}, 1, "", ""));
    w.push_back(WI("Underscore", "Cold room", "Violins and violas hold sul ponticello in harmonics, the basses hold a low pedal: clinical, empty, cold.", {
        WL("Glass", "Violins and violas, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Pedal", "Basses hold", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.15f, 0.3f, {"Underscore", "Suspense", "Sci-fi"}, 1, "", ""));
    w.push_back(WI("Underscore", "Gentle motion", "Violins II and violas rock in soft eighths, cellos hold: a quiet sense of time passing.", {
        WL("Rock", "Violins II and violas, soft eighths", Role::Harmony, Figure::Ostinato, q8, {V2, Va}, 1, 0, Art::Legato, 5, {}, 0, 0),
        WL("Hold", "Cellos and basses hold", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Underscore", "Documentary", "Drama"}, 2, "", ""));
    w.push_back(WI("Underscore", "Marimba drift", "Marimba and harp in slow broken chords, the strings hold: light, organic, curious.", {
        WL("Marimba", "Marimba, broken chords", Role::Harmony, Figure::Broken, q8, {Pn1}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Violas and cellos hold", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Underscore", "Documentary", "Animation"}, 2, "", ""));
    w.push_back(WI("Drama", "Turning point", "Horns swell, the violins sigh down through the key, cellos and basses hold: the moment everything changes.", {
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Sighs", "Violins, sighs", Role::Harmony, Figure::Sighs, q4, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.55f, {"Drama", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Drama", "Hearts apart", "Violins hold a high line, violas move in slow turns, cellos sing the bass: two people, far apart.", {
        WL("High", "Violins hold high", Role::Pad, Figure::Sustain, Au, {V1, V2}, 2, 1, Art::Legato, 0, {}, 0, 0),
        WL("Turns", "Violas, slow turns", Role::Harmony, Figure::Turns, q4, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.5f, {"Drama", "Romance"}, 2, "", ""));
    w.push_back(WI("Drama", "The decision", "Low strings pulse in quarters, the horns hold, the violins swell: a character makes up their mind.", {
        WL("Pulse", "Cellos and basses, quarters", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Swell", "Violins swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.55f, {"Drama", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Drama", "Rain on glass", "Piano in slow random notes of your chord, violins hold, the cellos hold: melancholy, alone at a window.", {
        WL("Piano", "Piano, random notes", Role::Harmony, Figure::ArpRandom, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Drama", "Courtroom", "Cellos and basses march in slow quarters, trombones hold, violins hold a tense line: judgement is coming.", {
        WL("March", "Cellos and basses, slow quarters", Role::Bass, Figure::March, q4, {Vc, Cb}, 3, 0, Art::Portato, 0, {}, 0, 0),
        WL("Trombones", "Trombones hold", Role::Pad, Figure::Sustain, Au, {Tb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.5f, {"Drama", "Crime"}, 3, "", ""));
}
__attribute__((noinline)) static void written1(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Drama", "Family table", "Clarinet and bassoon turn warmly, the strings hold, the harp rolls each chord: home, warmth, small joys.", {
        WL("Winds", "Clarinet and bassoon, turning", Role::Harmony, Figure::Turns, q8, {Cl, Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Violins and violas hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Drama", "Holiday", "Animation"}, 2, "", ""));
    w.push_back(WI("Drama", "Breaking point", "Violins and violas build broken thirds in sixteenths, horns and trombones swell, the basses drive: emotion boiling over.", {
        WL("Thirds", "Violins and violas, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Brass", "Horns and trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.8f, 0.85f, {"Drama", "Trailer"}, 4, "", ""));
    w.push_back(WI("Drama", "Bittersweet", "The oboe sighs, violas turn, the cellos hold: a smile through tears.", {
        WL("Oboe", "Oboe, sighs", Role::Harmony, Figure::Sighs, q4, {Ob}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas, turning", Role::Harmony, Figure::Turns, q8, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.45f, {"Drama", "Romance"}, 2, "", ""));
    w.push_back(WI("Drama", "Tidal", "Cellos and violas rise and fall through the key in eighths, violins hold, the basses hold: deep, slow emotion.", {
        WL("Tide", "Violas and cellos, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Va, Vc}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("High", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.6f, {"Drama", "Documentary"}, 3, "", ""));
    w.push_back(WI("Drama", "Last goodbye", "Strings hold the chord with a slow swell, the horn sighs, the harp falls through the key: the end of something.", {
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va, Vc}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Drama", "Romance"}, 2, "", ""));
    w.push_back(WI("Drama", "Pressure", "Cellos and basses pulse in eighths, violins hold a high tremolo, trombones swell: the walls closing in.", {
        WL("Pulse", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Tremolo", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 2, 1, Art::Tremolo, 0, {}, 0, 0),
        WL("Trombones", "Trombones swell", Role::Pad, Figure::Swell, Au, {Tb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.65f, {"Drama", "Suspense", "Crime"}, 3, "", ""));
    w.push_back(WI("Drama", "Reunion", "Violins wave up through the key, horns hold warmly, the harp turns, cellos and basses sing: arms open.", {
        WL("Violins", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.65f, {"Drama", "Romance", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Romance", "First glance", "Harp ripples up your chord, flutes hold, violins hold softly: a look across the room.", {
        WL("Harp", "Harp, ripples up", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes hold", Role::Pad, Figure::Sustain, Au, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.45f, {"Romance", "Comedy"}, 2, "", ""));
    w.push_back(WI("Romance", "Slow dance", "The strings sway in a gentle waltz, the harp on the downbeat, the clarinet turns: two people, one room.", {
        WL("Waltz", "Violas and violins II, oom-pah-pah", Role::Harmony, Figure::Waltz, Au, {V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp on 1", Role::Harmony, Figure::Hits, Au, {Hp}, 1, 0, Art::Auto, 1, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Romance", "Period"}, 2, "", "3/4"));
    w.push_back(WI("Romance", "Moonlight", "Piano arpeggios up and down your chord, the violins hold high, the cellos hold: a night that could last forever.", {
        WL("Piano", "Piano, up and down", Role::Harmony, Figure::ArpUpDown, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Romance", "Drama"}, 2, "", ""));
    w.push_back(WI("Romance", "Love theme bed", "Violins II and violas move in warm broken chords, cellos sing the bass, the horns hold: ready for a big tune on top.", {
        WL("Broken", "Violins II and violas, broken chords", Role::Harmony, Figure::Broken, q8, {V2, Va}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.6f, {"Romance", "Drama"}, 3, "", ""));
    w.push_back(WI("Romance", "Paris cafe", "Pizzicato strings bounce in a waltz, the accordion-like clarinets hold, the glockenspiel twinkles: charm and light.", {
        WL("Waltz", "Violins pizzicato, waltz", Role::Harmony, Figure::Waltz, Au, {V1, V2}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets hold", Role::Pad, Figure::Sustain, Au, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses pizzicato", Role::Bass, Figure::Pulse, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.4f, 0.55f, {"Romance", "Comedy", "Holiday"}, 2, "", "3/4"));
    w.push_back(WI("Romance", "Tender sighs", "Flute and clarinet sigh in turns, the harp rolls, the violas hold: shy affection.", {
        WL("Flute", "Flute, sighs", Role::Harmony, Figure::Sighs, q4, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Romance", "Animation"}, 1, "", ""));
    w.push_back(WI("Romance", "Sweeping", "Violins rise and fall through the key in sixteenths, horns hold, cellos and basses sing: the big romantic swell.", {
        WL("Sweep", "Violins, the scale in sixteenths", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas, broken chords", Role::Harmony, Figure::Broken, q8, {Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.7f, 0.75f, {"Romance", "Drama", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Romance", "Old film", "Strings hold with a lush swell, the harp glides up, the vibraphone shimmers: golden-age romance.", {
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, gliding up", Role::Harmony, Figure::ArpUp, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, slow", Role::Harmony, Figure::ArpUpDown, q8, {Pn2}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.55f, {"Romance", "Period"}, 3, "", ""));
    w.push_back(WI("Inspirational", "Rising together", "Violins II and violas drive warm eighths, horns swell, the cellos and basses climb on the beat: we can do this.", {
        WL("Eighths", "Violins II and violas, eighths", Role::Harmony, Figure::Ostinato, q8, {V2, Va}, 2, 0, Art::Spiccato, 5, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses, quarters", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 3, 0, Art::Portato, 0, {}, 0, 0)}, 0.65f, 0.7f, {"Inspirational", "Drama", "Documentary"}, 4, "", ""));
    w.push_back(WI("Inspirational", "Piano anthem", "Piano drives steady eighths of your chord, strings hold, the timpani rolls into each phrase: corporate and inspiring.", {
        WL("Piano", "Piano, steady eighths", Role::Harmony, Figure::Pulse, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani on 1", Role::Rhythm, Figure::Hits, Au, {Ti}, 2, 0, Art::Auto, 1, {}, 0, 0)}, 0.6f, 0.65f, {"Inspirational", "Documentary"}, 3, "", ""));
    w.push_back(WI("Inspirational", "Summit", "Horns and trumpets hold the chord, violins wave up through the key, the low strings and timpani hold: the top of the mountain.", {
        WL("Brass", "Horns and trumpets hold", Role::Pad, Figure::Sustain, Au, {Hn, Tp}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Low", "Cellos, basses and tuba", Role::Bass, Figure::Sustain, Au, {Vc, Cb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0)}, 0.8f, 0.7f, {"Inspirational", "Adventure"}, 4, "", ""));
    w.push_back(WI("Inspirational", "New day", "Marimba and pizzicato violins pulse, the cellos rock in eighths, the horns hold: optimistic, forward.", {
        WL("Marimba", "Marimba, eighths", Role::Harmony, Figure::Ostinato, q8, {Pn1}, 2, 0, Art::Auto, 4, {"marimba"}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Cellos", "Cellos rocking", Role::Harmony, Figure::Ostinato, q8, {Vc}, 2, 0, Art::Staccato, 5, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.7f, {"Inspirational", "Documentary", "Animation"}, 3, "", ""));
    w.push_back(WI("Inspirational", "Underdog", "Snare taps, the strings pulse in eighths, horns swell into each bar, the basses climb: the training montage.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Toms", "Toms, light eighths", Role::Rhythm, Figure::Pulse, q8, {Tm}, 2, 0, Art::Auto, 3, {}, 0, 0)}, 0.7f, 0.75f, {"Inspirational", "Action"}, 4, "", ""));
    w.push_back(WI("Inspirational", "Light through clouds", "Violins hold high, the harp and celesta fall through the key, the horns hold: grace and relief.", {
        WL("High", "Violins hold high", Role::Pad, Figure::Sustain, Au, {V1, V2}, 2, 1, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.55f, {"Inspirational", "Drama", "Fantasy"}, 3, "", ""));
    w.push_back(WI("Action", "Rooftop run", "Violins and violas race in sixteenths, horns stab off the beat, cellos and basses drive eighths, the toms roll: a chase across the rooftops.", {
        WL("Race", "Violins and violas, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Stabs", "Horns off the beat", Role::Rhythm, Figure::Hits, q8, {Hn}, 3, 0, Art::Marcato, 15, {}, 0, 0),
        WL("Drive", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Toms", "Toms rolling", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 3, {}, 0, 0)}, 0.88f, 0.9f, {"Action", "Adventure"}, 5, "", ""));
    w.push_back(WI("Action", "Steel motor", "Cellos and basses pound a pedal ostinato, trombones and tuba hit with them, the violins hold a high tremolo: relentless.", {
        WL("Motor", "Cellos and basses, pedal sixteenths", Role::Bass, Figure::Ostinato, q16, {Vc, Cb}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Low brass", "Trombones and tuba hit", Role::Rhythm, Figure::Hits, q8, {Tb, Tu}, 4, 0, Art::Marcato, 5, {}, 0, 0),
        WL("Tremolo", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 3, 1, Art::Tremolo, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Action", "Trailer", "War"}, 5, "", ""));
    w.push_back(WI("Action", "Getaway", "Violas and violins II gallop, the low strings pump eighths, the snare drives, the horns swell into bars: wheels spinning.", {
        WL("Gallop", "Violins II and violas, a gallop", Role::Harmony, Figure::Ostinato, q16, {V2, Va}, 3, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Pump", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, sixteenths", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 2, 0, Art::Auto, 9, {}, 0, 0)}, 0.82f, 0.85f, {"Action", "Crime"}, 4, "", ""));
}
__attribute__((noinline)) static void written2(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Action", "Combat 7/8", "Strings drive in 2+2+3, the brass stabs the accents, toms and bass drum lock with them: uneven, aggressive.", {
        WL("Drive", "Strings, 2+2+3", Role::Harmony, Figure::Pulse, q8, {V2, Va, Vc}, 3, 0, Art::Spiccato, 0, {}, 28, 0),
        WL("Stabs", "Horns and trombones on the accents", Role::Rhythm, Figure::Hits, q8, {Hn, Tb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Bass", "Basses, 2+2+3", Role::Bass, Figure::Pulse, q8, {Cb}, 4, 0, Art::Spiccato, 0, {}, 28, 0),
        WL("Drums", "Toms and bass drum", Role::Rhythm, Figure::Pulse, q8, {Tm, Bd}, 3, 0, Art::Auto, 0, {}, 28, 0)}, 0.85f, 0.85f, {"Action", "Games", "War"}, 5, "", "7/8"));
    w.push_back(WI("Action", "Ticking bomb", "Violins tick in sixteenths, the piano hammers low eighths, the cellos and basses pulse, a sizzle cymbal swells: seconds left.", {
        WL("Tick", "Violins, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Piano", "Piano, low eighths", Role::Harmony, Figure::Pulse, q8, {Pn1}, 3, -1, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Sizzle", "Sizzle cymbal swells", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"sizzle"}, 0, 0)}, 0.75f, 0.85f, {"Action", "Suspense", "Crime"}, 4, "", ""));
    w.push_back(WI("Action", "Sword fight", "Violins and violas clash in broken fourths, the horns stab, cellos and basses gallop: steel on steel.", {
        WL("Clash", "Violins and violas, broken fourths", Role::Harmony, Figure::ArpFourths, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns stab", Role::Rhythm, Figure::Hits, q8, {Hn}, 4, 0, Art::Marcato, 5, {}, 0, 0),
        WL("Gallop", "Cellos and basses, a gallop", Role::Bass, Figure::Ostinato, q16, {Vc, Cb}, 4, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Anvil", "Anvil on the accents", Role::Rhythm, Figure::Hits, q8, {}, 2, 0, Art::Auto, 5, {"anvil"}, 0, 0)}, 0.85f, 0.9f, {"Action", "Adventure", "Fantasy"}, 5, "", ""));
    w.push_back(WI("Action", "Hunt", "Bassoons and cellos pulse low in eighths, the horns call on long notes, the timpani beats: the predator moves.", {
        WL("Pulse", "Bassoons and cellos, eighths", Role::Harmony, Figure::Pulse, q8, {Bn, Vc}, 3, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q4, {Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Timpani", "Timpani, a beat", Role::Rhythm, Figure::Hits, q8, {Ti}, 3, 0, Art::Auto, 4, {}, 0, 0)}, 0.7f, 0.7f, {"Action", "Adventure", "Suspense"}, 4, "", ""));
    w.push_back(WI("Action", "Hybrid strike", "Synth slot drives sixteenths, the strings stab, cellos and basses pound eighths, the toms lock in: modern action.", {
        WL("Synth", "Synth slot, sixteenths", Role::Harmony, Figure::Ostinato, q16, {Fr1}, 3, 0, Art::Auto, 22, {}, 0, 0),
        WL("Stabs", "Violins and violas stab", Role::Rhythm, Figure::Hits, q8, {V1, V2, Va}, 3, 0, Art::Marcato, 13, {}, 0, 0),
        WL("Bass", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 9, {}, 0, 0)}, 0.85f, 0.9f, {"Action", "Sci-fi", "Trailer"}, 5, "", ""));
    w.push_back(WI("Action", "Car chase 12/8", "Strings drive in triplet eighths, the low brass stab the beats, the bass drum and toms in triplets: a gallop at full speed.", {
        WL("Triplets", "Strings, triplet eighths", Role::Harmony, Figure::Ostinato, q8t, {V1, V2, Va}, 4, 0, Art::Spiccato, 3, {}, 0, 0),
        WL("Brass", "Trombones and horns on the beats", Role::Rhythm, Figure::Hits, Au, {Tb, Hn}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses, triplets", Role::Bass, Figure::Pulse, q8t, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Drums", "Bass drum and toms", Role::Rhythm, Figure::Pulse, q8t, {Bd, Tm}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.88f, 0.9f, {"Action", "Adventure", "Western"}, 5, "", "12/8"));
    w.push_back(WI("Action", "Infiltration", "Violas tick col legno, the cellos pulse in muted eighths, the clarinets hold a low line, a shaker ticks: quiet, precise, dangerous.", {
        WL("Tick", "Violas, col legno", Role::Harmony, Figure::Pulse, q16, {Va}, 2, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Pulse", "Cellos, muted eighths", Role::Bass, Figure::Pulse, q8, {Vc}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets hold low", Role::Pad, Figure::Sustain, Au, {Cl}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Shaker", "Shaker, sixteenths", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.45f, 0.65f, {"Action", "Crime", "Suspense"}, 2, "", ""));
    w.push_back(WI("Superhero", "Hero takes flight", "Strings drive sixteenths, horns and trumpets hold the chord high, the low brass and timpani pound: up, up and away.", {
        WL("Strings", "Violins and violas, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Brass", "Horns and trumpets hold", Role::Pad, Figure::Sustain, Au, {Hn, Tp}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Trombones and tuba", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, q8, {Ti}, 4, 0, Art::Auto, 5, {}, 0, 0)}, 0.92f, 0.9f, {"Superhero", "Adventure", "Trailer"}, 5, "", ""));
    w.push_back(WI("Superhero", "Origin story", "Piano pulses alone in eighths, the cellos hold, the horns swell far away: before the hero knew.", {
        WL("Piano", "Piano, eighths", Role::Harmony, Figure::Pulse, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses hold", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns swell, distant", Role::Pad, Figure::Swell, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.55f, {"Superhero", "Drama", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Superhero", "Power up", "The strings climb in broken thirds, brass swells, the snare rolls, the cymbal crashes into the bar: something awakens.", {
        WL("Climb", "Strings, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Horns, trumpets, trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tp, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 4, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Superhero", "Trailer", "Games"}, 5, "", ""));
    w.push_back(WI("Superhero", "Villain's lair", "Low brass hold dark chords, cellos and basses pulse in eighths, the organ-like violas hold, the gong swells: power and menace.", {
        WL("Low brass", "Trombones and tuba hold", Role::Pad, Figure::Sustain, Au, {Tb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Gong", "Gong swells", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"gong"}, 0, 0)}, 0.75f, 0.7f, {"Superhero", "Horror", "Games"}, 4, "", ""));
    w.push_back(WI("War", "Battlefield", "Snares march, the low strings and timpani pound the beat, horns hold a grim chord, violins tremble: war drums.", {
        WL("Snares", "Snare, a march", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 3, 0, Art::Auto, 15, {}, 0, 0),
        WL("Low", "Cellos and basses, quarters", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tremolo", "Violins, tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, q8, {Ti}, 4, 0, Art::Auto, 2, {}, 0, 0)}, 0.85f, 0.8f, {"War", "Action", "Period"}, 5, "", ""));
    w.push_back(WI("War", "Fallen", "Strings hold a slow swell, a lone trumpet sighs far away, the timpani rolls softly: honour and loss.", {
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va, Vc}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Trumpet", "Trumpet, sighs", Role::Harmony, Figure::Sighs, q2, {Tp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.4f, {"War", "Drama"}, 2, "", ""));
    w.push_back(WI("War", "March to the front", "Cellos and basses march, the horns and trombones hold, the snare and field drum keep time: the long road.", {
        WL("March", "Cellos and basses, a march", Role::Bass, Figure::March, q4, {Vc, Cb}, 3, 0, Art::Portato, 0, {}, 0, 0),
        WL("Brass", "Horns and trombones hold", Role::Pad, Figure::Sustain, Au, {Hn, Tb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drums", "Field drum and snare", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 2, 0, Art::Auto, 15, {"fielddrum"}, 0, 0)}, 0.65f, 0.65f, {"War", "Period", "Drama"}, 3, "", ""));
    w.push_back(WI("War", "Air raid", "Violins wail in a high scale wave, the low brass blares, the strings pulse, the bass drum pounds: chaos from the sky.", {
        WL("Wail", "Violins, the scale in sixteenths", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 4, 1, Art::Legato, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Violas and cellos, eighths", Role::Harmony, Figure::Pulse, q8, {Va, Vc}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Drum", "Bass drum", Role::Rhythm, Figure::Hits, q8, {Bd}, 4, 0, Art::Auto, 6, {}, 0, 0)}, 0.9f, 0.9f, {"War", "Action", "Horror"}, 5, "", ""));
    w.push_back(WI("Trailer", "Braam rise", "Low brass and basses hold a huge chord with a swell, the strings tremble, the bass drum hits each bar: the trailer opening.", {
        WL("Braam", "Trombones, tuba, horns swell", Role::Pad, Figure::Swell, Au, {Tb, Tu, Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tremolo", "Strings tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2, Va}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hit", "Bass drum on 1", Role::Rhythm, Figure::Hits, Au, {Bd}, 4, 0, Art::Auto, 1, {}, 0, 0)}, 0.95f, 0.7f, {"Trailer", "Sci-fi", "Action"}, 5, "", ""));
    w.push_back(WI("Trailer", "Ticking build", "Violins tick in sixteenths, piano hits the downbeat, the low strings pulse, a riser of tremolo grows: act two begins.", {
        WL("Tick", "Violins, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Piano", "Piano, low hits", Role::Harmony, Figure::Hits, Au, {Pn1}, 3, -1, Art::Auto, 1, {}, 0, 0),
        WL("Pulse", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Riser", "Violas tremolo swell", Role::Pad, Figure::Swell, Au, {Va}, 2, 0, Art::Tremolo, 0, {}, 0, 0)}, 0.75f, 0.8f, {"Trailer", "Suspense", "Action"}, 4, "", ""));
    w.push_back(WI("Trailer", "Epic finale", "Strings drive broken thirds, all the brass hold the chord, choir-like horns swell, the timpani and toms pound: the final shot.", {
        WL("Strings", "Strings, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Trumpets and trombones hold", Role::Pad, Figure::Sustain, Au, {Tp, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos, basses and tuba, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb, Tu}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Drums", "Timpani and toms", Role::Rhythm, Figure::Ostinato, q16, {Ti, Tm}, 4, 0, Art::Auto, 3, {}, 0, 0)}, 0.98f, 0.95f, {"Trailer", "Adventure", "Superhero"}, 5, "", ""));
    w.push_back(WI("Trailer", "Sad trailer piano", "Piano plays slow single notes of your chord, the strings hold low, a sub-like bass holds: the quiet before the drop.", {
        WL("Piano", "Piano, slow notes", Role::Harmony, Figure::ArpUp, q4, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Violas and cellos hold", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.35f, {"Trailer", "Drama"}, 1, "", ""));
    w.push_back(WI("Trailer", "Pulse riser", "Strings pulse in eighths, then the violins climb the scale, the brass swells, the snare rolls: everything rising.", {
        WL("Pulse", "Violas and cellos, eighths", Role::Harmony, Figure::Pulse, q8, {Va, Vc}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Climb", "Violins, scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Horns and trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cymbal", "Suspended cymbal swells", Role::Rhythm, Figure::Swell, Au, {}, 3, 0, Art::Auto, 0, {"suscymbal"}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Trailer", "Action"}, 5, "", ""));
    w.push_back(WI("Action", "Heroic chase theme", "Trumpets and horns take your tune, the strings race in sixteenths, the low brass and timpani drive.", {
        WL("Tune", "Horns and trumpets, your tune", Role::Melody, Figure::Line, Au, {Hn, Tp}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Race", "Violins and violas, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Low brass", "Trombones and tuba", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, q8, {Ti}, 4, 0, Art::Auto, 5, {}, 0, 0)}, 0.9f, 0.9f, {"Action", "Adventure", "Superhero"}, 5, "", ""));
    w.push_back(WI("Superhero", "Hero's anthem", "Horns sing your tune in unison, violins answer an octave up, the strings drive, the brass holds, timpani on the downbeats.", {
        WL("Tune", "Horns in unison", Role::Melody, Figure::Line, Au, {Hn}, 4, 0, Art::Legato, 0, {}, 0, 0),
        WL("Octave", "Violins, the tune an octave up", Role::Melody, Figure::Line, Au, {V1, V2}, 3, 1, Art::Legato, 0, {}, 0, 0),
        WL("Drive", "Violas and cellos, eighths", Role::Harmony, Figure::Pulse, q8, {Va, Vc}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Trumpets and trombones hold", Role::Pad, Figure::Sustain, Au, {Tp, Tb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses and tuba", Role::Bass, Figure::Sustain, Au, {Cb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani on 1", Role::Rhythm, Figure::Hits, Au, {Ti}, 4, 0, Art::Auto, 1, {}, 0, 0)}, 0.9f, 0.85f, {"Superhero", "Inspirational", "Trailer"}, 5, "", ""));
    w.push_back(WI("War", "Requiem for soldiers", "Cellos sing your tune, the violins hold above, the horns and trombones hold, the snare taps a slow march.", {
        WL("Tune", "Cellos, your tune", Role::Melody, Figure::Line, Au, {Vc}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("High", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Brass", "Horns and trombones hold", Role::Pad, Figure::Sustain, Au, {Hn, Tb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Snare", "Snare, slow march", Role::Rhythm, Figure::Pulse, q4, {Sn}, 1, 0, Art::Auto, 2, {}, 0, 0)}, 0.5f, 0.5f, {"War", "Drama"}, 3, "", ""));
    w.push_back(WI("Trailer", "Epic choir theme", "Horns and trombones carry your tune in octaves, the strings drive broken thirds, the timpani and toms pound.", {
        WL("Tune", "Horns and trombones, your tune", Role::Melody, Figure::Line, Au, {Hn, Tb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Strings", "Strings, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Bass", "Cellos, basses, tuba", Role::Bass, Figure::Pulse, q8, {Vc, Cb, Tu}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Drums", "Timpani and toms", Role::Rhythm, Figure::Hits, q8, {Ti, Tm}, 4, 0, Art::Auto, 5, {}, 0, 0)}, 0.95f, 0.9f, {"Trailer", "Fantasy", "Adventure"}, 5, "", ""));
}
__attribute__((noinline)) static void written3(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Percussion", "Trailer drums: war", "Bass drum and toms in heavy eighths, the snare on 2 and 4, the cymbals crash on the bar: war drums for any action.", {
        WL("Toms", "Toms, heavy eighths", Role::Rhythm, Figure::Ostinato, q8, {Tm}, 4, 0, Art::Auto, 22, {}, 0, 0),
        WL("Kick", "Bass drum, on the beat", Role::Rhythm, Figure::Pulse, q4, {Bd}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Anvil", "Anvil on 2 and 4", Role::Rhythm, Figure::Hits, q8, {}, 3, 0, Art::Auto, 2, {"anvil"}, 0, 0),
        WL("Crash", "Cymbal on 1", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0)}, 0.9f, 0.7f, {"Trailer", "Action", "War"}, 5, "", ""));
    w.push_back(WI("Percussion", "Taiko storm", "Toms roll in sixteenths around the bass drum, the timpani hits the downbeat: Japanese-style power drums.", {
        WL("Toms", "Toms, rolling sixteenths", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 4, 0, Art::Auto, 9, {}, 0, 0),
        WL("Kick", "Bass drum", Role::Rhythm, Figure::Hits, q8, {Bd}, 4, 0, Art::Auto, 3, {}, 0, 0),
        WL("Timpani", "Timpani on 1", Role::Rhythm, Figure::Hits, Au, {Ti}, 4, 0, Art::Auto, 1, {}, 0, 0)}, 0.9f, 0.8f, {"Action", "Trailer", "Games"}, 5, "", ""));
    w.push_back(WI("Percussion", "Military snares", "Snare and field drum in a march, the bass drum on 1 and 3, the cymbals on the bar: parade or battle.", {
        WL("Snare", "Snare, a march", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 3, 0, Art::Auto, 15, {"fielddrum"}, 0, 0),
        WL("Kick", "Bass drum on 1 and 3", Role::Rhythm, Figure::Hits, q8, {Bd}, 3, 0, Art::Auto, 2, {}, 0, 0),
        WL("Cymbal", "Cymbals on the bar", Role::Rhythm, Figure::Hits, Au, {Cy}, 2, 0, Art::Auto, 1, {"piatti"}, 0, 0)}, 0.7f, 0.6f, {"War", "Period"}, 4, "", ""));
    w.push_back(WI("Percussion", "Tension ticks", "Woodblocks and claves tick in sixteenths, a low tom on the beat, the suspended cymbal swells into the bar: suspense percussion.", {
        WL("Ticks", "Woodblocks and claves", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"woodblocks", "claves"}, 0, 0),
        WL("Tom", "Low tom on the beat", Role::Rhythm, Figure::Pulse, q4, {Tm}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Swell", "Suspended cymbal swells", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.45f, 0.6f, {"Suspense", "Crime", "Action"}, 2, "", ""));
    w.push_back(WI("Percussion", "Forge drums", "Anvil and snare on the accents, the toms pound, the bass drum on the beat: metal being forged.", {
        WL("Anvil", "Anvil on the accents", Role::Rhythm, Figure::Hits, q8, {}, 3, 0, Art::Auto, 13, {"anvil"}, 0, 0),
        WL("Toms", "Toms, eighths", Role::Rhythm, Figure::Ostinato, q8, {Tm}, 3, 0, Art::Auto, 5, {}, 0, 0),
        WL("Kick", "Bass drum", Role::Rhythm, Figure::Pulse, q4, {Bd}, 4, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.7f, {"Action", "Fantasy", "Games"}, 4, "", ""));
    w.push_back(WI("Suspense", "Footsteps", "Pizzicato cellos and basses step in quarters, the violins hold a thin high note, the bassoon creeps: someone is in the house.", {
        WL("Steps", "Cellos and basses, pizzicato quarters", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Thin", "Violins, a thin high note", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::SulPont, 0, {}, 0, 0),
        WL("Creep", "Bassoon, slow turns", Role::Harmony, Figure::Turns, q4, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.45f, {"Suspense", "Horror", "Mystery"}, 2, "", ""));
    w.push_back(WI("Suspense", "Held breath", "Violins and violas hold in harmonics, a soft bass drum beats like a heart, the cellos hold low: don't move.", {
        WL("Glass", "Violins and violas, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Heart", "Bass drum, a heartbeat", Role::Rhythm, Figure::Hits, q8, {Bd}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Low", "Cellos and basses hold", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.35f, {"Suspense", "Horror", "Underscore"}, 1, "", ""));
    w.push_back(WI("Suspense", "Surveillance", "Synth slot ticks in sixteenths, the piano plays single low notes, the violas hold sul ponticello: being watched.", {
        WL("Synth", "Synth slot, sixteenths", Role::Harmony, Figure::Pulse, q16, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, low notes", Role::Harmony, Figure::Hits, Au, {Pn1}, 2, -1, Art::Auto, 1, {}, 0, 0),
        WL("Glass", "Violas, sul ponticello", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulPont, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Suspense", "Crime", "Sci-fi"}, 2, "", ""));
    w.push_back(WI("Suspense", "Slow burn", "Cellos and basses pulse in slow quarters, the violins hold, a trombone swells far below: the tension that keeps growing.", {
        WL("Pulse", "Cellos and basses, quarters", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Hold", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Trombone", "Trombone swells", Role::Pad, Figure::Swell, Au, {Tb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.45f, {"Suspense", "Drama", "Crime"}, 2, "", ""));
    w.push_back(WI("Suspense", "Last seconds", "Violins tick in quiet sixteenths, the violas pulse in eighths, cellos and basses on the beat, the sizzle cymbal swells: time running out.", {
        WL("Tick", "Violins, quiet sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Eighths", "Violas, eighths", Role::Harmony, Figure::Pulse, q8, {Va}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Beat", "Cellos and basses on the beat", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Swell", "Sizzle cymbal", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"sizzle"}, 0, 0)}, 0.55f, 0.75f, {"Suspense", "Action", "Crime"}, 3, "", ""));
    w.push_back(WI("Suspense", "Shifting shadows", "Violas and cellos turn darkly through the key, the clarinets sigh, the basses hold: nothing is what it seems.", {
        WL("Turns", "Violas and cellos, turning", Role::Harmony, Figure::Turns, q8, {Va, Vc}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Sighs", "Clarinets, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses hold", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Suspense", "Mystery"}, 2, "", ""));
    w.push_back(WI("Suspense", "Pressure cooker", "Strings pulse in sixteenths that keep returning to the root, the horns swell, the timpani beats eighths: about to explode.", {
        WL("Pedal", "Violins and violas, pedal sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani, eighths", Role::Rhythm, Figure::Pulse, q8, {Ti}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.7f, 0.8f, {"Suspense", "Action", "Trailer"}, 4, "", ""));
    w.push_back(WI("Mystery", "The clue", "Celesta and harp turn round the chord, the pizzicato violas tiptoe, the bassoon holds: something hidden in plain sight.", {
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, slow up", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tiptoe", "Violas pizzicato", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Bassoon", "Bassoon holds", Role::Bass, Figure::Sustain, Au, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Mystery", "Fantasy", "Animation"}, 2, "", ""));
    w.push_back(WI("Mystery", "Old mansion", "The clarinets turn in the low register, the violins hold sul tasto, the harp rolls each chord, the basses hold: dust and secrets.", {
        WL("Clarinets", "Clarinets, low turns", Role::Harmony, Figure::Turns, q8, {Cl}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Harp", "Harp, rolls", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.45f, {"Mystery", "Horror", "Period"}, 2, "", ""));
    w.push_back(WI("Mystery", "Puzzle box", "Pizzicato strings and marimba play broken chords, the flutes turn, the cellos walk: curious, clever, light.", {
        WL("Pizz", "Violins pizzicato, broken chords", Role::Harmony, Figure::Broken, q8, {V1, V2}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Marimba", "Marimba, broken chords", Role::Harmony, Figure::Broken, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Walk", "Cellos, pizzicato walk", Role::Bass, Figure::PizzWalk, q4, {Vc}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.4f, 0.65f, {"Mystery", "Comedy", "Games"}, 2, "", ""));
    w.push_back(WI("Mystery", "Detective's desk", "The vibraphone plays your chord in slow notes, muted strings hold, the basses walk pizzicato: smoke and a lamp.", {
        WL("Vibes", "Vibraphone, slow notes", Role::Harmony, Figure::ArpUpDown, q8, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Strings", "Violins and violas, muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Walk", "Basses, pizzicato walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Mystery", "Crime", "Period"}, 2, "", ""));
    w.push_back(WI("Crime", "Heist", "Pizzicato strings pulse in eighths, the brushes tick, the bass walks, the vibraphone hits the chords: cool and confident.", {
        WL("Pizz", "Violins and violas, pizzicato eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Walk", "Basses, a walking line", Role::Bass, Figure::PizzWalk, q4, {Cb}, 3, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone on the chords", Role::Harmony, Figure::Hits, q8, {}, 2, 0, Art::Auto, 13, {"vibraphone"}, 0, 0),
        WL("Shakers", "Shakers, soft", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.55f, 0.7f, {"Crime", "Comedy", "Action"}, 3, "", ""));
    w.push_back(WI("Crime", "Spy groove", "Low strings play a pulsing ostinato, the brass stabs the off-beats, the bongo-like toms tick, the vibraphone shimmers: sixties espionage.", {
        WL("Ostinato", "Cellos and basses, a pulsing ostinato", Role::Bass, Figure::Ostinato, q8, {Vc, Cb}, 3, 0, Art::Staccato, 5, {}, 0, 0),
        WL("Stabs", "Trumpets and trombones, off-beats", Role::Rhythm, Figure::Hits, q8, {Tp, Tb}, 3, 0, Art::Staccato, 15, {}, 0, 0),
        WL("Toms", "Toms, light", Role::Rhythm, Figure::Ostinato, q8, {Tm}, 2, 0, Art::Auto, 4, {}, 0, 0),
        WL("Vibes", "Vibraphone holds", Role::Harmony, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0)}, 0.6f, 0.75f, {"Crime", "Action", "Period"}, 3, "", ""));
    w.push_back(WI("Crime", "Noir rain", "Muted horn holds, violins hold sul tasto, the piano plays sparse low notes, basses pluck: a city at night.", {
        WL("Horn", "Horn, muted", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Piano", "Piano, sparse low notes", Role::Harmony, Figure::ArpRandom, q4, {Pn1}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses pizzicato", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.3f, 0.4f, {"Crime", "Mystery", "Drama"}, 2, "", ""));
    w.push_back(WI("Crime", "Interrogation", "A low synth pulse in quarters, violins hold a high cluster-like note, cellos hold: cold and relentless questions.", {
        WL("Pulse", "Synth slot, quarters", Role::Harmony, Figure::Pulse, q4, {Fr1}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins hold high", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::SulPont, 0, {}, 0, 0),
        WL("Low", "Cellos hold", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.4f, {"Crime", "Suspense", "Underscore"}, 2, "", ""));
    w.push_back(WI("Crime", "Mob boss", "Low brass hold, the cellos and basses march slowly, the clarinets hold a dark chord, the snare brushes: power in a quiet room.", {
        WL("Brass", "Trombones and tuba hold", Role::Pad, Figure::Sustain, Au, {Tb, Tu}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("March", "Cellos and basses, slow march", Role::Bass, Figure::March, q4, {Vc, Cb}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets hold", Role::Pad, Figure::Sustain, Au, {Cl}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Shakers", "Shakers, slow", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.45f, 0.5f, {"Crime", "Drama", "Period"}, 3, "", ""));
    w.push_back(WI("Horror", "Something in the dark", "Basses and cellos hold a low drone, violins hold sul ponticello high, a tam-tam swells: dread.", {
        WL("Drone", "Cellos and basses, low", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, sul ponticello high", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::SulPont, 0, {}, 0, 0),
        WL("Tam-tam", "Tam-tam swells", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"tamtam"}, 0, 0)}, 0.35f, 0.3f, {"Horror", "Suspense"}, 2, "", ""));
    w.push_back(WI("Horror", "Music box nightmare", "Celesta and glockenspiel turn round the chord like a broken toy, violas tremble, the basses hold: innocence gone wrong.", {
        WL("Box", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, sighs", Role::Harmony, Figure::Sighs, q4, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tremble", "Violas tremolo", Role::Pad, Figure::Tremolo, Au, {Va}, 1, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.45f, {"Horror", "Mystery", "Fantasy"}, 2, "", ""));
    w.push_back(WI("Horror", "Stalker", "Pizzicato basses on the beat, col legno violins tick, the bassoons hold low, a bass drum hit now and then: it's following you.", {
        WL("Steps", "Basses, pizzicato", Role::Bass, Figure::Pulse, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::ColLegno, 3, {}, 0, 0),
        WL("Bassoons", "Bassoons hold low", Role::Pad, Figure::Sustain, Au, {Bn}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Hit", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 2, 0, Art::Auto, 8, {}, 0, 0)}, 0.4f, 0.5f, {"Horror", "Suspense", "Crime"}, 2, "", ""));
}
__attribute__((noinline)) static void written4(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Horror", "Possession", "Violins and violas tremble in falling thirds, the low brass swell, cellos and basses pulse, the gong rolls: it has taken over.", {
        WL("Falling", "Violins and violas, falling thirds", Role::Harmony, Figure::Cascade, q16, {V1, V2, Va}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Gong", "Gong", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"gong"}, 0, 0)}, 0.75f, 0.75f, {"Horror", "Trailer"}, 4, "", ""));
    w.push_back(WI("Horror", "Abandoned asylum", "Violins sigh off-pitch in harmonics, the violas hold sul ponticello, the piano strikes low clusters of your chord, a ratchet creaks: wrongness everywhere.", {
        WL("Sighs", "Violins, harmonics sighs", Role::Harmony, Figure::Sighs, q4, {V1, V2}, 1, 1, Art::Harmonics, 0, {}, 0, 0),
        WL("Glass", "Violas sul ponticello", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Piano", "Piano, low hits", Role::Harmony, Figure::Hits, Au, {Pn1}, 2, -1, Art::Auto, 8, {}, 0, 0),
        WL("Creak", "Ratchet", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 19, {"ratchet"}, 0, 0)}, 0.4f, 0.45f, {"Horror", "Suspense"}, 2, "", ""));
    w.push_back(WI("Horror", "Ritual", "The toms and bass drum beat a slow pattern, the low strings drone, the horns hold a dark chord, the rain stick rattles: something ancient wakes.", {
        WL("Drums", "Toms and bass drum", Role::Rhythm, Figure::Hits, q8, {Tm, Bd}, 3, 0, Art::Auto, 5, {}, 0, 0),
        WL("Drone", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, -1, Art::Sordino, 0, {}, 0, 0),
        WL("Rain", "Rain stick", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"rainstick"}, 0, 0)}, 0.6f, 0.55f, {"Horror", "Fantasy", "Games"}, 3, "", ""));
    w.push_back(WI("Horror", "Jump-scare build", "Violins climb in sixteenths through the key, the violas tremble, the low brass swells and the bass drum hits on the bar: wait for it.", {
        WL("Climb", "Violins, the scale in sixteenths", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Tremble", "Violas tremolo", Role::Pad, Figure::Tremolo, Au, {Va}, 2, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Brass", "Trombones swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hit", "Bass drum on 1", Role::Rhythm, Figure::Hits, Au, {Bd}, 4, 0, Art::Auto, 1, {}, 0, 0)}, 0.7f, 0.75f, {"Horror", "Suspense", "Trailer"}, 4, "", ""));
    w.push_back(WI("Suspense", "Lead: lonely cello", "A cello sings your tune alone, low and close: for the quiet, tense moments.", {
        WL("Tune", "Cello, your tune", Role::Melody, Figure::Line, Au, {Vc}, 2, 0, Art::Legato, 0, {}, 0, 0)}, 0.3f, 0.3f, {"Suspense", "Drama", "Underscore"}, 2, "", ""));
    w.push_back(WI("Mystery", "Lead: clarinet and celesta", "The clarinet takes your tune, the celesta doubles it an octave higher: curious and a little magic.", {
        WL("Tune", "Clarinet, your tune", Role::Melody, Figure::Line, Au, {Cl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Celesta", "Celesta, an octave up", Role::Colour, Figure::Line, Au, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.35f, {"Mystery", "Fantasy", "Animation"}, 2, "", ""));
    w.push_back(WI("Crime", "Lead: muted trumpet", "A muted trumpet plays your tune: noir, smoke, late night.", {
        WL("Tune", "Trumpet, muted", Role::Melody, Figure::Line, Au, {Tp}, 2, 0, Art::Sordino, 0, {}, 0, 0)}, 0.35f, 0.3f, {"Crime", "Mystery", "Period"}, 2, "", ""));
    w.push_back(WI("Horror", "Lead: ghost violin", "Violins in harmonics play your tune high above everything: thin, pale, haunted.", {
        WL("Tune", "Violins, harmonics", Role::Melody, Figure::Line, Au, {V1}, 1, 1, Art::Harmonics, 0, {}, 0, 0)}, 0.25f, 0.3f, {"Horror", "Suspense", "Fantasy"}, 1, "", ""));
    w.push_back(WI("Suspense", "Lead: oboe and second voice", "The oboe sings your tune, the clarinet follows a third below: intimate and uneasy.", {
        WL("Tune", "Oboe, your tune", Role::Melody, Figure::Line, Au, {Ob}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Second", "Clarinet, a third below", Role::SecondVoice, Figure::Line, Au, {Cl}, 1, 0, Art::Legato, 2, {}, 0, 0)}, 0.35f, 0.35f, {"Suspense", "Drama", "Romance"}, 2, "", ""));
    w.push_back(WI("Crime", "Noir theme", "A muted trumpet takes your tune, the strings hold muted, the vibraphone shimmers, the basses walk.", {
        WL("Tune", "Trumpet, muted", Role::Melody, Figure::Line, Au, {Tp}, 2, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone", Role::Harmony, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Walk", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.4f, 0.5f, {"Crime", "Mystery", "Period"}, 2, "", ""));
    w.push_back(WI("Horror", "Haunted waltz", "The violins play your tune sul tasto, the celesta turns, the strings sway in a slow waltz, the basses pluck.", {
        WL("Tune", "Violins sul tasto", Role::Melody, Figure::Line, Au, {V1}, 2, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Waltz", "Violas, a slow waltz", Role::Harmony, Figure::Waltz, Au, {V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Horror", "Fantasy", "Period"}, 2, "", "3/4"));
    w.push_back(WI("Suspense", "Thriller theme", "Violas and cellos carry your tune low, the violins tick sixteenths above, the basses pulse, the horns hold.", {
        WL("Tune", "Violas and cellos, your tune", Role::Melody, Figure::Line, Au, {Va, Vc}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Tick", "Violins, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses, eighths", Role::Bass, Figure::Pulse, q8, {Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.6f, 0.7f, {"Suspense", "Crime", "Action"}, 3, "", ""));
    w.push_back(WI("Fantasy", "Elven forest", "Harp and celesta ripple through the key, flutes hold high, violins hold in harmonics, the cellos hold: an ancient, glowing wood.", {
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes hold high", Role::Pad, Figure::Sustain, Au, {Fl}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.6f, {"Fantasy", "Games"}, 2, "", ""));
    w.push_back(WI("Fantasy", "Dragonwing", "Horns and trombones swell, the strings climb in broken thirds, cellos and basses gallop, the timpani rolls: wings over the mountains.", {
        WL("Brass", "Horns and trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Climb", "Violins and violas, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Gallop", "Cellos and basses, a gallop", Role::Bass, Figure::Ostinato, q16, {Vc, Cb}, 4, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0)}, 0.9f, 0.9f, {"Fantasy", "Adventure", "Trailer"}, 5, "", ""));
    w.push_back(WI("Fantasy", "Wizard's tower", "The clarinets turn in the low register, celesta and glockenspiel fall in thirds, the violas hold sul tasto: spells being woven.", {
        WL("Clarinets", "Clarinets, low turns", Role::Harmony, Figure::Turns, q8, {Cl}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, falling thirds", Role::Harmony, Figure::Cascade, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, falling thirds", Role::Harmony, Figure::Cascade, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas sul tasto", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Fantasy", "Mystery", "Animation"}, 2, "", ""));
    w.push_back(WI("Fantasy", "Setting out", "Strings drive eighths, horns hold the chord, the flutes turn above, the basses and timpani march: setting off.", {
        WL("Drive", "Violins II and violas, eighths", Role::Harmony, Figure::Pulse, q8, {V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q16, {Fl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("March", "Cellos and basses, a march", Role::Bass, Figure::March, q4, {Vc, Cb}, 3, 0, Art::Portato, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, Au, {Ti}, 2, 0, Art::Auto, 2, {}, 0, 0)}, 0.65f, 0.7f, {"Fantasy", "Adventure", "Games"}, 3, "", ""));
    w.push_back(WI("Fantasy", "Kingdom hall", "Trumpets and trombones hold a royal chord, the strings move in broken chords, the timpani and cymbals mark the bar: a court in its glory.", {
        WL("Brass", "Trumpets and trombones hold", Role::Pad, Figure::Sustain, Au, {Tp, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings, broken chords", Role::Harmony, Figure::Broken, q8, {V1, V2, Va}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 3, 0, Art::Portato, 0, {}, 0, 0),
        WL("Timpani", "Timpani on 1", Role::Rhythm, Figure::Hits, Au, {Ti}, 3, 0, Art::Auto, 1, {}, 0, 0),
        WL("Cymbal", "Cymbals on the bar", Role::Rhythm, Figure::Hits, Au, {Cy}, 2, 0, Art::Auto, 1, {"piatti"}, 0, 0)}, 0.75f, 0.7f, {"Fantasy", "Period", "Adventure"}, 4, "", ""));
    w.push_back(WI("Fantasy", "Fairy dust", "Glockenspiel and crotales turn, the harp waves, the flutes flutter in sixteenths: tiny wings, bright light.", {
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q16, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Crotales", "Crotales, falling thirds", Role::Harmony, Figure::Cascade, q8, {}, 1, 0, Art::Auto, 0, {"crotales"}, 0, 0),
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, fluttering", Role::Harmony, Figure::ArpUpDown, q16, {Fl}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Strings", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.7f, {"Fantasy", "Animation", "Holiday"}, 2, "", ""));
    w.push_back(WI("Fantasy", "Dark sorcerer", "Low brass hold, the bassoons and cellos turn darkly, a choir-like horn chord swells, the tam-tam rolls: forbidden power.", {
        WL("Low brass", "Trombones and tuba hold", Role::Pad, Figure::Sustain, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Turns", "Bassoons and cellos, dark turns", Role::Harmony, Figure::Turns, q8, {Bn, Vc}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Tam-tam", "Tam-tam", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"tamtam"}, 0, 0)}, 0.6f, 0.55f, {"Fantasy", "Horror", "Games"}, 3, "", ""));
    w.push_back(WI("Sci-fi", "Deep space", "Synth slot holds a vast chord, the violins hold in harmonics, the cellos and basses hold very low: the void between stars.", {
        WL("Synth", "Synth slot holds", Role::Pad, Figure::Sustain, Au, {Fr1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Harmonics, 0, {}, 0, 0),
        WL("Low", "Cellos and basses, low", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.3f, {"Sci-fi", "Underscore", "Documentary"}, 1, "", ""));
    w.push_back(WI("Sci-fi", "Starship engine", "Synth slot drives pedal sixteenths, the cellos and basses pulse, the horns swell, the toms tick: ready for launch.", {
        WL("Synth", "Synth slot, pedal sixteenths", Role::Harmony, Figure::Ostinato, q16, {Fr1}, 3, 0, Art::Auto, 22, {}, 0, 0),
        WL("Pulse", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 2, 0, Art::Auto, 9, {}, 0, 0)}, 0.75f, 0.85f, {"Sci-fi", "Action", "Games"}, 4, "", ""));
    w.push_back(WI("Sci-fi", "Alien signal", "Violins tick sul ponticello in sixteenths, the vibraphone plays random notes of your chord, the basses hold: a message from somewhere else.", {
        WL("Tick", "Violins, sul ponticello sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, random notes", Role::Harmony, Figure::ArpRandom, q8, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Bass", "Basses hold", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Sci-fi", "Mystery", "Suspense"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Cyber city", "Synth slot and piano drive a cell in eighths, the strings stab off the beat, the basses pulse: neon streets.", {
        WL("Synth", "Synth slot, a cell", Role::Harmony, Figure::ArpPedal, q8, {Fr1}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, eighths", Role::Harmony, Figure::Pulse, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Stabs", "Violins and violas, off-beats", Role::Rhythm, Figure::Hits, q8, {V1, V2, Va}, 2, 0, Art::Staccato, 15, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Staccato, 0, {}, 0, 0)}, 0.65f, 0.8f, {"Sci-fi", "Crime", "Action"}, 3, "", ""));
    w.push_back(WI("Sci-fi", "Time warp", "Violins and violas run up and down the scale in sixteenth triplets, the synth slot swells, the basses hold: time bending.", {
        WL("Warp", "Violins and violas, the scale in triplets", Role::Harmony, Figure::ScaleWave, q16t, {V1, V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Synth", "Synth slot swells", Role::Pad, Figure::Swell, Au, {Fr1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.85f, {"Sci-fi", "Fantasy", "Games"}, 3, "", ""));
}
__attribute__((noinline)) static void written5(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Sci-fi", "Artificial mind", "The piano and marimba repeat a falling cell, the violins hold, a quiet synth pulse ticks: a machine thinking.", {
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Marimba", "Marimba, falling thirds", Role::Harmony, Figure::Cascade, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Hold", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Synth slot, quiet eighths", Role::Harmony, Figure::Pulse, q8, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.65f, {"Sci-fi", "Underscore", "Documentary"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Planetfall", "Horns and trombones hold a huge chord, the strings tremble, the synth slot drones low, the bass drum hits each bar: arrival.", {
        WL("Brass", "Horns and trombones hold", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tremolo", "Strings tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2, Va}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Drone", "Synth slot, low", Role::Bass, Figure::Sustain, Au, {Fr1, Cb}, 3, -1, Art::Auto, 0, {}, 0, 0),
        WL("Hit", "Bass drum on 1", Role::Rhythm, Figure::Hits, Au, {Bd}, 4, 0, Art::Auto, 1, {}, 0, 0)}, 0.85f, 0.65f, {"Sci-fi", "Trailer", "Adventure"}, 5, "", ""));
    w.push_back(WI("Games", "Overworld", "Pizzicato strings bounce in eighths, the flutes turn, the horns hold, the snare taps: a map to explore.", {
        WL("Pizz", "Violins pizzicato, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses pizzicato", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Woodblocks", "Woodblocks tap", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0)}, 0.55f, 0.7f, {"Games", "Adventure", "Animation"}, 3, "", ""));
    w.push_back(WI("Games", "Boss battle", "Strings hammer pedal sixteenths, all the brass stab, the low strings and timpani pound, the toms roll: the final enemy.", {
        WL("Strings", "Violins and violas, pedal sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Brass", "Horns, trumpets, trombones stab", Role::Rhythm, Figure::Hits, q8, {Hn, Tp, Tb}, 4, 0, Art::Marcato, 13, {}, 0, 0),
        WL("Bass", "Cellos, basses, tuba", Role::Bass, Figure::Pulse, q8, {Vc, Cb, Tu}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Drums", "Timpani and toms", Role::Rhythm, Figure::Ostinato, q16, {Ti, Tm}, 4, 0, Art::Auto, 3, {}, 0, 0)}, 0.95f, 0.95f, {"Games", "Action", "Fantasy"}, 5, "", ""));
    w.push_back(WI("Games", "Puzzle room", "Marimba and celesta play a gentle cell, pizzicato violas tick, the clarinets hold: think it through.", {
        WL("Marimba", "Marimba, a cell", Role::Harmony, Figure::ArpPedal, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Violas pizzicato", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Clarinets", "Clarinets hold", Role::Pad, Figure::Sustain, Au, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.6f, {"Games", "Mystery", "Animation"}, 2, "", ""));
    w.push_back(WI("Games", "Village theme bed", "The harp and pizzicato strings play broken chords, the oboe turns, the bassoon walks: a peaceful town.", {
        WL("Harp", "Harp, broken chords", Role::Harmony, Figure::Broken, q8, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Oboe", "Oboe, turning", Role::Harmony, Figure::Turns, q8, {Ob}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bassoon", "Bassoon, walking", Role::Bass, Figure::PizzWalk, q4, {Bn}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Games", "Fantasy", "Animation"}, 2, "", ""));
    w.push_back(WI("Games", "Victory fanfare bed", "Trumpets and horns hold the chord bright, the strings run up the scale, the cymbals crash, the timpani rolls: level complete.", {
        WL("Brass", "Trumpets and horns hold", Role::Pad, Figure::Sustain, Au, {Tp, Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Run", "Violins, the scale", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Bass", "Cellos, basses, trombones", Role::Bass, Figure::Sustain, Au, {Vc, Cb, Tb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0)}, 0.85f, 0.8f, {"Games", "Adventure", "Superhero"}, 5, "", ""));
    w.push_back(WI("Games", "Stealth level", "Col legno violins tick, the cellos pulse quietly, the vibraphone hits single notes, the bass clarinet holds: keep to the shadows.", {
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Pulse", "Cellos, quiet eighths", Role::Bass, Figure::Pulse, q8, {Vc}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, single notes", Role::Harmony, Figure::ArpRandom, q4, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Low", "Bass clarinet holds", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"bassclarinet"}, 0, 0)}, 0.35f, 0.6f, {"Games", "Suspense", "Crime"}, 2, "", ""));
    w.push_back(WI("Animation", "Sneaking around", "Pizzicato strings tiptoe on the beat, the bassoon plays short notes, the clarinet turns: a cartoon sneak.", {
        WL("Tiptoe", "Strings pizzicato", Role::Harmony, Figure::Pulse, q4, {V1, V2, Va}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Bassoon", "Bassoon, short notes", Role::Bass, Figure::Pulse, q8, {Bn}, 2, 0, Art::Staccato, 3, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Staccato, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Animation", "Comedy"}, 2, "", ""));
    w.push_back(WI("Animation", "Bouncy", "Pizzicato strings and xylophone bounce in eighths, the tuba oom-pahs, the snare taps: silly and happy.", {
        WL("Pizz", "Strings pizzicato, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Xylo", "Xylophone, broken chords", Role::Harmony, Figure::Broken, q8, {}, 2, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Tuba", "Tuba, oom-pah", Role::Bass, Figure::March, q4, {Tu}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Snare", "Snare taps", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0)}, 0.55f, 0.7f, {"Animation", "Comedy", "Holiday"}, 3, "", ""));
    w.push_back(WI("Animation", "Wide-eyed wonder", "Celesta and harp turn, the flutes wave through the key, the strings hold in harmonics: a child sees magic.", {
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0)}, 0.3f, 0.6f, {"Animation", "Fantasy", "Holiday"}, 2, "", ""));
    w.push_back(WI("Comedy", "Caper", "Pizzicato strings walk, the clarinets and bassoons play staccato broken chords, the woodblock ticks: a plan that will surely go wrong.", {
        WL("Walk", "Cellos and basses, pizzicato walk", Role::Bass, Figure::PizzWalk, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Winds", "Clarinets and bassoons, staccato", Role::Harmony, Figure::Broken, q8, {Cl, Bn}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Wood", "Woodblock", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 3, {"woodblocks"}, 0, 0)}, 0.5f, 0.7f, {"Comedy", "Crime", "Animation"}, 3, "", ""));
    w.push_back(WI("Comedy", "Awkward pause", "The bassoon holds a single note, the pizzicato violins pluck a few notes, the clarinet sighs: uncomfortable silence.", {
        WL("Bassoon", "Bassoon holds", Role::Bass, Figure::Sustain, Au, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Violins, a few plucks", Role::Harmony, Figure::ArpRandom, q4, {V1}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q2, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.15f, 0.3f, {"Comedy", "Underscore", "Animation"}, 1, "", ""));
    w.push_back(WI("Comedy", "Chaos in the kitchen", "Violins race up and down the scale, the xylophone and woodwinds chatter in sixteenths, the tuba stomps, the snare rolls: everything falls.", {
        WL("Race", "Violins, scale in sixteenths", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Chatter", "Flutes and clarinets, sixteenths", Role::Harmony, Figure::ArpRandom, q16, {Fl, Cl}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Xylo", "Xylophone", Role::Harmony, Figure::Turns, q16, {}, 2, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Tuba", "Tuba stomps", Role::Bass, Figure::Pulse, q4, {Tu}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Cymbal", "Suspended cymbal swells", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.75f, 0.85f, {"Comedy", "Animation", "Action"}, 4, "", ""));
    w.push_back(WI("Holiday", "Sleigh ride", "Sleigh bells ring in eighths, the strings pulse, the flutes and glockenspiel turn, the horns hold: snow and lights.", {
        WL("Bells", "Sleigh bells", Role::Rhythm, Figure::Pulse, q8, {}, 2, 0, Art::Auto, 0, {"sleighbells"}, 0, 0),
        WL("Strings", "Violins and violas, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Flutes", "Flutes and glockenspiel, turning", Role::Harmony, Figure::Turns, q16, {Fl, Gl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.6f, 0.75f, {"Holiday", "Animation", "Comedy"}, 3, "", ""));
    w.push_back(WI("Holiday", "Fireside", "Celesta and harp ring softly, the strings hold warm, the clarinets turn: home on a winter night.", {
        WL("Celesta", "Celesta, slow up and down", Role::Harmony, Figure::ArpUpDown, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Violins and violas hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets, turning", Role::Harmony, Figure::Turns, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.5f, {"Holiday", "Drama", "Romance"}, 1, "", ""));
    w.push_back(WI("Holiday", "Toy workshop", "Xylophone and glockenspiel turn, the pizzicato strings tick, the bassoons oom-pah, the triangle rings: tiny hammers.", {
        WL("Xylo", "Xylophone, turning", Role::Harmony, Figure::Turns, q16, {}, 2, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Glock", "Glockenspiel, falling thirds", Role::Harmony, Figure::Cascade, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Bassoons", "Bassoons, oom-pah", Role::Bass, Figure::March, q4, {Bn}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Triangle", "Triangle", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 2, {"triangle"}, 0, 0)}, 0.5f, 0.75f, {"Holiday", "Animation", "Comedy"}, 3, "", ""));
    w.push_back(WI("Western", "Open range", "Horns hold far away, the strings pulse in a slow lope, the basses walk, the guitar-like harp strums: big sky country.", {
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Lope", "Violins and violas, a lope", Role::Harmony, Figure::Pulse, q8t, {V1, V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.45f, 0.55f, {"Western", "Adventure", "Documentary"}, 3, "", ""));
    w.push_back(WI("Western", "Showdown", "A single bass note pulses, the violins hold a high tremolo, the trumpet holds far away, the whip-like woodblock cracks: high noon.", {
        WL("Pulse", "Cellos and basses, quarters", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Tremolo", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 2, 1, Art::Tremolo, 0, {}, 0, 0),
        WL("Trumpet", "Trumpet holds", Role::Pad, Figure::Sustain, Au, {Tp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Crack", "Woodblock", Role::Rhythm, Figure::Hits, Au, {}, 2, 0, Art::Auto, 8, {"woodblocks"}, 0, 0)}, 0.45f, 0.4f, {"Western", "Suspense", "Action"}, 3, "", ""));
    w.push_back(WI("Western", "Gallop west", "The strings gallop, the horns hold, the snare drives, the anvil rings on the bar: riders on the plain.", {
        WL("Gallop", "Violins and violas, a gallop", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses, a gallop", Role::Bass, Figure::Ostinato, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Snare", "Snare", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 2, 0, Art::Auto, 15, {}, 0, 0),
        WL("Anvil", "Anvil on the bar", Role::Rhythm, Figure::Hits, Au, {}, 2, 0, Art::Auto, 1, {"anvil"}, 0, 0)}, 0.8f, 0.85f, {"Western", "Action", "Adventure"}, 4, "", ""));
    w.push_back(WI("Documentary", "Wildlife morning", "Marimba and harp in gentle broken chords, the strings hold, the clarinets turn: nature waking.", {
        WL("Marimba", "Marimba, broken chords", Role::Harmony, Figure::Broken, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Harp", "Harp, broken chords", Role::Harmony, Figure::Broken, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Documentary", "Underscore"}, 2, "", ""));
    w.push_back(WI("Documentary", "Migration", "The strings pulse in steady eighths, the horns hold, the violins wave slowly through the key, the timpani rolls: thousands on the move.", {
        WL("Pulse", "Violas and cellos, eighths", Role::Harmony, Figure::Pulse, q8, {Va, Vc}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Wave", "Violins, a slow wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0)}, 0.55f, 0.7f, {"Documentary", "Inspirational", "Adventure"}, 3, "", ""));
    w.push_back(WI("Documentary", "Deep ocean", "The harp and celesta fall slowly through the key, the cellos and basses hold very low, the violins hold sul tasto: dark water, slow light.", {
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta", Role::Harmony, Figure::Cascade, q4, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Low", "Cellos and basses, low", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Documentary", "Underscore", "Fantasy"}, 1, "", ""));
    w.push_back(WI("Documentary", "Science of things", "Piano and pizzicato strings pulse in eighths, the marimba plays a cell, the clarinets hold: curious and clear.", {
        WL("Piano", "Piano, eighths", Role::Harmony, Figure::Pulse, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Marimba", "Marimba, a cell", Role::Harmony, Figure::ArpPedal, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Clarinets", "Clarinets hold", Role::Pad, Figure::Sustain, Au, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.7f, {"Documentary", "Inspirational", "Comedy"}, 2, "", ""));
}
__attribute__((noinline)) static void written6(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Period", "Baroque allegro", "Violins in sixteenth broken chords, the violas and cellos in eighths, the basses on the beat, the harp like a harpsichord: Vivaldi-like energy.", {
        WL("Violins", "Violins, broken chords in sixteenths", Role::Harmony, Figure::Broken, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Eighths", "Violas and cellos, eighths", Role::Harmony, Figure::Pulse, q8, {Va, Vc}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Bass", "Basses on the beat", Role::Bass, Figure::Pulse, q4, {Cb}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Harp", "Harp, broken chords", Role::Harmony, Figure::Alberti, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.65f, 0.85f, {"Period", "Drama"}, 3, "", ""));
    w.push_back(WI("Period", "Classical minuet", "The strings play a stately minuet, the oboes turn, the horns hold, the basses on 1: an eighteenth-century ballroom.", {
        WL("Minuet", "Violins II and violas, a minuet", Role::Harmony, Figure::Waltz, Au, {V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Oboes", "Oboes, turning", Role::Harmony, Figure::Turns, q8, {Ob}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses on 1", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Staccato, 2, {}, 0, 0)}, 0.45f, 0.6f, {"Period", "Romance"}, 2, "", "3/4"));
    w.push_back(WI("Period", "Victorian parlour", "The piano plays an Alberti bass, the strings hold, the clarinet turns: polite company.", {
        WL("Piano", "Piano, Alberti", Role::Harmony, Figure::Alberti, q16, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Period", "Drama", "Romance"}, 2, "", ""));
    w.push_back(WI("Period", "Romantic storm", "Violins and violas surge in broken thirds, the horns swell, the cellos and basses rumble in tremolo, the timpani rolls: Tchaikovsky's weather.", {
        WL("Surge", "Violins and violas, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 4, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Rumble", "Cellos and basses, tremolo", Role::Bass, Figure::Tremolo, Au, {Vc, Cb}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Period", "Drama", "Romance"}, 5, "", ""));
    w.push_back(WI("Minimal", "Repeating light", "Piano and harp repeat a rising cell, violins II rock in eighths, cellos hold: the modern minimal bed.", {
        WL("Piano", "Piano, a rising cell", Role::Harmony, Figure::ArpPedal, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Rock", "Violins II, eighths", Role::Harmony, Figure::Ostinato, q8, {V2}, 1, 0, Art::Legato, 5, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.7f, {"Underscore", "Documentary", "Drama"}, 2, "", ""));
    w.push_back(WI("Minimal", "Glass river", "Violins and violas flow in sixteenth broken chords, the piano marks each chord, the cellos hold: hypnotic and bright.", {
        WL("Flow", "Violins and violas, broken chords", Role::Harmony, Figure::Broken, q16, {V1, V2, Va}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Piano", "Piano on the chord", Role::Harmony, Figure::Hits, Au, {Pn1}, 2, 0, Art::Auto, 1, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.8f, {"Documentary", "Inspirational", "Underscore"}, 3, "", ""));
    w.push_back(WI("Minimal", "Two pianos", "Piano and celesta interlock: one climbs, one falls, the cellos hold: two minds, one thought.", {
        WL("Up", "Piano, climbing", Role::Harmony, Figure::ArpUp, q16, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Down", "Celesta, falling", Role::Harmony, Figure::ArpDown, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos hold", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.75f, {"Underscore", "Drama", "Sci-fi"}, 2, "", ""));
    w.push_back(WI("Minimal", "Pulse of the city", "Violins tick eighths in the pedal pattern, the marimba rocks, the basses pulse in quarters: morning commute, aerial shots.", {
        WL("Tick", "Violins, pedal eighths", Role::Harmony, Figure::Ostinato, q8, {V1, V2}, 2, 0, Art::Staccato, 22, {}, 0, 0),
        WL("Marimba", "Marimba, rocking", Role::Harmony, Figure::Ostinato, q8, {}, 2, 0, Art::Auto, 5, {"marimba"}, 0, 0),
        WL("Bass", "Cellos and basses, quarters", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.5f, 0.75f, {"Documentary", "Inspirational", "Crime"}, 3, "", ""));
    w.push_back(WI("Minimal", "Breathing strings", "Violins and violas swell and fade on each chord, the cellos hold: slow breath, nothing else.", {
        WL("Breath", "Violins and violas swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.35f, {"Underscore", "Drama", "Documentary"}, 1, "", ""));
    w.push_back(WI("Minimal", "Cells in fifths", "The piano and vibraphone play broken fourths in eighths, the violas hold, the basses hold: open and modern.", {
        WL("Piano", "Piano, broken fourths", Role::Harmony, Figure::ArpFourths, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, broken fourths", Role::Harmony, Figure::ArpFourths, q16, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.65f, {"Underscore", "Documentary", "Sci-fi"}, 2, "", ""));
    w.push_back(WI("Minimal", "Ostinato prayer", "Violins II and violas repeat a slow rocking figure, the cellos sing the bass, the horns hold far away: devotion.", {
        WL("Rock", "Violins II and violas, rocking", Role::Harmony, Figure::Ostinato, q8, {V2, Va}, 1, 0, Art::Legato, 5, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Drama", "Underscore", "Period"}, 2, "", ""));
    w.push_back(WI("Minimal", "Clockwork heart", "Piano and pizzicato strings tick in sixteenths, the marimba plays a cell, the cellos pulse: mechanical yet warm.", {
        WL("Piano", "Piano, sixteenths", Role::Harmony, Figure::Ostinato, q16, {Pn1}, 2, 0, Art::Auto, 4, {}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Marimba", "Marimba, a cell", Role::Harmony, Figure::ArpPedal, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Cellos", "Cellos, eighths", Role::Bass, Figure::Pulse, q8, {Vc}, 2, 0, Art::Staccato, 0, {}, 0, 0)}, 0.5f, 0.85f, {"Documentary", "Sci-fi", "Animation"}, 3, "", ""));
    w.push_back(WI("Modern", "Drone and bloom", "A low drone in the basses, the violas and cellos swell, the violins bloom high in harmonics: modern ambient.", {
        WL("Drone", "Basses, low", Role::Bass, Figure::Sustain, Au, {Cb}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Swell", "Violas and cellos swell", Role::Pad, Figure::Swell, Au, {Va, Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bloom", "Violins, harmonics", Role::Pad, Figure::Swell, Au, {V1, V2}, 1, 1, Art::Harmonics, 0, {}, 0, 0)}, 0.25f, 0.35f, {"Underscore", "Sci-fi", "Documentary"}, 1, "", ""));
    w.push_back(WI("Modern", "Distorted pulse", "Synth slot pulses in uneven sixteenths, cellos and basses stab, the violins hold sul ponticello: modern edge.", {
        WL("Synth", "Synth slot, sixteenths", Role::Harmony, Figure::Ostinato, q16, {Fr1}, 3, 0, Art::Auto, 9, {}, 0, 0),
        WL("Stabs", "Cellos and basses", Role::Bass, Figure::Hits, q8, {Vc, Cb}, 3, 0, Art::Marcato, 13, {}, 0, 0),
        WL("Glass", "Violins, sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0)}, 0.6f, 0.75f, {"Sci-fi", "Action", "Crime"}, 3, "", ""));
    w.push_back(WI("Modern", "Floating piano", "The piano plays slow random notes of your chord, the synth slot holds a pad, the violins hold flautando: weightless.", {
        WL("Piano", "Piano, slow notes", Role::Harmony, Figure::ArpRandom, q4, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pad", "Synth slot pad", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Air", "Violins flautando", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Flautando, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Underscore", "Sci-fi", "Drama"}, 1, "", ""));
    w.push_back(WI("Modern", "Rising tension cells", "Violins repeat a rising cell in sixteenths, the violas pulse, the cellos and basses hold a pedal, the snare rolls softly: building.", {
        WL("Cell", "Violins, a rising cell", Role::Harmony, Figure::ArpUp, q16, {V1, V2}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Pulse", "Violas, eighths", Role::Harmony, Figure::Pulse, q8, {Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Pedal", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cymbal", "Suspended cymbal, soft swell", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.6f, 0.8f, {"Suspense", "Trailer", "Action"}, 3, "", ""));
    w.push_back(WI("Lead", "Lead: solo violin", "A single violin sings your tune, legato and close.", {
        WL("Tune", "Violins I, your tune", Role::Melody, Figure::Line, Au, {V1}, 2, 0, Art::Legato, 0, {}, 0, 0)}, 0.4f, 0.3f, {"Drama", "Romance", "Period"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: flute and harp", "The flute takes your tune, the harp doubles its notes: light and clear.", {
        WL("Tune", "Flute, your tune", Role::Melody, Figure::Line, Au, {Fl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp doubles", Role::Colour, Figure::Line, Au, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.35f, {"Fantasy", "Romance", "Animation"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: horns in octaves", "The horns play your tune with the cellos an octave below: noble and broad.", {
        WL("Horns", "Horns, your tune", Role::Melody, Figure::Line, Au, {Hn}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Cellos", "Cellos, an octave below", Role::Melody, Figure::Line, Au, {Vc}, 2, -1, Art::Legato, 0, {}, 0, 0)}, 0.6f, 0.4f, {"Adventure", "Drama", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Lead", "Lead: trumpet call", "The trumpets play your tune marcato: bright and heroic.", {
        WL("Tune", "Trumpets, your tune", Role::Melody, Figure::Line, Au, {Tp}, 3, 0, Art::Marcato, 0, {}, 0, 0)}, 0.7f, 0.4f, {"Superhero", "Adventure", "War"}, 4, "", ""));
    w.push_back(WI("Lead", "Lead: oboe and flute in thirds", "The oboe sings your tune, the flute plays a third above: pastoral and sweet.", {
        WL("Tune", "Oboe, your tune", Role::Melody, Figure::Line, Au, {Ob}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Above", "Flute, a third above", Role::SecondVoice, Figure::Line, Au, {Fl}, 1, 0, Art::Legato, 4, {}, 0, 0)}, 0.35f, 0.35f, {"Romance", "Period", "Documentary"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: violins and violas in octaves", "Violins play your tune, the violas an octave below: the full string melody.", {
        WL("Violins", "Violins, your tune", Role::Melody, Figure::Line, Au, {V1, V2}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Violas", "Violas, an octave below", Role::Melody, Figure::Line, Au, {Va}, 2, -1, Art::Legato, 0, {}, 0, 0)}, 0.55f, 0.4f, {"Drama", "Romance", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Lead", "Lead: celesta and glockenspiel", "Celesta plays your tune, the glockenspiel doubles it: a music box.", {
        WL("Tune", "Celesta, your tune", Role::Melody, Figure::Line, Au, {Pn2}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel doubles", Role::Colour, Figure::Line, Au, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.3f, {"Fantasy", "Holiday", "Animation"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: low brass unison", "Trombones and tuba play your tune together: menace and weight.", {
        WL("Tune", "Trombones and tuba, your tune", Role::Melody, Figure::Line, Au, {Tb, Tu}, 3, 0, Art::Marcato, 0, {}, 0, 0)}, 0.75f, 0.4f, {"Horror", "War", "Superhero"}, 4, "", ""));
}
__attribute__((noinline)) static void written7(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Lead", "Lead: clarinet and bassoon", "The clarinet sings your tune, the bassoon follows a sixth below: warm wood.", {
        WL("Tune", "Clarinet, your tune", Role::Melody, Figure::Line, Au, {Cl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Below", "Bassoon, a sixth below", Role::SecondVoice, Figure::Line, Au, {Bn}, 1, 0, Art::Legato, 3, {}, 0, 0)}, 0.35f, 0.35f, {"Comedy", "Animation", "Drama"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: piano in octaves", "The piano plays your tune in octaves: modern, direct, cinematic.", {
        WL("Tune", "Piano, your tune", Role::Melody, Figure::Line, Au, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Octave", "Piano, an octave below", Role::Melody, Figure::Line, Au, {Pn1}, 2, -1, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.35f, {"Drama", "Trailer", "Underscore"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: violins sul tasto", "The violins play your tune sul tasto, very soft: a whisper of a melody.", {
        WL("Tune", "Violins, sul tasto", Role::Melody, Figure::Line, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0)}, 0.2f, 0.3f, {"Underscore", "Suspense", "Drama"}, 1, "", ""));
    w.push_back(WI("Lead", "Lead: horn and trumpet answer", "The horn plays your tune, the trumpet answers in the gaps: a call across the valley.", {
        WL("Tune", "Horn, your tune", Role::Melody, Figure::Line, Au, {Hn}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Answer", "Trumpet answers", Role::Counter, Figure::Line, Au, {Tp}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.4f, {"Western", "Adventure", "War"}, 3, "", ""));
    w.push_back(WI("Lead", "Lead: flute and glockenspiel", "The flute plays your tune, the glockenspiel doubles it an octave up: cartoon brightness.", {
        WL("Flute", "Flute, your tune", Role::Melody, Figure::Line, Au, {Fl}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, an octave up", Role::Colour, Figure::Line, Au, {Gl}, 1, 1, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.4f, {"Animation", "Comedy", "Holiday"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: harp and celesta", "The harp plays your tune, the celesta rings it with it: soft and shimmering.", {
        WL("Tune", "Harp, your tune", Role::Melody, Figure::Line, Au, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta with it", Role::Colour, Figure::Line, Au, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.3f, {"Romance", "Fantasy", "Underscore"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: cellos in octaves", "All the cellos play your tune, the basses an octave below: dark and full.", {
        WL("Cellos", "Cellos, your tune", Role::Melody, Figure::Line, Au, {Vc}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Basses", "Basses, an octave below", Role::Melody, Figure::Line, Au, {Cb}, 2, -1, Art::Legato, 0, {}, 0, 0)}, 0.55f, 0.4f, {"Drama", "War", "Suspense"}, 3, "", ""));
    w.push_back(WI("Percussion", "Heartbeat kit", "The bass drum beats a heartbeat, a soft tom answers, the suspended cymbal swells every few bars: tension percussion.", {
        WL("Heart", "Bass drum, a heartbeat", Role::Rhythm, Figure::Hits, q8, {Bd}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Tom", "Low tom answers", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 7, {}, 0, 0),
        WL("Swell", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.4f, 0.4f, {"Suspense", "Horror", "Drama"}, 2, "", ""));
    w.push_back(WI("Percussion", "Latin pulse", "Shakers in sixteenths, the claves on the son clave, timbales on the accents, the bass drum on 1: a warm, moving groove.", {
        WL("Shakers", "Shakers, sixteenths", Role::Rhythm, Figure::Pulse, q16, {}, 2, 0, Art::Auto, 0, {"shakers"}, 0, 0),
        WL("Clave", "Claves, son clave", Role::Rhythm, Figure::Pulse, q16, {}, 2, 0, Art::Auto, 0, {"claves"}, 2, 0),
        WL("Timbales", "Timbales on the accents", Role::Rhythm, Figure::Hits, q8, {}, 2, 0, Art::Auto, 5, {"timbales"}, 0, 0),
        WL("Kick", "Bass drum on 1", Role::Rhythm, Figure::Hits, Au, {Bd}, 2, 0, Art::Auto, 1, {}, 0, 0)}, 0.6f, 0.75f, {"Comedy", "Documentary", "Crime"}, 3, "", ""));
    w.push_back(WI("Percussion", "Epic toms 6/8", "The toms roll in 6/8, the bass drum on the dotted beats, the cymbals on the bar: a ride across the hills.", {
        WL("Toms", "Toms in 6/8", Role::Rhythm, Figure::Pulse, q8, {Tm}, 3, 0, Art::Auto, 0, {}, 15, 0),
        WL("Kick", "Bass drum, 3+3", Role::Rhythm, Figure::Pulse, q8, {Bd}, 3, 0, Art::Auto, 0, {}, 15, 0),
        WL("Cymbal", "Cymbals on the bar", Role::Rhythm, Figure::Hits, Au, {Cy}, 2, 0, Art::Auto, 1, {}, 0, 0)}, 0.8f, 0.7f, {"Adventure", "Fantasy", "Action"}, 4, "", "6/8"));
    w.push_back(WI("Percussion", "Clock shop", "Woodblock and claves tick in eighths, the triangle on 1: time passing, a little whimsical.", {
        WL("Ticks", "Woodblock, eighths", Role::Rhythm, Figure::Pulse, q8, {}, 2, 0, Art::Auto, 0, {"woodblocks"}, 0, 0),
        WL("Claves", "Claves on the off-beats", Role::Rhythm, Figure::Hits, q8, {}, 1, 0, Art::Auto, 15, {"claves"}, 0, 0),
        WL("Triangle", "Triangle on 1", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"triangle"}, 0, 0)}, 0.3f, 0.5f, {"Comedy", "Mystery", "Animation"}, 2, "", ""));
    w.push_back(WI("Percussion", "Hybrid stomp", "The bass drum and toms stomp on 1 and the and of 2, the snare cracks on 3, the anvil on the bar: modern trailer groove.", {
        WL("Stomp", "Bass drum and toms", Role::Rhythm, Figure::Hits, q8, {Bd, Tm}, 4, 0, Art::Auto, 4, {}, 0, 0),
        WL("Rototoms", "Rototoms on 3", Role::Rhythm, Figure::Hits, q8, {}, 3, 0, Art::Auto, 20, {"rototoms"}, 0, 0),
        WL("Anvil", "Anvil on the bar", Role::Rhythm, Figure::Hits, Au, {}, 2, 0, Art::Auto, 1, {"anvil"}, 0, 0)}, 0.85f, 0.7f, {"Trailer", "Action", "Sci-fi"}, 5, "", ""));
    w.push_back(WI("Percussion", "Ritual drums", "Toms and rototoms in a slow tribal pattern, the bass drum on the beat, the rain stick and shakers rustle: ancient ceremony.", {
        WL("Toms", "Toms and rototoms", Role::Rhythm, Figure::Ostinato, q8, {Tm}, 3, 0, Art::Auto, 9, {"rototoms"}, 0, 0),
        WL("Kick", "Bass drum", Role::Rhythm, Figure::Pulse, q4, {Bd}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Rustle", "Rain stick and shakers", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"rainstick", "shakers"}, 0, 0)}, 0.6f, 0.6f, {"Fantasy", "Horror", "Documentary"}, 3, "", ""));
    w.push_back(WI("Percussion", "Sleigh and bells", "Sleigh bells in eighths, the triangle and glockenspiel on the bar, the snare taps lightly: holiday percussion.", {
        WL("Bells", "Sleigh bells", Role::Rhythm, Figure::Pulse, q8, {}, 2, 0, Art::Auto, 0, {"sleighbells"}, 0, 0),
        WL("Triangle", "Triangle on 1", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"triangle"}, 0, 0),
        WL("Tambourine", "Tambourine, light", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"tambourine"}, 0, 0)}, 0.5f, 0.6f, {"Holiday", "Animation"}, 2, "", ""));
    w.push_back(WI("Percussion", "War timpani", "The timpani pounds eighths on the root, the bass drum on 1, the cymbals crash every bar: big and grave.", {
        WL("Timpani", "Timpani, eighths", Role::Rhythm, Figure::Pulse, q8, {Ti}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Kick", "Bass drum on 1", Role::Rhythm, Figure::Hits, Au, {Bd}, 4, 0, Art::Auto, 1, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {"piatti"}, 0, 0)}, 0.85f, 0.6f, {"War", "Trailer", "Period"}, 4, "", ""));
    w.push_back(WI("Drama", "Theme: solo cello and strings", "A cello sings your tune, the violins and violas hold, the harp turns, the basses hold.", {
        WL("Tune", "Cello, your tune", Role::Melody, Figure::Line, Au, {Vc}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Strings", "Violins and violas hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.5f, {"Drama", "Romance", "Underscore"}, 2, "", ""));
    w.push_back(WI("Drama", "Theme: piano and strings", "The piano plays your tune, the strings swell under it, the cellos hold the bass.", {
        WL("Tune", "Piano, your tune", Role::Melody, Figure::Line, Au, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Violins and violas swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.5f, {"Drama", "Romance", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Romance", "Theme: violins and harp", "The violins sing your tune, the harp ripples up each chord, the violas and cellos hold.", {
        WL("Tune", "Violins, your tune", Role::Melody, Figure::Line, Au, {V1, V2}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hold", "Violas and cellos", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.55f, {"Romance", "Drama"}, 3, "", ""));
    w.push_back(WI("Romance", "Theme: big romantic", "Violins and cellos in octaves on your tune, the horns hold, the violas move in broken chords, the harp sweeps.", {
        WL("Tune", "Violins, your tune", Role::Melody, Figure::Line, Au, {V1, V2}, 4, 0, Art::Legato, 0, {}, 0, 0),
        WL("Octave", "Cellos, an octave below", Role::Melody, Figure::Line, Au, {Vc}, 3, -1, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas, broken chords", Role::Harmony, Figure::Broken, q8, {Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, up and down", Role::Harmony, Figure::ArpUpDown, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.75f, 0.7f, {"Romance", "Drama", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Inspirational", "Theme: horns over pulse", "The horns sing your tune, the strings pulse in eighths, the piano marks each chord, the timpani on 1.", {
        WL("Tune", "Horns, your tune", Role::Melody, Figure::Line, Au, {Hn}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Pulse", "Violins and violas, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Piano", "Piano on the chord", Role::Harmony, Figure::Hits, Au, {Pn1}, 2, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 3, 0, Art::Portato, 0, {}, 0, 0),
        WL("Timpani", "Timpani on 1", Role::Rhythm, Figure::Hits, Au, {Ti}, 2, 0, Art::Auto, 1, {}, 0, 0)}, 0.7f, 0.7f, {"Inspirational", "Adventure", "Documentary"}, 4, "", ""));
    w.push_back(WI("Adventure", "Theme: swashbuckler", "Trumpets and violins take your tune, the strings gallop, the low brass stab, the snare drives.", {
        WL("Tune", "Trumpets and violins I", Role::Melody, Figure::Line, Au, {Tp, V1}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Gallop", "Violins II and violas, a gallop", Role::Harmony, Figure::Ostinato, q16, {V2, Va}, 3, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Stabs", "Trombones", Role::Rhythm, Figure::Hits, q8, {Tb}, 3, 0, Art::Marcato, 5, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Snare", "Snare", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 2, 0, Art::Auto, 15, {}, 0, 0)}, 0.85f, 0.85f, {"Adventure", "Action", "Period"}, 5, "", ""));
    w.push_back(WI("Adventure", "Theme: jungle expedition", "The horns take your tune, marimba and pizzicato strings pulse, the toms and shakers drive.", {
        WL("Tune", "Horns, your tune", Role::Melody, Figure::Line, Au, {Hn}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Marimba", "Marimba, sixteenths", Role::Harmony, Figure::Ostinato, q16, {}, 2, 0, Art::Auto, 4, {"marimba"}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Toms", "Toms and shakers", Role::Rhythm, Figure::Ostinato, q8, {Tm}, 2, 0, Art::Auto, 5, {"shakers"}, 0, 0)}, 0.7f, 0.8f, {"Adventure", "Documentary", "Games"}, 4, "", ""));
    w.push_back(WI("Fantasy", "Theme: fairy tale", "The flute and oboe share your tune, the harp and celesta ripple, the strings hold.", {
        WL("Tune", "Flute and oboe, your tune", Role::Melody, Figure::Line, Au, {Fl, Ob}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Fantasy", "Animation", "Holiday"}, 2, "", ""));
    w.push_back(WI("Fantasy", "Theme: heroic fantasy", "Horns and trombones sing your tune, the violins run up and down the key, the low strings and timpani drive.", {
        WL("Tune", "Horns and trombones", Role::Melody, Figure::Line, Au, {Hn, Tb}, 4, 0, Art::Legato, 0, {}, 0, 0),
        WL("Run", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Violas", "Violas, eighths", Role::Harmony, Figure::Pulse, q8, {Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, q8, {Ti}, 3, 0, Art::Auto, 5, {}, 0, 0)}, 0.85f, 0.85f, {"Fantasy", "Adventure", "Games"}, 5, "", ""));
}
__attribute__((noinline)) static void written8(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Sci-fi", "Theme: space opera", "Trumpets and horns carry your tune, the strings tremble, the synth slot drones, the timpani rolls.", {
        WL("Tune", "Trumpets and horns", Role::Melody, Figure::Line, Au, {Tp, Hn}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Tremolo", "Strings tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2, Va}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Drone", "Synth slot and basses", Role::Bass, Figure::Sustain, Au, {Fr1, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0)}, 0.85f, 0.8f, {"Sci-fi", "Adventure", "Trailer"}, 5, "", ""));
    w.push_back(WI("Sci-fi", "Theme: lonely machine", "The piano plays your tune, the synth slot pulses quietly, the violins hold in harmonics.", {
        WL("Tune", "Piano, your tune", Role::Melody, Figure::Line, Au, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Synth slot, eighths", Role::Harmony, Figure::Pulse, q8, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.45f, {"Sci-fi", "Drama", "Underscore"}, 2, "", ""));
    w.push_back(WI("Comedy", "Theme: mischief", "The bassoon and clarinet play your tune staccato, the pizzicato strings bounce, the woodblock ticks.", {
        WL("Tune", "Bassoon and clarinet, staccato", Role::Melody, Figure::Line, Au, {Bn, Cl}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Bass", "Cellos and basses pizzicato", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Wood", "Woodblock", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 3, {"woodblocks"}, 0, 0)}, 0.5f, 0.65f, {"Comedy", "Animation"}, 3, "", ""));
    w.push_back(WI("Comedy", "Theme: oom-pah band", "The trumpet plays your tune, the tuba and horns oom-pah, the snare and cymbal keep the beat.", {
        WL("Tune", "Trumpet, your tune", Role::Melody, Figure::Line, Au, {Tp}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Oom-pah", "Horns, off-beats", Role::Harmony, Figure::Hits, q8, {Hn}, 2, 0, Art::Staccato, 15, {}, 0, 0),
        WL("Tuba", "Tuba on the beat", Role::Bass, Figure::March, q4, {Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drums", "Snare and cymbals", Role::Rhythm, Figure::Pulse, q4, {Sn, Cy}, 1, 0, Art::Auto, 2, {}, 0, 0)}, 0.6f, 0.65f, {"Comedy", "Holiday", "Animation"}, 3, "", ""));
    w.push_back(WI("Horror", "Theme: the curse", "The violas play your tune sul ponticello, the cellos and basses drone, the celesta turns like a broken music box.", {
        WL("Tune", "Violas, sul ponticello", Role::Melody, Figure::Line, Au, {Va}, 2, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Drone", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.45f, {"Horror", "Suspense", "Mystery"}, 2, "", ""));
    w.push_back(WI("Crime", "Theme: heist", "The muted trumpet takes your tune, the pizzicato basses walk, the vibraphone shimmers, the snare brushes.", {
        WL("Tune", "Trumpet, muted", Role::Melody, Figure::Line, Au, {Tp}, 2, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Walk", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, broken chords", Role::Harmony, Figure::Broken, q8, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Shakers", "Shakers, soft", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.5f, 0.6f, {"Crime", "Comedy", "Period"}, 3, "", ""));
    w.push_back(WI("Western", "Theme: frontier", "The horn plays your tune, the strings lope in triplets, the basses walk, the harp strums.", {
        WL("Tune", "Horn, your tune", Role::Melody, Figure::Line, Au, {Hn}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Lope", "Strings, triplets", Role::Harmony, Figure::Pulse, q8t, {V1, V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.55f, 0.6f, {"Western", "Adventure", "Drama"}, 3, "", ""));
    w.push_back(WI("War", "Theme: brothers in arms", "The trumpet sings your tune, the strings hold a slow swell, the snare plays a slow march, the timpani rolls.", {
        WL("Tune", "Trumpet, your tune", Role::Melody, Figure::Line, Au, {Tp}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va, Vc}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Snare", "Snare, slow march", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 1, 0, Art::Auto, 15, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0)}, 0.55f, 0.55f, {"War", "Drama", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Holiday", "Theme: winter wonder", "The flutes and glockenspiel play your tune, the strings pulse lightly, the sleigh bells ring, the harp ripples.", {
        WL("Tune", "Flutes, your tune", Role::Melody, Figure::Line, Au, {Fl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel doubles", Role::Colour, Figure::Line, Au, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, light eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Bells", "Sleigh bells", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"sleighbells"}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.5f, 0.65f, {"Holiday", "Fantasy", "Animation"}, 3, "", ""));
    w.push_back(WI("Games", "Theme: level one", "The clarinets and violins play your tune, the strings bounce in pizzicato eighths, the snare taps, the bassoon walks.", {
        WL("Tune", "Clarinets and violins I", Role::Melody, Figure::Line, Au, {Cl, V1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Violins II and violas pizzicato", Role::Harmony, Figure::Pulse, q8, {V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Bassoon", "Bassoon walks", Role::Bass, Figure::PizzWalk, q4, {Bn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Woodblocks", "Woodblocks tap", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0)}, 0.55f, 0.65f, {"Games", "Animation", "Comedy"}, 3, "", ""));
    w.push_back(WI("Games", "Theme: final dungeon", "The low brass play your tune, the strings hammer sixteenths, the choir-like horns hold, the toms pound.", {
        WL("Tune", "Trombones and tuba", Role::Melody, Figure::Line, Au, {Tb, Tu}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Strings", "Violins and violas, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 3, {}, 0, 0)}, 0.9f, 0.9f, {"Games", "Horror", "Fantasy"}, 5, "", ""));
    w.push_back(WI("Documentary", "Theme: nature", "The oboe sings your tune, the harp and marimba ripple, the strings hold.", {
        WL("Tune", "Oboe, your tune", Role::Melody, Figure::Line, Au, {Ob}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, broken chords", Role::Harmony, Figure::Broken, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Marimba", "Marimba", Role::Harmony, Figure::Broken, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Documentary", "Inspirational", "Underscore"}, 2, "", ""));
    w.push_back(WI("Period", "Theme: baroque concerto", "The violins play your tune, the violas and cellos run in broken chords, the harp continuo, the basses on the beat.", {
        WL("Tune", "Violins I, your tune", Role::Melody, Figure::Line, Au, {V1}, 3, 0, Art::Portato, 0, {}, 0, 0),
        WL("Run", "Violins II and violas, broken chords", Role::Harmony, Figure::Broken, q16, {V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Continuo", "Harp, Alberti", Role::Harmony, Figure::Alberti, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses on the beat", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Staccato, 0, {}, 0, 0)}, 0.6f, 0.8f, {"Period", "Drama"}, 3, "", ""));
    w.push_back(WI("Period", "Theme: classical serenade", "The flute and violins share your tune, the violas play an Alberti accompaniment, the cellos and basses pluck.", {
        WL("Tune", "Flute and violins I", Role::Melody, Figure::Line, Au, {Fl, V1}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Alberti", "Violas, Alberti", Role::Harmony, Figure::Alberti, q16, {V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses pizzicato", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.45f, 0.6f, {"Period", "Romance"}, 2, "", ""));
    w.push_back(WI("Superhero", "Theme: the rise", "The cellos and horns sing your tune, the violins drive in sixteenths, the trumpets hold, the toms and timpani build.", {
        WL("Tune", "Cellos and horns", Role::Melody, Figure::Line, Au, {Vc, Hn}, 4, 0, Art::Legato, 0, {}, 0, 0),
        WL("Drive", "Violins, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2}, 3, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Trumpets", "Trumpets hold", Role::Pad, Figure::Sustain, Au, {Tp}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses and tuba", Role::Bass, Figure::Pulse, q8, {Cb, Tu}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Drums", "Toms and timpani", Role::Rhythm, Figure::Hits, q8, {Tm, Ti}, 4, 0, Art::Auto, 5, {}, 0, 0)}, 0.9f, 0.9f, {"Superhero", "Trailer", "Inspirational"}, 5, "", ""));
    w.push_back(WI("Suspense", "Theme: conspiracy", "The clarinets play your tune low, the strings tick in sixteenths, the piano hits low notes, the basses pulse.", {
        WL("Tune", "Clarinets, low", Role::Melody, Figure::Line, Au, {Cl}, 2, -1, Art::Legato, 0, {}, 0, 0),
        WL("Tick", "Violins, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Piano", "Piano, low hits", Role::Harmony, Figure::Hits, Au, {Pn1}, 2, -1, Art::Auto, 8, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Staccato, 0, {}, 0, 0)}, 0.5f, 0.7f, {"Suspense", "Crime", "Mystery"}, 3, "", ""));
    w.push_back(WI("Underscore", "Theme: under the voice", "The violas play your tune softly, the cellos hold, nothing else: a melody that never gets in the way.", {
        WL("Tune", "Violas, soft", Role::Melody, Figure::Line, Au, {Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Cellos", "Cellos hold", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.3f, {"Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("Animation", "Theme: the little hero", "The piccolo-high flute plays your tune, the xylophone and pizzicato bounce, the bassoon and tuba oom-pah.", {
        WL("Tune", "Flute, high", Role::Melody, Figure::Line, Au, {Fl}, 2, 1, Art::Staccato, 0, {}, 0, 0),
        WL("Xylo", "Xylophone, broken chords", Role::Harmony, Figure::Broken, q8, {}, 2, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Bass", "Bassoon and tuba", Role::Bass, Figure::March, q4, {Bn, Tu}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.7f, {"Animation", "Comedy", "Adventure"}, 3, "", ""));
    w.push_back(WI("Action", "Driving 5/4", "Strings drive in 3+2, the horns stab on the groups, the basses and toms lock in: restless energy.", {
        WL("Drive", "Violins and violas, 3+2", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 25, 0),
        WL("Horns", "Horns on the groups", Role::Rhythm, Figure::Hits, q8, {Hn}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses, 3+2", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 25, 0),
        WL("Toms", "Toms, 3+2", Role::Rhythm, Figure::Pulse, q8, {Tm}, 2, 0, Art::Auto, 0, {}, 25, 0)}, 0.8f, 0.85f, {"Action", "Games", "Sci-fi"}, 4, "", "5/4"));
    w.push_back(WI("Fantasy", "Dance of the tribe 9/8", "Strings and woodwinds dance in 2+2+2+3, the toms and tambourine mark it, the horns hold: an old ritual.", {
        WL("Dance", "Violins and flutes, 2+2+2+3", Role::Harmony, Figure::Pulse, q8, {V1, V2, Fl}, 3, 0, Art::Staccato, 0, {}, 20, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 20, 0),
        WL("Drums", "Toms and tambourine", Role::Rhythm, Figure::Pulse, q8, {Tm}, 2, 0, Art::Auto, 0, {"tambourine"}, 20, 0)}, 0.7f, 0.8f, {"Fantasy", "Games", "Documentary"}, 4, "", "9/8"));
    w.push_back(WI("Romance", "Bossa evening", "Strings pulse on the bossa nova clave, the vibraphone holds, the basses on the beat, the shakers whisper: warm night air.", {
        WL("Clave", "Violins and violas, bossa clave", Role::Harmony, Figure::Pulse, q16, {V2, Va}, 2, 0, Art::Pizzicato, 0, {}, 3, 0),
        WL("Vibes", "Vibraphone holds", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Shakers", "Shakers", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.4f, 0.6f, {"Romance", "Comedy", "Crime"}, 2, "", ""));
    w.push_back(WI("Action", "Desert raid", "The strings play the maqsum, the toms and frame drums answer, the horns hold a dark chord: heat and danger.", {
        WL("Maqsum", "Violas and cellos, maqsum", Role::Harmony, Figure::Pulse, q16, {Va, Vc}, 3, 0, Art::Spiccato, 0, {}, 4, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses, maqsum", Role::Bass, Figure::Pulse, q16, {Cb}, 3, 0, Art::Spiccato, 0, {}, 4, 0),
        WL("Drums", "Toms", Role::Rhythm, Figure::Pulse, q16, {Tm}, 3, 0, Art::Auto, 0, {}, 4, 0)}, 0.75f, 0.8f, {"Action", "Adventure", "War"}, 4, "", ""));
    w.push_back(WI("Comedy", "Tarantella chase", "Strings race in a tarantella, the clarinets chatter, the tambourine shakes, the basses bounce: Italian chaos.", {
        WL("Tarantella", "Violins and violas, tarantella", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 18, 0),
        WL("Clarinets", "Clarinets, turning", Role::Harmony, Figure::Turns, q16, {Cl}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Pizzicato, 0, {}, 18, 0),
        WL("Tambourine", "Tambourine", Role::Rhythm, Figure::Pulse, q8, {}, 2, 0, Art::Auto, 0, {"tambourine"}, 18, 0)}, 0.75f, 0.85f, {"Comedy", "Animation", "Period"}, 4, "", "6/8"));
    w.push_back(WI("Mystery", "Seven steps 7/4", "The pizzicato basses walk in 4+3, the clarinets turn, the violins hold sul tasto: something just a little off.", {
        WL("Walk", "Basses, 4+3", Role::Bass, Figure::Pulse, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 31, 0),
        WL("Clarinets", "Clarinets, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Mystery", "Suspense", "Crime"}, 2, "", "7/4"));
}
__attribute__((noinline)) static void written9(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Underscore", "Quiet resolve", "Violins II and violas pulse in soft quarters, the cellos hold, the horn holds far away: calm determination.", {
        WL("Pulse", "Violins II and violas, soft quarters", Role::Harmony, Figure::Pulse, q4, {V2, Va}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.45f, {"Underscore", "Drama", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Underscore", "Evening light", "The harp turns slowly, the violas hold, the flute sighs once in a while: the day ending well.", {
        WL("Harp", "Harp, slow turns", Role::Harmony, Figure::Turns, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flute", "Flute, sighs", Role::Harmony, Figure::Sighs, q2, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Underscore", "Romance", "Documentary"}, 1, "", ""));
    w.push_back(WI("Underscore", "Lost in the crowd", "The piano plays a slow falling cell, the synth slot holds, the cellos pulse in quarters: alone among many.", {
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pad", "Synth slot holds", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos, quarters", Role::Bass, Figure::Pulse, q4, {Vc}, 1, 0, Art::Portato, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Underscore", "Drama", "Sci-fi"}, 2, "", ""));
    w.push_back(WI("Underscore", "Hospital corridor", "Violins hold a high note in harmonics, the piano marks single notes, the basses hold: waiting for news.", {
        WL("High", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::Harmonics, 0, {}, 0, 0),
        WL("Piano", "Piano, single notes", Role::Harmony, Figure::Hits, Au, {Pn1}, 1, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.15f, 0.3f, {"Underscore", "Drama", "Suspense"}, 1, "", ""));
    w.push_back(WI("Underscore", "Light comedy bed", "Pizzicato violins and violas pluck soft broken chords, the clarinet holds, the basses pluck: a smile under the dialogue.", {
        WL("Pizz", "Violins and violas, pizzicato broken chords", Role::Harmony, Figure::Broken, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet holds", Role::Pad, Figure::Sustain, Au, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Underscore", "Comedy", "Romance"}, 2, "", ""));
    w.push_back(WI("Action", "Collapse", "Violins and violas fall in thirds in sixteenths, the trombones swell, the cellos and basses hammer eighths, the toms crash in: the building is coming down.", {
        WL("Fall", "Violins and violas, falling thirds", Role::Harmony, Figure::Cascade, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 4, 0, Art::Auto, 13, {}, 0, 0)}, 0.9f, 0.9f, {"Action", "Trailer", "Horror"}, 5, "", ""));
    w.push_back(WI("Action", "Martial arts", "Strings stab on the accents, the toms and woodblocks rattle in sixteenths, the cellos and basses pulse: fast hands.", {
        WL("Stabs", "Violins and violas, accents", Role::Rhythm, Figure::Hits, q8, {V1, V2, Va}, 3, 0, Art::Marcato, 18, {}, 0, 0),
        WL("Toms", "Toms and woodblocks", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 9, {"woodblocks"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Action", "Games", "Adventure"}, 5, "", ""));
    w.push_back(WI("Action", "Escape the city", "The synth slot and violins drive sixteenths, the horns hold, the cellos and basses pound, the snare rolls into each bar: run.", {
        WL("Drive", "Synth slot and violins, sixteenths", Role::Harmony, Figure::Ostinato, q16, {Fr1, V1, V2}, 3, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0)}, 0.85f, 0.9f, {"Action", "Sci-fi", "Crime"}, 5, "", ""));
    w.push_back(WI("Action", "Siege", "Low strings and timpani pound quarters, horns and trombones stab, violins hold a tremolo: walls under attack.", {
        WL("Pound", "Cellos and basses, quarters", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Brass", "Horns and trombones stab", Role::Rhythm, Figure::Hits, q8, {Hn, Tb}, 4, 0, Art::Marcato, 5, {}, 0, 0),
        WL("Tremolo", "Violins tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Timpani", "Timpani, quarters", Role::Rhythm, Figure::Pulse, q4, {Ti}, 4, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.75f, {"Action", "War", "Fantasy"}, 5, "", ""));
    w.push_back(WI("Action", "Free fall", "Violins race down the scale and back, the violas tremble, the low brass swell, a whoosh of cymbal: the long drop.", {
        WL("Race", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Tremble", "Violas tremolo", Role::Pad, Figure::Tremolo, Au, {Va}, 2, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Brass", "Trombones swell", Role::Pad, Figure::Swell, Au, {Tb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cymbal", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.8f, 0.8f, {"Action", "Adventure", "Superhero"}, 4, "", ""));
    w.push_back(WI("Horror", "Breathing walls", "Violas and cellos swell and fade, the basses drone, the violins hold sul ponticello: the house is alive.", {
        WL("Breath", "Violas and cellos swell", Role::Pad, Figure::Swell, Au, {Va, Vc}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drone", "Basses, low", Role::Bass, Figure::Sustain, Au, {Cb}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0)}, 0.3f, 0.4f, {"Horror", "Suspense"}, 2, "", ""));
    w.push_back(WI("Horror", "Children's rhyme", "The celesta plays a sweet cell, the violins hold a thin wrong note, the basses pluck: innocence that frightens.", {
        WL("Celesta", "Celesta, a cell", Role::Harmony, Figure::ArpPedal, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Thin", "Violins sul ponticello", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::SulPont, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Horror", "Mystery"}, 1, "", ""));
    w.push_back(WI("Horror", "Chase in the woods", "The strings hammer pedal sixteenths, the low brass swell, the bass drum and toms pound, the violins shriek high: run.", {
        WL("Hammer", "Violas and cellos, pedal sixteenths", Role::Harmony, Figure::Ostinato, q16, {Va, Vc}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Shriek", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 3, 1, Art::Tremolo, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drums", "Bass drum and toms", Role::Rhythm, Figure::Hits, q8, {Bd, Tm}, 4, 0, Art::Auto, 13, {}, 0, 0)}, 0.9f, 0.9f, {"Horror", "Action"}, 5, "", ""));
    w.push_back(WI("Sci-fi", "Orbit", "The harp and synth slot circle up and down the scale, the violins hold, the basses hold low: floating above the planet.", {
        WL("Orbit", "Harp and synth slot, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Hp, Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Basses, low", Role::Bass, Figure::Sustain, Au, {Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Sci-fi", "Documentary", "Underscore"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Laboratory", "Pizzicato and col legno strings tick, the vibraphone plays falling thirds, the bass clarinet holds: experiments in progress.", {
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, falling thirds", Role::Harmony, Figure::Cascade, q8, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Pizz", "Violas pizzicato", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Low", "Bass clarinet holds", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"bassclarinet"}, 0, 0)}, 0.4f, 0.65f, {"Sci-fi", "Mystery", "Comedy"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Mech assault", "Synth slot and cellos pound pedal sixteenths, the brass stab, the anvil and toms hit: machines at war.", {
        WL("Pound", "Synth slot and cellos", Role::Harmony, Figure::Ostinato, q16, {Fr1, Vc}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Brass", "Horns, trombones", Role::Rhythm, Figure::Hits, q8, {Hn, Tb}, 4, 0, Art::Marcato, 13, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Metal", "Anvil and toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 5, {"anvil"}, 0, 0)}, 0.92f, 0.9f, {"Sci-fi", "Action", "Games"}, 5, "", ""));
    w.push_back(WI("Fantasy", "Enchanted lake", "The harp waves slowly, the flutes hold, the violins sigh in harmonics, the cellos hold: still water, moonlight.", {
        WL("Harp", "Harp, a slow wave", Role::Harmony, Figure::ScaleWave, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes hold", Role::Pad, Figure::Sustain, Au, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Sighs", "Violins, harmonics", Role::Harmony, Figure::Sighs, q4, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.5f, {"Fantasy", "Romance", "Underscore"}, 1, "", ""));
    w.push_back(WI("Fantasy", "Goblin market", "Bassoons and pizzicato cellos bounce in a crooked dance, the xylophone chatters, the tambourine shakes: mischief in the dark.", {
        WL("Bounce", "Bassoons and cellos", Role::Bass, Figure::Pulse, q8, {Bn, Vc}, 2, 0, Art::Staccato, 6, {}, 0, 0),
        WL("Xylo", "Xylophone, turning", Role::Harmony, Figure::Turns, q16, {}, 2, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 2, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Tambourine", "Tambourine", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"tambourine"}, 0, 0)}, 0.55f, 0.75f, {"Fantasy", "Comedy", "Animation"}, 3, "", ""));
    w.push_back(WI("Fantasy", "Ancient ruins", "The horns hold a distant chord, the violas and cellos turn slowly through the key, the harp sighs, the tam-tam swells: a lost civilisation.", {
        WL("Horns", "Horns hold, distant", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Turns", "Violas and cellos, slow turns", Role::Harmony, Figure::Turns, q4, {Va, Vc}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, sighs", Role::Harmony, Figure::Sighs, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tam-tam", "Tam-tam", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"tamtam"}, 0, 0)}, 0.35f, 0.5f, {"Fantasy", "Documentary", "Adventure"}, 2, "", ""));
    w.push_back(WI("Drama", "Second chance", "The piano plays broken chords, the violins hold and swell, the horn holds warmly: maybe this time.", {
        WL("Piano", "Piano, broken chords", Role::Harmony, Figure::Broken, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins swell", Role::Pad, Figure::Swell, Au, {V1, V2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.55f, {"Drama", "Romance", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Drama", "Storm inside", "The violas and cellos rock in agitated sixteenths, the violins hold a high tremolo, the basses pulse: inner turmoil.", {
        WL("Rock", "Violas and cellos, sixteenths", Role::Harmony, Figure::Ostinato, q16, {Va, Vc}, 3, 0, Art::Legato, 6, {}, 0, 0),
        WL("High", "Violins, tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 2, 1, Art::Tremolo, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.65f, 0.8f, {"Drama", "Suspense"}, 3, "", ""));
    w.push_back(WI("Drama", "Letter from home", "The clarinet turns softly, the harp ripples, the strings hold muted: reading words from far away.", {
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, ripples up", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Drama", "Romance", "War"}, 1, "", ""));
    w.push_back(WI("Comedy", "Slapstick", "Strings and xylophone run up the scale in sixteenths, the tuba stomps on the beat, the bassoon squeaks, the snare hits: a pie in the face.", {
        WL("Run", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Xylo", "Xylophone, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {}, 2, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Tuba", "Tuba stomps", Role::Bass, Figure::Pulse, q4, {Tu}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Bassoon", "Bassoon, short notes", Role::Harmony, Figure::Hits, q8, {Bn}, 2, 0, Art::Staccato, 14, {}, 0, 0),
        WL("Woodblock", "Woodblock hits", Role::Rhythm, Figure::Hits, q8, {}, 2, 0, Art::Auto, 9, {"woodblocks"}, 0, 0)}, 0.7f, 0.8f, {"Comedy", "Animation"}, 4, "", ""));
    w.push_back(WI("Comedy", "Tiptoe waltz", "Pizzicato strings tiptoe in a waltz, the clarinet turns, the triangle rings on 1: an elegant blunder.", {
        WL("Waltz", "Strings pizzicato, waltz", Role::Harmony, Figure::Waltz, Au, {V1, V2, Va}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Bass", "Basses pizzicato", Role::Bass, Figure::Pulse, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Triangle", "Triangle on 1", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"triangle"}, 0, 0)}, 0.4f, 0.55f, {"Comedy", "Animation", "Period"}, 2, "", "3/4"));
}
__attribute__((noinline)) static void written10(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Comedy", "Oops", "The bassoon and tuba hold a low note, the violins slide in harmonics, the woodblock knocks once: something went wrong.", {
        WL("Low", "Bassoon and tuba hold", Role::Bass, Figure::Sustain, Au, {Bn, Tu}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Slide", "Violins, harmonics", Role::Harmony, Figure::Sighs, q2, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Knock", "Woodblock", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"woodblocks"}, 0, 0)}, 0.2f, 0.3f, {"Comedy", "Animation"}, 1, "", ""));
    w.push_back(WI("Documentary", "Cities from above", "The violins and violas pulse in sixteenths, the piano rings broken chords, the horns hold, the basses pulse: modern life in time-lapse.", {
        WL("Pulse", "Violins and violas, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Piano", "Piano, broken chords", Role::Harmony, Figure::Broken, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Staccato, 0, {}, 0, 0)}, 0.6f, 0.8f, {"Documentary", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Documentary", "Desert crossing", "The cellos turn slowly through the key, the oboe sighs, the frame-like toms beat softly, the shakers rustle: heat and distance.", {
        WL("Turns", "Cellos, slow turns", Role::Harmony, Figure::Turns, q8, {Vc}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Oboe", "Oboe, sighs", Role::Harmony, Figure::Sighs, q4, {Ob}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, soft", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 4, {}, 0, 0),
        WL("Shakers", "Shakers", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Documentary", "Adventure", "Western"}, 2, "", ""));
    w.push_back(WI("Documentary", "Arctic", "The violins hold in harmonics, the celesta and harp fall slowly, the basses hold very low: ice and silence.", {
        WL("Ice", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Harmonics, 0, {}, 0, 0),
        WL("Celesta", "Celesta, falling thirds", Role::Harmony, Figure::Cascade, q4, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Basses, low", Role::Bass, Figure::Sustain, Au, {Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Documentary", "Underscore", "Sci-fi"}, 1, "", ""));
    w.push_back(WI("Games", "Treasure found", "The glockenspiel and harp run up the scale, the strings hold bright, the horns swell: a chest opens.", {
        WL("Glock", "Glockenspiel, up the scale", Role::Harmony, Figure::ScaleWave, q16, {Gl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.6f, {"Games", "Adventure", "Animation"}, 3, "", ""));
    w.push_back(WI("Games", "Crafting menu", "Marimba and pizzicato violins play a relaxed cell, the clarinet holds, the basses pluck: take your time.", {
        WL("Marimba", "Marimba, a cell", Role::Harmony, Figure::ArpPedal, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Broken, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet holds", Role::Pad, Figure::Sustain, Au, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.3f, 0.6f, {"Games", "Underscore", "Animation"}, 2, "", ""));
    w.push_back(WI("Games", "Racing", "Synth slot and violins race in sixteenths, the cellos and basses pump, the snare and bass drum drive fours: full throttle.", {
        WL("Race", "Synth slot and violins", Role::Harmony, Figure::Ostinato, q16, {Fr1, V1, V2}, 3, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Pump", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Kick", "Bass drum, fours", Role::Rhythm, Figure::Pulse, q4, {Bd}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms on 2 and 4", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 2, {}, 0, 0)}, 0.9f, 0.9f, {"Games", "Action", "Sci-fi"}, 5, "", ""));
    w.push_back(WI("Moving", "Sunrise over the sea", "Violins wave slowly up and down the key, the harp turns, horns hold, cellos and basses hold: the first light on the water.", {
        WL("Wave", "Violins, a slow scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Documentary", "Inspirational", "Underscore"}, 2, "", ""));
    w.push_back(WI("Moving", "Sighing strings", "Violins I and II sigh in turn, the violas hold, the cellos sing the bass: an elegy from one chord.", {
        WL("First", "Violins I, sighs", Role::Harmony, Figure::Sighs, q4, {V1}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Second", "Violins II, sighs an octave down", Role::Harmony, Figure::Sighs, q2, {V2}, 1, -1, Art::Legato, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Drama", "War", "Underscore"}, 2, "", ""));
    w.push_back(WI("Moving", "Cascading harps", "The harp and piano fall in thirds in sixteenths, the violins hold high, the cellos hold: a waterfall of light.", {
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.75f, {"Fantasy", "Romance", "Documentary"}, 3, "", ""));
    w.push_back(WI("Moving", "Winds of change", "Flutes and clarinets wave up and down the key in sixteenths, the strings hold, the horns swell: something new arrives.", {
        WL("Winds", "Flutes and clarinets, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Fl, Cl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.75f, {"Fantasy", "Inspirational", "Animation"}, 3, "", ""));
    w.push_back(WI("Moving", "Brass chorale in motion", "Horns and trombones sigh in slow suspensions, the tuba holds the root, the violins turn high: noble and warm.", {
        WL("Brass", "Horns and trombones, suspensions", Role::Harmony, Figure::Sighs, q2, {Hn, Tb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tuba", "Tuba holds", Role::Bass, Figure::Sustain, Au, {Tu, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins, turning high", Role::Harmony, Figure::Turns, q8, {V1, V2}, 1, 1, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.55f, {"Drama", "Period", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Moving", "Thinking machine", "The synth slot turns in sixteenths, the piano falls in thirds, the violas pulse: an algorithm at work.", {
        WL("Synth", "Synth slot, turns", Role::Harmony, Figure::Turns, q16, {Fr1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Violas, eighths", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.8f, {"Sci-fi", "Documentary", "Games"}, 3, "", ""));
    w.push_back(WI("Moving", "Battle hymn in motion", "The strings run the scale in sixteenths, the trumpets and horns sigh in big suspensions, the timpani and toms drive: glory.", {
        WL("Run", "Violins and violas, the scale in sixteenths", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Trumpets and horns, suspensions", Role::Harmony, Figure::Sighs, q2, {Tp, Hn}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Low", "Trombones, tuba, cellos, basses", Role::Bass, Figure::Pulse, q8, {Tb, Tu, Vc, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Drums", "Timpani and toms", Role::Rhythm, Figure::Hits, q8, {Ti, Tm}, 4, 0, Art::Auto, 5, {}, 0, 0)}, 0.92f, 0.9f, {"War", "Trailer", "Adventure"}, 5, "", ""));
    w.push_back(WI("Moving", "Little creatures", "Pizzicato violins turn, the flutes fall in thirds staccato, the marimba waves, the bassoon plucks: busy tiny life.", {
        WL("Pizz", "Violins pizzicato, turns", Role::Harmony, Figure::Turns, q16, {V1, V2}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Flutes", "Flutes, falling thirds", Role::Harmony, Figure::Cascade, q8, {Fl}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Marimba", "Marimba, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Bassoon", "Bassoon, short notes", Role::Bass, Figure::Pulse, q4, {Bn}, 1, 0, Art::Staccato, 0, {}, 0, 0)}, 0.45f, 0.75f, {"Animation", "Documentary", "Comedy"}, 2, "", ""));
    w.push_back(WI("Moving", "Haunted turns", "Violas and cellos turn in tremolo, the violins sigh in harmonics, the basses hold low, the gong swells: a spiral into fear.", {
        WL("Turns", "Violas and cellos, tremolo turns", Role::Harmony, Figure::Turns, q8, {Va, Vc}, 2, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Sighs", "Violins, harmonics", Role::Harmony, Figure::Sighs, q4, {V1, V2}, 1, 1, Art::Harmonics, 0, {}, 0, 0),
        WL("Low", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Gong", "Gong", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"gong"}, 0, 0)}, 0.45f, 0.55f, {"Horror", "Suspense", "Fantasy"}, 2, "", ""));
    w.push_back(WI("Moving", "Dawn chorus", "Flutes, oboe and clarinet each move differently through the key (wave, turns, sighs), the strings hold: birds waking.", {
        WL("Flute", "Flute, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Oboe", "Oboe, turning", Role::Harmony, Figure::Turns, q8, {Ob}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.7f, {"Documentary", "Fantasy", "Period"}, 2, "", ""));
    w.push_back(WI("Suspense", "Paper trail", "Pizzicato violas and cellos tick in eighths, the piano drops single low notes, the clarinets hold: following the money.", {
        WL("Tick", "Violas and cellos, pizzicato eighths", Role::Harmony, Figure::Pulse, q8, {Va, Vc}, 1, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Piano", "Piano, low notes", Role::Harmony, Figure::Hits, Au, {Pn1}, 1, -1, Art::Auto, 6, {}, 0, 0),
        WL("Clarinets", "Clarinets hold", Role::Pad, Figure::Sustain, Au, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Suspense", "Crime", "Mystery"}, 2, "", ""));
    w.push_back(WI("Suspense", "Double agent", "Violins tick col legno in sixteenths, the bass clarinet holds low, the vibraphone hits off-beats: two faces.", {
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Low", "Bass clarinet", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"bassclarinet"}, 0, 0),
        WL("Vibes", "Vibraphone, off-beats", Role::Harmony, Figure::Hits, q8, {}, 1, 0, Art::Auto, 15, {"vibraphone"}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Suspense", "Crime", "Period"}, 2, "", ""));
    w.push_back(WI("Suspense", "Trapped", "Cellos and basses pulse in uneven eighths, the violins hold a cluster-like high note, the horns swell with stopped tone: no way out.", {
        WL("Pulse", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 6, {}, 0, 0),
        WL("High", "Violins, high", Role::Pad, Figure::Sustain, Au, {V1, V2}, 2, 1, Art::SulPont, 0, {}, 0, 0),
        WL("Horns", "Horns, stopped", Role::Pad, Figure::Swell, Au, {Hn}, 2, 0, Art::Sordino, 0, {}, 0, 0)}, 0.55f, 0.6f, {"Suspense", "Horror", "Action"}, 3, "", ""));
    w.push_back(WI("Suspense", "Dead drop", "The piano and harp play slow falling thirds, the strings hold muted, a soft tom beats once a bar: a quiet exchange.", {
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Tom", "Low tom on 1", Role::Rhythm, Figure::Hits, Au, {Tm}, 1, 0, Art::Auto, 1, {}, 0, 0)}, 0.3f, 0.45f, {"Suspense", "Crime", "Underscore"}, 2, "", ""));
    w.push_back(WI("Action", "Train fight", "Strings hammer sixteenths in a gallop, the horns and trombones stab, the snare drives, the timpani pound: on the roof of a speeding train.", {
        WL("Gallop", "Violins and violas", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Stabs", "Horns and trombones", Role::Rhythm, Figure::Hits, q8, {Hn, Tb}, 4, 0, Art::Marcato, 5, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Snare", "Snare", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 3, 0, Art::Auto, 15, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, q8, {Ti}, 3, 0, Art::Auto, 2, {}, 0, 0)}, 0.9f, 0.9f, {"Action", "Western", "Adventure"}, 5, "", ""));
    w.push_back(WI("Action", "Underwater pursuit", "Cellos and basses pulse low and muffled, the harp and celesta wave through the key, the violins hold sul tasto: chased in the deep.", {
        WL("Pulse", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Waves", "Harp and celesta, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Hp, Pn2}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0)}, 0.6f, 0.7f, {"Action", "Adventure", "Suspense"}, 3, "", ""));
    w.push_back(WI("Action", "Ambush", "Silence, then everything: the strings stab, the brass swell, the toms and bass drum hit, the violins tremble: they were waiting.", {
        WL("Stabs", "Strings stab", Role::Rhythm, Figure::Hits, q8, {V1, V2, Va, Vc}, 4, 0, Art::Marcato, 8, {}, 0, 0),
        WL("Brass", "Horns and trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tremble", "Violins tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Drums", "Bass drum and toms", Role::Rhythm, Figure::Hits, q8, {Bd, Tm}, 4, 0, Art::Auto, 8, {}, 0, 0)}, 0.85f, 0.75f, {"Action", "War", "Horror"}, 5, "", ""));
}
__attribute__((noinline)) static void written11(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Action", "Motorcycle", "Synth slot and cellos drive pedal sixteenths, the violins stab off-beats, the bass drum on every beat: engine roaring.", {
        WL("Drive", "Synth slot and cellos", Role::Harmony, Figure::Ostinato, q16, {Fr1, Vc}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Stabs", "Violins, off-beats", Role::Rhythm, Figure::Hits, q8, {V1, V2}, 3, 0, Art::Marcato, 15, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Kick", "Bass drum", Role::Rhythm, Figure::Pulse, q4, {Bd}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.9f, {"Action", "Crime", "Sci-fi"}, 5, "", ""));
    w.push_back(WI("Action", "Ninja rooftops", "Pizzicato strings and woodblocks tick in sixteenths, the shakuhachi-like flute sighs, the toms pounce: silent and quick.", {
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q16, {V1, V2, Va}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Wood", "Woodblocks", Role::Rhythm, Figure::Pulse, q16, {}, 2, 0, Art::Auto, 0, {"woodblocks"}, 0, 0),
        WL("Flute", "Flute, sighs", Role::Harmony, Figure::Sighs, q4, {Fl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 18, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.7f, 0.8f, {"Action", "Games", "Adventure"}, 4, "", ""));
    w.push_back(WI("Trailer", "Hybrid braams", "Trombones, tuba and synth slot swell a huge low chord on each bar, the strings pulse, the anvil and bass drum hit: modern blockbuster.", {
        WL("Braam", "Trombones, tuba and synth slot", Role::Pad, Figure::Swell, Au, {Tb, Tu, Fr1}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hit", "Bass drum and anvil", Role::Rhythm, Figure::Hits, Au, {Bd}, 4, 0, Art::Auto, 1, {"anvil"}, 0, 0)}, 0.95f, 0.75f, {"Trailer", "Sci-fi", "Action"}, 5, "", ""));
    w.push_back(WI("Trailer", "Third act", "Violins climb in broken thirds, the horns sigh in big suspensions, the low strings and timpani pound eighths: everything is at stake.", {
        WL("Climb", "Violins, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns, suspensions", Role::Harmony, Figure::Sighs, q2, {Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Cellos, basses, trombones", Role::Bass, Figure::Pulse, q8, {Vc, Cb, Tb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Pulse, q8, {Ti}, 4, 0, Art::Auto, 0, {}, 0, 0)}, 0.95f, 0.95f, {"Trailer", "Superhero", "War"}, 5, "", ""));
    w.push_back(WI("Trailer", "Fragile opening", "Piano plays a slow cell, the violins hold in harmonics, the low strings hold a pedal: the quiet first shot.", {
        WL("Piano", "Piano, a slow cell", Role::Harmony, Figure::ArpPedal, q4, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Harmonics, 0, {}, 0, 0),
        WL("Pedal", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.35f, {"Trailer", "Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Trailer", "Rise and hit", "Strings tremolo swell, the snare rolls, the low brass swell, the bass drum and cymbal hit on the bar: the cut to black.", {
        WL("Tremolo", "Strings tremolo swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Snare", "Snare roll", Role::Rhythm, Figure::Tremolo, Au, {Sn}, 3, 0, Art::Roll, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hit", "Bass drum and cymbal on 1", Role::Rhythm, Figure::Hits, Au, {Bd, Cy}, 4, 0, Art::Auto, 1, {}, 0, 0)}, 0.85f, 0.6f, {"Trailer", "Action", "Horror"}, 5, "", ""));
    w.push_back(WI("Sci-fi", "Wormhole", "Violins and violas spin in sixteenth-triplet turns, the synth slot swells, the basses drone, the sizzle cymbal grows: falling through.", {
        WL("Spin", "Violins and violas, turns", Role::Harmony, Figure::Turns, q16t, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Synth", "Synth slot swells", Role::Pad, Figure::Swell, Au, {Fr1}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drone", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 3, -1, Art::Auto, 0, {}, 0, 0),
        WL("Sizzle", "Sizzle cymbal", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"sizzle"}, 0, 0)}, 0.65f, 0.8f, {"Sci-fi", "Fantasy", "Trailer"}, 4, "", ""));
    w.push_back(WI("Sci-fi", "Colony", "Horns hold far away, the strings pulse slowly, the piano rings broken fourths: building a home on a new world.", {
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, quarters", Role::Harmony, Figure::Pulse, q4, {V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Piano", "Piano, broken fourths", Role::Harmony, Figure::ArpFourths, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.6f, {"Sci-fi", "Drama", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Horror", "The thing in the water", "Cellos and basses slide in slow sighs, the violins tremble sul ponticello, the timpani rolls softly: it's beneath you.", {
        WL("Slide", "Cellos and basses, sighs", Role::Harmony, Figure::Sighs, q2, {Vc, Cb}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Tremble", "Violins sul ponticello", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0)}, 0.45f, 0.5f, {"Horror", "Suspense", "Adventure"}, 2, "", ""));
    w.push_back(WI("Horror", "Nursery", "The celesta and glockenspiel turn sweetly, the violas hold a slightly wrong note, the basses hold: a room that is too quiet.", {
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, sighs", Role::Harmony, Figure::Sighs, q4, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas sul ponticello", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Horror", "Mystery", "Underscore"}, 1, "", ""));
    w.push_back(WI("Horror", "Feeding frenzy", "Strings hammer pedal sixteenths in tremolo, the low brass blast, the bass drum hits, the violins shriek: carnage.", {
        WL("Hammer", "Violas and cellos", Role::Harmony, Figure::Ostinato, q16, {Va, Vc}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Shriek", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 4, 1, Art::Tremolo, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba", Role::Rhythm, Figure::Hits, q8, {Tb, Tu}, 4, 0, Art::Marcato, 13, {}, 0, 0),
        WL("Drums", "Bass drum and toms", Role::Rhythm, Figure::Hits, q8, {Bd, Tm}, 4, 0, Art::Auto, 13, {}, 0, 0)}, 0.95f, 0.95f, {"Horror", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("Crime", "Cold case", "The piano plays slow broken chords, the violas hold, the bass clarinet sighs, the brushes tick: an old file reopened.", {
        WL("Piano", "Piano, broken chords", Role::Harmony, Figure::Broken, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass clarinet", "Bass clarinet", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"bassclarinet"}, 0, 0),
        WL("Brushes", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0)}, 0.3f, 0.5f, {"Crime", "Mystery", "Drama"}, 2, "", ""));
    w.push_back(WI("Crime", "Undercover", "Low strings pulse in a syncopated pattern, the clarinets hold, the vibraphone shimmers, the shaker ticks: blending in.", {
        WL("Pulse", "Cellos and basses, syncopated", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Staccato, 5, {}, 0, 0),
        WL("Clarinets", "Clarinets hold", Role::Pad, Figure::Sustain, Au, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Shaker", "Shaker", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.45f, 0.65f, {"Crime", "Suspense", "Underscore"}, 2, "", ""));
    w.push_back(WI("Drama", "Kitchen at dawn", "Piano plays gentle broken chords, the clarinet turns, the violas hold: small domestic warmth.", {
        WL("Piano", "Piano, broken chords", Role::Harmony, Figure::Broken, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.5f, {"Drama", "Underscore", "Romance"}, 1, "", ""));
    w.push_back(WI("Drama", "The verdict", "Cellos and basses hold, the trombones swell softly, the violins hold a high thin line, a timpani note once a bar: the room holds its breath.", {
        WL("Low", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Trombones", "Trombones swell", Role::Pad, Figure::Swell, Au, {Tb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins, thin", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani on 1", Role::Rhythm, Figure::Hits, Au, {Ti}, 1, 0, Art::Auto, 1, {}, 0, 0)}, 0.35f, 0.4f, {"Drama", "Crime", "Suspense"}, 2, "", ""));
    w.push_back(WI("Drama", "Coming home", "The violins wave through the key, the horns hold warm, the harp ripples, the cellos and basses sing: the door opens.", {
        WL("Violins", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.65f, {"Drama", "Romance", "Holiday"}, 3, "", ""));
    w.push_back(WI("Drama", "Fractured", "The violas and cellos play a broken cell that keeps restarting, the violins hold sul tasto, the basses hold: a mind coming apart.", {
        WL("Cell", "Violas and cellos, a restarting cell", Role::Harmony, Figure::ArpRandom, q8, {Va, Vc}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Drama", "Suspense", "Underscore"}, 2, "", ""));
    w.push_back(WI("Drama", "Graduation", "Strings pulse in warm eighths, the horns and trumpets hold, the timpani rolls into the bar: proud and bright.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Portato, 0, {}, 0, 0),
        WL("Brass", "Horns and trumpets hold", Role::Pad, Figure::Sustain, Au, {Hn, Tp}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0)}, 0.65f, 0.7f, {"Drama", "Inspirational", "Holiday"}, 4, "", ""));
    w.push_back(WI("Romance", "Rain dance", "Pizzicato strings tap like rain, the harp falls through the key, the clarinet sighs: two people under one umbrella.", {
        WL("Rain", "Strings pizzicato", Role::Harmony, Figure::ArpRandom, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Romance", "Comedy", "Animation"}, 2, "", ""));
    w.push_back(WI("Romance", "Wedding morning", "The strings hold with a slow swell, the harp and celesta turn, the flutes wave: joy, tender and bright.", {
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.6f, {"Romance", "Holiday", "Drama"}, 2, "", ""));
    w.push_back(WI("Romance", "Tango of two", "The strings play a habanera, the clarinets hold, the basses on the rhythm, the castanets click: passion with rules.", {
        WL("Habanera", "Violins and violas, habanera", Role::Harmony, Figure::Pulse, q16, {V1, V2, Va}, 2, 0, Art::Staccato, 0, {}, 12, 0),
        WL("Clarinets", "Clarinets hold", Role::Pad, Figure::Sustain, Au, {Cl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses, habanera", Role::Bass, Figure::Pulse, q16, {Vc, Cb}, 3, 0, Art::Staccato, 0, {}, 12, 0),
        WL("Castanets", "Castanets", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"castanets"}, 12, 0)}, 0.55f, 0.7f, {"Romance", "Crime", "Period"}, 3, "", ""));
    w.push_back(WI("Period", "Regency ball", "The strings play a gentle minuet, the flutes turn, the harp like a harpsichord, the basses on 1: candles and silk.", {
        WL("Minuet", "Violins II and violas", Role::Harmony, Figure::Waltz, Au, {V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, Alberti", Role::Harmony, Figure::Alberti, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses on 1", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Staccato, 2, {}, 0, 0)}, 0.4f, 0.6f, {"Period", "Romance", "Drama"}, 2, "", "3/4"));
    w.push_back(WI("Period", "Victorian streets", "Pizzicato strings walk, the bassoon and clarinet play staccato chords, the triangle rings: bustling cobblestones.", {
        WL("Walk", "Cellos and basses, a walk", Role::Bass, Figure::PizzWalk, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Winds", "Bassoon and clarinet, staccato chords", Role::Harmony, Figure::Hits, q8, {Bn, Cl}, 2, 0, Art::Staccato, 15, {}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Triangle", "Triangle", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"triangle"}, 0, 0)}, 0.5f, 0.65f, {"Period", "Comedy", "Holiday"}, 3, "", ""));
    w.push_back(WI("Period", "Medieval feast", "The tambourine and frame-drum toms keep a dance, the flutes and oboes play over a drone, the violas pluck: a castle hall.", {
        WL("Dance", "Flutes and oboes, 6/8", Role::Harmony, Figure::Pulse, q8, {Fl, Ob}, 2, 0, Art::Staccato, 0, {}, 16, 0),
        WL("Drone", "Cellos and basses, drone", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pluck", "Violas pizzicato", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::Pizzicato, 0, {}, 16, 0),
        WL("Drums", "Toms and tambourine", Role::Rhythm, Figure::Pulse, q8, {Tm}, 2, 0, Art::Auto, 0, {"tambourine"}, 16, 0)}, 0.6f, 0.7f, {"Period", "Fantasy", "Games"}, 3, "", "6/8"));
}
__attribute__((noinline)) static void written12(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Period", "Romantic nocturne", "The piano plays wide broken chords, the violins hold softly, the cellos sing the bass: Chopin at night.", {
        WL("Piano", "Piano, wide broken chords", Role::Harmony, Figure::ArpUpDown, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Period", "Romance", "Drama"}, 2, "", ""));
    w.push_back(WI("Holiday", "Snow globe", "Celesta, glockenspiel and harp turn and fall, the violins hold high in harmonics, the sleigh bells shimmer softly: shake it gently.", {
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, falling thirds", Role::Harmony, Figure::Cascade, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Bells", "Sleigh bells", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"sleighbells"}, 0, 0)}, 0.35f, 0.65f, {"Holiday", "Fantasy", "Animation"}, 2, "", ""));
    w.push_back(WI("Holiday", "Gingerbread march", "Pizzicato strings and bassoons march, the glockenspiel and xylophone play broken chords, the snare taps: a tiny parade.", {
        WL("March", "Cellos, basses, bassoons", Role::Bass, Figure::March, q4, {Vc, Cb, Bn}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, broken chords", Role::Harmony, Figure::Broken, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Xylo", "Xylophone, broken chords", Role::Harmony, Figure::Broken, q16, {}, 1, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Snare", "Snare taps", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 1, 0, Art::Auto, 15, {}, 0, 0)}, 0.5f, 0.7f, {"Holiday", "Animation", "Comedy"}, 3, "", ""));
    w.push_back(WI("Holiday", "Midnight mass", "Strings hold a warm chord, the horns sigh, the tubular bells ring on the bar, the harp rolls: peace on a cold night.", {
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bells", "Tubular bells on 1", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"tubularbells"}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.45f, {"Holiday", "Drama", "Period"}, 2, "", ""));
    w.push_back(WI("Animation", "Paper airplane", "The flutes and clarinets glide up and down the scale, the pizzicato violins tick, the harp turns: a light flight.", {
        WL("Glide", "Flutes and clarinets, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Fl, Cl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.7f, {"Animation", "Comedy", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Animation", "Grumpy giant", "The tuba and bassoons stomp in quarters, the low strings growl, the timpani thuds: big, slow, and a bit silly.", {
        WL("Stomp", "Tuba and bassoons", Role::Bass, Figure::Pulse, q4, {Tu, Bn}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Growl", "Cellos and basses hold", Role::Pad, Figure::Sustain, Au, {Vc, Cb}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani thuds", Role::Rhythm, Figure::Hits, q8, {Ti}, 2, 0, Art::Auto, 2, {}, 0, 0)}, 0.55f, 0.6f, {"Animation", "Comedy", "Fantasy"}, 3, "", ""));
    w.push_back(WI("Animation", "Busy bees", "Violins buzz in sixteenth turns, the flutes flutter, the pizzicato cellos bounce: a hive at work.", {
        WL("Buzz", "Violins, turns in sixteenths", Role::Harmony, Figure::Turns, q16, {V1, V2}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Flutes", "Flutes, up and down", Role::Harmony, Figure::ArpUpDown, q16, {Fl}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Bounce", "Cellos pizzicato", Role::Bass, Figure::Pulse, q8, {Vc}, 2, 0, Art::Pizzicato, 6, {}, 0, 0)}, 0.55f, 0.85f, {"Animation", "Comedy", "Documentary"}, 3, "", ""));
    w.push_back(WI("Animation", "Bedtime", "The celesta plays a slow cell, the harp holds, the violas hold muted: lights out, sweet dreams.", {
        WL("Celesta", "Celesta, a slow cell", Role::Harmony, Figure::ArpPedal, q4, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, slow", Role::Harmony, Figure::ArpUp, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas muted", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Sordino, 0, {}, 0, 0)}, 0.1f, 0.35f, {"Animation", "Holiday", "Underscore"}, 1, "", ""));
    w.push_back(WI("Adventure", "Into the canyon", "The horns hold, the strings pulse in a lope, the harp turns, the timpani echoes: a long ride through red rock.", {
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Lope", "Strings, triplets", Role::Harmony, Figure::Pulse, q8t, {V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, Au, {Ti}, 1, 0, Art::Auto, 2, {}, 0, 0)}, 0.55f, 0.65f, {"Adventure", "Western", "Documentary"}, 3, "", ""));
    w.push_back(WI("Adventure", "Treasure map", "Pizzicato strings and marimba play broken chords, the flutes turn, the horns hold: X marks the spot.", {
        WL("Pizz", "Strings pizzicato, broken chords", Role::Harmony, Figure::Broken, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Marimba", "Marimba", Role::Harmony, Figure::Broken, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.45f, 0.65f, {"Adventure", "Games", "Animation"}, 2, "", ""));
    w.push_back(WI("Adventure", "High seas", "The strings surge in broken thirds, the horns and trombones swell, the cellos and basses roll in tremolo, the cymbals wash: storm on the ocean.", {
        WL("Surge", "Violins and violas, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 4, 0, Art::Legato, 0, {}, 0, 0),
        WL("Brass", "Horns and trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Roll", "Cellos and basses, tremolo", Role::Bass, Figure::Tremolo, Au, {Vc, Cb}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Wash", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.85f, 0.85f, {"Adventure", "Action", "Period"}, 5, "", ""));
    w.push_back(WI("Adventure", "Jungle temple", "Toms and shakers drive, the marimba plays a cell, the horns hold low, the strings tremble: ancient traps ahead.", {
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q8, {Tm}, 3, 0, Art::Auto, 9, {}, 0, 0),
        WL("Shakers", "Shakers", Role::Rhythm, Figure::Pulse, q16, {}, 2, 0, Art::Auto, 0, {"shakers"}, 0, 0),
        WL("Marimba", "Marimba, a cell", Role::Harmony, Figure::ArpPedal, q16, {}, 2, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Horns", "Horns hold low", Role::Pad, Figure::Sustain, Au, {Hn}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Tremble", "Violins tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 1, 0, Art::Tremolo, 0, {}, 0, 0)}, 0.65f, 0.75f, {"Adventure", "Games", "Fantasy"}, 4, "", ""));
    w.push_back(WI("Fantasy", "Floating islands", "The harp and celesta wave through the key, the violins hold high, the horns hold far below: a world in the clouds.", {
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.65f, {"Fantasy", "Games", "Animation"}, 2, "", ""));
    w.push_back(WI("Fantasy", "Knight's vigil", "The horns hold, the violas and cellos sigh in slow suspensions, the tubular bells ring once a bar: prayer before battle.", {
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Sighs", "Violas and cellos, suspensions", Role::Harmony, Figure::Sighs, q2, {Va, Vc}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Bells", "Tubular bells", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"tubularbells"}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.45f, {"Fantasy", "War", "Period"}, 2, "", ""));
    w.push_back(WI("Fantasy", "Giants marching", "The trombones, tuba and basses march in slow quarters, the bass drum and toms thud, the horns hold: the earth shakes.", {
        WL("March", "Trombones, tuba, basses", Role::Bass, Figure::March, q4, {Tb, Tu, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos, quarters", Role::Harmony, Figure::Pulse, q4, {Vc}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Drums", "Bass drum and toms", Role::Rhythm, Figure::Hits, q8, {Bd, Tm}, 4, 0, Art::Auto, 2, {}, 0, 0)}, 0.85f, 0.7f, {"Fantasy", "War", "Trailer"}, 5, "", ""));
    w.push_back(WI("Fantasy", "Mermaid song", "The harp falls through the key, the flutes sigh, the violins hold in harmonics, the cellos hold: voices under the waves.", {
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, sighs", Role::Harmony, Figure::Sighs, q4, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Fantasy", "Romance", "Animation"}, 2, "", ""));
    w.push_back(WI("Games", "Respawn", "The synth slot pulses, the strings hold, the glockenspiel turns: try again.", {
        WL("Synth", "Synth slot, eighths", Role::Harmony, Figure::Pulse, q8, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Games", "Sci-fi", "Underscore"}, 2, "", ""));
    w.push_back(WI("Games", "Tavern", "The strings play a lively jig in 6/8, the flutes and oboes dance, the tambourine and toms keep time: ale and stories.", {
        WL("Jig", "Violins and violas, 6/8", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Staccato, 0, {}, 15, 0),
        WL("Winds", "Flutes and oboes, turning", Role::Harmony, Figure::Turns, q8, {Fl, Ob}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 15, 0),
        WL("Drums", "Toms and tambourine", Role::Rhythm, Figure::Pulse, q8, {Tm}, 1, 0, Art::Auto, 0, {"tambourine"}, 15, 0)}, 0.65f, 0.75f, {"Games", "Fantasy", "Comedy"}, 3, "", "6/8"));
    w.push_back(WI("Games", "Dungeon crawl", "The cellos and basses pulse slowly, the bassoons turn darkly, the violins hold sul ponticello, the chimes drift: keep your torch lit.", {
        WL("Pulse", "Cellos and basses, quarters", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Bassoons", "Bassoons, dark turns", Role::Harmony, Figure::Turns, q8, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Chimes", "Wind chimes", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"chimes"}, 0, 0)}, 0.45f, 0.55f, {"Games", "Horror", "Fantasy"}, 2, "", ""));
    w.push_back(WI("Games", "Speedrun", "The synth slot and violins race up and down the scale, the cellos pump, the snare and kick drive fours: no time to lose.", {
        WL("Race", "Synth slot and violins, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Fr1, V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Pump", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Kick", "Bass drum", Role::Rhythm, Figure::Pulse, q4, {Bd}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Snare", "Snare", Role::Rhythm, Figure::Hits, q8, {Sn}, 3, 0, Art::Auto, 2, {}, 0, 0)}, 0.9f, 0.95f, {"Games", "Action", "Comedy"}, 5, "", ""));
    w.push_back(WI("Documentary", "Ancient history", "The horns hold, the violas and cellos pulse in slow quarters, the harp turns, the toms beat softly: civilisations rising.", {
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Violas and cellos, quarters", Role::Harmony, Figure::Pulse, q4, {Va, Vc}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, soft", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 2, {}, 0, 0)}, 0.45f, 0.55f, {"Documentary", "Period", "Adventure"}, 2, "", ""));
    w.push_back(WI("Documentary", "Microscopic", "Pizzicato violins and celesta tick in sixteenths, the harp falls in thirds, the clarinets hold: a world too small to see.", {
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets hold", Role::Pad, Figure::Sustain, Au, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.75f, {"Documentary", "Sci-fi", "Animation"}, 2, "", ""));
    w.push_back(WI("Documentary", "Endurance", "The cellos and basses pulse steadily, the violins climb slowly through the key, the horns hold: one more step.", {
        WL("Pulse", "Cellos and basses, eighths", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Climb", "Violins, a slow scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.65f, {"Documentary", "Inspirational", "Drama"}, 3, "", ""));
    w.push_back(WI("Western", "Dusty saloon", "The piano plays an oom-pah, the strings pluck, the clarinet turns, the snare brushes: a honky-tonk afternoon.", {
        WL("Piano", "Piano, oom-pah", Role::Harmony, Figure::Waltz, Au, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pluck", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::March, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Brush", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0)}, 0.5f, 0.65f, {"Western", "Comedy", "Period"}, 3, "", ""));
}
__attribute__((noinline)) static void written13(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Western", "Lonesome trail", "The harp strums slowly, the horn holds far away, the cellos hold, the shaker ticks like hooves: a lone rider at dusk.", {
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hooves", "Shaker", Role::Rhythm, Figure::Pulse, q8t, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.3f, 0.45f, {"Western", "Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Western", "Stampede", "Strings gallop in sixteenths, the horns and trombones blast, the toms and bass drum thunder: the herd is running.", {
        WL("Gallop", "Strings, a gallop", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Brass", "Horns and trombones", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Ostinato, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Drums", "Toms and bass drum", Role::Rhythm, Figure::Ostinato, q16, {Tm, Bd}, 4, 0, Art::Auto, 3, {}, 0, 0)}, 0.95f, 0.95f, {"Western", "Action", "Adventure"}, 5, "", ""));
    w.push_back(WI("Inspirational", "First steps", "The piano plays a gentle rising cell, the strings hold, the glockenspiel twinkles: a small beginning.", {
        WL("Piano", "Piano, a rising cell", Role::Harmony, Figure::ArpUp, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q4, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Inspirational", "Documentary", "Animation"}, 2, "", ""));
    w.push_back(WI("Inspirational", "Never give up", "The strings drive eighths, the horns swell, the piano rings broken chords, the toms build into the bar: keep going.", {
        WL("Drive", "Violins and violas, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, broken chords", Role::Harmony, Figure::Broken, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 2, 0, Art::Auto, 13, {}, 0, 0)}, 0.75f, 0.8f, {"Inspirational", "Action", "Drama"}, 4, "", ""));
    w.push_back(WI("Underscore", "Quiet strength", "The violas and cellos pulse in slow half notes, the horn holds, the basses hold: steady under the words.", {
        WL("Pulse", "Violas and cellos, half notes", Role::Harmony, Figure::Pulse, q2, {Va, Vc}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.4f, {"Underscore", "Drama", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Underscore", "Office hours", "Pizzicato violins pluck soft eighths, the marimba plays a cell, the clarinet holds, the basses pluck: daily life, lightly.", {
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Marimba", "Marimba, a cell", Role::Harmony, Figure::ArpPedal, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Clarinet", "Clarinet holds", Role::Pad, Figure::Sustain, Au, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.3f, 0.6f, {"Underscore", "Comedy", "Documentary"}, 2, "", ""));
    w.push_back(WI("Underscore", "Doubt", "The clarinets and violas turn slowly, the bassoon holds low, the violins hold sul tasto: not sure what to believe.", {
        WL("Turns", "Clarinets and violas, slow turns", Role::Harmony, Figure::Turns, q4, {Cl, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Bassoon holds", Role::Bass, Figure::Sustain, Au, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Underscore", "Mystery", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "Tenderness", "The harp turns, the violins hold muted, the cellos sigh softly: a hand on a shoulder.", {
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins muted", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Cellos", "Cellos, sighs", Role::Harmony, Figure::Sighs, q2, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.45f, {"Underscore", "Romance", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "Night watch", "The cellos and basses hold, the violins hold in harmonics, a soft tom beats once a bar, the vibraphone rings: quiet vigilance.", {
        WL("Low", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Tom", "Low tom on 1", Role::Rhythm, Figure::Hits, Au, {Tm}, 1, 0, Art::Auto, 1, {}, 0, 0),
        WL("Vibes", "Vibraphone", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0)}, 0.2f, 0.35f, {"Underscore", "Suspense", "War"}, 1, "", ""));
    w.push_back(WI("Underscore", "Small town", "The flute and clarinet turn gently, the pizzicato strings pluck, the harp rolls: front porches, friendly faces.", {
        WL("Flute", "Flute, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Underscore", "Comedy", "Drama"}, 2, "", ""));
    w.push_back(WI("Underscore", "Undercurrent", "The cellos rock in slow eighths, the violins hold high and thin, the basses hold: something moving beneath a calm surface.", {
        WL("Rock", "Cellos, slow eighths", Role::Harmony, Figure::Ostinato, q8, {Vc}, 1, 0, Art::Legato, 5, {}, 0, 0),
        WL("High", "Violins, thin", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::SulTasto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Underscore", "Suspense", "Drama"}, 2, "", ""));
    w.push_back(WI("Underscore", "Seasons passing", "The harp and piano fall slowly through the key, the violas wave, the horns hold far away: time moving on.", {
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q4, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Underscore", "Documentary", "Drama"}, 2, "", ""));
    w.push_back(WI("Drama", "Confession", "The cello sighs, the violas hold, the piano drops single notes: the truth comes out.", {
        WL("Cello", "Cello, sighs", Role::Harmony, Figure::Sighs, q2, {Vc}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, single notes", Role::Harmony, Figure::ArpRandom, q4, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.4f, {"Drama", "Crime", "Romance"}, 2, "", ""));
    w.push_back(WI("Drama", "Hospital waiting", "The strings hold, the harp plays slow random notes, the clarinet sighs: time stands still.", {
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Harp", "Harp, random notes", Role::Harmony, Figure::ArpRandom, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q2, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Drama", "Unspoken", "The violins and violas move in turns, the cellos hold, the horn sighs once: words that never come.", {
        WL("Turns", "Violins and violas, turning", Role::Harmony, Figure::Turns, q8, {V2, Va}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Drama", "Romance", "Underscore"}, 2, "", ""));
    w.push_back(WI("Drama", "Family secret", "The bassoon and cellos turn low and slow, the violins hold a thin note, the harp rolls dark chords: the photograph in the drawer.", {
        WL("Turns", "Bassoon and cellos", Role::Harmony, Figure::Turns, q8, {Bn, Vc}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Thin", "Violins, thin", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::SulTasto, 0, {}, 0, 0),
        WL("Harp", "Harp, low rolls", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Drama", "Mystery", "Suspense"}, 2, "", ""));
    w.push_back(WI("Romance", "Stolen glances", "The pizzicato violins pluck a light cell, the flute sighs, the harp ripples, the cellos hold: flirting across the room.", {
        WL("Pizz", "Violins pizzicato, a cell", Role::Harmony, Figure::ArpPedal, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Flute", "Flute, sighs", Role::Harmony, Figure::Sighs, q4, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Romance", "Comedy"}, 2, "", ""));
    w.push_back(WI("Romance", "Long distance", "The piano plays slow falling thirds, the strings hold with a gentle swell, the oboe turns: a phone call at night.", {
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Oboe", "Oboe, turning", Role::Harmony, Figure::Turns, q4, {Ob}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Romance", "Drama", "Underscore"}, 2, "", ""));
    w.push_back(WI("Romance", "The kiss", "The violins rise slowly through the key, the horns swell warmly, the harp sweeps, the cellos and basses hold: finally.", {
        WL("Rise", "Violins, a slow scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, up and down", Role::Harmony, Figure::ArpUpDown, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.65f, {"Romance", "Drama"}, 3, "", ""));
    w.push_back(WI("Inspirational", "Breakthrough", "The strings drive sixteenths that keep returning to the root, the horns and trumpets hold, the cymbal swells into the bar: it works!", {
        WL("Drive", "Violins and violas, pedal sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Brass", "Horns and trumpets hold", Role::Pad, Figure::Sustain, Au, {Hn, Tp}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Cymbal", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.85f, 0.85f, {"Inspirational", "Documentary", "Drama"}, 5, "", ""));
    w.push_back(WI("Inspirational", "Team spirit", "The strings and marimba pulse in eighths, the horns hold, the toms and shakers keep a bright groove: together.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Marimba", "Marimba, eighths", Role::Harmony, Figure::Ostinato, q8, {}, 2, 0, Art::Auto, 5, {"marimba"}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Groove", "Toms and shakers", Role::Rhythm, Figure::Pulse, q8, {Tm}, 1, 0, Art::Auto, 3, {"shakers"}, 0, 0)}, 0.65f, 0.75f, {"Inspirational", "Documentary", "Comedy"}, 4, "", ""));
    w.push_back(WI("Lead", "Lead: trumpet and horn in octaves", "The trumpet plays your tune, the horn an octave below: bright and noble.", {
        WL("Trumpet", "Trumpet, your tune", Role::Melody, Figure::Line, Au, {Tp}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horn", "Horn, an octave below", Role::Melody, Figure::Line, Au, {Hn}, 3, -1, Art::Legato, 0, {}, 0, 0)}, 0.65f, 0.4f, {"Adventure", "Superhero", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Lead", "Lead: flute and violins", "The flute and the violins play your tune together: sweet and soaring.", {
        WL("Tune", "Flute and violins I", Role::Melody, Figure::Line, Au, {Fl, V1}, 2, 0, Art::Legato, 0, {}, 0, 0)}, 0.5f, 0.4f, {"Romance", "Fantasy", "Drama"}, 3, "", ""));
    w.push_back(WI("Lead", "Lead: violas and clarinet", "The violas and clarinet share your tune: dark-honey middle voices.", {
        WL("Tune", "Violas and clarinet", Role::Melody, Figure::Line, Au, {Va, Cl}, 2, 0, Art::Legato, 0, {}, 0, 0)}, 0.4f, 0.35f, {"Drama", "Mystery", "Underscore"}, 2, "", ""));
}
__attribute__((noinline)) static void written14(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Lead", "Lead: oboe solo", "The oboe plays your tune alone: plaintive, pastoral.", {
        WL("Tune", "Oboe, your tune", Role::Melody, Figure::Line, Au, {Ob}, 2, 0, Art::Legato, 0, {}, 0, 0)}, 0.3f, 0.3f, {"Drama", "Documentary", "Period"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: bassoon solo", "The bassoon plays your tune: wry, warm, a little comic.", {
        WL("Tune", "Bassoon, your tune", Role::Melody, Figure::Line, Au, {Bn}, 2, 0, Art::Legato, 0, {}, 0, 0)}, 0.35f, 0.3f, {"Comedy", "Animation", "Mystery"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: pizzicato violins", "The violins pluck your tune: light-footed and playful.", {
        WL("Tune", "Violins, pizzicato", Role::Melody, Figure::Line, Au, {V1, V2}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.4f, 0.35f, {"Comedy", "Animation", "Crime"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: all violins in octaves", "Violins I play your tune, violins II an octave below: big and lyrical.", {
        WL("High", "Violins I, your tune", Role::Melody, Figure::Line, Au, {V1}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Low", "Violins II, an octave below", Role::Melody, Figure::Line, Au, {V2}, 3, -1, Art::Legato, 0, {}, 0, 0)}, 0.65f, 0.4f, {"Romance", "Drama", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Lead", "Lead: horn with a second horn below", "The horns play your tune, the trombone follows a third below: a warm brass pair.", {
        WL("Tune", "Horns, your tune", Role::Melody, Figure::Line, Au, {Hn}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Below", "Trombone, a third below", Role::SecondVoice, Figure::Line, Au, {Tb}, 2, 0, Art::Legato, 2, {}, 0, 0)}, 0.55f, 0.4f, {"Western", "Adventure", "Drama"}, 3, "", ""));
    w.push_back(WI("Lead", "Lead: celesta and harp", "The celesta plays your tune, the harp doubles it lower: a lullaby.", {
        WL("Tune", "Celesta, your tune", Role::Melody, Figure::Line, Au, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, an octave below", Role::Colour, Figure::Line, Au, {Hp}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.3f, {"Holiday", "Fantasy", "Animation"}, 1, "", ""));
    w.push_back(WI("Lead", "Lead: tremolo violins", "The violins play your tune in tremolo: shivering, urgent.", {
        WL("Tune", "Violins, tremolo", Role::Melody, Figure::Line, Au, {V1, V2}, 3, 0, Art::Tremolo, 0, {}, 0, 0)}, 0.55f, 0.4f, {"Suspense", "Horror", "Action"}, 3, "", ""));
    w.push_back(WI("Lead", "Lead: cellos and bassoons", "The cellos and bassoons play your tune together: low, rich, serious.", {
        WL("Tune", "Cellos and bassoons", Role::Melody, Figure::Line, Au, {Vc, Bn}, 3, 0, Art::Legato, 0, {}, 0, 0)}, 0.45f, 0.35f, {"Drama", "War", "Period"}, 3, "", ""));
    w.push_back(WI("Lead", "Lead: muted horns", "The horns play your tune muted: distant and mysterious.", {
        WL("Tune", "Horns, muted", Role::Melody, Figure::Line, Au, {Hn}, 2, 0, Art::Sordino, 0, {}, 0, 0)}, 0.35f, 0.3f, {"Mystery", "Fantasy", "War"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: flute and clarinet in thirds", "The flute plays your tune, the clarinet a third below: a pastoral duet.", {
        WL("Tune", "Flute, your tune", Role::Melody, Figure::Line, Au, {Fl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Below", "Clarinet, a third below", Role::SecondVoice, Figure::Line, Au, {Cl}, 1, 0, Art::Legato, 2, {}, 0, 0)}, 0.35f, 0.35f, {"Documentary", "Romance", "Animation"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: synth and violins", "The synth slot and the violins play your tune together: modern and lyrical.", {
        WL("Tune", "Synth slot and violins", Role::Melody, Figure::Line, Au, {Fr1, V1}, 2, 0, Art::Legato, 0, {}, 0, 0)}, 0.5f, 0.4f, {"Sci-fi", "Drama", "Games"}, 3, "", ""));
    w.push_back(WI("Lead", "Lead: trombones marcato", "The trombones play your tune marcato: blunt power.", {
        WL("Tune", "Trombones, marcato", Role::Melody, Figure::Line, Au, {Tb}, 4, 0, Art::Marcato, 0, {}, 0, 0)}, 0.75f, 0.4f, {"War", "Action", "Superhero"}, 4, "", ""));
    w.push_back(WI("Percussion", "Brush groove", "The snare brushes in eighths, the bass drum on 1 and the and of 2, the ride-like suspended cymbal on the beat: jazz-tinged.", {
        WL("Brushes", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0),
        WL("Kick", "Bass drum", Role::Rhythm, Figure::Hits, q8, {Bd}, 2, 0, Art::Auto, 4, {}, 0, 0),
        WL("Ride", "Suspended cymbal on the beat", Role::Rhythm, Figure::Pulse, q4, {}, 1, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.4f, 0.55f, {"Crime", "Comedy", "Romance"}, 2, "", ""));
    w.push_back(WI("Percussion", "Cinematic toms 3+3+2", "The toms play 3+3+2, the bass drum doubles the first of each group, the cymbal swells into the bar: modern action pulse.", {
        WL("Toms", "Toms, 3+3+2", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 5, {}, 0, 0),
        WL("Kick", "Bass drum", Role::Rhythm, Figure::Hits, q8, {Bd}, 3, 0, Art::Auto, 5, {}, 0, 0),
        WL("Swell", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.8f, 0.7f, {"Action", "Trailer", "Games"}, 4, "", ""));
    w.push_back(WI("Percussion", "Metal workshop", "Anvil, cowbell and agogo play an interlocking pattern, the toms on the beat: a factory floor.", {
        WL("Anvil", "Anvil", Role::Rhythm, Figure::Hits, q8, {}, 2, 0, Art::Auto, 13, {"anvil"}, 0, 0),
        WL("Bells", "Cowbell and agogo", Role::Rhythm, Figure::Pulse, q16, {}, 2, 0, Art::Auto, 0, {"cowbell", "agogo"}, 9, 0),
        WL("Toms", "Toms on the beat", Role::Rhythm, Figure::Pulse, q4, {Tm}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.7f, {"Sci-fi", "Action", "Documentary"}, 3, "", ""));
    w.push_back(WI("Percussion", "Ghost percussion", "The rain stick and shakers rustle, the mark tree shimmers, a low tom once a bar: eerie and airy.", {
        WL("Rustle", "Rain stick and shakers", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"rainstick", "shakers"}, 0, 0),
        WL("Shimmer", "Mark tree", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"marktree"}, 0, 0),
        WL("Tom", "Low tom on 1", Role::Rhythm, Figure::Hits, Au, {Tm}, 1, 0, Art::Auto, 1, {}, 0, 0)}, 0.25f, 0.4f, {"Horror", "Fantasy", "Suspense"}, 1, "", ""));
    w.push_back(WI("Percussion", "Festival drums", "Timbales and toms in a lively pattern, the shakers and claves on the clave, the cymbal on the bar: a street celebration.", {
        WL("Timbales", "Timbales and toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 4, {"timbales"}, 0, 0),
        WL("Clave", "Claves and shakers", Role::Rhythm, Figure::Pulse, q16, {}, 2, 0, Art::Auto, 0, {"claves", "shakers"}, 2, 0),
        WL("Cymbal", "Cymbal on 1", Role::Rhythm, Figure::Hits, Au, {Cy}, 2, 0, Art::Auto, 1, {}, 0, 0)}, 0.75f, 0.8f, {"Holiday", "Comedy", "Documentary"}, 4, "", ""));
    w.push_back(WI("Percussion", "Timpani heartbeat", "The timpani beats a slow heartbeat on the root, the bass drum doubles it softly: weight and dread.", {
        WL("Timpani", "Timpani, a heartbeat", Role::Rhythm, Figure::Hits, q8, {Ti}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Kick", "Bass drum, soft", Role::Rhythm, Figure::Hits, q8, {Bd}, 1, 0, Art::Auto, 2, {}, 0, 0)}, 0.45f, 0.35f, {"Suspense", "Drama", "Horror"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Hologram", "The celesta and vibraphone turn in sixteenths, the violins hold in harmonics, the synth slot pulses softly: light made solid.", {
        WL("Celesta", "Celesta, turns", Role::Harmony, Figure::Turns, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, turns", Role::Harmony, Figure::Turns, q8, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Pulse", "Synth slot, quarters", Role::Harmony, Figure::Pulse, q4, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.65f, {"Sci-fi", "Fantasy", "Underscore"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Reactor core", "Cellos and basses pound pedal eighths, the synth slot holds a hot chord, the violins tremble high, the anvil rings on the bar: critical mass.", {
        WL("Pound", "Cellos and basses, pedal eighths", Role::Bass, Figure::Ostinato, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Synth", "Synth slot holds", Role::Pad, Figure::Swell, Au, {Fr1}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tremble", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 3, 1, Art::Tremolo, 0, {}, 0, 0),
        WL("Anvil", "Anvil on 1", Role::Rhythm, Figure::Hits, Au, {}, 2, 0, Art::Auto, 1, {"anvil"}, 0, 0)}, 0.8f, 0.8f, {"Sci-fi", "Action", "Suspense"}, 4, "", ""));
    w.push_back(WI("Sci-fi", "Android dreams", "The piano plays a slow rising cell, the synth slot holds, the violas sigh: does it feel?", {
        WL("Piano", "Piano, a rising cell", Role::Harmony, Figure::ArpUp, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Synth", "Synth slot holds", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas, sighs", Role::Harmony, Figure::Sighs, q4, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Sci-fi", "Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Sci-fi", "Zero gravity", "The harp and celesta drift up and down the key slowly, the strings hold, nothing touches the ground.", {
        WL("Harp", "Harp, a slow scale wave", Role::Harmony, Figure::ScaleWave, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Flautando, 0, {}, 0, 0)}, 0.2f, 0.5f, {"Sci-fi", "Documentary", "Fantasy"}, 1, "", ""));
    w.push_back(WI("Horror", "Crawling", "Cellos and basses slide down in slow sighs, the violas tick col legno, the violins hold a high harmonic: something on the ceiling.", {
        WL("Slide", "Cellos and basses, sighs", Role::Harmony, Figure::Sighs, q4, {Vc, Cb}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Tick", "Violas, col legno", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::ColLegno, 3, {}, 0, 0),
        WL("High", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::Harmonics, 0, {}, 0, 0)}, 0.4f, 0.5f, {"Horror", "Suspense"}, 2, "", ""));
    w.push_back(WI("Horror", "Séance", "The celesta and harp play slow random notes, the violas and cellos hold sul ponticello, the tam-tam swells: who is there?", {
        WL("Celesta", "Celesta, random notes", Role::Harmony, Figure::ArpRandom, q4, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, random notes", Role::Harmony, Figure::ArpRandom, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violas and cellos sul ponticello", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Tam-tam", "Tam-tam", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"tamtam"}, 0, 0)}, 0.3f, 0.45f, {"Horror", "Mystery", "Fantasy"}, 2, "", ""));
}
__attribute__((noinline)) static void written15(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Horror", "Slasher", "The violins stab high in sixteenths, the cellos and basses pound eighths, the bass drum hits, the trombones blare: no escape.", {
        WL("Stab", "Violins, high sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 4, 1, Art::Spiccato, 0, {}, 0, 0),
        WL("Pound", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Brass", "Trombones", Role::Rhythm, Figure::Hits, q8, {Tb}, 4, 0, Art::Marcato, 8, {}, 0, 0),
        WL("Drum", "Bass drum", Role::Rhythm, Figure::Hits, q8, {Bd}, 4, 0, Art::Auto, 8, {}, 0, 0)}, 0.9f, 0.9f, {"Horror", "Action"}, 5, "", ""));
    w.push_back(WI("Fantasy", "Unicorn glade", "The harp and flutes wave through the key, the glockenspiel turns, the strings hold softly: pure and bright.", {
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.65f, {"Fantasy", "Animation", "Holiday"}, 2, "", ""));
    w.push_back(WI("Fantasy", "Dwarven halls", "The low brass and cellos pulse in heavy quarters, the anvil rings, the horns hold, the toms thud: deep under the mountain.", {
        WL("Pulse", "Trombones, tuba, cellos", Role::Bass, Figure::Pulse, q4, {Tb, Tu, Vc}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Anvil", "Anvil", Role::Rhythm, Figure::Hits, q8, {}, 2, 0, Art::Auto, 2, {"anvil"}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 5, {}, 0, 0)}, 0.7f, 0.65f, {"Fantasy", "Games", "Adventure"}, 4, "", ""));
    w.push_back(WI("Fantasy", "Witch's brew", "The bassoons and clarinets bubble in low turns, the pizzicato violas plop, the celesta glints: something cooking in the cauldron.", {
        WL("Bubble", "Bassoons and clarinets, low turns", Role::Harmony, Figure::Turns, q16, {Bn, Cl}, 2, -1, Art::Staccato, 0, {}, 0, 0),
        WL("Plop", "Violas pizzicato", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::Pizzicato, 6, {}, 0, 0),
        WL("Celesta", "Celesta, random notes", Role::Harmony, Figure::ArpRandom, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.65f, {"Fantasy", "Comedy", "Horror"}, 2, "", ""));
    w.push_back(WI("Games", "Main menu", "The strings hold a wide chord, the piano plays a slow cell, the horns swell, the timpani rolls softly: press start.", {
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, a slow cell", Role::Harmony, Figure::ArpPedal, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.5f, {"Games", "Fantasy", "Adventure"}, 2, "", ""));
    w.push_back(WI("Games", "Platformer", "Pizzicato strings and xylophone bounce, the clarinets run up the scale, the tuba oom-pahs, the woodblock taps: jump!", {
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Xylo", "Xylophone, broken chords", Role::Harmony, Figure::Broken, q8, {}, 2, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Clarinets", "Clarinets, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Cl}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Tuba", "Tuba, oom-pah", Role::Bass, Figure::March, q4, {Tu}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Wood", "Woodblock", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0)}, 0.65f, 0.8f, {"Games", "Animation", "Comedy"}, 3, "", ""));
    w.push_back(WI("Games", "Strategy map", "The cellos and basses march slowly, the horns hold, the snare-less toms keep time, the strings hold: plan your move.", {
        WL("March", "Cellos and basses", Role::Bass, Figure::March, q4, {Vc, Cb}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Pulse, q4, {Tm}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Violins and violas hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.55f, {"Games", "War", "Period"}, 3, "", ""));
    w.push_back(WI("Superhero", "Secret identity", "The piano and pizzicato strings pulse quietly, the horn holds a hint of the theme, the cellos hold: the hero next door.", {
        WL("Piano", "Piano, quiet eighths", Role::Harmony, Figure::Pulse, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Superhero", "Drama", "Underscore"}, 2, "", ""));
    w.push_back(WI("Superhero", "Team assembles", "The strings drive in sixteenths, the horns and trumpets swell, the toms build, the cymbals crash into the bar: they're all here.", {
        WL("Drive", "Strings, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Brass", "Horns and trumpets swell", Role::Pad, Figure::Swell, Au, {Hn, Tp}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos, basses, trombones", Role::Bass, Figure::Pulse, q8, {Vc, Cb, Tb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 3, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0)}, 0.9f, 0.9f, {"Superhero", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("War", "Trenches", "The cellos and basses hold low, the violins hold a thin tremolo, the timpani rumbles softly, the horns sigh far away: waiting in the mud.", {
        WL("Low", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Tremolo", "Violins tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 1, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Horns", "Horns, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.45f, {"War", "Drama", "Suspense"}, 2, "", ""));
    w.push_back(WI("War", "Victory parade", "The brass hold bright, the strings and flutes run in broken chords, the snare and bass drum march, the cymbals crash: the war is over.", {
        WL("Brass", "Trumpets, horns, trombones", Role::Pad, Figure::Sustain, Au, {Tp, Hn, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Run", "Strings and flutes, broken chords", Role::Harmony, Figure::Broken, q16, {V1, V2, Fl}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Bass", "Cellos, basses, tuba", Role::Bass, Figure::March, q4, {Vc, Cb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("March", "Snare", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 3, 0, Art::Auto, 15, {}, 0, 0),
        WL("Cymbals", "Cymbals", Role::Rhythm, Figure::Hits, q8, {Cy}, 3, 0, Art::Auto, 2, {"piatti"}, 0, 0)}, 0.85f, 0.85f, {"War", "Holiday", "Inspirational"}, 5, "", ""));
    w.push_back(WI("Adventure", "Silk road", "The strings play the maqsum, the oboe turns in the scale, the frame-drum toms and finger cymbals keep time: caravans at dusk.", {
        WL("Maqsum", "Violas and cellos, maqsum", Role::Harmony, Figure::Pulse, q16, {Va, Vc}, 2, 0, Art::Pizzicato, 0, {}, 4, 0),
        WL("Oboe", "Oboe, turning", Role::Harmony, Figure::Turns, q8, {Ob}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q16, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 4, 0),
        WL("Drums", "Toms and finger cymbals", Role::Rhythm, Figure::Pulse, q16, {Tm}, 2, 0, Art::Auto, 0, {"fingercymbals"}, 4, 0)}, 0.55f, 0.7f, {"Adventure", "Documentary", "Period"}, 3, "", ""));
    w.push_back(WI("Adventure", "Highlands", "The strings drone, the flutes play a lively 6/8, the harp strums, the bass drum marks the dotted beat: mist on the hills.", {
        WL("Drone", "Violas, cellos, basses", Role::Bass, Figure::Sustain, Au, {Va, Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, 6/8", Role::Harmony, Figure::Pulse, q8, {Fl}, 2, 0, Art::Staccato, 0, {}, 16, 0),
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drum", "Bass drum, 3+3", Role::Rhythm, Figure::Pulse, q8, {Bd}, 2, 0, Art::Auto, 0, {}, 15, 0)}, 0.55f, 0.65f, {"Adventure", "Fantasy", "Documentary"}, 3, "", "6/8"));
    w.push_back(WI("Fantasy", "Northern saga", "Cellos and basses drone, the horns hold a bare fifth-like chord, the toms beat slowly, the violins sigh: longships and cold sea.", {
        WL("Drone", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, slow", Role::Rhythm, Figure::Pulse, q4, {Tm}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Sighs", "Violins, sighs", Role::Harmony, Figure::Sighs, q2, {V1, V2}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.55f, {"Fantasy", "War", "Adventure"}, 3, "", ""));
    w.push_back(WI("Documentary", "Monsoon", "Pizzicato strings and marimba scatter like rain, the toms beat in khanda 5+5+6, the cellos hold: the rains arrive.", {
        WL("Rain", "Strings pizzicato", Role::Harmony, Figure::ArpRandom, q16, {V1, V2, Va}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Marimba", "Marimba", Role::Harmony, Figure::ArpRandom, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Toms", "Toms, 5+5+6", Role::Rhythm, Figure::Pulse, q16, {Tm}, 2, 0, Art::Auto, 0, {}, 7, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.8f, {"Documentary", "Adventure"}, 3, "", ""));
    w.push_back(WI("Documentary", "Savannah", "The marimba and pizzicato violins play the 12/8 bell, the toms answer, the horns hold a wide chord: herds on the plain.", {
        WL("Bell", "Marimba and violins, 12/8 bell", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 2, 0, Art::Pizzicato, 0, {"marimba"}, 5, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Pulse, q8, {Tm}, 2, 0, Art::Auto, 0, {}, 21, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 21, 0)}, 0.6f, 0.75f, {"Documentary", "Adventure", "Inspirational"}, 3, "", "12/8"));
    w.push_back(WI("Fantasy", "Gamelan dream", "Violins I on the beat, violins II between, the celesta and vibraphone interlock, the cellos hold: shimmering, endless.", {
        WL("On", "Violins I, on the beat", Role::Harmony, Figure::Pulse, q16, {V1}, 1, 0, Art::Pizzicato, 0, {}, 9, 0),
        WL("Off", "Violins II, between", Role::Harmony, Figure::Pulse, q16, {V2}, 1, 0, Art::Pizzicato, 0, {}, 10, 0),
        WL("Celesta", "Celesta, interlocking", Role::Harmony, Figure::Pulse, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 9, 0),
        WL("Vibes", "Vibraphone", Role::Harmony, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 10, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.8f, {"Fantasy", "Documentary", "Sci-fi"}, 2, "", ""));
    w.push_back(WI("Action", "Desert storm", "The strings drive in the Balkan aksak, the brass stab the long beats, the toms and timbales pound: a sandstorm battle.", {
        WL("Drive", "Violins and violas, aksak", Role::Harmony, Figure::Pulse, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 6, 0),
        WL("Brass", "Horns and trombones", Role::Rhythm, Figure::Hits, q8, {Hn, Tb}, 4, 0, Art::Marcato, 5, {}, 0, 0),
        WL("Bass", "Cellos and basses, aksak", Role::Bass, Figure::Pulse, q16, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 6, 0),
        WL("Drums", "Toms and timbales", Role::Rhythm, Figure::Pulse, q16, {Tm}, 3, 0, Art::Auto, 0, {"timbales"}, 6, 0)}, 0.85f, 0.9f, {"Action", "War", "Adventure"}, 5, "", ""));
    w.push_back(WI("Comedy", "Mariachi morning", "The trumpets hold bright, the pizzicato strings strum a son, the guiro scrapes, the basses bounce: a sunny plaza.", {
        WL("Trumpets", "Trumpets hold", Role::Pad, Figure::Sustain, Au, {Tp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strum", "Strings pizzicato, son clave", Role::Harmony, Figure::Pulse, q16, {V1, V2, Va}, 2, 0, Art::Pizzicato, 0, {}, 2, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 1, 0),
        WL("Guiro", "Guiro", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"guiro"}, 0, 0)}, 0.6f, 0.75f, {"Comedy", "Holiday", "Western"}, 3, "", ""));
    w.push_back(WI("Romance", "Bossa sunset", "The strings pulse on the bossa clave, the clarinet sighs, the vibraphone rings, the shakers whisper: warm and easy.", {
        WL("Clave", "Violins and violas, bossa clave", Role::Harmony, Figure::Pulse, q16, {V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 3, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q16, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 3, 0),
        WL("Shakers", "Shakers", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.4f, 0.6f, {"Romance", "Comedy", "Underscore"}, 2, "", ""));
    w.push_back(WI("Drama", "Flamenco heart", "The strings play the bulería, the castanets click, the cellos and basses stamp, the horn holds: fire and pride.", {
        WL("Buleria", "Violins and violas, bulería", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Staccato, 0, {}, 8, 0),
        WL("Castanets", "Castanets", Role::Rhythm, Figure::Pulse, q8, {}, 2, 0, Art::Auto, 0, {"castanets"}, 8, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Marcato, 0, {}, 8, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.7f, 0.8f, {"Drama", "Romance", "Period"}, 4, "", "12/8"));
    w.push_back(WI("Adventure", "Island hopping", "The marimba and pizzicato strings bounce on the cinquillo, the flutes turn, the shakers and claves keep the beat: tropical sun.", {
        WL("Cinquillo", "Marimba and violins", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 2, 0, Art::Pizzicato, 0, {"marimba"}, 1, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q16, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 12, 0),
        WL("Shakers", "Shakers and claves", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"shakers", "claves"}, 0, 0)}, 0.55f, 0.75f, {"Adventure", "Comedy", "Animation"}, 3, "", ""));
    w.push_back(WI("Fantasy", "Temple of the moon", "The harp and celesta play slow falling thirds, the finger cymbals ring, the cellos and basses drone, the flute sighs: ancient night rituals.", {
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta", Role::Harmony, Figure::Cascade, q4, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bells", "Finger cymbals", Role::Rhythm, Figure::Hits, q8, {}, 1, 0, Art::Auto, 2, {"fingercymbals"}, 0, 0),
        WL("Drone", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flute", "Flute, sighs", Role::Harmony, Figure::Sighs, q4, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Fantasy", "Documentary", "Mystery"}, 2, "", ""));
    w.push_back(WI("Action", "Ronin", "The toms and woodblocks pound in tribal sixteenths, the strings stab, the flute sighs high above, the cellos and basses drive: a lone samurai.", {
        WL("Toms", "Toms and woodblocks", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 9, {"woodblocks"}, 0, 0),
        WL("Stabs", "Strings stab", Role::Rhythm, Figure::Hits, q8, {V1, V2, Va}, 3, 0, Art::Marcato, 13, {}, 0, 0),
        WL("Flute", "Flute, sighs", Role::Harmony, Figure::Sighs, q4, {Fl}, 2, 1, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.8f, 0.85f, {"Action", "Adventure", "Games"}, 4, "", ""));
}
__attribute__((noinline)) static void written16(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Documentary", "Andes", "The flutes turn over a strummed harp, the pizzicato strings pulse, the shakers rustle, the cellos hold: high mountains, thin air.", {
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Shakers", "Shakers", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.65f, {"Documentary", "Adventure", "Underscore"}, 2, "", ""));
    w.push_back(WI("Modern", "Pulse and glass", "The synth slot pulses in eighths, the violins hold in harmonics, the piano drops a note on each chord: modern and clean.", {
        WL("Pulse", "Synth slot, eighths", Role::Harmony, Figure::Pulse, q8, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Piano", "Piano on the chord", Role::Harmony, Figure::Hits, Au, {Pn1}, 1, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.55f, {"Underscore", "Sci-fi", "Documentary"}, 2, "", ""));
    w.push_back(WI("Modern", "Ticking strings", "Violins tick in sixteenth spiccato, the violas pulse in eighths, the cellos and basses hold a pedal: a modern clock.", {
        WL("Tick", "Violins, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Pulse", "Violas, eighths", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Pedal", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.75f, {"Suspense", "Documentary", "Crime"}, 3, "", ""));
    w.push_back(WI("Modern", "Hybrid ostinato", "The synth slot and cellos play a pedal ostinato, the violins hold, the toms pound eighths, the brass swell: modern action bed.", {
        WL("Ostinato", "Synth slot and cellos", Role::Harmony, Figure::Ostinato, q16, {Fr1, Vc}, 3, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Pulse, q8, {Tm}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Brass", "Horns and trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.75f, 0.8f, {"Action", "Trailer", "Sci-fi"}, 4, "", ""));
    w.push_back(WI("Modern", "Slow build", "The cellos pulse in quarters, the violas join in eighths, the violins hold and grow, the horns swell into each bar: from nothing to something.", {
        WL("Cellos", "Cellos, quarters", Role::Bass, Figure::Pulse, q4, {Vc}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Violas", "Violas, eighths", Role::Harmony, Figure::Pulse, q8, {Va}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Violins", "Violins swell", Role::Pad, Figure::Swell, Au, {V1, V2}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.6f, {"Inspirational", "Drama", "Trailer"}, 3, "", ""));
    w.push_back(WI("Modern", "Neon pulse", "The synth slot and piano play broken fourths, the violins tick col legno, the bass drum on the beat: night city, fast cars.", {
        WL("Fourths", "Synth slot and piano, broken fourths", Role::Harmony, Figure::ArpFourths, q16, {Fr1, Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Kick", "Bass drum", Role::Rhythm, Figure::Pulse, q4, {Bd}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Staccato, 0, {}, 0, 0)}, 0.65f, 0.8f, {"Crime", "Sci-fi", "Action"}, 3, "", ""));
    w.push_back(WI("Modern", "Fragments", "The piano and harp play slow random notes of your chord, the violas hold, the cellos sigh: memories in pieces.", {
        WL("Piano", "Piano, random notes", Role::Harmony, Figure::ArpRandom, q4, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, random notes", Role::Harmony, Figure::ArpRandom, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos, sighs", Role::Harmony, Figure::Sighs, q2, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Underscore", "Drama", "Mystery"}, 1, "", ""));
    w.push_back(WI("Modern", "Orbiting cells", "The violins and violas each repeat a different small cell (up, down, pedal), the cellos and basses hold: hypnotic counterpoint.", {
        WL("Up", "Violins I, a cell up", Role::Harmony, Figure::ArpUp, q16, {V1}, 1, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Down", "Violins II, a cell down", Role::Harmony, Figure::ArpDown, q16, {V2}, 1, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Pedal", "Violas, a pedal cell", Role::Harmony, Figure::ArpPedal, q8, {Va}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.8f, {"Documentary", "Sci-fi", "Underscore"}, 2, "", ""));
    w.push_back(WI("Suspense", "Ticking dread", "The bass drum beats eighth-note pairs, the violas tick col legno, the violins hold sul ponticello, the cellos hold low: something terrible is near.", {
        WL("Drum", "Bass drum, pairs", Role::Rhythm, Figure::Hits, q8, {Bd}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Tick", "Violas, col legno", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Glass", "Violins sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Low", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.55f, {"Suspense", "Horror", "Crime"}, 2, "", ""));
    w.push_back(WI("Suspense", "The vault", "Pizzicato basses and cellos step in quarters, the clarinets turn, the vibraphone hits off-beats: cracking the code.", {
        WL("Steps", "Cellos and basses, pizzicato", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, off-beats", Role::Harmony, Figure::Hits, q8, {}, 1, 0, Art::Auto, 15, {"vibraphone"}, 0, 0)}, 0.4f, 0.6f, {"Suspense", "Crime", "Comedy"}, 2, "", ""));
    w.push_back(WI("Suspense", "Rising suspicion", "The violas and cellos climb slowly in broken thirds, the violins hold a thin line, the timpani rolls softly: the pieces fit together.", {
        WL("Climb", "Violas and cellos, broken thirds", Role::Harmony, Figure::ArpThirds, q8, {Va, Vc}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Thin", "Violins, thin", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::SulTasto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.6f, {"Suspense", "Mystery", "Drama"}, 2, "", ""));
    w.push_back(WI("Trailer", "Countdown hits", "The strings pulse in eighths that get louder, the brass stab on each bar, the bass drum and toms hit, the cymbals swell: the tease.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Horns and trombones on 1", Role::Rhythm, Figure::Hits, Au, {Hn, Tb}, 4, 0, Art::Marcato, 1, {}, 0, 0),
        WL("Drums", "Bass drum and toms", Role::Rhythm, Figure::Hits, q8, {Bd, Tm}, 4, 0, Art::Auto, 1, {}, 0, 0),
        WL("Swell", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.8f, {"Trailer", "Action", "Sci-fi"}, 5, "", ""));
    w.push_back(WI("Trailer", "Emotional trailer", "The piano rings broken chords, the strings swell, the horns hold, the timpani rolls into each phrase: the hopeful second act.", {
        WL("Piano", "Piano, broken chords", Role::Harmony, Figure::Broken, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.65f, 0.65f, {"Trailer", "Drama", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Trailer", "Titan steps", "The trombones, tuba and basses hit quarters, the toms and bass drum pound with them, the horns hold above: something huge walking.", {
        WL("Steps", "Trombones, tuba, basses", Role::Bass, Figure::Pulse, q4, {Tb, Tu, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Drums", "Toms and bass drum", Role::Rhythm, Figure::Pulse, q4, {Tm, Bd}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos, quarters", Role::Harmony, Figure::Pulse, q4, {Vc}, 4, 0, Art::Marcato, 0, {}, 0, 0)}, 0.95f, 0.75f, {"Trailer", "Fantasy", "Superhero"}, 5, "", ""));
    w.push_back(WI("Action", "Corridor fight", "The strings stab in a syncopated rhythm, the toms and anvil hit with them, the cellos and basses drive eighths: close quarters.", {
        WL("Stabs", "Strings stab", Role::Rhythm, Figure::Hits, q8, {V1, V2, Va}, 4, 0, Art::Marcato, 17, {}, 0, 0),
        WL("Hits", "Toms and anvil", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 17, {"anvil"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Action", "Crime", "Games"}, 5, "", ""));
    w.push_back(WI("Action", "Skydive", "The violins and violas run up and down the key in sixteenths, the horns swell, the cellos and basses pulse, the cymbal washes: wind roaring.", {
        WL("Run", "Violins and violas, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Wash", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.85f, 0.9f, {"Action", "Adventure", "Inspirational"}, 5, "", ""));
    w.push_back(WI("Action", "Sabotage", "The pizzicato strings and woodblocks tick fast, the bass clarinet growls, the timpani hits off-beats: quick hands, no noise.", {
        WL("Tick", "Strings pizzicato", Role::Harmony, Figure::Pulse, q16, {V1, V2, Va}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Wood", "Woodblocks", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0),
        WL("Growl", "Bass clarinet", Role::Pad, Figure::Sustain, Au, {}, 2, 0, Art::Auto, 0, {"bassclarinet"}, 0, 0),
        WL("Timpani", "Timpani, off-beats", Role::Rhythm, Figure::Hits, q8, {Ti}, 2, 0, Art::Auto, 15, {}, 0, 0)}, 0.6f, 0.8f, {"Action", "Crime", "Suspense"}, 3, "", ""));
    w.push_back(WI("Western", "Theme: the drifter", "The harmonica-like oboe plays your tune, the harp strums, the strings lope in triplets, the basses walk.", {
        WL("Tune", "Oboe, your tune", Role::Melody, Figure::Line, Au, {Ob}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Lope", "Strings, triplets", Role::Harmony, Figure::Pulse, q8t, {V2, Va}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Bass", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.45f, 0.55f, {"Western", "Drama", "Adventure"}, 2, "", ""));
    w.push_back(WI("Western", "Theme: high plains", "The horns and violins take your tune, the strings pulse, the timpani and toms gallop below.", {
        WL("Tune", "Horns and violins I", Role::Melody, Figure::Line, Au, {Hn, V1}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Pulse", "Violins II and violas", Role::Harmony, Figure::Pulse, q8t, {V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Ostinato, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Drums", "Timpani and toms", Role::Rhythm, Figure::Hits, q8, {Ti, Tm}, 2, 0, Art::Auto, 2, {}, 0, 0)}, 0.75f, 0.75f, {"Western", "Adventure", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Mystery", "Theme: the riddle", "The clarinet plays your tune, the celesta turns, the pizzicato strings tiptoe, the bassoon holds.", {
        WL("Tune", "Clarinet, your tune", Role::Melody, Figure::Line, Au, {Cl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Bassoon", "Bassoon holds", Role::Bass, Figure::Sustain, Au, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Mystery", "Fantasy", "Animation"}, 2, "", ""));
    w.push_back(WI("Superhero", "Theme: the guardian", "The trumpets play your tune, the horns answer, the strings drive sixteenths, the low brass and timpani hold the ground.", {
        WL("Tune", "Trumpets, your tune", Role::Melody, Figure::Line, Au, {Tp}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Answer", "Horns answer", Role::Counter, Figure::Line, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drive", "Strings, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Low", "Trombones and tuba", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, q8, {Ti}, 3, 0, Art::Auto, 5, {}, 0, 0)}, 0.9f, 0.9f, {"Superhero", "Adventure", "Trailer"}, 5, "", ""));
    w.push_back(WI("Horror", "Theme: lullaby gone wrong", "The celesta plays your tune, the violins hold a wrong note sul ponticello, the basses pluck, the tam-tam swells.", {
        WL("Tune", "Celesta, your tune", Role::Melody, Figure::Line, Au, {Pn2}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Wrong", "Violins sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Tam-tam", "Tam-tam", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"tamtam"}, 0, 0)}, 0.3f, 0.45f, {"Horror", "Mystery"}, 2, "", ""));
    w.push_back(WI("Romance", "Theme: forever", "The violins play your tune, the cellos sing a third below, the harp ripples, the horns hold warm.", {
        WL("Tune", "Violins, your tune", Role::Melody, Figure::Line, Au, {V1, V2}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Below", "Cellos, a third below", Role::SecondVoice, Figure::Line, Au, {Vc}, 2, -1, Art::Legato, 2, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUpDown, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.6f, {"Romance", "Drama"}, 3, "", ""));
    w.push_back(WI("Inspirational", "Theme: rise up", "The piano plays your tune, the strings pulse in eighths, the horns swell, the toms build.", {
        WL("Tune", "Piano, your tune", Role::Melody, Figure::Line, Au, {Pn1}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 3, 0, Art::Portato, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 2, 0, Art::Auto, 13, {}, 0, 0)}, 0.7f, 0.75f, {"Inspirational", "Drama", "Documentary"}, 4, "", ""));
}
__attribute__((noinline)) static void written17(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Drama", "Theme: the long road", "The cello plays your tune, the violins and violas move in turns, the harp rolls, the basses hold.", {
        WL("Tune", "Cello, your tune", Role::Melody, Figure::Line, Au, {Vc}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Turns", "Violins and violas, turning", Role::Harmony, Figure::Turns, q8, {V1, V2, Va}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.55f, {"Drama", "Documentary", "Western"}, 3, "", ""));
    w.push_back(WI("Games", "Theme: hero of the realm", "The horns and violins play your tune, the strings and harp move in broken chords, the timpani marks the bar.", {
        WL("Tune", "Horns and violins I", Role::Melody, Figure::Line, Au, {Hn, V1}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Broken", "Violins II and violas, broken chords", Role::Harmony, Figure::Broken, q8, {V2, Va}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, broken chords", Role::Harmony, Figure::Broken, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 3, 0, Art::Portato, 0, {}, 0, 0),
        WL("Timpani", "Timpani on 1", Role::Rhythm, Figure::Hits, Au, {Ti}, 2, 0, Art::Auto, 1, {}, 0, 0)}, 0.75f, 0.75f, {"Games", "Fantasy", "Adventure"}, 4, "", ""));
    w.push_back(WI("Sci-fi", "Theme: beyond", "The violins play your tune in octaves, the synth slot pulses, the horns swell, the basses hold low.", {
        WL("Tune", "Violins I, your tune", Role::Melody, Figure::Line, Au, {V1}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Octave", "Violins II, an octave below", Role::Melody, Figure::Line, Au, {V2}, 3, -1, Art::Legato, 0, {}, 0, 0),
        WL("Pulse", "Synth slot, eighths", Role::Harmony, Figure::Pulse, q8, {Fr1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, -1, Art::Auto, 0, {}, 0, 0)}, 0.65f, 0.7f, {"Sci-fi", "Inspirational", "Adventure"}, 4, "", ""));
    w.push_back(WI("Holiday", "Theme: home for the holidays", "The flute and celesta play your tune, the strings hold warm, the sleigh bells ring softly, the harp ripples.", {
        WL("Tune", "Flute, your tune", Role::Melody, Figure::Line, Au, {Fl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Celesta", "Celesta with it", Role::Colour, Figure::Line, Au, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bells", "Sleigh bells", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"sleighbells"}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.6f, {"Holiday", "Romance", "Animation"}, 2, "", ""));
    w.push_back(WI("Comedy", "Theme: the bumbling detective", "The bassoon plays your tune, the pizzicato strings walk, the clarinet answers, the woodblock ticks.", {
        WL("Tune", "Bassoon, your tune", Role::Melody, Figure::Line, Au, {Bn}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Answer", "Clarinet answers", Role::Counter, Figure::Line, Au, {Cl}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Walk", "Cellos and basses, pizzicato walk", Role::Bass, Figure::PizzWalk, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Wood", "Woodblock", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0)}, 0.45f, 0.6f, {"Comedy", "Mystery", "Animation"}, 2, "", ""));
    w.push_back(WI("Period", "Theme: the court", "The oboes and violins play your tune, the strings and harp play a stately minuet, the horns hold.", {
        WL("Tune", "Oboes and violins I", Role::Melody, Figure::Line, Au, {Ob, V1}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Minuet", "Violins II and violas", Role::Harmony, Figure::Waltz, Au, {V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Harp", "Harp, Alberti", Role::Harmony, Figure::Alberti, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Staccato, 2, {}, 0, 0)}, 0.5f, 0.6f, {"Period", "Romance", "Drama"}, 3, "", "3/4"));
    w.push_back(WI("Action", "Theme: no turning back", "The violas and cellos play your tune low and fierce, the violins race in sixteenths, the brass stab, the toms pound.", {
        WL("Tune", "Violas and cellos", Role::Melody, Figure::Line, Au, {Va, Vc}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Race", "Violins, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2}, 3, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Stabs", "Horns and trombones", Role::Rhythm, Figure::Hits, q8, {Hn, Tb}, 4, 0, Art::Marcato, 5, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 9, {}, 0, 0)}, 0.9f, 0.9f, {"Action", "Crime", "Trailer"}, 5, "", ""));
    w.push_back(WI("Underscore", "Theme: barely there", "The flute plays your tune very softly, the violas hold, the harp drops a note now and then.", {
        WL("Tune", "Flute, soft", Role::Melody, Figure::Line, Au, {Fl}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Harp", "Harp, a note now and then", Role::Harmony, Figure::ArpRandom, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.15f, 0.3f, {"Underscore", "Romance", "Drama"}, 1, "", ""));
    w.push_back(WI("Fantasy", "Theme: the chosen one", "The cellos and horns sing your tune, the violins wave through the key, the harp turns, the timpani rolls.", {
        WL("Tune", "Cellos and horns", Role::Melody, Figure::Line, Au, {Vc, Hn}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Wave", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0)}, 0.65f, 0.7f, {"Fantasy", "Adventure", "Inspirational"}, 4, "", ""));
    w.push_back(WI("War", "Theme: the last stand", "The trombones and horns play your tune, the strings tremble, the snare marches, the timpani pounds.", {
        WL("Tune", "Trombones and horns", Role::Melody, Figure::Line, Au, {Tb, Hn}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Tremble", "Strings tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2, Va}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Snare", "Snare, a march", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 3, 0, Art::Auto, 15, {}, 0, 0),
        WL("Bass", "Cellos, basses, tuba", Role::Bass, Figure::Pulse, q4, {Vc, Cb, Tu}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Pulse, q8, {Ti}, 4, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.8f, {"War", "Trailer", "Drama"}, 5, "", ""));
    w.push_back(WI("Documentary", "Theme: blue planet", "The horns play your tune, the harp and marimba ripple, the strings wave slowly through the key.", {
        WL("Tune", "Horns, your tune", Role::Melody, Figure::Line, Au, {Hn}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Marimba", "Marimba", Role::Harmony, Figure::Broken, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Strings", "Strings, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {V1, V2, Va}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.65f, {"Documentary", "Inspirational", "Adventure"}, 3, "", ""));
    w.push_back(WI("Western", "Campfire", "The harp strums softly, the cellos hold, the clarinet turns, the shaker ticks slowly: stars over the prairie.", {
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Shaker", "Shaker", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.25f, 0.45f, {"Western", "Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("Western", "Gold rush", "Pizzicato strings bounce, the trumpets hold bright, the snare-less toms trot, the anvil rings: a boom town.", {
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Trumpets", "Trumpets hold", Role::Pad, Figure::Sustain, Au, {Tp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, a trot", Role::Rhythm, Figure::Pulse, q8, {Tm}, 2, 0, Art::Auto, 6, {}, 0, 0),
        WL("Anvil", "Anvil", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 2, {"anvil"}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::March, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.6f, 0.75f, {"Western", "Comedy", "Adventure"}, 3, "", ""));
    w.push_back(WI("Western", "Outlaws", "The low strings pulse in a dark lope, the horns hold a minor-ish chord, the timpani beats, the whip of a woodblock: trouble rides in.", {
        WL("Lope", "Cellos and basses, triplets", Role::Bass, Figure::Pulse, q8t, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, q8, {Ti}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Whip", "Woodblock", Role::Rhythm, Figure::Hits, Au, {}, 2, 0, Art::Auto, 1, {"woodblocks"}, 0, 0)}, 0.65f, 0.7f, {"Western", "Action", "Crime"}, 4, "", ""));
    w.push_back(WI("Mystery", "Locked room", "The violins hold sul tasto, the clarinets turn low, the piano marks single notes, the bass clarinet holds: no way in, no way out.", {
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets, low turns", Role::Harmony, Figure::Turns, q8, {Cl}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, single notes", Role::Harmony, Figure::Hits, Au, {Pn1}, 1, 0, Art::Auto, 6, {}, 0, 0),
        WL("Low", "Bass clarinet", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"bassclarinet"}, 0, 0)}, 0.25f, 0.45f, {"Mystery", "Suspense", "Crime"}, 1, "", ""));
    w.push_back(WI("Mystery", "Hidden passage", "The harp and celesta turn quietly, the pizzicato violas creep, the cellos hold a low pedal: a door behind the bookcase.", {
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Creep", "Violas pizzicato", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Pedal", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Mystery", "Fantasy", "Animation"}, 2, "", ""));
    w.push_back(WI("Mystery", "The detective thinks", "The bassoon and cellos walk slowly, the vibraphone rings, the violins hold: assembling the clues.", {
        WL("Walk", "Bassoon and cellos", Role::Bass, Figure::PizzWalk, q4, {Bn, Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone", Role::Harmony, Figure::ArpUpDown, q8, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Mystery", "Crime", "Comedy"}, 2, "", ""));
    w.push_back(WI("Superhero", "Hero's walk", "The strings pulse in confident eighths, the horns hold the chord, the bass drum and toms on the beat: walking into frame.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Drums", "Bass drum and toms", Role::Rhythm, Figure::Pulse, q4, {Bd, Tm}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.75f, 0.75f, {"Superhero", "Action", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Superhero", "Villain's theme bed", "The low brass and cellos pulse in heavy quarters, the violins tremble, the choir-like horns hold, the anvil strikes: pure menace.", {
        WL("Pulse", "Trombones, tuba, cellos", Role::Bass, Figure::Pulse, q4, {Tb, Tu, Vc}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Tremble", "Violins tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Anvil", "Anvil", Role::Rhythm, Figure::Hits, q8, {}, 2, 0, Art::Auto, 5, {"anvil"}, 0, 0)}, 0.8f, 0.7f, {"Superhero", "Horror", "Trailer"}, 4, "", ""));
    w.push_back(WI("Superhero", "City at peace", "The piano and harp play broken chords, the strings hold, the horn holds far away: the hero's city, safe for now.", {
        WL("Piano", "Piano, broken chords", Role::Harmony, Figure::Broken, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, broken chords", Role::Harmony, Figure::Broken, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Superhero", "Drama", "Underscore"}, 2, "", ""));
    w.push_back(WI("War", "Before dawn", "The cellos and basses hold, the violas sigh, a distant snare taps slowly, the horns hold far away: the morning of the battle.", {
        WL("Low", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Sighs", "Violas, sighs", Role::Harmony, Figure::Sighs, q2, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Snare", "Snare, slow and distant", Role::Rhythm, Figure::Pulse, q4, {Sn}, 1, 0, Art::Auto, 2, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.4f, {"War", "Drama", "Underscore"}, 2, "", ""));
    w.push_back(WI("War", "Charge", "The strings gallop, all the brass blaze, the timpani and bass drum pound, the cymbals crash: over the top.", {
        WL("Gallop", "Strings, a gallop", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Brass", "Horns, trumpets, trombones", Role::Pad, Figure::Sustain, Au, {Hn, Tp, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos, basses, tuba", Role::Bass, Figure::Ostinato, q8, {Vc, Cb, Tu}, 4, 0, Art::Spiccato, 15, {}, 0, 0),
        WL("Drums", "Timpani and bass drum", Role::Rhythm, Figure::Hits, q8, {Ti, Bd}, 4, 0, Art::Auto, 5, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {"piatti"}, 0, 0)}, 0.95f, 0.95f, {"War", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("Holiday", "Christmas morning", "The glockenspiel and celesta turn, the strings pulse lightly, the sleigh bells ring, the horns hold warm: presents under the tree.", {
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q16, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, light eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Bells", "Sleigh bells", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"sleighbells"}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.55f, 0.7f, {"Holiday", "Animation", "Drama"}, 3, "", ""));
    w.push_back(WI("Holiday", "Ice skating", "The strings sway in a waltz, the glockenspiel and harp glide, the flutes turn: circles on the frozen pond.", {
        WL("Waltz", "Strings, waltz", Role::Harmony, Figure::Waltz, Au, {V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glide", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.45f, 0.6f, {"Holiday", "Romance", "Animation"}, 2, "", "3/4"));
}
__attribute__((noinline)) static void written18(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Animation", "Morning in the meadow", "The flutes and clarinets turn, the pizzicato strings bounce lightly, the harp ripples, the triangle rings: bunnies and sunshine.", {
        WL("Winds", "Flutes and clarinets, turning", Role::Harmony, Figure::Turns, q8, {Fl, Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Triangle", "Triangle", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"triangle"}, 0, 0)}, 0.4f, 0.65f, {"Animation", "Comedy", "Documentary"}, 2, "", ""));
    w.push_back(WI("Animation", "Chase through the house", "The violins race up and down the key, the xylophone chatters, the tuba bounces, the woodblocks rattle: round and round the kitchen.", {
        WL("Race", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Xylo", "Xylophone, turning", Role::Harmony, Figure::Turns, q16, {}, 2, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Tuba", "Tuba bounces", Role::Bass, Figure::Pulse, q8, {Tu}, 3, 0, Art::Staccato, 6, {}, 0, 0),
        WL("Wood", "Woodblocks", Role::Rhythm, Figure::Ostinato, q16, {}, 2, 0, Art::Auto, 4, {"woodblocks"}, 0, 0)}, 0.75f, 0.85f, {"Animation", "Comedy", "Action"}, 4, "", ""));
    w.push_back(WI("Games", "Shop music", "The marimba and pizzicato strings play a relaxed cell, the clarinet turns, the basses walk: come in, take a look.", {
        WL("Marimba", "Marimba, a cell", Role::Harmony, Figure::ArpPedal, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Broken, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Walk", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Games", "Comedy", "Underscore"}, 2, "", ""));
    w.push_back(WI("Games", "Ice cave", "The celesta and harp fall through the key, the violins hold in harmonics, the chimes drift, the basses hold low: frozen and glittering.", {
        WL("Celesta", "Celesta, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Chimes", "Wind chimes", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"chimes"}, 0, 0),
        WL("Low", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Games", "Fantasy", "Underscore"}, 1, "", ""));
    w.push_back(WI("Games", "Lava level", "The cellos and basses pound pedal sixteenths, the low brass swell, the toms roll, the violins tremble high: the floor is lava.", {
        WL("Pound", "Cellos and basses", Role::Bass, Figure::Ostinato, q16, {Vc, Cb}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Brass", "Trombones and tuba swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 3, {}, 0, 0),
        WL("Tremble", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 3, 1, Art::Tremolo, 0, {}, 0, 0)}, 0.85f, 0.9f, {"Games", "Action", "Fantasy"}, 5, "", ""));
    w.push_back(WI("Comedy", "Sneaky snack", "Pizzicato cellos tiptoe, the bassoon holds a low note, the clarinet plays sly turns, the woodblock ticks: just one cookie.", {
        WL("Tiptoe", "Cellos pizzicato", Role::Bass, Figure::Pulse, q4, {Vc}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Bassoon", "Bassoon holds", Role::Pad, Figure::Sustain, Au, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sly turns", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Tick", "Woodblock", Role::Rhythm, Figure::Pulse, q4, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0)}, 0.3f, 0.5f, {"Comedy", "Animation"}, 1, "", ""));
    w.push_back(WI("Comedy", "Grand entrance (silly)", "The trumpets hold a fanfare chord, the tuba stomps, the snare rolls, the cymbals crash too early: ta-daaa.", {
        WL("Trumpets", "Trumpets hold", Role::Pad, Figure::Sustain, Au, {Tp}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Tuba", "Tuba stomps", Role::Bass, Figure::Pulse, q4, {Tu}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Roll", "Snare roll", Role::Rhythm, Figure::Tremolo, Au, {Sn}, 2, 0, Art::Roll, 0, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, q8, {Cy}, 2, 0, Art::Auto, 7, {"piatti"}, 0, 0)}, 0.65f, 0.6f, {"Comedy", "Animation", "Holiday"}, 3, "", ""));
    w.push_back(WI("Moving", "Weaving strings", "Violins turn round the chord in sixteenths, the violas fall in thirds, the cellos wave slowly, the basses hold: a tapestry from one chord.", {
        WL("Turns", "Violins, turns in sixteenths", Role::Harmony, Figure::Turns, q16, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Falls", "Violas, falling thirds", Role::Harmony, Figure::Cascade, q8, {Va}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Wave", "Cellos, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {Vc}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.85f, {"Drama", "Documentary", "Period"}, 3, "", ""));
    w.push_back(WI("Moving", "Bells of the city", "The tubular bells and horns sigh in slow suspensions, the strings wave through the key, the timpani rolls: a celebration.", {
        WL("Sighs", "Horns, suspensions", Role::Harmony, Figure::Sighs, q2, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bells", "Tubular bells", Role::Rhythm, Figure::Hits, q4, {}, 2, 0, Art::Auto, 2, {"tubularbells"}, 0, 0),
        WL("Wave", "Strings, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2, Va}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0)}, 0.65f, 0.7f, {"Holiday", "Inspirational", "Period"}, 4, "", ""));
    w.push_back(WI("Moving", "Nightfall", "The violas and clarinets fall slowly in thirds, the horns sigh, the cellos and basses hold: the light going.", {
        WL("Falls", "Violas and clarinets, falling thirds", Role::Harmony, Figure::Cascade, q4, {Va, Cl}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Underscore", "Drama", "Documentary"}, 1, "", ""));
    w.push_back(WI("Moving", "Cogwheels", "The pizzicato violins and violas turn in sixteenths, the bassoons wave in eighths, the col legno cellos tick: a machine with a heart.", {
        WL("Turns", "Violins and violas pizzicato, turns", Role::Harmony, Figure::Turns, q16, {V1, V2, Va}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Bassoons", "Bassoons, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Bn}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Tick", "Cellos col legno", Role::Harmony, Figure::Pulse, q8, {Vc}, 1, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.55f, 0.85f, {"Comedy", "Animation", "Sci-fi"}, 3, "", ""));
    w.push_back(WI("Moving", "Heroic ascent", "The trumpets and horns sigh in big suspensions, the strings run up and down the scale in sixteenths, the low brass and timpani drive: a summit in sight.", {
        WL("Brass", "Trumpets and horns, suspensions", Role::Harmony, Figure::Sighs, q2, {Tp, Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Run", "Strings, the scale in sixteenths", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Low", "Trombones, tuba, basses", Role::Bass, Figure::Pulse, q8, {Tb, Tu, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, q8, {Ti}, 4, 0, Art::Auto, 5, {}, 0, 0)}, 0.9f, 0.9f, {"Adventure", "Superhero", "Trailer"}, 5, "", ""));
    w.push_back(WI("Moving", "Rainy window", "The piano falls in thirds, the harp turns slowly, the cellos hold: drops running down the glass.", {
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, slow turns", Role::Harmony, Figure::Turns, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.5f, {"Underscore", "Drama", "Romance"}, 1, "", ""));
    w.push_back(WI("Moving", "Enchanted clock", "The celesta and glockenspiel turn in sixteenths, the pizzicato strings tick, the bassoon waves: midnight in the toy shop.", {
        WL("Celesta", "Celesta, turns", Role::Harmony, Figure::Turns, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, turns", Role::Harmony, Figure::Turns, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Bassoon", "Bassoon, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.8f, {"Fantasy", "Holiday", "Animation"}, 2, "", ""));
    w.push_back(WI("Moving", "Grief and grace", "The violins sigh, the violas turn, the horn holds, the cellos sing a slow scale below: loss with light in it.", {
        WL("Sighs", "Violins, sighs", Role::Harmony, Figure::Sighs, q4, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Turns", "Violas, turning", Role::Harmony, Figure::Turns, q8, {Va}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Scale", "Cellos, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {Vc}, 1, -1, Art::Legato, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Drama", "War", "Underscore"}, 2, "", ""));
    w.push_back(WI("Moving", "Swirling sands", "The violas and cellos turn in sixteenth triplets, the oboe sighs, the toms and frame drums beat softly: wind across the dunes.", {
        WL("Swirl", "Violas and cellos, turns", Role::Harmony, Figure::Turns, q16t, {Va, Vc}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Oboe", "Oboe, sighs", Role::Harmony, Figure::Sighs, q4, {Ob}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, soft", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 4, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.75f, {"Adventure", "Documentary", "Fantasy"}, 3, "", ""));
    w.push_back(WI("Moving", "Star map", "The harp waves up and down the key, the vibraphone falls in thirds, the synth slot holds, the basses hold low: navigating the galaxy.", {
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, falling thirds", Role::Harmony, Figure::Cascade, q8, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Synth", "Synth slot holds", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.65f, {"Sci-fi", "Fantasy", "Documentary"}, 2, "", ""));
    w.push_back(WI("Moving", "Restless sea", "The violins and violas wave up and down the key in sixteenths, the cellos and basses roll in tremolo, the horns swell: open water.", {
        WL("Waves", "Violins and violas, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Roll", "Cellos and basses, tremolo", Role::Bass, Figure::Tremolo, Au, {Vc, Cb}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.7f, 0.85f, {"Adventure", "Documentary", "Drama"}, 4, "", ""));
    w.push_back(WI("Moving", "Little prayers", "The flute and clarinet sigh in turn, the harp turns, the violas hold: quiet hope.", {
        WL("Flute", "Flute, sighs", Role::Harmony, Figure::Sighs, q4, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs an octave down", Role::Harmony, Figure::Sighs, q2, {Cl}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.5f, {"Drama", "Underscore", "Holiday"}, 1, "", ""));
    w.push_back(WI("Lead", "Lead: violins and flutes in octaves", "The violins play your tune, the flutes an octave above: bright and singing.", {
        WL("Violins", "Violins, your tune", Role::Melody, Figure::Line, Au, {V1, V2}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Flutes", "Flutes, an octave above", Role::Melody, Figure::Line, Au, {Fl}, 2, 1, Art::Legato, 0, {}, 0, 0)}, 0.55f, 0.4f, {"Romance", "Fantasy", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Lead", "Lead: horn solo", "A single horn plays your tune: warm, noble, outdoors.", {
        WL("Tune", "Horn, your tune", Role::Melody, Figure::Line, Au, {Hn}, 2, 0, Art::Legato, 0, {}, 0, 0)}, 0.45f, 0.3f, {"Western", "Adventure", "Drama"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: trombone solo", "A trombone plays your tune: dignified, a little sad.", {
        WL("Tune", "Trombone, your tune", Role::Melody, Figure::Line, Au, {Tb}, 2, 0, Art::Legato, 0, {}, 0, 0)}, 0.4f, 0.3f, {"Drama", "War", "Period"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: violas alone", "The violas play your tune: dark, intimate, unexpected.", {
        WL("Tune", "Violas, your tune", Role::Melody, Figure::Line, Au, {Va}, 2, 0, Art::Legato, 0, {}, 0, 0)}, 0.35f, 0.3f, {"Drama", "Mystery", "Underscore"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: clarinet and flute in octaves", "The clarinet plays your tune, the flute an octave higher: woody and clear.", {
        WL("Clarinet", "Clarinet, your tune", Role::Melody, Figure::Line, Au, {Cl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Flute", "Flute, an octave up", Role::Melody, Figure::Line, Au, {Fl}, 1, 1, Art::Legato, 0, {}, 0, 0)}, 0.4f, 0.35f, {"Documentary", "Animation", "Romance"}, 2, "", ""));
}
__attribute__((noinline)) static void written19(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Lead", "Lead: strings unison", "All the strings play your tune in octaves: the biggest string melody.", {
        WL("Violins", "Violins, your tune", Role::Melody, Figure::Line, Au, {V1, V2}, 4, 0, Art::Legato, 0, {}, 0, 0),
        WL("Violas", "Violas, an octave below", Role::Melody, Figure::Line, Au, {Va}, 4, -1, Art::Legato, 0, {}, 0, 0),
        WL("Cellos", "Cellos, two octaves below", Role::Melody, Figure::Line, Au, {Vc}, 4, -2, Art::Legato, 0, {}, 0, 0)}, 0.8f, 0.4f, {"Drama", "Trailer", "Romance"}, 5, "", ""));
    w.push_back(WI("Lead", "Lead: piano with harp", "The piano plays your tune, the harp doubles it: gentle and clear.", {
        WL("Tune", "Piano, your tune", Role::Melody, Figure::Line, Au, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp doubles", Role::Colour, Figure::Line, Au, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.3f, {"Underscore", "Romance", "Drama"}, 2, "", ""));
    w.push_back(WI("Lead", "Lead: oboe and second oboe-like clarinet", "The oboe plays your tune, the clarinet a sixth below: sweet harmony.", {
        WL("Tune", "Oboe, your tune", Role::Melody, Figure::Line, Au, {Ob}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Below", "Clarinet, a sixth below", Role::SecondVoice, Figure::Line, Au, {Cl}, 1, 0, Art::Legato, 3, {}, 0, 0)}, 0.4f, 0.35f, {"Romance", "Period", "Holiday"}, 2, "", ""));
    w.push_back(WI("Percussion", "Taiko and shakers", "The toms play big taiko patterns, the shakers drive sixteenths, the bass drum on 1: power with motion.", {
        WL("Taiko", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 4, 0, Art::Auto, 5, {}, 0, 0),
        WL("Shakers", "Shakers", Role::Rhythm, Figure::Pulse, q16, {}, 2, 0, Art::Auto, 0, {"shakers"}, 0, 0),
        WL("Kick", "Bass drum on 1", Role::Rhythm, Figure::Hits, Au, {Bd}, 3, 0, Art::Auto, 1, {}, 0, 0)}, 0.8f, 0.8f, {"Action", "Games", "Documentary"}, 4, "", ""));
    w.push_back(WI("Percussion", "Cymbal waves", "The suspended cymbal and sizzle swell in turn, the tam-tam on the bar: washes of sound.", {
        WL("Swell", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0),
        WL("Sizzle", "Sizzle cymbal", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"sizzle"}, 0, 0),
        WL("Tam-tam", "Tam-tam on 1", Role::Rhythm, Figure::Hits, Au, {}, 2, 0, Art::Auto, 1, {"tamtam"}, 0, 0)}, 0.4f, 0.4f, {"Trailer", "Fantasy", "Sci-fi"}, 2, "", ""));
    w.push_back(WI("Percussion", "March of toys", "The snare and woodblocks play a tiny march, the triangle rings, the bass drum on 1: a toy parade.", {
        WL("Snare", "Snare, a light march", Role::Rhythm, Figure::Ostinato, q16, {Sn}, 1, 0, Art::Auto, 15, {}, 0, 0),
        WL("Wood", "Woodblocks", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0),
        WL("Triangle", "Triangle on 1", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"triangle"}, 0, 0),
        WL("Kick", "Bass drum on 1", Role::Rhythm, Figure::Hits, Au, {Bd}, 1, 0, Art::Auto, 1, {}, 0, 0)}, 0.45f, 0.55f, {"Holiday", "Animation", "Comedy"}, 2, "", ""));
    w.push_back(WI("Percussion", "Thunder drums", "The timpani, bass drum and toms roll and crash in turn, the gong on the bar: a storm breaking.", {
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 4, 0, Art::Roll, 0, {}, 0, 0),
        WL("Drums", "Bass drum and toms", Role::Rhythm, Figure::Hits, q8, {Bd, Tm}, 4, 0, Art::Auto, 8, {}, 0, 0),
        WL("Gong", "Gong on 1", Role::Rhythm, Figure::Hits, Au, {}, 3, 0, Art::Auto, 1, {"gong"}, 0, 0)}, 0.95f, 0.7f, {"Trailer", "Fantasy", "War"}, 5, "", ""));
    w.push_back(WI("Percussion", "Afro-Cuban groove", "The timbales, cowbell and claves play the cinquillo, the toms answer, the shakers keep sixteenths: a warm, rolling groove.", {
        WL("Bells", "Cowbell and claves, cinquillo", Role::Rhythm, Figure::Pulse, q16, {}, 2, 0, Art::Auto, 0, {"cowbell", "claves"}, 1, 0),
        WL("Timbales", "Timbales", Role::Rhythm, Figure::Hits, q8, {}, 2, 0, Art::Auto, 13, {"timbales"}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Pulse, q16, {Tm}, 2, 0, Art::Auto, 0, {}, 12, 0),
        WL("Shakers", "Shakers", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.65f, 0.8f, {"Comedy", "Crime", "Documentary"}, 3, "", ""));
    w.push_back(WI("Underscore", "Grey morning", "The violins hold sul tasto, the piano plays a slow falling cell, the cellos hold: an ordinary, heavy day.", {
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Piano", "Piano, a falling cell", Role::Harmony, Figure::ArpDown, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "Warm resolve", "The horns hold, the violas and cellos rock in slow eighths, the harp drops a note now and then: decided, calm.", {
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Rock", "Violas and cellos, slow eighths", Role::Harmony, Figure::Ostinato, q8, {Va, Vc}, 1, 0, Art::Legato, 5, {}, 0, 0),
        WL("Harp", "Harp, a note now and then", Role::Harmony, Figure::ArpRandom, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Underscore", "Drama", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Underscore", "Behind closed doors", "The violas tremble softly, the bass clarinet holds, the piano marks single low notes: whispers in the next room.", {
        WL("Tremble", "Violas, soft tremolo", Role::Pad, Figure::Tremolo, Au, {Va}, 1, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Low", "Bass clarinet", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"bassclarinet"}, 0, 0),
        WL("Piano", "Piano, low notes", Role::Harmony, Figure::Hits, Au, {Pn1}, 1, -1, Art::Auto, 6, {}, 0, 0)}, 0.25f, 0.4f, {"Underscore", "Suspense", "Crime"}, 1, "", ""));
    w.push_back(WI("Drama", "Pages turning", "The harp and celesta turn gently, the strings hold, the clarinet sighs: a life told in chapters.", {
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q4, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q2, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Drama", "Documentary", "Period"}, 2, "", ""));
    w.push_back(WI("Drama", "Rising tide", "The strings pulse in eighths that grow, the horns swell, the cellos and basses climb the scale slowly: it can't be stopped.", {
        WL("Pulse", "Violins and violas, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Climb", "Cellos, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {Vc}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.65f, 0.75f, {"Drama", "Inspirational", "Trailer"}, 4, "", ""));
    w.push_back(WI("Romance", "Paper hearts", "The pizzicato violins pluck a gentle waltz, the flute turns, the harp ripples: a shy first love.", {
        WL("Waltz", "Violins pizzicato, waltz", Role::Harmony, Figure::Waltz, Au, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Flute", "Flute, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos pluck", Role::Bass, Figure::Pulse, q4, {Vc}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Romance", "Animation", "Comedy"}, 1, "", "3/4"));
    w.push_back(WI("Action", "Rooftop standoff", "The cellos and basses hold a pedal, the violins tick in sixteenths, the brass hold quietly, the bass drum beats slowly: guns drawn.", {
        WL("Pedal", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tick", "Violins, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Horns and trombones hold", Role::Pad, Figure::Sustain, Au, {Hn, Tb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drum", "Bass drum", Role::Rhythm, Figure::Hits, q8, {Bd}, 2, 0, Art::Auto, 2, {}, 0, 0)}, 0.55f, 0.65f, {"Action", "Crime", "Western"}, 3, "", ""));
    w.push_back(WI("Underscore", "Fading light", "The violins hold and slowly fade, the harp drops single notes, the cellos hold: the end of a long day.", {
        WL("Violins", "Violins hold", Role::Pad, Figure::Swell, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Harp", "Harp, single notes", Role::Harmony, Figure::ArpRandom, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.15f, 0.35f, {"Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "Thin ice", "The violins tremble softly sul ponticello, the pizzicato cellos step, the clarinet holds low: careful, careful.", {
        WL("Tremble", "Violins sul ponticello", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Steps", "Cellos pizzicato", Role::Bass, Figure::Pulse, q4, {Vc}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet holds low", Role::Pad, Figure::Sustain, Au, {Cl}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Underscore", "Suspense", "Comedy"}, 1, "", ""));
    w.push_back(WI("Underscore", "Sunlit room", "The piano rings a gentle cell, the violins hold, the flute turns now and then: a quiet afternoon.", {
        WL("Piano", "Piano, a gentle cell", Role::Harmony, Figure::ArpPedal, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Flute", "Flute, turning", Role::Harmony, Figure::Turns, q4, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.45f, {"Underscore", "Romance", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "Restless night", "The violas rock in slow eighths, the violins hold a thin high note, the bassoon holds low: can't sleep.", {
        WL("Rock", "Violas, slow eighths", Role::Harmony, Figure::Ostinato, q8, {Va}, 1, 0, Art::Legato, 5, {}, 0, 0),
        WL("High", "Violins, thin", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::SulTasto, 0, {}, 0, 0),
        WL("Low", "Bassoon", Role::Bass, Figure::Sustain, Au, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.5f, {"Underscore", "Drama", "Suspense"}, 1, "", ""));
    w.push_back(WI("Underscore", "Gentle drive", "The pizzicato violins and violas pulse in eighths, the cellos hold, the horn holds far away: on the road, no hurry.", {
        WL("Pulse", "Violins and violas pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Underscore", "Documentary", "Drama"}, 2, "", ""));
    w.push_back(WI("Drama", "The argument", "The cellos and violas pulse in agitated sixteenths, the violins stab off the beat, the basses hold: voices rising.", {
        WL("Agitated", "Violas and cellos, sixteenths", Role::Harmony, Figure::Pulse, q16, {Va, Vc}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Stabs", "Violins, off-beats", Role::Rhythm, Figure::Hits, q8, {V1, V2}, 2, 0, Art::Marcato, 15, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.75f, {"Drama", "Suspense"}, 3, "", ""));
    w.push_back(WI("Drama", "Aftermath", "The strings hold low and wide, the horn sighs, the timpani rolls very softly: what's left after.", {
        WL("Strings", "Strings hold low", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.4f, {"Drama", "War", "Underscore"}, 1, "", ""));
    w.push_back(WI("Drama", "First day", "The piano plays a rising cell, the pizzicato strings pluck lightly, the clarinet turns: nervous and hopeful.", {
        WL("Piano", "Piano, a rising cell", Role::Harmony, Figure::ArpUp, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Drama", "Comedy", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Drama", "Old friends", "The clarinet and bassoon turn warmly, the strings hold, the harp rolls: laughter and memories.", {
        WL("Winds", "Clarinet and bassoon, turning", Role::Harmony, Figure::Turns, q8, {Cl, Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, up", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Drama", "Comedy", "Romance"}, 2, "", ""));
}
__attribute__((noinline)) static void written20(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Drama", "The phone call", "Violins hold a high note, the violas pulse softly, the piano drops a single low note: bad news.", {
        WL("High", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Violas, soft quarters", Role::Harmony, Figure::Pulse, q4, {Va}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Piano", "Piano, a low note", Role::Harmony, Figure::Hits, Au, {Pn1}, 1, -1, Art::Auto, 1, {}, 0, 0)}, 0.3f, 0.4f, {"Drama", "Suspense", "Underscore"}, 2, "", ""));
    w.push_back(WI("Suspense", "Shadows on the wall", "Cellos and basses slide in slow sighs, the violins tick col legno, the harp plucks low: something moving outside.", {
        WL("Slide", "Cellos and basses, sighs", Role::Harmony, Figure::Sighs, q4, {Vc, Cb}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::ColLegno, 3, {}, 0, 0),
        WL("Harp", "Harp, low", Role::Harmony, Figure::ArpRandom, q4, {Hp}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Suspense", "Horror", "Mystery"}, 2, "", ""));
    w.push_back(WI("Suspense", "The ransom", "The low strings pulse in eighths, the piano repeats a cell, the horns hold muted: tick, tock, pay up.", {
        WL("Pulse", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Piano", "Piano, a cell", Role::Harmony, Figure::ArpPedal, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns, muted", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Sordino, 0, {}, 0, 0)}, 0.5f, 0.65f, {"Suspense", "Crime", "Drama"}, 3, "", ""));
    w.push_back(WI("Suspense", "Hunted", "The violas and cellos turn nervously in sixteenths, the bass drum beats like a heart, the violins hold high: running out of places to hide.", {
        WL("Turns", "Violas and cellos", Role::Harmony, Figure::Turns, q16, {Va, Vc}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Heart", "Bass drum", Role::Rhythm, Figure::Hits, q8, {Bd}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("High", "Violins, high", Role::Pad, Figure::Sustain, Au, {V1, V2}, 2, 1, Art::SulPont, 0, {}, 0, 0)}, 0.6f, 0.75f, {"Suspense", "Action", "Horror"}, 3, "", ""));
    w.push_back(WI("Crime", "The getaway car", "The cellos and basses pulse in a syncopated groove, the brass stab, the shakers and toms drive: floor it.", {
        WL("Groove", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Staccato, 5, {}, 0, 0),
        WL("Stabs", "Trumpets and trombones", Role::Rhythm, Figure::Hits, q8, {Tp, Tb}, 3, 0, Art::Staccato, 15, {}, 0, 0),
        WL("Toms", "Toms and shakers", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 2, 0, Art::Auto, 4, {"shakers"}, 0, 0)}, 0.75f, 0.8f, {"Crime", "Action", "Comedy"}, 4, "", ""));
    w.push_back(WI("Crime", "Precinct", "The synth slot pulses in quarters, the strings hold, the piano plays single notes, the snare brushes softly: the night shift.", {
        WL("Pulse", "Synth slot, quarters", Role::Harmony, Figure::Pulse, q4, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, single notes", Role::Harmony, Figure::ArpRandom, q4, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Brush", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0)}, 0.35f, 0.5f, {"Crime", "Underscore", "Drama"}, 2, "", ""));
    w.push_back(WI("Crime", "Casino", "The vibraphone and pizzicato basses swing, the muted horns hold, the brushes keep time: high stakes, low lights.", {
        WL("Vibes", "Vibraphone, broken chords", Role::Harmony, Figure::Broken, q8, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Walk", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Horns", "Horns, muted", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Brush", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0)}, 0.45f, 0.6f, {"Crime", "Comedy", "Period"}, 2, "", ""));
    w.push_back(WI("Fantasy", "Moonlit forest", "The flutes and violins hold in harmonics, the harp turns, the clarinet sighs, the cellos hold: silver light between the trees.", {
        WL("Air", "Flutes and violins, harmonics", Role::Pad, Figure::Sustain, Au, {Fl, V1}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.5f, {"Fantasy", "Underscore", "Romance"}, 1, "", ""));
    w.push_back(WI("Fantasy", "Griffin's nest", "The horns hold high, the violins wave through the key in sixteenths, the harp sweeps, the timpani rolls: wings in the cliffs.", {
        WL("Horns", "Horns hold high", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 1, Art::Auto, 0, {}, 0, 0),
        WL("Wave", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, sweeping", Role::Harmony, Figure::ArpUpDown, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.7f, 0.8f, {"Fantasy", "Adventure", "Games"}, 4, "", ""));
    w.push_back(WI("Fantasy", "Cursed kingdom", "The low brass hold dark chords, the strings tremble, the bassoons turn, the tam-tam swells: the land is dying.", {
        WL("Brass", "Trombones and tuba hold", Role::Pad, Figure::Sustain, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tremble", "Strings tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2, Va}, 2, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Bassoons", "Bassoons, turning", Role::Harmony, Figure::Turns, q8, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tam-tam", "Tam-tam", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"tamtam"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.6f, {"Fantasy", "Horror", "Drama"}, 3, "", ""));
    w.push_back(WI("Fantasy", "Fairy court", "The harp, celesta and pizzicato violins play quick broken chords, the flutes turn, the triangle rings: a tiny royal dance.", {
        WL("Harp", "Harp, broken chords", Role::Harmony, Figure::Broken, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, broken chords", Role::Harmony, Figure::Broken, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q16, {Fl}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Triangle", "Triangle", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"triangle"}, 0, 0)}, 0.45f, 0.75f, {"Fantasy", "Animation", "Comedy"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Bridge of the ship", "The synth slot holds, the violins pulse quietly in eighths, the horns hold far away, the cellos hold: on course.", {
        WL("Synth", "Synth slot holds", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Violins, quiet eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Sci-fi", "Underscore", "Adventure"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Alien jungle", "The marimba and pizzicato strings play random notes, the synth slot swells, the toms tick, the flutes sigh: strange life everywhere.", {
        WL("Marimba", "Marimba, random notes", Role::Harmony, Figure::ArpRandom, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::ArpRandom, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Synth", "Synth slot swells", Role::Pad, Figure::Swell, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 10, {}, 0, 0),
        WL("Flutes", "Flutes, sighs", Role::Harmony, Figure::Sighs, q4, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.7f, {"Sci-fi", "Fantasy", "Documentary"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Hyperdrive", "The violins and synth slot race in sixteenth triplets, the low brass swell, the cellos and basses pound, the cymbal washes: jump to light speed.", {
        WL("Race", "Violins and synth slot", Role::Harmony, Figure::ScaleWave, q16t, {V1, V2, Fr1}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pound", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Wash", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 3, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.9f, 0.9f, {"Sci-fi", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("Sci-fi", "Abandoned station", "The violins hold sul ponticello, the synth slot pulses slowly, the chimes drift, the basses hold low: nobody answers.", {
        WL("Glass", "Violins sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Pulse", "Synth slot, half notes", Role::Harmony, Figure::Pulse, q2, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Chimes", "Wind chimes", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"chimes"}, 0, 0),
        WL("Low", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.4f, {"Sci-fi", "Horror", "Suspense"}, 1, "", ""));
    w.push_back(WI("Games", "Character select", "The strings pulse in eighths, the horns hold, the timpani marks the bar, the harp sweeps: choose your hero.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani on 1", Role::Rhythm, Figure::Hits, Au, {Ti}, 2, 0, Art::Auto, 1, {}, 0, 0),
        WL("Harp", "Harp, sweeping", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.7f, {"Games", "Adventure", "Fantasy"}, 3, "", ""));
    w.push_back(WI("Games", "Sneaking guards", "The pizzicato basses tiptoe, the clarinets turn, the violins hold col legno ticks, the woodblock taps: don't get spotted.", {
        WL("Tiptoe", "Basses pizzicato", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::ColLegno, 3, {}, 0, 0),
        WL("Wood", "Woodblock", Role::Rhythm, Figure::Pulse, q4, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0)}, 0.35f, 0.55f, {"Games", "Comedy", "Suspense"}, 2, "", ""));
    w.push_back(WI("Games", "Underwater ruins", "The harp and celesta wave slowly through the key, the violins hold flautando, the basses hold low: ancient and blue.", {
        WL("Harp", "Harp, a slow wave", Role::Harmony, Figure::ScaleWave, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Air", "Violins flautando", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Flautando, 0, {}, 0, 0),
        WL("Low", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Games", "Fantasy", "Underscore"}, 1, "", ""));
    w.push_back(WI("Games", "Arena", "The strings drive pedal sixteenths, the brass stab in 3+3+2, the toms and bass drum pound, the cymbals crash: fight!", {
        WL("Drive", "Strings, pedal sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Brass", "Horns and trombones, 3+3+2", Role::Rhythm, Figure::Hits, q8, {Hn, Tb}, 4, 0, Art::Marcato, 5, {}, 0, 0),
        WL("Drums", "Toms and bass drum", Role::Rhythm, Figure::Hits, q8, {Tm, Bd}, 4, 0, Art::Auto, 5, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0)}, 0.95f, 0.95f, {"Games", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("Adventure", "River rapids", "The strings run up and down the key in sixteenths, the horns swell, the toms drive, the cellos pulse: white water ahead.", {
        WL("Run", "Strings, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 2, 0, Art::Auto, 3, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.8f, 0.85f, {"Adventure", "Action", "Documentary"}, 4, "", ""));
    w.push_back(WI("Adventure", "Base camp", "The horns hold warmly, the strings pulse in slow quarters, the harp turns, the shaker ticks: rest before the climb.", {
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, quarters", Role::Harmony, Figure::Pulse, q4, {V2, Va}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Shaker", "Shaker", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.5f, {"Adventure", "Documentary", "Underscore"}, 2, "", ""));
    w.push_back(WI("Adventure", "Lost city found", "The brass hold a bright chord, the strings and harp sweep up the key, the timpani rolls, the cymbal crashes: there it is.", {
        WL("Brass", "Trumpets, horns, trombones", Role::Pad, Figure::Sustain, Au, {Tp, Hn, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Sweep", "Strings and harp, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Hp}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {"piatti"}, 0, 0),
        WL("Bass", "Cellos, basses, tuba", Role::Bass, Figure::Sustain, Au, {Vc, Cb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.8f, {"Adventure", "Fantasy", "Inspirational"}, 5, "", ""));
    w.push_back(WI("Horror", "Static", "The violins and violas tremble sul ponticello, the synth slot drones, the basses hold very low: a signal from the other side.", {
        WL("Tremble", "Violins and violas sul ponticello", Role::Pad, Figure::Tremolo, Au, {V1, V2, Va}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Drone", "Synth slot", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.45f, {"Horror", "Sci-fi", "Suspense"}, 2, "", ""));
    w.push_back(WI("Horror", "Doll's eyes", "The celesta repeats a slow cell, the violins sigh in harmonics, a soft tom beats once in a while: it moved.", {
        WL("Celesta", "Celesta, a slow cell", Role::Harmony, Figure::ArpPedal, q4, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Sighs", "Violins, harmonics", Role::Harmony, Figure::Sighs, q2, {V1}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Tom", "Low tom", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 8, {}, 0, 0)}, 0.25f, 0.4f, {"Horror", "Mystery"}, 1, "", ""));
}
__attribute__((noinline)) static void written21(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Horror", "Basement", "The cellos and basses pulse slowly in the low register, the bassoons hold, the violins hold a high cluster-like note: don't go down there.", {
        WL("Pulse", "Cellos and basses, quarters", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, -1, Art::Portato, 0, {}, 0, 0),
        WL("Bassoons", "Bassoons hold", Role::Pad, Figure::Sustain, Au, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins, high", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::SulPont, 0, {}, 0, 0)}, 0.35f, 0.45f, {"Horror", "Suspense"}, 2, "", ""));
    w.push_back(WI("Horror", "The awakening", "The low brass swell slowly, the strings tremble louder and louder, the bass drum hits every bar, the gong rolls: it rises.", {
        WL("Brass", "Trombones and tuba swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tremble", "Strings tremolo swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Hit", "Bass drum on 1", Role::Rhythm, Figure::Hits, Au, {Bd}, 3, 0, Art::Auto, 1, {}, 0, 0),
        WL("Gong", "Gong", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"gong"}, 0, 0)}, 0.75f, 0.7f, {"Horror", "Trailer", "Fantasy"}, 4, "", ""));
    w.push_back(WI("Sci-fi", "Satellite", "The synth slot pulses in eighths, the harp and celesta turn slowly, the violins hold high: drifting above the earth.", {
        WL("Pulse", "Synth slot, eighths", Role::Harmony, Figure::Pulse, q8, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q4, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Sci-fi", "Documentary", "Underscore"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Cyborg", "The cellos and synth slot pound pedal sixteenths, the trombones stab, the anvil and bass drum hit: half human, all power.", {
        WL("Pound", "Cellos and synth slot", Role::Harmony, Figure::Ostinato, q16, {Vc, Fr1}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Stabs", "Trombones", Role::Rhythm, Figure::Hits, q8, {Tb}, 4, 0, Art::Marcato, 13, {}, 0, 0),
        WL("Hits", "Bass drum and anvil", Role::Rhythm, Figure::Hits, q8, {Bd}, 3, 0, Art::Auto, 13, {"anvil"}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Sci-fi", "Action", "Superhero"}, 5, "", ""));
    w.push_back(WI("Sci-fi", "Cryosleep", "The violins hold in harmonics, the piano plays a slow falling cell, the synth slot holds, the basses hold low: years go by.", {
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Piano", "Piano, a falling cell", Role::Harmony, Figure::ArpDown, q4, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Synth", "Synth slot holds", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.15f, 0.35f, {"Sci-fi", "Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("War", "Supply lines", "The cellos and basses march, the horns hold, the violas pulse, the field drum keeps time: the long work of war.", {
        WL("March", "Cellos and basses", Role::Bass, Figure::March, q4, {Vc, Cb}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Violas, eighths", Role::Harmony, Figure::Pulse, q8, {Va}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Drum", "Field drum", Role::Rhythm, Figure::Ostinato, q16, {}, 1, 0, Art::Auto, 15, {"fielddrum"}, 0, 0)}, 0.55f, 0.6f, {"War", "Period", "Drama"}, 3, "", ""));
    w.push_back(WI("War", "Resistance", "The strings pulse urgently in sixteenths, the low brass hold, the toms beat, the violins climb the key: we fight on.", {
        WL("Pulse", "Violas and cellos, sixteenths", Role::Harmony, Figure::Pulse, q16, {Va, Vc}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba hold", Role::Pad, Figure::Sustain, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 5, {}, 0, 0),
        WL("Climb", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.75f, 0.85f, {"War", "Action", "Drama"}, 4, "", ""));
    w.push_back(WI("War", "Memorial", "The strings hold a slow, warm chord, the horns sigh, the tubular bells ring once a bar: names on a stone.", {
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va, Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bells", "Tubular bells", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"tubularbells"}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.4f, {"War", "Drama", "Underscore"}, 2, "", ""));
    w.push_back(WI("Superhero", "Rooftop vigil", "The strings hold, the horn holds a hint of a theme, the harp turns, the cellos pulse slowly: watching over the city.", {
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Cellos, quarters", Role::Bass, Figure::Pulse, q4, {Vc}, 1, 0, Art::Portato, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Superhero", "Drama", "Underscore"}, 2, "", ""));
    w.push_back(WI("Superhero", "Suit up", "The strings drive in sixteenths, the brass swell, the anvil and toms hit, the timpani rolls: armour on.", {
        WL("Drive", "Strings, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Brass", "Horns and trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hits", "Toms and anvil", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 13, {"anvil"}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Superhero", "Action", "Sci-fi"}, 5, "", ""));
    w.push_back(WI("Superhero", "Comic book", "Pizzicato strings and xylophone bounce, the trumpets hold bright, the toms pop: pow, zap, kaboom.", {
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Xylo", "Xylophone, broken chords", Role::Harmony, Figure::Broken, q8, {}, 2, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Trumpets", "Trumpets hold", Role::Pad, Figure::Sustain, Au, {Tp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms pop", Role::Rhythm, Figure::Hits, q8, {Tm}, 2, 0, Art::Auto, 14, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.65f, 0.75f, {"Superhero", "Comedy", "Animation"}, 3, "", ""));
    w.push_back(WI("Romance", "Dinner by candlelight", "The harp ripples softly, the violins hold muted, the clarinet sighs, the cellos hold: a quiet dinner for two.", {
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins muted", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.5f, {"Romance", "Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("Romance", "Summer love", "The pizzicato strings pulse in warm eighths, the flutes turn, the vibraphone rings, the basses pluck: sunlight and laughter.", {
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.45f, 0.65f, {"Romance", "Comedy", "Holiday"}, 2, "", ""));
    w.push_back(WI("Romance", "Heartbreak", "The cellos sigh slowly, the violins hold a high thin line, the piano drops single notes: it's over.", {
        WL("Sighs", "Cellos, sighs", Role::Harmony, Figure::Sighs, q2, {Vc}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins, thin", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, single notes", Role::Harmony, Figure::ArpRandom, q4, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.4f, {"Romance", "Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Comedy", "Mischief afoot", "The pizzicato strings sneak in broken chords, the bassoon plays short notes, the glockenspiel winks: someone is up to something.", {
        WL("Pizz", "Strings pizzicato, broken chords", Role::Harmony, Figure::Broken, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Bassoon", "Bassoon, short notes", Role::Bass, Figure::Pulse, q8, {Bn}, 1, 0, Art::Staccato, 6, {}, 0, 0),
        WL("Glock", "Glockenspiel, sighs", Role::Harmony, Figure::Sighs, q4, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Comedy", "Animation", "Mystery"}, 2, "", ""));
    w.push_back(WI("Comedy", "Wedding disaster", "The strings play a pompous march, the trumpets hold, the tuba stomps, the cymbals crash at the wrong moment: it's all going wrong.", {
        WL("March", "Violins and violas, a march", Role::Harmony, Figure::Pulse, q4, {V1, V2, Va}, 2, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Trumpets", "Trumpets hold", Role::Pad, Figure::Sustain, Au, {Tp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tuba", "Tuba stomps", Role::Bass, Figure::March, q4, {Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, q8, {Cy}, 2, 0, Art::Auto, 7, {"piatti"}, 0, 0)}, 0.65f, 0.7f, {"Comedy", "Holiday", "Period"}, 3, "", ""));
    w.push_back(WI("Animation", "Kite flying", "The flutes and violins wave up and down the key, the harp turns, the pizzicato cellos bounce: wind and string and sky.", {
        WL("Wave", "Flutes and violins, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Fl, V1}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bounce", "Cellos pizzicato", Role::Bass, Figure::Pulse, q8, {Vc}, 1, 0, Art::Pizzicato, 6, {}, 0, 0)}, 0.45f, 0.7f, {"Animation", "Inspirational", "Documentary"}, 2, "", ""));
    w.push_back(WI("Animation", "Robot friend", "The xylophone and pizzicato violins play a mechanical cell, the synth slot pulses, the bassoon plods: beep boop, best friends.", {
        WL("Xylo", "Xylophone, a cell", Role::Harmony, Figure::ArpPedal, q8, {}, 1, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Synth", "Synth slot, quarters", Role::Harmony, Figure::Pulse, q4, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bassoon", "Bassoon plods", Role::Bass, Figure::Pulse, q4, {Bn}, 1, 0, Art::Staccato, 0, {}, 0, 0)}, 0.45f, 0.7f, {"Animation", "Sci-fi", "Comedy"}, 2, "", ""));
    w.push_back(WI("Holiday", "Gift wrapping", "The celesta and glockenspiel play quick broken chords, the pizzicato strings tick, the triangle rings: ribbons and paper.", {
        WL("Celesta", "Celesta, broken chords", Role::Harmony, Figure::Broken, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, broken chords", Role::Harmony, Figure::Broken, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Triangle", "Triangle", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"triangle"}, 0, 0)}, 0.45f, 0.7f, {"Holiday", "Animation", "Comedy"}, 2, "", ""));
    w.push_back(WI("Holiday", "New Year's eve", "The strings pulse in bright eighths, the brass hold, the snare-less toms build, the cymbals crash on the bar: the countdown.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Horns and trumpets hold", Role::Pad, Figure::Sustain, Au, {Hn, Tp}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 2, 0, Art::Auto, 13, {}, 0, 0),
        WL("Crash", "Cymbals on 1", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.75f, 0.75f, {"Holiday", "Inspirational", "Drama"}, 4, "", ""));
    w.push_back(WI("Documentary", "Volcano", "The cellos and basses rumble in tremolo, the low brass swell, the timpani rolls, the violins hold a high tremolo: the earth opens.", {
        WL("Rumble", "Cellos and basses, tremolo", Role::Bass, Figure::Tremolo, Au, {Vc, Cb}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0),
        WL("High", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 2, 1, Art::Tremolo, 0, {}, 0, 0)}, 0.7f, 0.65f, {"Documentary", "Adventure", "Horror"}, 4, "", ""));
    w.push_back(WI("Documentary", "Coral reef", "The harp and celesta turn, the marimba plays random notes, the flutes wave, the violas hold: colour everywhere under the water.", {
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Marimba", "Marimba, random notes", Role::Harmony, Figure::ArpRandom, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Flutes", "Flutes, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.7f, {"Documentary", "Fantasy", "Animation"}, 2, "", ""));
    w.push_back(WI("Documentary", "Factory floor", "The col legno violins and woodblocks tick, the cellos pulse, the piano repeats a cell, the anvil rings: machines at work.", {
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Wood", "Woodblocks", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0),
        WL("Pulse", "Cellos, eighths", Role::Bass, Figure::Pulse, q8, {Vc}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Piano", "Piano, a cell", Role::Harmony, Figure::ArpPedal, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Anvil", "Anvil", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 2, {"anvil"}, 0, 0)}, 0.55f, 0.8f, {"Documentary", "Sci-fi", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Underscore", "Library hush", "The clarinet holds low, the violas turn very slowly, the harp drops a note now and then: quiet concentration.", {
        WL("Clarinet", "Clarinet holds low", Role::Pad, Figure::Sustain, Au, {Cl}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas, slow turns", Role::Harmony, Figure::Turns, q4, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, a note now and then", Role::Harmony, Figure::ArpRandom, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.15f, 0.35f, {"Underscore", "Mystery", "Drama"}, 1, "", ""));
}
__attribute__((noinline)) static void written22(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Underscore", "Open road", "The strings pulse in quiet eighths, the horn holds, the harp strums softly, the basses hold: miles of highway.", {
        WL("Pulse", "Strings, quiet eighths", Role::Harmony, Figure::Pulse, q8, {V2, Va}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Underscore", "Western", "Documentary"}, 2, "", ""));
    w.push_back(WI("Underscore", "Weight of it", "The cellos and basses hold low, the violins hold a soft dissonance-free chord high, the timpani breathes: heavy news, quietly.", {
        WL("Low", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Sordino, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0)}, 0.2f, 0.35f, {"Underscore", "Drama", "War"}, 1, "", ""));
    w.push_back(WI("Underscore", "Curious minds", "The pizzicato violins and marimba play a light cell, the clarinet turns, the cellos hold: wondering how it works.", {
        WL("Pizz", "Violins pizzicato, a cell", Role::Harmony, Figure::ArpPedal, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Marimba", "Marimba, a cell", Role::Harmony, Figure::ArpPedal, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.6f, {"Underscore", "Documentary", "Comedy"}, 2, "", ""));
    w.push_back(WI("Underscore", "Cold open", "The synth slot holds low, the violins hold in harmonics, a single piano note each bar: the first shot of a series.", {
        WL("Synth", "Synth slot holds low", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Piano", "Piano, one note a bar", Role::Harmony, Figure::Hits, Au, {Pn1}, 1, 0, Art::Auto, 1, {}, 0, 0)}, 0.15f, 0.3f, {"Underscore", "Crime", "Sci-fi"}, 1, "", ""));
    w.push_back(WI("Underscore", "Two worlds", "The violas wave slowly through the key, the cellos hold, the horn sighs far away: a meeting of cultures.", {
        WL("Violas", "Violas, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {Va}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Underscore", "Documentary", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "Undertow", "The cellos rock in sixteenths softly, the violins hold sul tasto, the bass clarinet holds: pulled under slowly.", {
        WL("Rock", "Cellos, soft sixteenths", Role::Harmony, Figure::Ostinato, q16, {Vc}, 1, 0, Art::Legato, 6, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Low", "Bass clarinet", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"bassclarinet"}, 0, 0)}, 0.3f, 0.6f, {"Underscore", "Suspense", "Drama"}, 2, "", ""));
    w.push_back(WI("Drama", "Small victories", "The pizzicato strings pulse, the clarinet turns, the horns hold warmly, the glockenspiel rings: a good day.", {
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, sighs", Role::Harmony, Figure::Sighs, q4, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Drama", "Inspirational", "Comedy"}, 2, "", ""));
    w.push_back(WI("Drama", "Ghosts of the past", "The violins sigh in harmonics, the piano plays slow falling thirds, the cellos hold: old rooms, old voices.", {
        WL("Sighs", "Violins, harmonics", Role::Harmony, Figure::Sighs, q4, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Drama", "Mystery", "Underscore"}, 1, "", ""));
    w.push_back(WI("Drama", "The race to save her", "The strings drive in sixteenths, the horns swell, the piano hammers eighths, the toms build: no time.", {
        WL("Drive", "Strings, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, eighths", Role::Harmony, Figure::Pulse, q8, {Pn1}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 13, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Drama", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("Drama", "Forgiveness", "The strings swell slowly on each chord, the oboe sighs, the harp ripples, the basses hold: letting go.", {
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Oboe", "Oboe, sighs", Role::Harmony, Figure::Sighs, q4, {Ob}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.5f, {"Drama", "Romance", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Drama", "Winter of the soul", "The violas and cellos hold, the violins sigh high and thin, the piano plays a slow falling cell, the basses hold: cold, inside.", {
        WL("Hold", "Violas and cellos", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Sighs", "Violins, high", Role::Harmony, Figure::Sighs, q2, {V1}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, a falling cell", Role::Harmony, Figure::ArpDown, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Drama", "Ambition", "The cellos and basses pulse in eighths, the violins climb in broken thirds, the horns hold: always higher.", {
        WL("Pulse", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Climb", "Violins, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.65f, 0.75f, {"Drama", "Inspirational", "Crime"}, 3, "", ""));
    w.push_back(WI("Drama", "Kitchen table talk", "The harp turns, the clarinet holds, the pizzicato cellos pluck softly: an honest conversation.", {
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet holds", Role::Pad, Figure::Sustain, Au, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos pizzicato", Role::Bass, Figure::Pulse, q4, {Vc}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.2f, 0.45f, {"Drama", "Underscore", "Romance"}, 1, "", ""));
    w.push_back(WI("Drama", "Last train", "The strings pulse in steady quarters, the horn holds far away, the harp falls through the key: leaving town at night.", {
        WL("Pulse", "Strings, quarters", Role::Harmony, Figure::Pulse, q4, {V2, Va}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Drama", "Romance", "Western"}, 2, "", ""));
    w.push_back(WI("Inspirational", "Possibility", "The piano plays a rising cell, the violins wave up through the key, the horns hold, the toms beat softly: anything can happen.", {
        WL("Piano", "Piano, a rising cell", Role::Harmony, Figure::ArpUp, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Wave", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, soft", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 2, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.7f, {"Inspirational", "Documentary", "Drama"}, 3, "", ""));
    w.push_back(WI("Inspirational", "The comeback", "The strings pump eighths, the brass swell, the snare-less toms drive, the timpani hits the downbeat: back on top.", {
        WL("Pump", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Horns and trumpets swell", Role::Pad, Figure::Swell, Au, {Hn, Tp}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q8, {Tm}, 3, 0, Art::Auto, 5, {}, 0, 0),
        WL("Timpani", "Timpani on 1", Role::Rhythm, Figure::Hits, Au, {Ti}, 3, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Inspirational", "Action", "Drama"}, 5, "", ""));
    w.push_back(WI("Inspirational", "Lighthouse", "The strings hold, the horn holds a steady note, the harp sweeps once a bar, the timpani breathes: a light that never goes out.", {
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, sweeping", Role::Harmony, Figure::ArpUpDown, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.5f, {"Inspirational", "Drama", "Documentary"}, 2, "", ""));
    w.push_back(WI("Action", "Border crossing", "The violas tick in sixteenths, the cellos and basses pulse in a syncopated groove, the horns hold, the shakers drive: papers, please.", {
        WL("Tick", "Violas, sixteenths", Role::Harmony, Figure::Pulse, q16, {Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Groove", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Staccato, 5, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Shakers", "Shakers", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.6f, 0.75f, {"Action", "Suspense", "Crime"}, 3, "", ""));
    w.push_back(WI("Action", "Bridge collapse", "The strings fall in thirds in sixteenths, the low brass blast, the toms and bass drum crash, the cymbals wash: down it goes.", {
        WL("Fall", "Strings, falling thirds", Role::Harmony, Figure::Cascade, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba", Role::Rhythm, Figure::Hits, q8, {Tb, Tu}, 4, 0, Art::Marcato, 8, {}, 0, 0),
        WL("Drums", "Toms and bass drum", Role::Rhythm, Figure::Hits, q8, {Tm, Bd}, 4, 0, Art::Auto, 13, {}, 0, 0),
        WL("Wash", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 3, 0, Art::Auto, 0, {"suscymbal"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0)}, 0.95f, 0.9f, {"Action", "Trailer", "Adventure"}, 5, "", ""));
    w.push_back(WI("Action", "Night raid", "The cellos pulse in muted eighths, the violins tick col legno, the bass drum beats softly, the horns hold low: go, go, go.", {
        WL("Pulse", "Cellos, muted eighths", Role::Bass, Figure::Pulse, q8, {Vc}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Drum", "Bass drum, soft", Role::Rhythm, Figure::Hits, q8, {Bd}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Horns", "Horns hold low", Role::Pad, Figure::Sustain, Au, {Hn}, 2, -1, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.7f, {"Action", "War", "Crime"}, 3, "", ""));
    w.push_back(WI("Action", "Speedboat", "The synth slot and violins race in sixteenths, the cellos pump, the toms drive, the cymbal washes: spray and engines.", {
        WL("Race", "Synth slot and violins", Role::Harmony, Figure::Ostinato, q16, {Fr1, V1, V2}, 3, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Pump", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 9, {}, 0, 0),
        WL("Wash", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0)}, 0.85f, 0.9f, {"Action", "Adventure", "Crime"}, 5, "", ""));
    w.push_back(WI("Action", "Parkour", "The strings stab in quick off-beats, the woodblocks and toms rattle, the cellos drive: over walls, across roofs.", {
        WL("Stabs", "Strings, off-beats", Role::Rhythm, Figure::Hits, q8, {V1, V2, Va}, 3, 0, Art::Marcato, 15, {}, 0, 0),
        WL("Rattle", "Toms and woodblocks", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 4, {"woodblocks"}, 0, 0),
        WL("Drive", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Action", "Games", "Crime"}, 5, "", ""));
    w.push_back(WI("Action", "Tank battle", "The low brass and basses pound quarters, the toms and timpani crash, the strings tremble, the anvil rings: steel against steel.", {
        WL("Pound", "Trombones, tuba, basses", Role::Bass, Figure::Pulse, q4, {Tb, Tu, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Drums", "Toms and timpani", Role::Rhythm, Figure::Hits, q8, {Tm, Ti}, 4, 0, Art::Auto, 8, {}, 0, 0),
        WL("Tremble", "Strings tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2, Va}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Anvil", "Anvil", Role::Rhythm, Figure::Hits, q8, {}, 2, 0, Art::Auto, 5, {"anvil"}, 0, 0)}, 0.95f, 0.85f, {"Action", "War", "Trailer"}, 5, "", ""));
    w.push_back(WI("Action", "Rescue mission", "The strings drive broken thirds, the horns hold heroically, the cellos and basses pulse, the toms build: we're coming for you.", {
        WL("Thirds", "Strings, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 13, {}, 0, 0)}, 0.85f, 0.85f, {"Action", "Adventure", "Inspirational"}, 5, "", ""));
}
__attribute__((noinline)) static void written23(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Trailer", "Whisper to roar", "The piano plays one note a bar, the strings swell slowly from nothing, the low brass join, the bass drum hits: the tagline.", {
        WL("Piano", "Piano, one note a bar", Role::Harmony, Figure::Hits, Au, {Pn1}, 2, 0, Art::Auto, 1, {}, 0, 0),
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Brass", "Trombones swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hit", "Bass drum on 1", Role::Rhythm, Figure::Hits, Au, {Bd}, 3, 0, Art::Auto, 1, {}, 0, 0)}, 0.7f, 0.5f, {"Trailer", "Drama", "Action"}, 4, "", ""));
    w.push_back(WI("Trailer", "Ticking legion", "The violins tick in sixteenths, the horns hold a dark chord, the toms march, the cymbals swell into the bar: the army approaches.", {
        WL("Tick", "Violins, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("March", "Toms, a march", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 15, {}, 0, 0),
        WL("Swell", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"suscymbal"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.8f, {"Trailer", "War", "Fantasy"}, 5, "", ""));
    w.push_back(WI("Trailer", "Mystery box", "The celesta plays a slow cell, the strings hold in harmonics, a low boom of bass drum every two bars: what's inside?", {
        WL("Celesta", "Celesta, a slow cell", Role::Harmony, Figure::ArpPedal, q4, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Strings, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Boom", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 2, 0, Art::Auto, 1, {}, 0, 0)}, 0.35f, 0.35f, {"Trailer", "Mystery", "Sci-fi"}, 2, "", ""));
    w.push_back(WI("Trailer", "Epic chorale", "The brass sigh in big suspensions, the strings run up and down the scale, the timpani and toms pound, the cymbals crash: legend.", {
        WL("Brass", "Horns, trumpets, trombones, suspensions", Role::Harmony, Figure::Sighs, q2, {Hn, Tp, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Run", "Strings, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Bass", "Cellos, basses, tuba", Role::Bass, Figure::Pulse, q8, {Vc, Cb, Tu}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Drums", "Timpani and toms", Role::Rhythm, Figure::Hits, q8, {Ti, Tm}, 4, 0, Art::Auto, 5, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0)}, 0.95f, 0.95f, {"Trailer", "Fantasy", "Superhero"}, 5, "", ""));
    w.push_back(WI("Suspense", "The informant", "The pizzicato basses step slowly, the clarinets turn, the violins hold sul tasto, the brushes whisper: someone knows something.", {
        WL("Steps", "Basses pizzicato", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Brush", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0)}, 0.3f, 0.5f, {"Suspense", "Crime", "Mystery"}, 2, "", ""));
    w.push_back(WI("Suspense", "Sleepwalker", "The celesta and harp turn slowly, the violas hold sul ponticello, the cellos hold low: wandering in the dark.", {
        WL("Celesta", "Celesta, slow turns", Role::Harmony, Figure::Turns, q4, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, slow turns", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violas sul ponticello", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Low", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Suspense", "Horror", "Fantasy"}, 1, "", ""));
    w.push_back(WI("Suspense", "Bomb squad", "The violins tick in sixteenths, the violas pulse, the piano hammers single low notes, the sizzle swells: which wire?", {
        WL("Tick", "Violins, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Pulse", "Violas, eighths", Role::Harmony, Figure::Pulse, q8, {Va}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Piano", "Piano, low notes", Role::Harmony, Figure::Hits, Au, {Pn1}, 2, -1, Art::Auto, 6, {}, 0, 0),
        WL("Sizzle", "Sizzle cymbal", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"sizzle"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.75f, {"Suspense", "Action", "Crime"}, 3, "", ""));
    w.push_back(WI("Suspense", "Paranoia", "The violas and cellos turn nervously, the violins hold a high note, the bass drum beats irregular pairs, the woodblock ticks: they're watching.", {
        WL("Turns", "Violas and cellos", Role::Harmony, Figure::Turns, q16, {Va, Vc}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("High", "Violins, high", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::SulPont, 0, {}, 0, 0),
        WL("Drum", "Bass drum, pairs", Role::Rhythm, Figure::Hits, q8, {Bd}, 2, 0, Art::Auto, 9, {}, 0, 0),
        WL("Tick", "Woodblock", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0)}, 0.5f, 0.65f, {"Suspense", "Horror", "Crime"}, 3, "", ""));
    w.push_back(WI("Crime", "Kingpin", "The low brass hold, the cellos and basses pulse in a heavy syncopated line, the piano hits low notes, the brushes keep time: the man at the top.", {
        WL("Brass", "Trombones and tuba hold", Role::Pad, Figure::Sustain, Au, {Tb, Tu}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Line", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Staccato, 5, {}, 0, 0),
        WL("Piano", "Piano, low hits", Role::Harmony, Figure::Hits, Au, {Pn1}, 2, -1, Art::Auto, 4, {}, 0, 0),
        WL("Brush", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0)}, 0.55f, 0.6f, {"Crime", "Drama", "Suspense"}, 3, "", ""));
    w.push_back(WI("Crime", "Stakeout", "The synth slot pulses slowly, the strings hold muted, the vibraphone drops single notes: long nights in a parked car.", {
        WL("Pulse", "Synth slot, quarters", Role::Harmony, Figure::Pulse, q4, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, single notes", Role::Harmony, Figure::ArpRandom, q4, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0)}, 0.25f, 0.45f, {"Crime", "Underscore", "Suspense"}, 1, "", ""));
    w.push_back(WI("Fantasy", "Phoenix", "The violins rise in broken thirds, the horns and trumpets swell bright, the harp sweeps, the timpani rolls: rising from the ashes.", {
        WL("Rise", "Violins, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2}, 4, 0, Art::Legato, 0, {}, 0, 0),
        WL("Brass", "Horns and trumpets swell", Role::Pad, Figure::Swell, Au, {Hn, Tp}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, sweeping", Role::Harmony, Figure::ArpUpDown, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Fantasy", "Inspirational", "Trailer"}, 5, "", ""));
    w.push_back(WI("Fantasy", "Hobbit hills", "The flute and clarinet turn, the pizzicato strings bounce, the harp strums, the bassoon walks: green hills and small doors.", {
        WL("Winds", "Flute and clarinet, turning", Role::Harmony, Figure::Turns, q8, {Fl, Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bassoon", "Bassoon walks", Role::Bass, Figure::PizzWalk, q4, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.65f, {"Fantasy", "Animation", "Comedy"}, 2, "", ""));
    w.push_back(WI("Fantasy", "Storm giants", "The low strings and brass pound quarters, the violins tremble high, the bass drum and toms thunder, the tam-tam swells: sky and fury.", {
        WL("Pound", "Cellos, basses, trombones, tuba", Role::Bass, Figure::Pulse, q4, {Vc, Cb, Tb, Tu}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Tremble", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 4, 1, Art::Tremolo, 0, {}, 0, 0),
        WL("Drums", "Bass drum and toms", Role::Rhythm, Figure::Hits, q8, {Bd, Tm}, 4, 0, Art::Auto, 8, {}, 0, 0),
        WL("Tam-tam", "Tam-tam", Role::Rhythm, Figure::Swell, Au, {}, 3, 0, Art::Auto, 0, {"tamtam"}, 0, 0)}, 0.95f, 0.85f, {"Fantasy", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("Fantasy", "Elf ships", "The harp and celesta fall slowly through the key, the strings hold, the horns sigh far away: leaving for the west.", {
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta", Role::Harmony, Figure::Cascade, q4, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Fantasy", "Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Fantasy", "Troll bridge", "The tuba and bassoons stomp, the low strings growl in tremolo, the toms thud, the woodblock knocks: pay the toll.", {
        WL("Stomp", "Tuba and bassoons", Role::Bass, Figure::Pulse, q4, {Tu, Bn}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Growl", "Cellos and basses, tremolo", Role::Pad, Figure::Tremolo, Au, {Vc, Cb}, 2, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Knock", "Woodblock", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"woodblocks"}, 0, 0)}, 0.6f, 0.6f, {"Fantasy", "Comedy", "Games"}, 3, "", ""));
    w.push_back(WI("Games", "Loading screen", "The synth slot pulses, the harp turns, the strings hold, the glockenspiel rings now and then: almost there.", {
        WL("Pulse", "Synth slot, eighths", Role::Harmony, Figure::Pulse, q8, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel", Role::Harmony, Figure::ArpRandom, q4, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Games", "Sci-fi", "Underscore"}, 1, "", ""));
    w.push_back(WI("Games", "Mini-boss", "The strings hammer sixteenths, the brass stab off-beats, the toms pound, the cellos and basses drive: a tough one.", {
        WL("Hammer", "Strings, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 9, {}, 0, 0),
        WL("Stabs", "Horns and trombones, off-beats", Role::Rhythm, Figure::Hits, q8, {Hn, Tb}, 4, 0, Art::Marcato, 15, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 5, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.9f, {"Games", "Action", "Fantasy"}, 5, "", ""));
    w.push_back(WI("Games", "Desert level", "The violas play the maqsum, the oboe turns, the toms and finger cymbals keep time, the basses pluck: sand and sun.", {
        WL("Maqsum", "Violas, maqsum", Role::Harmony, Figure::Pulse, q16, {Va}, 2, 0, Art::Pizzicato, 0, {}, 4, 0),
        WL("Oboe", "Oboe, turning", Role::Harmony, Figure::Turns, q8, {Ob}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drums", "Toms and finger cymbals", Role::Rhythm, Figure::Pulse, q16, {Tm}, 2, 0, Art::Auto, 0, {"fingercymbals"}, 4, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q16, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 4, 0)}, 0.55f, 0.7f, {"Games", "Adventure", "Fantasy"}, 3, "", ""));
    w.push_back(WI("Games", "Snow level", "The celesta and glockenspiel fall in thirds, the pizzicato strings tick, the sleigh bells ring, the cellos hold: frosty fun.", {
        WL("Celesta", "Celesta, falling thirds", Role::Harmony, Figure::Cascade, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, falling thirds", Role::Harmony, Figure::Cascade, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Bells", "Sleigh bells", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"sleighbells"}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.7f, {"Games", "Holiday", "Animation"}, 2, "", ""));
    w.push_back(WI("Games", "Haunted mansion level", "The bassoons and pizzicato cellos walk, the celesta turns spookily, the violins hold sul ponticello: boo, but fun.", {
        WL("Walk", "Bassoons and cellos", Role::Bass, Figure::PizzWalk, q4, {Bn, Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Games", "Horror", "Comedy"}, 2, "", ""));
    w.push_back(WI("Games", "Level cleared", "The strings pulse brightly, the trumpets and horns hold, the glockenspiel turns, the toms drive: you won.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Trumpets and horns hold", Role::Pad, Figure::Sustain, Au, {Tp, Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q16, {Gl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q8, {Tm}, 2, 0, Art::Auto, 5, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.75f, 0.8f, {"Games", "Inspirational", "Comedy"}, 4, "", ""));
    w.push_back(WI("Sci-fi", "First contact", "The violins hold in harmonics, the synth slot swells, the horns hold a wide chord, the vibraphone rings: they're here, and they're peaceful.", {
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Synth", "Synth slot swells", Role::Pad, Figure::Swell, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone", Role::Harmony, Figure::ArpUpDown, q8, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0)}, 0.35f, 0.45f, {"Sci-fi", "Drama", "Fantasy"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Rogue AI", "The synth slot pulses in uneven sixteenths, the violins tick sul ponticello, the cellos and basses pulse, the anvil clicks: it's learning.", {
        WL("Synth", "Synth slot", Role::Harmony, Figure::Ostinato, q16, {Fr1}, 2, 0, Art::Auto, 9, {}, 0, 0),
        WL("Tick", "Violins sul ponticello", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Pulse", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Click", "Anvil", Role::Rhythm, Figure::Hits, q8, {}, 1, 0, Art::Auto, 17, {"anvil"}, 0, 0)}, 0.6f, 0.8f, {"Sci-fi", "Suspense", "Action"}, 3, "", ""));
    w.push_back(WI("Sci-fi", "Terraforming", "The strings wave slowly through the key, the horns hold, the synth slot holds low, the timpani rolls: a new world being made.", {
        WL("Wave", "Strings, a slow wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2, Va}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Synth", "Synth slot, low", Role::Bass, Figure::Sustain, Au, {Fr1, Cb}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0)}, 0.5f, 0.6f, {"Sci-fi", "Documentary", "Inspirational"}, 3, "", ""));
}
__attribute__((noinline)) static void written24(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Adventure", "Mountain pass", "The horns hold, the strings pulse in triplets, the harp turns, the timpani echoes: narrow paths, big views.", {
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, triplets", Role::Harmony, Figure::Pulse, q8t, {V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, Au, {Ti}, 1, 0, Art::Auto, 2, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.65f, {"Adventure", "Western", "Fantasy"}, 3, "", ""));
    w.push_back(WI("Adventure", "Pirate cove", "The strings play a lively 6/8, the horns hold, the tambourine shakes, the cellos and basses bounce: treasure and rum.", {
        WL("Jig", "Violins and violas, 6/8", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Staccato, 0, {}, 16, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tambourine", "Tambourine", Role::Rhythm, Figure::Pulse, q8, {}, 2, 0, Art::Auto, 0, {"tambourine"}, 16, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Pizzicato, 0, {}, 15, 0)}, 0.65f, 0.75f, {"Adventure", "Comedy", "Period"}, 3, "", "6/8"));
    w.push_back(WI("Adventure", "The expedition sets out", "The strings pulse in steady eighths, the horns hold, the flutes turn, the toms march softly: maps, packs, boots.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, a soft march", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 1, 0, Art::Auto, 15, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.7f, {"Adventure", "Documentary", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Drama", "Theme: the letter", "The oboe plays your tune, the strings hold muted, the harp drops single notes, the cellos hold.", {
        WL("Tune", "Oboe, your tune", Role::Melody, Figure::Line, Au, {Ob}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Harp", "Harp, single notes", Role::Harmony, Figure::ArpRandom, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.45f, {"Drama", "Romance", "Period"}, 2, "", ""));
    w.push_back(WI("Drama", "Theme: courage", "The horns play your tune, the strings pulse in eighths, the timpani on the downbeat, the basses hold.", {
        WL("Tune", "Horns, your tune", Role::Melody, Figure::Line, Au, {Hn}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Timpani", "Timpani on 1", Role::Rhythm, Figure::Hits, Au, {Ti}, 2, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.65f, 0.7f, {"Drama", "War", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Romance", "Theme: the waltz of us", "The violins play your tune, the strings sway in a waltz, the harp rolls on 1, the flute turns.", {
        WL("Tune", "Violins I, your tune", Role::Melody, Figure::Line, Au, {V1}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Waltz", "Violins II and violas", Role::Harmony, Figure::Waltz, Au, {V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp on 1", Role::Harmony, Figure::Hits, Au, {Hp}, 1, 0, Art::Auto, 1, {}, 0, 0),
        WL("Flute", "Flute, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.45f, 0.6f, {"Romance", "Period", "Holiday"}, 3, "", "3/4"));
    w.push_back(WI("Romance", "Theme: tender piano", "The piano plays your tune, the violins hold softly, the cellos hold, nothing else.", {
        WL("Tune", "Piano, your tune", Role::Melody, Figure::Line, Au, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.4f, {"Romance", "Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("Action", "Theme: the agent", "The trumpets play your tune, the strings pulse in a spy groove, the low brass stab, the toms tick.", {
        WL("Tune", "Trumpets, your tune", Role::Melody, Figure::Line, Au, {Tp}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Groove", "Cellos and basses, a pulsing ostinato", Role::Bass, Figure::Ostinato, q8, {Vc, Cb}, 3, 0, Art::Staccato, 5, {}, 0, 0),
        WL("Stabs", "Trombones, off-beats", Role::Rhythm, Figure::Hits, q8, {Tb}, 3, 0, Art::Staccato, 15, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q8, {Tm}, 2, 0, Art::Auto, 4, {}, 0, 0)}, 0.7f, 0.75f, {"Action", "Crime", "Period"}, 4, "", ""));
    w.push_back(WI("Adventure", "Theme: the explorer", "The horns and violins play your tune, the strings run up and down the key, the timpani rolls.", {
        WL("Tune", "Horns and violins I", Role::Melody, Figure::Line, Au, {Hn, V1}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Run", "Violins II and violas, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V2, Va}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 3, 0, Art::Portato, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0)}, 0.75f, 0.8f, {"Adventure", "Documentary", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Fantasy", "Theme: the ancient song", "The flute plays your tune over a drone, the harp strums, the frame-drum toms beat softly.", {
        WL("Tune", "Flute, your tune", Role::Melody, Figure::Line, Au, {Fl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Drone", "Cellos and basses, drone", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, soft", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 4, {}, 0, 0)}, 0.35f, 0.5f, {"Fantasy", "Period", "Documentary"}, 2, "", ""));
    w.push_back(WI("Horror", "Theme: the visitor", "The bassoon plays your tune low, the violins hold sul ponticello, the timpani beats a heartbeat.", {
        WL("Tune", "Bassoon, your tune", Role::Melody, Figure::Line, Au, {Bn}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Glass", "Violins sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Heart", "Timpani, a heartbeat", Role::Rhythm, Figure::Hits, q8, {Ti}, 1, 0, Art::Auto, 2, {}, 0, 0)}, 0.35f, 0.45f, {"Horror", "Suspense", "Mystery"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Theme: the voyager", "The horns play your tune, the synth slot pulses, the strings hold, the harp ripples.", {
        WL("Tune", "Horns, your tune", Role::Melody, Figure::Line, Au, {Hn}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Pulse", "Synth slot, eighths", Role::Harmony, Figure::Pulse, q8, {Fr1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.6f, {"Sci-fi", "Adventure", "Drama"}, 3, "", ""));
    w.push_back(WI("Comedy", "Theme: the prankster", "The clarinet plays your tune staccato, the pizzicato strings bounce, the xylophone answers, the tuba oom-pahs.", {
        WL("Tune", "Clarinet, staccato", Role::Melody, Figure::Line, Au, {Cl}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Xylo", "Xylophone, broken chords", Role::Harmony, Figure::Broken, q8, {}, 1, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Tuba", "Tuba, oom-pah", Role::Bass, Figure::March, q4, {Tu}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.65f, {"Comedy", "Animation"}, 3, "", ""));
    w.push_back(WI("Holiday", "Theme: the winter carol", "The violins and flutes play your tune, the strings hold, the tubular bells ring on the bar, the harp ripples.", {
        WL("Tune", "Violins and flutes", Role::Melody, Figure::Line, Au, {V1, Fl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bells", "Tubular bells", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"tubularbells"}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.55f, {"Holiday", "Period", "Drama"}, 2, "", ""));
    w.push_back(WI("Western", "Theme: the sheriff", "The trumpet plays your tune, the strings lope, the horns hold, the toms gallop softly.", {
        WL("Tune", "Trumpet, your tune", Role::Melody, Figure::Line, Au, {Tp}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Lope", "Strings, triplets", Role::Harmony, Figure::Pulse, q8t, {V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, a gallop", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 1, 0, Art::Auto, 15, {}, 0, 0),
        WL("Bass", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.6f, 0.65f, {"Western", "Drama", "Action"}, 3, "", ""));
    w.push_back(WI("Games", "Theme: the quest log", "The clarinets and harp play your tune, the strings pulse lightly, the bassoon walks, the triangle rings.", {
        WL("Tune", "Clarinets and harp", Role::Melody, Figure::Line, Au, {Cl, Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, light eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Bassoon", "Bassoon walks", Role::Bass, Figure::PizzWalk, q4, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Triangle", "Triangle", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"triangle"}, 0, 0)}, 0.45f, 0.6f, {"Games", "Fantasy", "Animation"}, 2, "", ""));
    w.push_back(WI("Superhero", "Theme: the reluctant hero", "The cello plays your tune, the strings hold and swell, the horns sigh, the timpani rolls softly.", {
        WL("Tune", "Cello, your tune", Role::Melody, Figure::Line, Au, {Vc}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.55f, {"Superhero", "Drama", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Documentary", "Theme: the river", "The clarinet plays your tune, the strings wave slowly through the key, the harp turns, the basses hold.", {
        WL("Tune", "Clarinet, your tune", Role::Melody, Figure::Line, Au, {Cl}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Wave", "Strings, a slow wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2, Va}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Documentary", "Drama", "Underscore"}, 2, "", ""));
    w.push_back(WI("Crime", "Theme: smoke and mirrors", "The vibraphone-like celesta and muted trumpet share your tune, the basses walk, the brushes keep time.", {
        WL("Tune", "Muted trumpet and celesta", Role::Melody, Figure::Line, Au, {Tp, Pn2}, 2, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Walk", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Brush", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0)}, 0.4f, 0.5f, {"Crime", "Mystery", "Romance"}, 2, "", ""));
    w.push_back(WI("Trailer", "Theme: the final hour", "The low brass and cellos play your tune, the violins drive sixteenths, the timpani and toms pound, the cymbals crash.", {
        WL("Tune", "Trombones, tuba, cellos", Role::Melody, Figure::Line, Au, {Tb, Tu, Vc}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Drive", "Violins, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Drums", "Timpani and toms", Role::Rhythm, Figure::Hits, q8, {Ti, Tm}, 4, 0, Art::Auto, 5, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0)}, 0.95f, 0.9f, {"Trailer", "War", "Action"}, 5, "", ""));
    w.push_back(WI("Horror", "The cellar door", "The cellos and basses creep in slow tremolo, the violins hold a high harmonic, the bass drum thuds once a bar: don't open it.", {
        WL("Creep", "Cellos and basses, tremolo", Role::Bass, Figure::Tremolo, Au, {Vc, Cb}, 1, -1, Art::Tremolo, 0, {}, 0, 0),
        WL("High", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Harmonics, 0, {}, 0, 0),
        WL("Thud", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 2, 0, Art::Auto, 1, {}, 0, 0)}, 0.35f, 0.4f, {"Horror", "Suspense"}, 2, "", ""));
    w.push_back(WI("Horror", "Music box ghost", "The celesta turns in a slow cell, the violas hold sul ponticello, the cellos hold low: a little tune in an empty nursery.", {
        WL("Celesta", "Celesta, slow turns", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violas sul ponticello", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Low", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Horror", "Mystery", "Fantasy"}, 1, "", ""));
    w.push_back(WI("Horror", "The thing in the walls", "The violins sigh in tremolo, the low brass swell, the toms beat irregular pairs, the tam-tam swells: something else is inside.", {
        WL("Sighs", "Violins, sighs in tremolo", Role::Harmony, Figure::Sighs, q4, {V1, V2}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drums", "Toms, pairs", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 9, {}, 0, 0),
        WL("Tam-tam", "Tam-tam", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"tamtam"}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.75f, 0.6f, {"Horror", "Trailer", "Suspense"}, 4, "", ""));
    w.push_back(WI("Horror", "Fog on the moor", "The violas and cellos wave slowly through the key, the horns hold far away, the timpani breathes: something howls.", {
        WL("Wave", "Violas and cellos, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {Va, Vc}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0)}, 0.3f, 0.45f, {"Horror", "Period", "Mystery"}, 2, "", ""));
}
__attribute__((noinline)) static void written25(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Horror", "The chase in the woods", "The strings hammer sixteenths, the low brass blast off-beats, the toms pound, the violins shriek high tremolo: run.", {
        WL("Hammer", "Violas and cellos, sixteenths", Role::Harmony, Figure::Ostinato, q16, {Va, Vc}, 4, 0, Art::Spiccato, 9, {}, 0, 0),
        WL("Blast", "Trombones and tuba, off-beats", Role::Rhythm, Figure::Hits, q8, {Tb, Tu}, 4, 0, Art::Marcato, 15, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 4, 0, Art::Auto, 13, {}, 0, 0),
        WL("Shriek", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 4, 1, Art::Tremolo, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.95f, 0.95f, {"Horror", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("Mystery", "The sealed study", "The pizzicato violins and harp play a puzzling cell, the clarinet turns, the bass clarinet holds low: how did they get out?", {
        WL("Pizz", "Violins pizzicato, a cell", Role::Harmony, Figure::ArpPedal, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Harp", "Harp, a cell", Role::Harmony, Figure::ArpPedal, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Bass clarinet", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"bassclarinet"}, 0, 0)}, 0.3f, 0.55f, {"Mystery", "Crime", "Comedy"}, 2, "", ""));
    w.push_back(WI("Mystery", "Behind the bookcase", "The harp falls slowly through the key, the celesta answers, the strings hold muted, the cellos hold: a door behind the bookcase.", {
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, falling thirds", Role::Harmony, Figure::Cascade, q4, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Mystery", "Fantasy", "Adventure"}, 2, "", ""));
    w.push_back(WI("Mystery", "Joining the dots", "The piano plays a slow broken cell, the basses pluck, the brushes keep time, the violins hold sul tasto: putting it together.", {
        WL("Piano", "Piano, broken chords", Role::Harmony, Figure::Broken, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::PizzWalk, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Brush", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Mystery", "Crime", "Underscore"}, 2, "", ""));
    w.push_back(WI("Mystery", "Ancient map", "The flute turns over a drone, the harp ripples, the toms beat softly, the horns hold far away: x marks the spot.", {
        WL("Flute", "Flute, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drone", "Cellos and basses, drone", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, soft", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 4, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.55f, {"Mystery", "Adventure", "Fantasy"}, 2, "", ""));
    w.push_back(WI("War", "Trenches at dawn", "The violas and cellos hold, the solo trumpet sighs far away, the snare rolls very softly: the morning before.", {
        WL("Hold", "Violas and cellos", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Trumpet", "Trumpet, sighs", Role::Harmony, Figure::Sighs, q2, {Tp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Snare", "Snare roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Sn}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.4f, {"War", "Drama", "Period"}, 2, "", ""));
    w.push_back(WI("War", "Over the top", "The strings drive sixteenths, the brass hold heroically, the snare and toms pound, the timpani crashes: charge.", {
        WL("Drive", "Strings, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Brass", "Horns, trumpets, trombones", Role::Pad, Figure::Sustain, Au, {Hn, Tp, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 4, 0, Art::Auto, 13, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, Au, {Ti}, 4, 0, Art::Auto, 5, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.95f, 0.9f, {"War", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("War", "Letters home", "The clarinet sighs, the strings hold softly, the harp drops single notes, the snare rolls far away: dear mother.", {
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Harp", "Harp, single notes", Role::Harmony, Figure::ArpRandom, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Snare", "Snare roll, far", Role::Rhythm, Figure::Tremolo, Au, {Sn}, 1, 0, Art::Roll, 0, {}, 0, 0)}, 0.25f, 0.45f, {"War", "Drama", "Romance"}, 1, "", ""));
    w.push_back(WI("War", "The fallen", "The horns and trombones hold a slow chorale, the strings swell, the timpani rolls softly, the basses hold: remember them.", {
        WL("Chorale", "Horns and trombones", Role::Pad, Figure::Sustain, Au, {Hn, Tb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.4f, {"War", "Drama", "Documentary"}, 2, "", ""));
    w.push_back(WI("Western", "Prairie sunrise", "The strings wave slowly through the key, the horn holds a long note, the harp strums, the basses hold: wide open land.", {
        WL("Wave", "Strings, a slow wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2, Va}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.5f, {"Western", "Documentary", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Western", "Gunslinger", "The low strings hold a tense chord, the trumpet sighs, the toms beat slowly, the whip-like woodblock cracks: high noon.", {
        WL("Strings", "Cellos and basses hold", Role::Pad, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Trumpet", "Trumpet, sighs", Role::Harmony, Figure::Sighs, q2, {Tp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, slow", Role::Rhythm, Figure::Hits, Au, {Tm}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Crack", "Woodblock", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"woodblocks"}, 0, 0)}, 0.5f, 0.5f, {"Western", "Suspense", "Action"}, 3, "", ""));
    w.push_back(WI("Western", "Wagon train", "The strings lope in triplets, the horns hold, the bassoons and basses plod, the woodblock clip-clops: rolling west.", {
        WL("Lope", "Strings, triplets", Role::Harmony, Figure::Pulse, q8t, {V1, V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Plod", "Bassoons and basses", Role::Bass, Figure::Pulse, q4, {Bn, Cb}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Hooves", "Woodblock", Role::Rhythm, Figure::Pulse, q8t, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0)}, 0.5f, 0.65f, {"Western", "Adventure", "Period"}, 3, "", ""));
    w.push_back(WI("Western", "Campfire stories", "The guitar-like harp strums, the clarinet turns lazily, the pizzicato basses walk: stars overhead.", {
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUpDown, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.25f, 0.5f, {"Western", "Underscore", "Comedy"}, 1, "", ""));
    w.push_back(WI("Period", "Ballroom entrance", "The strings play a stately waltz, the horns hold, the harp ripples on 1, the flute turns: the guests arrive.", {
        WL("Waltz", "Violins II and violas", Role::Harmony, Figure::Waltz, Au, {V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp on 1", Role::Harmony, Figure::Hits, Au, {Hp}, 1, 0, Art::Auto, 1, {}, 0, 0),
        WL("Flute", "Flute, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.5f, 0.6f, {"Period", "Romance", "Holiday"}, 3, "", "3/4"));
    w.push_back(WI("Period", "The duke's garden", "The oboe and flute turn, the strings pulse in gentle quarters, the harp falls through the key: an afternoon of manners.", {
        WL("Winds", "Oboe and flute, turning", Role::Harmony, Figure::Turns, q8, {Ob, Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, quarters", Role::Harmony, Figure::Pulse, q4, {V2, Va}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.55f, {"Period", "Romance", "Comedy"}, 2, "", ""));
    w.push_back(WI("Period", "Royal procession", "The trumpets and horns hold, the strings pulse in a stately march, the timpani beats on 1 and 3, the cymbals crash: long live the king.", {
        WL("Brass", "Trumpets and horns hold", Role::Pad, Figure::Sustain, Au, {Tp, Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("March", "Strings, a stately march", Role::Harmony, Figure::Pulse, q4, {V1, V2, Va}, 3, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, q4, {Ti}, 3, 0, Art::Auto, 2, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 2, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos, basses, tuba", Role::Bass, Figure::Pulse, q4, {Vc, Cb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.75f, 0.7f, {"Period", "Holiday", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Period", "Monastery", "The cellos and basses hold a drone, the violas hold an open fifth, the horns sigh softly: stone walls, candlelight.", {
        WL("Drone", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Horns", "Horns, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.35f, {"Period", "Documentary", "Mystery"}, 1, "", ""));
    w.push_back(WI("Period", "Highwayman", "The strings gallop in triplets, the horns hold urgently, the toms gallop, the basses pulse: stand and deliver.", {
        WL("Gallop", "Strings, triplets", Role::Harmony, Figure::Pulse, q8t, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, a gallop", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 15, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8t, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.75f, 0.85f, {"Period", "Adventure", "Action"}, 4, "", ""));
    w.push_back(WI("Superhero", "Before the cape", "The piano plays a slow rising cell, the strings swell, the horns hold, the timpani rolls softly: before the cape.", {
        WL("Piano", "Piano, rising cell", Role::Harmony, Figure::ArpUp, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.55f, {"Superhero", "Drama", "Inspirational"}, 2, "", ""));
    w.push_back(WI("Superhero", "Rooftop watch", "The strings pulse in steady eighths, the horns hold low, the synth slot holds, the toms beat softly: the city sleeps, someone watches.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold low", Role::Pad, Figure::Sustain, Au, {Hn}, 2, -1, Art::Auto, 0, {}, 0, 0),
        WL("Synth", "Synth slot holds", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, soft", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 2, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.65f, {"Superhero", "Crime", "Drama"}, 3, "", ""));
    w.push_back(WI("Superhero", "Gearing up", "The strings drive in broken thirds, the brass swell, the toms build, the cymbals crash on the bar: here we go.", {
        WL("Thirds", "Strings, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Horns, trumpets, trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tp, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 13, {}, 0, 0),
        WL("Crash", "Cymbals on 1", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Superhero", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("Superhero", "All heroes together", "The trumpets and horns hold a big chord, the strings run up and down the key, the timpani and toms pound, the basses drive: together.", {
        WL("Brass", "Trumpets and horns", Role::Pad, Figure::Sustain, Au, {Tp, Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Run", "Strings, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Drums", "Timpani and toms", Role::Rhythm, Figure::Hits, q8, {Ti, Tm}, 4, 0, Art::Auto, 5, {}, 0, 0),
        WL("Bass", "Cellos, basses, tuba", Role::Bass, Figure::Pulse, q8, {Vc, Cb, Tu}, 4, 0, Art::Marcato, 0, {}, 0, 0)}, 0.95f, 0.9f, {"Superhero", "Action", "Inspirational"}, 5, "", ""));
    w.push_back(WI("Holiday", "Shaken snow globe", "The celesta and harp turn, the glockenspiel rings, the strings hold softly: a tiny world shaken gently.", {
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel", Role::Harmony, Figure::ArpRandom, q4, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0)}, 0.25f, 0.55f, {"Holiday", "Animation", "Fantasy"}, 1, "", ""));
    w.push_back(WI("Holiday", "Sleigh ride home", "The strings pulse brightly, the sleigh bells ring, the flutes wave through the key, the horns hold: through the snow.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Bells", "Sleigh bells", Role::Rhythm, Figure::Pulse, q8, {}, 2, 0, Art::Auto, 0, {"sleighbells"}, 0, 0),
        WL("Flutes", "Flutes, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Fl}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.75f, {"Holiday", "Animation", "Comedy"}, 3, "", ""));
}
__attribute__((noinline)) static void written26(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Holiday", "Under the tree", "The glockenspiel and celesta play quick broken chords, the strings pulse lightly, the horns hold warmly, the triangle rings: presents.", {
        WL("Glock", "Glockenspiel, broken chords", Role::Harmony, Figure::Broken, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, broken chords", Role::Harmony, Figure::Broken, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, light eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Triangle", "Triangle", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"triangle"}, 0, 0)}, 0.5f, 0.7f, {"Holiday", "Animation", "Drama"}, 2, "", ""));
    w.push_back(WI("Holiday", "Candles at midnight", "The strings hold a slow chorale, the horns sigh, the tubular bells ring on the bar, the basses hold: peace.", {
        WL("Chorale", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bells", "Tubular bells", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"tubularbells"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.4f, {"Holiday", "Period", "Drama"}, 1, "", ""));
    w.push_back(WI("Comedy", "Cookie jar caper", "The pizzicato strings tiptoe, the bassoon plays short notes, the xylophone winks, the woodblock ticks: just one cookie.", {
        WL("Tiptoe", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Bassoon", "Bassoon, short notes", Role::Bass, Figure::Pulse, q8, {Bn}, 1, 0, Art::Staccato, 6, {}, 0, 0),
        WL("Xylo", "Xylophone", Role::Harmony, Figure::ArpRandom, q4, {}, 1, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Tick", "Woodblock", Role::Rhythm, Figure::Hits, q8, {}, 1, 0, Art::Auto, 4, {"woodblocks"}, 0, 0)}, 0.35f, 0.6f, {"Comedy", "Animation"}, 2, "", ""));
    w.push_back(WI("Comedy", "Slapstick chase", "The strings race in sixteenths, the trombones and tuba bounce, the xylophone runs, the cymbals crash: bonk.", {
        WL("Race", "Violins, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2}, 3, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Bounce", "Trombones and tuba", Role::Bass, Figure::March, q4, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Xylo", "Xylophone, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {}, 2, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, q8, {Cy}, 2, 0, Art::Auto, 7, {"piatti"}, 0, 0)}, 0.8f, 0.9f, {"Comedy", "Animation", "Action"}, 4, "", ""));
    w.push_back(WI("Comedy", "Awkward silence", "The bassoon holds a low note, the pizzicato cellos pluck once a bar, the clarinet sighs: um...", {
        WL("Bassoon", "Bassoon holds", Role::Pad, Figure::Sustain, Au, {Bn}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Pluck", "Cellos pizzicato", Role::Bass, Figure::Hits, Au, {Vc}, 1, 0, Art::Pizzicato, 1, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q2, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.15f, 0.35f, {"Comedy", "Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Underscore", "Tidepool", "The harp turns slowly, the violas wave through the key, the cellos hold: small life between the rocks.", {
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Wave", "Violas, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {Va}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.5f, {"Underscore", "Documentary", "Animation"}, 1, "", ""));
    w.push_back(WI("Underscore", "Down the gutter", "The flute and clarinet fall in thirds through the key, the pizzicato violins pluck softly, the cellos hold: drifting down the gutter.", {
        WL("Winds", "Flute and clarinet, falling thirds", Role::Harmony, Figure::Cascade, q8, {Fl, Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::Pulse, q4, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.55f, {"Underscore", "Animation", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "Slow tide turning", "The strings wave up and down the key in quarter notes, the horn holds, the basses hold: patience.", {
        WL("Wave", "Violins and violas, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {V1, V2, Va}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Underscore", "Drama", "Documentary"}, 1, "", ""));
    w.push_back(WI("Drama", "Sighing violas", "The violas sigh through the key, the violins hold high and soft, the cellos hold: a quiet ache.", {
        WL("Sighs", "Violas, sighs", Role::Harmony, Figure::Sighs, q4, {Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("High", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Sordino, 0, {}, 0, 0),
        WL("Cellos", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.4f, {"Drama", "Romance", "Underscore"}, 1, "", ""));
    w.push_back(WI("Drama", "Turning pages", "The piano turns through the key in eighths, the strings hold, the cellos hold: one chapter to the next.", {
        WL("Piano", "Piano, turning", Role::Harmony, Figure::Turns, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Drama", "Documentary", "Underscore"}, 2, "", ""));
    w.push_back(WI("Romance", "Falling petals", "The harp falls through the key in thirds, the violins sigh, the cellos hold: spring, and you.", {
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins, sighs", Role::Harmony, Figure::Sighs, q4, {V1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Romance", "Drama", "Fantasy"}, 1, "", ""));
    w.push_back(WI("Fantasy", "Fairy lights", "The celesta and glockenspiel turn high in the key, the harp waves, the violins hold in harmonics: tiny glowing things.", {
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q16, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0)}, 0.3f, 0.6f, {"Fantasy", "Holiday", "Animation"}, 1, "", ""));
    w.push_back(WI("Fantasy", "Spellwork", "The clarinets and flutes turn quickly, the strings wave through the key, the horns hold, the harp falls: spells being cast.", {
        WL("Winds", "Flutes and clarinets, turning", Role::Harmony, Figure::Turns, q16, {Fl, Cl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Wave", "Strings, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2, Va}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.75f, {"Fantasy", "Adventure", "Animation"}, 3, "", ""));
    w.push_back(WI("Adventure", "Rolling waves", "The violins and violas wave up and down the key in sixteenths, the horns hold, the cellos and basses swell: open sea.", {
        WL("Waves", "Violins and violas, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Swell", "Cellos and basses swell", Role::Bass, Figure::Swell, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0)}, 0.65f, 0.75f, {"Adventure", "Documentary", "Fantasy"}, 3, "", ""));
    w.push_back(WI("Action", "Scales of fury", "The strings race up and down the key in sixteenths, the brass stab off-beats, the toms pound, the basses drive: no letting up.", {
        WL("Race", "Strings, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Stabs", "Horns and trombones, off-beats", Role::Rhythm, Figure::Hits, q8, {Hn, Tb}, 4, 0, Art::Marcato, 15, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 4, 0, Art::Auto, 13, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.95f, 0.95f, {"Action", "Trailer", "Superhero"}, 5, "", ""));
    w.push_back(WI("Action", "Spinning turns", "The violins turn in fast sixteenths, the violas and cellos pump eighths, the horns hold, the toms drive: tight corners at speed.", {
        WL("Turns", "Violins, fast turns", Role::Harmony, Figure::Turns, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Pump", "Violas and cellos", Role::Harmony, Figure::Pulse, q8, {Va, Vc}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 9, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.9f, {"Action", "Games", "Crime"}, 5, "", ""));
    w.push_back(WI("Trailer", "Cascade of light", "The strings fall through the key in fast thirds, the brass swell, the timpani rolls, the cymbals swell: the reveal.", {
        WL("Fall", "Strings, falling thirds", Role::Harmony, Figure::Cascade, q16, {V1, V2, Va}, 4, 0, Art::Legato, 0, {}, 0, 0),
        WL("Brass", "Horns and trumpets swell", Role::Pad, Figure::Swell, Au, {Hn, Tp}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0),
        WL("Cymbal", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 3, 0, Art::Auto, 0, {"suscymbal"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 4, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.8f, {"Trailer", "Fantasy", "Inspirational"}, 5, "", ""));
    w.push_back(WI("Sci-fi", "Orbital mechanics", "The synth slot turns through the key, the violins hold in harmonics, the harp falls in thirds, the basses hold low: everything circles.", {
        WL("Synth", "Synth slot, turning", Role::Harmony, Figure::Turns, q16, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Low", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.6f, {"Sci-fi", "Documentary", "Underscore"}, 2, "", ""));
    w.push_back(WI("Horror", "Sighs in the attic", "The violins sigh sul ponticello through the key, the cellos hold low, the bass drum thuds now and then: someone is crying upstairs.", {
        WL("Sighs", "Violins, sighs", Role::Harmony, Figure::Sighs, q4, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Low", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Thud", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 1, 0, Art::Auto, 1, {}, 0, 0)}, 0.25f, 0.4f, {"Horror", "Mystery", "Suspense"}, 1, "", ""));
    w.push_back(WI("Holiday", "Snowfall in the key", "The celesta and harp fall through the key in thirds, the strings hold softly, the sleigh bells shimmer: the first snow.", {
        WL("Celesta", "Celesta, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Bells", "Sleigh bells", Role::Rhythm, Figure::Tremolo, Au, {}, 1, 0, Art::Auto, 0, {"sleighbells"}, 0, 0)}, 0.25f, 0.55f, {"Holiday", "Drama", "Animation"}, 1, "", ""));
    w.push_back(WI("Inspirational", "Climbing the scale", "The violins climb up and down the key, the horns hold, the piano pulses in eighths, the cellos and basses hold: one step at a time.", {
        WL("Climb", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, eighths", Role::Harmony, Figure::Pulse, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.7f, {"Inspirational", "Drama", "Documentary"}, 3, "", ""));
    w.push_back(WI("Games", "Think, think", "The marimba turns through the key, the pizzicato strings tick, the clarinet sighs, the cellos hold: think, think.", {
        WL("Marimba", "Marimba, turning", Role::Harmony, Figure::Turns, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.65f, {"Games", "Mystery", "Comedy"}, 2, "", ""));
    w.push_back(WI("Documentary", "Thousands of miles", "The strings pulse in long steady quarters, the horns hold, the flutes wave through the key, the basses hold: thousands of miles.", {
        WL("Pulse", "Strings, quarters", Role::Harmony, Figure::Pulse, q4, {V2, Va}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Fl}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.6f, {"Documentary", "Inspirational", "Adventure"}, 2, "", ""));
    w.push_back(WI("Documentary", "Rainforest canopy", "The marimba and pizzicato violins play quick random notes, the flutes turn, the toms patter softly, the cellos hold: life overhead.", {
        WL("Marimba", "Marimba, random notes", Role::Harmony, Figure::ArpRandom, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Pizz", "Violins pizzicato", Role::Harmony, Figure::ArpRandom, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, patter", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 1, 0, Art::Auto, 4, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.7f, {"Documentary", "Adventure", "Animation"}, 2, "", ""));
}
__attribute__((noinline)) static void written27(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Documentary", "Glacier", "The strings hold very long chords, the horns swell slowly, the timpani breathes, the violins hold a high harmonic: ice moving over centuries.", {
        WL("Strings", "Violas and cellos hold", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("High", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Harmonics, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.35f, {"Documentary", "Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Documentary", "Inventor's workshop", "The pizzicato strings and woodblocks tick, the bassoon walks, the celesta turns, the cellos pulse: gears and sparks.", {
        WL("Tick", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Wood", "Woodblocks", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0),
        WL("Bassoon", "Bassoon walks", Role::Bass, Figure::PizzWalk, q4, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.75f, {"Documentary", "Comedy", "Period"}, 2, "", ""));
    w.push_back(WI("Crime", "Witness protection", "The strings hold muted, the synth slot pulses softly, the piano drops single low notes: a new name, a new town.", {
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Pulse", "Synth slot, quarters", Role::Harmony, Figure::Pulse, q4, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, low notes", Role::Harmony, Figure::ArpRandom, q4, {Pn1}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Crime", "Drama", "Underscore"}, 1, "", ""));
    w.push_back(WI("Crime", "Getaway car", "The strings race in sixteenths, the cellos and basses pump, the brass stab off-beats, the toms drive: floor it.", {
        WL("Race", "Violins, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2}, 4, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Pump", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Stabs", "Trumpets and trombones, off-beats", Role::Rhythm, Figure::Hits, q8, {Tp, Tb}, 3, 0, Art::Marcato, 15, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 9, {}, 0, 0)}, 0.9f, 0.95f, {"Crime", "Action", "Comedy"}, 5, "", ""));
    w.push_back(WI("Crime", "The double cross", "The low strings pulse in a syncopated line, the violins hold a high tense note, the bass drum thuds, the sizzle swells: not who you thought.", {
        WL("Line", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Staccato, 5, {}, 0, 0),
        WL("High", "Violins, high", Role::Pad, Figure::Sustain, Au, {V1, V2}, 2, 1, Art::Tremolo, 0, {}, 0, 0),
        WL("Thud", "Bass drum", Role::Rhythm, Figure::Hits, q8, {Bd}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Sizzle", "Sizzle cymbal", Role::Rhythm, Figure::Swell, Au, {}, 1, 0, Art::Auto, 0, {"sizzle"}, 0, 0)}, 0.55f, 0.65f, {"Crime", "Suspense", "Drama"}, 3, "", ""));
    w.push_back(WI("Crime", "Neon alley", "The muted trumpet sighs, the basses walk, the brushes swing, the vibraphone holds: rain on the pavement.", {
        WL("Trumpet", "Trumpet, sighs, muted", Role::Harmony, Figure::Sighs, q2, {Tp}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Walk", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Brush", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8t, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0),
        WL("Vibes", "Vibraphone", Role::Pad, Figure::Sustain, Au, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0)}, 0.35f, 0.55f, {"Crime", "Romance", "Mystery"}, 2, "", ""));
    w.push_back(WI("Sci-fi", "Hyperspace jump", "The strings rise in broken thirds, the synth slot races, the brass swell, the toms build to a crash: punch it.", {
        WL("Rise", "Strings, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Synth", "Synth slot, sixteenths", Role::Harmony, Figure::Ostinato, q16, {Fr1}, 3, 0, Art::Auto, 4, {}, 0, 0),
        WL("Brass", "Horns and trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 4, 0, Art::Auto, 13, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.9f, 0.9f, {"Sci-fi", "Action", "Trailer"}, 5, "", ""));
    w.push_back(WI("Sci-fi", "Derelict station", "The violas hold sul ponticello, the synth slot holds low, the celesta drops single notes, the bass drum thuds far away: nobody left.", {
        WL("Glass", "Violas sul ponticello", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Synth", "Synth slot, low", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, single notes", Role::Harmony, Figure::ArpRandom, q4, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Thud", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 1, 0, Art::Auto, 1, {}, 0, 0)}, 0.2f, 0.35f, {"Sci-fi", "Horror", "Mystery"}, 1, "", ""));
    w.push_back(WI("Sci-fi", "Cyber market", "The synth slot and pizzicato strings play a busy cell, the marimba ticks, the cellos pulse, the shakers drive: lights and noise.", {
        WL("Synth", "Synth slot, a cell", Role::Harmony, Figure::ArpPedal, q16, {Fr1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Marimba", "Marimba", Role::Harmony, Figure::ArpRandom, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Pulse", "Cellos", Role::Bass, Figure::Pulse, q8, {Vc}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Shakers", "Shakers", Role::Rhythm, Figure::Pulse, q16, {}, 1, 0, Art::Auto, 0, {"shakers"}, 0, 0)}, 0.6f, 0.85f, {"Sci-fi", "Games", "Crime"}, 3, "", ""));
    w.push_back(WI("Animation", "Bubble bath", "The celesta and harp play quick rising broken chords, the pizzicato strings pop, the flute turns: splash.", {
        WL("Celesta", "Celesta, rising", Role::Harmony, Figure::ArpUp, q16, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, broken chords", Role::Harmony, Figure::Broken, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pop", "Strings pizzicato", Role::Harmony, Figure::ArpRandom, q8, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Flute", "Flute, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.7f, {"Animation", "Comedy", "Holiday"}, 1, "", ""));
    w.push_back(WI("Animation", "Monster under the bed", "The bassoon and tuba plod, the pizzicato cellos creep, the celesta winks, the timpani thuds softly: more scared than you.", {
        WL("Plod", "Bassoon and tuba", Role::Bass, Figure::Pulse, q4, {Bn, Tu}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Creep", "Cellos pizzicato", Role::Harmony, Figure::Pulse, q8, {Vc}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Celesta", "Celesta, sighs", Role::Harmony, Figure::Sighs, q4, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, Au, {Ti}, 1, 0, Art::Auto, 2, {}, 0, 0)}, 0.35f, 0.55f, {"Animation", "Comedy", "Horror"}, 2, "", ""));
    w.push_back(WI("Animation", "Superhero pet", "The trumpets hold proudly, the strings pulse in bright eighths, the xylophone runs, the toms march: a dog in a cape.", {
        WL("Trumpets", "Trumpets hold", Role::Pad, Figure::Sustain, Au, {Tp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Xylo", "Xylophone, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {}, 1, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Toms", "Toms, a march", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 2, 0, Art::Auto, 15, {}, 0, 0),
        WL("Bass", "Tuba and basses", Role::Bass, Figure::March, q4, {Tu, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.65f, 0.8f, {"Animation", "Superhero", "Comedy"}, 3, "", ""));
    w.push_back(WI("Animation", "Moonlit pond", "The harp turns slowly, the flutes sigh, the strings hold muted, the frogs of the woodblock croak now and then: a quiet night.", {
        WL("Harp", "Harp, slow turns", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Flutes", "Flutes, sighs", Role::Harmony, Figure::Sighs, q4, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Croak", "Woodblock", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 3, {"woodblocks"}, 0, 0)}, 0.2f, 0.5f, {"Animation", "Fantasy", "Underscore"}, 1, "", ""));
    w.push_back(WI("Trailer", "Countdown to zero", "The violins tick in sixteenths, the synth slot pulses, the low brass swell, the bass drum hits every bar louder: three, two, one.", {
        WL("Tick", "Violins, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Synth", "Synth slot, eighths", Role::Harmony, Figure::Pulse, q8, {Fr1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba swell", Role::Pad, Figure::Swell, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Hit", "Bass drum on 1", Role::Rhythm, Figure::Hits, Au, {Bd}, 4, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.8f, 0.75f, {"Trailer", "Sci-fi", "Action"}, 4, "", ""));
    w.push_back(WI("Trailer", "The colossus wakes", "The cellos, basses and low brass pound quarters, the horns hold, the strings tremble, the toms and timpani crash: something huge wakes.", {
        WL("Pound", "Cellos, basses, trombones, tuba", Role::Bass, Figure::Pulse, q4, {Vc, Cb, Tb, Tu}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tremble", "Violins and violas, tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2, Va}, 3, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Drums", "Toms and timpani", Role::Rhythm, Figure::Hits, q8, {Tm, Ti}, 4, 0, Art::Auto, 8, {}, 0, 0)}, 0.95f, 0.85f, {"Trailer", "Fantasy", "Sci-fi"}, 5, "", ""));
    w.push_back(WI("Trailer", "Fallen kingdom", "The piano plays slow falling thirds, the strings swell, the horns sigh, the bass drum booms every two bars: what we lost.", {
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q4, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns, sighs", Role::Harmony, Figure::Sighs, q2, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Boom", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 3, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.5f, {"Trailer", "Drama", "Fantasy"}, 3, "", ""));
    w.push_back(WI("Trailer", "Rally the troops", "The horns and trumpets hold, the strings pulse in triplets, the snare and toms march, the cymbals crash on the bar: stand with me.", {
        WL("Brass", "Horns and trumpets", Role::Pad, Figure::Sustain, Au, {Hn, Tp}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, triplets", Role::Harmony, Figure::Pulse, q8t, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("March", "Toms, a march", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 15, {}, 0, 0),
        WL("Crash", "Cymbals on 1", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8t, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.8f, {"Trailer", "War", "Inspirational"}, 5, "", ""));
    w.push_back(WI("Action", "Rooftop chase", "The strings drive broken thirds, the trombones stab, the toms rattle, the basses pump: jump the gap.", {
        WL("Thirds", "Strings, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Stabs", "Trombones, off-beats", Role::Rhythm, Figure::Hits, q8, {Tb}, 3, 0, Art::Marcato, 15, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 4, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.9f, 0.9f, {"Action", "Crime", "Superhero"}, 5, "", ""));
    w.push_back(WI("Action", "Train heist", "The strings chug in steady sixteenths, the horns hold, the low brass stab, the snare-less toms keep the rails: on the roof of the carriage.", {
        WL("Chug", "Violas and cellos, sixteenths", Role::Harmony, Figure::Ostinato, q16, {Va, Vc}, 3, 0, Art::Spiccato, 4, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Stabs", "Trombones and tuba", Role::Rhythm, Figure::Hits, q8, {Tb, Tu}, 3, 0, Art::Marcato, 5, {}, 0, 0),
        WL("Rails", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 2, 0, Art::Auto, 9, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Pulse, q8, {Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.8f, 0.85f, {"Action", "Western", "Crime"}, 4, "", ""));
    w.push_back(WI("Action", "Lockdown", "The violins pulse in tense sixteenths, the cellos and basses hammer, the anvil clicks, the sirens of the high strings swell: nobody leaves.", {
        WL("Pulse", "Violins, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Hammer", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Click", "Anvil", Role::Rhythm, Figure::Hits, q8, {}, 2, 0, Art::Auto, 17, {"anvil"}, 0, 0),
        WL("Siren", "Violas swell", Role::Pad, Figure::Swell, Au, {Va}, 3, 1, Art::Auto, 0, {}, 0, 0)}, 0.8f, 0.85f, {"Action", "Sci-fi", "Suspense"}, 4, "", ""));
    w.push_back(WI("War", "Sirens over the city", "The violins tremble high, the low brass hold, the timpani and bass drum pound, the tam-tam swells: shelters, now.", {
        WL("Tremble", "Violins, high tremolo", Role::Pad, Figure::Tremolo, Au, {V1, V2}, 3, 1, Art::Tremolo, 0, {}, 0, 0),
        WL("Brass", "Trombones and tuba hold", Role::Pad, Figure::Sustain, Au, {Tb, Tu}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drums", "Timpani and bass drum", Role::Rhythm, Figure::Hits, q8, {Ti, Bd}, 4, 0, Art::Auto, 8, {}, 0, 0),
        WL("Tam-tam", "Tam-tam", Role::Rhythm, Figure::Swell, Au, {}, 3, 0, Art::Auto, 0, {"tamtam"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 4, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.75f, {"War", "Action", "Drama"}, 5, "", ""));
    w.push_back(WI("War", "Secret meetings", "The cellos pulse in muted eighths, the clarinets turn, the snare taps softly, the horns hold low: secret meetings.", {
        WL("Pulse", "Cellos, muted eighths", Role::Bass, Figure::Pulse, q8, {Vc}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Snare", "Snare, soft taps", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0),
        WL("Horns", "Horns hold low", Role::Pad, Figure::Sustain, Au, {Hn}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.65f, {"War", "Suspense", "Period"}, 2, "", ""));
    w.push_back(WI("War", "Liberation", "The trumpets and horns hold a bright chord, the strings run up and down the key, the timpani rolls, the bells ring: it's over.", {
        WL("Brass", "Trumpets and horns", Role::Pad, Figure::Sustain, Au, {Tp, Hn}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Run", "Strings, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bells", "Tubular bells", Role::Rhythm, Figure::Hits, Au, {}, 2, 0, Art::Auto, 1, {"tubularbells"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.8f, {"War", "Inspirational", "Drama"}, 5, "", ""));
    w.push_back(WI("Superhero", "Welcome, hero", "The low brass hold a dark chord, the cellos and basses pulse, the violins hold sul ponticello, the anvil rings: welcome, hero.", {
        WL("Brass", "Trombones and tuba", Role::Pad, Figure::Sustain, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Glass", "Violins sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Anvil", "Anvil", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 2, {"anvil"}, 0, 0)}, 0.6f, 0.6f, {"Superhero", "Crime", "Horror"}, 3, "", ""));
}
__attribute__((noinline)) static void written28(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Superhero", "Flight over the city", "The violins wave high through the key, the horns hold, the harp sweeps, the cellos and basses pulse: above the rooftops.", {
        WL("Wave", "Violins, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2}, 3, 1, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, sweeping", Role::Harmony, Figure::ArpUpDown, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.75f, 0.8f, {"Superhero", "Fantasy", "Inspirational"}, 4, "", ""));
    w.push_back(WI("Superhero", "Not today", "The brass sigh in big suspensions, the strings drive sixteenths, the timpani and toms pound, the basses hold: not today.", {
        WL("Brass", "Horns, trumpets, trombones", Role::Harmony, Figure::Sighs, q2, {Hn, Tp, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drive", "Strings, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 22, {}, 0, 0),
        WL("Drums", "Timpani and toms", Role::Rhythm, Figure::Hits, q8, {Ti, Tm}, 4, 0, Art::Auto, 5, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.95f, 0.9f, {"Superhero", "War", "Trailer"}, 5, "", ""));
    w.push_back(WI("Games", "Overworld map", "The strings pulse in bright eighths, the flutes turn, the horns hold, the toms march softly: choose your path.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V2, Va}, 2, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, a soft march", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 1, 0, Art::Auto, 15, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.75f, {"Games", "Adventure", "Fantasy"}, 3, "", ""));
    w.push_back(WI("Games", "Underwater level", "The harp waves slowly, the celesta falls in thirds, the strings hold muted, the cellos pulse softly: bubbles and coral.", {
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, falling thirds", Role::Harmony, Figure::Cascade, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Cellos", "Cellos, quarters", Role::Bass, Figure::Pulse, q4, {Vc}, 1, 0, Art::Portato, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Games", "Fantasy", "Animation"}, 1, "", ""));
    w.push_back(WI("Games", "Buy something", "The pizzicato strings bounce, the clarinet turns, the marimba plays a cell, the basses walk: buy something, will you?", {
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Marimba", "Marimba, a cell", Role::Harmony, Figure::ArpPedal, q8, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Bass", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.35f, 0.65f, {"Games", "Comedy", "Animation"}, 2, "", ""));
    w.push_back(WI("Games", "Final boss", "The brass and strings hammer together, the organ-like low brass hold, the toms and timpani pound, the cymbals crash: everything you've got.", {
        WL("Hammer", "Strings, sixteenths", Role::Harmony, Figure::Ostinato, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 9, {}, 0, 0),
        WL("Brass", "Horns, trumpets, trombones", Role::Pad, Figure::Sustain, Au, {Hn, Tp, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Drums", "Toms and timpani", Role::Rhythm, Figure::Hits, q8, {Tm, Ti}, 4, 0, Art::Auto, 13, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos, basses, tuba", Role::Bass, Figure::Pulse, q8, {Vc, Cb, Tu}, 4, 0, Art::Marcato, 0, {}, 0, 0)}, 0.95f, 0.95f, {"Games", "Fantasy", "Action"}, 5, "", ""));
    w.push_back(WI("Underscore", "Waiting for news", "The violas hold, the synth slot pulses slowly, the piano drops single notes, the cellos hold: waiting for news.", {
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Pulse", "Synth slot, quarters", Role::Harmony, Figure::Pulse, q4, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, single notes", Role::Harmony, Figure::ArpRandom, q4, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "City at 4am", "The strings hold muted, the vibraphone turns slowly, the basses pluck once a bar: empty streets, streetlights.", {
        WL("Strings", "Strings muted", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone, turning", Role::Harmony, Figure::Turns, q4, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Hits, Au, {Cb}, 1, 0, Art::Pizzicato, 1, {}, 0, 0)}, 0.15f, 0.4f, {"Underscore", "Crime", "Drama"}, 1, "", ""));
    w.push_back(WI("Underscore", "Focus", "The piano repeats a quiet cell, the violins hold sul tasto, the cellos pulse in quarters: heads down, working.", {
        WL("Piano", "Piano, a cell", Role::Harmony, Figure::ArpPedal, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Cellos", "Cellos, quarters", Role::Bass, Figure::Pulse, q4, {Vc}, 1, 0, Art::Portato, 0, {}, 0, 0)}, 0.25f, 0.55f, {"Underscore", "Documentary", "Inspirational"}, 1, "", ""));
    w.push_back(WI("Underscore", "Nothing much happens", "The clarinet and bassoon hold, the harp turns slowly, the basses hold: nothing much happens, and that's fine.", {
        WL("Winds", "Clarinet and bassoon hold", Role::Pad, Figure::Sustain, Au, {Cl, Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, slow turns", Role::Harmony, Figure::Turns, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.15f, 0.35f, {"Underscore", "Drama", "Documentary"}, 1, "", ""));
    w.push_back(WI("Underscore", "Barely noticed", "The cellos pulse in soft sixteenths, the violas hold, the bass drum breathes once every two bars: tension you barely notice.", {
        WL("Pulse", "Cellos, soft sixteenths", Role::Bass, Figure::Pulse, q16, {Vc}, 1, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Breath", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 1, 0, Art::Auto, 1, {}, 0, 0)}, 0.3f, 0.6f, {"Underscore", "Suspense", "Crime"}, 2, "", ""));
    w.push_back(WI("Drama", "All rise", "The low strings hold, the horns hold a grave chord, the timpani beats slowly, the violins hold a thin high note: all rise.", {
        WL("Low", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani, slow", Role::Rhythm, Figure::Hits, Au, {Ti}, 1, 0, Art::Auto, 2, {}, 0, 0),
        WL("High", "Violins, thin", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::Auto, 0, {}, 0, 0)}, 0.4f, 0.45f, {"Drama", "Crime", "Suspense"}, 2, "", ""));
    w.push_back(WI("Drama", "First day of school", "The pizzicato strings pulse, the flute turns, the harp ripples, the clarinet sighs: a backpack too big.", {
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Flute", "Flute, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Drama", "Comedy", "Animation"}, 2, "", ""));
    w.push_back(WI("Drama", "Empty house", "The piano plays slow falling thirds, the violas hold, the cellos hold low: everyone has moved out.", {
        WL("Piano", "Piano, falling thirds", Role::Harmony, Figure::Cascade, q4, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Low", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.4f, {"Drama", "Underscore", "Mystery"}, 1, "", ""));
    w.push_back(WI("Drama", "Something has to give", "The strings pulse in rising tension, the horns swell, the timpani rolls, the basses hammer: something has to give.", {
        WL("Pulse", "Strings, sixteenths", Role::Harmony, Figure::Pulse, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 3, 0, Art::Marcato, 0, {}, 0, 0)}, 0.75f, 0.75f, {"Drama", "Suspense", "Trailer"}, 4, "", ""));
    w.push_back(WI("Romance", "Just the two of us", "The strings sway in a slow waltz, the clarinet sighs, the harp rolls on 1, the basses pluck: just the two of us.", {
        WL("Waltz", "Violins and violas", Role::Harmony, Figure::Waltz, Au, {V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp on 1", Role::Harmony, Figure::Hits, Au, {Hp}, 1, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.35f, 0.5f, {"Romance", "Period", "Drama"}, 2, "", "3/4"));
    w.push_back(WI("Romance", "Love letter", "The piano turns gently through the key, the violins hold softly, the cellos sigh: words on paper.", {
        WL("Piano", "Piano, turning", Role::Harmony, Figure::Turns, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Cellos", "Cellos, sighs", Role::Harmony, Figure::Sighs, q2, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Romance", "Drama", "Period"}, 1, "", ""));
    w.push_back(WI("Romance", "Finally together", "The strings swell on each chord, the horns hold warmly, the harp sweeps, the timpani rolls softly: finally.", {
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, sweeping", Role::Harmony, Figure::ArpUpDown, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.65f, 0.55f, {"Romance", "Drama", "Inspirational"}, 3, "", ""));
    w.push_back(WI("Romance", "Raindrops on glass", "The harp drops random notes, the violas wave slowly through the key, the cellos hold: thinking about someone.", {
        WL("Harp", "Harp, random notes", Role::Harmony, Figure::ArpRandom, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violas", "Violas, a slow wave", Role::Harmony, Figure::ScaleWave, q4, {Va}, 1, 0, Art::Legato, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.45f, {"Romance", "Underscore", "Drama"}, 1, "", ""));
    w.push_back(WI("Inspirational", "Caps in the air", "The strings pulse brightly, the horns and trumpets hold, the harp sweeps, the timpani rolls: caps in the air.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Horns and trumpets hold", Role::Pad, Figure::Sustain, Au, {Hn, Tp}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, sweeping", Role::Harmony, Figure::ArpUpDown, q16, {Hp}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 2, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.7f, 0.7f, {"Inspirational", "Drama", "Holiday"}, 4, "", ""));
    w.push_back(WI("Inspirational", "It works", "The piano pulses in eighths, the violins climb in broken thirds, the horns swell, the toms build softly: it works.", {
        WL("Piano", "Piano, eighths", Role::Harmony, Figure::Pulse, q8, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Climb", "Violins, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, soft", Role::Rhythm, Figure::Hits, q8, {Tm}, 2, 0, Art::Auto, 13, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.65f, 0.75f, {"Inspirational", "Documentary", "Sci-fi"}, 3, "", ""));
    w.push_back(WI("Inspirational", "Top of the world", "The brass hold a wide chord, the strings wave up through the key, the timpani rolls, the cymbals swell: the top of the world.", {
        WL("Brass", "Horns, trumpets, trombones", Role::Pad, Figure::Sustain, Au, {Hn, Tp, Tb}, 4, 0, Art::Auto, 0, {}, 0, 0),
        WL("Wave", "Strings, a scale wave", Role::Harmony, Figure::ScaleWave, q16, {V1, V2, Va}, 3, 0, Art::Legato, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 3, 0, Art::Roll, 0, {}, 0, 0),
        WL("Cymbal", "Suspended cymbal", Role::Rhythm, Figure::Swell, Au, {}, 3, 0, Art::Auto, 0, {"suscymbal"}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 4, 0, Art::Auto, 0, {}, 0, 0)}, 0.85f, 0.75f, {"Inspirational", "Adventure", "Documentary"}, 5, "", ""));
    w.push_back(WI("Suspense", "Footsteps above", "The pizzicato basses step slowly, the violins hold a high harmonic, the bass drum thuds now and then: someone is upstairs.", {
        WL("Steps", "Basses pizzicato", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("High", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 1, Art::Harmonics, 0, {}, 0, 0),
        WL("Thud", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 1, 0, Art::Auto, 2, {}, 0, 0)}, 0.25f, 0.4f, {"Suspense", "Horror", "Crime"}, 1, "", ""));
    w.push_back(WI("Suspense", "Three numbers to go", "The violins tick col legno, the cellos pulse in muted eighths, the synth slot holds, the woodblock clicks: three numbers to go.", {
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Pulse", "Cellos, muted eighths", Role::Bass, Figure::Pulse, q8, {Vc}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Synth", "Synth slot holds", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Click", "Woodblock", Role::Rhythm, Figure::Hits, q8, {}, 1, 0, Art::Auto, 9, {"woodblocks"}, 0, 0)}, 0.45f, 0.7f, {"Suspense", "Crime", "Action"}, 2, "", ""));
}
__attribute__((noinline)) static void written29(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Suspense", "Dead air", "The violas hold sul ponticello, the cellos and basses hold low, the timpani rolls almost silently: the radio stops.", {
        WL("Glass", "Violas sul ponticello", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Low", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, very soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0)}, 0.15f, 0.3f, {"Suspense", "Horror", "Sci-fi"}, 1, "", ""));
    w.push_back(WI("Fantasy", "Dragon's hoard", "The low brass hold, the harp falls through the key, the celesta glitters, the timpani rolls softly: gold as far as you can see.", {
        WL("Brass", "Trombones and tuba hold", Role::Pad, Figure::Sustain, Au, {Tb, Tu}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Celesta", "Celesta, random notes", Role::Harmony, Figure::ArpRandom, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.5f, {"Fantasy", "Adventure", "Games"}, 3, "", ""));
    w.push_back(WI("Fantasy", "The trees are listening", "The flutes and clarinets turn, the strings hold in harmonics, the harp waves through the key, the cellos hold: the trees are listening.", {
        WL("Winds", "Flutes and clarinets, turning", Role::Harmony, Figure::Turns, q8, {Fl, Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Harp", "Harp, a scale wave", Role::Harmony, Figure::ScaleWave, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Fantasy", "Animation", "Mystery"}, 1, "", ""));
    w.push_back(WI("Fantasy", "Knight's vow", "The horns hold a noble chord, the strings pulse in quarters, the harp rolls on 1, the timpani beats: I swear it.", {
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pulse", "Strings, quarters", Role::Harmony, Figure::Pulse, q4, {V1, V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Harp", "Harp on 1", Role::Harmony, Figure::Hits, Au, {Hp}, 1, 0, Art::Auto, 1, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, Au, {Ti}, 2, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.55f, {"Fantasy", "Period", "Drama"}, 3, "", ""));
    w.push_back(WI("Adventure", "Jungle river", "The marimba and pizzicato strings play a busy cell, the flutes turn, the toms patter, the cellos pulse: paddles in the water.", {
        WL("Marimba", "Marimba, a cell", Role::Harmony, Figure::ArpPedal, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Flutes", "Flutes, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, patter", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 2, 0, Art::Auto, 4, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Pulse, q8, {Vc}, 2, 0, Art::Staccato, 0, {}, 0, 0)}, 0.55f, 0.75f, {"Adventure", "Documentary", "Animation"}, 3, "", ""));
    w.push_back(WI("Adventure", "Lost city", "The horns hold, the strings wave slowly through the key, the harp sweeps, the toms beat far away: stone faces in the vines.", {
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Wave", "Strings, a slow wave", Role::Harmony, Figure::ScaleWave, q8, {V1, V2, Va}, 2, 0, Art::Legato, 0, {}, 0, 0),
        WL("Harp", "Harp, sweeping", Role::Harmony, Figure::ArpUpDown, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, far", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 4, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.5f, 0.55f, {"Adventure", "Mystery", "Fantasy"}, 3, "", ""));
    w.push_back(WI("Comedy", "Wrong address", "The bassoon walks, the pizzicato strings answer, the clarinet sighs, the woodblock knocks: hello? anyone?", {
        WL("Bassoon", "Bassoon walks", Role::Bass, Figure::PizzWalk, q4, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 3, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Knock", "Woodblock", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 2, {"woodblocks"}, 0, 0)}, 0.35f, 0.6f, {"Comedy", "Animation"}, 2, "", ""));
    w.push_back(WI("Comedy", "Big entrance", "The trumpets hold proudly, the strings pulse in a pompous march, the timpani beats, the cymbals crash: ta-da.", {
        WL("Trumpets", "Trumpets hold", Role::Pad, Figure::Sustain, Au, {Tp}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("March", "Strings, a march", Role::Harmony, Figure::Pulse, q4, {V1, V2, Va}, 2, 0, Art::Marcato, 0, {}, 0, 0),
        WL("Timpani", "Timpani", Role::Rhythm, Figure::Hits, q4, {Ti}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 2, 0, Art::Auto, 1, {}, 0, 0),
        WL("Tuba", "Tuba", Role::Bass, Figure::March, q4, {Tu}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.7f, 0.7f, {"Comedy", "Period", "Animation"}, 3, "", ""));
    w.push_back(WI("Sci-fi", "Mission control", "The strings pulse in steady eighths, the synth slot ticks, the horns hold, the bass drum breathes: T-minus ten.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V2, Va}, 2, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Tick", "Synth slot, sixteenths", Role::Harmony, Figure::Pulse, q16, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Breath", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 2, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q4, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.7f, {"Sci-fi", "Drama", "Documentary"}, 3, "", ""));
    w.push_back(WI("Horror", "Doll collection", "The celesta and glockenspiel turn slowly, the violins hold sul ponticello, the cellos hold low: all those little eyes.", {
        WL("Celesta", "Celesta, turning", Role::Harmony, Figure::Turns, q8, {Pn2}, 1, 1, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, slow turns", Role::Harmony, Figure::Turns, q4, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins sul ponticello", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Low", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, -1, Art::Auto, 0, {}, 0, 0)}, 0.2f, 0.45f, {"Horror", "Mystery", "Suspense"}, 1, "", ""));
    w.push_back(WI("Horror", "Blood moon", "The low brass hold, the violins sigh in tremolo, the toms beat slowly, the tam-tam swells: tonight it hunts.", {
        WL("Brass", "Trombones and tuba", Role::Pad, Figure::Sustain, Au, {Tb, Tu}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Sighs", "Violins, sighs in tremolo", Role::Harmony, Figure::Sighs, q4, {V1, V2}, 2, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Toms", "Toms, slow", Role::Rhythm, Figure::Hits, Au, {Tm}, 2, 0, Art::Auto, 2, {}, 0, 0),
        WL("Tam-tam", "Tam-tam", Role::Rhythm, Figure::Swell, Au, {}, 2, 0, Art::Auto, 0, {"tamtam"}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.5f, {"Horror", "Fantasy", "Trailer"}, 3, "", ""));
    w.push_back(WI("Western", "Saloon piano", "The piano plays oom-pah, the pizzicato basses walk, the clarinet turns, the woodblock ticks: whiskey and cards.", {
        WL("Piano", "Piano, oom-pah", Role::Harmony, Figure::March, q4, {Pn1}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses walk", Role::Bass, Figure::PizzWalk, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tick", "Woodblock", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"woodblocks"}, 0, 0)}, 0.45f, 0.7f, {"Western", "Comedy", "Period"}, 2, "", ""));
    w.push_back(WI("Western", "Riding into the sunset", "The strings hold, the horns hold a warm chord, the harp falls through the key, the timpani rolls softly: the end.", {
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.45f, {"Western", "Drama", "Romance"}, 2, "", ""));
    w.push_back(WI("Documentary", "Bee colony", "The violins buzz in fast tremolo turns, the pizzicato cellos pulse, the marimba ticks, the flute turns: busy, busy.", {
        WL("Buzz", "Violins, turning", Role::Harmony, Figure::Turns, q16, {V1, V2}, 1, 0, Art::Tremolo, 0, {}, 0, 0),
        WL("Pulse", "Cellos pizzicato", Role::Bass, Figure::Pulse, q8, {Vc}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Marimba", "Marimba", Role::Harmony, Figure::ArpRandom, q16, {}, 1, 0, Art::Auto, 0, {"marimba"}, 0, 0),
        WL("Flute", "Flute, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.8f, {"Documentary", "Animation", "Comedy"}, 2, "", ""));
    w.push_back(WI("Documentary", "What was here before", "The cellos and basses drone, the oboe turns, the frame-drum toms beat softly, the violas hold: what was here before.", {
        WL("Drone", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Oboe", "Oboe, turning", Role::Harmony, Figure::Turns, q8, {Ob}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, soft", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 4, {}, 0, 0),
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulTasto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Documentary", "Period", "Mystery"}, 2, "", ""));
    w.push_back(WI("Drama", "Better sit down", "The violins hold one high note, the cellos pulse slowly, the piano drops a single low note, the timpani breathes: you'd better sit down.", {
        WL("High", "Violins, one note", Role::Pad, Figure::Sustain, Au, {V1}, 1, 1, Art::SulTasto, 0, {}, 0, 0),
        WL("Pulse", "Cellos, quarters", Role::Bass, Figure::Pulse, q4, {Vc}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Piano", "Piano, low note", Role::Harmony, Figure::Hits, Au, {Pn1}, 1, -1, Art::Auto, 1, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0)}, 0.3f, 0.4f, {"Drama", "Underscore", "Suspense"}, 2, "", ""));
    w.push_back(WI("Drama", "Porch light on", "The strings swell, the horn holds warmly, the harp turns, the cellos and basses hold: the porch light is on.", {
        WL("Strings", "Strings swell", Role::Pad, Figure::Swell, Au, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, turning", Role::Harmony, Figure::Turns, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.45f, 0.5f, {"Drama", "Holiday", "Romance"}, 2, "", ""));
    w.push_back(WI("Action", "From both sides", "The strings stab off-beats, the low brass blast, the toms crash, the basses hammer: from both sides.", {
        WL("Stabs", "Strings, off-beats", Role::Rhythm, Figure::Hits, q8, {V1, V2, Va}, 4, 0, Art::Marcato, 15, {}, 0, 0),
        WL("Blast", "Trombones and tuba", Role::Rhythm, Figure::Hits, q8, {Tb, Tu}, 4, 0, Art::Marcato, 8, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 4, 0, Art::Auto, 13, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Marcato, 0, {}, 0, 0)}, 0.9f, 0.9f, {"Action", "War", "Western"}, 5, "", ""));
    w.push_back(WI("Inspirational", "You can do it", "The piano plays a gentle rising cell, the violins hold, the glockenspiel sighs, the cellos hold: you can do it.", {
        WL("Piano", "Piano, rising cell", Role::Harmony, Figure::ArpUp, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, sighs", Role::Harmony, Figure::Sighs, q4, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Inspirational", "Drama", "Animation"}, 1, "", ""));
    w.push_back(WI("Holiday", "Fireworks", "The strings rise in broken thirds, the brass swell, the glockenspiel turns, the bass drum booms, the cymbals crash: oooh, aaah.", {
        WL("Rise", "Strings, broken thirds", Role::Harmony, Figure::ArpThirds, q16, {V1, V2, Va}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Horns and trumpets swell", Role::Pad, Figure::Swell, Au, {Hn, Tp}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q16, {Gl}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Boom", "Bass drum", Role::Rhythm, Figure::Hits, q8, {Bd}, 3, 0, Art::Auto, 2, {}, 0, 0),
        WL("Crash", "Cymbals", Role::Rhythm, Figure::Hits, Au, {Cy}, 3, 0, Art::Auto, 1, {}, 0, 0)}, 0.8f, 0.75f, {"Holiday", "Inspirational", "Animation"}, 4, "", ""));
    w.push_back(WI("Underscore", "Decided", "The violas pulse in slow quarters, the horn holds, the cellos and basses hold: decided.", {
        WL("Pulse", "Violas, quarters", Role::Harmony, Figure::Pulse, q4, {Va}, 1, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horn", "Horn holds", Role::Pad, Figure::Sustain, Au, {Hn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.45f, {"Underscore", "Drama", "Inspirational"}, 1, "", ""));
    w.push_back(WI("Underscore", "Static hum", "The synth slot holds, the violins hold sul tasto, the vibraphone drops a note now and then: a room full of screens.", {
        WL("Synth", "Synth slot holds", Role::Pad, Figure::Sustain, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins sul tasto", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::SulTasto, 0, {}, 0, 0),
        WL("Vibes", "Vibraphone", Role::Harmony, Figure::ArpRandom, q4, {}, 1, 0, Art::Auto, 0, {"vibraphone"}, 0, 0)}, 0.15f, 0.35f, {"Underscore", "Sci-fi", "Crime"}, 1, "", ""));
    w.push_back(WI("Underscore", "Sunday drive", "The pizzicato strings pulse lightly, the clarinet turns, the harp strums, the basses pluck: nowhere in particular.", {
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, strumming", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.3f, 0.6f, {"Underscore", "Comedy", "Romance"}, 1, "", ""));
    w.push_back(WI("Mystery", "Fingerprints", "The celesta plays a slow cell, the pizzicato basses step, the clarinet sighs, the brushes whisper: a clue at last.", {
        WL("Celesta", "Celesta, a slow cell", Role::Harmony, Figure::ArpPedal, q8, {Pn2}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Steps", "Basses pizzicato", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Clarinet", "Clarinet, sighs", Role::Harmony, Figure::Sighs, q4, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Brush", "Snare, brushed", Role::Rhythm, Figure::Pulse, q8, {Sn}, 1, 0, Art::Auto, 4, {}, 0, 0)}, 0.3f, 0.5f, {"Mystery", "Crime", "Comedy"}, 2, "", ""));
}
__attribute__((noinline)) static void written30(std::vector<Idea>& w) {   // 1.69.1: small pieces, so the compiler is quick
    w.push_back(WI("Mystery", "Candle in the crypt", "The violas and cellos hold low, the harp falls through the key, the tubular bells toll far away: down the stone steps.", {
        WL("Low", "Violas and cellos", Role::Pad, Figure::Sustain, Au, {Va, Vc}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, falling thirds", Role::Harmony, Figure::Cascade, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bells", "Tubular bells", Role::Rhythm, Figure::Hits, Au, {}, 1, 0, Art::Auto, 1, {"tubularbells"}, 0, 0)}, 0.25f, 0.4f, {"Mystery", "Horror", "Period"}, 1, "", ""));
    w.push_back(WI("Romance", "Stolen glance", "The flute sighs, the violins hold softly, the harp ripples once a bar, the cellos hold: across a crowded room.", {
        WL("Flute", "Flute, sighs", Role::Harmony, Figure::Sighs, q4, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Violins", "Violins hold", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Harp", "Harp, ripples", Role::Harmony, Figure::ArpUp, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.45f, {"Romance", "Period", "Comedy"}, 1, "", ""));
    w.push_back(WI("Romance", "Paris rooftops", "The accordion-like clarinets turn, the pizzicato strings waltz, the basses pluck on 1: wine and a view.", {
        WL("Clarinets", "Clarinets, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Waltz", "Strings pizzicato", Role::Harmony, Figure::Waltz, Au, {V2, Va}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Bass", "Basses pluck", Role::Bass, Figure::Pulse, q4, {Cb}, 1, 0, Art::Pizzicato, 0, {}, 0, 0)}, 0.35f, 0.6f, {"Romance", "Comedy", "Period"}, 2, "", "3/4"));
    w.push_back(WI("Action", "Highway pursuit", "The synth slot and violins pulse in sixteenths, the cellos pump, the brass swell, the toms drive: sirens behind.", {
        WL("Pulse", "Synth slot and violins", Role::Harmony, Figure::Pulse, q16, {Fr1, V1, V2}, 3, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Pump", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Brass", "Horns and trombones swell", Role::Pad, Figure::Swell, Au, {Hn, Tb}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Ostinato, q16, {Tm}, 3, 0, Art::Auto, 9, {}, 0, 0)}, 0.85f, 0.9f, {"Action", "Crime", "Games"}, 5, "", ""));
    w.push_back(WI("Action", "Sword duel", "The strings stab and turn in sixteenths, the horns hold, the anvil clashes, the toms pound: steel rings.", {
        WL("Turns", "Violins and violas, fast turns", Role::Harmony, Figure::Turns, q16, {V1, V2, Va}, 4, 0, Art::Spiccato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Clash", "Anvil", Role::Rhythm, Figure::Hits, q8, {}, 2, 0, Art::Auto, 9, {"anvil"}, 0, 0),
        WL("Toms", "Toms", Role::Rhythm, Figure::Hits, q8, {Tm}, 3, 0, Art::Auto, 5, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 4, 0, Art::Spiccato, 0, {}, 0, 0)}, 0.85f, 0.85f, {"Action", "Fantasy", "Period"}, 5, "", ""));
    w.push_back(WI("Trailer", "Echo of a hero", "The piano plays one note a bar, the strings sigh through the key, the horns swell, the bass drum booms: they remember.", {
        WL("Piano", "Piano, one note a bar", Role::Harmony, Figure::Hits, Au, {Pn1}, 2, 0, Art::Auto, 1, {}, 0, 0),
        WL("Sighs", "Strings, sighs", Role::Harmony, Figure::Sighs, q4, {V1, V2, Va}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Horns", "Horns swell", Role::Pad, Figure::Swell, Au, {Hn}, 3, 0, Art::Auto, 0, {}, 0, 0),
        WL("Boom", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 3, 0, Art::Auto, 1, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 3, 0, Art::Auto, 0, {}, 0, 0)}, 0.6f, 0.5f, {"Trailer", "Superhero", "Drama"}, 3, "", ""));
    w.push_back(WI("Sci-fi", "Solar wind", "The violins wave high through the key in harmonics, the synth slot swells, the cellos hold: particles streaming past.", {
        WL("Wave", "Violins, harmonics", Role::Harmony, Figure::ScaleWave, q8, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Synth", "Synth slot swells", Role::Pad, Figure::Swell, Au, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Cellos", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.55f, {"Sci-fi", "Documentary", "Underscore"}, 1, "", ""));
    w.push_back(WI("Sci-fi", "Clone lab", "The pizzicato strings and synth slot repeat the same cell, the violins hold sul ponticello, the cellos pulse: again, and again.", {
        WL("Cell", "Strings pizzicato, a cell", Role::Harmony, Figure::ArpPedal, q16, {V1, V2}, 1, 0, Art::Pizzicato, 0, {}, 0, 0),
        WL("Synth", "Synth slot, a cell", Role::Harmony, Figure::ArpPedal, q8, {Fr1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violas sul ponticello", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::SulPont, 0, {}, 0, 0),
        WL("Pulse", "Cellos", Role::Bass, Figure::Pulse, q8, {Vc}, 1, 0, Art::Staccato, 0, {}, 0, 0)}, 0.45f, 0.7f, {"Sci-fi", "Suspense", "Horror"}, 2, "", ""));
    w.push_back(WI("Games", "Try again", "The harp sweeps up, the strings hold, the glockenspiel turns, the toms beat once: try again.", {
        WL("Harp", "Harp, sweeping", Role::Harmony, Figure::ArpUp, q16, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glock", "Glockenspiel, turning", Role::Harmony, Figure::Turns, q8, {Gl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms on 1", Role::Rhythm, Figure::Hits, Au, {Tm}, 1, 0, Art::Auto, 1, {}, 0, 0)}, 0.4f, 0.55f, {"Games", "Fantasy", "Comedy"}, 2, "", ""));
    w.push_back(WI("Games", "Stealth mission", "The cellos pulse in muted eighths, the violins tick col legno, the clarinets turn, the bass drum breathes: stay in the shadows.", {
        WL("Pulse", "Cellos, muted eighths", Role::Bass, Figure::Pulse, q8, {Vc}, 1, 0, Art::Staccato, 0, {}, 0, 0),
        WL("Tick", "Violins, col legno", Role::Harmony, Figure::Pulse, q16, {V1, V2}, 1, 0, Art::ColLegno, 0, {}, 0, 0),
        WL("Clarinets", "Clarinets, turning", Role::Harmony, Figure::Turns, q8, {Cl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Breath", "Bass drum", Role::Rhythm, Figure::Hits, Au, {Bd}, 1, 0, Art::Auto, 1, {}, 0, 0)}, 0.4f, 0.65f, {"Games", "Suspense", "Action"}, 2, "", ""));
    w.push_back(WI("Period", "Tavern song", "The strings play a lively 6/8, the flute turns, the tambourine shakes, the basses bounce: another round.", {
        WL("Jig", "Violins and violas, 6/8", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 2, 0, Art::Staccato, 0, {}, 16, 0),
        WL("Flute", "Flute, turning", Role::Harmony, Figure::Turns, q8, {Fl}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Tambourine", "Tambourine", Role::Rhythm, Figure::Pulse, q8, {}, 2, 0, Art::Auto, 0, {"tambourine"}, 16, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Pulse, q8, {Vc, Cb}, 2, 0, Art::Pizzicato, 0, {}, 15, 0)}, 0.6f, 0.75f, {"Period", "Comedy", "Fantasy"}, 3, "", "6/8"));
    w.push_back(WI("Period", "Portrait gallery", "The strings hold a stately chord, the harpsichord-like harp plays broken chords, the oboe sighs: centuries of faces.", {
        WL("Strings", "Strings hold", Role::Pad, Figure::Sustain, Au, {V1, V2, Va}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, broken chords", Role::Harmony, Figure::Broken, q8, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Oboe", "Oboe, sighs", Role::Harmony, Figure::Sighs, q4, {Ob}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bass", "Cellos", Role::Bass, Figure::Sustain, Au, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.3f, 0.5f, {"Period", "Mystery", "Documentary"}, 1, "", ""));
    w.push_back(WI("War", "Field hospital", "The violas hold, the solo cello sighs, the snare rolls very far away, the basses hold: tending the wounded.", {
        WL("Violas", "Violas hold", Role::Pad, Figure::Sustain, Au, {Va}, 1, 0, Art::Sordino, 0, {}, 0, 0),
        WL("Cello", "Cello, sighs", Role::Harmony, Figure::Sighs, q2, {Vc}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Snare", "Snare roll, far", Role::Rhythm, Figure::Tremolo, Au, {Sn}, 1, 0, Art::Roll, 0, {}, 0, 0),
        WL("Bass", "Basses", Role::Bass, Figure::Sustain, Au, {Cb}, 1, 0, Art::Auto, 0, {}, 0, 0)}, 0.25f, 0.4f, {"War", "Drama", "Period"}, 1, "", ""));
    w.push_back(WI("Holiday", "Gingerbread", "The xylophone and pizzicato strings play a cheeky cell, the bassoon walks, the sleigh bells ring: sweet and spicy.", {
        WL("Xylo", "Xylophone, a cell", Role::Harmony, Figure::ArpPedal, q8, {}, 1, 0, Art::Auto, 0, {"xylophone"}, 0, 0),
        WL("Pizz", "Strings pizzicato", Role::Harmony, Figure::Pulse, q8, {V1, V2, Va}, 1, 0, Art::Pizzicato, 4, {}, 0, 0),
        WL("Bassoon", "Bassoon walks", Role::Bass, Figure::PizzWalk, q4, {Bn}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Bells", "Sleigh bells", Role::Rhythm, Figure::Pulse, q8, {}, 1, 0, Art::Auto, 0, {"sleighbells"}, 0, 0)}, 0.4f, 0.7f, {"Holiday", "Comedy", "Animation"}, 2, "", ""));
    w.push_back(WI("Documentary", "Where light never reaches", "The cellos and basses hold very low, the harp drops slow notes, the violins hold in harmonics, the timpani breathes: where light never reaches.", {
        WL("Low", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 1, -1, Art::Auto, 0, {}, 0, 0),
        WL("Harp", "Harp, slow notes", Role::Harmony, Figure::ArpRandom, q4, {Hp}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Glass", "Violins, harmonics", Role::Pad, Figure::Sustain, Au, {V1, V2}, 1, 0, Art::Harmonics, 0, {}, 0, 0),
        WL("Timpani", "Timpani roll, soft", Role::Rhythm, Figure::Tremolo, Au, {Ti}, 1, 0, Art::Roll, 0, {}, 0, 0)}, 0.2f, 0.35f, {"Documentary", "Sci-fi", "Mystery"}, 1, "", ""));
    w.push_back(WI("Inspirational", "Hands together", "The strings pulse in warm eighths, the horns hold, the piano turns, the toms beat softly: a community builds.", {
        WL("Pulse", "Strings, eighths", Role::Harmony, Figure::Pulse, q8, {V2, Va}, 2, 0, Art::Portato, 0, {}, 0, 0),
        WL("Horns", "Horns hold", Role::Pad, Figure::Sustain, Au, {Hn}, 2, 0, Art::Auto, 0, {}, 0, 0),
        WL("Piano", "Piano, turning", Role::Harmony, Figure::Turns, q8, {Pn1}, 1, 0, Art::Auto, 0, {}, 0, 0),
        WL("Toms", "Toms, soft", Role::Rhythm, Figure::Hits, q8, {Tm}, 1, 0, Art::Auto, 2, {}, 0, 0),
        WL("Bass", "Cellos and basses", Role::Bass, Figure::Sustain, Au, {Vc, Cb}, 2, 0, Art::Auto, 0, {}, 0, 0)}, 0.55f, 0.65f, {"Inspirational", "Documentary", "Drama"}, 3, "", ""));
}
std::vector<Idea> withWritten(std::vector<Idea> v) {
    auto has = [&] (const char* n) { for (auto& x : v) if (x.name == n) return true; return false; };
    std::vector<Idea> w;
    written0(w);
    written1(w);
    written2(w);
    written3(w);
    written4(w);
    written5(w);
    written6(w);
    written7(w);
    written8(w);
    written9(w);
    written10(w);
    written11(w);
    written12(w);
    written13(w);
    written14(w);
    written15(w);
    written16(w);
    written17(w);
    written18(w);
    written19(w);
    written20(w);
    written21(w);
    written22(w);
    written23(w);
    written24(w);
    written25(w);
    written26(w);
    written27(w);
    written28(w);
    written29(w);
    written30(w);
    for (auto& x : w) if (!has(x.name.c_str())) v.push_back(std::move(x));
    return v;
}
}  // namespace bt
