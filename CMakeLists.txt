cmake_minimum_required(VERSION 4.1.0..4.1.0)

set(CMAKE_CXX_FLAGS
  "-Wall \
   -Wextra \
   -Wunused-result \
   -fno-exceptions \
   -std=c++23 \
   -stdlib=libc++"
)

set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "d0edc3af-4c50-42ea-a356-e2862fe7a444")

project(gfx
  VERSION 0.1.0
  LANGUAGES CXX
)

set(CMAKE_COLOR_DIAGNOSTICS ON)
set(CMAKE_CXX_MODULE_STD ON)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(X11 REQUIRED)
find_package(SDL3 REQUIRED)

file(GLOB GFX_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(gfx)
target_sources(gfx
  PUBLIC
  FILE_SET gfx_public_modules TYPE CXX_MODULES
  FILES ${GFX_SOURCES}
)
target_link_libraries(gfx
  X11::xcb
  X11::xcb_shm
  X11::xcb_util
  X11::xcb_image
  SDL3::SDL3
)

file(GLOB BIN_SOURCES CONFIGURE_DEPENDS src/bin/*.cpp)
foreach (file ${BIN_SOURCES})
  cmake_path(GET file STEM target)
  add_executable(${target} ${file})
  target_link_libraries(${target} PRIVATE gfx)
endforeach()
