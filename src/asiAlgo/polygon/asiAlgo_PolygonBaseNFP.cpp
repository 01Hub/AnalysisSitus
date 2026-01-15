//-----------------------------------------------------------------------------
// Created on: 19 December 2024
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

// Own include
#include "asiAlgo_PolygonConvexNFP.h"

// asiAlgo includes
#include "asiAlgo_BaseCloud.h"
#include "asiAlgo_PolygonAnimateNFP.h"
#include "asiAlgo_QuickHull2d.h"
#include "asiAlgo_Timer.h"

// Mobius includes
#include <mobius/core_BBox2d.h>
#include <mobius/cascade.h>

// Standard includes
#include <algorithm>

#undef DRAW_DEBUG
#if defined DRAW_DEBUG
  #pragma message("===== warning: DRAW_DEBUG is enabled")
#endif

using namespace asiAlgo::polygon;
using namespace mobius;

namespace
{
  //! Returns the UV coordinates in the XOY plane with `Z=0`.
  gp_XYZ P3D(const t_uv& uv)
  {
    return gp_XYZ( uv.U(), uv.V(), 0. );
  }

  //! Computes the bounding box for two polygons.
  t_bbox2d ComputeBbox(const t_ptr<geom_Polygon>& A,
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

  //! Builds a convex hull around the two passed polygons.
  bool ComputeConvexHull(const t_ptr<geom_Polygon>& A,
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

  //! Returns the area of the bounding box for two polygons.
  double ComputeBboxArea(const t_ptr<geom_Polygon>& A,
                         const t_ptr<geom_Polygon>& B)
  {
    t_bbox2d bbox = ComputeBbox(A, B);

    return bbox.ComputeArea();
  }

  //! Returns the area of the convex hull for two polygons.
  std::optional<double>
    ComputeHullArea(const t_ptr<geom_Polygon>& A,
                    const t_ptr<geom_Polygon>& B)
  {
    t_ptr<geom_Polygon> hull;
    const bool isOk = ComputeConvexHull(A, B, hull);
    //
    if ( !isOk )
      return std::nullopt;

    return hull->ComputeArea(true);
  }
}

//-----------------------------------------------------------------------------

bool ConvexNFP::OptimizePair(const t_ptr<geom_Polygon>& A,
                             const double               stepAngleDeg,
                             t_ptr<geom_Polygon>&       resA,
                             t_ptr<geom_Polygon>&       resB,
                             ActAPI_ProgressEntry       progress,
                             ActAPI_PlotterEntry        plotter)
{
  double              nextAngleDeg = 0;
  bool                stop         = false;
  double              bestArea     = DBL_MAX;
  t_ptr<geom_Polygon> bestA, bestB;

  // NFP algorithm.
  ConvexNFP computeNFP(progress, plotter);

  // Optimization loop.
  do
  {
    // Let B be a copy of A.
    t_ptr<geom_Polygon>
      B = A->CopyRotated(nextAngleDeg);

    plotter.DRAW_SHAPE(cascade::GetOpenCascadeFace(B),
                       Color_Blue, 1, true, "next_B");

    // Build NFP for A and B.
    t_ptr<geom_Polygon> NFP_AB;
    //
    if ( !computeNFP(A, B, NFP_AB, true, false) )
    {
      progress.SendLogMessage(LogErr(Normal) << "Failed to compute NFP for the angle "
                                                "value of %1 deg." << nextAngleDeg);
      return false;
    }

    plotter.DRAW_SHAPE(cascade::GetOpenCascadeFace(NFP_AB),
                       Color_Yellow, 1, true, "next_NFP");

    // Quantify NFP.
    {
      double NFP_uMin, NFP_uMax, NFP_vMin, NFP_vMax;
      NFP_AB->GetBounds(NFP_uMin, NFP_uMax, NFP_vMin, NFP_vMax);
      //
      const double quant = Min(NFP_uMax - NFP_uMin, NFP_vMax - NFP_vMin)*0.1;

      // Make extra poles at a distance of the passed step.
      NFP_AB = NFP_AB->QuantifyMid(quant);
    }

    // Check different positions of B w.r.t. NFP to choose the most
    // optimal one.
    const std::vector<t_uv>& NFP_poles = NFP_AB->GetPoles();
    //
    for ( const auto& NFP_pole : NFP_poles )
    {
      t_uv B_transform = NFP_pole - B->GetRefOrigin();

      B->Move(B_transform, true);

      const double area = *( ::ComputeHullArea(A, B) );
      //
      if ( area < bestArea )
      {
        bestArea = area;
        bestA    = A->Copy();
        bestB    = B->Copy();
      }

      /*if ( !plotter.Access().IsNull() )
      {
        t_asciiString B_name = "B_moved_";
        B_name += "pairArea";
        B_name += area;

        plotter.DRAW_SHAPE(cascade::GetOpenCascadeFace(B),
                           Color_Blue, 1, true, B_name);
      }*/

      //
      //m_plotter.REDRAW_POINT("B_moved_anchor",
      //                      ::P3D( B->GetPoles()[B_refIdx] ),
      //                        Color_Green);

      B->Move( B_transform.Inverted(), true );
    }

    nextAngleDeg += stepAngleDeg;
    //
    if ( nextAngleDeg > 360. )
    {
      stop = true;
      continue;
    }
  }
  while ( !stop );

  resA = bestA;
  resB = bestB;

  return true;
}

//-----------------------------------------------------------------------------

ConvexNFP::ConvexNFP(ActAPI_ProgressEntry progress,
                     ActAPI_PlotterEntry  plotter)
//
: ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

bool ConvexNFP::operator()(const t_ptr<geom_Polygon>& a,
                           const t_ptr<geom_Polygon>& b,
                           t_ptr<geom_Polygon>&       nfp,
                           const bool                 minkowski,
                           const bool                 animate,
                           const int                  sleep) const
{
  bool isOk = false;

  if ( minkowski )
  {
    isOk = this->computeMinkowski(a, b, nfp);
  }
  else
  {
    isOk = this->computeEdgeOrdering(a, b, nfp);
  }

  if ( animate && isOk )
  {
    AnimateNFP doAnimate(m_progress, m_plotter);
    doAnimate(a, b, nfp, sleep);
  }

  return isOk;
}

//-----------------------------------------------------------------------------

bool ConvexNFP::computeEdgeOrdering(const t_ptr<geom_Polygon>& a,
                                    const t_ptr<geom_Polygon>& b,
                                    t_ptr<geom_Polygon>&       nfp) const
{
  // Make copies to make sure that the inputs are not affected.
  t_ptr<t_polygon> A = a->Copy();
  t_ptr<t_polygon> B = b->CopyReversed(); // For proper edge ordering.

  //t_uv SHIFT(-10., -20.);

  const size_t A_refIdx = A->GetMaxUPoleIdx();
  const size_t B_refIdx = B->GetMinUPoleIdx();

  //B->ChangeRefPoint() = B->GetPoles()[ B->GetMinUPoleIdx() ] + SHIFT;

  struct t_vecInfo
  {
    t_uv   uv;
    double angleDeg; // From 0 to 2*Pi.
    bool   isA;      // Whether from A or B.

    t_vecInfo() : angleDeg(0.), isA(false) {}

    t_vecInfo(const t_uv&  _uv,
              const double _angleDeg,
              const bool   _isA) : uv(_uv), angleDeg(_angleDeg), isA(_isA) {}
  };

  std::vector<t_uv> A_vec, B_vec;
  //
  A->GetEdgesAsVectors(A_vec);
  //B->GetEdgesAsVectors(B_vec);

  ///
  for ( int k = 1; k <= (int) B->GetPoles().size(); ++k )
  {
    int prev = k - 1;
    int curr = ( k == B->GetPoles().size() ) ? 0 : k;

    t_uv coord = B->GetPoles()[curr] - B->GetPoles()[prev];
    //
    //coord += SHIFT;

    B_vec.push_back(coord);
  }
  ///

  std::vector<t_vecInfo> A_with_angles;
  std::vector<t_vecInfo> B_with_angles;

  gp_Vec2d OX( gp::DX2d() );

  for ( const auto& v : A_vec )
  {
    double angleDeg = OX.Angle( gp_Vec2d( v.U(), v.V() ) )*180./M_PI;
    //
    if ( angleDeg < 0 )
      angleDeg = 360. + angleDeg;

    A_with_angles.push_back({v, angleDeg, true});

    m_plotter.DRAW_VECTOR_AT( gp::Origin(),
                              gp_Vec(v.U(), v.V(), 0.),
                              Color_Red,
                              t_asciiString("vec A") + angleDeg );
  }

  for ( const auto& v : B_vec )
  {
    double angleDeg = OX.Angle( gp_Vec2d( v.U(), v.V() ) )*180./M_PI;
    //
    if ( angleDeg < 0 )
      angleDeg = 360. + angleDeg;

    B_with_angles.push_back({v, angleDeg, false});

    m_plotter.DRAW_VECTOR_AT( gp::Origin(),
                              gp_Vec(v.U(), v.V(), 0.),
                              Color_Green,
                              t_asciiString("vec B") + angleDeg );
  }

  // E is a union of A and B.
  std::vector<t_vecInfo> E_with_angles = A_with_angles;
  //
  E_with_angles.insert( E_with_angles.end(),
                        B_with_angles.begin(),
                        B_with_angles.end() );

  // Sort parts by ascending angle.
  std::stable_sort( E_with_angles.begin(), E_with_angles.end(),
                    [&](const t_vecInfo& a,
                        const t_vecInfo& b)
                    {
                      return a.angleDeg < b.angleDeg;
                    } );


  // Sum up all vectors to obtain the outcome NFP.
  std::vector<t_uv> NFP_poles = {E_with_angles[0].uv};
  //
  for ( size_t k = 1; k < E_with_angles.size(); ++k )
  {
    const t_uv& lastPole = NFP_poles[NFP_poles.size() - 1];
    t_uv        P        = lastPole + E_with_angles[k].uv;

    /*if ( m_refShiftB.has_value() )
    {
      t_uv shift = B->GetPoles()[B_refIdx] + *m_refShiftB;
      P += shift;
    }*/

    m_plotter.DRAW_VECTOR_AT( ::P3D(lastPole),
                              ::P3D(E_with_angles[k].uv),
                              E_with_angles[k].isA ? Color_Red : Color_Green,
                              t_asciiString("E") + E_with_angles[k].angleDeg );

    NFP_poles.push_back(P);
  }

  ///
  //t_uv shift = B->GetRefPoint() - B->GetPoles()[B_refIdx];
  ////
  //for ( auto& nfpPole : NFP_poles )
  //  nfpPole += shift;
  ///

  nfp = new geom_Polygon(NFP_poles);

  // Make sure to align `NFP` with `A`.
  const size_t NFP_refIdx = nfp->GetMaxUPoleIdx();
  //
  t_uv T = A->GetPoles()[A_refIdx] - nfp->GetPoles()[NFP_refIdx];
  //

  return true;
}

//-----------------------------------------------------------------------------

bool ConvexNFP::computeMinkowski(const t_ptr<geom_Polygon>& a,
                                 const t_ptr<geom_Polygon>& b,
                                 t_ptr<geom_Polygon>&       nfp) const
{
  t_ptr<t_polygon> A = a->Copy();
  t_ptr<t_polygon> B = b->Copy();

  // Invert `B` for proper Minkowski.
  std::vector<t_uv>& B_poles = B->ChangePoles();
  //
  for ( auto& B_pole : B_poles )
  {
    B_pole *= -1;
  }

  const std::vector<t_uv>& Ai = A->GetPoles();
  const std::vector<t_uv>& Bj = B->GetPoles();

#if defined DRAW_DEBUG
  Handle(asiAlgo_BaseCloud<double>)
    Mi_pts = new asiAlgo_BaseCloud<double>;
#endif

  const double tol = 1000.0;

  // Direct summation.
  // TODO: reserve the size of `Mi`.
  std::vector<gp_XY> Mi;
  //
  for ( size_t i = 0; i < Ai.size(); ++i )
  {
    for ( size_t j = 0; j < Bj.size(); ++j )
    {
      t_uv M = Ai[i] + Bj[j];

      //m_plotter.DRAW_VECTOR_AT( gp::Origin(),
      //                          gp_Vec(Ai[i].U(), Ai[i].V(), 0.),
      //                          Color_Red,
      //                         "vec_A" );

      //m_plotter.DRAW_VECTOR_AT( gp::Origin(),
      //                          gp_Vec(Bj[j].U(), Bj[j].V(), 0.),
      //                          Color_Green,
      //                         "vec_B" );

      //m_plotter.DRAW_VECTOR_AT( gp::Origin(),
      //                          gp_Vec(M.U(), M.V(), 0.),
      //                          Color_White,
      //                         "M" );

      Mi.push_back( gp_XY( M.U(), M.V() ) );

#if defined DRAW_DEBUG
      Mi_pts->AddElement( M.U(), M.V(), 0. );
#endif
    }
  }

#if defined DRAW_DEBUG
  m_plotter.DRAW_POINTS(Mi_pts->GetCoordsArray(), Color_White, "Mi");
#endif

  // Convex hull.
  std::vector<gp_XY>  nfpVec;
  asiAlgo_QuickHull2d qhull(m_progress, m_plotter);
  //
  if ( !qhull(Mi, nfpVec) )
    return false;

  // Make polygon.
  std::vector<t_uv> chPoints;
  chPoints.reserve( nfpVec.size() );
  //
  for ( const auto& hullPt : nfpVec )
  {
    chPoints.push_back( { hullPt.X(), hullPt.Y() } );
  }

  nfp = new geom_Polygon(chPoints);

  return true;
}
