//-----------------------------------------------------------------------------
// Created on: 27 December 2025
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
//! The implementation is based on the following function from SVGNest:
//!
//! https://github.com/Jack000/SVGnest/blob/1248dc21efd3f90d1aa52ba5785e27e5217ed2c9/util/geometryutil.js#L1417
class SlidingNFP : public ActAPI_IAlgorithm
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(SlidingNFP, ActAPI_IAlgorithm)

public:

  struct t_vec
  {
    double        u;
    double        v;
    mobius::t_uv start;
    mobius::t_uv end;

    t_vec() : u(0.), v(0.) {} //!< Default ctor.

    //! Complete ctor.
    t_vec(double              _u,
          double              _v,
          const mobius::t_uv& _start,
          const mobius::t_uv& _end)
    : u(_u), v(_v), start(_start), end(_end) {}
  };

  struct t_touch
  {
    // 0 -- touch at vertices
    // 1 -- vertex of `B` is on the edge of `A`
    // 2 -- vertex of `A` is on the edge of `B`
    int type;
    int A;
    int B;

    t_touch() : type(0), A(0), B(0) {}
    t_touch(int _type, int _A, int _B) : type(_type), A(_A), B(_B) {}
  };

public:

  //! Constructor.
  //! \param[in] progress the progress entry.
  //! \param[in] plotter  the plotter entry.
  SlidingNFP(ActAPI_ProgressEntry progress = nullptr,
             ActAPI_PlotterEntry  plotter  = nullptr)
  //
  : ActAPI_IAlgorithm(progress, plotter)
  {}

public:

  //! According to the commonly accepted notations, `A` is the
  //! fixed polygon and `B` is orbiting around it.
  //! \param[in]  A       the first (fixed) polygon.
  //! \param[in]  B       the second (sliding) polygon.
  //! \param[out] NFP     the constructed no-fit polygon.
  //! \param[in]  animate the Boolean flag to enable iterative plotting
  //!                     of different positions of `B` around `A` w.r.t.
  //!                     the computed `NFP`.
  //! \param[in]  state   the last state to stop at (for debugging).
  //! \return true in the case of success, false -- otherwise.
  asiAlgo_EXPORT bool
    operator()(const mobius::t_ptr<mobius::geom_Polygon>& A,
               const mobius::t_ptr<mobius::geom_Polygon>& B,
               mobius::t_ptr<mobius::geom_Polygon>&       NFP,
               const bool                                 animate,
               const int                                  state = -1) const;

protected:

  asiAlgo_EXPORT std::optional<mobius::t_uv>
    searchStartPoint(const mobius::t_ptr<mobius::geom_Polygon>& A,
                     const mobius::t_ptr<mobius::geom_Polygon>& B,
                     const bool                                 inside,
                     const std::vector<mobius::t_uv>&           NFP) const;

  asiAlgo_EXPORT double
    polygonSlideDistance(const mobius::t_ptr<mobius::geom_Polygon>& A,
                         const mobius::t_ptr<mobius::geom_Polygon>& B,
                         const t_vec&                               direction,
                         const bool                                 ignoreNegative) const;

};

}

}
