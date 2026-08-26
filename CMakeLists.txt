cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS
    components/app
    components/core
    components/game
    components/platform
    components/ui)

set(PROJECT_VER "0.1.3")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(luigi_haunted_step)
