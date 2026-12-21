cmake_minimum_required(VERSION 4.0)
set(PROJ usefull_macros)
set(MINOR_VERSION "6")
set(MID_VERSION "3")
set(MAJOR_VERSION "0")
set(VERSION "${MAJOR_VERSION}.${MID_VERSION}.${MINOR_VERSION}")

project(${PROJ} VERSION ${VERSION} LANGUAGES C)

include(GNUInstallDirs)

set(CMAKE_COLOR_MAKEFILE ON)

option(EXAMPLES "Build examples" OFF)
option(DEBUG "Compile in debug mode" OFF)
option(NOGETTEXT "Disable gettext support" OFF)

# cmake -DDEBUG=1 -> debugging
if(NOT CMAKE_BUILD_TYPE)
    if(DEBUG)
        set(CMAKE_BUILD_TYPE "Debug")
    else()
        set(CMAKE_BUILD_TYPE "Release")
    endif()
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_VERBOSE_MAKEFILE ON)
    if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
        message("install to ${CMAKE_CURRENT_SOURCE_DIR}/install ")
        set(CMAKE_INSTALL_PREFIX ${CMAKE_CURRENT_SOURCE_DIR}/install)
    endif()
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.c")

# Example of modern PkgConfig usage if needed later:
# find_package(PkgConfig REQUIRED)
# pkg_check_modules(DEPS REQUIRED IMPORTED_TARGET cfitsio fftw3)
# target_link_libraries(${PROJECT_NAME} PRIVATE PkgConfig::DEPS)

# exe file
#add_executable(${PROJ} ${SOURCES})
# library
add_library(${PROJ} SHARED ${SOURCES})
# library header files
set(LIBHEADER "usefull_macros.h")
# -I
include_directories(${${PROJ}_INCLUDE_DIRS})
# -L
link_directories(${${PROJ}_LIBRARY_DIRS})
# -l
find_package(Threads REQUIRED)
target_link_libraries(${PROJ} PRIVATE
    Threads::Threads
    m
)

# make the examples find the freshly built .so without LD_LIBRARY_PATH
set(CMAKE_SKIP_BUILD_RPATH FALSE)
set(CMAKE_BUILD_WITH_INSTALL_RPATH FALSE)
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)
set(CMAKE_BUILD_RPATH ${CMAKE_BINARY_DIR})

set(PCFILE "${CMAKE_CURRENT_BINARY_DIR}/${PROJ}.pc")
configure_file("${PROJ}.pc.in" ${PCFILE} @ONLY)

set_target_properties(${PROJ} PROPERTIES
    VERSION ${VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    PUBLIC_HEADER ${LIBHEADER}
)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

target_compile_options(${PROJ} PRIVATE
    -pedantic-errors
    $<$<CONFIG:Release>:-O2>
    $<$<CONFIG:Debug>:-Wextra -Wall -Werror>
)

# -D
# library only
target_compile_definitions(${PROJ} PRIVATE
    PACKAGE_VERSION=\"${VERSION}\"
    MINOR_VERSION=\"${MINOR_VERSION}\"
    MID_VERSION=\"${MID_VERSION}\"
    MAJOR_VERSION=\"${MAJOR_VERSION}\"
)
# and for subdirectories
add_compile_definitions(
    _GNU_SOURCE
    _DEFAULT_SOURCE
    $<$<CONFIG:Debug>:EBUG>
    $<$<NOT:$<BOOL:${NOGETTEXT}>>:GETTEXT>
)

# Installation of the program
install(TARGETS ${PROJ} LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(FILES ${PCFILE} DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/pkgconfig)

###### gettext ######
if(NOT NOGETTEXT)
    # directory should contain dir locale/ru for gettext translations
    set(LCPATH ${CMAKE_SOURCE_DIR}/locale/ru)
    if(NOT DEFINED LOCALEDIR)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(LOCALEDIR ${CMAKE_CURRENT_SOURCE_DIR}/locale)
        else()
            set(LOCALEDIR ${CMAKE_INSTALL_PREFIX}/share/locale)
        endif()
    endif()

    # gettext files
    set(PO_FILE ${LCPATH}/messages.po)
    set(MO_FILE ${LCPATH}/LC_MESSAGES/${PROJ}.mo)
    set(RU_FILE ${LCPATH}/ru.po)

    add_compile_definitions(GETTEXT
        LOCALEDIR=\"${LOCALEDIR}\"
        GETTEXT_PACKAGE=\"${PROJ}\"
    )
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        message(STATUS "Generate locale files @ build")
        find_package(Gettext REQUIRED)
        find_program(GETTEXT_XGETTEXT_EXECUTABLE xgettext REQUIRED)

        file(MAKE_DIRECTORY ${LCPATH}/LC_MESSAGES)

        # temporary stamps: files RU_FILE and MO_FILE shouldn't be deleted!
        set(RU_STAMP "${CMAKE_CURRENT_BINARY_DIR}/ru_po.stamp")
        set(MO_STAMP "${CMAKE_CURRENT_BINARY_DIR}/mo_file.stamp")

        # 1. Extract strings from C sources -> messages.po
        add_custom_command(
            OUTPUT ${PO_FILE}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            COMMAND ${GETTEXT_XGETTEXT_EXECUTABLE} --from-code=koi8-r ${SOURCES} -c -k_ -kN_ -o ${PO_FILE}
            COMMAND sed -i 's/charset=.*\\\\n/charset=koi8-r\\\\n/' ${PO_FILE}
            COMMAND iconv -f utf8 -t koi8-r  ${PO_FILE} -o tmppofile
            COMMAND "${CMAKE_COMMAND}" -E rename tmppofile "${PO_FILE}"
            DEPENDS ${SOURCES}
            COMMENT "Extracting translatable strings to ${PO_FILE}"
        )

        # 2. Merge or create ru.po from messages.po
        add_custom_command(
            OUTPUT "${RU_STAMP}"
            COMMAND sh -c "[ -f \"${RU_FILE}\" ] && \"${GETTEXT_MSGMERGE_EXECUTABLE}\" -UiF \"${RU_FILE}\" \"${PO_FILE}\" || \"${CMAKE_COMMAND}\" -E copy \"${PO_FILE}\" \"${RU_FILE}\""
            COMMAND "${CMAKE_COMMAND}" -E touch "${RU_FILE}"
            COMMAND "${CMAKE_COMMAND}" -E touch "${RU_STAMP}"
            DEPENDS "${PO_FILE}"
            COMMENT "Updating ${RU_FILE}"
            VERBATIM
        )

        # 3. Compile ru.po -> usefull_macros.mo
        add_custom_command(
            OUTPUT "${MO_STAMP}"
            COMMAND "${GETTEXT_MSGFMT_EXECUTABLE}" "${RU_FILE}" -o "${MO_FILE}"
            COMMAND "${CMAKE_COMMAND}" -E touch "${MO_STAMP}"
            DEPENDS "${RU_STAMP}" "${RU_FILE}"
            COMMENT "Compiling ${MO_FILE}"
            VERBATIM
        )

        # 4. Single phony target driving the file chain
        add_custom_target(translations ALL
            DEPENDS "${MO_STAMP}"
        )
        add_dependencies(${PROJ} translations)
    else() # install .mo file
        set(MO_FILE "${LCPATH}/LC_MESSAGES/${PROJECT_NAME}.mo")
        install(FILES ${MO_FILE} DESTINATION "${LOCALEDIR}/ru/LC_MESSAGES")
    endif()
endif()

# EXAMPLES
if(EXAMPLES)
    add_subdirectory(examples)
endif()
