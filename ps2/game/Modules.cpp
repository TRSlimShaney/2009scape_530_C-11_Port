#include "Modules.h"

#define NEWLIB_PORT_AWARE  // the kit wants to be told that fileXio's functions are meant

#include <cstdio>

#include <iopcontrol.h>
#include <iopheap.h>
#include <kernel.h>
#include <loadfile.h>
#include <ps2_audio_driver.h>
#include <ps2_dev9_driver.h>
#include <ps2_fileXio_driver.h>
#include <ps2_hdd_driver.h>
#include <ps2_joystick_driver.h>
#include <ps2_usb_driver.h>
#include <fileXio_rpc.h>
#include <sbv_patches.h>
#include <sifrpc.h>

namespace modules {

namespace {

void tell(const char* what, int result) { std::printf("modules: %s: %d\n", what, result); }

} // namespace

void startAnew() {
    SifInitRpc(0);
    while (!SifIopReset("", 0)) {}
    while (!SifIopSync()) {}
    SifInitRpc(0);
    SifInitIopHeap();
    SifLoadFileInit();
    sbv_patch_enable_lmb();
    sbv_patch_disable_prefix_check();
}

void loadDrives() {
    tell("fileXio", init_fileXio_driver());
    fileXioSetRWBufferSize(64 * 1024);
    tell("USB", init_usb_driver(true));
    tell("expansion bay", init_dev9_driver());
    tell("hard drive", init_hdd_driver(false, false));
}

void loadDevices() {
    tell("controllers", init_joystick_driver(true));
    tell("sound", init_audio_driver());
}

} // namespace modules
