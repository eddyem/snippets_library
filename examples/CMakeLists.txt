cmake_minimum_required(VERSION 4.0)
project(examples)

add_compile_definitions(_GNU_SOURCE _DEFAULT_SOURCE)

if(NOT NOGETTEXT)
    add_compile_definitions(GETTEXT
        LOCALEDIR=\"${LOCALEDIR}\"
        GETTEXT_PACKAGE=\"${PROJ}\"
    )
endif()

# common includes & library
#include_directories(../)
#link_libraries(usefull_macros)
link_libraries(${CMAKE_BINARY_DIR}/libusefull_macros.so)
include_directories(${CMAKE_SOURCE_DIR})

# exe list
add_executable(helloworld helloworld.c)
add_executable(options options.c cmdlnopts.c)
add_executable(fifo fifo.c)
add_executable(conffile conffile.c)
add_executable(clientserver clientserver.c)
add_executable(httpserver httpserver.c)
add_executable(ringbuffer ringbuffer.c)
add_executable(daemon daemon.c)
add_executable(sort sort.c)
