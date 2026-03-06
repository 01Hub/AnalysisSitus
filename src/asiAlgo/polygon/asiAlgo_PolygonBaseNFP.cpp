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

// Own include
#include "asiAlgo_PolygonBaseNFP.h"

// asiAlgo includes
#include "asiAlgo_QuickHull2d.h"

#undef DRAW_DEBUG
#if defined DRAW_DEBUG
  #pragma message("===== warning: DRAW_DEBUG is enabled")
#endif

using namespace asiAlgo::polygon;
using namespace mobius;

//-----------------------------------------------------------------------------

BaseNFP::BaseNFP(ActAPI_ProgressEntry progress,
                 ActAPI_PlotterEntry  plotter)
//
: ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

bool BaseNFP::ComputeConvexHull(const t_ptr<geom_Polygon>& A,
                                const t_ptr<geom_Polygon>& B,
                                t_ptr<geom_Polygon>&       res)
{
  const std::vector<t_uv>& A_poles = A->GetPoles();
  const std::vector<t_uv>& B_poles = B->GetPoles();

  std::vector<gp_XY> pcloud, hull;
  pcloud.reserve( A_poles.size() + B_poles.size() );
  //
  for ( const auto& pole : A_poles )
    pcloud.push_back( gp_XY( pole.U(), pole.V() ) );
  //
  for ( const auto& pole : B_poles )
    pcloud.push_back( gp_XY( pole.U(), pole.V() ) );

  asiAlgo_QuickHull2d qHull;
  //
  if ( !qHull(pcloud, hull) )
  {
    return false;
  }

  // Make polygon.
  std::vector<t_uv> chPoints;
  chPoints.reserve( hull.size() );
  //
  for ( const auto& hullPt : hull )
  {
    chPoints.push_back( { hullPt.X(), hullPt.Y() } );
  }

  res = new geom_Polygon(chPoints);
  return true;
}

//-----------------------------------------------------------------------------

double BaseNFP::ComputeBboxArea(const t_ptr<geom_Polygon>& A,
                                const t_ptr<geom_Polygon>& B)
{
  t_bbox2d bbox = ComputeBbox(A, B);

  return bbox.ComputeArea();
}

//-----------------------------------------------------------------------------

//! Returns the area of the convex hull for two polygons.
std::optional<double>
  BaseNFP::ComputeHullArea(const t_ptr<geom_Polygon>& A,
                           const t_ptr<geom_Polygon>& B)
{
  t_ptr<geom_Polygon> hull;
  const bool isOk = ComputeConvexHull(A, B, hull);
  //
  if ( !isOk )
    return std::nullopt;

  return hull->ComputeArea(true);
}

//-----------------------------------------------------------------------------

//! Returns the area of the convex hull for a single polygon.
std::optional<double>
  BaseNFP::ComputeHullArea(const t_ptr<geom_Polygon>& A)
{
  const std::vector<t_uv>& poles = A->GetPoles();

  std::vector<gp_XY> pcloud, hull;
  pcloud.reserve( poles.size() );
  //
  for ( const auto& pole : poles )
    pcloud.push_back( gp_XY( pole.U(), pole.V() ) );

  asiAlgo_QuickHull2d qHull;
  //
  if ( !qHull(pcloud, hull) )
    return std::nullopt;

  // Make polygon and compute its area.
  std::vector<t_uv> chPoints;
  chPoints.reserve( hull.size() );
  //
  for ( const auto& hullPt : hull )
    chPoints.push_back( { hullPt.X(), hullPt.Y() } );

  t_ptr<geom_Polygon> hullPoly = new geom_Polygon(chPoints);
  return hullPoly->ComputeArea(true);
}

//-----------------------------------------------------------------------------

//! Computes the bounding box for two polygons.
t_bbox2d BaseNFP::ComputeBbox(const t_ptr<geom_Polygon>& A,
                              const t_ptr<geom_Polygon>& B)
{
  t_bbox2d resBbox;

  double A_uMin, A_uMax, A_vMin, A_vMax;
  double B_uMin, B_uMax, B_vMin, B_vMax;
  //
  A->GetBounds(A_uMin, A_uMax, A_vMin, A_vMax);
  B->GetBounds(B_uMin, B_uMax, B_vMin, B_vMax);

  resBbox.Add(A_uMin, A_vMin);
  resBbox.Add(A_uMax, A_vMax);
  resBbox.Add(B_uMin, B_vMin);
  resBbox.Add(B_uMax, B_vMax);

  return resBbox;
}

//-----------------------------------------------------------------------------

gp_XYZ BaseNFP::p3d(const t_uv& uv)
{
  return gp_XYZ( uv.U(), uv.V(), 0. );
}

//-----------------------------------------------------------------------------

gp_XYZ BaseNFP::p3d(const std::optional<t_uv>& uv)
{
  return gp_XYZ( uv->U(), uv->V(), 0. );
}
