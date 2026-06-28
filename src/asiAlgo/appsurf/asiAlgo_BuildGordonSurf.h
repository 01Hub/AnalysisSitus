//-----------------------------------------------------------------------------
// Created on: 29 March 2023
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

#ifndef asiAlgo_BuildGordonSurf_h
#define asiAlgo_BuildGordonSurf_h

// asiAlgo includes
#include <asiAlgo.h>
#include <asiAlgo_IntersectCurves.h>

// Active Data includes
#include <ActAPI_IAlgorithm.h>

#ifdef USE_MOBIUS
// Mobius includes
#include <mobius/core_XYZ.h>
#endif

// OCCT includes
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <math_Matrix.hxx>
#include <TCollection_AsciiString.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>

//-----------------------------------------------------------------------------

//! \ingroup ASI_MODELING
//!
//! Builds Gordon surface.
class asiAlgo_BuildGordonSurf : public ActAPI_IAlgorithm
{
  DEFINE_STANDARD_RTTI_INLINE(asiAlgo_BuildGordonSurf, ActAPI_IAlgorithm)

public:

  enum Status
  {
    Status_Ok                              = 0x0000,
    Status_InconsistentOrientationOfCurves = 0x0001
  };

public:

  //! Checks deviation between the constructed surface and the initial
  //! curve network.
  //! \param[in]  surf     the surface of interest.
  //! \param[in]  profiles the profile edges of the curve network.
  //! \param[in]  guides   the guide edges of the curve network.
  //! \param[out] bndDev   the computed deviation along the boundary curves.
  //! \param[out] innerDev the computed deviation along the inner curves.
  //! \param[out] maxDev   the computed max deviation.
  //! \param[in]  plotter  the plotter entry.
  asiAlgo_EXPORT static void
    CheckDeviation(const Handle(Geom_BSplineSurface)& surf,
                   const std::vector<TopoDS_Edge>&    profiles,
                   const std::vector<TopoDS_Edge>&    guides,
                   double&                            bndDev,
                   double&                            innerDev,
                   double&                            maxDev,
                   ActAPI_PlotterEntry                plotter);

public:

  //! Ctor.
  //! \param[in] progress the progress indicator.
  //! \param[in] plotter  the imperative plotter.
  asiAlgo_EXPORT
    asiAlgo_BuildGordonSurf(ActAPI_ProgressEntry progress = nullptr,
                            ActAPI_PlotterEntry  plotter  = nullptr);

public:

  //! Builds Gordon surface as a B-spline surface.
  //!
  //! The curve network must already be ordered consistently (the profile and
  //! guide index order must match their spatial order), otherwise the build is
  //! rejected by the monotonicity contract. Use
  //! asiAlgo_AppSurfUtils::OrderCurveNetwork() to order an arbitrary network
  //! beforehand.
  //!
  //! If `precomputed` is provided, it must be the grid of 3D crossing points of
  //! this very network (e.g. returned by OrderCurveNetwork). The intersection
  //! parameters are then recovered from it by cheap reprojection instead of
  //! running the General Fuse again.
  //!
  //! \param[in]  uEdges      the collection of boundary edges in the U direction.
  //! \param[in]  vEdges      the collection of boundary edges in the V direction.
  //! \param[out] support     the constructed B-surface.
  //! \param[out] face        the constructed face.
  //! \param[in]  precomputed optional precomputed crossing points to reuse.
  //! \return true in the case of success, false -- otherwise.
  asiAlgo_EXPORT bool
    Build(const std::vector<TopoDS_Edge>& uEdges,
          const std::vector<TopoDS_Edge>& vEdges,
          Handle(Geom_BSplineSurface)&    support,
          TopoDS_Face&                    face,
          const asiAlgo_CurveNetworkGrid* precomputed = nullptr);

public:

  //! \return max achieved error.
  double GetMaxError() const
  {
    return m_fMaxError;
  }

protected:

  //! Reapproximates the passed curves to ensure they all have identical
  //! parameterization.
  //! \param[in]  curves the curves to reapproximate.
  //! \param[out] result the reapproximated curves.
  //! \param[out] params the chosen parameterization for points.
  //! \param[out] knots  the chosen knot vector.
  //! \param[in]  tag    optional name prefix for the diagnostic sampled-point
  //!                    objects (e.g. "profile"/"guide") so the two families
  //!                    stay distinct in the scene.
  //! \return true in the case of success, false -- otherwise.
  asiAlgo_EXPORT bool
    reapproxCurves(const std::vector<Handle(Geom_BSplineCurve)>& curves,
                   std::vector<Handle(Geom_BSplineCurve)>&       result,
                   std::vector<double>&                          params,
                   std::vector<double>&                          knots,
                   const TCollection_AsciiString&                tag = "") const;

protected:

  double m_fMaxError; //!< Max achieved approximation error.

};

#endif
