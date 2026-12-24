/* SPDX-License-Identifier: MPL-2.0
 * The instruments. FLUTE and OBOE were fitted to recordings of real ones (VSCO 2 CE, CC0; measured, not sampled);
 * the low flutes are the same air column, wider and longer. */
#pragma once
#include "wind.h"
namespace pk
{
enum { FLUTE, ALTO, BASS, CONTRABASS, OBOE, COR, NINST };
static const char *const INST[NINST] = {"FLUTE", "ALTO FLUTE", "BASS FLUTE", "CONTRABASS FLUTE", "OBOE", "COR ANGLAIS"};
static const int KEYLO[NINST] = {58, 53, 41, 24, 57, 40}, KEYHI[NINST] = {96, 86, 79, 67, 91, 84};
/* the breath a player uses, 0..1, onto the pressure at which the tube speaks */
inline float press(int inst, float d) {
    static const float LO[NINST] = {.44f, .46f, .54f, .54f, .75f, .75f}, HI[NINST] = {1.02f, 1.04f, 1.06f, 1.02f, .93f, .92f};
    return LO[inst] + (HI[inst] - LO[inst]) * d;
}
/*                          JETR   JETG  OFF   DRIVE LOSS  REFL  TURB  AIR   AIRHZ RAD   F1    G1   F2    G2   BLOW  END  LEVEL */
static const Tone TONES[NINST] = {
    {{.486f, 2.18f, .58f, .231f, 7.1f, .87f, .26f, .127f, 1300, 1.40f, 1028, 7.0f, 2013, 6.0f, .43f, .34f, 1}, 0},
    {{.480f, 2.20f, .62f, .245f, 6.4f, .87f, .30f, .16f, 1150, 1.25f, 760, 6.5f, 1600, 5.0f, .50f, .42f, 1}, 0},
    {{.474f, 2.25f, .66f, .275f, 6.0f, .87f, .36f, .21f, 1000, 1.20f, 480, 5.5f, 1150, 5.0f, .60f, .48f, 1}, 0},
    {{.470f, 2.30f, .70f, .300f, 7.0f, .87f, .42f, .26f, 900, 1.30f, 270, 5.0f, 760, 5.5f, .70f, .52f, 1}, 0},
    {{.4147f, .46f, 0, .3645f, 17, .983f, .09f, .02f, 2600, -.10f, 1230, 17.0f, 2900, 5.0f, 1, 0, 1}, 1},
    {{.4147f, .46f, 0, .3645f, 13, .983f, .10f, .025f, 1900, -.20f, 900, 14.0f, 2050, 3.0f, 1, 0, 1}, 1},
};
}
