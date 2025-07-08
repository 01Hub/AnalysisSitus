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

#ifndef asiData_GcsLineNode_h
#define asiData_GcsLineNode_h

// asiData includes
#include "asiData.h"

// Active Data includes
#include <ActData_BaseNode.h>

// Standard includes
#include <optional>

//-----------------------------------------------------------------------------

//! A straight line element on a sketch.
class asiData_GcsLineNode : public ActData_BaseNode
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiData_GcsLineNode, ActData_BaseNode)

public:

  // Automatic registration of Node type in global factory
  DEFINE_NODE_FACTORY(asiData_GcsLineNode, Instance)

public:

  //! IDs for the underlying Parameters.
  enum ParamId
  {
    PID_Name,  //!< Name of the Node.
    PID_P1,    //!< The first point on a line segment.
    PID_P2,    //!< The second point on a line segment.
    PID_Shape, //!< B-rep shape of the segment.
    PID_Last = PID_Name + ActData_BaseNode::RESERVED_PARAM_RANGE
  };

public:

  //! Returns new DETACHED instance of the Node ensuring its correct
  //! allocation in a heap.
  //! \return new instance of the Node.
  asiData_EXPORT static Handle(ActAPI_INode)
    Instance();

// Initialization:
public:

  //! Performs initial actions required to make Node WELL-FORMED.
  asiData_EXPORT void
    Init();

// Getters and setters:
public:

  //! Accessor for the Node's name.
  //! \return name of the Node.
  asiData_EXPORT virtual t_extString
    GetName();

  //! Sets name for the Node.
  //! \param[in] name the name to set.
  asiData_EXPORT virtual void
    SetName(const t_extString& name);

  //! \return the first point of the segment.
  asiData_EXPORT std::optional<gp_XY>
    GetPoint1() const;

  //! Sets the first point of the segment.
  //! \param[in] coords the 2-dimensional coordinates of a point.
  asiData_EXPORT void
    SetPoint1(const gp_XY& coords);

  //! \return the second point of the segment.
  asiData_EXPORT std::optional<gp_XY>
    GetPoint2() const;

  //! Sets the second point of the segment.
  //! \param[in] coords the 2-dimensional coordinates of a point.
  asiData_EXPORT void
    SetPoint2(const gp_XY& coords);

  //! Rebuilds the internally stored shape.
  asiData_EXPORT void
    RebuildShape();

protected:

  //! Makes a topological edge from the stored point data.
  asiData_EXPORT TopoDS_Shape
    makeEdge() const;

protected:

  //! Default ctor. Registers all involved Parameters.
  //! Allocation is allowed only via Instance() method.
  asiData_EXPORT
    asiData_GcsLineNode();

};

#endif
