cmake_minimum_required(VERSION 3.16)
project(wowroutes C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

file(GLOB LIB_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.c")
list(FILTER LIB_SOURCES EXCLUDE REGEX ".*/main\\.c$")

add_library(wowroutes_lib STATIC ${LIB_SOURCES})
target_include_directories(wowroutes_lib PUBLIC "${CMAKE_SOURCE_DIR}/include")

if(EXISTS "${CMAKE_SOURCE_DIR}/src/main.c")
    add_executable(wowroutes "${CMAKE_SOURCE_DIR}/src/main.c")
    target_link_libraries(wowroutes PRIVATE wowroutes_lib)
endif()

find_path(CMOCKA_INCLUDE_DIR NAMES cmocka.h REQUIRED)
find_library(CMOCKA_LIBRARY NAMES cmocka REQUIRED)

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/tests/*_test.c")
foreach(test_src ${TEST_SOURCES})
    get_filename_component(test_name "${test_src}" NAME_WE)
    add_executable(${test_name} "${test_src}")
    target_link_libraries(${test_name} PRIVATE wowroutes_lib ${CMOCKA_LIBRARY})
    target_include_directories(${test_name} PRIVATE ${CMOCKA_INCLUDE_DIR})
endforeach()
