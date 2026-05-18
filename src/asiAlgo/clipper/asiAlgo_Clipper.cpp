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

// Own include
#include <asiAlgo_Clipper.h>

// asiAlgo includes
#include <asiAlgo_ConvertCurve.h>
#include <asiAlgo_Utils.h>

// OCCT includes
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Wire.hxx>


// Clipper includes
#include <clipper2/clipper.h>
#include <clipper2/clipper.core.h>

//-----------------------------------------------------------------------------

bool asiAlgo_Clipper::Union(const TopoDS_Shape&                 shape,
                            std::vector<std::vector<gp_Pnt2d>>& paths,
                            ActAPI_ProgressEntry                progress,
                            ActAPI_PlotterEntry                 plotter)
{
  Clipper2Lib::PathsD clip, subject;

  bool isFirst = true;
  TopExp_Explorer expF(shape, TopAbs_FACE);
  for (; expF.More(); expF.Next())
  {
    const TopoDS_Face& face = TopoDS::Face(expF.Value());
    TopoDS_Wire outerWire = asiAlgo_Utils::ComputeOuterWire(face);

    std::vector<gp_Pnt> points;
    asiAlgo_ConvertCurve::Convert2Polyline(outerWire, points);

    Clipper2Lib::PathD pathD;

    std::vector<gp_Pnt>::const_iterator itP = points.cbegin();
    for (; itP != points.cend(); ++itP)
    {
      Clipper2Lib::Point<double> point(itP->X(), itP->Y());
      pathD.push_back(point);
    }

    if (!isFirst)
    {
      clip.push_back(pathD);
    }
    else
    {
      subject.push_back(pathD);
      isFirst = false;
    }
  }

  Clipper2Lib::PathsD solution;
  solution = Clipper2Lib::Union(subject, clip, Clipper2Lib::FillRule::NonZero);

  Clipper2Lib::PathsD::const_iterator itClipperSolution = solution.cbegin();
  for (; itClipperSolution != solution.cend(); ++itClipperSolution)
  {
    std::vector<gp_Pnt2d> occtPath;

    Clipper2Lib::PathD clipperPath = *itClipperSolution;
    Clipper2Lib::PathD::const_iterator itClipperPath = clipperPath.cbegin();
    for (; itClipperPath != clipperPath.cend(); ++itClipperPath)
    {
      Clipper2Lib::Point<double> clipperPoint = *itClipperPath;
      occtPath.push_back(gp_Pnt2d(clipperPoint.x, clipperPoint.y));
    }

    paths.push_back(occtPath);
  }

  return true;
}

//-----------------------------------------------------------------------------

bool asiAlgo_Clipper::Union(const std::vector<std::vector<gp_Pnt2d>>& polys,
                            std::vector<std::vector<gp_Pnt2d>>&       result,
                            ActAPI_ProgressEntry                      progress)
{
  // Decimal precision used by Clipper2 for the double->int64 conversion.
  const int precision = 6;

  // Pack the input polygons as Clipper2 subject paths.
  Clipper2Lib::PathsD subject;
  //
  for ( const auto& poly : polys )
  {
    Clipper2Lib::PathD pathD;
    //
    for ( const auto& p : poly )
      pathD.push_back( Clipper2Lib::PointD(p.X(), p.Y()) );
    //
    subject.push_back(pathD);
  }

  // Self-union of the subject paths.
  Clipper2Lib::PathsD solution =
    Clipper2Lib::Union(subject, Clipper2Lib::FillRule::NonZero, precision);

  if ( solution.empty() )
  {
    progress.SendLogMessage(LogWarn(Normal) << "asiAlgo_Clipper::Union: empty result.");
    return false;
  }

  // Unpack the resulting contours.
  for ( const auto& path : solution )
  {
    std::vector<gp_Pnt2d> ring;
    //
    for ( const auto& pt : path )
      ring.push_back( gp_Pnt2d(pt.x, pt.y) );
    //
    result.push_back(ring);
  }

  return true;
}

//-----------------------------------------------------------------------------

bool asiAlgo_Clipper::Offset(const std::vector<std::vector<gp_Pnt2d>>& polys,
                             const double                              delta,
                             std::vector<std::vector<gp_Pnt2d>>&       result,
                             ActAPI_ProgressEntry                      progress)
{
  // Decimal precision used by Clipper2 for the double->int64 conversion.
  const int precision = 6;

  // Pack the input polygons.
  Clipper2Lib::PathsD subject;
  //
  for ( const auto& poly : polys )
  {
    Clipper2Lib::PathD pathD;
    //
    for ( const auto& p : poly )
      pathD.push_back( Clipper2Lib::PointD(p.X(), p.Y()) );
    //
    subject.push_back(pathD);
  }

  // Offset with mitered corners so axis-aligned input stays axis-aligned.
  Clipper2Lib::PathsD solution =
    Clipper2Lib::InflatePaths(subject, delta,
                              Clipper2Lib::JoinType::Miter,
                              Clipper2Lib::EndType::Polygon,
                              2.0, precision);

  if ( solution.empty() )
  {
    progress.SendLogMessage(LogWarn(Normal) << "asiAlgo_Clipper::Offset: empty result.");
    return false;
  }

  // Unpack the resulting contours.
  for ( const auto& path : solution )
  {
    std::vector<gp_Pnt2d> ring;
    //
    for ( const auto& pt : path )
      ring.push_back( gp_Pnt2d(pt.x, pt.y) );
    //
    result.push_back(ring);
  }

  return true;
}
