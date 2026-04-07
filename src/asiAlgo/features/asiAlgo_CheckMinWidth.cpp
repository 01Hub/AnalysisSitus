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

// asiAlgo includes
#include <asiAlgo_BuildMinAreaRect.h>
#include <asiAlgo_CheckVertexVexity.h>
#include <asiAlgo_DiscrBuilder.h>
#include <asiAlgo_DiscrParams.h>
#include <asiAlgo_FeatureAttrAngle.h>
#include <asiAlgo_FeatureAngleType.h>
#include <asiAlgo_Utils.h>

// OCCT includes
#include <Bnd_B2d.hxx>
#include <BndLib_Add2dCurve.hxx>
#include <BRep_Tool.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <GCPnts_UniformAbscissa.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_TrimmedCurve.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dAPI_InterCurveCurve.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopTools_IndexedMapOfShape.hxx>

using namespace asiAlgo;

//-----------------------------------------------------------------------------

namespace
{
  //! Computes intersection between a 2D ray and a line segment.
  //! \param[in]  rayOrigin    ray origin point.
  //! \param[in]  rayDir       ray direction (must be normalized).
  //! \param[in]  segA         segment start point.
  //! \param[in]  segB         segment end point.
  //! \param[out] t            parameter along ray (intersection = rayOrigin + t*rayDir).
  //! \param[out] hitPoint     intersection point in 2D.
  //! \return true if intersection exists (t >= 0 and within segment), false otherwise.
  [[maybe_unused]]
  bool IntersectRaySegment2d(const gp_Pnt2d& rayOrigin,
                             const gp_Vec2d& rayDir,
                             const gp_Pnt2d& segA,
                             const gp_Pnt2d& segB,
                             double&         t,
                             gp_Pnt2d&       hitPoint)
  {
    const gp_Vec2d segDir = gp_Vec2d(segA, segB);

    // Solve: rayOrigin + t*rayDir = segA + s*segDir
    // Using Cramer's rule for the 2x2 system.
    const double det = rayDir.X() * (-segDir.Y()) - rayDir.Y() * (-segDir.X());

    // Parallel or collinear.
    if ( Abs(det) < Precision::Confusion() )
      return false;

    const gp_Vec2d AP(rayOrigin, segA);

    t = (AP.X() * (-segDir.Y()) - AP.Y() * (-segDir.X())) / det;
    const double s = (AP.X() * rayDir.Y() - AP.Y() * rayDir.X()) / det;

    // Check if intersection is valid.
    if ( t < 0. || s < 0. || s > 1. )
      return false;

    // Compute hit point.
    hitPoint = rayOrigin.XY() + t * rayDir.XY();

    return true;
  }
}

//-----------------------------------------------------------------------------

asiAlgo_CheckMinWidth::asiAlgo_CheckMinWidth(const TopoDS_Shape&  shape,
                                             ActAPI_ProgressEntry progress,
                                             ActAPI_PlotterEntry  plotter)
: ActAPI_IAlgorithm ( progress, plotter ),
  m_shape           ( shape ),
  m_minWidth        ( RealLast() )
{}

//-----------------------------------------------------------------------------

asiAlgo_CheckMinWidth::asiAlgo_CheckMinWidth(const Handle(asiAlgo_AAG)& aag,
                                             ActAPI_ProgressEntry       progress,
                                             ActAPI_PlotterEntry        plotter)
: ActAPI_IAlgorithm ( progress, plotter ),
  m_aag             ( aag ),
  m_minWidth        ( RealLast() )
{
  if ( !m_aag.IsNull() )
    m_shape = m_aag->GetMasterShape();
}

//-----------------------------------------------------------------------------

bool asiAlgo_CheckMinWidth::operator()(const int faceID)
{
  /* ====================
   *  Stage 1: Get ready.
   * ==================== */

  m_results.clear();
  m_minWidth = RealLast();

  if ( m_shape.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Null shape.");
    return false;
  }

  if ( m_aag.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Null AAG.");
    return false;
  }

  // Get the target face.
  const TopoDS_Face& face = m_aag->GetFace(faceID);

  // Ray length: UV diagonal is long enough to always reach the boundary.
  double umin, umax, vmin, vmax;
  asiAlgo_Utils::CacheFaceUVBounds(faceID, m_aag, umin, umax, vmin, vmax);
  //
  const double rayLen = std::sqrt( (umax - umin)*(umax - umin) +
                                   (vmax - vmin)*(vmax - vmin) );

  /* ===============================================
   *  Stage 2: Discretize face and collect pcurves.
   * =============================================== */

  // Discretization parameters.
  const double uvGrain = (umax - umin + vmax - vmin) * 0.01;
  //
  discr::Params params;
  params.SetMinElemSize(uvGrain);
  params.SetMaxElemSize(uvGrain * 10);
  params.SetDeviationAngle(1.*M_PI/180.); // 1 degree.

  // Discretize the face.
  discr::Builder discretizer(face);
  discretizer.SetParams(params);
  discretizer.Tessellate();

  // Access the discrete model.
  Handle(discr::Model) M = discretizer.GetModel();
  //
  if ( M.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Failed to discretize face.");
    return false;
  }

  // Get the discretized face.
  const discr::Face& dFace = M->GetFace(1);

  /* =================================================
   *  Stage 3: Align UV domain by "rotating calipers".
   * ================================================= */

  // Collect all UV points from all wires.
  std::vector<gp_Pnt> uvPoints3D;
  //
  for ( int w = 1; w <= dFace.GetNbWires(); ++w )
  {
    const discr::Wire& wire = dFace.GetWire(w);

    for ( int e = 1; e <= wire.GetNbEdges(); ++e )
    {
      const discr::PairOfPEdgeBoolean& edgeData = wire.GetEdgeData(e);
      const discr::Edge*               pEdge    = edgeData.first;
      const discr::Curve2d&            pcurve   = pEdge->GetPCurve(1);

      for ( int p = 1; p <= pcurve.NbPoints(); ++p )
      {
        const gp_Pnt2d& uv = pcurve.Point(p);
        uvPoints3D.push_back( gp_Pnt(uv.X(), uv.Y(), 0.) );
      }
    }
  }

  // Compute min-area bounding box.
  asiAlgo_BuildMinAreaRect::BoundingBox bbox;
  TopoDS_Wire                           bboxWire;
  //
  if ( !asiAlgo_BuildMinAreaRect::Calculate(uvPoints3D, bbox, bboxWire) )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Failed to compute min-area rectangle.");
    return false;
  }

  // Get the rotation angle.
  gp_Trsf2d R;
  //
  const double uvAngle = bbox.widthAngle;
  R.SetRotation(gp::Origin2d(), uvAngle);

  m_progress.SendLogMessage(LogInfo(Normal) << "UV rotation angle: %1 deg."
                                            << (uvAngle * 180. / M_PI) );

  /* ====================================================
   *  Stage 4: Collect and transform analytical pcurves.
   * ==================================================== */

  Bnd_Box2d domainBbox;

  const double curveDiscrStep = Min( Abs(umax - umin)*0.1, Abs(vmax - vmin)*0.1 );

  // Collect analytical pcurves from face edges and apply rotation.
  std::vector<t_pcu> pcurves;
  //
  for ( TopExp_Explorer eexp(face, TopAbs_EDGE); eexp.More(); eexp.Next() )
  {
    const TopoDS_Edge& E = TopoDS::Edge( eexp.Current() );

    double f, l;
    Handle(Geom2d_Curve) c2d = BRep_Tool::CurveOnSurface(E, face, f, l);
    //
    if ( c2d.IsNull() )
      continue;

    // Apply rotation transformation to the pcurve.
    Handle(Geom2d_Curve)
      rotatedCurve = Handle(Geom2d_Curve)::DownCast( c2d->Transformed(R) );

    // Create trimmed curve with the same parameter bounds as the owner edge.
    // We will work with trimmed curves to get correct intersection results.
    Handle(Geom2d_TrimmedCurve)
      tc = new Geom2d_TrimmedCurve(rotatedCurve, f, l);

    // Discretize.
    std::vector<gp_Pnt2d> pcuProbes;
    //
    Geom2dAdaptor_Curve adaptorCurve;
    adaptorCurve.Load( tc,
                       tc->FirstParameter(),
                       tc->LastParameter() );
    //
    GCPnts_UniformAbscissa discrCurve( adaptorCurve,
                                       curveDiscrStep,
                                       tc->FirstParameter(),
                                       tc->LastParameter() );
    //
    for ( int i = 1; i <= discrCurve.NbPoints(); ++i )
    {
      const double u = discrCurve.Parameter(i);
      //
      pcuProbes.push_back( adaptorCurve.Value(u) );
    }

    // Bounds.
    Bnd_Box2d bbox2d;
    BndLib_Add2dCurve::AddOptimal(tc,
                                  tc->FirstParameter(),
                                  tc->LastParameter(),
                                  Precision::PConfusion(),
                                  bbox2d);
    //
    pcurves.push_back({tc, bbox2d, pcuProbes});

    // Enlarge the bbox of the rotated UV domain.
    domainBbox.Add(bbox2d);

    // Draw the rotated pcurve.
    m_plotter.DRAW_CURVE2D(tc, Color_White, "minwidth_boundary");
  }

  if ( pcurves.empty() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "No pcurves found on face.");
    return false;
  }

  m_progress.SendLogMessage( LogInfo(Normal) << "Collected and transformed %1 pcurves."
                                             << (int)( pcurves.size() ) );

  // Decide on the raycasting direction.
  double uMin, vMin, uMax, vMax;
  domainBbox.Get(uMin, vMin, uMax, vMax);
  //
  gp_Dir2d rayDir = (uMax - uMin) > (vMax - vMin) ? gp::DY2d() : gp::DX2d();

  /* ==================
   *  Stage 6: Raycast.
   * ================== */

  // Loop over pcurves.
  for ( size_t pcuIdx = 0; pcuIdx < pcurves.size(); ++pcuIdx )
  {
    const t_pcu& pcu = pcurves[pcuIdx];

    // Loop over probe points.
    for ( const auto& probe : pcu.probes )
    {
      gp_Ax2d ax(probe, rayDir);

      std::optional<gp_Pnt2d>
        ipt = this->raycast(ax,
                            rayLen,
                            pcurves,
                            pcuIdx); // skip the source curve

      if ( !ipt.has_value() )
        continue;

      m_plotter.DRAW_LINK(probe, *ipt, Color_Khaki, "ray");

      const double d = probe.Distance(*ipt);
      //
      if ( d < m_minWidth )
      {
        m_minWidth = d;
      }
    }
  }


  //// Store the minimum width result.
  //if ( m_minWidth < RealLast() )
  //  m_results.push_back( {minProbe, minHit, m_minWidth} );

  return true;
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

//-----------------------------------------------------------------------------

std::optional<gp_Pnt2d>
  asiAlgo_CheckMinWidth::raycast(const gp_Ax2d&            ax,
                                 const double              rayLen,
                                 const std::vector<t_pcu>& pcurves,
                                 const size_t              skipIdx) const
{
  if ( pcurves.empty() )
    return std::optional<gp_Pnt2d>();

  // Two options: two attempts.
  gp_Ax2d rays[2] = { ax, ax.Reversed() };

  // Find intersections.
  int                     attempt = -1;
  bool                    stop    = false;
  bool                    isInter = false;
  Handle(Geom2d_Line)     rayCurve;
  std::optional<gp_Pnt2d> ipt;
  //
  do
  {
    attempt++;

    // Iterate over the passed pcurves to find the tentative ones.
    std::vector<t_pcu> tentativePcurves;
    //
    for ( size_t pci = 0; pci < pcurves.size(); ++pci )
    {
      if ( pci == skipIdx )
        continue;

      // Use another structure for a bounding box that allows
      // for testing rays.
      Bnd_B2d B;
      //
      double curveUmin, curveVmin, curveUmax, curveVmax;
      pcurves[pci].bbox2d.Get(curveUmin, curveVmin, curveUmax, curveVmax);
      //
      B.Add( gp_XY(curveUmin, curveVmin) );
      B.Add( gp_XY(curveUmax, curveVmax) );

      if ( B.IsOut(rays[attempt]) )
        continue;

      tentativePcurves.push_back(pcurves[pci]);
    }
    //
    if ( tentativePcurves.empty() )
      return std::optional<gp_Pnt2d>();

    // Build a parametric line for the intersection test.
    rayCurve = new Geom2d_Line( rays[attempt].Location(),
                                rays[attempt].Direction() );

    // Find intersections.
    // NOTE: In some cases, coincident intersection points can appear where pcurves join.
    //       As we need to count intersections, the coincident points are being resolved
    //       in the following loop.
    std::vector<gp_XY> ipts; // Intersection points.
    //
    for ( auto pcu : tentativePcurves )
    {
      Geom2dAPI_InterCurveCurve intCC(new Geom2d_TrimmedCurve(rayCurve, 0, rayLen),
                                      pcu.c2d);

      for ( int isol = 1; isol <= intCC.NbPoints(); ++isol )
      {
        const gp_XY nextIpt = intCC.Point(isol).Coord();

        // Search for coincident points.
        bool isUnique = true;
        for ( const auto& pt : ipts )
        {
          if ( (pt - nextIpt).Modulus() < Precision::PConfusion() )
          {
            isUnique = false;
            break;
          }
        }

        // Add the unique point.
        if ( isUnique )
          ipts.push_back(nextIpt);
      }
    }
    //
    const int nsols = int( ipts.size() );
    //
    isInter = ( nsols && (nsols % 2) );

    if ( isInter )
    {
      ipt  = ipts[0];
      stop = true;
    }

    if ( attempt == 1 )
      stop = true;
  }
  while ( !stop );

  return ipt;
}
