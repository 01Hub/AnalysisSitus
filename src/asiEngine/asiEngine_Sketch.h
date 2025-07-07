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
#include <asiData_GcsLineNode.h>
#include <asiData_GcsSketchesNode.h>
#include <asiData_GcsSketchNode.h>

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

};

#endif
