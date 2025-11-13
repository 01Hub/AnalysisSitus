//-----------------------------------------------------------------------------
// Created on: 24 June 2023
//-----------------------------------------------------------------------------
// Copyright (c) 2023-present, Sergey Kiselev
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
#include <asiAlgo_SegmentsInfoExtractor.h>

// asiAlgo includes
#include <asiAlgo_AAG.h>
#include <asiAlgo_BuildMinAreaRect.h>
#include <asiAlgo_CheckVertexVexity.h>
#include <asiAlgo_FeatureAngleType.h>
#include <asiAlgo_Utils.h>

// OCCT includes
#include <BOPAlgo_Tools.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <BRepGProp.hxx>
#include <BRepTools_WireExplorer.hxx>
#include <Geom_Curve.hxx>
#include <GProp_GProps.hxx>
#include <ShapeExtend_WireData.hxx>
#include <TopExp_Explorer.hxx>

//-----------------------------------------------------------------------------

namespace
{
  //! Checks if the passed `segments` belongs to the `boundingWire` contour
  //! using the `pmcTol` value as a point membership tolerance.
  bool IsOnContour(const asiAlgo_SegmentsInfo& segment,
                   const TopoDS_Wire&          boundingWire,
                   const double                pmcTol)
  {
    Handle(Geom_Line) segmentLine;
    //
    if ( !asiAlgo_Utils::IsStraight(segment.edge, segmentLine) )
      return false;

    // Loop over the wire edges.
    for ( BRepTools_WireExplorer wexp(boundingWire); wexp.More(); wexp.Next() )
    {
      const TopoDS_Edge& wireLinkEdge = wexp.Current();

      Handle(Geom_Line) wireLink;
      //
      asiAlgo_Utils::IsStraight(wireLinkEdge, wireLink);

      // Check the distance to a probe point over a segment.
      const double d = wireLink->Lin().Distance(segment.midPnt);
      //
      if ( d > pmcTol )
      {
        continue;
      }

      // Check direction.
      if ( !wireLink->Lin().Direction().IsParallel( segmentLine->Lin().Direction(),
                                                    1.*M_PI/180. ) )
      {
        continue;
      }

      // If here, then we found a link on a wire that is parallel to the segment.
      return true;
    }

    return false;
  }

  //! Checks if the passed chains are smoothly connected to each other.
  bool AreSmoothlyConnected(const asiAlgo_SegmentsInfoVec& chain1,
                            const asiAlgo_SegmentsInfoVec& chain2)
  {
    bool haveCommonSegment = false;
    std::pair<asiAlgo_SegmentsInfo, asiAlgo_SegmentsInfo> adj;

    for ( const auto& seg1 : chain1 )
    {
      if ( !seg1.nextSegment.has_value() )
        continue;

      for ( const auto& seg2 : chain2 )
      {
        if ( *(seg1.nextSegment) == seg2.id )
        {
          haveCommonSegment = true;
          adj.first  = seg1;
          adj.second = seg2;
          break;
        }
      }

      if ( haveCommonSegment )
        break;
    }

    if ( !haveCommonSegment )
    {
      for ( const auto& seg2 : chain2 )
      {
        if ( !seg2.nextSegment.has_value() )
          continue;

        for ( const auto& seg1 : chain1 )
        {
          if ( *(seg2.nextSegment) == seg1.id )
          {
            haveCommonSegment = true;
            adj.first  = seg2;
            adj.second = seg1;
            break;
          }
        }

        if ( haveCommonSegment )
          break;
      }
    }

    if ( !haveCommonSegment )
      return false;

    if ( Abs(*(adj.first.turningAngleToNextSegment) - 180.) < 0.1 )
      return true;

    return false;
  }
}

//-----------------------------------------------------------------------------

void asiAlgo_SegmentsInfoExtractor::ExtractConnected(const asiAlgo_SegmentsInfoVec&        segments,
                                                     std::vector<asiAlgo_SegmentsInfoVec>& chains)
{
  // Collect connected chains.
  size_t startIdx = 0;
  bool   stop     = false;
  //
  do
  {
    asiAlgo_SegmentsInfoVec nextChain;
    size_t i = startIdx;
    std::set<size_t> visited;

    nextChain.push_back(segments[startIdx]);
    visited.insert(segments[startIdx].id);

    for ( ; i < segments.size() - 1; ++i )
    {
      // ID to the next segment continues chain.
      if ( !segments[i].nextSegment.has_value() ||
            visited.find(*segments[i].nextSegment) != visited.end() )
      {
        startIdx = i + 1;
        break;
      }

      nextChain.push_back(segments[i + 1]);
      visited.insert(segments[i + 1].id);
    }

    chains.push_back(nextChain);

    if ( i >= segments.size() - 1 )
      stop = true;
  }
  while ( !stop );
}

//-----------------------------------------------------------------------------

bool asiAlgo_SegmentsInfoExtractor::ExtractSmooth(const asiAlgo_SegmentsInfoVec&        segments,
                                                  std::vector<asiAlgo_SegmentsInfoVec>& chains)
{
  // Collect smooth chains.
  size_t startIdx = 0;
  bool   stop     = false;
  //
  do
  {
    asiAlgo_SegmentsInfoVec nextChain;
    size_t i = startIdx;

    nextChain.push_back(segments[startIdx]);

    for ( ; i < segments.size() - 1; ++i )
    {
      // Smooth connection continues chain.
      if ( !segments[i].turningAngleToNextSegment.has_value() )
        return false;
      //
      if ( Abs(*(segments[i].turningAngleToNextSegment) - 180.) < 0.1 )
      {
        nextChain.push_back(segments[i + 1]);
      }
      else
      {
        startIdx = i + 1;
        break;
      }
    }

    chains.push_back(nextChain);

    if ( i >= segments.size() - 1 )
      stop = true;
  }
  while ( !stop );

  // Merge the last and the first chains if they are smoothly connected.
  if ( chains.size() > 1 )
  {
    const asiAlgo_SegmentsInfoVec& firstChain = chains[0];
    const asiAlgo_SegmentsInfoVec& lastChain  = chains[chains.size() - 1];

    if ( ::AreSmoothlyConnected(firstChain, lastChain) )
    {
      for ( const auto& seg : lastChain )
        chains[0].push_back(seg);

      chains.pop_back();
    }
  }

  return true;
}

//-----------------------------------------------------------------------------

bool asiAlgo_SegmentsInfoExtractor::ExtractBoundingRect(asiAlgo_SegmentsInfoVec&  segments,
                                                        const Handle(Geom_Plane)& refPlane,
                                                        const double              pmcTol,
                                                        ActAPI_ProgressEntry      progress,
                                                        ActAPI_PlotterEntry       plotter)
{
  const gp_Ax3& planeAx = refPlane->Position();
  gp_Ax3        xoy( gp::Origin(), gp::DZ(), gp::DX() );

  gp_Trsf T = asiAlgo_Utils::GetAlignmentTrsf(xoy, planeAx);

  // Collect points over the segments.
  std::vector<gp_Pnt> pts;
  //
  for ( const auto& seg : segments )
  {
    TopoDS_Vertex Vx[2];
    TopExp::Vertices(seg.edge, Vx[0], Vx[1]);

    pts.push_back( BRep_Tool::Pnt(Vx[0]).Transformed(T) );
    pts.push_back( seg.midPnt.Transformed(T) );
    pts.push_back( BRep_Tool::Pnt(Vx[1]).Transformed(T) );
  }

  //plotter.DRAW_POINTS(pts, Color_Red, "refPoints");

  // Compute min rectangle.
  asiAlgo_BuildMinAreaRect::BoundingBox bbox;
  TopoDS_Wire                           bboxWire;
  //
  if ( !asiAlgo_BuildMinAreaRect::Calculate(pts,
                                            bbox,
                                            bboxWire,
                                            Precision::Angular(),
                                            nullptr,
                                            nullptr) )
  {
    return false;
  }

  TopoDS_Wire boundingWire = TopoDS::Wire( bboxWire.Moved( T.Inverted() ) );

  // Classify segments w.r.t. the bounding contour to check which
  // segments belong to the border.
  for ( auto& seg : segments )
  {
    seg.isOnBorder = ::IsOnContour(seg, boundingWire, pmcTol);

    if ( *(seg.isOnBorder) )
      plotter.DRAW_SHAPE(seg.edge, Color_Red, 1., true, "boundarySegment");
  }

  //plotter.DRAW_SHAPE(bboxWire, Color_Red, "bboxWireXOY");
  plotter.REDRAW_SHAPE("bboxWire", boundingWire, Color_Yellow);

  if ( !progress.Access().IsNull() )
  {
    std::stringstream msg;

    TopTools_IndexedMapOfShape wireVertices;
    TopExp::MapShapes(boundingWire, TopAbs_VERTEX, wireVertices);
    //
    for ( int vid = 1; vid <= wireVertices.Extent(); ++vid )
    {
      gp_Pnt P = BRep_Tool::Pnt( TopoDS::Vertex( wireVertices(vid) ) );

      msg << "set P" << vid << "x " << P.X() << "\n";
      msg << "set P" << vid << "y " << P.Y() << "\n";
      msg << "set P" << vid << "z " << P.Z() << "\n";
    }
    //
    progress.SendLogMessage( LogInfo(Normal) << "\n%1" << msg.str() );
  }

  return true;
}

//-----------------------------------------------------------------------------

asiAlgo_SegmentsInfoExtractor::asiAlgo_SegmentsInfoExtractor(ActAPI_ProgressEntry progress,
                                                             ActAPI_PlotterEntry  plotter)
  : ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

bool asiAlgo_SegmentsInfoExtractor::Perform(const TopoDS_Wire&       wire,
                                            asiAlgo_SegmentsInfoVec& segmentsInfoVec)
{
  // Build a temporary face for the input wire.
  TopoDS_Shape face;

  if ( !BOPAlgo_Tools::WiresToFaces( wire, face, Precision::Confusion() ) )
  {
    m_progress.SendLogMessage(LogErr(Normal) << "Failed to build the face for the passed wire to extract it's segments information.");

    return false;
  }

  TopTools_IndexedMapOfShape faces;
  TopExp::MapShapes( face, TopAbs_FACE, faces );

  if ( faces.Extent() != 1 )
  {
    return false;
  }

  return Perform( TopoDS::Face( faces.FindKey(1) ), segmentsInfoVec );
}

//-----------------------------------------------------------------------------

bool asiAlgo_SegmentsInfoExtractor::Perform(const TopoDS_Face&       face,
                                            asiAlgo_SegmentsInfoVec& segmentsInfoVec)
{
  // Prepare AAG.
  Handle(asiAlgo_AAG) G = new asiAlgo_AAG( face, false );

  // Extract vertices vexity.
  asiAlgo_CheckVertexVexity::t_vexityMap vexity;

  asiAlgo_CheckVertexVexity algo( G, m_progress, nullptr );

  algo.CheckContours( 1, vexity );

  // Transfer results to segments information data structures.
  for ( TopExp_Explorer wexp( face, TopAbs_WIRE ); wexp.More(); wexp.Next() )
  {
    const TopoDS_Wire&                 W  = TopoDS::Wire( wexp.Current() );
    const Handle(ShapeExtend_WireData) WD = new ShapeExtend_WireData(W);
    const int                          ne = WD->NbEdges();

    // Edge by edge.
    for ( int eid = 1; eid <= ne; ++eid )
    {
      // Get consecutive edges.
      const int nextSegmentId = eid == ne ? 1 : eid + 1;

      const TopoDS_Edge& E1 = WD->Edge(eid);
      const TopoDS_Edge& E2 = WD->Edge(nextSegmentId);

      bool isSingleSegment = WD->NbEdges() == 1;

      // Get curve.
      double U1 = 0., U2 = 0.;
      Handle(Geom_Curve) curve = BRep_Tool::Curve( E1, U1, U2 );

      if ( curve.IsNull() )
        continue;

      // Get edge length.
      GProp_GProps nvsProps;
      BRepGProp::LinearProperties( E1, nvsProps );

      const double length = nvsProps.Mass();

      asiAlgo_SegmentsInfo info( eid, asiAlgo_Utils::CurveName( curve ), length < Precision::Confusion() ? 0. : length );

      // Get middle point.
      curve->D0( ( U1 + U2 ) * 0.5, info.midPnt );

      // Set edge.
      info.edge = E1;

      // Handle circular curves.
      {
        gp_Circ circ;

        if ( asiAlgo_Utils::IsCircular( curve, circ ) )
        {
          info.radius = circ.Radius();
          info.angle  = ( U2 - U1 ) / M_PI * 180.0;
        }
      }

      // Get angle to the next segment if any.
      if ( !isSingleSegment )
      {
        info.nextSegment = nextSegmentId;

        TopoDS_Vertex commonVertex = asiAlgo_Utils::GetCommonVertex( E1, E2 );

        if ( vexity.IsBound( commonVertex ) )
        {
          info.turningAngleToNextSegment    = ( vexity.Find( commonVertex ).angRad / M_PI ) * 180.0;
          info.connectionPointToNextSegment = BRep_Tool::Pnt( commonVertex );
        }
        else
        {
          m_progress.SendLogMessage( LogWarn(Normal) << "Could not find a common vertex for the pair of connected segments '%1' and '%2'."
                                                     << eid << nextSegmentId );
        }
      }

      segmentsInfoVec.push_back( info );
    }
  }

  return true;
}
