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
#include "asiData_GcsArcNode.h"

// asiData includes
#include "asiData_GcsSketchNode.h"

// Active Data includes
#include <ActData_ParameterFactory.h>

// OpenCascade includes
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <ElSLib.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <Precision.hxx>
#include <Standard_Failure.hxx>

//-----------------------------------------------------------------------------

asiData_GcsArcNode::asiData_GcsArcNode() : ActData_BaseNode()
{
  REGISTER_PARAMETER(Name,      PID_Name);
  REGISTER_PARAMETER(RealArray, PID_Start);
  REGISTER_PARAMETER(RealArray, PID_End);
  REGISTER_PARAMETER(RealArray, PID_Mid);
  REGISTER_PARAMETER(Shape,     PID_Shape);
}

//-----------------------------------------------------------------------------

Handle(ActAPI_INode) asiData_GcsArcNode::Instance()
{
  return new asiData_GcsArcNode();
}

//-----------------------------------------------------------------------------

void asiData_GcsArcNode::Init()
{
  this->InitParameter(PID_Name, "Name", "", ParameterFlag_IsVisible, true);

  P_RealArray(this, PID_Start)->SetArray(nullptr);
  P_RealArray(this, PID_End)  ->SetArray(nullptr);
  P_RealArray(this, PID_Mid)  ->SetArray(nullptr);
  P_Shape    (this, PID_Shape)->SetShape( TopoDS_Shape() );
}

//-----------------------------------------------------------------------------

t_extString asiData_GcsArcNode::GetName()
{
  return P_Name(this, PID_Name)->GetValue();
}

//-----------------------------------------------------------------------------

void asiData_GcsArcNode::SetName(const t_extString& name)
{
  P_Name(this, PID_Name)->SetValue(name);
}

//-----------------------------------------------------------------------------

std::optional<gp_XY> asiData_GcsArcNode::getXY(const int pid) const
{
  Handle(HRealArray) arr = P_RealArray(this, pid)->GetArray();
  //
  if ( arr.IsNull() )
    return std::nullopt;

  return gp_XY( arr->Value(0), arr->Value(1) );
}

//-----------------------------------------------------------------------------

void asiData_GcsArcNode::setXY(const int pid, const gp_XY& coords)
{
  Handle(HRealArray) arr = new HRealArray(0, 1);
  //
  arr->ChangeValue(0) = coords.X();
  arr->ChangeValue(1) = coords.Y();

  P_RealArray(this, pid)->SetArray(arr);

  this->RebuildShape();
}

//-----------------------------------------------------------------------------

std::optional<gp_XY> asiData_GcsArcNode::GetStart() const { return this->getXY(PID_Start); }
std::optional<gp_XY> asiData_GcsArcNode::GetEnd()   const { return this->getXY(PID_End);   }
std::optional<gp_XY> asiData_GcsArcNode::GetMid()   const { return this->getXY(PID_Mid);   }

void asiData_GcsArcNode::SetStart(const gp_XY& coords) { this->setXY(PID_Start, coords); }
void asiData_GcsArcNode::SetEnd  (const gp_XY& coords) { this->setXY(PID_End,   coords); }
void asiData_GcsArcNode::SetMid  (const gp_XY& coords) { this->setXY(PID_Mid,   coords); }

//-----------------------------------------------------------------------------

void asiData_GcsArcNode::RebuildShape()
{
  P_Shape(this, PID_Shape)->SetShape( this->makeEdge() );
}

//-----------------------------------------------------------------------------

TopoDS_Shape asiData_GcsArcNode::makeEdge() const
{
  std::optional<gp_XY> S = this->GetStart();
  std::optional<gp_XY> E = this->GetEnd();
  std::optional<gp_XY> M = this->GetMid();
  //
  if ( !S.has_value() || !E.has_value() || !M.has_value() )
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

  const gp_Pnt start3d = ElSLib::PlaneValue(S->X(), S->Y(), *ax);
  const gp_Pnt end3d   = ElSLib::PlaneValue(E->X(), E->Y(), *ax);
  const gp_Pnt mid3d   = ElSLib::PlaneValue(M->X(), M->Y(), *ax);

  // GC_MakeArcOfCircle throws (Standard_ConstructionError) when the points are
  // coincident or collinear. Pre-check the distances and guard with a try/catch.
  const double tol = Precision::Confusion();
  //
  if ( start3d.Distance(mid3d) < tol ||
       mid3d.Distance(end3d)   < tol ||
       start3d.Distance(end3d) < tol )
  {
    return TopoDS_Shape();
  }

  Handle(Geom_TrimmedCurve) arc;
  //
  try
  {
    GC_MakeArcOfCircle mkArc(start3d, mid3d, end3d);
    //
    if ( mkArc.IsDone() )
      arc = mkArc.Value();
  }
  catch ( Standard_Failure& )
  {
    return TopoDS_Shape();
  }

  if ( arc.IsNull() )
    return TopoDS_Shape();

  return BRepBuilderAPI_MakeEdge(arc);
}
