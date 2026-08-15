# Downloads the JUCE framework at configure time.
#
# JUCE is the C++ framework that turns our code into a real VST3 / Audio Unit
# plugin. We do not commit it to this repository; CMake fetches it on the first
# configure and caches it in the build folder from then on.
#
# WHY THIS VERSION: JUCE 9.0 exists but shipped in July 2026, so the
# documentation, forum answers, and third-party examples all still assume 8.x.
# We stay on the newest 8.x release. Upgrading later means editing the one line
# below and fixing whatever the compiler complains about.

include(FetchContent)

set(CTRLDELAY_JUCE_VERSION "8.0.15" CACHE STRING "Which release of JUCE to build against")

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        ${CTRLDELAY_JUCE_VERSION}
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE)

FetchContent_MakeAvailable(JUCE)
