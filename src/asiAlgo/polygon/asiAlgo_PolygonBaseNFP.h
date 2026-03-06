//-----------------------------------------------------------------------------
// Created on: 16 January 2026
//-----------------------------------------------------------------------------
// Copyright (c) 2026-present, Quaoar Studio LLC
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
#include <mobius/core_BBox2d.h>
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
//! Base class for no-fit polygon algorithms.
class BaseNFP : public ActAPI_IAlgorithm
{
public:

  //! Ctor.
  asiAlgo_EXPORT
    BaseNFP(ActAPI_ProgressEntry progress = nullptr,
            ActAPI_PlotterEntry  plotter  = nullptr);

public:

  //! Builds a convex hull around the two passed polygons.
  asiAlgo_EXPORT static bool
    ComputeConvexHull(const mobius::t_ptr<mobius::geom_Polygon>& A,
                      const mobius::t_ptr<mobius::geom_Polygon>& B,
                      mobius::t_ptr<mobius::geom_Polygon>&       res);

  //! Returns the area of the bounding box for two polygons.
  asiAlgo_EXPORT static double
    ComputeBboxArea(const mobius::t_ptr<mobius::geom_Polygon>& A,
                    const mobius::t_ptr<mobius::geom_Polygon>& B);

  //! Returns the area of the convex hull for two polygons.
  asiAlgo_EXPORT static std::optional<double>
    ComputeHullArea(const mobius::t_ptr<mobius::geom_Polygon>& A,
                    const mobius::t_ptr<mobius::geom_Polygon>& B);

  //! Returns the area of the convex hull for a single polygon.
  asiAlgo_EXPORT static std::optional<double>
    ComputeHullArea(const mobius::t_ptr<mobius::geom_Polygon>& A);

  //! Computes the bounding box for two polygons.
  asiAlgo_EXPORT static mobius::t_bbox2d
    ComputeBbox(const mobius::t_ptr<mobius::geom_Polygon>& A,
                const mobius::t_ptr<mobius::geom_Polygon>& B);

protected:

  //! Returns the UV coordinates in the XOY plane with `Z=0`.
  asiAlgo_EXPORT static gp_XYZ
    p3d(const mobius::t_uv& uv);

  //! Evaluates the passed two-dimensional point in the XOY plane.
  asiAlgo_EXPORT static gp_XYZ
    p3d(const std::optional<mobius::t_uv>& uv);

};

} // polygon
} // asiAlgo
