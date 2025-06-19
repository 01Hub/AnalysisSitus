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

//-----------------------------------------------------------------------------

int MISC_Test(const Handle(asiTcl_Interp)& interp,
              int                          argc,
              const char**                 argv)
{
  Handle(Geom_Plane) XOY = new Geom_Plane( gp::XOY() );

  int iter = 1;
  interp->GetKeyValue(argc, argv, "iter", iter);

  const double angleStep = 179. / (double)(iter);

  int i = 1;
  for ( i = 1; i <= iter; ++i )
  {
    const double angleRad = i*angleStep*M_PI / 180.;

    const double xi = Cos(angleRad);
    const double yi = Sin(angleRad);

    // Prepare geometric objects.
    Point p11, p12;
    p11.x = new double(0);
    p11.y = new double(0);
    p12.x = new double(1);
    p12.y = new double(0);
    Point p21, p22;
    p21.x = new double(1);
    p21.y = new double(0);
    p22.x = new double(xi);
    p22.y = new double(yi);
    Point p31, p32;
    p31.x = new double(0);
    p31.y = new double(0);
    p32.x = new double(xi);
    p32.y = new double(yi);

    double* posX = new double(0);
    double* posY = new double(0);
    double* dist = new double(1.5);

    Line l12, l23, l13;
    l12.p1 = p11; // 0 0
    l12.p2 = p12; // 1 0
    l23.p1 = p21; // 1 0
    l23.p2 = p22; // 1 1
    l13.p1 = p31; // 0 0
    l13.p2 = p32; // 1 1

    // Draw calls.
    interp->GetPlotter().REDRAW_LINK("l12",
                                      XOY->Value(*l12.p1.x, *l12.p1.y),
                                      XOY->Value(*l12.p2.x, *l12.p2.y),
                                      Color_Red);
    //
    interp->GetPlotter().REDRAW_LINK("l23",
                                      XOY->Value(*l23.p1.x, *l23.p1.y),
                                      XOY->Value(*l23.p2.x, *l23.p2.y),
                                      Color_Red);
    //
    interp->GetPlotter().REDRAW_LINK("l13",
                                      XOY->Value(*l13.p1.x, *l13.p1.y),
                                      XOY->Value(*l13.p2.x, *l13.p2.y),
                                      Color_Red);

    // Prepare constraints.
    double* angle = new double(M_PI/3.);

    // Construct and populate the system of constraints.
    System* sys = new System();
    //
    sys->addConstraintCoordinateX(l12.p1, posX);
    sys->addConstraintCoordinateY(l12.p1, posY);
    //sys->addConstraintHorizontal(l12);
    //sys->addConstraintP2PDistance(l12.p1, l12.p2, dist);
    //
    sys->addConstraintEqualLength(l12, l23);
    sys->addConstraintEqualLength(l12, l13);
    sys->addConstraintEqualLength(l23, l13);
    //
    sys->addConstraintEqual(l12.p2.x, l23.p1.x);
    sys->addConstraintEqual(l12.p2.y, l23.p1.y);
    //
    sys->addConstraintEqual(l12.p1.x, l13.p1.x);
    sys->addConstraintEqual(l12.p1.y, l13.p1.y);
    //
    sys->addConstraintEqual(l23.p2.x, l13.p2.x);
    sys->addConstraintEqual(l23.p2.y, l13.p2.y);
    //
    std::vector<double*> p_parameters;
    p_parameters.push_back(l12.p1.x);
    p_parameters.push_back(l12.p1.y);
    p_parameters.push_back(l12.p2.x);
    p_parameters.push_back(l12.p2.y);
    p_parameters.push_back(l13.p1.x);
    p_parameters.push_back(l13.p1.y);
    p_parameters.push_back(l13.p2.x);
    p_parameters.push_back(l13.p2.y);
    p_parameters.push_back(l23.p1.x);
    p_parameters.push_back(l23.p1.y);
    p_parameters.push_back(l23.p2.x);
    p_parameters.push_back(l23.p2.y);

    // Solve and apply.
    sys->solve(p_parameters);
    sys->applySolution();

    // Draw calls.
    // Draw calls.
    interp->GetPlotter().REDRAW_LINK("l12_sol",
                                      XOY->Value(*l12.p1.x, *l12.p1.y),
                                      XOY->Value(*l12.p2.x, *l12.p2.y),
                                      Color_Green);
    //
    interp->GetPlotter().REDRAW_LINK("l23_sol",
                                      XOY->Value(*l23.p1.x, *l23.p1.y),
                                      XOY->Value(*l23.p2.x, *l23.p2.y),
                                      Color_Green);
    //
    interp->GetPlotter().REDRAW_LINK("l13_sol",
                                      XOY->Value(*l13.p1.x, *l13.p1.y),
                                      XOY->Value(*l13.p2.x, *l13.p2.y),
                                      Color_Green);

    t_asciiString itername = "Iteration ";
    itername += i;
    //
    interp->GetPlotter().REDRAW_TEXT("caption", itername);
  }

  return TCL_OK;
}

//-----------------------------------------------------------------------------

void cmdMisc::Commands_Test(const Handle(asiTcl_Interp)&      interp,
                            const Handle(Standard_Transient)& cmdMisc_NotUsed(data))
{
  static const char* group = "cmdMisc";

  interp->AddCommand("test", "Test anything.", __FILE__, group, MISC_Test);
}
