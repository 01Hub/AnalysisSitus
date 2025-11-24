//-----------------------------------------------------------------------------
// Created on: 14 November 2025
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
#include "asiAlgo_CollectSolids.h"

// asiAlgo includes
#include "asiAlgo_AAG.h"
#include "asiAlgo_FeatureAttrAdjacency.h"
#include "asiAlgo_Utils.h"

// OpenCascade includes
#include <BRep_Builder.hxx>

//-----------------------------------------------------------------------------

asiAlgo_CollectSolids::asiAlgo_CollectSolids(ActAPI_ProgressEntry progress,
                                             ActAPI_PlotterEntry  plotter)
: ActAPI_IAlgorithm(progress, plotter)
{}

//-----------------------------------------------------------------------------

void asiAlgo_CollectSolids::operator()(const TopoDS_Shape&         partition,
                                       asiAlgo_IndexedMapOfTShape& solids) const
{
  // Find nonmanifold-vs-manifold faces.
  asiAlgo_IndexedMapOfTShape nmFaces, mFaces;
  asiAlgo_Utils::FindNonmanifoldFaces(partition, nmFaces, mFaces);

  Handle(asiAlgo_AAG) G = new asiAlgo_AAG(partition, true);

  // Collect all edges and their owner faces.
  const asiAlgo_IndexedDataMapOfTShapeListOfShape& EFs = G->RequestTMapOfEdgesFaces();

  asiAlgo_Feature processed;

  // Start from manifold faces and collect neighbors
  // through manifold edges.
  for ( int k = 1; k <= mFaces.Extent(); ++k )
  {
    const TopoDS_Face& face = TopoDS::Face( mFaces(k) );
    const int          fid  = G->GetFaceId(face);
    //
    if ( processed.Contains(fid) )
      continue;

    asiAlgo_Feature locallyProcessed;
    this->recurse(fid, G, nmFaces, mFaces, EFs, locallyProcessed);
    //
    if ( !m_plotter.Access().IsNull() )
    {
      BRep_Builder bbuilder;
      TopoDS_Compound cell;
      bbuilder.MakeCompound(cell);
      //
      for ( asiAlgo_Feature::Iterator lit(locallyProcessed); lit.More(); lit.Next() )
      {
        bbuilder.Add( cell, G->GetFace( lit.Key() ) );
      }
      //
      m_plotter.DRAW_SHAPE(cell, "cell");
    }

    processed.Unite(locallyProcessed);
  }
}

//-----------------------------------------------------------------------------

void asiAlgo_CollectSolids::recurse(const int                                        seed,
                                    const Handle(asiAlgo_AAG)&                       aag,
                                    const asiAlgo_IndexedMapOfTShape&                nmFaces,
                                    const asiAlgo_IndexedMapOfTShape&                mFaces,
                                    const asiAlgo_IndexedDataMapOfTShapeListOfShape& EFs,
                                    asiAlgo_Feature&                                 processed) const
{
  processed.Add(seed);

  // Take 1-level ring around the passed seed face and proceed from
  // each direct neighbor recursively while not letting through
  // nonmanifoldities (barrier faces and edges).
  const asiAlgo_Feature& nids = aag->GetNeighbors(seed);
  //
  for ( asiAlgo_Feature::Iterator nit(nids); nit.More(); nit.Next() )
  {
    const int          nid   = nit.Key();
    const TopoDS_Face& nface = aag->GetFace(nid);
    //
    if ( processed.Contains(nid) )
      continue; // We've already been there, so let's not go again.
    //
    if ( nmFaces.Contains(nface) )
      continue; // Skip non-manifold barriers.

    asiAlgo_AAG::t_arc arc(seed, nid);

    // Connecting edges.
    Handle(asiAlgo_FeatureAttrAdjacency)
      adjacencyEdges = aag->ATTR_ARC<asiAlgo_FeatureAttrAdjacency>(arc);
    //
    TopTools_IndexedMapOfShape edges;
    adjacencyEdges->GetEdges(edges);

    // Check if this relation is manifold.
    bool isManifoldEdge = true;
    //
    for ( int eid = 1; eid <= edges.Extent(); ++eid )
    {
      if ( EFs.FindFromKey( edges(eid) ).Extent() > 2 )
      {
        isManifoldEdge = false;
        break;
      }
    }

    // Do not propagate over non-manifold edges.
    if ( !isManifoldEdge )
      continue;

    // Proceed recursively.
    this->recurse(nid, aag, nmFaces, mFaces, EFs, processed);
  }

}
