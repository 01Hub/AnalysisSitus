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

#ifndef asiData_GcsConstraintNode_h
#define asiData_GcsConstraintNode_h

// asiData includes
#include "asiData.h"

// Active Data includes
#include <ActData_BaseNode.h>

// OpenCascade includes
#include <gp_Pnt.hxx>
#include <TCollection_AsciiString.hxx>
#include <TopoDS_Shape.hxx>

// Standard includes
#include <vector>

//-----------------------------------------------------------------------------

//! A single geometric constraint acting on one or more sketch elements. This
//! Node stores only the *definition* of the constraint (its type, the elements
//! it references, an optional datum value and the driving flag). It is fully
//! declarative: it does NOT know anything about the PlaneGCS solver. The
//! translation of a constraint into solver parameters is the sole
//! responsibility of the constraint-solver bridge (asiEngine).
class asiData_GcsConstraintNode : public ActData_BaseNode
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiData_GcsConstraintNode, ActData_BaseNode)

public:

  // Automatic registration of Node type in global factory
  DEFINE_NODE_FACTORY(asiData_GcsConstraintNode, Instance)

public:

  //! IDs for the underlying Parameters.
  enum ParamId
  {
    PID_Name,     //!< Name of the Node.
    PID_Type,     //!< Constraint type (see \ref ConstraintType).
    PID_Refs,     //!< References to the constrained element Nodes.
    PID_Value,    //!< Datum value (for dimensional constraints only).
    PID_Driving,  //!< Driving (true) vs. reference/auxiliary (false).
    PID_PointPos, //!< Per-reference point selector (see \ref PointPos), parallel to PID_Refs.
    PID_Shape,    //!< B-rep glyph shape visualizing the constraint (dumb artifact).
    PID_Last = PID_Name + ActData_BaseNode::RESERVED_PARAM_RANGE
  };

  //! Supported constraint types. The integer values are persisted, so keep
  //! them stable and only append new kinds.
  enum ConstraintType
  {
    ConstraintType_Undefined = 0, //!< Not initialized.
    ConstraintType_Tangent   = 1, //!< Tangency between two elements.
    ConstraintType_Coincident = 2 //!< Coincidence of two element points.
  };

  //! Which point of a referenced element a constraint acts on. Stored in
  //! PID_PointPos, one entry per reference. Persisted -- keep values stable.
  enum PointPos
  {
    PointPos_None   = 0, //!< The whole element (no specific point).
    PointPos_Start  = 1, //!< Start point (line P1, arc start).
    PointPos_End    = 2, //!< End point (line P2, arc end).
    PointPos_Center = 3  //!< Center (arc/circle center).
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

  //! \return the constraint type (see \ref ConstraintType).
  asiData_EXPORT int
    GetConstraintType() const;

  //! Sets the constraint type.
  //! \param[in] type the type to set (see \ref ConstraintType).
  asiData_EXPORT void
    SetConstraintType(const int type);

  //! \return the datum value (meaningful for dimensional constraints).
  asiData_EXPORT double
    GetValue() const;

  //! Sets the datum value.
  //! \param[in] value the value to set.
  asiData_EXPORT void
    SetValue(const double value);

  //! \return true if the constraint is driving, false if it is a reference one.
  asiData_EXPORT bool
    IsDriving() const;

  //! Sets the driving flag.
  //! \param[in] on true for driving, false for reference/auxiliary.
  asiData_EXPORT void
    SetDriving(const bool on);

  //! Appends a reference to a constrained element Node.
  //! \param[in] elem the element Node to reference.
  asiData_EXPORT void
    AddRef(const Handle(ActAPI_INode)& elem);

  //! Collects the referenced element Nodes.
  //! \param[out] elems the resulting list of referenced Nodes.
  asiData_EXPORT void
    GetRefs(Handle(ActAPI_HNodeList)& elems) const;

  //! Sets the per-reference point selectors (parallel to the references).
  //! \param[in] positions the point selectors (see \ref PointPos).
  asiData_EXPORT void
    SetPointPositions(const std::vector<int>& positions);

  //! Returns the per-reference point selectors (parallel to the references).
  //! \param[out] positions the point selectors (see \ref PointPos).
  asiData_EXPORT void
    GetPointPositions(std::vector<int>& positions) const;

  //! Rebuilds the (dumb) B-rep glyph visualizing this constraint from the
  //! current geometry of the referenced elements. Call after the solver has
  //! updated the sketch so the glyph lands at the right place.
  asiData_EXPORT void
    RebuildGlyph();

  //! Returns the short text label drawn next to the constraint (e.g. "S" for a
  //! tangency), or an empty string if the constraint has no text glyph.
  //! \return the label.
  asiData_EXPORT TCollection_AsciiString
    GetGlyphLabel() const;

  //! Computes the 3D anchor where the constraint glyph (marker/label) is drawn.
  //! \param[out] anchor the 3D anchor on the sketch plane.
  //! \return true if the anchor could be computed.
  asiData_EXPORT bool
    GetGlyphAnchor(gp_Pnt& anchor) const;

protected:

  //! Builds the glyph shape for the current constraint type (e.g., a vertex at
  //! the joint for a coincidence). Returns a null shape if there is nothing to
  //! draw.
  //! \return the glyph shape.
  asiData_EXPORT TopoDS_Shape
    makeGlyph() const;

protected:

  //! Default ctor. Registers all involved Parameters.
  //! Allocation is allowed only via Instance() method.
  asiData_EXPORT
    asiData_GcsConstraintNode();

};

#endif
