//-----------------------------------------------------------------------------
// Created on: 30 December 2025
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

// Standard includes
#include <optional>

//-----------------------------------------------------------------------------

namespace asiAlgo {

//! \ingroup ASI_MODELING
//!
//! Tools for working with polygons.
namespace polygon
{

//! \ingroup ASI_MODELING
//!
//! Animation tool for NFPs.
class AnimateNFP : public ActAPI_IAlgorithm
{
public:

  //! Ctor.
  asiAlgo_EXPORT
    AnimateNFP(ActAPI_ProgressEntry progress = nullptr,
               ActAPI_PlotterEntry  plotter  = nullptr);

public:

  //! Performs animation by redrawing `B` around `A` w.r.t.
  //! the passed `NFP`.
  asiAlgo_EXPORT bool
    operator()(const mobius::t_ptr<mobius::geom_Polygon>& a,
               const mobius::t_ptr<mobius::geom_Polygon>& b,
               const mobius::t_ptr<mobius::geom_Polygon>& nfp,
               const int                                  sleep = 0) const;

};

} // polygon
} // asiAlgo
