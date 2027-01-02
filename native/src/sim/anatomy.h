// What is inside an eraser. One table: the chart (docs/anatomy), the cross-sections (shaders/anatomy.glsl), what a pellet or a blade
// goes through and what stops working afterwards are all read from it. Rest space, millimetres; +x is its own left, +z its front.
#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <vector>

#include "core/math.h"

namespace anat {
// What a place is made of; in the order in which one lies in front of another where they overlap.
enum Tissue : uint8_t {
    T_EYE, T_NERVE, T_CORD, T_STEM, T_BONE, T_AIRWAY, T_ARTERY, T_VEIN, T_HEART, T_GULLET, T_BRAIN, T_CEREBELLUM, T_MOUTH, T_TONGUE, T_GLAND, T_EAR, T_DIAPHRAGM,
    T_BLADDER, T_URETER, T_KIDNEY, T_GALL, T_PANCREAS, T_SPLEEN, T_STOMACH, T_LIVER, T_COLON, T_BOWEL, T_LUNG, T_MUSCLE, T_NONE, TISSUES
};
// What does a job of its own.
enum Organ : uint8_t {
    O_THOUGHT, O_MOTOR_L, O_MOTOR_R, O_SIGHT, O_MEMORY, O_DREAD, O_BALANCE, O_STEM,      // the brain; MOTOR_L moves the left side of the body and lies on the right
    O_CORD_NECK, O_CORD_CHEST, O_CORD_WAIST, O_NERVE_ARM_L, O_NERVE_ARM_R, O_NERVE_LEG_L, O_NERVE_LEG_R,
    O_EYE_L, O_EYE_R, O_EAR_L, O_EAR_R, O_TONGUE, O_LARYNX, O_WINDPIPE, O_LUNG_L, O_LUNG_R, O_DIAPHRAGM,
    O_HEART, O_AORTA, O_CAVA, O_CAROTID_L, O_CAROTID_R, O_VESSEL_ARM_L, O_VESSEL_ARM_R, O_VESSEL_LUNG,
    O_GULLET, O_STOMACH, O_BOWEL, O_COLON, O_LIVER, O_GALL, O_PANCREAS, O_SPLEEN,
    O_KIDNEY_L, O_KIDNEY_R, O_URETER_L, O_URETER_R, O_BLADDER, O_URETHRA,
    O_SKULL, O_SPINE, O_RIBS, O_HIP, O_MUSCLE_CHEST, O_MUSCLE_BACK, O_MUSCLE_BELLY, O_MUSCLE_LEG_L, O_MUSCLE_LEG_R, ORGANS
};
enum Shape : uint8_t { BALL, TUBE, RIBS, DOME };           // an ellipsoid (a: middle, b: radii, ra: turned round z); a round cone from a to b; hoops; the upper shell of an ellipsoid
struct Part {
    Tissue tissue;
    Organ organ;
    Shape shape;
    vec3 a; float ra;
    vec3 b; float rb;
    bool unseen = false;       // a region inside something that is drawn as a whole
};
const std::vector<Part>& parts();
float distance(const Part& p, vec3 q);                     // mm, negative inside
Tissue at(vec3 q, Organ* which = nullptr, float* deep = nullptr);

struct Info {
    const char *key, *name, *job, *lost;                   // for the chart only: nothing of it is ever written on the screen
    float spare;                                           // so much of it can be missing before it does its work worse
    float ends;                                            // and with so much missing it does nothing any more
    float gush;                                            // how much it bleeds, inside, when it is opened
};
extern const Info INFO[ORGANS];
constexpr int GRAINS = 64;
const std::vector<vec3>& grains(Organ o);                  // points spread evenly through it; the bits of Body::lost are theirs

struct Hit { uint64_t organs = 0; std::array<uint8_t, ORGANS> n{}; bool any(Organ o) const { return organs >> o & 1; } };
// The organs of one of them, and what keeps it going from one second to the next.
struct Body {
    std::array<uint64_t, ORGANS> lost{};
    float oxygen = 1;                                      // in the brain
    float sunk[2] = {};                                    // a lung that has been opened falls in, 0..1
    float poison = 0;                                      // what kidneys and liver would have taken out of the blood
    float spill = 0;                                       // what has run out of stomach and bowels into the belly
    float gone = 0;                                        // how far it is with the brain; 1: it is over
    float pump = 1, air = 1;                               // what heart and lungs manage just now
    uint16_t why = 0;                                      // what stopped (Cause)

    float left(Organ o) const;                             // the share that is still there, 0..1
    float works(Organ o) const;                            // how well it still does its job, 0..1
    float brain() const { return (works(O_THOUGHT) + works(O_MOTOR_L) + works(O_MOTOR_R) + works(O_SIGHT) + works(O_MEMORY)) * 0.2f; }
    float arm(int side) const;                             // 0 its left: brain, neck, nerve and vessel together
    float leg(int side) const;
    float walks() const { return std::min(leg(0), leg(1)); }
    float speaks() const { return std::min({works(O_LARYNX), works(O_WINDPIPE), 0.35f + 0.65f * works(O_TONGUE)}) * (0.25f + 0.75f * smooth(0.05f, 0.4f, air)); }
    float hears() const { return std::max(works(O_EAR_L), works(O_EAR_R)); }
    float digests() const { return works(O_GULLET) * (0.2f + 0.8f * works(O_STOMACH)) * works(O_BOWEL) * (0.6f + 0.4f * works(O_PANCREAS)) * (0.7f + 0.3f * works(O_GALL)); }
    float cleans() const { return std::max(works(O_KIDNEY_L) * works(O_URETER_L), works(O_KIDNEY_R) * works(O_URETER_R)); }
    bool holdsWater() const { return works(O_BLADDER) > 0.5f && works(O_URETHRA) > 0.4f && works(O_CORD_WAIST) > 0.3f && works(O_CORD_CHEST) > 0.3f && works(O_CORD_NECK) > 0.3f; }
    float feelsBelow() const { return std::min({works(O_CORD_NECK), works(O_CORD_CHEST), works(O_CORD_WAIST)}); }

    // Something thin goes in there and so many millimetres deep; bone takes most of its force. Returns what it went through.
    Hit bore(vec3 at, vec3 dir, float depth, float radius);
    // An edge drawn across: along, so long to either side, so deep.
    Hit slice(vec3 at, vec3 out, vec3 along, float half, float depth);
    Hit trim(const std::function<bool(vec3)>& holds);      // what is not there any more cannot work
    void mend(float share, const std::function<bool(vec3)>& holds);       // grows together again, that much of it
    void live(float dt, float blood, float strain);        // heart, breath and brain, every moment
    template <class A> void io(A& a) { a(lost)(oxygen)(sunk)(poison)(spill)(gone)(pump)(air)(why); }
};

// As the graphics chip gets it: which parts reach into which cell, and the parts.
struct PartGpu { vec3 a; float ra; vec3 b; float rb; uint32_t tissue, shape, pad0 = 0, pad1 = 0; };
constexpr int CX = 6, CY = 14, CZ = 4, PER = 16;           // cells of 5 x 5 x 4 mm
struct TableGpu { uint32_t cell[CX * CY * CZ][4]; PartGpu part[240]; };
const TableGpu& table();
}  // namespace anat
