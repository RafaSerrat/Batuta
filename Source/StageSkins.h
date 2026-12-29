// 1.34 · The two photo skins of the Stage: the Showroom (one of each instrument, on the rug) and the Hall (the
// whole orchestra). Each part has its seats (where its instruments are in the picture, 1536 x 1024), a box that
// answers a click (wider than the instrument), and its pin (the middle of its seats). The logo stage has its own
// file (LogoStage.h).
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "core/Model.h"
#include <array>
#include <vector>

namespace photostage {

struct Box { float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
             bool empty() const { return x1 <= x0; }
             bool contains(juce::Point<float> p) const { return p.x >= x0 && p.x <= x1 && p.y >= y0 && p.y <= y1; } };
struct Skin {
    std::array<Box, bt::kParts> box {}, extra {};
    std::array<std::vector<juce::Point<float>>, bt::kParts> seats {};
    Box podium {};
};

// the Hall (4.11.3, the low view): each part's seats (its instruments) and the area that answers a click
inline const Skin& hall() {
    static const Skin s = [] { Skin k;
        k.box[bt::Fl] = {520, 440, 736, 530}; k.seats[bt::Fl] = {{548, 471}, {629, 463}, {709, 459}};
        k.box[bt::Ob] = {762, 439, 975, 525}; k.seats[bt::Ob] = {{788, 459}, {867, 461}, {947, 467}};
        k.box[bt::Cl] = {553, 429, 772, 512}; k.seats[bt::Cl] = {{579, 456}, {664, 450}, {747, 448}};
        k.box[bt::Bn] = {779, 407, 1002, 514}; k.seats[bt::Bn] = {{805, 443}, {888, 446}, {974, 452}};
        k.box[bt::Hn] = {351, 404, 614, 501}; k.seats[bt::Hn] = {{380, 449}, {453, 440}, {522, 433}, {588, 428}};
        k.box[bt::Tp] = {673, 399, 863, 470}; k.seats[bt::Tp] = {{697, 421}, {768, 420}, {839, 421}};
        k.box[bt::Tb] = {888, 389, 1094, 489}; k.seats[bt::Tb] = {{914, 421}, {989, 426}, {1066, 433}};
        k.box[bt::Tu] = {1116, 402, 1179, 500}; k.seats[bt::Tu] = {{1148, 440}};
        k.box[bt::Ti] = {391, 372, 633, 446}; k.seats[bt::Ti] = {{416, 405}, {485, 400}, {548, 396}, {610, 392}};
        k.box[bt::Gl] = {925, 381, 975, 442}; k.seats[bt::Gl] = {{951, 401}};
        k.box[bt::Hp] = {1246, 467, 1338, 630}; k.seats[bt::Hp] = {{1292, 547}};
        k.box[bt::V1] = {40, 535, 572, 752}; k.seats[bt::V1] = {{527, 664}, {405, 671}, {476, 628}, {294, 672}, {359, 633}, {426, 603}, {185, 671}, {252, 635}, {317, 605}, {380, 582}, {88, 665}, {174, 624}, {255, 591}, {331, 566}};
        k.box[bt::V2] = {356, 486, 664, 691}; k.seats[bt::V2] = {{624, 619}, {545, 601}, {616, 583}, {498, 579}, {586, 558}, {440, 564}, {509, 546}, {577, 534}, {390, 549}, {451, 534}, {510, 523}, {567, 514}};
        k.box[bt::Va] = {655, 492, 881, 668}; k.seats[bt::Va] = {{768, 599}, {727, 569}, {809, 569}, {703, 543}, {768, 541}, {833, 543}, {685, 522}, {740, 520}, {796, 520}, {851, 522}};
        k.box[bt::Vc] = {859, 503, 1249, 730}; k.seats[bt::Vc] = {{898, 610}, {987, 645}, {903, 575}, {1008, 602}, {1105, 648}, {941, 553}, {1071, 585}, {1201, 641}};
        k.box[bt::Cb] = {919, 433, 1525, 745}; k.seats[bt::Cb] = {{953, 515}, {1106, 546}, {1271, 604}, {1057, 511}, {1241, 556}, {1457, 641}};
        k.box[bt::Pn1] = {712, 328, 842, 428}; k.seats[bt::Pn1] = {{783, 393}};
        k.box[bt::Pn2] = {180, 385, 296, 466}; k.seats[bt::Pn2] = {{235, 425}};
        k.box[bt::Bd] = {302, 381, 364, 465}; k.seats[bt::Bd] = {{333, 420}};
        k.box[bt::Sn] = {984, 385, 1121, 455}; k.seats[bt::Sn] = {{1010, 406}, {1052, 409}, {1094, 413}};
        k.extra[bt::Cy] = {1351, 382, 1424, 481};   // the gong, also the cymbals'
        k.box[bt::Cy] = {1138, 381, 1325, 478}; k.seats[bt::Cy] = {{1168, 416}, {1228, 423}, {1292, 431}, {1217, 414}};
        k.box[bt::Tm] = {999, 378, 1139, 446}; k.seats[bt::Tm] = {{1025, 398}, {1068, 401}, {1113, 405}};
        k.box[bt::Fr1] = {110, 470, 300, 532}; k.seats[bt::Fr1] = {{200, 500}};
        k.box[bt::Fr2] = {1340, 486, 1480, 534}; k.seats[bt::Fr2] = {{1415, 505}};
        k.podium = {690, 660, 850, 870};
        return k; }();
    return s;
}

// the Showroom (4.4): one of each, on the rug; the areas are wider than the slim instruments
inline const Skin& showroom() {
    static const Skin s = [] { Skin k;
        k.box[bt::Fl] = {1245, 545, 1299, 785}; k.seats[bt::Fl] = {{1275, 665}};
        k.box[bt::Ob] = {1299, 550, 1346, 780}; k.seats[bt::Ob] = {{1325, 665}};
        k.box[bt::Cl] = {1346, 550, 1395, 785}; k.seats[bt::Cl] = {{1370, 665}};
        k.box[bt::Bn] = {1395, 345, 1460, 785}; k.seats[bt::Bn] = {{1425, 560}};
        k.box[bt::Hn] = {662, 612, 842, 762}; k.seats[bt::Hn] = {{752, 700}};
        k.box[bt::Tp] = {872, 568, 940, 750}; k.seats[bt::Tp] = {{906, 655}};
        k.box[bt::Tb] = {948, 405, 1062, 750}; k.seats[bt::Tb] = {{1005, 590}};
        k.box[bt::Tu] = {1062, 425, 1240, 770}; k.seats[bt::Tu] = {{1158, 585}};
        k.box[bt::Ti] = {500, 292, 732, 365}; k.seats[bt::Ti] = {{548, 328}, {615, 328}, {690, 328}};
        k.box[bt::Gl] = {532, 368, 642, 468}; k.seats[bt::Gl] = {{586, 405}};
        k.box[bt::Hp] = {1180, 258, 1338, 535}; k.seats[bt::Hp] = {{1262, 400}};
        k.box[bt::V1] = {330, 550, 420, 795}; k.seats[bt::V1] = {{375, 690}};
        k.box[bt::V2] = {438, 585, 520, 790}; k.seats[bt::V2] = {{480, 695}};
        k.box[bt::Va] = {538, 578, 618, 790}; k.seats[bt::Va] = {{580, 690}};
        k.box[bt::Vc] = {460, 365, 585, 655}; k.seats[bt::Vc] = {{522, 515}};
        k.box[bt::Cb] = {250, 200, 460, 690}; k.seats[bt::Cb] = {{350, 450}};
        k.box[bt::Pn1] = {625, 182, 1072, 645}; k.seats[bt::Pn1] = {{855, 430}};
        k.box[bt::Pn2] = {90, 545, 230, 665}; k.seats[bt::Pn2] = {{160, 605}};
        k.box[bt::Bd] = {392, 268, 497, 402}; k.seats[bt::Bd] = {{447, 325}};
        k.box[bt::Sn] = {1088, 315, 1152, 405}; k.seats[bt::Sn] = {{1120, 330}};
        k.box[bt::Cy] = {1348, 272, 1438, 470}; k.seats[bt::Cy] = {{1392, 300}};
        k.box[bt::Tm] = {1055, 262, 1197, 316}; k.seats[bt::Tm] = {{1078, 288}, {1125, 288}, {1168, 290}};
        k.box[bt::Fr1] = {40, 380, 200, 500}; k.seats[bt::Fr1] = {{115, 440}};
        k.box[bt::Fr2] = {1455, 560, 1530, 690}; k.seats[bt::Fr2] = {{1492, 625}};
        k.podium = {0, 0, 0, 0};   // no conductor's stand in the showroom
        return k; }();
    return s;
}

// skin 0 = the Hall, 2 = the Showroom
inline const Skin& skin(int s) { return s == 2 ? showroom() : hall(); }
inline juce::Point<float> pin(int s, int p) {
    const auto& v = skin(s).seats[(size_t) juce::jlimit(0, bt::kParts - 1, p)];
    if (v.empty()) return {768, 400};
    float x = 0, y = 0; for (auto& q : v) { x += q.x; y += q.y; }
    return {x / v.size(), y / v.size()};
}
inline char labelSide(int s, int p) { const auto c = pin(s, p); return c.x < 568 ? 'L' : c.x > 968 ? 'R' : 'U'; }
// the part a click in the picture belongs to: among the boxes it falls in, the one with the nearest seat;
// outside every box, the nearest seat if it is close enough
inline int pick(int s, juce::Point<float> at, float reach = 90.0f) {
    const auto& k = skin(s);
    int best = -1, near = -1; float bd = 1e9f, nd = 1e9f;
    for (int p = 0; p < bt::kParts; ++p) {
        float d = 1e9f;
        for (auto& q : k.seats[(size_t) p]) d = std::min(d, q.getDistanceFrom(at));
        if ((k.box[(size_t) p].contains(at) || k.extra[(size_t) p].contains(at)) && d < bd) { bd = d; best = p; }
        if (d < nd) { nd = d; near = p; }
    }
    return best >= 0 ? best : nd < reach ? near : -1;
}

} // namespace photostage
