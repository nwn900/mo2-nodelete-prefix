# Expose the MO2 uibase headers as an interface target.
#
# Inputs:
#   MO2_UIBASE_PATH - root of a modorganizer-uibase checkout/extract. It may use
#                     either the legacy layout (<root>/src/imoinfo.h) or the
#                     newer layout (<root>/include/uibase/imoinfo.h).
#   MO2_SDK_DIR     - alternative name for a folder with the same layouts.
#
# Targets:
#   NoDeleteMo2::uibase      - include dirs for the uibase headers.
#   NoDeleteMo2::uibase_impl - optional uibase import library. When neither
#                              UIBASE_IMPORT_LIB nor UIBASE_STUB_IMPORT_LIB is
#                              supplied, the plugin links its own small
#                              VersionInfo implementation instead.

set(_uibase_root "${MO2_UIBASE_PATH}")
if(NOT _uibase_root)
  set(_uibase_root "${MO2_SDK_DIR}")
endif()

if(NOT _uibase_root)
  message(FATAL_ERROR
    "MO2 uibase headers not found. Pass -DMO2_UIBASE_PATH=<uibase root> or "
    "-DMO2_SDK_DIR=<folder with src/imoinfo.h or include/uibase/imoinfo.h>.")
endif()

set(_uibase_include_dirs "")
if(EXISTS "${_uibase_root}/include/uibase/imoinfo.h")
  list(APPEND _uibase_include_dirs
    "${_uibase_root}/include"
    "${_uibase_root}/include/uibase")
elseif(EXISTS "${_uibase_root}/src/imoinfo.h")
  list(APPEND _uibase_include_dirs "${_uibase_root}/src")
  foreach(_sub formatters game_features)
    if(EXISTS "${_uibase_root}/src/${_sub}")
      list(APPEND _uibase_include_dirs "${_uibase_root}/src/${_sub}")
    endif()
  endforeach()
else()
  message(FATAL_ERROR
    "uibase headers not found under ${_uibase_root}. Expected "
    "src/imoinfo.h or include/uibase/imoinfo.h.")
endif()

if(NOT TARGET NoDeleteMo2::uibase)
  add_library(NoDeleteMo2::uibase INTERFACE IMPORTED)
  target_include_directories(NoDeleteMo2::uibase INTERFACE ${_uibase_include_dirs})
endif()

if(NOT TARGET NoDeleteMo2::uibase_impl)
  add_library(NoDeleteMo2::uibase_impl INTERFACE IMPORTED)
  if(UIBASE_IMPORT_LIB)
    target_link_libraries(NoDeleteMo2::uibase_impl INTERFACE "${UIBASE_IMPORT_LIB}")
  elseif(UIBASE_STUB_IMPORT_LIB)
    target_link_libraries(NoDeleteMo2::uibase_impl INTERFACE "${UIBASE_STUB_IMPORT_LIB}")
  endif()
endif()
