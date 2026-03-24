//-----------------------------------------------------------------------------
// Created on: 02 April 2020
//-----------------------------------------------------------------------------
// Copyright (c) 2020-present, Sergey Slyadnev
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
#include <asiAlgo_CheckThickness.h>

// asiAlgo includes
#include <asiAlgo_BaseCloud.h>
#include <asiAlgo_BVHIterator.h>
#include <asiAlgo_HitFacet.h>
#include <asiAlgo_MeshField.h>
#include <asiAlgo_MeshMerge.h>
#include <asiAlgo_RTCD.h>

// OpenCascade includes
#include <ElSLib.hxx>
#include <gp_Lin.hxx>
#include <gp_Lin2d.hxx>
#include <Precision.hxx>

#if defined USE_MOBIUS
  #include <mobius/cascade.h>
  using namespace mobius;
#endif

// Standard includes
#include <optional>

#undef DRAW_DEBUG
#if defined DRAW_DEBUG
  #pragma message("===== warning: DRAW_DEBUG is enabled")
#endif

//-----------------------------------------------------------------------------

asiAlgo_CheckThickness::asiAlgo_CheckThickness(const TopoDS_Shape&  shape,
                                               ActAPI_ProgressEntry progress,
                                               ActAPI_PlotterEntry  plotter)
: ActAPI_IAlgorithm ( progress, plotter ),
  m_bIsCustomDir    ( false ),
#if defined USE_MOBIUS
  m_customDir       ( 0, 0, 1 ),
#endif
  m_minDiameter     ( 0. ),
  m_maxDiameter     ( DBL_MAX ),
  m_fMinThick       ( 0. ),
  m_fMaxThick       ( 0. )
{
#if defined USE_MOBIUS
  // Merge facets.
  asiAlgo_MeshMerge meshMerge(shape, asiAlgo_MeshMerge::Mode_MobiusMesh, false);
  //
  m_resField.triangulation = meshMerge.GetMobiusMesh();

  // Build BVH.
  m_bvh = new asiAlgo_BVHFacets(m_resField.triangulation);
#else
  (void) shape;
#endif
}

//-----------------------------------------------------------------------------

#if defined USE_MOBIUS

asiAlgo_CheckThickness::asiAlgo_CheckThickness(const t_ptr<t_mesh>& tris,
                                               ActAPI_ProgressEntry progress,
                                               ActAPI_PlotterEntry  plotter)
: ActAPI_IAlgorithm ( progress, plotter ),
  m_bIsCustomDir    ( false ),
  m_minDiameter     ( 0. ),
  m_maxDiameter     ( DBL_MAX ),
  m_fMinThick       ( 0. ),
  m_fMaxThick       ( 0. )
{
  m_resField.triangulation = tris;

  // Build BVH.
  m_bvh = new asiAlgo_BVHFacets(m_resField.triangulation,
                                BVHBuilder_Binned,
                                false);
}

#endif

//-----------------------------------------------------------------------------

bool asiAlgo_CheckThickness::Perform_RayMethod()
{
#if defined USE_MOBIUS
  if ( m_resField.triangulation.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Null triangulation.");
    return false;
  }

#if defined DRAW_DEBUG
  Handle(asiAlgo_BaseCloud<double>)
    sourcePts = new asiAlgo_BaseCloud<double>; // source points.
  Handle(asiAlgo_BaseCloud<double>)
    sourceVectors = new asiAlgo_BaseCloud<double>; // source vectors.
#endif

  asiAlgo_HitFacet HitFacet(m_bvh/*, m_progress, m_plotter*/);

  // Prepare scalar field.
  Handle(asiAlgo_MeshScalarField) field = new asiAlgo_MeshScalarField;
  m_resField.fields.push_back(field);

  // Cast a ray from each facet.
  double minScalar = DBL_MAX, maxScalar = -DBL_MAX;
  //
  for ( t_mesh::TriangleIterator tit(m_resField.triangulation); tit.More(); tit.Next() )
  {
    const poly_TriangleHandle th = tit.Current();

    poly_Triangle<> t;
    if ( !m_resField.triangulation->GetTriangle(th, t) || t.IsDeleted() )
      continue;

    // Skip faces lying out of a subdomain, if any.
    const int fid = t.GetFaceRef();
    //
    if ( this->HasSubdomain() && !this->IsInSubdomain(fid) )
      continue;

    // Get nodes.
    poly_VertexHandle vh[3];
    t.GetVertices(vh[0], vh[1], vh[2]);
    //
    t_xyz P[3];
    //
    for ( int k = 0; k < 3; ++k )
      m_resField.triangulation->GetVertex(vh[k], P[k]);

    // Sample points.
    t_xyz C[1];
    //
    C[0] = 1./3.*P[0] + 1./3.*P[1] + 1./3.*P[2];
    /*C[1] = 1./2.*P[0] + 1./4.*P[1] + 1./4.*P[2];
    C[2] = 1./4.*P[0] + 1./2.*P[1] + 1./4.*P[2];
    C[3] = 1./4.*P[0] + 1./4.*P[1] + 1./2.*P[2];*/

    /* Initialize norm. */

    t_xyz V1 = P[1] - P[0];
    //
    if ( V1.SquaredModulus() < 1e-8 )
      continue; // Skip invalid facet.
    //
    V1.Normalize();

    t_xyz V2 = P[2] - P[0];
    //
    if ( V2.SquaredModulus() < 1e-8 )
      continue; // Skip invalid facet.
    //
    V2.Normalize();

    // Compute norm.
    t_xyz N = V1 ^ V2;
    //
    if ( N.SquaredModulus() < 1e-8 )
      continue; // Skip invalid facet
    //
    N.Normalize();

    // Direction to analyze thickness.
    bool  isDirDefined = true;
    t_xyz dir;
    t_xyz localDir = N.Reversed();
    //
    if ( !m_bIsCustomDir )
    {
      dir = localDir;
    }
    else
    {
      if ( Abs( m_customDir.Dot(localDir) ) > 0.001 ) // Check for general position.
        dir = m_customDir;
      else
        isDirDefined = false;
    }

    if ( !isDirDefined )
      continue;

    /* Shoot a ray to find intersection. */

    // Exclude the originating face from the intersection test.
    HitFacet.SetFaceToSkip(th.iIdx);

    // Thickness scalar.
    std::optional<double> triThickness;

    for ( int jj = 0; jj < 1/*4*/; ++jj )
    {
      gp_Lin ray    ( cascade::GetOpenCascadePnt(C[jj]), cascade::GetOpenCascadeVec( dir ) );
      gp_Lin rayInv ( cascade::GetOpenCascadePnt(C[jj]), cascade::GetOpenCascadeVec( dir.Reversed() ) );

#if defined DRAW_DEBUG
      sourcePts     -> AddElement( ray.Location() );
      sourceVectors -> AddElement( ray.Direction().XYZ() );
#endif

      // Do the intersection test. For the custom directions, the
      // test is done twice: in the forward and the reversed directions.
      gp_XYZ hit1, hit2, hit;
      int facetIdx1, facetIdx2, facetIdx = -1;
      //
      bool isHit1 = HitFacet(ray, facetIdx1, hit1);
      bool isHit2 = false;
      //
      if ( m_bIsCustomDir )
      {
        isHit2 = HitFacet(rayInv, facetIdx2, hit2);

        /*if ( tidx == 51121 )
        {
          m_plotter.REDRAW_POINT("C", C, Color_Blue);
          m_plotter.REDRAW_POINT("hit1", hit1, Color_Red);
          m_plotter.REDRAW_POINT("hit2", hit2, Color_Red);
          m_plotter.REDRAW_VECTOR_AT("dir1", C, dir, Color_Blue);
          m_plotter.REDRAW_VECTOR_AT("dir2", C, dir.Reversed(), Color_Blue);

          return false;
        }*/

        if ( !isHit1 && !isHit2 )
        {
          m_progress.SendLogMessage(LogWarn(Normal) << "Cannot find the intersected facet.");
        }
        else if ( isHit1 && !isHit2 )
        {
          hit      = hit1;
          facetIdx = facetIdx1;
        }
        else if ( !isHit1 && isHit2 )
        {
          hit      = hit2;
          facetIdx = facetIdx2;
        }
        else
        {
          // Choose the closest one.
          const double d1 = cascade::GetOpenCascadePnt(C[jj]).Distance(hit1);
          const double d2 = cascade::GetOpenCascadePnt(C[jj]).Distance(hit2);
          //
          hit      = ( (d1 < d2) ? hit1      : hit2 );
          facetIdx = ( (d1 < d2) ? facetIdx1 : facetIdx2 );
        }
      }
      else
      {
        if ( !isHit1 )
        {
          m_progress.SendLogMessage(LogWarn(Normal) << "Cannot find the intersected facet.");
        }
        else
        {
          hit      = hit1;
          facetIdx = facetIdx1;
        }
      }

      // Now thickness is simply a distance.
      if ( facetIdx != -1 )
      {
        const double thickness = cascade::GetOpenCascadePnt(C[jj]).Distance(hit);

        if ( !triThickness.has_value() )
          triThickness = thickness;
        else
          triThickness = Max(*triThickness, thickness);
      }

      /*if ( !m_bIsCustomDir && (tidx == 51121) )
      {
        m_plotter.REDRAW_POINT("C", C, Color_Blue);
        m_plotter.REDRAW_POINT("hit", hit, Color_Red);
        m_plotter.REDRAW_VECTOR_AT("N", C, N.Reversed(), Color_Blue);

        return false;
      }*/
    }

    // Store scalars in the field.
    if ( triThickness.has_value() )
    {
      double *pThick = field->data.ChangeSeek(th.iIdx);
      //
      if ( pThick == nullptr )
        field->data.Bind(th.iIdx, *triThickness);
      else if ( *triThickness > *pThick)
        *pThick = *triThickness;

      // Update the extreme values.
      if ( *triThickness < minScalar )
      {
        minScalar = *triThickness;
      }
      if ( *triThickness > maxScalar )
      {
        maxScalar = *triThickness;
      }
    }
  }

  // Set extreme thickness values.
  m_fMinThick = minScalar;
  m_fMaxThick = maxScalar;

#if defined DRAW_DEBUG
  m_plotter.DRAW_POINTS(sourcePts->GetCoordsArray(), Color_Yellow, "sourcePts");
  m_plotter.DRAW_VECTORS(sourcePts->GetCoordsArray(), sourceVectors->GetCoordsArray(), Color_Blue, "sourceRays");
#endif

  return true;
#else
  m_progress.SendLogMessage(LogErr(Normal) << "Mobius is not available.");
  return false;
#endif
}

//-----------------------------------------------------------------------------

bool asiAlgo_CheckThickness::Perform_SphereMethod()
{
#if defined USE_MOBIUS
  m_progress.SetMessageKey("Sphere-based thickness");

  if ( m_resField.triangulation.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Null triangulation.");
    m_progress.SetProgressStatus(ActAPI_ProgressStatus::Progress_Failed);
    return false;
  }

  if ( m_bvh.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "BVH is not properly initialized.");
    m_progress.SetProgressStatus(ActAPI_ProgressStatus::Progress_Failed);
    return false;
  }

  const double NormShiftCoeff = 0.05;

  asiAlgo_HitFacet HitFacet(m_bvh);

  // Prepare scalar field.
  Handle(asiAlgo_MeshScalarField) field = new asiAlgo_MeshScalarField;
  m_resField.fields.push_back(field);

  double minScalar = DBL_MAX;
  double maxScalar = -DBL_MAX;

#ifdef DRAW_DEBUG
  std::vector<gp_XYZ> hits;
#endif

  const int numTriangles = m_resField.triangulation->GetNumTriangles();

  m_progress.SendLogMessage(LogInfo(Normal) << "Number of triangles: %1." << numTriangles);
  m_progress.Init(numTriangles);

  for ( t_mesh::TriangleIterator tit(m_resField.triangulation); tit.More(); tit.Next() )
  {
    poly_TriangleHandle th = tit.Current();

    m_progress.StepProgress(1);

    poly_Triangle<> t;
    if ( !m_resField.triangulation->GetTriangle(th, t) || t.IsDeleted() )
      continue;

    // Check for cancellation.
    if ( m_progress.IsCancelling() )
    {
      m_progress.SetProgressStatus(ActAPI_ProgressStatus::Progress_Canceled);
      return false;
    }

    // Skip faces lying out of a subdomain, if any.
    const int fid = t.GetFaceRef();
    //
    if ( this->HasSubdomain() && !this->IsInSubdomain(fid) )
      continue;

    // Get triangle vertices.
    poly_VertexHandle vh[3];
    t.GetVertices(vh[0], vh[1], vh[2]);
    //
    t_xyz P[3];
    //
    for ( int k = 0; k < 3; ++k )
      m_resField.triangulation->GetVertex(vh[k], P[k]);

    // Compute centroid.
    const t_xyz C = 1./3.*P[0] + 1./3.*P[1] + 1./3.*P[2];

    // Compute normal.
    t_xyz V1 = P[1] - P[0];
    //
    if ( V1.SquaredModulus() < 1e-8 )
      continue;
    //
    V1.Normalize();

    t_xyz V2 = P[2] - P[0];
    //
    if ( V2.SquaredModulus() < 1e-8 )
      continue;
    //
    V2.Normalize();

    t_xyz N = V1 ^ V2;
    //
    if ( N.SquaredModulus() < 1e-8 )
      continue;
    //
    N.Normalize();

    // Reverse normal to look inward.
    N.Reverse();

    // Move the probe point slightly inward.
    t_xyz Pm = C + N * NormShiftCoeff;

    const gp_Dir gpDir = cascade::GetOpenCascadeVec(N);
    const gp_Pnt gpPm  = cascade::GetOpenCascadePnt(Pm);

    // Cast a ray inward from the centroid to find the initial sphere diameter.
    double startDiameter = m_maxDiameter;

    HitFacet.SetFaceToSkip(th.iIdx);
    //
    gp_Lin ray(gpPm, gpDir);
    int    hitFacetIdx = -1;
    gp_XYZ hitPoint;
    //
    if ( HitFacet(ray, hitFacetIdx, hitPoint) )
    {
      const double dist = cascade::GetOpenCascadePnt(C).Distance(hitPoint);
      //
      if ( startDiameter - dist > 0.1 )
        startDiameter = dist;

#ifdef DRAW_DEBUG
      m_plotter.DRAW_VECTOR_AT(ray.Location(), ray.Direction().XYZ(), Color_Green);
      m_plotter.DRAW_TRIANGLE(cascade::GetOpenCascadePnt(P[0]),
                              cascade::GetOpenCascadePnt(P[1]),
                              cascade::GetOpenCascadePnt(P[2]),
                              Color_Blue);
      hits.push_back(hitPoint);
#endif
    }

    // Initialize the sphere centered on the ray at startDiameter/2.
    const t_xyz  sc = C + N * (startDiameter / 2.);
    RTCD::Sphere S;
    S.c = RTCD::Point(sc.X(), sc.Y(), sc.Z());
    S.r = startDiameter / 2.;

    // Iteratively shrink the sphere.
    const gp_Pnt gpC = cascade::GetOpenCascadePnt(C);
    const gp_Lin axisL(gpC, gpDir);

    const int MaxShrinkIters    = 200;
    int       shrinkIter        = 0;
    bool      newSphereDetected = false;
    //
    const opencascade::handle<BVH_Tree<double, 3>>& bvh = m_bvh->BVH();
    //
    do
    {
      newSphereDetected = false;

      // Find the smallest sphere by checking all BVH facets that
      // intersect the current sphere.
      RTCD::Sphere bestCandidate = S;

      for ( asiAlgo_BVHIterator it(bvh); it.More(); it.Next() )
      {
        const BVH_Vec4i& node = it.Current();

        // For internal nodes, prune subtrees whose AABBs
        // do not intersect the current sphere.
        if ( !it.IsLeaf() )
        {
          const int ni = it.CurrentIndex();

          const BVH_Vec3d& bmin = bvh->MinPoint(ni);
          const BVH_Vec3d& bmax = bvh->MaxPoint(ni);

          RTCD::AABB nodeBox;
          nodeBox.Add( RTCD::Point(bmin.x(), bmin.y(), bmin.z()) );
          nodeBox.Add( RTCD::Point(bmax.x(), bmax.y(), bmax.z()) );

          if ( !RTCD::TestSphereAABB(S, nodeBox) )
          {
            it.BlockLeft();
            it.BlockRight();
          }
          continue;
        }

        // Loop over the tentative facets in this leaf.
        for ( int fidx = node.y(); fidx <= node.z(); ++fidx )
        {
          if ( fidx == th.iIdx )
            continue; // Skip the originating facet.

          const asiAlgo_BVHFacets::t_facet& facet = m_bvh->GetFacet(fidx);

          const RTCD::Point v0(facet.P0.x(), facet.P0.y(), facet.P0.z());
          const RTCD::Point v1(facet.P1.x(), facet.P1.y(), facet.P1.z());
          const RTCD::Point v2(facet.P2.x(), facet.P2.y(), facet.P2.z());

          // Detect closest point to center of sphere on this triangle.
          const RTCD::Point q = RTCD::ClosestPtPointTriangle(S.c, v0, v1, v2);

          // Quick rejection: if the closest point is outside the sphere,
          // this facet cannot shrink it.
          {
            const RTCD::Vector dv = q - S.c;
            if ( RTCD::Dot(dv, dv) > S.r * S.r )
              continue;
          }

#ifdef DRAW_DEBUG
          // m_plotter.DRAW_TRIANGLE(gp_Pnt(v0.x, v0.y, v0.z),
          //                         gp_Pnt(v1.x, v1.y, v1.z),
          //                         gp_Pnt(v2.x, v2.y, v2.z),
          //                         Color_Green, "touchTri");
          // m_plotter.DRAW_POINT(gp_Pnt(q.x, q.y, q.z), Color_Red, "touchTriPoint");
#endif

          // Compute a sphere passing through the closest point and the
          // origin, with its center constrained to the axis line.
          // Solved as a 2D circle problem projected onto a plane.
          const gp_Pnt pOnSphere1(q.x, q.y, q.z);
          const gp_Pnt pOnSphere2 = axisL.Location();

          const gp_XYZ uDir = pOnSphere1.XYZ() - pOnSphere2.XYZ();
          //
          if ( uDir.SquareModulus() < Precision::SquareConfusion() )
            continue; // Closest point coincides with origin.

          // Construct a projection plane.
          const gp_Pnt probe = axisL.Location().XYZ()
                             + gp_Vec(axisL.Direction()).Normalized().XYZ() * 20.;

          const gp_Dir uAxis(uDir);

          const double probe_param = (probe.XYZ() - pOnSphere2.XYZ()).Dot(uAxis.XYZ());
          const gp_XYZ pp          = pOnSphere2.XYZ() + probe_param * uAxis.XYZ();

          const gp_XYZ vDir = probe.XYZ() - pp;
          //
          if ( vDir.SquareModulus() < Precision::SquareConfusion() )
            continue; // Axis is parallel to (pOnSphere1 - pOnSphere2).

          const gp_Dir vAxis(vDir);

          const gp_XYZ zDir = uAxis.XYZ() ^ vAxis.XYZ();
          //
          if ( zDir.SquareModulus() < Precision::SquareConfusion() )
            continue; // uAxis and vAxis are parallel.

          const gp_Dir zAxis(zDir);

          const gp_Pln plane(gp_Ax3(pOnSphere2, zAxis, uAxis));

          // Project the given points onto the plane.
          double u = 0., v = 0.;

          ElSLib::Parameters(plane, pOnSphere1, u, v);
          const gp_Pnt2d pc1(u, v);

          ElSLib::Parameters(plane, pOnSphere2, u, v);
          const gp_Pnt2d pc2(u, v);

#ifdef DRAW_DEBUG
          // m_plotter.DRAW_VECTOR_AT(axisL.Location(), axisL.Direction().XYZ(), Color_Red, "direction");
          // m_plotter.DRAW_POINT(probe, Color_Blue, "probe");
          // m_plotter.DRAW_POINT(pOnSphere1, Color_Blue, "pOnSphere1");
          // m_plotter.DRAW_POINT(pOnSphere2, Color_Blue, "pOnSphere2");
          // m_plotter.DRAW_SURFACE(new Geom_Plane(plane), Color_White, "projPlane");
#endif

          // Project the axis onto the plane.
          ElSLib::Parameters(plane, axisL.Location(), u, v);
          const gp_Pnt2d origin(u, v);

          ElSLib::Parameters(plane, probe, u, v);
          const gp_Pnt2d probe2d(u, v);

          const gp_XY axis2dDir = probe2d.XY() - origin.XY();
          //
          if ( axis2dDir.SquareModulus() < Precision::SquareConfusion() )
            continue;

          const gp_Lin2d axis2d(origin, gp_Dir2d(axis2dDir));

          double a = 0., b = 0., d = 0.;
          axis2d.Coefficients(a, b, d);

          if ( Abs(a) < Precision::Confusion() )
            continue; // Degenerate case.

          // Solve for the circle center.
          const double denom = 2 * (pc2.X() - pc1.X()) * b / a
                             + 2 * (pc1.Y() - pc2.Y());
          //
          if ( Abs(denom) < Precision::Confusion() )
            continue; // Degenerate case.

          // now we have 2 points on the circle and line passing through the center of this circle
          // find out a center of circle using the following equations:
          // X^2 + Y^2 + 2*Xc*X + 2YcY + c = 0 - equation of a circle
          // aXc + bXc + c = 0                 - equation of a line,
          // where coordinates with "c" notation stand for the circle center
          // https://www.emathzone.com/tutorials/geometry/equation-of-circle-through-two-points-and-line-passes-through-its-center.html

          const double yc = ((pc1.X() * pc1.X() - pc2.X() * pc2.X()) +
                             (pc1.Y() * pc1.Y() - pc2.Y() * pc2.Y()) -
                             2 * (pc2.X() - pc1.X()) * d / a) / denom;
          const double xc = (-b * yc + d) / a;

          const gp_Pnt center = ElSLib::Value(xc, yc, plane);

#ifdef DRAW_DEBUG
          // gp_Ax2 circleOri(center, plane.Axis().Direction());
          // gp_Circ circ2d(circleOri, center.Distance(pOnSphere2));
          // Handle(Geom_Circle) circl = new Geom_Circle(circ2d);
          // m_plotter.DRAW_CURVE(circl, Color_Maroon, true);
#endif

          // Check that the center is on the correct side of the origin.
          const gp_Vec vec1(axisL.Location(), probe);
          const gp_Vec vec2(axisL.Location(), center);
          //
          if ( vec1.Dot(vec2) < 0. )
            continue;

          const double radius = center.Distance(axisL.Location());
          //
          if ( radius < bestCandidate.r )
          {
            bestCandidate.c = RTCD::Point(center.X(), center.Y(), center.Z());
            bestCandidate.r = radius;

#ifdef DRAW_DEBUG
            // BRepPrimAPI_MakeSphere ms(radius);
            // TopoDS_Shape solid = ms.Shape();
            // gp_Trsf moveT;
            // moveT.SetTranslation(gp_Pnt(0., 0., 0.), center);
            // BRepBuilderAPI_Transform transformer(moveT);
            // transformer.Perform(solid);
            // m_plotter.DRAW_SHAPE(transformer.Shape(), "candidateSphere");
#endif
          }
        }
      }

      // Check if a smaller sphere was found.
      if ( bestCandidate.r < S.r )
      {
        S = bestCandidate;
        newSphereDetected = true;

        // Stop shrinking if the minimal diameter is achieved.
        if ( S.r * 2 <= m_minDiameter )
          newSphereDetected = false;
      }
    }
    while ( newSphereDetected && ++shrinkIter < MaxShrinkIters );

#ifdef DRAW_DEBUG
    // BRepPrimAPI_MakeSphere ms(S.r);
    // TopoDS_Shape solid = ms.Shape();
    // gp_Trsf moveT;
    // moveT.SetTranslation(gp_Pnt(0., 0., 0.), gp_Pnt(S.c.x, S.c.y, S.c.z));
    // BRepBuilderAPI_Transform transformer(moveT);
    // transformer.Perform(solid);
    // m_plotter.DRAW_SHAPE(transformer.Shape(), "outSphere");
#endif

    // Store scalar (sphere diameter = local thickness).
    const double fScalar = S.r * 2;
    //
    field->data.Bind(th.iIdx, fScalar);

    // Update the extreme values.
    if ( fScalar < minScalar )
      minScalar = fScalar;
    //
    if ( fScalar > maxScalar )
      maxScalar = fScalar;
  }

#ifdef DRAW_DEBUG
  m_plotter.DRAW_POINTS(hits, Color_Red, "hits");
#endif

  // Set extreme thickness values.
  m_fMinThick = minScalar;
  m_fMaxThick = maxScalar;

  m_progress.SetProgressStatus(ActAPI_ProgressStatus::Progress_Succeeded);
  return true;
#else
  m_progress.SendLogMessage(LogErr(Normal) << "Mobius is not available.");
  return false;
#endif
}

//-----------------------------------------------------------------------------

void asiAlgo_CheckThickness::SetSubdomain(const TColStd_PackedMapOfInteger& subdomain)
{
  m_subdomain = subdomain;
}

//-----------------------------------------------------------------------------

bool asiAlgo_CheckThickness::HasSubdomain() const
{
  return !m_subdomain.IsEmpty();
}

//-----------------------------------------------------------------------------

bool asiAlgo_CheckThickness::IsInSubdomain(const int id) const
{
  return m_subdomain.Contains(id);
}
