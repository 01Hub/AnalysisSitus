add_definitions (-DUSE_VTK)

# set(VTK_DIR "" CACHE "" INTERNAL FORCE)

ASITUS_FIND_PRODUCT_DIR(${3RDPARTY_DIR} "vtk" VTK_PRODUCT_DIR)

set(VTK_DIR "${3RDPARTY_DIR}/${VTK_PRODUCT_DIR}/lib/cmake/vtk-9.5")

message(STATUS "VTK_DIR : ${VTK_DIR}")

find_package(VTK ${VTK_VERSION})

find_package(VTK REQUIRED COMPONENTS CommonCore)

# Retrieve path to VTK dynamic libraries 
get_target_property(VTK_BIN_DIR VTK::CommonCore IMPORTED_LOCATION_RELEASE)

if(VTK_BIN_DIR)
  get_filename_component(3RDPARTY_vtk_DLL_DIR "${VTK_BIN_DIR}" DIRECTORY)
  # VTK installs Release and Debug libraries to the same directory
  set(3RDPARTY_vtk_DLL_DIR_DEBUG "${3RDPARTY_vtk_DLL_DIR}")
  message(STATUS "VTK_BIN_DIR : ${VTK_BIN_DIR}")
endif()

# message(STATUS "VTK version: ${VTK_VERSION}")

# if (3RDPARTY_vtk_INCLUDE_DIR STREQUAL "")
#   message (STATUS "... VTK Include dir is not conventional")
#   list (REMOVE_ITEM 3RDPARTY_NOT_INCLUDED 3RDPARTY_vtk_INCLUDE_DIR)
#   set (3RDPARTY_vtk_INCLUDE_DIR ${3RDPARTY_vtk_DIR}/include/vtk CACHE FILEPATH "Non-conventional inc dir" FORCE)
# endif()

# -${3RDPARTY_vtk_VERSION}

# message (STATUS "... VTK Include dirs: ${3RDPARTY_vtk_INCLUDE_DIR}")
# message (STATUS "... VTK Library dirs: ${3RDPARTY_vtk_LIBRARY_DIR}")
# message (STATUS "... VTK Binary  dirs: ${3RDPARTY_vtk_DLL_DIR}")
# message (STATUS "... VTK Version     : ${3RDPARTY_vtk_VERSION}")

# string (REPLACE lib libd 3RDPARTY_vtk_LIBRARY_DIR_DEBUG ${3RDPARTY_vtk_LIBRARY_DIR})
# if (3RDPARTY_vtk_LIBRARY_DIR_DEBUG AND EXISTS "${3RDPARTY_vtk_LIBRARY_DIR_DEBUG}")
#   if (WIN32)
#     if (NOT EXISTS "${3RDPARTY_vtk_LIBRARY_DIR_DEBUG}/vtkCommonCore.lib")
#       set (3RDPARTY_vtk_LIBRARY_DIR_DEBUG "" CACHE INTERNAL "" FORCE)
#     endif()
#   else()
#     if (NOT EXISTS "${3RDPARTY_vtk_LIBRARY_DIR_DEBUG}/libvtkCommonCore.so")
#       set (3RDPARTY_vtk_LIBRARY_DIR_DEBUG "" CACHE INTERNAL "" FORCE)
#     endif()
#   endif()
# endif()

# if (WIN32)
#   string (REPLACE bin bind 3RDPARTY_vtk_DLL_DIR_DEBUG ${3RDPARTY_vtk_DLL_DIR})
#   if (3RDPARTY_vtk_DLL_DIR_DEBUG AND EXISTS "${3RDPARTY_vtk_DLL_DIR_DEBUG}")
#     if (NOT EXISTS "${3RDPARTY_vtk_DLL_DIR_DEBUG}/vtkCommonCore.dll")
#       set (3RDPARTY_vtk_DLL_DIR_DEBUG "" CACHE INTERNAL "" FORCE)
#     endif()
#   endif()
# endif()

# message (STATUS "... VTK Debug Library dirs: ${3RDPARTY_vtk_LIBRARY_DIR_DEBUG}")
# message (STATUS "... VTK Debug Binary  dirs: ${3RDPARTY_vtk_DLL_DIR_DEBUG}")

# #--------------------------------------------------------------------------
# # Installation
# #--------------------------------------------------------------------------

# set (LIBS
#   vtkChartsCore
#   vtkCommonComputationalGeometry
#   vtkCommonColor
#   vtkCommonCore
#   vtkCommonDataModel
#   vtkCommonExecutionModel
#   vtkCommonMath
#   vtkCommonMisc
#   vtkCommonSystem
#   vtkCommonTransforms
#   vtkFiltersCore
#   vtkFiltersExtraction
#   vtkFiltersGeneral
#   vtkFiltersGeometry
#   vtkFiltersHybrid
#   vtkFiltersImaging
#   vtkFiltersModeling
#   vtkFiltersParallel
#   vtkFiltersSources
#   vtkFiltersStatistics
#   vtkfreetype
#   vtkGUISupportQt
#   vtkglew
#   vtkImagingColor
#   vtkImagingCore
#   vtkImagingFourier
#   vtkImagingGeneral
#   vtkImagingHybrid
#   vtkImagingSources
#   vtkInteractionWidgets
#   vtkInteractionStyle
#   vtkInfovisCore
#   vtkInfovisLayout
#   vtkIOCore
#   vtkIOImage
#   vtkIOLegacy
#   vtkIOExport
#   vtkIOXML
#   vtkIOXMLParser
#   vtkexpat
#   vtkIOExportOpenGL2
#   vtkParallelCore
#   vtkRenderingAnnotation
#   vtkRenderingContext2D
#   vtkRenderingContextOpenGL2
#   vtkRenderingCore
#   vtkRenderingGL2PSOpenGL2
#   vtkRenderingFreeType
#   vtkRenderingLabel
#   vtkRenderingOpenGL2
#   vtkRenderingVolume
#   vtksys
#   vtkViewsContext2D
#   vtkViewsCore
#   vtkViewsInfovis
#   vtkzlib
#   vtklz4
#   vtkgl2ps
#   vtkpng
#   vtklibharu
#   vtkDICOMParser
#   vtkmetaio
#   vtktiff
#   vtkjpeg
#   vtklzma
#   vtkdoubleconversion
# )

# ASITUS_INSTALL_3RDPARTY (LIBS "vtk" "" "1")
