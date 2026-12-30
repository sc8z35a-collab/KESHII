// The world of the game for the tests: KESHII_ASSETS, or none (a bare floor to fall on).
#pragma once
#include <cstdlib>

#include "core/util.h"

inline void openAssets() {
    g_readAsset = [](const char* n, Bytes& o) {
        const char* d = std::getenv("KESHII_ASSETS");
        if (!d || !readFile(std::string(d) + "/" + n, o)) o.clear();
        return true;
    };
}
