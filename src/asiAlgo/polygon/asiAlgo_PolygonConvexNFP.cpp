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

//-----------------------------------------------------------------------------

ConvexNFP::ConvexNFP(ActAPI_ProgressEntry progress,
                     ActAPI_PlotterEntry  plotter)
//
: ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

bool ConvexNFP::operator()(const t_ptr<geom_Polygon>& A,
                           const t_ptr<geom_Polygon>& B,
                           t_ptr<geom_Polygon>&       NFP) const
{
  std::vector<t_uv> A_vec, B_vec;
  //
  A->GetEdgesAsVectors(A_vec);
  B->CopyReversed()->GetEdgesAsVectors(B_vec);

  std::vector< std::pair<t_uv, double> > A_with_angles;
  std::vector< std::pair<t_uv, double> > B_with_angles;

  gp_XY OX = gp::DX2d().XY();

  for ( const auto& v : A_vec )
  {
    double angleDeg = gp_Vec2d( v.U(), v.V() ).Angle(OX)*180./M_PI;
    //
    if ( angleDeg < 0 )
      angleDeg = 360. + angleDeg;

    A_with_angles.push_back({v, angleDeg});
  }

  m_plotter.DRAW_VECTOR_AT( gp::Origin(),
                            gp_Vec(A_vec[0].U(), A_vec[0].V(), 0.),
                            Color_Red,
                           "ref" );

  for ( const auto& v : B_vec )
  {
    double angleDeg = gp_Vec2d( v.U(), v.V() ).Angle(OX)*180./M_PI;
    //
    if ( angleDeg < 0 )
      angleDeg = 360. + angleDeg;

    B_with_angles.push_back({v, angleDeg});
  }

  std::vector< std::pair<t_uv, double> > E_with_angles = A_with_angles;
  E_with_angles.insert(E_with_angles.end(), B_with_angles.begin(), B_with_angles.end());

  // Sort parts by ascending angle.
  std::stable_sort( E_with_angles.begin(), E_with_angles.end(),
                    [&](const std::pair<t_uv, double>& a,
                        const std::pair<t_uv, double>& b)
                    {
                      return a.second < b.second;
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
  std::vector<t_uv> NFP_poles = {E_with_angles[0].first};
  //
  for ( size_t k = 1; k < E_with_angles.size(); ++k )
  {
    t_uv P = NFP_poles[NFP_poles.size() - 1] + E_with_angles[k].first;
    //
    NFP_poles.push_back(P);
  }

  NFP = new geom_Polygon(NFP_poles);

  return true;
}
