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

// Own include
#include <asiAlgo_CheckMinWidth.h>

// OCCT includes
#include <BRepExtrema_DistShapeShape.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>

//-----------------------------------------------------------------------------

asiAlgo_CheckMinWidth::asiAlgo_CheckMinWidth(const TopoDS_Shape&  shape,
                                             ActAPI_ProgressEntry progress,
                                             ActAPI_PlotterEntry  plotter)
: ActAPI_IAlgorithm (progress, plotter),
  m_shape           (shape),
  m_minWidth        (RealLast())
{}

//-----------------------------------------------------------------------------

asiAlgo_CheckMinWidth::asiAlgo_CheckMinWidth(const Handle(asiAlgo_AAG)& aag,
                                             ActAPI_ProgressEntry       progress,
                                             ActAPI_PlotterEntry        plotter)
: ActAPI_IAlgorithm (progress, plotter),
  m_aag             (aag),
  m_minWidth        (RealLast())
{
  if ( !m_aag.IsNull() )
    m_shape = m_aag->GetMasterShape();
}

//-----------------------------------------------------------------------------

bool asiAlgo_CheckMinWidth::operator()(const int    faceID,
                                       const double threshold)
{
  m_results.clear();
  m_minWidth = RealLast();

  if ( m_shape.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Null shape.");
    return false;
  }

  // TODO: Implement the UV-space raycasting algorithm.
  // Steps:
  // 1. Get the face by faceID
  // 2. Find all concave edges of the face
  // 3. Find all convex vertices at these concave edges (probe points)
  // 4. For each probe point:
  //    a. Transform to UV space of the face
  //    b. Raycast across the face domain
  //    c. Find the shortest ray
  // 5. Construct 2D curve for the shortest ray
  // 6. Map back to 3D and measure arc length
  // 7. Update m_minWidth and m_results

  m_progress.SendLogMessage(LogWarn(Normal) << "Algorithm not yet implemented.");
  return false;
}

//-----------------------------------------------------------------------------

double asiAlgo_CheckMinWidth::GetMinWidth() const
{
  return m_minWidth;
}

//-----------------------------------------------------------------------------

const std::vector<asiAlgo_CheckMinWidth::t_result>&
  asiAlgo_CheckMinWidth::GetResults() const
{
  return m_results;
}
