cmake_minimum_required(VERSION 3.10)
project(rt4 CXX C)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(RT4_CHECKED "Bounds/null checks on Array and Ref (an Error instead of undefined behaviour), for testing" OFF)
option(RT4_FIND_OVERFLOWS "Report whole numbers that overflow, and fail the tests it happens in" OFF)
option(RT4_HARDENED "Have the library's containers and plain arrays check their indexes, too" OFF)
option(RT4_WERROR "Treat warnings as errors" OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  add_compile_options(-fno-strict-aliasing -ffp-contract=off -Wall -Wextra -Wno-unused-parameter)
  if(RT4_WERROR)
    add_compile_options(-Werror)
  endif()
elseif(MSVC)
  add_compile_options(/W3 /utf-8)
endif()

# ---- third party ----------------------------------------------------------------
add_library(rt4_zlib STATIC
  third_party/zlib/adler32.c third_party/zlib/crc32.c third_party/zlib/inffast.c
  third_party/zlib/inflate.c third_party/zlib/inftrees.c third_party/zlib/zutil.c)
target_include_directories(rt4_zlib PUBLIC third_party/zlib)
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(rt4_zlib PRIVATE -w)
endif()

file(GLOB RT4_ZSTD_SOURCES third_party/zstd/common/*.c third_party/zstd/compress/*.c third_party/zstd/decompress/*.c)
add_library(rt4_zstd STATIC ${RT4_ZSTD_SOURCES})
target_include_directories(rt4_zstd PUBLIC third_party/zstd)
target_compile_definitions(rt4_zstd PRIVATE ZSTD_DISABLE_ASM)
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(rt4_zstd PRIVATE -w)
endif()

# ---- what everything else is made with ----------------------------------------------
file(GLOB RT4_CORE_SOURCES CONFIGURE_DEPENDS src/core/*.cpp)
add_library(rt4_core STATIC ${RT4_CORE_SOURCES})
target_include_directories(rt4_core PUBLIC src)
if(RT4_FIND_OVERFLOWS)
  # core/OverflowReports.cpp writes them down
  target_compile_definitions(rt4_core PUBLIC RT4_FIND_OVERFLOWS=1)
  target_compile_options(rt4_core PUBLIC -fno-rtlib-defaultlib -fsanitize=signed-integer-overflow,shift-exponent,float-cast-overflow
                         -fsanitize-recover=signed-integer-overflow,shift-exponent,float-cast-overflow)
endif()
if(RT4_HARDENED)
  target_compile_options(rt4_core PUBLIC -include ${CMAKE_SOURCE_DIR}/tests/support/Hardened.h
                         -fsanitize=array-bounds -fsanitize-trap=array-bounds)  # stops the program, as the containers do
endif()
if(RT4_CHECKED)
  target_compile_definitions(rt4_core PUBLIC RT4_CHECKED=1)
endif()
find_package(Threads REQUIRED)
target_link_libraries(rt4_core PUBLIC Threads::Threads)
if(WIN32)
  target_link_libraries(rt4_core PUBLIC dbghelp)
endif()

# ---- SDL2 + platform layer -----------------------------
if(WIN32)
  # tools/fetch-sdl2.sh unpacks the official MinGW development release here
  set(RT4_SDL2 ${CMAKE_SOURCE_DIR}/third_party/SDL2)
  if(NOT EXISTS ${RT4_SDL2}/include/SDL2/SDL.h)
    message(FATAL_ERROR "SDL2 missing: run `sh tools/fetch-sdl2.sh`")
  endif()
  add_library(SDL2::SDL2 SHARED IMPORTED)
  set_target_properties(SDL2::SDL2 PROPERTIES
    IMPORTED_LOCATION ${RT4_SDL2}/bin/SDL2.dll
    IMPORTED_IMPLIB ${RT4_SDL2}/lib/libSDL2.dll.a
    INTERFACE_INCLUDE_DIRECTORIES ${RT4_SDL2}/include/SDL2)
  file(COPY ${RT4_SDL2}/bin/SDL2.dll DESTINATION ${CMAKE_BINARY_DIR})
else()
  find_package(SDL2 REQUIRED)
  if(NOT TARGET SDL2::SDL2)
    add_library(SDL2::SDL2 INTERFACE IMPORTED)
    set_target_properties(SDL2::SDL2 PROPERTIES INTERFACE_INCLUDE_DIRECTORIES "${SDL2_INCLUDE_DIRS}" INTERFACE_LINK_LIBRARIES "${SDL2_LIBRARIES}")
  endif()
endif()

# SMAA.hlsl goes into the program as bytes (a string literal would be too long for some compilers)
file(READ third_party/smaa/SMAA.hlsl RT4_SMAA_HEX HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," RT4_SMAA_HEX "${RT4_SMAA_HEX}")
file(WRITE ${CMAKE_BINARY_DIR}/smaa/smaa_source.h.new "static const unsigned char kSmaaSource[] = {${RT4_SMAA_HEX}0};\n")
configure_file(${CMAKE_BINARY_DIR}/smaa/smaa_source.h.new ${CMAKE_BINARY_DIR}/smaa/smaa_source.h COPYONLY)

file(GLOB RT4_PLATFORM_SOURCES CONFIGURE_DEPENDS src/platform/*.cpp)
add_library(rt4_platform STATIC ${RT4_PLATFORM_SOURCES})
target_include_directories(rt4_platform PRIVATE third_party/stb third_party/smaa ${CMAKE_BINARY_DIR}/smaa)
target_link_libraries(rt4_platform PUBLIC rt4_core PRIVATE SDL2::SDL2 rt4_zlib rt4_zstd)
target_compile_definitions(rt4_platform PRIVATE SDL_MAIN_HANDLED)
if(WIN32)
  target_link_libraries(rt4_platform PRIVATE ws2_32 shell32 gdi32 winmm)
endif()

# ---- tests -------------------------------------------------------------------
enable_testing()

add_executable(test_arithmetic tests/unit/test_arithmetic.cpp)
target_link_libraries(test_arithmetic PRIVATE rt4_core)
add_test(NAME arithmetic COMMAND test_arithmetic ${CMAKE_SOURCE_DIR}/tests/golden/jvm_shim.txt)

# ---- the game ----
set(RT4_SOURCES)
foreach(folder cache config audio graphics graphics/ops world net ui script gamepad client)
  file(GLOB files CONFIGURE_DEPENDS src/${folder}/*.cpp)
  list(APPEND RT4_SOURCES ${files})
endforeach()
add_library(rt4_game STATIC ${RT4_SOURCES})
target_link_libraries(rt4_game PUBLIC rt4_platform PRIVATE rt4_zlib rt4_zstd)
target_include_directories(rt4_game PRIVATE ${CMAKE_SOURCE_DIR})  # ps2/SceneFile.h
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(rt4_game PRIVATE -Werror=unsequenced)
endif()

option(RT4_FUNC_COVERAGE "Record the game functions each test runs (tests/support/FuncCoverage.cpp, tools/func-coverage.py)" OFF)
if(RT4_FUNC_COVERAGE)
  add_library(rt4_funccov STATIC tests/support/FuncCoverage.cpp)
  target_include_directories(rt4_funccov PRIVATE src)
  if(WIN32)
    target_link_libraries(rt4_funccov PUBLIC dbghelp)
  endif()
  target_compile_options(rt4_core PRIVATE -finstrument-functions)
  target_link_libraries(rt4_core PUBLIC rt4_funccov)
  target_compile_options(rt4_game PRIVATE -finstrument-functions)
  target_link_libraries(rt4_game PUBLIC rt4_funccov)
endif()

add_executable(rt4 src/main.cpp)
if(NOT RT4_CHECKED_HEAP)  # which has a new and delete of its own
  target_sources(rt4 PRIVATE src/CountedHeap.cpp)
endif()
target_link_libraries(rt4 PRIVATE rt4_game)

# Makes the simpler models of a console ahead of the game.
add_executable(rt4-media src/media/main.cpp)
target_link_libraries(rt4-media PRIVATE rt4_game)

# The platform side of full screen and custom cursors, on SDL's dummy video driver (no real display
# changes mode).
add_executable(test_platform tests/unit/test_platform.cpp)
target_link_libraries(test_platform PRIVATE rt4_game SDL2::SDL2)
add_test(NAME platform COMMAND test_platform)

# The download queue against a server in memory.
add_executable(test_download tests/unit/test_download.cpp)
target_link_libraries(test_download PRIVATE rt4_game)
add_test(NAME download COMMAND test_download)

# Connections, new accounts and the list of worlds, the same way.
add_executable(test_network tests/unit/test_network.cpp)
target_link_libraries(test_network PRIVATE rt4_game)
add_test(NAME network COMMAND test_network)

# The heap of the PlayStation 2 client
add_executable(test_ps2_heap tests/unit/test_ps2_heap.cpp ps2/game/Heap.cpp)
target_include_directories(test_ps2_heap PRIVATE ${CMAKE_SOURCE_DIR})
add_test(NAME ps2_heap COMMAND test_ps2_heap)

add_executable(test_core tests/unit/test_core.cpp)
target_link_libraries(test_core PRIVATE rt4_game)
add_test(NAME core COMMAND test_core)

add_executable(test_streams tests/unit/test_streams.cpp)
target_link_libraries(test_streams PRIVATE rt4_game)
add_test(NAME streams COMMAND test_streams)
add_executable(test_chip tests/unit/test_chip.cpp)
target_link_libraries(test_chip PRIVATE rt4_game)
add_test(NAME chip COMMAND test_chip)

add_executable(test_textureops tests/unit/test_textureops.cpp)
target_link_libraries(test_textureops PRIVATE rt4_game)
add_test(NAME textureops COMMAND test_textureops)

# SMAA on a real GL context; skipped where there is none.
add_executable(test_smaa tests/unit/test_smaa.cpp)
target_link_libraries(test_smaa PRIVATE rt4_platform SDL2::SDL2)
target_compile_definitions(test_smaa PRIVATE SDL_MAIN_HANDLED)
add_test(NAME smaa COMMAND test_smaa)
set_tests_properties(smaa PROPERTIES SKIP_RETURN_CODE 77)

# The enlarged HUD's filter, likewise.
add_executable(test_hud tests/unit/test_hud.cpp)
target_link_libraries(test_hud PRIVATE rt4_platform SDL2::SDL2)
target_compile_definitions(test_hud PRIVATE SDL_MAIN_HANDLED)
add_test(NAME hud COMMAND test_hud)
set_tests_properties(hud PROPERTIES SKIP_RETURN_CODE 77)

# The texture detail setting's images.
add_executable(test_fsr tests/unit/test_fsr.cpp)
target_link_libraries(test_fsr PRIVATE rt4_platform SDL2::SDL2)
target_compile_definitions(test_fsr PRIVATE SDL_MAIN_HANDLED)
add_test(NAME fsr COMMAND test_fsr)

# The world map's fonts, drawn with the system's Arial (local only; golden from
# tools/java-oracle/font-golden.sh, which only holds for the machine that wrote it).
add_executable(test_mapfont tests/unit/test_mapfont.cpp)
target_link_libraries(test_mapfont PRIVATE rt4_game)
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/mapfont.txt)
  add_test(NAME mapfont COMMAND test_mapfont ${CMAKE_SOURCE_DIR}/testdata/golden/mapfont.txt)
endif()

# The tables and lists of the original, which the client no longer uses, are kept for what is expected of them.
file(GLOB RT4_NODES CONFIGURE_DEPENDS tests/unit/nodes/*.cpp)
add_executable(test_phase1 tests/unit/test_phase1.cpp ${RT4_NODES})
target_link_libraries(test_phase1 PRIVATE rt4_game)
add_test(NAME phase1 COMMAND test_phase1 ${CMAKE_SOURCE_DIR}/tests/golden/phase1.txt)

# The whole 530 cache against the Java client. Local only: needs a copy of a
# cache in testdata/cache530 and the golden file from tools/java-oracle/cache-golden.sh.
add_executable(test_cache tests/unit/test_cache.cpp)
target_link_libraries(test_cache PRIVATE rt4_game)
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/cache530.txt)
  foreach(part 0 1 2 3)
    add_test(NAME cache530-${part} COMMAND test_cache ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/cache530.txt ${part} 4)
    set_tests_properties(cache530-${part} PROPERTIES PROCESSORS 2)  # 2 GB each: not many at once
  endforeach()
endif()

# Every config type of the cache against the Java client (local only, like cache530:
# the golden file comes from tools/java-oracle/config-golden.sh).
add_executable(test_config tests/unit/test_config.cpp)
target_include_directories(test_config PRIVATE tests/unit)
target_link_libraries(test_config PRIVATE rt4_game)
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/config530.txt)
  add_test(NAME config530 COMMAND test_config ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/config530.txt)
endif()

# Models, animations, sprites, textures and fonts against the Java client (local only;
# golden from tools/java-oracle/assets-golden.sh).
add_executable(test_assets tests/unit/test_assets.cpp)
target_include_directories(test_assets PRIVATE tests/unit)
target_link_libraries(test_assets PRIVATE rt4_game)
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/assets530.txt)
  add_test(NAME assets530 COMMAND test_assets ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/assets530.txt)
endif()

# Every Vorbis and synth sound decoded to PCM against the Java client
# (local only; golden from tools/java-oracle/sound-golden.sh).
add_executable(test_sound tests/unit/test_sound.cpp)
target_link_libraries(test_sound PRIVATE rt4_game)
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/sound530.txt)
  foreach(part 0 1 2 3)
    add_test(NAME sound530-${part} COMMAND test_sound ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/sound530.txt ${part} 4)
  endforeach()
endif()

# Damaged caches (local only). Another seed, or more rounds, looks further.
add_executable(test_damage tests/unit/test_damage.cpp)
target_include_directories(test_damage PRIVATE tests/unit)
target_link_libraries(test_damage PRIVATE rt4_game)
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/cache530)
  add_test(NAME damage COMMAND test_damage ${CMAKE_SOURCE_DIR}/testdata/cache530 1 10)
endif()

# An SD scene (Lumbridge, regions 50-51 x 50-51) built and drawn by the software renderer
# against the Java client (local only; golden from tools/java-oracle/scene-golden.sh).
add_executable(test_scene tests/unit/test_scene.cpp)
target_link_libraries(test_scene PRIVATE rt4_game SDL2::SDL2)
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/scene530.txt)
  add_test(NAME scene530 COMMAND test_scene ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/scene530.txt)
  add_test(NAME scene530-near COMMAND test_scene ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/scene530.txt --near)
  add_test(NAME scene530-list COMMAND test_scene ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/scene530.txt --list)
endif()
# The same scene drawn by GlRenderer into an offscreen framebuffer. Its golden only holds for the GL
# driver that wrote it: regenerate it after a driver change.
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/scene530-hd.txt)
  add_test(NAME scene530-hd COMMAND test_scene ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/scene530-hd.txt --hd)
  add_test(NAME scene530-hd-near COMMAND test_scene ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/scene530-hd.txt --hd --near)
endif()
# The scene through the game frame interfaces: viewport, minimap, compass (SceneOracle --game)
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/game530.txt)
  add_test(NAME game530 COMMAND test_scene ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/game530.txt --game)
  add_test(NAME game530-list COMMAND test_scene ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/game530.txt --game --list)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/game530-hd.txt)
  add_test(NAME game530-hd COMMAND test_scene ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/game530-hd.txt --hd --game)
endif()

# The game going on with damaged packets, and on damaged caches too.
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/cache530)
  add_test(NAME damage-packets COMMAND test_scene ${CMAKE_SOURCE_DIR}/testdata/cache530 - --game --damage 1 40)
  add_test(NAME damage-play COMMAND test_scene ${CMAKE_SOURCE_DIR}/testdata/cache530 - --game --damage-cache 120 --damage 1 40)
endif()

# 2D drawing (raster primitives, sprites, fonts) by the software raster and by GlRaster/
# GlSprite/GlFont against the Java client (local only; goldens from tools/java-oracle/ui-golden.sh;
# the HD one only holds for the GL driver that wrote it).
add_executable(test_ui tests/unit/test_ui.cpp)
target_link_libraries(test_ui PRIVATE rt4_game SDL2::SDL2)
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/ui530.txt)
  add_test(NAME ui530 COMMAND test_ui ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/ui530.txt)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/ui530-hd.txt)
  add_test(NAME ui530-hd COMMAND test_ui ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/ui530-hd.txt --hd)
endif()

# Interfaces drawn as the top-level interface (layout, CS2 on-load scripts, animations, component
# drawing) in SD and HD against the Java client (local only; goldens from
# tools/java-oracle/interfaces-golden.sh; the HD one only holds for the GL driver that wrote it).
add_executable(test_interfaces tests/unit/test_interfaces.cpp)
target_link_libraries(test_interfaces PRIVATE rt4_game SDL2::SDL2)
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/interfaces530.txt)
  add_test(NAME interfaces530 COMMAND test_interfaces ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/interfaces530.txt)
endif()
if(EXISTS ${CMAKE_SOURCE_DIR}/testdata/golden/interfaces530-hd.txt)
  add_test(NAME interfaces530-hd COMMAND test_interfaces ${CMAKE_SOURCE_DIR}/testdata/cache530 ${CMAKE_SOURCE_DIR}/testdata/golden/interfaces530-hd.txt --hd)
endif()

# Finds use after free, double frees, overruns and leaks (tests/support/CheckedHeap.cpp). Slower.
option(RT4_CHECKED_HEAP "Link a checking heap into every program" OFF)
if(RT4_CHECKED_HEAP)
  get_property(RT4_TARGETS DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
  foreach(target ${RT4_TARGETS})
    get_target_property(type ${target} TYPE)
    if(type STREQUAL "EXECUTABLE")
      target_sources(${target} PRIVATE tests/support/CheckedHeap.cpp)
      target_compile_definitions(${target} PRIVATE RT4_CHECKED_HEAP=1)
    endif()
  endforeach()
endif()

# A test fails if anything overflowed in it.
if(RT4_FIND_OVERFLOWS)
  get_property(RT4_TESTS DIRECTORY PROPERTY TESTS)
  set_tests_properties(${RT4_TESTS} PROPERTIES FAIL_REGULAR_EXPRESSION "overflow: ")
endif()
