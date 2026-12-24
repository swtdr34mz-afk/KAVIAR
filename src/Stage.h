/* made by tools/design (contrabass.py MASK=1): the camera. A pixel of the 1400 x 576 window looks along ray = RAY * (x, y, 1); the water lies at z = 0. */
#pragma once
namespace stage {
constexpr float RAY[9] = { 0.000724095f, 0.000012875f, -0.530030191f, 0.000019089f, -0.000488387f, 0.865330219f, -0.000000000f, -0.000534780f, -0.520463407f }, EYE[3] = { .4f, -11.6f, 11.0f }, SPRING[2] = { .75f, -.90f };      /* SPRING: where the rings begin */
constexpr float EDGE[12] = { 216.6f, 309.4f, 399.2f, 489.3f, 579.6f, 670.1f, 760.8f, 851.8f, 984.6f, 1120.8f, 1219.2f, 1318.4f };      /* between the keys, in window pixels; key i lies between EDGE[i] and EDGE[i + 1] */
constexpr int KEYS = 11, HEAD = 214;      /* above HEAD: the head joint with the mouth */
}
