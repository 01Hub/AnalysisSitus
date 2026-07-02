//-----------------------------------------------------------------------------
// Created on: 31 March 2016
//-----------------------------------------------------------------------------
// Copyright (c) 2016-present, Sergey Slyadnev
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
#include <asiUI_ControlsModeling.h>

// asiUI includes
#include <asiUI_Common.h>
#include <asiUI_DialogGapFilling.h>
#include <asiUI_DialogSewing.h>
#include <asiUI_ObjectBrowser.h>

// asiAlgo includes
#include <asiAlgo_DetachFaces.h>
#include <asiAlgo_SuppressFaces.h>
#include <asiAlgo_Timer.h>
#include <asiAlgo_Utils.h>

// asiEngine includes
#include <asiEngine_GcsSolver.h>
#include <asiEngine_Model.h>
#include <asiEngine_Part.h>
#include <asiEngine_Sketch.h>

// asiData includes
#include <asiData_GcsArcNode.h>
#include <asiData_GcsCircleNode.h>
#include <asiData_GcsConstraintNode.h>
#include <asiData_GcsLineNode.h>
#include <asiData_GcsSketchNode.h>
#include <asiData_IVPointSetNode.h>

// asiVisu includes
#include <asiVisu_Pipeline.h>
#include <asiVisu_PrsManager.h>

// Active Data includes
#include <ActData_BasePartition.h>
#include <ActData_ParameterFactory.h>

// OCCT includes
#include <ElSLib.hxx>

// VTK includes
#pragma warning(push, 0)
#include <vtkRenderer.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#pragma warning(pop)

// OCCT includes
#include <gp.hxx>
#include <Precision.hxx>
#include <ShapeFix_Shape.hxx>

// Qt include
#pragma warning(push, 0)
#include <QGroupBox>
#pragma warning(pop)

// Standard includes
#include <set>
#include <string>
#include <utility>

//-----------------------------------------------------------------------------

asiUI_ControlsModeling::asiUI_ControlsModeling(const Handle(asiEngine_Model)& model,
                                               asiUI_ViewerPart*              pPartViewer,
                                               asiUI_ObjectBrowser*           pBrowser,
                                               ActAPI_ProgressEntry           notifier,
                                               ActAPI_PlotterEntry            plotter,
                                               QWidget*                       parent)
: QScrollArea     (parent),
  m_model         (model),
  m_partViewer    (pPartViewer),
  m_objectBrowser (pBrowser),
  m_notifier      (notifier),
  m_plotter       (plotter)
{
  // Main layout.
  m_pMainLayout = new QVBoxLayout;

  // Buttons.
  m_widgets.Basics.pCreateSketch = new QPushButton("Create sketch");
  m_widgets.Basics.pDrawLine     = new QPushButton("Draw line");
  m_widgets.Basics.pDrawCircle   = new QPushButton("Draw circle");
  m_widgets.Basics.pDrawArc      = new QPushButton("Draw arc");
  //
  m_widgets.Basics.pDrawLine  ->setCheckable(true);
  m_widgets.Basics.pDrawCircle->setCheckable(true);
  m_widgets.Basics.pDrawArc   ->setCheckable(true);
  //
  m_widgets.Constraints.pTangent    = new QPushButton("Tangent (line + arc)");
  m_widgets.Constraints.pCoincident = new QPushButton("Coincident (2 elements)");
  //
  m_widgets.Edit.pDeleteFaces    = new QPushButton("Delete faces");
  m_widgets.Edit.pSuppressFaces  = new QPushButton("Suppress faces");
  m_widgets.Edit.pDefeatureFaces = new QPushButton("Defeature faces");
  m_widgets.Edit.pDetachFaces    = new QPushButton("Detach faces");
  m_widgets.Edit.pDetachAll      = new QPushButton("Detach all");
  //
  m_widgets.Healing.pSew            = new QPushButton("Sew");
  m_widgets.Healing.pAutoRepair     = new QPushButton("Auto-repair");
  m_widgets.Healing.pMaximizeFaces  = new QPushButton("Maximize faces/edges");
  m_widgets.Healing.pHealSmallEdges = new QPushButton("Merge small edges");
  m_widgets.Healing.pFillGap        = new QPushButton("Fill gap");

  // Group for basic modeling operators.
  QGroupBox*   pBasicsGroup = new QGroupBox("Basics");
  QVBoxLayout* pBasicsLay   = new QVBoxLayout(pBasicsGroup);
  //
  pBasicsLay->addWidget(m_widgets.Basics.pCreateSketch);
  pBasicsLay->addWidget(m_widgets.Basics.pDrawLine);
  pBasicsLay->addWidget(m_widgets.Basics.pDrawCircle);
  pBasicsLay->addWidget(m_widgets.Basics.pDrawArc);

  // Group for geometric constraints.
  QGroupBox*   pConstraintsGroup = new QGroupBox("Constraints");
  QVBoxLayout* pConstraintsLay   = new QVBoxLayout(pConstraintsGroup);
  //
  pConstraintsLay->addWidget(m_widgets.Constraints.pCoincident);
  pConstraintsLay->addWidget(m_widgets.Constraints.pTangent);

  // Group for editing operators.
  QGroupBox*   pEditGroup = new QGroupBox("Edit");
  QVBoxLayout* pEditLay   = new QVBoxLayout(pEditGroup);
  //
  pEditLay->addWidget(m_widgets.Edit.pDeleteFaces);
  pEditLay->addWidget(m_widgets.Edit.pSuppressFaces);
  pEditLay->addWidget(m_widgets.Edit.pDefeatureFaces);
  pEditLay->addWidget(m_widgets.Edit.pDetachFaces);
  pEditLay->addWidget(m_widgets.Edit.pDetachAll);

  // Group for healing operators.
  QGroupBox*   pHealingGroup = new QGroupBox("Healing");
  QVBoxLayout* pHealingLay   = new QVBoxLayout(pHealingGroup);
  //
  pHealingLay->addWidget(m_widgets.Healing.pSew);
  pHealingLay->addWidget(m_widgets.Healing.pAutoRepair);
  pHealingLay->addWidget(m_widgets.Healing.pMaximizeFaces);
  //pHealingLay->addWidget(m_widgets.Healing.pHealSmallEdges);
  pHealingLay->addWidget(m_widgets.Healing.pFillGap);

  // Set layout
  m_pMainLayout->addWidget(pBasicsGroup);
  m_pMainLayout->addWidget(pConstraintsGroup);
  m_pMainLayout->addWidget(pEditGroup);
  m_pMainLayout->addWidget(pHealingGroup);
  //
  m_pMainLayout->setAlignment(Qt::AlignTop);
  //
  QWidget* pMainWidget = new QWidget(this);
  pMainWidget->setLayout(m_pMainLayout);
  //
  this->setWidgetResizable(true);
  this->setFrameStyle(QFrame::NoFrame);
  this->setWidget(pMainWidget);

  // Connect signals to slots.
  connect( m_widgets.Basics.pCreateSketch, SIGNAL( clicked() ),     SLOT( onCreateSketch () ) );
  connect( m_widgets.Basics.pDrawLine,     SIGNAL( toggled(bool) ), SLOT( onDrawLine(bool)   ) );
  connect( m_widgets.Basics.pDrawCircle,   SIGNAL( toggled(bool) ), SLOT( onDrawCircle(bool) ) );
  connect( m_widgets.Basics.pDrawArc,      SIGNAL( toggled(bool) ), SLOT( onDrawArc(bool)    ) );
  //
  connect( m_widgets.Constraints.pCoincident, SIGNAL( clicked() ),  SLOT( onCoincident()     ) );
  connect( m_widgets.Constraints.pTangent, SIGNAL( clicked() ),     SLOT( onTangent()        ) );
  //
  connect( m_widgets.Edit.pDeleteFaces,    SIGNAL( clicked() ), SLOT( onDeleteFaces    () ) );
  connect( m_widgets.Edit.pSuppressFaces,  SIGNAL( clicked() ), SLOT( onSuppressFaces  () ) );
  connect( m_widgets.Edit.pDefeatureFaces, SIGNAL( clicked() ), SLOT( onDefeatureFaces () ) );
  connect( m_widgets.Edit.pDetachFaces,    SIGNAL( clicked() ), SLOT( onDetachFaces    () ) );
  connect( m_widgets.Edit.pDetachAll,      SIGNAL( clicked() ), SLOT( onDetachAll      () ) );
  //
  connect( m_widgets.Healing.pSew,            SIGNAL( clicked() ), SLOT( onSew            () ) );
  connect( m_widgets.Healing.pAutoRepair,     SIGNAL( clicked() ), SLOT( onAutoRepair     () ) );
  connect( m_widgets.Healing.pMaximizeFaces,  SIGNAL( clicked() ), SLOT( onMaximizeFaces  () ) );
  connect( m_widgets.Healing.pHealSmallEdges, SIGNAL( clicked() ), SLOT( onHealSmallEdges () ) );
  connect( m_widgets.Healing.pFillGap,        SIGNAL( clicked() ), SLOT( onFillGap        () ) );
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onCreateSketch()
{
  asiEngine_Sketch api(m_model, m_notifier, m_plotter);

  Handle(asiData_GcsSketchNode) sketchNode;

  // Modify Data Model.
  m_model->OpenCommand();
  {
    sketchNode = api.CreateSketch("Sketch", gp::XOY());

    m_model->FuncExecuteAll(); // Build the sketch grid.
  }
  m_model->CommitCommand();

  // Update the viewer.
  if ( m_partViewer && m_partViewer->PrsMgr() )
    m_partViewer->PrsMgr()->Actualize(sketchNode, true);

  // The grid is not pickable outside draw mode (so it does not interfere with
  // selecting sketch entities).
  this->setGridsPickable(false);

  // Ask the host to refresh the object browser.
  emit sketchCreated();
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::refreshSnapPoints(const Handle(asiData_GcsSketchNode)& sketch)
{
  if ( m_sketchStyle.GetPointer() == nullptr || sketch.IsNull() )
    return;

  std::optional<gp_Ax3> ax;
  sketch->GetPlane(ax);
  //
  if ( !ax.has_value() )
    return;

  std::vector<gp_Pnt> pts;

  Handle(ActAPI_INode)
    elems = sketch->GetChildNode(asiData_GcsSketchNode::Child_Elements);
  //
  if ( !elems.IsNull() )
  {
    for ( Handle(ActAPI_IChildIterator) cit = elems->GetChildIterator(false); cit->More(); cit->Next() )
    {
      Handle(ActAPI_INode) el = cit->Value();
      //
      Handle(asiData_GcsLineNode)   L = Handle(asiData_GcsLineNode)  ::DownCast(el);
      Handle(asiData_GcsCircleNode) C = Handle(asiData_GcsCircleNode)::DownCast(el);
      Handle(asiData_GcsArcNode)    A = Handle(asiData_GcsArcNode)   ::DownCast(el);
      //
      if ( !L.IsNull() )
      {
        std::optional<gp_XY> p1 = L->GetPoint1(), p2 = L->GetPoint2();
        if ( p1.has_value() ) pts.push_back( ElSLib::PlaneValue(p1->X(), p1->Y(), *ax) );
        if ( p2.has_value() ) pts.push_back( ElSLib::PlaneValue(p2->X(), p2->Y(), *ax) );
      }
      else if ( !C.IsNull() )
      {
        std::optional<gp_XY> c = C->GetCenter();
        if ( c.has_value() ) pts.push_back( ElSLib::PlaneValue(c->X(), c->Y(), *ax) );
      }
      else if ( !A.IsNull() )
      {
        std::optional<gp_XY> s = A->GetStart(), e = A->GetEnd(), m = A->GetMid();
        if ( s.has_value() ) pts.push_back( ElSLib::PlaneValue(s->X(), s->Y(), *ax) );
        if ( e.has_value() ) pts.push_back( ElSLib::PlaneValue(e->X(), e->Y(), *ax) );
        if ( m.has_value() ) pts.push_back( ElSLib::PlaneValue(m->X(), m->Y(), *ax) );
      }
    }
  }

  m_sketchStyle->SetSnapPoints(pts);
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::setGridsPickable(const bool on)
{
  if ( !m_partViewer || m_partViewer->PrsMgr().GetPointer() == nullptr )
    return;

  const vtkSmartPointer<asiVisu_PrsManager>& mgr = m_partViewer->PrsMgr();

  for ( ActData_BasePartition::Iterator pit( m_model->Partition(asiEngine_Model::Partition_GcsSketch) );
        pit.More(); pit.Next() )
  {
    Handle(asiData_GcsSketchNode)
      s = Handle(asiData_GcsSketchNode)::DownCast( pit.Value() );
    //
    if ( s.IsNull() || !s->IsWellFormed() )
      continue;

    Handle(asiData_IVPointSetNode) grid = s->GetGridNode();
    //
    if ( grid.IsNull() )
      continue;

    Handle(asiVisu_Prs) prs = mgr->GetPresentation(grid);
    //
    if ( prs.IsNull() )
      continue;

    Handle(asiVisu_HPipelineList) pipelines = prs->GetPipelineList();
    //
    if ( pipelines.IsNull() )
      continue;

    for ( asiVisu_PipelineList::Iterator it( *pipelines ); it.More(); it.Next() )
    {
      const Handle(asiVisu_Pipeline)& pl = it.Value();
      //
      if ( !pl.IsNull() && pl->Actor() )
        pl->Actor()->SetPickable(on ? 1 : 0);
    }
  }
}

//-----------------------------------------------------------------------------

bool asiUI_ControlsModeling::activateSketchTool()
{
  if ( !m_partViewer || m_partViewer->PrsMgr().GetPointer() == nullptr )
    return false;

  vtkRenderer* renderer = m_partViewer->PrsMgr()->GetRenderer();
  //
  vtkRenderWindowInteractor*
    iren = renderer ? renderer->GetRenderWindow()->GetInteractor() : nullptr;
  //
  if ( !iren )
    return false;

  // Find the sketch to draw on (the first well-formed one for now).
  Handle(asiData_GcsSketchNode) sketch;
  //
  for ( ActData_BasePartition::Iterator pit( m_model->Partition(asiEngine_Model::Partition_GcsSketch) );
        pit.More(); pit.Next() )
  {
    Handle(asiData_GcsSketchNode)
      s = Handle(asiData_GcsSketchNode)::DownCast( pit.Value() );
    //
    if ( !s.IsNull() && s->IsWellFormed() )
    {
      sketch = s;
      break;
    }
  }
  //
  if ( sketch.IsNull() )
  {
    m_notifier.SendLogMessage(LogWarn(Normal) << "No sketch to draw on. Create a sketch first.");
    return false;
  }

  // Sketch plane and grid step.
  std::optional<gp_Ax3> ax;
  sketch->GetPlane(ax);
  //
  if ( !ax.has_value() )
  {
    m_notifier.SendLogMessage(LogErr(Normal) << "The sketch has no associated plane.");
    return false;
  }
  //
  const double grain =
    ActParamTool::AsReal( sketch->Parameter(asiData_GcsSketchNode::PID_GrainSize) )->GetValue();

  // Configure the shared drawing style.
  m_sketchStyle = vtkSmartPointer<asiVisu_InteractorStyleSketch>::New();
  m_sketchStyle->SetRenderer ( renderer );
  m_sketchStyle->SetPlane    ( *ax );
  m_sketchStyle->SetGrainSize( grain );

  Handle(asiEngine_Model) model    = m_model;
  asiUI_ViewerPart*       viewer   = m_partViewer;
  ActAPI_ProgressEntry    progress = m_notifier;
  ActAPI_PlotterEntry     plotter  = m_plotter;
  asiUI_ControlsModeling* self     = this;

  // Line: two endpoints -> a segment.
  m_sketchStyle->SetOnSegment(
    [self, model, viewer, sketch, progress, plotter](const gp_Pnt& p1, const gp_Pnt& p2)
    {
      std::optional<gp_Ax3> a; sketch->GetPlane(a);
      if ( !a.has_value() ) return;

      double u1 = 0., v1 = 0., u2 = 0., v2 = 0.;
      ElSLib::PlaneParameters(*a, p1, u1, v1);
      ElSLib::PlaneParameters(*a, p2, u2, v2);

      Handle(asiData_GcsLineNode) N;
      model->OpenCommand();
      {
        asiEngine_Sketch api(model, progress, plotter);
        N = api.CreateLine( gp_XY(u1, v1), gp_XY(u2, v2), sketch );
      }
      model->CommitCommand();

      if ( viewer && viewer->PrsMgr().GetPointer() )
        viewer->PrsMgr()->Actualize(N, false);

      if ( self->m_sketchStyle )
      {
        self->m_sketchStyle->AddSnapPoint(p1);
        self->m_sketchStyle->AddSnapPoint(p2);
      }
    });

  // Circle: center + point on circle.
  m_sketchStyle->SetOnCircle(
    [self, model, viewer, sketch, progress, plotter](const gp_Pnt& center, const gp_Pnt& onCircle)
    {
      std::optional<gp_Ax3> a; sketch->GetPlane(a);
      if ( !a.has_value() ) return;

      double cu = 0., cv = 0., ou = 0., ov = 0.;
      ElSLib::PlaneParameters(*a, center,   cu, cv);
      ElSLib::PlaneParameters(*a, onCircle, ou, ov);
      const double r = gp_XY(ou - cu, ov - cv).Modulus();

      Handle(asiData_GcsCircleNode) N;
      model->OpenCommand();
      {
        asiEngine_Sketch api(model, progress, plotter);
        N = api.CreateCircle( gp_XY(cu, cv), r, sketch );
      }
      model->CommitCommand();

      if ( viewer && viewer->PrsMgr().GetPointer() )
        viewer->PrsMgr()->Actualize(N, false);

      if ( self->m_sketchStyle )
        self->m_sketchStyle->AddSnapPoint(center);
    });

  // Arc: start + end + intermediate ("radius") point.
  m_sketchStyle->SetOnArc(
    [self, model, viewer, sketch, progress, plotter](const gp_Pnt& start, const gp_Pnt& end, const gp_Pnt& through)
    {
      std::optional<gp_Ax3> a; sketch->GetPlane(a);
      if ( !a.has_value() ) return;

      double su = 0., sv = 0., eu = 0., ev = 0., tu = 0., tv = 0.;
      ElSLib::PlaneParameters(*a, start,   su, sv);
      ElSLib::PlaneParameters(*a, end,     eu, ev);
      ElSLib::PlaneParameters(*a, through, tu, tv);

      Handle(asiData_GcsArcNode) N;
      model->OpenCommand();
      {
        asiEngine_Sketch api(model, progress, plotter);
        N = api.CreateArc( gp_XY(su, sv), gp_XY(eu, ev), gp_XY(tu, tv), sketch );
      }
      model->CommitCommand();

      if ( viewer && viewer->PrsMgr().GetPointer() )
        viewer->PrsMgr()->Actualize(N, false);

      if ( self->m_sketchStyle )
      {
        self->m_sketchStyle->AddSnapPoint(start);
        self->m_sketchStyle->AddSnapPoint(end);
        self->m_sketchStyle->AddSnapPoint(through);
      }
    });

  // Enter finishes the tool: untoggle the draw buttons (queued, so the style
  // is not destroyed from within its own event handler).
  m_sketchStyle->SetOnFinish(
    [self]()
    {
      QMetaObject::invokeMethod(self->m_widgets.Basics.pDrawLine,   "setChecked", Qt::QueuedConnection, Q_ARG(bool, false));
      QMetaObject::invokeMethod(self->m_widgets.Basics.pDrawCircle, "setChecked", Qt::QueuedConnection, Q_ARG(bool, false));
      QMetaObject::invokeMethod(self->m_widgets.Basics.pDrawArc,    "setChecked", Qt::QueuedConnection, Q_ARG(bool, false));
    });

  // Seed the snap targets with the endpoints of the existing elements.
  this->refreshSnapPoints(sketch);

  // Install the tool, remembering the previous interactor style.
  m_prevStyle = vtkInteractorStyle::SafeDownCast( iren->GetInteractorStyle() );
  iren->SetInteractorStyle(m_sketchStyle);

  // While drawing, the grid must be pickable (snapping targets).
  this->setGridsPickable(true);

  return true;
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::deactivateSketchTool()
{
  if ( m_partViewer && m_partViewer->PrsMgr().GetPointer() )
  {
    vtkRenderer* renderer = m_partViewer->PrsMgr()->GetRenderer();
    //
    vtkRenderWindowInteractor*
      iren = renderer ? renderer->GetRenderWindow()->GetInteractor() : nullptr;

    if ( m_sketchStyle )
      m_sketchStyle->Reset();
    //
    if ( iren && m_prevStyle )
      iren->SetInteractorStyle(m_prevStyle);
  }

  m_sketchStyle = nullptr;
  m_prevStyle   = nullptr;

  // Leaving draw mode: make the grid unpickable so it no longer competes with
  // sketch entities for selection.
  this->setGridsPickable(false);

  // Show the elements drawn during this session in the object browser.
  emit sketchModified();
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::handleDrawToggle(const asiVisu_InteractorStyleSketch::Mode mode,
                                              const bool                                on)
{
  if ( m_muteDrawToggles )
    return;

  if ( on )
  {
    // Uncheck the sibling draw buttons without tearing down the tool.
    m_muteDrawToggles = true;
    if ( mode != asiVisu_InteractorStyleSketch::Mode_Line   ) m_widgets.Basics.pDrawLine  ->setChecked(false);
    if ( mode != asiVisu_InteractorStyleSketch::Mode_Circle ) m_widgets.Basics.pDrawCircle->setChecked(false);
    if ( mode != asiVisu_InteractorStyleSketch::Mode_Arc    ) m_widgets.Basics.pDrawArc   ->setChecked(false);
    m_muteDrawToggles = false;

    // Ensure the tool is active, then switch it to the requested mode.
    if ( !m_sketchStyle && !this->activateSketchTool() )
    {
      // Activation failed: untick the button that was just pressed.
      m_muteDrawToggles = true;
      if ( mode == asiVisu_InteractorStyleSketch::Mode_Line   ) m_widgets.Basics.pDrawLine  ->setChecked(false);
      if ( mode == asiVisu_InteractorStyleSketch::Mode_Circle ) m_widgets.Basics.pDrawCircle->setChecked(false);
      if ( mode == asiVisu_InteractorStyleSketch::Mode_Arc    ) m_widgets.Basics.pDrawArc   ->setChecked(false);
      m_muteDrawToggles = false;
      return;
    }
    //
    if ( m_sketchStyle )
      m_sketchStyle->SetMode(mode);
  }
  else
  {
    // Deactivate only if no draw button remains checked.
    if ( !m_widgets.Basics.pDrawLine->isChecked()   &&
         !m_widgets.Basics.pDrawCircle->isChecked() &&
         !m_widgets.Basics.pDrawArc->isChecked() )
    {
      this->deactivateSketchTool();
    }
  }
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onDrawLine(bool on)
{
  this->handleDrawToggle(asiVisu_InteractorStyleSketch::Mode_Line, on);
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onDrawCircle(bool on)
{
  this->handleDrawToggle(asiVisu_InteractorStyleSketch::Mode_Circle, on);
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onDrawArc(bool on)
{
  this->handleDrawToggle(asiVisu_InteractorStyleSketch::Mode_Arc, on);
}

//-----------------------------------------------------------------------------

namespace
{
  //! True if the Node is a supported sketch element (line or arc).
  bool isGcsElement(const Handle(ActAPI_INode)& N)
  {
    return !N.IsNull() &&
           ( N->IsInstance( STANDARD_TYPE(asiData_GcsLineNode) ) ||
             N->IsInstance( STANDARD_TYPE(asiData_GcsArcNode) ) );
  }

  //! Enumerates the connectable endpoints of an element as (PointPos, 2D).
  void elementPoints(const Handle(ActAPI_INode)&           N,
                     std::vector< std::pair<int, gp_XY> >& pts)
  {
    Handle(asiData_GcsLineNode) ln = Handle(asiData_GcsLineNode)::DownCast(N);
    //
    if ( !ln.IsNull() )
    {
      std::optional<gp_XY> p1 = ln->GetPoint1();
      std::optional<gp_XY> p2 = ln->GetPoint2();
      //
      if ( p1.has_value() ) pts.push_back( { asiData_GcsConstraintNode::PointPos_Start, *p1 } );
      if ( p2.has_value() ) pts.push_back( { asiData_GcsConstraintNode::PointPos_End,   *p2 } );
      return;
    }

    Handle(asiData_GcsArcNode) an = Handle(asiData_GcsArcNode)::DownCast(N);
    //
    if ( !an.IsNull() )
    {
      std::optional<gp_XY> s = an->GetStart();
      std::optional<gp_XY> e = an->GetEnd();
      //
      if ( s.has_value() ) pts.push_back( { asiData_GcsConstraintNode::PointPos_Start, *s } );
      if ( e.has_value() ) pts.push_back( { asiData_GcsConstraintNode::PointPos_End,   *e } );
      return;
    }
  }
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::collectSelectedElements(std::vector<Handle(ActAPI_INode)>& elems)
{
  elems.clear();
  //
  std::set<std::string> seen;
  //
  auto add = [&](const Handle(ActAPI_HNodeList)& list)
  {
    if ( list.IsNull() )
      return;

    for ( ActAPI_HNodeList::Iterator it(*list); it.More(); it.Next() )
    {
      const Handle(ActAPI_INode)& N = it.Value();
      //
      if ( !isGcsElement(N) )
        continue;

      const std::string id( N->GetId().ToCString() );
      //
      if ( seen.insert(id).second )
        elems.push_back(N);
    }
  };

  if ( m_partViewer && m_partViewer->PrsMgr() )
    add( m_partViewer->PrsMgr()->GetHighlighted() );
  //
  if ( m_objectBrowser )
    add( m_objectBrowser->GetSelectedNodes() );
}

//-----------------------------------------------------------------------------

Handle(asiData_GcsSketchNode)
  asiUI_ControlsModeling::ownerSketch(const Handle(ActAPI_INode)& elem)
{
  if ( elem.IsNull() )
    return nullptr;

  Handle(ActAPI_INode) elemsGroup = elem->GetParentNode();
  //
  if ( elemsGroup.IsNull() )
    return nullptr;

  return Handle(asiData_GcsSketchNode)::DownCast( elemsGroup->GetParentNode() );
}

//-----------------------------------------------------------------------------

bool asiUI_ControlsModeling::selectedLineAndArc(Handle(asiData_GcsLineNode)&   lineNode,
                                                Handle(asiData_GcsArcNode)&    arcNode,
                                                Handle(asiData_GcsSketchNode)& sketchNode)
{
  std::vector<Handle(ActAPI_INode)> elems;
  this->collectSelectedElements(elems);

  lineNode.Nullify();
  arcNode.Nullify();
  //
  for ( size_t i = 0; i < elems.size(); ++i )
  {
    const Handle(ActAPI_INode)& N = elems[i];
    //
    if ( lineNode.IsNull() && N->IsInstance( STANDARD_TYPE(asiData_GcsLineNode) ) )
      lineNode = Handle(asiData_GcsLineNode)::DownCast(N);
    else if ( arcNode.IsNull() && N->IsInstance( STANDARD_TYPE(asiData_GcsArcNode) ) )
      arcNode = Handle(asiData_GcsArcNode)::DownCast(N);
  }
  //
  if ( lineNode.IsNull() || arcNode.IsNull() )
  {
    m_notifier.SendLogMessage(LogWarn(Normal) << "Please select one line and one arc (in the viewer or the browser).");
    return false;
  }

  sketchNode = this->ownerSketch(arcNode);
  Handle(asiData_GcsSketchNode) lineSketch = this->ownerSketch(lineNode);
  //
  if ( sketchNode.IsNull() || lineSketch.IsNull() ||
       !sketchNode->GetId().IsEqual( lineSketch->GetId() ) )
  {
    m_notifier.SendLogMessage(LogErr(Normal) << "The line and the arc must belong to the same sketch.");
    return false;
  }

  return true;
}

//-----------------------------------------------------------------------------

bool asiUI_ControlsModeling::selectedTwoElements(Handle(ActAPI_INode)&          a,
                                                 Handle(ActAPI_INode)&          b,
                                                 Handle(asiData_GcsSketchNode)& sketchNode)
{
  std::vector<Handle(ActAPI_INode)> elems;
  this->collectSelectedElements(elems);
  //
  if ( elems.size() < 2 )
  {
    m_notifier.SendLogMessage(LogWarn(Normal) << "Please select two elements (in the viewer or the browser).");
    return false;
  }

  a = elems[0];
  b = elems[1];

  sketchNode = this->ownerSketch(a);
  Handle(asiData_GcsSketchNode) sb = this->ownerSketch(b);
  //
  if ( sketchNode.IsNull() || sb.IsNull() ||
       !sketchNode->GetId().IsEqual( sb->GetId() ) )
  {
    m_notifier.SendLogMessage(LogErr(Normal) << "The selected elements must belong to the same sketch.");
    return false;
  }

  return true;
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onTangent()
{
  Handle(asiData_GcsLineNode)   lineNode;
  Handle(asiData_GcsArcNode)    arcNode;
  Handle(asiData_GcsSketchNode) sketchNode;
  //
  if ( !this->selectedLineAndArc(lineNode, arcNode, sketchNode) )
    return;

  // Reference list in a stable (arc, line) order for the solver bridge.
  Handle(ActAPI_HNodeList) elems = new ActAPI_HNodeList;
  elems->Append(arcNode);
  elems->Append(lineNode);

  // Create the tangency constraint (acts on whole elements: no point selectors)
  // and solve.
  this->applyAndSolve(asiData_GcsConstraintNode::ConstraintType_Tangent,
                      elems, std::vector<int>(), sketchNode);

  m_notifier.SendLogMessage(LogInfo(Normal) << "Tangency constraint created.");
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onCoincident()
{
  Handle(ActAPI_INode)          a, b;
  Handle(asiData_GcsSketchNode) sketchNode;
  //
  if ( !this->selectedTwoElements(a, b, sketchNode) )
    return;

  // Enumerate the connectable endpoints of both elements (works for any
  // combination: line+line, arc+arc, line+arc).
  std::vector< std::pair<int, gp_XY> > pa, pb;
  elementPoints(a, pa);
  elementPoints(b, pb);
  //
  if ( pa.empty() || pb.empty() )
  {
    m_notifier.SendLogMessage(LogErr(Normal) << "The selected elements have no connectable endpoints.");
    return;
  }

  // Pick the nearest endpoint pair (the corner the user drew).
  int    bi = 0, bj = 0;
  double bd = Precision::Infinite();
  //
  for ( size_t i = 0; i < pa.size(); ++i )
    for ( size_t j = 0; j < pb.size(); ++j )
    {
      const double d = ( pa[i].second - pb[j].second ).Modulus();
      //
      if ( d < bd ) { bd = d; bi = int(i); bj = int(j); }
    }

  // Reference list (a, b) with parallel point selectors.
  Handle(ActAPI_HNodeList) elems = new ActAPI_HNodeList;
  elems->Append(a);
  elems->Append(b);
  //
  std::vector<int> pointPos;
  pointPos.push_back( pa[bi].first );
  pointPos.push_back( pb[bj].first );

  // Create the coincidence constraint and solve.
  this->applyAndSolve(asiData_GcsConstraintNode::ConstraintType_Coincident,
                      elems, pointPos, sketchNode);

  m_notifier.SendLogMessage(LogInfo(Normal) << "Coincidence constraint created (gap was %1)." << bd);
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::applyAndSolve(const int                            type,
                                           const Handle(ActAPI_HNodeList)&      elems,
                                           const std::vector<int>&              pointPos,
                                           const Handle(asiData_GcsSketchNode)& sketch)
{
  asiEngine_Sketch     api   (m_model, m_notifier, m_plotter);
  asiEngine_GcsSolver  solver(m_model, m_notifier, m_plotter);

  // One transaction: create the constraint, solve, and rebuild all glyphs, so
  // the whole operation undoes atomically.
  m_model->OpenCommand();
  {
    api.CreateConstraint(type, elems, pointPos, sketch);
    solver.Solve(sketch);
    api.UpdateConstraintGlyphs(sketch);
  }
  m_model->CommitCommand();

  // Refresh the viewer (updated geometry + new glyph) and the browser.
  if ( m_partViewer && m_partViewer->PrsMgr() )
    m_partViewer->PrsMgr()->Actualize(sketch, true);

  // Re-actualizing may reset actor pickability; keep the grid unpickable
  // outside draw mode.
  this->setGridsPickable(false);

  emit sketchModified();
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onDeleteFaces()
{
  Handle(asiData_PartNode) part_n;
  TopoDS_Shape             part;
  //
  if ( !asiUI_Common::PartShape(m_model, part_n, part) ) return;

  // Get highlighted faces.
  TColStd_PackedMapOfInteger selected;
  asiEngine_Part( m_model, m_partViewer->PrsMgr() ).GetHighlightedFaces(selected);

  TIMER_NEW
  TIMER_GO

  // Delete selected faces.
  asiAlgo_SuppressFaces eraser(part);
  //
  if ( !eraser.Perform(selected, true) )
  {
    m_notifier.SendLogMessage(LogErr(Normal) << "Cannot delete faces.");
    return;
  }

  TIMER_FINISH
  TIMER_COUT_RESULT_NOTIFIER(m_notifier, "Faces deletion");

  const TopoDS_Shape& result = eraser.GetResult();

  // Update part.
  m_model->OpenCommand(); // tx start
  {
    asiEngine_Part( m_model, m_partViewer->PrsMgr() ).Update(result);
  }
  m_model->CommitCommand(); // tx commit
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onSuppressFaces()
{
  Handle(asiData_PartNode) part_n;
  TopoDS_Shape             part;
  //
  if ( !asiUI_Common::PartShape(m_model, part_n, part) ) return;

  // Get highlighted faces.
  TColStd_PackedMapOfInteger selected;
  asiEngine_Part( m_model, m_partViewer->PrsMgr() ).GetHighlightedFaces(selected);

  TIMER_NEW
  TIMER_GO

  // Suppress selected faces.
  asiAlgo_SuppressFaces eraser(part);
  //
  if ( !eraser.Perform(selected, false) )
  {
    m_notifier.SendLogMessage(LogErr(Normal) << "Cannot suppress faces.");
    return;
  }

  TIMER_FINISH
  TIMER_COUT_RESULT_NOTIFIER(m_notifier, "FULL faces deletion");

  const TopoDS_Shape& result = eraser.GetResult();

  // Update part.
  m_model->OpenCommand(); // tx start
  {
    asiEngine_Part( m_model, m_partViewer->PrsMgr() ).Update(result);
  }
  m_model->CommitCommand(); // tx commit
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onDefeatureFaces()
{
  Handle(asiData_PartNode) part_n;
  TopoDS_Shape             part;
  //
  if ( !asiUI_Common::PartShape(m_model, part_n, part) ) return;

  // Get highlighted faces.
  TColStd_PackedMapOfInteger selected;
  asiEngine_Part( m_model, m_partViewer->PrsMgr() ).GetHighlightedFaces(selected);

  // Repack faces.
  TopTools_ListOfShape faces2Kill;
  for ( TColStd_MapIteratorOfPackedMapOfInteger fit(selected); fit.More(); fit.Next() )
  {
    const TopoDS_Shape& faceSh = part_n->GetAAG()->GetMapOfFaces()( fit.Key() );
    faces2Kill.Append(faceSh);
  }

  TIMER_NEW
  TIMER_GO

  // Perform Boolean operation for face removal.
  TopoDS_Shape result;
  //
  if ( !asiAlgo_Utils::BooleanRemoveFaces( part,
                                           faces2Kill,
                                           false, // Parallel mode.
                                           true, // Whether to track history.
                                           result,
                                           m_notifier ) )
  {
    m_notifier.SendLogMessage(LogErr(Normal) << "Smart face removal failed.");

    TIMER_FINISH
    TIMER_COUT_RESULT_NOTIFIER(m_notifier, "Smart faces deletion");
    return;
  }

  TIMER_FINISH
  TIMER_COUT_RESULT_NOTIFIER(m_notifier, "Smart faces deletion");

  // Update part.
  m_model->OpenCommand(); // tx start.
  {
    asiEngine_Part( m_model, m_partViewer->PrsMgr() ).Update(result);
  }
  m_model->CommitCommand(); // tx commit.
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onDetachFaces()
{
  Handle(asiData_PartNode) part_n;
  TopoDS_Shape             part;
  //
  if ( !asiUI_Common::PartShape(m_model, part_n, part) ) return;

  // Get highlighted faces.
  TopTools_IndexedMapOfShape selected;
  asiEngine_Part( m_model, m_partViewer->PrsMgr() ).GetHighlightedSubShapes(selected);

  TIMER_NEW
  TIMER_GO

  // Deatch selected faces.
  asiAlgo_DetachFaces detacher(part);
  //
  if ( !detacher.Perform(selected) )
  {
    m_notifier.SendLogMessage(LogErr(Normal) << "Cannot detach faces.");
    return;
  }

  TIMER_FINISH
  TIMER_COUT_RESULT_MSG("Detach faces")

  const TopoDS_Shape& result = detacher.Result();

  // Update part.
  m_model->OpenCommand(); // tx start
  {
    asiEngine_Part( m_model, m_partViewer->PrsMgr() ).Update(result);
  }
  m_model->CommitCommand(); // tx commit
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onDetachAll()
{
  Handle(asiData_PartNode) part_n;
  TopoDS_Shape             part;
  //
  if ( !asiUI_Common::PartShape(m_model, part_n, part) ) return;

  TIMER_NEW
  TIMER_GO

  TopTools_IndexedMapOfShape allFaces;
  TopExp::MapShapes(part, TopAbs_FACE, allFaces);

  // Deatch selected faces.
  asiAlgo_DetachFaces detacher(part);
  //
  if ( !detacher.Perform(allFaces) )
  {
    m_notifier.SendLogMessage(LogErr(Normal) << "Cannot detach faces.");
    return;
  }

  TIMER_FINISH
  TIMER_COUT_RESULT_MSG("Detach all faces")

  const TopoDS_Shape& result = detacher.Result();

  // Update part.
  m_model->OpenCommand(); // tx start
  {
    asiEngine_Part( m_model, m_partViewer->PrsMgr() ).Update(result);
  }
  m_model->CommitCommand(); // tx commit
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onSew()
{
  Handle(asiData_PartNode) part_n;
  TopoDS_Shape             part;
  //
  if ( !asiUI_Common::PartShape(m_model, part_n, part) ) return;

  // Run dialog for sewing properties
  asiUI_DialogSewing* wSewing = new asiUI_DialogSewing(m_model, m_notifier, this);
  wSewing->exec();

  // Update viewer.
  m_partViewer->PrsMgr()->Actualize(part_n);
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onAutoRepair()
{
  Handle(asiData_PartNode) part_n;
  TopoDS_Shape             part;
  //
  if ( !asiUI_Common::PartShape(m_model, part_n, part) ) return;

  // Fix shape.
  TopoDS_Shape result = part;
  ShapeFix_Shape fix(result);
  //
  try
  {
    fix.Perform();
  }
  catch ( ... )
  {
    result = fix.Shape();
  }

  // Update part.
  m_model->OpenCommand(); // tx start
  {
    asiEngine_Part( m_model, m_partViewer->PrsMgr() ).Update(result);
  }
  m_model->CommitCommand(); // tx commit
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onMaximizeFaces()
{
  Handle(asiData_PartNode) part_n;
  TopoDS_Shape             part;
  //
  if ( !asiUI_Common::PartShape(m_model, part_n, part) ) return;

  m_model->OpenCommand();
  {
    TIMER_NEW
    TIMER_GO

    // Perform merge.
    if ( !asiAlgo_Utils::MaximizeFaces(part) )
    {
      m_notifier.SendLogMessage(LogErr(Normal) << "Face maximization failed.");
      m_model->AbortCommand();
      return;
    }

    TIMER_FINISH
    TIMER_COUT_RESULT_MSG("Face maximization")

    asiEngine_Part( m_model, m_partViewer->PrsMgr() ).Update(part);
  }
  m_model->CommitCommand();
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onHealSmallEdges()
{
  m_notifier.SendLogMessage(LogErr(Normal) << "NYI");
}

//-----------------------------------------------------------------------------

void asiUI_ControlsModeling::onFillGap()
{
  Handle(asiData_PartNode) part_n;
  TopoDS_Shape             part;
  //
  if ( !asiUI_Common::PartShape(m_model, part_n, part) ) return;

  /* ======================================================
   *  Gather free edges which should form a closed contour
   * ====================================================== */

  TColStd_PackedMapOfInteger edgeIndices;
  asiEngine_Part( m_model, m_partViewer->PrsMgr() ).GetHighlightedEdges(edgeIndices);
  //
  if ( !edgeIndices.Extent() )
  {
    m_notifier.SendLogMessage(LogErr(Normal) << "No seed edges selected.");
    return;
  }

  /* =====================
   *  Perform gap filling
   * ===================== */

  // Dialog for gap filling.
  asiUI_DialogGapFilling*
    pDlg = new asiUI_DialogGapFilling(m_model,
                                      m_partViewer->PrsMgr(),
                                      m_partViewer,
                                      m_notifier,
                                      m_plotter,
                                      this);
  pDlg->exec();

  // Update viewer.
  m_partViewer->PrsMgr()->Actualize(part_n);
}
