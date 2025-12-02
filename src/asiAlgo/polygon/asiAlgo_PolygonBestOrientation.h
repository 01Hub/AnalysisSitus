//-----------------------------------------------------------------------------
// Created on: 26 November 2025
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Quaoar Studio LLC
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

#pragma once

// asiAlgo includes
#include "asiAlgo.h"

// Active Data includes
#include <ActAPI_IAlgorithm.h>

// Mobius includes
#include <mobius/geom_Polygon.h>

//-----------------------------------------------------------------------------

namespace asiAlgo {

//! \ingroup ASI_MODELING
//!
//! Tools for working with polygons.
namespace polygon
{

//! \ingroup ASI_MODELING
//!
//! Best orientation of a polygon w.r.t. BL (Bottom-Left) filling.
class BestOrientation : public ActAPI_IAlgorithm
{
public:

  //! Mode of computation.
  enum Mode
  {
    Mode_None     = 0x00,
    Mode_Grid     = 0x01,
    Mode_Variants = 0x02
  };

public:

  //! Ctor.
  asiAlgo_EXPORT
    BestOrientation(ActAPI_ProgressEntry progress = nullptr,
                    ActAPI_PlotterEntry  plotter  = nullptr);

public:

  //! Selects the best orientation for a part.
  asiAlgo_EXPORT bool
    operator()(const mobius::t_ptr<mobius::geom_Polygon>& pgon,
               const double                               stepAngleDeg,
               const int                                  mode = Mode_None) const;

};

} // polygon
} // asiAlgo
