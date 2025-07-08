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
#include <asiData_GcsElemsNode.h>
#include <asiData_IVPointSetNode.h>

// Active Data includes
#include <ActData_UniqueNodeName.h>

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

  // Add as child to the Root Node.
  m_model->GetRootNode()->AddChildNode(N);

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
