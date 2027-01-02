#include "Modules.h"

#define NEWLIB_PORT_AWARE  // the kit wants to be told that fileXio's functions are meant

#include <cstdio>

#include <hdd-ioctl.h>
#include <iopcontrol.h>
#include <iopheap.h>
#include <kernel.h>
#include <loadfile.h>
#include <ps2_audio_driver.h>
#include <ps2_dev9_driver.h>
#include <ps2_fileXio_driver.h>
#include <ps2_joystick_driver.h>
#include <ps2_usb_driver.h>
#include <fileXio_rpc.h>
#include <sbv_patches.h>
#include <sifrpc.h>

extern "C" {
extern unsigned char ps2atad_irx[], ps2hdd_irx[], ps2fs_irx[];
extern unsigned char straight_irx[], straight_irx_end[], chip_irx[], chip_irx_end[];  // iop.sh
extern unsigned int size_ps2atad_irx, size_ps2hdd_irx, size_ps2fs_irx;
}

namespace modules {

namespace {

void tell(const char* what, int result) { std::printf("modules: %s: %d\n", what, result); }

template <unsigned LENGTH>
int load(void* module, unsigned size, const char (&options)[LENGTH]) {
    int result = 0;
    const int id = SifExecModuleBuffer(module, size, LENGTH, options, &result);
    return id < 0 || result == 1 ? -1 : 0;  // 1: it didn't stay
}

// As the kit's init_hdd_driver, whose file system has only four open files. Each option ends with a 0.
int loadHardDrive() {
    if (load(ps2atad_irx, size_ps2atad_irx, "") < 0) return -1;
    if (load(ps2hdd_irx, size_ps2hdd_irx, "-o\0" "4\0" "-n\0" "20") < 0) return -2;
    const int status = fileXioDevctl("hdd0:", HDIOC_STATUS, nullptr, 0, nullptr, 0);
    if (status != 0) return -10 - status;  // there is none, or not with a console's partitions
    return load(ps2fs_irx, size_ps2fs_irx, "-m\0" "2\0" "-o\0" "12\0" "-n\0" "40") < 0 ? -3 : 0;
}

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
    tell("straight", load(straight_irx, (unsigned)(straight_irx_end - straight_irx), ""));
    tell("expansion bay", init_dev9_driver());
    tell("hard drive", loadHardDrive());
}

void loadDevices() {
    tell("controllers", init_joystick_driver(true));
    tell("sound", init_audio_driver());
    tell("sound chip", load(chip_irx, (unsigned)(chip_irx_end - chip_irx), ""));
}

} // namespace modules
