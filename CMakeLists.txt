cmake_minimum_required(VERSION 3.16)
project(NoDeletePrefix VERSION 1.1.0 LANGUAGES CXX)

# Two plugin binaries cover every MO2 release from 2.4.4 upwards:
#   BUILD_QT6=OFF -> Qt 5.15 / uibase 2.4.4  -> NoDeletePrefix-qt5.dll
#   BUILD_QT6=ON  -> Qt 6.5   / uibase 2.5.2 -> NoDeletePrefix-qt6.dll
# The Qt 6 binary is intentionally compiled against Qt 6.5 so it also loads in
# newer Qt 6 runtimes (2.5.2 uses Qt 6.7). Qt 5 and Qt 6 plugin ABIs are not
# interchangeable, so each MO2 family needs its matching DLL.

option(BUILD_QT6 "Build against Qt 6 (MO2 2.5.0+). OFF = Qt 5 (MO2 2.4.4)." ON)
option(NODELETE_BUILD_TESTS "Build the unit tests and dialog host test." ON)

if(BUILD_QT6)
  set(_qt_major 6)
  set(_qt_package Qt6)
  set(_plugin_suffix "qt6")
  set(_default_cxx_standard 20)
  set(_default_uibase "${CMAKE_CURRENT_SOURCE_DIR}/third_party/uibase/2.5.2")
else()
  set(_qt_major 5)
  set(_qt_package Qt5)
  set(_plugin_suffix "qt5")
  set(_default_cxx_standard 17)
  set(_default_uibase "${CMAKE_CURRENT_SOURCE_DIR}/third_party/uibase/2.4.4")
endif()

set(CMAKE_AUTOMOC ON)
find_package(${_qt_package} REQUIRED COMPONENTS Core Gui Widgets)
set(_qt_core ${_qt_package}::Core)
set(_qt_gui ${_qt_package}::Gui)
set(_qt_widgets ${_qt_package}::Widgets)

set(NODELETE_CXX_STANDARD ${_default_cxx_standard} CACHE STRING
  "C++ standard for the plugin build (20 for Qt 6/uibase 2.5.2, 17 for Qt 5/uibase 2.4.4).")

if(NOT MO2_UIBASE_PATH AND NOT MO2_SDK_DIR)
  set(MO2_UIBASE_PATH "${_default_uibase}")
endif()

include(cmake/SelectMo2Sdk.cmake)

set(_missing_import_lib FALSE)
if(NOT UIBASE_IMPORT_LIB AND NOT UIBASE_STUB_IMPORT_LIB)
  set(_missing_import_lib TRUE)
endif()

# ---------------------------------------------------------------------------
# Plugin DLL
# ---------------------------------------------------------------------------

add_library(NoDeletePrefix SHARED
  src/modname_prefix.cpp
  src/modname_prefix.h
  src/nodelete_prefix_plugin.cpp
  src/nodelete_prefix_plugin.h
)

if(WIN32)
  target_sources(NoDeletePrefix PRIVATE src/version.rc)
endif()

if(_missing_import_lib)
  target_sources(NoDeletePrefix PRIVATE cmake/stub_versioninfo.cpp)
  target_compile_definitions(NoDeletePrefix PRIVATE _NODLL)
endif()

target_include_directories(NoDeletePrefix PRIVATE src)
target_link_libraries(NoDeletePrefix PRIVATE
  NoDeleteMo2::uibase
  NoDeleteMo2::uibase_impl
  ${_qt_core}
  ${_qt_gui}
  ${_qt_widgets}
)

set_target_properties(NoDeletePrefix PROPERTIES
  CXX_STANDARD ${NODELETE_CXX_STANDARD}
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
  PREFIX ""
  OUTPUT_NAME "NoDeletePrefix-${_plugin_suffix}"
)

if(WIN32)
  target_compile_definitions(NoDeletePrefix PRIVATE
    UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN
  )
endif()

if(MSVC)
  target_compile_options(NoDeletePrefix PRIVATE /W4)
  # Qt 5.15 headers need this shim when built with a current MSVC toolset.
  target_compile_options(NoDeletePrefix PRIVATE
    "SHELL:/FI\"${CMAKE_CURRENT_SOURCE_DIR}/cmake/msvc_stdext_compat.h\""
  )
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------

if(NODELETE_BUILD_TESTS)
  # Run the tests with scripts/test-all.ps1 (or scripts/build-all.ps1), which
  # set PATH, QT_QPA_PLATFORM=offscreen, and QT_PLUGIN_PATH for each Qt build.

  add_executable(nodelete_prefix_tests
    tests/prefix_tests.cpp
    src/modname_prefix.cpp
    src/modname_prefix.h
  )
  target_include_directories(nodelete_prefix_tests PRIVATE src)
  target_link_libraries(nodelete_prefix_tests PRIVATE ${_qt_core})
  set_target_properties(nodelete_prefix_tests PROPERTIES
    CXX_STANDARD ${NODELETE_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
  )
  if(MSVC)
    target_compile_options(nodelete_prefix_tests PRIVATE
      "SHELL:/FI\"${CMAKE_CURRENT_SOURCE_DIR}/cmake/msvc_stdext_compat.h\""
    )
  endif()

  # A small Qt Widgets host that loads the real plugin DLL with QPluginLoader
  # and drives a dialog matching MO2's SimpleInstallDialog control names.
  add_executable(nodelete_dialog_host
    tests/host/dialog_host.cpp
    tests/host/fake_simple_install_dialog.cpp
    tests/host/fake_simple_install_dialog.h
    tests/host/fake_fomod_installer_dialog.cpp
    tests/host/fake_fomod_installer_dialog.h
    tests/host/fake_manual_install_dialog.cpp
    tests/host/fake_manual_install_dialog.h
  )
  target_include_directories(nodelete_dialog_host PRIVATE src tests/host)
  target_link_libraries(nodelete_dialog_host PRIVATE
    NoDeleteMo2::uibase
    ${_qt_core}
    ${_qt_gui}
    ${_qt_widgets}
  )
  if(_missing_import_lib)
    target_compile_definitions(nodelete_dialog_host PRIVATE _NODLL)
  endif()
  set_target_properties(nodelete_dialog_host PROPERTIES
    CXX_STANDARD ${NODELETE_CXX_STANDARD}
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
  )
  if(MSVC)
    target_compile_options(nodelete_dialog_host PRIVATE
      "SHELL:/FI\"${CMAKE_CURRENT_SOURCE_DIR}/cmake/msvc_stdext_compat.h\""
    )
  endif()
endif()
