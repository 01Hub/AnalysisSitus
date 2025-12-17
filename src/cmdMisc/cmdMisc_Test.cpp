//-----------------------------------------------------------------------------
// Created on: 14 May 2022 (*)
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

// cmdMisc includes
#include <cmdMisc.h>

//-----------------------------------------------------------------------------

#include <BRepOffsetAPI_MakeOffset.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <asiAlgo_DivideByContinuity.h>

#include <asiAlgo_BaseCloud.h>
#include <asiAlgo_BuildConvexHull.h>
#include <asiAlgo_QuickHull2d.h>

#if defined USE_MOBIUS
  #include <mobius/poly_Mesh.h>
  using namespace mobius;
#endif

#include <BRepTools.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2dAPI_InterCurveCurve.hxx>
#include <BRepBuilderAPI_NurbsConvert.hxx>
#include <GeomConvert.hxx>
#include <ShapeFix_Wire.hxx>
#include <BOPAlgo_Builder.hxx>
#include <NCollection_UBTreeFiller.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_Sewing.hxx>

#include <IGESControl_Reader.hxx>
#include <BOPAlgo_PaveFiller.hxx>
#include <BOPAlgo_Builder.hxx>
#include <ShapeAnalysis_Curve.hxx>

#include <GC_MakeArcOfCircle.hxx>

#include <asiAlgo_GcsGeo.h>
#include <asiAlgo_Gcs.h>

using namespace gcs;

#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <BRepClass_FaceClassifier.hxx>
#include <BRep_Builder.hxx>
#include <IMeshTools_Parameters.hxx>
#include <BRepMesh_IncrementalMesh.hxx>

// Helper to encapsulate the proper topological and parametric description of an internal vertex
// Force-project the input vertex using GeomAPI, and obtain it's surface parametrization
//
TopoDS_Vertex Face_AddInternalVertex(TopoDS_Face aFace, TopoDS_Vertex iVertex)
{
  Handle(Geom_Surface)       aSurf = BRep_Tool::Surface(aFace);
  gp_Pnt                     vPnt  = BRep_Tool::Pnt(iVertex);
  GeomAPI_ProjectPointOnSurf aProjection(vPnt, aSurf);
  if (!aProjection.IsDone())
    return TopoDS_Vertex();
  double minDist = aProjection.LowerDistance();
  BRepClass_FaceClassifier pOnFaceClassifier(aFace, vPnt, 1E-4, false);
  int                      pState = pOnFaceClassifier.State();
  if (aProjection.IsDone())
  {
    if (aProjection.NbPoints() > 0)
    {
      double u, v;
      aProjection.Parameters(1, u, v);
      TopoDS_Vertex V(BRepBuilderAPI_MakeVertex(aProjection.Point(1)));
      V.Orientation(TopAbs_INTERNAL);
      BRep_Builder().UpdateVertex(V, u, v, aFace, Precision::Confusion());
      //aFace.Free(true);
      BRep_Builder().Add(aFace, V);
      return V;
    }
    else
      return TopoDS_Vertex();
  }
  else
    return TopoDS_Vertex();
}

//-----------------------------------------------------------------------------

int MISC_Test(const Handle(asiTcl_Interp)& interp,
              int                          argc,
              const char**                 argv)
{
  printf("Creating BRep topology... ");
    gp_Pln plane(gp_Pnt(0.0, 0.0, 0.0), gp::DZ());
    const Standard_Real uMin = 0.0;
    const Standard_Real uMax = 100.0;
    const Standard_Real vMin = 0.0;
    const Standard_Real vMax = 50.0;
    TopoDS_Face face = BRepBuilderAPI_MakeFace(plane, uMin, uMax, vMin, vMax);
    
    // Now add some INTERNAL vertices on the Face
    Face_AddInternalVertex(face, BRepBuilderAPI_MakeVertex(gp_Pnt(40.0, 20.0, 0.0)));
    Face_AddInternalVertex(face, BRepBuilderAPI_MakeVertex(gp_Pnt(60.0, 30.0, 0.0)));
    Face_AddInternalVertex(face, BRepBuilderAPI_MakeVertex(gp_Pnt(77.0, 33.0, 0.0)));
    printf(" OK\n");

    printf("Performing Incremental Mesh using BRepMesh...");
    IMeshTools_Parameters    params;
    params.Deflection = 1.0;
    params.Angle      = 0.5;
    // Make sure we request TopABS_Internal vertices to be included in the mesh
    params.InternalVerticesMode = true;
    BRepMesh_IncrementalMesh mesher(face, params);

    if (!mesher.IsDone())
    {
      printf(" FAILED!\n");
      return TCL_ERROR;
    }
    // Let's see what just transpired... hm
    TopLoc_Location            loc;
    Handle(Poly_Triangulation) tri = BRep_Tool::Triangulation(face, loc);
    if (tri.IsNull())
    {
      printf("FAILED!\n");
      return TCL_ERROR;
    }
    printf(" OK\n");

    // BOOM GOES THE DYNAMITE (observe the first 3 entries coordinates'...)
    printf("\n=== Nodes ===\n");
    printf("Idx    |        X        |        Y        |        Z\n");
    printf("-------+-----------------+-----------------+-----------------\n");
    for (Standard_Integer i = 1; i <= tri->NbNodes(); ++i)
    {
      gp_Pnt p = tri->Node(i).Transformed(loc);
      printf("%5d  | %15.6f | %15.6f | %15.6f\n", i, p.X(), p.Y(), p.Z());
    }

    // BOOM AGAIN (degenerate triangles with duplicate vertex indices...)
    printf("\n=== Triangles ===\n");
    printf("Idx    |   N1   |   N2   |   N3\n");
    printf("-------+--------+--------+--------\n");
    for (Standard_Integer i = 1; i <= tri->NbTriangles(); ++i)
    {
      Standard_Integer n1, n2, n3;
      tri->Triangle(i).Get(n1, n2, n3);
      printf("%5d  | %6d | %6d | %6d\n", i, n1, n2, n3);
    }

  return TCL_OK;
}

//-----------------------------------------------------------------------------

void cmdMisc::Commands_Test(const Handle(asiTcl_Interp)&      interp,
                            const Handle(Standard_Transient)& cmdMisc_NotUsed(data))
{
  static const char* group = "cmdMisc";

  interp->AddCommand("misc-test", "Test anything.", __FILE__, group, MISC_Test);
}
