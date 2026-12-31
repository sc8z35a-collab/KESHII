// What they can say and the recordings of it, as the game opens them.
#pragma once
#include "assets.h"
#include "game/stage.h"

struct Voices {
    audio::Bank bank;
    Bytes words;
    audio::Takes takes;
    voice::Reader reader;
    std::vector<Bytes> files;
    bool open() {
        Bytes all;
        for (int i = 0; i < 9; i++) { Bytes b = readAsset(i ? ("sounds" + std::to_string(i) + ".pack").c_str() : "sounds.pack"); if (b.empty()) break; all.insert(all.end(), b.begin(), b.end()); }
        words = readAsset("words.dic");
        if (!bank.open(std::move(all)) || !bank.script(readAsset("script.pack")) || !reader.open(words.data(), words.size())) return false;
        for (int i = 0; i < 32; i++) { Bytes b = readAsset(("takes" + std::to_string(i) + ".pack").c_str()); if (b.empty()) break; files.push_back(std::move(b)); }
        for (const Bytes& b : files) if (!takes.add(b.data(), b.size())) return false;
        if (!files.empty()) bank.voiced(takes);              // no recordings here: then whatever they would say counts as said
        return true;
    }
    void give(Stage& s) { s.bank = &bank, s.takes = files.empty() ? nullptr : &takes; }
};
