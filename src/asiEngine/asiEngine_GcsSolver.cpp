//-----------------------------------------------------------------------------
// Created on: 03 July 2026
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
#include "asiEngine_GcsSolver.h"

// asiData includes
#include <asiData_GcsArcNode.h>
#include <asiData_GcsConstraintNode.h>
#include <asiData_GcsElemsNode.h>
#include <asiData_GcsLineNode.h>

// Standard includes (must precede the PlaneGCS headers, which use std::count_if).
#include <algorithm>

// asiAlgo includes (PlaneGCS)
#include <asiAlgo_Gcs.h>
#include <asiAlgo_GcsGeo.h>
#include <asiAlgo_GcsUtils.h>

// OpenCascade includes
#include <gp_XY.hxx>

// Standard includes
#include <cmath>
#include <map>
#include <optional>
#include <vector>

namespace
{
  static const double PI2 = 2.0*3.14159265358979323846;

  //! Normalizes an angle into the CCW range [0, 2*pi).
  double norm2pi(double a)
  {
    while ( a <  0.0 ) a += PI2;
    while ( a >= PI2 ) a -= PI2;
    return a;
  }

  //! Circumcircle of three planar points. Returns false if (nearly) collinear.
  bool circumcircle(const gp_XY& a, const gp_XY& b, const gp_XY& c,
                    gp_XY& center, double& radius)
  {
    const double ax = a.X(), ay = a.Y();
    const double bx = b.X(), by = b.Y();
    const double cx = c.X(), cy = c.Y();
    //
    const double d = 2.0*( ax*(by - cy) + bx*(cy - ay) + cx*(ay - by) );
    //
    if ( std::fabs(d) < 1.0e-12 )
      return false;

    const double a2 = ax*ax + ay*ay;
    const double b2 = bx*bx + by*by;
    const double c2 = cx*cx + cy*cy;
    //
    const double ux = ( a2*(by - cy) + b2*(cy - ay) + c2*(ay - by) ) / d;
    const double uy = ( a2*(cx - bx) + b2*(ax - cx) + c2*(bx - ax) ) / d;
    //
    center.SetCoord(ux, uy);
    radius = (a - center).Modulus();
    return true;
  }

  //! Write-back record for a line.
  struct t_lineRec
  {
    Handle(asiData_GcsLineNode) node;
    double *x1, *y1, *x2, *y2;
  };

  //! Write-back record for an arc. The gcs Arc is stored CCW; `swapped` tells
  //! whether the gcs start/end were flipped w.r.t. the Node's start/end so that
  //! the CCW sweep passes through the Node's mid point.
  struct t_arcRec
  {
    Handle(asiData_GcsArcNode) node;
    double *cx, *cy, *rad, *a0, *a1;
    double *gsx, *gsy, *gex, *gey; //!< gcs start/end coordinates.
    bool    swapped;
  };

  //! Arc geometry lookup record (for resolving points of constraints).
  struct t_arcGeo
  {
    gcs::Arc* arc;
    bool      swapped;
  };
}

//-----------------------------------------------------------------------------

asiEngine_GcsSolver::asiEngine_GcsSolver(const Handle(asiEngine_Model)& model,
                                         ActAPI_ProgressEntry           progress,
                                         ActAPI_PlotterEntry            plotter)
: asiEngine_Base(model, progress, plotter)
{}

//-----------------------------------------------------------------------------

bool asiEngine_GcsSolver::Solve(const Handle(asiData_GcsSketchNode)& sketch)
{
  if ( sketch.IsNull() )
    return false;

  gcs::System sys(m_progress, m_plotter);

  // Owned parameter storage. Each unknown is an individually heap-allocated
  // double so the vector may grow without invalidating the raw pointers held
  // by the gcs geometry/constraints.
  std::vector<double*> params;
  //
  auto P = [&params](const double v) -> double*
  {
    double* p = new double(v);
    params.push_back(p);
    return p;
  };

  std::vector<gcs::Line*> lineGeoms;
  std::vector<gcs::Arc*>  arcGeoms;
  std::vector<t_lineRec>  lineRecs;
  std::vector<t_arcRec>   arcRecs;
  //
  std::map<TCollection_AsciiString, gcs::Line*> lineByNode;
  std::map<TCollection_AsciiString, t_arcGeo>   arcByNode;

  /* ============================================================
   *  1. Build gcs geometry from the sketch's "Elements" group.
   * ============================================================ */

  Handle(ActAPI_INode)
    elemsNode = sketch->GetChildNode(asiData_GcsSketchNode::Child_Elements);
  //
  if ( !elemsNode.IsNull() )
  {
    for ( Handle(ActAPI_IChildIterator) cit = elemsNode->GetChildIterator(); cit->More(); cit->Next() )
    {
      Handle(ActAPI_INode) N = cit->Value();
      //
      if ( N.IsNull() || !N->IsWellFormed() )
        continue;

      if ( N->IsInstance( STANDARD_TYPE(asiData_GcsLineNode) ) )
      {
        Handle(asiData_GcsLineNode) ln = Handle(asiData_GcsLineNode)::DownCast(N);
        //
        std::optional<gp_XY> p1 = ln->GetPoint1();
        std::optional<gp_XY> p2 = ln->GetPoint2();
        //
        if ( !p1.has_value() || !p2.has_value() )
          continue;

        gcs::Line* g = new gcs::Line;
        //
        t_lineRec rec;
        rec.node = ln;
        rec.x1 = P( p1->X() ); rec.y1 = P( p1->Y() );
        rec.x2 = P( p2->X() ); rec.y2 = P( p2->Y() );
        //
        g->p1 = gcs::Point(rec.x1, rec.y1);
        g->p2 = gcs::Point(rec.x2, rec.y2);
        //
        lineGeoms.push_back(g);
        lineRecs.push_back(rec);
        lineByNode[ N->GetId() ] = g;
      }
      else if ( N->IsInstance( STANDARD_TYPE(asiData_GcsArcNode) ) )
      {
        Handle(asiData_GcsArcNode) an = Handle(asiData_GcsArcNode)::DownCast(N);
        //
        std::optional<gp_XY> s = an->GetStart();
        std::optional<gp_XY> e = an->GetEnd();
        std::optional<gp_XY> m = an->GetMid();
        //
        if ( !s.has_value() || !e.has_value() || !m.has_value() )
          continue;

        gp_XY  center;
        double radius = 0.;
        //
        if ( !circumcircle(*s, *m, *e, center, radius) )
        {
          m_progress.SendLogMessage(LogWarn(Normal) << "Skipping a (near-)degenerate arc.");
          continue;
        }

        // Orient the gcs arc CCW so that its sweep passes through the Node's
        // mid point (PlaneGCS arcs run CCW from startAngle to endAngle).
        const double as = std::atan2( s->Y() - center.Y(), s->X() - center.X() );
        const double ae = std::atan2( e->Y() - center.Y(), e->X() - center.X() );
        const double am = std::atan2( m->Y() - center.Y(), m->X() - center.X() );
        //
        const bool swapped = ( norm2pi(am - as) > norm2pi(ae - as) );
        //
        const gp_XY  gStart = swapped ? *e : *s;
        const gp_XY  gEnd   = swapped ? *s : *e;
        const double A0     = swapped ? ae : as;
        const double A1     = swapped ? as : ae;

        gcs::Arc* g = new gcs::Arc;
        //
        t_arcRec rec;
        rec.node    = an;
        rec.swapped = swapped;
        rec.cx  = P( center.X() ); rec.cy = P( center.Y() );
        rec.rad = P( radius );
        rec.a0  = P( A0 ); rec.a1 = P( A1 );
        rec.gsx = P( gStart.X() ); rec.gsy = P( gStart.Y() );
        rec.gex = P( gEnd.X() );   rec.gey = P( gEnd.Y() );
        //
        g->center     = gcs::Point(rec.cx, rec.cy);
        g->rad        = rec.rad;
        g->startAngle = rec.a0;
        g->endAngle   = rec.a1;
        g->start      = gcs::Point(rec.gsx, rec.gsy);
        g->end        = gcs::Point(rec.gex, rec.gey);

        // Keep start/end consistent with center/rad/angles while solving.
        sys.addConstraintArcRules(*g);

        arcGeoms.push_back(g);
        arcRecs.push_back(rec);
        //
        t_arcGeo ag; ag.arc = g; ag.swapped = swapped;
        arcByNode[ N->GetId() ] = ag;
      }
      // else: unsupported element type -> silently skipped for now.
    }
  }

  /* ==============================================================
   *  2. Build gcs constraints from the "Constraints" group.
   * ============================================================== */

  // Resolves a (node id, point selector) pair to the corresponding gcs::Point
  // held by the built geometry (accounting for the arc CCW swap).
  auto resolvePoint =
    [&lineByNode, &arcByNode](const TCollection_AsciiString& id, const int pos) -> gcs::Point*
  {
    std::map<TCollection_AsciiString, gcs::Line*>::iterator lit = lineByNode.find(id);
    //
    if ( lit != lineByNode.end() )
    {
      gcs::Line* g = lit->second;
      //
      if ( pos == asiData_GcsConstraintNode::PointPos_Start ) return &g->p1;
      if ( pos == asiData_GcsConstraintNode::PointPos_End )   return &g->p2;
      return nullptr;
    }

    std::map<TCollection_AsciiString, t_arcGeo>::iterator ait = arcByNode.find(id);
    //
    if ( ait != arcByNode.end() )
    {
      gcs::Arc*  g  = ait->second.arc;
      const bool sw = ait->second.swapped;
      //
      if ( pos == asiData_GcsConstraintNode::PointPos_Center ) return &g->center;
      if ( pos == asiData_GcsConstraintNode::PointPos_Start )  return sw ? &g->end : &g->start;
      if ( pos == asiData_GcsConstraintNode::PointPos_End )    return sw ? &g->start : &g->end;
      return nullptr;
    }

    return nullptr;
  };

  int numConstraints = 0;
  //
  Handle(ActAPI_INode)
    constrNode = sketch->GetChildNode(asiData_GcsSketchNode::Child_Constraints);
  //
  if ( !constrNode.IsNull() )
  {
    for ( Handle(ActAPI_IChildIterator) cit = constrNode->GetChildIterator(); cit->More(); cit->Next() )
    {
      Handle(asiData_GcsConstraintNode)
        c = Handle(asiData_GcsConstraintNode)::DownCast( cit->Value() );
      //
      if ( c.IsNull() || !c->IsWellFormed() )
        continue;

      const int type = c->GetConstraintType();

      Handle(ActAPI_HNodeList) refs;
      c->GetRefs(refs);
      //
      if ( refs.IsNull() )
        continue;

      if ( type == asiData_GcsConstraintNode::ConstraintType_Tangent )
      {
        gcs::Line* line = nullptr;
        gcs::Arc*  arc  = nullptr;
        //
        for ( ActAPI_HNodeList::Iterator rit(*refs); rit.More(); rit.Next() )
        {
          const Handle(ActAPI_INode)& R = rit.Value();
          //
          if ( R.IsNull() )
            continue;

          std::map<TCollection_AsciiString, gcs::Line*>::iterator lit = lineByNode.find( R->GetId() );
          if ( lit != lineByNode.end() ) line = lit->second;
          //
          std::map<TCollection_AsciiString, t_arcGeo>::iterator ait = arcByNode.find( R->GetId() );
          if ( ait != arcByNode.end() ) arc = ait->second.arc;
        }
        //
        if ( line && arc )
        {
          sys.addConstraintTangent(*line, *arc);
          numConstraints++;
        }
        else
          m_progress.SendLogMessage(LogWarn(Normal) << "A tangency constraint does not resolve "
                                                       "to one line and one arc (skipped).");
      }
      else if ( type == asiData_GcsConstraintNode::ConstraintType_Coincident )
      {
        // Resolve two element points and make them coincident.
        std::vector<Handle(ActAPI_INode)> rnodes;
        //
        for ( ActAPI_HNodeList::Iterator rit(*refs); rit.More(); rit.Next() )
          if ( !rit.Value().IsNull() )
            rnodes.push_back( rit.Value() );

        std::vector<int> pos;
        c->GetPointPositions(pos);

        if ( (rnodes.size() == 2) && (pos.size() == 2) )
        {
          gcs::Point* pA = resolvePoint( rnodes[0]->GetId(), pos[0] );
          gcs::Point* pB = resolvePoint( rnodes[1]->GetId(), pos[1] );
          //
          if ( pA && pB )
          {
            sys.addConstraintP2PCoincident(*pA, *pB);
            numConstraints++;
          }
          else
            m_progress.SendLogMessage(LogWarn(Normal) << "A coincidence constraint does not "
                                                         "resolve to two element points (skipped).");
        }
        else
          m_progress.SendLogMessage(LogWarn(Normal) << "A coincidence constraint needs two "
                                                       "references with point selectors (skipped).");
      }
      else
        m_progress.SendLogMessage(LogWarn(Normal) << "Unsupported constraint type %1 (skipped)." << type);
    }
  }

  /* ================
   *  3. Solve (2D).
   * ================ */

  bool converged = true;
  //
  if ( numConstraints == 0 )
  {
    m_progress.SendLogMessage(LogWarn(Normal) << "No supported constraints to solve.");
  }
  else
  {
    const int status = sys.solve(params);
    //
    converged = (status == gcs::Success) || (status == gcs::Converged);

    if ( converged )
    {
      sys.applySolution();

      /* ==================================================
       *  4. Write the solved geometry back into the Nodes.
       * ================================================== */

      for ( size_t i = 0; i < lineRecs.size(); ++i )
      {
        const t_lineRec& r = lineRecs[i];
        r.node->SetPoint1( gp_XY(*r.x1, *r.y1) );
        r.node->SetPoint2( gp_XY(*r.x2, *r.y2) );
      }
      //
      for ( size_t i = 0; i < arcRecs.size(); ++i )
      {
        const t_arcRec& r = arcRecs[i];
        //
        const gp_XY  center(*r.cx, *r.cy);
        const double radius = *r.rad;

        // Recover the Node's original start/end labeling.
        const gp_XY oStart = r.swapped ? gp_XY(*r.gex, *r.gey) : gp_XY(*r.gsx, *r.gsy);
        const gp_XY oEnd   = r.swapped ? gp_XY(*r.gsx, *r.gsy) : gp_XY(*r.gex, *r.gey);

        // Mid point at the CCW mid-angle of the (solved) arc.
        const double amid = *r.a0 + 0.5*norm2pi(*r.a1 - *r.a0);
        const gp_XY  oMid( center.X() + radius*std::cos(amid),
                           center.Y() + radius*std::sin(amid) );

        r.node->SetStart(oStart);
        r.node->SetEnd(oEnd);
        r.node->SetMid(oMid);
      }

      m_progress.SendLogMessage(LogInfo(Normal) << "Sketch solved: %1 constraint(s), solver status %2."
                                                << numConstraints << status);
    }
    else
      m_progress.SendLogMessage(LogErr(Normal) << "Constraint solver failed (status %1)." << status);
  }

  /* ============
   *  5. Cleanup.
   * ============ */

  // NB: do NOT call sys.clear() here. gcs::System::clear() deletes the
  // constraints but does not empty its internal list, and the System
  // destructor calls clear() again -- an explicit call would double-free.
  // The constraint destructors do not dereference our params/geometry, so it
  // is safe to release them now; the System is torn down when it goes out of
  // scope.
  for ( size_t i = 0; i < lineGeoms.size(); ++i ) delete lineGeoms[i];
  for ( size_t i = 0; i < arcGeoms.size();  ++i ) delete arcGeoms[i];
  for ( size_t i = 0; i < params.size();    ++i ) delete params[i];

  return converged;
}
