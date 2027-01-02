// What those who walk through the town and those who play in the park have in common.
#pragma once
#include <vector>

#include "core/math.h"
#include "sim/annals.h"

namespace folk {
enum Job : uint8_t { PASSER, SWING, SLIDE, TAG, BALL, SAND, BENCH, CHAT, RIDE, FALL, FLEE, CHASE, ANGRY, STARE, AWAY, COUNTER, BROWSE };      // what somebody is at; the first: only on the way
float groundAt(vec3 p);                                          // what a foot finds there
const std::vector<vec3>& rest(int model);
struct Type { const char* name; float tall, pace; };
extern const Type TYPE[12];
enum { SALARY, OFFICE, GRANNY, GRANDPA, PUPIL, STUDENT, RUNNER, WORKER, NEIGHBOUR, MOTHER, BOY, GIRL, TYPES };
struct Leg { float len; bool pavement; };
Leg leg(int from, int to);                                       // the way from one corner to the next
vec3 on(int from, int to, float t);                              // the place so many metres along it
int after(int from, int to, Rng& rng, bool pavement);            // where one could go on from there, without turning round
void nearest(vec3 p, int& from, int& to, float& along);          // the way that comes closest to there
vec3 clothes(int id, int turn);                                  // what colour theirs are
}  // namespace folk
