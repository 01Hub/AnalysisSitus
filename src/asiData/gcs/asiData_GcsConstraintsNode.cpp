//-----------------------------------------------------------------------------
// Created on: 09 July 2025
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
#include "asiData_GcsConstraintsNode.h"

// Active Data includes
#include <ActData_ParameterFactory.h>

//-----------------------------------------------------------------------------

asiData_GcsConstraintsNode::asiData_GcsConstraintsNode() : ActData_BaseNode()
{
  REGISTER_PARAMETER(Name, PID_Name);
}

//-----------------------------------------------------------------------------

Handle(ActAPI_INode) asiData_GcsConstraintsNode::Instance()
{
  return new asiData_GcsConstraintsNode();
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintsNode::Init()
{
  this->InitParameter(PID_Name, "Name", "", ParameterFlag_IsVisible, true);
}

//-----------------------------------------------------------------------------

t_extString asiData_GcsConstraintsNode::GetName()
{
  return P_Name(this, PID_Name)->GetValue();
}

//-----------------------------------------------------------------------------

void asiData_GcsConstraintsNode::SetName(const t_extString& name)
{
  P_Name(this, PID_Name)->SetValue(name);
}
