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
#include "asiData_GcsConstraintNode.h"

// asiData includes
#include "asiData_GcsArcNode.h"
#include "asiData_GcsLineNode.h"
#include "asiData_GcsSketchNode.h"

// Active Data includes
#include <ActData_ParameterFactory.h>

// OpenCascade includes
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <ElSLib.hxx>
#include <gp_Pnt.hxx>

//-----------------------------------------------------------------------------

asiData_GcsConstraintNode::asiData_GcsConstraintNode() : ActData_BaseNode()
{
  REGISTER_PARAMETER(Name,          PID_Name);
  REGISTER_PARAMETER(Int,           PID_Type);
  REGISTER_PARAMETER(ReferenceList, PID_Refs);
  REGISTER_PARAMETER(Real,          PID_Value);
  REGISTER_PARAMETER(Bool,          PID_Driving);
  REGISTER_PARAMETER(IntArray,      PID_PointPos);
  REGISTER_PARAMETER(Shape,         PID_Shape);
}

//-----------------------------------------------------------------------------

Handle(ActAPI_INode) asiData_GcsConstraintNode::Instance()
{
  return new asiData_GcsConstraintNode();
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintNode::Init()
{
  this->InitParameter(PID_Name, "Name", "", ParameterFlag_IsVisible, true);

  P_Int     (this, PID_Type)    ->SetValue(ConstraintType_Undefined);
  P_Real    (this, PID_Value)   ->SetValue(0.);
  P_Bool    (this, PID_Driving) ->SetValue(true);
  P_IntArray(this, PID_PointPos)->SetArray(nullptr);
  P_Shape   (this, PID_Shape)   ->SetShape( TopoDS_Shape() );
}

//-----------------------------------------------------------------------------

t_extString asiData_GcsConstraintNode::GetName()
{
  return P_Name(this, PID_Name)->GetValue();
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintNode::SetName(const t_extString& name)
{
  P_Name(this, PID_Name)->SetValue(name);
}

//-----------------------------------------------------------------------------

int asiData_GcsConstraintNode::GetConstraintType() const
{
  return P_Int(this, PID_Type)->GetValue();
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintNode::SetConstraintType(const int type)
{
  P_Int(this, PID_Type)->SetValue(type);
}

//-----------------------------------------------------------------------------

double asiData_GcsConstraintNode::GetValue() const
{
  return P_Real(this, PID_Value)->GetValue();
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintNode::SetValue(const double value)
{
  P_Real(this, PID_Value)->SetValue(value);
}

//-----------------------------------------------------------------------------

bool asiData_GcsConstraintNode::IsDriving() const
{
  return P_Bool(this, PID_Driving)->GetValue() ? true : false;
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintNode::SetDriving(const bool on)
{
  P_Bool(this, PID_Driving)->SetValue(on);
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintNode::AddRef(const Handle(ActAPI_INode)& elem)
{
  if ( elem.IsNull() )
    return;

  ActParamTool::AsReferenceList( this->Parameter(PID_Refs) )->AddTarget(elem);
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintNode::GetRefs(Handle(ActAPI_HNodeList)& elems) const
{
  elems = new ActAPI_HNodeList;

  Handle(ActData_ReferenceListParameter)
    refs = ActParamTool::AsReferenceList( this->Parameter(PID_Refs) );
  //
  if ( refs.IsNull() )
    return;

  Handle(ActAPI_HDataCursorList) targets = refs->GetTargets();
  //
  if ( targets.IsNull() )
    return;

  for ( ActAPI_HDataCursorList::Iterator it(*targets); it.More(); it.Next() )
  {
    Handle(ActAPI_INode) n = Handle(ActAPI_INode)::DownCast( it.Value() );
    //
    if ( !n.IsNull() )
      elems->Append(n);
  }
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintNode::SetPointPositions(const std::vector<int>& positions)
{
  if ( positions.empty() )
  {
    P_IntArray(this, PID_PointPos)->SetArray(nullptr);
    return;
  }

  Handle(HIntArray) arr = new HIntArray( 0, int( positions.size() ) - 1, 0 );
  //
  for ( size_t i = 0; i < positions.size(); ++i )
    arr->ChangeValue( int(i) ) = positions[i];

  P_IntArray(this, PID_PointPos)->SetArray(arr);
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintNode::GetPointPositions(std::vector<int>& positions) const
{
  positions.clear();

  Handle(HIntArray) arr = P_IntArray(this, PID_PointPos)->GetArray();
  //
  if ( arr.IsNull() )
    return;

  for ( int i = arr->Lower(); i <= arr->Upper(); ++i )
    positions.push_back( arr->Value(i) );
}

//-----------------------------------------------------------------------------

namespace
{
  //! Returns the 2D coordinates of the requested point of an element Node.
  bool pointOfElement(const Handle(ActAPI_INode)& elem, const int pos, gp_XY& uv)
  {
    Handle(asiData_GcsLineNode) ln = Handle(asiData_GcsLineNode)::DownCast(elem);
    //
    if ( !ln.IsNull() )
    {
      std::optional<gp_XY> p;
      //
      if ( pos == asiData_GcsConstraintNode::PointPos_Start ) p = ln->GetPoint1();
      else if ( pos == asiData_GcsConstraintNode::PointPos_End ) p = ln->GetPoint2();
      //
      if ( !p.has_value() ) return false;
      uv = *p; return true;
    }

    Handle(asiData_GcsArcNode) an = Handle(asiData_GcsArcNode)::DownCast(elem);
    //
    if ( !an.IsNull() )
    {
      std::optional<gp_XY> p;
      //
      if ( pos == asiData_GcsConstraintNode::PointPos_Start ) p = an->GetStart();
      else if ( pos == asiData_GcsConstraintNode::PointPos_End ) p = an->GetEnd();
      //
      if ( !p.has_value() ) return false;
      uv = *p; return true;
    }

    return false;
  }
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintNode::RebuildGlyph()
{
  P_Shape(this, PID_Shape)->SetShape( this->makeGlyph() );
}

//-----------------------------------------------------------------------------

TCollection_AsciiString asiData_GcsConstraintNode::GetGlyphLabel() const
{
  // "S" (for "smooth") marks a tangency. Coincidence uses a dot marker, not a
  // label.
  if ( this->GetConstraintType() == ConstraintType_Tangent )
    return "S";

  return "";
}

//-----------------------------------------------------------------------------

bool asiData_GcsConstraintNode::GetGlyphAnchor(gp_Pnt& anchor) const
{
  // Resolve the sketch plane: constraint -> Constraints group -> Sketch.
  Handle(ActAPI_INode) group = this->GetParentNode();
  //
  Handle(asiData_GcsSketchNode)
    sketch = group.IsNull() ? nullptr
           : Handle(asiData_GcsSketchNode)::DownCast( group->GetParentNode() );
  //
  if ( sketch.IsNull() )
    return false;

  std::optional<gp_Ax3> ax;
  sketch->GetPlane(ax);
  //
  if ( !ax.has_value() )
    return false;

  Handle(ActAPI_HNodeList) refs;
  this->GetRefs(refs);
  //
  if ( refs.IsNull() || refs->IsEmpty() )
    return false;

  const int type = this->GetConstraintType();

  gp_XY uv;
  //
  if ( type == ConstraintType_Coincident )
  {
    // The joint: both referenced points coincide after solving.
    std::vector<int> pos;
    this->GetPointPositions(pos);
    //
    if ( pos.empty() || !pointOfElement( refs->First(), pos[0], uv ) )
      return false;
  }
  else if ( type == ConstraintType_Tangent )
  {
    // Anchor the "S" label at the smooth joint: the arc endpoint closest to the
    // line (that is where the tangency is meaningful).
    Handle(asiData_GcsArcNode)  an;
    Handle(asiData_GcsLineNode) ln;
    //
    for ( ActAPI_HNodeList::Iterator it(*refs); it.More(); it.Next() )
    {
      if ( an.IsNull() ) an = Handle(asiData_GcsArcNode) ::DownCast( it.Value() );
      if ( ln.IsNull() ) ln = Handle(asiData_GcsLineNode)::DownCast( it.Value() );
    }
    //
    if ( an.IsNull() || ln.IsNull() )
      return false;

    std::optional<gp_XY> as = an->GetStart();
    std::optional<gp_XY> ae = an->GetEnd();
    std::optional<gp_XY> p1 = ln->GetPoint1();
    std::optional<gp_XY> p2 = ln->GetPoint2();
    //
    if ( !as.has_value() || !ae.has_value() || !p1.has_value() || !p2.has_value() )
      return false;

    const gp_XY arcPts [2] = { *as, *ae };
    const gp_XY linePts[2] = { *p1, *p2 };
    //
    double best = 1.0e100;
    //
    for ( int i = 0; i < 2; ++i )
      for ( int j = 0; j < 2; ++j )
      {
        const double d = ( arcPts[i] - linePts[j] ).Modulus();
        //
        if ( d < best ) { best = d; uv = arcPts[i]; }
      }
  }
  else
    return false;

  anchor = ElSLib::PlaneValue(uv.X(), uv.Y(), *ax);
  return true;
}

//-----------------------------------------------------------------------------

TopoDS_Shape asiData_GcsConstraintNode::makeGlyph() const
{
  // A dot marker is drawn only for coincidence (at the joint). Tangency is
  // shown by its "S" text label instead (see GetGlyphLabel/GetGlyphAnchor).
  if ( this->GetConstraintType() != ConstraintType_Coincident )
    return TopoDS_Shape();

  gp_Pnt p3d;
  //
  if ( !this->GetGlyphAnchor(p3d) )
    return TopoDS_Shape();

  return BRepBuilderAPI_MakeVertex(p3d);
}
