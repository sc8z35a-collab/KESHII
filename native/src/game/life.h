// What a life consists of besides the moment: the state it lives in, what it loves, whom it has lost, where it has been, what it is after.
// needs.cpp, dear.cpp, aims.cpp, commune.cpp, wild.cpp
#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "core/math.h"

namespace life {
// Water that somebody has passed, as far as noses and rules go; the liquid itself runs in Fluids.
struct Wet {
    vec3 p;
    float ml = 0, trace = 0;       // still liquid; what stays behind when that has dried
    int from = -1;
    template <class A> void io(A& a) { a(p)(ml)(trace)(from); }
};

// How dirty it is where it stands, and why: no upper limit. 0 spotless, 30 untidy, 100 filthy, 300 a horror.
struct Squalor {
    enum Part : uint8_t { Stains, Water, Air, Body, Illness, Flies, Dead, PARTS };
    std::array<float, PARTS> of{};
    float sum = 0, wait = 0;
    Part worst() const { int k = 0; for (int i = 1; i < PARTS; i++) if (of[size_t(i)] > of[size_t(k)]) k = i; return Part(k); }
};

// The kinds of places that stay in its mind.
enum class Spot : uint8_t {
    Favourite, Territory, Desk, Kitchen, Bed, Entrance, Floor, Memorable, Living, Bath, Balcony, Stairs,                            // at home
    Road, Roadside, Asphalt, Grounds, Cars, Signs, Buildings, Sky, Sun, Exhaust, CityAir, FirstRoof, Glass, People, Endless, Park, Shop, Drain,      // out there
    Belt, Inspection, InspectionWall, Board, BoxInside, HallFloor, Server,                                                        // in the works
    PitWall, PitFloor, Count
};
struct Known {
    Spot spot = Spot::Memorable;
    uint8_t site = 0;
    int16_t poi = -1;              // in poi::ALL
    uint16_t times = 0;
    vec3 p;                        // in the coordinates of its stage
    float joy = 0, dread = 0;
    uint32_t at = 0;               // when it was last there: Stage::now()
    template <class A> void io(A& a) { a(spot)(site)(poi)(times)(p)(joy)(dread)(at); }
};
struct Atlas {
    std::vector<Known> all;
    float wait = 1;
    static constexpr size_t MOST = 160;
    Known* find(Spot s, int site, vec3 p, float r);
    const Known* best(int site, bool out) const;         // where it would like to be again
    int kinds() const;
    int outside() const { int n = 0; for (const Known& k : all) n += k.spot >= Spot::Road && k.spot <= Spot::Drain; return n; }
    template <class A> void io(A& a) { a(all); }
};

// One cloth, one toy, one place. It gives none of them away.
struct Dear {
    int cloth = -1;                // the pattern of the sleeve it would not part with
    int toy = -1, kind = -1;       // Thing::id, Thing::Kind
    float ofCloth = 0, ofToy = 0;  // how dear, 0..1
    std::array<vec3, 3> place{};
    std::array<float, 3> ofPlace{};
    int thief = -2;                // who has it now: -1 the inspector, -2 nobody
    uint8_t gone = 0;              // 1 the cloth, 2 the toy, 4 the place
    float cry = 0, since = 0;
    template <class A> void io(A& a) { a(cloth)(toy)(kind)(ofCloth)(ofToy)(place)(ofPlace)(thief)(gone)(since); }
};

// Living on with somebody who is dead.
struct Keep {
    enum How : uint8_t { None, Lives, Token, Eaten, Rite } how = None;
    enum Leg : uint8_t { ToOwn, ToFavourite, Together, Settled } leg = ToOwn;
    int who = -1;
    int days = 0, rounds = 0;
    float t = 0, rage = 0;         // rage: somebody wants to take it away
    int robber = -2;
    bool eaten = false, rite = false;
    int token = 0;                 // what it carries of it, for good: Bit::id
    float cling = 0, gone = 0;     // seconds it still hangs on to it while the hand lifts it; since it is no longer there
    bool clung = false;
    template <class A> void io(A& a) { a(how)(leg)(who)(days)(rounds)(eaten)(rite)(token); }
};

// What it is after in the long run. Each place has its own order.
enum class Goal : uint8_t { Box, Friends, Ease, Role, Travel, Health, Human, Survive, Lifted, Count };
struct Aims {
    std::array<float, size_t(Goal::Count)> pull{};       // how much it still wants it, 0..1
    Goal now = Goal::Friends;
    uint16_t reached = 0;
    float wait = 0;
    template <class A> void io(A& a) { a(now)(reached); }
};

// On its way through the world, on its own feet. See wild.cpp.
struct Tour {
    enum Leg : uint8_t { Home, Out, There, Back, Lost, Down, Vagrant, Prey, War } leg = Home;      // Down: in a drain; Vagrant: has no home; Prey: in the claws of something; War: on the way to what they have undertaken
    int16_t goal = -1, node = -1;  // where it is going, in poi::ALL; the last crossing it came by
    int16_t den = -1;              // where it lives when it has no home
    uint8_t plan = 0;              // Board::Plan
    int party = -1;                // who leads the way; itself, when it goes alone
    std::vector<uint16_t> path;
    int step = 0, seen = 0, days = 0, hops = 0;
    vec3 at;                       // where it is, metres in the world
    float t = 0, stuck = 0, wait = 0, rest = 0, tick = 0;
    int beast = -1;                // what has got hold of it
    float bug = 0;                 // a tick in its skin: minutes it has been drinking
    bool gps = false, told = false;
    bool begs = false, meets = false;      // wants to be taken in again; is on its way to its community
    bool away() const { return leg != Home; }
    template <class A> void io(A& a) { a(leg)(goal)(node)(den)(plan)(party)(path)(step)(seen)(days)(at)(t)(bug)(gps)(begs); }
};
struct Beast {
    enum State : uint8_t { Rest, Roam, Stalk, Carry, Feed, Flee, Brood, Seize } state = Rest;
    uint8_t kind = 0;
    int id = 0, prey = -1, family = 0;
    int16_t node = 0, next = 0, home = 0;
    vec3 p, to;
    int parent = -1;               // one of the young
    float life = 1, lost = 0, bite = 0, hold = 0;      // see hunters.cpp
    float yaw = 0, t = 0, fed = 0.6f, age = 0, size = 1, gait = 0, high = 0, wait = 0, scare = 0;
    template <class A> void io(A& a) { a(state)(kind)(id)(family)(node)(next)(home)(p)(yaw)(fed)(age)(size)(parent)(life); }
};

// A group that has something in mind together: one board for all of them. What each wishes and fears goes up on it, and what comes
// nearest to everybody's yes is done.
struct Board {
    enum Plan : uint8_t { StayIn, OutIn, Park_, Shop_, FirstRoof_, ByRoad, Works_, FarTown, KitchenRaid, SunBath, Clean, Feast, Build, Watch, Visit, PLANS };
    struct Voice { int id = -1; std::array<float, PLANS> want{}; int8_t said = -1; bool heard = false; float off = 0; };
    struct Task { Plan plan = StayIn; int poi = -1; float yes = 0; float at = 0; vec3 meet; template <class A> void io(A& a) { a(plan)(poi)(yes)(at)(meet); } };
    std::vector<Voice> voices;
    std::vector<Task> todo;        // settled, in order
    Task now;
    int turn = 0, rounds = 0;
    float t = 0, wait = 0;
    bool open = false;             // they are still talking it over
    template <class A> void io(A& a) { a(open); }
};
// Those who belong together beyond a day: they were asked by word of mouth, looked over and let in. When and where they meet is only told.
// Something that has happened, as one of them knows it: it was there, or it has been told, and by whom, and how much of it it believes.
struct Tiding {
    uint8_t what = 0;              // says::Tide
    int8_t spot = -1;              // life::Spot
    uint8_t hops = 0, heard = 0;   // through how many mouths; how often it has been told that
    uint8_t beast = 0;             // an animal did it
    int about = -1, from = -1, origin = -1;
    float belief = 1, weight = 0.5f;
    uint32_t at = 0;               // when, thousandths of a day
    vec3 p;
    std::array<int, 4> told{-1, -1, -1, -1};       // whom it has told last
    template <class A> void io(A& a) { a(what)(spot)(hops)(heard)(beast)(about)(from)(origin)(belief)(weight)(at)(p)(told); }
};
// What is written down of one meeting.
struct Minutes {
    int day = 0, lead = -1;
    float hour = 0;
    int16_t place = -1;
    uint8_t people = 0;
    int8_t plan = -1;              // Board::Plan or Commune::Doing
    int joined = 0, left = 0, dead = 0;        // up to then
    std::vector<Tiding> told;
    std::vector<int> by;
    template <class A> void io(A& a) { a(day)(lead)(hour)(place)(people)(plan)(joined)(left)(dead)(told)(by); }
};
// What a community undertakes against the human, or for those he holds. See raids.cpp.
struct War {
    enum Aim : uint8_t { None, Player, Line, Works, Pit, AIMS } aim = None;      // his hand and his home; the belt; those up there; those in the pit
    enum Step : uint8_t { Rest, Muster, March, Wait, Strike, Back } step = Rest;
    enum Role : uint8_t { First, Lookout, Rope, Healer };
    struct Man { int id = -1; uint8_t role = First; bool forced = false, in = false; template <class A> void io(A& a) { a(id)(role)(forced)(in); } };
    std::vector<Man> men;
    std::vector<int> freed;        // whom they have brought out this time
    int lead = -1, hits = 0;
    float t = 0, next = 60;        // in this step; until the next one can be talked over
    bool stopped = false;          // the belt stood still
    int fought = 0, won = 0, lost = 0, saved = 0, stops = 0;      // since it began
    uint8_t last = None;           // what it was the last time
    bool lastWon = false;
    Man* man(int who) { for (Man& m : men) if (m.id == who) return &m; return nullptr; }
    template <class A> void io(A& a) { a(aim)(step)(men)(freed)(lead)(hits)(t)(next)(stopped)(fought)(won)(lost)(saved)(stops)(last)(lastWon); }
};
struct Commune {
    enum Rule : uint8_t { Circle, Chief, Dictator, State };
    enum Office : uint8_t { Plain, Leader, Deputy, Guard, Forager, Nurse, Scout, Teacher, Keeper, OFFICES };      // Keeper: of what they have in common
    enum Scale : uint8_t { House, Works, Town, Homeless, SCALES } scale = House;
    struct Mate { int id = -1; uint8_t missed = 0; bool told = false, here = false; uint8_t office = Plain, refused = 0; template <class A> void io(A& a) { a(id)(missed)(told)(office)(refused); } };
    int id = 0, lead = -1, second = -1, born = 0;
    int16_t place = -1;            // poi::ALL
    float hour = 0;                // seconds until the next meeting
    float spirit = 0.5f;
    std::vector<Mate> all;
    std::vector<int> barred;       // never again
    int stage = 0;                 // 0 between meetings 1 gathering 2 sitting
    float t = 0;
    int met = 0;
    float grudge = 0;              // against the human, 0..3
    int joined = 0, left = 0, dead = 0;        // since it began
    std::vector<Minutes> book;
    bool people = false;           // it has become one great family: no limit to it, and rules
    bool wary = false;             // he has touched one of theirs: for the rest of his life he is one to beware of
    uint8_t rule = Circle;
    float unrest = 0;              // how much they have had enough of the one at the top, 0..1
    float store = 0;               // ml of crumbs that belong to all of them
    int coups = 0;
    War war;
    Mate* mate(int who) { for (Mate& m : all) if (m.id == who) return &m; return nullptr; }
    const Mate* mate(int who) const { for (const Mate& m : all) if (m.id == who) return &m; return nullptr; }
    template <class A> void io(A& a) { a(scale)(id)(lead)(second)(born)(place)(hour)(spirit)(all)(barred)(met)(grudge)(people)(wary)(rule)(unrest)(store)(coups)(war)(joined)(left)(dead)(book); }
};
}  // namespace life
