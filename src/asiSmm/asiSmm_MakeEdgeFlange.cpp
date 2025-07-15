//-----------------------------------------------------------------------------
// Created on: 05 June 2025
// Created by: Sergey SLYADNEV
//-----------------------------------------------------------------------------
// Copyright (c) 2025-present, Sergey Slyadnev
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
#include "asiSmm_MakeEdgeFlange.h"

// asiSmm includes
#include "asiSmm_Utils.h"

// asiAlgo includes
#include <asiAlgo_FeatureAttrAdjacency.h>

// OpenCascade includes
#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepTools.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2dAPI_InterCurveCurve.hxx>
#include <TopoDS_Face.hxx>
#include <TopExp_Explorer.hxx>

#define MaxPossibleThickness 100.

using namespace asiSmm;

//-----------------------------------------------------------------------------

MakeEdgeFlange::MakeEdgeFlange(const TopoDS_Shape&  baseShape,
                               ActAPI_ProgressEntry progress,
                               ActAPI_PlotterEntry  plotter)
//
: ActAPI_IAlgorithm(progress, plotter)
{
  this->Initialize(baseShape);
}

//-----------------------------------------------------------------------------

MakeEdgeFlange::MakeEdgeFlange(const Handle(asiAlgo_AAG)& G,
                               ActAPI_ProgressEntry       progress,
                               ActAPI_PlotterEntry        plotter)
//
: ActAPI_IAlgorithm ( progress, plotter ),
  m_baseShape       ( G->GetMasterShape() ),
  m_baseG           ( G )
{
}

//-----------------------------------------------------------------------------

void MakeEdgeFlange::Initialize(const TopoDS_Shape& baseShape)
{
  m_baseShape = baseShape;

  // Construct AAG for the base shape.
  m_baseG = new asiAlgo_AAG(m_baseShape, true); // `allowSmooth` == true
}

//-----------------------------------------------------------------------------

bool MakeEdgeFlange::BuildFeatureSolids(const int     eid,
                                        const double  alphaDeg,
                                        const double  l,
                                        const double  proximity,
                                        TopoDS_Solid& bend,
                                        TopoDS_Solid& wall) const
{
  /* ===========================
   *  Find thickness face `F_t`.
   * =========================== */

  std::vector<TopoDS_Edge> trims;
  double                   t   = 0.; // The automatically detected material thickness.
  TopoDS_Face              F_t = this->computeThicknessFace(eid, proximity, t, trims);
  //
  if ( F_t.IsNull() )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Cannot automatically decide on a thickness face.");
    return false;
  }

  m_progress.SendLogMessage(LogInfo(Normal) << "The automatically detected thickness is %1 mm."
                                            << t);

  m_plotter.REDRAW_SHAPE( t_asciiString("F_t_eid_") + eid, F_t, Color_Red, 1. );

  /* ================================
   *  Compute the axis of revolution.
   * ================================ */

  const TopTools_IndexedMapOfShape& allEdges = m_baseG->RequestMapOfEdges();
  //
  const TopoDS_Edge& E = TopoDS::Edge( allEdges.FindKey(eid) );

  // Get a local reference frame at the thickness face.
  asiAlgo_BorderTrihedron btri;
  //
  if ( !asiAlgo_Utils::ComputeBorderTrihedron(F_t, E, btri) )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Cannot compute a border trihedron.");
    return false;
  }

  // Compute origin point for the axis.
  gp_XYZ O = btri.V_origin.XYZ() + btri.V_y.Reversed().XYZ()*t;

  // Prepare axis.
  gp_Ax1 ax(O, btri.V_x);

  {
    m_plotter.REDRAW_POINT( t_asciiString("O_eid_") + eid, O, Color_Red );
    m_plotter.REDRAW_VECTOR_AT( t_asciiString("ax_eid_") + eid, ax.Location(), ax.Direction().XYZ()*t, Color_Red );
  }

  /* ========================================================
   *  Revolve the thickness face to construct a bend feature.
   * ======================================================== */

  TopoDS_Face F_l;
  //
  TopoDS_Solid bendSolid = Utils::BuildRevolvedBlock(F_t, ax, alphaDeg, F_l);

  m_plotter.REDRAW_SHAPE( t_asciiString("bendSolid_eid_") + eid, bendSolid, Color_Red, 1. );
  m_plotter.REDRAW_SHAPE( t_asciiString("F_l_eid_") + eid, F_l, Color_Green, 1. );

  // Set the output argument.
  bend = bendSolid;

  // For a degenerated case (angle is 0 degrees), take the
  // original thickness face as `F_l`.
  if ( bend.IsNull() )
    F_l = F_t;

  /* ====================
   *  Make a flange wall.
   * ==================== */

  TopoDS_Solid wallSolid;
  //
  {
    Handle(Geom_Surface) surf = BRep_Tool::Surface(F_l);

    double uMin, uMax, vMin, vMax;
    BRepTools::UVBounds(F_l, uMin, uMax, vMin, vMax);

    double uMid = (uMin + uMax)*0.5;
    double vMid = (vMin + vMax)*0.5;

    gp_Pnt P;
    gp_Vec dS_dU, dS_dV;
    surf->D1(uMid, vMid, P, dS_dU, dS_dV);

    gp_Dir norm = dS_dU^dS_dV;

    if ( F_l.Orientation() == TopAbs_REVERSED )
      norm.Reverse();

    gp_Vec offset = norm.XYZ()*l;

    wallSolid = Utils::BuildExtrudedBlock(F_l, offset);
  }

  if ( !wallSolid.IsNull() )
    m_plotter.REDRAW_SHAPE( t_asciiString("wallSolid_eid_") + eid, wallSolid, Color_Green, 1. );

  // Set the output argument.
  wall = wallSolid;

  return true;
}

//-----------------------------------------------------------------------------

bool MakeEdgeFlange::Build(const int    eid,
                           const double alphaDeg,
                           const double l,
                           const double proximity)
{
  /* Construct feature solids. */

  TopoDS_Solid bendSolid, wallSolid;
  //
  this->BuildFeatureSolids(eid, alphaDeg, l, proximity, bendSolid, wallSolid);

  /* Fuse all solid bodies. */

  TopTools_ListOfShape args;
  //
  args.Append(m_baseShape);
  args.Append(bendSolid);
  args.Append(wallSolid);

  Handle(BRepTools_History) H;

  m_resultShape = asiAlgo_Utils::BooleanFuse(args, false, H);

  return true;
}

//-----------------------------------------------------------------------------

bool MakeEdgeFlange::TrimThickness(const int    eid,
                                   const double proximity)
{
  std::vector<TopoDS_Edge> trims;
  double                   t = 0;
  TopoDS_Face              F_t = this->computeThicknessFace(eid, proximity, t, trims);
  //
  if ( F_t.IsNull() )
    return false;

  if ( trims.size() != 2 )
    return false;

  TopTools_ListOfShape args;
  //
  args.Append(m_baseShape);
  args.Append(trims[0]);
  args.Append(trims[1]);
  //
  m_baseShape = asiAlgo_Utils::BooleanGeneralFuse(args, 0., false);

  if ( m_baseShape.ShapeType() == TopAbs_COMPOUND )
  {
    TopTools_IndexedMapOfShape solids;
    TopExp::MapShapes(m_baseShape, TopAbs_SOLID, solids);
    //
    if ( solids.Extent() != 1 )
      return false;

    m_baseShape = solids(1);
  }

  // Reconstruct AAG for the base shape.
  m_baseG = new asiAlgo_AAG(m_baseShape, true); // `allowSmooth` == true

  return true;
}

//-----------------------------------------------------------------------------

TopoDS_Face
  MakeEdgeFlange::computeThicknessFace(const int                 eid,
                                       const double              proximity,
                                       double&                   thickness,
                                       std::vector<TopoDS_Edge>& trims) const
{
  const TopTools_IndexedMapOfShape& allEdges = m_baseG->RequestMapOfEdges();
  //
  const TopoDS_Edge& E = TopoDS::Edge( allEdges.FindKey(eid) );

  /* ==========================================================
   *  Find an AAG arc that corresponds to the edge in question.
   * ========================================================== */

  std::optional<asiAlgo_AAG::t_arc> arc;
  bool                              isFound = false;

  // Find an arc attribute corresponding to the target edge.
  const asiAlgo_AAG::t_arc_attributes& arcAttrs = m_baseG->GetArcAttributes();
  //
  for ( asiAlgo_AAG::t_arc_attributes::Iterator ait(arcAttrs); ait.More(); ait.Next() )
  {
    const asiAlgo_AAG::t_arc_attr_set& attrSet = ait.Value();

    // We are inspecting the adjacency attribute.
    Handle(asiAlgo_FeatureAttrAdjacency)
      adjAttr = Handle(asiAlgo_FeatureAttrAdjacency)::DownCast(attrSet.AngleAttr);
    //
    if ( adjAttr.IsNull() )
      continue;

    const TColStd_PackedMapOfInteger& eids = adjAttr->GetEdgeIndices();
    //
    if ( eids.Contains(eid) )
    {
      isFound = true;
      arc     = ait.Key();
    }

    if ( isFound )
      break;
  }

  if ( !arc.has_value() )
    return TopoDS_Face(); // Cannot find an attribute.

  /* ================================================================
   *  Between the two faces `F1` and `F2` that meet at the specified
   *  edge, we now have to choose the right one.
   * ================================================================ */

  int fid_t = 0;

  // Probe thickness at each face.
  double t[2] = {0., 0.};
  std::vector<TopoDS_Edge> candidateTrims[2] = { {}, {} };
  std::vector<TopoDS_Edge> chosenTrims;
  //
  bool t_ok[2] = { this->probeThickness(arc->F1, E, proximity, t[0], candidateTrims[0]),
                   this->probeThickness(arc->F2, E, proximity, t[1], candidateTrims[1]) };

  if ( t_ok[0] && !t_ok[1] )
  {
    fid_t       = arc->F1;
    thickness   = t[0];
    chosenTrims = candidateTrims[0];
  }
  else if ( !t_ok[0] && t_ok[1] )
  {
    fid_t       = arc->F2;
    thickness   = t[1];
    chosenTrims = candidateTrims[1];
  }
  else if ( t_ok[0] && t_ok[1] )
  {
    if ( t[0] < t[1] )
    {
      fid_t       = arc->F1;
      thickness   = t[0];
      chosenTrims = candidateTrims[0];
    }
    else
    {
      fid_t       = arc->F2;
      thickness   = t[1];
      chosenTrims = candidateTrims[1];
    }
  }
  else
  {
    return TopoDS_Face(); // No probe is positive.
  }

  if ( !m_plotter.Access().IsNull() )
  {
    for ( size_t k = 0; k < chosenTrims.size(); ++k )
    {
      t_asciiString trimName("trim_");
      trimName += fid_t;
      trimName += "_";
      trimName += (int) (k);

      m_plotter.REDRAW_SHAPE( trimName,
                              chosenTrims[k],
                              Color_Red );
    }
  }

  trims = chosenTrims;

  return m_baseG->GetFace(fid_t);
}

//-----------------------------------------------------------------------------

bool MakeEdgeFlange::probeThickness(const int                 fid,
                                    const TopoDS_Edge&        E,
                                    const double              proximity,
                                    double&                   t,
                                    std::vector<TopoDS_Edge>& trims) const
{
  const TopoDS_Face& face = m_baseG->GetFace(fid);
  //
  if ( !asiAlgo_Utils::IsPlanar(face, false) )
    return false; // Limited with planar cases as of now.

  BRepAdaptor_Surface bas(face, false);

  // Find parameters of the edge's pcurve.
  double E_f, E_l;
  Handle(Geom2d_Curve)
    E_c2d = BRep_Tool::CurveOnSurface(E, face, E_f, E_l);

  // We are concerned with straight edges.
  gp_Lin2d E_pcuLin;
  //
  if ( !asiAlgo_Utils::IsStraightPCurve(E_c2d, E_pcuLin, true) )
    return false;

  std::vector<double> probeParams;

  if ( Abs(proximity) < Precision::Confusion() )
  {
    // Probe a midpoint.
    probeParams.push_back( (E_f + E_l)*0.5 );
  }
  else
  {
    probeParams.push_back( E_f + proximity );
    probeParams.push_back( E_l - proximity );
  }

  double maxThickness = -DBL_MAX;

  for ( size_t k = 0; k < probeParams.size(); ++k )
  {
    gp_Pnt2d E_Pk;
    gp_Vec2d E_Vk;
    //
    E_c2d->D1(probeParams[k], E_Pk, E_Vk);

    // Normal vector is perpendicular to `Vk`, so we can take the coordinates of `Vk` swapped
    // and one component inverted. This could be another "tip of the week".
    gp_Dir2d E_Nk( E_Vk.Y(), -E_Vk.X() );

    // Construct a line to be used for computing intersections.
    gp_Lin2d ray(E_Pk, E_Nk);
    //
    Handle(Geom2d_TrimmedCurve)
      rayCurve = new Geom2d_TrimmedCurve(new Geom2d_Line(E_Pk, E_Nk),
                                        -MaxPossibleThickness,
                                         MaxPossibleThickness);
    //
    /*if ( !m_plotter.Access().IsNull() )
    {
      t_asciiString linkName("rayCurve_");
      linkName += fid;

      m_plotter.REDRAW_CURVE2D( linkName,
                                new Geom2d_TrimmedCurve(new Geom2d_Line(E_Pm, E_Nm), 0., MaxPossibleThickness),
                                Color_White );
    }*/

    // Find intersections.
    std::vector<gp_XY> ipts; // Intersection points.
    //
    for ( TopExp_Explorer eexp(face, TopAbs_EDGE); eexp.More(); eexp.Next() )
    {
      const TopoDS_Edge& edge = TopoDS::Edge( eexp.Current() );
      //
      if ( edge.IsPartner(E) )
        continue; // Skip the seed edge from iteration.

      double f, l;
      Handle(Geom2d_Curve)
        c2d = BRep_Tool::CurveOnSurface(edge, face, f, l);

      Geom2dAPI_InterCurveCurve intCC(rayCurve, c2d);

      for ( int isol = 1; isol <= intCC.NbPoints(); ++isol )
      {
        const gp_XY ipt = intCC.Point(isol).Coord();
        //
        ipts.push_back(ipt);

        //if ( !m_plotter.Access().IsNull() )
        //{
        //  t_asciiString isolName("isol_");
        //  isolName += fid;
        //  //
        //  m_plotter.DRAW_POINT(ipt, Color_Red, isolName);
        //}
      }
    }

    if ( ipts.empty() )
      return false;

    // Choose the max distance as a probed thickness to return.
    for ( const auto& ipt : ipts )
    {
      const double d = ( ipt - E_Pk.XY() ).Modulus();
      //
      if ( d > maxThickness )
      {
        maxThickness = d;
      }
    }

    // Make a trim.
    if ( Abs(proximity) > Precision::Confusion() )
    {
      BRepBuilderAPI_MakeEdge mkEdge( bas.Value( E_Pk.X(), E_Pk.Y() ),
                                      bas.Value( ipts[0].X(), ipts[0].Y() ) );
      //
      const TopoDS_Edge& trim = mkEdge.Edge();
      //
      trims.push_back(trim);
    }
  }

  // Set the thickness to return.
  t = maxThickness;

  return true;
}
