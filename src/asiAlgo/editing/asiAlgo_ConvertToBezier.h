//-----------------------------------------------------------------------------
// Created on: 16 June 2023
//-----------------------------------------------------------------------------
// Copyright (c) 2023-present, Elizaveta Krylova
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

#ifndef asiAlgo_ConvertToBezier_h
#define asiAlgo_ConvertToBezier_h

// asiAlgo includes
#include <asiAlgo.h>

// ActAPI includes
#include <ActAPI_IAlgorithm.h>

// OCCT includes
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_Curve.hxx>
#include <Geom_Surface.hxx>

// Standard includes
#include <vector>

//-----------------------------------------------------------------------------

//! \ingroup ASI_MODELING
//!
//! Describes the removability status of a single knot after simplification.
struct asiAlgo_KnotStatus
{
  double knotValue;   //!< Parameter value of the knot.
  int    origMult;    //!< Original multiplicity before simplification.
  int    finalMult;   //!< Final multiplicity (0 = fully removed).
  bool   isRemovable; //!< Whether removable within tolerance (per-span OCCT check).
};

//-----------------------------------------------------------------------------

//! \ingroup ASI_MODELING
//!
//! Converts curves and surfaces to 3-degree Bezier form whenever possible.
//! Also provides simplification of Bezier-form BSplines by incremental
//! knot removal within a user-specified tolerance, and analysis of
//! per-knot removability for wireframe visualization.
class asiAlgo_ConvertToBezier : public ActAPI_IAlgorithm
{
  DEFINE_STANDARD_RTTI_INLINE(asiAlgo_ConvertToBezier, ActAPI_IAlgorithm)

public:

  //! Ctor.
  //! \param[in] progress the progress notifier.
  //! \param[in] plotter  the imperative plotter.
  asiAlgo_ConvertToBezier(ActAPI_ProgressEntry progress,
                          ActAPI_PlotterEntry  plotter)
    : ActAPI_IAlgorithm(progress, plotter),
      m_fMaxError(0.),
      m_nbKnotsRemoved(0)
  {}

public:

  //! Converts the passed curve to Bezier curve, degree 3, continuity C1.
  //! \param[in] curve the curve to convert.
  //! \return the converted curve or null if conversion failed.
  asiAlgo_EXPORT Handle(Geom_Curve)
    Perform(const Handle(Geom_Curve)& curve);

  //! Converts the passed surface to Bezier surface, degree (3, 3), continuity C1.
  //! \param[in] surface  the surface to convert.
  //! \param[in] toApprox the Boolean flag indicating whether approximation is allowed
  //!                     to reduce polynomial degrees.
  //! \return the converted surface or null if conversion failed.
  asiAlgo_EXPORT Handle(Geom_Surface)
    Perform(const Handle(Geom_Surface)& surface,
            const bool                  toApprox = false);

public:

  //! Simplifies a BSpline curve (already in Bezier form) by incrementally
  //! removing redundant interior knots within the specified tolerance.
  //! \param[in] curve the BSpline curve to simplify.
  //! \param[in] tol   the maximum allowed local deviation per knot removal.
  //! \return the simplified curve, or null if input is invalid.
  asiAlgo_EXPORT Handle(Geom_BSplineCurve)
    Simplify(const Handle(Geom_BSplineCurve)& curve,
             const double                     tol);

  //! Simplifies a BSpline surface (already in Bezier form) by incrementally
  //! removing redundant interior knots in both U and V directions.
  //! \param[in] surface the BSpline surface to simplify.
  //! \param[in] tol     the maximum allowed local deviation per knot removal.
  //! \return the simplified surface, or null if input is invalid.
  asiAlgo_EXPORT Handle(Geom_BSplineSurface)
    Simplify(const Handle(Geom_BSplineSurface)& surface,
             const double                       tol);

  //! Analyzes removability of each interior knot in the curve without
  //! modifying it. Each knot is tested independently on a fresh copy.
  //! \param[in] curve the BSpline curve to analyze.
  //! \param[in] tol   the tolerance for removability test.
  //! \return vector of per-knot status records.
  asiAlgo_EXPORT std::vector<asiAlgo_KnotStatus>
    Analyze(const Handle(Geom_BSplineCurve)& curve,
            const double                     tol);

  //! Analyzes removability of each interior knot in U and V directions
  //! without modifying the surface. Each knot is tested independently.
  //! \param[in]  surface  the BSpline surface to analyze.
  //! \param[in]  tol      the tolerance for removability test.
  //! \param[out] uStatus  per-knot status for U direction.
  //! \param[out] vStatus  per-knot status for V direction.
  asiAlgo_EXPORT void
    Analyze(const Handle(Geom_BSplineSurface)& surface,
            const double                       tol,
            std::vector<asiAlgo_KnotStatus>&   uStatus,
            std::vector<asiAlgo_KnotStatus>&   vStatus);

public:

  //! \return max achieved error.
  double GetMaxError() const
  {
    return m_fMaxError;
  }

  //! \return number of knots removed in the last Simplify call.
  int GetNbKnotsRemoved() const
  {
    return m_nbKnotsRemoved;
  }

  //! \return per-knot status for curves (after Simplify).
  const std::vector<asiAlgo_KnotStatus>& GetKnotStatus() const
  {
    return m_knotStatus;
  }

  //! \return per-knot status for U direction (after Simplify on surface).
  const std::vector<asiAlgo_KnotStatus>& GetUKnotStatus() const
  {
    return m_uKnotStatus;
  }

  //! \return per-knot status for V direction (after Simplify on surface).
  const std::vector<asiAlgo_KnotStatus>& GetVKnotStatus() const
  {
    return m_vKnotStatus;
  }

protected:

  double m_fMaxError;    //!< Max computed deviation.
  int    m_nbKnotsRemoved; //!< Total knots removed in the last Simplify call.

  std::vector<asiAlgo_KnotStatus> m_knotStatus;  //!< Per-knot status (curve).
  std::vector<asiAlgo_KnotStatus> m_uKnotStatus; //!< Per-knot status, U direction (surface).
  std::vector<asiAlgo_KnotStatus> m_vKnotStatus; //!< Per-knot status, V direction (surface).

};

#endif
