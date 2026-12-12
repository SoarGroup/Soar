# TclSoarLib — embeds a Tcl interpreter inside Soar, loaded at runtime
# via the Register_Library / sml_InitLibrary interface.
#
# This is separate from the SWIG Tcl bindings (Tcl_sml_ClientInterface),
# which expose the SML API to Tcl scripts. TclSoarLib does the reverse:
# it lets Soar source Tcl scripts and use Tcl as an extension language.

option(TCLSOARLIB "Build TclSoarLib (Tcl interpreter embedded in Soar)" OFF)

if(NOT TCLSOARLIB)
  return()
endif()

message(STATUS "Soar: Building TclSoarLib")

# Find Tcl 9.x or 8.6 (CMake's FindTCL only searches up to tcl8.6 and can miss Homebrew Tcl 9.x).
# Check explicit CMAKE_PREFIX_PATH / TCL_ROOT first so macOS SDK Tcl 8.5 never shadows Homebrew tcl-tk.
find_library(SOAR_PREFIX_TCL_LIBRARY
  NAMES tcl9.3 tcl93 tcl9.2 tcl92 tcl9.1 tcl91 tcl9.0 tcl90 tcl8.6 tcl86t tcl86
  HINTS ${TCL_ROOT} ENV TCL_ROOT
  PATH_SUFFIXES lib
  NO_CMAKE_SYSTEM_PATH
  NO_SYSTEM_ENVIRONMENT_PATH
)
find_path(SOAR_PREFIX_TCL_INCLUDE_PATH
  NAMES tcl.h
  HINTS ${TCL_ROOT} ENV TCL_ROOT
  PATH_SUFFIXES include/tcl-tk include/tcl9.3 include/tcl9.2 include/tcl9.1 include/tcl9.0 include/tcl8.6 include
  NO_CMAKE_SYSTEM_PATH
  NO_SYSTEM_ENVIRONMENT_PATH
)
if(SOAR_PREFIX_TCL_LIBRARY AND SOAR_PREFIX_TCL_INCLUDE_PATH)
  set(TCL_LIBRARY "${SOAR_PREFIX_TCL_LIBRARY}")
  set(TCL_INCLUDE_PATH "${SOAR_PREFIX_TCL_INCLUDE_PATH}")
  set(TCL_FOUND TRUE)
else()
  find_package(TCL QUIET)
  if(NOT TCL_FOUND)
    find_library(TCL_LIBRARY NAMES tcl9.3 tcl93 tcl9.2 tcl92 tcl9.1 tcl91 tcl9.0 tcl90 tcl8.6 tcl86t tcl86 PATH_SUFFIXES lib)
    find_path(TCL_INCLUDE_PATH NAMES tcl.h PATH_SUFFIXES include/tcl-tk include/tcl9.3 include/tcl9.2 include/tcl9.1 include/tcl9.0 include/tcl8.6 include)
    if(TCL_LIBRARY AND TCL_INCLUDE_PATH)
      set(TCL_FOUND TRUE)
    endif()
  endif()
endif()
if(NOT TCL_FOUND)
    message(FATAL_ERROR "Could not find Tcl development files (TCL_LIBRARY and TCL_INCLUDE_PATH). "
        "Set CMAKE_PREFIX_PATH or TCL_ROOT to help CMake find your Tcl installation.")
endif()

add_library(tclsoarlib MODULE
  src/main.cpp
  src/TclSoarLib.cpp
)

target_include_directories(tclsoarlib PRIVATE
  ${TCL_INCLUDE_PATH}
  ${CMAKE_CURRENT_SOURCE_DIR}/../Core/ElementXML/src
  ${CMAKE_CURRENT_SOURCE_DIR}/../Core/shared
  ${CMAKE_BINARY_DIR}/Core/shared
)

target_link_libraries(tclsoarlib PRIVATE soar_lib ${TCL_LIBRARY})

# On Windows, _USRDLL makes Export.h resolve EXPORT to __declspec(dllexport)
if(WIN32)
  target_compile_definitions(tclsoarlib PRIVATE _USRDLL)
  set_target_properties(tclsoarlib PROPERTIES PREFIX "")
  target_link_libraries(tclsoarlib PRIVATE advapi32)
endif()

if(APPLE)
  set_target_properties(tclsoarlib PROPERTIES
    SUFFIX ".dylib"
    INSTALL_RPATH "@loader_path"
  )
elseif(UNIX)
  set_target_properties(tclsoarlib PROPERTIES
    SUFFIX ".so"
    INSTALL_RPATH "$ORIGIN"
  )
endif()

# Suppress warnings in Tcl-generated code
target_compile_options(tclsoarlib PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-w>
  $<$<CXX_COMPILER_ID:MSVC>:/w>
)

# Install the module: on Windows, tclsoarlib.dll goes in bin/ alongside Soar.dll;
# on Unix, libtclsoarlib.{so,dylib} goes in lib/.
# tclsoarlib is a MODULE, so CMake uses LIBRARY DESTINATION on all platforms.
if(WIN32)
  install(TARGETS tclsoarlib LIBRARY DESTINATION ${CMAKE_INSTALL_BINDIR})
else()
  install(TARGETS tclsoarlib LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
endif()

# Copy Tcl support scripts to out/tcl so runtime embedded Tcl works from out/
file(GLOB _tcl_support_files
     "${CMAKE_CURRENT_SOURCE_DIR}/tcl/*.tcl"
     "${CMAKE_CURRENT_SOURCE_DIR}/tcl/*.soar"
     "${CMAKE_CURRENT_SOURCE_DIR}/tcl/tclIndex")
file(COPY ${_tcl_support_files} DESTINATION "${SOAR_OUT_DIR}/tcl")

# Install Tcl support scripts
install(DIRECTORY tcl/
  DESTINATION tcl
  FILES_MATCHING
    PATTERN "*.tcl"
    PATTERN "*.soar"
    PATTERN "tclIndex"
)
