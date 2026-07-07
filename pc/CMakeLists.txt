cmake_minimum_required(VERSION 3.14)
project(vita2mic-pc CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../protocol)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

set(PC_SOURCES
  src/main.cpp
  src/receiver.cpp
  src/jitter_buffer.cpp
  src/resampler.cpp
  src/output.cpp
)

if(WIN32)
  list(APPEND PC_SOURCES src/output_wasapi.cpp)
elseif(APPLE)
  list(APPEND PC_SOURCES src/output_coreaudio.mm)
  set_source_files_properties(src/output_coreaudio.mm PROPERTIES
    COMPILE_FLAGS "-x objective-c++")
else()
  find_package(PkgConfig QUIET)
  if(PKG_CONFIG_FOUND)
    pkg_check_modules(PIPEWIRE QUIET libpipewire-0.3)
  endif()
  if(PIPEWIRE_FOUND)
    add_compile_definitions(V2M_HAVE_PIPEWIRE=1)
    list(APPEND PC_SOURCES src/output_pipewire.cpp)
    include_directories(${PIPEWIRE_INCLUDE_DIRS})
  else()
    message(WARNING "libpipewire-0.3 not found — building with NullOutput backend")
    list(APPEND PC_SOURCES src/output_null.cpp)
  endif()
endif()

add_executable(vita2mic-pc ${PC_SOURCES})

if(WIN32)
  target_link_libraries(vita2mic-pc ole32 uuid winmm)
elseif(APPLE)
  find_library(COREAUDIO_FRAMEWORK CoreAudio)
  find_library(AUDIOTOOLBOX_FRAMEWORK AudioToolbox)
  target_link_libraries(vita2mic-pc
    ${COREAUDIO_FRAMEWORK}
    ${AUDIOTOOLBOX_FRAMEWORK}
  )
elseif(PIPEWIRE_FOUND)
  target_link_libraries(vita2mic-pc ${PIPEWIRE_LIBRARIES})
  target_compile_options(vita2mic-pc PRIVATE ${PIPEWIRE_CFLAGS_OTHER})
endif()

if(UNIX AND NOT APPLE)
  target_link_libraries(vita2mic-pc pthread)
endif()

install(TARGETS vita2mic-pc RUNTIME DESTINATION bin)
