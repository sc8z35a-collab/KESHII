// Written by tools/voice/pack.py from tools/voice/world.py: what every one of these meanings comes out of, how it is answered and by whom.
#pragma once
#include "audio/moves.h"

namespace says {
// tone: one of "nhsafducpgqxke"; who answers so: one of "+-shbciqtdpmlfeaHX=wg"
struct Reply { char who; Move move; uint8_t arg; };
struct Word { char tone; uint8_t n; uint16_t first; };
inline constexpr Move WORD_FIRST = Move::Link;
inline constexpr Word WORDS[] = {
    {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0},
    {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0},
    {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0},
    {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0},
    {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0},
    {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0},
    {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'n', 0, 0},
    {'f', 0, 0}, {'s', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'e', 0, 0}, {'s', 0, 0}, {'f', 0, 0},
    {'f', 0, 0}, {'p', 0, 0}, {'f', 0, 0}, {'u', 0, 0}, {'p', 0, 0}, {'s', 0, 0}, {'e', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'s', 0, 0},
    {'e', 0, 0}, {'u', 0, 0}, {'e', 0, 0}, {'e', 0, 0}, {'p', 0, 0}, {'p', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'n', 0, 0}, {'f', 0, 0},
    {'h', 0, 0}, {'f', 0, 0}, {'h', 0, 0}, {'s', 0, 0}, {'s', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'p', 0, 0}, {'u', 0, 0},
    {'u', 0, 0}, {'e', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'s', 0, 0}, {'h', 0, 0}, {'a', 0, 0}, {'h', 0, 0}, {'e', 0, 0},
    {'n', 0, 0}, {'h', 0, 0}, {'s', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'a', 0, 0}, {'a', 0, 0}, {'a', 0, 0}, {'h', 0, 0}, {'p', 0, 0},
    {'a', 0, 0}, {'s', 0, 0}, {'h', 0, 0}, {'s', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'e', 0, 0}, {'f', 0, 0}, {'h', 0, 0}, {'e', 0, 0},
    {'p', 0, 0}, {'p', 0, 0}, {'s', 0, 0}, {'p', 0, 0}, {'p', 0, 0}, {'h', 0, 0}, {'f', 0, 0}, {'e', 0, 0}, {'e', 0, 0}, {'f', 0, 0},
    {'h', 0, 0}, {'h', 0, 0}, {'f', 0, 0}, {'a', 0, 0}, {'h', 0, 0}, {'f', 0, 0}, {'q', 0, 0}, {'u', 0, 0}, {'q', 0, 0}, {'u', 0, 0},
    {'s', 0, 0}, {'u', 0, 0}, {'h', 0, 0}, {'k', 0, 0}, {'n', 0, 0}, {'h', 0, 0}, {'p', 0, 0}, {'k', 0, 0}, {'h', 0, 0}, {'f', 0, 0},
    {'h', 0, 0}, {'e', 0, 0}, {'p', 0, 0}, {'d', 0, 0}, {'d', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'s', 0, 0}, {'u', 0, 0},
    {'g', 0, 0}, {'h', 0, 0}, {'f', 0, 0}, {'n', 0, 0}, {'k', 0, 0}, {'f', 0, 0}, {'p', 0, 0}, {'s', 0, 0}, {'g', 0, 0}, {'f', 0, 0},
    {'s', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'e', 0, 0}, {'s', 0, 0}, {'f', 0, 0}, {'f', 0, 0},
    {'p', 0, 0}, {'f', 0, 0}, {'u', 0, 0}, {'p', 0, 0}, {'s', 0, 0}, {'e', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'e', 0, 0},
    {'u', 0, 0}, {'e', 0, 0}, {'e', 0, 0}, {'p', 0, 0}, {'p', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'n', 0, 0}, {'f', 0, 0}, {'h', 0, 0},
    {'f', 0, 0}, {'h', 0, 0}, {'s', 0, 0}, {'s', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'p', 0, 0}, {'u', 0, 0}, {'u', 0, 0},
    {'e', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'s', 0, 0}, {'h', 0, 0}, {'a', 0, 0}, {'h', 0, 0}, {'e', 0, 0}, {'n', 0, 0},
    {'h', 0, 0}, {'s', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'a', 0, 0}, {'a', 0, 0}, {'a', 0, 0}, {'h', 0, 0}, {'p', 0, 0}, {'a', 0, 0},
    {'s', 0, 0}, {'h', 0, 0}, {'s', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'e', 0, 0}, {'f', 0, 0}, {'h', 0, 0}, {'e', 0, 0}, {'p', 0, 0},
    {'p', 0, 0}, {'s', 0, 0}, {'p', 0, 0}, {'p', 0, 0}, {'h', 0, 0}, {'f', 0, 0}, {'e', 0, 0}, {'e', 0, 0}, {'f', 0, 0}, {'h', 0, 0},
    {'h', 0, 0}, {'f', 0, 0}, {'a', 0, 0}, {'h', 0, 0}, {'f', 0, 0}, {'q', 0, 0}, {'u', 0, 0}, {'q', 0, 0}, {'u', 0, 0}, {'s', 0, 0},
    {'u', 0, 0}, {'h', 0, 0}, {'k', 0, 0}, {'n', 0, 0}, {'h', 0, 0}, {'p', 0, 0}, {'k', 0, 0}, {'h', 0, 0}, {'f', 0, 0}, {'h', 0, 0},
    {'e', 0, 0}, {'p', 0, 0}, {'d', 0, 0}, {'d', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'s', 0, 0}, {'u', 0, 0}, {'g', 0, 0},
    {'h', 0, 0}, {'f', 0, 0}, {'n', 0, 0}, {'k', 0, 0}, {'f', 0, 0}, {'p', 0, 0}, {'s', 0, 0}, {'g', 0, 0}, {'f', 0, 0}, {'s', 0, 0},
    {'f', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'c', 0, 0}, {'s', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'u', 0, 0},
    {'f', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'s', 0, 0}, {'c', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'c', 0, 0}, {'u', 0, 0},
    {'c', 0, 0}, {'c', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'u', 0, 0}, {'f', 0, 0}, {'h', 0, 0}, {'f', 0, 0},
    {'h', 0, 0}, {'s', 0, 0}, {'s', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'c', 0, 0},
    {'h', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'s', 0, 0}, {'h', 0, 0}, {'u', 0, 0}, {'h', 0, 0}, {'c', 0, 0}, {'u', 0, 0}, {'h', 0, 0},
    {'s', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'h', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'s', 0, 0},
    {'h', 0, 0}, {'s', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'c', 0, 0}, {'f', 0, 0}, {'h', 0, 0}, {'c', 0, 0}, {'u', 0, 0}, {'u', 0, 0},
    {'s', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'h', 0, 0}, {'f', 0, 0}, {'c', 0, 0}, {'c', 0, 0}, {'f', 0, 0}, {'h', 0, 0}, {'h', 0, 0},
    {'f', 0, 0}, {'u', 0, 0}, {'h', 0, 0}, {'f', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'s', 0, 0}, {'u', 0, 0},
    {'h', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'h', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'h', 0, 0}, {'f', 0, 0}, {'h', 0, 0}, {'c', 0, 0},
    {'u', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'f', 0, 0}, {'f', 0, 0}, {'s', 0, 0}, {'s', 0, 0}, {'u', 0, 0}, {'c', 0, 0}, {'h', 0, 0},
    {'f', 0, 0}, {'u', 0, 0}, {'u', 0, 0}, {'f', 0, 0}, {'u', 0, 0}, {'s', 0, 0}, {'c', 0, 0}, {'f', 0, 0}, {'c', 0, 0}, {'f', 0, 0},
    {'f', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'k', 0, 0}, {'n', 0, 0}, {'p', 0, 0}, {'c', 0, 0}, {'c', 0, 0}, {'n', 0, 0}, {'a', 0, 0},
    {'a', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'p', 0, 0}, {'n', 0, 0}, {'c', 0, 0}, {'c', 0, 0},
    {'c', 0, 0}, {'s', 0, 0}, {'n', 0, 0}, {'s', 0, 0}, {'h', 0, 0}, {'h', 0, 0}, {'p', 0, 0}, {'p', 0, 0}, {'e', 0, 0}, {'a', 0, 0},
    {'f', 0, 0}, {'h', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'h', 0, 0}, {'d', 0, 0}, {'d', 0, 0}, {'q', 0, 0}, {'q', 0, 0}, {'q', 0, 0},
    {'n', 0, 0}, {'n', 0, 0}, {'h', 0, 0}, {'a', 0, 0}, {'n', 0, 0}, {'c', 0, 0}, {'c', 0, 0}, {'n', 0, 0}, {'n', 0, 0}, {'k', 0, 0},
    {'p', 0, 0}, {'n', 0, 0}, {'u', 0, 0}, {'n', 0, 0}, {'d', 0, 0}, {'d', 0, 0}, {'c', 0, 0}, {'q', 0, 0}, {'q', 0, 0}, {'q', 0, 0},
    {'q', 0, 0}, {'q', 0, 0}, {'c', 0, 0}, {'c', 0, 0}, {'h', 0, 0}, {'d', 0, 0}, {'h', 0, 0}, {'s', 0, 0}, {'d', 0, 0}, {'n', 3, 0},
    {'n', 3, 3}, {'n', 2, 6}, {'n', 3, 8}, {'s', 3, 11}, {'p', 2, 14}, {'p', 3, 16}, {'c', 2, 19}, {'p', 3, 21}, {'n', 2, 24}, {'g', 3, 26},
    {'h', 2, 29}, {'h', 2, 31}, {'h', 2, 33}, {'n', 2, 35}, {'h', 2, 37}, {'p', 2, 39}, {'h', 3, 41}, {'f', 3, 44}, {'f', 3, 47}, {'f', 2, 50},
    {'s', 2, 52}, {'f', 2, 54}, {'h', 3, 56}, {'h', 2, 59}, {'h', 3, 61}, {'h', 1, 64}, {'c', 3, 65}, {'a', 4, 68}, {'n', 2, 72}, {'s', 2, 74},
    {'h', 2, 76}, {'p', 3, 78}, {'q', 0, 81}, {'q', 0, 81}, {'q', 0, 81}, {'q', 0, 81}, {'q', 0, 81}, {'q', 0, 81}, {'q', 0, 81}, {'q', 0, 81},
    {'h', 0, 81}, {'n', 0, 81}, {'u', 0, 81}, {'c', 0, 81}, {'h', 0, 81}, {'d', 0, 81}, {'u', 0, 81}, {'s', 0, 81}, {'c', 0, 81}, {'h', 0, 81},
    {'k', 3, 81}, {'q', 1, 84}, {'q', 1, 85}, {'q', 1, 86}, {'q', 1, 87}, {'q', 1, 88}, {'n', 0, 89}, {'n', 0, 89}, {'q', 0, 89}, {'n', 0, 89},
    {'d', 0, 89}, {'p', 0, 89}, {'n', 0, 89}, {'h', 0, 89}, {'k', 3, 89}, {'n', 0, 92}, {'d', 0, 92}, {'n', 0, 92}, {'q', 3, 92}, {'g', 3, 95},
    {'k', 3, 98}, {'k', 3, 101}, {'s', 2, 104}, {'s', 3, 106}, {'k', 3, 109}, {'k', 4, 112}, {'k', 2, 116}, {'k', 2, 118}, {'s', 3, 120}, {'g', 3, 123},
    {'p', 0, 126}, {'d', 0, 126}, {'u', 0, 126}, {'h', 0, 126}, {'h', 0, 126}, {'c', 0, 126}, {'k', 0, 126}, {'f', 0, 126}, {'p', 0, 126}, {'a', 0, 126},
    {'g', 0, 126}, {'a', 2, 126}, {'g', 0, 128}, {'c', 5, 128}, {'c', 3, 133}, {'h', 2, 136}, {'h', 3, 138}, {'p', 4, 141}, {'h', 3, 145}, {'p', 3, 148},
    {'p', 3, 151}, {'k', 1, 154}, {'h', 1, 155}, {'d', 2, 156}, {'q', 4, 158}, {'q', 4, 162}, {'q', 2, 166}, {'s', 2, 168}, {'h', 0, 170}, {'d', 0, 170},
    {'n', 0, 170}, {'q', 0, 170}, {'d', 0, 170}, {'f', 0, 170}, {'p', 0, 170}, {'h', 0, 170}, {'a', 0, 170}, {'s', 0, 170}, {'a', 0, 170}, {'f', 0, 170},
    {'s', 0, 170}, {'p', 0, 170}, {'c', 0, 170}, {'n', 0, 170}, {'n', 0, 170}, {'p', 0, 170}, {'s', 0, 170}, {'u', 2, 170}, {'s', 2, 172}, {'s', 3, 174},
    {'s', 3, 177}, {'s', 2, 180}, {'g', 3, 182}, {'a', 3, 185}, {'a', 2, 188}, {'s', 2, 190}, {'x', 2, 192}, {'c', 2, 194}, {'x', 2, 196}, {'p', 2, 198},
    {'s', 2, 200}, {'s', 2, 202}, {'s', 2, 204}, {'c', 0, 206}, {'c', 0, 206}, {'s', 0, 206}, {'s', 0, 206}, {'c', 0, 206}, {'a', 0, 206}, {'a', 0, 206},
    {'n', 0, 206}, {'c', 0, 206}, {'s', 0, 206}, {'c', 0, 206}, {'d', 0, 206}, {'s', 0, 206}, {'c', 0, 206}, {'c', 0, 206}, {'p', 0, 206}, {'q', 0, 206},
    {'c', 0, 206}, {'x', 3, 206}, {'s', 3, 209}, {'x', 2, 212}, {'x', 2, 214}, {'e', 2, 216}, {'x', 2, 218}, {'s', 2, 220}, {'g', 3, 222}, {'x', 2, 225},
    {'s', 3, 227}, {'e', 3, 230}, {'x', 3, 233}, {'f', 3, 236}, {'x', 2, 239}, {'e', 2, 241}, {'x', 3, 243}, {'x', 3, 246}, {'x', 3, 249}, {'f', 3, 252},
    {'x', 3, 255}, {'f', 3, 258}, {'x', 2, 261}, {'x', 3, 263}, {'f', 3, 266}, {'x', 2, 269}, {'x', 2, 271}, {'f', 3, 273}, {'c', 0, 276}, {'c', 0, 276},
    {'c', 0, 276}, {'c', 0, 276}, {'n', 0, 276}, {'c', 0, 276}, {'c', 0, 276}, {'c', 0, 276}, {'f', 0, 276}, {'c', 0, 276}, {'c', 0, 276}, {'c', 0, 276},
    {'c', 0, 276}, {'c', 0, 276}, {'f', 0, 276}, {'c', 0, 276}, {'h', 0, 276}, {'h', 0, 276}, {'d', 0, 276}, {'h', 0, 276}, {'n', 0, 276}, {'a', 4, 276},
    {'a', 3, 280}, {'a', 3, 283}, {'a', 3, 286}, {'a', 3, 289}, {'a', 3, 292}, {'a', 3, 295}, {'a', 3, 298}, {'a', 3, 301}, {'a', 2, 304}, {'a', 3, 306},
    {'a', 3, 309}, {'a', 3, 312}, {'a', 2, 315}, {'a', 4, 317}, {'d', 2, 321}, {'c', 1, 323}, {'g', 2, 324}, {'a', 3, 326}, {'d', 2, 329}, {'a', 1, 331},
    {'p', 3, 332}, {'g', 2, 335}, {'h', 1, 337}, {'n', 1, 338}, {'a', 3, 339}, {'a', 0, 342}, {'c', 1, 342}, {'n', 0, 343}, {'d', 0, 343}, {'a', 0, 343},
    {'p', 4, 343}, {'p', 3, 347}, {'p', 1, 350}, {'k', 1, 351}, {'f', 2, 352}, {'p', 3, 354}, {'n', 2, 357}, {'c', 1, 359}, {'p', 1, 360}, {'c', 2, 361},
    {'h', 1, 363}, {'n', 2, 364}, {'g', 4, 366}, {'f', 2, 370}, {'n', 1, 372}, {'h', 1, 373}, {'h', 1, 374}, {'c', 1, 375}, {'c', 1, 376}, {'p', 1, 377},
    {'k', 2, 378}, {'f', 1, 380}, {'h', 1, 381}, {'c', 2, 382}, {'c', 1, 384}, {'n', 0, 385}, {'h', 0, 385}, {'e', 0, 385}, {'e', 0, 385}, {'f', 0, 385},
    {'d', 0, 385}, {'u', 1, 385}, {'k', 0, 386}, {'n', 0, 386}, {'f', 0, 386}, {'h', 0, 386}, {'c', 0, 386}, {'u', 0, 386}, {'h', 0, 386}, {'s', 0, 386},
    {'g', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386},
    {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'p', 0, 386}, {'f', 0, 386}, {'f', 0, 386},
    {'f', 0, 386}, {'h', 0, 386}, {'h', 0, 386}, {'p', 0, 386}, {'p', 0, 386}, {'p', 0, 386}, {'p', 0, 386}, {'p', 0, 386}, {'a', 0, 386}, {'p', 0, 386},
    {'f', 0, 386}, {'f', 0, 386}, {'s', 0, 386}, {'d', 0, 386}, {'d', 0, 386}, {'g', 0, 386}, {'f', 0, 386}, {'a', 0, 386}, {'h', 0, 386}, {'h', 0, 386},
    {'h', 0, 386}, {'e', 0, 386}, {'a', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'f', 0, 386}, {'e', 0, 386}, {'f', 0, 386}, {'s', 0, 386}, {'e', 0, 386},
    {'p', 0, 386}, {'e', 0, 386}, {'s', 0, 386}, {'h', 4, 386}, {'a', 4, 390}, {'q', 2, 394}, {'h', 3, 396}, {'h', 3, 399}, {'f', 3, 402}, {'f', 3, 405},
    {'q', 2, 408}, {'a', 2, 410}, {'q', 2, 412}, {'h', 2, 414}, {'q', 3, 416}, {'s', 3, 419}, {'q', 2, 422}, {'a', 3, 424}, {'h', 2, 427}, {'d', 1, 429},
    {'d', 3, 430}, {'n', 2, 433}, {'f', 3, 435}, {'q', 3, 438}, {'h', 2, 441}, {'a', 2, 443}, {'h', 1, 445}, {'a', 3, 446}, {'q', 2, 449}, {'k', 2, 451},
    {'h', 2, 453}, {'n', 0, 455}, {'d', 0, 455}, {'n', 0, 455}, {'h', 0, 455}, {'a', 0, 455}, {'f', 0, 455}, {'h', 0, 455}, {'d', 0, 455}, {'q', 0, 455},
    {'n', 0, 455}, {'q', 0, 455}, {'h', 0, 455}, {'s', 0, 455}, {'p', 0, 455}, {'k', 0, 455}, {'p', 1, 455}, {'p', 1, 456}, {'p', 5, 457}, {'p', 3, 462},
    {'p', 4, 465}, {'a', 3, 469}, {'k', 3, 472}, {'a', 3, 475}, {'k', 3, 478}, {'p', 1, 481}, {'p', 1, 482}, {'p', 1, 483}, {'p', 1, 484}, {'h', 1, 485},
    {'p', 2, 486}, {'f', 1, 488}, {'s', 2, 489}, {'p', 1, 491}, {'p', 1, 492}, {'h', 1, 493}, {'h', 1, 494}, {'g', 1, 495}, {'p', 1, 496}, {'c', 1, 497},
    {'c', 1, 498}, {'c', 1, 499}, {'k', 2, 500}, {'a', 1, 502}, {'a', 2, 503}, {'p', 1, 505}, {'n', 0, 506}, {'p', 0, 506}, {'f', 0, 506}, {'s', 0, 506},
    {'d', 0, 506}, {'a', 0, 506}, {'s', 0, 506}, {'c', 0, 506}, {'q', 0, 506}, {'h', 0, 506}, {'e', 0, 506}, {'p', 0, 506}, {'h', 0, 506}, {'k', 4, 506},
    {'c', 3, 510}, {'f', 1, 513}, {'p', 3, 514}, {'p', 3, 517}, {'h', 2, 520}, {'h', 3, 522}, {'a', 3, 525}, {'c', 1, 528}, {'a', 2, 529}, {'p', 1, 531},
    {'p', 1, 532}, {'p', 0, 533}, {'f', 0, 533}, {'h', 1, 533}, {'h', 0, 534}, {'s', 0, 534}, {'d', 1, 534}, {'f', 1, 535}, {'q', 1, 536}, {'d', 1, 537},
    {'h', 2, 538}, {'h', 1, 540}, {'a', 1, 541}, {'p', 1, 542}, {'p', 0, 543}, {'h', 1, 543}, {'a', 4, 544}, {'e', 0, 548}, {'a', 4, 548}, {'g', 4, 552},
    {'a', 2, 556}, {'n', 5, 558}, {'k', 3, 563}, {'s', 0, 566}, {'g', 4, 566}, {'n', 0, 570}, {'h', 0, 570}, {'f', 0, 570}, {'p', 0, 570}, {'q', 0, 570},
    {'p', 0, 570}, {'n', 0, 570}, {'u', 0, 570}, {'u', 0, 570}, {'u', 0, 570}, {'u', 0, 570}, {'n', 0, 570}, {'d', 0, 570}, {'g', 0, 570}, {'d', 0, 570},
    {'s', 0, 570}, {'a', 0, 570}, {'c', 0, 570}, {'d', 0, 570}, {'n', 0, 570}, {'c', 0, 570}, {'d', 0, 570}, {'a', 0, 570}, {'c', 0, 570}, {'d', 0, 570},
    {'h', 0, 570}, {'h', 0, 570}, {'h', 0, 570}, {'h', 0, 570}, {'h', 0, 570}, {'h', 0, 570}, {'h', 0, 570}, {'h', 0, 570}, {'h', 0, 570}, {'h', 0, 570},
    {'h', 0, 570}, {'h', 0, 570},
};
inline constexpr Reply REPLIES[] = {
    {'q', Move::IntroAsk, 4}, {'s', Move::IntroBack, 0}, {'=', Move::IntroBack, 0}, {'q', Move::IntroAsk, 3}, {'+', Move::IntroBack, 7}, {'=', Move::IntroBack, 1}, {'q', Move::IntroAsk, 1}, {'=', Move::IntroBack, 1}, {'q', Move::IntroAsk, 5}, {'s', Move::IntroBack, 3},
    {'=', Move::IntroBack, 2}, {'s', Move::IntroBack, 3}, {'c', Move::IntroBack, 6}, {'=', Move::IntroBack, 2}, {'+', Move::IntroBack, 2}, {'=', Move::IntroBack, 1}, {'+', Move::IntroBack, 2}, {'p', Move::IntroBack, 5}, {'=', Move::IntroBack, 1}, {'+', Move::IntroBack, 2},
    {'=', Move::IntroBack, 1}, {'c', Move::IntroBack, 2}, {'p', Move::IntroBack, 5}, {'=', Move::IntroBack, 1}, {'=', Move::IntroBack, 1}, {'h', Move::IntroBack, 4}, {'s', Move::IntroBack, 0}, {'m', Move::IntroBack, 4}, {'=', Move::IntroBack, 1}, {'q', Move::IntroBack, 0},
    {'=', Move::IntroBack, 1}, {'m', Move::IntroBack, 0}, {'=', Move::IntroBack, 4}, {'+', Move::IntroBack, 0}, {'=', Move::IntroBack, 1}, {'=', Move::IntroBack, 0}, {'m', Move::IntroBack, 4}, {'m', Move::IntroBack, 0}, {'=', Move::IntroBack, 4}, {'+', Move::IntroBack, 9},
    {'=', Move::IntroBack, 1}, {'X', Move::IntroBack, 5}, {'H', Move::IntroBack, 0}, {'=', Move::IntroBack, 6}, {'X', Move::IntroBack, 0}, {'s', Move::IntroBack, 3}, {'=', Move::IntroBack, 1}, {'c', Move::IntroBack, 0}, {'m', Move::IntroBack, 4}, {'=', Move::IntroBack, 3},
    {'c', Move::IntroBack, 0}, {'=', Move::IntroBack, 1}, {'s', Move::IntroBack, 8}, {'=', Move::IntroBack, 0}, {'s', Move::IntroBack, 3}, {'=', Move::IntroBack, 0}, {'q', Move::IntroBack, 0}, {'d', Move::IntroBack, 5}, {'=', Move::IntroBack, 1}, {'+', Move::IntroBack, 8},
    {'=', Move::IntroBack, 1}, {'q', Move::IntroBack, 0}, {'c', Move::IntroBack, 6}, {'=', Move::IntroBack, 1}, {'=', Move::IntroBack, 0}, {'s', Move::IntroBack, 0}, {'d', Move::IntroBack, 5}, {'=', Move::IntroBack, 3}, {'X', Move::IntroBack, 0}, {'c', Move::IntroBack, 6},
    {'H', Move::IntroBack, 5}, {'=', Move::IntroBack, 1}, {'+', Move::IntroBack, 2}, {'=', Move::IntroBack, 1}, {'s', Move::IntroBack, 3}, {'=', Move::IntroBack, 0}, {'e', Move::IntroBack, 7}, {'=', Move::IntroBack, 1}, {'q', Move::IntroAsk, 6}, {'d', Move::IntroBack, 5},
    {'=', Move::IntroBack, 1}, {'q', Move::Swap, 6}, {'d', Move::Swap, 10}, {'=', Move::Swap, 6}, {'=', Move::Swap, 7}, {'=', Move::Swap, 7}, {'=', Move::Swap, 7}, {'=', Move::Swap, 7}, {'=', Move::Swap, 7}, {'-', Move::Swap, 16},
    {'p', Move::Swap, 16}, {'=', Move::Swap, 15}, {'h', Move::SecretBack, 1}, {'c', Move::SecretBack, 1}, {'=', Move::SecretBack, 0}, {'m', Move::SecretBack, 3}, {'s', Move::SecretBack, 4}, {'=', Move::SecretBack, 0}, {'h', Move::SecretBack, 6}, {'s', Move::SecretBack, 2},
    {'=', Move::SecretBack, 2}, {'q', Move::SecretBack, 8}, {'c', Move::SecretBack, 7}, {'=', Move::SecretBack, 0}, {'s', Move::SecretBack, 5}, {'=', Move::SecretBack, 0}, {'s', Move::SecretBack, 5}, {'m', Move::SecretBack, 3}, {'=', Move::SecretBack, 0}, {'X', Move::SecretBack, 2},
    {'H', Move::SecretBack, 6}, {'=', Move::SecretBack, 0}, {'X', Move::SecretBack, 8}, {'H', Move::SecretBack, 2}, {'c', Move::SecretBack, 7}, {'=', Move::SecretBack, 0}, {'l', Move::SecretBack, 0}, {'=', Move::SecretBack, 0}, {'q', Move::SecretBack, 8}, {'=', Move::SecretBack, 0},
    {'s', Move::SecretBack, 5}, {'h', Move::SecretBack, 2}, {'=', Move::SecretBack, 0}, {'-', Move::SecretBack, 9}, {'s', Move::SecretBack, 5}, {'=', Move::SecretBack, 2}, {'p', Move::SecretBack, 12}, {'=', Move::SecretBack, 12}, {'l', Move::InviteBack, 0}, {'+', Move::InviteBack, 0},
    {'d', Move::InviteBack, 3}, {'p', Move::InviteBack, 1}, {'=', Move::InviteBack, 2}, {'c', Move::InviteBack, 0}, {'d', Move::InviteBack, 4}, {'=', Move::InviteBack, 2}, {'h', Move::InviteBack, 0}, {'=', Move::InviteBack, 2}, {'+', Move::InviteBack, 0}, {'p', Move::InviteBack, 1},
    {'=', Move::InviteBack, 2}, {'X', Move::InviteBack, 0}, {'b', Move::InviteBack, 0}, {'H', Move::InviteBack, 1}, {'=', Move::InviteBack, 4}, {'q', Move::InviteBack, 0}, {'c', Move::InviteBack, 4}, {'=', Move::InviteBack, 2}, {'l', Move::InviteBack, 6}, {'p', Move::InviteBack, 1},
    {'=', Move::InviteBack, 6}, {'b', Move::InviteBack, 0}, {'c', Move::InviteBack, 5}, {'=', Move::InviteBack, 0}, {'=', Move::InviteBack, 6}, {'=', Move::InviteBack, 7}, {'p', Move::InviteBack, 8}, {'=', Move::InviteBack, 9}, {'X', Move::InviteBack, 10}, {'c', Move::InviteBack, 11},
    {'+', Move::InviteBack, 12}, {'=', Move::InviteBack, 12}, {'b', Move::InviteBack, 13}, {'s', Move::InviteBack, 14}, {'i', Move::InviteBack, 15}, {'=', Move::InviteBack, 16}, {'g', Move::InviteBack, 6}, {'=', Move::InviteBack, 17}, {'+', Move::InviteBack, 6}, {'=', Move::InviteBack, 18},
    {'s', Move::MournBack, 0}, {'=', Move::MournBack, 2}, {'s', Move::MournBack, 1}, {'=', Move::MournBack, 2}, {'X', Move::MournBack, 5}, {'s', Move::MournBack, 3}, {'=', Move::MournBack, 3}, {'+', Move::MournBack, 9}, {'-', Move::MournBack, 11}, {'=', Move::MournBack, 9},
    {'s', Move::MournBack, 10}, {'=', Move::MournBack, 2}, {'s', Move::MournBack, 4}, {'h', Move::MournBack, 11}, {'=', Move::MournBack, 4}, {'X', Move::MournBack, 6}, {'H', Move::MournBack, 7}, {'=', Move::MournBack, 5}, {'b', Move::MournBack, 6}, {'=', Move::MournBack, 8},
    {'l', Move::MournBack, 12}, {'=', Move::MournBack, 12}, {'s', Move::MournBack, 13}, {'=', Move::MournBack, 2}, {'s', Move::MournBack, 9}, {'=', Move::MournBack, 9}, {'s', Move::MournBack, 1}, {'=', Move::MournBack, 14}, {'+', Move::MournBack, 15}, {'=', Move::MournBack, 15},
    {'s', Move::MournBack, 0}, {'=', Move::MournBack, 14}, {'q', Move::MournBack, 16}, {'=', Move::MournBack, 1}, {'s', Move::MournBack, 1}, {'=', Move::MournBack, 2}, {'s', Move::OddBack, 1}, {'m', Move::OddBack, 19}, {'=', Move::OddBack, 0}, {'s', Move::OddBack, 2},
    {'h', Move::OddBack, 18}, {'=', Move::OddBack, 0}, {'s', Move::OddBack, 2}, {'=', Move::OddBack, 0}, {'s', Move::OddBack, 2}, {'=', Move::OddBack, 13}, {'s', Move::OddBack, 1}, {'=', Move::OddBack, 1}, {'i', Move::OddBack, 12}, {'=', Move::OddBack, 0},
    {'s', Move::OddBack, 3}, {'=', Move::OddBack, 4}, {'s', Move::OddBack, 5}, {'h', Move::OddBack, 18}, {'=', Move::OddBack, 5}, {'s', Move::OddBack, 6}, {'=', Move::OddBack, 0}, {'m', Move::OddBack, 16}, {'s', Move::OddBack, 2}, {'=', Move::OddBack, 0},
    {'s', Move::OddBack, 7}, {'c', Move::OddBack, 8}, {'=', Move::OddBack, 7}, {'i', Move::OddBack, 7}, {'m', Move::OddBack, 16}, {'=', Move::OddBack, 7}, {'s', Move::OddBack, 9}, {'c', Move::OddBack, 8}, {'=', Move::OddBack, 7}, {'m', Move::OddBack, 16},
    {'=', Move::OddBack, 7}, {'s', Move::OddBack, 10}, {'=', Move::OddBack, 7}, {'m', Move::OddBack, 16}, {'s', Move::OddBack, 11}, {'=', Move::OddBack, 7}, {'m', Move::OddBack, 17}, {'h', Move::OddBack, 18}, {'=', Move::OddBack, 0}, {'s', Move::OddBack, 15},
    {'c', Move::OddBack, 8}, {'=', Move::OddBack, 0}, {'s', Move::OddBack, 9}, {'c', Move::OddBack, 14}, {'=', Move::OddBack, 9}, {'i', Move::OddBack, 12}, {'m', Move::OddBack, 16}, {'=', Move::OddBack, 0}, {'s', Move::OddBack, 2}, {'c', Move::OddBack, 14},
    {'=', Move::OddBack, 0}, {'s', Move::OddBack, 2}, {'=', Move::OddBack, 13}, {'s', Move::OddBack, 15}, {'c', Move::OddBack, 14}, {'=', Move::OddBack, 0}, {'m', Move::OddBack, 16}, {'s', Move::OddBack, 9}, {'=', Move::OddBack, 0}, {'c', Move::OddBack, 14},
    {'=', Move::OddBack, 0}, {'s', Move::OddBack, 9}, {'=', Move::OddBack, 0}, {'s', Move::OddBack, 9}, {'c', Move::OddBack, 14}, {'=', Move::OddBack, 9}, {'h', Move::QuarBack, 0}, {'s', Move::QuarBack, 2}, {'i', Move::QuarBack, 1}, {'=', Move::QuarBack, 0},
    {'p', Move::QuarBack, 0}, {'c', Move::QuarBack, 15}, {'=', Move::QuarBack, 1}, {'s', Move::QuarBack, 3}, {'h', Move::QuarBack, 4}, {'=', Move::QuarBack, 1}, {'s', Move::QuarBack, 3}, {'p', Move::QuarBack, 4}, {'=', Move::QuarBack, 5}, {'l', Move::QuarBack, 10},
    {'p', Move::QuarBack, 7}, {'=', Move::QuarBack, 10}, {'i', Move::QuarBack, 1}, {'s', Move::QuarBack, 3}, {'=', Move::QuarBack, 5}, {'p', Move::QuarBack, 4}, {'c', Move::QuarBack, 15}, {'=', Move::QuarBack, 6}, {'i', Move::QuarBack, 2}, {'h', Move::QuarBack, 4},
    {'=', Move::QuarBack, 2}, {'s', Move::QuarBack, 3}, {'p', Move::QuarBack, 4}, {'=', Move::QuarBack, 6}, {'s', Move::QuarBack, 3}, {'=', Move::QuarBack, 0}, {'g', Move::QuarBack, 3}, {'p', Move::QuarBack, 4}, {'=', Move::QuarBack, 5}, {'s', Move::QuarBack, 3},
    {'c', Move::QuarBack, 8}, {'=', Move::QuarBack, 5}, {'p', Move::QuarBack, 4}, {'s', Move::QuarBack, 3}, {'=', Move::QuarBack, 1}, {'H', Move::QuarBack, 9}, {'=', Move::QuarBack, 6}, {'a', Move::QuarBack, 11}, {'i', Move::QuarBack, 10}, {'s', Move::QuarBack, 2},
    {'=', Move::QuarBack, 15}, {'a', Move::QuarBack, 11}, {'=', Move::QuarBack, 10}, {'=', Move::QuarBack, 14}, {'s', Move::QuarBack, 14}, {'=', Move::QuarBack, 14}, {'a', Move::QuarBack, 11}, {'c', Move::QuarBack, 15}, {'=', Move::QuarBack, 10}, {'i', Move::QuarBack, 10},
    {'=', Move::QuarBack, 15}, {'=', Move::QuarBack, 15}, {'c', Move::QuarBack, 15}, {'a', Move::QuarBack, 11}, {'=', Move::QuarBack, 10}, {'s', Move::QuarBack, 14}, {'=', Move::QuarBack, 15}, {'=', Move::QuarBack, 15}, {'=', Move::QuarBack, 14}, {'c', Move::QuarBack, 15},
    {'s', Move::QuarBack, 13}, {'=', Move::QuarBack, 12}, {'=', Move::QuarBack, 14}, {'+', Move::Follow, 0}, {'c', Move::Follow, 4}, {'w', Move::Follow, 2}, {'=', Move::Follow, 0}, {'d', Move::Follow, 5}, {'+', Move::Follow, 1}, {'=', Move::Follow, 0},
    {'=', Move::Follow, 6}, {'=', Move::Follow, 7}, {'w', Move::Follow, 3}, {'=', Move::Follow, 0}, {'w', Move::Follow, 3}, {'c', Move::Follow, 4}, {'=', Move::Follow, 0}, {'c', Move::Follow, 4}, {'=', Move::Follow, 0}, {'=', Move::Follow, 0},
    {'=', Move::Follow, 8}, {'w', Move::Follow, 10}, {'=', Move::Follow, 10}, {'=', Move::Follow, 10}, {'w', Move::Follow, 3}, {'=', Move::Follow, 0}, {'a', Move::Follow, 5}, {'c', Move::Follow, 4}, {'+', Move::Follow, 11}, {'=', Move::Follow, 5},
    {'c', Move::Follow, 4}, {'=', Move::Follow, 0}, {'=', Move::Follow, 0}, {'=', Move::Follow, 12}, {'=', Move::Follow, 13}, {'=', Move::Follow, 0}, {'=', Move::Follow, 0}, {'=', Move::Follow, 1}, {'c', Move::Follow, 4}, {'=', Move::Follow, 0},
    {'=', Move::Follow, 0}, {'=', Move::Follow, 12}, {'c', Move::Follow, 4}, {'=', Move::Follow, 0}, {'=', Move::Follow, 1}, {'=', Move::Lead, 3}, {'H', Move::OfHumanBack, 0}, {'X', Move::OfHumanBack, 1}, {'d', Move::OfHumanBack, 1}, {'=', Move::OfHumanBack, 2},
    {'X', Move::OfHumanBack, 4}, {'H', Move::OfHumanBack, 3}, {'c', Move::OfHumanBack, 5}, {'=', Move::OfHumanBack, 0}, {'i', Move::OfHumanBack, 2}, {'=', Move::OfHumanBack, 0}, {'H', Move::OfHumanBack, 6}, {'d', Move::OfHumanBack, 1}, {'=', Move::OfHumanBack, 0}, {'H', Move::OfHumanBack, 6},
    {'d', Move::OfHumanBack, 1}, {'=', Move::OfHumanBack, 2}, {'X', Move::OfHumanBack, 4}, {'c', Move::OfHumanBack, 5}, {'=', Move::OfHumanBack, 4}, {'c', Move::OfHumanBack, 5}, {'i', Move::OfHumanBack, 8}, {'=', Move::OfHumanBack, 0}, {'i', Move::OfHumanBack, 9}, {'=', Move::OfHumanBack, 10},
    {'X', Move::OfHumanBack, 4}, {'=', Move::OfHumanBack, 5}, {'m', Move::OfHumanBack, 11}, {'=', Move::OfHumanBack, 10}, {'X', Move::OfHumanBack, 7}, {'=', Move::OfHumanBack, 0}, {'i', Move::OfHumanBack, 9}, {'H', Move::OfHumanBack, 0}, {'=', Move::OfHumanBack, 10}, {'s', Move::OfHumanBack, 12},
    {'X', Move::OfHumanBack, 7}, {'=', Move::OfHumanBack, 10}, {'i', Move::OfHumanBack, 9}, {'=', Move::OfHumanBack, 10}, {'X', Move::OfHumanBack, 4}, {'q', Move::OfHumanBack, 13}, {'=', Move::OfHumanBack, 0}, {'H', Move::OfHumanBack, 6}, {'=', Move::OfHumanBack, 0}, {'=', Move::OfHumanBack, 0},
    {'H', Move::OfHumanBack, 3}, {'X', Move::OfHumanBack, 4}, {'=', Move::OfHumanBack, 2}, {'X', Move::OfHumanBack, 7}, {'=', Move::OfHumanBack, 0}, {'c', Move::OfHumanBack, 5}, {'b', Move::OfHumanBack, 11}, {'=', Move::OfHumanBack, 0}, {'H', Move::OfHumanBack, 0}, {'X', Move::OfHumanBack, 7},
    {'=', Move::OfHumanBack, 10}, {'X', Move::OfHumanBack, 2}, {'=', Move::OfHumanBack, 0}, {'H', Move::OfHumanBack, 3}, {'=', Move::OfHumanBack, 4}, {'=', Move::OfHumanBack, 6}, {'X', Move::OfHumanBack, 4}, {'q', Move::OfHumanBack, 9}, {'=', Move::OfHumanBack, 10}, {'m', Move::OfHumanBack, 11},
    {'=', Move::OfHumanBack, 10}, {'X', Move::OfHumanBack, 14}, {'=', Move::OfHumanBack, 9}, {'d', Move::OfHumanBack, 1}, {'=', Move::OfHumanBack, 6}, {'=', Move::ArmyBack, 0}, {'=', Move::ArmyBack, 0}, {'l', Move::ArmyBack, 1}, {'c', Move::ArmyBack, 2}, {'X', Move::ArmyBack, 1},
    {'s', Move::ArmyBack, 3}, {'=', Move::ArmyBack, 1}, {'l', Move::ArmyBack, 1}, {'p', Move::ArmyBack, 4}, {'=', Move::ArmyBack, 1}, {'l', Move::ArmyBack, 1}, {'p', Move::ArmyBack, 5}, {'c', Move::ArmyBack, 1}, {'=', Move::ArmyBack, 6}, {'X', Move::ArmyBack, 1},
    {'H', Move::ArmyBack, 7}, {'=', Move::ArmyBack, 6}, {'b', Move::ArmyBack, 1}, {'c', Move::ArmyBack, 2}, {'=', Move::ArmyBack, 1}, {'b', Move::ArmyBack, 1}, {'s', Move::ArmyBack, 3}, {'=', Move::ArmyBack, 1}, {'q', Move::ArmyBack, 8}, {'b', Move::ArmyBack, 1},
    {'=', Move::ArmyBack, 1}, {'=', Move::ArmyBack, 1}, {'=', Move::ArmyBack, 1}, {'=', Move::ArmyBack, 1}, {'=', Move::ArmyBack, 9}, {'=', Move::ArmyBack, 9}, {'w', Move::ArmyBack, 10}, {'=', Move::ArmyBack, 1}, {'=', Move::ArmyBack, 1}, {'b', Move::ArmyBack, 11},
    {'=', Move::ArmyBack, 6}, {'=', Move::ArmyBack, 11}, {'=', Move::ArmyBack, 9}, {'=', Move::ArmyBack, 9}, {'=', Move::ArmyBack, 12}, {'=', Move::Army, 22}, {'=', Move::ArmyBack, 1}, {'=', Move::ArmyBack, 12}, {'=', Move::ArmyBack, 1}, {'=', Move::ArmyBack, 12},
    {'H', Move::ArmyBack, 7}, {'=', Move::ArmyBack, 1}, {'=', Move::ArmyBack, 9}, {'l', Move::ArmyBack, 1}, {'=', Move::ArmyBack, 6}, {'=', Move::ArmyBack, 1}, {'d', Move::SaveBack, 0}, {'c', Move::SaveBack, 1}, {'X', Move::SaveBack, 7}, {'=', Move::SaveBack, 0},
    {'q', Move::SaveBack, 2}, {'d', Move::SaveBack, 3}, {'=', Move::SaveBack, 2}, {'=', Move::SaveBack, 7}, {'c', Move::SaveBack, 7}, {'H', Move::SaveBack, 5}, {'=', Move::SaveBack, 3}, {'d', Move::SaveBack, 3}, {'q', Move::SaveBack, 2}, {'=', Move::SaveBack, 4},
    {'h', Move::SaveBack, 7}, {'=', Move::SaveBack, 7}, {'q', Move::SaveBack, 7}, {'c', Move::SaveBack, 1}, {'=', Move::SaveBack, 7}, {'X', Move::SaveBack, 7}, {'H', Move::SaveBack, 5}, {'=', Move::SaveBack, 7}, {'=', Move::SaveBack, 7}, {'p', Move::SaveBack, 6},
    {'=', Move::SaveBack, 7}, {'=', Move::SaveBack, 8}, {'=', Move::SaveBack, 8}, {'=', Move::SaveBack, 9}, {'=', Move::Save, 1}, {'=', Move::Save, 8}, {'=', Move::Save, 6}, {'=', Move::Save, 3}, {'b', Move::Save, 7}, {'=', Move::Save, 16},
    {'=', Move::Save, 16}, {'=', Move::Save, 16}, {'=', Move::Save, 10}, {'=', Move::Save, 15}, {'+', Move::WaysBack, 0}, {'-', Move::WaysBack, 1}, {'h', Move::WaysBack, 1}, {'=', Move::WaysBack, 0}, {'c', Move::WaysBack, 2}, {'s', Move::WaysBack, 2},
    {'h', Move::WaysBack, 3}, {'=', Move::WaysBack, 3}, {'+', Move::WaysBack, 4}, {'s', Move::WaysBack, 4}, {'-', Move::WaysBack, 5}, {'=', Move::WaysBack, 4}, {'l', Move::WaysBack, 6}, {'=', Move::WaysBack, 6}, {'t', Move::WaysBack, 7}, {'+', Move::WaysBack, 7},
    {'d', Move::WaysBack, 8}, {'-', Move::WaysBack, 8}, {'=', Move::WaysBack, 7}, {'a', Move::WaysBack, 9}, {'p', Move::WaysBack, 9}, {'=', Move::WaysBack, 9}, {'s', Move::WaysBack, 10}, {'+', Move::WaysBack, 10}, {'h', Move::WaysBack, 11}, {'=', Move::WaysBack, 10},
};
// What there is to report. where: the kinds of places it can happen at (letters, see world.py); own: it happens to somebody; so: what follows from it
struct Event { const char* where; char tone; bool own; int8_t so[6]; const char* fact; };
inline constexpr Event EVENTS[] = {
    {"ohw", 'f', true, {1, 0, 2, 33, 4, 35}, "猫に追いかけられた"},      // CatChase
    {"ohw", 's', true, {8, 9, 33, 13, 24, -1}, "猫にくわえていかれた"},      // CatTook
    {"ohw", 'f', false, {0, 3, 1, 4, 5, -1}, "猫がうろついてた"},      // CatSeen
    {"*", 'f', true, {1, 0, 2, 33, 4, -1}, "でかいクモに追いかけられた"},      // SpiderChase
    {"*", 's', true, {8, 33, 13, 24, -1, -1}, "でかいクモにつれていかれた"},      // SpiderTook
    {"*", 'f', false, {0, 3, 1, 4, 5, -1}, "でかいクモが巣を張ってた"},      // SpiderSeen
    {"*", 'f', true, {1, 0, 34, 35, -1, -1}, "クモの巣にからまった"},      // WebStuck
    {"wpod", 'e', true, {1, 0, 13, 4, -1, -1}, "ネズミにかじられた"},      // RatBite
    {"wpod", 's', true, {8, 9, 13, 24, -1, -1}, "ネズミに巣まで引きずられた"},      // RatTook
    {"wpod", 'f', false, {0, 3, 4, 5, -1, -1}, "ネズミが群れてた"},      // RatSeen
    {"wpg", 'f', true, {1, 0, 2, 4, -1, -1}, "毒アリにたかられた"},      // AntSwarm
    {"wpg", 'p', true, {29, 14, 30, 31, -1, -1}, "毒アリをしとめて食った"},      // AntWon
    {"wpg", 'f', false, {0, 12, 4, 5, -1, -1}, "毒アリが列を作ってた"},      // AntSeen
    {"wpgd", 'u', false, {15, 14, 12, 0, -1, -1}, "ミミズがはい出してた"},      // WormSeen
    {"wpgd", 'p', true, {29, 14, 30, 31, -1, -1}, "ミミズをしとめて食った"},      // WormWon
    {"o", 's', true, {24, 1, 33, 13, -1, -1}, "鳥にさらわれた"},      // BirdTook
    {"o", 'e', true, {1, 0, 3, -1, -1, -1}, "鳥につつかれた"},      // BirdPeck
    {"o", 'f', false, {3, 1, 0, 2, -1, -1}, "カラスがこっちを見てた"},      // BirdSeen
    {"g", 'f', false, {0, 2, 5, 1, -1, -1}, "ヘビがとぐろを巻いてた"},      // SnakeSeen
    {"g", 's', true, {24, 0, 5, -1, -1, -1}, "ヘビにのまれた"},      // SnakeTook
    {"g", 'e', true, {1, 0, 21, -1, -1, -1}, "ハチに刺された"},      // BeeSting
    {"g", 'u', false, {34, 15, 1, -1, -1, -1}, "カエルがとびだしてきた"},      // FrogSeen
    {"g", 'e', true, {1, 21, 20, -1, -1, -1}, "ダニに血を吸われた"},      // TickBite
    {"hwp", 'e', true, {20, 21, 1, -1, -1, -1}, "ハエにたかられた"},      // FlyPeck
    {"*", 'p', true, {29, 30, 19, 35, -1, -1}, "みんなでけものを追いはらった"},      // DroveOff
    {"*", 'p', true, {29, 30, -1, -1, -1, -1}, "けものを一人で追いはらった"},      // Repelled
    {"r", 'f', true, {1, 0, 35, 11, -1, -1}, "車にひかれかけた"},      // CarNear
    {"r", 's', true, {24, 1, 0, 5, -1, -1}, "車にひかれた"},      // CarHit
    {"r", 'n', false, {11, 1, 0, -1, -1, -1}, "車がひっきりなしに通ってた"},      // CarSeen
    {"r", 'f', true, {8, 9, 1, -1, -1, -1}, "排水溝に落ちた"},      // DrainFall
    {"ord", 'h', true, {28, 35, 29, -1, -1, -1}, "排水溝からはい出した"},      // DrainOut
    {"o", 'f', true, {9, 1, 10, 11, -1, -1}, "道に迷った"},      // Lost
    {"o", 'h', true, {28, 5, 10, -1, -1, -1}, "帰り道を見つけた"},      // FoundWay
    {"oh", 's', true, {9, 11, 33, 4, -1, -1}, "まだ帰ってこない"},      // Missing
    {"o", 's', true, {9, 10, 11, -1, -1, -1}, "仲間とはぐれた"},      // Apart
    {"h", 'h', true, {28, 27, 37, -1, -1, -1}, "ぶじに帰ってきた"},      // CameHome
    {"o", 'h', true, {15, 27, 16, 42, -1, -1}, "きれいな空を見た"},      // Sky
    {"ho", 'h', true, {27, 16, 10, -1, -1, -1}, "日なたであったまった"},      // Sun
    {"o", 'p', true, {15, 29, 16, -1, -1, -1}, "高い所から町を見わたした"},      // View
    {"o", 'u', false, {1, 3, 40, 42, -1, -1}, "人間がいっぱい歩いてた"},      // Crowd
    {"o", 'u', true, {15, 40, 27, -1, -1, -1}, "光る看板を見た"},      // Sign
    {"r", 'e', true, {0, 1, 21, -1, -1, -1}, "排気ガスでむせた"},      // Fumes
    {"o", 'h', true, {15, 17, 10, -1, -1, -1}, "店の明かりを見つけた"},      // Lights
    {"g", 'h', true, {27, 16, 10, -1, -1, -1}, "芝生で寝ころんだ"},      // Grass
    {"*", 'h', true, {14, 5, 6, 22, -1, -1}, "カスを見つけた"},      // CrumbFound
    {"hwpf", 's', false, {40, 32, 22, 4, -1, -1}, "カスがなくなってた"},      // CrumbGone
    {"f", 'h', false, {14, 5, 10, -1, -1, -1}, "カスサーバーがいっぱいだった"},      // ServerFull
    {"f", 'a', true, {22, 32, 1, 41, -1, -1}, "カスの取りあいになった"},      // ServerFight
    {"*", 'h', true, {27, 16, 36, 37, -1, -1}, "腹いっぱい食った"},      // AteWell
    {"*", 'e', true, {22, 21, 26, 8, -1, -1}, "腹が減って倒れかけた"},      // Starved
    {"*", 'n', true, {17, 1, 41, 18, -1, -1}, "知らない消しゴムに会った"},      // Met
    {"*", 'h', true, {27, 18, 36, 29, -1, -1}, "コミュニティに入った"},      // Joined
    {"*", 's', true, {26, 32, 40, 25, -1, -1}, "コミュニティから追いだされた"},      // Kicked
    {"*", 'n', false, {5, 18, 43, 41, -1, -1}, "集まりがあった"},      // Gathering
    {"*", 'n', false, {41, 27, 44, 39, -1, -1}, "新しいリーダーが決まった"},      // NewLead
    {"*", 'a', true, {26, 32, 25, 23, -1, -1}, "けんかになった"},      // Fight
    {"*", 'a', true, {32, 13, 1, 4, -1, -1}, "カスをうばわれた"},      // Robbed
    {"*", 'a', true, {26, 32, 13, -1, -1, -1}, "服をはがされた"},      // Stripped
    {"*", 'h', true, {37, 27, 16, -1, -1, -1}, "助けてもらった"},      // Helped
    {"*", 'p', true, {29, 28, 27, -1, -1, -1}, "仲間を助けた"},      // SavedOne
    {"*", 'a', true, {32, 38, 1, 26, -1, -1}, "裏切られた"},      // Betrayed
    {"*", 's', true, {26, 32, 8, 38, -1, -1}, "置いていかれた"},      // LeftBehind
    {"*", 'h', true, {6, 27, 34, 36, -1, -1}, "好きなやつができた"},      // InLove
    {"*", 's', true, {24, 26, 40, 1, -1, -1}, "死んだ"},      // Died
    {"*", 'f', true, {24, 4, 33, 40, -1, -1}, "死体を見つけた"},      // FoundDead
    {"*", 's', true, {24, 26, -1, -1, -1, -1}, "弔いをした"},      // Rite
    {"*", 'e', true, {21, 1, 22, 33, -1, -1}, "熱を出した"},      // Fever
    {"*", 'f', true, {21, 1, 26, 40, -1, -1}, "様子がおかしくなった"},      // Raving
    {"*", 'h', true, {28, 27, 37, -1, -1, -1}, "傷が治った"},      // Healed
    {"*", 'e', true, {21, 1, 26, 4, -1, -1}, "けがをした"},      // Hurt
    {"*", 'p', true, {19, 30, 18, -1, -1, -1}, "戦いの訓練をした"},      // Drill
    {"hw", 'p', true, {29, 19, 33, 41, -1, -1}, "人間に戦いをしかけた"},      // Raid
    {"hw", 's', true, {33, 13, 25, -1, -1, -1}, "人間に返りうちにされた"},      // RaidLost
    {"wp", 'p', true, {29, 28, 17, 27, -1, -1}, "工場の仲間を救いだした"},      // Rescued
    {"w", 'p', true, {29, 34, 19, -1, -1, -1}, "ベルトを止めてやった"},      // LineStop
    {"*", 'h', true, {45, 27, 39, 36, -1, -1}, "人間にカスをもらった"},      // HFed
    {"*", 'f', true, {46, 33, 3, 35, -1, -1}, "人間につぶされかけた"},      // HCrush
    {"*", 'e', true, {46, 13, 21, 26, -1, -1}, "人間にちぎられた"},      // HTore
    {"*", 'e', true, {46, 13, 21, 33, -1, -1}, "人間に切られた"},      // HCut
    {"*", 'f', true, {46, 33, 32, -1, -1, -1}, "人間に投げられた"},      // HThrew
    {"*", 'h', true, {45, 27, 39, 40, -1, -1}, "人間になでられた"},      // HStroke
    {"*", 'h', true, {45, 37, 39, -1, -1, -1}, "人間に手当てしてもらった"},      // HHeal
    {"*", 'f', true, {46, 40, 1, 6, -1, -1}, "人間に機械をうめこまれた"},      // HTag
    {"h", 'a', true, {46, 8, 32, -1, -1, -1}, "人間に閉じこめられた"},      // HLock
    {"h", 'h', false, {45, 27, 37, -1, -1, -1}, "人間がそうじしてくれた"},      // HClean
    {"*", 'f', false, {3, 40, 1, 41, -1, -1}, "人間がじっと見てた"},      // HWatch
    {"*", 'q', false, {40, 41, 1, -1, -1, -1}, "人間が光る板を見てた"},      // HBoard
    {"hw", 'u', false, {40, 15, 27, 33, -1, -1}, "人間がいなくなってた"},      // HGone
    {"h", 'q', false, {15, 40, 27, 39, -1, -1}, "人間がなにか買ってきた"},      // HBought
    {"w", 'u', true, {36, 33, 27, 26, -1, -1}, "人間に箱につめられた"},      // HBoxed
    {"*", 's', true, {46, 13, 24, 33, -1, -1}, "人間に殺された"},      // HKilled
    {"*", 'u', false, {45, 40, 35, 39, -1, -1}, "人間が見のがしてくれた"},      // HSpared
    {"*", 'h', true, {15, 22, 6, 10, -1, -1}, "おもちゃを見つけた"},      // Toy
    {"*", 'k', true, {19, 6, 1, -1, -1, -1}, "刃物を拾った"},      // Blade
    {"h", 'n', true, {22, 21, 10, -1, -1, -1}, "わらを運んだ"},      // Straw
    {"*", 'h', true, {15, 21, 27, 29, -1, -1}, "寝床を作った"},      // Nest
    {"h", 'p', true, {15, 29, 17, -1, -1, -1}, "家を組みたてた"},      // Built
    {"*", 'k', true, {6, 3, 5, 10, -1, -1}, "いい隠れ場所を見つけた"},      // Hideout
    {"*", 'h', true, {5, 10, 15, -1, -1, -1}, "近道を見つけた"},      // Shortcut
    {"*", 'f', true, {0, 5, 1, 4, -1, -1}, "あぶない場所を見つけた"},      // Danger
    {"*", 'h', true, {15, 10, 6, 16, -1, -1}, "おもしろい場所を見つけた"},      // Fun
    {"*", 'e', true, {1, 21, 34, 35, -1, -1}, "高い所から落ちた"},      // Fell
    {"*", 'p', true, {35, 29, 28, -1, -1, -1}, "うまく逃げだした"},      // Escaped
    {"*", 'd', false, {20, 0, 32, -1, -1, -1}, "まわりがよごれきってた"},      // Filthy
    {"*", 'd', false, {20, 0, 34, 40, -1, -1}, "ひどいにおいがした"},      // Stench
    {"*", 'f', false, {3, 40, 1, -1, -1, -1}, "でかい音がした"},      // Bang
    {"*", 'f', false, {10, 33, 11, -1, -1, -1}, "まっ暗になった"},      // Black
    {"p", 's', true, {24, 33, 26, -1, -1, -1}, "つぶされるのを見た"},      // Pressed
    {"w", 's', true, {24, 33, 46, 8, -1, -1}, "捨てられるのを見た"},      // Dumped
    {"w", 'u', false, {17, 41, 8, -1, -1, -1}, "新しいやつらが流れてきた"},      // NewOnes
    {"*", 'g', true, {34, 6, 20, -1, -1, -1}, "もらしてしまった"},      // Leaked
    {"*", 'h', true, {27, 36, 16, -1, -1, -1}, "いい夢を見た"},      // GoodDream
    {"*", 'f', true, {33, 10, 21, -1, -1, -1}, "こわい夢を見た"},      // BadDream
    {"*", 'n', true, {27, 33, 36, -1, -1, -1}, "入るための試験を受けた"},      // Exam
    {"*", 'k', true, {6, 40, 41, -1, -1, -1}, "ひみつの話を聞いた"},      // HeardSecret
    {"*", 'f', true, {33, 40, 10, -1, -1, -1}, "変な声を聞いた"},      // Haunted
    {"*", 'p', true, {29, 30, 34, -1, -1, -1}, "けんかに勝った"},      // Won
    {"*", 's', true, {13, 26, 19, -1, -1, -1}, "けんかに負けた"},      // LostFight
    {"*", 'g', true, {25, 26, 34, -1, -1, -1}, "おじけづいて逃げた"},      // Fled
};
}  // namespace says
