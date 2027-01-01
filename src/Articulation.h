#pragma once
#include <array>
namespace helio::fauna
{
// Designed performance ranges. These are acoustic targets for the synth,
// not measurements of organ dimensions. The side branch can stand for a
// pocket of air, a nasal passage or the shell around a stridulating organ.
struct Articulation
{
    float transition;      // seconds between the initiating sound and held vowel
    float jaw;             // aperture travel during transition
    float colour;          // initial change in pulse shape
    float tremor, flutter; // vibration rate (Hz) and strength at onset
    float hiss;            // noisy consonant
    float side, passage;   // side resonance (Hz) and relative opening area
    float body;            // radiation from the periodic source
    float lift;            // swell through the opening
};
constexpr Articulation phrasingTable[] = {
    //     move   gape   tone    Hz   roll  air   side  area   body  lift
    {.39f, .25f, .46f, 6.1f, .11f, .11f, 910, .30f, .11f, .36f},     // Timber wolf
    {.55f, .24f, .41f, 4.6f, .18f, .16f, 750, .48f, .12f, .41f},     // Grey wolf
    {.14f, .33f, .22f, 11.0f, .36f, .19f, 1330, .55f, .14f, .32f},   // Coyote
    {.46f, .31f, .47f, 70.0f, .72f, .28f, 390, .79f, .28f, .56f},    // Elk
    {.28f, .26f, -.14f, 29.0f, .66f, .36f, 182, .59f, 3.60f, .44f},  // Bison
    {.26f, .58f, -.68f, 26.0f, .94f, .11f, 1050, .98f, .54f, .71f},  // Meow
    {.21f, .10f, .06f, 25.6f, .35f, .21f, 296, .73f, 1.90f, .15f},   // Purr
    {.038f, .13f, .11f, 17.0f, .18f, .26f, 4910, .12f, .09f, .15f},  // Ground squirrel
    {.058f, .28f, .19f, 18.0f, .23f, .15f, 2120, .53f, .11f, .19f},  // Otter
    {.028f, -.17f, .35f, 23.0f, .15f, .07f, 5510, .10f, .11f, .12f}, // Spotted bat
    {.24f, .47f, -.22f, 12.2f, .22f, .15f, 377, .82f, .27f, .43f},   // Whoop
    {.83f, -.27f, .38f, 3.9f, .24f, .09f, 289, .76f, .28f, .12f},    // Humpback song
    {.18f, .20f, -.23f, 37.0f, .41f, .18f, 1170, .18f, 1.42f, .26f}, // Orca
    {.11f, -.25f, .22f, 17.0f, .17f, .07f, 4960, .08f, .04f, .31f},  // Bottlenose
    {.042f, .16f, -.23f, 38.0f, .71f, .03f, 3460, .09f, .70f, .12f}, // Porpoise
    {.35f, .42f, -.41f, 19.0f, .65f, .30f, 290, 1.4f, .38f, .62f},   // Elephant
    {.12f, .38f, .17f, 7.1f, .19f, .19f, 923, .51f, .13f, .26f},     // Spotted owl
    {.16f, .29f, .25f, 9.1f, .29f, .12f, 642, .53f, .19f, .26f},     // Great horned owl
    {.33f, .30f, .23f, 4.2f, .14f, .05f, 1050, .18f, .18f, .42f},    // Loon
    {.17f, .18f, .26f, 16.3f, .53f, .07f, 1160, .23f, .16f, .16f},   // Tremolo loon
    {.086f, .36f, -.31f, 22.5f, .46f, .27f, 1150, .95f, .51f, .32f}, // Goose
    {.17f, .19f, -.28f, 31.0f, .79f, .29f, 660, .84f, .56f, .27f},   // Crane
    {.085f, .25f, .08f, 49.0f, .91f, .34f, 1060, .61f, .44f, .23f},  // Raven
    {.10f, .35f, -.17f, 41.0f, .53f, .29f, 1250, .48f, .52f, .26f},  // Crow
    {.044f, .21f, .12f, 15.1f, .09f, .06f, 3680, .09f, .12f, .19f},  // Thrush
    {.038f, .16f, .16f, 12.1f, .23f, .08f, 4410, .11f, .12f, .12f},  // Sparrow
    {.034f, .14f, .13f, 19.0f, .23f, .09f, 4160, .14f, .17f, .24f},  // Warbler
    {.081f, .18f, -.19f, 22.1f, .24f, .13f, 2360, .42f, .24f, .25f}, // Killdeer
    {.059f, .12f, .16f, 13.9f, .16f, .05f, 1260, .08f, .10f, .23f},  // Poorwill
    {.051f, .22f, .17f, 8.2f, .17f, .07f, 3210, .15f, .06f, .28f},   // Chickadee
    {.11f, .33f, .34f, 6.1f, .11f, .07f, 800, .30f, .08f, .31f},     // Cuckoo
    {.23f, .32f, .25f, 5.2f, .10f, .11f, 671, .52f, .14f, .37f},     // Dove
    {.062f, .38f, -.39f, 39.0f, .72f, .12f, 302, .93f, 1.40f, .36f}, // Pig frog
    {.052f, .42f, -.30f, 42.0f, .51f, .10f, 993, .97f, .89f, .27f},  // Treefrog
    {.15f, .39f, -.28f, 31.0f, .52f, .18f, 214, 1.3f, 1.82f, .34f},  // Bullfrog
    {.36f, .21f, -.32f, 19.1f, .41f, .38f, 134, .72f, .61f, .24f},   // Alligator
    {.024f, .05f, .05f, 23.0f, .56f, .04f, 4270, .15f, .17f, .11f},  // Cricket
    {.055f, .09f, -.15f, 37.0f, .63f, .20f, 4500, .11f, .20f, .25f}, // Grasshopper
    {.22f, .13f, .19f, 82.0f, .39f, .14f, 3890, .12f, .25f, .55f},   // Cicada
    {.32f, -.11f, .21f, 21.6f, .33f, .12f, 559, .27f, .22f, .48f},   // Bumblebee
    {.105f, .31f, .12f, 5.1f, .08f, .13f, 880, .09f, .18f, .16f} // Human
};
} // namespace helio::fauna
