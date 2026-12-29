cmake_minimum_required(VERSION 3.16)
project(reclaim LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
enable_testing()
list(PREPEND CMAKE_PREFIX_PATH ${CMAKE_SOURCE_DIR}/.build/sdl2)  # where tools/sdl2.sh puts the one that Windows needs
set(RECLAIM_COMMIT "" CACHE STRING "For a download, the commit that the program should name")
find_package(SDL2 REQUIRED)
if(MINGW)
  add_link_options(-static)  # one file that starts on every PC, without the compiler's libraries beside it
endif()

add_subdirectory(engine)  # that of Dungeons of Infinity and Beyond (docs/ENGINE.md)
add_subdirectory(game)    # and the game, which is built on it
