//-----------------------------------------------------------------------------
// Created on: 19 December 2025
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
//! No-fit polygon algorithm for convex shapes.
class ConvexNFP : public ActAPI_IAlgorithm
{
public:

  //! Finds an optimal complementary part for the given one.
  //! \param[in]  A            the part in question.
  //! \param[in]  stepAngleDeg the angular increment for the complementary part.
  //! \param[out] resA         the optimization outcome (A).
  //! \param[out] resB         the optimization outcome (B).
  //! \param[in]  progress     the progress notifier.
  //! \param[in]  plotter      the imperative plotter.
  //! \return true in the case of success, false -- otherwise.
  asiAlgo_EXPORT static bool
    OptimizePair(const mobius::t_ptr<mobius::geom_Polygon>& A,
                 const double                               stepAngleDeg,
                 mobius::t_ptr<mobius::geom_Polygon>&       resA,
                 mobius::t_ptr<mobius::geom_Polygon>&       resB,
                 ActAPI_ProgressEntry                       progress = nullptr,
                 ActAPI_PlotterEntry                        plotter  = nullptr);

public:

  //! Ctor.
  asiAlgo_EXPORT
    ConvexNFP(ActAPI_ProgressEntry progress = nullptr,
              ActAPI_PlotterEntry  plotter  = nullptr);

public:

  //! Computes the no-fit polygon for the fixed polygon `a` and
  //! the movable polygon `b`.
  //! \param[in]  a         the first (fixed) polygon.
  //! \param[in]  b         the second (sliding) polygon.
  //! \param[out] nfp       the constructed no-fit polygon.
  //! \param[in]  minkowski the Boolean flag that enables Minkowski summation
  //!                       instead of edge ordering algorithm.
  //! \param[in]  animate   the Boolean flag that indicates whether to
  //!                       animate the resulting orbiting process.
  //! \param[in]  sleep     the millisecond pause between animation frames.
  //! \return true in the case of success, false -- otherwise.
  asiAlgo_EXPORT bool
    operator()(const mobius::t_ptr<mobius::geom_Polygon>& a,
               const mobius::t_ptr<mobius::geom_Polygon>& b,
               mobius::t_ptr<mobius::geom_Polygon>&       nfp,
               const bool                                 minkowski,
               const bool                                 animate,
               const int                                  sleep = 0) const;

protected:

  asiAlgo_EXPORT bool
    computeEdgeOrdering(const mobius::t_ptr<mobius::geom_Polygon>& a,
                        const mobius::t_ptr<mobius::geom_Polygon>& b,
                        mobius::t_ptr<mobius::geom_Polygon>&       nfp) const;

  asiAlgo_EXPORT bool
    computeMinkowski(const mobius::t_ptr<mobius::geom_Polygon>& a,
                     const mobius::t_ptr<mobius::geom_Polygon>& b,
                     mobius::t_ptr<mobius::geom_Polygon>&       nfp) const;

//public:
//
//  void SetReferenceVectorA(const std::optional<mobius::t_uv>& shift)
//  {
//    m_refShiftA = shift;
//  }
//
//  void SetReferenceVectorB(const std::optional<mobius::t_uv>& shift)
//  {
//    m_refShiftB = shift;
//  }

//protected:
//
//  std::optional<mobius::t_uv> m_refShiftA;
//  std::optional<mobius::t_uv> m_refShiftB;

};

} // polygon
} // asiAlgo
