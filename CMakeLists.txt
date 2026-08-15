# ctrlDelay - a rhythm-programmable delay plugin.
#
# This file does three things and nothing else:
#   1. sets the project-wide build settings
#   2. downloads the JUCE framework
#   3. hands off to source/CMakeLists.txt, which defines the actual plugin
#
# If you are looking for "what does this plugin contain", look in source/CMakeLists.txt.

cmake_minimum_required(VERSION 3.22)

project(ctrlDelay
    VERSION 0.1.0
    DESCRIPTION "A delay whose echoes follow a rhythm you program"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# macOS build settings
# ---------------------------------------------------------------------------
# 11.0 (Big Sur) is the oldest macOS that Ableton Live 12 supports, so there is
# nothing to gain from going older.
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest macOS version we run on")

# A universal binary runs on both Apple Silicon and Intel, but takes twice as
# long to compile. Local builds default to "just this machine" for speed;
# the release build in CI turns this ON.
option(CTRLDELAY_UNIVERSAL_BINARY "Build for both Apple Silicon and Intel" OFF)

if(APPLE AND CTRLDELAY_UNIVERSAL_BINARY)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()

# ---------------------------------------------------------------------------
# JUCE
# ---------------------------------------------------------------------------
# JUCE is downloaded at configure time rather than committed as a submodule, so
# a fresh clone needs no extra setup steps. The version below is the single
# place it is pinned - changing this one line changes the whole project.
include(cmake/FetchJUCE.cmake)

add_subdirectory(source)
