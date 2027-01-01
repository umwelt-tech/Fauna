#pragma once
namespace fauna
{
// Node numbers are also the bit positions in a connection mask. Stages
// accept only earlier nodes. This keeps arbitrary fan-in and branching
// predictable without cycles or allocation on the audio thread.
enum class Organ
{
    Off,
    Larynx,
    Syrinx,
    Baleen,
    Nasal,
    File,
    Tymbal,
    Wing
};
constexpr int tymbalRibs(float size)
{
    return 3 + int(7 * size);
}
enum class Chamber
{
    Bypass,
    Tube,
    Sac,
    Shell,
    Plate,
    Melon,
    Mouth,
    Membrane
};
inline constexpr const char* organNames[] = {"Off",         "Larynx",         "Syrinx", "Baleen fold",
                                             "Phonic lips", "File & scraper", "Tymbal", "Wings"};
inline constexpr const char* chamberNames[] = {"Bypass",     "Tube",  "Air sac", "Shell",
                                               "Wing plate", "Melon", "Mouth",   "Membrane"};
inline constexpr const char* nodes[] = {"A", "B", "I", "II", "III", "IV"};
} // namespace fauna
