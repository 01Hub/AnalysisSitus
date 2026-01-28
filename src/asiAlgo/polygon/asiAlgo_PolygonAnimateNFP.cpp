//-----------------------------------------------------------------------------
// Created on: 30 December 2024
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
#include "asiAlgo_PolygonAnimateNFP.h"

// Mobius includes
#include <mobius/cascade.h>

using namespace asiAlgo::polygon;
using namespace mobius;

//-----------------------------------------------------------------------------

AnimateNFP::AnimateNFP(ActAPI_ProgressEntry progress,
                       ActAPI_PlotterEntry  plotter)
//
: ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

bool AnimateNFP::operator()(const t_ptr<geom_Polygon>& a,
                            const t_ptr<geom_Polygon>& b,
                            const t_ptr<geom_Polygon>& nfp,
                            const int                  sleep) const
{
  // Make copies to make sure that the inputs are not affected.
  t_ptr<t_polygon> A   = a->Copy();
  t_ptr<t_polygon> B   = b->Copy();
  t_ptr<t_polygon> NFP = nfp->Copy();

  if ( !m_plotter.Access().IsNull() )
  {
    m_plotter.REDRAW_SHAPE("A_static",
                            cascade::GetOpenCascadeFace(A/*, refPtA*/),
                            Color_White, 1, true);
  }

  t_ptr<geom_Polygon> NFP_quantified = NFP;

  if ( !m_plotter.Access().IsNull() )
  {
    double NFP_uMin, NFP_uMax, NFP_vMin, NFP_vMax;
    NFP->GetBounds(NFP_uMin, NFP_uMax, NFP_vMin, NFP_vMax);
    //
    const double quant = Min(NFP_uMax - NFP_uMin, NFP_vMax - NFP_vMin)*0.1;

    // Make extra poles at a distance of the passed step.
    NFP_quantified = NFP->Quantify(quant);

    m_plotter.REDRAW_SHAPE("NFP_AB",
                            cascade::GetOpenCascadeFace(NFP_quantified),
                            Color_Yellow, 1., true);

    const std::vector<t_uv>&
      NFP_poles = NFP_quantified->GetPoles();
    //
    for ( const auto& NFP_pole : NFP_poles )
    {
#if defined WIN32
      if ( sleep )
        Sleep(sleep);
#endif

      t_uv B_transform = NFP_pole - B->GetRefOrigin();

      B->Move(B_transform, true);

      if ( !m_plotter.Access().IsNull() )
      {
        m_plotter.REDRAW_SHAPE("B_moved",
                                cascade::GetOpenCascadeFace(B),
                                Color_White, 1, true);
      }

      B->Move( B_transform.Inverted(), true );
    }
  }

  return true;
}
