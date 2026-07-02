//-----------------------------------------------------------------------------
// Created on: 07 July 2025
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Sergey Slyadnev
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

// cmdEngine includes
#include "cmdEngine.h"

// asiEngine includes
#include <asiEngine_GcsSolver.h>
#include <asiEngine_Sketch.h>

// asiData includes
#include <asiData_IVPointSetNode.h>

// asiTcl includes
#include <asiTcl_PluginMacro.h>

// OpenCascade includes
#include <ElSLib.hxx>

namespace
{
  //! Returns the working sketch or null pointer in the case
  //! of "confusion".
  Handle(asiData_GcsSketchNode)
    GetSketch(const Handle(asiTcl_Interp)& interp,
              int                          argc,
              const char**                 argv)
  {
    std::string sketchName;
    //
    interp->GetKeyValue(argc, argv, "sketch", sketchName);

    // Target sketch.
    Handle(asiData_GcsSketchNode) sketchNode;

    // Check how many sketches are currently available.
    Handle(ActAPI_IPartition)
      P = cmdEngine::model->Partition(asiEngine_Model::Partition_GcsSketch);
    //
    int numSketches = 0;
    //
    for ( ActData_BasePartition::Iterator pit(P); pit.More(); pit.Next() )
    {
      Handle(ActAPI_INode) N = pit.Value();

      if ( !sketchName.empty() && ( N->GetName() == sketchName.c_str() ) )
      {
        sketchNode = Handle(asiData_GcsSketchNode)::DownCast(N);
      }

      numSketches++;
    }
    //
    if ( (numSketches > 1) && sketchNode.IsNull() )
    {
      interp->GetProgress().SendLogMessage(LogErr(Normal) << "There are multiple sketches in "
                                                             "the project. Please, specify the "
                                                             "target one via the '-sketch' key.");
      return nullptr;
    }
    //
    if ( (numSketches == 1) && sketchNode.IsNull() && sketchName.empty() )
    {
      // Let's take the first sketch from the Partition that should also be
      // the only one in the project tree if we're here.
      sketchNode = Handle(asiData_GcsSketchNode)::DownCast( P->GetNode(1) );
    }
    //
    if ( sketchNode.IsNull() )
    {
      interp->GetProgress().SendLogMessage(LogErr(Normal) << "Cannot find the target sketch. Please, "
                                                             "specify the sketch name via the '-sketch' key.");
      return nullptr;
    }

    return sketchNode;
  }

  //! Grabs all points selected on the grid of the passed sketch.
  bool GetSelectedPoints(const Handle(asiTcl_Interp)&         interp,
                         int                                  argc,
                         const char**                         argv,
                         const Handle(asiData_GcsSketchNode)& sketchNode,
                         std::vector<gp_XY>&                  pts)
  {
    // Make sure we have a plane in the sketch.
    std::optional<gp_Ax3> ax;
    sketchNode->GetPlane(ax);
    //
    if ( !ax.has_value() )
    {
      interp->GetProgress().SendLogMessage(LogErr(Normal) << "The working sketch does not have an "
                                                             "associated plane.");
      return false;
    }

    // Get the presentation manager.
    const vtkSmartPointer<asiVisu_PrsManager>&
      prsMgr = cmdEngine::cf->ViewerPart->PrsMgr();

    // Get actual selection
    const asiVisu_ActualSelection&          sel     = prsMgr->GetCurrentSelection();
    const Handle(asiVisu_CellPickerResult)& pickRes = sel.GetLastCellPickerResult(SelectionNature_Persistent);

    // Get indices of the picked cells.
    Handle(TColStd_HPackedMapOfInteger)
      pickedIds = new TColStd_HPackedMapOfInteger( pickRes->GetPickedCellIds() );

    Handle(asiData_IVPointSetNode)    gridNode = sketchNode->GetGridNode();
    Handle(asiAlgo_BaseCloud<double>) pcloud   = gridNode->GetPoints();

    for ( t_packedMap::Iterator it( pickedIds->Map() ); it.More(); it.Next() )
    {
      const int id = it.Key();

      // Get 3D point.
      gp_XYZ P = pcloud->GetElement(id);

      // Evaluate coordinates w.r.t. the sketch plane.
      double P_2d[2] = {0., 0.};
      //
      ElSLib::PlaneParameters(*ax, P, P_2d[0], P_2d[1]);

      // Add to the result.
      pts.push_back( gp_XY(P_2d[0], P_2d[1]) );
    }

    return true;
  }
}

//-----------------------------------------------------------------------------

int ENGINE_GcsMakeSketch(const Handle(asiTcl_Interp)& interp,
                         int                          argc,
                         const char**                 argv)
{
  std::string name;
  //
  if ( !interp->GetKeyValue(argc, argv, "name", name) )
  {
    name = "noname";
  }
  //
  interp->GetProgress().SendLogMessage(LogInfo(Normal) << "Initializing a new sketch named '%1'."
                                                       << name);

  // API for sketches.
  asiEngine_Sketch api( cmdEngine::model,
                        interp->GetProgress(),
                        interp->GetPlotter() );

  Handle(asiData_GcsSketchNode) sketchNode;

  // Modify Data Model
  cmdEngine::model->OpenCommand();
  {
    sketchNode = api.CreateSketch( name, gp::XOY() );

    cmdEngine::model->FuncExecuteAll();
  }
  cmdEngine::model->CommitCommand();

  // Update UI.
  if ( cmdEngine::cf && cmdEngine::cf->ViewerPart )
    cmdEngine::cf->ViewerPart->PrsMgr()->Actualize(sketchNode, true);
  //
  cmdEngine::cf->ObjectBrowser->Populate();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_GcsAddLine(const Handle(asiTcl_Interp)& interp,
                      int                          argc,
                      const char**                 argv)
{
  // Access sketch data.
  Handle(asiData_GcsSketchNode) sketchNode = ::GetSketch(interp, argc, argv);
  //
  if ( sketchNode.IsNull() )
    return TCL_ERROR;

  // Grab selection from the viewer.
  std::vector<gp_XY> pts;
  //
  if ( !::GetSelectedPoints(interp, argc, argv, sketchNode, pts) )
    return TCL_ERROR;

  // We expect 2 points.
  if ( pts.size() != 2 )
  {
    interp->GetProgress().SendLogMessage(LogErr(Normal) << "There should be two points to define a line segment.");
    return TCL_ERROR;
  }

  // API for sketches.
  asiEngine_Sketch api( cmdEngine::model,
                        interp->GetProgress(),
                        interp->GetPlotter() );

  // Modify Data Model.
  Handle(asiData_GcsLineNode) lineNode;
  //
  cmdEngine::model->OpenCommand();
  {
    lineNode = api.CreateLine(pts[0], pts[1], sketchNode);
  }
  cmdEngine::model->CommitCommand();

  // Update UI.
  if ( cmdEngine::cf && cmdEngine::cf->ViewerPart )
    cmdEngine::cf->ViewerPart->PrsMgr()->Actualize(lineNode, false);
  //
  cmdEngine::cf->ObjectBrowser->Populate();

  return TCL_OK;
}

//-----------------------------------------------------------------------------

int ENGINE_GcsSolve(const Handle(asiTcl_Interp)& interp,
                    int                          argc,
                    const char**                 argv)
{
  // Access sketch data.
  Handle(asiData_GcsSketchNode) sketchNode = ::GetSketch(interp, argc, argv);
  //
  if ( sketchNode.IsNull() )
    return TCL_ERROR;

  // Solver bridge (Data Model <-> PlaneGCS).
  asiEngine_GcsSolver solver( cmdEngine::model,
                              interp->GetProgress(),
                              interp->GetPlotter() );

  // Modify Data Model.
  bool ok = false;
  //
  cmdEngine::model->OpenCommand();
  {
    ok = solver.Solve(sketchNode);
  }
  cmdEngine::model->CommitCommand();

  // Update UI.
  if ( cmdEngine::cf && cmdEngine::cf->ViewerPart )
    cmdEngine::cf->ViewerPart->PrsMgr()->Actualize(sketchNode, true);
  //
  if ( cmdEngine::cf && cmdEngine::cf->ObjectBrowser )
    cmdEngine::cf->ObjectBrowser->Populate();

  return ok ? TCL_OK : TCL_ERROR;
}

//-----------------------------------------------------------------------------

void cmdEngine::Commands_Sketch(const Handle(asiTcl_Interp)&      interp,
                                const Handle(Standard_Transient)& cmdEngine_NotUsed(data))
{
  static const char* group = "cmdEngine";

  //-------------------------------------------------------------------------//
  interp->AddCommand("gcs-make-sketch",
    //
    "gcs-make-sketch [-name <name>]\n"
    "\t Creates a new sketch.",
    //
    __FILE__, group, ENGINE_GcsMakeSketch);

  //-------------------------------------------------------------------------//
  interp->AddCommand("gcs-add-line",
    //
    "gcs-add-line [-sketch <sketchName>]\n"
    "\t Adds a line segment to the target sketch.",
    //
    __FILE__, group, ENGINE_GcsAddLine);

  //-------------------------------------------------------------------------//
  interp->AddCommand("gcs-solve",
    //
    "gcs-solve [-sketch <sketchName>]\n"
    "\t Solves the geometric constraints of the target sketch (PlaneGCS) and\n"
    "\t updates the sketch elements in place.",
    //
    __FILE__, group, ENGINE_GcsSolve);
}
