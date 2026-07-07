//-----------------------------------------------------------------------------
// Created on: 06 July 2025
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

// Own include
#include "asiEngine_Sketch.h"

// asiEngine includes
#include "asiEngine_BuildSketchGridFunc.h"
#include "asiEngine_IV.h"

// asiData includes
#include <asiData_GcsConstraintNode.h>
#include <asiData_GcsConstraintsNode.h>
#include <asiData_GcsElemsNode.h>
#include <asiData_IVPointSetNode.h>

// Active Data includes
#include <ActData_ParameterFactory.h>
#include <ActData_UniqueNodeName.h>

// OpenCascade includes
#include <BRep_Builder.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <gp_Pln.hxx>
#include <Precision.hxx>
#include <ShapeAnalysis_FreeBounds.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopTools_HSequenceOfShape.hxx>

//-----------------------------------------------------------------------------

namespace
{
  //! Extracts the B-rep edge stored in a sketch element node (line/arc/circle).
  TopoDS_Shape elementShape(const Handle(ActAPI_INode)& N)
  {
    Handle(asiData_GcsLineNode) L = Handle(asiData_GcsLineNode)::DownCast(N);
    if ( !L.IsNull() )
      return ActParamTool::AsShape( L->Parameter(asiData_GcsLineNode::PID_Shape) )->GetShape();

    Handle(asiData_GcsCircleNode) C = Handle(asiData_GcsCircleNode)::DownCast(N);
    if ( !C.IsNull() )
      return ActParamTool::AsShape( C->Parameter(asiData_GcsCircleNode::PID_Shape) )->GetShape();

    Handle(asiData_GcsArcNode) A = Handle(asiData_GcsArcNode)::DownCast(N);
    if ( !A.IsNull() )
      return ActParamTool::AsShape( A->Parameter(asiData_GcsArcNode::PID_Shape) )->GetShape();

    return TopoDS_Shape();
  }
}

//-----------------------------------------------------------------------------

Handle(asiData_ModelingNode) asiEngine_Sketch::CreateModeling()
{
  // Create Node.
  Handle(asiData_ModelingNode)
    N = Handle(asiData_ModelingNode)::DownCast( asiData_ModelingNode::Instance() );
  //
  m_model->Partition(asiEngine_Model::Partition_Modeling)->AddNode(N);

  // Initialize.
  N->Init();
  N->SetName("Modeling");

  // Add as child to the Root Node.
  m_model->GetRootNode()->AddChildNode(N);

  return N;
}

//-----------------------------------------------------------------------------

Handle(asiData_ModelingNode) asiEngine_Sketch::GetModeling() const
{
  Handle(ActAPI_IPartition)
    P = m_model->Partition(asiEngine_Model::Partition_Modeling);
  //
  for ( ActData_BasePartition::Iterator pit(P); pit.More(); )
  {
    return Handle(asiData_ModelingNode)::DownCast( pit.Value() );
  }

  return nullptr;
}

//-----------------------------------------------------------------------------

Handle(asiData_ModelingNode) asiEngine_Sketch::FindModeling()
{
  Handle(asiData_ModelingNode) modeling_n = this->GetModeling();
  //
  if ( modeling_n.IsNull() )
    modeling_n = this->CreateModeling();

  return modeling_n;
}

//-----------------------------------------------------------------------------

Handle(asiData_GcsSketchesNode) asiEngine_Sketch::CreateSketches()
{
  // Create Node.
  Handle(asiData_GcsSketchesNode)
    N = Handle(asiData_GcsSketchesNode)::DownCast( asiData_GcsSketchesNode::Instance() );
  //
  m_model->Partition(asiEngine_Model::Partition_GcsSketches)->AddNode(N);

  // Initialize.
  N->Init();
  N->SetName("Sketches");

  // Add as child to the Modeling branch Node.
  this->FindModeling()->AddChildNode(N);

  return N;
}

//-----------------------------------------------------------------------------

Handle(asiData_GcsSketchesNode) asiEngine_Sketch::GetSketches() const
{
  Handle(ActAPI_IPartition)
    P = m_model->Partition(asiEngine_Model::Partition_GcsSketches);
  //
  for ( ActData_BasePartition::Iterator pit(P); pit.More(); )
  {
    Handle(asiData_GcsSketchesNode)
      N = Handle(asiData_GcsSketchesNode)::DownCast( pit.Value() );
    //
    return N;
  }

  return nullptr;
}

//-----------------------------------------------------------------------------

Handle(asiData_GcsSketchesNode) asiEngine_Sketch::FindSketches()
{
  Handle(asiData_GcsSketchesNode) sketches_n = this->GetSketches();
  //
  if ( sketches_n.IsNull() )
    sketches_n = this->CreateSketches();

  return sketches_n;
}

//-----------------------------------------------------------------------------

Handle(asiData_GcsSketchNode)
  asiEngine_Sketch::CreateSketch(const std::string& name,
                                 const gp_Ax3&      axes)
{
  // Create Node.
  Handle(asiData_GcsSketchNode)
    N = Handle(asiData_GcsSketchNode)::DownCast( asiData_GcsSketchNode::Instance() );
  //
  m_model->Partition(asiEngine_Model::Partition_GcsSketch)->AddNode(N);

  // Initialize.
  N->Init();
  N->SetPlane( axes );
  N->SetName( name.c_str() );

  // Add grid.
  asiEngine_IV iv(m_model, m_progress, m_plotter);
  //
  Handle(asiData_IVPointSetNode)
    GN = iv.Create_PointSet(nullptr, "Grid", false);
  //
  GN->SetColor( ActAPI_Color::ColorToInt(120., 120., 120.) );
  GN->SetHasColor( true );
  GN->SetPointSize( 3. );
  //
  N->AddChildNode(GN);

  // Attach tree function to rebuild the grid.
  N->ConnectTreeFunction( asiData_GcsSketchNode::PID_BuildGridFunc,
                          asiEngine_BuildSketchGridFunc::GUID(),
                          ActParamStream() << N->Parameter(asiData_GcsSketchNode::PID_PlaneParameters)
                                           << N->Parameter(asiData_GcsSketchNode::PID_HalfExtent)
                                           << N->Parameter(asiData_GcsSketchNode::PID_GrainSize),
                          ActParamStream() << GN->Parameter(asiData_IVPointSetNode::PID_Geometry) );

  // Add a group for geometric elements.
  Handle(asiData_GcsElemsNode)
    EN = Handle(asiData_GcsElemsNode)::DownCast( asiData_GcsElemsNode::Instance() );
  //
  m_model->Partition(asiEngine_Model::Partition_GcsElems)->AddNode(EN);
  //
  EN->Init();
  EN->SetUserFlags(NodeFlag_IsStructural);
  EN->SetName("Elements");
  //
  N->AddChildNode(EN);

  // Add a group for geometric constraints.
  Handle(asiData_GcsConstraintsNode)
    CN = Handle(asiData_GcsConstraintsNode)::DownCast( asiData_GcsConstraintsNode::Instance() );
  //
  m_model->Partition(asiEngine_Model::Partition_GcsConstraints)->AddNode(CN);
  //
  CN->Init();
  CN->SetUserFlags(NodeFlag_IsStructural);
  CN->SetName("Constraints");
  //
  N->AddChildNode(CN);

  // Add as child to the Sketches Node.
  this->FindSketches()->AddChildNode(N);

  return N;
}

//-----------------------------------------------------------------------------

Handle(asiData_GcsLineNode)
  asiEngine_Sketch::CreateLine(const gp_XY&                         P1,
                               const gp_XY&                         P2,
                               const Handle(asiData_GcsSketchNode)& sketch)
{
  // Create Node.
  Handle(asiData_GcsLineNode)
    N = Handle(asiData_GcsLineNode)::DownCast( asiData_GcsLineNode::Instance() );
  //
  m_model->Partition(asiEngine_Model::Partition_GcsLine)->AddNode(N);

  // Elements Node.
  Handle(ActAPI_INode)
    elemsNode = sketch->GetChildNode(asiData_GcsSketchNode::Child_Elements);

  // Generate unique name
  t_extString name = "l";
  name = ActData_UniqueNodeName::Generate(ActData_SiblingNodes::CreateForChild(N, elemsNode), name);

  // Initialize.
  N->Init();
  N->SetName(name);
  N->SetPoint1(P1);
  N->SetPoint2(P2);
  N->SetUserFlags(NodeFlag_IsPresentedInPartView |
                  NodeFlag_IsPresentationVisible |
                  NodeFlag_IsStructural);

  // Add under the "Elements" Node.
  elemsNode->AddChildNode(N);

  // Rebuild shape once the parent sketch plane is defined.
  N->RebuildShape();

  return N;
}

//-----------------------------------------------------------------------------

Handle(asiData_GcsCircleNode)
  asiEngine_Sketch::CreateCircle(const gp_XY&                         center,
                                 const double                         radius,
                                 const Handle(asiData_GcsSketchNode)& sketch)
{
  Handle(asiData_GcsCircleNode)
    N = Handle(asiData_GcsCircleNode)::DownCast( asiData_GcsCircleNode::Instance() );
  //
  m_model->Partition(asiEngine_Model::Partition_GcsCircle)->AddNode(N);

  Handle(ActAPI_INode)
    elemsNode = sketch->GetChildNode(asiData_GcsSketchNode::Child_Elements);

  t_extString name = "c";
  name = ActData_UniqueNodeName::Generate(ActData_SiblingNodes::CreateForChild(N, elemsNode), name);

  N->Init();
  N->SetName(name);
  N->SetCenter(center);
  N->SetRadius(radius);
  N->SetUserFlags(NodeFlag_IsPresentedInPartView |
                  NodeFlag_IsPresentationVisible |
                  NodeFlag_IsStructural);

  elemsNode->AddChildNode(N);

  // Rebuild shape once the parent sketch plane is defined.
  N->RebuildShape();

  return N;
}

//-----------------------------------------------------------------------------

Handle(asiData_GcsArcNode)
  asiEngine_Sketch::CreateArc(const gp_XY&                         start,
                              const gp_XY&                         end,
                              const gp_XY&                         mid,
                              const Handle(asiData_GcsSketchNode)& sketch)
{
  Handle(asiData_GcsArcNode)
    N = Handle(asiData_GcsArcNode)::DownCast( asiData_GcsArcNode::Instance() );
  //
  m_model->Partition(asiEngine_Model::Partition_GcsArc)->AddNode(N);

  Handle(ActAPI_INode)
    elemsNode = sketch->GetChildNode(asiData_GcsSketchNode::Child_Elements);

  t_extString name = "a";
  name = ActData_UniqueNodeName::Generate(ActData_SiblingNodes::CreateForChild(N, elemsNode), name);

  N->Init();
  N->SetName(name);
  N->SetStart(start);
  N->SetEnd(end);
  N->SetMid(mid);
  N->SetUserFlags(NodeFlag_IsPresentedInPartView |
                  NodeFlag_IsPresentationVisible |
                  NodeFlag_IsStructural);

  elemsNode->AddChildNode(N);

  // Rebuild shape once the parent sketch plane is defined.
  N->RebuildShape();

  return N;
}

//-----------------------------------------------------------------------------

Handle(asiData_GcsConstraintsNode)
  asiEngine_Sketch::GetConstraints(const Handle(asiData_GcsSketchNode)& sketch)
{
  if ( sketch.IsNull() )
    return nullptr;

  return Handle(asiData_GcsConstraintsNode)::DownCast(
    sketch->GetChildNode(asiData_GcsSketchNode::Child_Constraints) );
}

//-----------------------------------------------------------------------------

Handle(asiData_GcsConstraintNode)
  asiEngine_Sketch::CreateConstraint(const int                            type,
                                     const Handle(ActAPI_HNodeList)&      elems,
                                     const std::vector<int>&              pointPos,
                                     const Handle(asiData_GcsSketchNode)& sketch)
{
  // Constraints group Node.
  Handle(asiData_GcsConstraintsNode) constrNode = this->GetConstraints(sketch);
  //
  if ( constrNode.IsNull() )
    return nullptr;

  // Create Node.
  Handle(asiData_GcsConstraintNode)
    N = Handle(asiData_GcsConstraintNode)::DownCast( asiData_GcsConstraintNode::Instance() );
  //
  m_model->Partition(asiEngine_Model::Partition_GcsConstraint)->AddNode(N);

  // Generate unique name.
  t_extString name = "constr";
  name = ActData_UniqueNodeName::Generate(ActData_SiblingNodes::CreateForChild(N, constrNode), name);

  // Initialize.
  N->Init();
  N->SetName(name);
  N->SetConstraintType(type);
  N->SetUserFlags(NodeFlag_IsPresentedInPartView |
                  NodeFlag_IsPresentationVisible |
                  NodeFlag_IsStructural);

  // Reference the constrained elements.
  if ( !elems.IsNull() )
    for ( ActAPI_HNodeList::Iterator it(*elems); it.More(); it.Next() )
      N->AddRef( it.Value() );

  // Store the per-reference point selectors (if any).
  N->SetPointPositions(pointPos);

  // Add under the "Constraints" Node.
  constrNode->AddChildNode(N);

  // Build the glyph now (needs the parent chain to resolve the sketch plane).
  N->RebuildGlyph();

  return N;
}

//-----------------------------------------------------------------------------

void asiEngine_Sketch::UpdateConstraintGlyphs(const Handle(asiData_GcsSketchNode)& sketch)
{
  Handle(asiData_GcsConstraintsNode) group = this->GetConstraints(sketch);
  //
  if ( group.IsNull() )
    return;

  for ( Handle(ActAPI_IChildIterator) cit = group->GetChildIterator(); cit->More(); cit->Next() )
  {
    Handle(asiData_GcsConstraintNode)
      c = Handle(asiData_GcsConstraintNode)::DownCast( cit->Value() );
    //
    if ( !c.IsNull() && c->IsWellFormed() )
      c->RebuildGlyph();
  }
}

//-----------------------------------------------------------------------------

TopoDS_Shape asiEngine_Sketch::AsShape(const Handle(asiData_GcsSketchNode)& sketch,
                                       const bool                           makeFace)
{
  if ( sketch.IsNull() )
    return TopoDS_Shape();

  Handle(ActAPI_INode)
    elemsNode = sketch->GetChildNode(asiData_GcsSketchNode::Child_Elements);
  //
  if ( elemsNode.IsNull() )
    return TopoDS_Shape();

  // Collect all element edges.
  Handle(TopTools_HSequenceOfShape) edges = new TopTools_HSequenceOfShape;
  //
  for ( Handle(ActAPI_IChildIterator) cit = elemsNode->GetChildIterator(); cit->More(); cit->Next() )
  {
    Handle(ActAPI_INode) N = cit->Value();
    //
    if ( N.IsNull() || !N->IsWellFormed() )
      continue;

    TopoDS_Shape sh = elementShape(N);
    //
    if ( !sh.IsNull() && (sh.ShapeType() == TopAbs_EDGE) )
      edges->Append(sh);
  }
  //
  if ( edges->IsEmpty() )
    return TopoDS_Shape();

  // Join the connected edges into wires.
  Handle(TopTools_HSequenceOfShape) wires;
  ShapeAnalysis_FreeBounds::ConnectEdgesToWires(edges, 100.*Precision::Confusion(), false, wires);

  // Sketch plane (for optional face building).
  std::optional<gp_Ax3> ax;
  sketch->GetPlane(ax);

  // Assemble the result into a compound.
  TopoDS_Compound comp;
  BRep_Builder    bb;
  bb.MakeCompound(comp);
  //
  if ( !wires.IsNull() && !wires->IsEmpty() )
  {
    for ( int i = 1; i <= wires->Length(); ++i )
    {
      const TopoDS_Shape& w = wires->Value(i);

      // Build a planar face from each closed wire when requested.
      if ( makeFace && ax.has_value() && (w.ShapeType() == TopAbs_WIRE) && w.Closed() )
      {
        BRepBuilderAPI_MakeFace mkFace( gp_Pln(*ax), TopoDS::Wire(w), true );
        //
        if ( mkFace.IsDone() )
        {
          bb.Add( comp, mkFace.Face() );
          continue;
        }
      }

      bb.Add( comp, w );
    }
  }
  else
    for ( int i = 1; i <= edges->Length(); ++i )
      bb.Add( comp, edges->Value(i) );

  return comp;
}

//-----------------------------------------------------------------------------

void asiEngine_Sketch::Clean_All()
{
  Handle(asiData_ModelingNode) modeling_n = this->GetModeling();
  //
  if ( modeling_n.IsNull() )
    return;

  // Collect the whole subtree of the Modeling branch. The recursive child
  // iterator yields nodes in pre-order (each parent before its children), so
  // prepending to the list gives the reverse (descendants before ancestors),
  // which lets us delete bottom-up regardless of whether DeleteNode() cascades.
  // Ill-formed nodes are skipped: some children (e.g., the grid point sets) are
  // also owned by the Imperative Viewer branch and may already be gone by the
  // time this runs.
  ActAPI_NodeList nodesToDelete;
  //
  for ( Handle(ActAPI_IChildIterator) cit = modeling_n->GetChildIterator(true);
        cit->More(); cit->Next() )
  {
    Handle(ActAPI_INode) N = cit->Value();
    //
    if ( N.IsNull() || !N->IsWellFormed() )
      continue;
    //
    nodesToDelete.Prepend(N);
  }

  // Delete the descendants, then the Modeling Node itself.
  for ( ActAPI_NodeList::Iterator nit(nodesToDelete); nit.More(); nit.Next() )
    m_model->DeleteNode( nit.Value()->GetId() );
  //
  m_model->DeleteNode( modeling_n->GetId() );
}
