//-----------------------------------------------------------------------------
// Created on: 03 July 2026
//-----------------------------------------------------------------------------
// Copyright (c) 2026-present, Sergey Slyadnev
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
#include "asiVisu_GcsConstraintPrs.h"

// asiVisu includes
#include "asiVisu_ShapeDataProvider.h"
#include "asiVisu_ShapePipeline.h"

// VTK includes
#include <vtkBillboardTextActor3D.h>
#include <vtkMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkTextProperty.h>

//-----------------------------------------------------------------------------

asiVisu_GcsConstraintPrs::asiVisu_GcsConstraintPrs(const Handle(ActAPI_INode)& N)
: asiVisu_Prs(N)
{
  // Create Data Provider over the glyph shape.
  Handle(asiVisu_ShapeDataProvider)
    DP = new asiVisu_ShapeDataProvider( N->GetId(),
                                        ActParamStream() << N->Parameter(asiData_GcsConstraintNode::PID_Shape) );

  // Main pipeline.
  Handle(asiVisu_ShapePipeline) pl = new asiVisu_ShapePipeline(false);
  //
  this->addPipeline        ( Pipeline_Main, pl );
  this->assignDataProvider ( Pipeline_Main, DP );

  // Render the glyph as a filled white marker (points shown as spheres).
  pl->Actor()->GetProperty()->SetColor(1.0, 1.0, 1.0);
  pl->Actor()->GetProperty()->SetPointSize(10.0f);
  pl->Actor()->GetProperty()->RenderPointsAsSpheresOn();
  pl->Mapper()->ScalarVisibilityOff();
  //
  pl->GetDisplayModeFilter()->SetDisplayMode(ShapeDisplayMode_Vertices);

  /* ========================
   *  Pipeline for detection.
   * ======================== */

  double detect_color[3];
  asiVisu_Utils::DefaultDetectionColor(detect_color[0], detect_color[1], detect_color[2]);

  Handle(asiVisu_ShapePipeline) detect_pl = new asiVisu_ShapePipeline(false);
  //
  detect_pl->Actor()->GetProperty()->SetColor(detect_color[0], detect_color[1], detect_color[2]);
  detect_pl->Actor()->GetProperty()->SetPointSize( asiVisu_Utils::DefaultHilightPointSize() + 4 );
  detect_pl->Actor()->GetProperty()->RenderPointsAsSpheresOn();
  detect_pl->Actor()->SetPickable(0);
  detect_pl->Mapper()->ScalarVisibilityOff();
  detect_pl->Actor()->SetVisibility(0);
  detect_pl->GetDisplayModeFilter()->SetDisplayMode(ShapeDisplayMode_Vertices);
  //
  this->installDetectionPipeline( detect_pl, DP );

  /* ========================
   *  Pipeline for selection.
   * ======================== */

  double sel_color[3];
  asiVisu_Utils::DefaultPickingColor(sel_color[0], sel_color[1], sel_color[2]);

  Handle(asiVisu_ShapePipeline) sel_pl = new asiVisu_ShapePipeline(false);
  //
  sel_pl->Actor()->GetProperty()->SetColor(sel_color[0], sel_color[1], sel_color[2]);
  sel_pl->Actor()->GetProperty()->SetPointSize( asiVisu_Utils::DefaultHilightPointSize() + 4 );
  sel_pl->Actor()->GetProperty()->RenderPointsAsSpheresOn();
  sel_pl->Actor()->SetPickable(0);
  sel_pl->Mapper()->ScalarVisibilityOff();
  sel_pl->Actor()->SetVisibility(0);
  sel_pl->GetDisplayModeFilter()->SetDisplayMode(ShapeDisplayMode_Vertices);
  //
  this->installSelectionPipeline( sel_pl, DP );

  /* ==================
   *  Text label glyph.
   * ================== */

  m_labelActor = vtkSmartPointer<vtkBillboardTextActor3D>::New();
  m_labelActor->SetInput("");
  m_labelActor->GetTextProperty()->SetColor(1.0, 1.0, 1.0);
  m_labelActor->GetTextProperty()->SetFontSize(16);
  m_labelActor->GetTextProperty()->SetBold(1);
  m_labelActor->GetTextProperty()->SetJustificationToCentered();
  m_labelActor->GetTextProperty()->SetVerticalJustificationToCentered();
  // Shift the label away (screen-space) from the joint so it does not overlap
  // the coincidence dot that usually sits there.
  m_labelActor->SetDisplayOffset(14, 14);
  m_labelActor->SetVisibility(0);
}

//-----------------------------------------------------------------------------

void asiVisu_GcsConstraintPrs::updateLabel() const
{
  if ( !m_labelActor )
    return;

  Handle(asiData_GcsConstraintNode)
    N = Handle(asiData_GcsConstraintNode)::DownCast(m_node);
  //
  if ( N.IsNull() )
  {
    m_labelActor->SetVisibility(0);
    return;
  }

  const TCollection_AsciiString label = N->GetGlyphLabel();
  gp_Pnt                        anchor;
  //
  if ( label.IsEmpty() || !this->IsVisible() || !N->GetGlyphAnchor(anchor) )
  {
    m_labelActor->SetVisibility(0);
    return;
  }

  m_labelActor->SetInput( label.ToCString() );
  m_labelActor->SetPosition( anchor.X(), anchor.Y(), anchor.Z() );
  m_labelActor->SetVisibility(1);
}

//-----------------------------------------------------------------------------

bool asiVisu_GcsConstraintPrs::IsVisible() const
{
  return m_node->HasUserFlags(NodeFlag_IsPresentationVisible);
}

//-----------------------------------------------------------------------------

Handle(asiVisu_Prs)
  asiVisu_GcsConstraintPrs::Instance(const Handle(ActAPI_INode)& N)
{
  return new asiVisu_GcsConstraintPrs(N);
}

//-----------------------------------------------------------------------------

void asiVisu_GcsConstraintPrs::beforeInitPipelines()
{
  // Do nothing...
}

//-----------------------------------------------------------------------------

void asiVisu_GcsConstraintPrs::afterInitPipelines()
{
  const Handle(asiVisu_ShapePipeline)&
    detect_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetDetectionPipeline() );
  const Handle(asiVisu_ShapePipeline)&
    pick_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetSelectionPipeline() );

  const Handle(asiVisu_ShapeDataProvider)&
    detect_dp = Handle(asiVisu_ShapeDataProvider)::DownCast( this->dataProviderDetection() );
  const Handle(asiVisu_ShapeDataProvider)&
    pick_dp = Handle(asiVisu_ShapeDataProvider)::DownCast( this->dataProviderSelection() );

  detect_pl->SetInput(detect_dp);
  pick_pl->SetInput(pick_dp);
}

//-----------------------------------------------------------------------------

void asiVisu_GcsConstraintPrs::beforeUpdatePipelines() const
{
  // Do nothing...
}

//-----------------------------------------------------------------------------

void asiVisu_GcsConstraintPrs::afterUpdatePipelines() const
{
  const Handle(asiVisu_ShapePipeline)&
    detect_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetDetectionPipeline() );
  const Handle(asiVisu_ShapePipeline)&
    pick_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetSelectionPipeline() );

  detect_pl->Update();
  pick_pl->Update();

  // Refresh the text label from the (possibly updated) Node geometry.
  this->updateLabel();
}

//-----------------------------------------------------------------------------

void asiVisu_GcsConstraintPrs::highlight(vtkRenderer*,
                                         const Handle(asiVisu_ActorPickerResult)&,
                                         const asiVisu_SelectionNature selNature) const
{
  Handle(asiVisu_ShapePipeline) hili_pl;
  //
  if ( selNature == SelectionNature_Persistent )
    hili_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetSelectionPipeline() );
  else
    hili_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetDetectionPipeline() );

  if ( !hili_pl )
    return;

  hili_pl->Actor()->SetVisibility(1);
}

//-----------------------------------------------------------------------------

void asiVisu_GcsConstraintPrs::unHighlight(vtkRenderer*,
                                           const asiVisu_SelectionNature selNature) const
{
  Handle(asiVisu_ShapePipeline) hili_pl;
  //
  if ( selNature == SelectionNature_Persistent )
    hili_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetSelectionPipeline() );
  else
    hili_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetDetectionPipeline() );

  if ( !hili_pl )
    return;

  hili_pl->Actor()->SetVisibility(0);
}

//-----------------------------------------------------------------------------

void asiVisu_GcsConstraintPrs::renderPipelines(vtkRenderer* renderer) const
{
  Handle(asiVisu_ShapePipeline)
    detect_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetDetectionPipeline() ),
    pick_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetSelectionPipeline() );

  detect_pl->AddToRenderer(renderer);
  pick_pl->AddToRenderer(renderer);

  if ( m_labelActor )
    renderer->AddActor(m_labelActor);
}

//-----------------------------------------------------------------------------

void asiVisu_GcsConstraintPrs::deRenderPipelines(vtkRenderer* renderer) const
{
  Handle(asiVisu_ShapePipeline)
    detect_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetDetectionPipeline() ),
    pick_pl = Handle(asiVisu_ShapePipeline)::DownCast( this->GetSelectionPipeline() );
  //
  detect_pl->RemoveFromRenderer(renderer);
  pick_pl->RemoveFromRenderer(renderer);

  if ( m_labelActor )
    renderer->RemoveActor(m_labelActor);
}
