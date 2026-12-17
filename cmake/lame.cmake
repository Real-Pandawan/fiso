# LAME 3.100 MP3 encoder (LGPL-2.0-or-later), built from its official source release as a
# shared library: the LGPL lets users replace it, so it is never linked statically into FISO.
# Set FETCHCONTENT_SOURCE_DIR_LAME to an unpacked lame-3.100 folder to build offline.
include(FetchContent)
FetchContent_Declare(lame
  URL https://downloads.sourceforge.net/project/lame/lame/3.100/lame-3.100.tar.gz
  URL_HASH SHA256=ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_GetProperties(lame)
if(NOT lame_POPULATED)
  if(POLICY CMP0169)
    cmake_policy(SET CMP0169 OLD)  # FetchContent_Populate: LAME has no CMake project of its own
  endif()
  FetchContent_Populate(lame)
endif()

set(LAME_DIR ${lame_SOURCE_DIR})
set(LAME_SOURCES
  bitstream.c encoder.c fft.c gain_analysis.c id3tag.c lame.c mpglib_interface.c newmdct.c presets.c
  psymodel.c quantize.c quantize_pvt.c reservoir.c set_get.c tables.c takehiro.c util.c vbrquantize.c
  VbrTag.c version.c)
list(TRANSFORM LAME_SOURCES PREPEND ${LAME_DIR}/libmp3lame/)

# The configuration that LAME's configure script would write, for every platform FISO builds on.
set(LAME_CONFIG_DIR ${CMAKE_CURRENT_BINARY_DIR}/lame-config)
file(WRITE ${LAME_CONFIG_DIR}/config.h [=[
#ifndef FISO_LAME_CONFIG_H
#define FISO_LAME_CONFIG_H
#define STDC_HEADERS 1
#define HAVE_ERRNO_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STDINT_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_STRCHR 1
#define HAVE_MEMCPY 1
#define USE_FAST_LOG 1
#define PACKAGE "lame"
#define VERSION "3.100"
typedef float ieee754_float32_t;
#endif
]=])

add_library(mp3lame SHARED ${LAME_SOURCES})
target_include_directories(mp3lame PUBLIC ${LAME_DIR}/include PRIVATE ${LAME_CONFIG_DIR} ${LAME_DIR}/libmp3lame)
target_compile_definitions(mp3lame PRIVATE HAVE_CONFIG_H)
set_target_properties(mp3lame PROPERTIES
  C_VISIBILITY_PRESET default
  WINDOWS_EXPORT_ALL_SYMBOLS ON
  OUTPUT_NAME mp3lame
  # one folder for the fiso tool and the library, so the tool finds it at run time
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
  LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
if(MSVC)
  target_compile_options(mp3lame PRIVATE /W0)
  target_compile_definitions(mp3lame PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(mp3lame PRIVATE -w)
  if(NOT APPLE AND NOT WIN32)
    target_link_libraries(mp3lame PRIVATE m)
  endif()
endif()
