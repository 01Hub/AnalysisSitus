//-----------------------------------------------------------------------------
// Created on: 29 December 2025
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Quaoar Studio
// All rights reserved.
//
// This file is part of commercial software by Quaoar Studio LLC. It is
// furnished in accordance with the terms and conditions of the contract
// and with the inclusion of this copyright notice. This file or any part
// thereof may not be provided or otherwise made available to any third party.
//
// No ownership title to the software is transferred hereby.
//
// Quaoar Studio LLC makes no representation or warranties with respect to the
// performance of this software, and specifically disclaims any responsibility
// for any damages, special or consequential, connected with its use.
//-----------------------------------------------------------------------------

// Own include
#include "asiAlgo_PolygonDecompNFP.h"

// asiAlgo includes
#include "asiAlgo_Clipper.h"
#include "asiAlgo_ComputeOutline.h"
#include "asiAlgo_MeshGen.h"
#include "asiAlgo_PolygonAnimateNFP.h"
#include "asiAlgo_PolygonConvexNFP.h"
#include "asiAlgo_PolygonDecompose.h"
#include "asiAlgo_Timer.h"
#include "asiAlgo_Utils.h"

// Mobius includes
#include <mobius/cascade.h>

// OpenCascade includes
#include <BRep_Builder.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepTools.hxx>
#include <TopoDS_Edge.hxx>

using namespace asiAlgo::polygon;
using namespace mobius;

namespace
{
  //! One NFP for two convex cells.
  struct t_cellNFP
  {
    int              i, j; //!< Indices of the corresponding `A` (i) and `B` (j) cells.
    t_ptr<t_polygon> A;    //!< The stationary polygon in its referential location.
    t_ptr<t_polygon> B;    //!< The movable polygon.
    t_ptr<t_polygon> NFP;  //!< `NFP_AB` where `A` is fixed and `B` is moving.
    TopoDS_Face      NFPF; //!< Artificial planar NFP face.

    t_cellNFP() : i(-1), j(-1) {}

    //! Moves all geometries at a cell by the passed `uv` vector.
    void MoveTo(const t_uv& uv)
    {
      A->Move(uv);
      NFP->Move(uv);
    }
  };

  //! Evaluates the passed two-dimensional point in the XOY plane.
  gp_XYZ p3d(const std::optional<t_uv>& uv)
  {
    return gp_XYZ( uv->U(), uv->V(), 0. );
  }

  //! Evaluates the passed two-dimensional point in the XOY plane.
  gp_XYZ p3d(const t_uv& uv)
  {
    return gp_XYZ( uv.U(), uv.V(), 0. );
  }

  //! Returns the area of the convex hull for two polygons.
  std::optional<double>
    ComputeHullArea(const t_ptr<geom_Polygon>& A,
                    const t_ptr<geom_Polygon>& B)
  {
    t_ptr<geom_Polygon> hull;
    const bool isOk = ComputeConvexHull(A, B, hull);
    //
    if ( !isOk )
      return std::nullopt;

    return hull->ComputeArea(true);
  }
}

//-----------------------------------------------------------------------------

bool DecompNFP::OptimizePair(const t_ptr<geom_Polygon>& A,
                             t_ptr<geom_Polygon>&       resA,
                             t_ptr<geom_Polygon>&       resB,
                             ActAPI_ProgressEntry       progress,
                             ActAPI_PlotterEntry        plotter)
{
  double              bestArea = DBL_MAX;
  t_ptr<geom_Polygon> bestA, bestB;

  // NFP algorithm.
  DecompNFP computeNFP(progress, plotter);

  // Let B be a flipped copy of A.
  t_ptr<geom_Polygon> B = A->CopyRotated(180);

  plotter.DRAW_SHAPE(cascade::GetOpenCascadeFace(B),
                     Color_Blue, 1, true, "next_B");

  // Build NFP for A and B.
  t_ptr<geom_Polygon> NFP_AB;
  //
  if ( !computeNFP(A, B, NFP_AB, true, false) )
  {
    progress.SendLogMessage(LogErr(Normal) << "Failed to compute NFP for the "
                                              "polygon A and its flipped copy B.");
    return false;
  }

  plotter.DRAW_SHAPE(cascade::GetOpenCascadeFace(NFP_AB),
                     Color_Yellow, 1, true, "next_NFP");

  // Quantify NFP.
  {
    double NFP_uMin, NFP_uMax, NFP_vMin, NFP_vMax;
    NFP_AB->GetBounds(NFP_uMin, NFP_uMax, NFP_vMin, NFP_vMax);
    //
    const double quant = Min(NFP_uMax - NFP_uMin, NFP_vMax - NFP_vMin)*0.1;

    // Make extra poles at a distance of the passed step.
    NFP_AB = NFP_AB->QuantifyMid(quant);
  }

  // Check different positions of B w.r.t. NFP to choose the most
  // optimal one.
  const std::vector<t_uv>& NFP_poles = NFP_AB->GetPoles();
  //
  for ( const auto& NFP_pole : NFP_poles )
  {
    t_uv B_transform = NFP_pole - B->GetRefOrigin();

    B->Move(B_transform, true);

    const double area = *( ::ComputeHullArea(A, B) );
    //
    if ( area < bestArea )
      {
        bestArea = area;
        bestA    = A->Copy();
        bestB    = B->Copy();
      }

      /*if ( !plotter.Access().IsNull() )
      {
        t_asciiString B_name = "B_moved_";
        B_name += "pairArea";
        B_name += area;

        plotter.DRAW_SHAPE(cascade::GetOpenCascadeFace(B),
                           Color_Blue, 1, true, B_name);
      }*/

      //
      //m_plotter.REDRAW_POINT("B_moved_anchor",
      //                      ::P3D( B->GetPoles()[B_refIdx] ),
      //                        Color_Green);

      B->Move( B_transform.Inverted(), true );
    }

    nextAngleDeg += stepAngleDeg;
    //
    if ( nextAngleDeg > 360. )
    {
      stop = true;
      continue;
    }
  }
  while ( !stop );

  resA = bestA;
  resB = bestB;

  return true;
  return false;
}

//-----------------------------------------------------------------------------

bool DecompNFP::operator()(const t_ptr<geom_Polygon>& a,
                           const t_ptr<geom_Polygon>& b,
                           t_ptr<geom_Polygon>&       nfp,
                           const bool                 animate,
                           const int                  sleep) const
{
  // Make copies to make sure that the inputs are not affected.
  t_ptr<t_polygon> A = a->Copy();
  t_ptr<t_polygon> B = b->Copy();

  const bool minkowski = true;

  if ( A->NbPoles() < 3 || B->NbPoles() < 3 )
    return false;

  /* =============================================
   *  Perform convex decomposition of `A` and `B`.
   * ============================================= */

  Decompose decompose;

  // Convex decomposition of `A` and `B`.
  std::vector< t_ptr<t_polygon> > A_convex, B_convex;
  //
  if ( !decompose(A, A_convex) )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Convex decomposition of A failed.");
    return false;
  }
  //
  if ( !decompose(B, B_convex) )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Convex decomposition of B failed.");
    return false;
  }

  /* =============================================================
   *  Build convex-shape NFPs for `A` and `B` components pairwise.
   * ============================================================= */

  ConvexNFP buildConvexNFP(m_progress);

  // Build NFPs for all pairs and convex cells of `A` and `B`.
  std::vector<t_cellNFP> convexNFPs;
  //
  for ( int i = 0; i < (int) ( A_convex.size() ); ++i )
  {
    for ( int j = 0; j < (int) ( B_convex.size() ); ++j )
    {
      t_cellNFP cell;
      cell.i = i;
      cell.j = j;

      // Prepare `A`.
      t_ptr<t_polygon> A_i = A_convex[i]->Copy();

      // Prepare `B`.
      t_ptr<t_polygon> B_j = B_convex[j]->Copy();
      {
        if ( minkowski )
        {
          std::vector<t_uv>& B_poles = B->ChangePoles();
          //
          for ( auto& B_pole : B_poles )
          {
            B_pole *= -1;
          }
        }
        else
        {
          B_j = B_j->CopyReversed();
        }
      }

      // Build NFP.
      buildConvexNFP(A_i, B_j, cell.NFP, minkowski, false);

      // Initialize `A` AFTER the NFP is done so that it takes the reference
      // location.
      cell.A = A_i;
      cell.B = B_j;

      // Add to the outcome collection.
      convexNFPs.push_back(cell);
    }
  }

  /* =========================
   *  Unite convex-shape NFPs.
   * ========================= */

  for ( auto& cell : convexNFPs )
  {
    /*m_plotter.DRAW_SHAPE( cascade::GetOpenCascadeFace(cell.A),
                          Color_LightGray, 1., true,
                         "cell_A_beforeMove" );*/

    //t_uv newRefPt = cell.A->GetPoles()[ cell.A->GetMaxUPoleIdx() ];
    //t_uv oldRefPt = cell.A->GetRefPoint();
    //t_uv T        = oldRefPt - newRefPt;

    //m_plotter.DRAW_VECTOR_AT( ::p3d( newRefPt ),
    //                          ::p3d( T ),
    //                          Color_LightGray,
    //                         "moveRef" );

    //cell.MoveTo(T);

    // Convert to B-rep.
    cell.NFPF = cascade::GetOpenCascadeFace(cell.NFP);
  }

  /*if ( !m_plotter.Access().IsNull() )
  {
    int counter = 0;
    for ( const auto& cell : convexNFPs )
    {
      m_plotter.DRAW_SHAPE( cell.NFPF,
                            ActAPI_Color::ColorByIndex(counter++),
                            1., true,
                           "cell_NFP" );

      m_plotter.DRAW_SHAPE( cascade::GetOpenCascadeFace(cell.A),
                            Color_White, 1., false,
                           "cell_A" );

      m_plotter.DRAW_SHAPE( cascade::GetOpenCascadeFace(cell.B),
                            Color_Yellow, 1., true,
                           "cell_B" );
    }
  }*/

  TopoDS_Compound comp;
  BRep_Builder bbuilder;
  bbuilder.MakeCompound(comp);

  TopTools_ListOfShape cellFaces;
  //
  for ( const auto& cell : convexNFPs )
  {
    cellFaces.Append(cell.NFPF);

    bbuilder.Add(comp, cell.NFPF);
  }

  // Generate meshes.
  {
    asiAlgo_MeshInfo meshInfo;

    const double linDefl = asiAlgo_MeshGen::AutoSelectLinearDeflection(comp);
    const double angDefl = asiAlgo_MeshGen::AutoSelectAngularDeflection(comp);

    if ( !asiAlgo_MeshGen::DoNative(comp,
                                    linDefl,
                                    angDefl,
                                    meshInfo) )
    {
      m_progress.SendLogMessage(LogErr(Normal) << "Failed to mesh NFP cells.");
      return false;
    }
  }

  ///
  //m_plotter.DRAW_SHAPE(comp, "comp");
  //return true;
  //
  /////

  TopoDS_Face NFPF;

  if ( m_fuseAlgo == FuseAlgo_Boolean )
  {
    TIMER_NEW
    TIMER_GO

    // Merge all NFP cells.
    TopoDS_Shape NFPF_shape = asiAlgo_Utils::BooleanFuse(cellFaces);
    //
    asiAlgo_Utils::MaximizeFaces(NFPF_shape);

    TopTools_IndexedMapOfShape NFPF_faces;
    TopExp::MapShapes(NFPF_shape, TopAbs_FACE, NFPF_faces);
    //
    NFPF = TopoDS::Face( NFPF_faces(1) );

    TIMER_FINISH
    TIMER_COUT_RESULT_NOTIFIER(m_progress, "Fuse NFP cells")
  }

  if ( m_fuseAlgo == FuseAlgo_Outliner )
  {
    TIMER_NEW
    TIMER_GO

    asiAlgo_ComputeOutline outliner( new asiAlgo_AAG(comp, true), m_progress, m_plotter );

    outliner.SetLinearTolerance( 0.01 );
    outliner.SetIncludeDanglingEdges( true );

    std::vector< Handle(algo::Outline) > outlines;

    if ( !outliner.Perform( gp::DZ(), outlines, asiAlgo_ComputeOutline::Mode_Discrete ) )
    {
      return false;
    }

    TIMER_FINISH
    TIMER_COUT_RESULT_NOTIFIER(m_progress, "Compute NFP outline")

    for ( const auto& outline : outlines )
    {
      NFPF = BRepBuilderAPI_MakeFace(outline->Wire(), true);
      break;
    }
  }

  if ( m_fuseAlgo == FuseAlgo_Clipper )
  {
    TIMER_NEW
    TIMER_GO

    std::vector<std::vector<gp_Pnt2d>> paths;
    asiAlgo_Clipper::Union(comp, paths);

    TIMER_FINISH
    TIMER_COUT_RESULT_NOTIFIER(m_progress, "Compute NFP clipper")

    // Create NFPF
    // We take first (external) contour.
    if ( !paths.empty() )
    {
      const std::vector<gp_Pnt2d>& path = paths.front();
      if ( path.size() < 3 )
      {
        return false;
      }

      // Create vertices.
      std::vector<gp_Pnt> points;
      std::vector<gp_Pnt2d>::const_iterator itPath = path.cbegin();
      for (; itPath != path.cend(); ++itPath)
      {
        gp_Pnt2d pnt2d = *itPath;
        gp_Pnt pnt = gp_Pnt(pnt2d.X(), pnt2d.Y(), 0.0);
        points.push_back(pnt);
      }

      if (points.size() < 3)
      {
        return false;
      }

      BRepBuilderAPI_MakePolygon mkPoly;
      for (const auto& itP : points)
      {
        mkPoly.Add(itP);
      }
      mkPoly.Close();
      mkPoly.Build();
      try
      {
        NFPF = BRepBuilderAPI_MakeFace(mkPoly.Wire(), true);
      }
      catch (...)
      {
        return false;
      }
    }
  }

  /* ==========
   *  Finalize.
   * ========== */

  m_plotter.DRAW_SHAPE( NFPF,
                        Color_Yellow,
                        1.0,
                        true,
                       "NFPF" );

  nfp = cascade::GetMobiusPgonDiscardZ(NFPF);

  if ( animate )
  {
    AnimateNFP doAnimate(m_progress, m_plotter);
    doAnimate(a, b, nfp, sleep);
  }

  return true;
}
