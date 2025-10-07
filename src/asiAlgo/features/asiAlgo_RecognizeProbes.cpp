//-----------------------------------------------------------------------------
// Created on: 06 October 2025
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Sergey Slyadnev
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
#include "asiAlgo_RecognizeProbes.h"

// Analysis Situs includes
#include "asiAlgo_AAG.h"
#include "asiAlgo_AttrFaceProbe.h"
#include "asiAlgo_ProjectPointOnMesh.h"
#include "asiAlgo_SampleFace.h"

// OpenCascade includes
#include <BRepAdaptor_Surface.hxx>
#include <TopExp_Explorer.hxx>

#undef COUT_DEBUG
#if defined COUT_DEBUG
  #pragma message("===== warning: COUT_DEBUG is enabled")
#endif

//-----------------------------------------------------------------------------

asiAlgo_RecognizeProbes::asiAlgo_RecognizeProbes(const TopoDS_Shape&  shape,
                                                 ActAPI_ProgressEntry progress,
                                                 ActAPI_PlotterEntry  plotter)
//
: asiAlgo_Recognizer ( shape, nullptr, progress, plotter ),
  m_fToler           ( 0.1 ) // mm
{}

//-----------------------------------------------------------------------------

asiAlgo_RecognizeProbes::asiAlgo_RecognizeProbes(const Handle(asiAlgo_AAG)& aag,
                                                 ActAPI_ProgressEntry       progress,
                                                 ActAPI_PlotterEntry        plotter)
//
: asiAlgo_Recognizer ( aag, progress, plotter ),
  m_fToler           ( 0.1 ) // mm
{}

//-----------------------------------------------------------------------------

void asiAlgo_RecognizeProbes::SetTolerance(const double tol)
{
  m_fToler = tol;
}

//-----------------------------------------------------------------------------

double asiAlgo_RecognizeProbes::GetTolerance() const
{
  return m_fToler;
}

//-----------------------------------------------------------------------------

bool asiAlgo_RecognizeProbes::Perform()
{
  // Clean up the result.
  m_result.faces.Clear();
  m_result.ids.Clear();

  const bool toDraw = !m_plotter.Access().IsNull();

  /* =============
   *  Prepare AAG.
   * ============= */

  // Build AAG if not available.
  if ( m_aag.IsNull() )
  {
    m_aag = new asiAlgo_AAG(m_master, false);
  }

  /* ==============
   *  Sample faces.
   * ============== */

#if defined COUT_DEBUG
  TIMER_NEW
  TIMER_GO
#endif

  m_pts = new asiAlgo_BaseCloud<double>;

  // Get the faces to iterate over.
  const TopTools_IndexedMapOfShape& allFaces = m_aag->GetMapOfFaces();
  //
  for ( int f = 1; f <= allFaces.Extent(); ++f )
  {
    const TopoDS_Face& face = TopoDS::Face( allFaces(f) );

    // Get a random sample point.
    math_BullardGenerator RNG;
    gp_Pnt2d uv;
    //
    if ( !asiAlgo_Utils::GetRandomPoint(face, RNG, uv) )
    {
      m_progress.SendLogMessage(LogWarn(Normal) << "Face %1 could not be probed."
                                                << f);
      continue;
    }

    BRepAdaptor_Surface bas(face, false);

    // Evaluate the probe point on the surface.
    gp_Pnt P = bas.Value( uv.X(), uv.Y() );

    m_pts->AddElement(P);

    m_result.ids.Add(f);
  }

#if defined COUT_DEBUG
  TIMER_FINISH
  TIMER_COUT_RESULT_MSG("Probe faces")
#endif

  if ( toDraw )
  {
    m_plotter.REDRAW_POINTS("proj", m_pts->GetCoordsArray(), Color_Violet);
  }

  m_progress.SendLogMessage( LogInfo(Normal) << "Total number of points generated: %1."
                                             << m_pts->GetNumberOfElements() );

  /* ============================
   *  Settle down AAG attributes.
   * ============================ */

  for ( asiAlgo_Feature::Iterator fit(m_result.ids); fit.More(); fit.Next() )
  {
    const int fid = fit.Key();

    Handle(asiAlgo_AttrFaceProbe)
      probeAttr = new asiAlgo_AttrFaceProbe;
    //
    m_aag->SetNodeAttribute(fid, probeAttr);
  }

  return true; // Success.
}
