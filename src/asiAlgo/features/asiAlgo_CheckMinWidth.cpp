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

#define DegenToler 0.1
#define HitToler 0.1

//-----------------------------------------------------------------------------

namespace
{
  //! Axes vector field.
  struct t_axField
  {
    Handle(asiAlgo_BaseCloud<double>) origins;
    Handle(asiAlgo_BaseCloud<double>) vectors;

    //! Default ctor.
    t_axField() = default;

    //! Allocates heap memory for the field.
    void Alloc()
    {
      origins = new asiAlgo_BaseCloud<double>;
      vectors = new asiAlgo_BaseCloud<double>;
    }
  };

  //! Converts the probe UV point back to the modeling space.
  //! This function accepts the transformation applied in the UV
  //! space to revert it.
  gp_Pnt p3d(const gp_Pnt2d&            uv,
             const gp_Trsf2d&           T,
             const BRepAdaptor_Surface& bas)
  {
    gp_Pnt2d uvOrig  = uv.Transformed( T.Inverted() );
    gp_Pnt   xyzOrig = bas.Value( uvOrig.X(), uvOrig.Y() );
    //
    return xyzOrig;
  }

  //! Computes intersection between a 2D ray and a line segment.
  //! \param[in]  rayOrigin ray origin point.
  //! \param[in]  rayDir    ray direction (must be normalized).
  //! \param[in]  segA      segment start point.
  //! \param[in]  segB      segment end point.
  //! \param[out] t         parameter along ray (intersection = rayOrigin + t*rayDir).
  //! \param[out] hitPoint  intersection point in 2D.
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

  //! Returns true if the given edge is concave between `face` and its
  //! neighbor across that edge, as cached on the AAG arc attribute.
  bool IsEdgeConcave(const int                  fid,
                     const TopoDS_Edge&         edge,
                     const Handle(asiAlgo_AAG)& aag)
  {
    const asiAlgo_Feature nids = aag->GetNeighborsThru(fid, edge);
    //
    if ( nids.Extent() != 1 )
      return false;

    const int nid = nids.GetMinimalMapped();

    Handle(asiAlgo_FeatureAttrAngle)
      attr = aag->ATTR_ARC<asiAlgo_FeatureAttrAngle>( asiAlgo_AAG::t_arc(fid, nid) );
    //
    if ( attr.IsNull() )
      return false;

    const asiAlgo_FeatureAngleType t = attr->GetAngleType();
    //
    return ( t == FeatureAngleType_Concave ||
             t == FeatureAngleType_SmoothConcave );
  }
}

//-----------------------------------------------------------------------------

asiAlgo_CheckMinWidth::asiAlgo_CheckMinWidth(const TopoDS_Shape&  shape,
                                             ActAPI_ProgressEntry progress,
                                             ActAPI_PlotterEntry  plotter)
: ActAPI_IAlgorithm ( progress, plotter ),
  m_shape           ( shape ),
  m_minWidth        ( std::nullopt ),
  m_minSurfWidth    ( std::nullopt ),
  m_numProbes       ( 0 ),
  m_numRays         ( 0 )
{}

//-----------------------------------------------------------------------------

asiAlgo_CheckMinWidth::asiAlgo_CheckMinWidth(const Handle(asiAlgo_AAG)& aag,
                                             ActAPI_ProgressEntry       progress,
                                             ActAPI_PlotterEntry        plotter)
: ActAPI_IAlgorithm ( progress, plotter ),
  m_aag             ( aag ),
  m_minWidth        ( std::nullopt ),
  m_minSurfWidth    ( std::nullopt ),
  m_numProbes       ( 0 ),
  m_numRays         ( 0 )
{
  if ( !m_aag.IsNull() )
    m_shape = m_aag->GetMasterShape();
}

//-----------------------------------------------------------------------------

bool asiAlgo_CheckMinWidth::operator()(const int fid)
{
  /* ====================
   *  Stage 1: Get ready.
   * ==================== */

  /* For diagnostic dumps */
  t_axField                         probeAxes;
  Handle(asiAlgo_BaseCloud<double>) probeHits;
  //
  if ( !m_plotter.Access().IsNull() )
  {
    probeAxes.Alloc(); // Probe axes.
    probeHits = new asiAlgo_BaseCloud<double>;
  }

  m_results.clear();
  m_minWidth     = std::nullopt;
  m_minSurfWidth = std::nullopt;
  m_numProbes    = 0;
  m_numRays      = 0;

  // Contract check for a shape.
  if ( m_shape.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Null shape.");
    return false;
  }

  // Contract check for AAG.
  if ( m_aag.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Null AAG.");
    return false;
  }

  // Get the target face.
  const TopoDS_Face& face = m_aag->GetFace(fid);
  //
  BRepAdaptor_Surface bas(face, false);

  // Ray length: UV diagonal is long enough to always reach the boundary.
  double umin, umax, vmin, vmax;
  asiAlgo_Utils::CacheFaceUVBounds(fid, m_aag, umin, umax, vmin, vmax);
  //
  if ( Abs(umax - umin) < DegenToler || Abs(vmax - vmin) < DegenToler )
    return false; // Skip degenerated faces.
  //
  const double rayLen = std::sqrt( (umax - umin)*(umax - umin) +
                                   (vmax - vmin)*(vmax - vmin) );

  /* ==============================================
   *  Stage 2: Discretize face and collect pcurves.
   * ============================================== */

  // Discretization parameters.
  const double uvGrain = (umax - umin + vmax - vmin) * 0.01;
  //
  discr::Params params;
  params.SetMinElemSize    (uvGrain);
  params.SetMaxElemSize    (uvGrain * 10);
  params.SetDeviationAngle (1.*M_PI/180.); // 1 degree.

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

  /* ===================================================
   *  Stage 4: Collect and transform analytical pcurves.
   * =================================================== */

  Bnd_Box2d domainBbox;

  const double curveDiscrStep = Min( Abs(umax - umin)*0.1, Abs(vmax - vmin)*0.1 );

  // Collect analytical pcurves from face edges and apply rotation.
  std::vector<t_pcu> pcurves;
  //
  for ( TopExp_Explorer eexp(face, TopAbs_EDGE); eexp.More(); eexp.Next() )
  {
    double f, l;
    const TopoDS_Edge&   E   = TopoDS::Edge( eexp.Current() );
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

    // Store curve in the collection of working pcurves.
    pcurves.push_back( {tc,
                        bbox2d,
                        pcuProbes,
                      ::IsEdgeConcave(fid, E, m_aag)} );

    // Enlarge the bbox of the rotated UV domain.
    domainBbox.Add(bbox2d);
  }

  if ( pcurves.empty() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "No pcurves on a face.");
    return false;
  }

  m_progress.SendLogMessage( LogInfo(Normal) << "Collected and transformed %1 pcurves."
                                             << (int)( pcurves.size() ) );

  // Boundary-outline diagnostic: bulk-draw all face pcurves in two
  // groups (concave red, convex green) once per face so that pcurves
  // filtered out of one pass by the parallel-direction test still
  // appear in the viewer. Done before the raycasting passes; the
  // bundles are not touched again afterwards.
  if ( !m_plotter.Access().IsNull() )
  {
    std::vector<Handle(Geom2d_Curve)> diagConcaveCurves;
    std::vector<Handle(Geom2d_Curve)> diagConvexCurves;
    //
    for ( const auto& pcu : pcurves )
      ( pcu.isConcave ? diagConcaveCurves : diagConvexCurves ).push_back(pcu.c2d);
    //
    if ( !diagConcaveCurves.empty() )
      m_plotter.REDRAW_CURVES2D("bndCurve_concave", diagConcaveCurves, Color_Red);
    //
    if ( !diagConvexCurves.empty() )
      m_plotter.REDRAW_CURVES2D("bndCurve_convex", diagConvexCurves, Color_Green);
  }

  /* ===========================================
   *  Stage 5: Find the direction of raycasting.
   * =========================================== */

  // Decide on the primary raycasting direction by the rotated UV
  // domain. The secondary direction is perpendicular to the
  // primary one. Both directions are tested because the aspect-based
  // guess can be wrong on faces whose narrowest passage is not
  // aligned with the long axis of the min-area rectangle.
  double uMin, vMin, uMax, vMax;
  domainBbox.Get(uMin, vMin, uMax, vMax);
  //
  const gp_Dir2d primaryDir = (uMax - uMin) > (vMax - vMin) ? gp::DY2d() : gp::DX2d();
  const gp_Dir2d secondaryDir( -primaryDir.Y(), primaryDir.X() ); // 90 deg rotation.

  /* ==========================================================
   *  Stage 6: Run two raycasting passes (primary + secondary).
   * ========================================================== */

  // Build the face classifier once per face: it is shared by both
  // raycasting passes (primary + secondary) and used per probe to
  // pick the ray direction that points into the face interior. The
  // discrete classifier reuses `dFace` (already discretized in
  // Stage 2) and partitions boundary segments into rows for fast
  // point-in-polygon lookups.
  asiAlgo::discr::Classifier2d classifier(dFace);

  // Small UV-space offset used to probe inside/outside on either side
  // of a probe point.
  const double stepSize = Min(Abs(uMax - uMin), Abs(vMax - vMin))*0.05;

  // Accumulators for 2D-curve diagnostics across both passes -- one
  // bulk REDRAW_CURVES2D each after both passes finish. Filled only
  // when diagnostics are on.
  std::vector<Handle(Geom2d_Curve)> rayCurves;
  std::vector<Handle(Geom2d_Curve)> pmcCurves;

  // Primary attempt (aspect-based guess).
  this->runRaycastingPass(primaryDir,
                          pcurves,
                          rayLen,
                          stepSize,
                          R,
                          bas,
                          classifier,
                          probeAxes.origins,
                          probeAxes.vectors,
                          rayCurves,
                          pmcCurves);

  // Secondary attempt (perpendicular). Always run it: the aspect-based
  // guess can underestimate the true neck width even when it finds a
  // valid intersection, so the perpendicular pass may yield a smaller
  // distance. `m_minWidth` accumulates the minimum across both passes.
  this->runRaycastingPass(secondaryDir,
                          pcurves,
                          rayLen,
                          stepSize,
                          R,
                          bas,
                          classifier,
                          probeAxes.origins,
                          probeAxes.vectors,
                          rayCurves,
                          pmcCurves);

  // Diagnostics.
  if ( !m_plotter.Access().IsNull() )
  {
    t_asciiString probeAxName("probeAxes "), probeHitName("probeHit ");
    probeAxName  += fid;
    probeHitName += fid;
    //
    m_plotter.REDRAW_POINTS  (probeAxName,  probeAxes.origins->GetCoordsArray(), Color_Yellow);
    m_plotter.REDRAW_VECTORS (probeAxName,  probeAxes.origins->GetCoordsArray(), probeAxes.vectors->GetCoordsArray(), Color_Yellow, false, false);
    m_plotter.REDRAW_POINTS  (probeHitName, probeHits->GetCoordsArray(),         Color_Red);

    // Bulk-render every cast ray segment in the Domain viewer.
    if ( !rayCurves.empty() )
      m_plotter.REDRAW_CURVES2D("rays", rayCurves, Color_Yellow);

    // Bulk-render the classifier test segments (origin -> probe) so
    // the calibration of `stepSize` is visually inspectable.
    if ( !pmcCurves.empty() )
      m_plotter.REDRAW_CURVES2D("pmcSteps", pmcCurves, Color_Violet);
  }


  return true;
}

//-----------------------------------------------------------------------------

std::optional<double> asiAlgo_CheckMinWidth::GetMinWidth() const
{
  return m_minWidth;
}

//-----------------------------------------------------------------------------

std::optional<double> asiAlgo_CheckMinWidth::GetMinSurfWidth() const
{
  return m_minSurfWidth;
}

//-----------------------------------------------------------------------------

size_t asiAlgo_CheckMinWidth::GetNumProbes() const
{
  return m_numProbes;
}

//-----------------------------------------------------------------------------

size_t asiAlgo_CheckMinWidth::GetNumRays() const
{
  return m_numRays;
}

//-----------------------------------------------------------------------------

const std::vector<asiAlgo_CheckMinWidth::t_result>&
  asiAlgo_CheckMinWidth::GetResults() const
{
  return m_results;
}

//-----------------------------------------------------------------------------

asiAlgo_CheckMinWidth::t_raycastHits
  asiAlgo_CheckMinWidth::raycast(const gp_Ax2d&            ax,
                                 const double              rayLen,
                                 const std::vector<t_pcu>& pcurves,
                                 const int                 skipIdx) const
{
  t_raycastHits hits;
  //
  if ( pcurves.empty() )
    return hits;

  // Helper: append `pt` to `bucket` only if not already present (within
  // PConfusion). Used to deduplicate coincident intersections that may
  // appear where pcurves join.
  auto addUnique = [](std::vector<gp_XY>& bucket, const gp_XY& pt) -> void
  {
    for ( const auto& p : bucket )
    {
      if ( (p - pt).Modulus() < Precision::PConfusion() )
        return;
    }
    bucket.push_back(pt);
  };

  // Iterate over the passed pcurves to find the tentative ones.
  // Concavity is NOT filtered here: both buckets are populated from
  // the same intersection sweep, the pcurve's `isConcave` flag is
  // used afterwards to route each intersection to the right bucket.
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

    if ( B.IsOut(ax) )
      continue;

    tentativePcurves.push_back(pcurves[pci]);
  }
  //
  if ( tentativePcurves.empty() )
    return hits;

  // Build a parametric line for the intersection test.
  Handle(Geom2d_Line)
    rayCurve = new Geom2d_Line( ax.Location(), ax.Direction() );

  // Find intersections, accumulating into two parallel buckets.
  std::vector<gp_XY> anyIpts;     // hits against any pcurve.
  std::vector<gp_XY> concaveIpts; // hits against concave pcurves only.
  //
  for ( const auto& pcu : tentativePcurves )
  {
    // Test for general position.
    gp_Lin2d pcuLin;
    //
    if ( asiAlgo_Utils::IsStraightPCurve(pcu.c2d, pcuLin, true) )
    {
      if ( pcuLin.Direction().IsParallel( rayCurve->Direction(), 1.*M_PI/180.) )
        continue;
    }

    Geom2dAPI_InterCurveCurve intCC(new Geom2d_TrimmedCurve(rayCurve, 0, rayLen),
                                    pcu.c2d);

    for ( int isol = 1; isol <= intCC.NbPoints(); ++isol )
    {
      const double paramOnRay = intCC.Intersector().Point(isol).ParamOnFirst();
      //
      if ( Abs(paramOnRay) < HitToler )
        continue; // Filter out false-positives at source points.

      const gp_XY nextIpt = intCC.Point(isol).Coord();

      addUnique(anyIpts, nextIpt);
      //
      if ( pcu.isConcave )
        addUnique(concaveIpts, nextIpt);
    }
  }

  // Apply the odd-parity rule independently to each bucket. The ray
  // is one-sided and (per the caller's contract) points into the
  // face interior, so a single crossing of the opposite boundary is
  // the typical valid case.
  if ( !anyIpts.empty() && (anyIpts.size() % 2) )
    hits.anyHit = anyIpts[0];
  //
  if ( !concaveIpts.empty() && (concaveIpts.size() % 2) )
    hits.concaveHit = concaveIpts[0];

  return hits;
}

//-----------------------------------------------------------------------------

void asiAlgo_CheckMinWidth::runRaycastingPass(const gp_Dir2d&                          rayDir,
                                              const std::vector<t_pcu>&                pcurves,
                                              const double                             rayLen,
                                              const double                             stepSize,
                                              const gp_Trsf2d&                         R,
                                              const BRepAdaptor_Surface&               bas,
                                              const asiAlgo::discr::Classifier2d&      classifier,
                                              const Handle(asiAlgo_BaseCloud<double>)& probeOrigins,
                                              const Handle(asiAlgo_BaseCloud<double>)& probeVectors,
                                              std::vector<Handle(Geom2d_Curve)>&       rayCurves,
                                              std::vector<Handle(Geom2d_Curve)>&       pmcCurves)
{
  // The classifier expects original (un-rotated) UV coordinates; cache
  // the inverse rotation so we can map probe + step back from the
  // rotated frame used by `pcurves` and `rayDir`.
  const gp_Trsf2d Rinv = R.Inverted();

  // Build the active pcurve set: keep all (concave and non-concave)
  // pcurves except those parallel to the ray direction (they never
  // intersect any perpendicular ray). Probes from non-concave pcurves
  // contribute to `m_minSurfWidth` only; probes from concave pcurves
  // contribute to both `m_minWidth` and `m_minSurfWidth`.
  //
  // NOTE: the boundary-outline diagnostic is drawn once at the
  //       operator() level against the full pcurve set; we do NOT
  //       emit per-pass REDRAW_CURVES2D calls here (a per-pass call
  //       would be overwritten by the next pass's call against a
  //       potentially smaller set, making pcurves filtered by the
  //       second pass's parallel-direction test disappear).
  std::vector<t_pcu> activePcurves;
  //
  for ( const auto& pcu : pcurves )
  {
    gp_Lin2d pcuLin;
    //
    if ( asiAlgo_Utils::IsStraightPCurve(pcu.c2d, pcuLin, true) )
    {
      if ( pcuLin.Direction().IsParallel(rayDir, 1.*M_PI/180.) )
        continue;
    }

    activePcurves.push_back(pcu);

    // Diagnostics: probe origins still accumulate per-pass — they
    // legitimately differ between primary and secondary directions,
    // since each pass only probes the pcurves that survived the
    // parallel-direction filter.
    if ( !m_plotter.Access().IsNull() )
    {
      for ( const auto& uv : pcu.probes )
      {
        gp_Pnt xyzOrig = ::p3d(uv, R, bas);
        //
        probeOrigins->AddElement(xyzOrig);
      }
    }
  }

  // Loop over pcurves.
  for ( size_t pcuIdx = 0; pcuIdx < activePcurves.size(); ++pcuIdx )
  {
    const t_pcu& pcu            = activePcurves[pcuIdx];
    const bool   probeIsConcave = pcu.isConcave;

    // Loop over probe points.
    for ( const auto& probe : pcu.probes )
    {
      ++m_numProbes;

      // Determine which of `+rayDir` / `-rayDir` points into the face
      // interior at this probe. The classifier needs original
      // (un-rotated) UV coordinates, so map a small ±step back via
      // `Rinv` before classifying. Skip the probe entirely when
      // neither side is inside (degenerate / tangent at a sharp
      // corner).
      const gp_XY    stepXY  = rayDir.XY() * stepSize;
      const gp_Pnt2d origFwd = gp_Pnt2d(probe.XY() + stepXY).Transformed(Rinv);
      const gp_Pnt2d origRev = gp_Pnt2d(probe.XY() - stepXY).Transformed(Rinv);

      // PMC-step diagnostic (Domain viewer): one short 2D segment per
      // candidate test point, going from the test "origin" (probe ±
      // step in the rotated UV frame) to the probe. Drawn for every
      // probe, regardless of which side the classifier accepts (or
      // whether either side is accepted), so the visualization shows
      // exactly which points the classifier was queried about.
      if ( !m_plotter.Access().IsNull() )
      {
        // Forward test point (probe + stepXY) -> probe.
        Handle(Geom2d_Line)
          fwdLine = new Geom2d_Line( gp_Pnt2d(probe.XY() + stepXY), rayDir.Reversed() );
        pmcCurves.push_back( new Geom2d_TrimmedCurve(fwdLine, 0., stepSize) );

        // Reverse test point (probe - stepXY) -> probe.
        Handle(Geom2d_Line)
          revLine = new Geom2d_Line( gp_Pnt2d(probe.XY() - stepXY), rayDir );
        pmcCurves.push_back( new Geom2d_TrimmedCurve(revLine, 0., stepSize) );
      }

      gp_Dir2d effectiveDir;
      //
      if ( classifier.Locate(origFwd) == asiAlgo::discr::Location_IN )
      {
        effectiveDir = rayDir;
      }
      else if ( classifier.Locate(origRev) == asiAlgo::discr::Location_IN )
      {
        effectiveDir = rayDir.Reversed();
      }
      else
      {
        // Probe sits on a degenerate boundary location. Push a
        // zero diagnostic vector to keep `probeVectors` in lockstep
        // with `probeOrigins` (which was populated up-front for
        // every probe), then skip this probe.
        if ( !m_plotter.Access().IsNull() )
          probeVectors->AddElement( gp_XYZ(0., 0., 0.) );

        continue;
      }

      ++m_numRays;

      gp_Ax2d ax(probe, effectiveDir);

      // One ray cast yields both candidates: closest concave-edge hit
      // (for `m_minWidth`) and closest any-edge hit (for `m_minSurfWidth`).
      const t_raycastHits hits = this->raycast(ax,
                                               rayLen,
                                               activePcurves,
                                               (int)pcuIdx);

      // Diagnostics: prefer the broader hit for the per-probe ray
      // visualization; fall back to the concave hit; else zero.
      if ( !m_plotter.Access().IsNull() )
      {
        gp_XYZ                  xyzVec(0., 0., 0.);
        std::optional<gp_Pnt2d> rayEndUV;
        //
        if ( hits.anyHit.has_value() )
        {
          xyzVec   = ::p3d(*hits.anyHit, R, bas).XYZ() - ::p3d(probe, R, bas).XYZ();
          rayEndUV = *hits.anyHit;
        }
        else if ( hits.concaveHit.has_value() )
        {
          xyzVec   = ::p3d(*hits.concaveHit, R, bas).XYZ() - ::p3d(probe, R, bas).XYZ();
          rayEndUV = *hits.concaveHit;
        }

        probeVectors->AddElement(xyzVec);

        // 2D ray segment in the (rotated) UV frame, accumulated for a
        // single bulk REDRAW_CURVES2D call after both passes.
        if ( rayEndUV.has_value() )
        {
          const gp_Vec2d  segVec(probe, *rayEndUV);
          const double    segLen = segVec.Magnitude();
          //
          if ( segLen > Precision::PConfusion() )
          {
            Handle(Geom2d_Line)
              line = new Geom2d_Line( probe, gp_Dir2d( segVec.XY() ) );
            //
            rayCurves.push_back( new Geom2d_TrimmedCurve(line, 0., segLen) );
          }
        }
      }

      // --- minSurfWidth contribution ---
      // Update from any probe (no concavity restriction on the probe
      // side) using the any-pcurve hit, gated by the ride-along check
      // against ALL linear pcurves.
      if ( hits.anyHit.has_value() &&
           this->isSolutionValid(probe, *hits.anyHit, pcurves, /*concaveOnly=*/false) )
      {
        const double d = probe.Distance(*hits.anyHit);
        //
        if ( !m_minSurfWidth.has_value() || d < *m_minSurfWidth )
        {
          m_minSurfWidth = d;

          if ( !m_plotter.Access().IsNull() )
          {
            gp_XYZ xyzVec = ::p3d(*hits.anyHit, R, bas).XYZ() - ::p3d(probe, R, bas).XYZ();

            m_plotter.REDRAW_POINT     ("solProbeSurf", ::p3d(probe,        R, bas), Color_Blue);
            m_plotter.REDRAW_POINT     ("solHitSurf",   ::p3d(*hits.anyHit, R, bas), Color_Blue);
            m_plotter.REDRAW_VECTOR_AT ("solVSurf",     ::p3d(probe,        R, bas), xyzVec, Color_Blue, 6.0);
          }
        }
      }

      // --- minWidth contribution ---
      // Only probes on concave pcurves contribute, and only the
      // concave-bucket hit is consumed; ride-along check is restricted
      // to concave linear pcurves.
      if ( !probeIsConcave )
        continue;

      if ( !hits.concaveHit.has_value() )
        continue;

      if ( !this->isSolutionValid(probe, *hits.concaveHit, pcurves, /*concaveOnly=*/true) )
        continue;

      const double d = probe.Distance(*hits.concaveHit);
      //
      if ( !m_minWidth.has_value() || d < *m_minWidth )
      {
        m_minWidth = d;

        if ( !m_plotter.Access().IsNull() )
        {
          gp_XYZ xyzVec = ::p3d(*hits.concaveHit, R, bas).XYZ() - ::p3d(probe, R, bas).XYZ();

          m_plotter.REDRAW_POINT     ("solProbe", ::p3d(probe,            R, bas), Color_Green);
          m_plotter.REDRAW_POINT     ("solHit",   ::p3d(*hits.concaveHit, R, bas), Color_Red);
          m_plotter.REDRAW_VECTOR_AT ("solV",     ::p3d(probe,            R, bas), xyzVec, Color_Red, 6.0);
        }
      }
    }
  }
}

//-----------------------------------------------------------------------------

bool asiAlgo_CheckMinWidth::isSolutionValid(const gp_Pnt2d&           probeUV,
                                            const gp_Pnt2d&           hitUV,
                                            const std::vector<t_pcu>& pcurves,
                                            const bool                concaveOnly) const
{
  const gp_Vec2d segVec(probeUV, hitUV);
  //
  if ( segVec.Magnitude() < Precision::PConfusion() )
    return true; // Degenerate segment — leave the caller to handle.

  const gp_Dir2d segDir(segVec);
  const gp_Pnt2d midUV( 0.5*(probeUV.X() + hitUV.X()),
                        0.5*(probeUV.Y() + hitUV.Y()) );

  for ( const auto& pcu : pcurves )
  {
    if ( concaveOnly && !pcu.isConcave )
      continue;

    // Only linear pcurves are subject to this check.
    gp_Lin2d pcuLin;
    //
    if ( !asiAlgo_Utils::IsStraightPCurve(pcu.c2d, pcuLin, true) )
      continue;

    // The check applies only when the candidate segment is parallel
    // to the pcurve.
    if ( !pcuLin.Direction().IsParallel(segDir, 1.*M_PI/180.) )
      continue;

    // Midpoint must be off the (extended) line; if it is on the line
    // and within the pcurve's UV extent, the candidate segment rides
    // along the pcurve and is therefore a false positive.
    if ( pcuLin.Distance(midUV) >= HitToler )
      continue;

    Bnd_Box2d ext = pcu.bbox2d;
    ext.Enlarge(HitToler);
    //
    if ( !ext.IsOut(midUV) )
      return false;
  }

  return true;
}
