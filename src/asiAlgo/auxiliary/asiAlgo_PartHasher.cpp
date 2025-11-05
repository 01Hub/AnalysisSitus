//-----------------------------------------------------------------------------
// Created on: 13 October 2025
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
#include <asiAlgo_PartHasher.h>

// OpenCascade includes
#include <BRepBndLib.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <GProp_PrincipalProps.hxx>

#define HASH_DELIMETER ":"

#undef DRAW_DEBUG
#if defined DRAW_DEBUG
  #pragma message("===== warning: DRAW_DEBUG is enabled")
#endif

//-----------------------------------------------------------------------------

namespace
{
  t_asciiString toString(const double val)
  {
    std::stringstream stream;
    stream << std::fixed << std::setprecision(2) << val;
    std::string s = stream.str();

    return s.c_str();
  }
}

//-----------------------------------------------------------------------------

asiAlgo_PartHasher::asiAlgo_PartHasher(const TopoDS_Shape&  shape,
                                       ActAPI_ProgressEntry progress,
                                       ActAPI_PlotterEntry  plotter)
{
  m_shape    = shape;
  m_progress = progress;
  m_plotter  = plotter;
}

//-----------------------------------------------------------------------------

asiAlgo_PartHasher::asiAlgo_PartHasher(const Handle(asiAlgo_AAG)& aag,
                                       ActAPI_ProgressEntry       progress,
                                       ActAPI_PlotterEntry        plotter)
{
  m_aag      = aag;
  m_shape    = aag->GetMasterShape();
  m_progress = progress;
  m_plotter  = plotter;
}

//-----------------------------------------------------------------------------

t_asciiString
  asiAlgo_PartHasher::operator()(const std::optional<GProp_GProps>& surfaceProps,
                                 const std::optional<GProp_GProps>& volumeProps)
{
  /*
    {num_vertices}:{num_edges}:{num_faces}:{num_shells}:{num_solids}:{surface_area}:{volume}:x{obb_Dx}:y{obb_Dy}:z{obb_Dz}
  */

  if ( m_aag.IsNull() )
  {
    m_aag = new asiAlgo_AAG(m_shape, true);
  }

  t_asciiString res;

  res += m_aag->RequestMapOfVertices().Extent();
  res += HASH_DELIMETER;
  res += m_aag->RequestMapOfEdges().Extent();
  res += HASH_DELIMETER;
  res += m_aag->GetMapOfFaces().Extent();

  // Num. of shells.
  TopTools_IndexedMapOfShape allShells, allSolids;
  TopExp::MapShapes(m_shape, TopAbs_SHELL, allShells);
  TopExp::MapShapes(m_shape, TopAbs_SOLID, allSolids);

  res += HASH_DELIMETER;
  res += allShells.Extent();
  res += HASH_DELIMETER;
  res += allSolids.Extent();

  GProp_GProps surfProps;
  //
  if ( surfaceProps.has_value() )
  {
    surfProps = *surfaceProps;
  }
  else
  {
    BRepGProp::SurfaceProperties(m_shape, surfProps);
  }

  GProp_GProps volProps;
  //
  if ( volumeProps.has_value() )
  {
    volProps = *volumeProps;
  }
  else
  {
    BRepGProp::VolumeProperties(m_shape, volProps);
  }

  res += HASH_DELIMETER;
  res += ::toString( surfProps.Mass() );
  res += HASH_DELIMETER;
  res += ::toString( volProps.Mass() );

  // Find local axes. Notice: inertia axes surprisingly depend on the
  // spatial position of a part: see `azv_clamp.stp` vs `azv_clamp_tilted.stp` as
  // an example.
  gp_Vec partPrincipalX = volProps.PrincipalProperties().ThirdAxisOfInertia();;
  gp_Vec partPrincipalY = volProps.PrincipalProperties().SecondAxisOfInertia();
  gp_Vec partPrincipalZ = volProps.PrincipalProperties().FirstAxisOfInertia();
  //
  gp_Pnt O  = volProps.CentreOfMass();
  gp_Dir Dx = partPrincipalX;
  gp_Dir Dz = partPrincipalZ;

#if defined DRAW_DEBUG
  m_plotter.DRAW_AXES(O,
                      Dx,
                      partPrincipalY,
                      Dz,
                      10,
                      nullptr,
                     "inertia");
#endif

  // Compute the transformation matrix to move from the local reference frame of a part
  // (defined by the inertia axes) to the world axes.
  gp_Ax3 placementAx(O, Dz, Dx);
  gp_Trsf T = asiAlgo_Utils::GetAlignmentTrsf(gp_Ax3( gp::Origin(), gp::DZ() ), placementAx);

  // Apply to the shape.
  TopoDS_Shape locatedShape = m_shape.Moved(T);

#if defined DRAW_DEBUG
  m_plotter.DRAW_SHAPE(locatedShape, "locatedShape");
#endif

  // Compute bbox for the oriented shape.
  Bnd_Box bbox;
  BRepBndLib::Add(locatedShape, bbox, false);

  gp_Pnt minPt = bbox.CornerMin();
  gp_Pnt maxPt = bbox.CornerMax();

  res += HASH_DELIMETER;
  res += "x";
  res += ::toString( maxPt.X() - minPt.X() );
  res += "y";
  res += ::toString( maxPt.Y() - minPt.Y() );
  res += "z";
  res += ::toString( maxPt.Z() - minPt.Z() );

  return res;
}
