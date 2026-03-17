//-----------------------------------------------------------------------------
// Created on: 12 October 2023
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
#include "asiAlgo_FindOptimalOrientation.h"

// asiAlgo includes
#include <asiAlgo_BuildHLR.h>
#include <asiAlgo_BuildMinAreaRect.h>
#include <asiAlgo_MeshGen.h>
#include <asiAlgo_MeshInfo.h>
#include <asiAlgo_MeshMerge.h>
#include <asiAlgo_OrientCnc.h>

// OCCT includes
#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepLib.hxx>
#include <GCPnts_TangentialDeflection.hxx>
#include <TopExp_Explorer.hxx>

#include <BRepTools.hxx>

// Standard includes
#include <optional>

//-----------------------------------------------------------------------------

asiAlgo_FindOptimalOrientation::asiAlgo_FindOptimalOrientation(const TopoDS_Shape&  shape,
                                                               ActAPI_ProgressEntry progress,
                                                               ActAPI_PlotterEntry  plotter)
: ActAPI_IAlgorithm  (progress, plotter),
  m_shape            (shape),
  m_bIsSetPresetAxis (false)
{}

//-----------------------------------------------------------------------------

bool asiAlgo_FindOptimalOrientation::Perform()
{
	std::cout << "asiAlgo_FindOptimalOrientation::Perform_1" << std::endl;
  if ( !m_plotter.Access().IsNull() )
  {
    // Diagnose meshes used for projection.
    asiAlgo_MeshMerge::t_faceElems H;
    Handle(Poly_Triangulation) T = asiAlgo_MeshMerge::PutTogether(m_shape, H);
	std::cout << "asiAlgo_FindOptimalOrientation::Perform_2" << std::endl;
    //
    m_plotter.REDRAW_TRIANGULATION( "T", T, Color_Default, 1. );
  }

  /* =========
   *  Stage 1.
   * ========= */

  // Orient a part w.r.t.global coordinate axes using basic symmetries of its CAD faces.
  // As a result, a part gets oriented towards OZ axis.

  std::optional<gp_Ax3> ax;
  gp_Trsf               zTrsf;
  bool                  isOrientedOk = false;
  //
  std::cout << "asiAlgo_FindOptimalOrientation::Perform_3" << std::endl;
  if ( !m_bIsSetPresetAxis )
  {
	  std::cout << "asiAlgo_FindOptimalOrientation::Perform_4" << std::endl;
    asiAlgo_OrientCnc orient( new asiAlgo_AAG(m_shape, true),
                              m_progress,
                              m_plotter );
    //
	std::cout << "asiAlgo_FindOptimalOrientation::Perform_5" << std::endl;
    isOrientedOk = orient.Perform();
	std::cout << "asiAlgo_FindOptimalOrientation::Perform_6" << std::endl;
    //
    if ( !isOrientedOk )
    {
      m_progress.SendLogMessage(LogWarn(Normal) << "Reorientation failed.");
      return false;
    }

    ax    = orient.GetAxes();
    zTrsf = orient.GetTrsf();

std::cout << "asiAlgo_FindOptimalOrientation::Perform_7" << std::endl;

    if ( !m_plotter.Access().IsNull() )
    {
      m_plotter.REDRAW_AXES( "oriAxes",
                              ax->Location(),
                              ax->XDirection(),
                              ax->YDirection(),
                              ax->Direction(),
                              orient.GetExtents(),
                              nullptr );
    }
	std::cout << "asiAlgo_FindOptimalOrientation::Perform_8" << std::endl;
  }
  else
  {
	  std::cout << "asiAlgo_FindOptimalOrientation::Perform_9" << std::endl;
    ax           = gp_Ax3(m_presetAxis.Location(), m_presetAxis.Direction());
    isOrientedOk = true;

    gp_Dir OZ = gp::DZ();
    gp_Ax3 XOY(gp::Origin(), OZ);
    //
    zTrsf = asiAlgo_Utils::GetAlignmentTrsf(XOY, ax.value());
	std::cout << "asiAlgo_FindOptimalOrientation::Perform_10" << std::endl;
  }

  // Initialize placement of the local reference frame.
  m_placement = *ax;

  TopoDS_Shape orientedShape;

  if ( isOrientedOk )
  {
	  std::cout << "asiAlgo_FindOptimalOrientation::Perform_11" << std::endl;
    /*
       We transform here without deep copying to maintain any existing triangulation
       on a part. Re-triangulating a part for the sake of performing DHLR would be a
       computationally expensive procedure, thus we should avoid it. In the end,
       however, we will deep copy the part and reapply all associated transformations,
       resulting in the part having no location in its member fields.
     */

    orientedShape = BRepBuilderAPI_Transform(m_shape, zTrsf, false);
	std::cout << "asiAlgo_FindOptimalOrientation::Perform_12" << std::endl;

    m_trsf *= zTrsf;
  }
  else
  {
    orientedShape = m_shape;
  }

  /* =========
   *  Stage 2.
   * ========= */
   std::cout << "asiAlgo_FindOptimalOrientation::Perform_13" << std::endl;

  // Make sure the mesh exists before running DHLR.
  {
	  std::cout << "asiAlgo_FindOptimalOrientation::Perform_14" << std::endl;
    asiAlgo_MeshInfo meshInfo = asiAlgo_MeshInfo::Extract(orientedShape);

std::cout << "asiAlgo_FindOptimalOrientation::Perform_15" << std::endl;
    // The second condition is to force the remeshing of "gappy" shapes whose faces
    // are triangulated in a sparse manner, i.e., one face is meshed while another
    // is not. This can be the case if the caller code has, for example, visualized
    // just a couple of faces of the bigger part, so that these visualized faces got
    // their triangulations, while the remaining ones did not.
    if ( !meshInfo.nFacets || (meshInfo.nFacetedFaces < meshInfo.nBrepFaces / 2) )
    {
		std::cout << "asiAlgo_FindOptimalOrientation::Perform_16" << std::endl;
      const double linDefl = 10*asiAlgo_MeshGen::AutoSelectLinearDeflection  (orientedShape);
	  std::cout << "asiAlgo_FindOptimalOrientation::Perform_17" << std::endl;
      const double angDefl = 10*asiAlgo_MeshGen::AutoSelectAngularDeflection (orientedShape);
	  std::cout << "asiAlgo_FindOptimalOrientation::Perform_18" << std::endl;

      if ( !asiAlgo_MeshGen::DoNative(orientedShape,
                                      linDefl,
                                      angDefl,
                                      meshInfo) )
      {
        return false;
      }
	  std::cout << "asiAlgo_FindOptimalOrientation::Perform_19" << std::endl;
    }
  }

std::cout << "asiAlgo_FindOptimalOrientation::Perform_20" << std::endl;
  // Project a part reoriented at the 1-st stage onto XOY plane with discrete HLR algorithm.
  asiAlgo_BuildHLR buildHLR(orientedShape);
  std::cout << "asiAlgo_FindOptimalOrientation::Perform_21" << std::endl;
  //
  if ( !buildHLR.Perform(gp::DZ(), asiAlgo_BuildHLR::Mode::Mode_Discrete) )
  {
	  std::cout << "asiAlgo_FindOptimalOrientation::Perform_22" << std::endl;
    m_progress.SendLogMessage(LogErr(Normal) << "Cannot build DHLR presentation.");
    return false;
  }
  //
  std::cout << "asiAlgo_FindOptimalOrientation::Perform_23" << std::endl;
  TopoDS_Shape hlrResult = buildHLR.GetResult();
  std::cout << "asiAlgo_FindOptimalOrientation::Perform_24" << std::endl;

  if ( !m_plotter.Access().IsNull() )
  {
    m_plotter.REDRAW_SHAPE("hlrResult", hlrResult, Color_Violet);
  }

  /* =========
   *  Stage 3.
   * ========= */

  // Build convex hull of the discrete projection obtained at the previous stage.
  // Rotate convex hull in 2D using "rotating calipers" method.
std::cout << "asiAlgo_FindOptimalOrientation::Perform_25" << std::endl;
  const double linearTol  = 0.001;
  const double angularTol = 1.0 * M_PI / 180.0;

  std::vector<gp_Pnt> points;
  //
  for ( TopExp_Explorer exp(hlrResult, TopAbs_EDGE); exp.More(); exp.Next() )
  {
    const TopoDS_Edge& edge = TopoDS::Edge( exp.Value() );

    BRepAdaptor_Curve bac(edge);
    //
    if ( bac.Curve().Curve().IsNull() )
    {
      BRepLib::BuildCurves3d(edge, Precision::Confusion());
      bac.Initialize(edge);
    }
    //
    const double fParam = bac.FirstParameter();
    const double lParam = bac.LastParameter();

    gp_Trsf ET = edge.Location().Transformation();

    // Discretize.
    GeomAdaptor_Curve gac( Handle(Geom_Curve)::DownCast( bac.Curve().Curve()->Transformed(ET) ) );
    GCPnts_TangentialDeflection pntGen(gac, fParam, lParam, angularTol, linearTol);
    //
    const int nbPnts = pntGen.NbPoints();
    //
    for ( int index = 1; index <= nbPnts; ++index)
    {
      gp_Pnt pnt = gac.Value( pntGen.Parameter(index) );
      bool isFound = false;

      for ( int index1 = 0; index1 < (int) ( points.size() ); ++index1 )
      {
        if ( pnt.Distance(points[index1]) < Precision::Confusion() )
        {
          isFound = true;
          break;
        }
      }
      if ( !isFound )
      {
        points.push_back(pnt);
      }
    }
  }
  std::cout << "asiAlgo_FindOptimalOrientation::Perform_26" << std::endl;

  // Compute min rectangle.
  asiAlgo_BuildMinAreaRect::BoundingBox bbox;
  TopoDS_Wire                           bboxWire;
  //
  std::cout << "asiAlgo_FindOptimalOrientation::Perform_27" << std::endl;
  if ( !asiAlgo_BuildMinAreaRect::Calculate(points,
                                            bbox,
                                            bboxWire,
                                            Precision::Angular(),
                                            m_progress,
                                            m_plotter) )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Cannot construct a minimum-area rectangle.");
    return false;
  }
  std::cout << "asiAlgo_FindOptimalOrientation::Perform_28" << std::endl;

  /* =========
   *  Stage 4.
   * ========= */

BRepTools::Write(orientedShape, "/smru/data/sheet-metal/avn/orientedShape.brep");

  // Apply the obtained angle to the 3D part.
  {
    // Apply self-transformation.
    {
      auto transform = BRepBuilderAPI_Transform( orientedShape.Location().Transformation() );
      transform.Perform( orientedShape.Located(TopLoc_Location() ), true);
      orientedShape = transform.Shape();
    }
	std::cout << "asiAlgo_FindOptimalOrientation::Perform_29" << std::endl;

    // Apply last transformation.
    gp_Trsf R;
    //
    const double angle = bbox.widthAngle;
    R.SetRotation(gp::OZ(), angle);
    //
    m_result = BRepBuilderAPI_Transform(orientedShape, R, true);
    m_trsf.PreMultiply(R);

    // Populate history.
    m_history = new asiAlgo_History;
    //
    TopTools_IndexedMapOfShape initFaces, resultFaces;
    TopExp::MapShapes(m_shape,  initFaces);
    TopExp::MapShapes(m_result, resultFaces);
    //
    for ( int fid = 1; fid <= initFaces.Extent(); ++fid )
    {
      m_history->AddModified( initFaces(fid), resultFaces(fid) );
    }
	std::cout << "asiAlgo_FindOptimalOrientation::Perform_30" << std::endl;
  }

  return true;
}
