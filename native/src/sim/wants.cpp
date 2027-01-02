#include "sim/wants.h"
#include "sim/will.h"

#include <algorithm>

using namespace mind;

namespace will {
const char* name(Want c) {
    static const char* N[] = {"fed", "whole", "safe", "rest", "clean", "cover", "warm", "relief", "company", "close", "well", "even", "peace", "mourn", "power",
                              "standing", "own", "place", "word", "free", "box", "human", "know", "fun", "make", "tell", "quiet", "weep", "wrath", "cheer"};
    static_assert(sizeof(N) / sizeof(N[0]) == WANTS);
    return N[int(c)];
}

// Row by row in the order of Deed: what it is good for in any case, and so much more the more there is in it; what stands against it; how
// many seconds one stays with it. The figures were measured from three hours of what they used to do, then set by hand where that made no sense.
static constexpr std::array<float, BARS> bars(std::initializer_list<std::pair<Bar, float>> l) {
    std::array<float, BARS> b{};
    for (auto [k, x] : l) b[size_t(k)] = x;
    return b;
}
const Nature& traits(Deed d) {
    using G = Nature::Good;
    static constexpr Nature N[] = {
        /* rest      */ {0, {G{Want::Rest, 0.95f, 0.05f}, G{Want::Quiet, 0.15f, 0}}, bars({}), 8, 45},
        /* look      */ {0.25f, {G{Want::Fun, 0.15f, 0.9f}, G{Want::Know, 0.15f, 0.7f}, G{Want::Quiet, 0.1f, 0.1f}}, bars({{Bar::Gloom, 0.2f}, {Bar::Ache, 0.3f}}), 3, 10},
        /* wander    */ {0.2f, {G{Want::Fun, 0.35f, 0.85f}, G{Want::Know, 0.25f, 0.55f}, G{Want::Quiet, 0.05f, 0.95f}}, bars({{Bar::Gloom, 0.6f}, {Bar::Sloth, 0.45f}, {Bar::Fright, 0.45f}, {Bar::Heat, 0.15f}, {Bar::Ache, 0.5f}}), 6, 22},
        /* greet     */ {0.2f, {G{Want::Company, 0.3f, 0.45f}, G{Want::Know, 0.1f, 0.75f}, G{Want::Close, 0.35f, 0.1f}}, bars({{Bar::Hate, 0.4f}, {Bar::Fright, 0.25f}, {Bar::Heat, 0.6f}, {Bar::Gloom, 0.20f}, {Bar::Ache, 0.36f}}), 2, 8},
        /* chat      */ {0.2f, {G{Want::Fun, 0.45f, 1.2f}, G{Want::Close, 0.5f, 0.1f}, G{Want::Tell, 0.35f, 0.4f}, G{Want::Company, 0.65f, 0.45f}}, bars({{Bar::Hate, 0.32f}, {Bar::Fright, 0.32f}, {Bar::Heat, 0.75f}, {Bar::Ache, 0.36f}}), 3, 12},
        /* rumour    */ {0.2f, {G{Want::Tell, 0.55f, 0.25f}, G{Want::Standing, 0, 0.5f}, G{Want::Company, 0, 0.35f}}, bars({{Bar::Hate, 0.35f}, {Bar::Fright, 0.5f}, {Bar::Heat, 0.45f}, {Bar::Gloom, 0.7f}, {Bar::Ache, 0.6f}}), 3, 12},
        /* insult    */ {0.05f, {G{Want::Even, 1.1f, 0}}, bars({{Bar::Manners, 0.25f}, {Bar::Awe, 0.5f}, {Bar::Fond, 0.3f}, {Bar::Gloom, 0.55f}, {Bar::Ache, 0.6f}}), 2, 5},
        /* mock      */ {0, {G{Want::Power, 0.2f, 0.55f}, G{Want::Fun, 0.15f, 0.4f}, G{Want::Even, 0.25f, 0.1f}, G{Want::Standing, 0, 0.2f}}, bars({{Bar::Awe, 0.6f}, {Bar::Fond, 0.55f}, {Bar::Manners, 0.2f}, {Bar::Scruple, 0.25f}, {Bar::Pity, 0.3f}, {Bar::Gloom, 0.3f}, {Bar::Ache, 1.2f}}), 3, 8},
        /* shove     */ {-0.1f, {G{Want::Even, 0.65f, 0.2f}, G{Want::Place, 0, 0.5f}}, bars({{Bar::Awe, 0.65f}, {Bar::Fond, 0.4f}, {Bar::Manners, 0.1f}, {Bar::Ache, 0.5f}}), 1.5, 4},
        /* fight     */ {-0.25f, {G{Want::Even, 1.1f, 0.25f}, G{Want::Place, 0, 0.35f}, G{Want::Standing, 0, 0.1f}}, bars({{Bar::Fright, 0.65f}, {Bar::Awe, 0.35f}, {Bar::Fond, 0.45f}, {Bar::Manners, 0.05f}, {Bar::Ache, 0.3f}}), 4, 22},
        /* bully     */ {0, {G{Want::Power, 0.45f, 0.45f}, G{Want::Even, 0.3f, 0.1f}, G{Want::Standing, 0.15f, 0.35f}}, bars({{Bar::Pity, 0.7f}, {Bar::Fond, 0.4f}, {Bar::Fright, 0.25f}, {Bar::Scruple, 0.25f}, {Bar::Ache, 0.7f}}), 4, 14},
        /* skin      */ {-0.1f, {G{Want::Fed, 0.85f, 0.2f}, G{Want::Own, 0, 0.5f}, G{Want::Power, 0.15f, 0}}, bars({{Bar::Pity, 0.95f}, {Bar::Fond, 0.45f}, {Bar::Scruple, 0.45f}}), 5, 20},
        /* rob       */ {0, {G{Want::Own, 0.15f, 0.75f}, G{Want::Fed, 0.2f, 0}, G{Want::Even, 0.1f, 0.05f}}, bars({{Bar::Scruple, 0.4f}, {Bar::Pity, 0.4f}, {Bar::Fond, 0.5f}, {Bar::Awe, 0.4f}, {Bar::Gloom, 0.5f}, {Bar::Ache, 0.6f}}), 3, 8},
        /* flee      */ {0.15f, {G{Want::Safe, 0.5f, 0.8f}}, bars({{Bar::Heat, 0.6f}}), 2, 9},
        /* hide      */ {-0.05f, {G{Want::Safe, 0.4f, 0.1f}, G{Want::Cover, 0.25f, 0.55f}, G{Want::Quiet, 0.35f, 0}}, bars({{Bar::Heat, 0.35f}}), 8, 40},
        /* help      */ {0.4f, {G{Want::Well, 0.95f, 0.95f}, G{Want::Close, 0, 0.15f}}, bars({{Bar::Hate, 0.25f}, {Bar::Sloth, 0.1f}, {Bar::Ache, 0.3f}}), 4, 12},
        /* comfort   */ {0.2f, {G{Want::Well, 0.85f, 0.25f}, G{Want::Close, 0, 0.15f}}, bars({{Bar::Hate, 0.35f}, {Bar::Heat, 0.5f}, {Bar::Ache, 0.5f}}), 10, 30},
        /* share     */ {0, {G{Want::Well, 0.4f, 0.35f}, G{Want::Close, 0.25f, 0.3f}}, bars({{Bar::Hate, 0.4f}, {Bar::Heat, 0.35f}, {Bar::Ache, 0.8f}}), 4, 8},
        /* eat       */ {0.1f, {G{Want::Fed, 0.75f, 0.35f}, G{Want::Own, 0.3f, 0.35f}}, bars({{Bar::Fright, 0.5f}, {Bar::Gloom, 0.35f}}), 5, 20},
        /* seek      */ {0.2f, {G{Want::Fed, 0.5f, 0.2f}}, bars({{Bar::Gloom, 0.4f}}), 4, 14},
        /* hoard     */ {-0.4f, {G{Want::Own, 0.85f, 0}, G{Want::Standing, 0.45f, 0}, G{Want::Power, 0.2f, 0}}, bars({{Bar::Sloth, 0.5f}, {Bar::Ache, 0.5f}}), 10, 45},
        /* toll      */ {-0.05f, {G{Want::Own, 0.7f, 0.25f}, G{Want::Standing, 0.5f, 0.2f}}, bars({{Bar::Fond, 0.4f}, {Bar::Awe, 0.4f}, {Bar::Ache, 0.5f}}), 4, 8},
        /* claim     */ {0.2f, {G{Want::Place, 0.8f, 0}, G{Want::Standing, 0.25f, 0}}, bars({{Bar::Gloom, 0.35f}, {Bar::Awe, 0.5f}, {Bar::Ache, 0.5f}}), 5, 15},
        /* hold      */ {0.2f, {G{Want::Place, 0.85f, 0.3f}}, bars({}), 15, 60},
        /* hire      */ {0, {G{Want::Safe, 0.3f, 0.55f}}, bars({}), 4, 10},
        /* borrow    */ {0, {G{Want::Fed, 0.45f, 0.2f}, G{Want::Own, 0.2f, 0}}, bars({{Bar::Hate, 0.7f}, {Bar::Ache, 0.3f}}), 4, 10},
        /* escape    */ {0.1f, {G{Want::Free, 0.3f, 0.85f}, G{Want::Know, 0.2f, 0.4f}, G{Want::Safe, 0, 0.05f}}, bars({{Bar::Gloom, 0.4f}}), 8, 40},
        /* plot      */ {0.15f, {G{Want::Free, 0.9f, 0}}, bars({{Bar::Gloom, 0.6f}, {Bar::Fright, 0.3f}, {Bar::Sloth, 0.25f}}), 10, 30},
        /* rally     */ {0.2f, {G{Want::Standing, 0.9f, 0}, G{Want::Company, 0.35f, 0}, G{Want::Free, 0.05f, 0}}, bars({{Bar::Hate, 0.6f}, {Bar::Fright, 0.5f}, {Bar::Ache, 0.7f}}), 5, 20},
        /* lick      */ {-0.2f, {G{Want::Fed, 0.35f, 0}, G{Want::Fun, 0.3f, 0}}, bars({}), 4, 14},
        /* groom     */ {0.1f, {G{Want::Clean, 0.6f, 0.55f}, G{Want::Standing, 0.05f, 0.15f}, G{Want::Fun, 0.05f, 0.05f}}, bars({{Bar::Gloom, 0.15f}, {Bar::Ache, 0.2f}}), 8, 28},
        /* scrub     */ {0.15f, {G{Want::Clean, 0.7f, 0.45f}, G{Want::Standing, 0.1f, 0.1f}, G{Want::Word, 0.1f, 0.2f}}, bars({{Bar::Sloth, 0.4f}, {Bar::Gloom, 0.2f}, {Bar::Fright, 0.5f}, {Bar::Ache, 0.7f}}), 14, 50},
        /* sleep     */ {-0.25f, {G{Want::Rest, 0.85f, 0}}, bars({}), 60, 600},
        /* play      */ {0.2f, {G{Want::Fun, 0.7f, 0.7f}}, bars({{Bar::Fright, 0.7f}, {Bar::Gloom, 0.65f}, {Bar::Heat, 0.3f}, {Bar::Ache, 0.7f}}), 14, 50},
        /* hum       */ {0.05f, {G{Want::Cheer, 1.15f, 0}}, bars({{Bar::Fright, 0.7f}, {Bar::Heat, 0.45f}, {Bar::Ache, 0.7f}}), 8, 26},
        /* sulk      */ {-0.1f, {G{Want::Weep, 0.55f, 0}, G{Want::Quiet, 0.25f, 0}}, bars({}), 12, 45},
        /* glare     */ {-0.3f, {G{Want::Even, 0.9f, 0}, G{Want::Wrath, 0.25f, 0}}, bars({{Bar::Fright, 0.4f}}), 5, 16},
        /* mourn     */ {0.1f, {G{Want::Mourn, 1.25f, 0}, G{Want::Close, 0.6f, 0}, G{Want::Own, 0, 0.25f}}, bars({}), 14, 60},
        /* swat      */ {0.25f, {G{Want::Clean, 0.5f, 0}, G{Want::Quiet, 0.5f, 0}, G{Want::Wrath, 0.6f, 0}}, bars({{Bar::Gloom, 1}}), 2, 6},
        /* eatfly    */ {-0.25f, {G{Want::Fed, 0.3f, 0}, G{Want::Wrath, 0.45f, 0}}, bars({{Bar::Ache, 0.5f}}), 3, 6},
        /* pick      */ {0.1f, {G{Want::Safe, 0.35f, 0.2f}, G{Want::Own, 0.3f, 0.3f}, G{Want::Know, 0.3f, 0}, G{Want::Wrath, 0.2f, 0}}, bars({}), 2, 6},
        /* stab      */ {-0.2f, {G{Want::Even, 0.9f, 0.45f}, G{Want::Power, 0.25f, 0.1f}, G{Want::Safe, 0.1f, 0.3f}}, bars({{Bar::Pity, 1}, {Bar::Fond, 0.5f}}), 2, 7},
        /* threat    */ {0.05f, {G{Want::Own, 0.2f, 0.5f}, G{Want::Standing, 0.5f, 0}, G{Want::Even, 0.45f, 0}}, bars({{Bar::Fright, 0.4f}, {Bar::Fond, 0.5f}, {Bar::Awe, 0.4f}, {Bar::Ache, 0.4f}}), 4, 10},
        /* wall      */ {-0.25f, {G{Want::Wrath, 0.95f, 0}}, bars({{Bar::Gloom, 0.2f}}), 4, 12},
        /* beg       */ {0, {G{Want::Safe, 0.65f, 0.5f}}, bars({{Bar::Heat, 0.7f}, {Bar::Gloom, 0.45f}}), 3, 12},
        /* strike    */ {-0.25f, {G{Want::Wrath, 0.7f, 0}}, bars({{Bar::Fright, 0.6f}}), 2, 5},
        /* bolt      */ {-0.25f, {G{Want::Free, 0, 2.95f}, G{Want::Safe, 0.5f, 0.25f}}, bars({{Bar::Gloom, 0.65f}}), 3, 8},
        /* knock     */ {0.1f, {G{Want::Free, 0.4f, 0.2f}, G{Want::Fed, 0.25f, 0.1f}, G{Want::Fun, 0.2f, 0}}, bars({{Bar::Fright, 0.3f}, {Bar::Gloom, 0.6f}}), 5, 16},
        /* trap      */ {0.2f, {G{Want::Even, 0.8f, 0.2f}, G{Want::Power, 0.35f, 0.1f}, G{Want::Own, 0, 0.4f}, G{Want::Safe, 0.3f, 0.4f}}, bars({{Bar::Scruple, 0.4f}, {Bar::Fond, 0.65f}, {Bar::Pity, 0.8f}, {Bar::Gloom, 0.5f}, {Bar::Ache, 0.8f}}), 2, 8},
        /* nurse     */ {0.2f, {G{Want::Well, 0.75f, 0.6f}, G{Want::Close, 0.1f, 0.5f}}, bars({{Bar::Hate, 0.3f}, {Bar::Fright, 0.1f}, {Bar::Heat, 0.25f}, {Bar::Ache, 0.3f}}), 8, 30},
        /* shield    */ {0.2f, {G{Want::Close, 0.7f, 0.55f}, G{Want::Well, 0.85f, 0}}, bars({}), 5, 20},
        /* offer     */ {0.35f, {G{Want::Safe, 1, 0.35f}, G{Want::Even, 0.4f, 0.2f}}, bars({{Bar::Pity, 0.55f}, {Bar::Fond, 0.5f}, {Bar::Gloom, 0.3f}}), 3, 7},
        /* drag      */ {0.2f, {G{Want::Well, 0.9f, 0.4f}, G{Want::Close, 0, 0.4f}}, bars({{Bar::Hate, 0.3f}, {Bar::Fright, 0.25f}, {Bar::Ache, 0.4f}}), 4, 14},
        /* stroll    */ {0.2f, {G{Want::Fun, 0.75f, 0.5f}, G{Want::Know, 0.3f, 0.6f}}, bars({{Bar::Sloth, 0.25f}, {Bar::Gloom, 0.6f}, {Bar::Fright, 0.3f}, {Bar::Heat, 0.2f}, {Bar::Ache, 0.8f}}), 12, 48},
        /* explore   */ {0.2f, {G{Want::Know, 0.85f, 0.4f}, G{Want::Make, 0.1f, 0.25f}}, bars({{Bar::Sloth, 0.45f}, {Bar::Gloom, 0.45f}, {Bar::Fright, 0.4f}, {Bar::Heat, 0.2f}, {Bar::Ache, 0.8f}}), 14, 55},
        /* patrol    */ {0.12f, {G{Want::Place, 0.45f, 0.45f}, G{Want::Standing, 0.2f, 0.15f}}, bars({{Bar::Sloth, 0.35f}, {Bar::Gloom, 0.35f}, {Bar::Fright, 0.4f}, {Bar::Heat, 0.1f}, {Bar::Ache, 0.8f}}), 18, 65},
        /* strut     */ {-0.15f, {G{Want::Cheer, 0.6f, 0}, G{Want::Standing, 0.6f, 0.1f}}, bars({{Bar::Fright, 0.5f}, {Bar::Heat, 0.5f}, {Bar::Gloom, 0.6f}, {Bar::Ache, 0.8f}}), 8, 22},
        /* pant      */ {-0.05f, {G{Want::Relief, 0.05f, 0.5f}, G{Want::Rest, 0.25f, 0}}, bars({{Bar::Fright, 0.55f}}), 4, 11},
        /* checkup   */ {0.2f, {G{Want::Whole, 0.4f, 0.5f}}, bars({{Bar::Heat, 0.35f}, {Bar::Gloom, 0.5f}}), 6, 16},
        /* lickwound */ {0.2f, {G{Want::Whole, 0.35f, 0.65f}, G{Want::Well, 0.65f, 0.2f}, G{Want::Close, 0.15f, 0.6f}}, bars({{Bar::Hate, 0.55f}, {Bar::Heat, 0.3f}, {Bar::Ache, 0.3f}}), 7, 20},
        /* dress     */ {0.2f, {G{Want::Whole, 0.3f, 0.9f}, G{Want::Well, 0.4f, 0.65f}, G{Want::Close, 0.2f, 0.6f}}, bars({{Bar::Gloom, 0.25f}, {Bar::Hate, 0.4f}, {Bar::Heat, 0.3f}, {Bar::Ache, 0.3f}}), 7, 22},
        /* sob       */ {0, {G{Want::Weep, 0.75f, 0.25f}}, bars({{Bar::Heat, 0.4f}}), 9, 35},
        /* tellon    */ {0.4f, {G{Want::Even, 0.35f, 0.45f}, G{Want::Tell, 0.6f, 0.55f}, G{Want::Close, 0.4f, 0.15f}}, bars({{Bar::Fright, 0.25f}, {Bar::Gloom, 0.25f}, {Bar::Ache, 0.5f}}), 5, 12},
        /* mediate   */ {0.3f, {G{Want::Well, 1.1f, 0}, G{Want::Standing, 0.05f, 0.35f}, G{Want::Quiet, 0.1f, 0.05f}}, bars({{Bar::Fright, 0.4f}, {Bar::Ache, 0.5f}}), 7, 20},
        /* command   */ {0.2f, {G{Want::Standing, 1.05f, 0.85f}, G{Want::Safe, 0.2f, 0.15f}}, bars({{Bar::Fright, 0.75f}, {Bar::Gloom, 0.4f}, {Bar::Ache, 0.7f}}), 6, 24},
        /* negotiate */ {-0.15f, {G{Want::Make, 0.9f, 0.3f}, G{Want::Safe, 0.4f, 0.1f}, G{Want::Own, 0.2f, 0.15f}}, bars({{Bar::Heat, 0.4f}, {Bar::Ache, 0.7f}}), 5, 15},
        /* retreat   */ {-0.2f, {G{Want::Safe, 0.6f, 0.35f}, G{Want::Make, 0.5f, 0.6f}}, bars({{Bar::Heat, 0.3f}}), 3, 12},
        /* watch     */ {0.2f, {G{Want::Know, 0.75f, 0.35f}, G{Want::Fun, 0.2f, 0.95f}, G{Want::Power, 0.25f, 0}}, bars({{Bar::Fright, 0.3f}, {Bar::Gloom, 0.5f}, {Bar::Ache, 0.3f}}), 8, 30},
        /* sorry     */ {0.2f, {G{Want::Peace, 0.7f, 1.25f}}, bars({{Bar::Heat, 0.35f}}), 4, 10},
        /* stake     */ {-0.1f, {G{Want::Place, 1, 0}, G{Want::Own, 0.35f, 0}, G{Want::Standing, 0.1f, 0}}, bars({{Bar::Gloom, 0.4f}, {Bar::Fright, 0.45f}, {Bar::Ache, 0.8f}}), 7, 20},
        /* stash     */ {0.2f, {G{Want::Own, 0.2f, 0.95f}}, bars({{Bar::Fright, 0.45f}, {Bar::Ache, 0.5f}}), 5, 12},
        /* burgle    */ {0.05f, {G{Want::Own, 0.3f, 0.75f}, G{Want::Fed, 0.2f, 0}, G{Want::Even, 0.2f, 0}}, bars({{Bar::Scruple, 0.25f}, {Bar::Pity, 0.5f}, {Bar::Fond, 0.6f}, {Bar::Awe, 0.45f}, {Bar::Ache, 0.5f}}), 5, 15},
        /* striprob  */ {0.1f, {G{Want::Cover, 0.15f, 0.6f}, G{Want::Own, 0.15f, 0.55f}, G{Want::Power, 0.3f, 0.1f}}, bars({{Bar::Scruple, 0.2f}, {Bar::Pity, 0.8f}, {Bar::Fond, 0.7f}, {Bar::Awe, 0.45f}, {Bar::Ache, 0.5f}}), 4, 12},
        /* loot      */ {0.2f, {G{Want::Own, 0.15f, 0.75f}}, bars({{Bar::Scruple, 0.45f}, {Bar::Fond, 0.5f}, {Bar::Fright, 0.15f}}), 5, 12},
        /* gouge     */ {-0.45f, {G{Want::Power, 0.6f, 0.2f}, G{Want::Even, 0.6f, 0.2f}}, bars({{Bar::Pity, 1}, {Bar::Fond, 1}, {Bar::Fright, 0.5f}, {Bar::Gloom, 0.4f}, {Bar::Ache, 0.8f}}), 3, 8},
        /* humiliate */ {-0.25f, {G{Want::Power, 0.9f, 0.1f}, G{Want::Even, 0, 0.2f}}, bars({{Bar::Pity, 0.6f}, {Bar::Fond, 0.75f}, {Bar::Awe, 0.45f}, {Bar::Fright, 0.55f}, {Bar::Gloom, 0.3f}, {Bar::Ache, 1.1f}}), 5, 12},
        /* free      */ {0.15f, {G{Want::Well, 1, 0.15f}, G{Want::Close, 0.55f, 0}, G{Want::Standing, 0, 0.65f}}, bars({{Bar::Hate, 0.5f}, {Bar::Fright, 0.35f}, {Bar::Ache, 0.3f}}), 5, 16},
        /* appeal    */ {0.2f, {G{Want::Box, 1, 0.55f}, G{Want::Human, 0, 0.35f}}, bars({{Bar::Gloom, 0.5f}, {Bar::Fright, 0.5f}}), 4, 12},
        /* board     */ {0.05f, {G{Want::Box, 0.8f, 0.4f}}, bars({{Bar::Gloom, 0.55f}}), 3, 14},
        /* hug       */ {0.1f, {G{Want::Close, 0.95f, 0.3f}, G{Want::Company, 0.15f, 0.6f}}, bars({{Bar::Hate, 0.35f}, {Bar::Heat, 0.45f}, {Bar::Ache, 0.7f}}), 4, 12},
        /* adventure */ {0.15f, {G{Want::Close, 0.6f, 0.1f}, G{Want::Know, 0.5f, 0.6f}, G{Want::Fun, 0.3f, 0.9f}}, bars({{Bar::Fright, 0.45f}, {Bar::Gloom, 0.7f}, {Bar::Ache, 1.2f}}), 25, 120},
        /* attend    */ {0.2f, {G{Want::Well, 0.3f, 0.4f}, G{Want::Close, 0.4f, 0.2f}, G{Want::Word, 0.3f, 0.7f}}, bars({{Bar::Heat, 0.3f}, {Bar::Ache, 0.5f}}), 12, 60},
        /* check     */ {0.2f, {G{Want::Close, 0.5f, 1}, G{Want::Mourn, 0.5f, 0.8f}, G{Want::Well, 0.4f, 0.4f}}, bars({}), 4, 12},
        /* haul      */ {-0.1f, {G{Want::Mourn, 0.4f, 0.4f}, G{Want::Word, 0.2f, 0.8f}, G{Want::Close, 0.2f, 0.1f}}, bars({{Bar::Ache, 0.3f}}), 8, 45},
        /* vow       */ {0.1f, {G{Want::Even, 0.9f, 0.6f}, G{Want::Wrath, 0.4f, 0}}, bars({{Bar::Gloom, 0.3f}}), 4, 10},
        /* console   */ {0.3f, {G{Want::Well, 0.85f, 0.3f}, G{Want::Close, 0.25f, 0.45f}}, bars({{Bar::Hate, 0.45f}, {Bar::Heat, 0.45f}, {Bar::Fright, 0.45f}, {Bar::Ache, 0.95f}}), 10, 30},
        /* putty     */ {0.2f, {G{Want::Whole, 0.4f, 0.9f}, G{Want::Well, 0.5f, 0.6f}, G{Want::Close, 0.3f, 0.5f}}, bars({{Bar::Gloom, 0.4f}, {Bar::Hate, 0.3f}}), 7, 20},
        /* shoot     */ {0, {G{Want::Even, 0.85f, 0.6f}, G{Want::Power, 0.3f, 0.2f}, G{Want::Safe, 0.1f, 0.3f}}, bars({{Bar::Pity, 0.6f}, {Bar::Fond, 1}}), 2, 6},
        /* craft     */ {0.2f, {G{Want::Make, 0.35f, 0.75f}}, bars({{Bar::Gloom, 0.6f}, {Bar::Heat, 0.3f}, {Bar::Ache, 0.8f}}), 10, 40},
        /* invent    */ {-0.1f, {G{Want::Make, 0.95f, 0.4f}, G{Want::Know, 0, 0.35f}}, bars({{Bar::Fright, 0.65f}, {Bar::Gloom, 0.6f}, {Bar::Sloth, 0.45f}, {Bar::Heat, 0.8f}, {Bar::Ache, 0.8f}}), 16, 60},
        /* asklead   */ {0.15f, {G{Want::Human, 0.3f, 0.3f}, G{Want::Own, 0.3f, 0.4f}, G{Want::Standing, 0.1f, 0.25f}}, bars({{Bar::Fright, 0.6f}}), 4, 10},
        /* teach     */ {0, {G{Want::Close, 0.75f, 0.15f}, G{Want::Standing, 0, 0.55f}, G{Want::Well, 0.15f, 0.1f}}, bars({{Bar::Heat, 0.4f}, {Bar::Ache, 0.7f}}), 10, 30},
        /* warn      */ {0.2f, {G{Want::Tell, 0.8f, 0.7f}, G{Want::Well, 0.55f, 0.1f}}, bars({{Bar::Gloom, 0.7f}, {Bar::Ache, 0.3f}}), 3, 9},
        /* seekhand  */ {0.05f, {G{Want::Human, 0, 2.25f}}, bars({{Bar::Fright, 1}, {Bar::Heat, 0.4f}}), 4, 16},
        /* bale      */ {0.2f, {G{Want::Place, 0.3f, 0.6f}, G{Want::Own, 0.25f, 0.6f}, G{Want::Rest, 0, 0.1f}}, bars({{Bar::Fright, 0.55f}, {Bar::Gloom, 0.45f}, {Bar::Ache, 0.5f}}), 8, 30},
        /* nest      */ {0.1f, {G{Want::Rest, 0.85f, 0}, G{Want::Quiet, 0.65f, 0}}, bars({{Bar::Heat, 0.4f}, {Bar::Fright, 0.3f}}), 18, 90},
        /* feast     */ {0.2f, {G{Want::Own, 0.85f, 0.95f}, G{Want::Fun, 0.4f, 0.6f}}, bars({}), 12, 45},
        /* pee       */ {-0.4f, {G{Want::Relief, 0.15f, 1.4f}}, bars({{Bar::Fright, 0.1f}}), 5, 12},
        /* holdarm   */ {0.15f, {G{Want::Word, 0.55f, 0.35f}, G{Want::Power, 0.45f, 0.05f}, G{Want::Even, 0.05f, 0.1f}}, bars({{Bar::Pity, 0.4f}, {Bar::Fond, 0.9f}, {Bar::Awe, 0.4f}}), 4, 15},
        /* hauloff   */ {0.2f, {G{Want::Power, 0.7f, 0}, G{Want::Even, 0.1f, 0.1f}}, bars({{Bar::Pity, 0.5f}, {Bar::Fond, 0.85f}}), 6, 25},
        /* quarrel   */ {-0.2f, {G{Want::Even, 1.2f, 0}, G{Want::Place, 0, 0.45f}}, bars({{Bar::Fond, 0.3f}, {Bar::Fright, 0.5f}, {Bar::Manners, 0.15f}, {Bar::Gloom, 0.5f}, {Bar::Ache, 0.4f}}), 5, 20},
        /* grapple   */ {0.6f, {G{Want::Power, 0.5f, 0.2f}, G{Want::Even, 0.6f, 0.2f}, G{Want::Word, 0.4f, 0}}, bars({}), 4, 15},
        /* dig       */ {0.2f, {G{Want::Free, 0.8f, 0.2f}, G{Want::Make, 0.2f, 0}}, bars({{Bar::Gloom, 0.5f}, {Bar::Sloth, 0.3f}, {Bar::Ache, 0.8f}}), 20, 90},
        /* slip      */ {0.5f, {G{Want::Safe, 0.6f, 0}, G{Want::Free, 0.8f, 0.2f}}, bars({}), 5, 20},
        /* web       */ {0.1f, {G{Want::Make, 0.6f, 0.2f}, G{Want::Own, 0.3f, 0.1f}}, bars({{Bar::Fright, 0.4f}, {Bar::Ache, 0.8f}}), 12, 45},
        /* swindle   */ {0.2f, {G{Want::Own, 0.8f, 0.3f}}, bars({{Bar::Fright, 0.4f}, {Bar::Ache, 0.5f}}), 6, 20},
        /* body      */ {0.3f, {G{Want::Safe, 0.6f, 0}, G{Want::Word, 0.3f, 0.2f}}, bars({}), 6, 25},
        /* make      */ {0.1f, {G{Want::Make, 0.7f, 0.2f}, G{Want::Free, 0.2f, 0.1f}}, bars({{Bar::Fright, 0.4f}, {Bar::Ache, 0.8f}}), 12, 45},
        /* court     */ {0.8f, {G{Want::Word, 1, 0.3f}}, bars({}), 8, 40},
        /* return    */ {0.4f, {G{Want::Rest, 0.3f, 0}, G{Want::Word, 0.6f, 0}, G{Want::Place, 0.2f, 0}}, bars({}), 4, 30},
        /* warm      */ {0, {G{Want::Warm, 0, 1.55f}}, bars({{Bar::Heat, 0.55f}, {Bar::Fright, 0.05f}}), 14, 60},
        /* cherish   */ {0.2f, {G{Want::Close, 0.3f, 0.7f}, G{Want::Quiet, 0.1f, 0.55f}, G{Want::Mourn, 0.3f, 0.2f}}, bars({{Bar::Heat, 0.6f}, {Bar::Fright, 0.6f}, {Bar::Ache, 0.4f}}), 8, 35},
        /* reclaim   */ {0.2f, {G{Want::Own, 0.5f, 0.45f}, G{Want::Word, 0.45f, 0.45f}, G{Want::Even, 0.45f, 0.1f}}, bars({{Bar::Fright, 0.15f}}), 4, 16},
        /* keep      */ {0.25f, {G{Want::Mourn, 0.6f, 0.6f}, G{Want::Close, 0.4f, 0.5f}, G{Want::Word, 0.3f, 0.2f}}, bars({{Bar::Fright, 0.3f}}), 10, 60},
        /* defend    */ {0.3f, {G{Want::Word, 0.9f, 0.1f}, G{Want::Even, 0.5f, 0.15f}, G{Want::Well, 0.5f, 0}}, bars({}), 4, 20},
        /* server    */ {0.3f, {G{Want::Fed, 0.8f, 0.6f}, G{Want::Own, 0.2f, 0.3f}, G{Want::Fun, 0.1f, 0.25f}}, bars({{Bar::Fright, 0.65f}, {Bar::Ache, 0.7f}}), 5, 20},
        /* journey   */ {0.2f, {G{Want::Know, 0.6f, 0.65f}, G{Want::Fun, 0.2f, 1.35f}, G{Want::Free, 0, 1.15f}}, bars({{Bar::Fright, 0.35f}, {Bar::Gloom, 0.5f}, {Bar::Ache, 0.8f}}), 20, 600},
        /* council   */ {0.15f, {G{Want::Company, 0.45f, 0.45f}, G{Want::Standing, 0.2f, 0.1f}, G{Want::Tell, 0.2f, 0.15f}, G{Want::Word, 0.1f, 0.1f}}, bars({{Bar::Heat, 0.4f}, {Bar::Fright, 0.5f}, {Bar::Ache, 0.6f}}), 10, 60},
        /* beghome   */ {0.4f, {G{Want::Human, 0.7f, 0.35f}, G{Want::Place, 0.5f, 0.3f}, G{Want::Safe, 0.3f, 0.2f}}, bars({}), 6, 20},
        /* fend      */ {0, {G{Want::Safe, 0.2f, 0.4f}, G{Want::Well, 0.2f, 0.8f}, G{Want::Word, 0, 0.8f}}, bars({{Bar::Gloom, 0.3f}}), 4, 25},
        /* raid      */ {0.2f, {G{Want::Word, 0.7f, 0.5f}, G{Want::Even, 0.3f, 0.4f}, G{Want::Free, 0.2f, 0.1f}}, bars({}), 10, 200},
        /* save      */ {0.2f, {G{Want::Well, 0.7f, 0.4f}, G{Want::Word, 0.6f, 0.5f}}, bars({}), 10, 200},
        /* ask       */ {0.15f, {G{Want::Well, 0.4f, 1.3f}, G{Want::Know, 0.25f, 0.55f}, G{Want::Company, 0.15f, 0.5f}}, bars({{Bar::Fright, 0.6f}, {Bar::Hate, 0.5f}, {Bar::Heat, 0.25f}, {Bar::Ache, 0.3f}}), 5, 14},
        /* eye       */ {0.15f, {G{Want::Know, 0.3f, 1.2f}, G{Want::Safe, 0.1f, 0.15f}}, bars({{Bar::Heat, 0.4f}, {Bar::Gloom, 0.4f}, {Bar::Ache, 0.3f}}), 6, 18},
        /* keepoff   */ {0, {G{Want::Quiet, 0.45f, 0.8f}, G{Want::Safe, 0.45f, 0.33f}}, bars({{Bar::Pity, 0.6f}}), 5, 18},
        /* call      */ {0.1f, {G{Want::Well, 0.7f, 0.6f}, G{Want::Tell, 0.2f, 0.55f}, G{Want::Safe, 0.1f, 0.15f}}, bars({{Bar::Hate, 0.3f}, {Bar::Gloom, 0.35f}, {Bar::Ache, 0.3f}}), 4, 12},
        /* go        */ {0.2f, {G{Want::Quiet, 0.3f, 0.2f}, G{Want::Safe, 0.4f, 0.2f}, G{Want::Word, 0.2f, 0.3f}}, bars({}), 2, 20},
    };
    static_assert(sizeof(N) / sizeof(N[0]) == DEED_COUNT);
    return N[d < DEED_COUNT ? d : D_REST];
}

void Wants::look(const Mind& m, const std::array<float, WANTS>& bent) {
    auto E = [&](Emo e) { return m.emo[e]; };
    auto T = [&](Trait t) { return m.trait[t]; };
    auto N = [&](Need n) { return m.need[n]; };
    fear = std::max(E(FEAR), E(PANIC)), hot = std::max(E(RAGE), 0.8f * E(ANGER)), dead = E(DESPAIR);
    cold = sat(1.1f - 1.3f * T(EMPATHY) - 0.35f * m.social), pain = m.painTotal(), strain = m.phys[CORTISOL];
    auto set = [&](Want c, float x) { much[size_t(c)] = clampf(x, 0, 1.4f); };
    // ---- the body
    set(Want::Fed, 0.40f * N(N_FOOD) + 0.30f * sat(m.hunger / 9) + 0.40f * E(CRAVING) + 0.30f * m.starved() + 0.10f * T(GREED));
    set(Want::Whole, 0.30f + 0.70f * pain);
    set(Want::Safe, std::max(E(FEAR), 1.1f * E(PANIC)) + 0.20f * T(COWARD) * m.mood[FEAR]);
    set(Want::Rest, 0.70f * m.phys[FATIGUE] + 0.40f * m.phys[SLEEPDEBT] + 0.25f * T(LAZY) * (1 - m.arousal()) + 0.25f * m.phys[STIFFNESS] + 0.25f * N(N_REST) + 0.5f * dead * dead - 0.25f * m.arousal());
    set(Want::Clean, 0.55f * N(N_CLEAN) + 0.30f * E(DISGUST) + 0.20f * T(CLEAN));
    set(Want::Cover, 0.65f * E(SHAME) + 0.40f * N(N_COVER));
    set(Want::Warm, 0.6f + 0.15f * m.phys[FATIGUE] + 0.15f * E(LONELY));
    set(Want::Relief, 0.9f);
    // ---- the others, as far as they are nobody in particular
    set(Want::Company, 0.45f * N(N_COMPANY) + 0.35f * E(LONELY) + 0.28f * T(SOCIAL) + 0.12f * T(TALKATIVE));
    set(Want::Mourn, 0.9f * E(GRIEF) + 0.12f * T(EMPATHY));
    set(Want::Standing, 0.30f * N(N_STATUS) + 0.38f * T(DOMINANT) + 0.22f * T(PRIDE) + 0.12f * T(VAIN) + 0.35f * E(SWAGGER));
    set(Want::Own, 0.58f * T(GREED) + 0.20f * T(SELFISH) + 0.25f * E(ENVY) + 0.20f * E(CRAVING));
    set(Want::Place, 0.62f * N(N_PRIVACY) + 0.22f * T(DOMINANT) + 0.25f * T(TOUCHY));
    set(Want::Word, 0.45f + 0.35f * T(LOYAL) + 0.20f * T(DUTIFUL));
    // ---- where life leads
    set(Want::Free, 0.55f * N(N_FREEDOM) + 0.30f * m.belief[B_ESCAPE] + 0.25f * m.belief[B_HAND_CRUEL] + 0.12f * T(CLAUSTRO));
    set(Want::Box, m.contrary ? 0.f : 0.50f * N(N_SHIPPING) + 0.40f * m.belief[B_SHIP] + 0.20f * E(HOPE));
    set(Want::Human, std::max(m.trust, 0.f) + 0.35f * m.belief[B_HAND_KIND] + 0.15f * E(LONELY) - 0.8f * m.belief[B_HAND_CRUEL] - 0.5f * m.dread());
    // ---- the mind
    set(Want::Know, 0.42f * E(INTEREST) + 0.40f * T(CURIOUS) + 0.32f * N(N_NOVELTY));
    set(Want::Fun, 0.55f * E(BOREDOM) + 0.25f * T(HUMOUR) + 0.20f * E(JOY) + 0.20f * N(N_NOVELTY) + 0.12f * T(VIGOUR));
    set(Want::Make, 0.60f * T(CLEVER) + 0.25f * T(CURIOUS) + 0.20f * T(FOCUS));
    set(Want::Tell, 0.45f * T(TALKATIVE) + 0.20f * T(LOUD) + 0.20f * m.arousal());
    set(Want::Quiet, 0.35f * (1 - T(SOCIAL)) + 0.35f * N(N_PRIVACY) + 0.20f * T(TOUCHY) + 0.15f * m.strain());
    // ---- what has to come out
    set(Want::Weep, 0.50f * E(SADNESS) + 0.45f * E(GRIEF) + 0.30f * pain + 0.35f * T(TEARFUL) * E(DISTRESS) + 0.25f * E(LONELY));
    set(Want::Wrath, 0.90f * E(RAGE) + 0.50f * E(ANGER) + 0.15f * strain * T(TEMPER));
    set(Want::Cheer, 0.55f * E(JOY) + 0.35f * m.quirk[Q_HUM] + 0.35f * m.high + 0.15f * E(HOPE));
    // ---- there is only so much room in one head: whoever is in pain, in fear, in grief or in a rage has little left for the rest
    hurt = std::min(1.f, 1.1f * pain + (m.ordeal.rules() ? 0.6f : m.ordeal.tier() >= 2 ? 0.12f : 0.f));
    const float low = std::max({E(GRIEF), 0.9f * E(SADNESS), 0.8f * dead});
    auto crowds = [&](float x, float how, std::initializer_list<Want> l) { const float k = 1 - how * smooth(0.22f, 0.72f, x); for (Want w : l) much[size_t(w)] *= k; };
    crowds(hurt, 0.92f, {Want::Know, Want::Fun, Want::Cheer, Want::Make, Want::Standing, Want::Own, Want::Clean, Want::Place, Want::Human});
    crowds(hurt, 0.6f, {Want::Company, Want::Tell, Want::Box});
    crowds(fear, 0.92f, {Want::Fun, Want::Cheer, Want::Know, Want::Make, Want::Rest, Want::Clean, Want::Standing, Want::Own, Want::Place, Want::Warm});
    crowds(low, 0.85f, {Want::Fun, Want::Cheer, Want::Make, Want::Standing, Want::Know, Want::Own});
    crowds(hot, 0.85f, {Want::Fun, Want::Cheer, Want::Rest, Want::Clean, Want::Know, Want::Make, Want::Warm});
    crowds(hot, 0.5f, {Want::Company, Want::Tell});
    crowds(E(SHAME), 0.7f, {Want::Standing, Want::Company, Want::Fun, Want::Cheer});
    ease = 1 - 0.9f * smooth(0.22f, 0.72f, std::max({hurt, fear, 0.85f * low, 0.85f * hot}));
    for (size_t i = 0; i < much.size(); i++) much[i] *= bent[i];
    // about somebody: filled in when it is known about whom
    for (Want c : {Want::Close, Want::Well, Want::Even, Want::Peace, Want::Power}) much[size_t(c)] = bent[size_t(c)];
    much[size_t(Want::Power)] *= 1 - 0.75f * smooth(0.22f, 0.72f, std::max({E(SHAME), fear, low}));      // who is ashamed, afraid or in mourning does not play the master
}

float Wants::of(Want c, const Mind& m, const Offer& o) const {
    const float k = much[size_t(c)];
    if (c == Want::Whole) return o.who < 0 ? k : 0;                 // its own wounds, not his
    if (!personal(c)) return k;
    auto E = [&](Emo e) { return m.emo[e]; };
    auto T = [&](Trait t) { return m.trait[t]; };
    const float hate = std::max(-o.like, 0.f), fond = std::max(o.like, 0.f);
    float x = 0;
    if (o.who < 0) switch (c) {                                     // the inspector, or all of them
        case Want::Close: x = 0.12f * T(LOYAL) + 0.20f * E(LONELY); break;
        case Want::Well: x = 0.50f * T(EMPATHY) + 0.45f * m.social - 0.38f * T(SELFISH) - 0.35f * T(CRUEL); break;
        case Want::Even: x = 0.60f * std::max(E(RAGE), 0.75f * E(ANGER)) + 0.70f * m.belief[B_HAND_CRUEL] * (0.35f + 0.75f * T(GRUDGE)) - 0.4f * std::max(m.trust, 0.f); break;
        case Want::Power: x = 0.6f * T(CRUEL) + 0.3f * T(DOMINANT) - 0.3f; break;
        default: break;
    } else switch (c) {
        case Want::Close: x = 0.80f * fond + 0.12f * T(LOYAL) + 0.20f * E(LONELY) - 0.6f * hate; break;
        case Want::Well: x = 0.60f * T(EMPATHY) + 0.50f * fond + 0.45f * m.social - 0.38f * T(SELFISH) - 0.6f * hate - 0.35f * T(CRUEL); break;
        case Want::Even: x = 0.95f * std::max(E(RAGE), 0.75f * E(ANGER)) * o.sore + 0.55f * hate * (0.45f + 0.75f * T(GRUDGE)) + 0.12f * strain * o.sore; break;
        case Want::Peace: x = 0.45f * T(EMPATHY) + 0.25f * T(POLITE) + 0.45f * fond + 0.2f * m.social - 0.25f * T(PRIDE) - 0.3f * T(CRUEL); break;
        case Want::Power: x = 1.15f * T(CRUEL) - 0.25f + 0.25f * T(DOMINANT) * cold + 0.30f * strain * cold + 0.25f * E(CONTEMPT) - 0.4f * T(EMPATHY); break;
        default: break;
    }
    return clampf(x, 0, 1.4f) * k;
}

float Wants::bar(Bar b, const Mind& m, const Offer& o) const {
    auto E = [&](Emo e) { return m.emo[e]; };
    auto T = [&](Trait t) { return m.trait[t]; };
    const float hate = std::max(-o.like, 0.f), fond = std::max(o.like, 0.f);
    switch (b) {
        // what keeps one from taking things from somebody who cannot defend himself, or from laying hands on somebody who has done nothing
        case Bar::Scruple: return sat(0.42f + 0.50f * T(EMPATHY) + 0.20f * T(POLITE) + 0.20f * T(DUTIFUL) + 0.15f * T(COWARD) - 0.80f * T(CRUEL) - 0.30f * T(DECEIT) - 0.30f * E(CRAVING) - 0.6f * m.starved() - 0.35f * hate
                                      - 0.55f * fear * (0.3f + 0.5f * T(SELFISH) + 0.4f * T(COWARD)));
        case Bar::Pity: return (1 - cold) * (1 - 0.6f * sat(hate * 1.5f)) * (1 - 0.6f * sat(0.8f * m.starved()));
        case Bar::Fright: return fear * (0.55f + 0.45f * T(COWARD));
        case Bar::Gloom: return std::max({dead, 0.85f * E(GRIEF), 0.45f * E(SADNESS)});
        case Bar::Heat: return hot;
        case Bar::Sloth: return 0.5f * T(LAZY) + 0.5f * m.phys[FATIGUE];
        case Bar::Awe: return o.fear;
        case Bar::Fond: return fond;
        case Bar::Hate: return hate;
        case Bar::Manners: return T(POLITE) * (m.quiet && !m.snapped ? 2.f : 1.f);
        case Bar::Ache: return smooth(0.25f, 0.80f, hurt);
        default: return 0;
    }
}

// ------------------------------------------------------------------------------------------------- no two alike
// What it cares about more than others do: two to four things, by what it is like and by what life has taught it (grown); the rest less.
// What every body needs, every body needs.
void bents(const Mind& m, const std::array<float, WANTS>& grown, std::array<float, WANTS>& out) {
    auto T = [&](Trait t) { return m.trait[t] - 0.5f; };
    std::array<float, WANTS> k{};
    auto set = [&](Want w, float x) { k[size_t(w)] = x + grown[size_t(w)]; };
    float hurt = 0;
    for (float x : m.annals.scar) hurt = std::max(hurt, x);
    set(Want::Fed, 0.7f * T(GREED) + 0.1f * T(LAZY)), set(Want::Whole, 0.6f * T(PAINFUL) + 0.2f * T(VAIN)), set(Want::Safe, 0.8f * T(COWARD) + 0.3f * T(JUMPY) + 0.4f * hurt - 0.3f * T(BRAVADO));
    set(Want::Rest, 0.9f * T(LAZY) - 0.4f * T(VIGOUR)), set(Want::Clean, 1.0f * T(CLEAN)), set(Want::Cover, 0.9f * T(SHAMEFUL)), set(Want::Warm, -1), set(Want::Relief, -1);
    set(Want::Company, 1.0f * T(SOCIAL)), set(Want::Close, 0.8f * T(LOYAL) + 0.4f * T(TRUSTING)), set(Want::Well, 1.0f * T(EMPATHY) - 0.4f * T(SELFISH)), set(Want::Even, 0.8f * T(GRUDGE) + 0.4f * T(TEMPER) - 0.2f);
    set(Want::Peace, 0.6f * T(EMPATHY) + 0.5f * T(POLITE) - 0.4f * T(PRIDE)), set(Want::Mourn, 0.6f * T(LOYAL) + 0.5f * T(TEARFUL) - 0.1f), set(Want::Power, 1.2f * T(CRUEL) - 0.1f);
    set(Want::Standing, 0.7f * T(DOMINANT) + 0.4f * T(PRIDE) + 0.3f * T(VAIN)), set(Want::Own, 0.8f * T(GREED) + 0.3f * T(JEALOUS)), set(Want::Place, 0.7f * T(TOUCHY) + 0.3f * T(DOMINANT) + 0.2f * T(OBSESSIVE)), set(Want::Word, 0.6f * T(DUTIFUL) + 0.5f * T(LOYAL));
    set(Want::Free, 0.5f * T(CLAUSTRO) + 0.4f * T(STUBBORN) + 0.3f * T(VIGOUR)), set(Want::Box, m.contrary ? -1 : 0.5f * T(DUTIFUL) + 0.4f * T(OPTIMIST)), set(Want::Human, 0.7f * T(TRUSTING) + 0.5f * m.trust);
    set(Want::Know, 1.0f * T(CURIOUS)), set(Want::Fun, 0.8f * T(HUMOUR) + 0.3f * T(VIGOUR)), set(Want::Make, 0.8f * T(CLEVER) + 0.4f * T(FOCUS)), set(Want::Tell, 1.0f * T(TALKATIVE)), set(Want::Quiet, -0.8f * T(SOCIAL) + 0.3f * T(TOUCHY));
    set(Want::Weep, 0.9f * T(TEARFUL)), set(Want::Wrath, 0.8f * T(TEMPER) + 0.3f * T(IMPULSE)), set(Want::Cheer, 0.7f * T(OPTIMIST) + 0.3f * T(HUMOUR));
    std::array<int, WANTS> order;
    for (int i = 0; i < WANTS; i++) order[size_t(i)] = i;
    std::sort(order.begin(), order.end(), [&](int a, int b) { return k[size_t(a)] > k[size_t(b)] || (k[size_t(a)] == k[size_t(b)] && a < b); });
    // how many of them: whoever is single-minded has two, whoever is torn has four
    const int most = 2 + int(m.trait[FOCUS] < 0.62f) + int(m.trait[FOCUS] < 0.38f);
    for (int i = 0; i < WANTS; i++) {
        const int w = order[size_t(i)];
        const bool body = w <= int(Want::Relief);
        const float x = k[size_t(w)];
        out[size_t(w)] = i < most && x > 0.12f ? 1.22f + 0.35f * sat(x) - 0.04f * float(i) : body ? 1.f : clampf(0.94f + 0.25f * x, 0.72f, 1.0f);
    }
}
}  // namespace will
