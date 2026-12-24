/* Made by compose from the game's scores. Do not edit. */
#include "music.h"

static const StudioInstrument kInstrument[] = {
{ "reed", { 0, 1, 0.5, 0.6, 0.2, 0.3, 0.1 }, 6, 8, 0.34999999999999998, 10, 3, 1, 14, 7, 5, 0.20000000000000001, 0.90000000000000002 },
{ "tin", { 0, 1, 0.1, 0.5, 0.05, 0.1, 0.2 }, 6, 15, 0.5, 0, 2, 0, 0, 0, 3, 0.34999999999999998, 1 },
{ "bass", { 0, 0.6, 1, 0.7, 0.4, 0.3, 0.2, 0.1 }, 7, 15, 0.29999999999999999, 8, 4, 1, 0, 0, 2, 0.050000000000000003, 0.80000000000000004 },
};
static const StudioDrum kDrum[] = {
{ "tick", 1700, 1350, 0.01, 0.55000000000000004, 0.080000000000000002, 0.029999999999999999, 0, 0.29999999999999999 },
{ "thud", 620, 210, 0.029999999999999999, 0.90000000000000002, 0.25, 0.059999999999999998, 0.5, 0 },
};
static const StudioFigure kFigure[] = {
{ "up", 1, 1, 3, { 0, 1, 3, 0, 0, 0, 0 }, { 5, 5, 5, 0, 0, 0, 0 }, { 4, 4, 8, 0, 0, 0, 0 } },
{ "down", 0, 1, 2, { 3, 0, 0, 0, 0, 0, 0 }, { 4, 4, 0, 0, 0, 0, 0 }, { 4, 8, 0, 0, 0, 0, 0 } },
};
const StudioBand kBand = { kInstrument, kDrum, kFigure, 3, 2, 2, 0.59999999999999998, 0.5 };

/* ---- ball ---- */
static const StudioNote kN0_0_0[] = {
 {72,0,4}, {76,0,4}, {79,0,4}, {76,0,4}, {76,0,4}, {79,0,4}, {83,0,4}, {-1,0,4}, };
static const StudioNote kN0_0_1[] = {
 {-1,0,4}, {67,0,2}, {72,0,2}, {-1,0,4}, {76,0,4}, {-1,0,4}, {67,0,2}, {71,0,2}, {-1,0,4}, {76,0,4}, };
static const StudioNote kN0_0_2[] = {
 {48,0,6}, {-1,0,2}, {48,0,6}, {-1,0,2}, {52,0,6}, {-1,0,2}, {52,0,6}, {-1,0,2}, };
static const StudioNote kN0_0_3[] = {
 {1,0,4}, {0,0,4}, {1,0,4}, {0,0,4}, {1,0,4}, {0,0,4}, {1,0,4}, {0,0,4}, };
static const StudioTriad kT0_0[] = {
 {0,0,16}, {4,1,16}, };
static const StudioNote *const kL0_0[] = { kN0_0_0, kN0_0_1, kN0_0_2, kN0_0_3, };
static const short kC0_0[] = { 8, 10, 8, 8, };
static const StudioNote kN0_1_0[] = {
 {81,0,4}, {76,0,4}, {72,0,4}, {76,0,4}, {79,0,8}, {76,0,4}, {-1,0,4}, };
static const StudioNote kN0_1_1[] = {
 {-1,0,4}, {69,0,2}, {72,0,2}, {-1,0,4}, {76,0,4}, {-1,0,4}, {67,0,2}, {72,0,2}, {-1,0,4}, {76,0,4}, };
static const StudioNote kN0_1_2[] = {
 {45,0,6}, {-1,0,2}, {45,0,6}, {-1,0,2}, {48,0,6}, {-1,0,2}, {48,0,6}, {-1,0,2}, };
static const StudioNote kN0_1_3[] = {
 {1,0,4}, {0,0,4}, {1,0,4}, {0,0,4}, {1,0,4}, {0,0,4}, {1,0,4}, {0,0,4}, };
static const StudioTriad kT0_1[] = {
 {9,1,16}, {0,0,16}, };
static const StudioNote *const kL0_1[] = { kN0_1_0, kN0_1_1, kN0_1_2, kN0_1_3, };
static const short kC0_1[] = { 7, 10, 8, 8, };
static const StudioSection kS0[] = {
{ 32, 2, kT0_0, kL0_0, kC0_0 },
{ 32, 2, kT0_1, kL0_1, kC0_1 },
};
static const StudioPart kP0[] = { { 0, 1, -0 }, { 1, 0, 2 }, { 2, 0, 1 }, { -1, 0, -0 }, };
static const short kO0[] = { 0, 1, 1, 0, };

/* ---- end ---- */
static const StudioNote kN1_0_0[] = {
 {67,0,2}, {72,0,2}, {76,0,4}, {72,0,6}, {-1,0,2}, };
static const StudioNote kN1_0_1[] = {
 {48,0,4}, {55,0,4}, {48,0,6}, {-1,0,2}, };
static const StudioTriad kT1_0[] = {
 {0,0,16}, };
static const StudioNote *const kL1_0[] = { kN1_0_0, kN1_0_1, };
static const short kC1_0[] = { 5, 4, };
static const StudioSection kS1[] = {
{ 16, 1, kT1_0, kL1_0, kC1_0 },
};
static const StudioPart kP1[] = { { 0, 0, -0 }, { 2, 0, 1 }, };
static const short kO1[] = { 0, };

const StudioPiece kPiece[MUSIC_PIECES] = {
{ "ball", 8, 8, 1, 4, 4, kP0, kS0, kO0, 0, 0, 0.33406481206381583 },
{ "end", 8, 8, 0, 2, 1, kP1, kS1, kO1, 0, 0, 0.39304286819681222 },
};
