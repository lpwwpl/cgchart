#----------------------------------------------------------------
# Generated CMake target import file for configuration "RelWithDebInfo".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "qwt::qwt" for configuration "RelWithDebInfo"
set_property(TARGET qwt::qwt APPEND PROPERTY IMPORTED_CONFIGURATIONS RELWITHDEBINFO)
set_target_properties(qwt::qwt PROPERTIES
  IMPORTED_IMPLIB_RELWITHDEBINFO "${_IMPORT_PREFIX}/lib/qwt.lib"
  IMPORTED_LOCATION_RELWITHDEBINFO "${_IMPORT_PREFIX}/bin/qwt.dll"
  )

list(APPEND _cmake_import_check_targets qwt::qwt )
list(APPEND _cmake_import_check_files_for_qwt::qwt "${_IMPORT_PREFIX}/lib/qwt.lib" "${_IMPORT_PREFIX}/bin/qwt.dll" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
