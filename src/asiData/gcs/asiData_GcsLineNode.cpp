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

// Own include
#include "asiData_GcsLineNode.h"

// asiData includes
#include "asiData_GcsSketchNode.h"

// Active Data includes
#include <ActData_ParameterFactory.h>

// OpenCascade includes
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <ElSLib.hxx>

//-----------------------------------------------------------------------------

asiData_GcsLineNode::asiData_GcsLineNode() : ActData_BaseNode()
{
  REGISTER_PARAMETER(Name,      PID_Name);
  REGISTER_PARAMETER(RealArray, PID_P1);
  REGISTER_PARAMETER(RealArray, PID_P2);
  REGISTER_PARAMETER(Shape,     PID_Shape);
}

//-----------------------------------------------------------------------------

Handle(ActAPI_INode) asiData_GcsLineNode::Instance()
{
  return new asiData_GcsLineNode();
}

//-----------------------------------------------------------------------------

void asiData_GcsLineNode::Init()
{
  this->InitParameter(PID_Name, "Name", "", ParameterFlag_IsVisible, true);

  // The line segment is initially degenerated.
  P_RealArray(this, PID_P1)->SetArray(nullptr);
  P_RealArray(this, PID_P2)->SetArray(nullptr);

  // Null shape in the beginning.
  P_Shape(this, PID_Shape)->SetShape( TopoDS_Shape() );
}

//-----------------------------------------------------------------------------

t_extString asiData_GcsLineNode::GetName()
{
  return P_Name(this, PID_Name)->GetValue();
}

//-----------------------------------------------------------------------------

void asiData_GcsLineNode::SetName(const t_extString& name)
{
  P_Name(this, PID_Name)->SetValue(name);
}

//-----------------------------------------------------------------------------

std::optional<gp_XY> asiData_GcsLineNode::GetPoint1() const
{
  Handle(HRealArray) arr = P_RealArray(this, PID_P1)->GetArray();
  //
  if ( arr.IsNull() )
  {
    return std::nullopt;
  }

  return gp_XY( arr->Value(0), arr->Value(1) );
}

//-----------------------------------------------------------------------------

void asiData_GcsLineNode::SetPoint1(const gp_XY& coords)
{
  Handle(HRealArray) arr = new HRealArray(0, 1);
  //
  arr->ChangeValue(0) = coords.X();
  arr->ChangeValue(1) = coords.Y();

  // Set coordinates.
  P_RealArray(this, PID_P1)->SetArray(arr);

  // Build edge.
  this->RebuildShape();
}

//-----------------------------------------------------------------------------

std::optional<gp_XY> asiData_GcsLineNode::GetPoint2() const
{
  Handle(HRealArray) arr = P_RealArray(this, PID_P2)->GetArray();
  //
  if ( arr.IsNull() )
  {
    return std::nullopt;
  }

  return gp_XY( arr->Value(0), arr->Value(1) );
}

//-----------------------------------------------------------------------------

void asiData_GcsLineNode::SetPoint2(const gp_XY& coords)
{
  Handle(HRealArray) arr = new HRealArray(0, 1);
  //
  arr->ChangeValue(0) = coords.X();
  arr->ChangeValue(1) = coords.Y();

  // Set coordinates.
  P_RealArray(this, PID_P2)->SetArray(arr);

  // Build edge.
  this->RebuildShape();
}

//-----------------------------------------------------------------------------

void asiData_GcsLineNode::RebuildShape()
{
  P_Shape(this, PID_Shape)->SetShape( this->makeEdge() );
}

//-----------------------------------------------------------------------------

TopoDS_Shape asiData_GcsLineNode::makeEdge() const
{
  std::optional<gp_XY> P1 = this->GetPoint1();
  std::optional<gp_XY> P2 = this->GetPoint2();
  //
  if ( !P1.has_value() || !P2.has_value() )
    return TopoDS_Shape();

  std::optional<gp_Ax3> ax;

  // Step two levels up for the parent sketch.
  Handle(ActAPI_INode) elemsNode = this->GetParentNode();
  //
  if ( elemsNode.IsNull() )
    return TopoDS_Shape();
  //
  Handle(asiData_GcsSketchNode)
    sketchNode = Handle(asiData_GcsSketchNode)::DownCast( elemsNode->GetParentNode() );
  //
  if ( sketchNode.IsNull() )
    return TopoDS_Shape();

  // Get the sketch definition plane.
  sketchNode->GetPlane(ax);
  //
  if ( !ax.has_value() )
    return TopoDS_Shape();

  gp_Pnt P1_3d = ElSLib::PlaneValue(P1->X(), P1->Y(), *ax);
  gp_Pnt P2_3d = ElSLib::PlaneValue(P2->X(), P2->Y(), *ax);

  return BRepBuilderAPI_MakeEdge(P1_3d, P2_3d);
}
