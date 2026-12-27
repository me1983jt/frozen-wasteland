# Android's SDLActivity loads SDL2 through System.loadLibrary("SDL2").
# Build and package SDL2 as a shared library on Android; keep static SDL2
# for the desktop targets.
if (ANDROID)
    set(SDL_SHARED ON)
    set(SDL_STATIC OFF)
else()
    set(SDL_SHARED OFF)
    set(SDL_STATIC ON)
endif()

# Fixes _ftol2_sse already defined
set(SDL_LIBC ON)

include(FetchContent)

FetchContent_Declare(sdl2
    GIT_REPOSITORY "https://github.com/libsdl-org/SDL"
    GIT_TAG "release-2.26.1"
    GIT_SHALLOW TRUE
    GIT_PROGRESS TRUE
    EXCLUDE_FROM_ALL
)

FetchContent_MakeAvailable(sdl2)

set(SDL2_INCLUDE_DIRS ${sdl2_SOURCE_DIR} ${sdl2_BINARY_DIR} PARENT_SCOPE)
if (ANDROID)
    set(SDL2_LIBRARIES SDL2 SDL2::SDL2main PARENT_SCOPE)
else()
    set(SDL2_LIBRARIES SDL2-static SDL2::SDL2main PARENT_SCOPE)
endif()
