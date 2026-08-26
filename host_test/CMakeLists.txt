cmake_minimum_required(VERSION 3.16)
project(haunted_host_tests C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
enable_testing()

add_executable(test_game test_game.c ../components/game/src/game.c)
target_include_directories(test_game PRIVATE ../components/game/include)
add_test(NAME game COMMAND test_game)

add_executable(test_save test_save.c
    ../components/core/src/save.c
    ../components/core/src/crc32.c)
target_include_directories(test_save PRIVATE
    ../components/core/include
    ../components/game/include)
add_test(NAME save COMMAND test_save)

add_executable(test_app_policy test_app_policy.c
    ../components/app/src/app_policy.c)
target_include_directories(test_app_policy PRIVATE
    ../components/app/include
    ../components/game/include
    ../components/platform/include)
add_test(NAME app_policy COMMAND test_app_policy)

add_executable(test_ui_layout test_ui_layout.c
    ../components/ui/src/ui_layout.c)
target_include_directories(test_ui_layout PRIVATE ../components/ui/include)
add_test(NAME ui_layout COMMAND test_ui_layout)

find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_test(NAME release_tools
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_release_tools.py)

add_test(NAME font_coverage
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_font_coverage.py)

add_test(NAME ui_feedback_contract
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_ui_feedback_contract.py)
