ASITUS_THIRDPARTY_PRODUCT("tcl" "" "tcl.h" "tcl86")

# TBB
set (INSTALL_TBB OFF CACHE INTERNAL "" FORCE)
if (USE_THREADING OR OpenCASCADE_WITH_TBB)
  set (INSTALL_TBB ON CACHE INTERNAL "" FORCE)

  ASITUS_THIRDPARTY_PRODUCT("tbb" "tbb" "tbb.h" "tbb")
  if (USE_THREADING)
    add_definitions (-DUSE_THREADING)
  endif()

  if (NOT 3RDPARTY_tbb_DLL_DIR)
    set(3RDPARTY_tbb_DLL_DIR ${3RDPARTY_tbb_DIR}/bin CACHE INTERNAL "" FORCE)
  endif()
  message(STATUS "TBB DLL directory: ${3RDPARTY_tbb_DLL_DIR}")
else()
  ASITUS_UNSET_3RDPARTY("tbb")
endif()

# Freetype
ASITUS_THIRDPARTY_PRODUCT("freetype" "" "ft2build.h" "freetype")

# Freeimage
ASITUS_THIRDPARTY_PRODUCT("freeimage" "" "FreeImage.h" "FreeImage")

#--------------------------------------------------------------------------
# Installation
#--------------------------------------------------------------------------

if (NOT BUILD_ALGO_ONLY)
  if (WIN32)
    install (FILES ${3RDPARTY_tcl_DIR}/bin/tcl86.dll CONFIGURATIONS Release        DESTINATION bin)
    install (FILES ${3RDPARTY_tcl_DIR}/bin/tcl86.dll CONFIGURATIONS RelWithDebInfo DESTINATION bini)
    install (FILES ${3RDPARTY_tcl_DIR}/bin/tcl86.dll CONFIGURATIONS Debug          DESTINATION bind)

    install (FILES ${3RDPARTY_tcl_DIR}/lib/tcl8.6/thread2.6.7/thread267.dll CONFIGURATIONS Release        DESTINATION bin)
    install (FILES ${3RDPARTY_tcl_DIR}/lib/tcl8.6/thread2.6.7/thread267.dll CONFIGURATIONS RelWithDebInfo DESTINATION bini)
    install (FILES ${3RDPARTY_tcl_DIR}/lib/tcl8.6/thread2.6.7/thread267.dll CONFIGURATIONS Debug          DESTINATION bind)

    install (FILES ${3RDPARTY_tcl_DIR}/lib/tcl8.6/init.tcl CONFIGURATIONS Release        DESTINATION bin/lib/tcl8.6)
    install (FILES ${3RDPARTY_tcl_DIR}/lib/tcl8.6/init.tcl CONFIGURATIONS RelWithDebInfo DESTINATION bini/lib/tcl8.6)
    install (FILES ${3RDPARTY_tcl_DIR}/lib/tcl8.6/init.tcl CONFIGURATIONS Debug          DESTINATION bind/lib/tcl8.6)

    install (FILES ${3RDPARTY_tcl_DIR}/bin/zlib1.dll CONFIGURATIONS Release        DESTINATION bin)
    install (FILES ${3RDPARTY_tcl_DIR}/bin/zlib1.dll CONFIGURATIONS RelWithDebInfo DESTINATION bini)
    install (FILES ${3RDPARTY_tcl_DIR}/bin/zlib1.dll CONFIGURATIONS Debug          DESTINATION bind)

    # Freetype
    install (FILES ${3RDPARTY_freetype_DIR}/bin/freetype.dll CONFIGURATIONS Release        DESTINATION bin)
    install (FILES ${3RDPARTY_freetype_DIR}/bin/freetype.dll CONFIGURATIONS RelWithDebInfo DESTINATION bini)
    install (FILES ${3RDPARTY_freetype_DIR}/bin/freetype.dll CONFIGURATIONS Debug          DESTINATION bind)

    # Freeimage
    install (FILES ${3RDPARTY_freeimage_DIR}/bin/FreeImage.dll CONFIGURATIONS Release        DESTINATION bin)
    install (FILES ${3RDPARTY_freeimage_DIR}/bin/FreeImage.dll CONFIGURATIONS RelWithDebInfo DESTINATION bini)
    install (FILES ${3RDPARTY_freeimage_DIR}/bin/FreeImage.dll CONFIGURATIONS Debug          DESTINATION bind)

    # TBB
    if (USE_THREADING)
      install (FILES ${3RDPARTY_tbb_DLL_DIR}/tbb12.dll       CONFIGURATIONS Release        DESTINATION bin)
      install (FILES ${3RDPARTY_tbb_DLL_DIR}/tbb12.dll       CONFIGURATIONS RelWithDebInfo DESTINATION bini)
      install (FILES ${3RDPARTY_tbb_DLL_DIR}/tbb12_debug.dll CONFIGURATIONS Debug          DESTINATION bind)
    endif()
  else()
    install (FILES ${3RDPARTY_tcl_LIBRARY_DIR}/libtcl8.6.so CONFIGURATIONS Release        DESTINATION bin)
    install (FILES ${3RDPARTY_tcl_LIBRARY_DIR}/libtcl8.6.so CONFIGURATIONS RelWithDebInfo DESTINATION bini)
    install (FILES ${3RDPARTY_tcl_LIBRARY_DIR}/libtcl8.6.so CONFIGURATIONS Debug          DESTINATION bind)
  endif()
endif()
