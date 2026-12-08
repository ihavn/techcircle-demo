cmake_minimum_required(VERSION 3.16)

set(PROJECT_VER "0.1.0")
get_filename_component(BAROMETER_SDKCONFIG_NAME "${SDKCONFIG}" NAME)
if(BAROMETER_SDKCONFIG_NAME STREQUAL "sdkconfig.commissioning")
    add_compile_definitions(BAROMETER_COMMISSIONING)
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(techcircle_demo)
