# The game. The rules know nothing of the picture, the picture asks the rules, and neither takes anything from the game that the engine was written for.
set(strict -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror)

# The script stays on the page. Only the lines and their speakers travel with the game.
find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
set(morning "${CMAKE_CURRENT_BINARY_DIR}/morning.inc")
add_custom_command(OUTPUT "${morning}"
  COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/lines.py" "${morning}"
  DEPENDS ../tools/lines.py ../docs/AT-GRANS-HOUSE.md interface/text.bin VERBATIM)

file(GLOB rules CONFIGURE_DEPENDS rules/*.cpp rules/*.h)
add_library(game_rules STATIC ${rules} "${morning}")
target_include_directories(game_rules PUBLIC ${PROJECT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_compile_options(game_rules PRIVATE -ffp-contract=off ${strict})  # the same steps on every processor

# Each tests/rules_NAME.cpp is a program that plays without a picture. ctest runs all of them.
file(GLOB tests CONFIGURE_DEPENDS tests/rules_*.cpp)
foreach(test ${tests})
  get_filename_component(program ${test} NAME_WE)
  add_executable(test_${program} ${test})
  target_include_directories(test_${program} PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
  target_compile_options(test_${program} PRIVATE ${strict})
  target_link_libraries(test_${program} PRIVATE game_rules)
  add_test(NAME ${program} COMMAND test_${program})
endforeach()

add_executable(trace tests/trace.cpp)  # what happens in a play, line by line, to compare two states of the rules
target_compile_options(trace PRIVATE ${strict})
target_link_libraries(trace PRIVATE game_rules)

# The picture of the land. It asks the rules and the engine, and nobody asks it.
file(GLOB look CONFIGURE_DEPENDS look/*.cpp look/*.h)
add_library(game_look STATIC ${look})
target_compile_options(game_look PRIVATE ${strict})
target_link_libraries(game_look PUBLIC game_rules view system)

# What one hears. It asks the rules, and the engine for the gusts that one sees. Nobody asks it.
set(sound sound/noise.cpp sound/noise.h sound/makers.cpp sound/makers.h sound/strikes.cpp sound/strikes.h sound/home.cpp sound/home.h sound/crust.cpp sound/crust.h sound/sip.cpp sound/sip.h sound/plover.cpp sound/plover.h sound/raft.cpp sound/raft.h sound/dry.cpp sound/dry.h sound/sleep.cpp sound/sleep.h sound/passing.cpp sound/passing.h sound/tools.h sound/sounds.cpp sound/sounds.h sound/tape.cpp sound/tape.h sound/speaker.h)
add_library(game_sound STATIC ${sound})
target_compile_options(game_sound PRIVATE ${strict})
target_link_libraries(game_sound PUBLIC game_rules view sound)

add_executable(test_sound_wind tests/sound_wind.cpp)  # what each ear gets from the wind of the rules, as numbers
target_compile_definitions(test_sound_wind PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_wind PRIVATE ${strict})
target_link_libraries(test_sound_wind PRIVATE game_sound system)
add_test(NAME sound_wind COMMAND test_sound_wind)

add_executable(test_sound_strikes tests/sound_strikes.cpp)  # when a blow is heard, how long, and that one cannot take it for another
target_compile_definitions(test_sound_strikes PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_strikes PRIVATE ${strict})
target_link_libraries(test_sound_strikes PRIVATE game_sound system)
add_test(NAME sound_strikes COMMAND test_sound_strikes)
add_executable(test_sound_ground tests/sound_ground.cpp)  # that straw, leaves and heather are louder than earth, on a small speaker, too
target_compile_definitions(test_sound_ground PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_ground PRIVATE ${strict})
target_link_libraries(test_sound_ground PRIVATE game_sound system)
add_test(NAME sound_ground COMMAND test_sound_ground)
add_executable(test_sound_balance tests/sound_balance.cpp)  # that no step is as loud as a blow
target_compile_definitions(test_sound_balance PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_balance PRIVATE ${strict})
target_link_libraries(test_sound_balance PRIVATE game_sound system)
add_test(NAME sound_balance COMMAND test_sound_balance)
add_executable(test_sound_sip tests/sound_sip.cpp)  # that the hat shuts the wind out, and that one then hears the last water
target_compile_definitions(test_sound_sip PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_sip PRIVATE ${strict})
target_link_libraries(test_sound_sip PRIVATE game_sound system)
add_test(NAME sound_sip COMMAND test_sound_sip)
add_executable(test_sound_plover tests/sound_plover.cpp)  # that one hears each call of the small one over the wind, and none as loud as a blow
target_compile_definitions(test_sound_plover PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_plover PRIVATE ${strict})
target_link_libraries(test_sound_plover PRIVATE game_sound system)
add_test(NAME sound_plover COMMAND test_sound_plover)
add_executable(test_sound_raft tests/sound_raft.cpp)  # that one hears a raft of leaves go, softly, and nothing of it before
target_compile_definitions(test_sound_raft PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_raft PRIVATE ${strict})
target_link_libraries(test_sound_raft PRIVATE game_sound system)
add_test(NAME sound_raft COMMAND test_sound_raft)
add_executable(test_sound_snore tests/sound_snore.cpp)  # from where one hears that a hill is asleep
target_compile_definitions(test_sound_snore PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_snore PRIVATE ${strict})
target_link_libraries(test_sound_snore PRIVATE game_sound system)
add_test(NAME sound_snore COMMAND test_sound_snore)
add_executable(test_sound_bridge tests/sound_bridge.cpp)  # that one hears who walks over the bridge when one stands below it
target_compile_definitions(test_sound_bridge PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_bridge PRIVATE ${strict})
target_link_libraries(test_sound_bridge PRIVATE game_sound system)
add_test(NAME sound_bridge COMMAND test_sound_bridge)

add_executable(test_look_sky tests/look_sky.cpp)
target_include_directories(test_look_sky PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_look_sky PRIVATE ${strict})
target_link_libraries(test_look_sky PRIVATE game_look)
add_test(NAME look_sky COMMAND test_look_sky)

add_executable(test_sound_passing tests/sound_passing.cpp)  # whether one can count the six with closed eyes
target_compile_definitions(test_sound_passing PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_passing PRIVATE ${strict})
target_link_libraries(test_sound_passing PRIVATE game_sound system)
add_test(NAME sound_passing COMMAND test_sound_passing)

add_executable(test_sound_home tests/sound_home.cpp)  # what the gate, the tea, the stick and the cup of the opening have to tell
target_compile_definitions(test_sound_home PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_home PRIVATE ${strict})
target_link_libraries(test_sound_home PRIVATE game_sound system)
add_test(NAME sound_home COMMAND test_sound_home)
add_executable(test_sound_crust tests/sound_crust.cpp)  # that the dry earth on the small one is heard when it is seen to fall
target_compile_definitions(test_sound_crust PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(test_sound_crust PRIVATE ${strict})
target_link_libraries(test_sound_crust PRIVATE game_look game_sound system)
add_test(NAME sound_crust COMMAND test_sound_crust)

add_executable(test_look_walk tests/look_walk.cpp play/hand.cpp)
target_include_directories(test_look_walk PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_definitions(test_look_walk PRIVATE RECLAIM_FOLDER="${PROJECT_SOURCE_DIR}")
target_compile_options(test_look_walk PRIVATE ${strict})
target_link_libraries(test_look_walk PRIVATE game_look)
add_test(NAME look_walk COMMAND test_look_walk)

add_executable(test_look_blown tests/look_blown.cpp)
target_include_directories(test_look_blown PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_look_blown PRIVATE ${strict})
target_link_libraries(test_look_blown PRIVATE game_look)
add_test(NAME look_blown COMMAND test_look_blown)
add_executable(test_look_hit tests/look_hit.cpp)
target_include_directories(test_look_hit PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_look_hit PRIVATE ${strict})
target_link_libraries(test_look_hit PRIVATE game_look)
add_test(NAME look_hit COMMAND test_look_hit)
add_executable(test_look_impact tests/look_impact.cpp)
target_include_directories(test_look_impact PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_look_impact PRIVATE ${strict})
target_link_libraries(test_look_impact PRIVATE game_look)
add_test(NAME look_impact COMMAND test_look_impact)

add_executable(test_look_growing tests/look_growing.cpp)
target_include_directories(test_look_growing PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_look_growing PRIVATE ${strict})
target_link_libraries(test_look_growing PRIVATE game_look)
add_test(NAME look_growing COMMAND test_look_growing)

add_executable(test_look_bodies tests/look_bodies.cpp)  # whether everybody has a body, with a movement for all that they do
target_include_directories(test_look_bodies PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_definitions(test_look_bodies PRIVATE RECLAIM_FOLDER="${PROJECT_SOURCE_DIR}")
target_compile_options(test_look_bodies PRIVATE ${strict})
target_link_libraries(test_look_bodies PRIVATE game_look)
add_test(NAME look_bodies COMMAND test_look_bodies)

add_executable(shot shot.cpp)  # pictures of any moment, without a window that anybody sees
target_compile_options(shot PRIVATE ${strict})
target_link_libraries(shot PRIVATE game_look)

add_executable(small_walk small_walk.cpp)  # a film of the small one on a walk in which nobody helps it
target_include_directories(small_walk PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(small_walk PRIVATE ${strict})
target_link_libraries(small_walk PRIVATE game_look game_sound)

add_executable(map_shot map_shot.cpp)  # pictures of the map, likewise
target_compile_options(map_shot PRIVATE ${strict})
target_link_libraries(map_shot PRIVATE game_look)

file(GLOB_RECURSE models CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" models/*.glb models/*.png interface/*.png interface/*.bin interface/*.txt)
set(packed "${CMAKE_CURRENT_BINARY_DIR}/models.cpp")
add_custom_command(OUTPUT "${packed}"
  COMMAND ${CMAKE_COMMAND} "-Dmodels=${models}" "-Dout=${packed}" -P play/models.cmake
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
  DEPENDS ${models} play/models.cmake VERBATIM)

add_executable(bench yard.cpp play/hand.cpp play/ink.cpp "${packed}")
target_compile_options(bench PRIVATE ${strict})
target_link_libraries(bench PRIVATE game_look)

add_executable(edge edge.cpp play/hand.cpp "${packed}")  # the way along the edge of the hole, to walk there, and its pictures
target_compile_options(edge PRIVATE ${strict})
target_link_libraries(edge PRIVATE game_look)

file(GLOB play CONFIGURE_DEPENDS play/*.cpp play/*.h)
add_executable(reclaim WIN32 main.cpp ${play} "${packed}")
target_compile_options(reclaim PRIVATE ${strict})
target_link_libraries(reclaim PRIVATE game_look game_sound)
if(RECLAIM_COMMIT)
  target_compile_definitions(reclaim PRIVATE RECLAIM_COMMIT="${RECLAIM_COMMIT}")
  target_link_options(reclaim PRIVATE -s -static-libstdc++ -static-libgcc)
endif()

add_executable(hear sound/hear.cpp play/journey.cpp play/hand.cpp)  # what one hears, as files and never out of a speaker
target_include_directories(hear PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_definitions(hear PRIVATE SDL_MAIN_HANDLED=)
target_compile_options(hear PRIVATE ${strict})
target_link_libraries(hear PRIVATE game_sound system)

add_executable(test_play_hand tests/play_hand.cpp play/hand.cpp play/meadow.cpp)
target_include_directories(test_play_hand PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_play_hand PRIVATE ${strict})
target_link_libraries(test_play_hand PRIVATE game_rules system)
add_test(NAME play_hand COMMAND test_play_hand)

add_executable(test_play_speech tests/play_speech.cpp play/speech.cpp)  # where the words of somebody stand
target_include_directories(test_play_speech PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_play_speech PRIVATE ${strict})
target_link_libraries(test_play_speech PRIVATE game_rules view system)
add_test(NAME play_speech COMMAND test_play_speech)

add_executable(test_play_controllers tests/play_controllers.cpp play/controllers_drawn.cpp)
target_include_directories(test_play_controllers PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_play_controllers PRIVATE ${strict})
target_link_libraries(test_play_controllers PRIVATE game_rules system)
add_test(NAME play_controllers COMMAND test_play_controllers)

target_include_directories(reclaim PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
add_executable(test_play_asleep tests/play_asleep.cpp play/journey.cpp play/hand.cpp)
target_include_directories(test_play_asleep PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_play_asleep PRIVATE ${strict})
target_link_libraries(test_play_asleep PRIVATE game_rules system)
add_test(NAME play_asleep COMMAND test_play_asleep)

add_executable(test_journey tests/journey.cpp play/journey.cpp play/hand.cpp)
target_include_directories(test_journey PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_journey PRIVATE ${strict})
target_link_libraries(test_journey PRIVATE game_rules system)
add_test(NAME journey COMMAND test_journey)

add_executable(test_play_save tests/play_save.cpp play/save.cpp play/record.cpp play/journey.cpp play/hand.cpp)
target_include_directories(test_play_save PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_play_save PRIVATE ${strict})
target_link_libraries(test_play_save PRIVATE game_rules system)
add_test(NAME play_save COMMAND test_play_save)

add_executable(test_play_stop tests/play_stop.cpp play/film.cpp)
target_include_directories(test_play_stop PRIVATE ${PROJECT_SOURCE_DIR}/engine/tests)
target_compile_options(test_play_stop PRIVATE ${strict})
target_link_libraries(test_play_stop PRIVATE game_rules system)
add_test(NAME play_stop COMMAND test_play_stop)
