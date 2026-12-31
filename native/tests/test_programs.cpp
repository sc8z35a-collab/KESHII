// What the drawing programs are made of. The driver of the phone (Adreno 825, 512.800) refuses a program, or leaves it out without a word, when it
// meets something it does not know: in 0.6-dev2 to dev4 the rooms were not seen. Whatever has never been seen to work there is therefore not used;
// tools/shaders/known.py compares every program with what the phone has accepted, this here catches the worst in the finished game.
#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <set>
#include <string>

#include "render/shaders.h"

static int bad = 0;
// how often an instruction occurs
static int count(std::pair<const uint32_t*, size_t> p, uint32_t op) {
    int n = 0;
    for (size_t i = 5; i < p.second / 4; i += std::max(1u, p.first[i] >> 16)) n += (p.first[i] & 0xffff) == op;
    return n;
}
int main() {
    const char* all[] = {"arm.frag", "arm.vert", "bloom.frag", "body.frag", "body.vert", "drop.frag", "drop.vert", "face.frag", "film.frag", "full.vert", "glass.frag", "none.vert", "occ.frag", "occ.vert", "post.frag",
                         "post.vert", "pre.frag", "prop.frag", "prop.vert", "puff.frag", "quad.vert", "sky.frag", "sky.vert", "sleeve.frag", "sleeve.vert", "splat.frag", "splat.vert", "ui.frag", "ui.vert", "wglass.frag",
                         "wmark.frag", "world.frag", "world.vert", "worldcut.frag", "wound.frag", "wshadow.frag"};
    int seen = 0;
    for (const char* n : all)
        for (const char* kind : {"", "lite/", "plain/", "bare/"}) {
            const std::string name = std::string(kind) + n;
            const auto p = shaderCode(name.c_str());
            const bool vert = strstr(n, ".vert") != nullptr;
            seen++;
            auto none = [&](uint32_t op, const char* what) { if (const int k = count(p, op)) bad++, printf("FAIL %s: %s, %d times\n", name.c_str(), what, k); };
            none(96, "gathers four texels at once"), none(97, "compares four texels at once"), none(89, "compares while it reads"), none(90, "compares while it reads");
            if (vert) none(103, "asks for the size of a picture"), none(104, "asks for the size of a picture"), none(95, "reads one texel by its number");
            // (faces and liquids are painted into pages of their own: without them the picture is poorer, but it is there)
            if (!strcmp(kind, "plain/") && strcmp(n, "face.frag") && strcmp(n, "film.frag") && p.second > 40000) bad++, printf("FAIL %s: %zu bytes are not plain\n", name.c_str(), p.second);
        }
    printf("%d programs, %d faults\n", seen, bad);
    return bad ? 1 : 0;
}
