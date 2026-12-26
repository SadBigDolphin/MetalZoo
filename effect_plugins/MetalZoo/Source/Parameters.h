#pragma once
#include <array>

namespace metalzoo
{
enum Control { level, high, dist, low, middle, midFreq, frost, swarm, war, necro, feedback, bunker,
               bypass, oversampling, count };
struct Definition
{
    const char* id;
    const char* name;
    float min, max, step, initial;
    const char* unit;
};
inline constexpr Definition definitions[count] {
    {"level", "Level", 0, 100, .1f, 50, "%"},
    {"high", "High", -15, 15, .1f, -2, "dB"},
    {"dist", "Distortion", 0, 100, .1f, 55, "%"},
    {"low", "Low", -15, 15, .1f, 2, "dB"},
    {"middle", "Middle", -15, 15, .1f, -3, "dB"},
    {"midFreq", "Mid Freq", 200, 5000, 0, 800, "Hz"},
    {"frost", "Frost", 0, 100, .1f, 0, "%"},
    {"swarm", "Swarm", 0, 100, .1f, 0, "%"},
    {"war", "War", 0, 100, .1f, 0, "%"},
    {"necro", "Necro", 0, 100, .1f, 0, "%"},
    {"feedback", "Feedback", 0, 100, .1f, 0, "%"},
    {"bunker", "Bunker", 0, 100, .1f, 0, "%"},
    {"bypass", "Bypass", 0, 1, 1, 0, ""},
    {"oversampling", "Oversampling", 0, 2, 1, 0, ""}
};
inline constexpr const char* qualities[] {"Off","4x","8x"};
using Settings = std::array<float,count>;
constexpr Settings defaults()
{
    Settings s{};
    for (int i=0; i<count; ++i) s[i]=definitions[i].initial;
    return s;
}

// Patches leave output trim, bypass and quality under the player's control.
struct Preset
{
    const char* name;
    std::array<float,bypass-1> values;
};
inline constexpr Preset presets[] {
    //                         Hi Dist Lo Mid   Hz   Frost Swarm War Necro Feedback Bunker
    {"Classic",              {-2, 55, 2, -3,  800,    0,  0,  0,  0,  0,  0}},
    {"Norwegian Winter",     { 2, 65,-3,  3, 1650,   73,  0,  0,  0,  0,  0}},
    {"Frozen Forest",        {-1, 58,-1,  1, 1300,   58, 72,  0,  0,  0,  0}},
    {"Basement 1993",        { 3, 69,-4,  5,  910,   46,  0,  0, 80,  0,  0}},
    {"Bestial Warfare",      {-3, 74, 4, -2,  560,    0,  0, 87,  0,  0, 52}},
    {"Nuclear Desecration",  { 1, 84, 3,  3,  730,    0,  0, 96, 57,  0,  0}},
    {"Plague of Locusts",    { 0, 61,-2,  3, 2170,    0, 96,  0,  0, 69,  0}},
    {"Funeral Blizzard",     {-2, 60, 0,  2, 1100,   45, 61,  0,  0,  0, 66}},
    {"Zoo Escape",           {-3, 93, 1,  1,  950,   72, 87, 93, 61, 87, 83}}
};
}
