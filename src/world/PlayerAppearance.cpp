#include "world/PlayerAppearance.h"

#include "config/BasType.h"
#include "config/BasTypeList.h"
#include "config/IdkType.h"
#include "config/IdkTypeList.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/SlotAnimation.h"
#include "core/Buffer.h"
#include "core/MathUtils.h"
#include "graphics/AnimFrameset.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<JArray<int16_t>> PlayerAppearance::GAME0_DESTINATION_BODY_COLORS = JArray<JArray<int16_t>>{JArray<int16_t>{
    6798, 107, 10283, 16, 4797, 7744, 5799, 4634, -31839, 22433, 2983, -11343, 8, 5281, 10438, 3650, -27322, -21845,
    200, 571, 908, 21830, 28946, -15701, -14010},
    JArray<int16_t>{
    8741, 12, -1506, -22374, 7735, 8404, 1701, -27106, 24094, 10153, -8915, 4783, 1341, 16578, -30533, 25239, 8, 5281,
    10438, 3650, -27322, -21845, 200, 571, 908, 21830, 28946, -15701, -14010},
    JArray<int16_t>{
    25238, 8742, 12, -1506, -22374, 7735, 8404, 1701, -27106, 24094, 10153, -8915, 4783, 1341, 16578, -30533, 8, 5281,
    10438, 3650, -27322, -21845, 200, 571, 908, 21830, 28946, -15701, -14010},
    JArray<int16_t>{4626, 11146, 6439, 12, 4758, 10270},
    JArray<int16_t>{4550, 4537, 5681, 5673, 5790, 6806, 8076, 4574}};
JArray<JArray<int16_t>> PlayerAppearance::GAME0_DESTINATION_SKIN_COLORS = JArray<JArray<int16_t>>{JArray<int16_t>{
    6554, 115, 10304, 28, 5702, 7756, 5681, 4510, -31835, 22437, 2859, -11339, 16, 5157, 10446, 3658, -27314, -21965,
    472, 580, 784, 21966, 28950, -15697, -14002},
    JArray<int16_t>{
    9104, 10275, 7595, 3610, 7975, 8526, 918, -26734, 24466, 10145, -6882, 5027, 1457, 16565, -30545, 25486, 24, 5392,
    10429, 3673, -27335, -21957, 192, 687, 412, 21821, 28835, -15460, -14019},
    JArray<int16_t>(0), JArray<int16_t>(0), JArray<int16_t>(0)};
JArray<int16_t> PlayerAppearance::GAME0_SOURCE_SKIN_COLORS = JArray<int16_t>{-10304, 9104, -1, -1, -1};
JArray<int16_t> PlayerAppearance::GAME0_SOURCE_BODY_COLORS = JArray<int16_t>{6798, 8741, 25238, 4626, 4550};
JArray<int16_t> PlayerAppearance::GAME1_SOURCE_SKIN_COLORS = JArray<int16_t>{-4160, -4163, -8256, -8259, 22461};
JArray<int16_t> PlayerAppearance::GAME1_SOURCE_BODY_COLORS = JArray<int16_t>{960, 957, -21568, -21571, 22464};
JArray<JArray<int16_t>> PlayerAppearance::GAME1_DESTINATION_SKIN_COLORS = JArray<JArray<int16_t>>{JArray<int16_t>{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 4, 24, 44, 64, 84, 104, 304, 678, 698, 550, 934, 954, 6448, 6946, 6966, 2352, 2726, 2746, 10544, 10918,
    10938, 10304, 10550, 10570, 14640, 15014, 15034, 19760, 20134, 20154, -29392, -29018, -28998, 31024, 31270, 31290,
    -24272, -23898, -23878, -19152, -18778, -18758, -14032, -13658, -13638, -6864, -6490, -6470, 516, 536, 6788, 6808,
    11012, 11032, 14980, 15000, 21124, 21144, -28924, -28904, -22012, -21992, -12924, -12904},
    JArray<int16_t>{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 10339, 10574, 10425, 10398, 10345, 7512, 8507, 7378, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    JArray<int16_t>{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 4, 24, 44, 64, 84, 104, 304, 678, 698, 550, 934, 954, 6448, 6946, 6966, 2352, 2726, 2746, 10544, 10918,
    10938, 10304, 10550, 10570, 14640, 15014, 15034, 19760, 20134, 20154, -29392, -29018, -28998, 31024, 31270, 31290,
    -24272, -23898, -23878, -19152, -18778, -18758, -14032, -13658, -13638, -6864, -6490, -6470, 516, 536, 6788, 6808,
    11012, 11032, 14980, 15000, 21124, 21144, -28924, -28904, -22012, -21992, -12924, -12904},
    JArray<int16_t>{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 13753, 13737, 13719, 13883, 13863, 13974, 19643, 18601, 16532, 23993, 25121, 24980, 26944, 26921, 24854,
    27191, 27171, 26130, 26941, 28696, 30100, 12477, 10407, 10388, 10685, 10665, 10646, 6711, 6693, 6674, 6965, 7073,
    7056, 2361, 4387, 3346, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    JArray<int16_t>{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 4, 24, 44, 64, 84, 104, 304, 678, 698, 550, 934, 954, 6448, 6946, 6966, 2352, 2726, 2746, 10544, 10918,
    10938, 10304, 10550, 10570, 14640, 15014, 15034, 19760, 20134, 20154, -29392, -29018, -28998, 31024, 31270, 31290,
    -24272, -23898, -23878, -19152, -18778, -18758, -14032, -13658, -13638, -6864, -6490, -6470, 516, 536, 6788, 6808,
    11012, 11032, 14980, 15000, 21124, 21144, -28924, -28904, -22012, -21992, -12924, -12904}};
JArray<JArray<int16_t>> PlayerAppearance::GAME1_DESTINATION_BODY_COLORS = JArray<JArray<int16_t>>{JArray<int16_t>{
    10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940, 960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944,
    10310, 10556, 10576, 14646, 15020, 15040, 19766, 20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296,
    -24266, -23892, -23872, -19146, -18772, -18752, -14026, -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814,
    11018, 11038, 14986, 15006, 21130, 21150, -28918, -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110,
    310, 684, 704, 556, 940, 960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646,
    15020, 15040, 19766, 20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146,
    -18772, -18752, -14026, -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006,
    21130, 21150, -28918, -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940,
    960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646, 15020, 15040, 19766,
    20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146, -18772, -18752, -14026,
    -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006, 21130, 21150, -28918,
    -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940, 960, 6454, 6952, 6972,
    2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646, 15020, 15040, 19766, 20140, 20160, -29386,
    -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146, -18772, -18752, -14026, -13652, -13632,
    -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006, 21130, 21150, -28918, -28898, -22006,
    -21986, -12918, -12898},
    JArray<int16_t>{
    10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940, 960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944,
    10310, 10556, 10576, 14646, 15020, 15040, 19766, 20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296,
    -24266, -23892, -23872, -19146, -18772, -18752, -14026, -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814,
    11018, 11038, 14986, 15006, 21130, 21150, -28918, -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110,
    310, 684, 704, 556, 940, 960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646,
    15020, 15040, 19766, 20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146,
    -18772, -18752, -14026, -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006,
    21130, 21150, -28918, -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940,
    960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646, 15020, 15040, 19766,
    20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146, -18772, -18752, -14026,
    -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006, 21130, 21150, -28918,
    -28898, -22006, -21986, -12918, -12898, 10347, 10582, 10429, 10407, 10359, 8414, 9540, 10456, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    JArray<int16_t>{
    10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940, 960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944,
    10310, 10556, 10576, 14646, 15020, 15040, 19766, 20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296,
    -24266, -23892, -23872, -19146, -18772, -18752, -14026, -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814,
    11018, 11038, 14986, 15006, 21130, 21150, -28918, -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110,
    310, 684, 704, 556, 940, 960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646,
    15020, 15040, 19766, 20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146,
    -18772, -18752, -14026, -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006,
    21130, 21150, -28918, -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940,
    960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646, 15020, 15040, 19766,
    20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146, -18772, -18752, -14026,
    -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006, 21130, 21150, -28918,
    -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940, 960, 6454, 6952, 6972,
    2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646, 15020, 15040, 19766, 20140, 20160, -29386,
    -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146, -18772, -18752, -14026, -13652, -13632,
    -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006, 21130, 21150, -28918, -28898, -22006,
    -21986, -12918, -12898},
    JArray<int16_t>{
    4300, 3294, 3303, 3264, 4506, 4382, 4387, 5293, 7622, 7384, 8412, 7496, 86, 123, 111, 99, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940, 960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924,
    10944, 10310, 10556, 10576, 14646, 15020, 15040, 19766, 20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296,
    -24266, -23892, -23872, -19146, -18772, -18752, -14026, -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814,
    11018, 11038, 14986, 15006, 21130, 21150, -28918, -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110,
    310, 684, 704, 556, 940, 960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646,
    15020, 15040, 19766, 20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146,
    -18772, -18752, -14026, -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006,
    21130, 21150, -28918, -28898, -22006, -21986, -12918, -12898, 13766, 13745, 13726, 13890, 13743, 13852, 17602,
    18605, 21660, 24000, 24997, 24088, 27972, 25903, 26904, 27193, 27175, 27156, 30020, 28975, 29976, 12482, 13485,
    10392, 10692, 10669, 10776, 6717, 6695, 7830, 6971, 6951, 5910, 3389, 3369, 3356, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    JArray<int16_t>{
    10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940, 960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944,
    10310, 10556, 10576, 14646, 15020, 15040, 19766, 20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296,
    -24266, -23892, -23872, -19146, -18772, -18752, -14026, -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814,
    11018, 11038, 14986, 15006, 21130, 21150, -28918, -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110,
    310, 684, 704, 556, 940, 960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646,
    15020, 15040, 19766, 20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146,
    -18772, -18752, -14026, -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006,
    21130, 21150, -28918, -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940,
    960, 6454, 6952, 6972, 2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646, 15020, 15040, 19766,
    20140, 20160, -29386, -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146, -18772, -18752, -14026,
    -13652, -13632, -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006, 21130, 21150, -28918,
    -28898, -22006, -21986, -12918, -12898, 10, 30, 50, 70, 90, 110, 310, 684, 704, 556, 940, 960, 6454, 6952, 6972,
    2358, 2732, 2752, 10550, 10924, 10944, 10310, 10556, 10576, 14646, 15020, 15040, 19766, 20140, 20160, -29386,
    -29012, -28992, 31030, 31276, 31296, -24266, -23892, -23872, -19146, -18772, -18752, -14026, -13652, -13632,
    -6858, -6484, -6464, 522, 542, 6794, 6814, 11018, 11038, 14986, 15006, 21130, 21150, -28918, -28898, -22006,
    -21986, -12918, -12898}};
JArray<int> PlayerAppearance::BASE_PART_MAP = JArray<int>{8, 11, 4, 6, 9, 7, 10, 0};
JArray<Ref<SeqType>> PlayerAppearance::slotSeqTypes = JArray<Ref<SeqType>>(14);
JArray<int> PlayerAppearance::slotTweenFrames = JArray<int>(14);
ObjectCache<Ref<Model>> PlayerAppearance::bodyModels(260);
ObjectCache<Ref<Model>> PlayerAppearance::headModels(5);
JArray<int> PlayerAppearance::MALE_FEATURES = JArray<int>{0, 1, 2, 3, 4, 5, 6, 14};
Ref<PlayerAppearance> PlayerAppearance::DEFAULT;
JArray<int> PlayerAppearance::FEMALE_FEATURES = JArray<int>{7, 8, 9, 10, 11, 12, 13, 15};
JArray<Ref<AnimFrameset>> PlayerAppearance::slotCurrentFramesets = JArray<Ref<AnimFrameset>>(14);
JArray<int> PlayerAppearance::slotFrameDelays = JArray<int>(14);
JArray<Ref<AnimFrameset>> PlayerAppearance::slotTweenFramesets = JArray<Ref<AnimFrameset>>(14);
JArray<int> PlayerAppearance::slotDelayClocks = JArray<int>(14);
JArray<int> PlayerAppearance::slotCurrentFrames = JArray<int>(14);
JArray<JArray<int16_t>> PlayerAppearance::destinationBodyColors;
JArray<JArray<int16_t>> PlayerAppearance::destinationSkinColors;
JArray<int16_t> PlayerAppearance::sourceBodyColors;
JArray<int16_t> PlayerAppearance::sourceSkinColors;

void PlayerAppearance::clean() {
    bodyModels.clean(5);
    headModels.clean(5);
}

void PlayerAppearance::removeOld() {
    bodyModels.removeOld();
    headModels.removeOld();
}

void PlayerAppearance::clear() {
    bodyModels.clear();
    headModels.clear();
}

int PlayerAppearance::getModelCacheSize() {
    return bodyModels.size();
}

Ref<Model> PlayerAppearance::getPartialHeadModel(int animFrame, int hairId, int jawId, int nextFrame, Ref<SeqType> seqType, int delayDelta, int beardId) {
    int64_t cacheKey = (int64_t)jawId | ((int64_t)beardId << 16) | ((int64_t)hairId << 32);
    Ref<Model> model = headModels.get(cacheKey);
    if (model == nullptr) {
        JArray<Ref<RawModel>> models = JArray<Ref<RawModel>>(3);
        int modelCount = 0;
        if (!IdkTypeList::get(jawId)->isHeadModelReady() || !IdkTypeList::get(beardId)->isHeadModelReady() || !IdkTypeList::get(hairId)->isHeadModelReady()) {
            return nullptr;
        }
        Ref<RawModel> rawModel = IdkTypeList::get(jawId)->getHeadModel();
        if (rawModel != nullptr) {
            modelCount++;
            models[0] = rawModel;
        }
        rawModel = IdkTypeList::get(beardId)->getHeadModel();
        if (rawModel != nullptr) {
            models[modelCount++] = rawModel;
        }
        rawModel = IdkTypeList::get(hairId)->getHeadModel();
        if (rawModel != nullptr) {
            models[modelCount++] = rawModel;
        }
        rawModel = jnew<RawModel>(models, modelCount);
        for (int i = 0; i < 5; i++) {
            if (colors[i] < destinationBodyColors[i].length()) {
                rawModel->recolor(sourceBodyColors[i], destinationBodyColors[i][colors[i]]);
            }
            if (destinationSkinColors[i].length() > colors[i]) {
                rawModel->recolor(sourceSkinColors[i], destinationSkinColors[i][colors[i]]);
            }
        }
        model = rawModel->createModel(64, 768, -50, -10, -50);
        headModels.put(model, cacheKey);
    }
    if (seqType != nullptr) {
        model = seqType->animateEntity(model, animFrame, nextFrame, delayDelta);
    }
    return model;
}

void PlayerAppearance::updateChecksum() {
    int64_t previousChecksum = checksum;
    checksum = INT64_C(-1);
    JArray<int64_t> CRC64_TABLE = Buffer::CRC64_TABLE;
    checksum = CRC64_TABLE[(int)(((int64_t)(basId >> 8) ^ checksum) & INT64_C(255))] ^ (jvm::lushr(checksum, 8));
    checksum = CRC64_TABLE[(int)((checksum ^ (int64_t)basId) & INT64_C(255))] ^ (jvm::lushr(checksum, 8));
    for (int body = 0; body < 12; body++) {
        checksum = (jvm::lushr(checksum, 8)) ^ CRC64_TABLE[(int)((checksum ^ (int64_t)(identikit[body] >> 24)) & INT64_C(255))];
        checksum = (jvm::lushr(checksum, 8)) ^ CRC64_TABLE[(int)((checksum ^ (int64_t)(identikit[body] >> 16)) & INT64_C(255))];
        checksum = CRC64_TABLE[(int)(((int64_t)(identikit[body] >> 8) ^ checksum) & INT64_C(255))] ^ (jvm::lushr(checksum, 8));
        checksum = (jvm::lushr(checksum, 8)) ^ CRC64_TABLE[(int)((checksum ^ (int64_t)identikit[body]) & INT64_C(255))];
    }
    for (int color = 0; color < 5; color++) {
        checksum = CRC64_TABLE[(int)(((int64_t)colors[color] ^ checksum) & INT64_C(255))] ^ (jvm::lushr(checksum, 8));
    }
    checksum = CRC64_TABLE[(int)(((int64_t)(gender ? 1 : 0) ^ checksum) & INT64_C(255))] ^ (jvm::lushr(checksum, 8));
    if (previousChecksum != INT64_C(0) && checksum != previousChecksum) {
        bodyModels.remove(previousChecksum);
    }
}

void PlayerAppearance::setGender(bool female) {
    gender = female;
    updateChecksum();
}

void PlayerAppearance::set(JArray<int> colors, int npcId, bool female, JArray<int> identikit, int basId) {
    if (basId != this->basId) {
        this->basId = basId;
        modelTransformCache = nullptr;
    }
    if (identikit == nullptr) {
        identikit = JArray<int>(12);
        for (int i = 0; i < 8; i++) {
            for (int id = 0; id < IdkTypeList::count; id++) {
                Ref<IdkType> type = IdkTypeList::get(id);
                if (type != nullptr && !type->disable && type->feature == (female ? FEMALE_FEATURES[i] : MALE_FEATURES[i])) {
                    identikit[BASE_PART_MAP[i]] = INT32_MIN | id;
                    break;
                }
            }
        }
    }
    this->npcId = npcId;
    gender = female;
    this->colors = colors;
    this->identikit = identikit;
    updateChecksum();
}

void PlayerAppearance::setColor(int i, int color) {
    colors[i] = color;
    updateChecksum();
}

int PlayerAppearance::getAppearanceHash() {
    return npcId == -1 ? (identikit[8] << 10) + ((colors[0] << 25) + (colors[4] << 20)) + (identikit[0] << 15) + (identikit[11] << 5) + identikit[1] : NpcTypeList::get(npcId)->id + 305419896;
}

void PlayerAppearance::setIdentikit(int featureIndex, int identikit) {
    int part = BASE_PART_MAP[featureIndex];
    if (0 != this->identikit[part] && IdkTypeList::get(identikit) != nullptr) {
        this->identikit[part] = identikit | INT32_MIN;
        updateChecksum();
    }
}

Ref<Model> PlayerAppearance::getBodyModel(JArray<Ref<SlotAnimation>> slotAnims, int seqNextFrame, Ref<SeqType> movementSeq, Ref<SeqType> seq, int movementDelayClock, int seqTweenFrame, int seqDelayClock, int seqFrame, int movementFrame) {
    if (npcId != -1) {
        return NpcTypeList::get(npcId)->getBodyModel(slotAnims, seqTweenFrame, movementFrame, seqNextFrame, seqDelayClock, seqFrame, movementSeq, movementDelayClock, seq);
    }
    JArray<int> activeIdentikit = identikit;
    int64_t cacheKey = checksum;
    if (seq != nullptr && ((seq->mainhand >= 0) || (seq->offhand >= 0))) {
        activeIdentikit = JArray<int>(12);
        for (int i = 0; i < 12; i++) {
            activeIdentikit[i] = identikit[i];
        }
        if (seq->mainhand >= 0) {
            if (seq->mainhand == 65535) {
                cacheKey ^= INT64_C(-4294967296);
                activeIdentikit[5] = 0;
            } else {
                activeIdentikit[5] = seq->mainhand | 0x40000000;
                cacheKey ^= (int64_t)activeIdentikit[5] << 32;
            }
        }
        if (seq->offhand >= 0) {
            if (seq->offhand == 65535) {
                activeIdentikit[3] = 0;
                cacheKey ^= INT64_C(4294967295);
            } else {
                activeIdentikit[3] = seq->offhand | 0x40000000;
                cacheKey ^= activeIdentikit[3];
            }
        }
    }
    Ref<Model> model = bodyModels.get(cacheKey);
    bool notReady = false;
    int translateY = 0;
    int translateZ = 0;
    int rotateY = 0;
    int rotateX = 0;
    int rotateZ = 0;
    int cosRotY = 0;
    int sinRotY = 0;
    int cosRotZ = 0;
    int sinRotZ = 0;
    int intermediate = 0;
    int translateX = 0;
    if (model == nullptr) {
        notReady = false;
        int slot = 0;
        for (int i = 0; i < 12; i++) {
            slot = activeIdentikit[i];
            if ((slot & 0x40000000) == 0) {
                if ((slot & INT32_MIN) != 0 && !IdkTypeList::get(slot & 0x3FFFFFFF)->isBodyModelReady()) {
                    notReady = true;
                }
            } else if (!ObjTypeList::get(slot & 0x3FFFFFFF)->isWearModelReady(gender)) {
                notReady = true;
            }
        }
        if (notReady) {
            if (prevChecksum != INT64_C(-1)) {
                model = bodyModels.get(prevChecksum);
            }
            if (model == nullptr) {
                return nullptr;
            }
        }
        if (model == nullptr) {
            JArray<Ref<RawModel>> models = JArray<Ref<RawModel>>(12);
            int slotIndex = 0;
            for (slot = 0; slot < 12; slot++) {
                slotIndex = activeIdentikit[slot];
                Ref<RawModel> rawModel;
                if ((slotIndex & 0x40000000) != 0) {
                    rawModel = ObjTypeList::get(slotIndex & 0x3FFFFFFF)->getBodyModel(gender);
                    if (rawModel != nullptr) {
                        models[slot] = rawModel;
                    }
                } else if ((INT32_MIN & slotIndex) != 0) {
                    rawModel = IdkTypeList::get(slotIndex & 0x3FFFFFFF)->getBodyModel();
                    if (rawModel != nullptr) {
                        models[slot] = rawModel;
                    }
                }
            }
            Ref<BasType> basType = nullptr;
            if (basId != -1) {
                basType = BasTypeList::get(basId);
            }
            if (basType != nullptr && basType->modelRotateTranslate != nullptr) {
                for (slotIndex = 0; slotIndex < basType->modelRotateTranslate.length(); slotIndex++) {
                    if (basType->modelRotateTranslate[slotIndex] != nullptr && models[slotIndex] != nullptr) {
                        translateX = basType->modelRotateTranslate[slotIndex][0];
                        translateY = basType->modelRotateTranslate[slotIndex][1];
                        translateZ = basType->modelRotateTranslate[slotIndex][2];
                        rotateX = basType->modelRotateTranslate[slotIndex][4];
                        rotateY = basType->modelRotateTranslate[slotIndex][3];
                        rotateZ = basType->modelRotateTranslate[slotIndex][5];
                        if (modelTransformCache == nullptr) {
                            modelTransformCache = JArray<JArray<int>>(basType->modelRotateTranslate.length());
                        }
                        if (modelTransformCache[slotIndex] == nullptr) {
                            JArray<int> matrix = modelTransformCache[slotIndex] = JArray<int>(15);
                            if (rotateY == 0 && rotateX == 0 && rotateZ == 0) {
                                matrix[12] = -translateX;
                                matrix[13] = -translateY;
                                matrix[0] = matrix[4] = matrix[8] = 32768;
                                matrix[14] = -translateZ;
                            } else {
                                cosRotY = MathUtils::cos[rotateY] >> 1;
                                sinRotY = MathUtils::sin[rotateY] >> 1;
                                int cosRotX = MathUtils::cos[rotateX] >> 1;
                                int sinRotX = MathUtils::sin[rotateX] >> 1;
                                cosRotZ = MathUtils::cos[rotateZ] >> 1;
                                sinRotZ = MathUtils::sin[rotateZ] >> 1;
                                matrix[4] = (cosRotY * cosRotZ + 16384) >> 15;
                                matrix[5] = -sinRotY;
                                matrix[3] = (sinRotZ * cosRotY + 16384) >> 15;
                                matrix[2] = (cosRotY * sinRotX + 16384) >> 15;
                                matrix[8] = (cosRotX * cosRotY + 16384) >> 15;
                                int sinZsinY = (sinRotZ * sinRotY + 16384) >> 15;
                                matrix[0] = (sinRotX * sinZsinY + cosRotZ * cosRotX + 16384) >> 15;
                                matrix[14] = (matrix[8] * -translateZ + -translateY * matrix[5] + matrix[2] * -translateX + 16384) >> 15;
                                matrix[6] = (cosRotX * sinZsinY + cosRotZ * -sinRotX + 16384) >> 15;
                                intermediate = (cosRotZ * sinRotY + 16384) >> 15;
                                matrix[7] = (-sinRotZ * -sinRotX + intermediate * cosRotX + 16384) >> 15;
                                matrix[1] = (sinRotX * intermediate + cosRotX * -sinRotZ + 16384) >> 15;
                                matrix[12] = (-translateY * matrix[3] + matrix[0] * -translateX + -translateZ * matrix[6] + 16384) >> 15;
                                matrix[13] = (-translateY * matrix[4] + matrix[1] * -translateX + -translateZ * matrix[7] + 16384) >> 15;
                            }
                            matrix[9] = translateX;
                            matrix[11] = translateZ;
                            matrix[10] = translateY;
                        }
                        if ((rotateY != 0) || (rotateX != 0) || (rotateZ != 0)) {
                            models[slotIndex]->rotateXYZ(rotateY, rotateX, rotateZ);
                        }
                        if ((translateX != 0) || (translateY != 0) || (translateZ != 0)) {
                            models[slotIndex]->translate(translateX, translateY, translateZ);
                        }
                    }
                }
            }
            Ref<RawModel> combined = jnew<RawModel>(models, models.length());
            for (translateX = 0; translateX < 5; translateX++) {
                if (destinationBodyColors[translateX].length() > colors[translateX]) {
                    combined->recolor(sourceBodyColors[translateX], destinationBodyColors[translateX][colors[translateX]]);
                }
                if (destinationSkinColors[translateX].length() > colors[translateX]) {
                    combined->recolor(sourceSkinColors[translateX], destinationSkinColors[translateX][colors[translateX]]);
                }
            }
            model = combined->createModel(64, 850, -30, -50, -30);
            if (GlRenderer::enabled) {
                (jcast<GlModel>(model))->uploadBuffers(false, false, true, false, false, true);
            }
            bodyModels.put(model, cacheKey);
            prevChecksum = cacheKey;
        }
    }
    notReady = false;
    bool hasAlphaTransform = false;
    translateX = slotAnims == nullptr ? 0 : slotAnims.length();
    bool hasColorTransform = false;
    bool hasModelTransform = false;
    int packed = 0;
    for (translateY = 0; translateY < translateX; translateY++) {
        if (slotAnims[translateY] != nullptr) {
            Ref<SeqType> slotSeqType = SeqTypeList::get(slotAnims[translateY]->seqId);
            if (slotSeqType->frames != nullptr) {
                notReady = true;
                slotSeqTypes[translateY] = slotSeqType;
                rotateY = slotAnims[translateY]->currentFrame;
                rotateX = slotAnims[translateY]->nextFrame;
                rotateZ = slotSeqType->frames[rotateY];
                slotCurrentFramesets[translateY] = SeqTypeList::getAnimFrameset(jvm::iushr(rotateZ, 16));
                rotateZ &= 0xFFFF;
                slotCurrentFrames[translateY] = rotateZ;
                if (slotCurrentFramesets[translateY] != nullptr) {
                    hasColorTransform |= slotCurrentFramesets[translateY]->isColorTransformed(rotateZ);
                    hasAlphaTransform |= slotCurrentFramesets[translateY]->isAlphaTransformed(rotateZ);
                    hasModelTransform |= slotSeqType->hasModelTransforms;
                }
                if (slotSeqType->tweens() && rotateX != -1 && rotateX < slotSeqType->frames.length()) {
                    slotFrameDelays[translateY] = slotSeqType->frameDelay[rotateY];
                    slotDelayClocks[translateY] = slotAnims[translateY]->delayClock;
                    packed = slotSeqType->frames[rotateX];
                    slotTweenFramesets[translateY] = SeqTypeList::getAnimFrameset(jvm::iushr(packed, 16));
                    int tweenFrame = packed & 0xFFFF;
                    slotTweenFrames[translateY] = tweenFrame;
                    if (slotTweenFramesets[translateY] != nullptr) {
                        hasColorTransform |= slotTweenFramesets[translateY]->isColorTransformed(tweenFrame);
                        hasAlphaTransform |= slotTweenFramesets[translateY]->isAlphaTransformed(tweenFrame);
                    }
                } else {
                    slotFrameDelays[translateY] = 0;
                    slotDelayClocks[translateY] = 0;
                    slotTweenFramesets[translateY] = nullptr;
                    slotTweenFrames[translateY] = -1;
                }
            }
        }
    }
    if (!notReady && seq == nullptr && movementSeq == nullptr) {
        return model;
    }
    translateY = -1;
    translateZ = -1;
    rotateY = 0;
    Ref<AnimFrameset> seqTweenFrameset = nullptr;
    Ref<AnimFrameset> seqFrameset = nullptr;
    if (seq != nullptr) {
        translateY = seq->frames[seqFrame];
        packed = jvm::iushr(translateY, 16);
        seqFrameset = SeqTypeList::getAnimFrameset(packed);
        translateY &= 0xFFFF;
        if (seqFrameset != nullptr) {
            hasColorTransform |= seqFrameset->isColorTransformed(translateY);
            hasAlphaTransform |= seqFrameset->isAlphaTransformed(translateY);
            hasModelTransform |= seq->hasModelTransforms;
        }
        if (seq->tweens() && seqNextFrame != -1 && seq->frames.length() > seqNextFrame) {
            translateZ = seq->frames[seqNextFrame];
            cosRotY = jvm::iushr(translateZ, 16);
            translateZ &= 0xFFFF;
            rotateY = seq->frameDelay[seqFrame];
            if (packed == cosRotY) {
                seqTweenFrameset = seqFrameset;
            } else {
                seqTweenFrameset = SeqTypeList::getAnimFrameset(jvm::iushr(translateZ, 16));
            }
            if (seqTweenFrameset != nullptr) {
                hasColorTransform |= seqTweenFrameset->isColorTransformed(translateZ);
                hasAlphaTransform |= seqTweenFrameset->isAlphaTransformed(translateZ);
            }
        }
    }
    packed = -1;
    cosRotY = -1;
    Ref<AnimFrameset> movementFrameset = nullptr;
    Ref<AnimFrameset> movementTweenFrameset = nullptr;
    sinRotY = 0;
    if (movementSeq != nullptr) {
        packed = movementSeq->frames[movementFrame];
        cosRotZ = jvm::iushr(packed, 16);
        packed &= 0xFFFF;
        movementFrameset = SeqTypeList::getAnimFrameset(cosRotZ);
        if (movementFrameset != nullptr) {
            hasColorTransform |= movementFrameset->isColorTransformed(packed);
            hasAlphaTransform |= movementFrameset->isAlphaTransformed(packed);
            hasModelTransform |= movementSeq->hasModelTransforms;
        }
        if (movementSeq->tweens() && seqTweenFrame != -1 && movementSeq->frames.length() > seqTweenFrame) {
            sinRotY = movementSeq->frameDelay[movementFrame];
            cosRotY = movementSeq->frames[seqTweenFrame];
            sinRotZ = jvm::iushr(cosRotY, 16);
            cosRotY &= 0xFFFF;
            if (cosRotZ == sinRotZ) {
                movementTweenFrameset = movementFrameset;
            } else {
                movementTweenFrameset = SeqTypeList::getAnimFrameset(jvm::iushr(cosRotY, 16));
            }
            if (movementTweenFrameset != nullptr) {
                hasColorTransform |= movementTweenFrameset->isColorTransformed(cosRotY);
                hasAlphaTransform |= movementTweenFrameset->isAlphaTransformed(cosRotY);
            }
        }
    }
    Ref<Model> animatedModel = model->copyForEntity(!hasAlphaTransform, !hasColorTransform, !hasModelTransform);
    sinRotZ = 0;
    intermediate = 1;
    while (sinRotZ < translateX) {
        if (slotCurrentFramesets[sinRotZ] != nullptr) {
            animatedModel->applyMaskedAnimation(slotCurrentFramesets[sinRotZ], slotCurrentFrames[sinRotZ], slotTweenFramesets[sinRotZ], slotTweenFrames[sinRotZ], slotDelayClocks[sinRotZ] - 1, slotFrameDelays[sinRotZ], intermediate, slotSeqTypes[sinRotZ]->hasModelTransforms, modelTransformCache[sinRotZ]);
        }
        sinRotZ++;
        intermediate <<= 1;
    }
    if (seqFrameset != nullptr && movementFrameset != nullptr) {
        animatedModel->applyDualAnimation(seqFrameset, translateY, seqTweenFrameset, translateZ, seqDelayClock - 1, rotateY, movementFrameset, packed, movementTweenFrameset, cosRotY, movementDelayClock - 1, sinRotY, seq->framegroup, seq->hasModelTransforms | movementSeq->hasModelTransforms);
    } else if (seqFrameset != nullptr) {
        animatedModel->applyAnimation(seqFrameset, translateY, seqTweenFrameset, translateZ, seqDelayClock - 1, rotateY, seq->hasModelTransforms);
    } else if (movementFrameset != nullptr) {
        animatedModel->applyAnimation(movementFrameset, packed, movementTweenFrameset, cosRotY, movementDelayClock - 1, sinRotY, movementSeq->hasModelTransforms);
    }
    for (sinRotZ = 0; sinRotZ < translateX; sinRotZ++) {
        slotCurrentFramesets[sinRotZ] = nullptr;
        slotTweenFramesets[sinRotZ] = nullptr;
        slotSeqTypes[sinRotZ] = nullptr;
    }
    return animatedModel;
}

Ref<Model> PlayerAppearance::getHeadModel(int frame, Ref<SeqType> seqType, int nextFrame, int delayDelta) {
    if (npcId != -1) {
        return NpcTypeList::get(npcId)->getHeadModel(seqType, frame, delayDelta, nextFrame);
    }
    Ref<Model> model = headModels.get(checksum);
    if (model == nullptr) {
        bool notReady = false;
        int slotId = 0;
        for (int i = 0; i < 12; i++) {
            slotId = identikit[i];
            if ((slotId & 0x40000000) == 0) {
                if ((slotId & INT32_MIN) != 0 && !IdkTypeList::get(slotId & 0x3FFFFFFF)->isHeadModelReady()) {
                    notReady = true;
                }
            } else if (!ObjTypeList::get(slotId & 0x3FFFFFFF)->isHeadModelReady(gender)) {
                notReady = true;
            }
        }
        if (notReady) {
            return nullptr;
        }
        JArray<Ref<RawModel>> models = JArray<Ref<RawModel>>(12);
        slotId = 0;
        int slot = 0;
        for (int i = 0; i < 12; i++) {
            slot = identikit[i];
            Ref<RawModel> rawModel;
            if ((slot & 0x40000000) != 0) {
                rawModel = ObjTypeList::get(slot & 0x3FFFFFFF)->getHeadModel(gender);
                if (rawModel != nullptr) {
                    models[slotId++] = rawModel;
                }
            } else if ((INT32_MIN & slot) != 0) {
                rawModel = IdkTypeList::get(slot & 0x3FFFFFFF)->getHeadModel();
                if (rawModel != nullptr) {
                    models[slotId++] = rawModel;
                }
            }
        }
        Ref<RawModel> combined = jnew<RawModel>(models, slotId);
        for (slot = 0; slot < 5; slot++) {
            if (destinationBodyColors[slot].length() > colors[slot]) {
                combined->recolor(sourceBodyColors[slot], destinationBodyColors[slot][colors[slot]]);
            }
            if (destinationSkinColors[slot].length() > colors[slot]) {
                combined->recolor(sourceSkinColors[slot], destinationSkinColors[slot][colors[slot]]);
            }
        }
        model = combined->createModel(64, 768, -50, -10, -50);
        headModels.put(model, checksum);
    }
    if (seqType != nullptr) {
        model = seqType->animateEntity(model, delayDelta, frame, nextFrame);
    }
    return model;
}

void PlayerAppearance::clinit() {
    DEFAULT = jnew<PlayerAppearance>();
}

} // namespace rt4
