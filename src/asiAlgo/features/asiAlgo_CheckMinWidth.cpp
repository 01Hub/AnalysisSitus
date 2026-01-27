//-----------------------------------------------------------------------------
// Created on: 28 January 2026
//-----------------------------------------------------------------------------
// Copyright (c) 2022-present, Sergey Slyadnev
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

asiAlgo_CheckMinWidth::asiAlgo_CheckMinWidth(ActAPI_ProgressEntry progress,
                                             ActAPI_PlotterEntry  plotter)
: ActAPI_IAlgorithm (progress, plotter),
  m_minWidth        (RealLast())
{}

//-----------------------------------------------------------------------------

bool asiAlgo_CheckMinWidth::Perform(const TopoDS_Shape& shape,
                                    const double        threshold)
{
  m_results.clear();
  m_minWidth = RealLast();

  if ( shape.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Null shape.");
    return false;
  }

  // Collect all faces.
  std::vector<TopoDS_Face> faces;
  for ( TopExp_Explorer exp(shape, TopAbs_FACE); exp.More(); exp.Next() )
  {
    faces.push_back( TopoDS::Face( exp.Current() ) );
  }

  const int numFaces = (int) faces.size();

  if ( numFaces < 2 )
  {
    m_progress.SendLogMessage(LogWarn(Normal) << "Not enough faces for width analysis.");
    return true;
  }

  // Check distances between all face pairs.
  for ( int i = 0; i < numFaces - 1; ++i )
  {
    for ( int j = i + 1; j < numFaces; ++j )
    {
      BRepExtrema_DistShapeShape distTool(faces[i], faces[j]);

      if ( !distTool.IsDone() )
        continue;

      const double dist = distTool.Value();

      // Skip zero distances (adjacent faces).
      if ( dist < Precision::Confusion() )
        continue;

      // Update minimum width.
      if ( dist < m_minWidth )
        m_minWidth = dist;

      // Record violation.
      if ( dist < threshold )
      {
        t_result res;
        res.Point1   = distTool.PointOnShape1(1);
        res.Point2   = distTool.PointOnShape2(1);
        res.Distance = dist;
        //
        m_results.push_back(res);
      }
    }
  }

  return m_results.empty();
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
