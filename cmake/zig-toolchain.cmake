# Toolchain: clang shipped by the `ziglang` PyPI package in .venv.
# Usage: cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/zig-toolchain.cmake -B build
get_filename_component(_RT4_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(_ZIG_WRAP "${_RT4_ROOT}/tools/zig")
if(CMAKE_HOST_WIN32)
  set(_EXT ".cmd")
else()
  set(_EXT ".sh")
endif()
set(CMAKE_C_COMPILER   "${_ZIG_WRAP}/zig-cc${_EXT}")
set(CMAKE_CXX_COMPILER "${_ZIG_WRAP}/zig-c++${_EXT}")
set(CMAKE_AR           "${_ZIG_WRAP}/zig-ar${_EXT}" CACHE FILEPATH "" FORCE)
set(CMAKE_RANLIB       "${_ZIG_WRAP}/zig-ranlib${_EXT}" CACHE FILEPATH "" FORCE)
set(CMAKE_RC_COMPILER  "${_ZIG_WRAP}/zig-rc${_EXT}" CACHE FILEPATH "" FORCE)
# Default zig target on Windows is x86_64-windows-gnu (MinGW ABI, bundled libc++).
