// The exact state of a game: see state.cpp.
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "core/util.h"
class Stage;
class Game;
struct TilePool;
namespace state {
struct Entry { const char* name; uint32_t sum, first; };      // the field it belongs to, a sum over it, and its first four bytes
void keep(Stage& s, Bytes& b);
bool back(Stage& s, const uint8_t* p, size_t n);
void keep(Game& g, Bytes& b);
bool back(Game& g, const uint8_t* p, size_t n);
void keep(TilePool& t, Bytes& b);
bool back(TilePool& t, const uint8_t* p, size_t n);
void list(Stage& s, std::vector<Entry>& l);
void list(Game& g, std::vector<Entry>& l);
uint32_t key();                                     // changes with the least change in what is kept
Bytes squeeze(const Bytes& b);
bool swell(const uint8_t* p, size_t n, Bytes& b);
Bytes buffer();                                     // an old one to write into, so that nothing has to be allocated
void later(const std::string& path, Bytes b, std::function<Bytes(const Bytes&)> pack);      // to the disk, by and by
bool idle();
void wait();
}  // namespace state
