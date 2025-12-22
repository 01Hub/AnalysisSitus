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
#include "asiAlgo_Timer.h"

// Mobius includes
#include <mobius/cascade.h>

// Standard includes
#include <algorithm>

using namespace asiAlgo::polygon;
using namespace mobius;

namespace
{
  gp_XYZ P3D(const t_uv& uv)
  {
    return gp_XYZ( uv.U(), uv.V(), 0. );
  }
}

//-----------------------------------------------------------------------------

ConvexNFP::ConvexNFP(ActAPI_ProgressEntry progress,
                     ActAPI_PlotterEntry  plotter)
//
: ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

bool ConvexNFP::operator()(const t_ptr<geom_Polygon>& A,
                           const t_ptr<geom_Polygon>& B,
                           t_ptr<geom_Polygon>&       NFP,
                           const bool                 animate) const
{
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
  B->GetEdgesAsVectors(B_vec);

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

    /*m_plotter.DRAW_VECTOR_AT( gp::Origin(),
                              gp_Vec(v.U(), v.V(), 0.),
                              Color_Red,
                              t_asciiString("vec A") + angleDeg );*/
  }

  //m_plotter.DRAW_VECTOR_AT( gp::Origin(),
  //                          gp_Vec(A_vec[0].U(), A_vec[0].V(), 0.),
  //                          Color_Red,
  //                         "ref" );

  for ( const auto& v : B_vec )
  {
    double angleDeg = OX.Angle( gp_Vec2d( v.U(), v.V() ) )*180./M_PI;
    //
    if ( angleDeg < 0 )
      angleDeg = 360. + angleDeg;

    B_with_angles.push_back({v, angleDeg, false});

    /*m_plotter.DRAW_VECTOR_AT( gp::Origin(),
                              gp_Vec(v.U(), v.V(), 0.),
                              Color_Green,
                              t_asciiString("vec B") + angleDeg );*/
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

  //for ( const auto& E : E_with_angles )
  //{
  //  const t_uv&  v        = E.first;
  //  const double angleDeg = E.second;

  //  m_plotter.DRAW_VECTOR_AT( gp::Origin(),
  //                            gp_Vec(v.U(), v.V(), 0.),
  //                            Color_Red,
  //                            t_asciiString("E") + angleDeg );
  //}

  // Sum up all vectors to obtain the outcome NFP.
  std::vector<t_uv> NFP_poles = {E_with_angles[0].uv};
  //
  for ( size_t k = 1; k < E_with_angles.size(); ++k )
  {
    const t_uv& lastPole = NFP_poles[NFP_poles.size() - 1];
    t_uv        P        = lastPole + E_with_angles[k].uv;

    /*m_plotter.DRAW_VECTOR_AT( ::P3D(lastPole),
                              ::P3D(E_with_angles[k].uv),
                              E_with_angles[k].isA ? Color_Red : Color_Green,
                              t_asciiString("E") + E_with_angles[k].angleDeg );*/

    NFP_poles.push_back(P);
  }

  NFP = new geom_Polygon(NFP_poles);

  const size_t A_refIdx   = A->GetMaxUPoleIdx();
  const size_t NFP_refIdx = NFP->GetMaxUPoleIdx();

  t_uv A_transform = NFP_poles[NFP_refIdx] - A->GetPoles()[A_refIdx];
  //
  A->Move(A_transform);

  m_plotter.REDRAW_SHAPE("A_moved",
                          cascade::GetOpenCascadeFace(A),
                          Color_White, 1, true);

  m_plotter.REDRAW_POINT("A_moved_anchor",
                        ::P3D( A->GetPoles()[A_refIdx] ),
                          Color_Red);

 /* {
    for ( auto& B_pole : B->ChangePoles() )
    {
      B_pole *= -1;
    }
  }*/

  const size_t B_refIdx = B->GetMinUPoleIdx();

  t_ptr<geom_Polygon> NFP_quantified = NFP;

  if ( animate )
  {
    double NFP_uMin, NFP_uMax, NFP_vMin, NFP_vMax;
    NFP->GetBounds(NFP_uMin, NFP_uMax, NFP_vMin, NFP_vMax);
    //
    const double quant = Min(NFP_uMax - NFP_uMin, NFP_vMax - NFP_vMin)*0.1;

    // Make extra poles at a distance of the passed step.
    NFP_quantified = NFP->Quantify(quant);
  }
  //
  NFP_poles = NFP_quantified->GetPoles();

  m_plotter.REDRAW_SHAPE("NFP_AB",
                          cascade::GetOpenCascadeFace(NFP_quantified),
                          Color_Yellow, 1., true);

  for ( const auto& NFP_pole : NFP_poles )
  {
    //Sleep(1000);

    t_uv B_transform = NFP_pole - B->GetPoles()[B_refIdx];

    B->Move(B_transform);

    m_plotter.REDRAW_SHAPE("B_moved",
                            cascade::GetOpenCascadeFace(B),
                            Color_White, 1, true);
    //
    m_plotter.REDRAW_POINT("B_moved_anchor",
                          ::P3D( B->GetPoles()[B_refIdx] ),
                            Color_Green);

    B->Move( B_transform.Inverted() );

    //break;
  }

  return true;
}
