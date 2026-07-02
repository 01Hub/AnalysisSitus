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

#ifndef asiEngine_GcsSolver_h
#define asiEngine_GcsSolver_h

// asiEngine includes
#include <asiEngine_Base.h>

// asiData includes
#include <asiData_GcsSketchNode.h>

//-----------------------------------------------------------------------------

//! Bridge between the sketch Data Model (declarative element/constraint Nodes)
//! and the PlaneGCS constraint solver (asiAlgo/gcs).
//!
//! This is the ONLY place in the codebase that knows how a sketch element maps
//! to solver parameters (e.g., a line = 4 unknowns, an arc = center/radius/
//! angles) and how a constraint Node maps to a gcs::Constraint. Neither the UI
//! nor the Data Nodes carry any solver knowledge.
//!
//! On each Solve() a transient gcs::System is rebuilt from the persistent
//! Nodes, solved purely in 2D (the sketch UV space), and the results are
//! written back into the element Nodes, which then rebuild their "dumb" B-rep
//! shapes. The System is never persisted.
class asiEngine_GcsSolver : public asiEngine_Base
{
public:

  //! Ctor.
  //! \param[in] model    Data Model instance.
  //! \param[in] progress progress notifier.
  //! \param[in] plotter  imperative plotter.
  asiEngine_EXPORT
    asiEngine_GcsSolver(const Handle(asiEngine_Model)& model,
                        ActAPI_ProgressEntry           progress = nullptr,
                        ActAPI_PlotterEntry            plotter  = nullptr);

public:

  //! Solves the constraint system of the given sketch and writes the updated
  //! geometry back into the element Nodes. The caller is responsible for
  //! wrapping this call into an OpenCommand()/CommitCommand() transaction.
  //! \param[in] sketch the sketch to solve.
  //! \return true if the solver converged, false otherwise.
  asiEngine_EXPORT bool
    Solve(const Handle(asiData_GcsSketchNode)& sketch);

};

#endif
