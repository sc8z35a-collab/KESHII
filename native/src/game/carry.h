// Reads a save file of another version of the game by the names of what is in it (REQUIREMENTS 586): whoever lived there lives on, with its body,
// its character, what it remembers and what it thinks of the others. Every file says itself what it consists of; see tools/state/schema.py.
#pragma once
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include "core/util.h"

struct Actor;
struct Thing;
struct Loose;
class Game;
namespace carry {
struct Field { std::string name; uint32_t at = 0; std::string type; };
struct Kind { bool lump = false; uint32_t size = 0; std::vector<Field> f; };
class Names {
  public:
    explicit Names(std::string_view text);
    const Kind* of(std::string_view name, bool lump) const;
    bool ok() const { return !kinds_.empty(); }
  private:
    std::map<std::string, Kind, std::less<>> kinds_;
};
const char* today();                               // the names of this version
const char* v16();                                 // of 0.5, whose files do not say it themselves
struct People {                                    // who lives in such a file, and what they own
    std::vector<std::unique_ptr<Actor>> home, pit, pocket, returning, lodgers, away;
    std::vector<int> awayLeft, awayBack;
    std::vector<float> awayJoy;
    std::vector<Thing> things;
    std::vector<Loose> loose;
    int nextId = 1;
    People();
    ~People();
};
bool people(const Names& n, const uint8_t* p, size_t size, People& out);
bool all(const Names& n, const uint8_t* p, size_t size, Game& g);        // everything that has the same name still
}  // namespace carry
