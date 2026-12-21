cmake_minimum_required(VERSION 4.0)
project(examples)

# common includes & library
link_libraries(${CMAKE_BINARY_DIR}/libusefull_macros.so)
include_directories(${CMAKE_SOURCE_DIR})

# exe list
add_executable(helloworld helloworld.c)
add_executable(options options.c cmdlnopts.c)
add_executable(suboptions suboptions.c)
add_executable(conffile conffile.c)
add_executable(fifo fifo.c)
add_executable(ringbuffer ringbuffer.c)
add_executable(rb_binary rb_binary.c)
add_executable(mmap_files mmap_files.c)
add_executable(serial serial.c)
add_executable(daemon daemon.c)
add_executable(sort sort.c)
add_executable(clientserver clientserver.c)
add_executable(httpserver httpserver.c)
