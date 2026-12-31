// The laws everything in the game obeys, each of them written down once, in SI units (metres, kilograms, seconds, kelvin).
// docs/PHYSICS.md lists what happens in the game and which of these it follows; tests/test_nature.cpp holds them against measured values.
#pragma once
#include "core/math.h"
#include "sim/physics.h"

namespace nature {
constexpr float G = 9.80665f, STEFAN = 5.6704e-8f, GAS = 8.314f, ROOM = 293.15f, BLOODWARM = 310.15f, PRESSURE = 101325;

// ---- what things are made of
struct Matter {
    float density, young;          // kg/m^3, Pa
    float spring;                  // how much of the speed a slow blow gives back, 0 to 1
    float heat, conducts, shines;  // J/(kg K), W/(m K), emissivity
    float rough, pores;            // height of its unevenness in metres; radius of what it soaks up through (0: nothing goes in)
    float adv, rec;                // contact angles of water that comes on and that draws back, radians
};
const Matter& of(phys::Material m);
struct Wet { float water = 0, blood = 0, dust = 0, oil = 0; };       // what lies between two surfaces, 0 to 1
float friction(phys::Material a, phys::Material b, const Wet& w = {});            // what holds a thing at rest, as a share of the load on it
float rebound(phys::Material a, phys::Material b, float speed);                   // share of the speed that comes back: less, the harder it strikes
struct Blow { float force = 0, time = 0, area = 0, stress = 0, energy = 0; };     // the worst moment of it
Blow blow(phys::Material a, phys::Material b, float mass, float speed, float round);      // Hertz; round: radius of what strikes, a corner or a flat side
// ---- bodies in the air and in liquids
float dragged(float re);           // drag coefficient of a ball at that Reynolds number (Schiller and Naumann)
vec3 airDrag(vec3 rel, float r, float density);                                  // what the air does to a ball of that size: m/s^2, against `rel`
float terminal(float r, float density);                                           // the speed at which a ball falls at last
float windForce(float speed, float area, float cd = 1.15f);                       // N
float floats(float density, float liquid);                                        // share of its weight that is left in a liquid; below 0: it comes up
// ---- the strength of a body: muscles grow with their cross-section, weight with the volume
struct Strength {
    float mass = 0.045f;
    float power = 1;               // 0 to 1.6: health, blood, hunger, tiredness, fear
    int arms = 2;
    float weight() const { return mass * G; }
    float push() const;            // N, with both arms and the feet against the ground
    float grip() const;            // N that the hands can hold on with
    float lift() const { return 0.62f * push(); }
    float leap() const;            // the speed it can leave the ground with, m/s
    float carry() const;           // kg
};
// The most of `want` (m/s) that feet can give to a body: no more than the legs have, and sideways no more than the ground holds.
vec3 spring(const Strength& s, vec3 want, float hold);
float shifts(float force, float mass, float mu);                                  // m/s^2 that a push gives to a thing that lies there; 0: it does not budge
float climbs(const Strength& s, float mu, float slope);                           // above 1: it gets up a face as steep as that (radians) by its own hands and feet

// ---- liquids
enum Liquid : uint8_t { WATER, BLOOD, URINE, TEARS, SWEAT, SOAP, JUICE, BEER, SPIRIT, OIL, PUS, LIQUIDS };
struct Flow { float density, tension, thick, yield; };                             // kg/m^3, N/m, Pa s, Pa (what must be pulled before it moves: Casson)
const Flow& of(Liquid l);
float thickness(Liquid l, float rate, float age = 0, float celsius = 20);         // Pa s at so many 1/s; blood clots with age (s)
float weber(const Flow& f, float speed, float r);
float reynolds(const Flow& f, float thick, float speed, float r);
float ohnesorge(const Flow& f, float thick, float r);
float spread(const Flow& f, float thick, float speed, float r, float angle);      // how many times as wide as the drop the mark becomes (Pasandideh-Fard)
struct Crown { int n = 0; float share = 0, r = 0, speed = 0; };                     // what flies up again: how many, how much of it, how big, how fast
Crown splash(const Flow& f, float thick, float speed, float into, float r, float rough);         // Mundo; into: the speed towards the surface
float outflow(float pressure, const Flow& f);                                     // m/s out of a hole under that pressure (Torricelli)
float pipe(float pressure, float r, float length, float thick);                   // m^3/s through a vessel (Hagen and Poiseuille)
inline float beadOf(float r) { return 1.89f * r; }                                        // a jet of that radius falls into drops of this one (Rayleigh, Plateau)
float breaksAfter(const Flow& f, float thick, float r);                           // s, until it has done so
float puddle(const Flow& f, float angle);                                         // how deep a pool stands that may spread as it likes, m
inline float capillary(const Flow& f) { return std::sqrt(f.tension / (f.density * G)); }
inline float column(const Flow& f, float h) { return f.density * G * h; }                      // Pa that so high a column of it weighs
inline float bubble(const Flow& f, float r) { return 4 * f.tension / r; }                      // Pa inside a bubble: it has two skins (Young, Laplace)
float ripple(const Flow& f, float length);                                        // m/s of a wave of that length on deep water: weight and skin together
float paper(float wet);                                                           // share of its strength that soaked paper has left
float runs(const Flow& f, float thick, float film, float slope);                  // m/s of a film that deep down a slope (Nusselt)
float hangs(const Flow& f, float r);                                              // m^3 of the drop that lets go of a rim of that radius (Tate)
float soaks(const Flow& f, float thick, float pores, float angle, float t);       // how far it has crept in after t (Washburn), m
float sinks(float r, float density, const Flow& f, float thick);                  // m/s of a grain in it (Stokes, and above)
// ---- vapour and heat
float vapour(float celsius);                                                      // Pa, over water (Magnus)
float dries(float celsius, float humid, float wind);                              // kg/(m^2 s) from a wet surface
float exchange(float celsius, float around, float size, float wind, float shines);        // W/(m^2 K): air and radiation together
float cools(float t, float around, float dt, float mass, float heat, float area, float h);       // its temperature after dt
float touching(const Matter& a, float ta, const Matter& b, float tb);             // the temperature where two things meet: what is felt
float burn(float celsius, float dt);                                              // what heat does to living matter (Henriques): 0.53 red, 1 blisters, 10 through and through
float stiffens(float celsius);                                                    // the same stuff in the cold: how many times as stiff as at 23 degrees
float softens(float celsius);                                                     // PVC with plasticizer: share of its stiffness that is left
// ---- gases
struct Air { float molar, celsius; };                                              // g/mol, and how warm it is
constexpr Air FART{26.8f, 37}, BREATH{28.5f, 34}, STEAM{18.0f, 90}, SMOKE{29.0f, 160}, STENCH{29.4f, 20};
float density(const Air& a);
float lift(const Air& a, float share, float around = 20);                         // m/s^2 upwards of a cloud of which that share is still the gas
struct Cloud { vec3 p, v; float r = 0.004f, share = 1; };                          // a puff: it draws in the air around it, and is slowed down, cooled and thinned by that
void drifts(Cloud& c, const Air& a, vec3 wind, float dt);
float plume(float watts, float z);                                                // m/s upwards in the middle of the warm air over a heater (Rouse, Yih and Humphreys)
float jet(float speed, float width, float way);                                   // what is left of a stream of air on its axis after so far
// ---- sound
constexpr float SOUND = 343.2f;
inline float late(float dist) { return dist / SOUND; }                                       // s until it is heard
float shaded(float over, float hertz);                                            // what gets round an edge; over: metres of detour (Maekawa)
float faint(float dist);                                                          // loudness at a distance, 1 at ten centimetres
}  // namespace nature
