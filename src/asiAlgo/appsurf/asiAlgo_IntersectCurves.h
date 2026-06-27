//-----------------------------------------------------------------------------
// Created on: 12 May 2023
//-----------------------------------------------------------------------------
// Copyright (c) 2023-present, Sergey Slyadnev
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

#ifndef asiAlgo_IntersectCurves_h
#define asiAlgo_IntersectCurves_h

// asiAlgo includes
#include <asiAlgo.h>

// Active Data includes
#include <ActAPI_IAlgorithm.h>

// OCCT includes
#include <BRepTools_History.hxx>
#include <Geom_BSplineCurve.hxx>
#include <gp_Pnt.hxx>
#include <math_Matrix.hxx>
#include <TopoDS_Edge.hxx>

// STL includes
#include <vector>

//-----------------------------------------------------------------------------

//! \ingroup ASI_MODELING
//!
//! One node of a curve network: the 3D crossing point of a profile (matrix
//! row / U curve) and a guide (matrix column / V curve). The `found` flag is
//! false where the two curves do not actually cross.
//!
//! The crossing points are the expensive product of the General Fuse and are
//! meant to be reused: once they are known, the parameters of the crossings on
//! any (possibly reapproximated or reversed) curves can be recovered cheaply by
//! reprojection, without intersecting again.
struct asiAlgo_CurveCrossing
{
  gp_Pnt P;             //!< 3D crossing point (meaningful only if `found`).
  bool   found = false; //!< Whether the crossing exists.
};

//! \ingroup ASI_MODELING
//!
//! Grid of crossing points of a curve network, indexed as [profile][guide].
typedef std::vector< std::vector<asiAlgo_CurveCrossing> > asiAlgo_CurveNetworkGrid;

//-----------------------------------------------------------------------------

//! \ingroup ASI_MODELING
//!
//! Utility to intersect curves.
class asiAlgo_IntersectCurves : public ActAPI_IAlgorithm
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiAlgo_IntersectCurves, ActAPI_IAlgorithm)

public:

  //! Ctor.
  //! \param[in] progress progress notifier.
  //! \param[in] plotter  imperative plotter.
  asiAlgo_EXPORT
    asiAlgo_IntersectCurves(ActAPI_ProgressEntry progress = nullptr,
                            ActAPI_PlotterEntry  plotter  = nullptr);

public:

  //! Finds intersections between the passed curves and fills the parameter
  //! matrices by identity: cell (i, j) holds the parameter of the profile_i /
  //! guide_j crossing on the corresponding curve (0 if the pair does not
  //! intersect).
  asiAlgo_EXPORT bool
    Perform(const std::vector<Handle(Geom_BSplineCurve)>& uCurves,
            const std::vector<Handle(Geom_BSplineCurve)>& vCurves,
            math_Matrix&                                  uParams,
            math_Matrix&                                  vParams);

  //! The same as the overload above, but additionally returns the 3D crossing
  //! points as a [profile][guide] grid. This is the reusable product of the
  //! (expensive) General Fuse: the parameters in `uParams`/`vParams` can later
  //! be recovered for any compatible curve set by `Reproject()` without fusing
  //! again.
  //! \param[in]  uCurves the profile curves (matrix rows).
  //! \param[in]  vCurves the guide curves (matrix columns).
  //! \param[out] uParams the parameters of the crossings on the profiles.
  //! \param[out] vParams the parameters of the crossings on the guides.
  //! \param[out] grid    the 3D crossing points.
  //! \return true in the case of success, false -- otherwise.
  asiAlgo_EXPORT bool
    Perform(const std::vector<Handle(Geom_BSplineCurve)>& uCurves,
            const std::vector<Handle(Geom_BSplineCurve)>& vCurves,
            math_Matrix&                                  uParams,
            math_Matrix&                                  vParams,
            asiAlgo_CurveNetworkGrid&                     grid);

  //! Recovers the parameter matrices from a precomputed grid of 3D crossing
  //! points by projecting each point onto the corresponding curve. This is the
  //! cheap counterpart of `Perform()`: no Boolean fuse is done, so it can be
  //! used to refresh the parameters after the curves have been reordered,
  //! reversed or reapproximated (the points stay valid, only the parameters
  //! change).
  //! \param[in]  uCurves the profile curves (matrix rows).
  //! \param[in]  vCurves the guide curves (matrix columns).
  //! \param[in]  grid    the precomputed 3D crossing points.
  //! \param[out] uParams the parameters of the crossings on the profiles.
  //! \param[out] vParams the parameters of the crossings on the guides.
  //! \return true in the case of success, false -- otherwise.
  asiAlgo_EXPORT bool
    Reproject(const std::vector<Handle(Geom_BSplineCurve)>& uCurves,
              const std::vector<Handle(Geom_BSplineCurve)>& vCurves,
              const asiAlgo_CurveNetworkGrid&               grid,
              math_Matrix&                                  uParams,
              math_Matrix&                                  vParams);

};

#endif
