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

#ifndef asiData_GcsCircleNode_h
#define asiData_GcsCircleNode_h

// asiData includes
#include "asiData.h"

// Active Data includes
#include <ActData_BaseNode.h>

// Standard includes
#include <optional>

//-----------------------------------------------------------------------------

//! A full circle element on a sketch (defined by a center and a radius).
class asiData_GcsCircleNode : public ActData_BaseNode
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiData_GcsCircleNode, ActData_BaseNode)

public:

  // Automatic registration of Node type in global factory
  DEFINE_NODE_FACTORY(asiData_GcsCircleNode, Instance)

public:

  //! IDs for the underlying Parameters.
  enum ParamId
  {
    PID_Name,   //!< Name of the Node.
    PID_Center, //!< Center point (2D, in the sketch plane).
    PID_Radius, //!< Radius.
    PID_Shape,  //!< B-rep shape of the circle.
    PID_Last = PID_Name + ActData_BaseNode::RESERVED_PARAM_RANGE
  };

public:

  asiData_EXPORT static Handle(ActAPI_INode)
    Instance();

// Initialization:
public:

  asiData_EXPORT void
    Init();

// Getters and setters:
public:

  asiData_EXPORT virtual t_extString
    GetName();

  asiData_EXPORT virtual void
    SetName(const t_extString& name);

  //! \return the center point (2D).
  asiData_EXPORT std::optional<gp_XY>
    GetCenter() const;

  //! Sets the center point (2D).
  asiData_EXPORT void
    SetCenter(const gp_XY& coords);

  //! \return the radius.
  asiData_EXPORT double
    GetRadius() const;

  //! Sets the radius.
  asiData_EXPORT void
    SetRadius(const double radius);

  //! Rebuilds the internally stored shape.
  asiData_EXPORT void
    RebuildShape();

protected:

  //! Makes a topological (circular) edge from the stored data.
  asiData_EXPORT TopoDS_Shape
    makeEdge() const;

protected:

  //! Allocation is allowed only via Instance() method.
  asiData_EXPORT
    asiData_GcsCircleNode();

};

#endif
