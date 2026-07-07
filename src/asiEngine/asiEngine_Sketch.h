//-----------------------------------------------------------------------------
// Created on: 06 July 2025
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

#ifndef asiEngine_Sketch_h
#define asiEngine_Sketch_h

// asiEngine includes
#include <asiEngine_Base.h>

// asiData includes
#include <asiData_GcsArcNode.h>
#include <asiData_GcsCircleNode.h>
#include <asiData_GcsConstraintNode.h>
#include <asiData_GcsConstraintsNode.h>
#include <asiData_GcsLineNode.h>
#include <asiData_GcsSketchesNode.h>
#include <asiData_GcsSketchNode.h>
#include <asiData_ModelingNode.h>

// OpenCascade includes
#include <TopoDS_Shape.hxx>

//-----------------------------------------------------------------------------

//! Data Model API for sketches.
class asiEngine_Sketch : public asiEngine_Base
{
public:

  //! Ctor.
  //! \param[in] model    the Data Model instance.
  //! \param[in] progress the progress notifier.
  //! \param[in] plotter  the imperative plotter.
  asiEngine_Sketch(const Handle(asiEngine_Model)& model,
                   ActAPI_ProgressEntry           progress = nullptr,
                   ActAPI_PlotterEntry            plotter  = nullptr)
  //
  : asiEngine_Base(model, progress, plotter)
  {}

public:

  //! Creates the top-level Modeling branch Node.
  asiEngine_EXPORT Handle(asiData_ModelingNode)
    CreateModeling();

  //! Returns the top-level Modeling Node (or null if absent).
  asiEngine_EXPORT Handle(asiData_ModelingNode)
    GetModeling() const;

  //! Returns the top-level Modeling Node, creating one if it does not exist.
  asiEngine_EXPORT Handle(asiData_ModelingNode)
    FindModeling();

  //! Creates the top-level group Node for all sketches.
  asiEngine_EXPORT Handle(asiData_GcsSketchesNode)
    CreateSketches();

  //! Returns the top-level Sketches Node.
  asiEngine_EXPORT Handle(asiData_GcsSketchesNode)
    GetSketches() const;

  //! Returns the top-level Sketches Node. If this Node does not
  //! exist, then this function creates one.
  asiEngine_EXPORT Handle(asiData_GcsSketchesNode)
    FindSketches();

  //! Creates another sketch with the given name and placement.
  asiEngine_EXPORT Handle(asiData_GcsSketchNode)
    CreateSketch(const std::string& name,
                 const gp_Ax3&      axes);

  //! Creates a straight line element under the given sketch object.
  asiEngine_EXPORT Handle(asiData_GcsLineNode)
    CreateLine(const gp_XY&                         P1,
               const gp_XY&                         P2,
               const Handle(asiData_GcsSketchNode)& sketch);

  //! Creates a full circle element (center + radius) under the given sketch.
  asiEngine_EXPORT Handle(asiData_GcsCircleNode)
    CreateCircle(const gp_XY&                         center,
                 const double                         radius,
                 const Handle(asiData_GcsSketchNode)& sketch);

  //! Creates a circular arc element passing through start, end and an
  //! intermediate ("radius") point, under the given sketch.
  asiEngine_EXPORT Handle(asiData_GcsArcNode)
    CreateArc(const gp_XY&                         start,
              const gp_XY&                         end,
              const gp_XY&                         mid,
              const Handle(asiData_GcsSketchNode)& sketch);

  //! Returns the "Constraints" group Node of the given sketch (or null).
  //! \param[in] sketch the owning sketch.
  //! \return the constraints group Node.
  asiEngine_EXPORT Handle(asiData_GcsConstraintsNode)
    GetConstraints(const Handle(asiData_GcsSketchNode)& sketch);

  //! Creates a geometric constraint of the given type referencing the passed
  //! element Nodes, under the "Constraints" group of the given sketch.
  //! \param[in] type       the constraint type (asiData_GcsConstraintNode::ConstraintType).
  //! \param[in] elems      the constrained element Nodes.
  //! \param[in] pointPos   per-reference point selectors (parallel to elems;
  //!                       may be empty for whole-element constraints).
  //! \param[in] sketch     the owning sketch.
  //! \return the created constraint Node.
  asiEngine_EXPORT Handle(asiData_GcsConstraintNode)
    CreateConstraint(const int                            type,
                     const Handle(ActAPI_HNodeList)&      elems,
                     const std::vector<int>&              pointPos,
                     const Handle(asiData_GcsSketchNode)& sketch);

  //! Rebuilds the glyphs of all constraints of the given sketch (call after
  //! solving so the glyphs land at the updated geometry).
  //! \param[in] sketch the owning sketch.
  asiEngine_EXPORT void
    UpdateConstraintGlyphs(const Handle(asiData_GcsSketchNode)& sketch);

  //! Assembles the sketch's element edges into a single B-rep shape (the
  //! connected edges are joined into wires; the result is a compound of those
  //! wires). Suitable for turning a sketch into a Part.
  //! \param[in] sketch   the sketch to convert.
  //! \param[in] makeFace if true, each closed wire is turned into a planar face
  //!                     on the sketch plane (open wires stay wires).
  //! \return the resulting shape (null if the sketch has no elements).
  asiEngine_EXPORT TopoDS_Shape
    AsShape(const Handle(asiData_GcsSketchNode)& sketch,
            const bool                           makeFace = false);

  //! Removes the entire Modeling branch (all sketches and their sub-nodes)
  //! from the Data Model. Does nothing if the branch does not exist.
  asiEngine_EXPORT void
    Clean_All();

};

#endif
