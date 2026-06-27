//-----------------------------------------------------------------------------
// Created on: 28 November 2015
//-----------------------------------------------------------------------------
// Copyright (c) 2015-present, Sergey Slyadnev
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
#include <asiVisu_PartPrs.h>

// asiVisu includes
#include <asiVisu_AdjGraphDataProvider.h>
#include <asiVisu_AdjGraphPipeline.h>
#include <asiVisu_BVHPipeline.h>
#include <asiVisu_LabelsPipeline.h>
#include <asiVisu_PartDataProvider.h>
#include <asiVisu_PartEdgesPipeline.h>
#include <asiVisu_PartNamesDataProvider.h>
#include <asiVisu_PartPipeline.h>
#include <asiVisu_ShapeBVHDataProvider.h>
#include <asiVisu_ShapeDisplayMode.h>

// asiAlgo includes
#include <asiAlgo_Utils.h>

// asiData includes
#include <asiData_RootNode.h>

// VTK includes
#include <vtkCornerAnnotation.h>
#include <vtkCellData.h>
#include <vtkCellTreeLocator.h>
#include <vtkIdTypeArray.h>
#include <vtkMapper.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkTextProperty.h>

// OCCT includes
#include <TColStd_MapIteratorOfPackedMapOfInteger.hxx>

#undef COUT_DEBUG
#if defined COUT_DEBUG
  #pragma message("===== warning: COUT_DEBUG is enabled")
#endif

//-----------------------------------------------------------------------------

//! Creates a Presentation object for the passed Part Node.
//! \param[in] N Part Node to create a Presentation for.
asiVisu_PartPrs::asiVisu_PartPrs(const Handle(ActAPI_INode)& N) : asiVisu_Prs(N)
{
  Handle(asiData_PartNode) partNode = Handle(asiData_PartNode)::DownCast(N);

  /* ====================================
   *  Pipeline for shaded representation.
   * ==================================== */

  // Create Data Provider.
  Handle(asiVisu_PartDataProvider) dp = new asiVisu_PartDataProvider(partNode);

  // Main pipeline.
  Handle(asiVisu_PartPipeline) pl = new asiVisu_PartPipeline();
  //
  this->addPipeline        ( Pipeline_Main, pl );
  this->assignDataProvider ( Pipeline_Main, dp );

  // Set point size and line width.
  pl->Actor()->GetProperty()->SetPointSize(5.0f);
  pl->Actor()->GetProperty()->SetLineWidth(1.5f);

  /* =================================
   *  Pipeline for back side of shape.
   * ================================= */

  // Create pipeline for the backside.
  Handle(asiVisu_PartPipeline)
    backside_pl = new asiVisu_PartPipeline( pl->GetSource(), ShapeDisplayMode_ShadedFacets );
  //
  this->addPipeline        ( Pipeline_Backside, backside_pl );
  this->assignDataProvider ( Pipeline_Backside, dp );

  // Adjust properties.
  backside_pl->SetScalarsAllowed(false);
  backside_pl->Actor()->GetProperty()->FrontfaceCullingOn();
  backside_pl->Actor()->SetPickable(0);
  backside_pl->Actor()->GetProperty()->SetColor(0.25, 0.25, 0.25);
  backside_pl->Actor()->SetVisibility( partNode->HasBackface() );

  /* ====================
   *  Pipeline for edges.
   * ==================== */

  // Create pipeline for edges.
  Handle(asiVisu_PartEdgesPipeline)
    contour_pl = new asiVisu_PartEdgesPipeline( pl->GetSource() );

  // Adjust props. Notice that for the edges we disable lightning as we
  // do not want to allow color blending (colors are too meaningful to be
  // changed).
  contour_pl->Actor()->GetProperty()->SetPointSize(8.0f);
  contour_pl->Actor()->GetProperty()->SetLineWidth(1.25f);
  contour_pl->Actor()->SetPickable(0);
  contour_pl->Actor()->GetProperty()->LightingOff();
  //
  this->addPipeline        ( Pipeline_Contour, contour_pl );
  this->assignDataProvider ( Pipeline_Contour, dp );

  /* ==============================
   *  Pipeline for adjacency graph.
   * ============================== */

  // Create Data Provider for AAG.
  Handle(asiVisu_AdjGraphDataProvider)
    aag_dp = new asiVisu_AdjGraphDataProvider(partNode);

  // Create pipeline for graph.
  Handle(asiVisu_AdjGraphPipeline)
    aag_pl = new asiVisu_AdjGraphPipeline();

  // Adjust props. Notice that for the edges we disable lightning as we
  // do not want to allow color blending (colors are too meaningful to be
  // changed).
  aag_pl->Actor()->GetProperty()->SetPointSize(8.0f);
  aag_pl->Actor()->GetProperty()->SetLineWidth(2.25f);
  aag_pl->Actor()->SetPickable(0);
  aag_pl->Actor()->GetProperty()->LightingOff();
  //
  this->addPipeline        ( Pipeline_AAG, aag_pl );
  this->assignDataProvider ( Pipeline_AAG, aag_dp );

  /* ==================
   *  Pipeline for BVH.
   * ================== */

  // Create Data Provider for BVH.
  Handle(asiVisu_ShapeBVHDataProvider)
    bvh_dp = new asiVisu_ShapeBVHDataProvider( partNode->GetId(),
                                               ActParamStream() << partNode->Parameter(asiData_PartNode::PID_BVH)
                                                                << partNode->Parameter(asiData_PartNode::PID_RenderBVH)
                                                                << partNode->Parameter(asiData_PartNode::PID_RenderBVHLevel)
                                                                << partNode->Parameter(asiData_PartNode::PID_RenderBVHWireframe)
                                                                << partNode->Parameter(asiData_PartNode::PID_RenderBVHLeaves) );

  // Create pipeline for BVH.
  Handle(asiVisu_BVHPipeline)
    bvh_pl = new asiVisu_BVHPipeline();

  // Adjust props.
  bvh_pl->Actor()->GetProperty()->SetLineWidth(2.25f);
  bvh_pl->Actor()->SetPickable(0);
  //
  this->addPipeline        ( Pipeline_BVH, bvh_pl );
  this->assignDataProvider ( Pipeline_BVH, bvh_dp );

  /* ====================
   *  Pipeline for names.
   * ==================== */

  // Create Data Provider for BVH.
  Handle(asiVisu_PartNamesDataProvider)
    labels_dp = new asiVisu_PartNamesDataProvider(partNode);

  // Create pipeline for subshape names.
  Handle(asiVisu_LabelsPipeline)
    labels_pl = new asiVisu_LabelsPipeline();

  // Adjust props.
  labels_pl->Actor()->SetPickable(0);
  //
  this->addPipeline        ( Pipeline_Names, labels_pl );
  this->assignDataProvider ( Pipeline_Names, labels_dp );

  /* ================================
   *  Corner annotation (shape type).
   * ================================ */

  m_shapeTypeAnnotation = vtkSmartPointer<vtkCornerAnnotation>::New();
  m_shapeTypeAnnotation->GetTextProperty()->SetColor(0.6, 0.6, 0.6);
  m_shapeTypeAnnotation->GetTextProperty()->SetFontSize(13);
  m_shapeTypeAnnotation->GetTextProperty()->SetFontFamilyToArial();
}

//-----------------------------------------------------------------------------

//! Factory method for Presentation.
//! \param[in] N Part Node to create a Presentation for.
//! \return new Presentation instance.
Handle(asiVisu_Prs) asiVisu_PartPrs::Instance(const Handle(ActAPI_INode)& N)
{
  return new asiVisu_PartPrs(N);
}

//-----------------------------------------------------------------------------

//! Returns true if the Presentation is visible, false -- otherwise.
//! \return true/false.
bool asiVisu_PartPrs::IsVisible() const
{
  return m_node->HasUserFlags(NodeFlag_IsPresentationVisible);
}

//-----------------------------------------------------------------------------

//! Sets diagnostic tools for the presentation.
//! \param[in] progress progress notifier.
//! \param[in] plotter  imperative plotter.
void asiVisu_PartPrs::SetDiagnosticTools(ActAPI_ProgressEntry progress,
                                         ActAPI_PlotterEntry  plotter)
{
  asiVisu_Prs::SetDiagnosticTools(progress, plotter);

  Handle(asiVisu_PartPipeline)
    pl = Handle(asiVisu_PartPipeline)::DownCast( this->GetPipeline(Pipeline_Main) );

  if ( pl.IsNull() )
    return;

  pl->SetDiagnosticTools(m_progress, m_plotter);
}

//-----------------------------------------------------------------------------

//! Enables visualization of vertices.
void asiVisu_PartPrs::VerticesOn() const
{
  Handle(asiVisu_PartEdgesPipeline)
    pl = Handle(asiVisu_PartEdgesPipeline)::DownCast( this->GetPipeline(Pipeline_Contour) );

  if ( pl.IsNull() )
    return;

  // Configure display mode
  pl->GetDisplayModeFilter()->SetDisplayMode(ShapeDisplayMode_WireframeAndVertices);
}

//-----------------------------------------------------------------------------

//! Disables visualization of vertices.
void asiVisu_PartPrs::VerticesOff() const
{
  Handle(asiVisu_PartEdgesPipeline)
    pl = Handle(asiVisu_PartEdgesPipeline)::DownCast( this->GetPipeline(Pipeline_Contour) );

  if ( pl.IsNull() )
    return;

  // Configure display mode
  pl->GetDisplayModeFilter()->SetDisplayMode(ShapeDisplayMode_Wireframe);
}

//-----------------------------------------------------------------------------

//! Sets custom color.
//! \param[in] color     color to set.
//! \param[in] edgeColor edge color to set.
void asiVisu_PartPrs::Colorize(const ActAPI_Color& color,
                               const ActAPI_Color& edgeColor) const
{
  // Main pipeline.
  Handle(asiVisu_PartPipeline)
    pl = Handle(asiVisu_PartPipeline)::DownCast( this->GetPipeline(Pipeline_Main) );
  //
  if ( !pl.IsNull() )
    pl->Actor()->GetProperty()->SetColor( color.Red(),
                                          color.Green(),
                                          color.Blue() );

  // Contour pipeline.
  Handle(asiVisu_PartEdgesPipeline)
    cpl = Handle(asiVisu_PartEdgesPipeline)::DownCast( this->GetPipeline(Pipeline_Contour) );
  //
  if ( !cpl.IsNull() )
    cpl->Actor()->GetProperty()->SetColor( edgeColor.Red(),
                                           edgeColor.Green(),
                                           edgeColor.Blue() );
}

//-----------------------------------------------------------------------------

//! Enables the passed display mode.
//! \param[in] dm                    display mode to enable.
//! \param[in] showBackface          indicates whether the backface visualization is
//!                                  requested.
//! \param[in] showFaulty            indicates whether to show faulty faces.
//! \param[in] resolveCoincidentTopo indicates whether to resolve coincident topology.
//! \param[in] edgesAsTubes          indicates whether to render edges as tubes.
void asiVisu_PartPrs::SetDisplayMode(const asiVisu_ShapeDisplayMode displayMode,
                                     const bool                     showBackface,
                                     const bool                     showFaulty,
                                     const bool                     resolveCoincidentTopo,
                                     const bool                     edgesAsTubes) const
{
  Handle(asiVisu_PartPipeline)
    plMain = Handle(asiVisu_PartPipeline)::DownCast( this->GetPipeline(Pipeline_Main) );

  Handle(asiVisu_PartPipeline)
    plBackside = Handle(asiVisu_PartPipeline)::DownCast( this->GetPipeline(Pipeline_Backside) );

  Handle(asiVisu_PartEdgesPipeline)
    plContour = Handle(asiVisu_PartEdgesPipeline)::DownCast( this->GetPipeline(Pipeline_Contour) );

  if ( plMain.IsNull() || plBackside.IsNull() || plContour.IsNull() )
    return;

  // Resolve coincident topology.
  if ( resolveCoincidentTopo )
  {
    plContour->Mapper()->SetResolveCoincidentTopologyToPolygonOffset();
  }
  else
  {
    plContour->Mapper()->SetResolveCoincidentTopologyToOff();
  }

  // Render edges as tubes or not.
  if ( edgesAsTubes )
  {
    plContour->Actor()->GetProperty()->RenderLinesAsTubesOn();
  }
  else
  {
    plContour->Actor()->GetProperty()->RenderLinesAsTubesOff();
  }

  // Shading.
  if ( displayMode == ShapeDisplayMode_Shaded ||
       displayMode == ShapeDisplayMode_ShadedFacets ||
       displayMode == ShapeDisplayMode_ShadedAndWireframe )
  {
    // Configure filter.
    plMain->GetDisplayModeFilter()->SetDisplayMode(showFaulty ? ShapeDisplayMode_Shaded : ShapeDisplayMode_ShadedFacets);
    plMain->GetDisplayModeFilter()->SetAllowExtraScalars(true);

    // Configure actors.
    plMain     ->Actor() -> SetVisibility(1);
    plMain     ->Actor() -> SetPickable(1);
    plBackside ->Actor() -> SetVisibility(showBackface);
    plContour  ->Actor() -> SetVisibility(displayMode == ShapeDisplayMode_ShadedAndWireframe);
  }

  // Wireframe.
  if ( displayMode == ShapeDisplayMode_Wireframe ||
       displayMode == ShapeDisplayMode_WireframeAndVertices )
  {
    // Configure actors.
    plMain     ->Actor() -> SetVisibility(0);
    plMain     ->Actor() -> SetPickable(0);
    plBackside ->Actor() -> SetVisibility(0);
    plContour  ->Actor() -> SetVisibility(1);
  }

  // Wireframe.
  if ( displayMode == ShapeDisplayMode_WireframeNoVertices )
  {
    // Configure filter.
    plMain->GetDisplayModeFilter()->SetDisplayMode(ShapeDisplayMode_WireframeNoVertices);
    plMain->GetDisplayModeFilter()->SetAllowExtraScalars(false);

    // Configure actors.
    plMain     ->Actor() -> SetPickable(0);
    plBackside ->Actor() -> SetVisibility(0);
    plContour  ->Actor() -> SetVisibility(0);
  }

  // None.
  if ( displayMode == ShapeDisplayMode_Undefined )
  {
    // Configure actors.
    plMain     ->Actor() -> SetVisibility(0);
    plMain     ->Actor() -> SetPickable(0);
    plBackside ->Actor() -> SetVisibility(0);
    plContour  ->Actor() -> SetVisibility(0);
  }
}

//-----------------------------------------------------------------------------

void asiVisu_PartPrs::InitializePicker(const vtkSmartPointer<vtkCellPicker>& /*picker*/) const
{
  //if ( !this->IsVisible() )
  //  return;

  //picker->RemoveAllLocators();

  //// Set octree locators to speed up cell picking
  //if ( this->MainActor() )
  //{
  //  vtkSmartPointer<vtkCellTreeLocator>
  //    facetLocator = vtkSmartPointer<vtkCellTreeLocator>::New();
  //  //
  //  facetLocator->SetDataSet( this->MainActor()->GetMapper()->GetInput() );
  //  facetLocator->AutomaticOn();
  //  facetLocator->BuildLocator();
  //  //
  //  picker->AddLocator(facetLocator);
  //}

  // NOTICE: we do not apply cell locator as it seems
  //         to work weird for isolines (broken faces).
}

//-----------------------------------------------------------------------------

//! Callback for initialization of Presentation pipelines.
void asiVisu_PartPrs::beforeInitPipelines()
{
  // Do nothing...
}

//-----------------------------------------------------------------------------

//! Callback for initialization of Presentation pipelines.
void asiVisu_PartPrs::afterInitPipelines()
{
  // Do nothing...
}

//-----------------------------------------------------------------------------

//! Callback for updating of Presentation pipelines invoked before the
//! kernel update routine starts.
void asiVisu_PartPrs::beforeUpdatePipelines() const
{
  Handle(asiData_PartNode)
    N = Handle(asiData_PartNode)::DownCast( this->GetNode() );

  Handle(asiData_RootNode) rootNode =
    Handle(asiData_RootNode)::DownCast( N->GetParentNode() );

  /* Actualize display mode */

  this->SetDisplayMode( (asiVisu_ShapeDisplayMode) N->GetDisplayMode(),
                         N->HasBackface(),
                         N->IsShowFaultyFaces(),
                         rootNode->IsResolveCoincidentTopo(),
                         N->GetRenderEdgesAsTubes() );
}

//-----------------------------------------------------------------------------

//! Callback for updating of Presentation pipelines invoked after the
//! kernel update routine completes.
void asiVisu_PartPrs::afterUpdatePipelines() const
{
  Handle(asiData_PartNode)
    N = Handle(asiData_PartNode)::DownCast( this->GetNode() );

  /* Actualize color */

  ActAPI_Color color     = ActAPI_Color::IntToColor( N->GetColor() );
  ActAPI_Color edgeColor = ActAPI_Color::IntToColor( N->GetEdgeColor() );
  //
  this->Colorize(color, edgeColor);

  /* Actualize edge width */

  Handle(asiVisu_PartEdgesPipeline)
    edgesPl = Handle(asiVisu_PartEdgesPipeline)::DownCast( this->GetPipeline(Pipeline_Contour) );
  //
  if ( !edgesPl.IsNull() )
    edgesPl->Actor()->GetProperty()->SetLineWidth( (float) N->GetEdgeWidth() );

  /* Actualize visualization of vertices */

  if ( N->HasVertices() )
    this->VerticesOn();
  else
    this->VerticesOff();

  this->updateShapeTypeAnnotation();
}

//-----------------------------------------------------------------------------

//! Callback for highlighting.
//! \param[in] renderer  renderer.
//! \param[in] pickRes   picking results.
//! \param[in] selNature selection nature (picking or detecting).
void asiVisu_PartPrs::highlight(vtkRenderer*                             asiVisu_NotUsed(renderer),
                                const Handle(asiVisu_ActorPickerResult)& pickRes,
                                const asiVisu_SelectionNature            selNature) const
{
  // Can react on cell picking only.
  Handle(asiVisu_CellPickerResult)
    cellPickRes = Handle(asiVisu_CellPickerResult)::DownCast(pickRes);
  //
  if ( cellPickRes.IsNull() )
    return;

  // #################################################
  // FACE selection
  if ( cellPickRes->GetPickedActor() == this->MainActor() )
  {
#if defined COUT_DEBUG
    std::cout << "Picked MAIN actor" << std::endl;
#endif

    Handle(asiVisu_PartPipeline)
      mainPl = Handle(asiVisu_PartPipeline)::DownCast( this->GetPipeline(Pipeline_Main) );

    mainPl->SetPickedElements(cellPickRes->GetPickedElementIds(), selNature);
  }
  // #################################################
  // EDGE selection
  else if ( cellPickRes->GetPickedActor() == this->ContourActor() )
  {
#if defined COUT_DEBUG
    std::cout << "Picked CONTOUR actor" << std::endl;
#endif

    Handle(asiVisu_PartEdgesPipeline)
      contourPl = Handle(asiVisu_PartEdgesPipeline)::DownCast( this->GetPipeline(Pipeline_Contour) );

    contourPl->SetPickedElements(cellPickRes->GetPickedElementIds(), selNature);
  }
}

//-----------------------------------------------------------------------------

//! Callback for highlighting reset.
//! \param[in] renderer  renderer.
//! \param[in] selNature selection nature (picking or detecting).
void asiVisu_PartPrs::unHighlight(vtkRenderer*                  asiVisu_NotUsed(renderer),
                                  const asiVisu_SelectionNature selNature) const
{
  Handle(asiVisu_PartPipeline)
    mainPl = Handle(asiVisu_PartPipeline)::DownCast( this->GetPipeline(Pipeline_Main) );
  Handle(asiVisu_PartEdgesPipeline)
    contourPl = Handle(asiVisu_PartEdgesPipeline)::DownCast( this->GetPipeline(Pipeline_Contour) );

  mainPl->ResetPickedElements(selNature);
  contourPl->ResetPickedElements(selNature);
}

//-----------------------------------------------------------------------------

//! Callback for rendering.
//! \param[in] renderer renderer.
void asiVisu_PartPrs::renderPipelines(vtkRenderer* renderer) const
{
  renderer->AddViewProp(m_shapeTypeAnnotation);
}

//-----------------------------------------------------------------------------

//! Callback for de-rendering.
//! \param[in] renderer renderer.
void asiVisu_PartPrs::deRenderPipelines(vtkRenderer* renderer) const
{
  renderer->RemoveViewProp(m_shapeTypeAnnotation);
}

//-----------------------------------------------------------------------------

//! Updates the corner annotation text with the top-level shape type.
void asiVisu_PartPrs::updateShapeTypeAnnotation() const
{
  Handle(asiData_PartNode)
    N = Handle(asiData_PartNode)::DownCast( this->GetNode() );

  TopoDS_Shape shape = N->GetShape();

  if ( shape.IsNull() )
  {
    m_shapeTypeAnnotation->SetText(vtkCornerAnnotation::UpperLeft, "");
    return;
  }

  std::string typeStr = asiAlgo_Utils::ShapeTypeStr(shape);
  m_shapeTypeAnnotation->SetText(vtkCornerAnnotation::UpperLeft, typeStr.c_str());
}
