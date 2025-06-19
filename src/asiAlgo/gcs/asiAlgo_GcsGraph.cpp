//-----------------------------------------------------------------------------
// Created on: 01 July 2025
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
#include <asiAlgo_GcsGraph.h>

// OpenCascade includes
#include <TColStd_MapIteratorOfPackedMapOfInteger.hxx>

using namespace gcs;

//-----------------------------------------------------------------------------

void Graph::AddVertex(const int vid)
{
  m_adjacency.mx.Bind( vid, TColStd_PackedMapOfInteger() );
}

//-----------------------------------------------------------------------------

void Graph::AddEdge(const int vid1,
                    const int vid2)
{
  m_adjacency.mx.ChangeFind(vid1).Add(vid2);
  m_adjacency.mx.ChangeFind(vid2).Add(vid1);
}

//-----------------------------------------------------------------------------

int Graph::GetNumOfVertices() const
{
  return m_adjacency.mx.Extent();
}

//-----------------------------------------------------------------------------

int Graph::GetConnectedComponentsNb() const
{
  std::vector<TColStd_PackedMapOfInteger> ccomps;
  this->GetConnectedComponents(ccomps);

  return int( ccomps.size() );
}

//-----------------------------------------------------------------------------

void Graph::GetConnectedComponents(std::vector<TColStd_PackedMapOfInteger>& res) const
{
  // Gather all present vertex indices into a single map.
  TColStd_PackedMapOfInteger allVertices;
  for ( asiAlgo_AdjacencyMx::t_mx::Iterator it( m_adjacency.mx );
        it.More(); it.Next() )
  {
    const t_topoId vid = it.Key();
    //
    allVertices.Add(vid);
  }

  // Collect connected components using all vertices as seeds.
  this->GetConnectedComponents(allVertices, res);
}

//-----------------------------------------------------------------------------

int Graph::GetConnectedComponents(std::vector<int>& labels) const
{
  std::vector<TColStd_PackedMapOfInteger> ccomps;
  //
  this->GetConnectedComponents(ccomps);

  // Label vertices with their corresponding connected component's ID.
  int ccompId = 0;
  for ( const auto& ccomp : ccomps )
  {
    for ( TColStd_PackedMapOfInteger::Iterator ccompIt(ccomp);
          ccompIt.More(); ccompIt.Next() )
    {
      const int vid = ccompIt.Key();

      // Label this vertex with its connected component.
      labels[vid] = ccompId;
    }

    ccompId++;
  }

  return (int) ( ccomps.size() );
}

//-----------------------------------------------------------------------------

int Graph::GetConnectedComponents(const TColStd_PackedMapOfInteger&        seeds,
                                  std::vector<TColStd_PackedMapOfInteger>& res) const
{
  res.clear();

  TColStd_MapIteratorOfPackedMapOfInteger seed_it(seeds);
  TColStd_PackedMapOfInteger traversed;

  // Depth-first search starting from each seed.
  for ( ; seed_it.More() ; seed_it.Next() )
  {
    // Get the next seed vertex.
    const t_topoId seed_vid = seed_it.Key();
    //
    if ( traversed.Contains(seed_vid) )
      continue; // Skip already visited nodes.
    //
    traversed.Add(seed_vid);

    // Add a tuple with the seed vertex.
    res.push_back( TColStd_PackedMapOfInteger() );
    res.back().Add(seed_vid);

    TColStd_PackedMapOfInteger seed_neighbor_ids = this->GetNeighbors(seed_vid);
    TColStd_PackedMapOfInteger seed_neighbor_next_iter;
    //
    do
    {
      seed_neighbor_next_iter.Clear();

      for ( TColStd_PackedMapOfInteger::Iterator nit(seed_neighbor_ids); nit.More(); nit.Next() )
      {
        const t_topoId             seed_vid_new           = nit.Key();
        TColStd_PackedMapOfInteger seed_neighbor_ids_cand = this->GetNeighbors(seed_vid_new);
        //
        if ( !seeds.Contains(seed_vid_new) )
          continue; // Skip seeds.
        //
        traversed.Add(seed_vid_new);

        // Set vertices for the next iteration.
        seed_neighbor_ids_cand.Subtract(traversed);
        seed_neighbor_ids_cand.Intersect(seeds);
        seed_neighbor_next_iter.Unite(seed_neighbor_ids_cand);
        res.back().Add(seed_vid_new);
      }

      seed_neighbor_ids = seed_neighbor_next_iter;
    }
    while ( seed_neighbor_ids.Extent() != 0 );
  }

  return (int) ( res.size() );
}

//-----------------------------------------------------------------------------

const TColStd_PackedMapOfInteger& Graph::GetNeighbors(const int vid) const
{
  return m_adjacency.mx.Find(vid);
}

//-----------------------------------------------------------------------------

TColStd_PackedMapOfInteger
  Graph::GetNeighbors(const TColStd_PackedMapOfInteger& vids) const
{
  TColStd_PackedMapOfInteger res;

  for ( TColStd_PackedMapOfInteger::Iterator vit(vids); vit.More(); vit.Next() )
  {
    const int                         vid  = vit.Key();
    const TColStd_PackedMapOfInteger& nids = this->GetNeighbors(vid);

    res.Unite(nids);
  }

  res.Subtract(vids); // Get rid of the seed vertices themselves.

  return res;
}
