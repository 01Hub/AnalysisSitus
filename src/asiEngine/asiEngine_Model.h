//-----------------------------------------------------------------------------
// Created on: 26 November 2015
//-----------------------------------------------------------------------------
// Copyright (c) 2015-present, Sergey Slyadnev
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

#ifndef asiEngine_Model_h
#define asiEngine_Model_h

// asiEngine includes
#include <asiEngine.h>

// Active Data includes
#include <ActData_BasePartition.h>
#include <ActData_BaseModel.h>

class asiData_PartNode;
class asiData_MetadataNode;
class asiData_FeaturesNode;
class asiData_TriangulationNode;
class asiData_TessNode;
class asiData_IVNode;
class asiData_ReTopoNode;

//-----------------------------------------------------------------------------

//! Standard implementation of Data Model in Analysis Situs. This
//! standard implementation answers many typical needs related to analysis.
//! However, in the prototyping scope you normally need something more.
//! If the basic data model is not enough, you may either extend it with your
//! custom Data Nodes or implement a brand new one. In the latter case, you
//! will not be able to use some handy services from the Engine package (e.g.,
//! initialization of Part Nodes).
class asiEngine_Model : public ActData_BaseModel
{
  // OCCT RTTI
  DEFINE_STANDARD_RTTI_INLINE(asiEngine_Model, ActData_BaseModel)

public:

  asiEngine_EXPORT
    asiEngine_Model();

  asiEngine_EXPORT virtual
    ~asiEngine_Model();

public:

  asiEngine_EXPORT virtual bool
    Open(const TCollection_AsciiString& filename,
         ActAPI_ProgressEntry           progress = nullptr);

  asiEngine_EXPORT virtual void
    Populate();

  asiEngine_EXPORT virtual void
    Clear();

//-----------------------------------------------------------------------------
// Accessors to Nodes:
public:

  asiEngine_EXPORT Handle(asiData_PartNode)
    GetPartNode() const;

  asiEngine_EXPORT Handle(asiData_MetadataNode)
    GetMetadataNode() const;

  asiEngine_EXPORT Handle(asiData_FeaturesNode)
    GetFeaturesNode() const;

  asiEngine_EXPORT Handle(asiData_TriangulationNode)
    GetTriangulationNode() const;

  asiEngine_EXPORT Handle(asiData_TessNode)
    GetTessellationNode() const;

  asiEngine_EXPORT Handle(asiData_IVNode)
    GetIVNode() const;

  asiEngine_EXPORT Handle(asiData_ReTopoNode)
    GetReTopoNode() const;

//-----------------------------------------------------------------------------
// Overridden:
public:

  //! Create a cloned instance of Data Model.
  //! \return cloned instance.
  virtual Handle(ActAPI_IModel) Clone() const
  {
    return ActData_BaseModel::CloneInstance<asiEngine_Model>();
  }

protected:

  asiEngine_EXPORT virtual void
    initPartitions();

  asiEngine_EXPORT virtual void
    initFunctionDrivers();

protected:

  asiEngine_EXPORT virtual Handle(ActAPI_IPartition)
    getVariablePartition(const VariableType& varType) const;

  asiEngine_EXPORT virtual Handle(ActAPI_INode)
    getRootNode() const;

  asiEngine_EXPORT virtual void
    invariantCopyRefs(ActAPI_FuncGUIDStream&         FuncGUIDs,
                      ActAPI_ParameterLocatorStream& Refs) const;

protected:

  asiEngine_EXPORT virtual int
    actualVersionApp();

  asiEngine_EXPORT virtual Handle(ActData_CAFConverter)
    converterApp();

protected:

  asiEngine_EXPORT virtual void
    clearCustom();

public:

  //! IDs of the registered Partitions.
  enum PartitionId
  {
    Partition_RealVar = 1, // Good practice to start with 1 when working with CAF
  //---------------------------------------------------------------------------
    Partition_Root,
  //---------------------------------------------------------------------------
    Partition_Part,
    Partition_Metadata,
    Partition_ElemMetadata,
    Partition_Features,
    Partition_Feature,
    Partition_Face,
    Partition_FaceNorms,
    Partition_FaceContour,
    Partition_Hatching,
    Partition_Grid2d,
    Partition_Surf,
    Partition_Edge,
    Partition_Curve,
    Partition_CurvatureCombs,
    Partition_BoundaryEdges,
    Partition_Contour,
    Partition_Vertex,
    Partition_TolerantShapes,
    Partition_TolerantRange,
    Partition_Deviation,
    Partition_Octree,
    Partition_DiscrFace,
  //---------------------------------------------------------------------------
    Partition_Modeling,
  //---------------------------------------------------------------------------
    Partition_GcsSketches,
    Partition_GcsSketch,
    Partition_GcsElems,
    Partition_GcsLine,
    Partition_GcsCircle,
    Partition_GcsArc,
    Partition_GcsConstraints,
    Partition_GcsConstraint,
  //---------------------------------------------------------------------------
    Partition_Triangulation,
    Partition_Tessellation,
    Partition_MeshNorms,
  //---------------------------------------------------------------------------
    Partition_ReTopo,
    Partition_RePatch,
    Partition_RePatches,
    Partition_ReCoEdge,
    Partition_ReEdge,
    Partition_ReEdges,
    Partition_ReVertex,
    Partition_ReVertices,
  //---------------------------------------------------------------------------
    Partition_IV,
    Partition_IV_Points2d,
    Partition_IV_Points,
    Partition_IV_PointSet2d,
    Partition_IV_PointSet,
    Partition_IV_Vectors,
    Partition_IV_VectorField,
    Partition_IV_Curves,
    Partition_IV_Curve,
    Partition_IV_Curves2d,
    Partition_IV_Curve2d,
    Partition_IV_Surfaces,
    Partition_IV_Surface,
    Partition_IV_Topo,
    Partition_IV_TopoItem,
    Partition_IV_Tess,
    Partition_IV_TessItem,
    Partition_IV_Text,
    Partition_IV_TextItem,
    Partition_IV_AxesSet,
    Partition_IV_Axes,
    Partition_IV_Labels,
    Partition_IV_LabelField,
  //---------------------------------------------------------------------------
    Partition_SurfDeviation,
    Partition_Thickness,
    Partition_Clearance,
  //---------------------------------------------------------------------------
    Partition_LAST
  };

};

#endif
