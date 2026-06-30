//-----------------------------------------------------------------------------
// Created on: 29 June 2026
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
#include <asiVisu_FaceContourPointsDataProvider.h>

// OCCT includes
#include <BRep_Tool.hxx>
#include <TopExp.hxx>
#include <TopoDS.hxx>
#include <TopTools_IndexedMapOfShape.hxx>

//-----------------------------------------------------------------------------

//! Constructor.
//! \param[in] faceNode Face Contour Node.
asiVisu_FaceContourPointsDataProvider::asiVisu_FaceContourPointsDataProvider(const Handle(asiData_FaceContourNode)& faceNode)
: asiVisu_PointsDataProvider(faceNode)
{
  // Access owning geometry.
  if ( !faceNode.IsNull() )
    m_partNode = Handle(asiData_PartNode)::DownCast( faceNode->GetParentNode() );
}

//-----------------------------------------------------------------------------

//! \return the corner vertices of the selected face as a point cloud.
Handle(asiAlgo_BaseCloud<double>)
  asiVisu_FaceContourPointsDataProvider::GetPoints() const
{
  Handle(asiAlgo_BaseCloud<double>) cloud = new asiAlgo_BaseCloud<double>;

  Handle(asiData_FaceContourNode)
    faceNode = Handle(asiData_FaceContourNode)::DownCast(m_node);
  //
  if ( faceNode.IsNull() || m_partNode.IsNull() || m_partNode->GetAAG().IsNull() )
    return cloud;

  const int globalId = faceNode->GetAnySelectedFace();
  if ( !globalId )
    return cloud;

  const TopTools_IndexedMapOfShape&
    subShapes = m_partNode->GetAAG()->RequestMapOfSubShapes();
  //
  if ( globalId < 1 || globalId > subShapes.Extent() )
    return cloud;

  const TopoDS_Shape& shape = subShapes.FindKey(globalId);
  //
  if ( shape.ShapeType() != TopAbs_FACE )
    return cloud;

  // Collect the unique corner vertices of the face.
  TopTools_IndexedMapOfShape vertices;
  TopExp::MapShapes(shape, TopAbs_VERTEX, vertices);
  //
  for ( int i = 1; i <= vertices.Extent(); ++i )
  {
    const gp_Pnt P = BRep_Tool::Pnt( TopoDS::Vertex( vertices(i) ) );
    cloud->AddElement( P.X(), P.Y(), P.Z() );
  }

  return cloud;
}

//-----------------------------------------------------------------------------

//! \return null (no sub-selection of points is supported).
Handle(TColStd_HPackedMapOfInteger)
  asiVisu_FaceContourPointsDataProvider::GetIndices() const
{
  return nullptr;
}

//-----------------------------------------------------------------------------

//! Enumerates Data Parameters playing as sources for the DOMAIN -> VTK
//! translation process.
//! \return source Parameters.
Handle(ActAPI_HParameterList)
  asiVisu_FaceContourPointsDataProvider::translationSources() const
{
  ActParamStream out;

  Handle(asiData_FaceContourNode)
    faceNode = Handle(asiData_FaceContourNode)::DownCast(m_node);
  //
  if ( faceNode.IsNull() || !faceNode->IsWellFormed() || m_partNode.IsNull() )
    return out;

  // Register the same Parameters as the contour itself, so the markers are
  // re-translated whenever the selected face or the part geometry changes.
  out << faceNode  ->Parameter(asiData_FaceContourNode::PID_SelectedFaces)
      << m_partNode->Parameter(asiData_PartNode::PID_Geometry)
      << m_partNode->Parameter(asiData_PartNode::PID_AAG);

  return out;
}
