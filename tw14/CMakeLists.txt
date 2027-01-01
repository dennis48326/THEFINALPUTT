# tw14 - Tiger Woods PGA TOUR 14, ReXGlue recompiled project
cmake_minimum_required(VERSION 3.25)
project(tw14 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(rexglue 0.15.0 REQUIRED CONFIG)
rexglue_project(tw14 OUTPUT_DIR generated/default)

# Host sources. src/main.cpp stays on the executable.
# OBJECT and never STATIC, an archive drops the REX_EXPORT symbols.
add_library(tw14_common OBJECT src/tw14_hooks.cpp src/voice.cpp src/watch.cpp)
rexglue_setup_host_library(tw14_common)

# The sign-in with Discord, the friends and the way to the server that stands in for Xbox Live and EA's. It is developed in the
# ESPN NFL 2K5 port (FOURTHDOWN); ../live has a copy of what is needed here.
set(LIVE_TREE "${CMAKE_CURRENT_SOURCE_DIR}/../../2K/nfl2k5")
if(NOT EXISTS "${LIVE_TREE}/live/live360.c")
  set(LIVE_TREE "${CMAKE_CURRENT_SOURCE_DIR}/..")
endif()
set(LIVE_HOME "${LIVE_TREE}" CACHE PATH "The folder with live/")
include(${LIVE_HOME}/live/live.cmake)

enable_language(RC)
add_executable(tw14 WIN32 src/main.cpp src/data_folder.cpp src/disc.cpp src/launcher.cpp src/online.cpp src/settings_file.cpp src/tw14.rc ${LIVE360_SOURCES})
target_include_directories(tw14 PRIVATE ${LIVE_DIR})
target_link_libraries(tw14 PRIVATE d2d1 d3d11 dxgi dwrite dwmapi shell32 user32 xinput ${LIVE_LIBRARIES})
rexglue_setup_target(tw14)
target_link_libraries(tw14 PRIVATE tw14_common)
