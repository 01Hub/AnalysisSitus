//-----------------------------------------------------------------------------
// Created on: 30 August 2022
//-----------------------------------------------------------------------------
// Copyright (c) 2022-present, Sergey Slyadnev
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

// Own include
#include <asiVisu_IVAxesPrs.h>

// asiVisu includes
#include <asiVisu_AxesPipeline.h>
#include <asiVisu_IVAxesDataProvider.h>
#include <asiVisu_ShapeBboxDataProvider.h>
#include <asiVisu_ShapePipeline.h>

// asiData includes
#include <asiData_IVTopoItemNode.h>
#include <asiData_PartNode.h>

// Active Data includes
#include <ActData_ParameterFactory.h>

// VTK includes
#include <vtkMapper.h>
#include <vtkProperty.h>

//-----------------------------------------------------------------------------

asiVisu_IVAxesPrs::asiVisu_IVAxesPrs(const Handle(ActAPI_INode)& N)
: asiVisu_Prs(N)
{
  Handle(asiData_IVAxesNode)
    node = Handle(asiData_IVAxesNode)::DownCast(N);

  /* ===============
   *  Main pipeline.
   * =============== */

  // Create data provider.
  Handle(asiVisu_IVAxesDataProvider)
    DP = new asiVisu_IVAxesDataProvider(node);

  // Create and register a pipeline.
  this->addPipeline        ( Pipeline_Main, new asiVisu_AxesPipeline );
  this->assignDataProvider ( Pipeline_Main, DP );

  /* ====================
   *  Reference geometry.
   * ==================== */

  Handle(ActAPI_INode)
    refNode = Handle(ActAPI_INode)::DownCast( P_Reference(node,
                                                          asiData_IVAxesNode::PID_Reference)->GetTarget() );

  if ( !refNode.IsNull() )
  {
    if ( refNode->IsKind( STANDARD_TYPE(asiData_PartNode) ) )
    {
      // Provider.
      Handle(asiVisu_ShapeBboxDataProvider)
        shape_dp = new asiVisu_ShapeBboxDataProvider( refNode->GetId(),
                                                      ActParamStream() << refNode->Parameter(asiData_PartNode::PID_Geometry) );

      // Pipeline.
      Handle(asiVisu_ShapePipeline) shape_pl = new asiVisu_ShapePipeline(false);
      shape_pl->GetDisplayModeFilter()->SetDisplayMode(ShapeDisplayMode_Wireframe);
      shape_pl->Actor()->GetProperty()->SetColor(1.0, 0.0, 0.0);
      //
      this->addPipeline        ( Pipeline_RefGeometry, shape_pl );
      this->assignDataProvider ( Pipeline_RefGeometry, shape_dp );
    }
    else if ( refNode->IsKind( STANDARD_TYPE(asiData_IVTopoItemNode) ) )
    {
      // Provider.
      Handle(asiVisu_ShapeBboxDataProvider)
        shape_dp = new asiVisu_ShapeBboxDataProvider( refNode->GetId(),
                                                      ActParamStream() << refNode->Parameter(asiData_IVTopoItemNode::PID_Geometry) );

      // Pipeline.
      Handle(asiVisu_ShapePipeline) shape_pl = new asiVisu_ShapePipeline(false);
      shape_pl->GetDisplayModeFilter()->SetDisplayMode(ShapeDisplayMode_Wireframe);
      shape_pl->Actor()->GetProperty()->SetColor(1.0, 0.0, 0.0);
      //
      this->addPipeline        ( Pipeline_RefGeometry, shape_pl );
      this->assignDataProvider ( Pipeline_RefGeometry, shape_dp );
    }
  }

  /* ========================
   *  Pipeline for detection.
   * ======================== */

  double detect_color[3];
  asiVisu_Utils::DefaultDetectionColor(detect_color[0], detect_color[1], detect_color[2]);

  // Create pipeline for highlighting
  Handle(asiVisu_AxesPipeline) detect_pl = new asiVisu_AxesPipeline(false);

  // Adjust props
  detect_pl->Actor()->GetProperty()->SetColor(detect_color[0], detect_color[1], detect_color[2]);
  detect_pl->Actor()->GetProperty()->SetLineWidth( asiVisu_Utils::DefaultDetectionLineWidth() + 5 );
  detect_pl->Actor()->GetProperty()->SetPointSize( asiVisu_Utils::DefaultHilightPointSize() );
  detect_pl->Actor()->SetPickable(0);
  detect_pl->Mapper()->ScalarVisibilityOff();
  //
  detect_pl->Actor()->GetProperty()->SetOpacity(1.0);
  detect_pl->Actor()->GetProperty()->SetAmbient(0.8);
  detect_pl->Actor()->GetProperty()->SetDiffuse(0.2);
  detect_pl->Actor()->GetProperty()->SetSpecular(0.9);
  detect_pl->Actor()->GetProperty()->SetSpecularPower(20);
  //
  detect_pl->Actor()->SetVisibility(0);

  // Bind to the data provider
  this->installDetectionPipeline( detect_pl, DP );

  /* ========================
   *  Pipeline for selection.
   * ======================== */

  double sel_color[3];
  asiVisu_Utils::DefaultPickingColor(sel_color[0], sel_color[1], sel_color[2]);

  // Create pipeline for selection
  Handle(asiVisu_AxesPipeline) sel_pl = new asiVisu_AxesPipeline(false);

  // Adjust props
  sel_pl->Actor()->GetProperty()->SetColor(sel_color[0], sel_color[1], sel_color[2]);
  sel_pl->Actor()->GetProperty()->SetLineWidth( asiVisu_Utils::DefaultPickLineWidth() + 5 );
  sel_pl->Actor()->GetProperty()->SetPointSize( asiVisu_Utils::DefaultHilightPointSize() );
  sel_pl->Actor()->SetPickable(0);
  sel_pl->Mapper()->ScalarVisibilityOff();
  //
  sel_pl->Actor()->GetProperty()->SetOpacity(1.0);
  sel_pl->Actor()->GetProperty()->SetAmbient(0.8);
  sel_pl->Actor()->GetProperty()->SetDiffuse(0.2);
  sel_pl->Actor()->GetProperty()->SetSpecular(0.9);
  sel_pl->Actor()->GetProperty()->SetSpecularPower(20);
  //
  sel_pl->Actor()->SetVisibility(0);

  // Bind to the data provider
  this->installSelectionPipeline( sel_pl, DP );
}

//-----------------------------------------------------------------------------

Handle(asiVisu_Prs) asiVisu_IVAxesPrs::Instance(const Handle(ActAPI_INode)& N)
{
  return new asiVisu_IVAxesPrs(N);
}

//-----------------------------------------------------------------------------

bool asiVisu_IVAxesPrs::IsVisible() const
{
  return m_node->HasUserFlags(NodeFlag_IsPresentationVisible);
}

//-----------------------------------------------------------------------------

void asiVisu_IVAxesPrs::beforeInitPipelines()
{
  // Do nothing...
}

//-----------------------------------------------------------------------------

void asiVisu_IVAxesPrs::afterInitPipelines()
{
  // Access pipelines dedicated for highlighting
  const Handle(asiVisu_AxesPipeline)&
    detect_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetDetectionPipeline() );
  const Handle(asiVisu_AxesPipeline)&
    pick_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetSelectionPipeline() );

  const Handle(asiVisu_IVAxesDataProvider)&
    detect_dp = Handle(asiVisu_IVAxesDataProvider)::DownCast( this->dataProviderDetection() );
  const Handle(asiVisu_IVAxesDataProvider)&
    pick_dp = Handle(asiVisu_IVAxesDataProvider)::DownCast( this->dataProviderSelection() );

  // Init PL as selection pipelines are not automated
  detect_pl->SetInput(detect_dp);
  pick_pl->SetInput(pick_dp);
}

//-----------------------------------------------------------------------------

void asiVisu_IVAxesPrs::beforeUpdatePipelines() const
{
  // Do nothing...
}

//-----------------------------------------------------------------------------

void asiVisu_IVAxesPrs::afterUpdatePipelines() const
{
  const Handle(asiVisu_AxesPipeline)&
    detect_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetDetectionPipeline() );
  const Handle(asiVisu_AxesPipeline)&
    pick_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetSelectionPipeline() );

  detect_pl->Update();
  pick_pl->Update();
}

//-----------------------------------------------------------------------------

void asiVisu_IVAxesPrs::highlight(vtkRenderer*,
                                  const Handle(asiVisu_ActorPickerResult)&,
                                  const asiVisu_SelectionNature            selNature) const
{
  // Access pipeline for highlighting.
  Handle(asiVisu_AxesPipeline) hili_pl;
  //
  if ( selNature == SelectionNature_Persistent )
    hili_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetSelectionPipeline() );
  else
    hili_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetDetectionPipeline() );

  if ( !hili_pl )
    return;

  hili_pl->Actor()->SetVisibility(1);
}

//-----------------------------------------------------------------------------

void asiVisu_IVAxesPrs::unHighlight(vtkRenderer*,
                                    const asiVisu_SelectionNature selNature) const
{
  // Access pipeline for highlighting.
  Handle(asiVisu_AxesPipeline) hili_pl;
  //
  if ( selNature == SelectionNature_Persistent )
    hili_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetSelectionPipeline() );
  else
    hili_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetDetectionPipeline() );

  if ( !hili_pl )
    return;

  hili_pl->Actor()->SetVisibility(0);
}

//-----------------------------------------------------------------------------

void asiVisu_IVAxesPrs::renderPipelines(vtkRenderer* renderer) const
{
  Handle(asiVisu_AxesPipeline)
    detect_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetDetectionPipeline() ),
    pick_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetSelectionPipeline() );

  // Picking pipeline must be added to renderer the LAST (!). Otherwise
  // we experience some strange coloring bug because of their coincidence
  /* (1) */ detect_pl->AddToRenderer(renderer);
  /* (2) */ pick_pl->AddToRenderer(renderer);
}

//-----------------------------------------------------------------------------

void asiVisu_IVAxesPrs::deRenderPipelines(vtkRenderer* renderer) const
{
  Handle(asiVisu_AxesPipeline)
    detect_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetDetectionPipeline() ),
    pick_pl = Handle(asiVisu_AxesPipeline)::DownCast( this->GetSelectionPipeline() );
  //
  detect_pl->RemoveFromRenderer(renderer);
  pick_pl->RemoveFromRenderer(renderer);
}
