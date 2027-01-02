#pragma once
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

void logf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
[[noreturn]] void fatal(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
const std::string& logTail();  // recent log text, shown by the in-app error screen

using Bytes = std::vector<uint8_t>;
// Read-only game data (APK assets on the phone, a directory on the host).
extern std::function<bool(const char* name, Bytes& out)> g_readAsset;
extern std::function<const uint8_t*(const char* name, size_t& size)> g_mapAsset;      // stays where it lies, for as long as the program runs; null: there is none
Bytes readAsset(const char* name);
// Private writable storage.
extern std::string g_dataDir;
bool readFile(const std::string& path, Bytes& out);
bool writeFileAtomic(const std::string& path, const void* data, size_t n);
double nowSeconds();
void writePng(const char* path, int w, int h, const uint8_t* rgba);
