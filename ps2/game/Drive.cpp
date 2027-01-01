#include "Drive.h"

#define NEWLIB_PORT_AWARE  // the kit wants to be told that fileXio's functions are meant

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <vector>

#include <fileXio_rpc.h>
#include <hdd-ioctl.h>
#include <io_common.h>
#include <delaythread.h>
#include <kernel.h>
#include <ps2_hdd_driver.h>

#include "cache/FileOnDisk.h"
#include "core/Errors.h"
#include "core/Files.h"
#include "core/MonotonicClock.h"
#include "Ticks.h"

namespace drive {

namespace {

std::string s_folder;
const char* const WANTED = "cache/runescape/main_file_cache.dat2";

// On which drive a file is, or "" if it can't be there: the client also looks in places that only computers have.
std::string whole(const std::string& path) {
    const size_t colon = path.find(':');
    if (colon == std::string::npos) return path.empty() || path[0] == '/' ? std::string() : s_folder + path;
    return colon < 2 ? std::string() : path;
}

bool stat(const std::string& path, iox_stat_t& to) {
    std::string name = whole(path);
    if (name.empty()) return false;
    while (name.size() > 1 && name.back() == '/' && name[name.size() - 2] != ':') name.pop_back();
    return fileXioGetStat(name.c_str(), &to) >= 0;
}

bool isThere(const std::string& folder) {
    const int file = fileXioOpen((folder + WANTED).c_str(), FIO_O_RDONLY);
    if (file < 0) return false;
    fileXioClose(file);
    return true;
}

void wait(int milliseconds) { DelayThread(milliseconds * 1000); }

} // namespace

void useFolder(const std::string& folder) { s_folder = folder; }

std::string findGame(const char* program, void (*tell)(const char*)) {
    std::vector<std::string> places;
    const std::string started = program != nullptr ? program : "";
    const size_t end = started.find_last_of("/\\:");
    // From the hard drive it is "hdd0:<partition>:pfs:/folder/program.elf".
    const size_t partition = started.compare(0, 5, "hdd0:") == 0 ? started.find(":pfs:") : std::string::npos;
    std::vector<std::string> partitions = {"hdd0:+RT4", "hdd0:__common"};
    if (partition != std::string::npos) {
        partitions.insert(partitions.begin(), started.substr(0, partition));
        const std::string inside = started.substr(partition + 5);
        places.push_back("pfs0:" + inside.substr(0, inside.find_last_of('/') + 1));
    } else if (end != std::string::npos && started.compare(0, 5, "cdrom") != 0) {
        places.push_back(started.substr(0, end + 1));
    }
    for (int tries = 0; tries < 20; tries++) {
        if (tries > 0) wait(500);
        if (partition == std::string::npos && !places.empty()) {
            tell(places[0].c_str());
            if (isThere(places[0])) return places[0];
        }
        for (const char* const place : {"mass:/rt4/", "mass:/", "host:rt4/", "host:"}) {
            tell(place);
            if (isThere(place)) return place;
        }
        if (tries > 0) continue;  // the hard drive is there at once, or never
        for (const std::string& each : partitions) {
            tell(each.c_str());
            if (fileXioMount("pfs0:", each.c_str(), FIO_MT_RDWR) < 0) continue;
            if (!places.empty() && partition != std::string::npos && isThere(places[0])) return places[0];
            for (const char* const place : {"pfs0:/rt4/", "pfs0:/"}) if (isThere(place)) return place;
            fileXioUmount("pfs0:");
        }
    }
    return std::string();
}

} // namespace drive

namespace rt4 {

namespace files {

std::FILE* open(const std::string& path, const char* mode) {
    const std::string name = drive::whole(path);
    return name.empty() ? nullptr : std::fopen(name.c_str(), mode);
}
bool seek(std::FILE* file, int64_t position) { return std::fseek(file, (long)position, SEEK_SET) == 0; }
int64_t length(std::FILE* file) {
    const long before = std::ftell(file);
    if (before < 0 || std::fseek(file, 0, SEEK_END) != 0) return -1;
    const long end = std::ftell(file);
    std::fseek(file, before, SEEK_SET);
    return end;
}
int64_t length(const std::string& path) {
    iox_stat_t status;
    return drive::stat(path, status) ? (int64_t)((uint64_t)status.hisize << 32 | status.size) : -1;
}
bool isFolder(const std::string& path) {
    if (path == drive::s_folder) return true;
    iox_stat_t status;
    return drive::stat(path, status) && FIO_S_ISDIR(status.mode);
}
bool makeFolder(const std::string& path) {
    const std::string name = drive::whole(path);
    return !name.empty() && fileXioMkdir(name.c_str(), 0777) >= 0;
}
bool remove(const std::string& path) {
    const std::string name = drive::whole(path);
    return !name.empty() && (fileXioRemove(name.c_str()) >= 0 || fileXioRmdir(name.c_str()) >= 0);
}
bool rename(const std::string& from, const std::string& to) { return fileXioRename(drive::whole(from).c_str(), drive::whole(to).c_str()) >= 0; }

} // namespace files

// Without the C library in between, which would read 1024 bytes at a time. The client has more than thirty files, and the console's
// file systems can't have that many open. So only those used last are, and another is opened again when it is wanted. file_ is the
// number of it plus 1, or AWAY; position_ is where the drive's own place is; and writing_ whether it may be written.
namespace {

enum { MOST_OPEN = 5 };
std::FILE* const AWAY = reinterpret_cast<std::FILE*>((intptr_t)-1);
std::vector<FileOnDisk*> s_open;  // the one used last at the end

// The list is for all threads, and no file may be closed for another while it is read.
class DriveLock {
public:
    DriveLock() {
        if (s_owner == GetThreadId()) {
            s_depth++;
            return;
        }
        WaitSema(number());
        s_owner = GetThreadId();
    }
    ~DriveLock() {
        if (s_depth > 0) {
            s_depth--;
            return;
        }
        s_owner = 0;
        SignalSema(number());
    }
    DriveLock(const DriveLock&) = delete;
    DriveLock& operator=(const DriveLock&) = delete;

private:
    static int make() {
        ee_sema_t wanted = {};
        wanted.init_count = wanted.max_count = 1;
        return CreateSema(&wanted);
    }
    static int number() {
        static const int made = make();
        return made;
    }
    static volatile int s_owner;  // it may take the lock again
    static int s_depth;
};
volatile int DriveLock::s_owner = 0;
int DriveLock::s_depth = 0;

#ifdef PROFILE
// As from a USB stick, if slow.txt in the game's folder has microseconds for each read and KB a second. It tells of all reads then.
void slowDown(const std::string& path, int64_t position, int length, int64_t before) {
    static int latency = -1, speed = 0;
    if (latency < 0) {
        latency = 0;
        if (std::FILE* const file = std::fopen((drive::s_folder + "slow.txt").c_str(), "r")) {
            if (std::fscanf(file, "%d %d", &latency, &speed) != 2) latency = speed = 0;
            std::fclose(file);
        }
    }
    if (speed == 0) return;  // 1: only tells
    if (speed > 1) DelayThread(latency + (int)((int64_t)length * 1000000 / 1024 / speed));
    const int time = (int)((MonotonicClock::nanoseconds() - before) / 1000);
    std::printf("READ %s %s %d %d %d\n", ticks::isGameThread() ? "game" : "other", path.c_str() + path.find_last_of("/:") + 1, (int)position, length, time);
}
#endif

// Large files on a USB stick, by Straight.c: what they had when they were opened. They stay open, as it takes a while to find out
// where they are.
struct Straight {
    const FileOnDisk* file;
    int number;
    int64_t length;
};
std::vector<Straight> s_straight;
const int64_t WORTH_IT = 1 << 20;  // bytes

std::vector<Straight>::iterator straightOf(const FileOnDisk* file) {
    return std::find_if(s_straight.begin(), s_straight.end(), [file](const Straight& each) { return each.file == file; });
}

void closeStraight(const FileOnDisk* file) {
    const auto found = straightOf(file);
    if (found == s_straight.end()) return;
    fileXioClose(found->number);
    s_straight.erase(found);
}

int numberOf(const std::FILE* file) { return (int)reinterpret_cast<intptr_t>(file) - 1; }
std::FILE* fileOf(int number) { return reinterpret_cast<std::FILE*>((intptr_t)number + 1); }

} // namespace

FileOnDisk::FileOnDisk(const std::string& path, Mode mode, int64_t maxLength) : path_(drive::whole(path)), file_(nullptr), maxLength_(maxLength), length_(0), position_(-1), writing_(mode == READ_WRITE) {
    if (path_.empty()) throw IoError(path);
    if (writing_ && files::length(path) < 0) {
        const int made = fileXioOpen(path_.c_str(), FIO_O_RDWR | FIO_O_CREAT, 0666);
        if (made < 0) throw IoError(path_);
        fileXioClose(made);
    }
    const DriveLock lock;
    file_ = AWAY;
    iox_stat_t status;
    if (path_.compare(0, 4, "mass") == 0 && drive::stat(path_, status) && status.size >= WORTH_IT && status.size < maxLength) {
        const int number = fileXioOpen(("straight:" + path_).c_str(), FIO_O_RDONLY);
        if (number >= 0) {
            length_ = status.size;
            s_straight.push_back({this, number, length_});
            return;
        }
        std::printf("%s isn't read straight: %d\n", path_.c_str(), number);
    }
    try {
        moveTo(0, false);
    } catch (const IoError&) {
        close();  // nobody else would
        throw;
    }
    length_ = fileXioLseek(numberOf(file_), 0, FIO_SEEK_END);  // no file here has 2 GB, and not every drive takes more
    position_ = -1;
    if (length_ >= 0 && length_ < maxLength) return;
    close();
    if (length_ < 0) throw IoError(path_);
    const int made = fileXioOpen(path_.c_str(), FIO_O_RDWR | FIO_O_CREAT | FIO_O_TRUNC, 0666);
    if (made < 0) throw IoError(path_);
    fileXioClose(made);
    file_ = AWAY;
    length_ = 0;
}

FileOnDisk::~FileOnDisk() { close(); }

void FileOnDisk::close() {
    const DriveLock lock;
    closeStraight(this);
    if (file_ != nullptr && file_ != AWAY) {
        fileXioClose(numberOf(file_));
        s_open.erase(std::find(s_open.begin(), s_open.end(), this));
    }
    file_ = nullptr;
}

void FileOnDisk::moveTo(int64_t position, bool) {
    if (file_ == nullptr) throw IoError(path_ + " is closed");
    if (file_ == AWAY) {
        if (s_open.size() >= MOST_OPEN) {
            FileOnDisk* const oldest = s_open.front();
            s_open.erase(s_open.begin());
            fileXioClose(numberOf(oldest->file_));
            oldest->file_ = AWAY;
        }
        const int number = fileXioOpen(path_.c_str(), writing_ ? FIO_O_RDWR : FIO_O_RDONLY);
        if (number < 0) throw IoError(path_ + " (" + std::to_string(number) + ")");
        file_ = fileOf(number);
        position_ = -1;
        s_open.push_back(this);
    } else if (s_open.back() != this) {
        s_open.erase(std::find(s_open.begin(), s_open.end(), this));
        s_open.push_back(this);
    }
    if (position_ == position) return;
    position_ = -1;
    if (fileXioLseek(numberOf(file_), (int)position, FIO_SEEK_SET) != position) throw IoError(path_);
    position_ = position;
}

int FileOnDisk::read(int64_t position, void* to, int length) {
    length = (int)std::max<int64_t>(0, std::min<int64_t>(length, length_ - position));
    if (length == 0) return 0;
    const DriveLock lock;
#ifdef PROFILE
    const int64_t before = MonotonicClock::nanoseconds();
#endif
    if (file_ == nullptr) throw IoError(path_ + " is closed");
    const auto straight = straightOf(this);
    const bool isStraight = straight != s_straight.end() && position + length <= straight->length;
    if (!isStraight) moveTo(position, false);
    else if (fileXioLseek(straight->number, (int)position, FIO_SEEK_SET) != position) throw IoError(path_);
    const int count = fileXioRead(isStraight ? straight->number : numberOf(file_), to, length);
#ifdef PROFILE
    slowDown(path_, position, length, before);
#endif
    if (!isStraight) position_ = count < 0 ? -1 : position + count;
    if (count < 0) throw IoError(path_);
    return count;
}

void FileOnDisk::readFully(int64_t position, void* to, int length) {
    if (read(position, to, length) < length) throw EndOfFile();
}

void FileOnDisk::write(int64_t position, const void* from, int length) {
    if (position + length > maxLength_) throw IoError(path_ + " would be too long");
    const DriveLock lock;
    const auto straight = straightOf(this);
    if (straight != s_straight.end() && position < straight->length) closeStraight(this);  // it may be some time before that is on the stick
    moveTo(position, true);
    const int count = fileXioWrite(numberOf(file_), from, length);
    position_ = count < 0 ? -1 : position + count;
    if (count < length) throw IoError(path_);
    length_ = std::max(length_, position + length);
}

} // namespace rt4
