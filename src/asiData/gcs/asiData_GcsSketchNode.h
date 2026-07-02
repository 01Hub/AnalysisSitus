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

#ifndef asiData_GcsSketchNode_h
#define asiData_GcsSketchNode_h

// asiData includes
#include "asiData.h"

// Active Data includes
#include <ActData_BaseNode.h>

// OpenCascade includes
#include <gp_Ax3.hxx>

// Standard includes
#include <optional>

//-----------------------------------------------------------------------------

class asiData_IVPointSetNode;

//! A single Sketch Node.
class asiData_GcsSketchNode : public ActData_BaseNode
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiData_GcsSketchNode, ActData_BaseNode)

public:

  // Automatic registration of Node type in global factory
  DEFINE_NODE_FACTORY(asiData_GcsSketchNode, Instance)

public:

  //! Tags of the child Nodes.
  enum Child
  {
    Child_Grid = 1,
    Child_Elements,
    Child_Constraints
  };

public:

  //! IDs for the underlying Parameters.
  enum ParamId
  {
    PID_Name,            //!< Name of the Node.
    PID_PlaneParameters, //!< Sketch plane definition parameters.
    PID_HalfExtent,      //!< Half-width of the sketch working plane.
    PID_GrainSize,       //!< Discretization step for the sketching grid.
    PID_BuildGridFunc,   //!< Grid construction function.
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

  //! Returns the local referential of the sketch plane (if any).
  //! \param[out] axes the local reference frame of the plane.
  asiData_EXPORT void
    GetPlane(std::optional<gp_Ax3>& axes) const;

  //! Sets the local reference plane for the sketch.
  //! \param[in] axes the local referential (placement axes) to set.
  asiData_EXPORT void
    SetPlane(const gp_Ax3& axes);

  //! \return the child grid Node.
  asiData_EXPORT Handle(asiData_IVPointSetNode)
    GetGridNode() const;

protected:

  //! Default ctor. Registers all involved Parameters.
  //! Allocation is allowed only via Instance() method.
  asiData_EXPORT
    asiData_GcsSketchNode();

};

#endif
