// A module for the console's second processor: reads a large file from a USB stick straight from the sectors where it is, as the
// device "straight:", for example "straight:mass:/rt4/cache/runescape/console_media.dat".
//
// To get to a place in a file, the file system of a stick (FAT32) goes through all of the file's clusters before it. With clusters
// of 4 KB, as Windows makes them on small sticks, that are 100000 in a file of 400 MB, and took a tenth of a second and more for
// each read. Here it is done once, when the file is opened. Only for reading, and only what was in the file then.
#include <bdm.h>
#include <errno.h>
#include <intrman.h>
#include <iomanX.h>
#include <irx.h>
#include <loadcore.h>
#include <sysclib.h>
#include <sysmem.h>
#include <types.h>
#include <usbhdfsd-common.h>

IRX_ID("straight", 1, 1);

enum { SECTOR = 512, FILES = 8, MOST_PARTS = 512, AHEAD = 32, AT_ONCE = 128 };

struct File {
    struct block_device *device;
    u32 length, at;
    u32 lastEnd;  // of the last read: what goes on from there is read ahead
    int count;
    bd_fragment_t *parts;  // in the order of the file; null if this is free
};
static struct File files[FILES];

// What was read last. A read seldom begins or ends where a sector does.
static u8 kept[AHEAD * SECTOR] __attribute__((aligned(64)));
static struct block_device *keptDevice = 0;
static u32 keptSector = 0, keptCount = 0;

static void *take(int bytes) {
    int state;
    void *memory;
    CpuSuspendIntr(&state);
    memory = AllocSysMemory(ALLOC_FIRST, bytes, 0);
    CpuResumeIntr(state);
    return memory;
}

static void giveBack(void *memory) {
    int state;
    CpuSuspendIntr(&state);
    FreeSysMemory(memory);
    CpuResumeIntr(state);
}

// Where a sector of the file is, and how many follow it in one piece. 0 if it has no such sector.
static u32 find(const struct File *file, u32 sector, u32 *follow) {
    int i;
    for (i = 0; i < file->count; i++) {
        const u32 count = file->parts[i].count;
        if (sector < count) {
            *follow = count - sector;
            return (u32)file->parts[i].sector + sector;
        }
        sector -= count;
    }
    return 0;
}

static int fill(struct block_device *device, u32 sector, u32 count) {
    keptDevice = 0;
    if (device->read(device, sector, kept, count) != (int)count) return -1;
    keptDevice = device;
    keptSector = sector;
    keptCount = count;
    return 0;
}

static int openFile(iomanX_iop_file_t *f, const char *name, int flags, int mode) {
    static u8 first[SECTOR];
    struct block_device *devices[10];
    struct File *file = 0;
    u32 all = 0;
    int i, number, count, got;
    (void)mode;
    if ((flags & 3) != FIO_O_RDONLY) return -EACCES;
    for (i = 0; i < FILES && file == 0; i++) if (files[i].parts == 0) file = &files[i];
    if (file == 0) return -EMFILE;
    number = iomanX_open(name, FIO_O_RDONLY);
    if (number < 0) return number;
    memset(file, 0, sizeof *file);
    got = iomanX_read(number, first, SECTOR);
    file->parts = take(MOST_PARTS * sizeof(bd_fragment_t));
    count = file->parts == 0 || got != SECTOR ? -1 : iomanX_ioctl2(number, USBMASS_IOCTL_GET_FRAGLIST, 0, 0, file->parts, MOST_PARTS * sizeof(bd_fragment_t));
    if (count > 0 && count <= MOST_PARTS) {
        bd_fragment_t *const parts = take(count * sizeof(bd_fragment_t));
        if (parts != 0) {
            memcpy(parts, file->parts, count * sizeof(bd_fragment_t));
            giveBack(file->parts);
            file->parts = parts;
        }
        file->length = iomanX_lseek(number, 0, FIO_SEEK_END);
        for (i = 0; i < count; i++) all += file->parts[i].count;
        // The places are those of a partition or of the whole device: it is the one where the file really begins there.
        memset(devices, 0, sizeof devices);
        bdm_get_bd(devices, 10);
        for (i = 0; i < 10 && file->device == 0; i++) {
            if (devices[i] == 0 || devices[i]->sectorSize != SECTOR || (u64)file->parts[0].sector >= devices[i]->sectorCount) continue;
            if (fill(devices[i], (u32)file->parts[0].sector, 1) == 0 && memcmp(kept, first, SECTOR) == 0) file->device = devices[i];
        }
    }
    iomanX_close(number);
    if (file->device == 0 || all < (file->length + SECTOR - 1) / SECTOR) {
        if (file->parts != 0) giveBack(file->parts);
        file->parts = 0;
        return -EIO;
    }
    file->count = count;
    f->privdata = file;
    return 0;
}

static int closeFile(iomanX_iop_file_t *f) {
    struct File *const file = f->privdata;
    giveBack(file->parts);
    file->parts = 0;
    return 0;
}

static int seekFile(iomanX_iop_file_t *f, int offset, int from) {
    struct File *const file = f->privdata;
    if (from == FIO_SEEK_CUR) offset += file->at;
    else if (from == FIO_SEEK_END) offset += file->length;
    if (offset < 0 || (u32)offset > file->length) return -EINVAL;
    file->at = offset;
    return offset;
}

static int readFile(iomanX_iop_file_t *f, void *memory, int size) {
    struct File *const file = f->privdata;
    u8 *to = memory;
    int left;
    const int goesOn = file->at == file->lastEnd;
    if (size < 0) return -EINVAL;
    if ((u32)size > file->length - file->at) size = file->length - file->at;
    for (left = size; left > 0;) {
        const u32 skip = file->at % SECTOR;
        u32 follow, bytes;
        const u32 sector = find(file, file->at / SECTOR, &follow);
        if (sector == 0) return -EIO;
        if (skip == 0 && left > AHEAD * SECTOR && ((u32)to & 3) == 0) {
            u32 count = left / SECTOR;
            if (count > follow) count = follow;
            if (count > AT_ONCE) count = AT_ONCE;
            if (file->device->read(file->device, sector, to, count) != (int)count) return -EIO;
            bytes = count * SECTOR;
        } else {
            if (keptDevice != file->device || sector < keptSector || sector >= keptSector + keptCount) {
                u32 count = goesOn ? AHEAD : (skip + left + SECTOR - 1) / SECTOR;
                if (count > follow) count = follow;
                if (count > AHEAD) count = AHEAD;
                if (fill(file->device, sector, count) < 0) return -EIO;
            }
            bytes = (keptSector + keptCount - sector) * SECTOR - skip;
            if (bytes > (u32)left) bytes = left;
            memcpy(to, kept + (sector - keptSector) * SECTOR + skip, bytes);
        }
        to += bytes;
        left -= bytes;
        file->at += bytes;
    }
    file->lastEnd = file->at;
    return size;
}

static int nothing(void) { return 0; }
static int cannot(void) { return -EIO; }

static iomanX_iop_device_ops_t operations;
static iomanX_iop_device_t device = {"straight", IOP_DT_FS | IOP_DT_FSEXT, 1, "straight", &operations};

int _start(int argc, char *argv[]) {
    int i;
    void **const all = (void **)&operations;
    (void)argc;
    (void)argv;
    for (i = 0; i < (int)(sizeof operations / sizeof *all); i++) all[i] = (void *)cannot;
    operations.init = operations.deinit = (void *)nothing;
    operations.open = openFile;
    operations.close = closeFile;
    operations.lseek = seekFile;
    operations.read = readFile;
    return AddDrv(&device) < 0 ? MODULE_NO_RESIDENT_END : MODULE_RESIDENT_END;
}
