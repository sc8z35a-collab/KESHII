struct Arm {
    vec3 s; float r;            // shoulder, thickness scale
    vec3 e; float cut;          // elbow, severed at this fraction (>=1: whole)
    vec3 w; float from;         // wrist, first visible fraction (severed pieces)
    vec3 hx; float side;        // hand frame: across the palm toward the thumb
    vec3 hy; float len;         // toward the fingertips
    vec3 hz; float fresh;       // out of the back of the hand; wound freshness
    float curl[5]; float spread; float grip; float healed;
    vec4 tint;                  // rgb, greyness
    vec4 mark;                  // dirt, blood, dried blood, redness
    float seed; uint boxIdx; uint nBox; float rot;
};
layout(buffer_reference, scalar) readonly buffer ArmRef { Arm a[]; };
