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
#include "asiAlgo_JsonDict.h"
#include "asiAlgo_PolygonBaseNFP.h"

// Active Data includes
#include <ActAPI_IAlgorithm.h>

// Mobius includes
#include <mobius/core_IsoTransformChain.h>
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
class DecompNFP : public BaseNFP
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(DecompNFP, BaseNFP)

public:

  enum FuseAlgo
  {
    FuseAlgo_Boolean,
    FuseAlgo_Outliner,
    FuseAlgo_Clipper
  };

  static const char* GetFuseAlgoName(const FuseAlgo type)
  {
    switch ( type )
    {
      case FuseAlgo_Boolean:  return asiPropVal_FuseAlgo_Boolean;
      case FuseAlgo_Outliner: return asiPropVal_FuseAlgo_Outliner;
      case FuseAlgo_Clipper:  return asiPropVal_FuseAlgo_Clipper;
      default: break;
    }

    return asiPropVal_Type_Unknown;
  }

  static FuseAlgo GetFuseAlgoByName(const std::string& name)
  {
    if ( name == asiPropVal_FuseAlgo_Boolean )
      return FuseAlgo_Boolean;
    if ( name == asiPropVal_FuseAlgo_Outliner )
      return FuseAlgo_Outliner;
    if ( name == asiPropVal_FuseAlgo_Clipper )
      return FuseAlgo_Clipper;

    return FuseAlgo_Outliner; // Default.
  }

public:

  //! Finds an optimal complementary part for the given one.
  //! \param[in]  A        the part in question.
  //! \param[out] resA     the optimization outcome (A).
  //! \param[out] resB     the optimization outcome (B).
  //! \param[out] trsfB    if non-null, receives the transformation chain that
  //!                      maps any point from A's local frame to B's optimized
  //!                      position (rotate 180 deg around A's centroid + translate).
  //! \param[in]  progress the progress notifier.
  //! \param[in]  plotter  the imperative plotter.
  //! \return true in the case of success, false -- otherwise.
  asiAlgo_EXPORT static bool
    OptimizePair(const mobius::t_ptr<mobius::geom_Polygon>& A,
                 mobius::t_ptr<mobius::geom_Polygon>&       resA,
                 mobius::t_ptr<mobius::geom_Polygon>&       resB,
                 mobius::core_IsoTransformChain*            trsfB    = nullptr,
                 ActAPI_ProgressEntry                       progress = nullptr,
                 ActAPI_PlotterEntry                        plotter  = nullptr);

public:

  //! Constructor.
  //! \param[in] progress the progress entry.
  //! \param[in] plotter  the plotter entry.
  DecompNFP(ActAPI_ProgressEntry progress = nullptr,
            ActAPI_PlotterEntry  plotter  = nullptr)
  //
  : BaseNFP    (progress, plotter),
    m_fuseAlgo (FuseAlgo_Clipper)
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

  //! Sets the algorithm for fusing several NFP polygons into one.
  void SetFuseAlgo(const FuseAlgo algo)
  {
    m_fuseAlgo = algo;
  }

  //! \return the algorithm used for fusing elementary NFP polygons into one.
  FuseAlgo GetFuseAlgo() const
  {
    return m_fuseAlgo;
  }

protected:

  FuseAlgo m_fuseAlgo; //!< Fuse algorithm to use.

};

}

}
