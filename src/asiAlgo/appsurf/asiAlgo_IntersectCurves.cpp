//-----------------------------------------------------------------------------
// Created on: 12 May 2023
//-----------------------------------------------------------------------------
// Copyright (c) 2023-present, Sergey Slyadnev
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
#include <asiAlgo_IntersectCurves.h>

// STL includes
#include <algorithm>

// asiAlgo includes
#include <asiAlgo_AppSurfUtils.h>
#include <asiAlgo_BaseCloud.h>

// OpenCascade includes
#include <BOPAlgo_Builder.hxx>
#include <BOPAlgo_PaveFiller.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <Precision.hxx>
#include <ShapeAnalysis_Curve.hxx>
#include <TopExp.hxx>
#include <TopoDS.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopTools_ListOfShape.hxx>


#undef DRAW_DEBUG
#if defined DRAW_DEBUG
  #pragma message("===== warning: DRAW_DEBUG is enabled")
#endif

namespace
{
  TopoDS_Shape BooleanGeneralFuse(const TopTools_ListOfShape& objects,
                                  const double                fuzz,
                                  BOPAlgo_Builder&            API,
                                  const bool                  glue)
  {
    const bool bRunParallel = false;

    BOPAlgo_PaveFiller DSFiller;
    DSFiller.SetArguments(objects);
    DSFiller.SetRunParallel(bRunParallel);
    DSFiller.SetFuzzyValue(fuzz);
    DSFiller.Perform();
    bool hasErr = DSFiller.HasErrors();
    //
    if ( hasErr )
    {
      return TopoDS_Shape();
    }

    if ( glue )
      API.SetGlue(BOPAlgo_GlueFull);

    API.SetArguments(objects);
    API.SetRunParallel(bRunParallel);
    API.PerformWithFiller(DSFiller);
    hasErr = API.HasErrors();
    //
    if ( hasErr )
    {
      return TopoDS_Shape();
    }

    return API.Shape();
  }

  //! Projects point `P` onto the 3D curve of `edge`. Returns the distance
  //! from `P` to the curve and the parameter of the closest
  //! point.
  double projectPointOnEdge(const TopoDS_Edge& edge,
                            const gp_Pnt&      P,
                            double&            param)
  {
    param = 0.;

    double f, l;
    Handle(Geom_Curve) c3d = BRep_Tool::Curve(edge, f, l);
    //
    if ( c3d.IsNull() )
      return RealLast();

    ShapeAnalysis_Curve sac;
    gp_Pnt proj;
    //
    return sac.Project(c3d, P, Precision::Confusion(), proj, param);
  }

}

//-----------------------------------------------------------------------------

asiAlgo_IntersectCurves::asiAlgo_IntersectCurves(ActAPI_ProgressEntry progress,
                                                 ActAPI_PlotterEntry   plotter)
: ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

bool asiAlgo_IntersectCurves::Perform(const std::vector<Handle(Geom_BSplineCurve)>& uCurves,
                                      const std::vector<Handle(Geom_BSplineCurve)>& vCurves,
                                      math_Matrix&                                  uParams,
                                      math_Matrix&                                  vParams)
{
  asiAlgo_CurveNetworkGrid grid; // Discarded.
  return this->Perform(uCurves, vCurves, uParams, vParams, grid);
}

//-----------------------------------------------------------------------------

bool asiAlgo_IntersectCurves::Perform(const std::vector<Handle(Geom_BSplineCurve)>& uCurves,
                                      const std::vector<Handle(Geom_BSplineCurve)>& vCurves,
                                      math_Matrix&                                  uParams,
                                      math_Matrix&                                  vParams,
                                      asiAlgo_CurveNetworkGrid&                     grid)
{
  const int nU = (int) uCurves.size();
  const int nV = (int) vCurves.size();
  //
  if ( !nU || !nV )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Empty curve network.");
    return false;
  }

  // Missing intersections must be recognizable as zeros downstream.
  uParams.Init(0.);
  vParams.Init(0.);

  // The crossing-point grid is the reusable product of the fuse.
  grid.assign( nU, std::vector<asiAlgo_CurveCrossing>(nV) );

  // Prepare edges. The index of each edge is its matrix row (U) / column (V).
  std::vector<TopoDS_Edge> uEdges, vEdges;
  TopTools_ListOfShape     args;
  //
  for ( const auto& c : uCurves )
  {
    TopoDS_Edge e = BRepBuilderAPI_MakeEdge(c);
    uEdges.push_back(e);
    args.Append(e);
  }
  //
  for ( const auto& c : vCurves )
  {
    TopoDS_Edge e = BRepBuilderAPI_MakeEdge(c);
    vEdges.push_back(e);
    args.Append(e);
  }

  // Scale-relative fuse tolerance, anchored to the input bounding box so it is
  // unit-invariant.
  const double fuzz = asiAlgo_AppSurfUtils::RelativeFuzz(args);
  //
  m_progress.SendLogMessage(LogInfo(Normal) << "Curve-net fuse fuzzy value: %1." << fuzz);

  // Fuse all edges so that every crossing becomes a vertex shared by the
  // profile and the guide that cross there.
  BOPAlgo_Builder algo;
  TopoDS_Shape    fused = BooleanGeneralFuse(args, fuzz, algo, false);
  //
  if ( fused.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "General fuse of the curve network failed.");
    return false;
  }

  // We trust the points the General Fuse produces, not its history. A warning
  // here means the fuse struggled and may have failed to create some crossing
  // vertices in the first place.
  if ( algo.HasWarnings() )
  {
    m_progress.SendLogMessage(LogWarn(Normal) << "The General Fuse reported warnings; some "
                                                 "crossing vertices may be missing.");
  }

  // Collect every crossing vertex the fuse produced. Identity and parameters
  // are then recovered purely geometrically by inverting each vertex onto the
  // original curves (no Boolean history is consulted).
  TopTools_IndexedMapOfShape fusedVerts;
  TopExp::MapShapes(fused, TopAbs_VERTEX, fusedVerts);

  // Diagnostics: draw the raw General Fuse output and ALL of its vertices, so
  // the crossings the fuse actually created are visible independently of our
  // matching (compare "fusedVertices" against "ccCrossings" below).
  if ( !m_plotter.Access().IsNull() )
  {
    m_plotter.REDRAW_SHAPE("fusedResult", fused, Color_White);

    Handle(asiAlgo_BaseCloud<double>) allVerts = new asiAlgo_BaseCloud<double>;
    //
    for ( int k = 1; k <= fusedVerts.Extent(); ++k )
    {
      const gp_Pnt Pv = BRep_Tool::Pnt( TopoDS::Vertex( fusedVerts(k) ) );
      allVerts->AddElement( Pv.X(), Pv.Y(), Pv.Z() );
    }
    //
    m_plotter.DRAW_POINTS(allVerts->GetCoordsArray(), Color_Red, "fusedVertices");

    m_progress.SendLogMessage( LogInfo(Normal) << "General Fuse produced %1 vertices."
                                               << fusedVerts.Extent() );
  }

  // Acceptance tolerance for "the vertex lies on this curve". It scales with the
  // model (relative to the bounding box), with the scale-relative fuse tolerance
  // as a floor -- both are now unit-invariant.
  Bnd_Box bbox;
  BRepBndLib::Add(fused, bbox);
  const double diag       = bbox.IsVoid() ? 0. : sqrt( bbox.SquareExtent() );
  const double onCurveTol = std::max( fuzz, 1.0e-5*diag );

  std::vector<bool>                 filled(nU*nV, false);
  int                               nFilled = 0, nRejected = 0;
  double                            maxAcceptedDist = 0.;
  Handle(asiAlgo_BaseCloud<double>) crossingPts = new asiAlgo_BaseCloud<double>;
  //
  for ( int k = 1; k <= fusedVerts.Extent(); ++k )
  {
    const gp_Pnt P = BRep_Tool::Pnt( TopoDS::Vertex( fusedVerts(k) ) );

    // Nearest profile and nearest guide (pure argmin: a real crossing vertex
    // is closest to its own two curves).
    int    iBest = -1, jBest = -1;
    double dU = RealLast(), dV = RealLast(), paramU = 0., paramV = 0.;
    //
    for ( int i = 0; i < nU; ++i )
    {
      double p; const double d = ::projectPointOnEdge(uEdges[i], P, p);
      if ( d < dU ) { dU = d; iBest = i; paramU = p; }
    }
    //
    for ( int j = 0; j < nV; ++j )
    {
      double p; const double d = ::projectPointOnEdge(vEdges[j], P, p);
      if ( d < dV ) { dV = d; jBest = j; paramV = p; }
    }

    // Accept only if the vertex truly sits on both families; this rejects free
    // curve ends, whose distance to the other family is large.
    if ( iBest < 0 || jBest < 0 || dU > onCurveTol || dV > onCurveTol )
    {
      ++nRejected;
      continue;
    }
    //
    maxAcceptedDist = std::max( maxAcceptedDist, std::max(dU, dV) );

    if ( filled[iBest*nV + jBest] )
    {
      m_progress.SendLogMessage(LogWarn(Normal) << "Profile %1 and guide %2 intersect more than "
                                                   "once; keeping the last crossing."
                                                << iBest << jBest);
    }
    else
    {
      filled[iBest*nV + jBest] = true;
      ++nFilled;
    }

    uParams(iBest, jBest) = paramU;
    vParams(iBest, jBest) = paramV;

    grid[iBest][jBest].P     = P;
    grid[iBest][jBest].found = true;

    crossingPts->AddElement( P.X(), P.Y(), P.Z() );
  }

  m_progress.SendLogMessage(LogInfo(Normal) << "Intersection matching: on-curve tol %1; "
                                               "%2 crossings accepted (max dist %3); "
                                               "%4 vertices rejected."
                                            << onCurveTol << nFilled << maxAcceptedDist << nRejected);

  // Report missing intersections instead of silently leaving zeros.
  if ( nFilled < nU*nV )
  {
    m_progress.SendLogMessage(LogWarn(Normal) << "Curve network is incomplete: %1 of %2 "
                                                 "profile-guide intersections were found; the "
                                                 "missing cells remain zero." << nFilled << nU*nV);
  }

  if ( !m_plotter.Access().IsNull() )
    m_plotter.DRAW_POINTS(crossingPts->GetCoordsArray(), Color_Blue, "ccCrossings");

  return true;
}

//-----------------------------------------------------------------------------

bool asiAlgo_IntersectCurves::Reproject(const std::vector<Handle(Geom_BSplineCurve)>& uCurves,
                                        const std::vector<Handle(Geom_BSplineCurve)>& vCurves,
                                        const asiAlgo_CurveNetworkGrid&               grid,
                                        math_Matrix&                                  uParams,
                                        math_Matrix&                                  vParams)
{
  const int nU = (int) uCurves.size();
  const int nV = (int) vCurves.size();
  //
  if ( !nU || !nV )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Empty curve network.");
    return false;
  }
  //
  if ( (int) grid.size() != nU || ( nU && (int) grid[0].size() != nV ) )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Crossing-point grid does not match the "
                                                "number of curves.");
    return false;
  }

  // Missing intersections must be recognizable as zeros downstream.
  uParams.Init(0.);
  vParams.Init(0.);

  // Build edges once so the projection can reuse them across the grid.
  std::vector<TopoDS_Edge> uEdges, vEdges;
  //
  for ( const auto& c : uCurves )
    uEdges.push_back( BRepBuilderAPI_MakeEdge(c) );
  //
  for ( const auto& c : vCurves )
    vEdges.push_back( BRepBuilderAPI_MakeEdge(c) );

  // Recover the parameters of every known crossing by inverting its 3D point
  // onto the curve it belongs to. The point identity is fixed by the grid, so
  // no matching (argmin) is needed here -- this is a pure, cheap reprojection.
  int                               nFilled = 0;
  Handle(asiAlgo_BaseCloud<double>) crossingPts = new asiAlgo_BaseCloud<double>;
  //
  for ( int i = 0; i < nU; ++i )
    for ( int j = 0; j < nV; ++j )
    {
      if ( !grid[i][j].found )
        continue;

      const gp_Pnt& P = grid[i][j].P;

      double paramU = 0., paramV = 0.;
      ::projectPointOnEdge(uEdges[i], P, paramU);
      ::projectPointOnEdge(vEdges[j], P, paramV);

      uParams(i, j) = paramU;
      vParams(i, j) = paramV;
      ++nFilled;

      crossingPts->AddElement( P.X(), P.Y(), P.Z() );
    }

  m_progress.SendLogMessage(LogInfo(Normal) << "Reprojected %1 of %2 crossing points."
                                            << nFilled << nU*nV);

  if ( !m_plotter.Access().IsNull() )
    m_plotter.DRAW_POINTS(crossingPts->GetCoordsArray(), Color_Blue, "ccCrossings");

  return true;
}
