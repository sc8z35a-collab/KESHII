#include "sim/wish.h"

#include <algorithm>

#include "sim/will.h"

namespace will {
const char* name(Dream d) {
    static const char* N[] = {"none", "friend", "repay", "guard", "rescue", "find", "remember", "amends", "even", "respect", "lead", "place", "store", "strong", "healthy", "out", "see", "box", "human", "have", "peace", "clean"};
    static_assert(sizeof(N) / sizeof(N[0]) == size_t(DREAMS));
    return N[int(d)];
}
const char* name(Fact f) {
    static const char* N[] = {"found", "met", "liked", "close", "calm", "said", "forgiven", "repaid", "well", "even", "free", "honoured", "peace",
                              "armed", "backed", "fit", "fed", "store", "goods", "place", "tool", "lore", "name", "rank", "out", "there", "unseen", "trust", "boxed", "has", "clean", "told"};
    static_assert(sizeof(N) / sizeof(N[0]) == size_t(FACTS));
    return N[int(f)];
}
const char* name(Insight::Kind k) {
    static const char* N[] = {"none", "beware", "trusthim", "together", "bymyself", "otherway", "myfault", "notworth", "ican", "stayaway", "speak"};
    static_assert(sizeof(N) / sizeof(N[0]) == size_t(Insight::KINDS));
    return N[int(k)];
}

uint32_t goal(Dream d, int other) {
    if (other) switch (d) {
        case Dream::Strong: return flag(F_FIT) | flag(F_BACKED);          // or strong friends
        case Dream::Store: return flag(F_STORE) | flag(F_GOODS);
        case Dream::Healthy: return flag(F_FIT) | flag(F_FED);
        case Dream::Guard: return flag(F_BACKED) | flag(F_CLOSE);
        case Dream::Human: return flag(F_BOXED);
        default: return 0;
    }
    switch (d) {
        case Dream::Friend: return flag(F_CLOSE);
        case Dream::Repay: return flag(F_REPAID);
        case Dream::Guard: return flag(F_WELL);
        case Dream::Rescue: return flag(F_FREE);
        case Dream::Find: return flag(F_FOUND);
        case Dream::Remember: return flag(F_HONOURED);
        case Dream::Amends: return flag(F_FORGIVEN);
        case Dream::Even: return flag(F_EVEN);
        case Dream::Respect: return flag(F_NAME);
        case Dream::Lead: return flag(F_RANK);
        case Dream::Place: return flag(F_PLACE);
        case Dream::Store: return flag(F_STORE);
        case Dream::Strong: return flag(F_FIT) | flag(F_ARMED);
        case Dream::Healthy: return flag(F_FIT);
        case Dream::Out: return flag(F_OUT);
        case Dream::See: return flag(F_THERE);
        case Dream::Box: return flag(F_BOXED);
        case Dream::Human: return flag(F_TRUST);
        case Dream::Have: return flag(F_HAS);
        case Dream::Peace: return flag(F_PEACE);
        case Dream::Clean: return flag(F_CLEAN);
        default: return 0;
    }
}

const std::vector<Means>& ways() {
    using W = Means;
    constexpr uint32_t FOUND = flag(F_FOUND), MET = flag(F_MET), LIKED = flag(F_LIKED), CLOSE = flag(F_CLOSE), CALM = flag(F_CALM), SAID = flag(F_SAID), FORGIVEN = flag(F_FORGIVEN), REPAID = flag(F_REPAID),
        WELL = flag(F_WELL), EVEN = flag(F_EVEN), FREE = flag(F_FREE), HONOURED = flag(F_HONOURED), PEACE = flag(F_PEACE), ARMED = flag(F_ARMED), BACKED = flag(F_BACKED), FIT = flag(F_FIT), FED = flag(F_FED),
        STORE = flag(F_STORE), GOODS = flag(F_GOODS), PLACE = flag(F_PLACE), TOOL = flag(F_TOOL), LORE = flag(F_LORE), NAME = flag(F_NAME), RANK = flag(F_RANK), OUT = flag(F_OUT), THERE = flag(F_THERE),
        UNSEEN = flag(F_UNSEEN), TRUST = flag(F_TRUST), BOXED = flag(F_BOXED), HAS = flag(F_HAS), CLEAN = flag(F_CLEAN), TOLD = flag(F_TOLD);
    constexpr uint8_t S = W::Works, P = W::Pit, H = W::House, IN = W::Inside, ALL = W::All;
    static const std::vector<Means> ALL_ = {
        // ---- to find him
        {D_CHAT, W::Friend, 0, FOUND, 0.45f, ALL}, {D_CHAT, W::Anybody, 0, FOUND, 0.30f, ALL}, {D_EXPLORE, W::Alone, 0, FOUND | LORE, 0.35f, ALL}, {D_JOURNEY, W::Alone, OUT, FOUND, 0.40f, H}, {D_WANDER, W::Alone, 0, FOUND, 0.25f, H},
        // ---- to be somebody to him
        {D_GREET, W::Him, FOUND, MET, 0.85f, ALL}, {D_CHAT, W::Him, FOUND | CALM, MET, 0.75f, ALL}, {D_CHAT, W::Him, FOUND | MET | CALM, LIKED, 0.50f, ALL},
        {D_SHARE, W::Him, FOUND | GOODS, LIKED | REPAID, 0.75f, ALL}, {D_SHARE, W::Him, FOUND | GOODS | SAID, FORGIVEN, 0.65f, ALL},
        {D_HELP, W::Him, FOUND, LIKED | REPAID, 0.60f, ALL}, {D_COMFORT, W::Him, FOUND, LIKED | WELL, 0.55f, ALL}, {D_CONSOLE, W::Him, FOUND, LIKED | WELL, 0.50f, ALL}, {D_NURSE, W::Him, FOUND, WELL | REPAID | LIKED, 0.65f, ALL},
        {D_NURSE, W::Him, FOUND | SAID, FORGIVEN, 0.60f, ALL}, {D_HELP, W::Him, FOUND | SAID, FORGIVEN, 0.55f, ALL}, {D_SHIELD, W::Him, FOUND, REPAID | WELL, 0.60f, ALL}, {D_DRESS, W::Him, FOUND, WELL | REPAID, 0.60f, ALL},
        {D_ADVENTURE, W::Him, FOUND | LIKED, CLOSE, 0.60f, ALL}, {D_HUG, W::Him, FOUND | LIKED, CLOSE, 0.45f, ALL}, {D_ATTEND, W::Him, FOUND | LIKED, CLOSE | WELL, 0.50f, ALL}, {D_PLAY, W::Him, FOUND, LIKED, 0.55f, H},
        {D_CALL, W::Friend, FOUND, WELL, 0.45f, ALL}, {D_BODY, W::Him, FOUND | FIT, WELL | REPAID, 0.50f, ALL}, {D_TEACH, W::Him, FOUND | LORE, LIKED | REPAID, 0.50f, ALL}, {D_WARN, W::Him, FOUND, REPAID | LIKED, 0.40f, ALL},
        // ---- to make good what it has done
        {D_SORRY, W::Him, FOUND | CALM, SAID, 0.85f, ALL}, {D_SORRY, W::Him, FOUND | CALM, FORGIVEN, 0.30f, ALL}, {D_KEEPOFF, W::Him, FOUND, CALM, 0.55f, ALL}, {D_MEDIATE, W::Him, FOUND, CALM | PEACE, 0.45f, ALL}, {D_CHAT, W::Friend, FOUND, CALM, 0.35f, ALL},
        // ---- to get even with him
        {D_QUARREL, W::Him, FOUND, EVEN, 0.25f, ALL}, {D_INSULT, W::Him, FOUND, EVEN, 0.18f, ALL}, {D_FIGHT, W::Him, FOUND | FIT, EVEN, 0.45f, ALL}, {D_FIGHT, W::Him, FOUND | ARMED, EVEN, 0.62f, ALL}, {D_FIGHT, W::Him, FOUND | BACKED, EVEN, 0.68f, ALL},
        {D_TRAP, W::Him, FOUND | UNSEEN, EVEN, 0.55f, ALL}, {D_RUMOUR, W::Anybody, 0, EVEN | TOLD, 0.30f, ALL}, {D_RUMOUR, W::Friend, 0, TOLD, 0.70f, ALL}, {D_TELLON, W::Friend, 0, EVEN | TOLD, 0.40f, ALL}, {D_BURGLE, W::Him, UNSEEN, EVEN | GOODS, 0.50f, ALL},
        {D_ROB, W::Him, FOUND | FIT, EVEN | GOODS, 0.45f, ALL}, {D_COURT, W::Him, TOLD | BACKED, EVEN, 0.70f, ALL}, {D_THREAT, W::Him, FOUND | ARMED, EVEN, 0.45f, ALL}, {D_THREAT, W::Him, FOUND | BACKED, EVEN, 0.45f, ALL},
        {D_STRIKE, W::Giant, ARMED, EVEN, 0.35f, ALL}, {D_RAID, W::Giant, BACKED | OUT, EVEN, 0.55f, H}, {D_TRAP, W::Giant, UNSEEN | TOOL, EVEN, 0.40f, ALL},
        // ---- to get him out of there
        {D_FREE, W::Him, FOUND, FREE, 0.60f, ALL}, {D_DRAG, W::Him, FOUND, FREE | WELL, 0.50f, ALL}, {D_SAVE, W::Him, BACKED | OUT, FREE, 0.55f, H}, {D_BEG, W::Giant, 0, FREE, 0.22f, ALL}, {D_APPEAL, W::Giant, FOUND, FREE, 0.25f, S}, {D_BEG, W::Giant, TRUST, FREE | HAS | GOODS, 0.45f, ALL},
        {D_CHAT, W::Friend, TOLD, BACKED, 0.50f, ALL}, {D_HAULOFF, W::Him, FOUND | BACKED, FREE, 0.50f, ALL},
        // ---- not to forget him
        {D_MOURN, W::Him, FOUND, HONOURED, 0.55f, ALL}, {D_KEEP, W::Him, FOUND, HONOURED, 0.75f, ALL}, {D_CHERISH, W::Alone, 0, HONOURED, 0.45f, ALL}, {D_CHAT, W::Friend, 0, HONOURED | TOLD, 0.45f, ALL}, {D_JOURNEY, W::Alone, OUT, HONOURED, 0.50f, H},
        // ---- to be strong
        {D_REST, W::Alone, 0, FIT, 0.60f, ALL}, {D_SLEEP, W::Alone, 0, FIT, 0.75f, ALL}, {D_LICKWOUND, W::Alone, 0, FIT, 0.45f, ALL}, {D_DRESS, W::Alone, 0, FIT, 0.65f, ALL}, {D_PUTTY, W::Alone, GOODS, FIT, 0.60f, ALL}, {D_EAT, W::Alone, 0, FED | FIT, 0.80f, ALL},
        {D_PICK, W::Alone, 0, ARMED | HAS, 0.70f, ALL}, {D_CRAFT, W::Alone, LORE, ARMED, 0.60f, ALL}, {D_MAKE, W::Alone, LORE, ARMED | TOOL, 0.55f, ALL}, {D_INVENT, W::Alone, 0, LORE | TOOL, 0.45f, ALL}, {D_BORROW, W::Friend, 0, ARMED | GOODS | HAS, 0.40f, ALL},
        {D_PLOT, W::Friend, 0, BACKED | UNSEEN, 0.55f, ALL}, {D_RALLY, W::Anybody, NAME, BACKED | RANK, 0.55f, ALL}, {D_RALLY, W::Anybody, 0, BACKED, 0.35f, ALL}, {D_HIRE, W::Anybody, GOODS, BACKED, 0.65f, ALL}, {D_ASKLEAD, W::Anybody, 0, BACKED, 0.45f, ALL}, {D_COUNCIL, W::Friend, 0, BACKED, 0.60f, ALL},
        // ---- to be somebody
        {D_HELP, W::Anybody, 0, NAME, 0.45f, ALL}, {D_SHARE, W::Anybody, GOODS, NAME, 0.55f, ALL}, {D_TEACH, W::Anybody, LORE, NAME, 0.50f, ALL}, {D_MEDIATE, W::Anybody, 0, NAME, 0.45f, ALL}, {D_STRUT, W::Alone, 0, NAME, 0.18f, ALL}, {D_COMMAND, W::Anybody, BACKED, NAME | RANK, 0.45f, ALL},
        {D_BULLY, W::Anybody, FIT, NAME, 0.35f, ALL}, {D_FIGHT, W::Anybody, FIT, NAME, 0.35f, ALL}, {D_FEND, W::Anybody, FIT, NAME, 0.50f, ALL}, {D_INVENT, W::Alone, 0, NAME, 0.25f, ALL}, {D_ASKLEAD, W::Anybody, NAME, RANK, 0.45f, ALL}, {D_GROOM, W::Alone, 0, NAME, 0.12f, ALL},
        // ---- never to go hungry again
        {D_SERVER, W::Alone, 0, GOODS | FED, 0.65f, S}, {D_SEEK, W::Alone, 0, GOODS | FED, 0.45f, ALL}, {D_STASH, W::Alone, GOODS, STORE, 0.75f, ALL}, {D_HOARD, W::Alone, GOODS, STORE, 0.50f, ALL}, {D_TOLL, W::Anybody, PLACE | FIT, GOODS, 0.50f, ALL},
        {D_NEGOTIATE, W::Anybody, 0, GOODS, 0.45f, ALL}, {D_SWINDLE, W::Anybody, 0, GOODS, 0.45f, ALL}, {D_ROB, W::Anybody, FIT, GOODS | HAS, 0.45f, ALL}, {D_BURGLE, W::Anybody, UNSEEN, GOODS | HAS, 0.55f, ALL}, {D_BEG, W::Giant, 0, GOODS, 0.35f, ALL}, {D_LOOT, W::Anybody, 0, GOODS | HAS, 0.40f, P},
        // ---- a place of its own
        {D_STAKE, W::Alone, 0, PLACE, 0.55f, ALL}, {D_CLAIM, W::Alone, FIT, PLACE, 0.50f, H}, {D_NEGOTIATE, W::Anybody, GOODS, PLACE, 0.50f, ALL}, {D_NEST, W::Alone, GOODS, PLACE, 0.50f, ALL}, {D_PATROL, W::Alone, PLACE, NAME, 0.25f, ALL},
        // ---- out of here
        {D_WATCH, W::Alone, 0, UNSEEN | LORE, 0.45f, ALL}, {D_HIDE, W::Alone, 0, UNSEEN, 0.50f, ALL}, {D_ESCAPE, W::Alone, 0, OUT, 0.25f, ALL}, {D_ESCAPE, W::Alone, UNSEEN, OUT, 0.45f, ALL}, {D_DIG, W::Alone, 0, OUT, 0.35f, IN}, {D_SLIP, W::Alone, UNSEEN, OUT, 0.50f, ALL}, {D_WEB, W::Alone, TOOL, OUT, 0.60f, ALL},
        {D_BOLT, W::Alone, UNSEEN | FIT, OUT, 0.45f, S}, {D_BOLT, W::Alone, BACKED, OUT, 0.50f, S}, {D_KNOCK, W::Alone, 0, OUT, 0.12f, H}, {D_SEEKHAND, W::Giant, TRUST, OUT | THERE | BOXED, 0.45f, ALL}, {D_BEG, W::Giant, 0, OUT, 0.20f, ALL},
        {D_JOURNEY, W::Alone, OUT, THERE, 0.65f, H}, {D_ADVENTURE, W::Friend, OUT, THERE, 0.45f, H}, {D_JOURNEY, W::Alone, OUT | LORE, THERE, 0.75f, H},
        // ---- into the box, and into his good books
        {D_GROOM, W::Alone, 0, CLEAN, 0.60f, ALL}, {D_APPEAL, W::Giant, CLEAN | FIT, BOXED, 0.45f, S}, {D_BEG, W::Giant, 0, BOXED, 0.18f, IN}, {D_BOARD, W::Alone, UNSEEN, BOXED, 0.45f, S},
        {D_SEEKHAND, W::Giant, 0, TRUST, 0.40f, ALL}, {D_EYE, W::Giant, 0, TRUST, 0.20f, ALL}, {D_APPEAL, W::Giant, 0, TRUST, 0.25f, S}, {D_SCRUB, W::Alone, 0, CLEAN, 0.70f, ALL}, {D_COMMAND, W::Anybody, RANK, CLEAN, 0.60f, ALL}, {D_CHAT, W::Friend, 0, LORE, 0.45f, ALL}, {D_COUNCIL, W::Friend, 0, PEACE, 0.50f, ALL},
    };
    return ALL_;
}

namespace {
struct Node { uint32_t need; float cost; int16_t way, from; int8_t deep; bool shut; };
}
bool devise(uint32_t goal, uint32_t facts, const std::vector<float>& cost, int depth, int thoughts, Plan& out, int* used) {
    out = {};
    static thread_local std::vector<Node> all;
    all.clear();
    all.push_back({goal & ~facts, 0, -1, -1, 0, false});
    const std::vector<Means>& W = ways();
    int n = 0, best = -1;
    depth = std::min(depth, Plan::MOST);
    while (n < thoughts) {
        // the most promising thought so far is thought further
        int k = -1;
        for (size_t i = 0; i < all.size(); i++) if (!all[i].shut && (k < 0 || all[i].cost < all[size_t(k)].cost)) k = int(i);
        if (k < 0) break;
        n++;
        Node& q = all[size_t(k)];
        q.shut = true;
        if (!q.need) { best = k; break; }
        if (q.deep >= depth) continue;
        const Node now = q;
        for (size_t w = 0; w < W.size(); w++) {
            if (cost[w] < 0 || !(W[w].makes & now.need)) continue;
            const uint32_t need = (now.need & ~W[w].makes) | (W[w].needs & ~facts);
            // a step that has to be undone, or that needs what it is meant to bring about, leads round in a circle
            bool round = false;
            for (int j = k; j >= 0 && !round; j = all[size_t(j)].from) round = all[size_t(j)].need == need || all[size_t(j)].way == int(w);
            if (round || __builtin_popcount(need) > 5) continue;
            const float c = now.cost + cost[w];
            bool worse = false;
            for (Node& o : all) if (o.need == need && o.deep <= now.deep + 1 && o.cost <= c) { worse = true; break; }
            if (!worse) all.push_back({need, c, int16_t(w), int16_t(k), int8_t(now.deep + 1), false});
        }
        if (all.size() > 4000) break;
    }
    if (used) *used = n;
    if (best < 0) {
        // out of breath: what is finished as far as it has looked is better than nothing
        for (size_t i = 0; i < all.size(); i++) if (!all[i].need && (best < 0 || all[i].cost < all[size_t(best)].cost)) best = int(i);
        if (best < 0) return false;
    }
    float hope = 1;
    for (int j = best; j >= 0 && all[size_t(j)].way >= 0 && out.n < Plan::MOST; j = all[size_t(j)].from) out.step[size_t(out.n++)] = all[size_t(j)].way, hope *= 0.35f + 0.65f * W[size_t(all[size_t(j)].way)].sure;
    out.hope = hope;
    return out.n > 0;
}
}  // namespace will
