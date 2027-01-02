#include "core/Workspace.h"

#include <new>
#include <thread>

namespace rt4 {

void* Workspace::place_ = nullptr;
size_t Workspace::size_ = 0;
bool Workspace::isTaken_ = false;

namespace {
std::thread::id s_thread;
}

void Workspace::reserve(size_t size) {
    if (place_ != nullptr) return;
    place_ = ::operator new(size, std::nothrow);
    size_ = place_ == nullptr ? 0 : size;
    s_thread = std::this_thread::get_id();
}

void* Workspace::takeLarge(size_t size) {
    if (isTaken_ || size > size_ || std::this_thread::get_id() != s_thread) return nullptr;
    isTaken_ = true;
    return place_;
}

} // namespace rt4
