// What they can say, how it is pronounced, and the voices themselves, as the game opens them.
#pragma once
#include "assets.h"
#include "game/stage.h"

struct Voices {
    audio::Bank bank;
    Bytes words, net;
    voice::Reader reader;
    bool open() {
        Bytes all;
        for (int i = 0; i < 9; i++) { Bytes b = readAsset(i ? ("sounds" + std::to_string(i) + ".pack").c_str() : "sounds.pack"); if (b.empty()) break; all.insert(all.end(), b.begin(), b.end()); }
        words = readAsset("words.dic"), net = readAsset("voice.net");
        return bank.open(std::move(all)) && bank.script(readAsset("script.pack")) && reader.open(words.data(), words.size());
    }
    void give(Stage& s) { s.bank = &bank, s.reader = &reader; }
};
