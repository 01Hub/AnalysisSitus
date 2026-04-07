add_definitions (-DUSE_VTK)

# set(VTK_DIR "" CACHE "" INTERNAL FORCE)

ASITUS_FIND_PRODUCT_DIR(${3RDPARTY_DIR} "vtk" VTK_PRODUCT_DIR)

set(VTK_DIR "${3RDPARTY_DIR}/${VTK_PRODUCT_DIR}/lib/cmake/vtk-9.5")

message(STATUS "VTK_DIR : ${VTK_DIR}")

find_package(VTK ${VTK_VERSION})

find_package(VTK REQUIRED COMPONENTS CommonCore)

# Retrieve path to VTK dynamic libraries 
get_target_property(VTK_BIN_DIR VTK::CommonCore IMPORTED_LOCATION_RELEASE)

if (VTK_BIN_DIR)
  get_filename_component(3RDPARTY_vtk_DLL_DIR "${VTK_BIN_DIR}" DIRECTORY)

  # VTK installs Release and Debug libraries to the same directory
  set(3RDPARTY_vtk_DLL_DIR_DEBUG "${3RDPARTY_vtk_DLL_DIR}")

  message(STATUS "VTK_BIN_DIR : ${VTK_BIN_DIR}")
  message(STATUS "{VTK_VERSION} : ${VTK_VERSION}")
  
endif()

if (NOT BUILD_ALGO_ONLY)
  set (LIBS "")

  set (COMPONENTS_TO_INSTALL
         CommonCore
         CommonColor
         CommonComputationalGeometry
         CommonDataModel
         CommonExecutionModel
         CommonMath
         CommonTransforms
         CommonMisc
         CommonSystem
         ChartsCore
         DICOMParser
         DomainsChemistry 
         FiltersCore
         FiltersCellGrid
         FiltersExtraction
         FiltersHyperTree
         FiltersHybrid
         FiltersGeneral
         FiltersGeometry
         FiltersImaging
         FiltersModeling
         FiltersParallel
         FiltersReduction
         FiltersSources
         FiltersStatistics
         FiltersVerdict
         FiltersTexture
         GUISupportQt
         IOCore
         IOCellGrid
         IOGeometry
         IOExport
         IOExportGL2PS
         IOImage
         IOLegacy
         IOXML
         IOXMLParser
         ImagingCore
         ImagingColor
         ImagingGeneral
         ImagingHybrid
         ImagingSources
         InteractionStyle
         InteractionWidgets
         InfovisCore
         InfovisLayout
         ParallelCore
         ParallelDIY
         RenderingAnnotation
         RenderingCore
         RenderingContext2D
         RenderingContextOpenGL2
         RenderingOpenGL2
         RenderingGL2PSOpenGL2
         RenderingLabel
         RenderingUI
         RenderingFreeType
         RenderingHyperTreeGrid
         RenderingVtkJS
         RenderingSceneGraph
         ViewsCore
         ViewsContext2D
         ViewsInfovis
         vtksys
         gl2ps
         glad
         loguru
         token
         doubleconversion
         png
         zlib
         kissfft
         pugixml
         metaio
         fmt
         tiff
         jpeg
         freetype
         jsoncpp
         lz4
         verdict
         lzma
         expat)

  foreach (module ${COMPONENTS_TO_INSTALL})
      set (target_name VTK::${module})
      
      if (TARGET ${target_name})
          get_target_property(lib_path ${target_name} IMPORTED_LOCATION_RELEASE)
          get_filename_component(lib_full_name "${lib_path}" NAME)
          
          string(REGEX REPLACE "\\.(dll|so).*$" "" lib_name_clean "${lib_full_name}")

          list(APPEND LIBS "${lib_name_clean}$<$<CONFIG:Debug>:d>")
      endif()
  endforeach()

  ASITUS_INSTALL_3RDPARTY (LIBS "vtk" "" "1")
endif()
