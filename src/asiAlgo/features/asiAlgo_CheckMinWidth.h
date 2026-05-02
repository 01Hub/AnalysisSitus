//-----------------------------------------------------------------------------
// Created on: 28 January 2026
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

#ifndef asiAlgo_CheckMinWidth_h
#define asiAlgo_CheckMinWidth_h

// asiAlgo includes
#include <asiAlgo_AAG.h>
#include <asiAlgo_BaseCloud.h>
#include <asiAlgo_DiscrClassifier2d.h>

// Active Data includes
#include <ActAPI_IAlgorithm.h>

// OpenCascade includes
#include <Bnd_Box2d.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <TopoDS_Shape.hxx>

//-----------------------------------------------------------------------------

//! \ingroup ASI_AFR
//!
//! Measures minimum material width for faces intended to be end-milled.
//! This algorithm analyzes both flat faces and curved faces (assuming curved
//! faces are milled with ball-end mills) to detect narrow necks that could
//! pose manufacturability issues.
//!
//! \section sec_algorithm Algorithm
//!
//! The algorithm operates on a face-by-face basis using the Attributed
//! Adjacency Graph (AAG) of the CAD part:
//!
//! 1. **Identify candidate probe points**: For the face under analysis, locate
//!    all concave edges (potentially problematic for milling). At these concave
//!    edges, find all convex vertices - these are the locations where narrow
//!    necks typically begin. Additional probe points may be added as needed.
//!
//! 2. **UV-space raycasting**: Transform the problem to the UV parametric space
//!    of the face. From each candidate probe point, cast rays across the face
//!    domain to find potential narrow passages.
//!
//! 3. **Minimum width computation**: Select the shortest ray found during
//!    raycasting. Construct a 2D curve representing this ray in UV space,
//!    map it back to 3D Euclidean space, and measure its arc length. This
//!    length represents the minimum width at that location.
//!
//! The algorithm identifies critical dimensions that constrain the minimum
//! tool diameter for end-milling operations.
class asiAlgo_CheckMinWidth : public ActAPI_IAlgorithm
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiAlgo_CheckMinWidth, ActAPI_IAlgorithm)

public:

  //! Result of minimum width analysis at a specific location.
  struct t_result
  {
    gp_Pnt probe;    //!< First point of the minimum distance pair.
    gp_Pnt hit;      //!< Second point of the minimum distance pair.
    double distance; //!< Distance between Point1 and Point2.

    t_result() : distance(0.0) {}

    t_result(const gp_Pnt& p1, const gp_Pnt& p2, const double dist)
    : probe    (p1),
      hit      (p2),
      distance (dist)
    {}
  };

  //! Pcurve with complementary information used in ray casting.
  struct t_pcu
  {
    Handle(Geom2d_Curve)  c2d;
    Bnd_Box2d             bbox2d;
    std::vector<gp_Pnt2d> probes;
    bool                  isConcave = false; //!< True if the owner edge is concave between the host face and its neighbor.
  };

  //! Pair of optional ray-vs-pcurve intersection points returned by
  //! `raycast`. `concaveHit` considers only intersections with concave
  //! pcurves (used for `minWidth`); `anyHit` considers all pcurves
  //! (used for `minSurfWidth`).
  struct t_raycastHits
  {
    std::optional<gp_Pnt2d> concaveHit;
    std::optional<gp_Pnt2d> anyHit;
  };

public:

  //! Constructor accepting TopoDS_Shape.
  //! \param[in] shape    part shape to analyze.
  //! \param[in] progress progress notifier.
  //! \param[in] plotter  imperative plotter.
  asiAlgo_EXPORT
    asiAlgo_CheckMinWidth(const TopoDS_Shape&  shape,
                          ActAPI_ProgressEntry progress = nullptr,
                          ActAPI_PlotterEntry  plotter  = nullptr);

  //! Constructor accepting AAG.
  //! \param[in] aag      Attributed Adjacency Graph of the part.
  //! \param[in] progress progress notifier.
  //! \param[in] plotter  imperative plotter.
  asiAlgo_EXPORT
    asiAlgo_CheckMinWidth(const Handle(asiAlgo_AAG)& aag,
                          ActAPI_ProgressEntry       progress = nullptr,
                          ActAPI_PlotterEntry        plotter  = nullptr);

public:

  //! Functor interface for minimum width analysis on a specific face.
  //! \param[in] fid the face ID (1-based index) to analyze.
  //! \return true on success, false if the algorithm could not run (e.g.,
  //!         null AAG or face with no pcurves). Use `GetMinWidth()` and
  //!         `GetResults()` to inspect the measurement outcome.
  asiAlgo_EXPORT bool
    operator()(const int fid);

public:

  //! \return the minimum width found during analysis, or `std::nullopt`
  //!         if no narrow passage was detected (e.g., the face has no
  //!         concave edges or no rays produced an intersection). Only
  //!         intersections with concave-edge pcurves are considered;
  //!         only probes located on concave-edge pcurves contribute.
  asiAlgo_EXPORT std::optional<double>
    GetMinWidth() const;

  //! \return the minimum self-surface width found during analysis, or
  //!         `std::nullopt` if no valid measurement was produced. This
  //!         metric considers all boundary pcurves (concave, convex,
  //!         smooth, outer boundary) on both the probe side and the
  //!         hit side, so it represents the narrowest dimension of the
  //!         face itself along the tested directions, regardless of
  //!         which kind of edge bounds it.
  asiAlgo_EXPORT std::optional<double>
    GetMinSurfWidth() const;

  //! \return total number of probe points considered during the last
  //!         `operator()` call, summed across the primary and
  //!         secondary raycasting passes (counts probes from all
  //!         active pcurves, before classifier filtering).
  asiAlgo_EXPORT size_t
    GetNumProbes() const;

  //! \return total number of rays actually emitted during the last
  //!         `operator()` call (probes accepted by the in-face
  //!         classifier), summed across both raycasting passes.
  asiAlgo_EXPORT size_t
    GetNumRays() const;

  //! \return results of the analysis.
  asiAlgo_EXPORT const std::vector<t_result>&
    GetResults() const;

protected:

  //! Casts a ray in the `ax` direction (single, one-sided cast) and
  //! returns the first valid intersection with a concave-edge pcurve
  //! and the first valid intersection with any pcurve. Intersections
  //! in each bucket are deduplicated and gated by an odd-parity check
  //! on the count. The caller is responsible for ensuring `ax` points
  //! into the face interior.
  asiAlgo_EXPORT t_raycastHits
    raycast(const gp_Ax2d&            ax,
            const double              rayLen,
            const std::vector<t_pcu>& pcurves,
            const int                 skipIdx) const;

  //! Runs one raycasting pass in the given direction. Filters out
  //! pcurves parallel to `rayDir`, then for each probe selects the
  //! inward-facing direction (`+rayDir` or `-rayDir`) using the face
  //! classifier, casts a single ray, and updates both `m_minWidth`
  //! (concave-only contribution) and `m_minSurfWidth` (any-pcurve
  //! contribution). Used to test both the aspect-based primary
  //! direction and its perpendicular companion.
  //!
  //! \param[in] classifier discrete-face classifier built once per
  //!                       face by the caller. Used to pick the
  //!                       inward direction on either side of a probe
  //!                       point.
  //! \param[in] stepSize   small UV-space offset used when probing
  //!                       inside/outside on either side of a probe
  //!                       point.
  asiAlgo_EXPORT void
    runRaycastingPass(const gp_Dir2d&                          rayDir,
                      const std::vector<t_pcu>&                pcurves,
                      const double                             rayLen,
                      const double                             stepSize,
                      const gp_Trsf2d&                         R,
                      const BRepAdaptor_Surface&               bas,
                      const asiAlgo::discr::Classifier2d&      classifier,
                      const Handle(asiAlgo_BaseCloud<double>)& probeOrigins,
                      const Handle(asiAlgo_BaseCloud<double>)& probeVectors,
                      std::vector<Handle(Geom2d_Curve)>&       rayCurves,
                      std::vector<Handle(Geom2d_Curve)>&       pmcCurves);

  //! Sanity-checks a candidate min-width segment against false
  //! positives. The candidate is rejected when it is parallel to a
  //! linear pcurve in `pcurves` and its midpoint lies on that pcurve
  //! within `HitToler` (i.e., the "narrow neck" is in fact the segment
  //! riding along an existing edge, not crossing the face). When
  //! `concaveOnly` is true, only concave linear pcurves are considered
  //! (used while validating `minWidth`); when false, all linear
  //! pcurves are considered (used while validating `minSurfWidth`).
  //! Returns true if the candidate is valid.
  asiAlgo_EXPORT bool
    isSolutionValid(const gp_Pnt2d&           probeUV,
                    const gp_Pnt2d&           hitUV,
                    const std::vector<t_pcu>& pcurves,
                    const bool                concaveOnly) const;

protected:

  TopoDS_Shape          m_shape;        //!< Part shape.
  Handle(asiAlgo_AAG)   m_aag;          //!< Attributed Adjacency Graph.
  std::optional<double> m_minWidth;     //!< Minimum width (concave-only), or `std::nullopt` if undetermined.
  std::optional<double> m_minSurfWidth; //!< Minimum self-surface width (any boundary), or `std::nullopt` if undetermined.
  size_t                m_numProbes;    //!< Total probe points considered, summed across both passes.
  size_t                m_numRays;      //!< Total rays actually emitted (probes that passed the classifier).
  std::vector<t_result> m_results;      //!< Analysis results.

};

#endif
