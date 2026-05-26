//-----------------------------------------------------------------------------
// Created on: 24 August 2017
//-----------------------------------------------------------------------------
// Copyright (c) 2017, Sergey Slyadnev
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are met:
//
//    * Redistributions of source code must retain the above copyright
//      notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above copyright
//      notice, this list of conditions and the following disclaimer in the
//      documentation and/or other materials provided with the distribution.
//    * Neither the name of the copyright holder(s) nor the
//      names of all contributors may be used to endorse or promote products
//      derived from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
// ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
// WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL THE AUTHORS OR CONTRIBUTORS BE LIABLE FOR ANY
// DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
// (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
// LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
// ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
// SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//-----------------------------------------------------------------------------

// Win-specific, goes first
#include <WinCheckOpenGlVersion.h>

// cmdEngine includes
#include <cmdEngine.h>

// asiUI includes
#include <asiUI_HistoryGraph.h>
#include <asiUI_InputEventFilter.h>

// asiEngine includes
#include <asiEngine_Part.h>

// asiVisu includes
#include <asiVisu_Utils.h>

// asiTcl includes
#include <asiTcl_PluginMacro.h>

// OCCT includes
#include <gp.hxx>
#include <gp_Dir.hxx>
#include <gp_XYZ.hxx>
#include <TCollection_AsciiString.hxx>

asiUI_InputEventFilter* pEventFilter = nullptr;

#define IsGui \
  !cmdEngine::cf.IsNull()

//-----------------------------------------------------------------------------

int ENGINE_Erase(const Handle(asiTcl_Interp)& interp,
                 int                          argc,
                 const char**                 argv)
{
  bool erasePart = (argc == 1);

  for ( int k = 1; k < argc; ++k )
  {
    // Find node
    Handle(ActAPI_INode) node = cmdEngine::model->FindNodeByName(argv[k]);
    //
    if ( node.IsNull() )
    {
      interp->GetProgress().SendLogMessage(LogErr(Normal) << "Cannot find topological object with name %1." << argv[k]);
      continue;
    }

    // Hide
    if ( IsGui )
    {
      if ( cmdEngine::cf->ViewerPart->PrsMgr()->IsPresented(node) )
      {
        cmdEngine::cf->ViewerPart->PrsMgr()->DeRenderPresentation(node);
      }
      else
        interp->GetProgress().SendLogMessage(LogErr(Normal) << "There is no presentable object with name %1." << argv[k]);
    }
  }

  if ( IsGui )
    if ( erasePart )
      cmdEngine::cf->ViewerPart->PrsMgr()->DeRenderPresentation( cmdEngine::model->GetPartNode() );

  // Repaint
  if ( IsGui )
    cmdEngine::cf->ViewerPart->Repaint();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_ShowHistory(const Handle(asiTcl_Interp)& interp,
                       int                          argc,
                       const char**                 argv)
{
  if ( (argc != 1) && (argc != 2) )
  {
    return interp->ErrorOnWrongArgs(argv[0]);
  }

  const bool withEdges = interp->HasKeyword(argc, argv, "withEdges");

  // Get Part Node and its history (from naming)
  Handle(asiData_PartNode) part_n = cmdEngine::model->GetPartNode();
  Handle(asiAlgo_Naming)   naming = part_n->GetNaming();
  //
  if ( naming.IsNull() || naming->GetHistory().IsNull() )
  {
    interp->GetProgress().SendLogMessage(LogErr(Normal) << "History is not initialized.");
    return TCL_OK;
  }

  // Visualize history in graph view
  asiUI_HistoryGraph*
    pGraph = new asiUI_HistoryGraph( cmdEngine::model,
                                     naming,
                                     withEdges,
                                     interp->GetProgress(),
                                     interp->GetPlotter() );
  //
  pGraph->Render();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_Show(const Handle(asiTcl_Interp)& interp,
                int                          argc,
                const char**                 argv)
{
  if ( !cmdEngine::cf || !cmdEngine::cf->ViewerPart )
    return TCL_OK;

  if ( argc > 1 )
  {
    for ( int k = 1; k < argc; ++k )
    {
      // Find Node
      Handle(ActAPI_INode) node = cmdEngine::model->FindNodeByName(argv[k]);
      //
      if ( node.IsNull() )
      {
        interp->GetProgress().SendLogMessage(LogErr(Normal) << "Cannot find object with name %1." << argv[k]);
        continue;
      }

      // Display
      if ( cmdEngine::cf->ViewerPart->PrsMgr()->IsPresented(node) )
      {
        cmdEngine::cf->ViewerPart->PrsMgr()->RenderPresentation(node);
      }
      else
        interp->GetProgress().SendLogMessage(LogErr(Normal) << "There is no presentable object with name %1." << argv[k]);
    }
  }
  else
    cmdEngine::cf->ViewerPart->PrsMgr()->RenderPresentation( cmdEngine::model->GetPartNode() );

  // Repaint
  cmdEngine::cf->ViewerPart->Repaint();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_ShowOnly(const Handle(asiTcl_Interp)& interp,
                    int                          argc,
                    const char**                 argv)
{
  if ( !cmdEngine::cf || !cmdEngine::cf->ViewerPart )
    return TCL_OK;

  cmdEngine::cf->ViewerPart->PrsMgr()->DeRenderAllPresentations();
  //
  if ( argc > 1 )
  {
    for ( int k = 1; k < argc; ++k )
    {
      // Find Node
      Handle(ActAPI_INode) node = cmdEngine::model->FindNodeByName(argv[k]);
      //
      if ( node.IsNull() )
      {
        interp->GetProgress().SendLogMessage(LogErr(Normal) << "Cannot find object with name %1." << argv[k]);
        continue;
      }

      // Display only
      if ( cmdEngine::cf->ViewerPart->PrsMgr()->IsPresented(node) )
        cmdEngine::cf->ViewerPart->PrsMgr()->RenderPresentation(node);
      else
        interp->GetProgress().SendLogMessage(LogErr(Normal) << "There is no presentable object with name %1." << argv[k]);
    }
  }
  else
    cmdEngine::cf->ViewerPart->PrsMgr()->RenderPresentation( cmdEngine::model->GetPartNode() );

  // Repaint
  cmdEngine::cf->ViewerPart->Repaint();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_EraseAll(const Handle(asiTcl_Interp)& interp,
                    int                          argc,
                    const char**                 argv)
{
  if ( argc != 1 )
  {
    return interp->ErrorOnWrongArgs(argv[0]);
  }

  cmdEngine::cf->ViewerPart->PrsMgr()->DeRenderAllPresentations();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_Fit(const Handle(asiTcl_Interp)& interp,
               int                          argc,
               const char**                 argv)
{
  if ( argc != 1 )
  {
    return interp->ErrorOnWrongArgs(argv[0]);
  }

  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  asiVisu_Utils::AdjustCamera( cmdEngine::cf->ViewerPart->PrsMgr()->GetRenderer(),
                               cmdEngine::cf->ViewerPart->PrsMgr()->PropsByTrihedron() );
  //
  cmdEngine::cf->ViewerPart->Repaint();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_SetViewProj(const Handle(asiTcl_Interp)& interp,
                       int                          argc,
                       const char**                 argv)
{
  if ( argc != 4 )
    return interp->ErrorOnWrongArgs(argv[0]);

  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  const double dx = atof(argv[1]),
               dy = atof(argv[2]),
               dz = atof(argv[3]);

  if ( dx*dx + dy*dy + dz*dz < gp::Resolution() )
  {
    interp->GetProgress().SendLogMessage(LogErr(Normal) << "View direction must be non-zero.");
    return TCL_ERROR;
  }

  gp_Dir dir(dx, dy, dz); // gp_Dir normalizes internally.

  vtkRenderer* renderer = cmdEngine::cf->ViewerPart->PrsMgr()->GetRenderer();
  asiVisu_Utils::CameraAlong (renderer, dir);
  asiVisu_Utils::AdjustCamera(renderer,
                              cmdEngine::cf->ViewerPart->PrsMgr()->PropsByTrihedron());
  //
  cmdEngine::cf->ViewerPart->Repaint();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_SetViewUp(const Handle(asiTcl_Interp)& interp,
                     int                          argc,
                     const char**                 argv)
{
  if ( argc != 4 )
    return interp->ErrorOnWrongArgs(argv[0]);

  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  const double ux = atof(argv[1]),
               uy = atof(argv[2]),
               uz = atof(argv[3]);

  if ( ux*ux + uy*uy + uz*uz < gp::Resolution() )
  {
    interp->GetProgress().SendLogMessage(LogErr(Normal) << "Up vector must be non-zero.");
    return TCL_ERROR;
  }

  gp_Dir up(ux, uy, uz); // gp_Dir normalizes internally.

  vtkRenderer* renderer = cmdEngine::cf->ViewerPart->PrsMgr()->GetRenderer();
  asiVisu_Utils::CameraUp    (renderer, up);
  asiVisu_Utils::AdjustCamera(renderer,
                              cmdEngine::cf->ViewerPart->PrsMgr()->PropsByTrihedron());
  //
  cmdEngine::cf->ViewerPart->Repaint();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_DumpView(const Handle(asiTcl_Interp)& interp,
                    int                          argc,
                    const char**                 argv)
{
  if ( argc != 1 )
    return interp->ErrorOnWrongArgs(argv[0]);

  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  gp_XYZ pos, focal, up;
  double scale = 1.;
  //
  asiVisu_Utils::DumpCamera(cmdEngine::cf->ViewerPart->PrsMgr()->GetRenderer(),
                            pos, focal, up, scale);

  // Build a one-line `set-view ...` invocation that can be pasted back
  // into the Tcl prompt to reproduce the current view verbatim.
  TCollection_AsciiString line("set-view");
  line += TCollection_AsciiString(" -pos ")   + pos.X()   + " " + pos.Y()   + " " + pos.Z();
  line += TCollection_AsciiString(" -focal ") + focal.X() + " " + focal.Y() + " " + focal.Z();
  line += TCollection_AsciiString(" -up ")    + up.X()    + " " + up.Y()    + " " + up.Z();
  line += TCollection_AsciiString(" -scale ") + scale;

  interp->GetProgress().SendLogMessage( LogInfo(Normal) << line );

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_SetView(const Handle(asiTcl_Interp)& interp,
                   int                          argc,
                   const char**                 argv)
{
  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  gp_XYZ pos, focal, up;
  double scale = 0.;
  bool   havePos = false, haveFocal = false, haveUp = false, haveScale = false;

  int k = -1;
  //
  if ( interp->HasKeyword(argc, argv, "pos", k) && k + 3 < argc )
  {
    pos.SetX( atof(argv[++k]) );
    pos.SetY( atof(argv[++k]) );
    pos.SetZ( atof(argv[++k]) );
    havePos = true;
  }
  //
  k = -1;
  if ( interp->HasKeyword(argc, argv, "focal", k) && k + 3 < argc )
  {
    focal.SetX( atof(argv[++k]) );
    focal.SetY( atof(argv[++k]) );
    focal.SetZ( atof(argv[++k]) );
    haveFocal = true;
  }
  //
  k = -1;
  if ( interp->HasKeyword(argc, argv, "up", k) && k + 3 < argc )
  {
    up.SetX( atof(argv[++k]) );
    up.SetY( atof(argv[++k]) );
    up.SetZ( atof(argv[++k]) );
    haveUp = true;
  }
  //
  k = -1;
  if ( interp->HasKeyword(argc, argv, "scale", k) && k + 1 < argc )
  {
    scale = atof(argv[++k]);
    haveScale = true;
  }

  if ( !havePos || !haveFocal || !haveUp || !haveScale )
  {
    interp->GetProgress().SendLogMessage(LogErr(Normal) << "set-view requires -pos, -focal, -up, and -scale.");
    return TCL_ERROR;
  }

  vtkRenderer* renderer = cmdEngine::cf->ViewerPart->PrsMgr()->GetRenderer();
  asiVisu_Utils::RestoreCamera(renderer, pos, focal, up, scale);
  //
  cmdEngine::cf->ViewerPart->Repaint();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_SelectFaces(const Handle(asiTcl_Interp)& interp,
                       int                          argc,
                       const char**                 argv)
{
  (void) interp;

  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  asiEngine_Part partApi( cmdEngine::model, cmdEngine::cf->ViewerPart->PrsMgr() );

  asiAlgo_Feature feature;
  //
  for ( int k = 1; k < argc; ++k )
    feature.Add( atoi(argv[k]) );

  if ( feature.IsEmpty() )
    partApi.GetAAG()->GetAllFaces(feature);

  partApi.HighlightFaces(feature);

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_SelectEdges(const Handle(asiTcl_Interp)& interp,
                       int                          argc,
                       const char**                 argv)
{
  (void) interp;

  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  asiEngine_Part partApi( cmdEngine::model, cmdEngine::cf->ViewerPart->PrsMgr() );

  TColStd_PackedMapOfInteger eids;
  //
  for ( int k = 1; k < argc; ++k )
    eids.Add( atoi(argv[k]) );

  if ( eids.IsEmpty() )
  {
    const TopTools_IndexedMapOfShape&
      allEdges = partApi.GetAAG()->RequestMapOfEdges();
    //
    for ( int eidx = 1; eidx <= allEdges.Extent(); ++eidx )
      eids.Add(eidx);
  }

  partApi.HighlightEdges(eids);

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_SelectVertices(const Handle(asiTcl_Interp)& interp,
                          int                          argc,
                          const char**                 argv)
{
  (void) interp;

  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  asiEngine_Part partApi( cmdEngine::model, cmdEngine::cf->ViewerPart->PrsMgr() );

  TColStd_PackedMapOfInteger vids;
  //
  for ( int k = 1; k < argc; ++k )
    vids.Add( atoi(argv[k]) );

  if ( vids.IsEmpty() )
  {
    const TopTools_IndexedMapOfShape&
      allVertices = partApi.GetAAG()->RequestMapOfVertices();
    //
    for ( int vidx = 1; vidx <= allVertices.Extent(); ++vidx )
      vids.Add(vidx);
  }

  partApi.HighlightVertices(vids);

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_FreezeViewer(const Handle(asiTcl_Interp)& interp,
                        int                          /*argc*/,
                        const char**                 /*argv*/)
{
  (void) interp;

  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  if ( !pEventFilter )
    pEventFilter = new asiUI_InputEventFilter;

  pEventFilter->AddObject(cmdEngine::cf->ViewerPart);

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_UnfreezeViewer(const Handle(asiTcl_Interp)& interp,
                          int                          /*argc*/,
                          const char**                 /*argv*/)
{
  (void) interp;

  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  if ( pEventFilter )
  {
    pEventFilter->ExcludeObject(cmdEngine::cf->ViewerPart);
    delete pEventFilter; pEventFilter = nullptr;
  }

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_GlInfo(const Handle(asiTcl_Interp)& interp,
                  int                          /*argc*/,
                  const char**                 /*argv*/)
{
#if defined WIN32
  HINSTANCE hInstance = (HINSTANCE)::GetModuleHandle(NULL);

  WinCheckOpenGlVersion checker( hInstance );

  bool hasGlVer_3_2 = checker.hasVersion_3_2();

  std::ostringstream toString;
  toString << "OpenGL 3.2:" << (!hasGlVer_3_2 ? " not" : "") << " found\n"
           << "Version "    << checker.version               << "\n"
           << "Renderer "   << checker.renderer              << "\n"
           << "Vendor "     << checker.vendor;

  interp->GetProgress().SendLogMessage( LogNotice(Normal) << "\n%1"
                                                          << toString.str() );

  return TCL_OK;
#else
  interp->GetProgress().SendLogMessage( LogErr(Normal) << "This command is windows-only." );

  return TCL_ERROR;
#endif
}

//-----------------------------------------------------------------------------

int ENGINE_GlDump(const Handle(asiTcl_Interp)& interp,
                  int                          argc,
                  const char**                 argv)
{
  if ( cmdEngine::cf.IsNull() )
    return TCL_OK;

  // Read the target filename.
  std::string filename;
  //
  if ( !interp->GetKeyValue(argc, argv, "filename", filename) )
  {
    interp->GetProgress().SendLogMessage(LogErr(Normal) << "Filename is not provided.");
    return TCL_ERROR;
  }

  // Read shape color.
  double shapeRgb[3] = { asiAlgo_Utils::Graphics::CompColorOfShape(),
                         asiAlgo_Utils::Graphics::CompColorOfShape(),
                         asiAlgo_Utils::Graphics::CompColorOfShape() };
  int k = -1;
  //
  if ( interp->HasKeyword(argc, argv, "color", k) )
  {
    shapeRgb[0] = atof(argv[++k]);
    shapeRgb[1] = atof(argv[++k]);
    shapeRgb[2] = atof(argv[++k]);
  }

  // Read background color.
  double bgRgb[3] = { asiAlgo_Utils::Graphics::CompColorOfBg(),
                      asiAlgo_Utils::Graphics::CompColorOfBg(),
                      asiAlgo_Utils::Graphics::CompColorOfBg() };
  k = -1;
  //
  if ( interp->HasKeyword(argc, argv, "bgcolor", k) )
  {
    bgRgb[0] = atof(argv[++k]);
    bgRgb[1] = atof(argv[++k]);
    bgRgb[2] = atof(argv[++k]);
  }

  asiEngine_Part partApi( cmdEngine::model, cmdEngine::cf->ViewerPart->PrsMgr() );

  asiAlgo_Utils::Graphics::GeneratePicture(partApi.GetShape(),
                                           600,
                                           600,
                                           filename,
                                           Quantity_Color(shapeRgb[0], shapeRgb[1], shapeRgb[2],
                                                          Quantity_TOC_RGB),
                                           Quantity_Color(bgRgb[0], bgRgb[1], bgRgb[2],
                                                          Quantity_TOC_RGB),
                                           Graphic3d_TypeOfShadingModel_DEFAULT);

  return TCL_OK;
}

//-----------------------------------------------------------------------------

void cmdEngine::Commands_Viewer(const Handle(asiTcl_Interp)&      interp,
                                const Handle(Standard_Transient)& cmdEngine_NotUsed(data))
{
  static const char* group = "cmdEngine";

  //-------------------------------------------------------------------------//
  interp->AddCommand("erase",
    //
    "erase [<varName1> [<varName2> ...]]\n"
    "\t Hides objects in their associated viewers.",
    //
    __FILE__, group, ENGINE_Erase);

  //-------------------------------------------------------------------------//
  interp->AddCommand("hide",
    //
    "hide <varName1> [<varName2> ...]\n"
    "\t Hides objects in their associated viewers.",
    //
    __FILE__, group, ENGINE_Erase);

  //-------------------------------------------------------------------------//
  interp->AddCommand("show-history",
    //
    "show-history [-withEdges]\n"
    "\t Shows the modification history associated with the active part. If the\n"
    "\t '-withEdges' flag is passed, the evolution trackers for edges will be visualized.\n"
    "\t By default, only the face evolution trackers are rendered for brevity.",
    //
    __FILE__, group, ENGINE_ShowHistory);

  //-------------------------------------------------------------------------//
  interp->AddCommand("show",
    //
    "show <varName1> [<varName2> ...]\n"
    "\t Shows the given object in its associated viewer.",
    //
    __FILE__, group, ENGINE_Show);

  //-------------------------------------------------------------------------//
  interp->AddCommand("display",
    //
    "display <varName1> [<varName2> ...]\n"
    "\t Shows the given object in its associated viewer.",
    //
    __FILE__, group, ENGINE_Show);

  //-------------------------------------------------------------------------//
  interp->AddCommand("show-only",
    //
    "show-only [<varName1> [<varName2> ...]]\n"
    "\t Shows only the given objects in their associated viewers. If no objects are passed, the\n"
    "\t working part will be exclusively shown.",
    //
    __FILE__, group, ENGINE_ShowOnly);

  //-------------------------------------------------------------------------//
  interp->AddCommand("donly",
    //
    "donly [<varName1> [<varName2> ...]]\n"
    "\t Shows only the given objects in their associated viewers. If no objects are passed, the\n"
    "\t working part will be exclusively shown.",
    //
    __FILE__, group, ENGINE_ShowOnly);

  //-------------------------------------------------------------------------//
  interp->AddCommand("erase-all",
    //
    "erase-all\n"
    "\t Erases all objects from the scene.",
    //
    __FILE__, group, ENGINE_EraseAll);

  //-------------------------------------------------------------------------//
  interp->AddCommand("fit",
    //
    "fit\n"
    "\t Fits camera to the scene contents.",
    //
    __FILE__, group, ENGINE_Fit);

  //-------------------------------------------------------------------------//
  interp->AddCommand("set-view-proj",
    //
    "set-view-proj <dx> <dy> <dz>\n"
    "\t Orients the camera along the given direction: the camera is placed\n"
    "\t along (<dx>,<dy>,<dz>) and looks back at the origin. Convention\n"
    "\t matches the +X / -X / +Y / -Y / +Z / -Z toolbar buttons and the\n"
    "\t `-thumbnailViewProj` option of `sm-perform`. Example:\n"
    "\t `set-view-proj 0 0 1` for a top-down view (camera at +Z).\n",
    //
    __FILE__, group, ENGINE_SetViewProj);

  //-------------------------------------------------------------------------//
  interp->AddCommand("set-view-up",
    //
    "set-view-up <ux> <uy> <uz>\n"
    "\t Sets the camera's world-up axis without changing the line of sight\n"
    "\t or distance. Counterpart of `set-view-proj`: together they pin all\n"
    "\t three rotational degrees of freedom of the camera. Matches the\n"
    "\t `-thumbnailViewUp` option of `sm-perform`. Example:\n"
    "\t `set-view-up 0 1 0` for a Y-up convention.\n",
    //
    __FILE__, group, ENGINE_SetViewUp);

  //-------------------------------------------------------------------------//
  interp->AddCommand("dump-view",
    //
    "dump-view\n"
    "\t Prints the current camera state of the 3D viewer (position, focal\n"
    "\t point, up vector, parallel scale) as a one-line `set-view ...`\n"
    "\t invocation that can be pasted back into the Tcl prompt to\n"
    "\t reproduce the current view verbatim.\n",
    //
    __FILE__, group, ENGINE_DumpView);

  //-------------------------------------------------------------------------//
  interp->AddCommand("set-view",
    //
    "set-view -pos <x y z> -focal <x y z> -up <x y z> -scale <s>\n"
    "\t Restores the camera state of the 3D viewer verbatim from the four\n"
    "\t required key/value triplets (or a scalar for `-scale`). Typically\n"
    "\t invoked with a line produced by `dump-view`. No camera fitting is\n"
    "\t performed -- the view is reproduced exactly as captured.\n",
    //
    __FILE__, group, ENGINE_SetView);

  //-------------------------------------------------------------------------//
  interp->AddCommand("select-faces",
    //
    "select-faces [<fid1> [<fid2> ...]]\n"
    "\t Selects faces specified with their 1-based IDs or all faces.",
    //
    __FILE__, group, ENGINE_SelectFaces);

  //-------------------------------------------------------------------------//
  interp->AddCommand("select-edges",
    //
    "select-edges [<eid1> [<eid2> ...]]\n"
    "\t Selects edges specified with their 1-based IDs or all edges.",
    //
    __FILE__, group, ENGINE_SelectEdges);

  //-------------------------------------------------------------------------//
  interp->AddCommand("select-vertices",
    //
    "select-vertices [<vid1> [<vid2> ...]]\n"
    "\t Selects vertices specified with their 1-based IDs or all vertices.",
    //
    __FILE__, group, ENGINE_SelectVertices);

  //-------------------------------------------------------------------------//
  interp->AddCommand("freeze-viewer",
    //
    "freeze-viewer\n"
    "\t Disables all events in the 3D viewer.",
    //
    __FILE__, group, ENGINE_FreezeViewer);

  //-------------------------------------------------------------------------//
  interp->AddCommand("unfreeze-viewer",
    //
    "unfreeze-viewer\n"
    "\t Enables all events in the 3D viewer.",
    //
    __FILE__, group, ENGINE_UnfreezeViewer);

  //-------------------------------------------------------------------------//
  interp->AddCommand("vgl-info",
    //
    "vgl-info\n"
    "\t Prints information about OpenGL.\n",
    //
    __FILE__, group, ENGINE_GlInfo);

  //-------------------------------------------------------------------------//
  interp->AddCommand("vgl-dump",
    //
    "vgl-dump -filename <filename> [-color <r> <g> <b>] [-bgcolor <r> <g> <b>]\n"
    "\t Dumps OpenGL frame buffer to a file with the given filename.\n"
    "\t The geometry to dump is taken from the active part.\n"
    "\t Use this function for the headless (offscreen) rendering.",
    //
    __FILE__, group, ENGINE_GlDump);
}
