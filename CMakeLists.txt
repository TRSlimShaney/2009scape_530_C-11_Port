cmake_minimum_required(VERSION 3.10)
project(rt4 CXX C)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(RT4_CHECKED "Bounds/null checks on JArray and Ref (Java exceptions instead of UB)" ON)
option(RT4_WERROR "Treat warnings as errors" OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  # Java int arithmetic wraps; make the compiler agree (PORTING_PLAN.md 4.1).
  add_compile_options(-fwrapv -fno-strict-aliasing -Wall -Wextra -Wno-unused-parameter)
  if(RT4_WERROR)
    add_compile_options(-Werror)
  endif()
elseif(MSVC)
  add_compile_options(/W3 /utf-8)
endif()

# ---- Java runtime shim -------------------------------------------------------
add_library(rt4_jvm STATIC src/jvm/jvm.cpp)
target_include_directories(rt4_jvm PUBLIC src)
if(RT4_CHECKED)
  target_compile_definitions(rt4_jvm PUBLIC RT4_CHECKED=1)
endif()
find_package(Threads REQUIRED)
target_link_libraries(rt4_jvm PUBLIC Threads::Threads)

# ---- tests -------------------------------------------------------------------
enable_testing()
add_executable(test_jvm_shim tests/unit/test_jvm_shim.cpp)
target_link_libraries(test_jvm_shim PRIVATE rt4_jvm)
add_test(NAME jvm_shim COMMAND test_jvm_shim ${CMAKE_SOURCE_DIR}/tests/golden/jvm_shim.txt)
