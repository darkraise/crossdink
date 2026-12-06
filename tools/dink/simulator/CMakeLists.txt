cmake_minimum_required(VERSION 3.16)
project(dink_simulator C CXX)

# Crossdink's views are valid C++17; the host compiles them as C++20, as the
# upstream host tests are compiled.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

get_filename_component(DINK_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(DINK_UI_LIB ${DINK_REPO_ROOT}/freeink-sdk/libs/ui/FreeInkUI)
set(DINK_FONT_LIB ${DINK_REPO_ROOT}/freeink-sdk/libs/font/FreeInkFont)
set(DINK_MINIZ ${DINK_REPO_ROOT}/lib/miniz/third_party)

# The font engine is compiled with the options the firmware environment sets,
# so a glyph is rasterised here as it is on the device.
find_package(Python3 COMPONENTS Interpreter REQUIRED)
execute_process(
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/font_options.py
          --ini ${DINK_REPO_ROOT}/platformio.ini --env metalio_eink4_plus
  OUTPUT_VARIABLE DINK_FONT_OPTIONS_TEXT
  RESULT_VARIABLE DINK_FONT_OPTIONS_RESULT
)
if(NOT DINK_FONT_OPTIONS_RESULT EQUAL 0)
  message(FATAL_ERROR "font_options.py failed: ${DINK_FONT_OPTIONS_RESULT}")
endif()
string(REPLACE "\r" "" DINK_FONT_OPTIONS_TEXT "${DINK_FONT_OPTIONS_TEXT}")
string(STRIP "${DINK_FONT_OPTIONS_TEXT}" DINK_FONT_OPTIONS_TEXT)
string(REPLACE "\n" ";" DINK_FONT_OPTIONS "${DINK_FONT_OPTIONS_TEXT}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${DINK_REPO_ROOT}/platformio.ini ${CMAKE_CURRENT_LIST_DIR}/font_options.py)

file(GLOB_RECURSE DINK_VIEW_SOURCES CONFIGURE_DEPENDS ${DINK_REPO_ROOT}/src/dink/*.cpp)
file(GLOB DINK_SIMULATOR_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/*.cpp)
# main() and the SDL2 window belong to the dink-sim executable alone: the test
# executables link this library ahead of GoogleTest's main().
list(FILTER DINK_SIMULATOR_SOURCES EXCLUDE REGEX "/(main|Window)\\.cpp$")
file(GLOB DINK_BOARD_SOURCES CONFIGURE_DEPENDS
  ${DINK_REPO_ROOT}/test/dink/catalogue/*.cpp
  ${DINK_REPO_ROOT}/test/dink/dataset/*.cpp)
set(DINK_OWN_SOURCES ${DINK_VIEW_SOURCES} ${DINK_SIMULATOR_SOURCES} ${DINK_BOARD_SOURCES})

file(GLOB DINK_FREETYPE_SOURCES ${DINK_FONT_LIB}/src/freetype/ft_*.c)
set(DINK_SDK_SOURCES
  ${DINK_UI_LIB}/src/FreeInkUI.cpp
  ${DINK_FONT_LIB}/src/FtFont.cpp
  # FtFont.cpp calls into both for ligatures and kerning.
  ${DINK_FONT_LIB}/src/Gsub.cpp
  ${DINK_FONT_LIB}/src/Gpos.cpp
  ${DINK_FONT_LIB}/src/FontAlloc.c
  ${DINK_FREETYPE_SOURCES}
)
# miniz.c is compiled directly: lib/miniz/src/MinizConfig.h turns deflate off.
set(DINK_MINIZ_SOURCES ${DINK_MINIZ}/miniz.c)

add_library(dink_sim_core STATIC ${DINK_OWN_SOURCES} ${DINK_SDK_SOURCES} ${DINK_MINIZ_SOURCES})
target_include_directories(dink_sim_core PUBLIC
  ${CMAKE_CURRENT_LIST_DIR}
  ${DINK_REPO_ROOT}/src
  ${DINK_REPO_ROOT}/test/dink
)
target_include_directories(dink_sim_core SYSTEM PUBLIC
  ${DINK_UI_LIB}/include
  ${DINK_FONT_LIB}/include
)
target_include_directories(dink_sim_core SYSTEM PRIVATE
  ${DINK_FONT_LIB}/third_party/freetype/include
  ${DINK_FONT_LIB}/third_party/stb
  ${DINK_MINIZ}
)
target_compile_definitions(dink_sim_core PUBLIC
  FREEINK_UI_GRAY16=1
  ${DINK_FONT_OPTIONS}
  "DINK_REPO_ROOT=\"${DINK_REPO_ROOT}\""
)
set(DINK_WARNINGS -Wall -Wextra -pedantic)
set_source_files_properties(${DINK_OWN_SOURCES} PROPERTIES COMPILE_OPTIONS "${DINK_WARNINGS}")
set_source_files_properties(${DINK_SDK_SOURCES} ${DINK_MINIZ_SOURCES} PROPERTIES COMPILE_OPTIONS "-w")
# One archive reader and writer over memory; no file, clock or zlib-named API.
set(DINK_MINIZ_DEFINITIONS MINIZ_NO_STDIO MINIZ_NO_TIME MINIZ_NO_ARCHIVE_APIS MINIZ_NO_ZLIB_COMPATIBLE_NAMES)
set_source_files_properties(${DINK_MINIZ_SOURCES} ${CMAKE_CURRENT_LIST_DIR}/Png.cpp
  PROPERTIES COMPILE_DEFINITIONS "${DINK_MINIZ_DEFINITIONS}")

find_package(Threads REQUIRED)
target_link_libraries(dink_sim_core PUBLIC Threads::Threads)
if(UNIX)
  target_link_libraries(dink_sim_core PUBLIC m)
endif()

# The probe board exists for the runner's own tests; the simulator the owner
# looks at never carries it.
option(DINK_PROBE_BOARD "Include the probe board" OFF)
if(DINK_PROBE_BOARD)
  target_compile_definitions(dink_sim_core PUBLIC DINK_PROBE_BOARD=1)
endif()

# dink-sim font-options prints each flag's value as the compiler saw it; only
# the names come from here. Written only on a change, so a configure run does
# not rebuild main.cpp.
set(DINK_FONT_OPTION_NAMES "")
foreach(DINK_FONT_OPTION IN LISTS DINK_FONT_OPTIONS)
  string(REGEX REPLACE "=.*$" "" DINK_FONT_OPTION_NAME "${DINK_FONT_OPTION}")
  string(APPEND DINK_FONT_OPTION_NAMES "DINK_FONT_OPTION(${DINK_FONT_OPTION_NAME})\n")
endforeach()
set(DINK_GENERATED ${CMAKE_CURRENT_BINARY_DIR}/generated)
set(DINK_FONT_OPTION_FILE ${DINK_GENERATED}/FontOptionNames.inc)
set(DINK_FONT_OPTION_NAMES_NOW "<none>")
if(EXISTS ${DINK_FONT_OPTION_FILE})
  file(READ ${DINK_FONT_OPTION_FILE} DINK_FONT_OPTION_NAMES_NOW)
endif()
if(NOT "${DINK_FONT_OPTION_NAMES_NOW}" STREQUAL "${DINK_FONT_OPTION_NAMES}")
  file(WRITE ${DINK_FONT_OPTION_FILE} "${DINK_FONT_OPTION_NAMES}")
endif()

add_executable(dink-sim ${CMAKE_CURRENT_LIST_DIR}/main.cpp)
target_link_libraries(dink-sim PRIVATE dink_sim_core)
target_include_directories(dink-sim PRIVATE ${DINK_GENERATED})
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/main.cpp PROPERTIES COMPILE_OPTIONS "${DINK_WARNINGS}")

# The window needs SDL2. Without it dink-sim still renders, and its window
# command says how to get the library.
find_package(SDL2 QUIET)
if(SDL2_FOUND)
  set(DINK_HAVE_SDL2 ON)
  target_sources(dink-sim PRIVATE ${CMAKE_CURRENT_LIST_DIR}/Window.cpp)
  set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/Window.cpp PROPERTIES COMPILE_OPTIONS "${DINK_WARNINGS}")
  target_compile_definitions(dink-sim PRIVATE DINK_HAVE_SDL2=1)
  if(TARGET SDL2::SDL2)
    target_link_libraries(dink-sim PRIVATE SDL2::SDL2)
  else()
    target_include_directories(dink-sim SYSTEM PRIVATE ${SDL2_INCLUDE_DIRS})
    target_link_libraries(dink-sim PRIVATE ${SDL2_LIBRARIES})
  endif()
else()
  set(DINK_HAVE_SDL2 OFF)
endif()
