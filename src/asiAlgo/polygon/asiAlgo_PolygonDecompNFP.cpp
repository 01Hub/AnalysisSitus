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
#include "asiAlgo_PolygonConvexNFP.h"
#include "asiAlgo_PolygonDecompose.h"
#include "asiAlgo_Utils.h"

// Mobius includes
#include <mobius/cascade.h>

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
}

//-----------------------------------------------------------------------------

bool DecompNFP::operator()(const t_ptr<geom_Polygon>& a,
                           const t_ptr<geom_Polygon>& b,
                           t_ptr<geom_Polygon>&       res,
                           const bool                 animate) const
{
  // Make copies to make sure that the inputs are not affected.
  t_ptr<t_polygon> A = a->Copy();
  t_ptr<t_polygon> B = b->Copy();

  const bool minkowski = true;

  if ( A->NbPoles() < 3 || B->NbPoles() < 3 )
    return false;

  const size_t A_refIdx = A->GetMaxUPoleIdx();
  const size_t B_refIdx = B->GetMinUPoleIdx();

  //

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

  // Compute reference points for each convex sub-polygon.
  for ( auto& poly : A_convex )
  {
    //poly->ChangeRefPoint() = poly->GetPoles()[ poly->GetMaxUPoleIdx() ];

    m_plotter.DRAW_SHAPE( cascade::GetOpenCascadeFace( poly/*, poly->GetRefPoint()*/ ),
                          Color_Khaki, 1., true,
                         "A_i" );
  }
  //
  for ( auto& poly : B_convex )
  {
    //poly->ChangeRefPoint() = poly->GetPoles()[ poly->GetMinUPoleIdx() ];

    m_plotter.DRAW_SHAPE( cascade::GetOpenCascadeFace( poly/*, poly->GetRefPoint()*/ ),
                          Color_Khaki, 1., true,
                         "B_i" );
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
      //{
      //  t_uv T = A_i->GetPoles()[0];
      //  T = T.Inverted();
      //  //
      //  A_i->Move(T);
      //}

      // Prepare `B`.
      t_ptr<t_polygon> B_j = B_convex[j]->Copy();
      {
        //t_uv T = B_j->GetPoles()[0];
        //T = T.Inverted();
        ////
        //B_j->Move(T);
        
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

  /* =============================================
   *  Move convex-shape NFPs to original position.
   * ============================================= */

  for ( auto& cell : convexNFPs )
  {
    m_plotter.DRAW_SHAPE( cascade::GetOpenCascadeFace(cell.A),
                          Color_LightGray, 1., true,
                         "cell_A_beforeMove" );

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

  if ( !m_plotter.Access().IsNull() )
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
  }

  TopTools_ListOfShape cellFaces;
  //
  for ( const auto& cell : convexNFPs )
  {
    cellFaces.Append(cell.NFPF);
  }

  // Merge all NFP cells.
  TopoDS_Shape NFPF_shape = asiAlgo_Utils::BooleanFuse(cellFaces);
  //
  asiAlgo_Utils::MaximizeFaces(NFPF_shape);

  TopTools_IndexedMapOfShape NFPF_faces;
  TopExp::MapShapes(NFPF_shape, TopAbs_FACE, NFPF_faces);
  //
  TopoDS_Face NFPF = TopoDS::Face( NFPF_faces(1) );

  //
  t_ptr<t_polygon> NFP = cascade::GetMobiusPgon( TopoDS::Face(NFPF) );

  m_plotter.DRAW_SHAPE( NFPF,
                        Color_Yellow,
                        1.0,
                        true,
                       "NFPF" );

  //const size_t B_refIdx = B->GetMinUPoleIdx();

  t_ptr<geom_Polygon> NFP_quantified = NFP;

  if ( animate && !m_plotter.Access().IsNull() )
  {
    double NFP_uMin, NFP_uMax, NFP_vMin, NFP_vMax;
    NFP->GetBounds(NFP_uMin, NFP_uMax, NFP_vMin, NFP_vMax);
    //
    const double quant = Min(NFP_uMax - NFP_uMin, NFP_vMax - NFP_vMin)*0.1;

    // Make extra poles at a distance of the passed step.
    NFP_quantified = NFP->Quantify(quant);
    const std::vector<t_uv>& NFP_poles = NFP_quantified->GetPoles();

    for ( const auto& NFP_pole : NFP_poles )
    {
      Sleep(1000);

      t_uv B_transform = NFP_pole/* - B->GetPoles()[B_refIdx]*/;

      B->Move(B_transform);

      if ( !m_plotter.Access().IsNull() )
        m_plotter.REDRAW_SHAPE("B_moved",
                                cascade::GetOpenCascadeFace(B),
                                Color_White, 1, true);
      //
      //m_plotter.REDRAW_POINT("B_moved_anchor",
      //                      ::P3D( B->GetPoles()[B_refIdx] ),
      //                        Color_Green);

      B->Move( B_transform.Inverted() );
    }
  }

  return true;
}
