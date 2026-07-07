//-----------------------------------------------------------------------------
// Created on: 18 March 2023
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
#include "asiAlgo_AppSurfUtils.h"

#if defined USE_MOBIUS
  // Mobius includes
  #include <mobius/cascade.h>
#endif

// OpenCascade includes
#include <Bnd_Box.hxx>
#include <BRep_Tool.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <Extrema_ExtPS.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <GCPnts_UniformAbscissa.hxx>
#include <Geom_Plane.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <GeomConvert.hxx>
#include <GeomLib.hxx>
#include <NCollection_CellFilter.hxx>
#include <Precision.hxx>
#include <ShapeAnalysis_Curve.hxx>
#include <ShapeAnalysis_Surface.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>

// STL includes
#include <algorithm>
#include <numeric>

#if defined USE_MOBIUS
  using namespace mobius;
#endif

//-----------------------------------------------------------------------------

namespace
{
  //! Spatial filter to avoid repeated pinpoint constraints.
  class ApproxInspector : public NCollection_CellFilter_InspectorXYZ
  {
  public:
    typedef gp_XYZ Target;

    //! Constructor with the tolerance to set.
    ApproxInspector(const double tol)
    { m_tol = tol * tol; m_isFind = false; }

    void ClearFind()
    { m_isFind = false; }

    const bool IsFind() const
    { return m_isFind; }

    //! Set current point to search for coincidence.
    void SetCurrent (const gp_XYZ& pnt)
    { m_current = pnt; }

    //! Implementation of inspection method.
    NCollection_CellFilter_Action Inspect(const Target& obj)
    {
      const gp_XYZ pt = m_current.Subtracted(obj);
      const double sqDist = pt.SquareModulus();
      if( sqDist < m_tol )
        m_isFind = true;

      return CellFilter_Keep;
    }

  private:
    double m_tol;     //!< Squared comparison tolerance.
    gp_XYZ m_current; //!< Current point.
    bool   m_isFind;  //!< Detection state.
  };

}

//-----------------------------------------------------------------------------

bool asiAlgo_AppSurfUtils::SampleByArcLength(const Adaptor3d_Curve& C,
                                             const int              numPts,
                                             std::vector<double>&   params)
{
  params.clear();

  if ( numPts < 2 )
    return false;

  const double f0 = C.FirstParameter();
  const double l0 = C.LastParameter();
  const double L  = GCPnts_AbscissaPoint::Length(C);

  if ( L <= Precision::Confusion() )
    return false; // Degenerate (zero-length) curve.

  params.reserve(numPts);
  //
  for ( int i = 0; i < numPts; ++i )
  {
    double u;
    //
    if ( i == 0 )
      u = f0; // Exact start, no inversion drift.
    else if ( i == numPts - 1 )
      u = l0; // Exact end, no inversion drift.
    else
    {
      const double s = ( L * i ) / ( numPts - 1 );
      GCPnts_AbscissaPoint ap(C, s, f0);
      u = ap.IsDone() ? ap.Parameter()
                      : f0 + ( l0 - f0 )*i / ( numPts - 1 ); // Parametric fallback.
    }

    params.push_back(u);
  }

  return true;
}

//-----------------------------------------------------------------------------

bool asiAlgo_AppSurfUtils::SuggestIsoCount(const TopoDS_Face& face,
                                           int&               numU,
                                           int&               numV,
                                           const int          maxIsos)
{
  Handle(Geom_Surface) surf = BRep_Tool::Surface(face);
  //
  if ( surf.IsNull() )
    return false;

  // Unwrap a rectangular trimmed wrapper to reach the basis surface.
  Handle(Geom_RectangularTrimmedSurface)
    rts = Handle(Geom_RectangularTrimmedSurface)::DownCast(surf);
  //
  if ( !rts.IsNull() )
    surf = rts->BasisSurface();

  Handle(Geom_BSplineSurface)
    bs = Handle(Geom_BSplineSurface)::DownCast(surf);
  //
  if ( bs.IsNull() )
    return false; // Analytic surface: caller keeps its defaults.

  numU = bs->NbUPoles() - 2; if ( numU < 1 ) numU = 1; else if ( numU > maxIsos ) numU = maxIsos;
  numV = bs->NbVPoles() - 2; if ( numV < 1 ) numV = 1; else if ( numV > maxIsos ) numV = maxIsos;

  return true;
}

//-----------------------------------------------------------------------------

Handle(Geom_BSplineSurface)
  asiAlgo_AppSurfUtils::PrepareInitialPlane(const Handle(asiAlgo_BaseCloud<double>)& pts,
                                            const int                                numUKnots,
                                            const int                                numVKnots,
                                            const int                                degU,
                                            const int                                degV)
{
  /* =================
   *  Contract checks.
   * ================= */

  const int numPts = pts->GetNumberOfElements();

  if ( numPts < 4 )
    return nullptr;

  if ( (numUKnots < 2) || (numVKnots < 2) )
    return nullptr;

  /* ============
   *  Make plane.
   * ============ */

  // Convert points to array.
  TColgp_Array1OfPnt ptsArray(1, numPts);
  //
  for ( int i = 0; i < numPts; ++i )
    ptsArray(i + 1).ChangeCoord() = pts->GetElement(i);

  gp_Ax2 planeAx;
  bool   isSingular;
  //
  GeomLib::AxeOfInertia(ptsArray, planeAx, isSingular);
  //
  if ( isSingular )
    return nullptr;

  // Compute UV bounds of the points cloud on the plane.
  gp_Pln PlanInit(planeAx);
  const gp_XYZ O  = PlanInit.Location().XYZ();
  const gp_XYZ dX = PlanInit.XAxis().Direction().XYZ();
  const gp_XYZ dY = PlanInit.YAxis().Direction().XYZ();
  double U, V, UMax, UMin, VMax, VMin;
  UMax = VMax = RealFirst();
  UMin = VMin = RealLast();
  //
  for ( int i = ptsArray.Lower(); i <= ptsArray.Upper(); ++i )
  {
    const gp_XYZ theV( ptsArray(i).XYZ() - O );
    U = theV.Dot(dX);
    V = theV.Dot(dY);
    if ( UMax < U ) UMax = U;
    if ( UMin > U ) UMin = U;
    if ( VMax < V ) VMax = V;
    if ( VMin > V ) VMin = V;
  }

  // Compute correction of UV bounds.
  const double DeltaU = 1.e-3 * (UMax - UMin);
  const double DeltaV = 1.e-3 * (VMax - VMin);
  UMax += DeltaU;
  UMin -= DeltaU;
  VMax += DeltaV;
  VMin -= DeltaV;

  // Create trimmed plane and convert it to B-spline.
  Handle(Geom_Surface)
    SurfInit = new Geom_RectangularTrimmedSurface(new Geom_Plane(PlanInit), UMin, UMax, VMin, VMax);
  //
  Handle(Geom_BSplineSurface)
    SurfRes = GeomConvert::SurfaceToBSplineSurface(SurfInit);

  SurfRes->IncreaseDegree(degU, degV);

  /* ===========
   *  Add knots.
   * =========== */

  // Insert knots if needed
  if ( numUKnots > 2 )
  {
    const double            ParaU = UMax - UMin;
    TColStd_Array1OfReal    UKnotB(1, numUKnots - 2);
    TColStd_Array1OfInteger UMultB(1, numUKnots - 2);
    //
    for ( int i = 1; i <= numUKnots - 2; ++i )
    {
      UKnotB.SetValue( i, UMin + (ParaU*i)/(double)(numUKnots - 1) );
      UMultB.SetValue( i, 1 );
    }
    SurfRes->InsertUKnots(UKnotB, UMultB);
  }
  if ( numVKnots > 2 )
  {
    const double            ParaV = VMax - VMin;
    TColStd_Array1OfReal    VKnotB(1, numVKnots - 2);
    TColStd_Array1OfInteger VMultB(1, numVKnots - 2);
    //
    for ( int i = 1; i <= numVKnots - 2; ++i )
    {
      VKnotB.SetValue( i, VMin + (ParaV*i)/(double)(numVKnots - 1) );
      VMultB.SetValue( i, 1);
    }
    SurfRes->InsertVKnots(VKnotB, VMultB);
  }

  return SurfRes;
}

//-----------------------------------------------------------------------------

#if defined USE_MOBIUS

void asiAlgo_AppSurfUtils::PrepareConstraints(const double                             prec,
                                              const Handle(TopTools_HSequenceOfShape)& edges,
                                              const Handle(asiAlgo_BaseCloud<double>)& extras,
                                              const t_ptr<t_pcloud>&                   pts)
{
  const double tol = 0.5*prec;
  NCollection_CellFilter<ApproxInspector> cellFilter(tol);

  /* ================================
    *  Add constraints over the edges.
    * ================================ */

  // Iterate over edges to add point constraints.
  for ( int eidx = 1; eidx <= edges->Size(); ++eidx )
  {
    const TopoDS_Edge& edge = TopoDS::Edge( edges->Value(eidx) );
    BRepAdaptor_Curve curve(edge);
    //
    const double f = curve.FirstParameter();
    const double l = curve.LastParameter();

    GCPnts_UniformAbscissa splitter( curve, prec, Precision::Confusion() );
    int pointCount = splitter.IsDone() ? splitter.NbPoints() : 2;
    std::vector<double> params;

    params.push_back(f);
    for ( int aJ = 2; aJ < pointCount; ++aJ )
    {
      double param = splitter.Parameter(aJ);
      params.push_back(param);
    }
    params.push_back(l);

    // Add points to the collection of constraints using cell filter.
    for ( const auto p : params )
    {
      const gp_Pnt pnt = curve.Value(p);

      ApproxInspector inspector(tol);
      const gp_XYZ min = inspector.Shift(pnt.XYZ(), -tol);
      const gp_XYZ max = inspector.Shift(pnt.XYZ(),  tol);

      inspector.ClearFind();
      inspector.SetCurrent( pnt.XYZ() );
      cellFilter.Inspect(min, max, inspector);

      if ( !inspector.IsFind() )
      {
        cellFilter.Add( pnt.XYZ(), pnt.XYZ() );

        pts->AddPoint( cascade::GetMobiusPnt(pnt) );
      }
    }
  }

  /* ================================
    *  Add optional inner constraints.
    * ================================ */

  if ( !extras.IsNull() )
  {
    for ( int i = 0; i < extras->GetNumberOfElements(); ++i )
    {
      gp_Pnt Pi = extras->GetElement(i);

      pts->AddPoint( cascade::GetMobiusPnt(Pi) );
    }
  }
}

#endif

//-----------------------------------------------------------------------------

void asiAlgo_AppSurfUtils::MeasureDeviation(const Handle(Geom_BSplineSurface)&       bsurf,
                                            const Handle(asiAlgo_BaseCloud<double>)& pts,
                                            double&                                  minDeviation,
                                            double&                                  maxDeviation,
                                            double&                                  avrDeviation,
                                            gp_Pnt&                                  maxDevPt)
{
  double U, V, UMin, UMax, VMin, VMax;
  double curDev = 0, minDev = 0, maxDev = 0, summDev = 0;

  bsurf->Bounds(UMin, UMax, VMin, VMax);

  double Tolerance = Precision::PConfusion();
  GeomAdaptor_Surface gas(bsurf);

  Extrema_ExtPS extPS;
  extPS.Initialize(gas, UMin, UMax, VMin, VMax, Tolerance, Tolerance);

  const int nPts = pts->GetNumberOfElements();
  //
  for ( int i = 0; i < nPts; ++i )
  {
    gp_XYZ P = pts->GetElement(i);
    extPS.Perform(P);

    double curDist, dist;
    int    index = 1;

    if ( extPS.IsDone() && (extPS.NbExt() > 0) )
    {
      dist = extPS.SquareDistance(1);

      for ( int j = 2; j <= extPS.NbExt(); ++j )
      {
        curDist = extPS.SquareDistance(j);

        if ( curDist < dist )
        {
          dist = curDist;
          index = j;
        }
      }
    }

    extPS.Point(index).Parameter(U, V);

    gp_Pnt Pntproj;
    bsurf->D0(U, V, Pntproj);
    const gp_XYZ gap3d(P - Pntproj.XYZ());
    const gp_XY con2d(U, V);

    curDev = Pntproj.Distance(P);
    summDev += curDev;
    if ( i == 1 )
    {
      minDev = curDev;
      maxDev = curDev;

      maxDevPt = P;
    }
    else
    {
      if ( curDev < minDev )
        minDev = curDev;
      if ( curDev > maxDev )
      {
        maxDev   = curDev;
        maxDevPt = P;
      }
    }
  }

  minDeviation = minDev;
  maxDeviation = maxDev;
  avrDeviation = summDev / nPts;
}

//-----------------------------------------------------------------------------

void asiAlgo_AppSurfUtils::MeasureDeviation(const Handle(Geom_BSplineSurface)& resSurf,
                                            const Handle(Geom_BSplineSurface)& initSurf,
                                            double&                            maxDev,
                                            ActAPI_PlotterEntry                plotter)
{
  const int numSteps = 10;

  /* ===============================================
   *  Prepare probe points on the untrimmed surface.
   * =============================================== */

  double uMin, uMax, vMin, vMax;
  resSurf->Bounds(uMin, uMax, vMin, vMax);

  const double uStep = (uMax - uMin) / numSteps;
  const double vStep = (vMax - vMin) / numSteps;

  // Choose u values
  std::vector<double> U;
  {
    double u     = uMin;
    bool   uStop = false;
    //
    while ( !uStop )
    {
      if ( (u > uMax) || Abs(u - uMax) < 1e-6 )
      {
        u     = uMax;
        uStop = true;
      }

      U.push_back(u);
      u += uStep;
    }
  }

  // Choose v values
  std::vector<double> V;
  {
    double v     = vMin;
    bool   vStop = false;
    //
    while ( !vStop )
    {
      if ( (v > vMax) || Abs(v - vMax) < 1e-6 )
      {
        v     = vMax;
        vStop = true;
      }

      V.push_back(v);
      v += vStep;
    }
  }

  /* =======================================
   *  Check distance to the initial surface.
   * ======================================= */

  ShapeAnalysis_Surface sas(initSurf);

  double maxDist = 0;

  for ( const auto u : U )
  {
    for ( const auto v : V )
    {
      gp_Pnt   probe  = resSurf->Value(u, v);
      gp_Pnt2d projUV = sas.ValueOfUV(probe, 1e-3);
      gp_Pnt   proj   = initSurf->Value( projUV.X(), projUV.Y() );

      const double d = proj.Distance(probe);
      //
      if ( d > maxDist )
        maxDist = d;
    }
  }

  maxDev = maxDist;
}

//-----------------------------------------------------------------------------

void asiAlgo_AppSurfUtils::MeasureDeviation(const Handle(Geom_BSplineCurve)& resCurve,
                                            const Handle(Geom_BSplineCurve)& initCurve,
                                            double&                          maxDev,
                                            ActAPI_PlotterEntry              plotter)
{
  const int numSteps = 10;

  /* =============================================
   *  Prepare probe points on the untrimmed curve.
   * ============================================= */

  const double uMin  = resCurve->FirstParameter();
  const double uMax  = resCurve->LastParameter();
  const double uStep = (uMax - uMin) / numSteps;

  // Choose u values
  std::vector<double> U;
  {
    double u     = uMin;
    bool   uStop = false;
    //
    while ( !uStop )
    {
      if ( (u > uMax) || Abs(u - uMax) < 1e-6 )
      {
        u     = uMax;
        uStop = true;
      }

      U.push_back(u);
      u += uStep;
    }
  }

  /* =====================================
   *  Check distance to the initial curve.
   * ===================================== */

  ShapeAnalysis_Curve sac;

  double maxDist = 0;

  for ( const auto u : U )
  {
    gp_Pnt probe = resCurve->Value(u);

    // Project onto the initial curve.
    gp_Pnt proj;
    double param;
    //
    const double d = sac.Project(initCurve, probe, 1e-3, proj, param);

    if ( d > maxDist )
      maxDist = d;
  }

  maxDev = maxDist;
}

//-----------------------------------------------------------------------------

namespace
{
  //! Converts an edge to a B-spline curve (the form the intersector expects).
  Handle(Geom_BSplineCurve) edgeToBSpline(const TopoDS_Edge& edge)
  {
    double f, l;
    Handle(Geom_Curve) C = BRep_Tool::Curve(edge, f, l);
    //
    if ( C.IsNull() )
      return nullptr;

    if ( !C->IsInstance( STANDARD_TYPE(Geom_TrimmedCurve) ) )
      C = new Geom_TrimmedCurve(C, f, l);

    return GeomConvert::CurveToBSplineCurve(C);
  }

  //! Computes the permutation `order` (new -> old index) that sorts the curves
  //! of one family by their mean parameter along the other family. `byRows` =
  //! true orders the profiles (rows) by their mean v-parameter; `byRows` =
  //! false orders the guides (columns) by their mean u-parameter. Missing
  //! crossings are ignored when averaging.
  void computeOrder(const math_Matrix&              params,
                    const asiAlgo_CurveNetworkGrid& grid,
                    const bool                      byRows,
                    std::vector<int>&               order)
  {
    const int nRows = params.RowNumber();
    const int nCols = params.ColNumber();
    const int n     = byRows ? nRows : nCols;
    const int m     = byRows ? nCols : nRows;

    std::vector<double> mean(n, 0.);
    //
    for ( int a = 0; a < n; ++a )
    {
      double sum = 0.; int cnt = 0;
      //
      for ( int b = 0; b < m; ++b )
      {
        const int r = byRows ? a : b;
        const int c = byRows ? b : a;
        //
        if ( !grid[r][c].found )
          continue;

        sum += params(r, c);
        ++cnt;
      }
      mean[a] = cnt ? sum / cnt : RealLast(); // Push empty curves to the end.
    }

    order.resize(n);
    std::iota( order.begin(), order.end(), 0 );
    std::stable_sort( order.begin(), order.end(),
                      [&mean](int i, int j) { return mean[i] < mean[j]; } );
  }
}

double asiAlgo_AppSurfUtils::RelativeFuzz(const TopTools_ListOfShape& shapes,
                                          const double                fraction)
{
  Bnd_Box box;
  //
  for ( TopTools_ListOfShape::Iterator it(shapes); it.More(); it.Next() )
    BRepBndLib::Add( it.Value(), box );

  const double diag = box.IsVoid() ? 0. : sqrt( box.SquareExtent() );

  return std::max( Precision::Confusion(), fraction*diag );
}

//-----------------------------------------------------------------------------

bool asiAlgo_AppSurfUtils::OrderCurveNetwork(std::vector<TopoDS_Edge>& profiles,
                                             std::vector<TopoDS_Edge>& guides,
                                             asiAlgo_CurveNetworkGrid& grid,
                                             ActAPI_ProgressEntry      progress,
                                             ActAPI_PlotterEntry       plotter)
{
  const int nP = (int) profiles.size();
  const int nG = (int) guides.size();
  //
  if ( !nP || !nG )
  {
    progress.SendLogMessage(LogErr(Normal) << "Empty curve network.");
    return false;
  }

  // Convert edges to B-spline curves for the intersector.
  std::vector<Handle(Geom_BSplineCurve)> profileCurves, guideCurves;
  //
  for ( const auto& e : profiles )
  {
    Handle(Geom_BSplineCurve) C = ::edgeToBSpline(e);
    if ( C.IsNull() )
    {
      progress.SendLogMessage(LogErr(Normal) << "A profile edge has no 3D curve.");
      return false;
    }
    profileCurves.push_back(C);
  }
  //
  for ( const auto& e : guides )
  {
    Handle(Geom_BSplineCurve) C = ::edgeToBSpline(e);
    if ( C.IsNull() )
    {
      progress.SendLogMessage(LogErr(Normal) << "A guide edge has no 3D curve.");
      return false;
    }
    guideCurves.push_back(C);
  }

  /* ========================================================
   *  Intersect the network ONCE (the expensive General Fuse).
   * ======================================================== */

  math_Matrix uParams(0, nP - 1, 0, nG - 1);
  math_Matrix vParams(0, nP - 1, 0, nG - 1);
  //
  asiAlgo_IntersectCurves intersector(progress, plotter);
  //
  if ( !intersector.Perform(profileCurves, guideCurves, uParams, vParams, grid) )
  {
    progress.SendLogMessage(LogErr(Normal) << "Failed to intersect the curve network.");
    return false;
  }

  /* ==============================================
   *  Derive the orderings and permute the network.
   * ============================================== */

  // Profiles (rows) are ordered by their position along the guides (mean
  // v-parameter); guides (columns) by their position along the profiles (mean
  // u-parameter). The two orderings are independent.
  std::vector<int> profileOrder, guideOrder;
  ::computeOrder(vParams, grid, true,  profileOrder);
  ::computeOrder(uParams, grid, false, guideOrder);

  // Apply the permutations to the edges and to the crossing grid.
  std::vector<TopoDS_Edge> newProfiles(nP), newGuides(nG);
  asiAlgo_CurveNetworkGrid newGrid( nP, std::vector<asiAlgo_CurveCrossing>(nG) );
  //
  for ( int a = 0; a < nP; ++a )
  {
    newProfiles[a] = profiles[ profileOrder[a] ];
    //
    for ( int b = 0; b < nG; ++b )
      newGrid[a][b] = grid[ profileOrder[a] ][ guideOrder[b] ];
  }
  //
  for ( int b = 0; b < nG; ++b )
    newGuides[b] = guides[ guideOrder[b] ];

  profiles = newProfiles;
  guides   = newGuides;
  grid     = newGrid;

  progress.SendLogMessage(LogInfo(Normal) << "Ordered curve network: %1 profiles, %2 guides."
                                          << nP << nG);

  return true;
}
