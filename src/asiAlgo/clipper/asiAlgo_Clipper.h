//-----------------------------------------------------------------------------
// Created on: 13 January 2026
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

#ifndef asiAlgo_Clipper_h
#define asiAlgo_Clipper_h

// asiAlgo includes
#include <asiAlgo_AAG.h>

// Active Data includes
#include <ActAPI_IAlgorithm.h>

// OpenCascade includes
#include <ElCLib.hxx>
#include <gce_MakeCirc.hxx>
#include <gce_MakeCirc2d.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom_Circle.hxx>
#include <gp_Pnt.hxx>
#include <ShapeAnalysis.hxx>
#include <TColgp_Array1OfPnt2d.hxx>

//-----------------------------------------------------------------------------

//! \ingroup ASI_MODELING
//!
//! Clipper tool.
//! Performs intersection, union, difference and XOR boolean operations on both simple and complex polygons.
class asiAlgo_Clipper : public ActAPI_IAlgorithm
{
public:

  //! Union.
  //! \param[in]  shape    the initial shape.
  //! \param[out] paths    the resulting contours.
  //! \param[in]  progress the progress notifier.
  //! \param[in]  plotter  the imperative plotter.
  //! \return true in case of success, false -- otherwise.
  asiAlgo_EXPORT static bool
    Union(const TopoDS_Shape&                 shape,
          std::vector<std::vector<gp_Pnt2d>>& paths,
          ActAPI_ProgressEntry                progress = nullptr,
          ActAPI_PlotterEntry                 plotter  = nullptr);

  //! Union of a set of closed polygons given as rings of 2D points.
  //! \param[in]  polys    the input polygons (each a ring of 2D points;
  //!                      the closing segment is implicit).
  //! \param[out] result   the resulting contours of the union (outer
  //!                      boundaries and holes).
  //! \param[in]  progress the progress notifier.
  //! \return true in case of success, false -- otherwise.
  asiAlgo_EXPORT static bool
    Union(const std::vector<std::vector<gp_Pnt2d>>& polys,
          std::vector<std::vector<gp_Pnt2d>>&       result,
          ActAPI_ProgressEntry                      progress = nullptr);

  //! Offsets (inflates or deflates) a set of closed polygons by `delta`.
  //! A positive `delta` inflates, a negative one deflates. Corners are
  //! mitered, so axis-aligned input stays axis-aligned. Composing a
  //! positive and a negative offset of equal magnitude yields a
  //! morphological closing (or opening).
  //! \param[in]  polys    the input polygons (each a ring of 2D points).
  //! \param[in]  delta    the signed offset distance.
  //! \param[out] result   the resulting contours.
  //! \param[in]  progress the progress notifier.
  //! \return true in case of success, false -- otherwise.
  asiAlgo_EXPORT static bool
    Offset(const std::vector<std::vector<gp_Pnt2d>>& polys,
           const double                              delta,
           std::vector<std::vector<gp_Pnt2d>>&       result,
           ActAPI_ProgressEntry                      progress = nullptr);

};

#endif
