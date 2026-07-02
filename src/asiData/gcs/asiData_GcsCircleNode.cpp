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
#include "asiData_GcsCircleNode.h"

// asiData includes
#include "asiData_GcsSketchNode.h"

// Active Data includes
#include <ActData_ParameterFactory.h>

// OpenCascade includes
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <ElSLib.hxx>
#include <gp_Circ.hxx>
#include <Precision.hxx>

//-----------------------------------------------------------------------------

asiData_GcsCircleNode::asiData_GcsCircleNode() : ActData_BaseNode()
{
  REGISTER_PARAMETER(Name,      PID_Name);
  REGISTER_PARAMETER(RealArray, PID_Center);
  REGISTER_PARAMETER(Real,      PID_Radius);
  REGISTER_PARAMETER(Shape,     PID_Shape);
}

//-----------------------------------------------------------------------------

Handle(ActAPI_INode) asiData_GcsCircleNode::Instance()
{
  return new asiData_GcsCircleNode();
}

//-----------------------------------------------------------------------------

void asiData_GcsCircleNode::Init()
{
  this->InitParameter(PID_Name, "Name", "", ParameterFlag_IsVisible, true);

  P_RealArray(this, PID_Center)->SetArray(nullptr);
  P_Real     (this, PID_Radius)->SetValue(0.);
  P_Shape    (this, PID_Shape) ->SetShape( TopoDS_Shape() );
}

//-----------------------------------------------------------------------------

t_extString asiData_GcsCircleNode::GetName()
{
  return P_Name(this, PID_Name)->GetValue();
}

//-----------------------------------------------------------------------------

void asiData_GcsCircleNode::SetName(const t_extString& name)
{
  P_Name(this, PID_Name)->SetValue(name);
}

//-----------------------------------------------------------------------------

std::optional<gp_XY> asiData_GcsCircleNode::GetCenter() const
{
  Handle(HRealArray) arr = P_RealArray(this, PID_Center)->GetArray();
  //
  if ( arr.IsNull() )
    return std::nullopt;

  return gp_XY( arr->Value(0), arr->Value(1) );
}

//-----------------------------------------------------------------------------

void asiData_GcsCircleNode::SetCenter(const gp_XY& coords)
{
  Handle(HRealArray) arr = new HRealArray(0, 1);
  //
  arr->ChangeValue(0) = coords.X();
  arr->ChangeValue(1) = coords.Y();

  P_RealArray(this, PID_Center)->SetArray(arr);

  this->RebuildShape();
}

//-----------------------------------------------------------------------------

double asiData_GcsCircleNode::GetRadius() const
{
  return P_Real(this, PID_Radius)->GetValue();
}

//-----------------------------------------------------------------------------

void asiData_GcsCircleNode::SetRadius(const double radius)
{
  P_Real(this, PID_Radius)->SetValue(radius);

  this->RebuildShape();
}

//-----------------------------------------------------------------------------

void asiData_GcsCircleNode::RebuildShape()
{
  P_Shape(this, PID_Shape)->SetShape( this->makeEdge() );
}

//-----------------------------------------------------------------------------

TopoDS_Shape asiData_GcsCircleNode::makeEdge() const
{
  std::optional<gp_XY> C = this->GetCenter();
  const double         r = this->GetRadius();
  //
  if ( !C.has_value() || r < Precision::Confusion() )
    return TopoDS_Shape();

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

  std::optional<gp_Ax3> ax;
  sketchNode->GetPlane(ax);
  //
  if ( !ax.has_value() )
    return TopoDS_Shape();

  const gp_Pnt center3d = ElSLib::PlaneValue(C->X(), C->Y(), *ax);
  const gp_Circ circ( gp_Ax2(center3d, ax->Direction()), r );

  return BRepBuilderAPI_MakeEdge(circ);
}
