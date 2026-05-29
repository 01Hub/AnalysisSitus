project(cmdTest)

#------------------------------------------------------------------------------
# Configure includes
#------------------------------------------------------------------------------

INCLUDE_EIGEN()

#------------------------------------------------------------------------------
# Create library
#------------------------------------------------------------------------------

GRAB_SOURCES()

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES})

#------------------------------------------------------------------------------
# Dependencies
#------------------------------------------------------------------------------

LINK_TO(
  cmdEngine
  asiTcl
  asiAlgo
  asiActiveData
  asiAsm
  asiData
  asiVisu
  asiEngine
  asiUI
  asiTestEngine
)

LINK_MOBIUS(
  mobiusCore
  mobiusPoly
)

LINK_OCCT()

#------------------------------------------------------------------------------
# Installation
#------------------------------------------------------------------------------

INSTALL_PROJECT()

if (NOT BUILD_ALGO_ONLY)
  install (DIRECTORY ${ASI_TCL_SCRIPTS} CONFIGURATIONS Release        DESTINATION bin)
  install (DIRECTORY ${ASI_TCL_SCRIPTS} CONFIGURATIONS RelWithDebInfo DESTINATION bini)
  install (DIRECTORY ${ASI_TCL_SCRIPTS} CONFIGURATIONS Debug          DESTINATION bind)
endif()
