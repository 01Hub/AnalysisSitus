//-----------------------------------------------------------------------------
// Created on: 14 July 2025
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
#include <asiVisu_ShapeBboxDataProvider.h>

// asiAlgo includes
#include <asiAlgo_Utils.h>

// asiData includes
#include <asiData_PartNode.h>

// Active Data includes
#include <ActData_ParameterFactory.h>

// OpenCascade includes
#include <BRepPrimAPI_MakeBox.hxx>

//-----------------------------------------------------------------------------

//! Ñtor.
asiVisu_ShapeBboxDataProvider::asiVisu_ShapeBboxDataProvider()
: asiVisu_ShapeDataProvider()
{}

//-----------------------------------------------------------------------------

asiVisu_ShapeBboxDataProvider::asiVisu_ShapeBboxDataProvider(const ActAPI_DataObjectId&           nodeId,
                                                             const Handle(ActAPI_HParameterList)& paramList)
: asiVisu_ShapeDataProvider(nodeId, paramList)
{
}

//-----------------------------------------------------------------------------

TopoDS_Shape asiVisu_ShapeBboxDataProvider::GetShape() const
{
  TopoDS_Shape shape = ActParamTool::AsShape( m_params->Value(1) )->GetShape();

  // Part Node as a special case.
  Handle(asiData_PartNode)
    N = Handle(asiData_PartNode)::DownCast( m_params->Value(1)->GetNode() );
  //
  if ( !N.IsNull() )
  {
    gp_Trsf T = N->GetTransformationMx();
    //
    shape.Move(T);
  }

  Bnd_Box bbox;
  asiAlgo_Utils::Bounds(shape, true, 0., bbox);

  return BRepPrimAPI_MakeBox( bbox.CornerMin(), bbox.CornerMax() );
}
