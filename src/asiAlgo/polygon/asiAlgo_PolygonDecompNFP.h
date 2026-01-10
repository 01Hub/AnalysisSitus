//-----------------------------------------------------------------------------
// Created on: 29 December 2025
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
//! Computes the no-fit polygon (NFP) for the passed pairs of polygons that
//! are not necessarily convex.
//!
//! The implementation is based on convex decomposition of polygons.
class DecompNFP : public ActAPI_IAlgorithm
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(DecompNFP, ActAPI_IAlgorithm)

public:

  enum FuseAlgo
  {
    FuseAlgo_Boolean,
    FuseAlgo_Outliner
  };

public:

  //! Constructor.
  //! \param[in] progress the progress entry.
  //! \param[in] plotter  the plotter entry.
  DecompNFP(ActAPI_ProgressEntry progress = nullptr,
            ActAPI_PlotterEntry  plotter  = nullptr)
  //
  : ActAPI_IAlgorithm (progress, plotter),
    m_fuseAlgo        (FuseAlgo_Boolean)
  {}

public:

  //! According to the commonly accepted notations, `A` is the
  //! fixed polygon and `B` is orbiting around it.
  //! \param[in]  a       the first (fixed) polygon.
  //! \param[in]  b       the second (sliding) polygon.
  //! \param[out] nfp     the constructed no-fit polygon.
  //! \param[in]  animate the Boolean flag that indicates whether to
  //!                     animate the resulting orbiting process.
  //! \param[in]  sleep   the millisecond pause between animation frames.
  //! \return true in the case of success, false -- otherwise.
  asiAlgo_EXPORT bool
    operator()(const mobius::t_ptr<mobius::geom_Polygon>& a,
               const mobius::t_ptr<mobius::geom_Polygon>& b,
               mobius::t_ptr<mobius::geom_Polygon>&       nfp,
               const bool                                 animate,
               const int                                  sleep = 0) const;

public:

  void SetFuseAlgo(const FuseAlgo algo)
  {
    m_fuseAlgo = algo;
  }

  FuseAlgo GetFuseAlgo() const
  {
    return m_fuseAlgo;
  }

protected:

  FuseAlgo m_fuseAlgo; //!< Fuse algorithm to use.

};

}

}
