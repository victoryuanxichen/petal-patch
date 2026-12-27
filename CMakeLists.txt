cmake_minimum_required(VERSION 3.16)
project(PetalPatch VERSION 1.2.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra)

if(WIN32)
  enable_language(RC)
  add_executable(PetalPatch WIN32 src/main.cpp src/board.cpp src/art.cpp src/sound.cpp src/synth.cpp src/store.cpp res/app.rc)
  target_compile_definitions(PetalPatch PRIVATE UNICODE _UNICODE _WIN32_WINNT=0x0A00)
  target_link_libraries(PetalPatch gdiplus winmm comctl32 dwmapi shell32)
  # Everything in one file: no runtime DLLs to ship.
  target_link_options(PetalPatch PRIVATE -municode -static -s)
endif()

enable_testing()
add_executable(board_test tests/board_test.cpp src/board.cpp)
add_test(NAME board COMMAND board_test)
