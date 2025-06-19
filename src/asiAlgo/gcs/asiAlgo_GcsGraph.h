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

#ifndef asiAlgo_GcsGraph_h
#define asiAlgo_GcsGraph_h

// asiAlgo includes
#include <asiAlgo_AdjacencyMx.h>

//-----------------------------------------------------------------------------

namespace gcs
{

//! \ingroup ASI_GCS
//!
//! Adjacency lists for decomposing GCS systems.
class Graph
{
public:

  Graph() {} //!< Default ctor.

public:

  //! Adds another vertex to the graph.
  asiAlgo_EXPORT void
    AddVertex(const int vid);

  //! Adds another edge to the graph.
  asiAlgo_EXPORT void
    AddEdge(const int vid1,
            const int vid2);

  //! \return the number of vertices in this graph.
  asiAlgo_EXPORT int
    GetNumOfVertices() const;

  //! Calculates the number of the connected components.
  //! \return the number of connected components in a graph.
  asiAlgo_EXPORT int
    GetConnectedComponentsNb() const;

  //! Calculates connected components for the full graph.
  //! \param[out] res the found connected components.
  asiAlgo_EXPORT void
    GetConnectedComponents(std::vector<TColStd_PackedMapOfInteger>& res) const;

  //! Calculates connected components for the full graph.
  //! \param[out] labels the `labels` vector contains as many elements as many vertices
  //!                    we have in the graph. Each element is assigned to the index of
  //!                    a connected component.
  //! \return the number of connected components.
  asiAlgo_EXPORT int
    GetConnectedComponents(std::vector<int>& labels) const;

  //! Calculates connected components for the given set of indexes.
  //! \param[in]  seeds the seed nodes for the detection.
  //! \param[out] res   the found connected components.
  asiAlgo_EXPORT int
    GetConnectedComponents(const TColStd_PackedMapOfInteger&        seeds,
                           std::vector<TColStd_PackedMapOfInteger>& res) const;

  //! Queries the adjacent nodes for the passed `vid` vertex.
  asiAlgo_EXPORT const TColStd_PackedMapOfInteger&
    GetNeighbors(const int vid) const;

  //! Queries all adjacent nodes for the passed `vids` vertices.
  asiAlgo_EXPORT TColStd_PackedMapOfInteger
    GetNeighbors(const TColStd_PackedMapOfInteger& vids) const;

protected:

  asiAlgo_AdjacencyMx m_adjacency; //!< Adjacency lists.

};

}

#endif
