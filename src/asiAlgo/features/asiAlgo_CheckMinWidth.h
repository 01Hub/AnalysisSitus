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

// Active Data includes
#include <ActAPI_IAlgorithm.h>

// OpenCascade includes
#include <Bnd_Box2d.hxx>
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
  //! \param[in] faceID the face ID (1-based index) to analyze.
  //! \return true on success, false if the algorithm could not run (e.g.,
  //!         null AAG or face with no pcurves). Use `GetMinWidth()` and
  //!         `GetResults()` to inspect the measurement outcome.
  asiAlgo_EXPORT bool
    operator()(const int faceID);

public:

  //! \return the minimum width found during analysis.
  asiAlgo_EXPORT double
    GetMinWidth() const;

  //! \return results of the analysis.
  asiAlgo_EXPORT const std::vector<t_result>&
    GetResults() const;

protected:

  //! Casts a ray in the `ax` direction (positive and negative) until
  //! intersection with the given set of curves.
  asiAlgo_EXPORT std::optional<gp_Pnt2d>
    raycast(const gp_Ax2d&            ax,
            const double              rayLen,
            const std::vector<t_pcu>& pcurves,
            const size_t              skipIdx) const;

protected:

  TopoDS_Shape          m_shape;    //!< Part shape.
  Handle(asiAlgo_AAG)   m_aag;      //!< Attributed Adjacency Graph.
  double                m_minWidth; //!< Minimum width found.
  std::vector<t_result> m_results;  //!< Analysis results.

};

#endif
