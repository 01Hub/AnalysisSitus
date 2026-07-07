//-----------------------------------------------------------------------------
// Created on: 18 March 2023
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

#pragma once

// asiAlgo includes
#include <asiAlgo_BaseCloud.h>
#include <asiAlgo_IntersectCurves.h>

#if defined USE_MOBIUS
  // Mobius includes
  #include <mobius/geom_PositionCloud.h>
#endif

// Active Data includes
#include <ActAPI_IPlotter.h>

// OpenCascade includes
#include <Adaptor3d_Curve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <TopoDS_Face.hxx>
#include <TopTools_HSequenceOfShape.hxx>
#include <TopTools_ListOfShape.hxx>

//-----------------------------------------------------------------------------

//! \ingroup ASI_MODELING
//!
//! Common function for PLATE, APPSURF1 and APPSURF2.
namespace asiAlgo_AppSurfUtils
{
  //! Samples the passed curve at `numPts` parameter values whose corresponding
  //! points are equidistant along the curve by TRUE arc length.
  //!
  //! Unlike GCPnts_QuasiUniformAbscissa (which estimates length from a
  //! parameter-uniform polyline and therefore distributes points unevenly on
  //! curves whose parameterization is far from arc length, e.g. high-degree
  //! B-splines with near-degenerate knots), this integrates |C'(u)| and inverts
  //! it per station via GCPnts_AbscissaPoint, so the distribution is robust to
  //! the parameterization. Exactly `numPts` values are produced; the first and
  //! last are the exact curve ends.
  //!
  //! \param[in]  C       the curve to sample (works on Geom curves via
  //!                     GeomAdaptor_Curve and on edges via BRepAdaptor_Curve).
  //! \param[in]  numPts  the number of stations to produce (must be >= 2).
  //! \param[out] params  the resulting parameter values (size == numPts).
  //! \return true in the case of success, false on bad input or a degenerate
  //!         (zero-length) curve.
  asiAlgo_EXPORT bool
    SampleByArcLength(const Adaptor3d_Curve& C,
                      const int              numPts,
                      std::vector<double>&   params);

  //! Suggests the number of intermediate U/V isolines for reconstructing the
  //! base surface of the passed face (e.g. the UNTRIM reconstruction grid).
  //!
  //! The iso counts are scaled to the B-spline pole counts: `(poles - 2)`
  //! intermediate lines, so the total number of isolines (interior plus the two
  //! boundary ones) matches the surface's control-net dimensions. Pole counts
  //! capture both the degree and the segmentation, whereas a knot-based estimate
  //! under-samples CATIA-style high-degree, few-knot patches (e.g. a degree-14
  //! surface with a single knot span). The result is clamped to [1, maxIsos].
  //!
  //! \param[in]  face    the face whose base surface drives the estimate.
  //! \param[out] numU    the suggested number of intermediate U isolines.
  //! \param[out] numV    the suggested number of intermediate V isolines.
  //! \param[in]  maxIsos the safety cap against runaway reconstruction grids.
  //! \return true if `numU`/`numV` were set (the base surface is a B-spline),
  //!         false for analytic surfaces (the caller should keep its defaults).
  asiAlgo_EXPORT bool
    SuggestIsoCount(const TopoDS_Face& face,
                    int&               numU,
                    int&               numV,
                    const int          maxIsos = 15);

  //! Constructs initial spliny plane with the specified numbers of U and V knots.
  //! The U and V degrees of the corresponding basis spline functions will be elevated
  //! up to the passed values of `degU` and `degV` arguments.
  asiAlgo_EXPORT Handle(Geom_BSplineSurface)
    PrepareInitialPlane(const Handle(asiAlgo_BaseCloud<double>)& pts,
                        const int                                numUKnots,
                        const int                                numVKnots,
                        const int                                degU,
                        const int                                degV);

#if defined USE_MOBIUS
  //! Prepares pinpoint constraints for approximation as a point cloud.
  asiAlgo_EXPORT void
    PrepareConstraints(const double                             prec,
                       const Handle(TopTools_HSequenceOfShape)& edges,
                       const Handle(asiAlgo_BaseCloud<double>)& extras,
                       const mobius::t_ptr<mobius::t_pcloud>&   pts);
#endif

  //! Measures the deviation between the passed B-spline surface and
  //! a scattered point cloud.
  asiAlgo_EXPORT void
    MeasureDeviation(const Handle(Geom_BSplineSurface)&       bsurf,
                     const Handle(asiAlgo_BaseCloud<double>)& pts,
                     double&                                  minDeviation,
                     double&                                  maxDeviation,
                     double&                                  avrDeviation,
                     gp_Pnt&                                  maxDevPt);

  //! Measures the deviation between two passed B-spline surfaces.
  //! \param[in]  resSurf  the surface constructed by an approximation algorithm.
  //! \param[in]  initSurf the initial surface to compare with.
  //! \param[out] maxDev   the computed max deviation.
  //! \param[in]  plotter  the plotter entry.
  asiAlgo_EXPORT void
    MeasureDeviation(const Handle(Geom_BSplineSurface)& resSurf,
                     const Handle(Geom_BSplineSurface)& initSurf,
                     double&                            maxDev,
                     ActAPI_PlotterEntry                plotter);

  //! Measures the deviation between two passed B-spline curves.
  //! \param[in]  resCurve  the B-spline curve constructed by an approximation algorithm.
  //! \param[in]  initCurve the initial curve to compare with.
  //! \param[out] maxDev    the computed max deviation.
  //! \param[in]  plotter   the plotter entry.
  asiAlgo_EXPORT void
    MeasureDeviation(const Handle(Geom_BSplineCurve)& resCurve,
                     const Handle(Geom_BSplineCurve)& initCurve,
                     double&                          maxDev,
                     ActAPI_PlotterEntry              plotter);

  //! Returns a unit-invariant fuzzy/coincidence tolerance for a curve network:
  //! `fraction` of the bounding-box diagonal spanned by the passed shapes,
  //! floored at Precision::Confusion().
  //!
  //! Anchoring the tolerance to the model size (instead of an absolute value)
  //! keeps General-Fuse-based crossing detection stable regardless of the import
  //! unit: an absolute 0.1 means 0.1 mm at MM but 100 mm at M, which makes the
  //! fuse fabricate spurious crossings on scaled/dense nets.
  //!
  //! \param[in] shapes   the shapes (typically the network edges) that set the scale.
  //! \param[in] fraction the fraction of the bounding-box diagonal (default 1e-4).
  //! \return the relative fuzzy value.
  asiAlgo_EXPORT double
    RelativeFuzz(const TopTools_ListOfShape& shapes,
                 const double                fraction = 1.0e-4);

  //! Orders a curve network (profiles, guides) into a geometrically
  //! consistent sequence, so that the index order of the profiles and guides
  //! matches their spatial order along the network. This is what a Gordon
  //! surface builder expects on input: it makes the intersection parameter
  //! matrices monotonic.
  //!
  //! The network is intersected ONCE here (the expensive General Fuse). The
  //! resulting 3D crossing points are returned in `grid` (already permuted) so
  //! the caller can hand them to the surface builder for reuse, avoiding a
  //! second intersection -- the parameters are then recovered by reprojection.
  //!
  //! Both `profiles` and `guides` are reordered in place. Individual curve
  //! directions are NOT touched (the surface builder takes care of orienting
  //! them); only the order of the curves changes.
  //!
  //! \param[in,out] profiles the profile edges (matrix rows); reordered in place.
  //! \param[in,out] guides   the guide edges (matrix columns); reordered in place.
  //! \param[out]    grid     the (reordered) 3D crossing points for reuse.
  //! \param[in]     progress the progress notifier.
  //! \param[in]     plotter  the imperative plotter.
  //! \return true in the case of success, false -- otherwise.
  asiAlgo_EXPORT bool
    OrderCurveNetwork(std::vector<TopoDS_Edge>& profiles,
                      std::vector<TopoDS_Edge>& guides,
                      asiAlgo_CurveNetworkGrid& grid,
                      ActAPI_ProgressEntry      progress = nullptr,
                      ActAPI_PlotterEntry       plotter  = nullptr);
}
