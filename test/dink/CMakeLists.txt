cmake_minimum_required(VERSION 3.16)
project(dink_tests C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(FetchContent)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.17.0
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

get_filename_component(DINK_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
# The runner's tests and the board rules are proven on the probe board, so
# everything built here carries it.
set(DINK_PROBE_BOARD ON CACHE BOOL "Include the probe board" FORCE)
add_subdirectory(${DINK_REPO_ROOT}/tools/dink/simulator dink-sim)

find_package(Python3 COMPONENTS Interpreter REQUIRED)

enable_testing()
include(GoogleTest)

# Tests write their images into the build directory, never into the tree.
function(dink_test name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE dink_sim_core GTest::gtest_main)
  target_compile_options(${name} PRIVATE -Wall -Wextra -pedantic)
  gtest_discover_tests(${name} WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
endfunction()

dink_test(dink_chain_test ChainTest.cpp)
dink_test(dink_png_test PngTest.cpp)
dink_test(dink_tokens_test TokensTest.cpp)
dink_test(dink_canvas_test CanvasTest.cpp)
dink_test(dink_basics_test BasicsTest.cpp)
dink_test(dink_compose_test ComposeTest.cpp)
dink_test(dink_runner_test RunnerTest.cpp)
dink_test(dink_board_rules_test BoardRulesTest.cpp)
dink_test(dink_dataset_test DatasetTest.cpp)
dink_test(dink_components_test ComponentsTest.cpp)
dink_test(dink_gallery_test GalleryTest.cpp)
dink_test(dink_home_test HomeTest.cpp)
dink_test(dink_library_test LibraryTest.cpp)
dink_test(dink_reading_page_test ReadingPageTest.cpp)
dink_test(dink_reader_chrome_test ReaderChromeTest.cpp)
dink_test(dink_text_sheet_test TextSheetTest.cpp)
dink_test(dink_quick_panel_test QuickPanelTest.cpp)
dink_test(dink_book_sheet_test BookSheetTest.cpp)
dink_test(dink_settings_test SettingsTest.cpp)
dink_test(dink_system_screens_test SystemScreensTest.cpp)
dink_test(dink_smooth_test SmoothTest.cpp)
dink_test(dink_window_input_test WindowInputTest.cpp)
dink_test(dink_completeness_test CompletenessTest.cpp)

# The runner's tests start the simulator and the font option script.
add_dependencies(dink_runner_test dink-sim)
target_compile_definitions(dink_runner_test PRIVATE
  "DINK_SIM_PATH=\"$<TARGET_FILE:dink-sim>\""
  "DINK_PYTHON_PATH=\"${Python3_EXECUTABLE}\""
)
add_dependencies(dink_gallery_test dink-sim)
target_compile_definitions(dink_gallery_test PRIVATE "DINK_SIM_PATH=\"$<TARGET_FILE:dink-sim>\"")
add_dependencies(dink_completeness_test dink-sim)
target_compile_definitions(dink_completeness_test PRIVATE "DINK_SIM_PATH=\"$<TARGET_FILE:dink-sim>\"")
add_dependencies(dink_window_input_test dink-sim)
target_compile_definitions(dink_window_input_test PRIVATE "DINK_SIM_PATH=\"$<TARGET_FILE:dink-sim>\"")
# What the window command answers without SDL2 is tested only where the
# simulator was built without it.
get_directory_property(DINK_HAVE_SDL2 DIRECTORY ${DINK_REPO_ROOT}/tools/dink/simulator DEFINITION DINK_HAVE_SDL2)
if(DINK_HAVE_SDL2)
  target_compile_definitions(dink_window_input_test PRIVATE DINK_HAVE_SDL2=1)
endif()

add_test(
  NAME dink-source-rules
  COMMAND ${Python3_EXECUTABLE} test/dink/lint/source_rules.py --root ${DINK_REPO_ROOT}
  WORKING_DIRECTORY ${DINK_REPO_ROOT}
)
add_test(
  NAME dink-source-rules-unit
  COMMAND ${Python3_EXECUTABLE} -m unittest discover -s test/dink/lint -p "test_*.py"
  WORKING_DIRECTORY ${DINK_REPO_ROOT}
)
set_tests_properties(dink-source-rules dink-source-rules-unit PROPERTIES TIMEOUT 300)

# The host build takes its font options from platformio.ini; this asks
# PlatformIO what the firmware environment really builds with.
add_test(
  NAME dink-font-options
  COMMAND bash -c "source tools/dink/env.sh && dink_pio project config --json-output > '${CMAKE_BINARY_DIR}/project-config.json' && python tools/dink/simulator/font_options.py --ini platformio.ini --env metalio_eink4_plus --compare '${CMAKE_BINARY_DIR}/project-config.json'"
  WORKING_DIRECTORY ${DINK_REPO_ROOT}
)
set_tests_properties(dink-font-options PROPERTIES TIMEOUT 600)

# The committed board images against a fresh render. It deletes and rewrites
# build/dink/boards/, so it never runs beside another test.
add_test(
  NAME dink-boards-check
  COMMAND bash tools/dink/boards --check --no-build
  WORKING_DIRECTORY ${DINK_REPO_ROOT}
)
set_tests_properties(dink-boards-check PROPERTIES
  ENVIRONMENT "DINK_SIM=$<TARGET_FILE:dink-sim>"
  RUN_SERIAL TRUE
  TIMEOUT 900
)
