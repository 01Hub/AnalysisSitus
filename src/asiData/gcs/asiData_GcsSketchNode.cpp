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
#include "asiData_GcsSketchNode.h"

// asiData includes
#include "asiData_IVPointSetNode.h"

// Active Data includes
#include <ActData_ParameterFactory.h>

//-----------------------------------------------------------------------------

asiData_GcsSketchNode::asiData_GcsSketchNode() : ActData_BaseNode()
{
  REGISTER_PARAMETER(Name,         PID_Name);
  REGISTER_PARAMETER(RealArray,    PID_PlaneParameters);
  REGISTER_PARAMETER(Real,         PID_HalfExtent);
  REGISTER_PARAMETER(Real,         PID_GrainSize);
  REGISTER_PARAMETER(TreeFunction, PID_BuildGridFunc);
}

//-----------------------------------------------------------------------------

Handle(ActAPI_INode) asiData_GcsSketchNode::Instance()
{
  return new asiData_GcsSketchNode();
}

//-----------------------------------------------------------------------------

void asiData_GcsSketchNode::Init()
{
  this->InitParameter(PID_Name,       "Name",        "", ParameterFlag_IsVisible, true);
  this->InitParameter(PID_HalfExtent, "Half-extent", "", ParameterFlag_IsVisible, true);
  this->InitParameter(PID_GrainSize,  "Grain size",  "", ParameterFlag_IsVisible, true);

  // Initialize array with a null pointer that means no reference plane.
  P_RealArray(this, PID_PlaneParameters)->SetArray(nullptr);

  // Grid properties.
  P_Real(this, PID_HalfExtent)->SetValue(80.); // mm
  P_Real(this, PID_GrainSize) ->SetValue(2); // mm
}

//-----------------------------------------------------------------------------

t_extString asiData_GcsSketchNode::GetName()
{
  return P_Name(this, PID_Name)->GetValue();
}

//-----------------------------------------------------------------------------

void asiData_GcsSketchNode::SetName(const t_extString& name)
{
  P_Name(this, PID_Name)->SetValue(name);
}

//-----------------------------------------------------------------------------

void asiData_GcsSketchNode::GetPlane(std::optional<gp_Ax3>& axes) const
{
  Handle(HRealArray) arr = P_RealArray(this, PID_PlaneParameters)->GetArray();
  //
  if ( arr.IsNull() )
  {
    axes = std::nullopt;
    return;
  }

  gp_Pnt O  ( arr->Value(0), arr->Value(1), arr->Value(2) );
  gp_Vec Vn ( arr->Value(3), arr->Value(4), arr->Value(5) );
  gp_Vec Vx ( arr->Value(6), arr->Value(7), arr->Value(8) );

  axes = gp_Ax3(O, Vn, Vx);
}

//-----------------------------------------------------------------------------

void asiData_GcsSketchNode::SetPlane(const gp_Ax3& axes)
{
  Handle(HRealArray) arr = new HRealArray(0, 8);
  //
  arr->ChangeValue(0) = axes.Location().X();
  arr->ChangeValue(1) = axes.Location().Y();
  arr->ChangeValue(2) = axes.Location().Z();
  arr->ChangeValue(3) = axes.Direction().X();
  arr->ChangeValue(4) = axes.Direction().Y();
  arr->ChangeValue(5) = axes.Direction().Z();
  arr->ChangeValue(6) = axes.XDirection().X();
  arr->ChangeValue(7) = axes.XDirection().Y();
  arr->ChangeValue(8) = axes.XDirection().Z();

  P_RealArray(this, PID_PlaneParameters)->SetArray(arr);
}

//-----------------------------------------------------------------------------

Handle(asiData_IVPointSetNode) asiData_GcsSketchNode::GetGridNode() const
{
  Handle(asiData_IVPointSetNode) gridNode;
  //
  for ( Handle(ActAPI_IChildIterator) cit = this->GetChildIterator();
        cit->More(); cit->Next() )
  {
    gridNode = Handle(asiData_IVPointSetNode)::DownCast( cit->Value() );

    if ( !gridNode.IsNull() )
      return gridNode;
  }

  return nullptr;
}
