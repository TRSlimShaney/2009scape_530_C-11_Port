// A module for the console's second processor: lets the sound chip play the notes of a song by itself (src/audio/SoundChip.h). The
// client sends samples for the chip's memory, and then what each of its 48 voices has to do, and when. That is done a fixed time
// later, so that it comes evenly, however unevenly the client sends it.
//
// Besides, audsrv plays what the client still mixes, through the second of the chip's two halves. All of the first half's voices go
// through the second, too.
#include <intrman.h>
#include <irx.h>
#include <libsd.h>
#include <loadcore.h>
#include <sifcmd.h>
#include <sifman.h>
#include <sysclib.h>
#include <thbase.h>

IRX_ID("chip", 1, 1);

enum {
    SERVICE = 0x52543443, COMMANDS = 1, UPLOAD = 2,  // as in ChipPlayer.cpp
    START = 0, CHANGE = 1, STOP = 2, NOW = 3,
    VOICES = 48, ROOM = 2048,  // commands; a power of 2
    FRAMES = 22050,  // of the song, a second
    TICK = 2000,  // microseconds: how often it looks
    LATER = FRAMES * 15 / 100, LEAST = FRAMES * 3 / 100, MOST = FRAMES * 20 / 100, SILENT = FRAMES / 2,
    NEWS = 128,  // how many parts of the song it looks at before it changes the delay
    FULL = 0x3FFF
};

struct Command {
    u32 when;
    u8 voice, what;
    u16 pitch, left, right;
    u32 place;
};
struct Voice {
    s32 left, right;          // 256 times the volumes, which is enough for steps that get there
    s32 leftStep, rightStep;  // for each tick
    u16 leftEnd, rightEnd, leftNow, rightNow, pitch;
    u16 ticks;                // that are left
    u32 loop;                 // where its loop begins, if that is before where it started; the chip takes it only when it plays
};

static struct Command ring[ROOM];
static volatile u32 written = 0, done = 0;
static struct Voice voices[VOICES];
static u8 received[8 * 1024 + 64] __attribute__((aligned(64)));
static u32 answer[4] __attribute__((aligned(16)));

// When the song's first frame is, by the clock here. It is corrected by what comes too late or much too early.
static volatile int isRunning = 0;
static volatile u32 offset = 0, lastNews = 0;
static int newsCount = 0, leastEarly = 0, hurry = 0;
static volatile u32 tooLate = 0, started = 0;

// In frames of the song, since this began
static u32 now(void) {
    static u32 before = 0, rest = 0, frames = 0;
    iop_sys_clock_t clock;
    int state;
    u32 result, passed;
    CpuSuspendIntr(&state);
    GetSystemTime(&clock);
    passed = (clock.lo - before) / 32;  // the clock has 36864000 a second, so these are 1152000
    before += passed * 32;
    rest += passed;
    // 22050 / 1152000 is 49 / 2560
    frames += rest / 2560 * 49;
    rest %= 2560;
    result = frames + rest * 49 / 2560;
    CpuResumeIntr(state);
    return result;
}

static void setVolume(int voice, struct Voice *v) {
    const u16 left = v->left >> 9, right = v->right >> 9;  // half as loud, as what audsrv plays
    if (left != v->leftNow) sceSdSetParam(voice | SD_VPARAM_VOLL, v->leftNow = left);
    if (right != v->rightNow) sceSdSetParam(voice | SD_VPARAM_VOLR, v->rightNow = right);
}

// audsrv undoes this when it begins to play, so it is done again now and then. It wants the first half silent; the second one's volume is its own.
static void joinHalves(void) {
    sceSdSetParam(0 | SD_PARAM_MVOLL, FULL);
    sceSdSetParam(0 | SD_PARAM_MVOLR, FULL);
    sceSdSetParam(0 | SD_PARAM_MMIX, sceSdGetParam(0 | SD_PARAM_MMIX) | 0xC00);  // its voices
    sceSdSetParam(1 | SD_PARAM_MMIX, sceSdGetParam(1 | SD_PARAM_MMIX) | 0xC0C);  // its own, and what comes from the other half
    sceSdSetParam(1 | SD_PARAM_AVOLL, 0x7FFF);
    sceSdSetParam(1 | SD_PARAM_AVOLR, 0x7FFF);
}

static void setUp(void) {
    int core, voice;
    for (core = 0; core < 2; core++) {
        sceSdSetSwitch(core | SD_SWITCH_KOFF, 0xFFFFFF);
        sceSdSetSwitch(core | SD_SWITCH_PMON, 0);
        sceSdSetSwitch(core | SD_SWITCH_NON, 0);
        sceSdSetSwitch(core | SD_SWITCH_VMIXL, 0xFFFFFF);
        sceSdSetSwitch(core | SD_SWITCH_VMIXR, 0xFFFFFF);
        sceSdSetSwitch(core | SD_SWITCH_VMIXEL, 0);
        sceSdSetSwitch(core | SD_SWITCH_VMIXER, 0);
    }
    joinHalves();
    for (voice = 0; voice < VOICES; voice++) {
        sceSdSetParam(voice | SD_VPARAM_VOLL, 0);
        sceSdSetParam(voice | SD_VPARAM_VOLR, 0);
        sceSdSetParam(voice | SD_VPARAM_ADSR1, SD_SET_ADSR1(SD_ADSR_AR_LINEARi, 0, 0xF, 0xF));  // at once as loud as it can be, and stays so
        sceSdSetParam(voice | SD_VPARAM_ADSR2, SD_SET_ADSR2(SD_ADSR_SR_LINEARi, 0x7F, SD_ADSR_RR_LINEARd, 0));
    }
}

static void tick(void) {
    static int isQuiet = 0;
    const u32 moment = now();
    u32 start[2] = {0, 0}, stop[2] = {0, 0};
    int i;
    if (!isRunning) return;
    // If the client doesn't go on, no note may hang on until it does.
    if ((s32)(moment - lastNews) > SILENT) {
        if (!isQuiet) for (i = 0; i < 2; i++) sceSdSetSwitch(i | SD_SWITCH_VMIXL, 0), sceSdSetSwitch(i | SD_SWITCH_VMIXR, 0);
        isQuiet = 1;
    } else if (isQuiet) {
        for (i = 0; i < 2; i++) sceSdSetSwitch(i | SD_SWITCH_VMIXL, 0xFFFFFF), sceSdSetSwitch(i | SD_SWITCH_VMIXR, 0xFFFFFF);
        isQuiet = 0;
    }
    for (i = 0; i < VOICES; i++) {
        struct Voice *const v = &voices[i];
        if (v->loop != 0) {
            sceSdSetAddr(i | SD_VADDR_LSAX, v->loop);
            v->loop = 0;
        }
        if (v->ticks == 0) continue;
        if (--v->ticks == 0) {
            v->left = v->leftEnd << 8;
            v->right = v->rightEnd << 8;
        } else {
            v->left += v->leftStep;
            v->right += v->rightStep;
        }
        setVolume(i, v);
    }
    while (done != written) {
        const struct Command *const c = &ring[done % ROOM];
        struct Voice *const v = &voices[c->voice];
        const int core = c->voice & 1, bit = 1 << (c->voice >> 1);
        if ((s32)(moment - (c->when + offset)) < 0) break;
        if (c->what == START) {
            const u32 first = c->place >> 15;
            const s32 loop = (s32)(c->place << 17) >> 17;
            sceSdSetAddr(c->voice | SD_VADDR_SSA, first * 16);
            v->loop = loop < 0 ? (first + loop) * 16 : 0;  // what comes later, it finds by itself
            v->left = c->left << 8;
            v->right = c->right << 8;
            v->ticks = 0;
            setVolume(c->voice, v);
            start[core] |= bit;
            stop[core] &= ~bit;
            started++;
        } else if (c->what == CHANGE) {
            const int ticks = (c->place * 1000 / FRAMES * 1000 + TICK / 2) / TICK;
            v->leftEnd = c->left;
            v->rightEnd = c->right;
            v->ticks = ticks < 1 ? 1 : ticks;
            v->leftStep = ((c->left << 8) - v->left) / v->ticks;
            v->rightStep = ((c->right << 8) - v->right) / v->ticks;
        } else {
            v->left = v->right = v->ticks = 0;
            v->loop = 0;
            setVolume(c->voice, v);
            stop[core] |= bit;
            start[core] &= ~bit;
        }
        if (c->what != STOP && c->pitch != v->pitch) sceSdSetParam(c->voice | SD_VPARAM_PITCH, v->pitch = c->pitch);
        done++;
    }
    for (i = 0; i < 2; i++) {
        if (stop[i] != 0) sceSdSetSwitch(i | SD_SWITCH_KOFF, stop[i]);
        if (start[i] != 0) sceSdSetSwitch(i | SD_SWITCH_KON, start[i]);
    }
}

static void play(void *nothing) {
    u32 ticks = 0;
    for (;;) {
        if (++ticks % 128 == 0) joinHalves();
        tick();
        DelayThread(TICK);
    }
}

// The client has come as far as this frame of the song. What is before it has to be done later.
static void hearNews(u32 frame) {
    const u32 moment = now();
    const int isNew = !isRunning || (s32)(moment - lastNews) > FRAMES / 4;  // at first, and after a pause
    int early = (s32)(frame + offset - moment);
    if (isNew || early < 0) {
        if (!isNew) tooLate++;
        offset = moment + LATER - frame;
        isRunning = 1;
        newsCount = hurry = 0;
        early = LATER;
    }
    if (newsCount == 0 || early < leastEarly) leastEarly = early;
    lastNews = moment;
    answer[3] = early;
    offset -= hurry;
    if (++newsCount < NEWS) return;
    newsCount = 0;
    hurry = leastEarly > MOST + FRAMES / 20 ? 3 : 0;  // one hundredth faster, which isn't heard
    if (leastEarly < LEAST) offset += LEAST - leastEarly;
}

static void *serve(int function, void *data, int size) {
    if (function == COMMANDS) {
        const struct Command *const from = data;
        const int count = size / sizeof *from;
        int i;
        answer[0] = 0;
        for (i = 0; i < count; i++) {
            if (from[i].what == NOW) {
                hearNews(from[i].when);
                continue;
            }
            while (written - done == ROOM) DelayThread(TICK);  // far more than it ever sends ahead
            ring[written % ROOM] = from[i];
            written++;
        }
        answer[1] = tooLate;
        answer[2] = started;
    } else if (function == UPLOAD) {
        const u32 *const head = data;  // where to, in the chip's memory, and how many bytes
        answer[0] = sceSdVoiceTrans(0, SD_TRANS_WRITE | SD_TRANS_MODE_DMA, (u8 *)data + 64, (u32 *)head[0], head[1]);
        sceSdVoiceTransStatus(0, 1);
    }
    return answer;
}

static void listen(void *nothing) {
    static SifRpcDataQueue_t queue;
    static SifRpcServerData_t server;
    sceSifInitRpc(0);
    sceSifSetRpcQueue(&queue, GetThreadId());
    sceSifRegisterRpc(&server, SERVICE, serve, received, 0, 0, &queue);
    sceSifRpcLoop(&queue);
}

static int begin(void (*run)(void *), int priority) {
    iop_thread_t thread;
    int id;
    memset(&thread, 0, sizeof thread);
    thread.attr = TH_C;
    thread.thread = run;
    thread.stacksize = 4096;
    thread.priority = priority;
    id = CreateThread(&thread);
    return id <= 0 ? -1 : StartThread(id, 0);
}

int _start(int argc, char **argv) {
    setUp();
    return begin(play, 20) < 0 || begin(listen, 36) < 0 ? MODULE_NO_RESIDENT_END : MODULE_RESIDENT_END;
}
