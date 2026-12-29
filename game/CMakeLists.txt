# The game. The rules know nothing of the picture, the picture asks the rules, and neither takes anything from the game that the engine was written for.
set(strict -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror)

file(GLOB rules CONFIGURE_DEPENDS rules/*.cpp rules/*.h)
add_library(game_rules STATIC ${rules})
target_include_directories(game_rules PUBLIC ${PROJECT_SOURCE_DIR})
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

add_executable(shot shot.cpp)  # pictures of any moment, without a window that anybody sees
target_compile_options(shot PRIVATE ${strict})
target_link_libraries(shot PRIVATE game_look)

# Only the downloads carry the models. At home one can change a model without building again.
if(RECLAIM_COMMIT)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  file(GLOB_RECURSE models CONFIGURE_DEPENDS models/*.glb models/*.png)
  add_custom_command(OUTPUT models.cpp
    COMMAND Python3::Interpreter ${PROJECT_SOURCE_DIR}/tools/models.py ${CMAKE_CURRENT_BINARY_DIR}/models.cpp ${models}
    DEPENDS ${PROJECT_SOURCE_DIR}/tools/models.py ${models}
    VERBATIM)
  target_sources(shot PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/models.cpp)
  target_compile_definitions(shot PRIVATE RECLAIM_COMMIT="${RECLAIM_COMMIT}")
  target_link_options(shot PRIVATE -s -static-libstdc++ -static-libgcc)
endif()
