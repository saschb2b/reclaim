# How the engine is built here. Its code comes from Beyond (docs/ENGINE.md), this file is ours: that one also builds the program of the Zelda game.
option(BEYOND_CHECKS "Address and undefined behaviour sanitizers" OFF)

set(CMAKE_CXX_EXTENSIONS ON)  # computed goto
add_compile_options(-ffp-contract=off)
if(BEYOND_CHECKS)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize=vptr -fno-sanitize-recover=undefined -g -O1)  # vptr needs RTTI
  add_link_options(-fsanitize=address,undefined)
  add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-UNDEBUG>)  # assert()
  add_compile_definitions(_GLIBCXX_ASSERTIONS)
endif()

add_library(sdl INTERFACE)
if(RECLAIM_COMMIT AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # system_sound_device replaces SDL_OpenAudioDevice and then calls the real one in the shared library.
  target_link_libraries(sdl INTERFACE "$<IF:$<STREQUAL:$<TARGET_PROPERTY:NAME>,reclaim>,SDL2::SDL2-static,SDL2::SDL2>")
elseif(TARGET SDL2::SDL2-static AND WIN32)
  target_link_libraries(sdl INTERFACE SDL2::SDL2-static)
elseif(TARGET SDL2::SDL2)
  target_link_libraries(sdl INTERFACE SDL2::SDL2)
else()
  target_include_directories(sdl INTERFACE ${SDL2_INCLUDE_DIRS})
  target_link_libraries(sdl INTERFACE ${SDL2_LIBRARIES})
endif()

# One library for each folder, with the folders it may use (docs/ARCHITECTURE.md).
function(folder name)
  file(GLOB sources CONFIGURE_DEPENDS ${name}/*.cpp ${name}/*.h)
  add_library(${name} STATIC ${sources})
  target_include_directories(${name} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_options(${name} PRIVATE -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror)
  target_link_libraries(${name} PUBLIC ${ARGN})
  # Each tests/FOLDER_NAME.cpp is a program of its own, test_FOLDER_NAME. `engine_tests` builds all of them, and ctest runs them.
  file(GLOB tests CONFIGURE_DEPENDS tests/${name}_*.cpp)
  if(WIN32)  # These take the language of Linux for granted, or an American keyboard.
    list(FILTER tests EXCLUDE REGEX "/(draw_language|system_input|system_waits)\\.cpp$")
  endif()
  foreach(test ${tests})
    file(STRINGS ${test} without_window LIMIT_COUNT 1 REGEX "draw_context\\.h|left_behind\\.h|painter\\.h|\"dummy\"")
    if(WIN32 AND without_window)  # a picture without a window, which only Linux gives
      continue()
    endif()
    get_filename_component(program ${test} NAME_WE)
    add_executable(test_${program} EXCLUDE_FROM_ALL ${test})
    target_compile_definitions(test_${program} PRIVATE SDL_MAIN_HANDLED=)  # it has a main of its own, also on Windows
    target_link_libraries(test_${program} PRIVATE ${name} pthread ${CMAKE_DL_LIBS})
    add_dependencies(engine_tests test_${program})
    add_test(NAME ${program} COMMAND test_${program})
    if(NOT WIN32)  # no window, no sound device, and Mesa's own renderer where there is no graphics chip
      set_tests_properties(${program} PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=offscreen;SDL_AUDIODRIVER=dummy;LIBGL_ALWAYS_SOFTWARE=1")
    elseif(program MATCHES "^system_(controllers|controller_letters|seats)$")
      # Windows can also expose a controller as a joystick outside SDL's controller filter.
      # These tests depend on the order of the devices. Leave SDL's virtual ones and the game alone.
      set_tests_properties(${program} PROPERTIES ENVIRONMENT
        "SDL_DIRECTINPUT_ENABLED=0;SDL_XINPUT_ENABLED=0;SDL_JOYSTICK_RAWINPUT=0;SDL_JOYSTICK_WGI=0;SDL_JOYSTICK_HIDAPI=0")
    endif()
  endforeach()
endfunction()
add_custom_target(engine_tests)

add_library(vorbis STATIC third_party/stb_vorbis.c)
target_compile_options(vorbis PRIVATE -w)
# Nobody reads the remarks in a sound. Their lengths are only what the file says, up to 2 GB each, and it would ask for so much memory.
target_compile_definitions(vorbis PRIVATE STB_VORBIS_NO_COMMENTS)

folder(core)
folder(data core)
folder(script data core)
folder(sound core vorbis)
folder(draw data core)
folder(system core sdl)
if(WIN32)
  target_compile_definitions(system PRIVATE _WIN32_WINNT=0x0A00)  # some headers of MinGW take an older Windows for granted, without HDR
  target_link_libraries(system PUBLIC winhttp)
endif()
folder(world script draw data core)
folder(view world script draw data core)
if(MINGW)  # GCC 16 takes the last wave of Water::follow for one beyond the array
  set_source_files_properties(view/water.cpp PROPERTIES COMPILE_OPTIONS -Wno-error=array-bounds)
endif()

message(FATAL_ERROR "Intentional failure to test the CI gate. Never merge this trial.")
