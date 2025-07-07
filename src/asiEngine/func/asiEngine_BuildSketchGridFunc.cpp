//-----------------------------------------------------------------------------
// Created on: 07 July 2025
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
#include "asiEngine_BuildSketchGridFunc.h"

// asiAlgo includes
#include <asiAlgo_BaseCloud.h>

// asiData includes
#include <asiData_GcsSketchNode.h>
#include <asiData_IVPointSetNode.h>

// Active Data includes
#include <ActData_ParameterFactory.h>

// OpenCascade includes
#include <ElSLib.hxx>

//-----------------------------------------------------------------------------

Handle(asiEngine_BuildSketchGridFunc) asiEngine_BuildSketchGridFunc::Instance()
{
  return new asiEngine_BuildSketchGridFunc();
}

//-----------------------------------------------------------------------------

const char* asiEngine_BuildSketchGridFunc::GUID()
{
  return "4400C685-8A6D-45DA-B148-13D341892B59";
}

//-----------------------------------------------------------------------------

const char* asiEngine_BuildSketchGridFunc::GetGUID() const
{
  return GUID();
}

//-----------------------------------------------------------------------------

int asiEngine_BuildSketchGridFunc::execute(const Handle(ActAPI_HParameterList)& inputs,
                                           const Handle(ActAPI_HParameterList)& outputs,
                                           const Handle(Standard_Transient)&) const
{
  // Get the Sketch Node.
  Handle(asiData_GcsSketchNode)
    N = Handle(asiData_GcsSketchNode)::DownCast( inputs->Value(1)->GetNode() );
  //
  if ( N.IsNull() )
    return 1;

  // Get grid parameters.
  const double halfExtent = P_Real(N, asiData_GcsSketchNode::PID_HalfExtent) ->GetValue();
  const double gz         = P_Real(N, asiData_GcsSketchNode::PID_GrainSize)  ->GetValue();

  // Get referential.
  std::optional<gp_Ax3> ax;
  //
  N->GetPlane(ax);
  //
  if ( !ax.has_value() )
    return 1;

  Handle(asiAlgo_BaseCloud<double>)
    pcloud = new asiAlgo_BaseCloud<double>;

  // Generate grid points.
  double stepY = -halfExtent;
  //
  do
  {
    double stepX = -halfExtent;
    //
    do
    {
      gp_Pnt P = ElSLib::PlaneValue(stepX, stepY, *ax);

      pcloud->AddElement(P);

      stepX += gz;
    }
    while ( stepX < halfExtent );

    stepY += gz;
  }
  while ( stepY < halfExtent );

  // Get the child grid Node.
  Handle(asiData_IVPointSetNode)
    GN = Handle(asiData_IVPointSetNode)::DownCast( outputs->Value(1)->GetNode() );

  // Set output grid.
  GN->SetPoints(pcloud);

  return 0; // Success.
}

//-----------------------------------------------------------------------------

ActAPI_ParameterTypeStream
  asiEngine_BuildSketchGridFunc::inputSignature() const
{
  return ActAPI_ParameterTypeStream() << Parameter_RealArray // Plane specification.
                                      << Parameter_Real      // Half-extent.
                                      << Parameter_Real      // Grain size.
  ;
}

//-----------------------------------------------------------------------------

ActAPI_ParameterTypeStream
  asiEngine_BuildSketchGridFunc::outputSignature() const
{
  return ActAPI_ParameterTypeStream() << Parameter_RealArray; // Point cloud.
}
